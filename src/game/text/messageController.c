#include <game/text/messageController.h>
#include <game/graphics/tilePixels.h>
#include <game/graphics/tileHelpers.h>

// --------------------
// CONSTANTS
// --------------------

#define MESSAGECONTROLLER_TILE_SHIFT 3    // pixels across a tile, as a shift
#define MESSAGECONTROLLER_TILE_BYTES 0x20 // 8 x 8 pixels of 4 bits

#define MESSAGECONTROLLER_TEXT_LENGTH 16 // characters read at a time to measure a line

// --------------------
// INLINE FUNCTIONS
// --------------------

// The character that comes next.
RUSH_INLINE u32 GetNextCharacter(MessageController *work)
{
    return MPC__GetCharacterFromOffset(work->mpcFile, work->sequenceID, work->dialogID, work->mpcLineID, work->mpcTextOffset);
}

// Writes a character of the font, if any of it is inside the pixels, and moves the position past it.
RUSH_INLINE void WriteCharacter(MessageController *work, u32 character, s32 height)
{
    s32 advance = FontFile__GetCharXAdvance(work->fontFile, character);

    s16 x = work->position.x;
    if (x < TILE_TO_PIXEL(work->width))
    {
        s16 y = work->position.y;
        if (y < TILE_TO_PIXEL(work->height) && x + advance > 0 && y + height > 0)
            MessageController__Draw(work, FontFile__GetPixels(work->fontFile, character), x, y, advance, height);
    }

    work->position.x += advance;
    work->mpcTextOffset++;
}

// --------------------
// FUNCTIONS
// --------------------

NONMATCH_FUNC void MessageController__Init(MessageController *work)
{
#ifdef NON_MATCHING
    MI_CpuClear32(work, sizeof(*work));

    work->alignment     = MESSAGE_ALIGN_LEFT;
    work->sequenceID    = MESSAGECONTROLLER_NONE;
    work->dialogID      = MESSAGECONTROLLER_NONE;
    work->mpcLineID     = MESSAGECONTROLLER_NONE;
    work->mpcTextOffset = MESSAGECONTROLLER_NONE;
    work->mpcFile       = NULL;
    work->fontFile      = NULL;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, r4
	mov r0, #0
	mov r2, #0x74
	bl MIi_CpuClear32
	mov r1, #0
	ldr r0, =0x0000FFFF
	str r1, [r4, #0x28]
	strh r0, [r4, #0xc]
	strh r0, [r4, #0xe]
	strh r0, [r4, #0x10]
	strh r0, [r4, #0x12]
	str r1, [r4, #0x64]
	str r1, [r4, #0x68]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void MessageController__SetFont(MessageController *work, void *file)
{
#ifdef NON_MATCHING
    MessageController__InitFunc(work);
    work->fontFile = file;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	mov r4, r1
	bl MessageController__InitFunc
	str r4, [r5, #0x68]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void MessageController__LoadMPCFile(MessageController *work, void *file)
{
#ifdef NON_MATCHING
    work->mpcFile = file;
#else
    // clang-format off
	str r1, [r0, #0x64]
	bx lr
// clang-format on
#endif
}

// 'pixels' is where the text is written, of 'width' by 'height' tiles. With 'blockShiftY' at 0 they are a plain row after row of
// tiles, and 'blockShiftX' doesn't count.
NONMATCH_FUNC void MessageController__Setup(MessageController *work, void *pixels, s32 width, s32 height, u16 blockShiftX, u16 blockShiftY, BOOL transparent)
{
#ifdef NON_MATCHING
    if (blockShiftY == 0)
        blockShiftX = 0;

    work->pixels      = pixels;
    work->pixelSize   = width * height * MESSAGECONTROLLER_TILE_BYTES;
    work->width       = width;
    work->height      = height;
    work->transparent = transparent;

    work->blockShiftX    = blockShiftX;
    work->blockShiftY    = blockShiftY;
    work->blockSize      = (1 << blockShiftX) * (1 << blockShiftY) * MESSAGECONTROLLER_TILE_BYTES;
    work->blockWidth     = 1 << (work->blockShiftX + MESSAGECONTROLLER_TILE_SHIFT);
    work->blockHeight    = 1 << (work->blockShiftY + MESSAGECONTROLLER_TILE_SHIFT);
    work->blockMaskX     = 0xFFFF << (work->blockShiftX + MESSAGECONTROLLER_TILE_SHIFT);
    work->blockMaskY     = 0xFFFF << (work->blockShiftY + MESSAGECONTROLLER_TILE_SHIFT);
    work->blocksPerRow   = width >> work->blockShiftX;
    work->blockTileWidth = work->blockWidth >> MESSAGECONTROLLER_TILE_SHIFT;

    work->fontPixelHeight = FontFile__GetPixelHeight(work->fontFile);
    work->colorOffset     = 0;

    if (MessageController__GetSequenceCount(work) != 0)
        MessageController__SetSequence(work, 0);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldrh r5, [sp, #0x14]
	mov r4, r0
	ldrh lr, [sp, #0x14]
	cmp r5, #0
	moveq r0, #0
	streqh r0, [sp, #0x10]
	mul r0, r2, r3
	ldrh r5, [sp, #0x10]
	mov ip, #1
	str r1, [r4, #0x34]
	mov r0, r0, lsl #5
	str r0, [r4, #0x38]
	strh r2, [r4, #0x3c]
	mov r1, ip, lsl r5
	mov r0, ip, lsl lr
	mul r0, r1, r0
	ldr r1, [sp, #0x18]
	strh r3, [r4, #0x3e]
	str r1, [r4, #0x40]
	strh r5, [r4, #0x44]
	strh lr, [r4, #0x46]
	mov r0, r0, lsl #5
	str r0, [r4, #0x48]
	ldrh r0, [r4, #0x44]
	rsb r1, ip, #0x10000
	add r0, r0, #3
	mov r0, ip, lsl r0
	strh r0, [r4, #0x4c]
	ldrh r0, [r4, #0x46]
	add r0, r0, #3
	mov r0, ip, lsl r0
	strh r0, [r4, #0x4e]
	ldrh r0, [r4, #0x44]
	add r0, r0, #3
	mov r0, r1, lsl r0
	strh r0, [r4, #0x50]
	ldrh r0, [r4, #0x46]
	add r0, r0, #3
	mov r0, r1, lsl r0
	strh r0, [r4, #0x52]
	ldrh r0, [r4, #0x44]
	mov r0, r2, asr r0
	strh r0, [r4, #0x54]
	ldrh r0, [r4, #0x4c]
	mov r0, r0, asr #3
	strh r0, [r4, #0x56]
	ldr r0, [r4, #0x68]
	bl FontFile__GetPixelHeight
	strh r0, [r4, #0x30]
	mov r1, #0
	mov r0, r4
	strh r1, [r4, #0x32]
	bl MessageController__GetSequenceCount
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r4
	mov r1, #0
	bl MessageController__SetSequence
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Moves the text to start at 'startY', and what is still to be written of it.
NONMATCH_FUNC void MessageController__AdvanceLine(MessageController *work, s16 startY)
{
#ifdef NON_MATCHING
    work->startY = startY;
    work->position.y += work->startY - work->lineStart.y;
    work->lineStart.y = work->startY;
#else
    // clang-format off
	strh r1, [r0, #0x2e]
	ldrsh r2, [r0, #0x2e]
	ldrsh r1, [r0, #6]
	ldrsh r3, [r0, #0xa]
	sub r1, r2, r1
	add r1, r3, r1
	strh r1, [r0, #0xa]
	ldrsh r1, [r0, #0x2e]
	strh r1, [r0, #6]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void MessageController__SetColorOffset(MessageController *work, u16 colorOffset)
{
#ifdef NON_MATCHING
    work->colorOffset = colorOffset;
#else
    // clang-format off
	strh r1, [r0, #0x32]
	bx lr
// clang-format on
#endif
}

// 'startX' is counted from where the alignment puts a line.
NONMATCH_FUNC void MessageController__InitStartPos(MessageController *work, MessageAlignment alignment, s16 startX)
{
#ifdef NON_MATCHING
    work->alignment = alignment;
    work->startX    = startX;

    s16 lineStart = MessageController__GetStartPos(TILE_TO_PIXEL(work->width), MessageController__GetLineWidth(work), work->alignment, work->startX);
    work->position.x += lineStart - work->lineStart.x;
    work->lineStart.x = lineStart;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	str r1, [r4, #0x28]
	strh r2, [r4, #0x2c]
	bl MessageController__GetLineWidth
	ldrh ip, [r4, #0x3c]
	mov r1, r0
	ldrsh r3, [r4, #0x2c]
	ldr r2, [r4, #0x28]
	mov r0, ip, lsl #3
	bl MessageController__GetStartPos
	ldrsh r1, [r4, #4]
	ldrsh r2, [r4, #8]
	sub r1, r0, r1
	add r1, r2, r1
	strh r1, [r4, #8]
	strh r0, [r4, #4]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// The callback clears the pixels in place of the controller.
NONMATCH_FUNC void MessageController__SetClearPixelCallback(MessageController *work, MessageClearCallback callback, void *context)
{
#ifdef NON_MATCHING
    work->clearPixelCallback = callback;
    work->clearPixelContext  = context;
#else
    // clang-format off
	str r1, [r0, #0x58]
	str r2, [r0, #0x60]
	bx lr
// clang-format on
#endif
}

// The callback is called for each character of the text that is neither in the font nor a command of the text itself.
NONMATCH_FUNC void MessageController__SetCallback(MessageController *work, MessageCommandCallback callback, void *context)
{
#ifdef NON_MATCHING
    work->callback        = callback;
    work->callbackContext = context;
#else
    // clang-format off
	str r1, [r0, #0x70]
	str r2, [r0, #0x6c]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void MessageController__InitFunc(MessageController *work)
{
#ifdef NON_MATCHING
    MessageController__Init(work);
#else
    // clang-format off
	ldr ip, =MessageController__Init
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC u32 MessageController__GetSequenceCount(MessageController *work)
{
#ifdef NON_MATCHING
    if (work->mpcFile == NULL)
        return 0;

    return MPC__GetSequenceCount(work->mpcFile);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r0, [r0, #0x64]
	cmp r0, #0
	moveq r0, #0
	ldmeqia sp!, {r3, pc}
	bl MPC__GetSequenceCount
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void MessageController__SetSequence(MessageController *work, u16 id)
{
#ifdef NON_MATCHING
    work->sequenceID = id;
    MessageController__SetDialog(work, 0);
#else
    // clang-format off
	ldr ip, =MessageController__SetDialog
	strh r1, [r0, #0xc]
	mov r1, #0
	bx ip
// clang-format on
#endif
}

// MESSAGECONTROLLER_NONE if it isn't one of the file's.
NONMATCH_FUNC u16 MessageController__GetCurrentSequence(MessageController *work)
{
#ifdef NON_MATCHING
    u16 id = work->sequenceID;

    if (id >= MessageController__GetSequenceCount(work))
        id = MESSAGECONTROLLER_NONE;

    return id;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldrh r4, [r0, #0xc]
	bl MessageController__GetSequenceCount
	cmp r4, r0
	ldrhs r4, =0x0000FFFF
	mov r0, r4
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC u16 MessageController__GetSequenceDialogCount(MessageController *work)
{
#ifdef NON_MATCHING
    return MPC__GetSequenceDialogCount(work->mpcFile, work->sequenceID);
#else
    // clang-format off
	ldr ip, =MPC__GetSequenceDialogCount
	ldrh r1, [r0, #0xc]
	ldr r0, [r0, #0x64]
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void MessageController__SetDialog(MessageController *work, u16 id)
{
#ifdef NON_MATCHING
    work->dialogID     = id;
    work->dialogLength = MPC__GetDialogLength(work->mpcFile, work->sequenceID, work->dialogID);
    MessageController__SetLineID(work, 0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	strh r1, [r4, #0xe]
	ldrh r1, [r4, #0xc]
	ldrh r2, [r4, #0xe]
	ldr r0, [r4, #0x64]
	bl MPC__GetDialogLength
	strh r0, [r4, #0x14]
	mov r0, r4
	mov r1, #0
	bl MessageController__SetLineID
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC u16 MessageController__GetDialogID(MessageController *work)
{
#ifdef NON_MATCHING
    return work->dialogID;
#else
    // clang-format off
	ldrh r0, [r0, #0xe]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC u16 MessageController__GetDialogLineCount(MessageController *work)
{
#ifdef NON_MATCHING
    return MPC__GetDialogLineCount(work->mpcFile, work->sequenceID, work->dialogID);
#else
    // clang-format off
	ldr ip, =MPC__GetDialogLineCount
	ldrh r1, [r0, #0xc]
	ldrh r2, [r0, #0xe]
	ldr r0, [r0, #0x64]
	bx ip
// clang-format on
#endif
}

// Goes to the start of a line of the dialog, on clear pixels.
NONMATCH_FUNC void MessageController__SetLineID(MessageController *work, u16 id)
{
#ifdef NON_MATCHING
    work->mpcLineID     = id;
    work->mpcTextOffset = 0;
    work->lineLength    = MPC__GetLineLength(work->mpcFile, work->sequenceID, work->dialogID, work->mpcLineID);

    work->position.x  = MessageController__GetStartPos(TILE_TO_PIXEL(work->width), MessageController__GetLineWidth(work), work->alignment, work->startX);
    work->lineStart.x = work->position.x;
    work->position.y  = work->startY;
    work->lineStart.y = work->startY;

    MessageController__ClearPixels(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	strh r1, [r4, #0x10]
	mov r0, #0
	strh r0, [r4, #0x12]
	ldrh r1, [r4, #0xc]
	ldrh r2, [r4, #0xe]
	ldrh r3, [r4, #0x10]
	ldr r0, [r4, #0x64]
	bl MPC__GetLineLength
	strh r0, [r4, #0x16]
	mov r0, r4
	bl MessageController__GetLineWidth
	ldrh r2, [r4, #0x3c]
	mov r1, r0
	ldrsh r3, [r4, #0x2c]
	mov r0, r2, lsl #3
	ldr r2, [r4, #0x28]
	bl MessageController__GetStartPos
	strh r0, [r4, #8]
	ldrsh r1, [r4, #8]
	mov r0, r4
	strh r1, [r4, #4]
	ldrsh r1, [r4, #0x2e]
	strh r1, [r4, #0xa]
	strh r1, [r4, #6]
	bl MessageController__ClearPixels
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC s32 MessageController__GetLineWidth(MessageController *work)
{
#ifdef NON_MATCHING
    return MessageController__GetLineWidthEx(work->mpcFile, work->sequenceID, work->dialogID, work->mpcLineID, work->fontFile);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x68]
	str r1, [sp]
	ldrh r1, [r0, #0xc]
	ldrh r2, [r0, #0xe]
	ldrh r3, [r0, #0x10]
	ldr r0, [r0, #0x64]
	bl MessageController__GetLineWidthEx
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void MessageController__SetPosition(MessageController *work, s16 x, s16 y)
{
#ifdef NON_MATCHING
    work->position.x = x;
    work->position.y = y;
#else
    // clang-format off
	strh r1, [r0, #8]
	strh r2, [r0, #0xa]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void MessageController__SetPosX(MessageController *work, s16 x)
{
#ifdef NON_MATCHING
    work->position.x = x;
#else
    // clang-format off
	strh r1, [r0, #8]
	bx lr
// clang-format on
#endif
}

// Either one can be NULL.
NONMATCH_FUNC void MessageController__GetPosition(MessageController *work, s16 *x, s16 *y)
{
#ifdef NON_MATCHING
    if (x != NULL)
        *x = work->position.x;

    if (y != NULL)
        *y = work->position.y;
#else
    // clang-format off
	cmp r1, #0
	ldrnesh r3, [r0, #8]
	strneh r3, [r1]
	cmp r2, #0
	ldrnesh r0, [r0, #0xa]
	strneh r0, [r2]
	bx lr
// clang-format on
#endif
}

// Writes the next 'count' characters of the dialog, or all that is left of it if it is 0.
NONMATCH_FUNC void MessageController__LoadCharacters(MessageController *work, s32 count)
{
#ifdef NON_MATCHING
    if (count == 0)
        count = MESSAGECONTROLLER_NONE;

    s32 height = FontFile__GetPixelHeight(work->fontFile);
    s32 right  = work->position.x;
    s32 left   = right;

    s32 written = 0;
    while (written < count)
    {
        u32 character = GetNextCharacter(work);

        if (MPC__CheckRegularCharacter(work->mpcFile, character))
        {
            WriteCharacter(work, character, height);
            right = work->position.x;
            written++;
            continue;
        }

        s32 command = MPC__GetSpecialCharacter(work->mpcFile, character);
        if (MPC__ShouldRunCallback(work->mpcFile, character))
        {
            MessageController__RunCallback(work, command);
            work->mpcTextOffset++;
        }
        else if (command == MPC_COMMAND_NEW_LINE)
        {
            work->mpcLineID++;
            work->lineLength    = MPC__GetLineLength(work->mpcFile, work->sequenceID, work->dialogID, work->mpcLineID);
            work->mpcTextOffset = 0;

            MessageController__ExtendLineRect(work, left, right, work->position.y, height);
            MessageController__CommitLineRect(work);

            s32 lineWidth =
                MessageController__GetLineWidthEx(work->mpcFile, work->sequenceID, work->dialogID, work->mpcLineID, work->fontFile);
            work->lineStart.x = MessageController__GetStartPos(TILE_TO_PIXEL(work->width), lineWidth, work->alignment, work->startX);
            work->position.x  = work->lineStart.x;
            work->position.y += work->fontPixelHeight;

            right = work->position.x;
            left  = right;
        }
        else
        {
            if ((u16)command == MPC_COMMAND_DIALOG_END || (u16)command == MPC_COMMAND_SEQUENCE_END)
            {
                MessageController__ExtendLineRect(work, left, right, work->position.y, height);
                MessageController__CommitLineRect(work);
                right = 0;
                left  = 0;
            }
            break;
        }
    }

    MessageController__ExtendLineRect(work, left, right, work->position.y, height);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x10
	mov r10, r0
	movs r0, r1
	ldreq r0, =0x0000FFFF
	str r1, [sp, #8]
	streq r0, [sp, #8]
	ldr r0, [r10, #0x68]
	bl FontFile__GetPixelHeight
	ldrsh r6, [r10, #8]
	mov r7, r0
	ldr r0, [sp, #8]
	mov r11, r6
	cmp r0, #0
	mov r5, #0
	ble _02054140
	mov r0, r7, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp, #0xc]
_02053F40:
	ldrh r0, [r10, #0x12]
	str r0, [sp]
	ldrh r1, [r10, #0xc]
	ldrh r2, [r10, #0xe]
	ldrh r3, [r10, #0x10]
	ldr r0, [r10, #0x64]
	bl MPC__GetCharacterFromOffset
	mov r4, r0
	ldr r0, [r10, #0x64]
	mov r1, r4
	bl MPC__CheckRegularCharacter
	cmp r0, #0
	bne _020540B0
	ldr r0, [r10, #0x64]
	mov r1, r4
	bl MPC__GetSpecialCharacter
	mov r8, r0
	ldr r0, [r10, #0x64]
	mov r1, r4
	bl MPC__ShouldRunCallback
	cmp r0, #0
	beq _02053FB4
	mov r0, r10
	mov r1, r8
	bl MessageController__RunCallback
	ldrh r0, [r10, #0x12]
	add r0, r0, #1
	strh r0, [r10, #0x12]
	b _02054134
_02053FB4:
	cmp r8, #0
	bne _02054068
	ldrh r0, [r10, #0x10]
	add r0, r0, #1
	strh r0, [r10, #0x10]
	ldrh r1, [r10, #0xc]
	ldrh r2, [r10, #0xe]
	ldrh r3, [r10, #0x10]
	ldr r0, [r10, #0x64]
	bl MPC__GetLineLength
	strh r0, [r10, #0x16]
	mov r0, #0
	strh r0, [r10, #0x12]
	ldr r0, [sp, #0xc]
	mov r1, r11
	str r0, [sp]
	ldrsh r3, [r10, #0xa]
	mov r0, r10
	mov r2, r6
	bl MessageController__ExtendLineRect
	mov r0, r10
	bl MessageController__CommitLineRect
	ldr r0, [r10, #0x68]
	str r0, [sp]
	ldrh r1, [r10, #0xc]
	ldrh r2, [r10, #0xe]
	ldrh r3, [r10, #0x10]
	ldr r0, [r10, #0x64]
	bl MessageController__GetLineWidthEx
	mov r1, r0
	ldrh r0, [r10, #0x3c]
	ldrsh r3, [r10, #0x2c]
	ldr r2, [r10, #0x28]
	mov r0, r0, lsl #3
	bl MessageController__GetStartPos
	strh r0, [r10, #4]
	ldrsh r0, [r10, #4]
	strh r0, [r10, #8]
	ldrsh r1, [r10, #0xa]
	ldrh r0, [r10, #0x30]
	add r0, r1, r0
	strh r0, [r10, #0xa]
	ldrsh r6, [r10, #8]
	mov r11, r6
	b _02054134
_02054068:
	add r0, r8, #0xff
	add r0, r0, #0xff00
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #1
	bhi _02054140
	ldr r0, [sp, #0xc]
	mov r1, r11
	str r0, [sp]
	ldrsh r3, [r10, #0xa]
	mov r0, r10
	mov r2, r6
	bl MessageController__ExtendLineRect
	mov r0, r10
	bl MessageController__CommitLineRect
	mov r6, #0
	mov r11, r6
	b _02054140
_020540B0:
	ldr r0, [r10, #0x68]
	mov r1, r4
	bl FontFile__GetCharXAdvance
	ldrsh r8, [r10, #8]
	ldrh r1, [r10, #0x3c]
	mov r6, r0
	cmp r8, r1, lsl #3
	ldrltsh r9, [r10, #0xa]
	ldrlth r0, [r10, #0x3e]
	cmplt r9, r0, lsl #3
	bge _02054114
	add r0, r8, r6
	cmp r0, #0
	addgt r0, r9, r7
	cmpgt r0, #0
	ble _02054114
	ldr r0, [r10, #0x68]
	mov r1, r4
	bl FontFile__GetPixels
	mov r1, r0
	mov r2, r8
	mov r3, r9
	mov r0, r10
	stmia sp, {r6, r7}
	bl MessageController__Draw
_02054114:
	ldrsh r0, [r10, #8]
	add r5, r5, #1
	add r0, r0, r6
	strh r0, [r10, #8]
	ldrh r0, [r10, #0x12]
	ldrsh r6, [r10, #8]
	add r0, r0, #1
	strh r0, [r10, #0x12]
_02054134:
	ldr r0, [sp, #8]
	cmp r5, r0
	blt _02053F40
_02054140:
	mov r0, r7, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp]
	ldrsh r3, [r10, #0xa]
	mov r0, r10
	mov r1, r11
	mov r2, r6
	bl MessageController__ExtendLineRect
	add sp, sp, #0x10
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// The same, but it doesn't go past the end of the line.
NONMATCH_FUNC void MessageController__LoadLineCharacters(MessageController *work, s32 count)
{
#ifdef NON_MATCHING
    if (count == 0)
        count = MESSAGECONTROLLER_NONE;

    s32 height = FontFile__GetPixelHeight(work->fontFile);
    s32 right  = work->position.x;
    s32 left   = right;

    s32 written = 0;
    while (written < count)
    {
        u32 character = GetNextCharacter(work);

        if (MPC__CheckRegularCharacter(work->mpcFile, character))
        {
            WriteCharacter(work, character, height);
            right = work->position.x;
            written++;
            continue;
        }

        u32 command = MPC__GetSpecialCharacter(work->mpcFile, character);
        if (MPC__ShouldRunCallback(work->mpcFile, character))
        {
            MessageController__RunCallback(work, command);
            work->mpcTextOffset++;
        }
        else
        {
            if (command <= MPC_COMMAND_SEQUENCE_END)
            {
                MessageController__ExtendLineRect(work, left, right, work->position.y, height);
                MessageController__CommitLineRect(work);
                right = 0;
                left  = 0;
            }
            break;
        }
    }

    MessageController__ExtendLineRect(work, left, right, work->position.y, height);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0xc
	mov r10, r0
	ldr r0, [r10, #0x68]
	movs r11, r1
	ldreq r11, =0x0000FFFF
	bl FontFile__GetPixelHeight
	ldrsh r6, [r10, #8]
	mov r7, r0
	cmp r11, #0
	str r6, [sp, #8]
	mov r5, #0
	ble _020542DC
_020541A0:
	ldrh r0, [r10, #0x12]
	str r0, [sp]
	ldrh r1, [r10, #0xc]
	ldrh r2, [r10, #0xe]
	ldrh r3, [r10, #0x10]
	ldr r0, [r10, #0x64]
	bl MPC__GetCharacterFromOffset
	mov r4, r0
	ldr r0, [r10, #0x64]
	mov r1, r4
	bl MPC__CheckRegularCharacter
	cmp r0, #0
	bne _02054250
	ldr r0, [r10, #0x64]
	mov r1, r4
	bl MPC__GetSpecialCharacter
	mov r8, r0
	ldr r0, [r10, #0x64]
	mov r1, r4
	bl MPC__ShouldRunCallback
	cmp r0, #0
	beq _02054214
	mov r0, r10
	mov r1, r8
	bl MessageController__RunCallback
	ldrh r0, [r10, #0x12]
	add r0, r0, #1
	strh r0, [r10, #0x12]
	b _020542D4
_02054214:
	cmp r8, #2
	bhi _020542DC
	mov r0, r7, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp]
	ldrsh r3, [r10, #0xa]
	ldr r1, [sp, #8]
	mov r0, r10
	mov r2, r6
	bl MessageController__ExtendLineRect
	mov r0, r10
	bl MessageController__CommitLineRect
	mov r6, #0
	str r6, [sp, #8]
	b _020542DC
_02054250:
	ldr r0, [r10, #0x68]
	mov r1, r4
	bl FontFile__GetCharXAdvance
	ldrsh r8, [r10, #8]
	ldrh r1, [r10, #0x3c]
	mov r6, r0
	cmp r8, r1, lsl #3
	ldrltsh r9, [r10, #0xa]
	ldrlth r0, [r10, #0x3e]
	cmplt r9, r0, lsl #3
	bge _020542B4
	add r0, r8, r6
	cmp r0, #0
	addgt r0, r9, r7
	cmpgt r0, #0
	ble _020542B4
	ldr r0, [r10, #0x68]
	mov r1, r4
	bl FontFile__GetPixels
	mov r1, r0
	mov r0, r10
	mov r2, r8
	mov r3, r9
	stmia sp, {r6, r7}
	bl MessageController__Draw
_020542B4:
	ldrsh r0, [r10, #8]
	add r5, r5, #1
	add r0, r0, r6
	strh r0, [r10, #8]
	ldrh r0, [r10, #0x12]
	ldrsh r6, [r10, #8]
	add r0, r0, #1
	strh r0, [r10, #0x12]
_020542D4:
	cmp r5, r11
	blt _020541A0
_020542DC:
	mov r0, r7, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp]
	ldrsh r3, [r10, #0xa]
	ldr r1, [sp, #8]
	mov r0, r10
	mov r2, r6
	bl MessageController__ExtendLineRect
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// The text has got to the end of the sequence's last dialog.
NONMATCH_FUNC BOOL MessageController__IsLastDialog(MessageController *work)
{
#ifdef NON_MATCHING
    u32 character = GetNextCharacter(work);

    if (!MPC__IsSpecialCharacter(work->mpcFile, character))
        return FALSE;

    return MPC__GetSpecialCharacter(work->mpcFile, character) == MPC_COMMAND_SEQUENCE_END;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldrh r0, [r5, #0x12]
	str r0, [sp]
	ldrh r1, [r5, #0xc]
	ldrh r2, [r5, #0xe]
	ldrh r3, [r5, #0x10]
	ldr r0, [r5, #0x64]
	bl MPC__GetCharacterFromOffset
	mov r4, r0
	ldr r0, [r5, #0x64]
	mov r1, r4
	bl MPC__IsSpecialCharacter
	cmp r0, #0
	moveq r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r5, #0x64]
	mov r1, r4
	bl MPC__GetSpecialCharacter
	cmp r0, #2
	moveq r0, #1
	movne r0, #0
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// The text has got to the end of the dialog.
NONMATCH_FUNC BOOL MessageController__IsEndOfLine(MessageController *work)
{
#ifdef NON_MATCHING
    u32 character = GetNextCharacter(work);

    if (!MPC__IsSpecialCharacter(work->mpcFile, character))
        return FALSE;

    s32 command = MPC__GetSpecialCharacter(work->mpcFile, character);
    return command == MPC_COMMAND_DIALOG_END || command == MPC_COMMAND_SEQUENCE_END;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldrh r0, [r5, #0x12]
	str r0, [sp]
	ldrh r1, [r5, #0xc]
	ldrh r2, [r5, #0xe]
	ldrh r3, [r5, #0x10]
	ldr r0, [r5, #0x64]
	bl MPC__GetCharacterFromOffset
	mov r4, r0
	ldr r0, [r5, #0x64]
	mov r1, r4
	bl MPC__IsSpecialCharacter
	cmp r0, #0
	moveq r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r5, #0x64]
	mov r1, r4
	bl MPC__GetSpecialCharacter
	cmp r0, #1
	moveq r0, #1
	ldmeqia sp!, {r3, r4, r5, pc}
	cmp r0, #2
	moveq r0, #1
	movne r0, #0
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void MessageController__AdvanceDialog(MessageController *work)
{
#ifdef NON_MATCHING
    s32 dialogID = work->dialogID + 1;

    if (dialogID < MessageController__GetSequenceDialogCount(work))
        MessageController__SetDialog(work, dialogID);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldrh r1, [r5, #0xe]
	add r4, r1, #1
	bl MessageController__GetSequenceDialogCount
	cmp r4, r0
	ldmgeia sp!, {r3, r4, r5, pc}
	mov r1, r4, lsl #0x10
	mov r0, r5
	mov r1, r1, lsr #0x10
	bl MessageController__SetDialog
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void MessageController__AdvanceLineID(MessageController *work)
{
#ifdef NON_MATCHING
    s32 lineID = work->mpcLineID + 1;

    if (lineID < MessageController__GetDialogLineCount(work))
        MessageController__SetLineID(work, lineID);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldrh r1, [r5, #0x10]
	add r4, r1, #1
	bl MessageController__GetDialogLineCount
	cmp r4, r0
	ldmgeia sp!, {r3, r4, r5, pc}
	mov r1, r4, lsl #0x10
	mov r0, r5
	mov r1, r1, lsr #0x10
	bl MessageController__SetLineID
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void MessageController__ClearPixels(MessageController *work)
{
#ifdef NON_MATCHING
    if (work->clearedPixels)
        return;

    if (work->clearPixelCallback != NULL)
        work->clearPixelCallback(work->clearPixelContext);
    else
        MI_CpuClearFast(work->pixels, work->pixelSize);

    DC_StoreRange(work->pixels, work->pixelSize);

    work->clearedPixels = TRUE;
    MessageController__SetAllChanged(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x5c]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	ldr r1, [r4, #0x58]
	cmp r1, #0
	beq _02054458
	ldr r0, [r4, #0x60]
	blx r1
	b _02054468
_02054458:
	ldr r1, [r4, #0x34]
	ldr r2, [r4, #0x38]
	mov r0, #0
	bl MIi_CpuClearFast
_02054468:
	ldr r0, [r4, #0x34]
	ldr r1, [r4, #0x38]
	bl DC_StoreRange
	mov r1, #1
	mov r0, r4
	str r1, [r4, #0x5c]
	bl MessageController__SetAllChanged
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC BOOL MessageController__HasChangedRect(MessageController *work)
{
#ifdef NON_MATCHING
    return work->changedRect.left < work->changedRect.right && work->changedRect.top < work->changedRect.bottom;
#else
    // clang-format off
	ldrh r2, [r0, #0x18]
	ldrh r1, [r0, #0x1c]
	cmp r2, r1
	movhs r0, #0
	bxhs lr
	ldrh r1, [r0, #0x1a]
	ldrh r0, [r0, #0x1e]
	cmp r1, r0
	movlo r0, #1
	movhs r0, #0
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC BOOL MessageController__HasLineRect(MessageController *work)
{
#ifdef NON_MATCHING
    return work->lineRect.left < work->lineRect.right && work->lineRect.top < work->lineRect.bottom;
#else
    // clang-format off
	ldrh r2, [r0, #0x20]
	ldrh r1, [r0, #0x24]
	cmp r2, r1
	movhs r0, #0
	bxhs lr
	ldrh r1, [r0, #0x22]
	ldrh r0, [r0, #0x26]
	cmp r1, r0
	movlo r0, #1
	movhs r0, #0
	bx lr
// clang-format on
#endif
}

// Copies what has changed since the last call, and starts over. Either one can be NULL.
NONMATCH_FUNC void MessageController__TakeRects(MessageController *work, FontRect *changedRect, FontRect *lineRect)
{
#ifdef NON_MATCHING
    if (changedRect != NULL)
        MI_CpuCopy32(&work->changedRect, changedRect, sizeof(*changedRect));

    if (lineRect != NULL)
        MI_CpuCopy32(&work->lineRect, lineRect, sizeof(*lineRect));

    MessageController__ClearRects(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	mov r4, r2
	cmp r1, #0
	beq _02054500
	add r0, r5, #0x18
	mov r2, #8
	bl MIi_CpuCopy32
_02054500:
	cmp r4, #0
	beq _02054518
	mov r1, r4
	add r0, r5, #0x20
	mov r2, #8
	bl MIi_CpuCopy32
_02054518:
	mov r0, r5
	bl MessageController__ClearRects
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// The pixels across a line. The commands in it don't take any.
NONMATCH_FUNC s32 MessageController__GetLineWidthEx(void *mpcFile, u16 sequenceID, u16 dialogID, u16 lineID, void *fontFile)
{
#ifdef NON_MATCHING
    u16 text[MESSAGECONTROLLER_TEXT_LENGTH];

    u32 lineLength = MPC__GetLineLength(mpcFile, sequenceID, dialogID, lineID);

    u16 width = 0;
    for (u16 offset = 0; offset < lineLength; offset += MESSAGECONTROLLER_TEXT_LENGTH)
    {
        u32 length = MPC__GetText(mpcFile, sequenceID, dialogID, lineID, offset, MESSAGECONTROLLER_TEXT_LENGTH, text);

        for (u16 i = 0; i < length; i++)
        {
            if (MPC__CheckRegularCharacter(mpcFile, text[i]))
                width += FontFile__GetCharXAdvance(fontFile, text[i]);
        }
    }

    return width;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x38
	str r1, [sp, #0xc]
	str r2, [sp, #0x10]
	mov r10, r0
	str r3, [sp, #0x14]
	ldr r9, [sp, #0x60]
	bl MPC__GetLineLength
	mov r6, #0
	movs r11, r0
	mov r5, r6
	beq _020545E4
	add r4, sp, #0x18
_02054558:
	str r5, [sp]
	mov r0, #0x10
	str r0, [sp, #4]
	ldr r1, [sp, #0xc]
	ldr r2, [sp, #0x10]
	mov r0, r10
	str r4, [sp, #8]
	ldr r3, [sp, #0x14]
	bl MPC__GetText
	movs r7, r0
	mov r8, #0
	beq _020545D0
_02054588:
	mov r0, r8, lsl #1
	ldrh r1, [r4, r0]
	mov r0, r10
	bl MPC__CheckRegularCharacter
	cmp r0, #0
	beq _020545BC
	mov r0, r8, lsl #1
	ldrh r1, [r4, r0]
	mov r0, r9
	bl FontFile__GetCharXAdvance
	add r0, r6, r0
	mov r0, r0, lsl #0x10
	mov r6, r0, lsr #0x10
_020545BC:
	add r0, r8, #1
	mov r0, r0, lsl #0x10
	cmp r7, r0, lsr #16
	mov r8, r0, lsr #0x10
	bhi _02054588
_020545D0:
	add r0, r5, #0x10
	mov r0, r0, lsl #0x10
	cmp r11, r0, lsr #16
	mov r5, r0, lsr #0x10
	bhi _02054558
_020545E4:
	mov r0, r6
	add sp, sp, #0x38
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Where a line has to start.
NONMATCH_FUNC s16 MessageController__GetStartPos(s32 areaWidth, s32 lineWidth, MessageAlignment alignment, s16 startX)
{
#ifdef NON_MATCHING
    switch (alignment)
    {
        case MESSAGE_ALIGN_LEFT:
            return startX;

        case MESSAGE_ALIGN_CENTER:
            return startX + ((areaWidth - lineWidth) >> 1);

        case MESSAGE_ALIGN_RIGHT:
            return startX + (areaWidth - lineWidth);
    }

    return 0;
#else
    // clang-format off
	cmp r2, #0
	beq _0205460C
	cmp r2, #1
	beq _02054614
	cmp r2, #2
	beq _02054628
	b _0205463C
_0205460C:
	mov r0, r3
	bx lr
_02054614:
	sub r0, r0, r1
	add r0, r3, r0, asr #1
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	bx lr
_02054628:
	sub r0, r0, r1
	add r0, r3, r0
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	bx lr
_0205463C:
	mov r0, #0
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void MessageController__ClearRects(MessageController *work)
{
#ifdef NON_MATCHING
    MI_CpuClear32(&work->changedRect, sizeof(work->changedRect));
    MI_CpuClear32(&work->lineRect, sizeof(work->lineRect));
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x18
	mov r0, #0
	mov r2, #8
	bl MIi_CpuClear32
	add r1, r4, #0x20
	mov r0, #0
	mov r2, #8
	bl MIi_CpuClear32
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void MessageController__SetAllChanged(MessageController *work)
{
#ifdef NON_MATCHING
    work->changedRect.left   = 0;
    work->changedRect.top    = 0;
    work->changedRect.right  = TILE_TO_PIXEL(work->width);
    work->changedRect.bottom = TILE_TO_PIXEL(work->height);

    MI_CpuClear32(&work->lineRect, sizeof(work->lineRect));
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov ip, r0
	mov r0, #0
	strh r0, [ip, #0x18]
	strh r0, [ip, #0x1a]
	ldrh r3, [ip, #0x3c]
	add r1, ip, #0x20
	mov r2, #8
	mov r3, r3, lsl #3
	strh r3, [ip, #0x1c]
	ldrh r3, [ip, #0x3e]
	mov r3, r3, lsl #3
	strh r3, [ip, #0x1e]
	bl MIi_CpuClear32
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Adds what the current line has changed to what the lines before have, and starts it over.
NONMATCH_FUNC void MessageController__CommitLineRect(MessageController *work)
{
#ifdef NON_MATCHING
    if (work->changedRect.left == work->changedRect.right || work->changedRect.top == work->changedRect.bottom)
    {
        MI_CpuCopy16(&work->lineRect, &work->changedRect, sizeof(work->changedRect));
    }
    else
    {
        if (work->lineRect.left < work->changedRect.left)
            work->changedRect.left = work->lineRect.left;

        if (work->lineRect.right > work->changedRect.right)
            work->changedRect.right = work->lineRect.right;

        if (work->lineRect.top < work->changedRect.top)
            work->changedRect.top = work->lineRect.top;

        if (work->lineRect.bottom > work->changedRect.bottom)
            work->changedRect.bottom = work->lineRect.bottom;
    }

    MI_CpuClear32(&work->lineRect, sizeof(work->lineRect));
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldrh r2, [r4, #0x18]
	ldrh r0, [r4, #0x1c]
	cmp r2, r0
	ldrneh r1, [r4, #0x1a]
	ldrneh r0, [r4, #0x1e]
	cmpne r1, r0
	bne _020546E4
	add r0, r4, #0x20
	add r1, r4, #0x18
	mov r2, #8
	bl MIi_CpuCopy16
	b _02054720
_020546E4:
	ldrh r0, [r4, #0x20]
	cmp r0, r2
	strloh r0, [r4, #0x18]
	ldrh r1, [r4, #0x24]
	ldrh r0, [r4, #0x1c]
	cmp r1, r0
	strhih r1, [r4, #0x1c]
	ldrh r1, [r4, #0x22]
	ldrh r0, [r4, #0x1a]
	cmp r1, r0
	strloh r1, [r4, #0x1a]
	ldrh r1, [r4, #0x26]
	ldrh r0, [r4, #0x1e]
	cmp r1, r0
	strhih r1, [r4, #0x1e]
_02054720:
	add r1, r4, #0x20
	mov r0, #0
	mov r2, #8
	bl MIi_CpuClear32
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Adds what has been written of the current line, cut to what is inside the pixels.
NONMATCH_FUNC void MessageController__ExtendLineRect(MessageController *work, s16 left, s16 right, s16 top, s16 height)
{
#ifdef NON_MATCHING
    if (height <= 0)
        return;

    if (left > right)
    {
        s16 swap = left;
        left     = right;
        right    = swap;
    }

    s32 areaWidth  = TILE_TO_PIXEL(work->width);
    s32 areaHeight = TILE_TO_PIXEL(work->height);

    if (top + height <= 0 || top >= areaHeight)
        return;

    if (left < 0)
        left = 0;
    else if (left >= areaWidth)
        left = areaWidth;

    if (right < 0)
        right = 0;
    else if (right >= areaWidth)
        right = areaWidth;

    if (top < 0)
    {
        height += top;
        top = 0;
    }
    else if (top + height > areaHeight)
    {
        height = areaHeight - top;
    }

    if (left == right)
        return;

    if (work->lineRect.left == work->lineRect.right || work->lineRect.top == work->lineRect.bottom)
    {
        work->lineRect.left   = left;
        work->lineRect.right  = right;
        work->lineRect.top    = top;
        work->lineRect.bottom = top + height;
    }
    else
    {
        s32 bottom = top + height;

        if (left < work->lineRect.left)
            work->lineRect.left = left;

        if (right > work->lineRect.right)
            work->lineRect.right = right;

        if (top < work->lineRect.top)
            work->lineRect.top = top;

        if (bottom > work->lineRect.bottom)
            work->lineRect.bottom = bottom;
    }

    MessageController__TrimLineRect(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr ip, [sp, #0x10]
	cmp ip, #0
	ldmleia sp!, {r3, r4, r5, pc}
	cmp r1, r2
	movgt r4, r1
	movgt r1, r2
	movgt r2, r4
	ldrh r4, [r0, #0x3c]
	add lr, r3, ip
	cmp lr, #0
	mov r5, r4, lsl #3
	ldrh r4, [r0, #0x3e]
	ldmleia sp!, {r3, r4, r5, pc}
	cmp r3, r4, lsl #3
	ldmgeia sp!, {r3, r4, r5, pc}
	cmp r1, #0
	movlt r1, #0
	blt _0205478C
	cmp r1, r5
	movge r1, r5, lsl #0x10
	movge r1, r1, asr #0x10
_0205478C:
	cmp r2, #0
	movlt r2, #0
	blt _020547A4
	cmp r2, r5
	movge r2, r5, lsl #0x10
	movge r2, r2, asr #0x10
_020547A4:
	cmp r3, #0
	bge _020547C0
	add r3, ip, r3
	mov r3, r3, lsl #0x10
	mov ip, r3, asr #0x10
	mov r3, #0
	b _020547D0
_020547C0:
	cmp lr, r4, lsl #3
	rsbgt r4, r3, r4, lsl #3
	movgt ip, r4, lsl #0x10
	movgt ip, ip, asr #0x10
_020547D0:
	cmp r1, r2
	ldmeqia sp!, {r3, r4, r5, pc}
	ldrh r5, [r0, #0x20]
	ldrh r4, [r0, #0x24]
	cmp r5, r4
	ldrneh r4, [r0, #0x22]
	ldrneh lr, [r0, #0x26]
	cmpne r4, lr
	bne _0205480C
	strh r1, [r0, #0x20]
	strh r2, [r0, #0x24]
	strh r3, [r0, #0x22]
	add r1, r3, ip
	strh r1, [r0, #0x26]
	b _0205483C
_0205480C:
	cmp r1, r5
	strlth r1, [r0, #0x20]
	ldrh r1, [r0, #0x24]
	cmp r2, r1
	strgth r2, [r0, #0x24]
	ldrh r1, [r0, #0x22]
	add r2, r3, ip
	cmp r3, r1
	strlth r3, [r0, #0x22]
	ldrh r1, [r0, #0x26]
	cmp r2, r1
	strgth r2, [r0, #0x26]
_0205483C:
	bl MessageController__TrimLineRect
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Drops the current line's rect if the finished lines' already holds it all.
// When it only sticks out by one side the original means to keep just that part, but it copies one edge of the line's rect over the
// other instead of taking the finished lines' edge, and the rect that is left is an empty one.
NONMATCH_FUNC void MessageController__TrimLineRect(MessageController *work)
{
#ifdef NON_MATCHING
    u16 changedLeft   = work->changedRect.left;
    u16 changedTop    = work->changedRect.top;
    u16 changedRight  = work->changedRect.right;
    u16 changedBottom = work->changedRect.bottom;

    u16 lineLeft   = work->lineRect.left;
    u16 lineTop    = work->lineRect.top;
    u16 lineRight  = work->lineRect.right;
    u16 lineBottom = work->lineRect.bottom;

    if (lineLeft >= changedRight || lineRight <= changedLeft || lineTop >= changedBottom || lineBottom <= changedTop)
        return;

    BOOL insideX = lineLeft >= changedLeft && lineRight <= changedRight;
    BOOL insideY = lineTop >= changedTop && lineBottom <= changedBottom;

    if (insideX && insideY)
    {
        MI_CpuClear32(&work->lineRect, sizeof(work->lineRect));
        return;
    }

    BOOL aroundX = changedLeft > lineLeft && changedRight < lineRight;
    BOOL aroundY = changedTop > lineTop && changedBottom < lineBottom;

    if (insideX && !aroundY)
    {
        if (lineTop < changedTop)
            work->lineRect.bottom = lineTop;
        else
            work->lineRect.top = lineBottom;
    }

    if (insideY && !aroundX)
    {
        if (work->lineRect.left < work->changedRect.left)
            work->lineRect.right = work->lineRect.left;
        else
            work->lineRect.left = work->lineRect.right;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	ldrh lr, [r0, #0x1c]
	ldrh ip, [r0, #0x20]
	cmp ip, lr
	ldmhsia sp!, {r4, r5, r6, r7, r8, pc}
	ldrh r3, [r0, #0x18]
	ldrh r4, [r0, #0x24]
	cmp r4, r3
	ldmlsia sp!, {r4, r5, r6, r7, r8, pc}
	ldrh r7, [r0, #0x1e]
	ldrh r6, [r0, #0x22]
	cmp r6, r7
	ldmhsia sp!, {r4, r5, r6, r7, r8, pc}
	ldrh r5, [r0, #0x1a]
	ldrh r8, [r0, #0x26]
	cmp r8, r5
	ldmlsia sp!, {r4, r5, r6, r7, r8, pc}
	cmp ip, r3
	mov r1, #0
	blo _0205489C
	cmp r4, lr
	movls r1, #1
_0205489C:
	cmp r6, r5
	mov r2, #0
	blo _020548B0
	cmp r8, r7
	movls r2, #1
_020548B0:
	cmp r1, #0
	cmpne r2, #0
	beq _020548D0
	add r1, r0, #0x20
	mov r0, #0
	mov r2, #8
	bl MIi_CpuClear32
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
_020548D0:
	cmp r3, ip
	mov r3, #0
	bls _020548E4
	cmp lr, r4
	movlo r3, #1
_020548E4:
	cmp r5, r6
	mov ip, #0
	bls _020548F8
	cmp r7, r8
	movlo ip, #1
_020548F8:
	cmp r1, #0
	beq _02054914
	cmp ip, #0
	bne _02054914
	cmp r6, r5
	strloh r6, [r0, #0x26]
	strhsh r8, [r0, #0x22]
_02054914:
	cmp r2, #0
	ldmeqia sp!, {r4, r5, r6, r7, r8, pc}
	cmp r3, #0
	ldmneia sp!, {r4, r5, r6, r7, r8, pc}
	ldrh r2, [r0, #0x20]
	ldrh r1, [r0, #0x18]
	cmp r2, r1
	strloh r2, [r0, #0x24]
	ldrhsh r1, [r0, #0x24]
	strhsh r1, [r0, #0x20]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void MessageController__RunCallback(MessageController *work, s32 command)
{
#ifdef NON_MATCHING
    if (work->callback != NULL)
        work->callback(command, work, work->callbackContext);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov ip, r0
	ldr r3, [ip, #0x70]
	cmp r3, #0
	ldmeqia sp!, {r3, pc}
	ldr r2, [ip, #0x6c]
	mov r0, r1
	mov r1, ip
	blx r3
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Copies a character's pixels, cut to what is inside the text's, to each of the blocks it falls on.
NONMATCH_FUNC void MessageController__Draw(MessageController *work, void *charPixels, s16 x, s16 y, u16 width, u16 height)
{
#ifdef NON_MATCHING
    u16 sourceX = 0;
    u16 sourceY = 0;

    s32 charWidth = FontFile__GetPixelWidth(work->fontFile);

    if (x + width > TILE_TO_PIXEL(work->width))
        width = TILE_TO_PIXEL(work->width) - x;

    if (y + height > TILE_TO_PIXEL(work->height))
        height = TILE_TO_PIXEL(work->height) - y;

    if (x < 0)
    {
        width += x;
        sourceX = -x;
        x       = 0;
    }

    if (y < 0)
    {
        height += y;
        sourceY = -y;
        y       = 0;
    }

    u16 charTileWidth = charWidth >> MESSAGECONTROLLER_TILE_SHIFT;

    if (work->blockShiftY != 0)
    {
        u16 insideMaskX = ~work->blockMaskX;
        u16 insideMaskY = ~work->blockMaskY;
        u32 shiftX      = work->blockShiftX + MESSAGECONTROLLER_TILE_SHIFT;
        u32 shiftY      = work->blockShiftY + MESSAGECONTROLLER_TILE_SHIFT;

        while (height != 0)
        {
            u16 blockY  = y >> shiftY;
            u16 insideY = y & insideMaskY;
            u16 rows    = work->blockHeight - insideY;
            if (height <= rows)
                rows = height;

            s16 blockPosX    = x;
            u16 widthLeft    = width;
            u16 blockSourceX = sourceX;
            while (widthLeft != 0)
            {
                u16 blockX  = blockPosX >> shiftX;
                u16 insideX = blockPosX & insideMaskX;
                u16 columns = work->blockWidth - insideX;
                if (widthLeft <= columns)
                    columns = widthLeft;

                void *blockPixels = (u8 *)work->pixels + work->blockSize * (work->blocksPerRow * blockY + blockX);

                if (work->transparent)
                    TilePixels__CopyTransparent(charPixels, charTileWidth, blockSourceX, sourceY, columns, rows, blockPixels, work->blockTileWidth, insideX, insideY,
                                                             work->colorOffset);
                else
                    TilePixels__Copy(charPixels, charTileWidth, blockSourceX, sourceY, columns, rows, blockPixels, work->blockTileWidth, insideX, insideY,
                                                  work->colorOffset);

                widthLeft -= columns;
                blockPosX += columns;
                blockSourceX += columns;
            }

            height -= rows;
            y += rows;
            sourceY += rows;
        }
    }
    else
    {
        if (work->transparent)
            TilePixels__CopyTransparent(charPixels, charTileWidth, sourceX, sourceY, width, height, work->pixels, work->width, x, y, work->colorOffset);
        else
            TilePixels__Copy(charPixels, charTileWidth, sourceX, sourceY, width, height, work->pixels, work->width, x, y, work->colorOffset);
    }

    work->clearedPixels = FALSE;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x4c
	mov r10, r0
	ldr r0, [r10, #0x68]
	mov r4, #0
	str r4, [sp, #0x2c]
	str r3, [sp, #0x20]
	str r1, [sp, #0x1c]
	ldr r4, [sp, #0x2c]
	ldr r8, [sp, #0x70]
	ldr r1, [sp, #0x74]
	mov r9, r2
	str r1, [sp, #0x74]
	bl FontFile__GetPixelWidth
	ldrh r2, [r10, #0x3c]
	add r1, r9, r8
	ldrh r5, [r10, #0x3e]
	cmp r1, r2, lsl #3
	rsbgt r1, r9, r2, lsl #3
	movgt r1, r1, lsl #0x10
	movgt r8, r1, lsr #0x10
	ldr r3, [sp, #0x20]
	ldr r1, [sp, #0x74]
	add r1, r3, r1
	cmp r1, r5, lsl #3
	ble _020549E4
	mov r1, r3
	rsb r1, r1, r5, lsl #3
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	str r1, [sp, #0x74]
_020549E4:
	cmp r9, #0
	bge _02054A0C
	add r1, r8, r9
	rsb r3, r9, #0
	mov r1, r1, lsl #0x10
	mov r3, r3, lsl #0x10
	mov r8, r1, lsr #0x10
	mov r1, r3, lsr #0x10
	str r1, [sp, #0x2c]
	mov r9, #0
_02054A0C:
	ldr r1, [sp, #0x20]
	cmp r1, #0
	bge _02054A40
	ldr r3, [sp, #0x74]
	add r4, r3, r1
	rsb r3, r1, #0
	mov r1, r4, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r3, r3, lsl #0x10
	str r1, [sp, #0x74]
	mov r1, #0
	mov r4, r3, lsr #0x10
	str r1, [sp, #0x20]
_02054A40:
	ldrh r1, [r10, #0x46]
	cmp r1, #0
	beq _02054C34
	ldrh r3, [r10, #0x50]
	ldrh r2, [r10, #0x52]
	ldrh r6, [r10, #0x44]
	mvn r5, r3
	add r1, r1, #3
	str r9, [sp, #0x34]
	str r1, [sp, #0x3c]
	mov r1, r5, lsl #0x10
	str r8, [sp, #0x30]
	mvn r3, r2
	ldr r2, [sp, #0x74]
	str r1, [sp, #0x48]
	cmp r2, #0
	add r2, r6, #3
	mov r1, r3, lsl #0x10
	str r2, [sp, #0x38]
	str r1, [sp, #0x44]
	beq _02054CE8
	mov r0, r0, asr #3
	str r0, [sp, #0x28]
_02054A9C:
	ldr r1, [sp, #0x20]
	ldr r0, [sp, #0x3c]
	ldrh r2, [r10, #0x4e]
	mov r0, r1, asr r0
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [sp, #0x24]
	ldr r0, [sp, #0x44]
	ldr r9, [sp, #0x34]
	and r0, r1, r0, lsr #16
	mov r0, r0, lsl #0x10
	sub r1, r2, r0, lsr #16
	mov r11, r0, lsr #0x10
	mov r1, r1, lsl #0x10
	ldr r0, [sp, #0x74]
	mov r5, r1, lsr #0x10
	cmp r0, r1, lsr #16
	movls r5, r0
	ldr r0, [sp, #0x30]
	ldr r7, [sp, #0x2c]
	cmp r0, #0
	mov r8, r0
	beq _02054BF8
	ldr r0, [sp, #0x28]
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [sp, #0x40]
_02054B08:
	ldr r0, [sp, #0x38]
	ldrh r1, [r10, #0x4c]
	mov r0, r9, asr r0
	mov lr, r0, lsl #0x10
	ldr r0, [sp, #0x48]
	ldr ip, [r10, #0x40]
	and r0, r9, r0, lsr #16
	mov r0, r0, lsl #0x10
	mov r2, r0, lsr #0x10
	sub r0, r1, r0, lsr #16
	mov r0, r0, lsl #0x10
	cmp r8, r0, lsr #16
	mov r6, r0, lsr #0x10
	movls r6, r8
	cmp ip, #0
	ldrh r0, [r10, #0x54]
	ldr ip, [sp, #0x24]
	ldr r3, [r10, #0x34]
	mul ip, r0, ip
	ldr r1, [r10, #0x48]
	add r0, ip, lr, lsr #16
	str r6, [sp]
	mla r0, r1, r0, r3
	str r5, [sp, #4]
	beq _02054BA0
	str r0, [sp, #8]
	ldrh r3, [r10, #0x56]
	ldr r0, [sp, #0x1c]
	ldr r1, [sp, #0x40]
	str r3, [sp, #0xc]
	str r2, [sp, #0x10]
	str r11, [sp, #0x14]
	ldrh ip, [r10, #0x32]
	mov r2, r7
	mov r3, r4
	str ip, [sp, #0x18]
	bl TilePixels__CopyTransparent
	b _02054BD0
_02054BA0:
	str r0, [sp, #8]
	ldrh r3, [r10, #0x56]
	ldr r0, [sp, #0x1c]
	ldr r1, [sp, #0x40]
	str r3, [sp, #0xc]
	str r2, [sp, #0x10]
	str r11, [sp, #0x14]
	ldrh ip, [r10, #0x32]
	mov r2, r7
	mov r3, r4
	str ip, [sp, #0x18]
	bl TilePixels__Copy
_02054BD0:
	sub r0, r8, r6
	mov r0, r0, lsl #0x10
	movs r8, r0, lsr #0x10
	add r0, r9, r6
	mov r0, r0, lsl #0x10
	mov r9, r0, asr #0x10
	add r0, r7, r6
	mov r0, r0, lsl #0x10
	mov r7, r0, lsr #0x10
	bne _02054B08
_02054BF8:
	ldr r0, [sp, #0x74]
	sub r0, r0, r5
	mov r0, r0, lsl #0x10
	movs r0, r0, lsr #0x10
	str r0, [sp, #0x74]
	ldr r0, [sp, #0x20]
	add r0, r0, r5
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp, #0x20]
	add r0, r4, r5
	mov r0, r0, lsl #0x10
	mov r4, r0, lsr #0x10
	bne _02054A9C
	b _02054CE8
_02054C34:
	ldr r1, [r10, #0x40]
	cmp r1, #0
	str r8, [sp]
	beq _02054C98
	ldr r1, [sp, #0x74]
	mov r3, r9, lsl #0x10
	str r1, [sp, #4]
	ldr r1, [r10, #0x34]
	str r1, [sp, #8]
	ldr r1, [sp, #0x20]
	mov r1, r1, lsl #0x10
	str r2, [sp, #0xc]
	mov r2, r3, lsr #0x10
	str r2, [sp, #0x10]
	mov r1, r1, lsr #0x10
	str r1, [sp, #0x14]
	mov r1, r0, lsl #0xd
	ldrh r5, [r10, #0x32]
	ldr r2, [sp, #0x2c]
	ldr r0, [sp, #0x1c]
	mov r3, r4
	mov r1, r1, lsr #0x10
	str r5, [sp, #0x18]
	bl TilePixels__CopyTransparent
	b _02054CE8
_02054C98:
	ldr r1, [sp, #0x74]
	mov r3, r9, lsl #0x10
	str r1, [sp, #4]
	ldr r1, [r10, #0x34]
	str r1, [sp, #8]
	ldr r1, [sp, #0x20]
	mov r1, r1, lsl #0x10
	str r2, [sp, #0xc]
	mov r2, r3, lsr #0x10
	str r2, [sp, #0x10]
	mov r1, r1, lsr #0x10
	str r1, [sp, #0x14]
	mov r1, r0, lsl #0xd
	ldrh r5, [r10, #0x32]
	ldr r2, [sp, #0x2c]
	ldr r0, [sp, #0x1c]
	mov r3, r4
	mov r1, r1, lsr #0x10
	str r5, [sp, #0x18]
	bl TilePixels__Copy
_02054CE8:
	mov r0, #0
	str r0, [r10, #0x5c]
	add sp, sp, #0x4c
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}
