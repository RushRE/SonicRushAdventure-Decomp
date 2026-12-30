#include <game/text/fontWindowFrame.h>
#include <game/graphics/background.h>
#include <game/graphics/tilePixels.h>
#include <game/graphics/mappingsQueue.h>
#include <game/graphics/oamSystem.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/pixelsQueue.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/swapBuffer3D.h>
#include <game/graphics/vramSystem.h>
#include <game/math/mtMath.h>
#include <game/system/allocator.h>

// --------------------
// CONSTANTS
// --------------------

#define VRAM_CHARACTER_UNIT 0x4000  // the steps of a background's characters in the video memory
#define VRAM_BASE_UNIT      0x10000 // and of the base they are counted from

#define TILE_SIZE              0x20 // bytes of a tile of 16 colors
#define TILE_PIXELS            8
#define PALETTE_ROW_COLOR_SIZE 0x20 // bytes of a palette of 16 colors
#define OAM_NAME_UNIT_SHIFT    5    // a sprite's tile number counts 32 bytes with the smallest step
#define SCREEN_TILES_X         32
#define SCREEN_TILES_Y         24

// the file the window is made from
#define FRAME_SOURCE_TILES  5    // tiles on each side
#define FRAME_CORNER_TILES  2    // a corner of it, on each side
#define FRAME_MIDDLE_PIXELS 0x10 // where its middle tile starts
#define FRAME_END_PIXELS    0x18 // where its last two tiles start

// The pieces the sprites use, in tiles from the first one. The sides are the same tile repeated, so the piece for a
// long sprite starts where the one for a short sprite does.
#define PIECE_TILES_16x16  4
#define PIECE_CORNERS      0x00 // four of 16x16: top left, top right, bottom left, bottom right
#define PIECE_LEFT         0x10 // 16x32
#define PIECE_RIGHT        0x18 // 16x32
#define PIECE_TOP_8        0x20 // 16x16, with only the first 8 pixels of each line used
#define PIECE_TOP_16       0x24 // 16x16
#define PIECE_TOP_32       0x28 // 32x16
#define PIECE_BOTTOM_8     0x30 // 16x16, with only the first 8 pixels of each line used
#define PIECE_BOTTOM_16    0x34 // 16x16
#define PIECE_BOTTOM_32    0x38 // 32x16
#define PIECE_MIDDLE       0x40 // 32x32
#define PIECE_TOTAL_TILES  0x50

#define PIECE_NAME(name, piece, shift) ((name) + (((piece) / PIECE_TILES_16x16) << (shift)))
#define PIECE_PIXELS(pixels, piece)    ((pixels) + (piece) * TILE_SIZE)

#define AFFINE_NONE         0xFFFF
#define AFFINE_SCALE_MARGIN 0x80 // added to the scale, so the pieces are a little larger and leave no gap between them

#define OAM_X_MASK (GX_OAM_ATTR01_X_MASK >> GX_OAM_ATTR01_X_SHIFT)

// --------------------
// ENUMS
// --------------------

// the sides a sprite can have: 8 pixels, twice as many for each step
enum PieceSize_
{
    PIECE_SIZE_8,
    PIECE_SIZE_16,
    PIECE_SIZE_32,
    PIECE_SIZE_64,

    PIECE_SIZE_COUNT,
};

// --------------------
// VARIABLES
// --------------------

// Unused: the pieces of a window by number
static const u16 unusedPieceTiles[13] = { 6, 8, 12, 10, 9, 16, 14, 4, 3, 2, 1, 0, 13 };

static const u16 pieceSizes[PIECE_SIZE_COUNT] = { 8, 16, 32, 64 };

#define PIECE_SHAPE_SIZE(shape) ((u32)(shape) >> 16) // the size is in the second half of the attributes
#define PIECE_NO_SHAPE          0xFFFF               // there is no sprite like that

static const u16 pieceShapeSizes[PIECE_SIZE_COUNT][PIECE_SIZE_COUNT] = {
    { PIECE_SHAPE_SIZE(GX_OAM_SHAPE_8x8), PIECE_SHAPE_SIZE(GX_OAM_SHAPE_8x16), PIECE_SHAPE_SIZE(GX_OAM_SHAPE_8x32), PIECE_NO_SHAPE },
    { PIECE_SHAPE_SIZE(GX_OAM_SHAPE_16x8), PIECE_SHAPE_SIZE(GX_OAM_SHAPE_16x16), PIECE_SHAPE_SIZE(GX_OAM_SHAPE_16x32), PIECE_NO_SHAPE },
    { PIECE_SHAPE_SIZE(GX_OAM_SHAPE_32x8), PIECE_SHAPE_SIZE(GX_OAM_SHAPE_32x16), PIECE_SHAPE_SIZE(GX_OAM_SHAPE_32x32), PIECE_SHAPE_SIZE(GX_OAM_SHAPE_32x64) },
    { PIECE_NO_SHAPE, PIECE_NO_SHAPE, PIECE_SHAPE_SIZE(GX_OAM_SHAPE_64x32), PIECE_SHAPE_SIZE(GX_OAM_SHAPE_64x64) },
};

typedef void (*FontWindowFrameFunc)(FontWindowFrame *work);

// These have a row for each type with a column for each archive, and only the first archive has functions
FontWindowFrameFunc loadGraphicsTable[FONTWINDOWFRAME_TYPE_COUNT] = { FontWindowFrame__LoadBackground, FontWindowFrame__LoadSprites };
FontWindowFrameFunc drawTable[FONTWINDOWFRAME_TYPE_COUNT]         = { FontWindowFrame__DrawBackground, FontWindowFrame__DrawSprites };

// --------------------
// INLINE FUNCTIONS
// --------------------

RUSH_INLINE u32 GetSpriteMode(BOOL useEngineB)
{
    return useEngineB != GRAPHICS_ENGINE_A ? GXS_GetOBJVRamModeChar() : GX_GetOBJVRamModeChar();
}

// Which of the five rows or columns of the file a tile of the window takes
RUSH_INLINE s32 GetSourceTile(s32 position, u16 size)
{
    if (position == 0)
        return 0;

    if (position == size - 1)
        return 4;

    if (position == 1)
        return 1;

    if (position == size - 2)
        return 3;

    return 2;
}

// --------------------
// FUNCTIONS
// --------------------

// Leaves it with no window
NONMATCH_FUNC void FontWindowFrame__Init(FontWindowFrame *work)
{
#ifdef NON_MATCHING
    MI_CpuClear32(work, sizeof(*work));

    work->archiveID = 2; // none: the archives are 0 and 1
    work->type      = FONTWINDOWFRAME_TYPE_NONE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, r4
	mov r0, #0
	mov r2, #0x38
	bl MIi_CpuClear32
	mov r0, #2
	str r0, [r4, #0x10]
	mov r0, #3
	str r0, [r4, #0x14]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Makes a window of a background's tiles. fillTile is what is left in its place when it's cleared.
NONMATCH_FUNC void FontWindowFrame__SetupBackground(FontWindowFrame *work, u32 archiveID, void *background, FontWindowFrameFlags flags, s16 startX, s16 startY, u16 sizeX, u16 sizeY,
                                      BOOL useEngineB, u16 bgID, u16 paletteRow, u16 startTile, u16 fillTile)
{
#ifdef NON_MATCHING
    FontWindowFrame__Release(work);

    work->flags         = flags;
    work->startX        = startX;
    work->startY        = startY;
    work->sizeX         = sizeX;
    work->sizeY         = sizeY;
    work->background    = background;
    work->archiveID     = archiveID;
    work->type          = FONTWINDOWFRAME_TYPE_BACKGROUND;
    work->useEngineB    = useEngineB;
    work->bg.bgID       = bgID;
    work->bg.paletteRow = paletteRow;
    work->bg.startTile  = startTile;
    work->bg.loaded     = FONTWINDOWFRAME_LOADED_NONE;

    FontWindowFrame__InitMappings(work, fillTile);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r6, r0
	mov r5, r1
	mov r4, r2
	mov r7, r3
	bl FontWindowFrame__Release
	ldrsh r1, [sp, #0x18]
	str r7, [r6]
	ldrsh r0, [sp, #0x1c]
	strh r1, [r6, #4]
	ldrh r1, [sp, #0x20]
	strh r0, [r6, #6]
	ldrh r0, [sp, #0x24]
	strh r1, [r6, #8]
	ldr r1, [sp, #0x28]
	strh r0, [r6, #0xa]
	str r4, [r6, #0xc]
	str r5, [r6, #0x10]
	mov r2, #0
	str r2, [r6, #0x14]
	ldrh r0, [sp, #0x2c]
	str r1, [r6, #0x18]
	ldrh r1, [sp, #0x30]
	strh r0, [r6, #0x1c]
	ldrh r0, [sp, #0x34]
	strh r1, [r6, #0x1e]
	ldrh r1, [sp, #0x38]
	strh r0, [r6, #0x20]
	mov r0, r6
	strh r2, [r6, #0x22]
	bl FontWindowFrame__InitMappings
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes a window of sprites, with its pieces in the sprites' video memory
NONMATCH_FUNC void FontWindowFrame__SetupSprites(FontWindowFrame *work, u32 archiveID, void *background, FontWindowFrameFlags flags, s16 startX, s16 startY, u16 sizeX, u16 sizeY,
                                   BOOL useEngineB, u8 oamPriority, u8 oamOrder, u16 paletteRow)
{
#ifdef NON_MATCHING
    u32 size = PIECE_TOTAL_TILES;

    FontWindowFrame__Release(work);

    work->flags              = flags;
    work->startX             = startX;
    work->startY             = startY;
    work->sizeX              = sizeX;
    work->sizeY              = sizeY;
    work->background         = background;
    work->archiveID          = archiveID;
    work->type               = FONTWINDOWFRAME_TYPE_SPRITES;
    work->useEngineB         = useEngineB;
    work->sprite.posX        = 0;
    work->sprite.posY        = 0;
    work->sprite.oamPriority = oamPriority;
    work->sprite.oamOrder    = oamOrder;
    work->sprite.paletteRow  = paletteRow;
    work->sprite.loaded      = FONTWINDOWFRAME_LOADED_NONE;
    work->sprite.tileCount   = PIECE_TOTAL_TILES;

    work->sprite.pixels = HeapAllocHead(HEAP_USER, PIECE_TOTAL_TILES * TILE_SIZE);
    FontWindowFrame__InitSpritePixels(work->sprite.pixels, background);

    switch (GetSpriteMode(useEngineB))
    {
        case GX_OBJVRAMMODE_CHAR_1D_32K:
            break;

        case GX_OBJVRAMMODE_CHAR_1D_64K:
            size >>= 1;
            break;

        case GX_OBJVRAMMODE_CHAR_1D_128K:
            size >>= 2;
            break;
    }
    work->sprite.vramPixels = VRAMSystem__AllocSpriteVram(useEngineB, size);

    work->sprite.scaleX  = FLOAT_TO_FX32(1.0);
    work->sprite.scaleY  = FLOAT_TO_FX32(1.0);
    work->sprite.offsetX = 0;
    work->sprite.offsetY = 0;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r6, r0
	mov r5, r1
	mov r4, r2
	mov r7, r3
	bl FontWindowFrame__Release
	ldrsh r0, [sp, #0x18]
	str r7, [r6]
	ldrsh r1, [sp, #0x1c]
	strh r0, [r6, #4]
	ldrh r0, [sp, #0x20]
	strh r1, [r6, #6]
	ldrh r1, [sp, #0x24]
	strh r0, [r6, #8]
	ldr r0, [sp, #0x28]
	strh r1, [r6, #0xa]
	str r4, [r6, #0xc]
	str r5, [r6, #0x10]
	mov r1, #1
	str r1, [r6, #0x14]
	str r0, [r6, #0x18]
	mov r2, #0
	strh r2, [r6, #0x1c]
	ldrb r1, [sp, #0x2c]
	strh r2, [r6, #0x1e]
	ldrb r0, [sp, #0x30]
	strb r1, [r6, #0x20]
	ldrh r1, [sp, #0x34]
	strb r0, [r6, #0x21]
	mov r0, #0x50
	strb r1, [r6, #0x22]
	strh r2, [r6, #0x24]
	strh r0, [r6, #0x26]
	mov r0, #0xa00
	bl _AllocHeadHEAP_USER
	mov r1, r4
	str r0, [r6, #0x28]
	bl FontWindowFrame__InitSpritePixels
	ldr r0, [sp, #0x28]
	mov r1, #0x50
	cmp r0, #0
	ldrne r2, =0x04001000
	ldrne r0, =0x00300010
	ldrne r2, [r2, #0]
	bne _02054E64
	mov r0, #0x4000000
	ldr r2, [r0, #0]
	ldr r0, =0x00300010
_02054E64:
	and r2, r2, r0
	cmp r2, #0x10
	beq _02054E90
	ldr r0, =0x00100010
	cmp r2, r0
	beq _02054E8C
	add r0, r0, #0x100000
	cmp r2, r0
	moveq r1, r1, lsr #2
	b _02054E90
_02054E8C:
	mov r1, r1, lsr #1
_02054E90:
	ldr r0, [sp, #0x28]
	bl VRAMSystem__AllocSpriteVram
	str r0, [r6, #0x2c]
	mov r0, #0x1000
	strh r0, [r6, #0x30]
	strh r0, [r6, #0x32]
	mov r0, #0
	strh r0, [r6, #0x34]
	strh r0, [r6, #0x36]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Gives back its memory and leaves it with no window
NONMATCH_FUNC void FontWindowFrame__Release(FontWindowFrame *work)
{
#ifdef NON_MATCHING
    switch (work->type)
    {
        case FONTWINDOWFRAME_TYPE_BACKGROUND:
            if (work->bg.mappings != NULL)
            {
                HeapFree(HEAP_USER, work->bg.mappings);
                work->bg.mappings = NULL;
            }
            break;

        case FONTWINDOWFRAME_TYPE_SPRITES:
            if (work->sprite.pixels != NULL)
            {
                HeapFree(HEAP_USER, work->sprite.pixels);
                work->sprite.pixels = NULL;
            }

            if (work->sprite.vramPixels != NULL)
            {
                VRAMSystem__FreeSpriteVram(work->useEngineB, work->sprite.vramPixels);
                work->sprite.vramPixels = NULL;
            }
            break;
    }

    FontWindowFrame__Init(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x14]
	cmp r0, #0
	beq _02054EE4
	cmp r0, #1
	beq _02054F00
	b _02054F34
_02054EE4:
	ldr r0, [r4, #0x2c]
	cmp r0, #0
	beq _02054F34
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0x2c]
	b _02054F34
_02054F00:
	ldr r0, [r4, #0x28]
	cmp r0, #0
	beq _02054F18
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0x28]
_02054F18:
	ldr r1, [r4, #0x2c]
	cmp r1, #0
	beq _02054F34
	ldr r0, [r4, #0x18]
	bl VRAMSystem__FreeSpriteVram
	mov r0, #0
	str r0, [r4, #0x2c]
_02054F34:
	mov r0, r4
	bl FontWindowFrame__Init
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Takes to the video memory what isn't there yet
NONMATCH_FUNC void FontWindowFrame__LoadGraphics(FontWindowFrame *work)
{
#ifdef NON_MATCHING
    loadGraphicsTable[work->type + work->archiveID](work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r3, [r0, #0x14]
	ldr r1, =loadGraphicsTable
	ldr r2, [r0, #0x10]
	add r1, r1, r3, lsl #2
	ldr r1, [r1, r2, lsl #2]
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Takes to the video memory what isn't there yet, and draws the window
NONMATCH_FUNC void FontWindowFrame__Draw(FontWindowFrame *work)
{
#ifdef NON_MATCHING
    loadGraphicsTable[work->type + work->archiveID](work);
    drawTable[work->type + work->archiveID](work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r3, [r4, #0x14]
	ldr r1, =loadGraphicsTable
	ldr r2, [r4, #0x10]
	add r1, r1, r3, lsl #2
	ldr r1, [r1, r2, lsl #2]
	blx r1
	ldr r2, [r4, #0x14]
	ldr r0, =drawTable
	ldr r1, [r4, #0x10]
	add r0, r0, r2, lsl #2
	ldr r1, [r0, r1, lsl #2]
	mov r0, r4
	blx r1
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Takes a background's window off the screen; it comes back the next time it's drawn
NONMATCH_FUNC void FontWindowFrame__ClearMappings(FontWindowFrame *work)
{
#ifdef NON_MATCHING
    s32 mode;
    u16 screenBaseA;
    u16 screenBaseBlock;
    GetVRAMTileConfig(work->useEngineB, work->bg.bgID, &mode, &screenBaseA, &screenBaseBlock);

    u16 *mappings = work->bg.mappings + work->bg.mapWidth * work->bg.mapHeight;
    if ((work->flags & FONTWINDOWFRAME_FLAG_LOAD_MAPPINGS_NOW) != 0)
        Mappings__LoadUnknown(mappings, 0, 0, work->bg.mapWidth, 0, mode, screenBaseA, screenBaseBlock, work->bg.mapX, work->bg.mapY, work->bg.mapWidth, work->bg.mapHeight);
    else
        Mappings__ReadMappingsCompressed(mappings, 0, 0, work->bg.mapWidth, 0, mode, screenBaseA, screenBaseBlock, work->bg.mapX, work->bg.mapY, work->bg.mapWidth,
                                         work->bg.mapHeight);

    work->bg.loaded &= ~FONTWINDOWFRAME_LOADED_MAPPINGS;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #0x28
	add r1, sp, #0x20
	mov r4, r0
	str r1, [sp]
	ldrh r1, [r4, #0x1c]
	ldr r0, [r4, #0x18]
	add r2, sp, #0x24
	add r3, sp, #0x22
	and r1, r1, #0xff
	bl GetVRAMTileConfig
	ldr r0, [r4, #0]
	ldrh ip, [r4, #0x2a]
	ldrh r3, [r4, #0x28]
	tst r0, #0x20
	mov r1, #0
	mul r0, r3, ip
	str r1, [sp]
	beq _0205503C
	ldr lr, [sp, #0x24]
	mov r2, r1
	str lr, [sp, #4]
	ldrh lr, [sp, #0x22]
	str lr, [sp, #8]
	ldrh lr, [sp, #0x20]
	str lr, [sp, #0xc]
	ldrh lr, [r4, #0x24]
	str lr, [sp, #0x10]
	ldrh lr, [r4, #0x26]
	str lr, [sp, #0x14]
	str r3, [sp, #0x18]
	str ip, [sp, #0x1c]
	ldr ip, [r4, #0x2c]
	add r0, ip, r0, lsl #1
	bl Mappings__LoadUnknown
	b _0205507C
_0205503C:
	ldr lr, [sp, #0x24]
	mov r2, r1
	str lr, [sp, #4]
	ldrh lr, [sp, #0x22]
	str lr, [sp, #8]
	ldrh lr, [sp, #0x20]
	str lr, [sp, #0xc]
	ldrh lr, [r4, #0x24]
	str lr, [sp, #0x10]
	ldrh lr, [r4, #0x26]
	str lr, [sp, #0x14]
	str r3, [sp, #0x18]
	str ip, [sp, #0x1c]
	ldr ip, [r4, #0x2c]
	add r0, ip, r0, lsl #1
	bl Mappings__ReadMappingsCompressed
_0205507C:
	ldrh r0, [r4, #0x22]
	bic r0, r0, #4
	strh r0, [r4, #0x22]
	add sp, sp, #0x28
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Moves a window of sprites, in pixels
NONMATCH_FUNC void FontWindowFrame__SetSpritePosition(FontWindowFrame *work, s16 x, s16 y)
{
#ifdef NON_MATCHING
    work->sprite.posX = x;
    work->sprite.posY = y;
#else
    // clang-format off
	strh r1, [r0, #0x1c]
	strh r2, [r0, #0x1e]
	bx lr
// clang-format on
#endif
}

// Scales a window of sprites about a pivot, in pixels from its corner
NONMATCH_FUNC void FontWindowFrame__SetSpriteScale(FontWindowFrame *work, s16 scaleX, s16 scaleY, s16 pivotX, s16 pivotY)
{
#ifdef NON_MATCHING
    work->sprite.scaleX  = scaleX;
    work->sprite.scaleY  = scaleY;
    work->sprite.offsetX = pivotX - FX32_TO_WHOLE(pivotX * scaleX);
    work->sprite.offsetY = pivotY - FX32_TO_WHOLE(pivotY * scaleY);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldrsh lr, [sp, #8]
	mul r4, r3, r1
	mul ip, lr, r2
	strh r1, [r0, #0x30]
	strh r2, [r0, #0x32]
	sub r1, r3, r4, asr #12
	strh r1, [r0, #0x34]
	sub r1, lr, ip, asr #12
	strh r1, [r0, #0x36]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Takes a background's palette, tiles and window to the video memory, each one only once
NONMATCH_FUNC void FontWindowFrame__LoadBackground(FontWindowFrame *work)
{
#ifdef NON_MATCHING
    s32 mode;
    u16 baseA;
    u16 baseBlock;

    if ((work->bg.loaded & FONTWINDOWFRAME_LOADED_PALETTE) == 0 && (work->flags & FONTWINDOWFRAME_FLAG_NO_PALETTE) == 0)
    {
        void *palette = GetBackgroundPalette(work->background);
        if (palette != NULL)
        {
            u32 vramPalette = (work->useEngineB == GRAPHICS_ENGINE_A ? VRAM_BG_PLTT : VRAM_DB_BG_PLTT) + work->bg.paletteRow * PALETTE_ROW_COLOR_SIZE;

            if ((work->flags & FONTWINDOWFRAME_FLAG_LOAD_PALETTE_NOW) != 0)
                LoadCompressedPalette(palette, PALETTE_MODE_SPRITE, vramPalette);
            else
                QueueCompressedPalette(palette, PALETTE_MODE_SPRITE, vramPalette);
        }

        work->bg.loaded |= FONTWINDOWFRAME_LOADED_PALETTE;
    }

    if ((work->bg.loaded & FONTWINDOWFRAME_LOADED_PIXELS) == 0 && (work->flags & FONTWINDOWFRAME_FLAG_NO_PIXELS) == 0)
    {
        void *pixels = GetBackgroundPixels(work->background);
        if (pixels != NULL)
        {
            u8 *vram = (u8 *)(work->useEngineB == GRAPHICS_ENGINE_A ? VRAM_BG : VRAM_DB_BG);
            GetVRAMCharacterConfig(work->useEngineB, work->bg.bgID, &baseA, &baseBlock);

            vram += baseBlock * VRAM_CHARACTER_UNIT + baseA * VRAM_BASE_UNIT;
            vram += work->bg.startTile * TILE_SIZE;

            if ((work->flags & FONTWINDOWFRAME_FLAG_LOAD_PIXELS_NOW) != 0)
                LoadCompressedPixels(pixels, PIXEL_MODE_SPRITE, vram);
            else
                QueueCompressedPixels(pixels, PIXEL_MODE_SPRITE, vram);
        }

        work->bg.loaded |= FONTWINDOWFRAME_LOADED_PIXELS;
    }

    if ((work->bg.loaded & FONTWINDOWFRAME_LOADED_MAPPINGS) == 0 && (work->flags & FONTWINDOWFRAME_FLAG_NO_MAPPINGS) == 0)
    {
        GetVRAMTileConfig(work->useEngineB, work->bg.bgID, &mode, &baseA, &baseBlock);

        if ((work->flags & FONTWINDOWFRAME_FLAG_LOAD_MAPPINGS_NOW) != 0)
            Mappings__LoadUnknown(work->bg.mappings, 0, 0, work->bg.mapWidth, 0, mode, baseA, baseBlock, work->bg.mapX, work->bg.mapY, work->bg.mapWidth,
                                  work->bg.mapHeight);
        else
            Mappings__ReadMappingsCompressed(work->bg.mappings, 0, 0, work->bg.mapWidth, 0, mode, baseA, baseBlock, work->bg.mapX, work->bg.mapY,
                                             work->bg.mapWidth, work->bg.mapHeight);

        work->bg.loaded |= FONTWINDOWFRAME_LOADED_MAPPINGS;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #0x28
	mov r6, r0
	ldrh r0, [r6, #0x22]
	tst r0, #1
	bne _0205513C
	ldr r0, [r6, #0]
	tst r0, #1
	bne _0205513C
	ldr r0, [r6, #0xc]
	bl GetBackgroundPalette
	cmp r0, #0
	beq _02055130
	ldr r1, [r6, #0x18]
	ldrh r2, [r6, #0x1e]
	cmp r1, #0
	moveq r3, #0x5000000
	ldrne r3, =0x05000400
	ldr r1, [r6, #0]
	add r2, r3, r2, lsl #5
	tst r1, #8
	mov r1, #0
	beq _0205512C
	bl LoadCompressedPalette
	b _02055130
_0205512C:
	bl QueueCompressedPalette
_02055130:
	ldrh r0, [r6, #0x22]
	orr r0, r0, #1
	strh r0, [r6, #0x22]
_0205513C:
	ldrh r0, [r6, #0x22]
	tst r0, #2
	bne _020551D4
	ldr r0, [r6, #0]
	tst r0, #2
	bne _020551D4
	ldr r0, [r6, #0xc]
	bl GetBackgroundPixels
	movs r4, r0
	beq _020551C8
	ldr r0, [r6, #0x18]
	ldrh r1, [r6, #0x1c]
	cmp r0, #0
	moveq r5, #0x6000000
	ldr r0, [r6, #0x18]
	add r2, sp, #0x22
	add r3, sp, #0x20
	and r1, r1, #0xff
	movne r5, #0x6200000
	bl GetVRAMCharacterConfig
	ldrh r1, [sp, #0x20]
	ldr r0, [r6, #0]
	ldrh r3, [sp, #0x22]
	mov r2, r1, lsl #0xe
	tst r0, #0x10
	add r2, r2, r3, lsl #16
	ldrh r1, [r6, #0x20]
	add r2, r5, r2
	mov r0, r4
	add r2, r2, r1, lsl #5
	mov r1, #0
	beq _020551C4
	bl LoadCompressedPixels
	b _020551C8
_020551C4:
	bl QueueCompressedPixels
_020551C8:
	ldrh r0, [r6, #0x22]
	orr r0, r0, #2
	strh r0, [r6, #0x22]
_020551D4:
	ldrh r0, [r6, #0x22]
	tst r0, #4
	addne sp, sp, #0x28
	ldmneia sp!, {r4, r5, r6, pc}
	ldr r0, [r6, #0]
	tst r0, #4
	addne sp, sp, #0x28
	ldmneia sp!, {r4, r5, r6, pc}
	add r0, sp, #0x20
	str r0, [sp]
	ldrh r1, [r6, #0x1c]
	ldr r0, [r6, #0x18]
	add r2, sp, #0x24
	add r3, sp, #0x22
	and r1, r1, #0xff
	bl GetVRAMTileConfig
	ldr r0, [r6, #0]
	mov r1, #0
	tst r0, #0x20
	ldrh r3, [r6, #0x28]
	mov r2, r1
	beq _02055270
	str r1, [sp]
	ldr r0, [sp, #0x24]
	str r0, [sp, #4]
	ldrh r0, [sp, #0x22]
	str r0, [sp, #8]
	ldrh r0, [sp, #0x20]
	str r0, [sp, #0xc]
	ldrh r0, [r6, #0x24]
	str r0, [sp, #0x10]
	ldrh r0, [r6, #0x26]
	str r0, [sp, #0x14]
	str r3, [sp, #0x18]
	ldrh r0, [r6, #0x2a]
	str r0, [sp, #0x1c]
	ldr r0, [r6, #0x2c]
	bl Mappings__LoadUnknown
	b _020552B0
_02055270:
	str r1, [sp]
	ldr r0, [sp, #0x24]
	str r0, [sp, #4]
	ldrh r0, [sp, #0x22]
	str r0, [sp, #8]
	ldrh r0, [sp, #0x20]
	str r0, [sp, #0xc]
	ldrh r0, [r6, #0x24]
	str r0, [sp, #0x10]
	ldrh r0, [r6, #0x26]
	str r0, [sp, #0x14]
	str r3, [sp, #0x18]
	ldrh r0, [r6, #0x2a]
	str r0, [sp, #0x1c]
	ldr r0, [r6, #0x2c]
	bl Mappings__ReadMappingsCompressed
_020552B0:
	ldrh r0, [r6, #0x22]
	orr r0, r0, #4
	strh r0, [r6, #0x22]
	add sp, sp, #0x28
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Takes the sprites' palette and pieces to the video memory, each one only once
NONMATCH_FUNC void FontWindowFrame__LoadSprites(FontWindowFrame *work)
{
#ifdef NON_MATCHING
    if ((work->sprite.loaded & FONTWINDOWFRAME_LOADED_PALETTE) == 0 && (work->flags & FONTWINDOWFRAME_FLAG_NO_PALETTE) == 0)
    {
        void *palette = GetBackgroundPalette(work->background);
        if (palette != NULL)
        {
            u32 vramPalette = (work->useEngineB == GRAPHICS_ENGINE_A ? VRAM_OBJ_PLTT : VRAM_DB_OBJ_PLTT) + work->sprite.paletteRow * PALETTE_ROW_COLOR_SIZE;

            if ((work->flags & FONTWINDOWFRAME_FLAG_LOAD_PALETTE_NOW) != 0)
                LoadCompressedPalette(palette, PALETTE_MODE_SPRITE, vramPalette);
            else
                QueueCompressedPalette(palette, PALETTE_MODE_SPRITE, vramPalette);
        }

        work->sprite.loaded |= FONTWINDOWFRAME_LOADED_PALETTE;
    }

    if ((work->sprite.loaded & FONTWINDOWFRAME_LOADED_PIXELS) == 0 && (work->flags & FONTWINDOWFRAME_FLAG_NO_PIXELS) == 0)
    {
        if ((work->flags & FONTWINDOWFRAME_FLAG_LOAD_PIXELS_NOW) != 0)
            LoadUncompressedPixels(work->sprite.pixels, work->sprite.tileCount * TILE_SIZE, PIXEL_MODE_SPRITE, work->sprite.vramPixels);
        else
            QueueUncompressedPixels(work->sprite.pixels, work->sprite.tileCount * TILE_SIZE, PIXEL_MODE_SPRITE, work->sprite.vramPixels);

        work->sprite.loaded |= FONTWINDOWFRAME_LOADED_PIXELS;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldrh r0, [r4, #0x24]
	tst r0, #1
	bne _02055338
	ldr r0, [r4, #0]
	tst r0, #1
	bne _02055338
	ldr r0, [r4, #0xc]
	bl GetBackgroundPalette
	cmp r0, #0
	beq _0205532C
	ldr r1, [r4, #0x18]
	ldrb r2, [r4, #0x22]
	cmp r1, #0
	ldreq r3, =0x05000200
	ldr r1, [r4, #0]
	ldrne r3, =0x05000600
	tst r1, #8
	add r2, r3, r2, lsl #5
	mov r1, #0
	beq _02055328
	bl LoadCompressedPalette
	b _0205532C
_02055328:
	bl QueueCompressedPalette
_0205532C:
	ldrh r0, [r4, #0x24]
	orr r0, r0, #1
	strh r0, [r4, #0x24]
_02055338:
	ldrh r0, [r4, #0x24]
	tst r0, #2
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0]
	tst r0, #2
	ldmneia sp!, {r4, pc}
	tst r0, #0x10
	ldrh r1, [r4, #0x26]
	mov r2, #0
	ldr r0, [r4, #0x28]
	beq _02055374
	ldr r3, [r4, #0x2c]
	mov r1, r1, lsl #5
	bl LoadUncompressedPixels
	b _02055380
_02055374:
	ldr r3, [r4, #0x2c]
	mov r1, r1, lsl #5
	bl QueueUncompressedPixels
_02055380:
	ldrh r0, [r4, #0x24]
	orr r0, r0, #2
	strh r0, [r4, #0x24]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// A background's window is on the screen once it's loaded
NONMATCH_FUNC void FontWindowFrame__DrawBackground(FontWindowFrame *work)
{
#ifdef NON_MATCHING
    // Nothing to do
#else
    // clang-format off
	bx lr
// clang-format on
#endif
}

// Draws the window with sprites, at its scale
NONMATCH_FUNC void FontWindowFrame__DrawSprites(FontWindowFrame *work)
{
#ifdef NON_MATCHING
    if (work->sprite.scaleX == 0 || work->sprite.scaleY == 0)
        return;

    u32 vram;
    u32 mode;
    if (work->useEngineB == GRAPHICS_ENGINE_A)
    {
        vram = (u32)work->sprite.vramPixels - (u32)VRAM_OBJ;
        mode = GX_GetOBJVRamModeChar();
    }
    else
    {
        vram = (u32)work->sprite.vramPixels - (u32)VRAM_DB_OBJ;
        mode = GXS_GetOBJVRamModeChar();
    }

    u16 name = vram >> OAM_NAME_UNIT_SHIFT;
    u16 nameShift; // the numbers from one piece of 16x16 to the next
    switch (mode)
    {
        case GX_OBJVRAMMODE_CHAR_1D_32K:
            nameShift = 2;
            break;

        case GX_OBJVRAMMODE_CHAR_1D_64K:
            name >>= 1;
            nameShift = 1;
            break;

        case GX_OBJVRAMMODE_CHAR_1D_128K:
            name >>= 2;
            nameShift = 0;
            break;

        default:
            return;
    }

    s16 x = work->sprite.offsetX + (work->sprite.posX + work->startX * TILE_PIXELS);
    s16 y = work->sprite.offsetY + (work->sprite.posY + work->startY * TILE_PIXELS);

    u32 affineID = AFFINE_NONE;
    if (work->sprite.scaleX != FLOAT_TO_FX32(1.0) || work->sprite.scaleY != FLOAT_TO_FX32(1.0))
    {
        MtxFx22 matrix;
        fx32 inverseY = FX_Inv(work->sprite.scaleY + AFFINE_SCALE_MARGIN);
        fx32 inverseX = FX_Inv(work->sprite.scaleX + AFFINE_SCALE_MARGIN);
        MTX_Scale22(&matrix, inverseX, inverseY);

        affineID            = OAMSystem__AddAffineSprite(work->useEngineB, &matrix);
        GXOamAffine *affine = (GXOamAffine *)OAMSystem__GetList1(work->useEngineB);
        G2_SetOBJAffine(&affine[affineID], &matrix);
    }

    FontWindowFrame__DrawSpriteWindow(work->useEngineB, x, y, work->sizeX, work->sizeY, work->sprite.oamPriority, work->sprite.oamOrder, work->sprite.paletteRow, name, nameShift,
                                      affineID, work->sprite.scaleX, work->sprite.scaleY);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #0x34
	mov r4, r0
	ldrsh r0, [r4, #0x30]
	cmp r0, #0
	ldrnesh r1, [r4, #0x32]
	cmpne r1, #0
	addeq sp, sp, #0x34
	ldmeqia sp!, {r4, r5, r6, r7, r8, r9, pc}
	ldr r2, [r4, #0x18]
	cmp r2, #0
	ldr r2, [r4, #0x2c]
	bne _020553E4
	mov r5, #0x4000000
	sub r2, r2, #0x6400000
	mov r3, r2, lsl #0xb
	ldr r5, [r5, #0]
	b _020553F4
_020553E4:
	ldr r5, =0x04001000
	sub r2, r2, #0x6600000
	ldr r5, [r5, #0]
	mov r3, r2, lsl #0xb
_020553F4:
	ldr r2, =0x00300010
	mov r7, r3, lsr #0x10
	and r3, r5, r2
	cmp r3, #0x10
	beq _02055428
	ldr r2, =0x00100010
	cmp r3, r2
	beq _02055430
	add r2, r2, #0x100000
	cmp r3, r2
	beq _02055440
	add sp, sp, #0x34
	ldmia sp!, {r4, r5, r6, r7, r8, r9, pc}
_02055428:
	mov r6, #2
	b _0205544C
_02055430:
	mov r2, r7, lsl #0xf
	mov r7, r2, lsr #0x10
	mov r6, #1
	b _0205544C
_02055440:
	mov r2, r7, lsl #0xe
	mov r7, r2, lsr #0x10
	mov r6, #0
_0205544C:
	ldrsh r8, [r4, #4]
	ldrsh r5, [r4, #0x1c]
	ldrsh r3, [r4, #6]
	ldrsh r2, [r4, #0x1e]
	add r8, r5, r8, lsl #3
	ldrsh r9, [r4, #0x34]
	ldrsh r5, [r4, #0x36]
	add r2, r2, r3, lsl #3
	cmp r0, #0x1000
	add r3, r5, r2
	add r8, r9, r8
	mov r2, r8, lsl #0x10
	mov r3, r3, lsl #0x10
	cmpeq r1, #0x1000
	mov r8, r2, asr #0x10
	mov r9, r3, asr #0x10
	ldreq r5, =0x0000FFFF
	beq _02055508
	add r0, r1, #0x80
	bl FX_Inv
	ldrsh r1, [r4, #0x30]
	mov r5, r0
	add r0, r1, #0x80
	bl FX_Inv
	mov r1, r0
	add r0, sp, #0x24
	mov r2, r5
	bl MTX_Scale22_
	ldr r0, [r4, #0x18]
	add r1, sp, #0x24
	bl OAMSystem__AddAffineSprite
	mov r5, r0
	ldr r0, [r4, #0x18]
	bl OAMSystem__GetList1
	ldr r1, [sp, #0x24]
	add r0, r0, r5, lsl #5
	mov r1, r1, asr #4
	strh r1, [r0, #6]
	ldr r1, [sp, #0x28]
	mov r1, r1, asr #4
	strh r1, [r0, #0xe]
	ldr r1, [sp, #0x2c]
	mov r1, r1, asr #4
	strh r1, [r0, #0x16]
	ldr r1, [sp, #0x30]
	mov r1, r1, asr #4
	strh r1, [r0, #0x1e]
_02055508:
	ldrh r0, [r4, #0xa]
	mov r1, r8
	mov r2, r9
	str r0, [sp]
	ldrb r0, [r4, #0x20]
	str r0, [sp, #4]
	ldrb r0, [r4, #0x21]
	str r0, [sp, #8]
	ldrb r0, [r4, #0x22]
	str r0, [sp, #0xc]
	str r7, [sp, #0x10]
	str r6, [sp, #0x14]
	str r5, [sp, #0x18]
	ldrsh r0, [r4, #0x30]
	str r0, [sp, #0x1c]
	ldrsh r0, [r4, #0x32]
	str r0, [sp, #0x20]
	ldrh r3, [r4, #8]
	ldr r0, [r4, #0x18]
	bl FontWindowFrame__DrawSpriteWindow
	add sp, sp, #0x34
	ldmia sp!, {r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Draws the corners, the sides and the middle of a window with the largest sprites that fit
NONMATCH_FUNC void FontWindowFrame__DrawSpriteWindow(BOOL useEngineB, s16 x, s16 y, u16 sizeX, u16 sizeY, u32 oamPriority, u32 oamOrder, u32 paletteRow, u16 name, u16 nameShift, u32 affineID,
                                       s32 scaleX, s32 scaleY)
{
#ifdef NON_MATCHING
    s32 right  = x + (sizeX - FRAME_CORNER_TILES) * TILE_PIXELS;
    s32 bottom = y + (sizeY - FRAME_CORNER_TILES) * TILE_PIXELS;

    FontWindowFrame__DrawPiece(useEngineB, x, y, name, oamPriority, oamOrder, paletteRow, PIECE_SIZE_16, PIECE_SIZE_16, affineID, x, y, scaleX, scaleY);
    FontWindowFrame__DrawPiece(useEngineB, (s16)right, y, name + (1 << nameShift), oamPriority, oamOrder, paletteRow, PIECE_SIZE_16, PIECE_SIZE_16, affineID, x, y, scaleX, scaleY);
    FontWindowFrame__DrawPiece(useEngineB, x, (s16)bottom, name + (2 << nameShift), oamPriority, oamOrder, paletteRow, PIECE_SIZE_16, PIECE_SIZE_16, affineID, x, y, scaleX,
                               scaleY);
    FontWindowFrame__DrawPiece(useEngineB, (s16)right, (s16)bottom, name + (3 << nameShift), oamPriority, oamOrder, paletteRow, PIECE_SIZE_16, PIECE_SIZE_16, affineID, x, y,
                               scaleX, scaleY);

    s16 pieceX;
    s16 pieceY;
    s16 left;
    s16 tiles;
    u32 size;

    // the left and the right side
    pieceY = y + FRAME_CORNER_TILES * TILE_PIXELS;
    for (left = sizeY - 2 * FRAME_CORNER_TILES; left > 0; left -= tiles)
    {
        if (left >= 4)
        {
            tiles = 4;
            size  = PIECE_SIZE_32;
        }
        else if (left >= 2)
        {
            tiles = 2;
            size  = PIECE_SIZE_16;
        }
        else
        {
            tiles = 1;
            size  = PIECE_SIZE_8;
        }

        FontWindowFrame__DrawPiece(useEngineB, x, pieceY, PIECE_NAME(name, PIECE_LEFT, nameShift), oamPriority, oamOrder, paletteRow, PIECE_SIZE_16, size, affineID, x, y, scaleX,
                                   scaleY);
        FontWindowFrame__DrawPiece(useEngineB, (s16)right, pieceY, PIECE_NAME(name, PIECE_RIGHT, nameShift), oamPriority, oamOrder, paletteRow, PIECE_SIZE_16, size, affineID, x,
                                   y, scaleX, scaleY);

        pieceY += tiles * TILE_PIXELS;
    }

    // the top and the bottom
    pieceX = x + FRAME_CORNER_TILES * TILE_PIXELS;
    for (left = sizeX - 2 * FRAME_CORNER_TILES; left > 0; left -= tiles)
    {
        s32 topPiece;
        s32 bottomPiece;

        if (left >= 4)
        {
            tiles       = 4;
            size        = PIECE_SIZE_32;
            topPiece    = PIECE_TOP_32;
            bottomPiece = PIECE_BOTTOM_32;
        }
        else if (left >= 2)
        {
            tiles       = 2;
            size        = PIECE_SIZE_16;
            topPiece    = PIECE_TOP_16;
            bottomPiece = PIECE_BOTTOM_16;
        }
        else
        {
            tiles       = 1;
            size        = PIECE_SIZE_16; // the second half of the piece is empty
            topPiece    = PIECE_TOP_8;
            bottomPiece = PIECE_BOTTOM_8;
        }

        FontWindowFrame__DrawPiece(useEngineB, pieceX, y, PIECE_NAME(name, topPiece, nameShift), oamPriority, oamOrder, paletteRow, size, PIECE_SIZE_16, affineID, x, y, scaleX,
                                   scaleY);
        FontWindowFrame__DrawPiece(useEngineB, pieceX, (s16)bottom, PIECE_NAME(name, bottomPiece, nameShift), oamPriority, oamOrder, paletteRow, size, PIECE_SIZE_16, affineID, x,
                                   y, scaleX, scaleY);

        pieceX += tiles * TILE_PIXELS;
    }

    // the middle
    s16 rowTiles;
    pieceY = y + FRAME_CORNER_TILES * TILE_PIXELS;
    for (s16 rowsLeft = sizeY - 2 * FRAME_CORNER_TILES; rowsLeft > 0; rowsLeft -= rowTiles)
    {
        u32 height;

        if (rowsLeft >= 4)
        {
            rowTiles = 4;
            height   = PIECE_SIZE_32;
        }
        else if (rowsLeft >= 2)
        {
            rowTiles = 2;
            height   = PIECE_SIZE_16;
        }
        else
        {
            rowTiles = 1;
            height   = PIECE_SIZE_8;
        }

        pieceX = x + FRAME_CORNER_TILES * TILE_PIXELS;
        for (left = sizeX - 2 * FRAME_CORNER_TILES; left > 0; left -= tiles)
        {
            if (left >= 4)
            {
                tiles = 4;
                size  = PIECE_SIZE_32;
            }
            else if (left >= 2)
            {
                tiles = 2;
                size  = PIECE_SIZE_16;
            }
            else
            {
                tiles = 1;
                size  = PIECE_SIZE_8;
            }

            FontWindowFrame__DrawPiece(useEngineB, pieceX, pieceY, PIECE_NAME(name, PIECE_MIDDLE, nameShift), oamPriority, oamOrder, paletteRow, size, height, affineID, x, y,
                                       scaleX, scaleY);

            pieceX += tiles * TILE_PIXELS;
        }

        pieceY += rowTiles * TILE_PIXELS;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x84
	ldr r9, [sp, #0xac]
	ldr r4, [sp, #0xb0]
	mov r5, #1
	str r4, [sp, #0xb0]
	ldr r4, [sp, #0xb4]
	mov r10, r1
	str r4, [sp, #0xb4]
	ldr r8, [sp, #0xc0]
	ldr r7, [sp, #0xc4]
	ldr r11, [sp, #0xc8]
	str r0, [sp, #0x28]
	str r9, [sp]
	ldr r4, [sp, #0xb0]
	str r4, [sp, #4]
	ldr r4, [sp, #0xb4]
	str r4, [sp, #8]
	str r5, [sp, #0xc]
	str r5, [sp, #0x10]
	str r8, [sp, #0x14]
	str r2, [sp, #0x2c]
	str r10, [sp, #0x18]
	ldr r4, [sp, #0x2c]
	str r4, [sp, #0x1c]
	ldrh r4, [sp, #0xb8]
	str r7, [sp, #0x20]
	str r3, [sp, #0x30]
	str r11, [sp, #0x24]
	mov r3, r4
	str r4, [sp, #0x5c]
	bl FontWindowFrame__DrawPiece
	str r9, [sp]
	ldr r0, [sp, #0xb0]
	mov r3, #1
	str r0, [sp, #4]
	ldr r0, [sp, #0xb4]
	mov r2, r4
	str r0, [sp, #8]
	ldr r0, [sp, #0x30]
	sub r0, r0, #2
	add r5, r10, r0, lsl #3
	mov r0, r5, lsl #0x10
	mov r1, r0, asr #0x10
	ldrh r0, [sp, #0xbc]
	str r3, [sp, #0xc]
	str r3, [sp, #0x10]
	str r0, [sp, #0x58]
	add r0, r2, r3, lsl r0
	str r8, [sp, #0x14]
	mov r0, r0, lsl #0x10
	str r10, [sp, #0x18]
	mov r3, r0, lsr #0x10
	ldr r0, [sp, #0x2c]
	str r0, [sp, #0x1c]
	str r7, [sp, #0x20]
	str r11, [sp, #0x24]
	ldr r0, [sp, #0x28]
	ldr r2, [sp, #0x2c]
	bl FontWindowFrame__DrawPiece
	str r9, [sp]
	ldr r0, [sp, #0xb0]
	ldrh r4, [sp, #0xa8]
	str r0, [sp, #4]
	ldr r0, [sp, #0xb4]
	ldr r6, [sp, #0x5c]
	str r0, [sp, #8]
	mov r0, #1
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	str r8, [sp, #0x14]
	str r10, [sp, #0x18]
	ldr r0, [sp, #0x2c]
	ldr r3, [sp, #0x58]
	str r0, [sp, #0x1c]
	str r7, [sp, #0x20]
	str r11, [sp, #0x24]
	mov ip, #2
	add r3, r6, ip, lsl r3
	mov r3, r3, lsl #0x10
	ldr r0, [sp, #0x2c]
	sub r1, r4, #2
	add r0, r0, r1, lsl #3
	str r0, [sp, #0x54]
	mov r0, r0, lsl #0x10
	mov r2, r0, asr #0x10
	ldr r0, [sp, #0x28]
	mov r1, r10
	mov r3, r3, lsr #0x10
	bl FontWindowFrame__DrawPiece
	str r9, [sp]
	ldr r0, [sp, #0xb0]
	ldr r2, [sp, #0x54]
	str r0, [sp, #4]
	ldr r0, [sp, #0xb4]
	mov r1, r5, lsl #0x10
	str r0, [sp, #8]
	mov r0, #1
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	str r8, [sp, #0x14]
	str r10, [sp, #0x18]
	ldr r0, [sp, #0x2c]
	mov r2, r2, lsl #0x10
	str r0, [sp, #0x1c]
	str r7, [sp, #0x20]
	ldr r6, [sp, #0x5c]
	ldr r3, [sp, #0x58]
	mov ip, #3
	add r3, r6, ip, lsl r3
	mov r3, r3, lsl #0x10
	ldr r0, [sp, #0x28]
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	mov r3, r3, lsr #0x10
	str r11, [sp, #0x24]
	bl FontWindowFrame__DrawPiece
	sub r0, r4, #4
	str r0, [sp, #0x50]
	mov r0, r0, lsl #0x10
	mov r4, r0, asr #0x10
	ldr r0, [sp, #0x2c]
	cmp r4, #0
	add r0, r0, #0x10
	str r0, [sp, #0x4c]
	mov r0, r0, lsl #0x10
	mov r6, r0, asr #0x10
	ble _020558AC
	mov r0, r5, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp, #0x48]
	cmp r4, #0
	ble _020558AC
	ldr r1, [sp, #0x5c]
	ldr r0, [sp, #0x58]
	mov r2, #4
	add r3, r1, r2, lsl r0
	mov r2, #6
	add r1, r1, r2, lsl r0
	mov r0, r3, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [sp, #0x78]
	mov r0, r1, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [sp, #0x7c]
_020557B4:
	cmp r4, #4
	blt _020557CC
	mov r0, #2
	mov r5, #4
	str r0, [sp, #0x70]
	b _020557EC
_020557CC:
	cmp r4, #2
	movlt r0, #0
	movlt r5, #1
	strlt r0, [sp, #0x70]
	blt _020557EC
	mov r0, #1
	mov r5, #2
	str r0, [sp, #0x70]
_020557EC:
	str r9, [sp]
	ldr r0, [sp, #0xb0]
	ldr r3, [sp, #0x78]
	str r0, [sp, #4]
	ldr r0, [sp, #0xb4]
	mov r1, r10
	str r0, [sp, #8]
	mov r0, #1
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x70]
	mov r2, r6
	str r0, [sp, #0x10]
	str r8, [sp, #0x14]
	str r10, [sp, #0x18]
	ldr r0, [sp, #0x2c]
	str r0, [sp, #0x1c]
	str r7, [sp, #0x20]
	ldr r0, [sp, #0x28]
	str r11, [sp, #0x24]
	bl FontWindowFrame__DrawPiece
	str r9, [sp]
	ldr r0, [sp, #0xb0]
	ldr r3, [sp, #0x7c]
	str r0, [sp, #4]
	ldr r0, [sp, #0xb4]
	mov r2, r6
	str r0, [sp, #8]
	mov r0, #1
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x70]
	str r0, [sp, #0x10]
	str r8, [sp, #0x14]
	str r10, [sp, #0x18]
	ldr r0, [sp, #0x2c]
	str r0, [sp, #0x1c]
	str r7, [sp, #0x20]
	str r11, [sp, #0x24]
	ldr r0, [sp, #0x28]
	ldr r1, [sp, #0x48]
	bl FontWindowFrame__DrawPiece
	sub r0, r4, r5
	mov r0, r0, lsl #0x10
	mov r4, r0, asr #0x10
	add r0, r6, r5, lsl #3
	mov r0, r0, lsl #0x10
	mov r6, r0, asr #0x10
	cmp r4, #0
	bgt _020557B4
_020558AC:
	ldr r0, [sp, #0x30]
	sub r0, r0, #4
	mov r0, r0, lsl #0x10
	mov r4, r0, asr #0x10
	add r0, r10, #0x10
	mov r0, r0, lsl #0x10
	cmp r4, #0
	mov r6, r0, asr #0x10
	ble _02055A2C
	ldr r0, [sp, #0x54]
	cmp r4, #0
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp, #0x40]
	ble _02055A2C
_020558E8:
	cmp r4, #4
	blt _0205590C
	mov r0, #2
	str r0, [sp, #0x74]
	mov r1, #0xe
	mov r5, #4
	mov r0, #0xa
	str r1, [sp, #0x6c]
	b _02055948
_0205590C:
	cmp r4, #2
	blt _02055930
	mov r0, #1
	str r0, [sp, #0x74]
	mov r1, #0xd
	mov r5, #2
	mov r0, #9
	str r1, [sp, #0x6c]
	b _02055948
_02055930:
	mov r5, #1
	mov r0, r5
	str r0, [sp, #0x74]
	mov r1, #0xc
	mov r0, #8
	str r1, [sp, #0x6c]
_02055948:
	ldr r2, [sp, #0x5c]
	ldr r1, [sp, #0x58]
	str r9, [sp]
	add r0, r2, r0, lsl r1
	mov r0, r0, lsl #0x10
	mov r3, r0, lsr #0x10
	ldr r0, [sp, #0xb0]
	mov r1, r6
	str r0, [sp, #4]
	ldr r0, [sp, #0xb4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x74]
	str r0, [sp, #0xc]
	mov r0, #1
	str r0, [sp, #0x10]
	str r8, [sp, #0x14]
	str r10, [sp, #0x18]
	ldr r0, [sp, #0x2c]
	str r0, [sp, #0x1c]
	str r7, [sp, #0x20]
	str r11, [sp, #0x24]
	ldr r0, [sp, #0x28]
	ldr r2, [sp, #0x2c]
	bl FontWindowFrame__DrawPiece
	ldr r1, [sp, #0x6c]
	ldr r2, [sp, #0x5c]
	ldr r0, [sp, #0x58]
	str r9, [sp]
	add r0, r2, r1, lsl r0
	mov r0, r0, lsl #0x10
	mov r3, r0, lsr #0x10
	ldr r0, [sp, #0xb0]
	mov r1, r6
	str r0, [sp, #4]
	ldr r0, [sp, #0xb4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x74]
	str r0, [sp, #0xc]
	mov r0, #1
	str r0, [sp, #0x10]
	str r8, [sp, #0x14]
	str r10, [sp, #0x18]
	ldr r0, [sp, #0x2c]
	str r0, [sp, #0x1c]
	str r7, [sp, #0x20]
	str r11, [sp, #0x24]
	ldr r0, [sp, #0x28]
	ldr r2, [sp, #0x40]
	bl FontWindowFrame__DrawPiece
	sub r0, r4, r5
	mov r0, r0, lsl #0x10
	mov r4, r0, asr #0x10
	add r0, r6, r5, lsl #3
	mov r0, r0, lsl #0x10
	mov r6, r0, asr #0x10
	cmp r4, #0
	bgt _020558E8
_02055A2C:
	ldr r0, [sp, #0x50]
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp, #0x3c]
	ldr r0, [sp, #0x4c]
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp, #0x44]
	ldr r0, [sp, #0x3c]
	cmp r0, #0
	addle sp, sp, #0x84
	ldmleia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, [sp, #0x30]
	ldr r1, [sp, #0x5c]
	sub r0, r0, #4
	str r0, [sp, #0x68]
	add r0, r10, #0x10
	str r0, [sp, #0x64]
	ldr r0, [sp, #0x58]
	mov r2, #0x10
	add r0, r1, r2, lsl r0
	str r0, [sp, #0x60]
_02055A84:
	ldr r0, [sp, #0x3c]
	cmp r0, #4
	blt _02055AA4
	mov r0, #4
	str r0, [sp, #0x38]
	mov r0, #2
	str r0, [sp, #0x34]
	b _02055AD0
_02055AA4:
	cmp r0, #2
	blt _02055AC0
	mov r0, #2
	str r0, [sp, #0x38]
	mov r0, #1
	str r0, [sp, #0x34]
	b _02055AD0
_02055AC0:
	mov r0, #1
	str r0, [sp, #0x38]
	mov r0, #0
	str r0, [sp, #0x34]
_02055AD0:
	ldr r0, [sp, #0x68]
	mov r0, r0, lsl #0x10
	mov r5, r0, asr #0x10
	ldr r0, [sp, #0x64]
	cmp r5, #0
	mov r0, r0, lsl #0x10
	mov r4, r0, asr #0x10
	ble _02055B90
	ldr r0, [sp, #0x60]
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [sp, #0x80]
_02055B00:
	cmp r5, #4
	movge r6, #4
	movge r1, #2
	bge _02055B24
	cmp r5, #2
	movge r6, #2
	movge r1, #1
	movlt r6, #1
	movlt r1, #0
_02055B24:
	str r9, [sp]
	ldr r0, [sp, #0xb0]
	ldr r3, [sp, #0x80]
	str r0, [sp, #4]
	ldr r0, [sp, #0xb4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r0, [sp, #0x34]
	mov r1, r4
	str r0, [sp, #0x10]
	str r8, [sp, #0x14]
	str r10, [sp, #0x18]
	ldr r0, [sp, #0x2c]
	str r0, [sp, #0x1c]
	str r7, [sp, #0x20]
	str r11, [sp, #0x24]
	ldr r0, [sp, #0x28]
	ldr r2, [sp, #0x44]
	bl FontWindowFrame__DrawPiece
	sub r0, r5, r6
	mov r0, r0, lsl #0x10
	mov r5, r0, asr #0x10
	add r0, r4, r6, lsl #3
	mov r0, r0, lsl #0x10
	mov r4, r0, asr #0x10
	cmp r5, #0
	bgt _02055B00
_02055B90:
	ldr r1, [sp, #0x3c]
	ldr r0, [sp, #0x38]
	sub r0, r1, r0
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp, #0x3c]
	ldr r1, [sp, #0x44]
	ldr r0, [sp, #0x38]
	add r0, r1, r0, lsl #3
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp, #0x44]
	ldr r0, [sp, #0x3c]
	cmp r0, #0
	bgt _02055A84
	add sp, sp, #0x84
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Draws one sprite of a window. With a scale, its center is the one that moves away from the window's origin.
NONMATCH_FUNC void FontWindowFrame__DrawPiece(BOOL useEngineB, s32 x, s32 y, u16 name, u8 oamPriority, u8 oamOrder, u16 paletteRow, u32 width, u32 height, u16 affineID, s16 originX, s16 originY,
                                s16 scaleX, s16 scaleY)
{
#ifdef NON_MATCHING
    if (affineID != AFFINE_NONE)
    {
        s32 halfWidth  = pieceSizes[width] / 2;
        s32 halfHeight = pieceSizes[height] / 2;

        x = (s16)(originX + FX32_TO_WHOLE(scaleX * (x - originX + halfWidth)) - halfWidth);
        y = (s16)(originY + FX32_TO_WHOLE(scaleY * (y - originY + halfHeight)) - halfHeight);
    }

    u32 shape;
    if (width == height)
        shape = GX_OAM_SHAPE_8x8 & GX_OAM_ATTR01_SHAPE_MASK;
    else if (width > height)
        shape = GX_OAM_SHAPE_16x8 & GX_OAM_ATTR01_SHAPE_MASK;
    else
        shape = GX_OAM_SHAPE_8x16 & GX_OAM_ATTR01_SHAPE_MASK;

    GXOamAttr *oam = OAMSystem__Alloc(useEngineB, oamOrder);
    oam->attr0     = (y & GX_OAM_ATTR01_Y_MASK) | shape;
    oam->attr1     = (x & OAM_X_MASK) | pieceShapeSizes[width][height];

    if (affineID != AFFINE_NONE)
    {
        oam->attr0 |= GX_OAM_EFFECT_AFFINE;
        oam->attr1 |= (u16)(affineID << (GX_OAM_ATTR01_RS_SHIFT - GX_OAM_ATTR01_X_SHIFT));
    }

    oam->attr2 = (name & GX_OAM_ATTR2_NAME_MASK) | (oamPriority << GX_OAM_ATTR2_PRIORITY_SHIFT) | (paletteRow << GX_OAM_ATTR2_CPARAM_SHIFT);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	ldrh r5, [sp, #0x34]
	ldr r4, =0x0000FFFF
	mov r8, r1
	mov r7, r2
	mov r6, r3
	cmp r5, r4
	ldr r5, [sp, #0x2c]
	ldr r4, [sp, #0x30]
	beq _02055C60
	ldr r3, =pieceSizes
	mov r2, r5, lsl #1
	mov r1, r4, lsl #1
	ldrsh ip, [sp, #0x38]
	ldrh r9, [r3, r2]
	ldrsh r2, [sp, #0x3c]
	ldrh lr, [r3, r1]
	ldrsh r3, [sp, #0x40]
	ldrsh r1, [sp, #0x44]
	mov r9, r9, lsl #0xf
	sub r8, r8, ip
	add r8, r8, r9, lsr #16
	mul r8, r3, r8
	add r3, ip, r8, asr #12
	sub r3, r3, r9, lsr #16
	mov r3, r3, lsl #0x10
	mov r8, lr, lsl #0xf
	sub r7, r7, r2
	add r7, r7, r8, lsr #16
	mul r7, r1, r7
	add r1, r2, r7, asr #12
	sub r1, r1, r8, lsr #16
	mov r1, r1, lsl #0x10
	mov r8, r3, asr #0x10
	mov r7, r1, asr #0x10
_02055C60:
	cmp r5, r4
	moveq r9, #0
	beq _02055C74
	movhi r9, #0x4000
	movls r9, #0x8000
_02055C74:
	ldrb r1, [sp, #0x24]
	bl OAMSystem__Alloc
	ldr r2, =0x000001FF
	ldr r3, =pieceShapeSizes
	and r1, r7, #0xff
	orr r1, r1, r9
	mov r4, r4, lsl #1
	add r3, r3, r5, lsl #3
	ldrh r4, [r4, r3]
	and r5, r8, r2
	ldrh r3, [sp, #0x34]
	add r2, r2, #0xfe00
	strh r1, [r0]
	orr r1, r5, r4
	strh r1, [r0, #2]
	cmp r3, r2
	beq _02055CD4
	ldrh r2, [r0, #0]
	mov r1, r3, lsl #0x19
	orr r2, r2, #0x100
	strh r2, [r0]
	ldrh r2, [r0, #2]
	orr r1, r2, r1, lsr #16
	strh r1, [r0, #2]
_02055CD4:
	ldr r1, =0x000003FF
	ldrb r2, [sp, #0x20]
	and r1, r6, r1
	ldrh r3, [sp, #0x28]
	orr r1, r1, r2, lsl #10
	orr r1, r1, r3, lsl #12
	strh r1, [r0, #4]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Makes the mappings of the part of the window that is on the screen, and the ones that clear it
NONMATCH_FUNC void FontWindowFrame__InitMappings(FontWindowFrame *work, u16 fillTile)
{
#ifdef NON_MATCHING
    // Unused: what it gives isn't read
    s32 mode;
    u16 screenBaseA;
    u16 screenBaseBlock;
    GetVRAMTileConfig(work->useEngineB, work->bg.bgID, &mode, &screenBaseA, &screenBaseBlock);

    s16 startX = work->startX;
    s16 startY = work->startY;
    s16 sizeX  = work->sizeX;
    s16 sizeY  = work->sizeY;

    if (startX < 0)
    {
        sizeX += startX;
        startX = 0;
    }

    if (startY < 0)
    {
        sizeY += startY;
        startY = 0;
    }

    if (startX + sizeX > SCREEN_TILES_X)
        sizeX = SCREEN_TILES_X - startX;

    if (startY + sizeY > SCREEN_TILES_Y)
        sizeY = SCREEN_TILES_Y - startY;

    s32 count         = sizeX * sizeY;
    work->bg.mappings = HeapAllocHead(HEAP_USER, 2 * count * sizeof(u16));

    for (s32 y = startY; y < startY + sizeY; y++)
    {
        s32 row = GetSourceTile(y - work->startY, work->sizeY);

        for (s32 x = startX; x < startX + sizeX; x++)
        {
            s32 column = GetSourceTile(x - work->startX, work->sizeX);

            work->bg.mappings[(y - startY) * sizeX + (x - startX)] =
                (work->bg.startTile + row * FRAME_SOURCE_TILES + column) | (work->bg.paletteRow << GX_SCRFMT_TEXT_COLORPLTT_SHIFT);
        }
    }

    MI_CpuFill16(work->bg.mappings + count, fillTile | (work->bg.paletteRow << GX_SCRFMT_TEXT_COLORPLTT_SHIFT), count * sizeof(u16));

    work->bg.mapX      = startX;
    work->bg.mapY      = startY;
    work->bg.mapWidth  = sizeX;
    work->bg.mapHeight = sizeY;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x28
	add r2, sp, #0x20
	str r2, [sp]
	mov r5, r0
	ldrh r4, [r5, #0x1c]
	add r2, sp, #0x24
	add r3, sp, #0x22
	str r1, [sp, #4]
	ldr r0, [r5, #0x18]
	and r1, r4, #0xff
	bl GetVRAMTileConfig
	ldrsh r0, [r5, #6]
	ldrsh r4, [r5, #4]
	str r0, [sp, #0xc]
	ldrsh r0, [r5, #8]
	cmp r4, #0
	str r0, [sp, #0x14]
	ldrsh r0, [r5, #0xa]
	str r0, [sp, #0x1c]
	bge _02055D74
	ldr r0, [sp, #0x14]
	add r0, r0, r4
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp, #0x14]
	mov r4, #0
_02055D74:
	ldr r0, [sp, #0xc]
	cmp r0, #0
	bge _02055D9C
	ldr r1, [sp, #0x1c]
	add r0, r1, r0
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp, #0x1c]
	mov r0, #0
	str r0, [sp, #0xc]
_02055D9C:
	ldr r0, [sp, #0x14]
	add r0, r4, r0
	cmp r0, #0x20
	ble _02055DBC
	rsb r0, r4, #0x20
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp, #0x14]
_02055DBC:
	ldr r1, [sp, #0xc]
	ldr r0, [sp, #0x1c]
	add r0, r1, r0
	cmp r0, #0x18
	ble _02055DE4
	mov r0, r1
	rsb r0, r0, #0x18
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp, #0x1c]
_02055DE4:
	ldr r1, [sp, #0x14]
	ldr r0, [sp, #0x1c]
	mul r0, r1, r0
	str r0, [sp, #8]
	mov r0, r0, lsl #2
	bl _AllocHeadHEAP_USER
	ldr r1, [sp, #0x1c]
	ldr r2, [sp, #0xc]
	str r0, [r5, #0x2c]
	add r1, r2, r1
	str r1, [sp, #0x10]
	mov r1, r2
	ldr r0, [sp, #0x10]
	str r1, [sp, #0x18]
	cmp r1, r0
	bge _02055F2C
	ldr r0, [sp, #0x14]
	add r9, r4, r0
_02055E2C:
	ldrsh r1, [r5, #6]
	ldr r0, [sp, #0x18]
	subs r2, r0, r1
	moveq r2, #0
	beq _02055E70
	ldrh r1, [r5, #0xa]
	sub r0, r1, #1
	cmp r2, r0
	moveq r2, #4
	beq _02055E70
	cmp r2, #1
	moveq r2, #1
	beq _02055E70
	sub r0, r1, #2
	cmp r2, r0
	moveq r2, #3
	movne r2, #2
_02055E70:
	mov r8, r4
	cmp r4, r9
	bge _02055F14
	ldr r1, [sp, #0x18]
	ldr r0, [sp, #0xc]
	add r10, r2, r2, lsl #2
	sub r1, r1, r0
	ldr r0, [sp, #0x14]
	mov r11, #1
	mul r7, r0, r1
	mov lr, #4
	mov r6, #0
_02055EA0:
	ldrsh r0, [r5, #4]
	subs r2, r8, r0
	moveq r0, r6
	beq _02055EE0
	ldrh r1, [r5, #8]
	sub r0, r1, #1
	cmp r2, r0
	moveq r0, lr
	beq _02055EE0
	cmp r2, #1
	moveq r0, r11
	beq _02055EE0
	sub r0, r1, #2
	cmp r2, r0
	moveq r0, #3
	movne r0, #2
_02055EE0:
	add r2, r0, r10
	ldrh ip, [r5, #0x1e]
	ldrh r3, [r5, #0x20]
	ldr r1, [r5, #0x2c]
	sub r0, r8, r4
	add r2, r3, r2
	orr r2, r2, ip, lsl #12
	mov r3, r0, lsl #1
	add r0, r1, r7, lsl #1
	strh r2, [r3, r0]
	add r8, r8, #1
	cmp r8, r9
	blt _02055EA0
_02055F14:
	ldr r0, [sp, #0x18]
	add r1, r0, #1
	ldr r0, [sp, #0x10]
	str r1, [sp, #0x18]
	cmp r1, r0
	blt _02055E2C
_02055F2C:
	ldr r0, [sp, #8]
	ldrh r1, [r5, #0x1e]
	mov r2, r0, lsl #1
	ldr r0, [sp, #4]
	ldr r3, [r5, #0x2c]
	orr r0, r0, r1, lsl #12
	ldr r1, [sp, #8]
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	add r1, r3, r1, lsl #1
	bl MIi_CpuClear16
	ldr r0, [sp, #0xc]
	strh r4, [r5, #0x24]
	strh r0, [r5, #0x26]
	ldr r0, [sp, #0x14]
	strh r0, [r5, #0x28]
	ldr r0, [sp, #0x1c]
	strh r0, [r5, #0x2a]
	add sp, sp, #0x28
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Makes the pieces of the sprites from the tiles of the background
NONMATCH_FUNC void FontWindowFrame__InitSpritePixels(u8 *pixels, void *background)
{
#ifdef NON_MATCHING
    s32 x;

    void *source = HeapAllocTail(HEAP_USER, MI_GetUncompressedSize(GetBackgroundPixels(background)));
    RenderCore_CPUCopyCompressed(GetBackgroundPixels(background), source);

    // the corners
    TilePixels__Copy(source, FRAME_SOURCE_TILES, 0, 0, 16, 16, PIECE_PIXELS(pixels, PIECE_CORNERS), 2, 0, 0, 0);
    TilePixels__Copy(source, FRAME_SOURCE_TILES, FRAME_END_PIXELS, 0, 16, 16, PIECE_PIXELS(pixels, PIECE_CORNERS + PIECE_TILES_16x16), 2, 0, 0, 0);
    TilePixels__Copy(source, FRAME_SOURCE_TILES, 0, FRAME_END_PIXELS, 16, 16, PIECE_PIXELS(pixels, PIECE_CORNERS + 2 * PIECE_TILES_16x16), 2, 0, 0, 0);
    TilePixels__Copy(source, FRAME_SOURCE_TILES, FRAME_END_PIXELS, FRAME_END_PIXELS, 16, 16, PIECE_PIXELS(pixels, PIECE_CORNERS + 3 * PIECE_TILES_16x16), 2, 0, 0, 0);

    // the left side: one row of tiles, copied down
    u8 *piece = PIECE_PIXELS(pixels, PIECE_LEFT);
    TilePixels__Copy(source, FRAME_SOURCE_TILES, 0, FRAME_MIDDLE_PIXELS, 16, 8, piece, 2, 0, 0, 0);
    MI_CpuCopyFast(piece, piece + 2 * TILE_SIZE, 2 * TILE_SIZE);
    MI_CpuCopyFast(piece, piece + 4 * TILE_SIZE, 4 * TILE_SIZE);

    // the right side
    piece = PIECE_PIXELS(pixels, PIECE_RIGHT);
    TilePixels__Copy(source, FRAME_SOURCE_TILES, FRAME_END_PIXELS, FRAME_MIDDLE_PIXELS, 16, 8, piece, 2, 0, 0, 0);
    MI_CpuCopyFast(piece, piece + 2 * TILE_SIZE, 2 * TILE_SIZE);
    MI_CpuCopyFast(piece, piece + 4 * TILE_SIZE, 4 * TILE_SIZE);

    // the top, one, two and four tiles wide
    MI_CpuClearFast(PIECE_PIXELS(pixels, PIECE_TOP_8), PIECE_TILES_16x16 * TILE_SIZE);
    TilePixels__Copy(source, FRAME_SOURCE_TILES, FRAME_MIDDLE_PIXELS, 0, 8, 16, PIECE_PIXELS(pixels, PIECE_TOP_8), 2, 0, 0, 0);
    for (x = 0; x < 16; x += TILE_PIXELS)
    {
        TilePixels__Copy(source, FRAME_SOURCE_TILES, FRAME_MIDDLE_PIXELS, 0, 8, 16, PIECE_PIXELS(pixels, PIECE_TOP_16), 2, x, 0, 0);
    }
    for (x = 0; x < 32; x += TILE_PIXELS)
    {
        TilePixels__Copy(source, FRAME_SOURCE_TILES, FRAME_MIDDLE_PIXELS, 0, 8, 16, PIECE_PIXELS(pixels, PIECE_TOP_32), 4, x, 0, 0);
    }

    // the bottom, the same
    MI_CpuClearFast(PIECE_PIXELS(pixels, PIECE_BOTTOM_8), PIECE_TILES_16x16 * TILE_SIZE);
    TilePixels__Copy(source, FRAME_SOURCE_TILES, FRAME_MIDDLE_PIXELS, FRAME_END_PIXELS, 8, 16, PIECE_PIXELS(pixels, PIECE_BOTTOM_8), 2, 0, 0, 0);
    for (x = 0; x < 16; x += TILE_PIXELS)
    {
        TilePixels__Copy(source, FRAME_SOURCE_TILES, FRAME_MIDDLE_PIXELS, FRAME_END_PIXELS, 8, 16, PIECE_PIXELS(pixels, PIECE_BOTTOM_16), 2, x, 0, 0);
    }
    for (x = 0; x < 32; x += TILE_PIXELS)
    {
        TilePixels__Copy(source, FRAME_SOURCE_TILES, FRAME_MIDDLE_PIXELS, FRAME_END_PIXELS, 8, 16, PIECE_PIXELS(pixels, PIECE_BOTTOM_32), 4, x, 0, 0);
    }

    // the middle: one tile, copied sixteen times
    piece = PIECE_PIXELS(pixels, PIECE_MIDDLE);
    TilePixels__Copy(source, FRAME_SOURCE_TILES, FRAME_MIDDLE_PIXELS, FRAME_MIDDLE_PIXELS, 8, 8, piece, 1, 0, 0, 0);
    MI_CpuCopyFast(piece, piece + 1 * TILE_SIZE, 1 * TILE_SIZE);
    MI_CpuCopyFast(piece, piece + 2 * TILE_SIZE, 2 * TILE_SIZE);
    MI_CpuCopyFast(piece, piece + 4 * TILE_SIZE, 4 * TILE_SIZE);
    MI_CpuCopyFast(piece, piece + 8 * TILE_SIZE, 8 * TILE_SIZE);

    HeapFree(HEAP_USER, source);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x1c
	mov r6, r1
	mov r5, r0
	mov r0, r6
	bl GetBackgroundPixels
	ldr r0, [r0, #0]
	mov r0, r0, lsr #8
	bl _AllocTailHEAP_USER
	mov r4, r0
	mov r0, r6
	bl GetBackgroundPixels
	mov r1, r4
	bl RenderCore_CPUCopyCompressed
	mov r0, #0x10
	str r0, [sp]
	stmib sp, {r0, r5}
	mov r0, #2
	str r0, [sp, #0xc]
	mov r2, #0
	str r2, [sp, #0x10]
	str r2, [sp, #0x14]
	mov r0, r4
	mov r1, #5
	mov r3, r2
	str r2, [sp, #0x18]
	bl TilePixels__Copy
	mov r0, #0x10
	str r0, [sp]
	str r0, [sp, #4]
	add r0, r5, #0x80
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r3, #0
	str r3, [sp, #0x10]
	str r3, [sp, #0x14]
	mov r0, r4
	mov r1, #5
	mov r2, #0x18
	str r3, [sp, #0x18]
	bl TilePixels__Copy
	mov r0, #0x10
	str r0, [sp]
	str r0, [sp, #4]
	add r0, r5, #0x100
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r2, #0
	str r2, [sp, #0x10]
	str r2, [sp, #0x14]
	mov r0, r4
	mov r1, #5
	mov r3, #0x18
	str r2, [sp, #0x18]
	bl TilePixels__Copy
	mov r0, #0x10
	str r0, [sp]
	str r0, [sp, #4]
	add r0, r5, #0x180
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r0, #0
	str r0, [sp, #0x10]
	str r0, [sp, #0x14]
	mov r2, #0x18
	str r0, [sp, #0x18]
	mov r0, r4
	mov r1, #5
	mov r3, r2
	bl TilePixels__Copy
	mov r3, #0x10
	str r3, [sp]
	mov r0, #8
	str r0, [sp, #4]
	add r0, r5, #0x200
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r2, #0
	str r2, [sp, #0x10]
	str r2, [sp, #0x14]
	mov r0, r4
	mov r1, #5
	str r2, [sp, #0x18]
	bl TilePixels__Copy
	add r0, r5, #0x200
	add r1, r5, #0x240
	mov r2, #0x40
	bl MIi_CpuCopyFast
	add r0, r5, #0x200
	add r1, r5, #0x280
	mov r2, #0x80
	bl MIi_CpuCopyFast
	mov r3, #0x10
	str r3, [sp]
	mov r0, #8
	str r0, [sp, #4]
	add r0, r5, #0x300
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r0, #0
	str r0, [sp, #0x10]
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r4
	mov r1, #5
	mov r2, #0x18
	bl TilePixels__Copy
	add r0, r5, #0x300
	add r1, r5, #0x340
	mov r2, #0x40
	bl MIi_CpuCopyFast
	add r0, r5, #0x300
	add r1, r5, #0x380
	mov r2, #0x80
	bl MIi_CpuCopyFast
	mov r0, #0
	add r1, r5, #0x400
	mov r2, #0x80
	bl MIi_CpuClearFast
	mov r0, #8
	str r0, [sp]
	mov r2, #0x10
	str r2, [sp, #4]
	add r0, r5, #0x400
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r3, #0
	str r3, [sp, #0x10]
	str r3, [sp, #0x14]
	str r3, [sp, #0x18]
	mov r0, r4
	mov r1, #5
	bl TilePixels__Copy
	mov r0, #8
	str r0, [sp]
	mov r2, #0x10
	str r2, [sp, #4]
	add r0, r5, #0x480
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r3, #0
	str r3, [sp, #0x10]
	str r3, [sp, #0x14]
	mov r0, r4
	mov r1, #5
	str r3, [sp, #0x18]
	bl TilePixels__Copy
	mov r1, #8
	str r1, [sp]
	mov r2, #0x10
	str r2, [sp, #4]
	add r0, r5, #0x480
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	str r1, [sp, #0x10]
	mov r3, #0
	str r3, [sp, #0x14]
	mov r0, r4
	mov r1, #5
	str r3, [sp, #0x18]
	bl TilePixels__Copy
	mov r0, #8
	str r0, [sp]
	mov r2, #0x10
	str r2, [sp, #4]
	add r0, r5, #0x500
	str r0, [sp, #8]
	mov r0, #4
	str r0, [sp, #0xc]
	mov r3, #0
	str r3, [sp, #0x10]
	str r3, [sp, #0x14]
	mov r0, r4
	mov r1, #5
	str r3, [sp, #0x18]
	bl TilePixels__Copy
	mov r1, #8
	str r1, [sp]
	mov r2, #0x10
	str r2, [sp, #4]
	add r0, r5, #0x500
	str r0, [sp, #8]
	mov r0, #4
	str r0, [sp, #0xc]
	str r1, [sp, #0x10]
	mov r3, #0
	str r3, [sp, #0x14]
	str r3, [sp, #0x18]
	mov r0, r4
	mov r1, #5
	bl TilePixels__Copy
	mov r0, #8
	str r0, [sp]
	mov r2, #0x10
	str r2, [sp, #4]
	add r0, r5, #0x500
	str r0, [sp, #8]
	mov r0, #4
	str r0, [sp, #0xc]
	str r2, [sp, #0x10]
	mov r3, #0
	str r3, [sp, #0x14]
	str r3, [sp, #0x18]
	mov r0, r4
	mov r1, #5
	bl TilePixels__Copy
	mov r0, #8
	str r0, [sp]
	mov r2, #0x10
	str r2, [sp, #4]
	add r0, r5, #0x500
	str r0, [sp, #8]
	mov r0, #4
	str r0, [sp, #0xc]
	mov r0, #0x18
	str r0, [sp, #0x10]
	mov r3, #0
	str r3, [sp, #0x14]
	mov r0, r4
	mov r1, #5
	str r3, [sp, #0x18]
	bl TilePixels__Copy
	add r1, r5, #0x600
	mov r0, #0
	mov r2, #0x80
	bl MIi_CpuClearFast
	mov r0, #8
	str r0, [sp]
	mov r2, #0x10
	str r2, [sp, #4]
	add r0, r5, #0x600
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r3, #0
	str r3, [sp, #0x10]
	str r3, [sp, #0x14]
	mov r0, r4
	mov r1, #5
	str r3, [sp, #0x18]
	mov r3, #0x18
	bl TilePixels__Copy
	mov r0, #8
	str r0, [sp]
	mov r2, #0x10
	str r2, [sp, #4]
	add r0, r5, #0x680
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r0, #0
	str r0, [sp, #0x10]
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r4
	mov r1, #5
	mov r3, #0x18
	bl TilePixels__Copy
	mov r1, #8
	str r1, [sp]
	mov r2, #0x10
	str r2, [sp, #4]
	add r0, r5, #0x680
	str r0, [sp, #8]
	mov r0, #2
	str r0, [sp, #0xc]
	str r1, [sp, #0x10]
	mov r0, #0
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r4
	mov r1, #5
	mov r3, #0x18
	bl TilePixels__Copy
	mov r0, #8
	str r0, [sp]
	mov r2, #0x10
	str r2, [sp, #4]
	add r0, r5, #0x700
	str r0, [sp, #8]
	mov r0, #4
	str r0, [sp, #0xc]
	mov r0, #0
	str r0, [sp, #0x10]
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r4
	mov r1, #5
	mov r3, #0x18
	bl TilePixels__Copy
	mov r1, #8
	str r1, [sp]
	mov r2, #0x10
	str r2, [sp, #4]
	add r0, r5, #0x700
	str r0, [sp, #8]
	mov r0, #4
	str r0, [sp, #0xc]
	str r1, [sp, #0x10]
	mov ip, #0
	str ip, [sp, #0x14]
	mov r0, r4
	mov r1, #5
	mov r3, #0x18
	str ip, [sp, #0x18]
	bl TilePixels__Copy
	mov r0, #8
	str r0, [sp]
	mov r2, #0x10
	str r2, [sp, #4]
	add r0, r5, #0x700
	str r0, [sp, #8]
	mov r0, #4
	str r0, [sp, #0xc]
	str r2, [sp, #0x10]
	mov ip, #0
	str ip, [sp, #0x14]
	mov r0, r4
	mov r1, #5
	mov r3, #0x18
	str ip, [sp, #0x18]
	bl TilePixels__Copy
	mov r0, #8
	str r0, [sp]
	mov r2, #0x10
	str r2, [sp, #4]
	add r0, r5, #0x700
	str r0, [sp, #8]
	mov r0, #4
	str r0, [sp, #0xc]
	mov r3, #0x18
	str r3, [sp, #0x10]
	mov r1, #0
	str r1, [sp, #0x14]
	str r1, [sp, #0x18]
	mov r0, r4
	mov r1, #5
	bl TilePixels__Copy
	mov r0, #8
	mov r2, #0x10
	add r5, r5, #0x800
	str r0, [sp]
	stmib sp, {r0, r5}
	mov r0, #1
	str r0, [sp, #0xc]
	mov r0, #0
	str r0, [sp, #0x10]
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r4
	mov r1, #5
	mov r3, r2
	bl TilePixels__Copy
	mov r0, r5
	add r1, r5, #0x20
	mov r2, #0x20
	bl MIi_CpuCopyFast
	mov r0, r5
	add r1, r5, #0x40
	mov r2, #0x40
	bl MIi_CpuCopyFast
	mov r0, r5
	add r1, r5, #0x80
	mov r2, #0x80
	bl MIi_CpuCopyFast
	mov r0, r5
	add r1, r5, #0x100
	mov r2, #0x100
	bl MIi_CpuCopyFast
	mov r0, r4
	bl _FreeHEAP_USER
	add sp, sp, #0x1c
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}
