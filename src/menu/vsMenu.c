#include <menu/vsMenu.h>
#include <menu/stageClear.h>
#include <menu/connectionStatusIcon.h>
#include <game/audio/sysSound.h>
#include <game/file/archiveFile.h>
#include <game/game/gameState.h>
#include <game/graphics/background.h>
#include <game/graphics/drawFadeTask.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/spriteUnknown.h>
#include <game/graphics/vramSystem.h>
#include <game/input/touchInput.h>
#include <game/network/vsRoomManager.h>
#include <game/system/allocator.h>
#include <game/system/sysEvent.h>
#include <hub/dockCommon.h>

// --------------------
// CONSTANTS
// --------------------

// files of the archives
#define FILE_LANG_WAITICON   6 // dmwf_lang.bb, beside one for each language
#define FILE_CMN_BACKGROUND  0 // dmwf_cmn.bb
#define FILE_CMN_PATTERN     1
#define FILE_CMN_SPRITES     2
#define FILE_NL_BACKBUTTON   1 // nl.bb
#define FILE_NL_CURSOR       9
#define FILE_NL_SHADOW       0xB
#define FILE_NL_WIFI_ICONS   0xC
#define FILE_NL_WIRELESS     0xD

#define SPRITE_FLAGS (ANIMATOR_FLAG_DISABLE_LOOPING | ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK)

// --------------------
// VARIABLES
// --------------------

Task *VSMenu__Singleton;

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
// Creates the versus menu.
NONMATCH_FUNC void VSMenu__Create(void)
{
#ifdef NON_MATCHING
    VSMenu__Singleton = TaskCreate(VSMenu__Main_OpenTopMenu, VSMenu__Destructor, TASK_FLAG_NONE, 0, VSMENU_PRIORITY_MAIN, TASK_GROUP(0), VSMenu);
    VSMenu__LoadAssets(VSMenu__Singleton);
#else
    // clang-format off
	push {lr}
	sub sp, #0xc
	ldr r0, =0x00002001
	mov r2, #0
	str r0, [sp]
	ldr r0, =0x0000195C
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =VSMenu__Main_OpenTopMenu
	ldr r1, =VSMenu__Destructor
	mov r3, r2
	bl TaskCreate_
	ldr r1, =VSMenu__Singleton
	str r0, [r1]
	bl VSMenu__LoadAssets
	add sp, #0xc
	pop {pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets the title at the top of the screen.
NONMATCH_FUNC void VSMenu__Func_21667F0(u16 title)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    work->header.title = title;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	strh r4, [r0, #0x38]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets the message of the menu's window; VSMENU_MESSAGE_NONE closes it.
NONMATCH_FUNC void VSMenu__SetNetworkMessageSequence(u16 seq)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    work->networkMessage.message = seq;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x96
	lsl r1, r1, #2
	strh r4, [r0, r1]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Has the message been written whole, and is it shown?
NONMATCH_FUNC BOOL VSMenu__CheckNetworkMessageMain(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    return work->networkMessage.tasks[0]->main == VSMenuNetworkMessage__Main_Shown;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x93
	lsl r1, r1, #2
	ldr r0, [r0, r1]
	ldr r2, =VSMenuNetworkMessage__Main_Shown
	ldr r0, [r0, #8]
	cmp r2, r0
	bne _02166838
	mov r0, #1
	pop {r3, pc}
_02166838:
	mov r0, #0
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The menu's font, for the screens it opens.
NONMATCH_FUNC FontWindow *VSMenu__GetFontWindow(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    return &work->networkMessage.fontWindow;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0xb1
	lsl r1, r1, #2
	add r0, r0, r1
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Shows or hides the header.
NONMATCH_FUNC void VSMenu__SetHeaderVisible(BOOL visible)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    work->header.visible = visible;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x17
	lsl r1, r1, #4
	str r4, [r0, r1]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Says which screens' backgrounds scroll.
NONMATCH_FUNC void VSMenu__SetBackgroundScroll(u32 engines)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    work->background.engines = engines;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x92
	lsl r1, r1, #2
	str r4, [r0, r1]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The touch field of the back button.
NONMATCH_FUNC TouchField *VSMenu__GetUnknownTouchField(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    return &work->backButton.touchField;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x62
	lsl r1, r1, #2
	add r0, r0, r1
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Shows the back button and says what it does; NULL takes it away.
NONMATCH_FUNC void VSMenu__SetTouchCallback(TouchAreaCallback callback, void *userData)
{
#ifdef NON_MATCHING
    VSMenu *work              = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuBackButton *button  = &work->backButton;

    button->callback = (void (*)(void *))callback;
    button->context  = userData;

    if (callback != NULL)
        button->touchArea.responseFlags &= ~TOUCHAREA_RESPONSE_NO_BOUNDS_CHECK;
    else
        button->touchArea.responseFlags |= TOUCHAREA_RESPONSE_NO_BOUNDS_CHECK;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =VSMenu__Singleton
	mov r4, r1
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x5d
	lsl r1, r1, #2
	add r2, r0, r1
	str r5, [r2, #0xc]
	str r4, [r2, #0x10]
	cmp r5, #0
	ldr r1, [r2, #0x40]
	beq _021668CA
	mov r0, #0x80
	bic r1, r0
	str r1, [r2, #0x40]
	pop {r3, r4, r5, pc}
_021668CA:
	mov r0, #0x80
	orr r0, r1
	str r0, [r2, #0x40]
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// What the pen is doing on the back button.
NONMATCH_FUNC TouchAreaResponseFlags VSMenu__GetUnknownTouchResponseFlags(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    return work->backButton.touchArea.responseFlags;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x6d
	lsl r1, r1, #2
	ldr r0, [r0, r1]
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The buttons of the menu's dialog.
NONMATCH_FUNC ConfirmButtons *VSMenu__GetYesNoButton(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    return &work->confirmDialog.buttons;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x000014E4
	add r0, r0, r1
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Forgets the menu when its task ends.
NONMATCH_FUNC void VSMenu__Destructor(Task *task)
{
#ifdef NON_MATCHING
    VSMenu__Singleton = NULL;
#else
    // clang-format off
	ldr r0, =VSMenu__Singleton
	mov r1, #0
	str r1, [r0]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Leaves the menu: 0 back to the hub, 1 to the lobby of the match that was made.
NONMATCH_FUNC void VSMenu__ChangeEvent(s32 id)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);
    UNUSED(work);

    VSMenu__SetTouchCallback(NULL, NULL);

    switch (id)
    {
        case 0:
            gameState.talk.state.hubStartAction = HUB_STARTACTION_RESUME_HUB;
            RequestSysEventChange(0);
            DestroyVSRoomManager();
            SetCurrentTaskMainEvent(VSMenu__Main_GotoHubMenu);
            break;

        case 1:
            gameState.talk.state.hubStartAction = HUB_STARTACTION_RESUME_HUB;
            RequestSysEventChange(1);
            SetCurrentTaskMainEvent(VSMenu__Main_LeaveMenu);
            ReleaseSysSound();
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r0, #0
	mov r1, r0
	bl VSMenu__SetTouchCallback
	cmp r4, #0
	beq _02166932
	cmp r4, #1
	beq _0216694A
	pop {r4, pc}
_02166932:
	ldr r0, =gameState+0x000000C0
	mov r1, #1
	strb r1, [r0, #0x1c]
	mov r0, #0
	bl RequestSysEventChange
	bl DestroyVSRoomManager
	ldr r0, =VSMenu__Main_GotoHubMenu
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216694A:
	ldr r1, =gameState+0x000000C0
	mov r0, #1
	strb r0, [r1, #0x1c]
	bl RequestSysEventChange
	ldr r0, =VSMenu__Main_LeaveMenu
	bl SetCurrentTaskMainEvent
	bl ReleaseSysSound
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up both screens and everything of the menu, and chooses where it starts: the top, the menu of Nintendo Wi-Fi
// Connection after its settings, the question of a rematch after a match, or the lobby while still online.
NONMATCH_FUNC void VSMenu__LoadAssets(Task *task)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(task, VSMenu);

    TaskInitWork16(work);
    VRAMSystem__Init(VRAM_MODE_0);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(GX_BGMODE_0);
    renderCurrentDisplay = GX_DISP_SELECT_MAIN_SUB;

    G2_SetBG0Priority(0);
    G2_SetBG1Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(3);
    G2S_SetBG0Priority(0);
    G2S_SetBG1Priority(1);
    G2S_SetBG2Priority(2);
    G2S_SetBG3Priority(3);

    if (renderCoreGFXControlA.brightness != 0)
        CreateDrawFadeTask(renderCoreGFXControlA.brightness < 0 ? DRAW_FADE_TASK_FLAG_FADE_TO_BLACK
                                                                : DRAW_FADE_TASK_FLAG_FADE_TO_BLACK | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS,
                           FLOAT_TO_FX32(1.0));
    else
        CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_APPLY_BRIGHTNESS_TO_SYSTEM | DRAW_FADE_TASK_FLAG_FADE_TO_BLACK, FLOAT_TO_FX32(1.0));

    if (VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_24)
        CreateVSRoomManager();

    VSMenu__LoadMenuAssets();
    VSMenuHeader__Create();
    VSMenuBackButton__Create();
    VSMenuBackground__Create(VSMENU_BACKGROUND_CREATE_TASK | VSMENU_BACKGROUND_BOTH);
    LoadConnectionStatusIconAssets();
    ConfirmDialog__Init(&work->confirmDialog);
    work->connectionMenu = VSConnectionMenu__LoadAssets();
    VSMenuNetworkMessage__Init();
    VSMenuNetworkMessage__Create(TRUE);
    VSMenu__InitButtonList();
    VSFriendListMenu__LoadAssets(&work->friendList);
    VSRegisterFriendCodeMenu__Init(&work->registerFriendCode);
    VSViewFriendCodeMenu__LoadAssets(&work->viewFriendCode);
    InitVSRecordsMenuHandle(&work->records);
    LoadSysSoundVillage();
    PlaySysVillageTrack(FALSE);
    ResetTouchInput();

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            SetTaskMainEvent(task, VSMenu__Main_FadeToNetworkError);
            return;

        case VSROOMMANAGER_STATUS_17:
            RenderCore_DisableSoftReset(TRUE);
            RenderCore_SetNextFoldMode(FOLD_TOGGLE_POWER);
            CreateConnectionStatusIcon(CONNECTION_MODE_NETWORK, FALSE, 0xB, 1, 0, 228, 166);
            break;

        case VSROOMMANAGER_STATUS_25:
            SetTaskMainEvent(task, VSMenu__Main_FadeToSaveError);
            return;
    }

    switch (GetSysEventManager()->prevEventID)
    {
        case SYSEVENT_NETCONFIG:
            SetTaskMainEvent(task, VSMenu__Main_OpenWiFiMenu);
            return;

        case SYSEVENT_VS_STAGE_CLEAR:
            // the other player refused to play again
            if ((gameState.cutscene.field_C & 1) != 0)
            {
                SetTaskMainEvent(task, VSMenu__Main_RematchRefused);
                return;
            }
            break;
    }

    if (VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_17)
        SetTaskMainEvent(task, VSMenu__Main_OpenLobbyMenu);
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x0000195C
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	mov r0, #0
	bl VRAMSystem__Init
	mov r1, #0
	mov r0, #1
	mov r2, r1
	bl GX_SetGraphicsMode
	mov r0, #0
	bl GXS_SetGraphicsMode
	ldr r0, =renderCurrentDisplay
	mov r2, #1
	str r2, [r0]
	ldr r0, =0x04000008
	mov r6, #3
	ldrh r1, [r0, #0]
	mov r3, #2
	mov r7, #3
	bic r1, r6
	strh r1, [r0]
	ldrh r1, [r0, #2]
	bic r1, r6
	orr r1, r2
	strh r1, [r0, #2]
	ldrh r1, [r0, #4]
	bic r1, r6
	orr r1, r3
	strh r1, [r0, #4]
	ldrh r1, [r0, #6]
	bic r1, r6
	orr r1, r7
	strh r1, [r0, #6]
	ldr r1, =0x04001008
	ldrh r0, [r1, #0]
	bic r0, r6
	strh r0, [r1]
	ldrh r0, [r1, #2]
	bic r0, r6
	orr r0, r2
	strh r0, [r1, #2]
	ldrh r0, [r1, #4]
	ldr r2, =renderCoreGFXControlA+0x00000040
	bic r0, r6
	orr r0, r3
	strh r0, [r1, #4]
	ldrh r0, [r1, #6]
	bic r0, r6
	orr r0, r7
	strh r0, [r1, #6]
	mov r0, #0x18
	ldrsh r0, [r2, r0]
	cmp r0, #0
	beq _02166A04
	blt _021669F6
	mov r3, r7
_021669F6:
	lsl r0, r3, #0x10
	mov r1, #1
	lsr r0, r0, #0x10
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	b _02166A0C
_02166A04:
	mov r0, #0x42
	lsr r1, r1, #0xe
	bl CreateDrawFadeTask
_02166A0C:
	bl VSRoomManager__GetStatus
	cmp r0, #0x18
	bne _02166A18
	bl CreateVSRoomManager
_02166A18:
	bl VSMenu__LoadMenuAssets
	bl VSMenuHeader__Create
	bl VSMenuBackButton__Create
	ldr r0, =0x80000003
	bl VSMenuBackground__Create
	bl LoadConnectionStatusIconAssets
	ldr r0, =0x000014E4
	add r0, r4, r0
	bl ConfirmDialog__Init
	bl VSConnectionMenu__LoadAssets
	ldr r1, =0x00000918
	str r0, [r4, r1]
	bl VSMenuNetworkMessage__Init
	mov r0, #1
	bl VSMenuNetworkMessage__Create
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
	bl LoadSysSoundVillage
	mov r0, #0
	bl PlaySysVillageTrack
	bl ResetTouchInput
	bl VSRoomManager__GetStatus
	cmp r0, #0
	beq _02166AB0
	cmp r0, #0x11
	beq _02166A8C
	cmp r0, #0x19
	beq _02166ABC
	b _02166AC8
_02166A8C:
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
	b _02166AC8
_02166AB0:
	ldr r1, =VSMenu__Main_FadeToNetworkError
	mov r0, r5
	bl SetTaskMainEvent
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
_02166ABC:
	ldr r1, =VSMenu__Main_FadeToSaveError
	mov r0, r5
	bl SetTaskMainEvent
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
_02166AC8:
	bl GetSysEventManager
	mov r1, #0xe
	ldrsh r0, [r0, r1]
	cmp r0, #0x10
	beq _02166AE4
	cmp r0, #0x21
	bne _02166AFA
	ldr r1, =VSMenu__Main_OpenWiFiMenu
	mov r0, r5
	bl SetTaskMainEvent
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
_02166AE4:
	ldr r0, =gameState+0x00000080
	ldr r1, [r0, #0x58]
	mov r0, #1
	tst r0, r1
	beq _02166AFA
	ldr r1, =VSMenu__Main_RematchRefused
	mov r0, r5
	bl SetTaskMainEvent
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
_02166AFA:
	bl VSRoomManager__GetStatus
	cmp r0, #0x11
	bne _02166B0A
	ldr r1, =VSMenu__Main_OpenLobbyMenu
	mov r0, r5
	bl SetTaskMainEvent
_02166B0A:
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases everything of the menu.
NONMATCH_FUNC void VSMenu__Destroy(Task *task)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(task, VSMenu);

    ReleaseTouchInput();
    ReleaseVSRecordsMenuHandle(&work->records);
    VSViewFriendCodeMenu__ReleaseAssets(&work->viewFriendCode);
    VSRegisterFriendCodeMenu__Release(&work->registerFriendCode);
    VSFriendListMenu__ReleaseAssets(&work->friendList);
    VSMenu__ReleaseButtonList();
    VSMenuNetworkMessage__Release();
    VSConnectionMenu__ReleaseAssets(work->connectionMenu);
    work->connectionMenu = NULL;
    ConfirmDialog__Release(&work->confirmDialog);
    ReleaseConnectionStatusIconAssets();
    VSMenuBackground__Destroy();
    VSMenuBackButton__Destroy();
    VSMenuHeader__Destroy();
    VSMenu__ReleaseMenuAssets();
#else
    // clang-format off
	push {r4, lr}
	bl GetTaskWork_
	mov r4, r0
	bl ReleaseTouchInput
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
	bl VSMenuNetworkMessage__Release
	ldr r0, =0x00000918
	ldr r0, [r4, r0]
	bl VSConnectionMenu__ReleaseAssets
	ldr r0, =0x00000918
	mov r1, #0
	str r1, [r4, r0]
	ldr r0, =0x000014E4
	add r0, r4, r0
	bl ConfirmDialog__Release
	bl ReleaseConnectionStatusIconAssets
	bl VSMenuBackground__Destroy
	bl VSMenuBackButton__Destroy
	bl VSMenuHeader__Destroy
	bl VSMenu__ReleaseMenuAssets
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads the menu's sprites and texts.
NONMATCH_FUNC void VSMenu__LoadMenuAssets(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    work->archiveLang = ArchiveFile__Load("/bb/dmwf_lang.bb", FILE_LANG_WAITICON, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_IS_COMPRESSED, NULL);
    StageClear__LoadFiles(work->archiveLang, &work->sprWaitIcon, 0, NULL);

    work->archiveLanguage = ArchiveFile__Load("/bb/dmwf_lang.bb", GetGameLanguage(), ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_IS_COMPRESSED, NULL);
    StageClear__LoadFiles(work->archiveLanguage, &work->sprText, 0, &work->mpcText, 1, NULL);

    work->archiveCommon     = ArchiveFile__Load("/bb/dmwf_cmn.bb", FILE_CMN_SPRITES, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_NONE, NULL);
    work->sprButtonShadow   = ArchiveFile__Load("/bb/nl.bb", FILE_NL_SHADOW, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_NONE, NULL);
    work->sprButtonCursor   = ArchiveFile__Load("/bb/nl.bb", FILE_NL_CURSOR, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_NONE, NULL);
    work->sprWirelessIcons  = ArchiveFile__Load("/bb/nl.bb", FILE_NL_WIRELESS, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_NONE, NULL);
    work->sprWiFiIcons      = ArchiveFile__Load("/bb/nl.bb", FILE_NL_WIFI_ICONS, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_NONE, NULL);
    work->sprBackButton     = ArchiveFile__Load("/bb/nl.bb", FILE_NL_BACKBUTTON, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_NONE, NULL);
#else
    // clang-format off
	push {r4, lr}
	sub sp, #8
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r2, #0
	ldr r0, =aBbDmwfLangBb_0
	mov r1, #6
	mov r3, #1
	str r2, [sp]
	bl ArchiveFile__Load
	add r1, r4, #4
	mov r2, #0
	str r0, [r4, #4]
	add r1, #0x28
	mov r3, r2
	bl StageClear__LoadFiles
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _02166C24
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02166C10:
	.hword _02166C1C - _02166C10 - 2
	.hword _02166C1C - _02166C10 - 2
	.hword _02166C1C - _02166C10 - 2
	.hword _02166C1C - _02166C10 - 2
	.hword _02166C1C - _02166C10 - 2
	.hword _02166C1C - _02166C10 - 2
_02166C1C:
	bl RenderCore_GetLanguagePtr
	ldrb r1, [r0, #0]
	b _02166C26
_02166C24:
	mov r1, #1
_02166C26:
	mov r2, #0
	ldr r0, =aBbDmwfLangBb_0
	str r2, [sp]
	mov r3, #1
	bl ArchiveFile__Load
	str r0, [r4, #8]
	mov r0, #1
	add r1, r4, #4
	add r3, r4, #4
	str r0, [sp]
	mov r2, #0
	str r2, [sp, #4]
	ldr r0, [r4, #8]
	add r1, #0x10
	add r3, #8
	bl StageClear__LoadFiles
	mov r2, #0
	ldr r0, =aBbDmwfCmnBb
	str r2, [sp]
	mov r1, #2
	mov r3, r2
	bl ArchiveFile__Load
	str r0, [r4, #0x10]
	mov r2, #0
	ldr r0, =aBbNlBb_3
	str r2, [sp]
	mov r1, #0xb
	mov r3, r2
	bl ArchiveFile__Load
	str r0, [r4, #0x18]
	mov r2, #0
	ldr r0, =aBbNlBb_3
	str r2, [sp]
	mov r1, #9
	mov r3, r2
	bl ArchiveFile__Load
	str r0, [r4, #0x1c]
	mov r2, #0
	ldr r0, =aBbNlBb_3
	str r2, [sp]
	mov r1, #0xd
	mov r3, r2
	bl ArchiveFile__Load
	str r0, [r4, #0x20]
	mov r2, #0
	ldr r0, =aBbNlBb_3
	str r2, [sp]
	mov r1, #0xc
	mov r3, r2
	bl ArchiveFile__Load
	str r0, [r4, #0x24]
	mov r2, #0
	ldr r0, =aBbNlBb_3
	mov r1, #1
	mov r3, r2
	str r2, [sp]
	bl ArchiveFile__Load
	str r0, [r4, #0x28]
	add sp, #8
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Frees them.
NONMATCH_FUNC void VSMenu__ReleaseMenuAssets(void)
{
#ifdef NON_MATCHING
    VSMenu *work = TaskGetWork(VSMenu__Singleton, VSMenu);

    HeapFree(HEAP_USER, work->archiveLang);
    HeapFree(HEAP_USER, work->archiveLanguage);
    HeapFree(HEAP_USER, work->archiveCommon);
    HeapFree(HEAP_USER, work->sprWiFiIcons);
    HeapFree(HEAP_USER, work->sprWirelessIcons);
    HeapFree(HEAP_USER, work->sprButtonCursor);
    HeapFree(HEAP_USER, work->sprButtonShadow);
    HeapFree(HEAP_USER, work->sprBackButton);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, [r4, #4]
	bl _FreeHEAP_USER
	ldr r0, [r4, #8]
	bl _FreeHEAP_USER
	ldr r0, [r4, #0x10]
	bl _FreeHEAP_USER
	ldr r0, [r4, #0x24]
	bl _FreeHEAP_USER
	ldr r0, [r4, #0x20]
	bl _FreeHEAP_USER
	ldr r0, [r4, #0x1c]
	bl _FreeHEAP_USER
	ldr r0, [r4, #0x18]
	bl _FreeHEAP_USER
	ldr r0, [r4, #0x28]
	bl _FreeHEAP_USER
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Creates the title at the top and the frame around it.
NONMATCH_FUNC void VSMenuHeader__Create(void)
{
#ifdef NON_MATCHING
    VSMenu *work         = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuHeader *header = &work->header;
    AnimatorSprite *animator;

    animator = &header->animators[0];
    SpriteUnknown__InitAnimator(animator, work->archiveCommon, 0, SPRITE_FLAGS, FALSE, SpriteUnknown__GetSpriteSizeFromAnim(work->archiveCommon, FALSE, 0), 0xD, 0, 0);
    animator->pos.x = 0;
    animator->pos.y = 0;

    animator = &header->animators[1];
    SpriteUnknown__InitAnimator(animator, work->archiveCommon, 1, SPRITE_FLAGS, FALSE, SpriteUnknown__GetSpriteSizeFromAnim(work->archiveCommon, FALSE, 1), 0xE, 0, 2);
    animator->pos.x = 0;
    animator->pos.y = 0;

    animator = &header->animators[2];
    SpriteUnknown__InitAnimator(animator, work->sprText, 0, SPRITE_FLAGS, FALSE, SpriteUnknown__GetSpriteSize(work->sprText, FALSE), 0xF, 0, 1);
    animator->pos.x = 24;

    header->title      = VSMENU_TITLE_NONE;
    header->shownTitle = 0;
    header->timer      = 0;
    header->titleScale = 0;
    header->visible    = TRUE;

    header->tasks[0] = TaskCreateNoWork(VSMenuHeader__Main_Idle, NULL, TASK_FLAG_NONE, 0, VSMENU_PRIORITY_HEADER, TASK_GROUP(0), "VSMenuHeader");
    header->tasks[1] = TaskCreateNoWork(VSMenuHeader__Main_Draw, NULL, TASK_FLAG_NONE, 0, VSMENU_PRIORITY_HEADER_DRAW, TASK_GROUP(0), "VSMenuHeader");
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #0x14
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r5, r4
	add r5, #0x30
	mov r1, #0
	mov r6, r5
	ldr r0, [r4, #0x10]
	mov r2, r1
	add r6, #0x14
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r2, #0
	str r2, [sp]
	str r0, [sp, #4]
	mov r0, #0xd
	str r0, [sp, #8]
	str r2, [sp, #0xc]
	str r2, [sp, #0x10]
	ldr r1, [r4, #0x10]
	ldr r3, =0x00000804
	mov r0, r6
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	strh r1, [r6, #8]
	strh r1, [r6, #0xa]
	mov r6, r5
	ldr r0, [r4, #0x10]
	mov r2, #1
	add r6, #0x78
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r1, #0
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #0xe
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	mov r0, #2
	str r0, [sp, #0x10]
	ldr r1, [r4, #0x10]
	ldr r3, =0x00000804
	mov r0, r6
	mov r2, #1
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	strh r1, [r6, #8]
	strh r1, [r6, #0xa]
	mov r6, r5
	ldr r0, [r4, #0x14]
	add r6, #0xdc
	bl SpriteUnknown__GetSpriteSize
	mov r2, #0
	str r2, [sp]
	str r0, [sp, #4]
	mov r0, #0xf
	str r0, [sp, #8]
	str r2, [sp, #0xc]
	mov r0, #1
	str r0, [sp, #0x10]
	ldr r1, [r4, #0x14]
	ldr r3, =0x00000804
	mov r0, r6
	bl SpriteUnknown__InitAnimator
	mov r0, #0x18
	strh r0, [r6, #8]
	ldr r0, =0x0000FFFF
	mov r1, #0
	strh r0, [r5, #8]
	strh r1, [r5, #0xa]
	strh r1, [r5, #0xc]
	mov r0, #5
	str r1, [r5, #0x10]
	mov r2, #1
	lsl r0, r0, #6
	str r2, [r5, r0]
	ldr r0, =0x00002042
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSMenuHeader__Main_Idle
	str r1, [sp, #8]
	mov r3, r1
	bl TaskCreate_
	mov r1, #0
	str r0, [r5]
	ldr r0, =0x00002082
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSMenuHeader__Main_Draw
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	str r0, [r5, #4]
	add sp, #0x14
	pop {r3, r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Destroys the header.
NONMATCH_FUNC void VSMenuHeader__Destroy(void)
{
#ifdef NON_MATCHING
    VSMenu *work         = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuHeader *header = &work->header;

    if (header->tasks[0] != NULL)
        DestroyTask(header->tasks[0]);
    if (header->tasks[1] != NULL)
        DestroyTask(header->tasks[1]);

    AnimatorSprite__Release(&header->animators[0]);
    AnimatorSprite__Release(&header->animators[1]);
    AnimatorSprite__Release(&header->animators[2]);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, [r0, #0x30]
	add r4, #0x30
	cmp r0, #0
	beq _02166E10
	bl DestroyTask
_02166E10:
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _02166E1A
	bl DestroyTask
_02166E1A:
	mov r0, r4
	add r0, #0x14
	bl AnimatorSprite__Release
	mov r0, r4
	add r0, #0x78
	bl AnimatorSprite__Release
	add r4, #0xdc
	mov r0, r4
	bl AnimatorSprite__Release
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Creates the back button of the bottom screen.
NONMATCH_FUNC void VSMenuBackButton__Create(void)
{
#ifdef NON_MATCHING
    VSMenu *work             = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuBackButton *button = &work->backButton;
    AnimatorSprite *animator;

    TouchField__Init(&button->touchField);
    button->touchField.mode           = TOUCHFIELD_MODE_0;
    button->touchField.delayDuration1 = 0;
    button->touchField.rectSize2      = 0;

    animator = &button->animator;
    SpriteUnknown__InitAnimator(animator, work->sprBackButton, 0, SPRITE_FLAGS, TRUE, SpriteUnknown__GetSpriteSize(work->sprBackButton, TRUE), 0xF, 0, 1);
    animator->pos.x = 16;
    animator->pos.y = 176;
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);

    TouchField__InitAreaSprite(&button->touchArea, &button->animator, 0, 0, VSMenuBackButton__TouchCallback, button);
    TouchField__AddArea(&button->touchField, &button->touchArea, 0);
    button->callback = NULL;
    button->context  = NULL;

    button->tasks[0] =
        TaskCreateNoWork(VSMenuBackButton__Main_Update, NULL, TASK_FLAG_NONE, 0, VSMENU_PRIORITY_BACKBUTTON, TASK_GROUP(0), "VSMenuBackButton");
    button->tasks[1] =
        TaskCreateNoWork(VSMenuBackButton__Main_Draw, NULL, TASK_FLAG_NONE, 0, VSMENU_PRIORITY_BACKBUTTON_DRAW, TASK_GROUP(0), "VSMenuBackButton");
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #0x14
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r6, r0
	mov r0, #0x5d
	lsl r0, r0, #2
	add r4, r6, r0
	mov r0, r4
	add r0, #0x14
	bl TouchField__Init
	mov r1, #0
	mov r0, r4
	mov r5, r4
	str r1, [r4, #0x20]
	add r0, #0x24
	strb r1, [r0]
	mov r0, r4
	add r0, #0x26
	strb r1, [r0]
	ldr r0, [r6, #0x28]
	mov r1, #1
	add r5, #0x64
	bl SpriteUnknown__GetSpriteSize
	mov r1, #1
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #0xf
	str r0, [sp, #8]
	mov r2, #0
	str r2, [sp, #0xc]
	str r1, [sp, #0x10]
	ldr r1, [r6, #0x28]
	ldr r3, =0x00000804
	mov r0, r5
	bl SpriteUnknown__InitAnimator
	mov r0, #0x10
	strh r0, [r5, #8]
	mov r0, #0xb0
	mov r1, #0
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, =VSMenuBackButton__TouchCallback
	mov r1, r4
	str r0, [sp]
	mov r0, r4
	mov r2, #0
	add r0, #0x2c
	add r1, #0x64
	mov r3, r2
	str r4, [sp, #4]
	bl TouchField__InitAreaSprite
	mov r0, r4
	mov r1, r4
	add r0, #0x14
	add r1, #0x2c
	mov r2, #0
	bl TouchField__AddArea
	mov r1, #0
	str r1, [r4, #0xc]
	ldr r0, =0x00002043
	str r1, [r4, #0x10]
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSMenuBackButton__Main_Update
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	mov r1, #0x5d
	lsl r1, r1, #2
	str r0, [r6, r1]
	mov r1, #0
	ldr r0, =0x00002083
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSMenuBackButton__Main_Draw
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	str r0, [r4, #4]
	add sp, #0x14
	pop {r3, r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Destroys the back button.
NONMATCH_FUNC void VSMenuBackButton__Destroy(void)
{
#ifdef NON_MATCHING
    VSMenu *work             = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuBackButton *button = &work->backButton;

    if (button->tasks[0] != NULL)
        DestroyTask(button->tasks[0]);
    if (button->tasks[1] != NULL)
        DestroyTask(button->tasks[1]);

    AnimatorSprite__Release(&button->animator);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x5d
	lsl r1, r1, #2
	add r4, r0, r1
	ldr r0, [r4, #0]
	cmp r0, #0
	beq _02166F2E
	bl DestroyTask
_02166F2E:
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _02166F38
	bl DestroyTask
_02166F38:
	add r4, #0x64
	mov r0, r4
	bl AnimatorSprite__Release
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the background of the screens asked for, and starts its scrolling.
NONMATCH_FUNC void VSMenuBackground__Create(u32 flags)
{
#ifdef NON_MATCHING
    VSMenu *work                 = TaskGetWork(VSMenu__Singleton, VSMenu);
    VSMenuBackground *background = &work->background;
    Background bg;
    void *file;

    if ((flags & VSMENU_BACKGROUND_BOTH) != 0)
    {
        file = ArchiveFile__Load("/bb/dmwf_cmn.bb", FILE_CMN_BACKGROUND, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_NONE, NULL);

        if ((flags & VSMENU_BACKGROUND_ENGINE_A) != 0)
        {
            G2_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0800, GX_BG_CHARBASE_0x18000, GX_BG_EXTPLTT_01);
            InitBackground(&bg, file, BACKGROUND_FLAG_LOAD_PALETTE | BACKGROUND_FLAG_LOAD_PIXELS | BACKGROUND_FLAG_LOAD_MAPPINGS, FALSE, BACKGROUND_0, 32, 24);
            DrawBackground(&bg);
            renderCoreGFXControlA.bgPosition[BACKGROUND_0].x = renderCoreGFXControlA.bgPosition[BACKGROUND_0].y = 0;
            G2_SetBG0Priority(0);
        }

        if ((flags & VSMENU_BACKGROUND_ENGINE_B) != 0)
        {
            G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0800, GX_BG_CHARBASE_0x1c000, GX_BG_EXTPLTT_01);
            InitBackground(&bg, file, BACKGROUND_FLAG_LOAD_PALETTE | BACKGROUND_FLAG_LOAD_PIXELS | BACKGROUND_FLAG_LOAD_MAPPINGS, TRUE, BACKGROUND_0, 32, 24);
            bg.position.y = HW_LCD_HEIGHT;
            DrawBackground(&bg);
            renderCoreGFXControlB.bgPosition[BACKGROUND_0].x = renderCoreGFXControlB.bgPosition[BACKGROUND_0].y = 0;
            G2S_SetBG0Priority(0);
        }

        HeapFree(HEAP_USER, file);
        file = ArchiveFile__Load("/bb/dmwf_cmn.bb", FILE_CMN_PATTERN, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_NONE, NULL);

        if ((flags & VSMENU_BACKGROUND_ENGINE_A) != 0)
        {
            G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000, GX_BG_CHARBASE_0x00000);
            InitBackground(&bg, file, BACKGROUND_FLAG_LOAD_PALETTE | BACKGROUND_FLAG_LOAD_PIXELS | BACKGROUND_FLAG_LOAD_MAPPINGS, FALSE, BACKGROUND_3, 32, 32);
            DrawBackground(&bg);
            renderCoreGFXControlA.bgPosition[BACKGROUND_3].x = renderCoreGFXControlA.bgPosition[BACKGROUND_3].y = 0;
            G2_SetBG3Priority(3);
            GX_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
        }

        if ((flags & VSMENU_BACKGROUND_ENGINE_B) != 0)
        {
            G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000, GX_BG_CHARBASE_0x00000);
            InitBackground(&bg, file, BACKGROUND_FLAG_LOAD_PALETTE | BACKGROUND_FLAG_LOAD_PIXELS | BACKGROUND_FLAG_LOAD_MAPPINGS, TRUE, BACKGROUND_3, 32, 32);
            DrawBackground(&bg);
            renderCoreGFXControlB.bgPosition[BACKGROUND_3].x = renderCoreGFXControlB.bgPosition[BACKGROUND_3].y = 0;
            G2S_SetBG3Priority(3);
            GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
        }

        HeapFree(HEAP_USER, file);
    }

    if ((flags & VSMENU_BACKGROUND_CREATE_TASK) != 0)
    {
        background->scroll  = 0;
        background->engines = VSMENU_BACKGROUND_BOTH;
        background->task    = TaskCreateNoWork(VSMenuBackground__Main, NULL, TASK_FLAG_NONE, 0, VSMENU_PRIORITY_BACKGROUND, TASK_GROUP(0), "VSMenuBackground");
        RenderCore_SetVBlankCallback(VSMenuBackground__VBlankCallback);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x58
	mov r5, r0
	ldr r0, =VSMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x8f
	lsl r1, r1, #2
	add r4, r0, r1
	mov r0, #3
	tst r0, r5
	bne _02166F64
	b _021670D0
_02166F64:
	mov r1, #0
	ldr r0, =aBbDmwfCmnBb
	mov r2, r1
	mov r3, r1
	str r1, [sp]
	bl ArchiveFile__Load
	mov r6, r0
	mov r0, #1
	mov r7, r5
	and r7, r0
	beq _02166FBA
	ldr r2, =0x04000008
	mov r0, #0x43
	ldrh r1, [r2, #0]
	mov r3, #0
	and r1, r0
	add r0, #0xd5
	orr r0, r1
	strh r0, [r2]
	str r3, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	mov r0, #0x18
	str r0, [sp, #8]
	add r0, sp, #0x10
	mov r1, r6
	mov r2, #0x38
	bl InitBackground
	add r0, sp, #0x10
	bl DrawBackground
	ldr r0, =renderCoreGFXControlA
	mov r1, #0
	strh r1, [r0, #2]
	ldrh r1, [r0, #2]
	strh r1, [r0]
	ldr r1, =0x04000008
	mov r0, #3
	ldrh r2, [r1, #0]
	bic r2, r0
	strh r2, [r1]
_02166FBA:
	mov r0, #2
	and r0, r5
	str r0, [sp, #0xc]
	beq _02167006
	ldr r2, =0x04001008
	mov r0, #0x43
	ldrh r1, [r2, #0]
	mov r3, #1
	and r1, r0
	add r0, #0xd9
	orr r0, r1
	strh r0, [r2]
	mov r0, #0
	str r0, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	mov r0, #0x18
	str r0, [sp, #8]
	add r0, sp, #0x10
	mov r1, r6
	mov r2, #0x38
	bl InitBackground
	mov r0, #0xc0
	str r0, [sp, #0x1c]
	add r0, sp, #0x10
	bl DrawBackground
	ldr r0, =renderCoreGFXControlB
	mov r1, #0
	strh r1, [r0, #2]
	ldrh r1, [r0, #2]
	strh r1, [r0]
	ldr r1, =0x04001008
	mov r0, #3
	ldrh r2, [r1, #0]
	bic r2, r0
	strh r2, [r1]
_02167006:
	mov r0, r6
	bl _FreeHEAP_USER
	mov r2, #0
	ldr r0, =aBbDmwfCmnBb
	mov r1, #1
	mov r3, r2
	str r2, [sp]
	bl ArchiveFile__Load
	mov r6, r0
	cmp r7, #0
	beq _02167072
	ldr r2, =0x0400000E
	mov r0, #0x43
	ldrh r1, [r2, #0]
	mov r3, #0
	and r1, r0
	lsr r0, r2, #0x11
	orr r0, r1
	strh r0, [r2]
	mov r0, #3
	str r0, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	str r0, [sp, #8]
	add r0, sp, #0x10
	mov r1, r6
	mov r2, #0x38
	bl InitBackground
	add r0, sp, #0x10
	bl DrawBackground
	ldr r0, =renderCoreGFXControlA
	mov r1, #0
	strh r1, [r0, #0xe]
	ldrh r1, [r0, #0xe]
	strh r1, [r0, #0xc]
	ldr r0, =0x0400000E
	mov r1, #3
	ldrh r2, [r0, #0]
	bic r2, r1
	mov r1, #3
	orr r1, r2
	strh r1, [r0]
	sub r0, #0xe
	ldr r2, [r0, #0]
	ldr r1, =0xFFFFE0FF
	and r2, r1
	mov r1, #0x19
	lsl r1, r1, #8
	orr r1, r2
	str r1, [r0]
_02167072:
	ldr r0, [sp, #0xc]
	cmp r0, #0
	beq _021670CA
	ldr r2, =0x0400100E
	mov r0, #0x43
	ldrh r1, [r2, #0]
	mov r3, #1
	and r1, r0
	lsr r0, r2, #0x11
	orr r0, r1
	strh r0, [r2]
	mov r0, #3
	str r0, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	str r0, [sp, #8]
	add r0, sp, #0x10
	mov r1, r6
	mov r2, #0x38
	bl InitBackground
	add r0, sp, #0x10
	bl DrawBackground
	ldr r0, =renderCoreGFXControlB
	mov r1, #0
	strh r1, [r0, #0xe]
	ldrh r1, [r0, #0xe]
	strh r1, [r0, #0xc]
	ldr r0, =0x0400100E
	mov r1, #3
	ldrh r2, [r0, #0]
	bic r2, r1
	mov r1, #3
	orr r1, r2
	strh r1, [r0]
	sub r0, #0xe
	ldr r2, [r0, #0]
	ldr r1, =0xFFFFE0FF
	and r2, r1
	mov r1, #0x19
	lsl r1, r1, #8
	orr r1, r2
	str r1, [r0]
_021670CA:
	mov r0, r6
	bl _FreeHEAP_USER
_021670D0:
	mov r0, #2
	lsl r0, r0, #0x1e
	tst r0, r5
	beq _021670FA
	mov r1, #0
	strh r1, [r4, #8]
	mov r0, #3
	str r0, [r4, #0xc]
	ldr r0, =0x00002046
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSMenuBackground__Main
	str r1, [sp, #8]
	mov r3, r1
	bl TaskCreate_
	str r0, [r4]
	ldr r0, =VSMenuBackground__VBlankCallback
	bl RenderCore_SetVBlankCallback
_021670FA:
	add sp, #0x58
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>
