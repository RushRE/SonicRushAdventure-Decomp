#include <menu/timeAttackMenu.h>
#include <menu/characterSelectMenu.h>
#include <menu/connectionStatusIcon.h>
#include <menu/menuBackground.h>
#include <menu/menuButtonList.h>
#include <menu/menuHelpers.h>
#include <menu/stageSelectMenu.h>
#include <menu/timeAttackLeaderboardsMenu.h>
#include <menu/timeAttackRankList.h>
#include <menu/timeAttackRecordsMenu.h>
#include <game/audio/audioSystem.h>
#include <game/audio/sysSound.h>
#include <game/file/archiveFile.h>
#include <game/game/gameState.h>
#include <game/graphics/background.h>
#include <game/graphics/drawFadeTask.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/sprite.h>
#include <game/graphics/spriteUnknown.h>
#include <game/graphics/tilePixels.h>
#include <game/graphics/vramSystem.h>
#include <game/input/touchField.h>
#include <game/input/touchInput.h>
#include <game/network/vsRoomManager.h>
#include <game/object/objDraw.h>
#include <game/save/saveGame.h>
#include <game/save/saveManager.h>
#include <game/system/allocator.h>
#include <game/system/sysEvent.h>
#include <game/system/task.h>
#include <game/text/fontAnimator.h>
#include <game/text/fontWindow.h>
#include <game/text/fontWindowAnimator.h>
#include <game/util/confirmDialog.h>
#include <game/util/tweenTask.h>
#include <hub/dockCommon.h>
#include <menu/stageClear.h>
#include <network/leaderboardWorker.h>

// The menu is a chain of task functions, one for each thing it waits for. The ones from
// TimeAttackMenu__Main_StartConnection to TimeAttackMenu__Main_EndDisconnection, and the ones of the settings and the
// leaderboards of Nintendo Wi-Fi Connection, need its servers; playing alone and the records use none of them.

// --------------------
// CONSTANTS
// --------------------

#define LANGUAGE_NONE 0xFFFF

// files of bb/dmta_menu.bb: an archive with text for each OSLanguage, and the common one
#define BUNDLE_FILE_COMMON 6

// files of the common archive
#define ARCHIVE_FILE_SPRITES    0
#define ARCHIVE_FILE_SPR_NEXT   1
#define ARCHIVE_FILE_BACKGROUND 2

// files of a language's archive
#define ARCHIVE_FILE_SPRITES_TEXT 0
#define ARCHIVE_FILE_MESSAGES     1

// files of bb/nl.bb
#define NL_FILE_BACK_BUTTON 1
#define NL_FILE_CURSOR      9
#define NL_FILE_WIFI_ICON   12

#define PRIORITY_MAIN            (TASK_PRIORITY_UPDATE_LIST_START + 0x2001)
#define PRIORITY_BACKGROUND      (TASK_PRIORITY_UPDATE_LIST_START + 0x2042)
#define PRIORITY_BACK_BUTTON     (TASK_PRIORITY_UPDATE_LIST_START + 0x2043)
#define PRIORITY_HEADER          (TASK_PRIORITY_UPDATE_LIST_START + 0x2044)
#define PRIORITY_MESSAGE         (TASK_PRIORITY_UPDATE_LIST_START + 0x2045)
#define PRIORITY_TWEEN           (TASK_PRIORITY_UPDATE_LIST_START + 0x2061)
#define PRIORITY_BACK_BUTTON_DRAW (TASK_PRIORITY_UPDATE_LIST_START + 0x2083)
#define PRIORITY_HEADER_DRAW     (TASK_PRIORITY_UPDATE_LIST_START + 0x2084)
#define PRIORITY_MESSAGE_DRAW    (TASK_PRIORITY_UPDATE_LIST_START + 0x2085)

#define FADE_SPEED       FLOAT_TO_FX32(1.0)
#define MUSIC_FADE_TIME  12 // frames
#define STATE_DELAY      4  // frames before a state starts
#define LIST_DELAY       28 // frames the list has to close
#define LIST_DELAY_SHORT 12

#define TILE_BYTES   0x20
#define PALETTE_SIZE 0x20

// The window of the messages, in tiles
#define WINDOW_X            2
#define WINDOW_Y            3
#define WINDOW_WIDTH        28
#define WINDOW_HEIGHT       18
#define WINDOW_FRAME        2 // the file with its picture
#define WINDOW_PALETTE      13
#define WINDOW_TILE_START   200
#define WINDOW_OPEN_TIME    8 // frames
#define TEXT_X              3
#define TEXT_Y              3
#define TEXT_WIDTH          26
#define TEXT_HEIGHT         18
#define TEXT_LINE_HEIGHT    16 // pixels
#define TEXT_CENTER_Y       (TEXT_HEIGHT * 8 / 2)
#define TEXT_ALIGN_CENTER   1
#define TEXT_PALETTE        12
#define TEXT_TILE_START     0x100
#define TEXT_LOAD_COUNT     32 // characters a frame
#define TEXT_CODE_NEXT      10 // a code in the text, for the mark
#define FONT_PALETTE        1  // of FontAnimator__Palettes
#define FONT_COLOR_COUNT    4
#define FONT_PALETTE_OFFSET (TEXT_PALETTE * PALETTE_SIZE + sizeof(GXRgb)) // from its second color
#define NEXT_MARK_X         0x80
#define NEXT_MARK_Y         0x90

#define TITLE_X           0x22
#define TITLE_Y           0x10
#define TITLE_Y_HIDDEN    0xD0 // below the screen
#define TITLE_SLIDE_TIME  16   // frames
#define TITLE_NONE        0xFFFF

#define BACK_BUTTON_X          0x10
#define BACK_BUTTON_Y          0xB0
#define BACK_BUTTON_SLIDE_TIME 16 // frames

#define BUTTON_WIDTH  0xA1
#define BUTTON_HEIGHT 0x17
#define CURSOR_X      8 // from its button
#define CURSOR_Y      8
#define WIFI_ICON_X   0xAA
#define WIFI_ICON_Y   12

#define LIST_X               0x30
#define LIST_TOP             0x38
#define LIST_BOTTOM          0x8C
#define LIST_TOP_STAGE       0x20 // after a stage, with up to five buttons
#define LIST_BOTTOM_STAGE    0x90
#define LIST_TOP_MISSION     0x40 // after a mission, with two
#define LIST_BOTTOM_MISSION  0x70

#define CONNECTION_ICON_X       0xF0
#define CONNECTION_ICON_Y       0xB0
#define CONNECTION_ICON_PALETTE 14

#define PALETTE_ROWS_ENGINE_B  16 // the rows of the engine B follow, for ObjDraw__GetHWPaletteRow
#define SHADOW_COLOR_ID        10 // the color of its palette that changes
#define CONFIRM_TEXT_COLOR     GX_RGB(0, 12, 6)
#define SHADOW_COLOR           GX_RGB(0, 12, 6)
#define SHADOW_COLOR_MISSION   GX_RGB(0, 8, 13)

#define SAVE_THREAD_PRIORITY 24

#define STAGE_SELECT_CONTEXT 8 // for TimeAttackMenu__StageSelectCallback, which does not read it

// --------------------
// ENUMS
// --------------------

// Animations of ARCHIVE_FILE_SPRITES
enum TimeAttackMenuAnim_
{
    ANI_BUTTON_SHADOW,
    ANI_WIFI_ICON_SHADOW,
};

// Animations of ARCHIVE_FILE_SPRITES_TEXT. A button has three: idle, selected and chosen
enum TimeAttackMenuTextAnim_
{
    TEXT_ANI_TITLE,
    TEXT_ANI_TITLE_LAST = TEXT_ANI_TITLE + 1,

    TEXT_ANI_BUTTON_PLAY         = 4,
    TEXT_ANI_BUTTON_LEADERBOARDS = 7,
    TEXT_ANI_BUTTON_RECORDS      = 10,
    TEXT_ANI_BUTTON_SETTINGS     = 13,

    // after a stage
    TEXT_ANI_BUTTON_CHARACTER = 22,
    TEXT_ANI_BUTTON_STAGE     = 25,
    TEXT_ANI_BUTTON_REPLAY    = 28,
    TEXT_ANI_BUTTON_RETRY     = 31,
    TEXT_ANI_BUTTON_END       = 34,
};

// The messages, named by when they are shown
enum TimeAttackMenuMessage_
{
    MESSAGE_SAVING_FOR_SETTINGS,
    MESSAGE_SAVING_LEADERBOARD,
    MESSAGE_PLAY, // what the selected button does
    MESSAGE_RECORDS,
    MESSAGE_LEADERBOARDS,
    MESSAGE_SETTINGS,
    MESSAGE_CHARACTER_SELECT,

    MESSAGE_ASK_UPLOAD = 11,
    MESSAGE_TRANSFERRING,

    MESSAGE_TRANSFER_CANCELLED = 14,
    MESSAGE_NETWORK_UNAVAILABLE,
    MESSAGE_ASK_CONNECTION,
    MESSAGE_ASK_FIRST_CONNECTION, // this console has no profile yet
    MESSAGE_PROFILE_SAVED,
    MESSAGE_OTHER_CONSOLE, // the profile was made with another console
    MESSAGE_ASK_NEW_PROFILE,
    MESSAGE_ASK_NEW_PROFILE_AGAIN,
    MESSAGE_CONNECTING,
    MESSAGE_CONNECTION_REFUSED,

    MESSAGE_DISCONNECTING = 25,
    MESSAGE_DISCONNECTED,
    MESSAGE_WARN_NEW_PROFILE,
    MESSAGE_ASK_SETTINGS,

    MESSAGE_NONE = 0xFFFF,
};

// What TimeAttackMenu__SetStateAfterList does while the list closes
enum TimeAttackMenuListFlags_
{
    LIST_FLAG_NONE = 0,

    LIST_FLAG_FADE         = 1 << 0,
    LIST_FLAG_FADE_REVERSE = 1 << 1,
    LIST_FLAG_SHORT_DELAY  = 1 << 2,
};

enum TimeAttackMenuHeaderFlags_
{
    HEADER_FLAG_NO_SCROLL = 1 << 0, // the background doesn't follow the title: another menu uses it
};

// For TimeAttackMenu__Leave: the place in the list of the events that follow this one
enum TimeAttackMenuNextEvent_
{
    NEXT_EVENT_BACK,
    NEXT_EVENT_STAGE,
};

// --------------------
// STRUCTS
// --------------------

typedef struct TimeAttackBackButton_
{
    Task *task;
    Task *taskDraw;
    u16 timer;                           // of its slide
    TimeAttackMenuBackCallback callback; // the button is only seen when there is one
    void *context;
    TouchField touchField;
    TouchArea touchArea;
    AnimatorSprite animator;
} TimeAttackBackButton;

typedef struct TimeAttackMessageWindow_
{
    Task *task;
    Task *taskDraw;
    u16 nextMessage;
    u16 message;
    BOOL hasNextMark; // the text asked for the mark
    AnimatorSprite aniNextMark;
    FontWindow fontWindow;
    FontAnimator fontAnimator;
    FontWindowAnimator windowAnimator;
} TimeAttackMessageWindow;

typedef struct TimeAttackMenuHeader_
{
    Task *task;
    Task *taskDraw;
    MenuButtonList list;
    Background background; // the frame of the title, which goes with it
    AnimatorSprite aniTitle;
    u16 title; // its animation, or TITLE_NONE
    u16 flags;
    Task *tweenTask;
} TimeAttackMenuHeader;

typedef struct TimeAttackMenu_
{
    void *archiveCommon;
    void *archiveText;
    void *fontFile;
    void *messages;
    void *bgHeader;
    void *sprText;
    void *sprCommon;
    void *sprCursor;
    void *sprWifiIcon;
    void *sprBackButton;
    void *sprNextMark;
    Task *taskBackground;
    MenuBackground background;
    TimeAttackBackButton backButton;
    TimeAttackMessageWindow message;
    TimeAttackMenuHeader header;
    CharacterSelectMenuAssets *characterSelect;
    StageSelectMenuAssets *stageSelect;
    TimeAttackLeaderboardsMenuAssets leaderboards;
    TimeAttackRecordsMenuAssets records;
    BOOL startedFromMenu; // the player came to choose the stage from this menu
    ConfirmButtons confirmButtons;
    ConfirmDialog confirmDialog;
    SaveGameSaveManager saveManager;
    s32 timer;
    TaskMain nextState;
    TaskMain cancelState; // the one that follows if there is no connection
    u32 listFlags;
    BOOL uploadAfterStage; // the leaderboard was opened from the results of a stage
    BOOL uploadFlag;       // what the player answered to MESSAGE_ASK_UPLOAD
    BOOL profileChanged;   // it has to be saved once connected
    BOOL soundLoaded;
    s32 leaderboard;
} TimeAttackMenu;

// --------------------
// VARIABLES
// --------------------

static Task *TimeAttackMenu__Singleton;

static const char aBbDmtaMenuBb_0_ovl03[]  = "/bb/dmta_menu.bb";
static const char aBbNlBb_4[]              = "/bb/nl.bb";
static const char aFntFontAllFnt_4_ovl03[] = "/fnt/font_all.fnt";

// --------------------
// FUNCTION DECLS
// --------------------

static void TimeAttackMenu__SetMessage(u16 message);
static BOOL TimeAttackMenu__IsMessageOpen(void);
static BOOL TimeAttackMenu__IsMessageComplete(void);
static ConfirmButtons *TimeAttackMenu__GetConfirmButtons(void);
static void TimeAttackMenu__Destructor(Task *task);
static void TimeAttackMenu__Leave(s32 nextEvent);
static void TimeAttackMenu__Setup(Task *task);
static void TimeAttackMenu__Destroy(Task *task);
static void TimeAttackMenu__SetupDisplay(void);
static void TimeAttackMenu__ResetDisplay(void);
static void TimeAttackMenu__LoadArchives(void);
static void TimeAttackMenu__ReleaseArchives(void);
static void TimeAttackMenuBG__Create(void);
static void TimeAttackMenuBG__Destroy(void);
static void TimeAttackMessageWindow__Init(void);
static void TimeAttackMessageWindow__Destroy(void);
static void TimeAttackMessageWindow__Create(void);
static void TimeAttackMessageWindow__FontCallback(u32 type, FontAnimator *animator, void *context);
static void TimeAttackMenuHeader__Create(void);
static void TimeAttackMenuHeader__Destroy(void);
static void TimeAttackBackButton__Create(void);
static void TimeAttackBackButton__Destroy(void);
static void TimeAttackMenu__SetState(TaskMain state, u16 title);
static void TimeAttackMenu__SetStateAfterList(TaskMain state, u32 flags);
static void TimeAttackMenuHeader__SetTitle(u16 title);
static BOOL TimeAttackMenuHeader__IsTitleVisible(void);
static void TimeAttackBackButton__TouchCallback(TouchAreaResponse *response, TouchArea *area, void *userData);
static void TimeAttackMenu__ListCallback_Main(MenuButtonListEvent event, MenuButtonList *list, void *arg);
static void TimeAttackMenu__ListCallback_AfterStage(MenuButtonListEvent event, MenuButtonList *list, void *arg);
static void TimeAttackMenu__ButtonCallback_Play(MenuButtonEvent event, MenuButton *button, void *arg);
static void TimeAttackMenu__ButtonCallback_Records(MenuButtonEvent event, MenuButton *button, void *arg);
static void TimeAttackMenu__ButtonCallback_Leaderboards(MenuButtonEvent event, MenuButton *button, void *arg);
static void TimeAttackMenu__ButtonCallback_WifiSettings(MenuButtonEvent event, MenuButton *button, void *arg);
static void TimeAttackMenu__ButtonCallback_Retry(MenuButtonEvent event, MenuButton *button, void *arg);
static void TimeAttackMenu__ButtonCallback_Replay(MenuButtonEvent event, MenuButton *button, void *arg);
static void TimeAttackMenu__ButtonCallback_ChangeCharacter(MenuButtonEvent event, MenuButton *button, void *arg);
static void TimeAttackMenu__ButtonCallback_ChangeStage(MenuButtonEvent event, MenuButton *button, void *arg);
static void TimeAttackMenu__ButtonCallback_BackToMenu(MenuButtonEvent event, MenuButton *button, void *arg);
static void TimeAttackMenu__ButtonCallback_EndMission(MenuButtonEvent event, MenuButton *button, void *arg);
static void TimeAttackMenu__BackCallback_CancelList(void *context);
static void TimeAttackMenuHeader__TweenCallback(TweenTaskEvent event, TweenTask *tween, void *arg);
static void TimeAttackMenu__CharacterSelectCallback(CharacterSelectMenuEvent event, s32 unused, void *context);
static void TimeAttackMenu__StageSelectCallback(StageSelectMenuEvent event, s32 unused, void *context);
static BOOL TimeAttackMenu__CanChooseCharacter(void);
static void TimeAttackMenu__Main_LeaveBack(void);
static void TimeAttackMenu__Main_SetState(void);
static void TimeAttackMenu__Main_AwaitState(void);
static void TimeAttackMenu__Main_AwaitList(void);
static void TimeAttackMenu__Main_AwaitTitle(void);
static void TimeAttackMenu__Main_OpenMenu(void);
static void TimeAttackMenu__Main_List(void);
static void TimeAttackMenu__Main_End(void);
static void TimeAttackMenu__Main_StartConnection(void);
static void TimeAttackMenu__Main_AskConnection(void);
static void TimeAttackMenu__Main_ConfirmConnection(void);
static void TimeAttackMenu__Main_Connect(void);
static void TimeAttackMenu__Main_ConnectionRefused(void);
static void TimeAttackMenu__Main_ConfirmFirstConnection(void);
static void TimeAttackMenu__Main_OtherConsole(void);
static void TimeAttackMenu__Main_NetworkUnavailable(void);
static void TimeAttackMenu__Main_ConfirmNewProfile(void);
static void TimeAttackMenu__Main_WarnNewProfile(void);
static void TimeAttackMenu__Main_ConfirmNewProfileAgain(void);
static void TimeAttackMenu__Main_SaveProfile(void);
static void TimeAttackMenu__Main_ProfileSaved(void);
static void TimeAttackMenu__Main_CancelConnection(void);
static void TimeAttackMenu__Main_ProfileNotSaved(void);
static void TimeAttackMenu__Main_ProfileNotSavedDisconnect(void);
static void TimeAttackMenu__Main_StartDisconnection(void);
static void TimeAttackMenu__Main_Disconnect(void);
static void TimeAttackMenu__Main_AwaitDisconnection(void);
static void TimeAttackMenu__Main_Disconnected(void);
static void TimeAttackMenu__Main_EndDisconnection(void);
static void TimeAttackMenu__Main_Play(void);
static void TimeAttackMenu__Main_InitCharacterSelect(void);
static void TimeAttackMenu__Main_CharacterSelect(void);
static void TimeAttackMenu__Main_InitStageSelect(void);
static void TimeAttackMenu__Main_StageSelect(void);
static void TimeAttackMenu__Main_AskWifiSettings(void);
static void TimeAttackMenu__Main_ConfirmWifiSettings(void);
static void TimeAttackMenu__Main_WifiSettingsSaving(void);
static void TimeAttackMenu__Main_WifiSettingsSave(void);
static void TimeAttackMenu__Main_WifiSettingsAwaitSave(void);
static void TimeAttackMenu__Main_LeaveToWifiSettings(void);
static void TimeAttackMenu__Main_WifiSettingsUnavailable(void);
static void TimeAttackMenu__Main_OpenWifiSettings(void);
static void TimeAttackMenu__Main_InitLeaderboards(void);
static void TimeAttackMenu__Main_Leaderboards(void);
static void TimeAttackMenu__Main_InitLeaderboardsConnected(void);
static void TimeAttackMenu__Main_LeaderboardsConnected(void);
static void TimeAttackMenu__Main_InitRecords(void);
static void TimeAttackMenu__Main_Records(void);
static void TimeAttackMenu__Main_OpenAfterStage(void);
static void TimeAttackMenu__Main_UploadAfterStage(void);
static void TimeAttackMenu__Main_AskUpload(void);
static void TimeAttackMenu__Main_ConfirmUpload(void);
static void TimeAttackMenu__Main_Upload(void);
static void TimeAttackMenu__Main_AwaitUpload(void);
static void TimeAttackMenu__Main_UploadSaving(void);
static void TimeAttackMenu__Main_UploadSave(void);
static void TimeAttackMenu__Main_UploadAwaitSave(void);
static void TimeAttackMenu__Main_UploadSaved(void);
static void TimeAttackMenu__Main_UploadNotSaved(void);
static void TimeAttackMenu__Main_UploadNotSavedDisconnect(void);
static void TimeAttackMenu__Main_StartDownload(void);
static void TimeAttackMenu__Main_Download(void);
static void TimeAttackMenu__Main_AwaitDownload(void);
static void TimeAttackMenu__Main_DownloadSaving(void);
static void TimeAttackMenu__Main_DownloadSave(void);
static void TimeAttackMenu__Main_DownloadAwaitSave(void);
static void TimeAttackMenu__Main_DownloadSaved(void);
static void TimeAttackMenu__Main_DownloadNotSaved(void);
static void TimeAttackMenu__Main_DownloadNotSavedDisconnect(void);
static void TimeAttackMenu__Main_TransferCancelled(void);
static void TimeAttackMenu__Main_ConfirmTransferCancelled(void);
static void TimeAttackMenu__Main_FadeToNetworkError(void);
static void TimeAttackMenu__Main_ShowNetworkError(void);
static void TimeAttackMenu__Main_FadeToCorruptSave(void);
static void TimeAttackMenu__Main_ShowCorruptSave(void);
static void TimeAttackMenuBG__Main(void);
static void TimeAttackMessageWindow__Main1(void);
static void TimeAttackMessageWindow__Main_PrepareWindow(void);
static void TimeAttackMessageWindow__Main_WindowAnimate(void);
static void TimeAttackMessageWindow__Main_LoadSequence(void);
static void TimeAttackMessageWindow__Main_SetNextSequence(void);
static void TimeAttackMessageWindow__Main_SequenceFinished(void);
static void TimeAttackMessageWindow__Main2(void);
static void TimeAttackMenuHeader__Main1(void);
static void TimeAttackMenuHeader__Main_SlideIn(void);
static void TimeAttackMenuHeader__Main_Visible(void);
static void TimeAttackMenuHeader__Main_SlideOut(void);
static void TimeAttackMenuHeader__Main2(void);
static void TimeAttackBackButton__Main1(void);
static void TimeAttackBackButton__Main2(void);

// --------------------
// INLINE FUNCTIONS
// --------------------

#ifdef NON_MATCHING
// Opens the buttons under the message
RUSH_INLINE void OpenConfirmButtons(ConfirmButtonsType type)
{
    ConfirmButtons__Open(TimeAttackMenu__GetConfirmButtons(), type, GRAPHICS_ENGINE_B, PALETTE_ROW_4, SPRITE_PRIORITY_1, SPRITE_ORDER_0);
    TimeAttackMenu__GetConfirmButtons()->textColor = CONFIRM_TEXT_COLOR;
}

// Whether the player chose, and the buttons closed
RUSH_INLINE BOOL ProcessConfirmButtons(void)
{
    ConfirmButtons__Process(TimeAttackMenu__GetConfirmButtons());

    return ConfirmButtons__IsClosed(TimeAttackMenu__GetConfirmButtons());
}

// A button has its idle, selected and chosen animations one after the other
RUSH_INLINE u16 AddButton(TimeAttackMenu *work, u16 anim, u8 paletteRow, MenuButtonCallback callback)
{
    return MenuButtonList__AddButton(&work->header.list, work->sprText, anim + 1, anim, anim + 2, paletteRow, -1, 0, BUTTON_WIDTH, BUTTON_HEIGHT, callback, NULL);
}

// The console can't be reset or closed while it is connected
RUSH_INLINE void PrepareConnection(void)
{
    RenderCore_DisableSoftReset(TRUE);
    RenderCore_SetNextFoldMode(FOLD_TOGGLE_POWER);
    CreateConnectionStatusIcon(CONNECTION_MODE_NETWORK, GRAPHICS_ENGINE_A, CONNECTION_ICON_PALETTE, SPRITE_PRIORITY_0, SPRITE_ORDER_0, CONNECTION_ICON_X, CONNECTION_ICON_Y);
}

RUSH_INLINE void Connect(TimeAttackMenu *work, BOOL profileChanged)
{
    VSRoomManager__Func_2061654();
    TimeAttackMenu__SetMessage(MESSAGE_CONNECTING);
    work->profileChanged = profileChanged;
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_Connect);
}

// What PrepareConnection did is undone
RUSH_INLINE void FinishConnection(void)
{
    RenderCore_DisableSoftReset(FALSE);
    RenderCore_SetNextFoldMode(FOLD_TOGGLE_SLEEP);
    DestroyConnectionStatusIcon();
}

RUSH_INLINE void StartSaving(SaveTypes type, TaskMain nextState)
{
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    CreateSaveGameWorker(&work->saveManager, type, SAVE_THREAD_PRIORITY);
    SetCurrentTaskMainEvent(nextState);
}

RUSH_INLINE void AwaitSaving(TaskMain stateSaved, TaskMain stateFailed)
{
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (!AwaitSaveGameCompletion(&work->saveManager))
        return;

    if (GetSaveGameSuccess(&work->saveManager))
    {
        TimeAttackMenu__SetMessage(MESSAGE_NONE);
        SetCurrentTaskMainEvent(stateSaved);
    }
    else
    {
        SetCurrentTaskMainEvent(stateFailed);
    }
}

RUSH_INLINE void AwaitDisconnectNotSaved(void)
{
    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
        case VSROOMMANAGER_STATUS_22:
        case VSROOMMANAGER_STATUS_25:
            FinishConnection();
            SetCurrentTaskMainEvent(TimeAttackMenu__Main_FadeToCorruptSave);
            break;
    }
}

RUSH_INLINE void EndTransfer(TimeAttackMenu *work, TaskMain nextState)
{
    MenuBackground__SetMoveInVBlank(&work->background, FALSE);
    DestroyLeaderboardWorker();
    SetCurrentTaskMainEvent(nextState);
}

// Whether the connection was lost, which ends the transfer
RUSH_INLINE BOOL CheckTransferConnection(TimeAttackMenu *work)
{
    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            EndTransfer(work, TimeAttackMenu__Main_FadeToNetworkError);
            return TRUE;

        case VSROOMMANAGER_STATUS_25:
            EndTransfer(work, TimeAttackMenu__Main_FadeToCorruptSave);
            return TRUE;
    }

    return FALSE;
}

RUSH_INLINE void FadeToBlack(void)
{
    if (renderCoreGFXControlA.brightness != RENDERCORE_BRIGHTNESS_BLACK || renderCoreGFXControlB.brightness != RENDERCORE_BRIGHTNESS_BLACK)
        CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FADE_SPEED);
}

RUSH_INLINE void LeaveForError(s32 event)
{
    DestroyDrawFadeTask();
    ReleaseGameState();
    TimeAttackMenu__Destroy(TimeAttackMenu__Singleton);
    RequestNewSysEventChange(event);
    NextSysEvent();
    DestroyCurrentTask();
}

// The text goes in the middle of the window
RUSH_INLINE void CenterText(TimeAttackMessageWindow *message)
{
    FontAnimator__InitStartPos(&message->fontAnimator, TEXT_ALIGN_CENTER, 0);

    s32 height = FontAnimator__GetDialogLineCount(&message->fontAnimator, 0) * TEXT_LINE_HEIGHT;
    FontAnimator__AdvanceLine(&message->fontAnimator, TEXT_CENTER_Y - height / 2);
}

// The frame of the title goes with it
RUSH_INLINE void ScrollHeader(TimeAttackMenu *work)
{
    renderCoreGFXControlB.bgPosition[BACKGROUND_1].x = work->header.aniTitle.pos.x - TITLE_X;
    renderCoreGFXControlB.bgPosition[BACKGROUND_1].y = TITLE_Y - work->header.aniTitle.pos.y;
}

RUSH_INLINE void SetBackgroundControls(void)
{
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x18000);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x18000);
    G2_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000, GX_BG_CHARBASE_0x18000, GX_BG_EXTPLTT_01);
    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1800, GX_BG_CHARBASE_0x18000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000, GX_BG_CHARBASE_0x1c000, GX_BG_EXTPLTT_01);
}
#endif

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
// Opens the menu. What it shows first depends on the event it comes from.
NONMATCH_FUNC void TimeAttackMenu__Create(void)
{
#ifdef NON_MATCHING
    Task *task = TaskCreate(TimeAttackMenu__Main_SetState, TimeAttackMenu__Destructor, TASK_FLAG_NONE, 0, PRIORITY_MAIN, TASK_GROUP(0), TimeAttackMenu);

    TimeAttackMenu__Singleton = task;
    TimeAttackMenu__Setup(task);
#else
    // clang-format off
	push {lr}
	sub sp, #0xc
	ldr r0, =0x00002001
	mov r2, #0
	str r0, [sp]
	ldr r0, =0x00001518
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =TimeAttackMenu__Main_SetState
	ldr r1, =TimeAttackMenu__Destructor
	mov r3, r2
	bl TaskCreate_
	ldr r1, =TimeAttackMenu__Singleton
	str r0, [r1]
	bl TimeAttackMenu__Setup
	add sp, #0xc
	pop {pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The message the window shows, which opens or closes by itself; MESSAGE_NONE closes it.
NONMATCH_FUNC void TimeAttackMenu__SetMessage(u16 message)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    work->message.nextMessage = message;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x6b
	lsl r1, r1, #2
	strh r4, [r0, r1]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Whether the window of the messages is open, or on its way.
NONMATCH_FUNC BOOL TimeAttackMenu__IsMessageOpen(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    return work->message.task->main != TimeAttackMessageWindow__Main1;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x69
	lsl r1, r1, #2
	ldr r0, [r0, r1]
	ldr r2, =TimeAttackMessageWindow__Main1
	ldr r0, [r0, #8]
	cmp r2, r0
	beq _0216C5B0
	mov r0, #1
	pop {r3, pc}
_0216C5B0:
	mov r0, #0
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Whether the whole message is on the screen.
NONMATCH_FUNC BOOL TimeAttackMenu__IsMessageComplete(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    return work->message.task->main == TimeAttackMessageWindow__Main_SetNextSequence;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x69
	lsl r1, r1, #2
	ldr r0, [r0, r1]
	ldr r2, =TimeAttackMessageWindow__Main_SetNextSequence
	ldr r0, [r0, #8]
	cmp r2, r0
	bne _0216C5D8
	mov r0, #1
	pop {r3, pc}
_0216C5D8:
	mov r0, #0
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The window's font, for the other menus.
NONMATCH_FUNC FontWindow *TimeAttackMenu__GetFontWindow(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    return &work->message.fontWindow;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x86
	lsl r1, r1, #2
	add r0, r0, r1
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The file with the messages, for the other menus.
NONMATCH_FUNC void *TimeAttackMenu__GetMessages(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    return work->messages;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r0, [r0, #0xc]
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// What the back button does. It is only seen, and touched, when it does something.
NONMATCH_FUNC void TimeAttackMenu__SetBackButtonCallback(TimeAttackMenuBackCallback callback, void *context)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    work->backButton.callback = callback;
    work->backButton.context  = context;

    if (callback != NULL)
        work->backButton.touchArea.responseFlags &= ~TOUCHAREA_RESPONSE_NO_BOUNDS_CHECK;
    else
        work->backButton.touchArea.responseFlags |= TOUCHAREA_RESPONSE_NO_BOUNDS_CHECK;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =TimeAttackMenu__Singleton
	mov r4, r1
	ldr r0, [r0, #0]
	bl GetTaskWork_
	add r0, #0xdc
	str r5, [r0, #0xc]
	str r4, [r0, #0x10]
	cmp r5, #0
	ldr r2, [r0, #0x40]
	beq _0216C632
	mov r1, #0x80
	bic r2, r1
	str r2, [r0, #0x40]
	pop {r3, r4, r5, pc}
_0216C632:
	mov r1, #0x80
	orr r1, r2
	str r1, [r0, #0x40]
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// What the stylus does on the back button.
NONMATCH_FUNC TouchAreaResponseFlags TimeAttackMenu__GetBackButtonFlags(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    return work->backButton.touchArea.responseFlags;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x47
	lsl r1, r1, #2
	ldr r0, [r0, r1]
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The buttons that go under a message.
NONMATCH_FUNC ConfirmButtons *TimeAttackMenu__GetConfirmButtons(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    return &work->confirmButtons;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00000E54
	add r0, r0, r1
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The dialog the other menus ask with.
NONMATCH_FUNC ConfirmDialog *TimeAttackMenu__GetConfirmDialog(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    return &work->confirmDialog;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00001098
	add r0, r0, r1
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Puts the backgrounds as this menu has them, after another one used them.
NONMATCH_FUNC void TimeAttackMenu__RestoreDisplay(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu__ResetDisplay();

    renderCoreGFXControlA.bgPosition[BACKGROUND_0].x = renderCoreGFXControlA.bgPosition[BACKGROUND_0].y = renderCoreGFXControlA.bgPosition[BACKGROUND_1].y =
        renderCoreGFXControlA.bgPosition[BACKGROUND_1].x = 0;

    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    ScrollHeader(work);

    SetBackgroundControls();
#else
    // clang-format off
	push {r3, r4, r5, lr}
	bl TimeAttackMenu__ResetDisplay
	ldr r0, =renderCoreGFXControlA
	mov r1, #0
	strh r1, [r0, #4]
	ldrh r1, [r0, #4]
	strh r1, [r0, #6]
	strh r1, [r0]
	strh r1, [r0, #2]
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00000DB8
	mov r3, #0x43
	add r2, r0, r1
	mov r0, #8
	ldrsh r0, [r2, r0]
	ldr r1, =renderCoreGFXControlB
	sub r0, #0x22
	strh r0, [r1, #4]
	mov r0, #0xa
	ldrsh r2, [r2, r0]
	mov r0, #0x10
	sub r0, r0, r2
	strh r0, [r1, #6]
	ldr r1, =0x0400000E
	ldr r2, =0x00004018
	ldrh r0, [r1, #0]
	and r0, r3
	orr r0, r2
	strh r0, [r1]
	ldr r0, =0x0400100E
	ldrh r4, [r0, #0]
	and r4, r3
	orr r2, r4
	sub r4, r1, #6
	strh r2, [r0]
	ldrh r2, [r4, #0]
	mov r5, r2
	and r5, r3
	lsl r2, r3, #3
	orr r2, r5
	strh r2, [r4]
	sub r2, r1, #4
	ldrh r1, [r2, #0]
	mov r4, r1
	mov r1, #0xc6
	and r4, r3
	lsl r1, r1, #2
	orr r1, r4
	strh r1, [r2]
	sub r1, r0, #4
	ldrh r0, [r1, #0]
	mov r2, r0
	ldr r0, =0x0000821C
	and r2, r3
	orr r0, r2
	strh r0, [r1]
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// There is no menu anymore.
NONMATCH_FUNC void TimeAttackMenu__Destructor(Task *task)
{
#ifdef NON_MATCHING
    TimeAttackMenu__Singleton = NULL;
#else
    // clang-format off
	ldr r0, =TimeAttackMenu__Singleton
	mov r1, #0
	str r1, [r0]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Leaves the menu, for the event before it or for the stage.
NONMATCH_FUNC void TimeAttackMenu__Leave(s32 nextEvent)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    switch (nextEvent)
    {
        case NEXT_EVENT_BACK:
            if (gameState.gameMode != GAMEMODE_MISSION)
            {
                ReleaseGameState();
                gameState.talk.state.hubStartAction = HUB_STARTACTION_RESUME_HUB;
            }
            RequestSysEventChange(NEXT_EVENT_BACK);
            work->soundLoaded = FALSE; // the next event goes on with the music

            if (renderCoreGFXControlA.brightness > RENDERCORE_BRIGHTNESS_BLACK && renderCoreGFXControlA.brightness < RENDERCORE_BRIGHTNESS_WHITE)
                CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FADE_SPEED);
            break;

        case NEXT_EVENT_STAGE:
            RequestSysEventChange(NEXT_EVENT_STAGE);

            if (renderCoreGFXControlA.brightness > RENDERCORE_BRIGHTNESS_BLACK && renderCoreGFXControlA.brightness < RENDERCORE_BRIGHTNESS_WHITE)
            {
                CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS, FADE_SPEED);
                FadeSysTrack(MUSIC_FADE_TIME);
            }
            break;
    }

    TimeAttackMenu__SetBackButtonCallback(NULL, NULL);
    SetTaskMainEvent(TimeAttackMenu__Singleton, TimeAttackMenu__Main_End);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	cmp r5, #0
	beq _0216C748
	cmp r5, #1
	beq _0216C780
	b _0216C7A6
_0216C748:
	ldr r0, =gameState
	ldr r0, [r0, #0x14]
	cmp r0, #3
	beq _0216C75A
	bl ReleaseGameState
	ldr r0, =gameState+0x000000C0
	mov r1, #1
	strb r1, [r0, #0x1c]
_0216C75A:
	mov r0, #0
	bl RequestSysEventChange
	ldr r0, =0x00001510
	mov r1, #0
	str r1, [r4, r0]
	ldr r1, =renderCoreGFXControlA+0x00000040
	mov r0, #0x18
	ldrsh r1, [r1, r0]
	sub r0, #0x28
	cmp r1, r0
	ble _0216C7A6
	cmp r1, #0x10
	bge _0216C7A6
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
	b _0216C7A6
_0216C780:
	mov r0, #1
	bl RequestSysEventChange
	ldr r1, =renderCoreGFXControlA+0x00000040
	mov r0, #0x18
	ldrsh r1, [r1, r0]
	sub r0, #0x28
	cmp r1, r0
	ble _0216C7A6
	cmp r1, #0x10
	bge _0216C7A6
	mov r1, #1
	mov r0, #5
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	mov r0, #0xc
	bl FadeSysTrack
_0216C7A6:
	mov r0, #0
	mov r1, r0
	bl TimeAttackMenu__SetBackButtonCallback
	ldr r0, =TimeAttackMenu__Singleton
	ldr r1, =TimeAttackMenu__Main_End
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads everything and chooses the first state.
NONMATCH_FUNC void TimeAttackMenu__Setup(Task *task)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work          = TaskGetWork(task, TimeAttackMenu);
    SysEventManager *eventManager = GetSysEventManager();

    MI_CpuClear16(work, sizeof(*work));
    work->uploadAfterStage = FALSE;

    switch (eventManager->currentEventID)
    {
        case SYSEVENT_19:
        case SYSEVENT_20:
        case SYSEVENT_24:
            gameState.gameMode = GAMEMODE_TIMEATTACK;
            break;
    }

    TimeAttackMenu__SetupDisplay();

    if (renderCoreGFXControlA.brightness != RENDERCORE_BRIGHTNESS_DEFAULT)
        CreateDrawFadeTask(renderCoreGFXControlA.brightness < RENDERCORE_BRIGHTNESS_DEFAULT ? DRAW_FADE_TASK_FLAG_FADE_TO_BLACK
                                                                                             : DRAW_FADE_TASK_FLAG_FADE_TO_BLACK | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS,
                           FADE_SPEED);
    else
        CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_FADE_TO_BLACK | DRAW_FADE_TASK_FLAG_APPLY_BRIGHTNESS_TO_SYSTEM, FADE_SPEED);

    if (VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_24)
    {
        CreateVSRoomManager();
        if (VSRoomManager__GetStatus() != VSROOMMANAGER_STATUS_22)
            VSRoomManager__Func_206150C();
    }

    TimeAttackMenu__LoadArchives();

    if (eventManager->currentEventID != SYSEVENT_7)
    {
        LoadSysSoundVillage();
        PlaySysVillageTrack(FALSE);
        work->soundLoaded = TRUE;
    }
    else if (!SaveGame__Func_205BEDC())
    {
        LoadSysSoundVillage();
        PlaySysVillageTrack(FALSE);
        work->soundLoaded = TRUE;
    }
    else
    {
        LoadSysSound(SYSSOUND_GROUP_CONVER_FIN);
        PlaySysTrack(SND_SYS_SEQ_SEQ_CONVER_FIN, FALSE);
        work->soundLoaded = TRUE;
    }

    TimeAttackMenuBG__Create();
    TimeAttackMessageWindow__Init();
    TimeAttackMessageWindow__Create();
    ConfirmButtons__LoadAssets(&work->confirmButtons);
    ConfirmDialog__Init(&work->confirmDialog);
    TimeAttackBackButton__Create();
    LoadConnectionStatusIconAssets();
    TimeAttackMenuHeader__Create();

    work->characterSelect = CharacterSelectMenu__LoadAssets();
    CharacterSelectMenu__SetCallback(work->characterSelect, TimeAttackMenu__CharacterSelectCallback, NULL);
    work->stageSelect = StageSelectMenu__LoadAssets();
    TimeAttackRecordsMenu__LoadAssets(&work->records);
    TimeAttackLeaderboardsMenu__LoadAssets(&work->leaderboards, &work->records);

    ResetTouchInput();

    switch (eventManager->prevEventID)
    {
        case SYSEVENT_STAGE_CLEAR:
            if (eventManager->currentEventID == SYSEVENT_22)
            {
                work->uploadAfterStage = TRUE;
                work->leaderboard      = MenuHelpers__GetLeaderboardIDFromStageID((u16)gameState.stageID);
                SetTaskMainEvent(task, TimeAttackMenu__Main_UploadAfterStage);
            }
            else
            {
                SetTaskMainEvent(task, TimeAttackMenu__Main_OpenAfterStage);
            }
            return;

        case SYSEVENT_NETCONFIG:
            TimeAttackMenu__SetState(TimeAttackMenu__Main_OpenMenu, TEXT_ANI_TITLE);
            return;
    }

    switch (eventManager->currentEventID)
    {
        case SYSEVENT_24:
            if (eventManager->prevEventID == SYSEVENT_RETURN_TO_HUB)
            {
                gameState.stageID        = STAGE_Z11;
                gameState.characterID[0] = CHARACTER_SONIC;
            }
            TimeAttackMenu__SetState(TimeAttackMenu__Main_OpenMenu, TEXT_ANI_TITLE);
            break;

        case SYSEVENT_7:
        case SYSEVENT_19:
            SetTaskMainEvent(task, TimeAttackMenu__Main_InitCharacterSelect);
            break;

        case SYSEVENT_20:
            SetTaskMainEvent(task, TimeAttackMenu__Main_InitStageSelect);
            break;

        case SYSEVENT_21:
            SetTaskMainEvent(task, TimeAttackMenu__Main_OpenAfterStage);
            break;
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r6, r0
	bl GetTaskWork_
	mov r4, r0
	bl GetSysEventManager
	mov r5, r0
	ldr r2, =0x00001518
	mov r0, #0
	mov r1, r4
	ldr r7, =gameState
	bl MIi_CpuClear16
	ldr r0, =0x00001504
	mov r1, #0
	str r1, [r4, r0]
	mov r0, #0xc
	ldrsh r0, [r5, r0]
	sub r0, #0x13
	cmp r0, #5
	bhi _0216C81C
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0216C80C:
	.hword _0216C818 - _0216C80C - 2
	.hword _0216C818 - _0216C80C - 2
	.hword _0216C81C - _0216C80C - 2
	.hword _0216C81C - _0216C80C - 2
	.hword _0216C81C - _0216C80C - 2
	.hword _0216C818 - _0216C80C - 2
_0216C818:
	mov r0, #2
	str r0, [r7, #0x14]
_0216C81C:
	bl TimeAttackMenu__SetupDisplay
	ldr r1, =renderCoreGFXControlA+0x00000040
	mov r0, #0x18
	ldrsh r0, [r1, r0]
	cmp r0, #0
	beq _0216C840
	bge _0216C830
	mov r0, #2
	b _0216C832
_0216C830:
	mov r0, #3
_0216C832:
	lsl r0, r0, #0x10
	mov r1, #1
	lsr r0, r0, #0x10
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	b _0216C84A
_0216C840:
	mov r1, #1
	mov r0, #0x42
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
_0216C84A:
	bl VSRoomManager__GetStatus
	cmp r0, #0x18
	bne _0216C862
	bl CreateVSRoomManager
	bl VSRoomManager__GetStatus
	cmp r0, #0x16
	beq _0216C862
	bl VSRoomManager__Func_206150C
_0216C862:
	bl TimeAttackMenu__LoadArchives
	mov r0, #0xc
	ldrsh r0, [r5, r0]
	cmp r0, #7
	beq _0216C880
	bl LoadSysSoundVillage
	mov r0, #0
	bl PlaySysVillageTrack
	ldr r0, =0x00001510
	mov r1, #1
	str r1, [r4, r0]
	b _0216C8AE
_0216C880:
	bl SaveGame__Func_205BEDC
	cmp r0, #0
	bne _0216C89A
	bl LoadSysSoundVillage
	mov r0, #0
	bl PlaySysVillageTrack
	ldr r0, =0x00001510
	mov r1, #1
	str r1, [r4, r0]
	b _0216C8AE
_0216C89A:
	mov r0, #0x15
	bl LoadSysSound
	mov r0, #0x13
	mov r1, #0
	bl PlaySysTrack
	ldr r0, =0x00001510
	mov r1, #1
	str r1, [r4, r0]
_0216C8AE:
	bl TimeAttackMenuBG__Create
	bl TimeAttackMessageWindow__Init
	bl TimeAttackMessageWindow__Create
	ldr r0, =0x00000E54
	add r0, r4, r0
	bl ConfirmButtons__LoadAssets
	ldr r0, =0x00001098
	add r0, r4, r0
	bl ConfirmDialog__Init
	bl TimeAttackBackButton__Create
	bl LoadConnectionStatusIconAssets
	bl TimeAttackMenuHeader__Create
	bl CharacterSelectMenu__LoadAssets
	ldr r1, =0x00000E24
	mov r2, #0
	str r0, [r4, r1]
	ldr r0, [r4, r1]
	ldr r1, =TimeAttackMenu__CharacterSelectCallback
	bl CharacterSelectMenu__SetCallback
	bl StageSelectMenu__LoadAssets
	ldr r1, =0x00000E28
	str r0, [r4, r1]
	add r1, #0x18
	add r0, r4, r1
	bl TimeAttackRecordsMenu__LoadAssets
	ldr r1, =0x00000E2C
	add r0, r4, r1
	add r1, #0x14
	add r1, r4, r1
	bl TimeAttackLeaderboardsMenu__LoadAssets
	bl ResetTouchInput
	mov r0, #0xe
	ldrsh r0, [r5, r0]
	cmp r0, #0xf
	beq _0216C916
	cmp r0, #0x21
	beq _0216C944
	b _0216C94E
_0216C916:
	mov r0, #0xc
	ldrsh r0, [r5, r0]
	cmp r0, #0x16
	bne _0216C93A
	ldr r0, =0x00001504
	mov r1, #1
	str r1, [r4, r0]
	ldr r0, =gameState
	ldrh r0, [r0, #0x28]
	bl MenuHelpers__GetLeaderboardIDFromStageID
	ldr r1, =0x00001514
	str r0, [r4, r1]
	ldr r1, =TimeAttackMenu__Main_UploadAfterStage
	mov r0, r6
	bl SetTaskMainEvent
	pop {r3, r4, r5, r6, r7, pc}
_0216C93A:
	ldr r1, =TimeAttackMenu__Main_OpenAfterStage
	mov r0, r6
	bl SetTaskMainEvent
	pop {r3, r4, r5, r6, r7, pc}
_0216C944:
	ldr r0, =TimeAttackMenu__Main_OpenMenu
	mov r1, #0
	bl TimeAttackMenu__SetState
	pop {r3, r4, r5, r6, r7, pc}
_0216C94E:
	mov r1, #0xc
	ldrsh r1, [r5, r1]
	cmp r1, #7
	bgt _0216C95A
	beq _0216C98C
	pop {r3, r4, r5, r6, r7, pc}
_0216C95A:
	sub r1, #0x13
	cmp r1, #5
	bhi _0216C9A8
	add r1, r1, r1
	add r1, pc
	ldrh r1, [r1, #6]
	lsl r1, r1, #0x10
	asr r1, r1, #0x10
	add pc, r1
_0216C96C:
	.hword _0216C98C - _0216C96C - 2
	.hword _0216C996 - _0216C96C - 2
	.hword _0216C9A0 - _0216C96C - 2
	.hword _0216C9A8 - _0216C96C - 2
	.hword _0216C9A8 - _0216C96C - 2
	.hword _0216C978 - _0216C96C - 2
_0216C978:
	cmp r0, #0x1c
	bne _0216C982
	mov r0, #0
	strh r0, [r7, #0x28]
	str r0, [r7, #4]
_0216C982:
	ldr r0, =TimeAttackMenu__Main_OpenMenu
	mov r1, #0
	bl TimeAttackMenu__SetState
	pop {r3, r4, r5, r6, r7, pc}
_0216C98C:
	ldr r1, =TimeAttackMenu__Main_InitCharacterSelect
	mov r0, r6
	bl SetTaskMainEvent
	pop {r3, r4, r5, r6, r7, pc}
_0216C996:
	ldr r1, =TimeAttackMenu__Main_InitStageSelect
	mov r0, r6
	bl SetTaskMainEvent
	pop {r3, r4, r5, r6, r7, pc}
_0216C9A0:
	ldr r1, =TimeAttackMenu__Main_OpenAfterStage
	mov r0, r6
	bl SetTaskMainEvent
_0216C9A8:
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Lets go everything.
NONMATCH_FUNC void TimeAttackMenu__Destroy(Task *task)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(task, TimeAttackMenu);

    ReleaseTouchInput();

    TimeAttackLeaderboardsMenu__ReleaseAssets(&work->leaderboards);
    TimeAttackRecordsMenu__ReleaseAssets(&work->records);
    StageSelectMenu__ReleaseAssets(work->stageSelect);
    work->stageSelect = NULL;
    CharacterSelectMenu__ReleaseAssets(work->characterSelect);
    work->characterSelect = NULL;

    TimeAttackMenuHeader__Destroy();
    ReleaseConnectionStatusIconAssets();
    TimeAttackBackButton__Destroy();
    ConfirmDialog__Release(&work->confirmDialog);
    ConfirmButtons__Release(&work->confirmButtons);
    TimeAttackMessageWindow__Destroy();
    TimeAttackMenuBG__Destroy();

    if (work->soundLoaded)
        ReleaseSysSound();

    TimeAttackMenu__ReleaseArchives();
    DestroyVSRoomManager();
#else
    // clang-format off
	push {r4, lr}
	bl GetTaskWork_
	mov r4, r0
	bl ReleaseTouchInput
	ldr r0, =0x00000E2C
	add r0, r4, r0
	bl TimeAttackLeaderboardsMenu__ReleaseAssets
	mov r0, #0x39
	lsl r0, r0, #6
	add r0, r4, r0
	bl TimeAttackRecordsMenu__ReleaseAssets
	ldr r0, =0x00000E28
	ldr r0, [r4, r0]
	bl StageSelectMenu__ReleaseAssets
	ldr r0, =0x00000E28
	mov r1, #0
	str r1, [r4, r0]
	sub r0, r0, #4
	ldr r0, [r4, r0]
	bl CharacterSelectMenu__ReleaseAssets
	ldr r0, =0x00000E24
	mov r1, #0
	str r1, [r4, r0]
	bl TimeAttackMenuHeader__Destroy
	bl ReleaseConnectionStatusIconAssets
	bl TimeAttackBackButton__Destroy
	ldr r0, =0x00001098
	add r0, r4, r0
	bl ConfirmDialog__Release
	ldr r0, =0x00000E54
	add r0, r4, r0
	bl ConfirmButtons__Release
	bl TimeAttackMessageWindow__Destroy
	bl TimeAttackMenuBG__Destroy
	ldr r0, =0x00001510
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _0216CA5A
	bl ReleaseSysSound
_0216CA5A:
	bl TimeAttackMenu__ReleaseArchives
	bl DestroyVSRoomManager
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The backgrounds: 0 the text, 1 the window, or the frame of the title in the engine B, and 3 the pattern.
NONMATCH_FUNC void TimeAttackMenu__SetupDisplay(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu__ResetDisplay();

    VRAMSystem__Init(VRAM_MODE_0);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(GX_BGMODE_0);
    renderCurrentDisplay = GX_DISP_SELECT_MAIN_SUB;

    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x18000);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x18000);
    G2_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000, GX_BG_CHARBASE_0x18000, GX_BG_EXTPLTT_01);
    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1800, GX_BG_CHARBASE_0x18000, GX_BG_EXTPLTT_01);
    TilePixels__ClearBackground(GRAPHICS_ENGINE_A, BACKGROUND_0);
    TilePixels__ClearBackground(GRAPHICS_ENGINE_A, BACKGROUND_1);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000, GX_BG_CHARBASE_0x1c000, GX_BG_EXTPLTT_01);
#else
    // clang-format off
	push {r4, lr}
	bl TimeAttackMenu__ResetDisplay
	mov r0, #0
	bl VRAMSystem__Init
	mov r1, #0
	mov r0, #1
	mov r2, r1
	bl GX_SetGraphicsMode
	mov r0, #0
	bl GXS_SetGraphicsMode
	ldr r0, =renderCurrentDisplay
	mov r1, #1
	str r1, [r0]
	ldr r0, =0x0400000E
	mov r2, #0x43
	ldrh r1, [r0, #0]
	ldr r4, =0x0400100E
	mov r3, r1
	ldr r1, =0x00004018
	and r3, r2
	orr r3, r1
	strh r3, [r0]
	ldrh r3, [r4, #0]
	and r3, r2
	orr r1, r3
	sub r3, r0, #6
	strh r1, [r4]
	ldrh r1, [r3, #0]
	mov r4, r1
	and r4, r2
	lsl r1, r2, #3
	orr r1, r4
	strh r1, [r3]
	sub r1, r0, #4
	ldrh r0, [r1, #0]
	and r2, r0
	mov r0, #0xc6
	lsl r0, r0, #2
	orr r0, r2
	strh r0, [r1]
	mov r0, #0
	mov r1, r0
	bl TilePixels__ClearBackground
	mov r0, #0
	mov r1, #1
	bl TilePixels__ClearBackground
	ldr r2, =0x0400100A
	mov r0, #0x43
	ldrh r1, [r2, #0]
	and r1, r0
	ldr r0, =0x0000821C
	orr r0, r1
	strh r0, [r2]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The order of the backgrounds, and only the ones that are always seen.
NONMATCH_FUNC void TimeAttackMenu__ResetDisplay(void)
{
#ifdef NON_MATCHING
    G2_SetBG0Priority(0);
    G2_SetBG1Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(3);
    GX_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);

    G2S_SetBG0Priority(0);
    G2S_SetBG1Priority(1);
    G2S_SetBG2Priority(2);
    G2S_SetBG3Priority(3);
    GXS_SetVisiblePlane(GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
#else
    // clang-format off
	push {r4, r5, r6, r7}
	ldr r0, =0x04000008
	mov r4, #3
	ldrh r1, [r0, #0]
	mov r2, #1
	mov r3, #2
	bic r1, r4
	strh r1, [r0]
	ldrh r1, [r0, #2]
	mov r5, #3
	ldr r6, =0xFFFFE0FF
	bic r1, r4
	orr r1, r2
	strh r1, [r0, #2]
	ldrh r1, [r0, #4]
	bic r1, r4
	orr r1, r3
	strh r1, [r0, #4]
	ldrh r1, [r0, #6]
	bic r1, r4
	orr r1, r5
	strh r1, [r0, #6]
	sub r0, #8
	ldr r1, [r0, #0]
	mov r7, r1
	mov r1, #0x19
	and r7, r6
	lsl r1, r1, #8
	orr r1, r7
	str r1, [r0]
	ldr r0, =0x04001008
	ldrh r1, [r0, #0]
	bic r1, r4
	strh r1, [r0]
	ldrh r1, [r0, #2]
	bic r1, r4
	orr r1, r2
	strh r1, [r0, #2]
	ldrh r1, [r0, #4]
	bic r1, r4
	orr r1, r3
	strh r1, [r0, #4]
	ldrh r1, [r0, #6]
	bic r1, r4
	orr r1, r5
	strh r1, [r0, #6]
	sub r0, #8
	ldr r1, [r0, #0]
	mov r2, r1
	and r2, r6
	lsl r1, r5, #0xb
	orr r1, r2
	str r1, [r0]
	pop {r4, r5, r6, r7}
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads the menu's own files.
NONMATCH_FUNC void TimeAttackMenu__LoadArchives(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    work->archiveCommon = ArchiveFile__Load(aBbDmtaMenuBb_0_ovl03, BUNDLE_FILE_COMMON, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_IS_COMPRESSED, NULL);
    StageClear__LoadFiles(work->archiveCommon, &work->sprCommon, ARCHIVE_FILE_SPRITES, &work->sprNextMark, ARCHIVE_FILE_SPR_NEXT, &work->bgHeader, ARCHIVE_FILE_BACKGROUND, NULL);

    work->archiveText = ArchiveFile__Load(aBbDmtaMenuBb_0_ovl03, GetGameLanguage(), ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_IS_COMPRESSED, NULL);
    StageClear__LoadFiles(work->archiveText, &work->messages, ARCHIVE_FILE_MESSAGES, &work->sprText, ARCHIVE_FILE_SPRITES_TEXT, NULL);

    work->sprCursor     = ArchiveFile__Load(aBbNlBb_4, NL_FILE_CURSOR, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_NONE, NULL);
    work->sprWifiIcon   = ArchiveFile__Load(aBbNlBb_4, NL_FILE_WIFI_ICON, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_NONE, NULL);
    work->sprBackButton = ArchiveFile__Load(aBbNlBb_4, NL_FILE_BACK_BUTTON, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_NONE, NULL);
    work->fontFile      = ArchiveFile__Load(aFntFontAllFnt_4_ovl03, ARCHIVEFILE_ID_NONE, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_NONE, NULL);
#else
    // clang-format off
	push {r4, lr}
	sub sp, #0x10
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r2, #0
	ldr r0, =aBbDmtaMenuBb_0_ovl03
	str r2, [sp]
	mov r1, #6
	mov r3, #1
	bl ArchiveFile__Load
	str r0, [r4]
	mov r0, #1
	str r0, [sp]
	mov r0, r4
	add r0, #0x10
	str r0, [sp, #4]
	mov r0, #2
	mov r1, r4
	mov r3, r4
	str r0, [sp, #8]
	mov r2, #0
	str r2, [sp, #0xc]
	ldr r0, [r4, #0]
	add r1, #0x18
	add r3, #0x28
	bl StageClear__LoadFiles
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _0216CBF0
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0216CBDC:
	.hword _0216CBE8 - _0216CBDC - 2
	.hword _0216CBE8 - _0216CBDC - 2
	.hword _0216CBE8 - _0216CBDC - 2
	.hword _0216CBE8 - _0216CBDC - 2
	.hword _0216CBE8 - _0216CBDC - 2
	.hword _0216CBE8 - _0216CBDC - 2
_0216CBE8:
	bl RenderCore_GetLanguagePtr
	ldrb r1, [r0, #0]
	b _0216CBF2
_0216CBF0:
	mov r1, #1
_0216CBF2:
	mov r2, #0
	ldr r0, =aBbDmtaMenuBb_0_ovl03
	str r2, [sp]
	mov r3, #1
	bl ArchiveFile__Load
	str r0, [r4, #4]
	mov r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	mov r1, r4
	mov r3, r4
	ldr r0, [r4, #4]
	add r1, #0xc
	mov r2, #1
	add r3, #0x14
	bl StageClear__LoadFiles
	mov r2, #0
	ldr r0, =aBbNlBb_4
	str r2, [sp]
	mov r1, #9
	mov r3, r2
	bl ArchiveFile__Load
	str r0, [r4, #0x1c]
	mov r2, #0
	ldr r0, =aBbNlBb_4
	str r2, [sp]
	mov r1, #0xc
	mov r3, r2
	bl ArchiveFile__Load
	str r0, [r4, #0x20]
	mov r2, #0
	ldr r0, =aBbNlBb_4
	str r2, [sp]
	mov r1, #1
	mov r3, r2
	bl ArchiveFile__Load
	mov r2, #0
	str r0, [r4, #0x24]
	ldr r0, =aFntFontAllFnt_4_ovl03
	sub r1, r2, #1
	mov r3, r2
	str r2, [sp]
	bl ArchiveFile__Load
	str r0, [r4, #8]
	add sp, #0x10
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Frees them.
NONMATCH_FUNC void TimeAttackMenu__ReleaseArchives(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    HeapFree(HEAP_USER, work->fontFile);
    HeapFree(HEAP_USER, work->sprBackButton);
    HeapFree(HEAP_USER, work->sprWifiIcon);
    HeapFree(HEAP_USER, work->sprCursor);
    HeapFree(HEAP_USER, work->archiveText);
    HeapFree(HEAP_USER, work->archiveCommon);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, [r4, #8]
	bl _FreeHEAP_USER
	ldr r0, [r4, #0x24]
	bl _FreeHEAP_USER
	ldr r0, [r4, #0x20]
	bl _FreeHEAP_USER
	ldr r0, [r4, #0x1c]
	bl _FreeHEAP_USER
	ldr r0, [r4, #4]
	bl _FreeHEAP_USER
	ldr r0, [r4, #0]
	bl _FreeHEAP_USER
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The pattern behind everything: the Time Attack's own, but in a mission or at the start of the story.
NONMATCH_FUNC void TimeAttackMenuBG__Create(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    MenuBackgroundID id = MENUBACKGROUND_TIME_ATTACK;
    if (gameState.gameMode == GAMEMODE_MISSION)
        id = MENUBACKGROUND_MENU;
    else if (GetSysEventManager()->currentEventID == SYSEVENT_7)
        id = MENUBACKGROUND_MENU;

    MenuBackground__Load(&work->background, BACKGROUND_3, BACKGROUND_3, id);
    work->taskBackground = TaskCreateNoWork(TimeAttackMenuBG__Main, NULL, TASK_FLAG_NONE, 0, PRIORITY_BACKGROUND, TASK_GROUP(0), TimeAttackMenuBG);
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0xc
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =gameState
	add r4, #0x2c
	ldr r0, [r0, #0x14]
	mov r5, #1
	cmp r0, #3
	bne _0216CCC2
	mov r5, #0
	b _0216CCD0
_0216CCC2:
	bl GetSysEventManager
	mov r1, #0xc
	ldrsh r0, [r0, r1]
	cmp r0, #7
	bne _0216CCD0
	mov r5, #0
_0216CCD0:
	mov r1, #3
	add r0, r4, #4
	mov r2, r1
	mov r3, r5
	bl MenuBackground__Load
	mov r1, #0
	ldr r0, =0x00002042
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =TimeAttackMenuBG__Main
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	str r0, [r4]
	add sp, #0xc
	pop {r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Lets it go.
NONMATCH_FUNC void TimeAttackMenuBG__Destroy(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    DestroyTask(work->taskBackground);
    MenuBackground__Release(&work->background);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, [r0, #0x2c]
	add r4, #0x2c
	bl DestroyTask
	add r0, r4, #4
	bl MenuBackground__Release
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Prepares what the window of the messages uses.
NONMATCH_FUNC void TimeAttackMessageWindow__Init(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work             = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    TimeAttackMessageWindow *message = &work->message;

    MI_CpuClear16(message, sizeof(*message));
    FontWindow__Init(&message->fontWindow);
    FontAnimator__Init(&message->fontAnimator);
    FontWindowAnimator__Init(&message->windowAnimator);
    FontWindow__LoadFromMemory(&message->fontWindow, work->fontFile, TRUE);
    message->hasNextMark = FALSE;

    AnimatorSprite *aniNextMark = &message->aniNextMark;
    u32 spriteSize              = SpriteUnknown__GetSpriteSize(work->sprNextMark, GRAPHICS_ENGINE_A);
    SpriteUnknown__InitAnimator(aniNextMark, work->sprNextMark, 0, ANIMATOR_FLAG_DISABLE_DRAW | ANIMATOR_FLAG_DISABLE_LOOPING, GRAPHICS_ENGINE_A, spriteSize, PALETTE_ROW_15,
                                SPRITE_PRIORITY_1, SPRITE_ORDER_0);
    aniNextMark->pos.x = NEXT_MARK_X;
    aniNextMark->pos.y = NEXT_MARK_Y;
    AnimatorSprite__ProcessAnimationFast(aniNextMark);
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0x14
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r2, #0x69
	mov r4, r0
	lsl r2, r2, #2
	add r5, r4, r2
	mov r0, #0
	mov r1, r5
	add r2, #0xa8
	bl MIi_CpuClear16
	mov r0, r5
	add r0, #0x74
	bl FontWindow__Init
	mov r0, #0x49
	lsl r0, r0, #2
	add r0, r5, r0
	bl FontAnimator__Init
	mov r0, #0x7a
	lsl r0, r0, #2
	add r0, r5, r0
	bl FontWindowAnimator__Init
	mov r0, r5
	ldr r1, [r4, #8]
	add r0, #0x74
	mov r2, #1
	bl FontWindow__LoadFromMemory
	mov r1, #0
	str r1, [r5, #0xc]
	ldr r0, [r4, #0x28]
	add r5, #0x10
	bl SpriteUnknown__GetSpriteSize
	mov r2, #0
	str r2, [sp]
	str r0, [sp, #4]
	mov r0, #0xf
	str r0, [sp, #8]
	mov r0, #1
	str r0, [sp, #0xc]
	str r2, [sp, #0x10]
	ldr r1, [r4, #0x28]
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
// Lets it go.
NONMATCH_FUNC void TimeAttackMessageWindow__Destroy(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work             = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    TimeAttackMessageWindow *message = &work->message;

    if (message->task != NULL)
        DestroyTask(message->task);
    if (message->taskDraw != NULL)
        DestroyTask(message->taskDraw);

    AnimatorSprite__Release(&message->aniNextMark);
    FontWindowAnimator__Release(&message->windowAnimator);
    FontAnimator__Release(&message->fontAnimator);
    FontWindow__Release(&message->fontWindow);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x69
	lsl r1, r1, #2
	add r4, r0, r1
	ldr r0, [r4, #0]
	cmp r0, #0
	beq _0216CDCA
	bl DestroyTask
_0216CDCA:
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _0216CDD4
	bl DestroyTask
_0216CDD4:
	mov r0, r4
	add r0, #0x10
	bl AnimatorSprite__Release
	mov r0, #0x7a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__Release
	mov r0, #0x49
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontAnimator__Release
	add r4, #0x74
	mov r0, r4
	bl FontWindow__Release
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Prepares the window's backgrounds and starts its tasks, with the window closed.
NONMATCH_FUNC void TimeAttackMessageWindow__Create(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work             = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    TimeAttackMessageWindow *message = &work->message;

    renderCoreGFXControlA.bgPosition[BACKGROUND_0].x = renderCoreGFXControlA.bgPosition[BACKGROUND_0].y = renderCoreGFXControlA.bgPosition[BACKGROUND_1].x =
        renderCoreGFXControlA.bgPosition[BACKGROUND_1].y = 0;

    FontAnimator__LoadFont1(&message->fontAnimator, &message->fontWindow, FONTANIMATOR_FLAG_NONE, TEXT_X, TEXT_Y, TEXT_WIDTH, TEXT_HEIGHT, GRAPHICS_ENGINE_A, BACKGROUND_0,
                            TEXT_PALETTE, TEXT_TILE_START);
    FontAnimator__LoadMappingsFunc(&message->fontAnimator);
    FontAnimator__LoadPaletteFunc(&message->fontAnimator);
    FontAnimator__ClearPixels(&message->fontAnimator);
    FontAnimator__LoadMPCFile(&message->fontAnimator, work->messages);

    u16 characterBaseA, characterBaseBlock;
    GetVRAMCharacterConfig(GRAPHICS_ENGINE_A, BACKGROUND_1, &characterBaseA, &characterBaseBlock);
    u8 *vram = (u8 *)VRAMSystem__VRAM_BG[GRAPHICS_ENGINE_A];
    MI_CpuClearFast(vram + 0x10000 * characterBaseA + 0x4000 * characterBaseBlock + WINDOW_TILE_START * TILE_BYTES, TILE_BYTES);

    s32 mappingsMode;
    u16 screenBaseA, screenBaseBlock;
    GetVRAMTileConfig(GRAPHICS_ENGINE_A, BACKGROUND_1, &mappingsMode, &screenBaseA, &screenBaseBlock);
    MI_CpuClearFast(vram + 0x10000 * screenBaseA + 0x800 * screenBaseBlock, sizeof(GXScrText32x32));

    FontWindowAnimator__Load1(&message->windowAnimator, &message->fontWindow, FONTWINDOWANIMATOR_FLAG_NONE, FONTWINDOWANIMATOR_ARC_WIN_SIMPLE, WINDOW_FRAME, WINDOW_X, WINDOW_Y,
                              WINDOW_WIDTH, WINDOW_HEIGHT, GRAPHICS_ENGINE_A, BACKGROUND_1, WINDOW_PALETTE, WINDOW_TILE_START, 0);
    QueueUncompressedPalette((void *)FontAnimator__Palettes[FONT_PALETTE], FONT_COLOR_COUNT, PALETTE_MODE_SPRITE, HW_BG_PLTT + FONT_PALETTE_OFFSET);

    message->nextMessage = MESSAGE_NONE;
    message->message     = message->nextMessage;
    message->task        = TaskCreateNoWork(TimeAttackMessageWindow__Main1, NULL, TASK_FLAG_NONE, 0, PRIORITY_MESSAGE, TASK_GROUP(0), TimeAttackMessageWindow);
    message->taskDraw    = TaskCreateNoWork(TimeAttackMessageWindow__Main2, NULL, TASK_FLAG_NONE, 0, PRIORITY_MESSAGE_DRAW, TASK_GROUP(0), TimeAttackMessageWindow);
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0x34
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =renderCoreGFXControlA
	mov r2, #0
	strh r2, [r1, #6]
	ldrh r3, [r1, #6]
	mov r4, r0
	mov r0, #0x69
	strh r3, [r1, #4]
	strh r3, [r1, #2]
	strh r3, [r1]
	mov r3, #3
	lsl r0, r0, #2
	add r5, r4, r0
	sub r0, #0x80
	str r3, [sp]
	mov r1, #0x1a
	str r1, [sp, #4]
	mov r1, #0x12
	str r1, [sp, #8]
	str r2, [sp, #0xc]
	str r2, [sp, #0x10]
	mov r1, #0xc
	str r1, [sp, #0x14]
	add r1, #0xf4
	str r1, [sp, #0x18]
	mov r1, r5
	add r0, r5, r0
	add r1, #0x74
	bl FontAnimator__LoadFont1
	mov r0, #0x49
	lsl r0, r0, #2
	add r0, r5, r0
	bl FontAnimator__LoadMappingsFunc
	mov r0, #0x49
	lsl r0, r0, #2
	add r0, r5, r0
	bl FontAnimator__LoadPaletteFunc
	mov r0, #0x49
	lsl r0, r0, #2
	add r0, r5, r0
	bl FontAnimator__ClearPixels
	mov r0, #0x49
	lsl r0, r0, #2
	ldr r1, [r4, #0xc]
	add r0, r5, r0
	bl FontAnimator__LoadMPCFile
	add r3, sp, #0x2c
	mov r0, #0
	mov r1, #1
	add r2, sp, #0x2c
	add r3, #2
	bl GetVRAMCharacterConfig
	add r1, sp, #0x28
	ldrh r2, [r1, #4]
	ldrh r1, [r1, #6]
	ldr r0, =VRAMSystem__VRAM_BG
	lsl r2, r2, #0x10
	ldr r4, [r0, #0]
	lsl r1, r1, #0xe
	add r1, r2, r1
	add r2, r4, r1
	mov r1, #0x19
	lsl r1, r1, #8
	add r1, r2, r1
	mov r0, #0
	mov r2, #0x20
	bl MIi_CpuClearFast
	add r0, sp, #0x28
	add r0, #2
	str r0, [sp]
	mov r0, #0
	mov r1, #1
	add r2, sp, #0x30
	add r3, sp, #0x28
	bl GetVRAMTileConfig
	add r1, sp, #0x28
	ldrh r2, [r1, #0]
	ldrh r1, [r1, #2]
	mov r0, #0
	lsl r2, r2, #0x10
	lsl r1, r1, #0xb
	add r1, r2, r1
	mov r2, #2
	add r1, r4, r1
	lsl r2, r2, #0xa
	bl MIi_CpuClearFast
	mov r0, #2
	str r0, [sp]
	str r0, [sp, #4]
	mov r0, #3
	str r0, [sp, #8]
	mov r0, #0x1c
	str r0, [sp, #0xc]
	mov r0, #0x12
	str r0, [sp, #0x10]
	mov r2, #0
	mov r1, r5
	str r2, [sp, #0x14]
	mov r0, #1
	str r0, [sp, #0x18]
	mov r0, #0xd
	str r0, [sp, #0x1c]
	mov r0, #0xc8
	str r0, [sp, #0x20]
	mov r0, #0x7a
	lsl r0, r0, #2
	add r0, r5, r0
	add r1, #0x74
	mov r3, r2
	str r2, [sp, #0x24]
	bl FontWindowAnimator__Load1
	ldr r0, =FontAnimator__Palettes+0x00000008
	ldr r3, =0x05000182
	mov r1, #4
	mov r2, #0
	bl QueueUncompressedPalette
	mov r1, #0
	ldr r0, =0x0000FFFF
	mov r2, r1
	strh r0, [r5, #8]
	ldrh r0, [r5, #8]
	mov r3, r1
	strh r0, [r5, #0xa]
	ldr r0, =0x00002045
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =TimeAttackMessageWindow__Main1
	str r1, [sp, #8]
	bl TaskCreate_
	mov r1, #0
	str r0, [r5]
	ldr r0, =0x00002085
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =TimeAttackMessageWindow__Main2
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	str r0, [r5, #4]
	add sp, #0x34
	pop {r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The text has a code where the mark under it is wanted.
NONMATCH_FUNC void TimeAttackMessageWindow__FontCallback(u32 type, FontAnimator *animator, void *context)
{
#ifdef NON_MATCHING
    TimeAttackMessageWindow *message = (TimeAttackMessageWindow *)context;

    if (type == TEXT_CODE_NEXT)
        message->hasNextMark = TRUE;
#else
    // clang-format off
	cmp r0, #0xa
	bne _0216CF70
	mov r0, #1
	str r0, [r2, #0xc]
_0216CF70:
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The title, below the screen, and the list of buttons, empty.
NONMATCH_FUNC void TimeAttackMenuHeader__Create(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work         = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    TimeAttackMenuHeader *header = &work->header;

    InitBackground(&header->background, work->bgHeader, BACKGROUND_FLAG_LOAD_ALL, GRAPHICS_ENGINE_B, BACKGROUND_1, HW_LCD_WIDTH / 8, HW_LCD_HEIGHT / 8);
    DrawBackground(&header->background);

    // The half of the background that is seen when there is no title
    s32 mappingsMode;
    u16 screenBaseA, screenBaseBlock;
    GetVRAMTileConfig(GRAPHICS_ENGINE_B, BACKGROUND_1, &mappingsMode, &screenBaseA, &screenBaseBlock);
    MI_CpuClearFast((u8 *)VRAMSystem__VRAM_BG[GRAPHICS_ENGINE_B] + 0x10000 * screenBaseA + 0x800 * screenBaseBlock + sizeof(GXScrText32x32), sizeof(GXScrText32x32));

    header->title = TITLE_NONE;

    AnimatorSprite *aniTitle = &header->aniTitle;
    void *sprText            = work->sprText;
    u32 spriteSize           = SpriteUnknown__GetSpriteSizeFromAnimRange(sprText, GRAPHICS_ENGINE_B, TEXT_ANI_TITLE, TEXT_ANI_TITLE_LAST);
    SpriteUnknown__InitAnimator(aniTitle, sprText, TEXT_ANI_TITLE, ANIMATOR_FLAG_DISABLE_LOOPING | ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, GRAPHICS_ENGINE_B, spriteSize,
                                PALETTE_ROW_9, SPRITE_PRIORITY_0, SPRITE_ORDER_0);
    aniTitle->pos.x = TITLE_X;
    aniTitle->pos.y = TITLE_Y_HIDDEN;
    AnimatorSprite__ProcessAnimationFast(aniTitle);

    MenuButtonList__Init(&header->list, GRAPHICS_ENGINE_B, SPRITE_PRIORITY_1, SPRITE_ORDER_0);
    MenuButtonList__SetSprite(&header->list, MENUBUTTONLIST_SPRITE_CURSOR, work->sprCursor, 0, PALETTE_ROW_2, CURSOR_X, CURSOR_Y);
    MenuButtonList__SetSprite(&header->list, MENUBUTTONLIST_SPRITE_SHADOW, work->sprCommon, ANI_BUTTON_SHADOW, PALETTE_ROW_1, 0, 0);

    header->task     = TaskCreateNoWork(TimeAttackMenuHeader__Main1, NULL, TASK_FLAG_NONE, 0, PRIORITY_HEADER, TASK_GROUP(0), TimeAttackMenuHeader);
    header->taskDraw = TaskCreateNoWork(TimeAttackMenuHeader__Main2, NULL, TASK_FLAG_NONE, 0, PRIORITY_HEADER_DRAW, TASK_GROUP(0), TimeAttackMenuHeader);
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x1c
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x3f
	lsl r0, r0, #4
	mov r3, #1
	add r5, r4, r0
	mov r6, #0x26
	str r3, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	mov r0, #0x18
	str r0, [sp, #8]
	lsl r6, r6, #6
	ldr r1, [r4, #0x10]
	add r0, r5, r6
	mov r2, #0x38
	bl InitBackground
	add r0, r5, r6
	bl DrawBackground
	add r0, sp, #0x14
	add r0, #2
	str r0, [sp]
	mov r0, #1
	mov r1, r0
	add r2, sp, #0x18
	add r3, sp, #0x14
	bl GetVRAMTileConfig
	ldr r1, =VRAMSystem__VRAM_BG
	add r3, sp, #0x14
	ldr r2, [r1, #4]
	ldrh r1, [r3, #0]
	ldrh r3, [r3, #2]
	mov r0, #0
	lsl r1, r1, #0x10
	lsl r3, r3, #0xb
	add r1, r1, r3
	add r1, r2, r1
	mov r2, #2
	lsl r2, r2, #0xa
	add r1, r1, r2
	bl MIi_CpuClearFast
	mov r0, r6
	ldr r1, =0x0000FFFF
	add r0, #0xac
	strh r1, [r5, r0]
	sub r0, #0x64
	mov r1, #1
	ldr r7, [r4, #0x14]
	add r6, r5, r0
	mov r0, r7
	mov r2, #0
	mov r3, r1
	bl SpriteUnknown__GetSpriteSizeFromAnimRange
	mov r1, #1
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #9
	str r0, [sp, #8]
	mov r2, #0
	str r2, [sp, #0xc]
	ldr r3, =0x00000804
	mov r0, r6
	mov r1, r7
	str r2, [sp, #0x10]
	bl SpriteUnknown__InitAnimator
	mov r0, #0x22
	strh r0, [r6, #8]
	mov r0, #0xd0
	mov r1, #0
	strh r0, [r6, #0xa]
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r5
	mov r1, #1
	add r0, #8
	mov r2, r1
	mov r3, #0
	bl MenuButtonList__Init
	mov r0, #2
	str r0, [sp]
	mov r0, #8
	str r0, [sp, #4]
	str r0, [sp, #8]
	mov r0, r5
	ldr r2, [r4, #0x1c]
	add r0, #8
	mov r1, #1
	mov r3, #0
	bl MenuButtonList__SetSprite
	mov r0, #1
	str r0, [sp]
	mov r3, #0
	str r3, [sp, #4]
	str r3, [sp, #8]
	mov r0, r5
	ldr r2, [r4, #0x18]
	add r0, #8
	mov r1, #2
	bl MenuButtonList__SetSprite
	mov r1, #0
	ldr r0, =0x00002044
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =TimeAttackMenuHeader__Main1
	str r1, [sp, #8]
	mov r3, r1
	bl TaskCreate_
	mov r1, #0
	str r0, [r5]
	ldr r0, =0x00002084
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =TimeAttackMenuHeader__Main2
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	str r0, [r5, #4]
	add sp, #0x1c
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Lets them go.
NONMATCH_FUNC void TimeAttackMenuHeader__Destroy(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    DestroyTask(work->header.taskDraw);
    DestroyTask(work->header.task);
    MenuButtonList__Release(&work->header.list);
    AnimatorSprite__Release(&work->header.aniTitle);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x3f
	lsl r0, r0, #4
	add r5, r4, r0
	ldr r0, [r5, #4]
	bl DestroyTask
	mov r0, #0x3f
	lsl r0, r0, #4
	ldr r0, [r4, r0]
	bl DestroyTask
	mov r0, r5
	add r0, #8
	bl MenuButtonList__Release
	ldr r0, =0x000009C8
	add r0, r5, r0
	bl AnimatorSprite__Release
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The back button, which isn't seen until it does something.
NONMATCH_FUNC void TimeAttackBackButton__Create(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work         = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    TimeAttackBackButton *button = &work->backButton;
    AnimatorSprite *animator     = &button->animator;

    TouchField__Init(&button->touchField);
    button->touchField.mode           = TOUCHFIELD_MODE_0;
    button->touchField.delayDuration1 = 0;
    button->touchField.rectSize2      = 0;

    u32 spriteSize = SpriteUnknown__GetSpriteSize(work->sprBackButton, GRAPHICS_ENGINE_B);
    SpriteUnknown__InitAnimator(animator, work->sprBackButton, 0, ANIMATOR_FLAG_DISABLE_LOOPING | ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, GRAPHICS_ENGINE_B, spriteSize,
                                PALETTE_ROW_15, SPRITE_PRIORITY_0, SPRITE_ORDER_1);
    animator->pos.x = BACK_BUTTON_X;
    animator->pos.y = BACK_BUTTON_Y;
    AnimatorSprite__ProcessAnimationFast(animator);

    TouchField__InitAreaSprite(&button->touchArea, animator, 0, 0, TimeAttackBackButton__TouchCallback, button);
    TouchField__AddArea(&button->touchField, &button->touchArea, 0);
    button->callback = NULL;
    button->context  = NULL;

    button->task     = TaskCreateNoWork(TimeAttackBackButton__Main1, NULL, TASK_FLAG_NONE, 0, PRIORITY_BACK_BUTTON, TASK_GROUP(0), TimeAttackBackButton);
    button->taskDraw = TaskCreateNoWork(TimeAttackBackButton__Main2, NULL, TASK_FLAG_NONE, 0, PRIORITY_BACK_BUTTON_DRAW, TASK_GROUP(0), TimeAttackBackButton);
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #0x14
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r6, r0
	mov r4, r6
	add r4, #0xdc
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
	ldr r0, [r6, #0x24]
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
	ldr r1, [r6, #0x24]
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
	ldr r0, =TimeAttackBackButton__TouchCallback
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
	ldr r0, =TimeAttackBackButton__Main1
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	mov r1, #0
	add r6, #0xdc
	str r0, [r6]
	ldr r0, =0x00002083
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =TimeAttackBackButton__Main2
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
// Lets it go.
NONMATCH_FUNC void TimeAttackBackButton__Destroy(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    DestroyTask(work->backButton.taskDraw);
    DestroyTask(work->backButton.task);
    AnimatorSprite__Release(&work->backButton.animator);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r5, r4
	add r5, #0xdc
	ldr r0, [r5, #4]
	bl DestroyTask
	add r4, #0xdc
	ldr r0, [r4, #0]
	bl DestroyTask
	add r5, #0x64
	mov r0, r5
	bl AnimatorSprite__Release
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Goes to a state of this menu, with its title, a few frames later.
NONMATCH_FUNC void TimeAttackMenu__SetState(TaskMain state, u16 title)
{
#ifdef NON_MATCHING
    Task *task           = TimeAttackMenu__Singleton;
    TimeAttackMenu *work = TaskGetWork(task, TimeAttackMenu);

    TimeAttackMenu__ResetDisplay();
    TimeAttackMenuHeader__SetTitle(title);
    work->nextState = state;
    SetTaskMainEvent(task, TimeAttackMenu__Main_SetState);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r5, r0
	ldr r0, =TimeAttackMenu__Singleton
	mov r6, r1
	ldr r7, [r0, #0]
	mov r0, r7
	bl GetTaskWork_
	mov r4, r0
	bl TimeAttackMenu__ResetDisplay
	mov r0, r6
	bl TimeAttackMenuHeader__SetTitle
	ldr r0, =0x000014F8
	ldr r1, =TimeAttackMenu__Main_SetState
	str r5, [r4, r0]
	mov r0, r7
	bl SetTaskMainEvent
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Goes to a state once the list closed and the title is out. The flags are LIST_FLAG_*.
NONMATCH_FUNC void TimeAttackMenu__SetStateAfterList(TaskMain state, u32 flags)
{
#ifdef NON_MATCHING
    Task *task           = TimeAttackMenu__Singleton;
    TimeAttackMenu *work = TaskGetWork(task, TimeAttackMenu);

    work->nextState = state;
    work->listFlags = flags;

    if ((flags & LIST_FLAG_SHORT_DELAY) != 0)
        work->timer = LIST_DELAY_SHORT;
    else
        work->timer = LIST_DELAY;

    SetTaskMainEvent(task, TimeAttackMenu__Main_AwaitList);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r5, r0
	ldr r0, =TimeAttackMenu__Singleton
	mov r4, r1
	ldr r6, [r0, #0]
	mov r0, r6
	bl GetTaskWork_
	ldr r1, =0x000014F8
	mov r2, r1
	str r5, [r0, r1]
	add r2, #8
	str r4, [r0, r2]
	mov r2, #4
	tst r2, r4
	beq _0216D248
	mov r2, #0xc
	b _0216D24A
_0216D248:
	mov r2, #0x1c
_0216D24A:
	sub r1, r1, #4
	str r2, [r0, r1]
	ldr r1, =TimeAttackMenu__Main_AwaitList
	mov r0, r6
	bl SetTaskMainEvent
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The title, which comes and goes by itself; TITLE_NONE takes it out.
NONMATCH_FUNC void TimeAttackMenuHeader__SetTitle(u16 title)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    work->header.title = title;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00000E1C
	strh r4, [r0, r1]
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Whether the title is on the screen, or moving.
NONMATCH_FUNC BOOL TimeAttackMenuHeader__IsTitleVisible(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    return work->header.task->main != TimeAttackMenuHeader__Main1;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x3f
	lsl r1, r1, #4
	ldr r0, [r0, r1]
	ldr r2, =TimeAttackMenuHeader__Main1
	ldr r0, [r0, #8]
	cmp r2, r0
	beq _0216D29C
	mov r0, #1
	pop {r3, pc}
_0216D29C:
	mov r0, #0
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The back button looks held under the stylus, and does its part when it is let go there.
NONMATCH_FUNC void TimeAttackBackButton__TouchCallback(TouchAreaResponse *response, TouchArea *area, void *userData)
{
#ifdef NON_MATCHING
    TimeAttackBackButton *button         = (TimeAttackBackButton *)userData;
    TouchAreaResponseFlags responseFlags = area->responseFlags;

    switch (response->flags)
    {
        case TOUCHAREA_RESPONSE_ENTERED_AREA_2:
            if ((responseFlags & TOUCHAREA_RESPONSE_CHECK_RECT2) == 0)
                AnimatorSprite__SetAnimation(&button->animator, 1);
            break;

        case TOUCHAREA_RESPONSE_20000:
            if ((responseFlags & TOUCHAREA_RESPONSE_CHECK_RECT2) == 0)
                AnimatorSprite__SetAnimation(&button->animator, 0);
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
	beq _0216D2C8
	lsl r0, r4, #1
	cmp r5, r0
	beq _0216D2D8
	lsl r0, r4, #2
	cmp r5, r0
	beq _0216D2E8
	pop {r3, r4, r5, pc}
_0216D2C8:
	lsr r0, r4, #5
	tst r0, r3
	bne _0216D2F2
	mov r0, r1
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	pop {r3, r4, r5, pc}
_0216D2D8:
	lsr r0, r4, #5
	tst r0, r3
	bne _0216D2F2
	mov r0, r1
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	pop {r3, r4, r5, pc}
_0216D2E8:
	ldr r1, [r2, #0xc]
	cmp r1, #0
	beq _0216D2F2
	ldr r0, [r2, #0x10]
	blx r1
_0216D2F2:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The list of the menu itself.
NONMATCH_FUNC void TimeAttackMenu__ListCallback_Main(MenuButtonListEvent event, MenuButtonList *list, void *arg)
{
#ifdef NON_MATCHING
    switch (event)
    {
        case MENUBUTTONLIST_EVENT_OPENED:
            TimeAttackMenu__SetBackButtonCallback(TimeAttackMenu__BackCallback_CancelList, list);
            return;

        case MENUBUTTONLIST_EVENT_BACK:
            TimeAttackMenu__SetStateAfterList(TimeAttackMenu__Main_LeaveBack, LIST_FLAG_FADE | LIST_FLAG_SHORT_DELAY);
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);
            break;

        case MENUBUTTONLIST_EVENT_CHOSEN:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
            break;

        case MENUBUTTONLIST_EVENT_MOVED:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
            return;

        default:
            return;
    }

    TimeAttackMenu__SetMessage(MESSAGE_NONE);
    TimeAttackMenu__SetBackButtonCallback(NULL, NULL);
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #6
	bhi _0216D34A
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0216D306:
	.hword _0216D314 - _0216D306 - 2
	.hword _0216D32C - _0216D306 - 2
	.hword _0216D34A - _0216D306 - 2
	.hword _0216D31C - _0216D306 - 2
	.hword _0216D34A - _0216D306 - 2
	.hword _0216D34A - _0216D306 - 2
	.hword _0216D334 - _0216D306 - 2
_0216D314:
	ldr r0, =TimeAttackMenu__BackCallback_CancelList
	bl TimeAttackMenu__SetBackButtonCallback
	pop {r3, pc}
_0216D31C:
	ldr r0, =TimeAttackMenu__Main_LeaveBack
	mov r1, #5
	bl TimeAttackMenu__SetStateAfterList
	mov r0, #1
	bl PlaySysMenuNavSfx
	b _0216D33C
_0216D32C:
	mov r0, #0
	bl PlaySysMenuNavSfx
	b _0216D33C
_0216D334:
	mov r0, #2
	bl PlaySysMenuNavSfx
	pop {r3, pc}
_0216D33C:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	mov r0, #0
	mov r1, r0
	bl TimeAttackMenu__SetBackButtonCallback
_0216D34A:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The list after a stage, which can't be left with the back key.
NONMATCH_FUNC void TimeAttackMenu__ListCallback_AfterStage(MenuButtonListEvent event, MenuButtonList *list, void *arg)
{
#ifdef NON_MATCHING
    switch (event)
    {
        case MENUBUTTONLIST_EVENT_CLOSED_CHOSEN:
        case MENUBUTTONLIST_EVENT_CLOSED_BACK:
            MenuButtonList__SetDefaultKeys(list);
            break;

        case MENUBUTTONLIST_EVENT_MOVED:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #4
	beq _0216D368
	cmp r0, #5
	beq _0216D368
	cmp r0, #6
	beq _0216D370
	pop {r3, pc}
_0216D368:
	mov r0, r1
	bl MenuButtonList__SetDefaultKeys
	pop {r3, pc}
_0216D370:
	mov r0, #2
	bl PlaySysMenuNavSfx
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Chooses the character and the stage.
NONMATCH_FUNC void TimeAttackMenu__ButtonCallback_Play(MenuButtonEvent event, MenuButton *button, void *arg)
{
#ifdef NON_MATCHING
    switch (event)
    {
        case MENUBUTTON_EVENT_SELECTED:
            TimeAttackMenu__SetMessage(MESSAGE_PLAY);
            break;

        case MENUBUTTON_EVENT_CHOSEN:
            TimeAttackMenu__SetStateAfterList(TimeAttackMenu__Main_Play, LIST_FLAG_NONE);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #0
	beq _0216D384
	cmp r0, #2
	beq _0216D38C
	pop {r3, pc}
_0216D384:
	mov r0, #2
	bl TimeAttackMenu__SetMessage
	pop {r3, pc}
_0216D38C:
	ldr r0, =TimeAttackMenu__Main_Play
	mov r1, #0
	bl TimeAttackMenu__SetStateAfterList
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The best times.
NONMATCH_FUNC void TimeAttackMenu__ButtonCallback_Records(MenuButtonEvent event, MenuButton *button, void *arg)
{
#ifdef NON_MATCHING
    switch (event)
    {
        case MENUBUTTON_EVENT_SELECTED:
            TimeAttackMenu__SetMessage(MESSAGE_RECORDS);
            break;

        case MENUBUTTON_EVENT_CHOSEN:
            TimeAttackMenu__SetStateAfterList(TimeAttackMenu__Main_InitRecords, LIST_FLAG_NONE);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #0
	beq _0216D3A8
	cmp r0, #2
	beq _0216D3B0
	pop {r3, pc}
_0216D3A8:
	mov r0, #3
	bl TimeAttackMenu__SetMessage
	pop {r3, pc}
_0216D3B0:
	ldr r0, =TimeAttackMenu__Main_InitRecords
	mov r1, #0
	bl TimeAttackMenu__SetStateAfterList
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The leaderboards of Nintendo Wi-Fi Connection.
NONMATCH_FUNC void TimeAttackMenu__ButtonCallback_Leaderboards(MenuButtonEvent event, MenuButton *button, void *arg)
{
#ifdef NON_MATCHING
    switch (event)
    {
        case MENUBUTTON_EVENT_SELECTED:
            TimeAttackMenu__SetMessage(MESSAGE_LEADERBOARDS);
            break;

        case MENUBUTTON_EVENT_CHOSEN:
            TimeAttackMenu__SetStateAfterList(TimeAttackMenu__Main_InitLeaderboards, LIST_FLAG_NONE);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #0
	beq _0216D3CC
	cmp r0, #2
	beq _0216D3D4
	pop {r3, pc}
_0216D3CC:
	mov r0, #4
	bl TimeAttackMenu__SetMessage
	pop {r3, pc}
_0216D3D4:
	ldr r0, =TimeAttackMenu__Main_InitLeaderboards
	mov r1, #0
	bl TimeAttackMenu__SetStateAfterList
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The settings of Nintendo Wi-Fi Connection.
NONMATCH_FUNC void TimeAttackMenu__ButtonCallback_WifiSettings(MenuButtonEvent event, MenuButton *button, void *arg)
{
#ifdef NON_MATCHING
    switch (event)
    {
        case MENUBUTTON_EVENT_SELECTED:
            TimeAttackMenu__SetMessage(MESSAGE_SETTINGS);
            break;

        case MENUBUTTON_EVENT_CHOSEN:
            TimeAttackMenu__SetStateAfterList(TimeAttackMenu__Main_AskWifiSettings, LIST_FLAG_NONE);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #0
	beq _0216D3F0
	cmp r0, #2
	beq _0216D3F8
	pop {r3, pc}
_0216D3F0:
	mov r0, #5
	bl TimeAttackMenu__SetMessage
	pop {r3, pc}
_0216D3F8:
	ldr r0, =TimeAttackMenu__Main_AskWifiSettings
	mov r1, #0
	bl TimeAttackMenu__SetStateAfterList
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The same stage again.
NONMATCH_FUNC void TimeAttackMenu__ButtonCallback_Retry(MenuButtonEvent event, MenuButton *button, void *arg)
{
#ifdef NON_MATCHING
    switch (event)
    {
        case MENUBUTTON_EVENT_SELECTED:
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            break;

        case MENUBUTTON_EVENT_CHOSEN:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
            break;

        case MENUBUTTON_EVENT_CLOSED:
            TimeAttackMenu__Leave(NEXT_EVENT_STAGE);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #0
	beq _0216D418
	cmp r0, #2
	beq _0216D420
	cmp r0, #4
	beq _0216D428
	pop {r3, pc}
_0216D418:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	pop {r3, pc}
_0216D420:
	mov r0, #0
	bl PlaySysMenuNavSfx
	pop {r3, pc}
_0216D428:
	mov r0, #1
	bl TimeAttackMenu__Leave
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Shows how the stage was played.
NONMATCH_FUNC void TimeAttackMenu__ButtonCallback_Replay(MenuButtonEvent event, MenuButton *button, void *arg)
{
#ifdef NON_MATCHING
    switch (event)
    {
        case MENUBUTTON_EVENT_SELECTED:
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            break;

        case MENUBUTTON_EVENT_CHOSEN:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
            break;

        case MENUBUTTON_EVENT_CLOSED:
            gameState.gameFlag |= GAME_FLAG_REPLAY_STARTED;
            TimeAttackMenu__Leave(NEXT_EVENT_STAGE);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #0
	beq _0216D444
	cmp r0, #2
	beq _0216D44C
	cmp r0, #4
	beq _0216D454
	pop {r3, pc}
_0216D444:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	pop {r3, pc}
_0216D44C:
	mov r0, #0
	bl PlaySysMenuNavSfx
	pop {r3, pc}
_0216D454:
	ldr r1, =gameState
	mov r0, #1
	ldr r2, [r1, #0x10]
	lsl r0, r0, #0xc
	orr r0, r2
	str r0, [r1, #0x10]
	mov r0, #1
	bl TimeAttackMenu__Leave
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Chooses another character, and then the stage.
NONMATCH_FUNC void TimeAttackMenu__ButtonCallback_ChangeCharacter(MenuButtonEvent event, MenuButton *button, void *arg)
{
#ifdef NON_MATCHING
    switch (event)
    {
        case MENUBUTTON_EVENT_SELECTED:
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            break;

        case MENUBUTTON_EVENT_CHOSEN:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
            break;

        case MENUBUTTON_EVENT_CLOSED:
            SetTaskMainEvent(TimeAttackMenu__Singleton, TimeAttackMenu__Main_InitCharacterSelect);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #0
	beq _0216D480
	cmp r0, #2
	beq _0216D488
	cmp r0, #4
	beq _0216D490
	pop {r3, pc}
_0216D480:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	pop {r3, pc}
_0216D488:
	mov r0, #0
	bl PlaySysMenuNavSfx
	pop {r3, pc}
_0216D490:
	ldr r0, =TimeAttackMenu__Singleton
	ldr r1, =TimeAttackMenu__Main_InitCharacterSelect
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Chooses another stage.
NONMATCH_FUNC void TimeAttackMenu__ButtonCallback_ChangeStage(MenuButtonEvent event, MenuButton *button, void *arg)
{
#ifdef NON_MATCHING
    switch (event)
    {
        case MENUBUTTON_EVENT_SELECTED:
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            break;

        case MENUBUTTON_EVENT_CHOSEN:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
            break;

        case MENUBUTTON_EVENT_CLOSED:
            SetTaskMainEvent(TimeAttackMenu__Singleton, TimeAttackMenu__Main_InitStageSelect);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #0
	beq _0216D4B8
	cmp r0, #2
	beq _0216D4C0
	cmp r0, #4
	beq _0216D4C8
	pop {r3, pc}
_0216D4B8:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	pop {r3, pc}
_0216D4C0:
	mov r0, #0
	bl PlaySysMenuNavSfx
	pop {r3, pc}
_0216D4C8:
	ldr r0, =TimeAttackMenu__Singleton
	ldr r1, =TimeAttackMenu__Main_InitStageSelect
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Goes to the menu itself.
NONMATCH_FUNC void TimeAttackMenu__ButtonCallback_BackToMenu(MenuButtonEvent event, MenuButton *button, void *arg)
{
#ifdef NON_MATCHING
    switch (event)
    {
        case MENUBUTTON_EVENT_SELECTED:
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            break;

        case MENUBUTTON_EVENT_CHOSEN:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
            break;

        case MENUBUTTON_EVENT_CLOSED:
            TimeAttackMenu__SetState(TimeAttackMenu__Main_OpenMenu, TEXT_ANI_TITLE);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #0
	beq _0216D4F0
	cmp r0, #2
	beq _0216D4F8
	cmp r0, #4
	beq _0216D500
	pop {r3, pc}
_0216D4F0:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	pop {r3, pc}
_0216D4F8:
	mov r0, #0
	bl PlaySysMenuNavSfx
	pop {r3, pc}
_0216D500:
	ldr r0, =TimeAttackMenu__Main_OpenMenu
	mov r1, #0
	bl TimeAttackMenu__SetState
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Gives the mission up.
NONMATCH_FUNC void TimeAttackMenu__ButtonCallback_EndMission(MenuButtonEvent event, MenuButton *button, void *arg)
{
#ifdef NON_MATCHING
    switch (event)
    {
        case MENUBUTTON_EVENT_SELECTED:
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            break;

        case MENUBUTTON_EVENT_CHOSEN:
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
            break;

        case MENUBUTTON_EVENT_CLOSED:
            TimeAttackMenu__Leave(NEXT_EVENT_BACK);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #0
	beq _0216D524
	cmp r0, #2
	beq _0216D52C
	cmp r0, #4
	beq _0216D534
	pop {r3, pc}
_0216D524:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	pop {r3, pc}
_0216D52C:
	mov r0, #0
	bl PlaySysMenuNavSfx
	pop {r3, pc}
_0216D534:
	mov r0, #0
	bl TimeAttackMenu__Leave
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The back button closes the list as the back key does.
NONMATCH_FUNC void TimeAttackMenu__BackCallback_CancelList(void *context)
{
#ifdef NON_MATCHING
    MenuButtonList *list = (MenuButtonList *)context;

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
// The title arrived: its task goes on with the function in 'arg'.
NONMATCH_FUNC void TimeAttackMenuHeader__TweenCallback(TweenTaskEvent event, TweenTask *tween, void *arg)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (event == TWEENTASK_EVENT_DESTROYED)
        SetTaskMainEvent(work->header.task, (TaskMain)arg);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =TimeAttackMenu__Singleton
	mov r4, r2
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x3f
	lsl r1, r1, #4
	cmp r5, #4
	bne _0216D56E
	ldr r0, [r0, r1]
	mov r1, r4
	bl SetTaskMainEvent
_0216D56E:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The message that goes with the choice of the character.
NONMATCH_FUNC void TimeAttackMenu__CharacterSelectCallback(CharacterSelectMenuEvent event, s32 unused, void *context)
{
#ifdef NON_MATCHING
    switch (event)
    {
        case CHARACTERSELECTMENU_EVENT_DECIDED:
        case CHARACTERSELECTMENU_EVENT_CANCELLED:
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            break;

        case CHARACTERSELECTMENU_EVENT_OPENED:
            TimeAttackMenu__SetMessage(MESSAGE_CHARACTER_SELECT);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #0
	beq _0216D584
	cmp r0, #1
	beq _0216D584
	cmp r0, #2
	beq _0216D58C
	pop {r3, pc}
_0216D584:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	pop {r3, pc}
_0216D58C:
	mov r0, #6
	bl TimeAttackMenu__SetMessage
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The choice of the stage has no message.
NONMATCH_FUNC void TimeAttackMenu__StageSelectCallback(StageSelectMenuEvent event, s32 unused, void *context)
{
#ifdef NON_MATCHING
    // Nothing to do
#else
    // clang-format off
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Whether there is another character than Sonic.
NONMATCH_FUNC BOOL TimeAttackMenu__CanChooseCharacter(void)
{
#ifdef NON_MATCHING
    return SaveGame__BlazeUnlocked();
#else
    // clang-format off
	ldr r3, =SaveGame__BlazeUnlocked
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Leaves for the event before this one.
NONMATCH_FUNC void TimeAttackMenu__Main_LeaveBack(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu__Leave(NEXT_EVENT_BACK);
#else
    // clang-format off
	ldr r3, =TimeAttackMenu__Leave
	mov r0, #0
	bx r3
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The first of the tasks after TimeAttackMenu__SetState: starts the wait.
NONMATCH_FUNC void TimeAttackMenu__Main_SetState(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    work->timer = STATE_DELAY;
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_AwaitState);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x000014F4
	mov r2, #4
	str r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_AwaitState
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits, and goes to the state.
NONMATCH_FUNC void TimeAttackMenu__Main_AwaitState(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    work->timer--;
    if (work->timer < 0)
        SetCurrentTaskMainEvent(work->nextState);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x000014F4
	ldr r2, [r0, r1]
	sub r2, r2, #1
	str r2, [r0, r1]
	ldr r2, [r0, r1]
	cmp r2, #0
	bge _0216D5F4
	add r1, r1, #4
	ldr r0, [r0, r1]
	bl SetCurrentTaskMainEvent
_0216D5F4:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the list to close, and takes the title out.
NONMATCH_FUNC void TimeAttackMenu__Main_AwaitList(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    work->timer--;
    if (work->timer >= 0)
        return;

    TimeAttackMenuHeader__SetTitle(TITLE_NONE);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_AwaitTitle);

    if ((work->listFlags & LIST_FLAG_FADE) != 0)
        CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FADE_SPEED);
    else if ((work->listFlags & LIST_FLAG_FADE_REVERSE) != 0)
        CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS, FADE_SPEED);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =0x000014F4
	ldr r1, [r4, r0]
	sub r1, r1, #1
	str r1, [r4, r0]
	ldr r0, [r4, r0]
	cmp r0, #0
	bge _0216D64C
	ldr r0, =0x0000FFFF
	bl TimeAttackMenuHeader__SetTitle
	ldr r0, =TimeAttackMenu__Main_AwaitTitle
	bl SetCurrentTaskMainEvent
	mov r0, #0x15
	lsl r0, r0, #8
	ldr r2, [r4, r0]
	mov r0, #1
	tst r0, r2
	beq _0216D63C
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
	pop {r4, pc}
_0216D63C:
	mov r1, #2
	mov r0, r2
	tst r0, r1
	beq _0216D64C
	mov r0, #5
	lsl r1, r1, #0xb
	bl CreateDrawFadeTask
_0216D64C:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the title to be out, and goes to the state.
NONMATCH_FUNC void TimeAttackMenu__Main_AwaitTitle(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (!TimeAttackMenuHeader__IsTitleVisible())
        SetCurrentTaskMainEvent(work->nextState);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl TimeAttackMenuHeader__IsTitleVisible
	cmp r0, #0
	bne _0216D67C
	ldr r0, =0x000014F8
	ldr r0, [r4, r0]
	bl SetCurrentTaskMainEvent
_0216D67C:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Opens the menu itself: to play, the records, the leaderboards and the settings of the connection.
NONMATCH_FUNC void TimeAttackMenu__Main_OpenMenu(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work         = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    TimeAttackMenuHeader *header = &work->header;

    TimeAttackMenuHeader__SetTitle(TEXT_ANI_TITLE);

    MenuButtonList__RemoveButtons(&header->list);
    MenuButtonList__SetArea(&header->list, LIST_X, LIST_TOP, LIST_X, LIST_BOTTOM);
    header->list.sprites[MENUBUTTONLIST_SPRITE_SHADOW].animator.flags &= ~ANIMATOR_FLAG_DISABLE_PALETTES;

    AddButton(work, TEXT_ANI_BUTTON_PLAY, PALETTE_ROW_4, TimeAttackMenu__ButtonCallback_Play);
    AddButton(work, TEXT_ANI_BUTTON_RECORDS, PALETTE_ROW_5, TimeAttackMenu__ButtonCallback_Records);
    AddButton(work, TEXT_ANI_BUTTON_LEADERBOARDS, PALETTE_ROW_6, TimeAttackMenu__ButtonCallback_Leaderboards);

    u16 id = AddButton(work, TEXT_ANI_BUTTON_SETTINGS, PALETTE_ROW_7, TimeAttackMenu__ButtonCallback_WifiSettings);
    MenuButtonList__SetButtonMovingSprite(&header->list, id, work->sprWifiIcon, 0, PALETTE_ROW_3, WIFI_ICON_X, WIFI_ICON_Y);
    MenuButtonList__SetButtonStillSprite(&header->list, id, work->sprCommon, ANI_WIFI_ICON_SHADOW, PALETTE_ROW_10, WIFI_ICON_X, WIFI_ICON_Y);

    MenuButtonList__Open(&header->list, MENUBUTTONLIST_FLAG_NONE, 0, TimeAttackMenu__ListCallback_Main, GetCurrentTask());
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_List);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #0x20
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0xfe
	lsl r0, r0, #2
	add r5, r4, r0
	mov r0, #0
	bl TimeAttackMenuHeader__SetTitle
	mov r0, r5
	bl MenuButtonList__RemoveButtons
	mov r0, #0x8c
	mov r1, #0x30
	str r0, [sp]
	mov r0, r5
	mov r2, #0x38
	mov r3, r1
	bl MenuButtonList__SetArea
	ldr r1, =0x0000094C
	mov r0, #0x10
	ldr r2, [r5, r1]
	mov r3, #4
	bic r2, r0
	str r2, [r5, r1]
	mov r0, #6
	str r0, [sp]
	str r3, [sp, #4]
	sub r0, r3, #5
	str r0, [sp, #8]
	mov r1, #0
	str r1, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =TimeAttackMenu__ButtonCallback_Play
	mov r2, #5
	str r0, [sp, #0x18]
	str r1, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	mov r0, r5
	bl MenuButtonList__AddButton
	mov r0, #0xc
	str r0, [sp]
	mov r0, #5
	str r0, [sp, #4]
	sub r0, r0, #6
	str r0, [sp, #8]
	mov r1, #0
	str r1, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =TimeAttackMenu__ButtonCallback_Records
	mov r2, #0xb
	str r0, [sp, #0x18]
	str r1, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	mov r0, r5
	mov r3, #0xa
	bl MenuButtonList__AddButton
	mov r0, #9
	str r0, [sp]
	mov r0, #6
	str r0, [sp, #4]
	sub r0, r0, #7
	str r0, [sp, #8]
	mov r1, #0
	str r1, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =TimeAttackMenu__ButtonCallback_Leaderboards
	mov r2, #8
	str r0, [sp, #0x18]
	str r1, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	mov r0, r5
	mov r3, #7
	bl MenuButtonList__AddButton
	mov r0, #0xf
	str r0, [sp]
	mov r0, #7
	str r0, [sp, #4]
	sub r0, #8
	str r0, [sp, #8]
	mov r1, #0
	str r1, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =TimeAttackMenu__ButtonCallback_WifiSettings
	mov r2, #0xe
	str r0, [sp, #0x18]
	str r1, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	mov r0, r5
	mov r3, #0xd
	bl MenuButtonList__AddButton
	mov r6, r0
	mov r0, #3
	str r0, [sp]
	mov r0, #0xaa
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r2, [r4, #0x20]
	mov r0, r5
	mov r1, r6
	mov r3, #0
	bl MenuButtonList__SetButtonMovingSprite
	mov r0, #0xa
	str r0, [sp]
	mov r0, #0xaa
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	ldr r2, [r4, #0x18]
	mov r0, r5
	mov r1, r6
	mov r3, #1
	bl MenuButtonList__SetButtonStillSprite
	bl GetCurrentTask
	mov r1, #0
	str r0, [sp]
	ldr r3, =TimeAttackMenu__ListCallback_Main
	mov r0, r5
	mov r2, r1
	bl MenuButtonList__Open
	ldr r0, =TimeAttackMenu__Main_List
	bl SetCurrentTaskMainEvent
	add sp, #0x20
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player is in a list: its callbacks say what follows.
NONMATCH_FUNC void TimeAttackMenu__Main_List(void)
{
#ifdef NON_MATCHING
    TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
#else
    // clang-format off
	ldr r0, =TimeAttackMenu__Singleton
	ldr r3, =GetTaskWork_
	ldr r0, [r0, #0]
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Ends the menu once the screen is out.
NONMATCH_FUNC void TimeAttackMenu__Main_End(void)
{
#ifdef NON_MATCHING
    if (!IsDrawFadeTaskFinished())
        return;

    DestroyDrawFadeTask();
    TimeAttackMenu__Destroy(TimeAttackMenu__Singleton);
    NextSysEvent();
    DestroyCurrentTask();
#else
    // clang-format off
	push {r3, lr}
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _0216D806
	bl DestroyDrawFadeTask
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl TimeAttackMenu__Destroy
	bl NextSysEvent
	bl DestroyCurrentTask
_0216D806:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Connects: 'nextState' follows, or 'cancelState' if the player says no. Chooses what to ask first.
NONMATCH_FUNC void TimeAttackMenu__Main_StartConnection(void)
{
#ifdef NON_MATCHING
    if (!VSRoomManager__InitNetwork())
    {
        TimeAttackMenu__SetMessage(MESSAGE_NETWORK_UNAVAILABLE);
        OpenConfirmButtons(CONFIRMBUTTONS_TYPE_OK);
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_NetworkUnavailable);
        return;
    }

    if (!VSRoomManager__CheckHasProfile())
    {
        TimeAttackMenu__SetMessage(MESSAGE_ASK_FIRST_CONNECTION);
        OpenConfirmButtons(CONFIRMBUTTONS_TYPE_YES_NO);
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_ConfirmFirstConnection);
        return;
    }

    if (!VSRoomManager__CheckValidConsole())
    {
        TimeAttackMenu__SetMessage(MESSAGE_OTHER_CONSOLE);
        OpenConfirmButtons(CONFIRMBUTTONS_TYPE_OK);
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_OtherConsole);
        return;
    }

    SetCurrentTaskMainEvent(TimeAttackMenu__Main_AskConnection);
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	bl VSRoomManager__InitNetwork
	cmp r0, #0
	beq _0216D88A
	bl VSRoomManager__CheckHasProfile
	cmp r0, #0
	bne _0216D850
	mov r0, #0x11
	bl TimeAttackMenu__SetMessage
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #1
	str r2, [sp]
	mov r1, #0
	mov r3, #4
	str r1, [sp, #4]
	bl ConfirmButtons__Open
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #0x66
	mov r1, #0x23
	lsl r2, r2, #6
	lsl r1, r1, #4
	strh r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_ConfirmFirstConnection
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_0216D850:
	bl VSRoomManager__CheckValidConsole
	cmp r0, #0
	bne _0216D8BC
	mov r0, #0x13
	bl TimeAttackMenu__SetMessage
	bl TimeAttackMenu__GetConfirmButtons
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #4
	bl ConfirmButtons__Open
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #0x66
	mov r1, #0x23
	lsl r2, r2, #6
	lsl r1, r1, #4
	strh r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_OtherConsole
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_0216D88A:
	mov r0, #0xf
	bl TimeAttackMenu__SetMessage
	bl TimeAttackMenu__GetConfirmButtons
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #4
	bl ConfirmButtons__Open
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #0x66
	mov r1, #0x23
	lsl r2, r2, #6
	lsl r1, r1, #4
	strh r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_NetworkUnavailable
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_0216D8BC:
	ldr r0, =TimeAttackMenu__Main_AskConnection
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Asks whether to connect.
NONMATCH_FUNC void TimeAttackMenu__Main_AskConnection(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu__SetMessage(MESSAGE_ASK_CONNECTION);
    OpenConfirmButtons(CONFIRMBUTTONS_TYPE_YES_NO);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_ConfirmConnection);
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	mov r0, #0x10
	bl TimeAttackMenu__SetMessage
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #1
	str r2, [sp]
	mov r1, #0
	mov r3, #4
	str r1, [sp, #4]
	bl ConfirmButtons__Open
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #0x66
	mov r1, #0x23
	lsl r2, r2, #6
	lsl r1, r1, #4
	strh r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_ConfirmConnection
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The answer to MESSAGE_ASK_CONNECTION.
NONMATCH_FUNC void TimeAttackMenu__Main_ConfirmConnection(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (!ProcessConfirmButtons())
        return;

    switch (ConfirmButtons__GetSelection(TimeAttackMenu__GetConfirmButtons()))
    {
        case CONFIRMBUTTONS_SELECTION_YES:
            PrepareConnection();
            Connect(work, FALSE);
            break;

        case CONFIRMBUTTONS_SELECTION_NO:
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            SetCurrentTaskMainEvent(TimeAttackMenu__Main_CancelConnection);
            break;
    }
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0xc
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__Process
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216D98E
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__GetSelection
	cmp r0, #0
	beq _0216D946
	cmp r0, #1
	beq _0216D982
	add sp, #0xc
	pop {r3, r4, pc}
_0216D946:
	mov r0, #1
	bl RenderCore_DisableSoftReset
	mov r0, #1
	bl RenderCore_SetNextFoldMode
	mov r1, #0
	str r1, [sp]
	mov r0, #0xf0
	str r0, [sp, #4]
	mov r0, #0xb0
	str r0, [sp, #8]
	mov r0, #1
	mov r2, #0xe
	mov r3, r1
	bl CreateConnectionStatusIcon
	bl VSRoomManager__Func_2061654
	mov r0, #0x16
	bl TimeAttackMenu__SetMessage
	ldr r0, =0x0000150C
	mov r1, #0
	str r1, [r4, r0]
	ldr r0, =TimeAttackMenu__Main_Connect
	bl SetCurrentTaskMainEvent
	add sp, #0xc
	pop {r3, r4, pc}
_0216D982:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_CancelConnection
	bl SetCurrentTaskMainEvent
_0216D98E:
	add sp, #0xc
	pop {r3, r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the connection.
NONMATCH_FUNC void TimeAttackMenu__Main_Connect(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            SetCurrentTaskMainEvent(TimeAttackMenu__Main_FadeToNetworkError);
            break;

        case VSROOMMANAGER_STATUS_17:
            if (!VSRoomManager__Func_2061918())
            {
                TimeAttackMenu__SetMessage(MESSAGE_CONNECTION_REFUSED);
                OpenConfirmButtons(CONFIRMBUTTONS_TYPE_OK);
                SetCurrentTaskMainEvent(TimeAttackMenu__Main_ConnectionRefused);
                break;
            }

            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            if (work->profileChanged)
                SetCurrentTaskMainEvent(TimeAttackMenu__Main_SaveProfile);
            else
                SetCurrentTaskMainEvent(work->nextState);
            break;

        case VSROOMMANAGER_STATUS_25:
            SetCurrentTaskMainEvent(TimeAttackMenu__Main_FadeToCorruptSave);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	sub sp, #8
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0x11
	bgt _0216D9D8
	cmp r0, #0xf
	blt _0216D9D0
	beq _0216DA4E
	cmp r0, #0x10
	beq _0216DA4E
	cmp r0, #0x11
	beq _0216D9E0
	add sp, #8
	pop {r4, pc}
_0216D9D0:
	cmp r0, #0
	beq _0216DA3E
	add sp, #8
	pop {r4, pc}
_0216D9D8:
	cmp r0, #0x19
	beq _0216DA48
	add sp, #8
	pop {r4, pc}
_0216D9E0:
	bl VSRoomManager__Func_2061918
	cmp r0, #0
	beq _0216DA0C
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =0x0000150C
	ldr r1, [r4, r0]
	cmp r1, #0
	beq _0216DA00
	ldr r0, =TimeAttackMenu__Main_SaveProfile
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r4, pc}
_0216DA00:
	sub r0, #0x14
	ldr r0, [r4, r0]
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r4, pc}
_0216DA0C:
	mov r0, #0x17
	bl TimeAttackMenu__SetMessage
	bl TimeAttackMenu__GetConfirmButtons
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #4
	bl ConfirmButtons__Open
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #0x66
	mov r1, #0x23
	lsl r2, r2, #6
	lsl r1, r1, #4
	strh r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_ConnectionRefused
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r4, pc}
_0216DA3E:
	ldr r0, =TimeAttackMenu__Main_FadeToNetworkError
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r4, pc}
_0216DA48:
	ldr r0, =TimeAttackMenu__Main_FadeToCorruptSave
	bl SetCurrentTaskMainEvent
_0216DA4E:
	add sp, #8
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player read MESSAGE_CONNECTION_REFUSED: the connection ends.
NONMATCH_FUNC void TimeAttackMenu__Main_ConnectionRefused(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (!ProcessConfirmButtons())
        return;

    if (ConfirmButtons__GetSelection(TimeAttackMenu__GetConfirmButtons()) == CONFIRMBUTTONS_SELECTION_OK)
    {
        TimeAttackMenu__SetMessage(MESSAGE_NONE);
        work->nextState = work->cancelState;
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_StartDisconnection);
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__Process
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216DAB0
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _0216DAB0
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =0x000014FC
	ldr r1, [r4, r0]
	sub r0, r0, #4
	str r1, [r4, r0]
	ldr r0, =TimeAttackMenu__Main_StartDisconnection
	bl SetCurrentTaskMainEvent
_0216DAB0:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The answer to MESSAGE_ASK_FIRST_CONNECTION: the profile it makes will be saved.
NONMATCH_FUNC void TimeAttackMenu__Main_ConfirmFirstConnection(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (!ProcessConfirmButtons())
        return;

    switch (ConfirmButtons__GetSelection(TimeAttackMenu__GetConfirmButtons()))
    {
        case CONFIRMBUTTONS_SELECTION_YES:
            PrepareConnection();
            Connect(work, TRUE);
            break;

        case CONFIRMBUTTONS_SELECTION_NO:
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            SetCurrentTaskMainEvent(TimeAttackMenu__Main_CancelConnection);
            break;
    }
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0xc
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__Process
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216DB42
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__GetSelection
	cmp r0, #0
	beq _0216DAFA
	cmp r0, #1
	beq _0216DB36
	add sp, #0xc
	pop {r3, r4, pc}
_0216DAFA:
	mov r0, #1
	bl RenderCore_DisableSoftReset
	mov r0, #1
	bl RenderCore_SetNextFoldMode
	mov r1, #0
	str r1, [sp]
	mov r0, #0xf0
	str r0, [sp, #4]
	mov r0, #0xb0
	str r0, [sp, #8]
	mov r0, #1
	mov r2, #0xe
	mov r3, r1
	bl CreateConnectionStatusIcon
	bl VSRoomManager__Func_2061654
	mov r0, #0x16
	bl TimeAttackMenu__SetMessage
	ldr r0, =0x0000150C
	mov r1, #1
	str r1, [r4, r0]
	ldr r0, =TimeAttackMenu__Main_Connect
	bl SetCurrentTaskMainEvent
	add sp, #0xc
	pop {r3, r4, pc}
_0216DB36:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_CancelConnection
	bl SetCurrentTaskMainEvent
_0216DB42:
	add sp, #0xc
	pop {r3, r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player read MESSAGE_OTHER_CONSOLE: asks whether to make a new profile.
NONMATCH_FUNC void TimeAttackMenu__Main_OtherConsole(void)
{
#ifdef NON_MATCHING
    if (!ProcessConfirmButtons())
        return;

    if (ConfirmButtons__GetSelection(TimeAttackMenu__GetConfirmButtons()) == CONFIRMBUTTONS_SELECTION_OK)
    {
        TimeAttackMenu__SetMessage(MESSAGE_ASK_NEW_PROFILE);
        OpenConfirmButtons(CONFIRMBUTTONS_TYPE_YES_NO);
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_ConfirmNewProfile);
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__Process
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216DBAC
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _0216DBAC
	mov r0, #0x14
	bl TimeAttackMenu__SetMessage
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #1
	str r2, [sp]
	mov r1, #0
	mov r3, #4
	str r1, [sp, #4]
	bl ConfirmButtons__Open
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #0x66
	mov r1, #0x23
	lsl r2, r2, #6
	lsl r1, r1, #4
	strh r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_ConfirmNewProfile
	bl SetCurrentTaskMainEvent
_0216DBAC:
	add sp, #8
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player read MESSAGE_NETWORK_UNAVAILABLE: it goes on all the same.
NONMATCH_FUNC void TimeAttackMenu__Main_NetworkUnavailable(void)
{
#ifdef NON_MATCHING
    if (!ProcessConfirmButtons())
        return;

    if (ConfirmButtons__GetSelection(TimeAttackMenu__GetConfirmButtons()) == CONFIRMBUTTONS_SELECTION_OK)
    {
        TimeAttackMenu__SetMessage(MESSAGE_NONE);
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_AskConnection);
    }
#else
    // clang-format off
	push {r3, lr}
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__Process
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216DBE2
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _0216DBE2
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_AskConnection
	bl SetCurrentTaskMainEvent
_0216DBE2:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The answer to MESSAGE_ASK_NEW_PROFILE.
NONMATCH_FUNC void TimeAttackMenu__Main_ConfirmNewProfile(void)
{
#ifdef NON_MATCHING
    if (!ProcessConfirmButtons())
        return;

    switch (ConfirmButtons__GetSelection(TimeAttackMenu__GetConfirmButtons()))
    {
        case CONFIRMBUTTONS_SELECTION_YES:
            TimeAttackMenu__SetMessage(MESSAGE_WARN_NEW_PROFILE);
            OpenConfirmButtons(CONFIRMBUTTONS_TYPE_OK);
            SetCurrentTaskMainEvent(TimeAttackMenu__Main_WarnNewProfile);
            break;

        case CONFIRMBUTTONS_SELECTION_NO:
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            SetCurrentTaskMainEvent(TimeAttackMenu__Main_CancelConnection);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__Process
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216DC56
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__GetSelection
	cmp r0, #0
	beq _0216DC18
	cmp r0, #1
	beq _0216DC4A
	add sp, #8
	pop {r3, pc}
_0216DC18:
	mov r0, #0x1b
	bl TimeAttackMenu__SetMessage
	bl TimeAttackMenu__GetConfirmButtons
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #4
	bl ConfirmButtons__Open
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #0x66
	mov r1, #0x23
	lsl r2, r2, #6
	lsl r1, r1, #4
	strh r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_WarnNewProfile
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_0216DC4A:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_CancelConnection
	bl SetCurrentTaskMainEvent
_0216DC56:
	add sp, #8
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player read MESSAGE_WARN_NEW_PROFILE: asks once more.
NONMATCH_FUNC void TimeAttackMenu__Main_WarnNewProfile(void)
{
#ifdef NON_MATCHING
    TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (!ProcessConfirmButtons())
        return;

    if (ConfirmButtons__GetSelection(TimeAttackMenu__GetConfirmButtons()) == CONFIRMBUTTONS_SELECTION_OK)
    {
        TimeAttackMenu__SetMessage(MESSAGE_ASK_NEW_PROFILE_AGAIN);
        OpenConfirmButtons(CONFIRMBUTTONS_TYPE_YES_NO);
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_ConfirmNewProfileAgain);
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__Process
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216DCC0
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _0216DCC0
	mov r0, #0x15
	bl TimeAttackMenu__SetMessage
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #1
	str r2, [sp]
	mov r1, #0
	mov r3, #4
	str r1, [sp, #4]
	bl ConfirmButtons__Open
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #0x66
	mov r1, #0x23
	lsl r2, r2, #6
	lsl r1, r1, #4
	strh r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_ConfirmNewProfileAgain
	bl SetCurrentTaskMainEvent
_0216DCC0:
	add sp, #8
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The answer to MESSAGE_ASK_NEW_PROFILE_AGAIN: deletes the other console's profile, and connects.
NONMATCH_FUNC void TimeAttackMenu__Main_ConfirmNewProfileAgain(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (!ProcessConfirmButtons())
        return;

    switch (ConfirmButtons__GetSelection(TimeAttackMenu__GetConfirmButtons()))
    {
        case CONFIRMBUTTONS_SELECTION_YES:
            PrepareConnection();
            SaveGame__DeleteOnlineProfile_KeepFriends(&saveGame);
            Connect(work, TRUE);
            break;

        case CONFIRMBUTTONS_SELECTION_NO:
            TimeAttackMenu__SetMessage(MESSAGE_OTHER_CONSOLE);
            OpenConfirmButtons(CONFIRMBUTTONS_TYPE_OK);
            SetCurrentTaskMainEvent(TimeAttackMenu__Main_OtherConsole);
            break;
    }
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0xc
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__Process
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216DD72
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__GetSelection
	cmp r0, #0
	beq _0216DD02
	cmp r0, #1
	beq _0216DD44
	add sp, #0xc
	pop {r3, r4, pc}
_0216DD02:
	mov r0, #1
	bl RenderCore_DisableSoftReset
	mov r0, #1
	bl RenderCore_SetNextFoldMode
	mov r1, #0
	str r1, [sp]
	mov r0, #0xf0
	str r0, [sp, #4]
	mov r0, #0xb0
	str r0, [sp, #8]
	mov r0, #1
	mov r2, #0xe
	mov r3, r1
	bl CreateConnectionStatusIcon
	ldr r0, =saveGame
	bl SaveGame__DeleteOnlineProfile_KeepFriends
	bl VSRoomManager__Func_2061654
	mov r0, #0x16
	bl TimeAttackMenu__SetMessage
	ldr r0, =0x0000150C
	mov r1, #1
	str r1, [r4, r0]
	ldr r0, =TimeAttackMenu__Main_Connect
	bl SetCurrentTaskMainEvent
	add sp, #0xc
	pop {r3, r4, pc}
_0216DD44:
	mov r0, #0x13
	bl TimeAttackMenu__SetMessage
	bl TimeAttackMenu__GetConfirmButtons
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #4
	bl ConfirmButtons__Open
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #0x66
	mov r1, #0x23
	lsl r2, r2, #6
	lsl r1, r1, #4
	strh r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_OtherConsole
	bl SetCurrentTaskMainEvent
_0216DD72:
	add sp, #0xc
	pop {r3, r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Saves the new profile.
NONMATCH_FUNC void TimeAttackMenu__Main_SaveProfile(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu__SetMessage(MESSAGE_PROFILE_SAVED);

    if (TrySaveGameData(SAVE_TYPE_PROFILE_2))
    {
        OpenConfirmButtons(CONFIRMBUTTONS_TYPE_OK);
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_ProfileSaved);
    }
    else
    {
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_ProfileNotSaved);
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	mov r0, #0x12
	bl TimeAttackMenu__SetMessage
	mov r0, #0xa
	bl TrySaveGameData
	cmp r0, #0
	beq _0216DDCC
	bl TimeAttackMenu__GetConfirmButtons
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #4
	bl ConfirmButtons__Open
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #0x66
	mov r1, #0x23
	lsl r2, r2, #6
	lsl r1, r1, #4
	strh r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_ProfileSaved
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_0216DDCC:
	ldr r0, =TimeAttackMenu__Main_ProfileNotSaved
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player read MESSAGE_PROFILE_SAVED.
NONMATCH_FUNC void TimeAttackMenu__Main_ProfileSaved(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (!ProcessConfirmButtons())
        return;

    if (ConfirmButtons__GetSelection(TimeAttackMenu__GetConfirmButtons()) == CONFIRMBUTTONS_SELECTION_OK)
        SetCurrentTaskMainEvent(work->nextState);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__Process
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216DE14
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _0216DE14
	ldr r0, =0x000014F8
	ldr r0, [r4, r0]
	bl SetCurrentTaskMainEvent
_0216DE14:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player doesn't connect.
NONMATCH_FUNC void TimeAttackMenu__Main_CancelConnection(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (!TimeAttackMenu__IsMessageOpen())
        SetCurrentTaskMainEvent(work->cancelState);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl TimeAttackMenu__IsMessageOpen
	cmp r0, #0
	bne _0216DE3C
	ldr r0, =0x000014FC
	ldr r0, [r4, r0]
	bl SetCurrentTaskMainEvent
_0216DE3C:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The profile couldn't be saved: the connection ends.
NONMATCH_FUNC void TimeAttackMenu__Main_ProfileNotSaved(void)
{
#ifdef NON_MATCHING
    VSRoomManager__Func_206150C();
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_ProfileNotSavedDisconnect);
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__Func_206150C
	ldr r0, =TimeAttackMenu__Main_ProfileNotSavedDisconnect
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the connection to end, and says that the save data can't be used.
NONMATCH_FUNC void TimeAttackMenu__Main_ProfileNotSavedDisconnect(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
        case VSROOMMANAGER_STATUS_22:
        case VSROOMMANAGER_STATUS_25:
            MenuBackground__SetMoveInVBlank(&work->background, FALSE);
            FinishConnection();
            SetCurrentTaskMainEvent(TimeAttackMenu__Main_FadeToCorruptSave);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bgt _0216DE74
	beq _0216DE86
	pop {r4, pc}
_0216DE74:
	cmp r0, #0x19
	bgt _0216DEA6
	cmp r0, #0x15
	blt _0216DEA6
	beq _0216DEA6
	cmp r0, #0x16
	beq _0216DE86
	cmp r0, #0x19
	bne _0216DEA6
_0216DE86:
	add r4, #0x30
	mov r0, r4
	mov r1, #0
	bl MenuBackground__SetMoveInVBlank
	mov r0, #0
	bl RenderCore_DisableSoftReset
	mov r0, #0
	bl RenderCore_SetNextFoldMode
	bl DestroyConnectionStatusIcon
	ldr r0, =TimeAttackMenu__Main_FadeToCorruptSave
	bl SetCurrentTaskMainEvent
_0216DEA6:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Ends the connection; 'nextState' follows.
NONMATCH_FUNC void TimeAttackMenu__Main_StartDisconnection(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu__SetMessage(MESSAGE_DISCONNECTING);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_Disconnect);
#else
    // clang-format off
	push {r3, lr}
	mov r0, #0x19
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_Disconnect
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Ends it once the message is on the screen: ending it stops the game for a while.
NONMATCH_FUNC void TimeAttackMenu__Main_Disconnect(void)
{
#ifdef NON_MATCHING
    if (!TimeAttackMenu__IsMessageComplete())
        return;

    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    MenuBackground__SetMoveInVBlank(&work->background, TRUE);

    s32 status = VSRoomManager__GetStatus();
    if (status == VSROOMMANAGER_STATUS_0 || status == VSROOMMANAGER_STATUS_25)
    {
        DestroyVSRoomManager();
        VSRoomManager__Func_2061C58();
        CreateVSRoomManager();
    }
    else
    {
        VSRoomManager__Func_206150C();
    }

    SetCurrentTaskMainEvent(TimeAttackMenu__Main_AwaitDisconnection);
#else
    // clang-format off
	push {r3, lr}
	bl TimeAttackMenu__IsMessageComplete
	cmp r0, #0
	beq _0216DF02
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	add r0, #0x30
	mov r1, #1
	bl MenuBackground__SetMoveInVBlank
	bl VSRoomManager__GetStatus
	cmp r0, #0
	beq _0216DEEA
	cmp r0, #0x19
	bne _0216DEF8
_0216DEEA:
	bl DestroyVSRoomManager
	bl VSRoomManager__Func_2061C58
	bl CreateVSRoomManager
	b _0216DEFC
_0216DEF8:
	bl VSRoomManager__Func_206150C
_0216DEFC:
	ldr r0, =TimeAttackMenu__Main_AwaitDisconnection
	bl SetCurrentTaskMainEvent
_0216DF02:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the end, and saves the profile and the friends.
NONMATCH_FUNC void TimeAttackMenu__Main_AwaitDisconnection(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    switch (VSRoomManager__GetStatus())
    {
        case VSROOMMANAGER_STATUS_0:
            MenuBackground__SetMoveInVBlank(&work->background, FALSE);
            SetCurrentTaskMainEvent(TimeAttackMenu__Main_FadeToNetworkError);
            break;

        case VSROOMMANAGER_STATUS_25:
            MenuBackground__SetMoveInVBlank(&work->background, FALSE);
            SetCurrentTaskMainEvent(TimeAttackMenu__Main_FadeToCorruptSave);
            break;

        case VSROOMMANAGER_STATUS_22:
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            MenuBackground__SetMoveInVBlank(&work->background, FALSE);
            FinishConnection();
            SaveGame__RefreshFriendList();

            if (TrySaveGameData(SAVE_TYPE_PROFILE_3))
            {
                TimeAttackMenu__SetMessage(MESSAGE_DISCONNECTED);
                OpenConfirmButtons(CONFIRMBUTTONS_TYPE_OK);
                SetCurrentTaskMainEvent(TimeAttackMenu__Main_Disconnected);
            }
            else
            {
                SetCurrentTaskMainEvent(TimeAttackMenu__Main_FadeToCorruptSave);
            }
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	sub sp, #8
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bgt _0216DF28
	beq _0216DF3E
	add sp, #8
	pop {r4, pc}
_0216DF28:
	cmp r0, #0x19
	bgt _0216DFCC
	cmp r0, #0x15
	blt _0216DFCC
	beq _0216DFCC
	cmp r0, #0x16
	beq _0216DF66
	cmp r0, #0x19
	beq _0216DF52
	add sp, #8
	pop {r4, pc}
_0216DF3E:
	add r4, #0x30
	mov r0, r4
	mov r1, #0
	bl MenuBackground__SetMoveInVBlank
	ldr r0, =TimeAttackMenu__Main_FadeToNetworkError
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r4, pc}
_0216DF52:
	add r4, #0x30
	mov r0, r4
	mov r1, #0
	bl MenuBackground__SetMoveInVBlank
	ldr r0, =TimeAttackMenu__Main_FadeToCorruptSave
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r4, pc}
_0216DF66:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	add r4, #0x30
	mov r0, r4
	mov r1, #0
	bl MenuBackground__SetMoveInVBlank
	mov r0, #0
	bl RenderCore_DisableSoftReset
	mov r0, #0
	bl RenderCore_SetNextFoldMode
	bl DestroyConnectionStatusIcon
	bl SaveGame__RefreshFriendList
	mov r0, #0xb
	bl TrySaveGameData
	cmp r0, #0
	beq _0216DFC6
	mov r0, #0x1a
	bl TimeAttackMenu__SetMessage
	bl TimeAttackMenu__GetConfirmButtons
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #4
	bl ConfirmButtons__Open
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #0x66
	mov r1, #0x23
	lsl r2, r2, #6
	lsl r1, r1, #4
	strh r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_Disconnected
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r4, pc}
_0216DFC6:
	ldr r0, =TimeAttackMenu__Main_FadeToCorruptSave
	bl SetCurrentTaskMainEvent
_0216DFCC:
	add sp, #8
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player read MESSAGE_DISCONNECTED.
NONMATCH_FUNC void TimeAttackMenu__Main_Disconnected(void)
{
#ifdef NON_MATCHING
    if (!ProcessConfirmButtons())
        return;

    if (ConfirmButtons__GetSelection(TimeAttackMenu__GetConfirmButtons()) == CONFIRMBUTTONS_SELECTION_OK)
    {
        TimeAttackMenu__SetMessage(MESSAGE_NONE);
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_EndDisconnection);
    }
#else
    // clang-format off
	push {r3, lr}
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__Process
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216E012
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _0216E012
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_EndDisconnection
	bl SetCurrentTaskMainEvent
_0216E012:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Goes to 'nextState' once the window closes.
NONMATCH_FUNC void TimeAttackMenu__Main_EndDisconnection(void)
{
#ifdef NON_MATCHING
    if (TimeAttackMenu__IsMessageOpen())
        return;

    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    SetCurrentTaskMainEvent(work->nextState);
#else
    // clang-format off
	push {r3, lr}
	bl TimeAttackMenu__IsMessageOpen
	cmp r0, #0
	bne _0216E036
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x000014F8
	ldr r0, [r0, r1]
	bl SetCurrentTaskMainEvent
_0216E036:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// To play: the character first, if there is another one than Sonic.
NONMATCH_FUNC void TimeAttackMenu__Main_Play(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    work->startedFromMenu = TRUE;

    if (TimeAttackMenu__CanChooseCharacter())
    {
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_InitCharacterSelect);
    }
    else
    {
        gameState.characterID[0] = CHARACTER_SONIC;
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_InitStageSelect);
    }
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0xe5
	mov r2, #1
	lsl r1, r1, #4
	str r2, [r0, r1]
	bl TimeAttackMenu__CanChooseCharacter
	cmp r0, #0
	beq _0216E062
	ldr r0, =TimeAttackMenu__Main_InitCharacterSelect
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
_0216E062:
	ldr r0, =gameState
	mov r1, #0
	str r1, [r0, #4]
	ldr r0, =TimeAttackMenu__Main_InitStageSelect
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Opens the menu to choose the character. In SYSEVENT_7 it can't be left, and ends the event.
NONMATCH_FUNC void TimeAttackMenu__Main_InitCharacterSelect(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    GXS_SetVisiblePlane(GX_PLANEMASK_BG3);

    if (GetSysEventManager()->currentEventID == SYSEVENT_7)
        CharacterSelectMenu__Create(work->characterSelect, GRAPHICS_ENGINE_B,
                                    CHARACTERSELECTMENU_FLAG_FADE_ENGINE_A_ON_DECIDE | CHARACTERSELECTMENU_FLAG_FADE_ENGINE_B_ON_DECIDE
                                        | CHARACTERSELECTMENU_FLAG_FADE_ENGINE_A_ON_CANCEL | CHARACTERSELECTMENU_FLAG_FADE_ENGINE_B_ON_CANCEL
                                        | CHARACTERSELECTMENU_FLAG_REVERSE_FADE_ON_DECIDE | CHARACTERSELECTMENU_FLAG_REVERSE_FADE_ON_CANCEL | CHARACTERSELECTMENU_FLAG_NO_CANCEL);
    else
        CharacterSelectMenu__Create(work->characterSelect, GRAPHICS_ENGINE_B, CHARACTERSELECTMENU_FLAG_NONE);

    SetCurrentTaskMainEvent(TimeAttackMenu__Main_CharacterSelect);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r2, =0x04001000
	mov r4, r0
	ldr r1, [r2, #0]
	ldr r0, =0xFFFFE0FF
	and r1, r0
	lsr r0, r2, #0xf
	orr r0, r1
	str r0, [r2]
	bl GetSysEventManager
	mov r1, #0xc
	ldrsh r0, [r0, r1]
	cmp r0, #7
	ldr r0, =0x00000E24
	bne _0216E0B4
	ldr r0, [r4, r0]
	mov r1, #1
	mov r2, #0xfe
	bl CharacterSelectMenu__Create
	b _0216E0BE
_0216E0B4:
	ldr r0, [r4, r0]
	mov r1, #1
	mov r2, #0
	bl CharacterSelectMenu__Create
_0216E0BE:
	ldr r0, =TimeAttackMenu__Main_CharacterSelect
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player chooses the character.
NONMATCH_FUNC void TimeAttackMenu__Main_CharacterSelect(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (GetSysEventManager()->currentEventID == SYSEVENT_7)
    {
        if (!CharacterSelectMenu__IsFinished(work->characterSelect))
            return;

        switch (gameState.gameMode)
        {
            case GAMEMODE_MISSION:
                RequestNewSysEventChange(SYSEVENT_LOAD_STAGE);
                TimeAttackMenu__SetBackButtonCallback(NULL, NULL);
                SetCurrentTaskMainEvent(TimeAttackMenu__Main_End);
                break;

            case GAMEMODE_STORY:
                SaveGame__SetProgressType(SAVE_PROGRESSTYPE_ADVANCE_STAGE);
                TimeAttackMenu__Leave(NEXT_EVENT_STAGE);
                break;
        }
    }
    else
    {
        switch (CharacterSelectMenu__GetSelection(work->characterSelect))
        {
            case CHARACTERSELECTMENU_SELECTION_DECIDED:
                SetCurrentTaskMainEvent(TimeAttackMenu__Main_InitStageSelect);
                break;

            case CHARACTERSELECTMENU_SELECTION_CANCELLED:
                if (VSRoomManager__GetStatus() == VSROOMMANAGER_STATUS_12)
                    SetCurrentTaskMainEvent(TimeAttackMenu__Main_StartDisconnection);
                else
                    TimeAttackMenu__SetState(TimeAttackMenu__Main_OpenMenu, TEXT_ANI_TITLE);
                break;
        }
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl GetSysEventManager
	mov r1, #0xc
	ldrsh r0, [r0, r1]
	cmp r0, #7
	ldr r0, =0x00000E24
	bne _0216E130
	ldr r0, [r4, r0]
	bl CharacterSelectMenu__IsFinished
	cmp r0, #0
	beq _0216E160
	ldr r0, =gameState
	ldr r0, [r0, #0x14]
	cmp r0, #3
	bne _0216E11E
	mov r0, #8
	bl RequestNewSysEventChange
	mov r0, #0
	mov r1, r0
	bl TimeAttackMenu__SetBackButtonCallback
	ldr r0, =TimeAttackMenu__Main_End
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216E11E:
	cmp r0, #0
	bne _0216E160
	mov r0, #4
	bl SaveGame__SetProgressType
	mov r0, #1
	bl TimeAttackMenu__Leave
	pop {r4, pc}
_0216E130:
	ldr r0, [r4, r0]
	bl CharacterSelectMenu__GetSelection
	cmp r0, #1
	beq _0216E140
	cmp r0, #2
	beq _0216E148
	pop {r4, pc}
_0216E140:
	ldr r0, =TimeAttackMenu__Main_InitStageSelect
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216E148:
	bl VSRoomManager__GetStatus
	cmp r0, #0xc
	bne _0216E158
	ldr r0, =TimeAttackMenu__Main_StartDisconnection
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216E158:
	ldr r0, =TimeAttackMenu__Main_OpenMenu
	mov r1, #0
	bl TimeAttackMenu__SetState
_0216E160:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Opens the menu to choose the stage.
NONMATCH_FUNC void TimeAttackMenu__Main_InitStageSelect(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    GXS_SetVisiblePlane(GX_PLANEMASK_BG3);

    StageSelectMenu__SetCallback(work->stageSelect, TimeAttackMenu__StageSelectCallback, (void *)STAGE_SELECT_CONTEXT);
    StageSelectMenu__Create(work->stageSelect, GRAPHICS_ENGINE_B,
                            STAGESELECTMENU_FLAG_FADE_ENGINE_A_ON_DECIDE | STAGESELECTMENU_FLAG_FADE_ENGINE_B_ON_DECIDE | STAGESELECTMENU_FLAG_REVERSE_FADE_ON_DECIDE
                                | STAGESELECTMENU_FLAG_TIME_ATTACK);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_StageSelect);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r2, =0x04001000
	mov r4, r0
	ldr r1, [r2, #0]
	ldr r0, =0xFFFFE0FF
	and r1, r0
	lsr r0, r2, #0xf
	orr r0, r1
	str r0, [r2]
	ldr r0, =0x00000E28
	ldr r1, =TimeAttackMenu__StageSelectCallback
	ldr r0, [r4, r0]
	mov r2, #8
	bl StageSelectMenu__SetCallback
	ldr r0, =0x00000E28
	mov r1, #1
	ldr r0, [r4, r0]
	mov r2, #0xa6
	bl StageSelectMenu__Create
	ldr r0, =TimeAttackMenu__Main_StageSelect
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player chooses the stage.
NONMATCH_FUNC void TimeAttackMenu__Main_StageSelect(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    switch (StageSelectMenu__GetSelection(work->stageSelect))
    {
        case STAGESELECTMENU_SELECTION_DECIDED:
            gameState.gameMode = GAMEMODE_TIMEATTACK;
            TimeAttackMenu__Leave(NEXT_EVENT_STAGE);
            break;

        case STAGESELECTMENU_SELECTION_CANCELLED:
            if (TimeAttackMenu__CanChooseCharacter())
            {
                SetCurrentTaskMainEvent(TimeAttackMenu__Main_InitCharacterSelect);
                break;
            }

            // The two do the same
            switch (work->startedFromMenu)
            {
                case FALSE:
                    TimeAttackMenu__SetState(TimeAttackMenu__Main_OpenMenu, TEXT_ANI_TITLE);
                    break;

                case TRUE:
                    TimeAttackMenu__SetState(TimeAttackMenu__Main_OpenMenu, TEXT_ANI_TITLE);
                    break;
            }
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =0x00000E28
	ldr r0, [r4, r0]
	bl StageSelectMenu__GetSelection
	cmp r0, #1
	beq _0216E1F2
	cmp r0, #2
	beq _0216E200
	pop {r4, pc}
_0216E1F2:
	ldr r0, =gameState
	mov r1, #2
	str r1, [r0, #0x14]
	mov r0, #1
	bl TimeAttackMenu__Leave
	pop {r4, pc}
_0216E200:
	bl TimeAttackMenu__CanChooseCharacter
	cmp r0, #0
	beq _0216E210
	ldr r0, =TimeAttackMenu__Main_InitCharacterSelect
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216E210:
	mov r0, #0xe5
	lsl r0, r0, #4
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _0216E220
	cmp r0, #1
	beq _0216E22A
	pop {r4, pc}
_0216E220:
	ldr r0, =TimeAttackMenu__Main_OpenMenu
	mov r1, #0
	bl TimeAttackMenu__SetState
	pop {r4, pc}
_0216E22A:
	ldr r0, =TimeAttackMenu__Main_OpenMenu
	mov r1, #0
	bl TimeAttackMenu__SetState
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Asks whether to open the settings of Nintendo Wi-Fi Connection.
NONMATCH_FUNC void TimeAttackMenu__Main_AskWifiSettings(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu__SetMessage(MESSAGE_ASK_SETTINGS);
    OpenConfirmButtons(CONFIRMBUTTONS_TYPE_YES_NO);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_ConfirmWifiSettings);
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	mov r0, #0x1c
	bl TimeAttackMenu__SetMessage
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #1
	str r2, [sp]
	mov r1, #0
	mov r3, #4
	str r1, [sp, #4]
	bl ConfirmButtons__Open
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #0x66
	mov r1, #0x23
	lsl r2, r2, #6
	lsl r1, r1, #4
	strh r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_ConfirmWifiSettings
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The answer to MESSAGE_ASK_SETTINGS.
NONMATCH_FUNC void TimeAttackMenu__Main_ConfirmWifiSettings(void)
{
#ifdef NON_MATCHING
    if (!ProcessConfirmButtons())
        return;

    switch (ConfirmButtons__GetSelection(TimeAttackMenu__GetConfirmButtons()))
    {
        case CONFIRMBUTTONS_SELECTION_YES:
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            SetCurrentTaskMainEvent(TimeAttackMenu__Main_WifiSettingsSaving);
            break;

        case CONFIRMBUTTONS_SELECTION_NO:
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            TimeAttackMenu__SetState(TimeAttackMenu__Main_OpenMenu, TEXT_ANI_TITLE);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__Process
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216E2C4
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__GetSelection
	cmp r0, #0
	beq _0216E2A8
	cmp r0, #1
	beq _0216E2B6
	pop {r3, pc}
_0216E2A8:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_WifiSettingsSaving
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
_0216E2B6:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_OpenMenu
	mov r1, #0
	bl TimeAttackMenu__SetState
_0216E2C4:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The settings are another program: the game is saved before.
NONMATCH_FUNC void TimeAttackMenu__Main_WifiSettingsSaving(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu__SetMessage(MESSAGE_SAVING_FOR_SETTINGS);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_WifiSettingsSave);
#else
    // clang-format off
	push {r3, lr}
	mov r0, #0
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_WifiSettingsSave
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Saves, once the message is on the screen.
NONMATCH_FUNC void TimeAttackMenu__Main_WifiSettingsSave(void)
{
#ifdef NON_MATCHING
    if (TimeAttackMenu__IsMessageComplete())
        StartSaving(SAVE_TYPE_ALL_2, TimeAttackMenu__Main_WifiSettingsAwaitSave);
#else
    // clang-format off
	push {r3, lr}
	bl TimeAttackMenu__IsMessageComplete
	cmp r0, #0
	beq _0216E30C
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00001418
	mov r2, #0x18
	add r0, r0, r1
	mov r1, #9
	bl CreateSaveGameWorker
	ldr r0, =TimeAttackMenu__Main_WifiSettingsAwaitSave
	bl SetCurrentTaskMainEvent
_0216E30C:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for it.
NONMATCH_FUNC void TimeAttackMenu__Main_WifiSettingsAwaitSave(void)
{
#ifdef NON_MATCHING
    AwaitSaving(TimeAttackMenu__Main_LeaveToWifiSettings, TimeAttackMenu__Main_FadeToCorruptSave);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =0x00001418
	add r0, r4, r0
	bl AwaitSaveGameCompletion
	cmp r0, #0
	beq _0216E354
	ldr r0, =0x00001418
	add r0, r4, r0
	bl GetSaveGameSuccess
	cmp r0, #0
	beq _0216E34E
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_LeaveToWifiSettings
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216E34E:
	ldr r0, =TimeAttackMenu__Main_FadeToCorruptSave
	bl SetCurrentTaskMainEvent
_0216E354:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Leaves for the settings, or says that there is no network.
NONMATCH_FUNC void TimeAttackMenu__Main_LeaveToWifiSettings(void)
{
#ifdef NON_MATCHING
    TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (VSRoomManager__InitNetwork())
    {
        TimeAttackMenu__SetMessage(MESSAGE_NONE);
        CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS, FADE_SPEED);
        FadeSysTrack(MUSIC_FADE_TIME);
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_OpenWifiSettings);
    }
    else
    {
        TimeAttackMenu__SetMessage(MESSAGE_NETWORK_UNAVAILABLE);
        OpenConfirmButtons(CONFIRMBUTTONS_TYPE_OK);
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_WifiSettingsUnavailable);
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	bl VSRoomManager__InitNetwork
	cmp r0, #0
	beq _0216E3A0
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	mov r1, #1
	mov r0, #5
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	mov r0, #0xc
	bl FadeSysTrack
	ldr r0, =TimeAttackMenu__Main_OpenWifiSettings
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
_0216E3A0:
	mov r0, #0xf
	bl TimeAttackMenu__SetMessage
	bl TimeAttackMenu__GetConfirmButtons
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #4
	bl ConfirmButtons__Open
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #0x66
	mov r1, #0x23
	lsl r2, r2, #6
	lsl r1, r1, #4
	strh r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_WifiSettingsUnavailable
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player read it: the settings are opened all the same.
NONMATCH_FUNC void TimeAttackMenu__Main_WifiSettingsUnavailable(void)
{
#ifdef NON_MATCHING
    if (!ProcessConfirmButtons())
        return;

    if (ConfirmButtons__GetSelection(TimeAttackMenu__GetConfirmButtons()) == CONFIRMBUTTONS_SELECTION_OK)
    {
        TimeAttackMenu__SetMessage(MESSAGE_NONE);
        CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS, FADE_SPEED);
        FadeSysTrack(MUSIC_FADE_TIME);
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_OpenWifiSettings);
    }
#else
    // clang-format off
	push {r3, lr}
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__Process
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216E422
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _0216E422
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	mov r1, #1
	mov r0, #5
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	mov r0, #0xc
	bl FadeSysTrack
	ldr r0, =TimeAttackMenu__Main_OpenWifiSettings
	bl SetCurrentTaskMainEvent
_0216E422:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Goes to the settings once the screen is out.
NONMATCH_FUNC void TimeAttackMenu__Main_OpenWifiSettings(void)
{
#ifdef NON_MATCHING
    if (!IsDrawFadeTaskFinished())
        return;

    TimeAttackMenu__Destroy(TimeAttackMenu__Singleton);
    RequestNewSysEventChange(SYSEVENT_NETCONFIG);
    NextSysEvent();
    DestroyCurrentTask();
#else
    // clang-format off
	push {r3, lr}
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _0216E44C
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl TimeAttackMenu__Destroy
	mov r0, #0x21
	bl RequestNewSysEventChange
	bl NextSysEvent
	bl DestroyCurrentTask
_0216E44C:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Opens the leaderboards kept from the last connections.
NONMATCH_FUNC void TimeAttackMenu__Main_InitLeaderboards(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    work->header.flags |= HEADER_FLAG_NO_SCROLL;
    TimeAttackLeaderboardsMenu__SetFirstPage(&work->leaderboards, work->leaderboard);
    TimeAttackLeaderboardsMenu__Create(&work->leaderboards, FALSE);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_Leaderboards);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r1, =0x00000E1E
	mov r0, #1
	ldrh r2, [r4, r1]
	orr r0, r2
	strh r0, [r4, r1]
	add r1, #0xe
	add r0, r4, r1
	ldr r1, =0x00001514
	ldr r1, [r4, r1]
	bl TimeAttackLeaderboardsMenu__SetFirstPage
	ldr r0, =0x00000E2C
	mov r1, #0
	add r0, r4, r0
	bl TimeAttackLeaderboardsMenu__Create
	ldr r0, =TimeAttackMenu__Main_Leaderboards
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the player to leave them, or to ask for one to be downloaded.
NONMATCH_FUNC void TimeAttackMenu__Main_Leaderboards(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (!TimeAttackLeaderboardsMenu__IsFinished(&work->leaderboards))
        return;

    work->header.flags &= ~HEADER_FLAG_NO_SCROLL;

    if (TimeAttackLeaderboardsMenu__GetLeaderboard(&work->leaderboards) == TIMEATTACKLEADERBOARDSMENU_NONE)
    {
        TimeAttackMenu__SetState(TimeAttackMenu__Main_OpenMenu, TEXT_ANI_TITLE);
    }
    else
    {
        work->leaderboard = TimeAttackLeaderboardsMenu__GetLeaderboard(&work->leaderboards);
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_StartDownload);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x3f
	lsl r0, r0, #4
	add r5, r4, r0
	ldr r0, =0x00000E2C
	add r0, r4, r0
	bl TimeAttackLeaderboardsMenu__IsFinished
	cmp r0, #0
	beq _0216E4EE
	ldr r1, =0x00000A2E
	mov r0, #1
	ldrh r2, [r5, r1]
	bic r2, r0
	ldr r0, =0x00000E2C
	strh r2, [r5, r1]
	add r0, r4, r0
	bl TimeAttackLeaderboardsMenu__GetLeaderboard
	ldr r1, =0x0000FFFF
	cmp r0, r1
	bne _0216E4DC
	ldr r0, =TimeAttackMenu__Main_OpenMenu
	mov r1, #0
	bl TimeAttackMenu__SetState
	pop {r3, r4, r5, pc}
_0216E4DC:
	ldr r0, =0x00000E2C
	add r0, r4, r0
	bl TimeAttackLeaderboardsMenu__GetLeaderboard
	ldr r1, =0x00001514
	str r0, [r4, r1]
	ldr r0, =TimeAttackMenu__Main_StartDownload
	bl SetCurrentTaskMainEvent
_0216E4EE:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Opens the leaderboard that was just transferred, still connected.
NONMATCH_FUNC void TimeAttackMenu__Main_InitLeaderboardsConnected(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    work->header.flags |= HEADER_FLAG_NO_SCROLL;
    TimeAttackLeaderboardsMenu__SetFirstPage(&work->leaderboards, work->leaderboard);
    TimeAttackLeaderboardsMenu__Create(&work->leaderboards, TRUE);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_LeaderboardsConnected);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r1, =0x00000E1E
	mov r0, #1
	ldrh r2, [r4, r1]
	orr r0, r2
	strh r0, [r4, r1]
	add r1, #0xe
	add r0, r4, r1
	ldr r1, =0x00001514
	ldr r1, [r4, r1]
	bl TimeAttackLeaderboardsMenu__SetFirstPage
	ldr r0, =0x00000E2C
	mov r1, #1
	add r0, r4, r0
	bl TimeAttackLeaderboardsMenu__Create
	ldr r0, =TimeAttackMenu__Main_LeaderboardsConnected
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the player to leave it, and ends the connection.
NONMATCH_FUNC void TimeAttackMenu__Main_LeaderboardsConnected(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (!TimeAttackLeaderboardsMenu__IsFinished(&work->leaderboards))
        return;

    work->header.flags &= ~HEADER_FLAG_NO_SCROLL;

    if (work->uploadAfterStage)
    {
        work->uploadAfterStage = FALSE;
        work->nextState        = TimeAttackMenu__Main_OpenAfterStage;
    }
    else
    {
        work->nextState = TimeAttackMenu__Main_InitLeaderboards;
    }

    SetCurrentTaskMainEvent(TimeAttackMenu__Main_StartDisconnection);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x3f
	lsl r0, r0, #4
	add r5, r4, r0
	ldr r0, =0x00000E2C
	add r0, r4, r0
	bl TimeAttackLeaderboardsMenu__IsFinished
	cmp r0, #0
	beq _0216E598
	ldr r1, =0x00000A2E
	mov r0, #1
	ldrh r2, [r5, r1]
	bic r2, r0
	ldr r0, =0x00001504
	strh r2, [r5, r1]
	ldr r1, [r4, r0]
	cmp r1, #0
	beq _0216E58C
	mov r1, #0
	str r1, [r4, r0]
	ldr r1, =TimeAttackMenu__Main_OpenAfterStage
	b _0216E58E
_0216E58C:
	ldr r1, =TimeAttackMenu__Main_InitLeaderboards
_0216E58E:
	sub r0, #0xc
	str r1, [r4, r0]
	ldr r0, =TimeAttackMenu__Main_StartDisconnection
	bl SetCurrentTaskMainEvent
_0216E598:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Opens the records.
NONMATCH_FUNC void TimeAttackMenu__Main_InitRecords(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    work->header.flags |= HEADER_FLAG_NO_SCROLL;
    TimeAttackRecordsMenu__Create(&work->records);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_Records);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r2, =0x00000E1E
	mov r1, #1
	ldrh r3, [r0, r2]
	orr r1, r3
	strh r1, [r0, r2]
	add r2, #0x22
	add r0, r0, r2
	mov r1, #0
	bl TimeAttackRecordsMenu__Create
	ldr r0, =TimeAttackMenu__Main_Records
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the player to leave them, or to ask for a leaderboard.
NONMATCH_FUNC void TimeAttackMenu__Main_Records(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (!TimeAttackRecordsMenu__IsFinished(&work->records))
        return;

    work->header.flags &= ~HEADER_FLAG_NO_SCROLL;

    if (TimeAttackRecordsMenu__GetLeaderboard(&work->records) == TIMEATTACKRECORDSMENU_NO_LEADERBOARD)
    {
        TimeAttackMenu__SetState(TimeAttackMenu__Main_OpenMenu, TEXT_ANI_TITLE);
    }
    else
    {
        work->leaderboard = TimeAttackRecordsMenu__GetLeaderboard(&work->records);
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_AskUpload);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x3f
	lsl r0, r0, #4
	add r5, r4, r0
	mov r0, #0x39
	lsl r0, r0, #6
	add r0, r4, r0
	bl TimeAttackRecordsMenu__IsFinished
	cmp r0, #0
	beq _0216E644
	ldr r1, =0x00000A2E
	mov r0, #1
	ldrh r2, [r5, r1]
	bic r2, r0
	mov r0, #0x39
	lsl r0, r0, #6
	add r0, r4, r0
	strh r2, [r5, r1]
	bl TimeAttackRecordsMenu__GetLeaderboard
	ldr r1, =0x0000FFFF
	cmp r0, r1
	bne _0216E630
	ldr r0, =TimeAttackMenu__Main_OpenMenu
	mov r1, #0
	bl TimeAttackMenu__SetState
	pop {r3, r4, r5, pc}
_0216E630:
	mov r0, #0x39
	lsl r0, r0, #6
	add r0, r4, r0
	bl TimeAttackRecordsMenu__GetLeaderboard
	ldr r1, =0x00001514
	str r0, [r4, r1]
	ldr r0, =TimeAttackMenu__Main_AskUpload
	bl SetCurrentTaskMainEvent
_0216E644:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The list after a stage, or after a mission that wasn't cleared. The new times are saved first.
NONMATCH_FUNC void TimeAttackMenu__Main_OpenAfterStage(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work         = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    TimeAttackMenuHeader *header = &work->header;

    if (gameState.gameMode != GAMEMODE_MISSION)
    {
        if (!TrySaveGameData(SAVE_TYPE_TIME_ATTACK))
        {
            DestroyDrawFadeTask();
            SetCurrentTaskMainEvent(TimeAttackMenu__Main_FadeToCorruptSave);
            return;
        }

        gameState.gameFlag &= ~GAME_FLAG_REPLAY_STARTED;
    }

    MenuButtonList__RemoveButtons(&header->list);

    u16 top    = LIST_TOP_STAGE;
    u16 bottom = LIST_BOTTOM_STAGE;
    if (gameState.gameMode == GAMEMODE_MISSION)
    {
        top    = LIST_TOP_MISSION;
        bottom = LIST_BOTTOM_MISSION;
    }
    MenuButtonList__SetArea(&header->list, LIST_X, top, LIST_X, bottom);

    AddButton(work, TEXT_ANI_BUTTON_RETRY, PALETTE_ROW_4, TimeAttackMenu__ButtonCallback_Retry);

    if (gameState.gameMode != GAMEMODE_MISSION)
    {
        if (gameState.replayKeyBuffer != NULL && gameState.replayRecordStageID != -1)
            AddButton(work, TEXT_ANI_BUTTON_REPLAY, PALETTE_ROW_5, TimeAttackMenu__ButtonCallback_Replay);

        if (TimeAttackMenu__CanChooseCharacter())
            AddButton(work, TEXT_ANI_BUTTON_CHARACTER, PALETTE_ROW_6, TimeAttackMenu__ButtonCallback_ChangeCharacter);

        AddButton(work, TEXT_ANI_BUTTON_STAGE, PALETTE_ROW_7, TimeAttackMenu__ButtonCallback_ChangeStage);
    }

    MenuButtonCallback callbackEnd = TimeAttackMenu__ButtonCallback_BackToMenu;
    if (gameState.gameMode == GAMEMODE_MISSION)
        callbackEnd = TimeAttackMenu__ButtonCallback_EndMission;
    AddButton(work, TEXT_ANI_BUTTON_END, PALETTE_ROW_8, callbackEnd);

    // The shadow of the selected button has another color here
    AnimatorSprite *aniShadow = &header->list.sprites[MENUBUTTONLIST_SPRITE_SHADOW].animator;
    aniShadow->flags |= ANIMATOR_FLAG_UNCOMPRESSED_PALETTES;
    AnimatorSprite__ProcessAnimationFast(aniShadow);
    aniShadow->flags |= ANIMATOR_FLAG_DISABLE_PALETTES;

    GXRgb *palette           = ObjDraw__GetHWPaletteRow(PALETTE_ROWS_ENGINE_B + aniShadow->cParam.palette);
    palette[SHADOW_COLOR_ID] = gameState.gameMode == GAMEMODE_MISSION ? SHADOW_COLOR_MISSION : SHADOW_COLOR;

    header->list.backKeys = 0;
    MenuButtonList__Open(&header->list, MENUBUTTONLIST_FLAG_NONE, 0, TimeAttackMenu__ListCallback_AfterStage, NULL);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_List);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #0x20
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0xfe
	lsl r0, r0, #2
	add r5, r4, r0
	ldr r0, =gameState
	ldr r0, [r0, #0x14]
	cmp r0, #3
	beq _0216E69E
	mov r0, #5
	bl TrySaveGameData
	cmp r0, #0
	bne _0216E694
	bl DestroyDrawFadeTask
	ldr r0, =TimeAttackMenu__Main_FadeToCorruptSave
	bl SetCurrentTaskMainEvent
	add sp, #0x20
	pop {r3, r4, r5, pc}
_0216E694:
	ldr r1, =gameState
	ldr r0, =0xFFFFEFFF
	ldr r2, [r1, #0x10]
	and r0, r2
	str r0, [r1, #0x10]
_0216E69E:
	mov r0, r5
	bl MenuButtonList__RemoveButtons
	ldr r0, =gameState
	mov r2, #0x20
	ldr r0, [r0, #0x14]
	mov r1, #0x90
	cmp r0, #3
	bne _0216E6B4
	mov r2, #0x40
	mov r1, #0x70
_0216E6B4:
	str r1, [sp]
	mov r1, #0x30
	mov r0, r5
	mov r3, r1
	bl MenuButtonList__SetArea
	mov r0, #0x21
	str r0, [sp]
	mov r0, #4
	str r0, [sp, #4]
	sub r0, r0, #5
	str r0, [sp, #8]
	mov r1, #0
	str r1, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =TimeAttackMenu__ButtonCallback_Retry
	mov r2, #0x20
	str r0, [sp, #0x18]
	str r1, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	mov r0, r5
	mov r3, #0x1f
	bl MenuButtonList__AddButton
	ldr r0, =gameState
	ldr r1, [r0, #0x14]
	cmp r1, #3
	beq _0216E788
	ldr r0, [r0, #0x60]
	cmp r0, #0
	beq _0216E72E
	ldr r1, =gameState+0x00000040
	mov r0, #0x1a
	ldrsh r1, [r1, r0]
	sub r0, #0x1b
	cmp r1, r0
	beq _0216E72E
	mov r0, #0x1e
	str r0, [sp]
	mov r0, #5
	str r0, [sp, #4]
	sub r0, r0, #6
	str r0, [sp, #8]
	mov r1, #0
	str r1, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =TimeAttackMenu__ButtonCallback_Replay
	mov r2, #0x1d
	str r0, [sp, #0x18]
	str r1, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	mov r0, r5
	mov r3, #0x1c
	bl MenuButtonList__AddButton
_0216E72E:
	bl TimeAttackMenu__CanChooseCharacter
	cmp r0, #0
	beq _0216E75E
	mov r0, #0x18
	str r0, [sp]
	mov r0, #6
	str r0, [sp, #4]
	sub r0, r0, #7
	str r0, [sp, #8]
	mov r1, #0
	str r1, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r2, #0x17
	ldr r0, =TimeAttackMenu__ButtonCallback_ChangeCharacter
	str r2, [sp, #0x14]
	str r0, [sp, #0x18]
	str r1, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	mov r0, r5
	mov r3, #0x16
	bl MenuButtonList__AddButton
_0216E75E:
	mov r0, #0x1b
	str r0, [sp]
	mov r0, #7
	str r0, [sp, #4]
	sub r0, #8
	str r0, [sp, #8]
	mov r1, #0
	str r1, [sp, #0xc]
	mov r0, #0xa1
	str r0, [sp, #0x10]
	mov r0, #0x17
	str r0, [sp, #0x14]
	ldr r0, =TimeAttackMenu__ButtonCallback_ChangeStage
	mov r2, #0x1a
	str r0, [sp, #0x18]
	str r1, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	mov r0, r5
	mov r3, #0x19
	bl MenuButtonList__AddButton
_0216E788:
	ldr r1, =gameState
	ldr r0, =TimeAttackMenu__ButtonCallback_BackToMenu
	ldr r1, [r1, #0x14]
	cmp r1, #3
	bne _0216E794
	ldr r0, =TimeAttackMenu__ButtonCallback_EndMission
_0216E794:
	mov r1, #0x24
	str r1, [sp]
	mov r1, #8
	str r1, [sp, #4]
	sub r1, #9
	str r1, [sp, #8]
	mov r2, #0
	str r2, [sp, #0xc]
	mov r1, #0xa1
	str r1, [sp, #0x10]
	mov r1, #0x17
	str r1, [sp, #0x14]
	str r0, [sp, #0x18]
	str r2, [sp, #0x1c]
	ldr r1, [r4, #0x14]
	mov r0, r5
	mov r2, #0x23
	mov r3, #0x22
	bl MenuButtonList__AddButton
	mov r0, #0x91
	lsl r0, r0, #4
	add r4, r5, r0
	ldr r1, [r4, #0x3c]
	mov r0, #0x40
	orr r0, r1
	mov r1, #0
	str r0, [r4, #0x3c]
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, [r4, #0x3c]
	mov r0, #0x10
	orr r0, r1
	str r0, [r4, #0x3c]
	add r4, #0x50
	ldrh r0, [r4, #0]
	add r0, #0x10
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	bl ObjDraw__GetHWPaletteRow
	ldr r1, =gameState
	ldr r1, [r1, #0x14]
	cmp r1, #3
	bne _0216E7F8
	mov r1, #0x35
	lsl r1, r1, #8
	b _0216E7FC
_0216E7F8:
	mov r1, #0x66
	lsl r1, r1, #6
_0216E7FC:
	strh r1, [r0, #0x14]
	mov r0, #0x83
	mov r1, #0
	lsl r0, r0, #4
	str r1, [r5, r0]
	ldr r3, =TimeAttackMenu__ListCallback_AfterStage
	mov r0, r5
	mov r2, r1
	str r1, [sp]
	bl MenuButtonList__Open
	ldr r0, =TimeAttackMenu__Main_List
	bl SetCurrentTaskMainEvent
	add sp, #0x20
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// After a stage the player asked to send its time: saves it first.
NONMATCH_FUNC void TimeAttackMenu__Main_UploadAfterStage(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (!TrySaveGameData(SAVE_TYPE_TIME_ATTACK))
    {
        DestroyDrawFadeTask();
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_FadeToCorruptSave);
        return;
    }

    work->uploadAfterStage = TRUE;
    work->leaderboard      = MenuHelpers__GetLeaderboardIDFromStageID((u16)gameState.stageID);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_AskUpload);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #5
	bl TrySaveGameData
	cmp r0, #0
	bne _0216E872
	bl DestroyDrawFadeTask
	ldr r0, =TimeAttackMenu__Main_FadeToCorruptSave
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216E872:
	ldr r0, =0x00001504
	mov r1, #1
	str r1, [r4, r0]
	ldr r0, =gameState
	ldrh r0, [r0, #0x28]
	bl MenuHelpers__GetLeaderboardIDFromStageID
	ldr r1, =0x00001514
	str r0, [r4, r1]
	ldr r0, =TimeAttackMenu__Main_AskUpload
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Asks how to send the time.
NONMATCH_FUNC void TimeAttackMenu__Main_AskUpload(void)
{
#ifdef NON_MATCHING
    TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    TimeAttackMenu__SetMessage(MESSAGE_ASK_UPLOAD);
    OpenConfirmButtons(CONFIRMBUTTONS_TYPE_YES_NO);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_ConfirmUpload);
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r0, #0xb
	bl TimeAttackMenu__SetMessage
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #1
	str r2, [sp]
	mov r1, #0
	mov r3, #4
	str r1, [sp, #4]
	bl ConfirmButtons__Open
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #0x66
	mov r1, #0x23
	lsl r2, r2, #6
	lsl r1, r1, #4
	strh r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_ConfirmUpload
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The answer to MESSAGE_ASK_UPLOAD goes with the time, which is sent in both cases.
NONMATCH_FUNC void TimeAttackMenu__Main_ConfirmUpload(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (!ProcessConfirmButtons())
        return;

    switch (ConfirmButtons__GetSelection(TimeAttackMenu__GetConfirmButtons()))
    {
        case CONFIRMBUTTONS_SELECTION_YES:
            work->uploadFlag = TRUE;
            break;

        case CONFIRMBUTTONS_SELECTION_NO:
            work->uploadFlag = FALSE;
            break;

        default:
            return;
    }

    work->nextState   = TimeAttackMenu__Main_Upload;
    work->cancelState = work->uploadAfterStage ? TimeAttackMenu__Main_OpenAfterStage : TimeAttackMenu__Main_InitRecords;
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_StartConnection);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__Process
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216E948
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__GetSelection
	cmp r0, #0
	beq _0216E91A
	cmp r0, #1
	beq _0216E922
	pop {r4, pc}
_0216E91A:
	ldr r0, =0x00001508
	mov r1, #1
	str r1, [r4, r0]
	b _0216E928
_0216E922:
	ldr r0, =0x00001508
	mov r1, #0
	str r1, [r4, r0]
_0216E928:
	ldr r1, =TimeAttackMenu__Main_Upload
	ldr r0, =0x000014F8
	str r1, [r4, r0]
	mov r1, r0
	add r1, #0xc
	ldr r1, [r4, r1]
	cmp r1, #0
	beq _0216E93C
	ldr r1, =TimeAttackMenu__Main_OpenAfterStage
	b _0216E93E
_0216E93C:
	ldr r1, =TimeAttackMenu__Main_InitRecords
_0216E93E:
	add r0, r0, #4
	str r1, [r4, r0]
	ldr r0, =TimeAttackMenu__Main_StartConnection
	bl SetCurrentTaskMainEvent
_0216E948:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sends the time, and gets the leaderboard.
NONMATCH_FUNC void TimeAttackMenu__Main_Upload(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    MenuBackground__SetMoveInVBlank(&work->background, TRUE);
    TimeAttackMenu__SetMessage(MESSAGE_TRANSFERRING);
    CreateLeaderboardWorker(work->leaderboard, TRUE, work->uploadFlag);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_AwaitUpload);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	add r0, #0x30
	mov r1, #1
	bl MenuBackground__SetMoveInVBlank
	mov r0, #0xc
	bl TimeAttackMenu__SetMessage
	ldr r2, =0x00001514
	mov r1, #1
	ldr r0, [r4, r2]
	sub r2, #0xc
	ldr r2, [r4, r2]
	bl CreateLeaderboardWorker
	ldr r0, =TimeAttackMenu__Main_AwaitUpload
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for it.
NONMATCH_FUNC void TimeAttackMenu__Main_AwaitUpload(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (CheckTransferConnection(work))
        return;

    switch (GetLeaderboardWorkerStatus())
    {
        case LEADERBOARDWORKER_STATUS_WORKING:
            break;

        case LEADERBOARDWORKER_STATUS_CANCELLED:
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            EndTransfer(work, TimeAttackMenu__Main_TransferCancelled);
            break;

        case LEADERBOARDWORKER_STATUS_ERROR:
            EndTransfer(work, TimeAttackMenu__Main_FadeToNetworkError);
            break;

        case LEADERBOARDWORKER_STATUS_FINISHED:
            DestroyLeaderboardWorker();
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            SetCurrentTaskMainEvent(TimeAttackMenu__Main_UploadSaving);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0
	beq _0216E9BE
	cmp r0, #0x19
	beq _0216E9D4
	b _0216E9EA
_0216E9BE:
	add r4, #0x30
	mov r0, r4
	mov r1, #0
	bl MenuBackground__SetMoveInVBlank
	bl DestroyLeaderboardWorker
	ldr r0, =TimeAttackMenu__Main_FadeToNetworkError
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216E9D4:
	add r4, #0x30
	mov r0, r4
	mov r1, #0
	bl MenuBackground__SetMoveInVBlank
	bl DestroyLeaderboardWorker
	ldr r0, =TimeAttackMenu__Main_FadeToCorruptSave
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216E9EA:
	bl GetLeaderboardWorkerStatus
	cmp r0, #3
	bhi _0216EA4A
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0216E9FE:
	.hword _0216EA24 - _0216E9FE - 2
	.hword _0216EA08 - _0216E9FE - 2
	.hword _0216EA06 - _0216E9FE - 2
	.hword _0216EA3A - _0216E9FE - 2
_0216EA06:
	pop {r4, pc}
_0216EA08:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	add r4, #0x30
	mov r0, r4
	mov r1, #0
	bl MenuBackground__SetMoveInVBlank
	bl DestroyLeaderboardWorker
	ldr r0, =TimeAttackMenu__Main_TransferCancelled
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216EA24:
	add r4, #0x30
	mov r0, r4
	mov r1, #0
	bl MenuBackground__SetMoveInVBlank
	bl DestroyLeaderboardWorker
	ldr r0, =TimeAttackMenu__Main_FadeToNetworkError
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216EA3A:
	bl DestroyLeaderboardWorker
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_UploadSaving
	bl SetCurrentTaskMainEvent
_0216EA4A:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The leaderboard is saved.
NONMATCH_FUNC void TimeAttackMenu__Main_UploadSaving(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu__SetMessage(MESSAGE_SAVING_LEADERBOARD);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_UploadSave);
#else
    // clang-format off
	push {r3, lr}
	mov r0, #1
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_UploadSave
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Saves, once the message is on the screen.
NONMATCH_FUNC void TimeAttackMenu__Main_UploadSave(void)
{
#ifdef NON_MATCHING
    if (TimeAttackMenu__IsMessageComplete())
        StartSaving(SAVE_TYPE_LEADERBOARDS, TimeAttackMenu__Main_UploadAwaitSave);
#else
    // clang-format off
	push {r3, lr}
	bl TimeAttackMenu__IsMessageComplete
	cmp r0, #0
	beq _0216EA9C
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00001418
	mov r2, #0x18
	add r0, r0, r1
	mov r1, #4
	bl CreateSaveGameWorker
	ldr r0, =TimeAttackMenu__Main_UploadAwaitSave
	bl SetCurrentTaskMainEvent
_0216EA9C:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for it.
NONMATCH_FUNC void TimeAttackMenu__Main_UploadAwaitSave(void)
{
#ifdef NON_MATCHING
    AwaitSaving(TimeAttackMenu__Main_UploadSaved, TimeAttackMenu__Main_UploadNotSaved);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =0x00001418
	add r0, r4, r0
	bl AwaitSaveGameCompletion
	cmp r0, #0
	beq _0216EAE4
	ldr r0, =0x00001418
	add r0, r4, r0
	bl GetSaveGameSuccess
	cmp r0, #0
	beq _0216EADE
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_UploadSaved
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216EADE:
	ldr r0, =TimeAttackMenu__Main_UploadNotSaved
	bl SetCurrentTaskMainEvent
_0216EAE4:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Shows the leaderboard once the window closes.
NONMATCH_FUNC void TimeAttackMenu__Main_UploadSaved(void)
{
#ifdef NON_MATCHING
    if (!TimeAttackMenu__IsMessageOpen())
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_InitLeaderboardsConnected);
#else
    // clang-format off
	push {r3, lr}
	bl TimeAttackMenu__IsMessageOpen
	cmp r0, #0
	bne _0216EB0C
	ldr r0, =TimeAttackMenu__Main_InitLeaderboardsConnected
	bl SetCurrentTaskMainEvent
_0216EB0C:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// It couldn't be saved: the connection ends.
NONMATCH_FUNC void TimeAttackMenu__Main_UploadNotSaved(void)
{
#ifdef NON_MATCHING
    VSRoomManager__Func_206150C();
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_UploadNotSavedDisconnect);
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__Func_206150C
	ldr r0, =TimeAttackMenu__Main_UploadNotSavedDisconnect
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for that, and says that the save data can't be used.
NONMATCH_FUNC void TimeAttackMenu__Main_UploadNotSavedDisconnect(void)
{
#ifdef NON_MATCHING
    AwaitDisconnectNotSaved();
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bgt _0216EB36
	beq _0216EB48
	pop {r3, pc}
_0216EB36:
	cmp r0, #0x19
	bgt _0216EB5E
	cmp r0, #0x15
	blt _0216EB5E
	beq _0216EB5E
	cmp r0, #0x16
	beq _0216EB48
	cmp r0, #0x19
	bne _0216EB5E
_0216EB48:
	mov r0, #0
	bl RenderCore_DisableSoftReset
	mov r0, #0
	bl RenderCore_SetNextFoldMode
	bl DestroyConnectionStatusIcon
	ldr r0, =TimeAttackMenu__Main_FadeToCorruptSave
	bl SetCurrentTaskMainEvent
_0216EB5E:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player asked for a leaderboard: connects first.
NONMATCH_FUNC void TimeAttackMenu__Main_StartDownload(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    work->nextState   = TimeAttackMenu__Main_Download;
    work->cancelState = TimeAttackMenu__Main_InitLeaderboards;
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_StartConnection);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r2, =TimeAttackMenu__Main_Download
	ldr r1, =0x000014F8
	str r2, [r0, r1]
	ldr r2, =TimeAttackMenu__Main_InitLeaderboards
	add r1, r1, #4
	str r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_StartConnection
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Gets the leaderboard.
NONMATCH_FUNC void TimeAttackMenu__Main_Download(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    MenuBackground__SetMoveInVBlank(&work->background, TRUE);
    TimeAttackMenu__SetMessage(MESSAGE_TRANSFERRING);
    CreateLeaderboardWorker(work->leaderboard, FALSE, FALSE);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_AwaitDownload);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	add r0, #0x30
	mov r1, #1
	bl MenuBackground__SetMoveInVBlank
	mov r0, #0xc
	bl TimeAttackMenu__SetMessage
	ldr r0, =0x00001514
	mov r1, #0
	ldr r0, [r4, r0]
	mov r2, r1
	bl CreateLeaderboardWorker
	ldr r0, =TimeAttackMenu__Main_AwaitDownload
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for it.
NONMATCH_FUNC void TimeAttackMenu__Main_AwaitDownload(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    if (CheckTransferConnection(work))
        return;

    switch (GetLeaderboardWorkerStatus())
    {
        case LEADERBOARDWORKER_STATUS_WORKING:
            break;

        case LEADERBOARDWORKER_STATUS_FINISHED:
            MenuBackground__SetMoveInVBlank(&work->background, FALSE);
            DestroyLeaderboardWorker();
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            SetCurrentTaskMainEvent(TimeAttackMenu__Main_DownloadSaving);
            break;

        case LEADERBOARDWORKER_STATUS_CANCELLED:
            TimeAttackMenu__SetMessage(MESSAGE_NONE);
            EndTransfer(work, TimeAttackMenu__Main_TransferCancelled);
            break;

        case LEADERBOARDWORKER_STATUS_ERROR:
            EndTransfer(work, TimeAttackMenu__Main_FadeToNetworkError);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl VSRoomManager__GetStatus
	cmp r0, #0
	beq _0216EBEE
	cmp r0, #0x19
	beq _0216EC04
	b _0216EC1A
_0216EBEE:
	add r4, #0x30
	mov r0, r4
	mov r1, #0
	bl MenuBackground__SetMoveInVBlank
	bl DestroyLeaderboardWorker
	ldr r0, =TimeAttackMenu__Main_FadeToNetworkError
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216EC04:
	add r4, #0x30
	mov r0, r4
	mov r1, #0
	bl MenuBackground__SetMoveInVBlank
	bl DestroyLeaderboardWorker
	ldr r0, =TimeAttackMenu__Main_FadeToCorruptSave
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216EC1A:
	bl GetLeaderboardWorkerStatus
	cmp r0, #3
	bhi _0216EC86
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0216EC2E:
	.hword _0216EC60 - _0216EC2E - 2
	.hword _0216EC44 - _0216EC2E - 2
	.hword _0216EC36 - _0216EC2E - 2
	.hword _0216EC38 - _0216EC2E - 2
_0216EC36:
	pop {r4, pc}
_0216EC38:
	add r4, #0x30
	mov r0, r4
	mov r1, #0
	bl MenuBackground__SetMoveInVBlank
	b _0216EC76
_0216EC44:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	add r4, #0x30
	mov r0, r4
	mov r1, #0
	bl MenuBackground__SetMoveInVBlank
	bl DestroyLeaderboardWorker
	ldr r0, =TimeAttackMenu__Main_TransferCancelled
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216EC60:
	add r4, #0x30
	mov r0, r4
	mov r1, #0
	bl MenuBackground__SetMoveInVBlank
	bl DestroyLeaderboardWorker
	ldr r0, =TimeAttackMenu__Main_FadeToNetworkError
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216EC76:
	bl DestroyLeaderboardWorker
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_DownloadSaving
	bl SetCurrentTaskMainEvent
_0216EC86:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The leaderboard is saved.
NONMATCH_FUNC void TimeAttackMenu__Main_DownloadSaving(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu__SetMessage(MESSAGE_SAVING_LEADERBOARD);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_DownloadSave);
#else
    // clang-format off
	push {r3, lr}
	mov r0, #1
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_DownloadSave
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Saves, once the message is on the screen.
NONMATCH_FUNC void TimeAttackMenu__Main_DownloadSave(void)
{
#ifdef NON_MATCHING
    if (TimeAttackMenu__IsMessageComplete())
        StartSaving(SAVE_TYPE_LEADERBOARDS, TimeAttackMenu__Main_DownloadAwaitSave);
#else
    // clang-format off
	push {r3, lr}
	bl TimeAttackMenu__IsMessageComplete
	cmp r0, #0
	beq _0216ECD8
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00001418
	mov r2, #0x18
	add r0, r0, r1
	mov r1, #4
	bl CreateSaveGameWorker
	ldr r0, =TimeAttackMenu__Main_DownloadAwaitSave
	bl SetCurrentTaskMainEvent
_0216ECD8:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for it.
NONMATCH_FUNC void TimeAttackMenu__Main_DownloadAwaitSave(void)
{
#ifdef NON_MATCHING
    AwaitSaving(TimeAttackMenu__Main_DownloadSaved, TimeAttackMenu__Main_DownloadNotSaved);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =0x00001418
	add r0, r4, r0
	bl AwaitSaveGameCompletion
	cmp r0, #0
	beq _0216ED20
	ldr r0, =0x00001418
	add r0, r4, r0
	bl GetSaveGameSuccess
	cmp r0, #0
	beq _0216ED1A
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_DownloadSaved
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_0216ED1A:
	ldr r0, =TimeAttackMenu__Main_DownloadNotSaved
	bl SetCurrentTaskMainEvent
_0216ED20:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Shows the leaderboard once the window closes.
NONMATCH_FUNC void TimeAttackMenu__Main_DownloadSaved(void)
{
#ifdef NON_MATCHING
    if (!TimeAttackMenu__IsMessageOpen())
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_InitLeaderboardsConnected);
#else
    // clang-format off
	push {r3, lr}
	bl TimeAttackMenu__IsMessageOpen
	cmp r0, #0
	bne _0216ED48
	ldr r0, =TimeAttackMenu__Main_InitLeaderboardsConnected
	bl SetCurrentTaskMainEvent
_0216ED48:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// It couldn't be saved: the connection ends.
NONMATCH_FUNC void TimeAttackMenu__Main_DownloadNotSaved(void)
{
#ifdef NON_MATCHING
    VSRoomManager__Func_206150C();
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_DownloadNotSavedDisconnect);
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__Func_206150C
	ldr r0, =TimeAttackMenu__Main_DownloadNotSavedDisconnect
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for that, and says that the save data can't be used.
NONMATCH_FUNC void TimeAttackMenu__Main_DownloadNotSavedDisconnect(void)
{
#ifdef NON_MATCHING
    AwaitDisconnectNotSaved();
#else
    // clang-format off
	push {r3, lr}
	bl VSRoomManager__GetStatus
	cmp r0, #0
	bgt _0216ED72
	beq _0216ED84
	pop {r3, pc}
_0216ED72:
	cmp r0, #0x19
	bgt _0216ED9A
	cmp r0, #0x15
	blt _0216ED9A
	beq _0216ED9A
	cmp r0, #0x16
	beq _0216ED84
	cmp r0, #0x19
	bne _0216ED9A
_0216ED84:
	mov r0, #0
	bl RenderCore_DisableSoftReset
	mov r0, #0
	bl RenderCore_SetNextFoldMode
	bl DestroyConnectionStatusIcon
	ldr r0, =TimeAttackMenu__Main_FadeToCorruptSave
	bl SetCurrentTaskMainEvent
_0216ED9A:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The transfer ended before its time.
NONMATCH_FUNC void TimeAttackMenu__Main_TransferCancelled(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu__SetMessage(MESSAGE_TRANSFER_CANCELLED);
    OpenConfirmButtons(CONFIRMBUTTONS_TYPE_OK);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_ConfirmTransferCancelled);
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	mov r0, #0xe
	bl TimeAttackMenu__SetMessage
	bl TimeAttackMenu__GetConfirmButtons
	mov r1, #1
	str r1, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov r2, r1
	mov r3, #4
	bl ConfirmButtons__Open
	bl TimeAttackMenu__GetConfirmButtons
	mov r2, #0x66
	mov r1, #0x23
	lsl r2, r2, #6
	lsl r1, r1, #4
	strh r2, [r0, r1]
	ldr r0, =TimeAttackMenu__Main_ConfirmTransferCancelled
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player read it: goes on as after the leaderboard.
NONMATCH_FUNC void TimeAttackMenu__Main_ConfirmTransferCancelled(void)
{
#ifdef NON_MATCHING
    if (!ProcessConfirmButtons())
        return;

    if (ConfirmButtons__GetSelection(TimeAttackMenu__GetConfirmButtons()) == CONFIRMBUTTONS_SELECTION_OK)
    {
        TimeAttackMenu__SetMessage(MESSAGE_NONE);
        SetCurrentTaskMainEvent(TimeAttackMenu__Main_LeaderboardsConnected);
    }
#else
    // clang-format off
	push {r3, lr}
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__Process
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	beq _0216EE0A
	bl TimeAttackMenu__GetConfirmButtons
	bl ConfirmButtons__GetSelection
	cmp r0, #2
	bne _0216EE0A
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_LeaderboardsConnected
	bl SetCurrentTaskMainEvent
_0216EE0A:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The connection failed: leaves for the screen that says so.
NONMATCH_FUNC void TimeAttackMenu__Main_FadeToNetworkError(void)
{
#ifdef NON_MATCHING
    FadeToBlack();
    TimeAttackMenu__SetMessage(MESSAGE_NONE);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_ShowNetworkError);
#else
    // clang-format off
	push {r3, lr}
	ldr r1, =renderCoreGFXControlA+0x00000040
	mov r0, #0x18
	ldrsh r2, [r1, r0]
	mov r1, r0
	sub r1, #0x28
	cmp r2, r1
	bne _0216EE2E
	ldr r1, =renderCoreGFXControlB+0x00000040
	ldrsh r1, [r1, r0]
	sub r0, #0x28
	cmp r1, r0
	beq _0216EE36
_0216EE2E:
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
_0216EE36:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_ShowNetworkError
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Opens it once the screen is out.
NONMATCH_FUNC void TimeAttackMenu__Main_ShowNetworkError(void)
{
#ifdef NON_MATCHING
    if (IsDrawFadeTaskFinished())
        LeaveForError(SYSEVENT_NETWORK_ERROR_MENU);
#else
    // clang-format off
	push {r3, lr}
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _0216EE7C
	bl DestroyDrawFadeTask
	bl ReleaseGameState
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl TimeAttackMenu__Destroy
	mov r0, #0x1a
	bl RequestNewSysEventChange
	bl NextSysEvent
	bl DestroyCurrentTask
_0216EE7C:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The save data can't be used: leaves for the screen that says so.
NONMATCH_FUNC void TimeAttackMenu__Main_FadeToCorruptSave(void)
{
#ifdef NON_MATCHING
    FadeToBlack();
    TimeAttackMenu__SetMessage(MESSAGE_NONE);
    SetCurrentTaskMainEvent(TimeAttackMenu__Main_ShowCorruptSave);
#else
    // clang-format off
	push {r3, lr}
	ldr r1, =renderCoreGFXControlA+0x00000040
	mov r0, #0x18
	ldrsh r2, [r1, r0]
	mov r1, r0
	sub r1, #0x28
	cmp r2, r1
	bne _0216EE9E
	ldr r1, =renderCoreGFXControlB+0x00000040
	ldrsh r1, [r1, r0]
	sub r0, #0x28
	cmp r1, r0
	beq _0216EEA6
_0216EE9E:
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
_0216EEA6:
	ldr r0, =0x0000FFFF
	bl TimeAttackMenu__SetMessage
	ldr r0, =TimeAttackMenu__Main_ShowCorruptSave
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Opens it once the screen is out.
NONMATCH_FUNC void TimeAttackMenu__Main_ShowCorruptSave(void)
{
#ifdef NON_MATCHING
    if (IsDrawFadeTaskFinished())
        LeaveForError(SYSEVENT_CORRUPT_SAVE_WARNING);
#else
    // clang-format off
	push {r3, lr}
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _0216EEEC
	bl DestroyDrawFadeTask
	bl ReleaseGameState
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl TimeAttackMenu__Destroy
	mov r0, #0x20
	bl RequestNewSysEventChange
	bl NextSysEvent
	bl DestroyCurrentTask
_0216EEEC:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Moves the pattern.
NONMATCH_FUNC void TimeAttackMenuBG__Main(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    MenuBackground__Process(&work->background);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	add r0, #0x30
	bl MenuBackground__Process
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The window is closed. Opens when there is a message.
NONMATCH_FUNC void TimeAttackMessageWindow__Main1(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work             = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    TimeAttackMessageWindow *message = &work->message;

    if (message->nextMessage != MESSAGE_NONE)
    {
        FontWindowAnimator__InitAnimation(&message->windowAnimator, FONTWINDOWANIMATOR_ANIM_OPEN_CENTER, WINDOW_OPEN_TIME, 0, 0);
        FontWindowAnimator__StartAnimating(&message->windowAnimator);
        SetCurrentTaskMainEvent(TimeAttackMessageWindow__Main_PrepareWindow);
    }

    FontWindow__PrepareSwapBuffer(&message->fontWindow);
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #4
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x69
	lsl r1, r1, #2
	add r4, r0, r1
	ldrh r2, [r4, #8]
	ldr r0, =0x0000FFFF
	cmp r2, r0
	beq _0216EF46
	add r1, #0x44
	mov r3, #0
	add r0, r4, r1
	mov r1, #1
	mov r2, #8
	str r3, [sp]
	bl FontWindowAnimator__InitAnimation
	mov r0, #0x7a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__StartAnimating
	ldr r0, =TimeAttackMessageWindow__Main_PrepareWindow
	bl SetCurrentTaskMainEvent
_0216EF46:
	add r4, #0x74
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
// The window's background is seen once it has something of this window.
NONMATCH_FUNC void TimeAttackMessageWindow__Main_PrepareWindow(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work             = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    TimeAttackMessageWindow *message = &work->message;

    GX_SetVisiblePlane(GX_GetVisiblePlane() | GX_PLANEMASK_BG1);

    FontWindowAnimator__ProcessWindowAnim(&message->windowAnimator);
    FontWindow__PrepareSwapBuffer(&message->fontWindow);
    SetCurrentTaskMainEvent(TimeAttackMessageWindow__Main_WindowAnimate);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x69
	mov r2, #1
	lsl r1, r1, #2
	add r4, r0, r1
	lsl r2, r2, #0x1a
	ldr r3, [r2, #0]
	mov r0, #0x1f
	lsl r0, r0, #8
	and r0, r3
	lsr r3, r0, #8
	ldr r5, [r2, #0]
	ldr r0, =0xFFFFE0FF
	add r1, #0x44
	and r0, r5
	mov r5, #2
	orr r3, r5
	lsl r3, r3, #8
	orr r0, r3
	str r0, [r2]
	add r0, r4, r1
	bl FontWindowAnimator__ProcessWindowAnim
	add r4, #0x74
	mov r0, r4
	bl FontWindow__PrepareSwapBuffer
	ldr r0, =TimeAttackMessageWindow__Main_WindowAnimate
	bl SetCurrentTaskMainEvent
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The window opens, and the text starts; or closes, if the message is gone.
NONMATCH_FUNC void TimeAttackMessageWindow__Main_WindowAnimate(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work             = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    TimeAttackMessageWindow *message = &work->message;

    FontWindowAnimator__ProcessWindowAnim(&message->windowAnimator);

    if (FontWindowAnimator__IsFinishedAnimating(&message->windowAnimator))
    {
        FontWindowAnimator__SetWindowOpen(&message->windowAnimator);

        if (message->nextMessage != MESSAGE_NONE)
        {
            message->message = message->nextMessage;

            // The text is loaded without being seen
            FontAnimator__EnableFlags(&message->fontAnimator, FONTANIMATOR_FLAG_DISABLE_DRAW);
            FontAnimator__SetMsgSequence(&message->fontAnimator, message->message);
            FontAnimator__SetCallback(&message->fontAnimator, TimeAttackMessageWindow__FontCallback, message);
            CenterText(message);
            SetCurrentTaskMainEvent(TimeAttackMessageWindow__Main_LoadSequence);
        }
        else
        {
            FontWindowAnimator__InitAnimation(&message->windowAnimator, FONTWINDOWANIMATOR_ANIM_CLOSE_CENTER, WINDOW_OPEN_TIME, 0, 0);
            FontWindowAnimator__StartAnimating(&message->windowAnimator);
            SetCurrentTaskMainEvent(TimeAttackMessageWindow__Main_SequenceFinished);
        }
    }

    FontWindow__PrepareSwapBuffer(&message->fontWindow);
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #4
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x69
	lsl r1, r1, #2
	add r4, r0, r1
	add r1, #0x44
	add r0, r4, r1
	bl FontWindowAnimator__ProcessWindowAnim
	mov r0, #0x7a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__IsFinishedAnimating
	cmp r0, #0
	beq _0216F076
	mov r0, #0x7a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__SetWindowOpen
	ldrh r1, [r4, #8]
	ldr r0, =0x0000FFFF
	cmp r1, r0
	beq _0216F054
	mov r0, #0x49
	lsl r0, r0, #2
	strh r1, [r4, #0xa]
	add r0, r4, r0
	mov r1, #0x40
	bl FontAnimator__EnableFlags
	mov r0, #0x49
	lsl r0, r0, #2
	ldrh r1, [r4, #0xa]
	add r0, r4, r0
	bl FontAnimator__SetMsgSequence
	mov r0, #0x49
	lsl r0, r0, #2
	ldr r1, =TimeAttackMessageWindow__FontCallback
	add r0, r4, r0
	mov r2, r4
	bl FontAnimator__SetCallback
	mov r0, #0x49
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #1
	mov r2, #0
	bl FontAnimator__InitStartPos
	mov r0, #0x49
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0
	bl FontAnimator__GetDialogLineCount
	mov r1, r0
	lsl r2, r1, #4
	lsr r1, r2, #0x1f
	add r1, r2, r1
	asr r2, r1, #1
	mov r1, #0x48
	mov r0, #0x49
	sub r1, r1, r2
	lsl r0, r0, #2
	lsl r1, r1, #0x10
	add r0, r4, r0
	asr r1, r1, #0x10
	bl FontAnimator__AdvanceLine
	ldr r0, =TimeAttackMessageWindow__Main_LoadSequence
	bl SetCurrentTaskMainEvent
	b _0216F076
_0216F054:
	mov r0, #0x7a
	lsl r0, r0, #2
	mov r3, #0
	add r0, r4, r0
	mov r1, #4
	mov r2, #8
	str r3, [sp]
	bl FontWindowAnimator__InitAnimation
	mov r0, #0x7a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__StartAnimating
	ldr r0, =TimeAttackMessageWindow__Main_SequenceFinished
	bl SetCurrentTaskMainEvent
_0216F076:
	add r4, #0x74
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
// Loads the text, some characters a frame, and shows it whole.
NONMATCH_FUNC void TimeAttackMessageWindow__Main_LoadSequence(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work             = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    TimeAttackMessageWindow *message = &work->message;

    FontAnimator__LoadCharacters(&message->fontAnimator, TEXT_LOAD_COUNT);

    if (FontAnimator__IsEndOfLine(&message->fontAnimator))
    {
        FontAnimator__DisableFlags(&message->fontAnimator, FONTANIMATOR_FLAG_DISABLE_DRAW);

        if (message->hasNextMark)
        {
            if ((message->aniNextMark.flags & ANIMATOR_FLAG_DISABLE_DRAW) != 0)
            {
                message->aniNextMark.flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
                AnimatorSprite__SetAnimation(&message->aniNextMark, 0);
                AnimatorSprite__ProcessAnimationFast(&message->aniNextMark);
            }
        }
        else
        {
            message->aniNextMark.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        }

        SetCurrentTaskMainEvent(TimeAttackMessageWindow__Main_SetNextSequence);
    }

    FontWindow__PrepareSwapBuffer(&message->fontWindow);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x69
	lsl r1, r1, #2
	add r4, r0, r1
	sub r1, #0x80
	add r0, r4, r1
	mov r1, #0x20
	bl FontAnimator__LoadCharacters
	mov r0, #0x49
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontAnimator__IsEndOfLine
	cmp r0, #0
	beq _0216F104
	mov r0, #0x49
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0x40
	bl FontAnimator__DisableFlags
	mov r5, r4
	add r5, #0x10
	ldr r0, [r4, #0xc]
	ldr r1, [r5, #0x3c]
	cmp r0, #0
	beq _0216F0F8
	mov r0, #1
	tst r0, r1
	beq _0216F0FE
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
	b _0216F0FE
_0216F0F8:
	mov r0, #1
	orr r0, r1
	str r0, [r5, #0x3c]
_0216F0FE:
	ldr r0, =TimeAttackMessageWindow__Main_SetNextSequence
	bl SetCurrentTaskMainEvent
_0216F104:
	add r4, #0x74
	mov r0, r4
	bl FontWindow__PrepareSwapBuffer
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The message is on the screen: waits for another one, or for none.
NONMATCH_FUNC void TimeAttackMessageWindow__Main_SetNextSequence(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work             = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    TimeAttackMessageWindow *message = &work->message;

    AnimatorSprite__ProcessAnimationFast(&message->aniNextMark);

    if (message->nextMessage == MESSAGE_NONE)
    {
        FontAnimator__ClearPixels(&message->fontAnimator);
        FontWindowAnimator__InitAnimation(&message->windowAnimator, FONTWINDOWANIMATOR_ANIM_CLOSE_CENTER, WINDOW_OPEN_TIME, 0, 0);
        FontWindowAnimator__StartAnimating(&message->windowAnimator);
        message->hasNextMark = FALSE;
        message->aniNextMark.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        SetCurrentTaskMainEvent(TimeAttackMessageWindow__Main_SequenceFinished);
    }
    else if (message->message != message->nextMessage)
    {
        FontAnimator__EnableFlags(&message->fontAnimator, FONTANIMATOR_FLAG_DISABLE_DRAW);
        FontAnimator__ClearPixels(&message->fontAnimator);
        message->message = message->nextMessage;
        FontAnimator__SetMsgSequence(&message->fontAnimator, message->message);
        CenterText(message);
        message->hasNextMark = FALSE;
        SetCurrentTaskMainEvent(TimeAttackMessageWindow__Main_LoadSequence);
    }

    FontWindow__PrepareSwapBuffer(&message->fontWindow);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x69
	lsl r1, r1, #2
	add r4, r0, r1
	mov r5, r4
	add r5, #0x10
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldrh r1, [r4, #8]
	ldr r0, =0x0000FFFF
	cmp r1, r0
	bne _0216F178
	mov r0, #0x49
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontAnimator__ClearPixels
	mov r0, #0x7a
	lsl r0, r0, #2
	mov r3, #0
	add r0, r4, r0
	mov r1, #4
	mov r2, #8
	str r3, [sp]
	bl FontWindowAnimator__InitAnimation
	mov r0, #0x7a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__StartAnimating
	mov r0, #0
	str r0, [r4, #0xc]
	ldr r1, [r5, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r5, #0x3c]
	ldr r0, =TimeAttackMessageWindow__Main_SequenceFinished
	bl SetCurrentTaskMainEvent
	b _0216F1E2
_0216F178:
	ldrh r0, [r4, #0xa]
	cmp r0, r1
	beq _0216F1E2
	mov r0, #0x49
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0x40
	bl FontAnimator__EnableFlags
	mov r0, #0x49
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontAnimator__ClearPixels
	ldrh r1, [r4, #8]
	mov r0, #0x49
	lsl r0, r0, #2
	add r0, r4, r0
	strh r1, [r4, #0xa]
	bl FontAnimator__SetMsgSequence
	mov r0, #0x49
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #1
	mov r2, #0
	bl FontAnimator__InitStartPos
	mov r0, #0x49
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0
	bl FontAnimator__GetDialogLineCount
	mov r1, r0
	lsl r2, r1, #4
	lsr r1, r2, #0x1f
	add r1, r2, r1
	asr r2, r1, #1
	mov r1, #0x48
	mov r0, #0x49
	sub r1, r1, r2
	lsl r0, r0, #2
	lsl r1, r1, #0x10
	add r0, r4, r0
	asr r1, r1, #0x10
	bl FontAnimator__AdvanceLine
	mov r0, #0
	str r0, [r4, #0xc]
	ldr r0, =TimeAttackMessageWindow__Main_LoadSequence
	bl SetCurrentTaskMainEvent
_0216F1E2:
	add r4, #0x74
	mov r0, r4
	bl FontWindow__PrepareSwapBuffer
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The window closes.
NONMATCH_FUNC void TimeAttackMessageWindow__Main_SequenceFinished(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work             = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    TimeAttackMessageWindow *message = &work->message;

    FontWindowAnimator__ProcessWindowAnim(&message->windowAnimator);

    if (FontWindowAnimator__IsFinishedAnimating(&message->windowAnimator))
    {
        GX_SetVisiblePlane(GX_GetVisiblePlane() & ~GX_PLANEMASK_BG1);
        FontWindowAnimator__SetWindowOpen(&message->windowAnimator);
        SetCurrentTaskMainEvent(TimeAttackMessageWindow__Main1);
    }

    FontWindow__PrepareSwapBuffer(&message->fontWindow);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x69
	lsl r1, r1, #2
	add r4, r0, r1
	add r1, #0x44
	add r0, r4, r1
	bl FontWindowAnimator__ProcessWindowAnim
	mov r0, #0x7a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__IsFinishedAnimating
	cmp r0, #0
	beq _0216F250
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
	mov r0, #0x7a
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindowAnimator__SetWindowOpen
	ldr r0, =TimeAttackMessageWindow__Main1
	bl SetCurrentTaskMainEvent
_0216F250:
	add r4, #0x74
	mov r0, r4
	bl FontWindow__PrepareSwapBuffer
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the window, its text and the mark.
NONMATCH_FUNC void TimeAttackMessageWindow__Main2(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    FontWindowAnimator__Draw(&work->message.windowAnimator);
    FontAnimator__Draw(&work->message.fontAnimator);
    AnimatorSprite__DrawFrame(&work->message.aniNextMark);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x69
	lsl r1, r1, #2
	add r4, r0, r1
	add r1, #0x44
	add r0, r4, r1
	bl FontWindowAnimator__Draw
	mov r0, #0x49
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontAnimator__Draw
	add r4, #0x10
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// There is no title on the screen. Brings one when it is asked for.
NONMATCH_FUNC void TimeAttackMenuHeader__Main1(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work         = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    TimeAttackMenuHeader *header = &work->header;
    AnimatorSprite *aniTitle     = &header->aniTitle;

    if (header->title == TITLE_NONE)
        return;

    AnimatorSprite__SetAnimation(aniTitle, header->title);
    AnimatorSprite__ProcessAnimationFast(aniTitle);
    GXS_SetVisiblePlane(GXS_GetVisiblePlane() | GX_PLANEMASK_BG1);

    header->tweenTask =
        CreateTweenTask(&aniTitle->pos.y, TWEENTASK_VALUE_SHORT, TITLE_Y_HIDDEN, TITLE_Y, 0, TITLE_SLIDE_TIME, TweenValue, FLOAT_TO_FX32(1.0), TimeAttackMenuHeader__TweenCallback,
                        TimeAttackMenuHeader__Main_Visible, 0, PRIORITY_TWEEN, TASK_GROUP(0));
    SetCurrentTaskMainEvent(TimeAttackMenuHeader__Main_SlideIn);
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0x24
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x3f
	lsl r1, r1, #4
	add r4, r0, r1
	ldr r5, =0x00000A2C
	ldr r0, =0x0000FFFF
	ldrh r1, [r4, r5]
	cmp r1, r0
	beq _0216F318
	sub r5, #0x64
	add r0, r4, r5
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r2, =0x04001000
	mov r0, #0x1f
	ldr r1, [r2, #0]
	lsl r0, r0, #8
	and r0, r1
	lsr r3, r0, #8
	ldr r1, [r2, #0]
	ldr r0, =0xFFFFE0FF
	and r0, r1
	mov r1, #2
	orr r3, r1
	lsl r3, r3, #8
	orr r0, r3
	str r0, [r2]
	mov r0, #0
	str r0, [sp]
	mov r3, #0x10
	ldr r2, =TweenValue
	str r3, [sp, #4]
	str r2, [sp, #8]
	lsl r2, r3, #8
	str r2, [sp, #0xc]
	ldr r2, =TimeAttackMenuHeader__TweenCallback
	str r2, [sp, #0x10]
	ldr r2, =TimeAttackMenuHeader__Main_Visible
	str r2, [sp, #0x14]
	ldr r2, =0x00002061
	str r0, [sp, #0x18]
	str r2, [sp, #0x1c]
	str r0, [sp, #0x20]
	add r0, r4, r5
	add r0, #0xa
	mov r2, #0xd0
	bl CreateTweenTask
	mov r1, #0xa3
	lsl r1, r1, #4
	str r0, [r4, r1]
	ldr r0, =TimeAttackMenuHeader__Main_SlideIn
	bl SetCurrentTaskMainEvent
_0216F318:
	add sp, #0x24
	pop {r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The title comes in. TimeAttackMenuHeader__TweenCallback says when it is there.
NONMATCH_FUNC void TimeAttackMenuHeader__Main_SlideIn(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    AnimatorSprite__ProcessAnimationFast(&work->header.aniTitle);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00000DB8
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
// The title is on the screen. Changes it, or takes it out.
NONMATCH_FUNC void TimeAttackMenuHeader__Main_Visible(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work         = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    TimeAttackMenuHeader *header = &work->header;
    AnimatorSprite *aniTitle     = &header->aniTitle;

    if (header->title == TITLE_NONE)
    {
        AnimatorSprite__ProcessAnimationFast(aniTitle);
        header->tweenTask =
            CreateTweenTask(&aniTitle->pos.y, TWEENTASK_VALUE_SHORT, TITLE_Y, TITLE_Y_HIDDEN, 0, TITLE_SLIDE_TIME, TweenValue, -FLOAT_TO_FX32(1.0),
                            TimeAttackMenuHeader__TweenCallback, TimeAttackMenuHeader__Main1, 0, PRIORITY_TWEEN, TASK_GROUP(0));
        SetCurrentTaskMainEvent(TimeAttackMenuHeader__Main_SlideOut);
    }
    else if (aniTitle->animID != header->title)
    {
        AnimatorSprite__SetAnimation(aniTitle, header->title);
    }

    AnimatorSprite__ProcessAnimationFast(aniTitle);
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0x24
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x3f
	lsl r1, r1, #4
	add r4, r0, r1
	ldr r5, =0x00000A2C
	ldr r0, =0x0000FFFF
	ldrh r1, [r4, r5]
	cmp r1, r0
	bne _0216F3C6
	sub r5, #0x64
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0
	str r0, [sp]
	mov r2, #0x10
	ldr r1, =TweenValue
	str r2, [sp, #4]
	str r1, [sp, #8]
	ldr r1, =0xFFFFF000
	mov r3, #0xd0
	str r1, [sp, #0xc]
	ldr r1, =TimeAttackMenuHeader__TweenCallback
	str r1, [sp, #0x10]
	ldr r1, =TimeAttackMenuHeader__Main1
	str r1, [sp, #0x14]
	ldr r1, =0x00002061
	str r0, [sp, #0x18]
	str r1, [sp, #0x1c]
	str r0, [sp, #0x20]
	add r0, r4, r5
	add r0, #0xa
	mov r1, #2
	bl CreateTweenTask
	mov r1, #0xa3
	lsl r1, r1, #4
	str r0, [r4, r1]
	ldr r0, =TimeAttackMenuHeader__Main_SlideOut
	bl SetCurrentTaskMainEvent
	b _0216F3D8
_0216F3C6:
	mov r0, r5
	sub r0, #0x58
	ldrh r0, [r4, r0]
	cmp r0, r1
	beq _0216F3D8
	sub r5, #0x64
	add r0, r4, r5
	bl AnimatorSprite__SetAnimation
_0216F3D8:
	ldr r0, =0x000009C8
	mov r1, #0
	add r0, r4, r0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add sp, #0x24
	pop {r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The title goes out.
NONMATCH_FUNC void TimeAttackMenuHeader__Main_SlideOut(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    AnimatorSprite__ProcessAnimationFast(&work->header.aniTitle);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00000DB8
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
// The list, and the title with its frame.
NONMATCH_FUNC void TimeAttackMenuHeader__Main2(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    MenuButtonList__Process(&work->header.list);
    MenuButtonList__Draw(&work->header.list);
    AnimatorSprite__DrawFrame(&work->header.aniTitle);

    if ((work->header.flags & HEADER_FLAG_NO_SCROLL) == 0)
        ScrollHeader(work);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x3f
	lsl r1, r1, #4
	add r4, r0, r1
	mov r0, r4
	add r0, #8
	bl MenuButtonList__Process
	mov r0, r4
	add r0, #8
	bl MenuButtonList__Draw
	ldr r0, =0x000009C8
	add r5, r4, r0
	mov r0, r5
	bl AnimatorSprite__DrawFrame
	ldr r0, =0x00000A2E
	ldrh r1, [r4, r0]
	mov r0, #1
	tst r0, r1
	bne _0216F478
	mov r0, #8
	ldrsh r0, [r5, r0]
	ldr r1, =renderCoreGFXControlB
	sub r0, #0x22
	strh r0, [r1, #4]
	mov r0, #0xa
	ldrsh r2, [r5, r0]
	mov r0, #0x10
	sub r0, r0, r2
	strh r0, [r1, #6]
_0216F478:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The back button. It has a slide, whose two ends are the same place.
NONMATCH_FUNC void TimeAttackBackButton__Main1(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work         = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);
    TimeAttackBackButton *button = &work->backButton;

    TouchField__Process(&button->touchField);

    if (button->callback != NULL)
    {
        button->animator.flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
        if (button->timer < BACK_BUTTON_SLIDE_TIME)
            button->timer++;
    }
    else
    {
        button->animator.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        if (button->timer != 0)
            button->timer--;
    }

    button->animator.pos.y = TweenValue(BACK_BUTTON_Y, BACK_BUTTON_Y, (s16)(FX32_FROM_WHOLE(button->timer) / BACK_BUTTON_SLIDE_TIME), FLOAT_TO_FX32(1.0));
    AnimatorSprite__ProcessAnimationFast(&button->animator);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	add r4, #0xdc
	mov r0, r4
	mov r5, r4
	add r0, #0x14
	add r5, #0x64
	bl TouchField__Process
	ldr r0, [r4, #0xc]
	ldr r1, [r5, #0x3c]
	cmp r0, #0
	beq _0216F4C0
	mov r0, #1
	bic r1, r0
	str r1, [r5, #0x3c]
	ldrh r0, [r4, #8]
	cmp r0, #0x10
	bhs _0216F4D0
	add r0, r0, #1
	strh r0, [r4, #8]
	b _0216F4D0
_0216F4C0:
	mov r0, #1
	orr r0, r1
	str r0, [r5, #0x3c]
	ldrh r0, [r4, #8]
	cmp r0, #0
	beq _0216F4D0
	sub r0, r0, #1
	strh r0, [r4, #8]
_0216F4D0:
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
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws it.
NONMATCH_FUNC void TimeAttackBackButton__Main2(void)
{
#ifdef NON_MATCHING
    TimeAttackMenu *work = TaskGetWork(TimeAttackMenu__Singleton, TimeAttackMenu);

    AnimatorSprite__DrawFrame(&work->backButton.animator);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =TimeAttackMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #5
	lsl r1, r1, #6
	add r0, r0, r1
	bl AnimatorSprite__DrawFrame
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
