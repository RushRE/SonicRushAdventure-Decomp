#include <game/text/fontAnimator.h>
#include <game/graphics/mappingsQueue.h>
#include <game/graphics/oamSystem.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/pixelsQueue.h>
#include <game/graphics/swapBuffer3D.h>
#include <game/system/allocator.h>

// --------------------
// CONSTANTS
// --------------------

// the hardware's units for the addresses in VRAM of a background's characters
#define VRAM_CHARACTER_UNIT 0x4000
#define VRAM_BASE_UNIT      0x10000

#define FONTANIMATOR_TILE_BYTES 0x20 // 8 x 8 pixels of 4 bits

#define FONTANIMATOR_CELL_SHIFT_X 2 // a cell is of 4 x 2 tiles
#define FONTANIMATOR_CELL_SHIFT_Y 1
#define FONTANIMATOR_CELL_TILES_X (1 << FONTANIMATOR_CELL_SHIFT_X)
#define FONTANIMATOR_CELL_TILES_Y (1 << FONTANIMATOR_CELL_SHIFT_Y)
#define FONTANIMATOR_CELL_TILES   (FONTANIMATOR_CELL_TILES_X * FONTANIMATOR_CELL_TILES_Y)
#define FONTANIMATOR_CELL_BYTES   (FONTANIMATOR_CELL_TILES * FONTANIMATOR_TILE_BYTES)
#define FONTANIMATOR_CELL_WIDTH   TILE_TO_PIXEL(FONTANIMATOR_CELL_TILES_X)
#define FONTANIMATOR_CELL_HEIGHT  TILE_TO_PIXEL(FONTANIMATOR_CELL_TILES_Y)

#define FONTANIMATOR_NO_PALETTE      10 // not one of FontAnimator__Palettes
#define FONTANIMATOR_DEFAULT_PALETTE 1

#define FONTANIMATOR_PALETTE_COLORS     4                                           // colors of each palette
#define FONTANIMATOR_PALETTE_ROW_COLORS 16                                          // colors of a palette row of the hardware
#define FONTANIMATOR_FIRST_COLOR        1                                           // color 0 of a row isn't drawn
#define FONTANIMATOR_EXTRA_COLOR_OFFSET 5                                           // a text in another palette has it in the colors that follow
#define FONTANIMATOR_SPRITE_ATTR0       (GX_OAM_SHAPE_32x16 & 0xFFFF)               // the shape is in the first half of the attributes
#define FONTANIMATOR_SPRITE_ATTR1       ((u32)GX_OAM_SHAPE_32x16 >> 16)             // and the size in the second
#define FONTANIMATOR_OAM_X_MASK         (GX_OAM_ATTR01_X_MASK >> GX_OAM_ATTR01_X_SHIFT)

// --------------------
// ENUMS
// --------------------

// The commands a text can have for the FontAnimator. The others are for its callback.
enum FontAnimatorCommand_
{
    FONTANIMATOR_COMMAND_FIRST_PALETTE = 3, // this one and the ones after change to the palettes from FONTANIMATOR_COMMAND_PALETTE on
    FONTANIMATOR_COMMAND_LAST_PALETTE  = 8,
    FONTANIMATOR_COMMAND_OWN_PALETTE   = 9, // back to the text's own
};

#define FONTANIMATOR_COMMAND_PALETTE 2

// --------------------
// VARIABLES
// --------------------

const GXRgb FontAnimator__Palettes[FONTANIMATOR_PALETTE_COUNT][4] = {
    { 0x3E74, 0x1D4C, 0, 0 }, { 0x6BFF, 0x1A34, 0, 0 }, { 0x209F, 0x17, 0, 0 },   { 0x3E0, 0x3E0, 0, 0 },      { 0x7C00, 0x7C00, 0, 0 },
    { 0x7F40, 0x5E00, 0, 0 }, { 0x7DFF, 0x4013, 0, 0 }, { 0x3FF, 0x234, 0, 0 },   { 0x9, 0x2613, 0x533A, 0 },
};

// --------------------
// INLINE FUNCTIONS
// --------------------

// How the engine's sprites say where their pixels are: the bytes from one sprite name to the next.
RUSH_INLINE GXOBJVRamModeChar GetSpriteNameMode(BOOL useEngineB)
{
    return useEngineB == GRAPHICS_ENGINE_A ? GX_GetOBJVRamModeChar() : GXS_GetOBJVRamModeChar();
}

// The VRAM for the sprites that show all the text.
RUSH_INLINE VRAMPixelKey AllocTextSprites(FontAnimator *work, BOOL useEngineB)
{
    u32 size = work->alignedSizeX * work->alignedSizeY;

    switch (GetSpriteNameMode(useEngineB))
    {
        case GX_OBJVRAMMODE_CHAR_1D_32K:
            break;

        case GX_OBJVRAMMODE_CHAR_1D_64K:
            size >>= 1;
            break;

        case GX_OBJVRAMMODE_CHAR_1D_128K:
            size >>= 2;
            break;

        case GX_OBJVRAMMODE_CHAR_1D_256K:
            size >>= 3;
            break;
    }

    return VRAMSystem__AllocSpriteVram(useEngineB, size);
}

// What both kinds of text have in common.
RUSH_INLINE void SetupText(FontAnimator *work, FontWindow *window, u32 flags, u16 startX, u16 startY, u16 sizeX, u16 sizeY)
{
    FontAnimator__Release(work);
    FontAnimatorCore__LoadFont(&work->base, window);

    work->flags        = flags;
    work->alignedSizeX = (sizeX + (FONTANIMATOR_CELL_TILES_X - 1)) & ~(FONTANIMATOR_CELL_TILES_X - 1);
    work->alignedSizeY = (sizeY + (FONTANIMATOR_CELL_TILES_Y - 1)) & ~(FONTANIMATOR_CELL_TILES_Y - 1);
    work->startX       = startX;
    work->startY       = startY;
    work->sizeX        = sizeX;
    work->sizeY        = sizeY;
    work->cellShiftX   = FONTANIMATOR_CELL_SHIFT_X;
    work->cellShiftY   = FONTANIMATOR_CELL_SHIFT_Y;
    FontRect__Init(&work->changedRect);
    work->paletteID = FONTANIMATOR_DEFAULT_PALETTE;

    u32 pixelSize = work->alignedSizeX * work->alignedSizeY * FONTANIMATOR_TILE_BYTES;
    work->pixels  = HeapAllocHead(HEAP_USER, pixelSize);
    MI_CpuClearFast(work->pixels, pixelSize);

    MessageController__SetFont(&work->msgControl, FontWindow__GetFont(window));
    MessageController__Setup(&work->msgControl, work->pixels, work->alignedSizeX, work->alignedSizeY, work->cellShiftX, work->cellShiftY, FALSE);
    work->field_98 = 0;
}

// Copies to VRAM the cells that 'rect' touches.
RUSH_INLINE void StoreCells(FontAnimator *work, u8 **vramPixels, FontAnimatorFlags flags, FontRect *rect, u8 *pixels)
{
    if ((flags & FONTANIMATOR_FLAG_DISABLE_PIXELS) != 0 || rect == NULL)
        return;

    u16 firstColumn = rect->left / FONTANIMATOR_CELL_WIDTH;
    u16 lastColumn  = (rect->right + (FONTANIMATOR_CELL_WIDTH - 1)) / FONTANIMATOR_CELL_WIDTH;
    u16 firstRow    = rect->top / FONTANIMATOR_CELL_HEIGHT;
    u16 lastRow     = (rect->bottom + (FONTANIMATOR_CELL_HEIGHT - 1)) / FONTANIMATOR_CELL_HEIGHT;
    s32 size        = (lastColumn - firstColumn) * FONTANIMATOR_CELL_BYTES;

    for (u16 row = firstRow; row < lastRow; row++)
    {
        s32 offset = ((work->alignedSizeX >> FONTANIMATOR_CELL_SHIFT_X) * row + firstColumn) * FONTANIMATOR_CELL_BYTES;
        u8 *vram   = *vramPixels + offset;

        DC_StoreRange(pixels + offset, size);
        if ((flags & FONTANIMATOR_FLAG_LOAD_PIXELS) != 0)
            LoadUncompressedPixels(pixels + offset, size, PIXEL_MODE_SPRITE, vram);
        else
            QueueUncompressedPixels(pixels + offset, size, PIXEL_MODE_SPRITE, vram);
    }
}

// Copies a palette to a background's or a sprite's colors, from 'firstColor' of a row on.
RUSH_INLINE void StorePalette(u32 paletteID, size_t vramPalette, u32 paletteRow, u32 firstColor, FontAnimatorFlags flags)
{
    vramPalette += (paletteRow * FONTANIMATOR_PALETTE_ROW_COLORS + firstColor) * sizeof(GXRgb);

    if ((flags & FONTANIMATOR_FLAG_LOAD_PALETTE) != 0)
        LoadUncompressedPalette((void *)FontAnimator__Palettes[paletteID], FONTANIMATOR_PALETTE_COLORS, PALETTE_MODE_SPRITE, vramPalette);
    else
        QueueUncompressedPalette((void *)FontAnimator__Palettes[paletteID], FONTANIMATOR_PALETTE_COLORS, PALETTE_MODE_SPRITE, vramPalette);
}

RUSH_INLINE size_t GetBackgroundPalettes(BOOL useEngineB)
{
    return useEngineB == GRAPHICS_ENGINE_A ? HW_BG_PLTT : HW_DB_BG_PLTT;
}

RUSH_INLINE size_t GetSpritePalettes(BOOL useEngineB)
{
    return useEngineB == GRAPHICS_ENGINE_A ? HW_OBJ_PLTT : HW_DB_OBJ_PLTT;
}

// --------------------
// FUNCTIONS
// --------------------

NONMATCH_FUNC void FontAnimator__Init(FontAnimator *work)
{
#ifdef NON_MATCHING
    FontAnimatorCore__Init(&work->base);

    work->flags     = FONTANIMATOR_FLAG_NONE;
    work->startX    = 0;
    work->startY    = 0;
    work->sizeX     = 0;
    work->sizeY     = 0;
    work->paletteID = FONTANIMATOR_NO_PALETTE;
    MessageController__Init(&work->msgControl);
    work->pixels          = NULL;
    work->field_98        = 0;
    work->targetType      = FONTTARGET_NONE;
    work->callback        = NULL;
    work->callbackContext = NULL;
    work->copyList        = NULL;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl FontAnimatorCore__Init
	mov r0, #0
	str r0, [r4, #8]
	strh r0, [r4, #0xc]
	strh r0, [r4, #0xe]
	strh r0, [r4, #0x10]
	strh r0, [r4, #0x12]
	mov r1, #0xa
	add r0, r4, #0x20
	str r1, [r4, #0x1c]
	bl MessageController__Init
	mov r1, #0
	str r1, [r4, #0x94]
	str r1, [r4, #0x98]
	mov r0, #3
	str r0, [r4, #0xa4]
	str r1, [r4, #0xb8]
	str r1, [r4, #0xbc]
	str r1, [r4, #0xc0]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Shows the text on a background, with its characters from 'startTile' on. Returns how many it takes.
NONMATCH_FUNC u16 FontAnimator__LoadFont1(FontAnimator *work, struct FontWindow_ *window, u32 flags, u16 startX, u16 startY, u16 sizeX, u16 sizeY, BOOL useEngineB, u8 backgroundID,
                            u8 paletteRow, u32 startTile)
{
#ifdef NON_MATCHING
    u16 characterBase;
    u16 characterBlock;

    SetupText(work, window, flags, startX, startY, sizeX, sizeY);

    work->targetType                     = FONTTARGET_BACKGROUND;
    work->target.background.useEngineB   = useEngineB;
    work->target.background.backgroundID = backgroundID;
    work->target.background.paletteRow   = paletteRow;

    GetVRAMCharacterConfig(useEngineB, backgroundID, &characterBase, &characterBlock);
    work->target.background.vramPixels = (u8 *)(useEngineB == GRAPHICS_ENGINE_A ? VRAM_BG : VRAM_DB_BG) + characterBlock * VRAM_CHARACTER_UNIT + characterBase * VRAM_BASE_UNIT
                                         + startTile * FONTANIMATOR_TILE_BYTES;

    work->target.background.mappings = HeapAllocHead(HEAP_USER, work->sizeX * work->sizeY * sizeof(u16));

    // the characters go cell by cell, as the pixels do; the ones past what was asked for have no mapping
    u16 mapping = startTile | (paletteRow << GX_SCRFMT_TEXT_COLORPLTT_SHIFT);
    for (s32 y = 0; y < work->sizeY; y += FONTANIMATOR_CELL_TILES_Y)
    {
        for (s32 x = 0; x < work->sizeX; x += FONTANIMATOR_CELL_TILES_X)
        {
            for (s32 cellY = 0; cellY < FONTANIMATOR_CELL_TILES_Y; cellY++)
            {
                for (s32 cellX = 0; cellX < FONTANIMATOR_CELL_TILES_X; cellX++)
                {
                    if (x + cellX < work->sizeX && y + cellY < work->sizeY)
                        work->target.background.mappings[work->sizeX * (y + cellY) + x + cellX] = mapping;

                    mapping++;
                }
            }
        }
    }

    MessageController__SetCallback(&work->msgControl, FontAnimator__OnMessageCommand, work);

    return work->alignedSizeX * work->alignedSizeY;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	sub sp, sp, #0x10
	mov r4, r0
	mov r6, r1
	mov r7, r2
	mov r5, r3
	bl FontAnimator__Release
	mov r0, r4
	mov r1, r6
	bl FontAnimatorCore__LoadFont
	ldrh r3, [sp, #0x34]
	ldrh r1, [sp, #0x38]
	str r7, [r4, #8]
	add r2, r3, #3
	bic r2, r2, #3
	strh r2, [r4, #0x14]
	add r2, r1, #1
	bic r2, r2, #1
	strh r2, [r4, #0x16]
	ldrh r0, [sp, #0x30]
	strh r5, [r4, #0xc]
	strh r0, [r4, #0xe]
	strh r3, [r4, #0x10]
	strh r1, [r4, #0x12]
	mov r0, #2
	strh r0, [r4, #0x18]
	mov r0, #1
	strh r0, [r4, #0x1a]
	add r0, r4, #0x9c
	bl FontRect__Init
	mov r0, #1
	str r0, [r4, #0x1c]
	ldrh r1, [r4, #0x14]
	ldrh r0, [r4, #0x16]
	mul r0, r1, r0
	mov r5, r0, lsl #5
	mov r0, r5
	bl _AllocHeadHEAP_USER
	str r0, [r4, #0x94]
	ldr r1, [r4, #0x94]
	mov r2, r5
	mov r0, #0
	bl MIi_CpuClearFast
	mov r0, r6
	bl FontWindow__GetFont
	mov r1, r0
	add r0, r4, #0x20
	bl MessageController__SetFont
	ldrh r2, [r4, #0x18]
	mov r1, #0
	add r0, r4, #0x20
	str r2, [sp]
	ldrh r2, [r4, #0x1a]
	str r2, [sp, #4]
	str r1, [sp, #8]
	ldrh r2, [r4, #0x14]
	ldrh r3, [r4, #0x16]
	ldr r1, [r4, #0x94]
	bl MessageController__Setup
	mov r0, #0
	str r0, [r4, #0x98]
	str r0, [r4, #0xa4]
	ldr r0, [sp, #0x3c]
	ldrb r1, [sp, #0x40]
	str r0, [r4, #0xa8]
	ldrb r3, [sp, #0x44]
	strb r1, [r4, #0xac]
	add r2, sp, #0xe
	strb r3, [r4, #0xad]
	add r3, sp, #0xc
	bl GetVRAMCharacterConfig
	ldr r0, [sp, #0x3c]
	ldrh r1, [sp, #0xc]
	cmp r0, #0
	ldrh r2, [sp, #0xe]
	mov r0, r1, lsl #0xe
	add r0, r0, r2, lsl #16
	addeq r1, r0, #0x6000000
	addne r1, r0, #0x6200000
	ldr r0, [sp, #0x48]
	add r0, r1, r0, lsl #5
	str r0, [r4, #0xb0]
	ldrh r1, [r4, #0x10]
	ldrh r0, [r4, #0x12]
	mul r0, r1, r0
	mov r0, r0, lsl #1
	bl _AllocHeadHEAP_USER
	str r0, [r4, #0xb4]
	ldrh r0, [r4, #0x12]
	ldrb r1, [sp, #0x44]
	ldr r2, [sp, #0x48]
	cmp r0, #0
	orr r0, r2, r1, lsl #12
	mov r0, r0, lsl #0x10
	mov r8, r0, lsr #0x10
	mov r5, #0
	ble _020586C0
	mov r2, r5
	mov r3, r5
	mov ip, r5
_02058630:
	ldrh r0, [r4, #0x10]
	mov lr, ip
	cmp r0, #0
	ble _020586B0
_02058640:
	mov r7, r3
_02058644:
	mov r6, r2
	add r9, r5, r7
_0205864C:
	ldrh r1, [r4, #0x10]
	add r0, lr, r6
	cmp r0, r1
	ldrlth r0, [r4, #0x12]
	cmplt r9, r0
	bge _0205867C
	mul r0, r1, r9
	ldr r10, [r4, #0xb4]
	mov r1, r6, lsl #1
	add r10, r10, lr, lsl #1
	add r0, r10, r0, lsl #1
	strh r8, [r1, r0]
_0205867C:
	add r0, r8, #1
	mov r0, r0, lsl #0x10
	add r6, r6, #1
	cmp r6, #4
	mov r8, r0, lsr #0x10
	blt _0205864C
	add r7, r7, #1
	cmp r7, #2
	blt _02058644
	ldrh r0, [r4, #0x10]
	add lr, lr, #4
	cmp lr, r0
	blt _02058640
_020586B0:
	ldrh r0, [r4, #0x12]
	add r5, r5, #2
	cmp r5, r0
	blt _02058630
_020586C0:
	ldr r1, =FontAnimator__OnMessageCommand
	mov r2, r4
	add r0, r4, #0x20
	bl MessageController__SetCallback
	ldrh r1, [r4, #0x14]
	ldrh r0, [r4, #0x16]
	mul r0, r1, r0
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	add sp, sp, #0x10
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Shows the text on sprites, one for each cell.
NONMATCH_FUNC void FontAnimator__LoadFont2(FontAnimator *work, struct FontWindow_ *window, u32 flags, u16 startX, u16 startY, u16 sizeX, u16 sizeY, BOOL useEngineB, u8 oamPriority,
                             u8 oamOrder, u8 paletteRow)
{
#ifdef NON_MATCHING
    SetupText(work, window, flags, startX, startY, sizeX, sizeY);

    work->targetType                = FONTTARGET_SPRITE;
    work->target.sprite.useEngineB  = useEngineB;
    work->target.sprite.x           = 0;
    work->target.sprite.y           = 0;
    work->target.sprite.oamPriority = oamPriority;
    work->target.sprite.oamOrder    = oamOrder;
    work->target.sprite.paletteRow  = paletteRow;
    work->target.sprite.vramPixels  = AllocTextSprites(work, useEngineB);

    MessageController__SetCallback(&work->msgControl, FontAnimator__OnMessageCommand, work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r6, r0
	mov r5, r1
	mov r7, r2
	mov r4, r3
	bl FontAnimator__Release
	mov r0, r6
	mov r1, r5
	bl FontAnimatorCore__LoadFont
	ldrh r3, [sp, #0x24]
	ldrh r1, [sp, #0x28]
	str r7, [r6, #8]
	add r2, r3, #3
	bic r2, r2, #3
	strh r2, [r6, #0x14]
	add r2, r1, #1
	bic r2, r2, #1
	strh r2, [r6, #0x16]
	ldrh r0, [sp, #0x20]
	strh r4, [r6, #0xc]
	strh r0, [r6, #0xe]
	strh r3, [r6, #0x10]
	strh r1, [r6, #0x12]
	mov r0, #2
	strh r0, [r6, #0x18]
	mov r0, #1
	strh r0, [r6, #0x1a]
	add r0, r6, #0x9c
	bl FontRect__Init
	mov r0, #1
	str r0, [r6, #0x1c]
	ldrh r1, [r6, #0x14]
	ldrh r0, [r6, #0x16]
	mul r0, r1, r0
	mov r4, r0, lsl #5
	mov r0, r4
	bl _AllocHeadHEAP_USER
	str r0, [r6, #0x94]
	ldr r1, [r6, #0x94]
	mov r2, r4
	mov r0, #0
	bl MIi_CpuClearFast
	mov r0, r5
	bl FontWindow__GetFont
	mov r1, r0
	add r0, r6, #0x20
	bl MessageController__SetFont
	ldrh r2, [r6, #0x18]
	mov r1, #0
	add r0, r6, #0x20
	str r2, [sp]
	ldrh r2, [r6, #0x1a]
	str r2, [sp, #4]
	str r1, [sp, #8]
	ldrh r2, [r6, #0x14]
	ldrh r3, [r6, #0x16]
	ldr r1, [r6, #0x94]
	bl MessageController__Setup
	mov r2, #0
	ldr r1, [sp, #0x2c]
	str r2, [r6, #0x98]
	mov r0, #1
	str r0, [r6, #0xa4]
	str r1, [r6, #0xa8]
	strh r2, [r6, #0xac]
	cmp r1, #0
	ldrb r0, [sp, #0x30]
	strh r2, [r6, #0xae]
	ldrb r1, [sp, #0x34]
	strb r0, [r6, #0xb0]
	ldrb r0, [sp, #0x38]
	strb r1, [r6, #0xb1]
	strb r0, [r6, #0xb2]
	ldrh r2, [r6, #0x14]
	ldrh r0, [r6, #0x16]
	mul r1, r2, r0
	ldrne r2, =0x04001000
	ldrne r0, =0x00300010
	ldrne r2, [r2, #0]
	bne _02058840
	mov r0, #0x4000000
	ldr r2, [r0, #0]
	ldr r0, =0x00300010
_02058840:
	and r3, r2, r0
	ldr r2, =0x00100010
	cmp r3, r2
	bgt _0205885C
	bge _02058880
	cmp r3, #0x10
	b _02058884
_0205885C:
	add r0, r2, #0x100000
	cmp r3, r0
	bgt _02058870
	moveq r1, r1, lsr #2
	b _02058884
_02058870:
	add r0, r2, #0x200000
	cmp r3, r0
	moveq r1, r1, lsr #3
	b _02058884
_02058880:
	mov r1, r1, lsr #1
_02058884:
	ldr r0, [sp, #0x2c]
	bl VRAMSystem__AllocSpriteVram
	str r0, [r6, #0xb4]
	ldr r1, =FontAnimator__OnMessageCommand
	mov r2, r6
	add r0, r6, #0x20
	bl MessageController__SetCallback
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__Release(FontAnimator *work)
{
#ifdef NON_MATCHING
    switch (work->targetType)
    {
        case FONTTARGET_BACKGROUND:
            if (work->target.background.mappings != NULL)
            {
                HeapFree(HEAP_USER, work->target.background.mappings);
                work->target.background.mappings = NULL;
            }
            break;

        case FONTTARGET_SPRITE:
            if (work->target.sprite.vramPixels != NULL)
            {
                VRAMSystem__FreeSpriteVram(work->target.sprite.useEngineB, work->target.sprite.vramPixels);
                work->target.sprite.vramPixels = NULL;
            }
            break;
    }

    MessageController__InitFunc(&work->msgControl);

    if (work->pixels != NULL)
    {
        HeapFree(HEAP_USER, work->pixels);
        work->pixels = NULL;
    }

    FontAnimatorCore__Release(&work->base);
    FontAnimator__Init(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0xa4]
	cmp r0, #0
	beq _020588D8
	cmp r0, #1
	beq _020588F4
	b _02058910
_020588D8:
	ldr r0, [r4, #0xb4]
	cmp r0, #0
	beq _02058910
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0xb4]
	b _02058910
_020588F4:
	ldr r1, [r4, #0xb4]
	cmp r1, #0
	beq _02058910
	ldr r0, [r4, #0xa8]
	bl VRAMSystem__FreeSpriteVram
	mov r0, #0
	str r0, [r4, #0xb4]
_02058910:
	add r0, r4, #0x20
	bl MessageController__InitFunc
	ldr r0, [r4, #0x94]
	cmp r0, #0
	beq _02058930
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0x94]
_02058930:
	mov r0, r4
	bl FontAnimatorCore__Release
	mov r0, r4
	bl FontAnimator__Init
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__EnableFlags(FontAnimator *work, u32 flags)
{
#ifdef NON_MATCHING
    work->flags |= flags;
#else
    // clang-format off
	ldr r2, [r0, #8]
	orr r1, r2, r1
	str r1, [r0, #8]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__DisableFlags(FontAnimator *work, u32 flags)
{
#ifdef NON_MATCHING
    work->flags &= ~flags;
#else
    // clang-format off
	ldr r2, [r0, #8]
	mvn r1, r1
	and r1, r2, r1
	str r1, [r0, #8]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__LoadMPCFile(FontAnimator *work, void *file)
{
#ifdef NON_MATCHING
    MessageController__LoadMPCFile(&work->msgControl, file);
#else
    // clang-format off
	ldr ip, =MessageController__LoadMPCFile
	add r0, r0, #0x20
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__SetPaletteID(FontAnimator *work, u32 paletteID)
{
#ifdef NON_MATCHING
    work->paletteID = paletteID;
#else
    // clang-format off
	str r1, [r0, #0x1c]
	bx lr
// clang-format on
#endif
}

// The pixels can be wider than what was asked for, and the lines are placed in what was asked for.
NONMATCH_FUNC void FontAnimator__InitStartPos(FontAnimator *work, s32 alignment, s16 startX)
{
#ifdef NON_MATCHING
    if (work->sizeX < work->alignedSizeX)
    {
        switch (alignment)
        {
            case MESSAGE_ALIGN_CENTER:
                startX -= TILE_TO_PIXEL(work->alignedSizeX - work->sizeX) >> 1;
                break;

            case MESSAGE_ALIGN_RIGHT:
                startX -= TILE_TO_PIXEL(work->alignedSizeX - work->sizeX);
                break;
        }
    }

    MessageController__InitStartPos(&work->msgControl, alignment, startX);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldrh ip, [r0, #0x14]
	ldrh r3, [r0, #0x10]
	cmp r3, ip
	bhs _020589D0
	cmp r1, #1
	beq _020589A8
	cmp r1, #2
	beq _020589C0
	b _020589D0
_020589A8:
	sub r3, ip, r3
	mov r3, r3, lsl #3
	sub r2, r2, r3, asr #1
	mov r2, r2, lsl #0x10
	mov r2, r2, asr #0x10
	b _020589D0
_020589C0:
	sub r3, ip, r3
	sub r2, r2, r3, lsl #3
	mov r2, r2, lsl #0x10
	mov r2, r2, asr #0x10
_020589D0:
	add r0, r0, #0x20
	bl MessageController__InitStartPos
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__AdvanceLine(FontAnimator *work, s16 startY)
{
#ifdef NON_MATCHING
    MessageController__AdvanceLine(&work->msgControl, startY);
#else
    // clang-format off
	ldr ip, =MessageController__AdvanceLine
	add r0, r0, #0x20
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__AdvanceXPos(FontAnimator *work, s16 advance)
{
#ifdef NON_MATCHING
    s16 x;

    MessageController__GetPosition(&work->msgControl, &x, NULL);
    MessageController__SetPosX(&work->msgControl, x + advance);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	mov r4, r1
	add r1, sp, #0
	add r0, r5, #0x20
	mov r2, #0
	bl MessageController__GetPosition
	ldrsh r1, [sp]
	add r0, r5, #0x20
	add r1, r1, r4
	mov r1, r1, lsl #0x10
	mov r1, r1, asr #0x10
	bl MessageController__SetPosX
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__GetMsgPosition(FontAnimator *work, s16 *x, s16 *y)
{
#ifdef NON_MATCHING
    MessageController__GetPosition(&work->msgControl, x, y);
#else
    // clang-format off
	ldr ip, =MessageController__GetPosition
	add r0, r0, #0x20
	bx ip
// clang-format on
#endif
}

// The callback gets the commands of the text that the FontAnimator doesn't know.
NONMATCH_FUNC void FontAnimator__SetCallback(FontAnimator *work, FontCallback callback, void *context)
{
#ifdef NON_MATCHING
    work->callback        = callback;
    work->callbackContext = context;
#else
    // clang-format off
	str r1, [r0, #0xb8]
	str r2, [r0, #0xbc]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__SetMsgSequence(FontAnimator *work, u16 id)
{
#ifdef NON_MATCHING
    MessageController__SetSequence(&work->msgControl, id);
#else
    // clang-format off
	ldr ip, =MessageController__SetSequence
	add r0, r0, #0x20
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC u32 FontAnimator__GetCurrentSequence(FontAnimator *work)
{
#ifdef NON_MATCHING
    return MessageController__GetCurrentSequence(&work->msgControl);
#else
    // clang-format off
	ldr ip, =MessageController__GetCurrentSequence
	add r0, r0, #0x20
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC u32 FontAnimator__GetSequenceDialogCount(FontAnimator *work)
{
#ifdef NON_MATCHING
    return MessageController__GetSequenceDialogCount(&work->msgControl);
#else
    // clang-format off
	ldr ip, =MessageController__GetSequenceDialogCount
	add r0, r0, #0x20
	bx ip
// clang-format on
#endif
}

// 'id' isn't used: the lines are the current dialog's.
NONMATCH_FUNC u32 FontAnimator__GetDialogLineCount(FontAnimator *work, u16 id)
{
#ifdef NON_MATCHING
    return MessageController__GetDialogLineCount(&work->msgControl);
#else
    // clang-format off
	ldr ip, =MessageController__GetDialogLineCount
	add r0, r0, #0x20
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__SetDialog(FontAnimator *work, u16 dialogID)
{
#ifdef NON_MATCHING
    MessageController__SetDialog(&work->msgControl, dialogID);
#else
    // clang-format off
	ldr ip, =MessageController__SetDialog
	add r0, r0, #0x20
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC u32 FontAnimator__GetDialogID(FontAnimator *work)
{
#ifdef NON_MATCHING
    return MessageController__GetDialogID(&work->msgControl);
#else
    // clang-format off
	ldr ip, =MessageController__GetDialogID
	add r0, r0, #0x20
	bx ip
// clang-format on
#endif
}

// Writes the next 'count' characters, or all that is left of the dialog if it is 0.
NONMATCH_FUNC void FontAnimator__LoadCharacters(FontAnimator *work, u16 count)
{
#ifdef NON_MATCHING
    MessageController__LoadCharacters(&work->msgControl, count);
#else
    // clang-format off
	ldr ip, =MessageController__LoadCharacters
	add r0, r0, #0x20
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC BOOL FontAnimator__IsEndOfLine(FontAnimator *work)
{
#ifdef NON_MATCHING
    return MessageController__IsEndOfLine(&work->msgControl);
#else
    // clang-format off
	ldr ip, =MessageController__IsEndOfLine
	add r0, r0, #0x20
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC BOOL FontAnimator__AdvanceDialog(FontAnimator *work)
{
#ifdef NON_MATCHING
    MessageController__AdvanceDialog(&work->msgControl);

    return MessageController__IsLastDialog(&work->msgControl) == FALSE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x20
	bl MessageController__AdvanceDialog
	add r0, r4, #0x20
	bl MessageController__IsLastDialog
	cmp r0, #0
	moveq r0, #1
	movne r0, #0
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC BOOL FontAnimator__IsLastDialog(FontAnimator *work)
{
#ifdef NON_MATCHING
    return MessageController__IsLastDialog(&work->msgControl);
#else
    // clang-format off
	ldr ip, =MessageController__IsLastDialog
	add r0, r0, #0x20
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__ClearPixels(FontAnimator *work)
{
#ifdef NON_MATCHING
    MessageController__ClearPixels(&work->msgControl);
#else
    // clang-format off
	ldr ip, =MessageController__ClearPixels
	add r0, r0, #0x20
	bx ip
// clang-format on
#endif
}

// Shows what has changed since the last call, on the text's own target and on its copies.
NONMATCH_FUNC void FontAnimator__Draw(FontAnimator *work)
{
#ifdef NON_MATCHING
    FontRect changedRect;
    FontRect lineRect;

    BOOL hasChanged = MessageController__HasChangedRect(&work->msgControl);
    BOOL hasLine    = MessageController__HasLineRect(&work->msgControl);
    MessageController__TakeRects(&work->msgControl, &changedRect, &lineRect);

    if (hasChanged)
    {
        if (hasLine)
        {
            changedRect.left   = MATH_MIN(lineRect.left, changedRect.left);
            changedRect.top    = MATH_MIN(lineRect.top, changedRect.top);
            changedRect.right  = MATH_MAX(lineRect.right, changedRect.right);
            changedRect.bottom = MATH_MAX(lineRect.bottom, changedRect.bottom);
        }
    }
    else
    {
        MI_CpuCopy32(&lineRect, &changedRect, sizeof(changedRect));
    }

    FontRect *rect = (hasChanged || hasLine) ? &changedRect : NULL;

    FontRect__Union(&work->changedRect, rect, &work->changedRect);
    if ((work->flags & FONTANIMATOR_FLAG_DISABLE_DRAW) == 0)
    {
        FontRect *changed = FontRect__IsEmpty(&work->changedRect) ? NULL : &work->changedRect;

        switch (work->targetType)
        {
            case FONTTARGET_BACKGROUND:
                FontAnimator__DrawBackground(work, &work->target, work->flags, changed, work->pixels);
                break;

            case FONTTARGET_SPRITE:
                FontAnimator__DrawSprites(work, &work->target, work->flags, changed, work->pixels, work->startX, work->startY);
                break;
        }

        FontRect__Init(&work->changedRect);
    }

    for (FontSpriteCopy *copy = work->copyList; copy != NULL; copy = copy->next)
    {
        FontRect__Union(&copy->changedRect, rect, &copy->changedRect);
        if ((copy->flags & FONTANIMATOR_FLAG_DISABLE_DRAW) == 0)
        {
            FontRect *changed = FontRect__IsEmpty(&copy->changedRect) ? NULL : &copy->changedRect;

            switch (copy->targetType)
            {
                case FONTTARGET_BACKGROUND:
                    FontAnimator__DrawBackground(work, &copy->target, copy->flags, changed, work->pixels);
                    break;

                case FONTTARGET_SPRITE:
                    FontAnimator__DrawSprites(work, &copy->target, copy->flags, changed, work->pixels, copy->startX, copy->startY);
                    break;
            }

            FontRect__Init(&copy->changedRect);
        }
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x1c
	mov r7, r0
	add r0, r7, #0x20
	bl MessageController__HasChangedRect
	mov r4, r0
	add r0, r7, #0x20
	bl MessageController__HasLineRect
	mov r5, r0
	add r1, sp, #0x14
	add r2, sp, #0xc
	add r0, r7, #0x20
	bl MessageController__TakeRects
	cmp r4, #0
	beq _02058B90
	cmp r5, #0
	beq _02058BA0
	ldrh r1, [sp, #0xc]
	ldrh r0, [sp, #0x14]
	cmp r1, r0
	strloh r1, [sp, #0x14]
	ldrh r1, [sp, #0xe]
	ldrh r0, [sp, #0x16]
	cmp r1, r0
	strloh r1, [sp, #0x16]
	ldrh r1, [sp, #0x10]
	ldrh r0, [sp, #0x18]
	cmp r1, r0
	strhih r1, [sp, #0x18]
	ldrh r1, [sp, #0x12]
	ldrh r0, [sp, #0x1a]
	cmp r1, r0
	strhih r1, [sp, #0x1a]
	b _02058BA0
_02058B90:
	add r0, sp, #0xc
	add r1, sp, #0x14
	mov r2, #8
	bl MIi_CpuCopy32
_02058BA0:
	cmp r4, #0
	cmpeq r5, #0
	addne r5, sp, #0x14
	moveq r5, #0
	add r0, r7, #0x9c
	mov r1, r5
	mov r2, r0
	bl FontRect__Union
	ldr r0, [r7, #8]
	tst r0, #0x40
	bne _02058C44
	add r0, r7, #0x9c
	bl FontRect__IsEmpty
	cmp r0, #0
	movne r3, #0
	ldr r0, [r7, #0xa4]
	addeq r3, r7, #0x9c
	cmp r0, #0
	beq _02058BF8
	cmp r0, #1
	beq _02058C14
	b _02058C3C
_02058BF8:
	ldr r1, [r7, #0x94]
	mov r0, r7
	str r1, [sp]
	ldr r2, [r7, #8]
	add r1, r7, #0xa8
	bl FontAnimator__DrawBackground
	b _02058C3C
_02058C14:
	ldr r1, [r7, #0x94]
	mov r0, r7
	str r1, [sp]
	ldrh r2, [r7, #0xc]
	add r1, r7, #0xa8
	str r2, [sp, #4]
	ldrh r2, [r7, #0xe]
	str r2, [sp, #8]
	ldr r2, [r7, #8]
	bl FontAnimator__DrawSprites
_02058C3C:
	add r0, r7, #0x9c
	bl FontRect__Init
_02058C44:
	ldr r6, [r7, #0xc0]
	cmp r6, #0
	addeq sp, sp, #0x1c
	ldmeqia sp!, {r4, r5, r6, r7, pc}
	mov r4, #0
_02058C58:
	add r0, r6, #8
	mov r1, r5
	mov r2, r0
	bl FontRect__Union
	ldr r0, [r6, #0]
	tst r0, #0x40
	bne _02058CEC
	add r0, r6, #8
	bl FontRect__IsEmpty
	cmp r0, #0
	movne r3, r4
	ldr r0, [r6, #0x10]
	addeq r3, r6, #8
	cmp r0, #0
	beq _02058CA0
	cmp r0, #1
	beq _02058CBC
	b _02058CE4
_02058CA0:
	ldr r1, [r7, #0x94]
	mov r0, r7
	str r1, [sp]
	ldr r2, [r6, #0]
	add r1, r6, #0x14
	bl FontAnimator__DrawBackground
	b _02058CE4
_02058CBC:
	ldr r1, [r7, #0x94]
	mov r0, r7
	str r1, [sp]
	ldrh r2, [r6, #4]
	add r1, r6, #0x14
	str r2, [sp, #4]
	ldrh r2, [r6, #6]
	str r2, [sp, #8]
	ldr r2, [r6, #0]
	bl FontAnimator__DrawSprites
_02058CE4:
	add r0, r6, #8
	bl FontRect__Init
_02058CEC:
	ldr r6, [r6, #0x24]
	cmp r6, #0
	bne _02058C58
	add sp, sp, #0x1c
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__LoadMappingsFunc(FontAnimator *work)
{
#ifdef NON_MATCHING
    FontAnimator__LoadMappings(work, &work->target, work->flags, work->startX, work->startY);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldrh r2, [r0, #0xe]
	add r1, r0, #0xa8
	str r2, [sp]
	ldrh r3, [r0, #0xc]
	ldr r2, [r0, #8]
	bl FontAnimator__LoadMappings
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// For a text on a background.
NONMATCH_FUNC void FontAnimator__LoadPaletteFunc(FontAnimator *work)
{
#ifdef NON_MATCHING
    FontAnimator__LoadBackgroundPalette(work, &work->target, work->flags);
#else
    // clang-format off
	ldr ip, =FontAnimator__LoadBackgroundPalette
	ldr r2, [r0, #8]
	add r1, r0, #0xa8
	bx ip
// clang-format on
#endif
}

// For a text on sprites.
NONMATCH_FUNC void FontAnimator__LoadPaletteFunc2(FontAnimator *work)
{
#ifdef NON_MATCHING
    FontAnimator__LoadSpritePalette(work, &work->target, work->flags);
#else
    // clang-format off
	ldr ip, =FontAnimator__LoadSpritePalette
	ldr r2, [r0, #8]
	add r1, r0, #0xa8
	bx ip
// clang-format on
#endif
}

// Moves the sprites 'x' and 'y' pixels from where the text starts.
NONMATCH_FUNC void FontAnimator__SetSpriteStartPos(FontAnimator *work, s16 x, s16 y)
{
#ifdef NON_MATCHING
    work->target.sprite.x = x;
    work->target.sprite.y = y;
#else
    // clang-format off
	strh r1, [r0, #0xac]
	strh r2, [r0, #0xae]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontSpriteCopy__Init(FontSpriteCopy *work)
{
#ifdef NON_MATCHING
    work->flags      = FONTANIMATOR_FLAG_NONE;
    work->startX     = 0;
    work->startY     = 0;
    work->targetType = FONTTARGET_NONE;
    work->next       = NULL;
    work->parent     = NULL;
#else
    // clang-format off
	mov r2, #0
	str r2, [r0]
	strh r2, [r0, #4]
	strh r2, [r0, #6]
	mov r1, #3
	str r1, [r0, #0x10]
	str r2, [r0, #0x24]
	str r2, [r0, #0x28]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontSpriteCopy__Setup(FontSpriteCopy *work, FontAnimator *parent, u32 flags, u16 startX, u16 startY, BOOL useEngineB, u8 oamPriority, u8 oamOrder, u8 paletteRow)
{
#ifdef NON_MATCHING
    FontSpriteCopy__Release(work, parent);

    work->flags  = flags;
    work->startX = startX;
    work->startY = startY;
    FontRect__Init(&work->changedRect);

    work->targetType                = FONTTARGET_SPRITE;
    work->target.sprite.useEngineB  = useEngineB;
    work->target.sprite.x           = 0;
    work->target.sprite.y           = 0;
    work->target.sprite.oamPriority = oamPriority;
    work->target.sprite.oamOrder    = oamOrder;
    work->target.sprite.paletteRow  = paletteRow;
    work->target.sprite.vramPixels  = AllocTextSprites(parent, useEngineB);

    FontAnimator__AddCopy(parent, work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r5, r0
	mov r4, r1
	mov r7, r2
	mov r6, r3
	bl FontSpriteCopy__Release
	str r7, [r5]
	ldrh r1, [sp, #0x18]
	strh r6, [r5, #4]
	add r0, r5, #8
	strh r1, [r5, #6]
	bl FontRect__Init
	ldr r2, [sp, #0x1c]
	mov r0, #1
	str r0, [r5, #0x10]
	str r2, [r5, #0x14]
	mov r1, #0
	strh r1, [r5, #0x18]
	strh r1, [r5, #0x1a]
	ldrb r0, [sp, #0x20]
	ldrb r1, [sp, #0x24]
	cmp r2, #0
	strb r0, [r5, #0x1c]
	ldrb r0, [sp, #0x28]
	strb r1, [r5, #0x1d]
	strb r0, [r5, #0x1e]
	ldrh r2, [r4, #0x14]
	ldrh r0, [r4, #0x16]
	mul r1, r2, r0
	ldrne r2, =0x04001000
	ldrne r0, =0x00300010
	ldrne r2, [r2, #0]
	bne _02058E08
	mov r0, #0x4000000
	ldr r2, [r0, #0]
	ldr r0, =0x00300010
_02058E08:
	and r3, r2, r0
	ldr r2, =0x00100010
	cmp r3, r2
	bgt _02058E24
	bge _02058E48
	cmp r3, #0x10
	b _02058E4C
_02058E24:
	add r0, r2, #0x100000
	cmp r3, r0
	bgt _02058E38
	moveq r1, r1, lsr #2
	b _02058E4C
_02058E38:
	add r0, r2, #0x200000
	cmp r3, r0
	moveq r1, r1, lsr #3
	b _02058E4C
_02058E48:
	mov r1, r1, lsr #1
_02058E4C:
	ldr r0, [sp, #0x1c]
	bl VRAMSystem__AllocSpriteVram
	str r0, [r5, #0x20]
	mov r0, r4
	mov r1, r5
	bl FontAnimator__AddCopy
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontSpriteCopy__Release(FontSpriteCopy *work, FontAnimator *parent)
{
#ifdef NON_MATCHING
    if (work->parent == NULL)
        return;

    FontAnimator__RemoveCopy(parent, work);

    switch (work->targetType)
    {
        case FONTTARGET_BACKGROUND:
            if (work->target.background.mappings != NULL)
            {
                HeapFree(HEAP_USER, work->target.background.mappings);
                work->target.background.mappings = NULL;
            }
            break;

        case FONTTARGET_SPRITE:
            if (work->target.sprite.vramPixels != NULL)
            {
                VRAMSystem__FreeSpriteVram(work->target.sprite.useEngineB, work->target.sprite.vramPixels);
                work->target.sprite.vramPixels = NULL;
            }
            break;
    }

    FontSpriteCopy__Init(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x28]
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	mov r0, r1
	mov r1, r4
	bl FontAnimator__RemoveCopy
	ldr r0, [r4, #0x10]
	cmp r0, #0
	beq _02058EAC
	cmp r0, #1
	beq _02058EC8
	b _02058EE4
_02058EAC:
	ldr r0, [r4, #0x20]
	cmp r0, #0
	beq _02058EE4
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0x20]
	b _02058EE4
_02058EC8:
	ldr r1, [r4, #0x20]
	cmp r1, #0
	beq _02058EE4
	ldr r0, [r4, #0x14]
	bl VRAMSystem__FreeSpriteVram
	mov r0, #0
	str r0, [r4, #0x20]
_02058EE4:
	mov r0, r4
	bl FontSpriteCopy__Init
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontSpriteCopy__EnableFlags(FontSpriteCopy *work, u32 mask)
{
#ifdef NON_MATCHING
    work->flags |= mask;
#else
    // clang-format off
	ldr r2, [r0, #0]
	orr r1, r2, r1
	str r1, [r0]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontSpriteCopy__DisableFlags(FontSpriteCopy *work, u32 mask)
{
#ifdef NON_MATCHING
    work->flags &= ~mask;
#else
    // clang-format off
	ldr r2, [r0, #0]
	mvn r1, r1
	and r1, r2, r1
	str r1, [r0]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontSpriteCopy__LoadPalette(FontSpriteCopy *work)
{
#ifdef NON_MATCHING
    FontAnimator__LoadSpritePalette(work->parent, &work->target, work->flags);
#else
    // clang-format off
	ldr ip, =FontAnimator__LoadSpritePalette
	mov r1, r0
	ldr r0, [r1, #0x28]
	ldr r2, [r1], #0x14
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void FontSpriteCopy__SetPosition(FontSpriteCopy *work, s16 x, s16 y)
{
#ifdef NON_MATCHING
    work->target.sprite.x = x;
    work->target.sprite.y = y;
#else
    // clang-format off
	strh r1, [r0, #0x18]
	strh r2, [r0, #0x1a]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__DrawBackground(FontAnimator *work, FontTarget *target, FontAnimatorFlags flags, FontRect *rect, void *pixels)
{
#ifdef NON_MATCHING
    StoreCells(work, &target->background.vramPixels, flags, rect, pixels);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #8
	str r0, [sp]
	str r1, [sp, #4]
	tst r2, #2
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	cmp r3, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldrh r1, [r3, #6]
	ldrh r4, [r3, #4]
	ldrh r5, [r3, #0]
	ldrh r0, [r3, #2]
	add r3, r1, #0xf
	mov r6, r5, asr #5
	mov r1, r0, lsl #0xc
	add r4, r4, #0x1f
	mov r0, r4, lsl #0xb
	mov r5, r3, lsl #0xc
	mov r9, r1, lsr #0x10
	cmp r9, r5, lsr #16
	mov r4, r6, lsl #0x10
	addhs sp, sp, #8
	mov r0, r0, lsr #0x10
	ldmhsia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	sub r0, r0, r4, lsr #16
	cmp r9, r5, lsr #16
	mov r8, r0, lsl #8
	addhs sp, sp, #8
	ldmhsia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r11, [sp, #0x30]
	and r10, r2, #0x10
_02058FBC:
	ldr r0, [sp]
	mov r1, r8
	ldrh r2, [r0, #0x14]
	ldr r0, [sp, #4]
	mov r2, r2, asr #2
	mul r3, r2, r9
	add r2, r3, r4, lsr #16
	ldr r0, [r0, #8]
	add r6, r11, r2, lsl #8
	add r7, r0, r2, lsl #8
	mov r0, r6
	bl DC_StoreRange
	cmp r10, #0
	mov r0, r6
	mov r2, #0
	mov r1, r8
	beq _0205900C
	mov r3, r7
	bl LoadUncompressedPixels
	b _02059014
_0205900C:
	mov r3, r7
	bl QueueUncompressedPixels
_02059014:
	add r0, r9, #1
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
	cmp r9, r5, lsr #16
	blo _02058FBC
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__DrawSprites(FontAnimator *work, FontTarget *target, FontAnimatorFlags flags, FontRect *rect, void *pixels, u16 startX, u16 startY)
{
#ifdef NON_MATCHING
    StoreCells(work, (u8 **)&target->sprite.vramPixels, flags, rect, pixels);

    // the sprite names are counted in tiles of 32 bytes, or in the bigger steps the engine is set to
    BOOL useEngineB = target->sprite.useEngineB;
    u32 vramPixels  = (u32)target->sprite.vramPixels - (u32)(useEngineB == GRAPHICS_ENGINE_A ? VRAM_OBJ : VRAM_DB_OBJ);
    u16 name        = vramPixels / FONTANIMATOR_TILE_BYTES;

    s32 nameShift;
    switch (GetSpriteNameMode(useEngineB))
    {
        case GX_OBJVRAMMODE_CHAR_1D_32K:
            nameShift = 0;
            break;

        case GX_OBJVRAMMODE_CHAR_1D_64K:
            nameShift = 1;
            break;

        case GX_OBJVRAMMODE_CHAR_1D_128K:
            nameShift = 2;
            break;

        default:
            return;
    }

    name >>= nameShift;
    u16 nameAdvance = FONTANIMATOR_CELL_TILES >> nameShift;

    for (s32 row = 0; row < work->alignedSizeY; row += FONTANIMATOR_CELL_TILES_Y)
    {
        u16 y = target->sprite.y + TILE_TO_PIXEL(startY + row);

        for (s32 column = 0; column < work->alignedSizeX; column += FONTANIMATOR_CELL_TILES_X)
        {
            u16 x = target->sprite.x + TILE_TO_PIXEL(startX + column);

            GXOamAttr *oam = OAMSystem__Alloc(target->sprite.useEngineB, target->sprite.oamOrder);
            oam->attr0     = (y & GX_OAM_ATTR01_Y_MASK) | FONTANIMATOR_SPRITE_ATTR0;
            oam->attr1     = (x & FONTANIMATOR_OAM_X_MASK) | FONTANIMATOR_SPRITE_ATTR1;
            oam->attr2     = (name & GX_OAM_ATTR2_NAME_MASK) | (target->sprite.oamPriority << GX_OAM_ATTR2_PRIORITY_SHIFT)
                         | (target->sprite.paletteRow << GX_OAM_ATTR2_CPARAM_SHIFT);

            name += nameAdvance;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x18
	mov r10, r0
	mov r9, r1
	tst r2, #2
	bne _02059118
	cmp r3, #0
	beq _02059118
	ldrh r4, [r3, #4]
	ldrh r1, [r3, #6]
	ldrh r0, [r3, #2]
	ldrh r5, [r3, #0]
	add r4, r4, #0x1f
	add r3, r1, #0xf
	mov r1, r0, lsl #0xc
	mov r5, r5, asr #5
	mov r0, r4, lsl #0xb
	mov r4, r3, lsl #0xc
	mov r7, r1, lsr #0x10
	cmp r7, r4, lsr #16
	mov r11, r5, lsl #0x10
	mov r0, r0, lsr #0x10
	bhs _02059118
	sub r0, r0, r11, lsr #16
	cmp r7, r4, lsr #16
	mov r8, r0, lsl #8
	bhs _02059118
	ldr r0, [sp, #0x40]
	str r0, [sp, #4]
	and r0, r2, #0x10
	str r0, [sp]
_020590AC:
	ldrh r0, [r10, #0x14]
	ldr r2, [r9, #0xc]
	mov r1, r8
	mov r0, r0, asr #2
	mul r3, r0, r7
	add r3, r3, r11, lsr #16
	ldr r0, [sp, #4]
	add r6, r2, r3, lsl #8
	add r5, r0, r3, lsl #8
	mov r0, r5
	bl DC_StoreRange
	ldr r0, [sp]
	mov r2, #0
	cmp r0, #0
	mov r0, r5
	mov r1, r8
	beq _020590FC
	mov r3, r6
	bl LoadUncompressedPixels
	b _02059104
_020590FC:
	mov r3, r6
	bl QueueUncompressedPixels
_02059104:
	add r0, r7, #1
	mov r0, r0, lsl #0x10
	mov r7, r0, lsr #0x10
	cmp r7, r4, lsr #16
	blo _020590AC
_02059118:
	ldr r0, [r9, #0]
	ldr r8, [sp, #0x40]
	cmp r0, #0
	ldr r0, [r9, #0xc]
	bne _02059140
	mov r1, #0x4000000
	sub r0, r0, #0x6400000
	mov r0, r0, lsl #0xb
	ldr r2, [r1, #0]
	b _02059150
_02059140:
	ldr r1, =0x04001000
	sub r0, r0, #0x6600000
	ldr r2, [r1, #0]
	mov r0, r0, lsl #0xb
_02059150:
	ldr r1, =0x00300010
	mov r7, r0, lsr #0x10
	and r1, r2, r1
	cmp r1, #0x10
	beq _02059184
	ldr r0, =0x00100010
	cmp r1, r0
	beq _0205918C
	add r0, r0, #0x100000
	cmp r1, r0
	beq _02059194
	add sp, sp, #0x18
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_02059184:
	mov r2, #0
	b _02059198
_0205918C:
	mov r2, #1
	b _02059198
_02059194:
	mov r2, #2
_02059198:
	mov r3, r7, asr r2
	mov r0, #8
	mov r2, r0, asr r2
	ldrh r1, [r10, #0x16]
	mov r0, r3, lsl #0x10
	mov r7, r0, lsr #0x10
	mov r0, r2, lsl #0x10
	str r0, [sp, #0x14]
	mov r0, #0
	cmp r1, #0
	str r0, [sp, #0x10]
	addle sp, sp, #0x18
	ldmleia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldrh r0, [sp, #0x48]
	str r0, [sp, #0xc]
	ldrh r0, [sp, #0x44]
	str r0, [sp, #8]
_020591DC:
	ldrsh r2, [r9, #6]
	ldr r0, [sp, #0xc]
	ldrh r1, [r10, #0x14]
	add r0, r2, r0, lsl #3
	mov r0, r0, lsl #0x10
	mov r6, #0
	cmp r1, #0
	mov r0, r0, lsr #0x10
	ble _02059288
	and r0, r0, #0xff
	orr r0, r0, #0x4000
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	ldr r0, =0x000001FF
	add r11, r0, #0x200
_02059218:
	ldr r0, [sp, #8]
	ldrsh r2, [r9, #4]
	add r1, r0, r6
	ldr r0, [r9, #0]
	add r1, r2, r1, lsl #3
	mov r4, r1, lsl #0x10
	ldrb r1, [r9, #9]
	bl OAMSystem__Alloc
	ldr r1, =0x000001FF
	strh r5, [r0]
	and r1, r1, r4, lsr #16
	orr r1, r1, #0x8000
	strh r1, [r0, #2]
	ldr r1, [sp, #0x14]
	and r2, r7, r11
	add r1, r7, r1, lsr #16
	mov r1, r1, lsl #0x10
	mov r7, r1, lsr #0x10
	ldrb r1, [r9, #8]
	ldrb r3, [r9, #0xa]
	add r6, r6, #4
	orr r1, r2, r1, lsl #10
	orr r1, r1, r3, lsl #12
	strh r1, [r0, #4]
	ldrh r0, [r10, #0x14]
	add r8, r8, #0x100
	cmp r6, r0
	blt _02059218
_02059288:
	ldr r0, [sp, #0x10]
	ldrh r1, [r10, #0x16]
	add r0, r0, #2
	str r0, [sp, #0x10]
	ldr r0, [sp, #0xc]
	add r0, r0, #2
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x10]
	cmp r0, r1
	blt _020591DC
	add sp, sp, #0x18
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__LoadMappings(FontAnimator *work, FontTarget *target, FontAnimatorFlags flags, u16 startX, u16 startY)
{
#ifdef NON_MATCHING
    s32 mappingsMode;
    u16 screenBase;
    u16 screenBlock;

    if ((flags & FONTANIMATOR_FLAG_DISABLE_MAPPINGS) != 0)
        return;

    GetVRAMTileConfig(target->background.useEngineB, target->background.backgroundID, &mappingsMode, &screenBase, &screenBlock);

    if ((flags & FONTANIMATOR_FLAG_LOAD_MAPPINGS) != 0)
        Mappings__LoadUnknown(target->background.mappings, 0, 0, work->sizeX, 0, (MappingsMode)mappingsMode, screenBase, screenBlock, startX, startY, work->sizeX, work->sizeY);
    else
        Mappings__ReadMappingsCompressed(target->background.mappings, 0, 0, work->sizeX, 0, (MappingsMode)mappingsMode, screenBase, screenBlock, startX, startY, work->sizeX,
                                         work->sizeY);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x28
	mov r7, r2
	tst r7, #4
	mov r6, r0
	mov r5, r1
	mov r4, r3
	addne sp, sp, #0x28
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	add r0, sp, #0x20
	str r0, [sp]
	ldrb r1, [r5, #4]
	ldr r0, [r5, #0]
	add r2, sp, #0x24
	add r3, sp, #0x22
	bl GetVRAMTileConfig
	tst r7, #0x20
	ldrh r3, [r6, #0x10]
	mov r1, #0
	beq _02059360
	str r1, [sp]
	ldr ip, [sp, #0x24]
	ldrh r0, [sp, #0x40]
	str ip, [sp, #4]
	ldrh ip, [sp, #0x22]
	mov r2, r1
	str ip, [sp, #8]
	ldrh ip, [sp, #0x20]
	str ip, [sp, #0xc]
	str r4, [sp, #0x10]
	str r0, [sp, #0x14]
	str r3, [sp, #0x18]
	ldrh r0, [r6, #0x12]
	str r0, [sp, #0x1c]
	ldr r0, [r5, #0xc]
	bl Mappings__LoadUnknown
	add sp, sp, #0x28
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02059360:
	str r1, [sp]
	ldr ip, [sp, #0x24]
	ldrh r0, [sp, #0x40]
	str ip, [sp, #4]
	ldrh ip, [sp, #0x22]
	mov r2, r1
	str ip, [sp, #8]
	ldrh ip, [sp, #0x20]
	str ip, [sp, #0xc]
	str r4, [sp, #0x10]
	str r0, [sp, #0x14]
	str r3, [sp, #0x18]
	ldrh r0, [r6, #0x12]
	str r0, [sp, #0x1c]
	ldr r0, [r5, #0xc]
	bl Mappings__ReadMappingsCompressed
	add sp, sp, #0x28
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__LoadBackgroundPalette(FontAnimator *work, FontTarget *target, FontAnimatorFlags flags)
{
#ifdef NON_MATCHING
    if ((flags & FONTANIMATOR_FLAG_DISABLE_PALETTE) != 0)
        return;

    StorePalette(work->paletteID, GetBackgroundPalettes(target->background.useEngineB), target->background.paletteRow, FONTANIMATOR_FIRST_COLOR, flags);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	tst r2, #1
	ldmneia sp!, {r3, pc}
	ldr r3, [r1, #0]
	ldr r0, [r0, #0x1c]
	cmp r3, #0
	ldrb r3, [r1, #5]
	moveq ip, #0x5000000
	ldrne ip, =0x05000400
	ldr r1, =FontAnimator__Palettes
	mov r3, r3, lsl #5
	tst r2, #8
	add r2, r3, #2
	add r0, r1, r0, lsl #3
	add r3, ip, r2
	mov r1, #4
	mov r2, #0
	beq _020593F8
	bl LoadUncompressedPalette
	ldmia sp!, {r3, pc}
_020593F8:
	bl QueueUncompressedPalette
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__LoadSpritePalette(FontAnimator *work, FontTarget *target, FontAnimatorFlags flags)
{
#ifdef NON_MATCHING
    if ((flags & FONTANIMATOR_FLAG_DISABLE_PALETTE) != 0)
        return;

    StorePalette(work->paletteID, GetSpritePalettes(target->sprite.useEngineB), target->sprite.paletteRow, FONTANIMATOR_FIRST_COLOR, flags);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	tst r2, #1
	ldmneia sp!, {r3, pc}
	ldr r3, [r1, #0]
	ldr r0, [r0, #0x1c]
	cmp r3, #0
	ldrb r3, [r1, #0xa]
	ldreq ip, =0x05000200
	ldr r1, =FontAnimator__Palettes
	ldrne ip, =0x05000600
	add r0, r1, r0, lsl #3
	mov r3, r3, lsl #5
	tst r2, #8
	add r2, r3, #2
	add r3, ip, r2
	mov r1, #4
	mov r2, #0
	beq _02059458
	bl LoadUncompressedPalette
	ldmia sp!, {r3, pc}
_02059458:
	bl QueueUncompressedPalette
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Gets the commands of the text, from the message controller.
NONMATCH_FUNC void FontAnimator__OnMessageCommand(int command, MessageController *msgControl, void *context)
{
#ifdef NON_MATCHING
    FontAnimator *work = context;

    if (command >= FONTANIMATOR_COMMAND_FIRST_PALETTE && command <= FONTANIMATOR_COMMAND_LAST_PALETTE)
        FontAnimator__SetTextPalette(work, command - FONTANIMATOR_COMMAND_FIRST_PALETTE + FONTANIMATOR_COMMAND_PALETTE);
    else if (command == FONTANIMATOR_COMMAND_OWN_PALETTE)
        FontAnimator__SetTextPalette(work, work->paletteID);
    else if (work->callback != NULL)
        work->callback(command, work, work->callbackContext);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	cmp r0, #9
	addls pc, pc, r0, lsl #2
	b _02059514
_0205947C:
	b _02059514
	b _02059514
	b _02059514
	b _020594A4
	b _020594B4
	b _020594C4
	b _020594D4
	b _020594E4
	b _020594F4
	b _02059504
_020594A4:
	mov r0, r2
	mov r1, #2
	bl FontAnimator__SetTextPalette
	ldmia sp!, {r3, pc}
_020594B4:
	mov r0, r2
	mov r1, #3
	bl FontAnimator__SetTextPalette
	ldmia sp!, {r3, pc}
_020594C4:
	mov r0, r2
	mov r1, #4
	bl FontAnimator__SetTextPalette
	ldmia sp!, {r3, pc}
_020594D4:
	mov r0, r2
	mov r1, #5
	bl FontAnimator__SetTextPalette
	ldmia sp!, {r3, pc}
_020594E4:
	mov r0, r2
	mov r1, #6
	bl FontAnimator__SetTextPalette
	ldmia sp!, {r3, pc}
_020594F4:
	mov r0, r2
	mov r1, #7
	bl FontAnimator__SetTextPalette
	ldmia sp!, {r3, pc}
_02059504:
	ldr r1, [r2, #0x1c]
	mov r0, r2
	bl FontAnimator__SetTextPalette
	ldmia sp!, {r3, pc}
_02059514:
	ldr r3, [r2, #0xb8]
	cmp r3, #0
	ldmeqia sp!, {r3, pc}
	mov r1, r2
	ldr r2, [r2, #0xbc]
	blx r3
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Changes the colors of the text from here on. There is room in the palette row for the text's own colors and for another palette's.
NONMATCH_FUNC void FontAnimator__SetTextPalette(FontAnimator *work, u32 paletteID)
{
#ifdef NON_MATCHING
    if (work->paletteID == paletteID)
    {
        MessageController__SetColorOffset(&work->msgControl, 0);
        return;
    }

    MessageController__SetColorOffset(&work->msgControl, FONTANIMATOR_EXTRA_COLOR_OFFSET);

    if ((work->flags & FONTANIMATOR_FLAG_DISABLE_PALETTE) != 0)
        return;

    if (work->targetType == FONTTARGET_BACKGROUND)
        StorePalette(paletteID, GetBackgroundPalettes(work->target.background.useEngineB), work->target.background.paletteRow,
                     FONTANIMATOR_FIRST_COLOR + FONTANIMATOR_EXTRA_COLOR_OFFSET, work->flags);
    else
        StorePalette(paletteID, GetSpritePalettes(work->target.sprite.useEngineB), work->target.sprite.paletteRow, FONTANIMATOR_FIRST_COLOR + FONTANIMATOR_EXTRA_COLOR_OFFSET,
                     work->flags);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x1c]
	mov r4, r1
	cmp r0, r4
	add r0, r5, #0x20
	bne _02059558
	mov r1, #0
	bl MessageController__SetColorOffset
	ldmia sp!, {r3, r4, r5, pc}
_02059558:
	mov r1, #5
	bl MessageController__SetColorOffset
	ldr r0, [r5, #8]
	tst r0, #1
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r1, [r5, #0xa4]
	cmp r1, #0
	ldr r1, [r5, #0xa8]
	bne _02059590
	cmp r1, #0
	moveq r2, #0x5000000
	ldrne r2, =0x05000400
	ldrb r1, [r5, #0xad]
	b _020595A0
_02059590:
	cmp r1, #0
	ldreq r2, =0x05000200
	ldrb r1, [r5, #0xb2]
	ldrne r2, =0x05000600
_020595A0:
	mov r1, r1, lsl #5
	add r1, r1, #2
	add r2, r2, r1
	ldr r1, =FontAnimator__Palettes
	tst r0, #8
	add r0, r1, r4, lsl #3
	add r3, r2, #0xa
	mov r1, #4
	mov r2, #0
	beq _020595D0
	bl LoadUncompressedPalette
	ldmia sp!, {r3, r4, r5, pc}
_020595D0:
	bl QueueUncompressedPalette
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Adds a copy at the end of the list.
NONMATCH_FUNC void FontAnimator__AddCopy(FontAnimator *work, FontSpriteCopy *copy)
{
#ifdef NON_MATCHING
    copy->parent = work;

    FontSpriteCopy **link = &work->copyList;
    while (*link != NULL)
    {
        link = &(*link)->next;
    }

    *link      = copy;
    copy->next = NULL;
#else
    // clang-format off
	str r0, [r1, #0x28]
	ldr r2, [r0, #0xc0]
	add r0, r0, #0xc0
	cmp r2, #0
	beq _0205960C
_020595FC:
	add r0, r2, #0x24
	ldr r2, [r2, #0x24]
	cmp r2, #0
	bne _020595FC
_0205960C:
	str r1, [r0]
	mov r0, #0
	str r0, [r1, #0x24]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimator__RemoveCopy(FontAnimator *work, FontSpriteCopy *copy)
{
#ifdef NON_MATCHING
    for (FontSpriteCopy **link = &work->copyList; *link != NULL; link = &(*link)->next)
    {
        if (*link == copy)
        {
            *link = copy->next;
            break;
        }
    }

    copy->parent = NULL;
#else
    // clang-format off
	ldr r3, [r0, #0xc0]
	add r2, r0, #0xc0
	cmp r3, #0
	beq _0205964C
_0205962C:
	cmp r3, r1
	ldreq r0, [r1, #0x24]
	streq r0, [r2]
	beq _0205964C
	add r2, r3, #0x24
	ldr r3, [r3, #0x24]
	cmp r3, #0
	bne _0205962C
_0205964C:
	mov r0, #0
	str r0, [r1, #0x28]
	bx lr
// clang-format on
#endif
}
