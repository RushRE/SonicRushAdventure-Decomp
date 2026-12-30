#ifndef RUSH_VSMENU_H
#define RUSH_VSMENU_H

#include <menu/vsRecordsMenu.h>
#include <menu/vsSubMenus.h>
#include <menu/menuButtonList.h>
#include <game/graphics/sprite.h>
#include <game/input/touchField.h>
#include <game/save/saveManager.h>
#include <game/system/task.h>
#include <game/text/fontAnimator.h>
#include <game/text/fontWindow.h>
#include <game/text/fontWindowAnimator.h>
#include <game/util/confirmDialog.h>

// The versus menu: wireless play, DS download play, Nintendo Wi-Fi Connection and the records of the matches.

// --------------------
// CONSTANTS
// --------------------

#define VSMENU_TITLE_NONE   0xFFFF
#define VSMENU_MESSAGE_NONE 0xFFFF

// the tasks of the menu and of its parts
#define VSMENU_PRIORITY(value)          (TASK_PRIORITY_UPDATE_LIST_START + (value))
#define VSMENU_PRIORITY_MAIN            VSMENU_PRIORITY(0x2001)
#define VSMENU_PRIORITY_HEADER          VSMENU_PRIORITY(0x2042)
#define VSMENU_PRIORITY_BACKBUTTON      VSMENU_PRIORITY(0x2043)
#define VSMENU_PRIORITY_MESSAGE         VSMENU_PRIORITY(0x2045)
#define VSMENU_PRIORITY_BACKGROUND      VSMENU_PRIORITY(0x2046)
#define VSMENU_PRIORITY_HEADER_DRAW     VSMENU_PRIORITY(0x2082)
#define VSMENU_PRIORITY_BACKBUTTON_DRAW VSMENU_PRIORITY(0x2083)
#define VSMENU_PRIORITY_MESSAGE_DRAW    VSMENU_PRIORITY(0x2085)

// VSMenuBackground__Create
#define VSMENU_BACKGROUND_ENGINE_A    (1 << 0)
#define VSMENU_BACKGROUND_ENGINE_B    (1 << 1)
#define VSMENU_BACKGROUND_BOTH        (VSMENU_BACKGROUND_ENGINE_A | VSMENU_BACKGROUND_ENGINE_B)
#define VSMENU_BACKGROUND_CREATE_TASK 0x80000000

// --------------------
// ENUMS
// --------------------

// the title at the top: animations of the sprite of titles
enum VSMenuTitle_
{
    VSMENU_TITLE_TOP          = 0,
    VSMENU_TITLE_FRIENDS      = 2,
    VSMENU_TITLE_WIFI         = 4,
    VSMENU_TITLE_LOBBY        = 5,
    VSMENU_TITLE_ROSTER       = 7,
    VSMENU_TITLE_OWN_CODE     = 9,
    VSMENU_TITLE_RECORDS      = 0xA,
    VSMENU_TITLE_MODE         = 0xB,
    VSMENU_TITLE_NO_FRIENDS   = 0xC,
    VSMENU_TITLE_WIRELESS     = 0xF,
    VSMENU_TITLE_RACE         = 0x11,
    VSMENU_TITLE_RING_BATTLE  = 0x12,
};

// the messages of the menu; most are of Nintendo Wi-Fi Connection
enum VSMenuMessage_
{
    VSMENU_MESSAGE_SAVING_SETTINGS  = 0,
    VSMENU_MESSAGE_BUTTON_WIRELESS  = 2,
    VSMENU_MESSAGE_NO_FRIENDS       = 0x1B,
    VSMENU_MESSAGE_NETWORK_NOTICE   = 0x1C, //? shown when VSRoomManager__InitNetwork says no; the player goes on after it
    VSMENU_MESSAGE_ASK_CONNECT      = 0x1D,
    VSMENU_MESSAGE_ASK_NEW_PROFILE  = 0x1E,
    VSMENU_MESSAGE_PROFILE_SAVED    = 0x1F,
    VSMENU_MESSAGE_OTHER_CONSOLE    = 0x20,
    VSMENU_MESSAGE_ASK_ERASE        = 0x21,
    VSMENU_MESSAGE_ASK_ERASE_AGAIN  = 0x22,
    VSMENU_MESSAGE_CONNECTING       = 0x23,
    VSMENU_MESSAGE_LOGIN_FAILED     = 0x24,
    VSMENU_MESSAGE_ASK_DISCONNECT   = 0x25,
    VSMENU_MESSAGE_DISCONNECTING    = 0x26,
    VSMENU_MESSAGE_FRIENDS_SAVED    = 0x27,
    VSMENU_MESSAGE_ERASE_WARNING    = 0x28,
    VSMENU_MESSAGE_ASK_SETTINGS     = 0x29,
    VSMENU_MESSAGE_REMATCH_REFUSED  = 0x44,
};

// --------------------
// STRUCTS
// --------------------

typedef struct VSMenuHeader_
{
    Task *tasks[2];
    u16 title;      // the one asked for
    u16 shownTitle;
    u16 timer;
    fx32 titleScale; // its height, as it opens and closes
    AnimatorSprite animators[3];
    BOOL visible;
} VSMenuHeader;

typedef struct VSMenuBackButton_
{
    Task *tasks[2];
    u16 timer;
    void (*callback)(void *context); // NULL: the button is not there
    void *context;
    TouchField touchField;
    TouchArea touchArea;
    AnimatorSprite animator;
} VSMenuBackButton;

typedef struct VSMenuBackground_
{
    Task *task;
    u32 unused;
    s16 scroll; // the fraction of a pixel not scrolled yet
    u32 engines; // the engines that scroll
} VSMenuBackground;

typedef struct VSMenuNetworkMessage_
{
    Task *tasks[2];
    BOOL fontMode; // never written: the font is loaded again every time
    u16 message;      // the one asked for
    u16 shownMessage;
    BOOL showWaitIcon;
    AnimatorSprite waitIcon;
    FontWindow fontWindow;
    FontAnimator fontAnimator;
    FontWindowAnimator windowAnimator;
} VSMenuNetworkMessage;

typedef struct VSMenu_
{
    u32 unused;
    void *archiveLang;
    void *archiveLanguage;
    void *mpcText;
    void *archiveCommon;
    void *sprText;
    void *sprButtonShadow;
    void *sprButtonCursor;
    void *sprWirelessIcons;
    void *sprWiFiIcons;
    void *sprBackButton;
    void *sprWaitIcon;
    VSMenuHeader header;
    VSMenuBackButton backButton;
    VSMenuBackground background;
    VSMenuNetworkMessage networkMessage;
    u8 unused49C[0x918 - 0x49C];
    VSConnectionMenu *connectionMenu;
    MenuButtonList buttonList;
    VSFriendListMenu friendList;
    ConfirmDialog confirmDialog;
    VSRegisterFriendCodeMenu registerFriendCode;
    VSViewFriendCodeMenu viewFriendCode;
    VSRecordsMenuHandle records;
    SaveGameSaveManager saveWorker;
    BOOL isNewProfile;
} VSMenu;

// --------------------
// VARIABLES
// --------------------

extern Task *VSMenu__Singleton;

// --------------------
// FUNCTIONS
// --------------------

// used outside the menu
void VSMenu__Create(void);
void VSMenu__Func_21667F0(u16 title); // sets the title at the top
void VSMenu__SetNetworkMessageSequence(u16 seq);
BOOL VSMenu__CheckNetworkMessageMain(void);
FontWindow *VSMenu__GetFontWindow(void);
void VSMenu__SetTouchCallback(TouchAreaCallback callback, void *userData);
TouchAreaResponseFlags VSMenu__GetUnknownTouchResponseFlags(void);

// the menu's own, across its three files
void VSMenu__SetHeaderVisible(BOOL visible);
void VSMenu__SetBackgroundScroll(u32 engines);
TouchField *VSMenu__GetUnknownTouchField(void);
ConfirmButtons *VSMenu__GetYesNoButton(void);
void VSMenu__Destructor(Task *task);
void VSMenu__ChangeEvent(s32 id);
void VSMenu__LoadAssets(Task *task);
void VSMenu__Destroy(Task *task);
void VSMenu__LoadMenuAssets(void);
void VSMenu__ReleaseMenuAssets(void);

void VSMenuHeader__Create(void);
void VSMenuHeader__Destroy(void);
void VSMenuHeader__Main_Idle(void);
void VSMenuHeader__Main_OpenTitle(void);
void VSMenuHeader__Main_ShowTitle(void);
void VSMenuHeader__Main_CloseTitle(void);
void VSMenuHeader__Main_Draw(void);

void VSMenuBackButton__Create(void);
void VSMenuBackButton__Destroy(void);
void VSMenuBackButton__TouchCallback(TouchAreaResponse *response, TouchArea *area, void *userData);
void VSMenuBackButton__Main_Update(void);
void VSMenuBackButton__Main_Draw(void);

void VSMenuBackground__Create(u32 flags);
void VSMenuBackground__UpdateMain(u32 planes);
void VSMenuBackground__UpdateSub(u32 planes);
void VSMenuBackground__Destroy(void);
void VSMenuBackground__Main(void);
void VSMenuBackground__VBlankCallback(void);

void VSMenuNetworkMessage__Init(void);
void VSMenuNetworkMessage__Release(void);
void VSMenuNetworkMessage__Create(BOOL createTasks);
void VSMenuNetworkMessage__InitFontWindow(BOOL fontMode);
void VSMenuNetworkMessage__MessageCallback(u32 type, FontAnimator *animator, void *context);
void VSMenuNetworkMessage__Main_Idle(void);
void VSMenuNetworkMessage__Main_StartOpening(void);
void VSMenuNetworkMessage__Main_Opening(void);
void VSMenuNetworkMessage__Main_Print(void);
void VSMenuNetworkMessage__Main_Shown(void);
void VSMenuNetworkMessage__Main_Closing(void);
void VSMenuNetworkMessage__Main_Draw(void);

void VSMenu__InitButtonList(void);
void VSMenu__ReleaseButtonList(void);
void VSMenu__ButtonListCallback(MenuButtonListEvent event, MenuButtonList *list, void *arg);
void VSMenu__ButtonCallback(MenuButtonEvent event, MenuButton *button, void *arg);
void VSMenu__CancelButtonList(MenuButtonList *list);
void VSMenu__BackToHub(void);
void VSMenu__ReleaseSubMenus(void);
void VSMenu__LoadSubMenus(void);

void VSMenu__Main_OpenTopMenu(void);
void VSMenu__Main_OpenWiFiMenu(void);
void VSMenu__Main_OpenFriendMenu(void);
void VSMenu__Main_ChooseButton(void);
void VSMenu__Main_GotoHubMenu(void);
void VSMenu__Main_LeaveMenu(void);
void VSMenu__Main_OpenRecords(void);
void VSMenu__Main_AwaitRecords(void);
void VSMenu__Main_OpenWirelessMenu(void);
void VSMenu__Main_OpenHostModeMenu(void);
void VSMenu__Main_HostRace(void);
void VSMenu__Main_HostRingBattle(void);
void VSMenu__Main_SearchRooms(void);
void VSMenu__Main_AwaitWirelessMatch(void);
void VSMenu__Main_OpenDownloadPlayModeMenu(void);
void VSMenu__Main_DownloadPlayRace(void);
void VSMenu__Main_DownloadPlayRingBattle(void);
void VSMenu__Main_AwaitDownloadPlayMatch(void);
void VSMenu__Main_StartWiFi(void);
void VSMenu__Main_AskConnect(void);
void VSMenu__Main_AwaitConnectAnswer(void);
void VSMenu__Main_AwaitLogin(void);
void VSMenu__Main_AwaitLoginFailedOK(void);
void VSMenu__Main_AwaitNewProfileAnswer(void);
void VSMenu__Main_AwaitOtherConsoleOK(void);
void VSMenu__Main_AwaitNetworkNoticeOK(void);
void VSMenu__Main_AwaitEraseProfileAnswer(void);
void VSMenu__Main_AwaitEraseWarningOK(void);
void VSMenu__Main_AwaitEraseConfirmAnswer(void);
void VSMenu__Main_SaveNewProfile(void);
void VSMenu__Main_AwaitProfileSavedOK(void);
void VSMenu__Main_SaveFailed(void);
void VSMenu__Main_AwaitSaveFailedDisconnect(void);
void VSMenu__Main_OpenLobbyMenu(void);
void VSMenu__Main_OpenAnyoneModeMenu(void);
void VSMenu__Main_AnyoneRace(void);
void VSMenu__Main_AnyoneRingBattle(void);
void VSMenu__Main_OpenFriendModeMenu(void);
void VSMenu__Main_FriendRace(void);
void VSMenu__Main_FriendRingBattle(void);
void VSMenu__Main_AwaitNoFriendsOK(void);
void VSMenu__Main_AwaitOnlineMatch(void);
void VSMenu__Main_AskDisconnect(void);
void VSMenu__Main_AwaitDisconnectAnswer(void);
void VSMenu__Main_Disconnect(void);
void VSMenu__Main_AwaitDisconnect(void);
void VSMenu__Main_AwaitFriendListSavedOK(void);
void VSMenu__Main_DisconnectAfterError(void);
void VSMenu__Main_OpenFriendRoster(void);
void VSMenu__Main_AwaitFriendRoster(void);
void VSMenu__Main_SaveFriendRoster(void);
void VSMenu__Main_FadeToRegisterFriend(void);
void VSMenu__Main_OpenRegisterFriend(void);
void VSMenu__Main_AwaitRegisterFriend(void);
void VSMenu__Main_SaveNewFriend(void);
void VSMenu__Main_RestoreScreen(void);
void VSMenu__Main_AwaitRestoreFade(void);
void VSMenu__Main_OpenOwnFriendCode(void);
void VSMenu__Main_AwaitOwnFriendCode(void);
void VSMenu__Main_RematchRefused(void);
void VSMenu__Main_AwaitRefusedMessage(void);
void VSMenu__Main_AwaitRefusedOK(void);
void VSMenu__Main_AskWiFiSettings(void);
void VSMenu__Main_AwaitWiFiSettingsAnswer(void);
void VSMenu__Main_ShowSaving(void);
void VSMenu__Main_SaveForWiFiSettings(void);
void VSMenu__Main_AwaitSaveForWiFiSettings(void);
void VSMenu__Main_GotoWiFiSettings(void);
void VSMenu__Main_AwaitSettingsNoticeOK(void);
void VSMenu__Main_LeaveForWiFiSettings(void);
void VSMenu__Main_FadeToNetworkError(void);
void VSMenu__Main_LeaveForNetworkError(void);
void VSMenu__Main_FadeToSaveError(void);
void VSMenu__Main_LeaveForSaveError(void);

#endif // !RUSH_VSMENU_H
