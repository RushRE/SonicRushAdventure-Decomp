#include <menu/mainMenu.h>
#include <menu/characterSelectMenu.h>
#include <menu/menuBackground.h>
#include <menu/stageSelectMenu.h>
#include <game/audio/audioSystem.h>
#include <game/audio/sysSound.h>
#include <game/file/archiveFile.h>
#include <game/file/binaryBundle.h>
#include <game/file/fileUnknown.h>
#include <game/file/fsRequest.h>
#include <game/game/gameState.h>
#include <game/graphics/background.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/sprite.h>
#include <game/graphics/vramSystem.h>
#include <game/input/padInput.h>
#include <game/input/touchField.h>
#include <game/input/touchInput.h>
#include <game/math/interpolate.h>
#include <game/object/objData.h>
#include <game/save/saveGame.h>
#include <game/save/saveManager.h>
#include <game/system/allocator.h>
#include <game/system/sysEvent.h>
#include <game/system/task.h>
#include <game/system/threadWorker.h>
#include <game/text/fontAnimator.h>
#include <game/text/fontWindow.h>
#include <game/text/fontWindowAnimator.h>
#include <seaMap/navTails.h>
#include <seaMap/seaMapView.h>

// The main menu: the list of where to go (stages, sea chart, save, collection), the collection of materials, emeralds and
// medals, and the menus it opens (stage select, character select, sea chart)

extern void LoadSpriteButtonCursorSprite(void);
extern void LoadSpriteButtonTouchpadSprite(void);
extern void ReleaseSpriteButtonCursorSprite(void);
extern void ReleaseSpriteButtonTouchpadSprite(void);

// --------------------
// CONSTANTS
// --------------------

#define OPTION_COUNT   4 // lines of a list
#define OPTION_KINDS   6 // of which these many exist
#define OPTION_NONE    7
#define TOUCHED_NONE   0xFFFF
#define MESSAGE_NONE   0xFFFF
#define STAGE_NONE     46
#define SYSEVENT_NONE  7

#define TAB_COUNT      3
#define MATERIAL_KINDS 9
#define EMERALD_ROWS   2 // chaos and sol
#define EMERALD_COUNT  7
#define MEDAL_COUNT    14
#define TEXT_NO_ITEM   0x25
#define TEXT_CHAOS     9
#define TEXT_MEDAL     0x17

#define SAVE_DONE_TIME 120
#define NAVTAILS_TIME  180
#define TRACK_FADE     12
#define THREAD_PRIO    22
#define THREAD_STACK   0x800
#define CURVE_EASE     0x2000
#define SLIDE_TIME     16
#define OPTION_TIME    12
#define HUB_START_FROM_MENU 1 // what the hub does when the menu goes back to it

// system sounds
#define SFX_WINDOW 4 // the window of the text opens
#define SFX_OPEN   7 // a list or another menu opens
#define RING_MAX       999999
#define RING_NONE      0xFFFFFFFF
#define ITEM_MAX       99
#define HIDDEN_COLOR   0x1CE7

#define ANI_FLAG_PALETTE_LOAD 0x40 //? with DISABLE_PALETTES cleared, the palette is written to the buffer

#define VRAM_CLEAR_OFFSET 0x1600
#define VRAM_CLEAR_SIZE   0x1A00

// --------------------
// ENUMS
// --------------------

enum MainMenuExit_
{
    MAINMENU_EXIT_TITLE,
    MAINMENU_EXIT_STAGE,
    MAINMENU_EXIT_STAGE_2,
    MAINMENU_EXIT_3, // the music is kept
    MAINMENU_EXIT_SEAMAP,
    MAINMENU_EXIT_SAVE_FAILED,
    MAINMENU_EXIT_COUNT,
};

enum MainMenuTab_
{
    TAB_MATERIALS,
    TAB_EMERALDS,
    TAB_MEDALS,
};

// flags of an option of a list
enum MainMenuOptionFlags_
{
    OPTION_CLOSES_MENU  = 1 << 0, // the whole menu leaves, not only the options
    OPTION_FADES_SCREEN = 1 << 1,
    OPTION_FADES_OTHER  = 1 << 2,
    OPTION_FADES_MUSIC  = 1 << 3,
};

// --------------------
// STRUCTS
// --------------------

typedef struct MainMenuList_
{
    u16 option[OPTION_COUNT]; // OPTION_NONE for an empty line
    u16 flags[OPTION_COUNT];  // MainMenuOptionFlags_
    u16 backFlags;            // the flags of going back, as the flags of a line past the last one
    u16 title;
    u16 canGoBack;
    u16 message; // what Tails says, MESSAGE_NONE for nothing
} MainMenuList;

typedef struct MainMenuSprites_
{
    AnimatorSprite aniText[OPTION_KINDS];
    AnimatorSprite aniOption[OPTION_KINDS];
    AnimatorSprite aniHighlight;
    AnimatorSprite aniCursor;
    AnimatorSprite aniBack;
    AnimatorSprite aniHeadingEdge;
    AnimatorSprite aniHeading;
    AnimatorSprite aniTab;
    AnimatorSprite aniTabFrame;
    AnimatorSprite aniTabArrow;
    AnimatorSprite aniBorder;
    AnimatorSprite aniDigit[2][10]; // small and big
    AnimatorSprite aniItemFrame;
    AnimatorSprite aniItemCursor;
    AnimatorSprite aniRing;
    AnimatorSprite aniMaterial[MATERIAL_KINDS];
    AnimatorSprite aniEmerald[EMERALD_ROWS][EMERALD_COUNT];
    AnimatorSprite aniMedal[MEDAL_COUNT];
    AnimatorSprite aniShoulderL;
    AnimatorSprite aniShoulderR;
    AnimatorSprite aniItemEmpty;
} MainMenuSprites;

typedef struct MainMenu_ MainMenu;
typedef void (*MainMenuState)(MainMenu *work);

struct MainMenu_
{
    BOOL useEngineB;
    void *archive;
    void *archiveLang; // in the player's language
    void *sprTab;
    void *fontFile;
    BOOL hidden; // another menu has the screen
    BOOL openStageSelect;
    MenuBackground menuBackground;
    BOOL drawMenuBackground;
    StageSelectMenuAssets *stageSelect;
    CharacterSelectMenuAssets *characterSelect;
    u16 stage; // the one under the cursor of the stage select
    FontWindow fontWindow;
    s32 nextExit;
    s16 otherBrightness;
    s32 listTimer;
    const MainMenuList *list;
    s32 cursorTimer;
    u16 selection;
    u16 touched;
    MainMenuState listState;
    TouchField touchField;
    TouchArea backArea;
    BOOL backAreaAdded;
    MainMenuSprites sprites;
    s32 stateTimer;
    s16 brightness;
    s32 tab;
    u16 cursor[TAB_COUNT];
    s32 animTimer;
    s32 windowStep;
    Background background;
    FontWindowAnimator windowAnimator;
    FontAnimator fontAnimator;
    u16 *palette[TAB_COUNT];
    MainMenuState state;
    s32 saveTimer;
    Thread thread;
    SaveGameSaveManager saveWorker;
    s32 memoryPriority;
};

// --------------------
// VARIABLES
// --------------------

// the animations of the names of the tabs
static const u16 MainMenu__tabAnims[5] = { 27, 28, 29, 30, 31 };

static const u16 MainMenu__titleAnims[OPTION_KINDS] = { 0, 1, 3, 4, 6, 5 };

static const u16 MainMenu__optionAnims[OPTION_KINDS] = { 7, 10, 13, 16, 19, 22 };

// with the sea chart
static const MainMenuList MainMenu__mainList = { { 5, 0, 1, 2 }, { 1, 11, 0, 1 }, 7, 0, 1, 1 };

// before it
static const MainMenuList MainMenu__firstList = { { 7, 1, 2, 7 }, { 0, 0, 1, 0 }, 7, 0, 1, 1 };

// whether to save
static const MainMenuList MainMenu__saveList = { { 7, 3, 4, 7 }, { 0, 0, 0, 0 }, 0, 2, 1, 65535 };

// the mission that gives each medal
static const u16 MainMenu__MissionForMedal[MEDAL_COUNT] = { 2, 7, 13, 17, 23, 27, 33, 37, 43, 48, 53, 57, 63, 67 };

// what Tails says about the zone of each stage
static const u16 MainMenu__stageMessages[STAGE_NONE] = { 10, 10, 19, 10, 11, 11, 11, 12, 12, 20, 12, 13, 13, 13, 14, 14, 14, 15, 15, 21, 15, 16, 16, 16, 18, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 0 };

static const char *MainMenu__archivePath    = "narc/vi_pa_lz7.narc";
static const char *MainMenu__langBundlePath = "bb/vi_pa.bb";
static const char *MainMenu__tabBundlePath  = "bb/dmas.bb";
static const char *MainMenu__fontPath       = "fnt/font_all.fnt";

// --------------------
// FUNCTION DECLS
// --------------------

static void MainMenu__Init(MainMenu *work);
static void MainMenu__InitAssets(MainMenu *work);
static void MainMenu__Start(MainMenu *work);
static void MainMenu__LoadArchives(MainMenu *work);
static void MainMenu__Release(MainMenu *work);
static void MainMenu__ResetExit(MainMenu *work);
static void MainMenu__SetExit(MainMenu *work, s32 exit);
static void MainMenu__ChangeSysEvent(s32 exit);
static void MainMenu__InitDisplay(MainMenu *work);
static void MainMenu__ResetDisplay(void);
static void MainMenu__SetupDisplay(MainMenu *work);
static void MainMenu__SetPlaneVisible(MainMenu *work, s32 plane, BOOL visible);
static void MainMenu__FadeInOther(MainMenu *work);
static void MainMenu__ReleaseNothing(MainMenu *work);
static void MainMenu__ProcessOtherBrightness(MainMenu *work);
static void MainMenu__SetOtherBrightness(MainMenu *work, s16 brightness);
static BOOL MainMenu__IsOtherBrightnessDone(MainMenu *work);
static void MainMenu__InitScreen(MainMenu *work);
static void MainMenu__ReleaseScreen(MainMenu *work);
static BOOL MainMenu__Process(MainMenu *work);
static void MainMenu__SetState(MainMenu *work, MainMenuState state);
static void MainMenu__SetBrightness(MainMenu *work, s16 brightness);
static BOOL MainMenu__IsBrightnessDone(MainMenu *work);
static void MainMenu__SetListPosition(MainMenu *work, s32 x, s32 y);
static u16 MainMenu__GetTouchedOption(MainMenu *work, BOOL pushed);
static void MainMenu__InitSprites(MainMenu *work);
static void MainMenu__LoadItemSprites(MainMenu *work);
static void MainMenu__ReleaseSprites(MainMenu *work);
static void MainMenu__ResetAnimations(MainMenu *work);
static void MainMenu__DrawBackground(MainMenu *work);
static void MainMenu__State_WaitReload(MainMenu *work);
static void MainMenu__State_WaitReloadFromMap(MainMenu *work);
static void MainMenu__ReloadSprites(MainMenu *work);
static void MainMenu__SetList(MainMenu *work, BOOL slide, u16 selection, const MainMenuList *list);
static void MainMenu__ProcessList(MainMenu *work);
static BOOL MainMenu__IsListDone(MainMenu *work);
static u16 MainMenu__GetSelection(MainMenu *work);
static void MainMenu__ListState_Open(MainMenu *work);
static void MainMenu__ListState_OpenOptions(MainMenu *work);
static void MainMenu__ListState_Select(MainMenu *work);
static void MainMenu__ListState_Decided(MainMenu *work);
static void MainMenu__ListState_CloseOptions(MainMenu *work);
static void MainMenu__ListState_CloseMenu(MainMenu *work);
static void MainMenu__ListState_Fade(MainMenu *work);
static BOOL MainMenu__DrawOptionsIn(MainMenu *work, s32 time);
static BOOL MainMenu__DrawOptionsOut(MainMenu *work, s32 time);
static void MainMenu__DrawOptions(MainMenu *work, s32 chosenAnim);
static void MainMenu__State_List(MainMenu *work);
static const MainMenuList *MainMenu__GetMainList(void);
static void MainMenu__State_ConfirmSave(MainMenu *work);
static void MainMenu__State_Save(MainMenu *work);
static void MainMenu__State_WaitSave(MainMenu *work);
static void MainMenu__PlayDecideSfx(void);
static void MainMenu__State_SaveDone(MainMenu *work);
static void MainMenu__State_SaveFailed(MainMenu *work);
static void MainMenu__State_InitCollection(MainMenu *work);
static void MainMenu__State_OpenCollection(MainMenu *work);
static void MainMenu__State_Collection(MainMenu *work);
static void MainMenu__State_CloseCollection(MainMenu *work);
static void MainMenu__State_LeaveCollection(MainMenu *work);
static u16 MainMenu__GetMessageSequence(MainMenu *work);
static BOOL MainMenu__AnimHeadingIn(MainMenu *work, u32 time);
static BOOL MainMenu__AnimHeadingOut(MainMenu *work, u32 time);
static BOOL MainMenu__AnimRingsIn(MainMenu *work, u32 time);
static BOOL MainMenu__AnimRingsOut(MainMenu *work, u32 time);
static BOOL MainMenu__AnimTabsIn(MainMenu *work, u32 time);
static BOOL MainMenu__AnimTabsOut(MainMenu *work, u32 time);
static BOOL MainMenu__AnimWindowOpen(MainMenu *work, u32 time);
static BOOL MainMenu__AnimWindowClose(MainMenu *work, u32 time);
static BOOL MainMenu__AnimBorderIn(MainMenu *work, u32 time);
static BOOL MainMenu__AnimBorderOut(MainMenu *work, u32 time);
static BOOL MainMenu__AnimBackIn(MainMenu *work, u32 time);
static BOOL MainMenu__AnimBackOut(MainMenu *work, u32 time);
static void MainMenu__DrawTitle(MainMenu *work, s32 title, s32 x, s32 y);
static void MainMenu__DrawOption(MainMenu *work, s32 option, s32 anim, s32 x, s32 y, BOOL restart, BOOL pressed);
static void MainMenu__DrawCursor(MainMenu *work, s32 line, BOOL restart);
static void MainMenu__DrawBackButton(MainMenu *work, s16 x, s16 y, BOOL held);
static void MainMenu__DrawMaterials(MainMenu *work, s32 cursor, BOOL moved);
static void MainMenu__DrawEmeralds(MainMenu *work, s32 cursor, BOOL moved);
static void MainMenu__DrawMedals(MainMenu *work, s32 cursor, BOOL moved);
static void MainMenu__DrawHeading(MainMenu *work, s16 x, s16 y);
static void MainMenu__DrawTabs(MainMenu *work, s32 tab, s32 x, s32 y, BOOL arrows);
static void MainMenu__DrawRingCount(MainMenu *work, s16 x, s16 y, u32 count);
static void MainMenu__DrawBorder(MainMenu *work, s16 x, s16 y);
static void MainMenu__DrawSmallDigit(MainMenu *work, s32 x, s32 y, u8 digit);
static void MainMenu__DrawBigDigit(MainMenu *work, s32 x, s32 y, u8 digit);
static u16 MainMenu__GetTouchedMaterial(void);
static u16 MainMenu__GetTouchedGridItem(void);
static BOOL MainMenu__IsTabLeftTouched(MainMenu *work);
static BOOL MainMenu__IsTabRightTouched(MainMenu *work);
static void MainMenu__InitBackTouchArea(MainMenu *work);
static void MainMenu__SetBackArea(MainMenu *work, BOOL enabled);
static BOOL MainMenu__IsBackHeld(MainMenu *work);
static BOOL MainMenu__IsBackTapped(MainMenu *work);
static void MainMenu__ReleaseNothing2(MainMenu *work);
static void MainMenu__State_OpenSeaMap(MainMenu *work);
static void MainMenu__State_SeaMap(MainMenu *work);
static void MainMenu__State_CloseSeaMap(MainMenu *work);
static void MainMenu__State_OpenStageSelect(MainMenu *work);
static void MainMenu__State_StageSelect(MainMenu *work);
static void MainMenu__State_StageSelectDone(MainMenu *work);
static void MainMenu__State_OpenCharacterSelect(MainMenu *work);
static void MainMenu__State_CharacterSelect(MainMenu *work);
static void MainMenu__State_CharacterSelectDone(MainMenu *work);
static void MainMenu__Main(void);
static void MainMenu__Main_Start(void);
static void MainMenu__Main_Active(void);
static void MainMenu__Main_Exit(void);
static void MainMenu__Destructor(Task *task);
static void MainMenu__DarkenMaterials(u16 *palette);
static void MainMenu__DarkenChaosEmeralds(u16 *palette);
static void MainMenu__DarkenSolEmeralds(u16 *palette);
static void MainMenu__DarkenMedals(u16 *palette);
static BOOL MainMenu__HasMaterial(u16 material);
static u32 MainMenu__GetMaterialCount(u16 material);
static BOOL MainMenu__HasChaosEmerald(u16 emerald);
static BOOL MainMenu__HasSolEmerald(u16 emerald);
static BOOL MainMenu__HasMedal(u16 medal);
static BOOL MainMenu__IsCharacterSelectUnlocked(void);
static BOOL MainMenu__IsSeaMapUnlocked(void);
static u32 MainMenu__GetRingCount(void);
static BOOL MainMenu__CheckItemUnlocked(s32 tab);

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
// Creates the main menu
NONMATCH_FUNC void MainMenu__Create(void)
{
#ifdef NON_MATCHING
    SaveGame__GsExit(0);

    Task *task     = TaskCreate(MainMenu__Main, MainMenu__Destructor, TASK_FLAG_NONE, 0, 0, TASK_GROUP(0), MainMenu);
    MainMenu *work = TaskGetWork(task, MainMenu);
    MIi_CpuClear32(0, work, sizeof(*work));

    work->memoryPriority = (reg_MI_EXMEMCNT & 0x8000) >> 15;
    reg_MI_EXMEMCNT |= 0x8000;

    //? field_54 tells the menu where to start: 0 at its list, 1 in the stage select; it is put back to 0
    switch (gameState.saveFile.field_54)
    {
        case 0:
            gameState.stageID        = 0;
            gameState.characterID[0] = 0;
            work->openStageSelect    = FALSE;
            break;

        case 1:
            work->openStageSelect = TRUE;
            break;
    }
    gameState.saveFile.field_54 = 0;

    MainMenu__Init(work);
    LoadSysSoundVillage();
    PlaySysVillageTrack(FALSE);
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0xc
	mov r0, #0
	bl SaveGame__GsExit
	mov r2, #0
	str r2, [sp]
	ldr r0, =0x00002614
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =MainMenu__Main
	ldr r1, =MainMenu__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x00002614
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear32
	ldr r0, =0x04000204
	ldrh r2, [r0, #0]
	lsr r1, r0, #0xb
	and r1, r2
	asr r2, r1, #0xf
	ldr r1, =0x00002610
	str r2, [r4, r1]
	ldrh r2, [r0, #0]
	lsr r1, r0, #0xb
	orr r1, r2
	strh r1, [r0]
	ldr r0, =gameState+0x00000140
	ldrh r0, [r0, #0x14]
	cmp r0, #0
	beq _021529B2
	cmp r0, #1
	beq _021529BE
	b _021529C2
_021529B2:
	ldr r0, =gameState
	mov r1, #0
	strh r1, [r0, #0x28]
	str r1, [r0, #4]
	str r1, [r4, #0x18]
	b _021529C2
_021529BE:
	mov r0, #1
	str r0, [r4, #0x18]
_021529C2:
	ldr r0, =gameState+0x00000140
	mov r1, #0
	strh r1, [r0, #0x14]
	mov r0, r4
	bl MainMenu__Init
	bl LoadSysSoundVillage
	mov r0, #0
	bl PlaySysVillageTrack
	add sp, #0xc
	pop {r3, r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the screen and starts to load the files in a thread
NONMATCH_FUNC void MainMenu__Init(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenu__ResetExit(work);
    MainMenu__InitDisplay(work);
    CARD_SetThreadPriority(20);
    InitThreadWorker(&work->thread, THREAD_STACK);
    CreateThreadWorker(&work->thread, (ThreadFunc)MainMenu__InitAssets, work, THREAD_PRIO);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl MainMenu__ResetExit
	mov r0, r4
	bl MainMenu__InitDisplay
	mov r0, #0x14
	bl CARD_SetThreadPriority
	ldr r0, =0x00002468
	mov r1, #2
	add r0, r4, r0
	lsl r1, r1, #0xa
	bl InitThreadWorker
	ldr r0, =0x00002468
	ldr r1, =MainMenu__InitAssets
	add r0, r4, r0
	mov r2, r4
	mov r3, #0x16
	bl CreateThreadWorker
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The thread that loads the files
NONMATCH_FUNC void MainMenu__InitAssets(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenu__LoadArchives(work);
    FontWindow__Init(&work->fontWindow);
    FontWindow__LoadFromMemory(&work->fontWindow, work->fontFile, TRUE);
    FontWindow__LoadWinSimple(&work->fontWindow);
    FontWindowAnimator__Init(&work->windowAnimator);
    FontAnimator__Init(&work->fontAnimator);
    MenuBackground__LoadOne(&work->menuBackground, work->useEngineB, 0);
    work->drawMenuBackground = TRUE;
    work->stageSelect        = StageSelectMenu__LoadAssets();
    work->characterSelect    = CharacterSelectMenu__LoadAssets();
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl MainMenu__LoadArchives
	mov r0, r4
	add r0, #0xd8
	bl FontWindow__Init
	mov r0, r4
	ldr r1, [r4, #0x10]
	add r0, #0xd8
	mov r2, #1
	bl FontWindow__LoadFromMemory
	mov r0, r4
	add r0, #0xd8
	bl FontWindow__LoadWinSimple
	ldr r0, =0x0000232C
	add r0, r4, r0
	bl FontWindowAnimator__Init
	ldr r0, =0x00002390
	add r0, r4, r0
	bl FontAnimator__Init
	mov r0, r4
	ldr r1, [r4, #0]
	add r0, #0x1c
	mov r2, #0
	bl MenuBackground__LoadOne
	mov r0, r4
	mov r1, #1
	add r0, #0xc8
	str r1, [r0]
	bl StageSelectMenu__LoadAssets
	mov r1, r4
	add r1, #0xcc
	str r0, [r1]
	bl CharacterSelectMenu__LoadAssets
	add r4, #0xd0
	str r0, [r4]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The files are loaded: puts the menu on the screen
NONMATCH_FUNC void MainMenu__Start(MainMenu *work)
{
#ifdef NON_MATCHING
    ResetTouchInput();
    MainMenu__FadeInOther(work);
    MainMenu__InitScreen(work);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl ResetTouchInput
	mov r0, r4
	bl MainMenu__FadeInOther
	mov r0, r4
	bl MainMenu__InitScreen
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads the files of the menu
NONMATCH_FUNC void MainMenu__LoadArchives(MainMenu *work)
{
#ifdef NON_MATCHING
    u32 language;

    work->archive = ArchiveFileUnknown__LoadFile(MainMenu__archivePath, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER);

    switch (GetGameLanguage())
    {
        case OS_LANGUAGE_JAPANESE:
            language = 0;
            break;

        case OS_LANGUAGE_ENGLISH:
            language = 1;
            break;

        case OS_LANGUAGE_FRENCH:
            language = 2;
            break;

        case OS_LANGUAGE_GERMAN:
            language = 3;
            break;

        case OS_LANGUAGE_ITALIAN:
            language = 4;
            break;

        case OS_LANGUAGE_SPANISH:
            language = 5;
            break;

        default:
            language = 0;
            break;
    }

    void *compressed  = ReadFileFromBundle(MainMenu__langBundlePath, language, BINARYBUNDLE_AUTO_ALLOC_TAIL);
    work->archiveLang = HeapAllocHead(HEAP_USER, MI_GetUncompressedSize(compressed));
    RenderCore_CPUCopyCompressed(compressed, work->archiveLang);
    HeapFree(HEAP_USER, compressed);

    work->sprTab   = ReadFileFromBundle(MainMenu__tabBundlePath, 0, BINARYBUNDLE_AUTO_ALLOC_HEAD);
    work->fontFile = FSRequestFileSync(MainMenu__fontPath, FSREQ_AUTO_ALLOC_HEAD);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r4, r0
	ldr r0, =MainMenu__archivePath
	mov r1, #0
	ldr r0, [r0, #0]
	bl ArchiveFileUnknown__LoadFile
	str r0, [r4, #4]
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _02152AE6
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02152AD2:
	.hword _02152ADE - _02152AD2 - 2
	.hword _02152ADE - _02152AD2 - 2
	.hword _02152ADE - _02152AD2 - 2
	.hword _02152ADE - _02152AD2 - 2
	.hword _02152ADE - _02152AD2 - 2
	.hword _02152ADE - _02152AD2 - 2
_02152ADE:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	b _02152AE8
_02152AE6:
	mov r0, #1
_02152AE8:
	cmp r0, #5
	bhi _02152B1C
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02152AF8:
	.hword _02152B04 - _02152AF8 - 2
	.hword _02152B08 - _02152AF8 - 2
	.hword _02152B0C - _02152AF8 - 2
	.hword _02152B10 - _02152AF8 - 2
	.hword _02152B14 - _02152AF8 - 2
	.hword _02152B18 - _02152AF8 - 2
_02152B04:
	mov r1, #0
	b _02152B1E
_02152B08:
	mov r1, #1
	b _02152B1E
_02152B0C:
	mov r1, #2
	b _02152B1E
_02152B10:
	mov r1, #3
	b _02152B1E
_02152B14:
	mov r1, #4
	b _02152B1E
_02152B18:
	mov r1, #5
	b _02152B1E
_02152B1C:
	mov r1, #0
_02152B1E:
	ldr r0, =MainMenu__archivePath
	mov r2, #0
	ldr r0, [r0, #4]
	mvn r2, r2
	bl ReadFileFromBundle
	mov r5, r0
	ldr r0, [r5, #0]
	lsr r0, r0, #8
	bl _AllocHeadHEAP_USER
	str r0, [r4, #8]
	ldr r1, [r4, #8]
	mov r0, r5
	bl RenderCore_CPUCopyCompressed
	mov r0, r5
	bl _FreeHEAP_USER
	ldr r0, =MainMenu__archivePath
	mov r1, #0
	ldr r0, [r0, #8]
	mov r2, r1
	bl ReadFileFromBundle
	str r0, [r4, #0xc]
	ldr r0, =MainMenu__archivePath
	mov r1, #0
	ldr r0, [r0, #0xc]
	bl FSRequestFileSync
	str r0, [r4, #0x10]
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases everything, when the task ends
NONMATCH_FUNC void MainMenu__Release(MainMenu *work)
{
#ifdef NON_MATCHING
    if (!IsThreadWorkerFinished(&work->thread))
        JoinThreadWorker(&work->thread);
    ReleaseThreadWorker(&work->thread);

    if (work->characterSelect != NULL)
    {
        CharacterSelectMenu__ReleaseAssets(work->characterSelect);
        work->characterSelect = NULL;
    }

    if (work->stageSelect != NULL)
    {
        StageSelectMenu__ReleaseAssets(work->stageSelect);
        work->stageSelect = NULL;
    }

    MainMenu__ReleaseScreen(work);
    MainMenu__ReleaseNothing(work);
    MenuBackground__Release(&work->menuBackground);

    if (work->fontFile != NULL)
    {
        HeapFree(HEAP_USER, work->fontFile);
        work->fontFile = NULL;
    }

    if (work->sprTab != NULL)
    {
        HeapFree(HEAP_USER, work->sprTab);
        work->sprTab = NULL;
    }

    if (work->archiveLang != NULL)
    {
        HeapFree(HEAP_USER, work->archiveLang);
        work->archiveLang = NULL;
    }

    if (work->archive != NULL)
    {
        HeapFree(HEAP_USER, work->archive);
        work->archive = NULL;
    }

    FontWindowAnimator__Release(&work->windowAnimator);
    FontAnimator__Release(&work->fontAnimator);
    FontWindow__Release(&work->fontWindow);
    CARD_SetThreadPriority(4);

    // only 0 and 1 are priorities
    if (work->memoryPriority != 1 && work->memoryPriority != 0)
        work->memoryPriority = 0;
    reg_MI_EXMEMCNT = (reg_MI_EXMEMCNT & ~0x8000) | (work->memoryPriority << 15);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =0x00002468
	add r0, r4, r0
	bl IsThreadWorkerFinished
	cmp r0, #0
	bne _02152B7C
	ldr r0, =0x00002468
	add r0, r4, r0
	bl JoinThreadWorker
_02152B7C:
	ldr r0, =0x00002468
	add r0, r4, r0
	bl ReleaseThreadWorker
	mov r0, r4
	add r0, #0xd0
	ldr r0, [r0, #0]
	cmp r0, #0
	beq _02152B9A
	bl CharacterSelectMenu__ReleaseAssets
	mov r0, r4
	mov r1, #0
	add r0, #0xd0
	str r1, [r0]
_02152B9A:
	mov r0, r4
	add r0, #0xcc
	ldr r0, [r0, #0]
	cmp r0, #0
	beq _02152BB0
	bl StageSelectMenu__ReleaseAssets
	mov r0, r4
	mov r1, #0
	add r0, #0xcc
	str r1, [r0]
_02152BB0:
	mov r0, r4
	bl MainMenu__ReleaseScreen
	mov r0, r4
	bl MainMenu__ReleaseNothing
	mov r0, r4
	add r0, #0x1c
	bl MenuBackground__Release
	ldr r0, [r4, #0x10]
	cmp r0, #0
	beq _02152BD2
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0x10]
_02152BD2:
	ldr r0, [r4, #0xc]
	cmp r0, #0
	beq _02152BE0
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0xc]
_02152BE0:
	ldr r0, [r4, #8]
	cmp r0, #0
	beq _02152BEE
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #8]
_02152BEE:
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _02152BFC
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #4]
_02152BFC:
	ldr r0, =0x0000232C
	add r0, r4, r0
	bl FontWindowAnimator__Release
	ldr r0, =0x00002390
	add r0, r4, r0
	bl FontAnimator__Release
	mov r0, r4
	add r0, #0xd8
	bl FontWindow__Release
	mov r0, #4
	bl CARD_SetThreadPriority
	ldr r0, =0x00002610
	ldr r1, [r4, r0]
	cmp r1, #1
	beq _02152C2A
	cmp r1, #0
	beq _02152C2A
	mov r1, #0
	str r1, [r4, r0]
_02152C2A:
	ldr r2, =0x04000204
	ldr r0, =0x00002610
	ldrh r1, [r2, #0]
	ldr r3, [r4, r0]
	ldr r0, =0xFFFF7FFF
	and r1, r0
	lsl r0, r3, #0xf
	orr r0, r1
	strh r0, [r2]
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// No exit has been chosen
NONMATCH_FUNC void MainMenu__ResetExit(MainMenu *work)
{
#ifdef NON_MATCHING
    work->nextExit = SYSEVENT_NONE;
#else
    // clang-format off
	mov r1, #0x62
	mov r2, #7
	lsl r1, r1, #2
	str r2, [r0, r1]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Chooses where the menu leads when it ends
NONMATCH_FUNC void MainMenu__SetExit(MainMenu *work, s32 exit)
{
#ifdef NON_MATCHING
    work->nextExit = exit;
#else
    // clang-format off
	mov r2, #0x62
	lsl r2, r2, #2
	str r1, [r0, r2]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Goes to the event that was chosen
NONMATCH_FUNC void MainMenu__ChangeSysEvent(s32 exit)
{
#ifdef NON_MATCHING
    if (exit >= MAINMENU_EXIT_COUNT)
        exit = MAINMENU_EXIT_TITLE;

    if (exit == MAINMENU_EXIT_3)
        gameState.talk.state.hubStartAction = HUB_START_FROM_MENU;

    RequestSysEventChange((s16)exit);
    NextSysEvent();
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #6
	blt _02152C74
	mov r0, #0
_02152C74:
	cmp r0, #3
	bne _02152C7E
	ldr r1, =gameState+0x000000C0
	mov r2, #1
	strb r2, [r1, #0x1c]
_02152C7E:
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	bl RequestSysEventChange
	bl NextSysEvent
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The first set up of the screen
NONMATCH_FUNC void MainMenu__InitDisplay(MainMenu *work)
{
#ifdef NON_MATCHING
    work->useEngineB = FALSE;
    MainMenu__ResetDisplay();
    MainMenu__SetupDisplay(work);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r0, #0
	str r0, [r4]
	bl MainMenu__ResetDisplay
	mov r0, r4
	bl MainMenu__SetupDisplay
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Clears the scroll, the priorities and the visible layers of both engines
NONMATCH_FUNC void MainMenu__ResetDisplay(void)
{
#ifdef NON_MATCHING
    u32 engine;
    u32 i;

    VRAMSystem__Init(GX_VRAM_LCDC_NONE);
    VRAMSystem__SetupBGExtPalBank(GX_VRAM_BGEXTPLTT_NONE);
    VRAMSystem__SetupBGExtPalBank(GX_VRAM_BGEXTPLTT_NONE);
    VRAMSystem__SetupSubBGExtPalBank(GX_VRAM_SUB_BGEXTPLTT_NONE);

    for (engine = 0; engine < 2; engine++)
    {
        for (i = 0; i < 4; i++)
        {
            VRAMSystem__GFXControl[engine]->bgPosition[i].x = 0;
            VRAMSystem__GFXControl[engine]->bgPosition[i].y = 0;
        }
    }

    G2_SetBG0Priority(0);
    G2_SetBG1Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(3);
    GX_SetVisiblePlane(GX_PLANEMASK_NONE);

    G2S_SetBG0Priority(0);
    G2S_SetBG1Priority(1);
    G2S_SetBG2Priority(2);
    G2S_SetBG3Priority(3);
    GXS_SetVisiblePlane(GX_PLANEMASK_NONE);

    renderCurrentDisplay = GX_DISP_SELECT_SUB_MAIN;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r0, #0
	bl VRAMSystem__Init
	mov r0, #0
	bl VRAMSystem__SetupBGExtPalBank
	mov r0, #0
	bl VRAMSystem__SetupBGExtPalBank
	mov r0, #0
	bl VRAMSystem__SetupSubBGExtPalBank
	mov r2, #0
	ldr r4, =VRAMSystem__GFXControl
	mov r1, r2
	mov r0, r2
_02152CC6:
	mov r3, r0
	mov r5, r0
_02152CCA:
	ldr r6, [r4, #0]
	add r3, r3, #1
	strh r1, [r6, r5]
	ldr r6, [r4, #0]
	add r6, r6, r5
	add r5, r5, #4
	strh r1, [r6, #2]
	cmp r3, #4
	blt _02152CCA
	add r2, r2, #1
	add r4, r4, #4
	cmp r2, #2
	blt _02152CC6
	ldr r0, =0x04000008
	mov r4, #3
	ldrh r2, [r0, #0]
	bic r2, r4
	strh r2, [r0]
	ldrh r3, [r0, #2]
	mov r2, #1
	bic r3, r4
	orr r3, r2
	strh r3, [r0, #2]
	ldrh r5, [r0, #4]
	mov r3, #2
	bic r5, r4
	orr r5, r3
	strh r5, [r0, #4]
	ldrh r6, [r0, #6]
	mov r5, #3
	bic r6, r4
	orr r6, r5
	strh r6, [r0, #6]
	sub r0, #8
	ldr r7, [r0, #0]
	ldr r6, =0xFFFFE0FF
	and r7, r6
	str r7, [r0]
	ldr r0, =0x04001008
	ldrh r7, [r0, #0]
	bic r7, r4
	strh r7, [r0]
	ldrh r7, [r0, #2]
	bic r7, r4
	orr r2, r7
	strh r2, [r0, #2]
	ldrh r2, [r0, #4]
	bic r2, r4
	orr r2, r3
	strh r2, [r0, #4]
	ldrh r2, [r0, #6]
	bic r2, r4
	orr r2, r5
	strh r2, [r0, #6]
	sub r0, #8
	ldr r2, [r0, #0]
	and r2, r6
	str r2, [r0]
	ldr r0, =renderCurrentDisplay
	str r1, [r0]
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the layers and the sprites of the engine of the menu
NONMATCH_FUNC void MainMenu__SetupDisplay(MainMenu *work)
{
#ifdef NON_MATCHING
    reg_GX_POWCNT = (reg_GX_POWCNT & ~0x20E) | 0x20E;
    reg_GX_POWCNT &= ~0xC;

    if (work->useEngineB == GRAPHICS_ENGINE_A)
    {
        GX_SetVisiblePlane(GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
        VRAMSystem__SetupOBJBank(GX_VRAM_OBJ_128_B, GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_BMP_1D_128K, 0, 0x400);
        reg_GX_DISPCNT &= ~REG_GX_DISPCNT_BGSCREENOFFSET_MASK;
        reg_GX_DISPCNT &= ~REG_GX_DISPCNT_BGCHAROFFSET_MASK;
        GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
        G2_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3800, GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
        G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000, GX_BG_CHARBASE_0x0c000, GX_BG_EXTPLTT_01);
        G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_512x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000, GX_BG_CHARBASE_0x08000);
        G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x18000);
        G2_SetBG0Priority(0);
        G2_SetBG1Priority(1);
        G2_SetBG2Priority(2);
        G2_SetBG3Priority(3);
        GX_SetVisiblePlane(GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
    }
    else
    {
        GXS_SetVisiblePlane(GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
        VRAMSystem__SetupSubOBJBank(GX_VRAM_SUB_OBJ_128_D, GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_BMP_1D_128K, 0, 0x400);
        GXS_SetGraphicsMode(GX_BGMODE_0);
        G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3800, GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
        G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000, GX_BG_CHARBASE_0x0c000, GX_BG_EXTPLTT_01);
        G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_512x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000, GX_BG_CHARBASE_0x08000);
        G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x18000);
        G2S_SetBG0Priority(0);
        G2S_SetBG1Priority(1);
        G2S_SetBG2Priority(2);
        G2S_SetBG3Priority(3);
        GXS_SetVisiblePlane(GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
    }
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #4
	ldr r1, =0x04000304
	ldr r2, =0xFFFFFDF1
	ldrh r3, [r1, #0]
	and r3, r2
	ldr r2, =0x0000020E
	orr r2, r3
	strh r2, [r1]
	ldrh r3, [r1, #0]
	mov r2, #0xc
	bic r3, r2
	strh r3, [r1]
	ldr r0, [r0, #0]
	cmp r0, #0
	ldr r0, =0xFFFFE0FF
	bne _02152E24
	lsl r3, r1, #0x18
	ldr r2, [r3, #0]
	and r2, r0
	mov r0, #6
	lsl r0, r0, #0xa
	orr r0, r2
	str r0, [r3]
	lsr r0, r1, #0x10
	str r0, [sp]
	ldr r1, =0x00200010
	mov r0, #2
	mov r2, #0x40
	mov r3, #0
	bl VRAMSystem__SetupOBJBank
	mov r2, #1
	lsl r2, r2, #0x1a
	ldr r1, [r2, #0]
	ldr r0, =0xC7FFFFFF
	and r1, r0
	str r1, [r2]
	ldr r1, [r2, #0]
	asr r0, r0, #3
	and r0, r1
	str r0, [r2]
	mov r1, #0
	mov r0, #1
	mov r2, r1
	bl GX_SetGraphicsMode
	ldr r0, =0x04000008
	mov r2, #0x43
	ldrh r1, [r0, #0]
	add sp, #4
	mov r3, r1
	mov r1, #0x71
	and r3, r2
	lsl r1, r1, #4
	orr r1, r3
	strh r1, [r0]
	ldrh r1, [r0, #2]
	mov r3, r1
	ldr r1, =0x0000060C
	and r3, r2
	orr r1, r3
	strh r1, [r0, #2]
	ldrh r1, [r0, #4]
	mov r3, r1
	ldr r1, =0x0000C208
	and r3, r2
	orr r3, r1
	strh r3, [r0, #4]
	ldrh r3, [r0, #6]
	and r3, r2
	ldr r2, =0x00004018
	orr r2, r3
	strh r2, [r0, #6]
	ldrh r2, [r0, #0]
	mov r3, #3
	bic r2, r3
	strh r2, [r0]
	ldrh r4, [r0, #2]
	mov r2, #1
	bic r4, r3
	orr r2, r4
	strh r2, [r0, #2]
	ldrh r4, [r0, #4]
	mov r2, #2
	bic r4, r3
	orr r2, r4
	strh r2, [r0, #4]
	ldrh r4, [r0, #6]
	mov r2, #3
	bic r4, r3
	mov r3, r4
	orr r3, r2
	strh r3, [r0, #6]
	lsl r3, r1, #0x17
	ldr r1, [r3, #0]
	ldr r0, =0xFFFFE0FF
	and r1, r0
	lsl r0, r2, #0xb
	orr r0, r1
	str r0, [r3]
	pop {r3, r4, pc}
_02152E24:
	ldr r2, =0x04001000
	mov r3, #0
	ldr r1, [r2, #0]
	and r1, r0
	mov r0, #6
	lsl r0, r0, #0xa
	orr r0, r1
	str r0, [r2]
	lsr r0, r2, #0x10
	str r0, [sp]
	ldr r1, =0x00200010
	mov r0, #8
	mov r2, #0x40
	bl VRAMSystem__SetupSubOBJBank
	mov r0, #0
	bl GXS_SetGraphicsMode
	ldr r0, =0x04001008
	mov r2, #0x43
	ldrh r1, [r0, #0]
	mov r3, r1
	mov r1, #0x71
	and r3, r2
	lsl r1, r1, #4
	orr r1, r3
	strh r1, [r0]
	ldrh r1, [r0, #2]
	mov r3, r1
	ldr r1, =0x0000060C
	and r3, r2
	orr r1, r3
	strh r1, [r0, #2]
	ldrh r1, [r0, #4]
	mov r3, r1
	ldr r1, =0x0000C208
	and r3, r2
	orr r1, r3
	strh r1, [r0, #4]
	ldrh r1, [r0, #6]
	and r2, r1
	ldr r1, =0x00004018
	orr r1, r2
	strh r1, [r0, #6]
	ldrh r1, [r0, #0]
	mov r2, #3
	bic r1, r2
	strh r1, [r0]
	ldrh r3, [r0, #2]
	mov r1, #1
	bic r3, r2
	orr r1, r3
	strh r1, [r0, #2]
	ldrh r3, [r0, #4]
	mov r1, #2
	bic r3, r2
	orr r1, r3
	strh r1, [r0, #4]
	ldrh r3, [r0, #6]
	mov r1, #3
	bic r3, r2
	mov r2, r3
	orr r2, r1
	strh r2, [r0, #6]
	sub r0, #8
	ldr r3, [r0, #0]
	ldr r2, =0xFFFFE0FF
	lsl r1, r1, #0xb
	and r2, r3
	orr r1, r2
	str r1, [r0]
	add sp, #4
	pop {r3, r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Shows or hides a layer of the engine of the menu
NONMATCH_FUNC void MainMenu__SetPlaneVisible(MainMenu *work, s32 plane, BOOL visible)
{
#ifdef NON_MATCHING
    if (work->useEngineB == GRAPHICS_ENGINE_A)
    {
        if (visible)
            GX_SetVisiblePlane(GX_GetVisiblePlane() | (1 << plane));
        else
            GX_SetVisiblePlane(GX_GetVisiblePlane() & ~(1 << plane));
    }
    else
    {
        if (visible)
            GXS_SetVisiblePlane(GXS_GetVisiblePlane() | (1 << plane));
        else
            GXS_SetVisiblePlane(GXS_GetVisiblePlane() & ~(1 << plane));
    }
#else
    // clang-format off
	push {r3, r4}
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02152F40
	cmp r2, #0
	beq _02152F1A
	mov r0, #1
	lsl r0, r0, #0x1a
	mov r2, #0x1f
	ldr r3, [r0, #0]
	lsl r2, r2, #8
	and r2, r3
	lsr r4, r2, #8
	ldr r3, [r0, #0]
	ldr r2, =0xFFFFE0FF
	and r3, r2
	mov r2, #1
	lsl r2, r1
	mov r1, r2
	orr r1, r4
	lsl r1, r1, #8
	orr r1, r3
	str r1, [r0]
	pop {r3, r4}
	bx lr
_02152F1A:
	mov r2, #1
	lsl r2, r2, #0x1a
	ldr r3, [r2, #0]
	mov r0, #0x1f
	lsl r0, r0, #8
	and r0, r3
	lsr r3, r0, #8
	ldr r4, [r2, #0]
	ldr r0, =0xFFFFE0FF
	and r0, r4
	mov r4, #1
	lsl r4, r1
	mvn r1, r4
	and r1, r3
	lsl r1, r1, #8
	orr r0, r1
	str r0, [r2]
	pop {r3, r4}
	bx lr
_02152F40:
	cmp r2, #0
	beq _02152F68
	ldr r0, =0x04001000
	mov r2, #0x1f
	ldr r3, [r0, #0]
	lsl r2, r2, #8
	and r2, r3
	lsr r4, r2, #8
	ldr r3, [r0, #0]
	ldr r2, =0xFFFFE0FF
	and r3, r2
	mov r2, #1
	lsl r2, r1
	mov r1, r2
	orr r1, r4
	lsl r1, r1, #8
	orr r1, r3
	str r1, [r0]
	pop {r3, r4}
	bx lr
_02152F68:
	ldr r2, =0x04001000
	mov r0, #0x1f
	ldr r3, [r2, #0]
	lsl r0, r0, #8
	and r0, r3
	lsr r3, r0, #8
	ldr r4, [r2, #0]
	ldr r0, =0xFFFFE0FF
	and r0, r4
	mov r4, #1
	lsl r4, r1
	mvn r1, r4
	and r1, r3
	lsl r1, r1, #8
	orr r0, r1
	str r0, [r2]
	pop {r3, r4}
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Starts the screen of Tails, on the other engine
NONMATCH_FUNC void MainMenu__FadeInOther(MainMenu *work)
{
#ifdef NON_MATCHING
    u32 engine                  = work->useEngineB == GRAPHICS_ENGINE_A ? GRAPHICS_ENGINE_B : GRAPHICS_ENGINE_A;
    RenderCoreGFXControl *gfx   = VRAMSystem__GFXControl[engine];

    gfx->brightness = gfx->brightness > 0 ? 16 : -16;
    CreateNavTails(engine, 4, &work->fontWindow);
#else
    // clang-format off
	push {r4, lr}
	mov r2, r0
	ldr r0, [r2, #0]
	cmp r0, #0
	bne _02152FA2
	mov r0, #1
	b _02152FA4
_02152FA2:
	mov r0, #0
_02152FA4:
	ldr r1, =VRAMSystem__GFXControl
	lsl r3, r0, #2
	ldr r3, [r1, r3]
	mov r4, #0x58
	ldrsh r1, [r3, r4]
	cmp r1, #0
	bgt _02152FB6
	sub r4, #0x68
	b _02152FB8
_02152FB6:
	mov r4, #0x10
_02152FB8:
	add r3, #0x58
	mov r1, #4
	add r2, #0xd8
	strh r4, [r3]
	bl CreateNavTails
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Nothing to release here: empty in the game
NONMATCH_FUNC void MainMenu__ReleaseNothing(MainMenu *work)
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
// Fades the other engine towards its brightness, a step each frame
NONMATCH_FUNC void MainMenu__ProcessOtherBrightness(MainMenu *work)
{
#ifdef NON_MATCHING
    if (work->hidden)
        return;

    if (work->useEngineB == GRAPHICS_ENGINE_A)
    {
        s16 current = renderCoreGFXControlB.brightness;
        s32 target  = work->otherBrightness;

        if (target > current)
            renderCoreGFXControlB.brightness = current + 1;
        else if (target < current)
            renderCoreGFXControlB.brightness = current - 1;
    }
    else
    {
        s16 current = renderCoreGFXControlA.brightness;
        s32 target  = work->otherBrightness;

        if (target > current)
            renderCoreGFXControlA.brightness = current + 1;
        else if (target < current)
            renderCoreGFXControlA.brightness = current - 1;
    }
#else
    // clang-format off
	ldr r1, [r0, #0x14]
	cmp r1, #0
	bne _0215301A
	ldr r1, [r0, #0]
	cmp r1, #0
	bne _02152FFC
	ldr r2, =renderCoreGFXControlB+0x00000040
	mov r1, #0x18
	ldrsh r3, [r2, r1]
	mov r1, #0x63
	lsl r1, r1, #2
	ldrsh r0, [r0, r1]
	cmp r0, r3
	ble _02152FF2
	add r0, r3, #1
	strh r0, [r2, #0x18]
	bx lr
_02152FF2:
	cmp r0, r3
	bge _0215301A
	sub r0, r3, #1
	strh r0, [r2, #0x18]
	bx lr
_02152FFC:
	ldr r2, =renderCoreGFXControlA+0x00000040
	mov r1, #0x18
	ldrsh r3, [r2, r1]
	mov r1, #0x63
	lsl r1, r1, #2
	ldrsh r0, [r0, r1]
	cmp r0, r3
	ble _02153012
	add r0, r3, #1
	strh r0, [r2, #0x18]
	bx lr
_02153012:
	cmp r0, r3
	bge _0215301A
	sub r0, r3, #1
	strh r0, [r2, #0x18]
_0215301A:
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets the brightness that the other engine goes to
NONMATCH_FUNC void MainMenu__SetOtherBrightness(MainMenu *work, s16 brightness)
{
#ifdef NON_MATCHING
    work->otherBrightness = brightness;
#else
    // clang-format off
	mov r2, #0x63
	lsl r2, r2, #2
	strh r1, [r0, r2]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tells whether the other engine is at its brightness
NONMATCH_FUNC BOOL MainMenu__IsOtherBrightnessDone(MainMenu *work)
{
#ifdef NON_MATCHING
    if (work->useEngineB == GRAPHICS_ENGINE_A)
    {
        if (work->otherBrightness == VRAMSystem__GFXControl[GRAPHICS_ENGINE_B]->brightness)
            return TRUE;
    }
    else
    {
        if (work->otherBrightness == VRAMSystem__GFXControl[GRAPHICS_ENGINE_A]->brightness)
            return TRUE;
    }

    return FALSE;
#else
    // clang-format off
	ldr r1, [r0, #0]
	cmp r1, #0
	bne _02153048
	mov r1, #0x63
	lsl r1, r1, #2
	ldrsh r2, [r0, r1]
	ldr r0, =VRAMSystem__GFXControl
	ldr r1, [r0, #4]
	mov r0, #0x58
	ldrsh r0, [r1, r0]
	cmp r2, r0
	bne _0215305E
	mov r0, #1
	bx lr
_02153048:
	mov r1, #0x63
	lsl r1, r1, #2
	ldrsh r2, [r0, r1]
	ldr r0, =VRAMSystem__GFXControl
	ldr r1, [r0, #0]
	mov r0, #0x58
	ldrsh r0, [r1, r0]
	cmp r2, r0
	bne _0215305E
	mov r0, #1
	bx lr
_0215305E:
	mov r0, #0
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the list of the menu, its background and its sprites
NONMATCH_FUNC void MainMenu__InitScreen(MainMenu *work)
{
#ifdef NON_MATCHING
    RenderCoreGFXControl *gfx = VRAMSystem__GFXControl[work->useEngineB];

    gfx->brightness = gfx->brightness > 0 ? 16 : -16;
    MainMenu__SetBrightness(work, gfx->brightness);

    work->state = NULL;

    InitBackground(&work->background, FileUnknown__GetAOUFile(work->archive, 0), BACKGROUND_FLAG_NONE, work->useEngineB, BACKGROUND_2, 32, 24);

    work->palette[TAB_MATERIALS] = HeapAllocHead(HEAP_USER, 0x200);
    work->palette[TAB_EMERALDS]  = HeapAllocHead(HEAP_USER, 0x400);
    work->palette[TAB_MEDALS]    = HeapAllocHead(HEAP_USER, 0x200);

    MainMenu__InitBackTouchArea(work);
    MainMenu__InitSprites(work);
    MainMenu__LoadItemSprites(work);
    work->hidden = FALSE;

    MainMenu__SetList(work, TRUE, 0, MainMenu__GetMainList());
    MainMenu__SetState(work, MainMenu__State_List);

    if (MainMenu__IsSeaMapUnlocked() && work->openStageSelect)
        MainMenu__SetState(work, MainMenu__State_OpenStageSelect);

    gameState.saveFile.field_54 = 0;
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0xc
	mov r4, r0
	ldr r0, [r4, #0]
	lsl r1, r0, #2
	ldr r0, =VRAMSystem__GFXControl
	ldr r2, [r0, r1]
	mov r1, #0x58
	ldrsh r0, [r2, r1]
	cmp r0, #0
	bgt _02153082
	sub r1, #0x68
	b _02153084
_02153082:
	mov r1, #0x10
_02153084:
	add r2, #0x58
	mov r0, r4
	strh r1, [r2]
	bl MainMenu__SetBrightness
	ldr r0, =0x00002460
	mov r1, #0
	str r1, [r4, r0]
	ldr r0, [r4, #4]
	bl FileUnknown__GetAOUFile
	mov r1, r0
	mov r0, #2
	str r0, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	mov r0, #0x18
	str r0, [sp, #8]
	ldr r0, =0x000022E4
	ldr r3, [r4, #0]
	add r0, r4, r0
	mov r2, #0
	bl InitBackground
	mov r0, #2
	lsl r0, r0, #8
	bl _AllocHeadHEAP_USER
	ldr r1, =0x00002454
	str r0, [r4, r1]
	mov r0, #1
	lsl r0, r0, #0xa
	bl _AllocHeadHEAP_USER
	ldr r1, =0x00002458
	str r0, [r4, r1]
	mov r0, #2
	lsl r0, r0, #8
	bl _AllocHeadHEAP_USER
	ldr r1, =0x0000245C
	str r0, [r4, r1]
	mov r0, r4
	bl MainMenu__InitBackTouchArea
	mov r0, r4
	bl MainMenu__InitSprites
	mov r0, r4
	bl MainMenu__LoadItemSprites
	mov r0, #0
	str r0, [r4, #0x14]
	mov r0, r4
	bl MainMenu__GetMainList
	mov r3, r0
	mov r0, r4
	mov r1, #1
	mov r2, #0
	bl MainMenu__SetList
	ldr r1, =MainMenu__State_List
	mov r0, r4
	bl MainMenu__SetState
	bl MainMenu__IsSeaMapUnlocked
	cmp r0, #0
	beq _0215311E
	ldr r0, [r4, #0x18]
	cmp r0, #0
	beq _0215311E
	ldr r1, =MainMenu__State_OpenStageSelect
	mov r0, r4
	bl MainMenu__SetState
_0215311E:
	ldr r0, =gameState+0x00000140
	mov r1, #0
	strh r1, [r0, #0x14]
	add sp, #0xc
	pop {r3, r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases what MainMenu__InitScreen set up
NONMATCH_FUNC void MainMenu__ReleaseScreen(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenu__ReleaseNothing2(work);
    MainMenu__ReleaseSprites(work);

    if (work->palette[TAB_MATERIALS] != NULL)
    {
        HeapFree(HEAP_USER, work->palette[TAB_MATERIALS]);
        work->palette[TAB_MATERIALS] = NULL;
    }

    if (work->palette[TAB_EMERALDS] != NULL)
    {
        HeapFree(HEAP_USER, work->palette[TAB_EMERALDS]);
        work->palette[TAB_EMERALDS] = NULL;
    }

    if (work->palette[TAB_MEDALS] != NULL)
    {
        HeapFree(HEAP_USER, work->palette[TAB_MEDALS]);
        work->palette[TAB_MEDALS] = NULL;
    }

    FontWindowAnimator__Release(&work->windowAnimator);
    FontAnimator__Release(&work->fontAnimator);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl MainMenu__ReleaseNothing2
	mov r0, r4
	bl MainMenu__ReleaseSprites
	ldr r0, =0x00002454
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _0215316C
	bl _FreeHEAP_USER
	ldr r0, =0x00002454
	mov r1, #0
	str r1, [r4, r0]
_0215316C:
	ldr r0, =0x00002458
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _0215317E
	bl _FreeHEAP_USER
	ldr r0, =0x00002458
	mov r1, #0
	str r1, [r4, r0]
_0215317E:
	ldr r0, =0x0000245C
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _02153190
	bl _FreeHEAP_USER
	ldr r0, =0x0000245C
	mov r1, #0
	str r1, [r4, r0]
_02153190:
	ldr r0, =0x0000232C
	add r0, r4, r0
	bl FontWindowAnimator__Release
	ldr r0, =0x00002390
	add r0, r4, r0
	bl FontAnimator__Release
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// A frame of the menu; FALSE when it has ended
NONMATCH_FUNC BOOL MainMenu__Process(MainMenu *work)
{
#ifdef NON_MATCHING
    if (!work->hidden)
    {
        RenderCoreGFXControl *gfx = VRAMSystem__GFXControl[work->useEngineB];
        s16 current               = gfx->brightness;
        s16 target                = work->brightness;

        if (target > current)
            gfx->brightness = current + 1;
        else if (target < current)
            gfx->brightness = current - 1;
    }

    TouchField__Process(&work->touchField);

    if (work->drawMenuBackground)
        MenuBackground__Process(&work->menuBackground);

    MainMenuState state = work->state;
    if (state != NULL)
        state(work);

    if (state == work->state)
        work->stateTimer++;

    return work->state != NULL;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r4, r0
	ldr r0, [r4, #0x14]
	cmp r0, #0
	bne _021531E8
	ldr r0, [r4, #0]
	lsl r1, r0, #2
	ldr r0, =VRAMSystem__GFXControl
	ldr r0, [r0, r1]
	mov r1, #0x58
	ldrsh r2, [r0, r1]
	ldr r1, =0x000022CC
	ldrsh r1, [r4, r1]
	cmp r1, r2
	ble _021531DE
	add r1, r2, #1
	add r0, #0x58
	strh r1, [r0]
	b _021531E8
_021531DE:
	cmp r1, r2
	bge _021531E8
	sub r1, r2, #1
	add r0, #0x58
	strh r1, [r0]
_021531E8:
	mov r0, #0x69
	lsl r0, r0, #2
	add r0, r4, r0
	bl TouchField__Process
	mov r0, r4
	add r0, #0xc8
	ldr r0, [r0, #0]
	cmp r0, #0
	beq _02153204
	mov r0, r4
	add r0, #0x1c
	bl MenuBackground__Process
_02153204:
	ldr r0, =0x00002460
	ldr r5, [r4, r0]
	cmp r5, #0
	beq _02153210
	mov r0, r4
	blx r5
_02153210:
	ldr r0, =0x00002460
	ldr r0, [r4, r0]
	cmp r5, r0
	bne _02153220
	ldr r0, =0x000022C8
	ldr r1, [r4, r0]
	add r1, r1, #1
	str r1, [r4, r0]
_02153220:
	ldr r0, =0x00002460
	ldr r0, [r4, r0]
	cmp r0, #0
	bne _0215322C
	mov r0, #0
	pop {r3, r4, r5, pc}
_0215322C:
	mov r0, #1
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Goes on to another state, NULL to end
NONMATCH_FUNC void MainMenu__SetState(MainMenu *work, MainMenuState state)
{
#ifdef NON_MATCHING
    work->state      = state;
    work->stateTimer = 0;
#else
    // clang-format off
	ldr r2, =0x00002460
	str r1, [r0, r2]
	ldr r1, =0x000022C8
	mov r2, #0
	str r2, [r0, r1]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets the brightness that the engine of the menu goes to
NONMATCH_FUNC void MainMenu__SetBrightness(MainMenu *work, s16 brightness)
{
#ifdef NON_MATCHING
    work->brightness = brightness;
#else
    // clang-format off
	ldr r2, =0x000022CC
	strh r1, [r0, r2]
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tells whether the engine of the menu is at its brightness
NONMATCH_FUNC BOOL MainMenu__IsBrightnessDone(MainMenu *work)
{
#ifdef NON_MATCHING
    if (work->brightness == VRAMSystem__GFXControl[work->useEngineB]->brightness)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	ldr r1, =0x000022CC
	ldrsh r2, [r0, r1]
	ldr r0, [r0, #0]
	lsl r1, r0, #2
	ldr r0, =VRAMSystem__GFXControl
	ldr r1, [r0, r1]
	mov r0, #0x58
	ldrsh r0, [r1, r0]
	cmp r2, r0
	bne _02153278
	mov r0, #1
	bx lr
_02153278:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Puts the layer of the list at a place
NONMATCH_FUNC void MainMenu__SetListPosition(MainMenu *work, s32 x, s32 y)
{
#ifdef NON_MATCHING
    if (x < -256)
        x = -256;
    else if (x > 256)
        x = 256;

    if (y < -256)
        y = -256;
    else if (y > 256)
        y = 256;

    RenderCoreGFXControl *gfx = VRAMSystem__GFXControl[work->useEngineB];
    gfx->bgPosition[2].x      = -x;
    gfx->bgPosition[2].y      = -y;
#else
    // clang-format off
	push {r3, r4}
	mov r3, #0xff
	mvn r3, r3
	cmp r1, r3
	bge _02153292
	mov r1, r3
	b _0215329C
_02153292:
	mov r3, #1
	lsl r3, r3, #8
	cmp r1, r3
	ble _0215329C
	mov r1, r3
_0215329C:
	mov r3, #0xff
	mvn r3, r3
	cmp r2, r3
	bge _021532A8
	mov r2, r3
	b _021532B2
_021532A8:
	mov r3, #1
	lsl r3, r3, #8
	cmp r2, r3
	ble _021532B2
	mov r2, r3
_021532B2:
	ldr r0, [r0, #0]
	lsl r3, r0, #2
	ldr r0, =VRAMSystem__GFXControl
	ldr r3, [r0, r3]
	neg r0, r1
	mov r4, r3
	strh r0, [r3, #8]
	add r4, #8
	neg r0, r2
	strh r0, [r4, #2]
	pop {r3, r4}
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Gives the line of the list that the screen is touched on, TOUCHED_NONE for none
NONMATCH_FUNC u16 MainMenu__GetTouchedOption(MainMenu *work, BOOL pushed)
{
#ifdef NON_MATCHING
    u16 x;
    u16 y;
    u32 i;

    if (pushed)
    {
        if (!IsTouchInputEnabled() || (touchInput.flags & (1 << TOUCH_STATE_HAS_PUSH)) == 0)
            return TOUCHED_NONE;

        x = touchInput.push.x;
        y = touchInput.push.y;
    }
    else
    {
        if (!IsTouchInputEnabled() || (touchInput.flags & (1 << TOUCH_STATE_HAS_PULL)) == 0)
            return TOUCHED_NONE;

        x = touchInput.pull.x;
        y = touchInput.pull.y;
    }

    for (i = 0; i < OPTION_COUNT; i++)
    {
        u16 top = 56 + i * 28;
        if ((u32)(x - 48) < 160 && (u32)(y - top) < 24)
            return i;
    }

    return TOUCHED_NONE;
#else
    // clang-format off
	push {r4, lr}
	cmp r1, #0
	beq _021532F2
	bl IsTouchInputEnabled
	cmp r0, #0
	beq _021532E8
	ldr r1, =touchInput
	mov r0, #4
	ldrh r2, [r1, #0x12]
	tst r0, r2
	bne _021532EC
_021532E8:
	ldr r0, =0x0000FFFF
	pop {r4, pc}
_021532EC:
	ldrh r3, [r1, #0x1c]
	ldrh r4, [r1, #0x1e]
	b _0215330C
_021532F2:
	bl IsTouchInputEnabled
	cmp r0, #0
	beq _02153304
	ldr r1, =touchInput
	mov r0, #8
	ldrh r2, [r1, #0x12]
	tst r0, r2
	bne _02153308
_02153304:
	ldr r0, =0x0000FFFF
	pop {r4, pc}
_02153308:
	ldrh r3, [r1, #0x20]
	ldrh r4, [r1, #0x22]
_0215330C:
	mov r1, #0
	mov r2, #0x38
	sub r3, #0x30
_02153312:
	lsl r0, r2, #0x10
	lsr r0, r0, #0x10
	cmp r3, #0xa0
	bhs _02153326
	sub r0, r4, r0
	cmp r0, #0x18
	bhs _02153326
	lsl r0, r1, #0x10
	lsr r0, r0, #0x10
	pop {r4, pc}
_02153326:
	add r1, r1, #1
	add r2, #0x1c
	cmp r1, #4
	blt _02153312
	ldr r0, =0x0000FFFF
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

// a sprite of the menu, in memory of its own
#define MAINMENU_INIT_SPRITE(animator, file, anim, flags, size, paletteAddr, priority, order)                                                                          \
    do                                                                                                                                                                 \
    {                                                                                                                                                                  \
        u16 spriteSize = size; \
        VRAMPixelKey vram = VRAMSystem__AllocSpriteVram(work->useEngineB, spriteSize);                                                                                       \
        AnimatorSprite__Init(animator, file, anim, flags, work->useEngineB, PIXEL_MODE_SPRITE, vram, PALETTE_MODE_SPRITE, paletteAddr, priority, order);               \
    } while (0)

#include <nitro/code16.h>
// Sets up the sprites of the menu and its texts
NONMATCH_FUNC void MainMenu__InitSprites(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenuSprites *sprites = &work->sprites;
    AnimatorSprite *animator;
    u16 tabAnims[5];
    void *paletteObj;
    u32 paletteMode;
    u32 i;
    u32 row;
    u32 size;

    tabAnims[0] = MainMenu__tabAnims[0];
    tabAnims[1] = MainMenu__tabAnims[1];
    tabAnims[2] = MainMenu__tabAnims[2];
    tabAnims[3] = MainMenu__tabAnims[3];
    tabAnims[4] = MainMenu__tabAnims[4];

    if (work->useEngineB == GRAPHICS_ENGINE_A)
    {
        paletteObj  = VRAM_OBJ_PLTT;
        paletteMode = 2;
    }
    else
    {
        paletteObj  = VRAM_DB_OBJ_PLTT;
        paletteMode = 4;
    }

    void *sprMain     = FileUnknown__GetAOUFile(work->archive, 1);
    void *sprText     = FileUnknown__GetAOUFile(work->archiveLang, 0);
    void *sprTab      = work->sprTab;
    void *sprMaterial = FileUnknown__GetAOUFile(work->archive, 2);
    void *sprEmerald  = FileUnknown__GetAOUFile(work->archive, 3);
    void *sprMedal    = FileUnknown__GetAOUFile(work->archive, 4);
    void *sprDigit    = FileUnknown__GetAOUFile(work->archive, 5);
    void *sprCursor   = FileUnknown__GetAOUFile(work->archive, 6);
    void *mpcText     = FileUnknown__GetAOUFile(work->archiveLang, 1);

    for (i = 0; i < OPTION_KINDS; i++)
    {
        animator = &sprites->aniText[i];
        MAINMENU_INIT_SPRITE(animator, sprText, MainMenu__titleAnims[i], ANIMATOR_FLAG_DISABLE_LOOPING, Sprite__GetSpriteSize3FromAnim(sprText, MainMenu__titleAnims[i]),
                             paletteObj, SPRITE_PRIORITY_1, SPRITE_ORDER_1);
        animator->cParam.palette = PALETTE_ROW_12;
    }

    for (i = 0; i < OPTION_KINDS; i++)
    {
        animator = &sprites->aniOption[i];

        size      = Sprite__GetSpriteSize3FromAnim(sprText, MainMenu__optionAnims[i]);
        u32 other = Sprite__GetSpriteSize3FromAnim(sprText, (u16)(MainMenu__optionAnims[i] + 1));
        if (other > size)
            size = other;
        other = Sprite__GetSpriteSize3FromAnim(sprText, (u16)(MainMenu__optionAnims[i] + 2));
        if (other > size)
            size = other;

        MAINMENU_INIT_SPRITE(animator, sprText, MainMenu__optionAnims[i], ANIMATOR_FLAG_DISABLE_LOOPING, size, paletteObj, SPRITE_PRIORITY_1, SPRITE_ORDER_1);
        animator->cParam.palette = PALETTE_ROW_0;
    }

    MAINMENU_INIT_SPRITE(&sprites->aniHighlight, sprMain, 0, ANIMATOR_FLAG_NONE, Sprite__GetSpriteSize3FromAnim(sprMain, 0), paletteObj, SPRITE_PRIORITY_1, SPRITE_ORDER_2);
    sprites->aniHighlight.cParam.palette = PALETTE_ROW_0;

    MAINMENU_INIT_SPRITE(&sprites->aniCursor, sprCursor, 0, ANIMATOR_FLAG_DISABLE_LOOPING, Sprite__GetSpriteSize3FromAnim(sprCursor, 0), paletteObj, SPRITE_PRIORITY_1,
                         SPRITE_ORDER_0);
    sprites->aniCursor.cParam.palette = PALETTE_ROW_3;

    size      = Sprite__GetSpriteSize3FromAnim(sprMain, 14);
    u32 other = Sprite__GetSpriteSize3FromAnim(sprMain, 15);
    if (other > size)
        size = other;
    MAINMENU_INIT_SPRITE(&sprites->aniBack, sprMain, 14, ANIMATOR_FLAG_NONE, size, paletteObj, SPRITE_PRIORITY_1, SPRITE_ORDER_0);
    sprites->aniBack.cParam.palette = PALETTE_ROW_4;

    MAINMENU_INIT_SPRITE(&sprites->aniHeadingEdge, sprText, 5, ANIMATOR_FLAG_NONE, Sprite__GetSpriteSize3FromAnim(sprText, 5), paletteObj, SPRITE_PRIORITY_1, SPRITE_ORDER_1);
    sprites->aniHeadingEdge.cParam.palette = PALETTE_ROW_12;

    MAINMENU_INIT_SPRITE(&sprites->aniHeading, sprMain, 2, ANIMATOR_FLAG_NONE, Sprite__GetSpriteSize3FromAnim(sprMain, 2), paletteObj, SPRITE_PRIORITY_1, SPRITE_ORDER_2);
    sprites->aniHeading.cParam.palette = PALETTE_ROW_6;

    size = 0;
    for (i = 0; i < 5; i++)
    {
        other = Sprite__GetSpriteSize3FromAnim(sprText, tabAnims[i]);
        if (other > size)
            size = other;
    }
    MAINMENU_INIT_SPRITE(&sprites->aniTab, sprText, 27, ANIMATOR_FLAG_NONE, size, paletteObj, SPRITE_PRIORITY_1, SPRITE_ORDER_1);
    sprites->aniTab.cParam.palette = PALETTE_ROW_7;

    MAINMENU_INIT_SPRITE(&sprites->aniTabFrame, sprTab, 45, ANIMATOR_FLAG_NONE, Sprite__GetSpriteSize3FromAnim(sprTab, 45), paletteObj, SPRITE_PRIORITY_1, SPRITE_ORDER_2);
    sprites->aniTabFrame.cParam.palette = PALETTE_ROW_8;

    MAINMENU_INIT_SPRITE(&sprites->aniTabArrow, sprTab, 6, ANIMATOR_FLAG_DISABLE_LOOPING, Sprite__GetSpriteSize3FromAnim(sprTab, 6), paletteObj, SPRITE_PRIORITY_1,
                         SPRITE_ORDER_1);
    sprites->aniTabArrow.cParam.palette = PALETTE_ROW_9;

    MAINMENU_INIT_SPRITE(&sprites->aniBorder, sprMain, 3, ANIMATOR_FLAG_NONE, Sprite__GetSpriteSize3FromAnim(sprMain, 3), paletteObj, SPRITE_PRIORITY_1, SPRITE_ORDER_2);
    sprites->aniBorder.cParam.palette = PALETTE_ROW_10;

    size = Sprite__GetSpriteSize3FromAnim(sprDigit, 0);
    for (i = 0; i < 10; i++)
    {
        animator = &sprites->aniDigit[0][i];
        MAINMENU_INIT_SPRITE(animator, sprDigit, (u16)i, ANIMATOR_FLAG_NONE, size, paletteObj, SPRITE_PRIORITY_1, SPRITE_ORDER_1);
        animator->cParam.palette = PALETTE_ROW_13;
    }

    size = Sprite__GetSpriteSize3FromAnim(sprDigit, 10);
    for (i = 0; i < 10; i++)
    {
        animator = &sprites->aniDigit[1][i];
        MAINMENU_INIT_SPRITE(animator, sprDigit, (u16)(i + 10), ANIMATOR_FLAG_NONE, size, paletteObj, SPRITE_PRIORITY_1, SPRITE_ORDER_1);
        animator->cParam.palette = PALETTE_ROW_14;
    }

    MAINMENU_INIT_SPRITE(&sprites->aniItemFrame, sprMain, 5, ANIMATOR_FLAG_NONE, Sprite__GetSpriteSize3FromAnim(sprMain, 5), paletteObj, SPRITE_PRIORITY_1, SPRITE_ORDER_3);
    sprites->aniItemFrame.cParam.palette = PALETTE_ROW_11;

    MAINMENU_INIT_SPRITE(&sprites->aniItemEmpty, sprMain, 4, ANIMATOR_FLAG_NONE, Sprite__GetSpriteSize3FromAnim(sprMain, 4), paletteObj, SPRITE_PRIORITY_1, SPRITE_ORDER_2);
    sprites->aniItemEmpty.cParam.palette = PALETTE_ROW_11;

    MAINMENU_INIT_SPRITE(&sprites->aniItemCursor, sprMain, 1, ANIMATOR_FLAG_DISABLE_LOOPING, Sprite__GetSpriteSize3FromAnim(sprMain, 1), paletteObj, SPRITE_PRIORITY_1,
                         SPRITE_ORDER_0);
    sprites->aniItemCursor.cParam.palette = PALETTE_ROW_5;

    MAINMENU_INIT_SPRITE(&sprites->aniRing, sprMain, 6, ANIMATOR_FLAG_NONE, Sprite__GetSpriteSize3FromAnim(sprMain, 6), paletteObj, SPRITE_PRIORITY_1, SPRITE_ORDER_3);
    sprites->aniRing.cParam.palette = PALETTE_ROW_5;

    MAINMENU_INIT_SPRITE(&sprites->aniShoulderL, sprMain, 16, ANIMATOR_FLAG_NONE, Sprite__GetSpriteSize3FromAnim(sprMain, 16), paletteObj, SPRITE_PRIORITY_1, SPRITE_ORDER_0);
    sprites->aniShoulderL.cParam.palette = PALETTE_ROW_15;

    MAINMENU_INIT_SPRITE(&sprites->aniShoulderR, sprMain, 17, ANIMATOR_FLAG_NONE, Sprite__GetSpriteSize3FromAnim(sprMain, 17), paletteObj, SPRITE_PRIORITY_1, SPRITE_ORDER_0);
    sprites->aniShoulderR.cParam.palette = PALETTE_ROW_15;

    // the palettes of the items are written to buffers, to darken the ones the player doesn't have
    for (i = 0; i < MATERIAL_KINDS; i++)
    {
        animator = &sprites->aniMaterial[i];
        MAINMENU_INIT_SPRITE(animator, sprMaterial, (u16)i, ANIMATOR_FLAG_NONE, Sprite__GetSpriteSize3FromAnim(sprMaterial, (u16)i), work->palette[TAB_MATERIALS],
                             SPRITE_PRIORITY_1, SPRITE_ORDER_2);
        animator->flags |= ANIMATOR_FLAG_DISABLE_PALETTES;
        animator->paletteMode    = paletteMode;
        animator->vramPalette    = NULL;
        animator->cParam.palette = PALETTE_ROW_0;
    }

    for (row = 0; row < EMERALD_ROWS; row++)
    {
        for (i = 0; i < EMERALD_COUNT; i++)
        {
            u16 anim = i + row * EMERALD_COUNT;
            animator = &sprites->aniEmerald[row][i];
            MAINMENU_INIT_SPRITE(animator, sprEmerald, anim, ANIMATOR_FLAG_NONE, Sprite__GetSpriteSize3FromAnim(sprEmerald, anim),
                                 (u8 *)work->palette[TAB_EMERALDS] + row * 0x200, SPRITE_PRIORITY_1, SPRITE_ORDER_2);
            animator->flags |= ANIMATOR_FLAG_DISABLE_PALETTES;
            animator->paletteMode = paletteMode;
            animator->vramPalette = NULL;
            if (row == 0)
                animator->cParam.palette = PALETTE_ROW_1;
            else
                animator->cParam.palette = PALETTE_ROW_2;
        }
    }

    for (i = 0; i < MEDAL_COUNT; i++)
    {
        animator = &sprites->aniMedal[i];
        MAINMENU_INIT_SPRITE(animator, sprMedal, (u16)i, ANIMATOR_FLAG_NONE, Sprite__GetSpriteSize3FromAnim(sprMedal, (u16)i), work->palette[TAB_MEDALS], SPRITE_PRIORITY_1,
                             SPRITE_ORDER_2);
        animator->flags |= ANIMATOR_FLAG_DISABLE_PALETTES;
        animator->paletteMode    = paletteMode;
        animator->vramPalette    = NULL;
        animator->cParam.palette = PALETTE_ROW_3;
    }

    FontWindowAnimator__Load1(&work->windowAnimator, &work->fontWindow, 0, 0, 1, 0, 9, 32, 11, work->useEngineB, 1, PALETTE_ROW_2, 1, 0);
    FontAnimator__LoadFont1(&work->fontAnimator, &work->fontWindow, 0, 6, 21, 25, 2, work->useEngineB, 0, PALETTE_ROW_3, 1);
    FontAnimator__LoadMPCFile(&work->fontAnimator, mpcText);
    FontAnimator__SetMsgSequence(&work->fontAnimator, 0);
    FontAnimator__InitStartPos(&work->fontAnimator, 1, 0);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x90
	ldr r1, =MainMenu__word_217D0E8
	mov r5, r0
	ldrh r2, [r1, #0x2c]
	add r0, sp, #0x84
	strh r2, [r0]
	ldrh r2, [r1, #0x2e]
	strh r2, [r0, #2]
	ldrh r2, [r1, #0x30]
	strh r2, [r0, #4]
	ldrh r2, [r1, #0x32]
	ldrh r1, [r1, #0x34]
	strh r2, [r0, #6]
	strh r1, [r0, #8]
	ldr r0, [r5, #0]
	cmp r0, #0
	bne _0215336A
	ldr r0, =0x05000200
	str r0, [sp, #0x60]
	mov r0, #2
	str r0, [sp, #0x5c]
	b _02153372
_0215336A:
	ldr r0, =0x05000600
	str r0, [sp, #0x60]
	mov r0, #4
	str r0, [sp, #0x5c]
_02153372:
	ldr r0, [r5, #4]
	mov r1, #1
	bl FileUnknown__GetAOUFile
	str r0, [sp, #0x80]
	ldr r0, [r5, #8]
	mov r1, #0
	bl FileUnknown__GetAOUFile
	mov r4, r0
	ldr r0, [r5, #0xc]
	mov r1, #2
	str r0, [sp, #0x7c]
	ldr r0, [r5, #4]
	bl FileUnknown__GetAOUFile
	str r0, [sp, #0x78]
	ldr r0, [r5, #4]
	mov r1, #3
	bl FileUnknown__GetAOUFile
	mov r7, r0
	ldr r0, [r5, #4]
	mov r1, #4
	bl FileUnknown__GetAOUFile
	str r0, [sp, #0x74]
	ldr r0, [r5, #4]
	mov r1, #5
	bl FileUnknown__GetAOUFile
	str r0, [sp, #0x70]
	ldr r0, [r5, #4]
	mov r1, #6
	bl FileUnknown__GetAOUFile
	str r0, [sp, #0x6c]
	ldr r0, [r5, #8]
	mov r1, #1
	bl FileUnknown__GetAOUFile
	str r0, [sp, #0x68]
	mov r0, #0
	str r0, [sp, #0x64]
	mov r0, #0x7e
	lsl r0, r0, #2
	add r0, r5, r0
	ldr r6, =MainMenu__titleAnims
	str r0, [sp, #0x3c]
_021533D4:
	ldrh r1, [r6, #0]
	mov r0, r4
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r3, #4
	str r1, [sp]
	mov r1, #0
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x60]
	mov r1, r4
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	ldrh r2, [r6, #0]
	ldr r0, [sp, #0x3c]
	bl AnimatorSprite__Init
	ldr r1, [sp, #0x3c]
	mov r0, #0xc
	add r1, #0x50
	strh r0, [r1]
	ldr r0, [sp, #0x3c]
	add r6, r6, #2
	add r0, #0x64
	str r0, [sp, #0x3c]
	ldr r0, [sp, #0x64]
	add r0, r0, #1
	str r0, [sp, #0x64]
	cmp r0, #6
	blt _021533D4
	mov r0, #0
	str r0, [sp, #0x30]
	mov r0, #0x45
	lsl r0, r0, #4
	add r0, r5, r0
	ldr r6, =MainMenu__optionAnims
	str r0, [sp, #0x40]
_02153430:
	ldrh r1, [r6, #0]
	mov r0, r4
	bl Sprite__GetSpriteSize3FromAnim
	str r0, [sp, #0x28]
	ldrh r1, [r6, #0]
	mov r0, r4
	add r1, r1, #1
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl Sprite__GetSpriteSize3FromAnim
	ldr r1, [sp, #0x28]
	cmp r0, r1
	bls _02153450
	str r0, [sp, #0x28]
_02153450:
	ldrh r1, [r6, #0]
	mov r0, r4
	add r1, r1, #2
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl Sprite__GetSpriteSize3FromAnim
	ldr r1, [sp, #0x28]
	cmp r0, r1
	bls _02153466
	str r0, [sp, #0x28]
_02153466:
	ldr r0, [r5, #0]
	ldr r1, [sp, #0x28]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r3, #4
	str r1, [sp]
	mov r1, #0
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x60]
	mov r1, r4
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	ldrh r2, [r6, #0]
	ldr r0, [sp, #0x40]
	bl AnimatorSprite__Init
	ldr r1, [sp, #0x40]
	mov r0, #0
	add r1, #0x50
	strh r0, [r1]
	ldr r0, [sp, #0x40]
	add r6, r6, #2
	add r0, #0x64
	str r0, [sp, #0x40]
	ldr r0, [sp, #0x30]
	add r0, r0, #1
	str r0, [sp, #0x30]
	cmp r0, #6
	blt _02153430
	ldr r0, [sp, #0x80]
	mov r1, #0
	ldr r6, =0x000006A8
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r2, #0
	str r1, [sp]
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x60]
	str r2, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #2
	str r0, [sp, #0x18]
	ldr r1, [sp, #0x80]
	add r0, r5, r6
	mov r3, r2
	bl AnimatorSprite__Init
	add r0, r5, r6
	mov r1, #0
	add r0, #0x50
	strh r1, [r0]
	ldr r0, [sp, #0x6c]
	add r6, #0x64
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r2, #0
	str r1, [sp]
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x60]
	str r2, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	ldr r1, [sp, #0x6c]
	add r0, r5, r6
	mov r3, #4
	str r2, [sp, #0x18]
	bl AnimatorSprite__Init
	add r0, r5, r6
	mov r1, #3
	add r0, #0x50
	strh r1, [r0]
	ldr r0, [sp, #0x80]
	mov r1, #0xe
	bl Sprite__GetSpriteSize3FromAnim
	mov r6, r0
	ldr r0, [sp, #0x80]
	mov r1, #0xf
	bl Sprite__GetSpriteSize3FromAnim
	cmp r0, r6
	bls _02153538
	mov r6, r0
_02153538:
	ldr r0, [r5, #0]
	mov r1, r6
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r3, #0
	str r1, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x60]
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0x77
	lsl r0, r0, #4
	ldr r1, [sp, #0x80]
	add r0, r5, r0
	mov r2, #0xe
	str r3, [sp, #0x18]
	bl AnimatorSprite__Init
	mov r0, #0x77
	lsl r0, r0, #4
	add r0, r5, r0
	mov r1, #4
	add r0, #0x50
	strh r1, [r0]
	mov r0, r4
	mov r1, #5
	ldr r6, =0x000007D4
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r3, #0
	str r1, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x60]
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	add r0, r5, r6
	mov r1, r4
	mov r2, #5
	bl AnimatorSprite__Init
	add r0, r5, r6
	mov r1, #0xc
	add r0, #0x50
	strh r1, [r0]
	ldr r0, [sp, #0x80]
	mov r1, #2
	add r6, #0x64
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r3, #0
	str r1, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x60]
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r2, #2
	ldr r1, [sp, #0x80]
	add r0, r5, r6
	str r2, [sp, #0x18]
	bl AnimatorSprite__Init
	add r0, r5, r6
	mov r1, #6
	add r0, #0x50
	strh r1, [r0]
	mov r0, #0
	str r0, [sp, #0x2c]
	str r0, [sp, #0x34]
	add r6, sp, #0x84
_021535EC:
	ldrh r1, [r6, #0]
	mov r0, r4
	bl Sprite__GetSpriteSize3FromAnim
	ldr r1, [sp, #0x2c]
	cmp r0, r1
	bls _021535FC
	str r0, [sp, #0x2c]
_021535FC:
	ldr r0, [sp, #0x34]
	add r6, r6, #2
	add r0, r0, #1
	str r0, [sp, #0x34]
	cmp r0, #5
	blt _021535EC
	ldr r0, [r5, #0]
	ldr r1, [sp, #0x2c]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r3, #0
	str r1, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x60]
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	ldr r0, =0x0000089C
	mov r1, r4
	add r0, r5, r0
	mov r2, #0x1b
	bl AnimatorSprite__Init
	ldr r0, =0x0000089C
	mov r4, #9
	add r0, r5, r0
	mov r1, #7
	add r0, #0x50
	strh r1, [r0]
	ldr r0, [sp, #0x7c]
	mov r1, #0x2d
	lsl r4, r4, #8
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r3, #0
	str r1, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x60]
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #2
	str r0, [sp, #0x18]
	ldr r1, [sp, #0x7c]
	add r0, r5, r4
	mov r2, #0x2d
	bl AnimatorSprite__Init
	add r0, r5, r4
	mov r1, #8
	add r0, #0x50
	strh r1, [r0]
	ldr r0, [sp, #0x7c]
	mov r1, #6
	add r4, #0x64
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r2, #6
	str r1, [sp]
	mov r1, #0
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r0, [sp, #0x60]
	ldr r1, [sp, #0x7c]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	add r0, r5, r4
	mov r3, #4
	bl AnimatorSprite__Init
	add r0, r5, r4
	mov r1, #9
	add r0, #0x50
	ldr r4, =0x000009C8
	b _021536DC
_021536DC:
	strh r1, [r0]
	ldr r0, [sp, #0x80]
	mov r1, #3
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r3, #0
	str r1, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x60]
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #2
	str r0, [sp, #0x18]
	ldr r1, [sp, #0x80]
	add r0, r5, r4
	mov r2, #3
	bl AnimatorSprite__Init
	add r0, r5, r4
	mov r1, #0xa
	add r0, #0x50
	strh r1, [r0]
	ldr r0, [sp, #0x70]
	mov r1, #0
	bl Sprite__GetSpriteSize3FromAnim
	str r0, [sp, #0x44]
	mov r0, r4
	add r0, #0x64
	mov r6, #0
	add r4, r5, r0
_0215372A:
	ldr r0, [r5, #0]
	ldr r1, [sp, #0x44]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	lsl r2, r6, #0x10
	str r1, [sp]
	mov r1, #0
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x60]
	ldr r1, [sp, #0x70]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r4
	lsr r2, r2, #0x10
	mov r3, #0
	bl AnimatorSprite__Init
	mov r1, r4
	add r1, #0x50
	mov r0, #0xd
	add r6, r6, #1
	add r4, #0x64
	strh r0, [r1]
	cmp r6, #0xa
	blt _0215372A
	ldr r0, [sp, #0x70]
	mov r1, #0xa
	bl Sprite__GetSpriteSize3FromAnim
	str r0, [sp, #0x48]
	ldr r0, =0x00000E14
	mov r6, #0
	add r4, r5, r0
_02153778:
	ldr r0, [r5, #0]
	ldr r1, [sp, #0x48]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r2, r6
	str r1, [sp]
	mov r1, #0
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x60]
	add r2, #0xa
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	lsl r2, r2, #0x10
	str r0, [sp, #0x18]
	ldr r1, [sp, #0x70]
	mov r0, r4
	lsr r2, r2, #0x10
	mov r3, #0
	bl AnimatorSprite__Init
	mov r1, r4
	add r1, #0x50
	mov r0, #0xe
	add r6, r6, #1
	add r4, #0x64
	strh r0, [r1]
	cmp r6, #0xa
	blt _02153778
	ldr r0, [sp, #0x80]
	mov r1, #5
	ldr r4, =0x000011FC
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r3, #0
	str r1, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x60]
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #3
	str r0, [sp, #0x18]
	ldr r1, [sp, #0x80]
	add r0, r5, r4
	mov r2, #5
	bl AnimatorSprite__Init
	add r0, r5, r4
	mov r1, #0xb
	add r0, #0x50
	strh r1, [r0]
	ldr r0, [sp, #0x80]
	mov r1, #4
	ldr r4, =0x00002264
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r3, #0
	str r1, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x60]
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #2
	str r0, [sp, #0x18]
	ldr r1, [sp, #0x80]
	add r0, r5, r4
	mov r2, #4
	bl AnimatorSprite__Init
	add r0, r5, r4
	mov r1, #0xb
	add r0, #0x50
	strh r1, [r0]
	ldr r0, [sp, #0x80]
	mov r1, #1
	ldr r4, =0x00001260
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r2, #1
	str r1, [sp]
	mov r1, #0
	str r1, [sp, #4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x60]
	str r1, [sp, #0xc]
	str r0, [sp, #0x10]
	str r2, [sp, #0x14]
	str r1, [sp, #0x18]
	ldr r1, [sp, #0x80]
	add r0, r5, r4
	mov r3, #4
	bl AnimatorSprite__Init
	add r0, r5, r4
	mov r1, #5
	add r0, #0x50
	strh r1, [r0]
	ldr r0, [sp, #0x80]
	mov r1, #6
	add r4, #0x64
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r3, #0
	str r1, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x60]
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #3
	str r0, [sp, #0x18]
	ldr r1, [sp, #0x80]
	add r0, r5, r4
	mov r2, #6
	bl AnimatorSprite__Init
	add r0, r5, r4
	mov r1, #5
	add r0, #0x50
	strh r1, [r0]
	ldr r0, [sp, #0x80]
	mov r1, #0x10
	ldr r4, =0x0000219C
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r3, #0
	str r1, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x60]
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	ldr r1, [sp, #0x80]
	add r0, r5, r4
	mov r2, #0x10
	str r3, [sp, #0x18]
	bl AnimatorSprite__Init
	add r0, r5, r4
	mov r1, #0xf
	add r0, #0x50
	strh r1, [r0]
	ldr r0, [sp, #0x80]
	mov r1, #0x11
	add r4, #0x64
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r3, #0
	str r1, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x60]
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	ldr r1, [sp, #0x80]
	add r0, r5, r4
	mov r2, #0x11
	str r3, [sp, #0x18]
	bl AnimatorSprite__Init
	add r0, r5, r4
	mov r1, #0xf
	add r0, #0x50
	strh r1, [r0]
	ldr r0, =0x00001328
	mov r6, #0
	add r4, r5, r0
	mov r0, r6
	str r0, [sp, #0x38]
_02153926:
	lsl r1, r6, #0x10
	ldr r0, [sp, #0x78]
	lsr r1, r1, #0x10
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	lsl r2, r6, #0x10
	str r1, [sp]
	mov r1, #0
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	ldr r0, =0x00002454
	ldr r1, [sp, #0x78]
	ldr r0, [r5, r0]
	lsr r2, r2, #0x10
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #2
	str r0, [sp, #0x18]
	mov r0, r4
	mov r3, #0
	bl AnimatorSprite__Init
	ldr r1, [r4, #0x3c]
	mov r0, #0x10
	orr r0, r1
	str r0, [r4, #0x3c]
	ldr r0, [sp, #0x5c]
	mov r1, r4
	str r0, [r4, #0x48]
	ldr r0, [sp, #0x38]
	add r1, #0x50
	str r0, [r4, #0x4c]
	add r6, r6, #1
	add r4, #0x64
	strh r0, [r1]
	cmp r6, #9
	blt _02153926
	ldr r0, =0x000016AC
	add r0, r5, r0
	str r0, [sp, #0x54]
	ldr r0, [sp, #0x38]
	str r0, [sp, #0x50]
	str r0, [sp, #0x4c]
_0215398C:
	ldr r4, [sp, #0x54]
	mov r6, #0
_02153990:
	ldr r0, [sp, #0x50]
	add r0, r6, r0
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x58]
	ldr r1, [sp, #0x58]
	mov r0, r7
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r3, #0
	str r1, [sp]
	mov r1, #0
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	ldr r0, =0x00002458
	ldr r1, [r5, r0]
	ldr r0, [sp, #0x4c]
	add r0, r1, r0
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #2
	str r0, [sp, #0x18]
	ldr r2, [sp, #0x58]
	mov r0, r4
	mov r1, r7
	bl AnimatorSprite__Init
	ldr r1, [r4, #0x3c]
	mov r0, #0x10
	orr r0, r1
	str r0, [r4, #0x3c]
	ldr r0, [sp, #0x5c]
	str r0, [r4, #0x48]
	mov r0, #0
	str r0, [r4, #0x4c]
	ldr r0, [sp, #0x38]
	cmp r0, #0
	bne _021539F4
	mov r1, r4
	add r1, #0x50
	mov r0, #1
	b _021539FA
_021539F4:
	mov r1, r4
	add r1, #0x50
	mov r0, #2
_021539FA:
	add r6, r6, #1
	add r4, #0x64
	strh r0, [r1]
	cmp r6, #7
	blt _02153990
	mov r0, #0xaf
	ldr r1, [sp, #0x54]
	lsl r0, r0, #2
	add r1, r1, r0
	str r1, [sp, #0x54]
	ldr r1, [sp, #0x50]
	sub r0, #0xbc
	add r1, r1, #7
	str r1, [sp, #0x50]
	ldr r1, [sp, #0x4c]
	add r0, r1, r0
	str r0, [sp, #0x4c]
	ldr r0, [sp, #0x38]
	add r0, r0, #1
	str r0, [sp, #0x38]
	cmp r0, #2
	blt _0215398C
	ldr r0, =0x00001C24
	mov r6, #0
	add r4, r5, r0
_02153A2C:
	lsl r0, r6, #0x10
	lsr r7, r0, #0x10
	ldr r0, [sp, #0x74]
	mov r1, r7
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	ldr r0, [r5, #0]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r5, #0]
	mov r2, r7
	str r1, [sp]
	mov r1, #0
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	ldr r0, =0x0000245C
	ldr r1, [sp, #0x74]
	ldr r0, [r5, r0]
	mov r3, #0
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #2
	str r0, [sp, #0x18]
	mov r0, r4
	bl AnimatorSprite__Init
	ldr r1, [r4, #0x3c]
	mov r0, #0x10
	orr r0, r1
	str r0, [r4, #0x3c]
	ldr r0, [sp, #0x5c]
	mov r1, r4
	str r0, [r4, #0x48]
	mov r0, #0
	str r0, [r4, #0x4c]
	add r1, #0x50
	mov r0, #3
	add r6, r6, #1
	add r4, #0x64
	strh r0, [r1]
	cmp r6, #0xe
	blt _02153A2C
	mov r0, #1
	str r0, [sp]
	mov r1, #0
	str r1, [sp, #4]
	mov r1, #9
	str r1, [sp, #8]
	mov r1, #0x20
	str r1, [sp, #0xc]
	mov r1, #0xb
	str r1, [sp, #0x10]
	ldr r1, [r5, #0]
	mov r2, #0
	str r1, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r1, #2
	str r1, [sp, #0x1c]
	str r0, [sp, #0x20]
	mov r0, #0
	str r0, [sp, #0x24]
	ldr r0, =0x0000232C
	mov r1, r5
	add r0, r5, r0
	add r1, #0xd8
	mov r3, r2
	bl FontWindowAnimator__Load1
	mov r0, #0x15
	str r0, [sp]
	mov r0, #0x19
	str r0, [sp, #4]
	mov r0, #2
	str r0, [sp, #8]
	ldr r0, [r5, #0]
	mov r1, r5
	str r0, [sp, #0xc]
	mov r2, #0
	str r2, [sp, #0x10]
	mov r0, #3
	str r0, [sp, #0x14]
	mov r0, #1
	str r0, [sp, #0x18]
	ldr r0, =0x00002390
	add r1, #0xd8
	add r0, r5, r0
	mov r3, #6
	bl FontAnimator__LoadFont1
	ldr r0, =0x00002390
	ldr r1, [sp, #0x68]
	add r0, r5, r0
	bl FontAnimator__LoadMPCFile
	ldr r0, =0x00002390
	mov r1, #0
	add r0, r5, r0
	bl FontAnimator__SetMsgSequence
	ldr r0, =0x00002390
	mov r1, #1
	add r0, r5, r0
	mov r2, #0
	bl FontAnimator__InitStartPos
	add sp, #0x90
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Writes the palettes of the items, with the ones the player doesn't have darkened
NONMATCH_FUNC void MainMenu__LoadItemSprites(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenuSprites *sprites = &work->sprites;
    AnimatorSprite *animator;
    u32 paletteMode = work->useEngineB == GRAPHICS_ENGINE_A ? 2 : 4;

    animator        = &sprites->aniMaterial[0];
    animator->flags = (animator->flags & ~ANIMATOR_FLAG_DISABLE_PALETTES) | ANI_FLAG_PALETTE_LOAD;
    animator->paletteMode    = PALETTE_MODE_SPRITE;
    animator->vramPalette    = (void *)work->palette[TAB_MATERIALS];
    animator->cParam.palette = PALETTE_ROW_0;
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
    animator->flags |= ANIMATOR_FLAG_DISABLE_PALETTES;
    animator->paletteMode    = paletteMode;
    animator->vramPalette    = NULL;
    animator->cParam.palette = PALETTE_ROW_0;
    MainMenu__DarkenMaterials(work->palette[TAB_MATERIALS]);
    QueueUncompressedPalette(work->palette[TAB_MATERIALS], 0x100, paletteMode, 0);

    animator        = &sprites->aniEmerald[0][0];
    animator->flags = (animator->flags & ~ANIMATOR_FLAG_DISABLE_PALETTES) | ANI_FLAG_PALETTE_LOAD;
    animator->paletteMode    = PALETTE_MODE_SPRITE;
    animator->vramPalette    = (void *)work->palette[TAB_EMERALDS];
    animator->cParam.palette = PALETTE_ROW_0;
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
    animator->flags |= ANIMATOR_FLAG_DISABLE_PALETTES;
    animator->paletteMode    = paletteMode;
    animator->vramPalette    = NULL;
    animator->cParam.palette = PALETTE_ROW_1;

    animator        = &sprites->aniEmerald[1][0];
    animator->flags = (animator->flags & ~ANIMATOR_FLAG_DISABLE_PALETTES) | ANI_FLAG_PALETTE_LOAD;
    animator->paletteMode    = PALETTE_MODE_SPRITE;
    animator->vramPalette    = (void *)((u8 *)work->palette[TAB_EMERALDS] + 0x200);
    animator->cParam.palette = PALETTE_ROW_0;
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
    animator->flags |= ANIMATOR_FLAG_DISABLE_PALETTES;
    animator->paletteMode    = paletteMode;
    animator->vramPalette    = NULL;
    animator->cParam.palette = PALETTE_ROW_2;
    MainMenu__DarkenChaosEmeralds(work->palette[TAB_EMERALDS]);
    MainMenu__DarkenSolEmeralds((u16 *)((u8 *)work->palette[TAB_EMERALDS] + 0x200));
    QueueUncompressedPalette(work->palette[TAB_EMERALDS], 0x200, paletteMode, 0x200);

    animator        = &sprites->aniMedal[0];
    animator->flags = (animator->flags & ~ANIMATOR_FLAG_DISABLE_PALETTES) | ANI_FLAG_PALETTE_LOAD;
    animator->paletteMode    = PALETTE_MODE_SPRITE;
    animator->vramPalette    = (void *)work->palette[TAB_MEDALS];
    animator->cParam.palette = PALETTE_ROW_0;
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
    animator->flags |= ANIMATOR_FLAG_DISABLE_PALETTES;
    animator->paletteMode    = paletteMode;
    animator->vramPalette    = NULL;
    animator->cParam.palette = PALETTE_ROW_3;
    MainMenu__DarkenMedals(work->palette[TAB_MEDALS]);
    QueueUncompressedPalette(work->palette[TAB_MEDALS], 0x100, paletteMode, 0x600);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r4, r0
	ldr r0, [r4, #0]
	cmp r0, #0
	bne _02153B4E
	mov r6, #2
	b _02153B50
_02153B4E:
	mov r6, #4
_02153B50:
	ldr r0, =0x00001328
	add r5, r4, r0
	ldr r1, [r5, #0x3c]
	mov r0, #0x10
	bic r1, r0
	mov r0, #0x40
	orr r0, r1
	str r0, [r5, #0x3c]
	mov r1, #0
	ldr r0, =0x00002454
	str r1, [r5, #0x48]
	ldr r0, [r4, r0]
	mov r2, r1
	str r0, [r5, #0x4c]
	mov r0, r5
	add r0, #0x50
	strh r1, [r0]
	mov r0, r5
	bl AnimatorSprite__ProcessAnimation
	ldr r1, [r5, #0x3c]
	mov r0, #0x10
	orr r0, r1
	str r0, [r5, #0x3c]
	str r6, [r5, #0x48]
	mov r0, #0
	str r0, [r5, #0x4c]
	add r5, #0x50
	strh r0, [r5]
	ldr r0, =0x00002454
	ldr r0, [r4, r0]
	bl MainMenu__DarkenMaterials
	ldr r0, =0x00002454
	mov r1, #1
	ldr r0, [r4, r0]
	lsl r1, r1, #8
	mov r2, r6
	mov r3, #0
	bl QueueUncompressedPalette
	ldr r0, =0x000016AC
	add r5, r4, r0
	ldr r1, [r5, #0x3c]
	mov r0, #0x10
	bic r1, r0
	mov r0, #0x40
	orr r0, r1
	str r0, [r5, #0x3c]
	mov r1, #0
	ldr r0, =0x00002458
	str r1, [r5, #0x48]
	ldr r0, [r4, r0]
	mov r2, r1
	str r0, [r5, #0x4c]
	mov r0, r5
	add r0, #0x50
	strh r1, [r0]
	mov r0, r5
	bl AnimatorSprite__ProcessAnimation
	ldr r1, [r5, #0x3c]
	mov r0, #0x10
	orr r0, r1
	str r0, [r5, #0x3c]
	str r6, [r5, #0x48]
	mov r1, #0
	str r1, [r5, #0x4c]
	mov r0, #1
	add r5, #0x50
	strh r0, [r5]
	ldr r0, =0x00001968
	add r5, r4, r0
	ldr r2, [r5, #0x3c]
	mov r0, #0x10
	bic r2, r0
	mov r0, #0x40
	orr r2, r0
	str r2, [r5, #0x3c]
	ldr r2, =0x00002458
	str r1, [r5, #0x48]
	ldr r2, [r4, r2]
	lsl r0, r0, #3
	add r0, r2, r0
	str r0, [r5, #0x4c]
	mov r0, r5
	add r0, #0x50
	strh r1, [r0]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, [r5, #0x3c]
	mov r0, #0x10
	orr r0, r1
	str r0, [r5, #0x3c]
	str r6, [r5, #0x48]
	mov r0, #0
	str r0, [r5, #0x4c]
	mov r0, #2
	add r5, #0x50
	strh r0, [r5]
	ldr r0, =0x00002458
	ldr r0, [r4, r0]
	bl MainMenu__DarkenChaosEmeralds
	ldr r0, =0x00002458
	ldr r1, [r4, r0]
	mov r0, #2
	lsl r0, r0, #8
	add r0, r1, r0
	bl MainMenu__DarkenSolEmeralds
	ldr r0, =0x00002458
	mov r1, #2
	lsl r1, r1, #8
	ldr r0, [r4, r0]
	mov r2, r6
	mov r3, r1
	bl QueueUncompressedPalette
	ldr r0, =0x00001C24
	add r5, r4, r0
	ldr r1, [r5, #0x3c]
	mov r0, #0x10
	bic r1, r0
	mov r0, #0x40
	orr r0, r1
	str r0, [r5, #0x3c]
	mov r1, #0
	ldr r0, =0x0000245C
	str r1, [r5, #0x48]
	ldr r0, [r4, r0]
	mov r2, r1
	str r0, [r5, #0x4c]
	mov r0, r5
	add r0, #0x50
	strh r1, [r0]
	mov r0, r5
	bl AnimatorSprite__ProcessAnimation
	ldr r1, [r5, #0x3c]
	mov r0, #0x10
	orr r0, r1
	str r0, [r5, #0x3c]
	str r6, [r5, #0x48]
	mov r0, #0
	str r0, [r5, #0x4c]
	mov r0, #3
	add r5, #0x50
	strh r0, [r5]
	ldr r0, =0x0000245C
	ldr r0, [r4, r0]
	bl MainMenu__DarkenMedals
	ldr r0, =0x0000245C
	mov r1, #1
	mov r3, #6
	ldr r0, [r4, r0]
	lsl r1, r1, #8
	mov r2, r6
	lsl r3, r3, #8
	bl QueueUncompressedPalette
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the sprites of the menu
NONMATCH_FUNC void MainMenu__ReleaseSprites(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenuSprites *sprites = &work->sprites;
    s32 i;
    s32 row;

    for (i = MEDAL_COUNT - 1; i >= 0; i--)
        AnimatorSprite__Release(&sprites->aniMedal[i]);

    for (row = EMERALD_ROWS - 1; row >= 0; row--)
    {
        for (i = EMERALD_COUNT - 1; i >= 0; i--)
            AnimatorSprite__Release(&sprites->aniEmerald[row][i]);
    }

    for (i = MATERIAL_KINDS - 1; i >= 0; i--)
        AnimatorSprite__Release(&sprites->aniMaterial[i]);

    AnimatorSprite__Release(&sprites->aniShoulderR);
    AnimatorSprite__Release(&sprites->aniShoulderL);
    AnimatorSprite__Release(&sprites->aniRing);
    AnimatorSprite__Release(&sprites->aniItemCursor);
    AnimatorSprite__Release(&sprites->aniItemEmpty);
    AnimatorSprite__Release(&sprites->aniItemFrame);

    for (row = 1; row >= 0; row--)
    {
        for (i = 9; i >= 0; i--)
            AnimatorSprite__Release(&sprites->aniDigit[row][i]);
    }

    AnimatorSprite__Release(&sprites->aniBorder);
    AnimatorSprite__Release(&sprites->aniTabArrow);
    AnimatorSprite__Release(&sprites->aniTabFrame);
    AnimatorSprite__Release(&sprites->aniTab);
    AnimatorSprite__Release(&sprites->aniHeading);
    AnimatorSprite__Release(&sprites->aniHeadingEdge);
    AnimatorSprite__Release(&sprites->aniBack);
    AnimatorSprite__Release(&sprites->aniCursor);
    AnimatorSprite__Release(&sprites->aniHighlight);

    for (i = OPTION_KINDS - 1; i >= 0; i--)
        AnimatorSprite__Release(&sprites->aniOption[i]);

    for (i = OPTION_KINDS - 1; i >= 0; i--)
        AnimatorSprite__Release(&sprites->aniText[i]);

    MIi_CpuClear32(0, sprites, sizeof(*sprites));
    FontWindowAnimator__Release(&work->windowAnimator);
    FontAnimator__Release(&work->fontAnimator);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r1, =0x00001C24
	str r0, [sp]
	add r1, r0, r1
	ldr r0, =0x00000514
	mov r4, #0xd
	add r5, r1, r0
_02153CC6:
	mov r0, r5
	bl AnimatorSprite__Release
	sub r5, #0x64
	sub r4, r4, #1
	bpl _02153CC6
	ldr r1, =0x000016AC
	ldr r0, [sp]
	mov r7, #1
	add r1, r0, r1
	mov r0, #0xaf
	lsl r0, r0, #2
	add r6, r1, r0
_02153CE0:
	mov r0, #0x96
	lsl r0, r0, #2
	mov r4, #6
	add r5, r6, r0
_02153CE8:
	mov r0, r5
	bl AnimatorSprite__Release
	sub r5, #0x64
	sub r4, r4, #1
	bpl _02153CE8
	mov r0, #0xaf
	lsl r0, r0, #2
	sub r6, r6, r0
	sub r7, r7, #1
	bpl _02153CE0
	ldr r1, =0x00001328
	ldr r0, [sp]
	mov r4, #8
	add r1, r0, r1
	mov r0, #0x32
	lsl r0, r0, #4
	add r5, r1, r0
_02153D0C:
	mov r0, r5
	bl AnimatorSprite__Release
	sub r5, #0x64
	sub r4, r4, #1
	bpl _02153D0C
	mov r1, #0x22
	ldr r0, [sp]
	lsl r1, r1, #8
	add r0, r0, r1
	bl AnimatorSprite__Release
	ldr r1, =0x0000219C
	ldr r0, [sp]
	add r0, r0, r1
	bl AnimatorSprite__Release
	ldr r1, =0x000012C4
	ldr r0, [sp]
	add r0, r0, r1
	bl AnimatorSprite__Release
	ldr r1, =0x00001260
	ldr r0, [sp]
	add r0, r0, r1
	bl AnimatorSprite__Release
	ldr r1, =0x00002264
	ldr r0, [sp]
	add r0, r0, r1
	bl AnimatorSprite__Release
	ldr r1, =0x000011FC
	ldr r0, [sp]
	add r0, r0, r1
	bl AnimatorSprite__Release
	ldr r1, =0x00000A2C
	ldr r0, [sp]
	mov r7, #1
	add r1, r0, r1
	mov r0, #0xfa
	lsl r0, r0, #2
	add r6, r1, r0
_02153D64:
	mov r0, #0xe1
	lsl r0, r0, #2
	mov r5, #9
	add r4, r6, r0
_02153D6C:
	mov r0, r4
	bl AnimatorSprite__Release
	sub r4, #0x64
	sub r5, r5, #1
	bpl _02153D6C
	mov r0, #0xfa
	lsl r0, r0, #2
	sub r6, r6, r0
	sub r7, r7, #1
	bpl _02153D64
	ldr r1, =0x000009C8
	ldr r0, [sp]
	add r0, r0, r1
	bl AnimatorSprite__Release
	ldr r1, =0x00000964
	ldr r0, [sp]
	add r0, r0, r1
	bl AnimatorSprite__Release
	mov r1, #9
	ldr r0, [sp]
	lsl r1, r1, #8
	add r0, r0, r1
	bl AnimatorSprite__Release
	ldr r1, =0x0000089C
	ldr r0, [sp]
	add r0, r0, r1
	bl AnimatorSprite__Release
	ldr r1, =0x00000838
	ldr r0, [sp]
	add r0, r0, r1
	bl AnimatorSprite__Release
	ldr r1, =0x000007D4
	ldr r0, [sp]
	add r0, r0, r1
	bl AnimatorSprite__Release
	mov r1, #0x77
	ldr r0, [sp]
	lsl r1, r1, #4
	add r0, r0, r1
	bl AnimatorSprite__Release
	ldr r1, =0x0000070C
	ldr r0, [sp]
	add r0, r0, r1
	bl AnimatorSprite__Release
	ldr r1, =0x000006A8
	ldr r0, [sp]
	add r0, r0, r1
	bl AnimatorSprite__Release
	mov r1, #0x45
	ldr r0, [sp]
	lsl r1, r1, #4
	add r1, r0, r1
	mov r0, #0x7d
	lsl r0, r0, #2
	mov r4, #5
	add r5, r1, r0
_02153DF0:
	mov r0, r5
	bl AnimatorSprite__Release
	sub r5, #0x64
	sub r4, r4, #1
	bpl _02153DF0
	mov r1, #0x7e
	ldr r0, [sp]
	lsl r1, r1, #2
	add r2, r0, r1
	sub r0, r1, #4
	mov r4, #5
	add r5, r2, r0
_02153E0A:
	mov r0, r5
	bl AnimatorSprite__Release
	sub r5, #0x64
	sub r4, r4, #1
	bpl _02153E0A
	mov r2, #0x7e
	ldr r1, [sp]
	lsl r2, r2, #2
	add r1, r1, r2
	ldr r2, =0x000020D0
	mov r0, #0
	bl MIi_CpuClear32
	ldr r1, =0x0000232C
	ldr r0, [sp]
	add r0, r0, r1
	bl FontWindowAnimator__Release
	ldr r1, =0x00002390
	ldr r0, [sp]
	add r0, r0, r1
	bl FontAnimator__Release
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Puts the sprites of the list back to their first animation
NONMATCH_FUNC void MainMenu__ResetAnimations(MainMenu *work)
{
#ifdef NON_MATCHING
    u32 i;

    for (i = 0; i < OPTION_KINDS; i++)
        AnimatorSprite__SetAnimation(&work->sprites.aniText[i], MainMenu__titleAnims[i]);

    for (i = 0; i < OPTION_KINDS; i++)
    {
        AnimatorSprite__SetAnimation(&work->sprites.aniOption[i], MainMenu__optionAnims[i]);
        work->sprites.aniOption[i].cParam.palette = PALETTE_ROW_0;
    }

    AnimatorSprite__SetAnimation(&work->sprites.aniHighlight, 0);
    AnimatorSprite__SetAnimation(&work->sprites.aniCursor, 0);
    AnimatorSprite__SetAnimation(&work->sprites.aniBack, 14);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r1, #0x7e
	lsl r1, r1, #2
	ldr r4, =MainMenu__titleAnims
	str r0, [sp]
	mov r6, #0
	add r5, r0, r1
_02153E9A:
	ldrh r1, [r4, #0]
	mov r0, r5
	bl AnimatorSprite__SetAnimation
	add r6, r6, #1
	add r4, r4, #2
	add r5, #0x64
	cmp r6, #6
	blt _02153E9A
	mov r1, #0x45
	ldr r0, [sp]
	lsl r1, r1, #4
	ldr r4, =MainMenu__optionAnims
	mov r7, #0
	add r6, r0, r1
	mov r5, r0
_02153EBA:
	ldrh r1, [r4, #0]
	mov r0, r6
	bl AnimatorSprite__SetAnimation
	mov r0, #0x4a
	mov r1, #0
	lsl r0, r0, #4
	strh r1, [r5, r0]
	add r7, r7, #1
	add r4, r4, #2
	add r6, #0x64
	add r5, #0x64
	cmp r7, #6
	blt _02153EBA
	ldr r1, =0x000006A8
	ldr r0, [sp]
	add r0, r0, r1
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	ldr r1, =0x0000070C
	ldr r0, [sp]
	add r0, r0, r1
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	mov r1, #0x77
	ldr r0, [sp]
	lsl r1, r1, #4
	add r0, r0, r1
	mov r1, #0xe
	bl AnimatorSprite__SetAnimation
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the background and clears the tiles of the texts
NONMATCH_FUNC void MainMenu__DrawBackground(MainMenu *work)
{
#ifdef NON_MATCHING
    u32 vram = work->useEngineB == GRAPHICS_ENGINE_A ? HW_BG_VRAM : HW_DB_BG_VRAM;

    DrawBackground(&work->background);
    MIi_CpuClearFast(0, (void *)(vram + VRAM_CLEAR_OFFSET), VRAM_CLEAR_SIZE);
#else
    // clang-format off
	push {r4, lr}
	ldr r1, [r0, #0]
	cmp r1, #0
	bne _02153F1E
	mov r4, #6
	lsl r4, r4, #0x18
	b _02153F22
_02153F1E:
	mov r4, #0x62
	lsl r4, r4, #0x14
_02153F22:
	ldr r1, =0x000022E4
	add r0, r0, r1
	bl DrawBackground
	mov r1, #0x16
	lsl r1, r1, #8
	mov r2, #0x1a
	mov r0, #0
	add r1, r4, r1
	lsl r2, r2, #8
	bl MIi_CpuClearFast
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the sprites to be loaded again after another menu
NONMATCH_FUNC void MainMenu__State_WaitReload(MainMenu *work)
{
#ifdef NON_MATCHING
    if (IsThreadWorkerFinished(&work->thread))
    {
        MainMenu__LoadItemSprites(work);
        MainMenu__SetList(work, TRUE, 0, MainMenu__GetMainList());
        MainMenu__SetState(work, MainMenu__State_List);
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =0x00002468
	add r0, r4, r0
	bl IsThreadWorkerFinished
	cmp r0, #0
	beq _02153F70
	mov r0, r4
	bl MainMenu__LoadItemSprites
	mov r0, r4
	bl MainMenu__GetMainList
	mov r3, r0
	mov r0, r4
	mov r1, #1
	mov r2, #0
	bl MainMenu__SetList
	ldr r1, =MainMenu__State_List
	mov r0, r4
	bl MainMenu__SetState
_02153F70:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The same after the sea chart, which also took the background
NONMATCH_FUNC void MainMenu__State_WaitReloadFromMap(MainMenu *work)
{
#ifdef NON_MATCHING
    if (IsThreadWorkerFinished(&work->thread))
    {
        MainMenu__LoadItemSprites(work);
        MenuBackground__Restart(&work->menuBackground);
        work->drawMenuBackground = TRUE;
        MainMenu__SetList(work, TRUE, 0, MainMenu__GetMainList());
        MainMenu__SetState(work, MainMenu__State_List);
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =0x00002468
	add r0, r4, r0
	bl IsThreadWorkerFinished
	cmp r0, #0
	beq _02153FBC
	mov r0, r4
	bl MainMenu__LoadItemSprites
	mov r0, r4
	add r0, #0x1c
	bl MenuBackground__Restart
	mov r0, r4
	mov r1, #1
	add r0, #0xc8
	str r1, [r0]
	mov r0, r4
	bl MainMenu__GetMainList
	mov r3, r0
	mov r0, r4
	mov r1, #1
	mov r2, #0
	bl MainMenu__SetList
	ldr r1, =MainMenu__State_List
	mov r0, r4
	bl MainMenu__SetState
_02153FBC:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The thread that loads the sprites again
NONMATCH_FUNC void MainMenu__ReloadSprites(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenu__InitSprites(work);
#else
    // clang-format off
	ldr r3, =MainMenu__InitSprites
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Shows a list
NONMATCH_FUNC void MainMenu__SetList(MainMenu *work, BOOL slide, u16 selection, const MainMenuList *list)
{
#ifdef NON_MATCHING
    work->list        = list;
    work->cursorTimer = 0;
    work->selection   = selection;

    while (list->option[work->selection] == OPTION_NONE)
    {
        if (work->selection < OPTION_COUNT - 1)
            work->selection++;
        else
            work->selection = 0;
    }

    MainMenu__ResetAnimations(work);
    MainMenu__DrawBackground(work);

    if (slide)
        MainMenu__SetListPosition(work, 0, 256);

    MainMenu__SetBrightness(work, 0);
    work->listTimer = 0;

    if (slide)
    {
        work->listState = MainMenu__ListState_Open;
        PlaySysSfx(SFX_OPEN);
    }
    else
    {
        work->listState = MainMenu__ListState_OpenOptions;
    }

    MainMenu__SetBackArea(work, FALSE);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	str r1, [sp]
	mov r1, #0x65
	mov r4, r0
	lsl r1, r1, #2
	str r3, [r4, r1]
	mov r5, #0
	add r0, r1, #4
	str r5, [r4, r0]
	mov r0, r1
	add r0, #8
	strh r2, [r4, r0]
	add r1, #8
	ldrh r1, [r4, r1]
	lsl r0, r1, #1
	ldrh r0, [r3, r0]
	cmp r0, #7
	bne _02154016
	mov r0, r5
	mov r5, #0x67
	lsl r5, r5, #2
	mov r2, r5
	mov r7, r5
_02153FFE:
	cmp r1, #3
	bhs _0215400A
	ldrh r1, [r4, r5]
	add r1, r1, #1
	strh r1, [r4, r5]
	b _0215400C
_0215400A:
	strh r0, [r4, r2]
_0215400C:
	ldrh r1, [r4, r7]
	lsl r6, r1, #1
	ldrh r6, [r3, r6]
	cmp r6, #7
	beq _02153FFE
_02154016:
	mov r0, r4
	bl MainMenu__ResetAnimations
	mov r0, r4
	bl MainMenu__DrawBackground
	ldr r0, [sp]
	cmp r0, #0
	beq _02154034
	mov r2, #1
	mov r0, r4
	mov r1, #0
	lsl r2, r2, #8
	bl MainMenu__SetListPosition
_02154034:
	mov r0, r4
	mov r1, #0
	bl MainMenu__SetBrightness
	mov r1, #0x19
	mov r0, #0
	lsl r1, r1, #4
	str r0, [r4, r1]
	ldr r0, [sp]
	cmp r0, #0
	beq _02154058
	ldr r0, =MainMenu__ListState_Open
	add r1, #0x10
	str r0, [r4, r1]
	mov r0, #7
	bl PlaySysSfx
	b _0215405E
_02154058:
	ldr r0, =MainMenu__ListState_OpenOptions
	add r1, #0x10
	str r0, [r4, r1]
_0215405E:
	mov r0, r4
	mov r1, #0
	bl MainMenu__SetBackArea
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// A frame of the list
NONMATCH_FUNC void MainMenu__ProcessList(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenuState state = work->listState;
    if (state != NULL)
        state(work);

    if (state == work->listState)
        work->listTimer++;
    else
        work->listTimer = 0;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r1, #0x1a
	mov r5, r0
	lsl r1, r1, #4
	ldr r4, [r5, r1]
	cmp r4, #0
	beq _02154080
	blx r4
_02154080:
	mov r1, #0x1a
	lsl r1, r1, #4
	ldr r0, [r5, r1]
	cmp r4, r0
	bne _02154098
	mov r0, r1
	sub r0, #0x10
	ldr r0, [r5, r0]
	sub r1, #0x10
	add r0, r0, #1
	str r0, [r5, r1]
	pop {r3, r4, r5, pc}
_02154098:
	mov r0, #0
	sub r1, #0x10
	str r0, [r5, r1]
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tells whether an option has been chosen and the list has left
NONMATCH_FUNC BOOL MainMenu__IsListDone(MainMenu *work)
{
#ifdef NON_MATCHING
    if (work->listState == NULL)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	mov r1, #0x1a
	lsl r1, r1, #4
	ldr r0, [r0, r1]
	cmp r0, #0
	bne _021540AE
	mov r0, #1
	bx lr
_021540AE:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The chosen line of the list, OPTION_COUNT when going back
NONMATCH_FUNC u16 MainMenu__GetSelection(MainMenu *work)
{
#ifdef NON_MATCHING
    return work->selection;
#else
    // clang-format off
	mov r1, #0x67
	lsl r1, r1, #2
	ldrh r0, [r0, r1]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The whole menu comes in
NONMATCH_FUNC void MainMenu__ListState_Open(MainMenu *work)
{
#ifdef NON_MATCHING
    BOOL done = TRUE;
    s16 y;

    MainMenu__SetPlaneVisible(work, 2, TRUE);

    if ((u32)work->listTimer < OPTION_TIME)
    {
        y    = InterpolateEased(192, 0, OPTION_TIME, work->listTimer, CURVE_EASE);
        done = FALSE;
    }
    else
    {
        y = 0;
    }

    MainMenu__SetListPosition(work, 0, y);
    MainMenu__DrawTitle(work, work->list->title, 40, y + 16);

    if ((u32)work->listTimer >= 8)
    {
        if (!MainMenu__DrawOptionsIn(work, work->listTimer - 8))
            done = FALSE;
    }
    else
    {
        done = FALSE;
    }

    if (work->list->canGoBack != 0)
    {
        if ((u32)work->listTimer < 16)
        {
            done = FALSE;
        }
        else if ((u32)(work->listTimer - 16) < OPTION_TIME)
        {
            s32 x     = InterpolateEased(16, 16, OPTION_TIME, work->listTimer - 16, CURVE_EASE);
            s32 backY = InterpolateEased(208, 176, OPTION_TIME, work->listTimer - 16, CURVE_EASE);
            MainMenu__DrawBackButton(work, x, backY, FALSE);
            done = FALSE;
        }
        else
        {
            MainMenu__DrawBackButton(work, 16, 176, FALSE);
        }
    }

    if (done)
    {
        MainMenu__SetListPosition(work, 0, 0);
        if (work->list->message != MESSAGE_NONE)
            NavTailsSpeak(work->list->message, NAVTAILS_TIME);
        MainMenu__SetBackArea(work, work->list->canGoBack);
        work->listState = MainMenu__ListState_Select;
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #4
	mov r4, #1
	mov r1, #2
	mov r2, r4
	mov r5, r0
	bl MainMenu__SetPlaneVisible
	mov r0, #0x19
	lsl r0, r0, #4
	ldr r3, [r5, r0]
	cmp r3, #0xc
	blo _021540DA
	mov r6, #0
	b _021540EE
_021540DA:
	lsl r0, r4, #0xd
	str r0, [sp]
	mov r0, #0xc0
	mov r1, #0
	mov r2, #0xc
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r6, r0, #0x10
	mov r4, #0
_021540EE:
	mov r0, r5
	mov r1, #0
	mov r2, r6
	bl MainMenu__SetListPosition
	mov r1, #0x65
	lsl r1, r1, #2
	ldr r1, [r5, r1]
	add r6, #0x10
	lsl r3, r6, #0x10
	ldrh r1, [r1, #0x12]
	mov r0, r5
	mov r2, #0x28
	asr r3, r3, #0x10
	bl MainMenu__DrawTitle
	mov r0, #0x19
	lsl r0, r0, #4
	ldr r1, [r5, r0]
	cmp r1, #8
	bhs _0215411C
	mov r4, #0
	b _0215412A
_0215411C:
	mov r0, r5
	sub r1, #8
	bl MainMenu__DrawOptionsIn
	cmp r0, #0
	bne _0215412A
	mov r4, #0
_0215412A:
	mov r0, #0x65
	lsl r0, r0, #2
	ldr r1, [r5, r0]
	ldrh r1, [r1, #0x14]
	cmp r1, #0
	beq _0215418E
	sub r0, r0, #4
	ldr r6, [r5, r0]
	cmp r6, #0x10
	bhs _02154142
	mov r4, #0
	b _0215418E
_02154142:
	sub r6, #0x10
	cmp r6, #0xc
	blo _02154156
	mov r0, r5
	mov r1, #0x10
	mov r2, #0xb0
	mov r3, #0
	bl MainMenu__DrawBackButton
	b _0215418E
_02154156:
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0x10
	mov r1, r0
	mov r2, #0xc
	mov r3, r6
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r4, r0, #0x10
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0xd0
	mov r1, #0xb0
	mov r2, #0xc
	mov r3, r6
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r2, r0, #0x10
	mov r0, r5
	mov r1, r4
	mov r3, #0
	bl MainMenu__DrawBackButton
	mov r4, #0
_0215418E:
	cmp r4, #0
	beq _021541C6
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl MainMenu__SetListPosition
	mov r0, #0x65
	lsl r0, r0, #2
	ldr r0, [r5, r0]
	ldr r1, =0x0000FFFF
	ldrh r0, [r0, #0x16]
	cmp r0, r1
	beq _021541B0
	mov r1, #0xb4
	bl NavTailsSpeak
_021541B0:
	mov r1, #0x65
	lsl r1, r1, #2
	ldr r1, [r5, r1]
	mov r0, r5
	ldrh r1, [r1, #0x14]
	bl MainMenu__SetBackArea
	mov r0, #0x1a
	ldr r1, =MainMenu__ListState_Select
	lsl r0, r0, #4
	str r1, [r5, r0]
_021541C6:
	add sp, #4
	pop {r3, r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Only the options come in, the menu is in place
NONMATCH_FUNC void MainMenu__ListState_OpenOptions(MainMenu *work)
{
#ifdef NON_MATCHING
    BOOL done;

    MainMenu__DrawTitle(work, work->list->title, 40, 16);
    done = MainMenu__DrawOptionsIn(work, work->listTimer);

    if (work->list->canGoBack != 0)
    {
        if ((u32)work->listTimer < 8)
        {
            done = FALSE;
        }
        else if ((u32)(work->listTimer - 8) < OPTION_TIME)
        {
            s32 x     = InterpolateEased(16, 16, OPTION_TIME, work->listTimer - 8, CURVE_EASE);
            s32 backY = InterpolateEased(208, 176, OPTION_TIME, work->listTimer - 8, CURVE_EASE);
            MainMenu__DrawBackButton(work, x, backY, FALSE);
            done = FALSE;
        }
        else
        {
            MainMenu__DrawBackButton(work, 16, 176, FALSE);
        }
    }

    if (done)
    {
        if (work->list->message != MESSAGE_NONE)
            NavTailsSpeak(work->list->message, NAVTAILS_TIME);
        MainMenu__SetBackArea(work, work->list->canGoBack);
        work->touched   = TOUCHED_NONE;
        work->listState = MainMenu__ListState_Select;
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #4
	mov r1, #0x65
	mov r5, r0
	lsl r1, r1, #2
	ldr r1, [r5, r1]
	mov r2, #0x28
	ldrh r1, [r1, #0x12]
	mov r3, #0x10
	bl MainMenu__DrawTitle
	mov r1, #0x19
	lsl r1, r1, #4
	ldr r1, [r5, r1]
	mov r0, r5
	bl MainMenu__DrawOptionsIn
	mov r6, r0
	mov r0, #0x65
	lsl r0, r0, #2
	ldr r1, [r5, r0]
	ldrh r1, [r1, #0x14]
	cmp r1, #0
	beq _0215425C
	sub r0, r0, #4
	ldr r4, [r5, r0]
	cmp r4, #8
	bhs _02154210
	mov r6, #0
	b _0215425C
_02154210:
	sub r4, #8
	cmp r4, #0xc
	blo _02154224
	mov r0, r5
	mov r1, #0x10
	mov r2, #0xb0
	mov r3, #0
	bl MainMenu__DrawBackButton
	b _0215425C
_02154224:
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0x10
	mov r1, r0
	mov r2, #0xc
	mov r3, r4
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r6, r0, #0x10
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0xd0
	mov r1, #0xb0
	mov r2, #0xc
	mov r3, r4
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r2, r0, #0x10
	mov r0, r5
	mov r1, r6
	mov r3, #0
	bl MainMenu__DrawBackButton
	mov r6, #0
_0215425C:
	cmp r6, #0
	beq _0215428E
	mov r0, #0x65
	lsl r0, r0, #2
	ldr r0, [r5, r0]
	ldr r1, =0x0000FFFF
	ldrh r0, [r0, #0x16]
	cmp r0, r1
	beq _02154274
	mov r1, #0xb4
	bl NavTailsSpeak
_02154274:
	mov r1, #0x65
	lsl r1, r1, #2
	ldr r1, [r5, r1]
	mov r0, r5
	ldrh r1, [r1, #0x14]
	bl MainMenu__SetBackArea
	ldr r1, =0x0000FFFF
	ldr r0, =0x0000019E
	strh r1, [r5, r0]
	ldr r1, =MainMenu__ListState_Select
	add r0, r0, #2
	str r1, [r5, r0]
_0215428E:
	add sp, #4
	pop {r3, r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player moves the cursor and chooses
NONMATCH_FUNC void MainMenu__ListState_Select(MainMenu *work)
{
#ifdef NON_MATCHING
    BOOL decided             = FALSE;
    BOOL back                = FALSE;
    BOOL moved               = FALSE;
    const MainMenuList *list = work->list;

    u16 touched = MainMenu__GetTouchedOption(work, TRUE);
    if (touched < OPTION_COUNT)
    {
        if (list->option[touched] < OPTION_KINDS)
        {
            if (work->selection != touched)
            {
                work->selection = touched;
                moved           = TRUE;
            }
            work->touched = touched;
        }
    }
    else
    {
        // chosen when the screen is left on the line that was touched
        u16 previous = work->touched;
        if (previous != TOUCHED_NONE && previous == MainMenu__GetTouchedOption(work, moved) && previous == work->selection && list->option[previous] < OPTION_KINDS)
            decided = TRUE;
    }

    if ((padInput.btnPressRepeat & PAD_KEY_UP) != 0)
    {
        do
        {
            if (work->selection == 0)
                work->selection = OPTION_COUNT - 1;
            else
                work->selection--;
        } while (list->option[work->selection] >= OPTION_KINDS);

        moved         = TRUE;
        work->touched = TOUCHED_NONE;
    }

    if ((padInput.btnPressRepeat & PAD_KEY_DOWN) != 0)
    {
        do
        {
            if (work->selection == OPTION_COUNT - 1)
                work->selection = 0;
            else
                work->selection++;
        } while (list->option[work->selection] >= OPTION_KINDS);

        moved         = TRUE;
        work->touched = TOUCHED_NONE;
    }

    u16 press = padInput.btnPress;
    if ((press & PAD_BUTTON_A) != 0)
        decided = TRUE;

    if (list->canGoBack != 0)
    {
        if ((press & PAD_BUTTON_B) != 0 || MainMenu__IsBackTapped(work))
            back = TRUE;
    }

    if (moved == TRUE)
    {
        work->cursorTimer = 0;
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
    }

    MainMenu__DrawTitle(work, list->title, 40, 16);
    MainMenu__DrawOptions(work, 1);

    if (!decided)
        MainMenu__DrawCursor(work, work->selection, FALSE);

    if (list->canGoBack != 0)
        MainMenu__DrawBackButton(work, 16, 176, MainMenu__IsBackHeld(work));

    if (decided)
    {
        MainMenu__SetBackArea(work, FALSE);
        work->listState = MainMenu__ListState_Decided;
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
    }
    else if (back)
    {
        MainMenu__SetBackArea(work, FALSE);
        work->selection = OPTION_COUNT;
        if ((work->list->flags[work->selection] & OPTION_CLOSES_MENU) != 0)
            work->listState = MainMenu__ListState_CloseMenu;
        else
            work->listState = MainMenu__ListState_CloseOptions;
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);
    }

    work->cursorTimer++;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #8
	mov r1, #0
	str r1, [sp, #4]
	str r1, [sp]
	mov r7, r1
	mov r1, #0x65
	mov r5, r0
	lsl r1, r1, #2
	ldr r4, [r5, r1]
	mov r1, #1
	bl MainMenu__GetTouchedOption
	cmp r0, #4
	bhs _021542DA
	lsl r1, r0, #1
	ldrh r1, [r4, r1]
	cmp r1, #6
	bhs _02154306
	mov r1, #0x67
	lsl r1, r1, #2
	ldrh r2, [r5, r1]
	cmp r2, r0
	beq _021542D4
	strh r0, [r5, r1]
	mov r7, #1
_021542D4:
	ldr r1, =0x0000019E
	strh r0, [r5, r1]
	b _02154306
_021542DA:
	ldr r0, =0x0000019E
	ldrh r6, [r5, r0]
	ldr r0, =0x0000FFFF
	cmp r6, r0
	beq _02154306
	mov r0, r5
	mov r1, r7
	bl MainMenu__GetTouchedOption
	cmp r6, r0
	bne _02154306
	mov r0, #0x67
	lsl r0, r0, #2
	ldrh r0, [r5, r0]
	cmp r6, r0
	bne _02154306
	lsl r0, r6, #1
	ldrh r0, [r4, r0]
	cmp r0, #6
	bhs _02154306
	mov r0, #1
	str r0, [sp, #4]
_02154306:
	ldr r0, =padInput
	ldrh r1, [r0, #8]
	mov r0, #0x40
	tst r0, r1
	beq _0215433E
	mov r3, #0x67
	lsl r3, r3, #2
	mov r0, #3
	mov r1, r3
	mov r7, r3
	mov r2, r3
_0215431C:
	ldrh r6, [r5, r2]
	cmp r6, #0
	bne _02154326
	strh r0, [r5, r1]
	b _0215432C
_02154326:
	ldrh r6, [r5, r3]
	sub r6, r6, #1
	strh r6, [r5, r3]
_0215432C:
	ldrh r6, [r5, r7]
	lsl r6, r6, #1
	ldrh r6, [r4, r6]
	cmp r6, #6
	bhs _0215431C
	ldr r1, =0x0000FFFF
	ldr r0, =0x0000019E
	mov r7, #1
	strh r1, [r5, r0]
_0215433E:
	ldr r0, =padInput
	ldrh r1, [r0, #8]
	mov r0, #0x80
	tst r0, r1
	beq _02154376
	mov r3, #0x67
	lsl r3, r3, #2
	mov r0, #0
	mov r1, r3
	mov r7, r3
	mov r2, r3
_02154354:
	ldrh r6, [r5, r2]
	cmp r6, #3
	bne _0215435E
	strh r0, [r5, r1]
	b _02154364
_0215435E:
	ldrh r6, [r5, r3]
	add r6, r6, #1
	strh r6, [r5, r3]
_02154364:
	ldrh r6, [r5, r7]
	lsl r6, r6, #1
	ldrh r6, [r4, r6]
	cmp r6, #6
	bhs _02154354
	ldr r1, =0x0000FFFF
	ldr r0, =0x0000019E
	mov r7, #1
	strh r1, [r5, r0]
_02154376:
	ldr r0, =padInput
	mov r1, #1
	ldrh r0, [r0, #4]
	mov r2, r0
	tst r2, r1
	beq _02154384
	str r1, [sp, #4]
_02154384:
	ldrh r1, [r4, #0x14]
	cmp r1, #0
	beq _0215439E
	mov r1, #2
	tst r0, r1
	bne _0215439A
	mov r0, r5
	bl MainMenu__IsBackTapped
	cmp r0, #0
	beq _0215439E
_0215439A:
	mov r0, #1
	str r0, [sp]
_0215439E:
	cmp r7, #1
	bne _021543B0
	mov r0, #0x66
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r5, r0]
	mov r0, #2
	bl PlaySysMenuNavSfx
_021543B0:
	ldrh r1, [r4, #0x12]
	mov r0, r5
	mov r2, #0x28
	mov r3, #0x10
	bl MainMenu__DrawTitle
	mov r0, r5
	mov r1, #1
	bl MainMenu__DrawOptions
	ldr r0, [sp, #4]
	cmp r0, #0
	bne _021543D8
	mov r1, #0x67
	lsl r1, r1, #2
	ldrh r1, [r5, r1]
	mov r0, r5
	mov r2, #0
	bl MainMenu__DrawCursor
_021543D8:
	ldrh r0, [r4, #0x14]
	cmp r0, #0
	beq _021543F0
	mov r0, r5
	bl MainMenu__IsBackHeld
	mov r3, r0
	mov r0, r5
	mov r1, #0x10
	mov r2, #0xb0
	bl MainMenu__DrawBackButton
_021543F0:
	ldr r0, [sp, #4]
	cmp r0, #0
	beq _0215440E
	mov r0, r5
	mov r1, #0
	bl MainMenu__SetBackArea
	mov r0, #0x1a
	ldr r1, =MainMenu__ListState_Decided
	lsl r0, r0, #4
	str r1, [r5, r0]
	mov r0, #0
	bl PlaySysMenuNavSfx
	b _02154448
_0215440E:
	ldr r0, [sp]
	cmp r0, #0
	beq _02154448
	mov r0, r5
	mov r1, #0
	bl MainMenu__SetBackArea
	mov r1, #0x67
	mov r0, #4
	lsl r1, r1, #2
	strh r0, [r5, r1]
	mov r0, r1
	sub r0, #8
	ldr r2, [r5, r0]
	ldrh r0, [r5, r1]
	lsl r0, r0, #1
	add r0, r2, r0
	ldrh r2, [r0, #8]
	mov r0, #1
	tst r0, r2
	beq _0215443C
	ldr r2, =MainMenu__ListState_CloseMenu
	b _0215443E
_0215443C:
	ldr r2, =MainMenu__ListState_CloseOptions
_0215443E:
	add r0, r1, #4
	str r2, [r5, r0]
	mov r0, #1
	bl PlaySysMenuNavSfx
_02154448:
	mov r0, #0x66
	lsl r0, r0, #2
	ldr r1, [r5, r0]
	add r1, r1, #1
	str r1, [r5, r0]
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The chosen line shines for a moment
NONMATCH_FUNC void MainMenu__ListState_Decided(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenu__DrawTitle(work, work->list->title, 40, 16);
    MainMenu__DrawOptions(work, 2);

    if (work->list->canGoBack != 0)
        MainMenu__DrawBackButton(work, 16, 176, FALSE);

    if ((u32)work->listTimer >= 16)
    {
        if ((work->list->flags[work->selection] & OPTION_CLOSES_MENU) != 0)
            work->listState = MainMenu__ListState_CloseMenu;
        else
            work->listState = MainMenu__ListState_CloseOptions;
    }

    work->cursorTimer++;
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0x65
	mov r4, r0
	lsl r1, r1, #2
	ldr r1, [r4, r1]
	mov r2, #0x28
	ldrh r1, [r1, #0x12]
	mov r3, #0x10
	bl MainMenu__DrawTitle
	mov r0, r4
	mov r1, #2
	bl MainMenu__DrawOptions
	mov r0, #0x65
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	ldrh r0, [r0, #0x14]
	cmp r0, #0
	beq _021544A4
	mov r0, r4
	mov r1, #0x10
	mov r2, #0xb0
	mov r3, #0
	bl MainMenu__DrawBackButton
_021544A4:
	mov r1, #0x19
	lsl r1, r1, #4
	ldr r0, [r4, r1]
	cmp r0, #0x10
	blo _021544D2
	add r0, r1, #4
	ldr r2, [r4, r0]
	mov r0, r1
	add r0, #0xc
	ldrh r0, [r4, r0]
	lsl r0, r0, #1
	add r0, r2, r0
	ldrh r2, [r0, #8]
	mov r0, #1
	tst r0, r2
	beq _021544CC
	ldr r0, =MainMenu__ListState_CloseMenu
	add r1, #0x10
	str r0, [r4, r1]
	b _021544D2
_021544CC:
	ldr r0, =MainMenu__ListState_CloseOptions
	add r1, #0x10
	str r0, [r4, r1]
_021544D2:
	mov r0, #0x66
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r1, r1, #1
	str r1, [r4, r0]
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The options leave
NONMATCH_FUNC void MainMenu__ListState_CloseOptions(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenu__DrawTitle(work, work->list->title, 40, 16);
    BOOL done = MainMenu__DrawOptionsOut(work, work->listTimer);

    if (work->list->canGoBack != 0 && (u32)work->listTimer < OPTION_TIME)
    {
        s32 time  = work->listTimer;
        s32 x = InterpolateEased(16, 16, OPTION_TIME, time, CURVE_EASE);
        s32 y = InterpolateEased(176, 208, OPTION_TIME, time, CURVE_EASE);
        MainMenu__DrawBackButton(work, x, y, FALSE);
        done = FALSE;
    }

    if (done)
        work->listState = MainMenu__ListState_Fade;
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #4
	mov r1, #0x65
	mov r5, r0
	lsl r1, r1, #2
	ldr r1, [r5, r1]
	mov r2, #0x28
	ldrh r1, [r1, #0x12]
	mov r3, #0x10
	bl MainMenu__DrawTitle
	mov r1, #0x19
	lsl r1, r1, #4
	ldr r1, [r5, r1]
	mov r0, r5
	bl MainMenu__DrawOptionsOut
	mov r1, #0x65
	lsl r1, r1, #2
	ldr r2, [r5, r1]
	ldrh r2, [r2, #0x14]
	cmp r2, #0
	beq _02154556
	sub r1, r1, #4
	ldr r4, [r5, r1]
	cmp r4, #0xc
	bhs _02154556
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0x10
	mov r1, r0
	mov r2, #0xc
	mov r3, r4
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r6, r0, #0x10
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0xb0
	mov r1, #0xd0
	mov r2, #0xc
	mov r3, r4
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r2, r0, #0x10
	mov r0, r5
	mov r1, r6
	mov r3, #0
	bl MainMenu__DrawBackButton
	mov r0, #0
_02154556:
	cmp r0, #0
	beq _02154562
	mov r0, #0x1a
	ldr r1, =MainMenu__ListState_Fade
	lsl r0, r0, #4
	str r1, [r5, r0]
_02154562:
	add sp, #4
	pop {r3, r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The options and then the whole menu leave
NONMATCH_FUNC void MainMenu__ListState_CloseMenu(MainMenu *work)
{
#ifdef NON_MATCHING
    BOOL done = TRUE;
    s16 y;

    if (!MainMenu__DrawOptionsOut(work, work->listTimer))
        done = FALSE;

    if (work->list->canGoBack != 0 && (u32)work->listTimer < OPTION_TIME)
    {
        s32 time  = work->listTimer;
        s32 x     = InterpolateEased(16, 16, OPTION_TIME, time, CURVE_EASE);
        s32 backY = InterpolateEased(176, 208, OPTION_TIME, time, CURVE_EASE);
        MainMenu__DrawBackButton(work, x, backY, FALSE);
        done = FALSE;
    }

    if ((u32)work->listTimer < 16)
        y = 0;
    else
        y = InterpolateEased(0, 192, OPTION_TIME, work->listTimer - 16, 0);

    MainMenu__SetListPosition(work, 0, y);

    if ((u32)work->listTimer < 28)
        done = FALSE;

    MainMenu__DrawTitle(work, work->list->title, 40, y + 16);

    if (work->listTimer == 16)
    {
        if ((work->list->flags[work->selection] & OPTION_FADES_SCREEN) != 0)
            MainMenu__SetBrightness(work, -16);

        if ((work->list->flags[work->selection] & OPTION_FADES_OTHER) != 0)
            MainMenu__SetOtherBrightness(work, -16);

        if ((work->list->flags[work->selection] & OPTION_FADES_MUSIC) != 0)
            FadeSysTrack(TRACK_FADE);
    }

    if (done)
        work->listState = MainMenu__ListState_Fade;
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #4
	mov r1, #0x19
	mov r5, r0
	lsl r1, r1, #4
	ldr r1, [r5, r1]
	mov r6, #1
	bl MainMenu__DrawOptionsOut
	cmp r0, #0
	bne _02154584
	mov r6, #0
_02154584:
	mov r0, #0x65
	lsl r0, r0, #2
	ldr r1, [r5, r0]
	ldrh r1, [r1, #0x14]
	cmp r1, #0
	beq _021545D0
	sub r0, r0, #4
	ldr r4, [r5, r0]
	cmp r4, #0xc
	bhs _021545D0
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0x10
	mov r1, r0
	mov r2, #0xc
	mov r3, r4
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r6, r0, #0x10
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0xb0
	mov r1, #0xd0
	mov r2, #0xc
	mov r3, r4
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r2, r0, #0x10
	mov r0, r5
	mov r1, r6
	mov r3, #0
	bl MainMenu__DrawBackButton
	mov r6, #0
_021545D0:
	mov r0, #0x19
	lsl r0, r0, #4
	ldr r3, [r5, r0]
	cmp r3, #0x10
	bhs _021545DE
	mov r4, #0
	b _021545F0
_021545DE:
	mov r0, #0
	mov r1, #0xc0
	mov r2, #0xc
	sub r3, #0x10
	str r0, [sp]
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r4, r0, #0x10
_021545F0:
	mov r0, r5
	mov r1, #0
	mov r2, r4
	bl MainMenu__SetListPosition
	mov r0, #0x19
	lsl r0, r0, #4
	ldr r0, [r5, r0]
	cmp r0, #0x1c
	bhs _02154606
	mov r6, #0
_02154606:
	mov r1, #0x65
	lsl r1, r1, #2
	ldr r1, [r5, r1]
	add r4, #0x10
	ldrh r1, [r1, #0x12]
	lsl r3, r4, #0x10
	mov r0, r5
	mov r2, #0x28
	asr r3, r3, #0x10
	bl MainMenu__DrawTitle
	mov r1, #0x19
	lsl r1, r1, #4
	ldr r0, [r5, r1]
	cmp r0, #0x10
	bne _0215467C
	add r0, r1, #4
	add r1, #0xc
	ldr r2, [r5, r0]
	ldrh r0, [r5, r1]
	mov r1, #2
	lsl r0, r0, #1
	add r0, r2, r0
	ldrh r0, [r0, #8]
	tst r0, r1
	beq _02154642
	mov r0, r5
	sub r1, #0x12
	bl MainMenu__SetBrightness
_02154642:
	mov r0, #0x65
	lsl r0, r0, #2
	ldr r1, [r5, r0]
	add r0, #8
	ldrh r0, [r5, r0]
	lsl r0, r0, #1
	add r0, r1, r0
	ldrh r0, [r0, #8]
	mov r1, #4
	tst r0, r1
	beq _02154660
	mov r0, r5
	sub r1, #0x14
	bl MainMenu__SetOtherBrightness
_02154660:
	mov r0, #0x65
	lsl r0, r0, #2
	ldr r1, [r5, r0]
	add r0, #8
	ldrh r0, [r5, r0]
	lsl r0, r0, #1
	add r0, r1, r0
	ldrh r1, [r0, #8]
	mov r0, #8
	tst r0, r1
	beq _0215467C
	mov r0, #0xc
	bl FadeSysTrack
_0215467C:
	cmp r6, #0
	beq _02154688
	mov r0, #0x1a
	ldr r1, =MainMenu__ListState_Fade
	lsl r0, r0, #4
	str r1, [r5, r0]
_02154688:
	add sp, #4
	pop {r3, r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the screens to fade, then the list is done
NONMATCH_FUNC void MainMenu__ListState_Fade(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenu__SetBackArea(work, FALSE);

    if ((work->list->flags[work->selection] & OPTION_CLOSES_MENU) == 0)
        MainMenu__DrawTitle(work, work->list->title, 40, 16);

    if ((work->list->flags[work->selection] & OPTION_FADES_SCREEN) != 0)
    {
        MainMenu__SetBrightness(work, -16);
        if (!MainMenu__IsBrightnessDone(work))
            return;
    }

    if ((work->list->flags[work->selection] & OPTION_FADES_OTHER) != 0)
    {
        MainMenu__SetOtherBrightness(work, -16);
        if (!MainMenu__IsOtherBrightnessDone(work))
            return;
    }

    work->listState = NULL;
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0
	mov r4, r0
	bl MainMenu__SetBackArea
	mov r0, #0x65
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r0, #8
	ldrh r0, [r4, r0]
	lsl r0, r0, #1
	add r0, r1, r0
	ldrh r2, [r0, #8]
	mov r0, #1
	tst r0, r2
	bne _021546BC
	ldrh r1, [r1, #0x12]
	mov r0, r4
	mov r2, #0x28
	mov r3, #0x10
	bl MainMenu__DrawTitle
_021546BC:
	mov r0, #0x65
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r0, #8
	ldrh r0, [r4, r0]
	lsl r0, r0, #1
	add r0, r1, r0
	ldrh r0, [r0, #8]
	mov r1, #2
	tst r0, r1
	beq _021546E4
	mov r0, r4
	sub r1, #0x12
	bl MainMenu__SetBrightness
	mov r0, r4
	bl MainMenu__IsBrightnessDone
	cmp r0, #0
	beq _02154714
_021546E4:
	mov r0, #0x65
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r0, #8
	ldrh r0, [r4, r0]
	lsl r0, r0, #1
	add r0, r1, r0
	ldrh r0, [r0, #8]
	mov r1, #4
	tst r0, r1
	beq _0215470C
	mov r0, r4
	sub r1, #0x14
	bl MainMenu__SetOtherBrightness
	mov r0, r4
	bl MainMenu__IsOtherBrightnessDone
	cmp r0, #0
	beq _02154714
_0215470C:
	mov r0, #0x1a
	mov r1, #0
	lsl r0, r0, #4
	str r1, [r4, r0]
_02154714:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the options sliding up, one after the other; TRUE when all are in place
NONMATCH_FUNC BOOL MainMenu__DrawOptionsIn(MainMenu *work, s32 time)
{
#ifdef NON_MATCHING
    BOOL done = TRUE;
    s16 y     = 56;
    u32 i;

    for (i = 0; i < OPTION_COUNT; i++)
    {
        if (work->list->option[i] < OPTION_KINDS)
        {
            if (time >= 0)
            {
                if (time < OPTION_TIME)
                {
                    done = FALSE;
                    s16 top = InterpolateEased(y + 192, y, OPTION_TIME, time, CURVE_EASE);
                    MainMenu__DrawOption(work, work->list->option[i], 0, 48, top, FALSE, FALSE);
                }
                else
                {
                    MainMenu__DrawOption(work, work->list->option[i], 0, 48, y, FALSE, FALSE);
                }
            }
            else
            {
                done = FALSE;
            }

            time -= 4;
        }

        y += 28;
    }

    return done;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x14
	mov r7, r0
	mov r0, #1
	mov r5, #0
	mov r6, r1
	mov r4, #0x38
	str r0, [sp, #0xc]
	str r5, [sp, #0x10]
_0215472A:
	mov r0, #0x65
	lsl r0, r0, #2
	ldr r0, [r7, r0]
	ldrh r1, [r0, r5]
	cmp r1, #6
	bhs _02154790
	cmp r6, #0
	bge _02154740
	mov r0, #0
	str r0, [sp, #0xc]
	b _0215478E
_02154740:
	cmp r6, #0xc
	bge _0215477C
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, r4
	add r0, #0xc0
	mov r1, r4
	mov r2, #0xc
	mov r3, r6
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r1, #0x65
	str r0, [sp, #8]
	lsl r1, r1, #2
	ldr r1, [r7, r1]
	mov r0, r7
	ldrh r1, [r1, r5]
	mov r2, #0
	mov r3, #0x30
	bl MainMenu__DrawOption
	b _0215478E
_0215477C:
	str r4, [sp]
	mov r0, #0
	str r0, [sp, #4]
	str r0, [sp, #8]
	mov r0, r7
	mov r2, #0
	mov r3, #0x30
	bl MainMenu__DrawOption
_0215478E:
	sub r6, r6, #4
_02154790:
	add r4, #0x1c
	lsl r0, r4, #0x10
	asr r4, r0, #0x10
	ldr r0, [sp, #0x10]
	add r5, r5, #2
	add r0, r0, #1
	str r0, [sp, #0x10]
	cmp r0, #4
	blt _0215472A
	ldr r0, [sp, #0xc]
	add sp, #0x14
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the options sliding down, from the last one; TRUE when all are gone
NONMATCH_FUNC BOOL MainMenu__DrawOptionsOut(MainMenu *work, s32 time)
{
#ifdef NON_MATCHING
    BOOL done = TRUE;
    s16 y     = 140;
    s32 i;

    for (i = OPTION_COUNT - 1; i >= 0; i--)
    {
        if (work->list->option[i] < OPTION_KINDS)
        {
            s32 anim = i == work->selection ? 1 : 0;

            if (time < 0)
            {
                MainMenu__DrawOption(work, work->list->option[i], anim, 48, y, FALSE, FALSE);
                done = FALSE;
            }
            else if (time < OPTION_TIME)
            {
                done    = FALSE;
                s16 top = InterpolateEased(y, y + 192, OPTION_TIME, time, 0);
                MainMenu__DrawOption(work, work->list->option[i], anim, 48, top, FALSE, FALSE);
            }

            time -= 4;
        }

        y -= 28;
    }

    return done;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x18
	mov r6, r0
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #3
	mov r5, r1
	mov r4, #0x8c
	str r0, [sp, #0x10]
	mov r7, #6
_021547BC:
	mov r0, #0x65
	lsl r0, r0, #2
	ldr r0, [r6, r0]
	ldrh r1, [r0, r7]
	cmp r1, #6
	bhs _02154832
	mov r0, #0x67
	lsl r0, r0, #2
	ldrh r2, [r6, r0]
	ldr r0, [sp, #0x10]
	cmp r0, r2
	bne _021547DA
	mov r0, #1
	str r0, [sp, #0xc]
	b _021547DE
_021547DA:
	mov r0, #0
	str r0, [sp, #0xc]
_021547DE:
	cmp r5, #0
	bge _021547FA
	str r4, [sp]
	mov r0, #0
	str r0, [sp, #4]
	str r0, [sp, #8]
	ldr r2, [sp, #0xc]
	mov r0, r6
	mov r3, #0x30
	bl MainMenu__DrawOption
	mov r0, #0
	str r0, [sp, #0x14]
	b _02154830
_021547FA:
	cmp r5, #0xc
	bge _02154830
	mov r0, #0
	mov r1, r4
	str r0, [sp, #0x14]
	str r0, [sp]
	mov r0, r4
	add r1, #0xc0
	mov r2, #0xc
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r1, #0x65
	str r0, [sp, #8]
	lsl r1, r1, #2
	ldr r1, [r6, r1]
	ldr r2, [sp, #0xc]
	ldrh r1, [r1, r7]
	mov r0, r6
	mov r3, #0x30
	bl MainMenu__DrawOption
_02154830:
	sub r5, r5, #4
_02154832:
	sub r4, #0x1c
	lsl r0, r4, #0x10
	asr r4, r0, #0x10
	ldr r0, [sp, #0x10]
	sub r7, r7, #2
	sub r0, r0, #1
	str r0, [sp, #0x10]
	bpl _021547BC
	ldr r0, [sp, #0x14]
	add sp, #0x18
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the options in place, the chosen one with its own look
NONMATCH_FUNC void MainMenu__DrawOptions(MainMenu *work, s32 chosenAnim)
{
#ifdef NON_MATCHING
    u32 i;

    for (i = 0; i < OPTION_COUNT; i++)
    {
        u16 option = work->list->option[i];
        if (option < OPTION_KINDS)
        {
            BOOL pressed = FALSE;
            s32 anim;

            if (work->selection == i)
            {
                anim = chosenAnim;
                if ((u32)work->cursorTimer < 3)
                    pressed = TRUE;
            }
            else
            {
                anim = 0;
            }

            MainMenu__DrawOption(work, option, anim, 48, 56 + i * 28, FALSE, pressed);
        }
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x10
	mov r7, #0
	mov r5, r0
	str r1, [sp, #0xc]
	mov r6, r7
	mov r4, #0x38
_02154856:
	mov r0, #0x65
	lsl r0, r0, #2
	ldr r0, [r5, r0]
	ldrh r3, [r0, r6]
	cmp r3, #6
	bhs _02154896
	mov r1, #0x67
	lsl r1, r1, #2
	ldrh r1, [r5, r1]
	mov r0, #0
	cmp r1, r7
	bne _0215487E
	mov r1, #0x66
	lsl r1, r1, #2
	ldr r1, [r5, r1]
	ldr r2, [sp, #0xc]
	cmp r1, #3
	bhs _02154880
	mov r0, #1
	b _02154880
_0215487E:
	mov r2, r0
_02154880:
	lsl r1, r4, #0x10
	asr r1, r1, #0x10
	str r1, [sp]
	mov r1, #0
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r1, r3
	mov r0, r5
	mov r3, #0x30
	bl MainMenu__DrawOption
_02154896:
	add r7, r7, #1
	add r6, r6, #2
	add r4, #0x1c
	cmp r7, #4
	blt _02154856
	add sp, #0x10
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The list is on the screen: does what was chosen
NONMATCH_FUNC void MainMenu__State_List(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenu__ProcessList(work);

    if (!MainMenu__IsListDone(work))
        return;

    if (MainMenu__IsSeaMapUnlocked())
    {
        switch (MainMenu__GetSelection(work))
        {
            case 0:
                if (MainMenu__IsCharacterSelectUnlocked())
                    MainMenu__SetState(work, MainMenu__State_OpenCharacterSelect);
                else
                    MainMenu__SetState(work, MainMenu__State_OpenStageSelect);
                break;

            case 1:
                work->drawMenuBackground = FALSE;
                MainMenu__SetState(work, MainMenu__State_OpenSeaMap);
                break;

            case 2:
                if (SaveGame_CheckPlayerHasSavedFlag())
                {
                    MainMenu__SetList(work, FALSE, 2, &MainMenu__saveList);
                    MainMenu__SetState(work, MainMenu__State_ConfirmSave);
                }
                else
                {
                    SaveGame_SetPlayerHasSavedFlag();
                    MainMenu__SetState(work, MainMenu__State_Save);
                }
                break;

            case 3:
                MainMenu__SetState(work, MainMenu__State_InitCollection);
                break;

            default:
                MainMenu__SetExit(work, MAINMENU_EXIT_3);
                MainMenu__SetState(work, NULL);
                break;
        }
    }
    else
    {
        switch (MainMenu__GetSelection(work))
        {
            case 1:
                if (SaveGame_CheckPlayerHasSavedFlag())
                {
                    MainMenu__SetList(work, FALSE, 2, &MainMenu__saveList);
                    MainMenu__SetState(work, MainMenu__State_ConfirmSave);
                }
                else
                {
                    SaveGame_SetPlayerHasSavedFlag();
                    MainMenu__SetState(work, MainMenu__State_Save);
                }
                break;

            case 2:
                MainMenu__SetState(work, MainMenu__State_InitCollection);
                break;

            default:
                MainMenu__SetExit(work, MAINMENU_EXIT_3);
                MainMenu__SetState(work, NULL);
                break;
        }
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl MainMenu__ProcessList
	mov r0, r4
	bl MainMenu__IsListDone
	cmp r0, #0
	beq _021549A8
	bl MainMenu__IsSeaMapUnlocked
	cmp r0, #0
	beq _02154952
	mov r0, r4
	bl MainMenu__GetSelection
	cmp r0, #3
	bhi _02154940
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_021548D4:
	.hword _021548DC - _021548D4 - 2
	.hword _021548F8 - _021548D4 - 2
	.hword _0215490A - _021548D4 - 2
	.hword _02154936 - _021548D4 - 2
_021548DC:
	bl MainMenu__IsCharacterSelectUnlocked
	cmp r0, #0
	beq _021548EE
	ldr r1, =MainMenu__State_OpenCharacterSelect
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
_021548EE:
	ldr r1, =MainMenu__State_OpenStageSelect
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
_021548F8:
	mov r0, r4
	mov r1, #0
	add r0, #0xc8
	str r1, [r0]
	ldr r1, =MainMenu__State_OpenSeaMap
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
_0215490A:
	bl SaveGame_CheckPlayerHasSavedFlag
	cmp r0, #0
	beq _02154928
	ldr r3, =MainMenu__saveList
	mov r0, r4
	mov r1, #0
	mov r2, #2
	bl MainMenu__SetList
	ldr r1, =MainMenu__State_ConfirmSave
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
_02154928:
	bl SaveGame_SetPlayerHasSavedFlag
	ldr r1, =MainMenu__State_Save
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
_02154936:
	ldr r1, =MainMenu__State_InitCollection
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
_02154940:
	mov r0, r4
	mov r1, #3
	bl MainMenu__SetExit
	mov r0, r4
	mov r1, #0
	bl MainMenu__SetState
	pop {r4, pc}
_02154952:
	mov r0, r4
	bl MainMenu__GetSelection
	cmp r0, #1
	beq _02154962
	cmp r0, #2
	beq _0215498E
	b _02154998
_02154962:
	bl SaveGame_CheckPlayerHasSavedFlag
	cmp r0, #0
	beq _02154980
	ldr r3, =MainMenu__saveList
	mov r0, r4
	mov r1, #0
	mov r2, #2
	bl MainMenu__SetList
	ldr r1, =MainMenu__State_ConfirmSave
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
_02154980:
	bl SaveGame_SetPlayerHasSavedFlag
	ldr r1, =MainMenu__State_Save
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
_0215498E:
	ldr r1, =MainMenu__State_InitCollection
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
_02154998:
	mov r0, r4
	mov r1, #3
	bl MainMenu__SetExit
	mov r0, r4
	mov r1, #0
	bl MainMenu__SetState
_021549A8:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The list of the menu, which depends on whether the sea chart is there
NONMATCH_FUNC const MainMenuList *MainMenu__GetMainList(void)
{
#ifdef NON_MATCHING
    if (MainMenu__IsSeaMapUnlocked())
        return &MainMenu__mainList;

    return &MainMenu__firstList;
#else
    // clang-format off
	push {r3, lr}
	bl MainMenu__IsSeaMapUnlocked
	cmp r0, #0
	beq _021549D6
	ldr r0, =MainMenu__mainList
	pop {r3, pc}
_021549D6:
	ldr r0, =MainMenu__firstList
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Asks whether to save over what is saved
NONMATCH_FUNC void MainMenu__State_ConfirmSave(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenu__ProcessList(work);

    if (!MainMenu__IsListDone(work))
        return;

    switch (MainMenu__GetSelection(work))
    {
        case 1:
            MainMenu__SetState(work, MainMenu__State_Save);
            break;

        case 2:
            MainMenu__SetList(work, FALSE, 0, MainMenu__GetMainList());
            MainMenu__SetState(work, MainMenu__State_List);
            break;

        default:
            MainMenu__SetList(work, FALSE, 0, MainMenu__GetMainList());
            MainMenu__SetState(work, MainMenu__State_List);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl MainMenu__ProcessList
	mov r0, r4
	bl MainMenu__IsListDone
	cmp r0, #0
	beq _02154A46
	mov r0, r4
	bl MainMenu__GetSelection
	cmp r0, #1
	beq _02154A06
	cmp r0, #2
	beq _02154A10
	b _02154A2C
_02154A06:
	ldr r1, =MainMenu__State_Save
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
_02154A10:
	mov r0, r4
	bl MainMenu__GetMainList
	mov r1, #0
	mov r3, r0
	mov r0, r4
	mov r2, r1
	bl MainMenu__SetList
	ldr r1, =MainMenu__State_List
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
_02154A2C:
	mov r0, r4
	bl MainMenu__GetMainList
	mov r1, #0
	mov r3, r0
	mov r0, r4
	mov r2, r1
	bl MainMenu__SetList
	ldr r1, =MainMenu__State_List
	mov r0, r4
	bl MainMenu__SetState
_02154A46:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Starts to save
NONMATCH_FUNC void MainMenu__State_Save(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenu__DrawTitle(work, 3, 40, 16);
    CreateSaveGameWorker(&work->saveWorker, SAVE_TYPE_ALL, 24);
    MainMenu__SetState(work, MainMenu__State_WaitSave);
#else
    // clang-format off
	push {r4, lr}
	mov r1, #3
	mov r2, #0x28
	mov r3, #0x10
	mov r4, r0
	bl MainMenu__DrawTitle
	ldr r0, =0x00002534
	mov r1, #0
	add r0, r4, r0
	mov r2, #0x18
	bl CreateSaveGameWorker
	ldr r1, =MainMenu__State_WaitSave
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the save to end
NONMATCH_FUNC void MainMenu__State_WaitSave(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenu__DrawTitle(work, 3, 40, 16);

    if (AwaitSaveGameCompletion(&work->saveWorker))
    {
        if (GetSaveGameSuccess(&work->saveWorker))
        {
            work->saveTimer = 0;
            MainMenu__SetState(work, MainMenu__State_SaveDone);
            MainMenu__PlayDecideSfx();
        }
        else
        {
            MainMenu__SetState(work, MainMenu__State_SaveFailed);
            MainMenu__SetOtherBrightness(work, -16);
            renderCoreGFXControlB.brightness = -16;
            renderCoreGFXControlA.brightness = renderCoreGFXControlB.brightness;
        }
    }
#else
    // clang-format off
	push {r4, lr}
	mov r1, #3
	mov r2, #0x28
	mov r3, #0x10
	mov r4, r0
	bl MainMenu__DrawTitle
	ldr r0, =0x00002534
	add r0, r4, r0
	bl AwaitSaveGameCompletion
	cmp r0, #0
	beq _02154ADA
	ldr r0, =0x00002534
	add r0, r4, r0
	bl GetSaveGameSuccess
	cmp r0, #0
	beq _02154AB8
	ldr r0, =0x00002464
	mov r1, #0
	str r1, [r4, r0]
	ldr r1, =MainMenu__State_SaveDone
	mov r0, r4
	bl MainMenu__SetState
	mov r0, r4
	bl MainMenu__PlayDecideSfx
	pop {r4, pc}
_02154AB8:
	ldr r1, =MainMenu__State_SaveFailed
	mov r0, r4
	bl MainMenu__SetState
	mov r1, #0xf
	mov r0, r4
	mvn r1, r1
	bl MainMenu__SetOtherBrightness
	mov r0, #0xf
	ldr r1, =renderCoreGFXControlB+0x00000040
	mvn r0, r0
	strh r0, [r1, #0x18]
	mov r0, #0x18
	ldrsh r1, [r1, r0]
	ldr r0, =renderCoreGFXControlA+0x00000040
	strh r1, [r0, #0x18]
_02154ADA:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The sound of a choice
NONMATCH_FUNC void MainMenu__PlayDecideSfx(void)
{
#ifdef NON_MATCHING
    PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
#else
    // clang-format off
	ldr r3, =PlaySysMenuNavSfx
	mov r0, #0
	bx r3
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Says that the game has been saved
NONMATCH_FUNC void MainMenu__State_SaveDone(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenu__DrawTitle(work, 4, 40, 16);

    if ((u32)++work->saveTimer >= SAVE_DONE_TIME)
    {
        MainMenu__SetList(work, FALSE, 0, MainMenu__GetMainList());
        MainMenu__SetState(work, MainMenu__State_List);
    }
#else
    // clang-format off
	push {r4, lr}
	mov r1, #4
	mov r2, #0x28
	mov r3, #0x10
	mov r4, r0
	bl MainMenu__DrawTitle
	ldr r0, =0x00002464
	ldr r1, [r4, r0]
	add r1, r1, #1
	str r1, [r4, r0]
	ldr r0, [r4, r0]
	cmp r0, #0x78
	blo _02154B36
	mov r0, r4
	bl MainMenu__GetMainList
	mov r1, #0
	mov r3, r0
	mov r0, r4
	mov r2, r1
	bl MainMenu__SetList
	ldr r1, =MainMenu__State_List
	mov r0, r4
	bl MainMenu__SetState
_02154B36:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The save failed: leaves to the screen that tells it
NONMATCH_FUNC void MainMenu__State_SaveFailed(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenu__SetExit(work, MAINMENU_EXIT_SAVE_FAILED);
    MainMenu__SetState(work, NULL);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r1, #5
	bl MainMenu__SetExit
	mov r0, r4
	mov r1, #0
	bl MainMenu__SetState
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Clears the screen for the collection
NONMATCH_FUNC void MainMenu__State_InitCollection(MainMenu *work)
{
#ifdef NON_MATCHING
    u32 vram = work->useEngineB == GRAPHICS_ENGINE_A ? HW_BG_VRAM : HW_DB_BG_VRAM;

    work->tab                  = TAB_MATERIALS;
    work->cursor[TAB_MATERIALS] = 0;
    work->cursor[TAB_EMERALDS]  = 0;
    work->cursor[TAB_MEDALS]    = 0;
    work->windowStep           = 0;

    MainMenu__SetBackArea(work, FALSE);
    MainMenu__SetPlaneVisible(work, 0, FALSE);
    MainMenu__SetPlaneVisible(work, 1, FALSE);

    VRAMSystem__GFXControl[work->useEngineB]->bgPosition[0].x = 0;
    VRAMSystem__GFXControl[work->useEngineB]->bgPosition[0].y = 0;
    VRAMSystem__GFXControl[work->useEngineB]->bgPosition[1].x = 0;
    VRAMSystem__GFXControl[work->useEngineB]->bgPosition[1].y = 0;

    MIi_CpuClearFast(0, (void *)(vram + 0x3000), 0x800);
    MIi_CpuClear32(0, (void *)(vram + 0xC000), 0x20);
    MIi_CpuClearFast(0, (void *)(vram + 0x3800), 0x800);
    MIi_CpuClear32(0, (void *)(vram + 0x10000), 0x20);

    FontAnimator__LoadMappingsFunc(&work->fontAnimator);
    FontAnimator__LoadPaletteFunc(&work->fontAnimator);
    FontAnimator__SetMsgSequence(&work->fontAnimator, MainMenu__GetMessageSequence(work));

    work->animTimer = 0;
    MainMenu__SetState(work, MainMenu__State_OpenCollection);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0]
	cmp r0, #0
	bne _02154B64
	mov r4, #6
	lsl r4, r4, #0x18
	b _02154B68
_02154B64:
	mov r4, #0x62
	lsl r4, r4, #0x14
_02154B68:
	ldr r2, =0x000022D0
	mov r1, #0
	str r1, [r5, r2]
	add r0, r2, #4
	strh r1, [r5, r0]
	add r0, r2, #6
	strh r1, [r5, r0]
	mov r0, r2
	add r0, #8
	strh r1, [r5, r0]
	add r2, #0x10
	mov r0, r5
	str r1, [r5, r2]
	bl MainMenu__SetBackArea
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl MainMenu__SetPlaneVisible
	mov r0, r5
	mov r1, #1
	mov r2, #0
	bl MainMenu__SetPlaneVisible
	ldr r1, [r5, #0]
	mov r0, #0
	lsl r2, r1, #2
	ldr r1, =VRAMSystem__GFXControl
	ldr r2, [r1, r2]
	strh r0, [r2]
	ldr r2, [r5, #0]
	lsl r2, r2, #2
	ldr r2, [r1, r2]
	strh r0, [r2, #2]
	ldr r2, [r5, #0]
	lsl r2, r2, #2
	ldr r2, [r1, r2]
	strh r0, [r2, #4]
	ldr r2, [r5, #0]
	lsl r2, r2, #2
	ldr r1, [r1, r2]
	mov r2, #2
	strh r0, [r1, #6]
	mov r1, #3
	lsl r1, r1, #0xc
	add r1, r4, r1
	lsl r2, r2, #0xa
	bl MIi_CpuClearFast
	mov r1, #3
	lsl r1, r1, #0xe
	mov r0, #0
	add r1, r4, r1
	mov r2, #0x20
	bl MIi_CpuClear32
	mov r1, #0xe
	lsl r1, r1, #0xa
	mov r2, #2
	mov r0, #0
	add r1, r4, r1
	lsl r2, r2, #0xa
	bl MIi_CpuClearFast
	mov r1, #1
	lsl r1, r1, #0x10
	mov r0, #0
	add r1, r4, r1
	mov r2, #0x20
	bl MIi_CpuClear32
	ldr r0, =0x00002390
	add r0, r5, r0
	bl FontAnimator__LoadMappingsFunc
	ldr r0, =0x00002390
	add r0, r5, r0
	bl FontAnimator__LoadPaletteFunc
	mov r0, r5
	bl MainMenu__GetMessageSequence
	mov r1, r0
	ldr r0, =0x00002390
	add r0, r5, r0
	bl FontAnimator__SetMsgSequence
	ldr r0, =0x000022DC
	mov r1, #0
	str r1, [r5, r0]
	ldr r1, =MainMenu__State_OpenCollection
	mov r0, r5
	bl MainMenu__SetState
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The parts of the collection come in
NONMATCH_FUNC void MainMenu__State_OpenCollection(MainMenu *work)
{
#ifdef NON_MATCHING
    BOOL done = TRUE;

    if (!MainMenu__AnimHeadingIn(work, work->animTimer))
        done = FALSE;
    if (!MainMenu__AnimRingsIn(work, work->animTimer))
        done = FALSE;
    if (!MainMenu__AnimTabsIn(work, work->animTimer))
        done = FALSE;
    if (!MainMenu__AnimWindowOpen(work, work->animTimer))
        done = FALSE;
    if (!MainMenu__AnimBorderIn(work, work->animTimer))
        done = FALSE;
    if (!MainMenu__AnimBackIn(work, work->animTimer))
        done = FALSE;

    work->animTimer++;
    FontAnimator__LoadCharacters(&work->fontAnimator, 1);

    if (done)
    {
        MainMenu__SetBackArea(work, TRUE);
        FontAnimator__LoadCharacters(&work->fontAnimator, 0);
        FontAnimator__Draw(&work->fontAnimator);
        work->animTimer  = 0;
        work->windowStep = 0;
        MainMenu__SetState(work, MainMenu__State_Collection);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r1, =0x000022DC
	mov r5, r0
	ldr r1, [r5, r1]
	mov r4, #1
	bl MainMenu__AnimHeadingIn
	cmp r0, #0
	bne _02154C50
	mov r4, #0
_02154C50:
	ldr r1, =0x000022DC
	mov r0, r5
	ldr r1, [r5, r1]
	bl MainMenu__AnimRingsIn
	cmp r0, #0
	bne _02154C60
	mov r4, #0
_02154C60:
	ldr r1, =0x000022DC
	mov r0, r5
	ldr r1, [r5, r1]
	bl MainMenu__AnimTabsIn
	cmp r0, #0
	bne _02154C70
	mov r4, #0
_02154C70:
	ldr r1, =0x000022DC
	mov r0, r5
	ldr r1, [r5, r1]
	bl MainMenu__AnimWindowOpen
	cmp r0, #0
	bne _02154C80
	mov r4, #0
_02154C80:
	ldr r1, =0x000022DC
	mov r0, r5
	ldr r1, [r5, r1]
	bl MainMenu__AnimBorderIn
	cmp r0, #0
	bne _02154C90
	mov r4, #0
_02154C90:
	ldr r1, =0x000022DC
	mov r0, r5
	ldr r1, [r5, r1]
	bl MainMenu__AnimBackIn
	cmp r0, #0
	bne _02154CA0
	mov r4, #0
_02154CA0:
	ldr r0, =0x000022DC
	ldr r1, [r5, r0]
	add r1, r1, #1
	str r1, [r5, r0]
	add r0, #0xb4
	add r0, r5, r0
	mov r1, #1
	bl FontAnimator__LoadCharacters
	cmp r4, #0
	beq _02154CE2
	mov r0, r5
	mov r1, #1
	bl MainMenu__SetBackArea
	ldr r0, =0x00002390
	mov r1, #0
	add r0, r5, r0
	bl FontAnimator__LoadCharacters
	ldr r0, =0x00002390
	add r0, r5, r0
	bl FontAnimator__Draw
	ldr r0, =0x000022DC
	mov r1, #0
	str r1, [r5, r0]
	add r0, r0, #4
	str r1, [r5, r0]
	ldr r1, =MainMenu__State_Collection
	mov r0, r5
	bl MainMenu__SetState
_02154CE2:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player looks at the collection
NONMATCH_FUNC void MainMenu__State_Collection(MainMenu *work)
{
#ifdef NON_MATCHING
    BOOL moved = FALSE;
    BOOL back  = FALSE;

    if ((padInput.btnPress & PAD_BUTTON_R) != 0 || MainMenu__IsTabRightTouched(work))
    {
        if (work->tab < TAB_COUNT - 1)
            work->tab = work->tab + 1;
        else
            work->tab = 0;
        moved = TRUE;
    }
    else if ((padInput.btnPress & PAD_BUTTON_L) != 0 || MainMenu__IsTabLeftTouched(work))
    {
        if (work->tab > 0)
            work->tab = work->tab - 1;
        else
            work->tab = TAB_COUNT - 1;
        moved = TRUE;
    }

    u16 repeat = padInput.btnPressRepeat;
    BOOL left  = (repeat & PAD_KEY_LEFT) != 0;
    BOOL up    = (repeat & PAD_KEY_UP) != 0;
    BOOL right = (repeat & PAD_KEY_RIGHT) != 0;
    BOOL down  = (repeat & PAD_KEY_DOWN) != 0;

    switch (work->tab)
    {
        case TAB_MATERIALS: {
            // a row of 4 and one of 5
            u16 cursor = work->cursor[TAB_MATERIALS];

            if (left)
            {
                if (cursor == 0)
                    cursor = 3;
                else if (cursor == 4)
                    cursor = 8;
                else
                    cursor--;
            }

            if (right)
            {
                if (cursor == 3)
                    cursor = 0;
                else if (cursor == 8)
                    cursor = 4;
                else
                    cursor++;
            }

            if (up || down)
            {
                if (cursor < 4)
                    cursor += 4;
                else if (cursor < 8)
                    cursor -= 4;
                else
                    cursor = 3;
            }

            u16 touched = MainMenu__GetTouchedMaterial();
            if (touched < MATERIAL_KINDS)
                cursor = touched;

            if (cursor != work->cursor[TAB_MATERIALS])
            {
                work->cursor[TAB_MATERIALS] = cursor;
                moved                       = TRUE;
            }
        }
        break;

        case TAB_EMERALDS: {
            u16 cursor = work->cursor[TAB_EMERALDS];

            if (left)
            {
                if (cursor == 0 || cursor == 7)
                    cursor += 6;
                else
                    cursor--;
            }

            if (right)
            {
                if (cursor == 6 || cursor == 13)
                    cursor -= 6;
                else
                    cursor++;
            }

            if (up || down)
            {
                if (cursor < 7)
                    cursor += 7;
                else
                    cursor -= 7;
            }

            u16 touched = MainMenu__GetTouchedGridItem();
            if (touched < MEDAL_COUNT)
                cursor = touched;

            if (cursor != work->cursor[TAB_EMERALDS])
            {
                work->cursor[TAB_EMERALDS] = cursor;
                moved                      = TRUE;
            }
        }
        break;

        case TAB_MEDALS: {
            u16 cursor = work->cursor[TAB_MEDALS];

            if (left)
            {
                if (cursor == 0 || cursor == 7)
                    cursor += 6;
                else
                    cursor--;
            }

            if (right)
            {
                if (cursor == 6 || cursor == 13)
                    cursor -= 6;
                else
                    cursor++;
            }

            if (up || down)
            {
                if (cursor < 7)
                    cursor += 7;
                else
                    cursor -= 7;
            }

            u16 touched = MainMenu__GetTouchedGridItem();
            if (touched < MEDAL_COUNT)
                cursor = touched;

            if (cursor != work->cursor[TAB_MEDALS])
            {
                work->cursor[TAB_MEDALS] = cursor;
                moved                    = TRUE;
            }
        }
        break;
    }

    if ((padInput.btnPress & PAD_BUTTON_B) != 0 || MainMenu__IsBackTapped(work))
        back = TRUE;

    MainMenu__DrawHeading(work, 0, 0);
    MainMenu__DrawTabs(work, work->tab, 32, 40, TRUE);
    MainMenu__DrawRingCount(work, 160, 0, MainMenu__GetRingCount());

    switch (work->tab)
    {
        case TAB_MATERIALS:
            MainMenu__DrawMaterials(work, work->cursor[TAB_MATERIALS], moved);
            break;

        case TAB_EMERALDS:
            MainMenu__DrawEmeralds(work, work->cursor[TAB_EMERALDS], moved);
            break;

        case TAB_MEDALS:
            MainMenu__DrawMedals(work, work->cursor[TAB_MEDALS], moved);
            break;
    }

    MainMenu__DrawBorder(work, 42, 160);

    if (moved)
    {
        FontAnimator__SetMsgSequence(&work->fontAnimator, MainMenu__GetMessageSequence(work));
        FontAnimator__LoadCharacters(&work->fontAnimator, 0);
        FontAnimator__Draw(&work->fontAnimator);
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
    }

    MainMenu__DrawBackButton(work, 16, 176, MainMenu__IsBackHeld(work));

    if (back)
    {
        MainMenu__SetPlaneVisible(work, 0, FALSE);
        work->animTimer  = 0;
        work->windowStep = 0;
        MainMenu__SetState(work, MainMenu__State_CloseCollection);
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);
    }
    else
    {
        MainMenu__SetPlaneVisible(work, 0, TRUE);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #8
	ldr r1, =padInput
	mov r4, #0
	ldrh r2, [r1, #4]
	mov r1, #1
	lsl r1, r1, #8
	mov r5, r0
	str r4, [sp, #4]
	tst r1, r2
	bne _02154D0E
	bl MainMenu__IsTabRightTouched
	cmp r0, #0
	beq _02154D22
_02154D0E:
	ldr r0, =0x000022D0
	ldr r1, [r5, r0]
	cmp r1, #2
	bge _02154D1A
	add r1, r1, #1
	b _02154D1C
_02154D1A:
	mov r1, #0
_02154D1C:
	str r1, [r5, r0]
	mov r4, #1
	b _02154D4A
_02154D22:
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #2
	lsl r0, r0, #8
	tst r0, r1
	bne _02154D38
	mov r0, r5
	bl MainMenu__IsTabLeftTouched
	cmp r0, #0
	beq _02154D4A
_02154D38:
	ldr r0, =0x000022D0
	ldr r1, [r5, r0]
	cmp r1, #0
	ble _02154D44
	sub r1, r1, #1
	b _02154D46
_02154D44:
	mov r1, #2
_02154D46:
	str r1, [r5, r0]
	mov r4, #1
_02154D4A:
	ldr r0, =padInput
	ldrh r1, [r0, #8]
	mov r0, #0x20
	tst r0, r1
	beq _02154D58
	mov r3, #1
	b _02154D5A
_02154D58:
	mov r3, #0
_02154D5A:
	mov r0, #0x40
	tst r0, r1
	beq _02154D64
	mov r2, #1
	b _02154D66
_02154D64:
	mov r2, #0
_02154D66:
	mov r0, #0x10
	tst r0, r1
	beq _02154D70
	mov r0, #1
	b _02154D72
_02154D70:
	mov r0, #0
_02154D72:
	mov r6, #0x80
	tst r1, r6
	beq _02154D7C
	mov r1, #1
	b _02154D7E
_02154D7C:
	mov r1, #0
_02154D7E:
	ldr r6, =0x000022D0
	ldr r7, [r5, r6]
	cmp r7, #0
	beq _02154D90
	cmp r7, #1
	beq _02154E04
	cmp r7, #2
	beq _02154E70
	b _02154EDA
_02154D90:
	add r6, r6, #4
	ldrh r6, [r5, r6]
	cmp r3, #0
	beq _02154DAE
	cmp r6, #0
	bne _02154DA0
	mov r6, #3
	b _02154DAE
_02154DA0:
	cmp r6, #4
	bne _02154DA8
	mov r6, #8
	b _02154DAE
_02154DA8:
	sub r3, r6, #1
	lsl r3, r3, #0x10
	lsr r6, r3, #0x10
_02154DAE:
	cmp r0, #0
	beq _02154DC8
	cmp r6, #3
	bne _02154DBA
	mov r6, #0
	b _02154DC8
_02154DBA:
	cmp r6, #8
	bne _02154DC2
	mov r6, #4
	b _02154DC8
_02154DC2:
	add r0, r6, #1
	lsl r0, r0, #0x10
	lsr r6, r0, #0x10
_02154DC8:
	cmp r2, #0
	bne _02154DD0
	cmp r1, #0
	beq _02154DEA
_02154DD0:
	cmp r6, #4
	bhs _02154DDC
	add r0, r6, #4
	lsl r0, r0, #0x10
	lsr r6, r0, #0x10
	b _02154DEA
_02154DDC:
	cmp r6, #8
	bhs _02154DE8
	sub r0, r6, #4
	lsl r0, r0, #0x10
	lsr r6, r0, #0x10
	b _02154DEA
_02154DE8:
	mov r6, #3
_02154DEA:
	mov r0, r5
	bl MainMenu__GetTouchedMaterial
	cmp r0, #9
	bhs _02154DF6
	mov r6, r0
_02154DF6:
	ldr r0, =0x000022D4
	ldrh r1, [r5, r0]
	cmp r6, r1
	beq _02154EDA
	strh r6, [r5, r0]
	mov r4, #1
	b _02154EDA
_02154E04:
	add r6, r6, #6
	ldrh r6, [r5, r6]
	cmp r3, #0
	beq _02154E22
	cmp r6, #0
	beq _02154E14
	cmp r6, #7
	bne _02154E1C
_02154E14:
	add r3, r6, #6
	lsl r3, r3, #0x10
	lsr r6, r3, #0x10
	b _02154E22
_02154E1C:
	sub r3, r6, #1
	lsl r3, r3, #0x10
	lsr r6, r3, #0x10
_02154E22:
	cmp r0, #0
	beq _02154E3C
	cmp r6, #6
	beq _02154E2E
	cmp r6, #0xd
	bne _02154E36
_02154E2E:
	sub r0, r6, #6
	lsl r0, r0, #0x10
	lsr r6, r0, #0x10
	b _02154E3C
_02154E36:
	add r0, r6, #1
	lsl r0, r0, #0x10
	lsr r6, r0, #0x10
_02154E3C:
	cmp r2, #0
	bne _02154E44
	cmp r1, #0
	beq _02154E56
_02154E44:
	cmp r6, #7
	bhs _02154E50
	add r0, r6, #7
	lsl r0, r0, #0x10
	lsr r6, r0, #0x10
	b _02154E56
_02154E50:
	sub r0, r6, #7
	lsl r0, r0, #0x10
	lsr r6, r0, #0x10
_02154E56:
	mov r0, r5
	bl MainMenu__GetTouchedGridItem
	cmp r0, #0xe
	bhs _02154E62
	mov r6, r0
_02154E62:
	ldr r0, =0x000022D6
	ldrh r1, [r5, r0]
	cmp r6, r1
	beq _02154EDA
	strh r6, [r5, r0]
	mov r4, #1
	b _02154EDA
_02154E70:
	add r6, #8
	ldrh r6, [r5, r6]
	cmp r3, #0
	beq _02154E8E
	cmp r6, #0
	beq _02154E80
	cmp r6, #7
	bne _02154E88
_02154E80:
	add r3, r6, #6
	lsl r3, r3, #0x10
	lsr r6, r3, #0x10
	b _02154E8E
_02154E88:
	sub r3, r6, #1
	lsl r3, r3, #0x10
	lsr r6, r3, #0x10
_02154E8E:
	cmp r0, #0
	beq _02154EA8
	cmp r6, #6
	beq _02154E9A
	cmp r6, #0xd
	bne _02154EA2
_02154E9A:
	sub r0, r6, #6
	lsl r0, r0, #0x10
	lsr r6, r0, #0x10
	b _02154EA8
_02154EA2:
	add r0, r6, #1
	lsl r0, r0, #0x10
	lsr r6, r0, #0x10
_02154EA8:
	cmp r2, #0
	bne _02154EB0
	cmp r1, #0
	beq _02154EC2
_02154EB0:
	cmp r6, #7
	bhs _02154EBC
	add r0, r6, #7
	lsl r0, r0, #0x10
	lsr r6, r0, #0x10
	b _02154EC2
_02154EBC:
	sub r0, r6, #7
	lsl r0, r0, #0x10
	lsr r6, r0, #0x10
_02154EC2:
	mov r0, r5
	bl MainMenu__GetTouchedGridItem
	cmp r0, #0xe
	bhs _02154ECE
	mov r6, r0
_02154ECE:
	ldr r0, =0x000022D8
	ldrh r1, [r5, r0]
	cmp r6, r1
	beq _02154EDA
	strh r6, [r5, r0]
	mov r4, #1
_02154EDA:
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #2
	tst r0, r1
	bne _02154EEE
	mov r0, r5
	bl MainMenu__IsBackTapped
	cmp r0, #0
	beq _02154EF2
_02154EEE:
	mov r0, #1
	str r0, [sp, #4]
_02154EF2:
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl MainMenu__DrawHeading
	mov r0, #1
	str r0, [sp]
	ldr r1, =0x000022D0
	mov r0, r5
	ldr r1, [r5, r1]
	mov r2, #0x20
	mov r3, #0x28
	bl MainMenu__DrawTabs
	bl MainMenu__GetRingCount
	mov r3, r0
	mov r0, r5
	mov r1, #0xa0
	mov r2, #0
	bl MainMenu__DrawRingCount
	ldr r1, =0x000022D0
	ldr r0, [r5, r1]
	cmp r0, #0
	beq _02154F30
	cmp r0, #1
	beq _02154F3E
	cmp r0, #2
	beq _02154F4C
	b _02154F58
_02154F30:
	add r1, r1, #4
	ldrh r1, [r5, r1]
	mov r0, r5
	mov r2, r4
	bl MainMenu__DrawMaterials
	b _02154F58
_02154F3E:
	add r1, r1, #6
	ldrh r1, [r5, r1]
	mov r0, r5
	mov r2, r4
	bl MainMenu__DrawEmeralds
	b _02154F58
_02154F4C:
	add r1, #8
	ldrh r1, [r5, r1]
	mov r0, r5
	mov r2, r4
	bl MainMenu__DrawMedals
_02154F58:
	mov r0, r5
	mov r1, #0x2a
	mov r2, #0xa0
	bl MainMenu__DrawBorder
	cmp r4, #0
	beq _02154FA8
	mov r0, r5
	bl MainMenu__GetMessageSequence
	mov r1, r0
	ldr r0, =0x00002390
	add r0, r5, r0
	bl FontAnimator__SetMsgSequence
	ldr r0, =0x00002390
	mov r1, #0
	add r0, r5, r0
	bl FontAnimator__LoadCharacters
	ldr r0, =0x00002390
	b _02154F9C
_02154F9C:
	add r0, r5, r0
	bl FontAnimator__Draw
	mov r0, #2
	bl PlaySysMenuNavSfx
_02154FA8:
	mov r0, r5
	bl MainMenu__IsBackHeld
	mov r3, r0
	mov r0, r5
	mov r1, #0x10
	mov r2, #0xb0
	bl MainMenu__DrawBackButton
	ldr r0, [sp, #4]
	cmp r0, #0
	beq _02154FE6
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl MainMenu__SetPlaneVisible
	ldr r0, =0x000022DC
	mov r1, #0
	str r1, [r5, r0]
	add r0, r0, #4
	str r1, [r5, r0]
	ldr r1, =MainMenu__State_CloseCollection
	mov r0, r5
	bl MainMenu__SetState
	mov r0, #1
	bl PlaySysMenuNavSfx
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
_02154FE6:
	mov r0, r5
	mov r1, #0
	mov r2, #1
	bl MainMenu__SetPlaneVisible
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The parts of the collection leave
NONMATCH_FUNC void MainMenu__State_CloseCollection(MainMenu *work)
{
#ifdef NON_MATCHING
    BOOL done = TRUE;

    if (!MainMenu__AnimHeadingOut(work, work->animTimer))
        done = FALSE;
    if (!MainMenu__AnimRingsOut(work, work->animTimer))
        done = FALSE;
    if (!MainMenu__AnimTabsOut(work, work->animTimer))
        done = FALSE;
    if (!MainMenu__AnimWindowClose(work, work->animTimer))
        done = FALSE;
    if (!MainMenu__AnimBorderOut(work, work->animTimer))
        done = FALSE;
    if (!MainMenu__AnimBackOut(work, work->animTimer))
        done = FALSE;

    work->animTimer++;

    if (done)
    {
        work->animTimer  = 0;
        work->windowStep = 0;
        MainMenu__SetState(work, MainMenu__State_LeaveCollection);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r1, =0x000022DC
	mov r5, r0
	ldr r1, [r5, r1]
	mov r4, #1
	bl MainMenu__AnimHeadingOut
	cmp r0, #0
	bne _02155010
	mov r4, #0
_02155010:
	ldr r1, =0x000022DC
	mov r0, r5
	ldr r1, [r5, r1]
	bl MainMenu__AnimRingsOut
	cmp r0, #0
	bne _02155020
	mov r4, #0
_02155020:
	ldr r1, =0x000022DC
	mov r0, r5
	ldr r1, [r5, r1]
	bl MainMenu__AnimTabsOut
	cmp r0, #0
	bne _02155030
	mov r4, #0
_02155030:
	ldr r1, =0x000022DC
	mov r0, r5
	ldr r1, [r5, r1]
	bl MainMenu__AnimWindowClose
	cmp r0, #0
	bne _02155040
	mov r4, #0
_02155040:
	ldr r1, =0x000022DC
	mov r0, r5
	ldr r1, [r5, r1]
	bl MainMenu__AnimBorderOut
	cmp r0, #0
	bne _02155050
	mov r4, #0
_02155050:
	ldr r1, =0x000022DC
	mov r0, r5
	ldr r1, [r5, r1]
	bl MainMenu__AnimBackOut
	cmp r0, #0
	bne _02155060
	mov r4, #0
_02155060:
	ldr r0, =0x000022DC
	ldr r1, [r5, r0]
	add r1, r1, #1
	str r1, [r5, r0]
	cmp r4, #0
	beq _0215507C
	mov r1, #0
	str r1, [r5, r0]
	add r0, r0, #4
	str r1, [r5, r0]
	ldr r1, =MainMenu__State_LeaveCollection
	mov r0, r5
	bl MainMenu__SetState
_0215507C:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Back to the list
NONMATCH_FUNC void MainMenu__State_LeaveCollection(MainMenu *work)
{
#ifdef NON_MATCHING
    MainMenu__SetBackArea(work, FALSE);
    MainMenu__SetPlaneVisible(work, 0, FALSE);
    MainMenu__SetPlaneVisible(work, 1, FALSE);
    MainMenu__SetList(work, TRUE, 0, MainMenu__GetMainList());
    MainMenu__SetState(work, MainMenu__State_List);
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0
	mov r4, r0
	bl MainMenu__SetBackArea
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl MainMenu__SetPlaneVisible
	mov r0, r4
	mov r1, #1
	mov r2, #0
	bl MainMenu__SetPlaneVisible
	mov r0, r4
	bl MainMenu__GetMainList
	mov r3, r0
	mov r0, r4
	mov r1, #1
	mov r2, #0
	bl MainMenu__SetList
	ldr r1, =MainMenu__State_List
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The text about the item under the cursor
NONMATCH_FUNC u16 MainMenu__GetMessageSequence(MainMenu *work)
{
#ifdef NON_MATCHING
    switch (work->tab)
    {
        case TAB_MATERIALS:
            if (MainMenu__HasMaterial(work->cursor[TAB_MATERIALS]))
                return work->cursor[TAB_MATERIALS];
            return TEXT_NO_ITEM;

        case TAB_EMERALDS:
            if (work->cursor[TAB_EMERALDS] < EMERALD_COUNT)
            {
                if (MainMenu__HasChaosEmerald(work->cursor[TAB_EMERALDS]))
                    return work->cursor[TAB_EMERALDS] + TEXT_CHAOS;
                return TEXT_NO_ITEM;
            }

            if (MainMenu__HasSolEmerald(work->cursor[TAB_EMERALDS] - EMERALD_COUNT))
                return work->cursor[TAB_EMERALDS] + TEXT_CHAOS;
            return TEXT_NO_ITEM;

        case TAB_MEDALS:
            if (MainMenu__HasMedal(work->cursor[TAB_MEDALS]))
                return work->cursor[TAB_MEDALS] + TEXT_MEDAL;
            return TEXT_NO_ITEM;
    }

    return TEXT_NO_ITEM;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =0x000022D0
	ldr r1, [r4, r0]
	cmp r1, #0
	beq _021550DE
	cmp r1, #1
	beq _021550F4
	cmp r1, #2
	beq _02155132
	b _0215514E
_021550DE:
	add r0, r0, #4
	ldrh r0, [r4, r0]
	bl MainMenu__HasMaterial
	cmp r0, #0
	beq _021550F0
	ldr r0, =0x000022D4
	ldrh r0, [r4, r0]
	pop {r4, pc}
_021550F0:
	mov r0, #0x25
	pop {r4, pc}
_021550F4:
	add r0, r0, #6
	ldrh r0, [r4, r0]
	cmp r0, #7
	bhs _02155114
	bl MainMenu__HasChaosEmerald
	cmp r0, #0
	beq _02155110
	ldr r0, =0x000022D6
	ldrh r0, [r4, r0]
	add r0, #9
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	pop {r4, pc}
_02155110:
	mov r0, #0x25
	pop {r4, pc}
_02155114:
	sub r0, r0, #7
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	bl MainMenu__HasSolEmerald
	cmp r0, #0
	beq _0215512E
	ldr r0, =0x000022D6
	ldrh r0, [r4, r0]
	add r0, #9
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	pop {r4, pc}
_0215512E:
	mov r0, #0x25
	pop {r4, pc}
_02155132:
	add r0, #8
	ldrh r0, [r4, r0]
	bl MainMenu__HasMedal
	cmp r0, #0
	beq _0215514A
	ldr r0, =0x000022D8
	ldrh r0, [r4, r0]
	add r0, #0x17
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	pop {r4, pc}
_0215514A:
	mov r0, #0x25
	pop {r4, pc}
_0215514E:
	mov r0, #0x25
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

// The animations of the parts of the collection: each one draws itself at a time and tells whether it is in place

#include <nitro/code16.h>
// The heading slides in from the left
NONMATCH_FUNC BOOL MainMenu__AnimHeadingIn(MainMenu *work, u32 time)
{
#ifdef NON_MATCHING
    if (time < 9)
        return FALSE;

    if (time - 9 < SLIDE_TIME)
    {
        s32 x = InterpolateEased(-256, 0, SLIDE_TIME, time - 9, CURVE_EASE);
        s32 y = InterpolateEased(0, 0, SLIDE_TIME, time - 9, CURVE_EASE);
        MainMenu__DrawHeading(work, x, y);
        return FALSE;
    }

    MainMenu__DrawHeading(work, 0, 0);
    return TRUE;
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #4
	mov r6, r0
	cmp r1, #9
	bhs _02155174
	add sp, #4
	mov r0, #0
	pop {r3, r4, r5, r6, pc}
_02155174:
	mov r5, r1
	sub r5, #9
	cmp r5, #0x10
	blo _0215518A
	mov r1, #0
	mov r2, r1
	bl MainMenu__DrawHeading
	add sp, #4
	mov r0, #1
	pop {r3, r4, r5, r6, pc}
_0215518A:
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0xff
	mvn r0, r0
	mov r1, #0
	mov r2, #0x10
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r4, r0, #0x10
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0
	mov r1, r0
	mov r2, #0x10
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r2, r0, #0x10
	mov r0, r6
	mov r1, r4
	bl MainMenu__DrawHeading
	mov r0, #0
	add sp, #4
	pop {r3, r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The heading slides out to the left
NONMATCH_FUNC BOOL MainMenu__AnimHeadingOut(MainMenu *work, u32 time)
{
#ifdef NON_MATCHING
    if (time < 1)
    {
        MainMenu__DrawHeading(work, 0, 0);
        return FALSE;
    }

    if (time - 1 < SLIDE_TIME)
    {
        s32 x = InterpolateEased(0, -256, SLIDE_TIME, time - 1, CURVE_EASE);
        s32 y = InterpolateEased(0, 0, SLIDE_TIME, time - 1, CURVE_EASE);
        MainMenu__DrawHeading(work, x, y);
        return FALSE;
    }

    return TRUE;
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #4
	mov r6, r0
	cmp r1, #1
	bhs _021551E0
	mov r1, #0
	mov r2, r1
	bl MainMenu__DrawHeading
	add sp, #4
	mov r0, #0
	pop {r3, r4, r5, r6, pc}
_021551E0:
	sub r5, r1, #1
	cmp r5, #0x10
	blo _021551EC
	add sp, #4
	mov r0, #1
	pop {r3, r4, r5, r6, pc}
_021551EC:
	mov r0, #2
	lsl r0, r0, #0xc
	mov r1, #0xff
	str r0, [sp]
	mov r0, #0
	mvn r1, r1
	mov r2, #0x10
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r4, r0, #0x10
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0
	mov r1, r0
	mov r2, #0x10
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r2, r0, #0x10
	mov r0, r6
	mov r1, r4
	bl MainMenu__DrawHeading
	mov r0, #0
	add sp, #4
	pop {r3, r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The ring count slides in from the right
NONMATCH_FUNC BOOL MainMenu__AnimRingsIn(MainMenu *work, u32 time)
{
#ifdef NON_MATCHING
    if (time < 9)
        return FALSE;

    if (time - 9 < SLIDE_TIME)
    {
        s16 x = InterpolateEased(288, 160, SLIDE_TIME, time - 9, CURVE_EASE);
        s16 y = InterpolateEased(0, 0, SLIDE_TIME, time - 9, CURVE_EASE);
        MainMenu__DrawRingCount(work, x, y, MainMenu__GetRingCount());
        return FALSE;
    }

    MainMenu__DrawRingCount(work, 160, 0, MainMenu__GetRingCount());
    return TRUE;
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #4
	mov r4, r0
	cmp r1, #9
	bhs _02155238
	add sp, #4
	mov r0, #0
	pop {r3, r4, r5, r6, pc}
_02155238:
	mov r5, r1
	sub r5, #9
	cmp r5, #0x10
	blo _02155256
	bl MainMenu__GetRingCount
	mov r3, r0
	mov r0, r4
	mov r1, #0xa0
	mov r2, #0
	bl MainMenu__DrawRingCount
	add sp, #4
	mov r0, #1
	pop {r3, r4, r5, r6, pc}
_02155256:
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0x12
	lsl r0, r0, #4
	mov r1, #0xa0
	mov r2, #0x10
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r6, r0, #0x10
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0
	mov r1, r0
	mov r2, #0x10
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r5, r0, #0x10
	bl MainMenu__GetRingCount
	mov r3, r0
	mov r0, r4
	mov r1, r6
	mov r2, r5
	bl MainMenu__DrawRingCount
	mov r0, #0
	add sp, #4
	pop {r3, r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The ring count slides out to the right
NONMATCH_FUNC BOOL MainMenu__AnimRingsOut(MainMenu *work, u32 time)
{
#ifdef NON_MATCHING
    if (time < 1)
    {
        MainMenu__DrawRingCount(work, 160, 0, MainMenu__GetRingCount());
        return FALSE;
    }

    if (time - 1 < SLIDE_TIME)
    {
        s16 x = InterpolateEased(160, 288, SLIDE_TIME, time - 1, CURVE_EASE);
        s16 y = InterpolateEased(0, 0, SLIDE_TIME, time - 1, CURVE_EASE);
        MainMenu__DrawRingCount(work, x, y, MainMenu__GetRingCount());
        return FALSE;
    }

    return TRUE;
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #4
	mov r4, r0
	cmp r1, #1
	bhs _021552BC
	bl MainMenu__GetRingCount
	mov r3, r0
	mov r0, r4
	mov r1, #0xa0
	mov r2, #0
	bl MainMenu__DrawRingCount
	add sp, #4
	mov r0, #0
	pop {r3, r4, r5, r6, pc}
_021552BC:
	sub r5, r1, #1
	cmp r5, #0x10
	blo _021552C8
	add sp, #4
	mov r0, #1
	pop {r3, r4, r5, r6, pc}
_021552C8:
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0xa0
	mov r1, r0
	add r1, #0x80
	mov r2, #0x10
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r6, r0, #0x10
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0
	mov r1, r0
	mov r2, #0x10
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r5, r0, #0x10
	bl MainMenu__GetRingCount
	mov r3, r0
	mov r0, r4
	mov r1, r6
	mov r2, r5
	bl MainMenu__DrawRingCount
	mov r0, #0
	add sp, #4
	pop {r3, r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The name of the tab comes down from the top
NONMATCH_FUNC BOOL MainMenu__AnimTabsIn(MainMenu *work, u32 time)
{
#ifdef NON_MATCHING
    if (time < 1)
        return FALSE;

    if (time - 1 < SLIDE_TIME)
    {
        s16 x = InterpolateEased(32, 32, SLIDE_TIME, time - 1, CURVE_EASE);
        s16 y = InterpolateEased(-64, 40, SLIDE_TIME, time - 1, CURVE_EASE);
        MainMenu__DrawTabs(work, work->tab, x, y, FALSE);
        return FALSE;
    }

    MainMenu__DrawTabs(work, work->tab, 32, 40, FALSE);
    return TRUE;
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #4
	mov r5, r0
	cmp r1, #1
	bhs _0215531C
	add sp, #4
	mov r0, #0
	pop {r3, r4, r5, r6, pc}
_0215531C:
	sub r4, r1, #1
	cmp r4, #0x10
	blo _02155338
	mov r1, #0
	str r1, [sp]
	ldr r1, =0x000022D0
	mov r2, #0x20
	ldr r1, [r5, r1]
	mov r3, #0x28
	bl MainMenu__DrawTabs
	add sp, #4
	mov r0, #1
	pop {r3, r4, r5, r6, pc}
_02155338:
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0x20
	mov r1, r0
	mov r2, #0x10
	mov r3, r4
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r6, r0, #0x10
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0x3f
	mvn r0, r0
	mov r1, #0x28
	mov r2, #0x10
	mov r3, r4
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r3, r0, #0x10
	mov r0, #0
	str r0, [sp]
	ldr r1, =0x000022D0
	mov r0, r5
	ldr r1, [r5, r1]
	mov r2, r6
	bl MainMenu__DrawTabs
	mov r0, #0
	add sp, #4
	pop {r3, r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The name of the tab leaves through the top
NONMATCH_FUNC BOOL MainMenu__AnimTabsOut(MainMenu *work, u32 time)
{
#ifdef NON_MATCHING
    if (time < 9)
    {
        MainMenu__DrawTabs(work, work->tab, 32, 40, FALSE);
        return FALSE;
    }

    if (time - 9 < SLIDE_TIME)
    {
        s16 x = InterpolateEased(32, 32, SLIDE_TIME, time - 9, CURVE_EASE);
        s16 y = InterpolateEased(40, -64, SLIDE_TIME, time - 9, CURVE_EASE);
        MainMenu__DrawTabs(work, work->tab, x, y, FALSE);
        return FALSE;
    }

    return TRUE;
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #4
	mov r5, r0
	cmp r1, #9
	bhs _021553A0
	mov r1, #0
	str r1, [sp]
	ldr r1, =0x000022D0
	mov r2, #0x20
	ldr r1, [r5, r1]
	mov r3, #0x28
	bl MainMenu__DrawTabs
	add sp, #4
	mov r0, #0
	pop {r3, r4, r5, r6, pc}
_021553A0:
	mov r4, r1
	sub r4, #9
	cmp r4, #0x10
	blo _021553AE
	add sp, #4
	mov r0, #1
	pop {r3, r4, r5, r6, pc}
_021553AE:
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0x20
	mov r1, r0
	mov r2, #0x10
	mov r3, r4
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r6, r0, #0x10
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0x28
	mov r1, r0
	sub r1, #0x68
	mov r2, #0x10
	mov r3, r4
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r3, r0, #0x10
	mov r0, #0
	str r0, [sp]
	ldr r1, =0x000022D0
	mov r0, r5
	ldr r1, [r5, r1]
	mov r2, r6
	bl MainMenu__DrawTabs
	mov r0, #0
	add sp, #4
	pop {r3, r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The window of the text opens
NONMATCH_FUNC BOOL MainMenu__AnimWindowOpen(MainMenu *work, u32 time)
{
#ifdef NON_MATCHING
    if (time < 15)
        return FALSE;

    switch (work->windowStep)
    {
        case 0:
            FontWindowAnimator__ReloadGraphics(&work->windowAnimator);
            FontWindowAnimator__InitAnimation(&work->windowAnimator, 1, 7, 0, 0);
            FontWindowAnimator__StartAnimating(&work->windowAnimator);
            PlaySysSfx(SFX_WINDOW);
            work->windowStep = 1;
            break;

        case 1:
            MainMenu__SetPlaneVisible(work, 1, TRUE);
            work->windowStep = 2;
            break;

        case 2:
            if (FontWindowAnimator__IsFinishedAnimating(&work->windowAnimator))
            {
                FontWindowAnimator__SetWindowOpen(&work->windowAnimator);
                work->windowStep = 3;
                return FALSE;
            }
            break;

        default:
            return TRUE;
    }

    FontWindowAnimator__ProcessWindowAnim(&work->windowAnimator);
    FontWindowAnimator__Draw(&work->windowAnimator);
    return FALSE;
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #4
	mov r4, r0
	cmp r1, #0xf
	bhs _02155408
	add sp, #4
	mov r0, #0
	pop {r3, r4, pc}
_02155408:
	ldr r1, =0x000022E0
	ldr r2, [r4, r1]
	cmp r2, #0
	bne _0215543E
	add r1, #0x4c
	add r0, r4, r1
	bl FontWindowAnimator__ReloadGraphics
	ldr r0, =0x0000232C
	mov r3, #0
	add r0, r4, r0
	mov r1, #1
	mov r2, #7
	str r3, [sp]
	bl FontWindowAnimator__InitAnimation
	ldr r0, =0x0000232C
	add r0, r4, r0
	bl FontWindowAnimator__StartAnimating
	mov r0, #4
	bl PlaySysSfx
	ldr r0, =0x000022E0
	mov r1, #1
	str r1, [r4, r0]
	b _0215547C
_0215543E:
	cmp r2, #1
	bne _02155452
	mov r1, #1
	mov r2, r1
	bl MainMenu__SetPlaneVisible
	ldr r0, =0x000022E0
	mov r1, #2
	str r1, [r4, r0]
	b _0215547C
_02155452:
	cmp r2, #2
	bne _02155476
	add r1, #0x4c
	add r0, r4, r1
	bl FontWindowAnimator__IsFinishedAnimating
	cmp r0, #0
	beq _0215547C
	ldr r0, =0x0000232C
	add r0, r4, r0
	bl FontWindowAnimator__SetWindowOpen
	ldr r0, =0x000022E0
	mov r1, #3
	str r1, [r4, r0]
	add sp, #4
	mov r0, #0
	pop {r3, r4, pc}
_02155476:
	add sp, #4
	mov r0, #1
	pop {r3, r4, pc}
_0215547C:
	ldr r0, =0x0000232C
	add r0, r4, r0
	bl FontWindowAnimator__ProcessWindowAnim
	ldr r0, =0x0000232C
	add r0, r4, r0
	bl FontWindowAnimator__Draw
	mov r0, #0
	add sp, #4
	pop {r3, r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The window of the text closes
NONMATCH_FUNC BOOL MainMenu__AnimWindowClose(MainMenu *work, u32 time)
{
#ifdef NON_MATCHING
    if (time < 1)
        return FALSE;

    switch (work->windowStep)
    {
        case 0:
            FontWindowAnimator__InitAnimation(&work->windowAnimator, 4, 7, 0, 0);
            FontWindowAnimator__StartAnimating(&work->windowAnimator);
            work->windowStep = 1;
            break;

        case 1:
            if (FontWindowAnimator__IsFinishedAnimating(&work->windowAnimator))
            {
                MainMenu__SetPlaneVisible(work, 1, FALSE);
                work->windowStep = 2;
            }
            break;

        case 2:
            FontWindowAnimator__SetWindowOpen(&work->windowAnimator);
            work->windowStep = 3;
            return TRUE;

        default:
            return TRUE;
    }

    FontWindowAnimator__ProcessWindowAnim(&work->windowAnimator);
    FontWindowAnimator__Draw(&work->windowAnimator);
    return FALSE;
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #4
	mov r4, r0
	cmp r1, #1
	bhs _021554AC
	add sp, #4
	mov r0, #0
	pop {r3, r4, pc}
_021554AC:
	ldr r0, =0x000022E0
	ldr r1, [r4, r0]
	cmp r1, #0
	bne _021554D4
	add r0, #0x4c
	mov r3, #0
	add r0, r4, r0
	mov r1, #4
	mov r2, #7
	str r3, [sp]
	bl FontWindowAnimator__InitAnimation
	ldr r0, =0x0000232C
	add r0, r4, r0
	bl FontWindowAnimator__StartAnimating
	ldr r0, =0x000022E0
	mov r1, #1
	str r1, [r4, r0]
	b _02155514
_021554D4:
	cmp r1, #1
	bne _021554F6
	add r0, #0x4c
	add r0, r4, r0
	bl FontWindowAnimator__IsFinishedAnimating
	cmp r0, #0
	beq _02155514
	mov r0, r4
	mov r1, #1
	mov r2, #0
	bl MainMenu__SetPlaneVisible
	ldr r0, =0x000022E0
	mov r1, #2
	str r1, [r4, r0]
	b _02155514
_021554F6:
	cmp r1, #2
	bne _0215550E
	add r0, #0x4c
	add r0, r4, r0
	bl FontWindowAnimator__SetWindowOpen
	ldr r0, =0x000022E0
	mov r1, #3
	str r1, [r4, r0]
	add sp, #4
	mov r0, #1
	pop {r3, r4, pc}
_0215550E:
	add sp, #4
	mov r0, #1
	pop {r3, r4, pc}
_02155514:
	ldr r0, =0x0000232C
	add r0, r4, r0
	bl FontWindowAnimator__ProcessWindowAnim
	ldr r0, =0x0000232C
	add r0, r4, r0
	bl FontWindowAnimator__Draw
	mov r0, #0
	add sp, #4
	pop {r3, r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The frame of the text comes up from the bottom
NONMATCH_FUNC BOOL MainMenu__AnimBorderIn(MainMenu *work, u32 time)
{
#ifdef NON_MATCHING
    if (time < 1)
        return FALSE;

    if (time - 1 < SLIDE_TIME)
    {
        s32 x = InterpolateEased(42, 42, SLIDE_TIME, time - 1, CURVE_EASE);
        s32 y = InterpolateEased(192, 160, SLIDE_TIME, time - 1, CURVE_EASE);
        MainMenu__DrawBorder(work, x, y);
        return FALSE;
    }

    MainMenu__DrawBorder(work, 42, 160);
    return TRUE;
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #4
	mov r6, r0
	cmp r1, #1
	bhs _02155544
	add sp, #4
	mov r0, #0
	pop {r3, r4, r5, r6, pc}
_02155544:
	sub r5, r1, #1
	cmp r5, #0x10
	blo _02155558
	mov r1, #0x2a
	mov r2, #0xa0
	bl MainMenu__DrawBorder
	add sp, #4
	mov r0, #1
	pop {r3, r4, r5, r6, pc}
_02155558:
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0x2a
	mov r1, r0
	mov r2, #0x10
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r4, r0, #0x10
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0xc0
	mov r1, #0xa0
	mov r2, #0x10
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r2, r0, #0x10
	mov r0, r6
	mov r1, r4
	bl MainMenu__DrawBorder
	mov r0, #0
	add sp, #4
	pop {r3, r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The frame of the text leaves through the bottom
NONMATCH_FUNC BOOL MainMenu__AnimBorderOut(MainMenu *work, u32 time)
{
#ifdef NON_MATCHING
    if (time < 9)
    {
        MainMenu__DrawBorder(work, 42, 160);
        return FALSE;
    }

    if (time - 9 < SLIDE_TIME)
    {
        s32 x = InterpolateEased(42, 42, SLIDE_TIME, time - 9, CURVE_EASE);
        s32 y = InterpolateEased(160, 192, SLIDE_TIME, time - 9, CURVE_EASE);
        MainMenu__DrawBorder(work, x, y);
        return FALSE;
    }

    return TRUE;
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #4
	mov r6, r0
	cmp r1, #9
	bhs _021555AC
	mov r1, #0x2a
	mov r2, #0xa0
	bl MainMenu__DrawBorder
	add sp, #4
	mov r0, #0
	pop {r3, r4, r5, r6, pc}
_021555AC:
	mov r5, r1
	sub r5, #9
	cmp r5, #0x10
	blo _021555BA
	add sp, #4
	mov r0, #1
	pop {r3, r4, r5, r6, pc}
_021555BA:
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0x2a
	mov r1, r0
	mov r2, #0x10
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r4, r0, #0x10
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0xa0
	mov r1, #0xc0
	mov r2, #0x10
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r2, r0, #0x10
	mov r0, r6
	mov r1, r4
	bl MainMenu__DrawBorder
	mov r0, #0
	add sp, #4
	pop {r3, r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The button that goes back comes in
NONMATCH_FUNC BOOL MainMenu__AnimBackIn(MainMenu *work, u32 time)
{
#ifdef NON_MATCHING
    if (time < 9)
        return FALSE;

    if (time - 9 < SLIDE_TIME)
    {
        s32 x = InterpolateEased(16, 16, SLIDE_TIME, time - 9, CURVE_EASE);
        s32 y = InterpolateEased(208, 176, SLIDE_TIME, time - 9, CURVE_EASE);
        MainMenu__DrawBackButton(work, x, y, FALSE);
        return FALSE;
    }

    MainMenu__DrawBackButton(work, 16, 176, FALSE);
    return TRUE;
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #4
	mov r6, r0
	cmp r1, #9
	bhs _02155604
	add sp, #4
	mov r0, #0
	pop {r3, r4, r5, r6, pc}
_02155604:
	mov r5, r1
	sub r5, #9
	cmp r5, #0x10
	blo _0215561C
	mov r1, #0x10
	mov r2, #0xb0
	mov r3, #0
	bl MainMenu__DrawBackButton
	add sp, #4
	mov r0, #1
	pop {r3, r4, r5, r6, pc}
_0215561C:
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0x10
	mov r1, r0
	mov r2, r0
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r4, r0, #0x10
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0xd0
	mov r1, #0xb0
	mov r2, #0x10
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r2, r0, #0x10
	mov r0, r6
	mov r1, r4
	mov r3, #0
	bl MainMenu__DrawBackButton
	mov r0, #0
	add sp, #4
	pop {r3, r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The button that goes back leaves
NONMATCH_FUNC BOOL MainMenu__AnimBackOut(MainMenu *work, u32 time)
{
#ifdef NON_MATCHING
    if (time < 1)
    {
        MainMenu__DrawBackButton(work, 16, 176, FALSE);
        return FALSE;
    }

    if (time - 1 < SLIDE_TIME)
    {
        s32 x = InterpolateEased(16, 16, SLIDE_TIME, time - 1, CURVE_EASE);
        s32 y = InterpolateEased(176, 208, SLIDE_TIME, time - 1, CURVE_EASE);
        MainMenu__DrawBackButton(work, x, y, FALSE);
        return FALSE;
    }

    return TRUE;
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #4
	mov r6, r0
	cmp r1, #1
	bhs _02155672
	mov r1, #0x10
	mov r2, #0xb0
	mov r3, #0
	bl MainMenu__DrawBackButton
	add sp, #4
	mov r0, #0
	pop {r3, r4, r5, r6, pc}
_02155672:
	sub r5, r1, #1
	cmp r5, #0x10
	blo _0215567E
	add sp, #4
	mov r0, #1
	pop {r3, r4, r5, r6, pc}
_0215567E:
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0x10
	mov r1, r0
	mov r2, r0
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r4, r0, #0x10
	mov r0, #2
	lsl r0, r0, #0xc
	str r0, [sp]
	mov r0, #0xb0
	mov r1, #0xd0
	mov r2, #0x10
	mov r3, r5
	bl InterpolateEased
	lsl r0, r0, #0x10
	asr r2, r0, #0x10
	mov r0, r6
	mov r1, r4
	mov r3, #0
	bl MainMenu__DrawBackButton
	mov r0, #0
	add sp, #4
	pop {r3, r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the title of a list
NONMATCH_FUNC void MainMenu__DrawTitle(MainMenu *work, s32 title, s32 x, s32 y)
{
#ifdef NON_MATCHING
    if (x > -176 && y > -32 && x < 256 && y < 192)
    {
        AnimatorSprite *animator = &work->sprites.aniText[title];
        animator->pos.x          = x;
        animator->pos.y          = y;
        AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
        AnimatorSprite__DrawFrame(animator);
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, #0xaf
	mvn r4, r4
	cmp r2, r4
	ble _021556F6
	add r4, #0x90
	cmp r3, r4
	ble _021556F6
	mov r4, #1
	lsl r4, r4, #8
	cmp r2, r4
	bge _021556F6
	cmp r3, #0xc0
	bge _021556F6
	add r4, #0xf8
	add r4, r0, r4
	mov r0, #0x64
	mul r0, r1
	add r4, r4, r0
	strh r2, [r4, #8]
	mov r1, #0
	mov r0, r4
	mov r2, r1
	strh r3, [r4, #0xa]
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	bl AnimatorSprite__DrawFrame
_021556F6:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws an option; anim is 0 plain, 1 under the cursor, 2 chosen
NONMATCH_FUNC void MainMenu__DrawOption(MainMenu *work, s32 option, s32 anim, s32 x, s32 y, BOOL restart, BOOL pressed)
{
#ifdef NON_MATCHING
    u16 animID = anim + MainMenu__optionAnims[option];

    if (restart || animID != work->sprites.aniOption[option].animID)
    {
        AnimatorSprite__SetAnimation(&work->sprites.aniOption[option], animID);

        if (anim == 2)
            work->sprites.aniOption[option].flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
        else
            work->sprites.aniOption[option].flags &= ~ANIMATOR_FLAG_DISABLE_LOOPING;

        work->sprites.aniOption[option].cParam.palette = anim;
    }

    if (x > -163 && y > -27 && x < 259 && y < 195)
    {
        work->sprites.aniOption[option].pos.x = x;
        work->sprites.aniOption[option].pos.y = y;

        // the chosen one is lifted, less while it is being pressed
        if (anim != 0)
        {
            if (pressed)
            {
                work->sprites.aniOption[option].pos.x--;
                work->sprites.aniOption[option].pos.y--;
            }
            else
            {
                work->sprites.aniOption[option].pos.x -= 3;
                work->sprites.aniOption[option].pos.y -= 3;
            }
        }

        AnimatorSprite__ProcessAnimation(&work->sprites.aniOption[option], NULL, NULL);
        AnimatorSprite__DrawFrame(&work->sprites.aniOption[option]);

        if (anim != 0)
        {
            work->sprites.aniHighlight.pos.x = x;
            work->sprites.aniHighlight.pos.y = y;
            AnimatorSprite__ProcessAnimation(&work->sprites.aniHighlight, NULL, NULL);
            AnimatorSprite__DrawFrame(&work->sprites.aniHighlight);
        }
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r5, r2
	mov r2, #0x45
	lsl r2, r2, #4
	str r0, [sp]
	add r2, r0, r2
	mov r0, #0x64
	mul r0, r1
	add r4, r2, r0
	ldr r0, =MainMenu__optionAnims
	lsl r1, r1, #1
	ldrh r0, [r0, r1]
	mov r7, r3
	ldr r6, [sp, #0x18]
	add r0, r5, r0
	lsl r0, r0, #0x10
	lsr r1, r0, #0x10
	ldr r0, [sp, #0x1c]
	cmp r0, #0
	bne _02155726
	ldrh r0, [r4, #0xc]
	cmp r1, r0
	beq _02155746
_02155726:
	mov r0, r4
	bl AnimatorSprite__SetAnimation
	cmp r5, #2
	ldr r1, [r4, #0x3c]
	bne _0215573A
	mov r0, #4
	orr r0, r1
	str r0, [r4, #0x3c]
	b _02155740
_0215573A:
	mov r0, #4
	bic r1, r0
	str r1, [r4, #0x3c]
_02155740:
	mov r0, r4
	add r0, #0x50
	strh r5, [r0]
_02155746:
	mov r0, #0xa2
	mvn r0, r0
	cmp r7, r0
	ble _021557BC
	add r0, #0x88
	cmp r6, r0
	ble _021557BC
	ldr r0, =0x00000103
	cmp r7, r0
	bge _021557BC
	cmp r6, #0xc3
	bge _021557BC
	strh r7, [r4, #8]
	strh r6, [r4, #0xa]
	cmp r5, #0
	beq _0215578E
	ldr r0, [sp, #0x20]
	cmp r0, #0
	beq _0215577E
	mov r0, #8
	ldrsh r0, [r4, r0]
	sub r0, r0, #1
	strh r0, [r4, #8]
	mov r0, #0xa
	ldrsh r0, [r4, r0]
	sub r0, r0, #1
	strh r0, [r4, #0xa]
	b _0215578E
_0215577E:
	mov r0, #8
	ldrsh r0, [r4, r0]
	sub r0, r0, #3
	strh r0, [r4, #8]
	mov r0, #0xa
	ldrsh r0, [r4, r0]
	sub r0, r0, #3
	strh r0, [r4, #0xa]
_0215578E:
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	cmp r5, #0
	beq _021557BC
	ldr r1, =0x000006A8
	ldr r0, [sp]
	add r4, r0, r1
	mov r1, #0
	strh r7, [r4, #8]
	mov r0, r4
	mov r2, r1
	strh r6, [r4, #0xa]
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	bl AnimatorSprite__DrawFrame
_021557BC:
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the cursor beside a line of the list
NONMATCH_FUNC void MainMenu__DrawCursor(MainMenu *work, s32 line, BOOL restart)
{
#ifdef NON_MATCHING
    if (restart)
        AnimatorSprite__SetAnimation(&work->sprites.aniCursor, 0);

    work->sprites.aniCursor.pos.x = 48;
    work->sprites.aniCursor.pos.y = line * 28 + 65;
    AnimatorSprite__ProcessAnimation(&work->sprites.aniCursor, NULL, NULL);
    AnimatorSprite__DrawFrame(&work->sprites.aniCursor);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r1
	ldr r1, =0x0000070C
	add r4, r0, r1
	cmp r2, #0
	beq _021557E0
	mov r0, r4
	mov r1, #0
	bl AnimatorSprite__SetAnimation
_021557E0:
	mov r0, #0x30
	strh r0, [r4, #8]
	mov r0, #0x1c
	mul r0, r5
	add r0, #0x41
	mov r1, #0
	strh r0, [r4, #0xa]
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the button that goes back
NONMATCH_FUNC void MainMenu__DrawBackButton(MainMenu *work, s16 x, s16 y, BOOL held)
{
#ifdef NON_MATCHING
    u16 animID = held ? 15 : 14;

    if (animID != work->sprites.aniBack.animID)
        AnimatorSprite__SetAnimation(&work->sprites.aniBack, animID);

    work->sprites.aniBack.pos.x = x;
    work->sprites.aniBack.pos.y = y;
    AnimatorSprite__ProcessAnimation(&work->sprites.aniBack, NULL, NULL);
    AnimatorSprite__DrawFrame(&work->sprites.aniBack);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r5, r1
	mov r1, #0x77
	lsl r1, r1, #4
	mov r6, r2
	add r4, r0, r1
	cmp r3, #0
	beq _02155818
	mov r1, #0xf
	b _0215581A
_02155818:
	mov r1, #0xe
_0215581A:
	ldrh r0, [r4, #0xc]
	cmp r1, r0
	beq _02155826
	mov r0, r4
	bl AnimatorSprite__SetAnimation
_02155826:
	mov r1, #0
	strh r5, [r4, #8]
	mov r0, r4
	mov r2, r1
	strh r6, [r4, #0xa]
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the materials and how many there are of each
NONMATCH_FUNC void MainMenu__DrawMaterials(MainMenu *work, s32 cursor, BOOL moved)
{
#ifdef NON_MATCHING
    s16 x = 55;
    s16 y = 83;
    u32 i;

    AnimatorSprite__ProcessAnimation(&work->sprites.aniItemFrame, NULL, NULL);
    AnimatorSprite__ProcessAnimation(&work->sprites.aniItemEmpty, NULL, NULL);

    for (i = 0; i < MATERIAL_KINDS; i++)
    {
        if (i == 4)
        {
            x = 36;
            y += 34;
        }

        work->sprites.aniItemFrame.pos.x = x;
        work->sprites.aniItemFrame.pos.y = y;
        AnimatorSprite__ProcessAnimation(&work->sprites.aniItemFrame, NULL, NULL);
        AnimatorSprite__DrawFrame(&work->sprites.aniItemFrame);

        if (MainMenu__CheckItemUnlocked(TAB_MATERIALS))
        {
            AnimatorSprite *animator = &work->sprites.aniMaterial[i];
            animator->pos.x          = x;
            animator->pos.y          = y;
            AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
            AnimatorSprite__DrawFrame(animator);

            if (MainMenu__HasMaterial(i))
            {
                s32 count = MainMenu__GetMaterialCount(i);
                if (count > ITEM_MAX)
                    count = ITEM_MAX;

                s32 tens = FX_DivS32(count, 10);
                s32 ones = count - tens * 10;
                if (tens > 0)
                    MainMenu__DrawSmallDigit(work, x + 14, y + 14, tens);
                MainMenu__DrawSmallDigit(work, x + 22, y + 14, ones);
            }
        }
        else
        {
            work->sprites.aniItemEmpty.pos.x = x;
            work->sprites.aniItemEmpty.pos.y = y;
            AnimatorSprite__ProcessAnimation(&work->sprites.aniItemEmpty, NULL, NULL);
            AnimatorSprite__DrawFrame(&work->sprites.aniItemEmpty);
        }

        if (cursor == i)
        {
            if (moved)
                AnimatorSprite__SetAnimation(&work->sprites.aniItemCursor, 1);

            work->sprites.aniItemCursor.pos.x = x;
            work->sprites.aniItemCursor.pos.y = y;
            AnimatorSprite__ProcessAnimation(&work->sprites.aniItemCursor, NULL, NULL);
            AnimatorSprite__DrawFrame(&work->sprites.aniItemCursor);
        }

        x += 38;
    }
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x1c
	str r1, [sp, #4]
	ldr r1, =0x000011FC
	str r0, [sp]
	add r0, r0, r1
	mov r1, #0
	str r2, [sp, #8]
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, =0x00002264
	ldr r0, [sp]
	add r0, r0, r1
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, =0x00001328
	ldr r0, [sp]
	mov r4, #0x37
	add r0, r0, r1
	str r0, [sp, #0x14]
	ldr r1, =0x000011FC
	ldr r0, [sp]
	mov r5, #0x53
	add r0, r0, r1
	str r0, [sp, #0x18]
	ldr r1, =0x00002264
	ldr r0, [sp]
	mov r6, #0
	add r0, r0, r1
	str r0, [sp, #0xc]
	ldr r1, =0x00001260
	ldr r0, [sp]
	add r0, r0, r1
	str r0, [sp, #0x10]
_02155886:
	cmp r6, #4
	bne _02155892
	add r5, #0x22
	lsl r0, r5, #0x10
	mov r4, #0x24
	asr r5, r0, #0x10
_02155892:
	ldr r0, [sp, #0x18]
	mov r1, #0
	strh r4, [r0, #8]
	mov r2, r1
	strh r5, [r0, #0xa]
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0x18]
	bl AnimatorSprite__DrawFrame
	mov r0, #0
	bl MainMenu__CheckItemUnlocked
	cmp r0, #0
	beq _0215592A
	ldr r0, [sp, #0x14]
	mov r1, #0
	strh r4, [r0, #8]
	mov r2, r1
	strh r5, [r0, #0xa]
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0x14]
	bl AnimatorSprite__DrawFrame
	lsl r0, r6, #0x10
	lsr r0, r0, #0x10
	bl MainMenu__HasMaterial
	cmp r0, #0
	beq _0215593E
	lsl r0, r6, #0x10
	lsr r0, r0, #0x10
	bl MainMenu__GetMaterialCount
	mov r7, r0
	cmp r7, #0x63
	ble _021558E0
	mov r7, #0x63
_021558E0:
	mov r0, r7
	mov r1, #0xa
	bl FX_DivS32
	mov r3, r0
	mov r0, #0xa
	mul r0, r3
	sub r7, r7, r0
	cmp r3, #0
	ble _0215590E
	mov r1, r4
	mov r2, r5
	add r1, #0xe
	add r2, #0xe
	lsl r1, r1, #0x10
	lsl r2, r2, #0x10
	lsl r3, r3, #0x18
	ldr r0, [sp]
	asr r1, r1, #0x10
	asr r2, r2, #0x10
	lsr r3, r3, #0x18
	bl MainMenu__DrawSmallDigit
_0215590E:
	mov r1, r4
	mov r2, r5
	add r1, #0x16
	add r2, #0xe
	lsl r1, r1, #0x10
	lsl r2, r2, #0x10
	lsl r3, r7, #0x18
	ldr r0, [sp]
	asr r1, r1, #0x10
	asr r2, r2, #0x10
	lsr r3, r3, #0x18
	bl MainMenu__DrawSmallDigit
	b _0215593E
_0215592A:
	ldr r0, [sp, #0xc]
	mov r1, #0
	strh r4, [r0, #8]
	mov r2, r1
	strh r5, [r0, #0xa]
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0xc]
	bl AnimatorSprite__DrawFrame
_0215593E:
	ldr r0, [sp, #4]
	cmp r0, r6
	bne _02155966
	ldr r0, [sp, #8]
	cmp r0, #0
	beq _02155952
	ldr r0, [sp, #0x10]
	mov r1, #1
	bl AnimatorSprite__SetAnimation
_02155952:
	ldr r0, [sp, #0x10]
	mov r1, #0
	strh r4, [r0, #8]
	mov r2, r1
	strh r5, [r0, #0xa]
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0x10]
	bl AnimatorSprite__DrawFrame
_02155966:
	add r4, #0x26
	lsl r0, r4, #0x10
	asr r4, r0, #0x10
	ldr r0, [sp, #0x14]
	add r6, r6, #1
	add r0, #0x64
	str r0, [sp, #0x14]
	cmp r6, #9
	blt _02155886
	add sp, #0x1c
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the two rows of emeralds
NONMATCH_FUNC void MainMenu__DrawEmeralds(MainMenu *work, s32 cursor, BOOL moved)
{
#ifdef NON_MATCHING
    s32 index = 0;
    u32 row;
    u32 i;
    s16 x;
    s16 y;

    AnimatorSprite__ProcessAnimation(&work->sprites.aniItemFrame, NULL, NULL);
    AnimatorSprite__ProcessAnimation(&work->sprites.aniItemEmpty, NULL, NULL);

    for (row = 0; row < EMERALD_ROWS; row++)
    {
        if (row == 0)
        {
            x = 10;
            y = 83;
        }
        else
        {
            x = 10;
            y = 117;
        }

        for (i = 0; i < EMERALD_COUNT; i++)
        {
            work->sprites.aniItemFrame.pos.x = x;
            work->sprites.aniItemFrame.pos.y = y;
            AnimatorSprite__ProcessAnimation(&work->sprites.aniItemFrame, NULL, NULL);
            AnimatorSprite__DrawFrame(&work->sprites.aniItemFrame);

            if (MainMenu__CheckItemUnlocked(TAB_EMERALDS))
            {
                AnimatorSprite *animator = &work->sprites.aniEmerald[row][i];
                animator->pos.x          = x;
                animator->pos.y          = y;
                AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
                AnimatorSprite__DrawFrame(animator);
            }
            else
            {
                work->sprites.aniItemEmpty.pos.x = x;
                work->sprites.aniItemEmpty.pos.y = y;
                AnimatorSprite__ProcessAnimation(&work->sprites.aniItemEmpty, NULL, NULL);
                AnimatorSprite__DrawFrame(&work->sprites.aniItemEmpty);
            }

            if (cursor == index)
            {
                if (moved)
                    AnimatorSprite__SetAnimation(&work->sprites.aniItemCursor, 1);

                work->sprites.aniItemCursor.pos.x = x;
                work->sprites.aniItemCursor.pos.y = y;
                AnimatorSprite__ProcessAnimation(&work->sprites.aniItemCursor, NULL, NULL);
                AnimatorSprite__DrawFrame(&work->sprites.aniItemCursor);
            }

            x += 34;
            index++;
        }
    }
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x24
	str r1, [sp, #4]
	ldr r1, =0x000011FC
	str r0, [sp]
	add r0, r0, r1
	mov r1, #0
	str r2, [sp, #8]
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, =0x00002264
	ldr r0, [sp]
	add r0, r0, r1
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0
	str r0, [sp, #0x14]
	str r0, [sp, #0x1c]
	ldr r1, =0x000016AC
	ldr r0, [sp]
	add r0, r0, r1
	str r0, [sp, #0x10]
_021559BE:
	ldr r0, [sp, #0x1c]
	cmp r0, #0
	bne _021559CA
	mov r4, #0xa
	mov r5, #0x53
	b _021559CE
_021559CA:
	mov r4, #0xa
	mov r5, #0x75
_021559CE:
	mov r0, #0
	str r0, [sp, #0x18]
	ldr r1, =0x00002264
	ldr r0, [sp]
	ldr r6, [sp, #0x10]
	add r0, r0, r1
	str r0, [sp, #0xc]
	ldr r1, =0x00001260
	ldr r0, [sp]
	add r7, r0, r1
	sub r1, #0x64
	add r0, r0, r1
	str r0, [sp, #0x20]
_021559E8:
	ldr r0, [sp, #0x20]
	mov r1, #0
	strh r4, [r0, #8]
	mov r2, r1
	strh r5, [r0, #0xa]
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0x20]
	bl AnimatorSprite__DrawFrame
	mov r0, #1
	bl MainMenu__CheckItemUnlocked
	cmp r0, #0
	beq _02155A1C
	mov r1, #0
	strh r4, [r6, #8]
	mov r0, r6
	mov r2, r1
	strh r5, [r6, #0xa]
	bl AnimatorSprite__ProcessAnimation
	mov r0, r6
	bl AnimatorSprite__DrawFrame
	b _02155A30
_02155A1C:
	ldr r0, [sp, #0xc]
	mov r1, #0
	strh r4, [r0, #8]
	mov r2, r1
	strh r5, [r0, #0xa]
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0xc]
	bl AnimatorSprite__DrawFrame
_02155A30:
	ldr r1, [sp, #4]
	ldr r0, [sp, #0x14]
	cmp r1, r0
	bne _02155A5A
	ldr r0, [sp, #8]
	cmp r0, #0
	beq _02155A46
	mov r0, r7
	mov r1, #1
	bl AnimatorSprite__SetAnimation
_02155A46:
	mov r1, #0
	strh r4, [r7, #8]
	mov r0, r7
	mov r2, r1
	strh r5, [r7, #0xa]
	bl AnimatorSprite__ProcessAnimation
	mov r0, r7
	bl AnimatorSprite__DrawFrame
_02155A5A:
	add r4, #0x22
	lsl r0, r4, #0x10
	asr r4, r0, #0x10
	ldr r0, [sp, #0x14]
	add r6, #0x64
	add r0, r0, #1
	str r0, [sp, #0x14]
	ldr r0, [sp, #0x18]
	add r0, r0, #1
	str r0, [sp, #0x18]
	cmp r0, #7
	blt _021559E8
	mov r1, #0xaf
	ldr r0, [sp, #0x10]
	lsl r1, r1, #2
	add r0, r0, r1
	str r0, [sp, #0x10]
	ldr r0, [sp, #0x1c]
	add r0, r0, #1
	str r0, [sp, #0x1c]
	cmp r0, #2
	blt _021559BE
	add sp, #0x24
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the two rows of medals
NONMATCH_FUNC void MainMenu__DrawMedals(MainMenu *work, s32 cursor, BOOL moved)
{
#ifdef NON_MATCHING
    s32 index = 0;
    u32 first = 0;
    u32 row;
    u32 i;
    s16 x;
    s16 y;

    AnimatorSprite__ProcessAnimation(&work->sprites.aniItemFrame, NULL, NULL);
    AnimatorSprite__ProcessAnimation(&work->sprites.aniItemEmpty, NULL, NULL);

    for (row = 0; row < 2; row++)
    {
        if (row == 0)
        {
            x = 10;
            y = 83;
        }
        else
        {
            x = 10;
            y = 117;
        }

        for (i = 0; i < MEDAL_COUNT / 2; i++)
        {
            work->sprites.aniItemFrame.pos.x = x;
            work->sprites.aniItemFrame.pos.y = y;
            AnimatorSprite__ProcessAnimation(&work->sprites.aniItemFrame, NULL, NULL);
            AnimatorSprite__DrawFrame(&work->sprites.aniItemFrame);

            if (MainMenu__CheckItemUnlocked(TAB_MEDALS))
            {
                AnimatorSprite *animator = &work->sprites.aniMedal[i + first];
                animator->pos.x          = x;
                animator->pos.y          = y;
                AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
                AnimatorSprite__DrawFrame(animator);
            }
            else
            {
                work->sprites.aniItemEmpty.pos.x = x;
                work->sprites.aniItemEmpty.pos.y = y;
                AnimatorSprite__ProcessAnimation(&work->sprites.aniItemEmpty, NULL, NULL);
                AnimatorSprite__DrawFrame(&work->sprites.aniItemEmpty);
            }

            if (cursor == index)
            {
                if (moved)
                    AnimatorSprite__SetAnimation(&work->sprites.aniItemCursor, 1);

                work->sprites.aniItemCursor.pos.x = x;
                work->sprites.aniItemCursor.pos.y = y;
                AnimatorSprite__ProcessAnimation(&work->sprites.aniItemCursor, NULL, NULL);
                AnimatorSprite__DrawFrame(&work->sprites.aniItemCursor);
            }

            x += 34;
            index++;
        }

        first += MEDAL_COUNT / 2;
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x28
	str r1, [sp, #4]
	ldr r1, =0x000011FC
	str r0, [sp]
	add r0, r0, r1
	mov r1, #0
	str r2, [sp, #8]
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, =0x00002264
	ldr r0, [sp]
	add r0, r0, r1
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0
	str r0, [sp, #0x18]
	str r0, [sp, #0x1c]
	str r0, [sp, #0x14]
_02155AC8:
	ldr r0, [sp, #0x1c]
	cmp r0, #0
	bne _02155AD4
	mov r4, #0xa
	mov r5, #0x53
	b _02155AD8
_02155AD4:
	mov r4, #0xa
	mov r5, #0x75
_02155AD8:
	ldr r1, =0x00002264
	ldr r0, [sp]
	mov r7, #0
	add r0, r0, r1
	str r0, [sp, #0x10]
	ldr r1, =0x00001C24
	ldr r0, [sp]
	add r0, r0, r1
	str r0, [sp, #0x24]
	ldr r1, =0x00001260
	ldr r0, [sp]
	add r6, r0, r1
	sub r1, #0x64
	add r0, r0, r1
	str r0, [sp, #0x20]
_02155AF6:
	ldr r0, [sp, #0x20]
	mov r1, #0
	strh r4, [r0, #8]
	mov r2, r1
	strh r5, [r0, #0xa]
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0x20]
	bl AnimatorSprite__DrawFrame
	mov r0, #2
	bl MainMenu__CheckItemUnlocked
	cmp r0, #0
	beq _02155B38
	ldr r0, [sp, #0x14]
	add r1, r7, r0
	mov r2, r1
	mov r0, #0x64
	mul r2, r0
	ldr r0, [sp, #0x24]
	mov r1, #0
	add r0, r0, r2
	strh r4, [r0, #8]
	str r0, [sp, #0xc]
	mov r2, r1
	strh r5, [r0, #0xa]
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0xc]
	bl AnimatorSprite__DrawFrame
	b _02155B4C
_02155B38:
	ldr r0, [sp, #0x10]
	mov r1, #0
	strh r4, [r0, #8]
	mov r2, r1
	strh r5, [r0, #0xa]
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0x10]
	bl AnimatorSprite__DrawFrame
_02155B4C:
	ldr r1, [sp, #4]
	ldr r0, [sp, #0x18]
	cmp r1, r0
	bne _02155B76
	ldr r0, [sp, #8]
	cmp r0, #0
	beq _02155B62
	mov r0, r6
	mov r1, #1
	bl AnimatorSprite__SetAnimation
_02155B62:
	mov r1, #0
	strh r4, [r6, #8]
	mov r0, r6
	mov r2, r1
	strh r5, [r6, #0xa]
	bl AnimatorSprite__ProcessAnimation
	mov r0, r6
	bl AnimatorSprite__DrawFrame
_02155B76:
	add r4, #0x22
	lsl r0, r4, #0x10
	asr r4, r0, #0x10
	ldr r0, [sp, #0x18]
	add r7, r7, #1
	add r0, r0, #1
	str r0, [sp, #0x18]
	cmp r7, #7
	blt _02155AF6
	ldr r0, [sp, #0x14]
	add r0, r0, #7
	str r0, [sp, #0x14]
	ldr r0, [sp, #0x1c]
	add r0, r0, #1
	str r0, [sp, #0x1c]
	cmp r0, #2
	blt _02155AC8
	add sp, #0x28
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the heading of the collection
NONMATCH_FUNC void MainMenu__DrawHeading(MainMenu *work, s16 x, s16 y)
{
#ifdef NON_MATCHING
    work->sprites.aniHeading.pos.x = x;
    work->sprites.aniHeading.pos.y = y;
    AnimatorSprite__ProcessAnimation(&work->sprites.aniHeading, NULL, NULL);
    AnimatorSprite__DrawFrame(&work->sprites.aniHeading);

    work->sprites.aniHeadingEdge.pos.x = x;
    work->sprites.aniHeadingEdge.pos.y = y;
    AnimatorSprite__ProcessAnimation(&work->sprites.aniHeadingEdge, NULL, NULL);
    AnimatorSprite__DrawFrame(&work->sprites.aniHeadingEdge);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r4, r0
	ldr r0, =0x00000838
	mov r5, r1
	add r7, r4, r0
	mov r1, #0
	mov r6, r2
	strh r5, [r7, #8]
	mov r0, r7
	mov r2, r1
	strh r6, [r7, #0xa]
	bl AnimatorSprite__ProcessAnimation
	mov r0, r7
	bl AnimatorSprite__DrawFrame
	ldr r0, =0x000007D4
	mov r1, #0
	add r4, r4, r0
	strh r5, [r4, #8]
	mov r0, r4
	mov r2, r1
	strh r6, [r4, #0xa]
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the name of the tab and, with arrows, the buttons that change it
NONMATCH_FUNC void MainMenu__DrawTabs(MainMenu *work, s32 tab, s32 x, s32 y, BOOL arrows)
{
#ifdef NON_MATCHING
    if (y <= -32 || y > 192)
        return;

    work->sprites.aniTabFrame.pos.x = x;
    work->sprites.aniTabFrame.pos.y = y;
    AnimatorSprite__ProcessAnimation(&work->sprites.aniTabFrame, NULL, NULL);
    AnimatorSprite__DrawFrame(&work->sprites.aniTabFrame);

    if (tab < TAB_COUNT)
    {
        u16 animID; // left unset for a tab below 0, which there isn't

        if (MainMenu__CheckItemUnlocked(tab))
        {
            switch (tab)
            {
                case TAB_MATERIALS:
                    animID = 27;
                    break;

                case TAB_EMERALDS:
                    animID = 28;
                    break;

                case TAB_MEDALS:
                    animID = 29;
                    break;
            }
        }
        else
        {
            switch (tab)
            {
                case TAB_MATERIALS:
                    animID = 31;
                    break;

                case TAB_EMERALDS:
                    animID = 31;
                    break;

                case TAB_MEDALS:
                    animID = 30;
                    break;
            }
        }

        if (animID != work->sprites.aniTab.animID)
            AnimatorSprite__SetAnimation(&work->sprites.aniTab, animID);

        work->sprites.aniTab.pos.x = x;
        work->sprites.aniTab.pos.y = y;
        AnimatorSprite__ProcessAnimation(&work->sprites.aniTab, NULL, NULL);
        AnimatorSprite__DrawFrame(&work->sprites.aniTab);
    }

    if (arrows)
    {
        AnimatorSprite__ProcessAnimation(&work->sprites.aniTabArrow, NULL, NULL);
        work->sprites.aniTabArrow.pos.y = y + 4;
        work->sprites.aniTabArrow.flags &= ~ANIMATOR_FLAG_FLIP_X;
        work->sprites.aniTabArrow.pos.x = x - 24;
        AnimatorSprite__DrawFrame(&work->sprites.aniTabArrow);
        work->sprites.aniTabArrow.flags |= ANIMATOR_FLAG_FLIP_X;
        work->sprites.aniTabArrow.pos.x = x + 216;
        AnimatorSprite__DrawFrame(&work->sprites.aniTabArrow);

        work->sprites.aniShoulderL.pos.x = x - 17;
        work->sprites.aniShoulderL.pos.y = y + 22;
        AnimatorSprite__ProcessAnimation(&work->sprites.aniShoulderL, NULL, NULL);
        AnimatorSprite__DrawFrame(&work->sprites.aniShoulderL);

        work->sprites.aniShoulderR.pos.x = x + 193;
        work->sprites.aniShoulderR.pos.y = y + 22;
        AnimatorSprite__ProcessAnimation(&work->sprites.aniShoulderR, NULL, NULL);
        AnimatorSprite__DrawFrame(&work->sprites.aniShoulderR);
    }
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r6, r0
	mov r0, #0x1f
	mov r5, r3
	mvn r0, r0
	mov r4, r1
	str r2, [sp]
	cmp r5, r0
	ble _02155C08
	cmp r5, #0xc0
	ble _02155C0A
_02155C08:
	b _02155D10
_02155C0A:
	mov r0, #9
	lsl r0, r0, #8
	add r0, r6, r0
	ldr r1, [sp]
	str r0, [sp, #8]
	strh r1, [r0, #8]
	mov r1, #0
	mov r2, r1
	strh r5, [r0, #0xa]
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #8]
	bl AnimatorSprite__DrawFrame
	cmp r4, #3
	bge _02155C92
	ldr r0, =0x0000089C
	add r0, r6, r0
	str r0, [sp, #4]
	mov r0, r4
	bl MainMenu__CheckItemUnlocked
	cmp r0, #0
	beq _02155C54
	cmp r4, #0
	beq _02155C48
	cmp r4, #1
	beq _02155C4C
	cmp r4, #2
	beq _02155C50
	b _02155C6C
_02155C48:
	mov r7, #0x1b
	b _02155C6C
_02155C4C:
	mov r7, #0x1c
	b _02155C6C
_02155C50:
	mov r7, #0x1d
	b _02155C6C
_02155C54:
	cmp r4, #0
	beq _02155C62
	cmp r4, #1
	beq _02155C66
	cmp r4, #2
	beq _02155C6A
	b _02155C6C
_02155C62:
	mov r7, #0x1f
	b _02155C6C
_02155C66:
	mov r7, #0x1f
	b _02155C6C
_02155C6A:
	mov r7, #0x1e
_02155C6C:
	ldr r0, [sp, #4]
	ldrh r0, [r0, #0xc]
	cmp r7, r0
	beq _02155C7C
	ldr r0, [sp, #4]
	mov r1, r7
	bl AnimatorSprite__SetAnimation
_02155C7C:
	ldr r1, [sp]
	ldr r0, [sp, #4]
	strh r1, [r0, #8]
	mov r1, #0
	mov r2, r1
	strh r5, [r0, #0xa]
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #4]
	bl AnimatorSprite__DrawFrame
_02155C92:
	ldr r0, [sp, #0x20]
	cmp r0, #0
	beq _02155D10
	ldr r0, =0x00000964
	mov r1, #0
	add r4, r6, r0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r5, #4
	strh r0, [r4, #0xa]
	ldr r1, [r4, #0x3c]
	mov r0, #0x80
	bic r1, r0
	str r1, [r4, #0x3c]
	ldr r0, [sp]
	sub r0, #0x18
	strh r0, [r4, #8]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	ldr r1, [r4, #0x3c]
	mov r0, #0x80
	orr r0, r1
	str r0, [r4, #0x3c]
	ldr r0, [sp]
	add r0, #0xd8
	strh r0, [r4, #8]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	ldr r0, =0x0000219C
	mov r1, #0
	add r4, r6, r0
	ldr r0, [sp]
	add r5, #0x16
	sub r0, #0x11
	strh r0, [r4, #8]
	mov r0, r4
	mov r2, r1
	strh r5, [r4, #0xa]
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	mov r0, #0x22
	lsl r0, r0, #8
	add r4, r6, r0
	ldr r0, [sp]
	mov r1, #0
	add r0, #0xc1
	str r0, [sp]
	strh r0, [r4, #8]
	mov r0, r4
	mov r2, r1
	strh r5, [r4, #0xa]
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	bl AnimatorSprite__DrawFrame
_02155D10:
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws how many rings there are
NONMATCH_FUNC void MainMenu__DrawRingCount(MainMenu *work, s16 x, s16 y, u32 count)
{
#ifdef NON_MATCHING
    work->sprites.aniRing.pos.x = x;
    work->sprites.aniRing.pos.y = y;
    AnimatorSprite__ProcessAnimation(&work->sprites.aniRing, NULL, NULL);
    AnimatorSprite__DrawFrame(&work->sprites.aniRing);

    if (count != RING_NONE)
    {
        if (count > RING_MAX)
            count = RING_MAX;

        s16 digitX = x + 26;
        s32 unit   = 100000;
        u32 i;
        for (i = 0; i < 6; i++)
        {
            s32 digit = FX_DivS32(count, unit);
            count -= digit * unit;
            unit = FX_DivS32(unit, 10);
            MainMenu__DrawBigDigit(work, digitX, y + 12, digit);
            digitX += 9;
        }
    }
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r5, r1
	ldr r1, =0x000012C4
	str r0, [sp]
	add r4, r0, r1
	mov r1, #0
	mov r7, r2
	strh r5, [r4, #8]
	mov r0, r4
	mov r2, r1
	mov r6, r3
	strh r7, [r4, #0xa]
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	mov r0, #0
	mvn r0, r0
	cmp r6, r0
	beq _02155D9E
	ldr r0, =0x000F423F
	cmp r6, r0
	bls _02155D54
	mov r6, r0
_02155D54:
	add r5, #0x1a
	lsl r0, r5, #0x10
	asr r5, r0, #0x10
	mov r0, #0
	add r7, #0xc
	str r0, [sp, #4]
	lsl r0, r7, #0x10
	asr r0, r0, #0x10
	ldr r4, =0x000186A0
	str r0, [sp, #8]
_02155D68:
	mov r0, r6
	mov r1, r4
	bl FX_DivS32
	mov r7, r0
	mul r0, r4
	sub r6, r6, r0
	mov r0, r4
	mov r1, #0xa
	bl FX_DivS32
	mov r4, r0
	lsl r3, r7, #0x18
	ldr r0, [sp]
	ldr r2, [sp, #8]
	mov r1, r5
	lsr r3, r3, #0x18
	bl MainMenu__DrawBigDigit
	add r5, #9
	lsl r0, r5, #0x10
	asr r5, r0, #0x10
	ldr r0, [sp, #4]
	add r0, r0, #1
	str r0, [sp, #4]
	cmp r0, #6
	blt _02155D68
_02155D9E:
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the frame of the text
NONMATCH_FUNC void MainMenu__DrawBorder(MainMenu *work, s16 x, s16 y)
{
#ifdef NON_MATCHING
    work->sprites.aniBorder.pos.x = x;
    work->sprites.aniBorder.pos.y = y;
    AnimatorSprite__ProcessAnimation(&work->sprites.aniBorder, NULL, NULL);
    AnimatorSprite__DrawFrame(&work->sprites.aniBorder);
#else
    // clang-format off
	push {r4, lr}
	ldr r3, =0x000009C8
	add r4, r0, r3
	strh r1, [r4, #8]
	mov r1, #0
	strh r2, [r4, #0xa]
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws a digit of how many of a material there are
NONMATCH_FUNC void MainMenu__DrawSmallDigit(MainMenu *work, s32 x, s32 y, u8 digit)
{
#ifdef NON_MATCHING
    if (x >= -16 && x < 256 && y >= -16 && y < 192)
    {
        AnimatorSprite *animator = &work->sprites.aniDigit[0][digit];
        animator->pos.x          = x;
        animator->pos.y          = y;
        AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
        AnimatorSprite__DrawFrame(animator);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, #0xf
	mvn r5, r5
	cmp r1, r5
	blt _02155E08
	mov r4, #1
	lsl r4, r4, #8
	cmp r1, r4
	bge _02155E08
	cmp r2, r5
	blt _02155E08
	cmp r2, #0xc0
	bge _02155E08
	ldr r4, =0x00000A2C
	add r4, r0, r4
	mov r0, #0x64
	mul r0, r3
	add r4, r4, r0
	strh r1, [r4, #8]
	mov r1, #0
	strh r2, [r4, #0xa]
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	bl AnimatorSprite__DrawFrame
_02155E08:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws a digit of the rings
NONMATCH_FUNC void MainMenu__DrawBigDigit(MainMenu *work, s32 x, s32 y, u8 digit)
{
#ifdef NON_MATCHING
    if (x >= -16 && x < 256 && y >= -16 && y < 192)
    {
        AnimatorSprite *animator = &work->sprites.aniDigit[1][digit];
        animator->pos.x          = x;
        animator->pos.y          = y;
        AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
        AnimatorSprite__DrawFrame(animator);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, #0xf
	mvn r5, r5
	cmp r1, r5
	blt _02155E48
	mov r4, #1
	lsl r4, r4, #8
	cmp r1, r4
	bge _02155E48
	cmp r2, r5
	blt _02155E48
	cmp r2, #0xc0
	bge _02155E48
	ldr r4, =0x00000E14
	add r4, r0, r4
	mov r0, #0x64
	mul r0, r3
	add r4, r4, r0
	strh r1, [r4, #8]
	mov r1, #0
	strh r2, [r4, #0xa]
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	bl AnimatorSprite__DrawFrame
_02155E48:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The material that the screen is touched on: a row of 4 and one of 5
NONMATCH_FUNC u16 MainMenu__GetTouchedMaterial(void)
{
#ifdef NON_MATCHING
    BOOL touched = IsTouchInputEnabled() && (touchInput.flags & (1 << TOUCH_STATE_HAS_PUSH)) != 0;
    if (!touched)
        return TOUCHED_NONE;

    u16 y = touchInput.push.y;
    u16 x = touchInput.push.x;
    u16 left;
    u32 i;

    if ((u32)(y - 83) < 34)
    {
        left = 52;
        for (i = 0; i < 4; i++)
        {
            if ((u32)(x - left) < 38)
                return i;
            left += 38;
        }
    }

    if ((u32)(y - 117) < 34)
    {
        left = 33;
        for (i = 4; i < MATERIAL_KINDS; i++)
        {
            if ((u32)(x - left) < 38)
                return i;
            left += 38;
        }
    }

    return TOUCHED_NONE;
#else
    // clang-format off
	push {r4, lr}
	bl IsTouchInputEnabled
	cmp r0, #0
	beq _02155E68
	ldr r0, =touchInput
	ldrh r1, [r0, #0x12]
	mov r0, #4
	tst r0, r1
	beq _02155E68
	mov r0, #1
	b _02155E6A
_02155E68:
	mov r0, #0
_02155E6A:
	cmp r0, #0
	bne _02155E72
	ldr r0, =0x0000FFFF
	pop {r4, pc}
_02155E72:
	ldr r1, =touchInput
	ldrh r4, [r1, #0x1e]
	ldrh r0, [r1, #0x1c]
	mov r1, r4
	sub r1, #0x53
	cmp r1, #0x22
	bhs _02155E9C
	mov r2, #0x34
	mov r3, #0
_02155E84:
	sub r1, r0, r2
	cmp r1, #0x26
	bhs _02155E90
	lsl r0, r3, #0x10
	lsr r0, r0, #0x10
	pop {r4, pc}
_02155E90:
	add r2, #0x26
	lsl r1, r2, #0x10
	add r3, r3, #1
	lsr r2, r1, #0x10
	cmp r3, #4
	blt _02155E84
_02155E9C:
	sub r4, #0x75
	cmp r4, #0x22
	bhs _02155EBE
	mov r2, #0x21
	mov r3, #4
_02155EA6:
	sub r1, r0, r2
	cmp r1, #0x26
	bhs _02155EB2
	lsl r0, r3, #0x10
	lsr r0, r0, #0x10
	pop {r4, pc}
_02155EB2:
	add r2, #0x26
	lsl r1, r2, #0x10
	add r3, r3, #1
	lsr r2, r1, #0x10
	cmp r3, #9
	blt _02155EA6
_02155EBE:
	ldr r0, =0x0000FFFF
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The emerald or medal that the screen is touched on: two rows of 7
NONMATCH_FUNC u16 MainMenu__GetTouchedGridItem(void)
{
#ifdef NON_MATCHING
    BOOL touched = IsTouchInputEnabled() && (touchInput.flags & (1 << TOUCH_STATE_HAS_PUSH)) != 0;
    if (!touched)
        return TOUCHED_NONE;

    u16 y    = touchInput.push.y;
    u16 x    = touchInput.push.x;
    u16 left = 9;
    u16 top  = 83;
    u32 row;
    u32 i;

    for (row = 0; row < 2; row++)
    {
        if ((u32)(y - top) < 34)
        {
            for (i = 0; i < 7; i++)
            {
                if ((u32)(x - left) < 34)
                    return i + row * 7;
                left += 34;
            }
        }
        top += 34;
    }

    return TOUCHED_NONE;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	bl IsTouchInputEnabled
	cmp r0, #0
	beq _02155EE4
	ldr r0, =touchInput
	ldrh r1, [r0, #0x12]
	mov r0, #4
	tst r0, r1
	beq _02155EE4
	mov r0, #1
	b _02155EE6
_02155EE4:
	mov r0, #0
_02155EE6:
	cmp r0, #0
	bne _02155EEE
	ldr r0, =0x0000FFFF
	pop {r3, r4, r5, r6, r7, pc}
_02155EEE:
	ldr r0, =touchInput
	mov r3, #0
	ldrh r5, [r0, #0x1e]
	ldrh r6, [r0, #0x1c]
	mov r1, #9
	mov r2, #0x53
	mov r0, r3
_02155EFC:
	sub r4, r5, r2
	cmp r4, #0x22
	bhs _02155F22
	mov r4, r0
_02155F04:
	sub r7, r6, r1
	cmp r7, #0x22
	bhs _02155F16
	mov r0, #7
	mul r0, r3
	add r0, r4, r0
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	pop {r3, r4, r5, r6, r7, pc}
_02155F16:
	add r1, #0x22
	lsl r1, r1, #0x10
	add r4, r4, #1
	lsr r1, r1, #0x10
	cmp r4, #7
	blt _02155F04
_02155F22:
	add r2, #0x22
	lsl r2, r2, #0x10
	add r3, r3, #1
	lsr r2, r2, #0x10
	cmp r3, #2
	blt _02155EFC
	ldr r0, =0x0000FFFF
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tells whether the arrow to the tab before is touched
NONMATCH_FUNC BOOL MainMenu__IsTabLeftTouched(MainMenu *work)
{
#ifdef NON_MATCHING
    BOOL touched = IsTouchInputEnabled() && (touchInput.flags & (1 << TOUCH_STATE_HAS_PUSH)) != 0;
    if (!touched)
        return FALSE;

    u16 y = touchInput.push.y;
    if (touchInput.push.x < 32 && (u32)(y - 40) < 32)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	push {r3, lr}
	bl IsTouchInputEnabled
	cmp r0, #0
	beq _02155F54
	ldr r0, =touchInput
	ldrh r1, [r0, #0x12]
	mov r0, #4
	tst r0, r1
	beq _02155F54
	mov r0, #1
	b _02155F56
_02155F54:
	mov r0, #0
_02155F56:
	cmp r0, #0
	bne _02155F5E
	mov r0, #0
	pop {r3, pc}
_02155F5E:
	ldr r0, =touchInput
	ldrh r1, [r0, #0x1e]
	ldrh r0, [r0, #0x1c]
	cmp r0, #0x20
	bhs _02155F72
	sub r1, #0x28
	cmp r1, #0x20
	bhs _02155F72
	mov r0, #1
	pop {r3, pc}
_02155F72:
	mov r0, #0
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tells whether the arrow to the next tab is touched
NONMATCH_FUNC BOOL MainMenu__IsTabRightTouched(MainMenu *work)
{
#ifdef NON_MATCHING
    BOOL touched = IsTouchInputEnabled() && (touchInput.flags & (1 << TOUCH_STATE_HAS_PUSH)) != 0;
    if (!touched)
        return FALSE;

    u16 y = touchInput.push.y;
    if ((u32)(touchInput.push.x - 224) < 32 && (u32)(y - 40) < 32)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	push {r3, lr}
	bl IsTouchInputEnabled
	cmp r0, #0
	beq _02155F94
	ldr r0, =touchInput
	ldrh r1, [r0, #0x12]
	mov r0, #4
	tst r0, r1
	beq _02155F94
	mov r0, #1
	b _02155F96
_02155F94:
	mov r0, #0
_02155F96:
	cmp r0, #0
	bne _02155F9E
	mov r0, #0
	pop {r3, pc}
_02155F9E:
	ldr r0, =touchInput
	ldrh r1, [r0, #0x1e]
	ldrh r0, [r0, #0x1c]
	sub r0, #0xe0
	cmp r0, #0x20
	bhs _02155FB4
	sub r1, #0x28
	cmp r1, #0x20
	bhs _02155FB4
	mov r0, #1
	pop {r3, pc}
_02155FB4:
	mov r0, #0
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the area of the button that goes back
NONMATCH_FUNC void MainMenu__InitBackTouchArea(MainMenu *work)
{
#ifdef NON_MATCHING
    Vec2Fx16 position;
    HitboxRect box;

    TouchField__Init(&work->touchField);
    work->touchField.delayDuration1 = 0;

    position.x = 16;
    position.y = 176;
    box.left   = -12;
    box.top    = -12;
    box.right  = 12;
    box.bottom = 12;
    TouchField__InitAreaShape(&work->backArea, &position, TouchField__PointInRect, (const TouchRectUnknown *)&box, NULL, NULL);

    work->backAreaAdded = FALSE;
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0x1c
	mov r4, r0
	mov r0, #0x69
	lsl r0, r0, #2
	add r0, r4, r0
	bl TouchField__Init
	mov r0, #0x6d
	mov r3, #0
	lsl r0, r0, #2
	strb r3, [r4, r0]
	add r0, #8
	mov r2, #0x10
	add r1, sp, #8
	strh r2, [r1]
	mov r2, #0xb0
	strh r2, [r1, #2]
	sub r2, #0xbc
	strh r2, [r1, #4]
	strh r2, [r1, #6]
	mov r2, #0xc
	strh r2, [r1, #8]
	strh r2, [r1, #0xa]
	str r3, [sp]
	str r3, [sp, #4]
	ldr r2, =TouchField__PointInRect
	add r0, r4, r0
	add r1, sp, #8
	add r3, sp, #0xc
	bl TouchField__InitAreaShape
	mov r0, #0x7d
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r4, r0]
	add sp, #0x1c
	pop {r3, r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Adds or removes that area
NONMATCH_FUNC void MainMenu__SetBackArea(MainMenu *work, BOOL enabled)
{
#ifdef NON_MATCHING
    if (work->backAreaAdded != enabled)
    {
        work->backAreaAdded = enabled;

        if (enabled)
            TouchField__AddArea(&work->touchField, &work->backArea, 0xFFFF);
        else
            TouchField__RemoveArea(&work->touchField, &work->backArea);
    }
#else
    // clang-format off
	push {r3, lr}
	mov r2, #0x7d
	mov r3, r0
	lsl r2, r2, #2
	ldr r0, [r3, r2]
	cmp r0, r1
	beq _02156040
	str r1, [r3, r2]
	cmp r1, #0
	beq _02156032
	mov r0, r2
	sub r2, #0x38
	sub r0, #0x50
	add r1, r3, r2
	ldr r2, =0x0000FFFF
	add r0, r3, r0
	bl TouchField__AddArea
	pop {r3, pc}
_02156032:
	mov r0, r2
	sub r0, #0x50
	sub r2, #0x38
	add r0, r3, r0
	add r1, r3, r2
	bl TouchField__RemoveArea
_02156040:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tells whether the button that goes back is being touched
NONMATCH_FUNC BOOL MainMenu__IsBackHeld(MainMenu *work)
{
#ifdef NON_MATCHING
    if (!work->backAreaAdded)
        return FALSE;

    u32 flags = work->backArea.responseFlags;
    if ((flags & TOUCHAREA_RESPONSE_CHECK_RECT2) != 0)
        return FALSE;

    if ((flags & TOUCHAREA_RESPONSE_IN_BOUNDS) != 0)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	mov r1, #0x7d
	lsl r1, r1, #2
	ldr r2, [r0, r1]
	cmp r2, #0
	bne _02156056
	mov r0, #0
	bx lr
_02156056:
	sub r1, #0x24
	ldr r1, [r0, r1]
	mov r0, #2
	lsl r0, r0, #0xa
	tst r0, r1
	beq _02156066
	mov r0, #0
	bx lr
_02156066:
	mov r0, #0x10
	tst r0, r1
	beq _02156070
	mov r0, #1
	bx lr
_02156070:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tells whether it has been tapped
NONMATCH_FUNC BOOL MainMenu__IsBackTapped(MainMenu *work)
{
#ifdef NON_MATCHING
    if (!work->backAreaAdded)
        return FALSE;

    u32 flags = work->backArea.responseFlags;
    if ((flags & TOUCHAREA_RESPONSE_CHECK_RECT2) != 0)
        return FALSE;

    if ((flags & TOUCHAREA_RESPONSE_40000) != 0)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	mov r1, #0x7d
	lsl r1, r1, #2
	ldr r2, [r0, r1]
	cmp r2, #0
	bne _02156082
	mov r0, #0
	bx lr
_02156082:
	sub r1, #0x24
	ldr r2, [r0, r1]
	mov r0, #2
	lsl r0, r0, #0xa
	mov r1, r2
	tst r1, r0
	beq _02156094
	mov r0, #0
	bx lr
_02156094:
	lsl r0, r0, #7
	tst r0, r2
	beq _0215609E
	mov r0, #1
	bx lr
_0215609E:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Nothing to release here: empty in the game
NONMATCH_FUNC void MainMenu__ReleaseNothing2(MainMenu *work)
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
// Releases the menu's sprites and starts the sea chart
NONMATCH_FUNC void MainMenu__State_OpenSeaMap(MainMenu *work)
{
#ifdef NON_MATCHING
    work->hidden = TRUE;
    ReleaseSysSound();
    MainMenu__ReleaseSprites(work);
    LoadSpriteButtonCursorSprite();
    LoadSpriteButtonTouchpadSprite();
    CreateSeaMapMenu(work->useEngineB);
    MainMenu__SetState(work, MainMenu__State_SeaMap);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r0, #1
	str r0, [r4, #0x14]
	bl ReleaseSysSound
	mov r0, r4
	bl MainMenu__ReleaseSprites
	bl LoadSpriteButtonCursorSprite
	bl LoadSpriteButtonTouchpadSprite
	ldr r0, [r4, #0]
	bl CreateSeaMapMenu
	ldr r1, =MainMenu__State_SeaMap
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the sea chart
NONMATCH_FUNC void MainMenu__State_SeaMap(MainMenu *work)
{
#ifdef NON_MATCHING
    if (!IsSeaMapViewActive())
        MainMenu__SetState(work, MainMenu__State_CloseSeaMap);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl IsSeaMapViewActive
	cmp r0, #0
	bne _021560EC
	ldr r1, =MainMenu__State_CloseSeaMap
	mov r0, r4
	bl MainMenu__SetState
_021560EC:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The sea chart has ended
NONMATCH_FUNC void MainMenu__State_CloseSeaMap(MainMenu *work)
{
#ifdef NON_MATCHING
    s32 event = GetSeaMapViewExitEvent();

    ReleaseSpriteButtonTouchpadSprite();
    ReleaseSpriteButtonCursorSprite();

    switch (event)
    {
        case 1:
            SaveGame__SetProgressType(11);
            MainMenu__SetExit(work, MAINMENU_EXIT_SEAMAP);
            MainMenu__SetState(work, NULL);
            break;

        case 2:
            work->hidden = FALSE;
            MainMenu__SetupDisplay(work);
            CreateThreadWorker(&work->thread, (ThreadFunc)MainMenu__ReloadSprites, work, THREAD_PRIO);
            MainMenu__SetState(work, MainMenu__State_WaitReloadFromMap);
            LoadSysSoundVillage();
            PlaySysVillageTrack(FALSE);
            break;

        default:
            work->hidden = FALSE;
            MainMenu__SetExit(work, MAINMENU_EXIT_TITLE);
            MainMenu__SetState(work, NULL);
            break;
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r4, r0
	bl GetSeaMapViewExitEvent
	mov r5, r0
	bl ReleaseSpriteButtonTouchpadSprite
	bl ReleaseSpriteButtonCursorSprite
	cmp r5, #1
	beq _02156110
	cmp r5, #2
	beq _02156128
	b _02156154
_02156110:
	mov r0, #0xb
	bl SaveGame__SetProgressType
	mov r0, r4
	mov r1, #4
	bl MainMenu__SetExit
	mov r0, r4
	mov r1, #0
	bl MainMenu__SetState
	pop {r3, r4, r5, pc}
_02156128:
	mov r0, #0
	str r0, [r4, #0x14]
	mov r0, r4
	bl MainMenu__SetupDisplay
	ldr r0, =0x00002468
	ldr r1, =MainMenu__ReloadSprites
	add r0, r4, r0
	mov r2, r4
	mov r3, #0x16
	bl CreateThreadWorker
	ldr r1, =MainMenu__State_WaitReloadFromMap
	mov r0, r4
	bl MainMenu__SetState
	bl LoadSysSoundVillage
	mov r0, #0
	bl PlaySysVillageTrack
	pop {r3, r4, r5, pc}
_02156154:
	mov r1, #0
	mov r0, r4
	str r1, [r4, #0x14]
	bl MainMenu__SetExit
	mov r0, r4
	mov r1, #0
	bl MainMenu__SetState
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Starts the stage select
NONMATCH_FUNC void MainMenu__State_OpenStageSelect(MainMenu *work)
{
#ifdef NON_MATCHING
    work->hidden = TRUE;
    MainMenu__ReleaseSprites(work);

    if (work->openStageSelect)
    {
        StageSelectMenu__Create(work->stageSelect, work->useEngineB,
                                STAGESELECTMENU_FLAG_FADE_IN | STAGESELECTMENU_FLAG_FADE_ENGINE_A_ON_DECIDE | STAGESELECTMENU_FLAG_FADE_ENGINE_B_ON_DECIDE
                                    | STAGESELECTMENU_FLAG_REVERSE_FADE_ON_DECIDE);
    }
    else
    {
        StageSelectMenu__Create(work->stageSelect, work->useEngineB,
                                STAGESELECTMENU_FLAG_FADE_ENGINE_A_ON_DECIDE | STAGESELECTMENU_FLAG_FADE_ENGINE_B_ON_DECIDE | STAGESELECTMENU_FLAG_REVERSE_FADE_ON_DECIDE);
    }

    work->openStageSelect = FALSE;
    work->stage           = STAGE_NONE;
    PlaySysSfx(SFX_OPEN);
    MainMenu__SetState(work, MainMenu__State_StageSelect);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r1, #1
	str r1, [r4, #0x14]
	bl MainMenu__ReleaseSprites
	ldr r0, [r4, #0x18]
	cmp r0, #0
	beq _02156196
	mov r0, r4
	add r0, #0xcc
	ldr r0, [r0, #0]
	ldr r1, [r4, #0]
	mov r2, #0x27
	bl StageSelectMenu__Create
	b _021561A4
_02156196:
	mov r0, r4
	add r0, #0xcc
	ldr r0, [r0, #0]
	ldr r1, [r4, #0]
	mov r2, #0x26
	bl StageSelectMenu__Create
_021561A4:
	mov r0, #0
	str r0, [r4, #0x18]
	mov r0, r4
	mov r1, #0x2e
	add r0, #0xd4
	strh r1, [r0]
	mov r0, #7
	bl PlaySysSfx
	ldr r1, =MainMenu__State_StageSelect
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tails talks about the zone of the stage under the cursor
NONMATCH_FUNC void MainMenu__State_StageSelect(MainMenu *work)
{
#ifdef NON_MATCHING
    if (StageSelectMenu__IsFinished(work->stageSelect))
    {
        MainMenu__SetState(work, MainMenu__State_StageSelectDone);
    }
    else
    {
        u16 stage    = StageSelectMenu__GetStage();
        u16 message  = stage < STAGE_NONE ? MainMenu__stageMessages[stage] : 0;
        u16 previous = work->stage < STAGE_NONE ? MainMenu__stageMessages[work->stage] : 0;

        work->stage = stage;
        if (message != previous)
            NavTailsSpeak(message, NAVTAILS_TIME);
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	add r0, #0xcc
	ldr r0, [r0, #0]
	bl StageSelectMenu__IsFinished
	cmp r0, #0
	beq _021561DE
	ldr r1, =MainMenu__State_StageSelectDone
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
_021561DE:
	mov r0, r4
	add r0, #0xcc
	ldr r0, [r0, #0]
	bl StageSelectMenu__GetStage
	lsl r0, r0, #0x10
	lsr r1, r0, #0x10
	cmp r1, #0x2e
	bhs _021561F8
	ldr r0, =MainMenu__stageMessages
	lsl r2, r1, #1
	ldrh r0, [r0, r2]
	b _021561FA
_021561F8:
	mov r0, #0
_021561FA:
	mov r2, r4
	add r2, #0xd4
	ldrh r2, [r2, #0]
	cmp r2, #0x2e
	bhs _0215620C
	lsl r3, r2, #1
	ldr r2, =MainMenu__stageMessages
	ldrh r2, [r2, r3]
	b _0215620E
_0215620C:
	mov r2, #0
_0215620E:
	add r4, #0xd4
	strh r1, [r4]
	cmp r0, r2
	beq _0215621C
	mov r1, #0xb4
	bl NavTailsSpeak
_0215621C:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The stage select has ended
NONMATCH_FUNC void MainMenu__State_StageSelectDone(MainMenu *work)
{
#ifdef NON_MATCHING
    switch (StageSelectMenu__GetSelection(work->stageSelect))
    {
        case STAGESELECTMENU_SELECTION_DECIDED:
            gameState.gameMode = GAMEMODE_STORY;
            MainMenu__SetExit(work, MAINMENU_EXIT_STAGE);
            SaveGame__GsExit(1);
            MainMenu__SetState(work, NULL);
            break;

        case STAGESELECTMENU_SELECTION_DECIDED_TUTORIAL:
            gameState.gameMode = GAMEMODE_STORY;
            MainMenu__SetExit(work, MAINMENU_EXIT_STAGE_2);
            SaveGame__GsExit(1);
            MainMenu__SetState(work, NULL);
            break;

        case STAGESELECTMENU_SELECTION_CANCELLED:
            if (MainMenu__IsCharacterSelectUnlocked())
            {
                MainMenu__SetState(work, MainMenu__State_OpenCharacterSelect);
            }
            else
            {
                work->hidden = FALSE;
                MainMenu__SetupDisplay(work);
                CreateThreadWorker(&work->thread, (ThreadFunc)MainMenu__ReloadSprites, work, THREAD_PRIO);
                MainMenu__SetState(work, MainMenu__State_WaitReload);
            }
            break;

        default:
            work->hidden = FALSE;
            MainMenu__SetExit(work, MAINMENU_EXIT_TITLE);
            MainMenu__SetState(work, NULL);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	add r0, #0xcc
	ldr r0, [r0, #0]
	bl StageSelectMenu__GetSelection
	cmp r0, #3
	bhi _021562BC
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02156244:
	.hword _021562BC - _02156244 - 2
	.hword _0215624C - _02156244 - 2
	.hword _02156288 - _02156244 - 2
	.hword _0215626A - _02156244 - 2
_0215624C:
	ldr r0, =gameState
	mov r1, #0
	str r1, [r0, #0x14]
	mov r0, r4
	mov r1, #1
	bl MainMenu__SetExit
	mov r0, #1
	bl SaveGame__GsExit
	mov r0, r4
	mov r1, #0
	bl MainMenu__SetState
	pop {r4, pc}
_0215626A:
	ldr r0, =gameState
	mov r1, #0
	str r1, [r0, #0x14]
	mov r0, r4
	mov r1, #2
	bl MainMenu__SetExit
	mov r0, #1
	bl SaveGame__GsExit
	mov r0, r4
	mov r1, #0
	bl MainMenu__SetState
	pop {r4, pc}
_02156288:
	bl MainMenu__IsCharacterSelectUnlocked
	cmp r0, #0
	beq _0215629A
	ldr r1, =MainMenu__State_OpenCharacterSelect
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
_0215629A:
	mov r0, #0
	str r0, [r4, #0x14]
	mov r0, r4
	bl MainMenu__SetupDisplay
	ldr r0, =0x00002468
	ldr r1, =MainMenu__ReloadSprites
	add r0, r4, r0
	mov r2, r4
	mov r3, #0x16
	bl CreateThreadWorker
	ldr r1, =MainMenu__State_WaitReload
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
_021562BC:
	mov r1, #0
	mov r0, r4
	str r1, [r4, #0x14]
	bl MainMenu__SetExit
	mov r0, r4
	mov r1, #0
	bl MainMenu__SetState
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Starts the character select
NONMATCH_FUNC void MainMenu__State_OpenCharacterSelect(MainMenu *work)
{
#ifdef NON_MATCHING
    work->hidden = TRUE;
    MainMenu__ReleaseSprites(work);
    CharacterSelectMenu__Create(work->characterSelect, work->useEngineB, CHARACTERSELECTMENU_FLAG_NONE);
    PlaySysSfx(SFX_OPEN);
    MainMenu__SetState(work, MainMenu__State_CharacterSelect);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r1, #1
	str r1, [r4, #0x14]
	bl MainMenu__ReleaseSprites
	mov r0, r4
	add r0, #0xd0
	ldr r0, [r0, #0]
	ldr r1, [r4, #0]
	mov r2, #0
	bl CharacterSelectMenu__Create
	mov r0, #7
	bl PlaySysSfx
	ldr r1, =MainMenu__State_CharacterSelect
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for it
NONMATCH_FUNC void MainMenu__State_CharacterSelect(MainMenu *work)
{
#ifdef NON_MATCHING
    if (CharacterSelectMenu__IsFinished(work->characterSelect))
        MainMenu__SetState(work, MainMenu__State_CharacterSelectDone);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	add r0, #0xd0
	ldr r0, [r0, #0]
	bl CharacterSelectMenu__IsFinished
	cmp r0, #0
	beq _0215632C
	ldr r1, =MainMenu__State_CharacterSelectDone
	mov r0, r4
	bl MainMenu__SetState
_0215632C:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The character select has ended
NONMATCH_FUNC void MainMenu__State_CharacterSelectDone(MainMenu *work)
{
#ifdef NON_MATCHING
    switch (CharacterSelectMenu__GetSelection(work->characterSelect))
    {
        case CHARACTERSELECTMENU_SELECTION_DECIDED:
            MainMenu__SetState(work, MainMenu__State_OpenStageSelect);
            break;

        case CHARACTERSELECTMENU_SELECTION_CANCELLED:
            work->hidden = FALSE;
            MainMenu__SetupDisplay(work);
            CreateThreadWorker(&work->thread, (ThreadFunc)MainMenu__ReloadSprites, work, THREAD_PRIO);
            MainMenu__SetState(work, MainMenu__State_WaitReload);
            break;

        default:
            work->hidden = FALSE;
            MainMenu__SetExit(work, MAINMENU_EXIT_TITLE);
            MainMenu__SetState(work, NULL);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	add r0, #0xd0
	ldr r0, [r0, #0]
	bl CharacterSelectMenu__GetSelection
	cmp r0, #0
	beq _0215637A
	cmp r0, #1
	beq _0215634E
	cmp r0, #2
	beq _02156358
	b _0215637A
_0215634E:
	ldr r1, =MainMenu__State_OpenStageSelect
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
_02156358:
	mov r0, #0
	str r0, [r4, #0x14]
	mov r0, r4
	bl MainMenu__SetupDisplay
	ldr r0, =0x00002468
	ldr r1, =MainMenu__ReloadSprites
	add r0, r4, r0
	mov r2, r4
	mov r3, #0x16
	bl CreateThreadWorker
	ldr r1, =MainMenu__State_WaitReload
	mov r0, r4
	bl MainMenu__SetState
	pop {r4, pc}
_0215637A:
	mov r1, #0
	mov r0, r4
	str r1, [r4, #0x14]
	bl MainMenu__SetExit
	mov r0, r4
	mov r1, #0
	bl MainMenu__SetState
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the files
NONMATCH_FUNC void MainMenu__Main(void)
{
#ifdef NON_MATCHING
    MainMenu *work = TaskGetWorkCurrent(MainMenu);

    if (IsThreadWorkerFinished(&work->thread))
    {
        CARD_SetThreadPriority(4);
        SetCurrentTaskMainEvent(MainMenu__Main_Start);
    }
#else
    // clang-format off
	push {r3, lr}
	bl GetCurrentTaskWork_
	ldr r1, =0x00002468
	add r0, r0, r1
	bl IsThreadWorkerFinished
	cmp r0, #0
	beq _021563BE
	mov r0, #4
	bl CARD_SetThreadPriority
	ldr r0, =MainMenu__Main_Start
	bl SetCurrentTaskMainEvent
_021563BE:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Puts the menu on the screen
NONMATCH_FUNC void MainMenu__Main_Start(void)
{
#ifdef NON_MATCHING
    MainMenu__Start(TaskGetWorkCurrent(MainMenu));
    SetCurrentTaskMainEvent(MainMenu__Main_Active);
#else
    // clang-format off
	push {r3, lr}
	bl GetCurrentTaskWork_
	bl MainMenu__Start
	ldr r0, =MainMenu__Main_Active
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The menu runs
NONMATCH_FUNC void MainMenu__Main_Active(void)
{
#ifdef NON_MATCHING
    MainMenu *work = TaskGetWorkCurrent(MainMenu);

    MainMenu__ProcessOtherBrightness(work);

    if (!MainMenu__Process(work))
        SetCurrentTaskMainEvent(MainMenu__Main_Exit);
    else
        FontWindow__PrepareSwapBuffer(&work->fontWindow);
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	bl MainMenu__ProcessOtherBrightness
	mov r0, r4
	bl MainMenu__Process
	cmp r0, #0
	bne _021563FA
	mov r0, #1
	b _021563FC
_021563FA:
	mov r0, #0
_021563FC:
	cmp r0, #0
	beq _02156408
	ldr r0, =MainMenu__Main_Exit
	bl SetCurrentTaskMainEvent
	pop {r4, pc}
_02156408:
	add r4, #0xd8
	mov r0, r4
	bl FontWindow__PrepareSwapBuffer
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Leaves
NONMATCH_FUNC void MainMenu__Main_Exit(void)
{
#ifdef NON_MATCHING
    BOOL releaseSound = TRUE;
    MainMenu *work    = TaskGetWorkCurrent(MainMenu);
    s32 exit          = work->nextExit;

    DestroyNavTails();
    DestroyCurrentTask();

    switch (exit)
    {
        case MAINMENU_EXIT_3:
            releaseSound = FALSE;
            break;
    }

    if (releaseSound)
        ReleaseSysSound();

    MainMenu__ChangeSysEvent(exit);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, #1
	bl GetCurrentTaskWork_
	mov r1, #0x62
	lsl r1, r1, #2
	ldr r4, [r0, r1]
	bl DestroyNavTails
	bl DestroyCurrentTask
	cmp r4, #5
	bhi _0215644C
	add r0, r4, r4
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0215643E:
	.hword _0215644C - _0215643E - 2
	.hword _0215644C - _0215643E - 2
	.hword _0215644C - _0215643E - 2
	.hword _0215644A - _0215643E - 2
	.hword _0215644C - _0215643E - 2
	.hword _0215644C - _0215643E - 2
_0215644A:
	mov r5, #0
_0215644C:
	cmp r5, #0
	beq _02156454
	bl ReleaseSysSound
_02156454:
	mov r0, r4
	bl MainMenu__ChangeSysEvent
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the menu
NONMATCH_FUNC void MainMenu__Destructor(Task *task)
{
#ifdef NON_MATCHING
    MainMenu__Release(TaskGetWork(task, MainMenu));
#else
    // clang-format off
	push {r3, lr}
	bl GetTaskWork_
	bl MainMenu__Release
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Darkens the palettes of the materials that the player doesn't have
NONMATCH_FUNC void MainMenu__DarkenMaterials(u16 *palette)
{
#ifdef NON_MATCHING
    u32 i;

    for (i = 0; i < MATERIAL_KINDS; i++, palette += 16)
    {
        if (!MainMenu__HasMaterial(i))
            MIi_CpuClear16(HIDDEN_COLOR, palette, 16 * sizeof(u16));
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r6, =0x00001CE7
	mov r5, r0
	mov r4, #0
	mov r7, #0x20
_02156472:
	lsl r0, r4, #0x10
	lsr r0, r0, #0x10
	bl MainMenu__HasMaterial
	cmp r0, #0
	bne _02156488
	mov r0, r6
	mov r1, r5
	mov r2, r7
	bl MIi_CpuClear16
_02156488:
	add r4, r4, #1
	add r5, #0x20
	cmp r4, #9
	blt _02156472
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The same for the chaos emeralds
NONMATCH_FUNC void MainMenu__DarkenChaosEmeralds(u16 *palette)
{
#ifdef NON_MATCHING
    u32 i;

    for (i = 0; i < EMERALD_COUNT; i++, palette += 16)
    {
        if (!MainMenu__HasChaosEmerald(i))
            MIi_CpuClear16(HIDDEN_COLOR, palette, 16 * sizeof(u16));
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r6, =0x00001CE7
	mov r5, r0
	mov r4, #0
	mov r7, #0x20
_021564A2:
	lsl r0, r4, #0x10
	lsr r0, r0, #0x10
	bl MainMenu__HasChaosEmerald
	cmp r0, #0
	bne _021564B8
	mov r0, r6
	mov r1, r5
	mov r2, r7
	bl MIi_CpuClear16
_021564B8:
	add r4, r4, #1
	add r5, #0x20
	cmp r4, #7
	blt _021564A2
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The same for the sol emeralds
NONMATCH_FUNC void MainMenu__DarkenSolEmeralds(u16 *palette)
{
#ifdef NON_MATCHING
    u32 i;

    for (i = 0; i < EMERALD_COUNT; i++, palette += 16)
    {
        if (!MainMenu__HasSolEmerald(i))
            MIi_CpuClear16(HIDDEN_COLOR, palette, 16 * sizeof(u16));
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r6, =0x00001CE7
	mov r5, r0
	mov r4, #0
	mov r7, #0x20
_021564D2:
	lsl r0, r4, #0x10
	lsr r0, r0, #0x10
	bl MainMenu__HasSolEmerald
	cmp r0, #0
	bne _021564E8
	mov r0, r6
	mov r1, r5
	mov r2, r7
	bl MIi_CpuClear16
_021564E8:
	add r4, r4, #1
	add r5, #0x20
	cmp r4, #7
	blt _021564D2
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The same for the medals
NONMATCH_FUNC void MainMenu__DarkenMedals(u16 *palette)
{
#ifdef NON_MATCHING
    u32 i;

    for (i = 0; i < MEDAL_COUNT; i++, palette += 16)
    {
        if (!MainMenu__HasMedal(i))
            MIi_CpuClear16(HIDDEN_COLOR, palette, 16 * sizeof(u16));
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r6, =0x00001CE7
	mov r5, r0
	mov r4, #0
	mov r7, #0x20
_02156502:
	lsl r0, r4, #0x10
	lsr r0, r0, #0x10
	bl MainMenu__HasMedal
	cmp r0, #0
	bne _02156518
	mov r0, r6
	mov r1, r5
	mov r2, r7
	bl MIi_CpuClear16
_02156518:
	add r4, r4, #1
	add r5, #0x20
	cmp r4, #0xe
	blt _02156502
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

// What the player has, from the save

#include <nitro/code16.h>
// Tells whether the player has any of a material
NONMATCH_FUNC BOOL MainMenu__HasMaterial(u16 material)
{
#ifdef NON_MATCHING
    return SaveGame__HasMaterial(&saveGame.stage, material);
#else
    // clang-format off
	ldr r3, =SaveGame__HasMaterial
	mov r1, r0
	ldr r0, =saveGame+0x00000028
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// How many of a material the player has
NONMATCH_FUNC u32 MainMenu__GetMaterialCount(u16 material)
{
#ifdef NON_MATCHING
    return SaveGame__GetMaterialCount(&saveGame.stage, material);
#else
    // clang-format off
	ldr r3, =SaveGame__GetMaterialCount
	mov r1, r0
	ldr r0, =saveGame+0x00000028
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tells whether the player has a chaos emerald
NONMATCH_FUNC BOOL MainMenu__HasChaosEmerald(u16 emerald)
{
#ifdef NON_MATCHING
    return SaveGame__HasChaosEmerald(&saveGame.chart, emerald);
#else
    // clang-format off
	mov r1, r0
	lsl r1, r1, #0x18
	ldr r3, =SaveGame__HasChaosEmerald
	ldr r0, =saveGame+0x000001D0
	lsr r1, r1, #0x18
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tells whether the player has a sol emerald
NONMATCH_FUNC BOOL MainMenu__HasSolEmerald(u16 emerald)
{
#ifdef NON_MATCHING
    return SaveGame__HasSolEmerald(&saveGame.stage, emerald);
#else
    // clang-format off
	mov r1, r0
	lsl r1, r1, #0x18
	ldr r3, =SaveGame__HasSolEmerald
	ldr r0, =saveGame+0x00000028
	lsr r1, r1, #0x18
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// A medal is had when its mission is completed
NONMATCH_FUNC BOOL MainMenu__HasMedal(u16 medal)
{
#ifdef NON_MATCHING
    u16 missions[MEDAL_COUNT];
    u32 i;

    for (i = 0; i < MEDAL_COUNT; i++)
        missions[i] = MainMenu__MissionForMedal[i];

    if (SaveGame__GetMissionStatus(missions[medal]) >= MISSION_STATE_COMPLETED)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0x1c
	ldr r4, =MainMenu__MissionForMedal
	add r3, sp, #0
	mov r2, #0xe
_0215657A:
	ldrh r1, [r4, #0]
	add r4, r4, #2
	strh r1, [r3]
	add r3, r3, #2
	sub r2, r2, #1
	bne _0215657A
	lsl r1, r0, #1
	add r0, sp, #0
	ldrh r0, [r0, r1]
	bl SaveGame__GetMissionStatus
	cmp r0, #3
	blt _0215659A
	add sp, #0x1c
	mov r0, #1
	pop {r3, r4, pc}
_0215659A:
	mov r0, #0
	add sp, #0x1c
	pop {r3, r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tells whether the story has got to where the character can be chosen
NONMATCH_FUNC BOOL MainMenu__IsCharacterSelectUnlocked(void)
{
#ifdef NON_MATCHING
    if (SaveGame__GetGameProgress() >= 16)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	push {r3, lr}
	bl SaveGame__GetGameProgress
	cmp r0, #0x10
	blt _021565B2
	mov r0, #1
	pop {r3, pc}
_021565B2:
	mov r0, #0
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tells whether the story has got to where there is a sea chart
NONMATCH_FUNC BOOL MainMenu__IsSeaMapUnlocked(void)
{
#ifdef NON_MATCHING
    if (SaveGame__GetGameProgress() >= 3)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	push {r3, lr}
	bl SaveGame__GetGameProgress
	cmp r0, #3
	blt _021565C6
	mov r0, #1
	pop {r3, pc}
_021565C6:
	mov r0, #0
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The rings the player has saved
NONMATCH_FUNC u32 MainMenu__GetRingCount(void)
{
#ifdef NON_MATCHING
    return saveGame.stage.ringCount;
#else
    // clang-format off
	ldr r0, =saveGame+0x00000180
	ldr r0, [r0, #0x3c]
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tells whether the player has anything of a tab
NONMATCH_FUNC BOOL MainMenu__CheckItemUnlocked(s32 tab)
{
#ifdef NON_MATCHING
    u32 i;

    switch (tab)
    {
        case TAB_MATERIALS:
            for (i = 0; i < MATERIAL_KINDS; i++)
            {
                if (MainMenu__HasMaterial(i))
                    return TRUE;
            }
            break;

        case TAB_EMERALDS:
            for (i = 0; i < EMERALD_COUNT; i++)
            {
                if (MainMenu__HasChaosEmerald(i))
                    return TRUE;
                if (MainMenu__HasSolEmerald(i))
                    return TRUE;
            }
            break;

        case TAB_MEDALS:
            for (i = 0; i < MEDAL_COUNT; i++)
            {
                if (MainMenu__HasMedal(i))
                    return TRUE;
            }
            break;
    }

    return FALSE;
#else
    // clang-format off
	push {r4, lr}
	cmp r0, #0
	beq _021565E8
	cmp r0, #1
	beq _02156602
	cmp r0, #2
	beq _0215662C
	b _02156644
_021565E8:
	mov r4, #0
_021565EA:
	lsl r0, r4, #0x10
	lsr r0, r0, #0x10
	bl MainMenu__HasMaterial
	cmp r0, #0
	beq _021565FA
	mov r0, #1
	pop {r4, pc}
_021565FA:
	add r4, r4, #1
	cmp r4, #9
	blt _021565EA
	b _02156644
_02156602:
	mov r4, #0
_02156604:
	lsl r0, r4, #0x10
	lsr r0, r0, #0x10
	bl MainMenu__HasChaosEmerald
	cmp r0, #0
	beq _02156614
	mov r0, #1
	pop {r4, pc}
_02156614:
	lsl r0, r4, #0x10
	lsr r0, r0, #0x10
	bl MainMenu__HasSolEmerald
	cmp r0, #0
	beq _02156624
	mov r0, #1
	pop {r4, pc}
_02156624:
	add r4, r4, #1
	cmp r4, #7
	blt _02156604
	b _02156644
_0215662C:
	mov r4, #0
_0215662E:
	lsl r0, r4, #0x10
	lsr r0, r0, #0x10
	bl MainMenu__HasMedal
	cmp r0, #0
	beq _0215663E
	mov r0, #1
	pop {r4, pc}
_0215663E:
	add r4, r4, #1
	cmp r4, #0xe
	blt _0215662E
_02156644:
	mov r0, #0
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>
