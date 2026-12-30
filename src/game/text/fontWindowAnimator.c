#include <game/text/fontWindowAnimator.h>
#include <game/graphics/renderCore.h>
#include <game/math/mtMath.h>

// --------------------
// CONSTANTS
// --------------------

#define TILE_PIXELS 8
#define LAST_LINE   (HW_LCD_HEIGHT - 1)

// --------------------
// VARIABLES
// --------------------

typedef void (*FontWindowAnimatorFunc)(FontWindowAnimator *work);

static const FontWindowAnimatorFunc updateSpriteTable[FONTWINDOWANIMATOR_ANIM_COUNT] = {
    [FONTWINDOWANIMATOR_ANIM_OPEN_TOP]     = FontWindowAnimator__UpdateSpriteOpen,
    [FONTWINDOWANIMATOR_ANIM_OPEN_CENTER]  = FontWindowAnimator__UpdateSpriteOpen,
    [FONTWINDOWANIMATOR_ANIM_OPEN_BOTTOM]  = FontWindowAnimator__UpdateSpriteOpen,
    [FONTWINDOWANIMATOR_ANIM_CLOSE_TOP]    = FontWindowAnimator__UpdateSpriteClose,
    [FONTWINDOWANIMATOR_ANIM_CLOSE_CENTER] = FontWindowAnimator__UpdateSpriteClose,
    [FONTWINDOWANIMATOR_ANIM_CLOSE_BOTTOM] = FontWindowAnimator__UpdateSpriteClose,
};

static const FontWindowAnimatorFunc startSpriteTable[FONTWINDOWANIMATOR_ANIM_COUNT] = {
    [FONTWINDOWANIMATOR_ANIM_OPEN_TOP]     = FontWindowAnimator__StartSpriteOpenTop,
    [FONTWINDOWANIMATOR_ANIM_OPEN_CENTER]  = FontWindowAnimator__StartSpriteOpenCenter,
    [FONTWINDOWANIMATOR_ANIM_OPEN_BOTTOM]  = FontWindowAnimator__StartSpriteOpenBottom,
    [FONTWINDOWANIMATOR_ANIM_CLOSE_TOP]    = FontWindowAnimator__StartSpriteCloseTop,
    [FONTWINDOWANIMATOR_ANIM_CLOSE_CENTER] = FontWindowAnimator__StartSpriteCloseCenter,
    [FONTWINDOWANIMATOR_ANIM_CLOSE_BOTTOM] = FontWindowAnimator__StartSpriteCloseBottom,
};

static const FontWindowAnimatorFunc startBackgroundTable[FONTWINDOWANIMATOR_ANIM_COUNT] = {
    [FONTWINDOWANIMATOR_ANIM_OPEN_TOP]     = FontWindowAnimator__StartBackgroundOpen,
    [FONTWINDOWANIMATOR_ANIM_OPEN_CENTER]  = FontWindowAnimator__StartBackgroundOpen,
    [FONTWINDOWANIMATOR_ANIM_OPEN_BOTTOM]  = FontWindowAnimator__StartBackgroundOpen,
    [FONTWINDOWANIMATOR_ANIM_CLOSE_TOP]    = FontWindowAnimator__StartBackgroundClose,
    [FONTWINDOWANIMATOR_ANIM_CLOSE_CENTER] = FontWindowAnimator__StartBackgroundClose,
    [FONTWINDOWANIMATOR_ANIM_CLOSE_BOTTOM] = FontWindowAnimator__StartBackgroundClose,
};

static const FontWindowAnimatorFunc updateBackgroundTable[FONTWINDOWANIMATOR_ANIM_COUNT] = {
    [FONTWINDOWANIMATOR_ANIM_OPEN_TOP]     = FontWindowAnimator__UpdateBackgroundOpenTop,
    [FONTWINDOWANIMATOR_ANIM_OPEN_CENTER]  = FontWindowAnimator__UpdateBackgroundOpenCenter,
    [FONTWINDOWANIMATOR_ANIM_OPEN_BOTTOM]  = FontWindowAnimator__UpdateBackgroundOpenBottom,
    [FONTWINDOWANIMATOR_ANIM_CLOSE_TOP]    = FontWindowAnimator__UpdateBackgroundCloseTop,
    [FONTWINDOWANIMATOR_ANIM_CLOSE_CENTER] = FontWindowAnimator__UpdateBackgroundCloseCenter,
    [FONTWINDOWANIMATOR_ANIM_CLOSE_BOTTOM] = FontWindowAnimator__UpdateBackgroundCloseBottom,
};

const FontWindowAnimatorFunc *updateTables[FONTWINDOWANIMATOR_TYPE_COUNT] = { updateBackgroundTable, updateSpriteTable };
const FontWindowAnimatorFunc *startTables[FONTWINDOWANIMATOR_TYPE_COUNT]  = { startBackgroundTable, startSpriteTable };

// --------------------
// INLINE FUNCTIONS
// --------------------

// The frames of the animation that have passed, without the delay
RUSH_INLINE s32 GetProgress(FontWindowAnimator *work)
{
    s32 progress = work->timer - work->delay;
    if (progress < 0)
        progress = 0;

    if (progress > work->duration)
        progress = work->duration;

    return progress;
}

// Starts the line scrolls on the window's background
RUSH_INLINE FontDMAControl *StartLineScroll(FontWindowAnimator *work)
{
    FontDMAControl *control = FontWindow__GetDMAControl(work->base.font);
    FontDMAControl__SetBackground(control, work->useEngineB, work->bg.bgID);
    FontDMAControl__Start(control, (u8)work->base.font->dmaID);

    return control;
}

RUSH_INLINE void SetSpriteScale(FontWindowAnimator *work, fx32 scaleY, s16 pivotY)
{
    work->sprite.scaleX = FLOAT_TO_FX32(1.0);
    work->sprite.scaleY = scaleY;
    work->sprite.pivotX = 0;
    work->sprite.pivotY = pivotY;
}

// The parts of the screen from one line to another are set in order, from the top; each of these does one and gives the
// line the next one starts from.
RUSH_INLINE s32 ShowRows(FontDMAControl *control, s32 line, s32 endLine, u16 scroll)
{
    if (endLine <= line)
        return line;

    FontDMAControl__SetScrollY(control, (u8)line, (u8)endLine, scroll);
    return endLine;
}

RUSH_INLINE s32 ShowEmptyRow(FontDMAControl *control, FontWindowAnimator *work, s32 line, s32 endLine)
{
    if (endLine <= line)
        return line;

    FontDMAControl__RepeatRow(control, (u8)line, (u8)endLine, work->emptyRow);
    return endLine;
}

RUSH_INLINE s32 ShowStretchedRows(FontDMAControl *control, s32 line, s32 endLine, s32 startRow, s32 endRow)
{
    if (endLine <= line)
        return line;

    FontDMAControl__StretchRows(control, (u8)line, (u8)endLine, (s16)startRow, endRow);
    return endLine;
}

RUSH_INLINE void ShowLastRows(FontDMAControl *control, s32 line)
{
    if (line < LAST_LINE)
        FontDMAControl__SetScrollY(control, (u8)line, LAST_LINE, 0);
}

// --------------------
// FUNCTIONS
// --------------------

// Leaves it with no window
NONMATCH_FUNC void FontWindowAnimator__Init(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    FontAnimatorCore__Init(&work->base);

    work->flags = FONTWINDOWANIMATOR_FLAG_NONE;
    FontWindowFrame__Init(&work->frame);
    work->type     = FONTWINDOWANIMATOR_TYPE_NONE;
    work->animType = FONTWINDOWANIMATOR_ANIM_NONE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl FontAnimatorCore__Init
	mov r1, #0
	add r0, r4, #0xc
	str r1, [r4, #8]
	bl FontWindowFrame__Init
	mov r0, #3
	str r0, [r4, #0x44]
	mov r0, #7
	str r0, [r4, #0x54]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Makes a window on a background. The places and sizes are in tiles.
NONMATCH_FUNC void FontWindowAnimator__Load1(FontWindowAnimator *work, FontWindow *file, u32 flags, u32 archiveID, u16 fileID, u16 startX, u16 startY, u16 sizeX, u16 sizeY, BOOL useEngineB,
                               u8 bgID, u8 paletteRow, u16 startTile, u16 fillTile)
{
#ifdef NON_MATCHING
    FontWindowAnimator__Release(work);
    FontAnimatorCore__LoadFont(&work->base, file);

    work->flags = flags;

    void *background = FontWindow__GetFileFromArchive(file, archiveID, fileID);
    FontWindowFrame__SetupBackground(&work->frame, archiveID, background, FONTWINDOWFRAME_FLAG_NONE, startX, startY, sizeX, sizeY, useEngineB, bgID, paletteRow, startTile, fillTile);
    FontWindowAnimator__UpdateFrameFlags(work);

    work->type       = FONTWINDOWANIMATOR_TYPE_BACKGROUND;
    work->useEngineB = useEngineB;
    work->bg.bgID    = bgID;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x24
	mov r5, r0
	mov r7, r1
	mov r4, r2
	mov r6, r3
	bl FontWindowAnimator__Release
	mov r0, r5
	mov r1, r7
	bl FontAnimatorCore__LoadFont
	str r4, [r5, #8]
	mov r0, r7
	ldrb r4, [sp, #0x50]
	mov r1, r6
	ldrh r2, [sp, #0x38]
	bl FontWindow__GetFileFromArchive
	mov r1, r6
	mov r2, r0
	ldrsh ip, [sp, #0x3c]
	ldrsh r3, [sp, #0x40]
	ldrh r0, [sp, #0x44]
	str ip, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldrh ip, [sp, #0x48]
	ldr r3, [sp, #0x4c]
	ldrb r0, [sp, #0x54]
	str ip, [sp, #0xc]
	str r3, [sp, #0x10]
	str r4, [sp, #0x14]
	str r0, [sp, #0x18]
	ldrh ip, [sp, #0x58]
	ldrh r3, [sp, #0x5c]
	add r0, r5, #0xc
	str ip, [sp, #0x1c]
	str r3, [sp, #0x20]
	mov r3, #0
	bl FontWindowFrame__SetupBackground
	mov r0, r5
	bl FontWindowAnimator__UpdateFrameFlags
	mov r0, #0
	str r0, [r5, #0x44]
	ldr r0, [sp, #0x4c]
	str r0, [r5, #0x48]
	strh r4, [r5, #0x4c]
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes a window of sprites. The places and sizes are in tiles.
NONMATCH_FUNC void FontWindowAnimator__Load2(FontWindowAnimator *work, FontWindow *font, u32 flags, u32 archiveID, u16 fileID, u16 startX, u16 startY, u16 sizeX, u16 sizeY, BOOL useEngineB,
                               u8 oamPriority, u8 oamOrder, u8 paletteRow)
{
#ifdef NON_MATCHING
    FontWindowAnimator__Release(work);
    FontAnimatorCore__LoadFont(&work->base, font);

    work->flags = flags;

    void *background = FontWindow__GetFileFromArchive(font, archiveID, fileID);
    FontWindowFrame__SetupSprites(&work->frame, archiveID, background, FONTWINDOWFRAME_FLAG_NONE, startX, startY, sizeX, sizeY, useEngineB, oamPriority, oamOrder, paletteRow);
    FontWindowAnimator__UpdateFrameFlags(work);

    work->type          = FONTWINDOWANIMATOR_TYPE_SPRITES;
    work->useEngineB    = useEngineB;
    work->sprite.scaleX = FLOAT_TO_FX32(1.0);
    work->sprite.scaleY = FLOAT_TO_FX32(1.0);
    work->sprite.pivotX = 0;
    work->sprite.pivotY = 0;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x20
	mov r4, r0
	mov r7, r1
	mov r6, r2
	mov r5, r3
	bl FontWindowAnimator__Release
	mov r0, r4
	mov r1, r7
	bl FontAnimatorCore__LoadFont
	str r6, [r4, #8]
	mov r0, r7
	mov r1, r5
	ldrh r2, [sp, #0x38]
	bl FontWindow__GetFileFromArchive
	mov r1, r5
	mov r2, r0
	ldrsh ip, [sp, #0x3c]
	ldrsh r3, [sp, #0x40]
	ldrh r0, [sp, #0x44]
	str ip, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldrh ip, [sp, #0x48]
	ldr r3, [sp, #0x4c]
	ldrb r0, [sp, #0x50]
	str ip, [sp, #0xc]
	str r3, [sp, #0x10]
	str r0, [sp, #0x14]
	ldrb ip, [sp, #0x54]
	ldrb r3, [sp, #0x58]
	add r0, r4, #0xc
	str ip, [sp, #0x18]
	str r3, [sp, #0x1c]
	mov r3, #0
	bl FontWindowFrame__SetupSprites
	mov r0, r4
	bl FontWindowAnimator__UpdateFrameFlags
	mov r0, #1
	str r0, [r4, #0x44]
	ldr r1, [sp, #0x4c]
	mov r0, #0x1000
	str r1, [r4, #0x48]
	strh r0, [r4, #0x4c]
	strh r0, [r4, #0x4e]
	mov r0, #0
	strh r0, [r4, #0x50]
	strh r0, [r4, #0x52]
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Gives back the window's memory and leaves it with none
NONMATCH_FUNC void FontWindowAnimator__Release(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    switch (work->type)
    {
        case FONTWINDOWANIMATOR_TYPE_BACKGROUND:
            FontWindowFrame__Release(&work->frame);
            break;

        case FONTWINDOWANIMATOR_TYPE_SPRITES:
            FontWindowFrame__Release(&work->frame);
            break;
    }

    FontAnimatorCore__Release(&work->base);
    FontWindowAnimator__Init(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x44]
	cmp r0, #0
	beq _02059958
	cmp r0, #1
	beq _02059964
	b _0205996C
_02059958:
	add r0, r4, #0xc
	bl FontWindowFrame__Release
	b _0205996C
_02059964:
	add r0, r4, #0xc
	bl FontWindowFrame__Release
_0205996C:
	mov r0, r4
	bl FontAnimatorCore__Release
	mov r0, r4
	bl FontWindowAnimator__Init
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__EnableFlags(FontWindowAnimator *work, u32 flags)
{
#ifdef NON_MATCHING
    work->flags |= flags;
    FontWindowAnimator__UpdateFrameFlags(work);
#else
    // clang-format off
	ldr r2, [r0, #8]
	ldr ip, =FontWindowAnimator__UpdateFrameFlags
	orr r1, r2, r1
	str r1, [r0, #8]
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__DisableFlags(FontWindowAnimator *work, u32 flags)
{
#ifdef NON_MATCHING
    work->flags &= ~flags;
    FontWindowAnimator__UpdateFrameFlags(work);
#else
    // clang-format off
	ldr r2, [r0, #8]
	mvn r1, r1
	and r1, r2, r1
	ldr ip, =FontWindowAnimator__UpdateFrameFlags
	str r1, [r0, #8]
	bx ip
// clang-format on
#endif
}

// Takes to the video memory what isn't there yet
NONMATCH_FUNC void FontWindowAnimator__LoadGraphics(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    FontWindowFrame__LoadGraphics(&work->frame);
#else
    // clang-format off
	ldr ip, =FontWindowFrame__LoadGraphics
	add r0, r0, #0xc
	bx ip
// clang-format on
#endif
}

// Takes everything to the video memory again
NONMATCH_FUNC void FontWindowAnimator__ReloadGraphics(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    if (work->frame.type == FONTWINDOWFRAME_TYPE_BACKGROUND)
        work->frame.bg.loaded = FONTWINDOWFRAME_LOADED_NONE;
    else
        work->frame.sprite.loaded = FONTWINDOWFRAME_LOADED_NONE;

    FontWindowFrame__LoadGraphics(&work->frame);
#else
    // clang-format off
	ldr r1, [r0, #0x20]
	ldr ip, =FontWindowFrame__LoadGraphics
	cmp r1, #0
	mov r1, #0
	streqh r1, [r0, #0x2e]
	strneh r1, [r0, #0x30]
	add r0, r0, #0xc
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__Draw(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    if ((work->flags & FONTWINDOWANIMATOR_FLAG_NO_DRAW) != 0)
        return;

    switch (work->type)
    {
        case FONTWINDOWANIMATOR_TYPE_BACKGROUND:
            break;

        case FONTWINDOWANIMATOR_TYPE_SPRITES:
            FontWindowFrame__SetSpriteScale(&work->frame, work->sprite.scaleX, work->sprite.scaleY, work->sprite.pivotX, work->sprite.pivotY);
            break;
    }

    FontWindowFrame__Draw(&work->frame);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	ldr r0, [r4, #8]
	tst r0, #0x40
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, pc}
	ldr r0, [r4, #0x44]
	cmp r0, #0
	beq _02059A34
	cmp r0, #1
	bne _02059A34
	ldrsh r1, [r4, #0x52]
	add r0, r4, #0xc
	str r1, [sp]
	ldrsh r1, [r4, #0x4c]
	ldrsh r2, [r4, #0x4e]
	ldrsh r3, [r4, #0x50]
	bl FontWindowFrame__SetSpriteScale
_02059A34:
	add r0, r4, #0xc
	bl FontWindowFrame__Draw
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Gets an animation ready, with the window as it is at its start. It doesn't advance until StartAnimating.
NONMATCH_FUNC void FontWindowAnimator__InitAnimation(FontWindowAnimator *work, s32 type, u16 duration, u16 delay, u16 emptyRow)
{
#ifdef NON_MATCHING
    FontWindowAnimator__SetWindowOpen(work);

    work->animType    = type;
    work->isAnimating = FALSE;
    work->duration    = duration;
    work->delay       = delay;
    work->timer       = 0;
    work->emptyRow    = emptyRow;

    startTables[work->type][work->animType](work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r4, r0
	mov r7, r1
	mov r6, r2
	mov r5, r3
	bl FontWindowAnimator__SetWindowOpen
	str r7, [r4, #0x54]
	mov r0, #0
	str r0, [r4, #0x58]
	strh r6, [r4, #0x5c]
	strh r5, [r4, #0x5e]
	ldrh r1, [sp, #0x18]
	strh r0, [r4, #0x60]
	ldr r0, =startTables
	strh r1, [r4, #0x62]
	ldr r2, [r4, #0x44]
	ldr r1, [r4, #0x54]
	ldr r2, [r0, r2, lsl #2]
	mov r0, r4
	ldr r1, [r2, r1, lsl #2]
	blx r1
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__StartAnimating(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    if (!FontWindowAnimator__IsFinishedAnimating(work))
        work->isAnimating = TRUE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl FontWindowAnimator__IsFinishedAnimating
	cmp r0, #0
	moveq r0, #1
	streq r0, [r4, #0x58]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Shows the frame the animation is in and goes on to the next one
NONMATCH_FUNC void FontWindowAnimator__ProcessWindowAnim(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    updateTables[work->type][work->animType](work);

    if (!FontWindowAnimator__IsTimerPaused(work))
        work->timer++;

    if (work->timer > work->delay + work->duration)
        work->isAnimating = FALSE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r3, [r4, #0x44]
	ldr r2, =updateTables
	ldr r1, [r4, #0x54]
	ldr r2, [r2, r3, lsl #2]
	ldr r1, [r2, r1, lsl #2]
	blx r1
	mov r0, r4
	bl FontWindowAnimator__IsTimerPaused
	cmp r0, #0
	ldreqh r0, [r4, #0x60]
	addeq r0, r0, #1
	streqh r0, [r4, #0x60]
	ldrh r1, [r4, #0x5e]
	ldrh r0, [r4, #0x5c]
	ldrh r2, [r4, #0x60]
	add r0, r1, r0
	cmp r2, r0
	movgt r0, #0
	strgt r0, [r4, #0x58]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Ends the animation there is, if any, and leaves the background's scroll to the game
NONMATCH_FUNC void FontWindowAnimator__SetWindowOpen(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    if (work->animType < FONTWINDOWANIMATOR_ANIM_COUNT)
    {
        FontDMAControl__Stop(FontWindow__GetDMAControl(work->base.font));
        work->animType = FONTWINDOWANIMATOR_ANIM_NONE;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x54]
	cmp r0, #6
	ldmgeia sp!, {r4, pc}
	ldr r0, [r4, #4]
	bl FontWindow__GetDMAControl
	bl FontDMAControl__Stop
	mov r0, #7
	str r0, [r4, #0x54]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC BOOL FontWindowAnimator__IsTimerPaused(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    return work->isAnimating == FALSE;
#else
    // clang-format off
	ldr r0, [r0, #0x58]
	cmp r0, #0
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC BOOL FontWindowAnimator__IsFinishedAnimating(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    return work->timer > work->duration + work->delay;
#else
    // clang-format off
	ldrh r2, [r0, #0x5c]
	ldrh r1, [r0, #0x5e]
	ldrh r3, [r0, #0x60]
	add r0, r2, r1
	cmp r3, r0
	movgt r0, #1
	movle r0, #0
	bx lr
// clang-format on
#endif
}

// Takes a background's window off the screen
NONMATCH_FUNC void FontWindowAnimator__SetWindowClosed(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    FontWindowFrame__ClearMappings(&work->frame);
#else
    // clang-format off
	ldr ip, =FontWindowFrame__ClearMappings
	add r0, r0, #0xc
	bx ip
// clang-format on
#endif
}

// Moves a window of sprites, in pixels
NONMATCH_FUNC void FontWindowAnimator__SetSpritePosition(FontWindowAnimator *work, s32 x, s32 y)
{
#ifdef NON_MATCHING
    FontWindowFrame__SetSpritePosition(&work->frame, x, y);
#else
    // clang-format off
	ldr ip, =FontWindowFrame__SetSpritePosition
	add r0, r0, #0xc
	bx ip
// clang-format on
#endif
}

// Gives the window's frame the flags that are for it
NONMATCH_FUNC void FontWindowAnimator__UpdateFrameFlags(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    FontWindowFrameFlags flags = FONTWINDOWFRAME_FLAG_NONE;

    if ((work->flags & FONTWINDOWANIMATOR_FLAG_NO_PALETTE) != 0)
        flags |= FONTWINDOWFRAME_FLAG_NO_PALETTE;

    if ((work->flags & FONTWINDOWANIMATOR_FLAG_NO_PIXELS) != 0)
        flags |= FONTWINDOWFRAME_FLAG_NO_PIXELS;

    if ((work->flags & FONTWINDOWANIMATOR_FLAG_NO_MAPPINGS) != 0)
        flags |= FONTWINDOWFRAME_FLAG_NO_MAPPINGS;

    if ((work->flags & FONTWINDOWANIMATOR_FLAG_LOAD_PALETTE_NOW) != 0)
        flags |= FONTWINDOWFRAME_FLAG_LOAD_PALETTE_NOW;

    if ((work->flags & FONTWINDOWANIMATOR_FLAG_LOAD_PIXELS_NOW) != 0)
        flags |= FONTWINDOWFRAME_FLAG_LOAD_PIXELS_NOW;

    if ((work->flags & FONTWINDOWANIMATOR_FLAG_LOAD_MAPPINGS_NOW) != 0)
        flags |= FONTWINDOWFRAME_FLAG_LOAD_MAPPINGS_NOW;

    work->frame.flags = flags;
#else
    // clang-format off
	ldr r2, [r0, #8]
	mov r1, #0
	tst r2, #1
	orrne r1, r1, #1
	tst r2, #2
	orrne r1, r1, #2
	tst r2, #4
	orrne r1, r1, #4
	tst r2, #8
	orrne r1, r1, #8
	tst r2, #0x10
	orrne r1, r1, #0x10
	tst r2, #0x20
	orrne r1, r1, #0x20
	str r1, [r0, #0xc]
	bx lr
// clang-format on
#endif
}

// The window's lines show its empty row
NONMATCH_FUNC void FontWindowAnimator__StartBackgroundOpen(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    FontDMAControl *control = StartLineScroll(work);

    s16 top    = work->frame.startY * TILE_PIXELS;
    s16 bottom = (work->frame.startY + work->frame.sizeY) * TILE_PIXELS - 1;

    s32 line = ShowRows(control, 0, top, 0);
    line     = ShowEmptyRow(control, work, line, bottom);
    ShowLastRows(control, line);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r5, r0
	ldr r0, [r5, #4]
	bl FontWindow__GetDMAControl
	ldrh r2, [r5, #0x4c]
	ldr r1, [r5, #0x48]
	mov r4, r0
	and r2, r2, #0xff
	bl FontDMAControl__SetBackground
	ldr r1, [r5, #4]
	mov r0, r4
	ldrh r1, [r1, #0x94]
	and r1, r1, #0xff
	bl FontDMAControl__Start
	ldrsh r3, [r5, #0x12]
	ldrh r2, [r5, #0x16]
	mov r1, #0
	mov r0, r3, lsl #0x13
	add r2, r3, r2
	mov r2, r2, lsl #3
	sub r2, r2, #1
	mov r6, r0, asr #0x10
	mov r0, r2, lsl #0x10
	cmp r6, #0
	mov r7, r0, asr #0x10
	ble _02059C54
	mov r0, r4
	mov r3, r1
	and r2, r6, #0xff
	bl FontDMAControl__SetScrollY
	mov r1, r6
_02059C54:
	cmp r7, r1
	ble _02059C74
	ldrsh r3, [r5, #0x62]
	mov r0, r4
	and r1, r1, #0xff
	and r2, r7, #0xff
	bl FontDMAControl__RepeatRow
	mov r1, r7
_02059C74:
	cmp r1, #0xbf
	ldmgeia sp!, {r3, r4, r5, r6, r7, pc}
	mov r0, r4
	and r1, r1, #0xff
	mov r2, #0xbf
	mov r3, #0
	bl FontDMAControl__SetScrollY
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// The whole background is as it is
NONMATCH_FUNC void FontWindowAnimator__StartBackgroundClose(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    FontDMAControl *control = StartLineScroll(work);
    FontDMAControl__SetScrollY(control, 0, LAST_LINE, 0);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #4]
	bl FontWindow__GetDMAControl
	ldrh r2, [r5, #0x4c]
	ldr r1, [r5, #0x48]
	mov r4, r0
	and r2, r2, #0xff
	bl FontDMAControl__SetBackground
	ldr r1, [r5, #4]
	mov r0, r4
	ldrh r1, [r1, #0x94]
	and r1, r1, #0xff
	bl FontDMAControl__Start
	mov r1, #0
	mov r0, r4
	mov r2, #0xbf
	mov r3, r1
	bl FontDMAControl__SetScrollY
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__StartSpriteOpenTop(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    SetSpriteScale(work, FLOAT_TO_FX32(0.0), 0);
#else
    // clang-format off
	mov r1, #0x1000
	strh r1, [r0, #0x4c]
	mov r1, #0
	strh r1, [r0, #0x4e]
	strh r1, [r0, #0x50]
	strh r1, [r0, #0x52]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__StartSpriteOpenCenter(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    SetSpriteScale(work, FLOAT_TO_FX32(0.0), work->frame.sizeY * TILE_PIXELS / 2);
#else
    // clang-format off
	mov r1, #0x1000
	strh r1, [r0, #0x4c]
	mov r1, #0
	strh r1, [r0, #0x4e]
	strh r1, [r0, #0x50]
	ldrh r1, [r0, #0x16]
	mov r1, r1, lsl #2
	strh r1, [r0, #0x52]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__StartSpriteOpenBottom(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    SetSpriteScale(work, FLOAT_TO_FX32(0.0), work->frame.sizeY * TILE_PIXELS);
#else
    // clang-format off
	mov r1, #0x1000
	strh r1, [r0, #0x4c]
	mov r1, #0
	strh r1, [r0, #0x4e]
	strh r1, [r0, #0x50]
	ldrh r1, [r0, #0x16]
	mov r1, r1, lsl #3
	strh r1, [r0, #0x52]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__StartSpriteCloseTop(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    SetSpriteScale(work, FLOAT_TO_FX32(1.0), 0);
#else
    // clang-format off
	mov r1, #0x1000
	strh r1, [r0, #0x4c]
	strh r1, [r0, #0x4e]
	mov r1, #0
	strh r1, [r0, #0x50]
	strh r1, [r0, #0x52]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__StartSpriteCloseCenter(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    SetSpriteScale(work, FLOAT_TO_FX32(1.0), work->frame.sizeY * TILE_PIXELS / 2);
#else
    // clang-format off
	mov r1, #0x1000
	strh r1, [r0, #0x4c]
	strh r1, [r0, #0x4e]
	mov r1, #0
	strh r1, [r0, #0x50]
	ldrh r1, [r0, #0x16]
	mov r1, r1, lsl #2
	strh r1, [r0, #0x52]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__StartSpriteCloseBottom(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    SetSpriteScale(work, FLOAT_TO_FX32(1.0), work->frame.sizeY * TILE_PIXELS);
#else
    // clang-format off
	mov r1, #0x1000
	strh r1, [r0, #0x4c]
	strh r1, [r0, #0x4e]
	mov r1, #0
	strh r1, [r0, #0x50]
	ldrh r1, [r0, #0x16]
	mov r1, r1, lsl #3
	strh r1, [r0, #0x52]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__UpdateBackgroundOpenTop(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    FontWindowAnimator__ScrollFromTop(work, GetProgress(work), work->duration, FONTWINDOWANIMATOR_MODE_STRETCH);
#else
    // clang-format off
	ldrh r3, [r0, #0x60]
	ldrh r1, [r0, #0x5e]
	ldrh r2, [r0, #0x5c]
	ldr ip, =FontWindowAnimator__ScrollFromTop
	subs r1, r3, r1
	movmi r1, #0
	cmp r1, r2
	movgt r1, r2
	mov r3, #0
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__UpdateBackgroundOpenCenter(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    FontWindowAnimator__ScrollFromCenter(work, GetProgress(work), work->duration, FONTWINDOWANIMATOR_MODE_STRETCH);
#else
    // clang-format off
	ldrh r3, [r0, #0x60]
	ldrh r1, [r0, #0x5e]
	ldrh r2, [r0, #0x5c]
	ldr ip, =FontWindowAnimator__ScrollFromCenter
	subs r1, r3, r1
	movmi r1, #0
	cmp r1, r2
	movgt r1, r2
	mov r3, #0
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__UpdateBackgroundOpenBottom(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    FontWindowAnimator__ScrollFromBottom(work, GetProgress(work), work->duration, FONTWINDOWANIMATOR_MODE_STRETCH);
#else
    // clang-format off
	ldrh r3, [r0, #0x60]
	ldrh r1, [r0, #0x5e]
	ldrh r2, [r0, #0x5c]
	ldr ip, =FontWindowAnimator__ScrollFromBottom
	subs r1, r3, r1
	movmi r1, #0
	cmp r1, r2
	movgt r1, r2
	mov r3, #0
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__UpdateBackgroundCloseTop(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    FontWindowAnimator__ScrollFromTop(work, work->duration - GetProgress(work), work->duration, FONTWINDOWANIMATOR_MODE_STRETCH);
#else
    // clang-format off
	ldrh r3, [r0, #0x60]
	ldrh r1, [r0, #0x5e]
	ldrh r2, [r0, #0x5c]
	ldr ip, =FontWindowAnimator__ScrollFromTop
	subs r1, r3, r1
	movmi r1, #0
	cmp r1, r2
	movgt r1, r2
	sub r1, r2, r1
	mov r3, #0
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__UpdateBackgroundCloseCenter(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    FontWindowAnimator__ScrollFromCenter(work, work->duration - GetProgress(work), work->duration, FONTWINDOWANIMATOR_MODE_STRETCH);
#else
    // clang-format off
	ldrh r3, [r0, #0x60]
	ldrh r1, [r0, #0x5e]
	ldrh r2, [r0, #0x5c]
	ldr ip, =FontWindowAnimator__ScrollFromCenter
	subs r1, r3, r1
	movmi r1, #0
	cmp r1, r2
	movgt r1, r2
	sub r1, r2, r1
	mov r3, #0
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__UpdateBackgroundCloseBottom(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    FontWindowAnimator__ScrollFromBottom(work, work->duration - GetProgress(work), work->duration, FONTWINDOWANIMATOR_MODE_STRETCH);
#else
    // clang-format off
	ldrh r3, [r0, #0x60]
	ldrh r1, [r0, #0x5e]
	ldrh r2, [r0, #0x5c]
	ldr ip, =FontWindowAnimator__ScrollFromBottom
	subs r1, r3, r1
	movmi r1, #0
	cmp r1, r2
	movgt r1, r2
	sub r1, r2, r1
	mov r3, #0
	bx ip
// clang-format on
#endif
}

// Shows progress/duration of the window's height, from its top down
NONMATCH_FUNC void FontWindowAnimator__ScrollFromTop(FontWindowAnimator *work, s32 progress, s32 duration, s32 mode)
{
#ifdef NON_MATCHING
    FontDMAControl *control = FontWindow__GetDMAControl(work->base.font);

    s32 height = work->frame.sizeY * TILE_PIXELS - 1;
    s32 shown  = FX32_TO_WHOLE(FX_DivS32(FX32_FROM_WHOLE(height * progress), duration));

    s32 top    = work->frame.startY * TILE_PIXELS;
    s32 bottom = work->frame.sizeY * TILE_PIXELS - 1 + work->frame.startY * TILE_PIXELS;
    s32 end    = top + shown;

    s32 line = ShowRows(control, 0, top, 0);
    if (end > line)
    {
        switch (mode)
        {
            case FONTWINDOWANIMATOR_MODE_STRETCH:
                ShowStretchedRows(control, line, end, top, bottom);
                break;

            case FONTWINDOWANIMATOR_MODE_SCROLL:
                ShowRows(control, line, end, height - shown);
                break;
        }
        line = end;
    }
    line = ShowEmptyRow(control, work, line, bottom);
    ShowLastRows(control, line);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	mov r10, r0
	ldr r0, [r10, #4]
	mov r4, r1
	mov r6, r2
	mov r9, r3
	bl FontWindow__GetDMAControl
	ldrh r2, [r10, #0x16]
	mov r5, r0
	mov r1, r6
	mov r0, r2, lsl #3
	sub r11, r0, #1
	mul r0, r11, r4
	mov r0, r0, lsl #0xc
	bl FX_DivS32
	ldrh r1, [r10, #0x16]
	ldrsh r2, [r10, #0x12]
	mov r4, r0
	mov r0, r1, lsl #3
	mov r6, r2, lsl #3
	sub r0, r0, #1
	cmp r6, #0
	add r7, r6, r4, asr #12
	add r8, r0, r2, lsl #3
	mov r1, #0
	ble _02059F3C
	mov r0, r5
	mov r3, r1
	and r2, r6, #0xff
	bl FontDMAControl__SetScrollY
	mov r1, r6
_02059F3C:
	cmp r7, r1
	ble _02059FA0
	cmp r9, #0
	beq _02059F58
	cmp r9, #1
	beq _02059F80
	b _02059F9C
_02059F58:
	mov r0, r8, lsl #0x10
	mov r3, r6, lsl #0x10
	mov r4, r0, asr #0x10
	mov r0, r5
	and r1, r1, #0xff
	and r2, r7, #0xff
	mov r3, r3, asr #0x10
	str r4, [sp]
	bl FontDMAControl__StretchRows
	b _02059F9C
_02059F80:
	sub r0, r11, r4, asr #12
	mov r3, r0, lsl #0x10
	mov r0, r5
	and r1, r1, #0xff
	and r2, r7, #0xff
	mov r3, r3, lsr #0x10
	bl FontDMAControl__SetScrollY
_02059F9C:
	mov r1, r7
_02059FA0:
	cmp r8, r1
	ble _02059FC0
	ldrsh r3, [r10, #0x62]
	mov r0, r5
	and r1, r1, #0xff
	and r2, r8, #0xff
	bl FontDMAControl__RepeatRow
	mov r1, r8
_02059FC0:
	cmp r1, #0xbf
	ldmgeia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r0, r5
	and r1, r1, #0xff
	mov r2, #0xbf
	mov r3, #0
	bl FontDMAControl__SetScrollY
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Shows progress/duration of the window's height, from its center to both sides
NONMATCH_FUNC void FontWindowAnimator__ScrollFromCenter(FontWindowAnimator *work, s32 progress, s32 duration, s32 mode)
{
#ifdef NON_MATCHING
    FontDMAControl *control = FontWindow__GetDMAControl(work->base.font);

    s32 height = work->frame.sizeY * TILE_PIXELS - 1;
    s32 half   = FX32_TO_WHOLE(FX_DivS32(FX32_FROM_WHOLE(height * progress), duration)) >> 1;

    s32 top    = work->frame.startY * TILE_PIXELS;
    s32 center = top + work->frame.sizeY * TILE_PIXELS / 2;
    s32 bottom = work->frame.sizeY * TILE_PIXELS - 1 + work->frame.startY * TILE_PIXELS;

    s32 line = ShowRows(control, 0, top, 0);
    line     = ShowEmptyRow(control, work, line, center - half);
    switch (mode)
    {
        case FONTWINDOWANIMATOR_MODE_STRETCH:
            line = ShowStretchedRows(control, line, center + half, top, bottom);
            break;

        case FONTWINDOWANIMATOR_MODE_SCROLL:
            line = ShowRows(control, line, center, -((height >> 1) - half));
            line = ShowRows(control, line, center + half, (height >> 1) - half);
            break;
    }
    line = ShowEmptyRow(control, work, line, bottom);
    ShowLastRows(control, line);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0xc
	mov r10, r0
	ldr r0, [r10, #4]
	mov r6, r1
	mov r5, r2
	str r3, [sp, #4]
	bl FontWindow__GetDMAControl
	ldrh r2, [r10, #0x16]
	mov r4, r0
	mov r1, r5
	mov r0, r2, lsl #3
	sub r0, r0, #1
	mul r2, r0, r6
	str r0, [sp, #8]
	mov r0, r2, lsl #0xc
	bl FX_DivS32
	ldrsh r2, [r10, #0x12]
	mov r3, r0, asr #0xc
	ldrh r1, [r10, #0x16]
	mov r5, r2, lsl #3
	cmp r5, #0
	add r7, r5, r1, lsl #2
	mov r0, r1, lsl #3
	sub r0, r0, #1
	add r9, r0, r2, lsl #3
	mov r11, r3, asr #1
	sub r6, r7, r3, asr #1
	add r8, r7, r3, asr #1
	mov r1, #0
	ble _0205A070
	mov r0, r4
	mov r3, r1
	and r2, r5, #0xff
	bl FontDMAControl__SetScrollY
	mov r1, r5
_0205A070:
	cmp r6, r1
	ble _0205A090
	ldrsh r3, [r10, #0x62]
	mov r0, r4
	and r1, r1, #0xff
	and r2, r6, #0xff
	bl FontDMAControl__RepeatRow
	mov r1, r6
_0205A090:
	ldr r0, [sp, #4]
	cmp r0, #0
	beq _0205A0A8
	cmp r0, #1
	beq _0205A0DC
	b _0205A138
_0205A0A8:
	cmp r8, r1
	ble _0205A138
	mov r0, r9, lsl #0x10
	mov r3, r5, lsl #0x10
	mov r5, r0, asr #0x10
	mov r0, r4
	and r1, r1, #0xff
	and r2, r8, #0xff
	mov r3, r3, asr #0x10
	str r5, [sp]
	bl FontDMAControl__StretchRows
	mov r1, r8
	b _0205A138
_0205A0DC:
	cmp r7, r1
	ble _0205A10C
	ldr r0, [sp, #8]
	and r1, r1, #0xff
	rsb r0, r11, r0, asr #1
	rsb r0, r0, #0
	mov r3, r0, lsl #0x10
	mov r0, r4
	and r2, r7, #0xff
	mov r3, r3, lsr #0x10
	bl FontDMAControl__SetScrollY
	mov r1, r7
_0205A10C:
	cmp r8, r1
	ble _0205A138
	ldr r0, [sp, #8]
	and r1, r1, #0xff
	rsb r0, r11, r0, asr #1
	mov r3, r0, lsl #0x10
	mov r0, r4
	and r2, r8, #0xff
	mov r3, r3, lsr #0x10
	bl FontDMAControl__SetScrollY
	mov r1, r8
_0205A138:
	cmp r9, r1
	ble _0205A158
	ldrsh r3, [r10, #0x62]
	mov r0, r4
	and r1, r1, #0xff
	and r2, r9, #0xff
	bl FontDMAControl__RepeatRow
	mov r1, r9
_0205A158:
	cmp r1, #0xbf
	addge sp, sp, #0xc
	ldmgeia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r0, r4
	and r1, r1, #0xff
	mov r2, #0xbf
	mov r3, #0
	bl FontDMAControl__SetScrollY
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Shows progress/duration of the window's height, from its bottom up
NONMATCH_FUNC void FontWindowAnimator__ScrollFromBottom(FontWindowAnimator *work, s32 progress, s32 duration, s32 mode)
{
#ifdef NON_MATCHING
    FontDMAControl *control = FontWindow__GetDMAControl(work->base.font);

    s32 height = work->frame.sizeY * TILE_PIXELS - 1;
    s32 shown  = FX32_TO_WHOLE(FX_DivS32(FX32_FROM_WHOLE(height * progress), duration));

    s32 top    = work->frame.startY * TILE_PIXELS;
    s32 bottom = work->frame.sizeY * TILE_PIXELS - 1 + work->frame.startY * TILE_PIXELS;

    s32 line = ShowRows(control, 0, top, 0);
    line     = ShowEmptyRow(control, work, line, bottom - shown);
    if (bottom > line)
    {
        switch (mode)
        {
            case FONTWINDOWANIMATOR_MODE_STRETCH:
                ShowStretchedRows(control, line, bottom, top, bottom);
                break;

            case FONTWINDOWANIMATOR_MODE_SCROLL:
                ShowRows(control, line, bottom, -(height - shown));
                break;
        }
        line = bottom;
    }
    ShowLastRows(control, line);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	mov r10, r0
	ldr r0, [r10, #4]
	mov r4, r1
	mov r6, r2
	mov r9, r3
	bl FontWindow__GetDMAControl
	ldrh r2, [r10, #0x16]
	mov r5, r0
	mov r1, r6
	mov r0, r2, lsl #3
	sub r11, r0, #1
	mul r0, r11, r4
	mov r0, r0, lsl #0xc
	bl FX_DivS32
	ldrh r1, [r10, #0x16]
	ldrsh r2, [r10, #0x12]
	mov r4, r0
	mov r0, r1, lsl #3
	sub r0, r0, #1
	mov r6, r2, lsl #3
	add r8, r0, r2, lsl #3
	cmp r6, #0
	sub r7, r8, r4, asr #12
	mov r1, #0
	ble _0205A1FC
	mov r0, r5
	mov r3, r1
	and r2, r6, #0xff
	bl FontDMAControl__SetScrollY
	mov r1, r6
_0205A1FC:
	cmp r7, r1
	ble _0205A21C
	ldrsh r3, [r10, #0x62]
	mov r0, r5
	and r1, r1, #0xff
	and r2, r7, #0xff
	bl FontDMAControl__RepeatRow
	mov r1, r7
_0205A21C:
	cmp r8, r1
	ble _0205A284
	cmp r9, #0
	beq _0205A238
	cmp r9, #1
	beq _0205A260
	b _0205A280
_0205A238:
	mov r0, r8, lsl #0x10
	mov r3, r6, lsl #0x10
	mov r4, r0, asr #0x10
	mov r0, r5
	and r1, r1, #0xff
	and r2, r8, #0xff
	mov r3, r3, asr #0x10
	str r4, [sp]
	bl FontDMAControl__StretchRows
	b _0205A280
_0205A260:
	sub r0, r11, r4, asr #12
	rsb r0, r0, #0
	mov r3, r0, lsl #0x10
	mov r0, r5
	and r1, r1, #0xff
	and r2, r8, #0xff
	mov r3, r3, lsr #0x10
	bl FontDMAControl__SetScrollY
_0205A280:
	mov r1, r8
_0205A284:
	cmp r1, #0xbf
	ldmgeia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r0, r5
	and r1, r1, #0xff
	mov r2, #0xbf
	mov r3, #0
	bl FontDMAControl__SetScrollY
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__UpdateSpriteOpen(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    work->sprite.scaleY = FX_Div(GetProgress(work), work->duration);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldrh r2, [r4, #0x60]
	ldrh r0, [r4, #0x5e]
	ldrh r1, [r4, #0x5c]
	subs r0, r2, r0
	movmi r0, #0
	cmp r0, r1
	movgt r0, r1
	bl FX_Div
	strh r0, [r4, #0x4e]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindowAnimator__UpdateSpriteClose(FontWindowAnimator *work)
{
#ifdef NON_MATCHING
    work->sprite.scaleY = FX_Div(work->duration - GetProgress(work), work->duration);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldrh r2, [r4, #0x60]
	ldrh r0, [r4, #0x5e]
	ldrh r1, [r4, #0x5c]
	subs r0, r2, r0
	movmi r0, #0
	cmp r0, r1
	movgt r0, r1
	sub r0, r1, r0
	bl FX_Div
	strh r0, [r4, #0x4e]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}
