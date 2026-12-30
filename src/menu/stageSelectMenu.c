#include <menu/stageSelectMenu.h>
#include <menu/menuHelpers.h>
#include <menu/timeAttackRankList.h>
#include <game/audio/sysSound.h>
#include <game/file/binaryBundle.h>
#include <game/game/gameState.h>
#include <game/graphics/background.h>
#include <game/graphics/drawFadeTask.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/spriteUnknown.h>
#include <game/graphics/swapBuffer3D.h>
#include <game/graphics/vramSystem.h>
#include <game/input/padInput.h>
#include <game/input/touchField.h>
#include <game/input/touchInput.h>
#include <game/save/saveGame.h>
#include <game/system/allocator.h>
#include <game/system/task.h>
#include <game/util/tweenTask.h>
#include <stdarg.h>

// --------------------
// CONSTANTS
// --------------------

// files of bb/dmas.bb
#define DMAS_FILE_SPRITES                0
#define DMAS_FILE_BACKGROUND             1
#define DMAS_FILE_BACKGROUND_TIME_ATTACK 2

// files of bb/nl.bb
#define NL_FILE_BACK_BUTTON 1

#define SPRITE_SIZE_LIST_END ((u32)-1) // ends the animations of StageSelectMenu__GetSpriteSizeFromAnims
#define KEEP_STAGE           -1        // for StageSelectMenu__SetStage

// The zones are numbered from 1. The tutorial, each hidden island and each race are a zone of their own, with one act
#define ZONE_COUNT           28
#define ZONE_FINAL_BOSS      8
#define ZONE_TUTORIAL        9
#define ZONE_HIDDEN_ISLAND_1 10
#define ZONE_HIDDEN_ISLAND_4 13
#define ZONE_RACE_1          26

#define SAVE_STAGE_TUTORIAL 22 // the tutorial's place in the saved stages, as in StageSelectMenu__stages

#define ACT_MAX        3
#define ACT_SPACING    32
#define ACT_X          0x6B
#define ACT_X_TIME_ATTACK 0x93
#define ACT_Y          0x38
#define ACT_CURSOR_X   4 // from the act
#define ACT_CURSOR_Y   (ACT_Y + 10)
#define ACT_LINK_X     0x16 // from the act; what joins it to the one above
#define ACT_LINK_Y     -5
#define ACT_RAISE_MAX  FLOAT_TO_FX32(2.0) // the chosen act comes out of its place, up and to the left
#define ACT_RAISE_SPEED FLOAT_TO_FX32(0.4)

#define RANK_X         0xD0
#define SCORE_X        0xCD // the right end of its digits
#define SCORE_Y        1    // below the rank
#define SCORE_LINE_X   0x9D
#define SCORE_LINE_Y   0x11 // below the digits
#define SCORE_DIGITS   6
#define DIGIT_WIDTH    8

#define ZONE_NAME_X         0x28
#define ZONE_NAME_Y         9
#define ZONE_NAME_HIDDEN_Y  -25
#define ZONE_FRAME_X        0x20
#define ZONE_FRAME_Y        4
#define ZONE_FRAME_HIDDEN_Y -30
#define PICTURE_X_TIME_ATTACK 0x18
#define LEFT_ARROW_X         8
#define LEFT_ARROW_HIDDEN_X  -24
#define RIGHT_ARROW_X        0xF8
#define RIGHT_ARROW_HIDDEN_X 0x118
#define ARROW_Y              8
#define BACK_BUTTON_X        0x10
#define BACK_BUTTON_Y        0xB0

#define SLIDE_DURATION        16 // frames
#define SLIDE_IN_WAIT         32 // the menu takes this long to open
#define SLIDE_OUT_WAIT        28
#define SHOW_SELECTION_TIME   16
#define MUSIC_FADE_TIME       12
#define MOVE_SPEED            FLOAT_TO_FX32(0.0625)
#define CURVE_IN              FLOAT_TO_FX32(1.0)
#define CURVE_OUT             -FLOAT_TO_FX32(1.0)
#define ZONE_NAME_IN_DELAY    8
#define ARROW_IN_DELAY        16
#define BACK_BUTTON_IN_DELAY  20
#define ZONE_NAME_OUT_DELAY   12
#define ARROW_OUT_DELAY       4

#define BLEND_MAX              16 // GX's coefficients go from 0 to 16
#define PICTURE_FADE_IN_SPEED  FLOAT_TO_FX32(0.5)
#define PICTURE_FADE_OUT_SPEED FLOAT_TO_FX32(2.0)

#define PRIORITY_MAIN    (TASK_PRIORITY_UPDATE_LIST_START + 0x3002)
#define PRIORITY_ANIMATE (TASK_PRIORITY_UPDATE_LIST_START + 0x3041)
#define PRIORITY_MOVER   (TASK_PRIORITY_UPDATE_LIST_START + 0x3042)
#define PRIORITY_PICTURE (TASK_PRIORITY_UPDATE_LIST_START + 0x3043)
#define PRIORITY_DRAW    (TASK_PRIORITY_UPDATE_LIST_START + 0x3081)

// --------------------
// ENUMS
// --------------------

// Animations of the menu's sprites
enum StageSelectMenuAnim_
{
    ANI_RANK_A,
    ANI_RANK_B,
    ANI_RANK_C,
    ANI_RANK_S,
    ANI_RANK_S_SHINE,
    ANI_LIST_FRAME,
    ANI_ARROW,
    ANI_ACT_CURSOR,
    ANI_DIGIT_0,
    ANI_DIGIT_9 = ANI_DIGIT_0 + 9,
    ANI_SCORE_LINE,
    ANI_ACT_LINK,
    ANI_ZONE_PICTURE_1,

    ANI_ACT_FRAME = 37,

    ANI_ZONE_NAME_1            = 38,
    ANI_ZONE_FRAME             = 45,
    ANI_ZONE_NAME_FINAL_BOSS   = 46,
    ANI_ZONE_TITLE             = 95,
    ANI_ZONE_TITLE_EXTRA       = 96, // of the hidden islands, but the fourth, and of the races
    ANI_ZONE_NUMBER            = 96, // + the zone
};

enum StageSelectMenuBackButtonAnim_
{
    BACKBUTTON_ANI_IDLE,
    BACKBUTTON_ANI_HELD,
};

enum StageSelectMenuSprite_
{
    SPRITE_ZONE_NAME,
    SPRITE_ZONE_FRAME,
    SPRITE_ZONE_PICTURE, // from here they move with the background
    SPRITE_LIST_FRAME,
    SPRITE_ACT_CURSOR,
    SPRITE_ACT_FRAME,
    SPRITE_ZONE_NUMBER,
    SPRITE_ZONE_TITLE,
    SPRITE_ACT_LINK, // from here each one is drawn where it is needed
    SPRITE_SCORE_LINE,

    SPRITE_COUNT,

    SPRITE_FIRST_MOVED = SPRITE_ZONE_PICTURE,
    SPRITE_FIRST_LOOSE = SPRITE_ACT_LINK,
};

enum StageSelectMenuButtonID_
{
    BUTTON_BACK,
    BUTTON_LEFT,
    BUTTON_RIGHT,
    BUTTON_ACT_1,
    BUTTON_ACT_2,
    BUTTON_ACT_3,

    BUTTON_COUNT,

    BUTTON_BEFORE_ACTS = BUTTON_ACT_1 - 1, // + the act, from 1
};

// --------------------
// STRUCTS
// --------------------

typedef struct StageSelectMenuButton_ StageSelectMenuButton;

struct StageSelectMenuButton_
{
    TouchArea touchArea;
    AnimatorSprite animator;
    BOOL enabled;
    u16 animIdle;
    u16 animSelected;
    u16 animChosen;
    TouchAreaCallback callback;                            // for every event
    void (*onChosen)(StageSelectMenuButton *button, void *context); // can be NULL
};

typedef struct StageSelectMenu_
{
    StageSelectMenuAssets *assets;
    TimeAttackRankList rankList;
    Vec2Fx16 scroll; // where the background and what goes with it are
    AnimatorSprite sprites[SPRITE_COUNT];
    AnimatorSprite aniDigits[10];
    AnimatorSprite aniRanks[ANI_RANK_S_SHINE + 1];
    TouchField touchField;
    StageSelectMenuButton buttons[BUTTON_COUNT];
    fx32 actRaise;
    StageSelectMenuSelection selection;
    s32 selectionTimer;
    BOOL useEngineB;
    StageSelectMenuFlags flags;
    s32 timer;
    BOOL notSelecting; // while it opens, and once something is chosen
    s32 stage;
    u8 actCount[32]; // the acts that can be chosen in each of the zones. The last four aren't used
} StageSelectMenu;

typedef struct StageSelectMenuPicture_
{
    u32 zone; // the one shown
    fx32 alpha;
    BOOL useEngineB;
} StageSelectMenuPicture;

typedef struct StageSelectMover_
{
    Vec2Fx16 *position;
    u16 delay;
    Vec2Fx32 start;
    Vec2Fx32 end;
    fx16 curve;
    fx16 progress;
    fx16 speed;
} StageSelectMover;

typedef struct StageSelectMenuStage_
{
    u8 zone; // 0 in the stages the menu doesn't have
    u8 act;
    u8 saveStage;
} StageSelectMenuStage;

typedef struct StageSelectMenuActAnims_
{
    u16 idle;
    u16 selected;
    u16 chosen;
} StageSelectMenuActAnims;

typedef struct StageSelectMenuZoneAnims_
{
    u8 name;
    u8 picture;
} StageSelectMenuZoneAnims;

// --------------------
// VARIABLES
// --------------------

static Task *StageSelectMenu__Singleton;

// What the first act has is changed by StageSelectMenu__SetFirstActAnims
static const StageSelectMenuActAnims StageSelectMenu__actButtonAnims[ACT_MAX + 1] = {
    { 28, 30, 29 },
    { 31, 33, 32 },
    { 34, 36, 35 },
    { 49, 51, 50 },
};

static const StageSelectMenuZoneAnims StageSelectMenu__zoneAnims[ZONE_COUNT] = {
    { 38, 20 }, { 39, 21 }, { 40, 22 }, { 41, 23 }, { 42, 24 }, { 43, 25 }, { 44, 26 }, { 46, 27 }, { 48, 47 }, { 75, 55 },
    { 76, 56 }, { 77, 57 }, { 78, 58 }, { 79, 59 }, { 80, 60 }, { 81, 61 }, { 82, 62 }, { 83, 63 }, { 84, 64 }, { 85, 65 },
    { 86, 66 }, { 87, 67 }, { 88, 68 }, { 89, 69 }, { 90, 70 }, { 91, 71 }, { 92, 72 }, { 93, 73 },
};

static const StageSelectMenuStage StageSelectMenu__stages[STAGE_COUNT] = {
    [STAGE_Z11]              = { 1, 1, 0 },
    [STAGE_Z12]              = { 1, 2, 1 },
    [STAGE_TUTORIAL]         = { ZONE_TUTORIAL, 1, SAVE_STAGE_TUTORIAL },
    [STAGE_Z1B]              = { 1, 3, 2 },
    [STAGE_Z21]              = { 2, 1, 3 },
    [STAGE_Z22]              = { 2, 2, 4 },
    [STAGE_Z2B]              = { 2, 3, 5 },
    [STAGE_Z31]              = { 3, 1, 6 },
    [STAGE_Z32]              = { 3, 2, 7 },
    [STAGE_HIDDEN_ISLAND_1]  = { 10, 1, 23 },
    [STAGE_Z3B]              = { 3, 3, 8 },
    [STAGE_Z41]              = { 4, 1, 9 },
    [STAGE_Z42]              = { 4, 2, 10 },
    [STAGE_Z4B]              = { 4, 3, 11 },
    [STAGE_Z51]              = { 5, 1, 12 },
    [STAGE_Z52]              = { 5, 2, 13 },
    [STAGE_Z5B]              = { 5, 3, 14 },
    [STAGE_Z61]              = { 6, 1, 15 },
    [STAGE_Z62]              = { 6, 2, 16 },
    [STAGE_HIDDEN_ISLAND_2]  = { 11, 1, 24 },
    [STAGE_Z6B]              = { 6, 3, 17 },
    [STAGE_Z71]              = { 7, 1, 18 },
    [STAGE_Z72]              = { 7, 2, 19 },
    [STAGE_Z7B]              = { 7, 3, 20 },
    [STAGE_BOSS_FINAL]       = { 8, 1, 21 },
    [STAGE_HIDDEN_ISLAND_3]  = { 12, 1, 25 },
    [STAGE_HIDDEN_ISLAND_4]  = { 13, 1, 26 },
    [STAGE_HIDDEN_ISLAND_5]  = { 14, 1, 27 },
    [STAGE_HIDDEN_ISLAND_6]  = { 15, 1, 28 },
    [STAGE_HIDDEN_ISLAND_7]  = { 16, 1, 29 },
    [STAGE_HIDDEN_ISLAND_8]  = { 17, 1, 30 },
    [STAGE_HIDDEN_ISLAND_9]  = { 18, 1, 31 },
    [STAGE_HIDDEN_ISLAND_10] = { 19, 1, 32 },
    [STAGE_HIDDEN_ISLAND_11] = { 20, 1, 33 },
    [STAGE_HIDDEN_ISLAND_12] = { 21, 1, 34 },
    [STAGE_HIDDEN_ISLAND_13] = { 22, 1, 35 },
    [STAGE_HIDDEN_ISLAND_14] = { 23, 1, 36 },
    [STAGE_HIDDEN_ISLAND_15] = { 24, 1, 37 },
    [STAGE_HIDDEN_ISLAND_16] = { 25, 1, 38 },
    [STAGE_HIDDEN_ISLAND_R1] = { 26, 1, 43 },
    [STAGE_HIDDEN_ISLAND_R2] = { 27, 1, 44 },
    [STAGE_HIDDEN_ISLAND_R3] = { 28, 1, 45 },
};

// The number of acts of each zone, and then the stage of each act
static const u16 StageSelectMenu__zoneStages[ZONE_COUNT + 1][ACT_MAX + 1] = {
    { 3, STAGE_Z11, STAGE_Z12, STAGE_Z1B },
    { 3, STAGE_Z21, STAGE_Z22, STAGE_Z2B },
    { 3, STAGE_Z31, STAGE_Z32, STAGE_Z3B },
    { 3, STAGE_Z41, STAGE_Z42, STAGE_Z4B },
    { 3, STAGE_Z51, STAGE_Z52, STAGE_Z5B },
    { 3, STAGE_Z61, STAGE_Z62, STAGE_Z6B },
    { 3, STAGE_Z71, STAGE_Z72, STAGE_Z7B },
    { 1, STAGE_BOSS_FINAL, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_TUTORIAL, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_1, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_2, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_3, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_4, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_5, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_6, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_7, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_8, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_9, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_10, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_11, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_12, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_13, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_14, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_15, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_16, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_R1, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_R2, STAGE_COUNT, STAGE_COUNT },
    { 1, STAGE_HIDDEN_ISLAND_R3, STAGE_COUNT, STAGE_COUNT },
    { 0 },
};

static const char aBbDmasBb[]             = "/bb/dmas.bb";
static const char aBbNlBb_1[]             = "/bb/nl.bb";
static const char aFntFontIplFnt_ovl03[] = "/fnt/font_ipl.fnt";

// --------------------
// FUNCTION DECLS
// --------------------

static void StageSelectMenu__Destructor(Task *task);
static void StageSelectMenu__Select(StageSelectMenuSelection selection);
static void StageSelectMenu__TouchCallback_Arrow(TouchAreaResponse *response, TouchArea *area, void *userData);
static void StageSelectMenu__TouchCallback_Act(TouchAreaResponse *response, TouchArea *area, void *userData);
static void StageSelectMenu__OnActChosen(StageSelectMenuButton *button, void *context);
static void StageSelectMenu__OnBackChosen(StageSelectMenuButton *button, void *context);
static void StageSelectMenuPicture__Create(BOOL useEngineB);
static void StageSelectMenuPicture__Destructor(Task *task);
static u8 StageSelectMenu__GetActCount(u16 zone);
static u16 StageSelectMenu__GetStageOfAct(u16 zone, u16 act);
static u8 StageSelectMenu__GetZone(s32 stage);
static u8 StageSelectMenu__GetAct(s32 stage);
static u16 StageSelectMenu__FindAct(s32 stage, u16 act);
static u16 StageSelectMenu__FindNextZone(s32 stage, s16 direction);
static u16 StageSelectMenu__FindNextAct(s32 stage, s32 direction);
static void StageSelectMenu__InitButton(StageSelectMenuButton *button, s32 id, s16 flags, void (*onChosen)(StageSelectMenuButton *button, void *context), TouchAreaCallback callback,
                                        void *context);
static void StageSelectMenu__SetButtonAnims(StageSelectMenuButton *button, u16 animIdle, u16 animSelected, u16 animChosen);
static void StageSelectMenu__TouchCallback_Button(TouchAreaResponse *response, TouchArea *area, void *userData);
static void StageSelectMover__Create(Vec2Fx16 *position, fx16 curve, fx16 speed, u16 delay, s32 startX, s32 startY, s32 endX, s32 endY, u32 priority, u32 group);
static void StageSelectMenu__SetStage(s32 stage, BOOL resetRaise);
static void StageSelectMenu__DrawSpriteAt(AnimatorSprite *animator, const Vec2Fx16 *offset);
static BOOL StageSelectMenu__IsSkipHeld(void);
static void StageSelectMenu__InitActCounts(StageSelectMenu *work);
static s32 StageSelectMenu__GetGameStage(s32 stage);
static u32 StageSelectMenu__GetScore(s32 stage);
static u32 StageSelectMenu__GetRankAnim(s32 stage);
static u32 StageSelectMenu__GetRecord(s32 character, s32 stage, s32 rank);
static void StageSelectMenu__UpdateRankList(void);
static void StageSelectMenu__Main(void);
static void StageSelectMenu__Main_InitBackground(void);
static void StageSelectMenu__Main_InitStageSprites(void);
static void StageSelectMenu__Main_InitListSprites(void);
static void StageSelectMenu__Main_InitRankList(void);
static void StageSelectMenu__Main_Show(void);
static void StageSelectMenu__Main_SlideIn(void);
static void StageSelectMenu__Main_Selecting(void);
static void StageSelectMenu__Main_Animate(void);
static void StageSelectMenu__Main_Draw(void);
static void StageSelectMenu__Main_ShowSelection(void);
static void StageSelectMenu__Main_WaitFade(void);
static void StageSelectMenu__Main_WaitSprites(void);
static void StageSelectMenu__Main_SlideOut(void);
static void StageSelectMenu__Main_WaitRankList(void);
static void StageSelectMenuPicture__Main_FadeIn(void);
static void StageSelectMenuPicture__Main_FadeOut(void);
static void StageSelectMenuPicture__Main_Wait(void);
static void StageSelectMover__Main(void);
static void StageSelectMenu__SetFirstActAnims(StageSelectMenu *work, u32 zone);

// --------------------
// INLINE FUNCTIONS
// --------------------

#ifdef NON_MATCHING
RUSH_INLINE StageSelectMenu *GetMenu(void)
{
    return TaskGetWork(StageSelectMenu__Singleton, StageSelectMenu);
}

RUSH_INLINE u8 GetActCount(u32 zone)
{
    return GetMenu()->actCount[zone - 1];
}

RUSH_INLINE void CallMenu(StageSelectMenuAssets *assets, StageSelectMenuEvent event)
{
    if (assets->callback != NULL)
        assets->callback(event, 0, assets->context);
}

// Starts the fade of a menu that ends: of an engine alone, or of both and the music
RUSH_INLINE DrawFadeTask *StartExitFade(StageSelectMenu *work, u16 engineA, u16 engineB, u16 reverse)
{
    if ((work->flags & (engineA | engineB)) == 0)
        return NULL;

    DrawFadeTask *fade = CreateDrawFadeTask((work->flags & reverse) != 0 ? DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS : DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED,
                                            FLOAT_TO_FX32(1.0));

    if ((work->flags & engineA) != 0 && (work->flags & engineB) == 0)
        fade->flags = DRAW_FADE_TASK_FLAG_ENGINEA_ONLY;
    else if ((work->flags & engineA) == 0 && (work->flags & engineB) != 0)
        fade->flags = DRAW_FADE_TASK_FLAG_ENGINEB_ONLY;
    else
        FadeSysTrack(MUSIC_FADE_TIME);

    return fade;
}

// Gives the list of best times those of the stage
RUSH_INLINE void SetRankListRecords(StageSelectMenu *work)
{
    for (u32 i = 0; i < TIMEATTACKRANKLIST_RANK_COUNT; i++)
    {
        u32 time = StageSelectMenu__GetRecord(gameState.characterID[0], work->stage, i);
        TimeAttackRankList__SetRecord(&work->rankList, i, time, gameState.characterID[0]);
    }

    TimeAttackRankList__PrintRecords(&work->rankList, &work->assets->font);
}

// Mixes the zone's picture with the background
RUSH_INLINE void SetPictureAlpha(StageSelectMenuPicture *work)
{
    s32 alpha = FX32_TO_WHOLE(work->alpha);

    BlendController *manager = &VRAMSystem__GFXControl[work->useEngineB]->blendManager;
    u16 value                = manager->blendAlpha.value & ~REG_G2_BLDALPHA_EVA_MASK;
    manager->blendAlpha.value = value | ((alpha << REG_G2_BLDALPHA_EVA_SHIFT) & REG_G2_BLDALPHA_EVA_MASK);

    manager                   = &VRAMSystem__GFXControl[work->useEngineB]->blendManager;
    value                     = manager->blendAlpha.value & ~REG_G2_BLDALPHA_EVB_MASK;
    manager->blendAlpha.value = value | (((BLEND_MAX - alpha) << REG_G2_BLDALPHA_EVB_SHIFT) & REG_G2_BLDALPHA_EVB_MASK);
}

// The sprite has a part of the video memory for the largest of its animations
RUSH_INLINE void InitSprite(StageSelectMenu *work, AnimatorSprite *animator, void *file, u16 anim, AnimatorFlags flags, u32 size, u8 paletteRow, u8 order)
{
    SpriteUnknown__InitAnimator(animator, file, anim, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | flags, work->useEngineB, size, paletteRow, SPRITE_PRIORITY_0, order);
}
#endif

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
NONMATCH_FUNC StageSelectMenuAssets *StageSelectMenu__LoadAssets(void)
{
#ifdef NON_MATCHING
    StageSelectMenuAssets *assets = HeapAllocHead(HEAP_SYSTEM, sizeof(StageSelectMenuAssets));
    MI_CpuClear16(assets, sizeof(*assets));

    assets->sprMenu       = ReadFileFromBundle(aBbDmasBb, DMAS_FILE_SPRITES, BINARYBUNDLE_AUTO_ALLOC_HEAD);
    assets->sprBackButton = ReadFileFromBundle(aBbNlBb_1, NL_FILE_BACK_BUTTON, BINARYBUNDLE_AUTO_ALLOC_HEAD);

    FontFile__Init(&assets->font);
    FontFile__InitFromPath(&assets->font, aFntFontIplFnt_ovl03, TRUE);

    return assets;
#else
    // clang-format off
	push {r4, lr}
	mov r0, #0xa0
	bl _AllocHeadHEAP_SYSTEM
	mov r4, r0
	mov r0, #0
	mov r1, r4
	mov r2, #0xa0
	bl MIi_CpuClear16
	mov r1, #0
	ldr r0, =aBbDmasBb
	mov r2, r1
	bl ReadFileFromBundle
	str r0, [r4]
	ldr r0, =aBbNlBb_1
	mov r1, #1
	mov r2, #0
	bl ReadFileFromBundle
	str r0, [r4, #4]
	mov r0, r4
	add r0, #8
	bl FontFile__Init
	mov r0, r4
	ldr r1, =aFntFontIplFnt_ovl03
	add r0, #8
	mov r2, #1
	bl FontFile__InitFromPath
	mov r0, r4
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenu__ReleaseAssets(StageSelectMenuAssets *assets)
{
#ifdef NON_MATCHING
    FontFile__Release(&assets->font);

    HeapFree(HEAP_USER, assets->sprMenu);
    assets->sprMenu = NULL;

    HeapFree(HEAP_USER, assets->sprBackButton);
    assets->sprBackButton = NULL;

    HeapFree(HEAP_SYSTEM, assets);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	add r0, #8
	bl FontFile__Release
	mov r5, r7
	mov r0, #8
	beq _0215D9B6
	mov r4, r7
	mov r6, #0
	add r4, #8
_0215D9AA:
	ldr r0, [r5, #0]
	bl _FreeHEAP_USER
	stmia r5!, {r6}
	cmp r5, r4
	bne _0215D9AA
_0215D9B6:
	mov r0, r7
	bl _FreeHEAP_SYSTEM
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Starts the menu in one of the engines, on the stage the game is in.
NONMATCH_FUNC void StageSelectMenu__Create(StageSelectMenuAssets *assets, BOOL useEngineB, StageSelectMenuFlags flags)
{
#ifdef NON_MATCHING
    StageSelectMenu__Singleton = TaskCreate(StageSelectMenu__Main, StageSelectMenu__Destructor, TASK_FLAG_NONE, 0, PRIORITY_MAIN, TASK_GROUP(0), StageSelectMenu);
    assets->selection          = STAGESELECTMENU_SELECTION_NONE;

    StageSelectMenu *work = GetMenu();
    TaskInitWork16(work);

    work->assets       = assets;
    work->useEngineB   = useEngineB;
    work->flags        = flags;
    work->notSelecting = TRUE;
    StageSelectMenu__InitActCounts(work);

    work->stage = (u16)gameState.stageID;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r5, r0
	ldr r0, =0x00003002
	mov r7, r2
	str r0, [sp]
	mov r2, #0
	mov r6, r1
	ldr r0, =0x00001404
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =StageSelectMenu__Main
	ldr r1, =StageSelectMenu__Destructor
	mov r3, r2
	bl TaskCreate_
	ldr r1, =StageSelectMenu__Singleton
	mov r2, #0
	str r0, [r1]
	mov r0, r5
	add r0, #0x94
	str r2, [r0]
	ldr r0, [r1, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x00001404
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	ldr r1, =0x000013D0
	str r5, [r4]
	str r6, [r4, r1]
	add r0, r1, #4
	strh r7, [r4, r0]
	mov r0, #1
	add r1, #0xc
	str r0, [r4, r1]
	mov r0, r4
	bl StageSelectMenu__InitActCounts
	ldr r0, =gameState
	ldrh r1, [r0, #0x28]
	ldr r0, =0x000013E0
	str r1, [r4, r0]
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC BOOL StageSelectMenu__IsFinished(StageSelectMenuAssets *assets)
{
#ifdef NON_MATCHING
    return StageSelectMenu__GetSelection(assets) != STAGESELECTMENU_SELECTION_NONE;
#else
    // clang-format off
	push {r3, lr}
	bl StageSelectMenu__GetSelection
	cmp r0, #0
	beq _0215DA4E
	mov r0, #1
	pop {r3, pc}
_0215DA4E:
	mov r0, #0
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC StageSelectMenuSelection StageSelectMenu__GetSelection(StageSelectMenuAssets *assets)
{
#ifdef NON_MATCHING
    return assets->selection;
#else
    // clang-format off
	add r0, #0x94
	ldr r0, [r0, #0]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenu__SetCallback(StageSelectMenuAssets *assets, StageSelectMenuCallback callback, void *context)
{
#ifdef NON_MATCHING
    assets->callback = callback;
    assets->context  = context;
#else
    // clang-format off
	mov r3, r0
	add r3, #0x98
	str r1, [r3]
	add r0, #0x9c
	str r2, [r0]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The stage the player is on, or STAGE_COUNT while there is nothing to choose.
NONMATCH_FUNC s32 StageSelectMenu__GetStage(void)
{
#ifdef NON_MATCHING
    StageSelectMenu *work = GetMenu();

    if (work->notSelecting)
        return STAGE_COUNT;

    return work->stage;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x000013DC
	ldr r2, [r0, r1]
	cmp r2, #0
	beq _0215DA7E
	mov r0, #0x2e
	pop {r3, pc}
_0215DA7E:
	add r1, r1, #4
	ldr r0, [r0, r1]
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Gives the game its stage.
NONMATCH_FUNC void StageSelectMenu__Destructor(Task *task)
{
#ifdef NON_MATCHING
    StageSelectMenu *work = TaskGetWork(task, StageSelectMenu);

    if ((work->flags & STAGESELECTMENU_FLAG_TIME_ATTACK) != 0)
        TimeAttackRankList__Destroy(&work->rankList);

    for (u32 i = 0; i < ARRAY_COUNT(work->sprites); i++)
    {
        AnimatorSprite__Release(&work->sprites[i]);
    }

    for (u32 i = 0; i < ARRAY_COUNT(work->aniDigits); i++)
    {
        AnimatorSprite__Release(&work->aniDigits[i]);
    }

    for (u32 i = 0; i < ARRAY_COUNT(work->aniRanks); i++)
    {
        AnimatorSprite__Release(&work->aniRanks[i]);
    }

    for (u32 i = 0; i < ARRAY_COUNT(work->buttons); i++)
    {
        AnimatorSprite__Release(&work->buttons[i].animator);
    }

    gameState.stageID          = StageSelectMenu__GetGameStage(work->stage);
    StageSelectMenu__Singleton = NULL;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	bl GetTaskWork_
	mov r6, r0
	ldr r0, =0x000013D4
	ldrh r1, [r6, r0]
	mov r0, #0x80
	tst r0, r1
	beq _0215DAA4
	add r0, r6, #4
	bl TimeAttackRankList__Destroy
_0215DAA4:
	ldr r0, =0x000005C8
	add r5, r6, r0
	mov r0, #0x9b
	lsl r0, r0, #4
	add r4, r6, r0
	cmp r5, r4
	beq _0215DABE
_0215DAB2:
	mov r0, r5
	bl AnimatorSprite__Release
	add r5, #0x64
	cmp r5, r4
	bne _0215DAB2
_0215DABE:
	mov r0, #0x9b
	lsl r0, r0, #4
	add r5, r6, r0
	ldr r0, =0x00000D98
	add r4, r6, r0
	cmp r5, r4
	beq _0215DAD8
_0215DACC:
	mov r0, r5
	bl AnimatorSprite__Release
	add r5, #0x64
	cmp r5, r4
	bne _0215DACC
_0215DAD8:
	ldr r0, =0x00000D98
	add r5, r6, r0
	ldr r0, =0x00000F8C
	add r4, r6, r0
	cmp r5, r4
	beq _0215DAF0
_0215DAE4:
	mov r0, r5
	bl AnimatorSprite__Release
	add r5, #0x64
	cmp r5, r4
	bne _0215DAE4
_0215DAF0:
	ldr r0, =0x00000FA4
	add r5, r6, r0
	ldr r0, =0x000013C4
	add r4, r6, r0
	cmp r5, r4
	beq _0215DB0A
_0215DAFC:
	mov r0, r5
	add r0, #0x38
	bl AnimatorSprite__Release
	add r5, #0xb0
	cmp r5, r4
	bne _0215DAFC
_0215DB0A:
	ldr r0, =0x000013E0
	ldr r0, [r6, r0]
	bl StageSelectMenu__GetGameStage
	ldr r1, =gameState
	strh r0, [r1, #0x28]
	ldr r0, =StageSelectMenu__Singleton
	mov r1, #0
	str r1, [r0]
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Ends the choosing, with the act or with nothing.
NONMATCH_FUNC void StageSelectMenu__Select(StageSelectMenuSelection selection)
{
#ifdef NON_MATCHING
    StageSelectMenu *work         = GetMenu();
    StageSelectMenuButton *button = &work->buttons[BUTTON_BEFORE_ACTS + StageSelectMenu__GetAct(work->stage)];

    work->notSelecting = TRUE;

    switch (selection)
    {
        case STAGESELECTMENU_SELECTION_DECIDED:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
            AnimatorSprite__SetAnimation(&button->animator, button->animChosen);
            CallMenu(work->assets, STAGESELECTMENU_EVENT_DECIDED);

            work->selection      = STAGESELECTMENU_SELECTION_DECIDED;
            work->selectionTimer = SHOW_SELECTION_TIME;
            break;

        case STAGESELECTMENU_SELECTION_CANCELLED:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);
            AnimatorSprite__SetAnimation(&button->animator, button->animIdle);
            CallMenu(work->assets, STAGESELECTMENU_EVENT_CANCELLED);

            work->sprites[SPRITE_ACT_CURSOR].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
            work->buttons[BUTTON_BACK].animator.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
            work->selection      = STAGESELECTMENU_SELECTION_CANCELLED;
            work->selectionTimer = 0;
            break;
    }

    SetCurrentTaskMainEvent(StageSelectMenu__Main_ShowSelection);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r5, r0
	ldr r0, =0x000013E0
	ldr r0, [r5, r0]
	bl StageSelectMenu__GetAct
	ldr r1, =0x00000FA4
	add r4, r5, r1
	add r1, r0, #2
	mov r6, r1
	mov r0, #0xb0
	mul r6, r0
	mov r0, #1
	ldr r1, =0x000013DC
	cmp r7, #1
	str r0, [r5, r1]
	beq _0215DB76
	cmp r7, #2
	beq _0215DBAE
	b _0215DBF4
_0215DB76:
	mov r0, #0
	bl PlaySysMenuNavSfx
	add r1, r4, r6
	add r1, #0xa4
	add r0, r4, r6
	ldrh r1, [r1, #0]
	add r0, #0x38
	bl AnimatorSprite__SetAnimation
	ldr r2, [r5, #0]
	mov r0, r2
	add r0, #0x98
	ldr r3, [r0, #0]
	cmp r3, #0
	beq _0215DBA0
	add r2, #0x9c
	mov r0, #0
	ldr r2, [r2, #0]
	mov r1, r0
	blx r3
_0215DBA0:
	ldr r0, =0x000013C8
	mov r1, #1
	str r1, [r5, r0]
	mov r1, #0x10
	add r0, r0, #4
	str r1, [r5, r0]
	b _0215DBF4
_0215DBAE:
	bl PlaySysMenuNavSfx
	add r1, r4, r6
	add r1, #0xa0
	add r0, r4, r6
	ldrh r1, [r1, #0]
	add r0, #0x38
	bl AnimatorSprite__SetAnimation
	ldr r2, [r5, #0]
	mov r0, r2
	add r0, #0x98
	ldr r3, [r0, #0]
	cmp r3, #0
	beq _0215DBD6
	add r2, #0x9c
	ldr r2, [r2, #0]
	mov r0, #1
	mov r1, #0
	blx r3
_0215DBD6:
	ldr r0, =0x00000794
	mov r1, #1
	ldr r2, [r5, r0]
	orr r2, r1
	str r2, [r5, r0]
	ldr r0, =0x00001018
	ldr r2, [r5, r0]
	orr r1, r2
	str r1, [r5, r0]
	ldr r0, =0x000013C8
	mov r1, #2
	str r1, [r5, r0]
	mov r1, #0
	add r0, r0, #4
	str r1, [r5, r0]
_0215DBF4:
	ldr r0, =StageSelectMenu__Main_ShowSelection
	bl SetCurrentTaskMainEvent
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// userData is the direction, -1 or 1.
NONMATCH_FUNC void StageSelectMenu__TouchCallback_Arrow(TouchAreaResponse *response, TouchArea *area, void *userData)
{
#ifdef NON_MATCHING
    if (response->flags == TOUCHAREA_RESPONSE_ENTERED_AREA_3 && (area->responseFlags & TOUCHAREA_RESPONSE_CHECK_RECT2) == 0)
    {
        StageSelectMenu *work = GetMenu();

        StageSelectMenu__SetStage(StageSelectMenu__FindNextZone(work->stage, (s32)userData), FALSE);
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
        StageSelectMenu__UpdateRankList();
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r2
	ldr r2, [r1, #0x14]
	ldr r1, [r0, #0]
	mov r0, #2
	lsl r0, r0, #0x14
	cmp r1, r0
	bne _0215DC56
	lsr r0, r0, #0xa
	tst r0, r2
	bne _0215DC56
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x000013E0
	ldr r0, [r0, r1]
	lsl r1, r4, #0x10
	asr r1, r1, #0x10
	bl StageSelectMenu__FindNextZone
	mov r1, #0
	bl StageSelectMenu__SetStage
	mov r0, #2
	bl PlaySysMenuNavSfx
	bl StageSelectMenu__UpdateRankList
_0215DC56:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// userData is the act.
NONMATCH_FUNC void StageSelectMenu__TouchCallback_Act(TouchAreaResponse *response, TouchArea *area, void *userData)
{
#ifdef NON_MATCHING
    UNUSED(area);

    if (response->flags == TOUCHAREA_RESPONSE_ENTERED_AREA_ALT)
    {
        StageSelectMenu *work = GetMenu();

        StageSelectMenu__SetStage(StageSelectMenu__FindAct(work->stage, (s32)userData), TRUE);
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
        StageSelectMenu__UpdateRankList();
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r1, [r0, #0]
	mov r0, #1
	lsl r0, r0, #0x16
	mov r4, r2
	cmp r1, r0
	bne _0215DC92
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x000013E0
	ldr r0, [r0, r1]
	lsl r1, r4, #0x10
	lsr r1, r1, #0x10
	bl StageSelectMenu__FindAct
	mov r1, #1
	bl StageSelectMenu__SetStage
	mov r0, #2
	bl PlaySysMenuNavSfx
	bl StageSelectMenu__UpdateRankList
_0215DC92:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenu__OnActChosen(StageSelectMenuButton *button, void *context)
{
#ifdef NON_MATCHING
    UNUSED(context);

    AnimatorSprite__SetAnimation(&button->animator, button->animChosen);
    StageSelectMenu__Select(STAGESELECTMENU_SELECTION_DECIDED);
#else
    // clang-format off
	push {r3, lr}
	mov r1, r0
	add r1, #0xa4
	ldrh r1, [r1, #0]
	add r0, #0x38
	bl AnimatorSprite__SetAnimation
	mov r0, #1
	bl StageSelectMenu__Select
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenu__OnBackChosen(StageSelectMenuButton *button, void *context)
{
#ifdef NON_MATCHING
    UNUSED(context);

    AnimatorSprite__SetAnimation(&button->animator, button->animChosen);
    StageSelectMenu__Select(STAGESELECTMENU_SELECTION_CANCELLED);
#else
    // clang-format off
	push {r3, lr}
	mov r1, r0
	add r1, #0xa4
	ldrh r1, [r1, #0]
	add r0, #0x38
	bl AnimatorSprite__SetAnimation
	mov r0, #2
	bl StageSelectMenu__Select
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The zone's picture is mixed with the background: this task takes it out and brings it back with each change of zone.
NONMATCH_FUNC void StageSelectMenuPicture__Create(BOOL useEngineB)
{
#ifdef NON_MATCHING
    Task *task = TaskCreate(StageSelectMenuPicture__Main_FadeIn, StageSelectMenuPicture__Destructor, TASK_FLAG_NONE, 0, PRIORITY_PICTURE, TASK_GROUP(0), StageSelectMenuPicture);

    StageSelectMenuPicture *work = TaskGetWork(task, StageSelectMenuPicture);
    TaskInitWork16(work);

    work->zone       = 0;
    work->useEngineB = useEngineB;

    VRAMSystem__GFXControl[useEngineB]->blendManager.blendControl.value            = 0;
    VRAMSystem__GFXControl[work->useEngineB]->blendManager.blendControl.plane2_BG2 = TRUE;
    VRAMSystem__GFXControl[work->useEngineB]->blendManager.blendControl.effect     = BLENDTYPE_ALPHA;
    VRAMSystem__GFXControl[work->useEngineB]->blendManager.blendAlpha.ev1          = BLEND_MAX;
    VRAMSystem__GFXControl[work->useEngineB]->blendManager.blendAlpha.ev2          = 0;
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0xc
	mov r5, r0
	ldr r0, =0x00003043
	mov r2, #0
	str r0, [sp]
	str r2, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r0, =StageSelectMenuPicture__Main_FadeIn
	ldr r1, =StageSelectMenuPicture__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	mov r1, r4
	mov r2, #0xc
	bl MIi_CpuClear16
	mov r2, #0
	str r2, [r4]
	ldr r0, =VRAMSystem__GFXControl
	lsl r1, r5, #2
	ldr r1, [r0, r1]
	str r5, [r4, #8]
	strh r2, [r1, #0x20]
	ldr r1, [r4, #8]
	lsl r1, r1, #2
	ldr r3, [r0, r1]
	mov r1, #1
	ldrh r2, [r3, #0x20]
	lsl r1, r1, #0xa
	orr r1, r2
	strh r1, [r3, #0x20]
	ldr r1, [r4, #8]
	lsl r1, r1, #2
	ldr r3, [r0, r1]
	mov r1, #0xc0
	ldrh r2, [r3, #0x20]
	bic r2, r1
	mov r1, #0x40
	orr r1, r2
	strh r1, [r3, #0x20]
	ldr r1, [r4, #8]
	lsl r1, r1, #2
	ldr r3, [r0, r1]
	mov r1, #0x1f
	ldrh r2, [r3, #0x22]
	bic r2, r1
	mov r1, #0x10
	orr r1, r2
	strh r1, [r3, #0x22]
	ldr r1, [r4, #8]
	lsl r1, r1, #2
	ldr r2, [r0, r1]
	ldr r0, =0xFFFFE0FF
	ldrh r1, [r2, #0x22]
	and r0, r1
	strh r0, [r2, #0x22]
	add sp, #0xc
	pop {r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenuPicture__Destructor(Task *task)
{
#ifdef NON_MATCHING
    StageSelectMenuPicture *work = TaskGetWork(task, StageSelectMenuPicture);

    VRAMSystem__GFXControl[work->useEngineB]->blendManager.blendControl.value = 0;
    VRAMSystem__GFXControl[work->useEngineB]->blendManager.blendAlpha.value   = VRAMSystem__GFXControl[work->useEngineB]->blendManager.blendControl.value;
#else
    // clang-format off
	push {r3, lr}
	bl GetTaskWork_
	ldr r1, [r0, #8]
	ldr r2, =VRAMSystem__GFXControl
	lsl r1, r1, #2
	ldr r1, [r2, r1]
	mov r3, #0
	strh r3, [r1, #0x20]
	ldr r0, [r0, #8]
	lsl r0, r0, #2
	ldr r1, [r2, r0]
	ldrh r0, [r1, #0x20]
	strh r0, [r1, #0x22]
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The acts of a zone that can be chosen.
NONMATCH_FUNC u8 StageSelectMenu__GetActCount(u16 zone)
{
#ifdef NON_MATCHING
    return GetActCount(zone);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	add r1, r4, r0
	ldr r0, =0x000013E3
	ldrb r0, [r1, r0]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC u16 StageSelectMenu__GetStageOfAct(u16 zone, u16 act)
{
#ifdef NON_MATCHING
    return StageSelectMenu__zoneStages[zone - 1][act];
#else
    // clang-format off
	sub r0, r0, #1
	lsl r2, r0, #3
	ldr r0, =StageSelectMenu__zoneStages
	lsl r1, r1, #1
	add r0, r0, r2
	ldrh r0, [r1, r0]
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC u8 StageSelectMenu__GetZone(s32 stage)
{
#ifdef NON_MATCHING
    return StageSelectMenu__stages[stage].zone;
#else
    // clang-format off
	lsl r1, r0, #1
	add r1, r0, r1
	ldr r0, =StageSelectMenu__stages
	ldrb r0, [r0, r1]
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC u8 StageSelectMenu__GetAct(s32 stage)
{
#ifdef NON_MATCHING
    return StageSelectMenu__stages[stage].act;
#else
    // clang-format off
	lsl r1, r0, #1
	add r1, r0, r1
	ldr r0, =0x0217DBD9
	ldrb r0, [r0, r1]
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The stage of an act in the zone of the given stage, or of the last act that can be chosen in it.
NONMATCH_FUNC u16 StageSelectMenu__FindAct(s32 stage, u16 act)
{
#ifdef NON_MATCHING
    s32 zone = StageSelectMenu__stages[stage].zone;

    while (act > GetActCount(zone))
    {
        act--;
    }

    return StageSelectMenu__zoneStages[zone - 1][act];
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r5, r1
	lsl r1, r0, #1
	add r1, r0, r1
	ldr r0, =StageSelectMenu__stages
	ldrb r4, [r0, r1]
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	add r1, r4, r0
	ldr r0, =0x000013E3
	ldrb r0, [r1, r0]
	cmp r5, r0
	ble _0215DE0A
	ldr r6, =StageSelectMenu__Singleton
	ldr r7, =0x000013E3
_0215DDF6:
	sub r0, r5, #1
	lsl r0, r0, #0x10
	lsr r5, r0, #0x10
	ldr r0, [r6, #0]
	bl GetTaskWork_
	add r0, r4, r0
	ldrb r0, [r0, r7]
	cmp r5, r0
	bgt _0215DDF6
_0215DE0A:
	ldr r0, =0x0217DC5A
	lsl r2, r4, #3
	lsl r1, r5, #1
	add r0, r0, r2
	ldrh r0, [r1, r0]
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The same act in the next zone, or the one before, that has something to choose.
NONMATCH_FUNC u16 StageSelectMenu__FindNextZone(s32 stage, s16 direction)
{
#ifdef NON_MATCHING
    s32 zone = StageSelectMenu__stages[stage].zone;
    s32 act  = StageSelectMenu__stages[stage].act;
    s32 step = direction;

    do
    {
        zone += step;

        while (zone < 1)
        {
            zone += ZONE_COUNT;
        }

        while (zone > ZONE_COUNT)
        {
            zone -= ZONE_COUNT;
        }

        step = step > 0 ? 1 : -1;
    } while (GetActCount(zone) == 0);

    while (act > GetActCount(zone))
    {
        act--;
    }

    return StageSelectMenu__zoneStages[zone - 1][act];
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r5, r1
	lsl r1, r0, #1
	add r1, r0, r1
	ldr r0, =StageSelectMenu__stages
	ldr r7, =StageSelectMenu__Singleton
	ldrb r4, [r0, r1]
	ldr r0, =0x0217DBD9
	ldrb r6, [r0, r1]
_0215DE3A:
	add r4, r4, r5
	cmp r4, #0
	bgt _0215DE46
_0215DE40:
	add r4, #0x1c
	cmp r4, #0
	ble _0215DE40
_0215DE46:
	cmp r4, #0x1d
	blt _0215DE50
_0215DE4A:
	sub r4, #0x1c
	cmp r4, #0x1d
	bge _0215DE4A
_0215DE50:
	cmp r5, #0
	ble _0215DE58
	mov r5, #1
	b _0215DE5C
_0215DE58:
	mov r5, #0
	mvn r5, r5
_0215DE5C:
	ldr r0, [r7, #0]
	bl GetTaskWork_
	add r1, r4, r0
	ldr r0, =0x000013E3
	ldrb r0, [r1, r0]
	cmp r0, #0
	beq _0215DE3A
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	add r1, r4, r0
	ldr r0, =0x000013E3
	ldrb r0, [r1, r0]
	cmp r6, r0
	ble _0215DE92
	ldr r5, =StageSelectMenu__Singleton
	ldr r7, =0x000013E3
_0215DE82:
	ldr r0, [r5, #0]
	sub r6, r6, #1
	bl GetTaskWork_
	add r0, r4, r0
	ldrb r0, [r0, r7]
	cmp r6, r0
	bgt _0215DE82
_0215DE92:
	ldr r0, =0x0217DC5A
	lsl r2, r4, #3
	lsl r1, r6, #1
	add r0, r0, r2
	ldrh r0, [r1, r0]
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The next act of the zone, or the one before.
NONMATCH_FUNC u16 StageSelectMenu__FindNextAct(s32 stage, s32 direction)
{
#ifdef NON_MATCHING
    s32 zone     = StageSelectMenu__stages[stage].zone;
    s32 act      = direction + StageSelectMenu__stages[stage].act;
    s32 actCount = StageSelectMenu__GetActCount(zone);

    while (act < 1)
    {
        act += actCount;
    }

    while (act > actCount)
    {
        act -= actCount;
    }

    while (act > GetActCount(zone))
    {
        act--;
    }

    return StageSelectMenu__zoneStages[zone - 1][act];
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	lsl r2, r0, #1
	add r2, r0, r2
	ldr r0, =StageSelectMenu__stages
	ldrb r4, [r0, r2]
	ldr r0, =0x0217DBD9
	ldrb r0, [r0, r2]
	add r5, r1, r0
	mov r0, r4
	bl StageSelectMenu__GetActCount
	cmp r5, #0
	bgt _0215DED4
_0215DECE:
	add r5, r5, r0
	cmp r5, #0
	ble _0215DECE
_0215DED4:
	cmp r5, r0
	ble _0215DEDE
_0215DED8:
	sub r5, r5, r0
	cmp r5, r0
	bgt _0215DED8
_0215DEDE:
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	add r1, r4, r0
	ldr r0, =0x000013E3
	ldrb r0, [r1, r0]
	cmp r5, r0
	ble _0215DF04
	ldr r6, =StageSelectMenu__Singleton
	ldr r7, =0x000013E3
_0215DEF4:
	ldr r0, [r6, #0]
	sub r5, r5, #1
	bl GetTaskWork_
	add r0, r4, r0
	ldrb r0, [r0, r7]
	cmp r5, r0
	bgt _0215DEF4
_0215DF04:
	ldr r0, =0x0217DC5A
	lsl r2, r4, #3
	lsl r1, r5, #1
	add r0, r0, r2
	ldrh r0, [r1, r0]
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The button does nothing of its own until StageSelectMenu__SetButtonAnims, but calls both callbacks.
NONMATCH_FUNC void StageSelectMenu__InitButton(StageSelectMenuButton *button, s32 id, s16 flags, void (*onChosen)(StageSelectMenuButton *button, void *context), TouchAreaCallback callback,
                                        void *context)
{
#ifdef NON_MATCHING
    button->enabled  = FALSE;
    button->onChosen = onChosen;
    button->callback = callback;

    TouchField__InitAreaSprite(&button->touchArea, &button->animator, id, flags, StageSelectMenu__TouchCallback_Button, context);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #8
	mov r5, r1
	mov r1, r0
	mov r4, r2
	mov r2, #0
	add r1, #0x9c
	str r2, [r1]
	mov r1, r0
	add r1, #0xac
	str r3, [r1]
	mov r1, r0
	ldr r2, [sp, #0x18]
	add r1, #0xa8
	str r2, [r1]
	ldr r1, =StageSelectMenu__TouchCallback_Button
	mov r2, r5
	str r1, [sp]
	ldr r1, [sp, #0x1c]
	mov r3, r4
	str r1, [sp, #4]
	mov r1, r0
	add r1, #0x38
	bl TouchField__InitAreaSprite
	add sp, #8
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenu__SetButtonAnims(StageSelectMenuButton *button, u16 animIdle, u16 animSelected, u16 animChosen)
{
#ifdef NON_MATCHING
    button->enabled      = TRUE;
    button->animIdle     = animIdle;
    button->animSelected = animSelected;
    button->animChosen   = animChosen;

    AnimatorSprite__SetAnimation(&button->animator, animIdle);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r4, r0
	mov r5, #1
	add r4, #0x9c
	str r5, [r4]
	mov r4, r0
	add r4, #0xa0
	strh r1, [r4]
	mov r4, r0
	add r4, #0xa2
	strh r2, [r4]
	mov r2, r0
	add r2, #0xa4
	add r0, #0x38
	strh r3, [r2]
	bl AnimatorSprite__SetAnimation
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenu__TouchCallback_Button(TouchAreaResponse *response, TouchArea *area, void *userData)
{
#ifdef NON_MATCHING
    StageSelectMenuButton *button        = (StageSelectMenuButton *)area;
    TouchAreaResponseFlags responseFlags = area->responseFlags;

    switch (response->flags)
    {
        case TOUCHAREA_RESPONSE_ENTERED_AREA_2:
            if (button->enabled && (responseFlags & TOUCHAREA_RESPONSE_CHECK_RECT2) == 0)
            {
                AnimatorSprite__SetAnimation(&button->animator, button->animSelected);
                PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
            }
            break;

        case TOUCHAREA_RESPONSE_20000:
            if (button->enabled && (responseFlags & TOUCHAREA_RESPONSE_CHECK_RECT2) == 0)
                AnimatorSprite__SetAnimation(&button->animator, button->animIdle);
            break;

        case TOUCHAREA_RESPONSE_EXITED_AREA_ALT:
            if ((responseFlags & TOUCHAREA_RESPONSE_20) != 0 && (responseFlags & TOUCHAREA_RESPONSE_CHECK_RECT2) == 0 && button->onChosen != NULL)
                button->onChosen(button, userData);
            break;
    }

    if (button->callback != NULL)
        button->callback(response, area, userData);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r5, r0
	mov r4, r1
	mov r0, #1
	mov r6, r2
	ldr r1, [r5, #0]
	lsl r0, r0, #0x10
	ldr r2, [r4, #0x14]
	cmp r1, r0
	beq _0215DFA6
	lsl r3, r0, #1
	cmp r1, r3
	beq _0215DFCE
	lsl r0, r0, #8
	cmp r1, r0
	beq _0215DFEE
	b _0215E00C
_0215DFA6:
	mov r1, r4
	add r1, #0x9c
	ldr r1, [r1, #0]
	cmp r1, #0
	beq _0215E00C
	beq _0215E00C
	lsr r0, r0, #5
	tst r0, r2
	bne _0215E00C
	mov r1, r4
	add r1, #0xa2
	ldrh r1, [r1, #0]
	mov r0, r4
	add r0, #0x38
	bl AnimatorSprite__SetAnimation
	mov r0, #2
	bl PlaySysMenuNavSfx
	b _0215E00C
_0215DFCE:
	mov r1, r4
	add r1, #0x9c
	ldr r1, [r1, #0]
	cmp r1, #0
	beq _0215E00C
	lsr r0, r0, #5
	tst r0, r2
	bne _0215E00C
	mov r1, r4
	add r1, #0xa0
	ldrh r1, [r1, #0]
	mov r0, r4
	add r0, #0x38
	bl AnimatorSprite__SetAnimation
	b _0215E00C
_0215DFEE:
	mov r0, #0x20
	mov r1, r2
	tst r1, r0
	beq _0215E00C
	lsl r0, r0, #6
	tst r0, r2
	bne _0215E00C
	mov r0, r4
	add r0, #0xac
	ldr r2, [r0, #0]
	cmp r2, #0
	beq _0215E00C
	mov r0, r4
	mov r1, r6
	blx r2
_0215E00C:
	mov r0, r4
	add r0, #0xa8
	ldr r3, [r0, #0]
	cmp r3, #0
	beq _0215E01E
	mov r0, r5
	mov r1, r4
	mov r2, r6
	blx r3
_0215E01E:
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Takes a position from one place to another; it ends by itself, or with the menu.
NONMATCH_FUNC void StageSelectMover__Create(Vec2Fx16 *position, fx16 curve, fx16 speed, u16 delay, s32 startX, s32 startY, s32 endX, s32 endY, u32 priority, u32 group)
{
#ifdef NON_MATCHING
    Task *task = TaskCreate(StageSelectMover__Main, NULL, TASK_FLAG_NONE, 0, (u16)priority, (u8)group, StageSelectMover);

    StageSelectMover *work = TaskGetWork(task, StageSelectMover);
    TaskInitWork16(work);

    work->position = position;
    work->delay    = delay;
    work->start.x  = FX32_FROM_WHOLE(startX);
    work->start.y  = FX32_FROM_WHOLE(startY);
    work->end.x    = FX32_FROM_WHOLE(endX);
    work->end.y    = FX32_FROM_WHOLE(endY);
    work->curve    = curve;
    work->speed    = speed;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x10
	mov r5, r0
	str r3, [sp, #0xc]
	add r0, sp, #0x18
	ldrh r0, [r0, #0x20]
	mov r6, r1
	mov r1, #0
	str r0, [sp]
	add r0, sp, #0x3c
	ldrb r0, [r0, #0]
	mov r7, r2
	mov r2, r1
	str r0, [sp, #4]
	mov r0, #0x20
	str r0, [sp, #8]
	ldr r0, =StageSelectMover__Main
	mov r3, r1
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	mov r1, r4
	mov r2, #0x20
	bl MIi_CpuClear16
	str r5, [r4]
	ldr r0, [sp, #0xc]
	strh r0, [r4, #4]
	ldr r0, [sp, #0x28]
	lsl r0, r0, #0xc
	str r0, [r4, #8]
	ldr r0, [sp, #0x2c]
	lsl r0, r0, #0xc
	str r0, [r4, #0xc]
	ldr r0, [sp, #0x30]
	lsl r0, r0, #0xc
	str r0, [r4, #0x10]
	ldr r0, [sp, #0x34]
	lsl r0, r0, #0xc
	str r0, [r4, #0x14]
	strh r6, [r4, #0x18]
	strh r7, [r4, #0x1c]
	add sp, #0x10
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Changes the stage, unless it is KEEP_STAGE, and marks its act.
NONMATCH_FUNC void StageSelectMenu__SetStage(s32 stage, BOOL resetRaise)
{
#ifdef NON_MATCHING
    StageSelectMenu *work = GetMenu();
    StageSelectMenuButton *button;

    if (stage != KEEP_STAGE)
    {
        button = &work->buttons[BUTTON_BEFORE_ACTS + StageSelectMenu__GetAct(work->stage)];
        AnimatorSprite__SetAnimation(&button->animator, button->animIdle);

        work->stage = (u16)stage;
    }

    button = &work->buttons[BUTTON_BEFORE_ACTS + StageSelectMenu__GetAct(work->stage)];
    AnimatorSprite__SetAnimation(&button->animator, button->animSelected);

    if (resetRaise)
        work->actRaise = 0;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r5, r0
	ldr r0, =StageSelectMenu__Singleton
	mov r6, r1
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	mvn r0, r0
	cmp r5, r0
	beq _0215E0C6
	ldr r0, =0x000013E0
	ldr r0, [r4, r0]
	bl StageSelectMenu__GetAct
	add r2, r0, #2
	ldr r1, =0x00000FA4
	mov r0, #0xb0
	mov r3, r2
	add r1, r4, r1
	mul r3, r0
	add r0, r1, r3
	add r1, r1, r3
	add r1, #0xa0
	ldrh r1, [r1, #0]
	add r0, #0x38
	bl AnimatorSprite__SetAnimation
	lsl r0, r5, #0x10
	lsr r1, r0, #0x10
	ldr r0, =0x000013E0
	str r1, [r4, r0]
_0215E0C6:
	ldr r0, =0x000013E0
	ldr r0, [r4, r0]
	bl StageSelectMenu__GetAct
	ldr r1, =0x00000FA4
	add r3, r4, r1
	add r1, r0, #2
	mov r0, #0xb0
	mov r2, r1
	mul r2, r0
	add r1, r3, r2
	add r1, #0xa2
	add r0, r3, r2
	ldrh r1, [r1, #0]
	add r0, #0x38
	bl AnimatorSprite__SetAnimation
	cmp r6, #0
	beq _0215E0F2
	ldr r0, =0x000013C4
	mov r1, #0
	str r1, [r4, r0]
_0215E0F2:
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenu__DrawSpriteAt(AnimatorSprite *animator, const Vec2Fx16 *offset)
{
#ifdef NON_MATCHING
    Vec2Fx16 position = animator->pos;

    animator->pos.x += offset->x;
    animator->pos.y += offset->y;
    AnimatorSprite__DrawFrame(animator);

    animator->pos = position;
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #4
	mov r4, r0
	ldr r2, [r4, #8]
	str r2, [sp]
	mov r2, #8
	ldrsh r3, [r4, r2]
	mov r2, #0
	ldrsh r2, [r1, r2]
	add r2, r3, r2
	strh r2, [r4, #8]
	mov r2, #0xa
	ldrsh r3, [r4, r2]
	mov r2, #2
	ldrsh r1, [r1, r2]
	add r1, r3, r1
	strh r1, [r4, #0xa]
	bl AnimatorSprite__DrawFrame
	ldr r0, [sp]
	str r0, [r4, #8]
	add sp, #4
	pop {r3, r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The menu asks for this and does nothing with it.
NONMATCH_FUNC BOOL StageSelectMenu__IsSkipHeld(void)
{
#ifdef NON_MATCHING
    return (padInput.btnDown & (PAD_BUTTON_A | PAD_BUTTON_B)) != 0;
#else
    // clang-format off
	ldr r0, =padInput
	ldrh r1, [r0, #0]
	mov r0, #3
	tst r0, r1
	beq _0215E142
	mov r0, #1
	bx lr
_0215E142:
	mov r0, #0
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Leaves in each zone the acts up to the first one that isn't cleared.
NONMATCH_FUNC void StageSelectMenu__InitActCounts(StageSelectMenu *work)
{
#ifdef NON_MATCHING
    BOOL timeAttack = (work->flags & STAGESELECTMENU_FLAG_TIME_ATTACK) != 0;

    for (u32 zone = 1; zone <= ZONE_COUNT; zone++)
    {
        work->actCount[zone - 1] = StageSelectMenu__zoneStages[zone - 1][0];
    }

    for (u32 zone = 1; zone <= ZONE_COUNT; zone++)
    {
        u32 actCount = GetActCount(zone);

        for (u32 i = 0; i < actCount; i++)
        {
            if (!MenuHelpers__CheckStageCleared(StageSelectMenu__zoneStages[zone - 1][1 + i], FALSE, timeAttack))
            {
                work->actCount[zone - 1] = i;
                break;
            }
        }
    }

    if (!timeAttack)
    {
        // The races are for time attack only
        for (u32 zone = ZONE_RACE_1; zone <= ZONE_COUNT; zone++)
        {
            work->actCount[zone - 1] = 0;
        }

        if (!MenuHelpers__CheckStageCleared(MenuHelpers__GetStageIDForStageSelect(SAVE_STAGE_TUTORIAL), FALSE, FALSE))
            work->actCount[ZONE_TUTORIAL - 1] = 0;
    }
    else
    {
        work->actCount[ZONE_TUTORIAL - 1] = 0;
    }

    u32 total = 0;
    for (u32 zone = 1; zone <= ZONE_COUNT; zone++)
    {
        total += work->actCount[zone - 1];
    }

    // With nothing to choose, an act of zone 2, as in the original: not of the first
    if (total == 0)
        work->actCount[2 - 1] = 1;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x14
	ldr r1, =0x000013D4
	ldr r2, =ovl03_0217DC6A
	ldrh r1, [r0, r1]
	ldr r4, =0x000013E3
	str r0, [sp]
	mov r0, #1
_0215E15C:
	mov r3, r2
	sub r3, #8
	ldrh r5, [r3, #0]
	ldr r3, [sp]
	add r2, #8
	add r3, r3, r0
	add r0, r0, #1
	strb r5, [r3, r4]
	cmp r0, #0x1d
	blo _0215E15C
	mov r0, #0x80
	tst r0, r1
	bne _0215E200
	mov r0, #1
	str r0, [sp, #0x10]
	ldr r0, =ovl03_0217DC6A
	mov r7, #0
	str r0, [sp, #8]
_0215E180:
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, [sp, #0x10]
	mov r4, #0
	add r1, r1, r0
	ldr r0, =0x000013E3
	ldrb r6, [r1, r0]
	cmp r6, #0
	bls _0215E1BC
	ldr r5, [sp, #8]
_0215E198:
	sub r0, r5, #6
	ldrh r0, [r0, #0]
	mov r1, r7
	mov r2, r7
	bl MenuHelpers__CheckStageCleared
	cmp r0, #0
	bne _0215E1B4
	ldr r1, [sp]
	ldr r0, [sp, #0x10]
	add r1, r1, r0
	ldr r0, =0x000013E3
	strb r4, [r1, r0]
	b _0215E1BC
_0215E1B4:
	add r4, r4, #1
	add r5, r5, #2
	cmp r4, r6
	blo _0215E198
_0215E1BC:
	ldr r0, [sp, #8]
	add r0, #8
	str r0, [sp, #8]
	ldr r0, [sp, #0x10]
	add r0, r0, #1
	str r0, [sp, #0x10]
	cmp r0, #0x1d
	blo _0215E180
	ldr r1, =0x000013FD
	ldr r0, [sp]
	add r2, r0, r1
	add r1, r1, #3
	add r1, r0, r1
	cmp r2, r1
	beq _0215E1E4
	mov r0, #0
_0215E1DC:
	strb r0, [r2]
	add r2, r2, #1
	cmp r2, r1
	bne _0215E1DC
_0215E1E4:
	mov r0, #0x16
	bl MenuHelpers__GetStageIDForStageSelect
	mov r1, #0
	mov r2, r1
	bl MenuHelpers__CheckStageCleared
	cmp r0, #0
	bne _0215E25E
	ldr r1, =0x000013EC
	ldr r0, [sp]
	mov r2, #0
	strb r2, [r0, r1]
	b _0215E25E
_0215E200:
	mov r0, #1
	str r0, [sp, #4]
	ldr r0, =ovl03_0217DC6A
	mov r7, #0
	str r0, [sp, #0xc]
_0215E20A:
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, [sp, #4]
	mov r5, #0
	add r1, r1, r0
	ldr r0, =0x000013E3
	ldrb r6, [r1, r0]
	cmp r6, #0
	bls _0215E246
	ldr r4, [sp, #0xc]
_0215E222:
	sub r0, r4, #6
	ldrh r0, [r0, #0]
	mov r1, r7
	mov r2, #1
	bl MenuHelpers__CheckStageCleared
	cmp r0, #0
	bne _0215E23E
	ldr r1, [sp]
	ldr r0, [sp, #4]
	add r1, r1, r0
	ldr r0, =0x000013E3
	strb r5, [r1, r0]
	b _0215E246
_0215E23E:
	add r5, r5, #1
	add r4, r4, #2
	cmp r5, r6
	blo _0215E222
_0215E246:
	ldr r0, [sp, #0xc]
	add r0, #8
	str r0, [sp, #0xc]
	ldr r0, [sp, #4]
	add r0, r0, #1
	str r0, [sp, #4]
	cmp r0, #0x1d
	blo _0215E20A
	ldr r1, =0x000013EC
	ldr r0, [sp]
	mov r2, #0
	strb r2, [r0, r1]
_0215E25E:
	ldr r1, =0x000013E3
	mov r3, #0
	mov r2, #1
_0215E264:
	ldr r0, [sp]
	add r0, r0, r2
	ldrb r0, [r0, r1]
	add r2, r2, #1
	add r3, r3, r0
	cmp r2, #0x1d
	blo _0215E264
	cmp r3, #0
	bne _0215E27E
	ldr r1, =0x000013E5
	ldr r0, [sp]
	mov r2, #1
	strb r2, [r0, r1]
_0215E27E:
	add sp, #0x14
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The same stage.
NONMATCH_FUNC s32 StageSelectMenu__GetGameStage(s32 stage)
{
#ifdef NON_MATCHING
    return stage;
#else
    // clang-format off
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC u32 StageSelectMenu__GetScore(s32 stage)
{
#ifdef NON_MATCHING
    return SaveGame__GetStageScore(StageSelectMenu__stages[stage].saveStage);
#else
    // clang-format off
	lsl r1, r0, #1
	add r1, r0, r1
	ldr r0, =0x0217DBDA
	ldr r3, =SaveGame__GetStageScore
	ldrb r0, [r0, r1]
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC u32 StageSelectMenu__GetRankAnim(s32 stage)
{
#ifdef NON_MATCHING
    switch (SaveGame__GetStageRank(StageSelectMenu__stages[stage].saveStage))
    {
        case SAVE_STAGE_RANK_S:
            return ANI_RANK_S;

        case SAVE_STAGE_RANK_A:
            return ANI_RANK_A;

        case SAVE_STAGE_RANK_B:
            return ANI_RANK_B;

        case SAVE_STAGE_RANK_C:
            return ANI_RANK_C;
    }

    return ANI_RANK_C;
#else
    // clang-format off
	push {r3, lr}
	lsl r1, r0, #1
	add r1, r0, r1
	ldr r0, =0x0217DBDA
	ldrb r0, [r0, r1]
	bl SaveGame__GetStageRank
	cmp r0, #3
	bhi _0215E2EE
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0215E2D6:
	.hword _0215E2DE - _0215E2D6 - 2
	.hword _0215E2E2 - _0215E2D6 - 2
	.hword _0215E2E6 - _0215E2D6 - 2
	.hword _0215E2EA - _0215E2D6 - 2
_0215E2DE:
	mov r0, #3
	pop {r3, pc}
_0215E2E2:
	mov r0, #0
	pop {r3, pc}
_0215E2E6:
	mov r0, #1
	pop {r3, pc}
_0215E2EA:
	mov r0, #2
	pop {r3, pc}
_0215E2EE:
	mov r0, #2
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// One of the best times, rank from 0.
NONMATCH_FUNC u32 StageSelectMenu__GetRecord(s32 character, s32 stage, s32 rank)
{
#ifdef NON_MATCHING
    return SaveGame__GetTimeAttackRecord(&saveGame.timeAttack, character, StageSelectMenu__stages[stage].saveStage, (u8)(rank + 1));
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r4, r1
	mov r3, r2
	lsl r2, r4, #1
	add r4, r4, r2
	mov r5, r0
	ldr r2, =0x0217DBDA
	add r3, r3, #1
	lsl r1, r5, #0x18
	lsl r3, r3, #0x18
	ldrb r2, [r2, r4]
	ldr r0, =saveGame+0x00000898
	lsr r1, r1, #0x18
	lsr r3, r3, #0x18
	bl SaveGame__GetTimeAttackRecord
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenu__UpdateRankList(void)
{
#ifdef NON_MATCHING
    StageSelectMenu *work = GetMenu();

    if ((work->flags & STAGESELECTMENU_FLAG_TIME_ATTACK) != 0)
        SetRankListRecords(work);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r5, r0
	ldr r0, =0x000013D4
	ldr r6, =gameState
	ldrh r1, [r5, r0]
	mov r0, #0x80
	tst r0, r1
	beq _0215E368
	ldr r7, =0x000013E0
	mov r4, #0
_0215E340:
	ldr r0, [r6, #4]
	ldr r1, [r5, r7]
	mov r2, r4
	bl StageSelectMenu__GetRecord
	lsl r1, r4, #0x10
	mov r2, r0
	ldr r3, [r6, #4]
	add r0, r5, #4
	lsr r1, r1, #0x10
	bl TimeAttackRankList__SetRecord
	add r4, r4, #1
	cmp r4, #5
	blo _0215E340
	ldr r1, [r5, #0]
	add r0, r5, #4
	add r1, #8
	bl TimeAttackRankList__PrintRecords
_0215E368:
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets the engine's backgrounds, and fades in from what the screen has.
NONMATCH_FUNC void StageSelectMenu__Main(void)
{
#ifdef NON_MATCHING
    StageSelectMenu *work = GetMenu();

    if (work->useEngineB != GRAPHICS_ENGINE_B)
    {
        G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000, GX_BG_CHARBASE_0x04000);

        renderCoreGFXControlA.bgPosition[BACKGROUND_0].x = renderCoreGFXControlA.bgPosition[BACKGROUND_0].y = 0;
        renderCoreGFXControlA.bgPosition[BACKGROUND_1].x = renderCoreGFXControlA.bgPosition[BACKGROUND_1].y = 0;
        renderCoreGFXControlA.bgPosition[BACKGROUND_2].x = renderCoreGFXControlA.bgPosition[BACKGROUND_2].y = 0;

        G2_SetBG1Priority(0);
        G2_SetBG0Priority(1);
        G2_SetBG2Priority(2);
        GX_SetVisiblePlane(GX_PLANEMASK_BG3);
    }
    else
    {
        G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000, GX_BG_CHARBASE_0x04000);

        renderCoreGFXControlB.bgPosition[BACKGROUND_0].x = renderCoreGFXControlB.bgPosition[BACKGROUND_0].y = 0;
        renderCoreGFXControlB.bgPosition[BACKGROUND_1].x = renderCoreGFXControlB.bgPosition[BACKGROUND_1].y = 0;
        renderCoreGFXControlB.bgPosition[BACKGROUND_2].x = renderCoreGFXControlB.bgPosition[BACKGROUND_2].y = 0;

        G2S_SetBG1Priority(0);
        G2S_SetBG0Priority(1);
        G2S_SetBG2Priority(2);
        GXS_SetVisiblePlane(GX_PLANEMASK_BG3);
    }

    RenderCoreGFXControl *gfxControl, *otherControl;
    DrawFadeTaskFlags fadeFlags;
    if (work->useEngineB != GRAPHICS_ENGINE_B)
    {
        gfxControl   = &renderCoreGFXControlA;
        otherControl = &renderCoreGFXControlB;
        fadeFlags    = DRAW_FADE_TASK_FLAG_ENGINEA_ONLY;
    }
    else
    {
        gfxControl   = &renderCoreGFXControlB;
        otherControl = &renderCoreGFXControlA;
        fadeFlags    = DRAW_FADE_TASK_FLAG_ENGINEB_ONLY;
    }

    if (otherControl->brightness != RENDERCORE_BRIGHTNESS_DEFAULT)
        fadeFlags = DRAW_FADE_TASK_FLAG_NONE;

    if ((work->flags & STAGESELECTMENU_FLAG_FADE_IN) != 0 && gfxControl->brightness != RENDERCORE_BRIGHTNESS_DEFAULT)
    {
        if (gfxControl->brightness < RENDERCORE_BRIGHTNESS_DEFAULT)
            fadeFlags |= DRAW_FADE_TASK_FLAG_FADE_TO_BLACK;
        else
            fadeFlags |= DRAW_FADE_TASK_FLAG_FADE_TO_BLACK | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS;

        CreateDrawFadeTask(fadeFlags, FLOAT_TO_FX32(1.0));
    }
    else
    {
        gfxControl->brightness   = RENDERCORE_BRIGHTNESS_DEFAULT;
        otherControl->brightness = RENDERCORE_BRIGHTNESS_DEFAULT;
    }

    SetCurrentTaskMainEvent(StageSelectMenu__Main_InitBackground);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r3, r0
	ldr r0, =0x000013D0
	ldr r0, [r3, r0]
	cmp r0, #1
	beq _0215E3E2
	ldr r0, =0x0400000C
	mov r1, #0x43
	ldrh r2, [r0, #0]
	mov r4, #0
	and r2, r1
	ldr r1, =0x00008604
	orr r2, r1
	strh r2, [r0]
	ldr r2, =renderCoreGFXControlA
	strh r4, [r2, #0xa]
	ldrh r4, [r2, #0xa]
	strh r4, [r2, #8]
	strh r4, [r2, #6]
	strh r4, [r2, #4]
	strh r4, [r2, #2]
	strh r4, [r2]
	sub r2, r0, #2
	ldrh r5, [r2, #0]
	mov r4, #3
	bic r5, r4
	strh r5, [r2]
	sub r5, r0, #4
	ldrh r6, [r5, #0]
	mov r2, #1
	bic r6, r4
	orr r2, r6
	strh r2, [r5]
	ldrh r5, [r0, #0]
	mov r2, #2
	bic r5, r4
	mov r4, r5
	orr r4, r2
	strh r4, [r0]
	lsl r4, r1, #0x18
	ldr r1, [r4, #0]
	ldr r0, =0xFFFFE0FF
	and r1, r0
	lsl r0, r2, #0xa
	orr r0, r1
	str r0, [r4]
	b _0215E432
_0215E3E2:
	ldr r0, =0x0400100C
	mov r1, #0x43
	ldrh r2, [r0, #0]
	and r2, r1
	ldr r1, =0x00008604
	orr r1, r2
	strh r1, [r0]
	ldr r1, =renderCoreGFXControlB
	mov r2, #0
	strh r2, [r1, #0xa]
	ldrh r2, [r1, #0xa]
	strh r2, [r1, #8]
	strh r2, [r1, #6]
	strh r2, [r1, #4]
	strh r2, [r1, #2]
	strh r2, [r1]
	sub r1, r0, #2
	ldrh r4, [r1, #0]
	mov r2, #3
	bic r4, r2
	strh r4, [r1]
	sub r4, r0, #4
	ldrh r5, [r4, #0]
	mov r1, #1
	bic r5, r2
	orr r1, r5
	strh r1, [r4]
	ldrh r4, [r0, #0]
	mov r1, #2
	bic r4, r2
	mov r2, r4
	orr r2, r1
	strh r2, [r0]
	sub r0, #0xc
	ldr r4, [r0, #0]
	ldr r2, =0xFFFFE0FF
	lsl r1, r1, #0xa
	and r2, r4
	orr r1, r2
	str r1, [r0]
_0215E432:
	ldr r0, =0x000013D0
	ldr r0, [r3, r0]
	cmp r0, #1
	beq _0215E442
	ldr r0, =renderCoreGFXControlA
	ldr r1, =renderCoreGFXControlB
	mov r2, #1
	b _0215E448
_0215E442:
	ldr r0, =renderCoreGFXControlB
	ldr r1, =renderCoreGFXControlA
	mov r2, #2
_0215E448:
	mov r4, #0x58
	ldrsh r4, [r1, r4]
	lsl r2, r2, #8
	cmp r4, #0
	beq _0215E454
	mov r2, #0
_0215E454:
	ldr r4, =0x000013D4
	ldrh r4, [r3, r4]
	mov r3, #1
	tst r3, r4
	beq _0215E47E
	mov r3, #0x58
	ldrsh r3, [r0, r3]
	cmp r3, #0
	beq _0215E47E
	bge _0215E46C
	mov r0, #2
	b _0215E46E
_0215E46C:
	mov r0, #3
_0215E46E:
	orr r0, r2
	lsl r0, r0, #0x10
	mov r1, #1
	lsr r0, r0, #0x10
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	b _0215E488
_0215E47E:
	mov r2, #0
	add r0, #0x58
	strh r2, [r0]
	add r1, #0x58
	strh r2, [r1]
_0215E488:
	ldr r0, =StageSelectMenu__Main_InitBackground
	bl SetCurrentTaskMainEvent
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenu__Main_InitBackground(void)
{
#ifdef NON_MATCHING
    StageSelectMenu *work = GetMenu();

    work->scroll.x = 0;
    work->timer    = 1;
    work->scroll.y = TweenValue(HW_LCD_HEIGHT, 0, FX32_FROM_WHOLE(work->timer) / SLIDE_DURATION, CURVE_IN);

    TouchField__Init(&work->touchField);
    work->touchField.mode           = TOUCHFIELD_MODE_0;
    work->touchField.delayDuration1 = 0;
    work->touchField.rectSize2      = 0;

    Background background;
    void *file = ReadFileFromBundle(aBbDmasBb, (work->flags & STAGESELECTMENU_FLAG_TIME_ATTACK) != 0 ? DMAS_FILE_BACKGROUND_TIME_ATTACK : DMAS_FILE_BACKGROUND,
                                    BINARYBUNDLE_AUTO_ALLOC_HEAD);
    InitBackground(&background, file, BACKGROUND_FLAG_LOAD_ALL, work->useEngineB, BACKGROUND_2, BG_DISPLAY_FULL_WIDTH, BG_DISPLAY_SINGLE_HEIGHT);
    DrawBackground(&background);
    HeapFree(HEAP_USER, file);

    VRAMSystem__GFXControl[work->useEngineB]->bgPosition[BACKGROUND_2].x = -work->scroll.x;
    VRAMSystem__GFXControl[work->useEngineB]->bgPosition[BACKGROUND_2].y = -work->scroll.y;

    // Nothing in the 32 x 32 tiles below it
    BOOL useEngineB = work->useEngineB;
    s32 mappingsMode;
    u16 screenBaseA, screenBaseBlock;
    GetVRAMTileConfig(useEngineB, BACKGROUND_2, &mappingsMode, &screenBaseA, &screenBaseBlock);
    MI_CpuClear32((u8 *)VRAMSystem__VRAM_BG[useEngineB] + 0x10000 * screenBaseA + 0x800 * screenBaseBlock + sizeof(GXScrText32x32), sizeof(GXScrText32x32));

    SetCurrentTaskMainEvent(StageSelectMenu__Main_InitStageSprites);
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0x5c
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =0x000005C4
	mov r1, #0
	strh r1, [r4, r0]
	ldr r2, =0x000013D8
	mov r3, #1
	str r3, [r4, r2]
	ldr r2, [r4, r2]
	mov r0, #0xc0
	lsl r5, r2, #0xc
	asr r2, r5, #3
	lsr r2, r2, #0x1c
	add r2, r5, r2
	lsl r2, r2, #0xc
	asr r2, r2, #0x10
	lsl r3, r3, #0xc
	bl TweenValue
	ldr r1, =0x000005C6
	strh r0, [r4, r1]
	ldr r0, =0x00000F8C
	add r0, r4, r0
	bl TouchField__Init
	ldr r0, =0x00000F98
	mov r2, #0
	str r2, [r4, r0]
	add r1, r0, #4
	strb r2, [r4, r1]
	add r0, r0, #6
	strb r2, [r4, r0]
	ldr r0, =0x000013D4
	ldrh r1, [r4, r0]
	mov r0, #0x80
	tst r0, r1
	beq _0215E510
	mov r1, #2
	b _0215E512
_0215E510:
	mov r1, #1
_0215E512:
	lsl r1, r1, #0x10
	ldr r0, =aBbDmasBb
	lsr r1, r1, #0x10
	mov r2, #0
	bl ReadFileFromBundle
	mov r5, r0
	mov r0, #2
	str r0, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	mov r0, #0x18
	str r0, [sp, #8]
	ldr r3, =0x000013D0
	add r0, sp, #0x14
	ldr r3, [r4, r3]
	mov r1, r5
	mov r2, #0x38
	bl InitBackground
	add r0, sp, #0x14
	bl DrawBackground
	mov r0, r5
	bl _FreeHEAP_USER
	ldr r2, =0x000005C4
	ldr r3, =0x000013D0
	ldrsh r0, [r4, r2]
	neg r1, r0
	ldr r0, [r4, r3]
	lsl r5, r0, #2
	ldr r0, =VRAMSystem__GFXControl
	ldr r5, [r0, r5]
	strh r1, [r5, #8]
	add r1, r2, #2
	ldrsh r1, [r4, r1]
	neg r2, r1
	ldr r1, [r4, r3]
	lsl r1, r1, #2
	ldr r0, [r0, r1]
	mov r1, #2
	strh r2, [r0, #0xa]
	ldr r4, [r4, r3]
	add r0, sp, #0xc
	add r0, #2
	str r0, [sp]
	mov r0, r4
	add r2, sp, #0x10
	add r3, sp, #0xc
	bl GetVRAMTileConfig
	ldr r1, =VRAMSystem__VRAM_BG
	lsl r2, r4, #2
	ldr r1, [r1, r2]
	add r2, sp, #0xc
	ldrh r3, [r2, #0]
	ldrh r2, [r2, #2]
	mov r0, #0
	lsl r3, r3, #0x10
	lsl r2, r2, #0xb
	add r2, r3, r2
	add r1, r1, r2
	mov r2, #2
	lsl r2, r2, #0xa
	add r1, r1, r2
	bl MIi_CpuClear32
	ldr r0, =StageSelectMenu__Main_InitStageSprites
	bl SetCurrentTaskMainEvent
	add sp, #0x5c
	pop {r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// What is seen of the zone: its picture, its name, its title and its number.
NONMATCH_FUNC void StageSelectMenu__Main_InitStageSprites(void)
{
#ifdef NON_MATCHING
    StageSelectMenu *work         = GetMenu();
    StageSelectMenuAssets *assets = work->assets;
    u32 zone                      = StageSelectMenu__GetZone(work->stage);
    void *file                    = assets->sprMenu;
    AnimatorSprite *animator;
    u16 anim;
    u32 size;

    animator = &work->sprites[SPRITE_ZONE_PICTURE];
    size     = StageSelectMenu__GetSpriteSizeFromAnims(file, work->useEngineB, ANI_ZONE_PICTURE_1, ANI_ZONE_PICTURE_1 + 1, ANI_ZONE_PICTURE_1 + 2, ANI_ZONE_PICTURE_1 + 3,
                                                       ANI_ZONE_PICTURE_1 + 4, ANI_ZONE_PICTURE_1 + 5, ANI_ZONE_PICTURE_1 + 6, ANI_ZONE_PICTURE_1 + 7, SPRITE_SIZE_LIST_END);
    InitSprite(work, animator, file, StageSelectMenu__zoneAnims[zone - 1].picture, ANIMATOR_FLAG_NONE, size, PALETTE_ROW_0, SPRITE_ORDER_1);
    animator->spriteType = GX_OAM_MODE_XLU;
    animator->pos.x      = (work->flags & STAGESELECTMENU_FLAG_TIME_ATTACK) != 0 ? PICTURE_X_TIME_ATTACK : 0;
    animator->pos.y      = 0;
    AnimatorSprite__ProcessAnimationFast(animator);

    animator = &work->sprites[SPRITE_ZONE_NAME];
    size     = StageSelectMenu__GetSpriteSizeFromAnims(file, work->useEngineB, ANI_ZONE_NAME_1, ANI_ZONE_NAME_1 + 1, ANI_ZONE_NAME_1 + 2, ANI_ZONE_NAME_1 + 3, ANI_ZONE_NAME_1 + 4,
                                                       ANI_ZONE_NAME_1 + 5, ANI_ZONE_NAME_1 + 6, ANI_ZONE_NAME_FINAL_BOSS, SPRITE_SIZE_LIST_END);
    InitSprite(work, animator, file, StageSelectMenu__zoneAnims[zone - 1].name, ANIMATOR_FLAG_NONE, size, PALETTE_ROW_6, SPRITE_ORDER_0);
    animator->spriteType = GX_OAM_MODE_XLU;
    animator->pos.x      = ZONE_NAME_X;
    animator->pos.y      = ZONE_NAME_HIDDEN_Y;
    StageSelectMover__Create(&animator->pos, CURVE_IN, MOVE_SPEED, ZONE_NAME_IN_DELAY, ZONE_NAME_X, ZONE_NAME_HIDDEN_Y, ZONE_NAME_X, ZONE_NAME_Y, PRIORITY_MOVER, TASK_GROUP(0));
    AnimatorSprite__ProcessAnimationFast(animator);

    animator = &work->sprites[SPRITE_ZONE_FRAME];
    size     = SpriteUnknown__GetSpriteSizeFromAnim(file, work->useEngineB, ANI_ZONE_FRAME);
    InitSprite(work, animator, file, ANI_ZONE_FRAME, ANIMATOR_FLAG_NONE, size, PALETTE_ROW_6, SPRITE_ORDER_0);
    animator->spriteType = GX_OAM_MODE_XLU;
    animator->pos.x      = ZONE_FRAME_X;
    animator->pos.y      = ZONE_FRAME_HIDDEN_Y;
    StageSelectMover__Create(&animator->pos, CURVE_IN, MOVE_SPEED, ZONE_NAME_IN_DELAY, ZONE_FRAME_X, ZONE_FRAME_HIDDEN_Y, ZONE_FRAME_X, ZONE_FRAME_Y, PRIORITY_MOVER, TASK_GROUP(0));
    AnimatorSprite__ProcessAnimationFast(animator);

    animator = &work->sprites[SPRITE_ACT_LINK];
    size     = SpriteUnknown__GetSpriteSizeFromAnim(file, work->useEngineB, ANI_ACT_LINK);
    InitSprite(work, animator, file, ANI_ACT_LINK, ANIMATOR_FLAG_NONE, size, PALETTE_ROW_10, SPRITE_ORDER_0);
    AnimatorSprite__ProcessAnimationFast(animator);

    animator = &work->sprites[SPRITE_SCORE_LINE];
    size     = SpriteUnknown__GetSpriteSizeFromAnim(file, work->useEngineB, ANI_SCORE_LINE);
    InitSprite(work, animator, file, ANI_SCORE_LINE, ANIMATOR_FLAG_NONE, size, PALETTE_ROW_10, SPRITE_ORDER_0);
    AnimatorSprite__ProcessAnimationFast(animator);

    animator = &work->sprites[SPRITE_ZONE_NUMBER];
    anim     = ANI_ZONE_NUMBER + zone;
    if ((work->flags & STAGESELECTMENU_FLAG_TIME_ATTACK) != 0)
        anim = ANI_ZONE_NUMBER + 1;
    size = StageSelectMenu__GetSpriteSizeFromAnims(file, work->useEngineB, ANI_ZONE_NUMBER + 1, ANI_ZONE_NUMBER + ZONE_HIDDEN_ISLAND_1, SPRITE_SIZE_LIST_END);
    InitSprite(work, animator, file, anim, ANIMATOR_FLAG_NONE, size, PALETTE_ROW_11, SPRITE_ORDER_0);
    animator->spriteType = GX_OAM_MODE_XLU;
    animator->pos.x      = 0;
    animator->pos.y      = 0;
    AnimatorSprite__ProcessAnimationFast(animator);
    if ((work->flags & STAGESELECTMENU_FLAG_TIME_ATTACK) != 0)
        animator->flags |= ANIMATOR_FLAG_DISABLE_DRAW;

    animator = &work->sprites[SPRITE_ZONE_TITLE];
    anim     = zone < ZONE_HIDDEN_ISLAND_1 || zone == ZONE_HIDDEN_ISLAND_4 ? ANI_ZONE_TITLE : ANI_ZONE_TITLE_EXTRA;
    size     = StageSelectMenu__GetSpriteSizeFromAnims(file, work->useEngineB, ANI_ZONE_TITLE, ANI_ZONE_TITLE_EXTRA, SPRITE_SIZE_LIST_END);
    InitSprite(work, animator, file, anim, ANIMATOR_FLAG_NONE, size, PALETTE_ROW_12, SPRITE_ORDER_0);
    animator->spriteType = GX_OAM_MODE_XLU;
    animator->pos.x      = 0;
    animator->pos.y      = 0;
    AnimatorSprite__ProcessAnimationFast(animator);
    if ((work->flags & STAGESELECTMENU_FLAG_TIME_ATTACK) != 0)
        animator->flags |= ANIMATOR_FLAG_DISABLE_DRAW;

    SetCurrentTaskMainEvent(StageSelectMenu__Main_InitListSprites);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x20
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r5, r0
	ldr r0, =0x000013E0
	ldr r4, [r5, #0]
	ldr r0, [r5, r0]
	bl StageSelectMenu__GetZone
	str r0, [sp, #0x1c]
	mov r0, #0x69
	lsl r0, r0, #4
	add r6, r5, r0
	ldr r0, [sp, #0x1c]
	ldr r4, [r4, #0]
	lsl r7, r0, #1
	mov r0, #0x16
	str r0, [sp]
	mov r0, #0x17
	str r0, [sp, #4]
	mov r0, #0x18
	str r0, [sp, #8]
	mov r0, #0x19
	str r0, [sp, #0xc]
	mov r0, #0x1a
	str r0, [sp, #0x10]
	mov r0, #0x1b
	str r0, [sp, #0x14]
	sub r0, #0x1c
	str r0, [sp, #0x18]
	ldr r1, =0x000013D0
	mov r0, r4
	ldr r1, [r5, r1]
	mov r2, #0x14
	mov r3, #0x15
	bl StageSelectMenu__GetSpriteSizeFromAnims
	ldr r1, =0x000013D0
	ldr r2, =0x0217DB9F
	ldr r1, [r5, r1]
	ldrb r2, [r2, r7]
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #0
	str r0, [sp, #8]
	str r0, [sp, #0xc]
	mov r3, #1
	str r3, [sp, #0x10]
	mov r0, r6
	mov r1, r4
	lsl r3, r3, #0xb
	bl SpriteUnknown__InitAnimator
	mov r0, #1
	str r0, [r6, #0x58]
	ldr r0, =0x000013D4
	ldrh r1, [r5, r0]
	mov r0, #0x80
	tst r0, r1
	bne _0215E656
	mov r1, #0
	b _0215E658
_0215E656:
	mov r1, #0x18
_0215E658:
	ldr r0, =0x00000698
	strh r1, [r5, r0]
	mov r1, #0
	ldr r0, =0x0000069A
	mov r2, r1
	strh r1, [r5, r0]
	mov r0, r6
	bl AnimatorSprite__ProcessAnimation
	ldr r0, =0x000005C8
	ldr r1, =0x000013D0
	add r6, r5, r0
	mov r0, #0x28
	str r0, [sp]
	mov r0, #0x29
	str r0, [sp, #4]
	mov r0, #0x2a
	str r0, [sp, #8]
	mov r0, #0x2b
	str r0, [sp, #0xc]
	mov r0, #0x2c
	str r0, [sp, #0x10]
	mov r0, #0x2e
	str r0, [sp, #0x14]
	sub r0, #0x2f
	str r0, [sp, #0x18]
	ldr r1, [r5, r1]
	mov r0, r4
	mov r2, #0x26
	mov r3, #0x27
	bl StageSelectMenu__GetSpriteSizeFromAnims
	ldr r1, =0x000013D0
	ldr r2, =0x0217DB9E
	ldr r1, [r5, r1]
	mov r3, #2
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #6
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	ldrb r2, [r2, r7]
	mov r0, r6
	mov r1, r4
	lsl r3, r3, #0xa
	bl SpriteUnknown__InitAnimator
	mov r1, #1
	mov r2, #0x28
	str r1, [r6, #0x58]
	mov r0, r2
	strh r2, [r6, #8]
	sub r0, #0x41
	strh r0, [r6, #0xa]
	str r2, [sp]
	str r0, [sp, #4]
	str r2, [sp, #8]
	mov r2, #9
	str r2, [sp, #0xc]
	ldr r0, =0x00003042
	lsl r1, r1, #0xc
	str r0, [sp, #0x10]
	mov r0, #0
	str r0, [sp, #0x14]
	mov r0, r6
	add r0, #8
	add r2, #0xf7
	mov r3, #8
	bl StageSelectMover__Create
	mov r1, #0
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, =0x000013D0
	ldr r0, =0x0000062C
	ldr r1, [r5, r1]
	add r6, r5, r0
	mov r0, r4
	mov r2, #0x2d
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r1, =0x000013D0
	mov r3, #2
	ldr r1, [r5, r1]
	mov r2, #0x2d
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #6
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, r6
	mov r1, r4
	lsl r3, r3, #0xa
	bl SpriteUnknown__InitAnimator
	mov r0, #1
	mov r1, #0x20
	str r0, [r6, #0x58]
	mov r0, r1
	strh r1, [r6, #8]
	sub r0, #0x3e
	strh r0, [r6, #0xa]
	str r1, [sp]
	str r0, [sp, #4]
	str r1, [sp, #8]
	mov r2, #4
	ldr r0, =0x00003042
	str r2, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #0
	str r0, [sp, #0x14]
	mov r0, r6
	lsl r1, r2, #0xa
	add r0, #8
	add r2, #0xfc
	mov r3, #8
	bl StageSelectMover__Create
	mov r1, #0
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, =0x000013D0
	mov r0, r4
	ldr r1, [r5, r1]
	mov r2, #0x13
	ldr r6, =0x000008E8
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r1, =0x000013D0
	mov r3, r6
	ldr r1, [r5, r1]
	mov r2, #0x13
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #0xa
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	add r0, r5, r6
	mov r1, r4
	sub r3, #0xe8
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	add r0, r5, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, =0x000013D0
	mov r0, r4
	ldr r1, [r5, r1]
	mov r2, #0x12
	add r6, #0x64
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r1, =0x000013D0
	mov r3, #2
	ldr r1, [r5, r1]
	mov r2, #0x12
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #0xa
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	add r0, r5, r6
	mov r1, r4
	lsl r3, r3, #0xa
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	add r0, r5, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x82
	lsl r0, r0, #4
	add r6, r5, r0
	ldr r0, [sp, #0x1c]
	add r0, #0x60
	lsl r0, r0, #0x10
	lsr r7, r0, #0x10
	ldr r0, =0x000013D4
	ldrh r1, [r5, r0]
	mov r0, #0x80
	tst r0, r1
	beq _0215E7E4
	mov r7, #0x61
_0215E7E4:
	mov r0, #0
	mvn r0, r0
	str r0, [sp]
	ldr r1, =0x000013D0
	mov r0, r4
	ldr r1, [r5, r1]
	mov r2, #0x61
	mov r3, #0x6a
	bl StageSelectMenu__GetSpriteSizeFromAnims
	ldr r1, =0x000013D0
	mov r3, #2
	ldr r1, [r5, r1]
	mov r2, r7
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #0xb
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, r6
	mov r1, r4
	lsl r3, r3, #0xa
	bl SpriteUnknown__InitAnimator
	mov r0, #1
	str r0, [r6, #0x58]
	mov r1, #0
	strh r1, [r6, #8]
	mov r0, r6
	mov r2, r1
	strh r1, [r6, #0xa]
	bl AnimatorSprite__ProcessAnimation
	ldr r0, =0x000013D4
	ldrh r1, [r5, r0]
	mov r0, #0x80
	tst r0, r1
	beq _0215E83C
	ldr r1, [r6, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r6, #0x3c]
_0215E83C:
	ldr r0, =0x00000884
	add r6, r5, r0
	ldr r0, [sp, #0x1c]
	cmp r0, #0xa
	blo _0215E84A
	cmp r0, #0xd
	bne _0215E84E
_0215E84A:
	mov r7, #0x5f
	b _0215E850
_0215E84E:
	mov r7, #0x60
_0215E850:
	mov r0, #0
	mvn r0, r0
	str r0, [sp]
	ldr r1, =0x000013D0
	mov r0, r4
	ldr r1, [r5, r1]
	mov r2, #0x5f
	mov r3, #0x60
	bl StageSelectMenu__GetSpriteSizeFromAnims
	ldr r1, =0x000013D0
	mov r3, #2
	ldr r1, [r5, r1]
	mov r2, r7
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, r6
	mov r1, r4
	lsl r3, r3, #0xa
	bl SpriteUnknown__InitAnimator
	mov r0, #1
	str r0, [r6, #0x58]
	mov r1, #0
	strh r1, [r6, #8]
	mov r0, r6
	mov r2, r1
	strh r1, [r6, #0xa]
	bl AnimatorSprite__ProcessAnimation
	ldr r0, =0x000013D4
	ldrh r1, [r5, r0]
	mov r0, #0x80
	tst r0, r1
	beq _0215E8A8
	ldr r1, [r6, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r6, #0x3c]
_0215E8A8:
	ldr r0, =StageSelectMenu__Main_InitListSprites
	bl SetCurrentTaskMainEvent
	add sp, #0x20
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The size of the largest of some animations, which end with SPRITE_SIZE_LIST_END.
NONMATCH_FUNC u32 StageSelectMenu__GetSpriteSizeFromAnims(void *file, BOOL useEngineB, ...)
{
#ifdef NON_MATCHING
    va_list anims;
    va_start(anims, useEngineB);

    // They are one after another in the stack, as the list it takes
    u32 size = SpriteUnknown__GetSpriteSizeFromAnimList(file, useEngineB, *(u32 **)&anims);

    va_end(anims);

    return size;
#else
    // clang-format off
	push {r0, r1, r2, r3}
	push {r3, lr}
	add r3, sp, #0xc
	mov r2, #3
	bic r3, r2
	ldr r1, [sp, #0xc]
	add r2, r3, #4
	bl SpriteUnknown__GetSpriteSizeFromAnimList
	pop {r3}
	pop {r3}
	add sp, #0x10
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The acts, the arrows and the button to go back, with what each act has of its own.
NONMATCH_FUNC void StageSelectMenu__Main_InitListSprites(void)
{
#ifdef NON_MATCHING
    StageSelectMenu *work         = GetMenu();
    StageSelectMenuAssets *assets = work->assets;
    u32 zone                      = StageSelectMenu__GetZone(work->stage);
    s16 actX                      = (work->flags & STAGESELECTMENU_FLAG_TIME_ATTACK) != 0 ? ACT_X_TIME_ATTACK : ACT_X;
    void *file                    = assets->sprMenu;
    AnimatorSprite *animator;
    u32 size;

    animator = &work->sprites[SPRITE_LIST_FRAME];
    size     = SpriteUnknown__GetSpriteSizeFromAnim(file, work->useEngineB, ANI_LIST_FRAME);
    InitSprite(work, animator, file, ANI_LIST_FRAME, ANIMATOR_FLAG_NONE, size, PALETTE_ROW_5, SPRITE_ORDER_0);
    animator->pos.x = 0;
    animator->pos.y = 0;
    if ((work->flags & STAGESELECTMENU_FLAG_TIME_ATTACK) != 0)
        animator->flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    AnimatorSprite__ProcessAnimationFast(animator);

    animator = &work->sprites[SPRITE_ACT_CURSOR];
    size     = SpriteUnknown__GetSpriteSizeFromAnim(file, work->useEngineB, ANI_LIST_FRAME); // the frame's size, not its own
    InitSprite(work, animator, file, ANI_ACT_CURSOR, ANIMATOR_FLAG_DISABLE_LOOPING, size, PALETTE_ROW_2, SPRITE_ORDER_0);
    animator->pos.x = actX + ACT_CURSOR_X;
    animator->flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    AnimatorSprite__ProcessAnimationFast(animator);

    for (u32 anim = ANI_DIGIT_0; anim <= ANI_DIGIT_9; anim++)
    {
        animator = &work->aniDigits[anim - ANI_DIGIT_0];
        size     = SpriteUnknown__GetSpriteSizeFromAnim(file, work->useEngineB, anim);
        InitSprite(work, animator, file, anim, ANIMATOR_FLAG_NONE, size, PALETTE_ROW_5, SPRITE_ORDER_0);
        AnimatorSprite__ProcessAnimationFast(animator);
    }

    for (u32 anim = ANI_RANK_A; anim <= ANI_RANK_S; anim++)
    {
        animator = &work->aniRanks[anim];
        size     = SpriteUnknown__GetSpriteSizeFromAnim(file, work->useEngineB, anim);
        InitSprite(work, animator, file, anim, ANIMATOR_FLAG_DISABLE_LOOPING, size, PALETTE_ROW_1, SPRITE_ORDER_1);
        AnimatorSprite__ProcessAnimationFast(animator);
    }

    animator = &work->aniRanks[ANI_RANK_S_SHINE];
    size     = SpriteUnknown__GetSpriteSizeFromAnim(file, work->useEngineB, ANI_RANK_S_SHINE);
    InitSprite(work, animator, file, ANI_RANK_S_SHINE, ANIMATOR_FLAG_DISABLE_LOOPING, size, PALETTE_ROW_1, SPRITE_ORDER_0);
    AnimatorSprite__ProcessAnimationFast(animator);

    for (u32 i = BUTTON_LEFT; i <= BUTTON_RIGHT; i++)
    {
        StageSelectMenuButton *button = &work->buttons[i];
        AnimatorFlags flags           = i == BUTTON_LEFT ? ANIMATOR_FLAG_DISABLE_LOOPING : ANIMATOR_FLAG_DISABLE_LOOPING | ANIMATOR_FLAG_FLIP_X;

        animator = &button->animator;
        size     = SpriteUnknown__GetSpriteSizeFromAnim(file, work->useEngineB, ANI_ARROW);
        InitSprite(work, animator, file, ANI_ARROW, flags, size, PALETTE_ROW_5, SPRITE_ORDER_1);
        if (i == BUTTON_LEFT)
        {
            animator->pos.x = LEFT_ARROW_HIDDEN_X;
            animator->pos.y = ARROW_Y;
            StageSelectMover__Create(&animator->pos, CURVE_IN, MOVE_SPEED, ARROW_IN_DELAY, LEFT_ARROW_HIDDEN_X, ARROW_Y, LEFT_ARROW_X, ARROW_Y, PRIORITY_MOVER, TASK_GROUP(0));
        }
        else
        {
            animator->pos.x = RIGHT_ARROW_HIDDEN_X;
            animator->pos.y = ARROW_Y;
            StageSelectMover__Create(&animator->pos, CURVE_IN, MOVE_SPEED, ARROW_IN_DELAY, RIGHT_ARROW_HIDDEN_X, ARROW_Y, RIGHT_ARROW_X, ARROW_Y, PRIORITY_MOVER, TASK_GROUP(0));
        }
        AnimatorSprite__ProcessAnimationFast(animator);

        StageSelectMenu__InitButton(button, 0, TOUCHRECT_FLAG_KEEP_BOX, NULL, StageSelectMenu__TouchCallback_Arrow, i == BUTTON_LEFT ? (void *)-1 : (void *)1);
        TouchField__AddArea(&work->touchField, &button->touchArea, 0x100);
    }

    for (u32 i = BUTTON_ACT_1; i <= BUTTON_ACT_3; i++)
    {
        StageSelectMenuButton *button        = &work->buttons[i];
        const StageSelectMenuActAnims *anims = &StageSelectMenu__actButtonAnims[i - BUTTON_ACT_1];
        u32 act                              = i - BUTTON_BEFORE_ACTS;

        animator = &button->animator;
        size     = StageSelectMenu__GetSpriteSizeFromAnims(file, work->useEngineB, anims->idle, anims->selected, anims->chosen, SPRITE_SIZE_LIST_END);
        InitSprite(work, animator, file, anims->idle, ANIMATOR_FLAG_DISABLE_LOOPING, size, PALETTE_ROW_1 + act, SPRITE_ORDER_0);

        StageSelectMenu__InitButton(button, 0, 0, StageSelectMenu__OnActChosen, StageSelectMenu__TouchCallback_Act, (void *)act);
        if (i == BUTTON_ACT_1)
            StageSelectMenu__SetFirstActAnims(work, zone);
        else
            StageSelectMenu__SetButtonAnims(button, anims->idle, anims->selected, anims->chosen);
        AnimatorSprite__ProcessAnimationFast(animator);
        TouchField__AddArea(&work->touchField, &button->touchArea, 0x100);

        button->enabled = FALSE; // StageSelectMenu__SetStage changes its animations
    }

    animator = &work->sprites[SPRITE_ACT_FRAME];
    size     = SpriteUnknown__GetSpriteSizeFromAnim(file, work->useEngineB, ANI_ACT_FRAME);
    InitSprite(work, animator, file, ANI_ACT_FRAME, ANIMATOR_FLAG_DISABLE_LOOPING, size, PALETTE_ROW_2, SPRITE_ORDER_1);
    animator->pos.x = actX;
    AnimatorSprite__ProcessAnimationFast(animator);

    StageSelectMenuButton *backButton = &work->buttons[BUTTON_BACK];
    file                              = assets->sprBackButton;
    animator                          = &backButton->animator;
    size                              = SpriteUnknown__GetSpriteSize(file, work->useEngineB);
    InitSprite(work, animator, file, BACKBUTTON_ANI_IDLE, ANIMATOR_FLAG_NONE, size, PALETTE_ROW_8, SPRITE_ORDER_0);
    animator->flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    animator->pos.x = BACK_BUTTON_X;
    animator->pos.y = BACK_BUTTON_Y;
    StageSelectMover__Create(&animator->pos, CURVE_IN, MOVE_SPEED, BACK_BUTTON_IN_DELAY, BACK_BUTTON_X, BACK_BUTTON_Y, BACK_BUTTON_X, BACK_BUTTON_Y, PRIORITY_MOVER, TASK_GROUP(0));
    AnimatorSprite__ProcessAnimationFast(animator);
    StageSelectMenu__InitButton(backButton, 0, 0, StageSelectMenu__OnBackChosen, NULL, NULL);
    StageSelectMenu__SetButtonAnims(backButton, BACKBUTTON_ANI_IDLE, BACKBUTTON_ANI_HELD, BACKBUTTON_ANI_HELD);
    TouchField__AddArea(&work->touchField, &backButton->touchArea, 0x100);

    StageSelectMenuPicture__Create(work->useEngineB);
    StageSelectMenu__SetStage(KEEP_STAGE, TRUE);

    SetCurrentTaskMainEvent(StageSelectMenu__Main_InitRankList);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x48
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, [r4, #0]
	str r0, [sp, #0x3c]
	ldr r0, =0x000013E0
	ldr r0, [r4, r0]
	bl StageSelectMenu__GetZone
	str r0, [sp, #0x38]
	ldr r0, =0x000013D4
	ldrh r1, [r4, r0]
	mov r0, #0x80
	tst r0, r1
	beq _0215E932
	mov r0, #0x93
	b _0215E934
_0215E932:
	mov r0, #0x6b
_0215E934:
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	str r0, [sp, #0x1c]
	ldr r0, [sp, #0x3c]
	ldr r1, =0x000013D0
	ldr r6, [r0, #0]
	ldr r0, =0x000006F4
	ldr r1, [r4, r1]
	add r5, r4, r0
	mov r0, r6
	mov r2, #5
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r1, =0x000013D0
	mov r3, #2
	ldr r1, [r4, r1]
	mov r2, #5
	str r1, [sp]
	str r0, [sp, #4]
	str r2, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, r5
	mov r1, r6
	lsl r3, r3, #0xa
	bl SpriteUnknown__InitAnimator
	mov r0, #0
	strh r0, [r5, #8]
	strh r0, [r5, #0xa]
	ldr r0, =0x000013D4
	ldrh r1, [r4, r0]
	mov r0, #0x80
	tst r0, r1
	beq _0215E984
	ldr r1, [r5, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r5, #0x3c]
_0215E984:
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, =0x000013D0
	ldr r0, =0x00000758
	ldr r1, [r4, r1]
	add r5, r4, r0
	mov r0, r6
	mov r2, #5
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r1, =0x000013D0
	ldr r3, =0x00000804
	ldr r1, [r4, r1]
	mov r2, #7
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #2
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, r5
	mov r1, r6
	bl SpriteUnknown__InitAnimator
	ldr r0, [sp, #0x1c]
	add r0, r0, #4
	strh r0, [r5, #8]
	ldr r1, [r5, #0x3c]
	mov r0, #1
	orr r0, r1
	mov r1, #0
	str r0, [r5, #0x3c]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x9b
	lsl r0, r0, #4
	mov r7, #0x32
	add r0, r4, r0
	mov r5, #8
	lsl r7, r7, #4
	str r0, [sp, #0x40]
_0215E9E2:
	mov r0, #0x32
	ldr r1, =0x000013D0
	lsl r0, r0, #4
	sub r0, r7, r0
	lsl r2, r5, #0x10
	str r0, [sp, #0x44]
	ldr r1, [r4, r1]
	mov r0, r6
	lsr r2, r2, #0x10
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r1, =0x000013D0
	lsl r2, r5, #0x10
	ldr r1, [r4, r1]
	mov r3, #2
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #5
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	ldr r1, [sp, #0x40]
	ldr r0, [sp, #0x44]
	lsr r2, r2, #0x10
	add r0, r1, r0
	mov r1, r6
	lsl r3, r3, #0xa
	bl SpriteUnknown__InitAnimator
	ldr r1, [sp, #0x40]
	ldr r0, [sp, #0x44]
	add r0, r1, r0
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r5, r5, #1
	add r7, #0x64
	cmp r5, #0x11
	bls _0215E9E2
	ldr r0, =0x00000D98
	mov r5, #0
	add r7, r4, r0
_0215EA3A:
	ldr r1, =0x000013D0
	lsl r2, r5, #0x10
	ldr r1, [r4, r1]
	mov r0, r6
	lsr r2, r2, #0x10
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r1, =0x000013D0
	lsl r2, r5, #0x10
	ldr r1, [r4, r1]
	ldr r3, =0x00000804
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #1
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #1
	str r0, [sp, #0x10]
	mov r0, r7
	mov r1, r6
	lsr r2, r2, #0x10
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	mov r0, r7
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r5, r5, #1
	add r7, #0x64
	cmp r5, #3
	bls _0215EA3A
	ldr r1, =0x000013D0
	mov r0, r6
	ldr r1, [r4, r1]
	mov r2, #4
	ldr r5, =0x00000F28
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r1, =0x000013D0
	ldr r3, =0x00000804
	ldr r1, [r4, r1]
	mov r2, #4
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #1
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	add r0, r4, r5
	mov r1, r6
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, =0x0000108C
	mov r7, #1
	add r5, r4, r0
	sub r0, #0x38
	add r0, r4, r0
	str r0, [sp, #0x2c]
_0215EABE:
	cmp r7, #1
	bne _0215EAC8
	ldr r0, =0x00000804
	str r0, [sp, #0x18]
	b _0215EACC
_0215EAC8:
	ldr r0, =0x00000884
	str r0, [sp, #0x18]
_0215EACC:
	ldr r1, =0x000013D0
	mov r0, r6
	ldr r1, [r4, r1]
	mov r2, #6
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r1, =0x000013D0
	ldr r3, [sp, #0x18]
	ldr r1, [r4, r1]
	lsl r3, r3, #0x10
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #5
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #1
	str r0, [sp, #0x10]
	mov r0, r5
	mov r1, r6
	mov r2, #6
	lsr r3, r3, #0x10
	bl SpriteUnknown__InitAnimator
	cmp r7, #1
	bne _0215EB30
	mov r0, #0x17
	mvn r0, r0
	strh r0, [r5, #8]
	mov r0, #8
	strh r0, [r5, #0xa]
	sub r0, #0x20
	str r0, [sp]
	mov r0, #8
	str r0, [sp, #4]
	str r0, [sp, #8]
	str r0, [sp, #0xc]
	ldr r0, =0x00003042
	mov r1, #1
	str r0, [sp, #0x10]
	mov r0, #0
	str r0, [sp, #0x14]
	mov r0, r5
	lsl r1, r1, #0xc
	add r0, #8
	lsr r2, r1, #4
	mov r3, #0x10
	bl StageSelectMover__Create
	b _0215EB64
_0215EB30:
	mov r0, #0x46
	lsl r0, r0, #2
	strh r0, [r5, #8]
	mov r0, #8
	strh r0, [r5, #0xa]
	mov r0, #0x46
	lsl r0, r0, #2
	str r0, [sp]
	mov r0, #8
	str r0, [sp, #4]
	mov r0, #0xf8
	str r0, [sp, #8]
	mov r0, #8
	str r0, [sp, #0xc]
	ldr r0, =0x00003042
	mov r1, #1
	str r0, [sp, #0x10]
	mov r0, #0
	str r0, [sp, #0x14]
	mov r0, r5
	lsl r1, r1, #0xc
	add r0, #8
	lsr r2, r1, #4
	mov r3, #0x10
	bl StageSelectMover__Create
_0215EB64:
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	cmp r7, #1
	bne _0215EB78
	mov r1, #0
	mvn r1, r1
	b _0215EB7A
_0215EB78:
	mov r1, #1
_0215EB7A:
	ldr r0, =StageSelectMenu__TouchCallback_Arrow
	mov r2, #2
	str r0, [sp]
	str r1, [sp, #4]
	mov r1, #0
	ldr r0, [sp, #0x2c]
	mov r3, r1
	bl StageSelectMenu__InitButton
	ldr r0, =0x00000F8C
	mov r2, #1
	ldr r1, [sp, #0x2c]
	add r0, r4, r0
	lsl r2, r2, #8
	bl TouchField__AddArea
	ldr r0, [sp, #0x2c]
	add r7, r7, #1
	add r0, #0xb0
	add r5, #0xb0
	str r0, [sp, #0x2c]
	cmp r7, #2
	bls _0215EABE
	ldr r1, =0x000011EC
	mov r5, #3
	add r0, r4, r1
	str r0, [sp, #0x34]
	mov r0, #0x21
	lsl r0, r0, #4
	sub r1, #0x38
	add r0, r4, r0
	add r7, r4, r1
	str r0, [sp, #0x30]
_0215EBBC:
	sub r1, r5, #3
	mov r0, #6
	mul r0, r1
	ldr r1, =StageSelectMenu__actButtonAnims
	add r2, r1, r0
	ldrh r1, [r2, #4]
	str r1, [sp, #0x28]
	ldrh r1, [r2, #2]
	str r1, [sp, #0x24]
	ldr r1, =StageSelectMenu__actButtonAnims
	ldrh r0, [r1, r0]
	ldr r1, =0x000013D0
	str r0, [sp, #0x20]
	ldr r0, [sp, #0x28]
	str r0, [sp]
	mov r0, #0
	mvn r0, r0
	str r0, [sp, #4]
	ldr r1, [r4, r1]
	ldr r2, [sp, #0x20]
	ldr r3, [sp, #0x24]
	mov r0, r6
	bl StageSelectMenu__GetSpriteSizeFromAnims
	ldr r1, =0x000013D0
	ldr r3, =0x00000804
	ldr r1, [r4, r1]
	str r1, [sp]
	str r0, [sp, #4]
	sub r0, r5, #1
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	ldr r0, [sp, #0x34]
	ldr r2, [sp, #0x20]
	mov r1, r6
	bl SpriteUnknown__InitAnimator
	ldr r0, =StageSelectMenu__TouchCallback_Act
	mov r1, #0
	str r0, [sp]
	sub r0, r5, #2
	str r0, [sp, #4]
	ldr r3, =StageSelectMenu__OnActChosen
	mov r0, r7
	mov r2, r1
	bl StageSelectMenu__InitButton
	cmp r5, #3
	bne _0215EC30
	ldr r1, [sp, #0x38]
	mov r0, r4
	bl StageSelectMenu__SetFirstActAnims
	b _0215EC3C
_0215EC30:
	ldr r1, [sp, #0x20]
	ldr r2, [sp, #0x24]
	ldr r3, [sp, #0x28]
	mov r0, r7
	bl StageSelectMenu__SetButtonAnims
_0215EC3C:
	mov r1, #0
	ldr r0, [sp, #0x34]
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, =0x00000F8C
	mov r2, #1
	add r0, r4, r0
	mov r1, r7
	lsl r2, r2, #8
	bl TouchField__AddArea
	mov r0, #0x41
	ldr r1, [sp, #0x30]
	mov r2, #0
	lsl r0, r0, #6
	str r2, [r1, r0]
	ldr r0, [sp, #0x34]
	add r5, r5, #1
	add r0, #0xb0
	str r0, [sp, #0x34]
	mov r0, r1
	add r0, #0xb0
	add r7, #0xb0
	str r0, [sp, #0x30]
	cmp r5, #5
	bls _0215EBBC
	ldr r1, =0x000013D0
	ldr r0, =0x000007BC
	ldr r1, [r4, r1]
	add r5, r4, r0
	mov r0, r6
	mov r2, #0x25
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r1, =0x000013D0
	ldr r3, =0x00000804
	b _0215ECD4
_0215ECD4:
	ldr r1, [r4, r1]
	mov r2, #0x25
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #2
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #1
	str r0, [sp, #0x10]
	mov r0, r5
	mov r1, r6
	bl SpriteUnknown__InitAnimator
	ldr r0, [sp, #0x1c]
	mov r1, #0
	strh r0, [r5, #8]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0x3c]
	ldr r1, =0x000013D0
	ldr r6, [r0, #4]
	ldr r0, =0x00000FDC
	ldr r1, [r4, r1]
	add r5, r4, r0
	mov r0, r6
	bl SpriteUnknown__GetSpriteSize
	ldr r1, =0x000013D0
	mov r3, #8
	ldr r1, [r4, r1]
	mov r2, #0
	str r1, [sp]
	str r0, [sp, #4]
	str r3, [sp, #8]
	str r2, [sp, #0xc]
	str r2, [sp, #0x10]
	mov r0, r5
	mov r1, r6
	lsl r3, r3, #8
	bl SpriteUnknown__InitAnimator
	ldr r1, [r5, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r5, #0x3c]
	mov r1, #0x10
	strh r1, [r5, #8]
	mov r2, #0xb0
	strh r2, [r5, #0xa]
	str r1, [sp]
	str r2, [sp, #4]
	str r1, [sp, #8]
	str r2, [sp, #0xc]
	ldr r0, =0x00003042
	lsl r1, r1, #8
	str r0, [sp, #0x10]
	mov r0, #0
	str r0, [sp, #0x14]
	mov r0, r5
	add r0, #8
	add r2, #0x50
	mov r3, #0x14
	bl StageSelectMover__Create
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r1, #0
	ldr r0, =0x00000FA4
	str r1, [sp]
	ldr r3, =StageSelectMenu__OnBackChosen
	add r0, r4, r0
	mov r2, r1
	str r1, [sp, #4]
	bl StageSelectMenu__InitButton
	ldr r0, =0x00000FA4
	mov r2, #1
	add r0, r4, r0
	mov r1, #0
	mov r3, r2
	bl StageSelectMenu__SetButtonAnims
	ldr r1, =0x00000F8C
	mov r2, #1
	add r0, r4, r1
	add r1, #0x18
	add r1, r4, r1
	lsl r2, r2, #8
	bl TouchField__AddArea
	ldr r0, =0x000013D0
	ldr r0, [r4, r0]
	bl StageSelectMenuPicture__Create
	mov r0, #0
	mvn r0, r0
	mov r1, #1
	bl StageSelectMenu__SetStage
	ldr r0, =StageSelectMenu__Main_InitRankList
	bl SetCurrentTaskMainEvent
	add sp, #0x48
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The best times are shown in the other engine.
NONMATCH_FUNC void StageSelectMenu__Main_InitRankList(void)
{
#ifdef NON_MATCHING
    StageSelectMenu *work = GetMenu();

    if ((work->flags & STAGESELECTMENU_FLAG_TIME_ATTACK) != 0)
    {
        TimeAttackRankList__Init(&work->rankList);
        TimeAttackRankList__Create(&work->rankList, 0, work->useEngineB == GRAPHICS_ENGINE_A ? GRAPHICS_ENGINE_B : GRAPHICS_ENGINE_A, 0, PALETTE_ROW_0, &work->assets->font);
        SetRankListRecords(work);
        TimeAttackRankList__SlideIn(&work->rankList);
    }

    SetCurrentTaskMainEvent(StageSelectMenu__Main_Show);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #8
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r5, r0
	ldr r0, =0x000013D4
	ldr r6, =gameState
	ldrh r1, [r5, r0]
	mov r0, #0x80
	tst r0, r1
	beq _0215EE3E
	add r0, r5, #4
	bl TimeAttackRankList__Init
	ldr r0, =0x000013D0
	ldr r0, [r5, r0]
	cmp r0, #0
	beq _0215EDF8
	mov r2, #0
	b _0215EDFA
_0215EDF8:
	mov r2, #1
_0215EDFA:
	mov r1, #0
	str r1, [sp]
	ldr r0, [r5, #0]
	mov r3, r1
	add r0, #8
	str r0, [sp, #4]
	add r0, r5, #4
	bl TimeAttackRankList__Create
	ldr r7, =0x000013E0
	mov r4, #0
_0215EE10:
	ldr r0, [r6, #4]
	ldr r1, [r5, r7]
	mov r2, r4
	bl StageSelectMenu__GetRecord
	lsl r1, r4, #0x10
	mov r2, r0
	ldr r3, [r6, #4]
	add r0, r5, #4
	lsr r1, r1, #0x10
	bl TimeAttackRankList__SetRecord
	add r4, r4, #1
	cmp r4, #5
	blo _0215EE10
	ldr r1, [r5, #0]
	add r0, r5, #4
	add r1, #8
	bl TimeAttackRankList__PrintRecords
	add r0, r5, #4
	bl TimeAttackRankList__SlideIn
_0215EE3E:
	ldr r0, =StageSelectMenu__Main_Show
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenu__Main_Show(void)
{
#ifdef NON_MATCHING
    StageSelectMenu *work = GetMenu();

    ResetTouchInput();

    if (work->useEngineB != GRAPHICS_ENGINE_B)
        GX_SetVisiblePlane(GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
    else
        GXS_SetVisiblePlane(GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);

    TaskCreateNoWork(StageSelectMenu__Main_Draw, NULL, TASK_FLAG_NONE, 0, PRIORITY_DRAW, TASK_GROUP(0), StageSelectMenuDraw);

    work->timer = 0;
    SetCurrentTaskMainEvent(StageSelectMenu__Main_SlideIn);
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0xc
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl ResetTouchInput
	ldr r0, =0x000013D0
	ldr r0, [r4, r0]
	cmp r0, #1
	ldr r0, =0xFFFFE0FF
	beq _0215EE8E
	mov r2, #1
	lsl r2, r2, #0x1a
	ldr r1, [r2, #0]
	and r1, r0
	mov r0, #7
	lsl r0, r0, #0xa
	orr r0, r1
	str r0, [r2]
	b _0215EE9C
_0215EE8E:
	ldr r2, =0x04001000
	ldr r1, [r2, #0]
	and r1, r0
	mov r0, #7
	lsl r0, r0, #0xa
	orr r0, r1
	str r0, [r2]
_0215EE9C:
	ldr r0, =0x00003081
	mov r1, #0
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageSelectMenu__Main_Draw
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	ldr r0, =0x000013D8
	mov r1, #0
	str r1, [r4, r0]
	ldr r0, =StageSelectMenu__Main_SlideIn
	bl SetCurrentTaskMainEvent
	add sp, #0xc
	pop {r3, r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenu__Main_SlideIn(void)
{
#ifdef NON_MATCHING
    StageSelectMenu *work = GetMenu();

    StageSelectMenu__IsSkipHeld();

    work->timer++;
    if (work->timer > SLIDE_IN_WAIT)
    {
        work->notSelecting = FALSE;
        work->scroll.y     = 0;
        work->sprites[SPRITE_ACT_CURSOR].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        work->buttons[BUTTON_BACK].animator.flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        CallMenu(work->assets, STAGESELECTMENU_EVENT_OPENED);

        TaskCreateNoWork(StageSelectMenu__Main_Animate, NULL, TASK_FLAG_NONE, 0, PRIORITY_ANIMATE, TASK_GROUP(0), StageSelectMenuAnimate);
        SetCurrentTaskMainEvent(StageSelectMenu__Main_Selecting);
    }
    else
    {
        work->scroll.y = TweenValue(HW_LCD_HEIGHT, 0, FX32_FROM_WHOLE(work->timer) / SLIDE_DURATION, CURVE_IN);
    }
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0xc
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl StageSelectMenu__IsSkipHeld
	cmp r0, #0
	beq _0215EEF8
	b _0215EEF8
_0215EEF8:
	ldr r0, =0x000013D8
	ldr r1, [r4, r0]
	add r1, r1, #1
	str r1, [r4, r0]
	ldr r0, =0x000013D8
	ldr r2, [r4, r0]
	cmp r2, #0x20
	ble _0215EF56
	mov r1, #0
	add r0, r0, #4
	str r1, [r4, r0]
	ldr r0, =0x000005C6
	mov r2, #1
	strh r1, [r4, r0]
	ldr r0, =0x00000794
	ldr r3, [r4, r0]
	bic r3, r2
	str r3, [r4, r0]
	ldr r0, =0x00001018
	ldr r3, [r4, r0]
	bic r3, r2
	str r3, [r4, r0]
	ldr r2, [r4, #0]
	mov r0, r2
	add r0, #0x98
	ldr r3, [r0, #0]
	cmp r3, #0
	beq _0215EF38
	add r2, #0x9c
	ldr r2, [r2, #0]
	mov r0, #2
	blx r3
_0215EF38:
	ldr r0, =0x00003041
	mov r1, #0
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageSelectMenu__Main_Animate
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	ldr r0, =StageSelectMenu__Main_Selecting
	bl SetCurrentTaskMainEvent
	add sp, #0xc
	pop {r3, r4, pc}
_0215EF56:
	lsl r3, r2, #0xc
	asr r2, r3, #3
	lsr r2, r2, #0x1c
	add r2, r3, r2
	lsl r2, r2, #0xc
	mov r3, #1
	mov r0, #0xc0
	mov r1, #0
	asr r2, r2, #0x10
	lsl r3, r3, #0xc
	bl TweenValue
	ldr r1, =0x000005C6
	strh r0, [r4, r1]
	add sp, #0xc
	pop {r3, r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Up and down change the act; left, right, L and R change the zone.
NONMATCH_FUNC void StageSelectMenu__Main_Selecting(void)
{
#ifdef NON_MATCHING
    StageSelectMenu *work = GetMenu();
    BOOL changed          = FALSE;

    if (!TouchInput__IsTouchOn(&touchInput))
    {
        if ((padInput.btnPressRepeat & PAD_KEY_UP) != 0)
        {
            StageSelectMenu__SetStage(StageSelectMenu__FindNextAct(work->stage, -1), TRUE);
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
            changed = TRUE;
        }
        else if ((padInput.btnPressRepeat & PAD_KEY_DOWN) != 0)
        {
            StageSelectMenu__SetStage(StageSelectMenu__FindNextAct(work->stage, 1), TRUE);
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
            changed = TRUE;
        }

        // Nothing with both sides held
        if ((padInput.btnDown & (PAD_KEY_LEFT | PAD_BUTTON_L)) == 0 || (padInput.btnDown & (PAD_KEY_RIGHT | PAD_BUTTON_R)) == 0)
        {
            if ((padInput.btnPressRepeat & (PAD_KEY_LEFT | PAD_BUTTON_L)) != 0)
            {
                StageSelectMenu__SetStage(StageSelectMenu__FindNextZone(work->stage, -1), FALSE);
                PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
                changed = TRUE;
            }
            else if ((padInput.btnPressRepeat & (PAD_KEY_RIGHT | PAD_BUTTON_R)) != 0)
            {
                StageSelectMenu__SetStage(StageSelectMenu__FindNextZone(work->stage, 1), FALSE);
                PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
                changed = TRUE;
            }
        }

        if (changed)
            StageSelectMenu__UpdateRankList();
    }

    if ((padInput.btnPress & PAD_BUTTON_A) != 0)
        StageSelectMenu__Select(STAGESELECTMENU_SELECTION_DECIDED);
    else if ((padInput.btnPress & PAD_BUTTON_B) != 0)
        StageSelectMenu__Select(STAGESELECTMENU_SELECTION_CANCELLED);
    else
        TouchField__Process(&work->touchField);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =touchInput
	mov r4, r0
	ldrh r1, [r1, #0x12]
	mov r2, #1
	mov r0, #0
	tst r1, r2
	bne _0215F058
	ldr r1, =padInput
	ldrh r5, [r1, #8]
	mov r1, #0x40
	mov r3, r5
	tst r3, r1
	beq _0215EFD6
	ldr r0, =0x000013E0
	sub r1, #0x41
	ldr r0, [r4, r0]
	bl StageSelectMenu__FindNextAct
	mov r1, #1
	bl StageSelectMenu__SetStage
	mov r0, #2
	bl PlaySysMenuNavSfx
	mov r0, #1
	b _0215EFF4
_0215EFD6:
	mov r1, #0x80
	tst r1, r5
	beq _0215EFF4
	ldr r0, =0x000013E0
	mov r1, r2
	ldr r0, [r4, r0]
	bl StageSelectMenu__FindNextAct
	mov r1, #1
	bl StageSelectMenu__SetStage
	mov r0, #2
	bl PlaySysMenuNavSfx
	mov r0, #1
_0215EFF4:
	ldr r1, =padInput
	ldrh r3, [r1, #0]
	mov r1, #0x22
	lsl r1, r1, #4
	mov r2, r3
	tst r2, r1
	beq _0215F008
	lsr r1, r1, #1
	tst r1, r3
	bne _0215F050
_0215F008:
	ldr r1, =padInput
	ldrh r3, [r1, #8]
	mov r1, #0x22
	lsl r1, r1, #4
	mov r2, r3
	tst r2, r1
	beq _0215F032
	ldr r0, =0x000013E0
	mov r1, #0
	ldr r0, [r4, r0]
	mvn r1, r1
	bl StageSelectMenu__FindNextZone
	mov r1, #0
	bl StageSelectMenu__SetStage
	mov r0, #2
	bl PlaySysMenuNavSfx
	mov r0, #1
	b _0215F050
_0215F032:
	lsr r1, r1, #1
	tst r1, r3
	beq _0215F050
	ldr r0, =0x000013E0
	mov r1, #1
	ldr r0, [r4, r0]
	bl StageSelectMenu__FindNextZone
	mov r1, #0
	bl StageSelectMenu__SetStage
	mov r0, #2
	bl PlaySysMenuNavSfx
	mov r0, #1
_0215F050:
	cmp r0, #0
	beq _0215F058
	bl StageSelectMenu__UpdateRankList
_0215F058:
	ldr r0, =padInput
	ldrh r2, [r0, #4]
	mov r0, #1
	mov r1, r2
	tst r1, r0
	beq _0215F06A
	bl StageSelectMenu__Select
	pop {r3, r4, r5, pc}
_0215F06A:
	mov r0, #2
	mov r1, r2
	tst r1, r0
	beq _0215F078
	bl StageSelectMenu__Select
	pop {r3, r4, r5, pc}
_0215F078:
	ldr r0, =0x00000F8C
	add r0, r4, r0
	bl TouchField__Process
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The task that plays the animations, once the menu is open.
NONMATCH_FUNC void StageSelectMenu__Main_Animate(void)
{
#ifdef NON_MATCHING
    if (StageSelectMenu__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageSelectMenu *work = GetMenu();
    u32 zone              = StageSelectMenu__GetZone(work->stage);

    if (work->actRaise < ACT_RAISE_MAX)
    {
        work->actRaise += ACT_RAISE_SPEED;
        if (work->actRaise >= ACT_RAISE_MAX)
            work->actRaise = ACT_RAISE_MAX;
    }

    if (work->sprites[SPRITE_ZONE_NAME].animID != StageSelectMenu__zoneAnims[zone - 1].name)
    {
        AnimatorSprite__SetAnimation(&work->sprites[SPRITE_ZONE_NAME], StageSelectMenu__zoneAnims[zone - 1].name);
        StageSelectMenu__SetFirstActAnims(work, zone);
        StageSelectMenu__SetStage(KEEP_STAGE, TRUE);
    }

    for (u32 i = 0; i < ARRAY_COUNT(work->sprites); i++)
    {
        AnimatorSprite__ProcessAnimationFast(&work->sprites[i]);
    }

    for (u32 i = 0; i < ARRAY_COUNT(work->aniDigits); i++)
    {
        AnimatorSprite__ProcessAnimationFast(&work->aniDigits[i]);
    }

    for (u32 i = 0; i < ARRAY_COUNT(work->aniRanks); i++)
    {
        AnimatorSprite__ProcessAnimationFast(&work->aniRanks[i]);
    }

    for (u32 i = 0; i < ARRAY_COUNT(work->buttons); i++)
    {
        AnimatorSprite__ProcessAnimationFast(&work->buttons[i].animator);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215F0A8
	bl DestroyCurrentTask
	pop {r3, r4, r5, r6, r7, pc}
_0215F0A8:
	bl GetTaskWork_
	mov r5, r0
	ldr r0, =0x000013E0
	ldr r0, [r5, r0]
	bl StageSelectMenu__GetZone
	mov r4, r0
	ldr r0, =0x000013E0
	ldr r0, [r5, r0]
	bl StageSelectMenu__GetAct
	ldr r1, =0x000013C4
	mov r2, #2
	ldr r3, [r5, r1]
	lsl r2, r2, #0xc
	cmp r3, r2
	bge _0215F0DA
	ldr r0, =0x00000666
	add r0, r3, r0
	str r0, [r5, r1]
	ldr r0, [r5, r1]
	cmp r0, r2
	blt _0215F0DA
	str r2, [r5, r1]
_0215F0DA:
	ldr r0, =0x0217DB9E
	lsl r1, r4, #1
	ldrb r1, [r0, r1]
	ldr r0, =0x000005D4
	ldrh r2, [r5, r0]
	cmp r2, r1
	beq _0215F102
	sub r0, #0xc
	add r0, r5, r0
	bl AnimatorSprite__SetAnimation
	mov r0, r5
	mov r1, r4
	bl StageSelectMenu__SetFirstActAnims
	mov r0, #0
	mvn r0, r0
	mov r1, #1
	bl StageSelectMenu__SetStage
_0215F102:
	ldr r0, =0x000005C8
	add r4, r5, r0
	mov r0, #0x9b
	lsl r0, r0, #4
	add r6, r5, r0
	cmp r4, r6
	beq _0215F122
	mov r7, #0
_0215F112:
	mov r0, r4
	mov r1, r7
	mov r2, r7
	bl AnimatorSprite__ProcessAnimation
	add r4, #0x64
	cmp r4, r6
	bne _0215F112
_0215F122:
	mov r0, #0x9b
	lsl r0, r0, #4
	add r4, r5, r0
	ldr r0, =0x00000D98
	add r6, r5, r0
	cmp r4, r6
	beq _0215F142
	mov r7, #0
_0215F132:
	mov r0, r4
	mov r1, r7
	mov r2, r7
	bl AnimatorSprite__ProcessAnimation
	add r4, #0x64
	cmp r4, r6
	bne _0215F132
_0215F142:
	ldr r0, =0x00000D98
	add r4, r5, r0
	ldr r0, =0x00000F8C
	add r6, r5, r0
	cmp r4, r6
	beq _0215F160
	mov r7, #0
_0215F150:
	mov r0, r4
	mov r1, r7
	mov r2, r7
	bl AnimatorSprite__ProcessAnimation
	add r4, #0x64
	cmp r4, r6
	bne _0215F150
_0215F160:
	ldr r0, =0x00000FA4
	add r4, r5, r0
	ldr r0, =0x000013C4
	add r5, r5, r0
	cmp r4, r5
	beq _0215F180
	mov r6, #0
_0215F16E:
	mov r0, r4
	add r0, #0x38
	mov r1, r6
	mov r2, r6
	bl AnimatorSprite__ProcessAnimation
	add r4, #0xb0
	cmp r4, r5
	bne _0215F16E
_0215F180:
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The task that draws the menu.
NONMATCH_FUNC void StageSelectMenu__Main_Draw(void)
{
#ifdef NON_MATCHING
    if (StageSelectMenu__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageSelectMenu *work = GetMenu();
    u32 zone              = StageSelectMenu__GetZone(work->stage);
    u32 act               = StageSelectMenu__GetAct(work->stage);
    u32 actCount          = StageSelectMenu__GetActCount(zone);
    s32 margin            = (s32)((ACT_MAX - actCount) * ACT_SPACING) / 2; // fewer acts go in the middle

    VRAMSystem__GFXControl[work->useEngineB]->bgPosition[BACKGROUND_2].x = -work->scroll.x;
    VRAMSystem__GFXControl[work->useEngineB]->bgPosition[BACKGROUND_2].y = -work->scroll.y;

    work->sprites[SPRITE_ACT_CURSOR].pos.y = margin + ACT_CURSOR_Y + (StageSelectMenu__GetAct(work->stage) - 1) * ACT_SPACING;
    work->sprites[SPRITE_ACT_FRAME].pos.y  = margin + ACT_Y + (StageSelectMenu__GetAct(work->stage) - 1) * ACT_SPACING;

    for (u32 i = 0; i < SPRITE_FIRST_MOVED; i++)
    {
        AnimatorSprite__DrawFrame(&work->sprites[i]);
    }

    for (u32 i = SPRITE_FIRST_MOVED; i < SPRITE_FIRST_LOOSE; i++)
    {
        StageSelectMenu__DrawSpriteAt(&work->sprites[i], &work->scroll);
    }

    // The rank and the score of each act
    if ((work->flags & STAGESELECTMENU_FLAG_TIME_ATTACK) == 0)
    {
        s16 y = margin + ACT_Y + 1;

        for (u32 i = 0; i < actCount; i++)
        {
            s32 stage = StageSelectMenu__GetStageOfAct(zone, i + 1);
            u32 score = StageSelectMenu__GetScore(stage);

            if (score != 0)
            {
                AnimatorSprite *aniRank = &work->aniRanks[StageSelectMenu__GetRankAnim(stage)];
                aniRank->pos.x          = RANK_X;
                aniRank->pos.y          = y;
                StageSelectMenu__DrawSpriteAt(aniRank, &work->scroll);

                if (aniRank == &work->aniRanks[ANI_RANK_S])
                {
                    AnimatorSprite *aniShine = &work->aniRanks[ANI_RANK_S_SHINE];
                    aniShine->pos.x          = RANK_X;
                    aniShine->pos.y          = y;
                    StageSelectMenu__DrawSpriteAt(aniShine, &work->scroll);
                }
            }

            y += SCORE_Y;

            AnimatorSprite *aniLine = &work->sprites[SPRITE_SCORE_LINE];
            aniLine->pos.x          = SCORE_LINE_X;
            aniLine->pos.y          = y + SCORE_LINE_Y;
            StageSelectMenu__DrawSpriteAt(aniLine, &work->scroll);

            s16 x = SCORE_X;
            for (u32 d = 0; d < SCORE_DIGITS; d++)
            {
                AnimatorSprite *aniDigit = &work->aniDigits[score % 10];

                x -= DIGIT_WIDTH;
                aniDigit->pos.x = x;
                aniDigit->pos.y = y;
                StageSelectMenu__DrawSpriteAt(aniDigit, &work->scroll);

                score /= 10;
            }

            y += ACT_SPACING - SCORE_Y;
        }
    }

    s16 actX = (work->flags & STAGESELECTMENU_FLAG_TIME_ATTACK) != 0 ? ACT_X_TIME_ATTACK : ACT_X;
    s16 actY = margin + ACT_Y;

    for (u32 i = BUTTON_ACT_1; i <= BUTTON_ACT_3; i++)
    {
        AnimatorSprite *aniAct = &work->buttons[i].animator;

        if (act != i - BUTTON_BEFORE_ACTS)
        {
            aniAct->pos.x = actX;
            aniAct->pos.y = actY;
        }
        else
        {
            aniAct->pos.x = actX - FX32_TO_WHOLE(work->actRaise);
            aniAct->pos.y = actY - FX32_TO_WHOLE(work->actRaise);
        }

        if (i != BUTTON_ACT_1 && i - BUTTON_ACT_1 < actCount)
        {
            AnimatorSprite *aniLink = &work->sprites[SPRITE_ACT_LINK];
            aniLink->pos.x          = actX + ACT_LINK_X;
            aniLink->pos.y          = actY + ACT_LINK_Y;
            StageSelectMenu__DrawSpriteAt(aniLink, &work->scroll);
        }

        actY += ACT_SPACING;
    }

    for (u32 i = 0; i < ACT_MAX; i++)
    {
        if (i < actCount)
            work->buttons[BUTTON_ACT_1 + i].animator.flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        else
            work->buttons[BUTTON_ACT_1 + i].animator.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    }

    for (u32 i = 0; i < BUTTON_ACT_1; i++)
    {
        AnimatorSprite__DrawFrame(&work->buttons[i].animator);
    }

    for (u32 i = BUTTON_ACT_1; i < BUTTON_COUNT; i++)
    {
        StageSelectMenu__DrawSpriteAt(&work->buttons[i].animator, &work->scroll);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x28
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215F1C0
	bl DestroyCurrentTask
	add sp, #0x28
	pop {r3, r4, r5, r6, r7, pc}
_0215F1C0:
	bl GetTaskWork_
	mov r5, r0
	ldr r0, =0x000013E0
	ldr r0, [r5, r0]
	bl StageSelectMenu__GetZone
	str r0, [sp, #0x14]
	ldr r0, =0x000013E0
	ldr r0, [r5, r0]
	bl StageSelectMenu__GetAct
	str r0, [sp, #0x10]
	ldr r0, [sp, #0x14]
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	bl StageSelectMenu__GetActCount
	mov r1, #3
	str r0, [sp]
	sub r0, r1, r0
	lsl r1, r0, #5
	lsr r0, r1, #0x1f
	add r0, r1, r0
	asr r0, r0, #1
	ldr r2, =0x000005C4
	str r0, [sp, #0xc]
	ldrsh r0, [r5, r2]
	ldr r3, =0x000013D0
	neg r1, r0
	ldr r0, [r5, r3]
	lsl r4, r0, #2
	ldr r0, =VRAMSystem__GFXControl
	ldr r4, [r0, r4]
	strh r1, [r4, #8]
	add r1, r2, #2
	ldrsh r1, [r5, r1]
	neg r2, r1
	ldr r1, [r5, r3]
	add r3, #0x10
	lsl r1, r1, #2
	ldr r0, [r0, r1]
	strh r2, [r0, #0xa]
	ldr r0, [r5, r3]
	bl StageSelectMenu__GetAct
	ldr r1, [sp, #0xc]
	sub r0, r0, #1
	add r1, #0x42
	lsl r0, r0, #5
	add r1, r1, r0
	ldr r0, =0x00000762
	strh r1, [r5, r0]
	ldr r0, =0x000013E0
	ldr r0, [r5, r0]
	bl StageSelectMenu__GetAct
	ldr r1, [sp, #0xc]
	sub r0, r0, #1
	add r1, #0x38
	lsl r0, r0, #5
	add r1, r1, r0
	ldr r0, =0x000007C6
	strh r1, [r5, r0]
	ldr r0, =0x000005C8
	add r4, r5, r0
	add r0, #0xc8
	add r6, r5, r0
	cmp r4, r6
	beq _0215F258
_0215F24C:
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	add r4, #0x64
	cmp r4, r6
	bne _0215F24C
_0215F258:
	mov r0, #0x69
	lsl r0, r0, #4
	add r4, r5, r0
	ldr r0, =0x000008E8
	add r6, r5, r0
	cmp r4, r6
	beq _0215F276
	ldr r7, =0x000005C4
_0215F268:
	mov r0, r4
	add r1, r5, r7
	bl StageSelectMenu__DrawSpriteAt
	add r4, #0x64
	cmp r4, r6
	bne _0215F268
_0215F276:
	ldr r0, =0x000013D4
	ldrh r1, [r5, r0]
	mov r0, #0x80
	tst r0, r1
	bne _0215F35E
	ldr r0, [sp, #0xc]
	add r0, #0x39
	lsl r0, r0, #0x10
	asr r7, r0, #0x10
	mov r0, #0
	str r0, [sp, #0x18]
	ldr r0, [sp]
	cmp r0, #0
	bls _0215F35E
_0215F292:
	ldr r1, [sp, #0x18]
	ldr r0, [sp, #0x14]
	add r1, r1, #1
	lsl r0, r0, #0x10
	lsl r1, r1, #0x10
	lsr r0, r0, #0x10
	lsr r1, r1, #0x10
	bl StageSelectMenu__GetStageOfAct
	mov r6, r0
	bl StageSelectMenu__GetScore
	mov r4, r0
	beq _0215F2EA
	mov r0, r6
	mov r1, r4
	bl StageSelectMenu__GetRankAnim
	ldr r1, =0x00000D98
	add r2, r5, r1
	mov r1, #0x64
	mul r1, r0
	add r6, r2, r1
	ldr r1, =0x000005C4
	mov r0, #0xd0
	strh r0, [r6, #8]
	mov r0, r6
	add r1, r5, r1
	strh r7, [r6, #0xa]
	bl StageSelectMenu__DrawSpriteAt
	ldr r0, =0x00000EC4
	add r1, r5, r0
	cmp r1, r6
	bne _0215F2EA
	add r0, #0x64
	add r0, r5, r0
	mov r1, #0xd0
	strh r1, [r0, #8]
	ldr r1, =0x000005C4
	strh r7, [r0, #0xa]
	add r1, r5, r1
	bl StageSelectMenu__DrawSpriteAt
_0215F2EA:
	add r0, r7, #1
	lsl r0, r0, #0x10
	asr r7, r0, #0x10
	ldr r0, =0x0000094C
	mov r1, #0x9d
	add r0, r5, r0
	strh r1, [r0, #8]
	mov r1, r7
	add r1, #0x11
	strh r1, [r0, #0xa]
	ldr r1, =0x000005C4
	mov r6, #0xcd
	add r1, r5, r1
	bl StageSelectMenu__DrawSpriteAt
	mov r0, #0
	str r0, [sp, #8]
	mov r0, #0x9b
	lsl r0, r0, #4
	add r0, r5, r0
	str r0, [sp, #0x1c]
_0215F314:
	mov r0, r4
	mov r1, #0xa
	bl _u32_div_f
	mov r0, #0x64
	mov r2, r1
	sub r6, #8
	mul r2, r0
	ldr r0, [sp, #0x1c]
	lsl r1, r6, #0x10
	asr r6, r1, #0x10
	ldr r1, =0x000005C4
	add r0, r0, r2
	strh r6, [r0, #8]
	add r1, r5, r1
	strh r7, [r0, #0xa]
	bl StageSelectMenu__DrawSpriteAt
	mov r0, r4
	mov r1, #0xa
	bl _u32_div_f
	mov r4, r0
	ldr r0, [sp, #8]
	add r0, r0, #1
	str r0, [sp, #8]
	cmp r0, #6
	blo _0215F314
	add r7, #0x1f
	lsl r0, r7, #0x10
	asr r7, r0, #0x10
	ldr r0, [sp, #0x18]
	add r1, r0, #1
	ldr r0, [sp]
	str r1, [sp, #0x18]
	cmp r1, r0
	blo _0215F292
_0215F35E:
	ldr r0, =0x000013D4
	ldrh r1, [r5, r0]
	mov r0, #0x80
	tst r0, r1
	beq _0215F36C
	mov r0, #0x93
	b _0215F36E
_0215F36C:
	mov r0, #0x6b
_0215F36E:
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	str r0, [sp, #4]
	ldr r0, [sp, #0xc]
	ldr r1, [sp, #4]
	add r0, #0x38
	str r0, [sp, #0xc]
	lsl r0, r0, #0x10
	asr r6, r0, #0x10
	ldr r0, =0x000011EC
	add r1, #0x16
	add r4, r5, r0
	ldr r0, =0x000008E8
	mov r7, #3
	add r0, r5, r0
	str r0, [sp, #0x20]
	lsl r0, r1, #0x10
	asr r0, r0, #0x10
	str r0, [sp, #0x24]
_0215F394:
	ldr r0, [sp, #4]
	sub r1, r7, #2
	strh r0, [r4, #8]
	ldr r0, [sp, #0x10]
	strh r6, [r4, #0xa]
	cmp r0, r1
	beq _0215F3AA
	ldr r0, [sp, #4]
	strh r0, [r4, #8]
	strh r6, [r4, #0xa]
	b _0215F3BA
_0215F3AA:
	ldr r0, =0x000013C4
	ldr r0, [r5, r0]
	asr r1, r0, #0xc
	ldr r0, [sp, #4]
	sub r0, r0, r1
	strh r0, [r4, #8]
	sub r0, r6, r1
	strh r0, [r4, #0xa]
_0215F3BA:
	sub r1, r7, #3
	beq _0215F3D6
	ldr r0, [sp]
	cmp r1, r0
	bhs _0215F3D6
	ldr r1, [sp, #0x24]
	ldr r0, [sp, #0x20]
	strh r1, [r0, #8]
	sub r1, r6, #5
	strh r1, [r0, #0xa]
	ldr r1, =0x000005C4
	add r1, r5, r1
	bl StageSelectMenu__DrawSpriteAt
_0215F3D6:
	add r6, #0x20
	lsl r0, r6, #0x10
	add r7, r7, #1
	asr r6, r0, #0x10
	add r4, #0xb0
	cmp r7, #5
	bls _0215F394
	ldr r0, =0x000011B4
	mov r6, #0
	add r3, r5, r0
	ldr r0, =0x000013C4
	add r2, r5, r0
	cmp r3, r2
	beq _0215F410
	mov r7, #1
	mov r1, #1
_0215F3F6:
	ldr r0, [sp]
	mov r4, r6
	add r6, r6, #1
	cmp r4, r0
	ldr r0, [r3, #0x74]
	bhs _0215F406
	bic r0, r1
	b _0215F408
_0215F406:
	orr r0, r7
_0215F408:
	str r0, [r3, #0x74]
	add r3, #0xb0
	cmp r3, r2
	bne _0215F3F6
_0215F410:
	ldr r0, =0x00000FA4
	add r4, r5, r0
	ldr r0, =0x000011B4
	add r6, r5, r0
	cmp r4, r6
	beq _0215F42A
_0215F41C:
	mov r0, r4
	add r0, #0x38
	bl AnimatorSprite__DrawFrame
	add r4, #0xb0
	cmp r4, r6
	bne _0215F41C
_0215F42A:
	ldr r0, =0x000011B4
	add r4, r5, r0
	ldr r0, =0x000013C4
	add r6, r5, r0
	cmp r4, r6
	beq _0215F448
	ldr r7, =0x000005C4
_0215F438:
	mov r0, r4
	add r0, #0x38
	add r1, r5, r7
	bl StageSelectMenu__DrawSpriteAt
	add r4, #0xb0
	cmp r4, r6
	bne _0215F438
_0215F448:
	add sp, #0x28
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Shows the choice for a while. Then the menu fades with everything on it or, without a fade in its flags, slides out.
NONMATCH_FUNC void StageSelectMenu__Main_ShowSelection(void)
{
#ifdef NON_MATCHING
    StageSelectMenu *work = GetMenu();
    DrawFadeTask *fade    = NULL;

    StageSelectMenu__IsSkipHeld();

    work->selectionTimer--;
    if (work->selectionTimer > 0)
        return;

    switch (work->selection)
    {
        case STAGESELECTMENU_SELECTION_DECIDED:
            fade = StartExitFade(work, STAGESELECTMENU_FLAG_FADE_ENGINE_A_ON_DECIDE, STAGESELECTMENU_FLAG_FADE_ENGINE_B_ON_DECIDE, STAGESELECTMENU_FLAG_REVERSE_FADE_ON_DECIDE);
            break;

        case STAGESELECTMENU_SELECTION_CANCELLED:
            fade = StartExitFade(work, STAGESELECTMENU_FLAG_FADE_ENGINE_A_ON_CANCEL, STAGESELECTMENU_FLAG_FADE_ENGINE_B_ON_CANCEL, STAGESELECTMENU_FLAG_REVERSE_FADE_ON_CANCEL);
            break;
    }

    if (fade != NULL)
    {
        SetCurrentTaskMainEvent(StageSelectMenu__Main_WaitFade);
        return;
    }

    StageSelectMover__Create(&work->sprites[SPRITE_ZONE_NAME].pos, CURVE_OUT, MOVE_SPEED, ZONE_NAME_OUT_DELAY, ZONE_NAME_X, ZONE_NAME_Y, ZONE_NAME_X, ZONE_NAME_HIDDEN_Y, PRIORITY_MOVER,
                             TASK_GROUP(0));
    StageSelectMover__Create(&work->sprites[SPRITE_ZONE_FRAME].pos, CURVE_OUT, MOVE_SPEED, ZONE_NAME_OUT_DELAY, ZONE_FRAME_X, ZONE_FRAME_Y, ZONE_FRAME_X, ZONE_FRAME_HIDDEN_Y, PRIORITY_MOVER,
                             TASK_GROUP(0));

    for (s32 i = BUTTON_LEFT; i <= BUTTON_RIGHT; i++)
    {
        Vec2Fx16 *position = &work->buttons[i].animator.pos;

        if (i == BUTTON_LEFT)
            StageSelectMover__Create(position, CURVE_OUT, MOVE_SPEED, ARROW_OUT_DELAY, LEFT_ARROW_X, ARROW_Y, LEFT_ARROW_HIDDEN_X, ARROW_Y, PRIORITY_MOVER, TASK_GROUP(0));
        else
            StageSelectMover__Create(position, CURVE_OUT, MOVE_SPEED, ARROW_OUT_DELAY, RIGHT_ARROW_X, ARROW_Y, RIGHT_ARROW_HIDDEN_X, ARROW_Y, PRIORITY_MOVER, TASK_GROUP(0));
    }

    StageSelectMover__Create(&work->buttons[BUTTON_BACK].animator.pos, CURVE_OUT, MOVE_SPEED, 0, BACK_BUTTON_X, BACK_BUTTON_Y, BACK_BUTTON_X, BACK_BUTTON_Y, PRIORITY_MOVER, TASK_GROUP(0));

    work->timer = 0;
    if ((work->flags & STAGESELECTMENU_FLAG_TIME_ATTACK) != 0)
        TimeAttackRankList__SlideOut(&work->rankList);

    SetCurrentTaskMainEvent(StageSelectMenu__Main_WaitSprites);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x18
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r6, r0
	mov r4, #0
	bl StageSelectMenu__IsSkipHeld
	cmp r0, #0
	beq _0215F4AA
	b _0215F4AA
_0215F4AA:
	ldr r0, =0x000013CC
	ldr r1, [r6, r0]
	sub r1, r1, #1
	str r1, [r6, r0]
	ldr r1, =0x000013CC
	ldr r0, [r6, r1]
	cmp r0, #0
	ble _0215F4BC
	b _0215F672
_0215F4BC:
	sub r0, r1, #4
	ldr r0, [r6, r0]
	cmp r0, #1
	beq _0215F4CA
	cmp r0, #2
	beq _0215F522
	b _0215F578
_0215F4CA:
	add r1, #8
	ldrh r1, [r6, r1]
	mov r0, #6
	tst r0, r1
	beq _0215F578
	mov r0, #0x20
	tst r0, r1
	beq _0215F4DE
	mov r0, #5
	b _0215F4E0
_0215F4DE:
	mov r0, #4
_0215F4E0:
	lsl r0, r0, #0x10
	mov r1, #1
	lsr r0, r0, #0x10
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	mov r4, r0
	ldr r0, =0x000013D4
	ldrh r2, [r6, r0]
	mov r0, #2
	mov r3, r2
	and r3, r0
	beq _0215F508
	mov r0, #4
	mov r1, r2
	tst r1, r0
	bne _0215F508
	add r0, #0xfc
	strh r0, [r4, #8]
	b _0215F578
_0215F508:
	cmp r3, #0
	bne _0215F51A
	mov r0, #4
	mov r1, r2
	tst r1, r0
	beq _0215F51A
	lsl r0, r0, #7
	strh r0, [r4, #8]
	b _0215F578
_0215F51A:
	mov r0, #0xc
	bl FadeSysTrack
	b _0215F578
_0215F522:
	add r1, #8
	ldrh r1, [r6, r1]
	mov r0, #0x18
	tst r0, r1
	beq _0215F578
	mov r0, #0x40
	tst r0, r1
	beq _0215F536
	mov r0, #5
	b _0215F538
_0215F536:
	mov r0, #4
_0215F538:
	lsl r0, r0, #0x10
	mov r1, #1
	lsr r0, r0, #0x10
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	mov r4, r0
	ldr r0, =0x000013D4
	ldrh r2, [r6, r0]
	mov r0, #8
	mov r3, r2
	and r3, r0
	beq _0215F560
	mov r0, #0x10
	mov r1, r2
	tst r1, r0
	bne _0215F560
	add r0, #0xf0
	strh r0, [r4, #8]
	b _0215F578
_0215F560:
	cmp r3, #0
	bne _0215F572
	mov r0, #0x10
	mov r1, r2
	tst r1, r0
	beq _0215F572
	lsl r0, r0, #5
	strh r0, [r4, #8]
	b _0215F578
_0215F572:
	mov r0, #0xc
	bl FadeSysTrack
_0215F578:
	cmp r4, #0
	beq _0215F586
	ldr r0, =StageSelectMenu__Main_WaitFade
	bl SetCurrentTaskMainEvent
	add sp, #0x18
	pop {r3, r4, r5, r6, r7, pc}
_0215F586:
	mov r1, #0x28
	str r1, [sp]
	mov r2, #9
	str r2, [sp, #4]
	str r1, [sp, #8]
	mov r1, r2
	sub r1, #0x22
	str r1, [sp, #0xc]
	ldr r1, =0x00003042
	ldr r0, =0x000005C8
	str r1, [sp, #0x10]
	mov r1, #0
	str r1, [sp, #0x14]
	add r0, r6, r0
	ldr r1, =0xFFFFF000
	add r0, #8
	add r2, #0xf7
	mov r3, #0xc
	bl StageSelectMover__Create
	mov r0, #0x20
	str r0, [sp]
	mov r2, #4
	str r2, [sp, #4]
	str r0, [sp, #8]
	mov r0, r2
	sub r0, #0x22
	str r0, [sp, #0xc]
	ldr r0, =0x00003042
	ldr r1, =0xFFFFF000
	str r0, [sp, #0x10]
	mov r0, #0
	str r0, [sp, #0x14]
	ldr r0, =0x00000634
	add r2, #0xfc
	add r0, r6, r0
	mov r3, #0xc
	bl StageSelectMover__Create
	ldr r0, =0x00000FDC
	ldr r7, =0x00003042
	add r5, r6, r0
	mov r4, #1
	add r5, #0xb0
_0215F5DE:
	cmp r4, #1
	ldr r1, =0xFFFFF000
	bne _0215F608
	mov r0, #8
	str r0, [sp]
	str r0, [sp, #4]
	sub r0, #0x20
	str r0, [sp, #8]
	mov r0, #8
	str r0, [sp, #0xc]
	mov r2, #1
	str r7, [sp, #0x10]
	mov r0, #0
	str r0, [sp, #0x14]
	mov r0, r5
	add r0, #8
	lsl r2, r2, #8
	mov r3, #4
	bl StageSelectMover__Create
	b _0215F62E
_0215F608:
	mov r0, #0xf8
	str r0, [sp]
	mov r0, #8
	str r0, [sp, #4]
	mov r0, #0x46
	lsl r0, r0, #2
	str r0, [sp, #8]
	mov r0, #8
	str r0, [sp, #0xc]
	mov r2, #1
	str r7, [sp, #0x10]
	mov r0, #0
	str r0, [sp, #0x14]
	mov r0, r5
	add r0, #8
	lsl r2, r2, #8
	mov r3, #4
	bl StageSelectMover__Create
_0215F62E:
	add r4, r4, #1
	add r5, #0xb0
	cmp r4, #2
	ble _0215F5DE
	mov r0, #0x10
	str r0, [sp]
	mov r2, #0xb0
	str r2, [sp, #4]
	str r0, [sp, #8]
	str r2, [sp, #0xc]
	ldr r0, =0x00003042
	ldr r1, =0xFFFFF000
	str r0, [sp, #0x10]
	ldr r0, =0x00000FE4
	mov r3, #0
	add r0, r6, r0
	add r2, #0x50
	str r3, [sp, #0x14]
	bl StageSelectMover__Create
	ldr r0, =0x000013D8
	mov r1, #0
	str r1, [r6, r0]
	sub r0, r0, #4
	ldrh r1, [r6, r0]
	mov r0, #0x80
	tst r0, r1
	beq _0215F66C
	add r0, r6, #4
	bl TimeAttackRankList__SlideOut
_0215F66C:
	ldr r0, =StageSelectMenu__Main_WaitSprites
	bl SetCurrentTaskMainEvent
_0215F672:
	add sp, #0x18
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenu__Main_WaitFade(void)
{
#ifdef NON_MATCHING
    if (IsDrawFadeTaskFinished())
    {
        StageSelectMenu *work = GetMenu();

        work->assets->selection = work->selection;
        if (work->selection == STAGESELECTMENU_SELECTION_DECIDED && (u16)StageSelectMenu__GetGameStage(work->stage) == STAGE_TUTORIAL)
            work->assets->selection = STAGESELECTMENU_SELECTION_DECIDED_TUTORIAL;

        DestroyDrawFadeTask();
        DestroyCurrentTask();
    }
#else
    // clang-format off
	push {r4, lr}
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _0215F6EC
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =0x000013C8
	ldr r1, [r4, #0]
	ldr r2, [r4, r0]
	add r1, #0x94
	str r2, [r1]
	ldr r1, [r4, r0]
	cmp r1, #1
	bne _0215F6E4
	add r0, #0x18
	ldr r0, [r4, r0]
	bl StageSelectMenu__GetGameStage
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	cmp r0, #2
	bne _0215F6E4
	ldr r0, [r4, #0]
	mov r1, #3
	add r0, #0x94
	str r1, [r0]
_0215F6E4:
	bl DestroyDrawFadeTask
	bl DestroyCurrentTask
_0215F6EC:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenu__Main_WaitSprites(void)
{
#ifdef NON_MATCHING
    StageSelectMenu *work = GetMenu();

    StageSelectMenu__IsSkipHeld();

    work->timer++;
    if (work->timer >= SLIDE_OUT_WAIT)
    {
        work->timer = 0;
        SetCurrentTaskMainEvent(StageSelectMenu__Main_SlideOut);
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl StageSelectMenu__IsSkipHeld
	cmp r0, #0
	beq _0215F70E
	b _0215F70E
_0215F70E:
	ldr r0, =0x000013D8
	ldr r1, [r4, r0]
	add r1, r1, #1
	str r1, [r4, r0]
	ldr r0, =0x000013D8
	ldr r1, [r4, r0]
	cmp r1, #0x1c
	blt _0215F728
	mov r1, #0
	str r1, [r4, r0]
	ldr r0, =StageSelectMenu__Main_SlideOut
	bl SetCurrentTaskMainEvent
_0215F728:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenu__Main_SlideOut(void)
{
#ifdef NON_MATCHING
    StageSelectMenu *work = GetMenu();

    StageSelectMenu__IsSkipHeld();

    work->timer++;
    if (work->timer > SLIDE_DURATION)
    {
        if (work->useEngineB != GRAPHICS_ENGINE_B)
            GX_SetVisiblePlane(GX_PLANEMASK_BG3);
        else
            GXS_SetVisiblePlane(GX_PLANEMASK_BG3);

        if ((work->flags & STAGESELECTMENU_FLAG_TIME_ATTACK) == 0)
        {
            work->assets->selection = work->selection;
            DestroyCurrentTask();
        }
        else
        {
            SetCurrentTaskMainEvent(StageSelectMenu__Main_WaitRankList);
        }
    }

    work->scroll.y = TweenValue(0, HW_LCD_HEIGHT, FX32_FROM_WHOLE(work->timer) / SLIDE_DURATION, CURVE_OUT);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl StageSelectMenu__IsSkipHeld
	cmp r0, #0
	beq _0215F74E
	b _0215F74E
_0215F74E:
	ldr r0, =0x000013D8
	ldr r1, [r4, r0]
	add r1, r1, #1
	str r1, [r4, r0]
	ldr r0, =0x000013D8
	ldr r1, [r4, r0]
	cmp r1, #0x10
	ble _0215F7A4
	sub r0, #8
	ldr r0, [r4, r0]
	cmp r0, #1
	ldr r0, =0xFFFFE0FF
	beq _0215F778
	mov r2, #1
	lsl r2, r2, #0x1a
	ldr r1, [r2, #0]
	and r1, r0
	lsr r0, r2, #0xf
	orr r0, r1
	str r0, [r2]
	b _0215F784
_0215F778:
	ldr r2, =0x04001000
	ldr r1, [r2, #0]
	and r1, r0
	lsr r0, r2, #0xf
	orr r0, r1
	str r0, [r2]
_0215F784:
	ldr r0, =0x000013D4
	mov r1, #0x80
	ldrh r2, [r4, r0]
	tst r1, r2
	bne _0215F79E
	sub r0, #0xc
	ldr r1, [r4, r0]
	ldr r0, [r4, #0]
	add r0, #0x94
	str r1, [r0]
	bl DestroyCurrentTask
	b _0215F7A4
_0215F79E:
	ldr r0, =StageSelectMenu__Main_WaitRankList
	bl SetCurrentTaskMainEvent
_0215F7A4:
	ldr r2, =0x000013D8
	mov r0, #0
	ldr r2, [r4, r2]
	mov r1, #0xc0
	lsl r3, r2, #0xc
	asr r2, r3, #3
	lsr r2, r2, #0x1c
	add r2, r3, r2
	lsl r2, r2, #0xc
	ldr r3, =0xFFFFF000
	asr r2, r2, #0x10
	bl TweenValue
	ldr r1, =0x000005C6
	strh r0, [r4, r1]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenu__Main_WaitRankList(void)
{
#ifdef NON_MATCHING
    StageSelectMenu *work = GetMenu();

    if (TimeAttackRankList__IsHidden(&work->rankList))
    {
        work->assets->selection = work->selection;
        DestroyCurrentTask();
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	add r0, r4, #4
	bl TimeAttackRankList__IsHidden
	cmp r0, #0
	beq _0215F808
	ldr r0, =0x000013C8
	ldr r1, [r4, r0]
	ldr r0, [r4, #0]
	add r0, #0x94
	str r1, [r0]
	bl DestroyCurrentTask
_0215F808:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenuPicture__Main_FadeIn(void)
{
#ifdef NON_MATCHING
    StageSelectMenuPicture *work = TaskGetWorkCurrent(StageSelectMenuPicture);

    if (StageSelectMenu__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    u32 zone = StageSelectMenu__GetZone(GetMenu()->stage);
    if (work->zone != zone)
        SetCurrentTaskMainEvent(StageSelectMenuPicture__Main_FadeOut);

    work->alpha += PICTURE_FADE_IN_SPEED;
    if (work->alpha > FX32_FROM_WHOLE(BLEND_MAX))
        work->alpha = FX32_FROM_WHOLE(BLEND_MAX);

    SetPictureAlpha(work);

    if (work->alpha == FX32_FROM_WHOLE(BLEND_MAX))
        SetCurrentTaskMainEvent(StageSelectMenuPicture__Main_Wait);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215F82A
	bl DestroyCurrentTask
	pop {r4, r5, r6, pc}
_0215F82A:
	bl GetTaskWork_
	ldr r1, =0x000013E0
	ldr r0, [r0, r1]
	bl StageSelectMenu__GetZone
	ldr r1, [r4, #0]
	cmp r1, r0
	beq _0215F842
	ldr r0, =StageSelectMenuPicture__Main_FadeOut
	bl SetCurrentTaskMainEvent
_0215F842:
	mov r0, #2
	ldr r1, [r4, #4]
	lsl r0, r0, #0xa
	add r2, r1, r0
	lsl r1, r0, #5
	str r2, [r4, #4]
	cmp r2, r1
	ble _0215F856
	lsl r0, r0, #5
	str r0, [r4, #4]
_0215F856:
	ldr r0, [r4, #4]
	ldr r2, =VRAMSystem__GFXControl
	asr r3, r0, #0xc
	ldr r0, [r4, #8]
	mov r5, #0x1f
	lsl r0, r0, #2
	ldr r1, [r2, r0]
	ldrh r0, [r1, #0x22]
	bic r0, r5
	lsl r5, r3, #0x10
	lsr r6, r5, #0x10
	mov r5, #0x1f
	and r5, r6
	orr r0, r5
	strh r0, [r1, #0x22]
	ldr r0, [r4, #8]
	lsl r0, r0, #2
	ldr r1, [r2, r0]
	ldr r0, =0xFFFFE0FF
	ldrh r2, [r1, #0x22]
	and r0, r2
	mov r2, #0x10
	sub r3, r2, r3
	lsl r3, r3, #0x10
	lsr r3, r3, #0x10
	lsl r3, r3, #0x1b
	lsr r3, r3, #0x13
	orr r0, r3
	strh r0, [r1, #0x22]
	ldr r1, [r4, #4]
	lsl r0, r2, #0xc
	cmp r1, r0
	bne _0215F89E
	ldr r0, =StageSelectMenuPicture__Main_Wait
	bl SetCurrentTaskMainEvent
_0215F89E:
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Once it can't be seen, the picture changes to that of the new zone.
NONMATCH_FUNC void StageSelectMenuPicture__Main_FadeOut(void)
{
#ifdef NON_MATCHING
    StageSelectMenuPicture *work = TaskGetWorkCurrent(StageSelectMenuPicture);

    if (StageSelectMenu__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageSelectMenu *menu = GetMenu();
    u32 zone              = StageSelectMenu__GetZone(menu->stage);

    if (work->zone == zone)
        SetCurrentTaskMainEvent(StageSelectMenuPicture__Main_FadeIn);

    work->alpha -= PICTURE_FADE_OUT_SPEED;
    if (work->alpha < 0)
        work->alpha = 0;

    SetPictureAlpha(work);

    if (work->alpha == 0)
    {
        AnimatorSprite *aniNumber = &menu->sprites[SPRITE_ZONE_NUMBER];
        AnimatorSprite *aniTitle  = &menu->sprites[SPRITE_ZONE_TITLE];

        work->zone = zone;
        AnimatorSprite__SetAnimation(&menu->sprites[SPRITE_ZONE_PICTURE], StageSelectMenu__zoneAnims[zone - 1].picture);

        if ((menu->flags & STAGESELECTMENU_FLAG_TIME_ATTACK) == 0)
        {
            AnimatorSprite__SetAnimation(aniNumber, ANI_ZONE_NUMBER + zone);

            if (zone < ZONE_HIDDEN_ISLAND_1 || zone == ZONE_HIDDEN_ISLAND_4)
                AnimatorSprite__SetAnimation(aniTitle, ANI_ZONE_TITLE);
            else
                AnimatorSprite__SetAnimation(aniTitle, ANI_ZONE_TITLE_EXTRA);

            if (zone == ZONE_TUTORIAL)
            {
                aniNumber->flags |= ANIMATOR_FLAG_DISABLE_DRAW;
                aniTitle->flags |= ANIMATOR_FLAG_DISABLE_DRAW;
            }
            else
            {
                aniNumber->flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
                aniTitle->flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
            }
        }

        SetCurrentTaskMainEvent(StageSelectMenuPicture__Main_FadeIn);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215F8CE
	bl DestroyCurrentTask
	pop {r3, r4, r5, r6, r7, pc}
_0215F8CE:
	bl GetTaskWork_
	mov r5, r0
	ldr r0, =0x000013E0
	ldr r0, [r5, r0]
	bl StageSelectMenu__GetZone
	mov r6, r0
	ldr r0, [r4, #0]
	cmp r0, r6
	bne _0215F8EA
	ldr r0, =StageSelectMenuPicture__Main_FadeIn
	bl SetCurrentTaskMainEvent
_0215F8EA:
	mov r0, #2
	ldr r1, [r4, #4]
	lsl r0, r0, #0xc
	sub r0, r1, r0
	str r0, [r4, #4]
	bpl _0215F8FA
	mov r0, #0
	str r0, [r4, #4]
_0215F8FA:
	ldr r0, [r4, #4]
	asr r3, r0, #0xc
	ldr r0, [r4, #8]
	lsl r1, r0, #2
	ldr r0, =VRAMSystem__GFXControl
	ldr r7, [r0, r1]
	mov r0, #0x1f
	ldrh r2, [r7, #0x22]
	bic r2, r0
	lsl r0, r3, #0x10
	lsr r1, r0, #0x10
	mov r0, #0x1f
	and r0, r1
	orr r0, r2
	strh r0, [r7, #0x22]
	ldr r0, [r4, #8]
	lsl r1, r0, #2
	ldr r0, =VRAMSystem__GFXControl
	ldr r1, [r0, r1]
	ldr r0, =0xFFFFE0FF
	ldrh r2, [r1, #0x22]
	and r0, r2
	mov r2, #0x10
	sub r2, r2, r3
	lsl r2, r2, #0x10
	lsr r2, r2, #0x10
	lsl r2, r2, #0x1b
	lsr r2, r2, #0x13
	orr r0, r2
	strh r0, [r1, #0x22]
	ldr r0, [r4, #4]
	cmp r0, #0
	bne _0215F9BE
	ldr r1, =0x0217DB9F
	lsl r2, r6, #1
	mov r0, #0x69
	lsl r0, r0, #4
	ldrb r1, [r1, r2]
	add r0, r5, r0
	str r6, [r4]
	bl AnimatorSprite__SetAnimation
	ldr r0, =0x000013D4
	ldrh r1, [r5, r0]
	mov r0, #0x80
	tst r0, r1
	bne _0215F9B8
	mov r1, r6
	mov r0, #0x82
	add r1, #0x60
	lsl r0, r0, #4
	lsl r1, r1, #0x10
	add r0, r5, r0
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	cmp r6, #0xa
	blo _0215F972
	cmp r6, #0xd
	bne _0215F97E
_0215F972:
	ldr r0, =0x00000884
	mov r1, #0x5f
	add r0, r5, r0
	bl AnimatorSprite__SetAnimation
	b _0215F988
_0215F97E:
	ldr r0, =0x00000884
	mov r1, #0x60
	add r0, r5, r0
	bl AnimatorSprite__SetAnimation
_0215F988:
	cmp r6, #9
	ldr r2, =0x0000085C
	bne _0215F9A4
	ldr r0, [r5, r2]
	mov r1, #1
	orr r0, r1
	str r0, [r5, r2]
	mov r0, r2
	add r0, #0x64
	ldr r0, [r5, r0]
	add r2, #0x64
	orr r0, r1
	str r0, [r5, r2]
	b _0215F9B8
_0215F9A4:
	ldr r0, [r5, r2]
	mov r1, #1
	bic r0, r1
	str r0, [r5, r2]
	mov r0, r2
	add r0, #0x64
	ldr r0, [r5, r0]
	add r2, #0x64
	bic r0, r1
	str r0, [r5, r2]
_0215F9B8:
	ldr r0, =StageSelectMenuPicture__Main_FadeIn
	bl SetCurrentTaskMainEvent
_0215F9BE:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMenuPicture__Main_Wait(void)
{
#ifdef NON_MATCHING
    StageSelectMenuPicture *work = TaskGetWorkCurrent(StageSelectMenuPicture);

    if (StageSelectMenu__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageSelectMenu *menu = GetMenu();
    u32 zone              = StageSelectMenu__GetZone(menu->stage);

    if (work->zone != zone)
    {
        AnimatorSprite__SetAnimation(&menu->sprites[SPRITE_ZONE_NAME], StageSelectMenu__zoneAnims[zone - 1].name);
        SetCurrentTaskMainEvent(StageSelectMenuPicture__Main_FadeOut);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	bl GetCurrentTaskWork_
	mov r5, r0
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215F9FA
	bl DestroyCurrentTask
	pop {r3, r4, r5, pc}
_0215F9FA:
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =0x000013E0
	ldr r0, [r4, r0]
	bl StageSelectMenu__GetZone
	mov r1, r0
	ldr r0, [r5, #0]
	cmp r0, r1
	beq _0215FA24
	lsl r2, r1, #1
	ldr r1, =0x0217DB9E
	ldr r0, =0x000005C8
	ldrb r1, [r1, r2]
	add r0, r4, r0
	bl AnimatorSprite__SetAnimation
	ldr r0, =StageSelectMenuPicture__Main_FadeOut
	bl SetCurrentTaskMainEvent
_0215FA24:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void StageSelectMover__Main(void)
{
#ifdef NON_MATCHING
    StageSelectMover *work = TaskGetWorkCurrent(StageSelectMover);

    if (StageSelectMenu__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    if (work->progress >= FLOAT_TO_FX32(1.0))
    {
        work->position->x = FX32_TO_WHOLE(work->end.x);
        work->position->y = FX32_TO_WHOLE(work->end.y);
        DestroyCurrentTask();
        return;
    }

    Vec2Fx32 position;
    TweenVec2(&position, &work->start, &work->end, work->progress, work->curve);
    work->position->x = FX32_TO_WHOLE(position.x);
    work->position->y = FX32_TO_WHOLE(position.y);

    if (work->delay != 0)
        work->delay--;
    else
        work->progress += work->speed;

    StageSelectMenu__IsSkipHeld();
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0xc
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, =StageSelectMenu__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215FA56
	bl DestroyCurrentTask
	add sp, #0xc
	pop {r3, r4, pc}
_0215FA56:
	mov r0, #0x1a
	ldrsh r3, [r4, r0]
	mov r0, #1
	lsl r0, r0, #0xc
	cmp r3, r0
	blt _0215FA7A
	ldr r0, [r4, #0x10]
	asr r1, r0, #0xc
	ldr r0, [r4, #0]
	strh r1, [r0]
	ldr r0, [r4, #0x14]
	asr r1, r0, #0xc
	ldr r0, [r4, #0]
	strh r1, [r0, #2]
	bl DestroyCurrentTask
	add sp, #0xc
	pop {r3, r4, pc}
_0215FA7A:
	mov r0, #0x18
	ldrsh r0, [r4, r0]
	mov r1, r4
	mov r2, r4
	str r0, [sp]
	add r0, sp, #4
	add r1, #8
	add r2, #0x10
	bl TweenVec2
	ldr r0, [sp, #4]
	asr r1, r0, #0xc
	ldr r0, [r4, #0]
	strh r1, [r0]
	ldr r0, [sp, #8]
	asr r1, r0, #0xc
	ldr r0, [r4, #0]
	strh r1, [r0, #2]
	ldrh r0, [r4, #4]
	cmp r0, #0
	beq _0215FAAA
	sub r0, r0, #1
	strh r0, [r4, #4]
	b _0215FAB6
_0215FAAA:
	mov r0, #0x1a
	ldrsh r1, [r4, r0]
	mov r0, #0x1c
	ldrsh r0, [r4, r0]
	add r0, r1, r0
	strh r0, [r4, #0x1a]
_0215FAB6:
	bl StageSelectMenu__IsSkipHeld
	add sp, #0xc
	pop {r3, r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The only act of the tutorial and of the final boss, and that of the hidden islands and the races, say something else.
NONMATCH_FUNC void StageSelectMenu__SetFirstActAnims(StageSelectMenu *work, u32 zone)
{
#ifdef NON_MATCHING
    StageSelectMenuButton *button = &work->buttons[BUTTON_ACT_1];

    if (zone == ZONE_FINAL_BOSS || zone == ZONE_TUTORIAL)
        StageSelectMenu__SetButtonAnims(button, 34, 36, 35);
    else if (zone > ZONE_TUTORIAL)
        StageSelectMenu__SetButtonAnims(button, 49, 51, 50);
    else
        StageSelectMenu__SetButtonAnims(button, 28, 30, 29);
#else
    // clang-format off
	push {r3, lr}
	mov r2, r1
	sub r2, #8
	cmp r2, #1
	bhi _0215FADE
	ldr r1, =0x000011B4
	mov r2, #0x24
	add r0, r0, r1
	mov r1, #0x22
	mov r3, #0x23
	bl StageSelectMenu__SetButtonAnims
	pop {r3, pc}
_0215FADE:
	cmp r1, #9
	ldr r1, =0x000011B4
	bls _0215FAF2
	add r0, r0, r1
	mov r1, #0x31
	mov r2, #0x33
	mov r3, #0x32
	bl StageSelectMenu__SetButtonAnims
	pop {r3, pc}
_0215FAF2:
	add r0, r0, r1
	mov r1, #0x1c
	mov r2, #0x1e
	mov r3, #0x1d
	bl StageSelectMenu__SetButtonAnims
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>
