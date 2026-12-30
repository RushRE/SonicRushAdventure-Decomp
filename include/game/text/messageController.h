#ifndef RUSH_MESSAGECONTROLLER_H
#define RUSH_MESSAGECONTROLLER_H

#include <game/text/fontFile.h>
#include <game/text/fontRect.h>
#include <game/text/mpc.h>
#include <game/math/mtMath.h>

#ifdef __cplusplus
extern "C"
{
#endif

// --------------------
// CONSTANTS
// --------------------

#define MESSAGECONTROLLER_NONE 0xFFFF // no sequence, dialog, line or character chosen

// --------------------
// TYPES
// --------------------

struct MessageController_;

// 'command' is the character of the text that asked for the call, counted from the font's last one
typedef void (*MessageCommandCallback)(int command, struct MessageController_ *work, void *context);
typedef void (*MessageClearCallback)(void *context);

// --------------------
// ENUMS
// --------------------

enum MessageAlignment_
{
    MESSAGE_ALIGN_LEFT,
    MESSAGE_ALIGN_CENTER,
    MESSAGE_ALIGN_RIGHT,
};
typedef u32 MessageAlignment;

// --------------------
// STRUCTS
// --------------------

// Writes the texts of a message file into pixels in memory, a number of characters at a time.
// The pixels are of 4 bits, in blocks of (1 << blockShiftX) by (1 << blockShiftY) tiles, one block after the other.
typedef struct MessageController_
{
    u32 field_0;
    Vec2Fx16 lineStart; // where the current line starts
    Vec2Fx16 position;  // where the next character goes
    u16 sequenceID;
    u16 dialogID;
    u16 mpcLineID;
    u16 mpcTextOffset; // next character of the line
    u16 dialogLength;  // characters of the dialog
    u16 lineLength;    // characters of the line
    FontRect changedRect; // what the finished lines have changed
    FontRect lineRect;    // what the current line has changed
    MessageAlignment alignment;
    s16 startX;
    s16 startY;
    u16 fontPixelHeight;
    u16 colorOffset; // added to the font's colors
    void *pixels;
    u32 pixelSize;
    u16 width; // in tiles
    u16 height;
    BOOL transparent; // the font's color 0 isn't written
    u16 blockShiftX;
    u16 blockShiftY;
    u32 blockSize;        // in bytes
    u16 blockWidth;       // in pixels
    u16 blockHeight;      // in pixels
    u16 blockMaskX;       // the part of a position that says the block
    u16 blockMaskY;       // the part of a position that says the block
    u16 blocksPerRow;     // blocks across the pixels
    u16 blockTileWidth;   // tiles across a block
    MessageClearCallback clearPixelCallback;
    BOOL clearedPixels; // nothing has been written since the last time they were cleared
    void *clearPixelContext;
    void *mpcFile;
    FontFile *fontFile;
    void *callbackContext;
    MessageCommandCallback callback;
} MessageController;

// --------------------
// FUNCTIONS
// --------------------

void MessageController__Init(MessageController *work);
void MessageController__SetFont(MessageController *work, void *file);
void MessageController__LoadMPCFile(MessageController *work, void *file);
void MessageController__Setup(MessageController *work, void *pixels, s32 width, s32 height, u16 blockShiftX, u16 blockShiftY, BOOL transparent);
void MessageController__AdvanceLine(MessageController *work, s16 startY);
void MessageController__SetColorOffset(MessageController *work, u16 colorOffset);
void MessageController__InitStartPos(MessageController *work, MessageAlignment alignment, s16 startX);
void MessageController__SetClearPixelCallback(MessageController *work, MessageClearCallback callback, void *context);
void MessageController__SetCallback(MessageController *work, MessageCommandCallback callback, void *context);
void MessageController__InitFunc(MessageController *work);
u32 MessageController__GetSequenceCount(MessageController *work);
void MessageController__SetSequence(MessageController *work, u16 id);
u16 MessageController__GetCurrentSequence(MessageController *work);
u16 MessageController__GetSequenceDialogCount(MessageController *work);
void MessageController__SetDialog(MessageController *work, u16 id);
u16 MessageController__GetDialogID(MessageController *work);
u16 MessageController__GetDialogLineCount(MessageController *work);
void MessageController__SetLineID(MessageController *work, u16 id);
s32 MessageController__GetLineWidth(MessageController *work);
void MessageController__SetPosition(MessageController *work, s16 x, s16 y);
void MessageController__SetPosX(MessageController *work, s16 x);
void MessageController__GetPosition(MessageController *work, s16 *x, s16 *y);
void MessageController__LoadCharacters(MessageController *work, s32 count);
void MessageController__LoadLineCharacters(MessageController *work, s32 count);
BOOL MessageController__IsLastDialog(MessageController *work);
BOOL MessageController__IsEndOfLine(MessageController *work);
void MessageController__AdvanceDialog(MessageController *work);
void MessageController__AdvanceLineID(MessageController *work);
void MessageController__ClearPixels(MessageController *work);
BOOL MessageController__HasChangedRect(MessageController *work);
BOOL MessageController__HasLineRect(MessageController *work);
void MessageController__TakeRects(MessageController *work, FontRect *changedRect, FontRect *lineRect);
s32 MessageController__GetLineWidthEx(void *mpcFile, u16 sequenceID, u16 dialogID, u16 lineID, void *fontFile);
s16 MessageController__GetStartPos(s32 areaWidth, s32 lineWidth, MessageAlignment alignment, s16 startX);
void MessageController__ClearRects(MessageController *work);
void MessageController__SetAllChanged(MessageController *work);
void MessageController__CommitLineRect(MessageController *work);
void MessageController__ExtendLineRect(MessageController *work, s16 left, s16 right, s16 top, s16 height);
void MessageController__TrimLineRect(MessageController *work);
void MessageController__RunCallback(MessageController *work, s32 command);
void MessageController__Draw(MessageController *work, void *charPixels, s16 x, s16 y, u16 width, u16 height);

#ifdef __cplusplus
}
#endif

#endif // RUSH_MESSAGECONTROLLER_H
