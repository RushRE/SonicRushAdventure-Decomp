#include <game/graphics/spritePicture.h>
#include <game/graphics/tilePixels.h>
#include <game/graphics/oamSystem.h>
#include <game/graphics/vramSystem.h>
#include <game/math/mtMath.h>
#include <game/system/allocator.h>

// --------------------
// CONSTANTS
// --------------------

#define TILE_PIXELS         8
#define TILE_SIZE_16        0x20 // bytes of a tile of 16 colors; one of 256 is twice that
#define PALETTE_SIZE_16     0x20 // bytes of a palette of 16 colors
#define PALETTE_SIZE_256    0x200
#define OAM_NAME_UNIT_SHIFT 5 // a sprite's tile number counts 32 bytes with the smallest step

#define PIECE_TILES     4 // the sprites of a picture, on each side
#define PIECE_PIXELS    (PIECE_TILES * TILE_PIXELS)
#define PIECE_SIZE_16   (PIECE_TILES * PIECE_TILES * TILE_SIZE_16)
#define SPRITE_SIDES    4 // the sides of a sprite: 1, 2, 4 or 8 tiles
#define HALF_TILE       (TILE_PIXELS / 2)
#define NO_SHAPE        0xFFFF // the hardware has no sprite of that size

#define SCALE_MARGIN        FLOAT_TO_FX32(0.03125) // the sprites are drawn a little larger, so that no line is left between them
#define SCALE_MARGIN_TURNED FLOAT_TO_FX32(0.03515625)

#define AFFINE_FRACTION_SHIFT 4 // the hardware's matrix has 8 bits of fraction, the game's 12

// the second half of a sprite's attributes
#define OAM_ATTR1_X_MASK       (GX_OAM_ATTR01_X_MASK >> GX_OAM_ATTR01_X_SHIFT)
#define OAM_ATTR1_AFFINE_SHIFT (GX_OAM_ATTR01_RS_SHIFT - GX_OAM_ATTR01_X_SHIFT)
#define OAM_ATTR1_AFFINE_MASK  (GX_OAM_ATTR01_RS_MASK >> GX_OAM_ATTR01_X_SHIFT)
#define OAM_ATTR1_FLIP_X       (GX_OAM_ATTR01_HF_MASK >> GX_OAM_ATTR01_X_SHIFT)
#define OAM_ATTR1_FLIP_Y       (GX_OAM_ATTR01_VF_MASK >> GX_OAM_ATTR01_X_SHIFT)
#define OAM_ATTR1_SIZE_SHIFT   (GX_OAM_ATTR01_SIZE_SHIFT - GX_OAM_ATTR01_X_SHIFT)
#define OAM_ATTR1_SIZE_MASK    (GX_OAM_ATTR01_SIZE_MASK >> GX_OAM_ATTR01_X_SHIFT)

// --------------------
// VARIABLES
// --------------------

// the shape of a sprite, by its width and its height (GXOamShape)
const u16 PictureSprite__shapes[SPRITE_SIDES][SPRITE_SIDES] = {
    { 0, 2, 2, NO_SHAPE },
    { 1, 0, 2, NO_SHAPE },
    { 1, 1, 0, 2 },
    { NO_SHAPE, NO_SHAPE, 1, 0 },
};

// and its size inside the shape
const u16 PictureSprite__sizes[SPRITE_SIDES][SPRITE_SIDES] = {
    { 0, 0, 1, NO_SHAPE },
    { 0, 1, 2, NO_SHAPE },
    { 1, 2, 2, 3 },
    { NO_SHAPE, NO_SHAPE, 3, 3 },
};

// --------------------
// INLINE FUNCTIONS
// --------------------

// The index in the tables above of a side in tiles; any other side is taken as one tile.
RUSH_INLINE u16 PictureSprite__GetSideIndex(u16 tiles)
{
    switch (tiles)
    {
        case 1:
            return 0;

        case 2:
            return 1;

        case 4:
            return 2;

        case 8:
            return 3;
    }

    return 0;
}

// The tile number of a sprite's pixels in the video memory.
RUSH_INLINE u16 PictureSprite__GetName(PictureSprite *work)
{
    u32 vramPixels = (u32)work->vramPixels;

    if (!work->useEngineB)
        return PictureSprite__GetNameCount(GRAPHICS_ENGINE_A, (vramPixels - (u32)VRAM_OBJ) >> OAM_NAME_UNIT_SHIFT);
    else
        return PictureSprite__GetNameCount(GRAPHICS_ENGINE_B, (vramPixels - (u32)VRAM_DB_OBJ) >> OAM_NAME_UNIT_SHIFT);
}

// --------------------
// FUNCTIONS
// --------------------

// Leaves a sprite with nothing in it, at its own size.
NONMATCH_FUNC void PictureSprite__Init(PictureSprite *work)
{
#ifdef NON_MATCHING
    MI_CpuClear32(work, sizeof(*work));

    work->scaleX = FLOAT_TO_FX32(1.0);
    work->scaleY = FLOAT_TO_FX32(1.0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, r4
	mov r0, #0
	mov r2, #0x40
	bl MIi_CpuClear32
	mov r0, #0x1000
	strh r0, [r4, #0xc]
	strh r0, [r4, #0xe]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Prepares a sprite of 1, 2, 4 or 8 tiles on each side. With no vramPixels, takes the video memory it needs.
NONMATCH_FUNC void PictureSprite__Setup(PictureSprite *work, SpritePictureFlags flags, BOOL useEngineB, BOOL use256Colors, void *pixels, u16 width, u16 height, void *vramPixels, void *palette,
                          u16 colorCount, size_t vramPalette)
{
#ifdef NON_MATCHING
    PictureSprite__Release(work);

    work->flags = flags;
    work->state = 0;
    if (use256Colors)
        work->state |= SPRITEPICTURE_STATE_256_COLORS;

    work->useEngineB = useEngineB;
    work->pixels     = pixels;
    work->width      = width;
    work->height     = height;
    work->pixelMode  = PIXEL_MODE_SPRITE;

    if (vramPixels == NULL)
    {
        u16 tileCount = width * height;
        if (use256Colors)
            tileCount *= 2;

        vramPixels = VRAMSystem__AllocSpriteVram(useEngineB, PictureSprite__GetNameCount(useEngineB, tileCount));
    }

    work->vramPixels = vramPixels;
    work->palette    = palette;

    // a palette that isn't in the ordinary memory is a place in the extended ones
    if (use256Colors && vramPalette < HW_OBJ_PLTT)
    {
        if (!useEngineB)
            work->paletteMode = PALETTE_MODE_OBJ;
        else
            work->paletteMode = PALETTE_MODE_SUB_OBJ;
    }
    else
    {
        work->paletteMode = PALETTE_MODE_SPRITE;
    }

    work->vramPalette = vramPalette;
    work->paletteRow  = 0;
    work->firstColor  = 0;
    work->colorCount  = colorCount;
    work->oamPriority = 0;
    work->oamOrder    = 0;
    work->oamMode     = GX_OAM_MODE_NORMAL;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r6, r0
	mov r7, r1
	mov r5, r2
	mov r4, r3
	bl PictureSprite__Release
	strh r7, [r6]
	mov r0, #0
	strh r0, [r6, #2]
	cmp r4, #0
	ldrneh r0, [r6, #2]
	ldrh r3, [sp, #0x1c]
	ldrh r2, [sp, #0x20]
	orrne r0, r0, #4
	strneh r0, [r6, #2]
	ldr r0, [sp, #0x18]
	str r5, [r6, #0x14]
	str r0, [r6, #0x1c]
	ldr r0, [sp, #0x24]
	strh r3, [r6, #0x18]
	mov r1, #0
	strh r2, [r6, #0x1a]
	str r1, [r6, #0x20]
	cmp r0, #0
	bne _02056D18
	mul r0, r3, r2
	mov r0, r0, lsl #0x10
	mov r1, r0, lsr #0x10
	cmp r4, #0
	movne r0, r1, lsl #0x11
	movne r1, r0, lsr #0x10
	mov r0, r5
	bl PictureSprite__GetNameCount
	mov r1, r0
	mov r0, r5
	bl VRAMSystem__AllocSpriteVram
	str r0, [sp, #0x24]
_02056D18:
	ldr r1, [sp, #0x24]
	ldr r0, [sp, #0x28]
	str r1, [r6, #0x24]
	str r0, [r6, #0x28]
	cmp r4, #0
	beq _02056D58
	ldr r1, [sp, #0x30]
	ldr r0, =0x05000200
	cmp r1, r0
	bhs _02056D58
	cmp r5, #0
	moveq r0, #2
	streq r0, [r6, #0x2c]
	movne r0, #4
	strne r0, [r6, #0x2c]
	b _02056D60
_02056D58:
	mov r0, #0
	str r0, [r6, #0x2c]
_02056D60:
	ldr r1, [sp, #0x30]
	ldrh r0, [sp, #0x2c]
	str r1, [r6, #0x30]
	mov r1, #0
	strh r1, [r6, #0x34]
	strh r1, [r6, #0x36]
	strh r0, [r6, #0x38]
	strb r1, [r6, #0x3a]
	strb r1, [r6, #0x3b]
	str r1, [r6, #0x3c]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Frees what the sprite owns and leaves it with nothing in it.
NONMATCH_FUNC void PictureSprite__Release(PictureSprite *work)
{
#ifdef NON_MATCHING
    if ((work->flags & SPRITEPICTURE_FLAG_OWN_PIXELS) != 0 && work->pixels != NULL)
    {
        HeapFree(HEAP_USER, work->pixels);
        work->pixels = NULL;
    }

    if ((work->flags & SPRITEPICTURE_FLAG_OWN_VRAM) != 0 && work->vramPixels != NULL)
    {
        VRAMSystem__FreeSpriteVram(work->useEngineB, work->vramPixels);
        work->vramPixels = NULL;
    }

    if ((work->flags & SPRITEPICTURE_FLAG_OWN_PALETTE) != 0 && work->palette != NULL)
    {
        HeapFree(HEAP_USER, work->palette);
        work->palette = NULL;
    }

    PictureSprite__Init(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldrh r0, [r4, #0]
	tst r0, #0x40
	ldrne r0, [r4, #0x1c]
	cmpne r0, #0
	beq _02056DB8
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0x1c]
_02056DB8:
	ldrh r0, [r4, #0]
	tst r0, #0x80
	ldrne r1, [r4, #0x24]
	cmpne r1, #0
	beq _02056DDC
	ldr r0, [r4, #0x14]
	bl VRAMSystem__FreeSpriteVram
	mov r0, #0
	str r0, [r4, #0x24]
_02056DDC:
	ldrh r0, [r4, #0]
	tst r0, #0x100
	ldrne r0, [r4, #0x28]
	cmpne r0, #0
	beq _02056DFC
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0x28]
_02056DFC:
	mov r0, r4
	bl PictureSprite__Init
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Takes to the video memory the pixels and the palette that aren't there yet.
NONMATCH_FUNC void PictureSprite__LoadGraphics(PictureSprite *work)
{
#ifdef NON_MATCHING
    if ((work->state & SPRITEPICTURE_STATE_PIXELS_LOADED) == 0)
    {
        if ((work->flags & SPRITEPICTURE_FLAG_NO_PIXELS) == 0 && work->pixels != NULL)
        {
            u32 size = work->width * work->height * TILE_SIZE_16;
            if ((work->state & SPRITEPICTURE_STATE_256_COLORS) != 0)
                size *= 2;

            if ((work->flags & SPRITEPICTURE_FLAG_LOAD_PIXELS_NOW) != 0)
            {
                DC_StoreRange(work->pixels, size);
                LoadUncompressedPixels(work->pixels, size, work->pixelMode, work->vramPixels);
            }
            else if ((work->flags & SPRITEPICTURE_FLAG_COPY_PIXELS) != 0)
            {
                MI_CpuCopyFast(work->pixels, work->vramPixels, size);
            }
            else
            {
                DC_StoreRange(work->pixels, size);
                QueueUncompressedPixels(work->pixels, size, work->pixelMode, work->vramPixels);
            }
        }

        work->state |= SPRITEPICTURE_STATE_PIXELS_LOADED;
    }

    if ((work->state & SPRITEPICTURE_STATE_PALETTE_LOADED) == 0)
    {
        if ((work->flags & SPRITEPICTURE_FLAG_NO_PALETTE) == 0 && work->palette != NULL)
        {
            size_t vramPalette = work->vramPalette + work->firstColor * sizeof(GXRgb);
            if ((work->state & SPRITEPICTURE_STATE_256_COLORS) != 0)
                vramPalette += work->paletteRow * PALETTE_SIZE_256;
            else
                vramPalette += work->paletteRow * PALETTE_SIZE_16;

            if ((work->flags & SPRITEPICTURE_FLAG_LOAD_PALETTE_NOW) != 0)
            {
                DC_StoreRange(work->palette, work->colorCount * sizeof(GXRgb));
                LoadUncompressedPalette(work->palette, work->colorCount, work->paletteMode, vramPalette);
            }
            else if ((work->flags & SPRITEPICTURE_FLAG_COPY_PALETTE) != 0)
            {
                //? the CPU can write the ordinary palettes, not the extended ones, and this copies only to the extended
                if (work->paletteMode != PALETTE_MODE_SPRITE)
                    MI_CpuCopy16(work->palette, (void *)vramPalette, work->colorCount * sizeof(GXRgb));
            }
            else
            {
                DC_StoreRange(work->palette, work->colorCount * sizeof(GXRgb));
                QueueUncompressedPalette(work->palette, work->colorCount, work->paletteMode, vramPalette);
            }
        }

        work->state |= SPRITEPICTURE_STATE_PALETTE_LOADED;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldrh r3, [r4, #2]
	tst r3, #1
	bne _02056EB4
	ldrh ip, [r4]
	tst ip, #1
	bne _02056EA8
	ldr r0, [r4, #0x1c]
	cmp r0, #0
	beq _02056EA8
	ldrh r2, [r4, #0x18]
	ldrh r1, [r4, #0x1a]
	tst r3, #4
	mul r1, r2, r1
	mov r5, r1, lsl #5
	movne r5, r5, lsl #1
	tst ip, #4
	beq _02056E74
	mov r1, r5
	bl DC_StoreRange
	ldr r0, [r4, #0x1c]
	ldr r2, [r4, #0x20]
	ldr r3, [r4, #0x24]
	mov r1, r5
	bl LoadUncompressedPixels
	b _02056EA8
_02056E74:
	tst ip, #0x10
	beq _02056E8C
	ldr r1, [r4, #0x24]
	mov r2, r5
	bl MIi_CpuCopyFast
	b _02056EA8
_02056E8C:
	mov r1, r5
	bl DC_StoreRange
	ldr r0, [r4, #0x1c]
	ldr r2, [r4, #0x20]
	ldr r3, [r4, #0x24]
	mov r1, r5
	bl QueueUncompressedPixels
_02056EA8:
	ldrh r0, [r4, #2]
	orr r0, r0, #1
	strh r0, [r4, #2]
_02056EB4:
	ldrh r3, [r4, #2]
	tst r3, #2
	ldmneia sp!, {r3, r4, r5, pc}
	ldrh ip, [r4]
	tst ip, #2
	bne _02056F68
	ldr r0, [r4, #0x28]
	cmp r0, #0
	beq _02056F68
	ldrh r1, [r4, #0x36]
	ldr r2, [r4, #0x30]
	tst r3, #4
	add r2, r2, r1, lsl #1
	ldrh r1, [r4, #0x34]
	addne r5, r2, r1, lsl #9
	addeq r5, r2, r1, lsl #5
	tst ip, #8
	beq _02056F20
	ldrh r1, [r4, #0x38]
	mov r1, r1, lsl #1
	bl DC_StoreRange
	ldrh r1, [r4, #0x38]
	ldr r0, [r4, #0x28]
	ldr r2, [r4, #0x2c]
	mov r3, r5
	bl LoadUncompressedPalette
	b _02056F68
_02056F20:
	tst ip, #0x20
	beq _02056F48
	ldr r1, [r4, #0x2c]
	cmp r1, #0
	beq _02056F68
	ldrh r2, [r4, #0x38]
	mov r1, r5
	mov r2, r2, lsl #1
	bl MIi_CpuCopy16
	b _02056F68
_02056F48:
	ldrh r1, [r4, #0x38]
	mov r1, r1, lsl #1
	bl DC_StoreRange
	ldrh r1, [r4, #0x38]
	ldr r0, [r4, #0x28]
	ldr r2, [r4, #0x2c]
	mov r3, r5
	bl QueueUncompressedPalette
_02056F68:
	ldrh r0, [r4, #2]
	orr r0, r0, #2
	strh r0, [r4, #2]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Draws a sprite, turned and scaled if it is and there is a matrix left for it.
NONMATCH_FUNC void PictureSprite__Draw(PictureSprite *work)
{
#ifdef NON_MATCHING
    if (work->angle != 0 || work->scaleX != FLOAT_TO_FX32(1.0) || work->scaleY != FLOAT_TO_FX32(1.0))
    {
        u16 affineID = PictureSprite__AddAffine(work->useEngineB, work->scaleX, work->scaleY, work->angle);

        if (affineID != OAMSYSTEM_INVALID)
            PictureSprite__DrawAffine(work, affineID);
        else
            PictureSprite__DrawPlain(work);
    }
    else
    {
        PictureSprite__DrawPlain(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldrh r3, [r4, #0x10]
	cmp r3, #0
	ldreqsh r1, [r4, #0xc]
	cmpeq r1, #0x1000
	ldreqsh r1, [r4, #0xe]
	cmpeq r1, #0x1000
	beq _02056FD0
	ldrsh r1, [r4, #0xc]
	ldrsh r2, [r4, #0xe]
	ldr r0, [r4, #0x14]
	bl PictureSprite__AddAffine
	mov r1, r0
	ldr r2, =0x0000FFFF
	mov r0, r4
	cmp r1, r2
	bne _02056FC8
	bl PictureSprite__DrawPlain
	ldmia sp!, {r4, pc}
_02056FC8:
	bl PictureSprite__DrawAffine
	ldmia sp!, {r4, pc}
_02056FD0:
	bl PictureSprite__DrawPlain
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Leaves a picture with nothing in it, at its own size.
NONMATCH_FUNC void SpritePicture__Init(SpritePicture *work)
{
#ifdef NON_MATCHING
    MI_CpuClear32(work, sizeof(*work));

    work->scaleX = FLOAT_TO_FX32(1.0);
    work->scaleY = FLOAT_TO_FX32(1.0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, r4
	mov r0, #0
	mov r2, #0x48
	bl MIi_CpuClear32
	mov r0, #0x1000
	strh r0, [r4, #0xc]
	strh r0, [r4, #0xe]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Prepares a picture of width by height tiles: cuts its pixels in sprites, and keeps a copy of them and of its colors.
NONMATCH_FUNC void SpritePicture__Setup(SpritePicture *work, BOOL useEngineB, BOOL use256Colors, void *pixels, u16 width, u16 height, void *paletteColors, u16 colorCount)
{
#ifdef NON_MATCHING
    s32 i;
    s32 x;
    s32 y;

    SpritePicture__Release(work);

    work->flags = SPRITEPICTURE_FLAG_OWN_PIXELS | SPRITEPICTURE_FLAG_OWN_VRAM | SPRITEPICTURE_FLAG_OWN_PALETTE;
    work->state = 0;
    if (use256Colors)
        work->state |= SPRITEPICTURE_STATE_256_COLORS;

    s32 columnCount = (width + PIECE_TILES - 1) / PIECE_TILES;
    s32 rowCount    = (height + PIECE_TILES - 1) / PIECE_TILES;
    s32 spriteCount = columnCount * rowCount;

    work->useEngineB = useEngineB;

    u32 spriteSize = PIECE_SIZE_16;
    if (use256Colors)
        spriteSize *= 2;

    work->pixelsSize = spriteSize * spriteCount;
    work->pixels     = HeapAllocHead(HEAP_USER, work->pixelsSize);
    MI_CpuClearFast(work->pixels, work->pixelsSize);

    i = 0;
    for (y = 0; y < height; y += PIECE_TILES)
    {
        for (x = 0; x < width; x += PIECE_TILES)
        {
            u16 copyWidth  = width - x >= PIECE_TILES ? PIECE_PIXELS : (width - x) * TILE_PIXELS;
            u16 copyHeight = height - y >= PIECE_TILES ? PIECE_PIXELS : (height - y) * TILE_PIXELS;

            if (use256Colors)
                TilePixels__Copy256(pixels, width, x * TILE_PIXELS, y * TILE_PIXELS, copyWidth, copyHeight, work->pixels, PIECE_TILES, 0, i * PIECE_PIXELS, 0);
            else
                TilePixels__Copy(pixels, width, x * TILE_PIXELS, y * TILE_PIXELS, copyWidth, copyHeight, work->pixels, PIECE_TILES, 0, i * PIECE_PIXELS, 0);

            i++;
        }
    }

    work->pixelMode  = PIXEL_MODE_SPRITE;
    work->vramPixels = VRAMSystem__AllocSpriteVram(useEngineB, (u16)(PictureSprite__GetNameCount(useEngineB, spriteSize / TILE_SIZE_16) * spriteCount));

    if (use256Colors)
        work->palette = HeapAllocHead(HEAP_USER, PALETTE_SIZE_256);
    else
        work->palette = HeapAllocHead(HEAP_USER, PALETTE_SIZE_16);
    MI_CpuCopy16(paletteColors, work->palette, colorCount * sizeof(GXRgb));

    if (use256Colors)
    {
        if (!useEngineB)
        {
            work->paletteMode = PALETTE_MODE_OBJ;
            work->vramPalette = 0;
        }
        else
        {
            work->paletteMode = PALETTE_MODE_SUB_OBJ;
            work->vramPalette = 0;
        }
    }
    else
    {
        work->paletteMode = PALETTE_MODE_SPRITE;
        work->vramPalette = !useEngineB ? HW_OBJ_PLTT : HW_DB_OBJ_PLTT;
    }

    work->firstColor  = 0;
    work->colorCount  = colorCount;
    work->oamPriority = 0;
    work->oamOrder    = 0;
    work->oamMode     = GX_OAM_MODE_NORMAL;
    work->spriteCount = spriteCount;
    work->columnCount = columnCount;
    work->sprites     = HeapAllocHead(HEAP_SYSTEM, spriteCount * sizeof(PictureSprite));

    for (i = 0; i < spriteCount; i++)
    {
        PictureSprite__Init(&work->sprites[i]);
        PictureSprite__Setup(&work->sprites[i], SPRITEPICTURE_FLAG_NONE, useEngineB, use256Colors, NULL, PIECE_TILES, PIECE_TILES, (u8 *)work->vramPixels + i * spriteSize, NULL, colorCount,
                             work->vramPalette);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x40
	ldr r8, [sp, #0x68]
	ldr r4, [sp, #0x74]
	mov r10, r0
	str r4, [sp, #0x74]
	str r1, [sp, #0x1c]
	mov r11, r2
	mov r9, r3
	bl SpritePicture__Release
	mov r0, #0x1c0
	strh r0, [r10]
	mov r0, #0
	ldrh r1, [sp, #0x6c]
	strh r0, [r10, #2]
	cmp r11, #0
	ldrneh r0, [r10, #2]
	add r1, r1, #3
	mov r1, r1, lsl #0xe
	orrne r0, r0, #4
	strneh r0, [r10, #2]
	add r0, r8, #3
	mov r0, r0, asr #2
	str r0, [sp, #0x20]
	mov r0, r0, lsl #0x10
	mov r2, r0, lsr #0x10
	mov r0, r1, lsr #0x10
	mul r0, r2, r0
	str r0, [sp, #0x24]
	ldr r0, [sp, #0x1c]
	cmp r11, #0
	str r0, [r10, #0x14]
	mov r0, #0x200
	str r0, [sp, #0x34]
	movne r0, r0, lsl #1
	strne r0, [sp, #0x34]
	ldr r1, [sp, #0x34]
	ldr r0, [sp, #0x24]
	mul r0, r1, r0
	str r0, [r10, #0x1c]
	bl _AllocHeadHEAP_USER
	str r0, [r10, #0x18]
	mov r1, r0
	ldr r2, [r10, #0x1c]
	mov r0, #0
	bl MIi_CpuClearFast
	ldrh r0, [sp, #0x6c]
	str r0, [sp, #0x28]
	mov r0, #0
	str r0, [sp, #0x38]
	ldr r0, [sp, #0x28]
	cmp r0, #0
	ble _02057210
	ldr r6, [sp, #0x38]
	mov r0, r6
	str r0, [sp, #0x30]
_020570E4:
	cmp r8, #0
	mov r5, #0
	ble _020571EC
	ldr r1, [sp, #0x28]
	ldr r0, [sp, #0x38]
	mov r7, r5
	sub r0, r1, r0
	str r0, [sp, #0x2c]
	mov r0, r0, lsl #3
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [sp, #0x3c]
	ldr r0, [sp, #0x30]
	mov r0, r0, lsl #0x10
	mov r4, r0, lsr #0x10
_02057120:
	sub r0, r8, r5
	cmp r0, #4
	movge r1, #0x20
	movlt r0, r0, lsl #0x13
	movlt r1, r0, lsr #0x10
	ldr r0, [sp, #0x2c]
	str r1, [sp]
	cmp r0, #4
	movge r0, #0x20
	ldrlt r0, [sp, #0x3c]
	cmp r11, #0
	str r0, [sp, #4]
	beq _02057198
	ldr r1, [r10, #0x18]
	mov r0, r6, lsl #0x10
	str r1, [sp, #8]
	mov r1, r0, lsr #0x10
	mov r0, #4
	str r0, [sp, #0xc]
	mov r0, #0
	str r0, [sp, #0x10]
	str r1, [sp, #0x14]
	mov r2, r7, lsl #0x10
	str r0, [sp, #0x18]
	mov r0, r9
	mov r1, r8
	mov r2, r2, lsr #0x10
	mov r3, r4
	bl TilePixels__Copy256
	b _020571D8
_02057198:
	ldr r1, [r10, #0x18]
	mov r0, r6, lsl #0x10
	str r1, [sp, #8]
	mov r1, r0, lsr #0x10
	mov r0, #4
	str r0, [sp, #0xc]
	mov r0, #0
	str r0, [sp, #0x10]
	str r1, [sp, #0x14]
	mov r2, r7, lsl #0x10
	str r0, [sp, #0x18]
	mov r0, r9
	mov r1, r8
	mov r2, r2, lsr #0x10
	mov r3, r4
	bl TilePixels__Copy
_020571D8:
	add r6, r6, #0x20
	add r7, r7, #0x20
	add r5, r5, #4
	cmp r5, r8
	blt _02057120
_020571EC:
	ldr r0, [sp, #0x38]
	add r1, r0, #4
	ldr r0, [sp, #0x28]
	str r1, [sp, #0x38]
	cmp r1, r0
	ldr r0, [sp, #0x30]
	add r0, r0, #0x20
	str r0, [sp, #0x30]
	blt _020570E4
_02057210:
	ldr r0, [sp, #0x34]
	mov r2, #0
	mov r1, r0, lsl #0xb
	ldr r0, [sp, #0x1c]
	mov r1, r1, lsr #0x10
	str r2, [r10, #0x20]
	bl PictureSprite__GetNameCount
	ldr r1, [sp, #0x24]
	mul r1, r0, r1
	mov r1, r1, lsl #0x10
	ldr r0, [sp, #0x1c]
	mov r1, r1, lsr #0x10
	bl VRAMSystem__AllocSpriteVram
	str r0, [r10, #0x24]
	cmp r11, #0
	beq _0205725C
	mov r0, #0x200
	bl _AllocHeadHEAP_USER
	b _02057264
_0205725C:
	mov r0, #0x20
	bl _AllocHeadHEAP_USER
_02057264:
	str r0, [r10, #0x28]
	ldr r2, [sp, #0x74]
	ldr r0, [sp, #0x70]
	ldr r1, [r10, #0x28]
	mov r2, r2, lsl #1
	bl MIi_CpuCopy16
	cmp r11, #0
	beq _020572B8
	ldr r0, [sp, #0x1c]
	cmp r0, #0
	bne _020572A4
	mov r0, #2
	str r0, [r10, #0x2c]
	mov r0, #0
	str r0, [r10, #0x30]
	b _020572D4
_020572A4:
	mov r0, #4
	str r0, [r10, #0x2c]
	mov r0, #0
	str r0, [r10, #0x30]
	b _020572D4
_020572B8:
	mov r0, #0
	str r0, [r10, #0x2c]
	ldr r0, [sp, #0x1c]
	cmp r0, #0
	ldreq r0, =0x05000200
	ldrne r0, =0x05000600
	str r0, [r10, #0x30]
_020572D4:
	mov r1, #0
	strh r1, [r10, #0x36]
	ldr r0, [sp, #0x74]
	strh r0, [r10, #0x38]
	strb r1, [r10, #0x3a]
	strb r1, [r10, #0x3b]
	ldr r0, [sp, #0x24]
	str r1, [r10, #0x3c]
	strh r0, [r10, #0x40]
	ldr r0, [sp, #0x20]
	strh r0, [r10, #0x42]
	ldr r0, [sp, #0x24]
	mov r0, r0, lsl #6
	bl _AllocHeadHEAP_SYSTEM
	str r0, [r10, #0x44]
	ldr r0, [sp, #0x24]
	mov r6, #0
	cmp r0, #0
	addle sp, sp, #0x40
	ldmleia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r7, r6
	mov r5, r6
	mov r4, #4
_02057330:
	ldr r0, [r10, #0x44]
	add r0, r0, r7
	bl PictureSprite__Init
	str r5, [sp]
	str r4, [sp, #4]
	str r4, [sp, #8]
	ldr r2, [r10, #0x24]
	ldr r0, [sp, #0x34]
	mov r1, r5
	mla r2, r0, r6, r2
	str r2, [sp, #0xc]
	str r5, [sp, #0x10]
	ldr r0, [sp, #0x74]
	ldr r2, [sp, #0x1c]
	str r0, [sp, #0x14]
	ldr r0, [r10, #0x30]
	mov r3, r11
	str r0, [sp, #0x18]
	ldr r0, [r10, #0x44]
	add r0, r0, r7
	bl PictureSprite__Setup
	ldr r0, [sp, #0x24]
	add r6, r6, #1
	add r7, r7, #0x40
	cmp r6, r0
	blt _02057330
	add sp, sp, #0x40
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Frees a picture and leaves it with nothing in it.
NONMATCH_FUNC void SpritePicture__Release(SpritePicture *work)
{
#ifdef NON_MATCHING
    for (s32 i = work->spriteCount - 1; i >= 0; i--)
    {
        PictureSprite__Release(&work->sprites[i]);
    }

    if (work->sprites != NULL)
    {
        HeapFree(HEAP_SYSTEM, work->sprites);
        work->sprites = NULL;
    }

    if ((work->flags & SPRITEPICTURE_FLAG_OWN_PIXELS) != 0 && work->pixels != NULL)
    {
        HeapFree(HEAP_USER, work->pixels);
        work->pixels = NULL;
    }

    if ((work->flags & SPRITEPICTURE_FLAG_OWN_VRAM) != 0 && work->vramPixels != NULL)
    {
        VRAMSystem__FreeSpriteVram(work->useEngineB, work->vramPixels);
        work->vramPixels = NULL;
    }

    if ((work->flags & SPRITEPICTURE_FLAG_OWN_PALETTE) != 0 && work->palette != NULL)
    {
        HeapFree(HEAP_USER, work->palette);
        work->palette = NULL;
    }

    SpritePicture__Init(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r4, r0
	ldrh r0, [r4, #0x40]
	subs r5, r0, #1
	bmi _020573D8
	mov r6, r5, lsl #6
_020573C0:
	ldr r0, [r4, #0x44]
	add r0, r0, r6
	bl PictureSprite__Release
	sub r6, r6, #0x40
	subs r5, r5, #1
	bpl _020573C0
_020573D8:
	ldr r0, [r4, #0x44]
	cmp r0, #0
	beq _020573F0
	bl _FreeHEAP_SYSTEM
	mov r0, #0
	str r0, [r4, #0x44]
_020573F0:
	ldrh r0, [r4, #0]
	tst r0, #0x40
	ldrne r0, [r4, #0x18]
	cmpne r0, #0
	beq _02057410
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0x18]
_02057410:
	ldrh r0, [r4, #0]
	tst r0, #0x80
	ldrne r1, [r4, #0x24]
	cmpne r1, #0
	beq _02057434
	ldr r0, [r4, #0x14]
	bl VRAMSystem__FreeSpriteVram
	mov r0, #0
	str r0, [r4, #0x24]
_02057434:
	ldrh r0, [r4, #0]
	tst r0, #0x100
	ldrne r0, [r4, #0x28]
	cmpne r0, #0
	beq _02057454
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0x28]
_02057454:
	mov r0, r4
	bl SpritePicture__Init
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Says that the pixels or the colors changed, for SpritePicture__LoadGraphics to load them again.
NONMATCH_FUNC void SpritePicture__SetChanged(SpritePicture *work, BOOL pixels, BOOL palette)
{
#ifdef NON_MATCHING
    if (pixels)
        work->state &= ~SPRITEPICTURE_STATE_PIXELS_LOADED;

    if (palette)
        work->state &= ~SPRITEPICTURE_STATE_PALETTE_LOADED;
#else
    // clang-format off
	cmp r1, #0
	ldrneh r1, [r0, #2]
	bicne r1, r1, #1
	strneh r1, [r0, #2]
	cmp r2, #0
	ldrneh r1, [r0, #2]
	bicne r1, r1, #2
	strneh r1, [r0, #2]
	bx lr
// clang-format on
#endif
}

// Takes to the video memory the pixels and the palette that aren't there yet.
NONMATCH_FUNC void SpritePicture__LoadGraphics(SpritePicture *work)
{
#ifdef NON_MATCHING
    if ((work->state & SPRITEPICTURE_STATE_PIXELS_LOADED) == 0)
    {
        if ((work->flags & SPRITEPICTURE_FLAG_NO_PIXELS) == 0 && work->pixels != NULL)
        {
            size_t size = work->pixelsSize;

            if ((work->flags & SPRITEPICTURE_FLAG_LOAD_PIXELS_NOW) != 0)
            {
                DC_StoreRange(work->pixels, size);
                LoadUncompressedPixels(work->pixels, size, work->pixelMode, work->vramPixels);
            }
            else if ((work->flags & SPRITEPICTURE_FLAG_COPY_PIXELS) != 0)
            {
                MI_CpuCopyFast(work->pixels, work->vramPixels, size);
            }
            else
            {
                DC_StoreRange(work->pixels, size);
                QueueUncompressedPixels(work->pixels, size, work->pixelMode, work->vramPixels);
            }
        }

        work->state |= SPRITEPICTURE_STATE_PIXELS_LOADED;
    }

    if ((work->state & SPRITEPICTURE_STATE_PALETTE_LOADED) == 0)
    {
        if ((work->flags & SPRITEPICTURE_FLAG_NO_PALETTE) == 0 && work->palette != NULL)
        {
            size_t vramPalette = work->vramPalette + work->firstColor * sizeof(GXRgb);
            if ((work->state & SPRITEPICTURE_STATE_256_COLORS) != 0)
                vramPalette += work->paletteRow * PALETTE_SIZE_256;
            else
                vramPalette += work->paletteRow * PALETTE_SIZE_16;

            if ((work->flags & SPRITEPICTURE_FLAG_LOAD_PALETTE_NOW) != 0)
            {
                DC_StoreRange(work->palette, work->colorCount * sizeof(GXRgb));
                LoadUncompressedPalette(work->palette, work->colorCount, work->paletteMode, vramPalette);
            }
            else if ((work->flags & SPRITEPICTURE_FLAG_COPY_PALETTE) != 0)
            {
                // as in PictureSprite__LoadGraphics
                if (work->paletteMode != PALETTE_MODE_SPRITE)
                    MI_CpuCopy16(work->palette, (void *)vramPalette, work->colorCount * sizeof(GXRgb));
            }
            else
            {
                DC_StoreRange(work->palette, work->colorCount * sizeof(GXRgb));
                QueueUncompressedPalette(work->palette, work->colorCount, work->paletteMode, vramPalette);
            }
        }

        work->state |= SPRITEPICTURE_STATE_PALETTE_LOADED;
    }

    for (s32 i = 0; i < work->spriteCount; i++)
    {
        PictureSprite__LoadGraphics(&work->sprites[i]);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r4, r0
	ldrh r0, [r4, #2]
	tst r0, #1
	bne _0205751C
	ldrh r1, [r4, #0]
	tst r1, #1
	bne _02057510
	ldr r0, [r4, #0x18]
	cmp r0, #0
	beq _02057510
	tst r1, #4
	ldr r5, [r4, #0x1c]
	beq _020574DC
	mov r1, r5
	bl DC_StoreRange
	ldr r0, [r4, #0x18]
	ldr r2, [r4, #0x20]
	ldr r3, [r4, #0x24]
	mov r1, r5
	bl LoadUncompressedPixels
	b _02057510
_020574DC:
	tst r1, #0x10
	beq _020574F4
	ldr r1, [r4, #0x24]
	mov r2, r5
	bl MIi_CpuCopyFast
	b _02057510
_020574F4:
	mov r1, r5
	bl DC_StoreRange
	ldr r0, [r4, #0x18]
	ldr r2, [r4, #0x20]
	ldr r3, [r4, #0x24]
	mov r1, r5
	bl QueueUncompressedPixels
_02057510:
	ldrh r0, [r4, #2]
	orr r0, r0, #1
	strh r0, [r4, #2]
_0205751C:
	ldrh r3, [r4, #2]
	tst r3, #2
	bne _020575DC
	ldrh r6, [r4, #0]
	tst r6, #2
	bne _020575D0
	ldr r0, [r4, #0x28]
	cmp r0, #0
	beq _020575D0
	ldrh r1, [r4, #0x36]
	ldr r2, [r4, #0x30]
	tst r3, #4
	add r2, r2, r1, lsl #1
	ldrh r1, [r4, #0x34]
	addne r5, r2, r1, lsl #9
	addeq r5, r2, r1, lsl #5
	tst r6, #8
	beq _02057588
	ldrh r1, [r4, #0x38]
	mov r1, r1, lsl #1
	bl DC_StoreRange
	ldrh r1, [r4, #0x38]
	ldr r0, [r4, #0x28]
	ldr r2, [r4, #0x2c]
	mov r3, r5
	bl LoadUncompressedPalette
	b _020575D0
_02057588:
	tst r6, #0x20
	beq _020575B0
	ldr r1, [r4, #0x2c]
	cmp r1, #0
	beq _020575D0
	ldrh r2, [r4, #0x38]
	mov r1, r5
	mov r2, r2, lsl #1
	bl MIi_CpuCopy16
	b _020575D0
_020575B0:
	ldrh r1, [r4, #0x38]
	mov r1, r1, lsl #1
	bl DC_StoreRange
	ldrh r1, [r4, #0x38]
	ldr r0, [r4, #0x28]
	ldr r2, [r4, #0x2c]
	mov r3, r5
	bl QueueUncompressedPalette
_020575D0:
	ldrh r0, [r4, #2]
	orr r0, r0, #2
	strh r0, [r4, #2]
_020575DC:
	ldrh r0, [r4, #0x40]
	mov r5, #0
	cmp r0, #0
	ldmleia sp!, {r4, r5, r6, pc}
	mov r6, r5
_020575F0:
	ldr r0, [r4, #0x44]
	add r0, r0, r6
	bl PictureSprite__LoadGraphics
	ldrh r0, [r4, #0x40]
	add r5, r5, #1
	add r6, r6, #0x40
	cmp r5, r0
	blt _020575F0
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Draws every sprite of a picture, with one matrix for all of them if it is turned or scaled.
NONMATCH_FUNC void SpritePicture__Draw(SpritePicture *work)
{
#ifdef NON_MATCHING
    s16 startX = work->x - work->originX;
    s16 startY = work->y - work->originY;

    u16 affineID = OAMSYSTEM_INVALID;
    if (work->angle != 0 || work->scaleX != FLOAT_TO_FX32(1.0) || work->scaleY != FLOAT_TO_FX32(1.0))
        affineID = PictureSprite__AddAffine(work->useEngineB, work->scaleX, work->scaleY, work->angle);

    u16 row    = 0;
    u16 column = 0;
    for (s32 i = 0; i < work->spriteCount; i++)
    {
        PictureSprite *sprite = &work->sprites[i];

        sprite->flags       = work->flags & (SPRITEPICTURE_FLAG_DOUBLE_SIZE | SPRITEPICTURE_FLAG_MOSAIC);
        sprite->x           = work->x;
        sprite->y           = work->y;
        sprite->originX     = work->x - (startX + column * PIECE_PIXELS);
        sprite->originY     = work->y - (startY + row * PIECE_PIXELS);
        sprite->scaleX      = work->scaleX;
        sprite->scaleY      = work->scaleY;
        sprite->angle       = work->angle;
        sprite->paletteRow  = work->paletteRow;
        sprite->oamPriority = work->oamPriority;
        sprite->oamOrder    = work->oamOrder;
        sprite->oamMode     = work->oamMode;

        if (affineID != OAMSYSTEM_INVALID)
            PictureSprite__DrawAffine(&work->sprites[i], affineID);
        else
            PictureSprite__Draw(&work->sprites[i]);

        column++;
        if (column >= work->columnCount)
        {
            column = 0;
            row++;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	mov r10, r0
	ldrsh r1, [r10, #6]
	ldrsh r0, [r10, #0xa]
	ldrh r3, [r10, #0x10]
	ldrsh r4, [r10, #4]
	ldrsh r2, [r10, #8]
	sub r0, r1, r0
	cmp r3, #0
	sub r2, r4, r2
	mov r4, r0, lsl #0x10
	ldreqsh r0, [r10, #0xc]
	mov r11, r2, lsl #0x10
	cmpeq r0, #0x1000
	ldreqsh r0, [r10, #0xe]
	cmpeq r0, #0x1000
	ldreq r8, =0x0000FFFF
	beq _02057670
	ldrsh r1, [r10, #0xc]
	ldrsh r2, [r10, #0xe]
	ldr r0, [r10, #0x14]
	bl PictureSprite__AddAffine
	mov r8, r0
_02057670:
	ldrh r0, [r10, #0x40]
	mov r6, #0
	mov r5, r6
	mov r7, r6
	cmp r0, #0
	ldmleia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r9, r6
_0205768C:
	ldrh r1, [r10, #0]
	mov r0, r5, lsl #5
	ldr r2, [r10, #0x44]
	and r1, r1, #0x600
	strh r1, [r2, r9]
	ldrsh r1, [r10, #4]
	add r2, r2, r9
	mov r3, r6, lsl #5
	strh r1, [r2, #4]
	ldrsh r1, [r10, #6]
	add r0, r0, r11, asr #16
	add r3, r3, r4, asr #16
	strh r1, [r2, #6]
	ldrsh ip, [r10, #4]
	ldr r1, =0x0000FFFF
	sub r0, ip, r0
	strh r0, [r2, #8]
	ldrsh r0, [r10, #6]
	cmp r8, r1
	sub r0, r0, r3
	strh r0, [r2, #0xa]
	ldrsh r0, [r10, #0xc]
	strh r0, [r2, #0xc]
	ldrsh r0, [r10, #0xe]
	strh r0, [r2, #0xe]
	ldrh r0, [r10, #0x10]
	strh r0, [r2, #0x10]
	ldrh r0, [r10, #0x34]
	strh r0, [r2, #0x34]
	ldrb r0, [r10, #0x3a]
	strb r0, [r2, #0x3a]
	ldrb r0, [r10, #0x3b]
	strb r0, [r2, #0x3b]
	ldr r0, [r10, #0x3c]
	str r0, [r2, #0x3c]
	ldr r0, [r10, #0x44]
	beq _02057730
	mov r1, r8
	add r0, r0, r9
	bl PictureSprite__DrawAffine
	b _02057738
_02057730:
	add r0, r0, r9
	bl PictureSprite__Draw
_02057738:
	ldrh r1, [r10, #0x42]
	add r0, r5, #1
	mov r0, r0, lsl #0x10
	cmp r1, r0, lsr #16
	mov r5, r0, lsr #0x10
	bhi _02057760
	add r0, r6, #1
	mov r0, r0, lsl #0x10
	mov r5, #0
	mov r6, r0, lsr #0x10
_02057760:
	ldrh r0, [r10, #0x40]
	add r7, r7, #1
	add r9, r9, #0x40
	cmp r7, r0
	blt _0205768C
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Adds a sprite to the list of the frame. sizeX and sizeY are indices of PictureSprite__shapes.
NONMATCH_FUNC void PictureSprite__AddOAM(BOOL useEngineB, u16 x, u16 y, u16 sizeX, u16 sizeY, BOOL use256Colors, u16 name, u16 paletteRow, u16 oamPriority, u16 oamOrder, BOOL flipX, BOOL flipY, BOOL mosaic,
                           u32 oamMode, BOOL affine, u16 affineID, BOOL doubleSize)
{
#ifdef NON_MATCHING
    GXOamAttr *oam = OAMSystem__Alloc(useEngineB, oamOrder);

    oam->attr2 = 0;
    oam->attr1 = 0;
    oam->attr0 = (oamMode << GX_OAM_ATTR01_MODE_SHIFT) & GX_OAM_ATTR01_MODE_MASK;

    if (mosaic)
        oam->attr0 |= GX_OAM_ATTR01_MOSAIC_MASK;

    if (use256Colors)
        oam->attr0 |= GX_OAM_ATTR01_CM_MASK;

    oam->attr0 |= (PictureSprite__shapes[sizeX][sizeY] << GX_OAM_ATTR01_SHAPE_SHIFT) & GX_OAM_ATTR01_SHAPE_MASK;
    oam->attr1 |= (PictureSprite__sizes[sizeX][sizeY] << OAM_ATTR1_SIZE_SHIFT) & OAM_ATTR1_SIZE_MASK;
    oam->attr2 |= name & GX_OAM_ATTR2_NAME_MASK;
    oam->attr2 |= (oamPriority << GX_OAM_ATTR2_PRIORITY_SHIFT) & GX_OAM_ATTR2_PRIORITY_MASK;
    oam->attr2 |= (paletteRow << GX_OAM_ATTR2_CPARAM_SHIFT) & GX_OAM_ATTR2_CPARAM_MASK;

    if (affine)
    {
        oam->attr0 |= GX_OAM_EFFECT_AFFINE;

        if (doubleSize)
        {
            oam->attr0 |= GX_OAM_EFFECT_AFFINE_DOUBLE & ~GX_OAM_EFFECT_AFFINE;
            x -= HALF_TILE << sizeX;
            y -= HALF_TILE << sizeY;
        }

        // An error of the game's: the mask is the one of the matrix' number once in its place, and here it is applied
        // before, so nothing is left of it and every sprite takes matrix 0.
        oam->attr1 |= (affineID & OAM_ATTR1_AFFINE_MASK) << OAM_ATTR1_AFFINE_SHIFT;
    }
    else
    {
        if (flipX)
            oam->attr1 |= OAM_ATTR1_FLIP_X;

        if (flipY)
            oam->attr1 |= OAM_ATTR1_FLIP_Y;
    }

    oam->attr0 |= y & GX_OAM_ATTR01_Y_MASK;
    oam->attr1 |= x & OAM_ATTR1_X_MASK;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r1
	ldrh r1, [sp, #0x24]
	mov r5, r2
	mov r4, r3
	bl OAMSystem__Alloc
	ldr r1, [sp, #0x34]
	mov r3, #0
	mov r2, r1, lsl #0xa
	strh r3, [r0, #4]
	and r2, r2, #0xc00
	strh r3, [r0, #2]
	ldr r1, [sp, #0x30]
	orr r2, r2, #0
	strh r2, [r0]
	cmp r1, #0
	ldrneh r1, [r0, #0]
	ldr r3, =PictureSprite__shapes
	ldr r2, =PictureSprite__sizes
	orrne r1, r1, #0x1000
	strneh r1, [r0]
	ldr r1, [sp, #0x14]
	add r3, r3, r4, lsl #3
	cmp r1, #0
	ldrneh r1, [r0, #0]
	add r2, r2, r4, lsl #3
	orrne r1, r1, #0x2000
	strneh r1, [r0]
	ldrh r1, [sp, #0x10]
	ldrh lr, [r0]
	mov ip, r1, lsl #1
	ldrh r3, [ip, r3]
	ldrh r2, [ip, r2]
	ldrh ip, [sp, #0x18]
	mov r3, r3, lsl #0xe
	and r3, r3, #0xc000
	orr r3, lr, r3
	strh r3, [r0]
	mov r2, r2, lsl #0xe
	ldrh r3, [r0, #2]
	and r2, r2, #0xc000
	orr r2, r3, r2
	strh r2, [r0, #2]
	ldr r2, =0x000003FF
	ldrh r3, [sp, #0x20]
	ldrh lr, [r0, #4]
	and r2, ip, r2
	mov r3, r3, lsl #0xa
	orr r2, lr, r2
	strh r2, [r0, #4]
	ldrh r2, [sp, #0x1c]
	and ip, r3, #0xc00
	ldrh lr, [r0, #4]
	mov r3, r2, lsl #0xc
	and r3, r3, #0xf000
	orr r2, lr, ip
	strh r2, [r0, #4]
	ldr r2, [sp, #0x38]
	ldrh ip, [r0, #4]
	cmp r2, #0
	orr r2, ip, r3
	strh r2, [r0, #4]
	beq _020578D4
	ldrh r3, [r0, #0]
	ldr r2, [sp, #0x40]
	orr r3, r3, #0x100
	strh r3, [r0]
	cmp r2, #0
	beq _020578B8
	mov r2, #4
	ldrh ip, [r0]
	sub r3, r6, r2, lsl r4
	sub r2, r5, r2, lsl r1
	orr r4, ip, #0x200
	mov r1, r3, lsl #0x10
	mov r2, r2, lsl #0x10
	strh r4, [r0]
	mov r6, r1, lsr #0x10
	mov r5, r2, lsr #0x10
_020578B8:
	ldrh r1, [sp, #0x3c]
	ldrh r2, [r0, #2]
	and r1, r1, #0x3e00
	mov r1, r1, lsl #0x10
	orr r1, r2, r1, lsr #7
	strh r1, [r0, #2]
	b _020578FC
_020578D4:
	ldr r1, [sp, #0x28]
	cmp r1, #0
	ldrneh r1, [r0, #2]
	orrne r1, r1, #0x1000
	strneh r1, [r0, #2]
	ldr r1, [sp, #0x2c]
	cmp r1, #0
	ldrneh r1, [r0, #2]
	orrne r1, r1, #0x2000
	strneh r1, [r0, #2]
_020578FC:
	ldrh r3, [r0, #0]
	and r2, r5, #0xff
	ldr r1, =0x000001FF
	orr r2, r3, r2
	strh r2, [r0]
	ldrh r2, [r0, #2]
	and r1, r6, r1
	orr r1, r2, r1
	strh r1, [r0, #2]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Draws a sprite as it is, with its origin in its place.
NONMATCH_FUNC void PictureSprite__DrawPlain(PictureSprite *work)
{
#ifdef NON_MATCHING
    u16 sizeX = PictureSprite__GetSideIndex(work->width);
    u16 sizeY = PictureSprite__GetSideIndex(work->height);
    u16 name  = PictureSprite__GetName(work);

    PictureSprite__AddOAM(work->useEngineB, work->x - work->originX, work->y - work->originY, sizeX, sizeY, work->state & SPRITEPICTURE_STATE_256_COLORS, name, work->paletteRow,
                          work->oamPriority, work->oamOrder, FALSE, FALSE, work->flags & SPRITEPICTURE_FLAG_MOSAIC, work->oamMode, FALSE, 0, FALSE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x34
	mov r6, r0
	ldrh r0, [r6, #0x18]
	mov r4, #0
	mov r5, r4
	cmp r0, #8
	addls pc, pc, r0, lsl #2
	b _02057994
_02057958:
	b _02057994
	b _0205797C
	b _02057980
	b _02057994
	b _02057988
	b _02057994
	b _02057994
	b _02057994
	b _02057990
_0205797C:
	b _02057994
_02057980:
	mov r4, #1
	b _02057994
_02057988:
	mov r4, #2
	b _02057994
_02057990:
	mov r4, #3
_02057994:
	ldrh r0, [r6, #0x1a]
	cmp r0, #8
	addls pc, pc, r0, lsl #2
	b _020579E4
_020579A4:
	b _020579E4
	b _020579C8
	b _020579D0
	b _020579E4
	b _020579D8
	b _020579E4
	b _020579E4
	b _020579E4
	b _020579E0
_020579C8:
	mov r5, #0
	b _020579E4
_020579D0:
	mov r5, #1
	b _020579E4
_020579D8:
	mov r5, #2
	b _020579E4
_020579E0:
	mov r5, #3
_020579E4:
	ldr r0, [r6, #0x14]
	ldr r1, [r6, #0x24]
	cmp r0, #0
	bne _02057A0C
	sub r1, r1, #0x6400000
	mov r1, r1, lsl #0xb
	mov r0, #0
	mov r1, r1, lsr #0x10
	bl PictureSprite__GetNameCount
	b _02057A20
_02057A0C:
	sub r1, r1, #0x6600000
	mov r1, r1, lsl #0xb
	mov r0, #1
	mov r1, r1, lsr #0x10
	bl PictureSprite__GetNameCount
_02057A20:
	str r5, [sp]
	ldrh r2, [r6, #2]
	mov r1, #0
	mov r3, r4
	and r2, r2, #4
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldrh r0, [r6, #0x34]
	str r0, [sp, #0xc]
	ldrb r0, [r6, #0x3a]
	str r0, [sp, #0x10]
	ldrb r0, [r6, #0x3b]
	str r0, [sp, #0x14]
	str r1, [sp, #0x18]
	str r1, [sp, #0x1c]
	ldrh r0, [r6, #0]
	and r0, r0, #0x400
	str r0, [sp, #0x20]
	ldr r0, [r6, #0x3c]
	str r0, [sp, #0x24]
	str r1, [sp, #0x28]
	str r1, [sp, #0x2c]
	str r1, [sp, #0x30]
	ldrsh r4, [r6, #4]
	ldrsh r1, [r6, #8]
	ldrsh r2, [r6, #6]
	ldrsh r0, [r6, #0xa]
	sub r1, r4, r1
	mov r1, r1, lsl #0x10
	sub r0, r2, r0
	mov r2, r0, lsl #0x10
	ldr r0, [r6, #0x14]
	mov r1, r1, lsr #0x10
	mov r2, r2, lsr #0x10
	bl PictureSprite__AddOAM
	add sp, sp, #0x34
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Draws a sprite turned and scaled around its origin. The hardware does it around the sprite's center, so the center is
// taken to where it goes.
NONMATCH_FUNC void PictureSprite__DrawAffine(PictureSprite *work, u16 affineID)
{
#ifdef NON_MATCHING
    u16 sizeX = PictureSprite__GetSideIndex(work->width);
    u16 sizeY = PictureSprite__GetSideIndex(work->height);
    u16 name  = PictureSprite__GetName(work);

    fx32 centerX = ((HALF_TILE << sizeX) - work->originX) * work->scaleX;
    fx32 centerY = ((HALF_TILE << sizeY) - work->originY) * work->scaleY;

    if (work->angle != 0)
    {
        fx32 sin = SinFX(work->angle);
        fx32 cos = CosFX(work->angle);

        fx32 turnedX = MultiplyFX(centerX, cos) - MultiplyFX(centerY, sin);
        fx32 turnedY = MultiplyFX(centerX, sin) + MultiplyFX(centerY, cos);

        centerX = turnedX;
        centerY = turnedY;
    }

    u16 x = work->x + FX32_TO_WHOLE(centerX) - (HALF_TILE << sizeX);
    u16 y = work->y + FX32_TO_WHOLE(centerY) - (HALF_TILE << sizeY);

    // PictureSprite__AddOAM takes this away too: with the double size, the sprite goes half of itself too far
    BOOL doubleSize = work->flags & SPRITEPICTURE_FLAG_DOUBLE_SIZE;
    if (doubleSize)
    {
        x -= HALF_TILE << sizeX;
        y -= HALF_TILE << sizeY;
    }

    PictureSprite__AddOAM(work->useEngineB, x, y, sizeX, sizeY, work->state & SPRITEPICTURE_STATE_256_COLORS, name, work->paletteRow, work->oamPriority, work->oamOrder, FALSE, FALSE,
                          work->flags & SPRITEPICTURE_FLAG_MOSAIC, work->oamMode, TRUE, affineID, doubleSize);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x38
	mov r6, r0
	ldrh r0, [r6, #0x18]
	mov r4, #0
	mov r5, r4
	str r1, [sp, #0x34]
	cmp r0, #8
	addls pc, pc, r0, lsl #2
	b _02057B18
_02057ADC:
	b _02057B18
	b _02057B00
	b _02057B04
	b _02057B18
	b _02057B0C
	b _02057B18
	b _02057B18
	b _02057B18
	b _02057B14
_02057B00:
	b _02057B18
_02057B04:
	mov r4, #1
	b _02057B18
_02057B0C:
	mov r4, #2
	b _02057B18
_02057B14:
	mov r4, #3
_02057B18:
	ldrh r0, [r6, #0x1a]
	cmp r0, #8
	addls pc, pc, r0, lsl #2
	b _02057B68
_02057B28:
	b _02057B68
	b _02057B4C
	b _02057B54
	b _02057B68
	b _02057B5C
	b _02057B68
	b _02057B68
	b _02057B68
	b _02057B64
_02057B4C:
	mov r5, #0
	b _02057B68
_02057B54:
	mov r5, #1
	b _02057B68
_02057B5C:
	mov r5, #2
	b _02057B68
_02057B64:
	mov r5, #3
_02057B68:
	ldr r0, [r6, #0x14]
	ldr r1, [r6, #0x24]
	cmp r0, #0
	bne _02057B90
	sub r1, r1, #0x6400000
	mov r1, r1, lsl #0xb
	mov r0, #0
	mov r1, r1, lsr #0x10
	bl PictureSprite__GetNameCount
	b _02057BA4
_02057B90:
	sub r1, r1, #0x6600000
	mov r1, r1, lsl #0xb
	mov r0, #1
	mov r1, r1, lsr #0x10
	bl PictureSprite__GetNameCount
_02057BA4:
	ldrsh r2, [r6, #0xa]
	mov lr, #4
	ldrsh r1, [r6, #0xe]
	rsb r2, r2, lr, lsl r5
	mul r8, r2, r1
	ldrsh r3, [r6, #8]
	ldrh r1, [r6, #0x10]
	ldrsh r2, [r6, #0xc]
	rsb r3, r3, lr, lsl r4
	mul r7, r3, r2
	cmp r1, #0
	beq _02057C5C
	mov r1, r1, asr #4
	mov r3, r1, lsl #1
	ldr r2, =FX_SinCosTable_
	mov r1, r3, lsl #1
	ldrsh ip, [r2, r1]
	add r1, r3, #1
	mov r1, r1, lsl #1
	mov r3, ip, asr #0x1f
	ldrsh r2, [r2, r1]
	umull r11, r9, r8, ip
	smull r1, r10, r7, ip
	adds r1, r1, #0x800
	adc r10, r10, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r10, lsl #20
	mla r9, r8, r3, r9
	mov r3, r8, asr #0x1f
	mla r9, r3, ip, r9
	smull r10, r3, r8, r2
	adds r8, r10, #0x800
	adc r3, r3, #0
	mov r8, r8, lsr #0xc
	orr r8, r8, r3, lsl #20
	add r8, r1, r8
	smull r2, r1, r7, r2
	adds r2, r2, #0x800
	adc r1, r1, #0
	mov r3, r2, lsr #0xc
	orr r3, r3, r1, lsl #20
	adds r2, r11, #0x800
	adc r1, r9, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	sub r7, r3, r2
_02057C5C:
	ldrsh r2, [r6, #4]
	ldrsh r1, [r6, #6]
	ldrh r3, [r6, #0]
	add r2, r2, r7, asr #12
	add r1, r1, r8, asr #12
	sub r7, r2, lr, lsl r4
	sub r2, r1, lr, lsl r5
	mov r1, r7, lsl #0x10
	mov r2, r2, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r2, r2, lsr #0x10
	ands r7, r3, #0x200
	beq _02057CA8
	sub r1, r1, lr, lsl r4
	sub r2, r2, lr, lsl r5
	mov r1, r1, lsl #0x10
	mov r2, r2, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r2, r2, lsr #0x10
_02057CA8:
	str r5, [sp]
	ldrh r9, [r6, #2]
	and r5, r3, #0x400
	mov r8, #0
	and r3, r9, #4
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldrh r9, [r6, #0x34]
	mov r3, r4
	mov r0, #1
	str r9, [sp, #0xc]
	ldrb r4, [r6, #0x3a]
	str r4, [sp, #0x10]
	ldrb r4, [r6, #0x3b]
	str r4, [sp, #0x14]
	str r8, [sp, #0x18]
	str r8, [sp, #0x1c]
	str r5, [sp, #0x20]
	ldr r4, [r6, #0x3c]
	str r4, [sp, #0x24]
	str r0, [sp, #0x28]
	ldr r0, [sp, #0x34]
	str r0, [sp, #0x2c]
	str r7, [sp, #0x30]
	ldr r0, [r6, #0x14]
	bl PictureSprite__AddOAM
	add sp, sp, #0x38
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Returns how many of the sprites' tile numbers some tiles of 16 colors take: a number is 1, 2, 4 or 8 tiles.
NONMATCH_FUNC u16 PictureSprite__GetNameCount(BOOL useEngineB, u16 tileCount)
{
#ifdef NON_MATCHING
    GXOBJVRamModeChar mode;
    if (useEngineB)
        mode = GXS_GetOBJVRamModeChar();
    else
        mode = GX_GetOBJVRamModeChar();

    switch (mode)
    {
        case GX_OBJVRAMMODE_CHAR_1D_32K:
            break;

        case GX_OBJVRAMMODE_CHAR_1D_64K:
            tileCount /= 2;
            break;

        case GX_OBJVRAMMODE_CHAR_1D_128K:
            tileCount /= 4;
            break;

        case GX_OBJVRAMMODE_CHAR_1D_256K:
            tileCount /= 8;
            break;
    }

    return tileCount;
#else
    // clang-format off
	cmp r0, #0
	ldrne r2, =0x04001000
	ldrne r0, =0x00300010
	ldrne r2, [r2, #0]
	bne _02057D3C
	mov r0, #0x4000000
	ldr r2, [r0, #0]
	ldr r0, =0x00300010
_02057D3C:
	and r3, r2, r0
	ldr r2, =0x00100010
	cmp r3, r2
	bgt _02057D58
	bge _02057D84
	cmp r3, #0x10
	b _02057D8C
_02057D58:
	add r0, r2, #0x100000
	cmp r3, r0
	bgt _02057D70
	moveq r0, r1, lsl #0xe
	moveq r1, r0, lsr #0x10
	b _02057D8C
_02057D70:
	add r0, r2, #0x200000
	cmp r3, r0
	moveq r0, r1, lsl #0xd
	moveq r1, r0, lsr #0x10
	b _02057D8C
_02057D84:
	mov r0, r1, lsl #0xf
	mov r1, r0, lsr #0x10
_02057D8C:
	mov r0, r1
	bx lr
// clang-format on
#endif
}

// Adds a matrix to the frame that scales and then turns, and returns its number, or OAMSYSTEM_INVALID if there is no
// place left.
NONMATCH_FUNC u16 PictureSprite__AddAffine(BOOL useEngineB, fx32 scaleX, fx32 scaleY, u16 angle)
{
#ifdef NON_MATCHING
    MtxFx22 matrix;
    MtxFx22 rotation;

    if (angle != 0)
    {
        scaleX += SCALE_MARGIN_TURNED;
        scaleY += SCALE_MARGIN_TURNED;
    }
    else
    {
        scaleX += SCALE_MARGIN;
        scaleY += SCALE_MARGIN;
    }

    // the hardware's matrix goes from the screen to the sprite
    fx32 inverseY = FX_Inv(scaleY);
    fx32 inverseX = FX_Inv(scaleX);
    MTX_Scale22(&matrix, inverseX, inverseY);
    MTX_Rot22(&rotation, SinFX(angle), CosFX(angle));
    MTX_Concat22(&matrix, &rotation, &matrix);

    u16 affineID = OAMSystem__AddAffineSprite(useEngineB, &matrix);
    if (affineID != OAMSYSTEM_INVALID)
    {
        GXOamAffine *affine = &((GXOamAffine *)OAMSystem__GetList1(useEngineB))[affineID];

        affine->PA = matrix._00 >> AFFINE_FRACTION_SHIFT;
        affine->PB = matrix._01 >> AFFINE_FRACTION_SHIFT;
        affine->PC = matrix._10 >> AFFINE_FRACTION_SHIFT;
        affine->PD = matrix._11 >> AFFINE_FRACTION_SHIFT;
    }

    return affineID;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x20
	movs r6, r3
	mov r7, r1
	addne r2, r2, #0x90
	addne r7, r7, #0x90
	addeq r2, r2, #0x80
	mov r5, r0
	addeq r7, r7, #0x80
	mov r0, r2
	bl FX_Inv
	mov r4, r0
	mov r0, r7
	bl FX_Inv
	mov r1, r0
	add r0, sp, #0x10
	mov r2, r4
	bl MTX_Scale22_
	mov r0, r6, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, sp, #0
	bl MTX_Rot22_
	add r0, sp, #0x10
	add r1, sp, #0
	mov r2, r0
	bl MTX_Concat22
	mov r0, r5
	add r1, sp, #0x10
	bl OAMSystem__AddAffineSprite
	mov r4, r0
	ldr r0, =0x0000FFFF
	cmp r4, r0
	beq _02057E78
	mov r0, r5
	bl OAMSystem__GetList1
	ldr r1, [sp, #0x10]
	add r2, r0, r4, lsl #5
	mov r0, r1, asr #4
	strh r0, [r2, #6]
	ldr r0, [sp, #0x14]
	mov r0, r0, asr #4
	strh r0, [r2, #0xe]
	ldr r0, [sp, #0x18]
	mov r0, r0, asr #4
	strh r0, [r2, #0x16]
	ldr r0, [sp, #0x1c]
	mov r0, r0, asr #4
	strh r0, [r2, #0x1e]
_02057E78:
	mov r0, r4
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
