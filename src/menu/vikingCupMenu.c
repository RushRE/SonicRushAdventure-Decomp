#include <menu/vikingCupMenu.h>
#include <menu/menuBackground.h>
#include <game/audio/sysSound.h>
#include <game/file/fileUnknown.h>
#include <game/file/fsRequest.h>
#include <game/game/gameState.h>
#include <game/graphics/background.h>
#include <game/graphics/paletteAnimation.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/sprite.h>
#include <game/graphics/tileCanvas.h>
#include <game/graphics/vramSystem.h>
#include <game/input/padInput.h>
#include <game/input/touchField.h>
#include <game/input/touchInput.h>
#include <game/save/saveGame.h>
#include <game/system/allocator.h>
#include <game/system/sysEvent.h>
#include <game/system/task.h>
#include <game/text/fontAnimator.h>
#include <game/text/fontFile.h>
#include <hub/dockCommon.h>
#include <sail/sailInitEvent.h>
#include <seaMap/seaMapCommon.h>

// --------------------
// CONSTANTS
// --------------------

// files of narc/dm_menu_sa_lz7.narc. The sprites with text, a file for each OSLanguage, follow the first
#define ARCHIVE_FILE_SPRITES      0
#define ARCHIVE_FILE_SPRITES_TEXT 1
#define ARCHIVE_FILE_BACKGROUND_A 7
#define ARCHIVE_FILE_BACKGROUND_B 8
#define ARCHIVE_FILE_PALETTES     9 // an animation for each ship

#define NO_MISSION 0xFFFF // the player went back

// The courses are numbered by ship, two for each. The races for the Chaos Emeralds follow
#define COURSES_PER_SHIP  2
#define COURSE_RACE_1     (SHIP_COUNT * COURSES_PER_SHIP)
#define RACE_COUNT        7
#define COURSE_COUNT      (COURSE_RACE_1 + RACE_COUNT)
#define COURSE_TO_MISSION SAILMISSION_VIKINGCUP_JET_ACT1

#define ROW_COUNT    2 // the courses on the screen at once
#define RECORD_COUNT 5
#define NO_RECORD    ((u32)-1)
#define SCORE_MAX    99999999

#define SHOW_SELECTION_TIME 32 // frames

// The chosen row comes out of its place in two steps
#define ROW_RAISE_TIME_1 3
#define ROW_RAISE_TIME_2 6

#define SCREEN_TILES     (HW_LCD_WIDTH / 8)
#define TILE_BYTES       0x20
#define KEEP_ANIMATION   0xFFFF // for VikingCupStageSelectMenu__DrawSprite

#define CANVAS_X          8 // tiles
#define CANVAS_Y          13
#define CANVAS_WIDTH      16
#define CANVAS_HEIGHT     2
#define CANVAS_SIZE       (CANVAS_WIDTH * CANVAS_HEIGHT * TILE_BYTES)
#define CANVAS_VRAM_START TILE_BYTES // after the empty tile
#define CANVAS_PALETTE    4
#define CANVAS_TEXT_X     (CANVAS_WIDTH * 8 / 2) // the text is centered

#define PALETTE_SIZE        0x20
#define FONT_PALETTE        1 // of FontAnimator__Palettes
#define FONT_COLOR_COUNT    4
#define FONT_PALETTE_OFFSET (CANVAS_PALETTE * PALETTE_SIZE + sizeof(GXRgb)) // from its second color

#define SHIP_PICTURE_X 0x80
#define SHIP_PICTURE_Y 0x28
#define SHIP_READING_X 0x80
#define SHIP_READING_Y 0x54
#define SHIP_TITLE_X   0x28
#define SHIP_TITLE_Y   8
#define TITLE_FRAME_X  0x20
#define TITLE_FRAME_Y  4
#define BACK_BUTTON_X  0x10
#define BACK_BUTTON_Y  0xB0

#define ROW_X        0x94
#define ROW_1_Y      0x48
#define ROW_2_Y      0x68
#define ROW_WIDTH    0x30
#define CURSOR_1_Y   0x54
#define CURSOR_2_Y   0x74

#define SHIP_ARROW_LEFT_X  8
#define SHIP_ARROW_RIGHT_X 0xF8
#define SHIP_ARROW_Y       8
#define ROW_ARROW_X        0xAC
#define ROW_ARROW_UP_Y     0x40
#define ROW_ARROW_DOWN_Y   0x88

#define TOUCH_SIZE              0x18
#define TOUCH_LEFT_X            8
#define TOUCH_RIGHT_X           0xE0
#define TOUCH_SHIP_ARROW_Y      8
#define TOUCH_BACK_X            4
#define TOUCH_BACK_Y            0xA4
#define TOUCH_ROW_ARROW_X       0xA0
#define TOUCH_ROW_ARROW_UP_Y    0x28
#define TOUCH_ROW_ARROW_DOWN_Y  0x88

#define PRIORITY_MAIN        (TASK_PRIORITY_UPDATE_LIST_START + 0x40)
#define PRIORITY_SELECT_MENU (TASK_PRIORITY_UPDATE_LIST_START + 0x10)

// --------------------
// ENUMS
// --------------------

enum VikingCupMenuAnim_
{
    ANI_BACK_BUTTON,
    ANI_BACK_BUTTON_HELD,
    ANI_SHIP_PICTURE, // one for each ship

    ANI_SHIP_ARROW = 12,
    ANI_ROW_CURSOR,

    ANI_ROW            = 32, // a VikingCupMenuRowAnim for each course
    ANI_ROW_SHADOW     = 41,
    ANI_TITLE_FRAME    = 49,
    ANI_SHIP_PLATE     = 51, // one for each ship
    ANI_SHIP_TITLE     = 55, // one for each ship
    ANI_ROW_RACE       = 59, // a VikingCupMenuRowAnim for each race
    ANI_ROW_ARROW      = 81,
};

// The animations of a row
enum VikingCupMenuRowAnim_
{
    ROW_ANI_IDLE,
    ROW_ANI_CHOSEN, // the player goes to it
    ROW_ANI_CURSOR,

    ROW_ANI_COUNT,
};

enum VikingCupMenuSpriteFile_
{
    SPRITE_FILE_COMMON,
    SPRITE_FILE_TEXT,

    SPRITE_FILE_COUNT,
};

enum VikingCupMenuSprite_
{
    SPRITE_SHIP_PICTURE,
    SPRITE_SHIP_READING,
    SPRITE_SHIP_PLATE, // from here in the engine B
    SPRITE_SHIP_TITLE,
    SPRITE_TITLE_FRAME,
    SPRITE_SHIP_ARROW,
    SPRITE_ROW_1,
    SPRITE_ROW_2,
    SPRITE_ROW_SHADOW,
    SPRITE_ROW_CURSOR,
    SPRITE_BACK_BUTTON,
    SPRITE_ROW_ARROW,

    SPRITE_COUNT,
};

enum VikingCupMenuTouchArea_
{
    TOUCH_AREA_LEFT_ARROW,
    TOUCH_AREA_RIGHT_ARROW,
    TOUCH_AREA_BACK_BUTTON,
    TOUCH_AREA_ROW_1,
    TOUCH_AREA_ROW_2,
    TOUCH_AREA_UP_ARROW,
    TOUCH_AREA_DOWN_ARROW,

    TOUCH_AREA_COUNT,
};

// --------------------
// STRUCTS
// --------------------

typedef struct VikingCupStageSelectMenuAssets_
{
    Task *task;
    u16 mission; // the one chosen, or NO_MISSION
    void *archive;
    void *fntIpl;
} VikingCupStageSelectMenuAssets;

typedef struct VikingCupMenu_
{
    VikingCupStageSelectMenuAssets assets;
    MenuBackground background;
} VikingCupMenu;

typedef struct VikingCupMenuSpriteConfig_
{
    u8 file;
    u8 anim;
    u16 paletteRow;
} VikingCupMenuSpriteConfig;

// Where the records of a course are in the save data
typedef struct VikingCupMenuCourseRecord_
{
    u16 ship;
    u16 id;
} VikingCupMenuCourseRecord;

typedef struct VikingCupStageSelectMenu_ VikingCupStageSelectMenu;

typedef void (*VikingCupStageSelectMenuState)(VikingCupStageSelectMenu *work);

struct VikingCupStageSelectMenu_
{
    VikingCupStageSelectMenuAssets *assets;
    u32 timer;
    u16 ship; // whose courses are shown
    u16 row;  // the one with the cursor
    u16 rowTimer; // frames since the cursor moved
    u16 shipCount; // the ones built
    BOOL rowsEnabled;
    BOOL backButtonEnabled;
    BOOL arrowsEnabled;
    AnimatorSprite sprites[SPRITE_COUNT];
    TouchField touchField;
    TouchArea touchAreas[TOUCH_AREA_COUNT];
    PaletteAnimator aniPalette;
    FontFile font;
    TileCanvas canvases[RECORD_COUNT];
    void *pixels[RECORD_COUNT];
    VikingCupStageSelectMenuState state; // the menu ends when there is none
    u16 scroll;      // the course of the first row, in the list of the first ship: its two courses and the races
    u16 scrollShown; // the one the records on the screen are of
    u16 raceCount;
    u16 raceRow;          // the row the cursor goes to when a race is set
    u16 races[RACE_COUNT]; // the ones won
};

// --------------------
// VARIABLES
// --------------------

static const VikingCupMenuSpriteConfig VikingCupStageSelectMenu__spriteConfigs[SPRITE_COUNT] = {
    [SPRITE_SHIP_PICTURE] = { SPRITE_FILE_COMMON, ANI_SHIP_PICTURE, PALETTE_ROW_0 },
    [SPRITE_SHIP_READING] = { SPRITE_FILE_TEXT, 0, PALETTE_ROW_1 },
    [SPRITE_SHIP_PLATE]   = { SPRITE_FILE_COMMON, ANI_SHIP_PLATE, PALETTE_ROW_0 },
    [SPRITE_SHIP_TITLE]   = { SPRITE_FILE_COMMON, ANI_SHIP_TITLE, PALETTE_ROW_1 },
    [SPRITE_TITLE_FRAME]  = { SPRITE_FILE_COMMON, ANI_TITLE_FRAME, PALETTE_ROW_2 },
    [SPRITE_SHIP_ARROW]   = { SPRITE_FILE_COMMON, ANI_SHIP_ARROW, PALETTE_ROW_3 },
    [SPRITE_ROW_1]        = { SPRITE_FILE_COMMON, ANI_ROW, PALETTE_ROW_4 },
    [SPRITE_ROW_2]        = { SPRITE_FILE_COMMON, ANI_ROW + ROW_ANI_COUNT, PALETTE_ROW_5 },
    [SPRITE_ROW_SHADOW]   = { SPRITE_FILE_COMMON, ANI_ROW_SHADOW, PALETTE_ROW_6 },
    [SPRITE_ROW_CURSOR]   = { SPRITE_FILE_COMMON, ANI_ROW_CURSOR, PALETTE_ROW_7 },
    [SPRITE_BACK_BUTTON]  = { SPRITE_FILE_COMMON, ANI_BACK_BUTTON, PALETTE_ROW_8 },
    [SPRITE_ROW_ARROW]    = { SPRITE_FILE_COMMON, ANI_ROW_ARROW, PALETTE_ROW_9 },
};

// The races are with the first ship, after its courses
static const VikingCupMenuCourseRecord VikingCupStageSelectMenu__courseRecords[COURSE_COUNT] = {
    { SHIP_JET, 0 },       { SHIP_JET, 1 },       { SHIP_BOAT, 0 }, { SHIP_BOAT, 1 }, { SHIP_HOVER, 0 }, { SHIP_HOVER, 1 },
    { SHIP_SUBMARINE, 0 }, { SHIP_SUBMARINE, 1 }, { SHIP_JET, 2 },  { SHIP_JET, 3 },  { SHIP_JET, 4 },   { SHIP_JET, 5 },
    { SHIP_JET, 6 },       { SHIP_JET, 7 },       { SHIP_JET, 8 },
};

static const char aNarcDmMenuSaLz[]  = "narc/dm_menu_sa_lz7.narc";
static const char aFntFontIplFnt_3[] = "fnt/font_ipl.fnt";
static const char asc_217EF70[]      = "-'--\"--";
static const char asc_217EF78[]      = "--------";
static const char aDDDDD[]           = "%d'%d%d\"%d%d";
static const char a8d_0[]            = "%8d";

// --------------------
// FUNCTION DECLS
// --------------------

static void VikingCupMenu__LoadAssets(VikingCupStageSelectMenuAssets *assets);
static void VikingCupMenu__ReleaseAssets(VikingCupStageSelectMenuAssets *assets);
static void VikingCupStageSelectMenu__Create(VikingCupStageSelectMenuAssets *assets, u32 unused);
static BOOL VikingCupStageSelectMenu__IsFinished(VikingCupStageSelectMenuAssets *assets);
static u16 VikingCupStageSelectMenu__GetMission(VikingCupStageSelectMenuAssets *assets);
static void VikingCupStageSelectMenu__Init(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__SetupDisplay(void);
static void VikingCupStageSelectMenu__InitSprites(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__InitBackgrounds(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__InitCanvases(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__Release(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__ReleaseDisplay(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__ReleaseSprites(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__ReleaseBackgrounds(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__ReleaseCanvases(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__Main(void);
static void VikingCupStageSelectMenu__Destructor(Task *task);
static void VikingCupStageSelectMenu__State_FadeIn(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__State_FadeOut(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__State_Idle(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__State_ShowSelection(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__SetCourse(VikingCupStageSelectMenu *work, u16 course);
static void VikingCupStageSelectMenu__AdvanceRowTimer(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__Draw(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__DrawRecords(VikingCupStageSelectMenu *work, u16 course);
static void VikingCupStageSelectMenu__DrawSprite(AnimatorSprite *animator, u16 anim, s16 x, s16 y, BOOL animate, BOOL flipX);
static void VikingCupStageSelectMenu__EnableRows(VikingCupStageSelectMenu *work, BOOL enabled);
static void VikingCupStageSelectMenu__DrawRows(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__EnableArrows(VikingCupStageSelectMenu *work, BOOL enabled);
static void VikingCupStageSelectMenu__DrawArrows(VikingCupStageSelectMenu *work);
static BOOL VikingCupStageSelectMenu__CanScrollUp(VikingCupStageSelectMenu *work);
static BOOL VikingCupStageSelectMenu__CanScrollDown(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__EnableBackButton(VikingCupStageSelectMenu *work, BOOL enabled);
static void VikingCupStageSelectMenu__DrawBackButton(VikingCupStageSelectMenu *work);
static void VikingCupStageSelectMenu__InitTouchAreas(VikingCupStageSelectMenu *work);
static BOOL VikingCupStageSelectMenu__IsBackButtonHeld(VikingCupStageSelectMenu *work);
static BOOL VikingCupStageSelectMenu__IsBackButtonChosen(VikingCupStageSelectMenu *work);
static BOOL VikingCupStageSelectMenu__IsRowTouched(VikingCupStageSelectMenu *work, s32 row);
static BOOL VikingCupStageSelectMenu__IsRowChosen(VikingCupStageSelectMenu *work, s32 row);
static BOOL VikingCupStageSelectMenu__IsLeftArrowTouched(VikingCupStageSelectMenu *work);
static BOOL VikingCupStageSelectMenu__IsRightArrowTouched(VikingCupStageSelectMenu *work);
static BOOL VikingCupStageSelectMenu__IsUpArrowTouched(VikingCupStageSelectMenu *work);
static BOOL VikingCupStageSelectMenu__IsDownArrowTouched(VikingCupStageSelectMenu *work);
static BOOL VikingCupStageSelectMenu__CheckShipUnlocked(u32 ship);
static u32 VikingCupStageSelectMenu__GetRecord(u16 course, u16 rank);
static u16 VikingCupStageSelectMenu__GetLastCourse(void);
static BOOL VikingCupStageSelectMenu__IsCourseTimed(u16 course);
static void VikingCupMenu__SetupDisplay(void);
static void VikingCupMenu__Main(void);

// --------------------
// INLINE FUNCTIONS
// --------------------

#ifdef NON_MATCHING

RUSH_INLINE void SetVikingCupMenuState(VikingCupStageSelectMenu *work, VikingCupStageSelectMenuState state)
{
    work->timer = 0;
    work->state = state;
}

RUSH_INLINE void DisableVikingCupMenuButtons(VikingCupStageSelectMenu *work)
{
    VikingCupStageSelectMenu__EnableBackButton(work, FALSE);
    VikingCupStageSelectMenu__EnableArrows(work, FALSE);
    VikingCupStageSelectMenu__EnableRows(work, FALSE);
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

RUSH_INLINE void EnableTouchAreas(TouchArea *area1, TouchArea *area2)
{
    area1->responseFlags &= ~TOUCHAREA_RESPONSE_DISABLED;
    area2->responseFlags &= ~TOUCHAREA_RESPONSE_DISABLED;
    TouchField__ResetArea(area1);
    TouchField__ResetArea(area2);
}

RUSH_INLINE void DisableTouchAreas(TouchArea *area1, TouchArea *area2)
{
    TouchField__ResetArea(area1);
    TouchField__ResetArea(area2);
    area1->responseFlags |= TOUCHAREA_RESPONSE_DISABLED;
    area2->responseFlags |= TOUCHAREA_RESPONSE_DISABLED;
}

// The course of a row. The second course of the first ship on the first row, with the list moved by one, is left out:
// who asks corrects it.
RUSH_INLINE u16 GetRowCourse(VikingCupStageSelectMenu *work, u16 ship, u16 row)
{
    u16 scroll = work->scroll;

    if (scroll != 0)
    {
        if (row == 0 && scroll > 1)
            return COURSE_RACE_1 + work->races[scroll - 2];
        if (row == 1)
            return COURSE_RACE_1 + work->races[scroll - 1];
    }

    return row + COURSES_PER_SHIP * ship;
}

// What the animations of the rows are from the ones of the first two courses, with the list where it is.
RUSH_INLINE s32 GetRowAnimOffset1(VikingCupStageSelectMenu *work, u16 scroll)
{
    if (scroll > 1)
        return (ANI_ROW_RACE - ANI_ROW) + work->races[scroll - 2] * ROW_ANI_COUNT;
    else if (scroll != 0)
        return ROW_ANI_COUNT;
    else
        return 0;
}

RUSH_INLINE s32 GetRowAnimOffset2(VikingCupStageSelectMenu *work, u16 scroll)
{
    if (scroll != 0)
        return (ANI_ROW_RACE - ANI_ROW) + (work->races[scroll - 1] - 1) * ROW_ANI_COUNT;
    else
        return 0;
}

#endif

// --------------------
// FUNCTIONS
// --------------------

NONMATCH_FUNC void VikingCupMenu__LoadAssets(VikingCupStageSelectMenuAssets *assets)
{
#ifdef NON_MATCHING
    assets->task    = NULL;
    assets->mission = NO_MISSION;
    assets->archive = ArchiveFileUnknown__LoadFile(aNarcDmMenuSaLz, NULL);
    assets->fntIpl  = FSRequestFileSync(aFntFontIplFnt_3, FSREQ_AUTO_ALLOC_HEAD);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0
	ldr r2, =0x0000FFFF
	str r1, [r4]
	ldr r0, =aNarcDmMenuSaLz
	strh r2, [r4, #4]
	bl ArchiveFileUnknown__LoadFile
	str r0, [r4, #8]
	ldr r0, =aFntFontIplFnt_3
	mov r1, #0
	bl FSRequestFileSync
	str r0, [r4, #0xc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupMenu__ReleaseAssets(VikingCupStageSelectMenuAssets *assets)
{
#ifdef NON_MATCHING
    if (assets->fntIpl != NULL)
    {
        HeapFree(HEAP_USER, assets->fntIpl);
        assets->fntIpl = NULL;
    }

    if (assets->archive != NULL)
    {
        HeapFree(HEAP_USER, assets->archive);
        assets->archive = NULL;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0xc]
	cmp r0, #0
	beq _0217AA44
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0xc]
_0217AA44:
	ldr r0, [r4, #8]
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Opens the menu on the last course run. Its caller passes one more number, that isn't read.
NONMATCH_FUNC void VikingCupStageSelectMenu__Create(VikingCupStageSelectMenuAssets *assets, u32 unused)
{
#ifdef NON_MATCHING
    assets->task = TaskCreate(VikingCupStageSelectMenu__Main, VikingCupStageSelectMenu__Destructor, TASK_FLAG_NONE, 0, PRIORITY_SELECT_MENU, TASK_GROUP(0), VikingCupStageSelectMenu);

    VikingCupStageSelectMenu *work = TaskGetWork(assets->task, VikingCupStageSelectMenu);
    work->assets                   = assets;
    work->ship                     = 0xFFFF; // none is shown yet
    work->row                      = 0xFFFF;
    work->rowTimer                 = 0;
    work->scroll                   = 0;
    work->scrollShown              = 0;
    work->raceRow                  = 0;
    work->raceCount                = 0;

    for (s32 i = 0; i < RACE_COUNT; i++)
    {
        if (SaveGame__HasChaosEmerald(&saveGame.chart, i))
        {
            work->races[work->raceCount] = i;
            work->raceCount++;
        }
    }

    VikingCupStageSelectMenu__Init(work);

    work->shipCount = 0;
    for (s32 i = 0; i < SHIP_COUNT; i++)
    {
        if (!VikingCupStageSelectMenu__CheckShipUnlocked(i))
            break;

        work->shipCount++;
    }

    u16 course = VikingCupStageSelectMenu__GetLastCourse();
    if (course >= COURSE_RACE_1)
    {
        for (s32 i = 0; i < work->raceCount; i++)
        {
            if (work->races[i] == course - COURSE_RACE_1)
            {
                work->scroll  = i + 1;
                work->raceRow = 1;
                break;
            }
        }

        work->scrollShown = work->scroll;
    }

    VikingCupStageSelectMenu__SetCourse(work, course);
    SetVikingCupMenuState(work, VikingCupStageSelectMenu__State_FadeIn);
    ResetTouchInput();
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0xc
	mov r1, #0x10
	mov r2, #0
	str r1, [sp]
	ldr r4, =0x00000838
	mov r5, r0
	ldr r0, =VikingCupStageSelectMenu__Main
	ldr r1, =VikingCupStageSelectMenu__Destructor
	stmib sp, {r2, r4}
	mov r3, r2
	bl TaskCreate_
	str r0, [r5]
	bl GetTaskWork_
	mov r6, r0
	str r5, [r6]
	ldr r0, =0x0000FFFF
	mov r7, #0
	strh r0, [r6, #8]
	strh r0, [r6, #0xa]
	add r0, r6, #0x24
	strh r7, [r6, #0xc]
	add r8, r6, #0x800
	strh r7, [r8, #0x20]
	strh r7, [r8, #0x22]
	strh r7, [r8, #0x26]
	ldr r5, =saveGame+0x000001D0
	strh r7, [r8, #0x24]
	add r4, r0, #0x800
_0217AAD4:
	mov r0, r5
	and r1, r7, #0xff
	bl SaveGame__HasChaosEmerald
	cmp r0, #0
	beq _0217AB04
	ldrh r0, [r8, #0x24]
	add r0, r6, r0, lsl #1
	add r0, r0, #0x800
	strh r7, [r0, #0x28]
	ldrh r0, [r4, #0]
	add r0, r0, #1
	strh r0, [r4]
_0217AB04:
	add r7, r7, #1
	cmp r7, #7
	blt _0217AAD4
	mov r0, r6
	bl VikingCupStageSelectMenu__Init
	mov r4, #0
	strh r4, [r6, #0xe]
_0217AB20:
	mov r0, r4
	bl VikingCupStageSelectMenu__CheckShipUnlocked
	cmp r0, #0
	beq _0217AB48
	ldrh r0, [r6, #0xe]
	add r4, r4, #1
	cmp r4, #4
	add r0, r0, #1
	strh r0, [r6, #0xe]
	blt _0217AB20
_0217AB48:
	bl VikingCupStageSelectMenu__GetLastCourse
	mov r0, r0, lsl #0x10
	mov r1, r0, lsr #0x10
	cmp r1, #8
	blo _0217ABB8
	add r0, r6, #0x800
	ldrh r3, [r0, #0x24]
	mov r4, #0
	cmp r3, #0
	ble _0217ABAC
	sub r2, r1, #8
_0217AB74:
	add r0, r6, r4, lsl #1
	add r0, r0, #0x800
	ldrh r0, [r0, #0x28]
	cmp r2, r0
	bne _0217ABA0
	add r2, r4, #1
	add r0, r6, #0x800
	strh r2, [r0, #0x20]
	mov r2, #1
	strh r2, [r0, #0x26]
	b _0217ABAC
_0217ABA0:
	add r4, r4, #1
	cmp r4, r3
	blt _0217AB74
_0217ABAC:
	add r0, r6, #0x800
	ldrh r2, [r0, #0x20]
	strh r2, [r0, #0x22]
_0217ABB8:
	mov r0, r6
	bl VikingCupStageSelectMenu__SetCourse
	mov r1, #0
	ldr r0, =VikingCupStageSelectMenu__State_FadeIn
	str r1, [r6, #4]
	str r0, [r6, #0x81c]
	bl ResetTouchInput
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

NONMATCH_FUNC BOOL VikingCupStageSelectMenu__IsFinished(VikingCupStageSelectMenuAssets *assets)
{
#ifdef NON_MATCHING
    return assets->task == NULL;
#else
    // clang-format off
	ldr r0, [r0, #0]
	cmp r0, #0
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}

// The course the player chose, a SailMission, or NO_MISSION.
NONMATCH_FUNC u16 VikingCupStageSelectMenu__GetMission(VikingCupStageSelectMenuAssets *assets)
{
#ifdef NON_MATCHING
    return assets->mission;
#else
    // clang-format off
	ldrh r0, [r0, #4]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__Init(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    VikingCupStageSelectMenu__SetupDisplay();
    VikingCupStageSelectMenu__InitSprites(work);
    VikingCupStageSelectMenu__InitBackgrounds(work);
    VikingCupStageSelectMenu__InitCanvases(work);
    VikingCupStageSelectMenu__InitTouchAreas(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl VikingCupStageSelectMenu__SetupDisplay
	mov r0, r4
	bl VikingCupStageSelectMenu__InitSprites
	mov r0, r4
	bl VikingCupStageSelectMenu__InitBackgrounds
	mov r0, r4
	bl VikingCupStageSelectMenu__InitCanvases
	mov r0, r4
	bl VikingCupStageSelectMenu__InitTouchAreas
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// The background 1 has the text and the background 2 the frames. The 3 is of the menu's background.
NONMATCH_FUNC void VikingCupStageSelectMenu__SetupDisplay(void)
{
#ifdef NON_MATCHING
    renderCurrentDisplay = GX_DISP_SELECT_MAIN_SUB;

    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x4800, GX_BG_CHARBASE_0x0c000, GX_BG_EXTPLTT_01);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x4000, GX_BG_CHARBASE_0x08000);
    MI_CpuClearFast(VRAM_BG + 0x4000, sizeof(GXScrText32x32));
    MI_CpuClearFast(VRAM_BG + 0x4800, sizeof(GXScrText32x32));
    MI_CpuClearFast(VRAM_BG + 0x8000, TILE_BYTES);
    MI_CpuClearFast(VRAM_BG + 0xC000, TILE_BYTES);
    MI_CpuClear16(renderCoreGFXControlA.bgPosition, BACKGROUND_3 * sizeof(renderCoreGFXControlA.bgPosition[0]));
    G2_SetBG0Priority(0);
    G2_SetBG1Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(3);

    GXS_SetGraphicsMode(GX_BGMODE_0);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x4800, GX_BG_CHARBASE_0x0c000, GX_BG_EXTPLTT_01);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x4000, GX_BG_CHARBASE_0x08000);
    MI_CpuClearFast(VRAM_DB_BG + 0x4000, sizeof(GXScrText32x32));
    MI_CpuClearFast(VRAM_DB_BG + 0x4800, sizeof(GXScrText32x32));
    MI_CpuClearFast(VRAM_DB_BG + 0x8000, TILE_BYTES);
    MI_CpuClearFast(VRAM_DB_BG + 0xC000, TILE_BYTES);
    MI_CpuClear16(renderCoreGFXControlB.bgPosition, BACKGROUND_3 * sizeof(renderCoreGFXControlB.bgPosition[0]));
    G2S_SetBG0Priority(0);
    G2S_SetBG1Priority(1);
    G2S_SetBG2Priority(2);
    G2S_SetBG3Priority(3);

    GX_SetVisiblePlane(GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
    GXS_SetVisiblePlane(GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov r1, #0
	ldr r3, =renderCurrentDisplay
	mov r0, #1
	mov r2, r1
	str r0, [r3]
	bl GX_SetGraphicsMode
	ldr lr, =0x0400000A
	ldr r0, =0x0000090C
	ldrh r2, [lr]
	sub r3, r0, #0x104
	ldr r1, =0x06004000
	and r0, r2, #0x43
	orr r0, r0, #0x10c
	orr r0, r0, #0x800
	strh r0, [lr]
	ldrh ip, [lr, #2]
	mov r0, #0
	mov r2, #0x800
	and ip, ip, #0x43
	orr r3, ip, r3
	strh r3, [lr, #2]
	bl MIi_CpuClearFast
	ldr r1, =0x06004800
	mov r0, #0
	mov r2, #0x800
	bl MIi_CpuClearFast
	ldr r1, =0x06008000
	mov r0, #0
	mov r2, #0x20
	bl MIi_CpuClearFast
	ldr r1, =0x0600C000
	mov r0, #0
	mov r2, #0x20
	bl MIi_CpuClearFast
	mov r0, #0
	ldr r1, =renderCoreGFXControlA
	mov r2, #0xc
	bl MIi_CpuClear16
	ldr r2, =0x04000008
	mov r0, #0
	ldrh r1, [r2, #0]
	bic r1, r1, #3
	strh r1, [r2]
	ldrh r1, [r2, #2]
	bic r1, r1, #3
	orr r1, r1, #1
	strh r1, [r2, #2]
	ldrh r1, [r2, #4]
	bic r1, r1, #3
	orr r1, r1, #2
	strh r1, [r2, #4]
	ldrh r1, [r2, #6]
	bic r1, r1, #3
	orr r1, r1, #3
	strh r1, [r2, #6]
	bl GXS_SetGraphicsMode
	ldr r2, =0x0400100A
	ldr r0, =0x0000090C
	ldrh r1, [r2, #0]
	sub r0, r0, #0x104
	and r1, r1, #0x43
	orr r1, r1, #0x10c
	orr r1, r1, #0x800
	strh r1, [r2]
	ldrh r1, [r2, #2]
	and r1, r1, #0x43
	orr r0, r1, r0
	strh r0, [r2, #2]
	ldr r1, =0x06204000
	mov r0, #0
	mov r2, #0x800
	bl MIi_CpuClearFast
	ldr r1, =0x06204800
	mov r0, #0
	mov r2, #0x800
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
	ldr r3, =0x04001008
	mov r2, #0x4000000
	ldrh r0, [r3, #0]
	add r1, r2, #0x1000
	bic r0, r0, #3
	strh r0, [r3]
	ldrh r0, [r3, #2]
	bic r0, r0, #3
	orr r0, r0, #1
	strh r0, [r3, #2]
	ldrh r0, [r3, #4]
	bic r0, r0, #3
	orr r0, r0, #2
	strh r0, [r3, #4]
	ldrh r0, [r3, #6]
	bic r0, r0, #3
	orr r0, r0, #3
	strh r0, [r3, #6]
	ldr r0, [r2, #0]
	bic r0, r0, #0x1f00
	orr r0, r0, #0x1e00
	str r0, [r2]
	ldr r0, [r1, #0]
	bic r0, r0, #0x1f00
	orr r0, r0, #0x1e00
	str r0, [r1]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__InitSprites(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    void *files[SPRITE_FILE_COUNT];
    files[SPRITE_FILE_COMMON] = FileUnknown__GetAOUFile(work->assets->archive, ARCHIVE_FILE_SPRITES);
    OSLanguage language       = GetGameLanguage();
    files[SPRITE_FILE_TEXT]   = FileUnknown__GetAOUFile(work->assets->archive, ARCHIVE_FILE_SPRITES_TEXT + language);

    for (s32 i = 0; i < SPRITE_COUNT; i++)
    {
        const VikingCupMenuSpriteConfig *config = &VikingCupStageSelectMenu__spriteConfigs[i];

        BOOL useEngineB;
        VRAMPaletteKey vramPalette;
        if (i < SPRITE_SHIP_PLATE)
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
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x24
	mov r4, r0
	ldr r0, [r4, #0]
	mov r1, #0
	ldr r0, [r0, #8]
	bl FileUnknown__GetAOUFile
	str r0, [sp, #0x1c]
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	addls pc, pc, r0, lsl #2
	b _0217AEA8
_0217AE84:
	b _0217AE9C
	b _0217AE9C
	b _0217AE9C
	b _0217AE9C
	b _0217AE9C
	b _0217AE9C
_0217AE9C:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	b _0217AEAC
_0217AEA8:
	mov r0, #1
_0217AEAC:
	ldr r2, [r4, #0]
	add r0, r0, #1
	mov r1, r0, lsl #0x10
	ldr r0, [r2, #8]
	mov r1, r1, lsr #0x10
	bl FileUnknown__GetAOUFile
	str r0, [sp, #0x20]
	ldr r0, =0x05000600
	ldr r10, =VikingCupStageSelectMenu__spriteConfigs
	mov r8, #0
	add r9, r4, #0x1c
	sub r5, r0, #0x400
	add r11, sp, #0x1c
	mov r4, r8
_0217AEE4:
	ldrb r0, [r10, #0]
	cmp r8, #2
	ldrb r1, [r10, #1]
	movlt r6, #0
	movlt r7, r5
	ldr r0, [r11, r0, lsl #2]
	movge r6, #1
	ldrge r7, =0x05000600
	bl Sprite__GetSpriteSize3FromAnim
	mov r1, r0
	mov r0, r6
	bl VRAMSystem__AllocSpriteVram
	str r6, [sp]
	str r4, [sp, #4]
	str r0, [sp, #8]
	str r4, [sp, #0xc]
	str r7, [sp, #0x10]
	mov r0, #2
	str r0, [sp, #0x14]
	str r4, [sp, #0x18]
	ldrb r1, [r10, #0]
	ldrb r2, [r10, #1]
	mov r0, r9
	ldr r1, [r11, r1, lsl #2]
	mov r3, r4
	bl AnimatorSprite__Init
	ldrb r0, [r10, #2]
	add r8, r8, #1
	add r10, r10, #4
	strh r0, [r9, #0x50]
	cmp r8, #0xc
	add r9, r9, #0x64
	blt _0217AEE4
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__InitBackgrounds(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    Background background;

    InitBackground(&background, FileUnknown__GetAOUFile(work->assets->archive, ARCHIVE_FILE_BACKGROUND_A), BACKGROUND_FLAG_NONE, FALSE, BACKGROUND_2, BG_DISPLAY_FULL_WIDTH,
                   BG_DISPLAY_SINGLE_HEIGHT);
    DrawBackground(&background);

    InitBackground(&background, FileUnknown__GetAOUFile(work->assets->archive, ARCHIVE_FILE_BACKGROUND_B), BACKGROUND_FLAG_NONE, TRUE, BACKGROUND_2, BG_DISPLAY_FULL_WIDTH,
                   BG_DISPLAY_SINGLE_HEIGHT);
    DrawBackground(&background);

    InitPaletteAnimator(&work->aniPalette, FileUnknown__GetAOUFile(work->assets->archive, ARCHIVE_FILE_PALETTES), 0, ANIMATORBPA_FLAG_NONE, PALETTE_MODE_SPRITE,
                        VRAMKEY_TO_KEY(VRAM_BG_PLTT));
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x54
	mov r4, r0
	ldr r0, [r4, #0]
	mov r1, #7
	ldr r0, [r0, #8]
	bl FileUnknown__GetAOUFile
	mov r3, #2
	mov r1, r0
	mov r2, #0
	str r3, [sp]
	mov ip, #0x20
	str ip, [sp, #4]
	mov ip, #0x18
	add r0, sp, #0xc
	mov r3, r2
	str ip, [sp, #8]
	bl InitBackground
	add r0, sp, #0xc
	bl DrawBackground
	ldr r0, [r4, #0]
	mov r1, #8
	ldr r0, [r0, #8]
	bl FileUnknown__GetAOUFile
	mov r1, r0
	mov r0, #2
	str r0, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	mov r0, #0x18
	str r0, [sp, #8]
	add r0, sp, #0xc
	mov r2, #0
	mov r3, #1
	bl InitBackground
	add r0, sp, #0xc
	bl DrawBackground
	ldr r0, [r4, #0]
	mov r1, #9
	ldr r0, [r0, #8]
	bl FileUnknown__GetAOUFile
	add r2, r4, #0x26c
	mov r1, r0
	add r0, r2, #0x400
	mov r2, #0
	str r2, [sp]
	mov r3, #0x5000000
	str r3, [sp, #4]
	mov r3, r2
	bl InitPaletteAnimator
	add sp, sp, #0x54
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__InitCanvases(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    FontFile__Init(&work->font);
    FontFile__InitFromHeader(&work->font, work->assets->fntIpl);

    u32 vramPos = CANVAS_VRAM_START;
    u16 y       = CANVAS_Y;
    for (s32 i = 0; i < RECORD_COUNT; i++)
    {
        TileCanvas *canvas = &work->canvases[i];

        work->pixels[i] = HeapAllocHead(HEAP_USER, CANVAS_SIZE);
        TileCanvas__Init(canvas, FALSE, BACKGROUND_1, TILECANVAS_FLAG_NONE, CANVAS_X, y, CANVAS_WIDTH, CANVAS_HEIGHT, work->pixels[i], TILECANVAS_COLORS_16, vramPos);
        TileCanvas__WriteMappings(canvas, CANVAS_PALETTE);
        vramPos += CANVAS_SIZE;
        y += CANVAS_HEIGHT;
    }

    QueueUncompressedPalette((void *)FontAnimator__Palettes[FONT_PALETTE], FONT_COLOR_COUNT, PALETTE_MODE_SPRITE, HW_BG_PLTT + FONT_PALETTE_OFFSET);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x1c
	mov r10, r0
	add r0, r10, #0x28c
	add r0, r0, #0x400
	bl FontFile__Init
	ldr r1, [r10, #0]
	add r0, r10, #0x28c
	ldr r1, [r1, #0xc]
	add r0, r0, #0x400
	bl FontFile__InitFromHeader
	add r0, r10, #0x318
	add r9, r0, #0x400
	mov r7, #0x20
	mov r8, #0xd
	mov r6, #0
	mov r5, #8
	mov r4, #0x10
	mov r11, #2
_0217B094:
	mov r0, #0x400
	bl _AllocHeadHEAP_USER
	add r1, r10, r6, lsl #2
	str r0, [r1, #0x808]
	stmia sp, {r5, r8}
	str r4, [sp, #8]
	str r11, [sp, #0xc]
	ldr r1, [r1, #0x808]
	mov r0, r9
	str r1, [sp, #0x10]
	mov r1, #0
	str r1, [sp, #0x14]
	mov r2, #1
	mov r3, r1
	str r7, [sp, #0x18]
	bl TileCanvas__Init
	mov r0, r9
	mov r1, #4
	bl TileCanvas__WriteMappings
	add r0, r8, #2
	mov r0, r0, lsl #0x10
	add r6, r6, #1
	add r7, r7, #0x400
	mov r8, r0, lsr #0x10
	add r9, r9, #0x30
	cmp r6, #5
	blt _0217B094
	ldr r0, =FontAnimator__Palettes+0x00000008
	ldr r3, =0x05000082
	mov r1, #4
	mov r2, #0
	bl QueueUncompressedPalette
	add sp, sp, #0x1c
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__Release(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    VikingCupStageSelectMenu__ReleaseCanvases(work);
    VikingCupStageSelectMenu__ReleaseBackgrounds(work);
    VikingCupStageSelectMenu__ReleaseSprites(work);
    VikingCupStageSelectMenu__ReleaseDisplay(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl VikingCupStageSelectMenu__ReleaseCanvases
	mov r0, r4
	bl VikingCupStageSelectMenu__ReleaseBackgrounds
	mov r0, r4
	bl VikingCupStageSelectMenu__ReleaseSprites
	mov r0, r4
	bl VikingCupStageSelectMenu__ReleaseDisplay
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Nothing to release.
NONMATCH_FUNC void VikingCupStageSelectMenu__ReleaseDisplay(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING

#else
    // clang-format off
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__ReleaseSprites(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < SPRITE_COUNT; i++)
    {
        AnimatorSprite__Release(&work->sprites[i]);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	add r5, r0, #0x1c
	mov r4, #0
_0217B15C:
	mov r0, r5
	bl AnimatorSprite__Release
	add r4, r4, #1
	cmp r4, #0xc
	add r5, r5, #0x64
	blt _0217B15C
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__ReleaseBackgrounds(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    ReleasePaletteAnimator(&work->aniPalette);
#else
    // clang-format off
	ldr ip, =ReleasePaletteAnimator
	add r0, r0, #0x26c
	add r0, r0, #0x400
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__ReleaseCanvases(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < RECORD_COUNT; i++)
    {
        TileCanvas__Release(&work->canvases[i]);
        HeapFree(HEAP_USER, work->pixels[i]);
    }

    FontFile__Release(&work->font);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	add r0, r6, #0x318
	add r5, r0, #0x400
	mov r4, #0
_0217B1A0:
	mov r0, r5
	bl TileCanvas__Release
	add r0, r6, r4, lsl #2
	ldr r0, [r0, #0x808]
	bl _FreeHEAP_USER
	add r4, r4, #1
	cmp r4, #5
	add r5, r5, #0x30
	blt _0217B1A0
	add r0, r6, #0x28c
	add r0, r0, #0x400
	bl FontFile__Release
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__Main(void)
{
#ifdef NON_MATCHING
    VikingCupStageSelectMenu *work = TaskGetWorkCurrent(VikingCupStageSelectMenu);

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
	stmdb sp!, {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x81c]
	cmp r0, #0
	beq _0217B208
	add r0, r4, #0xcc
	add r0, r0, #0x400
	bl TouchField__Process
	ldr r1, [r4, #0x81c]
	mov r0, r4
	blx r1
	ldmia sp!, {r4, pc}
_0217B208:
	bl DestroyCurrentTask
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__Destructor(Task *task)
{
#ifdef NON_MATCHING
    VikingCupStageSelectMenu *work = TaskGetWork(task, VikingCupStageSelectMenu);

    VikingCupStageSelectMenu__Release(work);
    work->assets->task = NULL;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	bl GetTaskWork_
	mov r4, r0
	bl VikingCupStageSelectMenu__Release
	ldr r0, [r4, #0]
	mov r1, #0
	str r1, [r0]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Fades in, from black or from white.
NONMATCH_FUNC void VikingCupStageSelectMenu__State_FadeIn(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    if (renderCoreGFXControlA.brightness > RENDERCORE_BRIGHTNESS_DEFAULT)
        renderCoreGFXControlA.brightness--;
    else if (renderCoreGFXControlA.brightness < RENDERCORE_BRIGHTNESS_DEFAULT)
        renderCoreGFXControlA.brightness++;
    renderCoreGFXControlB.brightness = renderCoreGFXControlA.brightness;

    VikingCupStageSelectMenu__AdvanceRowTimer(work);
    VikingCupStageSelectMenu__Draw(work);

    if (renderCoreGFXControlA.brightness == RENDERCORE_BRIGHTNESS_DEFAULT)
    {
        VikingCupStageSelectMenu__EnableBackButton(work, TRUE);
        VikingCupStageSelectMenu__EnableArrows(work, TRUE);
        VikingCupStageSelectMenu__EnableRows(work, TRUE);
        SetVikingCupMenuState(work, VikingCupStageSelectMenu__State_Idle);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =renderCoreGFXControlA
	mov r4, r0
	ldrsh r0, [r1, #0x58]
	cmp r0, #0
	subgt r0, r0, #1
	strgth r0, [r1, #0x58]
	bgt _0217B258
	addlt r0, r0, #1
	strlth r0, [r1, #0x58]
_0217B258:
	ldr r0, =renderCoreGFXControlA
	ldr r1, =renderCoreGFXControlB
	ldrsh r2, [r0, #0x58]
	mov r0, r4
	strh r2, [r1, #0x58]
	bl VikingCupStageSelectMenu__AdvanceRowTimer
	mov r0, r4
	bl VikingCupStageSelectMenu__Draw
	ldr r0, =renderCoreGFXControlA
	ldrsh r0, [r0, #0x58]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	mov r1, #1
	bl VikingCupStageSelectMenu__EnableBackButton
	mov r0, r4
	mov r1, #1
	bl VikingCupStageSelectMenu__EnableArrows
	mov r0, r4
	mov r1, #1
	bl VikingCupStageSelectMenu__EnableRows
	mov r1, #0
	ldr r0, =VikingCupStageSelectMenu__State_Idle
	str r1, [r4, #4]
	str r0, [r4, #0x81c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Fades to black to go back, and to white to go to a course.
NONMATCH_FUNC void VikingCupStageSelectMenu__State_FadeOut(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    if (work->assets->mission == NO_MISSION)
    {
        if (renderCoreGFXControlA.brightness > RENDERCORE_BRIGHTNESS_BLACK)
            renderCoreGFXControlA.brightness--;
    }
    else
    {
        if (renderCoreGFXControlA.brightness < RENDERCORE_BRIGHTNESS_WHITE)
            renderCoreGFXControlA.brightness++;
    }
    renderCoreGFXControlB.brightness = renderCoreGFXControlA.brightness;

    VikingCupStageSelectMenu__AdvanceRowTimer(work);
    VikingCupStageSelectMenu__Draw(work);

    if (MATH_ABS(renderCoreGFXControlA.brightness) >= RENDERCORE_BRIGHTNESS_WHITE)
        work->state = NULL;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0]
	ldr r0, =0x0000FFFF
	ldrh r1, [r1, #4]
	cmp r1, r0
	bne _0217B304
	ldr r1, =renderCoreGFXControlA
	mvn r0, #0xf
	ldrsh r2, [r1, #0x58]
	cmp r2, r0
	subgt r0, r2, #1
	strgth r0, [r1, #0x58]
	b _0217B318
_0217B304:
	ldr r0, =renderCoreGFXControlA
	ldrsh r1, [r0, #0x58]
	cmp r1, #0x10
	addlt r1, r1, #1
	strlth r1, [r0, #0x58]
_0217B318:
	ldr r0, =renderCoreGFXControlA
	ldr r1, =renderCoreGFXControlB
	ldrsh r2, [r0, #0x58]
	mov r0, r4
	strh r2, [r1, #0x58]
	bl VikingCupStageSelectMenu__AdvanceRowTimer
	mov r0, r4
	bl VikingCupStageSelectMenu__Draw
	ldr r0, =renderCoreGFXControlA
	ldrsh r0, [r0, #0x58]
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r0, #0x10
	movge r0, #0
	strge r0, [r4, #0x81c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__State_Idle(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    u16 ship       = work->ship;
    u16 row        = work->row;
    BOOL cancelled = FALSE;
    BOOL moved     = FALSE;
    BOOL chosen    = FALSE;
    u16 course     = GetRowCourse(work, ship, row);

    if ((padInput.btnPress & PAD_BUTTON_B) != 0 || VikingCupStageSelectMenu__IsBackButtonChosen(work))
    {
        cancelled = TRUE;
    }
    else if ((padInput.btnPressRepeat & PAD_KEY_UP) != 0 || VikingCupStageSelectMenu__IsRowTouched(work, 0)
             || (VikingCupStageSelectMenu__CanScrollUp(work) && VikingCupStageSelectMenu__IsUpArrowTouched(work)))
    {
        if (ship == SHIP_JET)
        {
            work->raceRow = 0;
            if (row == 0 && !VikingCupStageSelectMenu__IsRowTouched(work, 0) && work->scroll != 0)
            {
                work->scroll--;
                moved = TRUE;
            }
        }

        if (row != 0)
        {
            row   = 0;
            moved = TRUE;
        }
    }
    else if ((padInput.btnPressRepeat & PAD_KEY_DOWN) != 0 || VikingCupStageSelectMenu__IsRowTouched(work, 1)
             || (VikingCupStageSelectMenu__CanScrollDown(work) && VikingCupStageSelectMenu__IsDownArrowTouched(work)))
    {
        if (ship == SHIP_JET)
        {
            work->raceRow = 1;
            if (row == 1 && !VikingCupStageSelectMenu__IsRowTouched(work, 1) && work->scroll < work->raceCount)
            {
                work->scroll++;
                moved = TRUE;
            }
        }

        if (row != 1)
        {
            row   = 1;
            moved = TRUE;
        }
    }
    else if ((padInput.btnPressRepeat & PAD_KEY_LEFT) != 0 || (padInput.btnPressRepeat & PAD_BUTTON_L) != 0 || VikingCupStageSelectMenu__IsLeftArrowTouched(work))
    {
        if (ship != 0)
            ship--;
        else
            ship = work->shipCount - 1;

        moved = TRUE;
        if (ship != SHIP_JET)
        {
            work->scroll      = 0;
            work->scrollShown = 0;
            work->raceRow     = work->row;
        }
    }
    else if ((padInput.btnPressRepeat & PAD_KEY_RIGHT) != 0 || (padInput.btnPressRepeat & PAD_BUTTON_R) != 0 || VikingCupStageSelectMenu__IsRightArrowTouched(work))
    {
        if (ship >= work->shipCount - 1)
            ship = 0;
        else
            ship++;

        moved = TRUE;
        if (ship != SHIP_JET)
        {
            work->scroll      = 0;
            work->scrollShown = 0;
            work->raceRow     = work->row;
        }
    }
    else if ((padInput.btnPress & PAD_BUTTON_A) != 0 || VikingCupStageSelectMenu__IsRowChosen(work, 0) || VikingCupStageSelectMenu__IsRowChosen(work, 1))
    {
        chosen = TRUE;
    }

    if (moved)
    {
        VikingCupStageSelectMenu__SetCourse(work, GetRowCourse(work, ship, row));
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
    }

    VikingCupStageSelectMenu__AdvanceRowTimer(work);
    VikingCupStageSelectMenu__Draw(work);

    if (cancelled)
    {
        work->assets->mission = NO_MISSION;
        DisableVikingCupMenuButtons(work);
        SetVikingCupMenuState(work, VikingCupStageSelectMenu__State_FadeOut);
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);
    }
    else if (chosen)
    {
        if (row == 0 && work->scroll == 1)
            course = 1;

        work->assets->mission = COURSE_TO_MISSION + course;
        DisableVikingCupMenuButtons(work);
        SetVikingCupMenuState(work, VikingCupStageSelectMenu__State_ShowSelection);
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	mov r10, r0
	add r0, r10, #0x800
	ldrh r0, [r0, #0x20]
	ldrh r9, [r10, #8]
	mov r6, #0
	ldrh r5, [r10, #0xa]
	mov r7, r6
	mov r8, r6
	cmp r0, #0
	add r4, r5, r9, lsl #1
	beq _0217B3E8
	cmp r5, #0
	bne _0217B3C4
	cmp r0, #1
	bls _0217B3C4
	sub r0, r0, #2
	add r0, r10, r0, lsl #1
	add r0, r0, #0x800
	ldrh r0, [r0, #0x28]
	add r0, r0, #8
	mov r0, r0, lsl #0x10
	mov r4, r0, lsr #0x10
	b _0217B3E8
_0217B3C4:
	cmp r5, #1
	bne _0217B3E8
	sub r0, r0, #1
	add r0, r10, r0, lsl #1
	add r0, r0, #0x800
	ldrh r0, [r0, #0x28]
	add r0, r0, #8
	mov r0, r0, lsl #0x10
	mov r4, r0, lsr #0x10
_0217B3E8:
	ldr r0, =padInput
	ldrh r0, [r0, #4]
	tst r0, #2
	bne _0217B408
	mov r0, r10
	bl VikingCupStageSelectMenu__IsBackButtonChosen
	cmp r0, #0
	beq _0217B410
_0217B408:
	mov r6, #1
	b _0217B658
_0217B410:
	ldr r0, =padInput
	ldrh r0, [r0, #8]
	tst r0, #0x40
	bne _0217B454
	mov r0, r10
	mov r1, #0
	bl VikingCupStageSelectMenu__IsRowTouched
	cmp r0, #0
	bne _0217B454
	mov r0, r10
	bl VikingCupStageSelectMenu__CanScrollUp
	cmp r0, #0
	beq _0217B4A8
	mov r0, r10
	bl VikingCupStageSelectMenu__IsUpArrowTouched
	cmp r0, #0
	beq _0217B4A8
_0217B454:
	cmp r9, #0
	bne _0217B498
	add r0, r10, #0x800
	mov r1, #0
	strh r1, [r0, #0x26]
	cmp r5, #0
	bne _0217B498
	mov r0, r10
	bl VikingCupStageSelectMenu__IsRowTouched
	cmp r0, #0
	bne _0217B498
	add r0, r10, #0x800
	ldrh r1, [r0, #0x20]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x20]
	movne r7, #1
_0217B498:
	cmp r5, #0
	movne r5, #0
	movne r7, #1
	b _0217B658
_0217B4A8:
	ldr r0, =padInput
	ldrh r0, [r0, #8]
	tst r0, #0x80
	bne _0217B4EC
	mov r0, r10
	mov r1, #1
	bl VikingCupStageSelectMenu__IsRowTouched
	cmp r0, #0
	bne _0217B4EC
	mov r0, r10
	bl VikingCupStageSelectMenu__CanScrollDown
	cmp r0, #0
	beq _0217B544
	mov r0, r10
	bl VikingCupStageSelectMenu__IsDownArrowTouched
	cmp r0, #0
	beq _0217B544
_0217B4EC:
	cmp r9, #0
	bne _0217B534
	add r0, r10, #0x800
	mov r1, #1
	strh r1, [r0, #0x26]
	cmp r5, #1
	bne _0217B534
	mov r0, r10
	bl VikingCupStageSelectMenu__IsRowTouched
	cmp r0, #0
	bne _0217B534
	add r0, r10, #0x800
	ldrh r2, [r0, #0x20]
	ldrh r1, [r0, #0x24]
	cmp r2, r1
	addlo r1, r2, #1
	strloh r1, [r0, #0x20]
	movlo r7, #1
_0217B534:
	cmp r5, #1
	movne r5, #1
	movne r7, r5
	b _0217B658
_0217B544:
	ldr r0, =padInput
	ldrh r0, [r0, #8]
	tst r0, #0x20
	bne _0217B56C
	tst r0, #0x200
	bne _0217B56C
	mov r0, r10
	bl VikingCupStageSelectMenu__IsLeftArrowTouched
	cmp r0, #0
	beq _0217B5AC
_0217B56C:
	cmp r9, #0
	subne r0, r9, #1
	ldreqh r0, [r10, #0xe]
	mov r7, #1
	subeq r0, r0, #1
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
	cmp r9, #0
	beq _0217B658
	add r0, r10, #0x800
	mov r1, #0
	strh r1, [r0, #0x20]
	strh r1, [r0, #0x22]
	ldrh r1, [r10, #0xa]
	strh r1, [r0, #0x26]
	b _0217B658
_0217B5AC:
	ldr r0, =padInput
	ldrh r0, [r0, #8]
	tst r0, #0x10
	bne _0217B5D4
	tst r0, #0x100
	bne _0217B5D4
	mov r0, r10
	bl VikingCupStageSelectMenu__IsRightArrowTouched
	cmp r0, #0
	beq _0217B61C
_0217B5D4:
	ldrh r0, [r10, #0xe]
	sub r0, r0, #1
	cmp r9, r0
	movge r9, #0
	bge _0217B5F4
	add r0, r9, #1
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
_0217B5F4:
	cmp r9, #0
	mov r7, #1
	beq _0217B658
	add r0, r10, #0x800
	mov r1, #0
	strh r1, [r0, #0x20]
	strh r1, [r0, #0x22]
	ldrh r1, [r10, #0xa]
	strh r1, [r0, #0x26]
	b _0217B658
_0217B61C:
	ldr r0, =padInput
	ldrh r0, [r0, #4]
	tst r0, #1
	bne _0217B654
	mov r0, r10
	mov r1, #0
	bl VikingCupStageSelectMenu__IsRowChosen
	cmp r0, #0
	bne _0217B654
	mov r0, r10
	mov r1, #1
	bl VikingCupStageSelectMenu__IsRowChosen
	cmp r0, #0
	beq _0217B658
_0217B654:
	mov r8, #1
_0217B658:
	cmp r7, #0
	beq _0217B6D8
	add r0, r10, #0x800
	ldrh r0, [r0, #0x20]
	add r1, r5, r9, lsl #1
	cmp r0, #0
	beq _0217B6C8
	cmp r5, #0
	bne _0217B6A4
	cmp r0, #1
	bls _0217B6A4
	sub r0, r0, #2
	add r0, r10, r0, lsl #1
	add r0, r0, #0x800
	ldrh r0, [r0, #0x28]
	add r0, r0, #8
	mov r0, r0, lsl #0x10
	mov r1, r0, lsr #0x10
	b _0217B6C8
_0217B6A4:
	cmp r5, #1
	bne _0217B6C8
	sub r0, r0, #1
	add r0, r10, r0, lsl #1
	add r0, r0, #0x800
	ldrh r0, [r0, #0x28]
	add r0, r0, #8
	mov r0, r0, lsl #0x10
	mov r1, r0, lsr #0x10
_0217B6C8:
	mov r0, r10
	bl VikingCupStageSelectMenu__SetCourse
	mov r0, #2
	bl PlaySysMenuNavSfx
_0217B6D8:
	mov r0, r10
	bl VikingCupStageSelectMenu__AdvanceRowTimer
	mov r0, r10
	bl VikingCupStageSelectMenu__Draw
	cmp r6, #0
	beq _0217B73C
	ldr r2, [r10, #0]
	ldr r3, =0x0000FFFF
	mov r0, r10
	mov r1, #0
	strh r3, [r2, #4]
	bl VikingCupStageSelectMenu__EnableBackButton
	mov r0, r10
	mov r1, #0
	bl VikingCupStageSelectMenu__EnableArrows
	mov r0, r10
	mov r1, #0
	bl VikingCupStageSelectMenu__EnableRows
	mov r0, #0
	str r0, [r10, #4]
	ldr r1, =VikingCupStageSelectMenu__State_FadeOut
	mov r0, #1
	str r1, [r10, #0x81c]
	bl PlaySysMenuNavSfx
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
_0217B73C:
	cmp r8, #0
	ldmeqia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
	cmp r5, #0
	addeq r0, r10, #0x800
	ldreqh r0, [r0, #0x20]
	ldr r2, [r10, #0]
	mov r1, #0
	cmpeq r0, #1
	moveq r4, #1
	add r3, r4, #9
	mov r0, r10
	strh r3, [r2, #4]
	bl VikingCupStageSelectMenu__EnableBackButton
	mov r0, r10
	mov r1, #0
	bl VikingCupStageSelectMenu__EnableArrows
	mov r0, r10
	mov r1, #0
	bl VikingCupStageSelectMenu__EnableRows
	mov r0, #0
	ldr r1, =VikingCupStageSelectMenu__State_ShowSelection
	str r0, [r10, #4]
	str r1, [r10, #0x81c]
	bl PlaySysMenuNavSfx
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__State_ShowSelection(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    VikingCupStageSelectMenu__AdvanceRowTimer(work);
    VikingCupStageSelectMenu__Draw(work);

    if (work->timer < SHOW_SELECTION_TIME)
        work->timer++;
    else
        SetVikingCupMenuState(work, VikingCupStageSelectMenu__State_FadeOut);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl VikingCupStageSelectMenu__AdvanceRowTimer
	mov r0, r4
	bl VikingCupStageSelectMenu__Draw
	ldr r0, [r4, #4]
	cmp r0, #0x20
	addlo r0, r0, #1
	strlo r0, [r4, #4]
	ldmloia sp!, {r4, pc}
	mov r1, #0
	ldr r0, =VikingCupStageSelectMenu__State_FadeOut
	str r1, [r4, #4]
	str r0, [r4, #0x81c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Shows a course. A race is on the row the cursor went to.
NONMATCH_FUNC void VikingCupStageSelectMenu__SetCourse(VikingCupStageSelectMenu *work, u16 course)
{
#ifdef NON_MATCHING
    u16 ship = course / COURSES_PER_SHIP;
    u16 row  = course % COURSES_PER_SHIP;
    if (course >= COURSE_RACE_1)
    {
        ship = SHIP_JET;
        row  = work->raceRow;
    }

    if (row == 0 && work->scroll == 1)
        course = 1;

    if (ship == work->ship && row == work->row && work->scrollShown == work->scroll)
        return;

    if (row != work->row)
        work->rowTimer = 0;
    work->ship        = ship;
    work->row         = row;
    work->scrollShown = work->scroll;

    VikingCupStageSelectMenu__DrawRecords(work, course);

    SetPaletteAnimation(&work->aniPalette, ship);
    AnimatePalette(&work->aniPalette);
    DrawAnimatedPalette(&work->aniPalette);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	cmp r1, #8
	and r2, r1, #1
	addge r0, r5, #0x800
	mov r3, r1, lsl #0xf
	mov r4, r3, lsr #0x10
	ldrgeh r2, [r0, #0x26]
	movge r4, #0
	cmp r2, #0
	addeq r0, r5, #0x800
	ldreqh r0, [r0, #0x20]
	cmpeq r0, #1
	ldrh r0, [r5, #8]
	moveq r1, #1
	cmp r4, r0
	ldreqh ip, [r5, #0xa]
	cmpeq r2, ip
	bne _0217B854
	add r0, r5, #0x800
	ldrh r3, [r0, #0x22]
	ldrh r0, [r0, #0x20]
	cmp r3, r0
	cmpeq r2, ip
	ldmeqia sp!, {r3, r4, r5, pc}
_0217B854:
	ldrh r0, [r5, #0xa]
	cmp r2, r0
	movne r0, #0
	strneh r0, [r5, #0xc]
	strh r4, [r5, #8]
	strh r2, [r5, #0xa]
	add r2, r5, #0x800
	ldrh r3, [r2, #0x20]
	mov r0, r5
	strh r3, [r2, #0x22]
	bl VikingCupStageSelectMenu__DrawRecords
	add r0, r5, #0x26c
	mov r1, r4, lsl #0x10
	add r0, r0, #0x400
	mov r1, r1, lsr #0x10
	bl SetPaletteAnimation
	add r0, r5, #0x26c
	add r0, r0, #0x400
	bl AnimatePalette
	add r0, r5, #0x26c
	add r0, r0, #0x400
	bl DrawAnimatedPalette
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__AdvanceRowTimer(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    work->rowTimer++;
#else
    // clang-format off
	ldrh r1, [r0, #0xc]
	add r1, r1, #1
	strh r1, [r0, #0xc]
	bx lr
// clang-format on
#endif
}

// The name of the ship in kana goes below its picture, in Japanese only.
NONMATCH_FUNC void VikingCupStageSelectMenu__Draw(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    VikingCupStageSelectMenu__DrawSprite(&work->sprites[SPRITE_SHIP_PICTURE], ANI_SHIP_PICTURE + work->ship, SHIP_PICTURE_X, SHIP_PICTURE_Y, TRUE, FALSE);

    if (GetGameLanguage() == OS_LANGUAGE_JAPANESE)
        VikingCupStageSelectMenu__DrawSprite(&work->sprites[SPRITE_SHIP_READING], work->ship, SHIP_READING_X, SHIP_READING_Y, TRUE, FALSE);

    VikingCupStageSelectMenu__DrawSprite(&work->sprites[SPRITE_SHIP_PLATE], ANI_SHIP_PLATE + work->ship, 0, 0, TRUE, FALSE);
    VikingCupStageSelectMenu__DrawSprite(&work->sprites[SPRITE_SHIP_TITLE], ANI_SHIP_TITLE + work->ship, SHIP_TITLE_X, SHIP_TITLE_Y, TRUE, FALSE);
    VikingCupStageSelectMenu__DrawSprite(&work->sprites[SPRITE_TITLE_FRAME], KEEP_ANIMATION, TITLE_FRAME_X, TITLE_FRAME_Y, TRUE, FALSE);
    VikingCupStageSelectMenu__DrawArrows(work);
    VikingCupStageSelectMenu__DrawRows(work);
    VikingCupStageSelectMenu__DrawBackButton(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #1
	str r1, [sp]
	mov r1, #0
	mov r4, r0
	str r1, [sp, #4]
	ldrh r1, [r4, #8]
	add r0, r4, #0x1c
	mov r2, #0x80
	add r1, r1, #2
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r3, #0x28
	bl VikingCupStageSelectMenu__DrawSprite
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	addls pc, pc, r0, lsl #2
	b _0217B934
_0217B910:
	b _0217B928
	b _0217B928
	b _0217B928
	b _0217B928
	b _0217B928
	b _0217B928
_0217B928:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	b _0217B938
_0217B934:
	mov r0, #1
_0217B938:
	cmp r0, #0
	bne _0217B964
	mov r0, #1
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	ldrh r1, [r4, #8]
	add r0, r4, #0x80
	mov r2, #0x80
	mov r3, #0x54
	bl VikingCupStageSelectMenu__DrawSprite
_0217B964:
	ldrh r0, [r4, #8]
	mov r1, #1
	mov r2, #0
	add r0, r0, #0x33
	mov r0, r0, lsl #0x10
	str r1, [sp]
	mov r3, r2
	mov r1, r0, lsr #0x10
	add r0, r4, #0xe4
	str r2, [sp, #4]
	bl VikingCupStageSelectMenu__DrawSprite
	mov r0, #1
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	ldrh r1, [r4, #8]
	add r0, r4, #0x148
	mov r2, #0x28
	add r1, r1, #0x37
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r3, #8
	bl VikingCupStageSelectMenu__DrawSprite
	mov r1, #1
	str r1, [sp]
	mov ip, #0
	add r0, r4, #0x1ac
	rsb r1, r1, #0x10000
	mov r2, #0x20
	mov r3, #4
	str ip, [sp, #4]
	bl VikingCupStageSelectMenu__DrawSprite
	mov r0, r4
	bl VikingCupStageSelectMenu__DrawArrows
	mov r0, r4
	bl VikingCupStageSelectMenu__DrawRows
	mov r0, r4
	bl VikingCupStageSelectMenu__DrawBackButton
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Writes the five records of a course: times or scores.
NONMATCH_FUNC void VikingCupStageSelectMenu__DrawRecords(VikingCupStageSelectMenu *work, u16 course)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < RECORD_COUNT; i++)
    {
        TileCanvas *canvas = &work->canvases[i];

        TileCanvas__Clear(canvas);

        u32 record = VikingCupStageSelectMenu__GetRecord(course, i);
        if (record == NO_RECORD)
        {
            if (VikingCupStageSelectMenu__IsCourseTimed(course))
                FontFile__PrintOnCanvas(&work->font, 0, 0, canvas, CANVAS_TEXT_X, 0, 0, FALSE, FONTFILE_ALIGN_TOP_CENTER, NULL, asc_217EF70);
            else
                FontFile__PrintOnCanvas(&work->font, 0, 0, canvas, CANVAS_TEXT_X, 0, 0, FALSE, FONTFILE_ALIGN_TOP_CENTER, NULL, asc_217EF78);
        }
        else if (VikingCupStageSelectMenu__IsCourseTimed(course))
        {
            s32 time; // a digit in every four bits
            GetSailUnknownValue(&time, record);
            FontFile__PrintOnCanvas(&work->font, 0, 0, canvas, CANVAS_TEXT_X, 0, 0, FALSE, FONTFILE_ALIGN_TOP_CENTER, NULL, aDDDDD, (time >> 16) & 0xF, (time >> 12) & 0xF,
                                    (time >> 8) & 0xF, (time >> 4) & 0xF, time & 0xF);
        }
        else
        {
            if (record > SCORE_MAX)
                record = SCORE_MAX;
            FontFile__PrintOnCanvas(&work->font, 0, 0, canvas, CANVAS_TEXT_X, 0, 0, FALSE, FONTFILE_ALIGN_TOP_CENTER, NULL, a8d_0, record);
        }

        TileCanvas__UploadAll(canvas);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x34
	add r2, r0, #0x318
	mov r8, #0
	ldr r11, =0x05F5E0FF
	mov r10, r1
	add r9, r2, #0x400
	add r5, r0, #0x28c
	mov r6, r8
	mvn r4, #0
_0217BA2C:
	mov r0, r9
	bl TileCanvas__Clear
	mov r1, r8, lsl #0x10
	mov r0, r10
	mov r1, r1, lsr #0x10
	bl VikingCupStageSelectMenu__GetRecord
	mov r7, r0
	cmp r7, r4
	mov r0, r10
	bne _0217BAE0
	bl VikingCupStageSelectMenu__IsCourseTimed
	cmp r0, #0
	mov r0, #0x40
	str r0, [sp]
	mov r1, #0
	mov r0, #0
	beq _0217BAA8
	str r0, [sp, #4]
	str r0, [sp, #8]
	str r0, [sp, #0xc]
	mov r0, #8
	str r0, [sp, #0x10]
	mov r0, #0
	str r0, [sp, #0x14]
	ldr r0, =asc_217EF70
	mov r2, r1
	str r0, [sp, #0x18]
	add r0, r5, #0x400
	mov r3, r9
	bl FontFile__PrintOnCanvas
	b _0217BBC0
_0217BAA8:
	str r0, [sp, #4]
	str r0, [sp, #8]
	str r0, [sp, #0xc]
	mov r0, #8
	str r0, [sp, #0x10]
	mov r0, #0
	str r0, [sp, #0x14]
	ldr r0, =asc_217EF78
	mov r2, r1
	str r0, [sp, #0x18]
	add r0, r5, #0x400
	mov r3, r9
	bl FontFile__PrintOnCanvas
	b _0217BBC0
_0217BAE0:
	bl VikingCupStageSelectMenu__IsCourseTimed
	cmp r0, #0
	beq _0217BB70
	mov r1, r7
	add r0, sp, #0x30
	bl GetSailUnknownValue
	ldr r1, [sp, #0x30]
	mov r2, #0x40
	stmia sp, {r2, r6}
	str r6, [sp, #8]
	str r6, [sp, #0xc]
	mov r2, #8
	str r2, [sp, #0x10]
	ldr r2, =aDDDDD
	str r6, [sp, #0x14]
	str r2, [sp, #0x18]
	mov r2, r1, lsr #0x10
	and r2, r2, #0xf
	str r2, [sp, #0x1c]
	mov r2, r1, lsr #0xc
	and r2, r2, #0xf
	str r2, [sp, #0x20]
	mov r2, r1, lsr #8
	and r2, r2, #0xf
	str r2, [sp, #0x24]
	mov r2, r1, lsr #4
	and r2, r2, #0xf
	str r2, [sp, #0x28]
	and r1, r1, #0xf
	str r1, [sp, #0x2c]
	add r0, r5, #0x400
	mov r1, r6
	mov r2, r6
	mov r3, r9
	bl FontFile__PrintOnCanvas
	b _0217BBC0
_0217BB70:
	mov r0, #0x40
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	str r0, [sp, #8]
	str r0, [sp, #0xc]
	mov r0, #8
	str r0, [sp, #0x10]
	mov r0, #0
	str r0, [sp, #0x14]
	ldr r0, =a8d_0
	mov r1, #0
	cmp r7, r11
	str r0, [sp, #0x18]
	movhi r7, r11
	add r0, r5, #0x400
	mov r2, r1
	mov r3, r9
	str r7, [sp, #0x1c]
	bl FontFile__PrintOnCanvas
_0217BBC0:
	mov r0, r9
	bl TileCanvas__UploadAll
	add r9, r9, #0x30
	add r8, r8, #1
	cmp r8, #5
	blt _0217BA2C
	add sp, sp, #0x34
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Draws a sprite with an animation, or with the one it has if it is KEEP_ANIMATION.
NONMATCH_FUNC void VikingCupStageSelectMenu__DrawSprite(AnimatorSprite *animator, u16 anim, s16 x, s16 y, BOOL animate, BOOL flipX)
{
#ifdef NON_MATCHING
    if (anim != KEEP_ANIMATION && animator->animID != anim)
        AnimatorSprite__SetAnimation(animator, anim);

    if (animate)
        AnimatorSprite__ProcessAnimation(animator, NULL, NULL);

    if (flipX)
        animator->flags |= ANIMATOR_FLAG_FLIP_X;
    else
        animator->flags &= ~ANIMATOR_FLAG_FLIP_X;

    animator->pos.x = x;
    animator->pos.y = y;
    AnimatorSprite__DrawFrame(animator);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr ip, =0x0000FFFF
	mov r6, r0
	mov r5, r2
	cmp r1, ip
	ldrneh r2, [r6, #0xc]
	mov r4, r3
	cmpne r2, r1
	beq _0217BC1C
	bl AnimatorSprite__SetAnimation
_0217BC1C:
	ldr r0, [sp, #0x10]
	cmp r0, #0
	beq _0217BC38
	mov r1, #0
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
_0217BC38:
	ldr r0, [sp, #0x14]
	cmp r0, #0
	ldr r0, [r6, #0x3c]
	orrne r0, r0, #0x80
	biceq r0, r0, #0x80
	str r0, [r6, #0x3c]
	strh r5, [r6, #8]
	mov r0, r6
	strh r4, [r6, #0xa]
	bl AnimatorSprite__DrawFrame
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__EnableRows(VikingCupStageSelectMenu *work, BOOL enabled)
{
#ifdef NON_MATCHING
    if (work->rowsEnabled == enabled)
        return;

    work->rowsEnabled = enabled;
    if (enabled)
        EnableTouchAreas(&work->touchAreas[TOUCH_AREA_ROW_1], &work->touchAreas[TOUCH_AREA_ROW_2]);
    else
        DisableTouchAreas(&work->touchAreas[TOUCH_AREA_ROW_1], &work->touchAreas[TOUCH_AREA_ROW_2]);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x10]
	cmp r0, r1
	ldmeqia sp!, {r4, pc}
	str r1, [r4, #0x10]
	cmp r1, #0
	beq _0217BCBC
	ldr r1, [r4, #0x5a0]
	add r0, r4, #0x18c
	bic r1, r1, #0x40
	str r1, [r4, #0x5a0]
	ldr r1, [r4, #0x5d8]
	add r0, r0, #0x400
	bic r1, r1, #0x40
	str r1, [r4, #0x5d8]
	bl TouchField__ResetArea
	add r0, r4, #0x1c4
	add r0, r0, #0x400
	bl TouchField__ResetArea
	ldmia sp!, {r4, pc}
_0217BCBC:
	add r0, r4, #0x18c
	add r0, r0, #0x400
	bl TouchField__ResetArea
	add r0, r4, #0x1c4
	add r0, r0, #0x400
	bl TouchField__ResetArea
	ldr r0, [r4, #0x5a0]
	orr r0, r0, #0x40
	str r0, [r4, #0x5a0]
	ldr r0, [r4, #0x5d8]
	orr r0, r0, #0x40
	str r0, [r4, #0x5d8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Draws the two rows, the one with the cursor out of its place and with its shadow, and the cursor.
NONMATCH_FUNC void VikingCupStageSelectMenu__DrawRows(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    AnimatorSprite *aniRow1   = &work->sprites[SPRITE_ROW_1];
    AnimatorSprite *aniRow2   = &work->sprites[SPRITE_ROW_2];
    AnimatorSprite *aniShadow = &work->sprites[SPRITE_ROW_SHADOW];
    AnimatorSprite *aniCursor = &work->sprites[SPRITE_ROW_CURSOR];

    s32 raise;
    if (work->rowTimer < ROW_RAISE_TIME_1)
        raise = 0;
    else if (work->rowTimer < ROW_RAISE_TIME_2)
        raise = 1;
    else
        raise = 2;

    u16 anim1;
    u16 anim2;
    if (work->rowsEnabled)
    {
        if (work->row == 0)
        {
            anim1 = ANI_ROW + ROW_ANI_CURSOR;
            anim2 = ANI_ROW + ROW_ANI_COUNT + ROW_ANI_IDLE;
        }
        else
        {
            anim1 = ANI_ROW + ROW_ANI_IDLE;
            anim2 = ANI_ROW + ROW_ANI_COUNT + ROW_ANI_CURSOR;
        }
    }
    else if (work->state == VikingCupStageSelectMenu__State_FadeIn || (work->assets->mission == NO_MISSION && work->state == VikingCupStageSelectMenu__State_FadeOut))
    {
        anim1 = ANI_ROW + ROW_ANI_IDLE;
        anim2 = ANI_ROW + ROW_ANI_COUNT + ROW_ANI_IDLE;
    }
    else
    {
        if (work->row == 0)
        {
            anim1 = ANI_ROW + ROW_ANI_CHOSEN;
            anim2 = ANI_ROW + ROW_ANI_COUNT + ROW_ANI_IDLE;
        }
        else
        {
            anim1 = ANI_ROW + ROW_ANI_IDLE;
            anim2 = ANI_ROW + ROW_ANI_COUNT + ROW_ANI_CHOSEN;
        }
    }

    u16 scroll = work->scroll;
    anim1 += GetRowAnimOffset1(work, scroll);
    anim2 += GetRowAnimOffset2(work, scroll);
    if (aniRow1->animID != anim1)
        AnimatorSprite__SetAnimation(aniRow1, anim1);
    if (aniRow2->animID != anim2)
        AnimatorSprite__SetAnimation(aniRow2, anim2);

    scroll = work->scroll;
    anim1 -= GetRowAnimOffset1(work, scroll);
    anim2 -= GetRowAnimOffset2(work, scroll);

    if (anim1 == ANI_ROW + ROW_ANI_CHOSEN)
        aniRow1->flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
    else
        aniRow1->flags &= ~ANIMATOR_FLAG_DISABLE_LOOPING;

    if (anim2 == ANI_ROW + ROW_ANI_COUNT + ROW_ANI_CHOSEN)
        aniRow2->flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
    else
        aniRow2->flags &= ~ANIMATOR_FLAG_DISABLE_LOOPING;

    if (work->rowTimer == 0)
        AnimatorSprite__SetAnimation(aniCursor, ANI_ROW_CURSOR);

    AnimatorSprite__ProcessAnimation(aniRow1, NULL, NULL);
    AnimatorSprite__ProcessAnimation(aniRow2, NULL, NULL);
    AnimatorSprite__ProcessAnimation(aniShadow, NULL, NULL);
    aniCursor->flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
    AnimatorSprite__ProcessAnimation(aniCursor, NULL, NULL);

    if (anim1 != ANI_ROW + ROW_ANI_IDLE)
    {
        aniRow1->pos.x      = ROW_X - raise;
        aniRow1->pos.y      = ROW_1_Y - raise;
        aniShadow->pos.x    = ROW_X;
        aniShadow->pos.y    = ROW_1_Y;
        aniShadow->oamOrder = SPRITE_ORDER_2;
        AnimatorSprite__DrawFrame(aniShadow);
    }
    else
    {
        aniRow1->pos.x = ROW_X;
        aniRow1->pos.y = ROW_1_Y;
    }
    aniRow1->oamOrder = SPRITE_ORDER_1;
    AnimatorSprite__DrawFrame(aniRow1);

    if (anim2 != ANI_ROW + ROW_ANI_COUNT + ROW_ANI_IDLE)
    {
        aniRow2->pos.x      = ROW_X - raise;
        aniRow2->pos.y      = ROW_2_Y - raise;
        aniShadow->pos.x    = ROW_X;
        aniShadow->pos.y    = ROW_2_Y;
        aniShadow->oamOrder = SPRITE_ORDER_2;
        AnimatorSprite__DrawFrame(aniShadow);
    }
    else
    {
        aniRow2->pos.x = ROW_X;
        aniRow2->pos.y = ROW_2_Y;
    }
    aniRow2->oamOrder = SPRITE_ORDER_1;
    AnimatorSprite__DrawFrame(aniRow2);

    if (work->rowsEnabled)
    {
        if (work->row == 0)
        {
            aniCursor->pos.x = ROW_X;
            aniCursor->pos.y = CURSOR_1_Y;
        }
        else
        {
            aniCursor->pos.x = ROW_X;
            aniCursor->pos.y = CURSOR_2_Y;
        }
        AnimatorSprite__DrawFrame(aniCursor);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	mov r10, r0
	ldrh r0, [r10, #0xc]
	cmp r0, #3
	movlo r11, #0
	blo _0217BD14
	cmp r0, #6
	movlo r11, #1
	movhs r11, #2
_0217BD14:
	ldr r0, [r10, #0x10]
	add r4, r10, #0x274
	cmp r0, #0
	add r5, r10, #0x2d8
	add r6, r10, #0x33c
	add r7, r10, #0x3a0
	beq _0217BD4C
	ldrh r0, [r10, #0xa]
	cmp r0, #0
	moveq r8, #0x22
	moveq r9, #0x23
	movne r8, #0x20
	movne r9, #0x25
	b _0217BD9C
_0217BD4C:
	ldr r2, [r10, #0x81c]
	ldr r0, =VikingCupStageSelectMenu__State_FadeIn
	cmp r2, r0
	beq _0217BD94
	ldr r1, [r10, #0]
	ldr r0, =0x0000FFFF
	ldrh r1, [r1, #4]
	cmp r1, r0
	ldreq r0, =VikingCupStageSelectMenu__State_FadeOut
	cmpeq r2, r0
	beq _0217BD94
	ldrh r0, [r10, #0xa]
	cmp r0, #0
	moveq r8, #0x21
	moveq r9, #0x23
	movne r8, #0x20
	movne r9, #0x24
	b _0217BD9C
_0217BD94:
	mov r8, #0x20
	mov r9, #0x23
_0217BD9C:
	add r0, r10, #0x800
	ldrh r0, [r0, #0x20]
	cmp r0, #1
	bls _0217BDD4
	sub r1, r0, #2
	add r1, r10, r1, lsl #1
	add r1, r1, #0x800
	ldrh r1, [r1, #0x28]
	add r1, r1, r1, lsl #1
	add r1, r1, #0x1b
	add r1, r8, r1
	mov r1, r1, lsl #0x10
	mov r8, r1, lsr #0x10
	b _0217BDE4
_0217BDD4:
	cmp r0, #0
	addne r1, r8, #3
	movne r1, r1, lsl #0x10
	movne r8, r1, lsr #0x10
_0217BDE4:
	cmp r0, #0
	beq _0217BE14
	sub r0, r0, #1
	add r0, r10, r0, lsl #1
	add r0, r0, #0x800
	ldrh r0, [r0, #0x28]
	sub r0, r0, #1
	add r0, r0, r0, lsl #1
	add r0, r0, #0x1b
	add r0, r9, r0
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
_0217BE14:
	ldrh r0, [r4, #0xc]
	cmp r0, r8
	beq _0217BE2C
	mov r0, r4
	mov r1, r8
	bl AnimatorSprite__SetAnimation
_0217BE2C:
	ldrh r0, [r5, #0xc]
	cmp r0, r9
	beq _0217BE44
	mov r0, r5
	mov r1, r9
	bl AnimatorSprite__SetAnimation
_0217BE44:
	add r0, r10, #0x800
	ldrh r0, [r0, #0x20]
	cmp r0, #1
	bls _0217BE7C
	sub r1, r0, #2
	add r1, r10, r1, lsl #1
	add r1, r1, #0x800
	ldrh r1, [r1, #0x28]
	add r1, r1, r1, lsl #1
	add r1, r1, #0x1b
	sub r1, r8, r1
	mov r1, r1, lsl #0x10
	mov r8, r1, lsr #0x10
	b _0217BE8C
_0217BE7C:
	cmp r0, #0
	subne r1, r8, #3
	movne r1, r1, lsl #0x10
	movne r8, r1, lsr #0x10
_0217BE8C:
	cmp r0, #0
	beq _0217BEBC
	sub r0, r0, #1
	add r0, r10, r0, lsl #1
	add r0, r0, #0x800
	ldrh r0, [r0, #0x28]
	sub r0, r0, #1
	add r0, r0, r0, lsl #1
	add r0, r0, #0x1b
	sub r0, r9, r0
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
_0217BEBC:
	ldr r0, [r4, #0x3c]
	cmp r8, #0x21
	orreq r0, r0, #4
	bicne r0, r0, #4
	str r0, [r4, #0x3c]
	ldr r0, [r5, #0x3c]
	cmp r9, #0x24
	orreq r0, r0, #4
	bicne r0, r0, #4
	str r0, [r5, #0x3c]
	ldrh r0, [r10, #0xc]
	cmp r0, #0
	bne _0217BEFC
	mov r0, r7
	mov r1, #0xd
	bl AnimatorSprite__SetAnimation
_0217BEFC:
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r6
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, [r7, #0x3c]
	mov r0, r7
	orr r1, r1, #4
	str r1, [r7, #0x3c]
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	cmp r8, #0x20
	beq _0217BF84
	rsb r0, r11, #0x94
	strh r0, [r4, #8]
	rsb r0, r11, #0x48
	strh r0, [r4, #0xa]
	mov r0, #0x94
	strh r0, [r6, #8]
	mov r1, #0x48
	mov r0, r6
	strh r1, [r6, #0xa]
	mov r1, #2
	strb r1, [r6, #0x57]
	bl AnimatorSprite__DrawFrame
	b _0217BF94
_0217BF84:
	mov r0, #0x94
	strh r0, [r4, #8]
	mov r0, #0x48
	strh r0, [r4, #0xa]
_0217BF94:
	mov r1, #1
	mov r0, r4
	strb r1, [r4, #0x57]
	bl AnimatorSprite__DrawFrame
	cmp r9, #0x23
	beq _0217BFE0
	rsb r0, r11, #0x94
	strh r0, [r5, #8]
	rsb r0, r11, #0x68
	strh r0, [r5, #0xa]
	mov r0, #0x94
	strh r0, [r6, #8]
	mov r1, #0x68
	mov r0, r6
	strh r1, [r6, #0xa]
	mov r1, #2
	strb r1, [r6, #0x57]
	bl AnimatorSprite__DrawFrame
	b _0217BFF0
_0217BFE0:
	mov r0, #0x94
	strh r0, [r5, #8]
	mov r0, #0x68
	strh r0, [r5, #0xa]
_0217BFF0:
	mov r1, #1
	mov r0, r5
	strb r1, [r5, #0x57]
	bl AnimatorSprite__DrawFrame
	ldr r0, [r10, #0x10]
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldrh r0, [r10, #0xa]
	cmp r0, #0
	mov r0, #0x94
	streqh r0, [r7, #8]
	moveq r0, #0x54
	strneh r0, [r7, #8]
	movne r0, #0x74
	strh r0, [r7, #0xa]
	mov r0, r7
	bl AnimatorSprite__DrawFrame
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__EnableArrows(VikingCupStageSelectMenu *work, BOOL enabled)
{
#ifdef NON_MATCHING
    if (work->arrowsEnabled == enabled)
        return;

    work->arrowsEnabled = enabled;
    if (enabled)
    {
        EnableTouchAreas(&work->touchAreas[TOUCH_AREA_LEFT_ARROW], &work->touchAreas[TOUCH_AREA_RIGHT_ARROW]);
        AnimatorSprite__SetAnimation(&work->sprites[SPRITE_SHIP_ARROW], ANI_SHIP_ARROW);
        EnableTouchAreas(&work->touchAreas[TOUCH_AREA_UP_ARROW], &work->touchAreas[TOUCH_AREA_DOWN_ARROW]);
        AnimatorSprite__SetAnimation(&work->sprites[SPRITE_ROW_ARROW], ANI_ROW_ARROW);
    }
    else
    {
        DisableTouchAreas(&work->touchAreas[TOUCH_AREA_LEFT_ARROW], &work->touchAreas[TOUCH_AREA_RIGHT_ARROW]);
        DisableTouchAreas(&work->touchAreas[TOUCH_AREA_UP_ARROW], &work->touchAreas[TOUCH_AREA_DOWN_ARROW]);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x18]
	cmp r0, r1
	ldmeqia sp!, {r4, pc}
	str r1, [r4, #0x18]
	cmp r1, #0
	beq _0217C0E4
	ldr r1, [r4, #0x4f8]
	add r0, r4, #0xe4
	bic r1, r1, #0x40
	str r1, [r4, #0x4f8]
	ldr r1, [r4, #0x530]
	add r0, r0, #0x400
	bic r1, r1, #0x40
	str r1, [r4, #0x530]
	bl TouchField__ResetArea
	add r0, r4, #0x11c
	add r0, r0, #0x400
	bl TouchField__ResetArea
	add r0, r4, #0x210
	mov r1, #0xc
	bl AnimatorSprite__SetAnimation
	ldr r1, [r4, #0x610]
	add r0, r4, #0x1fc
	bic r1, r1, #0x40
	str r1, [r4, #0x610]
	ldr r1, [r4, #0x648]
	add r0, r0, #0x400
	bic r1, r1, #0x40
	str r1, [r4, #0x648]
	bl TouchField__ResetArea
	add r0, r4, #0x234
	add r0, r0, #0x400
	bl TouchField__ResetArea
	add r0, r4, #0x68
	add r0, r0, #0x400
	mov r1, #0x51
	bl AnimatorSprite__SetAnimation
	ldmia sp!, {r4, pc}
_0217C0E4:
	add r0, r4, #0xe4
	add r0, r0, #0x400
	bl TouchField__ResetArea
	add r0, r4, #0x11c
	add r0, r0, #0x400
	bl TouchField__ResetArea
	ldr r1, [r4, #0x4f8]
	add r0, r4, #0x1fc
	orr r1, r1, #0x40
	str r1, [r4, #0x4f8]
	ldr r1, [r4, #0x530]
	add r0, r0, #0x400
	orr r1, r1, #0x40
	str r1, [r4, #0x530]
	bl TouchField__ResetArea
	add r0, r4, #0x234
	add r0, r0, #0x400
	bl TouchField__ResetArea
	ldr r0, [r4, #0x610]
	orr r0, r0, #0x40
	str r0, [r4, #0x610]
	ldr r0, [r4, #0x648]
	orr r0, r0, #0x40
	str r0, [r4, #0x648]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Draws the arrows that change the ship and, with the first one, the ones that move its list. An animation advances
// once a frame, though it is drawn twice.
NONMATCH_FUNC void VikingCupStageSelectMenu__DrawArrows(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    if (!work->arrowsEnabled)
        return;

    AnimatorSprite *aniShipArrow = &work->sprites[SPRITE_SHIP_ARROW];
    aniShipArrow->flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
    VikingCupStageSelectMenu__DrawSprite(aniShipArrow, KEEP_ANIMATION, SHIP_ARROW_LEFT_X, SHIP_ARROW_Y, TRUE, FALSE);
    VikingCupStageSelectMenu__DrawSprite(aniShipArrow, KEEP_ANIMATION, SHIP_ARROW_RIGHT_X, SHIP_ARROW_Y, FALSE, TRUE);

    if (work->ship != SHIP_JET)
        return;

    AnimatorSprite *aniRowArrow = &work->sprites[SPRITE_ROW_ARROW];
    BOOL animate                = TRUE;

    aniRowArrow->flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
    if (work->scroll != 0)
    {
        VikingCupStageSelectMenu__DrawSprite(aniRowArrow, KEEP_ANIMATION, ROW_ARROW_X, ROW_ARROW_UP_Y, TRUE, FALSE);
        animate = FALSE;
    }

    if (work->raceCount != 0 && work->scroll != work->raceCount)
    {
        aniRowArrow->flags ^= ANIMATOR_FLAG_FLIP_Y;
        VikingCupStageSelectMenu__DrawSprite(aniRowArrow, KEEP_ANIMATION, ROW_ARROW_X, ROW_ARROW_DOWN_Y, animate, FALSE);
        aniRowArrow->flags ^= ANIMATOR_FLAG_FLIP_Y;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x18]
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x24c]
	mov r2, #8
	orr r0, r0, #4
	str r0, [r4, #0x24c]
	mov r1, #1
	str r1, [sp]
	mov r5, #0
	mov r3, r2
	add r0, r4, #0x210
	rsb r1, r1, #0x10000
	str r5, [sp, #4]
	bl VikingCupStageSelectMenu__DrawSprite
	mov r0, r5
	mov r1, #1
	stmia sp, {r0, r1}
	add r0, r4, #0x210
	rsb r1, r1, #0x10000
	mov r2, #0xf8
	mov r3, #8
	bl VikingCupStageSelectMenu__DrawSprite
	ldrh r0, [r4, #8]
	cmp r0, #0
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	add r5, r4, #0x68
	ldr r1, [r5, #0x43c]
	add r0, r4, #0x800
	orr r1, r1, #4
	str r1, [r5, #0x43c]
	ldrh r0, [r0, #0x20]
	mov r2, #1
	cmp r0, #0
	beq _0217C20C
	str r2, [sp]
	mov ip, #0
	add r0, r5, #0x400
	rsb r1, r2, #0x10000
	mov r2, #0xac
	mov r3, #0x40
	str ip, [sp, #4]
	bl VikingCupStageSelectMenu__DrawSprite
	mov r2, #0
_0217C20C:
	add r0, r4, #0x800
	ldrh r1, [r0, #0x24]
	cmp r1, #0
	ldrneh r0, [r0, #0x20]
	cmpne r0, r1
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r1, [r5, #0x43c]
	mov r0, #0
	eor r1, r1, #0x100
	str r1, [r5, #0x43c]
	str r2, [sp]
	ldr r1, =0x0000FFFF
	str r0, [sp, #4]
	add r0, r5, #0x400
	mov r2, #0xac
	mov r3, #0x88
	bl VikingCupStageSelectMenu__DrawSprite
	ldr r0, [r5, #0x43c]
	eor r0, r0, #0x100
	str r0, [r5, #0x43c]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC BOOL VikingCupStageSelectMenu__CanScrollUp(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    if (work->ship != SHIP_JET)
        return FALSE;

    return work->scroll != 0;
#else
    // clang-format off
	ldrh r1, [r0, #8]
	cmp r1, #0
	movne r0, #0
	bxne lr
	add r0, r0, #0x800
	ldrh r0, [r0, #0x20]
	cmp r0, #0
	movne r0, #1
	moveq r0, #0
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC BOOL VikingCupStageSelectMenu__CanScrollDown(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    if (work->ship != SHIP_JET)
        return FALSE;

    if (work->raceCount == 0)
        return FALSE;

    return work->scroll < work->raceCount;
#else
    // clang-format off
	ldrh r1, [r0, #8]
	cmp r1, #0
	movne r0, #0
	bxne lr
	add r0, r0, #0x800
	ldrh r1, [r0, #0x24]
	cmp r1, #0
	moveq r0, #0
	bxeq lr
	ldrh r0, [r0, #0x20]
	cmp r0, r1
	movlo r0, #1
	movhs r0, #0
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__EnableBackButton(VikingCupStageSelectMenu *work, BOOL enabled)
{
#ifdef NON_MATCHING
    if (work->backButtonEnabled == enabled)
        return;

    work->backButtonEnabled = enabled;

    TouchArea *area = &work->touchAreas[TOUCH_AREA_BACK_BUTTON];
    if (enabled)
    {
        area->responseFlags &= ~TOUCHAREA_RESPONSE_DISABLED;
        TouchField__ResetArea(area);
    }
    else
    {
        TouchField__ResetArea(area);
        area->responseFlags |= TOUCHAREA_RESPONSE_DISABLED;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x14]
	cmp r0, r1
	ldmeqia sp!, {r4, pc}
	str r1, [r4, #0x14]
	cmp r1, #0
	beq _0217C308
	ldr r1, [r4, #0x568]
	add r0, r4, #0x154
	bic r1, r1, #0x40
	add r0, r0, #0x400
	str r1, [r4, #0x568]
	bl TouchField__ResetArea
	ldmia sp!, {r4, pc}
_0217C308:
	add r0, r4, #0x154
	add r0, r0, #0x400
	bl TouchField__ResetArea
	ldr r0, [r4, #0x568]
	orr r0, r0, #0x40
	str r0, [r4, #0x568]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__DrawBackButton(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    if (!work->backButtonEnabled)
        return;

    AnimatorSprite *aniButton = &work->sprites[SPRITE_BACK_BUTTON];

    u16 anim = VikingCupStageSelectMenu__IsBackButtonHeld(work) ? ANI_BACK_BUTTON_HELD : ANI_BACK_BUTTON;
    if (aniButton->animID != anim)
        AnimatorSprite__SetAnimation(aniButton, anim);

    AnimatorSprite__ProcessAnimation(aniButton, NULL, NULL);
    aniButton->pos.x = BACK_BUTTON_X;
    aniButton->pos.y = BACK_BUTTON_Y;
    AnimatorSprite__DrawFrame(aniButton);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, [r0, #0x14]
	cmp r1, #0
	ldmeqia sp!, {r4, pc}
	add r1, r0, #4
	add r4, r1, #0x400
	bl VikingCupStageSelectMenu__IsBackButtonHeld
	cmp r0, #0
	movne r0, #1
	moveq r0, #0
	mov r0, r0, lsl #0x10
	ldrh r2, [r4, #0xc]
	mov r1, r0, lsr #0x10
	cmp r2, r0, lsr #16
	beq _0217C368
	mov r0, r4
	bl AnimatorSprite__SetAnimation
_0217C368:
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r1, #0x10
	mov r0, r4
	strh r1, [r4, #8]
	mov r1, #0xb0
	strh r1, [r4, #0xa]
	bl AnimatorSprite__DrawFrame
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupStageSelectMenu__InitTouchAreas(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    work->rowsEnabled       = FALSE;
    work->backButtonEnabled = FALSE;
    work->arrowsEnabled     = FALSE;

    TouchField__Init(&work->touchField);
    work->touchField.mode = TOUCHFIELD_MODE_0;
    InitTouchRect(&work->touchAreas[TOUCH_AREA_LEFT_ARROW], &work->touchField, TOUCH_LEFT_X, TOUCH_SHIP_ARROW_Y, TOUCH_SIZE, TOUCH_SIZE);
    InitTouchRect(&work->touchAreas[TOUCH_AREA_RIGHT_ARROW], &work->touchField, TOUCH_RIGHT_X, TOUCH_SHIP_ARROW_Y, TOUCH_SIZE, TOUCH_SIZE);
    InitTouchRect(&work->touchAreas[TOUCH_AREA_BACK_BUTTON], &work->touchField, TOUCH_BACK_X, TOUCH_BACK_Y, TOUCH_SIZE, TOUCH_SIZE);
    InitTouchRect(&work->touchAreas[TOUCH_AREA_ROW_1], &work->touchField, ROW_X, ROW_1_Y, ROW_WIDTH, TOUCH_SIZE);
    InitTouchRect(&work->touchAreas[TOUCH_AREA_ROW_2], &work->touchField, ROW_X, ROW_2_Y, ROW_WIDTH, TOUCH_SIZE);
    InitTouchRect(&work->touchAreas[TOUCH_AREA_UP_ARROW], &work->touchField, TOUCH_ROW_ARROW_X, TOUCH_ROW_ARROW_UP_Y, TOUCH_SIZE, TOUCH_SIZE);
    InitTouchRect(&work->touchAreas[TOUCH_AREA_DOWN_ARROW], &work->touchField, TOUCH_ROW_ARROW_X, TOUCH_ROW_ARROW_DOWN_Y, TOUCH_SIZE, TOUCH_SIZE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x18
	mov r4, r0
	mov r1, #0
	str r1, [r4, #0x10]
	add r0, r4, #0xcc
	str r1, [r4, #0x14]
	add r0, r0, #0x400
	str r1, [r4, #0x18]
	bl TouchField__Init
	mov r3, #8
	mov r1, #0
	str r1, [r4, #0x4d8]
	add r2, r3, #0x18
	mov r0, r2
	strh r2, [sp, #0xc]
	add r5, r4, #0xe4
	strh r0, [sp, #0xe]
	strh r3, [sp, #8]
	strh r3, [sp, #0xa]
	str r1, [sp]
	ldr r2, =TouchField__PointInRect
	add r3, sp, #8
	add r0, r5, #0x400
	str r1, [sp, #4]
	bl TouchField__InitAreaShape
	add r0, r4, #0xcc
	ldr r2, =0x0000FFFF
	add r0, r0, #0x400
	add r1, r5, #0x400
	bl TouchField__AddArea
	ldr r1, [r5, #0x414]
	mov r0, #0xe0
	orr r1, r1, #0x40
	str r1, [r5, #0x414]
	strh r0, [sp, #8]
	add r0, r0, #0x18
	strh r0, [sp, #0xc]
	mov r0, #8
	strh r0, [sp, #0xa]
	add r0, r0, #0x18
	strh r0, [sp, #0xe]
	add r5, r4, #0x11c
	mov r1, #0
	str r1, [sp]
	ldr r2, =TouchField__PointInRect
	add r0, r5, #0x400
	add r3, sp, #8
	str r1, [sp, #4]
	bl TouchField__InitAreaShape
	add r0, r4, #0xcc
	ldr r2, =0x0000FFFF
	add r0, r0, #0x400
	add r1, r5, #0x400
	bl TouchField__AddArea
	ldr r1, [r5, #0x414]
	mov r0, #4
	orr r1, r1, #0x40
	str r1, [r5, #0x414]
	strh r0, [sp, #8]
	add r0, r0, #0x18
	strh r0, [sp, #0xc]
	mov r0, #0xa4
	strh r0, [sp, #0xa]
	add r0, r0, #0x18
	strh r0, [sp, #0xe]
	add r5, r4, #0x154
	mov r1, #0
	str r1, [sp]
	ldr r2, =TouchField__PointInRect
	add r0, r5, #0x400
	add r3, sp, #8
	str r1, [sp, #4]
	bl TouchField__InitAreaShape
	add r0, r4, #0xcc
	ldr r2, =0x0000FFFF
	add r0, r0, #0x400
	add r1, r5, #0x400
	bl TouchField__AddArea
	ldr r0, [r5, #0x414]
	mov r3, #0x94
	orr r0, r0, #0x40
	str r0, [r5, #0x414]
	mov r2, #0x48
	add r1, r3, #0x30
	add r0, r2, #0x18
	strh r3, [sp, #8]
	strh r2, [sp, #0xa]
	strh r1, [sp, #0xc]
	add r5, r4, #0x18c
	strh r0, [sp, #0xe]
	mov r1, #0
	str r1, [sp]
	ldr r2, =TouchField__PointInRect
	add r3, sp, #8
	add r0, r5, #0x400
	str r1, [sp, #4]
	bl TouchField__InitAreaShape
	add r0, r4, #0xcc
	ldr r2, =0x0000FFFF
	add r0, r0, #0x400
	add r1, r5, #0x400
	bl TouchField__AddArea
	ldr r1, [r5, #0x414]
	mov r0, #0x94
	orr r1, r1, #0x40
	str r1, [r5, #0x414]
	strh r0, [sp, #8]
	add r0, r0, #0x30
	strh r0, [sp, #0xc]
	mov r0, #0x68
	strh r0, [sp, #0xa]
	add r0, r0, #0x18
	strh r0, [sp, #0xe]
	add r5, r4, #0x1c4
	mov r1, #0
	str r1, [sp]
	ldr r2, =TouchField__PointInRect
	add r0, r5, #0x400
	add r3, sp, #8
	str r1, [sp, #4]
	bl TouchField__InitAreaShape
	add r0, r4, #0xcc
	ldr r2, =0x0000FFFF
	add r0, r0, #0x400
	add r1, r5, #0x400
	bl TouchField__AddArea
	ldr r1, [r5, #0x414]
	mov r0, #0xa0
	orr r1, r1, #0x40
	str r1, [r5, #0x414]
	strh r0, [sp, #8]
	add r0, r0, #0x18
	strh r0, [sp, #0xc]
	mov r0, #0x28
	strh r0, [sp, #0xa]
	add r0, r0, #0x18
	strh r0, [sp, #0xe]
	add r5, r4, #0x1fc
	mov r1, #0
	str r1, [sp]
	ldr r2, =TouchField__PointInRect
	add r0, r5, #0x400
	add r3, sp, #8
	str r1, [sp, #4]
	bl TouchField__InitAreaShape
	add r0, r4, #0xcc
	ldr r2, =0x0000FFFF
	add r0, r0, #0x400
	add r1, r5, #0x400
	bl TouchField__AddArea
	ldr r0, [r5, #0x414]
	mov r3, #0xa0
	orr r0, r0, #0x40
	str r0, [r5, #0x414]
	mov r2, #0x88
	add r1, r3, #0x18
	add r0, r2, #0x18
	strh r3, [sp, #8]
	strh r2, [sp, #0xa]
	strh r1, [sp, #0xc]
	add r5, r4, #0x234
	strh r0, [sp, #0xe]
	mov r1, #0
	str r1, [sp]
	ldr r2, =TouchField__PointInRect
	add r3, sp, #8
	add r0, r5, #0x400
	str r1, [sp, #4]
	bl TouchField__InitAreaShape
	add r0, r4, #0xcc
	ldr r2, =0x0000FFFF
	add r0, r0, #0x400
	add r1, r5, #0x400
	bl TouchField__AddArea
	ldr r0, [r5, #0x414]
	orr r0, r0, #0x40
	str r0, [r5, #0x414]
	add sp, sp, #0x18
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC BOOL VikingCupStageSelectMenu__IsBackButtonHeld(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    TouchAreaResponseFlags flags = work->touchAreas[TOUCH_AREA_BACK_BUTTON].responseFlags;

    if ((flags & TOUCHAREA_RESPONSE_CHECK_RECT2) == 0 && (flags & TOUCHAREA_RESPONSE_IN_BOUNDS) != 0)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	ldr r0, [r0, #0x568]
	tst r0, #0x800
	bne _0217C684
	tst r0, #0x10
	movne r0, #1
	bxne lr
_0217C684:
	mov r0, #0
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC BOOL VikingCupStageSelectMenu__IsBackButtonChosen(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    return (work->touchAreas[TOUCH_AREA_BACK_BUTTON].responseFlags & TOUCHAREA_RESPONSE_40000) != 0;
#else
    // clang-format off
	ldr r0, [r0, #0x568]
	tst r0, #0x40000
	movne r0, #1
	moveq r0, #0
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC BOOL VikingCupStageSelectMenu__IsRowTouched(VikingCupStageSelectMenu *work, s32 row)
{
#ifdef NON_MATCHING
    return (work->touchAreas[TOUCH_AREA_ROW_1 + row].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) != 0;
#else
    // clang-format off
	add r2, r1, #3
	mov r1, #0x38
	mla r0, r2, r1, r0
	ldr r0, [r0, #0x4f8]
	tst r0, #0x400000
	movne r0, #1
	moveq r0, #0
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC BOOL VikingCupStageSelectMenu__IsRowChosen(VikingCupStageSelectMenu *work, s32 row)
{
#ifdef NON_MATCHING
    return (work->touchAreas[TOUCH_AREA_ROW_1 + row].responseFlags & TOUCHAREA_RESPONSE_40000) != 0;
#else
    // clang-format off
	add r2, r1, #3
	mov r1, #0x38
	mla r0, r2, r1, r0
	ldr r0, [r0, #0x4f8]
	tst r0, #0x40000
	movne r0, #1
	moveq r0, #0
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC BOOL VikingCupStageSelectMenu__IsLeftArrowTouched(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    return (work->touchAreas[TOUCH_AREA_LEFT_ARROW].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) != 0;
#else
    // clang-format off
	ldr r0, [r0, #0x4f8]
	tst r0, #0x400000
	movne r0, #1
	moveq r0, #0
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC BOOL VikingCupStageSelectMenu__IsRightArrowTouched(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    return (work->touchAreas[TOUCH_AREA_RIGHT_ARROW].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) != 0;
#else
    // clang-format off
	ldr r0, [r0, #0x530]
	tst r0, #0x400000
	movne r0, #1
	moveq r0, #0
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC BOOL VikingCupStageSelectMenu__IsUpArrowTouched(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    if (work->raceCount == 0)
        return FALSE;

    if (work->ship != SHIP_JET)
        return FALSE;

    return (work->touchAreas[TOUCH_AREA_UP_ARROW].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_3) != 0;
#else
    // clang-format off
	add r1, r0, #0x800
	ldrh r2, [r1, #0x24]
	add r1, r0, #0x1fc
	cmp r2, #0
	moveq r0, #0
	bxeq lr
	ldrh r0, [r0, #8]
	cmp r0, #0
	movne r0, #0
	bxne lr
	ldr r0, [r1, #0x414]
	tst r0, #0x200000
	movne r0, #1
	moveq r0, #0
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC BOOL VikingCupStageSelectMenu__IsDownArrowTouched(VikingCupStageSelectMenu *work)
{
#ifdef NON_MATCHING
    if (work->raceCount == 0)
        return FALSE;

    if (work->ship != SHIP_JET)
        return FALSE;

    return (work->touchAreas[TOUCH_AREA_DOWN_ARROW].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_3) != 0;
#else
    // clang-format off
	add r1, r0, #0x800
	ldrh r2, [r1, #0x24]
	add r1, r0, #0x234
	cmp r2, #0
	moveq r0, #0
	bxeq lr
	ldrh r0, [r0, #8]
	cmp r0, #0
	movne r0, #0
	bxne lr
	ldr r0, [r1, #0x414]
	tst r0, #0x200000
	movne r0, #1
	moveq r0, #0
	bx lr
// clang-format on
#endif
}

// Whether a ship was built.
NONMATCH_FUNC BOOL VikingCupStageSelectMenu__CheckShipUnlocked(u32 ship)
{
#ifdef NON_MATCHING
    s32 progress = SaveGame__GetSystemGameProgress();

    switch (ship)
    {
        case SHIP_JET:
            if (progress >= SAVE_PROGRESS_2)
                return TRUE;
            break;

        case SHIP_BOAT:
            if (progress >= SAVE_PROGRESS_9)
                return TRUE;
            break;

        case SHIP_HOVER:
            if (progress >= SAVE_PROGRESS_22)
                return TRUE;
            break;

        case SHIP_SUBMARINE:
            if (progress >= SAVE_PROGRESS_26)
                return TRUE;
            break;
    }

    return FALSE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl SaveGame__GetSystemGameProgress
	cmp r4, #3
	addls pc, pc, r4, lsl #2
	b _0217C7E4
_0217C798:
	b _0217C7A8
	b _0217C7B8
	b _0217C7C8
	b _0217C7D8
_0217C7A8:
	cmp r0, #2
	blt _0217C7E4
	mov r0, #1
	ldmia sp!, {r4, pc}
_0217C7B8:
	cmp r0, #9
	blt _0217C7E4
	mov r0, #1
	ldmia sp!, {r4, pc}
_0217C7C8:
	cmp r0, #0x16
	blt _0217C7E4
	mov r0, #1
	ldmia sp!, {r4, pc}
_0217C7D8:
	cmp r0, #0x1a
	movge r0, #1
	ldmgeia sp!, {r4, pc}
_0217C7E4:
	mov r0, #0
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// One of the five records of a course, by its place from 0, or NO_RECORD.
NONMATCH_FUNC u32 VikingCupStageSelectMenu__GetRecord(u16 course, u16 rank)
{
#ifdef NON_MATCHING
    const VikingCupMenuCourseRecord *config = &VikingCupStageSelectMenu__courseRecords[course];

    u32 record = 0;
    switch (config->ship)
    {
        case SHIP_JET:
            record = SaveGame__GetVikingCupJetskiRecord(config->id, rank);
            break;

        case SHIP_BOAT:
            record = SaveGame__GetVikingCupSailboatRecord(config->id, rank);
            break;

        case SHIP_HOVER:
            record = SaveGame__GetVikingCupHovercraftRecord(config->id, rank);
            break;

        case SHIP_SUBMARINE:
            record = SaveGame__GetVikingCupSubmarineRecord(config->id, rank);
            break;
    }

    if (record == 0)
        record = NO_RECORD;

    return record;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x3c
	ldr r4, =VikingCupStageSelectMenu__courseRecords
	add lr, sp, #0
	mov r5, #0
	mov ip, #0xf
_0217C804:
	ldrh r3, [r4, #0]
	ldrh r2, [r4, #2]
	add r4, r4, #4
	strh r3, [lr]
	strh r2, [lr, #2]
	add lr, lr, #4
	subs ip, ip, #1
	bne _0217C804
	add r2, sp, #0
	mov r3, r0, lsl #2
	ldrh r0, [r2, r3]
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	b _0217C898
_0217C83C:
	b _0217C84C
	b _0217C860
	b _0217C874
	b _0217C888
_0217C84C:
	add r0, sp, #2
	ldrh r0, [r0, r3]
	bl SaveGame__GetVikingCupJetskiRecord
	mov r5, r0
	b _0217C898
_0217C860:
	add r0, sp, #2
	ldrh r0, [r0, r3]
	bl SaveGame__GetVikingCupSailboatRecord
	mov r5, r0
	b _0217C898
_0217C874:
	add r0, sp, #2
	ldrh r0, [r0, r3]
	bl SaveGame__GetVikingCupHovercraftRecord
	mov r5, r0
	b _0217C898
_0217C888:
	add r0, sp, #2
	ldrh r0, [r0, r3]
	bl SaveGame__GetVikingCupSubmarineRecord
	mov r5, r0
_0217C898:
	cmp r5, #0
	mvneq r5, #0
	mov r0, r5
	add sp, sp, #0x3c
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// The course the player comes from, or the first.
NONMATCH_FUNC u16 VikingCupStageSelectMenu__GetLastCourse(void)
{
#ifdef NON_MATCHING
    u16 mission = gameState.vikingCupID;

    if (mission < COURSE_TO_MISSION)
        return 0;

    if (mission > COURSE_TO_MISSION + COURSE_COUNT - 1)
        return 0;

    return mission - COURSE_TO_MISSION;
#else
    // clang-format off
	ldr r0, =gameState
	ldr r0, [r0, #0xc4]
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #9
	movlo r0, #0
	bxlo lr
	cmp r0, #0x17
	movhi r0, #0
	subls r0, r0, #9
	bx lr
// clang-format on
#endif
}

// The records of the first ship are times, and the ones of the other three are scores.
NONMATCH_FUNC BOOL VikingCupStageSelectMenu__IsCourseTimed(u16 course)
{
#ifdef NON_MATCHING
    if (course >= COURSES_PER_SHIP && course < COURSE_RACE_1)
        return FALSE;

    return TRUE;
#else
    // clang-format off
	cmp r0, #2
	blt _0217C8F4
	cmp r0, #7
	movle r0, #0
	bxle lr
_0217C8F4:
	mov r0, #1
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupMenu__Create(void)
{
#ifdef NON_MATCHING
    Task *task = TaskCreate(VikingCupMenu__Main, NULL, TASK_FLAG_NONE, 0, PRIORITY_MAIN, TASK_GROUP(0), VikingCupMenu);

    VikingCupMenu *work = TaskGetWork(task, VikingCupMenu);
    VikingCupMenu__SetupDisplay();
    MenuBackground__Load(&work->background, BACKGROUND_3, BACKGROUND_3, MENUBACKGROUND_MENU);
    LoadSysSoundVillage();
    PlaySysVillageTrack(FALSE);
    VikingCupMenu__LoadAssets(&work->assets);
    VikingCupStageSelectMenu__Create(&work->assets, 0);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	mov r0, #0x40
	mov r1, #0
	str r0, [sp]
	ldr r0, =VikingCupMenu__Main
	mov r2, r1
	mov r3, r1
	str r1, [sp, #4]
	mov r4, #0xbc
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	bl VikingCupMenu__SetupDisplay
	mov r1, #3
	mov r2, r1
	add r0, r4, #0x10
	mov r3, #0
	bl MenuBackground__Load
	bl LoadSysSoundVillage
	mov r0, #0
	bl PlaySysVillageTrack
	mov r0, r4
	bl VikingCupMenu__LoadAssets
	mov r0, r4
	mov r1, #0
	bl VikingCupStageSelectMenu__Create
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void VikingCupMenu__SetupDisplay(void)
{
#ifdef NON_MATCHING
    VRAMSystem__Init(VRAM_MODE_0);

    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x18000);
    G2_SetBG0Priority(0);
    G2_SetBG1Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(3);
    GX_SetVisiblePlane(GX_PLANEMASK_BG3);
    MI_CpuClear16(renderCoreGFXControlA.bgPosition, sizeof(renderCoreGFXControlA.bgPosition));

    GXS_SetGraphicsMode(GX_BGMODE_0);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x18000);
    G2S_SetBG0Priority(0);
    G2S_SetBG1Priority(1);
    G2S_SetBG2Priority(2);
    G2S_SetBG3Priority(3);
    GXS_SetVisiblePlane(GX_PLANEMASK_BG3);
    MI_CpuClear16(renderCoreGFXControlB.bgPosition, sizeof(renderCoreGFXControlB.bgPosition));
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r0, #0
	bl VRAMSystem__Init
	mov r1, #0
	mov r2, r1
	mov r0, #1
	bl GX_SetGraphicsMode
	ldr r3, =0x0400000E
	mov ip, #0x4000000
	ldrh r0, [r3, #0]
	sub r2, r3, #6
	sub r5, r3, #4
	and r0, r0, #0x43
	orr r0, r0, #0x18
	orr r0, r0, #0x4000
	strh r0, [r3]
	ldrh r0, [r2, #0]
	sub r4, r3, #2
	ldr r1, =renderCoreGFXControlA
	bic r0, r0, #3
	strh r0, [r2]
	ldrh lr, [r5]
	mov r0, #0
	mov r2, #0x10
	bic lr, lr, #3
	orr lr, lr, #1
	strh lr, [r5]
	ldrh lr, [r4]
	bic lr, lr, #3
	orr lr, lr, #2
	strh lr, [r4]
	ldrh lr, [r3]
	bic lr, lr, #3
	orr lr, lr, #3
	strh lr, [r3]
	ldr r3, [ip]
	bic r3, r3, #0x1f00
	orr r3, r3, #0x800
	str r3, [ip]
	bl MIi_CpuClear16
	mov r0, #0
	bl GXS_SetGraphicsMode
	ldr r0, =0x0400100E
	ldrh r1, [r0, #0]
	sub lr, r0, #6
	sub ip, r0, #4
	and r1, r1, #0x43
	orr r1, r1, #0x18
	orr r1, r1, #0x4000
	strh r1, [r0]
	ldrh r2, [lr]
	sub r3, r0, #2
	sub r1, r0, #0xe
	bic r2, r2, #3
	strh r2, [lr]
	ldrh r2, [ip]
	bic r2, r2, #3
	orr r2, r2, #1
	strh r2, [ip]
	ldrh r2, [r3, #0]
	bic r2, r2, #3
	orr r2, r2, #2
	strh r2, [r3]
	ldrh r2, [r0, #0]
	bic r2, r2, #3
	orr r2, r2, #3
	strh r2, [r0]
	ldr r0, [r1, #0]
	bic r0, r0, #0x1f00
	orr r0, r0, #0x800
	str r0, [r1]
	ldr r1, =renderCoreGFXControlB
	mov r0, #0
	mov r2, #0x10
	bl MIi_CpuClear16
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Once a course is chosen goes to it; otherwise, back to the village.
NONMATCH_FUNC void VikingCupMenu__Main(void)
{
#ifdef NON_MATCHING
    VikingCupMenu *work = TaskGetWorkCurrent(VikingCupMenu);

    if (VikingCupStageSelectMenu__IsFinished(&work->assets))
    {
        u16 mission = VikingCupStageSelectMenu__GetMission(&work->assets);
        VikingCupMenu__ReleaseAssets(&work->assets);
        MenuBackground__Release(&work->background);
        DestroyCurrentTask();

        if (mission != NO_MISSION)
        {
            ReleaseSysSound();
            InitSailEvent(mission);
            RequestSysEventChange(1);
        }
        else
        {
            gameState.talk.state.hubStartAction = HUB_STARTACTION_RESUME_HUB;
            RequestSysEventChange(0);
        }
        NextSysEvent();
    }
    else
    {
        MenuBackground__Process(&work->background);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	bl GetCurrentTaskWork_
	mov r5, r0
	bl VikingCupStageSelectMenu__IsFinished
	cmp r0, #0
	beq _0217CB30
	mov r0, r5
	bl VikingCupStageSelectMenu__GetMission
	mov r4, r0
	mov r0, r5
	bl VikingCupMenu__ReleaseAssets
	add r0, r5, #0x10
	bl MenuBackground__Release
	bl DestroyCurrentTask
	ldr r0, =0x0000FFFF
	cmp r4, r0
	beq _0217CB14
	bl ReleaseSysSound
	mov r0, r4
	bl InitSailEvent
	mov r0, #1
	bl RequestSysEventChange
	b _0217CB28
_0217CB14:
	ldr r1, =gameState
	mov r2, #1
	mov r0, #0
	strb r2, [r1, #0xdc]
	bl RequestSysEventChange
_0217CB28:
	bl NextSysEvent
	ldmia sp!, {r3, r4, r5, pc}
_0217CB30:
	add r0, r5, #0x10
	bl MenuBackground__Process
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}
