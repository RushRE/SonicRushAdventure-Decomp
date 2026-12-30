#include <game/graphics/tileCanvas.h>
#include <game/graphics/mappingsQueue.h>
#include <game/graphics/pixelsQueue.h>
#include <game/graphics/swapBuffer3D.h>
#include <game/graphics/vramSystem.h>

// --------------------
// CONSTANTS
// --------------------

#define TILECANVAS_NOT_DIRTY 0xFFFF // 'dirtyLeft' when nothing changed

#define TILE_BYTES_16  0x20 // a tile of 8x8 pixels, of 4 bits
#define TILE_BYTES_256 0x40 // and of 8 bits

#define SCREEN_BLOCK_TILES 32                                                  // tiles on each side of a block of mappings
#define SCREEN_BLOCK_SIZE  (SCREEN_BLOCK_TILES * SCREEN_BLOCK_TILES * sizeof(u16)) // bytes of a block

// the units the background registers count VRAM in
#define VRAM_SCREEN_UNIT    0x800
#define VRAM_CHARACTER_UNIT 0x4000
#define VRAM_BASE_UNIT      0x10000

#define MAPPING_PALETTE_SHIFT 12

// --------------------
// INLINE FUNCTIONS
// --------------------

RUSH_INLINE u32 GetTileBytes(TileCanvas *work)
{
    return work->colorMode == TILECANVAS_COLORS_16 ? TILE_BYTES_16 : TILE_BYTES_256;
}

RUSH_INLINE u8 *GetBackgroundVRAM(TileCanvas *work)
{
    return (u8 *)(work->useEngineB == GRAPHICS_ENGINE_A ? VRAM_BG : VRAM_DB_BG);
}

RUSH_INLINE void ClearDirtyRect(TileCanvas *work)
{
    work->dirtyLeft = work->dirtyTop = work->dirtyRight = work->dirtyBottom = TILECANVAS_NOT_DIRTY;
}

// --------------------
// FUNCTIONS
// --------------------

// 'vramPos' is where its tiles go, from the background's first tile.
NONMATCH_FUNC void TileCanvas__Init(TileCanvas *work, BOOL useEngineB, u16 bgID, TileCanvasFlags flags, u16 startX, u16 startY, u16 sizeX, u16 sizeY, void *pixelBuffer,
                      TileCanvasColorMode colorMode, u32 vramPos)
{
#ifdef NON_MATCHING
    u16 characterBase;
    u16 characterBlock;
    u16 screenBase;
    u16 screenBlock;
    s32 mappingsMode;

    MI_CpuClear32(work, sizeof(*work));

    work->flags      = flags;
    work->useEngineB = useEngineB;
    work->startX     = startX;
    work->startY     = startY;
    work->sizeX      = sizeX;
    work->sizeY      = sizeY;
    work->bgID       = bgID;
    work->clearColor = 0;
    work->isStored   = FALSE;
    work->dirtyLeft  = TILECANVAS_NOT_DIRTY;
    work->dirtyTop   = TILECANVAS_NOT_DIRTY;
    work->dirtyRight  = TILECANVAS_NOT_DIRTY;
    work->dirtyBottom = TILECANVAS_NOT_DIRTY;
    work->colorMode   = colorMode;
    work->vramPixels  = vramPos;
    work->pixelBuffer = pixelBuffer;

    GetVRAMCharacterConfig(useEngineB, bgID, &characterBase, &characterBlock);
    GetVRAMTileConfig(useEngineB, bgID, &mappingsMode, &screenBase, &screenBlock);

    work->vramCharacters = characterBlock * VRAM_CHARACTER_UNIT + characterBase * VRAM_BASE_UNIT;
    work->vramMappings   = screenBlock * VRAM_SCREEN_UNIT + screenBase * VRAM_BASE_UNIT;
    work->vramPixels += work->vramCharacters;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x10
	mov r6, r0
	mov r5, r1
	mov r4, r2
	mov r1, r6
	mov r0, #0
	mov r2, #0x30
	mov r7, r3
	bl MIi_CpuClear32
	str r7, [r6]
	ldrh r0, [sp, #0x28]
	str r5, [r6, #4]
	ldrh r1, [sp, #0x2c]
	strh r0, [r6, #8]
	ldrh r0, [sp, #0x30]
	strh r1, [r6, #0xa]
	ldrh r1, [sp, #0x34]
	strh r0, [r6, #0xc]
	mov r0, #0
	strh r1, [r6, #0xe]
	strh r4, [r6, #0x10]
	strb r0, [r6, #0x12]
	strb r0, [r6, #0x13]
	ldr r1, =0x0000FFFF
	ldr r0, [sp, #0x3c]
	strh r1, [r6, #0x14]
	strh r1, [r6, #0x16]
	strh r1, [r6, #0x18]
	strh r1, [r6, #0x1a]
	str r0, [r6, #0x1c]
	ldr r1, [sp, #0x40]
	ldr r0, [sp, #0x38]
	str r1, [r6, #0x20]
	str r0, [r6, #0x2c]
	add r2, sp, #0xa
	add r3, sp, #8
	mov r0, r5
	and r1, r4, #0xff
	bl GetVRAMCharacterConfig
	add r3, sp, #4
	str r3, [sp]
	mov r0, r5
	and r1, r4, #0xff
	add r2, sp, #0xc
	add r3, sp, #6
	bl GetVRAMTileConfig
	ldrh r0, [sp, #8]
	ldrh r1, [sp, #0xa]
	mov r0, r0, lsl #0xe
	add r0, r0, r1, lsl #16
	str r0, [r6, #0x28]
	ldrh r0, [sp, #4]
	ldrh r1, [sp, #6]
	mov r0, r0, lsl #0xb
	add r0, r0, r1, lsl #16
	str r0, [r6, #0x24]
	ldr r1, [r6, #0x20]
	ldr r0, [r6, #0x28]
	add r0, r1, r0
	str r0, [r6, #0x20]
	add sp, sp, #0x10
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void TileCanvas__Release(TileCanvas *work)
{
#ifdef NON_MATCHING
    MI_CpuClear32(work, sizeof(*work));
#else
    // clang-format off
	ldr ip, =MIi_CpuClear32
	mov r1, r0
	mov r0, #0
	mov r2, #0x30
	bx ip
// clang-format on
#endif
}

// Puts the canvas on the background: its tiles, one after the other, with the colors of 'paletteRow'.
NONMATCH_FUNC void TileCanvas__WriteMappings(TileCanvas *work, s32 paletteRow)
{
#ifdef NON_MATCHING
    s32 mappingsMode;
    u16 screenBase;
    u16 mapping; // also takes the last value of GetVRAMTileConfig, which isn't used
    BOOL isWide;

    GetVRAMTileConfig(work->useEngineB, work->bgID, &mappingsMode, &screenBase, &mapping);

    switch (mappingsMode)
    {
        case MAPPINGS_MODE_TEXT_256x256_A:
        case MAPPINGS_MODE_TEXT_256x512_A:
        case MAPPINGS_MODE_TEXT_256x256_B:
        case MAPPINGS_MODE_TEXT_256x512_B:
            isWide = FALSE;
            break;

        case MAPPINGS_MODE_TEXT_512x256_A:
        case MAPPINGS_MODE_TEXT_512x512_A:
        case MAPPINGS_MODE_TEXT_512x256_B:
        case MAPPINGS_MODE_TEXT_512x512_B:
            isWide = TRUE;
            break;
    }

    switch (work->colorMode)
    {
        case TILECANVAS_COLORS_16:
            mapping = (work->vramPixels - work->vramCharacters) / TILE_BYTES_16;
            break;

        case TILECANVAS_COLORS_256:
            mapping = (work->vramPixels - work->vramCharacters) / TILE_BYTES_256;
            break;

        default:
            return;
    }
    mapping |= paletteRow << MAPPING_PALETTE_SHIFT;

    u8 *vramMappings = GetBackgroundVRAM(work) + work->vramMappings;

    s32 endX = work->startX + work->sizeX;
    s32 endY = work->startY + work->sizeY;
    for (s32 y = work->startY; y < endY; y++)
    {
        for (s32 x = work->startX; x < endX; x++)
        {
            u8 *dest = vramMappings + sizeof(u16) * ((x % SCREEN_BLOCK_TILES) + SCREEN_BLOCK_TILES * (y % SCREEN_BLOCK_TILES));

            // the blocks go from left to right and then down
            if (y >= SCREEN_BLOCK_TILES)
                dest += isWide ? 2 * SCREEN_BLOCK_SIZE : SCREEN_BLOCK_SIZE;
            if (x >= SCREEN_BLOCK_TILES)
                dest += SCREEN_BLOCK_SIZE;

            *(u16 *)dest = mapping++;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #0xc
	add r3, sp, #4
	mov r6, r0
	str r3, [sp]
	ldrh r7, [r6, #0x10]
	ldr r0, [r6, #4]
	mov r5, r1
	add r2, sp, #8
	and r1, r7, #0xff
	bl GetVRAMTileConfig
	ldr r0, [sp, #8]
	cmp r0, #0xd
	bgt _020566F4
	bge _02056718
	cmp r0, #3
	bgt _020566E8
	cmp r0, #0
	addge pc, pc, r0, lsl #2
	b _0205671C
_020566D8:
	b _02056710
	b _02056718
	b _02056710
	b _02056718
_020566E8:
	cmp r0, #0xc
	beq _02056710
	b _0205671C
_020566F4:
	cmp r0, #0xe
	bgt _02056704
	beq _02056710
	b _0205671C
_02056704:
	cmp r0, #0xf
	beq _02056718
	b _0205671C
_02056710:
	mov r4, #0
	b _0205671C
_02056718:
	mov r4, #1
_0205671C:
	ldr r0, [r6, #0x1c]
	cmp r0, #0
	beq _02056738
	cmp r0, #1
	beq _02056750
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, pc}
_02056738:
	ldr r1, [r6, #0x20]
	ldr r0, [r6, #0x28]
	sub r0, r1, r0
	mov r0, r0, lsl #0xb
	mov r0, r0, lsr #0x10
	b _02056764
_02056750:
	ldr r1, [r6, #0x20]
	ldr r0, [r6, #0x28]
	sub r0, r1, r0
	mov r0, r0, lsl #0xa
	mov r0, r0, lsr #0x10
_02056764:
	orr r0, r0, r5, lsl #12
	strh r0, [sp, #4]
	ldr r0, [r6, #4]
	ldrh lr, [r6, #0xa]
	cmp r0, #0
	ldrh r0, [r6, #0xe]
	moveq r5, #0x6000000
	ldr r7, [r6, #0x24]
	movne r5, #0x6200000
	add r3, lr, r0
	cmp lr, r3
	ldrh r1, [r6, #8]
	ldrh r2, [r6, #0xc]
	add r5, r5, r7
	addge sp, sp, #0xc
	add r2, r1, r2
	ldmgeia sp!, {r4, r5, r6, r7, r8, r9, pc}
	mov r7, #0x400
	mov r8, #0x800
_020567B0:
	mov ip, r1
	cmp r1, r2
	bge _02056810
	mov r0, lr, lsl #0x1b
_020567C0:
	mov r6, ip, lsl #0x1b
	mov r6, r6, lsr #0x1a
	add r6, r6, r0, lsr #21
	cmp lr, #0x20
	add r9, r5, r6
	blt _020567E8
	cmp r4, #0
	movne r6, r8
	moveq r6, r7
	add r9, r9, r6, lsl #1
_020567E8:
	ldrh r6, [sp, #4]
	cmp ip, #0x20
	addge r9, r9, #0x800
	strh r6, [r9]
	ldrh r6, [sp, #4]
	add ip, ip, #1
	cmp ip, r2
	add r6, r6, #1
	strh r6, [sp, #4]
	blt _020567C0
_02056810:
	add lr, lr, #1
	cmp lr, r3
	blt _020567B0
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

NONMATCH_FUNC u16 TileCanvas__GetSizeX(TileCanvas *work)
{
#ifdef NON_MATCHING
    return work->sizeX;
#else
    // clang-format off
	ldrh r0, [r0, #0xc]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC u16 TileCanvas__GetSizeY(TileCanvas *work)
{
#ifdef NON_MATCHING
    return work->sizeY;
#else
    // clang-format off
	ldrh r0, [r0, #0xe]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void *TileCanvas__GetPixels(TileCanvas *work)
{
#ifdef NON_MATCHING
    return work->pixelBuffer;
#else
    // clang-format off
	ldr r0, [r0, #0x2c]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void TileCanvas__Clear(TileCanvas *work)
{
#ifdef NON_MATCHING
    u32 pixels = TileCanvas__GetClearPixels(work);

    MIi_CpuClearFast(pixels, work->pixelBuffer, work->sizeY * (GetTileBytes(work) * work->sizeX));

    TileCanvas__MarkDirty(work, 0, 0, work->sizeX - 1, work->sizeY - 1);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	bl TileCanvas__GetClearPixels
	ldr r1, [r4, #0x1c]
	ldrh r2, [r4, #0xc]
	cmp r1, #0
	moveq ip, #0x20
	movne ip, #0x40
	mul r2, ip, r2
	ldrh r3, [r4, #0xe]
	ldr r1, [r4, #0x2c]
	mul r2, r3, r2
	bl MIi_CpuClearFast
	ldrh r2, [r4, #0xe]
	mov r1, #0
	mov r0, r4
	sub r2, r2, #1
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	str r2, [sp]
	ldrh r3, [r4, #0xc]
	mov r2, r1
	sub r3, r3, #1
	mov r3, r3, lsl #0x10
	mov r3, r3, lsr #0x10
	bl TileCanvas__MarkDirty
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Clears from the tile (left, top) to the tile (right, bottom), both included.
NONMATCH_FUNC void TileCanvas__ClearRect(TileCanvas *work, u16 left, u16 top, u16 right, u16 bottom)
{
#ifdef NON_MATCHING
    u32 pixels    = TileCanvas__GetClearPixels(work);
    u32 tileBytes = GetTileBytes(work);
    u32 rowBytes  = tileBytes * work->sizeX;
    u32 rectBytes = tileBytes * (right - left + 1);

    for (s32 y = top; y <= bottom; y++)
    {
        MIi_CpuClearFast(pixels, (u8 *)work->pixelBuffer + rowBytes * y + tileBytes * left, rectBytes);
    }

    TileCanvas__MarkDirty(work, left, top, right, bottom);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0xc
	str r2, [sp, #4]
	mov r10, r0
	str r3, [sp, #8]
	mov r11, r1
	bl TileCanvas__GetClearPixels
	ldr r1, [r10, #0x1c]
	ldrh r2, [r10, #0xc]
	cmp r1, #0
	ldr r1, [sp, #8]
	mov r4, r0
	moveq r0, #0x20
	sub r1, r1, r11
	movne r0, #0x40
	add r1, r1, #1
	ldrh r9, [sp, #0x30]
	mul r5, r0, r2
	mul r6, r0, r1
	ldr r7, [sp, #4]
	mov r1, r7
	cmp r1, r9
	bgt _02056934
	mul r8, r0, r11
_02056910:
	ldr r1, [r10, #0x2c]
	mov r0, r4
	mla r1, r5, r7, r1
	mov r2, r6
	add r1, r1, r8
	bl MIi_CpuClearFast
	add r7, r7, #1
	cmp r7, r9
	ble _02056910
_02056934:
	ldrh r4, [sp, #0x30]
	ldr r2, [sp, #4]
	ldr r3, [sp, #8]
	mov r0, r10
	mov r1, r11
	str r4, [sp]
	bl TileCanvas__MarkDirty
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Adds a rect, with its last tiles included, to what has to be uploaded.
NONMATCH_FUNC void TileCanvas__MarkDirty(TileCanvas *work, u16 left, u16 top, u16 right, u16 bottom)
{
#ifdef NON_MATCHING
    if (work->dirtyLeft == TILECANVAS_NOT_DIRTY)
    {
        // 'isStored' isn't cleared here, so after an upload the first change is stored only if a second one follows
        work->dirtyLeft   = left;
        work->dirtyRight  = right;
        work->dirtyTop    = top;
        work->dirtyBottom = bottom;
        return;
    }

    if (left < work->dirtyLeft)
        work->dirtyLeft = left;

    if (right > work->dirtyRight)
        work->dirtyRight = right;

    if (top < work->dirtyTop)
        work->dirtyTop = top;

    if (bottom > work->dirtyBottom)
        work->dirtyBottom = bottom;

    work->isStored = FALSE;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldrh lr, [r0, #0x14]
	ldr ip, =0x0000FFFF
	cmp lr, ip
	bne _02056984
	strh r1, [r0, #0x14]
	strh r3, [r0, #0x18]
	ldrh r1, [sp, #8]
	strh r2, [r0, #0x16]
	strh r1, [r0, #0x1a]
	ldmia sp!, {r3, pc}
_02056984:
	cmp r1, lr
	strloh r1, [r0, #0x14]
	ldrh r1, [r0, #0x18]
	cmp r3, r1
	strhih r3, [r0, #0x18]
	ldrh r1, [r0, #0x16]
	cmp r2, r1
	strloh r2, [r0, #0x16]
	ldrh r2, [sp, #8]
	ldrh r1, [r0, #0x1a]
	cmp r2, r1
	strhih r2, [r0, #0x1a]
	mov r1, #0
	strb r1, [r0, #0x13]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Writes the tiles that changed from the data cache to memory, where the DMA reads them.
NONMATCH_FUNC void TileCanvas__StoreDirty(TileCanvas *work)
{
#ifdef NON_MATCHING
    if (work->dirtyLeft == TILECANVAS_NOT_DIRTY || work->isStored == TRUE)
        return;

    u32 tileBytes = GetTileBytes(work);
    u32 rowBytes  = tileBytes * work->sizeX;
    u32 rectBytes = tileBytes * (work->dirtyRight - work->dirtyLeft + 1);

    for (s32 y = work->dirtyTop; y <= work->dirtyBottom; y++)
    {
        DC_StoreRange((u8 *)work->pixelBuffer + rowBytes * y + tileBytes * work->dirtyLeft, rectBytes);
    }

    work->isStored = TRUE;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r8, r0
	ldrh r1, [r8, #0x14]
	ldr r0, =0x0000FFFF
	cmp r1, r0
	ldrneb r0, [r8, #0x13]
	cmpne r0, #1
	ldmeqia sp!, {r4, r5, r6, r7, r8, pc}
	ldr r0, [r8, #0x1c]
	ldrh r2, [r8, #0xc]
	cmp r0, #0
	ldrh r0, [r8, #0x18]
	moveq r7, #0x20
	movne r7, #0x40
	sub r0, r0, r1
	add r1, r0, #1
	ldrh r6, [r8, #0x16]
	ldrh r0, [r8, #0x1a]
	mul r4, r7, r2
	mul r5, r7, r1
	cmp r6, r0
	bgt _02056A48
_02056A1C:
	ldrh r0, [r8, #0x14]
	ldr r2, [r8, #0x2c]
	mov r1, r5
	mul r0, r7, r0
	mla r0, r4, r6, r0
	add r0, r2, r0
	bl DC_StoreRange
	ldrh r0, [r8, #0x1a]
	add r6, r6, #1
	cmp r6, r0
	ble _02056A1C
_02056A48:
	mov r0, #1
	strb r0, [r8, #0x13]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void TileCanvas__StoreAll(TileCanvas *work)
{
#ifdef NON_MATCHING
    DC_StoreRange(work->pixelBuffer, work->sizeY * (GetTileBytes(work) * work->sizeX));
    work->isStored = TRUE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x1c]
	ldrh r1, [r4, #0xc]
	cmp r0, #0
	moveq r3, #0x20
	movne r3, #0x40
	mul r1, r3, r1
	ldrh r2, [r4, #0xe]
	ldr r0, [r4, #0x2c]
	mul r1, r2, r1
	bl DC_StoreRange
	mov r0, #1
	strb r0, [r4, #0x13]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Sends to VRAM the tiles that changed.
NONMATCH_FUNC void TileCanvas__UploadDirty(TileCanvas *work)
{
#ifdef NON_MATCHING
    if (work->dirtyLeft == TILECANVAS_NOT_DIRTY)
        return;

    if (!work->isStored)
        TileCanvas__StoreDirty(work);

    u32 tileBytes = GetTileBytes(work);
    u32 rowBytes  = tileBytes * work->sizeX;
    u32 rectBytes = tileBytes * (work->dirtyRight - work->dirtyLeft + 1);
    u8 *vram      = GetBackgroundVRAM(work) + work->vramPixels;

    for (s32 y = work->dirtyTop; y <= work->dirtyBottom; y++)
    {
        u32 offset = rowBytes * y + tileBytes * work->dirtyLeft;

        if ((work->flags & TILECANVAS_FLAG_UPLOAD_NOW) != 0)
            LoadUncompressedPixels((u8 *)work->pixelBuffer + offset, rectBytes, PIXEL_MODE_SPRITE, vram + offset);
        else
            QueueUncompressedPixels((u8 *)work->pixelBuffer + offset, rectBytes, PIXEL_MODE_SPRITE, vram + offset);
    }

    ClearDirtyRect(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	mov r10, r0
	ldrh r2, [r10, #0x14]
	ldr r1, =0x0000FFFF
	cmp r2, r1
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldrb r1, [r10, #0x13]
	cmp r1, #0
	bne _02056ABC
	bl TileCanvas__StoreDirty
_02056ABC:
	ldrh r2, [r10, #0x18]
	ldrh r1, [r10, #0x14]
	ldr r0, [r10, #0x1c]
	ldrh r3, [r10, #0xc]
	cmp r0, #0
	moveq r9, #0x20
	sub r1, r2, r1
	movne r9, #0x40
	ldr r0, [r10, #4]
	add r1, r1, #1
	cmp r0, #0
	mul r6, r9, r1
	moveq r7, #0x6000000
	mul r5, r9, r3
	ldrh r8, [r10, #0x16]
	ldrh r0, [r10, #0x1a]
	movne r7, #0x6200000
	ldr r1, [r10, #0x20]
	cmp r8, r0
	add r7, r7, r1
	bgt _02056B6C
	mov r11, #0
	mov r4, r11
_02056B18:
	ldrh r1, [r10, #0x14]
	ldr r0, [r10, #0]
	ldr ip, [r10, #0x2c]
	mul r1, r9, r1
	mla r3, r5, r8, r1
	tst r0, #1
	mov r1, r6
	beq _02056B4C
	add r0, ip, r3
	mov r2, r4
	add r3, r7, r3
	bl LoadUncompressedPixels
	b _02056B5C
_02056B4C:
	add r0, ip, r3
	mov r2, r11
	add r3, r7, r3
	bl QueueUncompressedPixels
_02056B5C:
	ldrh r0, [r10, #0x1a]
	add r8, r8, #1
	cmp r8, r0
	ble _02056B18
_02056B6C:
	ldr r0, =0x0000FFFF
	strh r0, [r10, #0x1a]
	ldrh r0, [r10, #0x1a]
	strh r0, [r10, #0x18]
	strh r0, [r10, #0x16]
	strh r0, [r10, #0x14]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Sends the whole canvas to VRAM.
NONMATCH_FUNC void TileCanvas__UploadAll(TileCanvas *work)
{
#ifdef NON_MATCHING
    TileCanvas__StoreAll(work);

    u32 size = work->sizeY * (GetTileBytes(work) * work->sizeX);
    u8 *vram = GetBackgroundVRAM(work) + work->vramPixels;

    if ((work->flags & TILECANVAS_FLAG_UPLOAD_NOW) != 0)
        LoadUncompressedPixels(work->pixelBuffer, size, PIXEL_MODE_SPRITE, vram);
    else
        QueueUncompressedPixels(work->pixelBuffer, size, PIXEL_MODE_SPRITE, vram);

    ClearDirtyRect(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl TileCanvas__StoreAll
	ldr r0, [r4, #0x1c]
	ldrh r1, [r4, #0xc]
	cmp r0, #0
	moveq r3, #0x20
	movne r3, #0x40
	mul r1, r3, r1
	ldrh r2, [r4, #0xe]
	ldr r0, [r4, #4]
	cmp r0, #0
	mul r1, r2, r1
	moveq r3, #0x6000000
	ldr r0, [r4, #0]
	movne r3, #0x6200000
	tst r0, #1
	ldr r2, [r4, #0x20]
	ldr r0, [r4, #0x2c]
	beq _02056BEC
	add r3, r2, r3
	mov r2, #0
	bl LoadUncompressedPixels
	b _02056BF8
_02056BEC:
	add r3, r2, r3
	mov r2, #0
	bl QueueUncompressedPixels
_02056BF8:
	ldr r0, =0x0000FFFF
	strh r0, [r4, #0x1a]
	ldrh r0, [r4, #0x1a]
	strh r0, [r4, #0x18]
	strh r0, [r4, #0x16]
	strh r0, [r4, #0x14]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// A word of pixels of the clear color.
NONMATCH_FUNC u32 TileCanvas__GetClearPixels(TileCanvas *work)
{
#ifdef NON_MATCHING
    u32 pixels;

    switch (work->colorMode)
    {
        case TILECANVAS_COLORS_16:
            pixels = work->clearColor;
            pixels |= pixels << 4;
            pixels |= pixels << 8;
            pixels |= pixels << 16;
            return pixels;

        case TILECANVAS_COLORS_256:
            pixels = work->clearColor;
            pixels |= pixels << 8;
            pixels |= pixels << 16;
            return pixels;
    }

    return 0;
#else
    // clang-format off
	ldr r1, [r0, #0x1c]
	cmp r1, #0
	beq _02056C30
	cmp r1, #1
	beq _02056C44
	b _02056C54
_02056C30:
	ldrb r0, [r0, #0x12]
	orr r0, r0, r0, lsl #4
	orr r0, r0, r0, lsl #8
	orr r0, r0, r0, lsl #16
	bx lr
_02056C44:
	ldrb r0, [r0, #0x12]
	orr r0, r0, r0, lsl #8
	orr r0, r0, r0, lsl #16
	bx lr
_02056C54:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
