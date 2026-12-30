#include <game/text/mpc.h>

// --------------------
// CONSTANTS
// --------------------

#define MPC_WORD_BITS 32 // the characters are packed in words of 32 bits, from the lowest bit up

// --------------------
// VARIABLES
// --------------------

// the lowest (index + 1) bits
const u32 MPC__bitMasks[] = { 0x1, 0x3, 0x7, 0xF, 0x1F, 0x3F, 0x7F, 0xFF, 0x1FF, 0x3FF, 0x7FF, 0xFFF, 0x1FFF, 0x3FFF, 0x7FFF, 0xFFFF };

// --------------------
// INLINE FUNCTIONS
// --------------------

RUSH_INLINE void *GetBlock(void *mpc, u32 offset)
{
    return (u8 *)mpc + offset;
}

RUSH_INLINE MPCSequence *GetSequence(void *mpc, s32 sequenceID)
{
    return &((MPCSequence *)GetBlock(mpc, ((MPCHeader *)mpc)->sequenceBlockOffset))[sequenceID];
}

RUSH_INLINE MPCDialog *GetDialog(void *mpc, MPCSequence *sequence, s32 dialogID)
{
    return &((MPCDialog *)GetBlock(mpc, ((MPCHeader *)mpc)->dialogBlockOffset))[(u16)(sequence->firstDialog + dialogID)];
}

RUSH_INLINE MPCLine *GetLine(void *mpc, MPCDialog *dialog, s32 lineID)
{
    return &((MPCLine *)GetBlock(mpc, ((MPCHeader *)mpc)->linesBlockOffset))[(u16)(dialog->firstLine + lineID)];
}

// --------------------
// FUNCTIONS
// --------------------

NONMATCH_FUNC u32 MPC__GetSequenceCount(void *mpc)
{
#ifdef NON_MATCHING
    return ((MPCHeader *)mpc)->sequenceCount;
#else
    // clang-format off
	ldrh r0, [r0, #0xa]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC u32 MPC__GetSequenceDialogCount(void *mpc, s32 sequenceID)
{
#ifdef NON_MATCHING
    return GetSequence(mpc, sequenceID)->dialogCount;
#else
    // clang-format off
	ldr r2, [r0, #0x10]
	mov r1, r1, lsl #3
	add r0, r0, r2
	ldrh r0, [r1, r0]
	bx lr
// clang-format on
#endif
}

// The characters of all the lines of a dialog.
NONMATCH_FUNC u32 MPC__GetDialogLength(void *mpc, s32 sequenceID, s32 dialogID)
{
#ifdef NON_MATCHING
    MPCDialog *dialog = GetDialog(mpc, GetSequence(mpc, sequenceID), dialogID);

    u16 length = 0;
    for (s32 i = 0; i < dialog->lineCount; i++)
    {
        length += MPC__GetLineLength(mpc, sequenceID, dialogID, (u16)i);
    }

    return length;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	mov r10, r0
	ldr r0, [r10, #0x10]
	ldr r3, [r10, #0x14]
	mov r9, r1
	add r0, r10, r0
	add r0, r0, r9, lsl #3
	ldrh r0, [r0, #2]
	mov r8, r2
	mov r7, #0
	add r0, r8, r0
	mov r0, r0, lsl #0x10
	add r5, r10, r3
	mov r4, r0, lsr #0xe
	ldrh r0, [r5, r4]
	mov r6, r7
	cmp r0, #0
	ble _020538A8
_02053874:
	mov r3, r6, lsl #0x10
	mov r0, r10
	mov r1, r9
	mov r2, r8
	mov r3, r3, lsr #0x10
	bl MPC__GetLineLength
	add r0, r7, r0
	mov r0, r0, lsl #0x10
	ldrh r1, [r5, r4]
	add r6, r6, #1
	mov r7, r0, lsr #0x10
	cmp r6, r1
	blt _02053874
_020538A8:
	mov r0, r7
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

NONMATCH_FUNC u32 MPC__GetDialogLineCount(void *mpc, s32 sequenceID, s32 dialogID)
{
#ifdef NON_MATCHING
    return GetDialog(mpc, GetSequence(mpc, sequenceID), dialogID)->lineCount;
#else
    // clang-format off
	ldr r3, [r0, #0x10]
	ldr ip, [r0, #0x14]
	add r3, r0, r3
	add r1, r3, r1, lsl #3
	ldrh r3, [r1, #2]
	add r1, r0, ip
	add r0, r2, r3
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0xe
	ldrh r0, [r0, r1]
	bx lr
// clang-format on
#endif
}

// The characters of a line.
NONMATCH_FUNC u32 MPC__GetLineLength(void *mpc, s32 sequenceID, s32 dialogID, s32 lineID)
{
#ifdef NON_MATCHING
    return GetLine(mpc, GetDialog(mpc, GetSequence(mpc, sequenceID), dialogID), lineID)->length;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr ip, [r0, #0x10]
	ldr lr, [r0, #0x14]
	add ip, r0, ip
	add r1, ip, r1, lsl #3
	ldrh r1, [r1, #2]
	ldr r4, [r0, #0x18]
	add ip, r0, lr
	add r1, r2, r1
	mov r1, r1, lsl #0x10
	add r1, ip, r1, lsr #14
	ldrh r2, [r1, #2]
	add r1, r0, r4
	add r0, r3, r2
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0xe
	ldrh r0, [r0, r1]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// The character that is 'textOffset' characters into a line.
NONMATCH_FUNC u32 MPC__GetCharacterFromOffset(void *mpc, s32 sequenceID, s32 dialogID, s32 lineID, u16 textOffset)
{
#ifdef NON_MATCHING
    MPCHeader *header     = (MPCHeader *)mpc;
    MPCSequence *sequence = GetSequence(mpc, sequenceID);
    MPCLine *line         = GetLine(mpc, GetDialog(mpc, sequence, dialogID), lineID);

    return MPC__GetCharacter((u32 *)GetBlock(mpc, header->textBlockOffset), textOffset + (sequence->textStart + line->textStart), header->charSize);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r5, [r0, #0x10]
	ldr r4, [r0, #0x14]
	add r5, r0, r5
	add lr, r5, r1, lsl #3
	ldrh r1, [lr, #2]
	ldr r5, [r0, #0x18]
	ldr ip, [r0, #0x1c]
	add r1, r1, r2
	add r2, r0, r4
	mov r1, r1, lsl #0x10
	add r1, r2, r1, lsr #14
	ldrh r2, [r1, #2]
	add r4, r0, r5
	ldrh r1, [sp, #0x10]
	add r2, r2, r3
	mov r2, r2, lsl #0x10
	add r2, r4, r2, lsr #14
	ldrh r3, [r2, #2]
	ldr r4, [lr, #4]
	ldrh r2, [r0, #8]
	add r3, r4, r3
	add r0, r0, ip
	add r1, r1, r3
	bl MPC__GetCharacter
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Reads up to 'length' characters of a line, from 'textOffset' on, and returns how many there were.
NONMATCH_FUNC u32 MPC__GetText(void *mpc, s32 sequenceID, s32 dialogID, s32 lineID, u16 textOffset, u16 length, u16 *text)
{
#ifdef NON_MATCHING
    MPCHeader *header = (MPCHeader *)mpc;

    s32 lineLength = MPC__GetLineLength(mpc, sequenceID, dialogID, lineID);
    if (textOffset + length > lineLength)
        length = lineLength - textOffset;

    MPCSequence *sequence = GetSequence(mpc, sequenceID);
    MPCLine *line         = GetLine(mpc, GetDialog(mpc, sequence, dialogID), lineID);

    MPC__GetCharacters((u32 *)GetBlock(mpc, header->textBlockOffset), textOffset + (sequence->textStart + line->textStart), header->charSize, length, text);

    return length;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #4
	mov r4, r0
	mov r8, r1
	mov r7, r2
	mov r6, r3
	ldr r5, [sp, #0x24]
	bl MPC__GetLineLength
	ldrh ip, [sp, #0x20]
	add r1, ip, r5
	cmp r1, r0
	subgt r0, r0, ip
	movgt r0, r0, lsl #0x10
	ldr r1, [r4, #0x10]
	movgt r5, r0, lsr #0x10
	ldr r0, [sp, #0x28]
	add r1, r4, r1
	str r0, [sp]
	add r2, r1, r8, lsl #3
	ldrh r1, [r2, #2]
	ldr r3, [r4, #0x14]
	ldr r0, [r4, #0x18]
	add r1, r1, r7
	mov r1, r1, lsl #0x10
	add r3, r4, r3
	add r1, r3, r1, lsr #14
	ldrh r7, [r1, #2]
	add r3, r4, r0
	ldr r1, [r4, #0x1c]
	add r0, r7, r6
	mov r0, r0, lsl #0x10
	add r0, r3, r0, lsr #14
	ldr r3, [r2, #4]
	ldrh r0, [r0, #2]
	ldrh r2, [r4, #8]
	add r6, r3, r0
	add r0, r4, r1
	mov r3, r5
	add r1, ip, r6
	bl MPC__GetCharacters
	mov r0, r5
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Whether it is a command of the text itself, not a letter.
NONMATCH_FUNC BOOL MPC__IsSpecialCharacter(void *mpc, u16 character)
{
#ifdef NON_MATCHING
    u16 lastRegular = ((MPCHeader *)mpc)->specialCharValue;

    if (character <= lastRegular)
        return FALSE;

    return character <= lastRegular + MPC_SPECIAL_CHARACTER_COUNT;
#else
    // clang-format off
	ldrh r0, [r0, #4]
	cmp r1, r0
	movls r0, #0
	bxls lr
	add r0, r0, #3
	cmp r1, r0
	movle r0, #1
	movgt r0, #0
	bx lr
// clang-format on
#endif
}

// Whether it is a command for whoever shows the text.
NONMATCH_FUNC BOOL MPC__ShouldRunCallback(void *mpc, u16 character)
{
#ifdef NON_MATCHING
    return character > ((MPCHeader *)mpc)->specialCharValue + MPC_SPECIAL_CHARACTER_COUNT;
#else
    // clang-format off
	ldrh r0, [r0, #4]
	add r0, r0, #3
	cmp r1, r0
	movgt r0, #1
	movle r0, #0
	bx lr
// clang-format on
#endif
}

// Whether it is a letter of the font.
NONMATCH_FUNC BOOL MPC__CheckRegularCharacter(void *mpc, u16 character)
{
#ifdef NON_MATCHING
    return character <= ((MPCHeader *)mpc)->specialCharValue;
#else
    // clang-format off
	ldrh r0, [r0, #4]
	cmp r1, r0
	movls r0, #1
	movhi r0, #0
	bx lr
// clang-format on
#endif
}

// Which command a character is, from 0.
NONMATCH_FUNC s32 MPC__GetSpecialCharacter(void *mpc, u16 character)
{
#ifdef NON_MATCHING
    return (u16)(character - (((MPCHeader *)mpc)->specialCharValue + 1));
#else
    // clang-format off
	ldrh r0, [r0, #4]
	add r0, r0, #1
	sub r0, r1, r0
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bx lr
// clang-format on
#endif
}

// Unpacks one character.
NONMATCH_FUNC u16 MPC__GetCharacter(u32 *charData, s32 charID, s32 charSize)
{
#ifdef NON_MATCHING
    s32 position = charID * charSize;
    u32 *word    = &charData[position >> 5];
    s32 shift    = position & (MPC_WORD_BITS - 1);
    s32 bitsLeft = charSize - (MPC_WORD_BITS - shift); // what is in the next word

    u32 character = (word[0] >> shift) & MPC__bitMasks[charSize - 1];
    if (bitsLeft > 0)
        character |= (word[1] & MPC__bitMasks[bitsLeft - 1]) << (charSize - bitsLeft);

    return character;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mul r1, r2, r1
	mov r5, r1, asr #5
	and r4, r1, #0x1f
	rsb r1, r4, #0x20
	sub ip, r2, r1
	ldr r1, =MPC__bitMasks
	sub r3, r2, #1
	ldr lr, [r0, r5, lsl #2]
	ldr r1, [r1, r3, lsl #2]
	cmp ip, #0
	add r3, r0, r5, lsl #2
	and r4, r1, lr, lsr r4
	ble _02053AF0
	ldr r0, =0x02110388
	ldr r3, [r3, #4]
	ldr r1, [r0, ip, lsl #2]
	sub r0, r2, ip
	and r1, r3, r1
	orr r4, r4, r1, lsl r0
_02053AF0:
	mov r0, r4, lsl #0x10
	mov r0, r0, lsr #0x10
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Unpacks 'textLen' characters, from 'charID' on.
NONMATCH_FUNC void MPC__GetCharacters(u32 *charData, s32 charID, s32 charSize, s32 textLen, u16 *text)
{
#ifdef NON_MATCHING
    s32 position = charID * charSize;
    u32 *word    = &charData[position >> 5];
    s32 shift    = position & (MPC_WORD_BITS - 1);

    if (textLen <= 0)
        return;

    u32 mask = MPC__bitMasks[charSize - 1];
    for (s32 i = 0; i < textLen; i++)
    {
        u32 character = (*word >> shift) & mask;

        shift = charSize - (MPC_WORD_BITS - shift);
        if (shift > 0)
        {
            word++;
            character |= (*word & MPC__bitMasks[shift - 1]) << (charSize - shift);
        }
        else if (shift == 0)
        {
            word++;
        }
        else
        {
            shift += MPC_WORD_BITS;
        }

        text[i] = character;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	mul r4, r2, r1
	mov r1, r4, asr #5
	and lr, r4, #0x1f
	ldr r6, [sp, #0x20]
	mov r4, #0
	cmp r3, #0
	add r1, r0, r1, lsl #2
	ldmleia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldr r0, =MPC__bitMasks
	sub r5, r2, #1
	ldr r5, [r0, r5, lsl #2]
_02053B34:
	ldr r8, [r1, #0]
	rsb r7, lr, #0x20
	and ip, r5, r8, lsr lr
	sub lr, r2, r7
	cmp lr, #0
	ble _02053B68
	add r7, r0, lr, lsl #2
	ldr r9, [r1, #4]!
	ldr r8, [r7, #-4]
	sub r7, r2, lr
	and r8, r9, r8
	orr ip, ip, r8, lsl r7
	b _02053B70
_02053B68:
	addeq r1, r1, #4
	addne lr, lr, #0x20
_02053B70:
	mov r7, r4, lsl #1
	add r4, r4, #1
	strh ip, [r6, r7]
	cmp r4, r3
	blt _02053B34
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}
