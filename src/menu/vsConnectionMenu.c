#include <menu/vsSubMenus.h>
#include <menu/vsMenu.h>
#include <menu/vsState.h>
#include <menu/vsConnectionMenuText.h>
#include <menu/stageClear.h>
#include <game/audio/sysSound.h>
#include <game/file/archiveFile.h>
#include <game/game/gameState.h>
#include <game/graphics/background.h>
#include <game/graphics/drawFadeTask.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/sprite.h>
#include <game/graphics/spriteUnknown.h>
#include <game/graphics/tileCanvas.h>
#include <game/input/padInput.h>
#include <game/input/touchInput.h>
#include <game/network/vsRoomManager.h>
#include <game/save/saveGame.h>
#include <game/system/allocator.h>
#include <game/system/task.h>
#include <game/util/confirmDialog.h>
#include <game/util/tweenTask.h>

// --------------------
// CONSTANTS
// --------------------

#define ASSET_FILE_COUNT 3
#define ROOM_COUNT       VSROOMMANAGER_ROOMLIST_COUNT
#define ROOM_LAST        (ROOM_COUNT - 1)
#define ROOM_NAME_LENGTH 12 // char16 between the link level and the touch area; names are SAVEGAME_MAX_NAME_LEN at most
#define ANTENNA_LEVELS   4

#define PRIORITY_MAIN 1
#define PRIORITY_DRAW 0x81

// the sprites of the list of rooms
#define SPRITE_ROW       0 // a free row
#define SPRITE_ROW_ROOM  1 // a row with a room
#define SPRITE_FRAME     2
#define SPRITE_RACE      3
#define SPRITE_RING      4
#define SPRITE_ANTENNA   5 // ANTENNA_LEVELS of them, by the strength of the link
#define SPRITE_CURSOR    9
#define SPRITE_COUNT     10

// their animations in the join.bb file
#define ANIM_ROW      0
#define ANIM_ROW_ROOM 1
#define ANIM_FRAME    2
#define ANIM_CURSOR   3
#define ANIM_RACE     4
#define ANIM_RING     5
#define ANIM_PLAYER   6 // of the waiting screen, drawn twice

#define ANIM_WAIT_ICON 0 // in the file of the console's language

// where the two players are drawn while they wait
#define WAIT_ICON_X    0x80
#define WAIT_ICON_Y    0x62
#define PLAYER_LEFT_X  0x2C
#define PLAYER_RIGHT_X 0xD4
#define PLAYER_Y       0x61

// the list of rooms, on the sub screen
#define ROW_X           0x18
#define ROW_HEIGHT      0x10
#define ROW_Y_HIDDEN    0xDE // of the first row, under the screen
#define ROW_Y_SHOWN     0x1E
#define ROW_TWEEN_DELAY 2 // frames between a row and the next one
#define ROW_TWEEN_TIME  0x12
#define ROW_TWEEN_CURVE FLOAT_TO_FX32(1.0)
#define ROW_PRIORITY    0x61
#define ROW_MODE_X      0xAA // from the row's position
#define ROW_ANTENNA_X   0xBE
#define ROW_ICON_Y      8

#define TEXT_BG        2
#define TEXT_ROW       0
#define TEXT_VRAM      1
#define TEXT_LEFT      2
#define TEXT_TOP       2
#define TEXT_RIGHT     0x1E
#define TEXT_BOTTOM    0x17
#define TEXT_NUMBER_X  0x18
#define TEXT_NAME_X    0x28
#define TEXT_Y         0xE // of the first row
#define TEXT_NUMBER_W  8

#define REFRESH_FRAMES 4 // between two readings of the rooms

#define DIALOG_PALETTE_ROW  0xB
#define DIALOG_PRIORITY     1
#define DIALOG_ORDER        0

#define FADE_SPEED        FLOAT_TO_FX32(1.0)
#define FADE_TRACK_FRAMES 12

#define SFX_ROOM_FULL 0xD

// VSState's arguments for this screen
#define STATE_ENGINE   0 // main screen
#define STATE_PRIORITY 3
#define STATE_ORDER    0
#define STATE_TEXT_BG  2
#define STATE_TEXT_ROW 0
#define STATE_TEXT_VRAM 1

// titles and messages of the versus menu
#define TITLE_RACE         VSMENU_TITLE_RACE
#define TITLE_RING_BATTLE  VSMENU_TITLE_RING_BATTLE
#define TITLE_WIRELESS     VSMENU_TITLE_WIRELESS
#define MESSAGE_NO_ROOMS   9
#define MESSAGE_ROOMS      0xA
#define MESSAGE_ROOM_FULL  0x43

// --------------------
// ENUMS
// --------------------

// what the screen's result holds before it is one of VSConnectionResult_
enum VSConnectionState_
{
    STATE_RUNNING = 5,
    STATE_CLOSING_MATCHED,
    STATE_CLOSING_CANCELED,
    STATE_CLOSING_NETWORK_ERROR,
    STATE_CLOSING_SAVE_ERROR,
};

// why the screen closes, VSConnectionMenu__Close
enum VSConnectionClose_
{
    CLOSE_MATCHED,
    CLOSE_CANCELED,
    CLOSE_NETWORK_ERROR,
    CLOSE_SAVE_ERROR,
};

// --------------------
// STRUCTS
// --------------------

struct VSConnectionMenu_
{
    void *sprJoin;     // member 6 of "/bb/dmwf_join.bb"
    void *sprJoinLang; // the member of the console's language
    void *antenna;     // "/narc/dmcmn_antenna_lz7.narc"
    s32 result;        // VSConnectionState, then VSConnectionResult
    u16 flags;         // VSCONNECTION_*
};

typedef struct VSConnectionRoom_
{
    BOOL exists;
    u16 unknown4; // VSRoomManager__Func_2061194
    u16 unknown6;
    VSRoomManagerMatchType battleMode;
    u32 linkLevel;
    char16 name[ROOM_NAME_LENGTH];
    TouchArea touchArea;
    Task *tween;
} VSConnectionRoom;

typedef struct VSConnectionRoomList_
{
    VSConnectionRoom rooms[ROOM_COUNT];
    AnimatorSprite sprites[SPRITE_COUNT];
    u16 selected;
    u16 count;
} VSConnectionRoomList;

typedef struct VSConnectionMenuWork_
{
    VSConnectionMenu *menu;
    Task *drawTask; // draws the list of rooms
    VSConnectionMenuText text;
    VSConnectionRoomList list;
    u32 refreshTimer;
    AnimatorSprite waitIcon;
    AnimatorSprite player;
} VSConnectionMenuWork;

// --------------------
// VARIABLES
// --------------------

Task *VSConnectionMenu__Singleton;

static const HitboxRect VSConnectionMenu__RowHitbox = { 0, 0, 192, 16 };

static char aBbDmwfJoinBb[]     = "/bb/dmwf_join.bb";
static char aNarcDmcmnAnten_0[] = "/narc/dmcmn_antenna_lz7.narc";
static char16 aFormatNumber[]   = { '%', 'd', 0, 0 };
static char16 aFormatName[]     = { '%', 's', 0, 0 };

// --------------------
// FUNCTION DECLS
// --------------------

static void VSConnectionMenu__Destructor(Task *task);
static void VSConnectionMenu__VSStateCallback(u32 event, struct VSState_ *state, void *context);
static void VSConnectionMenu__Close(u32 reason);
static void VSConnectionMenu__TouchCallback_Back(void *context);
static void VSConnectionMenu__TouchCallback_None(void *context);
static void VSConnectionMenu__TweenCallback_RoomsOpened(TweenTaskEvent event, TweenTask *tween, void *arg);
static void VSConnectionMenu__TouchAreaCallback_Room(TouchAreaResponse *response, TouchArea *area, void *userData);
static void VSConnectionMenu__TweenCallback_RoomsClosed(TweenTaskEvent event, TweenTask *tween, void *arg);
static void VSConnectionMenu__Main_AwaitClose(void);
static void VSConnectionMenu__Main_AwaitDisconnect(void);
static void VSConnectionMenu__Main_Idle(void);
static void VSConnectionMenu__Main_AwaitPlayer(void);
static void VSConnectionMenu__Main_AskAccept(void);
static void VSConnectionMenu__Main_AwaitAccept(void);
static void VSConnectionMenu__Main_FadeOutHost(void);
static void VSConnectionMenu__Main_InitRoomList(void);
static void VSConnectionMenu__Main_OpenRoomList(void);
static void VSConnectionMenu__Main_AwaitRoomList(void);
static void VSConnectionMenu__Main_LoadRoomList(void);
static void VSConnectionMenu__Main_ChooseRoom(void);
static void VSConnectionMenu__Main_CloseRoomList(void);
static void VSConnectionMenu__Main_CloseRoomList2(void);
static void VSConnectionMenu__Main_CloseRoomList3(void);
static void VSConnectionMenu__Main_JoinRoom(void);
static void VSConnectionMenu__Main_AwaitHost(void);
static void VSConnectionMenu__Main_FadeOutGuest(void);
static void VSConnectionMenu__Main_StopMain(void);
static void VSConnectionMenu__Main_AwaitRefusedOK(void);
static void VSConnectionMenu__Main_DrawRoomList(void);
static void VSConnectionMenu__Main_AwaitDownloader(void);
static void VSConnectionMenu__Main_AskSendDownload(void);
static void VSConnectionMenu__Main_SendDownload(void);
static void VSConnectionMenu__Main_AwaitDownload(void);
static void VSConnectionMenu__Main_FadeOutDownload(void);
static void VSConnectionMenu__Main_AwaitDownloadDisconnect(void);
static void VSConnectionMenu__Main_AwaitOnlinePlayer(void);
static void VSConnectionMenu__Main_AwaitOnlineAccept(void);
static void VSConnectionMenu__Main_StartOnlineFade(void);
static void VSConnectionMenu__Main_FadeOutOnline(void);

// --------------------
// INLINE FUNCTIONS
// --------------------

// the waiting screen's two players
static inline void DrawPlayers(VSConnectionMenuWork *work)
{
    AnimatorSprite__ProcessAnimation(&work->waitIcon, NULL, NULL);
    AnimatorSprite__DrawFrame(&work->waitIcon);

    AnimatorSprite__ProcessAnimation(&work->player, NULL, NULL);
    work->player.pos.x = PLAYER_LEFT_X;
    work->player.pos.y = PLAYER_Y;
    AnimatorSprite__DrawFrame(&work->player);
    work->player.pos.x = PLAYER_RIGHT_X;
    AnimatorSprite__DrawFrame(&work->player);
}

static inline void StartFadeOut(void)
{
    CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS, FADE_SPEED);
    FadeSysTrack(FADE_TRACK_FRAMES);
}

static inline void OpenAcceptButtons(void)
{
    ConfirmButtons__Open(VSMenu__GetYesNoButton(), CONFIRMBUTTONS_TYPE_OK, TRUE, DIALOG_PALETTE_ROW, DIALOG_PRIORITY, DIALOG_ORDER);
}

static inline void CloseAcceptButtons(void)
{
    ConfirmButtons__Close(VSMenu__GetYesNoButton());

    while (!ConfirmButtons__IsClosed(VSMenu__GetYesNoButton()))
        ConfirmButtons__Process(VSMenu__GetYesNoButton());
}

// whether the buttons closed with OK
static inline BOOL ProcessAcceptButtons(void)
{
    ConfirmButtons__Process(VSMenu__GetYesNoButton());

    return ConfirmButtons__IsClosed(VSMenu__GetYesNoButton()) && ConfirmButtons__GetSelection(VSMenu__GetYesNoButton()) == CONFIRMBUTTONS_SELECTION_OK;
}

// B, or the back button was touched
static inline BOOL CheckBack(void)
{
    return (padInput.btnPress & PAD_BUTTON_B) != 0 || (VSMenu__GetUnknownTouchResponseFlags() & TOUCHAREA_RESPONSE_40000) != 0;
}

// leaves the list of rooms
static inline void LeaveRoomList(VSConnectionRoomList *list)
{
    TouchField *field;
    VSConnectionRoom *room;

    PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);

    list->sprites[SPRITE_RACE].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    list->sprites[SPRITE_RING].flags |= ANIMATOR_FLAG_DISABLE_DRAW;

    field = VSMenu__GetUnknownTouchField();
    for (room = list->rooms; room != &list->rooms[ROOM_COUNT]; room++)
        TouchField__RemoveArea(field, &room->touchArea);

    VSConnectionMenu__Close(CLOSE_CANCELED);
}

static inline void OpenRowTween(VSConnectionRoom *room, s32 i, u16 delay, TweenTaskCallback callback, void *arg)
{
    CreateTweenTask(&room->touchArea.rect.position.y, TWEENTASK_VALUE_SHORT, room->touchArea.rect.position.y, ROW_Y_SHOWN + i * ROW_HEIGHT, delay, ROW_TWEEN_TIME,
                    TweenValue, ROW_TWEEN_CURVE, callback, arg, 0, ROW_PRIORITY, TASK_GROUP(0));
}

static inline void CloseRowTween(VSConnectionRoom *room, s32 i)
{
    room->tween = CreateTweenTask(&room->touchArea.rect.position.y, TWEENTASK_VALUE_SHORT, ROW_Y_SHOWN + i * ROW_HEIGHT, ROW_Y_HIDDEN + i * ROW_HEIGHT,
                                  (u16)((ROOM_LAST - i) * ROW_TWEEN_DELAY), ROW_TWEEN_TIME, TweenValue, ROW_TWEEN_CURVE, TweenTaskCallback_ClearTaskPtr,
                                  &room->tween, 0, ROW_PRIORITY, TASK_GROUP(0));
}

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
// Loads the screen's files. Local and online versus.
NONMATCH_FUNC VSConnectionMenu *VSConnectionMenu__LoadAssets(void)
{
#ifdef NON_MATCHING
    VSConnectionMenu *menu;
    u32 language;

    menu = HeapAllocHead(HEAP_SYSTEM, sizeof(*menu));
    MI_CpuClear16(menu, sizeof(*menu));

    menu->sprJoin = ArchiveFile__Load(aBbDmwfJoinBb, 6, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_IS_COMPRESSED, NULL);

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
            language = OS_LANGUAGE_ENGLISH;
            break;
    }

    menu->sprJoinLang = ArchiveFile__Load(aBbDmwfJoinBb, language, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_IS_COMPRESSED, NULL);
    menu->antenna     = ArchiveFile__Load(aNarcDmcmnAnten_0, ARCHIVEFILE_ID_NONE, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_IS_COMPRESSED, NULL);

    VSState__AllocAssets((u32)menu->antenna); // it doesn't use its argument
    VSState__LoadAssets(VSSTATE_FLAG_USE_SYSTEM_HEAP, STATE_ENGINE, STATE_PRIORITY, STATE_ORDER);

    return menu;
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #4
	mov r0, #0x14
	bl _AllocHeadHEAP_SYSTEM
	mov r4, r0
	mov r0, #0
	mov r1, r4
	mov r2, #0x14
	bl MIi_CpuClear16
	mov r2, #0
	ldr r0, =aBbDmwfJoinBb
	str r2, [sp]
	mov r1, #6
	mov r3, #1
	bl ArchiveFile__Load
	str r0, [r4]
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _0216A9E4
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0216A9D0:
	.hword _0216A9DC - _0216A9D0 - 2
	.hword _0216A9DC - _0216A9D0 - 2
	.hword _0216A9DC - _0216A9D0 - 2
	.hword _0216A9DC - _0216A9D0 - 2
	.hword _0216A9DC - _0216A9D0 - 2
	.hword _0216A9DC - _0216A9D0 - 2
_0216A9DC:
	bl RenderCore_GetLanguagePtr
	ldrb r1, [r0, #0]
	b _0216A9E6
_0216A9E4:
	mov r1, #1
_0216A9E6:
	mov r2, #0
	ldr r0, =aBbDmwfJoinBb
	str r2, [sp]
	mov r3, #1
	bl ArchiveFile__Load
	str r0, [r4, #4]
	mov r2, #0
	ldr r0, =aNarcDmcmnAnten_0
	str r2, [sp]
	sub r1, r2, #1
	mov r3, #1
	bl ArchiveFile__Load
	str r0, [r4, #8]
	bl VSState__AllocAssets
	mov r0, #1
	mov r1, #0
	lsl r0, r0, #0x1e
	mov r2, #3
	mov r3, r1
	bl VSState__LoadAssets
	mov r0, r4
	add sp, #4
	pop {r3, r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Frees the screen's files. Local and online versus.
NONMATCH_FUNC void VSConnectionMenu__ReleaseAssets(VSConnectionMenu *menu)
{
#ifdef NON_MATCHING
    void **file;

    VSState__ReleaseAssets();

    for (file = &menu->sprJoin; file != &menu->sprJoin + ASSET_FILE_COUNT; file++)
        HeapFree(HEAP_USER, *file);

    HeapFree(HEAP_SYSTEM, menu);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r6, r0
	bl VSState__ReleaseAssets
	mov r5, r6
	mov r0, #0xc
	beq _0216AA42
	mov r4, r6
	add r4, #0xc
_0216AA36:
	ldr r0, [r5, #0]
	bl _FreeHEAP_USER
	add r5, r5, #4
	cmp r5, r4
	bne _0216AA36
_0216AA42:
	mov r0, r6
	bl _FreeHEAP_SYSTEM
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Makes the screen's two tasks and asks the room manager for a connection of the kind the flags say. Local and online versus.
NONMATCH_FUNC void VSConnectionMenu__Create(VSConnectionMenu *menu, u32 flags)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work;
    TaskMain taskMain;
    u32 slot;
    void *file;

    menu->result = STATE_RUNNING;
    menu->flags  = flags;

    if ((flags & (VSCONNECTION_DOWNLOADPLAY | VSCONNECTION_ONLINE) & 3) != 0)
        taskMain = VSConnectionMenu__Main_Idle;
    else if ((flags & VSCONNECTION_SEARCH_ROOMS) == 0)
        taskMain = VSConnectionMenu__Main_Idle;
    else
        taskMain = VSConnectionMenu__Main_InitRoomList;

    VSConnectionMenu__Singleton = TaskCreate_(taskMain, VSConnectionMenu__Destructor, TASK_FLAG_NONE, 0, PRIORITY_MAIN, TASK_GROUP(0), sizeof(VSConnectionMenuWork));

    work = TaskGetWork(VSConnectionMenu__Singleton, VSConnectionMenuWork);
    MI_CpuClear16(work, sizeof(*work));
    work->menu     = menu;
    work->drawTask = TaskCreate_(NULL, NULL, TASK_FLAG_NONE, 0, PRIORITY_DRAW, TASK_GROUP(0), sizeof(VSConnectionMenuWork)); // the work isn't used
    VSConnectionMenuText__Init(&work->text);

    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3800, GX_BG_CHARBASE_0x04000);

    renderCoreGFXControlA.bgPosition[BACKGROUND_1].x = renderCoreGFXControlA.bgPosition[BACKGROUND_1].y = 0;

    file = work->menu->sprJoinLang;
    SpriteUnknown__InitAnimator(&work->waitIcon, file, ANIM_WAIT_ICON, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, TRUE,
                                SpriteUnknown__GetSpriteSizeFromAnim(file, TRUE, ANIM_WAIT_ICON), 5, 2, 1);
    AnimatorSprite__ProcessAnimation(&work->waitIcon, NULL, NULL);
    work->waitIcon.pos.x = WAIT_ICON_X;
    work->waitIcon.pos.y = WAIT_ICON_Y;

    file = work->menu->sprJoin;
    SpriteUnknown__InitAnimator(&work->player, file, ANIM_PLAYER, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, TRUE,
                                SpriteUnknown__GetSpriteSizeFromAnim(file, TRUE, ANIM_PLAYER), 6, 2, 0);
    AnimatorSprite__ProcessAnimation(&work->player, NULL, NULL);

    VSState__SetCallback(VSConnectionMenu__VSStateCallback, work);
    VSState__InitText((FontFile *)VSMenu__GetFontWindow(), STATE_TEXT_BG, STATE_TEXT_ROW, STATE_TEXT_VRAM);

    if ((flags & 1) != 0) // download play
    {
        VSState__InitSprites(0);
        VSRoomManager__Action_CreateRoom_Downloadplay((flags & VSCONNECTION_RING_BATTLE) != 0 ? VSROOMMANAGER_MATCH_RING_BATTLE : VSROOMMANAGER_MATCH_RACE);
        slot = 0;
    }
    else if ((flags & 2) != 0) // online
    {
        VSState__InitSprites(VSSTATE_FLAG_NO_NUMBERS);
        VSRoomManager__Func_20616C4((flags & VSCONNECTION_FRIENDS) != 0 ? FALSE : TRUE,
                                    (flags & VSCONNECTION_RING_BATTLE) != 0 ? VSROOMMANAGER_MATCH_RING_BATTLE : VSROOMMANAGER_MATCH_RACE);
        slot = 0;
    }
    else if ((flags & VSCONNECTION_SEARCH_ROOMS) == 0)
    {
        VSState__InitSprites(0);
        VSRoomManager__Action_CreateRoom_Wireless((flags & VSCONNECTION_RING_BATTLE) != 0 ? VSROOMMANAGER_MATCH_RING_BATTLE : VSROOMMANAGER_MATCH_RACE);
        slot = 0;
    }
    else
    {
        VSRoomManager__Action_SearchRooms_Wireless();
        slot = 1;
    }

    VSState__SetPlayerInfo(slot, SaveGame__GetOnlineScore());
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x14
	mov r6, r0
	mov r0, #5
	str r0, [r6, #0xc]
	mov r5, r1
	mov r0, #3
	strh r5, [r6, #0x10]
	tst r1, r0
	beq _0216AA64
	ldr r0, =VSConnectionMenu__Main_Idle
	b _0216AA70
_0216AA64:
	add r0, #0xfd
	tst r0, r5
	bne _0216AA6E
	ldr r0, =VSConnectionMenu__Main_Idle
	b _0216AA70
_0216AA6E:
	ldr r0, =VSConnectionMenu__Main_InitRoomList
_0216AA70:
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	ldr r1, =0x00000818
	str r2, [sp, #4]
	str r1, [sp, #8]
	ldr r1, =VSConnectionMenu__Destructor
	mov r3, r2
	bl TaskCreate_
	ldr r1, =VSConnectionMenu__Singleton
	str r0, [r1]
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x00000818
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	str r6, [r4]
	mov r0, #0x81
	str r0, [sp]
	mov r0, #0
	ldr r1, =0x00000818
	str r0, [sp, #4]
	str r1, [sp, #8]
	mov r1, r0
	mov r2, r0
	mov r3, r0
	bl TaskCreate_
	str r0, [r4, #4]
	mov r0, r4
	add r0, #8
	bl VSConnectionMenuText__Init
	ldr r2, =0x0400000C
	mov r0, #0x43
	ldrh r1, [r2, #0]
	and r1, r0
	ldr r0, =0x00000704
	orr r1, r0
	strh r1, [r2]
	add r0, #0x4c
	ldr r1, =renderCoreGFXControlA
	mov r2, #0
	strh r2, [r1, #6]
	ldrh r3, [r1, #6]
	add r6, r4, r0
	strh r3, [r1, #4]
	ldr r1, [r4, #0]
	ldr r7, [r1, #4]
	mov r1, #1
	mov r0, r7
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r1, #1
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #5
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	str r1, [sp, #0x10]
	ldr r3, =0x00000804
	mov r0, r6
	mov r1, r7
	mov r2, #0
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x80
	strh r0, [r6, #8]
	mov r0, #0x62
	strh r0, [r6, #0xa]
	ldr r0, [r4, #0]
	mov r1, #1
	ldr r6, [r0, #0]
	mov r2, #6
	mov r0, r6
	ldr r7, =0x000007B4
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r1, #1
	str r1, [sp]
	str r0, [sp, #4]
	mov r2, #6
	mov r3, r7
	str r2, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r0, #0
	str r0, [sp, #0x10]
	add r0, r4, r7
	mov r1, r6
	add r3, #0x50
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	add r0, r4, r7
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, =VSConnectionMenu__VSStateCallback
	mov r1, r4
	bl VSState__SetCallback
	bl VSMenu__GetFontWindow
	mov r1, #2
	mov r2, #0
	mov r3, #1
	bl VSState__InitText
	mov r0, #1
	mov r1, r5
	tst r1, r0
	beq _0216AB80
	mov r0, #0
	bl VSState__InitSprites
	mov r0, #4
	tst r0, r5
	bne _0216AB76
	mov r0, #0
	b _0216AB78
_0216AB76:
	mov r0, #1
_0216AB78:
	bl VSRoomManager__Action_CreateRoom_Downloadplay
	mov r4, #0
	b _0216ABD4
_0216AB80:
	mov r1, #2
	mov r2, r5
	tst r2, r1
	beq _0216ABAC
	bl VSState__InitSprites
	mov r0, #4
	tst r0, r5
	bne _0216AB96
	mov r1, #0
	b _0216AB98
_0216AB96:
	mov r1, #1
_0216AB98:
	mov r0, #0x10
	tst r0, r5
	bne _0216ABA2
	mov r0, #1
	b _0216ABA4
_0216ABA2:
	mov r0, #0
_0216ABA4:
	bl VSRoomManager__Func_20616C4
	mov r4, #0
	b _0216ABD4
_0216ABAC:
	add r1, #0xfe
	mov r0, r5
	tst r0, r1
	bne _0216ABCE
	mov r0, #0
	bl VSState__InitSprites
	mov r0, #4
	tst r0, r5
	bne _0216ABC4
	mov r0, #0
	b _0216ABC6
_0216ABC4:
	mov r0, #1
_0216ABC6:
	bl VSRoomManager__Action_CreateRoom_Wireless
	mov r4, #0
	b _0216ABD4
_0216ABCE:
	bl VSRoomManager__Action_SearchRooms_Wireless
	mov r4, #1
_0216ABD4:
	bl SaveGame__GetOnlineScore
	mov r1, r0
	mov r0, r4
	bl VSState__SetPlayerInfo
	add sp, #0x14
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Whether the screen has closed. Local and online versus.
NONMATCH_FUNC BOOL VSConnectionMenu__IsFinished(VSConnectionMenu *menu)
{
#ifdef NON_MATCHING
    switch (VSConnectionMenu__GetResult(menu))
    {
        case STATE_RUNNING:
        case STATE_CLOSING_MATCHED:
        case STATE_CLOSING_CANCELED:
        case STATE_CLOSING_NETWORK_ERROR:
        case STATE_CLOSING_SAVE_ERROR:
            return FALSE;
    }

    return TRUE;
#else
    // clang-format off
	push {r3, lr}
	bl VSConnectionMenu__GetResult
	cmp r0, #9
	bhi _0216AC3E
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0216AC26:
	.hword _0216AC3E - _0216AC26 - 2
	.hword _0216AC3E - _0216AC26 - 2
	.hword _0216AC3E - _0216AC26 - 2
	.hword _0216AC3E - _0216AC26 - 2
	.hword _0216AC3E - _0216AC26 - 2
	.hword _0216AC3A - _0216AC26 - 2
	.hword _0216AC3A - _0216AC26 - 2
	.hword _0216AC3A - _0216AC26 - 2
	.hword _0216AC3A - _0216AC26 - 2
	.hword _0216AC3A - _0216AC26 - 2
_0216AC3A:
	mov r0, #0
	pop {r3, pc}
_0216AC3E:
	mov r0, #1
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The flags the screen was asked for. Local and online versus.
NONMATCH_FUNC u32 VSConnectionMenu__GetFlags(VSConnectionMenu *menu)
{
#ifdef NON_MATCHING
    return menu->flags;
#else
    // clang-format off
	ldrh r0, [r0, #0x10]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// How the screen ended. Local and online versus.
NONMATCH_FUNC VSConnectionResult VSConnectionMenu__GetResult(VSConnectionMenu *menu)
{
#ifdef NON_MATCHING
    return menu->result;
#else
    // clang-format off
	ldr r0, [r0, #0xc]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the two sprites of the waiting screen. Local and online versus.
NONMATCH_FUNC void VSConnectionMenu__Destructor(Task *task)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWork(task, VSConnectionMenuWork);

    AnimatorSprite__Release(&work->waitIcon);
    AnimatorSprite__Release(&work->player);
    VSConnectionMenu__Singleton = NULL;
#else
    // clang-format off
	push {r4, lr}
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x75
	lsl r0, r0, #4
	add r0, r4, r0
	bl AnimatorSprite__Release
	ldr r0, =0x000007B4
	add r0, r4, r0
	bl AnimatorSprite__Release
	ldr r0, =VSConnectionMenu__Singleton
	mov r1, #0
	str r1, [r0]
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Once the host's plate is open, shows what it waits for. Local and online versus.
NONMATCH_FUNC void VSConnectionMenu__VSStateCallback(u32 event, struct VSState_ *state, void *context)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = context;
    u32 flags                  = work->menu->flags;

    if (event != VSSTATE_EVENT_OPENED || (flags & VSCONNECTION_HOST_ROOM) == 0)
        return;

    VSState__SetPlayerStatus(0, VSSTATE_STATUS_TEXT_1, 0);

    if ((flags & 1) != 0) // download play
    {
        VSState__SetPlayerStatus(1, VSSTATE_STATUS_TEXT_0, 0);
        VSMenu__SetTouchCallback((TouchAreaCallback)VSConnectionMenu__TouchCallback_Back, (void *)flags);
        SetTaskMainEvent(VSConnectionMenu__Singleton, VSConnectionMenu__Main_AwaitDownloader);
    }
    else if ((flags & 2) != 0) // online
    {
        VSState__SetPlayerStatus(1, VSSTATE_STATUS_TEXT_0, 0);
        VSMenu__SetTouchCallback((TouchAreaCallback)VSConnectionMenu__TouchCallback_Back, (void *)flags);
        SetTaskMainEvent(VSConnectionMenu__Singleton, VSConnectionMenu__Main_AwaitOnlinePlayer);
    }
    else if ((flags & VSCONNECTION_SEARCH_ROOMS) == 0)
    {
        VSState__SetPlayerStatus(1, VSSTATE_STATUS_TEXT_0, 0);
        VSMenu__SetTouchCallback((TouchAreaCallback)VSConnectionMenu__TouchCallback_Back, (void *)flags);
        SetTaskMainEvent(VSConnectionMenu__Singleton, VSConnectionMenu__Main_AwaitPlayer);
    }
    else
    {
        VSState__SetPlayerStatus(1, VSSTATE_STATUS_TEXT_1, 0);
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r1, [r2, #0]
	cmp r0, #1
	ldrh r4, [r1, #0x10]
	bne _0216AD06
	mov r0, #2
	lsl r0, r0, #0xe
	tst r0, r4
	beq _0216AD06
	mov r0, #0
	mov r1, #2
	mov r2, r0
	bl VSState__SetPlayerStatus
	mov r0, #1
	mov r1, r4
	tst r1, r0
	beq _0216ACB8
	mov r1, r0
	mov r2, #0
	bl VSState__SetPlayerStatus
	ldr r0, =VSConnectionMenu__TouchCallback_Back
	mov r1, r4
	bl VSMenu__SetTouchCallback
	ldr r0, =VSConnectionMenu__Singleton
	ldr r1, =VSConnectionMenu__Main_AwaitDownloader
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	pop {r4, pc}
_0216ACB8:
	mov r1, #2
	mov r2, r4
	tst r2, r1
	beq _0216ACDC
	mov r1, r0
	mov r2, #0
	bl VSState__SetPlayerStatus
	ldr r0, =VSConnectionMenu__TouchCallback_Back
	mov r1, r4
	bl VSMenu__SetTouchCallback
	ldr r0, =VSConnectionMenu__Singleton
	ldr r1, =VSConnectionMenu__Main_AwaitOnlinePlayer
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	pop {r4, pc}
_0216ACDC:
	mov r2, r1
	add r2, #0xfe
	tst r2, r4
	bne _0216AD00
	mov r1, r0
	mov r2, #0
	bl VSState__SetPlayerStatus
	ldr r0, =VSConnectionMenu__TouchCallback_Back
	mov r1, r4
	bl VSMenu__SetTouchCallback
	ldr r0, =VSConnectionMenu__Singleton
	ldr r1, =VSConnectionMenu__Main_AwaitPlayer
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	pop {r4, pc}
_0216AD00:
	mov r2, #0
	bl VSState__SetPlayerStatus
_0216AD06:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Starts to close the screen, for one of the CLOSE_* reasons. Local and online versus.
NONMATCH_FUNC void VSConnectionMenu__Close(u32 reason)
{
#ifdef NON_MATCHING
    Task *task                 = VSConnectionMenu__Singleton;
    VSConnectionMenuWork *work = TaskGetWork(task, VSConnectionMenuWork);
    VSConnectionRoomList *list = &work->list;
    VSConnectionRoom *room;
    AnimatorSprite *sprite;
    s32 i;
    u32 flags;

    VSMenu__SetTouchCallback(NULL, NULL);
    SetTaskMainEvent(task, VSConnectionMenu__Main_AwaitClose);
    VSState__Close(VSState__GetFlags());
    VSMenu__GetUnknownTouchField();

    for (i = 0; i < ROOM_COUNT; i++)
        CloseRowTween(&list->rooms[i], i);

    list->sprites[SPRITE_CURSOR].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NONE);

    flags = work->menu->flags;
    if ((flags & 3) == 0 && (flags & VSCONNECTION_SEARCH_ROOMS) != 0)
    {
        VSConnectionMenuText__SetVisible(&work->text, FALSE);

        for (i = 0; i < ROOM_COUNT; i++)
            list->rooms[i].touchArea.responseFlags |= TOUCHAREA_RESPONSE_DISABLED;

        for (sprite = &list->sprites[SPRITE_ROW]; sprite != &list->sprites[SPRITE_RACE]; sprite++)
            AnimatorSprite__Release(sprite);
        for (sprite = &list->sprites[SPRITE_RACE]; sprite != &list->sprites[SPRITE_CURSOR]; sprite++)
            AnimatorSprite__Release(sprite);
        AnimatorSprite__Release(&list->sprites[SPRITE_CURSOR]);

        VSState__SetCallback(NULL, NULL);
        SetTaskMainEvent(task, VSConnectionMenu__Main_StopMain);
        SetTweenTaskCallback(list->rooms[0].tween, VSConnectionMenu__TweenCallback_RoomsClosed, &list->rooms[0].tween);
    }

    switch (reason)
    {
        case CLOSE_MATCHED:
            gameState.gameMode     = GAMEMODE_VS_BATTLE;
            gameState.vsBattleType = (flags & VSCONNECTION_RING_BATTLE) != 0 ? VSBATTLE_RINGS : VSBATTLE_RACE;
            work->menu->result     = STATE_CLOSING_MATCHED;
            break;

        case CLOSE_CANCELED:
            work->menu->result = STATE_CLOSING_CANCELED;
            if ((flags & 2) == 0)
                VSRoomManager__Func_206150C();
            break;

        case CLOSE_NETWORK_ERROR:
            work->menu->result = STATE_CLOSING_NETWORK_ERROR;
            break;

        case CLOSE_SAVE_ERROR:
            work->menu->result = STATE_CLOSING_SAVE_ERROR;
            break;
    }
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x34
	str r0, [sp, #0x24]
	ldr r0, =VSConnectionMenu__Singleton
	ldr r0, [r0, #0]
	str r0, [sp, #0x28]
	bl GetTaskWork_
	str r0, [sp, #0x30]
	str r0, [sp, #0x2c]
	add r0, #0x40
	str r0, [sp, #0x2c]
	mov r0, #0
	mov r1, r0
	bl VSMenu__SetTouchCallback
	ldr r0, [sp, #0x28]
	ldr r1, =VSConnectionMenu__Main_AwaitClose
	bl SetTaskMainEvent
	bl VSState__GetFlags
	bl VSState__Close
	bl VSMenu__GetUnknownTouchField
	ldr r4, [sp, #0x2c]
	mov r5, #0
	mov r7, #0xde
	mov r6, #0x1e
_0216AD58:
	mov r0, #7
	sub r0, r0, r5
	lsl r0, r0, #0x11
	lsr r0, r0, #0x10
	str r0, [sp]
	mov r0, #0x12
	str r0, [sp, #4]
	ldr r0, =TweenValue
	mov r1, #2
	str r0, [sp, #8]
	mov r0, #1
	lsl r0, r0, #0xc
	str r0, [sp, #0xc]
	ldr r0, =TweenTaskCallback_ClearTaskPtr
	mov r2, r6
	str r0, [sp, #0x10]
	mov r0, r4
	add r0, #0x60
	str r0, [sp, #0x14]
	mov r0, #0
	str r0, [sp, #0x18]
	mov r0, #0x61
	str r0, [sp, #0x1c]
	mov r0, #0
	str r0, [sp, #0x20]
	mov r0, r4
	add r0, #0x4c
	add r0, r0, #2
	mov r3, r7
	bl CreateTweenTask
	str r0, [r4, #0x60]
	add r5, r5, #1
	add r4, #0x64
	add r7, #0x10
	add r6, #0x10
	cmp r5, #8
	blt _0216AD58
	mov r1, #0x6e
	ldr r0, [sp, #0x2c]
	lsl r1, r1, #4
	ldr r2, [r0, r1]
	mov r0, #1
	orr r2, r0
	ldr r0, [sp, #0x2c]
	str r2, [r0, r1]
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, [sp, #0x30]
	ldr r0, [r0, #0]
	ldrh r6, [r0, #0x10]
	mov r0, #3
	mov r1, r6
	tst r1, r0
	bne _0216AE4C
	add r0, #0xfd
	tst r0, r6
	beq _0216AE4C
	ldr r0, [sp, #0x30]
	mov r1, #0
	add r0, #8
	bl VSConnectionMenuText__SetVisible
	ldr r2, [sp, #0x2c]
	mov r3, #0
	mov r0, #0x40
_0216ADDE:
	ldr r1, [r2, #0x3c]
	add r3, r3, #1
	orr r1, r0
	str r1, [r2, #0x3c]
	add r2, #0x64
	cmp r3, #8
	blt _0216ADDE
	mov r1, #0x32
	ldr r0, [sp, #0x2c]
	lsl r1, r1, #4
	add r4, r0, r1
	ldr r1, =0x0000044C
	add r5, r0, r1
	cmp r4, r5
	beq _0216AE08
_0216ADFC:
	mov r0, r4
	bl AnimatorSprite__Release
	add r4, #0x64
	cmp r4, r5
	bne _0216ADFC
_0216AE08:
	ldr r1, =0x0000044C
	ldr r0, [sp, #0x2c]
	add r4, r0, r1
	ldr r1, =0x000006A4
	add r5, r0, r1
	cmp r4, r5
	beq _0216AE22
_0216AE16:
	mov r0, r4
	bl AnimatorSprite__Release
	add r4, #0x64
	cmp r4, r5
	bne _0216AE16
_0216AE22:
	ldr r1, =0x000006A4
	ldr r0, [sp, #0x2c]
	add r0, r0, r1
	bl AnimatorSprite__Release
	mov r0, #0
	mov r1, r0
	bl VSState__SetCallback
	ldr r0, [sp, #0x28]
	ldr r1, =VSConnectionMenu__Main_StopMain
	bl SetTaskMainEvent
	ldr r0, [sp, #0x2c]
	ldr r2, [sp, #0x2c]
	ldr r0, [r0, #0x60]
	add r2, #0x60
	ldr r1, =VSConnectionMenu__TweenCallback_RoomsClosed
	str r2, [sp, #0x2c]
	bl SetTweenTaskCallback
_0216AE4C:
	ldr r0, [sp, #0x24]
	cmp r0, #3
	bhi _0216AEB0
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0216AE5E:
	.hword _0216AE66 - _0216AE5E - 2
	.hword _0216AE86 - _0216AE5E - 2
	.hword _0216AE9C - _0216AE5E - 2
	.hword _0216AEA8 - _0216AE5E - 2
_0216AE66:
	ldr r2, =gameState
	mov r1, #1
	mov r0, #4
	str r1, [r2, #0x14]
	tst r0, r6
	bne _0216AE78
	mov r0, #0
	str r0, [r2, #0x20]
	b _0216AE7A
_0216AE78:
	str r1, [r2, #0x20]
_0216AE7A:
	ldr r0, [sp, #0x30]
	mov r1, #6
	ldr r0, [r0, #0]
	add sp, #0x34
	str r1, [r0, #0xc]
	pop {r4, r5, r6, r7, pc}
_0216AE86:
	ldr r0, [sp, #0x30]
	mov r1, #7
	ldr r0, [r0, #0]
	str r1, [r0, #0xc]
	mov r0, #2
	tst r0, r6
	bne _0216AEB0
	bl VSRoomManager__Func_206150C
	add sp, #0x34
	pop {r4, r5, r6, r7, pc}
_0216AE9C:
	ldr r0, [sp, #0x30]
	mov r1, #8
	ldr r0, [r0, #0]
	add sp, #0x34
	str r1, [r0, #0xc]
	pop {r4, r5, r6, r7, pc}
_0216AEA8:
	ldr r0, [sp, #0x30]
	mov r1, #9
	ldr r0, [r0, #0]
	str r1, [r0, #0xc]
_0216AEB0:
	add sp, #0x34
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The back button of the waiting screens. Local and online versus.
NONMATCH_FUNC void VSConnectionMenu__TouchCallback_Back(void *context)
{
#ifdef NON_MATCHING
    u16 flags = (u16)(u32)context;

    if ((flags & VSCONNECTION_HOST_ROOM) != 0 && (flags & 1) == 0 && (flags & 2) != 0)
        VSRoomManager__Func_2061808();

    PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);
    VSConnectionMenu__Close(CLOSE_CANCELED);
#else
    // clang-format off
	push {r3, lr}
	lsl r0, r0, #0x10
	lsr r1, r0, #0x10
	mov r0, #2
	lsl r0, r0, #0xe
	tst r0, r1
	beq _0216AEFA
	mov r0, #1
	tst r0, r1
	bne _0216AEFA
	mov r0, #2
	tst r0, r1
	beq _0216AEFA
	bl VSRoomManager__Func_2061808
_0216AEFA:
	mov r0, #1
	bl PlaySysMenuNavSfx
	mov r0, #1
	bl VSConnectionMenu__Close
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The back button does nothing. Local and online versus.
NONMATCH_FUNC void VSConnectionMenu__TouchCallback_None(void *context)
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
// Once the last row has come in, reads the rooms. Local versus.
NONMATCH_FUNC void VSConnectionMenu__TweenCallback_RoomsOpened(TweenTaskEvent event, TweenTask *tween, void *arg)
{
#ifdef NON_MATCHING
    if (event == 3) //? the tween has finished
    {
        VSMenu__SetTouchCallback((TouchAreaCallback)VSConnectionMenu__TouchCallback_None, NULL);
        SetTaskMainEvent((Task *)arg, VSConnectionMenu__Main_LoadRoomList);
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r2
	cmp r0, #3
	bne _0216AF24
	ldr r0, =VSConnectionMenu__TouchCallback_None
	mov r1, #0
	bl VSMenu__SetTouchCallback
	ldr r1, =VSConnectionMenu__Main_LoadRoomList
	mov r0, r4
	bl SetTaskMainEvent
_0216AF24:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// A row of the list was touched: a second touch on the chosen room joins it. Local versus.
NONMATCH_FUNC void VSConnectionMenu__TouchAreaCallback_Room(TouchAreaResponse *response, TouchArea *area, void *userData)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWork(VSConnectionMenu__Singleton, VSConnectionMenuWork);
    VSConnectionRoomList *list = &work->list;
    u16 id;

    switch (response->flags)
    {
        case TOUCHAREA_RESPONSE_40000:
            id = (s32)((u8 *)userData - (u8 *)list->rooms) / (s32)sizeof(VSConnectionRoom);
            if (list->rooms[id].exists == TRUE && list->selected == id)
            {
                PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
                VSMenu__Func_21667F0(list->rooms[list->selected].battleMode == VSROOMMANAGER_MATCH_RACE ? TITLE_RACE : TITLE_RING_BATTLE);
                VSMenu__SetTouchCallback(NULL, NULL);
                SetTaskMainEvent(VSConnectionMenu__Singleton, VSConnectionMenu__Main_CloseRoomList);
            }
            break;

        case TOUCHAREA_RESPONSE_ENTERED_AREA_ALT:
            id = (s32)((u8 *)userData - (u8 *)list->rooms) / (s32)sizeof(VSConnectionRoom);
            if (list->rooms[id].exists == TRUE && list->selected != id)
            {
                PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
                list->selected = id;
            }
            break;
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	ldr r0, =VSConnectionMenu__Singleton
	mov r5, r2
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r6, r0
	mov r0, #1
	mov r4, r6
	ldr r1, [r7, #0]
	lsl r0, r0, #0x12
	add r4, #0x40
	cmp r1, r0
	beq _0216AF56
	lsl r0, r0, #4
	cmp r1, r0
	beq _0216AFAE
	pop {r3, r4, r5, r6, r7, pc}
_0216AF56:
	sub r0, r5, r4
	mov r1, #0x64
	bl _s32_div_f
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	mov r1, #0x64
	mul r1, r0
	add r1, r6, r1
	ldr r1, [r1, #0x40]
	cmp r1, #1
	bne _0216AFD8
	ldr r1, =0x00000708
	ldrh r1, [r4, r1]
	cmp r1, r0
	bne _0216AFD8
	mov r0, #0
	bl PlaySysMenuNavSfx
	ldr r0, =0x00000708
	ldrh r1, [r4, r0]
	mov r0, #0x64
	mul r0, r1
	add r0, r4, r0
	ldr r0, [r0, #8]
	cmp r0, #0
	bne _0216AF94
	mov r0, #0x11
	bl VSMenu__Func_21667F0
	b _0216AF9A
_0216AF94:
	mov r0, #0x12
	bl VSMenu__Func_21667F0
_0216AF9A:
	mov r0, #0
	mov r1, r0
	bl VSMenu__SetTouchCallback
	ldr r0, =VSConnectionMenu__Singleton
	ldr r1, =VSConnectionMenu__Main_CloseRoomList
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	pop {r3, r4, r5, r6, r7, pc}
_0216AFAE:
	sub r0, r5, r4
	mov r1, #0x64
	bl _s32_div_f
	lsl r0, r0, #0x10
	lsr r5, r0, #0x10
	mov r0, #0x64
	mul r0, r5
	add r0, r6, r0
	ldr r0, [r0, #0x40]
	cmp r0, #1
	bne _0216AFD8
	ldr r0, =0x00000708
	ldrh r0, [r4, r0]
	cmp r0, r5
	beq _0216AFD8
	mov r0, #2
	bl PlaySysMenuNavSfx
	ldr r0, =0x00000708
	strh r5, [r4, r0]
_0216AFD8:
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The first row's tween is gone: the screen can be let go. Local versus.
NONMATCH_FUNC void VSConnectionMenu__TweenCallback_RoomsClosed(TweenTaskEvent event, TweenTask *tween, void *arg)
{
#ifdef NON_MATCHING
    if (event == 5) //? the tween is being destroyed
        SetTaskMainEvent(VSConnectionMenu__Singleton, VSConnectionMenu__Main_AwaitClose);

    TweenTaskCallback_ClearTaskPtr(event, tween, arg);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r5, r0
	mov r4, r1
	mov r6, r2
	cmp r5, #5
	bne _0216AFFE
	ldr r0, =VSConnectionMenu__Singleton
	ldr r1, =VSConnectionMenu__Main_AwaitClose
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
_0216AFFE:
	mov r0, r5
	mov r1, r4
	mov r2, r6
	bl TweenTaskCallback_ClearTaskPtr
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Once the plates are gone, ends the screen's tasks and gives the result. Local and online versus.
NONMATCH_FUNC void VSConnectionMenu__Main_AwaitClose(void)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWorkCurrent(VSConnectionMenuWork);
    VSConnectionRoom *room;

    if (!VSState__NotLoaded())
    {
        VSState__ProcessAnimations();
        VSState__Draw();
        return;
    }

    for (room = work->list.rooms; room != &work->list.rooms[ROOM_COUNT]; room++)
    {
        if (room->tween != NULL)
        {
            DestroyTask(room->tween);
            room->tween = NULL;
        }
    }

    VSConnectionMenuText__Release(&work->text);
    DestroyTask(work->drawTask);

    switch (work->menu->result)
    {
        case STATE_CLOSING_MATCHED:
            work->menu->result = VSCONNECTION_RESULT_MATCHED;
            break;

        case STATE_CLOSING_CANCELED:
            switch (VSRoomManager__GetStatus())
            {
                case VSROOMMANAGER_STATUS_17:
                case VSROOMMANAGER_STATUS_22:
                    work->menu->result = VSCONNECTION_RESULT_CANCELED;
                    break;

                case VSROOMMANAGER_STATUS_18:
                case VSROOMMANAGER_STATUS_21:
                    SetCurrentTaskMainEvent(VSConnectionMenu__Main_AwaitDisconnect);
                    return;

                case VSROOMMANAGER_STATUS_0:
                    work->menu->result = VSCONNECTION_RESULT_NETWORK_ERROR;
                    break;

                case VSROOMMANAGER_STATUS_25:
                    work->menu->result = VSCONNECTION_RESULT_SAVE_ERROR;
                    break;
            }
            break;

        case STATE_CLOSING_NETWORK_ERROR:
            work->menu->result = VSCONNECTION_RESULT_NETWORK_ERROR;
            break;

        case STATE_CLOSING_SAVE_ERROR:
            work->menu->result = VSCONNECTION_RESULT_SAVE_ERROR;
            break;
    }

    DestroyCurrentTask();
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	bl GetCurrentTaskWork_
	mov r6, r0
	bl VSState__NotLoaded
	cmp r0, #0
	beq _0216B0E0
	mov r4, r6
	mov r0, #0x32
	add r4, #0x40
	lsl r0, r0, #4
	beq _0216B044
	mov r7, #0
	add r5, r4, r0
_0216B032:
	ldr r0, [r4, #0x60]
	cmp r0, #0
	beq _0216B03E
	bl DestroyTask
	str r7, [r4, #0x60]
_0216B03E:
	add r4, #0x64
	cmp r4, r5
	bne _0216B032
_0216B044:
	mov r0, r6
	add r0, #8
	bl VSConnectionMenuText__Release
	ldr r0, [r6, #4]
	bl DestroyTask
	ldr r0, [r6, #0]
	ldr r1, [r0, #0xc]
	cmp r1, #9
	bhi _0216B0DA
	add r1, r1, r1
	add r1, pc
	ldrh r1, [r1, #6]
	lsl r1, r1, #0x10
	asr r1, r1, #0x10
	add pc, r1
_0216B066:
	.hword _0216B0DA - _0216B066 - 2
	.hword _0216B0DA - _0216B066 - 2
	.hword _0216B0DA - _0216B066 - 2
	.hword _0216B0DA - _0216B066 - 2
	.hword _0216B0DA - _0216B066 - 2
	.hword _0216B0DA - _0216B066 - 2
	.hword _0216B07A - _0216B066 - 2
	.hword _0216B080 - _0216B066 - 2
	.hword _0216B0D0 - _0216B066 - 2
	.hword _0216B0D6 - _0216B066 - 2
_0216B07A:
	mov r1, #1
	str r1, [r0, #0xc]
	b _0216B0DA
_0216B080:
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bgt _0216B08C
	beq _0216B0C0
	b _0216B0DA
_0216B08C:
	sub r0, #0x11
	cmp r0, #8
	bhi _0216B0DA
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0216B09E:
	.hword _0216B0B0 - _0216B09E - 2
	.hword _0216B0B8 - _0216B09E - 2
	.hword _0216B0DA - _0216B09E - 2
	.hword _0216B0DA - _0216B09E - 2
	.hword _0216B0B8 - _0216B09E - 2
	.hword _0216B0B0 - _0216B09E - 2
	.hword _0216B0DA - _0216B09E - 2
	.hword _0216B0DA - _0216B09E - 2
	.hword _0216B0C8 - _0216B09E - 2
_0216B0B0:
	ldr r0, [r6, #0]
	mov r1, #2
	str r1, [r0, #0xc]
	b _0216B0DA
_0216B0B8:
	ldr r0, =VSConnectionMenu__Main_AwaitDisconnect
	bl SetCurrentTaskMainEvent
	pop {r3, r4, r5, r6, r7, pc}
_0216B0C0:
	ldr r0, [r6, #0]
	mov r1, #3
	str r1, [r0, #0xc]
	b _0216B0DA
_0216B0C8:
	ldr r0, [r6, #0]
	mov r1, #4
	str r1, [r0, #0xc]
	b _0216B0DA
_0216B0D0:
	mov r1, #3
	str r1, [r0, #0xc]
	b _0216B0DA
_0216B0D6:
	mov r1, #4
	str r1, [r0, #0xc]
_0216B0DA:
	bl DestroyCurrentTask
	pop {r3, r4, r5, r6, r7, pc}
_0216B0E0:
	bl VSState__ProcessAnimations
	bl VSState__Draw
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the room manager to disconnect before the screen ends. Local and online versus.
NONMATCH_FUNC void VSConnectionMenu__Main_AwaitDisconnect(void)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWorkCurrent(VSConnectionMenuWork);

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_22:
            work->menu->result = VSCONNECTION_RESULT_CANCELED;
            DestroyCurrentTask();
            break;

        case VSROOMMANAGER_STATUS_0:
            VSConnectionMenu__Close(CLOSE_NETWORK_ERROR);
            break;

        case VSROOMMANAGER_STATUS_25:
            VSConnectionMenu__Close(CLOSE_SAVE_ERROR);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bgt _0216B104
	beq _0216B124
	pop {r4, pc}
_0216B104:
	cmp r0, #0x19
	bgt _0216B132
	cmp r0, #0x15
	blt _0216B132
	beq _0216B132
	cmp r0, #0x16
	beq _0216B118
	cmp r0, #0x19
	beq _0216B12C
	pop {r4, pc}
_0216B118:
	ldr r0, [r4, #0]
	mov r1, #2
	str r1, [r0, #0xc]
	bl DestroyCurrentTask
	pop {r4, pc}
_0216B124:
	mov r0, #2
	bl VSConnectionMenu__Close
	pop {r4, pc}
_0216B12C:
	mov r0, #3
	bl VSConnectionMenu__Close
_0216B132:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Shows the plates while another task, or a callback, decides what comes next. Local and online versus.
NONMATCH_FUNC void VSConnectionMenu__Main_Idle(void)
{
#ifdef NON_MATCHING
    TaskGetWorkCurrent(VSConnectionMenuWork);

    VSState__ProcessAnimations();
    VSState__Draw();
#else
    // clang-format off
	push {r3, lr}
	bl GetCurrentTaskWork_
	bl VSState__ProcessAnimations
	bl VSState__Draw
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The host of a wireless room waits for another player. Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_AwaitPlayer(void)
{
#ifdef NON_MATCHING
    char16 *name;

    TaskGetWorkCurrent(VSConnectionMenuWork);

    VSState__ProcessAnimations();
    VSState__Draw();

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            VSConnectionMenu__Close(CLOSE_NETWORK_ERROR);
            return;

        case VSROOMMANAGER_STATUS_25:
            VSConnectionMenu__Close(CLOSE_SAVE_ERROR);
            return;

        case VSROOMMANAGER_STATUS_2:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
            VSState__SetPlayerStatus(1, VSSTATE_STATUS_TEXT_1, 0);
            name = VSRoomManager__GetOpponentName();
            VSState__SetPlayerInfoEx(1, name, VSRoomManager__GetOpponentNameLength(), 0);
            VSMenu__SetTouchCallback((TouchAreaCallback)VSConnectionMenu__TouchCallback_None, NULL);
            OpenAcceptButtons();
            SetCurrentTaskMainEvent(VSConnectionMenu__Main_AskAccept);
            return;
    }

    if ((padInput.btnPress & PAD_BUTTON_B) != 0)
    {
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);
        VSConnectionMenu__Close(CLOSE_CANCELED);
    }
#else
    // clang-format off
	push {r4, lr}
	sub sp, #8
	bl GetCurrentTaskWork_
	bl VSState__ProcessAnimations
	bl VSState__Draw
	bl VSRoomManager__GetStatus
	cmp r0, #2
	bgt _0216B16C
	cmp r0, #0
	blt _0216B186
	beq _0216B172
	cmp r0, #1
	beq _0216B186
	cmp r0, #2
	beq _0216B194
	b _0216B186
_0216B16C:
	cmp r0, #0x19
	beq _0216B17C
	b _0216B186
_0216B172:
	mov r0, #2
	bl VSConnectionMenu__Close
	add sp, #8
	pop {r4, pc}
_0216B17C:
	mov r0, #3
	bl VSConnectionMenu__Close
	add sp, #8
	pop {r4, pc}
_0216B186:
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #2
	tst r0, r1
	bne _0216B1E0
	add sp, #8
	pop {r4, pc}
_0216B194:
	mov r0, #2
	bl PlaySysMenuNavSfx
	mov r0, #1
	mov r1, #2
	mov r2, #0
	bl VSState__SetPlayerStatus
	bl VSRoomManager__GetOpponentName
	mov r4, r0
	bl VSRoomManager__GetOpponentNameLength
	mov r2, r0
	mov r0, #1
	mov r1, r4
	mov r3, #0
	bl VSState__SetPlayerInfoEx
	ldr r0, =VSConnectionMenu__TouchCallback_None
	mov r1, #0
	bl VSMenu__SetTouchCallback
	bl VSMenu__GetYesNoButton
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #0xb
	bl ConfirmButtons__Open
	ldr r0, =VSConnectionMenu__Main_AskAccept
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r4, pc}
_0216B1E0:
	mov r0, #1
	bl PlaySysMenuNavSfx
	mov r0, #1
	bl VSConnectionMenu__Close
	add sp, #8
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The host takes the player who asked to join, or not. Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_AskAccept(void)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWorkCurrent(VSConnectionMenuWork);
    u32 flags                  = work->menu->flags;

    VSState__ProcessAnimations();
    VSState__Draw();

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            VSConnectionMenu__Close(CLOSE_NETWORK_ERROR);
            return;

        case VSROOMMANAGER_STATUS_25:
            VSConnectionMenu__Close(CLOSE_SAVE_ERROR);
            return;

        case VSROOMMANAGER_STATUS_1: // the player left
            break;

        default:
            if (ProcessAcceptButtons())
            {
                VSRoomManager__Func_2060E78();
                SetCurrentTaskMainEvent(VSConnectionMenu__Main_AwaitAccept);
                return;
            }

            if (VSRoomManager__Func_2061C20())
            {
                VSMenu__SetTouchCallback(NULL, NULL);
                return;
            }

            if (!CheckBack())
            {
                VSMenu__SetTouchCallback((TouchAreaCallback)VSConnectionMenu__TouchCallback_None, NULL);
                return;
            }

            VSRoomManager__Func_2060ECC();
            break;
    }

    PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);
    CloseAcceptButtons();
    VSState__SetPlayerStatus(1, VSSTATE_STATUS_TEXT_0, 0);
    VSState__DrawPlayerInfo(1, NULL, 0);
    VSMenu__SetTouchCallback((TouchAreaCallback)VSConnectionMenu__TouchCallback_Back, (void *)flags);
    SetCurrentTaskMainEvent(VSConnectionMenu__Main_AwaitPlayer);
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	ldr r0, [r0, #0]
	ldrh r4, [r0, #0x10]
	bl VSState__ProcessAnimations
	bl VSState__Draw
	bl VSRoomManager__GetStatus
	cmp r0, #2
	bgt _0216B224
	cmp r0, #0
	blt _0216B23A
	beq _0216B22A
	cmp r0, #1
	beq _0216B29E
	cmp r0, #2
	b _0216B23A
_0216B224:
	cmp r0, #0x19
	beq _0216B232
	b _0216B23A
_0216B22A:
	mov r0, #2
	bl VSConnectionMenu__Close
	pop {r4, pc}
_0216B232:
	mov r0, #3
	bl VSConnectionMenu__Close
	pop {r4, pc}
_0216B23A:
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216B25A
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	beq _0216B292
_0216B25A:
	bl VSRoomManager__Func_2061C20
	cmp r0, #0
	bne _0216B288
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #2
	tst r0, r1
	bne _0216B278
	bl VSMenu__GetUnknownTouchResponseFlags
	mov r1, #1
	lsl r1, r1, #0x12
	tst r0, r1
	beq _0216B27E
_0216B278:
	bl VSRoomManager__Func_2060ECC
	b _0216B29E
_0216B27E:
	ldr r0, =VSConnectionMenu__TouchCallback_None
	mov r1, #0
	bl VSMenu__SetTouchCallback
	pop {r4, pc}
_0216B288:
	mov r0, #0
	mov r1, r0
	bl VSMenu__SetTouchCallback
	pop {r4, pc}
_0216B292:
	bl VSRoomManager__Func_2060E78
	ldr r0, =VSConnectionMenu__Main_AwaitAccept
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216B29E:
	mov r0, #1
	bl PlaySysMenuNavSfx
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Close
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	bne _0216B2CC
_0216B2B8:
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216B2B8
_0216B2CC:
	mov r0, #1
	mov r1, r0
	mov r2, #0
	bl VSState__SetPlayerStatus
	mov r1, #0
	mov r0, #1
	mov r2, r1
	bl VSState__DrawPlayerInfo
	ldr r0, =VSConnectionMenu__TouchCallback_Back
	mov r1, r4
	bl VSMenu__SetTouchCallback
	ldr r0, =VSConnectionMenu__Main_AwaitPlayer
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The host has taken the player: waits for the two consoles to be joined. Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_AwaitAccept(void)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWorkCurrent(VSConnectionMenuWork);
    u32 flags                  = work->menu->flags;

    VSState__ProcessAnimations();
    VSState__Draw();
    DrawPlayers(work);

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            VSConnectionMenu__Close(CLOSE_NETWORK_ERROR);
            return;

        case VSROOMMANAGER_STATUS_25:
            VSConnectionMenu__Close(CLOSE_SAVE_ERROR);
            return;

        case VSROOMMANAGER_STATUS_12:
            VSState__SetPlayerStatus(0, VSSTATE_STATUS_HIDDEN, 0);
            VSState__SetPlayerStatus(1, VSSTATE_STATUS_HIDDEN, 0);
            SetCurrentTaskMainEvent(VSConnectionMenu__Main_FadeOutHost);
            VSMenu__SetTouchCallback(NULL, NULL);
            StartFadeOut();
            return;

        case VSROOMMANAGER_STATUS_1:
        case VSROOMMANAGER_STATUS_2:
            break;

        default:
            if (VSRoomManager__Func_2061C20())
            {
                VSMenu__SetTouchCallback(NULL, NULL);
                return;
            }

            if (!CheckBack())
            {
                VSMenu__SetTouchCallback((TouchAreaCallback)VSConnectionMenu__TouchCallback_None, NULL);
                return;
            }
            break;
    }

    PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);
    VSRoomManager__Func_2060ECC();
    VSState__SetPlayerStatus(1, VSSTATE_STATUS_TEXT_0, 0);
    VSState__DrawPlayerInfo(1, NULL, 0);
    VSMenu__SetTouchCallback((TouchAreaCallback)VSConnectionMenu__TouchCallback_Back, (void *)flags);
    SetCurrentTaskMainEvent(VSConnectionMenu__Main_AwaitPlayer);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0]
	ldrh r5, [r0, #0x10]
	bl VSState__ProcessAnimations
	bl VSState__Draw
	mov r6, #0x75
	lsl r6, r6, #4
	mov r1, #0
	add r0, r4, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r4, r6
	bl AnimatorSprite__DrawFrame
	mov r0, r6
	add r0, #0x64
	add r4, r4, r0
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x2c
	strh r0, [r4, #8]
	mov r0, #0x61
	strh r0, [r4, #0xa]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	mov r0, #0xd4
	strh r0, [r4, #8]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	bl VSRoomManager__GetStatus
	cmp r0, #0xc
	bgt _0216B376
	bge _0216B3BE
	cmp r0, #3
	bhi _0216B38C
	add r1, r0, r0
	add r1, pc
	ldrh r1, [r1, #6]
	lsl r1, r1, #0x10
	asr r1, r1, #0x10
	add pc, r1
_0216B36E:
	.hword _0216B37C - _0216B36E - 2
	.hword _0216B3F2 - _0216B36E - 2
	.hword _0216B3F2 - _0216B36E - 2
	.hword _0216B38C - _0216B36E - 2
_0216B376:
	cmp r0, #0x19
	beq _0216B384
	b _0216B38C
_0216B37C:
	mov r0, #2
	bl VSConnectionMenu__Close
	pop {r4, r5, r6, pc}
_0216B384:
	mov r0, #3
	bl VSConnectionMenu__Close
	pop {r4, r5, r6, pc}
_0216B38C:
	bl VSRoomManager__Func_2061C20
	cmp r0, #0
	bne _0216B3B4
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #2
	tst r0, r1
	bne _0216B3F2
	bl VSMenu__GetUnknownTouchResponseFlags
	mov r1, #1
	lsl r1, r1, #0x12
	tst r0, r1
	bne _0216B3F2
	ldr r0, =VSConnectionMenu__TouchCallback_None
	mov r1, #0
	bl VSMenu__SetTouchCallback
	pop {r4, r5, r6, pc}
_0216B3B4:
	mov r0, #0
	mov r1, r0
	bl VSMenu__SetTouchCallback
	pop {r4, r5, r6, pc}
_0216B3BE:
	mov r0, #0
	mov r1, r0
	mov r2, r0
	bl VSState__SetPlayerStatus
	mov r1, #0
	mov r0, #1
	mov r2, r1
	bl VSState__SetPlayerStatus
	ldr r0, =VSConnectionMenu__Main_FadeOutHost
	bl SetCurrentTaskMainEvent
	mov r0, #0
	mov r1, r0
	bl VSMenu__SetTouchCallback
	mov r1, #1
	mov r0, #5
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	mov r0, #0xc
	bl FadeSysTrack
	pop {r4, r5, r6, pc}
_0216B3F2:
	mov r0, #1
	bl PlaySysMenuNavSfx
	bl VSRoomManager__Func_2060ECC
	mov r0, #1
	mov r1, r0
	mov r2, #0
	bl VSState__SetPlayerStatus
	mov r1, #0
	mov r0, #1
	mov r2, r1
	bl VSState__DrawPlayerInfo
	ldr r0, =VSConnectionMenu__TouchCallback_Back
	mov r1, r5
	bl VSMenu__SetTouchCallback
	ldr r0, =VSConnectionMenu__Main_AwaitPlayer
	bl SetCurrentTaskMainEvent
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The host leaves for the lobby once the screen is black. Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_FadeOutHost(void)
{
#ifdef NON_MATCHING
    TaskGetWorkCurrent(VSConnectionMenuWork);

    VSState__ProcessAnimations();
    VSState__Draw();

    if (IsDrawFadeTaskFinished())
    {
        DestroyDrawFadeTask();
        VSConnectionMenu__Close(CLOSE_MATCHED);
    }
#else
    // clang-format off
	push {r3, lr}
	bl GetCurrentTaskWork_
	bl VSState__ProcessAnimations
	bl VSState__Draw
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _0216B454
	bl DestroyDrawFadeTask
	mov r0, #0
	bl VSConnectionMenu__Close
_0216B454:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the sub screen and the sprites of the list of rooms. Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_InitRoomList(void)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWorkCurrent(VSConnectionMenuWork);
    VSConnectionRoomList *list = &work->list;
    void *file;
    u32 i;

    MI_CpuClear16(list, sizeof(*list));

    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3800, GX_BG_CHARBASE_0x04000);
    renderCoreGFXControlB.bgPosition[BACKGROUND_1].x = renderCoreGFXControlB.bgPosition[BACKGROUND_1].y = 0;
    GXS_SetVisiblePlane(GXS_GetVisiblePlane() & ~GX_PLANEMASK_BG2);

    file = work->menu->sprJoin;

#define INIT_SPRITE(slot, anim, flags, row, priority, order)                                                                                                        \
    SpriteUnknown__InitAnimator(&list->sprites[slot], file, anim, flags, TRUE, SpriteUnknown__GetSpriteSizeFromAnim(file, TRUE, anim), row, priority, order);       \
    AnimatorSprite__ProcessAnimation(&list->sprites[slot], NULL, NULL)

    INIT_SPRITE(SPRITE_ROW, ANIM_ROW, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, 1, 3, 0x1F);
    INIT_SPRITE(SPRITE_ROW_ROOM, ANIM_ROW_ROOM, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, 2, 3, 0x1F);
    INIT_SPRITE(SPRITE_FRAME, ANIM_FRAME, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, 3, 3, 0x1F);
    INIT_SPRITE(SPRITE_RACE, ANIM_RACE, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING | ANIMATOR_FLAG_DISABLE_DRAW, 8, 2, 0x1E);
    INIT_SPRITE(SPRITE_RING, ANIM_RING, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, 9, 2, 0x1E);

    SpriteUnknown__InitAnimator(&list->sprites[SPRITE_CURSOR], file, ANIM_CURSOR, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, TRUE,
                                SpriteUnknown__GetSpriteSizeFromAnim(file, TRUE, ANIM_CURSOR), 4, 2, 0);
    list->sprites[SPRITE_CURSOR].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    AnimatorSprite__ProcessAnimation(&list->sprites[SPRITE_CURSOR], NULL, NULL);

    StageClear__LoadFiles(work->menu->antenna, &file, 0, NULL);

    for (i = 0; i < ANTENNA_LEVELS; i++)
    {
        INIT_SPRITE(SPRITE_ANTENNA + i, (u16)(i + 1), ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, 0xA, 2, 0x1E);
    }

#undef INIT_SPRITE

    VSConnectionMenuText__Setup(&work->text, 0, TRUE, TEXT_BG, TEXT_ROW, TEXT_VRAM, TEXT_LEFT, TEXT_TOP, TEXT_RIGHT, TEXT_BOTTOM,
                                (FontFile *)VSMenu__GetFontWindow());
    SetCurrentTaskMainEvent(VSConnectionMenu__Main_OpenRoomList);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x28
	bl GetCurrentTaskWork_
	mov r4, r0
	add r4, #0x40
	str r0, [sp, #0x1c]
	ldr r2, =0x0000070C
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	ldr r1, =0x0400100C
	mov r0, #0x43
	ldrh r2, [r1, #0]
	and r2, r0
	ldr r0, =0x00000704
	orr r0, r2
	strh r0, [r1]
	ldr r0, =renderCoreGFXControlB
	mov r2, #0
	strh r2, [r0, #6]
	ldrh r3, [r0, #6]
	sub r1, #0xc
	strh r3, [r0, #4]
	ldr r3, [r1, #0]
	mov r0, #0x1f
	lsl r0, r0, #8
	and r0, r3
	ldr r5, [r1, #0]
	ldr r3, =0xFFFFE0FF
	lsr r0, r0, #8
	and r5, r3
	mov r3, #4
	bic r0, r3
	lsl r0, r0, #8
	orr r0, r5
	str r0, [r1]
	ldr r0, [sp, #0x1c]
	mov r5, #0x32
	ldr r0, [r0, #0]
	mov r1, #1
	ldr r0, [r0, #0]
	lsl r5, r5, #4
	str r0, [sp, #0x24]
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r1, #1
	str r1, [sp]
	str r0, [sp, #4]
	str r1, [sp, #8]
	mov r0, #3
	str r0, [sp, #0xc]
	mov r0, #0x1f
	str r0, [sp, #0x10]
	ldr r1, [sp, #0x24]
	ldr r3, =0x00000804
	add r0, r4, r5
	mov r2, #0
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r1, #1
	ldr r0, [sp, #0x24]
	mov r2, r1
	add r5, #0x64
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r2, #1
	str r2, [sp]
	str r0, [sp, #4]
	mov r0, #2
	str r0, [sp, #8]
	mov r0, #3
	str r0, [sp, #0xc]
	mov r0, #0x1f
	str r0, [sp, #0x10]
	ldr r1, [sp, #0x24]
	ldr r3, =0x00000804
	add r0, r4, r5
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r5, #0xfa
	ldr r0, [sp, #0x24]
	mov r1, #1
	mov r2, #2
	lsl r5, r5, #2
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r1, #1
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #3
	str r0, [sp, #8]
	str r0, [sp, #0xc]
	mov r0, #0x1f
	str r0, [sp, #0x10]
	ldr r1, [sp, #0x24]
	ldr r3, =0x00000804
	add r0, r4, r5
	mov r2, #2
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0x24]
	mov r1, #1
	mov r2, #4
	add r5, #0x64
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r1, #1
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #8
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r0, #0x1e
	str r0, [sp, #0x10]
	ldr r1, [sp, #0x24]
	ldr r3, =0x00000805
	add r0, r4, r5
	mov r2, #4
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r5, #0x4b
	ldr r0, [sp, #0x24]
	mov r1, #1
	mov r2, #5
	lsl r5, r5, #4
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r1, #1
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #9
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r0, #0x1e
	str r0, [sp, #0x10]
	ldr r1, [sp, #0x24]
	ldr r3, =0x00000804
	add r0, r4, r5
	mov r2, #5
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, =0x000006A4
	mov r1, #1
	add r5, r4, r0
	ldr r0, [sp, #0x24]
	mov r2, #3
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r1, #1
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #4
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r0, #0
	str r0, [sp, #0x10]
	ldr r1, [sp, #0x24]
	ldr r3, =0x00000804
	mov r0, r5
	mov r2, #3
	bl SpriteUnknown__InitAnimator
	ldr r1, [r5, #0x3c]
	mov r0, #1
	orr r0, r1
	mov r1, #0
	str r0, [r5, #0x3c]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0x1c]
	mov r2, #0
	ldr r0, [r0, #0]
	add r1, sp, #0x24
	ldr r0, [r0, #8]
	mov r3, r2
	bl StageClear__LoadFiles
	ldr r0, =0x0000044C
	mov r5, #0
	add r0, r4, r0
	mov r6, r5
	str r0, [sp, #0x20]
_0216B604:
	add r0, r5, #1
	lsl r0, r0, #0x10
	lsr r7, r0, #0x10
	mov r4, r6
	ldr r0, [sp, #0x24]
	mov r1, #1
	mov r2, r7
	add r4, #0xc8
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r1, #1
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #0xa
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r0, #0x1e
	str r0, [sp, #0x10]
	ldr r0, [sp, #0x20]
	ldr r1, [sp, #0x24]
	ldr r3, =0x00000804
	add r0, r0, r4
	mov r2, r7
	bl SpriteUnknown__InitAnimator
	ldr r0, [sp, #0x20]
	mov r1, #0
	add r0, r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r5, r5, #1
	add r6, #0x64
	cmp r5, #4
	blo _0216B604
	bl VSMenu__GetFontWindow
	mov r1, #0
	str r1, [sp]
	mov r2, #1
	str r2, [sp, #4]
	mov r3, #2
	str r3, [sp, #8]
	str r3, [sp, #0xc]
	mov r4, #0x1e
	str r4, [sp, #0x10]
	mov r4, #0x17
	str r4, [sp, #0x14]
	str r0, [sp, #0x18]
	ldr r0, [sp, #0x1c]
	add r0, #8
	str r0, [sp, #0x1c]
	bl VSConnectionMenuText__Setup
	ldr r0, =VSConnectionMenu__Main_OpenRoomList
	bl SetCurrentTaskMainEvent
	add sp, #0x28
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Makes the rows of the list touchable and brings them in. Local versus.
//? The checker says "differs": TouchField__InitAreaShape copies 16 bytes of the rect and only 8 are set, in the
// original too; the other 8 are whatever is on the stack, and nothing reads them.
NONMATCH_FUNC void VSConnectionMenu__Main_OpenRoomList(void)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWorkCurrent(VSConnectionMenuWork);
    VSConnectionRoomList *list = &work->list;
    VSConnectionRoom *room;
    TouchField *field;
    HitboxRect hitbox = VSConnectionMenu__RowHitbox;
    s32 i;

    VSState__ProcessAnimations();
    VSState__Draw();

    list->count = 0;
    field       = VSMenu__GetUnknownTouchField();

    for (room = list->rooms; room != &list->rooms[ROOM_COUNT]; room++)
    {
        room->unknown4 = 0;
        room->unknown6 = 2;
        room->exists   = FALSE;
        TouchField__InitAreaShape(&room->touchArea, NULL, TouchField__PointInRect, (TouchRectUnknown *)&hitbox, VSConnectionMenu__TouchAreaCallback_Room, room);
        TouchField__AddArea(field, &room->touchArea, 0);
    }

    for (i = 0; i < ROOM_LAST; i++)
    {
        room                            = &list->rooms[i];
        room->touchArea.rect.position.x = ROW_X;
        room->touchArea.rect.position.y = ROW_Y_HIDDEN + i * ROW_HEIGHT;
        OpenRowTween(room, i, (u16)(i * ROW_TWEEN_DELAY), NULL, NULL);
    }

    room                            = &list->rooms[i];
    room->touchArea.rect.position.x = ROW_X;
    room->touchArea.rect.position.y = ROW_Y_HIDDEN + i * ROW_HEIGHT;
    OpenRowTween(room, i, (u16)(i * ROW_TWEEN_DELAY), VSConnectionMenu__TweenCallback_RoomsOpened, GetCurrentTask());

    SetCurrentTaskMainEvent(VSConnectionMenu__Main_AwaitRoomList);
    SetTaskMainEvent(work->drawTask, VSConnectionMenu__Main_DrawRoomList);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x38
	bl GetCurrentTaskWork_
	ldr r1, =VSConnectionMenu__RowHitbox
	str r0, [sp, #0x2c]
	str r0, [sp, #0x28]
	add r0, #0x40
	str r0, [sp, #0x28]
	ldrh r2, [r1, #0]
	add r0, sp, #0x30
	strh r2, [r0]
	ldrh r2, [r1, #2]
	strh r2, [r0, #2]
	ldrh r2, [r1, #4]
	ldrh r1, [r1, #6]
	strh r2, [r0, #4]
	strh r1, [r0, #6]
	bl VSState__ProcessAnimations
	bl VSState__Draw
	ldr r1, =0x0000070A
	ldr r0, [sp, #0x28]
	mov r2, #0
	strh r2, [r0, r1]
	bl VSMenu__GetUnknownTouchField
	mov r7, r0
	mov r0, #0x32
	ldr r5, [sp, #0x28]
	lsl r0, r0, #4
	beq _0216B71C
	mov r1, r0
	mov r0, r5
	mov r4, #0
	add r6, r0, r1
_0216B6EE:
	strh r4, [r5, #4]
	mov r0, #2
	strh r0, [r5, #6]
	ldr r0, =VSConnectionMenu__TouchAreaCallback_Room
	str r4, [r5]
	str r0, [sp]
	mov r0, r5
	ldr r2, =TouchField__PointInRect
	add r0, #0x28
	mov r1, r4
	add r3, sp, #0x30
	str r5, [sp, #4]
	bl TouchField__InitAreaShape
	mov r1, r5
	mov r0, r7
	add r1, #0x28
	mov r2, #0
	bl TouchField__AddArea
	add r5, #0x64
	cmp r5, r6
	bne _0216B6EE
_0216B71C:
	mov r0, #0
	ldr r4, [sp, #0x28]
	str r0, [sp, #0x24]
	mov r6, #0xde
	mov r5, r0
	mov r7, #0x1e
_0216B728:
	mov r1, r4
	mov r3, r4
	add r1, #0x4c
	mov r0, #0x18
	strh r0, [r1]
	add r3, #0x4c
	lsl r0, r5, #0x10
	strh r6, [r3, #2]
	lsr r0, r0, #0x10
	str r0, [sp]
	mov r0, #0x12
	str r0, [sp, #4]
	ldr r0, =TweenValue
	mov r1, #2
	str r0, [sp, #8]
	mov r0, #1
	lsl r0, r0, #0xc
	str r0, [sp, #0xc]
	mov r0, #0
	str r0, [sp, #0x10]
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, #0x61
	str r0, [sp, #0x1c]
	mov r0, #0
	str r0, [sp, #0x20]
	mov r2, r1
	ldrsh r2, [r3, r2]
	add r0, r3, #2
	mov r3, r7
	bl CreateTweenTask
	ldr r0, [sp, #0x24]
	add r4, #0x64
	add r0, r0, #1
	add r6, #0x10
	add r5, r5, #2
	add r7, #0x10
	str r0, [sp, #0x24]
	cmp r0, #7
	blt _0216B728
	mov r2, r0
	mov r1, #0x64
	mul r2, r1
	ldr r0, [sp, #0x28]
	mov r1, #0x18
	add r5, r0, r2
	add r0, r0, r2
	add r0, #0x4c
	strh r1, [r0]
	ldr r0, [sp, #0x24]
	add r5, #0x4c
	lsl r4, r0, #4
	mov r0, r4
	add r0, #0xde
	strh r0, [r5, #2]
	bl GetCurrentTask
	ldr r1, [sp, #0x24]
	add r4, #0x1e
	lsl r1, r1, #0x11
	lsr r1, r1, #0x10
	str r1, [sp]
	mov r1, #0x12
	str r1, [sp, #4]
	ldr r1, =TweenValue
	mov r3, r4
	str r1, [sp, #8]
	mov r1, #1
	lsl r1, r1, #0xc
	str r1, [sp, #0xc]
	ldr r1, =VSConnectionMenu__TweenCallback_RoomsOpened
	str r1, [sp, #0x10]
	str r0, [sp, #0x14]
	mov r1, #0
	str r1, [sp, #0x18]
	mov r0, #0x61
	str r0, [sp, #0x1c]
	str r1, [sp, #0x20]
	mov r1, #2
	ldrsh r2, [r5, r1]
	add r0, r5, #2
	bl CreateTweenTask
	ldr r0, =VSConnectionMenu__Main_AwaitRoomList
	bl SetCurrentTaskMainEvent
	ldr r0, [sp, #0x2c]
	ldr r1, =VSConnectionMenu__Main_DrawRoomList
	ldr r0, [r0, #4]
	bl SetTaskMainEvent
	add sp, #0x38
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The rows are coming in. Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_AwaitRoomList(void)
{
#ifdef NON_MATCHING
    VSState__ProcessAnimations();
    VSState__Draw();
#else
    // clang-format off
	push {r3, lr}
	bl VSState__ProcessAnimations
	bl VSState__Draw
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Reads the rooms that there are and writes their names. Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_LoadRoomList(void)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWorkCurrent(VSConnectionMenuWork);
    VSConnectionRoomList *list = &work->list;
    VSConnectionRoom *room;
    u16 i;
    u16 length;
    s16 y;

    VSState__ProcessAnimations();
    VSState__Draw();

    if (CheckBack())
    {
        LeaveRoomList(list);
        return;
    }

    VSRoomManager__LoadUnknownListEntries();

    for (room = list->rooms; room != &list->rooms[ROOM_COUNT]; room++)
        room->exists = FALSE;

    list->count = VSRoomManager__FindAvailableUnknownListSlot();
    if (list->count != 0)
    {
        if (list->selected >= list->count)
            list->selected = list->count - 1;

        list->sprites[SPRITE_CURSOR].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        list->sprites[SPRITE_RACE].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        list->sprites[SPRITE_RING].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        TileCanvas__Clear(&work->text.canvas);

        for (i = 0; i < list->count; i++)
        {
            room   = &list->rooms[i];
            length = VSRoomManager__GetUnknownOpponentNameLength(i);
            MI_CpuCopy16(VSRoomManager__GetUnknownOpponentName(i), room->name, length * sizeof(char16));
            room->name[length] = 0;
            room->unknown4     = VSRoomManager__Func_2061194();
            room->battleMode   = VSRoomManager__GetUnknownOpponentBattleMode(i);

            y = i * ROW_HEIGHT + TEXT_Y;
            VSConnectionMenuText__Print(&work->text, TEXT_NUMBER_W, TEXT_NUMBER_X, y, 0, FALSE, FONTFILE_ALIGN_DEFAULT, aFormatNumber, i + 1);
            VSConnectionMenuText__Print(&work->text, 0, TEXT_NAME_X, y, 0, FALSE, FONTFILE_ALIGN_DEFAULT, aFormatName, room->name);
            room->exists = TRUE;

            TileCanvas__UploadDirty(&work->text.canvas);
            VSConnectionMenuText__SetVisible(&work->text, TRUE);
            VSMenu__SetNetworkMessageSequence(MESSAGE_ROOMS);
        }
    }
    else
    {
        VSConnectionMenuText__SetVisible(&work->text, FALSE);
        list->sprites[SPRITE_CURSOR].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        list->selected = 0;
        VSMenu__SetNetworkMessageSequence(MESSAGE_NO_ROOMS);
    }

    work->refreshTimer = 0;
    SetCurrentTaskMainEvent(VSConnectionMenu__Main_ChooseRoom);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x28
	bl GetCurrentTaskWork_
	mov r5, r0
	str r0, [sp, #0x14]
	add r5, #0x40
	bl VSState__ProcessAnimations
	bl VSState__Draw
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #2
	tst r0, r1
	bne _0216B83C
	bl VSMenu__GetUnknownTouchResponseFlags
	mov r1, #1
	lsl r1, r1, #0x12
	tst r0, r1
	beq _0216B83E
_0216B83C:
	b _0216B98C
_0216B83E:
	bl VSRoomManager__LoadUnknownListEntries
	mov r0, #0x32
	mov r2, r5
	lsl r0, r0, #4
	beq _0216B856
	mov r1, #0
	add r0, r5, r0
_0216B84E:
	str r1, [r2]
	add r2, #0x64
	cmp r2, r0
	bne _0216B84E
_0216B856:
	bl VSRoomManager__FindAvailableUnknownListSlot
	ldr r1, =0x0000070A
	strh r0, [r5, r1]
	ldrh r2, [r5, r1]
	cmp r2, #0
	beq _0216B958
	sub r0, r1, #2
	ldrh r0, [r5, r0]
	cmp r0, r2
	blo _0216B872
	sub r2, r2, #1
	sub r0, r1, #2
	strh r2, [r5, r0]
_0216B872:
	mov r0, #0x6e
	lsl r0, r0, #4
	ldr r2, [r5, r0]
	mov r1, #1
	bic r2, r1
	str r2, [r5, r0]
	ldr r2, =0x00000488
	ldr r0, [r5, r2]
	bic r0, r1
	str r0, [r5, r2]
	mov r0, r2
	add r0, #0x64
	ldr r0, [r5, r0]
	add r2, #0x64
	bic r0, r1
	str r0, [r5, r2]
	ldr r0, [sp, #0x14]
	add r0, #0xc
	bl TileCanvas__Clear
	ldr r0, =0x0000070A
	mov r4, #0
	ldrh r0, [r5, r0]
	cmp r0, #0
	bls _0216B97A
	ldr r0, [sp, #0x14]
	str r0, [sp, #0x20]
	add r0, #8
	str r0, [sp, #0x20]
	ldr r0, [sp, #0x14]
	str r0, [sp, #0x24]
	add r0, #0xc
	str r0, [sp, #0x24]
_0216B8B4:
	mov r0, #0x64
	mul r0, r4
	add r7, r5, r0
	str r0, [sp, #0x18]
	mov r6, r7
	mov r0, r4
	add r6, #0x10
	bl VSRoomManager__GetUnknownOpponentNameLength
	str r0, [sp, #0x1c]
	mov r0, r4
	bl VSRoomManager__GetUnknownOpponentName
	ldr r2, [sp, #0x1c]
	mov r1, r6
	lsl r2, r2, #1
	bl MIi_CpuCopy16
	ldr r0, [sp, #0x1c]
	lsl r1, r0, #1
	mov r0, #0
	strh r0, [r6, r1]
	mov r0, r4
	bl VSRoomManager__Func_2061194
	strh r0, [r7, #4]
	mov r0, r4
	bl VSRoomManager__GetUnknownOpponentBattleMode
	str r0, [r7, #8]
	mov r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =aFormatNumber
	lsl r7, r4, #4
	add r7, #0xe
	str r0, [sp, #0xc]
	add r0, r4, #1
	str r0, [sp, #0x10]
	lsl r3, r7, #0x10
	ldr r0, [sp, #0x20]
	mov r1, #8
	mov r2, #0x18
	asr r3, r3, #0x10
	bl VSConnectionMenuText__Print
	mov r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =aFormatName
	lsl r3, r7, #0x10
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x20]
	mov r1, #0
	mov r2, #0x28
	asr r3, r3, #0x10
	str r6, [sp, #0x10]
	bl VSConnectionMenuText__Print
	ldr r0, [sp, #0x18]
	mov r1, #1
	str r1, [r5, r0]
	ldr r0, [sp, #0x24]
	bl TileCanvas__UploadDirty
	ldr r0, [sp, #0x20]
	mov r1, #1
	bl VSConnectionMenuText__SetVisible
	mov r0, #0xa
	bl VSMenu__SetNetworkMessageSequence
	add r0, r4, #1
	lsl r0, r0, #0x10
	lsr r4, r0, #0x10
	ldr r0, =0x0000070A
	ldrh r0, [r5, r0]
	cmp r4, r0
	blo _0216B8B4
	b _0216B97A
_0216B958:
	ldr r0, [sp, #0x14]
	mov r1, #0
	add r0, #8
	bl VSConnectionMenuText__SetVisible
	mov r1, #0x6e
	lsl r1, r1, #4
	ldr r2, [r5, r1]
	mov r0, #1
	orr r0, r2
	str r0, [r5, r1]
	mov r0, #0
	add r1, #0x28
	strh r0, [r5, r1]
	mov r0, #9
	bl VSMenu__SetNetworkMessageSequence
_0216B97A:
	ldr r1, =0x0000074C
	ldr r0, [sp, #0x14]
	mov r2, #0
	str r2, [r0, r1]
	ldr r0, =VSConnectionMenu__Main_ChooseRoom
	bl SetCurrentTaskMainEvent
	add sp, #0x28
	pop {r3, r4, r5, r6, r7, pc}
_0216B98C:
	mov r0, #1
	bl PlaySysMenuNavSfx
	ldr r2, =0x00000488
	mov r1, #1
	ldr r0, [r5, r2]
	orr r0, r1
	str r0, [r5, r2]
	mov r0, r2
	add r0, #0x64
	ldr r0, [r5, r0]
	add r2, #0x64
	orr r0, r1
	str r0, [r5, r2]
	bl VSMenu__GetUnknownTouchField
	mov r6, r0
	mov r0, #0x32
	lsl r0, r0, #4
	beq _0216B9C6
	add r4, r5, r0
_0216B9B6:
	mov r1, r5
	mov r0, r6
	add r1, #0x28
	bl TouchField__RemoveArea
	add r5, #0x64
	cmp r5, r4
	bne _0216B9B6
_0216B9C6:
	mov r0, #1
	bl VSConnectionMenu__Close
	add sp, #0x28
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player moves the cursor and chooses a room; a change in their number reads the list again. Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_ChooseRoom(void)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWorkCurrent(VSConnectionMenuWork);
    VSConnectionRoomList *list = &work->list;
    u32 count;
    u32 i;

    VSState__ProcessAnimations();
    VSState__Draw();

    if (CheckBack())
    {
        LeaveRoomList(list);
        return;
    }

    work->refreshTimer++;
    if (work->refreshTimer >= REFRESH_FRAMES)
    {
        VSRoomManager__LoadUnknownListEntries();
        work->refreshTimer = 0;
    }

    count = list->count;
    if (count != VSRoomManager__FindAvailableUnknownListSlot())
    {
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
        SetCurrentTaskMainEvent(VSConnectionMenu__Main_LoadRoomList);
        return;
    }

    if (count > 0)
    {
        for (i = 0; i < list->count; i++)
        {
            list->rooms[i].battleMode = VSRoomManager__GetUnknownOpponentBattleMode((u16)i);
            list->rooms[i].linkLevel  = VSRoomManager__GetUnknownOpponentLinkLevel((u16)i);
        }
    }

    if (VSRoomManager__FindAvailableUnknownListSlot() == 0)
        return;

    if (!TouchInput__IsTouchOn(&touchInput))
    {
        if ((padInput.btnPressRepeat & PAD_KEY_UP) != 0)
        {
            list->selected--;
            if (list->selected == 0xFFFF)
                list->selected = list->count - 1;

            AnimatorSprite__SetAnimation(&list->sprites[SPRITE_CURSOR], ANIM_CURSOR);
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
        }
        else if ((padInput.btnPressRepeat & PAD_KEY_DOWN) != 0)
        {
            list->selected++;
            if (list->selected >= list->count)
                list->selected = 0;

            AnimatorSprite__SetAnimation(&list->sprites[SPRITE_CURSOR], ANIM_CURSOR);
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
        }
    }

    if ((padInput.btnPress & PAD_BUTTON_A) == 0)
    {
        AnimatorSprite__ProcessAnimation(&list->sprites[SPRITE_CURSOR], NULL, NULL);
        return;
    }

    if (list->selected >= list->count)
        return;

    PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
    VSMenu__Func_21667F0(list->rooms[list->selected].battleMode == VSROOMMANAGER_MATCH_RACE ? TITLE_RACE : TITLE_RING_BATTLE);
    VSMenu__SetTouchCallback(NULL, NULL);
    SetCurrentTaskMainEvent(VSConnectionMenu__Main_CloseRoomList);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	mov r5, r4
	add r5, #0x40
	bl VSState__ProcessAnimations
	bl VSState__Draw
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #2
	tst r0, r1
	bne _0216BA16
	bl VSMenu__GetUnknownTouchResponseFlags
	mov r1, #1
	lsl r1, r1, #0x12
	tst r0, r1
	beq _0216BA18
_0216BA16:
	b _0216BB40
_0216BA18:
	ldr r0, =0x0000074C
	ldr r1, [r4, r0]
	add r1, r1, #1
	str r1, [r4, r0]
	ldr r0, [r4, r0]
	cmp r0, #4
	blo _0216BA30
	bl VSRoomManager__LoadUnknownListEntries
	ldr r0, =0x0000074C
	mov r1, #0
	str r1, [r4, r0]
_0216BA30:
	ldr r0, =0x0000070A
	ldrh r6, [r5, r0]
	bl VSRoomManager__FindAvailableUnknownListSlot
	cmp r6, r0
	beq _0216BA4A
	mov r0, #2
	bl PlaySysMenuNavSfx
	ldr r0, =VSConnectionMenu__Main_LoadRoomList
	bl SetCurrentTaskMainEvent
	pop {r3, r4, r5, r6, r7, pc}
_0216BA4A:
	mov r4, #0
	cmp r6, #0
	bls _0216BA72
	ldr r7, =0x0000070A
	mov r6, r5
_0216BA54:
	lsl r0, r4, #0x10
	lsr r0, r0, #0x10
	bl VSRoomManager__GetUnknownOpponentBattleMode
	str r0, [r6, #8]
	lsl r0, r4, #0x10
	lsr r0, r0, #0x10
	bl VSRoomManager__GetUnknownOpponentLinkLevel
	str r0, [r6, #0xc]
	ldrh r0, [r5, r7]
	add r4, r4, #1
	add r6, #0x64
	cmp r4, r0
	blo _0216BA54
_0216BA72:
	bl VSRoomManager__FindAvailableUnknownListSlot
	cmp r0, #0
	bne _0216BA7C
	b _0216BB80
_0216BA7C:
	ldr r0, =touchInput
	ldrh r1, [r0, #0x12]
	mov r0, #1
	tst r0, r1
	bne _0216BAE6
	ldr r0, =padInput
	ldrh r1, [r0, #8]
	mov r0, #0x40
	tst r0, r1
	beq _0216BABA
	ldr r1, =0x00000708
	ldrh r0, [r5, r1]
	sub r0, r0, #1
	strh r0, [r5, r1]
	ldrh r2, [r5, r1]
	ldr r0, =0x0000FFFF
	cmp r2, r0
	bne _0216BAA8
	add r0, r1, #2
	ldrh r0, [r5, r0]
	sub r0, r0, #1
	strh r0, [r5, r1]
_0216BAA8:
	ldr r0, =0x000006A4
	mov r1, #3
	add r0, r5, r0
	bl AnimatorSprite__SetAnimation
	mov r0, #2
	bl PlaySysMenuNavSfx
	b _0216BAE6
_0216BABA:
	mov r0, #0x80
	tst r0, r1
	beq _0216BAE6
	ldr r1, =0x00000708
	ldrh r0, [r5, r1]
	add r0, r0, #1
	strh r0, [r5, r1]
	add r0, r1, #2
	ldrh r2, [r5, r0]
	ldrh r0, [r5, r1]
	cmp r2, r0
	bhi _0216BAD6
	mov r0, #0
	strh r0, [r5, r1]
_0216BAD6:
	ldr r0, =0x000006A4
	mov r1, #3
	add r0, r5, r0
	bl AnimatorSprite__SetAnimation
	mov r0, #2
	bl PlaySysMenuNavSfx
_0216BAE6:
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #1
	tst r0, r1
	beq _0216BAFE
	ldr r0, =0x00000708
	ldrh r1, [r5, r0]
	add r0, r0, #2
	ldrh r0, [r5, r0]
	cmp r1, r0
	blo _0216BB0C
	pop {r3, r4, r5, r6, r7, pc}
_0216BAFE:
	ldr r0, =0x000006A4
	mov r1, #0
	add r0, r5, r0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	pop {r3, r4, r5, r6, r7, pc}
_0216BB0C:
	mov r0, #0
	bl PlaySysMenuNavSfx
	ldr r0, =0x00000708
	ldrh r1, [r5, r0]
	mov r0, #0x64
	mul r0, r1
	add r0, r5, r0
	ldr r0, [r0, #8]
	cmp r0, #0
	bne _0216BB2A
	mov r0, #0x11
	bl VSMenu__Func_21667F0
	b _0216BB30
_0216BB2A:
	mov r0, #0x12
	bl VSMenu__Func_21667F0
_0216BB30:
	mov r0, #0
	mov r1, r0
	bl VSMenu__SetTouchCallback
	ldr r0, =VSConnectionMenu__Main_CloseRoomList
	bl SetCurrentTaskMainEvent
	pop {r3, r4, r5, r6, r7, pc}
_0216BB40:
	mov r0, #1
	bl PlaySysMenuNavSfx
	ldr r2, =0x00000488
	mov r1, #1
	ldr r0, [r5, r2]
	orr r0, r1
	str r0, [r5, r2]
	mov r0, r2
	add r0, #0x64
	ldr r0, [r5, r0]
	add r2, #0x64
	orr r0, r1
	str r0, [r5, r2]
	bl VSMenu__GetUnknownTouchField
	mov r6, r0
	mov r0, #0x32
	lsl r0, r0, #4
	beq _0216BB7A
	add r4, r5, r0
_0216BB6A:
	mov r1, r5
	mov r0, r6
	add r1, #0x28
	bl TouchField__RemoveArea
	add r5, #0x64
	cmp r5, r4
	bne _0216BB6A
_0216BB7A:
	mov r0, #1
	bl VSConnectionMenu__Close
_0216BB80:
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// A room was chosen. Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_CloseRoomList(void)
{
#ifdef NON_MATCHING
    VSConnectionMenu__Main_CloseRoomList2();
#else
    // clang-format off
	ldr r3, =VSConnectionMenu__Main_CloseRoomList2
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_CloseRoomList2(void)
{
#ifdef NON_MATCHING
    VSConnectionMenu__Main_CloseRoomList3();
#else
    // clang-format off
	ldr r3, =VSConnectionMenu__Main_CloseRoomList3
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Takes the rows away and shows the guest's plate. Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_CloseRoomList3(void)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWorkCurrent(VSConnectionMenuWork);
    VSConnectionRoomList *list = &work->list;
    TouchField *field;
    char16 *name;
    s32 i;

    field = VSMenu__GetUnknownTouchField();

    for (i = 0; i < ROOM_COUNT; i++)
    {
        TouchField__RemoveArea(field, &list->rooms[i].touchArea);
        CloseRowTween(&list->rooms[i], i);
    }

    list->sprites[SPRITE_CURSOR].flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NONE);
    VSConnectionMenuText__SetVisible(&work->text, FALSE);
    VSState__SetCallback(NULL, NULL);
    VSMenu__SetTouchCallback(NULL, NULL);
    VSState__InitSprites(0);
    name = VSRoomManager__GetUnknownOpponentName(list->selected);
    VSState__SetPlayerInfoEx(0, name, VSRoomManager__GetUnknownOpponentNameLength(list->selected), 0);
    SetCurrentTaskMainEvent(VSConnectionMenu__Main_JoinRoom);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x30
	bl GetCurrentTaskWork_
	str r0, [sp, #0x2c]
	str r0, [sp, #0x28]
	add r0, #0x40
	str r0, [sp, #0x28]
	bl VSMenu__GetUnknownTouchField
	ldr r5, [sp, #0x28]
	str r0, [sp, #0x24]
	mov r4, #0
	mov r7, #0xde
	mov r6, #0x1e
_0216BBDA:
	mov r1, r5
	ldr r0, [sp, #0x24]
	add r1, #0x28
	bl TouchField__RemoveArea
	mov r0, #7
	sub r0, r0, r4
	lsl r0, r0, #0x11
	lsr r0, r0, #0x10
	str r0, [sp]
	mov r0, #0x12
	str r0, [sp, #4]
	ldr r0, =TweenValue
	mov r1, #2
	str r0, [sp, #8]
	mov r0, #1
	lsl r0, r0, #0xc
	str r0, [sp, #0xc]
	ldr r0, =TweenTaskCallback_ClearTaskPtr
	mov r2, r6
	str r0, [sp, #0x10]
	mov r0, r5
	add r0, #0x60
	str r0, [sp, #0x14]
	mov r0, #0
	str r0, [sp, #0x18]
	mov r0, #0x61
	str r0, [sp, #0x1c]
	mov r0, #0
	str r0, [sp, #0x20]
	mov r0, r5
	add r0, #0x4c
	add r0, r0, #2
	mov r3, r7
	bl CreateTweenTask
	str r0, [r5, #0x60]
	add r4, r4, #1
	add r5, #0x64
	add r7, #0x10
	add r6, #0x10
	cmp r4, #8
	blt _0216BBDA
	mov r1, #0x6e
	ldr r0, [sp, #0x28]
	lsl r1, r1, #4
	ldr r2, [r0, r1]
	mov r0, #1
	orr r2, r0
	ldr r0, [sp, #0x28]
	str r2, [r0, r1]
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, [sp, #0x2c]
	mov r1, #0
	add r0, #8
	str r0, [sp, #0x2c]
	bl VSConnectionMenuText__SetVisible
	mov r0, #0
	mov r1, r0
	bl VSState__SetCallback
	mov r0, #0
	mov r1, r0
	bl VSMenu__SetTouchCallback
	mov r0, #0
	bl VSState__InitSprites
	ldr r1, =0x00000708
	ldr r0, [sp, #0x28]
	ldrh r0, [r0, r1]
	bl VSRoomManager__GetUnknownOpponentName
	mov r4, r0
	ldr r1, =0x00000708
	ldr r0, [sp, #0x28]
	ldrh r0, [r0, r1]
	bl VSRoomManager__GetUnknownOpponentNameLength
	mov r2, r0
	mov r0, #0
	mov r1, r4
	mov r3, r0
	bl VSState__SetPlayerInfoEx
	ldr r0, =VSConnectionMenu__Main_JoinRoom
	bl SetCurrentTaskMainEvent
	add sp, #0x30
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Joins the chosen room once the rows are gone. Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_JoinRoom(void)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWorkCurrent(VSConnectionMenuWork);
    VSConnectionRoomList *list = &work->list;

    VSState__ProcessAnimations();
    VSState__Draw();

    if (list->rooms[0].tween == NULL)
    {
        VSRoomManager__JoinRoom(list->selected);
        VSMenu__SetTouchCallback((TouchAreaCallback)VSConnectionMenu__TouchCallback_None, NULL);
        AnimatorSprite__SetAnimation(&work->player, work->player.animID);
        SetCurrentTaskMainEvent(VSConnectionMenu__Main_AwaitHost);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	mov r5, r4
	add r5, #0x40
	bl VSState__ProcessAnimations
	bl VSState__Draw
	ldr r0, [r5, #0x60]
	cmp r0, #0
	bne _0216BCE2
	ldr r0, =0x00000708
	ldrh r0, [r5, r0]
	bl VSRoomManager__JoinRoom
	ldr r0, =VSConnectionMenu__TouchCallback_None
	mov r1, #0
	bl VSMenu__SetTouchCallback
	ldr r0, =0x000007B4
	add r0, r4, r0
	ldrh r1, [r0, #0xc]
	bl AnimatorSprite__SetAnimation
	ldr r0, =VSConnectionMenu__Main_AwaitHost
	bl SetCurrentTaskMainEvent
_0216BCE2:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The guest waits for the host to take it. Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_AwaitHost(void)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWorkCurrent(VSConnectionMenuWork);

    VSState__ProcessAnimations();
    VSState__Draw();
    DrawPlayers(work);

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            VSConnectionMenu__Close(CLOSE_NETWORK_ERROR);
            return;

        case VSROOMMANAGER_STATUS_25:
            VSConnectionMenu__Close(CLOSE_SAVE_ERROR);
            return;

        case VSROOMMANAGER_STATUS_12:
            VSState__SetPlayerStatus(0, VSSTATE_STATUS_HIDDEN, 0);
            VSState__SetPlayerStatus(1, VSSTATE_STATUS_HIDDEN, 0);
            SetCurrentTaskMainEvent(VSConnectionMenu__Main_FadeOutGuest);
            VSMenu__SetTouchCallback(NULL, NULL);
            StartFadeOut();
            return;

        case VSROOMMANAGER_STATUS_4: // the host said no
            PlaySysSfx(SFX_ROOM_FULL);
            VSState__Close(VSState__GetFlags());
            VSMenu__Func_21667F0(TITLE_WIRELESS);
            VSMenu__SetTouchCallback(NULL, NULL);
            VSMenu__SetNetworkMessageSequence(MESSAGE_ROOM_FULL);
            OpenAcceptButtons();
            SetCurrentTaskMainEvent(VSConnectionMenu__Main_AwaitRefusedOK);
            return;

        default:
            if (VSRoomManager__Func_2061C20())
            {
                VSMenu__SetTouchCallback(NULL, NULL);
                return;
            }

            if (!CheckBack())
            {
                VSMenu__SetTouchCallback((TouchAreaCallback)VSConnectionMenu__TouchCallback_None, NULL);
                return;
            }
            break;
    }

    PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);
    VSRoomManager__Func_2061298();
    VSState__Close(VSState__GetFlags());
    VSMenu__Func_21667F0(TITLE_WIRELESS);
    VSMenu__SetTouchCallback(NULL, NULL);
    SetCurrentTaskMainEvent(VSConnectionMenu__Main_OpenRoomList);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #8
	bl GetCurrentTaskWork_
	mov r4, r0
	bl VSState__ProcessAnimations
	bl VSState__Draw
	mov r5, #0x75
	lsl r5, r5, #4
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r4, r5
	bl AnimatorSprite__DrawFrame
	mov r0, r5
	add r0, #0x64
	add r4, r4, r0
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x2c
	strh r0, [r4, #8]
	mov r0, #0x61
	strh r0, [r4, #0xa]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	mov r0, #0xd4
	strh r0, [r4, #8]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	bl VSRoomManager__GetStatus
	cmp r0, #0xc
	bgt _0216BD5E
	bge _0216BDAE
	cmp r0, #5
	bgt _0216BD78
	cmp r0, #0
	blt _0216BD78
	beq _0216BD64
	cmp r0, #4
	beq _0216BE0E
	cmp r0, #5
	b _0216BD78
_0216BD5E:
	cmp r0, #0x19
	beq _0216BD6E
	b _0216BD78
_0216BD64:
	mov r0, #2
	bl VSConnectionMenu__Close
	add sp, #8
	pop {r3, r4, r5, pc}
_0216BD6E:
	mov r0, #3
	bl VSConnectionMenu__Close
	add sp, #8
	pop {r3, r4, r5, pc}
_0216BD78:
	bl VSRoomManager__Func_2061C20
	cmp r0, #0
	bne _0216BDA2
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #2
	tst r0, r1
	bne _0216BDE4
	bl VSMenu__GetUnknownTouchResponseFlags
	mov r1, #1
	lsl r1, r1, #0x12
	tst r0, r1
	bne _0216BDE4
	ldr r0, =VSConnectionMenu__TouchCallback_None
	mov r1, #0
	bl VSMenu__SetTouchCallback
	add sp, #8
	pop {r3, r4, r5, pc}
_0216BDA2:
	mov r0, #0
	mov r1, r0
	bl VSMenu__SetTouchCallback
	add sp, #8
	pop {r3, r4, r5, pc}
_0216BDAE:
	mov r0, #0
	mov r1, r0
	mov r2, r0
	bl VSState__SetPlayerStatus
	mov r1, #0
	mov r0, #1
	mov r2, r1
	bl VSState__SetPlayerStatus
	ldr r0, =VSConnectionMenu__Main_FadeOutGuest
	bl SetCurrentTaskMainEvent
	mov r0, #0
	mov r1, r0
	bl VSMenu__SetTouchCallback
	mov r1, #1
	mov r0, #5
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	mov r0, #0xc
	bl FadeSysTrack
	add sp, #8
	pop {r3, r4, r5, pc}
_0216BDE4:
	mov r0, #1
	bl PlaySysMenuNavSfx
	bl VSRoomManager__Func_2061298
	bl VSState__GetFlags
	bl VSState__Close
	mov r0, #0xf
	bl VSMenu__Func_21667F0
	mov r0, #0
	mov r1, r0
	bl VSMenu__SetTouchCallback
	ldr r0, =VSConnectionMenu__Main_OpenRoomList
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, r4, r5, pc}
_0216BE0E:
	mov r0, #0xd
	bl PlaySysSfx
	bl VSState__GetFlags
	bl VSState__Close
	mov r0, #0xf
	bl VSMenu__Func_21667F0
	mov r0, #0
	mov r1, r0
	bl VSMenu__SetTouchCallback
	mov r0, #0x43
	bl VSMenu__SetNetworkMessageSequence
	bl VSMenu__GetYesNoButton
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #0xb
	bl ConfirmButtons__Open
	ldr r0, =VSConnectionMenu__Main_AwaitRefusedOK
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The guest leaves for the lobby once the screen is black. Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_FadeOutGuest(void)
{
#ifdef NON_MATCHING
    TaskGetWorkCurrent(VSConnectionMenuWork);

    VSState__ProcessAnimations();
    VSState__Draw();

    if (IsDrawFadeTaskFinished())
    {
        DestroyDrawFadeTask();
        VSConnectionMenu__Close(CLOSE_MATCHED);
    }
#else
    // clang-format off
	push {r3, lr}
	bl GetCurrentTaskWork_
	bl VSState__ProcessAnimations
	bl VSState__Draw
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _0216BE84
	bl DestroyDrawFadeTask
	mov r0, #0
	bl VSConnectionMenu__Close
_0216BE84:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Stops the main task's work while the rows leave. Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_StopMain(void)
{
#ifdef NON_MATCHING
    Task *task = VSConnectionMenu__Singleton;

    TaskGetWork(task, VSConnectionMenuWork);
    SetTaskMainEvent(task, NULL);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSConnectionMenu__Singleton
	ldr r4, [r0, #0]
	mov r0, r4
	bl GetTaskWork_
	mov r0, r4
	mov r1, #0
	bl SetTaskMainEvent
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The message that the host said no, until OK. Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_AwaitRefusedOK(void)
{
#ifdef NON_MATCHING
    TaskGetWork(VSConnectionMenu__Singleton, VSConnectionMenuWork);

    if (ProcessAcceptButtons())
    {
        VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NONE);
        SetCurrentTaskMainEvent(VSConnectionMenu__Main_OpenRoomList);
    }
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSConnectionMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216BEDA
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _0216BEDA
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSConnectionMenu__Main_OpenRoomList
	bl SetCurrentTaskMainEvent
_0216BEDA:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the rows of the list, their icons and the cursor. Local versus.
NONMATCH_FUNC void VSConnectionMenu__Main_DrawRoomList(void)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWork(VSConnectionMenu__Singleton, VSConnectionMenuWork);
    VSConnectionRoomList *list = &work->list;
    VSConnectionRoom *room;
    AnimatorSprite *sprite;
    u32 i;

    for (i = 0; i < ROOM_COUNT; i++)
    {
        room   = &list->rooms[i];
        sprite = &list->sprites[room->exists];

        sprite->pos.x = room->touchArea.rect.position.x;
        sprite->pos.y = room->touchArea.rect.position.y;
        AnimatorSprite__DrawFrame(sprite);

        if (i < list->count)
        {
            sprite        = &list->sprites[room->battleMode == VSROOMMANAGER_MATCH_RACE ? SPRITE_RACE : SPRITE_RING];
            sprite->pos.x = room->touchArea.rect.position.x + ROW_MODE_X;
            sprite->pos.y = room->touchArea.rect.position.y + ROW_ICON_Y;
            AnimatorSprite__DrawFrame(sprite);

            switch (room->linkLevel)
            {
                case 1:
                    sprite = &list->sprites[SPRITE_ANTENNA + 1];
                    break;

                case 2:
                    sprite = &list->sprites[SPRITE_ANTENNA + 2];
                    break;

                case 3:
                    sprite = &list->sprites[SPRITE_ANTENNA + 3];
                    break;

                default:
                    sprite = &list->sprites[SPRITE_ANTENNA];
                    break;
            }

            sprite->pos.x = room->touchArea.rect.position.x + ROW_ANTENNA_X;
            sprite->pos.y = room->touchArea.rect.position.y + ROW_ICON_Y;
            AnimatorSprite__DrawFrame(sprite);
        }
    }

    sprite        = &list->sprites[SPRITE_CURSOR];
    sprite->pos.x = list->rooms[list->selected].touchArea.rect.position.x;
    sprite->pos.y = list->rooms[list->selected].touchArea.rect.position.y;
    AnimatorSprite__DrawFrame(sprite);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r0, =VSConnectionMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x32
	add r4, #0x40
	lsl r0, r0, #4
	add r0, r4, r0
	mov r7, #0
	mov r5, r4
	str r0, [sp]
_0216BF02:
	ldr r1, [r5, #0]
	mov r6, r5
	mov r2, r1
	mov r0, #0x64
	mov r1, #0x4c
	mul r2, r0
	ldr r0, [sp]
	ldrsh r1, [r5, r1]
	add r0, r0, r2
	add r6, #0x4c
	strh r1, [r0, #8]
	mov r1, #2
	ldrsh r1, [r6, r1]
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	ldr r0, =0x0000070A
	ldrh r0, [r4, r0]
	cmp r7, r0
	bhs _0216BF88
	ldr r0, [r5, #8]
	cmp r0, #0
	bne _0216BF34
	ldr r0, =0x0000044C
	b _0216BF38
_0216BF34:
	mov r0, #0x4b
	lsl r0, r0, #4
_0216BF38:
	mov r1, #0
	ldrsh r1, [r6, r1]
	add r0, r4, r0
	add r1, #0xaa
	strh r1, [r0, #8]
	mov r1, #2
	ldrsh r1, [r6, r1]
	add r1, #8
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	ldr r0, [r5, #0xc]
	cmp r0, #1
	beq _0216BF6A
	cmp r0, #2
	beq _0216BF64
	cmp r0, #3
	bne _0216BF70
	mov r0, #0x19
	lsl r0, r0, #6
	add r0, r4, r0
	b _0216BF74
_0216BF64:
	ldr r0, =0x000005DC
	add r0, r4, r0
	b _0216BF74
_0216BF6A:
	ldr r0, =0x00000578
	add r0, r4, r0
	b _0216BF74
_0216BF70:
	ldr r0, =0x00000514
	add r0, r4, r0
_0216BF74:
	mov r1, #0
	ldrsh r1, [r6, r1]
	add r1, #0xbe
	strh r1, [r0, #8]
	mov r1, #2
	ldrsh r1, [r6, r1]
	add r1, #8
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
_0216BF88:
	add r7, r7, #1
	add r5, #0x64
	cmp r7, #8
	blo _0216BF02
	ldr r1, =0x000006A4
	add r0, r4, r1
	add r1, #0x64
	ldrh r2, [r4, r1]
	mov r1, #0x64
	mul r1, r2
	add r2, r4, r1
	mov r1, #0x4c
	ldrsh r1, [r2, r1]
	mov r3, r2
	add r3, #0x4c
	strh r1, [r0, #8]
	mov r1, #2
	ldrsh r1, [r3, r1]
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The host of download play waits for a console to ask for the game. Local versus (a console without the game).
NONMATCH_FUNC void VSConnectionMenu__Main_AwaitDownloader(void)
{
#ifdef NON_MATCHING
    char16 *name;

    TaskGetWorkCurrent(VSConnectionMenuWork);

    VSState__ProcessAnimations();
    VSState__Draw();

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            VSConnectionMenu__Close(CLOSE_NETWORK_ERROR);
            return;

        case VSROOMMANAGER_STATUS_25:
            VSConnectionMenu__Close(CLOSE_SAVE_ERROR);
            return;

        case VSROOMMANAGER_STATUS_7:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
            SetCurrentTaskMainEvent(VSConnectionMenu__Main_AskSendDownload);
            VSState__SetPlayerStatus(1, VSSTATE_STATUS_TEXT_1, 0);
            name = VSRoomManager__GetOpponentName();
            VSState__SetPlayerInfoEx(1, name, VSRoomManager__GetOpponentNameLength(), 0);
            VSMenu__SetTouchCallback((TouchAreaCallback)VSConnectionMenu__TouchCallback_None, NULL);
            OpenAcceptButtons();
            return;

        case VSROOMMANAGER_STATUS_6:
        default:
            break;
    }

    if ((padInput.btnPress & PAD_BUTTON_B) != 0)
    {
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);
        VSConnectionMenu__Close(CLOSE_CANCELED);
    }
#else
    // clang-format off
	push {r4, lr}
	sub sp, #8
	bl GetCurrentTaskWork_
	bl VSState__ProcessAnimations
	bl VSState__Draw
	bl VSRoomManager__GetStatus
	cmp r0, #7
	bgt _0216BFFA
	cmp r0, #6
	blt _0216BFF4
	beq _0216C014
	cmp r0, #7
	beq _0216C022
	b _0216C014
_0216BFF4:
	cmp r0, #0
	beq _0216C000
	b _0216C014
_0216BFFA:
	cmp r0, #0x19
	beq _0216C00A
	b _0216C014
_0216C000:
	mov r0, #2
	bl VSConnectionMenu__Close
	add sp, #8
	pop {r4, pc}
_0216C00A:
	mov r0, #3
	bl VSConnectionMenu__Close
	add sp, #8
	pop {r4, pc}
_0216C014:
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #2
	tst r0, r1
	bne _0216C06E
	add sp, #8
	pop {r4, pc}
_0216C022:
	mov r0, #2
	bl PlaySysMenuNavSfx
	ldr r0, =VSConnectionMenu__Main_AskSendDownload
	bl SetCurrentTaskMainEvent
	mov r0, #1
	mov r1, #2
	mov r2, #0
	bl VSState__SetPlayerStatus
	bl VSRoomManager__GetOpponentName
	mov r4, r0
	bl VSRoomManager__GetOpponentNameLength
	mov r2, r0
	mov r0, #1
	mov r1, r4
	mov r3, #0
	bl VSState__SetPlayerInfoEx
	ldr r0, =VSConnectionMenu__TouchCallback_None
	mov r1, #0
	bl VSMenu__SetTouchCallback
	bl VSMenu__GetYesNoButton
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #0xb
	bl ConfirmButtons__Open
	add sp, #8
	pop {r4, pc}
_0216C06E:
	mov r0, #1
	bl PlaySysMenuNavSfx
	mov r0, #1
	bl VSConnectionMenu__Close
	add sp, #8
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The host sends the game to the console that asked, or not. Local versus (download play).
NONMATCH_FUNC void VSConnectionMenu__Main_AskSendDownload(void)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWorkCurrent(VSConnectionMenuWork);
    u32 flags                  = work->menu->flags;

    VSState__ProcessAnimations();
    VSState__Draw();

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            VSConnectionMenu__Close(CLOSE_NETWORK_ERROR);
            return;

        case VSROOMMANAGER_STATUS_25:
            VSConnectionMenu__Close(CLOSE_SAVE_ERROR);
            return;

        case VSROOMMANAGER_STATUS_6: // the console left
            break;

        default:
            if (ProcessAcceptButtons())
            {
                VSRoomManager__Func_2061360();
                VSState__SetPlayerStatus(1, VSSTATE_STATUS_TEXT_2, 0);
                SetCurrentTaskMainEvent(VSConnectionMenu__Main_SendDownload);
                return;
            }

            if (!CheckBack())
                return;

            VSRoomManager__Func_20613BC();
            break;
    }

    PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);
    CloseAcceptButtons();
    VSState__SetPlayerStatus(1, VSSTATE_STATUS_TEXT_0, 0);
    VSState__DrawPlayerInfo(1, NULL, 0);
    VSMenu__SetTouchCallback((TouchAreaCallback)VSConnectionMenu__TouchCallback_Back, (void *)flags);
    SetCurrentTaskMainEvent(VSConnectionMenu__Main_AwaitDownloader);
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	ldr r0, [r0, #0]
	ldrh r4, [r0, #0x10]
	bl VSState__ProcessAnimations
	bl VSState__Draw
	bl VSRoomManager__GetStatus
	cmp r0, #7
	bgt _0216C0B6
	cmp r0, #6
	blt _0216C0B0
	beq _0216C11E
	cmp r0, #7
	b _0216C0CC
_0216C0B0:
	cmp r0, #0
	beq _0216C0BC
	b _0216C0CC
_0216C0B6:
	cmp r0, #0x19
	beq _0216C0C4
	b _0216C0CC
_0216C0BC:
	mov r0, #2
	bl VSConnectionMenu__Close
	pop {r4, pc}
_0216C0C4:
	mov r0, #3
	bl VSConnectionMenu__Close
	pop {r4, pc}
_0216C0CC:
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216C0EC
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	beq _0216C108
_0216C0EC:
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #2
	tst r0, r1
	bne _0216C102
	bl VSMenu__GetUnknownTouchResponseFlags
	mov r1, #1
	lsl r1, r1, #0x12
	tst r0, r1
	beq _0216C16E
_0216C102:
	bl VSRoomManager__Func_20613BC
	b _0216C11E
_0216C108:
	bl VSRoomManager__Func_2061360
	mov r0, #1
	mov r1, #3
	mov r2, #0
	bl VSState__SetPlayerStatus
	ldr r0, =VSConnectionMenu__Main_SendDownload
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216C11E:
	mov r0, #1
	bl PlaySysMenuNavSfx
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Close
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	bne _0216C14C
_0216C138:
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216C138
_0216C14C:
	mov r0, #1
	mov r1, r0
	mov r2, #0
	bl VSState__SetPlayerStatus
	mov r1, #0
	mov r0, #1
	mov r2, r1
	bl VSState__DrawPlayerInfo
	ldr r0, =VSConnectionMenu__TouchCallback_Back
	mov r1, r4
	bl VSMenu__SetTouchCallback
	ldr r0, =VSConnectionMenu__Main_AwaitDownloader
	bl SetCurrentTaskMainEvent
_0216C16E:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The game is being sent. Local versus (download play).
NONMATCH_FUNC void VSConnectionMenu__Main_SendDownload(void)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWorkCurrent(VSConnectionMenuWork);

    VSState__ProcessAnimations();
    VSState__Draw();
    DrawPlayers(work);

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            VSConnectionMenu__Close(CLOSE_NETWORK_ERROR);
            return;

        case VSROOMMANAGER_STATUS_25:
            VSConnectionMenu__Close(CLOSE_SAVE_ERROR);
            return;

        case VSROOMMANAGER_STATUS_9:
        case VSROOMMANAGER_STATUS_10:
            SetCurrentTaskMainEvent(VSConnectionMenu__Main_AwaitDownload);
            VSState__SetPlayerStatus(1, VSSTATE_STATUS_TEXT_3, 0);
            VSMenu__SetTouchCallback(NULL, NULL);
            return;

        case VSROOMMANAGER_STATUS_6:
        case VSROOMMANAGER_STATUS_7:
            break;

        default:
            if (!CheckBack())
                return;

            VSRoomManager__Func_20613BC();
            break;
    }

    PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);
    SetCurrentTaskMainEvent(VSConnectionMenu__Main_AskSendDownload);
    VSState__SetPlayerStatus(1, VSSTATE_STATUS_TEXT_1, 0);
    OpenAcceptButtons();
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #8
	bl GetCurrentTaskWork_
	mov r4, r0
	bl VSState__ProcessAnimations
	bl VSState__Draw
	mov r5, #0x75
	lsl r5, r5, #4
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r4, r5
	bl AnimatorSprite__DrawFrame
	mov r0, r5
	add r0, #0x64
	add r4, r4, r0
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x2c
	strh r0, [r4, #8]
	mov r0, #0x61
	strh r0, [r4, #0xa]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	mov r0, #0xd4
	strh r0, [r4, #8]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	bl VSRoomManager__GetStatus
	cmp r0, #0xa
	bgt _0216C1FC
	cmp r0, #0
	blt _0216C216
	add r1, r0, r0
	add r1, pc
	ldrh r1, [r1, #6]
	lsl r1, r1, #0x10
	asr r1, r1, #0x10
	add pc, r1
_0216C1E6:
	.hword _0216C202 - _0216C1E6 - 2
	.hword _0216C216 - _0216C1E6 - 2
	.hword _0216C216 - _0216C1E6 - 2
	.hword _0216C216 - _0216C1E6 - 2
	.hword _0216C216 - _0216C1E6 - 2
	.hword _0216C216 - _0216C1E6 - 2
	.hword _0216C24E - _0216C1E6 - 2
	.hword _0216C24E - _0216C1E6 - 2
	.hword _0216C216 - _0216C1E6 - 2
	.hword _0216C232 - _0216C1E6 - 2
	.hword _0216C232 - _0216C1E6 - 2
_0216C1FC:
	cmp r0, #0x19
	beq _0216C20C
	b _0216C216
_0216C202:
	mov r0, #2
	bl VSConnectionMenu__Close
	add sp, #8
	pop {r3, r4, r5, pc}
_0216C20C:
	mov r0, #3
	bl VSConnectionMenu__Close
	add sp, #8
	pop {r3, r4, r5, pc}
_0216C216:
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #2
	tst r0, r1
	bne _0216C22C
	bl VSMenu__GetUnknownTouchResponseFlags
	mov r1, #1
	lsl r1, r1, #0x12
	tst r0, r1
	beq _0216C278
_0216C22C:
	bl VSRoomManager__Func_20613BC
	b _0216C24E
_0216C232:
	ldr r0, =VSConnectionMenu__Main_AwaitDownload
	bl SetCurrentTaskMainEvent
	mov r0, #1
	mov r1, #4
	mov r2, #0
	bl VSState__SetPlayerStatus
	mov r0, #0
	mov r1, r0
	bl VSMenu__SetTouchCallback
	add sp, #8
	pop {r3, r4, r5, pc}
_0216C24E:
	mov r0, #1
	bl PlaySysMenuNavSfx
	ldr r0, =VSConnectionMenu__Main_AskSendDownload
	bl SetCurrentTaskMainEvent
	mov r0, #1
	mov r1, #2
	mov r2, #0
	bl VSState__SetPlayerStatus
	bl VSMenu__GetYesNoButton
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #0xb
	bl ConfirmButtons__Open
_0216C278:
	add sp, #8
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The game was sent: waits for the other console to start it. Local versus (download play).
NONMATCH_FUNC void VSConnectionMenu__Main_AwaitDownload(void)
{
#ifdef NON_MATCHING
    VSConnectionMenuWork *work = TaskGetWorkCurrent(VSConnectionMenuWork);

    VSState__ProcessAnimations();
    VSState__Draw();
    DrawPlayers(work);

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            VSConnectionMenu__Close(CLOSE_NETWORK_ERROR);
            break;

        case VSROOMMANAGER_STATUS_25:
            VSConnectionMenu__Close(CLOSE_SAVE_ERROR);
            break;

        case VSROOMMANAGER_STATUS_10:
            SetCurrentTaskMainEvent(VSConnectionMenu__Main_FadeOutDownload);
            VSState__SetPlayerStatus(0, VSSTATE_STATUS_HIDDEN, 0);
            VSState__SetPlayerStatus(1, VSSTATE_STATUS_HIDDEN, 0);
            StartFadeOut();
            break;

        case VSROOMMANAGER_STATUS_6:
        case VSROOMMANAGER_STATUS_7:
        case VSROOMMANAGER_STATUS_8:
            VSState__SetPlayerStatus(1, VSSTATE_STATUS_TEXT_2, 0);
            VSMenu__SetTouchCallback((TouchAreaCallback)VSConnectionMenu__TouchCallback_None, NULL);
            SetCurrentTaskMainEvent(VSConnectionMenu__Main_SendDownload);
            break;
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	bl VSState__ProcessAnimations
	bl VSState__Draw
	mov r5, #0x75
	lsl r5, r5, #4
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r4, r5
	bl AnimatorSprite__DrawFrame
	mov r0, r5
	add r0, #0x64
	add r4, r4, r0
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x2c
	strh r0, [r4, #8]
	mov r0, #0x61
	strh r0, [r4, #0xa]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	mov r0, #0xd4
	strh r0, [r4, #8]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	bl VSRoomManager__GetStatus
	cmp r0, #0xa
	bgt _0216C302
	cmp r0, #0
	blt _0216C35C
	add r1, r0, r0
	add r1, pc
	ldrh r1, [r1, #6]
	lsl r1, r1, #0x10
	asr r1, r1, #0x10
	add pc, r1
_0216C2EC:
	.hword _0216C308 - _0216C2EC - 2
	.hword _0216C316 - _0216C2EC - 2
	.hword _0216C316 - _0216C2EC - 2
	.hword _0216C316 - _0216C2EC - 2
	.hword _0216C316 - _0216C2EC - 2
	.hword _0216C316 - _0216C2EC - 2
	.hword _0216C344 - _0216C2EC - 2
	.hword _0216C344 - _0216C2EC - 2
	.hword _0216C344 - _0216C2EC - 2
	.hword _0216C316 - _0216C2EC - 2
	.hword _0216C318 - _0216C2EC - 2
_0216C302:
	cmp r0, #0x19
	beq _0216C310
	pop {r3, r4, r5, pc}
_0216C308:
	mov r0, #2
	bl VSConnectionMenu__Close
	pop {r3, r4, r5, pc}
_0216C310:
	mov r0, #3
	bl VSConnectionMenu__Close
_0216C316:
	pop {r3, r4, r5, pc}
_0216C318:
	ldr r0, =VSConnectionMenu__Main_FadeOutDownload
	bl SetCurrentTaskMainEvent
	mov r0, #0
	mov r1, r0
	mov r2, r0
	bl VSState__SetPlayerStatus
	mov r1, #0
	mov r0, #1
	mov r2, r1
	bl VSState__SetPlayerStatus
	mov r1, #1
	mov r0, #5
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	mov r0, #0xc
	bl FadeSysTrack
	pop {r3, r4, r5, pc}
_0216C344:
	mov r0, #1
	mov r1, #3
	mov r2, #0
	bl VSState__SetPlayerStatus
	ldr r0, =VSConnectionMenu__TouchCallback_None
	mov r1, #0
	bl VSMenu__SetTouchCallback
	ldr r0, =VSConnectionMenu__Main_SendDownload
	bl SetCurrentTaskMainEvent
_0216C35C:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Disconnects the download play once the screen is black. Local versus (download play).
NONMATCH_FUNC void VSConnectionMenu__Main_FadeOutDownload(void)
{
#ifdef NON_MATCHING
    TaskGetWorkCurrent(VSConnectionMenuWork);

    VSState__ProcessAnimations();
    VSState__Draw();

    if (IsDrawFadeTaskFinished())
    {
        DestroyDrawFadeTask();
        VSRoomManager__Func_206150C();
        SetCurrentTaskMainEvent(VSConnectionMenu__Main_AwaitDownloadDisconnect);
    }
#else
    // clang-format off
	push {r3, lr}
	bl GetCurrentTaskWork_
	bl VSState__ProcessAnimations
	bl VSState__Draw
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _0216C390
	bl DestroyDrawFadeTask
	bl VSRoomManager__Func_206150C
	ldr r0, =VSConnectionMenu__Main_AwaitDownloadDisconnect
	bl SetCurrentTaskMainEvent
_0216C390:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Then leaves for the lobby. Local versus (download play).
NONMATCH_FUNC void VSConnectionMenu__Main_AwaitDownloadDisconnect(void)
{
#ifdef NON_MATCHING
    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_22:
            VSConnectionMenu__Close(CLOSE_MATCHED);
            break;

        case VSROOMMANAGER_STATUS_0:
            VSConnectionMenu__Close(CLOSE_NETWORK_ERROR);
            break;

        case VSROOMMANAGER_STATUS_25:
            VSConnectionMenu__Close(CLOSE_SAVE_ERROR);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bgt _0216C3A6
	beq _0216C3C2
	pop {r3, pc}
_0216C3A6:
	cmp r0, #0x19
	bgt _0216C3D0
	cmp r0, #0x15
	blt _0216C3D0
	beq _0216C3D0
	cmp r0, #0x16
	beq _0216C3BA
	cmp r0, #0x19
	beq _0216C3CA
	pop {r3, pc}
_0216C3BA:
	mov r0, #0
	bl VSConnectionMenu__Close
	pop {r3, pc}
_0216C3C2:
	mov r0, #2
	bl VSConnectionMenu__Close
	pop {r3, pc}
_0216C3CA:
	mov r0, #3
	bl VSConnectionMenu__Close
_0216C3D0:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for an opponent from Nintendo Wi-Fi Connection. Online only.
NONMATCH_FUNC void VSConnectionMenu__Main_AwaitOnlinePlayer(void)
{
#ifdef NON_MATCHING
    TaskGetWorkCurrent(VSConnectionMenuWork);

    VSState__ProcessAnimations();
    VSState__Draw();

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            VSConnectionMenu__Close(CLOSE_NETWORK_ERROR);
            return;

        case VSROOMMANAGER_STATUS_25:
            VSConnectionMenu__Close(CLOSE_SAVE_ERROR);
            return;

        case VSROOMMANAGER_STATUS_19:
        case VSROOMMANAGER_STATUS_20:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
            SetCurrentTaskMainEvent(VSConnectionMenu__Main_AwaitOnlineAccept);
            VSState__SetPlayerMark(1, TRUE);
            VSMenu__SetTouchCallback(NULL, NULL);
            return;
    }

    if ((padInput.btnPress & PAD_BUTTON_B) != 0)
    {
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);
        VSRoomManager__Func_2061808();
        VSConnectionMenu__Close(CLOSE_CANCELED);
    }
#else
    // clang-format off
	push {r3, lr}
	bl GetCurrentTaskWork_
	bl VSState__ProcessAnimations
	bl VSState__Draw
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bgt _0216C3EE
	beq _0216C410
	b _0216C420
_0216C3EE:
	sub r0, #0x12
	cmp r0, #7
	bhi _0216C420
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0216C400:
	.hword _0216C420 - _0216C400 - 2
	.hword _0216C42C - _0216C400 - 2
	.hword _0216C42C - _0216C400 - 2
	.hword _0216C420 - _0216C400 - 2
	.hword _0216C420 - _0216C400 - 2
	.hword _0216C420 - _0216C400 - 2
	.hword _0216C420 - _0216C400 - 2
	.hword _0216C418 - _0216C400 - 2
_0216C410:
	mov r0, #2
	bl VSConnectionMenu__Close
	pop {r3, pc}
_0216C418:
	mov r0, #3
	bl VSConnectionMenu__Close
	pop {r3, pc}
_0216C420:
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #2
	tst r0, r1
	bne _0216C44A
	pop {r3, pc}
_0216C42C:
	mov r0, #2
	bl PlaySysMenuNavSfx
	ldr r0, =VSConnectionMenu__Main_AwaitOnlineAccept
	bl SetCurrentTaskMainEvent
	mov r0, #1
	mov r1, r0
	bl VSState__SetPlayerMark
	mov r0, #0
	mov r1, r0
	bl VSMenu__SetTouchCallback
	pop {r3, pc}
_0216C44A:
	mov r0, #1
	bl PlaySysMenuNavSfx
	bl VSRoomManager__Func_2061808
	mov r0, #1
	bl VSConnectionMenu__Close
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// An opponent was found. Online only.
NONMATCH_FUNC void VSConnectionMenu__Main_AwaitOnlineAccept(void)
{
#ifdef NON_MATCHING
    char16 *name;
    u16 length;

    TaskGetWorkCurrent(VSConnectionMenuWork);

    VSState__ProcessAnimations();
    VSState__Draw();

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            VSConnectionMenu__Close(CLOSE_NETWORK_ERROR);
            break;

        case VSROOMMANAGER_STATUS_25:
            VSConnectionMenu__Close(CLOSE_SAVE_ERROR);
            break;

        case VSROOMMANAGER_STATUS_20:
            SetCurrentTaskMainEvent(VSConnectionMenu__Main_StartOnlineFade);
            name   = VSRoomManager__GetOpponentName();
            length = VSRoomManager__GetOpponentNameLength();
            VSState__SetPlayerInfoEx(1, name, length, VSRoomManager__GetOpponentScore());
            VSState__SetPlayerMark(1, FALSE);
            VSState__SetPlayerStatus(1, VSSTATE_STATUS_TEXT_1, 0);
            break;
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	bl GetCurrentTaskWork_
	bl VSState__ProcessAnimations
	bl VSState__Draw
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bgt _0216C47E
	beq _0216C492
	pop {r3, r4, r5, pc}
_0216C47E:
	cmp r0, #0x19
	bgt _0216C4D6
	cmp r0, #0x13
	blt _0216C4D6
	beq _0216C4D6
	cmp r0, #0x14
	beq _0216C4A2
	cmp r0, #0x19
	beq _0216C49A
	pop {r3, r4, r5, pc}
_0216C492:
	mov r0, #2
	bl VSConnectionMenu__Close
	pop {r3, r4, r5, pc}
_0216C49A:
	mov r0, #3
	bl VSConnectionMenu__Close
	pop {r3, r4, r5, pc}
_0216C4A2:
	ldr r0, =VSConnectionMenu__Main_StartOnlineFade
	bl SetCurrentTaskMainEvent
	bl VSRoomManager__GetOpponentName
	mov r5, r0
	bl VSRoomManager__GetOpponentNameLength
	mov r4, r0
	bl VSRoomManager__GetOpponentScore
	mov r3, r0
	mov r0, #1
	mov r1, r5
	mov r2, r4
	bl VSState__SetPlayerInfoEx
	mov r0, #1
	mov r1, #0
	bl VSState__SetPlayerMark
	mov r0, #1
	mov r1, #2
	mov r2, #0
	bl VSState__SetPlayerStatus
_0216C4D6:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online only.
NONMATCH_FUNC void VSConnectionMenu__Main_StartOnlineFade(void)
{
#ifdef NON_MATCHING
    TaskGetWorkCurrent(VSConnectionMenuWork);

    VSState__ProcessAnimations();
    VSState__Draw();
    VSState__SetPlayerStatus(0, VSSTATE_STATUS_HIDDEN, 0);
    VSState__SetPlayerStatus(1, VSSTATE_STATUS_HIDDEN, 0);
    StartFadeOut();
    SetCurrentTaskMainEvent(VSConnectionMenu__Main_FadeOutOnline);
#else
    // clang-format off
	push {r3, lr}
	bl GetCurrentTaskWork_
	bl VSState__ProcessAnimations
	bl VSState__Draw
	mov r0, #0
	mov r1, r0
	mov r2, r0
	bl VSState__SetPlayerStatus
	mov r1, #0
	mov r0, #1
	mov r2, r1
	bl VSState__SetPlayerStatus
	mov r1, #1
	mov r0, #5
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	mov r0, #0xc
	bl FadeSysTrack
	ldr r0, =VSConnectionMenu__Main_FadeOutOnline
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online only.
NONMATCH_FUNC void VSConnectionMenu__Main_FadeOutOnline(void)
{
#ifdef NON_MATCHING
    TaskGetWorkCurrent(VSConnectionMenuWork);

    VSState__ProcessAnimations();
    VSState__Draw();

    if (IsDrawFadeTaskFinished())
    {
        DestroyDrawFadeTask();
        VSConnectionMenu__Close(CLOSE_MATCHED);
    }
#else
    // clang-format off
	push {r3, lr}
	bl GetCurrentTaskWork_
	bl VSState__ProcessAnimations
	bl VSState__Draw
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _0216C53C
	bl DestroyDrawFadeTask
	mov r0, #0
	bl VSConnectionMenu__Close
_0216C53C:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>
