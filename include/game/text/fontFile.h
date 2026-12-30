#ifndef RUSH_FONTFILE_H
#define RUSH_FONTFILE_H

#include <global.h>
#include <game/graphics/tileCanvas.h>

#ifdef __cplusplus
extern "C"
{
#endif

// --------------------
// ENUMS
// --------------------

// where the characters of a font are
enum FontFileMode_
{
    FONTFILE_MODE_STREAM,       // in the file: each one is read and decompressed when it is asked for
    FONTFILE_MODE_COMPRESSED,   // in memory, compressed
    FONTFILE_MODE_DECOMPRESSED, // in memory, ready to be used
    FONTFILE_MODE_STREAM_SYSTEM, // as FONTFILE_MODE_STREAM, with its memory from the system's heap
    FONTFILE_MODE_NONE = 5,
};
typedef s32 FontFileMode;

// where a text goes from its position. 0 is the same as FONTFILE_ALIGN_TOP_LEFT
enum FontFileAlign_
{
    FONTFILE_ALIGN_DEFAULT,
    FONTFILE_ALIGN_BOTTOM_LEFT,
    FONTFILE_ALIGN_BOTTOM_CENTER,
    FONTFILE_ALIGN_BOTTOM_RIGHT,
    FONTFILE_ALIGN_MIDDLE_LEFT,
    FONTFILE_ALIGN_MIDDLE_CENTER,
    FONTFILE_ALIGN_MIDDLE_RIGHT,
    FONTFILE_ALIGN_TOP_LEFT,
    FONTFILE_ALIGN_TOP_CENTER,
    FONTFILE_ALIGN_TOP_RIGHT,
};
typedef u16 FontFileAlign;

// --------------------
// STRUCTS
// --------------------

typedef struct FontHeader_
{
    u32 signature;
    u8 pixelWidth;
    u8 pixelHeight;
    u16 characterCount;
    u16 block3Count;
    u16 singleCharacterSize; // the most a compressed character takes
    u32 charInfoBlockOffset; // FontCharacterInfo, from the start of the file
    u32 xAdvanceBlockOffset; // u8, the width of each character
    u32 block3Offset;        // 32 bytes each. Nothing reads them
    u32 charDataBlockOffset; // the pixels
    u32 charDataBlockSize;
} FontHeader;

typedef struct FontCharacterInfo_
{
    u16 unknown;
    u16 compressedSize;
    u32 offset; // from the start of the file
} FontCharacterInfo;

typedef struct FontFile_
{
    FontFileMode mode;
    FSFileID fileID;
    FSFile file;
    FontHeader *header;
    FontCharacterInfo *charInfo;
    u8 *charWidthPtr;
    void *block3Ptr;

    // the character each of the four buffers below has
    u16 compressedCharacter;
    u16 pixelsCharacter;
    u16 externalCompressedCharacter;
    u16 externalPixelsCharacter;

    void *compressedPixels;
    void *pixels;
    void *externalCompressedPixels; // someone else's buffer, used instead of 'compressedPixels'
    void *externalPixels;           // someone else's buffer, used instead of 'pixels'

    u8 *charData;
    u32 bufferSize;
    u8 *buffer; // everything above that isn't someone else's is in it
    void *sourceFile;
} FontFile;

// where a text was drawn, in pixels
typedef struct FontTextBounds_
{
    s16 left;
    s16 top;
    s16 right;
    s16 bottom;
    s16 cursorX; // where the next character would go
    s16 cursorY;
} FontTextBounds;

// --------------------
// FUNCTIONS
// --------------------

void FontFile__Init(FontFile *work);
void FontFile__InitFromPath(FontFile *work, const char *filePath, s32 mode);
void FontFile__InitFromHeader(FontFile *work, void *filePtr);
void FontFile__Release(FontFile *work);
s32 FontFile__GetPixelWidth(FontFile *work);
s32 FontFile__GetPixelHeight(FontFile *work);
s32 FontFile__GetTileWidth(FontFile *work);
void *FontFile__GetPixels(FontFile *work, u32 character);
s32 FontFile__GetCharXAdvance(FontFile *work, u32 character);
void FontFile__ReadCharBlock(FontFile *work, u32 character, FSFile *file, void *compressedPixels);
void *FontFile__GetPixels_Stream(FontFile *work, u32 character);
void *FontFile__GetPixels_Compressed(FontFile *work, u32 character);
void *FontFile__GetPixels_Decompressed(FontFile *work, u32 character);
void FontFile__OpenFile(FSFile *file, FSFileID *fileID, u32 *size);
void FontFile__ReadHeaderFromFile(FSFile *file, FontHeader *header);
void FontFile__LoadXAdvanceBlock(FontFile *work);
void FontFile__LoadBlock3(FontFile *work);
void FontFile__LoadCharDataBlock(FontFile *work);
u32 FontFile__GetBufferSize(FontHeader *header, s32 mode);
void FontFile__DivideBuffer(FontFile *work, FontHeader *header);

s16 FontFile__DrawCharacter(FontFile *work, u16 character, s32 width, void *pixels, u16 sizeX, u16 sizeY, s16 x, s16 y, u16 colorOffset, BOOL transparent, BOOL centered);
s16 FontFile__DrawCharacterOnCanvas(FontFile *work, u16 character, s32 width, TileCanvas *canvas, s16 x, s16 y, u16 colorOffset, BOOL transparent, BOOL centered);
void FontFile__Print(FontFile *work, s32 charWidth, s32 lineHeight, void *pixels, u16 sizeX, u16 sizeY, s16 x, s16 y, u16 colorOffset, BOOL transparent, FontFileAlign align,
                     FontTextBounds *bounds, const char *format, ...);
void FontFile__PrintOnCanvas(FontFile *work, s32 charWidth, s32 lineHeight, TileCanvas *canvas, s16 x, s16 y, u16 colorOffset, BOOL transparent, FontFileAlign align,
                             FontTextBounds *bounds, const char *format, ...);
void FontFile__PrintUnicodeOnCanvas(FontFile *work, s32 charWidth, s32 lineHeight, TileCanvas *canvas, s16 x, s16 y, u16 colorOffset, BOOL transparent, FontFileAlign align,
                                    FontTextBounds *bounds, const u16 *format, ...);
void FontFile__DrawTextV(FontFile *work, s32 charWidth, s32 lineHeight, void *pixels, u16 sizeX, u16 sizeY, s16 x, s16 y, u16 colorOffset, BOOL transparent, FontFileAlign align,
                         FontTextBounds *bounds, const u16 *format, va_list args);
void FontFile__DrawTextOnCanvasV(FontFile *work, s32 charWidth, s32 lineHeight, TileCanvas *canvas, s16 x, s16 y, u16 colorOffset, BOOL transparent, FontFileAlign align,
                                 FontTextBounds *bounds, const u16 *format, va_list args);
u32 FontFile__GetTextHeight(FontFile *work, s32 lineHeight, const u16 *text);
u32 FontFile__GetTextWidth(FontFile *work, s32 charWidth, const u16 *text);
u32 FontFile__GetLineWidth(FontFile *work, s32 charWidth, const u16 *text);

#ifdef __cplusplus
}
#endif

#endif // RUSH_FONTFILE_H
