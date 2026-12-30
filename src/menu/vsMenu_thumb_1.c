#include <menu/vsMenu.h>
#include <menu/connectionStatusIcon.h>
#include <game/audio/sysSound.h>
#include <game/graphics/background.h>
#include <game/game/gameState.h>
#include <game/graphics/drawFadeTask.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/spriteUnknown.h>
#include <game/graphics/swapBuffer3D.h>
#include <game/graphics/vramSystem.h>
#include <game/network/vsRoomManager.h>
#include <game/save/saveGame.h>
#include <game/system/sysEvent.h>
#include <game/util/tweenTask.h>

// --------------------
// CONSTANTS
// --------------------

// where the buttons of a menu go
#define BUTTONS_LEFT   48
#define BUTTONS_RIGHT  48
#define BUTTONS4_TOP   48  // menus of three and four buttons
#define BUTTONS4_BOTTOM 128
#define BUTTONS2_TOP   64  // menus of two
#define BUTTONS2_BOTTOM 112

// the area of a button the pen takes, from where it is
#define TOUCH_LEFT   -1
#define TOUCH_TOP    0
#define TOUCH_RIGHT  161
#define TOUCH_BOTTOM 23

// the icon beside a button
#define ICON_X 170
#define ICON_Y 12

#define DIALOG_PALETTE 5

#define HEADER_TITLE_Y      4
#define HEADER_TITLE_Y_OPEN 6
#define HEADER_TITLE_Y_GONE 26
#define HEADER_SCALE_SHUT   FLOAT_TO_FX32(0.1)
#define HEADER_DURATION     32

#define BACKBUTTON_DURATION 16
#define BACKBUTTON_Y        176

#define SCROLL_SPEED 0x555 // a third of a pixel a frame, in 1/4096

#define MESSAGE_COMMAND_WAIT_ICON 0xA
#define MESSAGE_CENTER_Y          68
#define MESSAGE_LINE_HEIGHT       16
#define MESSAGE_CHARS_PER_FRAME   32

#define SAVE_PRIORITY     0x18
#define TRACK_FADE_FRAMES 12

// --------------------
// STRUCTS
// --------------------

typedef struct VSMenuButtonAction_
{
    TaskMain state;
    u16 message; // shown while the button is selected
} VSMenuButtonAction;

enum VSMenuButtonActionID_
{
    ACTION_WIRELESS,
    ACTION_DOWNLOADPLAY,
    ACTION_WIFI,
    ACTION_RECORDS,
    ACTION_WIFI_CONNECT,
    ACTION_WIFI_FRIENDS,
    ACTION_WIFI_SETTINGS,
    ACTION_FRIEND_ROSTER,
    ACTION_FRIEND_REGISTER,
    ACTION_FRIEND_OWN_CODE,
    ACTION_ANYONE,
    ACTION_ANYONE_RACE,
    ACTION_ANYONE_RING_BATTLE,
    ACTION_FRIENDS,
    ACTION_FRIENDS_RACE,
    ACTION_FRIENDS_RING_BATTLE,
    ACTION_HOST,
    ACTION_HOST_RACE,
    ACTION_HOST_RING_BATTLE,
    ACTION_SEARCH_ROOMS,
    ACTION_DOWNLOADPLAY_RACE,
    ACTION_DOWNLOADPLAY_RING_BATTLE,
};

// --------------------
// VARIABLES
// --------------------

static const VSMenuButtonAction VSMenu__sButtonActions[] = {
    { VSMenu__Main_OpenWirelessMenu, VSMENU_MESSAGE_BUTTON_WIRELESS },
    { VSMenu__Main_OpenDownloadPlayModeMenu, 3 },
    { VSMenu__Main_OpenWiFiMenu, 4 },
    { VSMenu__Main_OpenRecords, 5 },
    { VSMenu__Main_StartWiFi, 13 },
    { VSMenu__Main_OpenFriendMenu, 14 },
    { VSMenu__Main_AskWiFiSettings, 15 },
    { VSMenu__Main_OpenFriendRoster, 18 },
    { VSMenu__Main_FadeToRegisterFriend, 19 },
    { VSMenu__Main_OpenOwnFriendCode, 20 },
    { VSMenu__Main_OpenAnyoneModeMenu, 16 },
    { VSMenu__Main_AnyoneRace, 11 },
    { VSMenu__Main_AnyoneRingBattle, 12 },
    { VSMenu__Main_OpenFriendModeMenu, 17 },
    { VSMenu__Main_FriendRace, 11 },
    { VSMenu__Main_FriendRingBattle, 12 },
    { VSMenu__Main_OpenHostModeMenu, 6 },
    { VSMenu__Main_HostRace, 11 },
    { VSMenu__Main_HostRingBattle, 12 },
    { VSMenu__Main_SearchRooms, 7 },
    { VSMenu__Main_DownloadPlayRace, 11 },
    { VSMenu__Main_DownloadPlayRingBattle, 12 },
};

// --------------------
// INLINE FUNCTIONS
// --------------------

#ifdef NON_MATCHING
static inline u16 AddButton(VSMenu *work, u16 animSelected, u16 animIdle, u16 animChosen, u8 paletteRow, s32 action)
{
    return MenuButtonList__AddButton(&work->buttonList, work->sprText, animSelected, animIdle, animChosen, paletteRow, TOUCH_LEFT, TOUCH_TOP, TOUCH_RIGHT,
                                     TOUCH_BOTTOM, VSMenu__ButtonCallback, (void *)&VSMenu__sButtonActions[action]);
}

static inline void OpenButtons(VSMenu *work, TaskMain back)
{
    MenuButtonList__Open(&work->buttonList, MENUBUTTONLIST_FLAG_NONE, 0, VSMenu__ButtonListCallback, (void *)back);
    SetCurrentTaskMainEvent(VSMenu__Main_ChooseButton);
}

static inline void OpenDialog(ConfirmButtonsType type)
{
    ConfirmButtons__Open(VSMenu__GetYesNoButton(), type, TRUE, DIALOG_PALETTE, 1, 0);
}

static inline BOOL ProcessDialog(void)
{
    ConfirmButtons__Process(VSMenu__GetYesNoButton());
    return ConfirmButtons__IsClosed(VSMenu__GetYesNoButton());
}

// closes the dialog at once, without giving up the frame
static inline void CloseDialogNow(void)
{
    ConfirmButtons__Close(VSMenu__GetYesNoButton());
    while (!ConfirmButtons__IsClosed(VSMenu__GetYesNoButton()))
        ConfirmButtons__Process(VSMenu__GetYesNoButton());
}

static inline void ClearTexts(void)
{
    VSMenu__Func_21667F0(VSMENU_TITLE_NONE);
    VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NONE);
}

static inline void LockScreen(ConnectionMode mode)
{
    RenderCore_DisableSoftReset(TRUE);
    RenderCore_SetNextFoldMode(FOLD_TOGGLE_POWER);
    CreateConnectionStatusIcon(mode, FALSE, 0xB, 1, 0, 228, 166);
}

static inline void UnlockScreen(void)
{
    RenderCore_DisableSoftReset(FALSE);
    RenderCore_SetNextFoldMode(FOLD_TOGGLE_SLEEP);
    DestroyConnectionStatusIcon();
}

static inline void Login(BOOL isNewProfile)
{
    VSRoomManager__Func_2061654();
    VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_CONNECTING);
    TaskGetWork(VSMenu__Singleton, VSMenu)->isNewProfile = isNewProfile;
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitLogin);
}

static inline void ProcessHeaderAnimators(VSMenuHeader *header)
{
    AnimatorSprite *animator;

    for (animator = header->animators; animator != &header->animators[3]; animator++)
        AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
}

static inline void CenterMessage(FontAnimator *animator)
{
    s32 lines;

    FontAnimator__InitStartPos(animator, 1, 0);
    lines = FontAnimator__GetDialogLineCount(animator, 0);
    FontAnimator__AdvanceLine(animator, MESSAGE_CENTER_Y - lines * MESSAGE_LINE_HEIGHT / 2);
}
#endif

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
// Stops the scrolling of the background.
NONMATCH_FUNC void VSMenuBackground__Destroy(void)
{
#ifdef NON_MATCHING
    VSMenu *work                 = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuBackground *background = &work->background;

    if (background->task != NULL)
    {
        RenderCore_SetVBlankCallback(NULL);
        DestroyTask(background->task);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r5, #0x8f
	mov r4, r0
	lsl r5, r5, #2
	ldr r0, [r4, r5]
	cmp r0, #0
	beq _02167186
	mov r0, #0
	bl RenderCore_SetVBlankCallback
	ldr r0, [r4, r5]
	bl DestroyTask
_02167186:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the window of messages at the bottom of the screen.
NONMATCH_FUNC void VSMenuNetworkMessage__Init(void)
{
#ifdef NON_MATCHING
    VSMenu *work                  = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuNetworkMessage *message = &work->networkMessage;
    AnimatorSprite *animator;

    TaskInitWork16(message);
    FontWindow__Init(&message->fontWindow);
    FontAnimator__Init(&message->fontAnimator);
    FontWindowAnimator__Init(&message->windowAnimator);
    FontWindow__LoadFromMemory(&message->fontWindow, NULL, TRUE);

    message->showWaitIcon = FALSE;
    animator              = &message->waitIcon;
    SpriteUnknown__InitAnimator(animator, work->sprWaitIcon, 0, ANIMATOR_FLAG_DISABLE_DRAW | ANIMATOR_FLAG_DISABLE_LOOPING, FALSE,
                                SpriteUnknown__GetSpriteSize(work->sprWaitIcon, FALSE), 0xC, 1, 0);
    animator->pos.x = 128;
    animator->pos.y = 144;
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0x14
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r2, #0x93
	mov r4, r0
	lsl r2, r2, #2
	add r5, r4, r2
	mov r0, #0
	mov r1, r5
	add r2, r2, #4
	bl MIi_CpuClear16
	mov r0, r5
	add r0, #0x78
	bl FontWindow__Init
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r5, r0
	bl FontAnimator__Init
	mov r0, #0x7b
	lsl r0, r0, #2
	add r0, r5, r0
	bl FontWindowAnimator__Init
	mov r0, r5
	add r0, #0x78
	mov r1, #0
	mov r2, #1
	bl FontWindow__LoadFromMemory
	mov r1, #0
	str r1, [r5, #0x10]
	ldr r0, [r4, #0x2c]
	add r5, #0x14
	bl SpriteUnknown__GetSpriteSize
	mov r2, #0
	str r2, [sp]
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	mov r0, #1
	str r0, [sp, #0xc]
	str r2, [sp, #0x10]
	ldr r1, [r4, #0x2c]
	mov r0, r5
	mov r3, #5
	bl SpriteUnknown__InitAnimator
	mov r0, #0x80
	strh r0, [r5, #8]
	mov r0, #0x90
	mov r1, #0
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add sp, #0x14
	pop {r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Destroys the window of messages.
NONMATCH_FUNC void VSMenuNetworkMessage__Release(void)
{
#ifdef NON_MATCHING
    VSMenu *work                  = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuNetworkMessage *message = &work->networkMessage;

    if (message->tasks[0] != NULL)
        DestroyTask(message->tasks[0]);
    if (message->tasks[1] != NULL)
        DestroyTask(message->tasks[1]);

    AnimatorSprite__Release(&message->waitIcon);
    FontWindowAnimator__Release(&message->windowAnimator);
    FontAnimator__Release(&message->fontAnimator);
    FontWindow__Release(&message->fontWindow);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x93
	lsl r1, r1, #2
	add r4, r0, r1
	ldr r0, [r4, #0]
	cmp r0, #0
	beq _0216722E
	bl DestroyTask
_0216722E:
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _02167238
	bl DestroyTask
_02167238:
	mov r0, r4
	add r0, #0x14
	bl AnimatorSprite__Release
	mov r0, #0x7b
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__Release
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontAnimator__Release
	add r4, #0x78
	mov r0, r4
	bl FontWindow__Release
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the layers of the messages, and creates the tasks that show them if asked.
NONMATCH_FUNC void VSMenuNetworkMessage__Create(BOOL createTasks)
{
#ifdef NON_MATCHING
    VSMenu *work                  = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuNetworkMessage *message = &work->networkMessage;

    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1800, GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
    G2_SetBG1Priority(1);
    G2_SetBG2Priority(2);

    message->message      = VSMENU_MESSAGE_NONE;
    message->shownMessage = message->message;
    VSMenuNetworkMessage__InitFontWindow(TRUE);

    if ((createTasks & TRUE) != 0)
    {
        message->tasks[0] = TaskCreateNoWork(VSMenuNetworkMessage__Main_Idle, NULL, TASK_FLAG_NONE, 0, VSMENU_PRIORITY_MESSAGE, TASK_GROUP(0), "VSMenuMessage");
        message->tasks[1] =
            TaskCreateNoWork(VSMenuNetworkMessage__Main_Draw, NULL, TASK_FLAG_NONE, 0, VSMENU_PRIORITY_MESSAGE_DRAW, TASK_GROUP(0), "VSMenuMessage");
    }
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0xc
	mov r5, r0
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x0400000A
	mov r2, #0x93
	lsl r2, r2, #2
	add r4, r0, r2
	ldrh r3, [r1, #0]
	mov r0, #0x43
	add r2, #0xb4
	and r0, r3
	orr r0, r2
	strh r0, [r1]
	ldrh r3, [r1, #0]
	mov r2, #3
	mov r0, #1
	bic r3, r2
	orr r3, r0
	strh r3, [r1]
	ldrh r3, [r1, #2]
	bic r3, r2
	mov r2, #2
	orr r2, r3
	strh r2, [r1, #2]
	ldr r1, =0x0000FFFF
	strh r1, [r4, #0xc]
	ldrh r1, [r4, #0xc]
	strh r1, [r4, #0xe]
	bl VSMenuNetworkMessage__InitFontWindow
	mov r0, #1
	tst r0, r5
	beq _021672DA
	ldr r0, =0x00002045
	mov r1, #0
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSMenuNetworkMessage__Main_Idle
	str r1, [sp, #8]
	mov r2, r1
	mov r3, r1
	bl TaskCreate_
	mov r1, #0
	str r0, [r4]
	ldr r0, =0x00002085
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSMenuNetworkMessage__Main_Draw
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	str r0, [r4, #4]
_021672DA:
	add sp, #0xc
	pop {r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads the font of the messages and the window they are written in.
NONMATCH_FUNC void VSMenuNetworkMessage__InitFontWindow(BOOL fontMode)
{
#ifdef NON_MATCHING
    VSMenu *work                  = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuNetworkMessage *message = &work->networkMessage;
    u16 characterBaseA;
    u16 characterBaseBlock;
    s32 mappingsMode;
    u16 screenBaseA;
    u16 screenBaseBlock;

    if (message->fontMode == fontMode)
        return;

    FontWindowAnimator__Release(&message->windowAnimator);
    FontAnimator__Release(&message->fontAnimator);
    FontWindow__SetFontFile(&message->fontWindow, "/fnt/font_all.fnt", 3);
    FontAnimator__LoadFont1(&message->fontAnimator, &message->fontWindow, 0, 3, 5, 26, 17, FALSE, BACKGROUND_0, 6, 0x200);
    FontAnimator__LoadMappingsFunc(&message->fontAnimator);
    FontAnimator__LoadPaletteFunc(&message->fontAnimator);
    FontAnimator__ClearPixels(&message->fontAnimator);
    FontAnimator__LoadMPCFile(&message->fontAnimator, work->mpcText);

    // the first tile and the map of the window's layer are left empty
    GetVRAMCharacterConfig(FALSE, BACKGROUND_1, &characterBaseA, &characterBaseBlock);
    MIi_CpuClearFast(0, (u8 *)VRAMSystem__VRAM_BG[0] + (characterBaseA << 16) + (characterBaseBlock << 14) + 0x400, 0x20);
    GetVRAMTileConfig(FALSE, BACKGROUND_1, &mappingsMode, &screenBaseA, &screenBaseBlock);
    MIi_CpuClearFast(0, (u8 *)VRAMSystem__VRAM_BG[0] + (screenBaseA << 16) + (screenBaseBlock << 11), 0x800);

    FontWindowAnimator__Load2(&message->windowAnimator, &message->fontWindow, 0, 0, 3, 2, 5, 28, 18, FALSE, 1, 31, 7);
    FontWindowAnimator__SetSpritePosition(&message->windowAnimator, 0, -4);
    FontWindowAnimator__EnableFlags(&message->windowAnimator, 0x40);
    QueueUncompressedPalette((void *)FontAnimator__Palettes[1], 4, PALETTE_MODE_SPRITE, 0x50000C2);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #0x30
	mov r5, r0
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r6, r0
	mov r0, #0x93
	lsl r0, r0, #2
	add r4, r6, r0
	ldr r1, [r4, #8]
	cmp r1, r5
	bne _0216731A
	b _0216743E
_0216731A:
	sub r0, #0x60
	add r0, r4, r0
	bl FontWindowAnimator__Release
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontAnimator__Release
	mov r0, r4
	ldr r1, =aFntFontAllFnt_3_ovl03
	add r0, #0x78
	mov r2, #3
	bl FontWindow__SetFontFile
	mov r0, #5
	str r0, [sp]
	mov r0, #0x1a
	str r0, [sp, #4]
	mov r0, #0x11
	str r0, [sp, #8]
	mov r2, #0
	str r2, [sp, #0xc]
	mov r1, r4
	str r2, [sp, #0x10]
	mov r0, #6
	str r0, [sp, #0x14]
	mov r0, #2
	lsl r0, r0, #8
	str r0, [sp, #0x18]
	sub r0, #0xd8
	add r0, r4, r0
	add r1, #0x78
	mov r3, #3
	bl FontAnimator__LoadFont1
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontAnimator__LoadMappingsFunc
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontAnimator__LoadPaletteFunc
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontAnimator__ClearPixels
	mov r0, #0x4a
	lsl r0, r0, #2
	ldr r1, [r6, #0xc]
	add r0, r4, r0
	bl FontAnimator__LoadMPCFile
	add r3, sp, #0x28
	mov r0, #0
	mov r1, #1
	add r2, sp, #0x28
	add r3, #2
	bl GetVRAMCharacterConfig
	add r1, sp, #0x24
	ldrh r2, [r1, #4]
	ldrh r1, [r1, #6]
	ldr r0, =VRAMSystem__VRAM_BG
	lsl r2, r2, #0x10
	ldr r5, [r0, #0]
	lsl r1, r1, #0xe
	add r1, r2, r1
	add r2, r5, r1
	mov r1, #1
	lsl r1, r1, #0xa
	add r1, r2, r1
	mov r0, #0
	mov r2, #0x20
	bl MIi_CpuClearFast
	add r0, sp, #0x24
	add r0, #2
	str r0, [sp]
	mov r0, #0
	mov r1, #1
	add r2, sp, #0x2c
	add r3, sp, #0x24
	bl GetVRAMTileConfig
	add r1, sp, #0x24
	ldrh r2, [r1, #0]
	ldrh r1, [r1, #2]
	mov r0, #0
	lsl r2, r2, #0x10
	lsl r1, r1, #0xb
	add r1, r2, r1
	mov r2, #2
	add r1, r5, r1
	lsl r2, r2, #0xa
	bl MIi_CpuClearFast
	mov r0, #3
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #5
	str r0, [sp, #8]
	mov r0, #0x1c
	str r0, [sp, #0xc]
	mov r0, #0x12
	str r0, [sp, #0x10]
	mov r2, #0
	mov r1, r4
	str r2, [sp, #0x14]
	mov r0, #1
	str r0, [sp, #0x18]
	mov r0, #0x1f
	str r0, [sp, #0x1c]
	mov r0, #7
	str r0, [sp, #0x20]
	mov r0, #0x7b
	lsl r0, r0, #2
	add r0, r4, r0
	add r1, #0x78
	mov r3, r2
	bl FontWindowAnimator__Load2
	mov r0, #0x7b
	lsl r0, r0, #2
	mov r1, #0
	add r0, r4, r0
	sub r2, r1, #4
	bl FontWindowAnimator__SetSpritePosition
	mov r0, #0x7b
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0x40
	bl FontWindowAnimator__EnableFlags
	ldr r0, =FontAnimator__Palettes+0x00000008
	ldr r3, =0x050000C2
	mov r1, #4
	mov r2, #0
	bl QueueUncompressedPalette
_0216743E:
	add sp, #0x30
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The command of a message that asks for the icon of waiting.
NONMATCH_FUNC void VSMenuNetworkMessage__MessageCallback(u32 type, FontAnimator *animator, void *context)
{
#ifdef NON_MATCHING
    VSMenuNetworkMessage *message = (VSMenuNetworkMessage *)context;

    if (type == MESSAGE_COMMAND_WAIT_ICON)
        message->showWaitIcon = TRUE;
#else
    // clang-format off
	cmp r0, #0xa
	bne _02167460
	mov r0, #1
	str r0, [r2, #0x10]
_02167460:
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the column of buttons.
NONMATCH_FUNC void VSMenu__InitButtonList(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    MenuButtonList__Init(&work->buttonList, TRUE, 1, 0);
    MenuButtonList__SetArea(&work->buttonList, BUTTONS_LEFT, BUTTONS4_TOP, BUTTONS_RIGHT, BUTTONS4_BOTTOM);
    MenuButtonList__SetSprite(&work->buttonList, MENUBUTTONLIST_SPRITE_CURSOR, work->sprButtonCursor, 0, 2, 8, 8);
    MenuButtonList__SetSprite(&work->buttonList, MENUBUTTONLIST_SPRITE_SHADOW, work->sprButtonShadow, 1, 1, 0, 0);
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0xc
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #1
	ldr r5, =0x0000091C
	mov r4, r0
	add r0, r4, r5
	mov r2, r1
	mov r3, #0
	bl MenuButtonList__Init
	mov r1, #0x30
	mov r0, #0x80
	str r0, [sp]
	add r0, r4, r5
	mov r2, r1
	mov r3, r1
	bl MenuButtonList__SetArea
	mov r0, #2
	str r0, [sp]
	mov r0, #8
	str r0, [sp, #4]
	str r0, [sp, #8]
	ldr r2, [r4, #0x1c]
	add r0, r4, r5
	mov r1, #1
	mov r3, #0
	bl MenuButtonList__SetSprite
	mov r3, #1
	str r3, [sp]
	mov r0, #0
	str r0, [sp, #4]
	str r0, [sp, #8]
	ldr r2, [r4, #0x18]
	add r0, r4, r5
	mov r1, #2
	bl MenuButtonList__SetSprite
	add sp, #0xc
	pop {r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Destroys it.
NONMATCH_FUNC void VSMenu__ReleaseButtonList(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    MenuButtonList__Release(&work->buttonList);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x0000091C
	add r0, r0, r1
	bl MenuButtonList__Release
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The back button: pressed and let go as the pen goes in and out of it, and what it does when it is taken.
NONMATCH_FUNC void VSMenuBackButton__TouchCallback(TouchAreaResponse *response, TouchArea *area, void *userData)
{
#ifdef NON_MATCHING
    VSMenuBackButton *button = (VSMenuBackButton *)userData;
    u32 areaFlags            = area->responseFlags;
    AnimatorSprite *animator = &button->animator;

    switch (response->flags)
    {
        case TOUCHAREA_RESPONSE_ENTERED_AREA_2:
            if ((areaFlags & TOUCHAREA_RESPONSE_CHECK_RECT2) == 0)
                AnimatorSprite__SetAnimation(animator, 1);
            break;

        case TOUCHAREA_RESPONSE_20000:
            if ((areaFlags & TOUCHAREA_RESPONSE_CHECK_RECT2) == 0)
                AnimatorSprite__SetAnimation(animator, 0);
            break;

        case TOUCHAREA_RESPONSE_40000:
            if (button->callback != NULL)
                button->callback(button->context);
            break;
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r4, #1
	ldr r3, [r1, #0x14]
	mov r1, r2
	ldr r5, [r0, #0]
	lsl r4, r4, #0x10
	add r1, #0x64
	cmp r5, r4
	beq _02167504
	lsl r0, r4, #1
	cmp r5, r0
	beq _02167514
	lsl r0, r4, #2
	cmp r5, r0
	beq _02167524
	pop {r3, r4, r5, pc}
_02167504:
	lsr r0, r4, #5
	tst r0, r3
	bne _0216752E
	mov r0, r1
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	pop {r3, r4, r5, pc}
_02167514:
	lsr r0, r4, #5
	tst r0, r3
	bne _0216752E
	mov r0, r1
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	pop {r3, r4, r5, pc}
_02167524:
	ldr r1, [r2, #0xc]
	cmp r1, #0
	beq _0216752E
	ldr r0, [r2, #0x10]
	blx r1
_0216752E:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// What the column of buttons does: the back button while the player chooses, the sounds, and going back.
NONMATCH_FUNC void VSMenu__ButtonListCallback(MenuButtonListEvent event, MenuButtonList *list, void *arg)
{
#ifdef NON_MATCHING
    switch (event)
    {
        case MENUBUTTONLIST_EVENT_OPENED:
            VSMenu__SetTouchCallback((TouchAreaCallback)VSMenu__CancelButtonList, list);
            return;

        case MENUBUTTONLIST_EVENT_CLOSED_BACK:
            SetTaskMainEvent(VSMenu__Singleton, (TaskMain)arg);
            break;

        case MENUBUTTONLIST_EVENT_CHOSEN:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
            break;

        case MENUBUTTONLIST_EVENT_BACK:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);
            break;

        case MENUBUTTONLIST_EVENT_MOVED:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
            return;

        default:
            return;
    }

    ClearTexts();
    VSMenu__SetTouchCallback(NULL, NULL);
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #6
	bhi _02167590
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02167542:
	.hword _02167550 - _02167542 - 2
	.hword _02167564 - _02167542 - 2
	.hword _02167590 - _02167542 - 2
	.hword _0216756C - _02167542 - 2
	.hword _02167590 - _02167542 - 2
	.hword _02167558 - _02167542 - 2
	.hword _02167574 - _02167542 - 2
_02167550:
	ldr r0, =VSMenu__CancelButtonList
	bl VSMenu__SetTouchCallback
	pop {r3, pc}
_02167558:
	ldr r0, =VSMenu__Singleton
	mov r1, r2
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	b _0216757C
_02167564:
	mov r0, #0
	bl PlaySysMenuNavSfx
	b _0216757C
_0216756C:
	mov r0, #1
	bl PlaySysMenuNavSfx
	b _0216757C
_02167574:
	mov r0, #2
	bl PlaySysMenuNavSfx
	pop {r3, pc}
_0216757C:
	ldr r0, =0x0000FFFF
	bl VSMenu__Func_21667F0
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	mov r0, #0
	mov r1, r0
	bl VSMenu__SetTouchCallback
_02167590:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// What a button does: its message while it is selected, and its screen once the column has closed.
NONMATCH_FUNC void VSMenu__ButtonCallback(MenuButtonEvent event, MenuButton *button, void *arg)
{
#ifdef NON_MATCHING
    VSMenuButtonAction *action = (VSMenuButtonAction *)arg;

    switch (event)
    {
        case MENUBUTTON_EVENT_SELECTED:
            VSMenu__SetNetworkMessageSequence(action->message);
            break;

        case MENUBUTTON_EVENT_CHOSEN:
            VSMenu__Func_21667F0(VSMENU_TITLE_NONE);
            break;

        case MENUBUTTON_EVENT_CLOSED:
            SetTaskMainEvent(VSMenu__Singleton, action->state);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #0
	beq _021675B0
	cmp r0, #2
	beq _021675B8
	cmp r0, #4
	beq _021675C0
	pop {r3, pc}
_021675B0:
	ldrh r0, [r2, #4]
	bl VSMenu__SetNetworkMessageSequence
	pop {r3, pc}
_021675B8:
	ldr r0, =0x0000FFFF
	bl VSMenu__Func_21667F0
	pop {r3, pc}
_021675C0:
	ldr r0, =VSMenu__Singleton
	ldr r1, [r2, #0]
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The back button of a column of buttons.
NONMATCH_FUNC void VSMenu__CancelButtonList(MenuButtonList *list)
{
#ifdef NON_MATCHING
    MenuButtonList__Cancel(list, list->flags);
#else
    // clang-format off
	ldr r1, =0x000007D4
	ldr r3, =MenuButtonList__Cancel
	ldr r1, [r0, r1]
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The back button of the top menu: to the hub.
NONMATCH_FUNC void VSMenu__BackToHub(void)
{
#ifdef NON_MATCHING
    VSMenu__ChangeEvent(0);
#else
    // clang-format off
	ldr r3, =VSMenu__ChangeEvent
	mov r0, #0
	bx r3
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The top menu: wireless play, DS download play, Nintendo Wi-Fi Connection and records.
NONMATCH_FUNC void VSMenu__Main_OpenTopMenu(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__Func_21667F0(VSMENU_TITLE_TOP);
    MenuButtonList__RemoveButtons(&work->buttonList);
    MenuButtonList__SetArea(&work->buttonList, BUTTONS_LEFT, BUTTONS4_TOP, BUTTONS_RIGHT, BUTTONS4_BOTTOM);
    AddButton(work, 0x15, 0x13, 0x14, 5, ACTION_WIRELESS);
    AddButton(work, 0x18, 0x16, 0x17, 6, ACTION_DOWNLOADPLAY);
    AddButton(work, 0x1B, 0x19, 0x1A, 7, ACTION_WIFI);
    AddButton(work, 0x1E, 0x1C, 0x1D, 8, ACTION_RECORDS);
    OpenButtons(work, VSMenu__BackToHub);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #0x20
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r5, =0x0000091C
	mov r0, #0
	bl VSMenu__Func_21667F0
	add r0, r4, r5
	bl MenuButtonList__RemoveButtons
	mov r1, #0x30
	mov r0, #0x80
	str r0, [sp]
	add r0, r4, r5
	mov r2, r1
	mov r3, r1
	bl MenuButtonList__SetArea
	mov r0, #0x14
	str r0, [sp]
	mov r0, #5
	str r0, [sp, #4]
	sub r0, r0, #6
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x15
	str r0, [sp, #0x18]
	ldr r0, =VSMenu__sButtonActions
	mov r3, #0x13
	str r0, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	add r0, r4, r5
	bl MenuButtonList__AddButton
	mov r1, #0x17
	str r1, [sp]
	mov r0, #6
	str r0, [sp, #4]
	sub r0, r0, #7
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	ldr r0, =VSMenu__ButtonCallback
	str r1, [sp, #0x14]
	str r0, [sp, #0x18]
	ldr r0, =0x0217DFF4
	mov r2, #0x18
	str r0, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	add r0, r4, r5
	mov r3, #0x16
	bl MenuButtonList__AddButton
	mov r0, #0x1a
	str r0, [sp]
	mov r0, #7
	str r0, [sp, #4]
	sub r0, #8
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x1b
	str r0, [sp, #0x18]
	ldr r0, =0x0217DFFC
	mov r3, #0x19
	str r0, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	add r0, r4, r5
	bl MenuButtonList__AddButton
	mov r0, #0x1d
	str r0, [sp]
	mov r0, #8
	str r0, [sp, #4]
	sub r0, #9
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x1e
	str r0, [sp, #0x18]
	ldr r0, =0x0217E004
	mov r3, #0x1c
	str r0, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	add r0, r4, r5
	bl MenuButtonList__AddButton
	ldr r0, =VSMenu__BackToHub
	mov r1, #0
	str r0, [sp]
	ldr r3, =VSMenu__ButtonListCallback
	add r0, r4, r5
	mov r2, r1
	bl MenuButtonList__Open
	ldr r0, =VSMenu__Main_ChooseButton
	bl SetCurrentTaskMainEvent
	add sp, #0x20
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The menu of Nintendo Wi-Fi Connection. Online play only.
NONMATCH_FUNC void VSMenu__Main_OpenWiFiMenu(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);
    u16 button;

    VSMenu__Func_21667F0(VSMENU_TITLE_WIFI);
    MenuButtonList__RemoveButtons(&work->buttonList);
    MenuButtonList__SetArea(&work->buttonList, BUTTONS_LEFT, BUTTONS4_TOP, BUTTONS_RIGHT, BUTTONS4_BOTTOM);
    button = AddButton(work, 0x27, 0x25, 0x26, 5, ACTION_WIFI_CONNECT);
    MenuButtonList__SetButtonMovingSprite(&work->buttonList, button, work->sprWiFiIcons, 0, 4, ICON_X, ICON_Y);
    MenuButtonList__SetButtonStillSprite(&work->buttonList, button, work->sprWiFiIcons, 5, 3, ICON_X, ICON_Y);
    AddButton(work, 0x2A, 0x28, 0x29, 6, ACTION_WIFI_FRIENDS);
    button = AddButton(work, 0x2D, 0x2B, 0x2C, 7, ACTION_WIFI_SETTINGS);
    MenuButtonList__SetButtonMovingSprite(&work->buttonList, button, work->sprWiFiIcons, 0, 4, ICON_X, ICON_Y);
    MenuButtonList__SetButtonStillSprite(&work->buttonList, button, work->sprWiFiIcons, 5, 3, ICON_X, ICON_Y);
    OpenButtons(work, VSMenu__Main_OpenTopMenu);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #0x20
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r5, r0
	ldr r4, =0x0000091C
	mov r0, #4
	bl VSMenu__Func_21667F0
	add r0, r5, r4
	bl MenuButtonList__RemoveButtons
	mov r1, #0x30
	mov r0, #0x80
	str r0, [sp]
	add r0, r5, r4
	mov r2, r1
	mov r3, r1
	bl MenuButtonList__SetArea
	mov r0, #0x26
	str r0, [sp]
	mov r0, #5
	str r0, [sp, #4]
	sub r0, r0, #6
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x27
	str r0, [sp, #0x18]
	ldr r0, =0x0217E00C
	mov r3, #0x25
	str r0, [sp, #0x1c]
	ldr r1, [r5, #0x14]
	add r0, r5, r4
	bl MenuButtonList__AddButton
	mov r6, r0
	mov r0, #4
	str r0, [sp]
	mov r0, #0xaa
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r2, [r5, #0x24]
	add r0, r5, r4
	mov r1, r6
	mov r3, #0
	bl MenuButtonList__SetButtonMovingSprite
	mov r0, #3
	str r0, [sp]
	mov r0, #0xaa
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r2, [r5, #0x24]
	add r0, r5, r4
	mov r1, r6
	mov r3, #5
	bl MenuButtonList__SetButtonStillSprite
	mov r0, #0x29
	str r0, [sp]
	mov r0, #6
	str r0, [sp, #4]
	sub r0, r0, #7
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x2a
	str r0, [sp, #0x18]
	ldr r0, =0x0217E014
	mov r3, #0x28
	str r0, [sp, #0x1c]
	ldr r1, [r5, #0x14]
	add r0, r5, r4
	bl MenuButtonList__AddButton
	mov r0, #0x2c
	str r0, [sp]
	mov r0, #7
	str r0, [sp, #4]
	sub r0, #8
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x2d
	str r0, [sp, #0x18]
	ldr r0, =0x0217E01C
	mov r3, #0x2b
	str r0, [sp, #0x1c]
	ldr r1, [r5, #0x14]
	add r0, r5, r4
	bl MenuButtonList__AddButton
	mov r6, r0
	mov r0, #4
	str r0, [sp]
	mov r0, #0xaa
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r2, [r5, #0x24]
	add r0, r5, r4
	mov r1, r6
	mov r3, #0
	bl MenuButtonList__SetButtonMovingSprite
	mov r0, #3
	str r0, [sp]
	mov r0, #0xaa
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r2, [r5, #0x24]
	add r0, r5, r4
	mov r1, r6
	mov r3, #5
	bl MenuButtonList__SetButtonStillSprite
	ldr r0, =VSMenu__Main_OpenTopMenu
	mov r1, #0
	str r0, [sp]
	ldr r3, =VSMenu__ButtonListCallback
	add r0, r5, r4
	mov r2, r1
	bl MenuButtonList__Open
	ldr r0, =VSMenu__Main_ChooseButton
	bl SetCurrentTaskMainEvent
	add sp, #0x20
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The menu of friends: the roster, another's friend code and one's own. Online play only.
NONMATCH_FUNC void VSMenu__Main_OpenFriendMenu(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__Func_21667F0(VSMENU_TITLE_FRIENDS);
    MenuButtonList__RemoveButtons(&work->buttonList);
    MenuButtonList__SetArea(&work->buttonList, BUTTONS_LEFT, BUTTONS4_TOP, BUTTONS_RIGHT, BUTTONS4_BOTTOM);
    AddButton(work, 0x21, 0x1F, 0x20, 5, ACTION_FRIEND_ROSTER);
    AddButton(work, 0x36, 0x34, 0x35, 6, ACTION_FRIEND_REGISTER);
    AddButton(work, 0x39, 0x37, 0x38, 7, ACTION_FRIEND_OWN_CODE);
    OpenButtons(work, VSMenu__Main_OpenWiFiMenu);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #0x20
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r5, =0x0000091C
	mov r0, #2
	bl VSMenu__Func_21667F0
	add r0, r4, r5
	bl MenuButtonList__RemoveButtons
	mov r1, #0x30
	mov r0, #0x80
	str r0, [sp]
	add r0, r4, r5
	mov r2, r1
	mov r3, r1
	bl MenuButtonList__SetArea
	mov r0, #0x20
	str r0, [sp]
	mov r0, #5
	str r0, [sp, #4]
	sub r0, r0, #6
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x21
	str r0, [sp, #0x18]
	ldr r0, =0x0217E024
	mov r3, #0x1f
	str r0, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	add r0, r4, r5
	bl MenuButtonList__AddButton
	mov r0, #0x35
	str r0, [sp]
	mov r0, #6
	str r0, [sp, #4]
	sub r0, r0, #7
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x36
	str r0, [sp, #0x18]
	ldr r0, =0x0217E02C
	mov r3, #0x34
	str r0, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	add r0, r4, r5
	bl MenuButtonList__AddButton
	mov r0, #0x38
	str r0, [sp]
	mov r0, #7
	str r0, [sp, #4]
	sub r0, #8
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x39
	str r0, [sp, #0x18]
	ldr r0, =0x0217E034
	mov r3, #0x37
	str r0, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	add r0, r4, r5
	bl MenuButtonList__AddButton
	ldr r0, =VSMenu__Main_OpenWiFiMenu
	mov r1, #0
	str r0, [sp]
	ldr r3, =VSMenu__ButtonListCallback
	add r0, r4, r5
	mov r2, r1
	bl MenuButtonList__Open
	ldr r0, =VSMenu__Main_ChooseButton
	bl SetCurrentTaskMainEvent
	add sp, #0x20
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Runs the column of buttons until one is taken.
NONMATCH_FUNC void VSMenu__Main_ChooseButton(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            work->buttonList.backKeys = work->buttonList.chooseKeys = 0;
            SetTaskMainEvent(VSMenu__Singleton, VSMenu__Main_FadeToNetworkError);
            return;

        case VSROOMMANAGER_STATUS_25:
            work->buttonList.backKeys = work->buttonList.chooseKeys = 0;
            SetTaskMainEvent(VSMenu__Singleton, VSMenu__Main_FadeToSaveError);
            break;

        case VSROOMMANAGER_STATUS_17:
        case VSROOMMANAGER_STATUS_22:
            break;
    }

    MenuButtonList__Process(&work->buttonList);
    MenuButtonList__Draw(&work->buttonList);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0x11
	bgt _0216796C
	bge _021679AA
	cmp r0, #0
	beq _0216797C
	b _021679AA
_0216796C:
	cmp r0, #0x19
	bgt _021679AA
	cmp r0, #0x16
	blt _021679AA
	beq _021679AA
	cmp r0, #0x19
	beq _02167994
	b _021679AA
_0216797C:
	ldr r0, =0x00001148
	mov r1, #0
	str r1, [r4, r0]
	ldr r1, [r4, r0]
	add r0, r0, #4
	str r1, [r4, r0]
	ldr r0, =VSMenu__Singleton
	ldr r1, =VSMenu__Main_FadeToNetworkError
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	pop {r4, pc}
_02167994:
	ldr r0, =0x00001148
	mov r1, #0
	str r1, [r4, r0]
	ldr r1, [r4, r0]
	add r0, r0, #4
	str r1, [r4, r0]
	ldr r0, =VSMenu__Singleton
	ldr r1, =VSMenu__Main_FadeToSaveError
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
_021679AA:
	ldr r0, =0x0000091C
	add r0, r4, r0
	bl MenuButtonList__Process
	ldr r0, =0x0000091C
	add r0, r4, r0
	bl MenuButtonList__Draw
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Fades out on the way to the hub.
NONMATCH_FUNC void VSMenu__Main_GotoHubMenu(void)
{
#ifdef NON_MATCHING
    CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FLOAT_TO_FX32(1.0));
    VSMenu__SetBackgroundScroll(VSMENU_BACKGROUND_BOTH);
    SetCurrentTaskMainEvent(VSMenu__Main_LeaveMenu);
#else
    // clang-format off
	push {r3, lr}
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
	mov r0, #3
	bl VSMenu__SetBackgroundScroll
	ldr r0, =VSMenu__Main_LeaveMenu
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Leaves once the screen has faded.
NONMATCH_FUNC void VSMenu__Main_LeaveMenu(void)
{
#ifdef NON_MATCHING
    if (IsDrawFadeTaskFinished())
    {
        DestroyDrawFadeTask();
        VSMenu__Destroy(VSMenu__Singleton);
        NextSysEvent();
        DestroyCurrentTask();
    }
#else
    // clang-format off
	push {r3, lr}
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _02167A0A
	bl DestroyDrawFadeTask
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl VSMenu__Destroy
	bl NextSysEvent
	bl DestroyCurrentTask
_02167A0A:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The records of the matches.
NONMATCH_FUNC void VSMenu__Main_OpenRecords(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__Func_21667F0(VSMENU_TITLE_RECORDS);
    CreateVSRecordsMenuFromHandle(&work->records);
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitRecords);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0xa
	bl VSMenu__Func_21667F0
	ldr r0, =0x00001874
	mov r1, #0
	add r0, r4, r0
	bl CreateVSRecordsMenuFromHandle
	ldr r0, =VSMenu__Main_AwaitRecords
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the screen of records to end.
NONMATCH_FUNC void VSMenu__Main_AwaitRecords(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    if (CheckVSRecordsMenuHandleTaskActive(&work->records))
        SetCurrentTaskMainEvent(VSMenu__Main_OpenTopMenu);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00001874
	add r0, r0, r1
	bl CheckVSRecordsMenuHandleTaskActive
	cmp r0, #0
	beq _02167A5C
	ldr r0, =VSMenu__Main_OpenTopMenu
	bl SetCurrentTaskMainEvent
_02167A5C:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Wireless play: make a room or look for one.
NONMATCH_FUNC void VSMenu__Main_OpenWirelessMenu(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);
    u16 button;

    VSMenu__Func_21667F0(VSMENU_TITLE_WIRELESS);
    MenuButtonList__RemoveButtons(&work->buttonList);
    MenuButtonList__SetArea(&work->buttonList, BUTTONS_LEFT, BUTTONS2_TOP, BUTTONS_RIGHT, BUTTONS2_BOTTOM);
    AddButton(work, 0x3C, 0x3A, 0x3B, 5, ACTION_HOST);
    button = AddButton(work, 0x3F, 0x3D, 0x3E, 6, ACTION_SEARCH_ROOMS);
    MenuButtonList__SetButtonMovingSprite(&work->buttonList, button, work->sprWirelessIcons, 0, 3, ICON_X, ICON_Y);
    MenuButtonList__SetButtonStillSprite(&work->buttonList, button, work->sprWirelessIcons, 5, 3, ICON_X, ICON_Y);
    OpenButtons(work, VSMenu__Main_OpenTopMenu);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #0x20
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r5, r0
	ldr r4, =0x0000091C
	mov r0, #0xf
	bl VSMenu__Func_21667F0
	add r0, r5, r4
	bl MenuButtonList__RemoveButtons
	mov r0, #0x70
	mov r1, #0x30
	str r0, [sp]
	add r0, r5, r4
	mov r2, #0x40
	mov r3, r1
	bl MenuButtonList__SetArea
	mov r0, #0x3b
	str r0, [sp]
	mov r0, #5
	str r0, [sp, #4]
	sub r0, r0, #6
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x3c
	str r0, [sp, #0x18]
	ldr r0, =0x0217E06C
	mov r3, #0x3a
	str r0, [sp, #0x1c]
	ldr r1, [r5, #0x14]
	add r0, r5, r4
	bl MenuButtonList__AddButton
	mov r0, #0x3e
	str r0, [sp]
	mov r0, #6
	str r0, [sp, #4]
	sub r0, r0, #7
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x3f
	str r0, [sp, #0x18]
	ldr r0, =0x0217E084
	mov r3, #0x3d
	str r0, [sp, #0x1c]
	ldr r1, [r5, #0x14]
	add r0, r5, r4
	bl MenuButtonList__AddButton
	mov r6, r0
	mov r0, #3
	str r0, [sp]
	mov r0, #0xaa
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r2, [r5, #0x20]
	add r0, r5, r4
	mov r1, r6
	mov r3, #0
	bl MenuButtonList__SetButtonMovingSprite
	mov r0, #3
	str r0, [sp]
	mov r0, #0xaa
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r2, [r5, #0x20]
	add r0, r5, r4
	mov r1, r6
	mov r3, #5
	bl MenuButtonList__SetButtonStillSprite
	ldr r0, =VSMenu__Main_OpenTopMenu
	mov r1, #0
	str r0, [sp]
	ldr r3, =VSMenu__ButtonListCallback
	add r0, r5, r4
	mov r2, r1
	bl MenuButtonList__Open
	ldr r0, =VSMenu__Main_ChooseButton
	bl SetCurrentTaskMainEvent
	add sp, #0x20
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The mode of the room to make: race or ring battle.
NONMATCH_FUNC void VSMenu__Main_OpenHostModeMenu(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);
    u16 button;

    VSMenu__Func_21667F0(VSMENU_TITLE_MODE);
    MenuButtonList__RemoveButtons(&work->buttonList);
    MenuButtonList__SetArea(&work->buttonList, BUTTONS_LEFT, BUTTONS2_TOP, BUTTONS_RIGHT, BUTTONS2_BOTTOM);
    button = AddButton(work, 0x42, 0x40, 0x41, 5, ACTION_HOST_RACE);
    MenuButtonList__SetButtonMovingSprite(&work->buttonList, button, work->sprWirelessIcons, 0, 3, ICON_X, ICON_Y);
    MenuButtonList__SetButtonStillSprite(&work->buttonList, button, work->sprWirelessIcons, 5, 3, ICON_X, ICON_Y);
    button = AddButton(work, 0x45, 0x43, 0x44, 6, ACTION_HOST_RING_BATTLE);
    MenuButtonList__SetButtonMovingSprite(&work->buttonList, button, work->sprWirelessIcons, 0, 3, ICON_X, ICON_Y);
    MenuButtonList__SetButtonStillSprite(&work->buttonList, button, work->sprWirelessIcons, 5, 3, ICON_X, ICON_Y);
    OpenButtons(work, VSMenu__Main_OpenWirelessMenu);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #0x20
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r5, r0
	ldr r4, =0x0000091C
	mov r0, #0xb
	bl VSMenu__Func_21667F0
	add r0, r5, r4
	bl MenuButtonList__RemoveButtons
	mov r0, #0x70
	mov r1, #0x30
	str r0, [sp]
	add r0, r5, r4
	mov r2, #0x40
	mov r3, r1
	bl MenuButtonList__SetArea
	mov r0, #0x41
	str r0, [sp]
	mov r0, #5
	str r0, [sp, #4]
	sub r0, r0, #6
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x42
	str r0, [sp, #0x18]
	ldr r0, =0x0217E074
	mov r3, #0x40
	str r0, [sp, #0x1c]
	ldr r1, [r5, #0x14]
	add r0, r5, r4
	bl MenuButtonList__AddButton
	mov r6, r0
	mov r0, #3
	str r0, [sp]
	mov r0, #0xaa
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r2, [r5, #0x20]
	add r0, r5, r4
	mov r1, r6
	mov r3, #0
	bl MenuButtonList__SetButtonMovingSprite
	mov r0, #3
	str r0, [sp]
	mov r0, #0xaa
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r2, [r5, #0x20]
	add r0, r5, r4
	mov r1, r6
	mov r3, #5
	bl MenuButtonList__SetButtonStillSprite
	mov r0, #0x44
	str r0, [sp]
	mov r0, #6
	str r0, [sp, #4]
	sub r0, r0, #7
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x45
	str r0, [sp, #0x18]
	ldr r0, =0x0217E07C
	mov r3, #0x43
	str r0, [sp, #0x1c]
	ldr r1, [r5, #0x14]
	add r0, r5, r4
	bl MenuButtonList__AddButton
	mov r6, r0
	mov r0, #3
	str r0, [sp]
	mov r0, #0xaa
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r2, [r5, #0x20]
	add r0, r5, r4
	mov r1, r6
	mov r3, #0
	bl MenuButtonList__SetButtonMovingSprite
	mov r0, #3
	str r0, [sp]
	mov r0, #0xaa
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r2, [r5, #0x20]
	add r0, r5, r4
	mov r1, r6
	mov r3, #5
	bl MenuButtonList__SetButtonStillSprite
	ldr r0, =VSMenu__Main_OpenWirelessMenu
	mov r1, #0
	str r0, [sp]
	ldr r3, =VSMenu__ButtonListCallback
	add r0, r5, r4
	mov r2, r1
	bl MenuButtonList__Open
	ldr r0, =VSMenu__Main_ChooseButton
	bl SetCurrentTaskMainEvent
	add sp, #0x20
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Makes a room for a race.
NONMATCH_FUNC void VSMenu__Main_HostRace(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__Func_21667F0(VSMENU_TITLE_RACE);
    LockScreen(CONNECTION_MODE_WIRELESS);
    VSConnectionMenu__Create(work->connectionMenu, VSCONNECTION_HOST_ROOM);
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitWirelessMatch);
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0xc
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x11
	bl VSMenu__Func_21667F0
	mov r0, #1
	bl RenderCore_DisableSoftReset
	mov r0, #1
	bl RenderCore_SetNextFoldMode
	mov r0, #0
	str r0, [sp]
	mov r1, #0xe4
	str r1, [sp, #4]
	mov r1, #0xa6
	str r1, [sp, #8]
	mov r1, r0
	mov r2, #0xb
	mov r3, #1
	bl CreateConnectionStatusIcon
	ldr r0, =0x00000918
	mov r1, #2
	ldr r0, [r4, r0]
	lsl r1, r1, #0xe
	bl VSConnectionMenu__Create
	ldr r0, =VSMenu__Main_AwaitWirelessMatch
	bl SetCurrentTaskMainEvent
	add sp, #0xc
	pop {r3, r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Makes a room for a ring battle.
NONMATCH_FUNC void VSMenu__Main_HostRingBattle(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__Func_21667F0(VSMENU_TITLE_RING_BATTLE);
    LockScreen(CONNECTION_MODE_WIRELESS);
    VSConnectionMenu__Create(work->connectionMenu, VSCONNECTION_HOST_ROOM | VSCONNECTION_RING_BATTLE);
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitWirelessMatch);
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0xc
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x12
	bl VSMenu__Func_21667F0
	mov r0, #1
	bl RenderCore_DisableSoftReset
	mov r0, #1
	bl RenderCore_SetNextFoldMode
	mov r0, #0
	str r0, [sp]
	mov r1, #0xe4
	str r1, [sp, #4]
	mov r1, #0xa6
	str r1, [sp, #8]
	mov r1, r0
	mov r2, #0xb
	mov r3, #1
	bl CreateConnectionStatusIcon
	ldr r0, =0x00000918
	ldr r1, =0x00008004
	ldr r0, [r4, r0]
	bl VSConnectionMenu__Create
	ldr r0, =VSMenu__Main_AwaitWirelessMatch
	bl SetCurrentTaskMainEvent
	add sp, #0xc
	pop {r3, r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Looks for a room to join.
NONMATCH_FUNC void VSMenu__Main_SearchRooms(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__Func_21667F0(VSMENU_TITLE_WIRELESS);
    LockScreen(CONNECTION_MODE_WIRELESS);
    VSConnectionMenu__Create(work->connectionMenu, VSCONNECTION_HOST_ROOM | VSCONNECTION_SEARCH_ROOMS);
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitWirelessMatch);
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0xc
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0xf
	bl VSMenu__Func_21667F0
	mov r0, #1
	bl RenderCore_DisableSoftReset
	mov r0, #1
	bl RenderCore_SetNextFoldMode
	mov r0, #0
	str r0, [sp]
	mov r1, #0xe4
	str r1, [sp, #4]
	mov r1, #0xa6
	str r1, [sp, #8]
	mov r1, r0
	mov r2, #0xb
	mov r3, #1
	bl CreateConnectionStatusIcon
	ldr r0, =0x00000918
	mov r1, #0x81
	ldr r0, [r4, r0]
	lsl r1, r1, #8
	bl VSConnectionMenu__Create
	ldr r0, =VSMenu__Main_AwaitWirelessMatch
	bl SetCurrentTaskMainEvent
	add sp, #0xc
	pop {r3, r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the wireless match to be made or given up.
NONMATCH_FUNC void VSMenu__Main_AwaitWirelessMatch(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);
    u32 flags;

    if (!VSConnectionMenu__IsFinished(work->connectionMenu))
        return;

    switch (VSConnectionMenu__GetResult(work->connectionMenu))
    {
        case VSCONNECTION_RESULT_MATCHED:
            VSMenu__ChangeEvent(1);
            break;

        case VSCONNECTION_RESULT_CANCELED:
            flags = VSConnectionMenu__GetFlags(work->connectionMenu);
            UnlockScreen();

            if ((flags & VSCONNECTION_SEARCH_ROOMS) != 0)
                SetCurrentTaskMainEvent(VSMenu__Main_OpenWirelessMenu);
            else
                SetCurrentTaskMainEvent(VSMenu__Main_OpenHostModeMenu);
            break;

        case VSCONNECTION_RESULT_NETWORK_ERROR:
            SetCurrentTaskMainEvent(VSMenu__Main_FadeToNetworkError);
            break;

        case VSCONNECTION_RESULT_SAVE_ERROR:
            SetCurrentTaskMainEvent(VSMenu__Main_FadeToSaveError);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =0x00000918
	ldr r0, [r4, r0]
	bl VSConnectionMenu__IsFinished
	cmp r0, #0
	beq _02167E0E
	ldr r0, =0x00000918
	ldr r0, [r4, r0]
	bl VSConnectionMenu__GetResult
	cmp r0, #4
	bhi _02167E0E
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02167DBC:
	.hword _02167E0E - _02167DBC - 2
	.hword _02167DC6 - _02167DBC - 2
	.hword _02167DCE - _02167DBC - 2
	.hword _02167E00 - _02167DBC - 2
	.hword _02167E08 - _02167DBC - 2
_02167DC6:
	mov r0, #1
	bl VSMenu__ChangeEvent
	pop {r4, pc}
_02167DCE:
	ldr r0, =0x00000918
	ldr r0, [r4, r0]
	bl VSConnectionMenu__GetFlags
	mov r4, r0
	mov r0, #0
	bl RenderCore_DisableSoftReset
	mov r0, #0
	bl RenderCore_SetNextFoldMode
	bl DestroyConnectionStatusIcon
	mov r0, #1
	lsl r0, r0, #8
	tst r0, r4
	bne _02167DF8
	ldr r0, =VSMenu__Main_OpenHostModeMenu
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_02167DF8:
	ldr r0, =VSMenu__Main_OpenWirelessMenu
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_02167E00:
	ldr r0, =VSMenu__Main_FadeToNetworkError
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_02167E08:
	ldr r0, =VSMenu__Main_FadeToSaveError
	bl SetCurrentTaskMainEvent
_02167E0E:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The mode of a game by DS download play: race or ring battle.
NONMATCH_FUNC void VSMenu__Main_OpenDownloadPlayModeMenu(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);
    u16 button;

    VSMenu__Func_21667F0(VSMENU_TITLE_MODE);
    MenuButtonList__RemoveButtons(&work->buttonList);
    MenuButtonList__SetArea(&work->buttonList, BUTTONS_LEFT, BUTTONS2_TOP, BUTTONS_RIGHT, BUTTONS2_BOTTOM);
    button = AddButton(work, 0x42, 0x40, 0x41, 5, ACTION_DOWNLOADPLAY_RACE);
    MenuButtonList__SetButtonMovingSprite(&work->buttonList, button, work->sprWirelessIcons, 0, 3, ICON_X, ICON_Y);
    MenuButtonList__SetButtonStillSprite(&work->buttonList, button, work->sprWirelessIcons, 5, 3, ICON_X, ICON_Y);
    button = AddButton(work, 0x45, 0x43, 0x44, 6, ACTION_DOWNLOADPLAY_RING_BATTLE);
    MenuButtonList__SetButtonMovingSprite(&work->buttonList, button, work->sprWirelessIcons, 0, 3, ICON_X, ICON_Y);
    MenuButtonList__SetButtonStillSprite(&work->buttonList, button, work->sprWirelessIcons, 5, 3, ICON_X, ICON_Y);
    OpenButtons(work, VSMenu__Main_OpenTopMenu);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #0x20
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r5, r0
	ldr r4, =0x0000091C
	mov r0, #0xb
	bl VSMenu__Func_21667F0
	add r0, r5, r4
	bl MenuButtonList__RemoveButtons
	mov r0, #0x70
	mov r1, #0x30
	str r0, [sp]
	add r0, r5, r4
	mov r2, #0x40
	mov r3, r1
	bl MenuButtonList__SetArea
	mov r0, #0x41
	str r0, [sp]
	mov r0, #5
	str r0, [sp, #4]
	sub r0, r0, #6
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x42
	str r0, [sp, #0x18]
	ldr r0, =0x0217E08C
	mov r3, #0x40
	str r0, [sp, #0x1c]
	ldr r1, [r5, #0x14]
	add r0, r5, r4
	bl MenuButtonList__AddButton
	mov r6, r0
	mov r0, #3
	str r0, [sp]
	mov r0, #0xaa
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r2, [r5, #0x20]
	add r0, r5, r4
	mov r1, r6
	mov r3, #0
	bl MenuButtonList__SetButtonMovingSprite
	mov r0, #3
	str r0, [sp]
	mov r0, #0xaa
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r2, [r5, #0x20]
	add r0, r5, r4
	mov r1, r6
	mov r3, #5
	bl MenuButtonList__SetButtonStillSprite
	mov r0, #0x44
	str r0, [sp]
	mov r0, #6
	str r0, [sp, #4]
	sub r0, r0, #7
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x45
	str r0, [sp, #0x18]
	ldr r0, =0x0217E094
	mov r3, #0x43
	str r0, [sp, #0x1c]
	ldr r1, [r5, #0x14]
	add r0, r5, r4
	bl MenuButtonList__AddButton
	mov r6, r0
	mov r0, #3
	str r0, [sp]
	mov r0, #0xaa
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r2, [r5, #0x20]
	add r0, r5, r4
	mov r1, r6
	mov r3, #0
	bl MenuButtonList__SetButtonMovingSprite
	mov r0, #3
	str r0, [sp]
	mov r0, #0xaa
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r2, [r5, #0x20]
	add r0, r5, r4
	mov r1, r6
	mov r3, #5
	bl MenuButtonList__SetButtonStillSprite
	ldr r0, =VSMenu__Main_OpenTopMenu
	mov r1, #0
	str r0, [sp]
	ldr r3, =VSMenu__ButtonListCallback
	add r0, r5, r4
	mov r2, r1
	bl MenuButtonList__Open
	ldr r0, =VSMenu__Main_ChooseButton
	bl SetCurrentTaskMainEvent
	add sp, #0x20
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Offers a race by DS download play. The other screens of the menu are put away to make room.
NONMATCH_FUNC void VSMenu__Main_DownloadPlayRace(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__Func_21667F0(VSMENU_TITLE_RACE);
    VSMenu__ReleaseSubMenus();
    LockScreen(CONNECTION_MODE_WIRELESS);
    VSConnectionMenu__Create(work->connectionMenu, VSCONNECTION_DOWNLOADPLAY);
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitDownloadPlayMatch);
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0xc
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x11
	bl VSMenu__Func_21667F0
	bl VSMenu__ReleaseSubMenus
	mov r0, #1
	bl RenderCore_DisableSoftReset
	mov r0, #1
	bl RenderCore_SetNextFoldMode
	mov r0, #0
	str r0, [sp]
	mov r1, #0xe4
	str r1, [sp, #4]
	mov r1, #0xa6
	str r1, [sp, #8]
	mov r1, r0
	mov r2, #0xb
	mov r3, #1
	bl CreateConnectionStatusIcon
	ldr r0, =0x00000918
	ldr r1, =0x00008001
	ldr r0, [r4, r0]
	bl VSConnectionMenu__Create
	ldr r0, =VSMenu__Main_AwaitDownloadPlayMatch
	bl SetCurrentTaskMainEvent
	add sp, #0xc
	pop {r3, r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Offers a ring battle by DS download play.
NONMATCH_FUNC void VSMenu__Main_DownloadPlayRingBattle(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__Func_21667F0(VSMENU_TITLE_RING_BATTLE);
    VSMenu__ReleaseSubMenus();
    LockScreen(CONNECTION_MODE_WIRELESS);
    VSConnectionMenu__Create(work->connectionMenu, VSCONNECTION_DOWNLOADPLAY | VSCONNECTION_RING_BATTLE);
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitDownloadPlayMatch);
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0xc
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x12
	bl VSMenu__Func_21667F0
	bl VSMenu__ReleaseSubMenus
	mov r0, #1
	bl RenderCore_DisableSoftReset
	mov r0, #1
	bl RenderCore_SetNextFoldMode
	mov r0, #0
	str r0, [sp]
	mov r1, #0xe4
	str r1, [sp, #4]
	mov r1, #0xa6
	str r1, [sp, #8]
	mov r1, r0
	mov r2, #0xb
	mov r3, #1
	bl CreateConnectionStatusIcon
	ldr r0, =0x00000918
	ldr r1, =0x00008005
	ldr r0, [r4, r0]
	bl VSConnectionMenu__Create
	ldr r0, =VSMenu__Main_AwaitDownloadPlayMatch
	bl SetCurrentTaskMainEvent
	add sp, #0xc
	pop {r3, r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the download play match to be made or given up.
NONMATCH_FUNC void VSMenu__Main_AwaitDownloadPlayMatch(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    if (!VSConnectionMenu__IsFinished(work->connectionMenu))
        return;

    VSMenu__LoadSubMenus();

    switch (VSConnectionMenu__GetResult(work->connectionMenu))
    {
        case VSCONNECTION_RESULT_MATCHED:
            VSMenu__ChangeEvent(1);
            break;

        case VSCONNECTION_RESULT_CANCELED:
            SetCurrentTaskMainEvent(VSMenu__Main_OpenDownloadPlayModeMenu);
            UnlockScreen();
            break;

        case VSCONNECTION_RESULT_NETWORK_ERROR:
            SetCurrentTaskMainEvent(VSMenu__Main_FadeToNetworkError);
            break;

        case VSCONNECTION_RESULT_SAVE_ERROR:
            SetCurrentTaskMainEvent(VSMenu__Main_FadeToSaveError);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =0x00000918
	ldr r0, [r4, r0]
	bl VSConnectionMenu__IsFinished
	cmp r0, #0
	beq _02168078
	bl VSMenu__LoadSubMenus
	ldr r0, =0x00000918
	ldr r0, [r4, r0]
	bl VSConnectionMenu__GetResult
	cmp r0, #4
	bhi _02168078
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02168040:
	.hword _02168078 - _02168040 - 2
	.hword _0216804A - _02168040 - 2
	.hword _02168052 - _02168040 - 2
	.hword _0216806A - _02168040 - 2
	.hword _02168072 - _02168040 - 2
_0216804A:
	mov r0, #1
	bl VSMenu__ChangeEvent
	pop {r4, pc}
_02168052:
	ldr r0, =VSMenu__Main_OpenDownloadPlayModeMenu
	bl SetCurrentTaskMainEvent
	mov r0, #0
	bl RenderCore_DisableSoftReset
	mov r0, #0
	bl RenderCore_SetNextFoldMode
	bl DestroyConnectionStatusIcon
	pop {r4, pc}
_0216806A:
	ldr r0, =VSMenu__Main_FadeToNetworkError
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_02168072:
	ldr r0, =VSMenu__Main_FadeToSaveError
	bl SetCurrentTaskMainEvent
_02168078:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Puts away the screens the menu opens.
NONMATCH_FUNC void VSMenu__ReleaseSubMenus(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    ReleaseVSRecordsMenuHandle(&work->records);
    VSViewFriendCodeMenu__ReleaseAssets(&work->viewFriendCode);
    VSRegisterFriendCodeMenu__Release(&work->registerFriendCode);
    VSFriendListMenu__ReleaseAssets(&work->friendList);
    VSMenu__ReleaseButtonList();
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =0x00001874
	add r0, r4, r0
	bl ReleaseVSRecordsMenuHandle
	ldr r0, =0x0000186C
	add r0, r4, r0
	bl VSViewFriendCodeMenu__ReleaseAssets
	ldr r0, =0x00001864
	add r0, r4, r0
	bl VSRegisterFriendCodeMenu__Release
	ldr r0, =0x00001294
	add r0, r4, r0
	bl VSFriendListMenu__ReleaseAssets
	bl VSMenu__ReleaseButtonList
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads them again.
NONMATCH_FUNC void VSMenu__LoadSubMenus(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__InitButtonList();
    VSFriendListMenu__LoadAssets(&work->friendList);
    VSRegisterFriendCodeMenu__Init(&work->registerFriendCode);
    VSViewFriendCodeMenu__LoadAssets(&work->viewFriendCode);
    InitVSRecordsMenuHandle(&work->records);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl VSMenu__InitButtonList
	ldr r0, =0x00001294
	add r0, r4, r0
	bl VSFriendListMenu__LoadAssets
	ldr r0, =0x00001864
	add r0, r4, r0
	bl VSRegisterFriendCodeMenu__Init
	ldr r0, =0x0000186C
	add r0, r4, r0
	bl VSViewFriendCodeMenu__LoadAssets
	ldr r0, =0x00001874
	add r0, r4, r0
	bl InitVSRecordsMenuHandle
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Looks at what is saved for Nintendo Wi-Fi Connection before connecting. Online play only.
NONMATCH_FUNC void VSMenu__Main_StartWiFi(void)
{
#ifdef NON_MATCHING
    VSMenu__Func_21667F0(VSMENU_TITLE_WIFI);

    if (VSRoomManager__InitNetwork())
    {
        if (!VSRoomManager__CheckHasProfile())
        {
            VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_ASK_NEW_PROFILE);
            OpenDialog(CONFIRMBUTTONS_TYPE_YES_NO);
            SetCurrentTaskMainEvent(VSMenu__Main_AwaitNewProfileAnswer);
        }
        else if (!VSRoomManager__CheckValidConsole())
        {
            VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_OTHER_CONSOLE);
            OpenDialog(CONFIRMBUTTONS_TYPE_OK);
            SetCurrentTaskMainEvent(VSMenu__Main_AwaitOtherConsoleOK);
        }
        else
        {
            SetCurrentTaskMainEvent(VSMenu__Main_AskConnect);
        }
    }
    else
    {
        VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NETWORK_NOTICE);
        OpenDialog(CONFIRMBUTTONS_TYPE_OK);
        SetCurrentTaskMainEvent(VSMenu__Main_AwaitNetworkNoticeOK);
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	mov r0, #4
	bl VSMenu__Func_21667F0
	bl VSRoomManager__InitNetwork
	cmp r0, #0
	beq _02168188
	bl VSRoomManager__CheckHasProfile
	cmp r0, #0
	bne _0216815C
	mov r0, #0x1e
	bl VSMenu__SetNetworkMessageSequence
	bl VSMenu__GetYesNoButton
	mov r2, #1
	str r2, [sp]
	mov r1, #0
	mov r3, #5
	str r1, [sp, #4]
	bl ConfirmButtons__Open
	ldr r0, =VSMenu__Main_AwaitNewProfileAnswer
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_0216815C:
	bl VSRoomManager__CheckValidConsole
	cmp r0, #0
	bne _021681AC
	mov r0, #0x20
	bl VSMenu__SetNetworkMessageSequence
	bl VSMenu__GetYesNoButton
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #5
	bl ConfirmButtons__Open
	ldr r0, =VSMenu__Main_AwaitOtherConsoleOK
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_02168188:
	mov r0, #0x1c
	bl VSMenu__SetNetworkMessageSequence
	bl VSMenu__GetYesNoButton
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #5
	bl ConfirmButtons__Open
	ldr r0, =VSMenu__Main_AwaitNetworkNoticeOK
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_021681AC:
	ldr r0, =VSMenu__Main_AskConnect
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Asks whether to connect. Online play only.
NONMATCH_FUNC void VSMenu__Main_AskConnect(void)
{
#ifdef NON_MATCHING
    VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_ASK_CONNECT);
    OpenDialog(CONFIRMBUTTONS_TYPE_YES_NO);
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitConnectAnswer);
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	mov r0, #0x1d
	bl VSMenu__SetNetworkMessageSequence
	bl VSMenu__GetYesNoButton
	mov r2, #1
	str r2, [sp]
	mov r1, #0
	mov r3, #5
	str r1, [sp, #4]
	bl ConfirmButtons__Open
	ldr r0, =VSMenu__Main_AwaitConnectAnswer
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Connects if the player said so. Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitConnectAnswer(void)
{
#ifdef NON_MATCHING
    if (!ProcessDialog())
        return;

    switch (ConfirmButtons__GetSelection(VSMenu__GetYesNoButton()))
    {
        case CONFIRMBUTTONS_SELECTION_YES:
            LockScreen(CONNECTION_MODE_NETWORK);
            Login(FALSE);
            break;

        case CONFIRMBUTTONS_SELECTION_NO:
            ClearTexts();
            SetCurrentTaskMainEvent(VSMenu__Main_OpenWiFiMenu);
            break;
    }
#else
    // clang-format off
	push {lr}
	sub sp, #0xc
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _02168276
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #0
	beq _02168220
	cmp r0, #1
	beq _02168264
	add sp, #0xc
	pop {pc}
_02168220:
	mov r0, #1
	bl RenderCore_DisableSoftReset
	mov r0, #1
	bl RenderCore_SetNextFoldMode
	mov r1, #0
	str r1, [sp]
	mov r0, #0xe4
	str r0, [sp, #4]
	mov r0, #0xa6
	str r0, [sp, #8]
	mov r0, #1
	mov r2, #0xb
	mov r3, r0
	bl CreateConnectionStatusIcon
	bl VSRoomManager__Func_2061654
	mov r0, #0x23
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00001958
	mov r2, #0
	str r2, [r0, r1]
	ldr r0, =VSMenu__Main_AwaitLogin
	bl SetCurrentTaskMainEvent
	add sp, #0xc
	pop {pc}
_02168264:
	ldr r0, =0x0000FFFF
	bl VSMenu__Func_21667F0
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_OpenWiFiMenu
	bl SetCurrentTaskMainEvent
_02168276:
	add sp, #0xc
	pop {pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the login. Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitLogin(void)
{
#ifdef NON_MATCHING
    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_17:
            if (VSRoomManager__Func_2061918())
            {
                VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NONE);

                if (TaskGetWork(VSMenu__Singleton, VSMenu)->isNewProfile)
                {
                    SetCurrentTaskMainEvent(VSMenu__Main_SaveNewProfile);
                }
                else
                {
                    VSMenu__Func_21667F0(VSMENU_TITLE_NONE);
                    SetCurrentTaskMainEvent(VSMenu__Main_OpenLobbyMenu);
                }
            }
            else
            {
                VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_LOGIN_FAILED);
                OpenDialog(CONFIRMBUTTONS_TYPE_OK);
                SetCurrentTaskMainEvent(VSMenu__Main_AwaitLoginFailedOK);
            }
            break;

        case VSROOMMANAGER_STATUS_0:
            SetCurrentTaskMainEvent(VSMenu__Main_FadeToNetworkError);
            break;

        case VSROOMMANAGER_STATUS_25:
            SetCurrentTaskMainEvent(VSMenu__Main_FadeToSaveError);
            break;

        case VSROOMMANAGER_STATUS_15:
        case VSROOMMANAGER_STATUS_16:
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	bl VSRoomManager__GetStatus
	cmp r0, #0x11
	bgt _021682B6
	cmp r0, #0xf
	blt _021682AE
	beq _0216832A
	cmp r0, #0x10
	beq _0216832A
	cmp r0, #0x11
	beq _021682BE
	add sp, #8
	pop {r3, pc}
_021682AE:
	cmp r0, #0
	beq _0216831A
	add sp, #8
	pop {r3, pc}
_021682B6:
	cmp r0, #0x19
	beq _02168324
	add sp, #8
	pop {r3, pc}
_021682BE:
	bl VSRoomManager__Func_2061918
	cmp r0, #0
	beq _021682F6
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00001958
	ldr r0, [r0, r1]
	cmp r0, #0
	beq _021682E6
	ldr r0, =VSMenu__Main_SaveNewProfile
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_021682E6:
	ldr r0, =0x0000FFFF
	bl VSMenu__Func_21667F0
	ldr r0, =VSMenu__Main_OpenLobbyMenu
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_021682F6:
	mov r0, #0x24
	bl VSMenu__SetNetworkMessageSequence
	bl VSMenu__GetYesNoButton
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #5
	bl ConfirmButtons__Open
	ldr r0, =VSMenu__Main_AwaitLoginFailedOK
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_0216831A:
	ldr r0, =VSMenu__Main_FadeToNetworkError
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_02168324:
	ldr r0, =VSMenu__Main_FadeToSaveError
	bl SetCurrentTaskMainEvent
_0216832A:
	add sp, #8
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitLoginFailedOK(void)
{
#ifdef NON_MATCHING
    if (ProcessDialog() && ConfirmButtons__GetSelection(VSMenu__GetYesNoButton()) == CONFIRMBUTTONS_SELECTION_OK)
    {
        VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NONE);
        SetCurrentTaskMainEvent(VSMenu__Main_DisconnectAfterError);
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216837E
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _0216837E
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_DisconnectAfterError
	bl SetCurrentTaskMainEvent
_0216837E:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// There is no profile yet: connects and makes one if the player said so. Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitNewProfileAnswer(void)
{
#ifdef NON_MATCHING
    if (!ProcessDialog())
        return;

    switch (ConfirmButtons__GetSelection(VSMenu__GetYesNoButton()))
    {
        case CONFIRMBUTTONS_SELECTION_YES:
            LockScreen(CONNECTION_MODE_NETWORK);
            Login(TRUE);
            break;

        case CONFIRMBUTTONS_SELECTION_NO:
            ClearTexts();
            SetCurrentTaskMainEvent(VSMenu__Main_OpenWiFiMenu);
            break;
    }
#else
    // clang-format off
	push {lr}
	sub sp, #0xc
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216840A
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #0
	beq _021683B4
	cmp r0, #1
	beq _021683F8
	add sp, #0xc
	pop {pc}
_021683B4:
	mov r0, #1
	bl RenderCore_DisableSoftReset
	mov r0, #1
	bl RenderCore_SetNextFoldMode
	mov r1, #0
	str r1, [sp]
	mov r0, #0xe4
	str r0, [sp, #4]
	mov r0, #0xa6
	str r0, [sp, #8]
	mov r0, #1
	mov r2, #0xb
	mov r3, r0
	bl CreateConnectionStatusIcon
	bl VSRoomManager__Func_2061654
	mov r0, #0x23
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00001958
	mov r2, #1
	str r2, [r0, r1]
	ldr r0, =VSMenu__Main_AwaitLogin
	bl SetCurrentTaskMainEvent
	add sp, #0xc
	pop {pc}
_021683F8:
	ldr r0, =0x0000FFFF
	bl VSMenu__Func_21667F0
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_OpenWiFiMenu
	bl SetCurrentTaskMainEvent
_0216840A:
	add sp, #0xc
	pop {pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The profile was made on another console: offers to erase it. Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitOtherConsoleOK(void)
{
#ifdef NON_MATCHING
    if (ProcessDialog() && ConfirmButtons__GetSelection(VSMenu__GetYesNoButton()) == CONFIRMBUTTONS_SELECTION_OK)
    {
        VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_ASK_ERASE);
        OpenDialog(CONFIRMBUTTONS_TYPE_YES_NO);
        SetCurrentTaskMainEvent(VSMenu__Main_AwaitEraseProfileAnswer);
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _02168466
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _02168466
	mov r0, #0x21
	bl VSMenu__SetNetworkMessageSequence
	bl VSMenu__GetYesNoButton
	mov r2, #1
	str r2, [sp]
	mov r1, #0
	mov r3, #5
	str r1, [sp, #4]
	bl ConfirmButtons__Open
	ldr r0, =VSMenu__Main_AwaitEraseProfileAnswer
	bl SetCurrentTaskMainEvent
_02168466:
	add sp, #8
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// After the notice about the network, asks whether to connect. Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitNetworkNoticeOK(void)
{
#ifdef NON_MATCHING
    if (ProcessDialog() && ConfirmButtons__GetSelection(VSMenu__GetYesNoButton()) == CONFIRMBUTTONS_SELECTION_OK)
    {
        VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NONE);
        SetCurrentTaskMainEvent(VSMenu__Main_AskConnect);
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216849E
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _0216849E
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_AskConnect
	bl SetCurrentTaskMainEvent
_0216849E:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitEraseProfileAnswer(void)
{
#ifdef NON_MATCHING
    if (!ProcessDialog())
        return;

    switch (ConfirmButtons__GetSelection(VSMenu__GetYesNoButton()))
    {
        case CONFIRMBUTTONS_SELECTION_YES:
            VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_ERASE_WARNING);
            OpenDialog(CONFIRMBUTTONS_TYPE_OK);
            SetCurrentTaskMainEvent(VSMenu__Main_AwaitEraseWarningOK);
            break;

        case CONFIRMBUTTONS_SELECTION_NO:
            ClearTexts();
            SetCurrentTaskMainEvent(VSMenu__Main_OpenWiFiMenu);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216850A
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #0
	beq _021684D4
	cmp r0, #1
	beq _021684F8
	add sp, #8
	pop {r3, pc}
_021684D4:
	mov r0, #0x28
	bl VSMenu__SetNetworkMessageSequence
	bl VSMenu__GetYesNoButton
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #5
	bl ConfirmButtons__Open
	ldr r0, =VSMenu__Main_AwaitEraseWarningOK
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_021684F8:
	ldr r0, =0x0000FFFF
	bl VSMenu__Func_21667F0
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_OpenWiFiMenu
	bl SetCurrentTaskMainEvent
_0216850A:
	add sp, #8
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Asks a second time before erasing. Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitEraseWarningOK(void)
{
#ifdef NON_MATCHING
    if (ProcessDialog() && ConfirmButtons__GetSelection(VSMenu__GetYesNoButton()) == CONFIRMBUTTONS_SELECTION_OK)
    {
        VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_ASK_ERASE_AGAIN);
        OpenDialog(CONFIRMBUTTONS_TYPE_YES_NO);
        SetCurrentTaskMainEvent(VSMenu__Main_AwaitEraseConfirmAnswer);
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216855E
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _0216855E
	mov r0, #0x22
	bl VSMenu__SetNetworkMessageSequence
	bl VSMenu__GetYesNoButton
	mov r2, #1
	str r2, [sp]
	mov r1, #0
	mov r3, #5
	str r1, [sp, #4]
	bl ConfirmButtons__Open
	ldr r0, =VSMenu__Main_AwaitEraseConfirmAnswer
	bl SetCurrentTaskMainEvent
_0216855E:
	add sp, #8
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Erases the profile, keeping the friends, and makes another. Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitEraseConfirmAnswer(void)
{
#ifdef NON_MATCHING
    if (!ProcessDialog())
        return;

    switch (ConfirmButtons__GetSelection(VSMenu__GetYesNoButton()))
    {
        case CONFIRMBUTTONS_SELECTION_YES:
            LockScreen(CONNECTION_MODE_NETWORK);
            SaveGame__DeleteOnlineProfile_KeepFriends(&saveGame);
            Login(TRUE);
            break;

        case CONFIRMBUTTONS_SELECTION_NO:
            VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_OTHER_CONSOLE);
            OpenDialog(CONFIRMBUTTONS_TYPE_OK);
            SetCurrentTaskMainEvent(VSMenu__Main_AwaitOtherConsoleOK);
            break;
    }
#else
    // clang-format off
	push {lr}
	sub sp, #0xc
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _021685FE
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #0
	beq _02168594
	cmp r0, #1
	beq _021685DE
	add sp, #0xc
	pop {pc}
_02168594:
	mov r0, #1
	bl RenderCore_DisableSoftReset
	mov r0, #1
	bl RenderCore_SetNextFoldMode
	mov r1, #0
	str r1, [sp]
	mov r0, #0xe4
	str r0, [sp, #4]
	mov r0, #0xa6
	str r0, [sp, #8]
	mov r0, #1
	mov r2, #0xb
	mov r3, r0
	bl CreateConnectionStatusIcon
	ldr r0, =saveGame
	bl SaveGame__DeleteOnlineProfile_KeepFriends
	bl VSRoomManager__Func_2061654
	mov r0, #0x23
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00001958
	mov r2, #1
	str r2, [r0, r1]
	ldr r0, =VSMenu__Main_AwaitLogin
	bl SetCurrentTaskMainEvent
	add sp, #0xc
	pop {pc}
_021685DE:
	mov r0, #0x20
	bl VSMenu__SetNetworkMessageSequence
	bl VSMenu__GetYesNoButton
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #5
	bl ConfirmButtons__Open
	ldr r0, =VSMenu__Main_AwaitOtherConsoleOK
	bl SetCurrentTaskMainEvent
_021685FE:
	add sp, #0xc
	pop {pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Saves the new profile. Online play only.
NONMATCH_FUNC void VSMenu__Main_SaveNewProfile(void)
{
#ifdef NON_MATCHING
    VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_PROFILE_SAVED);

    if (TrySaveGameData(SAVE_TYPE_PROFILE_2))
    {
        OpenDialog(CONFIRMBUTTONS_TYPE_OK);
        SetCurrentTaskMainEvent(VSMenu__Main_AwaitProfileSavedOK);
    }
    else
    {
        SetCurrentTaskMainEvent(VSMenu__Main_SaveFailed);
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	mov r0, #0x1f
	bl VSMenu__SetNetworkMessageSequence
	mov r0, #0xa
	bl TrySaveGameData
	cmp r0, #0
	beq _0216864A
	bl VSMenu__GetYesNoButton
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #5
	bl ConfirmButtons__Open
	ldr r0, =VSMenu__Main_AwaitProfileSavedOK
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_0216864A:
	ldr r0, =VSMenu__Main_SaveFailed
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitProfileSavedOK(void)
{
#ifdef NON_MATCHING
    if (ProcessDialog() && ConfirmButtons__GetSelection(VSMenu__GetYesNoButton()) == CONFIRMBUTTONS_SELECTION_OK)
    {
        ClearTexts();
        SetCurrentTaskMainEvent(VSMenu__Main_OpenLobbyMenu);
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _02168690
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _02168690
	ldr r0, =0x0000FFFF
	bl VSMenu__Func_21667F0
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_OpenLobbyMenu
	bl SetCurrentTaskMainEvent
_02168690:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The profile could not be saved: disconnects. Online play only.
NONMATCH_FUNC void VSMenu__Main_SaveFailed(void)
{
#ifdef NON_MATCHING
    VSRoomManager__Func_206150C();
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitSaveFailedDisconnect);
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__Func_206150C
	ldr r0, =VSMenu__Main_AwaitSaveFailedDisconnect
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitSaveFailedDisconnect(void)
{
#ifdef NON_MATCHING
    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
        case VSROOMMANAGER_STATUS_22:
        case VSROOMMANAGER_STATUS_25:
            UnlockScreen();
            SetCurrentTaskMainEvent(VSMenu__Main_FadeToSaveError);
            break;

        case VSROOMMANAGER_STATUS_21:
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bgt _021686BE
	beq _021686D0
	pop {r3, pc}
_021686BE:
	cmp r0, #0x19
	bgt _021686E6
	cmp r0, #0x15
	blt _021686E6
	beq _021686E6
	cmp r0, #0x16
	beq _021686D0
	cmp r0, #0x19
	bne _021686E6
_021686D0:
	mov r0, #0
	bl RenderCore_DisableSoftReset
	mov r0, #0
	bl RenderCore_SetNextFoldMode
	bl DestroyConnectionStatusIcon
	ldr r0, =VSMenu__Main_FadeToSaveError
	bl SetCurrentTaskMainEvent
_021686E6:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The lobby once connected: play with anyone or with friends. Online play only.
NONMATCH_FUNC void VSMenu__Main_OpenLobbyMenu(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__Func_21667F0(VSMENU_TITLE_LOBBY);
    MenuButtonList__RemoveButtons(&work->buttonList);
    MenuButtonList__SetArea(&work->buttonList, BUTTONS_LEFT, BUTTONS2_TOP, BUTTONS_RIGHT, BUTTONS2_BOTTOM);
    AddButton(work, 0x30, 0x2E, 0x2F, 5, ACTION_ANYONE);
    AddButton(work, 0x33, 0x31, 0x32, 6, ACTION_FRIENDS);
    OpenButtons(work, VSMenu__Main_AskDisconnect);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #0x20
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r5, =0x0000091C
	mov r0, #5
	bl VSMenu__Func_21667F0
	add r0, r4, r5
	bl MenuButtonList__RemoveButtons
	mov r0, #0x70
	mov r1, #0x30
	str r0, [sp]
	add r0, r4, r5
	mov r2, #0x40
	mov r3, r1
	bl MenuButtonList__SetArea
	mov r0, #0x2f
	str r0, [sp]
	mov r0, #5
	str r0, [sp, #4]
	sub r0, r0, #6
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x30
	str r0, [sp, #0x18]
	ldr r0, =0x0217E03C
	mov r3, #0x2e
	str r0, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	add r0, r4, r5
	bl MenuButtonList__AddButton
	mov r0, #0x32
	str r0, [sp]
	mov r0, #6
	str r0, [sp, #4]
	sub r0, r0, #7
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x33
	str r0, [sp, #0x18]
	ldr r0, =0x0217E054
	mov r3, #0x31
	str r0, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	add r0, r4, r5
	bl MenuButtonList__AddButton
	ldr r0, =VSMenu__Main_AskDisconnect
	mov r1, #0
	str r0, [sp]
	ldr r3, =VSMenu__ButtonListCallback
	add r0, r4, r5
	mov r2, r1
	bl MenuButtonList__Open
	ldr r0, =VSMenu__Main_ChooseButton
	bl SetCurrentTaskMainEvent
	add sp, #0x20
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The mode to play with anyone. Online play only.
NONMATCH_FUNC void VSMenu__Main_OpenAnyoneModeMenu(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__Func_21667F0(VSMENU_TITLE_MODE);
    MenuButtonList__RemoveButtons(&work->buttonList);
    MenuButtonList__SetArea(&work->buttonList, BUTTONS_LEFT, BUTTONS2_TOP, BUTTONS_RIGHT, BUTTONS2_BOTTOM);
    AddButton(work, 0x42, 0x40, 0x41, 5, ACTION_ANYONE_RACE);
    AddButton(work, 0x45, 0x43, 0x44, 6, ACTION_ANYONE_RING_BATTLE);
    OpenButtons(work, VSMenu__Main_OpenLobbyMenu);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #0x20
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r5, =0x0000091C
	mov r0, #0xb
	bl VSMenu__Func_21667F0
	add r0, r4, r5
	bl MenuButtonList__RemoveButtons
	mov r0, #0x70
	mov r1, #0x30
	str r0, [sp]
	add r0, r4, r5
	mov r2, #0x40
	mov r3, r1
	bl MenuButtonList__SetArea
	mov r0, #0x41
	str r0, [sp]
	mov r0, #5
	str r0, [sp, #4]
	sub r0, r0, #6
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x42
	str r0, [sp, #0x18]
	ldr r0, =0x0217E044
	mov r3, #0x40
	str r0, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	add r0, r4, r5
	bl MenuButtonList__AddButton
	mov r0, #0x44
	str r0, [sp]
	mov r0, #6
	str r0, [sp, #4]
	sub r0, r0, #7
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x45
	str r0, [sp, #0x18]
	ldr r0, =0x0217E04C
	mov r3, #0x43
	str r0, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	add r0, r4, r5
	bl MenuButtonList__AddButton
	ldr r0, =VSMenu__Main_OpenLobbyMenu
	mov r1, #0
	str r0, [sp]
	ldr r3, =VSMenu__ButtonListCallback
	add r0, r4, r5
	mov r2, r1
	bl MenuButtonList__Open
	ldr r0, =VSMenu__Main_ChooseButton
	bl SetCurrentTaskMainEvent
	add sp, #0x20
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Looks for anyone to race. Online play only.
NONMATCH_FUNC void VSMenu__Main_AnyoneRace(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__Func_21667F0(VSMENU_TITLE_RACE);
    VSConnectionMenu__Create(work->connectionMenu, VSCONNECTION_ONLINE);
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitOnlineMatch);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x11
	bl VSMenu__Func_21667F0
	ldr r0, =0x00000918
	ldr r1, =0x00008002
	ldr r0, [r4, r0]
	bl VSConnectionMenu__Create
	ldr r0, =VSMenu__Main_AwaitOnlineMatch
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Looks for anyone for a ring battle. Online play only.
NONMATCH_FUNC void VSMenu__Main_AnyoneRingBattle(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__Func_21667F0(VSMENU_TITLE_RING_BATTLE);
    VSConnectionMenu__Create(work->connectionMenu, VSCONNECTION_ONLINE | VSCONNECTION_RING_BATTLE);
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitOnlineMatch);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x12
	bl VSMenu__Func_21667F0
	ldr r0, =0x00000918
	ldr r1, =0x00008006
	ldr r0, [r4, r0]
	bl VSConnectionMenu__Create
	ldr r0, =VSMenu__Main_AwaitOnlineMatch
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The mode to play with friends, if there is any. Online play only.
NONMATCH_FUNC void VSMenu__Main_OpenFriendModeMenu(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    if (SaveGame__GetFriendCount() != 0)
    {
        VSMenu__Func_21667F0(VSMENU_TITLE_MODE);
        MenuButtonList__RemoveButtons(&work->buttonList);
        MenuButtonList__SetArea(&work->buttonList, BUTTONS_LEFT, BUTTONS2_TOP, BUTTONS_RIGHT, BUTTONS2_BOTTOM);
        AddButton(work, 0x42, 0x40, 0x41, 5, ACTION_FRIENDS_RACE);
        AddButton(work, 0x45, 0x43, 0x44, 6, ACTION_FRIENDS_RING_BATTLE);
        OpenButtons(work, VSMenu__Main_OpenLobbyMenu);
    }
    else
    {
        VSMenu__Func_21667F0(VSMENU_TITLE_NO_FRIENDS);
        VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NO_FRIENDS);
        OpenDialog(CONFIRMBUTTONS_TYPE_OK);
        SetCurrentTaskMainEvent(VSMenu__Main_AwaitNoFriendsOK);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #0x20
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r5, =0x0000091C
	bl SaveGame__GetFriendCount
	cmp r0, #0
	beq _0216897A
	mov r0, #0xb
	bl VSMenu__Func_21667F0
	add r0, r4, r5
	bl MenuButtonList__RemoveButtons
	mov r0, #0x70
	mov r1, #0x30
	str r0, [sp]
	add r0, r4, r5
	mov r2, #0x40
	mov r3, r1
	bl MenuButtonList__SetArea
	mov r0, #0x41
	str r0, [sp]
	mov r0, #5
	str r0, [sp, #4]
	sub r0, r0, #6
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x42
	str r0, [sp, #0x18]
	ldr r0, =0x0217E05C
	mov r3, #0x40
	str r0, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	add r0, r4, r5
	bl MenuButtonList__AddButton
	mov r0, #0x44
	str r0, [sp]
	mov r0, #6
	str r0, [sp, #4]
	sub r0, r0, #7
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =VSMenu__ButtonCallback
	mov r2, #0x45
	str r0, [sp, #0x18]
	ldr r0, =0x0217E064
	mov r3, #0x43
	str r0, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	add r0, r4, r5
	bl MenuButtonList__AddButton
	ldr r0, =VSMenu__Main_OpenLobbyMenu
	mov r1, #0
	str r0, [sp]
	ldr r3, =VSMenu__ButtonListCallback
	add r0, r4, r5
	mov r2, r1
	bl MenuButtonList__Open
	ldr r0, =VSMenu__Main_ChooseButton
	bl SetCurrentTaskMainEvent
	add sp, #0x20
	pop {r3, r4, r5, pc}
_0216897A:
	mov r0, #0xc
	bl VSMenu__Func_21667F0
	mov r0, #0x1b
	bl VSMenu__SetNetworkMessageSequence
	bl VSMenu__GetYesNoButton
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #5
	bl ConfirmButtons__Open
	ldr r0, =VSMenu__Main_AwaitNoFriendsOK
	bl SetCurrentTaskMainEvent
	add sp, #0x20
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Looks for a friend to race. Online play only.
NONMATCH_FUNC void VSMenu__Main_FriendRace(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__Func_21667F0(VSMENU_TITLE_RACE);
    VSConnectionMenu__Create(work->connectionMenu, VSCONNECTION_ONLINE | VSCONNECTION_FRIENDS);
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitOnlineMatch);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x11
	bl VSMenu__Func_21667F0
	ldr r0, =0x00000918
	ldr r1, =0x00008012
	ldr r0, [r4, r0]
	bl VSConnectionMenu__Create
	ldr r0, =VSMenu__Main_AwaitOnlineMatch
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Looks for a friend for a ring battle. Online play only.
NONMATCH_FUNC void VSMenu__Main_FriendRingBattle(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__Func_21667F0(VSMENU_TITLE_RING_BATTLE);
    VSConnectionMenu__Create(work->connectionMenu, VSCONNECTION_ONLINE | VSCONNECTION_FRIENDS | VSCONNECTION_RING_BATTLE);
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitOnlineMatch);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x12
	bl VSMenu__Func_21667F0
	ldr r0, =0x00000918
	ldr r1, =0x00008016
	ldr r0, [r4, r0]
	bl VSConnectionMenu__Create
	ldr r0, =VSMenu__Main_AwaitOnlineMatch
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitNoFriendsOK(void)
{
#ifdef NON_MATCHING
    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            CloseDialogNow();
            ClearTexts();
            SetCurrentTaskMainEvent(VSMenu__Main_FadeToNetworkError);
            break;

        case VSROOMMANAGER_STATUS_25:
            CloseDialogNow();
            ClearTexts();
            SetCurrentTaskMainEvent(VSMenu__Main_FadeToSaveError);
            break;

        default:
            if (ProcessDialog() && ConfirmButtons__GetSelection(VSMenu__GetYesNoButton()) == CONFIRMBUTTONS_SELECTION_OK)
            {
                ClearTexts();
                SetCurrentTaskMainEvent(VSMenu__Main_OpenLobbyMenu);
            }
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__GetStatus
	cmp r0, #0
	beq _02168A40
	cmp r0, #0x19
	beq _02168A7C
	b _02168AB8
_02168A40:
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Close
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	bne _02168A68
_02168A54:
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _02168A54
_02168A68:
	ldr r0, =0x0000FFFF
	bl VSMenu__Func_21667F0
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_FadeToNetworkError
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
_02168A7C:
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Close
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	bne _02168AA4
_02168A90:
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _02168A90
_02168AA4:
	ldr r0, =0x0000FFFF
	bl VSMenu__Func_21667F0
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_FadeToSaveError
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
_02168AB8:
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _02168AEA
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _02168AEA
	ldr r0, =0x0000FFFF
	bl VSMenu__Func_21667F0
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_OpenLobbyMenu
	bl SetCurrentTaskMainEvent
_02168AEA:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the online match to be made or given up. Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitOnlineMatch(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    if (!VSConnectionMenu__IsFinished(work->connectionMenu))
        return;

    switch (VSConnectionMenu__GetResult(work->connectionMenu))
    {
        case VSCONNECTION_RESULT_MATCHED:
            VSMenu__ChangeEvent(1);
            break;

        case VSCONNECTION_RESULT_CANCELED:
            if ((VSConnectionMenu__GetFlags(work->connectionMenu) & VSCONNECTION_FRIENDS) != 0)
                SetCurrentTaskMainEvent(VSMenu__Main_OpenFriendModeMenu);
            else
                SetCurrentTaskMainEvent(VSMenu__Main_OpenAnyoneModeMenu);
            break;

        case VSCONNECTION_RESULT_NETWORK_ERROR:
            SetCurrentTaskMainEvent(VSMenu__Main_FadeToNetworkError);
            break;

        case VSCONNECTION_RESULT_SAVE_ERROR:
            SetCurrentTaskMainEvent(VSMenu__Main_FadeToSaveError);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =0x00000918
	ldr r0, [r4, r0]
	bl VSConnectionMenu__IsFinished
	cmp r0, #0
	beq _02168B6A
	ldr r0, =0x00000918
	ldr r0, [r4, r0]
	bl VSConnectionMenu__GetResult
	cmp r0, #4
	bhi _02168B6A
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02168B2C:
	.hword _02168B6A - _02168B2C - 2
	.hword _02168B36 - _02168B2C - 2
	.hword _02168B3E - _02168B2C - 2
	.hword _02168B5C - _02168B2C - 2
	.hword _02168B64 - _02168B2C - 2
_02168B36:
	mov r0, #1
	bl VSMenu__ChangeEvent
	pop {r4, pc}
_02168B3E:
	ldr r0, =0x00000918
	ldr r0, [r4, r0]
	bl VSConnectionMenu__GetFlags
	mov r1, #0x10
	tst r0, r1
	bne _02168B54
	ldr r0, =VSMenu__Main_OpenAnyoneModeMenu
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_02168B54:
	ldr r0, =VSMenu__Main_OpenFriendModeMenu
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_02168B5C:
	ldr r0, =VSMenu__Main_FadeToNetworkError
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_02168B64:
	ldr r0, =VSMenu__Main_FadeToSaveError
	bl SetCurrentTaskMainEvent
_02168B6A:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The back button of the lobby: asks whether to disconnect. Online play only.
NONMATCH_FUNC void VSMenu__Main_AskDisconnect(void)
{
#ifdef NON_MATCHING
    VSMenu__Func_21667F0(VSMENU_TITLE_WIFI);
    VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_ASK_DISCONNECT);
    OpenDialog(CONFIRMBUTTONS_TYPE_YES_NO);
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitDisconnectAnswer);
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	mov r0, #4
	bl VSMenu__Func_21667F0
	mov r0, #0x25
	bl VSMenu__SetNetworkMessageSequence
	bl VSMenu__GetYesNoButton
	mov r2, #1
	str r2, [sp]
	mov r1, #0
	mov r3, #5
	str r1, [sp, #4]
	bl ConfirmButtons__Open
	ldr r0, =VSMenu__Main_AwaitDisconnectAnswer
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitDisconnectAnswer(void)
{
#ifdef NON_MATCHING
    if (!ProcessDialog())
        return;

    switch (ConfirmButtons__GetSelection(VSMenu__GetYesNoButton()))
    {
        case CONFIRMBUTTONS_SELECTION_YES:
            VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_DISCONNECTING);
            SetCurrentTaskMainEvent(VSMenu__Main_Disconnect);
            break;

        case CONFIRMBUTTONS_SELECTION_NO:
            ClearTexts();
            SetCurrentTaskMainEvent(VSMenu__Main_OpenLobbyMenu);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _02168BFC
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #0
	beq _02168BDC
	cmp r0, #1
	beq _02168BEA
	pop {r3, pc}
_02168BDC:
	mov r0, #0x26
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_Disconnect
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
_02168BEA:
	ldr r0, =0x0000FFFF
	bl VSMenu__Func_21667F0
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_OpenLobbyMenu
	bl SetCurrentTaskMainEvent
_02168BFC:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Disconnects once the message is on the screen. Online play only.
NONMATCH_FUNC void VSMenu__Main_Disconnect(void)
{
#ifdef NON_MATCHING
    if (!VSMenu__CheckNetworkMessageMain())
        return;

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
        case VSROOMMANAGER_STATUS_25:
            DestroyVSRoomManager();
            VSRoomManager__Func_2061C58();
            CreateVSRoomManager();
            break;

        default:
            VSRoomManager__Func_206150C();
            break;
    }

    SetCurrentTaskMainEvent(VSMenu__Main_AwaitDisconnect);
#else
    // clang-format off
	push {r3, lr}
	bl VSMenu__CheckNetworkMessageMain
	cmp r0, #0
	beq _02168C3A
	bl VSRoomManager__GetStatus
	cmp r0, #0
	beq _02168C22
	cmp r0, #0x19
	bne _02168C30
_02168C22:
	bl DestroyVSRoomManager
	bl VSRoomManager__Func_2061C58
	bl CreateVSRoomManager
	b _02168C34
_02168C30:
	bl VSRoomManager__Func_206150C
_02168C34:
	ldr r0, =VSMenu__Main_AwaitDisconnect
	bl SetCurrentTaskMainEvent
_02168C3A:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the disconnection and saves the list of friends. Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitDisconnect(void)
{
#ifdef NON_MATCHING
    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            SetCurrentTaskMainEvent(VSMenu__Main_FadeToNetworkError);
            break;

        case VSROOMMANAGER_STATUS_25:
            SetCurrentTaskMainEvent(VSMenu__Main_FadeToSaveError);
            // fallthrough
        case VSROOMMANAGER_STATUS_22:
            VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NONE);
            UnlockScreen();
            SaveGame__RefreshFriendList();

            if (TrySaveGameData(SAVE_TYPE_PROFILE_3))
            {
                VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_FRIENDS_SAVED);
                OpenDialog(CONFIRMBUTTONS_TYPE_OK);
                SetCurrentTaskMainEvent(VSMenu__Main_AwaitFriendListSavedOK);
            }
            else
            {
                SetCurrentTaskMainEvent(VSMenu__Main_FadeToSaveError);
            }
            break;

        case VSROOMMANAGER_STATUS_21:
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bgt _02168C52
	beq _02168C68
	add sp, #8
	pop {r3, pc}
_02168C52:
	cmp r0, #0x19
	bgt _02168CC6
	cmp r0, #0x15
	blt _02168CC6
	beq _02168CC6
	cmp r0, #0x16
	beq _02168C78
	cmp r0, #0x19
	beq _02168C72
	add sp, #8
	pop {r3, pc}
_02168C68:
	ldr r0, =VSMenu__Main_FadeToNetworkError
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_02168C72:
	ldr r0, =VSMenu__Main_FadeToSaveError
	bl SetCurrentTaskMainEvent
_02168C78:
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	mov r0, #0
	bl RenderCore_DisableSoftReset
	mov r0, #0
	bl RenderCore_SetNextFoldMode
	bl DestroyConnectionStatusIcon
	bl SaveGame__RefreshFriendList
	mov r0, #0xb
	bl TrySaveGameData
	cmp r0, #0
	beq _02168CC0
	mov r0, #0x27
	bl VSMenu__SetNetworkMessageSequence
	bl VSMenu__GetYesNoButton
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #5
	bl ConfirmButtons__Open
	ldr r0, =VSMenu__Main_AwaitFriendListSavedOK
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_02168CC0:
	ldr r0, =VSMenu__Main_FadeToSaveError
	bl SetCurrentTaskMainEvent
_02168CC6:
	add sp, #8
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitFriendListSavedOK(void)
{
#ifdef NON_MATCHING
    if (ProcessDialog() && ConfirmButtons__GetSelection(VSMenu__GetYesNoButton()) == CONFIRMBUTTONS_SELECTION_OK)
    {
        ClearTexts();
        SetCurrentTaskMainEvent(VSMenu__Main_OpenWiFiMenu);
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _02168D10
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _02168D10
	ldr r0, =0x0000FFFF
	bl VSMenu__Func_21667F0
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_OpenWiFiMenu
	bl SetCurrentTaskMainEvent
_02168D10:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// After a failed login. Online play only.
NONMATCH_FUNC void VSMenu__Main_DisconnectAfterError(void)
{
#ifdef NON_MATCHING
    VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_DISCONNECTING);
    SetCurrentTaskMainEvent(VSMenu__Main_Disconnect);
#else
    // clang-format off
	push {r3, lr}
	mov r0, #0x26
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_Disconnect
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The roster of friends. Online play only.
NONMATCH_FUNC void VSMenu__Main_OpenFriendRoster(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__Func_21667F0(VSMENU_TITLE_ROSTER);
    VSFriendListMenu__Create(&work->friendList, 0);
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitFriendRoster);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #7
	bl VSMenu__Func_21667F0
	ldr r0, =0x00001294
	mov r1, #0
	add r0, r4, r0
	bl VSFriendListMenu__Create
	ldr r0, =VSMenu__Main_AwaitFriendRoster
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitFriendRoster(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    if (VSFriendListMenu__Func_2171368(&work->friendList))
    {
        if (VSFriendListMenu__Func_217137C(&work->friendList))
            SetCurrentTaskMainEvent(VSMenu__Main_SaveFriendRoster);
        else
            SetCurrentTaskMainEvent(VSMenu__Main_OpenFriendMenu);
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =0x00001294
	add r0, r4, r0
	bl VSFriendListMenu__Func_2171368
	cmp r0, #0
	beq _02168D92
	ldr r0, =0x00001294
	add r0, r4, r0
	bl VSFriendListMenu__Func_217137C
	cmp r0, #0
	beq _02168D8C
	ldr r0, =VSMenu__Main_SaveFriendRoster
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_02168D8C:
	ldr r0, =VSMenu__Main_OpenFriendMenu
	bl SetCurrentTaskMainEvent
_02168D92:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_SaveFriendRoster(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);
    UNUSED(work);

    if (TrySaveGameData(SAVE_TYPE_PROFILE))
        SetCurrentTaskMainEvent(VSMenu__Main_OpenFriendMenu);
    else
        SetCurrentTaskMainEvent(VSMenu__Main_FadeToSaveError);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r0, #3
	bl TrySaveGameData
	cmp r0, #0
	beq _02168DC0
	ldr r0, =VSMenu__Main_OpenFriendMenu
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
_02168DC0:
	ldr r0, =VSMenu__Main_FadeToSaveError
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Fades out before the screen that registers a friend code. Online play only.
NONMATCH_FUNC void VSMenu__Main_FadeToRegisterFriend(void)
{
#ifdef NON_MATCHING
    VSMenu__Func_21667F0(VSMENU_TITLE_NONE);
    CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FLOAT_TO_FX32(1.0));
    SetCurrentTaskMainEvent(VSMenu__Main_OpenRegisterFriend);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =0x0000FFFF
	bl VSMenu__Func_21667F0
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
	ldr r0, =VSMenu__Main_OpenRegisterFriend
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_OpenRegisterFriend(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    if (IsDrawFadeTaskFinished())
    {
        DestroyDrawFadeTask();
        VSMenu__SetBackgroundScroll(0);
        VSMenu__SetHeaderVisible(FALSE);
        VSRegisterFriendCodeMenu__Create(&work->registerFriendCode, 0);
        SetCurrentTaskMainEvent(VSMenu__Main_AwaitRegisterFriend);
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _02168E28
	bl DestroyDrawFadeTask
	mov r0, #0
	bl VSMenu__SetBackgroundScroll
	mov r0, #0
	bl VSMenu__SetHeaderVisible
	ldr r0, =0x00001864
	mov r1, #0
	add r0, r4, r0
	bl VSRegisterFriendCodeMenu__Create
	ldr r0, =VSMenu__Main_AwaitRegisterFriend
	bl SetCurrentTaskMainEvent
_02168E28:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitRegisterFriend(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    if (VSRegisterFriendCodeMenu__IsActive(&work->registerFriendCode))
    {
        if (VSRegisterFriendCodeMenu__Func_2172A18(&work->registerFriendCode))
            SetCurrentTaskMainEvent(VSMenu__Main_SaveNewFriend);
        else
            SetCurrentTaskMainEvent(VSMenu__Main_RestoreScreen);
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =0x00001864
	add r0, r4, r0
	bl VSRegisterFriendCodeMenu__IsActive
	cmp r0, #0
	beq _02168E6A
	ldr r0, =0x00001864
	add r0, r4, r0
	bl VSRegisterFriendCodeMenu__Func_2172A18
	cmp r0, #0
	beq _02168E64
	ldr r0, =VSMenu__Main_SaveNewFriend
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_02168E64:
	ldr r0, =VSMenu__Main_RestoreScreen
	bl SetCurrentTaskMainEvent
_02168E6A:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_SaveNewFriend(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);
    UNUSED(work);

    if (TrySaveGameData(SAVE_TYPE_PROFILE))
        SetCurrentTaskMainEvent(VSMenu__Main_RestoreScreen);
    else
        SetCurrentTaskMainEvent(VSMenu__Main_FadeToSaveError);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r0, #3
	bl TrySaveGameData
	cmp r0, #0
	beq _02168E98
	ldr r0, =VSMenu__Main_RestoreScreen
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
_02168E98:
	ldr r0, =VSMenu__Main_FadeToSaveError
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the menu's screens again after the friend code. Online play only.
NONMATCH_FUNC void VSMenu__Main_RestoreScreen(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);
    UNUSED(work);

    VSMenu__SetBackgroundScroll(VSMENU_BACKGROUND_BOTH);
    VSMenuBackground__Create(VSMENU_BACKGROUND_BOTH);
    VSMenu__SetHeaderVisible(TRUE);
    VSMenuNetworkMessage__Create(FALSE);
    G2S_SetBG0Priority(0);
    G2S_SetBG3Priority(3);
    GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
    CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_FADE_TO_BLACK, FLOAT_TO_FX32(1.0));
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitRestoreFade);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r0, #3
	bl VSMenu__SetBackgroundScroll
	mov r0, #3
	bl VSMenuBackground__Create
	mov r0, #1
	bl VSMenu__SetHeaderVisible
	mov r0, #0
	bl VSMenuNetworkMessage__Create
	ldr r0, =0x04001008
	mov r1, #3
	ldrh r2, [r0, #0]
	bic r2, r1
	strh r2, [r0]
	ldrh r2, [r0, #6]
	bic r2, r1
	mov r1, #3
	orr r1, r2
	strh r1, [r0, #6]
	sub r0, #8
	ldr r2, [r0, #0]
	ldr r1, =0xFFFFE0FF
	and r2, r1
	mov r1, #0x19
	lsl r1, r1, #8
	orr r1, r2
	str r1, [r0]
	mov r0, #2
	lsl r1, r0, #0xb
	bl CreateDrawFadeTask
	ldr r0, =VSMenu__Main_AwaitRestoreFade
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitRestoreFade(void)
{
#ifdef NON_MATCHING
    if (IsDrawFadeTaskFinished())
    {
        DestroyDrawFadeTask();
        SetCurrentTaskMainEvent(VSMenu__Main_OpenFriendMenu);
    }
#else
    // clang-format off
	push {r3, lr}
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _02168F28
	bl DestroyDrawFadeTask
	ldr r0, =VSMenu__Main_OpenFriendMenu
	bl SetCurrentTaskMainEvent
_02168F28:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// One's own friend code. Online play only.
NONMATCH_FUNC void VSMenu__Main_OpenOwnFriendCode(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    VSMenu__Func_21667F0(VSMENU_TITLE_OWN_CODE);
    VSViewFriendCodeMenu__Create(&work->viewFriendCode, 0);
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitOwnFriendCode);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #9
	bl VSMenu__Func_21667F0
	ldr r0, =0x0000186C
	mov r1, #0
	add r0, r4, r0
	bl VSViewFriendCodeMenu__Create
	ldr r0, =VSMenu__Main_AwaitOwnFriendCode
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitOwnFriendCode(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    if (VSViewFriendCodeMenu__IsActive(&work->viewFriendCode))
        SetCurrentTaskMainEvent(VSMenu__Main_OpenFriendMenu);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x0000186C
	add r0, r0, r1
	bl VSViewFriendCodeMenu__IsActive
	cmp r0, #0
	beq _02168F7C
	ldr r0, =VSMenu__Main_OpenFriendMenu
	bl SetCurrentTaskMainEvent
_02168F7C:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Back from a match the other player would not repeat: says so.
NONMATCH_FUNC void VSMenu__Main_RematchRefused(void)
{
#ifdef NON_MATCHING
    if (VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_17)
        VSMenu__Func_21667F0(VSMENU_TITLE_WIFI);
    else
        VSMenu__Func_21667F0(VSMENU_TITLE_TOP);

    VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_REMATCH_REFUSED);
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitRefusedMessage);
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__GetStatus
	cmp r0, #0x11
	bne _02168F9E
	mov r0, #4
	bl VSMenu__Func_21667F0
	b _02168FA4
_02168F9E:
	mov r0, #0
	bl VSMenu__Func_21667F0
_02168FA4:
	mov r0, #0x44
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_AwaitRefusedMessage
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Offers to accept once the message is on the screen.
NONMATCH_FUNC void VSMenu__Main_AwaitRefusedMessage(void)
{
#ifdef NON_MATCHING
    if (VSMenu__CheckNetworkMessageMain())
    {
        OpenDialog(CONFIRMBUTTONS_TYPE_OK);
        SetCurrentTaskMainEvent(VSMenu__Main_AwaitRefusedOK);
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	bl VSMenu__CheckNetworkMessageMain
	cmp r0, #0
	beq _02168FDE
	bl VSMenu__GetYesNoButton
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #5
	bl ConfirmButtons__Open
	ldr r0, =VSMenu__Main_AwaitRefusedOK
	bl SetCurrentTaskMainEvent
_02168FDE:
	add sp, #8
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Then goes to the top menu, or to the lobby while still online.
NONMATCH_FUNC void VSMenu__Main_AwaitRefusedOK(void)
{
#ifdef NON_MATCHING
    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            CloseDialogNow();
            SetCurrentTaskMainEvent(VSMenu__Main_FadeToNetworkError);
            break;

        case VSROOMMANAGER_STATUS_25:
            CloseDialogNow();
            SetCurrentTaskMainEvent(VSMenu__Main_FadeToSaveError);
            break;

        default:
            if (ProcessDialog())
            {
                if (ConfirmButtons__GetSelection(VSMenu__GetYesNoButton()) == CONFIRMBUTTONS_SELECTION_OK)
                {
                    VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NONE);

                    if (VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_17)
                        SetCurrentTaskMainEvent(VSMenu__Main_OpenLobbyMenu);
                    else
                        SetCurrentTaskMainEvent(VSMenu__Main_OpenTopMenu);
                }
                else
                {
                    SetCurrentTaskMainEvent(VSMenu__Main_OpenTopMenu);
                }
            }
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__GetStatus
	cmp r0, #0
	beq _02168FF8
	cmp r0, #0x19
	beq _02169028
	b _02169058
_02168FF8:
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Close
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	bne _02169020
_0216900C:
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216900C
_02169020:
	ldr r0, =VSMenu__Main_FadeToNetworkError
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
_02169028:
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Close
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	bne _02169050
_0216903C:
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216903C
_02169050:
	ldr r0, =VSMenu__Main_FadeToSaveError
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
_02169058:
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216909C
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _02169096
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	bl VSRoomManager__GetStatus
	cmp r0, #0x11
	bne _0216908E
	ldr r0, =VSMenu__Main_OpenLobbyMenu
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
_0216908E:
	ldr r0, =VSMenu__Main_OpenTopMenu
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
_02169096:
	ldr r0, =VSMenu__Main_OpenTopMenu
	bl SetCurrentTaskMainEvent
_0216909C:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Asks whether to leave for the settings of Nintendo Wi-Fi Connection. Online play only.
NONMATCH_FUNC void VSMenu__Main_AskWiFiSettings(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);
    UNUSED(work);

    VSMenu__Func_21667F0(VSMENU_TITLE_WIFI);
    VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_ASK_SETTINGS);
    OpenDialog(CONFIRMBUTTONS_TYPE_YES_NO);
    SetCurrentTaskMainEvent(VSMenu__Main_AwaitWiFiSettingsAnswer);
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r0, #4
	bl VSMenu__Func_21667F0
	mov r0, #0x29
	bl VSMenu__SetNetworkMessageSequence
	bl VSMenu__GetYesNoButton
	mov r2, #1
	str r2, [sp]
	mov r1, #0
	mov r3, #5
	str r1, [sp, #4]
	bl ConfirmButtons__Open
	ldr r0, =VSMenu__Main_AwaitWiFiSettingsAnswer
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitWiFiSettingsAnswer(void)
{
#ifdef NON_MATCHING
    if (!ProcessDialog())
        return;

    switch (ConfirmButtons__GetSelection(VSMenu__GetYesNoButton()))
    {
        case CONFIRMBUTTONS_SELECTION_YES:
            VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NONE);
            SetCurrentTaskMainEvent(VSMenu__Main_ShowSaving);
            break;

        case CONFIRMBUTTONS_SELECTION_NO:
            VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NONE);
            SetCurrentTaskMainEvent(VSMenu__Main_OpenWiFiMenu);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _02169132
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #0
	beq _02169118
	cmp r0, #1
	beq _02169126
	pop {r3, pc}
_02169118:
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_ShowSaving
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
_02169126:
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_OpenWiFiMenu
	bl SetCurrentTaskMainEvent
_02169132:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_ShowSaving(void)
{
#ifdef NON_MATCHING
    VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_SAVING_SETTINGS);
    SetCurrentTaskMainEvent(VSMenu__Main_SaveForWiFiSettings);
#else
    // clang-format off
	push {r3, lr}
	mov r0, #0
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_SaveForWiFiSettings
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The settings restart the game: everything is saved first. Online play only.
NONMATCH_FUNC void VSMenu__Main_SaveForWiFiSettings(void)
{
#ifdef NON_MATCHING
    if (VSMenu__CheckNetworkMessageMain())
    {
        VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

        CreateSaveGameWorker(&work->saveWorker, SAVE_TYPE_ALL_2, SAVE_PRIORITY);
        SetCurrentTaskMainEvent(VSMenu__Main_AwaitSaveForWiFiSettings);
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSMenu__CheckNetworkMessageMain
	cmp r0, #0
	beq _02169178
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x0000187C
	mov r2, #0x18
	add r0, r0, r1
	mov r1, #9
	bl CreateSaveGameWorker
	ldr r0, =VSMenu__Main_AwaitSaveForWiFiSettings
	bl SetCurrentTaskMainEvent
_02169178:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitSaveForWiFiSettings(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    if (AwaitSaveGameCompletion(&work->saveWorker))
    {
        if (GetSaveGameSuccess(&work->saveWorker))
        {
            VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NONE);
            SetCurrentTaskMainEvent(VSMenu__Main_GotoWiFiSettings);
        }
        else
        {
            SetCurrentTaskMainEvent(VSMenu__Main_FadeToSaveError);
        }
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =0x0000187C
	add r0, r4, r0
	bl AwaitSaveGameCompletion
	cmp r0, #0
	beq _021691C0
	ldr r0, =0x0000187C
	add r0, r4, r0
	bl GetSaveGameSuccess
	cmp r0, #0
	beq _021691BA
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	ldr r0, =VSMenu__Main_GotoWiFiSettings
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_021691BA:
	ldr r0, =VSMenu__Main_FadeToSaveError
	bl SetCurrentTaskMainEvent
_021691C0:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_GotoWiFiSettings(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);
    UNUSED(work);

    if (VSRoomManager__InitNetwork())
    {
        VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NONE);
        CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS, FLOAT_TO_FX32(1.0));
        FadeSysTrack(TRACK_FADE_FRAMES);
        SetCurrentTaskMainEvent(VSMenu__Main_LeaveForWiFiSettings);
    }
    else
    {
        VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NETWORK_NOTICE);
        OpenDialog(CONFIRMBUTTONS_TYPE_OK);
        SetCurrentTaskMainEvent(VSMenu__Main_AwaitSettingsNoticeOK);
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	bl VSRoomManager__InitNetwork
	cmp r0, #0
	beq _0216920C
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	mov r1, #1
	mov r0, #5
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	mov r0, #0xc
	bl FadeSysTrack
	ldr r0, =VSMenu__Main_LeaveForWiFiSettings
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_0216920C:
	mov r0, #0x1c
	bl VSMenu__SetNetworkMessageSequence
	bl VSMenu__GetYesNoButton
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #5
	bl ConfirmButtons__Open
	ldr r0, =VSMenu__Main_AwaitSettingsNoticeOK
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_AwaitSettingsNoticeOK(void)
{
#ifdef NON_MATCHING
    if (ProcessDialog() && ConfirmButtons__GetSelection(VSMenu__GetYesNoButton()) == CONFIRMBUTTONS_SELECTION_OK)
    {
        VSMenu__SetNetworkMessageSequence(VSMENU_MESSAGE_NONE);
        CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS, FLOAT_TO_FX32(1.0));
        FadeSysTrack(TRACK_FADE_FRAMES);
        SetCurrentTaskMainEvent(VSMenu__Main_LeaveForWiFiSettings);
    }
#else
    // clang-format off
	push {r3, lr}
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__Process
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216927E
	bl VSMenu__GetYesNoButton
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _0216927E
	ldr r0, =0x0000FFFF
	bl VSMenu__SetNetworkMessageSequence
	mov r1, #1
	mov r0, #5
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	mov r0, #0xc
	bl FadeSysTrack
	ldr r0, =VSMenu__Main_LeaveForWiFiSettings
	bl SetCurrentTaskMainEvent
_0216927E:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Online play only.
NONMATCH_FUNC void VSMenu__Main_LeaveForWiFiSettings(void)
{
#ifdef NON_MATCHING
    if (IsDrawFadeTaskFinished())
    {
        VSMenu__Destroy(VSMenu__Singleton);
        DestroyVSRoomManager();
        ReleaseSysSound();
        RequestNewSysEventChange(SYSEVENT_NETCONFIG);
        NextSysEvent();
        DestroyCurrentTask();
    }
#else
    // clang-format off
	push {r3, lr}
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _021692B0
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl VSMenu__Destroy
	bl DestroyVSRoomManager
	bl ReleaseSysSound
	mov r0, #0x21
	bl RequestNewSysEventChange
	bl NextSysEvent
	bl DestroyCurrentTask
_021692B0:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The connection was lost: to black, then the screen of network errors.
NONMATCH_FUNC void VSMenu__Main_FadeToNetworkError(void)
{
#ifdef NON_MATCHING
    if (renderCoreGFXControlA.brightness != RENDERCORE_BRIGHTNESS_BLACK || renderCoreGFXControlB.brightness != RENDERCORE_BRIGHTNESS_BLACK)
        CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FLOAT_TO_FX32(1.0));

    SetCurrentTaskMainEvent(VSMenu__Main_LeaveForNetworkError);
#else
    // clang-format off
	push {r3, lr}
	ldr r1, =renderCoreGFXControlA+0x00000040
	mov r0, #0x18
	ldrsh r2, [r1, r0]
	mov r1, r0
	sub r1, #0x28
	cmp r2, r1
	bne _021692D2
	ldr r1, =renderCoreGFXControlB+0x00000040
	ldrsh r1, [r1, r0]
	sub r0, #0x28
	cmp r1, r0
	beq _021692DA
_021692D2:
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
_021692DA:
	ldr r0, =VSMenu__Main_LeaveForNetworkError
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Leaves for it.
NONMATCH_FUNC void VSMenu__Main_LeaveForNetworkError(void)
{
#ifdef NON_MATCHING
    if (IsDrawFadeTaskFinished())
    {
        DestroyDrawFadeTask();
        VSMenu__Destroy(VSMenu__Singleton);
        DestroyVSRoomManager();
        ReleaseSysSound();
        RequestNewSysEventChange(SYSEVENT_NETWORK_ERROR_MENU);
        NextSysEvent();
        DestroyCurrentTask();
    }
#else
    // clang-format off
	push {r3, lr}
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _0216931C
	bl DestroyDrawFadeTask
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl VSMenu__Destroy
	bl DestroyVSRoomManager
	bl ReleaseSysSound
	mov r0, #0x1a
	bl RequestNewSysEventChange
	bl NextSysEvent
	bl DestroyCurrentTask
_0216931C:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The save data could not be used: to black, then the warning about it.
NONMATCH_FUNC void VSMenu__Main_FadeToSaveError(void)
{
#ifdef NON_MATCHING
    if (renderCoreGFXControlA.brightness != RENDERCORE_BRIGHTNESS_BLACK || renderCoreGFXControlB.brightness != RENDERCORE_BRIGHTNESS_BLACK)
        CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FLOAT_TO_FX32(1.0));

    SetCurrentTaskMainEvent(VSMenu__Main_LeaveForSaveError);
#else
    // clang-format off
	push {r3, lr}
	ldr r1, =renderCoreGFXControlA+0x00000040
	mov r0, #0x18
	ldrsh r2, [r1, r0]
	mov r1, r0
	sub r1, #0x28
	cmp r2, r1
	bne _0216933E
	ldr r1, =renderCoreGFXControlB+0x00000040
	ldrsh r1, [r1, r0]
	sub r0, #0x28
	cmp r1, r0
	beq _02169346
_0216933E:
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
_02169346:
	ldr r0, =VSMenu__Main_LeaveForSaveError
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Leaves for it.
NONMATCH_FUNC void VSMenu__Main_LeaveForSaveError(void)
{
#ifdef NON_MATCHING
    if (IsDrawFadeTaskFinished())
    {
        DestroyDrawFadeTask();
        VSMenu__Destroy(VSMenu__Singleton);
        DestroyVSRoomManager();
        ReleaseSysSound();
        RequestNewSysEventChange(SYSEVENT_CORRUPT_SAVE_WARNING);
        NextSysEvent();
        DestroyCurrentTask();
    }
#else
    // clang-format off
	push {r3, lr}
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _02169388
	bl DestroyDrawFadeTask
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl VSMenu__Destroy
	bl DestroyVSRoomManager
	bl ReleaseSysSound
	mov r0, #0x20
	bl RequestNewSysEventChange
	bl NextSysEvent
	bl DestroyCurrentTask
_02169388:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The header at rest; opens the title again when another is asked for.
NONMATCH_FUNC void VSMenuHeader__Main_Idle(void)
{
#ifdef NON_MATCHING
    VSMenu *work         = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuHeader *header = &work->header;

    ProcessHeaderAnimators(header);

    if (header->title == VSMENU_TITLE_NONE)
        return;

    if (header->shownTitle != header->title)
    {
        header->shownTitle = header->title;
        AnimatorSprite__SetAnimation(&header->animators[2], header->shownTitle);
        AnimatorSprite__ProcessAnimation(&header->animators[2], NULL, NULL);
    }

    header->animators[2].pos.y = HEADER_TITLE_Y;
    header->titleScale         = HEADER_SCALE_SHUT;
    header->timer              = 0;
    SetCurrentTaskMainEvent(VSMenuHeader__Main_OpenTitle);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r6, r0
	add r6, #0x30
	mov r0, #5
	mov r5, r6
	lsl r0, r0, #6
	add r5, #0x14
	add r4, r6, r0
	cmp r5, r4
	beq _021693BE
	mov r7, #0
_021693AE:
	mov r0, r5
	mov r1, r7
	mov r2, r7
	bl AnimatorSprite__ProcessAnimation
	add r5, #0x64
	cmp r5, r4
	bne _021693AE
_021693BE:
	ldrh r1, [r6, #8]
	ldr r0, =0x0000FFFF
	cmp r1, r0
	beq _021693F6
	ldrh r0, [r6, #0xa]
	mov r4, r6
	add r4, #0xdc
	cmp r0, r1
	beq _021693E4
	strh r1, [r6, #0xa]
	ldrh r1, [r6, #0xa]
	mov r0, r4
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
_021693E4:
	mov r0, #4
	strh r0, [r4, #0xa]
	ldr r0, =0x00000199
	str r0, [r6, #0x10]
	mov r0, #0
	strh r0, [r6, #0xc]
	ldr r0, =VSMenuHeader__Main_OpenTitle
	bl SetCurrentTaskMainEvent
_021693F6:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The title unfolds.
NONMATCH_FUNC void VSMenuHeader__Main_OpenTitle(void)
{
#ifdef NON_MATCHING
    VSMenu *work         = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuHeader *header = &work->header;
    s32 percent;

    ProcessHeaderAnimators(header);

    header->timer++;
    percent                    = (s16)(FX32_FROM_WHOLE(header->timer) / HEADER_DURATION);
    header->animators[2].pos.y = TweenValue(HEADER_TITLE_Y, HEADER_TITLE_Y_OPEN, percent, -FLOAT_TO_FX32(2.0));
    header->titleScale         = TweenValue(HEADER_SCALE_SHUT, FLOAT_TO_FX32(1.0), percent, -FLOAT_TO_FX32(2.0));

    if (header->timer > HEADER_DURATION)
    {
        header->timer = 0;
        SetCurrentTaskMainEvent(VSMenuHeader__Main_ShowTitle);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r6, r0
	add r6, #0x30
	mov r0, #5
	mov r5, r6
	lsl r0, r0, #6
	add r5, #0x14
	add r4, r6, r0
	cmp r5, r4
	beq _02169436
	mov r7, #0
_02169426:
	mov r0, r5
	mov r1, r7
	mov r2, r7
	bl AnimatorSprite__ProcessAnimation
	add r5, #0x64
	cmp r5, r4
	bne _02169426
_02169436:
	ldrh r0, [r6, #0xc]
	ldr r3, =0xFFFFE000
	add r0, r0, #1
	strh r0, [r6, #0xc]
	ldrh r0, [r6, #0xc]
	lsl r1, r0, #0xc
	asr r0, r1, #4
	lsr r0, r0, #0x1b
	add r0, r1, r0
	lsl r0, r0, #0xb
	asr r4, r0, #0x10
	mov r0, #4
	mov r1, #6
	mov r2, r4
	bl TweenValue
	mov r1, r6
	add r1, #0xe6
	strh r0, [r1]
	mov r1, #1
	ldr r0, =0x00000199
	ldr r3, =0xFFFFE000
	lsl r1, r1, #0xc
	mov r2, r4
	bl TweenValue
	str r0, [r6, #0x10]
	ldrh r0, [r6, #0xc]
	cmp r0, #0x20
	bls _0216947C
	mov r0, #0
	strh r0, [r6, #0xc]
	ldr r0, =VSMenuHeader__Main_ShowTitle
	bl SetCurrentTaskMainEvent
_0216947C:
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The title stays until another, or none, is asked for.
NONMATCH_FUNC void VSMenuHeader__Main_ShowTitle(void)
{
#ifdef NON_MATCHING
    VSMenu *work         = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuHeader *header = &work->header;

    ProcessHeaderAnimators(header);

    if (header->shownTitle != header->title)
    {
        header->timer = 0;
        SetCurrentTaskMainEvent(VSMenuHeader__Main_CloseTitle);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r6, r0
	add r6, #0x30
	mov r0, #5
	mov r5, r6
	lsl r0, r0, #6
	add r5, #0x14
	add r4, r6, r0
	cmp r5, r4
	beq _021694BE
	mov r7, #0
_021694AE:
	mov r0, r5
	mov r1, r7
	mov r2, r7
	bl AnimatorSprite__ProcessAnimation
	add r5, #0x64
	cmp r5, r4
	bne _021694AE
_021694BE:
	ldrh r1, [r6, #0xa]
	ldrh r0, [r6, #8]
	cmp r1, r0
	beq _021694D0
	mov r0, #0
	strh r0, [r6, #0xc]
	ldr r0, =VSMenuHeader__Main_CloseTitle
	bl SetCurrentTaskMainEvent
_021694D0:
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The title folds away.
NONMATCH_FUNC void VSMenuHeader__Main_CloseTitle(void)
{
#ifdef NON_MATCHING
    VSMenu *work         = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuHeader *header = &work->header;
    s32 percent;

    ProcessHeaderAnimators(header);

    header->timer++;
    percent                    = (s16)(FX32_FROM_WHOLE(header->timer) / HEADER_DURATION);
    header->animators[2].pos.y = TweenValue(HEADER_TITLE_Y_OPEN, HEADER_TITLE_Y_GONE, percent, FLOAT_TO_FX32(2.0));
    header->titleScale         = TweenValue(FLOAT_TO_FX32(1.0), HEADER_SCALE_SHUT, percent, FLOAT_TO_FX32(2.0));

    if (header->timer > HEADER_DURATION)
    {
        header->timer = 0;
        SetCurrentTaskMainEvent(VSMenuHeader__Main_Idle);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r6, r0
	add r6, #0x30
	mov r0, #5
	mov r5, r6
	lsl r0, r0, #6
	add r5, #0x14
	add r4, r6, r0
	cmp r5, r4
	beq _0216950A
	mov r7, #0
_021694FA:
	mov r0, r5
	mov r1, r7
	mov r2, r7
	bl AnimatorSprite__ProcessAnimation
	add r5, #0x64
	cmp r5, r4
	bne _021694FA
_0216950A:
	ldrh r0, [r6, #0xc]
	mov r3, #2
	lsl r3, r3, #0xc
	add r0, r0, #1
	strh r0, [r6, #0xc]
	ldrh r0, [r6, #0xc]
	lsl r1, r0, #0xc
	asr r0, r1, #4
	lsr r0, r0, #0x1b
	add r0, r1, r0
	lsl r0, r0, #0xb
	asr r4, r0, #0x10
	mov r0, #6
	mov r1, #0x1a
	mov r2, r4
	bl TweenValue
	mov r1, r6
	add r1, #0xe6
	strh r0, [r1]
	mov r0, #1
	lsl r0, r0, #0xc
	ldr r1, =0x00000199
	mov r2, r4
	lsl r3, r0, #1
	bl TweenValue
	str r0, [r6, #0x10]
	ldrh r0, [r6, #0xc]
	cmp r0, #0x20
	bls _02169552
	mov r0, #0
	strh r0, [r6, #0xc]
	ldr r0, =VSMenuHeader__Main_Idle
	bl SetCurrentTaskMainEvent
_02169552:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the header.
NONMATCH_FUNC void VSMenuHeader__Main_Draw(void)
{
#ifdef NON_MATCHING
    VSMenu *work         = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuHeader *header = &work->header;
    AnimatorSprite *title;

    if (!header->visible)
        return;

    AnimatorSprite__DrawFrame(&header->animators[0]);
    AnimatorSprite__DrawFrame(&header->animators[1]);

    if (header->titleScale <= 0)
        return;

    title = &header->animators[2];
    if (header->titleScale == FLOAT_TO_FX32(1.0))
    {
        AnimatorSprite__DrawFrame(title);
    }
    else
    {
        title->pos.x += 3;
        AnimatorSprite__DrawFrameRotoZoom(title, FLOAT_TO_FX32(1.0), header->titleScale, 0);
        title->pos.x -= 3;
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #5
	add r4, #0x30
	lsl r0, r0, #6
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _021695BC
	mov r0, r4
	add r0, #0x14
	bl AnimatorSprite__DrawFrame
	mov r0, r4
	add r0, #0x78
	bl AnimatorSprite__DrawFrame
	ldr r0, [r4, #0x10]
	cmp r0, #0
	ble _021695BC
	mov r1, #1
	mov r5, r4
	lsl r1, r1, #0xc
	add r5, #0xdc
	cmp r0, r1
	bne _021695A2
	mov r0, r5
	bl AnimatorSprite__DrawFrame
	pop {r3, r4, r5, pc}
_021695A2:
	mov r0, #8
	ldrsh r0, [r5, r0]
	mov r3, #0
	add r0, r0, #3
	strh r0, [r5, #8]
	ldr r2, [r4, #0x10]
	mov r0, r5
	bl AnimatorSprite__DrawFrameRotoZoom
	mov r0, #8
	ldrsh r0, [r5, r0]
	sub r0, r0, #3
	strh r0, [r5, #8]
_021695BC:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Runs the back button.
NONMATCH_FUNC void VSMenuBackButton__Main_Update(void)
{
#ifdef NON_MATCHING
    VSMenu *work             = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuBackButton *button = &work->backButton;
    AnimatorSprite *animator = &button->animator;

    TouchField__Process(&button->touchField);

    if (button->callback != NULL)
    {
        animator->flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        if (button->timer < BACKBUTTON_DURATION)
            button->timer++;
    }
    else
    {
        animator->flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        if (button->timer != 0)
            button->timer--;
    }

    // it does not move: both ends of the slide are the same
    animator->pos.y = TweenValue(BACKBUTTON_Y, BACKBUTTON_Y, (s16)(FX32_FROM_WHOLE(button->timer) / BACKBUTTON_DURATION), FLOAT_TO_FX32(1.0));
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x5d
	lsl r1, r1, #2
	add r4, r0, r1
	mov r0, r4
	mov r5, r4
	add r0, #0x14
	add r5, #0x64
	bl TouchField__Process
	ldr r0, [r4, #0xc]
	ldr r1, [r5, #0x3c]
	cmp r0, #0
	beq _021695FA
	mov r0, #1
	bic r1, r0
	str r1, [r5, #0x3c]
	ldrh r0, [r4, #8]
	cmp r0, #0x10
	bhs _0216960A
	add r0, r0, #1
	strh r0, [r4, #8]
	b _0216960A
_021695FA:
	mov r0, #1
	orr r0, r1
	str r0, [r5, #0x3c]
	ldrh r0, [r4, #8]
	cmp r0, #0
	beq _0216960A
	sub r0, r0, #1
	strh r0, [r4, #8]
_0216960A:
	ldrh r2, [r4, #8]
	mov r0, #0xb0
	mov r1, r0
	lsl r3, r2, #0xc
	asr r2, r3, #3
	lsr r2, r2, #0x1c
	add r2, r3, r2
	lsl r2, r2, #0xc
	mov r3, #1
	asr r2, r2, #0x10
	lsl r3, r3, #0xc
	bl TweenValue
	mov r1, #0
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the back button.
NONMATCH_FUNC void VSMenuBackButton__Main_Draw(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    AnimatorSprite__DrawFrame(&work->backButton.animator);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x76
	lsl r1, r1, #2
	add r0, r0, r1
	bl AnimatorSprite__DrawFrame
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The background's task does nothing: the scrolling is done in the blank.
NONMATCH_FUNC void VSMenuBackground__Main(void)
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
// Scrolls the pattern of the background.
NONMATCH_FUNC void VSMenuBackground__VBlankCallback(void)
{
#ifdef NON_MATCHING
    VSMenu *work                 = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuBackground *background = &work->background;
    u16 pixels;

    background->scroll += SCROLL_SPEED;
    pixels = (u32)(background->scroll << 4) >> 16;

    if (pixels != 0)
    {
        if ((background->engines & VSMENU_BACKGROUND_ENGINE_A) != 0)
        {
            renderCoreGFXControlA.bgPosition[BACKGROUND_3].y = (renderCoreGFXControlA.bgPosition[BACKGROUND_3].y + pixels) & 0x1FF;
            reg_G2_BG3VOFS                                    = renderCoreGFXControlA.bgPosition[BACKGROUND_3].y;
        }

        if ((background->engines & VSMENU_BACKGROUND_ENGINE_B) != 0)
        {
            renderCoreGFXControlB.bgPosition[BACKGROUND_3].y = (renderCoreGFXControlB.bgPosition[BACKGROUND_3].y + pixels) & 0x1FF;
            reg_G2S_DB_BG3VOFS                                = renderCoreGFXControlB.bgPosition[BACKGROUND_3].y;
        }

        background->scroll &= FLOAT_TO_FX32(1.0) - 1;
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r3, #0x8f
	lsl r3, r3, #2
	add r0, r0, r3
	mov r2, #8
	ldrsh r4, [r0, r2]
	ldr r1, =0x00000555
	add r1, r4, r1
	strh r1, [r0, #8]
	ldrsh r1, [r0, r2]
	lsl r1, r1, #4
	lsr r1, r1, #0x10
	beq _021696B8
	ldr r4, [r0, #0xc]
	mov r2, #1
	tst r2, r4
	beq _02169694
	ldr r4, =renderCoreGFXControlA+0x0000000E
	sub r3, #0x3d
	ldrh r2, [r4, #0]
	add r2, r2, r1
	and r2, r3
	strh r2, [r4]
	ldrh r3, [r4, #0]
	ldr r2, =0x0400001E
	strh r3, [r2]
_02169694:
	ldr r3, [r0, #0xc]
	mov r2, #2
	tst r2, r3
	beq _021696AE
	ldr r3, =renderCoreGFXControlB+0x0000000E
	ldrh r2, [r3, #0]
	add r2, r2, r1
	ldr r1, =0x000001FF
	and r1, r2
	strh r1, [r3]
	ldrh r2, [r3, #0]
	ldr r1, =0x0400101E
	strh r2, [r1]
_021696AE:
	mov r1, #8
	ldrsh r2, [r0, r1]
	ldr r1, =0x00000FFF
	and r1, r2
	strh r1, [r0, #8]
_021696B8:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// No message on the screen; opens the window when one is asked for.
NONMATCH_FUNC void VSMenuNetworkMessage__Main_Idle(void)
{
#ifdef NON_MATCHING
    VSMenu *work                  = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuNetworkMessage *message = &work->networkMessage;

    if (message->message != VSMENU_MESSAGE_NONE)
    {
        FontWindowAnimator__InitAnimation(&message->windowAnimator, 1, 8, 0, 0);
        FontWindowAnimator__StartAnimating(&message->windowAnimator);
        SetCurrentTaskMainEvent(VSMenuNetworkMessage__Main_StartOpening);
    }

    FontWindow__PrepareSwapBuffer(&message->fontWindow);
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #4
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x93
	lsl r1, r1, #2
	add r4, r0, r1
	ldrh r2, [r4, #0xc]
	ldr r0, =0x0000FFFF
	cmp r2, r0
	beq _02169716
	sub r1, #0x60
	mov r3, #0
	add r0, r4, r1
	mov r1, #1
	mov r2, #8
	str r3, [sp]
	bl FontWindowAnimator__InitAnimation
	mov r0, #0x7b
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__StartAnimating
	ldr r0, =VSMenuNetworkMessage__Main_StartOpening
	bl SetCurrentTaskMainEvent
_02169716:
	add r4, #0x78
	mov r0, r4
	bl FontWindow__PrepareSwapBuffer
	add sp, #4
	pop {r3, r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Shows the layer of the window as it begins to open.
NONMATCH_FUNC void VSMenuNetworkMessage__Main_StartOpening(void)
{
#ifdef NON_MATCHING
    VSMenu *work                  = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuNetworkMessage *message = &work->networkMessage;

    FontWindowAnimator__DisableFlags(&message->windowAnimator, 0x40);
    GX_SetVisiblePlane(GX_GetVisiblePlane() | GX_PLANEMASK_BG1);
    FontWindowAnimator__ProcessWindowAnim(&message->windowAnimator);
    FontWindow__PrepareSwapBuffer(&message->fontWindow);
    SetCurrentTaskMainEvent(VSMenuNetworkMessage__Main_Opening);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x93
	lsl r1, r1, #2
	add r4, r0, r1
	sub r1, #0x60
	add r0, r4, r1
	mov r1, #0x40
	bl FontWindowAnimator__DisableFlags
	mov r0, #1
	lsl r0, r0, #0x1a
	mov r1, #0x1f
	ldr r2, [r0, #0]
	lsl r1, r1, #8
	and r1, r2
	lsr r3, r1, #8
	ldr r2, [r0, #0]
	ldr r1, =0xFFFFE0FF
	and r2, r1
	mov r1, #2
	orr r1, r3
	lsl r1, r1, #8
	orr r1, r2
	str r1, [r0]
	mov r0, #0x7b
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__ProcessWindowAnim
	add r4, #0x78
	mov r0, r4
	bl FontWindow__PrepareSwapBuffer
	ldr r0, =VSMenuNetworkMessage__Main_Opening
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Once open, starts to write the message.
NONMATCH_FUNC void VSMenuNetworkMessage__Main_Opening(void)
{
#ifdef NON_MATCHING
    VSMenu *work                  = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuNetworkMessage *message = &work->networkMessage;

    FontWindowAnimator__ProcessWindowAnim(&message->windowAnimator);

    if (FontWindowAnimator__IsFinishedAnimating(&message->windowAnimator))
    {
        FontWindowAnimator__SetWindowOpen(&message->windowAnimator);

        if (message->message != VSMENU_MESSAGE_NONE)
        {
            message->shownMessage = message->message;
            FontAnimator__EnableFlags(&message->fontAnimator, 0x40);
            FontAnimator__SetMsgSequence(&message->fontAnimator, message->shownMessage);
            FontAnimator__SetCallback(&message->fontAnimator, VSMenuNetworkMessage__MessageCallback, message);
            CenterMessage(&message->fontAnimator);
            SetCurrentTaskMainEvent(VSMenuNetworkMessage__Main_Print);
        }
        else
        {
            FontWindowAnimator__InitAnimation(&message->windowAnimator, 4, 8, 0, 0);
            FontWindowAnimator__StartAnimating(&message->windowAnimator);
            SetCurrentTaskMainEvent(VSMenuNetworkMessage__Main_Closing);
        }
    }

    FontWindow__PrepareSwapBuffer(&message->fontWindow);
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #4
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x93
	lsl r1, r1, #2
	add r4, r0, r1
	sub r1, #0x60
	add r0, r4, r1
	bl FontWindowAnimator__ProcessWindowAnim
	mov r0, #0x7b
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__IsFinishedAnimating
	cmp r0, #0
	beq _02169852
	mov r0, #0x7b
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__SetWindowOpen
	ldrh r1, [r4, #0xc]
	ldr r0, =0x0000FFFF
	cmp r1, r0
	beq _02169830
	mov r0, #0x4a
	lsl r0, r0, #2
	strh r1, [r4, #0xe]
	add r0, r4, r0
	mov r1, #0x40
	bl FontAnimator__EnableFlags
	mov r0, #0x4a
	lsl r0, r0, #2
	ldrh r1, [r4, #0xe]
	add r0, r4, r0
	bl FontAnimator__SetMsgSequence
	mov r0, #0x4a
	lsl r0, r0, #2
	ldr r1, =VSMenuNetworkMessage__MessageCallback
	add r0, r4, r0
	mov r2, r4
	bl FontAnimator__SetCallback
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #1
	mov r2, #0
	bl FontAnimator__InitStartPos
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0
	bl FontAnimator__GetDialogLineCount
	mov r1, r0
	lsl r2, r1, #4
	lsr r1, r2, #0x1f
	add r1, r2, r1
	asr r2, r1, #1
	mov r1, #0x44
	mov r0, #0x4a
	sub r1, r1, r2
	lsl r0, r0, #2
	lsl r1, r1, #0x10
	add r0, r4, r0
	asr r1, r1, #0x10
	bl FontAnimator__AdvanceLine
	ldr r0, =VSMenuNetworkMessage__Main_Print
	bl SetCurrentTaskMainEvent
	b _02169852
_02169830:
	mov r0, #0x7b
	lsl r0, r0, #2
	mov r3, #0
	add r0, r4, r0
	mov r1, #4
	mov r2, #8
	str r3, [sp]
	bl FontWindowAnimator__InitAnimation
	mov r0, #0x7b
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__StartAnimating
	ldr r0, =VSMenuNetworkMessage__Main_Closing
	bl SetCurrentTaskMainEvent
_02169852:
	add r4, #0x78
	mov r0, r4
	bl FontWindow__PrepareSwapBuffer
	add sp, #4
	pop {r3, r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Writes the message.
NONMATCH_FUNC void VSMenuNetworkMessage__Main_Print(void)
{
#ifdef NON_MATCHING
    VSMenu *work                  = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuNetworkMessage *message = &work->networkMessage;

    FontAnimator__LoadCharacters(&message->fontAnimator, MESSAGE_CHARS_PER_FRAME);

    if (FontAnimator__IsEndOfLine(&message->fontAnimator))
    {
        FontAnimator__DisableFlags(&message->fontAnimator, 0x40);

        if (message->showWaitIcon)
        {
            if ((message->waitIcon.flags & ANIMATOR_FLAG_DISABLE_DRAW) != 0)
            {
                message->waitIcon.flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
                AnimatorSprite__SetAnimation(&message->waitIcon, 0);
                AnimatorSprite__ProcessAnimation(&message->waitIcon, NULL, NULL);
            }
        }
        else
        {
            message->waitIcon.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        }

        SetCurrentTaskMainEvent(VSMenuNetworkMessage__Main_Shown);
    }

    FontWindow__PrepareSwapBuffer(&message->fontWindow);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x93
	lsl r1, r1, #2
	add r4, r0, r1
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0x20
	bl FontAnimator__LoadCharacters
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontAnimator__IsEndOfLine
	cmp r0, #0
	beq _021698E2
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0x40
	bl FontAnimator__DisableFlags
	mov r5, r4
	add r5, #0x14
	ldr r0, [r4, #0x10]
	ldr r1, [r5, #0x3c]
	cmp r0, #0
	beq _021698D6
	mov r0, #1
	tst r0, r1
	beq _021698DC
	mov r0, #1
	bic r1, r0
	str r1, [r5, #0x3c]
	mov r0, r5
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	b _021698DC
_021698D6:
	mov r0, #1
	orr r0, r1
	str r0, [r5, #0x3c]
_021698DC:
	ldr r0, =VSMenuNetworkMessage__Main_Shown
	bl SetCurrentTaskMainEvent
_021698E2:
	add r4, #0x78
	mov r0, r4
	bl FontWindow__PrepareSwapBuffer
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The message is up: writes another when asked for, or closes the window.
NONMATCH_FUNC void VSMenuNetworkMessage__Main_Shown(void)
{
#ifdef NON_MATCHING
    VSMenu *work                  = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuNetworkMessage *message = &work->networkMessage;

    AnimatorSprite__ProcessAnimation(&message->waitIcon, NULL, NULL);

    if (message->message == VSMENU_MESSAGE_NONE)
    {
        FontAnimator__ClearPixels(&message->fontAnimator);
        FontWindowAnimator__InitAnimation(&message->windowAnimator, 4, 8, 0, 0);
        FontWindowAnimator__StartAnimating(&message->windowAnimator);
        message->showWaitIcon = FALSE;
        message->waitIcon.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        SetCurrentTaskMainEvent(VSMenuNetworkMessage__Main_Closing);
    }
    else if (message->shownMessage != message->message)
    {
        FontAnimator__EnableFlags(&message->fontAnimator, 0x40);
        FontAnimator__ClearPixels(&message->fontAnimator);
        message->shownMessage = message->message;
        FontAnimator__SetMsgSequence(&message->fontAnimator, message->shownMessage);
        CenterMessage(&message->fontAnimator);
        message->showWaitIcon = FALSE;
        SetCurrentTaskMainEvent(VSMenuNetworkMessage__Main_Print);
    }

    FontWindow__PrepareSwapBuffer(&message->fontWindow);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x93
	lsl r1, r1, #2
	add r4, r0, r1
	mov r5, r4
	add r5, #0x14
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldrh r1, [r4, #0xc]
	ldr r0, =0x0000FFFF
	cmp r1, r0
	bne _02169954
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontAnimator__ClearPixels
	mov r0, #0x7b
	lsl r0, r0, #2
	mov r3, #0
	add r0, r4, r0
	mov r1, #4
	mov r2, #8
	str r3, [sp]
	bl FontWindowAnimator__InitAnimation
	mov r0, #0x7b
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__StartAnimating
	mov r0, #0
	str r0, [r4, #0x10]
	ldr r1, [r5, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r5, #0x3c]
	ldr r0, =VSMenuNetworkMessage__Main_Closing
	bl SetCurrentTaskMainEvent
	b _021699BE
_02169954:
	ldrh r0, [r4, #0xe]
	cmp r0, r1
	beq _021699BE
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0x40
	bl FontAnimator__EnableFlags
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontAnimator__ClearPixels
	ldrh r1, [r4, #0xc]
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	strh r1, [r4, #0xe]
	bl FontAnimator__SetMsgSequence
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #1
	mov r2, #0
	bl FontAnimator__InitStartPos
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0
	bl FontAnimator__GetDialogLineCount
	mov r1, r0
	lsl r2, r1, #4
	lsr r1, r2, #0x1f
	add r1, r2, r1
	asr r2, r1, #1
	mov r1, #0x44
	mov r0, #0x4a
	sub r1, r1, r2
	lsl r0, r0, #2
	lsl r1, r1, #0x10
	add r0, r4, r0
	asr r1, r1, #0x10
	bl FontAnimator__AdvanceLine
	mov r0, #0
	str r0, [r4, #0x10]
	ldr r0, =VSMenuNetworkMessage__Main_Print
	bl SetCurrentTaskMainEvent
_021699BE:
	add r4, #0x78
	mov r0, r4
	bl FontWindow__PrepareSwapBuffer
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The window closes, and its layer is hidden.
NONMATCH_FUNC void VSMenuNetworkMessage__Main_Closing(void)
{
#ifdef NON_MATCHING
    VSMenu *work                  = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuNetworkMessage *message = &work->networkMessage;

    FontWindowAnimator__ProcessWindowAnim(&message->windowAnimator);

    if (FontWindowAnimator__IsFinishedAnimating(&message->windowAnimator))
    {
        FontWindowAnimator__EnableFlags(&message->windowAnimator, 0x40);
        GX_SetVisiblePlane(GX_GetVisiblePlane() & ~GX_PLANEMASK_BG1);
        FontWindowAnimator__SetWindowOpen(&message->windowAnimator);
        SetCurrentTaskMainEvent(VSMenuNetworkMessage__Main_Idle);
    }

    FontWindow__PrepareSwapBuffer(&message->fontWindow);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x93
	lsl r1, r1, #2
	add r4, r0, r1
	sub r1, #0x60
	add r0, r4, r1
	bl FontWindowAnimator__ProcessWindowAnim
	mov r0, #0x7b
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__IsFinishedAnimating
	cmp r0, #0
	beq _02169A38
	mov r0, #0x7b
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0x40
	bl FontWindowAnimator__EnableFlags
	mov r0, #1
	lsl r0, r0, #0x1a
	mov r1, #0x1f
	ldr r2, [r0, #0]
	lsl r1, r1, #8
	and r1, r2
	lsr r3, r1, #8
	ldr r2, [r0, #0]
	ldr r1, =0xFFFFE0FF
	and r2, r1
	mov r1, #2
	bic r3, r1
	lsl r1, r3, #8
	orr r1, r2
	str r1, [r0]
	mov r0, #0x7b
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__SetWindowOpen
	ldr r0, =VSMenuNetworkMessage__Main_Idle
	bl SetCurrentTaskMainEvent
_02169A38:
	add r4, #0x78
	mov r0, r4
	bl FontWindow__PrepareSwapBuffer
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the window of messages.
NONMATCH_FUNC void VSMenuNetworkMessage__Main_Draw(void)
{
#ifdef NON_MATCHING
    VSMenu *work                  = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuNetworkMessage *message = &work->networkMessage;

    FontWindowAnimator__Draw(&message->windowAnimator);
    FontAnimator__Draw(&message->fontAnimator);
    AnimatorSprite__DrawFrame(&message->waitIcon);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x93
	lsl r1, r1, #2
	add r4, r0, r1
	sub r1, #0x60
	add r0, r4, r1
	bl FontWindowAnimator__Draw
	mov r0, #0x4a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontAnimator__Draw
	add r4, #0x14
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>
