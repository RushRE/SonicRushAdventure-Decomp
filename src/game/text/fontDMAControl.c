#include <game/text/fontDMAControl.h>
#include <game/graphics/renderCore.h>
#include <game/system/allocator.h>
#include <game/math/mtMath.h>

// --------------------
// CONSTANTS
// --------------------

#define FONTDMACONTROL_DMA_COUNT 4

#define FONTDMACONTROL_LINES_SIZE    (HW_LCD_HEIGHT * sizeof(u16))     // one scroll on every line
#define FONTDMACONTROL_LINES_SIZE_XY (HW_LCD_HEIGHT * 2 * sizeof(u16)) // both, x and then y

// the ripple's position: a whole turn is 256 steps, with 12 bits of fraction
#define RIPPLE_POS_MASK (FLOAT_TO_FX32(256.0) - 1)

// --------------------
// VARIABLES
// --------------------

// the x scroll of each background, by engine. The y scroll is the next halfword
static const u32 backgroundScrollRegisters[2][4] = {
    { REG_BG0HOFS_ADDR, REG_BG1HOFS_ADDR, REG_BG2HOFS_ADDR, REG_BG3HOFS_ADDR },
    { REG_DB_BG0HOFS_ADDR, REG_DB_BG1HOFS_ADDR, REG_DB_BG2HOFS_ADDR, REG_DB_BG3HOFS_ADDR },
};

// the first quarter of a wave that goes from 0 to 256
static const u8 rippleTable[64] = { 0,  0,  0,  0,  0,  0,  1,  1,  2,  3,  3,  4,  5,  6,  7,  8,  9,  11, 12, 13,  15,  17,
                                    18, 20, 22, 23, 25, 27, 29, 31, 33, 36, 38, 40, 42, 45, 47, 50, 52, 55, 58, 60,  63,  66,
                                    69, 71, 74, 77, 80, 83, 86, 89, 92, 95, 98, 101, 104, 108, 111, 114, 117, 120, 123, 127 };

// --------------------
// FUNCTIONS
// --------------------

NONMATCH_FUNC void FontDMAControl__Init(FontDMAControl *work)
{
#ifdef NON_MATCHING
    MI_CpuClear32(work, sizeof(*work));

    work->useEngineB = FONTDMACONTROL_ID_NONE;
    work->bgID       = FONTDMACONTROL_ID_NONE;
    work->dmaID      = FONTDMACONTROL_ID_NONE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, r4
	mov r0, #0
	mov r2, #0x10
	bl MIi_CpuClear32
	mov r0, #0xff
	strb r0, [r4, #4]
	strb r0, [r4, #5]
	strb r0, [r4, #6]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontDMAControl__InitWithParams(FontDMAControl *work, u8 useEngineB, u8 bgID, FontDMAControlType type)
{
#ifdef NON_MATCHING
    u32 size;

    FontDMAControl__Release(work);

    switch (type)
    {
        case FONTDMACONTROL_TYPE_X:
            size = 2 * FONTDMACONTROL_LINES_SIZE;
            work->flags |= FONTDMACONTROL_FLAG_X;
            break;

        case FONTDMACONTROL_TYPE_Y:
            size = 2 * FONTDMACONTROL_LINES_SIZE;
            work->flags |= FONTDMACONTROL_FLAG_Y;
            break;

        case FONTDMACONTROL_TYPE_XY:
            size = 2 * FONTDMACONTROL_LINES_SIZE_XY;
            work->flags |= FONTDMACONTROL_FLAG_X | FONTDMACONTROL_FLAG_Y;
            break;
    }

    work->useEngineB = useEngineB;
    work->bgID       = bgID;

    work->buffer = HeapAllocHead(HEAP_SYSTEM, size);
    MI_CpuClearFast(work->buffer, size);
    work->lines = work->buffer;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r8, r3
	mov r7, r0
	mov r6, r1
	mov r5, r2
	bl FontDMAControl__Release
	cmp r8, #0
	beq _02051B58
	cmp r8, #1
	beq _02051B6C
	cmp r8, #2
	beq _02051B80
	b _02051B90
_02051B58:
	ldr r0, [r7, #0]
	mov r4, #0x300
	orr r0, r0, #1
	str r0, [r7]
	b _02051B90
_02051B6C:
	ldr r0, [r7, #0]
	mov r4, #0x300
	orr r0, r0, #2
	str r0, [r7]
	b _02051B90
_02051B80:
	ldr r0, [r7, #0]
	mov r4, #0x600
	orr r0, r0, #3
	str r0, [r7]
_02051B90:
	strb r6, [r7, #4]
	mov r0, r4
	strb r5, [r7, #5]
	bl _AllocHeadHEAP_SYSTEM
	str r0, [r7, #0xc]
	mov r1, r0
	mov r2, r4
	mov r0, #0
	bl MIi_CpuClearFast
	ldr r0, [r7, #0xc]
	str r0, [r7, #8]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontDMAControl__Release(FontDMAControl *work)
{
#ifdef NON_MATCHING
    FontDMAControl__Stop(work);

    if (work->buffer != NULL)
        HeapFree(HEAP_SYSTEM, work->buffer);

    FontDMAControl__Init(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl FontDMAControl__Stop
	ldr r0, [r4, #0xc]
	cmp r0, #0
	beq _02051BDC
	bl _FreeHEAP_SYSTEM
_02051BDC:
	mov r0, r4
	bl FontDMAControl__Init
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontDMAControl__SetBackground(FontDMAControl *work, u8 useEngineB, u8 bgID)
{
#ifdef NON_MATCHING
    work->useEngineB = useEngineB;
    work->bgID       = bgID;
#else
    // clang-format off
	strb r1, [r0, #4]
	strb r2, [r0, #5]
	bx lr
// clang-format on
#endif
}

// Starts sending the scrolls to the background with the DMA channel 'id'.
NONMATCH_FUNC void FontDMAControl__Start(FontDMAControl *work, s32 id)
{
#ifdef NON_MATCHING
    u16 *lines;
    u16 *otherLines;
    u32 size;
    u32 dest;

    if (work->dmaID == id)
        return;

    FontDMAControl__Stop(work);

    dest = backgroundScrollRegisters[work->useEngineB][work->bgID];

    if ((work->flags & FONTDMACONTROL_FLAG_X) != 0)
    {
        lines = work->lines;

        if ((work->flags & FONTDMACONTROL_FLAG_Y) != 0)
        {
            size       = 2 * sizeof(u16);
            otherLines = lines + (FONTDMACONTROL_LINES_SIZE_XY / sizeof(u16));
        }
        else
        {
            size       = sizeof(u16);
            otherLines = lines + (FONTDMACONTROL_LINES_SIZE / sizeof(u16));
        }
    }
    else if ((work->flags & FONTDMACONTROL_FLAG_Y) != 0)
    {
        lines      = work->lines;
        otherLines = lines + (FONTDMACONTROL_LINES_SIZE / sizeof(u16));
        size       = sizeof(u16);
        dest += sizeof(u16);
    }

    RenderCore_PrepareDMA(id, lines, otherLines, (void *)dest, size);
    work->dmaID = id;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #4
	mov r8, r0
	ldrb r2, [r8, #6]
	mov r7, r1
	cmp r2, r7
	addeq sp, sp, #4
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, pc}
	bl FontDMAControl__Stop
	ldr r0, [r8, #0]
	ldrb r3, [r8, #4]
	ldr r1, =backgroundScrollRegisters
	ldrb r2, [r8, #5]
	add r1, r1, r3, lsl #4
	tst r0, #1
	ldr r3, [r1, r2, lsl #2]
	beq _02051C54
	ldr r4, [r8, #8]
	tst r0, #2
	movne r6, #4
	addne r5, r4, #0x300
	moveq r6, #2
	addeq r5, r4, #0x180
	b _02051C6C
_02051C54:
	tst r0, #2
	beq _02051C6C
	ldr r4, [r8, #8]
	add r3, r3, #2
	add r5, r4, #0x180
	mov r6, #2
_02051C6C:
	mov r0, r7
	mov r1, r4
	mov r2, r5
	str r6, [sp]
	bl RenderCore_PrepareDMA
	strb r7, [r8, #6]
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontDMAControl__Stop(FontDMAControl *work)
{
#ifdef NON_MATCHING
    if (work->dmaID >= FONTDMACONTROL_DMA_COUNT)
        return;

    RenderCore_StopDMA(work->dmaID);
    work->dmaID = FONTDMACONTROL_ID_NONE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldrb r0, [r4, #6]
	cmp r0, #4
	ldmhsia sp!, {r4, pc}
	bl RenderCore_StopDMA
	mov r0, #0xff
	strb r0, [r4, #6]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontDMAControl__PrepareSwapBuffer(FontDMAControl *work)
{
#ifdef NON_MATCHING
    if (work->lines == NULL)
        return;

    if (work->dmaID >= FONTDMACONTROL_DMA_COUNT)
        return;

    RenderCore_PrepareDMASwapBuffer(work->dmaID);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #8]
	cmp r1, #0
	ldmeqia sp!, {r3, pc}
	ldrb r0, [r0, #6]
	cmp r0, #4
	ldmhsia sp!, {r3, pc}
	bl RenderCore_PrepareDMASwapBuffer
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Sets the x scroll of the lines from 'startLine' to 'endLine', both included.
NONMATCH_FUNC void FontDMAControl__SetScrollX(FontDMAControl *work, u8 startLine, u8 endLine, u16 scroll)
{
#ifdef NON_MATCHING
    if (work->lines == NULL)
        return;

    if (work->dmaID >= FONTDMACONTROL_DMA_COUNT)
        return;

    if ((work->flags & FONTDMACONTROL_FLAG_X) == 0)
        return;

    u16 *lines = RenderCore_GetDMASrc(work->dmaID);

    if ((work->flags & FONTDMACONTROL_FLAG_Y) != 0)
    {
        s32 line;

        lines += 2 * startLine;
        for (line = startLine; line <= endLine; line++)
        {
            *lines = scroll;
            lines += 2;
        }
    }
    else
    {
        MI_CpuFill16(&lines[startLine], scroll, (endLine - startLine + 1) * sizeof(u16));
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	ldr r0, [r7, #8]
	mov r6, r1
	mov r5, r2
	mov r4, r3
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	ldrb r0, [r7, #6]
	cmp r0, #4
	ldmhsia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r1, [r7, #0]
	tst r1, #1
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	bl RenderCore_GetDMASrc
	ldr r1, [r7, #0]
	mov r3, r0
	tst r1, #2
	beq _02051D44
	cmp r6, r5
	add r0, r3, r6, lsl #2
	ldmgtia sp!, {r3, r4, r5, r6, r7, pc}
_02051D30:
	add r6, r6, #1
	cmp r6, r5
	strh r4, [r0], #4
	ble _02051D30
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02051D44:
	sub r0, r5, r6
	add r2, r0, #1
	mov r0, r4
	add r1, r3, r6, lsl #1
	mov r2, r2, lsl #1
	bl MIi_CpuClear16
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Sets the y scroll of the lines from 'startLine' to 'endLine', both included.
NONMATCH_FUNC void FontDMAControl__SetScrollY(FontDMAControl *work, int startLine, int endLine, u16 scroll)
{
#ifdef NON_MATCHING
    if (work->lines == NULL)
        return;

    if (work->dmaID >= FONTDMACONTROL_DMA_COUNT)
        return;

    if ((work->flags & FONTDMACONTROL_FLAG_Y) == 0)
        return;

    u16 *lines = RenderCore_GetDMASrc(work->dmaID);

    if ((work->flags & FONTDMACONTROL_FLAG_X) != 0)
    {
        lines += 2 * startLine + 1;
        for (; startLine <= endLine; startLine++)
        {
            *lines = scroll;
            lines += 2;
        }
    }
    else
    {
        MI_CpuFill16(&lines[startLine], scroll, (endLine - startLine + 1) * sizeof(u16));
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	ldr r0, [r7, #8]
	mov r6, r1
	mov r5, r2
	mov r4, r3
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	ldrb r0, [r7, #6]
	cmp r0, #4
	ldmhsia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r1, [r7, #0]
	tst r1, #2
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	bl RenderCore_GetDMASrc
	ldr r1, [r7, #0]
	mov r3, r0
	tst r1, #1
	beq _02051DD4
	mov r0, r6, lsl #1
	add r0, r0, #1
	cmp r6, r5
	add r0, r3, r0, lsl #1
	ldmgtia sp!, {r3, r4, r5, r6, r7, pc}
_02051DC0:
	add r6, r6, #1
	cmp r6, r5
	strh r4, [r0], #4
	ble _02051DC0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02051DD4:
	sub r0, r5, r6
	add r2, r0, #1
	mov r0, r4
	add r1, r3, r6, lsl #1
	mov r2, r2, lsl #1
	bl MIi_CpuClear16
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Shows the background's rows from 'startRow' to 'endRow' on the lines from 'startLine' to 'endLine', stretched or
// shrunk to fit them.
NONMATCH_FUNC void FontDMAControl__StretchRows(FontDMAControl *work, int startLine, int endLine, int startRow, s16 endRow)
{
#ifdef NON_MATCHING
    if (work->lines == NULL)
        return;

    if (work->dmaID >= FONTDMACONTROL_DMA_COUNT)
        return;

    if ((work->flags & FONTDMACONTROL_FLAG_Y) == 0)
        return;

    u16 *lines = RenderCore_GetDMASrc(work->dmaID);

    fx32 rowStep = FX_DivS32(FX32_FROM_WHOLE(endRow - startRow + 1), endLine - startLine + 1);
    fx32 row     = FX32_FROM_WHOLE(startRow);

    if ((work->flags & FONTDMACONTROL_FLAG_X) != 0)
    {
        lines += 2 * startLine + 1;
        for (; startLine <= endLine; startLine++)
        {
            *lines = FX32_TO_WHOLE(row) - startLine;
            lines += 2;
            row += rowStep;
        }
    }
    else
    {
        lines += startLine;
        for (; startLine <= endLine; startLine++)
        {
            *lines = FX32_TO_WHOLE(row) - startLine;
            lines++;
            row += rowStep;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r8, r0
	ldr r0, [r8, #8]
	mov r7, r1
	mov r6, r2
	mov r5, r3
	cmp r0, #0
	ldmeqia sp!, {r4, r5, r6, r7, r8, pc}
	ldrb r0, [r8, #6]
	cmp r0, #4
	ldmhsia sp!, {r4, r5, r6, r7, r8, pc}
	ldr r1, [r8, #0]
	tst r1, #2
	ldmeqia sp!, {r4, r5, r6, r7, r8, pc}
	bl RenderCore_GetDMASrc
	ldrsh r2, [sp, #0x18]
	sub r1, r6, r7
	mov r4, r0
	sub r0, r2, r5
	add r0, r0, #1
	mov r0, r0, lsl #0xc
	add r1, r1, #1
	bl FX_DivS32
	ldr r1, [r8, #0]
	mov r3, r5, lsl #0xc
	tst r1, #1
	beq _02051E8C
	mov r1, r7, lsl #1
	add r1, r1, #1
	cmp r7, r6
	add r2, r4, r1, lsl #1
	ldmgtia sp!, {r4, r5, r6, r7, r8, pc}
_02051E70:
	rsb r1, r7, r3, asr #12
	add r7, r7, #1
	cmp r7, r6
	strh r1, [r2], #4
	add r3, r3, r0
	ble _02051E70
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
_02051E8C:
	cmp r7, r6
	add r2, r4, r7, lsl #1
	ldmgtia sp!, {r4, r5, r6, r7, r8, pc}
_02051E98:
	rsb r1, r7, r3, asr #12
	add r7, r7, #1
	cmp r7, r6
	strh r1, [r2], #2
	add r3, r3, r0
	ble _02051E98
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Shows the same row of the background on all the lines from 'startLine' to 'endLine'.
NONMATCH_FUNC void FontDMAControl__RepeatRow(FontDMAControl *work, int startLine, int endLine, u16 row)
{
#ifdef NON_MATCHING
    if (work->lines == NULL)
        return;

    if (work->dmaID >= FONTDMACONTROL_DMA_COUNT)
        return;

    if ((work->flags & FONTDMACONTROL_FLAG_Y) == 0)
        return;

    u16 *lines = RenderCore_GetDMASrc(work->dmaID);

    s16 scroll = row - startLine;
    if ((work->flags & FONTDMACONTROL_FLAG_X) != 0)
    {
        lines += 2 * startLine + 1;
        for (; startLine <= endLine; startLine++)
        {
            *lines = scroll;
            scroll--;
            lines += 2;
        }
    }
    else
    {
        lines += startLine;
        for (; startLine <= endLine; startLine++)
        {
            *lines = scroll;
            scroll--;
            lines++;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	ldr r0, [r7, #8]
	mov r5, r1
	mov r4, r2
	mov r6, r3
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	ldrb r0, [r7, #6]
	cmp r0, #4
	ldmhsia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r1, [r7, #0]
	tst r1, #2
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	bl RenderCore_GetDMASrc
	sub r1, r6, r5
	ldr r2, [r7, #0]
	mov r1, r1, lsl #0x10
	tst r2, #1
	mov r2, r1, asr #0x10
	beq _02051F3C
	mov r1, r5, lsl #1
	add r1, r1, #1
	cmp r5, r4
	add r1, r0, r1, lsl #1
	ldmgtia sp!, {r3, r4, r5, r6, r7, pc}
_02051F1C:
	sub r0, r2, #1
	add r5, r5, #1
	mov r0, r0, lsl #0x10
	strh r2, [r1], #4
	cmp r5, r4
	mov r2, r0, asr #0x10
	ble _02051F1C
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02051F3C:
	cmp r5, r4
	add r1, r0, r5, lsl #1
	ldmgtia sp!, {r3, r4, r5, r6, r7, pc}
_02051F48:
	sub r0, r2, #1
	add r5, r5, #1
	mov r0, r0, lsl #0x10
	strh r2, [r1], #2
	cmp r5, r4
	mov r2, r0, asr #0x10
	ble _02051F48
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Sets the x scroll of the lines from 'startLine' to 'endLine' to a wave.
// Going down, 'offset' is where the wave is centered, 'amplitude' how wide it is and 'posStep' how much it advances;
// each one changes by its own step. The wave ends on the line where the amplitude goes below 0.
NONMATCH_FUNC void FontDMAControl__SetHubWaterRipple(FontDMAControl *work, u8 startLine, u8 endLine, s32 offset, s32 offsetStep, s32 amplitude, s32 amplitudeStep, s32 posStep,
                                       s32 posAcceleration, int startPos)
{
#ifdef NON_MATCHING
    if (work->lines == NULL)
        return;

    if (work->dmaID >= FONTDMACONTROL_DMA_COUNT)
        return;

    if ((work->flags & FONTDMACONTROL_FLAG_X) == 0)
        return;

    s32 line   = startLine;
    s32 pos    = startPos & RIPPLE_POS_MASK;
    u16 *lines = RenderCore_GetDMASrc(work->dmaID);

    if ((work->flags & FONTDMACONTROL_FLAG_Y) != 0)
    {
        for (lines += 2 * line; line <= endLine; lines += 2)
        {
            *lines = FontDMAControl__GetRippleValue(FX32_TO_WHOLE(pos), amplitude) + FX32_TO_WHOLE(offset);

            pos += posStep;
            offset += offsetStep;

            amplitude += amplitudeStep;
            if (amplitude < 0)
                break;

            line++;

            posStep += posAcceleration;
            if (posStep < 0)
                posStep = 0;
        }
    }
    else
    {
        for (lines += line; line <= endLine; lines++)
        {
            *lines = FontDMAControl__GetRippleValue(FX32_TO_WHOLE(pos), amplitude) + FX32_TO_WHOLE(offset);

            pos += posStep;
            offset += offsetStep;

            amplitude += amplitudeStep;
            if (amplitude < 0)
                break;

            // here the wave also ends when it stops advancing; with both scrolls it goes on
            posStep += posAcceleration;
            if (posStep < 0)
                break;

            line++;
        }
    }

    if (line <= endLine)
        FontDMAControl__SetScrollX(work, line, endLine, FX32_TO_WHOLE(offset));
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	str r0, [sp]
	ldr r0, [r0, #8]
	ldr r11, [sp, #0x28]
	cmp r0, #0
	ldr r0, [sp, #0x30]
	ldr r7, [sp, #0x2c]
	str r0, [sp, #0x30]
	ldr r0, [sp, #0x38]
	ldr r6, [sp, #0x34]
	ldr r5, [sp, #0x3c]
	mov r10, r1
	mov r9, r2
	mov r8, r3
	str r0, [sp, #0x38]
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, [sp]
	ldrb r0, [r0, #6]
	cmp r0, #4
	ldmhsia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r1, [sp]
	ldr r1, [r1, #0]
	tst r1, #1
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r1, =0x000FFFFF
	and r5, r5, r1
	bl RenderCore_GetDMASrc
	ldr r1, [sp]
	ldr r1, [r1, #0]
	tst r1, #2
	beq _02052038
	cmp r10, r9
	add r4, r0, r10, lsl #2
	bgt _02052088
_02051FF0:
	mov r1, r7
	mov r0, r5, asr #0xc
	bl FontDMAControl__GetRippleValue
	add r0, r0, r8, asr #12
	strh r0, [r4]
	ldr r0, [sp, #0x30]
	add r5, r5, r6
	add r8, r8, r11
	adds r7, r7, r0
	bmi _02052088
	ldr r0, [sp, #0x38]
	add r10, r10, #1
	adds r6, r6, r0
	movmi r6, #0
	cmp r10, r9
	add r4, r4, #4
	ble _02051FF0
	b _02052088
_02052038:
	cmp r10, r9
	add r4, r0, r10, lsl #1
	bgt _02052088
_02052044:
	mov r1, r7
	mov r0, r5, asr #0xc
	bl FontDMAControl__GetRippleValue
	add r0, r0, r8, asr #12
	strh r0, [r4]
	ldr r0, [sp, #0x30]
	add r5, r5, r6
	add r8, r8, r11
	adds r7, r7, r0
	bmi _02052088
	ldr r0, [sp, #0x38]
	adds r6, r6, r0
	bmi _02052088
	add r10, r10, #1
	cmp r10, r9
	add r4, r4, #2
	ble _02052044
_02052088:
	cmp r10, r9
	ldmgtia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r3, r8, lsl #4
	ldr r0, [sp]
	mov r2, r9
	and r1, r10, #0xff
	mov r3, r3, lsr #0x10
	bl FontDMAControl__SetScrollX
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Adds the same wave to the x scrolls in 'lines', a buffer with both scrolls.
NONMATCH_FUNC void FontDMAControl__AddRipple(u16 *lines, int startLine, int endLine, s32 offset, s32 offsetStep, s32 amplitude, s32 amplitudeStep, s32 posStep, s32 posAcceleration,
                               int startPos)
{
#ifdef NON_MATCHING
    s32 pos = startPos & RIPPLE_POS_MASK;

    for (lines += 2 * startLine; startLine <= endLine; lines += 2)
    {
        *lines += (u16)(FontDMAControl__GetRippleValue(FX32_TO_WHOLE(pos), amplitude) + FX32_TO_WHOLE(offset));

        pos += posStep;
        offset += offsetStep;

        amplitude += amplitudeStep;
        if (amplitude < 0)
            break;

        startLine++;

        posStep += posAcceleration;
        if (posStep < 0)
            posStep = 0;
    }

    for (; startLine <= endLine; startLine++)
    {
        *lines += (u16)FX32_TO_WHOLE(offset);
        lines += 2;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	ldr r5, [sp, #0x3c]
	ldr r4, =0x000FFFFF
	mov r10, r1
	and r5, r5, r4
	add r4, r0, r10, lsl #2
	ldr r0, [sp, #0x30]
	mov r9, r2
	str r0, [sp, #0x30]
	ldr r0, [sp, #0x38]
	mov r8, r3
	cmp r10, r9
	ldr r11, [sp, #0x28]
	ldr r7, [sp, #0x2c]
	ldr r6, [sp, #0x34]
	str r0, [sp, #0x38]
	bgt _02052144
_020520F4:
	mov r1, r7
	mov r0, r5, asr #0xc
	bl FontDMAControl__GetRippleValue
	add r0, r0, r8, asr #12
	ldrh r1, [r4, #0]
	mov r0, r0, lsl #0x10
	add r5, r5, r6
	add r0, r1, r0, lsr #16
	strh r0, [r4]
	ldr r0, [sp, #0x30]
	add r8, r8, r11
	adds r7, r7, r0
	bmi _02052144
	ldr r0, [sp, #0x38]
	add r10, r10, #1
	adds r6, r6, r0
	movmi r6, #0
	cmp r10, r9
	add r4, r4, #4
	ble _020520F4
_02052144:
	cmp r10, r9
	ldmgtia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r0, r8, asr #0xc
	mov r0, r0, lsl #0x10
_02052154:
	ldrh r1, [r4, #0]
	add r10, r10, #1
	cmp r10, r9
	add r1, r1, r0, lsr #16
	strh r1, [r4], #4
	ble _02052154
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// The wave's value at 'pos', which is from 0 to 255 for a whole turn. It goes from -'amplitude' / 2 up to 'amplitude' / 2, in pixels.
NONMATCH_FUNC s16 FontDMAControl__GetRippleValue(u8 pos, s32 amplitude)
{
#ifdef NON_MATCHING
    s32 value;
    s32 index = pos;

    // the second half is the first one backwards
    if (index >= 128)
        index = 255 - index;

    // and the second quarter is the first one upside down
    if (index < 64)
        value = rippleTable[index];
    else
        value = 256 - rippleTable[127 - index];

    return ((value - 128) * (amplitude >> 8)) >> 12;
#else
    // clang-format off
	and r2, r0, #0xff
	cmp r2, #0x80
	rsbge r2, r2, #0xff
	cmp r2, #0x40
	ldrlt r0, =rippleTable
	ldrltb r0, [r0, r2]
	blt _020521A0
	ldr r0, =rippleTable
	rsb r2, r2, #0x7f
	ldrb r0, [r0, r2]
	rsb r0, r0, #0x100
_020521A0:
	sub r2, r0, #0x80
	mov r0, r1, asr #8
	mul r0, r2, r0
	mov r0, r0, lsl #4
	mov r0, r0, asr #0x10
	bx lr
// clang-format on
#endif
}
