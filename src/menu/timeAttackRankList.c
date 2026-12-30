#include <menu/timeAttackRankList.h>
#include <menu/stageClear.h>
#include <game/file/archiveFile.h>
#include <game/game/gameState.h>
#include <game/graphics/spriteUnknown.h>
#include <game/system/allocator.h>
#include <game/text/fontAnimator.h>
#include <game/util/akUtil.h>
#include <game/util/tweenTask.h>
#include <stage/player/player.h>

// --------------------
// CONSTANTS
// --------------------

// file of bb/dmwf_rank_lang.bb, and the one of that archive with the sprites
#define RANK_LANG_FILE_ARCHIVE 6
#define ARCHIVE_FILE_SPRITES   1

// the picture of a time, in tiles, and its text in pixels
#define TIME_WIDTH       0x1B
#define TIME_HEIGHT      2
#define TIME_TEXT_X      0x78
#define TIME_LINE_HEIGHT 0x10
#define TIME_ORIGIN_X    0x6C
#define TIME_PALETTE     1 // of FontAnimator__Palettes
#define TIME_COLOR_COUNT 4

#define AREA_LEFT   0x14
#define AREA_TOP    0x2C
#define AREA_RIGHT  0xEC
#define AREA_BOTTOM 0x94

#define SLIDE_DISTANCE   HW_LCD_HEIGHT
#define SLIDE_DURATION   16
#define SLIDE_LINE_DELAY 4 // frames a line starts after the one before

#define PRIORITY_ANIMATE (TASK_PRIORITY_UPDATE_LIST_START + 0x4001)
#define PRIORITY_SLIDE   (TASK_PRIORITY_UPDATE_LIST_START + 0x4002)
#define PRIORITY_DRAW    (TASK_PRIORITY_UPDATE_LIST_START + 0x4081)

// --------------------
// ENUMS
// --------------------

enum TimeAttackRankListAnim_
{
    RANKLIST_ANI_LINE         = 1,
    RANKLIST_ANI_LINE_SONIC   = 7,
    RANKLIST_ANI_LINE_BLAZE   = 8,
    RANKLIST_ANI_RANK_1       = 9,
    RANKLIST_ANI_RANK_2       = 10,
    RANKLIST_ANI_RANK_3       = 11,
    RANKLIST_ANI_RANK_4       = 12,
    RANKLIST_ANI_RANK_5       = 13,
};

// --------------------
// STRUCTS
// --------------------

typedef struct TimeAttackRankListSpriteConfig_
{
    u16 file;
    u16 anim;
    s16 x; // from its line
    s16 y;
    u8 paletteRow;
    u8 oamOrder;
} TimeAttackRankListSpriteConfig;

// --------------------
// VARIABLES
// --------------------

static const TimeAttackRankListSpriteConfig TimeAttackRankList__spriteConfig[TIMEATTACKRANKLIST_SPRITE_COUNT] = {
    [TIMEATTACKRANKLIST_SPRITE_LINE_CHOSEN] = { ARCHIVE_FILE_SPRITES, RANKLIST_ANI_LINE, -112, 0, 3, SPRITE_ORDER_3 },
    [TIMEATTACKRANKLIST_SPRITE_LINE]        = { ARCHIVE_FILE_SPRITES, RANKLIST_ANI_LINE, -112, 0, 2, SPRITE_ORDER_3 },
    [TIMEATTACKRANKLIST_SPRITE_RANK_1]      = { ARCHIVE_FILE_SPRITES, RANKLIST_ANI_RANK_1, -96, 0, 7, SPRITE_ORDER_2 },
    [TIMEATTACKRANKLIST_SPRITE_RANK_2]      = { ARCHIVE_FILE_SPRITES, RANKLIST_ANI_RANK_2, -96, 0, 7, SPRITE_ORDER_2 },
    [TIMEATTACKRANKLIST_SPRITE_RANK_3]      = { ARCHIVE_FILE_SPRITES, RANKLIST_ANI_RANK_3, -96, 0, 7, SPRITE_ORDER_2 },
    [TIMEATTACKRANKLIST_SPRITE_RANK_4]      = { ARCHIVE_FILE_SPRITES, RANKLIST_ANI_RANK_4, -96, 0, 7, SPRITE_ORDER_2 },
    [TIMEATTACKRANKLIST_SPRITE_RANK_5]      = { ARCHIVE_FILE_SPRITES, RANKLIST_ANI_RANK_5, -96, 0, 7, SPRITE_ORDER_2 },
};

static const char aBbDmwfRankLang[]              = "/bb/dmwf_rank_lang.bb";
static const char TimeAttackRankList__noTimeText[] = "-'--\"--";
static const char TimeAttackRankList__timeText[]   = "%d'%02d\"%02d";

// --------------------
// FUNCTION DECLS
// --------------------

static void TimeAttackRankList__OnSlidIn(TweenTaskEvent event, TweenTask *tween, void *arg);
static void TimeAttackRankList__OnSlidOut(TweenTaskEvent event, TweenTask *tween, void *arg);
static void TimeAttackRankList__Main_Animate(void);
static void TimeAttackRankList__Main_Draw(void);

// --------------------
// INLINE FUNCTIONS
// --------------------

#ifdef NON_MATCHING
// Prints each record's time in its picture
RUSH_INLINE void PrintTimes(TimeAttackRankList *work, FontFile *font, BOOL useEngineB, u16 paletteRow)
{
    GXRgb palette[1 + TIME_COLOR_COUNT]; // the first one isn't seen
    MI_CpuClear16(palette, sizeof(palette));
    MI_CpuCopy16(FontAnimator__Palettes[TIME_PALETTE], &palette[1], TIME_COLOR_COUNT * sizeof(GXRgb));

    void *pixels = HeapAllocHead(HEAP_USER, TIME_WIDTH * TIME_HEIGHT * sizeof(GXCharFmt16));

    for (u32 i = 0; i < TIMEATTACKRANKLIST_RANK_COUNT; i++)
    {
        SpritePicture *picture = &work->timePicture[i];

        MI_CpuClearFast(pixels, TIME_WIDTH * TIME_HEIGHT * sizeof(GXCharFmt16));

        if (work->records[i].time == 0)
        {
            FontFile__Print(font, 0, TIME_LINE_HEIGHT, pixels, TIME_WIDTH, TIME_HEIGHT, TIME_TEXT_X, 0, 0, FALSE, FONTFILE_ALIGN_TOP_CENTER, NULL, TimeAttackRankList__noTimeText);
        }
        else
        {
            u16 minutes, seconds, centiseconds;
            AkUtilFrameToTime(work->records[i].time, &minutes, &seconds, &centiseconds);
            FontFile__Print(font, 0, TIME_LINE_HEIGHT, pixels, TIME_WIDTH, TIME_HEIGHT, TIME_TEXT_X, 0, 0, FALSE, FONTFILE_ALIGN_TOP_CENTER, NULL, TimeAttackRankList__timeText, minutes,
                            seconds, centiseconds);
        }

        SpritePicture__Setup(picture, useEngineB, FALSE, pixels, TIME_WIDTH, TIME_HEIGHT, palette, TIME_COLOR_COUNT);
        picture->paletteRow = paletteRow + 1;
        picture->originX    = TIME_ORIGIN_X;
    }

    HeapFree(HEAP_USER, pixels);
}

// The tasks of a list that was let go destroy themselves
RUSH_INLINE void LetGoTask(Task **task)
{
    if (*task != NULL)
    {
        *TaskGetWork(*task, TimeAttackRankList *) = NULL;
        *task                                     = NULL;
    }
}
#endif

// --------------------
// FUNCTIONS
// --------------------

// Prepares a list that isn't loaded, with its place on the screen.
NONMATCH_FUNC void TimeAttackRankList__Init(TimeAttackRankList *work)
{
#ifdef NON_MATCHING
    MI_CpuClear16(work, sizeof(*work));

    for (u32 i = 0; i < TIMEATTACKRANKLIST_PICTURE_MAX; i++)
        SpritePicture__Init(&work->timePicture[i]);

    work->area.left   = AREA_LEFT;
    work->area.top    = AREA_TOP;
    work->area.right  = AREA_RIGHT;
    work->area.bottom = AREA_BOTTOM;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r6, r0
	mov r2, #0x17
	mov r0, #0
	mov r1, r6
	lsl r2, r2, #6
	bl MIi_CpuClear16
	mov r0, #0x97
	mov r5, r6
	lsl r0, r0, #2
	add r5, #0x1c
	add r4, r6, r0
	cmp r5, r4
	beq _0216F542
_0216F536:
	mov r0, r5
	bl SpritePicture__Init
	add r5, #0x48
	cmp r5, r4
	bne _0216F536
_0216F542:
	ldr r0, =0x0000058E
	mov r1, #0x14
	strh r1, [r6, r0]
	mov r2, #0x2c
	add r1, r0, #2
	strh r2, [r6, r1]
	add r1, r0, #4
	mov r2, #0xec
	strh r2, [r6, r1]
	mov r1, #0x94
	add r0, r0, #6
	strh r1, [r6, r0]
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Lets it go. Its tasks see that there is no list and destroy themselves.
NONMATCH_FUNC void TimeAttackRankList__Destroy(TimeAttackRankList *work)
{
#ifdef NON_MATCHING
    for (u32 i = 0; i < TIMEATTACKRANKLIST_PICTURE_MAX; i++)
        SpritePicture__Release(&work->timePicture[i]);

    if ((work->flags & TIMEATTACKRANKLIST_FLAG_CREATED) == 0)
        return;

    LetGoTask(&work->taskAnimate);
    LetGoTask(&work->taskDraw);

    for (u32 i = 0; i < TIMEATTACKRANKLIST_LINE_MAX; i++)
    {
        if (work->slideTasks[i] != NULL)
            DestroyTask(work->slideTasks[i]);
    }

    for (u32 i = 0; i < TIMEATTACKRANKLIST_SPRITE_COUNT; i++)
        AnimatorSprite__Release(&work->animators[i]);

    // Only the archive is its own: the sprites are inside
    if (work->files[0] != NULL)
    {
        HeapFree(HEAP_USER, work->files[0]);
        work->files[0] = NULL;
    }

    work->flags &= ~(TIMEATTACKRANKLIST_FLAG_CREATED | TIMEATTACKRANKLIST_FLAG_VISIBLE);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r5, r0
	mov r0, #0x97
	mov r4, r5
	lsl r0, r0, #2
	add r4, #0x1c
	add r6, r5, r0
	cmp r4, r6
	beq _0216F57E
_0216F572:
	mov r0, r4
	bl SpritePicture__Release
	add r4, #0x48
	cmp r4, r6
	bne _0216F572
_0216F57E:
	ldr r1, [r5, #0xc]
	mov r0, #1
	tst r0, r1
	beq _0216F600
	ldr r0, [r5, #0]
	cmp r0, #0
	beq _0216F596
	bl GetTaskWork_
	mov r1, #0
	str r1, [r0]
	str r1, [r5]
_0216F596:
	ldr r0, [r5, #4]
	cmp r0, #0
	beq _0216F5A6
	bl GetTaskWork_
	mov r1, #0
	str r1, [r0]
	str r1, [r5, #4]
_0216F5A6:
	ldr r0, =0x00000598
	add r4, r5, r0
	add r0, #0x28
	add r6, r5, r0
	cmp r4, r6
	beq _0216F5C2
_0216F5B2:
	ldr r0, [r4, #0]
	cmp r0, #0
	beq _0216F5BC
	bl DestroyTask
_0216F5BC:
	add r4, r4, #4
	cmp r4, r6
	bne _0216F5B2
_0216F5C2:
	mov r0, #0x9a
	lsl r0, r0, #2
	add r4, r5, r0
	ldr r0, =0x00000524
	add r6, r5, r0
	cmp r4, r6
	beq _0216F5DC
_0216F5D0:
	mov r0, r4
	bl AnimatorSprite__Release
	add r4, #0x64
	cmp r4, r6
	bne _0216F5D0
_0216F5DC:
	mov r0, #0x97
	lsl r0, r0, #2
	add r4, r5, r0
	add r0, r0, #4
	add r0, r5, r0
	cmp r4, r0
	beq _0216F5F8
	ldr r0, [r4, #0]
	cmp r0, #0
	beq _0216F5F8
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4]
_0216F5F8:
	ldr r1, [r5, #0xc]
	mov r0, #3
	bic r1, r0
	str r1, [r5, #0xc]
_0216F600:
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads the list and shows it out of the screen: TimeAttackRankList__SlideIn brings it.
NONMATCH_FUNC void TimeAttackRankList__Create(TimeAttackRankList *work, s32 unknown, BOOL useEngineB, u32 oamPriority, u16 paletteRow, FontFile *font)
{
#ifdef NON_MATCHING
    work->useEngineB = useEngineB;
    work->paletteRow = paletteRow;
    work->unknown    = unknown;

    work->files[0] = ArchiveFile__Load(aBbDmwfRankLang, RANK_LANG_FILE_ARCHIVE, NULL, ARCHIVEFILE_FLAG_IS_COMPRESSED, NULL);
    StageClear__LoadFiles(work->files[0], &work->files[ARCHIVE_FILE_SPRITES], ARCHIVE_FILE_SPRITES, NULL);

    for (u32 i = 0; i < TIMEATTACKRANKLIST_SPRITE_COUNT; i++)
    {
        const TimeAttackRankListSpriteConfig *config = &TimeAttackRankList__spriteConfig[i];
        AnimatorSprite *animator                     = &work->animators[i];

        u32 spriteSize = SpriteUnknown__GetSpriteSizeFromAnim(work->files[config->file], useEngineB, config->anim);
        SpriteUnknown__InitAnimator(animator, work->files[config->file], config->anim, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, useEngineB, spriteSize,
                                    config->paletteRow + paletteRow, oamPriority, config->oamOrder);
        AnimatorSprite__ProcessAnimationFast(animator);
    }

    AnimatorSprite__SetAnimation(&work->animators[TIMEATTACKRANKLIST_SPRITE_LINE], gameState.characterID[0] == CHARACTER_SONIC ? RANKLIST_ANI_LINE_SONIC : RANKLIST_ANI_LINE_BLAZE);

    u32 height = work->area.bottom - work->area.top;
    u32 middle = (u32)(work->area.right - work->area.left) >> 1;
    for (u32 i = 0; i < TIMEATTACKRANKLIST_RANK_COUNT; i++)
    {
        work->linePos[i].x = work->area.left + middle;
        work->linePos[i].y = work->area.top + i * height / TIMEATTACKRANKLIST_RANK_COUNT + SLIDE_DISTANCE;
    }

    PrintTimes(work, font, useEngineB, paletteRow);

    work->taskAnimate = TaskCreate(TimeAttackRankList__Main_Animate, NULL, TASK_FLAG_NONE, 0, PRIORITY_ANIMATE, TASK_GROUP(0), TimeAttackRankList *);
    *TaskGetWork(work->taskAnimate, TimeAttackRankList *) = work;

    work->taskDraw = TaskCreate(TimeAttackRankList__Main_Draw, NULL, TASK_FLAG_NONE, 0, PRIORITY_DRAW, TASK_GROUP(0), TimeAttackRankList *);
    *TaskGetWork(work->taskDraw, TimeAttackRankList *) = work;

    work->flags |= TIMEATTACKRANKLIST_FLAG_CREATED;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x5c
	mov r5, r0
	ldr r0, [sp, #0x74]
	str r3, [sp, #0x34]
	str r0, [sp, #0x74]
	mov r0, r2
	str r0, [r5, #0x10]
	add r0, sp, #0x60
	ldrh r0, [r0, #0x10]
	str r2, [sp, #0x30]
	mov r2, #0
	strh r0, [r5, #0x14]
	str r1, [r5, #8]
	ldr r0, =aBbDmwfRankLang
	mov r1, #6
	mov r3, #1
	str r2, [sp]
	bl ArchiveFile__Load
	mov r1, #0x97
	lsl r1, r1, #2
	str r0, [r5, r1]
	ldr r0, [r5, r1]
	add r1, r1, #4
	add r1, r5, r1
	mov r2, #1
	mov r3, #0
	bl StageClear__LoadFiles
	mov r0, #0x9a
	lsl r0, r0, #2
	add r6, r5, r0
	add r0, sp, #0x60
	ldrh r0, [r0, #0x10]
	ldr r4, =TimeAttackRankList__spriteConfig
	mov r7, #0
	str r0, [sp, #0x3c]
_0216F658:
	ldrh r0, [r4, #0]
	ldrh r2, [r4, #2]
	lsl r0, r0, #2
	add r1, r5, r0
	mov r0, #0x97
	lsl r0, r0, #2
	ldr r0, [r1, r0]
	ldr r1, [sp, #0x30]
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r1, [sp, #0x30]
	ldr r3, =0x00000804
	str r1, [sp]
	str r0, [sp, #4]
	ldrb r1, [r4, #8]
	ldr r0, [sp, #0x3c]
	add r0, r1, r0
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	str r0, [sp, #8]
	ldr r0, [sp, #0x34]
	str r0, [sp, #0xc]
	ldrb r0, [r4, #9]
	str r0, [sp, #0x10]
	ldrh r1, [r4, #0]
	mov r0, r6
	lsl r1, r1, #2
	add r2, r5, r1
	mov r1, #0x97
	lsl r1, r1, #2
	ldr r1, [r2, r1]
	ldrh r2, [r4, #2]
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r7, r7, #1
	add r6, #0x64
	add r4, #0xa
	cmp r7, #7
	blo _0216F658
	ldr r0, =gameState
	ldr r0, [r0, #4]
	cmp r0, #0
	bne _0216F6BC
	mov r1, #7
	b _0216F6BE
_0216F6BC:
	mov r1, #8
_0216F6BE:
	mov r0, #0xb3
	lsl r0, r0, #2
	add r0, r5, r0
	bl AnimatorSprite__SetAnimation
	ldr r1, =0x00000594
	mov r7, #0
	sub r0, r1, #4
	ldrsh r2, [r5, r1]
	ldrsh r0, [r5, r0]
	mov r4, r5
	mov r6, r7
	sub r0, r2, r0
	str r0, [sp, #0x44]
	sub r0, r1, #2
	sub r1, r1, #6
	ldrsh r0, [r5, r0]
	ldrsh r1, [r5, r1]
	sub r0, r0, r1
	lsr r0, r0, #1
	str r0, [sp, #0x40]
_0216F6E8:
	ldr r0, =0x0000058E
	ldrsh r1, [r5, r0]
	ldr r0, [sp, #0x40]
	add r1, r1, r0
	ldr r0, =0x00000566
	strh r1, [r4, r0]
	mov r0, r6
	mov r1, #5
	bl _u32_div_f
	mov r1, #0x59
	lsl r1, r1, #4
	ldrsh r1, [r5, r1]
	add r7, r7, #1
	add r1, r1, r0
	ldr r0, =0x00000568
	add r1, #0xc0
	strh r1, [r4, r0]
	ldr r0, [sp, #0x44]
	add r4, r4, #4
	add r6, r6, r0
	cmp r7, #5
	blo _0216F6E8
	add r1, sp, #0x50
	mov r0, #0
	add r1, #2
	mov r2, #0xa
	bl MIi_CpuClear16
	ldr r0, =FontAnimator__Palettes+0x00000008
	add r1, sp, #0x54
	mov r2, #8
	bl MIi_CpuCopy16
	mov r0, #0x1b
	lsl r0, r0, #6
	bl _AllocHeadHEAP_USER
	mov r6, r0
	mov r0, #0
	str r0, [sp, #0x38]
	ldr r0, =0x00000524
	mov r4, r5
	add r7, r5, r0
	ldr r0, [sp, #0x3c]
	add r4, #0x1c
	add r0, r0, #1
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x48]
_0216F74C:
	mov r2, #0x1b
	mov r0, #0
	mov r1, r6
	lsl r2, r2, #6
	bl MIi_CpuClearFast
	ldr r0, [r7, #0]
	cmp r0, #0
	bne _0216F78C
	mov r0, #0x1b
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #0x78
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	str r0, [sp, #0x14]
	mov r0, #8
	str r0, [sp, #0x18]
	mov r0, #0
	str r0, [sp, #0x1c]
	ldr r0, =TimeAttackRankList__noTimeText
	mov r1, #0
	str r0, [sp, #0x20]
	ldr r0, [sp, #0x74]
	mov r2, #0x10
	mov r3, r6
	bl FontFile__Print
	b _0216F7D6
_0216F78C:
	add r2, sp, #0x4c
	add r1, sp, #0x50
	add r2, #2
	add r3, sp, #0x4c
	bl AkUtilFrameToTime
	mov r0, #0x1b
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #0x78
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	str r0, [sp, #0x14]
	mov r0, #8
	str r0, [sp, #0x18]
	mov r0, #0
	str r0, [sp, #0x1c]
	ldr r0, =TimeAttackRankList__timeText
	mov r1, #0
	str r0, [sp, #0x20]
	add r0, sp, #0x4c
	ldrh r0, [r0, #4]
	mov r2, #0x10
	mov r3, r6
	str r0, [sp, #0x24]
	add r0, sp, #0x4c
	ldrh r0, [r0, #2]
	str r0, [sp, #0x28]
	add r0, sp, #0x4c
	ldrh r0, [r0, #0]
	str r0, [sp, #0x2c]
	ldr r0, [sp, #0x74]
	bl FontFile__Print
_0216F7D6:
	mov r0, #0x1b
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	add r0, sp, #0x50
	add r0, #2
	str r0, [sp, #8]
	mov r0, #4
	str r0, [sp, #0xc]
	ldr r1, [sp, #0x30]
	mov r0, r4
	mov r2, #0
	mov r3, r6
	bl SpritePicture__Setup
	ldr r0, [sp, #0x48]
	add r7, #8
	strh r0, [r4, #0x34]
	mov r0, #0x6c
	strh r0, [r4, #8]
	ldr r0, [sp, #0x38]
	add r4, #0x48
	add r0, r0, #1
	str r0, [sp, #0x38]
	cmp r0, #5
	blo _0216F74C
	mov r0, r6
	bl _FreeHEAP_USER
	mov r1, #0
	ldr r0, =0x00004001
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	mov r0, #4
	str r0, [sp, #8]
	ldr r0, =TimeAttackRankList__Main_Animate
	mov r3, r1
	bl TaskCreate_
	str r0, [r5]
	bl GetTaskWork_
	mov r1, #0
	str r5, [r0]
	ldr r0, =0x00004081
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	mov r0, #4
	str r0, [sp, #8]
	ldr r0, =TimeAttackRankList__Main_Draw
	mov r3, r1
	bl TaskCreate_
	str r0, [r5, #4]
	bl GetTaskWork_
	str r5, [r0]
	ldr r1, [r5, #0xc]
	mov r0, #1
	orr r0, r1
	str r0, [r5, #0xc]
	add sp, #0x5c
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRankList__SetRecord(TimeAttackRankList *work, u16 id, u32 time, u32 character)
{
#ifdef NON_MATCHING
    work->records[id].time      = time;
    work->records[id].character = character;
#else
    // clang-format off
	push {r3, r4}
	ldr r4, =0x00000524
	add r4, r0, r4
	lsl r0, r1, #3
	add r1, r4, r0
	str r2, [r4, r0]
	str r3, [r1, #4]
	pop {r3, r4}
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Shows the records that were set.
NONMATCH_FUNC void TimeAttackRankList__PrintRecords(TimeAttackRankList *work, FontFile *font)
{
#ifdef NON_MATCHING
    PrintTimes(work, font, work->useEngineB, work->paletteRow);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x48
	str r1, [sp, #0x30]
	add r1, sp, #0x3c
	mov r7, r0
	mov r0, #0
	add r1, #2
	mov r2, #0xa
	bl MIi_CpuClear16
	ldr r0, =FontAnimator__Palettes+0x00000008
	add r1, sp, #0x40
	mov r2, #8
	bl MIi_CpuCopy16
	mov r0, #0x1b
	lsl r0, r0, #6
	bl _AllocHeadHEAP_USER
	mov r4, r0
	mov r0, #0
	str r0, [sp, #0x34]
	ldr r0, =0x00000524
	mov r5, r7
	add r5, #0x1c
	add r6, r7, r0
_0216F8E4:
	mov r2, #0x1b
	mov r0, #0
	mov r1, r4
	lsl r2, r2, #6
	bl MIi_CpuClearFast
	ldr r0, [r6, #0]
	cmp r0, #0
	bne _0216F924
	mov r0, #0x1b
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #0x78
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	str r0, [sp, #0x14]
	mov r0, #8
	str r0, [sp, #0x18]
	mov r0, #0
	str r0, [sp, #0x1c]
	ldr r0, =TimeAttackRankList__noTimeText
	mov r1, #0
	str r0, [sp, #0x20]
	ldr r0, [sp, #0x30]
	mov r2, #0x10
	mov r3, r4
	bl FontFile__Print
	b _0216F96E
_0216F924:
	add r2, sp, #0x38
	add r1, sp, #0x3c
	add r2, #2
	add r3, sp, #0x38
	bl AkUtilFrameToTime
	mov r0, #0x1b
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #0x78
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	str r0, [sp, #0x14]
	mov r0, #8
	str r0, [sp, #0x18]
	mov r0, #0
	str r0, [sp, #0x1c]
	ldr r0, =TimeAttackRankList__timeText
	mov r1, #0
	str r0, [sp, #0x20]
	add r0, sp, #0x38
	ldrh r0, [r0, #4]
	mov r2, #0x10
	mov r3, r4
	str r0, [sp, #0x24]
	add r0, sp, #0x38
	ldrh r0, [r0, #2]
	str r0, [sp, #0x28]
	add r0, sp, #0x38
	ldrh r0, [r0, #0]
	str r0, [sp, #0x2c]
	ldr r0, [sp, #0x30]
	bl FontFile__Print
_0216F96E:
	mov r0, #0x1b
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	add r0, sp, #0x3c
	add r0, #2
	str r0, [sp, #8]
	mov r0, #4
	str r0, [sp, #0xc]
	ldr r1, [r7, #0x10]
	mov r0, r5
	mov r2, #0
	mov r3, r4
	bl SpritePicture__Setup
	ldrh r0, [r7, #0x14]
	add r6, #8
	add r0, r0, #1
	strh r0, [r5, #0x34]
	mov r0, #0x6c
	strh r0, [r5, #8]
	ldr r0, [sp, #0x34]
	add r5, #0x48
	add r0, r0, #1
	str r0, [sp, #0x34]
	cmp r0, #5
	blo _0216F8E4
	mov r0, r4
	bl _FreeHEAP_USER
	add sp, #0x48
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The lines come from below, the first one first.
NONMATCH_FUNC void TimeAttackRankList__SlideIn(TimeAttackRankList *work)
{
#ifdef NON_MATCHING
    for (u32 i = 0; i < TIMEATTACKRANKLIST_RANK_COUNT; i++)
    {
        s16 *y = &work->linePos[i].y;

        work->slideTasks[i] =
            CreateTweenTask(y, TWEENTASK_VALUE_SHORT, *y, *y - SLIDE_DISTANCE, i * SLIDE_LINE_DELAY, SLIDE_DURATION, TweenValue, FLOAT_TO_FX32(1.0),
                            i == TIMEATTACKRANKLIST_RANK_COUNT - 1 ? TimeAttackRankList__OnSlidIn : NULL, work, TASK_PAUSELEVEL_0, PRIORITY_SLIDE, TASK_GROUP(0));
    }

    work->flags |= TIMEATTACKRANKLIST_FLAG_VISIBLE;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x28
	ldr r1, =0x00000568
	mov r7, #0
	str r0, [sp, #0x24]
	mov r6, r7
	mov r4, r0
	add r5, r0, r1
_0216F9D0:
	cmp r7, #4
	bne _0216F9D8
	ldr r0, =TimeAttackRankList__OnSlidIn
	b _0216F9DA
_0216F9D8:
	mov r0, #0
_0216F9DA:
	ldr r1, =0x00000568
	ldrsh r3, [r4, r1]
	lsl r1, r6, #0x10
	lsr r1, r1, #0x10
	str r1, [sp]
	mov r1, #0x10
	str r1, [sp, #4]
	ldr r1, =TweenValue
	mov r2, r3
	str r1, [sp, #8]
	mov r1, #1
	lsl r1, r1, #0xc
	str r1, [sp, #0xc]
	str r0, [sp, #0x10]
	ldr r0, [sp, #0x24]
	mov r1, #2
	str r0, [sp, #0x14]
	mov r0, #0
	str r0, [sp, #0x18]
	ldr r0, =0x00004002
	sub r3, #0xc0
	str r0, [sp, #0x1c]
	mov r0, #0
	str r0, [sp, #0x20]
	mov r0, r5
	bl CreateTweenTask
	ldr r1, =0x00000598
	add r7, r7, #1
	str r0, [r4, r1]
	add r6, r6, #4
	add r4, r4, #4
	add r5, r5, #4
	cmp r7, #5
	blo _0216F9D0
	ldr r0, [sp, #0x24]
	ldr r1, [r0, #0xc]
	mov r0, #2
	orr r1, r0
	ldr r0, [sp, #0x24]
	str r1, [r0, #0xc]
	add sp, #0x28
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The lines go below, the last one first, and the list ends.
NONMATCH_FUNC void TimeAttackRankList__SlideOut(TimeAttackRankList *work)
{
#ifdef NON_MATCHING
    for (u32 i = 0; i < TIMEATTACKRANKLIST_RANK_COUNT; i++)
    {
        s16 *y = &work->linePos[i].y;

        work->slideTasks[i] =
            CreateTweenTask(y, TWEENTASK_VALUE_SHORT, *y, *y + SLIDE_DISTANCE, (TIMEATTACKRANKLIST_RANK_COUNT - 1 - i) * SLIDE_LINE_DELAY, SLIDE_DURATION, TweenValue,
                            -FLOAT_TO_FX32(1.0), i == 0 ? TimeAttackRankList__OnSlidOut : NULL, work, TASK_PAUSELEVEL_0, PRIORITY_SLIDE, TASK_GROUP(0));
    }
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x24
	mov r7, r0
	ldr r0, =0x00000568
	mov r4, #0
	mov r5, r7
	add r6, r7, r0
_0216FA52:
	cmp r4, #0
	bne _0216FA5A
	ldr r0, =TimeAttackRankList__OnSlidOut
	b _0216FA5C
_0216FA5A:
	mov r0, #0
_0216FA5C:
	ldr r1, =0x00000568
	ldrsh r3, [r5, r1]
	mov r1, #4
	sub r1, r1, r4
	lsl r1, r1, #0x12
	lsr r1, r1, #0x10
	str r1, [sp]
	mov r1, #0x10
	str r1, [sp, #4]
	ldr r1, =TweenValue
	mov r2, r3
	str r1, [sp, #8]
	ldr r1, =0xFFFFF000
	add r3, #0xc0
	str r1, [sp, #0xc]
	str r0, [sp, #0x10]
	str r7, [sp, #0x14]
	mov r0, #0
	str r0, [sp, #0x18]
	ldr r0, =0x00004002
	mov r1, #2
	str r0, [sp, #0x1c]
	mov r0, #0
	str r0, [sp, #0x20]
	mov r0, r6
	bl CreateTweenTask
	ldr r1, =0x00000598
	add r4, r4, #1
	str r0, [r5, r1]
	add r5, r5, #4
	add r6, r6, #4
	cmp r4, #5
	blo _0216FA52
	add sp, #0x24
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC BOOL TimeAttackRankList__IsHidden(TimeAttackRankList *work)
{
#ifdef NON_MATCHING
    return (work->flags & TIMEATTACKRANKLIST_FLAG_VISIBLE) == 0;
#else
    // clang-format off
	ldr r1, [r0, #0xc]
	mov r0, #2
	tst r0, r1
	bne _0216FAC8
	mov r0, #1
	bx lr
_0216FAC8:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRankList__OnSlidIn(TweenTaskEvent event, TweenTask *tween, void *arg)
{
#ifdef NON_MATCHING
    TimeAttackRankList *work = (TimeAttackRankList *)arg;

    if (event == TWEENTASK_EVENT_DESTROYED)
        MI_CpuClear32(work->slideTasks, TIMEATTACKRANKLIST_RANK_COUNT * sizeof(Task *));
#else
    // clang-format off
	push {r3, lr}
	cmp r0, #5
	bhi _0216FAF6
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0216FADE:
	.hword _0216FAF6 - _0216FADE - 2
	.hword _0216FAF6 - _0216FADE - 2
	.hword _0216FAF6 - _0216FADE - 2
	.hword _0216FAF6 - _0216FADE - 2
	.hword _0216FAEA - _0216FADE - 2
	.hword _0216FAF6 - _0216FADE - 2
_0216FAEA:
	ldr r1, =0x00000598
	mov r0, #0
	add r1, r2, r1
	mov r2, #0x14
	bl MIi_CpuClear32
_0216FAF6:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRankList__OnSlidOut(TweenTaskEvent event, TweenTask *tween, void *arg)
{
#ifdef NON_MATCHING
    TimeAttackRankList *work = (TimeAttackRankList *)arg;

    if (event == TWEENTASK_EVENT_DESTROYED)
    {
        work->flags &= ~TIMEATTACKRANKLIST_FLAG_VISIBLE;
        MI_CpuClear32(work->slideTasks, TIMEATTACKRANKLIST_RANK_COUNT * sizeof(Task *));
        LetGoTask(&work->taskAnimate);
        LetGoTask(&work->taskDraw);
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r2
	cmp r0, #5
	bhi _0216FB50
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0216FB10:
	.hword _0216FB50 - _0216FB10 - 2
	.hword _0216FB50 - _0216FB10 - 2
	.hword _0216FB50 - _0216FB10 - 2
	.hword _0216FB50 - _0216FB10 - 2
	.hword _0216FB1C - _0216FB10 - 2
	.hword _0216FB50 - _0216FB10 - 2
_0216FB1C:
	ldr r1, [r4, #0xc]
	mov r0, #2
	bic r1, r0
	str r1, [r4, #0xc]
	ldr r1, =0x00000598
	mov r0, #0
	add r1, r4, r1
	mov r2, #0x14
	bl MIi_CpuClear32
	ldr r0, [r4, #0]
	cmp r0, #0
	beq _0216FB40
	bl GetTaskWork_
	mov r1, #0
	str r1, [r0]
	str r1, [r4]
_0216FB40:
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _0216FB50
	bl GetTaskWork_
	mov r1, #0
	str r1, [r0]
	str r1, [r4, #4]
_0216FB50:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRankList__Main_Animate(void)
{
#ifdef NON_MATCHING
    TimeAttackRankList *work = *TaskGetWorkCurrent(TimeAttackRankList *);

    if (work == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    if (TimeAttackRankList__IsHidden(work))
        return;

    for (u32 i = 0; i < TIMEATTACKRANKLIST_SPRITE_COUNT; i++)
    {
        AnimatorSprite__ProcessAnimationFast(&work->animators[i]);
    }

    for (u32 i = 0; i < TIMEATTACKRANKLIST_PICTURE_MAX; i++)
    {
        SpritePicture__LoadGraphics(&work->timePicture[i]);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	bl GetCurrentTaskWork_
	ldr r6, [r0, #0]
	cmp r6, #0
	bne _0216FB6A
	bl DestroyCurrentTask
	pop {r3, r4, r5, r6, r7, pc}
_0216FB6A:
	mov r0, r6
	bl TimeAttackRankList__IsHidden
	cmp r0, #0
	bne _0216FBAE
	mov r0, #0x9a
	lsl r0, r0, #2
	add r5, r6, r0
	ldr r0, =0x00000524
	add r4, r6, r0
	cmp r5, r4
	beq _0216FB94
	mov r7, #0
_0216FB84:
	mov r0, r5
	mov r1, r7
	mov r2, r7
	bl AnimatorSprite__ProcessAnimation
	add r5, #0x64
	cmp r5, r4
	bne _0216FB84
_0216FB94:
	mov r0, #0x97
	mov r4, r6
	lsl r0, r0, #2
	add r4, #0x1c
	add r5, r6, r0
	cmp r4, r5
	beq _0216FBAE
_0216FBA2:
	mov r0, r4
	bl SpritePicture__LoadGraphics
	add r4, #0x48
	cmp r4, r5
	bne _0216FBA2
_0216FBAE:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void TimeAttackRankList__Main_Draw(void)
{
#ifdef NON_MATCHING
    TimeAttackRankList *work = *TaskGetWorkCurrent(TimeAttackRankList *);

    if (work == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    if (TimeAttackRankList__IsHidden(work))
        return;

    for (u32 i = 0; i < TIMEATTACKRANKLIST_RANK_COUNT; i++)
    {
        u32 sprite               = work->chosenRank - 1 == i ? TIMEATTACKRANKLIST_SPRITE_LINE_CHOSEN : TIMEATTACKRANKLIST_SPRITE_LINE;
        AnimatorSprite *animator = &work->animators[sprite];
        SpritePicture *picture   = &work->timePicture[i];

        animator->pos.x = TimeAttackRankList__spriteConfig[sprite].x + work->linePos[i].x;
        animator->pos.y = TimeAttackRankList__spriteConfig[sprite].y + work->linePos[i].y;
        AnimatorSprite__DrawFrame(animator);

        picture->x = work->linePos[i].x;
        picture->y = work->linePos[i].y;
        if (picture->y > 0 && picture->y < HW_LCD_HEIGHT)
            SpritePicture__Draw(picture);
    }

    for (u32 i = 0; i < TIMEATTACKRANKLIST_RANK_COUNT; i++)
    {
        u32 sprite               = TIMEATTACKRANKLIST_SPRITE_RANK_1 + i;
        AnimatorSprite *animator = &work->animators[sprite];

        animator->pos.x = TimeAttackRankList__spriteConfig[sprite].x + work->linePos[i].x;
        animator->pos.y = TimeAttackRankList__spriteConfig[sprite].y + work->linePos[i].y;
        AnimatorSprite__DrawFrame(animator);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	bl GetCurrentTaskWork_
	ldr r6, [r0, #0]
	cmp r6, #0
	bne _0216FBC6
	bl DestroyCurrentTask
	pop {r3, r4, r5, r6, r7, pc}
_0216FBC6:
	mov r0, r6
	bl TimeAttackRankList__IsHidden
	cmp r0, #0
	bne _0216FC86
	mov r0, #0x9a
	lsl r0, r0, #2
	mov r5, r6
	add r0, r6, r0
	mov r7, #0
	mov r4, r6
	add r5, #0x1c
	str r0, [sp]
_0216FBE0:
	ldr r0, =0x00000564
	ldrh r0, [r6, r0]
	sub r0, r0, #1
	cmp r0, r7
	beq _0216FBEE
	mov r2, #1
	b _0216FBF0
_0216FBEE:
	mov r2, #0
_0216FBF0:
	mov r0, #0x64
	mov r1, r2
	mul r1, r0
	ldr r0, [sp]
	add r1, r0, r1
	mov r0, #0xa
	mul r0, r2
	ldr r2, =TimeAttackRankList__spriteConfig
	add r0, r2, r0
	mov r2, #4
	ldrsh r3, [r0, r2]
	ldr r2, =0x00000566
	ldrsh r2, [r4, r2]
	add r2, r3, r2
	strh r2, [r1, #8]
	mov r2, #6
	ldrsh r0, [r0, r2]
	ldr r2, =0x00000568
	ldrsh r2, [r4, r2]
	add r0, r0, r2
	strh r0, [r1, #0xa]
	mov r0, r1
	bl AnimatorSprite__DrawFrame
	ldr r0, =0x00000566
	ldrsh r0, [r4, r0]
	strh r0, [r5, #4]
	ldr r0, =0x00000568
	ldrsh r0, [r4, r0]
	strh r0, [r5, #6]
	mov r0, #6
	ldrsh r0, [r5, r0]
	cmp r0, #0
	ble _0216FC3E
	cmp r0, #0xc0
	bge _0216FC3E
	mov r0, r5
	bl SpritePicture__Draw
_0216FC3E:
	add r7, r7, #1
	add r4, r4, #4
	add r5, #0x48
	cmp r7, #5
	blo _0216FBE0
	mov r0, #0x9a
	lsl r0, r0, #2
	ldr r7, =TimeAttackRankList__spriteConfig
	mov r4, #0
	add r5, r6, r0
_0216FC52:
	add r0, r4, #2
	mov r1, #0x64
	mul r1, r0
	add r2, r5, r1
	mov r1, #0xa
	mul r1, r0
	ldr r3, =0x00000566
	add r1, r7, r1
	mov r0, #4
	ldrsh r0, [r1, r0]
	ldrsh r3, [r6, r3]
	add r0, r0, r3
	strh r0, [r2, #8]
	mov r0, #6
	ldrsh r0, [r1, r0]
	ldr r1, =0x00000568
	ldrsh r1, [r6, r1]
	add r0, r0, r1
	strh r0, [r2, #0xa]
	mov r0, r2
	bl AnimatorSprite__DrawFrame
	add r4, r4, #1
	add r6, r6, #4
	cmp r4, #5
	blo _0216FC52
_0216FC86:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>
