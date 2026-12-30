#include <menu/vsLobbyMenu.h>
#include <menu/vsState.h>
#include <menu/vsCharacterSelectMenu.h>
#include <menu/vsStageSelectMenu.h>
#include <menu/stageClear.h>
#include <menu/stageSelectMenu.h>
#include <menu/menuHelpers.h>
#include <menu/connectionStatusIcon.h>
#include <game/audio/sysSound.h>
#include <game/file/archiveFile.h>
#include <game/game/gameState.h>
#include <game/graphics/background.h>
#include <game/graphics/drawFadeTask.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/sprite.h>
#include <game/graphics/spriteUnknown.h>
#include <game/input/touchInput.h>
#include <game/math/mtMath.h>
#include <game/network/vsRoomManager.h>
#include <game/save/saveGame.h>
#include <game/stage/gameSystem.h>
#include <game/stage/stageAssets.h>
#include <game/system/allocator.h>
#include <game/system/sysEvent.h>
#include <game/system/task.h>
#include <game/text/fontFile.h>
#include <game/util/tweenTask.h>

// --------------------
// CONSTANTS
// --------------------

#define PLAYER_COUNT       2
#define SPRITE_COUNT       7
#define RACE_STAGE_COUNT   17
#define RING_STAGE_COUNT   4
#define ACTS_WITH_CHOICE   7 // the first choices of a race are zones of two acts

#define PRIORITY_MAIN (TASK_PRIORITY_UPDATE_LIST_START + 0x20A1)
#define PRIORITY_SEND (TASK_PRIORITY_UPDATE_LIST_START + 0xEF00)

#define TIME_LIMIT_FRAMES 1800 // 30 seconds to choose
#define FRAMES_PER_SECOND 60
#define NO_COUNTDOWN      (-1)

#define SCROLL_SPEED 0x555 // a third of a pixel a frame, fx32
#define SCROLL_FRACTION 0xFFF

#define LANGUAGE_DEFAULT 1 // English

#define BACKGROUND_SECOND_Y 192 // of the second of the two maps of the sub screen's background

// the sprites of the lobby, as in VSLobbyMenu__Sprites
#define SPRITE_MODE         2 // the title of the race or of the ring battle
#define SPRITE_TIME_FIRST   3
#define SPRITE_TIME_BASE    4
#define SPRITE_TIME_ONES    5
#define SPRITE_TIME_TENS    6

// members of VSLobbyMenuAssets, by their place
#define SHARED_SPRITE_WINDOW 0
#define SHARED_SPRITE_CHOICE 1

// VSState's arguments for this screen
#define STATE_ENGINE     0 // main screen
#define STATE_PRIORITY   2
#define STATE_TEXT_BG    0
#define STATE_TEXT_ROW   7
#define STATE_TEXT_VRAM  1

// the icon of the connection's strength
#define ICON_PALETTE_ROW 0xC
#define ICON_PRIORITY    1
#define ICON_X           0xE4
#define ICON_Y           0xA6

#define FADE_SPEED       FLOAT_TO_FX32(1.0)
#define FADE_TRACK_FRAMES 12
#define LOBBY_TRACK      0x29

#define OPPONENT_STATUS_DISCONNECTED 0
#define OPPONENT_STATUS_DISCONNECTING 0x15

// --------------------
// ENUMS
// --------------------

enum VSLobbyMenuFlags_
{
    LOBBY_FLAG_RECEIVE       = 1 << 0, // take what the other console sends
    LOBBY_FLAG_SHOW_STATUS   = 1 << 1,
    LOBBY_FLAG_SCROLL        = 1 << 2,
    LOBBY_FLAG_ANIMATE       = 1 << 3,
    LOBBY_FLAG_STATE         = 1 << 4, // move the players' plates on
    LOBBY_FLAG_STAGE_CHOSEN  = 1 << 12,
    // set and cleared crosswise with the two screens in VSLobbyMenu__InitAssets; both are made at the same time
    LOBBY_FLAG_STAGE_SELECT  = 1 << 13,
    LOBBY_FLAG_CHARACTER     = 1 << 14,
    LOBBY_FLAG_FIRST_MATCH   = 1 << 15, // not from the results of a match
};

#define LOBBY_FLAGS_RUNNING (LOBBY_FLAG_RECEIVE | LOBBY_FLAG_SHOW_STATUS | LOBBY_FLAG_SCROLL | LOBBY_FLAG_ANIMATE | LOBBY_FLAG_STATE)

// VSLobbyMenuData.flags
enum VSLobbyDataFlags_
{
    DATA_FLAG_HOST_CHOSE  = 1 << 1,
    DATA_FLAG_GUEST_CHOSE = 1 << 2,
    DATA_FLAG_DECIDED     = 1 << 3, // the host decided the stage
    DATA_FLAG_RANDOM      = 1 << 4, // it was chosen at random
};

// --------------------
// STRUCTS
// --------------------

typedef struct VSLobbyPlayer_
{
    u8 value;          // of the status: a stage, a zone
    u8 character : 2;  // 0 none, else 2 | CharacterID
    u8 status : 4;     // VSStateStatus
} VSLobbyPlayer;

// what each console sends to the other
typedef struct VSLobbyData_
{
    u32 seed; // of the random numbers of the match
    VSLobbyPlayer players[PLAYER_COUNT]; // the host, the guest: each fills its own
    u32 stages;                          // that can be chosen, a bit for each
    u8 stage;                            // chosen
    u16 flags;
} VSLobbyData;

typedef struct VSLobbyAssets_
{
    void *archive;
    void *sprTitle;     // "/dmvs_title.bac"
    void *sprTitleLang; // the same in the console's language
    void *sprCursor;    // "dmvs_cursor.bac"
    void *sprButton;    // "/dmvs_btn.bac"
    void *sprTime;      // "dmvs_time.bac"
    void *bgSub;        // member 1 of the archive
    void *bgMain;       // member 0
    void *bgWindow;     // member 2
    u32 unused;
} VSLobbyAssets;

typedef struct VSLobbyMenuSpriteInfo_
{
    u16 file; // by its place in VSLobbyAssets
    u16 anim;
    BOOL useEngineB;
    Vec2Fx16 pos;
    u8 paletteRow;
    u8 oamPriority;
    u8 oamOrder;
} VSLobbyMenuSpriteInfo;

typedef struct VSLobbyMenu_
{
    u32 flags;
    s32 nextEvent;
    Task *sendTask;
    VSLobbyAssets assets;
    AnimatorSprite animators[SPRITE_COUNT];
    fx32 scroll; // the fraction of a pixel not scrolled yet
    FontFile font;
    BOOL isHost;
    u32 timer;
    u32 playerID; // 0 the host, 1 the guest
    VSLobbyData data;
    s16 countdown; // seconds, or NO_COUNTDOWN
    s16 frames;    // since the lobby opened
    TouchField touchField;
} VSLobbyMenu;

// --------------------
// VARIABLES
// --------------------

VSLobbyMenuVars VSLobbyMenu__sVars;

// stages (StageID), by the choice
const u8 VSLobbyMenu__RingBattleStages[RING_STAGE_COUNT] = { 39, 40, 41, 42 };
const u8 VSLobbyMenu__RaceStages[RACE_STAGE_COUNT]       = { 0, 1, 4, 5, 7, 8, 11, 12, 14, 15, 17, 18, 21, 22, 43, 44, 45 };

const VSLobbySpriteInfo VSLobbyMenu__CharacterSelectSprites[] = {
    { 1, 0, { 0x50, 0x64 }, 1, 1, 3 },
    { 1, 1, { 0xB0, 0x64 }, 2, 1, 3 },
    { 1, 2, { 0, 0 }, 3, 1, 2 },
    { 1, 3, { 0, 0 }, 4, 1, 4 },
    { 2, 0, { 0x28, 0x88 }, 5, 1, 1 },
    { 2, 3, { 0x88, 0x88 }, 6, 1, 1 },
    { 2, 6, { 0x80, 0x34 }, 7, 1, 0 },
    { 0xFFFF, 0, { 0, 0 }, 8, 1, 0 },
};

static const VSLobbyMenuSpriteInfo VSLobbyMenu__Sprites[SPRITE_COUNT] = {
    { 1, 0, FALSE, { 0, 0 }, 0xF, 0, 0 },
    { 1, 1, FALSE, { 0, 0 }, 0xE, 0, 2 },
    { 2, 0, FALSE, { 0x18, 6 }, 0xD, 0, 1 },
    { 5, 12, TRUE, { 4, 1 }, 0xF, 1, 0 },
    { 5, 11, TRUE, { 0xCA, 0x14 }, 0xE, 1, 1 },
    { 5, 0, TRUE, { 0x18, 1 }, 0xD, 1, 0 },
    { 5, 0, TRUE, { 0x12, 1 }, 0xD, 1, 0 },
};

static char aNarcDmvsCmnNar_0[] = "/narc/dmvs_cmn.narc";
static char aDmvsTitleBac_0[]   = "/dmvs_title.bac";
static char aDmvsCursorBac_0[]  = "dmvs_cursor.bac";
static char aDmvsTimeBac_0[]    = "dmvs_time.bac";
static char aDmvsBtnBac[]       = "/dmvs_btn.bac";
static char aFntFontIplFnt_2[]  = "/fnt/font_ipl.fnt";

// by OSLanguage (src/menu/vsCharacterSelectMenu.c)
extern const char *VSLobbyMenu__TitleSpriteFiles[];

// --------------------
// FUNCTION DECLS
// --------------------

static void VSLobbyMenu__Destructor(Task *task);
static void VSLobbyMenu__SetupDisplay(void);
static void VSLobbyMenu__Update(VSLobbyMenu *work);
static void VSLobbyMenu__Draw(VSLobbyMenu *work);
static void VSLobbyMenu__LoadAssets(VSLobbyAssets *assets);
static void VSLobbyMenu__ReleaseAssets(VSLobbyAssets *assets);
static u32 VSLobbyMenu__GetUnlockedStages(void);
static s32 VSLobbyMenu__GetStageChoice(u32 value, u32 act);
static BOOL VSLobbyMenu__IsRace(void);
static void VSLobbyMenu__InitAssets(void);
static void VSLobbyMenu__Main_AwaitConnection(void);
static void VSLobbyMenu__Main_SendHello(void);
static void VSLobbyMenu__Main_AwaitHello(void);
static void VSLobbyMenu__Main_Start(void);
static void VSLobbyMenu__Main_AwaitOnlineMatch(void);
static void VSLobbyMenu__Main_AwaitOpponent(void);
static void VSLobbyMenu__Main_ChooseCharacter(void);
static void VSLobbyMenu__Main_ChooseStage(void);
static void VSLobbyMenu__Main_DecideStage(void);
static void VSLobbyMenu__Main_SendStage(void);
static void VSLobbyMenu__Main_ShowStage(void);
static void VSLobbyMenu__Main_AwaitDisconnect(void);
static void VSLobbyMenu__Main_AwaitFadeOut(void);
static void VSLobbyMenu__Main_Leave(void);
static void VSLobbyMenu__Main_Abort(void);
static void VSLobbyMenu__Main_AwaitAbort(void);
static void VSLobbyMenu__Main_Send(void);

// --------------------
// INLINE FUNCTIONS
// --------------------

// the connection is lost: closes the lobby and goes to the error screen
static inline void LeaveDisconnected(VSLobbyMenu *work)
{
    RequestSysEventChange(1);
    NextSysEvent();

    if (VSRoomManager__CheckUsingNetwork_2() && !VSLobbyMenu__IsFirstMatch())
    {
        ReleaseStageCommonAssets();
        ReleaseStageCommonArchives();
    }

    DestroyVSRoomManager();
    DestroyTask(work->sendTask);
    DestroyCurrentTask();
}

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
// Makes the lobby's two tasks. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__Create(void)
{
#ifdef NON_MATCHING
    Task *task;

    task = TaskCreate(VSLobbyMenu__Main_AwaitConnection, VSLobbyMenu__Destructor, TASK_FLAG_NONE, 0, PRIORITY_MAIN, TASK_GROUP(0), VSLobbyMenu);

    VSLobbyMenu__sVars.lobbyMenu = TaskGetWork(task, VSLobbyMenu);
    MI_CpuClear32(VSLobbyMenu__sVars.lobbyMenu, sizeof(VSLobbyMenu));
    ((VSLobbyMenu *)VSLobbyMenu__sVars.lobbyMenu)->nextEvent = 0;

    if (GetSysEventManager()->prevEventID != SYSEVENT_VS_STAGE_CLEAR)
        ((VSLobbyMenu *)VSLobbyMenu__sVars.lobbyMenu)->flags |= LOBBY_FLAG_FIRST_MATCH;

    task = TaskCreateNoWork(VSLobbyMenu__Main_Send, NULL, TASK_FLAG_NONE, 0, PRIORITY_SEND, TASK_GROUP(0), "VSLobbyMenuSend");
    ((VSLobbyMenu *)VSLobbyMenu__sVars.lobbyMenu)->sendTask = task;
#else
    // clang-format off
	push {lr}
	sub sp, #0xc
	ldr r0, =0x000020A1
	mov r2, #0
	str r0, [sp]
	mov r0, #0xee
	str r2, [sp, #4]
	lsl r0, r0, #2
	str r0, [sp, #8]
	ldr r0, =VSLobbyMenu__Main_AwaitConnection
	ldr r1, =VSLobbyMenu__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r1, r0
	ldr r0, =VSLobbyMenu__sVars
	mov r2, #0xee
	str r1, [r0, #8]
	mov r0, #0
	lsl r2, r2, #2
	bl MIi_CpuClear32
	ldr r0, =VSLobbyMenu__sVars
	mov r1, #0
	ldr r0, [r0, #8]
	str r1, [r0, #4]
	bl GetSysEventManager
	mov r1, #0xe
	ldrsh r0, [r0, r1]
	cmp r0, #0x10
	beq _02163BA6
	ldr r0, =VSLobbyMenu__sVars
	ldr r2, [r0, #8]
	mov r0, #2
	ldr r1, [r2, #0]
	lsl r0, r0, #0xe
	orr r0, r1
	str r0, [r2]
_02163BA6:
	mov r0, #0xef
	lsl r0, r0, #8
	mov r1, #0
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSLobbyMenu__Main_Send
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	ldr r1, =VSLobbyMenu__sVars
	ldr r1, [r1, #8]
	str r0, [r1, #8]
	add sp, #0xc
	pop {pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// A sprite of the lobby that the screens it opens use too. Local and online versus.
NONMATCH_FUNC void *VSLobbyMenu__GetSharedSprite(s32 id)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = VSLobbyMenu__sVars.lobbyMenu;

    switch (id)
    {
        case SHARED_SPRITE_WINDOW:
            return work->assets.bgWindow;

        case SHARED_SPRITE_CHOICE:
            return work->assets.sprCursor;
    }

    return NULL;
#else
    // clang-format off
	ldr r1, =VSLobbyMenu__sVars
	cmp r0, #0
	ldr r1, [r1, #8]
	beq _02163BEA
	cmp r0, #1
	beq _02163BEE
	b _02163BF2
_02163BEA:
	ldr r0, [r1, #0x2c]
	bx lr
_02163BEE:
	ldr r0, [r1, #0x18]
	bx lr
_02163BF2:
	mov r0, #0
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Takes a character, unless the other player has it. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__ChooseCharacter(u32 character)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = VSLobbyMenu__sVars.lobbyMenu;
    VSLobbyData *data = &work->data;

    work->data.players[work->playerID].character = (u8)(character | 2);

    if (work->playerID == 0)
    {
        if (data->players[0].character == data->players[1].character)
            data->players[0].character = 0;
    }
    else
    {
        if (data->players[1].character == data->players[0].character)
            data->players[1].character = 0;
    }
#else
    // clang-format off
	push {r4, r5, r6, r7}
	ldr r1, =VSLobbyMenu__sVars
	mov r7, #2
	ldr r5, [r1, #8]
	mov r1, #0xe3
	lsl r1, r1, #2
	add r4, r5, r1
	add r1, r1, #5
	add r3, r5, r1
	mov r1, #0xe3
	lsl r1, r1, #2
	sub r1, r1, #4
	ldr r1, [r5, r1]
	orr r0, r7
	lsl r2, r1, #1
	lsl r0, r0, #0x18
	lsr r7, r0, #0x18
	mov r0, #3
	ldrb r1, [r3, r2]
	mov r6, #3
	and r0, r7
	bic r1, r6
	orr r0, r1
	strb r0, [r3, r2]
	mov r0, #0xe3
	lsl r0, r0, #2
	sub r0, r0, #4
	ldr r0, [r5, r0]
	cmp r0, #0
	bne _02163C50
	ldrb r1, [r4, #5]
	lsl r0, r1, #0x1e
	lsr r2, r0, #0x1e
	ldrb r0, [r4, #7]
	lsl r0, r0, #0x1e
	lsr r0, r0, #0x1e
	cmp r2, r0
	bne _02163C64
	bic r1, r6
	strb r1, [r4, #5]
	pop {r4, r5, r6, r7}
	bx lr
_02163C50:
	ldrb r1, [r4, #7]
	lsl r0, r1, #0x1e
	lsr r2, r0, #0x1e
	ldrb r0, [r4, #5]
	lsl r0, r0, #0x1e
	lsr r0, r0, #0x1e
	cmp r2, r0
	bne _02163C64
	bic r1, r6
	strb r1, [r4, #7]
_02163C64:
	pop {r4, r5, r6, r7}
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Whether the character asked for was given, once the other console has been heard. Local and online versus.
NONMATCH_FUNC u32 VSLobbyMenu__GetCharacterAnswer(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = VSLobbyMenu__sVars.lobbyMenu;

    if (VSRoomManager__Func_2061A24())
    {
        if (work->data.players[work->playerID].character != 0)
            return 1;

        return 2;
    }

    return 0;
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSLobbyMenu__sVars
	ldr r4, [r0, #8]
	bl VSRoomManager__Func_2061A24
	cmp r0, #0
	beq _02163C96
	mov r0, #0xe2
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r0, #9
	lsl r1, r1, #1
	add r1, r4, r1
	ldrb r0, [r1, r0]
	lsl r0, r0, #0x1e
	lsr r0, r0, #0x1e
	beq _02163C92
	mov r0, #1
	pop {r4, pc}
_02163C92:
	mov r0, #2
	pop {r4, pc}
_02163C96:
	mov r0, #0
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The character the other player has. Local and online versus.
NONMATCH_FUNC u32 VSLobbyMenu__GetOpponentCharacter(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = VSLobbyMenu__sVars.lobbyMenu;

    switch (work->data.players[work->playerID == 0 ? 1 : 0].character)
    {
        case 2:
            return 1;

        case 3:
            return 2;
    }

    return 0;
#else
    // clang-format off
	ldr r0, =VSLobbyMenu__sVars
	ldr r1, [r0, #8]
	mov r0, #0xe2
	lsl r0, r0, #2
	ldr r0, [r1, r0]
	cmp r0, #0
	bne _02163CB2
	mov r0, #1
	b _02163CB4
_02163CB2:
	mov r0, #0
_02163CB4:
	lsl r0, r0, #1
	add r1, r1, r0
	ldr r0, =0x00000391
	ldrb r0, [r1, r0]
	lsl r0, r0, #0x1e
	lsr r0, r0, #0x1e
	beq _02163CD4
	cmp r0, #2
	beq _02163CCC
	cmp r0, #3
	beq _02163CD0
	b _02163CD4
_02163CCC:
	mov r0, #1
	bx lr
_02163CD0:
	mov r0, #2
	bx lr
_02163CD4:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets what this player is doing, shown on its plate and sent to the other. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__SetStatus(u32 status, u32 value)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = VSLobbyMenu__sVars.lobbyMenu;

    work->data.players[work->playerID].status = (u8)status;
    work->data.players[work->playerID].value  = value;
#else
    // clang-format off
	push {r4, r5, r6, r7}
	ldr r2, =VSLobbyMenu__sVars
	ldr r6, =0x00000391
	ldr r5, [r2, #8]
	mov r2, r6
	sub r2, #9
	ldr r2, [r5, r2]
	add r4, r5, r6
	lsl r3, r2, #1
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	lsl r0, r0, #0x1c
	ldrb r2, [r4, r3]
	mov r7, #0x3c
	lsr r0, r0, #0x1a
	bic r2, r7
	orr r0, r2
	strb r0, [r4, r3]
	mov r0, r6
	sub r0, #9
	ldr r0, [r5, r0]
	lsl r0, r0, #1
	add r2, r5, r0
	sub r0, r6, #1
	strb r1, [r2, r0]
	pop {r4, r5, r6, r7}
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The stage that was decided. Local and online versus.
NONMATCH_FUNC u32 VSLobbyMenu__GetChosenStage(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = VSLobbyMenu__sVars.lobbyMenu;

    return work->data.stage;
#else
    // clang-format off
	ldr r0, =VSLobbyMenu__sVars
	ldr r1, [r0, #8]
	mov r0, #0xe3
	lsl r0, r0, #2
	add r0, r1, r0
	ldrb r0, [r0, #0xc]
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// One of the allowed stages, at random. Local and online versus.
NONMATCH_FUNC u32 VSLobbyMenu__GetRandomStage(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = VSLobbyMenu__sVars.lobbyMenu;
    VSLobbyData *data = &work->data;
    u32 count;
    u32 stage;

    if (VSLobbyMenu__IsRace())
        count = RACE_STAGE_COUNT;
    else
        count = RING_STAGE_COUNT;

    do
    {
        stage = (u32)(mtMathRand() >> 4) % count;
    } while ((data->stages & (1 << stage)) == 0);

    return stage;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r0, =VSLobbyMenu__sVars
	ldr r1, [r0, #8]
	mov r0, #0xe3
	lsl r0, r0, #2
	add r6, r1, r0
	bl VSLobbyMenu__IsRace
	cmp r0, #0
	beq _02163D4C
	mov r5, #0x11
	b _02163D4E
_02163D4C:
	mov r5, #4
_02163D4E:
	ldr r0, =_mt_math_rand
	mov r7, #1
	ldr r4, [r0, #0]
_02163D54:
	ldr r0, =0x00196225
	mov r1, r4
	mul r1, r0
	ldr r0, =0x3C6EF35F
	add r4, r1, r0
	ldr r0, =_mt_math_rand
	mov r1, r5
	str r4, [r0]
	lsr r0, r4, #0x10
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	asr r0, r0, #4
	bl _u32_div_f
	mov r0, r7
	ldr r2, [r6, #8]
	lsl r0, r1
	tst r0, r2
	beq _02163D54
	mov r0, r1
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Whether the lobby wasn't come to from the results of a match. Local and online versus.
NONMATCH_FUNC BOOL VSLobbyMenu__IsFirstMatch(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = VSLobbyMenu__sVars.lobbyMenu;

    if ((work->flags & LOBBY_FLAG_FIRST_MATCH) != 0)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	ldr r0, =VSLobbyMenu__sVars
	ldr r0, [r0, #8]
	ldr r1, [r0, #0]
	mov r0, #2
	lsl r0, r0, #0xe
	tst r0, r1
	beq _02163DA2
	mov r0, #1
	bx lr
_02163DA2:
	mov r0, #0
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The stages that either console has unlocked. Local and online versus.
NONMATCH_FUNC u32 VSLobbyMenu__GetAllowedStages(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = VSLobbyMenu__sVars.lobbyMenu;

    return work->data.stages;
#else
    // clang-format off
	ldr r0, =VSLobbyMenu__sVars
	ldr r1, [r0, #8]
	mov r0, #0xe3
	lsl r0, r0, #2
	add r0, r1, r0
	ldr r0, [r0, #8]
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The touch field of the lobby. Local and online versus.
NONMATCH_FUNC TouchField *VSLobbyMenu__GetTouchField(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = VSLobbyMenu__sVars.lobbyMenu;

    return &work->touchField;
#else
    // clang-format off
	ldr r0, =VSLobbyMenu__sVars
	ldr r1, [r0, #8]
	mov r0, #0x3a
	lsl r0, r0, #4
	add r0, r1, r0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Turns on a part of the lobby's update. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__SetFlag(u32 flag)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = VSLobbyMenu__sVars.lobbyMenu;

    work->flags |= flag;
#else
    // clang-format off
	ldr r1, =VSLobbyMenu__sVars
	ldr r2, [r1, #8]
	ldr r1, [r2, #0]
	orr r0, r1
	str r0, [r2]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Turns off a part of the lobby's update. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__RemoveFlag(u32 flag)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = VSLobbyMenu__sVars.lobbyMenu;

    work->flags &= ~flag;
#else
    // clang-format off
	ldr r1, =VSLobbyMenu__sVars
	mvn r0, r0
	ldr r2, [r1, #8]
	ldr r1, [r2, #0]
	and r0, r1
	str r0, [r2]
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Whether the countdown reached 0. Local and online versus.
NONMATCH_FUNC BOOL VSLobbyMenu__IsTimeUp(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = VSLobbyMenu__sVars.lobbyMenu;

    if (work->countdown == 0)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	ldr r0, =VSLobbyMenu__sVars
	ldr r1, [r0, #8]
	mov r0, #0xe7
	lsl r0, r0, #2
	ldrsh r0, [r1, r0]
	cmp r0, #0
	bne _02163E06
	mov r0, #1
	bx lr
_02163E06:
	mov r0, #0
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Fades the lobby's music out. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__FadeSysTrack(s32 frames)
{
#ifdef NON_MATCHING
    FadeSysTrack(frames);
#else
    // clang-format off
	ldr r3, =FadeSysTrack
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the menu's sounds. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__ReleaseSysSound(void)
{
#ifdef NON_MATCHING
    ReleaseSysSound();
#else
    // clang-format off
	ldr r3, =ReleaseSysSound
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Forgets the work when the task goes. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__Destructor(Task *task)
{
#ifdef NON_MATCHING
    VSLobbyMenu__sVars.lobbyMenu = NULL;
#else
    // clang-format off
	ldr r0, =VSLobbyMenu__sVars
	mov r1, #0
	str r1, [r0, #8]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets the two screens up. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__SetupDisplay(void)
{
#ifdef NON_MATCHING
    if (VSLobbyMenu__IsFirstMatch())
        SetupDisplayForZone(FALSE);
    else if (VSRoomManager__CheckUsingNetwork_2())
        SetupDisplayForZone(TRUE);
    else
        SetupDisplayForZone(FALSE);

    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(GX_BGMODE_0);
    renderCurrentDisplay = GX_DISP_SELECT_MAIN_SUB;

    G2_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7800, GX_BG_CHARBASE_0x0c000, GX_BG_EXTPLTT_23);
    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6800, GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_23);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7000, GX_BG_CHARBASE_0x08000);

    renderCoreGFXControlA.bgPosition[BACKGROUND_0].x = renderCoreGFXControlA.bgPosition[BACKGROUND_0].y = renderCoreGFXControlA.bgPosition[BACKGROUND_1].x =
        renderCoreGFXControlA.bgPosition[BACKGROUND_1].y = renderCoreGFXControlA.bgPosition[BACKGROUND_2].x = renderCoreGFXControlA.bgPosition[BACKGROUND_2].y =
            renderCoreGFXControlA.bgPosition[BACKGROUND_3].x = renderCoreGFXControlA.bgPosition[BACKGROUND_3].y = 0;

    G2_SetBG1Priority(0);
    G2_SetBG0Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(3);
    GX_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ);

    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6800, GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_23);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7000, GX_BG_CHARBASE_0x08000);

    renderCoreGFXControlB.bgPosition[BACKGROUND_0].x = renderCoreGFXControlB.bgPosition[BACKGROUND_0].y = renderCoreGFXControlB.bgPosition[BACKGROUND_1].x =
        renderCoreGFXControlB.bgPosition[BACKGROUND_1].y = renderCoreGFXControlB.bgPosition[BACKGROUND_2].x = renderCoreGFXControlB.bgPosition[BACKGROUND_2].y =
            renderCoreGFXControlB.bgPosition[BACKGROUND_3].x = renderCoreGFXControlB.bgPosition[BACKGROUND_3].y = 0;

    G2S_SetBG1Priority(0);
    G2S_SetBG0Priority(1);
    G2S_SetBG2Priority(2);
    G2S_SetBG3Priority(3);
    GXS_SetVisiblePlane(GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	bl VSLobbyMenu__IsFirstMatch
	cmp r0, #0
	beq _02163E3E
	mov r0, #0
	bl SetupDisplayForZone
	b _02163E54
_02163E3E:
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _02163E4E
	mov r0, #1
	bl SetupDisplayForZone
	b _02163E54
_02163E4E:
	mov r0, #0
	bl SetupDisplayForZone
_02163E54:
	mov r1, #0
	mov r0, #1
	mov r2, r1
	bl GX_SetGraphicsMode
	mov r0, #0
	bl GXS_SetGraphicsMode
	ldr r0, =renderCurrentDisplay
	mov r5, #1
	ldr r3, =0x04000008
	str r5, [r0]
	ldrh r0, [r3, #0]
	mov r1, #0x43
	mov r4, #0
	mov r2, r0
	ldr r0, =0x00002F0C
	and r2, r1
	orr r0, r2
	strh r0, [r3]
	ldrh r0, [r3, #2]
	mov r2, r0
	ldr r0, =0x00002D04
	and r2, r1
	orr r0, r2
	strh r0, [r3, #2]
	ldrh r0, [r3, #4]
	ldr r2, =0x00000E08
	and r0, r1
	orr r0, r2
	strh r0, [r3, #4]
	ldr r0, =renderCoreGFXControlA
	strh r4, [r0, #0xe]
	ldrh r6, [r0, #0xe]
	strh r6, [r0, #0xc]
	strh r6, [r0, #0xa]
	strh r6, [r0, #8]
	strh r6, [r0, #6]
	strh r6, [r0, #4]
	strh r6, [r0, #2]
	strh r6, [r0]
	ldrh r6, [r3, #2]
	mov r0, #3
	bic r6, r0
	strh r6, [r3, #2]
	ldrh r6, [r3, #0]
	bic r6, r0
	orr r6, r5
	strh r6, [r3]
	ldrh r7, [r3, #4]
	mov r6, #2
	bic r7, r0
	orr r6, r7
	strh r6, [r3, #4]
	ldrh r7, [r3, #6]
	mov r6, #3
	bic r7, r0
	orr r6, r7
	strh r6, [r3, #6]
	lsl r3, r2, #0x17
	ldr r7, [r3, #0]
	ldr r6, =0xFFFFE0FF
	and r7, r6
	mov r6, #0x17
	lsl r6, r6, #8
	orr r6, r7
	str r6, [r3]
	ldr r3, =0x0400100A
	ldrh r6, [r3, #0]
	mov r7, r6
	ldr r6, =0x00002D04
	and r7, r1
	orr r6, r7
	strh r6, [r3]
	ldrh r6, [r3, #2]
	and r1, r6
	orr r1, r2
	strh r1, [r3, #2]
	ldr r1, =renderCoreGFXControlB
	strh r4, [r1, #0xe]
	ldrh r2, [r1, #0xe]
	strh r2, [r1, #0xc]
	ldrh r2, [r1, #0xc]
	strh r2, [r1, #0xa]
	strh r2, [r1, #8]
	strh r2, [r1, #6]
	strh r2, [r1, #4]
	strh r2, [r1, #2]
	strh r2, [r1]
	ldrh r1, [r3, #0]
	bic r1, r0
	strh r1, [r3]
	sub r1, r3, #2
	ldrh r2, [r1, #0]
	bic r2, r0
	orr r2, r5
	strh r2, [r1]
	ldrh r2, [r3, #2]
	mov r1, #2
	bic r2, r0
	orr r1, r2
	strh r1, [r3, #2]
	ldrh r1, [r3, #4]
	bic r1, r0
	mov r0, #3
	orr r0, r1
	strh r0, [r3, #4]
	sub r3, #0xa
	ldr r1, [r3, #0]
	ldr r0, =0xFFFFE0FF
	and r1, r0
	mov r0, #0x16
	lsl r0, r0, #8
	orr r0, r1
	str r0, [r3]
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// A frame of the lobby: takes what the other console sends, moves the plates, the background and the sprites, and
// counts the time. Local and online versus; online the guest's plate is the first.
NONMATCH_FUNC void VSLobbyMenu__Update(VSLobbyMenu *work)
{
#ifdef NON_MATCHING
    VSLobbyData *data = &work->data;
    VSLobbyData *received;
    AnimatorSprite *animator;
    u16 scroll;

    if ((work->flags & LOBBY_FLAG_RECEIVE) != 0)
    {
        if ((VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_12 || VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_20) && VSRoomManager__Func_2061A24())
        {
            received = (VSLobbyData *)VSRoomManager__GetUnknown2();

            data->flags |= received->flags;
            data->seed = received->seed;

            if (work->playerID == 0)
            {
                data->players[1] = received->players[1];
                if (data->players[0].character == data->players[1].character)
                    data->players[0].character = 0;
            }
            else
            {
                data->players[0] = received->players[0];
                if (data->players[1].character == data->players[0].character)
                    data->players[1].character = 0;
            }
        }
    }

    if ((work->flags & LOBBY_FLAG_SHOW_STATUS) != 0)
    {
        if (VSRoomManager__GetUsingNetwork() == VSROOMMANAGER_NETWORK_2 && !VSRoomManager__IsHost())
        {
            VSState__SetPlayerStatus(0, data->players[1].status, data->players[1].value);
            VSState__SetPlayerStatus(1, data->players[0].status, data->players[0].value);
        }
        else
        {
            VSState__SetPlayerStatus(0, data->players[0].status, data->players[0].value);
            VSState__SetPlayerStatus(1, data->players[1].status, data->players[1].value);
        }
    }

    if ((work->flags & LOBBY_FLAG_SCROLL) != 0)
    {
        work->scroll += SCROLL_SPEED;
        scroll = work->scroll >> FX32_SHIFT;
        if (scroll != 0)
        {
            renderCoreGFXControlA.bgPosition[BACKGROUND_2].x += scroll;
            renderCoreGFXControlA.bgPosition[BACKGROUND_2].y += scroll;
            renderCoreGFXControlB.bgPosition[BACKGROUND_2].x += scroll;
            renderCoreGFXControlB.bgPosition[BACKGROUND_2].y += scroll;
            work->scroll &= SCROLL_FRACTION;
        }
    }

    if ((work->flags & LOBBY_FLAG_ANIMATE) != 0)
    {
        for (animator = &work->animators[0]; animator != &work->animators[SPRITE_COUNT]; animator++)
        {
            AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
        }
    }

    if ((work->flags & LOBBY_FLAG_STATE) != 0)
        VSState__ProcessAnimations();

    if (work->countdown >= 0)
    {
        work->frames++;
        if (work->frames > TIME_LIMIT_FRAMES)
            work->frames = TIME_LIMIT_FRAMES;
    }

    TouchField__Process(&work->touchField);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r5, r0
	mov r0, #0xe3
	lsl r0, r0, #2
	add r4, r5, r0
	ldr r1, [r5, #0]
	mov r0, #1
	tst r0, r1
	beq _02163FDA
	bl VSRoomManager__GetStatus
	cmp r0, #0xc
	beq _02163F82
	bl VSRoomManager__GetStatus
	cmp r0, #0x14
	bne _02163FDA
_02163F82:
	bl VSRoomManager__Func_2061A24
	cmp r0, #0
	beq _02163FDA
	bl VSRoomManager__GetUnknown2
	ldrh r2, [r4, #0xe]
	ldrh r1, [r0, #0xe]
	orr r1, r2
	strh r1, [r4, #0xe]
	ldr r1, [r0, #0]
	str r1, [r4]
	mov r1, #0xe2
	lsl r1, r1, #2
	ldr r1, [r5, r1]
	cmp r1, #0
	bne _02163FC0
	ldrh r0, [r0, #6]
	strh r0, [r4, #6]
	ldrb r1, [r4, #5]
	lsl r0, r1, #0x1e
	lsr r2, r0, #0x1e
	ldrb r0, [r4, #7]
	lsl r0, r0, #0x1e
	lsr r0, r0, #0x1e
	cmp r2, r0
	bne _02163FDA
	mov r0, #3
	bic r1, r0
	strb r1, [r4, #5]
	b _02163FDA
_02163FC0:
	ldrh r0, [r0, #4]
	strh r0, [r4, #4]
	ldrb r1, [r4, #7]
	lsl r0, r1, #0x1e
	lsr r2, r0, #0x1e
	ldrb r0, [r4, #5]
	lsl r0, r0, #0x1e
	lsr r0, r0, #0x1e
	cmp r2, r0
	bne _02163FDA
	mov r0, #3
	bic r1, r0
	strb r1, [r4, #7]
_02163FDA:
	ldr r1, [r5, #0]
	mov r0, #2
	tst r0, r1
	beq _0216402C
	bl VSRoomManager__GetUsingNetwork
	cmp r0, #2
	bne _02164010
	bl VSRoomManager__IsHost
	cmp r0, #0
	bne _02164010
	ldrb r1, [r4, #7]
	ldrb r2, [r4, #6]
	mov r0, #0
	lsl r1, r1, #0x1a
	lsr r1, r1, #0x1c
	bl VSState__SetPlayerStatus
	ldrb r1, [r4, #5]
	ldrb r2, [r4, #4]
	mov r0, #1
	lsl r1, r1, #0x1a
	lsr r1, r1, #0x1c
	bl VSState__SetPlayerStatus
	b _0216402C
_02164010:
	ldrb r1, [r4, #5]
	ldrb r2, [r4, #4]
	mov r0, #0
	lsl r1, r1, #0x1a
	lsr r1, r1, #0x1c
	bl VSState__SetPlayerStatus
	ldrb r1, [r4, #7]
	ldrb r2, [r4, #6]
	mov r0, #1
	lsl r1, r1, #0x1a
	lsr r1, r1, #0x1c
	bl VSState__SetPlayerStatus
_0216402C:
	ldr r1, [r5, #0]
	mov r0, #4
	tst r0, r1
	beq _0216406C
	mov r1, #0x2f
	lsl r1, r1, #4
	ldr r2, [r5, r1]
	ldr r0, =0x00000555
	add r0, r2, r0
	str r0, [r5, r1]
	ldr r0, [r5, r1]
	lsl r0, r0, #4
	lsr r0, r0, #0x10
	beq _0216406C
	ldr r2, =renderCoreGFXControlA
	ldrh r3, [r2, #8]
	add r3, r3, r0
	strh r3, [r2, #8]
	ldrh r3, [r2, #0xa]
	add r3, r3, r0
	strh r3, [r2, #0xa]
	ldr r2, =renderCoreGFXControlB
	ldrh r3, [r2, #8]
	add r3, r3, r0
	strh r3, [r2, #8]
	ldrh r3, [r2, #0xa]
	add r0, r3, r0
	strh r0, [r2, #0xa]
	ldr r2, [r5, r1]
	ldr r0, =0x00000FFF
	and r0, r2
	str r0, [r5, r1]
_0216406C:
	ldr r1, [r5, #0]
	mov r0, #8
	tst r0, r1
	beq _02164092
	mov r0, #0x2f
	mov r4, r5
	lsl r0, r0, #4
	add r4, #0x34
	mov r7, #0
	add r6, r5, r0
	b _0216408E
_02164082:
	mov r0, r4
	mov r1, r7
	mov r2, r7
	bl AnimatorSprite__ProcessAnimation
	add r4, #0x64
_0216408E:
	cmp r4, r6
	bne _02164082
_02164092:
	ldr r1, [r5, #0]
	mov r0, #0x10
	tst r0, r1
	beq _0216409E
	bl VSState__ProcessAnimations
_0216409E:
	mov r1, #0xe7
	lsl r1, r1, #2
	ldrsh r0, [r5, r1]
	cmp r0, #0
	blt _021640BE
	add r0, r1, #2
	ldrsh r0, [r5, r0]
	add r2, r0, #1
	add r0, r1, #2
	strh r2, [r5, r0]
	ldrsh r0, [r5, r0]
	ldr r2, =0x00000708
	cmp r0, r2
	ble _021640BE
	add r0, r1, #2
	strh r2, [r5, r0]
_021640BE:
	mov r0, #0x3a
	lsl r0, r0, #4
	add r0, r5, r0
	bl TouchField__Process
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the lobby's sprites, with the seconds left while there is a countdown, and the plates. Local and online
// versus.
NONMATCH_FUNC void VSLobbyMenu__Draw(VSLobbyMenu *work)
{
#ifdef NON_MATCHING
    AnimatorSprite *animator;
    s32 seconds;
    u16 tens;

    if (work->countdown >= 0)
    {
        work->countdown = (TIME_LIMIT_FRAMES - work->frames) / FRAMES_PER_SECOND;
        seconds         = work->countdown;
        tens            = (seconds / 10) % 10;

        AnimatorSprite__SetAnimation(&work->animators[SPRITE_TIME_ONES], (u16)(seconds % 10));
        AnimatorSprite__ProcessAnimation(&work->animators[SPRITE_TIME_ONES], NULL, NULL);
        AnimatorSprite__SetAnimation(&work->animators[SPRITE_TIME_TENS], tens);
        AnimatorSprite__ProcessAnimation(&work->animators[SPRITE_TIME_TENS], NULL, NULL);

        work->animators[SPRITE_TIME_BASE].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;

        work->animators[SPRITE_TIME_FIRST].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        work->animators[SPRITE_TIME_FIRST].pos.x = work->animators[SPRITE_TIME_BASE].pos.x + VSLobbyMenu__Sprites[SPRITE_TIME_FIRST].pos.x;
        work->animators[SPRITE_TIME_FIRST].pos.y = work->animators[SPRITE_TIME_BASE].pos.y + VSLobbyMenu__Sprites[SPRITE_TIME_FIRST].pos.y;

        work->animators[SPRITE_TIME_ONES].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        work->animators[SPRITE_TIME_ONES].pos.x = work->animators[SPRITE_TIME_BASE].pos.x + VSLobbyMenu__Sprites[SPRITE_TIME_ONES].pos.x;
        work->animators[SPRITE_TIME_ONES].pos.y = work->animators[SPRITE_TIME_BASE].pos.y + VSLobbyMenu__Sprites[SPRITE_TIME_ONES].pos.y;

        if (tens != 0)
            work->animators[SPRITE_TIME_TENS].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        else
            work->animators[SPRITE_TIME_TENS].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        work->animators[SPRITE_TIME_TENS].pos.x = work->animators[SPRITE_TIME_BASE].pos.x + VSLobbyMenu__Sprites[SPRITE_TIME_TENS].pos.x;
        work->animators[SPRITE_TIME_TENS].pos.y = work->animators[SPRITE_TIME_BASE].pos.y + VSLobbyMenu__Sprites[SPRITE_TIME_TENS].pos.y;
    }
    else
    {
        work->animators[SPRITE_TIME_BASE].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        work->animators[SPRITE_TIME_FIRST].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        work->animators[SPRITE_TIME_ONES].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        work->animators[SPRITE_TIME_TENS].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    }

    for (animator = &work->animators[0]; animator != &work->animators[SPRITE_COUNT]; animator++)
    {
        AnimatorSprite__DrawFrame(animator);
    }

    VSState__Draw();
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r3, #0xe7
	mov r4, r0
	lsl r3, r3, #2
	ldrsh r0, [r4, r3]
	cmp r0, #0
	blt _021641D0
	add r0, r3, #2
	ldrsh r1, [r4, r0]
	ldr r0, =0x00000708
	sub r0, r0, r1
	mov r1, #0x3c
	bl _s32_div_f
	mov r1, #0xe7
	lsl r1, r1, #2
	strh r0, [r4, r1]
	ldrsh r5, [r4, r1]
	mov r1, #0xa
	mov r0, r5
	bl _s32_div_f
	mov r1, #0xa
	bl _s32_div_f
	lsl r0, r1, #0x10
	lsr r0, r0, #0x10
	str r0, [sp]
	mov r6, #0x8a
	mov r0, r5
	mov r1, #0xa
	lsl r6, r6, #2
	bl _s32_div_f
	lsl r1, r1, #0x10
	add r0, r4, r6
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	add r0, r4, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r5, r6
	add r5, #0x64
	ldr r1, [sp]
	add r0, r4, r5
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r7, r6
	sub r7, #0x64
	add r2, r4, r7
	ldr r1, [r2, #0x3c]
	mov r0, #1
	bic r1, r0
	str r1, [r2, #0x3c]
	mov r1, r7
	sub r1, #0x64
	add r1, r4, r1
	ldr r3, [r1, #0x3c]
	ldr r5, =0x0217DF28
	bic r3, r0
	str r3, [r1, #0x3c]
	mov r3, #8
	ldrsh r6, [r2, r3]
	ldrsh r3, [r5, r3]
	add r3, r6, r3
	strh r3, [r1, #8]
	mov r3, #0xa
	ldrsh r6, [r2, r3]
	ldrsh r3, [r5, r3]
	ldr r5, =0x0217DF48
	add r3, r6, r3
	strh r3, [r1, #0xa]
	mov r1, r7
	add r1, #0x64
	add r1, r4, r1
	ldr r3, [r1, #0x3c]
	add r7, #0xc8
	bic r3, r0
	str r3, [r1, #0x3c]
	mov r3, #8
	ldrsh r6, [r2, r3]
	ldrsh r3, [r5, r3]
	add r3, r6, r3
	strh r3, [r1, #8]
	mov r3, #0xa
	ldrsh r6, [r2, r3]
	ldrsh r3, [r5, r3]
	add r3, r6, r3
	strh r3, [r1, #0xa]
	ldr r5, [sp]
	add r3, r4, r7
	cmp r5, #0
	ldr r1, =0x0217DF58
	ldr r5, [r3, #0x3c]
	beq _021641B4
	bic r5, r0
	str r5, [r3, #0x3c]
	b _021641BA
_021641B4:
	mov r0, #1
	orr r0, r5
	str r0, [r3, #0x3c]
_021641BA:
	mov r0, #8
	ldrsh r5, [r2, r0]
	ldrsh r0, [r1, r0]
	add r0, r5, r0
	strh r0, [r3, #8]
	mov r0, #0xa
	ldrsh r2, [r2, r0]
	ldrsh r0, [r1, r0]
	add r0, r2, r0
	strh r0, [r3, #0xa]
	b _02164200
_021641D0:
	mov r1, #0x71
	lsl r1, r1, #2
	add r5, r4, r1
	ldr r0, [r5, #0x3c]
	mov r2, #1
	orr r0, r2
	str r0, [r5, #0x3c]
	mov r0, r1
	sub r0, #0x64
	add r5, r4, r0
	ldr r0, [r5, #0x3c]
	add r1, #0x64
	orr r0, r2
	add r1, r4, r1
	str r0, [r5, #0x3c]
	ldr r0, [r1, #0x3c]
	orr r0, r2
	str r0, [r1, #0x3c]
	mov r0, r3
	sub r0, #0xd4
	ldr r0, [r4, r0]
	sub r3, #0xd4
	orr r0, r2
	str r0, [r4, r3]
_02164200:
	mov r0, #0x2f
	mov r5, r4
	lsl r0, r0, #4
	add r5, #0x34
	add r4, r4, r0
	cmp r5, r4
	beq _0216421A
_0216420E:
	mov r0, r5
	bl AnimatorSprite__DrawFrame
	add r5, #0x64
	cmp r5, r4
	bne _0216420E
_0216421A:
	bl VSState__Draw
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads the lobby's files. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__LoadAssets(VSLobbyAssets *assets)
{
#ifdef NON_MATCHING
    u32 language;

    assets->archive = ArchiveFile__Load(aNarcDmvsCmnNar_0, ARCHIVEFILE_ID_NONE, ARCHIVEFILE_AUTO_ALLOC_TAIL_USER, ARCHIVEFILE_FLAG_NONE, NULL);

    switch (*RenderCore_GetLanguagePtr())
    {
        case OS_LANGUAGE_JAPANESE:
        case OS_LANGUAGE_ENGLISH:
        case OS_LANGUAGE_FRENCH:
        case OS_LANGUAGE_GERMAN:
        case OS_LANGUAGE_ITALIAN:
        case OS_LANGUAGE_SPANISH:
            language = *RenderCore_GetLanguagePtr();
            break;

        default:
            language = LANGUAGE_DEFAULT;
            break;
    }

    StageClear__LoadFiles(assets->archive, &assets->bgSub, 1, &assets->bgMain, 0, &assets->bgWindow, 2, &assets->sprTitle, aDmvsTitleBac_0, &assets->sprTitleLang,
                          VSLobbyMenu__TitleSpriteFiles[language], &assets->sprCursor, aDmvsCursorBac_0, &assets->sprTime, aDmvsTimeBac_0, &assets->sprButton,
                          aDmvsBtnBac, NULL);
#else
    // clang-format off
	push {r4, lr}
	sub sp, #0x38
	mov r3, #0
	mov r4, r0
	sub r1, r3, #1
	ldr r0, =aNarcDmvsCmnNar_0
	str r3, [sp]
	mov r2, r1
	bl ArchiveFile__Load
	str r0, [r4]
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _02164270
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0216425C:
	.hword _02164268 - _0216425C - 2
	.hword _02164268 - _0216425C - 2
	.hword _02164268 - _0216425C - 2
	.hword _02164268 - _0216425C - 2
	.hword _02164268 - _0216425C - 2
	.hword _02164268 - _0216425C - 2
_02164268:
	bl RenderCore_GetLanguagePtr
	ldrb r1, [r0, #0]
	b _02164272
_02164270:
	mov r1, #1
_02164272:
	mov r0, #0
	mov r2, r4
	str r0, [sp]
	add r2, #0x20
	str r2, [sp, #4]
	mov r2, #2
	str r2, [sp, #8]
	add r2, r4, #4
	str r2, [sp, #0xc]
	ldr r2, =aDmvsTitleBac_0
	str r2, [sp, #0x10]
	mov r2, r4
	add r2, #8
	str r2, [sp, #0x14]
	lsl r2, r1, #2
	ldr r1, =0x0217EC1C
	ldr r1, [r1, r2]
	mov r2, #1
	str r1, [sp, #0x18]
	mov r1, r4
	add r1, #0xc
	str r1, [sp, #0x1c]
	ldr r1, =aDmvsCursorBac_0
	str r1, [sp, #0x20]
	mov r1, r4
	add r1, #0x14
	str r1, [sp, #0x24]
	ldr r1, =aDmvsTimeBac_0
	str r1, [sp, #0x28]
	mov r1, r4
	add r1, #0x10
	str r1, [sp, #0x2c]
	ldr r1, =aDmvsBtnBac
	str r1, [sp, #0x30]
	str r0, [sp, #0x34]
	mov r1, r4
	ldr r0, [r4, #0]
	add r4, #0x1c
	add r1, #0x18
	mov r3, r4
	bl StageClear__LoadFiles
	add sp, #0x38
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Frees the lobby's files. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__ReleaseAssets(VSLobbyAssets *assets)
{
#ifdef NON_MATCHING
    HeapFree(HEAP_USER, assets->archive);
    MI_CpuClear32(assets, sizeof(*assets));
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0]
	bl _FreeHEAP_USER
	mov r0, #0
	mov r1, r4
	mov r2, #0x28
	bl MIi_CpuClear32
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The stages this console has cleared, a bit for each choice of the match's kind; at least the first. Local and online
// versus.
NONMATCH_FUNC u32 VSLobbyMenu__GetUnlockedStages(void)
{
#ifdef NON_MATCHING
    u32 stages = 0;
    u32 i;

    if (VSLobbyMenu__IsRace())
    {
        for (i = 0; i < RACE_STAGE_COUNT; i++)
        {
            if (MenuHelpers__CheckStageCleared(VSLobbyMenu__RaceStages[i], FALSE, TRUE))
                stages |= 1 << i;
        }
    }
    else
    {
        for (i = 0; i < RING_STAGE_COUNT; i++)
        {
            if (MenuHelpers__CheckStageCleared(VSLobbyMenu__RingBattleStages[i], FALSE, TRUE))
                stages |= 1 << i;
        }
    }

    if (stages == 0)
        stages = 1 << 0;

    return stages;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r4, #0
	bl VSLobbyMenu__IsRace
	cmp r0, #0
	beq _0216432C
	ldr r5, =VSLobbyMenu__RaceStages
	mov r6, r4
	mov r7, #1
_0216430E:
	ldrb r0, [r5, #0]
	mov r1, #0
	mov r2, #1
	bl MenuHelpers__CheckStageCleared
	cmp r0, #0
	beq _02164322
	mov r0, r7
	lsl r0, r6
	orr r4, r0
_02164322:
	add r6, r6, #1
	add r5, r5, #1
	cmp r6, #0x11
	blo _0216430E
	b _0216434E
_0216432C:
	ldr r6, =VSLobbyMenu__RingBattleStages
	mov r5, r4
	mov r7, #1
_02164332:
	ldrb r0, [r6, #0]
	mov r1, #0
	mov r2, #1
	bl MenuHelpers__CheckStageCleared
	cmp r0, #0
	beq _02164346
	mov r0, r7
	lsl r0, r5
	orr r4, r0
_02164346:
	add r5, r5, #1
	add r6, r6, #1
	cmp r5, #4
	blo _02164332
_0216434E:
	cmp r4, #0
	bne _02164354
	mov r4, #1
_02164354:
	mov r0, r4
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The choice of stage of what a player chose: in a race, the act of the first seven zones. Local and online versus.
NONMATCH_FUNC s32 VSLobbyMenu__GetStageChoice(u32 value, u32 act)
{
#ifdef NON_MATCHING
    if (VSLobbyMenu__IsRace())
    {
        if (value < ACTS_WITH_CHOICE)
            return act + value * 2;

        return value + ACTS_WITH_CHOICE;
    }

    return value;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	mov r4, r1
	bl VSLobbyMenu__IsRace
	cmp r0, #0
	beq _0216437C
	cmp r5, #7
	bhs _02164378
	lsl r0, r5, #1
	add r0, r4, r0
	pop {r3, r4, r5, pc}
_02164378:
	add r0, r5, #7
	pop {r3, r4, r5, pc}
_0216437C:
	mov r0, r5
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Whether the match is a race (else a ring battle). Local and online versus.
NONMATCH_FUNC BOOL VSLobbyMenu__IsRace(void)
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
	bne _0216438C
	mov r0, #1
	bx lr
_0216438C:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the room to be connected. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__Main_AwaitConnection(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_22:
            VSRoomManager__Func_20613E4();
            break;

        case VSROOMMANAGER_STATUS_24:
            CreateVSRoomManager();
            break;

        case VSROOMMANAGER_STATUS_0:
            LeaveDisconnected(work);
            break;

        case VSROOMMANAGER_STATUS_12:
        case VSROOMMANAGER_STATUS_20:
            work->playerID = VSRoomManager__IsHost() ? 0 : 1;
            work->isHost   = VSRoomManager__IsHost();
            SetCurrentTaskMainEvent(VSLobbyMenu__Main_SendHello);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0xc
	bgt _021643AC
	bge _021643FE
	cmp r0, #0
	beq _021643CC
	pop {r4, pc}
_021643AC:
	cmp r0, #0x18
	bgt _02164422
	cmp r0, #0x14
	blt _02164422
	beq _021643FE
	cmp r0, #0x16
	beq _021643C0
	cmp r0, #0x18
	beq _021643C6
	pop {r4, pc}
_021643C0:
	bl VSRoomManager__Func_20613E4
	pop {r4, pc}
_021643C6:
	bl CreateVSRoomManager
	pop {r4, pc}
_021643CC:
	mov r0, #1
	bl RequestSysEventChange
	bl NextSysEvent
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _021643EE
	bl VSLobbyMenu__IsFirstMatch
	cmp r0, #0
	bne _021643EE
	bl ReleaseStageCommonAssets
	bl ReleaseStageCommonArchives
_021643EE:
	bl DestroyVSRoomManager
	ldr r0, [r4, #8]
	bl DestroyTask
	bl DestroyCurrentTask
	pop {r4, pc}
_021643FE:
	bl VSRoomManager__IsHost
	cmp r0, #0
	beq _0216440A
	mov r1, #0
	b _0216440C
_0216440A:
	mov r1, #1
_0216440C:
	mov r0, #0xe2
	lsl r0, r0, #2
	str r1, [r4, r0]
	bl VSRoomManager__IsHost
	mov r1, #0xe
	lsl r1, r1, #6
	str r0, [r4, r1]
	ldr r0, =VSLobbyMenu__Main_SendHello
	bl SetCurrentTaskMainEvent
_02164422:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sends the first data: the stages this console allows and the seed of the random numbers. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__Main_SendHello(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);
    VSLobbyData *data = &work->data;
    void *received    = VSRoomManager__GetUnknown2();
    u32 stages;
    u32 random;

    if (VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_0)
    {
        LeaveDisconnected(work);
        return;
    }

    if (VSRoomManager__Func_2061A24())
    {
        MI_CpuCopy32(received, data, sizeof(*data));
        data->players[work->playerID].status = 0;

        stages = VSLobbyMenu__GetUnlockedStages();
        data->stages |= stages;
        random = GetRandomDisplayNumber();
        data->seed ^= random;

        VSRoomManager__SendData(data, sizeof(*data));
        VSRoomManager__PrepareSendBuffer();
        SetCurrentTaskMainEvent(VSLobbyMenu__Main_AwaitHello);
    }
#else
    // clang-format off
	push {r4, r5, r6, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	mov r0, #0xe3
	lsl r0, r0, #2
	add r5, r4, r0
	bl VSRoomManager__GetUnknown2
	mov r6, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bne _02164476
	mov r0, #1
	bl RequestSysEventChange
	bl NextSysEvent
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _02164466
	bl VSLobbyMenu__IsFirstMatch
	cmp r0, #0
	bne _02164466
	bl ReleaseStageCommonAssets
	bl ReleaseStageCommonArchives
_02164466:
	bl DestroyVSRoomManager
	ldr r0, [r4, #8]
	bl DestroyTask
	bl DestroyCurrentTask
	pop {r4, r5, r6, pc}
_02164476:
	bl VSRoomManager__Func_2061A24
	cmp r0, #0
	beq _021644C0
	mov r0, r6
	mov r1, r5
	mov r2, #0x10
	bl MIi_CpuCopy32
	mov r1, #0xe2
	lsl r1, r1, #2
	ldr r1, [r4, r1]
	add r0, r5, #5
	lsl r3, r1, #1
	ldrb r2, [r0, r3]
	mov r1, #0x3c
	bic r2, r1
	strb r2, [r0, r3]
	bl VSLobbyMenu__GetUnlockedStages
	ldr r1, [r5, #8]
	orr r0, r1
	str r0, [r5, #8]
	bl GetRandomDisplayNumber
	ldr r1, [r5, #0]
	eor r0, r1
	str r0, [r5]
	mov r0, r5
	mov r1, #0x10
	bl VSRoomManager__SendData
	bl VSRoomManager__PrepareSendBuffer
	ldr r0, =VSLobbyMenu__Main_AwaitHello
	bl SetCurrentTaskMainEvent
_021644C0:
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Takes the other console's first data. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__Main_AwaitHello(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);
    VSLobbyData *data;
    VSLobbyData *received;
    u32 random;

    if (VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_0)
    {
        LeaveDisconnected(work);
        return;
    }

    if (VSRoomManager__Func_20619B4())
    {
        data     = &work->data;
        received = (VSLobbyData *)VSRoomManager__GetUnknown2();
        data->stages |= received->stages;
        random = GetRandomDisplayNumber();
        data->seed ^= random;

        SetCurrentTaskMainEvent(VSLobbyMenu__Main_Start);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bne _0216450A
	mov r0, #1
	bl RequestSysEventChange
	bl NextSysEvent
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _021644FA
	bl VSLobbyMenu__IsFirstMatch
	cmp r0, #0
	bne _021644FA
	bl ReleaseStageCommonAssets
	bl ReleaseStageCommonArchives
_021644FA:
	bl DestroyVSRoomManager
	ldr r0, [r4, #8]
	bl DestroyTask
	bl DestroyCurrentTask
	pop {r3, r4, r5, pc}
_0216450A:
	bl VSRoomManager__Func_20619B4
	cmp r0, #0
	beq _02164538
	mov r0, #0xe3
	lsl r0, r0, #2
	add r5, r4, r0
	bl VSRoomManager__GetUnknown2
	ldr r1, [r5, #8]
	ldr r0, [r0, #8]
	orr r0, r1
	str r0, [r5, #8]
	bl GetRandomDisplayNumber
	mov r1, #0xe3
	lsl r1, r1, #2
	ldr r2, [r4, r1]
	eor r0, r2
	str r0, [r4, r1]
	ldr r0, =VSLobbyMenu__Main_Start
	bl SetCurrentTaskMainEvent
_02164538:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets the match up in the game's state and makes the screen, unless online it first has to wait. Local and online
// versus.
NONMATCH_FUNC void VSLobbyMenu__Main_Start(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);

    if (VSRoomManager__GetUsingNetwork() == VSROOMMANAGER_NETWORK_2 && VSRoomManager__IsUsingGlobalRoom())
    {
        // online only. The original uses what TrySaveGameData left, though the function is declared void
        if (!((BOOL (*)(BOOL))SaveGame__SetLastPlayedVsMode)(gameState.vsBattleType == VSBATTLE_RACE ? TRUE : FALSE))
        {
            RequestSysEventChange(2);
            NextSysEvent();
            DestroyTask(work->sendTask);
            DestroyCurrentTask();
            return;
        }
    }

    work->flags |= LOBBY_FLAGS_RUNNING;
    work->timer++;

    if (VSLobbyMenu__IsFirstMatch())
    {
        gameState.gameMode     = GAMEMODE_VS_BATTLE;
        gameState.vsBattleType = VSRoomManager__GetBattleMode() == VSROOMMANAGER_MATCH_RACE ? VSBATTLE_RACE : VSBATTLE_RINGS;
        gameState.gameFlag &= ~0x430;

        if (VSRoomManager__CheckUsingNetwork_2())
            gameState.gameFlag |= 0x30;
        else if (VSRoomManager__GetUsingNetwork() == VSROOMMANAGER_NETWORK_2)
            gameState.gameFlag |= 0x420;
        else
            gameState.gameFlag |= 0x20;

        VSLobbyMenu__InitAssets();
    }
    else if (VSRoomManager__GetUsingNetwork() != VSROOMMANAGER_NETWORK_2)
    {
        VSLobbyMenu__InitAssets();
    }
    else
    {
        VSRoomManager__Func_20618A8();
        SetCurrentTaskMainEvent(VSLobbyMenu__Main_AwaitOnlineMatch);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r5, =gameState
	bl VSRoomManager__GetUsingNetwork
	cmp r0, #2
	bne _02164586
	bl VSRoomManager__IsUsingGlobalRoom
	cmp r0, #0
	beq _02164586
	mov r0, r5
	ldr r0, [r0, #0x20]
	cmp r0, #0
	bne _02164566
	mov r0, #1
	b _02164568
_02164566:
	mov r0, #0
_02164568:
	bl SaveGame__SetLastPlayedVsMode
	cmp r0, #0
	bne _02164586
	mov r0, #2
	bl RequestSysEventChange
	bl NextSysEvent
	ldr r0, [r4, #8]
	bl DestroyTask
	bl DestroyCurrentTask
	pop {r3, r4, r5, pc}
_02164586:
	ldr r1, [r4, #0]
	mov r0, #0x1f
	orr r0, r1
	str r0, [r4]
	mov r0, #0xe1
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r1, r1, #1
	str r1, [r4, r0]
	bl VSLobbyMenu__IsFirstMatch
	cmp r0, #0
	beq _021645EE
	mov r0, #1
	str r0, [r5, #0x14]
	bl VSRoomManager__GetBattleMode
	cmp r0, #0
	bne _021645B0
	mov r0, #0
	b _021645B2
_021645B0:
	mov r0, #1
_021645B2:
	str r0, [r5, #0x20]
	ldr r1, [r5, #0x10]
	ldr r0, =0xFFFFFBCF
	and r0, r1
	str r0, [r5, #0x10]
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _021645CE
	ldr r1, [r5, #0x10]
	mov r0, #0x30
	orr r0, r1
	str r0, [r5, #0x10]
	b _021645E8
_021645CE:
	bl VSRoomManager__GetUsingNetwork
	cmp r0, #2
	ldr r1, [r5, #0x10]
	bne _021645E2
	mov r0, #0x42
	lsl r0, r0, #4
	orr r0, r1
	str r0, [r5, #0x10]
	b _021645E8
_021645E2:
	mov r0, #0x20
	orr r0, r1
	str r0, [r5, #0x10]
_021645E8:
	bl VSLobbyMenu__InitAssets
	pop {r3, r4, r5, pc}
_021645EE:
	bl VSRoomManager__GetUsingNetwork
	cmp r0, #2
	beq _021645FC
	bl VSLobbyMenu__InitAssets
	pop {r3, r4, r5, pc}
_021645FC:
	bl VSRoomManager__Func_20618A8
	ldr r0, =VSLobbyMenu__Main_AwaitOnlineMatch
	bl SetCurrentTaskMainEvent
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only: waits for the room of a second match.
NONMATCH_FUNC void VSLobbyMenu__Main_AwaitOnlineMatch(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            LeaveDisconnected(work);
            break;

        case VSROOMMANAGER_STATUS_20:
            VSLobbyMenu__InitAssets();
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0
	beq _0216462A
	cmp r0, #0x14
	beq _0216465C
	pop {r4, pc}
_0216462A:
	mov r0, #1
	bl RequestSysEventChange
	bl NextSysEvent
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _0216464C
	bl VSLobbyMenu__IsFirstMatch
	cmp r0, #0
	bne _0216464C
	bl ReleaseStageCommonAssets
	bl ReleaseStageCommonArchives
_0216464C:
	bl DestroyVSRoomManager
	ldr r0, [r4, #8]
	bl DestroyTask
	bl DestroyCurrentTask
	pop {r4, pc}
_0216465C:
	bl VSLobbyMenu__InitAssets
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Makes the lobby's screen: backgrounds, sprites, the players' plates and the screens to choose. Local and online
// versus.
NONMATCH_FUNC void VSLobbyMenu__InitAssets(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);
    Background background;
    void *file;
    const VSLobbyMenuSpriteInfo *info;
    AnimatorSprite *animator;
    u32 i;
    u32 stateFlags;
    u32 first;
    u32 second;
    u32 leftOver; // what the last call returned, which the original hands to VSState__AllocAssets
    u32 score;
    u32 opponentScore;
    char16 *name;
    u16 nameLength;
    u32 size;
    BOOL useEngineB;
    u16 anim;

    VSLobbyMenu__SetupDisplay();
    LoadSysSound(SYSSOUND_GROUP_DL_PLAY);
    VSLobbyMenu__LoadAssets(&work->assets);

    file = work->assets.bgMain;
    InitBackground(&background, file, BACKGROUND_FLAG_LOAD_ALL, FALSE, BACKGROUND_1, 32, 24);
    DrawBackground(&background);
    InitBackground(&background, file, BACKGROUND_FLAG_LOAD_ALL, TRUE, BACKGROUND_1, 32, 24);
    background.position.y = BACKGROUND_SECOND_Y;
    DrawBackground(&background);

    file = work->assets.bgSub;
    InitBackground(&background, file, BACKGROUND_FLAG_LOAD_ALL, FALSE, BACKGROUND_2, 32, 32);
    DrawBackground(&background);
    InitBackground(&background, file, BACKGROUND_FLAG_LOAD_ALL, TRUE, BACKGROUND_2, 32, 32);
    DrawBackground(&background);

    info     = &VSLobbyMenu__Sprites[0];
    animator = &work->animators[0];
    for (i = 0; i < SPRITE_COUNT; i++, info++, animator++)
    {
        useEngineB = info->useEngineB;
        file       = ((void **)&work->assets)[info->file];
        anim       = info->anim;

        if (i == SPRITE_MODE)
            size = StageSelectMenu__GetSpriteSizeFromAnims(file, useEngineB, 0, 1, -1);
        else
            size = SpriteUnknown__GetSpriteSizeFromAnim(file, useEngineB, anim);

        SpriteUnknown__InitAnimator(animator, file, anim, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, useEngineB, size, info->paletteRow, info->oamPriority,
                                    info->oamOrder);
        animator->pos = info->pos;

        if (i == SPRITE_MODE)
        {
            if (VSLobbyMenu__IsRace())
                AnimatorSprite__SetAnimation(animator, 0);
            else
                AnimatorSprite__SetAnimation(animator, 1);
        }
    }

    score         = 0;
    opponentScore = 0;
    FontFile__Init(&work->font);
    FontFile__InitFromPath(&work->font, aFntFontIplFnt_2, 0);

    stateFlags = VSSTATE_FLAG_NO_OPEN_ANIM | VSSTATE_FLAG_NO_CLOSE_ANIM;
    leftOver = VSRoomManager__GetUsingNetwork();
    if (leftOver == VSROOMMANAGER_NETWORK_2)
    {
        second = 1;
        first  = 0;
        stateFlags |= VSSTATE_FLAG_NO_NUMBERS; // online: the scores are shown
    }
    else if ((leftOver = VSRoomManager__IsHost()) != 0)
    {
        first  = 0;
        second = 1;
    }
    else
    {
        first  = 1;
        second = 0;
    }

    VSState__AllocAssets(leftOver); // it doesn't use its argument
    VSState__LoadAssets(stateFlags, STATE_ENGINE, STATE_PRIORITY, 0);
    VSState__InitText(&work->font, STATE_TEXT_BG, STATE_TEXT_ROW, STATE_TEXT_VRAM);

    if (VSRoomManager__GetUsingNetwork() == VSROOMMANAGER_NETWORK_2)
    {
        score         = SaveGame__GetOnlineScore();
        opponentScore = VSRoomManager__GetOpponentScore();
    }

    VSState__SetPlayerInfo(first, score);
    name       = VSRoomManager__GetOpponentName();
    nameLength = VSRoomManager__GetOpponentNameLength();
    VSState__SetPlayerInfoEx(second, name, nameLength, opponentScore);
    VSState__InitSprites(stateFlags);

    VSStageSelectMenu__Alloc();
    work->flags |= LOBBY_FLAG_CHARACTER;
    LoadConnectionStatusIconAssets();
    CreateConnectionStatusIcon(CONNECTION_MODE_AUTO, FALSE, ICON_PALETTE_ROW, ICON_PRIORITY, 0, ICON_X, ICON_Y);
    VSCharacterSelect__Alloc();
    work->flags |= LOBBY_FLAG_STAGE_SELECT;

    StartSamplingTouchInput(1);
    TouchField__Init(&work->touchField);
    work->frames    = 0;
    work->countdown = 0;
    VSRoomManager__PrepareSendBuffer();

    SetCurrentTaskMainEvent(VSLobbyMenu__Main_AwaitOpponent);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x70
	bl GetCurrentTaskWork_
	str r0, [sp, #0x24]
	bl VSLobbyMenu__SetupDisplay
	mov r0, #0
	bl LoadSysSound
	ldr r0, [sp, #0x24]
	add r0, #0xc
	bl VSLobbyMenu__LoadAssets
	ldr r0, [sp, #0x24]
	mov r2, #0x38
	ldr r4, [r0, #0x28]
	mov r0, #1
	str r0, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	mov r0, #0x18
	str r0, [sp, #8]
	add r0, sp, #0x28
	mov r1, r4
	mov r3, #0
	bl InitBackground
	add r0, sp, #0x28
	bl DrawBackground
	mov r3, #1
	str r3, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	mov r0, #0x18
	str r0, [sp, #8]
	add r0, sp, #0x28
	mov r1, r4
	mov r2, #0x38
	bl InitBackground
	mov r0, #0xc0
	str r0, [sp, #0x34]
	add r0, sp, #0x28
	bl DrawBackground
	ldr r0, [sp, #0x24]
	mov r2, #0x38
	ldr r4, [r0, #0x24]
	mov r0, #2
	str r0, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	str r0, [sp, #8]
	add r0, sp, #0x28
	mov r1, r4
	mov r3, #0
	bl InitBackground
	add r0, sp, #0x28
	bl DrawBackground
	mov r0, #2
	str r0, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	str r0, [sp, #8]
	add r0, sp, #0x28
	mov r1, r4
	mov r2, #0x38
	mov r3, #1
	bl InitBackground
	add r0, sp, #0x28
	bl DrawBackground
	ldr r5, [sp, #0x24]
	ldr r4, =VSLobbyMenu__Sprites
	mov r6, #0
	add r5, #0x34
_02164706:
	ldrh r0, [r4, #0]
	ldr r7, [r4, #4]
	lsl r1, r0, #2
	ldr r0, [sp, #0x24]
	add r0, r0, r1
	ldr r0, [r0, #0xc]
	cmp r6, #2
	str r0, [sp, #0x14]
	ldrh r0, [r4, #2]
	str r0, [sp, #0x20]
	bne _02164730
	mov r0, #0
	mvn r0, r0
	str r0, [sp]
	ldr r0, [sp, #0x14]
	mov r1, r7
	mov r2, #0
	mov r3, #1
	bl StageSelectMenu__GetSpriteSizeFromAnims
	b _0216473A
_02164730:
	ldr r0, [sp, #0x14]
	ldr r2, [sp, #0x20]
	mov r1, r7
	bl SpriteUnknown__GetSpriteSizeFromAnim
_0216473A:
	str r7, [sp]
	str r0, [sp, #4]
	ldrb r0, [r4, #0xc]
	mov r3, #2
	ldr r1, [sp, #0x14]
	str r0, [sp, #8]
	ldrb r0, [r4, #0xd]
	lsl r3, r3, #0xa
	str r0, [sp, #0xc]
	ldrb r0, [r4, #0xe]
	str r0, [sp, #0x10]
	ldr r2, [sp, #0x20]
	mov r0, r5
	bl SpriteUnknown__InitAnimator
	ldr r0, [r4, #8]
	cmp r6, #2
	str r0, [r5, #8]
	bne _0216477A
	bl VSLobbyMenu__IsRace
	cmp r0, #0
	beq _02164772
	mov r0, r5
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	b _0216477A
_02164772:
	mov r0, r5
	mov r1, #1
	bl AnimatorSprite__SetAnimation
_0216477A:
	add r6, r6, #1
	add r4, #0x10
	add r5, #0x64
	cmp r6, #7
	blo _02164706
	mov r0, #0
	mov r7, #0xbd
	str r0, [sp, #0x1c]
	str r0, [sp, #0x18]
	ldr r0, [sp, #0x24]
	lsl r7, r7, #2
	add r0, r0, r7
	bl FontFile__Init
	ldr r0, [sp, #0x24]
	ldr r1, =aFntFontIplFnt_2
	add r0, r0, r7
	mov r2, #0
	bl FontFile__InitFromPath
	mov r4, #6
	bl VSRoomManager__GetUsingNetwork
	cmp r0, #2
	bne _021647B4
	mov r5, #1
	mov r6, #0
	orr r4, r5
	b _021647C6
_021647B4:
	bl VSRoomManager__IsHost
	cmp r0, #0
	beq _021647C2
	mov r6, #0
	mov r5, #1
	b _021647C6
_021647C2:
	mov r6, #1
	mov r5, #0
_021647C6:
	bl VSState__AllocAssets
	mov r1, #0
	mov r0, r4
	mov r2, #2
	mov r3, r1
	bl VSState__LoadAssets
	ldr r0, [sp, #0x24]
	mov r1, #0
	add r0, r0, r7
	mov r2, #7
	mov r3, #1
	bl VSState__InitText
	bl VSRoomManager__GetUsingNetwork
	cmp r0, #2
	bne _021647F8
	bl SaveGame__GetOnlineScore
	str r0, [sp, #0x1c]
	bl VSRoomManager__GetOpponentScore
	str r0, [sp, #0x18]
_021647F8:
	ldr r1, [sp, #0x1c]
	mov r0, r6
	bl VSState__SetPlayerInfo
	bl VSRoomManager__GetOpponentName
	mov r6, r0
	bl VSRoomManager__GetOpponentNameLength
	mov r2, r0
	ldr r3, [sp, #0x18]
	mov r0, r5
	mov r1, r6
	bl VSState__SetPlayerInfoEx
	mov r0, r4
	bl VSState__InitSprites
	bl VSStageSelectMenu__Alloc
	ldr r0, [sp, #0x24]
	ldr r1, [r0, #0]
	mov r0, #1
	lsl r0, r0, #0xe
	orr r1, r0
	ldr r0, [sp, #0x24]
	str r1, [r0]
	bl LoadConnectionStatusIconAssets
	mov r1, #0
	str r1, [sp]
	mov r0, #0xe4
	str r0, [sp, #4]
	mov r0, #0xa6
	str r0, [sp, #8]
	mov r0, #2
	mov r2, #0xc
	mov r3, #1
	bl CreateConnectionStatusIcon
	bl VSCharacterSelect__Alloc
	ldr r0, [sp, #0x24]
	ldr r1, [r0, #0]
	mov r0, #2
	lsl r0, r0, #0xc
	orr r1, r0
	ldr r0, [sp, #0x24]
	str r1, [r0]
	mov r0, #1
	bl StartSamplingTouchInput
	mov r1, #0x3a
	ldr r0, [sp, #0x24]
	lsl r1, r1, #4
	add r0, r0, r1
	bl TouchField__Init
	ldr r1, =0x0000039E
	ldr r0, [sp, #0x24]
	mov r2, #0
	strh r2, [r0, r1]
	sub r1, r1, #2
	strh r2, [r0, r1]
	bl VSRoomManager__PrepareSendBuffer
	ldr r0, =VSLobbyMenu__Main_AwaitOpponent
	bl SetCurrentTaskMainEvent
	add sp, #0x70
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the other console to have made its screen, then fades in and opens the choice of character. Local and
// online versus.
NONMATCH_FUNC void VSLobbyMenu__Main_AwaitOpponent(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);

    if (VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_0)
    {
        SetCurrentTaskMainEvent(VSLobbyMenu__Main_Abort);
        return;
    }

    if (VSRoomManager__Func_20619B4())
    {
        work->timer = 0;

        if (renderCoreGFXControlA.brightness != 0)
            CreateDrawFadeTask(renderCoreGFXControlA.brightness < 0 ? DRAW_FADE_TASK_FLAG_FADE_TO_BLACK
                                                                    : DRAW_FADE_TASK_FLAG_FADE_TO_BLACK | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS,
                               FADE_SPEED);
        else
            CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_APPLY_BRIGHTNESS_TO_SYSTEM | DRAW_FADE_TASK_FLAG_FADE_TO_BLACK, FADE_SPEED);

        PlaySysTrack(LOBBY_TRACK, FALSE);
        VSCharacterSelect__Create();
        SetCurrentTaskMainEvent(VSLobbyMenu__Main_ChooseCharacter);
    }
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bne _021648B0
	ldr r0, =VSLobbyMenu__Main_Abort
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_021648B0:
	bl VSRoomManager__Func_20619B4
	cmp r0, #0
	beq _021648FE
	mov r0, #0xe1
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r4, r0]
	ldr r1, =renderCoreGFXControlA+0x00000040
	mov r0, #0x18
	ldrsh r0, [r1, r0]
	cmp r0, #0
	beq _021648E0
	bge _021648D0
	mov r0, #2
	b _021648D2
_021648D0:
	mov r0, #3
_021648D2:
	lsl r0, r0, #0x10
	mov r1, #1
	lsr r0, r0, #0x10
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	b _021648EA
_021648E0:
	mov r1, #1
	mov r0, #0x42
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
_021648EA:
	mov r0, #0x29
	mov r1, #0
	bl PlaySysTrack
	mov r0, #0
	bl VSCharacterSelect__Create
	ldr r0, =VSLobbyMenu__Main_ChooseCharacter
	bl SetCurrentTaskMainEvent
_021648FE:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The two players choose their characters. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__Main_ChooseCharacter(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);

    if (VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_0)
    {
        SetCurrentTaskMainEvent(VSLobbyMenu__Main_Abort);
        return;
    }

    work->timer++;
    VSLobbyMenu__Update(work);
    VSLobbyMenu__Draw(work);

    if (VSCharacterSelect__IsFinished())
    {
        VSCharacterSelect__Free();
        work->flags &= ~LOBBY_FLAG_CHARACTER;
        VSStageSelectMenu__Create(VSSTAGESELECTMENU_FLAG_NONE);
        SetCurrentTaskMainEvent(VSLobbyMenu__Main_ChooseStage);
    }
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bne _02164924
	ldr r0, =VSLobbyMenu__Main_Abort
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_02164924:
	mov r0, #0xe1
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r1, r1, #1
	str r1, [r4, r0]
	mov r0, r4
	bl VSLobbyMenu__Update
	mov r0, r4
	bl VSLobbyMenu__Draw
	bl VSCharacterSelect__IsFinished
	cmp r0, #0
	beq _0216495A
	bl VSCharacterSelect__Free
	ldr r1, [r4, #0]
	ldr r0, =0xFFFFBFFF
	and r0, r1
	str r0, [r4]
	mov r0, #0
	bl VSStageSelectMenu__Create
	ldr r0, =VSLobbyMenu__Main_ChooseStage
	bl SetCurrentTaskMainEvent
_0216495A:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The stage is chosen; then tells the other console that this one has. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__Main_ChooseStage(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);

    if (VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_0)
    {
        SetCurrentTaskMainEvent(VSLobbyMenu__Main_Abort);
        return;
    }

    work->timer++;
    VSLobbyMenu__Update(work);
    VSLobbyMenu__Draw(work);

    if (VSStageSelectMenu__IsFinished())
    {
        if (work->isHost)
            work->data.flags |= DATA_FLAG_HOST_CHOSE;
        else
            work->data.flags |= DATA_FLAG_GUEST_CHOSE;

        SetCurrentTaskMainEvent(VSLobbyMenu__Main_DecideStage);
    }
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bne _02164980
	ldr r0, =VSLobbyMenu__Main_Abort
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_02164980:
	mov r0, #0xe1
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r1, r1, #1
	str r1, [r4, r0]
	mov r0, r4
	bl VSLobbyMenu__Update
	mov r0, r4
	bl VSLobbyMenu__Draw
	bl VSStageSelectMenu__IsFinished
	cmp r0, #0
	beq _021649C6
	mov r1, #0xe
	lsl r1, r1, #6
	ldr r0, [r4, r1]
	cmp r0, #0
	beq _021649B2
	mov r0, r1
	add r0, #0x1a
	ldrh r2, [r4, r0]
	mov r0, #2
	b _021649BA
_021649B2:
	mov r0, r1
	add r0, #0x1a
	ldrh r2, [r4, r0]
	mov r0, #4
_021649BA:
	orr r0, r2
	add r1, #0x1a
	strh r0, [r4, r1]
	ldr r0, =VSLobbyMenu__Main_DecideStage
	bl SetCurrentTaskMainEvent
_021649C6:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Once both have chosen, the host decides the stage and the guest takes it; both put the match in the game's state.
// Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__Main_DecideStage(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);
    VSLobbyData *data = &work->data;
    VSLobbyData *received;
    BOOL ready = TRUE;
    s32 choices[PLAYER_COUNT];
    u32 i;

    if (VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_0)
    {
        SetCurrentTaskMainEvent(VSLobbyMenu__Main_Abort);
        return;
    }

    work->timer++;
    VSLobbyMenu__Update(work);
    VSLobbyMenu__Draw(work);

    for (i = 0; i < PLAYER_COUNT; i++)
    {
        switch (data->players[i].status)
        {
            case VSSTATE_STATUS_CHOICE_14:
            case VSSTATE_STATUS_CHOICE_BY_16:
            case VSSTATE_STATUS_CHOICE_2:
            case VSSTATE_STATUS_CHOICE_3:
            case VSSTATE_STATUS_TEXT_6:
            case VSSTATE_STATUS_CHOICE_BY_25:
                break;

            default:
                ready = FALSE;
                break;
        }
    }

    if (!ready)
        return;

    if (work->playerID == 0)
    {
        for (i = 0; i < PLAYER_COUNT; i++)
        {
            switch (data->players[i].status)
            {
                case VSSTATE_STATUS_CHOICE_14:
                case VSSTATE_STATUS_CHOICE_BY_16:
                case VSSTATE_STATUS_CHOICE_2:
                case VSSTATE_STATUS_CHOICE_BY_25:
                    choices[i] = VSLobbyMenu__GetStageChoice(data->players[i].value, 0);
                    break;

                case VSSTATE_STATUS_CHOICE_3:
                    choices[i] = VSLobbyMenu__GetStageChoice(data->players[i].value, 1);
                    break;

                case VSSTATE_STATUS_TEXT_6:
                    choices[i] = -1; // no choice
                    break;
            }
        }

        if (choices[0] == -1 && choices[1] != -1)
        {
            data->stage = choices[1];
            data->flags &= ~DATA_FLAG_RANDOM;
        }
        else if (choices[0] != -1 && choices[1] == -1)
        {
            data->stage = choices[0];
            data->flags &= ~DATA_FLAG_RANDOM;
        }
        else if (choices[0] == -1 && choices[1] == -1)
        {
            data->stage = VSLobbyMenu__GetRandomStage();
            data->flags |= DATA_FLAG_RANDOM;
        }
        else if (choices[0] == choices[1])
        {
            data->stage = choices[0];
            data->flags &= ~DATA_FLAG_RANDOM;
        }
        else
        {
            data->stage = choices[(mtMathRand() >> 4) & 1];
            data->flags |= DATA_FLAG_RANDOM;
        }

        data->flags |= DATA_FLAG_DECIDED;
    }
    else
    {
        if ((data->flags & DATA_FLAG_DECIDED) == 0)
            return;

        if (VSRoomManager__Func_2061A24())
        {
            received    = (VSLobbyData *)VSRoomManager__GetUnknown2();
            data->stage = received->stage;
            data->flags |= data->flags; // writes the flags as they are
        }
    }

    if (VSLobbyMenu__IsRace())
        gameState.stageID = VSLobbyMenu__RaceStages[data->stage];
    else
        gameState.stageID = VSLobbyMenu__RingBattleStages[data->stage];

    gameState.characterID[0] = data->players[work->playerID].character & 1;

    // the second is this console's character too, and the third the other's, on both consoles
    if (work->playerID == 0)
    {
        gameState.characterID[1]      = data->players[0].character & 1;
        gameState.nextDemoCharacterID = data->players[1].character & 1;
    }
    else
    {
        gameState.characterID[1]      = data->players[1].character & 1;
        gameState.nextDemoCharacterID = data->players[0].character & 1;
    }

    VSRoomManager__PrepareSendBuffer();
    SetCurrentTaskMainEvent(VSLobbyMenu__Main_SendStage);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #8
	bl GetCurrentTaskWork_
	mov r7, r0
	mov r0, #0xe3
	lsl r0, r0, #2
	mov r6, #1
	add r5, r7, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bne _021649F4
	ldr r0, =VSLobbyMenu__Main_Abort
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
_021649F4:
	mov r0, #0xe1
	lsl r0, r0, #2
	ldr r1, [r7, r0]
	add r1, r1, #1
	str r1, [r7, r0]
	mov r0, r7
	bl VSLobbyMenu__Update
	mov r0, r7
	bl VSLobbyMenu__Draw
	mov r4, #0
	mov r0, r4
	b _02164A48
_02164A10:
	lsl r1, r4, #1
	add r1, r5, r1
	ldrb r1, [r1, #5]
	lsl r1, r1, #0x1a
	lsr r1, r1, #0x1c
	cmp r1, #0xc
	bhi _02164A44
	add r1, r1, r1
	add r1, pc
	ldrh r1, [r1, #6]
	lsl r1, r1, #0x10
	asr r1, r1, #0x10
	add pc, r1
_02164A2A:
	.hword _02164A44 - _02164A2A - 2
	.hword _02164A44 - _02164A2A - 2
	.hword _02164A44 - _02164A2A - 2
	.hword _02164A44 - _02164A2A - 2
	.hword _02164A44 - _02164A2A - 2
	.hword _02164A44 - _02164A2A - 2
	.hword _02164A44 - _02164A2A - 2
	.hword _02164A46 - _02164A2A - 2
	.hword _02164A46 - _02164A2A - 2
	.hword _02164A46 - _02164A2A - 2
	.hword _02164A46 - _02164A2A - 2
	.hword _02164A46 - _02164A2A - 2
	.hword _02164A46 - _02164A2A - 2
_02164A44:
	mov r6, r0
_02164A46:
	add r4, r4, #1
_02164A48:
	cmp r4, #2
	blo _02164A10
	cmp r6, #0
	bne _02164A52
	b _02164BFA
_02164A52:
	mov r0, #0xe2
	lsl r0, r0, #2
	ldr r0, [r7, r0]
	cmp r0, #0
	beq _02164A5E
	b _02164B64
_02164A5E:
	mov r4, #0
	add r6, sp, #0
	b _02164ABE
_02164A64:
	lsl r0, r4, #1
	add r0, r5, r0
	ldrb r1, [r0, #5]
	lsl r1, r1, #0x1a
	lsr r1, r1, #0x1c
	cmp r1, #0xc
	bhi _02164ABC
	add r1, r1, r1
	add r1, pc
	ldrh r1, [r1, #6]
	lsl r1, r1, #0x10
	asr r1, r1, #0x10
	add pc, r1
_02164A7E:
	.hword _02164ABC - _02164A7E - 2
	.hword _02164ABC - _02164A7E - 2
	.hword _02164ABC - _02164A7E - 2
	.hword _02164ABC - _02164A7E - 2
	.hword _02164ABC - _02164A7E - 2
	.hword _02164ABC - _02164A7E - 2
	.hword _02164ABC - _02164A7E - 2
	.hword _02164A98 - _02164A7E - 2
	.hword _02164A98 - _02164A7E - 2
	.hword _02164A98 - _02164A7E - 2
	.hword _02164AA6 - _02164A7E - 2
	.hword _02164AB4 - _02164A7E - 2
	.hword _02164A98 - _02164A7E - 2
_02164A98:
	ldrb r0, [r0, #4]
	mov r1, #0
	bl VSLobbyMenu__GetStageChoice
	lsl r1, r4, #2
	str r0, [r6, r1]
	b _02164ABC
_02164AA6:
	ldrb r0, [r0, #4]
	mov r1, #1
	bl VSLobbyMenu__GetStageChoice
	lsl r1, r4, #2
	str r0, [r6, r1]
	b _02164ABC
_02164AB4:
	mov r0, #0
	lsl r1, r4, #2
	mvn r0, r0
	str r0, [r6, r1]
_02164ABC:
	add r4, r4, #1
_02164ABE:
	cmp r4, #2
	blo _02164A64
	mov r0, #0
	ldr r1, [sp]
	mvn r0, r0
	cmp r1, r0
	bne _02164ADE
	ldr r1, [sp, #4]
	cmp r1, r0
	beq _02164ADE
	strb r1, [r5, #0xc]
	ldrh r1, [r5, #0xe]
	mov r0, #0x10
	bic r1, r0
	strh r1, [r5, #0xe]
	b _02164B5A
_02164ADE:
	mov r0, #0
	ldr r2, [sp]
	mvn r0, r0
	cmp r2, r0
	beq _02164AFA
	ldr r1, [sp, #4]
	cmp r1, r0
	bne _02164AFA
	strb r2, [r5, #0xc]
	ldrh r1, [r5, #0xe]
	mov r0, #0x10
	bic r1, r0
	strh r1, [r5, #0xe]
	b _02164B5A
_02164AFA:
	mov r0, #0
	ldr r1, [sp]
	mvn r0, r0
	cmp r1, r0
	bne _02164B1A
	ldr r1, [sp, #4]
	cmp r1, r0
	bne _02164B1A
	bl VSLobbyMenu__GetRandomStage
	strb r0, [r5, #0xc]
	ldrh r1, [r5, #0xe]
	mov r0, #0x10
	orr r0, r1
	strh r0, [r5, #0xe]
	b _02164B5A
_02164B1A:
	ldr r1, [sp]
	ldr r0, [sp, #4]
	cmp r1, r0
	bne _02164B2E
	strb r1, [r5, #0xc]
	ldrh r1, [r5, #0xe]
	mov r0, #0x10
	bic r1, r0
	strh r1, [r5, #0xe]
	b _02164B5A
_02164B2E:
	ldr r1, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r2, [r1, #0]
	mov r3, r2
	mul r3, r0
	ldr r0, =0x3C6EF35F
	add r0, r3, r0
	str r0, [r1]
	lsr r0, r0, #0x10
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	asr r1, r0, #4
	mov r0, #1
	and r0, r1
	lsl r1, r0, #2
	add r0, sp, #0
	ldr r0, [r0, r1]
	strb r0, [r5, #0xc]
	ldrh r1, [r5, #0xe]
	mov r0, #0x10
	orr r0, r1
	strh r0, [r5, #0xe]
_02164B5A:
	ldrh r1, [r5, #0xe]
	mov r0, #8
	orr r0, r1
	strh r0, [r5, #0xe]
	b _02164B82
_02164B64:
	ldrh r1, [r5, #0xe]
	mov r0, #8
	tst r0, r1
	beq _02164BFA
	bl VSRoomManager__Func_2061A24
	cmp r0, #0
	beq _02164B82
	bl VSRoomManager__GetUnknown2
	ldrb r0, [r0, #0xc]
	strb r0, [r5, #0xc]
	ldrh r0, [r5, #0xe]
	orr r0, r0
	strh r0, [r5, #0xe]
_02164B82:
	bl VSLobbyMenu__IsRace
	cmp r0, #0
	ldrb r1, [r5, #0xc]
	beq _02164B94
	ldr r0, =VSLobbyMenu__RaceStages
	ldrb r1, [r0, r1]
	ldr r0, =gameState
	b _02164B9A
_02164B94:
	ldr r0, =VSLobbyMenu__RingBattleStages
	ldrb r1, [r0, r1]
	ldr r0, =gameState
_02164B9A:
	mov r2, #0xe2
	lsl r2, r2, #2
	strh r1, [r0, #0x28]
	ldr r0, [r7, r2]
	mov r1, #1
	lsl r0, r0, #1
	add r0, r5, r0
	ldrb r0, [r0, #5]
	lsl r0, r0, #0x1e
	lsr r0, r0, #0x1e
	mov r3, r0
	ldr r0, =gameState
	and r3, r1
	str r3, [r0, #4]
	ldr r0, [r7, r2]
	cmp r0, #0
	bne _02164BD6
	ldrb r0, [r5, #5]
	lsl r0, r0, #0x1e
	lsr r0, r0, #0x1e
	mov r2, r0
	ldr r0, =gameState
	and r2, r1
	str r2, [r0, #8]
	ldrb r0, [r5, #7]
	lsl r0, r0, #0x1e
	lsr r0, r0, #0x1e
	and r1, r0
	ldr r0, =gameState
	b _02164BEE
_02164BD6:
	ldrb r0, [r5, #7]
	lsl r0, r0, #0x1e
	lsr r0, r0, #0x1e
	mov r2, r0
	ldr r0, =gameState
	and r2, r1
	str r2, [r0, #8]
	ldrb r0, [r5, #5]
	lsl r0, r0, #0x1e
	lsr r0, r0, #0x1e
	and r1, r0
	ldr r0, =gameState
_02164BEE:
	str r1, [r0, #0xc]
	bl VSRoomManager__PrepareSendBuffer
	ldr r0, =VSLobbyMenu__Main_SendStage
	bl SetCurrentTaskMainEvent
_02164BFA:
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the other console to have the stage too, then shows it. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__Main_SendStage(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);

    if (VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_0)
    {
        SetCurrentTaskMainEvent(VSLobbyMenu__Main_Abort);
        return;
    }

    work->timer++;
    VSLobbyMenu__Update(work);
    VSLobbyMenu__Draw(work);

    if (VSRoomManager__Func_20619B4())
    {
        if ((work->data.flags & DATA_FLAG_RANDOM) != 0)
            VSStageSelectMenu__Create(VSSTAGESELECTMENU_FLAG_GUEST | VSSTAGESELECTMENU_FLAG_RANDOM);
        else
            VSStageSelectMenu__Create(VSSTAGESELECTMENU_FLAG_GUEST);

        work->countdown = NO_COUNTDOWN;
        SetCurrentTaskMainEvent(VSLobbyMenu__Main_ShowStage);
    }
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bne _02164C38
	ldr r0, =VSLobbyMenu__Main_Abort
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_02164C38:
	mov r0, #0xe1
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r1, r1, #1
	str r1, [r4, r0]
	mov r0, r4
	bl VSLobbyMenu__Update
	mov r0, r4
	bl VSLobbyMenu__Draw
	bl VSRoomManager__Func_20619B4
	cmp r0, #0
	beq _02164C82
	mov r0, #0xe3
	lsl r0, r0, #2
	add r0, r4, r0
	ldrh r1, [r0, #0xe]
	mov r0, #0x10
	tst r0, r1
	beq _02164C6C
	mov r0, #3
	bl VSStageSelectMenu__Create
	b _02164C72
_02164C6C:
	mov r0, #1
	bl VSStageSelectMenu__Create
_02164C72:
	mov r1, #0
	mov r0, #0xe7
	mvn r1, r1
	lsl r0, r0, #2
	strh r1, [r4, r0]
	ldr r0, =VSLobbyMenu__Main_ShowStage
	bl SetCurrentTaskMainEvent
_02164C82:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Shows the stage and leaves for it, or calls the match off. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__Main_ShowStage(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);

    if (VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_0)
    {
        SetCurrentTaskMainEvent(VSLobbyMenu__Main_Abort);
        return;
    }

    work->timer++;
    VSLobbyMenu__Update(work);
    VSLobbyMenu__Draw(work);

    if (VSStageSelectMenu__IsFinished())
    {
        switch (VSStageSelectMenu__GetStatus())
        {
            case VSSTAGESELECTMENU_STATUS_CLOSED:
                CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS, FADE_SPEED);
                FadeSysTrack(FADE_TRACK_FRAMES);
                work->flags |= LOBBY_FLAG_STAGE_CHOSEN;
                SetCurrentTaskMainEvent(VSLobbyMenu__Main_AwaitFadeOut);
                break;

            case VSSTAGESELECTMENU_STATUS_ABORTED:
                work->flags &= ~LOBBY_FLAG_STAGE_CHOSEN;
                VSRoomManager__Func_206150C();
                SetCurrentTaskMainEvent(VSLobbyMenu__Main_AwaitDisconnect);
                break;
        }
    }
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bne _02164CA4
	ldr r0, =VSLobbyMenu__Main_Abort
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_02164CA4:
	mov r0, #0xe1
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r1, r1, #1
	str r1, [r4, r0]
	mov r0, r4
	bl VSLobbyMenu__Update
	mov r0, r4
	bl VSLobbyMenu__Draw
	bl VSStageSelectMenu__IsFinished
	cmp r0, #0
	beq _02164D04
	bl VSStageSelectMenu__GetStatus
	cmp r0, #2
	beq _02164CD0
	cmp r0, #4
	beq _02164CF2
	pop {r4, pc}
_02164CD0:
	mov r1, #1
	mov r0, #5
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	mov r0, #0xc
	bl FadeSysTrack
	mov r0, #1
	ldr r1, [r4, #0]
	lsl r0, r0, #0xc
	orr r0, r1
	str r0, [r4]
	ldr r0, =VSLobbyMenu__Main_AwaitFadeOut
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_02164CF2:
	ldr r1, [r4, #0]
	ldr r0, =0xFFFFEFFF
	and r0, r1
	str r0, [r4]
	bl VSRoomManager__Func_206150C
	ldr r0, =VSLobbyMenu__Main_AwaitDisconnect
	bl SetCurrentTaskMainEvent
_02164D04:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the connection to be closed. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__Main_AwaitDisconnect(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);

    VSLobbyMenu__Update(work);
    VSLobbyMenu__Draw(work);

    if (VSRoomManager__GetStatus() != OPPONENT_STATUS_DISCONNECTING)
    {
        gameState.displayDWCErrorCode = FALSE;
        SetCurrentTaskMainEvent(VSLobbyMenu__Main_Abort);
    }
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	bl VSLobbyMenu__Update
	mov r0, r4
	bl VSLobbyMenu__Draw
	bl VSRoomManager__GetStatus
	cmp r0, #0
	beq _02164D38
	cmp r0, #0x15
	beq _02164D44
	cmp r0, #0x16
_02164D38:
	ldr r0, =gameState+0x00000100
	mov r1, #0
	str r1, [r0, #0x64]
	ldr r0, =VSLobbyMenu__Main_Abort
	bl SetCurrentTaskMainEvent
_02164D44:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the screen to be black. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__Main_AwaitFadeOut(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);

    work->timer++;
    VSLobbyMenu__Update(work);
    VSLobbyMenu__Draw(work);

    if (IsDrawFadeTaskFinished())
    {
        DestroyDrawFadeTask();
        SetCurrentTaskMainEvent(VSLobbyMenu__Main_Leave);
    }
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r1, #0xe1
	mov r4, r0
	lsl r1, r1, #2
	ldr r2, [r4, r1]
	add r2, r2, #1
	str r2, [r4, r1]
	bl VSLobbyMenu__Update
	mov r0, r4
	bl VSLobbyMenu__Draw
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _02164D7E
	bl DestroyDrawFadeTask
	ldr r0, =VSLobbyMenu__Main_Leave
	bl SetCurrentTaskMainEvent
_02164D7E:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Frees the lobby and goes on: to the match, or out of it if the connection was lost. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__Main_Leave(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);

    work->timer++;
    StopSamplingTouchInput();

    if ((work->flags & LOBBY_FLAG_CHARACTER) != 0)
    {
        VSCharacterSelect__Free();
        work->flags &= ~LOBBY_FLAG_CHARACTER;
    }
    ReleaseConnectionStatusIconAssets();
    if ((work->flags & LOBBY_FLAG_STAGE_SELECT) != 0)
    {
        VSStageSelectMenu__Release();
        work->flags &= ~LOBBY_FLAG_STAGE_SELECT;
    }
    VSState__ReleaseAssets();
    FontFile__Release(&work->font);
    VSLobbyMenu__ReleaseAssets(&work->assets);

    mtMathSetRandSeed(work->data.seed);
    RequestSysEventChange((s16)work->nextEvent);
    NextSysEvent();
    ReleaseSysSound();

    if (VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_0)
    {
        if ((work->flags & LOBBY_FLAG_STAGE_CHOSEN) != 0)
        {
            if (VSRoomManager__CheckUsingNetwork_2() && !VSLobbyMenu__IsFirstMatch())
                ReleaseStageCommonAssets();

            VSStageSelectMenu__ReleaseStageAssets();
        }
        else if (VSRoomManager__CheckUsingNetwork_2() && !VSLobbyMenu__IsFirstMatch())
        {
            ReleaseStageCommonAssets();
            ReleaseStageCommonArchives();
        }

        RequestSysEventChange(1);
    }

    DestroyVSRoomManager();
    DestroyTask(work->sendTask);
    DestroyCurrentTask();
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	mov r0, #0xe1
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r1, r1, #1
	str r1, [r4, r0]
	bl StopSamplingTouchInput
	mov r0, #1
	ldr r1, [r4, #0]
	lsl r0, r0, #0xe
	tst r0, r1
	beq _02164DB0
	bl VSCharacterSelect__Free
	ldr r1, [r4, #0]
	ldr r0, =0xFFFFBFFF
	and r0, r1
	str r0, [r4]
_02164DB0:
	bl ReleaseConnectionStatusIconAssets
	mov r0, #2
	ldr r1, [r4, #0]
	lsl r0, r0, #0xc
	tst r0, r1
	beq _02164DCA
	bl VSStageSelectMenu__Release
	ldr r1, [r4, #0]
	ldr r0, =0xFFFFDFFF
	and r0, r1
	str r0, [r4]
_02164DCA:
	bl VSState__ReleaseAssets
	mov r0, #0xbd
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontFile__Release
	mov r0, r4
	add r0, #0xc
	bl VSLobbyMenu__ReleaseAssets
	mov r0, #0xe3
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	ldr r0, =_mt_math_rand
	str r1, [r0]
	ldr r0, [r4, #4]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	bl RequestSysEventChange
	bl NextSysEvent
	bl ReleaseSysSound
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bne _02164E46
	mov r0, #1
	ldr r1, [r4, #0]
	lsl r0, r0, #0xc
	tst r0, r1
	beq _02164E28
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _02164E22
	bl VSLobbyMenu__IsFirstMatch
	cmp r0, #0
	bne _02164E22
	bl ReleaseStageCommonAssets
_02164E22:
	bl VSStageSelectMenu__ReleaseStageAssets
	b _02164E40
_02164E28:
	bl VSRoomManager__CheckUsingNetwork_2
	cmp r0, #0
	beq _02164E40
	bl VSLobbyMenu__IsFirstMatch
	cmp r0, #0
	bne _02164E40
	bl ReleaseStageCommonAssets
	bl ReleaseStageCommonArchives
_02164E40:
	mov r0, #1
	bl RequestSysEventChange
_02164E46:
	bl DestroyVSRoomManager
	ldr r0, [r4, #8]
	bl DestroyTask
	bl DestroyCurrentTask
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The connection was lost on the way: closes the screens that are open. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__Main_Abort(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);

    work->nextEvent = 1;
    work->timer++;
    VSLobbyMenu__RemoveFlag(LOBBY_FLAG_RECEIVE | LOBBY_FLAG_SHOW_STATUS);

    if ((work->flags & LOBBY_FLAG_CHARACTER) != 0)
        VSCharacterSelect__Abort();
    if ((work->flags & LOBBY_FLAG_STAGE_SELECT) != 0)
        VSStageSelectMenu__Abort();

    VSLobbyMenu__Update(work);
    VSLobbyMenu__Draw(work);
    SetCurrentTaskMainEvent(VSLobbyMenu__Main_AwaitAbort);
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	mov r0, #1
	str r0, [r4, #4]
	mov r0, #0xe1
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r1, r1, #1
	str r1, [r4, r0]
	mov r0, #3
	bl VSLobbyMenu__RemoveFlag
	mov r0, #1
	ldr r1, [r4, #0]
	lsl r0, r0, #0xe
	tst r0, r1
	beq _02164E8E
	bl VSCharacterSelect__Abort
_02164E8E:
	mov r0, #2
	ldr r1, [r4, #0]
	lsl r0, r0, #0xc
	tst r0, r1
	beq _02164E9C
	bl VSStageSelectMenu__Abort
_02164E9C:
	mov r0, r4
	bl VSLobbyMenu__Update
	mov r0, r4
	bl VSLobbyMenu__Draw
	ldr r0, =VSLobbyMenu__Main_AwaitAbort
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for those screens to have closed, then fades out. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__Main_AwaitAbort(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = TaskGetWorkCurrent(VSLobbyMenu);

    work->timer++;
    VSLobbyMenu__Update(work);
    VSLobbyMenu__Draw(work);

    if ((work->flags & LOBBY_FLAG_STAGE_SELECT) != 0 && !VSStageSelectMenu__IsFinished())
        return;
    if ((work->flags & LOBBY_FLAG_CHARACTER) != 0 && !VSCharacterSelect__IsFinished())
        return;

    CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FADE_SPEED);
    FadeSysTrack(FADE_TRACK_FRAMES);
    SetCurrentTaskMainEvent(VSLobbyMenu__Main_AwaitFadeOut);
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r1, #0xe1
	mov r4, r0
	lsl r1, r1, #2
	ldr r2, [r4, r1]
	add r2, r2, #1
	str r2, [r4, r1]
	bl VSLobbyMenu__Update
	mov r0, r4
	bl VSLobbyMenu__Draw
	mov r0, #2
	ldr r1, [r4, #0]
	lsl r0, r0, #0xc
	tst r0, r1
	beq _02164EE2
	bl VSStageSelectMenu__IsFinished
	cmp r0, #0
	beq _02164F08
_02164EE2:
	mov r0, #1
	ldr r1, [r4, #0]
	lsl r0, r0, #0xe
	tst r0, r1
	beq _02164EF4
	bl VSCharacterSelect__IsFinished
	cmp r0, #0
	beq _02164F08
_02164EF4:
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
	mov r0, #0xc
	bl FadeSysTrack
	ldr r0, =VSLobbyMenu__Main_AwaitFadeOut
	bl SetCurrentTaskMainEvent
_02164F08:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sends this console's data every frame. Local and online versus.
NONMATCH_FUNC void VSLobbyMenu__Main_Send(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu *work = VSLobbyMenu__sVars.lobbyMenu;

    if (VSRoomManager__GetStatus() != VSROOMMANAGER_STATUS_24 && VSRoomManager__Func_2061A24())
        VSRoomManager__SendData(&work->data, sizeof(work->data));
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSLobbyMenu__sVars
	ldr r4, [r0, #8]
	bl VSRoomManager__GetStatus
	cmp r0, #0x18
	beq _02164F32
	bl VSRoomManager__Func_2061A24
	cmp r0, #0
	beq _02164F32
	mov r0, #0xe3
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0x10
	bl VSRoomManager__SendData
_02164F32:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>
