#include <menu/timeAttackRecordsMenu.h>
#include <menu/menuHelpers.h>
#include <menu/timeAttackMenu.h>
#include <game/audio/audioSystem.h>
#include <game/audio/sysSound.h>
#include <game/file/binaryBundle.h>
#include <game/file/fileUnknown.h>
#include <game/graphics/background.h>
#include <game/graphics/mappingsQueue.h>
#include <game/graphics/paletteAnimation.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/sprite.h>
#include <game/graphics/tileCanvas.h>
#include <game/graphics/tilePixels.h>
#include <game/graphics/vramSystem.h>
#include <game/input/padInput.h>
#include <game/input/touchField.h>
#include <game/input/touchInput.h>
#include <game/math/interpolate.h>
#include <game/save/saveGame.h>
#include <game/system/allocator.h>
#include <game/system/task.h>
#include <game/text/fontAnimator.h>
#include <game/text/fontFile.h>
#include <game/util/akUtil.h>
#include <game/util/confirmDialog.h>
#include <game/util/fontConversion.h>
#include <stage/player/player.h>

// --------------------
// CONSTANTS
// --------------------

// files of narc/dm_menu_ta_rank_lz7.narc. The sprites with text, a file for each OSLanguage, follow the first
#define ARCHIVE_FILE_SPRITES          0
#define ARCHIVE_FILE_SPRITES_TEXT     1
#define ARCHIVE_FILE_BACKGROUND_TIMES 7
#define ARCHIVE_FILE_BACKGROUND_STAGE 8
#define ARCHIVE_FILE_DIGITS_TIME      11 // it has the palette of the canvases too
#define ARCHIVE_FILE_DIGITS_DATE      12
#define ARCHIVE_FILE_PALETTES         13

#define DMAS_FILE_SPRITES 0 // of bb/dmas.bb, the sprites of the menu to choose the stage

// Two pages, side by side on a background of 512 pixels: the one shown and the one that comes in
#define PAGE_COUNT 2
#define PAGE_WIDTH HW_LCD_WIDTH
#define PAGE_TILES (HW_LCD_WIDTH / 8)
#define NO_STAGE   0xFFFF
#define NO_TIME    0xFFFF

#define SAVE_STAGE_DEEP_CORE 22 // the numbers of the stages without records in the save data
#define SAVE_STAGE_VS1       39
#define SAVE_STAGE_VS4       42

#define SCREEN_TILE_COUNT    (HW_LCD_WIDTH / 8 * HW_LCD_HEIGHT / 8)
#define SCREEN_MAPPINGS_SIZE (SCREEN_TILE_COUNT * sizeof(GXScrFmtText))
#define MAPPINGS_BUFFER_SIZE sizeof(GXScrText32x32)
#define MAPPING_PALETTE(row) ((row) << GX_SCRFMT_TEXT_COLORPLTT_SHIFT)

// The canvases: where they are on their page, and their sizes, in tiles
#define NAME_X         15
#define NAME_Y         14
#define NAME_WIDTH     14
#define NAME_HEIGHT    3
#define NAME_TEXT_X    4 // pixels
#define NAME_TEXT_Y    4
#define NAME_LENGTH    8
#define BEST_X         21
#define BEST_Y         17
#define BEST_WIDTH     7
#define BEST_HEIGHT    3
#define BEST_TEXT_Y    5 // pixels
#define DATE_X         18
#define DATE_Y         21
#define DATE_WIDTH     11
#define DATE_HEIGHT    2
#define DATE_TEXT_Y    7 // pixels
#define TIMES_X        11
#define TIMES_Y        6
#define TIMES_WIDTH    10
#define TIMES_HEIGHT   2
#define TIMES_TEXT_X   16 // pixels
#define TIME_COUNT     5
#define TIME_LENGTH    7 // m'ss"cc

#define TILE_BYTES        0x20
#define CANVAS_VRAM_START TILE_BYTES // after the empty tile
#define CANVAS_SIZE(name) (name##_WIDTH * name##_HEIGHT * TILE_BYTES)

#define CANVAS_PALETTE_FONT   11
#define CANVAS_PALETTE_DIGITS 10
#define PALETTE_SIZE          0x20
#define FONT_PALETTE          1 // of FontAnimator__Palettes
#define FONT_COLOR_COUNT      4
#define FONT_PALETTE_OFFSET   (CANVAS_PALETTE_FONT * PALETTE_SIZE + sizeof(GXRgb)) // from its second color

// The pictures of the digits, one beside the other
#define DIGITS_WIDTH     13 // tiles
#define TIME_DIGIT_WIDTH  8
#define TIME_DIGIT_HEIGHT 14
#define DATE_DIGIT_WIDTH  6
#define DATE_DIGIT_HEIGHT 8
#define DATE_DIGIT_SPACE  5

#define DATE_LENGTH    16
#define DATE_YEAR_BASE 2 // the clock counts from 2000: what the year's first digit lacks

// Where the sprites are on their page
#define SCREEN_TITLE_X      8
#define SCREEN_TITLE_Y      8
#define SCREEN_TITLE_HEIGHT 64 // it goes up as much as a page moves, until it is out
#define STAGE_NAME_X        0x18
#define STAGE_NAME_Y        0x30
#define STAGE_PICTURE_X     4
#define STAGE_PICTURE_Y     0x1C
#define STAGE_ACT_X         0xBA
#define STAGE_ACT_Y         0x30
#define BEST_TITLE_X        0x68
#define BEST_TITLE_Y        0x60
#define CHARACTER_ICON_X    0x80
#define CHARACTER_ICON_Y    0x8A
#define DATE_TITLE_X        0x18
#define DATE_TITLE_Y        0xAF
#define TIMES_TITLE_X       0x18
#define TIMES_TITLE_Y       8
#define TAB_Y               0x88
#define TAB_SONIC_X         0x50
#define TAB_BLAZE_X         0xA0
#define TAB_WIDTH           0x50
#define TAB_HEIGHT          0x18

#define ARROW_LEFT_X      0
#define ARROW_RIGHT_X     0xE8
#define ARROW_Y           0x54
#define ARROW_SIZE        0x18
#define ARROW_SPRITE_LEFT_X  0x10
#define ARROW_SPRITE_RIGHT_X 0xF0
#define ARROW_SPRITE_Y       0x60
#define LEADERBOARD_BUTTON_X      0x40
#define LEADERBOARD_BUTTON_Y      0xA8
#define LEADERBOARD_BUTTON_WIDTH  0xBA
#define LEADERBOARD_BUTTON_HEIGHT 0x14

// A page moves slowly at first
#define SLIDE_START_TIME     4 // frames
#define SLIDE_TIME           20
#define SLIDE_START_DISTANCE FLOAT_TO_FX32(0.2)
#define SLIDE_START_CURVE    FLOAT_TO_FX32(0.5)
#define SLIDE_CURVE          FLOAT_TO_FX32(1.5)

// The dialog that asks whether to open the leaderboard
#define DIALOG_PALETTE_ROW 8
#define DIALOG_MESSAGE     9
#define DIALOG_FRAME       2

#define PRIORITY_MAIN (TASK_PRIORITY_UPDATE_LIST_START + 0x3000)

// --------------------
// ENUMS
// --------------------

enum TimeAttackRecordsMenuAnim_
{
    ANI_CHARACTER_SONIC = 1,
    ANI_CHARACTER_BLAZE,
    ANI_STAGE_NAME_1,
    ANI_STAGE_NAME = ANI_STAGE_NAME_1 + 1, // any of them, for its size

    ANI_TIMES_TITLE_SONIC = 31,
    ANI_TIMES_TITLE_BLAZE,
    ANI_ARROW = 37,
};

enum TimeAttackRecordsMenuTextAnim_
{
    TEXT_ANI_DATE_TITLE = 15,
    TEXT_ANI_SCREEN_TITLE,
    TEXT_ANI_BEST_TITLE,
    TEXT_ANI_TAB_SONIC,
    TEXT_ANI_TAB_SONIC_CHOSEN,
    TEXT_ANI_TAB_BLAZE,
    TEXT_ANI_TAB_BLAZE_CHOSEN,
    TEXT_ANI_LEADERBOARD_BUTTON,
    TEXT_ANI_LEADERBOARD_BUTTON_HELD,
};

// Animations of the menu to choose the stage
enum TimeAttackRecordsMenuStageAnim_
{
    STAGE_ANI_ZONE_PICTURE_2 = 21,
    STAGE_ANI_ACT_1          = 30,
};

// Animations of ARCHIVE_FILE_PALETTES. The first ten are of the stage's zone
enum TimeAttackRecordsMenuPaletteAnim_
{
    PALETTE_ANI_CHARACTER = 10, // + the character, or CHARACTER_COUNT if there is no record
    PALETTE_ANI_TIMES     = 13, // + the character
};

enum TimeAttackRecordsMenuSpriteFile_
{
    SPRITE_FILE_COMMON,
    SPRITE_FILE_TEXT,
    SPRITE_FILE_STAGES,

    SPRITE_FILE_COUNT,
};

// The ones with two have one for each page
enum TimeAttackRecordsMenuSprite_
{
    SPRITE_STAGE_PICTURE,
    SPRITE_STAGE_NAME = SPRITE_STAGE_PICTURE + PAGE_COUNT,
    SPRITE_SCREEN_TITLE = SPRITE_STAGE_NAME + PAGE_COUNT,
    SPRITE_STAGE_ACT,
    SPRITE_DATE_TITLE = SPRITE_STAGE_ACT + PAGE_COUNT,
    SPRITE_BEST_TITLE,
    SPRITE_CHARACTER, // from here one for each character
    SPRITE_TIMES_TITLE = SPRITE_CHARACTER + CHARACTER_COUNT, // from here in the engine B
    SPRITE_TAB_SONIC = SPRITE_TIMES_TITLE + CHARACTER_COUNT,
    SPRITE_TAB_BLAZE,
    SPRITE_ARROW,
    SPRITE_LEADERBOARD_BUTTON,

    SPRITE_COUNT,
};

// The pictures of ARCHIVE_FILE_DIGITS_TIME and ARCHIVE_FILE_DIGITS_DATE after the ten digits
enum TimeAttackRecordsMenuDigit_
{
    TIME_DIGIT_MINUTES = 10, // the mark after the minutes
    TIME_DIGIT_SECONDS,
    TIME_DIGIT_NONE,

    DATE_DIGIT_NONE = 10,
    DATE_DIGIT_SLASH,
    DATE_DIGIT_COLON,
    DATE_DIGIT_SPACE_ = 0xFF, // nothing is drawn
};

// --------------------
// STRUCTS
// --------------------

typedef struct TimeAttackRecordsMenuSpriteConfig_
{
    u8 file;
    u8 anim;
    u8 paletteRow;
} TimeAttackRecordsMenuSpriteConfig;

typedef struct TimeAttackRecordsMenu_ TimeAttackRecordsMenu;

typedef void (*TimeAttackRecordsMenuState)(TimeAttackRecordsMenu *work);

struct TimeAttackRecordsMenu_
{
    TimeAttackRecordsMenuAssets *assets;
    u32 timer;
    u16 stageCount;
    u16 stages[STAGE_COUNT]; // the numbers in the save data of the ones cleared
    u16 page;                // the one shown
    u16 pageStages[PAGE_COUNT]; // places in 'stages', or NO_STAGE
    u16 character;              // whose times are shown
    BOOL forward;               // the page shown came from the right
    AnimatorSprite sprites[SPRITE_COUNT];
    PaletteAnimator aniPalette;
    struct
    {
        BOOL enabled;
        TouchArea left;
        TouchArea right;
    } arrows;
    struct
    {
        BOOL enabled;
        TouchArea touchArea;
    } leaderboardButton;
    TouchField touchField;
    FontFile *font;
    TileCanvas canvasName[PAGE_COUNT];
    TileCanvas canvasBest[PAGE_COUNT];
    TileCanvas canvasDate[PAGE_COUNT];
    TileCanvas canvasTimes[PAGE_COUNT][TIME_COUNT];
    void *pixelsName[PAGE_COUNT];
    void *pixelsBest[PAGE_COUNT];
    void *pixelsDate[PAGE_COUNT];
    void *pixelsTimes[PAGE_COUNT][TIME_COUNT];
    GXScrFmtText *mappingsEmpty;
    GXScrFmtText *mappingsStage[PAGE_COUNT]; // the same, each with palettes of its own
    GXScrFmtText *mappingsTimes[PAGE_COUNT];
    TimeAttackRecordsMenuState state; // the menu ends when there is none
};

// --------------------
// VARIABLES
// --------------------

static const TimeAttackRecordsMenuSpriteConfig TimeAttackRecordsMenu__spriteConfigs[SPRITE_COUNT] = {
    [SPRITE_STAGE_PICTURE]      = { SPRITE_FILE_STAGES, STAGE_ANI_ZONE_PICTURE_2, PALETTE_ROW_0 },
    [SPRITE_STAGE_PICTURE + 1]  = { SPRITE_FILE_STAGES, STAGE_ANI_ZONE_PICTURE_2, PALETTE_ROW_1 },
    [SPRITE_STAGE_NAME]         = { SPRITE_FILE_COMMON, ANI_STAGE_NAME, PALETTE_ROW_2 },
    [SPRITE_STAGE_NAME + 1]     = { SPRITE_FILE_COMMON, ANI_STAGE_NAME, PALETTE_ROW_2 },
    [SPRITE_SCREEN_TITLE]       = { SPRITE_FILE_TEXT, TEXT_ANI_SCREEN_TITLE, PALETTE_ROW_3 },
    [SPRITE_STAGE_ACT]          = { SPRITE_FILE_STAGES, STAGE_ANI_ACT_1, PALETTE_ROW_4 },
    [SPRITE_STAGE_ACT + 1]      = { SPRITE_FILE_STAGES, STAGE_ANI_ACT_1, PALETTE_ROW_4 },
    [SPRITE_DATE_TITLE]         = { SPRITE_FILE_TEXT, TEXT_ANI_DATE_TITLE, PALETTE_ROW_5 },
    [SPRITE_BEST_TITLE]         = { SPRITE_FILE_TEXT, TEXT_ANI_BEST_TITLE, PALETTE_ROW_6 },
    [SPRITE_CHARACTER]          = { SPRITE_FILE_COMMON, ANI_CHARACTER_SONIC, PALETTE_ROW_7 },
    [SPRITE_CHARACTER + 1]      = { SPRITE_FILE_COMMON, ANI_CHARACTER_BLAZE, PALETTE_ROW_8 },
    [SPRITE_TIMES_TITLE]        = { SPRITE_FILE_COMMON, ANI_TIMES_TITLE_SONIC, PALETTE_ROW_0 },
    [SPRITE_TIMES_TITLE + 1]    = { SPRITE_FILE_COMMON, ANI_TIMES_TITLE_BLAZE, PALETTE_ROW_1 },
    [SPRITE_TAB_SONIC]          = { SPRITE_FILE_TEXT, TEXT_ANI_TAB_SONIC, PALETTE_ROW_2 },
    [SPRITE_TAB_BLAZE]          = { SPRITE_FILE_TEXT, TEXT_ANI_TAB_BLAZE, PALETTE_ROW_3 },
    [SPRITE_ARROW]              = { SPRITE_FILE_COMMON, ANI_ARROW, PALETTE_ROW_4 },
    [SPRITE_LEADERBOARD_BUTTON] = { SPRITE_FILE_TEXT, TEXT_ANI_LEADERBOARD_BUTTON, PALETTE_ROW_5 },
};

// The three acts of each of the seven zones, the final boss, Deep Core, the sixteen hidden islands, the four of the
// battles and the three races
const u8 TimeAttackRecordsMenu__stagePaletteAnims[STAGE_COUNT] = {
    0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 5, 6, 6, 6, 8, 9, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
};

const u8 TimeAttackRecordsMenu__stageNameAnims[STAGE_COUNT] = {
    3,  3,  3,  4,  4,  4,  5,  5,  5,  6,  6,  6,  7,  7,  7,  8,  8,  8,  9,  9,  9,  10, 11,
    12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 27, 27, 27, 27, 28, 29, 30,
};

const u8 TimeAttackRecordsMenu__stagePictureAnims[STAGE_COUNT] = {
    20, 20, 20, 21, 21, 21, 22, 22, 22, 23, 23, 23, 24, 24, 24, 25, 25, 25, 26, 26, 26, 27, 47,
    55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 70, 70, 70, 70, 71, 72, 73,
};

const u8 TimeAttackRecordsMenu__stageActAnims[STAGE_COUNT] = {
    30, 33, 36, 30, 33, 36, 30, 33, 36, 30, 33, 36, 30, 33, 36, 30, 33, 36, 30, 33, 36, 36, 36,
    51, 51, 51, 51, 51, 51, 51, 51, 51, 51, 51, 51, 51, 51, 51, 51, 51, 51, 51, 51, 51, 51, 51,
};

static const char aNarcDmMenuTaRa[] = "narc/dm_menu_ta_rank_lz7.narc";
static const char aBbDmasBb_0[]     = "bb/dmas.bb";

// --------------------
// FUNCTION DECLS
// --------------------

static void TimeAttackRecordsMenu__Init(TimeAttackRecordsMenu *work);
static void TimeAttackRecordsMenu__SetupDisplay(void);
static void TimeAttackRecordsMenu__InitSprites(TimeAttackRecordsMenu *work);
static void TimeAttackRecordsMenu__InitBackgrounds(TimeAttackRecordsMenu *work);
static void TimeAttackRecordsMenu__InitCanvases(TimeAttackRecordsMenu *work);
static void TimeAttackRecordsMenu__Release(TimeAttackRecordsMenu *work);
static void TimeAttackRecordsMenu__ReleaseDisplay(TimeAttackRecordsMenu *work);
static void TimeAttackRecordsMenu__ReleaseSprites(TimeAttackRecordsMenu *work);
static void TimeAttackRecordsMenu__ReleaseBackgrounds(TimeAttackRecordsMenu *work);
static void TimeAttackRecordsMenu__ReleaseCanvases(TimeAttackRecordsMenu *work);
static void TimeAttackRecordsMenu__Main(void);
static void TimeAttackRecordsMenu__Destructor(Task *task);
static void TimeAttackRecordsMenu__State_Open(TimeAttackRecordsMenu *work);
static void TimeAttackRecordsMenu__State_Idle(TimeAttackRecordsMenu *work);
static void TimeAttackRecordsMenu__State_ConfirmLeaderboard(TimeAttackRecordsMenu *work);
static void TimeAttackRecordsMenu__State_Slide(TimeAttackRecordsMenu *work);
static void TimeAttackRecordsMenu__PrepareNextPage(TimeAttackRecordsMenu *work, u16 place);
static void TimeAttackRecordsMenu__TurnPage(TimeAttackRecordsMenu *work, BOOL forward);
static void TimeAttackRecordsMenu__DrawPages(TimeAttackRecordsMenu *work, fx16 progress);
static void TimeAttackRecordsMenu__DrawSprite(AnimatorSprite *animator, s16 x, s16 y, s32 pageX);
static void TimeAttackRecordsMenu__DrawSpriteOnPages(AnimatorSprite *animator, AnimatorSprite *animator2, s32 x, s32 y, s32 pageX1, s32 pageX2);
static void TimeAttackRecordsMenu__DrawStageSprites(TimeAttackRecordsMenu *work, AnimatorSprite *animator1, AnimatorSprite *animator2, const u8 *anims, s16 x, s16 y, s32 pageX1, s32 pageX2);
static void TimeAttackRecordsMenu__DrawName(TimeAttackRecordsMenu *work, const char16 *name, u16 length, u16 page);
static void TimeAttackRecordsMenu__ClearName(TimeAttackRecordsMenu *work, u16 page);
static void TimeAttackRecordsMenu__DrawBestTime(TimeAttackRecordsMenu *work, u32 time, u16 page);
static void TimeAttackRecordsMenu__ClearBestTime(TimeAttackRecordsMenu *work, u16 page);
static void TimeAttackRecordsMenu__DrawDate(TimeAttackRecordsMenu *work, s64 seconds, u16 page);
static void TimeAttackRecordsMenu__DrawDateCharacter(const void *digits, u16 digit, void *pixels, u16 x);
static void TimeAttackRecordsMenu__ClearDate(TimeAttackRecordsMenu *work, u16 page);
static void TimeAttackRecordsMenu__DrawTimes(TimeAttackRecordsMenu *work, const u16 *times, u16 page);
static void TimeAttackRecordsMenu__ClearTimes(TimeAttackRecordsMenu *work, u16 page);
static void TimeAttackRecordsMenu__DrawStageBackground(TimeAttackRecordsMenu *work, u16 page, u16 stage, u16 character);
static void TimeAttackRecordsMenu__DrawTimesBackground(TimeAttackRecordsMenu *work, u16 page, u16 character);
static void TimeAttackRecordsMenu__SetTimesPalette(TimeAttackRecordsMenu *work, u16 page, u16 character);
static void TimeAttackRecordsMenu__EnableArrows(TimeAttackRecordsMenu *work, BOOL enabled);
static BOOL TimeAttackRecordsMenu__IsLeftArrowTouched(TimeAttackRecordsMenu *work);
static BOOL TimeAttackRecordsMenu__IsRightArrowTouched(TimeAttackRecordsMenu *work);
static void TimeAttackRecordsMenu__DrawArrows(TimeAttackRecordsMenu *work);
static void TimeAttackRecordsMenu__EnableLeaderboardButton(TimeAttackRecordsMenu *work, BOOL enabled);
static BOOL TimeAttackRecordsMenu__IsLeaderboardButtonChosen(TimeAttackRecordsMenu *work);
static void TimeAttackRecordsMenu__DrawLeaderboardButton(TimeAttackRecordsMenu *work);
static BOOL TimeAttackRecordsMenu__IsSonicTabTouched(void);
static BOOL TimeAttackRecordsMenu__IsBlazeTabTouched(void);
static void TimeAttackRecordsMenu__EnableBackButton(BOOL enabled);
static BOOL TimeAttackRecordsMenu__IsBackButtonChosen(void);
static void TimeAttackRecordsMenu__TouchCallback_BackButton(void *context);
static void TimeAttackRecordsMenu__InitStages(TimeAttackRecordsMenu *work);
static u16 TimeAttackRecordsMenu__GetLastUsedCharacter(u16 stage);
static const char16 *TimeAttackRecordsMenu__GetName(u16 stage, u16 *length);
static u32 TimeAttackRecordsMenu__GetBestTime(u16 stage);
static s64 TimeAttackRecordsMenu__GetBestTimeDate(u16 stage);
static u16 TimeAttackRecordsMenu__GetTime(u16 stage, u16 place, u16 character);
static BOOL TimeAttackRecordsMenu__IsBlazeUnlocked(void);
static BOOL TimeAttackRecordsMenu__HasLeaderboard(u16 stage);
static u16 TimeAttackRecordsMenu__GetLeaderboardID(u16 stage);

// --------------------
// INLINE FUNCTIONS
// --------------------

#ifdef NON_MATCHING

RUSH_INLINE void SetRecordsMenuState(TimeAttackRecordsMenu *work, TimeAttackRecordsMenuState state)
{
    work->timer = 0;
    work->state = state;
}

RUSH_INLINE void DisableRecordsMenuButtons(TimeAttackRecordsMenu *work)
{
    TimeAttackRecordsMenu__EnableBackButton(FALSE);
    TimeAttackRecordsMenu__EnableArrows(work, FALSE);
    TimeAttackRecordsMenu__EnableLeaderboardButton(work, FALSE);
}

// The palettes of the second page's background follow the ones of the first.
RUSH_INLINE size_t GetPagePalette(u32 page)
{
    return page == 0 ? 0 : PALETTE_SIZE;
}

RUSH_INLINE u16 GetPageMappingsX(u32 page)
{
    return page == 0 ? 0 : PAGE_TILES;
}

RUSH_INLINE void InitTouchRect(TouchArea *area, TouchField *field, s16 x, s16 y, s16 width, s16 height)
{
    TouchRectUnknown rect;
    rect.box.left   = x;
    rect.box.top    = y;
    rect.box.right  = rect.box.left + width;
    rect.box.bottom = rect.box.top + height;

    TouchField__InitAreaShape(area, NULL, TouchField__PointInRect, &rect, NULL, NULL);
    TouchField__AddArea(field, area, TOUCHAREA_PRIORITY_FIRST);
    area->responseFlags |= TOUCHAREA_RESPONSE_DISABLED;
}

RUSH_INLINE BOOL IsTabTouched(u32 x)
{
    BOOL touched;
    if (IsTouchInputEnabled() && TouchInput__IsTouchPush(&touchInput))
        touched = TRUE;
    else
        touched = FALSE;

    if (!touched)
        return FALSE;

    u32 touchY = touchInput.push.y;
    return touchInput.push.x - x < TAB_WIDTH && touchY - TAB_Y < TAB_HEIGHT;
}

// Shows the times of the other character.
RUSH_INLINE void ChangeCharacter(TimeAttackRecordsMenu *work, u16 stage, u16 character)
{
    u16 times[TIME_COUNT];

    work->character = character;
    TimeAttackRecordsMenu__SetTimesPalette(work, work->page, work->character);

    for (s32 i = 0; i < TIME_COUNT; i++)
    {
        times[i] = TimeAttackRecordsMenu__GetTime(stage, i, work->character);
    }
    TimeAttackRecordsMenu__DrawTimes(work, times, work->page);

    PlaySysSfx(SND_SYS_SEQARC_ARC_VILLAGE_SEQ_SE_CURSOL);
}

#endif

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__LoadAssets(TimeAttackRecordsMenuAssets *assets)
{
#ifdef NON_MATCHING
    assets->task        = NULL;
    assets->leaderboard = TIMEATTACKRECORDSMENU_NO_LEADERBOARD;
    assets->archive     = ArchiveFileUnknown__LoadFile(aNarcDmMenuTaRa, NULL);
    assets->sprStages   = ReadFileFromBundle(aBbDmasBb_0, DMAS_FILE_SPRITES, NULL);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r1, #0
	ldr r0, =0x0000FFFF
	str r1, [r4]
	strh r0, [r4, #4]
	ldr r0, =aNarcDmMenuTaRa
	bl ArchiveFileUnknown__LoadFile
	str r0, [r4, #8]
	mov r1, #0
	ldr r0, =aBbDmasBb_0
	mov r2, r1
	bl ReadFileFromBundle
	str r0, [r4, #0xc]
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__ReleaseAssets(TimeAttackRecordsMenuAssets *assets)
{
#ifdef NON_MATCHING
    if (assets->sprStages != NULL)
    {
        HeapFree(HEAP_USER, assets->sprStages);
        assets->sprStages = NULL;
    }

    if (assets->archive != NULL)
    {
        HeapFree(HEAP_USER, assets->archive);
        assets->archive = NULL;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0xc]
	cmp r0, #0
	beq _021789C2
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0xc]
_021789C2:
	ldr r0, [r4, #8]
	cmp r0, #0
	beq _021789D0
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #8]
_021789D0:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__Create(TimeAttackRecordsMenuAssets *assets)
{
#ifdef NON_MATCHING
    assets->leaderboard = TIMEATTACKRECORDSMENU_NO_LEADERBOARD;
    assets->task = TaskCreate(TimeAttackRecordsMenu__Main, TimeAttackRecordsMenu__Destructor, TASK_FLAG_NONE, 0, PRIORITY_MAIN, TASK_GROUP(0), TimeAttackRecordsMenu);

    TimeAttackRecordsMenu *work = TaskGetWork(assets->task, TimeAttackRecordsMenu);
    work->assets                = assets;
    TimeAttackRecordsMenu__Init(work);
    SetRecordsMenuState(work, TimeAttackRecordsMenu__State_Open);
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0xc
	mov r5, r0
	ldr r0, =0x0000FFFF
	mov r2, #0
	strh r0, [r5, #4]
	mov r0, #3
	lsl r0, r0, #0xc
	str r0, [sp]
	ldr r0, =0x00000B5C
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =TimeAttackRecordsMenu__Main
	ldr r1, =TimeAttackRecordsMenu__Destructor
	mov r3, r2
	bl TaskCreate_
	str r0, [r5]
	bl GetTaskWork_
	mov r4, r0
	str r5, [r4]
	bl TimeAttackRecordsMenu__Init
	mov r0, #0
	str r0, [r4, #4]
	ldr r1, =TimeAttackRecordsMenu__State_Open
	ldr r0, =0x00000B58
	str r1, [r4, r0]
	add sp, #0xc
	pop {r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC BOOL TimeAttackRecordsMenu__IsFinished(TimeAttackRecordsMenuAssets *assets)
{
#ifdef NON_MATCHING
    return assets->task == NULL;
#else
    // clang-format off
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02178A36
	mov r0, #1
	bx lr
_02178A36:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The leaderboard the player asked for, once the menu ends.
NONMATCH_FUNC u16 TimeAttackRecordsMenu__GetLeaderboard(TimeAttackRecordsMenuAssets *assets)
{
#ifdef NON_MATCHING
    return assets->leaderboard;
#else
    // clang-format off
	ldrh r0, [r0, #4]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__Init(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    TimeAttackRecordsMenu__InitStages(work);
    work->page          = 0;
    work->pageStages[0] = NO_STAGE;
    work->pageStages[1] = NO_STAGE;
    work->character     = CHARACTER_SONIC;

    TimeAttackRecordsMenu__SetupDisplay();
    TimeAttackRecordsMenu__InitSprites(work);
    TimeAttackRecordsMenu__InitBackgrounds(work);
    TimeAttackRecordsMenu__InitCanvases(work);
    TimeAttackRecordsMenu__PrepareNextPage(work, 0);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl TimeAttackRecordsMenu__InitStages
	mov r0, r4
	mov r2, #0
	add r0, #0x66
	strh r2, [r0]
	mov r0, r4
	ldr r1, =0x0000FFFF
	add r0, #0x68
	strh r1, [r0]
	mov r0, r4
	add r0, #0x6a
	strh r1, [r0]
	mov r0, r4
	add r0, #0x6c
	strh r2, [r0]
	mov r0, r4
	bl TimeAttackRecordsMenu__SetupDisplay
	mov r0, r4
	bl TimeAttackRecordsMenu__InitSprites
	mov r0, r4
	bl TimeAttackRecordsMenu__InitBackgrounds
	mov r0, r4
	bl TimeAttackRecordsMenu__InitCanvases
	mov r0, r4
	mov r1, #0
	bl TimeAttackRecordsMenu__PrepareNextPage
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The backgrounds 1, with the text, and 2, with the frames, are of two pages in both engines.
NONMATCH_FUNC void TimeAttackRecordsMenu__SetupDisplay(void)
{
#ifdef NON_MATCHING
    GX_SetVisiblePlane(GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
    GXS_SetVisiblePlane(GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);

    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x5000, GX_BG_CHARBASE_0x0c000, GX_BG_EXTPLTT_01);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x4000, GX_BG_CHARBASE_0x08000);
    MI_CpuClearFast(VRAM_BG + 0x4000, 2 * sizeof(GXScrText32x32));
    MI_CpuClearFast(VRAM_BG + 0x5000, 2 * sizeof(GXScrText32x32));
    MI_CpuClearFast(VRAM_BG + 0x8000, TILE_BYTES);
    MI_CpuClearFast(VRAM_BG + 0xC000, TILE_BYTES);
    MI_CpuClear16(renderCoreGFXControlA.bgPosition, BACKGROUND_3 * sizeof(renderCoreGFXControlA.bgPosition[0]));
    G2_SetBG0Priority(0);
    G2_SetBG1Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(3);

    GXS_SetGraphicsMode(GX_BGMODE_0);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x5000, GX_BG_CHARBASE_0x0c000, GX_BG_EXTPLTT_01);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x4000, GX_BG_CHARBASE_0x08000);
    MI_CpuClearFast(VRAM_DB_BG + 0x4000, 2 * sizeof(GXScrText32x32));
    MI_CpuClearFast(VRAM_DB_BG + 0x5000, 2 * sizeof(GXScrText32x32));
    MI_CpuClearFast(VRAM_DB_BG + 0x8000, TILE_BYTES);
    MI_CpuClearFast(VRAM_DB_BG + 0xC000, TILE_BYTES);
    MI_CpuClear16(renderCoreGFXControlB.bgPosition, BACKGROUND_3 * sizeof(renderCoreGFXControlB.bgPosition[0]));
    G2S_SetBG0Priority(0);
    G2S_SetBG1Priority(1);
    G2S_SetBG2Priority(2);
    G2S_SetBG3Priority(3);
#else
    // clang-format off
	push {r3, lr}
	mov r2, #1
	lsl r2, r2, #0x1a
	ldr r1, [r2, #0]
	ldr r0, =0xFFFFE0FF
	mov r3, r1
	mov r1, #6
	and r3, r0
	lsl r1, r1, #0xa
	orr r3, r1
	str r3, [r2]
	ldr r3, =0x04001000
	ldr r2, [r3, #0]
	and r0, r2
	orr r0, r1
	mov r1, #0
	str r0, [r3]
	mov r0, #1
	mov r2, r1
	bl GX_SetGraphicsMode
	ldr r2, =0x0400000A
	mov r1, #0x43
	ldrh r0, [r2, #0]
	mov r3, r0
	ldr r0, =0x00004A0C
	and r3, r1
	orr r0, r3
	strh r0, [r2]
	ldrh r0, [r2, #2]
	and r1, r0
	ldr r0, =0x00004808
	orr r0, r1
	strh r0, [r2, #2]
	ldr r1, =0x06004000
	mov r0, #0
	lsr r2, r2, #0xe
	bl MIi_CpuClearFast
	mov r2, #1
	ldr r1, =0x06005000
	mov r0, #0
	lsl r2, r2, #0xc
	bl MIi_CpuClearFast
	ldr r1, =0x06008000
	mov r0, #0
	mov r2, #0x20
	bl MIi_CpuClearFast
	ldr r1, =0x0600C000
	mov r0, #0
	mov r2, #0x20
	bl MIi_CpuClearFast
	ldr r1, =renderCoreGFXControlA
	mov r0, #0
	mov r2, #0xc
	bl MIi_CpuClear16
	ldr r0, =0x04000008
	mov r2, #3
	ldrh r1, [r0, #0]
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
	orr r1, r3
	strh r1, [r0, #6]
	mov r0, #0
	bl GXS_SetGraphicsMode
	ldr r2, =0x0400100A
	mov r0, #0x43
	ldrh r1, [r2, #0]
	mov r3, r1
	ldr r1, =0x00004A0C
	and r3, r0
	orr r1, r3
	strh r1, [r2]
	ldrh r1, [r2, #2]
	and r1, r0
	ldr r0, =0x00004808
	orr r0, r1
	strh r0, [r2, #2]
	ldr r1, =0x06204000
	mov r0, #0
	lsr r2, r2, #0xe
	bl MIi_CpuClearFast
	mov r2, #1
	ldr r1, =0x06205000
	mov r0, #0
	lsl r2, r2, #0xc
	bl MIi_CpuClearFast
	ldr r1, =0x06208000
	mov r0, #0
	mov r2, #0x20
	bl MIi_CpuClearFast
	ldr r1, =0x0620C000
	mov r0, #0
	mov r2, #0x20
	bl MIi_CpuClearFast
	ldr r1, =renderCoreGFXControlB
	mov r0, #0
	mov r2, #0xc
	bl MIi_CpuClear16
	ldr r0, =0x04001008
	mov r2, #3
	ldrh r1, [r0, #0]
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
	orr r1, r3
	strh r1, [r0, #6]
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__InitSprites(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    void *files[SPRITE_FILE_COUNT];
    files[SPRITE_FILE_COMMON] = FileUnknown__GetAOUFile(work->assets->archive, ARCHIVE_FILE_SPRITES);
    OSLanguage language       = GetGameLanguage();
    files[SPRITE_FILE_TEXT]   = FileUnknown__GetAOUFile(work->assets->archive, ARCHIVE_FILE_SPRITES_TEXT + language);
    files[SPRITE_FILE_STAGES] = work->assets->sprStages;

    for (s32 i = 0; i < SPRITE_COUNT; i++)
    {
        const TimeAttackRecordsMenuSpriteConfig *config = &TimeAttackRecordsMenu__spriteConfigs[i];

        BOOL useEngineB;
        VRAMPaletteKey vramPalette;
        if (i < SPRITE_TIMES_TITLE)
        {
            useEngineB  = FALSE;
            vramPalette = VRAM_OBJ_PLTT;
        }
        else
        {
            useEngineB  = TRUE;
            vramPalette = VRAM_DB_OBJ_PLTT;
        }

        VRAMPixelKey vramPixels = VRAMSystem__AllocSpriteVram(useEngineB, Sprite__GetSpriteSize3FromAnim(files[config->file], config->anim));
        AnimatorSprite__Init(&work->sprites[i], files[config->file], config->anim, ANIMATOR_FLAG_NONE, useEngineB, PIXEL_MODE_SPRITE, vramPixels, PALETTE_MODE_SPRITE, vramPalette,
                             SPRITE_PRIORITY_2, SPRITE_ORDER_0);
        work->sprites[i].cParam.palette = config->paletteRow;
    }

    work->arrows.enabled            = FALSE;
    work->leaderboardButton.enabled = FALSE;

    TouchField__Init(&work->touchField);
    work->touchField.mode = TOUCHFIELD_MODE_0;
    InitTouchRect(&work->arrows.left, &work->touchField, ARROW_LEFT_X, ARROW_Y, ARROW_SIZE, ARROW_SIZE);
    InitTouchRect(&work->arrows.right, &work->touchField, ARROW_RIGHT_X, ARROW_Y, ARROW_SIZE, ARROW_SIZE);
    InitTouchRect(&work->leaderboardButton.touchArea, &work->touchField, LEADERBOARD_BUTTON_X, LEADERBOARD_BUTTON_Y, LEADERBOARD_BUTTON_WIDTH, LEADERBOARD_BUTTON_HEIGHT);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x40
	str r0, [sp, #0x1c]
	ldr r0, [r0, #0]
	mov r1, #0
	ldr r0, [r0, #8]
	bl FileUnknown__GetAOUFile
	str r0, [sp, #0x34]
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _02178C30
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02178C1C:
	.hword _02178C28 - _02178C1C - 2
	.hword _02178C28 - _02178C1C - 2
	.hword _02178C28 - _02178C1C - 2
	.hword _02178C28 - _02178C1C - 2
	.hword _02178C28 - _02178C1C - 2
	.hword _02178C28 - _02178C1C - 2
_02178C28:
	bl RenderCore_GetLanguagePtr
	ldrb r1, [r0, #0]
	b _02178C32
_02178C30:
	mov r1, #1
_02178C32:
	ldr r0, [sp, #0x1c]
	add r1, r1, #1
	ldr r0, [r0, #0]
	lsl r1, r1, #0x10
	ldr r0, [r0, #8]
	lsr r1, r1, #0x10
	bl FileUnknown__GetAOUFile
	str r0, [sp, #0x38]
	ldr r0, [sp, #0x1c]
	ldr r4, [sp, #0x1c]
	ldr r0, [r0, #0]
	ldr r5, =TimeAttackRecordsMenu__spriteConfigs
	ldr r0, [r0, #0xc]
	mov r7, #0
	str r0, [sp, #0x3c]
	add r4, #0x74
_02178C54:
	cmp r7, #0xb
	bge _02178C60
	ldr r0, =0x05000200
	mov r6, #0
	str r0, [sp, #0x20]
	b _02178C66
_02178C60:
	ldr r0, =0x05000600
	mov r6, #1
	str r0, [sp, #0x20]
_02178C66:
	ldrb r0, [r5, #0]
	lsl r1, r0, #2
	add r0, sp, #0x34
	ldr r0, [r0, r1]
	ldrb r1, [r5, #1]
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	mov r0, r6
	bl VRAMSystem__AllocSpriteVram
	str r6, [sp]
	mov r1, #0
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x20]
	mov r3, #0
	str r0, [sp, #0x10]
	mov r0, #2
	str r0, [sp, #0x14]
	mov r0, r1
	str r0, [sp, #0x18]
	ldrb r1, [r5, #0]
	mov r0, r4
	lsl r2, r1, #2
	add r1, sp, #0x34
	ldr r1, [r1, r2]
	ldrb r2, [r5, #1]
	bl AnimatorSprite__Init
	mov r0, r4
	ldrb r1, [r5, #2]
	add r0, #0x50
	add r7, r7, #1
	strh r1, [r0]
	add r4, #0x64
	add r5, r5, #3
	cmp r7, #0x11
	blt _02178C54
	ldr r2, =0x00000738
	ldr r0, [sp, #0x1c]
	mov r3, #0
	mov r1, r2
	str r3, [r0, r2]
	add r1, #0x74
	add r2, #0xb0
	str r3, [r0, r1]
	add r0, r0, r2
	bl TouchField__Init
	ldr r2, =0x000007F4
	ldr r0, [sp, #0x1c]
	mov r1, #0
	str r1, [r0, r2]
	add r3, sp, #0x24
	strh r1, [r3]
	mov r0, #0x54
	strh r0, [r3, #2]
	ldrsh r0, [r3, r1]
	sub r2, #0xb8
	add r0, #0x18
	strh r0, [r3, #4]
	mov r0, #2
	ldrsh r0, [r3, r0]
	add r0, #0x18
	strh r0, [r3, #6]
	ldr r0, [sp, #0x1c]
	str r1, [sp]
	add r0, r0, r2
	ldr r2, =TouchField__PointInRect
	add r3, sp, #0x24
	str r1, [sp, #4]
	bl TouchField__InitAreaShape
	ldr r2, =0x000007E8
	ldr r0, [sp, #0x1c]
	ldr r1, [sp, #0x1c]
	add r0, r0, r2
	sub r2, #0xac
	add r1, r1, r2
	ldr r2, =0x0000FFFF
	bl TouchField__AddArea
	mov r2, #0x75
	ldr r0, [sp, #0x1c]
	lsl r2, r2, #4
	ldr r1, [r0, r2]
	mov r0, #0x40
	orr r1, r0
	ldr r0, [sp, #0x1c]
	add r3, sp, #0x24
	str r1, [r0, r2]
	mov r0, #0xe8
	strh r0, [r3]
	mov r0, #0x54
	mov r1, #0
	strh r0, [r3, #2]
	ldrsh r0, [r3, r1]
	add r2, #0x24
	add r0, #0x18
	strh r0, [r3, #4]
	mov r0, #2
	ldrsh r0, [r3, r0]
	add r0, #0x18
	strh r0, [r3, #6]
	ldr r0, [sp, #0x1c]
	str r1, [sp]
	add r0, r0, r2
	ldr r2, =TouchField__PointInRect
	add r3, sp, #0x24
	str r1, [sp, #4]
	bl TouchField__InitAreaShape
	ldr r2, =0x000007E8
	ldr r0, [sp, #0x1c]
	ldr r1, [sp, #0x1c]
	add r0, r0, r2
	sub r2, #0x74
	add r1, r1, r2
	ldr r2, =0x0000FFFF
	bl TouchField__AddArea
	ldr r2, =0x00000788
	ldr r0, [sp, #0x1c]
	mov r1, #0x40
	ldr r0, [r0, r2]
	mov r3, r0
	ldr r0, [sp, #0x1c]
	orr r3, r1
	str r3, [r0, r2]
	add r3, sp, #0x24
	strh r1, [r3]
	mov r0, #0xa8
	mov r1, #0
	strh r0, [r3, #2]
	ldrsh r0, [r3, r1]
	add r2, #0x28
	add r0, #0xba
	strh r0, [r3, #4]
	mov r0, #2
	ldrsh r0, [r3, r0]
	add r0, #0x14
	strh r0, [r3, #6]
	ldr r0, [sp, #0x1c]
	str r1, [sp]
	add r0, r0, r2
	ldr r2, =TouchField__PointInRect
	add r3, sp, #0x24
	str r1, [sp, #4]
	bl TouchField__InitAreaShape
	ldr r2, =0x000007E8
	ldr r0, [sp, #0x1c]
	ldr r1, [sp, #0x1c]
	add r0, r0, r2
	sub r2, #0x38
	add r1, r1, r2
	ldr r2, =0x0000FFFF
	bl TouchField__AddArea
	ldr r1, =0x000007C4
	ldr r0, [sp, #0x1c]
	ldr r2, [r0, r1]
	mov r0, #0x40
	orr r2, r0
	ldr r0, [sp, #0x1c]
	str r2, [r0, r1]
	add sp, #0x40
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads the frames of the pages. The mappings of the second page are the same with other palettes, so that each page
// has the colors of its stage.
NONMATCH_FUNC void TimeAttackRecordsMenu__InitBackgrounds(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    Background background;

    work->mappingsEmpty    = (GXScrFmtText *)HeapAllocHead(HEAP_USER, MAPPINGS_BUFFER_SIZE);
    work->mappingsStage[0] = (GXScrFmtText *)HeapAllocHead(HEAP_USER, MAPPINGS_BUFFER_SIZE);
    work->mappingsStage[1] = (GXScrFmtText *)HeapAllocHead(HEAP_USER, MAPPINGS_BUFFER_SIZE);
    work->mappingsTimes[0] = (GXScrFmtText *)HeapAllocHead(HEAP_USER, MAPPINGS_BUFFER_SIZE);
    work->mappingsTimes[1] = (GXScrFmtText *)HeapAllocHead(HEAP_USER, MAPPINGS_BUFFER_SIZE);

    MI_CpuClear32(work->mappingsEmpty, SCREEN_MAPPINGS_SIZE);

    void *file = FileUnknown__GetAOUFile(work->assets->archive, ARCHIVE_FILE_BACKGROUND_STAGE);
    InitBackground(&background, file, BACKGROUND_FLAG_DISABLE_MAPPINGS, FALSE, BACKGROUND_2, BG_DISPLAY_FULL_WIDTH, BG_DISPLAY_SINGLE_HEIGHT);
    DrawBackground(&background);
    RenderCore_CPUCopyCompressed(GetBackgroundMappings(file), work->mappingsStage[0]);
    MI_CpuCopyFast(work->mappingsStage[0], work->mappingsStage[1], SCREEN_MAPPINGS_SIZE);

    GXScrFmtText *mapping = work->mappingsStage[1];
    for (s32 i = 0; i < SCREEN_TILE_COUNT; i++, mapping++)
    {
        u32 palette = *mapping >> GX_SCRFMT_TEXT_COLORPLTT_SHIFT;
        if (palette == 1)
            *mapping = (*mapping & ~GX_SCRFMT_TEXT_COLORPLTT_MASK) | MAPPING_PALETTE(2);
        else if (palette == 3)
            *mapping = (*mapping & ~GX_SCRFMT_TEXT_COLORPLTT_MASK) | MAPPING_PALETTE(4);
    }

    file = FileUnknown__GetAOUFile(work->assets->archive, ARCHIVE_FILE_BACKGROUND_TIMES);
    InitBackground(&background, file, BACKGROUND_FLAG_DISABLE_MAPPINGS, TRUE, BACKGROUND_2, BG_DISPLAY_FULL_WIDTH, BG_DISPLAY_SINGLE_HEIGHT);
    DrawBackground(&background);
    RenderCore_CPUCopyCompressed(GetBackgroundMappings(file), work->mappingsTimes[0]);
    MI_CpuCopyFast(work->mappingsTimes[0], work->mappingsTimes[1], SCREEN_MAPPINGS_SIZE);

    mapping = work->mappingsTimes[1];
    for (s32 i = 0; i < SCREEN_TILE_COUNT; i++, mapping++)
    {
        if (*mapping >> GX_SCRFMT_TEXT_COLORPLTT_SHIFT == 1)
            *mapping = (*mapping & ~GX_SCRFMT_TEXT_COLORPLTT_MASK) | MAPPING_PALETTE(2);
    }

    DC_StoreRange(work->mappingsEmpty, SCREEN_MAPPINGS_SIZE);
    DC_StoreRange(work->mappingsStage[0], SCREEN_MAPPINGS_SIZE);
    DC_StoreRange(work->mappingsStage[1], SCREEN_MAPPINGS_SIZE);
    DC_StoreRange(work->mappingsTimes[0], SCREEN_MAPPINGS_SIZE);
    DC_StoreRange(work->mappingsTimes[1], SCREEN_MAPPINGS_SIZE);

    file = FileUnknown__GetAOUFile(work->assets->archive, ARCHIVE_FILE_PALETTES);
    InitPaletteAnimator(&work->aniPalette, file, 0, ANIMATORBPA_FLAG_NONE, PALETTE_MODE_SPRITE, VRAMKEY_TO_KEY(VRAM_BG_PLTT));
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x54
	mov r4, r0
	mov r0, #2
	lsl r0, r0, #0xa
	bl _AllocHeadHEAP_USER
	ldr r1, =0x00000B44
	str r0, [r4, r1]
	mov r0, #2
	lsl r0, r0, #0xa
	bl _AllocHeadHEAP_USER
	ldr r1, =0x00000B48
	str r0, [r4, r1]
	mov r0, #2
	lsl r0, r0, #0xa
	bl _AllocHeadHEAP_USER
	ldr r1, =0x00000B4C
	str r0, [r4, r1]
	mov r0, #2
	lsl r0, r0, #0xa
	bl _AllocHeadHEAP_USER
	mov r1, #0xb5
	lsl r1, r1, #4
	str r0, [r4, r1]
	mov r0, #2
	lsl r0, r0, #0xa
	bl _AllocHeadHEAP_USER
	ldr r1, =0x00000B54
	mov r2, #6
	str r0, [r4, r1]
	sub r1, #0x10
	ldr r1, [r4, r1]
	mov r0, #0
	lsl r2, r2, #8
	bl MIi_CpuClear32
	ldr r0, [r4, #0]
	mov r1, #8
	ldr r0, [r0, #8]
	bl FileUnknown__GetAOUFile
	mov r5, r0
	mov r0, #2
	str r0, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	mov r0, #0x18
	str r0, [sp, #8]
	add r0, sp, #0xc
	mov r1, r5
	mov r2, #4
	mov r3, #0
	bl InitBackground
	add r0, sp, #0xc
	bl DrawBackground
	mov r0, r5
	bl GetBackgroundMappings
	ldr r1, =0x00000B48
	ldr r1, [r4, r1]
	bl RenderCore_CPUCopyCompressed
	ldr r1, =0x00000B48
	mov r2, #6
	ldr r0, [r4, r1]
	add r1, r1, #4
	ldr r1, [r4, r1]
	lsl r2, r2, #8
	bl MIi_CpuCopyFast
	ldr r0, =0x00000B4C
	mov r7, #1
	lsl r7, r7, #0xe
	ldr r2, [r4, r0]
	ldr r5, =0xFFFF0FFF
	mov r1, #0
	lsr r6, r7, #1
_02178E8C:
	ldrh r0, [r2, #0]
	lsl r3, r0, #4
	lsr r3, r3, #0x10
	cmp r3, #1
	bne _02178E9E
	and r0, r5
	orr r0, r6
	strh r0, [r2]
	b _02178EAA
_02178E9E:
	cmp r3, #3
	bne _02178EAA
	ldr r3, =0xFFFF0FFF
	and r0, r3
	orr r0, r7
	strh r0, [r2]
_02178EAA:
	mov r0, #3
	add r1, r1, #1
	lsl r0, r0, #8
	add r2, r2, #2
	cmp r1, r0
	blt _02178E8C
	ldr r0, [r4, #0]
	mov r1, #7
	ldr r0, [r0, #8]
	bl FileUnknown__GetAOUFile
	mov r5, r0
	mov r0, #2
	str r0, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	mov r0, #0x18
	str r0, [sp, #8]
	add r0, sp, #0xc
	mov r1, r5
	mov r2, #4
	mov r3, #1
	bl InitBackground
	add r0, sp, #0xc
	bl DrawBackground
	mov r0, r5
	bl GetBackgroundMappings
	mov r1, #0xb5
	lsl r1, r1, #4
	ldr r1, [r4, r1]
	bl RenderCore_CPUCopyCompressed
	mov r1, #0xb5
	lsl r1, r1, #4
	ldr r0, [r4, r1]
	add r1, r1, #4
	mov r2, #6
	ldr r1, [r4, r1]
	lsl r2, r2, #8
	bl MIi_CpuCopyFast
	ldr r0, =0x00000B54
	mov r1, #2
	ldr r5, [r4, r0]
	mov r7, #3
	ldr r0, =0xFFFF0FFF
	mov r6, #0
	lsl r1, r1, #0xc
	lsl r7, r7, #8
_02178F12:
	ldrh r3, [r5, #0]
	asr r2, r3, #0xc
	cmp r2, #1
	bne _02178F22
	mov r2, r3
	and r2, r0
	orr r2, r1
	strh r2, [r5]
_02178F22:
	add r6, r6, #1
	add r5, r5, #2
	cmp r6, r7
	blt _02178F12
	ldr r0, =0x00000B44
	mov r1, #6
	ldr r0, [r4, r0]
	lsl r1, r1, #8
	bl DC_StoreRange
	ldr r0, =0x00000B48
	mov r1, #6
	ldr r0, [r4, r0]
	lsl r1, r1, #8
	bl DC_StoreRange
	ldr r0, =0x00000B4C
	mov r1, #6
	ldr r0, [r4, r0]
	lsl r1, r1, #8
	bl DC_StoreRange
	mov r0, #0xb5
	lsl r0, r0, #4
	mov r1, #6
	ldr r0, [r4, r0]
	lsl r1, r1, #8
	bl DC_StoreRange
	ldr r0, =0x00000B54
	mov r1, #6
	ldr r0, [r4, r0]
	lsl r1, r1, #8
	bl DC_StoreRange
	ldr r0, [r4, #0]
	mov r1, #0xd
	ldr r0, [r0, #8]
	bl FileUnknown__GetAOUFile
	mov r2, #0
	mov r1, r0
	mov r0, #5
	str r2, [sp]
	lsl r0, r0, #0x18
	str r0, [sp, #4]
	ldr r0, =0x00000718
	mov r3, r2
	add r0, r4, r0
	bl InitPaletteAnimator
	add sp, #0x54
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__InitCanvases(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    work->font = (FontFile *)FontWindow__GetFont(TimeAttackMenu__GetFontWindow());

    u32 vramPos = CANVAS_VRAM_START;
    for (s32 page = 0; page < PAGE_COUNT; page++)
    {
        TileCanvas *canvas = &work->canvasName[page];

        work->pixelsName[page] = HeapAllocHead(HEAP_USER, CANVAS_SIZE(NAME));
        TileCanvas__Init(canvas, FALSE, BACKGROUND_1, TILECANVAS_FLAG_NONE, NAME_X + page * PAGE_TILES, NAME_Y, NAME_WIDTH, NAME_HEIGHT, work->pixelsName[page],
                         TILECANVAS_COLORS_16, vramPos);
        TileCanvas__WriteMappings(canvas, CANVAS_PALETTE_FONT);
        TileCanvas__Clear(canvas);
        TileCanvas__UploadAll(canvas);
        vramPos += CANVAS_SIZE(NAME);
    }

    for (s32 page = 0; page < PAGE_COUNT; page++)
    {
        TileCanvas *canvas = &work->canvasBest[page];

        work->pixelsBest[page] = HeapAllocHead(HEAP_USER, CANVAS_SIZE(BEST));
        TileCanvas__Init(canvas, FALSE, BACKGROUND_1, TILECANVAS_FLAG_NONE, BEST_X + page * PAGE_TILES, BEST_Y, BEST_WIDTH, BEST_HEIGHT, work->pixelsBest[page],
                         TILECANVAS_COLORS_16, vramPos);
        TileCanvas__WriteMappings(canvas, CANVAS_PALETTE_DIGITS);
        TileCanvas__Clear(canvas);
        TileCanvas__UploadAll(canvas);
        vramPos += CANVAS_SIZE(BEST);
    }

    for (s32 page = 0; page < PAGE_COUNT; page++)
    {
        TileCanvas *canvas = &work->canvasDate[page];

        work->pixelsDate[page] = HeapAllocHead(HEAP_USER, CANVAS_SIZE(DATE));
        TileCanvas__Init(canvas, FALSE, BACKGROUND_1, TILECANVAS_FLAG_NONE, DATE_X + page * PAGE_TILES, DATE_Y, DATE_WIDTH, DATE_HEIGHT, work->pixelsDate[page],
                         TILECANVAS_COLORS_16, vramPos);
        TileCanvas__WriteMappings(canvas, CANVAS_PALETTE_DIGITS);
        TileCanvas__Clear(canvas);
        TileCanvas__UploadAll(canvas);
        vramPos += CANVAS_SIZE(DATE);
    }

    vramPos = CANVAS_VRAM_START;
    for (s32 page = 0; page < PAGE_COUNT; page++)
    {
        for (s32 i = 0; i < TIME_COUNT; i++)
        {
            TileCanvas *canvas = &work->canvasTimes[page][i];

            work->pixelsTimes[page][i] = HeapAllocHead(HEAP_USER, CANVAS_SIZE(TIMES));
            TileCanvas__Init(canvas, TRUE, BACKGROUND_1, TILECANVAS_FLAG_NONE, TIMES_X + page * PAGE_TILES, TIMES_Y + i * TIMES_HEIGHT, TIMES_WIDTH, TIMES_HEIGHT,
                             work->pixelsTimes[page][i], TILECANVAS_COLORS_16, vramPos);
            TileCanvas__WriteMappings(canvas, CANVAS_PALETTE_FONT);
            TileCanvas__Clear(canvas);
            TileCanvas__UploadAll(canvas);
            vramPos += CANVAS_SIZE(TIMES);
        }
    }

    void *file = FileUnknown__GetAOUFile(work->assets->archive, ARCHIVE_FILE_DIGITS_TIME);
    QueueCompressedPalette(GetBackgroundPalette(file), PALETTE_MODE_SPRITE, HW_BG_PLTT + CANVAS_PALETTE_DIGITS * PALETTE_SIZE);
    QueueUncompressedPalette((void *)FontAnimator__Palettes[FONT_PALETTE], FONT_COLOR_COUNT, PALETTE_MODE_SPRITE, HW_BG_PLTT + FONT_PALETTE_OFFSET);
    QueueUncompressedPalette((void *)FontAnimator__Palettes[FONT_PALETTE], FONT_COLOR_COUNT, PALETTE_MODE_SPRITE, HW_DB_BG_PLTT + FONT_PALETTE_OFFSET);
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x44
	str r0, [sp, #0x1c]
	bl TimeAttackMenu__GetFontWindow
	bl FontWindow__GetFont
	mov r2, #2
	ldr r1, [sp, #0x1c]
	lsl r2, r2, #0xa
	str r0, [r1, r2]
	mov r0, #0
	mov r6, r1
	str r0, [sp, #0x3c]
	add r1, r2, #4
	mov r0, r6
	mov r4, #0x20
	add r5, r0, r1
	mov r7, #0xf
_02178FCA:
	mov r0, #0x15
	lsl r0, r0, #6
	bl _AllocHeadHEAP_USER
	ldr r1, =0x00000B04
	mov r2, #1
	str r0, [r6, r1]
	lsl r0, r7, #0x10
	lsr r0, r0, #0x10
	str r0, [sp]
	mov r0, #0xe
	str r0, [sp, #4]
	str r0, [sp, #8]
	mov r0, #3
	str r0, [sp, #0xc]
	mov r0, r1
	ldr r0, [r6, r0]
	mov r1, #0
	str r0, [sp, #0x10]
	mov r0, #0
	str r0, [sp, #0x14]
	mov r0, r5
	mov r3, r1
	str r4, [sp, #0x18]
	bl TileCanvas__Init
	mov r0, r5
	mov r1, #0xb
	bl TileCanvas__WriteMappings
	mov r0, r5
	bl TileCanvas__Clear
	mov r0, r5
	bl TileCanvas__UploadAll
	mov r0, #0x15
	lsl r0, r0, #6
	add r4, r4, r0
	ldr r0, [sp, #0x3c]
	add r6, r6, #4
	add r0, r0, #1
	add r5, #0x30
	add r7, #0x20
	str r0, [sp, #0x3c]
	cmp r0, #2
	blt _02178FCA
	ldr r6, [sp, #0x1c]
	mov r0, #0
	str r0, [sp, #0x20]
	ldr r1, =0x00000864
	mov r0, r6
	add r5, r0, r1
	mov r7, #0x15
_02179036:
	mov r0, #0x2a
	lsl r0, r0, #4
	bl _AllocHeadHEAP_USER
	ldr r1, =0x00000B0C
	mov r2, #1
	str r0, [r6, r1]
	lsl r0, r7, #0x10
	lsr r0, r0, #0x10
	str r0, [sp]
	mov r0, #0x11
	str r0, [sp, #4]
	mov r0, #7
	str r0, [sp, #8]
	mov r0, #3
	str r0, [sp, #0xc]
	mov r0, r1
	ldr r0, [r6, r0]
	mov r1, #0
	str r0, [sp, #0x10]
	mov r0, #0
	str r0, [sp, #0x14]
	mov r0, r5
	mov r3, r1
	str r4, [sp, #0x18]
	bl TileCanvas__Init
	mov r0, r5
	mov r1, #0xa
	bl TileCanvas__WriteMappings
	mov r0, r5
	bl TileCanvas__Clear
	mov r0, r5
	bl TileCanvas__UploadAll
	mov r0, #0x2a
	lsl r0, r0, #4
	add r4, r4, r0
	ldr r0, [sp, #0x20]
	add r6, r6, #4
	add r0, r0, #1
	add r5, #0x30
	add r7, #0x20
	str r0, [sp, #0x20]
	cmp r0, #2
	blt _02179036
	ldr r6, [sp, #0x1c]
	mov r0, #0
	str r0, [sp, #0x24]
	ldr r1, =0x000008C4
	mov r0, r6
	add r5, r0, r1
	mov r7, #0x12
_021790A4:
	mov r0, #0xb
	lsl r0, r0, #6
	bl _AllocHeadHEAP_USER
	ldr r1, =0x00000B14
	mov r2, #1
	str r0, [r6, r1]
	lsl r0, r7, #0x10
	lsr r0, r0, #0x10
	str r0, [sp]
	mov r0, #0x15
	str r0, [sp, #4]
	mov r0, #0xb
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r0, r1
	ldr r0, [r6, r0]
	mov r1, #0
	str r0, [sp, #0x10]
	mov r0, #0
	str r0, [sp, #0x14]
	mov r0, r5
	mov r3, r1
	str r4, [sp, #0x18]
	bl TileCanvas__Init
	mov r0, r5
	mov r1, #0xa
	bl TileCanvas__WriteMappings
	mov r0, r5
	bl TileCanvas__Clear
	mov r0, r5
	bl TileCanvas__UploadAll
	mov r0, #0xb
	lsl r0, r0, #6
	add r4, r4, r0
	ldr r0, [sp, #0x24]
	add r6, r6, #4
	add r0, r0, #1
	add r5, #0x30
	add r7, #0x20
	str r0, [sp, #0x24]
	cmp r0, #2
	blt _021790A4
	mov r0, #0
	str r0, [sp, #0x28]
	ldr r0, [sp, #0x1c]
	ldr r1, =0x00000924
	str r0, [sp, #0x34]
	add r0, r0, r1
	str r0, [sp, #0x30]
	mov r0, #0xb
	mov r7, #0x20
	str r0, [sp, #0x2c]
_02179118:
	mov r0, #0
	str r0, [sp, #0x38]
	ldr r0, [sp, #0x2c]
	ldr r4, [sp, #0x34]
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	ldr r5, [sp, #0x30]
	mov r6, #6
	str r0, [sp, #0x40]
_0217912A:
	mov r0, #0xa
	lsl r0, r0, #6
	bl _AllocHeadHEAP_USER
	ldr r1, =0x00000B1C
	mov r3, #0
	str r0, [r4, r1]
	ldr r0, [sp, #0x40]
	str r0, [sp]
	lsl r0, r6, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #4]
	mov r0, #0xa
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r0, r1
	ldr r0, [r4, r0]
	mov r1, #1
	str r0, [sp, #0x10]
	mov r0, #0
	str r0, [sp, #0x14]
	mov r0, r5
	mov r2, r1
	str r7, [sp, #0x18]
	bl TileCanvas__Init
	mov r0, r5
	mov r1, #0xb
	bl TileCanvas__WriteMappings
	mov r0, r5
	bl TileCanvas__Clear
	mov r0, r5
	bl TileCanvas__UploadAll
	mov r0, #0xa
	lsl r0, r0, #6
	add r7, r7, r0
	ldr r0, [sp, #0x38]
	add r4, r4, #4
	add r0, r0, #1
	add r5, #0x30
	add r6, r6, #2
	str r0, [sp, #0x38]
	cmp r0, #5
	blt _0217912A
	ldr r0, [sp, #0x34]
	add r0, #0x14
	str r0, [sp, #0x34]
	ldr r0, [sp, #0x30]
	add r0, #0xf0
	str r0, [sp, #0x30]
	ldr r0, [sp, #0x2c]
	add r0, #0x20
	str r0, [sp, #0x2c]
	ldr r0, [sp, #0x28]
	add r0, r0, #1
	str r0, [sp, #0x28]
	cmp r0, #2
	blt _02179118
	ldr r0, [sp, #0x1c]
	mov r1, #0xb
	ldr r0, [r0, #0]
	ldr r0, [r0, #8]
	bl FileUnknown__GetAOUFile
	bl GetBackgroundPalette
	ldr r2, =0x05000140
	mov r1, #0
	bl QueueCompressedPalette
	ldr r0, =FontAnimator__Palettes+0x00000008
	ldr r3, =0x05000162
	mov r1, #4
	mov r2, #0
	bl QueueUncompressedPalette
	ldr r0, =FontAnimator__Palettes+0x00000008
	ldr r3, =0x05000562
	mov r1, #4
	mov r2, #0
	bl QueueUncompressedPalette
	add sp, #0x44
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__Release(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    TimeAttackRecordsMenu__ReleaseCanvases(work);
    TimeAttackRecordsMenu__ReleaseBackgrounds(work);
    TimeAttackRecordsMenu__ReleaseSprites(work);
    TimeAttackRecordsMenu__ReleaseDisplay(work);
    TimeAttackMenu__RestoreDisplay();
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl TimeAttackRecordsMenu__ReleaseCanvases
	mov r0, r4
	bl TimeAttackRecordsMenu__ReleaseBackgrounds
	mov r0, r4
	bl TimeAttackRecordsMenu__ReleaseSprites
	mov r0, r4
	bl TimeAttackRecordsMenu__ReleaseDisplay
	bl TimeAttackMenu__RestoreDisplay
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Nothing to release.
NONMATCH_FUNC void TimeAttackRecordsMenu__ReleaseDisplay(TimeAttackRecordsMenu *work)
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
NONMATCH_FUNC void TimeAttackRecordsMenu__ReleaseSprites(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < SPRITE_COUNT; i++)
    {
        AnimatorSprite__Release(&work->sprites[i]);
    }

    MI_CpuClear16(work->sprites, sizeof(work->sprites));
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r6, r0
	mov r5, r6
	mov r4, #0
	add r5, #0x74
_02179236:
	mov r0, r5
	bl AnimatorSprite__Release
	add r4, r4, #1
	add r5, #0x64
	cmp r4, #0x11
	blt _02179236
	add r6, #0x74
	ldr r2, =0x000006A4
	mov r0, #0
	mov r1, r6
	bl MIi_CpuClear16
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__ReleaseBackgrounds(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    ReleasePaletteAnimator(&work->aniPalette);

    HeapFree(HEAP_USER, work->mappingsTimes[1]);
    HeapFree(HEAP_USER, work->mappingsTimes[0]);
    HeapFree(HEAP_USER, work->mappingsStage[1]);
    HeapFree(HEAP_USER, work->mappingsStage[0]);
    HeapFree(HEAP_USER, work->mappingsEmpty);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =0x00000718
	add r0, r4, r0
	bl ReleasePaletteAnimator
	ldr r0, =0x00000B54
	ldr r0, [r4, r0]
	bl _FreeHEAP_USER
	mov r0, #0xb5
	lsl r0, r0, #4
	ldr r0, [r4, r0]
	bl _FreeHEAP_USER
	ldr r0, =0x00000B4C
	ldr r0, [r4, r0]
	bl _FreeHEAP_USER
	ldr r0, =0x00000B48
	ldr r0, [r4, r0]
	bl _FreeHEAP_USER
	ldr r0, =0x00000B44
	ldr r0, [r4, r0]
	bl _FreeHEAP_USER
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__ReleaseCanvases(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < TIME_COUNT; i++)
    {
        TileCanvas__Release(&work->canvasTimes[1][i]);
        TileCanvas__Release(&work->canvasTimes[0][i]);
        HeapFree(HEAP_USER, work->pixelsTimes[1][i]);
        HeapFree(HEAP_USER, work->pixelsTimes[0][i]);
    }

    TileCanvas__Release(&work->canvasDate[1]);
    TileCanvas__Release(&work->canvasDate[0]);
    HeapFree(HEAP_USER, work->pixelsDate[1]);
    HeapFree(HEAP_USER, work->pixelsDate[0]);

    TileCanvas__Release(&work->canvasBest[1]);
    TileCanvas__Release(&work->canvasBest[0]);
    HeapFree(HEAP_USER, work->pixelsBest[1]);
    HeapFree(HEAP_USER, work->pixelsBest[0]);

    TileCanvas__Release(&work->canvasName[1]);
    TileCanvas__Release(&work->canvasName[0]);
    HeapFree(HEAP_USER, work->pixelsName[1]);
    HeapFree(HEAP_USER, work->pixelsName[0]);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	mov r0, #0
	str r0, [sp]
	ldr r0, =0x00000A14
	mov r5, r7
	add r6, r7, r0
	sub r0, #0xf0
	add r4, r7, r0
_021792B6:
	mov r0, r6
	bl TileCanvas__Release
	mov r0, r4
	bl TileCanvas__Release
	mov r0, #0xb3
	lsl r0, r0, #4
	ldr r0, [r5, r0]
	bl _FreeHEAP_USER
	ldr r0, =0x00000B1C
	ldr r0, [r5, r0]
	bl _FreeHEAP_USER
	ldr r0, [sp]
	add r6, #0x30
	add r0, r0, #1
	add r4, #0x30
	add r5, r5, #4
	str r0, [sp]
	cmp r0, #5
	blt _021792B6
	ldr r0, =0x000008F4
	add r0, r7, r0
	bl TileCanvas__Release
	ldr r0, =0x000008C4
	add r0, r7, r0
	bl TileCanvas__Release
	ldr r0, =0x00000B18
	ldr r0, [r7, r0]
	bl _FreeHEAP_USER
	ldr r0, =0x00000B14
	ldr r0, [r7, r0]
	bl _FreeHEAP_USER
	ldr r0, =0x00000894
	add r0, r7, r0
	bl TileCanvas__Release
	ldr r0, =0x00000864
	add r0, r7, r0
	bl TileCanvas__Release
	mov r0, #0xb1
	lsl r0, r0, #4
	ldr r0, [r7, r0]
	bl _FreeHEAP_USER
	ldr r0, =0x00000B0C
	ldr r0, [r7, r0]
	bl _FreeHEAP_USER
	ldr r0, =0x00000834
	add r0, r7, r0
	bl TileCanvas__Release
	ldr r0, =0x00000804
	add r0, r7, r0
	bl TileCanvas__Release
	ldr r0, =0x00000B08
	ldr r0, [r7, r0]
	bl _FreeHEAP_USER
	ldr r0, =0x00000B04
	ldr r0, [r7, r0]
	bl _FreeHEAP_USER
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__Main(void)
{
#ifdef NON_MATCHING
    TimeAttackRecordsMenu *work = TaskGetWorkCurrent(TimeAttackRecordsMenu);

    if (work->state != NULL)
    {
        TouchField__Process(&work->touchField);
        work->state(work);
    }
    else
    {
        DestroyCurrentTask();
    }
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, =0x00000B58
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _0217939E
	ldr r0, =0x000007E8
	add r0, r4, r0
	bl TouchField__Process
	ldr r1, =0x00000B58
	mov r0, r4
	ldr r1, [r4, r1]
	blx r1
	pop {r4, pc}
_0217939E:
	bl DestroyCurrentTask
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__Destructor(Task *task)
{
#ifdef NON_MATCHING
    TimeAttackRecordsMenu *work = TaskGetWork(task, TimeAttackRecordsMenu);

    TimeAttackRecordsMenu__Release(work);
    work->assets->task = NULL;
#else
    // clang-format off
	push {r4, lr}
	bl GetTaskWork_
	mov r4, r0
	bl TimeAttackRecordsMenu__Release
	ldr r0, [r4, #0]
	mov r1, #0
	str r1, [r0]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The pages are shown a frame after they are drawn, once they are in VRAM.
NONMATCH_FUNC void TimeAttackRecordsMenu__State_Open(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    if (work->timer == 0)
    {
        work->timer = 1;
        return;
    }

    GX_SetVisiblePlane(GX_GetVisiblePlane() | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2);
    GXS_SetVisiblePlane(GXS_GetVisiblePlane() | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2);

    TimeAttackRecordsMenu__TurnPage(work, TRUE);
    SetRecordsMenuState(work, TimeAttackRecordsMenu__State_Slide);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r4, r0
	ldr r1, [r4, #4]
	cmp r1, #0
	bne _021793D0
	mov r0, #1
	str r0, [r4, #4]
	pop {r3, r4, r5, r6, r7, pc}
_021793D0:
	mov r2, #1
	lsl r2, r2, #0x1a
	mov r7, #0x1f
	ldr r1, [r2, #0]
	lsl r7, r7, #8
	and r1, r7
	lsr r6, r1, #8
	mov r5, #6
	orr r6, r5
	ldr r1, [r2, #0]
	ldr r3, =0xFFFFE0FF
	lsl r6, r6, #8
	and r1, r3
	orr r1, r6
	str r1, [r2]
	ldr r2, =0x04001000
	ldr r1, [r2, #0]
	and r1, r7
	lsr r6, r1, #8
	ldr r1, [r2, #0]
	and r1, r3
	mov r3, r6
	orr r3, r5
	lsl r3, r3, #8
	orr r1, r3
	str r1, [r2]
	mov r1, #1
	bl TimeAttackRecordsMenu__TurnPage
	mov r0, #0
	str r0, [r4, #4]
	ldr r1, =TimeAttackRecordsMenu__State_Slide
	ldr r0, =0x00000B58
	str r1, [r4, r0]
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__State_Idle(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    BOOL turned    = FALSE;
    BOOL cancelled = FALSE;
    BOOL asked     = FALSE;
    BOOL forward;
    u16 place = work->pageStages[work->page];
    u16 stage = work->stages[place];

    if (work->stageCount > 1 && ((padInput.btnDown & PAD_KEY_LEFT) != 0 || TimeAttackRecordsMenu__IsLeftArrowTouched(work)))
    {
        if (place != 0)
            place--;
        else
            place = work->stageCount - 1;

        turned  = TRUE;
        forward = FALSE;
        PlaySysSfx(SND_SYS_SEQARC_ARC_VILLAGE_SEQ_SE_MOVE);
    }
    else if (work->stageCount > 1 && ((padInput.btnDown & PAD_KEY_RIGHT) != 0 || TimeAttackRecordsMenu__IsRightArrowTouched(work)))
    {
        if (place < work->stageCount - 1)
            place++;
        else
            place = 0;

        turned  = TRUE;
        forward = TRUE;
        PlaySysSfx(SND_SYS_SEQARC_ARC_VILLAGE_SEQ_SE_MOVE);
    }
    else if ((padInput.btnPress & PAD_BUTTON_B) != 0 || TimeAttackRecordsMenu__IsBackButtonChosen())
    {
        cancelled = TRUE;
        PlaySysSfx(SND_SYS_SEQARC_ARC_VILLAGE_SEQ_SE_V_CANCELL);
    }
    else if (work->character == CHARACTER_SONIC && TimeAttackRecordsMenu__IsBlazeUnlocked()
             && ((padInput.btnPress & PAD_BUTTON_R) != 0 || TimeAttackRecordsMenu__IsBlazeTabTouched()))
    {
        ChangeCharacter(work, stage, CHARACTER_BLAZE);
    }
    else if (work->character == CHARACTER_BLAZE && TimeAttackRecordsMenu__IsBlazeUnlocked()
             && ((padInput.btnPress & PAD_BUTTON_L) != 0 || TimeAttackRecordsMenu__IsSonicTabTouched()))
    {
        ChangeCharacter(work, stage, CHARACTER_SONIC);
    }
    else if (work->leaderboardButton.enabled && ((padInput.btnPress & PAD_BUTTON_START) != 0 || TimeAttackRecordsMenu__IsLeaderboardButtonChosen(work)))
    {
        asked = TRUE;
        PlaySysSfx(SND_SYS_SEQARC_ARC_VILLAGE_SEQ_SE_V_DECIDE);
    }

    TimeAttackRecordsMenu__DrawPages(work, FLOAT_TO_FX32(1.0));
    TimeAttackRecordsMenu__DrawLeaderboardButton(work);
    TimeAttackRecordsMenu__DrawArrows(work);

    if (turned)
    {
        TimeAttackRecordsMenu__PrepareNextPage(work, place);
        TimeAttackRecordsMenu__TurnPage(work, forward);
        DisableRecordsMenuButtons(work);
        SetRecordsMenuState(work, TimeAttackRecordsMenu__State_Slide);
    }
    else if (cancelled)
    {
        TimeAttackRecordsMenu__PrepareNextPage(work, NO_STAGE);
        TimeAttackRecordsMenu__TurnPage(work, TRUE);
        DisableRecordsMenuButtons(work);
        SetRecordsMenuState(work, TimeAttackRecordsMenu__State_Slide);
    }
    else if (asked)
    {
        DisableRecordsMenuButtons(work);

        ConfirmDialog *dialog = TimeAttackMenu__GetConfirmDialog();
        FontWindow *window    = TimeAttackMenu__GetFontWindow();
        void *messages        = TimeAttackMenu__GetMessages();
        ConfirmDialog__Open(dialog, CONFIRMBUTTONS_TYPE_YES_NO_WIFI, TRUE, DIALOG_PALETTE_ROW, SPRITE_PRIORITY_0, SPRITE_ORDER_0, window, messages, DIALOG_MESSAGE, 0, DIALOG_FRAME);
        SetRecordsMenuState(work, TimeAttackRecordsMenu__State_ConfirmLeaderboard);
    }
    else
    {
        TimeAttackRecordsMenu__EnableBackButton(TRUE);

        if (work->stageCount > 1)
            TimeAttackRecordsMenu__EnableArrows(work, TRUE);
        else
            TimeAttackRecordsMenu__EnableArrows(work, FALSE);

        place = work->pageStages[work->page];
        if (place < work->stageCount && TimeAttackRecordsMenu__HasLeaderboard(work->stages[place]))
            TimeAttackRecordsMenu__EnableLeaderboardButton(work, TRUE);
        else
            TimeAttackRecordsMenu__EnableLeaderboardButton(work, FALSE);
    }
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x3c
	mov r1, #0
	mov r5, r0
	str r1, [sp, #0x2c]
	str r1, [sp, #0x24]
	str r1, [sp, #0x20]
	mov r1, r5
	add r1, #0x66
	ldrh r1, [r1, #0]
	lsl r1, r1, #1
	add r1, r5, r1
	add r1, #0x68
	ldrh r1, [r1, #0]
	str r1, [sp, #0x1c]
	lsl r1, r1, #1
	add r1, r5, r1
	ldrh r7, [r1, #0xa]
	ldrh r1, [r5, #8]
	cmp r1, #1
	bls _0217948E
	ldr r1, =padInput
	ldrh r2, [r1, #0]
	mov r1, #0x20
	tst r1, r2
	bne _02179464
	bl TimeAttackRecordsMenu__IsLeftArrowTouched
	cmp r0, #0
	beq _0217948E
_02179464:
	ldr r0, [sp, #0x1c]
	cmp r0, #0
	beq _02179474
	sub r0, r0, #1
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x1c]
	b _0217947E
_02179474:
	ldrh r0, [r5, #8]
	sub r0, r0, #1
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x1c]
_0217947E:
	mov r0, #1
	str r0, [sp, #0x2c]
	mov r0, #0
	str r0, [sp, #0x28]
	mov r0, #0xb
	bl PlaySysSfx
	b _021795F8
_0217948E:
	ldrh r0, [r5, #8]
	cmp r0, #1
	bls _021794CE
	ldr r0, =padInput
	ldrh r1, [r0, #0]
	mov r0, #0x10
	tst r0, r1
	bne _021794A8
	mov r0, r5
	bl TimeAttackRecordsMenu__IsRightArrowTouched
	cmp r0, #0
	beq _021794CE
_021794A8:
	ldrh r0, [r5, #8]
	sub r1, r0, #1
	ldr r0, [sp, #0x1c]
	cmp r0, r1
	bge _021794BC
	add r0, r0, #1
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x1c]
	b _021794C0
_021794BC:
	mov r0, #0
	str r0, [sp, #0x1c]
_021794C0:
	mov r0, #1
	str r0, [sp, #0x2c]
	str r0, [sp, #0x28]
	mov r0, #0xb
	bl PlaySysSfx
	b _021795F8
_021794CE:
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #2
	tst r0, r1
	bne _021794E0
	bl TimeAttackRecordsMenu__IsBackButtonChosen
	cmp r0, #0
	beq _021794EC
_021794E0:
	mov r0, #1
	str r0, [sp, #0x24]
	mov r0, #2
	bl PlaySysSfx
	b _021795F8
_021794EC:
	mov r0, r5
	add r0, #0x6c
	ldrh r0, [r0, #0]
	cmp r0, #0
	bne _02179560
	bl TimeAttackRecordsMenu__IsBlazeUnlocked
	cmp r0, #0
	beq _02179560
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #1
	lsl r0, r0, #8
	tst r0, r1
	bne _02179512
	bl TimeAttackRecordsMenu__IsBlazeTabTouched
	cmp r0, #0
	beq _02179560
_02179512:
	mov r0, r5
	mov r1, #1
	add r0, #0x6c
	strh r1, [r0]
	mov r1, r5
	mov r2, r5
	add r1, #0x66
	add r2, #0x6c
	ldrh r1, [r1, #0]
	ldrh r2, [r2, #0]
	mov r0, r5
	bl TimeAttackRecordsMenu__SetTimesPalette
	mov r6, #0
	add r4, sp, #0x30
_02179530:
	mov r2, r5
	add r2, #0x6c
	ldrh r2, [r2, #0]
	lsl r1, r6, #0x10
	mov r0, r7
	lsr r1, r1, #0x10
	bl TimeAttackRecordsMenu__GetTime
	strh r0, [r4]
	add r6, r6, #1
	add r4, r4, #2
	cmp r6, #5
	blt _02179530
	mov r2, r5
	add r2, #0x66
	ldrh r2, [r2, #0]
	mov r0, r5
	add r1, sp, #0x30
	bl TimeAttackRecordsMenu__DrawTimes
	mov r0, #3
	bl PlaySysSfx
	b _021795F8
_02179560:
	mov r0, r5
	add r0, #0x6c
	ldrh r0, [r0, #0]
	cmp r0, #1
	bne _021795D4
	bl TimeAttackRecordsMenu__IsBlazeUnlocked
	cmp r0, #0
	beq _021795D4
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #2
	lsl r0, r0, #8
	tst r0, r1
	bne _02179586
	bl TimeAttackRecordsMenu__IsSonicTabTouched
	cmp r0, #0
	beq _021795D4
_02179586:
	mov r0, r5
	mov r1, #0
	add r0, #0x6c
	strh r1, [r0]
	mov r1, r5
	mov r2, r5
	add r1, #0x66
	add r2, #0x6c
	ldrh r1, [r1, #0]
	ldrh r2, [r2, #0]
	mov r0, r5
	bl TimeAttackRecordsMenu__SetTimesPalette
	mov r4, #0
	add r6, sp, #0x30
_021795A4:
	mov r2, r5
	add r2, #0x6c
	ldrh r2, [r2, #0]
	lsl r1, r4, #0x10
	mov r0, r7
	lsr r1, r1, #0x10
	bl TimeAttackRecordsMenu__GetTime
	strh r0, [r6]
	add r4, r4, #1
	add r6, r6, #2
	cmp r4, #5
	blt _021795A4
	mov r2, r5
	add r2, #0x66
	ldrh r2, [r2, #0]
	mov r0, r5
	add r1, sp, #0x30
	bl TimeAttackRecordsMenu__DrawTimes
	mov r0, #3
	bl PlaySysSfx
	b _021795F8
_021795D4:
	ldr r0, =0x000007AC
	ldr r0, [r5, r0]
	cmp r0, #0
	beq _021795F8
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #8
	tst r0, r1
	bne _021795F0
	mov r0, r5
	bl TimeAttackRecordsMenu__IsLeaderboardButtonChosen
	cmp r0, #0
	beq _021795F8
_021795F0:
	mov r0, #1
	str r0, [sp, #0x20]
	bl PlaySysSfx
_021795F8:
	mov r1, #1
	mov r0, r5
	lsl r1, r1, #0xc
	bl TimeAttackRecordsMenu__DrawPages
	mov r0, r5
	bl TimeAttackRecordsMenu__DrawLeaderboardButton
	mov r0, r5
	bl TimeAttackRecordsMenu__DrawArrows
	ldr r0, [sp, #0x2c]
	cmp r0, #0
	beq _02179648
	ldr r1, [sp, #0x1c]
	mov r0, r5
	bl TimeAttackRecordsMenu__PrepareNextPage
	ldr r1, [sp, #0x28]
	mov r0, r5
	bl TimeAttackRecordsMenu__TurnPage
	mov r0, #0
	bl TimeAttackRecordsMenu__EnableBackButton
	mov r0, r5
	mov r1, #0
	bl TimeAttackRecordsMenu__EnableArrows
	mov r0, r5
	mov r1, #0
	bl TimeAttackRecordsMenu__EnableLeaderboardButton
	mov r0, #0
	str r0, [r5, #4]
	ldr r1, =TimeAttackRecordsMenu__State_Slide
	ldr r0, =0x00000B58
	add sp, #0x3c
	str r1, [r5, r0]
	pop {r4, r5, r6, r7, pc}
_02179648:
	ldr r0, [sp, #0x24]
	cmp r0, #0
	beq _02179682
	ldr r1, =0x0000FFFF
	mov r0, r5
	bl TimeAttackRecordsMenu__PrepareNextPage
	mov r0, r5
	mov r1, #1
	bl TimeAttackRecordsMenu__TurnPage
	mov r0, #0
	bl TimeAttackRecordsMenu__EnableBackButton
	mov r0, r5
	mov r1, #0
	bl TimeAttackRecordsMenu__EnableArrows
	mov r0, r5
	mov r1, #0
	bl TimeAttackRecordsMenu__EnableLeaderboardButton
	mov r0, #0
	str r0, [r5, #4]
	ldr r1, =TimeAttackRecordsMenu__State_Slide
	ldr r0, =0x00000B58
	add sp, #0x3c
	str r1, [r5, r0]
	pop {r4, r5, r6, r7, pc}
_02179682:
	ldr r0, [sp, #0x20]
	cmp r0, #0
	beq _021796DA
	mov r0, #0
	bl TimeAttackRecordsMenu__EnableBackButton
	mov r0, r5
	mov r1, #0
	bl TimeAttackRecordsMenu__EnableArrows
	mov r0, r5
	mov r1, #0
	bl TimeAttackRecordsMenu__EnableLeaderboardButton
	bl TimeAttackMenu__GetConfirmDialog
	mov r6, r0
	bl TimeAttackMenu__GetFontWindow
	mov r4, r0
	bl TimeAttackMenu__GetMessages
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r4, [sp, #8]
	str r0, [sp, #0xc]
	mov r0, #9
	str r0, [sp, #0x10]
	str r1, [sp, #0x14]
	mov r1, #2
	mov r0, r6
	mov r2, #1
	mov r3, #8
	str r1, [sp, #0x18]
	bl ConfirmDialog__Open
	mov r0, #0
	str r0, [r5, #4]
	ldr r1, =TimeAttackRecordsMenu__State_ConfirmLeaderboard
	ldr r0, =0x00000B58
	add sp, #0x3c
	str r1, [r5, r0]
	pop {r4, r5, r6, r7, pc}
_021796DA:
	mov r0, #1
	bl TimeAttackRecordsMenu__EnableBackButton
	ldrh r0, [r5, #8]
	cmp r0, #1
	bls _021796F0
	mov r0, r5
	mov r1, #1
	bl TimeAttackRecordsMenu__EnableArrows
	b _021796F8
_021796F0:
	mov r0, r5
	mov r1, #0
	bl TimeAttackRecordsMenu__EnableArrows
_021796F8:
	mov r0, r5
	add r0, #0x66
	ldrh r0, [r0, #0]
	lsl r0, r0, #1
	add r0, r5, r0
	add r0, #0x68
	ldrh r1, [r0, #0]
	ldrh r0, [r5, #8]
	cmp r1, r0
	bhs _02179726
	lsl r0, r1, #1
	add r0, r5, r0
	ldrh r0, [r0, #0xa]
	bl TimeAttackRecordsMenu__HasLeaderboard
	cmp r0, #0
	beq _02179726
	mov r0, r5
	mov r1, #1
	bl TimeAttackRecordsMenu__EnableLeaderboardButton
	add sp, #0x3c
	pop {r4, r5, r6, r7, pc}
_02179726:
	mov r0, r5
	mov r1, #0
	bl TimeAttackRecordsMenu__EnableLeaderboardButton
	add sp, #0x3c
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__State_ConfirmLeaderboard(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    ConfirmDialog__Process(TimeAttackMenu__GetConfirmDialog());
    TimeAttackRecordsMenu__DrawPages(work, FLOAT_TO_FX32(1.0));

    if (!ConfirmDialog__IsClosed(TimeAttackMenu__GetConfirmDialog()))
        return;

    if (ConfirmDialog__GetSelection(TimeAttackMenu__GetConfirmDialog()) == CONFIRMBUTTONS_SELECTION_YES)
    {
        work->assets->leaderboard = work->stages[work->pageStages[work->page]];

        u16 leaderboard           = TimeAttackRecordsMenu__GetLeaderboardID(work->assets->leaderboard);
        work->assets->leaderboard = leaderboard;

        TimeAttackRecordsMenu__PrepareNextPage(work, NO_STAGE);
        TimeAttackRecordsMenu__TurnPage(work, TRUE);
        SetRecordsMenuState(work, TimeAttackRecordsMenu__State_Slide);
    }
    else
    {
        SetRecordsMenuState(work, TimeAttackRecordsMenu__State_Idle);
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl TimeAttackMenu__GetConfirmDialog
	bl ConfirmDialog__Process
	mov r1, #1
	mov r0, r4
	lsl r1, r1, #0xc
	bl TimeAttackRecordsMenu__DrawPages
	bl TimeAttackMenu__GetConfirmDialog
	bl ConfirmDialog__IsClosed
	cmp r0, #0
	beq _021797C4
	bl TimeAttackMenu__GetConfirmDialog
	bl ConfirmDialog__GetSelection
	cmp r0, #0
	bne _021797BA
	mov r0, r4
	add r0, #0x66
	ldrh r0, [r0, #0]
	lsl r0, r0, #1
	add r0, r4, r0
	add r0, #0x68
	ldrh r0, [r0, #0]
	lsl r0, r0, #1
	add r0, r4, r0
	ldrh r1, [r0, #0xa]
	ldr r0, [r4, #0]
	strh r1, [r0, #4]
	ldr r0, [r4, #0]
	ldrh r0, [r0, #4]
	bl TimeAttackRecordsMenu__GetLeaderboardID
	ldr r1, [r4, #0]
	strh r0, [r1, #4]
	ldr r1, =0x0000FFFF
	mov r0, r4
	bl TimeAttackRecordsMenu__PrepareNextPage
	mov r0, r4
	mov r1, #1
	bl TimeAttackRecordsMenu__TurnPage
	mov r0, #0
	str r0, [r4, #4]
	ldr r1, =TimeAttackRecordsMenu__State_Slide
	ldr r0, =0x00000B58
	str r1, [r4, r0]
	pop {r4, pc}
_021797BA:
	mov r0, #0
	str r0, [r4, #4]
	ldr r1, =TimeAttackRecordsMenu__State_Idle
	ldr r0, =0x00000B58
	str r1, [r4, r0]
_021797C4:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Moves the new page in. The menu ends after an empty one.
NONMATCH_FUNC void TimeAttackRecordsMenu__State_Slide(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    fx32 progress;
    if (work->timer < SLIDE_START_TIME)
        progress = InterpolateEased(FLOAT_TO_FX32(0.0), SLIDE_START_DISTANCE, SLIDE_START_TIME, work->timer, SLIDE_START_CURVE);
    else
        progress = InterpolateEased(SLIDE_START_DISTANCE, FLOAT_TO_FX32(1.0), SLIDE_TIME, work->timer - SLIDE_START_TIME, SLIDE_CURVE);

    TimeAttackRecordsMenu__DrawPages(work, progress);

    work->timer++;
    if (work->timer < SLIDE_START_TIME + SLIDE_TIME)
        return;

    if (work->pageStages[work->page] == NO_STAGE)
        work->state = NULL;
    else
        SetRecordsMenuState(work, TimeAttackRecordsMenu__State_Idle);
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #4
	mov r4, r0
	ldr r3, [r4, #4]
	cmp r3, #4
	bhs _021797F6
	mov r0, #2
	lsl r0, r0, #0xa
	str r0, [sp]
	ldr r1, =0x00000333
	mov r0, #0
	mov r2, #4
	bl InterpolateEased
	b _0217980A
_021797F6:
	mov r0, #6
	lsl r0, r0, #0xa
	str r0, [sp]
	mov r1, #1
	ldr r0, =0x00000333
	lsl r1, r1, #0xc
	mov r2, #0x14
	sub r3, r3, #4
	bl InterpolateEased
_0217980A:
	lsl r0, r0, #0x10
	asr r1, r0, #0x10
	mov r0, r4
	bl TimeAttackRecordsMenu__DrawPages
	ldr r0, [r4, #4]
	add r0, r0, #1
	str r0, [r4, #4]
	cmp r0, #0x18
	blo _02179846
	mov r0, r4
	add r0, #0x66
	ldrh r0, [r0, #0]
	lsl r0, r0, #1
	add r0, r4, r0
	add r0, #0x68
	ldrh r1, [r0, #0]
	ldr r0, =0x0000FFFF
	cmp r1, r0
	bne _0217983C
	ldr r0, =0x00000B58
	mov r1, #0
	add sp, #4
	str r1, [r4, r0]
	pop {r3, r4, pc}
_0217983C:
	mov r0, #0
	str r0, [r4, #4]
	ldr r1, =TimeAttackRecordsMenu__State_Idle
	ldr r0, =0x00000B58
	str r1, [r4, r0]
_02179846:
	add sp, #4
	pop {r3, r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws a stage, by its place in the list, on the page that isn't shown. With NO_STAGE the page is empty.
NONMATCH_FUNC void TimeAttackRecordsMenu__PrepareNextPage(TimeAttackRecordsMenu *work, u16 place)
{
#ifdef NON_MATCHING
    u16 page = 1 - work->page;

    work->pageStages[page] = place;

    u16 stage;
    if (place < work->stageCount)
        stage = work->stages[place];
    else
        stage = NO_STAGE;

    if (stage != NO_STAGE)
    {
        TimeAttackRecordsMenu__DrawStageBackground(work, page, stage, TimeAttackRecordsMenu__GetLastUsedCharacter(stage));
        TimeAttackRecordsMenu__DrawTimesBackground(work, page, work->character);
    }
    else
    {
        TimeAttackRecordsMenu__DrawStageBackground(work, page, stage, NO_STAGE);
        TimeAttackRecordsMenu__DrawTimesBackground(work, page, NO_STAGE);
    }

    if (stage != NO_STAGE)
    {
        u16 length;
        const char16 *name = TimeAttackRecordsMenu__GetName(stage, &length);
        TimeAttackRecordsMenu__DrawName(work, name, length, page);
    }
    else
    {
        TimeAttackRecordsMenu__ClearName(work, page);
    }

    if (stage != NO_STAGE)
        TimeAttackRecordsMenu__DrawBestTime(work, TimeAttackRecordsMenu__GetBestTime(stage), page);
    else
        TimeAttackRecordsMenu__ClearBestTime(work, page);

    if (stage != NO_STAGE)
    {
        s64 seconds;
        if (TimeAttackRecordsMenu__GetBestTime(stage) == NO_TIME)
            seconds = -1;
        else
            seconds = TimeAttackRecordsMenu__GetBestTimeDate(stage);

        TimeAttackRecordsMenu__DrawDate(work, seconds, page);
    }
    else
    {
        TimeAttackRecordsMenu__ClearDate(work, page);
    }

    if (stage != NO_STAGE)
    {
        u16 times[TIME_COUNT];
        for (s32 i = 0; i < TIME_COUNT; i++)
        {
            times[i] = TimeAttackRecordsMenu__GetTime(stage, i, work->character);
        }
        TimeAttackRecordsMenu__DrawTimes(work, times, page);
    }
    else
    {
        TimeAttackRecordsMenu__ClearTimes(work, page);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x10
	mov r7, r0
	add r0, #0x66
	ldrh r2, [r0, #0]
	mov r0, #1
	sub r0, r0, r2
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	str r0, [sp]
	lsl r0, r0, #1
	add r0, r7, r0
	add r0, #0x68
	strh r1, [r0]
	ldrh r0, [r7, #8]
	cmp r1, r0
	bhs _02179886
	lsl r0, r1, #1
	add r0, r7, r0
	ldrh r6, [r0, #0xa]
	b _02179888
_02179886:
	ldr r6, =0x0000FFFF
_02179888:
	ldr r3, =0x0000FFFF
	cmp r6, r3
	beq _021798B0
	mov r0, r6
	bl TimeAttackRecordsMenu__GetLastUsedCharacter
	mov r3, r0
	ldr r1, [sp]
	mov r0, r7
	mov r2, r6
	bl TimeAttackRecordsMenu__DrawStageBackground
	mov r2, r7
	add r2, #0x6c
	ldrh r2, [r2, #0]
	ldr r1, [sp]
	mov r0, r7
	bl TimeAttackRecordsMenu__DrawTimesBackground
	b _021798C4
_021798B0:
	ldr r1, [sp]
	mov r0, r7
	mov r2, r6
	bl TimeAttackRecordsMenu__DrawStageBackground
	ldr r1, [sp]
	ldr r2, =0x0000FFFF
	mov r0, r7
	bl TimeAttackRecordsMenu__DrawTimesBackground
_021798C4:
	ldr r0, =0x0000FFFF
	cmp r6, r0
	beq _021798E2
	mov r0, r6
	add r1, sp, #4
	bl TimeAttackRecordsMenu__GetName
	add r2, sp, #4
	mov r1, r0
	ldrh r2, [r2, #0]
	ldr r3, [sp]
	mov r0, r7
	bl TimeAttackRecordsMenu__DrawName
	b _021798EA
_021798E2:
	ldr r1, [sp]
	mov r0, r7
	bl TimeAttackRecordsMenu__ClearName
_021798EA:
	ldr r0, =0x0000FFFF
	cmp r6, r0
	beq _02179902
	mov r0, r6
	bl TimeAttackRecordsMenu__GetBestTime
	mov r1, r0
	ldr r2, [sp]
	mov r0, r7
	bl TimeAttackRecordsMenu__DrawBestTime
	b _0217990A
_02179902:
	ldr r1, [sp]
	mov r0, r7
	bl TimeAttackRecordsMenu__ClearBestTime
_0217990A:
	ldr r0, =0x0000FFFF
	cmp r6, r0
	beq _0217993A
	mov r0, r6
	bl TimeAttackRecordsMenu__GetBestTime
	ldr r1, =0x0000FFFF
	cmp r0, r1
	bne _02179924
	mov r3, #0
	mvn r3, r3
	mov r2, r3
	b _0217992E
_02179924:
	mov r0, r6
	bl TimeAttackRecordsMenu__GetBestTimeDate
	mov r3, r0
	mov r2, r1
_0217992E:
	mov r1, r3
	ldr r3, [sp]
	mov r0, r7
	bl TimeAttackRecordsMenu__DrawDate
	b _02179942
_0217993A:
	ldr r1, [sp]
	mov r0, r7
	bl TimeAttackRecordsMenu__ClearDate
_02179942:
	ldr r0, =0x0000FFFF
	cmp r6, r0
	beq _02179978
	add r5, sp, #4
	mov r4, #0
	add r5, #2
_0217994E:
	mov r2, r7
	add r2, #0x6c
	ldrh r2, [r2, #0]
	lsl r1, r4, #0x10
	mov r0, r6
	lsr r1, r1, #0x10
	bl TimeAttackRecordsMenu__GetTime
	strh r0, [r5]
	add r4, r4, #1
	add r5, r5, #2
	cmp r4, #5
	blt _0217994E
	add r1, sp, #4
	ldr r2, [sp]
	mov r0, r7
	add r1, #2
	bl TimeAttackRecordsMenu__DrawTimes
	add sp, #0x10
	pop {r3, r4, r5, r6, r7, pc}
_02179978:
	ldr r1, [sp]
	mov r0, r7
	bl TimeAttackRecordsMenu__ClearTimes
	add sp, #0x10
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__TurnPage(TimeAttackRecordsMenu *work, BOOL forward)
{
#ifdef NON_MATCHING
    work->page    = 1 - work->page;
    work->forward = forward;
#else
    // clang-format off
	mov r2, r0
	add r2, #0x66
	ldrh r3, [r2, #0]
	mov r2, #1
	sub r3, r2, r3
	mov r2, r0
	add r2, #0x66
	strh r3, [r2]
	str r1, [r0, #0x70]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Moves the backgrounds of both engines and draws the sprites of the two pages. With 1.0 the new page is in its place.
NONMATCH_FUNC void TimeAttackRecordsMenu__DrawPages(TimeAttackRecordsMenu *work, fx16 progress)
{
#ifdef NON_MATCHING
    s32 scroll = FX32_TO_WHOLE(progress * PAGE_WIDTH);
    if (work->page == 0)
        scroll += PAGE_WIDTH;
    if (!work->forward)
        scroll = -scroll;
    scroll &= PAGE_COUNT * PAGE_WIDTH - 1;

    renderCoreGFXControlA.bgPosition[BACKGROUND_2].x = renderCoreGFXControlB.bgPosition[BACKGROUND_2].x = renderCoreGFXControlA.bgPosition[BACKGROUND_1].x =
        renderCoreGFXControlB.bgPosition[BACKGROUND_1].x = scroll;
    renderCoreGFXControlB.bgPosition[BACKGROUND_2].y = renderCoreGFXControlA.bgPosition[BACKGROUND_2].y = renderCoreGFXControlA.bgPosition[BACKGROUND_1].y =
        renderCoreGFXControlB.bgPosition[BACKGROUND_1].y = 0;

    s32 pageX[PAGE_COUNT];
    s32 x = PAGE_COUNT * PAGE_WIDTH - scroll;
    if (x < PAGE_WIDTH)
    {
        pageX[0] = x;
        pageX[1] = x - PAGE_WIDTH;
    }
    else
    {
        pageX[0] = -(PAGE_COUNT * PAGE_WIDTH - x);
        pageX[1] = pageX[0] + PAGE_WIDTH;
    }

    // An empty page is out of the screen
    if (work->pageStages[0] >= STAGE_COUNT)
        pageX[0] = PAGE_WIDTH;
    if (work->pageStages[1] >= STAGE_COUNT)
        pageX[1] = PAGE_WIDTH;

    // The title only moves with the first page and with the last
    s32 distance; // with both pages empty it isn't set, nor does the original set it: it never happens
    if (work->pageStages[0] < STAGE_COUNT && work->pageStages[1] < STAGE_COUNT)
        distance = 0;
    else if (work->pageStages[0] < STAGE_COUNT)
        distance = pageX[0];
    else if (work->pageStages[1] < STAGE_COUNT)
        distance = pageX[1];

    distance = MATH_ABS(distance);
    if (distance < SCREEN_TITLE_HEIGHT)
        TimeAttackRecordsMenu__DrawSprite(&work->sprites[SPRITE_SCREEN_TITLE], SCREEN_TITLE_X, SCREEN_TITLE_Y - distance, 0);

    TimeAttackRecordsMenu__DrawStageSprites(work, &work->sprites[SPRITE_STAGE_NAME], &work->sprites[SPRITE_STAGE_NAME + 1], TimeAttackRecordsMenu__stageNameAnims, STAGE_NAME_X,
                                            STAGE_NAME_Y, pageX[0], pageX[1]);
    TimeAttackRecordsMenu__DrawStageSprites(work, &work->sprites[SPRITE_STAGE_PICTURE], &work->sprites[SPRITE_STAGE_PICTURE + 1], TimeAttackRecordsMenu__stagePictureAnims,
                                            STAGE_PICTURE_X, STAGE_PICTURE_Y, pageX[0], pageX[1]);
    TimeAttackRecordsMenu__DrawStageSprites(work, &work->sprites[SPRITE_STAGE_ACT], &work->sprites[SPRITE_STAGE_ACT + 1], TimeAttackRecordsMenu__stageActAnims, STAGE_ACT_X, STAGE_ACT_Y,
                                            pageX[0], pageX[1]);

    TimeAttackRecordsMenu__DrawSpriteOnPages(&work->sprites[SPRITE_BEST_TITLE], NULL, BEST_TITLE_X, BEST_TITLE_Y, pageX[0], pageX[1]);

    for (s32 i = 0; i < PAGE_COUNT; i++)
    {
        if (work->pageStages[i] < work->stageCount)
        {
            u32 character = TimeAttackRecordsMenu__GetLastUsedCharacter(work->stages[work->pageStages[i]]);
            if (character < CHARACTER_COUNT)
                TimeAttackRecordsMenu__DrawSprite(&work->sprites[SPRITE_CHARACTER + character], CHARACTER_ICON_X, CHARACTER_ICON_Y, pageX[i]);
        }
    }

    TimeAttackRecordsMenu__DrawSpriteOnPages(&work->sprites[SPRITE_DATE_TITLE], NULL, DATE_TITLE_X, DATE_TITLE_Y, pageX[0], pageX[1]);

    for (s32 i = 0; i < PAGE_COUNT; i++)
    {
        if (work->pageStages[i] < STAGE_COUNT)
            TimeAttackRecordsMenu__DrawSprite(&work->sprites[SPRITE_TIMES_TITLE + work->character], TIMES_TITLE_X, TIMES_TITLE_Y, pageX[i]);
    }

    if (TimeAttackRecordsMenu__IsBlazeUnlocked())
    {
        AnimatorSprite *aniSonic = &work->sprites[SPRITE_TAB_SONIC];
        AnimatorSprite *aniBlaze = &work->sprites[SPRITE_TAB_BLAZE];

        if (work->character == CHARACTER_SONIC)
        {
            if (aniSonic->animID != TEXT_ANI_TAB_SONIC_CHOSEN)
                AnimatorSprite__SetAnimation(aniSonic, TEXT_ANI_TAB_SONIC_CHOSEN);
            if (aniBlaze->animID != TEXT_ANI_TAB_BLAZE)
                AnimatorSprite__SetAnimation(aniBlaze, TEXT_ANI_TAB_BLAZE);

            aniSonic->oamPriority = SPRITE_PRIORITY_2;
            aniBlaze->oamPriority = SPRITE_PRIORITY_3;
        }
        else
        {
            if (aniSonic->animID != TEXT_ANI_TAB_SONIC)
                AnimatorSprite__SetAnimation(aniSonic, TEXT_ANI_TAB_SONIC);
            if (aniBlaze->animID != TEXT_ANI_TAB_BLAZE_CHOSEN)
                AnimatorSprite__SetAnimation(aniBlaze, TEXT_ANI_TAB_BLAZE_CHOSEN);

            aniSonic->oamPriority = SPRITE_PRIORITY_3;
            aniBlaze->oamPriority = SPRITE_PRIORITY_2;
        }

        TimeAttackRecordsMenu__DrawSpriteOnPages(aniSonic, NULL, TAB_SONIC_X, TAB_Y, pageX[0], pageX[1]);
        TimeAttackRecordsMenu__DrawSpriteOnPages(aniBlaze, NULL, TAB_BLAZE_X, TAB_Y, pageX[0], pageX[1]);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x20
	mov r5, r0
	lsl r0, r1, #8
	mov r1, r5
	add r1, #0x66
	ldrh r1, [r1, #0]
	asr r0, r0, #0xc
	cmp r1, #0
	bne _021799B6
	mov r1, #1
	lsl r1, r1, #8
	add r0, r0, r1
_021799B6:
	ldr r1, [r5, #0x70]
	cmp r1, #0
	bne _021799BE
	neg r0, r0
_021799BE:
	ldr r1, =0x000001FF
	ldr r4, =renderCoreGFXControlB
	and r0, r1
	strh r0, [r4, #4]
	ldrh r6, [r4, #4]
	ldr r3, =renderCoreGFXControlA
	strh r6, [r3, #4]
	strh r6, [r4, #8]
	strh r6, [r3, #8]
	mov r6, #0
	strh r6, [r4, #6]
	ldrh r6, [r4, #6]
	strh r6, [r3, #6]
	strh r6, [r3, #0xa]
	add r3, r1, #1
	sub r3, r3, r0
	mov r0, r1
	sub r0, #0xff
	strh r6, [r4, #0xa]
	cmp r3, r0
	bge _021799F2
	sub r1, #0xff
	sub r0, r3, r1
	str r3, [sp, #0x18]
	str r0, [sp, #0x1c]
	b _02179A00
_021799F2:
	add r0, r1, #1
	sub r0, r0, r3
	neg r0, r0
	sub r1, #0xff
	str r0, [sp, #0x18]
	add r0, r0, r1
	str r0, [sp, #0x1c]
_02179A00:
	mov r0, r5
	add r0, #0x68
	ldrh r0, [r0, #0]
	cmp r0, #0x2e
	blo _02179A10
	mov r0, #1
	lsl r0, r0, #8
	str r0, [sp, #0x18]
_02179A10:
	mov r0, r5
	add r0, #0x6a
	ldrh r0, [r0, #0]
	cmp r0, #0x2e
	blo _02179A20
	mov r0, #1
	lsl r0, r0, #8
	str r0, [sp, #0x1c]
_02179A20:
	mov r0, r5
	add r0, #0x68
	ldrh r1, [r0, #0]
	cmp r1, #0x2e
	bhs _02179A38
	mov r0, r5
	add r0, #0x6a
	ldrh r0, [r0, #0]
	cmp r0, #0x2e
	bhs _02179A38
	mov r2, #0
	b _02179A4C
_02179A38:
	cmp r1, #0x2e
	bhs _02179A40
	ldr r2, [sp, #0x18]
	b _02179A4C
_02179A40:
	mov r0, r5
	add r0, #0x6a
	ldrh r0, [r0, #0]
	cmp r0, #0x2e
	bhs _02179A4C
	ldr r2, [sp, #0x1c]
_02179A4C:
	cmp r2, #0
	bge _02179A52
	neg r2, r2
_02179A52:
	cmp r2, #0x40
	bge _02179A6A
	mov r1, #8
	mov r0, #0x81
	sub r2, r1, r2
	lsl r0, r0, #2
	lsl r2, r2, #0x10
	add r0, r5, r0
	asr r2, r2, #0x10
	mov r3, #0
	bl TimeAttackRecordsMenu__DrawSprite
_02179A6A:
	mov r0, #0x18
	str r0, [sp]
	mov r0, #0x30
	str r0, [sp, #4]
	ldr r0, [sp, #0x18]
	mov r2, #0x4f
	str r0, [sp, #8]
	ldr r0, [sp, #0x1c]
	lsl r2, r2, #2
	add r1, r5, r2
	add r2, #0x64
	str r0, [sp, #0xc]
	ldr r3, =TimeAttackRecordsMenu__stageNameAnims
	mov r0, r5
	add r2, r5, r2
	bl TimeAttackRecordsMenu__DrawStageSprites
	mov r0, #4
	str r0, [sp]
	mov r0, #0x1c
	str r0, [sp, #4]
	ldr r0, [sp, #0x18]
	mov r1, r5
	str r0, [sp, #8]
	ldr r0, [sp, #0x1c]
	mov r2, r5
	str r0, [sp, #0xc]
	ldr r3, =TimeAttackRecordsMenu__stagePictureAnims
	mov r0, r5
	add r1, #0x74
	add r2, #0xd8
	bl TimeAttackRecordsMenu__DrawStageSprites
	mov r0, #0xba
	str r0, [sp]
	mov r0, #0x30
	str r0, [sp, #4]
	ldr r0, [sp, #0x18]
	mov r2, #0x9a
	str r0, [sp, #8]
	ldr r0, [sp, #0x1c]
	lsl r2, r2, #2
	add r1, r5, r2
	add r2, #0x64
	str r0, [sp, #0xc]
	ldr r3, =TimeAttackRecordsMenu__stageActAnims
	mov r0, r5
	add r2, r5, r2
	bl TimeAttackRecordsMenu__DrawStageSprites
	ldr r0, [sp, #0x18]
	mov r1, #0
	str r0, [sp]
	ldr r0, [sp, #0x1c]
	mov r2, #0x68
	str r0, [sp, #4]
	mov r0, #0xe5
	lsl r0, r0, #2
	add r0, r5, r0
	mov r3, #0x60
	bl TimeAttackRecordsMenu__DrawSpriteOnPages
	mov r0, r5
	str r0, [sp, #0x10]
	add r0, #0x74
	mov r7, #0
	mov r6, r5
	add r4, sp, #0x18
	str r0, [sp, #0x10]
_02179AF4:
	mov r0, r6
	add r0, #0x68
	ldrh r1, [r0, #0]
	ldrh r0, [r5, #8]
	cmp r1, r0
	bhs _02179B22
	lsl r0, r1, #1
	add r0, r5, r0
	ldrh r0, [r0, #0xa]
	bl TimeAttackRecordsMenu__GetLastUsedCharacter
	cmp r0, #2
	bhs _02179B22
	add r0, #9
	mov r1, #0x64
	mul r1, r0
	ldr r0, [sp, #0x10]
	ldr r3, [r4, #0]
	add r0, r0, r1
	mov r1, #0x80
	mov r2, #0x8a
	bl TimeAttackRecordsMenu__DrawSprite
_02179B22:
	add r7, r7, #1
	add r6, r6, #2
	add r4, r4, #4
	cmp r7, #2
	blt _02179AF4
	ldr r0, [sp, #0x18]
	mov r1, #0
	str r0, [sp]
	ldr r0, [sp, #0x1c]
	mov r2, #0x18
	str r0, [sp, #4]
	mov r0, #0x33
	lsl r0, r0, #4
	add r0, r5, r0
	mov r3, #0xaf
	bl TimeAttackRecordsMenu__DrawSpriteOnPages
	mov r0, r5
	str r0, [sp, #0x14]
	add r0, #0x74
	mov r7, #0
	mov r6, r5
	add r4, sp, #0x18
	str r0, [sp, #0x14]
_02179B52:
	mov r0, r6
	add r0, #0x68
	ldrh r0, [r0, #0]
	cmp r0, #0x2e
	bhs _02179B78
	mov r0, r5
	add r0, #0x6c
	ldrh r1, [r0, #0]
	mov r0, #0x64
	ldr r3, [r4, #0]
	add r1, #0xb
	mov r2, r1
	mul r2, r0
	ldr r0, [sp, #0x14]
	mov r1, #0x18
	add r0, r0, r2
	mov r2, #8
	bl TimeAttackRecordsMenu__DrawSprite
_02179B78:
	add r7, r7, #1
	add r6, r6, #2
	add r4, r4, #4
	cmp r7, #2
	blt _02179B52
	bl TimeAttackRecordsMenu__IsBlazeUnlocked
	cmp r0, #0
	beq _02179C1A
	ldr r0, =0x00000588
	add r6, r5, r0
	add r0, #0x64
	add r4, r5, r0
	add r5, #0x6c
	ldrh r0, [r5, #0]
	cmp r0, #0
	ldrh r0, [r6, #0xc]
	bne _02179BC8
	cmp r0, #0x13
	beq _02179BA8
	mov r0, r6
	mov r1, #0x13
	bl AnimatorSprite__SetAnimation
_02179BA8:
	ldrh r0, [r4, #0xc]
	cmp r0, #0x14
	beq _02179BB6
	mov r0, r4
	mov r1, #0x14
	bl AnimatorSprite__SetAnimation
_02179BB6:
	mov r0, r6
	mov r1, #2
	add r0, #0x56
	strb r1, [r0]
	mov r0, r4
	mov r1, #3
	add r0, #0x56
	strb r1, [r0]
	b _02179BF2
_02179BC8:
	cmp r0, #0x12
	beq _02179BD4
	mov r0, r6
	mov r1, #0x12
	bl AnimatorSprite__SetAnimation
_02179BD4:
	ldrh r0, [r4, #0xc]
	cmp r0, #0x15
	beq _02179BE2
	mov r0, r4
	mov r1, #0x15
	bl AnimatorSprite__SetAnimation
_02179BE2:
	mov r0, r6
	mov r1, #3
	add r0, #0x56
	strb r1, [r0]
	mov r0, r4
	mov r1, #2
	add r0, #0x56
	strb r1, [r0]
_02179BF2:
	ldr r0, [sp, #0x18]
	mov r1, #0
	str r0, [sp]
	ldr r0, [sp, #0x1c]
	mov r2, #0x50
	str r0, [sp, #4]
	mov r0, r6
	mov r3, #0x88
	bl TimeAttackRecordsMenu__DrawSpriteOnPages
	ldr r0, [sp, #0x18]
	mov r1, #0
	str r0, [sp]
	ldr r0, [sp, #0x1c]
	mov r2, #0xa0
	str r0, [sp, #4]
	mov r0, r4
	mov r3, #0x88
	bl TimeAttackRecordsMenu__DrawSpriteOnPages
_02179C1A:
	add sp, #0x20
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__DrawSprite(AnimatorSprite *animator, s16 x, s16 y, s32 pageX)
{
#ifdef NON_MATCHING
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
    animator->pos.x = x + pageX;
    animator->pos.y = y;
    AnimatorSprite__DrawFrame(animator);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r4, r1
	mov r1, #0
	mov r6, r2
	mov r7, r3
	mov r2, r1
	mov r5, r0
	bl AnimatorSprite__ProcessAnimation
	add r0, r4, r7
	strh r0, [r5, #8]
	mov r0, r5
	strh r6, [r5, #0xa]
	bl AnimatorSprite__DrawFrame
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws a sprite on both pages, when they are on the screen. The second page can have a sprite of its own.
NONMATCH_FUNC void TimeAttackRecordsMenu__DrawSpriteOnPages(AnimatorSprite *animator, AnimatorSprite *animator2, s32 x, s32 y, s32 pageX1, s32 pageX2)
{
#ifdef NON_MATCHING
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
    if (animator2 != NULL)
        AnimatorSprite__ProcessAnimation(animator2, NULL, NULL);
    else
        animator2 = animator;

    if (pageX1 < PAGE_WIDTH && pageX1 > -PAGE_WIDTH)
    {
        animator->pos.x = x + pageX1;
        animator->pos.y = y;
        AnimatorSprite__DrawFrame(animator);
    }

    if (pageX2 < PAGE_WIDTH && pageX2 > -PAGE_WIDTH)
    {
        animator2->pos.x = x + pageX2;
        animator2->pos.y = y;
        AnimatorSprite__DrawFrame(animator2);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r4, r1
	mov r1, #0
	mov r6, r2
	mov r2, r1
	mov r5, r0
	mov r7, r3
	bl AnimatorSprite__ProcessAnimation
	cmp r4, #0
	beq _02179C7E
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	b _02179C80
_02179C7E:
	mov r4, r5
_02179C80:
	mov r0, #1
	ldr r1, [sp, #0x18]
	lsl r0, r0, #8
	cmp r1, r0
	bge _02179C9E
	mov r0, #0xff
	mvn r0, r0
	cmp r1, r0
	ble _02179C9E
	add r0, r6, r1
	strh r0, [r5, #8]
	mov r0, r5
	strh r7, [r5, #0xa]
	bl AnimatorSprite__DrawFrame
_02179C9E:
	mov r0, #1
	ldr r1, [sp, #0x1c]
	lsl r0, r0, #8
	cmp r1, r0
	bge _02179CBC
	mov r0, #0xff
	mvn r0, r0
	cmp r1, r0
	ble _02179CBC
	add r0, r6, r1
	strh r0, [r4, #8]
	mov r0, r4
	strh r7, [r4, #0xa]
	bl AnimatorSprite__DrawFrame
_02179CBC:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws on each page the animation of its stage.
NONMATCH_FUNC void TimeAttackRecordsMenu__DrawStageSprites(TimeAttackRecordsMenu *work, AnimatorSprite *animator1, AnimatorSprite *animator2, const u8 *anims, s16 x, s16 y, s32 pageX1, s32 pageX2)
{
#ifdef NON_MATCHING
    if (work->pageStages[0] < work->stageCount)
    {
        u16 anim = anims[work->stages[work->pageStages[0]]];
        if (animator1->animID != anim)
            AnimatorSprite__SetAnimation(animator1, anim);

        TimeAttackRecordsMenu__DrawSprite(animator1, x, y, pageX1);
    }

    if (work->pageStages[1] < work->stageCount)
    {
        u16 anim = anims[work->stages[work->pageStages[1]]];
        if (animator2->animID != anim)
            AnimatorSprite__SetAnimation(animator2, anim);

        TimeAttackRecordsMenu__DrawSprite(animator2, x, y, pageX2);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r5, r0
	add r0, #0x68
	mov r4, r1
	ldrh r1, [r0, #0]
	ldrh r0, [r5, #8]
	mov r6, r2
	mov r7, r3
	cmp r1, r0
	bhs _02179CFA
	lsl r0, r1, #1
	add r0, r5, r0
	ldrh r0, [r0, #0xa]
	ldrb r1, [r7, r0]
	ldrh r0, [r4, #0xc]
	cmp r0, r1
	beq _02179CE8
	mov r0, r4
	bl AnimatorSprite__SetAnimation
_02179CE8:
	add r2, sp, #8
	mov r1, #0x10
	mov r3, #0x14
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r3]
	ldr r3, [sp, #0x20]
	mov r0, r4
	bl TimeAttackRecordsMenu__DrawSprite
_02179CFA:
	mov r0, r5
	add r0, #0x6a
	ldrh r1, [r0, #0]
	ldrh r0, [r5, #8]
	cmp r1, r0
	bhs _02179D2C
	lsl r0, r1, #1
	add r0, r5, r0
	ldrh r0, [r0, #0xa]
	ldrb r1, [r7, r0]
	ldrh r0, [r6, #0xc]
	cmp r0, r1
	beq _02179D1A
	mov r0, r6
	bl AnimatorSprite__SetAnimation
_02179D1A:
	add r3, sp, #8
	mov r1, #0x10
	mov r2, #0x14
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	ldr r3, [sp, #0x24]
	mov r0, r6
	bl TimeAttackRecordsMenu__DrawSprite
_02179D2C:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Writes who made the best time, or dashes if there is no name.
NONMATCH_FUNC void TimeAttackRecordsMenu__DrawName(TimeAttackRecordsMenu *work, const char16 *name, u16 length, u16 page)
{
#ifdef NON_MATCHING
    u16 characters[NAME_LENGTH];
    FontFile *font = work->font;

    TileCanvas__Clear(&work->canvasName[page]);
    void *pixels = TileCanvas__GetPixels(&work->canvasName[page]);

    if (name == NULL)
    {
        MI_CpuFill16(characters, GetFontCharacterFromUTF('-'), sizeof(characters));
    }
    else
    {
        for (s32 i = 0; i < length; i++)
        {
            characters[i] = GetFontCharacterFromUTF(name[i]);
        }
    }

    s16 x = NAME_TEXT_X;
    for (s32 i = 0; i < length; i++)
    {
        x = FontFile__DrawCharacter(font, characters[i], 0, pixels, NAME_WIDTH, NAME_HEIGHT, x, NAME_TEXT_Y, 0, FALSE, FALSE);
    }

    TileCanvas__UploadAll(&work->canvasName[page]);
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x3c
	mov r6, r2
	mov r2, #2
	lsl r2, r2, #0xa
	mov r5, r1
	ldr r1, [r0, r2]
	str r1, [sp, #0x20]
	add r1, r2, #4
	add r0, r0, r1
	str r0, [sp, #0x24]
	mov r0, #0x30
	mul r0, r3
	ldr r1, [sp, #0x24]
	str r0, [sp, #0x28]
	add r0, r1, r0
	bl TileCanvas__Clear
	ldr r1, [sp, #0x24]
	ldr r0, [sp, #0x28]
	add r0, r1, r0
	bl TileCanvas__GetPixels
	str r0, [sp, #0x1c]
	cmp r5, #0
	bne _02179D78
	mov r0, #0x2d
	bl GetFontCharacterFromUTF
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	add r1, sp, #0x2c
	mov r2, #0x10
	bl MIi_CpuClear16
	b _02179D92
_02179D78:
	mov r7, #0
	cmp r6, #0
	ble _02179D92
	add r4, sp, #0x2c
_02179D80:
	ldrh r0, [r5, #0]
	bl GetFontCharacterFromUTF
	strh r0, [r4]
	add r7, r7, #1
	add r5, r5, #2
	add r4, r4, #2
	cmp r7, r6
	blt _02179D80
_02179D92:
	mov r0, #4
	mov r5, #0
	cmp r6, #0
	ble _02179DC6
	add r4, sp, #0x2c
	mov r7, r5
_02179D9E:
	mov r1, #0xe
	str r1, [sp]
	mov r1, #3
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, #4
	str r0, [sp, #0xc]
	str r7, [sp, #0x10]
	str r7, [sp, #0x14]
	str r7, [sp, #0x18]
	ldrh r1, [r4, #0]
	ldr r0, [sp, #0x20]
	ldr r3, [sp, #0x1c]
	mov r2, r7
	bl FontFile__DrawCharacter
	add r5, r5, #1
	add r4, r4, #2
	cmp r5, r6
	blt _02179D9E
_02179DC6:
	ldr r1, [sp, #0x24]
	ldr r0, [sp, #0x28]
	add r0, r1, r0
	bl TileCanvas__UploadAll
	add sp, #0x3c
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__ClearName(TimeAttackRecordsMenu *work, u16 page)
{
#ifdef NON_MATCHING
    TileCanvas__Clear(&work->canvasName[page]);
    TileCanvas__UploadAll(&work->canvasName[page]);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r2, =0x00000804
	mov r5, r1
	add r4, r0, r2
	mov r0, #0x30
	mul r5, r0
	add r0, r4, r5
	bl TileCanvas__Clear
	add r0, r4, r5
	bl TileCanvas__UploadAll
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__DrawBestTime(TimeAttackRecordsMenu *work, u32 time, u16 page)
{
#ifdef NON_MATCHING
    u16 digits[TIME_LENGTH];
    u16 minutes, seconds, centiseconds;

    BackgroundBlock *digitPixels = GetBackgroundPixels(FileUnknown__GetAOUFile(work->assets->archive, ARCHIVE_FILE_DIGITS_TIME));

    TileCanvas__Clear(&work->canvasBest[page]);
    void *pixels = TileCanvas__GetPixels(&work->canvasBest[page]);

    if (time == NO_TIME)
    {
        digits[0] = TIME_DIGIT_NONE;
        digits[1] = TIME_DIGIT_MINUTES;
        digits[2] = TIME_DIGIT_NONE;
        digits[3] = TIME_DIGIT_NONE;
        digits[4] = TIME_DIGIT_SECONDS;
        digits[5] = TIME_DIGIT_NONE;
        digits[6] = TIME_DIGIT_NONE;
    }
    else
    {
        AkUtilFrameToTime(time, &minutes, &seconds, &centiseconds);
        digits[0] = minutes;
        digits[1] = TIME_DIGIT_MINUTES;
        digits[2] = seconds / 10;
        digits[3] = seconds - digits[2] * 10;
        digits[4] = TIME_DIGIT_SECONDS;
        digits[5] = centiseconds / 10;
        digits[6] = centiseconds - digits[5] * 10;
    }

    u16 x = 0;
    for (s32 i = 0; i < TIME_LENGTH; i++)
    {
        TilePixels__Copy(digitPixels->data, DIGITS_WIDTH, digits[i] * TIME_DIGIT_WIDTH, 0, TIME_DIGIT_WIDTH, TIME_DIGIT_HEIGHT, pixels, BEST_WIDTH, x, BEST_TEXT_Y, 0);
        x += TIME_DIGIT_WIDTH;
    }

    TileCanvas__UploadAll(&work->canvasBest[page]);
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x3c
	mov r5, r0
	ldr r0, [r5, #0]
	mov r4, r1
	ldr r0, [r0, #8]
	mov r1, #0xb
	mov r6, r2
	bl FileUnknown__GetAOUFile
	bl GetBackgroundPixels
	str r0, [sp, #0x1c]
	ldr r0, =0x00000864
	add r0, r5, r0
	str r0, [sp, #0x20]
	mov r0, #0x30
	mul r0, r6
	ldr r1, [sp, #0x20]
	str r0, [sp, #0x24]
	add r0, r1, r0
	bl TileCanvas__Clear
	ldr r1, [sp, #0x20]
	ldr r0, [sp, #0x24]
	add r0, r1, r0
	bl TileCanvas__GetPixels
	mov r7, r0
	ldr r0, =0x0000FFFF
	cmp r4, r0
	bne _02179E4C
	mov r2, #0xc
	add r0, sp, #0x28
	strh r2, [r0, #6]
	mov r1, #0xa
	strh r1, [r0, #8]
	strh r2, [r0, #0xa]
	strh r2, [r0, #0xc]
	mov r1, #0xb
	strh r1, [r0, #0xe]
	strh r2, [r0, #0x10]
	strh r2, [r0, #0x12]
	b _02179E9E
_02179E4C:
	add r2, sp, #0x28
	mov r0, r4
	add r1, sp, #0x2c
	add r2, #2
	add r3, sp, #0x28
	bl AkUtilFrameToTime
	add r0, sp, #0x28
	ldrh r1, [r0, #4]
	strh r1, [r0, #6]
	mov r1, #0xa
	strh r1, [r0, #8]
	ldrh r0, [r0, #2]
	bl _s32_div_f
	add r2, sp, #0x28
	strh r0, [r2, #0xa]
	ldrh r0, [r2, #0xa]
	ldrh r4, [r2, #2]
	mov r1, #0xa
	mov r3, r0
	mul r3, r1
	sub r0, r4, r3
	strh r0, [r2, #2]
	ldrh r0, [r2, #2]
	strh r0, [r2, #0xc]
	mov r0, #0xb
	strh r0, [r2, #0xe]
	ldrh r0, [r2, #0]
	bl _s32_div_f
	add r1, sp, #0x28
	strh r0, [r1, #0x10]
	ldrh r2, [r1, #0x10]
	mov r0, #0xa
	ldrh r3, [r1, #0]
	mul r0, r2
	sub r0, r3, r0
	strh r0, [r1]
	ldrh r0, [r1, #0]
	strh r0, [r1, #0x12]
_02179E9E:
	mov r4, #0
	add r5, sp, #0x2c
	mov r6, r4
	add r5, #2
_02179EA6:
	mov r0, #8
	str r0, [sp]
	mov r0, #0xe
	str r0, [sp, #4]
	str r7, [sp, #8]
	mov r0, #7
	str r0, [sp, #0xc]
	str r4, [sp, #0x10]
	mov r0, #5
	str r0, [sp, #0x14]
	mov r0, #0
	str r0, [sp, #0x18]
	ldrh r2, [r5, #0]
	ldr r0, [sp, #0x1c]
	mov r1, #0xd
	lsl r2, r2, #0x13
	add r0, r0, #4
	lsr r2, r2, #0x10
	mov r3, #0
	bl TilePixels__Copy
	add r4, #8
	lsl r0, r4, #0x10
	add r6, r6, #1
	lsr r4, r0, #0x10
	add r5, r5, #2
	cmp r6, #7
	blt _02179EA6
	ldr r1, [sp, #0x20]
	ldr r0, [sp, #0x24]
	add r0, r1, r0
	bl TileCanvas__UploadAll
	add sp, #0x3c
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__ClearBestTime(TimeAttackRecordsMenu *work, u16 page)
{
#ifdef NON_MATCHING
    TileCanvas__Clear(&work->canvasBest[page]);
    TileCanvas__UploadAll(&work->canvasBest[page]);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r2, =0x00000864
	mov r5, r1
	add r4, r0, r2
	mov r0, #0x30
	mul r5, r0
	add r0, r4, r5
	bl TileCanvas__Clear
	add r0, r4, r5
	bl TileCanvas__UploadAll
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Writes when the best time was made, in seconds from the year 2000, in the order each language writes a date. With a
// negative one there is no digit.
NONMATCH_FUNC void TimeAttackRecordsMenu__DrawDate(TimeAttackRecordsMenu *work, s64 seconds, u16 page)
{
#ifdef NON_MATCHING
    u8 characters[DATE_LENGTH];
    u8 year[4], month[2], day[2], hour[2], minute[2];

    BackgroundBlock *digitPixels = GetBackgroundPixels(FileUnknown__GetAOUFile(work->assets->archive, ARCHIVE_FILE_DIGITS_DATE));

    TileCanvas__Clear(&work->canvasDate[page]);
    void *pixels = TileCanvas__GetPixels(&work->canvasDate[page]);

    if (seconds >= 0)
    {
        RTCDate date;
        RTCTime time;
        RTC_ConvertSecondToDateTime(&date, &time, seconds);

        year[0] = date.year / 1000;
        date.year -= year[0] * 1000;
        year[1] = date.year / 100;
        date.year -= year[1] * 100;
        year[2] = date.year / 10;
        year[3] = date.year - year[2] * 10;

        month[0]  = date.month / 10;
        month[1]  = date.month - month[0] * 10;
        day[0]    = date.day / 10;
        day[1]    = date.day - day[0] * 10;
        hour[0]   = time.hour / 10;
        hour[1]   = time.hour - hour[0] * 10;
        minute[0] = time.minute / 10;
        minute[1] = time.minute - minute[0] * 10;

        year[0] += DATE_YEAR_BASE;
    }
    else
    {
        MI_CpuFill8(year, DATE_DIGIT_NONE, sizeof(year));
        MI_CpuFill8(month, DATE_DIGIT_NONE, sizeof(month));
        MI_CpuFill8(day, DATE_DIGIT_NONE, sizeof(day));
        MI_CpuFill8(hour, DATE_DIGIT_NONE, sizeof(hour));
        MI_CpuFill8(minute, DATE_DIGIT_NONE, sizeof(minute));
    }

    if (GetGameLanguage() == OS_LANGUAGE_JAPANESE)
    {
        MI_CpuCopy8(year, &characters[0], sizeof(year));
        characters[4] = DATE_DIGIT_SLASH;
        MI_CpuCopy8(month, &characters[5], sizeof(month));
        characters[7] = DATE_DIGIT_SLASH;
        MI_CpuCopy8(day, &characters[8], sizeof(day));
        characters[10] = DATE_DIGIT_SPACE_;
        MI_CpuCopy8(hour, &characters[11], sizeof(hour));
        characters[13] = DATE_DIGIT_COLON;
        MI_CpuCopy8(minute, &characters[14], sizeof(minute));
    }
    else if (GetGameLanguage() == OS_LANGUAGE_ENGLISH)
    {
        MI_CpuCopy8(month, &characters[0], sizeof(month));
        characters[2] = DATE_DIGIT_SLASH;
        MI_CpuCopy8(day, &characters[3], sizeof(day));
        characters[5] = DATE_DIGIT_SLASH;
        MI_CpuCopy8(year, &characters[6], sizeof(year));
        characters[10] = DATE_DIGIT_SPACE_;
        MI_CpuCopy8(hour, &characters[11], sizeof(hour));
        characters[13] = DATE_DIGIT_COLON;
        MI_CpuCopy8(minute, &characters[14], sizeof(minute));
    }
    else
    {
        MI_CpuCopy8(day, &characters[0], sizeof(day));
        characters[2] = DATE_DIGIT_SLASH;
        MI_CpuCopy8(month, &characters[3], sizeof(month));
        characters[5] = DATE_DIGIT_SLASH;
        MI_CpuCopy8(year, &characters[6], sizeof(year));
        characters[10] = DATE_DIGIT_SPACE_;
        MI_CpuCopy8(hour, &characters[11], sizeof(hour));
        characters[13] = DATE_DIGIT_COLON;
        MI_CpuCopy8(minute, &characters[14], sizeof(minute));
    }

    u16 x = 0;
    for (s32 i = 0; i < DATE_LENGTH; i++)
    {
        if (characters[i] != DATE_DIGIT_SPACE_)
            TimeAttackRecordsMenu__DrawDateCharacter(digitPixels->data, characters[i], pixels, x);
        x += DATE_DIGIT_SPACE;
    }

    TileCanvas__UploadAll(&work->canvasDate[page]);
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x4c
	mov r4, r0
	ldr r0, [r4, #0]
	str r1, [sp]
	ldr r0, [r0, #8]
	mov r1, #0xc
	str r2, [sp, #4]
	mov r5, r3
	bl FileUnknown__GetAOUFile
	bl GetBackgroundPixels
	mov r7, r0
	ldr r0, =0x000008C4
	add r0, r4, r0
	str r0, [sp, #0xc]
	mov r0, #0x30
	mul r0, r5
	ldr r1, [sp, #0xc]
	str r0, [sp, #0x10]
	add r0, r1, r0
	bl TileCanvas__Clear
	ldr r1, [sp, #0xc]
	ldr r0, [sp, #0x10]
	add r0, r1, r0
	bl TileCanvas__GetPixels
	str r0, [sp, #8]
	ldr r0, [sp]
	mov r1, #0
	mov r2, #0
	sub r0, r0, r1
	ldr r0, [sp, #4]
	sbc r0, r2
	blt _0217A042
	ldr r2, [sp]
	ldr r3, [sp, #4]
	add r0, sp, #0x2c
	add r1, sp, #0x20
	bl RTC_ConvertSecondToDateTime
	mov r1, #0xfa
	ldr r0, [sp, #0x2c]
	lsl r1, r1, #2
	bl _u32_div_f
	add r1, sp, #0x14
	strb r0, [r1, #8]
	mov r0, #0xfa
	ldrb r1, [r1, #8]
	lsl r0, r0, #2
	ldr r2, [sp, #0x2c]
	mul r0, r1
	sub r0, r2, r0
	mov r1, #0x64
	str r0, [sp, #0x2c]
	bl _u32_div_f
	add r1, sp, #0x14
	strb r0, [r1, #9]
	ldrb r1, [r1, #9]
	mov r0, #0x64
	ldr r2, [sp, #0x2c]
	mul r0, r1
	sub r0, r2, r0
	mov r1, #0xa
	str r0, [sp, #0x2c]
	bl _u32_div_f
	add r2, sp, #0x14
	strb r0, [r2, #0xa]
	ldrb r0, [r2, #0xa]
	ldr r4, [sp, #0x2c]
	mov r1, #0xa
	mov r3, r0
	mul r3, r1
	sub r3, r4, r3
	str r3, [sp, #0x2c]
	strb r3, [r2, #0xb]
	ldrb r0, [r2, #0xb]
	sub r0, r3, r0
	str r0, [sp, #0x2c]
	ldr r0, [sp, #0x30]
	bl _u32_div_f
	add r2, sp, #0x14
	strb r0, [r2, #6]
	ldrb r0, [r2, #6]
	ldr r4, [sp, #0x30]
	mov r1, #0xa
	mov r3, r0
	mul r3, r1
	sub r3, r4, r3
	str r3, [sp, #0x30]
	strb r3, [r2, #7]
	ldrb r0, [r2, #7]
	sub r0, r3, r0
	str r0, [sp, #0x30]
	ldr r0, [sp, #0x34]
	bl _u32_div_f
	add r2, sp, #0x14
	strb r0, [r2, #4]
	ldrb r0, [r2, #4]
	ldr r4, [sp, #0x34]
	mov r1, #0xa
	mov r3, r0
	mul r3, r1
	sub r3, r4, r3
	str r3, [sp, #0x34]
	strb r3, [r2, #5]
	ldrb r0, [r2, #5]
	sub r0, r3, r0
	str r0, [sp, #0x34]
	ldr r0, [sp, #0x20]
	bl _u32_div_f
	add r2, sp, #0x14
	strb r0, [r2, #2]
	ldrb r0, [r2, #2]
	ldr r4, [sp, #0x20]
	mov r1, #0xa
	mov r3, r0
	mul r3, r1
	sub r3, r4, r3
	str r3, [sp, #0x20]
	strb r3, [r2, #3]
	ldrb r0, [r2, #3]
	sub r0, r3, r0
	str r0, [sp, #0x20]
	ldr r0, [sp, #0x24]
	bl _u32_div_f
	add r1, sp, #0x14
	strb r0, [r1]
	ldrb r2, [r1, #0]
	mov r0, #0xa
	ldr r3, [sp, #0x24]
	mul r0, r2
	sub r2, r3, r0
	str r2, [sp, #0x24]
	strb r2, [r1, #1]
	ldrb r0, [r1, #1]
	sub r0, r2, r0
	str r0, [sp, #0x24]
	ldrb r0, [r1, #8]
	add r0, r0, #2
	strb r0, [r1, #8]
	b _0217A078
_0217A042:
	add r0, sp, #0x1c
	mov r1, #0xa
	mov r2, #4
	bl MI_CpuFill8
	add r0, sp, #0x18
	add r0, #2
	mov r1, #0xa
	mov r2, #2
	bl MI_CpuFill8
	add r0, sp, #0x18
	mov r1, #0xa
	mov r2, #2
	bl MI_CpuFill8
	add r0, sp, #0x14
	add r0, #2
	mov r1, #0xa
	mov r2, #2
	bl MI_CpuFill8
	add r0, sp, #0x14
	mov r1, #0xa
	mov r2, #2
	bl MI_CpuFill8
_0217A078:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _0217A0A2
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0217A08E:
	.hword _0217A09A - _0217A08E - 2
	.hword _0217A09A - _0217A08E - 2
	.hword _0217A09A - _0217A08E - 2
	.hword _0217A09A - _0217A08E - 2
	.hword _0217A09A - _0217A08E - 2
	.hword _0217A09A - _0217A08E - 2
_0217A09A:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	b _0217A0A4
_0217A0A2:
	mov r0, #1
_0217A0A4:
	cmp r0, #0
	bne _0217A0FE
	add r0, sp, #0x1c
	add r1, sp, #0x3c
	mov r2, #4
	bl MI_CpuCopy8
	mov r1, #0xb
	add r0, sp, #0x3c
	strb r1, [r0, #4]
	add r0, sp, #0x18
	add r1, sp, #0x40
	add r0, #2
	add r1, #1
	mov r2, #2
	bl MI_CpuCopy8
	mov r1, #0xb
	add r0, sp, #0x3c
	strb r1, [r0, #7]
	add r0, sp, #0x18
	add r1, sp, #0x44
	mov r2, #2
	bl MI_CpuCopy8
	mov r1, #0xff
	add r0, sp, #0x3c
	strb r1, [r0, #0xa]
	add r0, sp, #0x14
	add r1, sp, #0x44
	add r0, #2
	add r1, #3
	mov r2, #2
	bl MI_CpuCopy8
	mov r1, #0xc
	add r0, sp, #0x3c
	strb r1, [r0, #0xd]
	add r1, sp, #0x48
	add r0, sp, #0x14
	add r1, #2
	mov r2, #2
	bl MI_CpuCopy8
	b _0217A1D8
_0217A0FE:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _0217A128
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0217A114:
	.hword _0217A120 - _0217A114 - 2
	.hword _0217A120 - _0217A114 - 2
	.hword _0217A120 - _0217A114 - 2
	.hword _0217A120 - _0217A114 - 2
	.hword _0217A120 - _0217A114 - 2
	.hword _0217A120 - _0217A114 - 2
_0217A120:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	b _0217A12A
_0217A128:
	mov r0, #1
_0217A12A:
	cmp r0, #1
	add r0, sp, #0x18
	add r1, sp, #0x3c
	bne _0217A186
	add r0, #2
	mov r2, #2
	bl MI_CpuCopy8
	mov r1, #0xb
	add r0, sp, #0x3c
	strb r1, [r0, #2]
	add r1, sp, #0x3c
	add r0, sp, #0x18
	add r1, #3
	mov r2, #2
	bl MI_CpuCopy8
	mov r1, #0xb
	add r0, sp, #0x3c
	strb r1, [r0, #5]
	add r1, sp, #0x40
	add r0, sp, #0x1c
	add r1, #2
	mov r2, #4
	bl MI_CpuCopy8
	mov r1, #0xff
	add r0, sp, #0x3c
	strb r1, [r0, #0xa]
	add r0, sp, #0x14
	add r1, sp, #0x44
	add r0, #2
	add r1, #3
	mov r2, #2
	bl MI_CpuCopy8
	mov r1, #0xc
	add r0, sp, #0x3c
	strb r1, [r0, #0xd]
	add r1, sp, #0x48
	add r0, sp, #0x14
	add r1, #2
	mov r2, #2
	bl MI_CpuCopy8
	b _0217A1D8
_0217A186:
	mov r2, #2
	bl MI_CpuCopy8
	mov r1, #0xb
	add r0, sp, #0x3c
	strb r1, [r0, #2]
	add r0, sp, #0x18
	add r1, sp, #0x3c
	add r0, #2
	add r1, #3
	mov r2, #2
	bl MI_CpuCopy8
	mov r1, #0xb
	add r0, sp, #0x3c
	strb r1, [r0, #5]
	add r1, sp, #0x40
	add r0, sp, #0x1c
	add r1, #2
	mov r2, #4
	bl MI_CpuCopy8
	mov r1, #0xff
	add r0, sp, #0x3c
	strb r1, [r0, #0xa]
	add r0, sp, #0x14
	add r1, sp, #0x44
	add r0, #2
	add r1, #3
	mov r2, #2
	bl MI_CpuCopy8
	mov r1, #0xc
	add r0, sp, #0x3c
	strb r1, [r0, #0xd]
	add r1, sp, #0x48
	add r0, sp, #0x14
	add r1, #2
	mov r2, #2
	bl MI_CpuCopy8
_0217A1D8:
	mov r4, #0
	mov r6, r4
	add r5, sp, #0x3c
_0217A1DE:
	ldrb r1, [r5, #0]
	cmp r1, #0xff
	beq _0217A1EE
	ldr r2, [sp, #8]
	add r0, r7, #4
	mov r3, r4
	bl TimeAttackRecordsMenu__DrawDateCharacter
_0217A1EE:
	add r0, r4, #5
	lsl r0, r0, #0x10
	add r6, r6, #1
	lsr r4, r0, #0x10
	add r5, r5, #1
	cmp r6, #0x10
	blt _0217A1DE
	ldr r1, [sp, #0xc]
	ldr r0, [sp, #0x10]
	add r0, r1, r0
	bl TileCanvas__UploadAll
	add sp, #0x4c
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__DrawDateCharacter(const void *digits, u16 digit, void *pixels, u16 x)
{
#ifdef NON_MATCHING
    TilePixels__Copy(digits, DIGITS_WIDTH, digit * 8, 0, DATE_DIGIT_WIDTH, DATE_DIGIT_HEIGHT, pixels, DATE_WIDTH, x, DATE_TEXT_Y, 0);
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0x1c
	mov r4, r1
	mov r1, #6
	str r1, [sp]
	mov r1, #8
	str r1, [sp, #4]
	str r2, [sp, #8]
	mov r1, #0xb
	str r1, [sp, #0xc]
	str r3, [sp, #0x10]
	mov r1, #7
	lsl r2, r4, #0x13
	str r1, [sp, #0x14]
	mov r3, #0
	mov r1, #0xd
	lsr r2, r2, #0x10
	str r3, [sp, #0x18]
	bl TilePixels__Copy
	add sp, #0x1c
	pop {r3, r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__ClearDate(TimeAttackRecordsMenu *work, u16 page)
{
#ifdef NON_MATCHING
    TileCanvas__Clear(&work->canvasDate[page]);
    TileCanvas__UploadAll(&work->canvasDate[page]);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r2, =0x000008C4
	mov r5, r1
	add r4, r0, r2
	mov r0, #0x30
	mul r5, r0
	add r0, r4, r5
	bl TileCanvas__Clear
	add r0, r4, r5
	bl TileCanvas__UploadAll
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Writes the five best times. A time that isn't there is written with dashes, without its marks.
NONMATCH_FUNC void TimeAttackRecordsMenu__DrawTimes(TimeAttackRecordsMenu *work, const u16 *times, u16 page)
{
#ifdef NON_MATCHING
    u16 characters[TIME_LENGTH];
    u16 minutes, seconds, centiseconds;
    FontFile *font = work->font;

    u16 characterZero = GetFontCharacterFromUTF('0');
    u16 characterNone = GetFontCharacterFromUTF('-');
    characters[1]     = GetFontCharacterFromUTF('\'');
    characters[4]     = GetFontCharacterFromUTF('"');

    for (s32 i = 0; i < TIME_COUNT; i++)
    {
        TileCanvas *canvas = &work->canvasTimes[page][i];

        TileCanvas__Clear(canvas);
        void *pixels = TileCanvas__GetPixels(canvas);

        if (times[i] != NO_TIME)
        {
            AkUtilFrameToTime(times[i], &minutes, &seconds, &centiseconds);
            characters[0] = minutes;
            characters[2] = seconds / 10;
            seconds -= characters[2] * 10;
            characters[3] = seconds;
            characters[5] = centiseconds / 10;
            centiseconds -= characters[5] * 10;
            characters[6] = centiseconds;

            characters[0] += characterZero;
            characters[2] += characterZero;
            characters[3] += characterZero;
            characters[5] += characterZero;
            characters[6] += characterZero;
        }
        else
        {
            characters[0] = characters[2] = characters[3] = characters[5] = characters[6] = characterNone;
        }

        s16 x = TIMES_TEXT_X;
        for (s32 c = 0; c < TIME_LENGTH; c++)
        {
            x = FontFile__DrawCharacter(font, characters[c], 0, pixels, TIMES_WIDTH, TIMES_HEIGHT, x, 0, 0, FALSE, FALSE);
        }

        TileCanvas__UploadAll(canvas);
    }
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x44
	mov r4, r0
	mov r0, #2
	lsl r0, r0, #0xa
	ldr r7, [r4, r0]
	mov r0, #0x30
	str r1, [sp, #0x1c]
	mov r5, r2
	bl GetFontCharacterFromUTF
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x28]
	mov r0, #0x2d
	bl GetFontCharacterFromUTF
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x24]
	mov r0, #0x27
	bl GetFontCharacterFromUTF
	add r1, sp, #0x30
	strh r0, [r1, #8]
	mov r0, #0x22
	bl GetFontCharacterFromUTF
	add r1, sp, #0x30
	strh r0, [r1, #0xe]
	mov r0, #0
	str r0, [sp, #0x2c]
	ldr r0, =0x00000924
	add r1, r4, r0
	mov r0, #0xf0
	mul r0, r5
	add r0, r1, r0
	str r0, [sp, #0x20]
_0217A2A8:
	ldr r0, [sp, #0x20]
	bl TileCanvas__Clear
	ldr r0, [sp, #0x20]
	bl TileCanvas__GetPixels
	mov r6, r0
	ldr r0, [sp, #0x1c]
	ldr r1, =0x0000FFFF
	ldrh r0, [r0, #0]
	cmp r0, r1
	beq _0217A332
	add r2, sp, #0x30
	add r1, sp, #0x34
	add r2, #2
	add r3, sp, #0x30
	bl AkUtilFrameToTime
	add r0, sp, #0x30
	ldrh r1, [r0, #4]
	strh r1, [r0, #6]
	ldrh r0, [r0, #2]
	mov r1, #0xa
	bl _s32_div_f
	add r2, sp, #0x30
	strh r0, [r2, #0xa]
	ldrh r0, [r2, #0xa]
	ldrh r4, [r2, #2]
	mov r1, #0xa
	mov r3, r0
	mul r3, r1
	sub r0, r4, r3
	strh r0, [r2, #2]
	ldrh r0, [r2, #2]
	strh r0, [r2, #0xc]
	ldrh r0, [r2, #0]
	bl _s32_div_f
	add r1, sp, #0x30
	strh r0, [r1, #0x10]
	ldrh r0, [r1, #0x10]
	mov r2, #0xa
	ldrh r3, [r1, #0]
	mul r2, r0
	sub r2, r3, r2
	strh r2, [r1]
	ldrh r2, [r1, #0]
	strh r2, [r1, #0x12]
	ldrh r3, [r1, #6]
	ldr r2, [sp, #0x28]
	add r2, r3, r2
	strh r2, [r1, #6]
	ldrh r3, [r1, #0xa]
	ldr r2, [sp, #0x28]
	add r2, r3, r2
	strh r2, [r1, #0xa]
	ldrh r3, [r1, #0xc]
	ldr r2, [sp, #0x28]
	add r2, r3, r2
	strh r2, [r1, #0xc]
	ldr r2, [sp, #0x28]
	add r0, r0, r2
	strh r0, [r1, #0x10]
	ldrh r2, [r1, #0x12]
	ldr r0, [sp, #0x28]
	add r0, r2, r0
	strh r0, [r1, #0x12]
	b _0217A342
_0217A332:
	ldr r0, [sp, #0x24]
	add r1, sp, #0x30
	strh r0, [r1, #0x12]
	ldrh r0, [r1, #0x12]
	strh r0, [r1, #0x10]
	strh r0, [r1, #0xc]
	strh r0, [r1, #0xa]
	strh r0, [r1, #6]
_0217A342:
	add r5, sp, #0x34
	mov r0, #0x10
	mov r4, #0
	add r5, #2
_0217A34A:
	mov r1, #0xa
	str r1, [sp]
	mov r1, #2
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	ldrh r1, [r5, #0]
	mov r0, r7
	mov r2, #0
	mov r3, r6
	bl FontFile__DrawCharacter
	add r4, r4, #1
	add r5, r5, #2
	cmp r4, #7
	blt _0217A34A
	ldr r0, [sp, #0x20]
	bl TileCanvas__UploadAll
	ldr r0, [sp, #0x20]
	add r0, #0x30
	str r0, [sp, #0x20]
	ldr r0, [sp, #0x1c]
	add r0, r0, #2
	str r0, [sp, #0x1c]
	ldr r0, [sp, #0x2c]
	add r0, r0, #1
	str r0, [sp, #0x2c]
	cmp r0, #5
	blt _0217A2A8
	add sp, #0x44
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__ClearTimes(TimeAttackRecordsMenu *work, u16 page)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < TIME_COUNT; i++)
    {
        TileCanvas__Clear(&work->canvasTimes[page][i]);
        TileCanvas__UploadAll(&work->canvasTimes[page][i]);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r2, =0x00000924
	mov r4, #0
	add r2, r0, r2
	mov r0, #0xf0
	mul r0, r1
	add r5, r2, r0
_0217A3AA:
	mov r0, r5
	bl TileCanvas__Clear
	mov r0, r5
	bl TileCanvas__UploadAll
	add r4, r4, #1
	add r5, #0x30
	cmp r4, #5
	blt _0217A3AA
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Puts the frame of a stage on a page, in the colors of its zone and of who has the record.
NONMATCH_FUNC void TimeAttackRecordsMenu__DrawStageBackground(TimeAttackRecordsMenu *work, u16 page, u16 stage, u16 character)
{
#ifdef NON_MATCHING
    if (character >= CHARACTER_COUNT)
        character = CHARACTER_COUNT;

    if (stage >= STAGE_COUNT)
    {
        Mappings__LoadUnknown(work->mappingsEmpty, 0, 0, BG_DISPLAY_FULL_WIDTH, FALSE, MAPPINGS_MODE_TEXT_512x256_A, 0, 8, GetPageMappingsX(page), 0, BG_DISPLAY_FULL_WIDTH,
                              BG_DISPLAY_SINGLE_HEIGHT);
        return;
    }

    SetPaletteAnimationTarget(&work->aniPalette, PALETTE_MODE_SPRITE, VRAMKEY_TO_KEY(HW_BG_PLTT + GetPagePalette(page)));

    SetPaletteAnimation(&work->aniPalette, TimeAttackRecordsMenu__stagePaletteAnims[stage]);
    AnimatePalette(&work->aniPalette);
    DrawAnimatedPalette(&work->aniPalette);

    SetPaletteAnimation(&work->aniPalette, PALETTE_ANI_CHARACTER + character);
    AnimatePalette(&work->aniPalette);
    DrawAnimatedPalette(&work->aniPalette);

    Mappings__LoadUnknown(work->mappingsStage[page], 0, 0, BG_DISPLAY_FULL_WIDTH, FALSE, MAPPINGS_MODE_TEXT_512x256_A, 0, 8, GetPageMappingsX(page), 0, BG_DISPLAY_FULL_WIDTH,
                          BG_DISPLAY_SINGLE_HEIGHT);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x20
	mov r7, r3
	mov r5, r0
	mov r4, r1
	mov r6, r2
	cmp r7, #2
	blo _0217A3D6
	mov r7, #2
_0217A3D6:
	cmp r6, #0x2e
	blo _0217A410
	cmp r4, #0
	bne _0217A3E2
	mov r2, #0
	b _0217A3E4
_0217A3E2:
	mov r2, #0x20
_0217A3E4:
	mov r1, #0
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	str r1, [sp, #8]
	mov r0, #8
	str r0, [sp, #0xc]
	lsl r0, r2, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x10]
	str r1, [sp, #0x14]
	mov r3, #0x20
	str r3, [sp, #0x18]
	mov r0, #0x18
	str r0, [sp, #0x1c]
	ldr r0, =0x00000B44
	mov r2, r1
	ldr r0, [r5, r0]
	bl Mappings__LoadUnknown
	add sp, #0x20
	pop {r3, r4, r5, r6, r7, pc}
_0217A410:
	cmp r4, #0
	bne _0217A418
	mov r3, #0
	b _0217A41A
_0217A418:
	mov r3, #0x20
_0217A41A:
	ldr r0, =0x00000718
	mov r2, #5
	lsl r2, r2, #0x18
	add r0, r5, r0
	mov r1, #0
	add r2, r3, r2
	bl SetPaletteAnimationTarget
	ldr r1, =TimeAttackRecordsMenu__stagePaletteAnims
	ldr r0, =0x00000718
	ldrb r1, [r1, r6]
	add r0, r5, r0
	bl SetPaletteAnimation
	ldr r0, =0x00000718
	add r0, r5, r0
	bl AnimatePalette
	ldr r0, =0x00000718
	add r0, r5, r0
	bl DrawAnimatedPalette
	ldr r0, =0x00000718
	add r7, #0xa
	lsl r1, r7, #0x10
	add r0, r5, r0
	lsr r1, r1, #0x10
	bl SetPaletteAnimation
	ldr r0, =0x00000718
	add r0, r5, r0
	bl AnimatePalette
	ldr r0, =0x00000718
	add r0, r5, r0
	bl DrawAnimatedPalette
	cmp r4, #0
	bne _0217A46C
	mov r2, #0
	b _0217A46E
_0217A46C:
	mov r2, #0x20
_0217A46E:
	mov r1, #0
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	str r1, [sp, #8]
	mov r0, #8
	str r0, [sp, #0xc]
	lsl r0, r2, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x10]
	str r1, [sp, #0x14]
	mov r3, #0x20
	str r3, [sp, #0x18]
	mov r0, #0x18
	str r0, [sp, #0x1c]
	lsl r0, r4, #2
	add r2, r5, r0
	ldr r0, =0x00000B48
	ldr r0, [r2, r0]
	mov r2, r1
	bl Mappings__LoadUnknown
	add sp, #0x20
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The same in the other engine, for the times of a character.
NONMATCH_FUNC void TimeAttackRecordsMenu__DrawTimesBackground(TimeAttackRecordsMenu *work, u16 page, u16 character)
{
#ifdef NON_MATCHING
    if (character >= CHARACTER_COUNT)
    {
        Mappings__LoadUnknown(work->mappingsEmpty, 0, 0, BG_DISPLAY_FULL_WIDTH, FALSE, MAPPINGS_MODE_TEXT_512x256_B, 0, 8, GetPageMappingsX(page), 0, BG_DISPLAY_FULL_WIDTH,
                              BG_DISPLAY_SINGLE_HEIGHT);
        return;
    }

    TimeAttackRecordsMenu__SetTimesPalette(work, page, character);

    Mappings__LoadUnknown(work->mappingsTimes[page], 0, 0, BG_DISPLAY_FULL_WIDTH, FALSE, MAPPINGS_MODE_TEXT_512x256_B, 0, 8, GetPageMappingsX(page), 0, BG_DISPLAY_FULL_WIDTH,
                          BG_DISPLAY_SINGLE_HEIGHT);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #0x20
	mov r5, r0
	mov r4, r1
	cmp r2, #2
	blo _0217A4F2
	cmp r4, #0
	bne _0217A4C4
	mov r2, #0
	b _0217A4C6
_0217A4C4:
	mov r2, #0x20
_0217A4C6:
	mov r1, #0
	str r1, [sp]
	mov r0, #0xd
	str r0, [sp, #4]
	str r1, [sp, #8]
	mov r0, #8
	str r0, [sp, #0xc]
	lsl r0, r2, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x10]
	str r1, [sp, #0x14]
	mov r3, #0x20
	str r3, [sp, #0x18]
	mov r0, #0x18
	str r0, [sp, #0x1c]
	ldr r0, =0x00000B44
	mov r2, r1
	ldr r0, [r5, r0]
	bl Mappings__LoadUnknown
	add sp, #0x20
	pop {r3, r4, r5, pc}
_0217A4F2:
	bl TimeAttackRecordsMenu__SetTimesPalette
	cmp r4, #0
	bne _0217A4FE
	mov r2, #0
	b _0217A500
_0217A4FE:
	mov r2, #0x20
_0217A500:
	mov r1, #0
	str r1, [sp]
	mov r0, #0xd
	str r0, [sp, #4]
	str r1, [sp, #8]
	mov r0, #8
	str r0, [sp, #0xc]
	lsl r0, r2, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x10]
	str r1, [sp, #0x14]
	mov r3, #0x20
	str r3, [sp, #0x18]
	mov r0, #0x18
	str r0, [sp, #0x1c]
	lsl r0, r4, #2
	add r2, r5, r0
	mov r0, #0xb5
	lsl r0, r0, #4
	ldr r0, [r2, r0]
	mov r2, r1
	bl Mappings__LoadUnknown
	add sp, #0x20
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__SetTimesPalette(TimeAttackRecordsMenu *work, u16 page, u16 character)
{
#ifdef NON_MATCHING
    if (character >= CHARACTER_COUNT)
        character = CHARACTER_SONIC;

    SetPaletteAnimationTarget(&work->aniPalette, PALETTE_MODE_SPRITE, VRAMKEY_TO_KEY(HW_DB_BG_PLTT + GetPagePalette(page)));
    SetPaletteAnimation(&work->aniPalette, PALETTE_ANI_TIMES + character);
    AnimatePalette(&work->aniPalette);
    DrawAnimatedPalette(&work->aniPalette);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r4, r2
	mov r5, r0
	cmp r4, #2
	blo _0217A544
	mov r4, #0
_0217A544:
	cmp r1, #0
	bne _0217A54C
	mov r3, #0
	b _0217A54E
_0217A54C:
	mov r3, #0x20
_0217A54E:
	ldr r0, =0x00000718
	ldr r2, =0x05000400
	add r0, r5, r0
	mov r1, #0
	add r2, r3, r2
	bl SetPaletteAnimationTarget
	ldr r0, =0x00000718
	add r4, #0xd
	lsl r1, r4, #0x10
	add r0, r5, r0
	lsr r1, r1, #0x10
	bl SetPaletteAnimation
	ldr r0, =0x00000718
	add r0, r5, r0
	bl AnimatePalette
	ldr r0, =0x00000718
	add r0, r5, r0
	bl DrawAnimatedPalette
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__EnableArrows(TimeAttackRecordsMenu *work, BOOL enabled)
{
#ifdef NON_MATCHING
    if (work->arrows.enabled == enabled)
        return;

    work->arrows.enabled = enabled;
    if (enabled)
    {
        work->arrows.left.responseFlags &= ~TOUCHAREA_RESPONSE_DISABLED;
        work->arrows.right.responseFlags &= ~TOUCHAREA_RESPONSE_DISABLED;
        TouchField__ResetArea(&work->arrows.left);
        TouchField__ResetArea(&work->arrows.right);
        AnimatorSprite__SetAnimation(&work->sprites[SPRITE_ARROW], ANI_ARROW);
    }
    else
    {
        TouchField__ResetArea(&work->arrows.left);
        TouchField__ResetArea(&work->arrows.right);
        work->arrows.left.responseFlags |= TOUCHAREA_RESPONSE_DISABLED;
        work->arrows.right.responseFlags |= TOUCHAREA_RESPONSE_DISABLED;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =0x00000738
	ldr r2, [r4, r0]
	cmp r2, r1
	beq _0217A5FA
	str r1, [r4, r0]
	cmp r1, #0
	beq _0217A5D2
	mov r1, r0
	add r1, #0x18
	ldr r3, [r4, r1]
	mov r2, #0x40
	mov r1, r0
	bic r3, r2
	add r1, #0x18
	str r3, [r4, r1]
	mov r1, r0
	add r1, #0x50
	ldr r3, [r4, r1]
	mov r1, r0
	add r0, r0, #4
	bic r3, r2
	add r1, #0x50
	add r0, r4, r0
	str r3, [r4, r1]
	bl TouchField__ResetArea
	ldr r0, =0x00000774
	add r0, r4, r0
	bl TouchField__ResetArea
	mov r0, #0x65
	lsl r0, r0, #4
	add r0, r4, r0
	mov r1, #0x25
	bl AnimatorSprite__SetAnimation
	pop {r4, pc}
_0217A5D2:
	add r0, r0, #4
	add r0, r4, r0
	bl TouchField__ResetArea
	ldr r0, =0x00000774
	add r0, r4, r0
	bl TouchField__ResetArea
	mov r2, #0x75
	lsl r2, r2, #4
	ldr r0, [r4, r2]
	mov r1, #0x40
	orr r0, r1
	str r0, [r4, r2]
	mov r0, r2
	add r0, #0x38
	ldr r0, [r4, r0]
	add r2, #0x38
	orr r0, r1
	str r0, [r4, r2]
_0217A5FA:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC BOOL TimeAttackRecordsMenu__IsLeftArrowTouched(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    if (!work->arrows.enabled)
        return FALSE;

    return (work->arrows.left.responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) != 0;
#else
    // clang-format off
	ldr r1, =0x00000738
	ldr r2, [r0, r1]
	cmp r2, #0
	bne _0217A610
	mov r0, #0
	bx lr
_0217A610:
	add r1, #0x18
	ldr r1, [r0, r1]
	mov r0, #1
	lsl r0, r0, #0x16
	tst r0, r1
	beq _0217A620
	mov r0, #1
	bx lr
_0217A620:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC BOOL TimeAttackRecordsMenu__IsRightArrowTouched(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    if (!work->arrows.enabled)
        return FALSE;

    return (work->arrows.right.responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) != 0;
#else
    // clang-format off
	ldr r1, =0x00000738
	ldr r2, [r0, r1]
	cmp r2, #0
	bne _0217A634
	mov r0, #0
	bx lr
_0217A634:
	add r1, #0x50
	ldr r1, [r0, r1]
	mov r0, #1
	lsl r0, r0, #0x16
	tst r0, r1
	beq _0217A644
	mov r0, #1
	bx lr
_0217A644:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__DrawArrows(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    if (!work->arrows.enabled)
        return;

    AnimatorSprite *aniArrow = &work->sprites[SPRITE_ARROW];
    aniArrow->flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
    AnimatorSprite__ProcessAnimation(aniArrow, NULL, NULL);

    aniArrow->flags &= ~ANIMATOR_FLAG_FLIP_X;
    aniArrow->pos.x = ARROW_SPRITE_LEFT_X;
    aniArrow->pos.y = ARROW_SPRITE_Y;
    AnimatorSprite__DrawFrame(aniArrow);

    aniArrow->flags |= ANIMATOR_FLAG_FLIP_X;
    aniArrow->pos.x = ARROW_SPRITE_RIGHT_X;
    aniArrow->pos.y = ARROW_SPRITE_Y;
    AnimatorSprite__DrawFrame(aniArrow);
#else
    // clang-format off
	push {r4, lr}
	ldr r1, =0x00000738
	ldr r2, [r0, r1]
	cmp r2, #0
	beq _0217A698
	sub r1, #0xe8
	add r4, r0, r1
	ldr r1, [r4, #0x3c]
	mov r0, #4
	orr r0, r1
	mov r1, #0
	str r0, [r4, #0x3c]
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, [r4, #0x3c]
	mov r0, #0x80
	bic r1, r0
	str r1, [r4, #0x3c]
	mov r0, #0x10
	strh r0, [r4, #8]
	mov r0, #0x60
	strh r0, [r4, #0xa]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	ldr r1, [r4, #0x3c]
	mov r0, #0x80
	orr r0, r1
	str r0, [r4, #0x3c]
	mov r0, #0xf0
	strh r0, [r4, #8]
	mov r0, #0x60
	strh r0, [r4, #0xa]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
_0217A698:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__EnableLeaderboardButton(TimeAttackRecordsMenu *work, BOOL enabled)
{
#ifdef NON_MATCHING
    if (work->leaderboardButton.enabled == enabled)
        return;

    work->leaderboardButton.enabled = enabled;
    if (enabled)
    {
        work->leaderboardButton.touchArea.responseFlags &= ~TOUCHAREA_RESPONSE_DISABLED;
        TouchField__ResetArea(&work->leaderboardButton.touchArea);
    }
    else
    {
        TouchField__ResetArea(&work->leaderboardButton.touchArea);
        work->leaderboardButton.touchArea.responseFlags |= TOUCHAREA_RESPONSE_DISABLED;
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r2, =0x000007AC
	mov r4, r0
	ldr r0, [r4, r2]
	cmp r0, r1
	beq _0217A6DE
	str r1, [r4, r2]
	cmp r1, #0
	beq _0217A6CC
	mov r0, r2
	add r0, #0x18
	ldr r1, [r4, r0]
	mov r0, #0x40
	bic r1, r0
	mov r0, r2
	add r0, #0x18
	str r1, [r4, r0]
	add r0, r2, #4
	add r0, r4, r0
	bl TouchField__ResetArea
	pop {r4, pc}
_0217A6CC:
	add r0, r2, #4
	add r0, r4, r0
	bl TouchField__ResetArea
	ldr r1, =0x000007C4
	mov r0, #0x40
	ldr r2, [r4, r1]
	orr r0, r2
	str r0, [r4, r1]
_0217A6DE:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC BOOL TimeAttackRecordsMenu__IsLeaderboardButtonChosen(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    if (!work->leaderboardButton.enabled)
        return FALSE;

    return (work->leaderboardButton.touchArea.responseFlags & TOUCHAREA_RESPONSE_40000) != 0;
#else
    // clang-format off
	ldr r1, =0x000007AC
	ldr r2, [r0, r1]
	cmp r2, #0
	bne _0217A6F4
	mov r0, #0
	bx lr
_0217A6F4:
	add r1, #0x18
	ldr r1, [r0, r1]
	mov r0, #1
	lsl r0, r0, #0x12
	tst r0, r1
	beq _0217A704
	mov r0, #1
	bx lr
_0217A704:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__DrawLeaderboardButton(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    if (!work->leaderboardButton.enabled)
        return;

    AnimatorSprite *aniButton = &work->sprites[SPRITE_LEADERBOARD_BUTTON];

    u16 anim;
    if ((work->leaderboardButton.touchArea.responseFlags & TOUCHAREA_RESPONSE_CHECK_RECT2) == 0
        && (work->leaderboardButton.touchArea.responseFlags & TOUCHAREA_RESPONSE_IN_BOUNDS) != 0)
        anim = TEXT_ANI_LEADERBOARD_BUTTON_HELD;
    else
        anim = TEXT_ANI_LEADERBOARD_BUTTON;

    if (aniButton->animID != anim)
        AnimatorSprite__SetAnimation(aniButton, anim);

    AnimatorSprite__ProcessAnimation(aniButton, NULL, NULL);
    aniButton->pos.x = LEADERBOARD_BUTTON_X;
    aniButton->pos.y = LEADERBOARD_BUTTON_Y;
    AnimatorSprite__DrawFrame(aniButton);
#else
    // clang-format off
	push {r4, lr}
	ldr r2, =0x000007AC
	ldr r1, [r0, r2]
	cmp r1, #0
	beq _0217A75A
	mov r1, r2
	sub r1, #0xf8
	add r4, r0, r1
	mov r1, r2
	add r1, #0x18
	ldr r1, [r0, r1]
	add r2, #0x54
	mov r0, r1
	tst r0, r2
	bne _0217A734
	mov r0, #0x10
	tst r0, r1
	beq _0217A734
	mov r1, #0x17
	b _0217A736
_0217A734:
	mov r1, #0x16
_0217A736:
	ldrh r0, [r4, #0xc]
	cmp r0, r1
	beq _0217A742
	mov r0, r4
	bl AnimatorSprite__SetAnimation
_0217A742:
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x40
	strh r0, [r4, #8]
	mov r0, #0xa8
	strh r0, [r4, #0xa]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
_0217A75A:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC BOOL TimeAttackRecordsMenu__IsSonicTabTouched(void)
{
#ifdef NON_MATCHING
    return IsTabTouched(TAB_SONIC_X);
#else
    // clang-format off
	push {r3, lr}
	bl IsTouchInputEnabled
	cmp r0, #0
	beq _0217A778
	ldr r0, =touchInput
	ldrh r1, [r0, #0x12]
	mov r0, #4
	tst r0, r1
	beq _0217A778
	mov r0, #1
	b _0217A77A
_0217A778:
	mov r0, #0
_0217A77A:
	cmp r0, #0
	bne _0217A782
	mov r0, #0
	pop {r3, pc}
_0217A782:
	ldr r0, =touchInput
	ldrh r1, [r0, #0x1e]
	ldrh r0, [r0, #0x1c]
	sub r0, #0x50
	cmp r0, #0x50
	bhs _0217A798
	sub r1, #0x88
	cmp r1, #0x18
	bhs _0217A798
	mov r0, #1
	pop {r3, pc}
_0217A798:
	mov r0, #0
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC BOOL TimeAttackRecordsMenu__IsBlazeTabTouched(void)
{
#ifdef NON_MATCHING
    return IsTabTouched(TAB_BLAZE_X);
#else
    // clang-format off
	push {r3, lr}
	bl IsTouchInputEnabled
	cmp r0, #0
	beq _0217A7B8
	ldr r0, =touchInput
	ldrh r1, [r0, #0x12]
	mov r0, #4
	tst r0, r1
	beq _0217A7B8
	mov r0, #1
	b _0217A7BA
_0217A7B8:
	mov r0, #0
_0217A7BA:
	cmp r0, #0
	bne _0217A7C2
	mov r0, #0
	pop {r3, pc}
_0217A7C2:
	ldr r0, =touchInput
	ldrh r1, [r0, #0x1e]
	ldrh r0, [r0, #0x1c]
	sub r0, #0xa0
	cmp r0, #0x50
	bhs _0217A7D8
	sub r1, #0x88
	cmp r1, #0x18
	bhs _0217A7D8
	mov r0, #1
	pop {r3, pc}
_0217A7D8:
	mov r0, #0
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRecordsMenu__EnableBackButton(BOOL enabled)
{
#ifdef NON_MATCHING
    if (enabled)
        TimeAttackMenu__SetBackButtonCallback(TimeAttackRecordsMenu__TouchCallback_BackButton, NULL);
    else
        TimeAttackMenu__SetBackButtonCallback(NULL, NULL);
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #0
	beq _0217A7F0
	ldr r0, =TimeAttackRecordsMenu__TouchCallback_BackButton
	mov r1, #0
	bl TimeAttackMenu__SetBackButtonCallback
	pop {r3, pc}
_0217A7F0:
	mov r0, #0
	mov r1, r0
	bl TimeAttackMenu__SetBackButtonCallback
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC BOOL TimeAttackRecordsMenu__IsBackButtonChosen(void)
{
#ifdef NON_MATCHING
    return (TimeAttackMenu__GetBackButtonFlags() & TOUCHAREA_RESPONSE_40000) != 0;
#else
    // clang-format off
	push {r3, lr}
	bl TimeAttackMenu__GetBackButtonFlags
	mov r1, #1
	lsl r1, r1, #0x12
	tst r0, r1
	beq _0217A812
	mov r0, #1
	pop {r3, pc}
_0217A812:
	mov r0, #0
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The back button is drawn as long as it has a callback: what it does is seen in its flags.
NONMATCH_FUNC void TimeAttackRecordsMenu__TouchCallback_BackButton(void *context)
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
// Lists the stages with a page: the ones cleared, or the first if there is none.
NONMATCH_FUNC void TimeAttackRecordsMenu__InitStages(TimeAttackRecordsMenu *work)
{
#ifdef NON_MATCHING
    work->stageCount = 0;

    for (s32 i = 0; i < STAGE_COUNT; i++)
    {
        if (i == SAVE_STAGE_DEEP_CORE)
            continue;

        BOOL cleared;
        if (i >= SAVE_STAGE_VS1 && i <= SAVE_STAGE_VS4)
            cleared = FALSE;
        else
            cleared = MenuHelpers__CheckStageCleared(MenuHelpers__GetStageIDForTimeAttackRecordsMenu(i), FALSE, TRUE);

        if (cleared)
        {
            work->stages[work->stageCount] = i;
            work->stageCount++;
        }
    }

    if (work->stageCount == 0)
    {
        work->stages[0]  = 0;
        work->stageCount = 1;
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r5, r0
	mov r4, #0
	mov r6, r5
	strh r4, [r5, #8]
	mov r7, r4
	add r6, #8
_0217A82A:
	cmp r4, #0x16
	beq _0217A85A
	cmp r4, #0x27
	blt _0217A83A
	cmp r4, #0x2a
	bgt _0217A83A
	mov r0, r7
	b _0217A848
_0217A83A:
	mov r0, r4
	bl MenuHelpers__GetStageIDForTimeAttackRecordsMenu
	mov r1, #0
	mov r2, #1
	bl MenuHelpers__CheckStageCleared
_0217A848:
	cmp r0, #0
	beq _0217A85A
	ldrh r0, [r5, #8]
	lsl r0, r0, #1
	add r0, r5, r0
	strh r4, [r0, #0xa]
	ldrh r0, [r6, #0]
	add r0, r0, #1
	strh r0, [r6]
_0217A85A:
	add r4, r4, #1
	cmp r4, #0x2e
	blt _0217A82A
	ldrh r0, [r5, #8]
	cmp r0, #0
	bne _0217A86E
	mov r0, #0
	strh r0, [r5, #0xa]
	mov r0, #1
_0217A86C:
	strh r0, [r5, #8]
_0217A86E:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Whose the best time of a stage is.
NONMATCH_FUNC u16 TimeAttackRecordsMenu__GetLastUsedCharacter(u16 stage)
{
#ifdef NON_MATCHING
    return SaveGame__Block4__GetLastUsedCharacter(stage);
#else
    // clang-format off
	ldr r3, =SaveGame__Block4__GetLastUsedCharacter
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The name of who made the best time: always the player's. NULL without a time.
NONMATCH_FUNC const char16 *TimeAttackRecordsMenu__GetName(u16 stage, u16 *length)
{
#ifdef NON_MATCHING
    *length = SaveGame__GetPlayerNameLength(&saveGame.system);

    if (TimeAttackRecordsMenu__GetBestTime(stage) == NO_TIME)
        return NULL;

    return saveGame.system.name.text;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =saveGame
	mov r4, r1
	bl SaveGame__GetPlayerNameLength
	strh r0, [r4]
	mov r0, r5
	bl TimeAttackRecordsMenu__GetBestTime
	ldr r1, =0x0000FFFF
	cmp r0, r1
	bne _0217A896
	mov r0, #0
	pop {r3, r4, r5, pc}
_0217A896:
	ldr r0, =saveGame
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC u32 TimeAttackRecordsMenu__GetBestTime(u16 stage)
{
#ifdef NON_MATCHING
    u32 character = TimeAttackRecordsMenu__GetLastUsedCharacter(stage);
    if (character >= CHARACTER_COUNT)
        return NO_TIME;

    return SaveGame__GetTimeAttackRecord(&saveGame.timeAttack, character, stage, 1);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	lsl r0, r4, #0x10
	lsr r0, r0, #0x10
	bl TimeAttackRecordsMenu__GetLastUsedCharacter
	mov r1, r0
	cmp r1, #2
	blo _0217A8BA
	ldr r0, =0x0000FFFF
	pop {r4, pc}
_0217A8BA:
	lsl r1, r1, #0x18
	ldr r0, =saveGame+0x00000898
	lsr r1, r1, #0x18
	mov r2, r4
	mov r3, #1
	bl SaveGame__GetTimeAttackRecord
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// When the best time was made.
NONMATCH_FUNC s64 TimeAttackRecordsMenu__GetBestTimeDate(u16 stage)
{
#ifdef NON_MATCHING
    return SaveGame__GetTimeFromTimeAttackRecord(stage);
#else
    // clang-format off
	ldr r3, =SaveGame__GetTimeFromTimeAttackRecord
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// One of the five times of a character, by its place from 0.
NONMATCH_FUNC u16 TimeAttackRecordsMenu__GetTime(u16 stage, u16 place, u16 character)
{
#ifdef NON_MATCHING
    const struct SaveTimeAttackRecord *record;
    if (character == CHARACTER_SONIC)
        record = &saveGame.timeAttack.records[CHARACTER_SONIC][stage];
    else
        record = &saveGame.timeAttack.records[CHARACTER_BLAZE][stage];

    u16 time = record->times[place];
    if (time == 0)
        time = NO_TIME;

    return time;
#else
    // clang-format off
	cmp r2, #0
	bne _0217A8E8
	mov r2, #0xa
	mul r2, r0
	ldr r0, =saveGame+0x00000898
	b _0217A8EE
_0217A8E8:
	mov r2, #0xa
	mul r2, r0
	ldr r0, =saveGame+0x00000A64
_0217A8EE:
	lsl r1, r1, #1
	add r0, r0, r2
	ldrh r0, [r1, r0]
	cmp r0, #0
	bne _0217A8FA
	ldr r0, =0x0000FFFF
_0217A8FA:
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC BOOL TimeAttackRecordsMenu__IsBlazeUnlocked(void)
{
#ifdef NON_MATCHING
    return SaveGame__GetSystemGameProgress() >= SAVE_PROGRESS_16;
#else
    // clang-format off
	push {r3, lr}
	bl SaveGame__GetSystemGameProgress
	cmp r0, #0x10
	blt _0217A916
	mov r0, #1
	pop {r3, pc}
_0217A916:
	mov r0, #0
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Whether a stage has a leaderboard, the first two acts of each zone have it, and a time to send to it.
NONMATCH_FUNC BOOL TimeAttackRecordsMenu__HasLeaderboard(u16 stage)
{
#ifdef NON_MATCHING
    switch (stage)
    {
        case 0:
        case 1:
        case 3:
        case 4:
        case 6:
        case 7:
        case 9:
        case 10:
        case 12:
        case 13:
        case 15:
        case 16:
        case 18:
        case 19:
            if (TimeAttackRecordsMenu__GetBestTime(stage) != NO_TIME)
                return TRUE;
            break;
    }

    return FALSE;
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #0x13
	bhi _0217A964
	add r1, r0, r0
	add r1, pc
	ldrh r1, [r1, #6]
	lsl r1, r1, #0x10
	asr r1, r1, #0x10
	add pc, r1
_0217A92E:
	.hword _0217A956 - _0217A92E - 2
	.hword _0217A956 - _0217A92E - 2
	.hword _0217A964 - _0217A92E - 2
	.hword _0217A956 - _0217A92E - 2
	.hword _0217A956 - _0217A92E - 2
	.hword _0217A964 - _0217A92E - 2
	.hword _0217A956 - _0217A92E - 2
	.hword _0217A956 - _0217A92E - 2
	.hword _0217A964 - _0217A92E - 2
	.hword _0217A956 - _0217A92E - 2
	.hword _0217A956 - _0217A92E - 2
	.hword _0217A964 - _0217A92E - 2
	.hword _0217A956 - _0217A92E - 2
	.hword _0217A956 - _0217A92E - 2
	.hword _0217A964 - _0217A92E - 2
	.hword _0217A956 - _0217A92E - 2
	.hword _0217A956 - _0217A92E - 2
	.hword _0217A964 - _0217A92E - 2
	.hword _0217A956 - _0217A92E - 2
	.hword _0217A956 - _0217A92E - 2
_0217A956:
	bl TimeAttackRecordsMenu__GetBestTime
	ldr r1, =0x0000FFFF
	cmp r0, r1
	beq _0217A964
	mov r0, #1
	pop {r3, pc}
_0217A964:
	mov r0, #0
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The number of a stage's leaderboard: the leaderboards don't count the bosses.
NONMATCH_FUNC u16 TimeAttackRecordsMenu__GetLeaderboardID(u16 stage)
{
#ifdef NON_MATCHING
    switch (stage)
    {
        case 0:
            return 0;
        case 1:
            return 1;
        case 3:
            return 2;
        case 4:
            return 3;
        case 6:
            return 4;
        case 7:
            return 5;
        case 9:
            return 6;
        case 10:
            return 7;
        case 12:
            return 8;
        case 13:
            return 9;
        case 15:
            return 10;
        case 16:
            return 11;
        case 18:
            return 12;
        case 19:
            return 13;
        default:
            return 0;
    }
#else
    // clang-format off
	cmp r0, #0x13
	bhi _0217A9DC
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0217A97C:
	.hword _0217A9A4 - _0217A97C - 2
	.hword _0217A9A8 - _0217A97C - 2
	.hword _0217A9DC - _0217A97C - 2
	.hword _0217A9AC - _0217A97C - 2
	.hword _0217A9B0 - _0217A97C - 2
	.hword _0217A9DC - _0217A97C - 2
	.hword _0217A9B4 - _0217A97C - 2
	.hword _0217A9B8 - _0217A97C - 2
	.hword _0217A9DC - _0217A97C - 2
	.hword _0217A9BC - _0217A97C - 2
	.hword _0217A9C0 - _0217A97C - 2
	.hword _0217A9DC - _0217A97C - 2
	.hword _0217A9C4 - _0217A97C - 2
	.hword _0217A9C8 - _0217A97C - 2
	.hword _0217A9DC - _0217A97C - 2
	.hword _0217A9CC - _0217A97C - 2
	.hword _0217A9D0 - _0217A97C - 2
	.hword _0217A9DC - _0217A97C - 2
	.hword _0217A9D4 - _0217A97C - 2
	.hword _0217A9D8 - _0217A97C - 2
_0217A9A4:
	mov r0, #0
	bx lr
_0217A9A8:
	mov r0, #1
	bx lr
_0217A9AC:
	mov r0, #2
	bx lr
_0217A9B0:
	mov r0, #3
	bx lr
_0217A9B4:
	mov r0, #4
	bx lr
_0217A9B8:
	mov r0, #5
	bx lr
_0217A9BC:
	mov r0, #6
	bx lr
_0217A9C0:
	mov r0, #7
	bx lr
_0217A9C4:
	mov r0, #8
	bx lr
_0217A9C8:
	mov r0, #9
	bx lr
_0217A9CC:
	mov r0, #0xa
	bx lr
_0217A9D0:
	mov r0, #0xb
	bx lr
_0217A9D4:
	mov r0, #0xc
	bx lr
_0217A9D8:
	mov r0, #0xd
	bx lr
_0217A9DC:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>
