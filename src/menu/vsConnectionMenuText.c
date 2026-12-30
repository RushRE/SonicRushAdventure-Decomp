#include <menu/vsConnectionMenuText.h>
#include <menu/vsMenu.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/tilePixels.h>
#include <game/system/allocator.h>
#include <game/text/fontAnimator.h>

// --------------------
// CONSTANTS
// --------------------

#define TILE_BYTES    0x20 // of a tile of 16 colors
#define PALETTE_BYTES 0x20 // of a row of 16 colors

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
// Empties the work. Local and online versus.
NONMATCH_FUNC void VSConnectionMenuText__Init(VSConnectionMenuText *work)
{
#ifdef NON_MATCHING
    MI_CpuClear16(work, sizeof(*work));
#else
    // clang-format off
	ldr r3, =MIi_CpuClear16
	mov r1, r0
	mov r0, #0
	mov r2, #0x38
	bx r3
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Frees the canvas' pixels. Local and online versus.
NONMATCH_FUNC void VSConnectionMenuText__Release(VSConnectionMenuText *work)
{
#ifdef NON_MATCHING
    if (work->pixels != NULL)
    {
        HeapFree(HEAP_USER, work->pixels);
        work->pixels = NULL;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x34]
	cmp r0, #0
	beq _0216A85A
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0x34]
_0216A85A:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Makes the canvas on a background, over the tiles from (left, top) to before (right, bottom). Local and online versus.
NONMATCH_FUNC void VSConnectionMenuText__Setup(VSConnectionMenuText *work, s32 unused, BOOL useEngineB, u16 bgID, u16 paletteRow, u16 vramPos, u16 left, u16 top, u16 right,
                                 u16 bottom, FontFile *font)
{
#ifdef NON_MATCHING
    u16 width;
    u16 height;
    u32 size;

    work->font = font;
    width      = right - left;
    height     = bottom - top;
    size       = width * height * TILE_BYTES;

    if (work->pixels != NULL)
        HeapFree(HEAP_USER, work->pixels);
    work->pixels = HeapAllocHead(HEAP_USER, size);
    MI_CpuClearFast(work->pixels, size);

    TilePixels__ClearBackground(useEngineB, bgID);
    TileCanvas__Init(&work->canvas, useEngineB, bgID, TILECANVAS_FLAG_NONE, left, top, width, height, work->pixels, TILECANVAS_COLORS_16, vramPos * TILE_BYTES);
    TileCanvas__WriteMappings(&work->canvas, paletteRow);
    TileCanvas__Clear(&work->canvas);
    TileCanvas__UploadAll(&work->canvas);

    // the palette goes to the sub screen whatever the canvas' engine is
    QueueUncompressedPalette((void *)FontAnimator__Palettes[1], 4, PALETTE_MODE_SPRITE, HW_DB_BG_PLTT + paletteRow * PALETTE_BYTES + sizeof(GXRgb));
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x24
	mov r5, r0
	ldr r0, [sp, #0x50]
	str r3, [sp, #0x20]
	str r0, [r5]
	add r1, sp, #0x28
	str r2, [sp, #0x1c]
	ldrh r2, [r1, #0x20]
	ldrh r0, [r1, #0x18]
	sub r0, r2, r0
	lsl r0, r0, #0x10
	lsr r4, r0, #0x10
	ldrh r2, [r1, #0x24]
	ldrh r0, [r1, #0x1c]
	sub r0, r2, r0
	lsl r0, r0, #0x10
	lsr r6, r0, #0x10
	mov r0, r4
	mul r0, r6
	lsl r7, r0, #5
	ldr r0, [r5, #0x34]
	cmp r0, #0
	beq _0216A890
	bl _FreeHEAP_USER
_0216A890:
	mov r0, r7
	bl _AllocHeadHEAP_USER
	str r0, [r5, #0x34]
	ldr r1, [r5, #0x34]
	mov r0, #0
	mov r2, r7
	bl MIi_CpuClearFast
	ldr r0, [sp, #0x1c]
	ldr r1, [sp, #0x20]
	bl TilePixels__ClearBackground
	add r0, sp, #0x28
	ldrh r1, [r0, #0x18]
	mov r3, #0
	str r1, [sp]
	ldrh r1, [r0, #0x1c]
	str r1, [sp, #4]
	str r4, [sp, #8]
	str r6, [sp, #0xc]
	ldr r1, [r5, #0x34]
	str r1, [sp, #0x10]
	str r3, [sp, #0x14]
	ldrh r0, [r0, #0x14]
	ldr r1, [sp, #0x1c]
	lsl r0, r0, #5
	str r0, [sp, #0x18]
	ldr r2, [sp, #0x20]
	add r0, r5, #4
	bl TileCanvas__Init
	add r1, sp, #0x28
	ldrh r1, [r1, #0x10]
	add r0, r5, #4
	bl TileCanvas__WriteMappings
	add r0, r5, #4
	bl TileCanvas__Clear
	add r0, r5, #4
	bl TileCanvas__UploadAll
	add r3, sp, #0x28
	ldrh r3, [r3, #0x10]
	ldr r0, =FontAnimator__Palettes+0x00000008
	mov r1, #4
	lsl r4, r3, #5
	ldr r3, =0x05000402
	mov r2, #0
	add r3, r4, r3
	bl QueueUncompressedPalette
	add sp, #0x24
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws a formatted text on the canvas. Local and online versus.
NONMATCH_FUNC void VSConnectionMenuText__Print(VSConnectionMenuText *work, s32 charWidth, s16 x, s16 y, u16 colorOffset, BOOL transparent, FontFileAlign align,
                                 const char16 *format, ...)
{
#ifdef NON_MATCHING
    va_list args;

    va_start(args, format);
    FontFile__DrawTextOnCanvasV(work->font, charWidth, 0, &work->canvas, x, y, colorOffset, transparent, align, NULL, format, args);
    va_end(args);
#else
    // clang-format off
	push {r0, r1, r2, r3}
	push {r4, lr}
	sub sp, #0x20
	str r2, [sp]
	mov r4, r0
	str r3, [sp, #4]
	add r0, sp, #0x28
	ldrh r2, [r0, #0x10]
	add r3, sp, #0x44
	str r2, [sp, #8]
	ldr r2, [sp, #0x3c]
	str r2, [sp, #0xc]
	ldrh r0, [r0, #0x18]
	mov r2, #0
	str r0, [sp, #0x10]
	str r2, [sp, #0x14]
	ldr r0, [sp, #0x44]
	str r0, [sp, #0x18]
	mov r0, #3
	bic r3, r0
	add r0, r3, #4
	str r0, [sp, #0x1c]
	ldr r0, [r4, #0]
	add r3, r4, #4
	bl FontFile__DrawTextOnCanvasV
	add sp, #0x20
	pop {r4}
	pop {r3}
	add sp, #0x10
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Shows or hides the canvas' background. Local and online versus.
NONMATCH_FUNC void VSConnectionMenuText__SetVisible(VSConnectionMenuText *work, BOOL visible)
{
#ifdef NON_MATCHING
    void (*setPlanes)(u32 planes);
    u32 planes;

    if (work->canvas.useEngineB == TRUE)
    {
        setPlanes = VSMenuBackground__UpdateSub;
        planes    = GXS_GetVisiblePlane();
    }
    else
    {
        setPlanes = VSMenuBackground__UpdateMain;
        planes    = GX_GetVisiblePlane();
    }

    if (visible)
        setPlanes(planes | (1 << work->canvas.bgID));
    else
        setPlanes(planes & ~(1 << work->canvas.bgID));
#else
    // clang-format off
	push {r4, lr}
	ldr r2, [r0, #8]
	cmp r2, #1
	beq _0216A95A
	mov r3, #1
	lsl r3, r3, #0x1a
	ldr r2, =VSMenuBackground__UpdateMain
	ldr r4, [r3, #0]
	b _0216A960
_0216A95A:
	ldr r3, =0x04001000
	ldr r2, =VSMenuBackground__UpdateSub
	ldr r4, [r3, #0]
_0216A960:
	mov r3, #0x1f
	lsl r3, r3, #8
	and r3, r4
	lsr r3, r3, #8
	cmp r1, #0
	beq _0216A97A
	ldrh r0, [r0, #0x14]
	mov r1, #1
	lsl r1, r0
	mov r0, r3
	orr r0, r1
	blx r2
	pop {r4, pc}
_0216A97A:
	ldrh r0, [r0, #0x14]
	mov r1, #1
	lsl r1, r0
	mvn r0, r1
	and r0, r3
	blx r2
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>
