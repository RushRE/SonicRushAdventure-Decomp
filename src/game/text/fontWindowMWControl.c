#include <game/text/fontWindowMWControl.h>
#include <game/graphics/background.h>
#include <game/graphics/tilePixels.h>
#include <game/graphics/oamSystem.h>
#include <game/graphics/pixelsQueue.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/vramSystem.h>
#include <game/system/allocator.h>

// --------------------
// CONSTANTS
// --------------------

#define TILE_SIZE              0x20 // bytes of a tile of 16 colors
#define TILE_PIXELS            8
#define PALETTE_ROW_COLOR_SIZE 0x20 // bytes of a palette of 16 colors
#define OAM_NAME_UNIT_SHIFT    5    // a sprite's tile number counts 32 bytes with the smallest step

#define PIECE_COUNT 3 // the corner, the top and bottom, the sides (in a filled box, the middle)
#define PIECE_TILES 4
#define PIECE_SIZE  (PIECE_TILES * TILE_SIZE)

#define SOURCE_TILE(source, id) ((u8 *)(source) + (id) * TILE_SIZE)

#define FRAME_MIN_SIZE 8
#define FILL_MIN_SIZE  16

// --------------------
// VARIABLES
// --------------------

typedef void (*FontWindowMWInitPixelsFunc)(u8 *pixels, void *background);
typedef void (*FontWindowMWDrawFunc)(FontWindowMWControl *work);

const u16 FontWindowMWControl__TileCounts[] = {
    [FONTWINDOWMW_FRAME]        = PIECE_COUNT * PIECE_TILES,
    [FONTWINDOWMW_FILL]         = PIECE_COUNT * PIECE_TILES,
    [FONTWINDOWMW_FILL_MISSION] = PIECE_COUNT * PIECE_TILES,
    [FONTWINDOWMW_FILL_VIEWER]  = PIECE_COUNT * PIECE_TILES,
};

const FontWindowMWInitPixelsFunc FontWindowMWControl__InitPixelsTable[] = {
    [FONTWINDOWMW_FRAME]        = FontWindowMWControl__InitFramePixels,
    [FONTWINDOWMW_FILL]         = FontWindowMWControl__InitFillPixels,
    [FONTWINDOWMW_FILL_MISSION] = FontWindowMWControl__InitFlatFillPixels,
    [FONTWINDOWMW_FILL_VIEWER]  = FontWindowMWControl__InitFlatFillPixels,
};

const FontWindowMWDrawFunc FontWindowMWControl__DrawTable[] = {
    [FONTWINDOWMW_FRAME]        = FontWindowMWControl__DrawFrame,
    [FONTWINDOWMW_FILL]         = FontWindowMWControl__DrawFill,
    [FONTWINDOWMW_FILL_MISSION] = FontWindowMWControl__DrawFill,
    [FONTWINDOWMW_FILL_VIEWER]  = FontWindowMWControl__DrawFill,
};

// --------------------
// INLINE FUNCTIONS
// --------------------

// The tile number of a piece, with the priority and the palette
RUSH_INLINE u16 GetSpriteAttr2(FontWindowMWControl *work, u16 name)
{
    return (name & GX_OAM_ATTR2_NAME_MASK) | (work->oamPriority << GX_OAM_ATTR2_PRIORITY_SHIFT) | (work->paletteRow << GX_OAM_ATTR2_CPARAM_SHIFT);
}

// The place, the shape and the flips of a sprite
RUSH_INLINE u32 GetSpriteAttr01(s32 x, s32 y, u32 shapeAndEffect)
{
    return (y & GX_OAM_ATTR01_Y_MASK) | ((x << GX_OAM_ATTR01_X_SHIFT) & GX_OAM_ATTR01_X_MASK) | shapeAndEffect;
}

RUSH_INLINE BOOL IsOnScreen(s32 x, s32 y, s32 width, s32 height)
{
    return x + width >= 0 && y + height >= 0 && x < HW_LCD_WIDTH && y < HW_LCD_HEIGHT;
}

// The tiles of the window's file, in memory of their own
RUSH_INLINE void *LoadSourceTiles(void *background)
{
    void *source = HeapAllocTail(HEAP_USER, MI_GetUncompressedSize(GetBackgroundPixels(background)));
    RenderCore_CPUCopyCompressed(GetBackgroundPixels(background), source);

    return source;
}

// A piece of the same tile four times
RUSH_INLINE void InitRepeatedPiece(u8 *piece, void *tile)
{
    MI_CpuCopyFast(tile, piece, TILE_SIZE);
    MI_CpuCopyFast(tile, piece + TILE_SIZE, TILE_SIZE);
    MI_CpuCopyFast(piece, piece + 2 * TILE_SIZE, 2 * TILE_SIZE);
}

// The pieces of a filled box: a corner tile with itself upside down under it, for the sides; the same with itself
// mirrored beside it, for the ends; and the middle
RUSH_INLINE void InitFillPieces(u8 *pixels, void *corner, void *middle)
{
    MI_CpuCopyFast(corner, pixels, TILE_SIZE);
    TilePixels__FlipTile(corner, pixels + TILE_SIZE, FALSE, TRUE);
    MI_CpuClearFast(pixels + 2 * TILE_SIZE, 2 * TILE_SIZE);

    MI_CpuCopyFast(corner, pixels + PIECE_SIZE, TILE_SIZE);
    TilePixels__FlipTile(corner, pixels + PIECE_SIZE + TILE_SIZE, TRUE, FALSE);
    MI_CpuClearFast(pixels + PIECE_SIZE + 2 * TILE_SIZE, 2 * TILE_SIZE);

    InitRepeatedPiece(pixels + 2 * PIECE_SIZE, middle);
}

// --------------------
// FUNCTIONS
// --------------------

// Leaves it with no box
NONMATCH_FUNC void FontWindowMWControl__Init(FontWindowMWControl *work)
{
#ifdef NON_MATCHING
    FontAnimatorCore__Init(&work->base);

    work->flags         = FONTWINDOWMW_FLAG_NONE;
    work->paletteAnimID = FONTWINDOWMW_PALETTEANIM_NONE;
    work->vramPixels    = NULL;
    work->pixels        = NULL;
    MI_CpuClear32(&work->paletteAnim, sizeof(work->paletteAnim));
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl FontAnimatorCore__Init
	mov r0, #0
	str r0, [r4, #8]
	mov r1, #3
	str r1, [r4, #0xc]
	str r0, [r4, #0x20]
	add r1, r4, #0x34
	mov r2, #0x20
	str r0, [r4, #0x30]
	bl MIi_CpuClear32
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Makes a box of a size in pixels
NONMATCH_FUNC void FontWindowMWControl__Load(FontWindowMWControl *work, FontWindow *window, s32 flags, FontWindowMWFrames frame, s16 sizeX, s16 sizeY, BOOL useEngineB, u8 oamPriority,
                               u8 oamOrder, u8 paletteRow)
{
#ifdef NON_MATCHING
    FontWindowMWControl__Release(work);
    FontAnimatorCore__LoadFont(&work->base, window);

    work->flags         = flags;
    work->paletteAnimID = FONTWINDOWMW_PALETTEANIM_0;
    work->useEngineB    = useEngineB;
    work->pos.x         = 0;
    work->pos.y         = 0;
    work->sizeX         = sizeX;
    work->sizeY         = sizeY;
    work->oamPriority   = oamPriority;
    work->oamOrder      = oamOrder;
    work->paletteRow    = paletteRow;
    work->frame         = frame;

    void *background = FontWindow__GetMWBackground(window, frame);
    work->tileCount  = FontWindowMWControl__TileCounts[frame];
    work->pixels     = HeapAllocHead(HEAP_USER, work->tileCount * TILE_SIZE);
    FontWindowMWControl__InitPixelsTable[frame](work->pixels, background);

    u32 tileCount = work->tileCount;
    u32 vramStart;
    u32 mode;
    if (useEngineB == GRAPHICS_ENGINE_A)
    {
        vramStart = (u32)VRAM_OBJ;
        mode      = GX_GetOBJVRamModeChar();
    }
    else
    {
        vramStart = (u32)VRAM_DB_OBJ;
        mode      = GXS_GetOBJVRamModeChar();
    }

    s32 modeShift; // it's left with no value in the modes that aren't below, which the game doesn't use for text
    switch (mode)
    {
        case GX_OBJVRAMMODE_CHAR_1D_32K:
            modeShift = 0;
            break;

        case GX_OBJVRAMMODE_CHAR_1D_64K:
            modeShift = 1;
            break;

        case GX_OBJVRAMMODE_CHAR_1D_128K:
            modeShift = 2;
            break;
    }

    work->vramPixels   = VRAMSystem__AllocSpriteVram(useEngineB, tileCount >> modeShift);
    work->loadedPixels = FALSE;
    work->name         = ((u32)work->vramPixels - vramStart) >> (modeShift + OAM_NAME_UNIT_SHIFT);
    work->pieceSize    = PIECE_TILES >> modeShift;

    u32 vramPalette = (useEngineB == GRAPHICS_ENGINE_A ? VRAM_OBJ_PLTT : VRAM_DB_OBJ_PLTT) + paletteRow * PALETTE_ROW_COLOR_SIZE;
    InitPaletteAnimator(&work->paletteAnim, FontWindow__GetMWPaletteAnimation(window, frame), 0, ANIMATORBPA_FLAG_NONE, PALETTE_MODE_SPRITE, vramPalette);
    FontWindowMWControl__ApplyPaletteAnimFlags(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #8
	mov r9, r0
	mov r8, r1
	mov r4, r2
	mov r7, r3
	ldr r6, [sp, #0x30]
	bl FontWindowMWControl__Release
	mov r0, r9
	mov r1, r8
	bl FontAnimatorCore__LoadFont
	str r4, [r9, #8]
	mov r0, #0
	str r0, [r9, #0xc]
	str r6, [r9, #0x10]
	strh r0, [r9, #0x14]
	strh r0, [r9, #0x16]
	ldrh r1, [sp, #0x28]
	ldrh r0, [sp, #0x2c]
	strh r1, [r9, #0x18]
	strh r0, [r9, #0x1a]
	ldrb r1, [sp, #0x34]
	ldrb r0, [sp, #0x38]
	strb r1, [r9, #0x1c]
	strb r0, [r9, #0x1d]
	ldrb r1, [sp, #0x3c]
	mov r0, r8
	strb r1, [r9, #0x1e]
	mov r1, r7
	strh r7, [r9, #0x2e]
	bl FontWindow__GetMWBackground
	ldr r1, =FontWindowMWControl__TileCounts
	mov r2, r7, lsl #1
	ldrh r1, [r1, r2]
	mov r4, r0
	mov r0, r1, lsl #5
	strh r1, [r9, #0x2c]
	bl _AllocHeadHEAP_USER
	ldr r2, =FontWindowMWControl__InitPixelsTable
	mov r1, r4
	ldr r2, [r2, r7, lsl #2]
	str r0, [r9, #0x30]
	blx r2
	cmp r6, #0
	ldrh r0, [r9, #0x2c]
	bne _0205A408
	mov r1, #0x4000000
	ldr r2, [r1, #0]
	ldr r1, =0x00300010
	mov r4, #0x6400000
	b _0205A418
_0205A408:
	ldr r2, =0x04001000
	ldr r1, =0x00300010
	ldr r2, [r2, #0]
	mov r4, #0x6600000
_0205A418:
	and r2, r2, r1
	cmp r2, #0x10
	beq _0205A440
	ldr r1, =0x00100010
	cmp r2, r1
	beq _0205A448
	add r1, r1, #0x100000
	cmp r2, r1
	moveq r5, #2
	b _0205A44C
_0205A440:
	mov r5, #0
	b _0205A44C
_0205A448:
	mov r5, #1
_0205A44C:
	mov r1, r0, lsr r5
	mov r0, r6
	bl VRAMSystem__AllocSpriteVram
	str r0, [r9, #0x20]
	mov r0, #0
	str r0, [r9, #0x28]
	ldr r1, [r9, #0x20]
	mov r0, #4
	sub r2, r1, r4
	add r1, r5, #5
	mov r1, r2, lsr r1
	cmp r6, #0
	ldreq r4, =0x05000200
	strh r1, [r9, #0x24]
	mov r0, r0, asr r5
	strh r0, [r9, #0x26]
	ldrb r2, [sp, #0x3c]
	ldrne r4, =0x05000600
	mov r0, r8
	mov r1, r7
	add r4, r4, r2, lsl #5
	bl FontWindow__GetMWPaletteAnimation
	mov r2, #0
	mov r1, r0
	mov r3, r2
	add r0, r9, #0x34
	stmia sp, {r2, r4}
	bl InitPaletteAnimator
	mov r0, r9
	bl FontWindowMWControl__ApplyPaletteAnimFlags
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Gives back the box's memory and leaves it with none
NONMATCH_FUNC void FontWindowMWControl__Release(FontWindowMWControl *work)
{
#ifdef NON_MATCHING
    ReleasePaletteAnimator(&work->paletteAnim);

    if (work->vramPixels != NULL)
    {
        VRAMSystem__FreeSpriteVram(work->useEngineB, work->vramPixels);
        work->vramPixels = NULL;
    }

    if (work->pixels != NULL)
    {
        HeapFree(HEAP_USER, work->pixels);
        work->pixels = NULL;
    }

    FontAnimatorCore__Release(&work->base);
    FontWindowMWControl__Init(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x34
	bl ReleasePaletteAnimator
	ldr r1, [r4, #0x20]
	cmp r1, #0
	beq _0205A514
	ldr r0, [r4, #0x10]
	bl VRAMSystem__FreeSpriteVram
	mov r0, #0
	str r0, [r4, #0x20]
_0205A514:
	ldr r0, [r4, #0x30]
	cmp r0, #0
	beq _0205A52C
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0x30]
_0205A52C:
	mov r0, r4
	bl FontAnimatorCore__Release
	mov r0, r4
	bl FontWindowMWControl__Init
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Changes the palette's animation; the one it has goes on
NONMATCH_FUNC void FontWindowMWControl__SetPaletteAnim(FontWindowMWControl *work, u16 anim)
{
#ifdef NON_MATCHING
    if (work->paletteAnimID != anim)
    {
        switch (anim)
        {
            case FONTWINDOWMW_PALETTEANIM_0:
                SetPaletteAnimation(&work->paletteAnim, FONTWINDOWMW_PALETTEANIM_0);
                break;

            case FONTWINDOWMW_PALETTEANIM_1:
                SetPaletteAnimation(&work->paletteAnim, FONTWINDOWMW_PALETTEANIM_1);
                break;
        }
    }

    work->paletteAnimID = anim;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0xc]
	mov r4, r1
	cmp r0, r4
	beq _0205A588
	cmp r4, #0
	beq _0205A56C
	cmp r4, #1
	beq _0205A57C
	b _0205A588
_0205A56C:
	add r0, r5, #0x34
	mov r1, #0
	bl SetPaletteAnimation
	b _0205A588
_0205A57C:
	add r0, r5, #0x34
	mov r1, #1
	bl SetPaletteAnimation
_0205A588:
	str r4, [r5, #0xc]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts the palette's animation again
NONMATCH_FUNC void FontWindowMWControl__ValidatePaletteAnim(FontWindowMWControl *work)
{
#ifdef NON_MATCHING
    switch (work->paletteAnimID)
    {
        case FONTWINDOWMW_PALETTEANIM_0:
            SetPaletteAnimation(&work->paletteAnim, FONTWINDOWMW_PALETTEANIM_0);
            break;

        case FONTWINDOWMW_PALETTEANIM_1:
            SetPaletteAnimation(&work->paletteAnim, FONTWINDOWMW_PALETTEANIM_1);
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0xc]
	cmp r1, #0
	beq _0205A5AC
	cmp r1, #1
	beq _0205A5BC
	ldmia sp!, {r3, pc}
_0205A5AC:
	add r0, r0, #0x34
	mov r1, #0
	bl SetPaletteAnimation
	ldmia sp!, {r3, pc}
_0205A5BC:
	add r0, r0, #0x34
	mov r1, #1
	bl SetPaletteAnimation
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowMWControl__SetPosition(FontWindowMWControl *work, s16 x, s16 y)
{
#ifdef NON_MATCHING
    work->pos.x = x;
    work->pos.y = y;
#else
    // clang-format off
	strh r1, [r0, #0x14]
	strh r2, [r0, #0x16]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowMWControl__SetSize(FontWindowMWControl *work, u16 x, u16 y)
{
#ifdef NON_MATCHING
    work->sizeX = x;
    work->sizeY = y;
#else
    // clang-format off
	strh r1, [r0, #0x18]
	strh r2, [r0, #0x1a]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowMWControl__GetSize(FontWindowMWControl *work, u16 *x, u16 *y)
{
#ifdef NON_MATCHING
    if (x != NULL)
        *x = work->sizeX;

    if (y != NULL)
        *y = work->sizeY;
#else
    // clang-format off
	cmp r1, #0
	ldrneh r3, [r0, #0x18]
	strneh r3, [r1]
	cmp r2, #0
	ldrneh r0, [r0, #0x1a]
	strneh r0, [r2]
	bx lr
// clang-format on
#endif
}

// Takes the box's graphics to the video memory and advances its palette. DrawSprites is what puts it on the screen.
NONMATCH_FUNC void FontWindowMWControl__Draw(FontWindowMWControl *work)
{
#ifdef NON_MATCHING
    FontWindowMWControl__LoadPixels(work);
    AnimatePalette(&work->paletteAnim);
    DrawAnimatedPalette(&work->paletteAnim);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl FontWindowMWControl__LoadPixels
	add r0, r4, #0x34
	bl AnimatePalette
	add r0, r4, #0x34
	bl DrawAnimatedPalette
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowMWControl__DrawSprites(FontWindowMWControl *work)
{
#ifdef NON_MATCHING
    FontWindowMWControl__DrawTable[work->frame](work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldrh r2, [r0, #0x2e]
	ldr r1, =FontWindowMWControl__DrawTable
	ldr r1, [r1, r2, lsl #2]
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Gives the palette's animator the flags that are for it
NONMATCH_FUNC void FontWindowMWControl__ApplyPaletteAnimFlags(FontWindowMWControl *work)
{
#ifdef NON_MATCHING
    AnimatorBPAFlags flags = ANIMATORBPA_FLAG_CAN_LOOP;

    if ((work->flags & FONTWINDOWMW_FLAG_NO_PALETTE) != 0)
        flags |= ANIMATORBPA_FLAG_NO_DRAW;

    if ((work->flags & FONTWINDOWMW_FLAG_LOAD_PALETTE_NOW) != 0)
        flags |= ANIMATORBPA_FLAG_LOAD_PALETTE;

    work->paletteAnim.userFlags = flags;
#else
    // clang-format off
	ldr r2, [r0, #8]
	mov r1, #2
	tst r2, #1
	orrne r1, r1, #4
	movne r1, r1, lsl #0x10
	movne r1, r1, lsr #0x10
	tst r2, #4
	orrne r1, r1, #8
	movne r1, r1, lsl #0x10
	movne r1, r1, lsr #0x10
	strh r1, [r0, #0x34]
	bx lr
// clang-format on
#endif
}

// Makes the pieces of a frame: the corner is one tile
NONMATCH_FUNC void FontWindowMWControl__InitFramePixels(u8 *pixels, void *background)
{
#ifdef NON_MATCHING
    void *source = LoadSourceTiles(background);

    MI_CpuCopyFast(SOURCE_TILE(source, 0), pixels, TILE_SIZE);
    MI_CpuClearFast(pixels + TILE_SIZE, 3 * TILE_SIZE);
    InitRepeatedPiece(pixels + PIECE_SIZE, SOURCE_TILE(source, 1));
    InitRepeatedPiece(pixels + 2 * PIECE_SIZE, SOURCE_TILE(source, 2));

    HeapFree(HEAP_USER, source);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r1
	mov r6, r0
	mov r0, r5
	bl GetBackgroundPixels
	ldr r0, [r0, #0]
	mov r0, r0, lsr #8
	bl _AllocTailHEAP_USER
	mov r4, r0
	mov r0, r5
	bl GetBackgroundPixels
	mov r1, r4
	bl RenderCore_CPUCopyCompressed
	mov r0, r4
	mov r1, r6
	mov r2, #0x20
	bl MIi_CpuCopyFast
	mov r0, #0
	add r1, r6, #0x20
	mov r2, #0x60
	bl MIi_CpuClearFast
	add r0, r4, #0x20
	add r1, r6, #0x80
	mov r2, #0x20
	bl MIi_CpuCopyFast
	add r0, r4, #0x20
	add r1, r6, #0xa0
	mov r2, #0x20
	bl MIi_CpuCopyFast
	add r0, r6, #0x80
	add r1, r6, #0xc0
	mov r2, #0x40
	bl MIi_CpuCopyFast
	add r0, r4, #0x40
	add r1, r6, #0x100
	mov r2, #0x20
	bl MIi_CpuCopyFast
	add r0, r4, #0x40
	add r1, r6, #0x120
	mov r2, #0x20
	bl MIi_CpuCopyFast
	add r0, r6, #0x100
	add r1, r6, #0x140
	mov r2, #0x40
	bl MIi_CpuCopyFast
	mov r0, r4
	bl _FreeHEAP_USER
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the pieces of a filled box
NONMATCH_FUNC void FontWindowMWControl__InitFillPixels(u8 *pixels, void *background)
{
#ifdef NON_MATCHING
    void *source = LoadSourceTiles(background);

    InitFillPieces(pixels, SOURCE_TILE(source, 0), SOURCE_TILE(source, 1));

    HeapFree(HEAP_USER, source);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r1
	mov r6, r0
	mov r0, r5
	bl GetBackgroundPixels
	ldr r0, [r0, #0]
	mov r0, r0, lsr #8
	bl _AllocTailHEAP_USER
	mov r4, r0
	mov r0, r5
	bl GetBackgroundPixels
	mov r1, r4
	bl RenderCore_CPUCopyCompressed
	mov r0, r4
	mov r1, r6
	mov r2, #0x20
	bl MIi_CpuCopyFast
	mov r0, r4
	add r1, r6, #0x20
	mov r2, #0
	mov r3, #1
	bl TilePixels__FlipTile
	mov r0, #0
	add r1, r6, #0x40
	mov r2, #0x40
	bl MIi_CpuClearFast
	mov r0, r4
	add r1, r6, #0x80
	mov r2, #0x20
	bl MIi_CpuCopyFast
	mov r0, r4
	add r1, r6, #0xa0
	mov r2, #1
	mov r3, #0
	bl TilePixels__FlipTile
	mov r0, #0
	add r1, r6, #0xc0
	mov r2, #0x40
	bl MIi_CpuClearFast
	add r0, r4, #0x20
	add r1, r6, #0x100
	mov r2, #0x20
	bl MIi_CpuCopyFast
	add r0, r4, #0x20
	add r1, r6, #0x120
	mov r2, #0x20
	bl MIi_CpuCopyFast
	add r0, r6, #0x100
	add r1, r6, #0x140
	mov r2, #0x40
	bl MIi_CpuCopyFast
	mov r0, r4
	bl _FreeHEAP_USER
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the pieces of a filled box with no corners: all of it is the middle's tile
NONMATCH_FUNC void FontWindowMWControl__InitFlatFillPixels(u8 *pixels, void *background)
{
#ifdef NON_MATCHING
    void *source = LoadSourceTiles(background);

    InitFillPieces(pixels, SOURCE_TILE(source, 1), SOURCE_TILE(source, 1));

    HeapFree(HEAP_USER, source);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r1
	mov r6, r0
	mov r0, r5
	bl GetBackgroundPixels
	ldr r0, [r0, #0]
	mov r0, r0, lsr #8
	bl _AllocTailHEAP_USER
	mov r4, r0
	mov r0, r5
	bl GetBackgroundPixels
	mov r1, r4
	bl RenderCore_CPUCopyCompressed
	add r0, r4, #0x20
	mov r1, r6
	mov r2, #0x20
	bl MIi_CpuCopyFast
	add r0, r4, #0x20
	add r1, r6, #0x20
	mov r2, #0
	mov r3, #1
	bl TilePixels__FlipTile
	mov r0, #0
	add r1, r6, #0x40
	mov r2, #0x40
	bl MIi_CpuClearFast
	add r0, r4, #0x20
	add r1, r6, #0x80
	mov r2, #0x20
	bl MIi_CpuCopyFast
	add r0, r4, #0x20
	add r1, r6, #0xa0
	mov r2, #1
	mov r3, #0
	bl TilePixels__FlipTile
	mov r0, #0
	add r1, r6, #0xc0
	mov r2, #0x40
	bl MIi_CpuClearFast
	add r0, r4, #0x20
	add r1, r6, #0x100
	mov r2, #0x20
	bl MIi_CpuCopyFast
	add r0, r4, #0x20
	add r1, r6, #0x120
	mov r2, #0x20
	bl MIi_CpuCopyFast
	add r0, r6, #0x100
	add r1, r6, #0x140
	mov r2, #0x40
	bl MIi_CpuCopyFast
	mov r0, r4
	bl _FreeHEAP_USER
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Takes the pieces to the video memory, only once
NONMATCH_FUNC void FontWindowMWControl__LoadPixels(FontWindowMWControl *work)
{
#ifdef NON_MATCHING
    if (work->loadedPixels || (work->flags & FONTWINDOWMW_FLAG_NO_PIXELS) != 0)
        return;

    if ((work->flags & FONTWINDOWMW_FLAG_LOAD_PIXELS_NOW) != 0)
        LoadUncompressedPixels(work->pixels, work->tileCount * TILE_SIZE, PIXEL_MODE_SPRITE, work->vramPixels);
    else
        QueueUncompressedPixels(work->pixels, work->tileCount * TILE_SIZE, PIXEL_MODE_SPRITE, work->vramPixels);

    work->loadedPixels = TRUE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x28]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #8]
	tst r0, #2
	ldmneia sp!, {r4, pc}
	tst r0, #8
	ldrh r1, [r4, #0x2c]
	mov r2, #0
	ldr r0, [r4, #0x30]
	beq _0205A920
	ldr r3, [r4, #0x20]
	mov r1, r1, lsl #5
	bl LoadUncompressedPixels
	b _0205A92C
_0205A920:
	ldr r3, [r4, #0x20]
	mov r1, r1, lsl #5
	bl QueueUncompressedPixels
_0205A92C:
	mov r0, #1
	str r0, [r4, #0x28]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Draws a frame around the box, outside of it
NONMATCH_FUNC void FontWindowMWControl__DrawFrame(FontWindowMWControl *work)
{
#ifdef NON_MATCHING
    s16 x     = work->pos.x;
    s16 y     = work->pos.y;
    u32 sizeX = work->sizeX;
    u32 sizeY = work->sizeY;

    if (sizeX < FRAME_MIN_SIZE)
        sizeX = FRAME_MIN_SIZE;

    if (sizeY < FRAME_MIN_SIZE)
        sizeY = FRAME_MIN_SIZE;

    FontWindowMWControl__DrawFrameCorner(work, x - TILE_PIXELS, y - TILE_PIXELS, FALSE, FALSE);
    FontWindowMWControl__DrawFrameCorner(work, x + sizeX, y - TILE_PIXELS, TRUE, FALSE);
    FontWindowMWControl__DrawFrameCorner(work, x - TILE_PIXELS, y + sizeY, FALSE, TRUE);
    FontWindowMWControl__DrawFrameCorner(work, x + sizeX, y + sizeY, TRUE, TRUE);

    FontWindowMWControl__DrawFrameRow(work, x, y - TILE_PIXELS, sizeX, FALSE);
    FontWindowMWControl__DrawFrameRow(work, x, y + sizeY, sizeX, TRUE);

    FontWindowMWControl__DrawFrameColumn(work, x - TILE_PIXELS, y, sizeY, FALSE);
    FontWindowMWControl__DrawFrameColumn(work, x + sizeX, y, sizeY, TRUE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #8
	mov r10, r0
	ldrsh r4, [r10, #0x14]
	ldrsh r5, [r10, #0x16]
	ldrh r6, [r10, #0x18]
	sub r11, r4, #8
	sub r0, r5, #8
	mov r1, r11, lsl #0x10
	mov r2, r0, lsl #0x10
	str r0, [sp, #4]
	cmp r6, #8
	ldrh r7, [r10, #0x1a]
	mov r3, #0
	movlo r6, #8
	cmp r7, #8
	mov r0, r10
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	movlo r7, #8
	str r3, [sp]
	bl FontWindowMWControl__DrawFrameCorner
	ldr r0, [sp, #4]
	add r9, r4, r6
	mov r0, r0, lsl #0x10
	mov r1, r9, lsl #0x10
	mov r2, r0, asr #0x10
	mov r0, #0
	str r0, [sp]
	mov r1, r1, asr #0x10
	mov r0, r10
	mov r3, #1
	bl FontWindowMWControl__DrawFrameCorner
	add r8, r5, r7
	mov r0, #1
	mov r1, r11, lsl #0x10
	mov r2, r8, lsl #0x10
	str r0, [sp]
	mov r0, r10
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	mov r3, #0
	bl FontWindowMWControl__DrawFrameCorner
	mov r1, r9, lsl #0x10
	mov r2, r8, lsl #0x10
	mov r3, #1
	mov r0, r10
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	str r3, [sp]
	bl FontWindowMWControl__DrawFrameCorner
	ldr r0, [sp, #4]
	mov r1, r4
	mov r0, r0, lsl #0x10
	mov r2, r0, asr #0x10
	mov r0, #0
	str r0, [sp]
	mov r0, r10
	mov r3, r6
	bl FontWindowMWControl__DrawFrameRow
	mov r0, r8, lsl #0x10
	mov r2, r0, asr #0x10
	mov r0, #1
	str r0, [sp]
	mov r1, r4
	mov r3, r6
	mov r0, r10
	bl FontWindowMWControl__DrawFrameRow
	mov r0, r11, lsl #0x10
	mov r1, r0, asr #0x10
	mov r0, #0
	str r0, [sp]
	mov r0, r10
	mov r2, r5
	mov r3, r7
	bl FontWindowMWControl__DrawFrameColumn
	mov r1, r9, lsl #0x10
	mov r4, #1
	mov r0, r10
	mov r1, r1, asr #0x10
	mov r2, r5
	mov r3, r7
	str r4, [sp]
	bl FontWindowMWControl__DrawFrameColumn
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowMWControl__DrawFrameCorner(FontWindowMWControl *work, s16 x, s16 y, BOOL flipX, BOOL flipY)
{
#ifdef NON_MATCHING
    u16 name = work->name;

    GXOamAttr *oam = OAMSystem__Alloc(work->useEngineB, work->oamOrder);
    oam->attr01    = GetSpriteAttr01(x, y, GX_OAM_SHAPE_8x8 | (flipX ? GX_OAM_EFFECT_FLIP_H : 0) | (flipY ? GX_OAM_EFFECT_FLIP_V : 0));
    oam->attr2     = GetSpriteAttr2(work, name);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r5, r0
	mov r8, r1
	ldrb r1, [r5, #0x1d]
	ldr r0, [r5, #0x10]
	ldrh r4, [r5, #0x24]
	mov r7, r2
	mov r6, r3
	bl OAMSystem__Alloc
	ldr r1, =0x000001FF
	and r2, r7, #0xff
	strh r2, [r0]
	and r1, r8, r1
	strh r1, [r0, #2]
	cmp r6, #0
	ldrneh r1, [r0, #2]
	orrne r1, r1, #0x1000
	strneh r1, [r0, #2]
	ldr r1, [sp, #0x18]
	cmp r1, #0
	ldrneh r1, [r0, #2]
	orrne r1, r1, #0x2000
	strneh r1, [r0, #2]
	ldr r1, =0x000003FF
	ldrb r2, [r5, #0x1c]
	and r1, r4, r1
	ldrb r3, [r5, #0x1e]
	orr r1, r1, r2, lsl #10
	orr r1, r1, r3, lsl #12
	strh r1, [r0, #4]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Draws the top or the bottom of a frame with the longest sprites that fit. What is left at the end, under 8 pixels, is
// one more sprite over the one before it.
NONMATCH_FUNC void FontWindowMWControl__DrawFrameRow(FontWindowMWControl *work, s16 x, s16 y, u16 length, BOOL flipY)
{
#ifdef NON_MATCHING
    u16 attr2  = GetSpriteAttr2(work, work->name + work->pieceSize);
    u32 effect = flipY ? GX_OAM_EFFECT_FLIP_V : GX_OAM_EFFECT_NONE;
    GXOamAttr *oam;

    for (; length >= 32; length -= 32)
    {
        oam         = OAMSystem__Alloc(work->useEngineB, work->oamOrder);
        oam->attr01 = GetSpriteAttr01(x, y, GX_OAM_SHAPE_32x8 | effect);
        oam->attr2  = attr2;
        x += 32;
    }

    for (; length >= 16; length -= 16)
    {
        oam         = OAMSystem__Alloc(work->useEngineB, work->oamOrder);
        oam->attr01 = GetSpriteAttr01(x, y, GX_OAM_SHAPE_16x8 | effect);
        oam->attr2  = attr2;
        x += 16;
    }

    for (; length >= 8; length -= 8)
    {
        oam         = OAMSystem__Alloc(work->useEngineB, work->oamOrder);
        oam->attr01 = GetSpriteAttr01(x, y, GX_OAM_SHAPE_8x8 | effect);
        oam->attr2  = attr2;
        x += 8;
    }

    if (length != 0)
    {
        x -= 8 - length;
        oam         = OAMSystem__Alloc(work->useEngineB, work->oamOrder);
        oam->attr01 = GetSpriteAttr01(x, y, GX_OAM_SHAPE_8x8 | effect);
        oam->attr2  = attr2;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0xc
	mov r10, r0
	ldrh r5, [r10, #0x24]
	ldrh r4, [r10, #0x26]
	ldr r0, [sp, #0x30]
	mov r9, r1
	add r1, r5, r4
	cmp r0, #0
	mov r0, r1, lsl #0x10
	str r2, [sp]
	mov r6, #0
	str r0, [sp, #4]
	orrne r0, r6, #0x2000
	movne r0, r0, lsl #0x10
	movne r6, r0, lsr #0x10
	ldrb r0, [r10, #0x1e]
	mov r8, r3
	ldrb r1, [r10, #0x1c]
	mov r0, r0, lsl #0xc
	cmp r8, #0x20
	orr r0, r0, r1, lsl #10
	mov r0, r0, lsl #0x10
	str r0, [sp, #8]
	blo _0205ABF0
	ldr r0, [sp]
	ldr r2, =0x000003FF
	and r3, r0, #0xff
	ldr r0, [sp, #4]
	orr r3, r3, #0x4000
	and r1, r2, r0, lsr #16
	ldr r0, [sp, #8]
	orr r7, r6, #0x4000
	orr r1, r1, r0, lsr #16
	mov r0, r3, lsl #0x10
	mov r1, r1, lsl #0x10
	mov r5, r0, lsr #0x10
	mov r4, r1, lsr #0x10
	sub r11, r2, #0x200
_0205ABB0:
	ldrb r1, [r10, #0x1d]
	ldr r0, [r10, #0x10]
	bl OAMSystem__Alloc
	and r2, r9, r11
	sub r1, r8, #0x20
	orr r2, r2, r7
	mov r1, r1, lsl #0x10
	mov r8, r1, lsr #0x10
	strh r5, [r0]
	strh r2, [r0, #2]
	add r1, r9, #0x20
	strh r4, [r0, #4]
	mov r0, r1, lsl #0x10
	cmp r8, #0x20
	mov r9, r0, asr #0x10
	bhs _0205ABB0
_0205ABF0:
	cmp r8, #0x10
	blo _0205AC6C
	ldr r0, [sp]
	ldr r2, =0x000003FF
	and r3, r0, #0xff
	ldr r0, [sp, #4]
	orr r3, r3, #0x4000
	and r1, r2, r0, lsr #16
	ldr r0, [sp, #8]
	sub r7, r2, #0x200
	orr r1, r1, r0, lsr #16
	mov r0, r3, lsl #0x10
	mov r1, r1, lsl #0x10
	mov r5, r0, lsr #0x10
	mov r4, r1, lsr #0x10
_0205AC2C:
	ldrb r1, [r10, #0x1d]
	ldr r0, [r10, #0x10]
	bl OAMSystem__Alloc
	and r3, r9, r7
	sub r1, r8, #0x10
	mov r1, r1, lsl #0x10
	add r2, r9, #0x10
	orr r3, r3, r6
	mov r8, r1, lsr #0x10
	mov r1, r2, lsl #0x10
	mov r9, r1, asr #0x10
	strh r5, [r0]
	strh r3, [r0, #2]
	strh r4, [r0, #4]
	cmp r8, #0x10
	bhs _0205AC2C
_0205AC6C:
	cmp r8, #8
	blo _0205ACE4
	ldr r0, [sp]
	ldr r2, =0x000003FF
	and r3, r0, #0xff
	ldr r0, [sp, #4]
	sub r7, r2, #0x200
	and r1, r2, r0, lsr #16
	ldr r0, [sp, #8]
	orr r1, r1, r0, lsr #16
	mov r0, r3, lsl #0x10
	mov r1, r1, lsl #0x10
	mov r5, r0, lsr #0x10
	mov r4, r1, lsr #0x10
_0205ACA4:
	ldrb r1, [r10, #0x1d]
	ldr r0, [r10, #0x10]
	bl OAMSystem__Alloc
	and r3, r9, r7
	sub r1, r8, #8
	mov r1, r1, lsl #0x10
	add r2, r9, #8
	orr r3, r3, r6
	mov r8, r1, lsr #0x10
	mov r1, r2, lsl #0x10
	mov r9, r1, asr #0x10
	strh r5, [r0]
	strh r3, [r0, #2]
	strh r4, [r0, #4]
	cmp r8, #8
	bhs _0205ACA4
_0205ACE4:
	cmp r8, #0
	addeq sp, sp, #0xc
	ldmeqia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	rsb r0, r8, #8
	sub r2, r9, r0
	ldrb r1, [r10, #0x1d]
	ldr r0, [r10, #0x10]
	mov r4, r2, lsl #0x10
	bl OAMSystem__Alloc
	ldr r1, [sp]
	ldr r2, =0x000001FF
	and r5, r1, #0xff
	and r3, r2, r4, asr #16
	ldr r1, [sp, #4]
	add r2, r2, #0x200
	and r2, r2, r1, lsr #16
	strh r5, [r0]
	orr r1, r3, r6
	strh r1, [r0, #2]
	ldr r1, [sp, #8]
	orr r1, r2, r1, lsr #16
	strh r1, [r0, #4]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Draws one of the sides of a frame, the same way
NONMATCH_FUNC void FontWindowMWControl__DrawFrameColumn(FontWindowMWControl *work, s16 x, s16 y, u16 length, BOOL flipX)
{
#ifdef NON_MATCHING
    u16 attr2  = GetSpriteAttr2(work, work->name + 2 * work->pieceSize);
    u32 effect = flipX ? GX_OAM_EFFECT_FLIP_H : GX_OAM_EFFECT_NONE;
    GXOamAttr *oam;

    for (; length >= 32; length -= 32)
    {
        oam         = OAMSystem__Alloc(work->useEngineB, work->oamOrder);
        oam->attr01 = GetSpriteAttr01(x, y, GX_OAM_SHAPE_8x32 | effect);
        oam->attr2  = attr2;
        y += 32;
    }

    for (; length >= 16; length -= 16)
    {
        oam         = OAMSystem__Alloc(work->useEngineB, work->oamOrder);
        oam->attr01 = GetSpriteAttr01(x, y, GX_OAM_SHAPE_8x16 | effect);
        oam->attr2  = attr2;
        y += 16;
    }

    for (; length >= 8; length -= 8)
    {
        oam         = OAMSystem__Alloc(work->useEngineB, work->oamOrder);
        oam->attr01 = GetSpriteAttr01(x, y, GX_OAM_SHAPE_8x8 | effect);
        oam->attr2  = attr2;
        y += 8;
    }

    if (length != 0)
    {
        y -= 8 - length;
        oam         = OAMSystem__Alloc(work->useEngineB, work->oamOrder);
        oam->attr01 = GetSpriteAttr01(x, y, GX_OAM_SHAPE_8x8 | effect);
        oam->attr2  = attr2;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	mov r7, r0
	ldrh r5, [r7, #0x24]
	ldrh r4, [r7, #0x26]
	ldr r0, [sp, #0x28]
	mov r6, r2
	str r1, [sp]
	add r1, r5, r4, lsl #1
	mov r4, #0
	cmp r0, #0
	orrne r0, r4, #0x1000
	movne r0, r0, lsl #0x10
	movne r4, r0, lsr #0x10
	ldrb r0, [r7, #0x1e]
	mov r8, r1, lsl #0x10
	mov r5, r3
	ldrb r1, [r7, #0x1c]
	mov r0, r0, lsl #0xc
	cmp r5, #0x20
	orr r0, r0, r1, lsl #10
	mov r11, r0, lsl #0x10
	blo _0205AE14
	ldr r1, =0x000001FF
	ldr r0, [sp]
	add r2, r1, #0x200
	and r1, r0, r1
	orr r3, r4, #0x4000
	and r0, r2, r8, lsr #16
	orr r2, r1, r3
	orr r1, r0, r11, lsr #16
	mov r0, r2, lsl #0x10
	mov r1, r1, lsl #0x10
	mov r10, r0, lsr #0x10
	mov r9, r1, lsr #0x10
_0205ADD4:
	ldrb r1, [r7, #0x1d]
	ldr r0, [r7, #0x10]
	bl OAMSystem__Alloc
	and r1, r6, #0xff
	orr r2, r1, #0x8000
	sub r1, r5, #0x20
	strh r2, [r0]
	mov r1, r1, lsl #0x10
	add r2, r6, #0x20
	strh r10, [r0, #2]
	mov r5, r1, lsr #0x10
	mov r1, r2, lsl #0x10
	strh r9, [r0, #4]
	cmp r5, #0x20
	mov r6, r1, asr #0x10
	bhs _0205ADD4
_0205AE14:
	cmp r5, #0x10
	blo _0205AE88
	ldr r1, =0x000001FF
	ldr r0, [sp]
	add r2, r1, #0x200
	and r1, r0, r1
	and r0, r2, r8, lsr #16
	orr r2, r1, r4
	orr r1, r0, r11, lsr #16
	mov r0, r2, lsl #0x10
	mov r1, r1, lsl #0x10
	mov r10, r0, lsr #0x10
	mov r9, r1, lsr #0x10
_0205AE48:
	ldrb r1, [r7, #0x1d]
	ldr r0, [r7, #0x10]
	bl OAMSystem__Alloc
	and r1, r6, #0xff
	orr r2, r1, #0x8000
	sub r1, r5, #0x10
	strh r2, [r0]
	mov r1, r1, lsl #0x10
	add r2, r6, #0x10
	strh r10, [r0, #2]
	mov r5, r1, lsr #0x10
	mov r1, r2, lsl #0x10
	strh r9, [r0, #4]
	cmp r5, #0x10
	mov r6, r1, asr #0x10
	bhs _0205AE48
_0205AE88:
	cmp r5, #8
	blo _0205AEF8
	ldr r1, =0x000001FF
	ldr r0, [sp]
	add r2, r1, #0x200
	and r1, r0, r1
	and r0, r2, r8, lsr #16
	orr r2, r1, r4
	orr r1, r0, r11, lsr #16
	mov r0, r2, lsl #0x10
	mov r1, r1, lsl #0x10
	mov r10, r0, lsr #0x10
	mov r9, r1, lsr #0x10
_0205AEBC:
	ldrb r1, [r7, #0x1d]
	ldr r0, [r7, #0x10]
	bl OAMSystem__Alloc
	and r2, r6, #0xff
	sub r1, r5, #8
	strh r2, [r0]
	mov r1, r1, lsl #0x10
	add r2, r6, #8
	strh r10, [r0, #2]
	mov r5, r1, lsr #0x10
	mov r1, r2, lsl #0x10
	strh r9, [r0, #4]
	cmp r5, #8
	mov r6, r1, asr #0x10
	bhs _0205AEBC
_0205AEF8:
	cmp r5, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	rsb r0, r5, #8
	sub r0, r6, r0
	mov r2, r0, lsl #0x10
	ldrb r1, [r7, #0x1d]
	ldr r0, [r7, #0x10]
	mov r6, r2, asr #0x10
	bl OAMSystem__Alloc
	ldr r2, =0x000001FF
	ldr r1, [sp]
	and r5, r6, #0xff
	and r3, r1, r2
	add r1, r2, #0x200
	and r1, r1, r8, lsr #16
	strh r5, [r0]
	orr r2, r3, r4
	strh r2, [r0, #2]
	orr r1, r1, r11, lsr #16
	strh r1, [r0, #4]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Draws a filled box. One 16 pixels high has two sides of one sprite, and one 16 pixels wide a top and a bottom.
NONMATCH_FUNC void FontWindowMWControl__DrawFill(FontWindowMWControl *work)
{
#ifdef NON_MATCHING
    u16 sizeX = work->sizeX;
    s16 x     = work->pos.x;
    s16 y     = work->pos.y;
    u16 sizeY = work->sizeY;

    if (sizeX < FILL_MIN_SIZE)
        sizeX = FILL_MIN_SIZE;

    if (sizeY < FILL_MIN_SIZE)
        sizeY = FILL_MIN_SIZE;

    s16 right  = x + sizeX - TILE_PIXELS;
    s16 bottom = y + sizeY - TILE_PIXELS;

    if (sizeY == FILL_MIN_SIZE)
    {
        FontWindowMWControl__DrawFillSide(work, x, y, FALSE);
        FontWindowMWControl__DrawFillSide(work, right, y, TRUE);

        x += TILE_PIXELS;
        sizeX -= 2 * TILE_PIXELS;
    }
    else if (sizeX == FILL_MIN_SIZE)
    {
        FontWindowMWControl__DrawFillEnd(work, x, y, FALSE);
        FontWindowMWControl__DrawFillEnd(work, x, bottom, TRUE);

        y += TILE_PIXELS;
        sizeY -= 2 * TILE_PIXELS;
    }
    else
    {
        FontWindowMWControl__DrawFillCorner(work, x, y, FALSE, FALSE);
        FontWindowMWControl__DrawFillCorner(work, right, y, TRUE, FALSE);
        FontWindowMWControl__DrawFillCorner(work, x, bottom, FALSE, TRUE);
        FontWindowMWControl__DrawFillCorner(work, right, bottom, TRUE, TRUE);

        s32 pieceX = x + TILE_PIXELS;
        while (pieceX < right)
        {
            if (right - pieceX >= 2 * TILE_PIXELS)
            {
                FontWindowMWControl__DrawFillPiece(work, pieceX, y, 2, 1);
                FontWindowMWControl__DrawFillPiece(work, pieceX, bottom, 2, 1);
                pieceX += 2 * TILE_PIXELS;
            }
            else
            {
                FontWindowMWControl__DrawFillPiece(work, pieceX, y, 1, 1);
                FontWindowMWControl__DrawFillPiece(work, pieceX, bottom, 1, 1);
                pieceX += TILE_PIXELS;
            }
        }

        y += TILE_PIXELS;
        sizeY -= 2 * TILE_PIXELS;
    }

    if (sizeX == 0 || sizeY == 0)
        return;

    FontWindowMWControl__DrawFillMiddle(work, x, y, sizeX / TILE_PIXELS, sizeY / TILE_PIXELS);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #8
	mov r10, r0
	ldrh r0, [r10, #0x18]
	mov r3, #0
	str r0, [sp, #4]
	ldrsh r4, [r10, #0x14]
	mov r0, r0
	cmp r0, #0x10
	ldrsh r5, [r10, #0x16]
	movlo r0, #0x10
	strlo r0, [sp, #4]
	ldrh r7, [r10, #0x1a]
	ldr r0, [sp, #4]
	cmp r7, #0x10
	movlo r7, #0x10
	add r1, r4, r0
	add r0, r5, r7
	sub r2, r1, #8
	sub r1, r0, #8
	mov r0, r2, lsl #0x10
	mov r1, r1, lsl #0x10
	cmp r7, #0x10
	mov r9, r0, asr #0x10
	mov r6, r1, asr #0x10
	bne _0205B000
	mov r0, r10
	mov r1, r4
	mov r2, r5
	bl FontWindowMWControl__DrawFillSide
	mov r0, r10
	mov r1, r9
	mov r2, r5
	mov r3, #1
	bl FontWindowMWControl__DrawFillSide
	ldr r0, [sp, #4]
	add r2, r4, #8
	sub r1, r0, #0x10
	mov r0, r2, lsl #0x10
	mov r1, r1, lsl #0x10
	mov r4, r0, asr #0x10
	mov r0, r1, lsr #0x10
	str r0, [sp, #4]
	b _0205B170
_0205B000:
	ldr r0, [sp, #4]
	cmp r0, #0x10
	mov r0, r10
	bne _0205B04C
	mov r1, r4
	mov r2, r5
	bl FontWindowMWControl__DrawFillEnd
	mov r0, r10
	mov r1, r4
	mov r2, r6
	mov r3, #1
	bl FontWindowMWControl__DrawFillEnd
	add r0, r5, #8
	sub r1, r7, #0x10
	mov r0, r0, lsl #0x10
	mov r1, r1, lsl #0x10
	mov r5, r0, asr #0x10
	mov r7, r1, lsr #0x10
	b _0205B170
_0205B04C:
	mov r1, r4
	mov r2, r5
	str r3, [sp]
	bl FontWindowMWControl__DrawFillCorner
	mov r2, #0
	str r2, [sp]
	mov r0, r10
	mov r1, r9
	mov r2, r5
	mov r3, #1
	bl FontWindowMWControl__DrawFillCorner
	mov r0, #1
	str r0, [sp]
	mov r0, r10
	mov r1, r4
	mov r2, r6
	mov r3, #0
	bl FontWindowMWControl__DrawFillCorner
	mov r3, #1
	mov r0, r10
	mov r1, r9
	mov r2, r6
	str r3, [sp]
	bl FontWindowMWControl__DrawFillCorner
	add r8, r4, #8
	cmp r8, r9
	bge _0205B158
	mov r11, #1
_0205B0BC:
	sub r0, r9, r8
	cmp r0, #0x10
	blt _0205B110
	mov r0, #1
	mov r1, r8, lsl #0x10
	str r0, [sp]
	mov r0, r10
	mov r1, r1, asr #0x10
	mov r2, r5
	mov r3, #2
	bl FontWindowMWControl__DrawFillPiece
	mov r0, #1
	mov r1, r8, lsl #0x10
	str r0, [sp]
	mov r0, r10
	mov r1, r1, asr #0x10
	mov r2, r6
	mov r3, #2
	bl FontWindowMWControl__DrawFillPiece
	add r8, r8, #0x10
	b _0205B150
_0205B110:
	mov r1, r8, lsl #0x10
	mov r0, r10
	mov r1, r1, asr #0x10
	mov r2, r5
	mov r3, r11
	str r11, [sp]
	bl FontWindowMWControl__DrawFillPiece
	mov r0, #1
	mov r1, r8, lsl #0x10
	str r0, [sp]
	mov r0, r10
	mov r1, r1, asr #0x10
	mov r2, r6
	mov r3, #1
	bl FontWindowMWControl__DrawFillPiece
	add r8, r8, #8
_0205B150:
	cmp r8, r9
	blt _0205B0BC
_0205B158:
	add r0, r5, #8
	sub r1, r7, #0x10
	mov r0, r0, lsl #0x10
	mov r1, r1, lsl #0x10
	mov r5, r0, asr #0x10
	mov r7, r1, lsr #0x10
_0205B170:
	ldr r0, [sp, #4]
	cmp r0, #0
	cmpne r7, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r3, r0, lsl #0xd
	mov r1, r7, lsl #0xd
	mov r6, r1, lsr #0x10
	mov r0, r10
	mov r1, r4
	mov r2, r5
	mov r3, r3, lsr #0x10
	str r6, [sp]
	bl FontWindowMWControl__DrawFillMiddle
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowMWControl__DrawFillCorner(FontWindowMWControl *work, s16 x, s16 y, BOOL flipX, BOOL flipY)
{
#ifdef NON_MATCHING
    if (!IsOnScreen(x, y, 8, 8))
        return;

    u16 name = work->name;

    GXOamAttr *oam = OAMSystem__Alloc(work->useEngineB, work->oamOrder);
    oam->attr01    = GetSpriteAttr01(x, y, GX_OAM_SHAPE_8x8 | (flipX ? GX_OAM_EFFECT_FLIP_H : 0) | (flipY ? GX_OAM_EFFECT_FLIP_V : 0));
    oam->attr2     = GetSpriteAttr2(work, name);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r7, r1
	mov r8, r0
	mov r6, r2
	mov r5, r3
	adds r0, r7, #8
	ldmmiia sp!, {r4, r5, r6, r7, r8, pc}
	adds r0, r6, #8
	ldmmiia sp!, {r4, r5, r6, r7, r8, pc}
	cmp r7, #0x100
	cmplt r6, #0xc0
	ldmgeia sp!, {r4, r5, r6, r7, r8, pc}
	ldrb r1, [r8, #0x1d]
	ldr r0, [r8, #0x10]
	ldrh r4, [r8, #0x24]
	bl OAMSystem__Alloc
	ldr r1, =0x000001FF
	and r2, r6, #0xff
	strh r2, [r0]
	and r1, r7, r1
	strh r1, [r0, #2]
	cmp r5, #0
	ldrneh r1, [r0, #2]
	orrne r1, r1, #0x1000
	strneh r1, [r0, #2]
	ldr r1, [sp, #0x18]
	cmp r1, #0
	ldrneh r1, [r0, #2]
	orrne r1, r1, #0x2000
	strneh r1, [r0, #2]
	ldr r1, =0x000003FF
	ldrb r2, [r8, #0x1c]
	and r1, r4, r1
	ldrb r3, [r8, #0x1e]
	orr r1, r1, r2, lsl #10
	orr r1, r1, r3, lsl #12
	strh r1, [r0, #4]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Draws a whole side of a box 16 pixels high
NONMATCH_FUNC void FontWindowMWControl__DrawFillSide(FontWindowMWControl *work, s16 x, s16 y, BOOL flipX)
{
#ifdef NON_MATCHING
    if (!IsOnScreen(x, y, 8, 16))
        return;

    u16 name = work->name;

    GXOamAttr *oam = OAMSystem__Alloc(work->useEngineB, work->oamOrder);
    oam->attr01    = GetSpriteAttr01(x, y, GX_OAM_SHAPE_8x16 | (flipX ? GX_OAM_EFFECT_FLIP_H : 0));
    oam->attr2     = GetSpriteAttr2(work, name);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r6, r1
	mov r7, r0
	mov r8, r2
	mov r5, r3
	adds r0, r6, #8
	ldmmiia sp!, {r4, r5, r6, r7, r8, pc}
	adds r0, r8, #0x10
	ldmmiia sp!, {r4, r5, r6, r7, r8, pc}
	cmp r6, #0x100
	cmplt r8, #0xc0
	ldmgeia sp!, {r4, r5, r6, r7, r8, pc}
	ldrb r1, [r7, #0x1d]
	ldr r0, [r7, #0x10]
	ldrh r4, [r7, #0x24]
	bl OAMSystem__Alloc
	and r2, r8, #0xff
	ldr r1, =0x000001FF
	orr r2, r2, #0x8000
	strh r2, [r0]
	and r1, r6, r1
	strh r1, [r0, #2]
	cmp r5, #0
	ldrneh r1, [r0, #2]
	orrne r1, r1, #0x1000
	strneh r1, [r0, #2]
	ldr r1, =0x000003FF
	ldrb r2, [r7, #0x1c]
	and r1, r4, r1
	ldrb r3, [r7, #0x1e]
	orr r1, r1, r2, lsl #10
	orr r1, r1, r3, lsl #12
	strh r1, [r0, #4]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Draws the whole top or bottom of a box 16 pixels wide
NONMATCH_FUNC void FontWindowMWControl__DrawFillEnd(FontWindowMWControl *work, s16 x, s16 y, BOOL flipY)
{
#ifdef NON_MATCHING
    if (!IsOnScreen(x, y, 16, 8))
        return;

    u16 name = work->name + work->pieceSize;

    GXOamAttr *oam = OAMSystem__Alloc(work->useEngineB, work->oamOrder);
    oam->attr01    = GetSpriteAttr01(x, y, GX_OAM_SHAPE_16x8 | (flipY ? GX_OAM_EFFECT_FLIP_V : 0));
    oam->attr2     = GetSpriteAttr2(work, name);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r6, r1
	mov r7, r0
	mov r5, r2
	mov r4, r3
	adds r0, r6, #0x10
	ldmmiia sp!, {r4, r5, r6, r7, r8, pc}
	adds r0, r5, #8
	ldmmiia sp!, {r4, r5, r6, r7, r8, pc}
	cmp r6, #0x100
	cmplt r5, #0xc0
	ldmgeia sp!, {r4, r5, r6, r7, r8, pc}
	ldrh r3, [r7, #0x24]
	ldrh r2, [r7, #0x26]
	ldrb r1, [r7, #0x1d]
	ldr r0, [r7, #0x10]
	add r2, r3, r2
	mov r8, r2, lsl #0x10
	bl OAMSystem__Alloc
	and r2, r5, #0xff
	ldr r1, =0x000001FF
	orr r2, r2, #0x4000
	strh r2, [r0]
	and r1, r6, r1
	strh r1, [r0, #2]
	cmp r4, #0
	ldrneh r1, [r0, #2]
	orrne r1, r1, #0x2000
	strneh r1, [r0, #2]
	ldr r1, =0x000003FF
	ldrb r2, [r7, #0x1c]
	and r1, r1, r8, lsr #16
	ldrb r3, [r7, #0x1e]
	orr r1, r1, r2, lsl #10
	orr r1, r1, r3, lsl #12
	strh r1, [r0, #4]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Fills a part of the box, its size in tiles, with sprites of 2 by 2 tiles; an odd column goes at the right and an odd
// row at the bottom
NONMATCH_FUNC void FontWindowMWControl__DrawFillMiddle(FontWindowMWControl *work, s16 x, s16 y, u16 sizeX, u16 sizeY)
{
#ifdef NON_MATCHING
    s32 i;
    u16 evenSizeX = sizeX;

    if ((sizeX & 1) != 0)
    {
        s32 lastX = x + (sizeX - 1) * TILE_PIXELS;

        for (i = 0; i < sizeY; i += 2)
        {
            FontWindowMWControl__DrawFillPiece(work, lastX, y + i * TILE_PIXELS, 1, 2);
        }

        // Never so: the loop goes past an odd size
        if (i < sizeY)
            FontWindowMWControl__DrawFillPiece(work, lastX, y + i * TILE_PIXELS, 1, 1);

        evenSizeX = sizeX - 1;
    }

    if ((sizeY & 1) != 0)
    {
        s32 lastY = y + (sizeY - 1) * TILE_PIXELS;

        for (i = 0; i < sizeX; i += 2)
        {
            FontWindowMWControl__DrawFillPiece(work, x + i * TILE_PIXELS, lastY, 2, 1);
        }

        // The original compares the row's place in pixels, not the column, with the size: it's so only near the top of
        // the screen, and it draws one tile more after the last one.
        if (lastY < sizeY)
            FontWindowMWControl__DrawFillPiece(work, x + i * TILE_PIXELS, lastY, 1, 1);

        sizeY = sizeY - 1;
    }

    s32 pieceY = y;
    for (s32 row = 0; row < sizeY; row += 2)
    {
        for (i = 0; i < evenSizeX; i += 2)
        {
            FontWindowMWControl__DrawFillPiece(work, x + i * TILE_PIXELS, pieceY, 2, 2);
        }

        pieceY += 2 * TILE_PIXELS;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x1c
	mov r7, r3
	str r1, [sp, #4]
	mov r10, r0
	mov r11, r2
	tst r7, #1
	ldr r9, [sp, #0x40]
	beq _0205B43C
	ldr r1, [sp, #4]
	sub r0, r7, #1
	str r0, [sp, #0x14]
	add r0, r1, r0, lsl #3
	cmp r9, #0
	str r0, [sp, #0x18]
	mov r5, #0
	ble _0205B3FC
	mov r0, r0, lsl #0x10
	mov r6, r11
	mov r4, r0, asr #0x10
	mov r8, #2
_0205B3D0:
	mov r1, r6, lsl #0x10
	mov r2, r1, asr #0x10
	mov r0, r10
	mov r1, r4
	mov r3, #1
	str r8, [sp]
	bl FontWindowMWControl__DrawFillPiece
	add r5, r5, #2
	cmp r5, r9
	add r6, r6, #0x10
	blt _0205B3D0
_0205B3FC:
	cmp r5, r9
	bge _0205B42C
	ldr r0, [sp, #0x18]
	add r2, r11, r5, lsl #3
	mov r1, r0, lsl #0x10
	mov r2, r2, lsl #0x10
	mov r3, #1
	mov r0, r10
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	str r3, [sp]
	bl FontWindowMWControl__DrawFillPiece
_0205B42C:
	ldr r0, [sp, #0x14]
	mov r0, r0, lsl #0x10
	mov r6, r0, lsr #0x10
	b _0205B440
_0205B43C:
	mov r6, r7
_0205B440:
	tst r9, #1
	beq _0205B4E4
	sub r0, r9, #1
	str r0, [sp, #0x10]
	add r0, r11, r0, lsl #3
	cmp r7, #0
	str r0, [sp, #8]
	mov r5, #0
	ble _0205B4A0
	mov r0, r0, lsl #0x10
	ldr r4, [sp, #4]
	mov r8, r0, asr #0x10
_0205B470:
	mov r0, r4, lsl #0x10
	mov r1, r0, asr #0x10
	mov r0, #1
	str r0, [sp]
	mov r0, r10
	mov r2, r8
	mov r3, #2
	bl FontWindowMWControl__DrawFillPiece
	add r5, r5, #2
	cmp r5, r7
	add r4, r4, #0x10
	blt _0205B470
_0205B4A0:
	ldr r0, [sp, #8]
	cmp r0, r9
	bge _0205B4D8
	ldr r0, [sp, #4]
	mov r3, #1
	add r0, r0, r5, lsl #3
	mov r1, r0, lsl #0x10
	ldr r0, [sp, #8]
	mov r1, r1, asr #0x10
	mov r2, r0, lsl #0x10
	mov r0, r10
	mov r2, r2, asr #0x10
	str r3, [sp]
	bl FontWindowMWControl__DrawFillPiece
_0205B4D8:
	ldr r0, [sp, #0x10]
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
_0205B4E4:
	mov r0, #0
	cmp r9, #0
	str r0, [sp, #0xc]
	addle sp, sp, #0x1c
	ldmleia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r5, #2
_0205B4FC:
	mov r8, #0
	cmp r6, #0
	ble _0205B540
	mov r0, r11, lsl #0x10
	ldr r7, [sp, #4]
	mov r4, r0, asr #0x10
_0205B514:
	mov r1, r7, lsl #0x10
	mov r0, r10
	mov r2, r4
	mov r1, r1, asr #0x10
	str r5, [sp]
	mov r3, r5
	bl FontWindowMWControl__DrawFillPiece
	add r8, r8, #2
	cmp r8, r6
	add r7, r7, #0x10
	blt _0205B514
_0205B540:
	ldr r0, [sp, #0xc]
	add r11, r11, #0x10
	add r0, r0, #2
	str r0, [sp, #0xc]
	cmp r0, r9
	blt _0205B4FC
	add sp, sp, #0x1c
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Draws a sprite of the middle, 1 or 2 tiles on each side
NONMATCH_FUNC void FontWindowMWControl__DrawFillPiece(FontWindowMWControl *work, s16 x, s16 y, u16 sizeX, u16 sizeY)
{
#ifdef NON_MATCHING
    if (!IsOnScreen(x, y, sizeX * TILE_PIXELS, sizeY * TILE_PIXELS))
        return;

    u16 name = work->name + 2 * work->pieceSize;

    u32 shape = GX_OAM_SHAPE_8x8;
    if (sizeX == 2 && sizeY == 2)
        shape = GX_OAM_SHAPE_16x16;
    else if (sizeX == 2)
        shape = GX_OAM_SHAPE_16x8;
    else if (sizeY == 2)
        shape = GX_OAM_SHAPE_8x16;

    GXOamAttr *oam = OAMSystem__Alloc(work->useEngineB, work->oamOrder);
    oam->attr01    = GetSpriteAttr01(x, y, shape);
    oam->attr2     = GetSpriteAttr2(work, name);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r6, r1
	mov r4, r3
	mov r7, r0
	mov r5, r2
	adds r0, r6, r4, lsl #3
	ldmmiia sp!, {r4, r5, r6, r7, r8, pc}
	ldrh r0, [sp, #0x18]
	adds r0, r5, r0, lsl #3
	ldmmiia sp!, {r4, r5, r6, r7, r8, pc}
	cmp r6, #0x100
	cmplt r5, #0xc0
	ldmgeia sp!, {r4, r5, r6, r7, r8, pc}
	ldrh r3, [r7, #0x24]
	ldrh r2, [r7, #0x26]
	ldrb r1, [r7, #0x1d]
	ldr r0, [r7, #0x10]
	add r2, r3, r2, lsl #1
	mov r8, r2, lsl #0x10
	bl OAMSystem__Alloc
	ldr r1, =0x000001FF
	and r2, r5, #0xff
	strh r2, [r0]
	and r1, r6, r1
	strh r1, [r0, #2]
	cmp r4, #2
	ldreqh r1, [sp, #0x18]
	cmpeq r1, #2
	bne _0205B5E4
	ldrh r1, [r0, #2]
	orr r1, r1, #0x4000
	strh r1, [r0, #2]
	b _0205B610
_0205B5E4:
	cmp r4, #2
	bne _0205B5FC
	ldrh r1, [r0, #0]
	orr r1, r1, #0x4000
	strh r1, [r0]
	b _0205B610
_0205B5FC:
	ldrh r1, [sp, #0x18]
	cmp r1, #2
	ldreqh r1, [r0, #0]
	orreq r1, r1, #0x8000
	streqh r1, [r0]
_0205B610:
	ldr r1, =0x000003FF
	ldrb r2, [r7, #0x1c]
	and r1, r1, r8, lsr #16
	ldrb r3, [r7, #0x1e]
	orr r1, r1, r2, lsl #10
	orr r1, r1, r3, lsl #12
	strh r1, [r0, #4]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}
