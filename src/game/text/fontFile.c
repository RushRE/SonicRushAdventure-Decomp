#include <game/text/fontFile.h>
#include <game/graphics/tilePixels.h>
#include <game/graphics/renderCore.h>
#include <game/math/mtMath.h>
#include <game/system/allocator.h>
#include <game/text/charUtils.h>
#include <game/util/fontConversion.h>

#include <stdarg.h>

// --------------------
// CONSTANTS
// --------------------

#define FONTFILE_NO_CHARACTER 0xFFFF

#define FONTFILE_BLOCK3_ENTRY_SIZE 32

// the most characters a formatted text can have, with the one that ends it
#define FONTFILE_TEXT_LENGTH     0x100
#define FONTFILE_TEXT_BYTE_COUNT 0x200 // the same, in bytes: a Shift JIS character takes one or two

// --------------------
// INLINE FUNCTIONS
// --------------------

// The bytes of a character's pixels, which are of 4 bits.
RUSH_INLINE s32 GetCharacterPixelsSize(const FontHeader *header)
{
    return (header->pixelWidth * header->pixelHeight) / 2;
}

// The text's own characters have a function for each kind of format, but all of them convert it like this.
RUSH_INLINE u16 *ConvertFormat(const char *format)
{
    s32 length = STD_GetStringLength(format);
    u16 *text  = HeapAllocHead(HEAP_SYSTEM, (length + 1) * sizeof(u16));

    STD_ConvertStringSjisToUnicode(text, NULL, format, NULL, NULL);
    text[length] = 0;

    return text;
}

// The tile a pixel is in, kept inside of the canvas.
RUSH_INLINE s16 GetDirtyStart(s16 position, s32 size)
{
    s16 tile = MATH_MAX(position, 0) >> 3;
    return tile >= size ? size - 1 : tile;
}

// The tile after the one a pixel is in, kept inside of the canvas.
RUSH_INLINE s16 GetDirtyEnd(s16 position, s32 size)
{
    s16 tile = (MATH_MAX(position, 0) + 7) >> 3;
    return tile >= size ? size - 1 : tile;
}

RUSH_INLINE void MarkCanvasDirty(TileCanvas *canvas, s32 sizeX, s32 sizeY, s16 left, s16 top, s16 right, s16 bottom)
{
    s16 tileLeft   = GetDirtyStart(left, sizeX);
    s16 tileTop    = GetDirtyStart(top, sizeY);
    s16 tileRight  = GetDirtyEnd(right, sizeX);
    s16 tileBottom = GetDirtyEnd(bottom, sizeY);

    if (tileLeft < tileRight && tileTop < tileBottom)
        TileCanvas__MarkDirty(canvas, tileLeft, tileTop, tileRight, tileBottom);
}

// --------------------
// FUNCTIONS
// --------------------

NONMATCH_FUNC void FontFile__Init(FontFile *work)
{
#ifdef NON_MATCHING
    work->mode = FONTFILE_MODE_NONE;

    work->header       = NULL;
    work->charInfo     = NULL;
    work->charWidthPtr = NULL;
    work->block3Ptr    = NULL;

    work->compressedCharacter         = FONTFILE_NO_CHARACTER;
    work->pixelsCharacter             = FONTFILE_NO_CHARACTER;
    work->externalCompressedCharacter = FONTFILE_NO_CHARACTER;
    work->externalPixelsCharacter     = FONTFILE_NO_CHARACTER;

    work->compressedPixels         = NULL;
    work->pixels                   = NULL;
    work->externalCompressedPixels = NULL;
    work->externalPixels           = NULL;

    work->charData   = NULL;
    work->bufferSize = 0;
    work->buffer     = NULL;
    work->sourceFile = NULL;

    FS_InitFile(&work->file);
#else
    // clang-format off
	mov r1, #5
	str r1, [r0]
	mov r2, #0
	str r2, [r0, #0x54]
	str r2, [r0, #0x58]
	str r2, [r0, #0x5c]
	ldr r1, =0x0000FFFF
	str r2, [r0, #0x60]
	strh r1, [r0, #0x64]
	strh r1, [r0, #0x66]
	strh r1, [r0, #0x68]
	strh r1, [r0, #0x6a]
	str r2, [r0, #0x6c]
	str r2, [r0, #0x70]
	str r2, [r0, #0x74]
	str r2, [r0, #0x78]
	str r2, [r0, #0x7c]
	str r2, [r0, #0x80]
	str r2, [r0, #0x84]
	str r2, [r0, #0x88]
	ldr ip, =FS_InitFile
	add r0, r0, #0xc
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void FontFile__InitFromPath(FontFile *work, const char *filePath, s32 mode)
{
#ifdef NON_MATCHING
    u32 fileSize;
    FontHeader header;

    FontFile__Release(work);

    work->mode       = mode;
    work->sourceFile = NULL;
    FS_ConvertPathToFileID(&work->fileID, filePath);

    FontFile__OpenFile(&work->file, &work->fileID, &fileSize);
    FontFile__ReadHeaderFromFile(&work->file, &header);

    work->bufferSize = FontFile__GetBufferSize(&header, mode);
    if (mode >= FONTFILE_MODE_STREAM_SYSTEM)
        work->buffer = HeapAllocHead(HEAP_SYSTEM, work->bufferSize);
    else
        work->buffer = HeapAllocHead(HEAP_USER, work->bufferSize);
    MI_CpuClearFast(work->buffer, work->bufferSize);

    FontFile__DivideBuffer(work, &header);
    MI_CpuCopyFast(&header, work->header, sizeof(header));

    FontFile__LoadXAdvanceBlock(work);
    FontFile__LoadBlock3(work);
    FontFile__LoadCharDataBlock(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x24
	mov r6, r0
	mov r5, r1
	mov r4, r2
	bl FontFile__Release
	mov r1, r5
	str r4, [r6]
	mov r2, #0
	add r0, r6, #4
	str r2, [r6, #0x88]
	bl FS_ConvertPathToFileID
	add r2, sp, #0
	add r0, r6, #0xc
	add r1, r6, #4
	bl FontFile__OpenFile
	add r1, sp, #4
	add r0, r6, #0xc
	bl FontFile__ReadHeaderFromFile
	add r0, sp, #4
	mov r1, r4
	bl FontFile__GetBufferSize
	str r0, [r6, #0x80]
	cmp r4, #3
	ldr r0, [r6, #0x80]
	blt _02052290
	bl _AllocHeadHEAP_SYSTEM
	b _02052294
_02052290:
	bl _AllocHeadHEAP_USER
_02052294:
	str r0, [r6, #0x84]
	ldr r1, [r6, #0x84]
	ldr r2, [r6, #0x80]
	mov r0, #0
	bl MIi_CpuClearFast
	add r1, sp, #4
	mov r0, r6
	bl FontFile__DivideBuffer
	ldr r1, [r6, #0x54]
	add r0, sp, #4
	mov r2, #0x20
	bl MIi_CpuCopyFast
	mov r0, r6
	bl FontFile__LoadXAdvanceBlock
	mov r0, r6
	bl FontFile__LoadBlock3
	mov r0, r6
	bl FontFile__LoadCharDataBlock
	add sp, sp, #0x24
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Uses a font file that is already in memory.
NONMATCH_FUNC void FontFile__InitFromHeader(FontFile *work, void *filePtr)
{
#ifdef NON_MATCHING
    FontHeader *header = filePtr;
    u32 size;

    FontFile__Release(work);

    work->mode       = FONTFILE_MODE_COMPRESSED;
    work->sourceFile = filePtr;
    FS_InitFile(&work->file);

    size = 0;
    if (header->charInfoBlockOffset != 0)
        size = MATH_ROUNDUP32(size + GetCharacterPixelsSize(header));

    work->bufferSize = size;
    work->buffer     = HeapAllocHead(HEAP_USER, size);
    MI_CpuClearFast(work->buffer, work->bufferSize);

    work->header           = header;
    work->charWidthPtr     = NULL;
    work->block3Ptr        = NULL;
    work->charInfo         = NULL;
    work->compressedPixels = NULL;
    work->pixels           = work->buffer;
    work->charData         = NULL;

    if (header->xAdvanceBlockOffset != 0)
        work->charWidthPtr = (u8 *)filePtr + header->xAdvanceBlockOffset;

    if (header->block3Offset != 0)
        work->block3Ptr = (u8 *)filePtr + header->block3Offset;

    if (header->charInfoBlockOffset != 0)
    {
        work->charInfo = (FontCharacterInfo *)((u8 *)filePtr + header->charInfoBlockOffset);
        work->charData = (u8 *)filePtr + header->charDataBlockOffset;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	mov r4, r1
	bl FontFile__Release
	mov r0, #1
	str r0, [r5]
	str r4, [r5, #0x88]
	add r0, r5, #0xc
	bl FS_InitFile
	ldr r1, [r4, #0xc]
	mov r0, #0
	cmp r1, #0
	beq _02052334
	ldrb r2, [r4, #4]
	ldrb r1, [r4, #5]
	smulbb r1, r2, r1
	add r1, r1, r1, lsr #31
	add r0, r0, r1, asr #1
	add r0, r0, #0x1f
	bic r0, r0, #0x1f
_02052334:
	str r0, [r5, #0x80]
	bl _AllocHeadHEAP_USER
	str r0, [r5, #0x84]
	mov r1, r0
	ldr r2, [r5, #0x80]
	mov r0, #0
	bl MIi_CpuClearFast
	str r4, [r5, #0x54]
	mov r1, #0
	str r1, [r5, #0x5c]
	str r1, [r5, #0x60]
	str r1, [r5, #0x58]
	str r1, [r5, #0x6c]
	ldr r0, [r5, #0x84]
	str r0, [r5, #0x70]
	str r1, [r5, #0x7c]
	ldr r0, [r4, #0x10]
	cmp r0, #0
	addne r0, r4, r0
	strne r0, [r5, #0x5c]
	ldr r0, [r4, #0x14]
	cmp r0, #0
	addne r0, r4, r0
	strne r0, [r5, #0x60]
	ldr r0, [r4, #0xc]
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	add r0, r4, r0
	str r0, [r5, #0x58]
	ldr r0, [r4, #0x18]
	add r0, r4, r0
	str r0, [r5, #0x7c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontFile__Release(FontFile *work)
{
#ifdef NON_MATCHING
    if (FS_IsFile(&work->file))
        FS_CloseFile(&work->file);

    if (work->buffer != NULL)
    {
        if (work->mode >= FONTFILE_MODE_STREAM_SYSTEM)
            HeapFree(HEAP_SYSTEM, work->buffer);
        else
            HeapFree(HEAP_USER, work->buffer);

        work->buffer = NULL;
    }

    work->mode = FONTFILE_MODE_NONE;

    work->header       = NULL;
    work->charInfo     = NULL;
    work->charWidthPtr = NULL;
    work->block3Ptr    = NULL;

    work->compressedCharacter         = FONTFILE_NO_CHARACTER;
    work->pixelsCharacter             = FONTFILE_NO_CHARACTER;
    work->externalCompressedCharacter = FONTFILE_NO_CHARACTER;
    work->externalPixelsCharacter     = FONTFILE_NO_CHARACTER;

    work->compressedPixels         = NULL;
    work->pixels                   = NULL;
    work->externalCompressedPixels = NULL;
    work->externalPixels           = NULL;

    work->charData   = NULL;
    work->bufferSize = 0;
    work->buffer     = NULL;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x18]
	tst r0, #0x10
	movne r0, #1
	moveq r0, #0
	cmp r0, #0
	beq _020523E0
	add r0, r4, #0xc
	bl FS_CloseFile
_020523E0:
	ldr r0, [r4, #0x84]
	cmp r0, #0
	beq _0205240C
	ldr r1, [r4, #0]
	cmp r1, #3
	blt _02052400
	bl _FreeHEAP_SYSTEM
	b _02052404
_02052400:
	bl _FreeHEAP_USER
_02052404:
	mov r0, #0
	str r0, [r4, #0x84]
_0205240C:
	mov r0, #5
	str r0, [r4]
	mov r1, #0
	str r1, [r4, #0x54]
	str r1, [r4, #0x58]
	str r1, [r4, #0x5c]
	ldr r0, =0x0000FFFF
	str r1, [r4, #0x60]
	strh r0, [r4, #0x64]
	strh r0, [r4, #0x66]
	strh r0, [r4, #0x68]
	strh r0, [r4, #0x6a]
	str r1, [r4, #0x6c]
	str r1, [r4, #0x70]
	str r1, [r4, #0x74]
	str r1, [r4, #0x78]
	str r1, [r4, #0x7c]
	str r1, [r4, #0x80]
	str r1, [r4, #0x84]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC s32 FontFile__GetPixelWidth(FontFile *work)
{
#ifdef NON_MATCHING
    return work->header->pixelWidth;
#else
    // clang-format off
	ldr r0, [r0, #0x54]
	ldrb r0, [r0, #4]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC s32 FontFile__GetPixelHeight(FontFile *work)
{
#ifdef NON_MATCHING
    return work->header->pixelHeight;
#else
    // clang-format off
	ldr r0, [r0, #0x54]
	ldrb r0, [r0, #5]
	bx lr
// clang-format on
#endif
}

// The width of the characters' pixels in tiles.
NONMATCH_FUNC s32 FontFile__GetTileWidth(FontFile *work)
{
#ifdef NON_MATCHING
    return (u16)(work->header->pixelWidth >> 3);
#else
    // clang-format off
	ldr r0, [r0, #0x54]
	ldrb r0, [r0, #4]
	mov r0, r0, lsl #0xd
	mov r0, r0, lsr #0x10
	bx lr
// clang-format on
#endif
}

// The pixels of a character. They are good until the next one is asked for.
NONMATCH_FUNC void *FontFile__GetPixels(FontFile *work, u32 character)
{
#ifdef NON_MATCHING
    switch (work->mode)
    {
        case FONTFILE_MODE_STREAM:
        case FONTFILE_MODE_STREAM_SYSTEM:
            return FontFile__GetPixels_Stream(work, character);

        case FONTFILE_MODE_COMPRESSED:
            return FontFile__GetPixels_Compressed(work, character);

        case FONTFILE_MODE_DECOMPRESSED:
            return FontFile__GetPixels_Decompressed(work, character);
    }

    return NULL;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r2, [r0, #0]
	cmp r2, #3
	addls pc, pc, r2, lsl #2
	b _020524C8
_020524A0:
	b _020524B0
	b _020524B8
	b _020524C0
	b _020524B0
_020524B0:
	bl FontFile__GetPixels_Stream
	ldmia sp!, {r3, pc}
_020524B8:
	bl FontFile__GetPixels_Compressed
	ldmia sp!, {r3, pc}
_020524C0:
	bl FontFile__GetPixels_Decompressed
	ldmia sp!, {r3, pc}
_020524C8:
	mov r0, #0
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// How far the next character goes from this one, in pixels.
NONMATCH_FUNC s32 FontFile__GetCharXAdvance(FontFile *work, u32 character)
{
#ifdef NON_MATCHING
    if (work->charWidthPtr == NULL)
        return work->header->pixelWidth;

    return work->charWidthPtr[character];
#else
    // clang-format off
	ldr r2, [r0, #0x5c]
	cmp r2, #0
	ldreq r0, [r0, #0x54]
	ldreqb r0, [r0, #4]
	ldrneb r0, [r2, r1]
	bx lr
// clang-format on
#endif
}

// Reads the compressed pixels of a character from the file.
NONMATCH_FUNC void FontFile__ReadCharBlock(FontFile *work, u32 character, FSFile *file, void *compressedPixels)
{
#ifdef NON_MATCHING
    FontCharacterInfo *charInfo = work->charInfo;

    FS_SeekFile(file, charInfo[character].offset, FS_SEEK_SET);
    FS_ReadFile(file, compressedPixels, charInfo[character].compressedSize);
    DC_StoreRange(compressedPixels, charInfo[character].compressedSize);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	ldr r4, [r0, #0x58]
	mov r7, r1
	add r0, r4, r7, lsl #3
	mov r6, r2
	ldr r1, [r0, #4]
	mov r0, r6
	mov r2, #0
	mov r5, r3
	bl FS_SeekFile
	add r0, r4, r7, lsl #3
	ldrh r2, [r0, #2]
	mov r0, r6
	mov r1, r5
	bl FS_ReadFile
	add r0, r4, r7, lsl #3
	ldrh r1, [r0, #2]
	mov r0, r5
	bl DC_StoreRange
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void *FontFile__GetPixels_Stream(FontFile *work, u32 character)
{
#ifdef NON_MATCHING
    FontHeader *header = work->header;
    u16 *currentCharacter;
    void *pixels;
    void *compressedPixels;

    if (work->externalPixels != NULL)
    {
        pixels           = work->externalPixels;
        currentCharacter = &work->externalPixelsCharacter;
    }
    else
    {
        pixels           = work->pixels;
        currentCharacter = &work->pixelsCharacter;
    }

    if (*currentCharacter == character)
        return pixels;

    if (work->externalPixels != NULL && work->pixelsCharacter == character)
    {
        MI_CpuCopyFast(work->pixels, work->externalPixels, (header->pixelWidth * header->pixelHeight) >> 1);
        return pixels;
    }

    if (work->externalCompressedPixels != NULL && work->externalCompressedCharacter == character)
    {
        compressedPixels = work->externalCompressedPixels;
    }
    else
    {
        if (work->compressedCharacter != character)
        {
            FontFile__ReadCharBlock(work, character, &work->file, work->compressedPixels);
            work->compressedCharacter = character;
        }

        compressedPixels = work->compressedPixels;
    }

    RenderCore_CPUCopyCompressed(compressedPixels, pixels);
    *currentCharacter = character;

    return pixels;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	mov r6, r1
	ldr r1, [r7, #0x78]
	ldr r2, [r7, #0x54]
	cmp r1, #0
	addne r4, r7, #0x6a
	addeq r4, r7, #0x66
	movne r5, r1
	ldrh r0, [r4, #0]
	ldreq r5, [r7, #0x70]
	cmp r0, r6
	moveq r0, r5
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	cmp r1, #0
	beq _020525A4
	ldrh r0, [r7, #0x66]
	cmp r0, r6
	bne _020525A4
	ldrb r3, [r2, #4]
	ldrb r2, [r2, #5]
	ldr r0, [r7, #0x70]
	smulbb r2, r3, r2
	mov r2, r2, asr #1
	bl MIi_CpuCopyFast
	mov r0, r5
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_020525A4:
	ldr r0, [r7, #0x74]
	cmp r0, #0
	beq _020525BC
	ldrh r1, [r7, #0x68]
	cmp r1, r6
	beq _020525E8
_020525BC:
	ldrh r0, [r7, #0x64]
	cmp r0, r6
	ldreq r0, [r7, #0x6c]
	beq _020525E8
	ldr r3, [r7, #0x6c]
	mov r0, r7
	mov r1, r6
	add r2, r7, #0xc
	bl FontFile__ReadCharBlock
	strh r6, [r7, #0x64]
	ldr r0, [r7, #0x6c]
_020525E8:
	mov r1, r5
	bl RenderCore_CPUCopyCompressed
	mov r0, r5
	strh r6, [r4]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void *FontFile__GetPixels_Compressed(FontFile *work, u32 character)
{
#ifdef NON_MATCHING
    FontHeader *header = work->header;
    u16 *currentCharacter;
    void *pixels;

    if (work->externalPixels != NULL)
    {
        pixels           = work->externalPixels;
        currentCharacter = &work->externalPixelsCharacter;
    }
    else
    {
        pixels           = work->pixels;
        currentCharacter = &work->pixelsCharacter;
    }

    if (*currentCharacter == character)
        return pixels;

    if (work->externalPixels != NULL && work->pixelsCharacter == character)
    {
        MI_CpuCopyFast(work->pixels, work->externalPixels, (header->pixelWidth * header->pixelHeight) >> 1);
        return pixels;
    }

    RenderCore_CPUCopyCompressed(work->charData + (work->charInfo[character].offset - header->charDataBlockOffset), pixels);
    *currentCharacter = character;

    return pixels;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r1
	ldr r1, [r0, #0x78]
	ldr ip, [r0, #0x54]
	cmp r1, #0
	addne r4, r0, #0x6a
	addeq r4, r0, #0x66
	movne r5, r1
	ldrh r2, [r4, #0]
	ldreq r5, [r0, #0x70]
	cmp r2, r6
	moveq r0, r5
	ldmeqia sp!, {r4, r5, r6, pc}
	cmp r1, #0
	beq _02052664
	ldrh r2, [r0, #0x66]
	cmp r2, r6
	bne _02052664
	ldrb r3, [ip, #4]
	ldrb r2, [ip, #5]
	ldr r0, [r0, #0x70]
	smulbb r2, r3, r2
	mov r2, r2, asr #1
	bl MIi_CpuCopyFast
	mov r0, r5
	ldmia sp!, {r4, r5, r6, pc}
_02052664:
	ldr r2, [r0, #0x58]
	ldr r1, [ip, #0x18]
	add r2, r2, r6, lsl #3
	ldr r2, [r2, #4]
	ldr r3, [r0, #0x7c]
	sub r0, r2, r1
	mov r1, r5
	add r0, r3, r0
	bl RenderCore_CPUCopyCompressed
	mov r0, r5
	strh r6, [r4]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void *FontFile__GetPixels_Decompressed(FontFile *work, u32 character)
{
#ifdef NON_MATCHING
    u32 size   = (work->header->pixelWidth * work->header->pixelHeight) >> 1;
    u8 *pixels = work->charData + size * character;

    if (work->externalPixels == NULL)
        return pixels;

    if (work->externalPixelsCharacter != character)
    {
        MI_CpuCopyFast(pixels, work->externalPixels, size);
        work->externalPixelsCharacter = character;
    }

    return work->externalPixels;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x54]
	mov r4, r1
	ldrb r2, [r0, #4]
	ldrb r0, [r0, #5]
	ldr r1, [r5, #0x78]
	ldr ip, [r5, #0x7c]
	smulbb r0, r2, r0
	mov r2, r0, asr #1
	mul r3, r2, r4
	cmp r1, #0
	beq _020526E8
	ldrh r0, [r5, #0x6a]
	cmp r0, r4
	beq _020526E0
	add r0, ip, r3
	bl MIi_CpuCopyFast
	strh r4, [r5, #0x6a]
_020526E0:
	ldr r0, [r5, #0x78]
	ldmia sp!, {r3, r4, r5, pc}
_020526E8:
	add r0, ip, r3
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Opens the font's file. 'size' is where its size goes, or NULL.
NONMATCH_FUNC void FontFile__OpenFile(FSFile *file, FSFileID *fileID, u32 *size)
{
#ifdef NON_MATCHING
    FS_InitFile(file);
    FS_OpenFileFast(file, *fileID);

    if (size != NULL)
        *size = FS_GetLength(file);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	mov r5, r1
	mov r4, r2
	bl FS_InitFile
	mov r0, r6
	ldmia r5, {r1, r2}
	bl FS_OpenFileFast
	cmp r4, #0
	ldmeqia sp!, {r4, r5, r6, pc}
	ldr r1, [r6, #0x28]
	ldr r0, [r6, #0x24]
	sub r0, r1, r0
	str r0, [r4]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontFile__ReadHeaderFromFile(FSFile *file, FontHeader *header)
{
#ifdef NON_MATCHING
    FS_ReadFile(file, header, sizeof(*header));
    DC_StoreRange(header, sizeof(*header));
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r1
	mov r2, #0x20
	bl FS_ReadFile
	mov r0, r4
	mov r1, #0x20
	bl DC_StoreRange
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontFile__LoadXAdvanceBlock(FontFile *work)
{
#ifdef NON_MATCHING
    FontHeader *header = work->header;

    if (header->characterCount == 0 || header->xAdvanceBlockOffset == 0 || work->charWidthPtr == NULL)
        return;

    FS_SeekFile(&work->file, header->xAdvanceBlockOffset, FS_SEEK_SET);
    FS_ReadFile(&work->file, work->charWidthPtr, header->characterCount);
    DC_StoreRange(work->charWidthPtr, header->characterCount);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x54]
	ldrh r0, [r4, #6]
	cmp r0, #0
	ldrne r1, [r4, #0x10]
	cmpne r1, #0
	ldrne r0, [r5, #0x5c]
	cmpne r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	add r0, r5, #0xc
	mov r2, #0
	bl FS_SeekFile
	ldrh r2, [r4, #6]
	ldr r1, [r5, #0x5c]
	add r0, r5, #0xc
	bl FS_ReadFile
	ldrh r1, [r4, #6]
	ldr r0, [r5, #0x5c]
	bl DC_StoreRange
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontFile__LoadBlock3(FontFile *work)
{
#ifdef NON_MATCHING
    FontHeader *header = work->header;

    if (header->block3Count == 0 || header->block3Offset == 0 || work->block3Ptr == NULL)
        return;

    FS_SeekFile(&work->file, header->block3Offset, FS_SEEK_SET);
    FS_ReadFile(&work->file, work->block3Ptr, header->block3Count * FONTFILE_BLOCK3_ENTRY_SIZE);
    DC_StoreRange(work->block3Ptr, header->block3Count * FONTFILE_BLOCK3_ENTRY_SIZE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x54]
	ldrh r0, [r4, #8]
	cmp r0, #0
	ldrne r1, [r4, #0x14]
	cmpne r1, #0
	ldrne r0, [r5, #0x60]
	cmpne r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	add r0, r5, #0xc
	mov r2, #0
	bl FS_SeekFile
	ldrh r2, [r4, #8]
	ldr r1, [r5, #0x60]
	add r0, r5, #0xc
	mov r2, r2, lsl #5
	bl FS_ReadFile
	ldrh r1, [r4, #8]
	ldr r0, [r5, #0x60]
	mov r1, r1, lsl #5
	bl DC_StoreRange
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Reads where each character is and, when the mode keeps them in memory, all of the characters.
NONMATCH_FUNC void FontFile__LoadCharDataBlock(FontFile *work)
{
#ifdef NON_MATCHING
    FontHeader *header = work->header;

    if (header->characterCount == 0 || header->charInfoBlockOffset == 0 || header->charDataBlockOffset == 0 || header->charDataBlockSize == 0 || work->charInfo == NULL)
        return;

    FS_SeekFile(&work->file, header->charInfoBlockOffset, FS_SEEK_SET);
    FS_ReadFile(&work->file, work->charInfo, header->characterCount * sizeof(FontCharacterInfo));
    DC_StoreRange(work->charInfo, header->characterCount * sizeof(FontCharacterInfo));

    switch (work->mode)
    {
        case FONTFILE_MODE_STREAM:
        case FONTFILE_MODE_STREAM_SYSTEM:
            break;

        case FONTFILE_MODE_COMPRESSED:
            FS_SeekFile(&work->file, header->charDataBlockOffset, FS_SEEK_SET);
            FS_ReadFile(&work->file, work->charData, header->charDataBlockSize);
            DC_StoreRange(work->charData, header->charDataBlockSize);
            break;

        case FONTFILE_MODE_DECOMPRESSED: {
            s32 size = GetCharacterPixelsSize(header);

            for (s32 i = 0; i < header->characterCount; i++)
            {
                FontFile__ReadCharBlock(work, (u16)i, &work->file, work->compressedPixels);
                RenderCore_CPUCopyCompressed(work->compressedPixels, work->charData + size * i);
            }
            break;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r7, r0
	ldr r4, [r7, #0x54]
	ldrh r0, [r4, #6]
	cmp r0, #0
	ldrne r1, [r4, #0xc]
	cmpne r1, #0
	ldrne r0, [r4, #0x18]
	cmpne r0, #0
	ldrne r0, [r4, #0x1c]
	cmpne r0, #0
	ldrne r0, [r7, #0x58]
	cmpne r0, #0
	ldmeqia sp!, {r4, r5, r6, r7, r8, pc}
	add r0, r7, #0xc
	mov r2, #0
	bl FS_SeekFile
	ldrh r2, [r4, #6]
	ldr r1, [r7, #0x58]
	add r0, r7, #0xc
	mov r2, r2, lsl #3
	bl FS_ReadFile
	ldrh r1, [r4, #6]
	ldr r0, [r7, #0x58]
	mov r1, r1, lsl #3
	bl DC_StoreRange
	ldr r0, [r7, #0]
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
_02052874:
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
	b _02052884
	b _020528B4
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
_02052884:
	ldr r1, [r4, #0x18]
	add r0, r7, #0xc
	mov r2, #0
	bl FS_SeekFile
	ldr r1, [r7, #0x7c]
	ldr r2, [r4, #0x1c]
	add r0, r7, #0xc
	bl FS_ReadFile
	ldr r0, [r7, #0x7c]
	ldr r1, [r4, #0x1c]
	bl DC_StoreRange
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
_020528B4:
	ldrb r2, [r4, #4]
	ldrb r1, [r4, #5]
	ldrh r0, [r4, #6]
	mov r5, #0
	smulbb r1, r2, r1
	add r8, r1, r1, lsr #31
	cmp r0, #0
	ldmleia sp!, {r4, r5, r6, r7, r8, pc}
	mov r6, r5
_020528D8:
	mov r1, r5, lsl #0x10
	ldr r3, [r7, #0x6c]
	mov r0, r7
	mov r1, r1, lsr #0x10
	add r2, r7, #0xc
	bl FontFile__ReadCharBlock
	ldr r1, [r7, #0x7c]
	ldr r0, [r7, #0x6c]
	add r1, r1, r6
	bl RenderCore_CPUCopyCompressed
	ldrh r0, [r4, #6]
	add r5, r5, #1
	add r6, r6, r8, asr #1
	cmp r5, r0
	blt _020528D8
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// The size of the memory a font needs. Each part of it starts on a cache line.
NONMATCH_FUNC u32 FontFile__GetBufferSize(FontHeader *header, s32 mode)
{
#ifdef NON_MATCHING
    u32 size = 0;

    size += sizeof(FontHeader);

    if (header->xAdvanceBlockOffset != 0)
        size = MATH_ROUNDUP32(size + header->characterCount);

    if (header->block3Offset != 0)
        size = MATH_ROUNDUP32(size + header->block3Count * FONTFILE_BLOCK3_ENTRY_SIZE);

    if (header->charInfoBlockOffset != 0)
    {
        size = MATH_ROUNDUP32(size + header->characterCount * sizeof(FontCharacterInfo));

        switch (mode)
        {
            case FONTFILE_MODE_STREAM:
            case FONTFILE_MODE_STREAM_SYSTEM:
                size = MATH_ROUNDUP32(size + header->singleCharacterSize);
                size = MATH_ROUNDUP32(size + GetCharacterPixelsSize(header));
                break;

            case FONTFILE_MODE_COMPRESSED:
                size = MATH_ROUNDUP32(size + header->charDataBlockSize);
                size = MATH_ROUNDUP32(size + GetCharacterPixelsSize(header));
                break;

            case FONTFILE_MODE_DECOMPRESSED:
                size = MATH_ROUNDUP32(size + header->singleCharacterSize);
                size = MATH_ROUNDUP32(size + header->characterCount * GetCharacterPixelsSize(header));
                break;
        }
    }

    return size;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r2, [r0, #0x10]
	mov r3, #0
	cmp r2, #0
	add r3, r3, #0x20
	beq _02052940
	ldrh r2, [r0, #6]
	add r2, r3, r2
	add r2, r2, #0x1f
	bic r3, r2, #0x1f
_02052940:
	ldr r2, [r0, #0x14]
	cmp r2, #0
	beq _0205295C
	ldrh r2, [r0, #8]
	add r2, r3, r2, lsl #5
	add r2, r2, #0x1f
	bic r3, r2, #0x1f
_0205295C:
	ldr r2, [r0, #0xc]
	cmp r2, #0
	beq _02052A24
	ldrh r2, [r0, #6]
	cmp r1, #3
	add r3, r3, r2, lsl #3
	add r3, r3, #0x1f
	bic r3, r3, #0x1f
	addls pc, pc, r1, lsl #2
	b _02052A24
_02052984:
	b _02052994
	b _020529C4
	b _020529F4
	b _02052994
_02052994:
	ldrh r2, [r0, #0xa]
	ldrb r1, [r0, #4]
	ldrb r0, [r0, #5]
	add r2, r3, r2
	add r2, r2, #0x1f
	smulbb r0, r1, r0
	bic r1, r2, #0x1f
	add r0, r0, r0, lsr #31
	add r0, r1, r0, asr #1
	add r0, r0, #0x1f
	bic r3, r0, #0x1f
	b _02052A24
_020529C4:
	ldrb r2, [r0, #4]
	ldrb r1, [r0, #5]
	ldr r0, [r0, #0x1c]
	add r3, r3, r0
	smulbb r0, r2, r1
	add r1, r3, #0x1f
	bic r1, r1, #0x1f
	add r0, r0, r0, lsr #31
	add r0, r1, r0, asr #1
	add r0, r0, #0x1f
	bic r3, r0, #0x1f
	b _02052A24
_020529F4:
	ldrb ip, [r0, #4]
	ldrb r1, [r0, #5]
	ldrh lr, [r0, #0xa]
	smulbb r0, ip, r1
	add r1, r3, lr
	add r1, r1, #0x1f
	add r0, r0, r0, lsr #31
	bic r1, r1, #0x1f
	mov r0, r0, asr #1
	mla r0, r2, r0, r1
	add r0, r0, #0x1f
	bic r3, r0, #0x1f
_02052A24:
	mov r0, r3
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Sets where each part goes in the memory FontFile__GetBufferSize asked for.
NONMATCH_FUNC void FontFile__DivideBuffer(FontFile *work, FontHeader *header)
{
#ifdef NON_MATCHING
    u32 offset = 0;

    work->header = (FontHeader *)work->buffer;
    offset += sizeof(FontHeader);

    if (header->xAdvanceBlockOffset != 0)
    {
        work->charWidthPtr = work->buffer + offset;
        offset             = MATH_ROUNDUP32(offset + header->characterCount);
    }

    if (header->block3Offset != 0)
    {
        work->block3Ptr = work->buffer + offset;
        offset          = MATH_ROUNDUP32(offset + header->block3Count * FONTFILE_BLOCK3_ENTRY_SIZE);
    }

    if (header->charInfoBlockOffset != 0)
    {
        work->charInfo = (FontCharacterInfo *)(work->buffer + offset);
        offset         = MATH_ROUNDUP32(offset + header->characterCount * sizeof(FontCharacterInfo));

        switch (work->mode)
        {
            case FONTFILE_MODE_STREAM:
            case FONTFILE_MODE_STREAM_SYSTEM:
                work->compressedPixels = work->buffer + offset;
                offset                 = MATH_ROUNDUP32(offset + header->singleCharacterSize);
                work->pixels           = work->buffer + offset;
                work->charData         = NULL;
                break;

            case FONTFILE_MODE_COMPRESSED:
                work->compressedPixels = NULL;
                work->pixels           = work->buffer + offset;
                offset                 = MATH_ROUNDUP32(offset + GetCharacterPixelsSize(header));
                work->charData         = work->buffer + offset;
                break;

            case FONTFILE_MODE_DECOMPRESSED:
                work->compressedPixels = work->buffer + offset;
                work->pixels           = NULL;
                offset                 = MATH_ROUNDUP32(offset + header->singleCharacterSize);
                work->charData         = work->buffer + offset;
                break;
        }
    }
#else
    // clang-format off
	ldr r2, [r0, #0x84]
	mov ip, #0
	str r2, [r0, #0x54]
	ldr r3, [r1, #0x10]
	add r2, ip, #0x20
	cmp r3, #0
	beq _02052A64
	ldr r3, [r0, #0x84]
	add r3, r3, r2
	str r3, [r0, #0x5c]
	ldrh r3, [r1, #6]
	add r2, r2, r3
	add r2, r2, #0x1f
	bic r2, r2, #0x1f
_02052A64:
	ldr r3, [r1, #0x14]
	cmp r3, #0
	beq _02052A8C
	ldr r3, [r0, #0x84]
	add r3, r3, r2
	str r3, [r0, #0x60]
	ldrh r3, [r1, #8]
	add r2, r2, r3, lsl #5
	add r2, r2, #0x1f
	bic r2, r2, #0x1f
_02052A8C:
	ldr r3, [r1, #0xc]
	cmp r3, #0
	bxeq lr
	ldr r3, [r0, #0x84]
	add r3, r3, r2
	str r3, [r0, #0x58]
	ldrh ip, [r1, #6]
	ldr r3, [r0, #0]
	add r2, r2, ip, lsl #3
	add r2, r2, #0x1f
	cmp r3, #3
	bic r2, r2, #0x1f
	addls pc, pc, r3, lsl #2
	bx lr
_02052AC4:
	b _02052AD4
	b _02052B08
	b _02052B48
	b _02052AD4
_02052AD4:
	ldr ip, [r0, #0x84]
	mov r3, #0
	add ip, ip, r2
	str ip, [r0, #0x6c]
	ldrh ip, [r1, #0xa]
	ldr r1, [r0, #0x84]
	add r2, r2, ip
	add r2, r2, #0x1f
	bic r2, r2, #0x1f
	add r1, r1, r2
	str r1, [r0, #0x70]
	str r3, [r0, #0x7c]
	bx lr
_02052B08:
	mov r3, #0
	str r3, [r0, #0x6c]
	ldr r3, [r0, #0x84]
	add r3, r3, r2
	str r3, [r0, #0x70]
	ldrb ip, [r1, #4]
	ldrb r1, [r1, #5]
	ldr r3, [r0, #0x84]
	smulbb r1, ip, r1
	add r1, r1, r1, lsr #31
	add r1, r2, r1, asr #1
	add r1, r1, #0x1f
	bic r1, r1, #0x1f
	add r1, r3, r1
	str r1, [r0, #0x7c]
	bx lr
_02052B48:
	ldr ip, [r0, #0x84]
	mov r3, #0
	add ip, ip, r2
	str ip, [r0, #0x6c]
	ldrh r1, [r1, #0xa]
	str r3, [r0, #0x70]
	add r1, r2, r1
	add r2, r1, #0x1f
	ldr r1, [r0, #0x84]
	bic r2, r2, #0x1f
	add r1, r1, r2
	str r1, [r0, #0x7c]
	bx lr
// clang-format on
#endif
}

// Draws a character at (x, y) of 'pixels', which has 'sizeX' by 'sizeY' tiles, and returns the x of the next one.
// 'width' is how much room it takes, or 0 for its own width; with 'centered', it goes in the middle of it.
// 'colorOffset' is added to each of its colors but 0. With 'transparent', color 0 leaves what was there.
NONMATCH_FUNC s16 FontFile__DrawCharacter(FontFile *work, u16 character, s32 width, void *pixels, u16 sizeX, u16 sizeY, s16 x, s16 y, u16 colorOffset, BOOL transparent, BOOL centered)
{
#ifdef NON_MATCHING
    u32 room      = width;
    u32 charWidth = FontFile__GetCharXAdvance(work, character);
    s16 drawnY    = FontFile__GetPixelHeight(work);
    s32 tileWidth = FontFile__GetTileWidth(work);
    s16 drawnX;
    s16 sourceX;
    s16 sourceY;
    s16 endX;

    if (room == 0)
        room = centered ? (u16)(tileWidth * 8) : charWidth;

    endX = x + room;

    if (centered)
    {
        if (charWidth > room)
        {
            sourceX = (s32)(charWidth - room) >> 1;
            drawnX  = room;
        }
        else
        {
            x += (s32)(room - charWidth) >> 1;
            drawnX  = charWidth;
            sourceX = 0;
        }
    }
    else
    {
        drawnX  = MATH_MIN(charWidth, room);
        sourceX = 0;
    }
    sourceY = 0;

    // leave out what is past each side
    if (x < 0)
    {
        drawnX += x;
        sourceX -= x;
        x = 0;
    }

    if (y < 0)
    {
        drawnY += y;
        sourceY -= y;
        y = 0;
    }

    s32 past = x + drawnX - sizeX * 8;
    if (past > 0)
        drawnX -= past;

    past = y + drawnY - sizeY * 8;
    if (past > 0)
        drawnY -= past;

    if (drawnX <= 0 || drawnY <= 0)
        return endX;

    if (transparent)
        TilePixels__CopyTransparent(FontFile__GetPixels(work, character), tileWidth, (u16)sourceX, (u16)sourceY, drawnX, drawnY, pixels, sizeX, x, y, colorOffset);
    else
        TilePixels__Copy(FontFile__GetPixels(work, character), tileWidth, (u16)sourceX, (u16)sourceY, drawnX, drawnY, pixels, sizeX, x, y, colorOffset);

    return endX;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x28
	str r1, [sp, #0x1c]
	mov r10, r0
	mov r6, r2
	mov r11, r3
	ldr r9, [sp, #0x58]
	ldr r8, [sp, #0x5c]
	bl FontFile__GetCharXAdvance
	mov r5, r0
	mov r0, r10
	bl FontFile__GetPixelHeight
	mov r7, r0
	mov r0, r10
	bl FontFile__GetTileWidth
	str r0, [sp, #0x24]
	cmp r6, #0
	bne _02052BE0
	ldr r0, [sp, #0x68]
	cmp r0, #0
	moveq r6, r5
	beq _02052BE0
	ldr r0, [sp, #0x24]
	mov r0, r0, lsl #0x13
	mov r6, r0, lsr #0x10
_02052BE0:
	add r0, r9, r6
	ldr r1, [sp, #0x68]
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	cmp r1, #0
	str r0, [sp, #0x20]
	beq _02052C3C
	cmp r5, r6
	bls _02052C1C
	sub r0, r5, r6
	mov r0, r0, lsl #0xf
	mov r1, r6, lsl #0x10
	mov r4, r0, asr #0x10
	mov r6, r1, asr #0x10
	b _02052C50
_02052C1C:
	sub r0, r6, r5
	add r1, r9, r0, asr #1
	mov r0, r5, lsl #0x10
	mov r1, r1, lsl #0x10
	mov r6, r0, asr #0x10
	mov r9, r1, asr #0x10
	mov r4, #0
	b _02052C50
_02052C3C:
	cmp r5, r6
	movls r6, r5
	mov r0, r6, lsl #0x10
	mov r4, #0
	mov r6, r0, asr #0x10
_02052C50:
	mov r0, r7, lsl #0x10
	cmp r9, #0
	mov r7, r0, asr #0x10
	mov r5, #0
	bge _02052C80
	add r0, r6, r9
	sub r1, r4, r9
	mov r0, r0, lsl #0x10
	mov r1, r1, lsl #0x10
	mov r9, r5
	mov r6, r0, asr #0x10
	mov r4, r1, asr #0x10
_02052C80:
	cmp r8, #0
	bge _02052CA4
	add r0, r7, r8
	sub r1, r5, r8
	mov r0, r0, lsl #0x10
	mov r1, r1, lsl #0x10
	mov r7, r0, asr #0x10
	mov r5, r1, asr #0x10
	mov r8, #0
_02052CA4:
	ldrh r0, [sp, #0x50]
	add r1, r9, r6
	sub r0, r1, r0, lsl #3
	cmp r0, #0
	subgt r0, r6, r0
	movgt r0, r0, lsl #0x10
	movgt r6, r0, asr #0x10
	ldrh r0, [sp, #0x54]
	add r1, r8, r7
	sub r0, r1, r0, lsl #3
	cmp r0, #0
	subgt r0, r7, r0
	movgt r0, r0, lsl #0x10
	movgt r7, r0, asr #0x10
	cmp r6, #0
	cmpgt r7, #0
	ldrle r0, [sp, #0x20]
	addle sp, sp, #0x28
	ldmleia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, [sp, #0x64]
	cmp r0, #0
	mov r0, r10
	beq _02052D64
	ldr r1, [sp, #0x1c]
	bl FontFile__GetPixels
	mov r1, r6, lsl #0x10
	mov r6, r1, lsr #0x10
	mov r1, r7, lsl #0x10
	str r6, [sp]
	mov r1, r1, lsr #0x10
	ldrh r6, [sp, #0x50]
	stmib sp, {r1, r11}
	mov r2, r9, lsl #0x10
	str r6, [sp, #0xc]
	mov r1, r2, lsr #0x10
	mov r4, r4, lsl #0x10
	mov r3, r8, lsl #0x10
	str r1, [sp, #0x10]
	mov r1, r3, lsr #0x10
	mov r5, r5, lsl #0x10
	str r1, [sp, #0x14]
	ldrh r6, [sp, #0x60]
	ldr r1, [sp, #0x24]
	mov r2, r4, lsr #0x10
	mov r3, r5, lsr #0x10
	str r6, [sp, #0x18]
	bl TilePixels__CopyTransparent
	b _02052DC4
_02052D64:
	ldr r1, [sp, #0x1c]
	bl FontFile__GetPixels
	mov r1, r6, lsl #0x10
	mov r6, r1, lsr #0x10
	mov r1, r7, lsl #0x10
	str r6, [sp]
	mov r1, r1, lsr #0x10
	ldrh r6, [sp, #0x50]
	stmib sp, {r1, r11}
	mov r2, r9, lsl #0x10
	str r6, [sp, #0xc]
	mov r1, r2, lsr #0x10
	mov r4, r4, lsl #0x10
	mov r3, r8, lsl #0x10
	str r1, [sp, #0x10]
	mov r1, r3, lsr #0x10
	mov r5, r5, lsl #0x10
	str r1, [sp, #0x14]
	ldrh r6, [sp, #0x60]
	ldr r1, [sp, #0x24]
	mov r2, r4, lsr #0x10
	mov r3, r5, lsr #0x10
	str r6, [sp, #0x18]
	bl TilePixels__Copy
_02052DC4:
	ldr r0, [sp, #0x20]
	add sp, sp, #0x28
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// FontFile__DrawCharacter on a canvas.
NONMATCH_FUNC s16 FontFile__DrawCharacterOnCanvas(FontFile *work, u16 character, s32 width, TileCanvas *canvas, s16 x, s16 y, u16 colorOffset, BOOL transparent, BOOL centered)
{
#ifdef NON_MATCHING
    void *pixels = TileCanvas__GetPixels(canvas);
    s32 sizeX    = TileCanvas__GetSizeX(canvas);
    s32 sizeY    = TileCanvas__GetSizeY(canvas);

    s16 endX = FontFile__DrawCharacter(work, character, width, pixels, sizeX, sizeY, x, y, colorOffset, transparent, centered);
    s16 endY = y + FontFile__GetPixelHeight(work);

    MarkCanvasDirty(canvas, sizeX, sizeY, x, y, endX, endY);

    return endX;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, lr}
	sub sp, sp, #0x1c
	mov r7, r3
	mov r9, r0
	mov r0, r7
	mov r10, r1
	mov r8, r2
	ldr r6, [sp, #0x44]
	bl TileCanvas__GetPixels
	mov r5, r0
	mov r0, r7
	bl TileCanvas__GetSizeX
	mov r4, r0
	mov r0, r7
	bl TileCanvas__GetSizeY
	mov r1, r10
	mov r3, r5
	mov r5, r0
	str r4, [sp]
	mov r2, r8
	ldrsh r10, [sp, #0x40]
	str r5, [sp, #4]
	ldrh r8, [sp, #0x48]
	str r10, [sp, #8]
	str r6, [sp, #0xc]
	str r8, [sp, #0x10]
	ldr r0, [sp, #0x4c]
	ldr r8, [sp, #0x50]
	str r0, [sp, #0x14]
	mov r0, r9
	str r8, [sp, #0x18]
	bl FontFile__DrawCharacter
	mov r8, r0
	mov r0, r9
	ldrsh r9, [sp, #0x40]
	mov r10, r8
	bl FontFile__GetPixelHeight
	ldrsh r1, [sp, #0x40]
	add r0, r6, r0
	mov r0, r0, lsl #0x10
	cmp r1, #0
	movlt r9, #0
	mov r1, r9, asr #3
	cmp r4, r9, asr #3
	suble r1, r4, #1
	movle r1, r1, lsl #0x10
	movle r1, r1, asr #0x10
	cmp r6, #0
	movlt r6, #0
	mov r2, r6, asr #3
	cmp r5, r6, asr #3
	suble r2, r5, #1
	movle r2, r2, lsl #0x10
	movle r2, r2, asr #0x10
	cmp r8, #0
	movlt r10, #0
	add r3, r10, #7
	mov r3, r3, lsl #0xd
	cmp r4, r3, asr #16
	mov r3, r3, asr #0x10
	suble r3, r4, #1
	movle r3, r3, lsl #0x10
	mov r0, r0, asr #0x10
	movle r3, r3, asr #0x10
	cmp r0, #0
	movlt r0, #0
	add r0, r0, #7
	mov r0, r0, lsl #0xd
	cmp r5, r0, asr #16
	mov r0, r0, asr #0x10
	suble r0, r5, #1
	movle r0, r0, lsl #0x10
	movle r0, r0, asr #0x10
	cmp r1, r3
	cmplt r2, r0
	bge _02052F2C
	mov r0, r0, lsl #0x10
	mov r1, r1, lsl #0x10
	mov r2, r2, lsl #0x10
	mov r3, r3, lsl #0x10
	mov r4, r0, lsr #0x10
	mov r0, r7
	mov r1, r1, lsr #0x10
	mov r2, r2, lsr #0x10
	mov r3, r3, lsr #0x10
	str r4, [sp]
	bl TileCanvas__MarkDirty
_02052F2C:
	mov r0, r8
	add sp, sp, #0x1c
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Draws a text in Shift JIS, formatted as printf does, on 'pixels'. See FontFile__DrawTextV.
NONMATCH_FUNC void FontFile__Print(FontFile *work, s32 charWidth, s32 lineHeight, void *pixels, u16 sizeX, u16 sizeY, s16 x, s16 y, u16 colorOffset, BOOL transparent, FontFileAlign align,
                     FontTextBounds *bounds, const char *format, ...)
{
#ifdef NON_MATCHING
    va_list args;
    u16 *text = ConvertFormat(format);

    va_start(args, format);
    FontFile__DrawTextV(work, charWidth, lineHeight, pixels, sizeX, sizeY, x, y, colorOffset, transparent, align, bounds, text, args);
    va_end(args);

    HeapFree(HEAP_SYSTEM, text);
#else
    // clang-format off
	stmdb sp!, {r0, r1, r2, r3}
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #0x28
	mov r8, r0
	ldr r0, [sp, #0x78]
	mov r7, r1
	mov r6, r2
	mov r5, r3
	bl STD_GetStringLength
	mov r9, r0
	add r0, r9, #1
	mov r0, r0, lsl #1
	bl _AllocHeadHEAP_SYSTEM
	mov r1, #0
	str r1, [sp]
	ldr r2, [sp, #0x78]
	mov r3, r1
	mov r4, r0
	bl STD_ConvertStringSjisToUnicode
	mov r1, r7
	mov r2, r6
	mov r3, r5
	ldrh r7, [sp, #0x58]
	mov ip, r9, lsl #1
	mov r5, #0
	strh r5, [r4, ip]
	str r7, [sp]
	ldrh r6, [sp, #0x5c]
	ldrsh r5, [sp, #0x60]
	ldrsh r7, [sp, #0x64]
	str r6, [sp, #4]
	str r5, [sp, #8]
	str r7, [sp, #0xc]
	ldrh r6, [sp, #0x68]
	ldr r5, [sp, #0x6c]
	ldrh r7, [sp, #0x70]
	str r6, [sp, #0x10]
	str r5, [sp, #0x14]
	add r5, sp, #0x78
	bic r5, r5, #3
	ldr r6, [sp, #0x74]
	str r7, [sp, #0x18]
	str r6, [sp, #0x1c]
	mov r0, r8
	add r5, r5, #4
	str r4, [sp, #0x20]
	str r5, [sp, #0x24]
	bl FontFile__DrawTextV
	mov r0, r4
	bl _FreeHEAP_SYSTEM
	add sp, sp, #0x28
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	add sp, sp, #0x10
	bx lr
// clang-format on
#endif
}

// FontFile__Print on a canvas.
NONMATCH_FUNC void FontFile__PrintOnCanvas(FontFile *work, s32 charWidth, s32 lineHeight, TileCanvas *canvas, s16 x, s16 y, u16 colorOffset, BOOL transparent, FontFileAlign align,
                             FontTextBounds *bounds, const char *format, ...)
{
#ifdef NON_MATCHING
    va_list args;
    u16 *text = ConvertFormat(format);

    va_start(args, format);
    FontFile__DrawTextOnCanvasV(work, charWidth, lineHeight, canvas, x, y, colorOffset, transparent, align, bounds, text, args);
    va_end(args);

    HeapFree(HEAP_SYSTEM, text);
#else
    // clang-format off
	stmdb sp!, {r0, r1, r2, r3}
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #0x20
	mov r8, r0
	ldr r0, [sp, #0x68]
	mov r7, r1
	mov r6, r2
	mov r5, r3
	bl STD_GetStringLength
	mov r9, r0
	add r0, r9, #1
	mov r0, r0, lsl #1
	bl _AllocHeadHEAP_SYSTEM
	mov r1, #0
	str r1, [sp]
	ldr r2, [sp, #0x68]
	mov r3, r1
	mov r4, r0
	bl STD_ConvertStringSjisToUnicode
	mov r1, r7
	mov r2, r6
	mov r3, r5
	ldrsh r7, [sp, #0x50]
	mov ip, r9, lsl #1
	mov r5, #0
	strh r5, [r4, ip]
	ldrsh r6, [sp, #0x54]
	str r7, [sp]
	ldrh r5, [sp, #0x58]
	str r6, [sp, #4]
	ldrh r6, [sp, #0x60]
	str r5, [sp, #8]
	ldr r5, [sp, #0x5c]
	mov r0, r8
	str r5, [sp, #0xc]
	ldr r5, [sp, #0x64]
	str r6, [sp, #0x10]
	str r5, [sp, #0x14]
	add r5, sp, #0x68
	bic r5, r5, #3
	str r4, [sp, #0x18]
	add r5, r5, #4
	str r5, [sp, #0x1c]
	bl FontFile__DrawTextOnCanvasV
	mov r0, r4
	bl _FreeHEAP_SYSTEM
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	add sp, sp, #0x10
	bx lr
// clang-format on
#endif
}

// FontFile__PrintOnCanvas with the text in UTF-16.
NONMATCH_FUNC void FontFile__PrintUnicodeOnCanvas(FontFile *work, s32 charWidth, s32 lineHeight, TileCanvas *canvas, s16 x, s16 y, u16 colorOffset, BOOL transparent, FontFileAlign align,
                                    FontTextBounds *bounds, const u16 *format, ...)
{
#ifdef NON_MATCHING
    va_list args;

    va_start(args, format);
    FontFile__DrawTextOnCanvasV(work, charWidth, lineHeight, canvas, x, y, colorOffset, transparent, align, bounds, format, args);
    va_end(args);
#else
    // clang-format off
	stmdb sp!, {r0, r1, r2, r3}
	stmdb sp!, {r4, lr}
	sub sp, sp, #0x20
	ldrsh lr, [sp, #0x38]
	ldrsh ip, [sp, #0x3c]
	ldrh r4, [sp, #0x40]
	str lr, [sp]
	str ip, [sp, #4]
	str r4, [sp, #8]
	ldr ip, [sp, #0x44]
	ldrh r4, [sp, #0x48]
	str ip, [sp, #0xc]
	add ip, sp, #0x50
	bic ip, ip, #3
	ldr lr, [sp, #0x4c]
	str r4, [sp, #0x10]
	str lr, [sp, #0x14]
	ldr lr, [sp, #0x50]
	add ip, ip, #4
	str lr, [sp, #0x18]
	str ip, [sp, #0x1c]
	bl FontFile__DrawTextOnCanvasV
	add sp, sp, #0x20
	ldmia sp!, {r4, lr}
	add sp, sp, #0x10
	bx lr
// clang-format on
#endif
}

// Formats a text and draws it on 'pixels', which has 'sizeX' by 'sizeY' tiles, aligned to (x, y).
// 'charWidth' and 'lineHeight' are for all of its characters and lines, or 0 for the font's own.
// 'bounds' is where to write what it took, or NULL.
NONMATCH_FUNC void FontFile__DrawTextV(FontFile *work, s32 charWidth, s32 lineHeight, void *pixels, u16 sizeX, u16 sizeY, s16 x, s16 y, u16 colorOffset, BOOL transparent, FontFileAlign align,
                         FontTextBounds *bounds, const u16 *format, va_list args)
{
#ifdef NON_MATCHING
    enum
    {
        COLUMN_LEFT,
        COLUMN_CENTER,
        COLUMN_RIGHT,
    };

    enum
    {
        ROW_BOTTOM,
        ROW_MIDDLE,
        ROW_TOP,
    };

    u16 text[FONTFILE_TEXT_LENGTH];
    char sjis[2][FONTFILE_TEXT_BYTE_COUNT]; // the format, and what it makes
    const u16 *current;
    BOOL centered;
    s32 column;
    u32 height;
    s32 cursorX;
    s32 cursorY;

    MI_CpuClear16(text, sizeof(text));

    if (format[0] == UNICODE_CHAR('%', 0x25) && format[1] == UNICODE_CHAR('s', 0x73) && format[2] == 0)
    {
        // "%s" alone: the argument is the text, in UTF-16
        MI_CpuCopy16(va_arg(args, const u16 *), text, sizeof(text) - sizeof(u16));
    }
    else
    {
        MI_CpuClear32(sjis, sizeof(sjis));

        STD_ConvertStringUnicodeToSjis(sjis[0], NULL, format, NULL, NULL);
        OS_VSNPrintf(sjis[1], sizeof(sjis[1]), sjis[0], args);
        STD_ConvertStringSjisToUnicode(text, NULL, sjis[1], NULL, NULL);
    }

    if (lineHeight == 0)
        lineHeight = FontFile__GetPixelHeight(work);

    // characters that all have the same width go in the middle of it
    centered = charWidth != 0;

    if (align == FONTFILE_ALIGN_DEFAULT)
        align = FONTFILE_ALIGN_TOP_LEFT;
    align--;

    height = FontFile__GetTextHeight(work, lineHeight, text);

    switch (align / 3)
    {
        case ROW_BOTTOM:
            y -= height;
            break;

        case ROW_MIDDLE:
            y -= height >> 1;
            break;

        case ROW_TOP:
            break;
    }

    column = align % 3;

    current = text;
    switch (column)
    {
        case COLUMN_LEFT:
            cursorX = x;
            break;

        case COLUMN_CENTER:
            cursorX = x - (FontFile__GetLineWidth(work, charWidth, current) >> 1);
            break;

        case COLUMN_RIGHT:
            cursorX = x - FontFile__GetLineWidth(work, charWidth, current);
            break;
    }
    cursorY = y;

    for (; *current != 0; current++)
    {
        if (*current == UNICODE_CHAR('\n', 0x0A))
        {
            cursorY += lineHeight;

            switch (column)
            {
                case COLUMN_LEFT:
                    cursorX = x;
                    break;

                case COLUMN_CENTER:
                    cursorX = x - (FontFile__GetLineWidth(work, charWidth, current + 1) >> 1);
                    break;

                case COLUMN_RIGHT:
                    cursorX = x - FontFile__GetLineWidth(work, charWidth, current + 1);
                    break;
            }
        }
        else
        {
            cursorX = FontFile__DrawCharacter(work, GetFontCharacterFromUTF(*current), charWidth, pixels, sizeX, sizeY, cursorX, cursorY, colorOffset, transparent, centered);
        }
    }

    if (bounds == NULL)
        return;

    // the original gives the line's height where the character's width goes, so 'left' and 'right' are only right
    // for a font as wide as it is high
    u32 width = FontFile__GetTextWidth(work, lineHeight, text);

    switch (column)
    {
        case COLUMN_LEFT:
            break;

        case COLUMN_CENTER:
            x -= width >> 1;
            break;

        case COLUMN_RIGHT:
            x -= width;
            break;
    }

    bounds->left    = x;
    bounds->top     = y;
    bounds->right   = x + width;
    bounds->bottom  = y + height;
    bounds->cursorX = cursorX;
    bounds->cursorY = cursorY;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x228
	sub sp, sp, #0x400
	str r3, [sp, #0x1c]
	ldr r3, [sp, #0x650]
	mov r9, r1
	str r3, [sp, #0x650]
	ldr r3, [sp, #0x654]
	add r1, sp, #0x400
	str r3, [sp, #0x654]
	ldr r8, [sp, #0x658]
	ldr r3, [sp, #0x65c]
	mov r10, r0
	str r3, [sp, #0x65c]
	ldr r3, [sp, #0x660]
	mov r11, r2
	str r3, [sp, #0x660]
	ldr r3, [sp, #0x664]
	ldr r6, [sp, #0x670]
	str r3, [sp, #0x664]
	ldr r3, [sp, #0x66c]
	add r1, r1, #0x28
	mov r0, #0
	mov r2, #0x200
	ldr r5, [sp, #0x668]
	str r3, [sp, #0x66c]
	bl MIi_CpuClear16
	ldrh r0, [r6, #0]
	cmp r0, #0x25
	ldreqh r0, [r6, #2]
	cmpeq r0, #0x73
	ldreqh r0, [r6, #4]
	cmpeq r0, #0
	bne _020531E4
	ldr r0, [sp, #0x674]
	add r1, sp, #0x400
	ldr r0, [r0, #0]
	ldr r2, =0x000001FE
	add r1, r1, #0x28
	bl MIi_CpuCopy16
	b _0205323C
_020531E4:
	mov r0, #0
	add r1, sp, #0x28
	mov r2, #0x400
	bl MIi_CpuClear32
	mov r1, #0
	mov r2, r6
	add r0, sp, #0x28
	mov r3, r1
	str r1, [sp]
	bl STD_ConvertStringUnicodeToSjis
	ldr r3, [sp, #0x674]
	add r0, sp, #0x228
	mov r1, #0x200
	add r2, sp, #0x28
	bl OS_VSNPrintf
	mov r1, #0
	add r0, sp, #0x400
	add r0, r0, #0x28
	add r2, sp, #0x228
	mov r3, r1
	str r1, [sp]
	bl STD_ConvertStringSjisToUnicode
_0205323C:
	cmp r11, #0
	bne _02053250
	mov r0, r10
	bl FontFile__GetPixelHeight
	mov r11, r0
_02053250:
	cmp r9, #0
	movne r0, #1
	strne r0, [sp, #0x20]
	moveq r0, #0
	streq r0, [sp, #0x20]
	cmp r5, #0
	moveq r5, #6
	subne r0, r5, #1
	movne r0, r0, lsl #0x10
	add r2, sp, #0x400
	movne r5, r0, lsr #0x10
	mov r0, r10
	mov r1, r11
	add r2, r2, #0x28
	bl FontFile__GetTextHeight
	ldr r1, =0x55555556
	str r0, [sp, #0x24]
	smull r0, r2, r1, r5
	adds r2, r2, r5, lsr #31
	beq _020532B0
	cmp r2, #1
	beq _020532CC
	cmp r2, #2
	b _020532E4
_020532B0:
	ldr r1, [sp, #0x65c]
	ldr r0, [sp, #0x24]
	sub r0, r1, r0
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp, #0x65c]
	b _020532E4
_020532CC:
	ldr r1, [sp, #0x65c]
	ldr r0, [sp, #0x24]
	sub r0, r1, r0, lsr #1
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp, #0x65c]
_020532E4:
	ldr r1, =0x55555556
	mov r2, #3
	smull r0, r3, r1, r5
	add r3, r3, r5, lsr #31
	smull r0, r1, r2, r3
	subs r3, r5, r0
	beq _02053314
	cmp r3, #1
	beq _0205331C
	cmp r3, #2
	moveq r7, #2
	b _02053320
_02053314:
	mov r7, #0
	b _02053320
_0205331C:
	mov r7, #1
_02053320:
	add r6, sp, #0x400
	cmp r7, #0
	add r6, r6, #0x28
	beq _02053344
	cmp r7, #1
	beq _0205334C
	cmp r7, #2
	beq _02053364
	b _02053378
_02053344:
	mov r4, r8
	b _02053378
_0205334C:
	mov r0, r10
	mov r1, r9
	mov r2, r6
	bl FontFile__GetLineWidth
	sub r4, r8, r0, lsr #1
	b _02053378
_02053364:
	mov r0, r10
	mov r1, r9
	mov r2, r6
	bl FontFile__GetLineWidth
	sub r4, r8, r0
_02053378:
	ldrh r0, [r6, #0]
	ldr r5, [sp, #0x65c]
	cmp r0, #0
	beq _02053454
_02053388:
	cmp r0, #0xa
	bne _020533E8
	cmp r7, #0
	add r5, r5, r11
	beq _020533B0
	cmp r7, #1
	beq _020533B8
	cmp r7, #2
	beq _020533D0
	b _02053448
_020533B0:
	mov r4, r8
	b _02053448
_020533B8:
	mov r0, r10
	mov r1, r9
	add r2, r6, #2
	bl FontFile__GetLineWidth
	sub r4, r8, r0, lsr #1
	b _02053448
_020533D0:
	mov r0, r10
	mov r1, r9
	add r2, r6, #2
	bl FontFile__GetLineWidth
	sub r4, r8, r0
	b _02053448
_020533E8:
	bl GetFontCharacterFromUTF
	ldr r1, [sp, #0x650]
	mov r0, r0, lsl #0x10
	str r1, [sp]
	ldr r1, [sp, #0x654]
	ldr r3, [sp, #0x1c]
	str r1, [sp, #4]
	mov r1, r0, lsr #0x10
	mov r0, r4, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp, #8]
	mov r0, r5, lsl #0x10
	mov r0, r0, asr #0x10
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x660]
	mov r2, r9
	str r0, [sp, #0x10]
	ldr r0, [sp, #0x664]
	str r0, [sp, #0x14]
	ldr r0, [sp, #0x20]
	str r0, [sp, #0x18]
	mov r0, r10
	bl FontFile__DrawCharacter
	mov r4, r0
_02053448:
	ldrh r0, [r6, #2]!
	cmp r0, #0
	bne _02053388
_02053454:
	ldr r0, [sp, #0x66c]
	cmp r0, #0
	addeq sp, sp, #0x228
	addeq sp, sp, #0x400
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	add r2, sp, #0x400
	add r2, r2, #0x28
	mov r0, r10
	mov r1, r11
	bl FontFile__GetTextWidth
	cmp r7, #0
	beq _020534AC
	cmp r7, #1
	beq _020534A0
	cmp r7, #2
	subeq r1, r8, r0
	moveq r1, r1, lsl #0x10
	moveq r8, r1, asr #0x10
	b _020534AC
_020534A0:
	sub r1, r8, r0, lsr #1
	mov r1, r1, lsl #0x10
	mov r8, r1, asr #0x10
_020534AC:
	ldr r1, [sp, #0x66c]
	strh r8, [r1]
	ldr r2, [sp, #0x65c]
	strh r2, [r1, #2]
	add r1, r8, r0
	ldr r0, [sp, #0x66c]
	strh r1, [r0, #4]
	ldr r1, [sp, #0x65c]
	ldr r0, [sp, #0x24]
	add r1, r1, r0
	ldr r0, [sp, #0x66c]
	strh r1, [r0, #6]
	strh r4, [r0, #8]
	strh r5, [r0, #0xa]
	add sp, sp, #0x228
	add sp, sp, #0x400
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// FontFile__DrawTextV on a canvas.
NONMATCH_FUNC void FontFile__DrawTextOnCanvasV(FontFile *work, s32 charWidth, s32 lineHeight, TileCanvas *canvas, s16 x, s16 y, u16 colorOffset, BOOL transparent, FontFileAlign align,
                                 FontTextBounds *bounds, const u16 *format, va_list args)
{
#ifdef NON_MATCHING
    FontTextBounds localBounds;

    void *pixels = TileCanvas__GetPixels(canvas);
    s32 sizeX    = TileCanvas__GetSizeX(canvas);
    s32 sizeY    = TileCanvas__GetSizeY(canvas);

    if (bounds == NULL)
        bounds = &localBounds;

    FontFile__DrawTextV(work, charWidth, lineHeight, pixels, sizeX, sizeY, x, y, colorOffset, transparent, align, bounds, format, args);

    MarkCanvasDirty(canvas, sizeX, sizeY, bounds->left, bounds->top, bounds->right, bounds->bottom);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x34
	mov r7, r3
	mov r10, r0
	mov r0, r7
	mov r9, r1
	mov r8, r2
	ldr r6, [sp, #0x6c]
	bl TileCanvas__GetPixels
	mov r11, r0
	mov r0, r7
	bl TileCanvas__GetSizeX
	mov r4, r0
	mov r0, r7
	bl TileCanvas__GetSizeY
	mov r5, r0
	cmp r6, #0
	ldrsh r1, [sp, #0x58]
	stmia sp, {r4, r5}
	str r1, [sp, #8]
	ldrsh r0, [sp, #0x5c]
	ldrh r1, [sp, #0x60]
	addeq r6, sp, #0x28
	str r0, [sp, #0xc]
	str r1, [sp, #0x10]
	ldr r0, [sp, #0x64]
	ldrh r1, [sp, #0x68]
	str r0, [sp, #0x14]
	ldr r0, [sp, #0x70]
	str r1, [sp, #0x18]
	str r6, [sp, #0x1c]
	str r0, [sp, #0x20]
	ldr ip, [sp, #0x74]
	mov r0, r10
	mov r1, r9
	mov r2, r8
	mov r3, r11
	str ip, [sp, #0x24]
	bl FontFile__DrawTextV
	ldrsh r2, [r6, #0]
	ldrsh r3, [r6, #2]
	ldrsh r0, [r6, #4]
	cmp r2, #0
	movlt r2, #0
	cmp r4, r2, asr #3
	mov r2, r2, asr #3
	suble r2, r4, #1
	movle r2, r2, lsl #0x10
	movle r2, r2, asr #0x10
	cmp r3, #0
	movlt r3, #0
	cmp r5, r3, asr #3
	mov r3, r3, asr #3
	suble r3, r5, #1
	movle r3, r3, lsl #0x10
	movle r3, r3, asr #0x10
	cmp r0, #0
	movlt r0, #0
	add r0, r0, #7
	mov r0, r0, lsl #0xd
	cmp r4, r0, asr #16
	mov r0, r0, asr #0x10
	suble r0, r4, #1
	movle r0, r0, lsl #0x10
	ldrsh r1, [r6, #6]
	movle r0, r0, asr #0x10
	cmp r1, #0
	movlt r1, #0
	add r1, r1, #7
	mov r1, r1, lsl #0xd
	cmp r5, r1, asr #16
	mov r1, r1, asr #0x10
	suble r1, r5, #1
	movle r1, r1, lsl #0x10
	movle r1, r1, asr #0x10
	cmp r2, r0
	cmplt r3, r1
	addge sp, sp, #0x34
	ldmgeia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r1, r1, lsl #0x10
	mov r2, r2, lsl #0x10
	mov r3, r3, lsl #0x10
	mov r4, r0, lsl #0x10
	mov r5, r1, lsr #0x10
	mov r0, r7
	mov r1, r2, lsr #0x10
	mov r2, r3, lsr #0x10
	mov r3, r4, lsr #0x10
	str r5, [sp]
	bl TileCanvas__MarkDirty
	add sp, sp, #0x34
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// The height of all the lines of a text. 'lineHeight' is the height of each one, or 0 for the font's own.
NONMATCH_FUNC u32 FontFile__GetTextHeight(FontFile *work, s32 lineHeight, const u16 *text)
{
#ifdef NON_MATCHING
    u32 height;

    if (lineHeight == 0)
        lineHeight = FontFile__GetPixelHeight(work);

    height = lineHeight;
    for (; *text != 0; text++)
    {
        if (*text == UNICODE_CHAR('\n', 0x0A))
            height = (u16)(height + lineHeight);
    }

    return height;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r2
	cmp r1, #0
	bne _02053680
	bl FontFile__GetPixelHeight
	mov r1, r0
_02053680:
	ldrh r2, [r4, #0]
	mov r0, r1
	cmp r2, #0
	ldmeqia sp!, {r4, pc}
_02053690:
	ldrh r2, [r4, #0]
	cmp r2, #0xa
	addeq r0, r0, r1
	moveq r0, r0, lsl #0x10
	ldrh r2, [r4, #2]!
	moveq r0, r0, lsr #0x10
	cmp r2, #0
	bne _02053690
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// The width of the longest line of a text. 'charWidth' is the width of each character, or 0 for their own.
// A line that isn't longer than the longest one so far isn't cleared: the original adds the next one to it.
NONMATCH_FUNC u32 FontFile__GetTextWidth(FontFile *work, s32 charWidth, const u16 *text)
{
#ifdef NON_MATCHING
    u16 longest = 0;
    u16 width   = 0;

    if (charWidth == 0)
    {
        for (; *text != 0; text++)
        {
            if (*text == UNICODE_CHAR('\n', 0x0A))
            {
                if (longest < width)
                {
                    longest = width;
                    width   = 0;
                }
            }
            else
            {
                width += FontFile__GetCharXAdvance(work, (u16)GetFontCharacterFromUTF(*text));
            }
        }
    }
    else
    {
        for (; *text != 0; text++)
        {
            if (*text == UNICODE_CHAR('\n', 0x0A))
            {
                if (longest < width)
                {
                    longest = width;
                    width   = 0;
                }
            }
            else
            {
                width += charWidth;
            }
        }
    }

    return MATH_MAX(longest, width);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r5, #0
	mov r7, r2
	mov r8, r0
	mov r6, r5
	cmp r1, #0
	ldrh r0, [r7, #0]
	bne _0205372C
	cmp r0, #0
	beq _0205376C
	mov r4, r5
_020536E0:
	ldrh r0, [r7, #0]
	cmp r0, #0xa
	bne _020536FC
	cmp r5, r6
	movlo r5, r6
	movlo r6, r4
	b _0205371C
_020536FC:
	bl GetFontCharacterFromUTF
	mov r1, r0, lsl #0x10
	mov r0, r8
	mov r1, r1, lsr #0x10
	bl FontFile__GetCharXAdvance
	add r0, r6, r0
	mov r0, r0, lsl #0x10
	mov r6, r0, lsr #0x10
_0205371C:
	ldrh r0, [r7, #2]!
	cmp r0, #0
	bne _020536E0
	b _0205376C
_0205372C:
	cmp r0, #0
	beq _0205376C
	mov r2, r5
_02053738:
	ldrh r0, [r7, #0]
	cmp r0, #0xa
	bne _02053754
	cmp r5, r6
	movlo r5, r6
	movlo r6, r2
	b _02053760
_02053754:
	add r0, r6, r1
	mov r0, r0, lsl #0x10
	mov r6, r0, lsr #0x10
_02053760:
	ldrh r0, [r7, #2]!
	cmp r0, #0
	bne _02053738
_0205376C:
	cmp r5, r6
	movlo r5, r6
	mov r0, r5
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// The width of the line 'text' is at the start of. 'charWidth' is the width of each character, or 0 for their own.
NONMATCH_FUNC u32 FontFile__GetLineWidth(FontFile *work, s32 charWidth, const u16 *text)
{
#ifdef NON_MATCHING
    u16 width = 0;

    if (charWidth == 0)
    {
        for (; *text != 0 && *text != UNICODE_CHAR('\n', 0x0A); text++)
        {
            width += FontFile__GetCharXAdvance(work, (u16)GetFontCharacterFromUTF(*text));
        }
    }
    else
    {
        for (; *text != 0 && *text != UNICODE_CHAR('\n', 0x0A); text++)
        {
            width += charWidth;
        }
    }

    return width;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r2
	mov r6, r0
	cmp r1, #0
	mov r4, #0
	ldrh r0, [r5, #0]
	bne _020537DC
	cmp r0, #0
	beq _02053808
_020537A0:
	ldrh r0, [r5, #0]
	cmp r0, #0xa
	beq _02053808
	bl GetFontCharacterFromUTF
	mov r1, r0, lsl #0x10
	mov r0, r6
	mov r1, r1, lsr #0x10
	bl FontFile__GetCharXAdvance
	ldrh r1, [r5, #2]!
	add r0, r4, r0
	mov r0, r0, lsl #0x10
	cmp r1, #0
	mov r4, r0, lsr #0x10
	bne _020537A0
	b _02053808
_020537DC:
	cmp r0, #0
	beq _02053808
_020537E4:
	ldrh r0, [r5, #0]
	cmp r0, #0xa
	beq _02053808
	ldrh r2, [r5, #2]!
	add r0, r4, r1
	mov r0, r0, lsl #0x10
	cmp r2, #0
	mov r4, r0, lsr #0x10
	bne _020537E4
_02053808:
	mov r0, r4
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}
