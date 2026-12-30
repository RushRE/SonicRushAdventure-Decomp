#include <menu/vsStageClear.h>
#include <menu/vsState.h>
#include <menu/stageClear.h>
#include <menu/connectionStatusIcon.h>
#include <game/audio/sysSound.h>
#include <game/file/archiveFile.h>
#include <game/game/gameState.h>
#include <game/graphics/background.h>
#include <game/graphics/drawFadeTask.h>
#include <game/graphics/drawState.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/screenShake.h>
#include <game/graphics/sprite.h>
#include <game/graphics/spriteUnknown.h>
#include <game/graphics/tileCanvas.h>
#include <game/graphics/vramSystem.h>
#include <game/input/padInput.h>
#include <game/input/touchInput.h>
#include <game/math/mtMath.h>
#include <game/network/vsRoomManager.h>
#include <game/object/obj.h>
#include <game/save/saveGame.h>
#include <game/save/saveManager.h>
#include <game/stage/gameSystem.h>
#include <game/stage/stageAssets.h>
#include <game/system/allocator.h>
#include <game/system/sysEvent.h>
#include <game/system/task.h>
#include <game/text/fontAnimator.h>
#include <game/text/fontFile.h>
#include <game/util/akUtil.h>
#include <game/util/tweenTask.h>

extern OBS_DATA_WORK gPlayerModelFile[];
extern OBS_DATA_WORK gPlayerMainAnimationFile;

// --------------------
// CONSTANTS
// --------------------

#define PRIORITY_MAIN (TASK_PRIORITY_UPDATE_LIST_START + 0x2001)
// each part has a task that updates it and one that draws it
#define PRIORITY_PART_UPDATE(part) (TASK_PRIORITY_UPDATE_LIST_START + 0x2042 + (part))
#define PRIORITY_PART_DRAW(part)   (TASK_PRIORITY_UPDATE_LIST_START + 0x2082 + (part))
#define PRIORITY_TWEEN             (TASK_PRIORITY_UPDATE_LIST_START + 0x2050)

#define MODEL_SCALE     FLOAT_TO_FX32(0.8)
#define PLAYER_Y        FLOAT_TO_FX32(3.5)
#define PLAYER_Z        FLOAT_TO_FX32(5.2)
#define PLAYER_ANGLE    FLOAT_DEG_TO_IDX(10.0)
#define SCALE_ONE       FLOAT_TO_FX32(1.0)
#define BOUNCE_STEP     0x555
#define BOUNCE_END      FLOAT_TO_FX32(3.0)

#define DRAWSTATE_EVERYTHING 0x1FFFFF
#define LIGHT_COUNT          4
#define NAMES_BUFFER_SIZE    0xA80
#define NAME_VRAM            0x2000

#define TIME_MAX  0x8C9F // 9'59"99 in frames
#define RINGS_MAX 999

#define TIMER_START (20 * 60)

#define PLAYERS_WAIT          160
#define RESULTS_WAIT          120
#define RESULTS_ZOOM_TIME     16
#define RESULTS_SHAKE_TIME    100
#define SCORE_WAIT            8
#define SCORE_SLIDE_TIME      32
#define SCORE_HIGHLIGHT_WAIT  88
#define BUTTONS_WAIT          250
#define BUTTONS_OPEN_TIME     24
#define BUTTONS_TWEEN_TIME    16
#define BUTTONS_CHOSEN_TIME   60
#define TIMER_DELAY           0

#define SHAKE_RESULT 7
#define SHAKE_NONE   0

#define SYS_SFX_SCORE 4
#define SYS_SFX_STAMP 7
#define SYS_SFX_WIN   8
#define SYS_SFX_LOSE  9

#define SYS_TRACK_RESULTS 0x2A

#define ANIM_RESULT_WIN  6
#define ANIM_RESULT_LOSS 7
#define ANIM_RESULT_DRAW 8

#define ANIM_LABEL_RINGS 0x1B
#define ANIM_LABEL_TIME  0x1C

#define DIGIT_SPACING 8

#define TOUCH_LEFT       0x30
#define TOUCH_RIGHT      0xD0
#define TOUCH_YES_TOP    0x40
#define TOUCH_YES_BOTTOM 0x58
#define TOUCH_NO_TOP     0x62
#define TOUCH_NO_BOTTOM  0x7A

// --------------------
// ENUMS
// --------------------

enum VSStageClearOutcome_
{
    OUTCOME_LOSS,
    OUTCOME_WIN,
    OUTCOME_DRAW,
};

enum VSStageClearWinner_
{
    WINNER_PLAYER1,
    WINNER_PLAYER2,
    WINNER_NONE,
};

enum VSStageClearSelection_
{
    SELECTION_YES, // play again
    SELECTION_NO,
    SELECTION_NONE = 5,
};

enum VSStageClearLeave_
{
    LEAVE_AGAIN,
    LEAVE_QUIT,
    LEAVE_LOST_CONNECTION,
};

// what each console sends the other
enum VSStageClearPacketFlags_
{
    PACKET_HOST_YES  = 0x20,
    PACKET_HOST_NO   = 0x40,
    PACKET_GUEST_YES = 0x80,
    PACKET_GUEST_NO  = 0x100,
};

// --------------------
// STRUCTS
// --------------------

typedef struct VSStageClearPacket_
{
    u8 unused[0xE];
    u16 flags;
} VSStageClearPacket;

typedef struct VSStageClearAssets_
{
    void *mdlSonic;
    void *mdlBlaze;
    void *aniPlayer;
    u32 unused;
    void *sprBackgroundUp;
    void *sprBackgroundDown;
    void *archiveTitle;
    void *sprTitleCommon;
    void *sprTitle;
    void *sprCursor;
    void *sprTime;
    void *sprCourse;
    void *sprCourseCommon;
    void *sprCourseText;
    void *aniCourse;
    void *drawState;
    void *archiveAnswer;
    void *sprAnswer;
    void *sprAnswerText;
    void *archiveCourse;
} VSStageClearAssets;

typedef struct VSStageClearResult_
{
    u32 battleType; // VSBattleType
    u32 outcome;    // of this console's player
    u32 winner;
    u32 score1; // of this console's player: rings, or a time in frames
    u32 score2;
} VSStageClearResult;

typedef struct VSStageClearModeHeader_
{
    Task *tasks[2];
    AnimatorSprite animators[3];
    u32 scroll;
} VSStageClearModeHeader;

typedef struct VSStageClearPlayers_
{
    Task *tasks[2];
    AnimatorMDL models[3];
    AnimatorSprite animators[2];
    s32 timer;
} VSStageClearPlayers;

typedef struct VSStageClearResults_
{
    Task *tasks[2];
    AnimatorSprite animators[4];
    fx32 scale;
    u32 unused[2];
    s32 timer;
} VSStageClearResults;

typedef struct VSStageClearGlyphs_
{
    AnimatorSprite digits[10];
    AnimatorSprite symbols[3];
} VSStageClearGlyphs;

typedef struct VSStageClearScoreDisplay_
{
    Task *tasks[2];
    Vec2Fx16 pos[2];
    u32 values[2];
    BOOL highlight[2];
    AnimatorSprite aniLabel;
    AnimatorSprite aniVersus;
    VSStageClearGlyphs glyphs[2];
    AnimatorSprite aniUnused;
    s32 timer;
} VSStageClearScoreDisplay;

typedef struct VSStageClearPlayerNames_
{
    Task *tasks[2];
    AnimatorSprite animator;
    char16 names[2][SAVEGAME_MAX_NAME_LEN + 1];
    u32 unused[2];
    TileCanvas canvas;
    void *pixels;
} VSStageClearPlayerNames;

typedef struct VSStageClearButtons_
{
    Task *tasks[2];
    AnimatorSprite animators[6];
    GXRgb lightColors[LIGHT_COUNT];
    u32 selection;
    fx32 bounce;
    s32 timer;
} VSStageClearButtons;

typedef struct VSStageClearTimer_
{
    Task *tasks[2];
    AnimatorSprite animators[4];
    s32 time; // in frames; hidden while negative
    s32 delay;
} VSStageClearTimer;

typedef struct VSStageClear_
{
    VSStageClearAssets assets;
    VSStageClearResult result;
    VSStageClearModeHeader header;
    VSStageClearPlayers players;
    VSStageClearResults results;
    VSStageClearScoreDisplay score;
    VSStageClearPlayerNames names;
    VSStageClearButtons buttons;
    VSStageClearTimer timer;
    FontFile font;
    BOOL ownsRoom;
} VSStageClear;

// --------------------
// VARIABLES
// --------------------

static Task *VSStageClear__Singleton;

static const char aDmasVsJpnBac[] = "/dmas_vs_jpn.bac";
static const char aCldmVsSpaBac[] = "/cldm_vs_spa.bac";
static const char aCldmVsFraBac[] = "/cldm_vs_fra.bac";
static const char aCldmVsItaBac[] = "/cldm_vs_ita.bac";
static const char aDmasVsItaBac[] = "/dmas_vs_ita.bac";
static const char aDmasVsDeuBac[] = "/dmas_vs_deu.bac";
static const char aDmasVsSpaBac[] = "/dmas_vs_spa.bac";
static const char aDmasVsFraBac[] = "/dmas_vs_fra.bac";
static const char aCldmVsEngBac[] = "/cldm_vs_eng.bac";
static const char aDmasVsEngBac[] = "/dmas_vs_eng.bac";
static const char aCldmVsJpnBac[] = "/cldm_vs_jpn.bac";
static const char aCldmVsDeuBac[] = "/cldm_vs_deu.bac";
static const char aDmvsTitleJpnBa[] = "/dmvs_title_jpn.bac";
static const char aDmvsTitleEngBa[] = "/dmvs_title_eng.bac";
static const char aDmvsTitleFraBa[] = "/dmvs_title_fra.bac";
static const char aDmvsTitleDeuBa[] = "/dmvs_title_deu.bac";
static const char aDmvsTitleItaBa[] = "/dmvs_title_ita.bac";
static const char aDmvsTitleSpaBa[] = "/dmvs_title_spa.bac";
static const char aFntFontIplFnt_1[] = "/fnt/font_ipl.fnt";
static const char aNarcCldmVsNarc[] = "/narc/cldm_vs.narc";
static const char aCldmVsNsbca[] = "/cldm_vs.nsbca";
static const char aCldmVsBac[] = "/cldm_vs.bac";
static const char aCldmVsCmnBac[] = "/cldm_vs_cmn.bac";
static const char aCldmVsBsd[] = "/cldm_vs.bsd";
static const char aNarcDmvsCmnNar[] = "/narc/dmvs_cmn.narc";
static const char aDmvsTitleBac[] = "/dmvs_title.bac";
static const char aDmvsCursorBac[] = "dmvs_cursor.bac";
static const char aDmvsTimeBac[] = "dmvs_time.bac";
static const char aNarcDmasVsNarc[] = "/narc/dmas_vs.narc";
static const char aDmasVsBac[] = "/dmas_vs.bac";

// by OSLanguage
const char *VSStageClear__CourseSpriteFiles[] = {
    aCldmVsJpnBac, aCldmVsEngBac, aCldmVsFraBac, aCldmVsDeuBac, aCldmVsItaBac, aCldmVsSpaBac,
};

// by OSLanguage
const char *VSStageClear__TitleSpriteFiles[] = {
    aDmvsTitleJpnBa, aDmvsTitleEngBa, aDmvsTitleFraBa, aDmvsTitleDeuBa, aDmvsTitleItaBa, aDmvsTitleSpaBa,
};

// by OSLanguage
const char *VSStageClear__AnswerSpriteFiles[] = {
    aDmasVsJpnBac, aDmasVsEngBac, aDmasVsFraBac, aDmasVsDeuBac, aDmasVsItaBac, aDmasVsSpaBac,
};

const char16 VSStageClear__NameFormat[] = { '%', 's', 0 };

// --------------------
// FUNCTION DECLS
// --------------------

static void VSStageClear__Destructor(Task *task);
static void VSStageClear__Init(Task *task);
static void VSStageClear__Release(Task *task);
static void VSStageClear__ResetDisplay(void);
static void VSStageClear__Leave(u32 where);
static void VSStageClear__LoadAssets(VSStageClearAssets *assets);
static void VSStageClear__ReleaseAssets(VSStageClearAssets *assets);
static void VSStageClear__InitResult(VSStageClear *work);
static void VSStageClear__ReleaseResult(VSStageClear *work);
static void VSStageClearModeHeader__Create(VSStageClear *work);
static void VSStageClearModeHeader__Destroy(VSStageClear *work);
static void VSStageClearPlayers__Create(VSStageClear *work);
static void VSStageClearPlayers__Destroy(VSStageClear *work);
static void VSStageClearResults__Create(VSStageClear *work);
static void VSStageClearResults__Destroy(VSStageClear *work);
static void VSStageClearScoreDisplay__Create(VSStageClear *work);
static void VSStageClearScoreDisplay__Destroy(VSStageClear *work);
static void VSStageClearPlayerNames__Create(VSStageClear *work);
static void VSStageClearPlayerNames__Destroy(VSStageClear *work);
static void VSStageClearButtons__Create(VSStageClear *work);
static void VSStageClearButtons__Destroy(VSStageClear *work);
static void VSStageClearTimer__Create(VSStageClear *work);
static void VSStageClearTimer__Destroy(VSStageClear *work);
static void VSStageClear__DrawNumber(AnimatorSprite *digits, s16 x, s16 y, u16 spacing, u16 count, BOOL leadingZeros, u32 value);
static void VSStageClear__DrawTime(AnimatorSprite *digits, AnimatorSprite *symbols, s16 x, s16 y, u16 spacing, u32 time);
static BOOL VSStageClear__HasRunOutOfTime(VSStageClear *work);
static void VSStageClearButtons__LightTweenCallback(TweenTaskEvent event, TweenTask *work, void *arg);
static BOOL VSStageClear__SaveResults(void);
static BOOL VSStageClear__IsRace(void);
static void VSStageClear__Main(void);
static void VSStageClear__Main_SaveResults(void);
static void VSStageClear__Main_AwaitSignOut(void);
static void VSStageClear__Main_AwaitSync(void);
static void VSStageClear__Main_FadeIn(void);
static void VSStageClear__Main_AwaitAnswers(void);
static void VSStageClear__Main_SendNo(void);
static void VSStageClear__Main_SendYes(void);
static void VSStageClear__Main_AwaitBothAnswers(void);
static void VSStageClear__Main_Decide(void);
static void VSStageClear__Main_AwaitDisconnect(void);
static void VSStageClear__Main_FadeOut(void);
static void VSStageClear__Main_TimedOut(void);
static void VSStageClearModeHeader__Main1(void);
static void VSStageClearModeHeader__Main2(void);
static void VSStageClearPlayers__Main1(void);
static void VSStageClearPlayers__Main_Animate(void);
static void VSStageClearPlayers__Main2(void);
static void VSStageClearResults__Main1(void);
static void VSStageClearResults__Main_Zoom(void);
static void VSStageClearResults__Main_Shake(void);
static void VSStageClearResults__Main2(void);
static void VSStageClearScoreDisplay__Main1(void);
static void VSStageClearScoreDisplay__Main_SlideIn(void);
static void VSStageClearScoreDisplay__Main_Wait(void);
static void VSStageClearScoreDisplay__Main_Done(void);
static void VSStageClearScoreDisplay__Main2(void);
static void VSStageClearPlayerNames__Main1(void);
static void VSStageClearPlayerNames__Main2(void);
static void VSStageClearButtons__Main1(void);
static void VSStageClearButtons__Main_Open(void);
static void VSStageClearButtons__Main_Choose(void);
static void VSStageClearButtons__Main_Chosen(void);
static void VSStageClearButtons__Main_Waiting(void);
static void VSStageClearButtons__Main2(void);
static void VSStageClearButtons__Main_DrawWaiting(void);
static void VSStageClearTimer__Main1(void);
static void VSStageClearTimer__Main_Count(void);
static void VSStageClearTimer__Main2(void);

// --------------------
// INLINE FUNCTIONS
// --------------------

RUSH_INLINE u32 GetLanguageIndex(void)
{
    u32 language;

    switch (*RenderCore_GetLanguagePtr())
    {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
            language = *RenderCore_GetLanguagePtr();
            break;

        default:
            language = 1;
            break;
    }

    return language;
}

RUSH_INLINE VSStageClear *GetWork(void)
{
    return TaskGetWork(VSStageClear__Singleton, VSStageClear);
}

RUSH_INLINE void DestroyTaskPair(Task **tasks)
{
    if (tasks[0] != NULL)
        DestroyTask(tasks[0]);

    if (tasks[1] != NULL)
        DestroyTask(tasks[1]);
}

RUSH_INLINE void Exit(void)
{
    if (VSRoomManager__CheckUsingNetwork_2())
    {
        ReleaseStageCommonAssets();
        ReleaseStageCommonArchives();
    }
    DestroyVSRoomManager();
    DestroyCurrentTask();
}

RUSH_INLINE void InitSprite(AnimatorSprite *animator, void *file, u16 anim, AnimatorFlags flags, SpritePriority priority, SpriteOrder order)
{
    VRAMPixelKey vram = VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(file, anim));

    AnimatorSprite__Init(animator, file, anim, flags, FALSE, PIXEL_MODE_SPRITE, vram, PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, priority, order);
}

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
// Starts the results screen.
NONMATCH_FUNC void VSStageClear__Create(void)
{
#ifdef NON_MATCHING
    Task *task;
    VSStageClear *work;

    RenderCore_StopDMA(0);
    RenderCore_StopDMA(1);
    CreateVSRoomManager();

    task = TaskCreate(VSStageClear__Main, VSStageClear__Destructor, TASK_FLAG_NONE, 0, PRIORITY_MAIN, TASK_GROUP(0), VSStageClear);

    VSStageClear__Singleton = task;

    work = TaskGetWork(task, VSStageClear);
    TaskInitWork16(work);
#else
    // clang-format off
	push {lr}
	sub sp, #0xc
	mov r0, #0
	bl RenderCore_StopDMA
	mov r0, #1
	bl RenderCore_StopDMA
	bl CreateVSRoomManager
	ldr r0, =0x00002001
	mov r2, #0
	str r0, [sp]
	ldr r0, =0x000018CC
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =VSStageClear__Main
	ldr r1, =VSStageClear__Destructor
	mov r3, r2
	bl TaskCreate_
	ldr r1, =VSStageClear__Singleton
	str r0, [r1]
	bl GetTaskWork_
	mov r1, r0
	ldr r2, =0x000018CC
	mov r0, #0
	bl MIi_CpuClear16
	add sp, #0xc
	pop {pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The task is gone.
NONMATCH_FUNC void VSStageClear__Destructor(Task *task)
{
#ifdef NON_MATCHING
    VSStageClear__Singleton = NULL;
#else
    // clang-format off
	ldr r0, =VSStageClear__Singleton
	mov r1, #0
	str r1, [r0]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads the screen's files and makes all of its parts.
NONMATCH_FUNC void VSStageClear__Init(Task *task)
{
#ifdef NON_MATCHING
    VSStageClear *work = TaskGetWork(task, VSStageClear);

    MI_CpuClear16(work, sizeof(VSStageClear));
    VSStageClear__LoadAssets(&work->assets);
    VSStageClear__InitResult(work);
    FontFile__Init(&work->font);
    FontFile__InitFromPath(&work->font, aFntFontIplFnt_1, 0);
    VSStageClearModeHeader__Create(work);
    VSStageClearPlayers__Create(work);
    VSStageClearResults__Create(work);
    VSStageClearScoreDisplay__Create(work);
    VSStageClearPlayerNames__Create(work);
    VSStageClearButtons__Create(work);
    VSStageClearTimer__Create(work);
    LoadConnectionStatusIconAssets();
    CreateConnectionStatusIcon(2, TRUE, 1, 1, 0, 228, 166);
    StartSamplingTouchInput(1);
    LoadSysSound(SYSSOUND_GROUP_DL_PLAY);

    renderCoreGFXControlA.blendManager.blendControl.value = 0;
    renderCoreGFXControlA.blendManager.coefficient.value  = 0;
    renderCoreGFXControlA.blendManager.blendAlpha.value   = 0;

    renderCoreGFXControlA.blendManager.blendControl.effect          = BLENDTYPE_ALPHA;
    renderCoreGFXControlA.blendManager.blendControl.plane1_BG0      = TRUE;
    renderCoreGFXControlA.blendManager.blendControl.plane1_BG1      = TRUE;
    renderCoreGFXControlA.blendManager.blendControl.plane1_BG2      = TRUE;
    renderCoreGFXControlA.blendManager.blendControl.plane1_BG3      = TRUE;
    renderCoreGFXControlA.blendManager.blendControl.plane1_Backdrop = TRUE;
    renderCoreGFXControlA.blendManager.blendControl.plane2_BG0      = TRUE;
    renderCoreGFXControlA.blendManager.blendControl.plane2_BG1      = TRUE;
    renderCoreGFXControlA.blendManager.blendControl.plane2_BG2      = TRUE;
    renderCoreGFXControlA.blendManager.blendControl.plane2_BG3      = TRUE;
    renderCoreGFXControlA.blendManager.blendControl.plane2_OBJ      = TRUE;
    renderCoreGFXControlA.blendManager.blendControl.plane2_Backdrop = TRUE;
    renderCoreGFXControlA.blendManager.blendAlpha.ev1               = 0x10;
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0xc
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x000018CC
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	mov r0, r4
	bl VSStageClear__LoadAssets
	mov r0, r4
	bl VSStageClear__InitResult
	ldr r0, =0x0000183C
	add r0, r4, r0
	bl FontFile__Init
	ldr r0, =0x0000183C
	ldr r1, =aFntFontIplFnt_1
	add r0, r4, r0
	mov r2, #0
	bl FontFile__InitFromPath
	mov r0, r4
	bl VSStageClearModeHeader__Create
	mov r0, r4
	bl VSStageClearPlayers__Create
	mov r0, r4
	bl VSStageClearResults__Create
	mov r0, r4
	bl VSStageClearScoreDisplay__Create
	mov r0, r4
	bl VSStageClearPlayerNames__Create
	mov r0, r4
	bl VSStageClearButtons__Create
	mov r0, r4
	bl VSStageClearTimer__Create
	bl LoadConnectionStatusIconAssets
	mov r1, #1
	mov r0, #0
	str r0, [sp]
	mov r0, #0xe4
	str r0, [sp, #4]
	mov r0, #0xa6
	str r0, [sp, #8]
	mov r0, #2
	mov r2, r1
	mov r3, r1
	bl CreateConnectionStatusIcon
	mov r0, #1
	bl StartSamplingTouchInput
	mov r0, #0
	bl LoadSysSound
	ldr r0, =renderCoreGFXControlA+0x00000020
	mov r1, #0
	strh r1, [r0]
	strh r1, [r0, #4]
	strh r1, [r0, #2]
	ldrh r2, [r0, #0]
	mov r1, #0xc0
	bic r2, r1
	mov r1, #0x40
	orr r1, r2
	strh r1, [r0]
	ldrh r2, [r0, #0]
	mov r1, #1
	bic r2, r1
	mov r1, #1
	orr r1, r2
	strh r1, [r0]
	ldrh r2, [r0, #0]
	mov r1, #2
	orr r1, r2
	strh r1, [r0]
	ldrh r2, [r0, #0]
	mov r1, #4
	orr r1, r2
	strh r1, [r0]
	ldrh r2, [r0, #0]
	mov r1, #8
	orr r1, r2
	strh r1, [r0]
	ldrh r1, [r0, #0]
	mov r2, #0x20
	orr r1, r2
	strh r1, [r0]
	ldrh r3, [r0, #0]
	mov r1, r2
	add r1, #0xe0
	orr r1, r3
	strh r1, [r0]
	ldrh r3, [r0, #0]
	lsl r1, r2, #4
	orr r1, r3
	strh r1, [r0]
	ldrh r3, [r0, #0]
	lsl r1, r2, #5
	orr r1, r3
	strh r1, [r0]
	ldrh r3, [r0, #0]
	lsl r1, r2, #6
	orr r1, r3
	strh r1, [r0]
	ldrh r3, [r0, #0]
	lsl r1, r2, #7
	orr r1, r3
	strh r1, [r0]
	ldrh r3, [r0, #0]
	lsl r1, r2, #8
	orr r1, r3
	strh r1, [r0]
	ldrh r2, [r0, #2]
	mov r1, #0x1f
	bic r2, r1
	mov r1, #0x10
	orr r1, r2
	strh r1, [r0, #2]
	add sp, #0xc
	pop {r3, r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases everything the screen made, and the connection if it is still its own.
NONMATCH_FUNC void VSStageClear__Release(Task *task)
{
#ifdef NON_MATCHING
    VSStageClear *work = TaskGetWork(task, VSStageClear);

    renderCoreGFXControlA.blendManager.blendControl.value = 0;
    renderCoreGFXControlA.blendManager.blendAlpha.value   = 0;
    renderCoreGFXControlA.blendManager.coefficient.value  = 0;

    ReleaseSysSound();
    StopSamplingTouchInput();
    ReleaseConnectionStatusIconAssets();
    VSStageClearTimer__Destroy(work);
    VSStageClearButtons__Destroy(work);
    VSStageClearPlayerNames__Destroy(work);
    VSStageClearScoreDisplay__Destroy(work);
    VSStageClearResults__Destroy(work);
    VSStageClearPlayers__Destroy(work);
    VSStageClearModeHeader__Destroy(work);
    FontFile__Release(&work->font);

    if (work->ownsRoom)
    {
        if (VSRoomManager__CheckUsingNetwork_2())
        {
            ReleaseStageCommonAssets();
            ReleaseStageCommonArchives();
        }
        DestroyVSRoomManager();
    }

    VSStageClear__ReleaseResult(work);
    VSStageClear__ReleaseAssets(&work->assets);
#else
    // clang-format off
	push {r4, lr}
	bl GetTaskWork_
	mov r4, r0
	ldr r1, =renderCoreGFXControlA+0x00000020
	mov r0, #0
	strh r0, [r1]
	strh r0, [r1, #2]
	strh r0, [r1, #4]
	bl ReleaseSysSound
	bl StopSamplingTouchInput
	bl ReleaseConnectionStatusIconAssets
	mov r0, r4
	bl VSStageClearTimer__Destroy
	mov r0, r4
	bl VSStageClearButtons__Destroy
	mov r0, r4
	bl VSStageClearPlayerNames__Destroy
	mov r0, r4
	bl VSStageClearScoreDisplay__Destroy
	mov r0, r4
	bl VSStageClearResults__Destroy
	mov r0, r4
	bl VSStageClearPlayers__Destroy
	mov r0, r4
	bl VSStageClearModeHeader__Destroy
	ldr r0, =0x0000183C
	add r0, r4, r0
	bl FontFile__Release
	ldr r0, =0x000018C8
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _0215AB74
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _0215AB70
	bl ReleaseStageCommonAssets
	bl ReleaseStageCommonArchives
_0215AB70:
	bl DestroyVSRoomManager
_0215AB74:
	mov r0, r4
	bl VSStageClear__ReleaseResult
	mov r0, r4
	bl VSStageClear__ReleaseAssets
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Turns the screens back.
NONMATCH_FUNC void VSStageClear__ResetDisplay(void)
{
#ifdef NON_MATCHING
    renderCurrentDisplay = GX_DISP_SELECT_SUB_MAIN;
#else
    // clang-format off
	ldr r0, =renderCurrentDisplay
	mov r1, #0
	str r1, [r0]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tells the game where to go next: another match, out, or out for a lost connection (which is what the time out does too).
NONMATCH_FUNC void VSStageClear__Leave(u32 where)
{
#ifdef NON_MATCHING
    VSStageClear *work = GetWork();

    RequestSysEventChange((s16)where);

    switch (where)
    {
        case LEAVE_AGAIN:
            SetTaskMainEvent(VSStageClear__Singleton, VSStageClear__Main_SendYes);
            break;

        case LEAVE_QUIT:
            work->ownsRoom = TRUE;
            SetTaskMainEvent(VSStageClear__Singleton, VSStageClear__Main_SendNo);
            break;

        case LEAVE_LOST_CONNECTION:
            work->ownsRoom = TRUE;
            SetTaskMainEvent(VSStageClear__Singleton, VSStageClear__Main_TimedOut);
            break;

        default:
            SetTaskMainEvent(VSStageClear__Singleton, VSStageClear__Main_SendYes);
            break;
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	lsl r0, r5, #0x10
	asr r0, r0, #0x10
	bl RequestSysEventChange
	cmp r5, #0
	beq _0215ABC0
	cmp r5, #1
	beq _0215ABCC
	cmp r5, #2
	beq _0215ABDE
	b _0215ABF0
_0215ABC0:
	ldr r0, =VSStageClear__Singleton
	ldr r1, =VSStageClear__Main_SendYes
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	pop {r3, r4, r5, pc}
_0215ABCC:
	ldr r0, =0x000018C8
	mov r1, #1
	str r1, [r4, r0]
	ldr r0, =VSStageClear__Singleton
	ldr r1, =VSStageClear__Main_SendNo
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	pop {r3, r4, r5, pc}
_0215ABDE:
	ldr r0, =0x000018C8
	mov r1, #1
	str r1, [r4, r0]
	ldr r0, =VSStageClear__Singleton
	ldr r1, =VSStageClear__Main_TimedOut
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	pop {r3, r4, r5, pc}
_0215ABF0:
	ldr r0, =VSStageClear__Singleton
	ldr r1, =VSStageClear__Main_SendYes
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads the files: the players' models, and the screen's sprites in the console's language.
NONMATCH_FUNC void VSStageClear__LoadAssets(VSStageClearAssets *assets)
{
#ifdef NON_MATCHING
    u32 language;

    assets->mdlSonic  = gPlayerModelFile[CHARACTER_SONIC].fileData;
    assets->mdlBlaze  = gPlayerModelFile[CHARACTER_BLAZE].fileData;
    assets->aniPlayer = gPlayerMainAnimationFile.fileData;

    assets->archiveCourse = ArchiveFile__Load(aNarcCldmVsNarc, ARCHIVEFILE_ID_NONE, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_NONE, NULL);

    language = GetLanguageIndex();
    StageClear__LoadFiles(assets->archiveCourse, &assets->aniCourse, aCldmVsNsbca, &assets->sprCourse, aCldmVsBac, &assets->sprCourseCommon, aCldmVsCmnBac,
                          &assets->sprCourseText, VSStageClear__CourseSpriteFiles[language], &assets->drawState, aCldmVsBsd, NULL);

    assets->archiveTitle = ArchiveFile__Load(aNarcDmvsCmnNar, ARCHIVEFILE_ID_NONE, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_NONE, NULL);

    language = GetLanguageIndex();
    StageClear__LoadFiles(assets->archiveTitle, &assets->sprBackgroundUp, 1, &assets->sprBackgroundDown, 0, &assets->sprTitleCommon, aDmvsTitleBac, &assets->sprTitle,
                          VSStageClear__TitleSpriteFiles[language], &assets->sprCursor, aDmvsCursorBac, &assets->sprTime, aDmvsTimeBac, NULL);

    assets->archiveAnswer = ArchiveFile__Load(aNarcDmasVsNarc, ARCHIVEFILE_ID_NONE, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_NONE, NULL);

    language = GetLanguageIndex();
    StageClear__LoadFiles(assets->archiveAnswer, &assets->sprAnswer, aDmasVsBac, &assets->sprAnswerText, VSStageClear__AnswerSpriteFiles[language], NULL);
#else
    // clang-format off
	push {r4, lr}
	sub sp, #0x28
	mov r4, r0
	ldr r0, =gPlayerModelFile
	mov r2, #0
	ldr r1, [r0, #0]
	mov r3, r2
	str r1, [r4]
	ldr r0, [r0, #8]
	sub r1, r2, #1
	str r0, [r4, #4]
	ldr r0, =gPlayerMainAnimationFile
	ldr r0, [r0, #0]
	str r0, [r4, #8]
	ldr r0, =aNarcCldmVsNarc
	str r2, [sp]
	bl ArchiveFile__Load
	str r0, [r4, #0x4c]
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _0215AC60
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0215AC4C:
	.hword _0215AC58 - _0215AC4C - 2
	.hword _0215AC58 - _0215AC4C - 2
	.hword _0215AC58 - _0215AC4C - 2
	.hword _0215AC58 - _0215AC4C - 2
	.hword _0215AC58 - _0215AC4C - 2
	.hword _0215AC58 - _0215AC4C - 2
_0215AC58:
	bl RenderCore_GetLanguagePtr
	ldrb r1, [r0, #0]
	b _0215AC62
_0215AC60:
	mov r1, #1
_0215AC62:
	ldr r0, =aCldmVsBac
	mov r3, r4
	str r0, [sp]
	mov r0, r4
	add r0, #0x30
	str r0, [sp, #4]
	ldr r0, =aCldmVsCmnBac
	lsl r1, r1, #2
	str r0, [sp, #8]
	mov r0, r4
	add r0, #0x34
	str r0, [sp, #0xc]
	ldr r0, =0x0217E84C
	ldr r2, =aCldmVsNsbca
	ldr r0, [r0, r1]
	mov r1, r4
	str r0, [sp, #0x10]
	mov r0, r4
	add r0, #0x3c
	str r0, [sp, #0x14]
	ldr r0, =aCldmVsBsd
	add r1, #0x38
	str r0, [sp, #0x18]
	mov r0, #0
	str r0, [sp, #0x1c]
	ldr r0, [r4, #0x4c]
	add r3, #0x2c
	bl StageClear__LoadFiles
	mov r2, #0
	ldr r0, =aNarcDmvsCmnNar
	str r2, [sp]
	sub r1, r2, #1
	mov r3, r2
	bl ArchiveFile__Load
	str r0, [r4, #0x18]
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _0215ACD6
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0215ACC2:
	.hword _0215ACCE - _0215ACC2 - 2
	.hword _0215ACCE - _0215ACC2 - 2
	.hword _0215ACCE - _0215ACC2 - 2
	.hword _0215ACCE - _0215ACC2 - 2
	.hword _0215ACCE - _0215ACC2 - 2
	.hword _0215ACCE - _0215ACC2 - 2
_0215ACCE:
	bl RenderCore_GetLanguagePtr
	ldrb r2, [r0, #0]
	b _0215ACD8
_0215ACD6:
	mov r2, #1
_0215ACD8:
	mov r0, #0
	mov r1, r4
	str r0, [sp]
	add r1, #0x1c
	str r1, [sp, #4]
	ldr r1, =aDmvsTitleBac
	mov r3, r4
	str r1, [sp, #8]
	mov r1, r4
	add r1, #0x20
	str r1, [sp, #0xc]
	ldr r1, =0x0217E864
	lsl r2, r2, #2
	ldr r1, [r1, r2]
	mov r2, #1
	str r1, [sp, #0x10]
	mov r1, r4
	add r1, #0x24
	str r1, [sp, #0x14]
	ldr r1, =aDmvsCursorBac
	add r3, #0x14
	str r1, [sp, #0x18]
	mov r1, r4
	add r1, #0x28
	str r1, [sp, #0x1c]
	ldr r1, =aDmvsTimeBac
	str r1, [sp, #0x20]
	str r0, [sp, #0x24]
	mov r1, r4
	ldr r0, [r4, #0x18]
	add r1, #0x10
	bl StageClear__LoadFiles
	mov r2, #0
	ldr r0, =aNarcDmasVsNarc
	str r2, [sp]
	sub r1, r2, #1
	mov r3, r2
	bl ArchiveFile__Load
	str r0, [r4, #0x40]
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _0215AD54
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0215AD40:
	.hword _0215AD4C - _0215AD40 - 2
	.hword _0215AD4C - _0215AD40 - 2
	.hword _0215AD4C - _0215AD40 - 2
	.hword _0215AD4C - _0215AD40 - 2
	.hword _0215AD4C - _0215AD40 - 2
	.hword _0215AD4C - _0215AD40 - 2
_0215AD4C:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	b _0215AD56
_0215AD54:
	mov r0, #1
_0215AD56:
	lsl r1, r0, #2
	ldr r0, =0x0217E87C
	ldr r2, =aDmasVsBac
	ldr r0, [r0, r1]
	mov r1, r4
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	ldr r0, [r4, #0x40]
	add r4, #0x48
	add r1, #0x44
	mov r3, r4
	bl StageClear__LoadFiles
	add sp, #0x28
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Frees the screen's archives.
NONMATCH_FUNC void VSStageClear__ReleaseAssets(VSStageClearAssets *assets)
{
#ifdef NON_MATCHING
    HeapFree(HEAP_USER, assets->archiveCourse);
    HeapFree(HEAP_USER, assets->archiveTitle);
    HeapFree(HEAP_USER, assets->archiveAnswer);
    MI_CpuClear16(assets, sizeof(VSStageClearAssets));
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x4c]
	bl _FreeHEAP_USER
	ldr r0, [r4, #0x18]
	bl _FreeHEAP_USER
	ldr r0, [r4, #0x40]
	bl _FreeHEAP_USER
	mov r0, #0
	mov r1, r4
	mov r2, #0x50
	bl MIi_CpuClear16
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Reads how the match went and who won it.
NONMATCH_FUNC void VSStageClear__InitResult(VSStageClear *work)
{
    VSStageClearResult *result = &work->result;

#ifdef NON_MATCHING
    if (gameState.vsBattleType == VSBATTLE_RINGS)
    {
        s32 rings;

        result->battleType = VSBATTLE_RINGS;

        rings          = MATH_CLAMP(playerGameStatus.vsGoalPacket[0].rings, 0, RINGS_MAX);
        result->score1 = rings;

        rings          = MATH_CLAMP(playerGameStatus.vsGoalPacket[1].rings, 0, RINGS_MAX);
        result->score2 = rings;
    }
    else
    {
        u32 time;

        result->battleType = VSBATTLE_RACE;

        time = playerGameStatus.vsGoalPacket[0].time;
        if (time > TIME_MAX)
            time = TIME_MAX;
        result->score1 = time;

        time = playerGameStatus.vsGoalPacket[1].time;
        if (time > TIME_MAX)
            time = TIME_MAX;
        result->score2 = time;
    }

    if (gameState.vsBattleResult == 1)
        result->outcome = OUTCOME_WIN;
    else if (gameState.vsBattleResult == 2)
        result->outcome = OUTCOME_LOSS;
    else
        result->outcome = OUTCOME_DRAW;

    if (result->outcome == OUTCOME_DRAW)
    {
        result->winner = WINNER_NONE;
    }
    else
    {
        switch (gameState.characterID[0])
        {
            case CHARACTER_SONIC:
                if (result->outcome == OUTCOME_WIN)
                    result->winner = WINNER_PLAYER2;
                else
                    result->winner = WINNER_PLAYER1;
                break;

            case CHARACTER_BLAZE:
                if (result->outcome == OUTCOME_WIN)
                    result->winner = WINNER_PLAYER1;
                else
                    result->winner = WINNER_PLAYER2;
                break;
        }
    }
#else
    // clang-format off
	push {r3, r4}
	ldr r1, =gameState
	add r0, #0x50
	ldr r3, [r1, #0x20]
	ldr r2, =playerGameStatus
	cmp r3, #1
	bne _0215AE1C
	mov r3, #1
	str r3, [r0]
	mov r3, #0x98
	ldrsh r4, [r2, r3]
	cmp r4, #0
	bge _0215ADFA
	mov r4, #0
	b _0215AE02
_0215ADFA:
	ldr r3, =0x000003E7
	cmp r4, r3
	ble _0215AE02
	mov r4, r3
_0215AE02:
	str r4, [r0, #0xc]
	mov r3, #0x9c
	ldrsh r3, [r2, r3]
	cmp r3, #0
	bge _0215AE10
	mov r3, #0
	b _0215AE18
_0215AE10:
	ldr r2, =0x000003E7
	cmp r3, r2
	ble _0215AE18
	mov r3, r2
_0215AE18:
	str r3, [r0, #0x10]
	b _0215AE3E
_0215AE1C:
	mov r3, #0
	str r3, [r0]
	mov r3, r2
	add r3, #0x98
	ldr r4, [r3, #0]
	ldr r3, =0x00008C9F
	cmp r4, r3
	bls _0215AE2E
	mov r4, r3
_0215AE2E:
	str r4, [r0, #0xc]
	add r2, #0x9c
	ldr r3, [r2, #0]
	ldr r2, =0x00008C9F
	cmp r3, r2
	bls _0215AE3C
	mov r3, r2
_0215AE3C:
	str r3, [r0, #0x10]
_0215AE3E:
	ldr r1, [r1, #0x1c]
	cmp r1, #1
	bne _0215AE4A
	mov r1, #1
	str r1, [r0, #4]
	b _0215AE58
_0215AE4A:
	cmp r1, #2
	bne _0215AE54
	mov r1, #0
	str r1, [r0, #4]
	b _0215AE58
_0215AE54:
	mov r1, #2
	str r1, [r0, #4]
_0215AE58:
	ldr r2, [r0, #4]
	cmp r2, #2
	bne _0215AE66
	mov r1, #2
	str r1, [r0, #8]
	pop {r3, r4}
	bx lr
_0215AE66:
	ldr r1, =gameState
	ldr r1, [r1, #4]
	cmp r1, #0
	beq _0215AE76
	cmp r1, #1
	beq _0215AE8A
	pop {r3, r4}
	bx lr
_0215AE76:
	cmp r2, #1
	bne _0215AE82
	mov r1, #1
	str r1, [r0, #8]
	pop {r3, r4}
	bx lr
_0215AE82:
	mov r1, #0
	str r1, [r0, #8]
	pop {r3, r4}
	bx lr
_0215AE8A:
	cmp r2, #1
	bne _0215AE96
	mov r1, #0
	str r1, [r0, #8]
	pop {r3, r4}
	bx lr
_0215AE96:
	mov r1, #1
	str r1, [r0, #8]
	pop {r3, r4}
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The result has nothing to free.
NONMATCH_FUNC void VSStageClear__ReleaseResult(VSStageClear *work)
{
#ifdef NON_MATCHING

#else
    // clang-format off
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up both screens' backgrounds, the title and the players' plates.
NONMATCH_FUNC void VSStageClearModeHeader__Create(VSStageClear *work)
{
#ifdef NON_MATCHING
    VSStageClearModeHeader *header = &work->header;
    Background background;
    void *file;
    void *titleFile;
    u16 anim;
    u32 flags;
    u8 first;
    u8 second;

    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_3, GX_BG0_AS_3D);
    GXS_SetGraphicsMode(GX_BGMODE_3);

    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7800, GX_BG_CHARBASE_0x0c000, GX_BG_EXTPLTT_23);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7000, GX_BG_CHARBASE_0x04000);
    renderCoreGFXControlA.bgPosition[0].x = renderCoreGFXControlA.bgPosition[0].y = renderCoreGFXControlA.bgPosition[1].x = renderCoreGFXControlA.bgPosition[1].y =
        renderCoreGFXControlA.bgPosition[2].x = renderCoreGFXControlA.bgPosition[2].y = 0;
    G2_SetBG1Priority(0);
    G2_SetBG0Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(3);
    GX_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ);

    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7800, GX_BG_CHARBASE_0x0c000, GX_BG_EXTPLTT_23);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7000, GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_23);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6800, GX_BG_CHARBASE_0x08000);
    renderCoreGFXControlB.bgPosition[0].x = renderCoreGFXControlB.bgPosition[0].y = renderCoreGFXControlB.bgPosition[1].x = renderCoreGFXControlB.bgPosition[1].y =
        renderCoreGFXControlB.bgPosition[2].x = renderCoreGFXControlB.bgPosition[2].y = 0;
    G2S_SetBG0Priority(0);
    G2S_SetBG2Priority(1);
    G2S_SetBG1Priority(2);
    G2S_SetBG3Priority(3);
    GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ);

    file = work->assets.sprBackgroundDown;
    InitBackground(&background, file, BACKGROUND_FLAG_LOAD_ALL, TRUE, BACKGROUND_0, 32, 24);
    DrawBackground(&background);
    InitBackground(&background, file, BACKGROUND_FLAG_LOAD_ALL, FALSE, BACKGROUND_1, 32, 24);
    background.position.y = HW_LCD_HEIGHT;
    DrawBackground(&background);

    file = work->assets.sprBackgroundUp;
    InitBackground(&background, file, BACKGROUND_FLAG_LOAD_ALL, TRUE, BACKGROUND_1, 32, 32);
    DrawBackground(&background);
    InitBackground(&background, file, BACKGROUND_FLAG_LOAD_ALL, FALSE, BACKGROUND_2, 32, 32);
    DrawBackground(&background);

    titleFile = work->assets.sprTitleCommon;
    SpriteUnknown__InitAnimator(&header->animators[0], titleFile, 1, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, TRUE,
                                SpriteUnknown__GetSpriteSizeFromAnim(titleFile, TRUE, 1), 15, SPRITE_PRIORITY_0, SPRITE_ORDER_1);
    AnimatorSprite__ProcessAnimation(&header->animators[0], NULL, NULL);
    header->animators[0].flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;

    SpriteUnknown__InitAnimator(&header->animators[1], titleFile, 0, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, TRUE,
                                SpriteUnknown__GetSpriteSizeFromAnim(titleFile, TRUE, 0), 14, SPRITE_PRIORITY_0, SPRITE_ORDER_2);
    AnimatorSprite__ProcessAnimation(&header->animators[1], NULL, NULL);
    header->animators[1].flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;

    file = work->assets.sprTitle;
    anim = gameState.vsBattleType == VSBATTLE_RACE ? 0 : 1;
    SpriteUnknown__InitAnimator(&header->animators[2], file, anim, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, TRUE,
                                SpriteUnknown__GetSpriteSizeFromAnim(file, TRUE, anim), 13, SPRITE_PRIORITY_0, SPRITE_ORDER_0);
    header->animators[2].pos.x = 24;
    header->animators[2].pos.y = 6;
    AnimatorSprite__ProcessAnimation(&header->animators[2], NULL, NULL);
    header->animators[2].flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;

    if (VSRoomManager__IsHost())
    {
        first  = 0;
        second = 1;
    }
    else
    {
        first  = 1;
        second = 0;
    }

    switch (VSRoomManager__GetUsingNetwork())
    {
        case 0:
        case 1:
            flags = 6;
            VSState__AllocAssets(flags);
            VSState__LoadAssets(flags, 1, 2, 0);
            VSState__InitText(&work->font, 2, 0, 1);
            VSState__SetPlayerInfo(first, 0);
            VSState__SetPlayerInfoEx(second, VSRoomManager__GetOpponentName(), VSRoomManager__GetOpponentNameLength(), 0);
            break;

        case 2: // only online play
            flags = 7;
            VSState__AllocAssets(flags);
            VSState__LoadAssets(flags, 1, 2, 0);
            VSState__InitText(&work->font, 2, 0, 1);
            VSState__SetPlayerInfo(0, SaveGame__GetOnlineScore());
            VSState__SetPlayerInfoEx(1, VSRoomManager__GetOpponentName(), VSRoomManager__GetOpponentNameLength(), VSRoomManager__GetOpponentScore());
            break;
    }

    VSState__InitSprites(flags);

    header->tasks[0] = TaskCreateNoWork(VSStageClearModeHeader__Main1, NULL, TASK_FLAG_NONE, 0, PRIORITY_PART_UPDATE(0), TASK_GROUP(0), "VSStageClearModeHeader1");
    header->tasks[1] = TaskCreateNoWork(VSStageClearModeHeader__Main2, NULL, TASK_FLAG_NONE, 0, PRIORITY_PART_DRAW(0), TASK_GROUP(0), "VSStageClearModeHeader2");
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x64
	mov r4, r0
	mov r0, #1
	mov r6, r4
	mov r1, #3
	mov r2, r0
	add r6, #0x64
	bl GX_SetGraphicsMode
	mov r0, #3
	bl GXS_SetGraphicsMode
	ldr r5, =0x0400000A
	mov r0, #0x43
	ldrh r1, [r5, #0]
	ldr r2, =0x00000E04
	sub r3, r5, #2
	and r1, r0
	ldr r0, =0x00002F0C
	orr r0, r1
	strh r0, [r5]
	ldrh r1, [r5, #2]
	mov r0, #0x43
	and r0, r1
	orr r0, r2
	strh r0, [r5, #2]
	ldr r1, =renderCoreGFXControlA
	mov r0, #0
	strh r0, [r1, #0xa]
	ldrh r0, [r1, #0xa]
	strh r0, [r1, #8]
	strh r0, [r1, #6]
	strh r0, [r1, #4]
	strh r0, [r1, #2]
	strh r0, [r1]
	ldrh r0, [r5, #0]
	mov r1, #3
	bic r0, r1
	strh r0, [r5]
	ldrh r7, [r3, #0]
	mov r0, #1
	bic r7, r1
	orr r0, r7
	strh r0, [r3]
	ldrh r3, [r5, #2]
	mov r0, #2
	bic r3, r1
	orr r0, r3
	strh r0, [r5, #2]
	ldrh r3, [r5, #4]
	mov r0, #3
	bic r3, r1
	orr r0, r3
	strh r0, [r5, #4]
	lsl r0, r2, #0x18
	ldr r5, [r0, #0]
	ldr r3, =0xFFFFE0FF
	sub r2, #0xfc
	and r5, r3
	mov r3, #0x17
	lsl r3, r3, #8
	orr r3, r5
	str r3, [r0]
	ldr r0, =0x04001008
	mov r3, #0x43
	ldrh r5, [r0, #0]
	and r5, r3
	ldr r3, =0x00002F0C
	orr r3, r5
	strh r3, [r0]
	ldrh r5, [r0, #2]
	mov r3, #0x43
	and r5, r3
	ldr r3, =0x00002E04
	orr r3, r5
	strh r3, [r0, #2]
	ldrh r5, [r0, #4]
	mov r3, #0x43
	and r3, r5
	orr r2, r3
	strh r2, [r0, #4]
	ldr r3, =renderCoreGFXControlB
	mov r2, #0
	strh r2, [r3, #0xa]
	ldrh r2, [r3, #0xa]
	strh r2, [r3, #8]
	strh r2, [r3, #6]
	strh r2, [r3, #4]
	ldrh r2, [r3, #4]
	strh r2, [r3, #2]
	strh r2, [r3]
	ldrh r2, [r0, #0]
	bic r2, r1
	strh r2, [r0]
	ldrh r3, [r0, #4]
	mov r2, #1
	bic r3, r1
	orr r2, r3
	strh r2, [r0, #4]
	ldrh r3, [r0, #2]
	mov r2, #2
	bic r3, r1
	orr r2, r3
	strh r2, [r0, #2]
	ldrh r2, [r0, #6]
	mov r3, #1
	bic r2, r1
	mov r1, #3
	orr r1, r2
	strh r1, [r0, #6]
	sub r0, #8
	ldr r2, [r0, #0]
	ldr r1, =0xFFFFE0FF
	and r2, r1
	mov r1, #0x17
	lsl r1, r1, #8
	orr r1, r2
	str r1, [r0]
	ldr r5, [r4, #0x14]
	mov r0, #0
	str r0, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	mov r0, #0x18
	str r0, [sp, #8]
	add r0, sp, #0x1c
	mov r1, r5
	mov r2, #0x38
	bl InitBackground
	add r0, sp, #0x1c
	bl DrawBackground
	mov r0, #1
	str r0, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	mov r0, #0x18
	str r0, [sp, #8]
	add r0, sp, #0x1c
	mov r1, r5
	mov r2, #0x38
	mov r3, #0
	bl InitBackground
	mov r0, #0xc0
	str r0, [sp, #0x28]
	add r0, sp, #0x1c
	bl DrawBackground
	ldr r5, [r4, #0x10]
	mov r3, #1
	str r3, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	str r0, [sp, #8]
	add r0, sp, #0x1c
	mov r1, r5
	mov r2, #0x38
	bl InitBackground
	add r0, sp, #0x1c
	bl DrawBackground
	mov r0, #2
	str r0, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	str r0, [sp, #8]
	add r0, sp, #0x1c
	mov r1, r5
	mov r2, #0x38
	mov r3, #0
	bl InitBackground
	add r0, sp, #0x1c
	bl DrawBackground
	ldr r7, [r4, #0x1c]
	mov r1, #1
	mov r5, r6
	mov r0, r7
	mov r2, r1
	add r5, #8
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r2, #1
	str r2, [sp]
	str r0, [sp, #4]
	mov r0, #0xf
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, r5
	mov r1, r7
	lsl r3, r2, #0xb
	str r2, [sp, #0x10]
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, [r5, #0x3c]
	mov r0, #8
	orr r0, r1
	str r0, [r5, #0x3c]
	mov r5, r6
	mov r0, r7
	mov r1, #1
	mov r2, #0
	add r5, #0x6c
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r1, #1
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #0xe
	str r0, [sp, #8]
	mov r2, #0
	str r2, [sp, #0xc]
	mov r3, #2
	str r3, [sp, #0x10]
	mov r0, r5
	mov r1, r7
	lsl r3, r3, #0xa
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, [r5, #0x3c]
	mov r0, #8
	orr r0, r1
	str r0, [r5, #0x3c]
	mov r5, r6
	ldr r7, [r4, #0x20]
	add r5, #0xd0
	bl VSStageClear__IsRace
	cmp r0, #0
	bne _0215B0A4
	mov r0, #1
	b _0215B0A6
_0215B0A4:
	mov r0, #0
_0215B0A6:
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x18]
	ldr r2, [sp, #0x18]
	mov r0, r7
	mov r1, #1
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r3, #1
	str r3, [sp]
	str r0, [sp, #4]
	mov r0, #0xd
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	ldr r2, [sp, #0x18]
	mov r0, r5
	mov r1, r7
	lsl r3, r3, #0xb
	bl SpriteUnknown__InitAnimator
	mov r0, #0x18
	strh r0, [r5, #8]
	mov r0, #6
	mov r1, #0
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, [r5, #0x3c]
	mov r0, #8
	orr r0, r1
	str r0, [r5, #0x3c]
	bl VSRoomManager__IsHost
	cmp r0, #0
	beq _0215B0FA
	mov r7, #0
	mov r5, #1
	b _0215B0FE
_0215B0FA:
	mov r7, #1
	mov r5, #0
_0215B0FE:
	bl VSRoomManager__GetUsingNetwork
	cmp r0, #0
	beq _0215B110
	cmp r0, #1
	beq _0215B110
	cmp r0, #2
	beq _0215B156
	b _0215B1A0
_0215B110:
	mov r0, #6
	str r0, [sp, #0x14]
	bl VSState__AllocAssets
	mov r0, #6
	mov r1, #1
	mov r2, #2
	mov r3, #0
	bl VSState__LoadAssets
	ldr r0, =0x0000183C
	mov r1, #2
	add r0, r4, r0
	mov r2, #0
	mov r3, #1
	bl VSState__InitText
	lsl r0, r7, #0x18
	lsr r0, r0, #0x18
	mov r1, #0
	bl VSState__SetPlayerInfo
	bl VSRoomManager__GetOpponentName
	mov r4, r0
	bl VSRoomManager__GetOpponentNameLength
	mov r2, r0
	lsl r0, r5, #0x18
	lsr r0, r0, #0x18
	mov r1, r4
	mov r3, #0
	bl VSState__SetPlayerInfoEx
	b _0215B1A0
_0215B156:
	mov r0, #7
	str r0, [sp, #0x14]
	bl VSState__AllocAssets
	mov r0, #7
	mov r1, #1
	mov r2, #2
	mov r3, #0
	bl VSState__LoadAssets
	ldr r0, =0x0000183C
	mov r1, #2
	add r0, r4, r0
	mov r2, #0
	mov r3, #1
	bl VSState__InitText
	bl SaveGame__GetOnlineScore
	mov r1, r0
	mov r0, #0
	bl VSState__SetPlayerInfo
	bl VSRoomManager__GetOpponentName
	mov r4, r0
	bl VSRoomManager__GetOpponentNameLength
	mov r5, r0
	bl VSRoomManager__GetOpponentScore
	mov r3, r0
	mov r0, #1
	mov r1, r4
	mov r2, r5
	bl VSState__SetPlayerInfoEx
_0215B1A0:
	ldr r0, [sp, #0x14]
	bl VSState__InitSprites
	mov r1, #0
	ldr r0, =0x00002042
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageClearModeHeader__Main1
	str r1, [sp, #8]
	mov r3, r1
	bl TaskCreate_
	mov r1, #0
	str r0, [r6]
	ldr r0, =0x00002082
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageClearModeHeader__Main2
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	str r0, [r6, #4]
	add sp, #0x64
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the header and sets the screens' mode back.
NONMATCH_FUNC void VSStageClearModeHeader__Destroy(VSStageClear *work)
{
#ifdef NON_MATCHING
    VSStageClearModeHeader *header = &work->header;

    VSState__ReleaseAssets();
    AnimatorSprite__Release(&header->animators[0]);
    AnimatorSprite__Release(&header->animators[1]);
    AnimatorSprite__Release(&header->animators[2]);
    DestroyTaskPair(header->tasks);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_5, GX_BG0_AS_3D);
    GXS_SetGraphicsMode(GX_BGMODE_5);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	mov r4, r5
	add r4, #0x64
	bl VSState__ReleaseAssets
	mov r0, r4
	add r0, #8
	bl AnimatorSprite__Release
	mov r0, r4
	add r0, #0x6c
	bl AnimatorSprite__Release
	mov r0, r4
	add r0, #0xd0
	bl AnimatorSprite__Release
	ldr r0, [r5, #0x64]
	cmp r0, #0
	beq _0215B23A
	bl DestroyTask
_0215B23A:
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _0215B244
	bl DestroyTask
_0215B244:
	mov r0, #1
	mov r1, #5
	mov r2, r0
	bl GX_SetGraphicsMode
	mov r0, #5
	bl GXS_SetGraphicsMode
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the two characters, the winner's cheering, and their signs.
NONMATCH_FUNC void VSStageClearPlayers__Create(VSStageClear *work)
{
#ifdef NON_MATCHING
    VSStageClearPlayers *players = &work->players;
    void *mdlSonic               = work->assets.mdlSonic;
    void *mdlBlaze               = work->assets.mdlBlaze;
    void *aniCourse              = work->assets.aniCourse;
    void *drawState              = work->assets.drawState;
    void *sprite;
    u32 animSonic;
    u32 animBlaze;
    u32 animOther;
    u32 side;

    switch (work->result.winner)
    {
        case WINNER_PLAYER1:
            animBlaze = 2;
            animSonic = 1;
            animOther = 4;
            break;

        case WINNER_PLAYER2:
            animBlaze = 3;
            animSonic = 0;
            animOther = 5;
            break;

        case WINNER_NONE:
            animBlaze = 3;
            animSonic = 1;
            animOther = 5;
            break;
    }

    AnimatorMDL__Init(&players->models[0], ANIMATOR_FLAG_NONE);
    AnimatorMDL__SetResource(&players->models[0], mdlSonic, 0, FALSE, FALSE);
    AnimatorMDL__SetAnimation(&players->models[0], B3D_ANIM_JOINT_ANIM, aniCourse, animSonic, NULL);
    players->models[0].work.scale.x = players->models[0].work.scale.y = players->models[0].work.scale.z = MODEL_SCALE;

    AnimatorMDL__Init(&players->models[1], ANIMATOR_FLAG_NONE);
    AnimatorMDL__SetResource(&players->models[1], mdlBlaze, 0, FALSE, FALSE);
    AnimatorMDL__SetAnimation(&players->models[1], B3D_ANIM_JOINT_ANIM, aniCourse, animBlaze, NULL);
    players->models[1].work.scale.x = players->models[1].work.scale.y = players->models[1].work.scale.z = MODEL_SCALE;

    AnimatorMDL__Init(&players->models[2], ANIMATOR_FLAG_NONE);
    AnimatorMDL__SetResource(&players->models[2], mdlBlaze, 2, FALSE, FALSE);
    AnimatorMDL__SetAnimation(&players->models[2], B3D_ANIM_JOINT_ANIM, aniCourse, animOther, NULL);
    players->models[2].work.scale.x = players->models[2].work.scale.y = players->models[2].work.scale.z = MODEL_SCALE;

    LoadDrawState(drawState, DRAWSTATE_EVERYTHING);

    sprite = work->assets.sprCourse;
    InitSprite(&players->animators[0], sprite, 24, ANIMATOR_FLAG_NONE, SPRITE_PRIORITY_2, SPRITE_ORDER_30);
    players->animators[0].cParam.palette = 1;
    players->animators[0].spriteType     = GX_OAM_MODE_XLU;
    AnimatorSprite__ProcessAnimation(&players->animators[0], NULL, NULL);

    InitSprite(&players->animators[1], sprite, 25, ANIMATOR_FLAG_NONE, SPRITE_PRIORITY_2, SPRITE_ORDER_30);
    players->animators[1].cParam.palette = 2;
    players->animators[1].spriteType     = GX_OAM_MODE_XLU;
    AnimatorSprite__ProcessAnimation(&players->animators[1], NULL, NULL);

    // which side this console's player is on
    switch (gameState.characterID[0])
    {
        case CHARACTER_SONIC:
            if (VSRoomManager__GetUsingNetwork() == 2)
                side = 0;
            else if (VSRoomManager__IsHost())
                side = 0;
            else
                side = 1;
            break;

        case CHARACTER_BLAZE:
            if (VSRoomManager__GetUsingNetwork() == 2)
                side = 1;
            else if (VSRoomManager__IsHost())
                side = 1;
            else
                side = 0;
            break;
    }

    switch (side)
    {
        case 0:
            players->models[0].work.translation.x = 0;
            players->models[0].work.translation.y = PLAYER_Y;
            players->models[0].work.translation.z = -PLAYER_Z;
            MTX_RotY33(players->models[0].work.rotation.nnMtx, SinFX(PLAYER_ANGLE), CosFX(PLAYER_ANGLE));

            players->models[1].work.translation.x = 0;
            players->models[1].work.translation.y = PLAYER_Y;
            players->models[1].work.translation.z = PLAYER_Z;
            MTX_RotY33(players->models[1].work.rotation.nnMtx, SinFX((u16)-PLAYER_ANGLE), CosFX((u16)-PLAYER_ANGLE));

            players->models[2].work.translation.x = 0;
            players->models[2].work.translation.y = PLAYER_Y;
            players->models[2].work.translation.z = PLAYER_Z;
            RenderCore_CPUCopy(&players->models[1].work.rotation, &players->models[2].work.rotation, sizeof(players->models[2].work.rotation));

            players->animators[0].pos.x = 8;
            players->animators[0].pos.y = 112;
            players->animators[1].pos.x = 248;
            players->animators[1].pos.y = 112;
            players->animators[1].flags |= ANIMATOR_FLAG_FLIP_X;
            break;

        case 1:
            players->models[0].work.translation.x = 0;
            players->models[0].work.translation.y = PLAYER_Y;
            players->models[0].work.translation.z = PLAYER_Z;
            MTX_RotY33(players->models[0].work.rotation.nnMtx, SinFX((u16)-PLAYER_ANGLE), CosFX((u16)-PLAYER_ANGLE));

            players->models[1].work.translation.x = 0;
            players->models[1].work.translation.y = PLAYER_Y;
            players->models[1].work.translation.z = -PLAYER_Z;
            MTX_RotY33(players->models[1].work.rotation.nnMtx, SinFX(PLAYER_ANGLE), CosFX(PLAYER_ANGLE));

            players->models[2].work.translation.x = 0;
            players->models[2].work.translation.y = PLAYER_Y;
            players->models[2].work.translation.z = -PLAYER_Z;
            RenderCore_CPUCopy(&players->models[1].work.rotation, &players->models[2].work.rotation, sizeof(players->models[2].work.rotation));

            players->animators[0].pos.x = 248;
            players->animators[0].pos.y = 112;
            players->animators[0].flags |= ANIMATOR_FLAG_FLIP_X;
            players->animators[1].pos.x = 8;
            players->animators[1].pos.y = 112;
            break;
    }

    players->tasks[0] = TaskCreateNoWork(VSStageClearPlayers__Main1, NULL, TASK_FLAG_NONE, 0, PRIORITY_PART_UPDATE(1), TASK_GROUP(0), "VSStageClearPlayers1");
    players->tasks[1] = TaskCreateNoWork(VSStageClearPlayers__Main2, NULL, TASK_FLAG_NONE, 0, PRIORITY_PART_DRAW(1), TASK_GROUP(0), "VSStageClearPlayers2");
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x38
	mov r1, #0x67
	lsl r1, r1, #2
	str r0, [sp, #0x1c]
	add r4, r0, r1
	ldr r0, [r0, #0]
	str r0, [sp, #0x34]
	ldr r0, [sp, #0x1c]
	ldr r0, [r0, #4]
	str r0, [sp, #0x30]
	ldr r0, [sp, #0x1c]
	ldr r0, [r0, #0x38]
	str r0, [sp, #0x2c]
	ldr r0, [sp, #0x1c]
	ldr r0, [r0, #0x3c]
	str r0, [sp, #0x28]
	ldr r0, [sp, #0x1c]
	ldr r0, [r0, #0x58]
	cmp r0, #0
	beq _0215B298
	cmp r0, #1
	beq _0215B28C
	cmp r0, #2
	beq _0215B2A4
	b _0215B2AE
_0215B28C:
	mov r0, #3
	str r0, [sp, #0x24]
	mov r0, #5
	mov r7, #0
	str r0, [sp, #0x20]
	b _0215B2AE
_0215B298:
	mov r0, #2
	str r0, [sp, #0x24]
	mov r0, #4
	mov r7, #1
	str r0, [sp, #0x20]
	b _0215B2AE
_0215B2A4:
	mov r0, #3
	str r0, [sp, #0x24]
	mov r0, #5
	mov r7, #1
	str r0, [sp, #0x20]
_0215B2AE:
	mov r6, r4
	add r6, #8
	mov r0, r6
	mov r1, #0
	bl AnimatorMDL__Init
	mov r2, #0
	ldr r1, [sp, #0x34]
	mov r0, r6
	mov r3, r2
	str r2, [sp]
	bl AnimatorMDL__SetResource
	mov r1, #0
	ldr r2, [sp, #0x2c]
	mov r0, r6
	mov r3, r7
	str r1, [sp]
	bl AnimatorMDL__SetAnimation
	ldr r0, =0x00000CCC
	mov r1, #0
	str r0, [r6, #0x20]
	str r0, [r6, #0x1c]
	str r0, [r6, #0x18]
	mov r0, #0x53
	lsl r0, r0, #2
	add r6, r4, r0
	mov r0, r6
	bl AnimatorMDL__Init
	mov r2, #0
	ldr r1, [sp, #0x30]
	mov r0, r6
	mov r3, r2
	str r2, [sp]
	bl AnimatorMDL__SetResource
	mov r1, #0
	ldr r2, [sp, #0x2c]
	ldr r3, [sp, #0x24]
	mov r0, r6
	str r1, [sp]
	bl AnimatorMDL__SetAnimation
	ldr r0, =0x00000CCC
	mov r1, #0
	str r0, [r6, #0x20]
	str r0, [r6, #0x1c]
	str r0, [r6, #0x18]
	mov r0, #0x29
	lsl r0, r0, #4
	add r6, r4, r0
	mov r0, r6
	bl AnimatorMDL__Init
	mov r3, #0
	ldr r1, [sp, #0x30]
	mov r0, r6
	mov r2, #2
	str r3, [sp]
	bl AnimatorMDL__SetResource
	mov r1, #0
	ldr r2, [sp, #0x2c]
	ldr r3, [sp, #0x20]
	mov r0, r6
	str r1, [sp]
	bl AnimatorMDL__SetAnimation
	ldr r0, =0x00000CCC
	ldr r1, =0x001FFFFF
	str r0, [r6, #0x20]
	str r0, [r6, #0x1c]
	str r0, [r6, #0x18]
	ldr r0, [sp, #0x28]
	bl LoadDrawState
	ldr r0, [sp, #0x1c]
	mov r1, #0x18
	ldr r7, [r0, #0x2c]
	mov r0, #0xf5
	lsl r0, r0, #2
	add r6, r4, r0
	mov r0, r7
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #2
	str r0, [sp, #0x14]
	mov r0, #0x1e
	str r0, [sp, #0x18]
	mov r0, r6
	mov r1, r7
	mov r2, #0x18
	bl AnimatorSprite__Init
	mov r0, r6
	mov r1, #1
	add r0, #0x50
	strh r1, [r0]
	str r1, [r6, #0x58]
	mov r1, #0
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, =0x00000438
	mov r1, #0x19
	add r6, r4, r0
	mov r0, r7
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #2
	str r0, [sp, #0x14]
	mov r0, #0x1e
	str r0, [sp, #0x18]
	mov r0, r6
	mov r1, r7
	mov r2, #0x19
	bl AnimatorSprite__Init
	mov r0, r6
	mov r1, #2
	add r0, #0x50
	strh r1, [r0]
	mov r0, #1
	mov r1, #0
	str r0, [r6, #0x58]
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, =gameState
	ldr r0, [r0, #4]
	cmp r0, #0
	beq _0215B3F0
	cmp r0, #1
	beq _0215B40C
	b _0215B426
_0215B3F0:
	bl VSRoomManager__GetUsingNetwork
	cmp r0, #2
	bne _0215B3FC
	mov r5, #0
	b _0215B426
_0215B3FC:
	bl VSRoomManager__IsHost
	cmp r0, #0
	beq _0215B408
	mov r5, #0
	b _0215B426
_0215B408:
	mov r5, #1
	b _0215B426
_0215B40C:
	bl VSRoomManager__GetUsingNetwork
	cmp r0, #2
	bne _0215B418
	mov r5, #1
	b _0215B426
_0215B418:
	bl VSRoomManager__IsHost
	cmp r0, #0
	beq _0215B424
	mov r5, #1
	b _0215B426
_0215B424:
	mov r5, #0
_0215B426:
	cmp r5, #0
	beq _0215B430
	cmp r5, #1
	beq _0215B4BC
	b _0215B546
_0215B430:
	mov r0, r4
	add r0, #8
	mov r1, #0
	str r1, [r0, #0x48]
	mov r1, #0xe
	lsl r1, r1, #0xa
	str r1, [r0, #0x4c]
	ldr r1, =0xFFFFACCD
	ldr r3, =FX_SinCosTable_+0x000001C0
	str r1, [r0, #0x50]
	mov r1, #4
	mov r2, #6
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	add r0, #0x24
	bl MTX_RotY33_
	mov r0, #0x53
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0
	str r1, [r0, #0x48]
	mov r1, #0xe
	lsl r1, r1, #0xa
	str r1, [r0, #0x4c]
	ldr r1, =0x00005333
	ldr r3, =FX_SinCosTable_+0x00003E00
	str r1, [r0, #0x50]
	mov r1, #0x38
	mov r2, #0x3a
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	add r0, #0x24
	bl MTX_RotY33_
	mov r1, #0x29
	lsl r1, r1, #4
	add r2, r4, r1
	mov r0, #0
	str r0, [r2, #0x48]
	mov r0, #0xe
	lsl r0, r0, #0xa
	str r0, [r2, #0x4c]
	ldr r0, =0x00005333
	add r1, #0x24
	str r0, [r2, #0x50]
	mov r0, #0x17
	lsl r0, r0, #4
	add r0, r4, r0
	add r1, r4, r1
	mov r2, #0x24
	bl RenderCore_CPUCopy
	mov r0, #0xf5
	lsl r0, r0, #2
	add r2, r4, r0
	mov r1, #8
	strh r1, [r2, #8]
	mov r1, #0x70
	add r0, #0x64
	strh r1, [r2, #0xa]
	add r2, r4, r0
	mov r0, #0xf8
	strh r0, [r2, #8]
	strh r1, [r2, #0xa]
	ldr r1, [r2, #0x3c]
	mov r0, #0x80
	orr r0, r1
	str r0, [r2, #0x3c]
	b _0215B546
_0215B4BC:
	mov r0, r4
	add r0, #8
	mov r1, #0
	str r1, [r0, #0x48]
	mov r1, #0xe
	lsl r1, r1, #0xa
	str r1, [r0, #0x4c]
	ldr r1, =0x00005333
	ldr r3, =FX_SinCosTable_+0x00003E00
	str r1, [r0, #0x50]
	mov r1, #0x38
	mov r2, #0x3a
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	add r0, #0x24
	bl MTX_RotY33_
	mov r0, #0x53
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0
	str r1, [r0, #0x48]
	mov r1, #0xe
	lsl r1, r1, #0xa
	str r1, [r0, #0x4c]
	ldr r1, =0xFFFFACCD
	ldr r3, =FX_SinCosTable_+0x000001C0
	str r1, [r0, #0x50]
	mov r1, #4
	mov r2, #6
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	add r0, #0x24
	bl MTX_RotY33_
	mov r1, #0x29
	lsl r1, r1, #4
	add r2, r4, r1
	mov r0, #0
	str r0, [r2, #0x48]
	mov r0, #0xe
	lsl r0, r0, #0xa
	str r0, [r2, #0x4c]
	ldr r0, =0xFFFFACCD
	add r1, #0x24
	str r0, [r2, #0x50]
	mov r0, #0x17
	lsl r0, r0, #4
	add r0, r4, r0
	add r1, r4, r1
	mov r2, #0x24
	bl RenderCore_CPUCopy
	mov r3, #0xf5
	lsl r3, r3, #2
	add r1, r4, r3
	mov r0, #0xf8
	strh r0, [r1, #8]
	mov r0, #0x70
	strh r0, [r1, #0xa]
	ldr r5, [r1, #0x3c]
	mov r2, #0x80
	orr r2, r5
	str r2, [r1, #0x3c]
	add r3, #0x64
	add r2, r4, r3
	mov r1, #8
	strh r1, [r2, #8]
	strh r0, [r2, #0xa]
_0215B546:
	ldr r0, =0x00002043
	mov r1, #0
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageClearPlayers__Main1
	str r1, [sp, #8]
	mov r2, r1
	mov r3, r1
	bl TaskCreate_
	mov r1, #0
	str r0, [r4]
	ldr r0, =0x00002083
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageClearPlayers__Main2
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	str r0, [r4, #4]
	add sp, #0x38
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the characters and their signs.
NONMATCH_FUNC void VSStageClearPlayers__Destroy(VSStageClear *work)
{
#ifdef NON_MATCHING
    VSStageClearPlayers *players = &work->players;

    AnimatorMDL__Release(&players->models[0]);
    AnimatorMDL__Release(&players->models[1]);
    AnimatorMDL__Release(&players->models[2]);
    AnimatorSprite__Release(&players->animators[0]);
    AnimatorSprite__Release(&players->animators[1]);
    DestroyTaskPair(players->tasks);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	mov r0, #0x67
	lsl r0, r0, #2
	add r4, r5, r0
	mov r0, r4
	add r0, #8
	bl AnimatorMDL__Release
	mov r0, #0x53
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorMDL__Release
	mov r0, #0x29
	lsl r0, r0, #4
	add r0, r4, r0
	bl AnimatorMDL__Release
	mov r0, #0xf5
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorSprite__Release
	ldr r0, =0x00000438
	add r0, r4, r0
	bl AnimatorSprite__Release
	mov r0, #0x67
	lsl r0, r0, #2
	ldr r0, [r5, r0]
	cmp r0, #0
	beq _0215B5F2
	bl DestroyTask
_0215B5F2:
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _0215B5FC
	bl DestroyTask
_0215B5FC:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the words that say who won, and the two plates of the scores.
NONMATCH_FUNC void VSStageClearResults__Create(VSStageClear *work)
{
#ifdef NON_MATCHING
    VSStageClearResults *results = &work->results;
    void *file;
    u32 anim1;
    u32 anim2;

    if (work->result.outcome == OUTCOME_DRAW)
    {
        anim1 = anim2 = ANIM_RESULT_DRAW;
    }
    else if (VSRoomManager__GetUsingNetwork() == 2)
    {
        if (work->result.outcome == OUTCOME_WIN)
        {
            anim1 = ANIM_RESULT_WIN;
            anim2 = ANIM_RESULT_LOSS;
        }
        else
        {
            anim1 = ANIM_RESULT_LOSS;
            anim2 = ANIM_RESULT_WIN;
        }
    }
    else if (VSRoomManager__IsHost())
    {
        if (work->result.outcome == OUTCOME_WIN)
        {
            anim1 = ANIM_RESULT_WIN;
            anim2 = ANIM_RESULT_LOSS;
        }
        else
        {
            anim1 = ANIM_RESULT_LOSS;
            anim2 = ANIM_RESULT_WIN;
        }
    }
    else
    {
        if (work->result.outcome == OUTCOME_WIN)
        {
            anim1 = ANIM_RESULT_LOSS;
            anim2 = ANIM_RESULT_WIN;
        }
        else
        {
            anim1 = ANIM_RESULT_WIN;
            anim2 = ANIM_RESULT_LOSS;
        }
    }

    file = work->assets.sprCourseText;
    InitSprite(&results->animators[0], file, anim1, ANIMATOR_FLAG_ENABLE_SCALE, SPRITE_PRIORITY_1, SPRITE_ORDER_16);
    results->animators[0].cParam.palette = 3;
    results->animators[0].pos.x          = 68;
    results->animators[0].pos.y          = 136;
    results->animators[0].spriteType     = GX_OAM_MODE_XLU;
    AnimatorSprite__ProcessAnimation(&results->animators[0], NULL, NULL);

    InitSprite(&results->animators[1], file, anim2, ANIMATOR_FLAG_ENABLE_SCALE, SPRITE_PRIORITY_1, SPRITE_ORDER_16);
    results->animators[1].cParam.palette = 14;
    results->animators[1].pos.x          = 188;
    results->animators[1].pos.y          = 136;
    results->animators[1].spriteType     = GX_OAM_MODE_XLU;
    AnimatorSprite__ProcessAnimation(&results->animators[1], NULL, NULL);

    file = work->assets.sprCourseCommon;
    InitSprite(&results->animators[2], file, 0, ANIMATOR_FLAG_NONE, SPRITE_PRIORITY_2, SPRITE_ORDER_16);
    results->animators[2].cParam.palette = 4;
    results->animators[2].pos.x          = 128;
    results->animators[2].pos.y          = 80;
    results->animators[2].spriteType     = GX_OAM_MODE_XLU;
    AnimatorSprite__ProcessAnimation(&results->animators[2], NULL, NULL);

    file = work->assets.sprCourseCommon;
    InitSprite(&results->animators[3], file, 2, ANIMATOR_FLAG_NONE, SPRITE_PRIORITY_2, SPRITE_ORDER_20);
    results->animators[3].cParam.palette = 5;
    results->animators[3].pos.x          = 128;
    results->animators[3].pos.y          = 80;
    results->animators[3].spriteType     = GX_OAM_MODE_XLU;
    AnimatorSprite__ProcessAnimation(&results->animators[3], NULL, NULL);

    results->tasks[0] = TaskCreateNoWork(VSStageClearResults__Main1, NULL, TASK_FLAG_NONE, 0, PRIORITY_PART_UPDATE(2), TASK_GROUP(0), "VSStageClearResults1");
    results->tasks[1] = TaskCreateNoWork(VSStageClearResults__Main2, NULL, TASK_FLAG_NONE, 0, PRIORITY_PART_DRAW(2), TASK_GROUP(0), "VSStageClearResults2");
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x24
	mov r5, r0
	ldr r1, =0x0000063C
	add r5, #0x50
	str r0, [sp, #0x1c]
	add r4, r0, r1
	ldr r0, [r5, #4]
	cmp r0, #2
	bne _0215B61E
	mov r6, #8
	mov r7, r6
	b _0215B660
_0215B61E:
	bl VSRoomManager__GetUsingNetwork
	cmp r0, #2
	bne _0215B638
	ldr r0, [r5, #4]
	cmp r0, #1
	bne _0215B632
	mov r6, #6
	mov r7, #7
	b _0215B660
_0215B632:
	mov r6, #7
	mov r7, #6
	b _0215B660
_0215B638:
	bl VSRoomManager__IsHost
	cmp r0, #0
	ldr r0, [r5, #4]
	beq _0215B652
	cmp r0, #1
	bne _0215B64C
	mov r6, #6
	mov r7, #7
	b _0215B660
_0215B64C:
	mov r6, #7
	mov r7, #6
	b _0215B660
_0215B652:
	cmp r0, #1
	bne _0215B65C
	mov r6, #7
	mov r7, #6
	b _0215B660
_0215B65C:
	mov r6, #6
	mov r7, #7
_0215B660:
	ldr r0, [sp, #0x1c]
	mov r5, r4
	ldr r0, [r0, #0x34]
	mov r1, r6
	str r0, [sp, #0x20]
	add r5, #8
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r0, =0x05000200
	mov r3, #0x10
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	str r3, [sp, #0x18]
	ldr r1, [sp, #0x20]
	mov r0, r5
	mov r2, r6
	lsl r3, r3, #5
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #3
	add r0, #0x50
	strh r1, [r0]
	mov r0, #0x44
	strh r0, [r5, #8]
	mov r0, #0x88
	strh r0, [r5, #0xa]
	mov r0, #1
	mov r1, #0
	str r0, [r5, #0x58]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r5, r4
	ldr r0, [sp, #0x20]
	mov r1, r7
	add r5, #0x6c
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r0, =0x05000200
	mov r3, #0x10
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	str r3, [sp, #0x18]
	ldr r1, [sp, #0x20]
	mov r0, r5
	mov r2, r7
	lsl r3, r3, #5
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #0xe
	add r0, #0x50
	strh r1, [r0]
	mov r0, #0xbc
	strh r0, [r5, #8]
	mov r0, #0x88
	strh r0, [r5, #0xa]
	mov r0, #1
	mov r1, #0
	str r0, [r5, #0x58]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0x1c]
	mov r5, r4
	ldr r6, [r0, #0x30]
	mov r1, #0
	mov r0, r6
	add r5, #0xd0
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r2, #0
	str r2, [sp]
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r2, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #2
	str r0, [sp, #0x14]
	mov r0, #0x10
	str r0, [sp, #0x18]
	mov r0, r5
	mov r1, r6
	mov r3, r2
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #4
	add r0, #0x50
	strh r1, [r0]
	mov r0, #0x80
	strh r0, [r5, #8]
	mov r0, #0x50
	strh r0, [r5, #0xa]
	mov r0, #1
	mov r1, #0
	str r0, [r5, #0x58]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0x1c]
	mov r1, #2
	ldr r6, [r0, #0x30]
	mov r0, #0x4d
	lsl r0, r0, #2
	add r5, r4, r0
	mov r0, r6
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r2, #2
	str r2, [sp, #0x14]
	mov r0, #0x14
	str r0, [sp, #0x18]
	mov r0, r5
	mov r1, r6
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #5
	add r0, #0x50
	strh r1, [r0]
	mov r0, #0x80
	strh r0, [r5, #8]
	mov r0, #0x50
	strh r0, [r5, #0xa]
	mov r0, #1
	mov r1, #0
	str r0, [r5, #0x58]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r1, #0
	ldr r0, =0x00002044
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageClearResults__Main1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	str r0, [r4]
	ldr r0, =0x00002084
	mov r1, #0
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageClearResults__Main2
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	str r0, [r4, #4]
	add sp, #0x24
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the result's sprites.
NONMATCH_FUNC void VSStageClearResults__Destroy(VSStageClear *work)
{
#ifdef NON_MATCHING
    VSStageClearResults *results = &work->results;

    AnimatorSprite__Release(&results->animators[0]);
    AnimatorSprite__Release(&results->animators[1]);
    AnimatorSprite__Release(&results->animators[2]);
    AnimatorSprite__Release(&results->animators[3]);
    DestroyTaskPair(results->tasks);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =0x0000063C
	add r4, r5, r0
	mov r0, r4
	add r0, #8
	bl AnimatorSprite__Release
	mov r0, r4
	add r0, #0x6c
	bl AnimatorSprite__Release
	mov r0, r4
	add r0, #0xd0
	bl AnimatorSprite__Release
	mov r0, #0x4d
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorSprite__Release
	ldr r0, =0x0000063C
	ldr r0, [r5, r0]
	cmp r0, #0
	beq _0215B836
	bl DestroyTask
_0215B836:
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _0215B840
	bl DestroyTask
_0215B840:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the two players' times or ring counts, with the loser of a race shown without a time.
NONMATCH_FUNC void VSStageClearScoreDisplay__Create(VSStageClear *work)
{
#ifdef NON_MATCHING
    VSStageClearScoreDisplay *score = &work->score;
    void *file;
    u32 i;
    u32 anim;

    if (VSRoomManager__GetUsingNetwork() == 2)
    {
        score->values[0] = work->result.score1;
        score->values[1] = work->result.score2;
    }
    else if (VSRoomManager__IsHost())
    {
        score->values[0] = work->result.score1;
        score->values[1] = work->result.score2;
    }
    else
    {
        score->values[0] = work->result.score2;
        score->values[1] = work->result.score1;
    }

    if (VSStageClear__IsRace())
    {
        if (work->results.animators[0].animID == ANIM_RESULT_LOSS)
            score->values[0] = 0;
        else if (work->results.animators[1].animID == ANIM_RESULT_LOSS)
            score->values[1] = 0;
    }

    score->pos[0].x = -184;
    score->pos[0].y = 156;
    score->pos[1].x = 440;
    score->pos[1].y = 156;

    file = work->assets.sprCourse;
    switch (work->result.battleType)
    {
        case VSBATTLE_RACE:
            anim = ANIM_LABEL_TIME;
            break;

        case VSBATTLE_RINGS:
            anim = ANIM_LABEL_RINGS;
            break;
    }

    InitSprite(&score->aniLabel, file, anim, ANIMATOR_FLAG_NONE, SPRITE_PRIORITY_1, SPRITE_ORDER_16);
    score->aniLabel.cParam.palette = 6;
    score->aniLabel.spriteType     = GX_OAM_MODE_XLU;
    AnimatorSprite__ProcessAnimation(&score->aniLabel, NULL, NULL);

    InitSprite(&score->aniVersus, file, 10, ANIMATOR_FLAG_NONE, SPRITE_PRIORITY_1, SPRITE_ORDER_30);
    score->aniVersus.cParam.palette = 7;
    score->aniVersus.spriteType     = GX_OAM_MODE_XLU;
    AnimatorSprite__ProcessAnimation(&score->aniVersus, NULL, NULL);

    for (i = 0; i < 10; i++)
    {
        InitSprite(&score->glyphs[0].digits[i], file, i, ANIMATOR_FLAG_NONE, SPRITE_PRIORITY_1, SPRITE_ORDER_12);
        score->glyphs[0].digits[i].cParam.palette = 8;
        score->glyphs[0].digits[i].spriteType     = GX_OAM_MODE_XLU;
        AnimatorSprite__ProcessAnimation(&score->glyphs[0].digits[i], NULL, NULL);

        InitSprite(&score->glyphs[1].digits[i], file, i, ANIMATOR_FLAG_NONE, SPRITE_PRIORITY_1, SPRITE_ORDER_12);
        score->glyphs[1].digits[i].cParam.palette = 15;
        score->glyphs[1].digits[i].spriteType     = GX_OAM_MODE_XLU;
        AnimatorSprite__ProcessAnimation(&score->glyphs[1].digits[i], NULL, NULL);
    }

    for (i = 0; i < 3; i++)
    {
        InitSprite(&score->glyphs[0].symbols[i], file, i + 20, ANIMATOR_FLAG_NONE, SPRITE_PRIORITY_1, SPRITE_ORDER_10);
        score->glyphs[0].symbols[i].cParam.palette = 8;
        score->glyphs[0].symbols[i].spriteType     = GX_OAM_MODE_XLU;
        AnimatorSprite__ProcessAnimation(&score->glyphs[0].symbols[i], NULL, NULL);

        InitSprite(&score->glyphs[1].symbols[i], file, i + 20, ANIMATOR_FLAG_NONE, SPRITE_PRIORITY_1, SPRITE_ORDER_10);
        score->glyphs[1].symbols[i].cParam.palette = 15;
        score->glyphs[1].symbols[i].spriteType     = GX_OAM_MODE_XLU;
        AnimatorSprite__ProcessAnimation(&score->glyphs[1].symbols[i], NULL, NULL);
    }

    InitSprite(&score->aniUnused, file, 23, ANIMATOR_FLAG_DISABLE_LOOPING, SPRITE_PRIORITY_1, SPRITE_ORDER_10);
    score->aniUnused.cParam.palette = 15;
    score->aniUnused.spriteType     = GX_OAM_MODE_XLU;
    AnimatorSprite__ProcessAnimation(&score->aniUnused, NULL, NULL);

    score->tasks[0] = TaskCreateNoWork(VSStageClearScoreDisplay__Main1, NULL, TASK_FLAG_NONE, 0, PRIORITY_PART_UPDATE(3), TASK_GROUP(0), "VSStageClearScore1");
    score->tasks[1] = TaskCreateNoWork(VSStageClearScoreDisplay__Main2, NULL, TASK_FLAG_NONE, 0, PRIORITY_PART_DRAW(3), TASK_GROUP(0), "VSStageClearScore2");
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x30
	mov r4, r0
	ldr r0, =0x000007E4
	mov r5, r4
	add r0, r4, r0
	add r5, #0x50
	str r0, [sp, #0x2c]
	bl VSRoomManager__GetUsingNetwork
	cmp r0, #2
	bne _0215B86C
	ldr r1, [r5, #0xc]
	ldr r0, [sp, #0x2c]
	str r1, [r0, #0x10]
	ldr r1, [r5, #0x10]
	str r1, [r0, #0x14]
	b _0215B88A
_0215B86C:
	bl VSRoomManager__IsHost
	cmp r0, #0
	beq _0215B880
	ldr r1, [r5, #0xc]
	ldr r0, [sp, #0x2c]
	str r1, [r0, #0x10]
	ldr r1, [r5, #0x10]
	str r1, [r0, #0x14]
	b _0215B88A
_0215B880:
	ldr r1, [r5, #0x10]
	ldr r0, [sp, #0x2c]
	str r1, [r0, #0x10]
	ldr r1, [r5, #0xc]
	str r1, [r0, #0x14]
_0215B88A:
	bl VSStageClear__IsRace
	cmp r0, #0
	beq _0215B8B2
	mov r0, #0x65
	lsl r0, r0, #4
	ldrh r1, [r4, r0]
	cmp r1, #7
	bne _0215B8A4
	ldr r0, [sp, #0x2c]
	mov r1, #0
	str r1, [r0, #0x10]
	b _0215B8B2
_0215B8A4:
	add r0, #0x64
	ldrh r0, [r4, r0]
	cmp r0, #7
	bne _0215B8B2
	ldr r0, [sp, #0x2c]
	mov r1, #0
	str r1, [r0, #0x14]
_0215B8B2:
	mov r1, #0xb7
	ldr r0, [sp, #0x2c]
	mvn r1, r1
	strh r1, [r0, #8]
	mov r2, #0x9c
	mov r1, #0x6e
	mov r6, r0
	strh r2, [r0, #0xa]
	lsl r1, r1, #2
	strh r1, [r0, #0xc]
	strh r2, [r0, #0xe]
	ldr r0, [r5, #0]
	add r6, #0x20
	ldr r4, [r4, #0x2c]
	cmp r0, #0
	beq _0215B8D8
	cmp r0, #1
	beq _0215B8DE
	b _0215B8E2
_0215B8D8:
	mov r0, #0x1c
	str r0, [sp, #0x28]
	b _0215B8E2
_0215B8DE:
	mov r0, #0x1b
	str r0, [sp, #0x28]
_0215B8E2:
	ldr r1, [sp, #0x28]
	mov r0, r4
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0x10
	str r0, [sp, #0x18]
	ldr r2, [sp, #0x28]
	mov r0, r6
	mov r1, r4
	bl AnimatorSprite__Init
	mov r0, r6
	mov r1, #6
	add r0, #0x50
	strh r1, [r0]
	mov r0, #1
	mov r1, #0
	str r0, [r6, #0x58]
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r5, [sp, #0x2c]
	mov r0, r4
	mov r1, #0xa
	add r5, #0x84
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0x1e
	str r0, [sp, #0x18]
	mov r0, r5
	mov r1, r4
	mov r2, #0xa
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #7
	add r0, #0x50
	strh r1, [r0]
	mov r0, #1
	mov r1, #0
	str r0, [r5, #0x58]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r5, [sp, #0x2c]
	ldr r1, =0x000005FC
	ldr r0, [sp, #0x2c]
	mov r7, #0
	add r5, #0xe8
	add r6, r0, r1
_0215B97E:
	lsl r0, r7, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x28]
	ldr r1, [sp, #0x28]
	mov r0, r4
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	ldr r0, =0x05000200
	mov r1, r4
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0xc
	str r0, [sp, #0x18]
	ldr r2, [sp, #0x28]
	mov r0, r5
	mov r3, #0
	bl AnimatorSprite__Init
	mov r1, r5
	add r1, #0x50
	mov r0, #8
	strh r0, [r1]
	mov r0, #1
	mov r1, #0
	str r0, [r5, #0x58]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	lsl r0, r7, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x1c]
	ldr r1, [sp, #0x1c]
	mov r0, r4
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	ldr r0, =0x05000200
	mov r1, r4
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0xc
	str r0, [sp, #0x18]
	ldr r2, [sp, #0x1c]
	mov r0, r6
	mov r3, #0
	bl AnimatorSprite__Init
	mov r1, r6
	add r1, #0x50
	mov r0, #0xf
	strh r0, [r1]
	mov r0, #1
	mov r1, #0
	str r0, [r6, #0x58]
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r7, r7, #1
	add r5, #0x64
	add r6, #0x64
	cmp r7, #0xa
	blo _0215B97E
	mov r1, #0x4d
	ldr r0, [sp, #0x2c]
	lsl r1, r1, #4
	add r6, r0, r1
	ldr r1, =0x000009E4
	mov r7, #0
	add r5, r0, r1
_0215BA36:
	mov r0, r7
	add r0, #0x14
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x20]
	ldr r1, [sp, #0x20]
	mov r0, r4
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	ldr r0, =0x05000200
	mov r1, r4
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0xa
	str r0, [sp, #0x18]
	ldr r2, [sp, #0x20]
	mov r0, r6
	mov r3, #0
	bl AnimatorSprite__Init
	mov r1, r6
	add r1, #0x50
	mov r0, #8
	strh r0, [r1]
	mov r0, #1
	mov r1, #0
	str r0, [r6, #0x58]
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r7
	add r0, #0x14
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x24]
	ldr r1, [sp, #0x24]
	mov r0, r4
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	ldr r0, =0x05000200
	mov r1, r4
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0xa
	str r0, [sp, #0x18]
	ldr r2, [sp, #0x24]
	mov r0, r5
	mov r3, #0
	bl AnimatorSprite__Init
	mov r1, r5
	add r1, #0x50
	mov r0, #0xf
	strh r0, [r1]
	mov r0, #1
	mov r1, #0
	str r0, [r5, #0x58]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r7, r7, #1
	add r6, #0x64
	add r5, #0x64
	cmp r7, #3
	blo _0215BA36
	mov r1, #0xb1
	ldr r0, [sp, #0x2c]
	lsl r1, r1, #4
	add r5, r0, r1
	mov r0, r4
	mov r1, #0x17
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r0, =0x05000200
	mov r1, r4
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0xa
	str r0, [sp, #0x18]
	mov r0, r5
	mov r2, #0x17
	mov r3, #4
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #0xf
	add r0, #0x50
	strh r1, [r0]
	mov r0, #1
	mov r1, #0
	str r0, [r5, #0x58]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r1, #0
	ldr r0, =0x00002045
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageClearScoreDisplay__Main1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	ldr r1, [sp, #0x2c]
	str r0, [r1]
	mov r1, #0
	ldr r0, =0x00002085
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageClearScoreDisplay__Main2
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	ldr r1, [sp, #0x2c]
	str r0, [r1, #4]
	add sp, #0x30
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the scores' sprites.
NONMATCH_FUNC void VSStageClearScoreDisplay__Destroy(VSStageClear *work)
{
#ifdef NON_MATCHING
    VSStageClearScoreDisplay *score = &work->score;
    AnimatorSprite *animator;

    AnimatorSprite__Release(&score->aniLabel);
    AnimatorSprite__Release(&score->aniVersus);

    for (animator = score->glyphs[0].digits; animator != &score->glyphs[0].digits[10]; animator++)
        AnimatorSprite__Release(animator);

    for (animator = score->glyphs[1].digits; animator != &score->glyphs[1].digits[10]; animator++)
        AnimatorSprite__Release(animator);

    for (animator = score->glyphs[0].symbols; animator != &score->glyphs[0].symbols[3]; animator++)
        AnimatorSprite__Release(animator);

    for (animator = score->glyphs[1].symbols; animator != &score->glyphs[1].symbols[3]; animator++)
        AnimatorSprite__Release(animator);

    AnimatorSprite__Release(&score->aniUnused);
    DestroyTaskPair(score->tasks);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	ldr r1, =0x000007E4
	add r6, r0, r1
	mov r0, r6
	add r0, #0x20
	bl AnimatorSprite__Release
	mov r0, r6
	add r0, #0x84
	bl AnimatorSprite__Release
	mov r0, #0x4d
	mov r5, r6
	lsl r0, r0, #4
	add r5, #0xe8
	add r4, r6, r0
	cmp r5, r4
	beq _0215BBBC
_0215BBB0:
	mov r0, r5
	bl AnimatorSprite__Release
	add r5, #0x64
	cmp r5, r4
	bne _0215BBB0
_0215BBBC:
	ldr r0, =0x000005FC
	add r5, r6, r0
	ldr r0, =0x000009E4
	add r4, r6, r0
	cmp r5, r4
	beq _0215BBD4
_0215BBC8:
	mov r0, r5
	bl AnimatorSprite__Release
	add r5, #0x64
	cmp r5, r4
	bne _0215BBC8
_0215BBD4:
	mov r0, #0x4d
	lsl r0, r0, #4
	add r5, r6, r0
	ldr r0, =0x000005FC
	add r4, r6, r0
	cmp r5, r4
	beq _0215BBEE
_0215BBE2:
	mov r0, r5
	bl AnimatorSprite__Release
	add r5, #0x64
	cmp r5, r4
	bne _0215BBE2
_0215BBEE:
	ldr r0, =0x000009E4
	add r5, r6, r0
	mov r0, #0xb1
	lsl r0, r0, #4
	add r4, r6, r0
	cmp r5, r4
	beq _0215BC08
_0215BBFC:
	mov r0, r5
	bl AnimatorSprite__Release
	add r5, #0x64
	cmp r5, r4
	bne _0215BBFC
_0215BC08:
	mov r0, #0xb1
	lsl r0, r0, #4
	add r0, r6, r0
	bl AnimatorSprite__Release
	ldr r0, [r6, #0]
	cmp r0, #0
	beq _0215BC1C
	bl DestroyTask
_0215BC1C:
	ldr r0, [r6, #4]
	cmp r0, #0
	beq _0215BC26
	bl DestroyTask
_0215BC26:
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Writes both players' names, each on its side, and sets up the sprite behind them.
NONMATCH_FUNC void VSStageClearPlayerNames__Create(VSStageClear *work)
{
#ifdef NON_MATCHING
    VSStageClearPlayerNames *names = &work->names;
    u16 length;
    u16 opponentLength;
    u32 left;
    u32 right;
    void *file;

    length = SaveGame__GetPlayerNameLength(&saveGame.system);
    MI_CpuClear16(names->names[0], sizeof(names->names[0]));
    MI_CpuCopy16(&saveGame, names->names[0], length * sizeof(char16));

    opponentLength = VSRoomManager__GetOpponentNameLength();
    MI_CpuClear16(names->names[1], sizeof(names->names[1]));
    MI_CpuCopy16(VSRoomManager__GetOpponentName(), names->names[1], opponentLength * sizeof(char16));

    names->unused[0] = 0;
    names->unused[1] = 0;

    names->pixels = HeapAllocHead(HEAP_USER, NAMES_BUFFER_SIZE);
    MI_CpuClearFast(names->pixels, NAMES_BUFFER_SIZE);
    TileCanvas__Init(&names->canvas, FALSE, BACKGROUND_1, TILECANVAS_FLAG_NONE, 2, 2, 28, 3, names->pixels, 0, NAME_VRAM);
    TileCanvas__WriteMappings(&names->canvas, 0);
    QueueUncompressedPalette((void *)FontAnimator__Palettes[1], 4, PALETTE_MODE_SPRITE, 0x5000002);

    if (VSRoomManager__GetUsingNetwork() == 2)
    {
        left  = 0;
        right = 1;
    }
    else if (VSRoomManager__IsHost())
    {
        left  = 0;
        right = 1;
    }
    else
    {
        left  = 1;
        right = 0;
    }

    FontFile__PrintUnicodeOnCanvas(&work->font, 0, 0, &names->canvas, 52, 5, 0, FALSE, FONTFILE_ALIGN_TOP_CENTER, NULL, VSStageClear__NameFormat, names->names[left]);
    FontFile__PrintUnicodeOnCanvas(&work->font, 0, 0, &names->canvas, 168, 5, 0, FALSE, FONTFILE_ALIGN_TOP_CENTER, NULL, VSStageClear__NameFormat, names->names[right]);
    TileCanvas__UploadAll(&names->canvas);

    file = work->assets.sprCourse;
    InitSprite(&names->animator, file, 26, ANIMATOR_FLAG_NONE, SPRITE_PRIORITY_1, SPRITE_ORDER_28);
    names->animator.cParam.palette = 9;
    names->animator.spriteType     = GX_OAM_MODE_XLU;
    AnimatorSprite__ProcessAnimation(&names->animator, NULL, NULL);

    names->tasks[0] = TaskCreateNoWork(VSStageClearPlayerNames__Main1, NULL, TASK_FLAG_NONE, 0, PRIORITY_PART_UPDATE(4), TASK_GROUP(0), "VSStageClearNames1");
    names->tasks[1] = TaskCreateNoWork(VSStageClearPlayerNames__Main2, NULL, TASK_FLAG_NONE, 0, PRIORITY_PART_DRAW(4), TASK_GROUP(0), "VSStageClearNames2");
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #0x20
	mov r5, r0
	ldr r0, =0x0000135C
	add r4, r5, r0
	ldr r0, =saveGame
	bl SaveGame__GetPlayerNameLength
	mov r1, r4
	lsl r6, r0, #0x10
	mov r0, #0
	add r1, #0x6c
	mov r2, #0x12
	bl MIi_CpuClear16
	mov r1, r4
	ldr r0, =saveGame
	add r1, #0x6c
	lsr r2, r6, #0xf
	bl MIi_CpuCopy16
	bl VSRoomManager__GetOpponentNameLength
	mov r1, r4
	mov r6, r0
	mov r0, #0
	add r1, #0x7e
	mov r2, #0x12
	bl MIi_CpuClear16
	bl VSRoomManager__GetOpponentName
	mov r1, r4
	add r1, #0x7e
	lsl r2, r6, #1
	bl MIi_CpuCopy16
	mov r0, r4
	mov r1, #0
	add r0, #0x90
	str r1, [r0]
	mov r0, r4
	add r0, #0x94
	str r1, [r0]
	mov r0, #0x2a
	lsl r0, r0, #6
	bl _AllocHeadHEAP_USER
	mov r1, r4
	add r1, #0xc8
	str r0, [r1]
	mov r1, r4
	add r1, #0xc8
	mov r2, #0x2a
	ldr r1, [r1, #0]
	mov r0, #0
	lsl r2, r2, #6
	bl MIi_CpuClearFast
	mov r0, #2
	str r0, [sp]
	str r0, [sp, #4]
	mov r1, #0x1c
	str r1, [sp, #8]
	mov r1, #3
	str r1, [sp, #0xc]
	mov r1, r4
	add r1, #0xc8
	ldr r1, [r1, #0]
	lsl r0, r0, #0xc
	str r1, [sp, #0x10]
	mov r1, #0
	str r1, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r4
	add r0, #0x98
	mov r2, #1
	mov r3, r1
	bl TileCanvas__Init
	mov r0, r4
	add r0, #0x98
	mov r1, #0
	bl TileCanvas__WriteMappings
	ldr r0, =FontAnimator__Palettes+0x00000008
	ldr r3, =0x05000002
	mov r1, #4
	mov r2, #0
	bl QueueUncompressedPalette
	bl VSRoomManager__GetUsingNetwork
	cmp r0, #2
	bne _0215BCF8
	mov r2, #0
	mov r6, #1
	b _0215BD0A
_0215BCF8:
	bl VSRoomManager__IsHost
	cmp r0, #0
	beq _0215BD06
	mov r2, #0
	mov r6, #1
	b _0215BD0A
_0215BD06:
	mov r2, #1
	mov r6, #0
_0215BD0A:
	mov r0, #0x34
	str r0, [sp]
	mov r0, #5
	str r0, [sp, #4]
	mov r1, #0
	str r1, [sp, #8]
	str r1, [sp, #0xc]
	mov r0, #8
	str r0, [sp, #0x10]
	mov r3, #0x12
	mul r3, r2
	ldr r0, =0x0217E968
	str r1, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r4
	add r0, #0x6c
	add r0, r0, r3
	str r0, [sp, #0x1c]
	ldr r0, =0x0000183C
	mov r3, r4
	add r0, r5, r0
	mov r2, r1
	add r3, #0x98
	bl FontFile__PrintUnicodeOnCanvas
	mov r0, #0xa8
	str r0, [sp]
	mov r0, #5
	str r0, [sp, #4]
	mov r1, #0
	str r1, [sp, #8]
	mov r2, r4
	mov r3, r4
	str r1, [sp, #0xc]
	mov r0, #8
	str r0, [sp, #0x10]
	ldr r0, =0x0217E968
	str r1, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, #0x12
	add r2, #0x6c
	mul r0, r6
	add r0, r2, r0
	str r0, [sp, #0x1c]
	ldr r0, =0x0000183C
	mov r2, r1
	add r0, r5, r0
	add r3, #0x98
	bl FontFile__PrintUnicodeOnCanvas
	mov r0, r4
	add r0, #0x98
	bl TileCanvas__UploadAll
	ldr r6, [r5, #0x2c]
	mov r5, r4
	mov r0, r6
	mov r1, #0x1a
	add r5, #8
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0x1c
	str r0, [sp, #0x18]
	mov r0, r5
	mov r1, r6
	mov r2, #0x1a
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #9
	add r0, #0x50
	strh r1, [r0]
	mov r0, #1
	mov r1, #0
	str r0, [r5, #0x58]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, =0x00002046
	mov r1, #0
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageClearPlayerNames__Main1
	str r1, [sp, #8]
	mov r2, r1
	mov r3, r1
	bl TaskCreate_
	mov r1, #0
	str r0, [r4]
	ldr r0, =0x00002086
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageClearPlayerNames__Main2
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	str r0, [r4, #4]
	add sp, #0x20
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the names.
NONMATCH_FUNC void VSStageClearPlayerNames__Destroy(VSStageClear *work)
{
#ifdef NON_MATCHING
    VSStageClearPlayerNames *names = &work->names;

    TileCanvas__Release(&names->canvas);
    HeapFree(HEAP_USER, names->pixels);
    names->pixels = NULL;
    AnimatorSprite__Release(&names->animator);
    DestroyTaskPair(names->tasks);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =0x0000135C
	add r4, r5, r0
	mov r0, r4
	add r0, #0x98
	bl TileCanvas__Release
	mov r0, r4
	add r0, #0xc8
	ldr r0, [r0, #0]
	bl _FreeHEAP_USER
	mov r0, r4
	mov r1, #0
	add r0, #0xc8
	str r1, [r0]
	mov r0, r4
	add r0, #8
	bl AnimatorSprite__Release
	ldr r0, =0x0000135C
	ldr r0, [r5, r0]
	cmp r0, #0
	beq _0215BE56
	bl DestroyTask
_0215BE56:
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _0215BE60
	bl DestroyTask
_0215BE60:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the question of playing again: the two buttons, the cursor and the message of waiting.
NONMATCH_FUNC void VSStageClearButtons__Create(VSStageClear *work)
{
#ifdef NON_MATCHING
    VSStageClearButtons *buttons = &work->buttons;
    void *file;
    void *drawState;
    DirLight light;
    s32 i;

    file = work->assets.sprCourseText;
    InitSprite(&buttons->animators[0], file, 1, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, SPRITE_PRIORITY_1, SPRITE_ORDER_4);
    buttons->animators[0].cParam.palette = 10;
    buttons->animators[0].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    buttons->animators[0].pos.x = 48;
    buttons->animators[0].pos.y = 192;
    AnimatorSprite__ProcessAnimation(&buttons->animators[0], NULL, NULL);

    file = work->assets.sprCourseText;
    InitSprite(&buttons->animators[1], file, 3, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, SPRITE_PRIORITY_1, SPRITE_ORDER_4);
    buttons->animators[1].cParam.palette = 11;
    buttons->animators[1].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    buttons->animators[1].pos.x = 48;
    buttons->animators[1].pos.y = 226;
    AnimatorSprite__ProcessAnimation(&buttons->animators[1], NULL, NULL);

    file = work->assets.sprCursor;
    InitSprite(&buttons->animators[2], file, 0, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, SPRITE_PRIORITY_1, SPRITE_ORDER_2);
    buttons->animators[2].cParam.palette = 12;
    buttons->animators[2].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    AnimatorSprite__ProcessAnimation(&buttons->animators[2], NULL, NULL);

    file = work->assets.sprCourse;
    InitSprite(&buttons->animators[3], file, 30, ANIMATOR_FLAG_NONE, SPRITE_PRIORITY_1, SPRITE_ORDER_8);
    buttons->animators[3].cParam.palette = 13;
    buttons->animators[3].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    AnimatorSprite__ProcessAnimation(&buttons->animators[3], NULL, NULL);

    file = work->assets.sprAnswerText;
    InitSprite(&buttons->animators[4], file, 4, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, SPRITE_PRIORITY_1, SPRITE_ORDER_1);
    buttons->animators[4].cParam.palette = 12;
    buttons->animators[4].flags |= ANIMATOR_FLAG_DISABLE_DRAW | ANIMATOR_FLAG_DID_LOOP;
    buttons->animators[4].pos.x = 128;
    buttons->animators[4].pos.y = 96;
    AnimatorSprite__ProcessAnimation(&buttons->animators[4], NULL, NULL);

    file = work->assets.sprAnswer;
    InitSprite(&buttons->animators[5], file, 27, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, SPRITE_PRIORITY_1, SPRITE_ORDER_0);
    buttons->animators[5].cParam.palette = 13;
    buttons->animators[5].flags |= ANIMATOR_FLAG_DISABLE_DRAW | ANIMATOR_FLAG_DID_LOOP;
    AnimatorSprite__ProcessAnimation(&buttons->animators[5], NULL, NULL);

    drawState = work->assets.drawState;
    for (i = 0; i < LIGHT_COUNT; i++)
    {
        GetDrawStateLight(drawState, &light, i);
        buttons->lightColors[i] = light.color;
    }

    buttons->selection = SELECTION_NONE;

    buttons->tasks[0] = TaskCreateNoWork(VSStageClearButtons__Main1, NULL, TASK_FLAG_NONE, 0, PRIORITY_PART_UPDATE(6), TASK_GROUP(0), "VSStageClearButtons1");
    buttons->tasks[1] = TaskCreateNoWork(VSStageClearButtons__Main2, NULL, TASK_FLAG_NONE, 0, PRIORITY_PART_DRAW(6), TASK_GROUP(0), "VSStageClearButtons2");
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x24
	mov r4, r0
	ldr r0, =0x00001428
	ldr r6, [r4, #0x34]
	add r7, r4, r0
	mov r5, r7
	mov r0, r6
	mov r1, #1
	add r5, #8
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r0, =0x05000200
	mov r2, #1
	str r0, [sp, #0x10]
	str r2, [sp, #0x14]
	mov r0, #4
	str r0, [sp, #0x18]
	ldr r3, =0x00000804
	mov r0, r5
	mov r1, r6
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #0xa
	add r0, #0x50
	strh r1, [r0]
	ldr r1, [r5, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r5, #0x3c]
	mov r0, #0x30
	strh r0, [r5, #8]
	mov r0, #0xc0
	mov r1, #0
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r6, [r4, #0x34]
	mov r5, r7
	mov r0, r6
	mov r1, #3
	add r5, #0x6c
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r0, =0x05000200
	ldr r3, =0x00000804
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #4
	str r0, [sp, #0x18]
	mov r0, r5
	mov r1, r6
	mov r2, #3
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #0xb
	add r0, #0x50
	strh r1, [r0]
	ldr r1, [r5, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r5, #0x3c]
	mov r0, #0x30
	strh r0, [r5, #8]
	mov r0, #0xe2
	mov r1, #0
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r6, [r4, #0x24]
	mov r5, r7
	mov r0, r6
	mov r1, #0
	add r5, #0xd0
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r2, #0
	str r2, [sp]
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r2, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #2
	str r0, [sp, #0x18]
	ldr r3, =0x00000804
	mov r0, r5
	mov r1, r6
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #0xc
	add r0, #0x50
	strh r1, [r0]
	ldr r1, [r5, #0x3c]
	mov r0, #1
	orr r0, r1
	mov r1, #0
	str r0, [r5, #0x3c]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x4d
	lsl r0, r0, #2
	ldr r6, [r4, #0x2c]
	add r5, r7, r0
	mov r0, r6
	mov r1, #0x1e
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #8
	str r0, [sp, #0x18]
	mov r0, r5
	mov r1, r6
	mov r2, #0x1e
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #0xd
	add r0, #0x50
	strh r1, [r0]
	ldr r1, [r5, #0x3c]
	mov r0, #1
	orr r0, r1
	mov r1, #0
	str r0, [r5, #0x3c]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x66
	lsl r0, r0, #2
	ldr r6, [r4, #0x48]
	add r5, r7, r0
	mov r0, r6
	mov r1, #4
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r0, =0x05000200
	ldr r3, =0x00000804
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r5
	mov r1, r6
	mov r2, #4
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #0xc
	add r0, #0x50
	strh r1, [r0]
	ldr r1, [r5, #0x3c]
	mov r0, #3
	orr r0, r1
	str r0, [r5, #0x3c]
	mov r0, #0x80
	strh r0, [r5, #8]
	mov r0, #0x60
	mov r1, #0
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x7f
	lsl r0, r0, #2
	ldr r6, [r4, #0x44]
	add r5, r7, r0
	mov r0, r6
	mov r1, #0x1b
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r1, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	str r1, [sp, #0x18]
	ldr r3, =0x00000804
	mov r0, r5
	mov r1, r6
	mov r2, #0x1b
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #0xd
	add r0, #0x50
	strh r1, [r0]
	ldr r1, [r5, #0x3c]
	mov r0, #3
	orr r0, r1
	mov r1, #0
	str r0, [r5, #0x3c]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r6, [r4, #0x3c]
	mov r4, #0
	mov r5, r7
_0215C078:
	mov r0, r6
	add r1, sp, #0x1c
	mov r2, r4
	bl GetDrawStateLight
	add r0, sp, #0x1c
	ldrh r1, [r0, #6]
	mov r0, #0x26
	lsl r0, r0, #4
	strh r1, [r5, r0]
	add r4, r4, #1
	add r5, r5, #2
	cmp r4, #4
	blt _0215C078
	mov r1, #5
	add r0, #8
	str r1, [r7, r0]
	mov r1, #0
	ldr r0, =0x00002048
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageClearButtons__Main1
	str r1, [sp, #8]
	mov r3, r1
	bl TaskCreate_
	mov r1, #0
	str r0, [r7]
	ldr r0, =0x00002088
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageClearButtons__Main2
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	str r0, [r7, #4]
	add sp, #0x24
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the buttons.
NONMATCH_FUNC void VSStageClearButtons__Destroy(VSStageClear *work)
{
#ifdef NON_MATCHING
    VSStageClearButtons *buttons = &work->buttons;

    AnimatorSprite__Release(&buttons->animators[0]);
    AnimatorSprite__Release(&buttons->animators[1]);
    AnimatorSprite__Release(&buttons->animators[2]);
    AnimatorSprite__Release(&buttons->animators[3]);
    AnimatorSprite__Release(&buttons->animators[4]);
    AnimatorSprite__Release(&buttons->animators[5]);
    DestroyTaskPair(buttons->tasks);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =0x00001428
	add r4, r5, r0
	mov r0, r4
	add r0, #8
	bl AnimatorSprite__Release
	mov r0, r4
	add r0, #0x6c
	bl AnimatorSprite__Release
	mov r0, r4
	add r0, #0xd0
	bl AnimatorSprite__Release
	mov r0, #0x4d
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorSprite__Release
	mov r0, #0x66
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorSprite__Release
	mov r0, #0x7f
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorSprite__Release
	ldr r0, =0x00001428
	ldr r0, [r5, r0]
	cmp r0, #0
	beq _0215C132
	bl DestroyTask
_0215C132:
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _0215C13C
	bl DestroyTask
_0215C13C:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the sprites of the time left to answer.
NONMATCH_FUNC void VSStageClearTimer__Create(VSStageClear *work)
{
#ifdef NON_MATCHING
    VSStageClearTimer *timer = &work->timer;
    void *file;

    file = work->assets.sprTime;
    InitSprite(&timer->animators[1], file, 12, ANIMATOR_FLAG_NONE, SPRITE_PRIORITY_1, SPRITE_ORDER_0);
    timer->animators[1].cParam.palette = 0;
    timer->animators[1].pos.x          = 116;
    timer->animators[1].pos.y          = 43;
    AnimatorSprite__ProcessAnimation(&timer->animators[1], NULL, NULL);

    file = work->assets.sprTime;
    InitSprite(&timer->animators[0], file, 11, ANIMATOR_FLAG_NONE, SPRITE_PRIORITY_1, SPRITE_ORDER_1);
    timer->animators[0].cParam.palette = 0;
    timer->animators[0].pos.x          = 112;
    timer->animators[0].pos.y          = 42;
    AnimatorSprite__ProcessAnimation(&timer->animators[0], NULL, NULL);

    file = work->assets.sprTime;
    InitSprite(&timer->animators[2], file, 0, ANIMATOR_FLAG_NONE, SPRITE_PRIORITY_1, SPRITE_ORDER_0);
    timer->animators[2].cParam.palette = 0;
    timer->animators[2].pos.x          = 136;
    timer->animators[2].pos.y          = 43;
    AnimatorSprite__ProcessAnimation(&timer->animators[2], NULL, NULL);

    file = work->assets.sprTime;
    InitSprite(&timer->animators[3], file, 0, ANIMATOR_FLAG_NONE, SPRITE_PRIORITY_1, SPRITE_ORDER_0);
    timer->animators[3].cParam.palette = 0;
    timer->animators[3].pos.x          = 130;
    timer->animators[3].pos.y          = 43;
    AnimatorSprite__ProcessAnimation(&timer->animators[3], NULL, NULL);

    timer->time = -1;

    timer->tasks[0] = TaskCreateNoWork(VSStageClearTimer__Main1, NULL, TASK_FLAG_NONE, 0, PRIORITY_PART_UPDATE(5), TASK_GROUP(0), "VSStageClearTimer1");
    timer->tasks[1] = TaskCreateNoWork(VSStageClearTimer__Main2, NULL, TASK_FLAG_NONE, 0, PRIORITY_PART_DRAW(5), TASK_GROUP(0), "VSStageClearTimer2");
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x1c
	mov r6, r0
	ldr r0, =0x0000169C
	ldr r7, [r6, #0x28]
	add r4, r6, r0
	mov r5, r4
	mov r0, r7
	mov r1, #0xc
	add r5, #0x6c
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, r5
	mov r1, r7
	mov r2, #0xc
	str r3, [sp, #0x18]
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #0
	add r0, #0x50
	strh r1, [r0]
	mov r0, #0x74
	strh r0, [r5, #8]
	mov r0, #0x2b
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r7, [r6, #0x28]
	mov r5, r4
	mov r0, r7
	mov r1, #0xb
	add r5, #8
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r5
	mov r1, r7
	mov r2, #0xb
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #0
	add r0, #0x50
	strh r1, [r0]
	mov r0, #0x70
	strh r0, [r5, #8]
	mov r0, #0x2a
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r7, [r6, #0x28]
	mov r5, r4
	mov r0, r7
	mov r1, #0
	add r5, #0xd0
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r2, #0
	str r2, [sp]
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r2, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, r5
	mov r1, r7
	mov r3, r2
	str r2, [sp, #0x18]
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #0
	add r0, #0x50
	strh r1, [r0]
	mov r0, #0x88
	strh r0, [r5, #8]
	mov r0, #0x2b
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x4d
	lsl r0, r0, #2
	ldr r6, [r6, #0x28]
	add r5, r4, r0
	mov r0, r6
	mov r1, #0
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r2, #0
	str r2, [sp]
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r2, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, r5
	mov r1, r6
	mov r3, r2
	str r2, [sp, #0x18]
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #0
	add r0, #0x50
	strh r1, [r0]
	mov r0, #0x82
	strh r0, [r5, #8]
	mov r0, #0x2b
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r1, #0
	mov r0, #0x66
	mvn r1, r1
	lsl r0, r0, #2
	str r1, [r4, r0]
	mov r1, #0
	ldr r0, =0x00002047
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageClearTimer__Main1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	str r0, [r4]
	ldr r0, =0x00002087
	mov r1, #0
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageClearTimer__Main2
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	str r0, [r4, #4]
	add sp, #0x1c
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the timer's sprites.
NONMATCH_FUNC void VSStageClearTimer__Destroy(VSStageClear *work)
{
#ifdef NON_MATCHING
    VSStageClearTimer *timer = &work->timer;

    AnimatorSprite__Release(&timer->animators[1]);
    AnimatorSprite__Release(&timer->animators[0]);
    AnimatorSprite__Release(&timer->animators[2]);
    AnimatorSprite__Release(&timer->animators[3]);
    DestroyTaskPair(timer->tasks);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =0x0000169C
	add r4, r5, r0
	mov r0, r4
	add r0, #0x6c
	bl AnimatorSprite__Release
	mov r0, r4
	add r0, #8
	bl AnimatorSprite__Release
	mov r0, r4
	add r0, #0xd0
	bl AnimatorSprite__Release
	mov r0, #0x4d
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorSprite__Release
	ldr r0, =0x0000169C
	ldr r0, [r5, r0]
	cmp r0, #0
	beq _0215C30A
	bl DestroyTask
_0215C30A:
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _0215C314
	bl DestroyTask
_0215C314:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws a number from its last digit leftwards, ending at the given place.
NONMATCH_FUNC void VSStageClear__DrawNumber(AnimatorSprite *digits, s16 x, s16 y, u16 spacing, u16 count, BOOL leadingZeros, u32 value)
{
#ifdef NON_MATCHING
    u32 i;
    s16 drawX = x + spacing * count;

    for (i = 0; i < count; i++)
    {
        AnimatorSprite *animator = &digits[value % 10];

        drawX -= spacing;
        animator->pos.x = drawX;
        animator->pos.y = y;
        AnimatorSprite__DrawFrame(animator);

        value /= 10;
        if (!leadingZeros && value == 0)
            break;
    }
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	str r0, [sp]
	ldr r0, [sp, #0x24]
	str r2, [sp, #4]
	str r0, [sp, #0x24]
	str r3, [sp, #8]
	add r0, sp, #0x10
	ldrh r7, [r0, #0x10]
	ldr r0, [sp, #8]
	mov r5, r1
	mov r1, r0
	mul r1, r7
	add r0, r5, r1
	lsl r0, r0, #0x10
	ldr r4, [sp, #0x28]
	asr r5, r0, #0x10
	mov r6, #0
	cmp r7, #0
	bls _0215C382
_0215C344:
	mov r0, r4
	mov r1, #0xa
	bl _u32_div_f
	mov r2, r1
	ldr r1, [sp, #8]
	mov r0, #0x64
	mul r2, r0
	ldr r0, [sp]
	sub r1, r5, r1
	lsl r1, r1, #0x10
	add r0, r0, r2
	asr r5, r1, #0x10
	strh r5, [r0, #8]
	ldr r1, [sp, #4]
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r0, r4
	mov r1, #0xa
	bl _u32_div_f
	mov r4, r0
	ldr r0, [sp, #0x24]
	cmp r0, #0
	bne _0215C37C
	cmp r4, #0
	beq _0215C382
_0215C37C:
	add r6, r6, #1
	cmp r6, r7
	blo _0215C344
_0215C382:
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws a time of so many frames as minutes, seconds and hundredths; dashes when there is none.
NONMATCH_FUNC void VSStageClear__DrawTime(AnimatorSprite *digits, AnimatorSprite *symbols, s16 x, s16 y, u16 spacing, u32 time)
{
#ifdef NON_MATCHING
    s16 drawX = x + 7 * spacing;
    u32 i;

    if (time != 0)
    {
        u16 minutes;
        u16 seconds;
        u16 hundredths;
        u32 value;

        AkUtilFrameToTime(time, &minutes, &seconds, &hundredths);

        value = hundredths;
        for (i = 0; i < 2; i++)
        {
            AnimatorSprite *animator = &digits[value % 10];

            drawX -= spacing;
            animator->pos.x = drawX;
            animator->pos.y = y;
            AnimatorSprite__DrawFrame(animator);
            value /= 10;
        }

        drawX -= spacing;
        symbols[1].pos.x = drawX;
        symbols[1].pos.y = y;
        AnimatorSprite__DrawFrame(&symbols[1]);

        value = seconds;
        for (i = 0; i < 2; i++)
        {
            AnimatorSprite *animator = &digits[value % 10];

            drawX -= spacing;
            animator->pos.x = drawX;
            animator->pos.y = y;
            AnimatorSprite__DrawFrame(animator);
            value /= 10;
        }

        drawX -= spacing;
        symbols[0].pos.x = drawX;
        symbols[0].pos.y = y;
        AnimatorSprite__DrawFrame(&symbols[0]);

        {
            AnimatorSprite *animator = &digits[minutes % 10];

            animator->pos.x = drawX - spacing;
            animator->pos.y = y;
            AnimatorSprite__DrawFrame(animator);
        }
    }
    else
    {
        for (i = 0; i < 2; i++)
        {
            drawX -= spacing;
            symbols[2].pos.x = drawX;
            symbols[2].pos.y = y;
            AnimatorSprite__DrawFrame(&symbols[2]);
        }

        drawX -= spacing;
        symbols[1].pos.x = drawX;
        symbols[1].pos.y = y;
        AnimatorSprite__DrawFrame(&symbols[1]);

        for (i = 0; i < 2; i++)
        {
            drawX -= spacing;
            symbols[2].pos.x = drawX;
            symbols[2].pos.y = y;
            AnimatorSprite__DrawFrame(&symbols[2]);
            time /= 10;
        }

        drawX -= spacing;
        symbols[0].pos.x = drawX;
        symbols[0].pos.y = y;
        AnimatorSprite__DrawFrame(&symbols[0]);

        symbols[2].pos.x = drawX - spacing;
        symbols[2].pos.y = y;
        AnimatorSprite__DrawFrame(&symbols[2]);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x28
	ldr r4, [sp, #0x40]
	str r0, [sp]
	mov r0, #7
	mov r5, r2
	mul r0, r4
	add r0, r5, r0
	lsl r0, r0, #0x10
	ldr r7, [sp, #0x44]
	str r1, [sp, #4]
	mov r6, r3
	asr r5, r0, #0x10
	cmp r7, #0
	beq _0215C470
	add r2, sp, #0x20
	mov r0, r7
	add r1, sp, #0x24
	add r2, #2
	add r3, sp, #0x20
	bl AkUtilFrameToTime
	add r0, sp, #0x20
	ldrh r7, [r0, #0]
	mov r0, #0
	str r0, [sp, #0x1c]
_0215C3BC:
	mov r0, r7
	mov r1, #0xa
	bl _u32_div_f
	mov r2, r1
	mov r0, #0x64
	mul r2, r0
	ldr r0, [sp]
	sub r1, r5, r4
	lsl r1, r1, #0x10
	add r0, r0, r2
	asr r5, r1, #0x10
	strh r5, [r0, #8]
	strh r6, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r0, r7
	mov r1, #0xa
	bl _u32_div_f
	mov r7, r0
	ldr r0, [sp, #0x1c]
	add r0, r0, #1
	str r0, [sp, #0x1c]
	cmp r0, #2
	blo _0215C3BC
	ldr r0, [sp, #4]
	sub r1, r5, r4
	lsl r1, r1, #0x10
	add r0, #0x64
	asr r5, r1, #0x10
	strh r5, [r0, #8]
	strh r6, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	add r0, sp, #0x20
	ldrh r7, [r0, #2]
	mov r0, #0
	str r0, [sp, #0x10]
_0215C40A:
	mov r0, r7
	mov r1, #0xa
	bl _u32_div_f
	mov r2, r1
	mov r0, #0x64
	mul r2, r0
	ldr r0, [sp]
	sub r1, r5, r4
	lsl r1, r1, #0x10
	add r0, r0, r2
	asr r5, r1, #0x10
	strh r5, [r0, #8]
	strh r6, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r0, r7
	mov r1, #0xa
	bl _u32_div_f
	mov r7, r0
	ldr r0, [sp, #0x10]
	add r0, r0, #1
	str r0, [sp, #0x10]
	cmp r0, #2
	blo _0215C40A
	sub r0, r5, r4
	lsl r0, r0, #0x10
	asr r5, r0, #0x10
	ldr r0, [sp, #4]
	strh r5, [r0, #8]
	strh r6, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	add r0, sp, #0x20
	ldrh r0, [r0, #4]
	mov r1, #0xa
	bl _u32_div_f
	mov r2, r1
	mov r0, #0x64
	mul r2, r0
	ldr r0, [sp]
	sub r1, r5, r4
	add r0, r0, r2
	strh r1, [r0, #8]
	strh r6, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	add sp, #0x28
	pop {r3, r4, r5, r6, r7, pc}
_0215C470:
	mov r0, #0
	str r0, [sp, #0x14]
	mov r0, r1
	str r0, [sp, #8]
	add r0, #0xc8
	str r0, [sp, #8]
_0215C47C:
	sub r0, r5, r4
	lsl r0, r0, #0x10
	asr r5, r0, #0x10
	ldr r0, [sp, #8]
	strh r5, [r0, #8]
	strh r6, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	ldr r0, [sp, #0x14]
	add r0, r0, #1
	str r0, [sp, #0x14]
	cmp r0, #2
	blo _0215C47C
	ldr r0, [sp, #4]
	sub r1, r5, r4
	lsl r1, r1, #0x10
	add r0, #0x64
	asr r5, r1, #0x10
	strh r5, [r0, #8]
	strh r6, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r0, #0
	str r0, [sp, #0x18]
	ldr r0, [sp, #4]
	str r0, [sp, #0xc]
	add r0, #0xc8
	str r0, [sp, #0xc]
_0215C4B4:
	sub r0, r5, r4
	lsl r0, r0, #0x10
	asr r5, r0, #0x10
	ldr r0, [sp, #0xc]
	strh r5, [r0, #8]
	strh r6, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r0, r7
	mov r1, #0xa
	bl _u32_div_f
	mov r7, r0
	ldr r0, [sp, #0x18]
	add r0, r0, #1
	str r0, [sp, #0x18]
	cmp r0, #2
	blo _0215C4B4
	sub r0, r5, r4
	lsl r0, r0, #0x10
	asr r5, r0, #0x10
	ldr r0, [sp, #4]
	strh r5, [r0, #8]
	strh r6, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	ldr r0, [sp, #4]
	sub r1, r5, r4
	add r0, #0xc8
	strh r1, [r0, #8]
	str r0, [sp, #4]
	strh r6, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	add sp, #0x28
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The time to answer is over.
NONMATCH_FUNC BOOL VSStageClear__HasRunOutOfTime(VSStageClear *work)
{
#ifdef NON_MATCHING
    if (work->timer.time == 0)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	ldr r1, =0x00001834
	ldr r0, [r0, r1]
	cmp r0, #0
	bne _0215C508
	mov r0, #1
	bx lr
_0215C508:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Turns the lights of the characters down, a step each frame, when the question appears.
NONMATCH_FUNC void VSStageClearButtons__LightTweenCallback(TweenTaskEvent event, TweenTask *work, void *arg)
{
#ifdef NON_MATCHING
    VSStageClearButtons *buttons = arg;
    s32 i;
    VecFx32 color;
    VecFx32 start;
    VecFx32 end;

    switch (event)
    {
        case TWEENTASK_EVENT_VALUE_SET:
            for (i = 0; i < LIGHT_COUNT; i++)
            {
                start.x = (buttons->lightColors[i] & GX_RGB_R_MASK) >> GX_RGB_R_SHIFT;
                start.y = (buttons->lightColors[i] & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
                start.z = (buttons->lightColors[i] & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;

                end.x = start.x * 8 / 32;
                end.y = start.y * 8 / 32;
                end.z = start.z * 8 / 32;

                TweenVec3(&color, &start, &end, (s16)((work->timer << FX32_SHIFT) / work->duration), work->curve);
                NNS_G3dGlbLightColor((GXLightId)i, GX_RGB(color.x, color.y, color.z));
            }
            break;

        case TWEENTASK_EVENT_FRAME_START:
        case TWEENTASK_EVENT_FRAME_END:
        case TWEENTASK_EVENT_FINISHED:
        case TWEENTASK_EVENT_DESTROYED:
        case TWEENTASK_EVENT_DESTROY_SENT:
            break;
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x28
	mov r5, r1
	mov r4, r2
	cmp r0, #5
	bhi _0215C5CA
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0215C528:
	.hword _0215C5CA - _0215C528 - 2
	.hword _0215C534 - _0215C528 - 2
	.hword _0215C5CA - _0215C528 - 2
	.hword _0215C5CA - _0215C528 - 2
	.hword _0215C5CA - _0215C528 - 2
	.hword _0215C5CA - _0215C528 - 2
_0215C534:
	mov r6, #0
	mov r7, #0x1c
_0215C538:
	mov r0, #0x26
	lsl r0, r0, #4
	ldrh r0, [r4, r0]
	mov r1, #0x1f
	mov r3, r0
	and r3, r1
	mov r1, #0x26
	str r3, [sp, #4]
	lsl r1, r1, #4
	ldrh r2, [r4, r1]
	mov r1, #0x3e
	lsl r1, r1, #4
	and r1, r2
	asr r2, r1, #5
	mov r1, #0x26
	str r2, [sp, #8]
	lsl r1, r1, #4
	ldrh r3, [r4, r1]
	mov r1, #0x1f
	lsl r1, r1, #0xa
	and r1, r3
	lsl r3, r0, #0x1b
	lsr r0, r3, #0x18
	asr r3, r0, #4
	lsr r3, r3, #0x1b
	add r3, r0, r3
	asr r0, r3, #5
	str r0, [sp, #0x10]
	lsl r0, r2, #3
	asr r2, r0, #4
	lsr r2, r2, #0x1b
	asr r1, r1, #0xa
	add r2, r0, r2
	str r1, [sp, #0xc]
	asr r0, r2, #5
	lsl r1, r1, #3
	str r0, [sp, #0x14]
	asr r0, r1, #4
	lsr r0, r0, #0x1b
	add r0, r1, r0
	asr r0, r0, #5
	str r0, [sp, #0x18]
	ldrh r0, [r5, #0x10]
	ldrh r1, [r5, #0x12]
	lsl r0, r0, #0xc
	bl _s32_div_f
	mov r3, r0
	ldrsh r0, [r5, r7]
	lsl r3, r3, #0x10
	add r1, sp, #4
	str r0, [sp]
	add r0, sp, #0x1c
	add r2, sp, #0x10
	asr r3, r3, #0x10
	bl TweenVec3
	ldr r1, [sp, #0x24]
	ldr r3, [sp, #0x20]
	lsl r2, r1, #0xa
	ldr r1, [sp, #0x1c]
	lsl r3, r3, #5
	orr r1, r3
	orr r1, r2
	lsl r1, r1, #0x10
	mov r0, r6
	lsr r1, r1, #0x10
	bl NNS_G3dGlbLightColor
	add r6, r6, #1
	add r4, r4, #2
	cmp r6, #4
	blt _0215C538
_0215C5CA:
	add sp, #0x28
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Adds the match to the records and saves them; FALSE if the save failed.
NONMATCH_FUNC BOOL VSStageClear__SaveResults(void)
{
#ifdef NON_MATCHING
    BOOL saved = TRUE;
    u16 (*addRecord)(SaveVsRecordType matchResult) = NULL;
    SaveVsRecordType matchResult;

    switch (gameState.vsBattleResult)
    {
        case 1:
            matchResult = SAVE_VSRECORD_WIN;
            break;

        case 2:
            matchResult = SAVE_VSRECORD_LOSS;
            break;

        case 3:
            matchResult = SAVE_VSRECORD_DRAW;
            break;

        default:
            matchResult = SAVE_VSRECORD_DRAW;
            break;
    }

    switch (VSRoomManager__GetUsingNetwork())
    {
        case 0:
            if (gameState.vsBattleType == VSBATTLE_RACE)
                addRecord = SaveGame__AddWirelessRaceRecord;
            else
                addRecord = SaveGame__AddWirelessRingBattleRecord;
            break;

        case 1:
            break;

        case 2: // only online play
            if (gameState.vsBattleType == VSBATTLE_RACE)
                addRecord = SaveGame__AddNetworkRaceRecord;
            else
                addRecord = SaveGame__AddNetworkRingBattleRecord;

            if (VSRoomManager__IsUsingGlobalRoom())
                SaveGame__UpdateOnlineScore(matchResult, VSRoomManager__GetOpponentScore());
            break;
    }

    if (addRecord != NULL)
    {
        addRecord(matchResult);
        SaveGame__Func_206047C(0);
        saved = TrySaveGameData(SAVE_TYPE_PROFILE_VS_RECORDS);
    }

    return saved;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r7, =gameState
	mov r4, #0
	ldr r0, [r7, #0x1c]
	mov r6, #1
	cmp r0, #1
	beq _0215C5E8
	cmp r0, #2
	beq _0215C5EC
	cmp r0, #3
	beq _0215C5F0
	b _0215C5F4
_0215C5E8:
	mov r5, r4
	b _0215C5F6
_0215C5EC:
	mov r5, r6
	b _0215C5F6
_0215C5F0:
	mov r5, #2
	b _0215C5F6
_0215C5F4:
	mov r5, #2
_0215C5F6:
	bl VSRoomManager__GetUsingNetwork
	cmp r0, #0
	beq _0215C608
	cmp r0, #1
	beq _0215C636
	cmp r0, #2
	beq _0215C616
	b _0215C636
_0215C608:
	ldr r0, [r7, #0x20]
	cmp r0, #0
	bne _0215C612
	ldr r4, =SaveGame__AddWirelessRaceRecord
	b _0215C636
_0215C612:
	ldr r4, =SaveGame__AddWirelessRingBattleRecord
	b _0215C636
_0215C616:
	ldr r0, [r7, #0x20]
	cmp r0, #0
	bne _0215C620
	ldr r4, =SaveGame__AddNetworkRaceRecord
	b _0215C622
_0215C620:
	ldr r4, =SaveGame__AddNetworkRingBattleRecord
_0215C622:
	bl VSRoomManager__IsUsingGlobalRoom
	cmp r0, #0
	beq _0215C636
	bl VSRoomManager__GetOpponentScore
	mov r1, r0
	mov r0, r5
	bl SaveGame__UpdateOnlineScore
_0215C636:
	cmp r4, #0
	beq _0215C64C
	mov r0, r5
	blx r4
	mov r0, #0
	bl SaveGame__Func_206047C
	mov r0, #8
	bl TrySaveGameData
	mov r6, r0
_0215C64C:
	mov r0, r6
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The match was a race, and not for rings.
NONMATCH_FUNC BOOL VSStageClear__IsRace(void)
{
#ifdef NON_MATCHING
    if (gameState.vsBattleType == VSBATTLE_RACE)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	ldr r0, =gameState
	ldr r0, [r0, #0x20]
	cmp r0, #0
	bne _0215C670
	mov r0, #1
	bx lr
_0215C670:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the connection to be ready.
NONMATCH_FUNC void VSStageClear__Main(void)
{
#ifdef NON_MATCHING
    switch (VSRoomManager__GetStatus())
    {
        case 0:
            RequestSysEventChange(2);
            NextSysEvent();
            Exit();
            break;

        case 17: // only online play
            RequestSysEventChange(2);
            NextSysEvent();
            gameState.displayDWCErrorCode = TRUE;
            gameState.lastDWCError        = 0;
            VSRoomManager__Func_206150C();
            DestroyVSRoomManager();
            DestroyCurrentTask();
            break;

        case 12:
        case 20:
        case 24:
            VSStageClear__ResetDisplay();
            SetCurrentTaskMainEvent(VSStageClear__Main_SaveResults);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__GetStatus
	cmp r0, #0xc
	bgt _0215C68A
	bge _0215C6E6
	cmp r0, #0
	beq _0215C6C2
	pop {r3, pc}
_0215C68A:
	cmp r0, #0x14
	bgt _0215C69A
	cmp r0, #0x11
	blt _0215C6F0
	beq _0215C6A0
	cmp r0, #0x14
	beq _0215C6E6
	pop {r3, pc}
_0215C69A:
	cmp r0, #0x18
	beq _0215C6E6
	pop {r3, pc}
_0215C6A0:
	mov r0, #2
	bl RequestSysEventChange
	bl NextSysEvent
	ldr r0, =gameState+0x00000100
	mov r1, #1
	str r1, [r0, #0x64]
	mov r1, #0
	str r1, [r0, #0x60]
	bl VSRoomManager__Func_206150C
	bl DestroyVSRoomManager
	bl DestroyCurrentTask
	pop {r3, pc}
_0215C6C2:
	mov r0, #2
	bl RequestSysEventChange
	bl NextSysEvent
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _0215C6DC
	bl ReleaseStageCommonAssets
	bl ReleaseStageCommonArchives
_0215C6DC:
	bl DestroyVSRoomManager
	bl DestroyCurrentTask
	pop {r3, pc}
_0215C6E6:
	bl VSStageClear__ResetDisplay
	ldr r0, =VSStageClear__Main_SaveResults
	bl SetCurrentTaskMainEvent
_0215C6F0:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Saves the results, then ends the match's traffic.
NONMATCH_FUNC void VSStageClear__Main_SaveResults(void)
{
#ifdef NON_MATCHING
    if (VSRoomManager__GetStatus() == 0)
    {
        RequestSysEventChange(2);
        NextSysEvent();
        Exit();
    }
    else if (!VSStageClear__SaveResults())
    {
        RequestSysEventChange(3);
        NextSysEvent();
        Exit();
    }
    else
    {
        switch (VSRoomManager__GetUsingNetwork())
        {
            case 0:
            case 1:
                VSRoomManager__PrepareSendBuffer();
                SetCurrentTaskMainEvent(VSStageClear__Main_AwaitSync);
                break;

            case 2: // only online play
                VSRoomManager__Func_20618A8();
                SetCurrentTaskMainEvent(VSStageClear__Main_AwaitSignOut);
                break;
        }
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__GetStatus
	cmp r0, #0
	beq _0215C70A
	cmp r0, #0x18
	b _0215C72E
_0215C70A:
	mov r0, #2
	bl RequestSysEventChange
	bl NextSysEvent
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _0215C724
	bl ReleaseStageCommonAssets
	bl ReleaseStageCommonArchives
_0215C724:
	bl DestroyVSRoomManager
	bl DestroyCurrentTask
	pop {r3, pc}
_0215C72E:
	bl VSStageClear__SaveResults
	cmp r0, #0
	bne _0215C75A
	mov r0, #3
	bl RequestSysEventChange
	bl NextSysEvent
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _0215C750
	bl ReleaseStageCommonAssets
	bl ReleaseStageCommonArchives
_0215C750:
	bl DestroyVSRoomManager
	bl DestroyCurrentTask
	pop {r3, pc}
_0215C75A:
	bl VSRoomManager__GetUsingNetwork
	cmp r0, #0
	beq _0215C76C
	cmp r0, #1
	beq _0215C76C
	cmp r0, #2
	beq _0215C778
	pop {r3, pc}
_0215C76C:
	bl VSRoomManager__PrepareSendBuffer
	ldr r0, =VSStageClear__Main_AwaitSync
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
_0215C778:
	bl VSRoomManager__Func_20618A8
	ldr r0, =VSStageClear__Main_AwaitSignOut
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Serves only the online play: waits for the match to be reported.
NONMATCH_FUNC void VSStageClear__Main_AwaitSignOut(void)
{
#ifdef NON_MATCHING
    switch (VSRoomManager__GetStatus())
    {
        case 0:
            RequestSysEventChange(2);
            NextSysEvent();
            DestroyVSRoomManager();
            DestroyCurrentTask();
            break;

        case 20:
            VSRoomManager__PrepareSendBuffer();
            SetCurrentTaskMainEvent(VSStageClear__Main_AwaitSync);
            break;

        case 19:
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__GetStatus
	cmp r0, #0
	beq _0215C7A0
	cmp r0, #0x13
	beq _0215C7BE
	cmp r0, #0x14
	beq _0215C7B4
	pop {r3, pc}
_0215C7A0:
	mov r0, #2
	bl RequestSysEventChange
	bl NextSysEvent
	bl DestroyVSRoomManager
	bl DestroyCurrentTask
	pop {r3, pc}
_0215C7B4:
	bl VSRoomManager__PrepareSendBuffer
	ldr r0, =VSStageClear__Main_AwaitSync
	bl SetCurrentTaskMainEvent
_0215C7BE:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Once both consoles are here, makes the screen.
NONMATCH_FUNC void VSStageClear__Main_AwaitSync(void)
{
#ifdef NON_MATCHING
    if (VSRoomManager__GetStatus() == 0)
    {
        RequestSysEventChange(2);
        NextSysEvent();
        Exit();
    }
    else if (VSRoomManager__Func_20619B4())
    {
        VSStageClear__Init(GetCurrentTask());
        VSRoomManager__PrepareSendBuffer();
        SetCurrentTaskMainEvent(VSStageClear__Main_FadeIn);
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bne _0215C7F2
	mov r0, #2
	bl RequestSysEventChange
	bl NextSysEvent
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _0215C7E8
	bl ReleaseStageCommonAssets
	bl ReleaseStageCommonArchives
_0215C7E8:
	bl DestroyVSRoomManager
	bl DestroyCurrentTask
	pop {r3, pc}
_0215C7F2:
	bl VSRoomManager__Func_20619B4
	cmp r0, #0
	beq _0215C80C
	bl GetCurrentTask
	bl VSStageClear__Init
	bl VSRoomManager__PrepareSendBuffer
	ldr r0, =VSStageClear__Main_FadeIn
	bl SetCurrentTaskMainEvent
_0215C80C:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Once both have the screen made, shows it.
NONMATCH_FUNC void VSStageClear__Main_FadeIn(void)
{
#ifdef NON_MATCHING
    if (VSRoomManager__GetStatus() == 0)
    {
        VSStageClear__Leave(LEAVE_LOST_CONNECTION);
    }
    else if (VSRoomManager__Func_20619B4())
    {
        if (renderCoreGFXControlA.brightness != RENDERCORE_BRIGHTNESS_DEFAULT)
        {
            CreateDrawFadeTask(renderCoreGFXControlA.brightness < 0 ? (DRAW_FADE_TASK_FLAG_FADE_TO_BLACK)
                                                                     : (DRAW_FADE_TASK_FLAG_FADE_TO_BLACK | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS),
                               FLOAT_TO_FX32(1.0));
        }

        PlaySysTrack(SYS_TRACK_RESULTS, FALSE);
        SetCurrentTaskMainEvent(VSStageClear__Main_AwaitAnswers);
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bne _0215C826
	mov r0, #2
	bl VSStageClear__Leave
	pop {r3, pc}
_0215C826:
	bl VSRoomManager__Func_20619B4
	cmp r0, #0
	beq _0215C85A
	ldr r1, =renderCoreGFXControlA+0x00000040
	mov r0, #0x18
	ldrsh r0, [r1, r0]
	cmp r0, #0
	beq _0215C84C
	bge _0215C83E
	mov r0, #2
	b _0215C840
_0215C83E:
	mov r0, #3
_0215C840:
	lsl r0, r0, #0x10
	mov r1, #1
	lsr r0, r0, #0x10
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
_0215C84C:
	mov r0, #0x2a
	mov r1, #0
	bl PlaySysTrack
	ldr r0, =VSStageClear__Main_AwaitAnswers
	bl SetCurrentTaskMainEvent
_0215C85A:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Trades packets until the other console has answered.
NONMATCH_FUNC void VSStageClear__Main_AwaitAnswers(void)
{
#ifdef NON_MATCHING
    VSStageClear *work = GetWork();
    VSStageClearPacket packet;
    VSStageClearPacket *received;

    if (VSRoomManager__GetStatus() == 0)
    {
        VSStageClear__Leave(LEAVE_LOST_CONNECTION);
        return;
    }

    received = (VSStageClearPacket *)VSRoomManager__GetUnknown2();
    if (VSRoomManager__Func_2061A24())
    {
        MI_CpuCopy8(received, &packet, sizeof(packet));
        VSRoomManager__SendData(&packet, sizeof(packet));
    }

    if ((received->flags & (PACKET_HOST_NO | PACKET_GUEST_NO)) != 0)
        SetCurrentTaskMainEvent(VSStageClear__Main_AwaitBothAnswers);
#else
    // clang-format off
	push {r4, lr}
	sub sp, #0x10
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bne _0215C882
	mov r0, #2
	bl VSStageClear__Leave
	add sp, #0x10
	pop {r4, pc}
_0215C882:
	bl VSRoomManager__GetUnknown2
	mov r4, r0
	bl VSRoomManager__Func_2061A24
	cmp r0, #0
	beq _0215C8A2
	mov r0, r4
	add r1, sp, #0
	mov r2, #0x10
	bl MI_CpuCopy8
	add r0, sp, #0
	mov r1, #0x10
	bl VSRoomManager__SendData
_0215C8A2:
	ldrh r1, [r4, #0xe]
	mov r0, #5
	lsl r0, r0, #6
	tst r0, r1
	beq _0215C8B2
	ldr r0, =VSStageClear__Main_AwaitBothAnswers
	bl SetCurrentTaskMainEvent
_0215C8B2:
	add sp, #0x10
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sends that this player doesn't want another match.
NONMATCH_FUNC void VSStageClear__Main_SendNo(void)
{
#ifdef NON_MATCHING
    VSStageClearPacket packet;

    if (VSRoomManager__GetStatus() == 0)
    {
        VSStageClear__Leave(LEAVE_LOST_CONNECTION);
    }
    else if (VSRoomManager__Func_2061A24())
    {
        MI_CpuCopy8(VSRoomManager__GetUnknown2(), &packet, sizeof(packet));

        if (VSRoomManager__IsHost())
            packet.flags |= PACKET_HOST_NO;
        else
            packet.flags |= PACKET_GUEST_NO;

        VSRoomManager__SendData(&packet, sizeof(packet));
        SetTaskMainEvent(VSStageClear__Singleton, VSStageClear__Main_AwaitBothAnswers);
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #0x10
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bne _0215C8D6
	mov r0, #2
	bl VSStageClear__Leave
	add sp, #0x10
	pop {r3, pc}
_0215C8D6:
	bl VSRoomManager__Func_2061A24
	cmp r0, #0
	beq _0215C916
	bl VSRoomManager__GetUnknown2
	add r1, sp, #0
	mov r2, #0x10
	bl MI_CpuCopy8
	bl VSRoomManager__IsHost
	cmp r0, #0
	add r1, sp, #0
	beq _0215C8FA
	ldrh r2, [r1, #0xe]
	mov r0, #0x40
	b _0215C900
_0215C8FA:
	ldrh r2, [r1, #0xe]
	mov r0, #1
	lsl r0, r0, #8
_0215C900:
	orr r0, r2
	strh r0, [r1, #0xe]
	add r0, sp, #0
	mov r1, #0x10
	bl VSRoomManager__SendData
	ldr r0, =VSStageClear__Singleton
	ldr r1, =VSStageClear__Main_AwaitBothAnswers
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
_0215C916:
	add sp, #0x10
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sends that this player wants another match.
NONMATCH_FUNC void VSStageClear__Main_SendYes(void)
{
#ifdef NON_MATCHING
    VSStageClearPacket packet;

    if (VSRoomManager__GetStatus() == 0)
    {
        VSStageClear__Leave(LEAVE_LOST_CONNECTION);
    }
    else if (VSRoomManager__Func_2061A24())
    {
        MI_CpuCopy8(VSRoomManager__GetUnknown2(), &packet, sizeof(packet));

        if (VSRoomManager__IsHost())
            packet.flags |= PACKET_HOST_YES;
        else
            packet.flags |= PACKET_GUEST_YES;

        VSRoomManager__SendData(&packet, sizeof(packet));
        SetTaskMainEvent(VSStageClear__Singleton, VSStageClear__Main_AwaitBothAnswers);
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #0x10
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bne _0215C93A
	mov r0, #2
	bl VSStageClear__Leave
	add sp, #0x10
	pop {r3, pc}
_0215C93A:
	bl VSRoomManager__Func_2061A24
	cmp r0, #0
	beq _0215C978
	bl VSRoomManager__GetUnknown2
	add r1, sp, #0
	mov r2, #0x10
	bl MI_CpuCopy8
	bl VSRoomManager__IsHost
	cmp r0, #0
	add r1, sp, #0
	beq _0215C95E
	ldrh r2, [r1, #0xe]
	mov r0, #0x20
	b _0215C962
_0215C95E:
	ldrh r2, [r1, #0xe]
	mov r0, #0x80
_0215C962:
	orr r0, r2
	strh r0, [r1, #0xe]
	add r0, sp, #0
	mov r1, #0x10
	bl VSRoomManager__SendData
	ldr r0, =VSStageClear__Singleton
	ldr r1, =VSStageClear__Main_AwaitBothAnswers
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
_0215C978:
	add sp, #0x10
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Goes on when either refuses or both accept.
NONMATCH_FUNC void VSStageClear__Main_AwaitBothAnswers(void)
{
#ifdef NON_MATCHING
    VSStageClearPacket packet;
    VSStageClearPacket *received;

    if (VSRoomManager__GetStatus() == 0)
    {
        VSStageClear__Leave(LEAVE_LOST_CONNECTION);
        return;
    }

    received = (VSStageClearPacket *)VSRoomManager__GetUnknown2();
    if (VSRoomManager__Func_2061A24())
    {
        MI_CpuCopy8(received, &packet, sizeof(packet));
        VSRoomManager__SendData(&packet, sizeof(packet));
    }

    if ((received->flags & (PACKET_HOST_NO | PACKET_GUEST_NO)) != 0 || ((received->flags & PACKET_HOST_YES) != 0 && (received->flags & PACKET_GUEST_YES) != 0))
    {
        GetWork()->timer.time = -1;

        if (VSRoomManager__GetUsingNetwork() == 2)
            VSRoomManager__Func_2061888(FALSE);

        VSRoomManager__PrepareSendBuffer();
        SetTaskMainEvent(VSStageClear__Singleton, VSStageClear__Main_Decide);
    }
#else
    // clang-format off
	push {r4, lr}
	sub sp, #0x10
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bne _0215C99A
	mov r0, #2
	bl VSStageClear__Leave
	add sp, #0x10
	pop {r4, pc}
_0215C99A:
	bl VSRoomManager__GetUnknown2
	mov r4, r0
	bl VSRoomManager__Func_2061A24
	cmp r0, #0
	beq _0215C9BA
	mov r0, r4
	add r1, sp, #0
	mov r2, #0x10
	bl MI_CpuCopy8
	add r0, sp, #0
	mov r1, #0x10
	bl VSRoomManager__SendData
_0215C9BA:
	ldrh r1, [r4, #0xe]
	mov r0, #5
	lsl r0, r0, #6
	tst r0, r1
	bne _0215C9D0
	mov r0, #0x20
	tst r0, r1
	beq _0215CA02
	mov r0, #0x80
	tst r0, r1
	beq _0215CA02
_0215C9D0:
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x0000169C
	add r2, r0, r1
	mov r1, #0
	mov r0, #0x66
	mvn r1, r1
	lsl r0, r0, #2
	str r1, [r2, r0]
	bl VSRoomManager__GetUsingNetwork
	cmp r0, #2
	bne _0215C9F4
	mov r0, #0
	bl VSRoomManager__Func_2061888
_0215C9F4:
	bl VSRoomManager__PrepareSendBuffer
	ldr r0, =VSStageClear__Singleton
	ldr r1, =VSStageClear__Main_Decide
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
_0215CA02:
	add sp, #0x10
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Starts the next match, or leaves.
NONMATCH_FUNC void VSStageClear__Main_Decide(void)
{
#ifdef NON_MATCHING
    VSStageClearPacket packet;
    VSStageClearPacket *received;

    if (VSRoomManager__GetStatus() == 0)
    {
        VSStageClear__Leave(LEAVE_LOST_CONNECTION);
        return;
    }

    received = (VSStageClearPacket *)VSRoomManager__GetUnknown2();
    if (VSRoomManager__Func_2061A24())
    {
        MI_CpuCopy8(received, &packet, sizeof(packet));
        VSRoomManager__SendData(&packet, sizeof(packet));
    }

    if (!VSRoomManager__Func_20619B4())
        return;

    if ((received->flags & (PACKET_HOST_NO | PACKET_GUEST_NO)) != 0)
    {
        BOOL otherRefused = FALSE;

        if (VSRoomManager__IsHost())
        {
            if ((received->flags & PACKET_HOST_NO) == 0 && (received->flags & PACKET_GUEST_NO) != 0)
                otherRefused = TRUE;
        }
        else
        {
            if ((received->flags & PACKET_HOST_NO) != 0 && (received->flags & PACKET_GUEST_NO) == 0)
                otherRefused = TRUE;
        }

        // the lobby reads this to say that the other player left
        if (otherRefused)
            gameState.cutscene.field_C |= 1; //?
        else
            gameState.cutscene.field_C &= ~1; //?

        RequestSysEventChange(1);

        if (VSRoomManager__GetUsingNetwork() == 2)
            VSRoomManager__Func_2061824();
        else
            VSRoomManager__Func_206150C();

        SetTaskMainEvent(VSStageClear__Singleton, VSStageClear__Main_AwaitDisconnect);
    }
    else
    {
        CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS | DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FLOAT_TO_FX32(1.0));
        SetTaskMainEvent(VSStageClear__Singleton, VSStageClear__Main_FadeOut);
    }
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #0x10
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bne _0215CA2A
	mov r0, #2
	bl VSStageClear__Leave
	add sp, #0x10
	pop {r4, r5, r6, pc}
_0215CA2A:
	bl VSRoomManager__GetUnknown2
	mov r4, r0
	bl VSRoomManager__Func_2061A24
	cmp r0, #0
	beq _0215CA4A
	mov r0, r4
	add r1, sp, #0
	mov r2, #0x10
	bl MI_CpuCopy8
	add r0, sp, #0
	mov r1, #0x10
	bl VSRoomManager__SendData
_0215CA4A:
	bl VSRoomManager__Func_20619B4
	cmp r0, #0
	beq _0215CAE8
	ldrh r1, [r4, #0xe]
	mov r0, #5
	lsl r0, r0, #6
	tst r0, r1
	beq _0215CAD4
	ldr r5, =gameState
	mov r6, #0
	bl VSRoomManager__IsHost
	cmp r0, #0
	ldrh r1, [r4, #0xe]
	beq _0215CA7C
	mov r0, #0x40
	mov r2, r1
	tst r2, r0
	bne _0215CA8C
	add r0, #0xc0
	tst r0, r1
	beq _0215CA8C
	mov r6, #1
	b _0215CA8C
_0215CA7C:
	mov r0, #0x40
	mov r2, r1
	tst r2, r0
	beq _0215CA8C
	add r0, #0xc0
	tst r0, r1
	bne _0215CA8C
	mov r6, #1
_0215CA8C:
	cmp r6, #0
	beq _0215CAA0
	mov r0, r5
	add r0, #0xd8
	ldr r1, [r0, #0]
	mov r0, #1
	orr r0, r1
	add r5, #0xd8
	str r0, [r5]
	b _0215CAAE
_0215CAA0:
	mov r0, r5
	add r0, #0xd8
	ldr r1, [r0, #0]
	mov r0, #1
	bic r1, r0
	add r5, #0xd8
	str r1, [r5]
_0215CAAE:
	mov r0, #1
	bl RequestSysEventChange
	bl VSRoomManager__GetUsingNetwork
	cmp r0, #2
	bne _0215CAC2
	bl VSRoomManager__Func_2061824
	b _0215CAC6
_0215CAC2:
	bl VSRoomManager__Func_206150C
_0215CAC6:
	ldr r0, =VSStageClear__Singleton
	ldr r1, =VSStageClear__Main_AwaitDisconnect
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	add sp, #0x10
	pop {r4, r5, r6, pc}
_0215CAD4:
	mov r1, #1
	mov r0, #5
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	ldr r0, =VSStageClear__Singleton
	ldr r1, =VSStageClear__Main_FadeOut
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
_0215CAE8:
	add sp, #0x10
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the connection to end, then fades out.
NONMATCH_FUNC void VSStageClear__Main_AwaitDisconnect(void)
{
#ifdef NON_MATCHING
    VSStageClear *work = TaskGetWorkCurrent(VSStageClear);

    switch (VSRoomManager__GetStatus())
    {
        case 0:
            VSStageClear__Leave(LEAVE_LOST_CONNECTION);
            break;

        case 17:
        case 22:
            DestroyVSRoomManager();
            work->ownsRoom = FALSE;
            RenderCore_DisableSoftReset(FALSE);
            RenderCore_SetNextFoldMode(FOLD_TOGGLE_SLEEP);
            CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS | DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FLOAT_TO_FX32(1.0));
            SetTaskMainEvent(VSStageClear__Singleton, VSStageClear__Main_FadeOut);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0
	beq _0215CB16
	cmp r0, #0x11
	beq _0215CB1E
	cmp r0, #0x16
	beq _0215CB1E
	pop {r4, pc}
_0215CB16:
	mov r0, #2
	bl VSStageClear__Leave
	pop {r4, pc}
_0215CB1E:
	bl DestroyVSRoomManager
	ldr r1, =0x000018C8
	mov r0, #0
	str r0, [r4, r1]
	bl RenderCore_DisableSoftReset
	mov r0, #0
	bl RenderCore_SetNextFoldMode
	mov r1, #1
	mov r0, #5
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	ldr r0, =VSStageClear__Singleton
	ldr r1, =VSStageClear__Main_FadeOut
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Once black, releases everything and goes on to what was asked.
NONMATCH_FUNC void VSStageClear__Main_FadeOut(void)
{
#ifdef NON_MATCHING
    VSStageClear *work = GetWork();

    if (IsDrawFadeTaskFinished())
    {
        DestroyDrawFadeTask();
        VSStageClear__Release(VSStageClear__Singleton);
        NextSysEvent();
        DestroyCurrentTask();
    }
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _0215CB7A
	bl DestroyDrawFadeTask
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl VSStageClear__Release
	bl NextSysEvent
	bl DestroyCurrentTask
_0215CB7A:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Fades out when the connection is lost or the time to answer is over.
NONMATCH_FUNC void VSStageClear__Main_TimedOut(void)
{
#ifdef NON_MATCHING
    CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS | DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FLOAT_TO_FX32(1.0));
    SetTaskMainEvent(VSStageClear__Singleton, VSStageClear__Main_FadeOut);
#else
    // clang-format off
	push {r3, lr}
	mov r1, #1
	mov r0, #5
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	ldr r0, =VSStageClear__Singleton
	ldr r1, =VSStageClear__Main_FadeOut
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Scrolls the backgrounds and animates the header.
NONMATCH_FUNC void VSStageClearModeHeader__Main1(void)
{
#ifdef NON_MATCHING
    VSStageClearModeHeader *header = &GetWork()->header;
    u16 step;

    header->scroll += BOUNCE_STEP;
    step = header->scroll >> FX32_SHIFT;
    if (step != 0)
    {
        renderCoreGFXControlA.bgPosition[2].x += step;
        renderCoreGFXControlA.bgPosition[2].y += step;
        renderCoreGFXControlB.bgPosition[1].x += step;
        renderCoreGFXControlB.bgPosition[1].y += step;
        header->scroll &= 0xFFF;
    }

    AnimatorSprite__ProcessAnimation(&header->animators[0], NULL, NULL);
    AnimatorSprite__ProcessAnimation(&header->animators[1], NULL, NULL);
    AnimatorSprite__ProcessAnimation(&header->animators[2], NULL, NULL);
    VSState__ProcessAnimations();
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r1, #0x4d
	add r4, #0x64
	lsl r1, r1, #2
	ldr r2, [r4, r1]
	ldr r0, =0x00000555
	add r0, r2, r0
	str r0, [r4, r1]
	ldr r0, [r4, r1]
	lsl r0, r0, #4
	lsr r0, r0, #0x10
	beq _0215CBE6
	ldr r2, =renderCoreGFXControlA
	ldrh r3, [r2, #8]
	add r3, r3, r0
	strh r3, [r2, #8]
	ldrh r3, [r2, #0xa]
	add r3, r3, r0
	strh r3, [r2, #0xa]
	ldr r2, =renderCoreGFXControlB
	ldrh r3, [r2, #4]
	add r3, r3, r0
	strh r3, [r2, #4]
	ldrh r3, [r2, #6]
	add r0, r3, r0
	strh r0, [r2, #6]
	ldr r2, [r4, r1]
	ldr r0, =0x00000FFF
	and r0, r2
	str r0, [r4, r1]
_0215CBE6:
	mov r0, r4
	mov r1, #0
	add r0, #8
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	mov r1, #0
	add r0, #0x6c
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r4, #0xd0
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	bl VSState__ProcessAnimations
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the header.
NONMATCH_FUNC void VSStageClearModeHeader__Main2(void)
{
#ifdef NON_MATCHING
    VSStageClearModeHeader *header = &GetWork()->header;

    AnimatorSprite__DrawFrame(&header->animators[0]);
    AnimatorSprite__DrawFrame(&header->animators[1]);
    AnimatorSprite__DrawFrame(&header->animators[2]);
    VSState__Draw();
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	add r4, #0x64
	mov r0, r4
	add r0, #8
	bl AnimatorSprite__DrawFrame
	mov r0, r4
	add r0, #0x6c
	bl AnimatorSprite__DrawFrame
	add r4, #0xd0
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	bl VSState__Draw
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The characters wait, then react to the result.
NONMATCH_FUNC void VSStageClearPlayers__Main1(void)
{
#ifdef NON_MATCHING
    VSStageClear *work = GetWork();

    if (work->players.timer++ >= PLAYERS_WAIT)
    {
        if (work->result.winner == WINNER_PLAYER2)
            PlaySysSfx(SYS_SFX_WIN);
        else if (work->result.winner == WINNER_PLAYER1)
            PlaySysSfx(SYS_SFX_LOSE);

        SetCurrentTaskMainEvent(VSStageClearPlayers__Main_Animate);
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x67
	lsl r1, r1, #2
	add r4, r0, r1
	ldr r1, =0x0000049C
	ldr r3, [r4, r1]
	add r2, r3, #1
	str r2, [r4, r1]
	cmp r3, #0xa0
	blt _0215CC8E
	ldr r0, [r0, #0x58]
	cmp r0, #1
	bne _0215CC7E
	mov r0, #8
	bl PlaySysSfx
	b _0215CC88
_0215CC7E:
	cmp r0, #0
	bne _0215CC88
	mov r0, #9
	bl PlaySysSfx
_0215CC88:
	ldr r0, =VSStageClearPlayers__Main_Animate
	bl SetCurrentTaskMainEvent
_0215CC8E:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Animates the characters.
NONMATCH_FUNC void VSStageClearPlayers__Main_Animate(void)
{
#ifdef NON_MATCHING
    VSStageClearPlayers *players = &GetWork()->players;

    AnimatorMDL__ProcessAnimation(&players->models[0]);
    AnimatorMDL__ProcessAnimation(&players->models[1]);
    AnimatorMDL__ProcessAnimation(&players->models[2]);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x67
	lsl r1, r1, #2
	add r4, r0, r1
	mov r0, r4
	add r0, #8
	bl AnimatorMDL__ProcessAnimation
	mov r0, #0x53
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorMDL__ProcessAnimation
	mov r0, #0x29
	lsl r0, r0, #4
	add r0, r4, r0
	bl AnimatorMDL__ProcessAnimation
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the characters and their signs.
NONMATCH_FUNC void VSStageClearPlayers__Main2(void)
{
#ifdef NON_MATCHING
    VSStageClearPlayers *players = &GetWork()->players;

    AnimatorMDL__Draw(&players->models[0]);
    AnimatorMDL__Draw(&players->models[1]);
    AnimatorMDL__Draw(&players->models[2]);
    AnimatorSprite__DrawFrame(&players->animators[0]);
    AnimatorSprite__DrawFrame(&players->animators[1]);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x67
	lsl r1, r1, #2
	add r4, r0, r1
	mov r0, r4
	add r0, #8
	bl AnimatorMDL__Draw
	mov r0, #0x53
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorMDL__Draw
	mov r0, #0x29
	lsl r0, r0, #4
	add r0, r4, r0
	bl AnimatorMDL__Draw
	mov r0, #0xf5
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorSprite__DrawFrame
	ldr r0, =0x00000438
	add r0, r4, r0
	bl AnimatorSprite__DrawFrame
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits before the words that say who won.
NONMATCH_FUNC void VSStageClearResults__Main1(void)
{
#ifdef NON_MATCHING
    VSStageClearResults *results = &GetWork()->results;

    AnimatorSprite__ProcessAnimation(&results->animators[2], NULL, NULL);
    AnimatorSprite__ProcessAnimation(&results->animators[3], NULL, NULL);

    if (results->timer++ >= RESULTS_WAIT)
    {
        results->timer = 0;
        SetCurrentTaskMainEvent(VSStageClearResults__Main_Zoom);
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x0000063C
	add r4, r0, r1
	mov r0, r4
	mov r1, #0
	add r0, #0xd0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x4d
	lsl r0, r0, #2
	mov r1, #0
	add r0, r4, r0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x69
	lsl r0, r0, #2
	ldr r2, [r4, r0]
	add r1, r2, #1
	str r1, [r4, r0]
	cmp r2, #0x78
	blt _0215CD58
	mov r1, #0
	str r1, [r4, r0]
	ldr r0, =VSStageClearResults__Main_Zoom
	bl SetCurrentTaskMainEvent
_0215CD58:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The words shrink onto the screen.
NONMATCH_FUNC void VSStageClearResults__Main_Zoom(void)
{
#ifdef NON_MATCHING
    VSStageClearResults *results = &GetWork()->results;

    AnimatorSprite__ProcessAnimation(&results->animators[2], NULL, NULL);
    AnimatorSprite__ProcessAnimation(&results->animators[3], NULL, NULL);

    results->scale = TweenValue(FLOAT_TO_FX32(2.0), FLOAT_TO_FX32(1.0), (results->timer << FX32_SHIFT) / RESULTS_ZOOM_TIME, -FLOAT_TO_FX32(2.0));

    if (results->timer++ >= RESULTS_ZOOM_TIME)
    {
        ShakeScreen(SHAKE_RESULT);
        PlaySysSfx(SYS_SFX_STAMP);
        results->timer = 0;
        SetCurrentTaskMainEvent(VSStageClearResults__Main_Shake);
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x0000063C
	add r4, r0, r1
	mov r0, r4
	mov r1, #0
	add r0, #0xd0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x4d
	lsl r0, r0, #2
	mov r1, #0
	add r0, r4, r0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r2, #0x69
	lsl r2, r2, #2
	ldr r2, [r4, r2]
	mov r0, #2
	lsl r3, r2, #0xc
	asr r2, r3, #3
	lsr r2, r2, #0x1c
	add r2, r3, r2
	lsl r0, r0, #0xc
	lsl r2, r2, #0xc
	ldr r3, =0xFFFFE000
	lsr r1, r0, #1
	asr r2, r2, #0x10
	bl TweenValue
	mov r1, #0x66
	lsl r1, r1, #2
	str r0, [r4, r1]
	mov r0, r1
	add r0, #0xc
	ldr r2, [r4, r0]
	mov r0, r1
	add r0, #0xc
	ldr r0, [r4, r0]
	add r1, #0xc
	add r0, r0, #1
	str r0, [r4, r1]
	cmp r2, #0x10
	blt _0215CDE4
	mov r0, #7
	bl ShakeScreen
	mov r0, #7
	bl PlaySysSfx
	mov r0, #0x69
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r4, r0]
	ldr r0, =VSStageClearResults__Main_Shake
	bl SetCurrentTaskMainEvent
_0215CDE4:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The words shake as they land.
NONMATCH_FUNC void VSStageClearResults__Main_Shake(void)
{
#ifdef NON_MATCHING
    VSStageClearResults *results = &GetWork()->results;

    AnimatorSprite__ProcessAnimation(&results->animators[2], NULL, NULL);
    AnimatorSprite__ProcessAnimation(&results->animators[3], NULL, NULL);

    results->animators[0].pos.x = (GetScreenShakeOffsetX() >> FX32_SHIFT) + 68;
    results->animators[0].pos.y = (GetScreenShakeOffsetY() >> FX32_SHIFT) + 136;
    results->animators[1].pos.x = (GetScreenShakeOffsetY() >> FX32_SHIFT) + 188;
    results->animators[1].pos.y = (GetScreenShakeOffsetX() >> FX32_SHIFT) + 136;

    if (results->timer++ >= RESULTS_SHAKE_TIME)
    {
        ShakeScreen(SHAKE_NONE);
        results->tasks[0] = NULL; // this task, which the screen's release would otherwise destroy again
        DestroyCurrentTask();
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x0000063C
	add r4, r0, r1
	mov r0, r4
	mov r1, #0
	add r0, #0xd0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x4d
	lsl r0, r0, #2
	mov r1, #0
	add r0, r4, r0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r5, r4
	add r5, #8
	bl GetScreenShakeOffsetX
	asr r0, r0, #0xc
	add r0, #0x44
	strh r0, [r5, #8]
	bl GetScreenShakeOffsetY
	asr r0, r0, #0xc
	add r0, #0x88
	strh r0, [r5, #0xa]
	mov r5, r4
	add r5, #0x6c
	bl GetScreenShakeOffsetY
	asr r0, r0, #0xc
	add r0, #0xbc
	strh r0, [r5, #8]
	bl GetScreenShakeOffsetX
	asr r0, r0, #0xc
	add r0, #0x88
	strh r0, [r5, #0xa]
	mov r0, #0x69
	lsl r0, r0, #2
	ldr r2, [r4, r0]
	add r1, r2, #1
	str r1, [r4, r0]
	cmp r2, #0x64
	blt _0215CE6C
	mov r0, #0
	bl ShakeScreen
	mov r0, #0
	str r0, [r4]
	bl DestroyCurrentTask
_0215CE6C:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the result, scaled while it comes in.
NONMATCH_FUNC void VSStageClearResults__Main2(void)
{
#ifdef NON_MATCHING
    VSStageClearResults *results = &GetWork()->results;

    if (results->scale > 0)
    {
        if (results->scale == SCALE_ONE)
        {
            AnimatorSprite__DrawFrame(&results->animators[0]);
            AnimatorSprite__DrawFrame(&results->animators[1]);
        }
        else
        {
            AnimatorSprite__DrawFrameRotoZoom(&results->animators[0], results->scale, results->scale, 0);
            AnimatorSprite__DrawFrameRotoZoom(&results->animators[1], results->scale, results->scale, 0);
        }
    }

    AnimatorSprite__DrawFrame(&results->animators[2]);
    AnimatorSprite__DrawFrame(&results->animators[3]);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x0000063C
	add r4, r0, r1
	mov r0, #0x66
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	cmp r1, #0
	ble _0215CEC8
	mov r0, #1
	lsl r0, r0, #0xc
	cmp r1, r0
	bne _0215CEAA
	mov r0, r4
	add r0, #8
	bl AnimatorSprite__DrawFrame
	mov r0, r4
	add r0, #0x6c
	bl AnimatorSprite__DrawFrame
	b _0215CEC8
_0215CEAA:
	mov r0, r4
	add r0, #8
	mov r2, r1
	mov r3, #0
	bl AnimatorSprite__DrawFrameRotoZoom
	mov r0, #0x66
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	mov r0, r4
	add r0, #0x6c
	mov r2, r1
	mov r3, #0
	bl AnimatorSprite__DrawFrameRotoZoom
_0215CEC8:
	mov r0, r4
	add r0, #0xd0
	bl AnimatorSprite__DrawFrame
	mov r0, #0x4d
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorSprite__DrawFrame
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits before the scores slide in.
NONMATCH_FUNC void VSStageClearScoreDisplay__Main1(void)
{
#ifdef NON_MATCHING
    VSStageClearScoreDisplay *score = &GetWork()->score;

    if (score->timer++ >= SCORE_WAIT)
    {
        score->timer = 0;
        SetCurrentTaskMainEvent(VSStageClearScoreDisplay__Main_SlideIn);
    }
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x000007E4
	add r3, r0, r1
	ldr r0, =0x00000B74
	ldr r2, [r3, r0]
	add r1, r2, #1
	str r1, [r3, r0]
	cmp r2, #8
	blt _0215CF08
	mov r1, #0
	str r1, [r3, r0]
	ldr r0, =VSStageClearScoreDisplay__Main_SlideIn
	bl SetCurrentTaskMainEvent
_0215CF08:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The scores slide in from both sides.
NONMATCH_FUNC void VSStageClearScoreDisplay__Main_SlideIn(void)
{
#ifdef NON_MATCHING
    VSStageClearScoreDisplay *score = &GetWork()->score;

    score->pos[0].x = TweenValue(-184, 16, (score->timer << FX32_SHIFT) / SCORE_SLIDE_TIME, -FLOAT_TO_FX32(1.0));
    score->pos[1].x = TweenValue(440, 240, (score->timer << FX32_SHIFT) / SCORE_SLIDE_TIME, -FLOAT_TO_FX32(1.0));

    if (score->timer++ >= SCORE_SLIDE_TIME)
    {
        PlaySysSfx(SYS_SFX_SCORE);
        score->timer = 0;
        SetCurrentTaskMainEvent(VSStageClearScoreDisplay__Main_Wait);
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x000007E4
	ldr r2, =0x00000B74
	add r4, r0, r1
	ldr r2, [r4, r2]
	mov r0, #0xb7
	lsl r3, r2, #0xc
	asr r2, r3, #4
	lsr r2, r2, #0x1b
	add r2, r3, r2
	lsl r2, r2, #0xb
	ldr r3, =0xFFFFF000
	mvn r0, r0
	mov r1, #0x10
	asr r2, r2, #0x10
	bl TweenValue
	strh r0, [r4, #8]
	ldr r2, =0x00000B74
	mov r0, #0x6e
	ldr r2, [r4, r2]
	lsl r0, r0, #2
	lsl r3, r2, #0xc
	asr r2, r3, #4
	lsr r2, r2, #0x1b
	add r2, r3, r2
	lsl r2, r2, #0xb
	ldr r3, =0xFFFFF000
	mov r1, #0xf0
	asr r2, r2, #0x10
	bl TweenValue
	strh r0, [r4, #0xc]
	ldr r0, =0x00000B74
	ldr r2, [r4, r0]
	add r1, r2, #1
	str r1, [r4, r0]
	cmp r2, #0x20
	blt _0215CF84
	mov r0, #4
	bl PlaySysSfx
	ldr r0, =0x00000B74
	mov r1, #0
	str r1, [r4, r0]
	ldr r0, =VSStageClearScoreDisplay__Main_Wait
	bl SetCurrentTaskMainEvent
_0215CF84:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Once the words have landed, the winner's score is highlighted.
NONMATCH_FUNC void VSStageClearScoreDisplay__Main_Wait(void)
{
#ifdef NON_MATCHING
    VSStageClear *work              = GetWork();
    VSStageClearScoreDisplay *score = &work->score;

    if (score->timer++ >= SCORE_HIGHLIGHT_WAIT)
    {
        score->timer        = 0;
        score->highlight[0] = work->results.animators[0].animID == ANIM_RESULT_WIN;
        score->highlight[1] = work->results.animators[1].animID == ANIM_RESULT_WIN;
        SetCurrentTaskMainEvent(VSStageClearScoreDisplay__Main_Done);
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x000007E4
	ldr r2, =0x00000B74
	add r1, r0, r1
	ldr r4, [r1, r2]
	add r3, r4, #1
	str r3, [r1, r2]
	cmp r4, #0x58
	blt _0215CFDE
	mov r3, #0
	str r3, [r1, r2]
	mov r2, #0x65
	lsl r2, r2, #4
	ldrh r2, [r0, r2]
	cmp r2, #6
	bne _0215CFC6
	mov r3, #1
_0215CFC6:
	ldr r2, =0x000006B4
	str r3, [r1, #0x18]
	ldrh r0, [r0, r2]
	cmp r0, #6
	bne _0215CFD4
	mov r0, #1
	b _0215CFD6
_0215CFD4:
	mov r0, #0
_0215CFD6:
	str r0, [r1, #0x1c]
	ldr r0, =VSStageClearScoreDisplay__Main_Done
	bl SetCurrentTaskMainEvent
_0215CFDE:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Keeps the last sprite animating.
NONMATCH_FUNC void VSStageClearScoreDisplay__Main_Done(void)
{
#ifdef NON_MATCHING
    VSStageClearScoreDisplay *score = &GetWork()->score;

    AnimatorSprite__ProcessAnimation(&score->aniUnused, NULL, NULL);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x000012F4
	add r0, r0, r1
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws each player's time or rings.
NONMATCH_FUNC void VSStageClearScoreDisplay__Main2(void)
{
#ifdef NON_MATCHING
    VSStageClearScoreDisplay *score = &GetWork()->score;
    BOOL rings                      = score->aniLabel.animID == ANIM_LABEL_RINGS;

    score->aniVersus.flags &= ~ANIMATOR_FLAG_FLIP_X;
    score->aniVersus.pos.x = score->pos[0].x - 27;
    score->aniVersus.pos.y = score->pos[0].y;
    AnimatorSprite__DrawFrame(&score->aniVersus);

    score->aniLabel.pos.x = score->pos[0].x;
    score->aniLabel.pos.y = score->pos[0].y - 4;
    AnimatorSprite__DrawFrame(&score->aniLabel);

    if (rings)
    {
        VSStageClear__DrawNumber(score->highlight[0] ? score->glyphs[1].digits : score->glyphs[0].digits, score->pos[0].x + 64, score->pos[0].y - 1, DIGIT_SPACING, 3, FALSE,
                                 score->values[0]);
    }
    else
    {
        VSStageClear__DrawTime(score->highlight[0] ? score->glyphs[1].digits : score->glyphs[0].digits,
                               score->highlight[0] ? score->glyphs[1].symbols : score->glyphs[0].symbols, score->pos[0].x + 48, score->pos[0].y - 1, DIGIT_SPACING,
                               score->values[0]);
    }

    score->aniVersus.flags |= ANIMATOR_FLAG_FLIP_X;
    score->aniVersus.pos.x = score->pos[1].x + 27;
    score->aniVersus.pos.y = score->pos[1].y;
    AnimatorSprite__DrawFrame(&score->aniVersus);

    score->aniLabel.pos.x = score->pos[1].x - 108;
    score->aniLabel.pos.y = score->pos[1].y - 4;
    AnimatorSprite__DrawFrame(&score->aniLabel);

    if (rings)
    {
        VSStageClear__DrawNumber(score->highlight[1] ? score->glyphs[1].digits : score->glyphs[0].digits, score->pos[1].x - 44, score->pos[1].y - 1, DIGIT_SPACING, 3, FALSE,
                                 score->values[1]);
    }
    else
    {
        VSStageClear__DrawTime(score->highlight[1] ? score->glyphs[1].digits : score->glyphs[0].digits,
                               score->highlight[1] ? score->glyphs[1].symbols : score->glyphs[0].symbols, score->pos[1].x - 60, score->pos[1].y - 1, DIGIT_SPACING,
                               score->values[1]);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #0xc
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x000007E4
	add r4, r0, r1
	ldrh r0, [r4, #0x2c]
	cmp r0, #0x1b
	bne _0215D02E
	mov r6, #1
	b _0215D030
_0215D02E:
	mov r6, #0
_0215D030:
	mov r0, r4
	add r0, #0x84
	ldr r2, [r0, #0x3c]
	mov r1, #0x80
	bic r2, r1
	str r2, [r0, #0x3c]
	mov r1, #8
	ldrsh r1, [r4, r1]
	mov r5, r4
	add r5, #8
	sub r1, #0x1b
	strh r1, [r0, #8]
	mov r1, #2
	ldrsh r1, [r5, r1]
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r1, #8
	mov r0, r4
	ldrsh r1, [r4, r1]
	add r0, #0x20
	strh r1, [r0, #8]
	mov r1, #2
	ldrsh r1, [r5, r1]
	sub r1, r1, #4
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	cmp r6, #0
	ldr r0, [r4, #0x18]
	beq _0215D0A2
	cmp r0, #0
	beq _0215D078
	ldr r0, =0x000005FC
	add r0, r4, r0
	b _0215D07C
_0215D078:
	mov r0, r4
	add r0, #0xe8
_0215D07C:
	mov r1, #3
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	ldr r1, [r4, #0x10]
	mov r3, #8
	str r1, [sp, #8]
	ldrsh r1, [r5, r2]
	mov r2, #2
	ldrsh r2, [r5, r2]
	add r1, #0x40
	lsl r1, r1, #0x10
	sub r2, r2, #1
	lsl r2, r2, #0x10
	asr r1, r1, #0x10
	asr r2, r2, #0x10
	bl VSStageClear__DrawNumber
	b _0215D0D8
_0215D0A2:
	cmp r0, #0
	beq _0215D0AE
	ldr r0, =0x000005FC
	ldr r1, =0x000009E4
	add r0, r4, r0
	b _0215D0B6
_0215D0AE:
	mov r0, r4
	mov r1, #0x4d
	add r0, #0xe8
	lsl r1, r1, #4
_0215D0B6:
	mov r2, #8
	str r2, [sp]
	ldr r2, [r4, #0x10]
	mov r3, #2
	str r2, [sp, #4]
	mov r2, #0
	ldrsh r2, [r5, r2]
	ldrsh r3, [r5, r3]
	add r1, r4, r1
	add r2, #0x30
	sub r3, r3, #1
	lsl r2, r2, #0x10
	lsl r3, r3, #0x10
	asr r2, r2, #0x10
	asr r3, r3, #0x10
	bl VSStageClear__DrawTime
_0215D0D8:
	mov r0, r4
	add r0, #0x84
	ldr r2, [r0, #0x3c]
	mov r1, #0x80
	orr r1, r2
	str r1, [r0, #0x3c]
	mov r1, #0xc
	ldrsh r1, [r4, r1]
	mov r5, r4
	add r5, #0xc
	add r1, #0x1b
	strh r1, [r0, #8]
	mov r1, #2
	ldrsh r1, [r5, r1]
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r1, #0xc
	ldrsh r1, [r4, r1]
	mov r0, r4
	add r0, #0x20
	sub r1, #0x6c
	strh r1, [r0, #8]
	mov r1, #2
	ldrsh r1, [r5, r1]
	sub r1, r1, #4
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	cmp r6, #0
	ldr r0, [r4, #0x1c]
	beq _0215D14E
	cmp r0, #0
	beq _0215D122
	ldr r0, =0x000005FC
	add r0, r4, r0
	b _0215D126
_0215D122:
	mov r0, r4
	add r0, #0xe8
_0215D126:
	mov r1, #3
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	ldr r1, [r4, #0x14]
	mov r3, #8
	str r1, [sp, #8]
	ldrsh r1, [r5, r2]
	mov r2, #2
	ldrsh r2, [r5, r2]
	sub r1, #0x2c
	lsl r1, r1, #0x10
	sub r2, r2, #1
	lsl r2, r2, #0x10
	asr r1, r1, #0x10
	asr r2, r2, #0x10
	bl VSStageClear__DrawNumber
	add sp, #0xc
	pop {r3, r4, r5, r6, pc}
_0215D14E:
	cmp r0, #0
	beq _0215D15A
	ldr r0, =0x000005FC
	ldr r1, =0x000009E4
	add r0, r4, r0
	b _0215D162
_0215D15A:
	mov r0, r4
	mov r1, #0x4d
	add r0, #0xe8
	lsl r1, r1, #4
_0215D162:
	mov r2, #8
	str r2, [sp]
	ldr r2, [r4, #0x14]
	mov r3, #2
	str r2, [sp, #4]
	mov r2, #0
	ldrsh r2, [r5, r2]
	ldrsh r3, [r5, r3]
	add r1, r4, r1
	sub r2, #0x3c
	sub r3, r3, #1
	lsl r2, r2, #0x10
	lsl r3, r3, #0x10
	asr r2, r2, #0x10
	asr r3, r3, #0x10
	bl VSStageClear__DrawTime
	add sp, #0xc
	pop {r3, r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The names don't change.
NONMATCH_FUNC void VSStageClearPlayerNames__Main1(void)
{
#ifdef NON_MATCHING

#else
    // clang-format off
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the plate behind each name.
NONMATCH_FUNC void VSStageClearPlayerNames__Main2(void)
{
#ifdef NON_MATCHING
    VSStageClearPlayerNames *names = &GetWork()->names;

    names->animator.pos.x = 0;
    names->animator.pos.y = 16;
    names->animator.flags &= ~ANIMATOR_FLAG_FLIP_X;
    AnimatorSprite__DrawFrame(&names->animator);

    names->animator.pos.x = HW_LCD_WIDTH;
    names->animator.pos.y = 16;
    names->animator.flags |= ANIMATOR_FLAG_FLIP_X;
    AnimatorSprite__DrawFrame(&names->animator);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00001364
	add r4, r0, r1
	mov r0, #0
	strh r0, [r4, #8]
	mov r0, #0x10
	strh r0, [r4, #0xa]
	ldr r1, [r4, #0x3c]
	mov r0, #0x80
	bic r1, r0
	mov r0, r4
	str r1, [r4, #0x3c]
	bl AnimatorSprite__DrawFrame
	mov r0, #1
	lsl r0, r0, #8
	strh r0, [r4, #8]
	mov r0, #0x10
	strh r0, [r4, #0xa]
	ldr r1, [r4, #0x3c]
	mov r0, #0x80
	orr r0, r1
	str r0, [r4, #0x3c]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the results to have been seen, then brings in the question.
NONMATCH_FUNC void VSStageClearButtons__Main1(void)
{
#ifdef NON_MATCHING
    VSStageClearButtons *buttons = &GetWork()->buttons;

    if (buttons->timer++ >= BUTTONS_WAIT)
    {
        CreateTweenTask(&renderCoreGFXControlA.blendManager.blendAlpha, TWEENTASK_VALUE_SHORT, 16, 12, 0, BUTTONS_TWEEN_TIME, TweenValue, 0, NULL, NULL, 0,
                        PRIORITY_TWEEN, TASK_GROUP(0));
        CreateTweenTask(NULL, TWEENTASK_VALUE_NONE, 0, 0, 0, BUTTONS_TWEEN_TIME, NULL, 0, VSStageClearButtons__LightTweenCallback, buttons, 0, PRIORITY_TWEEN,
                        TASK_GROUP(0));
        CreateTweenTask(&buttons->animators[0].pos.y, TWEENTASK_VALUE_SHORT, 192, 64, 0, BUTTONS_TWEEN_TIME, TweenValue, FLOAT_TO_FX32(2.0), NULL, NULL, 0,
                        PRIORITY_TWEEN, TASK_GROUP(0));
        CreateTweenTask(&buttons->animators[1].pos.y, TWEENTASK_VALUE_SHORT, 226, 98, 8, BUTTONS_TWEEN_TIME, TweenValue, FLOAT_TO_FX32(2.0), NULL, NULL, 0,
                        PRIORITY_TWEEN, TASK_GROUP(0));

        buttons->animators[0].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        buttons->animators[1].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        buttons->timer = 0;
        SetCurrentTaskMainEvent(VSStageClearButtons__Main_Open);
    }
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0x24
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00001428
	add r4, r0, r1
	mov r0, #0x27
	lsl r0, r0, #4
	ldr r2, [r4, r0]
	add r1, r2, #1
	str r1, [r4, r0]
	cmp r2, #0xfa
	blt _0215D2C4
	mov r1, #0
	str r1, [sp]
	mov r2, #0x10
	ldr r0, =TweenValue
	str r2, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	str r1, [sp, #0x10]
	str r1, [sp, #0x14]
	ldr r0, =0x00002050
	str r1, [sp, #0x18]
	str r0, [sp, #0x1c]
	str r1, [sp, #0x20]
	ldr r0, =renderCoreGFXControlA+0x00000022
	mov r1, #2
	mov r3, #0xc
	bl CreateTweenTask
	mov r0, #0
	str r0, [sp]
	mov r1, #0x10
	str r1, [sp, #4]
	str r0, [sp, #8]
	ldr r1, =VSStageClearButtons__LightTweenCallback
	str r0, [sp, #0xc]
	str r1, [sp, #0x10]
	str r4, [sp, #0x14]
	ldr r1, =0x00002050
	str r0, [sp, #0x18]
	str r1, [sp, #0x1c]
	mov r1, r0
	mov r2, r0
	mov r3, r0
	str r0, [sp, #0x20]
	bl CreateTweenTask
	mov r2, #0
	str r2, [sp]
	mov r1, #0x10
	ldr r0, =TweenValue
	str r1, [sp, #4]
	str r0, [sp, #8]
	lsl r0, r1, #9
	str r0, [sp, #0xc]
	str r2, [sp, #0x10]
	str r2, [sp, #0x14]
	ldr r0, =0x00002050
	str r2, [sp, #0x18]
	str r0, [sp, #0x1c]
	mov r0, r4
	str r2, [sp, #0x20]
	add r0, #0x12
	mov r1, #2
	mov r2, #0xc0
	mov r3, #0x40
	bl CreateTweenTask
	mov r0, #8
	str r0, [sp]
	mov r1, #0x10
	ldr r0, =TweenValue
	str r1, [sp, #4]
	str r0, [sp, #8]
	lsl r0, r1, #9
	str r0, [sp, #0xc]
	mov r1, #0
	str r1, [sp, #0x10]
	str r1, [sp, #0x14]
	ldr r0, =0x00002050
	str r1, [sp, #0x18]
	str r0, [sp, #0x1c]
	mov r0, r4
	str r1, [sp, #0x20]
	add r0, #0x76
	mov r1, #2
	mov r2, #0xe2
	mov r3, #0x62
	bl CreateTweenTask
	ldr r0, [r4, #0x44]
	mov r1, #1
	bic r0, r1
	str r0, [r4, #0x44]
	mov r0, r4
	add r0, #0xa8
	ldr r2, [r0, #0]
	mov r0, r4
	bic r2, r1
	add r0, #0xa8
	str r2, [r0]
	mov r0, #0x27
	mov r1, #0
	lsl r0, r0, #4
	str r1, [r4, r0]
	ldr r0, =VSStageClearButtons__Main_Open
	bl SetCurrentTaskMainEvent
_0215D2C4:
	add sp, #0x24
	pop {r3, r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Once the buttons are in place, the cursor appears.
NONMATCH_FUNC void VSStageClearButtons__Main_Open(void)
{
#ifdef NON_MATCHING
    VSStageClearButtons *buttons = &GetWork()->buttons;

    if (buttons->timer++ >= BUTTONS_OPEN_TIME)
    {
        buttons->selection = SELECTION_YES;
        buttons->animators[2].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        buttons->animators[3].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        buttons->timer = 0;
        SetCurrentTaskMainEvent(VSStageClearButtons__Main_Choose);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00001428
	mov r5, #0x27
	add r1, r0, r1
	lsl r5, r5, #4
	ldr r2, [r1, r5]
	add r0, r2, #1
	str r0, [r1, r5]
	cmp r2, #0x18
	blt _0215D328
	mov r2, r5
	mov r4, #0x43
	mov r0, #0
	sub r2, #8
	lsl r4, r4, #2
	str r0, [r1, r2]
	ldr r2, [r1, r4]
	mov r3, #1
	bic r2, r3
	str r2, [r1, r4]
	mov r2, r4
	add r2, #0x64
	ldr r2, [r1, r2]
	add r4, #0x64
	bic r2, r3
	str r2, [r1, r4]
	str r0, [r1, r5]
	ldr r0, =VSStageClearButtons__Main_Choose
	bl SetCurrentTaskMainEvent
_0215D328:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player answers whether to play again.
NONMATCH_FUNC void VSStageClearButtons__Main_Choose(void)
{
#ifdef NON_MATCHING
    VSStageClear *work           = GetWork();
    VSStageClearButtons *buttons = &work->buttons;
    VSStageClearPacket *received = (VSStageClearPacket *)VSRoomManager__GetUnknown2();
    BOOL moved                   = FALSE;
    BOOL decided                 = FALSE;

    // the other said no
    if ((received->flags & (PACKET_HOST_NO | PACKET_GUEST_NO)) != 0)
    {
        buttons->animators[2].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        AnimatorSprite__SetAnimation(&buttons->animators[0], 0);
        AnimatorSprite__SetAnimation(&buttons->animators[1], 3);
        buttons->timer = 0;
        SetCurrentTaskMainEvent(VSStageClearButtons__Main_Chosen);
        return;
    }

    if (buttons->bounce < BOUNCE_END)
    {
        buttons->bounce += BOUNCE_STEP;
        if (buttons->bounce > BOUNCE_END)
            buttons->bounce = BOUNCE_END;
    }

    if (!TouchInput__IsTouchOn(&touchInput) && (padInput.btnPressRepeat & (PAD_KEY_UP | PAD_KEY_DOWN)) != 0)
    {
        switch (buttons->selection)
        {
            case SELECTION_YES:
                buttons->selection = SELECTION_NO;
                break;

            case SELECTION_NO:
                buttons->selection = SELECTION_YES;
                break;
        }
        moved = TRUE;
    }

    if ((padInput.btnPress & (PAD_BUTTON_A | PAD_BUTTON_X | PAD_BUTTON_Y)) != 0)
    {
        VSStageClear__Leave(buttons->selection);
        decided = TRUE;
    }
    else if (TouchInput__IsTouchPush(&touchInput))
    {
        if (touchInput.on.x >= TOUCH_LEFT && touchInput.on.x <= TOUCH_RIGHT && touchInput.on.y >= TOUCH_YES_TOP && touchInput.on.y <= TOUCH_YES_BOTTOM)
        {
            if (buttons->selection != SELECTION_YES)
            {
                buttons->selection = SELECTION_YES;
                moved              = TRUE;
            }
        }
        else if (touchInput.on.x >= TOUCH_LEFT && touchInput.on.x <= TOUCH_RIGHT && touchInput.on.y >= TOUCH_NO_TOP && touchInput.on.y <= TOUCH_NO_BOTTOM)
        {
            if (buttons->selection != SELECTION_NO)
            {
                buttons->selection = SELECTION_NO;
                moved              = TRUE;
            }
        }
    }
    else if (TouchInput__IsTouchPull(&touchInput))
    {
        // the original takes the height from where the pen is, not from where it left
        if (touchInput.pull.x >= TOUCH_LEFT && touchInput.pull.x <= TOUCH_RIGHT && touchInput.on.y >= TOUCH_YES_TOP && touchInput.on.y <= TOUCH_YES_BOTTOM)
        {
            if (buttons->selection == SELECTION_YES)
            {
                VSStageClear__Leave(buttons->selection);
                decided = TRUE;
            }
        }
        else if (touchInput.pull.x >= TOUCH_LEFT && touchInput.pull.x <= TOUCH_RIGHT && touchInput.on.y >= TOUCH_NO_TOP && touchInput.on.y <= TOUCH_NO_BOTTOM)
        {
            if (buttons->selection == SELECTION_NO)
            {
                VSStageClear__Leave(buttons->selection);
                decided = TRUE;
            }
        }
    }
    else if (VSStageClear__HasRunOutOfTime(work))
    {
        VSStageClear__Leave(LEAVE_QUIT);
        decided = TRUE;
        if (buttons->selection != SELECTION_NO)
        {
            buttons->selection = SELECTION_NO;
            moved              = TRUE;
        }
    }

    if (moved)
    {
        buttons->bounce = 0;

        switch (buttons->selection)
        {
            case SELECTION_YES:
                AnimatorSprite__SetAnimation(&buttons->animators[0], 1);
                AnimatorSprite__SetAnimation(&buttons->animators[1], 3);
                break;

            case SELECTION_NO:
                AnimatorSprite__SetAnimation(&buttons->animators[0], 0);
                AnimatorSprite__SetAnimation(&buttons->animators[1], 4);
                break;
        }

        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
    }

    if (decided)
    {
        switch (buttons->selection)
        {
            case SELECTION_YES:
                AnimatorSprite__SetAnimation(&buttons->animators[0], 2);
                break;

            case SELECTION_NO:
                AnimatorSprite__SetAnimation(&buttons->animators[1], 5);
                break;
        }

        buttons->timer = 0;
        SetCurrentTaskMainEvent(VSStageClearButtons__Main_Chosen);
        buttons->animators[2].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
    }

    AnimatorSprite__ProcessAnimation(&buttons->animators[0], NULL, NULL);
    AnimatorSprite__ProcessAnimation(&buttons->animators[1], NULL, NULL);
    AnimatorSprite__ProcessAnimation(&buttons->animators[2], NULL, NULL);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r7, r0
	ldr r0, =0x00001428
	add r4, r7, r0
	bl VSRoomManager__GetUnknown2
	ldrh r1, [r0, #0xe]
	mov r0, #5
	mov r6, #0
	lsl r0, r0, #6
	mov r5, r6
	tst r0, r1
	beq _0215D38A
	mov r2, r4
	add r2, #0xd0
	ldr r1, [r2, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r2, #0x3c]
	mov r0, r4
	add r0, #8
	mov r1, r6
	bl AnimatorSprite__SetAnimation
	mov r0, r4
	add r0, #0x6c
	mov r1, #3
	bl AnimatorSprite__SetAnimation
	mov r0, #0x27
	mov r1, r6
	lsl r0, r0, #4
	str r1, [r4, r0]
	ldr r0, =VSStageClearButtons__Main_Chosen
	bl SetCurrentTaskMainEvent
	pop {r3, r4, r5, r6, r7, pc}
_0215D38A:
	mov r1, #0x9b
	lsl r1, r1, #2
	mov r2, #3
	ldr r3, [r4, r1]
	lsl r2, r2, #0xc
	cmp r3, r2
	bge _0215D3A6
	ldr r0, =0x00000555
	add r0, r3, r0
	str r0, [r4, r1]
	ldr r0, [r4, r1]
	cmp r0, r2
	ble _0215D3A6
	str r2, [r4, r1]
_0215D3A6:
	ldr r0, =touchInput
	ldrh r1, [r0, #0x12]
	mov r0, #1
	tst r0, r1
	bne _0215D3DC
	ldr r0, =padInput
	ldrh r1, [r0, #8]
	mov r0, #0x40
	tst r0, r1
	bne _0215D3C0
	mov r0, #0x80
	tst r0, r1
	beq _0215D3DC
_0215D3C0:
	mov r0, #0x9a
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	cmp r1, #0
	beq _0215D3D0
	cmp r1, #1
	beq _0215D3D6
	b _0215D3DA
_0215D3D0:
	mov r1, #1
	str r1, [r4, r0]
	b _0215D3DA
_0215D3D6:
	mov r1, #0
	str r1, [r4, r0]
_0215D3DA:
	mov r6, #1
_0215D3DC:
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	ldr r0, =0x00000C01
	tst r0, r1
	beq _0215D3F4
	mov r0, #0x9a
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	bl VSStageClear__Leave
	mov r5, #1
	b _0215D4BE
_0215D3F4:
	ldr r0, =touchInput
	mov r2, #4
	ldrh r1, [r0, #0x12]
	tst r2, r1
	beq _0215D44A
	ldrh r1, [r0, #0x14]
	cmp r1, #0x30
	blo _0215D424
	cmp r1, #0xd0
	bhi _0215D424
	ldrh r0, [r0, #0x16]
	cmp r0, #0x40
	blo _0215D424
	cmp r0, #0x58
	bhi _0215D424
	mov r0, #0x9a
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	cmp r1, #0
	beq _0215D4BE
	mov r1, #0
	str r1, [r4, r0]
	mov r6, #1
	b _0215D4BE
_0215D424:
	ldr r0, =touchInput
	ldrh r1, [r0, #0x14]
	cmp r1, #0x30
	blo _0215D4BE
	cmp r1, #0xd0
	bhi _0215D4BE
	ldrh r0, [r0, #0x16]
	cmp r0, #0x62
	blo _0215D4BE
	cmp r0, #0x7a
	bhi _0215D4BE
	mov r0, #0x9a
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	cmp r1, #1
	beq _0215D4BE
	mov r6, #1
	str r6, [r4, r0]
	b _0215D4BE
_0215D44A:
	mov r2, #8
	tst r1, r2
	beq _0215D49E
	ldrh r1, [r0, #0x20]
	cmp r1, #0x30
	blo _0215D476
	cmp r1, #0xd0
	bhi _0215D476
	ldrh r0, [r0, #0x16]
	cmp r0, #0x40
	blo _0215D476
	cmp r0, #0x58
	bhi _0215D476
	mov r0, #0x9a
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	cmp r0, #0
	bne _0215D4BE
	bl VSStageClear__Leave
	mov r5, #1
	b _0215D4BE
_0215D476:
	ldr r0, =touchInput
	ldrh r1, [r0, #0x20]
	cmp r1, #0x30
	blo _0215D4BE
	cmp r1, #0xd0
	bhi _0215D4BE
	ldrh r0, [r0, #0x16]
	cmp r0, #0x62
	blo _0215D4BE
	cmp r0, #0x7a
	bhi _0215D4BE
	mov r0, #0x9a
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	cmp r0, #1
	bne _0215D4BE
	bl VSStageClear__Leave
	mov r5, #1
	b _0215D4BE
_0215D49E:
	mov r0, r7
	bl VSStageClear__HasRunOutOfTime
	cmp r0, #0
	beq _0215D4BE
	mov r0, #1
	bl VSStageClear__Leave
	mov r0, #0x9a
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	mov r5, #1
	cmp r1, #1
	beq _0215D4BE
	str r5, [r4, r0]
	mov r6, r5
_0215D4BE:
	cmp r6, #0
	beq _0215D506
	mov r0, #0x9b
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r4, r0]
	sub r0, r0, #4
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _0215D4D8
	cmp r0, #1
	beq _0215D4EE
	b _0215D500
_0215D4D8:
	mov r0, r4
	add r0, #8
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	mov r0, r4
	add r0, #0x6c
	mov r1, #3
	bl AnimatorSprite__SetAnimation
	b _0215D500
_0215D4EE:
	mov r0, r4
	add r0, #8
	bl AnimatorSprite__SetAnimation
	mov r0, r4
	add r0, #0x6c
	mov r1, #4
	bl AnimatorSprite__SetAnimation
_0215D500:
	mov r0, #2
	bl PlaySysMenuNavSfx
_0215D506:
	cmp r5, #0
	beq _0215D550
	mov r0, #0x9a
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _0215D51A
	cmp r0, #1
	beq _0215D526
	b _0215D530
_0215D51A:
	mov r0, r4
	add r0, #8
	mov r1, #2
	bl AnimatorSprite__SetAnimation
	b _0215D530
_0215D526:
	mov r0, r4
	add r0, #0x6c
	mov r1, #5
	bl AnimatorSprite__SetAnimation
_0215D530:
	mov r0, #0x27
	mov r1, #0
	lsl r0, r0, #4
	str r1, [r4, r0]
	ldr r0, =VSStageClearButtons__Main_Chosen
	bl SetCurrentTaskMainEvent
	mov r2, r4
	add r2, #0xd0
	ldr r1, [r2, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r2, #0x3c]
	mov r0, #0
	bl PlaySysMenuNavSfx
_0215D550:
	mov r0, r4
	mov r1, #0
	add r0, #8
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	mov r1, #0
	add r0, #0x6c
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r4, #0xd0
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// After a yes, the buttons give way to the message of waiting.
NONMATCH_FUNC void VSStageClearButtons__Main_Chosen(void)
{
#ifdef NON_MATCHING
    VSStageClearButtons *buttons = &GetWork()->buttons;

    if (buttons->selection == SELECTION_YES && buttons->timer++ > BUTTONS_CHOSEN_TIME)
    {
        buttons->animators[0].flags |= ANIMATOR_FLAG_DISABLE_DRAW | ANIMATOR_FLAG_DID_LOOP;
        buttons->animators[1].flags |= ANIMATOR_FLAG_DISABLE_DRAW | ANIMATOR_FLAG_DID_LOOP;
        buttons->animators[2].flags |= ANIMATOR_FLAG_DISABLE_DRAW | ANIMATOR_FLAG_DID_LOOP;

        buttons->animators[4].flags &= ~(ANIMATOR_FLAG_DISABLE_DRAW | ANIMATOR_FLAG_DID_LOOP);
        AnimatorSprite__ProcessAnimation(&buttons->animators[4], NULL, NULL);
        buttons->animators[5].flags &= ~(ANIMATOR_FLAG_DISABLE_DRAW | ANIMATOR_FLAG_DID_LOOP);
        AnimatorSprite__ProcessAnimation(&buttons->animators[5], NULL, NULL);

        buttons->timer = 0;
        SetTaskMainEvent(buttons->tasks[1], VSStageClearButtons__Main_DrawWaiting);
        SetCurrentTaskMainEvent(VSStageClearButtons__Main_Waiting);
        return;
    }

    AnimatorSprite__ProcessAnimation(&buttons->animators[0], NULL, NULL);
    AnimatorSprite__ProcessAnimation(&buttons->animators[1], NULL, NULL);
    AnimatorSprite__ProcessAnimation(&buttons->animators[2], NULL, NULL);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00001428
	add r4, r0, r1
	mov r1, #0x9a
	lsl r1, r1, #2
	ldr r0, [r4, r1]
	cmp r0, #0
	bne _0215D626
	mov r0, r1
	add r0, #8
	ldr r3, [r4, r0]
	mov r0, r1
	add r0, #8
	ldr r0, [r4, r0]
	add r2, r0, #1
	mov r0, r1
	add r0, #8
	str r2, [r4, r0]
	cmp r3, #0x3c
	ble _0215D626
	mov r3, r4
	add r3, #8
	ldr r2, [r3, #0x3c]
	mov r0, #3
	orr r2, r0
	str r2, [r3, #0x3c]
	mov r3, r4
	add r3, #0x6c
	ldr r2, [r3, #0x3c]
	sub r1, #0xd0
	orr r2, r0
	str r2, [r3, #0x3c]
	mov r3, r4
	add r3, #0xd0
	ldr r2, [r3, #0x3c]
	orr r0, r2
	str r0, [r3, #0x3c]
	add r0, r4, r1
	ldr r2, [r0, #0x3c]
	mov r1, #3
	bic r2, r1
	mov r1, #0
	str r2, [r0, #0x3c]
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x7f
	lsl r0, r0, #2
	add r0, r4, r0
	ldr r2, [r0, #0x3c]
	mov r1, #3
	bic r2, r1
	mov r1, #0
	str r2, [r0, #0x3c]
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x27
	mov r1, #0
	lsl r0, r0, #4
	str r1, [r4, r0]
	ldr r0, [r4, #4]
	ldr r1, =VSStageClearButtons__Main_DrawWaiting
	bl SetTaskMainEvent
	ldr r0, =VSStageClearButtons__Main_Waiting
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0215D626:
	mov r0, r4
	mov r1, #0
	add r0, #8
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	mov r1, #0
	add r0, #0x6c
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r4, #0xd0
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Animates the message of waiting.
NONMATCH_FUNC void VSStageClearButtons__Main_Waiting(void)
{
#ifdef NON_MATCHING
    VSStageClearButtons *buttons = &GetWork()->buttons;

    AnimatorSprite__ProcessAnimation(&buttons->animators[4], NULL, NULL);
    AnimatorSprite__ProcessAnimation(&buttons->animators[5], NULL, NULL);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00001428
	add r4, r0, r1
	mov r0, #0x66
	lsl r0, r0, #2
	mov r1, #0
	add r0, r4, r0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x7f
	lsl r0, r0, #2
	mov r1, #0
	add r0, r4, r0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the buttons, the chosen one raised.
NONMATCH_FUNC void VSStageClearButtons__Main2(void)
{
#ifdef NON_MATCHING
    VSStageClearButtons *buttons = &GetWork()->buttons;

    switch (buttons->selection)
    {
        case SELECTION_YES:
            buttons->animators[0].pos.x = 48 - (buttons->bounce >> FX32_SHIFT);
            buttons->animators[0].pos.y = 64 - (buttons->bounce >> FX32_SHIFT);
            AnimatorSprite__DrawFrame(&buttons->animators[0]);
            buttons->animators[1].pos.x = 48;
            buttons->animators[1].pos.y = 98;
            AnimatorSprite__DrawFrame(&buttons->animators[1]);
            buttons->animators[2].pos.x = 56;
            buttons->animators[2].pos.y = 72;
            AnimatorSprite__DrawFrame(&buttons->animators[2]);
            buttons->animators[3].pos.x = 48;
            buttons->animators[3].pos.y = 64;
            AnimatorSprite__DrawFrame(&buttons->animators[3]);
            break;

        case SELECTION_NO:
            buttons->animators[0].pos.x = 48;
            buttons->animators[0].pos.y = 64;
            AnimatorSprite__DrawFrame(&buttons->animators[0]);
            buttons->animators[1].pos.x = 48 - (buttons->bounce >> FX32_SHIFT);
            buttons->animators[1].pos.y = 98 - (buttons->bounce >> FX32_SHIFT);
            AnimatorSprite__DrawFrame(&buttons->animators[1]);
            buttons->animators[2].pos.x = 56;
            buttons->animators[2].pos.y = 106;
            AnimatorSprite__DrawFrame(&buttons->animators[2]);
            buttons->animators[3].pos.x = 48;
            buttons->animators[3].pos.y = 98;
            AnimatorSprite__DrawFrame(&buttons->animators[3]);
            break;

        case SELECTION_NONE:
            buttons->animators[0].pos.x = 48;
            AnimatorSprite__DrawFrame(&buttons->animators[0]);
            buttons->animators[1].pos.x = 48;
            AnimatorSprite__DrawFrame(&buttons->animators[1]);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00001428
	mov r2, #0x9a
	add r4, r0, r1
	lsl r2, r2, #2
	ldr r0, [r4, r2]
	cmp r0, #0
	beq _0215D6B2
	cmp r0, #1
	beq _0215D706
	cmp r0, #5
	beq _0215D75A
	pop {r4, pc}
_0215D6B2:
	add r1, r2, #4
	ldr r1, [r4, r1]
	mov r0, r4
	asr r3, r1, #0xc
	mov r1, #0x30
	add r0, #8
	sub r1, r1, r3
	strh r1, [r0, #8]
	add r1, r2, #4
	ldr r1, [r4, r1]
	asr r2, r1, #0xc
	mov r1, #0x40
	sub r1, r1, r2
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r0, r4
	add r0, #0x6c
	mov r1, #0x30
	strh r1, [r0, #8]
	mov r1, #0x62
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r0, r4
	add r0, #0xd0
	mov r1, #0x38
	strh r1, [r0, #8]
	mov r1, #0x48
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r0, #0x4d
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0x30
	strh r1, [r0, #8]
	mov r1, #0x40
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	pop {r4, pc}
_0215D706:
	mov r0, r4
	add r0, #8
	mov r1, #0x30
	strh r1, [r0, #8]
	mov r1, #0x40
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r2, #0x9b
	lsl r2, r2, #2
	ldr r1, [r4, r2]
	mov r0, r4
	asr r3, r1, #0xc
	mov r1, #0x30
	add r0, #0x6c
	sub r1, r1, r3
	strh r1, [r0, #8]
	ldr r1, [r4, r2]
	asr r2, r1, #0xc
	mov r1, #0x62
	sub r1, r1, r2
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r0, r4
	add r0, #0xd0
	mov r1, #0x38
	strh r1, [r0, #8]
	mov r1, #0x6a
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r0, #0x4d
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0x30
	strh r1, [r0, #8]
	mov r1, #0x62
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	pop {r4, pc}
_0215D75A:
	mov r0, r4
	add r0, #8
	mov r1, #0x30
	strh r1, [r0, #8]
	bl AnimatorSprite__DrawFrame
	add r4, #0x6c
	mov r0, #0x30
	strh r0, [r4, #8]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the message of waiting.
NONMATCH_FUNC void VSStageClearButtons__Main_DrawWaiting(void)
{
#ifdef NON_MATCHING
    VSStageClearButtons *buttons = &GetWork()->buttons;

    AnimatorSprite__DrawFrame(&buttons->animators[4]);
    buttons->animators[5].pos.x = 212;
    buttons->animators[5].pos.y = 95;
    AnimatorSprite__DrawFrame(&buttons->animators[5]);
    buttons->animators[5].pos.x = 44;
    buttons->animators[5].pos.y = 95;
    AnimatorSprite__DrawFrame(&buttons->animators[5]);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00001428
	add r4, r0, r1
	mov r0, #0x66
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorSprite__DrawFrame
	mov r0, #0x7f
	lsl r0, r0, #2
	add r4, r4, r0
	mov r0, #0xd4
	strh r0, [r4, #8]
	mov r0, #0x5f
	strh r0, [r4, #0xa]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	mov r0, #0x2c
	strh r0, [r4, #8]
	mov r0, #0x5f
	strh r0, [r4, #0xa]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Starts the count of the time left.
NONMATCH_FUNC void VSStageClearTimer__Main1(void)
{
#ifdef NON_MATCHING
    VSStageClearTimer *timer = &GetWork()->timer;

    if (timer->delay++ >= TIMER_DELAY)
    {
        u32 seconds;

        timer->delay = 0;
        timer->time  = TIMER_START;
        SetCurrentTaskMainEvent(VSStageClearTimer__Main_Count);

        seconds = timer->time / 60;
        AnimatorSprite__ProcessAnimation(&timer->animators[1], NULL, NULL);
        AnimatorSprite__ProcessAnimation(&timer->animators[0], NULL, NULL);
        AnimatorSprite__SetAnimation(&timer->animators[2], seconds % 10);
        AnimatorSprite__ProcessAnimation(&timer->animators[2], NULL, NULL);
        AnimatorSprite__SetAnimation(&timer->animators[3], (seconds / 10) % 10);
        AnimatorSprite__ProcessAnimation(&timer->animators[3], NULL, NULL);
    }
#else
    // clang-format off
	push {r4, r5, r6, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x0000169C
	add r4, r0, r1
	mov r0, #0x67
	lsl r0, r0, #2
	ldr r2, [r4, r0]
	add r1, r2, #1
	str r1, [r4, r0]
	cmp r2, #0
	blt _0215D85A
	mov r1, #0
	str r1, [r4, r0]
	mov r1, #0x4b
	lsl r1, r1, #4
	sub r0, r0, #4
	str r1, [r4, r0]
	ldr r0, =VSStageClearTimer__Main_Count
	bl SetCurrentTaskMainEvent
	mov r0, #0x66
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	mov r1, #0x3c
	bl _s32_div_f
	mov r6, r0
	mov r0, r4
	mov r1, #0
	add r0, #0x6c
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	mov r1, #0
	add r0, #8
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r5, r4
	mov r0, r6
	mov r1, #0xa
	add r5, #0xd0
	bl _u32_div_f
	lsl r1, r1, #0x10
	mov r0, r5
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r5, #0x4d
	mov r0, r6
	mov r1, #0xa
	lsl r5, r5, #2
	bl _u32_div_f
	mov r1, #0xa
	bl _u32_div_f
	lsl r1, r1, #0x10
	add r0, r4, r5
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
_0215D85A:
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Counts down and shows the seconds left.
NONMATCH_FUNC void VSStageClearTimer__Main_Count(void)
{
#ifdef NON_MATCHING
    VSStageClearTimer *timer = &GetWork()->timer;

    if (timer->time > 0)
        timer->time--;

    if (timer->time >= 0)
    {
        u32 seconds = timer->time / 60;

        AnimatorSprite__ProcessAnimation(&timer->animators[1], NULL, NULL);
        AnimatorSprite__ProcessAnimation(&timer->animators[0], NULL, NULL);
        AnimatorSprite__SetAnimation(&timer->animators[2], seconds % 10);
        AnimatorSprite__ProcessAnimation(&timer->animators[2], NULL, NULL);
        AnimatorSprite__SetAnimation(&timer->animators[3], (seconds / 10) % 10);
        AnimatorSprite__ProcessAnimation(&timer->animators[3], NULL, NULL);
    }
#else
    // clang-format off
	push {r4, r5, r6, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x0000169C
	add r4, r0, r1
	mov r0, #0x66
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	cmp r1, #0
	ble _0215D884
	sub r1, r1, #1
	str r1, [r4, r0]
_0215D884:
	mov r0, #0x66
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	cmp r0, #0
	blt _0215D8F4
	mov r1, #0x3c
	bl _s32_div_f
	mov r6, r0
	mov r0, r4
	mov r1, #0
	add r0, #0x6c
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	mov r1, #0
	add r0, #8
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r5, r4
	mov r0, r6
	mov r1, #0xa
	add r5, #0xd0
	bl _u32_div_f
	lsl r1, r1, #0x10
	mov r0, r5
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r5, #0x4d
	mov r0, r6
	mov r1, #0xa
	lsl r5, r5, #2
	bl _u32_div_f
	mov r1, #0xa
	bl _u32_div_f
	lsl r1, r1, #0x10
	add r0, r4, r5
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
_0215D8F4:
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the time left.
NONMATCH_FUNC void VSStageClearTimer__Main2(void)
{
#ifdef NON_MATCHING
    VSStageClearTimer *timer = &GetWork()->timer;

    if (timer->time >= 0)
    {
        AnimatorSprite__DrawFrame(&timer->animators[1]);
        AnimatorSprite__DrawFrame(&timer->animators[0]);
        AnimatorSprite__DrawFrame(&timer->animators[2]);
        AnimatorSprite__DrawFrame(&timer->animators[3]);
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSStageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x0000169C
	add r4, r0, r1
	mov r0, #0x66
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	cmp r0, #0
	blt _0215D93A
	mov r0, r4
	add r0, #0x6c
	bl AnimatorSprite__DrawFrame
	mov r0, r4
	add r0, #8
	bl AnimatorSprite__DrawFrame
	mov r0, r4
	add r0, #0xd0
	bl AnimatorSprite__DrawFrame
	mov r0, #0x4d
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorSprite__DrawFrame
_0215D93A:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>
