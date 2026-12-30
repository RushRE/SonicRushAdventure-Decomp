#include <menu/vsStageSelectMenu.h>
#include <menu/vsLobbyMenu.h>
#include <menu/stageClear.h>
#include <game/audio/audioSystem.h>
#include <game/audio/sysSound.h>
#include <game/file/archiveFile.h>
#include <game/game/gameState.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/sprite.h>
#include <game/graphics/spriteUnknown.h>
#include <game/input/padInput.h>
#include <game/input/touchField.h>
#include <game/input/touchInput.h>
#include <game/network/vsRoomManager.h>
#include <game/stage/stageAssets.h>
#include <game/system/allocator.h>
#include <game/system/task.h>
#include <game/text/fontWindowFrame.h>

// --------------------
// CONSTANTS
// --------------------

#define SPRITE_COUNT       12
#define TOUCH_AREA_COUNT   5
#define TASK_COUNT         3
#define RACE_STAGE_COUNT   17 // stages a race can be run on, each act by itself
#define RING_STAGE_COUNT   4
#define RACE_ZONE_COUNT    10 // entries of the list of a race
#define RING_ZONE_COUNT    4
#define RACE_BUTTON_COUNT  3  // act 1, act 2 and back
#define RING_BUTTON_COUNT  2  // the stage and back
#define ZONE_WITH_ACTS_END 7  // the zones before this one have two acts
#define ZONE_SLOT_COUNT    12

#define PRIORITY_MAIN    (TASK_PRIORITY_UPDATE_LIST_START + 0x3041)
#define PRIORITY_ANIMATE (TASK_PRIORITY_UPDATE_LIST_START + 0x3002)
#define PRIORITY_DRAW    (TASK_PRIORITY_UPDATE_LIST_START + 0x3081)

#define SCALE_ONE        FLOAT_TO_FX32(1.0)
#define ARROW_STEP       FLOAT_TO_FX32(0.5)
#define ARROW_END        FLOAT_TO_FX32(2.0)

#define OPEN_TIME          12  // frames the window takes to open and to close
#define SHOW_CHOICE_TIME   32  // frames the chosen button is shown
#define SHOW_STAGE_TIME    120 // frames the stage is shown, or goes by at random
#define RELEASE_SOUND_TIME 32  // frames of loading before the menu's sounds are released
#define TRACK_FADE_TIME    32

#define WINDOW_X         3 // tiles
#define WINDOW_Y         4
#define WINDOW_WIDTH     26
#define WINDOW_HEIGHT    14
#define WINDOW_PRIORITY  1
#define WINDOW_ORDER     31
#define WINDOW_PALETTE   9
#define WINDOW_PIVOT_X   0x68
#define WINDOW_PIVOT_Y   0x38

#define ARROW_LEFT_X      0x1E
#define ARROW_RIGHT_X     0xE2

#define SELECTED_OFFSET_X 6 // of the text of the back button from its sprite
#define SELECTED_OFFSET_Y 10

#define RANDOM_SEQARC    37 // the sound while the stage goes by at random
#define RANDOM_SEQ       5
#define SYS_SFX_STAGE    6

#define SELECTED_COLOR   GX_RGB(0, 5, 9)
#define SELECTED_COLOR_ID 8
#define PALETTE_ROWS_ENGINE_B 16

#define LOBBY_FLAG_SYNC 3

// What the lobby is told with VSLobbyMenu__SetStatus
#define LOBBY_MESSAGE_NONE         2
#define LOBBY_MESSAGE_GUEST_WAIT   6
#define LOBBY_MESSAGE_RING_STAGE   7
#define LOBBY_MESSAGE_RACE_ACT1    9
#define LOBBY_MESSAGE_RACE_ACT2    10
#define LOBBY_MESSAGE_BACK         11
#define LOBBY_MESSAGE_RACE_ZONE    12

// --------------------
// ENUMS
// --------------------

// VSStageSelectMenu.flags
enum VSStageSelectDrawFlags_
{
    DRAW_FLAG_ANIMATE = 1 << 0,
    DRAW_FLAG_WINDOW  = 1 << 1,
    DRAW_FLAG_SPRITES = 1 << 2,
};

// Sprites, as in VSStageSelectMenu__SpriteInfo
enum VSStageSelectSprite_
{
    SPRITE_STAGE_NAME,
    SPRITE_STAGE_PICTURE,
    SPRITE_BUTTON_1,
    SPRITE_BUTTON_2,
    SPRITE_BUTTON_3,
    SPRITE_CURSOR_1,
    SPRITE_CURSOR_2,
    SPRITE_ARROW,
    SPRITE_HOST_CHOICE,
    SPRITE_TITLE,
    SPRITE_WAIT_1,
    SPRITE_WAIT_2,
};

// --------------------
// STRUCTS
// --------------------

typedef struct VSStageSelectMenuState_
{
    VSStageSelectMenuStatus status;
    u8 cursorZone;   // place in the list
    u8 cursorButton; // act, or back
    u8 zoneCount;
    u8 buttonCount;
    u8 actCount; // of the zone of the cursor
    u8 unused[3];
    fx16 arrowPos;
    fx16 arrowStep;
    VSStageSelectMenuFlags flags;
    u8 acts[ZONE_SLOT_COUNT]; // acts that can be chosen of each zone
} VSStageSelectMenuState;

typedef struct VSStageSelectMenuAssets_
{
    void *archive;
    void *sprMenu;
    void *sprText;
    void *sprArrow;
} VSStageSelectMenuAssets;

typedef struct VSStageSelectMenuSprites_
{
    AnimatorSprite animators[SPRITE_COUNT];
    TouchArea touchAreas[TOUCH_AREA_COUNT];
} VSStageSelectMenuSprites;

typedef struct VSStageSelectMenuWindow_
{
    FontWindowFrame frame;
    s16 scaleX;
    s16 scaleY;
} VSStageSelectMenuWindow;

struct VSStageSelect_;
typedef void (*VSStageSelectState)(struct VSStageSelect_ *work);

typedef struct VSStageSelect_
{
    Task *tasks[TASK_COUNT];
    VSStageSelectState state;
    u32 timer;
    u16 flags;
    BOOL cancelled;
    BOOL loading;
    VSStageSelectMenuState menu;
    VSStageSelectMenuAssets assets;
    VSStageSelectMenuSprites sprites;
    VSStageSelectMenuWindow window;
    NNSSndHandle *sndHandle;
} VSStageSelect;

typedef struct VSStageSelectSpriteInfo_
{
    u16 file; // member of VSStageSelectMenuAssets
    u16 anim;
    s16 x;
    s16 y;
    u8 paletteRow;
    u8 oamPriority;
    u8 oamOrder;
} VSStageSelectSpriteInfo;

typedef struct VSStageSelectTouchInfo_
{
    u16 sprite;
    HitboxRect hitbox;
} VSStageSelectTouchInfo;

// --------------------
// VARIABLES
// --------------------

static VSStageSelect *VSStageSelect__sVars;

static const u8 VSStageSelectMenu__RingActs[RING_STAGE_COUNT]   = { 0, 0, 0, 0 };
static const u8 VSStageSelectMenu__RingAnims[RING_ZONE_COUNT]   = { 14, 15, 16, 17 };
static const u8 VSStageSelectMenu__RingStages[RING_STAGE_COUNT] = { 0, 1, 2, 3 };
static const u8 VSStageSelectMenu__RaceAnims[RACE_ZONE_COUNT]   = { 14, 15, 16, 17, 18, 19, 20, 23, 24, 25 };
static const u8 VSStageSelectMenu__RaceStages[RACE_STAGE_COUNT] = { 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 8, 9 };
static const u8 VSStageSelectMenu__RaceActs[RACE_STAGE_COUNT]   = { 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 0, 0 };

static const Vec2Fx16 VSStageSelectMenu__GuestPositions[SPRITE_COUNT] = {
    { 0x28, 0x3B }, { 0x20, 0x36 }, { 0x5A, 0x62 }, { 0x5A, 0x62 }, { 0, 0 },       { 0, 0 },
    { 0, 0 },       { 0, 0 },       { 0, 0 },       { 0x80, 0x9F }, { 0x2C, 0x9E }, { 0xD4, 0x9E },
};

static const VSStageSelectTouchInfo VSStageSelectMenu__TouchInfo[TOUCH_AREA_COUNT] = {
    { SPRITE_ARROW, { -16, -14, -1, 12 } },   { SPRITE_ARROW, { 1, -14, 16, 12 } },     { SPRITE_BUTTON_1, { 1, 0, 82, 26 } },
    { SPRITE_BUTTON_2, { 1, 0, 82, 26 } },    { SPRITE_BUTTON_3, { 0, 1, 144, 26 } },
};

static const VSStageSelectSpriteInfo VSStageSelectMenu__SpriteInfo[SPRITE_COUNT] = {
    { 1, 14, 0x28, 0x35, 1, 1, 3 },   { 1, 21, 0x20, 0x30, 2, 1, 4 },    { 1, 0, 0x5A, 0x56, 5, 1, 1 },  { 1, 3, 0x5A, 0x6E, 6, 1, 1 },
    { 2, 0, 0x38, 0x90, 7, 1, 1 },    { 1, 6, 0, 0, 8, 1, 2 },           { 1, 7, 0, 0, 12, 1, 2 },       { 3, 2, 0, 0x3E, 3, 1, 2 },
    { 0xFFFF, 0, 0x60, 0x60, 4, 1, 0 }, { 2, 3, 0, 0, 10, 1, 2 },        { 1, 27, 0, 0, 11, 1, 1 },      { 1, 27, 0, 0, 11, 1, 1 },
};

static const char aDmasVsDeuBac_0[] = "/dmas_vs_deu.bac";
static const char aDmasVsItaBac_0[] = "/dmas_vs_ita.bac";
static const char aDmasVsSpaBac_0[] = "/dmas_vs_spa.bac";
static const char aDmasVsJpnBac_0[] = "/dmas_vs_jpn.bac";
static const char aDmasVsEngBac_0[] = "/dmas_vs_eng.bac";
static const char aDmasVsFraBac_0[] = "/dmas_vs_fra.bac";

// by OSLanguage
static const char *VSStageSelectMenu__TextSpriteFiles[] = {
    aDmasVsJpnBac_0, aDmasVsEngBac_0, aDmasVsFraBac_0, aDmasVsDeuBac_0, aDmasVsItaBac_0, aDmasVsSpaBac_0,
};

static const char aNarcDmasVsNarc_0[] = "/narc/dmas_vs.narc";
static const char aDmasVsBac_0[]      = "/dmas_vs.bac";
static const char aDmasVsArrowBac[]   = "/dmas_vs_arrow.bac";

// --------------------
// FUNCTION DECLS
// --------------------

static void VSStageSelectMenu__SetState(VSStageSelect *work, VSStageSelectState state);
static void VSStageSelectMenu__Init(VSStageSelect *work);
static void VSStageSelectMenu__Free(VSStageSelect *work);
static void VSStageSelectMenuState__Init(VSStageSelectMenuState *menu);
static void VSStageSelectMenuState__Release(VSStageSelectMenuState *menu);
static void VSStageSelectMenuState__StopArrow(VSStageSelectMenuState *menu);
static void VSStageSelectMenu__LoadAssets(VSStageSelectMenuAssets *assets);
static void VSStageSelectMenu__ReleaseAssets(VSStageSelectMenuAssets *assets);
static void VSStageSelectMenu__InitSprites(VSStageSelectMenuSprites *sprites, VSStageSelectMenuAssets *assets);
static void VSStageSelectMenu__ReleaseSprites(VSStageSelectMenuSprites *sprites);
static void VSStageSelectMenu__InitSpritesGuest(VSStageSelectMenuSprites *sprites);
static void VSStageSelectMenu__InitWindow(VSStageSelectMenuWindow *window);
static void VSStageSelectMenu__ReleaseWindow(VSStageSelectMenuWindow *window);
static void VSStageSelectMenu__Animate(VSStageSelect *work);
static void VSStageSelectMenu__Draw(VSStageSelect *work);
static void VSStageSelectMenu__State_Init(VSStageSelect *work);
static void VSStageSelectMenu__State_Open(VSStageSelect *work);
static void VSStageSelectMenu__State_Choose(VSStageSelect *work);
static void VSStageSelectMenu__State_ShowChoice(VSStageSelect *work);
static void VSStageSelectMenu__State_Close(VSStageSelect *work);
static void VSStageSelectMenu__State_Closed(VSStageSelect *work);
static void VSStageSelectMenu__State_AwaitHost(VSStageSelect *work);
static void VSStageSelectMenu__State_ShowStage(VSStageSelect *work);
static void VSStageSelectMenu__State_AwaitSync(VSStageSelect *work);
static void VSStageSelectMenu__State_AwaitSend(VSStageSelect *work);
static void VSStageSelectMenu__State_AwaitReady(VSStageSelect *work);
static void VSStageSelectMenu__State_StartLoading(VSStageSelect *work);
static void VSStageSelectMenu__State_LoadCommon(VSStageSelect *work);
static void VSStageSelectMenu__State_AwaitPartner1(VSStageSelect *work);
static void VSStageSelectMenu__State_AwaitPartner2(VSStageSelect *work);
static void VSStageSelectMenu__State_StartStageLoad(VSStageSelect *work);
static void VSStageSelectMenu__State_ReleaseSounds(VSStageSelect *work);
static void VSStageSelectMenu__State_LoadStage(VSStageSelect *work);
static void VSStageSelectMenu__State_AwaitStart(VSStageSelect *work);
static u32 VSStageSelectMenu__GetStageAnim(u32 zone);
static BOOL VSStageSelectMenu__IsRace(void);
static BOOL VSStageSelectMenu__HasActs(u32 zone);
static void VSStageSelectMenu__Main1(void);
static void VSStageSelectMenu__Main2(void);
static void VSStageSelectMenu__Main3(void);

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
// Makes the menu's work, without showing it.
NONMATCH_FUNC void VSStageSelectMenu__Alloc(void)
{
#ifdef NON_MATCHING
    VSStageSelect__sVars = HeapAllocHead(HEAP_SYSTEM, sizeof(VSStageSelect));
    VSStageSelectMenu__Init(VSStageSelect__sVars);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =0x00000658
	bl _AllocHeadHEAP_SYSTEM
	ldr r1, =VSStageSelect__sVars
	str r0, [r1]
	bl VSStageSelectMenu__Init
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Frees what VSStageSelectMenu__Alloc made.
NONMATCH_FUNC void VSStageSelectMenu__Release(void)
{
#ifdef NON_MATCHING
    VSStageSelectMenu__Free(VSStageSelect__sVars);
    HeapFree(HEAP_SYSTEM, VSStageSelect__sVars);
    VSStageSelect__sVars = NULL;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSStageSelect__sVars
	ldr r0, [r0, #0]
	bl VSStageSelectMenu__Free
	ldr r0, =VSStageSelect__sVars
	ldr r0, [r0, #0]
	bl _FreeHEAP_SYSTEM
	ldr r0, =VSStageSelect__sVars
	mov r1, #0
	str r1, [r0]
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Shows the menu. flags says who chooses the stage.
NONMATCH_FUNC void VSStageSelectMenu__Create(VSStageSelectMenuFlags flags)
{
#ifdef NON_MATCHING
    VSStageSelect *work          = VSStageSelect__sVars;
    VSStageSelectMenuState *menu = &work->menu;
    u32 i;
    u32 mask;

    if (work->cancelled)
    {
        menu->status = VSSTAGESELECTMENU_STATUS_ABORTED;
        return;
    }

    if ((flags & VSSTAGESELECTMENU_FLAG_GUEST) == 0 && VSLobbyMenu__IsTimeUp())
    {
        VSLobbyMenu__SetStatus(LOBBY_MESSAGE_BACK, 0);
        menu->status = VSSTAGESELECTMENU_STATUS_CLOSED;
        return;
    }

    if ((flags & VSSTAGESELECTMENU_FLAG_GUEST) != 0)
        VSStageSelectMenuState__StopArrow(&work->menu);

    work->tasks[0] = TaskCreateNoWork(VSStageSelectMenu__Main1, NULL, TASK_FLAG_NONE, 0, PRIORITY_MAIN, TASK_GROUP(0), "VSStageSelect1");
    work->tasks[1] = TaskCreateNoWork(VSStageSelectMenu__Main2, NULL, TASK_FLAG_NONE, 0, PRIORITY_ANIMATE, TASK_GROUP(0), "VSStageSelect2");
    work->tasks[2] = TaskCreateNoWork(VSStageSelectMenu__Main3, NULL, TASK_FLAG_NONE, 0, PRIORITY_DRAW, TASK_GROUP(0), "VSStageSelect3");
    VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Init);

    menu->status       = VSSTAGESELECTMENU_STATUS_ACTIVE;
    menu->flags        = flags;
    menu->arrowPos     = 0;
    menu->cursorZone   = 0;
    menu->cursorButton = 0;

    mask = VSLobbyMenu__GetAllowedStages();
    if (VSStageSelectMenu__IsRace())
    {
        menu->zoneCount   = RACE_ZONE_COUNT;
        menu->buttonCount = RACE_BUTTON_COUNT;
        for (i = 0; i < RACE_STAGE_COUNT; i++)
        {
            if (((1 << i) & mask) != 0)
                menu->acts[VSStageSelectMenu__RaceStages[i]]++;
        }
    }
    else
    {
        menu->zoneCount   = RING_ZONE_COUNT;
        menu->buttonCount = RING_BUTTON_COUNT;
        for (i = 0; i < RING_STAGE_COUNT; i++)
        {
            if (((1 << i) & mask) != 0)
                menu->acts[VSStageSelectMenu__RingStages[i]]++;
        }
    }

    menu->actCount = menu->acts[menu->cursorZone];
    if (menu->acts[menu->cursorZone] == 0)
    {
        do
        {
            if (menu->cursorZone < menu->zoneCount - 1)
                menu->cursorZone++;
            else
                menu->cursorZone = 0;
        } while (menu->acts[menu->cursorZone] == 0);
    }
    menu->actCount = menu->acts[menu->cursorZone];
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r6, r0
	ldr r0, =VSStageSelect__sVars
	ldr r5, [r0, #0]
	mov r4, r5
	ldr r0, [r5, #0x18]
	add r4, #0x20
	cmp r0, #0
	beq _02160AE4
	mov r0, #4
	add sp, #0xc
	str r0, [r4]
	pop {r4, r5, r6, r7, pc}
_02160AE4:
	mov r0, #1
	mov r7, r6
	and r7, r0
	bne _02160B04
	bl VSLobbyMenu__IsTimeUp
	cmp r0, #0
	beq _02160B04
	mov r0, #0xb
	mov r1, #0
	bl VSLobbyMenu__SetStatus
	mov r0, #2
	add sp, #0xc
	str r0, [r4]
	pop {r4, r5, r6, r7, pc}
_02160B04:
	cmp r7, #0
	beq _02160B10
	mov r0, r5
	add r0, #0x20
	bl VSStageSelectMenuState__StopArrow
_02160B10:
	ldr r0, =0x00003041
	mov r1, #0
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageSelectMenu__Main1
	str r1, [sp, #8]
	mov r2, r1
	mov r3, r1
	bl TaskCreate_
	mov r1, #0
	str r0, [r5]
	ldr r0, =0x00003002
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageSelectMenu__Main2
	str r1, [sp, #8]
	mov r3, r1
	bl TaskCreate_
	mov r1, #0
	str r0, [r5, #4]
	ldr r0, =0x00003081
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSStageSelectMenu__Main3
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	str r0, [r5, #8]
	ldr r1, =VSStageSelectMenu__State_Init
	mov r0, r5
	bl VSStageSelectMenu__SetState
	mov r0, #1
	str r0, [r4]
	str r6, [r4, #0x10]
	mov r0, #0
	strh r0, [r4, #0xc]
	strb r0, [r4, #4]
	strb r0, [r4, #5]
	bl VSLobbyMenu__GetAllowedStages
	mov r5, r0
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	beq _02160BA0
	mov r0, #0xa
	strb r0, [r4, #6]
	mov r0, #3
	strb r0, [r4, #7]
	ldr r2, =VSStageSelectMenu__RaceStages
	mov r1, #0
	mov r0, #1
_02160B84:
	mov r3, r0
	lsl r3, r1
	tst r3, r5
	beq _02160B96
	ldrb r3, [r2, #0]
	add r6, r4, r3
	ldrb r3, [r6, #0x14]
	add r3, r3, #1
	strb r3, [r6, #0x14]
_02160B96:
	add r1, r1, #1
	add r2, r2, #1
	cmp r1, #0x11
	blo _02160B84
	b _02160BC8
_02160BA0:
	mov r0, #4
	strb r0, [r4, #6]
	mov r0, #2
	strb r0, [r4, #7]
	ldr r1, =VSStageSelectMenu__RingStages
	mov r2, #0
	mov r0, #1
_02160BAE:
	mov r3, r0
	lsl r3, r2
	tst r3, r5
	beq _02160BC0
	ldrb r3, [r1, #0]
	add r6, r4, r3
	ldrb r3, [r6, #0x14]
	add r3, r3, #1
	strb r3, [r6, #0x14]
_02160BC0:
	add r2, r2, #1
	add r1, r1, #1
	cmp r2, #4
	blo _02160BAE
_02160BC8:
	ldrb r0, [r4, #4]
	add r0, r4, r0
	ldrb r0, [r0, #0x14]
	strb r0, [r4, #8]
	ldrb r0, [r4, #4]
	add r1, r4, r0
	ldrb r1, [r1, #0x14]
	cmp r1, #0
	bne _02160BF8
	mov r2, #0
_02160BDC:
	ldrb r1, [r4, #6]
	sub r1, r1, #1
	cmp r0, r1
	bge _02160BEC
	ldrb r0, [r4, #4]
	add r0, r0, #1
	strb r0, [r4, #4]
	b _02160BEE
_02160BEC:
	strb r2, [r4, #4]
_02160BEE:
	ldrb r0, [r4, #4]
	add r1, r4, r0
	ldrb r1, [r1, #0x14]
	cmp r1, #0
	beq _02160BDC
_02160BF8:
	add r0, r4, r0
	ldrb r0, [r0, #0x14]
	strb r0, [r4, #8]
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Asks the menu to close, when the match is called off.
NONMATCH_FUNC void VSStageSelectMenu__Abort(void)
{
#ifdef NON_MATCHING
    VSStageSelect__sVars->cancelled = TRUE;
#else
    // clang-format off
	ldr r0, =VSStageSelect__sVars
	mov r1, #1
	ldr r0, [r0, #0]
	str r1, [r0, #0x18]
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The menu has closed.
NONMATCH_FUNC BOOL VSStageSelectMenu__IsFinished(void)
{
#ifdef NON_MATCHING
    return VSStageSelect__sVars->menu.status != VSSTAGESELECTMENU_STATUS_ACTIVE;
#else
    // clang-format off
	ldr r0, =VSStageSelect__sVars
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x20]
	cmp r0, #1
	bne _02160C4A
	mov r0, #0
	bx lr
_02160C4A:
	mov r0, #1
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// How the menu closed.
NONMATCH_FUNC VSStageSelectMenuStatus VSStageSelectMenu__GetStatus(void)
{
#ifdef NON_MATCHING
    return VSStageSelect__sVars->menu.status;
#else
    // clang-format off
	ldr r0, =VSStageSelect__sVars
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x20]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Frees what of the stage was loaded, when the match was made through Nintendo Wi-Fi Connection.
NONMATCH_FUNC void VSStageSelectMenu__ReleaseStageAssets(void)
{
#ifdef NON_MATCHING
    if (VSRoomManager__CheckUsingNetwork_2())
    {
        ReleaseStageCommonArchives();
        FlushStageArea();
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _02160C72
	bl ReleaseStageCommonArchives
	bl FlushStageArea
_02160C72:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The next thing the menu does, each frame.
NONMATCH_FUNC void VSStageSelectMenu__SetState(VSStageSelect *work, VSStageSelectState state)
{
#ifdef NON_MATCHING
    work->state = state;
    work->timer = 0;
#else
    // clang-format off
	str r1, [r0, #0xc]
	mov r1, #0
	str r1, [r0, #0x10]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the work: its files and its sound.
NONMATCH_FUNC void VSStageSelectMenu__Init(VSStageSelect *work)
{
#ifdef NON_MATCHING
    MI_CpuClear16(work, sizeof(VSStageSelect));
    VSStageSelectMenuState__Init(&work->menu);
    VSStageSelectMenu__LoadAssets(&work->assets);
    work->sndHandle = AllocSndHandle();
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r2, =0x00000658
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	mov r0, r4
	add r0, #0x20
	bl VSStageSelectMenuState__Init
	mov r0, r4
	add r0, #0x40
	bl VSStageSelectMenu__LoadAssets
	bl AllocSndHandle
	ldr r1, =0x00000654
	str r0, [r4, r1]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Undoes VSStageSelectMenu__Init.
NONMATCH_FUNC void VSStageSelectMenu__Free(VSStageSelect *work)
{
#ifdef NON_MATCHING
    if (work->sndHandle != NULL)
    {
        FreeSndHandle(work->sndHandle);
        work->sndHandle = NULL;
    }

    VSStageSelectMenu__ReleaseAssets(&work->assets);
    VSStageSelectMenuState__Release(&work->menu);
    MI_CpuClear16(work, sizeof(VSStageSelect));
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =0x00000654
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _02160CC2
	bl FreeSndHandle
	ldr r0, =0x00000654
	mov r1, #0
	str r1, [r4, r0]
_02160CC2:
	mov r0, r4
	add r0, #0x40
	bl VSStageSelectMenu__ReleaseAssets
	mov r0, r4
	add r0, #0x20
	bl VSStageSelectMenuState__Release
	ldr r2, =0x00000658
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The state of the choice, before the menu is shown.
NONMATCH_FUNC void VSStageSelectMenuState__Init(VSStageSelectMenuState *menu)
{
#ifdef NON_MATCHING
    menu->status       = VSSTAGESELECTMENU_STATUS_NONE;
    menu->cursorZone   = 0;
    menu->cursorButton = 0;
    menu->arrowPos     = 0;
    menu->arrowStep    = ARROW_STEP;
#else
    // clang-format off
	mov r1, #0
	str r1, [r0]
	strb r1, [r0, #4]
	strb r1, [r0, #5]
	strh r1, [r0, #0xc]
	mov r1, #2
	lsl r1, r1, #0xa
	strh r1, [r0, #0xe]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The state of the choice, once the work is freed.
NONMATCH_FUNC void VSStageSelectMenuState__Release(VSStageSelectMenuState *menu)
{
#ifdef NON_MATCHING
    menu->status = VSSTAGESELECTMENU_STATUS_CLOSED;
#else
    // clang-format off
	mov r1, #2
	str r1, [r0]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The guest's arrows don't move.
NONMATCH_FUNC void VSStageSelectMenuState__StopArrow(VSStageSelectMenuState *menu)
{
#ifdef NON_MATCHING
    menu->arrowPos  = 0;
    menu->arrowStep = 0;
#else
    // clang-format off
	mov r1, #0
	strh r1, [r0, #0xc]
	strh r1, [r0, #0xe]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads the menu's sprites, with the text of the console's language.
NONMATCH_FUNC void VSStageSelectMenu__LoadAssets(VSStageSelectMenuAssets *assets)
{
#ifdef NON_MATCHING
    u32 language;

    assets->archive = ArchiveFile__Load(aNarcDmasVsNarc_0, ARCHIVEFILE_ID_NONE, ARCHIVEFILE_AUTO_ALLOC_TAIL_USER, ARCHIVEFILE_FLAG_NONE, NULL);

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

    StageClear__LoadFiles(assets->archive, &assets->sprMenu, aDmasVsBac_0, &assets->sprText, VSStageSelectMenu__TextSpriteFiles[language], &assets->sprArrow, aDmasVsArrowBac,
                          NULL);
#else
    // clang-format off
	push {r4, lr}
	sub sp, #0x10
	mov r3, #0
	mov r4, r0
	sub r1, r3, #1
	ldr r0, =aNarcDmasVsNarc_0
	str r3, [sp]
	mov r2, r1
	bl ArchiveFile__Load
	str r0, [r4]
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _02160D4C
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02160D38:
	.hword _02160D44 - _02160D38 - 2
	.hword _02160D44 - _02160D38 - 2
	.hword _02160D44 - _02160D38 - 2
	.hword _02160D44 - _02160D38 - 2
	.hword _02160D44 - _02160D38 - 2
	.hword _02160D44 - _02160D38 - 2
_02160D44:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	b _02160D4E
_02160D4C:
	mov r0, #1
_02160D4E:
	lsl r1, r0, #2
	ldr r0, =0x0217EA34
	ldr r2, =aDmasVsBac_0
	ldr r0, [r0, r1]
	add r1, r4, #4
	str r0, [sp]
	mov r0, r4
	add r0, #0xc
	str r0, [sp, #4]
	ldr r0, =aDmasVsArrowBac
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	ldr r0, [r4, #0]
	add r4, #8
	mov r3, r4
	bl StageClear__LoadFiles
	add sp, #0x10
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Frees the menu's files.
NONMATCH_FUNC void VSStageSelectMenu__ReleaseAssets(VSStageSelectMenuAssets *assets)
{
#ifdef NON_MATCHING
    HeapFree(HEAP_USER, assets->archive);
    MI_CpuClear32(assets, sizeof(VSStageSelectMenuAssets));
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0]
	bl _FreeHEAP_USER
	mov r0, #0
	mov r1, r4
	mov r2, #0x10
	bl MIi_CpuClear32
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the sprites on the bottom screen and the areas that are touched.
NONMATCH_FUNC void VSStageSelectMenu__InitSprites(VSStageSelectMenuSprites *sprites, VSStageSelectMenuAssets *assets)
{
#ifdef NON_MATCHING
    AnimatorSprite *animator;
    const VSStageSelectSpriteInfo *info;
    TouchField *touchField;
    TouchArea *area;
    const VSStageSelectTouchInfo *touch;
    AnimatorFlags flags;
    void *file;
    u32 size;
    u32 anim;
    u32 i;
    Vec2Fx16 pos;

    animator = sprites->animators;
    info     = VSStageSelectMenu__SpriteInfo;
    for (i = 0; i < SPRITE_COUNT; i++, info++, animator++)
    {
        anim  = info->anim;
        flags = ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK;

        switch (i)
        {
            case SPRITE_HOST_CHOICE:
                file = VSLobbyMenu__GetSharedSprite(1);
                size = SpriteUnknown__GetSpriteSizeFromAnim(file, TRUE, anim);
                break;

            case SPRITE_STAGE_NAME:
                file = ((void **)assets)[info->file];
                size = SpriteUnknown__GetSpriteSizeFromAnimRange(file, TRUE, 14, 20);
                break;

            case SPRITE_BUTTON_1:
            case SPRITE_BUTTON_2:
                if (VSStageSelectMenu__IsRace())
                {
                    file = ((void **)assets)[info->file];
                    size = SpriteUnknown__GetSpriteSizeFromAnim(file, TRUE, anim);
                }
                else
                {
                    anim = 11;
                    file = ((void **)assets)[info->file];
                    size = SpriteUnknown__GetSpriteSizeFromAnim(file, TRUE, anim);
                }
                break;

            case SPRITE_CURSOR_1:
                flags = ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_UNCOMPRESSED_PALETTES;
                // fallthrough

            default:
                file = ((void **)assets)[info->file];
                size = SpriteUnknown__GetSpriteSizeFromAnim(file, TRUE, anim);
                break;
        }

        SpriteUnknown__InitAnimator(animator, file, anim, flags, TRUE, size, info->paletteRow, info->oamPriority, info->oamOrder);
        animator->pos.x = info->x;
        animator->pos.y = info->y;
        AnimatorSprite__ProcessAnimation(animator, NULL, NULL);

        switch (i)
        {
            case SPRITE_STAGE_NAME:
                break;

            case SPRITE_BUTTON_1:
                if (VSStageSelectMenu__IsRace())
                    animator->flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
                else
                    animator->flags |= ANIMATOR_FLAG_DISABLE_LOOPING | ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;
                break;

            case SPRITE_BUTTON_2:
            case SPRITE_BUTTON_3:
            case SPRITE_ARROW:
            case SPRITE_HOST_CHOICE:
                animator->flags |= ANIMATOR_FLAG_DISABLE_LOOPING | ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;
                break;

            case SPRITE_TITLE:
                animator->flags |= ANIMATOR_FLAG_DISABLE_DRAW | ANIMATOR_FLAG_DISABLE_LOOPING | ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;
                break;

            case SPRITE_WAIT_1:
            case SPRITE_WAIT_2:
                animator->flags |= ANIMATOR_FLAG_DISABLE_DRAW | ANIMATOR_FLAG_DISABLE_LOOPING;
                break;

            case SPRITE_CURSOR_1:
                animator->flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS | ANIMATOR_FLAG_DISABLE_PALETTES;
                ObjDraw__GetHWPaletteRow((u16)(animator->cParam.palette + PALETTE_ROWS_ENGINE_B))[SELECTED_COLOR_ID] = SELECTED_COLOR;
                break;

            default:
                animator->flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;
                break;
        }
    }

    AnimatorSprite__SetAnimation(&sprites->animators[SPRITE_BUTTON_1], 2);
    AnimatorSprite__SetAnimation(&sprites->animators[SPRITE_STAGE_NAME], VSStageSelectMenu__GetStageAnim(0));

    touchField = VSLobbyMenu__GetTouchField();
    touch      = VSStageSelectMenu__TouchInfo;
    area       = sprites->touchAreas;
    for (i = 0; i < TOUCH_AREA_COUNT; i++, area++, touch++)
    {
        switch (i)
        {
            case 0:
            case 1:
                pos.x = i == 0 ? ARROW_LEFT_X : ARROW_RIGHT_X;
                pos.y = VSStageSelectMenu__SpriteInfo[touch->sprite].y;
                TouchField__InitAreaShape(area, &pos, TouchField__PointInRect, (const TouchRectUnknown *)&touch->hitbox, NULL, NULL);
                break;

            default:
                TouchField__InitAreaSprite(area, &sprites->animators[touch->sprite], 0, 3, NULL, NULL);
                TouchField__SetAreaHitbox(area, &touch->hitbox);
                break;
        }

        TouchField__AddArea(touchField, area, 0);
        area->responseFlags |= TOUCHAREA_RESPONSE_NO_BOUNDS_CHECK;
    }

    if (!VSStageSelectMenu__IsRace())
        sprites->animators[SPRITE_BUTTON_2].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x30
	str r1, [sp, #0x18]
	mov r1, #0x40
	str r0, [sp, #0x14]
	mov r4, r0
	lsl r0, r1, #5
	orr r0, r1
	ldr r5, =VSStageSelectMenu__SpriteInfo
	mov r6, #0
	str r0, [sp, #0x28]
_02160DB6:
	mov r0, #2
	lsl r0, r0, #0xa
	ldrh r7, [r5, #2]
	str r0, [sp, #0x20]
	cmp r6, #8
	bhi _02160E3C
	add r0, r6, r6
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02160DCE:
	.hword _02160DF2 - _02160DCE - 2
	.hword _02160E3C - _02160DCE - 2
	.hword _02160E08 - _02160DCE - 2
	.hword _02160E08 - _02160DCE - 2
	.hword _02160E3C - _02160DCE - 2
	.hword _02160E38 - _02160DCE - 2
	.hword _02160E3C - _02160DCE - 2
	.hword _02160E3C - _02160DCE - 2
	.hword _02160DE0 - _02160DCE - 2
_02160DE0:
	mov r0, #1
	bl VSLobbyMenu__GetSharedSprite
	mov r1, #1
	mov r2, r7
	str r0, [sp, #0x24]
	bl SpriteUnknown__GetSpriteSizeFromAnim
	b _02160E4E
_02160DF2:
	ldrh r0, [r5, #0]
	mov r2, #0xe
	mov r3, #0x14
	lsl r1, r0, #2
	ldr r0, [sp, #0x18]
	ldr r0, [r0, r1]
	mov r1, #1
	str r0, [sp, #0x24]
	bl SpriteUnknown__GetSpriteSizeFromAnimRange
	b _02160E4E
_02160E08:
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	ldrh r0, [r5, #0]
	beq _02160E24
	lsl r1, r0, #2
	ldr r0, [sp, #0x18]
	mov r2, r7
	ldr r0, [r0, r1]
	mov r1, #1
	str r0, [sp, #0x24]
	bl SpriteUnknown__GetSpriteSizeFromAnim
	b _02160E4E
_02160E24:
	lsl r1, r0, #2
	ldr r0, [sp, #0x18]
	mov r7, #0xb
	ldr r0, [r0, r1]
	mov r1, #1
	mov r2, r7
	str r0, [sp, #0x24]
	bl SpriteUnknown__GetSpriteSizeFromAnim
	b _02160E4E
_02160E38:
	ldr r0, [sp, #0x28]
	str r0, [sp, #0x20]
_02160E3C:
	ldrh r0, [r5, #0]
	mov r2, r7
	lsl r1, r0, #2
	ldr r0, [sp, #0x18]
	ldr r0, [r0, r1]
	mov r1, #1
	str r0, [sp, #0x24]
	bl SpriteUnknown__GetSpriteSizeFromAnim
_02160E4E:
	mov r1, #1
	str r1, [sp]
	str r0, [sp, #4]
	ldrb r0, [r5, #8]
	ldr r1, [sp, #0x24]
	ldr r3, [sp, #0x20]
	str r0, [sp, #8]
	ldrb r0, [r5, #9]
	mov r2, r7
	str r0, [sp, #0xc]
	ldrb r0, [r5, #0xa]
	str r0, [sp, #0x10]
	mov r0, r4
	bl SpriteUnknown__InitAnimator
	mov r0, #4
	ldrsh r0, [r5, r0]
	mov r1, #0
	mov r2, r1
	strh r0, [r4, #8]
	mov r0, #6
	ldrsh r0, [r5, r0]
	strh r0, [r4, #0xa]
	mov r0, r4
	bl AnimatorSprite__ProcessAnimation
	cmp r6, #0xb
	bhi _02160F00
	add r0, r6, r6
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02160E92:
	.hword _02160F08 - _02160E92 - 2
	.hword _02160F00 - _02160E92 - 2
	.hword _02160EAA - _02160E92 - 2
	.hword _02160EC4 - _02160E92 - 2
	.hword _02160EC4 - _02160E92 - 2
	.hword _02160EE2 - _02160E92 - 2
	.hword _02160F00 - _02160E92 - 2
	.hword _02160EC4 - _02160E92 - 2
	.hword _02160EC4 - _02160E92 - 2
	.hword _02160ECE - _02160E92 - 2
	.hword _02160ED8 - _02160E92 - 2
	.hword _02160ED8 - _02160E92 - 2
_02160EAA:
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	ldr r1, [r4, #0x3c]
	beq _02160EBC
	mov r0, #4
	orr r0, r1
	str r0, [r4, #0x3c]
	b _02160F08
_02160EBC:
	mov r0, #0xc
	orr r0, r1
	str r0, [r4, #0x3c]
	b _02160F08
_02160EC4:
	ldr r1, [r4, #0x3c]
	mov r0, #0xc
	orr r0, r1
	str r0, [r4, #0x3c]
	b _02160F08
_02160ECE:
	ldr r1, [r4, #0x3c]
	mov r0, #0xd
	orr r0, r1
	str r0, [r4, #0x3c]
	b _02160F08
_02160ED8:
	ldr r1, [r4, #0x3c]
	mov r0, #5
	orr r0, r1
	str r0, [r4, #0x3c]
	b _02160F08
_02160EE2:
	ldr r1, [r4, #0x3c]
	mov r0, #0x18
	orr r0, r1
	str r0, [r4, #0x3c]
	mov r0, r4
	add r0, #0x50
	ldrh r0, [r0, #0]
	add r0, #0x10
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	bl ObjDraw__GetHWPaletteRow
	ldr r1, =0x000024A0
	strh r1, [r0, #0x10]
	b _02160F08
_02160F00:
	ldr r1, [r4, #0x3c]
	mov r0, #8
	orr r0, r1
	str r0, [r4, #0x3c]
_02160F08:
	add r6, r6, #1
	add r5, #0xc
	add r4, #0x64
	cmp r6, #0xc
	bhs _02160F14
	b _02160DB6
_02160F14:
	ldr r0, [sp, #0x14]
	mov r1, #2
	add r0, #0xc8
	bl AnimatorSprite__SetAnimation
	mov r0, #0
	bl VSStageSelectMenu__GetStageAnim
	mov r1, r0
	ldr r0, [sp, #0x14]
	bl AnimatorSprite__SetAnimation
	bl VSLobbyMenu__GetTouchField
	str r0, [sp, #0x1c]
	mov r1, #0x4b
	ldr r0, [sp, #0x14]
	lsl r1, r1, #4
	ldr r5, =VSStageSelectMenu__TouchInfo
	mov r6, #0
	add r4, r0, r1
	add r7, sp, #0x2c
_02160F40:
	ldrh r2, [r5, #0]
	mov r0, #0x64
	mov r1, r2
	mul r1, r0
	cmp r6, #0
	beq _02160F50
	cmp r6, #1
	bne _02160F82
_02160F50:
	cmp r6, #0
	bne _02160F58
	mov r0, #0x1e
	b _02160F5A
_02160F58:
	mov r0, #0xe2
_02160F5A:
	strh r0, [r7]
	ldrh r1, [r5, #0]
	mov r0, #0xc
	add r3, r5, #2
	mov r2, r1
	mul r2, r0
	ldr r0, =VSStageSelectMenu__SpriteInfo
	add r1, r0, r2
	mov r0, #6
	ldrsh r0, [r1, r0]
	ldr r2, =TouchField__PointInRect
	add r1, sp, #0x2c
	strh r0, [r7, #2]
	mov r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	mov r0, r4
	bl TouchField__InitAreaShape
	b _02160F9E
_02160F82:
	mov r0, #0
	ldr r2, [sp, #0x14]
	str r0, [sp]
	str r0, [sp, #4]
	add r1, r2, r1
	mov r0, r4
	mov r2, #0
	mov r3, #3
	bl TouchField__InitAreaSprite
	mov r0, r4
	add r1, r5, #2
	bl TouchField__SetAreaHitbox
_02160F9E:
	ldr r0, [sp, #0x1c]
	mov r1, r4
	mov r2, #0
	bl TouchField__AddArea
	ldr r1, [r4, #0x14]
	mov r0, #0x80
	orr r0, r1
	str r0, [r4, #0x14]
	add r6, r6, #1
	add r4, #0x38
	add r5, #0xa
	cmp r6, #5
	blo _02160F40
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	bne _02160FD2
	mov r1, #0x4b
	ldr r0, [sp, #0x14]
	lsl r1, r1, #2
	add r2, r0, r1
	ldr r1, [r2, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r2, #0x3c]
_02160FD2:
	add sp, #0x30
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Takes the areas out of the lobby's touch field and releases the sprites.
NONMATCH_FUNC void VSStageSelectMenu__ReleaseSprites(VSStageSelectMenuSprites *sprites)
{
#ifdef NON_MATCHING
    TouchField *touchField = VSLobbyMenu__GetTouchField();
    TouchArea *area;
    AnimatorSprite *animator;

    for (area = sprites->touchAreas; area != &sprites->touchAreas[TOUCH_AREA_COUNT]; area++)
        TouchField__RemoveArea(touchField, area);

    for (animator = sprites->animators; animator != &sprites->animators[SPRITE_COUNT]; animator++)
        AnimatorSprite__Release(animator);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r5, r0
	bl VSLobbyMenu__GetTouchField
	mov r7, r0
	mov r0, #0x4b
	lsl r0, r0, #4
	add r4, r5, r0
	ldr r0, =0x000005C8
	add r6, r5, r0
	cmp r4, r6
	beq _0216100E
_02161000:
	mov r0, r7
	mov r1, r4
	bl TouchField__RemoveArea
	add r4, #0x38
	cmp r4, r6
	bne _02161000
_0216100E:
	mov r0, #0x4b
	lsl r0, r0, #4
	beq _02161022
	add r4, r5, r0
_02161016:
	mov r0, r5
	bl AnimatorSprite__Release
	add r5, #0x64
	cmp r5, r4
	bne _02161016
_02161022:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The guest only sees the stage and the title: the sprites go to their places.
NONMATCH_FUNC void VSStageSelectMenu__InitSpritesGuest(VSStageSelectMenuSprites *sprites)
{
#ifdef NON_MATCHING
    u32 i;

    for (i = 0; i < SPRITE_COUNT; i++)
    {
        sprites->animators[i].pos.x = VSStageSelectMenu__GuestPositions[i].x;
        sprites->animators[i].pos.y = VSStageSelectMenu__GuestPositions[i].y;
        sprites->animators[i].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        AnimatorSprite__ProcessAnimation(&sprites->animators[i], NULL, NULL);
    }

    AnimatorSprite__SetAnimation(&sprites->animators[SPRITE_BUTTON_1], 2);
    AnimatorSprite__SetAnimation(&sprites->animators[SPRITE_BUTTON_2], 5);
    AnimatorSprite__SetAnimation(&sprites->animators[SPRITE_STAGE_NAME], VSStageSelectMenu__GetStageAnim(0));

    sprites->animators[SPRITE_STAGE_NAME].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
    sprites->animators[SPRITE_STAGE_PICTURE].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
    sprites->animators[SPRITE_BUTTON_1].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
    sprites->animators[SPRITE_CURSOR_1].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
    sprites->animators[SPRITE_ARROW].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	ldr r4, =VSStageSelectMenu__GuestPositions
	mov r6, #0
	mov r5, r7
_02161032:
	mov r0, #0
	ldrsh r0, [r4, r0]
	strh r0, [r5, #8]
	mov r0, #2
	ldrsh r0, [r4, r0]
	strh r0, [r5, #0xa]
	ldr r1, [r5, #0x3c]
	mov r0, #1
	orr r0, r1
	mov r1, #0
	str r0, [r5, #0x3c]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r6, r6, #1
	add r4, r4, #4
	add r5, #0x64
	cmp r6, #0xc
	blo _02161032
	mov r0, r7
	add r0, #0xc8
	mov r1, #2
	bl AnimatorSprite__SetAnimation
	mov r0, #0x4b
	lsl r0, r0, #2
	add r0, r7, r0
	mov r1, #5
	bl AnimatorSprite__SetAnimation
	mov r0, #0
	bl VSStageSelectMenu__GetStageAnim
	mov r1, r0
	mov r0, r7
	bl AnimatorSprite__SetAnimation
	mov r2, r7
	ldr r1, [r7, #0x3c]
	mov r0, #1
	bic r1, r0
	add r2, #0x64
	str r1, [r7, #0x3c]
	ldr r1, [r2, #0x3c]
	bic r1, r0
	str r1, [r2, #0x3c]
	mov r2, r7
	add r2, #0xc8
	ldr r1, [r2, #0x3c]
	bic r1, r0
	str r1, [r2, #0x3c]
	mov r1, #0x7d
	lsl r1, r1, #2
	add r3, r7, r1
	ldr r2, [r3, #0x3c]
	add r1, #0xc8
	bic r2, r0
	str r2, [r3, #0x3c]
	add r2, r7, r1
	ldr r1, [r2, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r2, #0x3c]
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The window behind the list, made of sprites; it opens from nothing.
NONMATCH_FUNC void VSStageSelectMenu__InitWindow(VSStageSelectMenuWindow *window)
{
#ifdef NON_MATCHING
    void *background = VSLobbyMenu__GetSharedSprite(0);

    FontWindowFrame__Init(&window->frame);
    FontWindowFrame__SetupSprites(&window->frame, 0, background, FONTWINDOWFRAME_FLAG_NONE, WINDOW_X, WINDOW_Y, WINDOW_WIDTH, WINDOW_HEIGHT, TRUE, WINDOW_PRIORITY,
                                  WINDOW_ORDER, WINDOW_PALETTE);
    window->scaleX = SCALE_ONE;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #0x20
	mov r5, r0
	mov r0, #0
	bl VSLobbyMenu__GetSharedSprite
	mov r4, r0
	mov r0, r5
	bl FontWindowFrame__Init
	mov r0, #3
	str r0, [sp]
	mov r0, #4
	str r0, [sp, #4]
	mov r0, #0x1a
	str r0, [sp, #8]
	mov r0, #0xe
	str r0, [sp, #0xc]
	mov r0, #1
	str r0, [sp, #0x10]
	str r0, [sp, #0x14]
	mov r0, #0x1f
	str r0, [sp, #0x18]
	mov r0, #9
	mov r1, #0
	str r0, [sp, #0x1c]
	mov r0, r5
	mov r2, r4
	mov r3, r1
	bl FontWindowFrame__SetupSprites
	mov r0, #1
	lsl r0, r0, #0xc
	strh r0, [r5, #0x38]
	add sp, #0x20
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the window.
NONMATCH_FUNC void VSStageSelectMenu__ReleaseWindow(VSStageSelectMenuWindow *window)
{
#ifdef NON_MATCHING
    FontWindowFrame__Release(&window->frame);
#else
    // clang-format off
	ldr r3, =FontWindowFrame__Release
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Moves the arrows and animates the sprites.
NONMATCH_FUNC void VSStageSelectMenu__Animate(VSStageSelect *work)
{
#ifdef NON_MATCHING
    AnimatorSprite *animator;
    s32 pos;
    s32 step = work->menu.arrowStep;

    pos = work->menu.arrowPos;
    if (pos < ARROW_END - step)
        pos += step;
    else
        pos = ARROW_END;
    work->menu.arrowPos = pos;

    for (animator = work->sprites.animators; animator != &work->sprites.animators[SPRITE_COUNT]; animator++)
        AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r5, r0
	add r0, #0x20
	mov r1, #0xe
	ldrsh r4, [r0, r1]
	mov r1, #0xc
	ldrsh r3, [r0, r1]
	mov r1, #2
	lsl r1, r1, #0xc
	sub r2, r1, r4
	add r5, #0x50
	cmp r3, r2
	bge _02161126
	add r1, r3, r4
	b _02161126
_02161126:
	strh r1, [r0, #0xc]
	mov r0, #0x4b
	lsl r0, r0, #4
	beq _02161142
	mov r6, #0
	add r4, r5, r0
_02161132:
	mov r0, r5
	mov r1, r6
	mov r2, r6
	bl AnimatorSprite__ProcessAnimation
	add r5, #0x64
	cmp r5, r4
	bne _02161132
_02161142:
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Puts the buttons in their places, the chosen one out of it, and draws the menu.
NONMATCH_FUNC void VSStageSelectMenu__Draw(VSStageSelect *work)
{
#ifdef NON_MATCHING
    VSStageSelectMenuState *menu   = &work->menu;
    AnimatorSprite *sprites        = work->sprites.animators;
    VSStageSelectMenuWindow *window = &work->window;
    const Vec2Fx16 *pos1;
    const Vec2Fx16 *pos2;
    const Vec2Fx16 *pos3;
    AnimatorSprite *selected;
    AnimatorSprite *animator;
    s32 offset;

    if ((menu->flags & VSSTAGESELECTMENU_FLAG_GUEST) == 0)
    {
        pos1 = (const Vec2Fx16 *)&VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_1].x;
        pos2 = (const Vec2Fx16 *)&VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_2].x;
        pos3 = (const Vec2Fx16 *)&VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_3].x;
    }
    else
    {
        pos1 = &VSStageSelectMenu__GuestPositions[SPRITE_BUTTON_1];
        pos2 = &VSStageSelectMenu__GuestPositions[SPRITE_BUTTON_2];
        pos3 = &VSStageSelectMenu__GuestPositions[SPRITE_BUTTON_3];
    }

    sprites[SPRITE_BUTTON_1].pos.x = pos1->x;
    sprites[SPRITE_BUTTON_1].pos.y = pos1->y;
    sprites[SPRITE_BUTTON_2].pos.x = pos2->x;
    sprites[SPRITE_BUTTON_2].pos.y = pos2->y;
    sprites[SPRITE_BUTTON_3].pos.x = pos3->x;
    sprites[SPRITE_BUTTON_3].pos.y = pos3->y;

    offset = menu->arrowPos >> FX32_SHIFT;

    if (VSStageSelectMenu__IsRace())
    {
        switch (menu->cursorButton)
        {
            case 0:
                sprites[SPRITE_CURSOR_2].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
                sprites[SPRITE_CURSOR_1].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
                sprites[SPRITE_CURSOR_1].pos.x = pos1->x;
                sprites[SPRITE_CURSOR_1].pos.y = pos1->y;
                selected                       = &sprites[SPRITE_BUTTON_1];
                selected->pos.x -= offset;
                selected->pos.y -= offset;
                break;

            case 1:
                sprites[SPRITE_CURSOR_2].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
                sprites[SPRITE_CURSOR_1].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
                sprites[SPRITE_CURSOR_1].pos.x = pos2->x;
                sprites[SPRITE_CURSOR_1].pos.y = pos2->y;
                selected                       = &sprites[SPRITE_BUTTON_2];
                selected->pos.x -= offset;
                selected->pos.y -= offset;
                break;

            case 2:
                sprites[SPRITE_CURSOR_1].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
                sprites[SPRITE_CURSOR_2].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
                sprites[SPRITE_CURSOR_2].pos.x = pos3->x;
                sprites[SPRITE_CURSOR_2].pos.y = pos3->y;
                selected                       = &sprites[SPRITE_BUTTON_3];
                selected->pos.x -= offset;
                selected->pos.y -= offset;
                break;
        }
    }
    else
    {
        switch (menu->cursorButton)
        {
            case 0:
                sprites[SPRITE_CURSOR_2].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
                sprites[SPRITE_CURSOR_1].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
                sprites[SPRITE_CURSOR_1].pos.x = pos1->x;
                sprites[SPRITE_CURSOR_1].pos.y = pos1->y;
                selected                       = &sprites[SPRITE_BUTTON_1];
                selected->pos.x -= offset;
                selected->pos.y -= offset;
                break;

            case 1:
                sprites[SPRITE_CURSOR_1].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
                sprites[SPRITE_CURSOR_2].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
                sprites[SPRITE_CURSOR_2].pos.x = pos3->x;
                sprites[SPRITE_CURSOR_2].pos.y = pos3->y;
                selected                       = &sprites[SPRITE_BUTTON_3];
                selected->pos.x -= offset;
                selected->pos.y -= offset;
                break;
        }
    }

    if ((work->flags & DRAW_FLAG_SPRITES) != 0)
    {
        // the two arrows are one sprite, mirrored
        sprites[SPRITE_ARROW].pos.x = ARROW_LEFT_X;
        sprites[SPRITE_ARROW].flags &= ~ANIMATOR_FLAG_FLIP_X;
        AnimatorSprite__DrawFrame(&sprites[SPRITE_ARROW]);
        sprites[SPRITE_ARROW].flags |= ANIMATOR_FLAG_FLIP_X;
        sprites[SPRITE_ARROW].pos.x = ARROW_RIGHT_X;

        for (animator = sprites; animator != &sprites[SPRITE_COUNT]; animator++)
            AnimatorSprite__DrawFrame(animator);
    }

    if ((work->flags & DRAW_FLAG_WINDOW) != 0)
    {
        if (window->scaleX > 0 && window->scaleY > 0)
        {
            FontWindowFrame__SetSpriteScale(&window->frame, window->scaleX, window->scaleY, WINDOW_PIVOT_X, WINDOW_PIVOT_Y);
            FontWindowFrame__Draw(&window->frame);
        }
    }
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x14
	mov r5, r0
	str r0, [sp, #4]
	str r0, [sp, #0x10]
	add r0, #0x20
	str r0, [sp, #0x10]
	ldr r1, =0x00000618
	ldr r0, [sp, #4]
	add r5, #0x50
	add r0, r0, r1
	str r0, [sp, #0xc]
	ldr r0, [sp, #4]
	ldr r1, [r0, #0x30]
	mov r0, #1
	tst r0, r1
	bne _02161170
	ldr r0, =0x0217DE06
	ldr r7, =0x0217DE16
	add r6, r0, #4
	ldr r4, =0x0217DE22
	b _02161176
_02161170:
	ldr r6, =0x0217DD94
	ldr r7, =0x0217DD98
	ldr r4, =0x0217DD9C
_02161176:
	mov r1, #0
	ldrsh r1, [r6, r1]
	mov r0, r5
	add r0, #0xc8
	mov r3, #2
	strh r1, [r0, #8]
	ldrsh r1, [r6, r3]
	mov r2, #0x4b
	lsl r2, r2, #2
	strh r1, [r0, #0xa]
	mov r1, #0
	add r0, r5, r2
	ldrsh r1, [r7, r1]
	add r2, #0x64
	strh r1, [r0, #8]
	ldrsh r1, [r7, r3]
	strh r1, [r0, #0xa]
	mov r1, #0
	ldrsh r1, [r4, r1]
	add r0, r5, r2
	strh r1, [r0, #8]
	ldrsh r1, [r4, r3]
	strh r1, [r0, #0xa]
	ldr r0, [sp, #0x10]
	mov r1, #0xc
	ldrsh r0, [r0, r1]
	asr r0, r0, #0xc
	str r0, [sp, #8]
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	beq _02161264
	ldr r0, [sp, #0x10]
	ldrb r0, [r0, #5]
	cmp r0, #0
	beq _021611C8
	cmp r0, #1
	beq _021611F4
	cmp r0, #2
	beq _02161222
	b _021612DE
_021611C8:
	mov r1, #0x96
	lsl r1, r1, #2
	add r3, r5, r1
	ldr r2, [r3, #0x3c]
	mov r0, #1
	orr r0, r2
	sub r1, #0x64
	str r0, [r3, #0x3c]
	add r0, r5, r1
	ldr r2, [r0, #0x3c]
	mov r1, #1
	bic r2, r1
	str r2, [r0, #0x3c]
	mov r1, #0
	ldrsh r1, [r6, r1]
	strh r1, [r0, #8]
	mov r1, #2
	ldrsh r1, [r6, r1]
	strh r1, [r0, #0xa]
	mov r0, r5
	add r0, #0xc8
	b _0216124E
_021611F4:
	mov r1, #0x96
	lsl r1, r1, #2
	add r3, r5, r1
	ldr r2, [r3, #0x3c]
	mov r0, #1
	orr r0, r2
	str r0, [r3, #0x3c]
	mov r0, r1
	sub r0, #0x64
	add r0, r5, r0
	ldr r3, [r0, #0x3c]
	mov r2, #1
	bic r3, r2
	str r3, [r0, #0x3c]
	mov r2, #0
	ldrsh r2, [r7, r2]
	strh r2, [r0, #8]
	mov r2, #2
	ldrsh r2, [r7, r2]
	strh r2, [r0, #0xa]
	lsr r0, r1, #1
	add r0, r5, r0
	b _0216124E
_02161222:
	mov r0, #0x7d
	lsl r0, r0, #2
	add r3, r5, r0
	ldr r2, [r3, #0x3c]
	mov r1, #1
	orr r1, r2
	str r1, [r3, #0x3c]
	mov r1, r0
	add r1, #0x64
	add r1, r5, r1
	ldr r3, [r1, #0x3c]
	mov r2, #1
	bic r3, r2
	str r3, [r1, #0x3c]
	mov r2, #0
	ldrsh r2, [r4, r2]
	sub r0, #0x64
	add r0, r5, r0
	strh r2, [r1, #8]
	mov r2, #2
	ldrsh r2, [r4, r2]
	strh r2, [r1, #0xa]
_0216124E:
	mov r1, #8
	ldrsh r2, [r0, r1]
	ldr r1, [sp, #8]
	sub r1, r2, r1
	strh r1, [r0, #8]
	mov r1, #0xa
	ldrsh r2, [r0, r1]
	ldr r1, [sp, #8]
	sub r1, r2, r1
	strh r1, [r0, #0xa]
	b _021612DE
_02161264:
	ldr r0, [sp, #0x10]
	ldrb r0, [r0, #5]
	cmp r0, #0
	beq _02161272
	cmp r0, #1
	beq _0216129E
	b _021612DE
_02161272:
	mov r1, #0x96
	lsl r1, r1, #2
	add r3, r5, r1
	ldr r2, [r3, #0x3c]
	mov r0, #1
	orr r0, r2
	sub r1, #0x64
	str r0, [r3, #0x3c]
	add r0, r5, r1
	ldr r2, [r0, #0x3c]
	mov r1, #1
	bic r2, r1
	str r2, [r0, #0x3c]
	mov r1, #0
	ldrsh r1, [r6, r1]
	strh r1, [r0, #8]
	mov r1, #2
	ldrsh r1, [r6, r1]
	strh r1, [r0, #0xa]
	mov r0, r5
	add r0, #0xc8
	b _021612CA
_0216129E:
	mov r0, #0x7d
	lsl r0, r0, #2
	add r3, r5, r0
	ldr r2, [r3, #0x3c]
	mov r1, #1
	orr r1, r2
	str r1, [r3, #0x3c]
	mov r1, r0
	add r1, #0x64
	add r1, r5, r1
	ldr r3, [r1, #0x3c]
	mov r2, #1
	bic r3, r2
	str r3, [r1, #0x3c]
	mov r2, #0
	ldrsh r2, [r4, r2]
	sub r0, #0x64
	add r0, r5, r0
	strh r2, [r1, #8]
	mov r2, #2
	ldrsh r2, [r4, r2]
	strh r2, [r1, #0xa]
_021612CA:
	mov r1, #8
	ldrsh r2, [r0, r1]
	ldr r1, [sp, #8]
	sub r1, r2, r1
	strh r1, [r0, #8]
	mov r1, #0xa
	ldrsh r2, [r0, r1]
	ldr r1, [sp, #8]
	sub r1, r2, r1
	strh r1, [r0, #0xa]
_021612DE:
	ldr r0, [sp, #4]
	ldrh r1, [r0, #0x14]
	mov r0, #4
	tst r0, r1
	beq _02161320
	mov r0, #0xaf
	lsl r0, r0, #2
	add r4, r5, r0
	mov r0, #0x1e
	strh r0, [r4, #8]
	ldr r1, [r4, #0x3c]
	mov r0, #0x80
	bic r1, r0
	str r1, [r4, #0x3c]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	ldr r1, [r4, #0x3c]
	mov r0, #0x80
	orr r0, r1
	str r0, [r4, #0x3c]
	mov r0, #0xe2
	strh r0, [r4, #8]
	mov r0, #0x4b
	lsl r0, r0, #4
	beq _02161320
	add r4, r5, r0
_02161314:
	mov r0, r5
	bl AnimatorSprite__DrawFrame
	add r5, #0x64
	cmp r5, r4
	bne _02161314
_02161320:
	ldr r0, [sp, #4]
	ldrh r1, [r0, #0x14]
	mov r0, #2
	tst r0, r1
	beq _0216134A
	ldr r0, [sp, #0xc]
	mov r3, #0x38
	ldrsh r1, [r0, r3]
	cmp r1, #0
	ble _0216134A
	mov r2, #0x3a
	ldrsh r2, [r0, r2]
	cmp r2, #0
	ble _0216134A
	str r3, [sp]
	mov r3, #0x68
	bl FontWindowFrame__SetSpriteScale
	ldr r0, [sp, #0xc]
	bl FontWindowFrame__Draw
_0216134A:
	add sp, #0x14
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the sprites and the window.
NONMATCH_FUNC void VSStageSelectMenu__State_Init(VSStageSelect *work)
{
#ifdef NON_MATCHING
    VSStageSelectMenu__InitSprites(&work->sprites, &work->assets);
    if ((work->menu.flags & VSSTAGESELECTMENU_FLAG_GUEST) != 0)
        VSStageSelectMenu__InitSpritesGuest(&work->sprites);
    VSStageSelectMenu__InitWindow(&work->window);

    if ((work->menu.flags & VSSTAGESELECTMENU_FLAG_GUEST) == 0)
        VSLobbyMenu__SetStatus(LOBBY_MESSAGE_GUEST_WAIT, 0);

    if ((work->menu.flags & VSSTAGESELECTMENU_FLAG_GUEST) == 0 || (work->menu.flags & VSSTAGESELECTMENU_FLAG_RANDOM) != 0)
    {
        AnimatorSprite__SetAnimation(&work->sprites.animators[SPRITE_STAGE_NAME], VSStageSelectMenu__GetStageAnim(work->menu.cursorZone));
        AnimatorSprite__ProcessAnimation(&work->sprites.animators[SPRITE_STAGE_NAME], NULL, NULL);

        if (VSStageSelectMenu__IsRace())
        {
            if (VSStageSelectMenu__HasActs(work->menu.cursorZone))
                AnimatorSprite__SetAnimation(&work->sprites.animators[SPRITE_BUTTON_1], 0);
            else
                AnimatorSprite__SetAnimation(&work->sprites.animators[SPRITE_BUTTON_1], 8);
        }
        else
        {
            AnimatorSprite__SetAnimation(&work->sprites.animators[SPRITE_BUTTON_1], 11);
        }

        AnimatorSprite__SetAnimation(&work->sprites.animators[SPRITE_BUTTON_1], (u16)(work->sprites.animators[SPRITE_BUTTON_1].animID + 2));
        AnimatorSprite__ProcessAnimation(&work->sprites.animators[SPRITE_BUTTON_1], NULL, NULL);

        if (VSStageSelectMenu__IsRace())
        {
            if (work->menu.actCount < 2)
                work->sprites.animators[SPRITE_BUTTON_2].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
            else
                work->sprites.animators[SPRITE_BUTTON_2].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        }
    }
    else
    {
        u32 stage = VSLobbyMenu__GetChosenStage();
        u8 zone;
        u8 act;

        if (VSStageSelectMenu__IsRace())
        {
            zone = VSStageSelectMenu__RaceStages[stage];
            if (VSStageSelectMenu__HasActs(zone))
                act = VSStageSelectMenu__RaceActs[stage];
            else
                act = 8;
        }
        else
        {
            zone = VSStageSelectMenu__RingStages[stage];
            act  = VSStageSelectMenu__RingActs[stage];
        }

        AnimatorSprite__SetAnimation(&work->sprites.animators[SPRITE_STAGE_NAME], VSStageSelectMenu__GetStageAnim(zone));
        AnimatorSprite__ProcessAnimation(&work->sprites.animators[SPRITE_STAGE_NAME], NULL, NULL);
        AnimatorSprite__SetAnimation(&work->sprites.animators[SPRITE_BUTTON_1], (u16)(act + 2));
        AnimatorSprite__ProcessAnimation(&work->sprites.animators[SPRITE_BUTTON_1], NULL, NULL);
        work->sprites.animators[SPRITE_BUTTON_1].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        work->sprites.animators[SPRITE_BUTTON_2].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    }

    work->flags |= DRAW_FLAG_WINDOW;
    VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Open);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r5, r0
	mov r4, r5
	add r4, #0x50
	mov r1, r5
	mov r6, r5
	mov r0, r4
	add r1, #0x40
	add r6, #0x20
	bl VSStageSelectMenu__InitSprites
	ldr r1, [r5, #0x30]
	mov r0, #1
	tst r0, r1
	beq _02161392
	mov r0, r5
	add r0, #0x50
	bl VSStageSelectMenu__InitSpritesGuest
_02161392:
	ldr r0, =0x00000618
	mov r1, r5
	add r0, r5, r0
	add r1, #0x40
	bl VSStageSelectMenu__InitWindow
	ldr r1, [r5, #0x30]
	mov r0, #1
	tst r0, r1
	bne _021613AE
	mov r0, #6
	mov r1, #0
	bl VSLobbyMenu__SetStatus
_021613AE:
	ldr r1, [r6, #0x10]
	mov r0, #1
	tst r0, r1
	beq _021613BC
	mov r0, #2
	tst r0, r1
	beq _02161448
_021613BC:
	ldrb r0, [r6, #4]
	bl VSStageSelectMenu__GetStageAnim
	mov r1, r0
	mov r0, r4
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r7, r4
	add r7, #0xc8
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	beq _021613FE
	ldrb r0, [r6, #4]
	bl VSStageSelectMenu__HasActs
	cmp r0, #0
	beq _021613F4
	mov r0, r7
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	b _02161406
_021613F4:
	mov r0, r7
	mov r1, #8
	bl AnimatorSprite__SetAnimation
	b _02161406
_021613FE:
	mov r0, r7
	mov r1, #0xb
	bl AnimatorSprite__SetAnimation
_02161406:
	mov r7, r4
	add r7, #0xc8
	ldrh r1, [r7, #0xc]
	mov r0, r7
	add r1, r1, #2
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	mov r0, r7
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	beq _021614C4
	mov r0, #0x4b
	lsl r0, r0, #2
	add r0, r4, r0
	ldrb r1, [r6, #8]
	ldr r2, [r0, #0x3c]
	cmp r1, #2
	bhs _02161440
	mov r1, #1
	orr r1, r2
	str r1, [r0, #0x3c]
	b _021614C4
_02161440:
	mov r1, #1
	bic r2, r1
	str r2, [r0, #0x3c]
	b _021614C4
_02161448:
	bl VSLobbyMenu__GetChosenStage
	mov r6, r0
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	beq _0216146E
	ldr r0, =VSStageSelectMenu__RaceStages
	ldrb r7, [r0, r6]
	mov r0, r7
	bl VSStageSelectMenu__HasActs
	cmp r0, #0
	beq _0216146A
	ldr r0, =VSStageSelectMenu__RaceActs
	ldrb r6, [r0, r6]
	b _02161476
_0216146A:
	mov r6, #8
	b _02161476
_0216146E:
	ldr r0, =VSStageSelectMenu__RingStages
	ldrb r7, [r0, r6]
	ldr r0, =VSStageSelectMenu__RingActs
	ldrb r6, [r0, r6]
_02161476:
	lsl r0, r7, #0x18
	lsr r0, r0, #0x18
	bl VSStageSelectMenu__GetStageAnim
	mov r1, r0
	mov r0, r4
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r7, r4
	add r1, r6, #2
	add r7, #0xc8
	lsl r1, r1, #0x10
	mov r0, r7
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	mov r0, r7
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r2, r4
	add r2, #0xc8
	ldr r1, [r2, #0x3c]
	mov r0, #1
	bic r1, r0
	mov r0, #0x4b
	lsl r0, r0, #2
	str r1, [r2, #0x3c]
	add r2, r4, r0
	ldr r1, [r2, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r2, #0x3c]
_021614C4:
	ldrh r1, [r5, #0x14]
	mov r0, #2
	orr r0, r1
	strh r0, [r5, #0x14]
	ldr r1, =VSStageSelectMenu__State_Open
	mov r0, r5
	bl VSStageSelectMenu__SetState
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The window opens.
NONMATCH_FUNC void VSStageSelectMenu__State_Open(VSStageSelect *work)
{
#ifdef NON_MATCHING
    TouchArea *area;

    if (work->timer > OPEN_TIME)
    {
        for (area = work->sprites.touchAreas; area != &work->sprites.touchAreas[TOUCH_AREA_COUNT]; area++)
            area->responseFlags &= ~TOUCHAREA_RESPONSE_NO_BOUNDS_CHECK;

        work->window.scaleY = SCALE_ONE;
        work->flags |= DRAW_FLAG_ANIMATE | DRAW_FLAG_WINDOW | DRAW_FLAG_SPRITES;

        if ((work->menu.flags & VSSTAGESELECTMENU_FLAG_GUEST) == 0)
        {
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Choose);
        }
        else
        {
            if ((work->menu.flags & VSSTAGESELECTMENU_FLAG_RANDOM) != 0)
                PlaySfxEx(work->sndHandle, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, RANDOM_SEQARC, RANDOM_SEQ);
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_AwaitHost);
        }
    }
    else
    {
        work->window.scaleY = (work->timer << FX32_SHIFT) / OPEN_TIME;
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #8
	mov r4, r0
	ldr r1, =0x00000618
	ldr r0, [r4, #0x10]
	add r5, r4, r1
	cmp r0, #0xc
	bls _0216156A
	mov r2, r4
	mov r0, #0x4b
	add r2, #0x50
	lsl r0, r0, #4
	sub r1, #0x50
	add r0, r2, r0
	add r3, r2, r1
	cmp r0, r3
	beq _02161520
	mov r1, #0x80
_02161514:
	ldr r2, [r0, #0x14]
	bic r2, r1
	str r2, [r0, #0x14]
	add r0, #0x38
	cmp r0, r3
	bne _02161514
_02161520:
	mov r0, #1
	lsl r0, r0, #0xc
	strh r0, [r5, #0x3a]
	ldrh r1, [r4, #0x14]
	mov r0, #7
	orr r0, r1
	strh r0, [r4, #0x14]
	ldr r1, [r4, #0x30]
	mov r0, #1
	tst r0, r1
	bne _02161542
	ldr r1, =VSStageSelectMenu__State_Choose
	mov r0, r4
	bl VSStageSelectMenu__SetState
	add sp, #8
	pop {r3, r4, r5, pc}
_02161542:
	mov r0, #2
	tst r0, r1
	beq _0216155E
	mov r0, #0x25
	str r0, [sp]
	mov r1, #5
	str r1, [sp, #4]
	sub r1, r1, #6
	ldr r0, =0x00000654
	mov r2, r1
	ldr r0, [r4, r0]
	mov r3, r1
	bl PlaySfxEx
_0216155E:
	ldr r1, =VSStageSelectMenu__State_AwaitHost
	mov r0, r4
	bl VSStageSelectMenu__SetState
	add sp, #8
	pop {r3, r4, r5, pc}
_0216156A:
	lsl r0, r0, #0xc
	mov r1, #0xc
	bl _u32_div_f
	strh r0, [r5, #0x3a]
	add sp, #8
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player moves between the zones and the acts, and decides.
NONMATCH_FUNC void VSStageSelectMenu__State_Choose(VSStageSelect *work)
{
#ifdef NON_MATCHING
    AnimatorSprite *sprites      = work->sprites.animators;
    VSStageSelectMenuState *menu = &work->menu;
    TouchArea *areas             = work->sprites.touchAreas;
    BOOL zoneChanged             = FALSE;
    BOOL actReset                = FALSE;
    BOOL moved                   = FALSE;
    BOOL playSfx                 = FALSE;
    TouchArea *area;

    if (work->cancelled)
    {
        work->flags &= ~DRAW_FLAG_SPRITES;
        VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
        return;
    }

    if (VSLobbyMenu__IsTimeUp())
    {
        menu->cursorButton = menu->buttonCount - 1;
        work->flags &= ~DRAW_FLAG_SPRITES;
        VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
        return;
    }

    if (TouchInput__IsTouchOn(&touchInput))
    {
        if ((areas[0].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_3) != 0)
        {
            do
            {
                menu->cursorZone = (menu->cursorZone != 0 ? menu->cursorZone : menu->zoneCount) - 1;
            } while (menu->acts[menu->cursorZone] == 0);
            menu->actCount = menu->acts[menu->cursorZone];
            zoneChanged    = TRUE;
        }
        else if ((areas[1].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_3) != 0)
        {
            do
            {
                if (menu->cursorZone < menu->zoneCount - 1)
                    menu->cursorZone++;
                else
                    menu->cursorZone = 0;
            } while (menu->acts[menu->cursorZone] == 0);
            menu->actCount = menu->acts[menu->cursorZone];
            zoneChanged    = TRUE;
        }
    }
    else if ((padInput.btnPressRepeat & (PAD_KEY_LEFT | PAD_KEY_RIGHT)) != 0)
    {
        if ((padInput.btnPressRepeat & PAD_KEY_LEFT) != 0)
        {
            do
            {
                menu->cursorZone = (menu->cursorZone != 0 ? menu->cursorZone : menu->zoneCount) - 1;
            } while (menu->acts[menu->cursorZone] == 0);
            menu->actCount = menu->acts[menu->cursorZone];
        }
        else if ((padInput.btnPressRepeat & PAD_KEY_RIGHT) != 0)
        {
            do
            {
                if (menu->cursorZone < menu->zoneCount - 1)
                    menu->cursorZone++;
                else
                    menu->cursorZone = 0;
            } while (menu->acts[menu->cursorZone] == 0);
            menu->actCount = menu->acts[menu->cursorZone];
        }
        zoneChanged = TRUE;
    }

    if (zoneChanged)
    {
        AnimatorSprite__SetAnimation(&sprites[SPRITE_STAGE_NAME], VSStageSelectMenu__GetStageAnim(menu->cursorZone));

        if (VSStageSelectMenu__IsRace())
        {
            if (menu->actCount < 2)
            {
                sprites[SPRITE_BUTTON_2].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
                if (menu->cursorButton == 1)
                {
                    actReset           = TRUE;
                    menu->cursorButton = 0;
                    AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_2], VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_2].anim);
                }
            }
            else
            {
                sprites[SPRITE_BUTTON_2].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
            }

            if (VSStageSelectMenu__HasActs(menu->cursorZone))
                AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_1], 0);
            else
                AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_1], 8);

            if (menu->cursorButton != 0)
                AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_1], sprites[SPRITE_BUTTON_1].animID);
            else
                AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_1], (u16)(sprites[SPRITE_BUTTON_1].animID + 2));
        }

        playSfx = TRUE;
    }

    if ((padInput.btnPressRepeat & (PAD_KEY_UP | PAD_KEY_DOWN)) != 0 || actReset || (areas[2].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) != 0
        || (areas[3].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) != 0 || (areas[4].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) != 0)
    {
        // the button that loses the cursor goes back to being still
        if (VSStageSelectMenu__IsRace())
        {
            switch (menu->cursorButton)
            {
                case 0:
                    if (VSStageSelectMenu__HasActs(menu->cursorZone))
                        AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_1], VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_1].anim);
                    else
                        AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_1], 8);
                    break;

                case 1:
                    AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_2], VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_2].anim);
                    break;

                case 2:
                    AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_3], VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_3].anim);
                    break;
            }
        }
        else
        {
            switch (menu->cursorButton)
            {
                case 0:
                    AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_1], VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_1].anim);
                    break;

                case 1:
                    AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_3], VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_3].anim);
                    break;
            }
        }

        if ((areas[2].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) != 0)
        {
            menu->cursorButton = 0;
            moved              = TRUE;
        }
        else if ((areas[3].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) != 0)
        {
            menu->cursorButton = VSStageSelectMenu__IsRace() ? 1 : 0;
            moved              = TRUE;
        }
        else if ((areas[4].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) != 0)
        {
            menu->cursorButton = menu->buttonCount - 1;
            moved              = TRUE;
        }
        else if (!TouchInput__IsTouchOn(&touchInput))
        {
            if ((padInput.btnPressRepeat & PAD_KEY_UP) != 0)
            {
                if (menu->cursorButton == (u8)(menu->buttonCount - 1))
                    menu->cursorButton = menu->actCount - 1;
                else if (menu->cursorButton != 0)
                    menu->cursorButton = menu->cursorButton - 1;
                else
                    menu->cursorButton = menu->buttonCount - 1;
                moved = TRUE;
            }
            else if ((padInput.btnPressRepeat & PAD_KEY_DOWN) != 0)
            {
                if (menu->cursorButton == (u8)(menu->actCount - 1))
                    menu->cursorButton = menu->buttonCount - 1;
                else if (menu->cursorButton < menu->buttonCount - 1)
                    menu->cursorButton++;
                else
                    menu->cursorButton = 0;
                moved = TRUE;
            }
        }

        if (moved)
        {
            menu->arrowPos = 0;
            playSfx        = TRUE;
        }

        if (VSStageSelectMenu__IsRace())
        {
            switch (menu->cursorButton)
            {
                case 0:
                    if (VSStageSelectMenu__HasActs(menu->cursorZone))
                        AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_1], (u16)(VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_1].anim + 2));
                    else
                        AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_1], 10);
                    sprites[SPRITE_HOST_CHOICE].pos.x = VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_1].x + SELECTED_OFFSET_X;
                    sprites[SPRITE_HOST_CHOICE].pos.y = VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_1].y + SELECTED_OFFSET_Y;
                    break;

                case 1:
                    AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_2], (u16)(VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_2].anim + 2));
                    sprites[SPRITE_HOST_CHOICE].pos.x = VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_2].x + SELECTED_OFFSET_X;
                    sprites[SPRITE_HOST_CHOICE].pos.y = VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_2].y + SELECTED_OFFSET_Y;
                    break;

                case 2:
                    AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_3], (u16)(VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_3].anim + 2));
                    sprites[SPRITE_HOST_CHOICE].pos.x = VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_3].x + SELECTED_OFFSET_X;
                    sprites[SPRITE_HOST_CHOICE].pos.y = VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_3].y + SELECTED_OFFSET_Y;
                    break;
            }
        }
        else
        {
            switch (menu->cursorButton)
            {
                case 0:
                    AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_1], (u16)(VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_1].anim + 2));
                    sprites[SPRITE_HOST_CHOICE].pos.x = VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_1].x + SELECTED_OFFSET_X;
                    sprites[SPRITE_HOST_CHOICE].pos.y = VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_1].y + SELECTED_OFFSET_Y;
                    break;

                case 1:
                    AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_3], (u16)(VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_3].anim + 2));
                    sprites[SPRITE_HOST_CHOICE].pos.x = VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_3].x + SELECTED_OFFSET_X;
                    sprites[SPRITE_HOST_CHOICE].pos.y = VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_3].y + SELECTED_OFFSET_Y;
                    break;
            }
        }
    }

    if (playSfx)
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);

    if ((padInput.btnPress & (PAD_BUTTON_A | PAD_BUTTON_START | PAD_BUTTON_X | PAD_BUTTON_Y)) != 0 || (areas[2].responseFlags & TOUCHAREA_RESPONSE_40000) != 0
        || (areas[3].responseFlags & TOUCHAREA_RESPONSE_40000) != 0 || (areas[4].responseFlags & TOUCHAREA_RESPONSE_40000) != 0)
    {
        for (area = work->sprites.touchAreas; area != &work->sprites.touchAreas[TOUCH_AREA_COUNT]; area++)
            area->responseFlags |= TOUCHAREA_RESPONSE_NO_BOUNDS_CHECK;

        VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_ShowChoice);

        if (VSStageSelectMenu__IsRace())
        {
            switch (menu->cursorButton)
            {
                case 0:
                    if (VSStageSelectMenu__HasActs(menu->cursorZone))
                        AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_1], (u16)(VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_1].anim + 1));
                    else
                        AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_1], 9);
                    break;

                case 1:
                    AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_2], (u16)(VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_2].anim + 1));
                    break;

                case 2:
                    AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_3], (u16)(VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_3].anim + 1));
                    break;
            }
        }
        else
        {
            switch (menu->cursorButton)
            {
                case 0:
                    AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_1], (u16)(VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_1].anim + 1));
                    break;

                case 1:
                    AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_3], (u16)(VSStageSelectMenu__SpriteInfo[SPRITE_BUTTON_3].anim + 1));
                    break;
            }
        }

        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
    }
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x14
	mov r1, #0
	mov r6, r0
	mov r5, r6
	mov r4, r6
	str r1, [sp, #0x10]
	str r1, [sp, #0xc]
	mov r7, r1
	str r1, [sp, #8]
	ldr r1, [r6, #0x18]
	add r5, #0x50
	add r4, #0x20
	cmp r1, #0
	beq _021615B8
	ldrh r2, [r6, #0x14]
	mov r1, #4
	bic r2, r1
	ldr r1, =VSStageSelectMenu__State_Close
	strh r2, [r6, #0x14]
	bl VSStageSelectMenu__SetState
	add sp, #0x14
	pop {r4, r5, r6, r7, pc}
_021615B8:
	bl VSLobbyMenu__IsTimeUp
	cmp r0, #0
	beq _021615DA
	ldrb r0, [r4, #7]
	sub r0, r0, #1
	strb r0, [r4, #5]
	ldrh r1, [r6, #0x14]
	mov r0, #4
	bic r1, r0
	strh r1, [r6, #0x14]
	ldr r1, =VSStageSelectMenu__State_Close
	mov r0, r6
	bl VSStageSelectMenu__SetState
	add sp, #0x14
	pop {r4, r5, r6, r7, pc}
_021615DA:
	ldr r0, =touchInput
	mov r3, #1
	ldrh r0, [r0, #0x12]
	tst r0, r3
	beq _0216163E
	ldr r0, =0x000004C4
	lsl r1, r3, #0x15
	ldr r2, [r5, r0]
	tst r1, r2
	beq _0216160E
_021615EE:
	ldrb r0, [r4, #4]
	cmp r0, #0
	beq _021615F6
	b _021615F8
_021615F6:
	ldrb r0, [r4, #6]
_021615F8:
	sub r0, r0, #1
	strb r0, [r4, #4]
	ldrb r0, [r4, #4]
	add r0, r4, r0
	ldrb r0, [r0, #0x14]
	cmp r0, #0
	beq _021615EE
	strb r0, [r4, #8]
	mov r0, #1
	str r0, [sp, #0x10]
	b _02161694
_0216160E:
	add r0, #0x38
	ldr r1, [r5, r0]
	lsl r0, r3, #0x15
	tst r0, r1
	beq _02161694
	mov r0, r7
_0216161A:
	ldrb r2, [r4, #6]
	ldrb r1, [r4, #4]
	sub r2, r2, #1
	cmp r1, r2
	bge _0216162A
	add r1, r1, #1
	strb r1, [r4, #4]
	b _0216162C
_0216162A:
	strb r0, [r4, #4]
_0216162C:
	ldrb r1, [r4, #4]
	add r1, r4, r1
	ldrb r1, [r1, #0x14]
	cmp r1, #0
	beq _0216161A
	mov r0, #1
	strb r1, [r4, #8]
	str r0, [sp, #0x10]
	b _02161694
_0216163E:
	ldr r0, =padInput
	mov r1, #0x30
	ldrh r0, [r0, #8]
	tst r1, r0
	beq _02161694
	mov r1, #0x20
	tst r1, r0
	beq _0216166A
_0216164E:
	ldrb r0, [r4, #4]
	cmp r0, #0
	beq _02161656
	b _02161658
_02161656:
	ldrb r0, [r4, #6]
_02161658:
	sub r0, r0, #1
	strb r0, [r4, #4]
	ldrb r0, [r4, #4]
	add r0, r4, r0
	ldrb r0, [r0, #0x14]
	cmp r0, #0
	beq _0216164E
	strb r0, [r4, #8]
	b _02161690
_0216166A:
	mov r1, #0x10
	tst r0, r1
	beq _02161690
	mov r0, r7
_02161672:
	ldrb r2, [r4, #6]
	ldrb r1, [r4, #4]
	sub r2, r2, #1
	cmp r1, r2
	bge _02161682
	add r1, r1, #1
	strb r1, [r4, #4]
	b _02161684
_02161682:
	strb r0, [r4, #4]
_02161684:
	ldrb r1, [r4, #4]
	add r1, r4, r1
	ldrb r1, [r1, #0x14]
	cmp r1, #0
	beq _02161672
	strb r1, [r4, #8]
_02161690:
	mov r0, #1
	str r0, [sp, #0x10]
_02161694:
	ldr r0, [sp, #0x10]
	cmp r0, #0
	beq _0216172A
	ldrb r0, [r4, #4]
	bl VSStageSelectMenu__GetStageAnim
	mov r1, r0
	mov r0, r5
	bl AnimatorSprite__SetAnimation
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	beq _02161726
	mov r0, #0x4b
	lsl r0, r0, #2
	add r0, r5, r0
	ldrb r1, [r4, #8]
	ldr r2, [r0, #0x3c]
	cmp r1, #2
	bhs _021616DA
	mov r1, #1
	orr r2, r1
	str r2, [r0, #0x3c]
	ldrb r2, [r4, #5]
	cmp r2, #1
	bne _021616E0
	mov r2, #0
	str r1, [sp, #0xc]
	ldr r1, =0x0217DE0C
	strb r2, [r4, #5]
	ldrh r1, [r1, #8]
	bl AnimatorSprite__SetAnimation
	b _021616E0
_021616DA:
	mov r1, #1
	bic r2, r1
	str r2, [r0, #0x3c]
_021616E0:
	mov r0, r5
	str r0, [sp]
	add r0, #0xc8
	str r0, [sp]
	ldrb r0, [r4, #4]
	bl VSStageSelectMenu__HasActs
	cmp r0, #0
	beq _021616FC
	ldr r0, [sp]
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	b _02161704
_021616FC:
	ldr r0, [sp]
	mov r1, #8
	bl AnimatorSprite__SetAnimation
_02161704:
	ldrb r0, [r4, #5]
	cmp r0, #0
	beq _02161716
	ldr r0, [sp]
	mov r1, r0
	ldrh r1, [r1, #0xc]
	bl AnimatorSprite__SetAnimation
	b _02161726
_02161716:
	ldr r0, [sp]
	mov r1, r0
	ldrh r1, [r1, #0xc]
	add r1, r1, #2
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
_02161726:
	mov r0, #1
	str r0, [sp, #8]
_0216172A:
	ldr r0, =padInput
	ldrh r1, [r0, #8]
	mov r0, #0xc0
	tst r0, r1
	bne _0216175A
	ldr r0, [sp, #0xc]
	cmp r0, #0
	bne _0216175A
	ldr r1, =0x00000534
	mov r2, #1
	ldr r0, [r5, r1]
	lsl r2, r2, #0x16
	tst r0, r2
	bne _0216175A
	mov r0, r1
	add r0, #0x38
	ldr r0, [r5, r0]
	tst r0, r2
	bne _0216175A
	add r1, #0x70
	ldr r0, [r5, r1]
	tst r0, r2
	bne _0216175A
	b _021619CC
_0216175A:
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	ldrb r0, [r4, #5]
	beq _021617BA
	cmp r0, #0
	beq _02161772
	cmp r0, #1
	beq _0216179A
	cmp r0, #2
	beq _021617AA
	b _021617E0
_02161772:
	mov r0, r5
	str r0, [sp, #4]
	add r0, #0xc8
	str r0, [sp, #4]
	ldrb r0, [r4, #4]
	bl VSStageSelectMenu__HasActs
	cmp r0, #0
	beq OpeningSonicNameSprite__LetterPositions
	ldr r1, =0x0217DE06
	ldr r0, [sp, #4]
	ldrh r1, [r1, #2]
	bl AnimatorSprite__SetAnimation
	b _021617E0
OpeningSonicNameSprite__LetterPositions:
	ldr r0, [sp, #4]
	mov r1, #8
	bl AnimatorSprite__SetAnimation
	b _021617E0
_0216179A:
	ldr r1, =0x0217DE0C
	mov r0, #0x4b
	ldrh r1, [r1, #8]
	lsl r0, r0, #2
	add r0, r5, r0
	bl AnimatorSprite__SetAnimation
	b _021617E0
_021617AA:
	ldr r1, =0x0217DE0C
	mov r0, #0x19
	ldrh r1, [r1, #0x14]
	lsl r0, r0, #4
	add r0, r5, r0
	bl AnimatorSprite__SetAnimation
	b _021617E0
_021617BA:
	cmp r0, #0
	beq _021617C4
	cmp r0, #1
	beq _021617D2
	b _021617E0
_021617C4:
	ldr r1, =ovl03_0217DDCC
	mov r0, r5
	ldrh r1, [r1, #0x3c]
	add r0, #0xc8
	bl AnimatorSprite__SetAnimation
	b _021617E0
_021617D2:
	ldr r1, =0x0217DE0C
	mov r0, #0x19
	ldrh r1, [r1, #0x14]
	lsl r0, r0, #4
	add r0, r5, r0
	bl AnimatorSprite__SetAnimation
_021617E0:
	ldr r1, =0x00000534
	mov r2, #1
	ldr r0, [r5, r1]
	lsl r2, r2, #0x16
	tst r0, r2
	beq _021617F4
	mov r0, #0
	strb r0, [r4, #5]
	mov r7, #1
	b _021618AE
_021617F4:
	mov r0, r1
	add r0, #0x38
	ldr r0, [r5, r0]
	tst r0, r2
	beq _02161812
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	beq _0216180A
	mov r0, #1
	b _0216180C
_0216180A:
	mov r0, #0
_0216180C:
	strb r0, [r4, #5]
	mov r7, #1
	b _021618AE
_02161812:
	add r1, #0x70
	ldr r0, [r5, r1]
	tst r0, r2
	beq _02161824
	ldrb r0, [r4, #7]
	mov r7, #1
	sub r0, r0, #1
	strb r0, [r4, #5]
	b _021618AE
_02161824:
	ldr r0, =touchInput
	ldrh r1, [r0, #0x12]
	mov r0, #1
	tst r0, r1
	bne _021618AE
	ldr r0, =padInput
	mov r1, #0x40
	ldrh r0, [r0, #8]
	tst r1, r0
	beq _0216185E
	ldrb r0, [r4, #7]
	ldrb r1, [r4, #5]
	sub r0, r0, #1
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	cmp r1, r0
	bne _0216184E
	ldrb r0, [r4, #8]
	sub r0, r0, #1
	strb r0, [r4, #5]
	b _0216185A
_0216184E:
	cmp r1, #0
	beq _02161858
	sub r0, r1, #1
	strb r0, [r4, #5]
	b _0216185A
_02161858:
	strb r0, [r4, #5]
_0216185A:
	mov r7, #1
	b _021618AE
_0216185E:
	mov r1, #0x80
	tst r0, r1
	beq _021618AE
	ldrb r1, [r4, #8]
	ldrb r0, [r4, #5]
	sub r1, r1, #1
	lsl r1, r1, #0x18
	lsr r1, r1, #0x18
	cmp r0, r1
	bne _0216187A
	ldrb r0, [r4, #7]
	sub r0, r0, #1
	strb r0, [r4, #5]
	b _021618AC
_0216187A:
	ldrb r1, [r4, #7]
	sub r1, r1, #1
	cmp r0, r1
	bge _021618A8
	add r0, r0, #1
	strb r0, [r4, #5]
	b _021618AC
_021618A8:
	mov r0, #0
	strb r0, [r4, #5]
_021618AC:
	mov r7, #1
_021618AE:
	cmp r7, #0
	beq _021618BA
	mov r0, #0
	strh r0, [r4, #0xc]
	mov r0, #1
	str r0, [sp, #8]
_021618BA:
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	ldrb r0, [r4, #5]
	beq _0216196E
	cmp r0, #0
	beq _021618D2
	cmp r0, #1
	beq _02161916
	cmp r0, #2
	beq _02161942
	b _021619CC
_021618D2:
	ldrb r0, [r4, #4]
	mov r7, r5
	add r7, #0xc8
	bl VSStageSelectMenu__HasActs
	cmp r0, #0
	beq _021618F2
	ldr r1, =0x0217DE06
	mov r0, r7
	ldrh r1, [r1, #2]
	add r1, r1, #2
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	b _021618FA
_021618F2:
	mov r0, r7
	mov r1, #0xa
	bl AnimatorSprite__SetAnimation
_021618FA:
	ldr r1, =0x0217DE06
	mov r2, #4
	ldrsh r1, [r1, r2]
	mov r0, #0x32
	lsl r0, r0, #4
	add r0, r5, r0
	add r1, r1, #6
	strh r1, [r0, #8]
	ldr r1, =0x0217DE06
	mov r2, #6
	ldrsh r1, [r1, r2]
	add r1, #0xa
	strh r1, [r0, #0xa]
	b _021619CC
_02161916:
	ldr r7, =0x0217DE12
	mov r0, #0x4b
	ldrh r1, [r7, #2]
	lsl r0, r0, #2
	add r0, r5, r0
	add r1, r1, #2
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r1, #4
	ldrsh r1, [r7, r1]
	mov r0, #0x32
	lsl r0, r0, #4
	add r0, r5, r0
	add r1, r1, #6
	strh r1, [r0, #8]
	mov r1, #6
	ldrsh r1, [r7, r1]
	add r1, #0xa
	strh r1, [r0, #0xa]
	b _021619CC
_02161942:
	ldr r7, =0x0217DE1E
	mov r0, #0x19
	ldrh r1, [r7, #2]
	lsl r0, r0, #4
	add r0, r5, r0
	add r1, r1, #2
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r1, #4
	ldrsh r1, [r7, r1]
	mov r0, #0x32
	lsl r0, r0, #4
	add r0, r5, r0
	add r1, r1, #6
	strh r1, [r0, #8]
	mov r1, #6
	ldrsh r1, [r7, r1]
	add r1, #0xa
	strh r1, [r0, #0xa]
	b _021619CC
_0216196E:
	cmp r0, #0
	beq _02161978
	cmp r0, #1
	beq _021619A2
	b _021619CC
_02161978:
	ldr r7, =0x0217DE06
	mov r0, r5
	ldrh r1, [r7, #2]
	add r0, #0xc8
	add r1, r1, #2
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r1, #4
	ldrsh r1, [r7, r1]
	mov r0, #0x32
	lsl r0, r0, #4
	add r0, r5, r0
	add r1, r1, #6
	strh r1, [r0, #8]
	mov r1, #6
	ldrsh r1, [r7, r1]
	add r1, #0xa
	strh r1, [r0, #0xa]
	b _021619CC
_021619A2:
	ldr r7, =0x0217DE1E
	mov r0, #0x19
	ldrh r1, [r7, #2]
	lsl r0, r0, #4
	add r0, r5, r0
	add r1, r1, #2
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r1, #4
	ldrsh r1, [r7, r1]
	mov r0, #0x32
	lsl r0, r0, #4
	add r0, r5, r0
	add r1, r1, #6
	strh r1, [r0, #8]
	mov r1, #6
	ldrsh r1, [r7, r1]
	add r1, #0xa
	strh r1, [r0, #0xa]
_021619CC:
	ldr r0, [sp, #8]
	cmp r0, #0
	beq _021619D8
	mov r0, #2
	bl PlaySysMenuNavSfx
_021619D8:
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	ldr r0, =0x00000C09
	tst r0, r1
	bne _02161A00
	ldr r1, =0x00000534
	mov r2, #1
	ldr r0, [r5, r1]
	lsl r2, r2, #0x12
	tst r0, r2
	bne _02161A00
	mov r0, r1
	add r0, #0x38
	ldr r0, [r5, r0]
	tst r0, r2
	bne _02161A00
	add r1, #0x70
	ldr r0, [r5, r1]
	tst r0, r2
	beq _02161AC8
_02161A00:
	mov r0, #0x4b
	lsl r0, r0, #4
	add r1, r5, r0
	ldr r0, =0x000005C8
	add r0, r5, r0
	cmp r1, r0
	beq _02161A1C
	mov r2, #0x80
_02161A10:
	ldr r3, [r1, #0x14]
	orr r3, r2
	str r3, [r1, #0x14]
	add r1, #0x38
	cmp r1, r0
	bne _02161A10
_02161A1C:
	ldr r1, =VSStageSelectMenu__State_ShowChoice
	mov r0, r6
	bl VSStageSelectMenu__SetState
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	ldrb r0, [r4, #5]
	beq _02161A90
	cmp r0, #0
	beq _02161A3C
	cmp r0, #1
	beq _02161A64
	cmp r0, #2
	beq _02161A7A
	b _02161AC2
_02161A3C:
	ldrb r0, [r4, #4]
	ldr r6, =0x0217DE06
	add r5, #0xc8
	bl VSStageSelectMenu__HasActs
	cmp r0, #0
	beq _02161A5A
	ldrh r1, [r6, #2]
	mov r0, r5
	add r1, r1, #1
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	b _02161AC2
_02161A5A:
	mov r0, r5
	mov r1, #9
	bl AnimatorSprite__SetAnimation
	b _02161AC2
_02161A64:
	ldr r1, =0x0217DE0C
	mov r0, #0x4b
	ldrh r1, [r1, #8]
	lsl r0, r0, #2
	add r0, r5, r0
	add r1, r1, #1
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	b _02161AC2
_02161A7A:
	ldr r1, =0x0217DE0C
	mov r0, #0x19
	ldrh r1, [r1, #0x14]
	lsl r0, r0, #4
	add r0, r5, r0
	add r1, r1, #1
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	b _02161AC2
_02161A90:
	cmp r0, #0
	beq _02161A9A
	cmp r0, #1
	beq _02161AAE
	b _02161AC2
_02161A9A:
	ldr r1, =ovl03_0217DDCC
	add r5, #0xc8
	ldrh r1, [r1, #0x3c]
	mov r0, r5
	add r1, r1, #1
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	b _02161AC2
_02161AAE:
	ldr r1, =0x0217DE0C
	mov r0, #0x19
	ldrh r1, [r1, #0x14]
	lsl r0, r0, #4
	add r0, r5, r0
	add r1, r1, #1
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
_02161AC2:
	mov r0, #0
	bl PlaySysMenuNavSfx
_02161AC8:
	add sp, #0x14
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The chosen button is shown for a while.
NONMATCH_FUNC void VSStageSelectMenu__State_ShowChoice(VSStageSelect *work)
{
#ifdef NON_MATCHING
    if (work->cancelled)
    {
        work->flags &= ~DRAW_FLAG_SPRITES;
        VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
    }
    else if (work->timer > SHOW_CHOICE_TIME)
    {
        work->flags &= ~DRAW_FLAG_SPRITES;
        VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
    }
#else
    // clang-format off
	push {r3, lr}
	ldr r1, [r0, #0x18]
	cmp r1, #0
	beq _02161B0C
	ldrh r2, [r0, #0x14]
	mov r1, #4
	bic r2, r1
	ldr r1, =VSStageSelectMenu__State_Close
	strh r2, [r0, #0x14]
	bl VSStageSelectMenu__SetState
	pop {r3, pc}
_02161B0C:
	ldr r1, [r0, #0x10]
	cmp r1, #0x20
	bls _02161B20
	ldrh r2, [r0, #0x14]
	mov r1, #4
	bic r2, r1
	ldr r1, =VSStageSelectMenu__State_Close
	strh r2, [r0, #0x14]
	bl VSStageSelectMenu__SetState
_02161B20:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The window closes.
NONMATCH_FUNC void VSStageSelectMenu__State_Close(VSStageSelect *work)
{
#ifdef NON_MATCHING
    if (work->timer > OPEN_TIME)
    {
        work->window.scaleY = 0;
        work->flags &= ~(DRAW_FLAG_ANIMATE | DRAW_FLAG_WINDOW | DRAW_FLAG_SPRITES);
        VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Closed);
    }
    else
    {
        work->window.scaleY = ((OPEN_TIME - work->timer) << FX32_SHIFT) / OPEN_TIME;
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r1, =0x00000618
	ldr r2, [r0, #0x10]
	add r4, r0, r1
	cmp r2, #0xc
	bls _02161B48
	mov r1, #0
	strh r1, [r4, #0x3a]
	ldrh r2, [r0, #0x14]
	mov r1, #7
	bic r2, r1
	ldr r1, =VSStageSelectMenu__State_Closed
	strh r2, [r0, #0x14]
	bl VSStageSelectMenu__SetState
	pop {r4, pc}
_02161B48:
	mov r1, #0xc
	sub r0, r1, r2
	lsl r0, r0, #0xc
	bl _u32_div_f
	strh r0, [r4, #0x3a]
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tells the lobby what was chosen and releases what the menu showed.
NONMATCH_FUNC void VSStageSelectMenu__State_Closed(VSStageSelect *work)
{
#ifdef NON_MATCHING
    VSStageSelectMenuState *menu = &work->menu;
    Task **task;

    work->flags &= ~(DRAW_FLAG_ANIMATE | DRAW_FLAG_WINDOW | DRAW_FLAG_SPRITES);

    if ((menu->flags & VSSTAGESELECTMENU_FLAG_GUEST) != 0)
    {
        VSLobbyMenu__SetStatus(LOBBY_MESSAGE_NONE, 0);
    }
    else if (VSStageSelectMenu__IsRace())
    {
        if (menu->cursorZone >= ZONE_WITH_ACTS_END)
        {
            switch (menu->cursorButton)
            {
                case 0:
                case 1:
                    VSLobbyMenu__SetStatus(LOBBY_MESSAGE_RACE_ZONE, menu->cursorZone);
                    break;

                case 2:
                    VSLobbyMenu__SetStatus(LOBBY_MESSAGE_BACK, 0);
                    break;
            }
        }
        else
        {
            switch (menu->cursorButton)
            {
                case 0:
                    VSLobbyMenu__SetStatus(LOBBY_MESSAGE_RACE_ACT1, menu->cursorZone);
                    break;

                case 1:
                    VSLobbyMenu__SetStatus(LOBBY_MESSAGE_RACE_ACT2, menu->cursorZone);
                    break;

                case 2:
                    VSLobbyMenu__SetStatus(LOBBY_MESSAGE_BACK, 0);
                    break;
            }
        }
    }
    else
    {
        switch (menu->cursorButton)
        {
            case 0:
                VSLobbyMenu__SetStatus(LOBBY_MESSAGE_RING_STAGE, menu->cursorZone);
                break;

            case 1:
                VSLobbyMenu__SetStatus(LOBBY_MESSAGE_BACK, 0);
                break;
        }
    }

    VSStageSelectMenu__ReleaseWindow(&work->window);
    VSStageSelectMenu__ReleaseSprites(&work->sprites);

    for (task = work->tasks; task != &work->tasks[TASK_COUNT]; task++)
    {
        DestroyTask(*task);
        *task = NULL;
    }

    if (!work->cancelled)
    {
        menu->status = VSSTAGESELECTMENU_STATUS_CLOSED;
    }
    else
    {
        if ((menu->flags & VSSTAGESELECTMENU_FLAG_GUEST) != 0 && VSRoomManager__CheckUsingNetwork_2() && work->loading)
        {
            ReleaseStageCommonArchives();
            FlushStageArea();
        }
        menu->status = VSSTAGESELECTMENU_STATUS_ABORTED;
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	ldrh r1, [r7, #0x14]
	mov r4, r7
	mov r0, #7
	bic r1, r0
	add r4, #0x20
	strh r1, [r7, #0x14]
	ldr r1, [r4, #0x10]
	mov r0, #1
	tst r0, r1
	beq _02161B82
	mov r0, #2
	mov r1, #0
	bl VSLobbyMenu__SetStatus
	b _02161BF8
_02161B82:
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	beq _02161BDA
	ldrb r1, [r4, #4]
	ldrb r0, [r4, #5]
	cmp r1, #7
	blo _02161BB2
	cmp r0, #0
	beq _02161BA0
	cmp r0, #1
	beq _02161BA0
	cmp r0, #2
	beq _02161BA8
	b _02161BF8
_02161BA0:
	mov r0, #0xc
	bl VSLobbyMenu__SetStatus
	b _02161BF8
_02161BA8:
	mov r0, #0xb
	mov r1, #0
	bl VSLobbyMenu__SetStatus
	b _02161BF8
_02161BB2:
	cmp r0, #0
	beq _02161BC0
	cmp r0, #1
	beq _02161BC8
	cmp r0, #2
	beq _02161BD0
	b _02161BF8
_02161BC0:
	mov r0, #9
	bl VSLobbyMenu__SetStatus
	b _02161BF8
_02161BC8:
	mov r0, #0xa
	bl VSLobbyMenu__SetStatus
	b _02161BF8
_02161BD0:
	mov r0, #0xb
	mov r1, #0
	bl VSLobbyMenu__SetStatus
	b _02161BF8
_02161BDA:
	ldrb r0, [r4, #5]
	cmp r0, #0
	beq _02161BE6
	cmp r0, #1
	beq _02161BF0
	b _02161BF8
_02161BE6:
	ldrb r1, [r4, #4]
	mov r0, #7
	bl VSLobbyMenu__SetStatus
	b _02161BF8
_02161BF0:
	mov r0, #0xb
	mov r1, #0
	bl VSLobbyMenu__SetStatus
_02161BF8:
	ldr r0, =0x00000618
	add r0, r7, r0
	bl VSStageSelectMenu__ReleaseWindow
	mov r0, r7
	add r0, #0x50
	bl VSStageSelectMenu__ReleaseSprites
	mov r5, r7
	mov r0, #0xc
	beq _02161C20
	mov r6, r7
	add r6, #0xc
_02161C12:
	ldr r0, [r5, #0]
	bl DestroyTask
	mov r0, #0
	stmia r5!, {r0}
	cmp r5, r6
	bne _02161C12
_02161C20:
	ldr r0, [r7, #0x18]
	cmp r0, #0
	bne _02161C2C
	mov r0, #2
	str r0, [r4]
	pop {r3, r4, r5, r6, r7, pc}
_02161C2C:
	ldr r1, [r4, #0x10]
	mov r0, #1
	tst r0, r1
	beq _02161C4A
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _02161C4A
	ldr r0, [r7, #0x1c]
	cmp r0, #0
	beq _02161C4A
	bl ReleaseStageCommonArchives
	bl FlushStageArea
_02161C4A:
	mov r0, #4
	str r0, [r4]
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The guest waits for the host's stage, or watches the stages go by when it is chosen at random.
NONMATCH_FUNC void VSStageSelectMenu__State_AwaitHost(VSStageSelect *work)
{
#ifdef NON_MATCHING
    AnimatorSprite *sprites = work->sprites.animators;
    u32 flags               = work->menu.flags;
    u32 stage;
    u8 zone;
    u8 act;

    if (work->cancelled)
    {
        if ((flags & VSSTAGESELECTMENU_FLAG_RANDOM) != 0)
            NNS_SndPlayerStopSeq(work->sndHandle, 0);
        work->flags &= ~DRAW_FLAG_SPRITES;
        VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
        return;
    }

    if ((flags & VSSTAGESELECTMENU_FLAG_RANDOM) == 0)
        stage = VSLobbyMenu__GetChosenStage();
    else if (work->timer > SHOW_STAGE_TIME)
        stage = VSLobbyMenu__GetChosenStage();
    else
        stage = VSLobbyMenu__GetRandomStage();

    if (VSStageSelectMenu__IsRace())
    {
        zone = VSStageSelectMenu__RaceStages[stage];
        act  = VSStageSelectMenu__RaceActs[stage];
    }
    else
    {
        zone = VSStageSelectMenu__RingStages[stage];
        act  = VSStageSelectMenu__RingActs[stage];
    }

    AnimatorSprite__SetAnimation(&sprites[SPRITE_STAGE_NAME], VSStageSelectMenu__GetStageAnim(zone));

    if (act == 0)
    {
        sprites[SPRITE_BUTTON_2].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        sprites[SPRITE_BUTTON_1].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;

        if (VSStageSelectMenu__IsRace())
        {
            u16 anim;

            if (VSStageSelectMenu__HasActs(zone))
                anim = 2;
            else
                anim = 10;

            if (sprites[SPRITE_BUTTON_1].animID != anim)
            {
                AnimatorSprite__SetAnimation(&sprites[SPRITE_BUTTON_1], anim);
                AnimatorSprite__ProcessAnimation(&sprites[SPRITE_BUTTON_1], NULL, NULL);
            }
        }
    }
    else
    {
        sprites[SPRITE_BUTTON_1].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        sprites[SPRITE_BUTTON_2].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
    }

    if ((work->menu.flags & VSSTAGESELECTMENU_FLAG_RANDOM) == 0)
    {
        PlaySysSfx(SYS_SFX_STAGE);
        if (VSRoomManager__CheckUsingNetwork_2())
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_AwaitSync);
        else
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_ShowStage);
    }
    else if (work->timer > SHOW_STAGE_TIME)
    {
        NNS_SndPlayerStopSeq(work->sndHandle, 0);
        PlaySysSfx(SYS_SFX_STAGE);
        if (VSRoomManager__CheckUsingNetwork_2())
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_AwaitSync);
        else
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_ShowStage);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r5, r0
	ldr r0, [r5, #0x18]
	mov r4, r5
	add r4, #0x50
	cmp r0, #0
	ldr r1, [r5, #0x30]
	beq _02161C86
	mov r0, #2
	tst r0, r1
	beq _02161C74
	ldr r0, =0x00000654
	mov r1, #0
	ldr r0, [r5, r0]
	bl NNS_SndPlayerStopSeq
_02161C74:
	ldrh r1, [r5, #0x14]
	mov r0, #4
	bic r1, r0
	strh r1, [r5, #0x14]
	ldr r1, =VSStageSelectMenu__State_Close
	mov r0, r5
	bl VSStageSelectMenu__SetState
	pop {r3, r4, r5, r6, r7, pc}
_02161C86:
	mov r0, #2
	tst r0, r1
	bne _02161C94
	bl VSLobbyMenu__GetChosenStage
	mov r6, r0
	b _02161CA8
_02161C94:
	ldr r0, [r5, #0x10]
	cmp r0, #0x78
	bls _02161CA2
	bl VSLobbyMenu__GetChosenStage
	mov r6, r0
	b _02161CA8
_02161CA2:
	bl VSLobbyMenu__GetRandomStage
	mov r6, r0
_02161CA8:
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	beq _02161CB8
	ldr r0, =VSStageSelectMenu__RaceStages
	ldrb r7, [r0, r6]
	ldr r0, =VSStageSelectMenu__RaceActs
	b _02161CBE
_02161CB8:
	ldr r0, =VSStageSelectMenu__RingStages
	ldrb r7, [r0, r6]
	ldr r0, =VSStageSelectMenu__RingActs
_02161CBE:
	ldrb r6, [r0, r6]
	lsl r0, r7, #0x18
	lsr r0, r0, #0x18
	bl VSStageSelectMenu__GetStageAnim
	mov r1, r0
	mov r0, r4
	bl AnimatorSprite__SetAnimation
	cmp r6, #0
	bne _02161D1E
	mov r0, #0x4b
	lsl r0, r0, #2
	add r2, r4, r0
	ldr r1, [r2, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r2, #0x3c]
	add r4, #0xc8
	ldr r1, [r4, #0x3c]
	mov r0, #1
	bic r1, r0
	str r1, [r4, #0x3c]
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	beq _02161D38
	lsl r0, r7, #0x18
	lsr r0, r0, #0x18
	bl VSStageSelectMenu__HasActs
	cmp r0, #0
	beq _02161D04
	mov r1, #2
	b _02161D06
_02161D04:
	mov r1, #0xa
_02161D06:
	ldrh r0, [r4, #0xc]
	cmp r0, r1
	beq _02161D38
	mov r0, r4
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	b _02161D38
_02161D1E:
	mov r2, r4
	add r2, #0xc8
	ldr r1, [r2, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r2, #0x3c]
	mov r0, #0x4b
	lsl r0, r0, #2
	add r2, r4, r0
	ldr r1, [r2, #0x3c]
	mov r0, #1
	bic r1, r0
	str r1, [r2, #0x3c]
_02161D38:
	ldr r1, [r5, #0x30]
	mov r0, #2
	tst r0, r1
	bne _02161D62
	mov r0, #6
	bl PlaySysSfx
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _02161D58
	ldr r1, =VSStageSelectMenu__State_AwaitSync
	mov r0, r5
	bl VSStageSelectMenu__SetState
	pop {r3, r4, r5, r6, r7, pc}
_02161D58:
	ldr r1, =VSStageSelectMenu__State_ShowStage
	mov r0, r5
	bl VSStageSelectMenu__SetState
	pop {r3, r4, r5, r6, r7, pc}
_02161D62:
	ldr r0, [r5, #0x10]
	cmp r0, #0x78
	bls _02161D92
	ldr r0, =0x00000654
	mov r1, #0
	ldr r0, [r5, r0]
	bl NNS_SndPlayerStopSeq
	mov r0, #6
	bl PlaySysSfx
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _02161D8A
	ldr r1, =VSStageSelectMenu__State_AwaitSync
	mov r0, r5
	bl VSStageSelectMenu__SetState
	pop {r3, r4, r5, r6, r7, pc}
_02161D8A:
	ldr r1, =VSStageSelectMenu__State_ShowStage
	mov r0, r5
	bl VSStageSelectMenu__SetState
_02161D92:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The stage is shown for a while, when the match is wireless.
NONMATCH_FUNC void VSStageSelectMenu__State_ShowStage(VSStageSelect *work)
{
#ifdef NON_MATCHING
    if (work->cancelled)
    {
        work->flags &= ~DRAW_FLAG_SPRITES;
        VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
    }
    else if (work->timer > SHOW_STAGE_TIME)
    {
        work->flags &= ~DRAW_FLAG_SPRITES;
        VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
    }
#else
    // clang-format off
	push {r3, lr}
	ldr r1, [r0, #0x18]
	cmp r1, #0
	beq _02161DCC
	ldrh r2, [r0, #0x14]
	mov r1, #4
	bic r2, r1
	ldr r1, =VSStageSelectMenu__State_Close
	strh r2, [r0, #0x14]
	bl VSStageSelectMenu__SetState
	pop {r3, pc}
_02161DCC:
	ldr r1, [r0, #0x10]
	cmp r1, #0x78
	bls _02161DE0
	ldrh r2, [r0, #0x14]
	mov r1, #4
	bic r2, r1
	ldr r1, =VSStageSelectMenu__State_Close
	strh r2, [r0, #0x14]
	bl VSStageSelectMenu__SetState
_02161DE0:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only: waits for the connection with the other console before the stage is loaded with it connected.
NONMATCH_FUNC void VSStageSelectMenu__State_AwaitSync(VSStageSelect *work)
{
#ifdef NON_MATCHING
    AnimatorSprite *sprites = work->sprites.animators;
    u32 i;

    if (work->cancelled)
    {
        work->flags &= ~DRAW_FLAG_SPRITES;
        VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
        return;
    }

    if (VSRoomManager__Func_2061A24())
    {
        VSRoomManager__IsHost();
        VSLobbyMenu__SetStatus(LOBBY_MESSAGE_NONE, 0);

        for (i = SPRITE_TITLE; i < SPRITE_COUNT; i++)
        {
            AnimatorSprite__SetAnimation(&sprites[i], VSStageSelectMenu__SpriteInfo[i].anim);
            sprites[i].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
            AnimatorSprite__ProcessAnimation(&sprites[i], NULL, NULL);
        }

        VSRoomManager__PrepareSendBuffer();
        VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_AwaitSend);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r1, r0
	ldr r1, [r1, #0x18]
	mov r4, r0
	add r4, #0x50
	str r0, [sp]
	cmp r1, #0
	beq _02161E0C
	mov r1, r0
	ldrh r2, [r1, #0x14]
	mov r1, #4
	bic r2, r1
	mov r1, r0
	strh r2, [r1, #0x14]
	ldr r1, =VSStageSelectMenu__State_Close
	bl VSStageSelectMenu__SetState
	pop {r3, r4, r5, r6, r7, pc}
_02161E0C:
	bl VSRoomManager__Func_2061A24
	cmp r0, #0
	beq _02161E5A
	bl VSRoomManager__IsHost
	mov r0, #2
	mov r1, #0
	bl VSLobbyMenu__SetStatus
	mov r0, #0xe1
	lsl r0, r0, #2
	ldr r5, =0x0217DE5A
	mov r6, #9
	add r4, r4, r0
	mov r7, #1
_02161E2C:
	ldrh r1, [r5, #2]
	mov r0, r4
	bl AnimatorSprite__SetAnimation
	ldr r0, [r4, #0x3c]
	mov r1, #0
	bic r0, r7
	str r0, [r4, #0x3c]
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r6, r6, #1
	add r4, #0x64
	add r5, #0xc
	cmp r6, #0xc
	blo _02161E2C
	bl VSRoomManager__PrepareSendBuffer
	ldr r0, [sp]
	ldr r1, =VSStageSelectMenu__State_AwaitSend
	bl VSStageSelectMenu__SetState
_02161E5A:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only: waits for what was sent to arrive.
NONMATCH_FUNC void VSStageSelectMenu__State_AwaitSend(VSStageSelect *work)
{
#ifdef NON_MATCHING
    if (work->cancelled)
    {
        work->flags &= ~DRAW_FLAG_SPRITES;
        VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
        return;
    }

    if (VSRoomManager__Func_2061A24() && VSRoomManager__Func_20619B4())
    {
        VSRoomManager__PrepareSendBuffer();
        VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_AwaitReady);
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x18]
	cmp r1, #0
	beq _02161E82
	ldrh r2, [r4, #0x14]
	mov r1, #4
	bic r2, r1
	ldr r1, =VSStageSelectMenu__State_Close
	strh r2, [r4, #0x14]
	bl VSStageSelectMenu__SetState
	pop {r4, pc}
_02161E82:
	bl VSRoomManager__Func_2061A24
	cmp r0, #0
	beq _02161E9E
	bl VSRoomManager__Func_20619B4
	cmp r0, #0
	beq _02161E9E
	bl VSRoomManager__PrepareSendBuffer
	ldr r1, =VSStageSelectMenu__State_AwaitReady
	mov r0, r4
	bl VSStageSelectMenu__SetState
_02161E9E:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only: waits for the other console to be ready.
NONMATCH_FUNC void VSStageSelectMenu__State_AwaitReady(VSStageSelect *work)
{
#ifdef NON_MATCHING
    if (work->cancelled)
    {
        work->flags &= ~DRAW_FLAG_SPRITES;
        VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
        return;
    }

    if (VSRoomManager__Func_20619B4())
    {
        VSLobbyMenu__RemoveFlag(LOBBY_FLAG_SYNC);
        VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_StartLoading);
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x18]
	cmp r1, #0
	beq _02161EC2
	ldrh r2, [r4, #0x14]
	mov r1, #4
	bic r2, r1
	ldr r1, =VSStageSelectMenu__State_Close
	strh r2, [r4, #0x14]
	bl VSStageSelectMenu__SetState
	pop {r4, pc}
_02161EC2:
	bl VSRoomManager__Func_20619B4
	cmp r0, #0
	beq _02161ED8
	mov r0, #3
	bl VSLobbyMenu__RemoveFlag
	ldr r1, =VSStageSelectMenu__State_StartLoading
	mov r0, r4
	bl VSStageSelectMenu__SetState
_02161ED8:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only: starts to load the stage.
NONMATCH_FUNC void VSStageSelectMenu__State_StartLoading(VSStageSelect *work)
{
#ifdef NON_MATCHING
    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_12:
            VSRoomManager__Func_206150C();
            break;

        case VSROOMMANAGER_STATUS_22:
            VSRoomManager__Func_206147C();
            break;

        case VSROOMMANAGER_STATUS_13:
        case VSROOMMANAGER_STATUS_21:
            break;

        case VSROOMMANAGER_STATUS_0:
            work->cancelled = TRUE;
            work->flags &= ~DRAW_FLAG_SPRITES;
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
            break;

        default:
            if (VSRoomManager__IsHost())
                InitGameDataLoadContext(GAMEDATA_FILEREQ_MODE_FROM_WIRELESS_PARENT);
            else
                InitGameDataLoadContext(GAMEDATA_FILEREQ_MODE_FROM_CARD);

            if (VSLobbyMenu__IsFirstMatch())
                VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_LoadCommon);
            else
                VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_StartStageLoad);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bgt _02161EF4
	beq _02161F28
	b _02161F3E
_02161EF4:
	sub r0, #0xc
	cmp r0, #0xa
	bhi _02161F3E
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02161F06:
	.hword _02161F1C - _02161F06 - 2
	.hword _02161F26 - _02161F06 - 2
	.hword _02161F3E - _02161F06 - 2
	.hword _02161F3E - _02161F06 - 2
	.hword _02161F3E - _02161F06 - 2
	.hword _02161F3E - _02161F06 - 2
	.hword _02161F3E - _02161F06 - 2
	.hword _02161F3E - _02161F06 - 2
	.hword _02161F3E - _02161F06 - 2
	.hword _02161F20 - _02161F06 - 2
	.hword _02161F22 - _02161F06 - 2
_02161F1C:
	bl VSRoomManager__Func_206150C
_02161F20:
	pop {r4, pc}
_02161F22:
	bl VSRoomManager__Func_206147C
_02161F26:
	pop {r4, pc}
_02161F28:
	mov r0, #1
	str r0, [r4, #0x18]
	ldrh r1, [r4, #0x14]
	mov r0, #4
	bic r1, r0
	strh r1, [r4, #0x14]
	ldr r1, =VSStageSelectMenu__State_Close
	mov r0, r4
	bl VSStageSelectMenu__SetState
	pop {r4, pc}
_02161F3E:
	bl VSRoomManager__IsHost
	cmp r0, #0
	beq _02161F4E
	mov r0, #1
	bl InitGameDataLoadContext
	b _02161F54
_02161F4E:
	mov r0, #0
	bl InitGameDataLoadContext
_02161F54:
	bl VSLobbyMenu__IsFirstMatch
	cmp r0, #0
	beq _02161F66
	ldr r1, =VSStageSelectMenu__State_LoadCommon
	mov r0, r4
	bl VSStageSelectMenu__SetState
	pop {r4, pc}
_02161F66:
	ldr r1, =VSStageSelectMenu__State_StartStageLoad
	mov r0, r4
	bl VSStageSelectMenu__SetState
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only: loads the files every stage uses.
NONMATCH_FUNC void VSStageSelectMenu__State_LoadCommon(VSStageSelect *work)
{
#ifdef NON_MATCHING
    switch (LoadStageCommonAssets())
    {
        case GAMEDATA_FILEREQ_STATUS_ACTIVE:
            break;

        case GAMEDATA_FILEREQ_STATUS_COMPLETE:
            if (VSRoomManager__IsHost())
                InitGameDataLoadContext(GAMEDATA_FILEREQ_MODE_FROM_WIRELESS_PARENT);
            else
                InitGameDataLoadContext(GAMEDATA_FILEREQ_MODE_FROM_CARD);
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_AwaitPartner1);
            break;

        case GAMEDATA_FILEREQ_STATUS_ERROR:
            work->cancelled = TRUE;
            ReleaseStageCommonArchives();
            work->flags &= ~DRAW_FLAG_SPRITES;
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl LoadStageCommonAssets
	cmp r0, #0
	beq _02161FCA
	cmp r0, #1
	beq _02161F92
	cmp r0, #2
	beq _02161FB2
	pop {r4, pc}
_02161F92:
	bl VSRoomManager__IsHost
	cmp r0, #0
	beq _02161FA2
	mov r0, #1
	bl InitGameDataLoadContext
	b _02161FA8
_02161FA2:
	mov r0, #0
	bl InitGameDataLoadContext
_02161FA8:
	ldr r1, =VSStageSelectMenu__State_AwaitPartner1
	mov r0, r4
	bl VSStageSelectMenu__SetState
	pop {r4, pc}
_02161FB2:
	mov r0, #1
	str r0, [r4, #0x18]
	bl ReleaseStageCommonArchives
	ldrh r1, [r4, #0x14]
	mov r0, #4
	bic r1, r0
	strh r1, [r4, #0x14]
	ldr r1, =VSStageSelectMenu__State_Close
	mov r0, r4
	bl VSStageSelectMenu__SetState
_02161FCA:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only: the connection is checked before the stage.
NONMATCH_FUNC void VSStageSelectMenu__State_AwaitPartner1(VSStageSelect *work)
{
#ifdef NON_MATCHING
    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_14:
            VSRoomManager__Func_206150C();
            break;

        case VSROOMMANAGER_STATUS_0:
            work->cancelled = TRUE;
            ReleaseStageCommonArchives();
            work->flags &= ~DRAW_FLAG_SPRITES;
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
            break;

        case VSROOMMANAGER_STATUS_21:
            break;

        default:
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_AwaitPartner2);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0xe
	bgt _02161FE8
	bge _02161FF6
	cmp r0, #0
	beq _02161FFC
	b _02162016
_02161FE8:
	cmp r0, #0x16
	bgt _02162016
	cmp r0, #0x15
	blt _02162016
	beq _0216201E
	cmp r0, #0x16
	b _02162016
_02161FF6:
	bl VSRoomManager__Func_206150C
	pop {r4, pc}
_02161FFC:
	mov r0, #1
	str r0, [r4, #0x18]
	bl ReleaseStageCommonArchives
	ldrh r1, [r4, #0x14]
	mov r0, #4
	bic r1, r0
	strh r1, [r4, #0x14]
	ldr r1, =VSStageSelectMenu__State_Close
	mov r0, r4
	bl VSStageSelectMenu__SetState
	pop {r4, pc}
_02162016:
	ldr r1, =VSStageSelectMenu__State_AwaitPartner2
	mov r0, r4
	bl VSStageSelectMenu__SetState
_0216201E:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only: the connection is checked again.
NONMATCH_FUNC void VSStageSelectMenu__State_AwaitPartner2(VSStageSelect *work)
{
#ifdef NON_MATCHING
    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_13:
            break;

        case VSROOMMANAGER_STATUS_0:
            work->cancelled = TRUE;
            ReleaseStageCommonArchives();
            work->flags &= ~DRAW_FLAG_SPRITES;
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
            break;

        case VSROOMMANAGER_STATUS_22:
            VSRoomManager__Func_206147C();
            break;

        default:
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_StartStageLoad);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0xe
	bgt _02162044
	cmp r0, #0xd
	blt _0216203E
	beq _02162070
	cmp r0, #0xe
	b _02162068
_0216203E:
	cmp r0, #0
	beq _0216204E
	b _02162068
_02162044:
	cmp r0, #0x16
	bne _02162068
	bl VSRoomManager__Func_206147C
	pop {r4, pc}
_0216204E:
	mov r0, #1
	str r0, [r4, #0x18]
	bl ReleaseStageCommonArchives
	ldrh r1, [r4, #0x14]
	mov r0, #4
	bic r1, r0
	strh r1, [r4, #0x14]
	ldr r1, =VSStageSelectMenu__State_Close
	mov r0, r4
	bl VSStageSelectMenu__SetState
	pop {r4, pc}
_02162068:
	ldr r1, =VSStageSelectMenu__State_StartStageLoad
	mov r0, r4
	bl VSStageSelectMenu__SetState
_02162070:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only: starts to load the stage's own files, and fades the music.
NONMATCH_FUNC void VSStageSelectMenu__State_StartStageLoad(VSStageSelect *work)
{
#ifdef NON_MATCHING
    VSLobbyMenu__FadeSysTrack(TRACK_FADE_TIME);

    switch (LoadStageAssets())
    {
        case GAMEDATA_FILEREQ_STATUS_COMPLETE:
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_ReleaseSounds);
            break;

        case GAMEDATA_FILEREQ_STATUS_ERROR:
            work->cancelled = TRUE;
            ReleaseStageCommonArchives();
            FlushStageArea();
            work->flags &= ~DRAW_FLAG_SPRITES;
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
            return;
    }

    VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_ReleaseSounds);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r0, #0x20
	bl VSLobbyMenu__FadeSysTrack
	bl LoadStageAssets
	cmp r0, #0
	beq _021620C0
	cmp r0, #1
	beq _02162098
	cmp r0, #2
	beq _021620A2
	b _021620C0
_02162098:
	ldr r1, =VSStageSelectMenu__State_ReleaseSounds
	mov r0, r4
	bl VSStageSelectMenu__SetState
	b _021620C0
_021620A2:
	mov r0, #1
	str r0, [r4, #0x18]
	bl ReleaseStageCommonArchives
	bl FlushStageArea
	ldrh r1, [r4, #0x14]
	mov r0, #4
	bic r1, r0
	strh r1, [r4, #0x14]
	ldr r1, =VSStageSelectMenu__State_Close
	mov r0, r4
	bl VSStageSelectMenu__SetState
	pop {r4, pc}
_021620C0:
	ldr r1, =VSStageSelectMenu__State_ReleaseSounds
	mov r0, r4
	bl VSStageSelectMenu__SetState
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only: the menu's sounds make room for the stage's.
NONMATCH_FUNC void VSStageSelectMenu__State_ReleaseSounds(VSStageSelect *work)
{
#ifdef NON_MATCHING
    switch (LoadStageAssets())
    {
        case GAMEDATA_FILEREQ_STATUS_COMPLETE:
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_LoadStage);
            break;

        case GAMEDATA_FILEREQ_STATUS_ERROR:
            work->cancelled = TRUE;
            ReleaseStageCommonArchives();
            FlushStageArea();
            work->flags &= ~DRAW_FLAG_SPRITES;
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
            return;
    }

    if (work->timer > RELEASE_SOUND_TIME)
    {
        if (work->sndHandle != NULL)
        {
            FreeSndHandle(work->sndHandle);
            work->sndHandle = NULL;
        }
        VSLobbyMenu__ReleaseSysSound();
        VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_LoadStage);
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl LoadStageAssets
	cmp r0, #0
	beq _02162112
	cmp r0, #1
	beq _021620EA
	cmp r0, #2
	beq _021620F4
	b _02162112
_021620EA:
	ldr r1, =VSStageSelectMenu__State_LoadStage
	mov r0, r4
	bl VSStageSelectMenu__SetState
	b _02162112
_021620F4:
	mov r0, #1
	str r0, [r4, #0x18]
	bl ReleaseStageCommonArchives
	bl FlushStageArea
	ldrh r1, [r4, #0x14]
	mov r0, #4
	bic r1, r0
	strh r1, [r4, #0x14]
	ldr r1, =VSStageSelectMenu__State_Close
	mov r0, r4
	bl VSStageSelectMenu__SetState
	pop {r4, pc}
_02162112:
	ldr r0, [r4, #0x10]
	cmp r0, #0x20
	bls _02162136
	ldr r0, =0x00000654
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _0216212A
	bl FreeSndHandle
	ldr r0, =0x00000654
	mov r1, #0
	str r1, [r4, r0]
_0216212A:
	bl VSLobbyMenu__ReleaseSysSound
	ldr r1, =VSStageSelectMenu__State_LoadStage
	mov r0, r4
	bl VSStageSelectMenu__SetState
_02162136:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only: waits for the stage to be loaded.
NONMATCH_FUNC void VSStageSelectMenu__State_LoadStage(VSStageSelect *work)
{
#ifdef NON_MATCHING
    switch (LoadStageAssets())
    {
        case GAMEDATA_FILEREQ_STATUS_ACTIVE:
            break;

        case GAMEDATA_FILEREQ_STATUS_COMPLETE:
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_AwaitStart);
            break;

        case GAMEDATA_FILEREQ_STATUS_ERROR:
            work->cancelled = TRUE;
            ReleaseStageCommonArchives();
            FlushStageArea();
            work->flags &= ~DRAW_FLAG_SPRITES;
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl LoadStageAssets
	cmp r0, #0
	beq _02162180
	cmp r0, #1
	beq _0216215A
	cmp r0, #2
	beq _02162164
	pop {r4, pc}
_0216215A:
	ldr r1, =VSStageSelectMenu__State_AwaitStart
	mov r0, r4
	bl VSStageSelectMenu__SetState
	pop {r4, pc}
_02162164:
	mov r0, #1
	str r0, [r4, #0x18]
	bl ReleaseStageCommonArchives
	bl FlushStageArea
	ldrh r1, [r4, #0x14]
	mov r0, #4
	bic r1, r0
	strh r1, [r4, #0x14]
	ldr r1, =VSStageSelectMenu__State_Close
	mov r0, r4
	bl VSStageSelectMenu__SetState
_02162180:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only: both consoles start the match at once.
NONMATCH_FUNC void VSStageSelectMenu__State_AwaitStart(VSStageSelect *work)
{
#ifdef NON_MATCHING
    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_14:
            VSRoomManager__Func_206150C();
            break;

        case VSROOMMANAGER_STATUS_22:
            VSRoomManager__Func_20613E4();
            break;

        case VSROOMMANAGER_STATUS_11:
        case VSROOMMANAGER_STATUS_21:
            break;

        case VSROOMMANAGER_STATUS_0:
            work->cancelled = TRUE;
            ReleaseStageCommonArchives();
            FlushStageArea();
            work->flags &= ~DRAW_FLAG_SPRITES;
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
            break;

        default:
            work->loading = TRUE;
            VSLobbyMenu__SetStatus(LOBBY_MESSAGE_NONE, 0);
            VSLobbyMenu__SetFlag(LOBBY_FLAG_SYNC);
            work->flags &= ~DRAW_FLAG_SPRITES;
            VSStageSelectMenu__SetState(work, VSStageSelectMenu__State_Close);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0xe
	bgt _021621AE
	cmp r0, #0xb
	blt _021621A8
	beq _02162208
	cmp r0, #0xc
	beq _021621E6
	cmp r0, #0xe
	beq _021621BC
	b _021621E6
_021621A8:
	cmp r0, #0
	beq _021621C8
	b _021621E6
_021621AE:
	cmp r0, #0x15
	bgt _021621B6
	beq _02162208
	b _021621E6
_021621B6:
	cmp r0, #0x16
	beq _021621C2
	b _021621E6
_021621BC:
	bl VSRoomManager__Func_206150C
	pop {r4, pc}
_021621C2:
	bl VSRoomManager__Func_20613E4
	pop {r4, pc}
_021621C8:
	mov r0, #1
	str r0, [r4, #0x18]
	bl ReleaseStageCommonArchives
	bl FlushStageArea
	ldrh r1, [r4, #0x14]
	mov r0, #4
	bic r1, r0
	strh r1, [r4, #0x14]
	ldr r1, =VSStageSelectMenu__State_Close
	mov r0, r4
	bl VSStageSelectMenu__SetState
	pop {r4, pc}
_021621E6:
	mov r0, #1
	str r0, [r4, #0x1c]
	mov r0, #2
	mov r1, #0
	bl VSLobbyMenu__SetStatus
	mov r0, #3
	bl VSLobbyMenu__SetFlag
	ldrh r1, [r4, #0x14]
	mov r0, #4
	bic r1, r0
	strh r1, [r4, #0x14]
	ldr r1, =VSStageSelectMenu__State_Close
	mov r0, r4
	bl VSStageSelectMenu__SetState
_02162208:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The animation with the name of a zone.
NONMATCH_FUNC u32 VSStageSelectMenu__GetStageAnim(u32 zone)
{
#ifdef NON_MATCHING
    if (VSStageSelectMenu__IsRace())
        return VSStageSelectMenu__RaceAnims[zone];

    return VSStageSelectMenu__RingAnims[zone];
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl VSStageSelectMenu__IsRace
	cmp r0, #0
	beq _02162222
	ldr r0, =VSStageSelectMenu__RaceAnims
	ldrb r0, [r0, r4]
	pop {r4, pc}
_02162222:
	ldr r0, =VSStageSelectMenu__RingAnims
	ldrb r0, [r0, r4]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The match is a race, not a ring battle.
NONMATCH_FUNC BOOL VSStageSelectMenu__IsRace(void)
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
	bne _0216223C
	mov r0, #1
	bx lr
_0216223C:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The zone has two acts.
NONMATCH_FUNC BOOL VSStageSelectMenu__HasActs(u32 zone)
{
#ifdef NON_MATCHING
    if (zone < ZONE_WITH_ACTS_END)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	cmp r0, #7
	bhs _0216224C
	mov r0, #1
	bx lr
_0216224C:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The menu's task.
NONMATCH_FUNC void VSStageSelectMenu__Main1(void)
{
#ifdef NON_MATCHING
    VSStageSelect *work = VSStageSelect__sVars;

    if (work->state != NULL)
        work->state(work);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSStageSelect__sVars
	ldr r0, [r0, #0]
	ldr r1, [r0, #0xc]
	cmp r1, #0
	beq _0216225E
	blx r1
_0216225E:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The task that counts and animates.
NONMATCH_FUNC void VSStageSelectMenu__Main2(void)
{
#ifdef NON_MATCHING
    VSStageSelect *work = VSStageSelect__sVars;

    work->timer++;
    if ((work->flags & DRAW_FLAG_ANIMATE) != 0)
        VSStageSelectMenu__Animate(work);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSStageSelect__sVars
	ldr r0, [r0, #0]
	ldr r1, [r0, #0x10]
	add r1, r1, #1
	str r1, [r0, #0x10]
	ldrh r2, [r0, #0x14]
	mov r1, #1
	tst r1, r2
	beq _0216227C
	bl VSStageSelectMenu__Animate
_0216227C:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The task that draws.
NONMATCH_FUNC void VSStageSelectMenu__Main3(void)
{
#ifdef NON_MATCHING
    VSStageSelect *work = VSStageSelect__sVars;

    if ((work->flags & (DRAW_FLAG_WINDOW | DRAW_FLAG_SPRITES)) != 0)
        VSStageSelectMenu__Draw(work);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSStageSelect__sVars
	mov r1, #6
	ldr r0, [r0, #0]
	ldrh r2, [r0, #0x14]
	tst r1, r2
	beq _02162296
	bl VSStageSelectMenu__Draw
_02162296:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>
