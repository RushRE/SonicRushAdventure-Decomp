#include <menu/menuBackground.h>
#include <game/file/fsRequest.h>
#include <game/graphics/mappingsQueue.h>
#include <game/graphics/renderCore.h>
#include <game/system/allocator.h>

// --------------------
// CONSTANTS
// --------------------

// the picture, in tiles
#define PATTERN_WIDTH  40
#define PATTERN_HEIGHT 32

// the background it is copied to: the whole pattern and one tile more, from the first one that is seen
#define BG_WIDTH   64
#define COPY_WIDTH (PATTERN_WIDTH + 1)

#define MOVE_SPEED FLOAT_TO_FX32(0.5) // pixels each frame, to the left and up

// --------------------
// TYPES
// --------------------

typedef void (*SetOffsetFunc)(int x, int y);

// --------------------
// FUNCTION DECLS
// --------------------

static void MenuBackground__InitGraphics(MenuBackground *work);
static void MenuBackground__SetOffsetB3(int x, int y);
static void MenuBackground__SetOffsetB2(int x, int y);
static void MenuBackground__SetOffsetB1(int x, int y);
static void MenuBackground__SetOffsetB0(int x, int y);
static void MenuBackground__SetOffsetA3(int x, int y);
static void MenuBackground__SetOffsetA2(int x, int y);
static void MenuBackground__SetOffsetA1(int x, int y);
static void MenuBackground__SetOffsetA0(int x, int y);
static void MenuBackground__Move(void);

// --------------------
// VARIABLES
// --------------------

static MenuBackground *MenuBackground__current;

static const u16 MenuBackground__bgID[MENUBACKGROUND_COUNT] = { BACKGROUND_3, BACKGROUND_3 };

static const SetOffsetFunc MenuBackground__setOffset[2][4] = {
    { MenuBackground__SetOffsetA0, MenuBackground__SetOffsetA1, MenuBackground__SetOffsetA2, MenuBackground__SetOffsetA3 },
    { MenuBackground__SetOffsetB0, MenuBackground__SetOffsetB1, MenuBackground__SetOffsetB2, MenuBackground__SetOffsetB3 },
};

static const char *MenuBackground__paths[MENUBACKGROUND_COUNT] = { "/bg/dmcmn_menu_base_p8.bbg", "/bg/dmcmn_dmta_base_p8.bbg" };

// --------------------
// FUNCTIONS
// --------------------

// Loads it on one screen.
NONMATCH_FUNC void MenuBackground__LoadOne(MenuBackground *work, BOOL useEngineB, MenuBackgroundID id)
{
#ifdef NON_MATCHING
    MenuBackground__current = work;

    work->flags                = 0;
    work->moveInVBlank         = FALSE;
    work->bgID[useEngineB]     = MenuBackground__bgID[id];
    work->bgID[1 - useEngineB] = MENUBACKGROUND_NONE;
    work->x                    = 0;
    work->y                    = 0;

    work->file = FSRequestFileSync(MenuBackground__paths[id], FSREQ_AUTO_ALLOC_HEAD);
    MenuBackground__InitGraphics(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r3, =MenuBackground__current
	mov r4, r0
	ldr ip, =MenuBackground__bgID
	mov lr, r2, lsl #1
	rsb r0, r1, #1
	str r4, [r3]
	mov r5, #0
	str r5, [r4]
	add r3, r4, r1, lsl #1
	ldrh ip, [ip, lr]
	str r5, [r4, #0xa8]
	ldr r1, =0x0000FFFF
	strh ip, [r3, #4]
	add r0, r4, r0, lsl #1
	strh r1, [r0, #4]
	str r5, [r4, #8]
	ldr r0, =MenuBackground__paths
	str r5, [r4, #0xc]
	ldr r0, [r0, r2, lsl #2]
	mov r1, r5
	bl FSRequestFileSync
	str r0, [r4, #0xa4]
	mov r0, r4
	bl MenuBackground__InitGraphics
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Loads it on both screens.
NONMATCH_FUNC void MenuBackground__Load(MenuBackground *work, u16 bgA, u16 bgB, MenuBackgroundID id)
{
#ifdef NON_MATCHING
    MenuBackground__current = work;

    work->flags        = 0;
    work->moveInVBlank = FALSE;
    work->bgID[0]      = bgA;
    work->bgID[1]      = bgB;
    work->x            = 0;
    work->y            = 0;

    work->file = FSRequestFileSync(MenuBackground__paths[id], FSREQ_AUTO_ALLOC_HEAD);
    MenuBackground__InitGraphics(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr ip, =MenuBackground__current
	mov r4, r0
	str r4, [ip]
	mov ip, #0
	str ip, [r4]
	str ip, [r4, #0xa8]
	strh r1, [r4, #4]
	strh r2, [r4, #6]
	str ip, [r4, #8]
	ldr r0, =MenuBackground__paths
	str ip, [r4, #0xc]
	ldr r0, [r0, r3, lsl #2]
	mov r1, ip
	bl FSRequestFileSync
	str r0, [r4, #0xa4]
	mov r0, r4
	bl MenuBackground__InitGraphics
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Sends its colours and tiles again, and starts from its first position.
NONMATCH_FUNC void MenuBackground__Restart(MenuBackground *work)
{
#ifdef NON_MATCHING
    work->flags = 0;
    work->x     = 0;
    work->y     = 0;
#else
    // clang-format off
	mov r1, #0
	str r1, [r0]
	str r1, [r0, #8]
	str r1, [r0, #0xc]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void MenuBackground__Process(MenuBackground *work)
{
#ifdef NON_MATCHING
    if ((work->flags & MENUBACKGROUND_FLAG_LOADED) == 0)
    {
        work->flags |= MENUBACKGROUND_FLAG_LOADED;

        for (s32 i = 0; i < 2; i++)
        {
            if (work->bgID[i] != MENUBACKGROUND_NONE)
                DrawBackground(&work->background[i]);
        }
    }

    if (!work->moveInVBlank)
        MenuBackground__Move();
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r4, r0
	ldr r0, [r4, #0]
	tst r0, #1
	bne _02156778
	orr r0, r0, #1
	ldr r5, =0x0000FFFF
	str r0, [r4]
	add r7, r4, #0x10
	mov r6, #0
_02156750:
	add r0, r4, r6, lsl #1
	ldrh r0, [r0, #4]
	cmp r0, r5
	beq _02156768
	mov r0, r7
	bl DrawBackground
_02156768:
	add r6, r6, #1
	cmp r6, #2
	add r7, r7, #0x48
	blt _02156750
_02156778:
	ldr r0, [r4, #0xa8]
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	bl MenuBackground__Move
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// For a program that takes longer than a frame: the pattern moves in each v-blank all the same.
NONMATCH_FUNC void MenuBackground__SetMoveInVBlank(MenuBackground *work, BOOL enabled)
{
#ifdef NON_MATCHING
    work->moveInVBlank = enabled;

    if (enabled)
        RenderCore_SetVBlankCallback(MenuBackground__Move);
    else
        RenderCore_SetVBlankCallback(NULL);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	str r1, [r0, #0xa8]
	cmp r1, #0
	beq _021567AC
	ldr r0, =MenuBackground__Move
	bl RenderCore_SetVBlankCallback
	ldmia sp!, {r3, pc}
_021567AC:
	mov r0, #0
	bl RenderCore_SetVBlankCallback
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void MenuBackground__Release(MenuBackground *work)
{
#ifdef NON_MATCHING
    if (work->moveInVBlank)
    {
        RenderCore_SetVBlankCallback(NULL);
        work->moveInVBlank = FALSE;
    }

    if (work->mappings != NULL)
    {
        HeapFree(HEAP_USER, work->mappings);
        work->mappings = NULL;
    }

    if (work->file != NULL)
    {
        HeapFree(HEAP_USER, work->file);
        work->file = NULL;
    }

    MenuBackground__current = NULL;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0xa8]
	cmp r0, #0
	beq _021567E0
	mov r0, #0
	bl RenderCore_SetVBlankCallback
	mov r0, #0
	str r0, [r4, #0xa8]
_021567E0:
	ldr r0, [r4, #0xa0]
	cmp r0, #0
	beq _021567F8
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0xa0]
_021567F8:
	ldr r0, [r4, #0xa4]
	cmp r0, #0
	beq _02156810
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0xa4]
_02156810:
	ldr r0, =MenuBackground__current
	mov r1, #0
	str r1, [r0]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void MenuBackground__InitGraphics(MenuBackground *work)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < 2; i++)
    {
        if (work->bgID[i] == MENUBACKGROUND_NONE)
            MI_CpuClear16(&work->background[i], sizeof(work->background[i]));
        else
            InitBackground(&work->background[i], work->file, BACKGROUND_FLAG_DISABLE_MAPPINGS, i, (u8)work->bgID[i], PATTERN_WIDTH, PATTERN_HEIGHT);
    }

    work->mappings = HeapAllocHead(HEAP_USER, PATTERN_WIDTH * PATTERN_HEIGHT * sizeof(GXScrFmtText));
    RenderCore_CPUCopyCompressed(GetBackgroundMappings(work->file), work->mappings);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0xc
	mov r10, r0
	mov r8, #0
	ldr r4, =0x0000FFFF
	add r9, r10, #0x10
	mov r6, #0x28
	mov r5, #0x20
	mov r7, r8
	mov r11, #0x48
_0215684C:
	add r0, r10, r8, lsl #1
	ldrh r0, [r0, #4]
	cmp r0, r4
	bne _02156870
	mov r0, r7
	mov r1, r9
	mov r2, r11
	bl MIi_CpuClear16
	b _02156890
_02156870:
	and r0, r0, #0xff
	stmia sp, {r0, r6}
	str r5, [sp, #8]
	ldr r1, [r10, #0xa4]
	mov r0, r9
	mov r2, #4
	mov r3, r8
	bl InitBackground
_02156890:
	add r8, r8, #1
	cmp r8, #2
	add r9, r9, #0x48
	blt _0215684C
	mov r0, #0xa00
	bl _AllocHeadHEAP_USER
	str r0, [r10, #0xa0]
	ldr r0, [r10, #0xa4]
	bl GetBackgroundMappings
	ldr r1, [r10, #0xa0]
	bl RenderCore_CPUCopyCompressed
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void MenuBackground__SetOffsetB3(int x, int y)
{
#ifdef NON_MATCHING
    G2S_SetBG3Offset(x, y);
#else
    // clang-format off
	ldr r2, =0x000001FF
	ldr ip, =0x0400101C
	mov r3, r2, lsl #0x10
	and r2, r0, r2
	and r0, r3, r1, lsl #16
	orr r0, r2, r0
	str r0, [ip]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void MenuBackground__SetOffsetB2(int x, int y)
{
#ifdef NON_MATCHING
    G2S_SetBG2Offset(x, y);
#else
    // clang-format off
	ldr r2, =0x000001FF
	ldr ip, =0x04001018
	mov r3, r2, lsl #0x10
	and r2, r0, r2
	and r0, r3, r1, lsl #16
	orr r0, r2, r0
	str r0, [ip]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void MenuBackground__SetOffsetB1(int x, int y)
{
#ifdef NON_MATCHING
    G2S_SetBG1Offset(x, y);
#else
    // clang-format off
	ldr r2, =0x000001FF
	ldr ip, =0x04001014
	mov r3, r2, lsl #0x10
	and r2, r0, r2
	and r0, r3, r1, lsl #16
	orr r0, r2, r0
	str r0, [ip]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void MenuBackground__SetOffsetB0(int x, int y)
{
#ifdef NON_MATCHING
    G2S_SetBG0Offset(x, y);
#else
    // clang-format off
	ldr r2, =0x000001FF
	ldr ip, =0x04001010
	mov r3, r2, lsl #0x10
	and r2, r0, r2
	and r0, r3, r1, lsl #16
	orr r0, r2, r0
	str r0, [ip]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void MenuBackground__SetOffsetA3(int x, int y)
{
#ifdef NON_MATCHING
    G2_SetBG3Offset(x, y);
#else
    // clang-format off
	ldr r2, =0x000001FF
	ldr ip, =0x0400001C
	mov r3, r2, lsl #0x10
	and r2, r0, r2
	and r0, r3, r1, lsl #16
	orr r0, r2, r0
	str r0, [ip]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void MenuBackground__SetOffsetA2(int x, int y)
{
#ifdef NON_MATCHING
    G2_SetBG2Offset(x, y);
#else
    // clang-format off
	ldr r2, =0x000001FF
	ldr ip, =0x04000018
	mov r3, r2, lsl #0x10
	and r2, r0, r2
	and r0, r3, r1, lsl #16
	orr r0, r2, r0
	str r0, [ip]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void MenuBackground__SetOffsetA1(int x, int y)
{
#ifdef NON_MATCHING
    G2_SetBG1Offset(x, y);
#else
    // clang-format off
	ldr r2, =0x000001FF
	ldr ip, =0x04000014
	mov r3, r2, lsl #0x10
	and r2, r0, r2
	and r0, r3, r1, lsl #16
	orr r0, r2, r0
	str r0, [ip]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void MenuBackground__SetOffsetA0(int x, int y)
{
#ifdef NON_MATCHING
    G2_SetBG0Offset(x, y);
#else
    // clang-format off
	ldr r2, =0x000001FF
	ldr ip, =0x04000010
	mov r3, r2, lsl #0x10
	and r2, r0, r2
	and r0, r3, r1, lsl #16
	orr r0, r2, r0
	str r0, [ip]
	bx lr
// clang-format on
#endif
}

// Moves the pattern and copies the part of it that is seen.
NONMATCH_FUNC void MenuBackground__Move(void)
{
#ifdef NON_MATCHING
    MenuBackground *work = MenuBackground__current;

    work->x += MOVE_SPEED;
    work->y += MOVE_SPEED;

    for (s32 i = 0; i < 2; i++)
    {
        if (work->bgID[i] >= 4)
            continue;

        RenderCoreGFXControl *control = VRAMSystem__GFXControl[i];
        u16 x                         = FX32_TO_WHOLE(work->x);
        u16 y                         = FX32_TO_WHOLE(work->y);

        control->bgPosition[work->bgID[i]].x = x;
        control->bgPosition[work->bgID[i]].y = y;

        // the copy of the registers was already sent when this runs in the v-blank
        if (work->moveInVBlank)
            MenuBackground__setOffset[i][work->bgID[i]](x, y);

        s32 column        = x >> 3;
        MappingsMode mode = i == 0 ? MAPPINGS_MODE_TEXT_512x256_A : MAPPINGS_MODE_TEXT_512x256_B;

        u16 patternX = FX_ModS32(column, PATTERN_WIDTH);
        u32 bgX      = column % BG_WIDTH;

        // up to the end of the pattern or of the background, whichever comes first
        u16 left = COPY_WIDTH;
        while (left != 0)
        {
            u16 width = BG_WIDTH - bgX;
            if (patternX + width > PATTERN_WIDTH)
                width = PATTERN_WIDTH - patternX;
            if (width > left)
                width = left;

            Mappings__LoadUnknown(work->mappings, patternX, 0, PATTERN_WIDTH, 0, mode, 0, 0, bgX, 0, width, PATTERN_HEIGHT);

            patternX = FX_ModS32(patternX + width, PATTERN_WIDTH);
            left -= width;
            bgX = (bgX + width) % BG_WIDTH;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x40
	ldr r4, =0x0217D1FC
	add r5, sp, #0x20
	ldmia r4!, {r0, r1, r2, r3}
	stmia r5!, {r0, r1, r2, r3}
	ldmia r4, {r0, r1, r2, r3}
	ldr r4, =MenuBackground__current
	stmia r5, {r0, r1, r2, r3}
	ldr r7, [r4, #0]
	mov r6, #0
	ldr r0, [r7, #8]
	add r0, r0, #0x800
	str r0, [r7, #8]
	ldr r0, [r7, #0xc]
	add r0, r0, #0x800
	str r0, [r7, #0xc]
_02156A4C:
	add r0, r7, r6, lsl #1
	ldrh r8, [r0, #4]
	cmp r8, #4
	bhs _02156B6C
	ldr r1, [r7, #8]
	ldr r2, =VRAMSystem__GFXControl
	mov r1, r1, lsl #4
	ldr r5, [r7, #0xc]
	ldr r3, [r2, r6, lsl #2]
	mov r4, r1, lsr #0x10
	mov r1, r8, lsl #2
	strh r4, [r3, r1]
	ldrh r2, [r0, #4]
	mov r1, r5, lsl #4
	mov r1, r1, lsr #0x10
	add r2, r3, r2, lsl #2
	strh r1, [r2, #2]
	ldr r2, [r7, #0xa8]
	cmp r2, #0
	beq _02156AB4
	ldrh r3, [r0, #4]
	add r2, sp, #0x20
	add r2, r2, r6, lsl #4
	ldr r2, [r2, r3, lsl #2]
	mov r0, r4
	blx r2
_02156AB4:
	mov r4, r4, asr #3
	cmp r6, #0
	moveq r10, #1
	mov r0, r4
	mov r1, #0x28
	movne r10, #0xd
	bl FX_ModS32
	mov r0, r0, lsl #0x10
	and r9, r4, #0x3f
	mov r8, r0, lsr #0x10
	mov r4, #0x29
	mov r11, #0x20
_02156AE4:
	rsb r0, r9, #0x40
	mov r0, r0, lsl #0x10
	add r1, r8, r0, lsr #16
	cmp r1, #0x28
	mov r5, r0, lsr #0x10
	rsbgt r0, r8, #0x28
	movgt r0, r0, lsl #0x10
	movgt r5, r0, lsr #0x10
	mov r0, #0
	stmia sp, {r0, r10}
	str r0, [sp, #8]
	str r0, [sp, #0xc]
	str r9, [sp, #0x10]
	cmp r4, r5
	movls r5, r4
	str r0, [sp, #0x14]
	str r5, [sp, #0x18]
	str r11, [sp, #0x1c]
	ldr r0, [r7, #0xa0]
	mov r1, r8
	mov r2, #0
	mov r3, #0x28
	bl Mappings__LoadUnknown
	mov r1, #0x28
	add r0, r8, r5
	bl FX_ModS32
	mov r0, r0, lsl #0x10
	mov r8, r0, lsr #0x10
	sub r0, r4, r5
	mov r0, r0, lsl #0x10
	movs r4, r0, lsr #0x10
	add r0, r9, r5
	and r9, r0, #0x3f
	bne _02156AE4
_02156B6C:
	add r6, r6, #1
	cmp r6, #2
	blt _02156A4C
	add sp, sp, #0x40
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}
