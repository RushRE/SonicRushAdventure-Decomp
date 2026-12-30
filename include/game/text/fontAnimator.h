#ifndef RUSH_FONTANIMATOR_H
#define RUSH_FONTANIMATOR_H

#include <game/text/fontAnimatorCore.h>
#include <game/text/messageController.h>
#include <game/graphics/tileHelpers.h>
#include <game/graphics/vramSystem.h>

#ifdef __cplusplus
extern "C"
{
#endif

// --------------------
// CONSTANTS
// --------------------

#define FONTANIMATOR_PALETTE_COUNT 9

// --------------------
// ENUMS
// --------------------

// What a text, or a copy of it, is shown on
enum FontTargetType_
{
    FONTTARGET_BACKGROUND,
    FONTTARGET_SPRITE,

    FONTTARGET_NONE = 3,
};
typedef u32 FontTargetType;

enum FontAnimatorFlags_
{
    FONTANIMATOR_FLAG_NONE = 0,

    FONTANIMATOR_FLAG_DISABLE_PALETTE  = 1 << 0,
    FONTANIMATOR_FLAG_DISABLE_PIXELS   = 1 << 1,
    FONTANIMATOR_FLAG_DISABLE_MAPPINGS = 1 << 2,
    FONTANIMATOR_FLAG_LOAD_PALETTE     = 1 << 3, // copied to VRAM at once, not at the next blank
    FONTANIMATOR_FLAG_LOAD_PIXELS      = 1 << 4, // the same, for the pixels
    FONTANIMATOR_FLAG_LOAD_MAPPINGS    = 1 << 5, // the same, for the mappings
    FONTANIMATOR_FLAG_DISABLE_DRAW     = 1 << 6, // what changes is kept for when it is shown again
};
typedef u32 FontAnimatorFlags;

// --------------------
// TYPES
// --------------------

typedef struct FontAnimator_ FontAnimator;

typedef void (*FontCallback)(u32 type, struct FontAnimator_ *animator, void *context);

// --------------------
// STRUCTS
// --------------------

// The part of the hardware that shows a text
typedef union FontTarget_
{
    struct
    {
        BOOL useEngineB;
        u8 backgroundID;
        u8 paletteRow;
        u8 *vramPixels;
        u16 *mappings;
    } background;

    struct
    {
        BOOL useEngineB;
        s16 x;
        s16 y;
        u8 oamPriority;
        u8 oamOrder;
        u8 paletteRow;
        VRAMPixelKey vramPixels;
    } sprite;
} FontTarget;

// Shows the text of a FontAnimator in another place too
typedef struct FontSpriteCopy_
{
    FontAnimatorFlags flags;
    u16 startX;
    u16 startY;
    FontRect changedRect;
    FontTargetType targetType;
    FontTarget target;
    struct FontSpriteCopy_ *next;
    struct FontAnimator_ *parent;
} FontSpriteCopy;

// A text of a message file on a background or on sprites, written a number of characters at a time.
// Its pixels are in cells of 4 by 2 tiles, the size of a 32x16 sprite.
struct FontAnimator_
{
    FontAnimatorCore base;
    FontAnimatorFlags flags;
    u16 startX; // in tiles
    u16 startY;
    u16 sizeX;
    u16 sizeY;
    u16 alignedSizeX; // sizeX but aligned to 4-tile intervals
    u16 alignedSizeY; // sizeY but aligned to 2-tile intervals
    u16 cellShiftX;   // tiles across a cell, as a shift
    u16 cellShiftY;
    u32 paletteID; // palette of the text that doesn't ask for another
    MessageController msgControl;
    void *pixels;
    u32 field_98; // always 0
    FontRect changedRect; // what isn't in VRAM yet
    FontTargetType targetType;
    FontTarget target;
    FontCallback callback;
    void *callbackContext;
    FontSpriteCopy *copyList;
};

// --------------------
// VARIABLES
// --------------------

extern const GXRgb FontAnimator__Palettes[FONTANIMATOR_PALETTE_COUNT][4];

// --------------------
// FUNCTIONS
// --------------------

void FontAnimator__Init(FontAnimator *work);
u16 FontAnimator__LoadFont1(FontAnimator *work, struct FontWindow_ *window, u32 flags, u16 startX, u16 startY, u16 sizeX, u16 sizeY, BOOL useEngineB, u8 backgroundID,
                            u8 paletteRow, u32 startTile);
void FontAnimator__LoadFont2(FontAnimator *work, struct FontWindow_ *window, u32 flags, u16 startX, u16 startY, u16 sizeX, u16 sizeY, BOOL useEngineB, u8 oamPriority,
                             u8 oamOrder, u8 paletteRow);
void FontAnimator__Release(FontAnimator *work);
void FontAnimator__EnableFlags(FontAnimator *work, u32 flags);
void FontAnimator__DisableFlags(FontAnimator *work, u32 flags);
void FontAnimator__LoadMPCFile(FontAnimator *work, void *file);
void FontAnimator__SetPaletteID(FontAnimator *work, u32 paletteID);
void FontAnimator__InitStartPos(FontAnimator *work, s32 alignment, s16 startX);
void FontAnimator__AdvanceLine(FontAnimator *work, s16 startY);
void FontAnimator__AdvanceXPos(FontAnimator *work, s16 advance);
void FontAnimator__GetMsgPosition(FontAnimator *work, s16 *x, s16 *y);
void FontAnimator__SetCallback(FontAnimator *work, FontCallback callback, void *context);
void FontAnimator__SetMsgSequence(FontAnimator *work, u16 id);
u32 FontAnimator__GetCurrentSequence(FontAnimator *work);
u32 FontAnimator__GetSequenceDialogCount(FontAnimator *work);
u32 FontAnimator__GetDialogLineCount(FontAnimator *work, u16 id);
void FontAnimator__SetDialog(FontAnimator *work, u16 dialogID);
u32 FontAnimator__GetDialogID(FontAnimator *work);
void FontAnimator__LoadCharacters(FontAnimator *work, u16 count);
BOOL FontAnimator__IsEndOfLine(FontAnimator *work);
BOOL FontAnimator__AdvanceDialog(FontAnimator *work);
BOOL FontAnimator__IsLastDialog(FontAnimator *work);
void FontAnimator__ClearPixels(FontAnimator *work);
void FontAnimator__Draw(FontAnimator *work);
void FontAnimator__LoadMappingsFunc(FontAnimator *work);
void FontAnimator__LoadPaletteFunc(FontAnimator *work);
void FontAnimator__LoadPaletteFunc2(FontAnimator *work);
void FontAnimator__SetSpriteStartPos(FontAnimator *work, s16 x, s16 y);

void FontSpriteCopy__Init(FontSpriteCopy *work);
void FontSpriteCopy__Setup(FontSpriteCopy *work, FontAnimator *parent, u32 flags, u16 startX, u16 startY, BOOL useEngineB, u8 oamPriority, u8 oamOrder, u8 paletteRow);
void FontSpriteCopy__Release(FontSpriteCopy *work, FontAnimator *parent);
void FontSpriteCopy__EnableFlags(FontSpriteCopy *work, u32 mask);
void FontSpriteCopy__DisableFlags(FontSpriteCopy *work, u32 mask);
void FontSpriteCopy__LoadPalette(FontSpriteCopy *work);
void FontSpriteCopy__SetPosition(FontSpriteCopy *work, s16 x, s16 y);

void FontAnimator__DrawBackground(FontAnimator *work, FontTarget *target, FontAnimatorFlags flags, FontRect *rect, void *pixels);
void FontAnimator__DrawSprites(FontAnimator *work, FontTarget *target, FontAnimatorFlags flags, FontRect *rect, void *pixels, u16 startX, u16 startY);
void FontAnimator__LoadMappings(FontAnimator *work, FontTarget *target, FontAnimatorFlags flags, u16 startX, u16 startY);
void FontAnimator__LoadBackgroundPalette(FontAnimator *work, FontTarget *target, FontAnimatorFlags flags);
void FontAnimator__LoadSpritePalette(FontAnimator *work, FontTarget *target, FontAnimatorFlags flags);
void FontAnimator__OnMessageCommand(int command, MessageController *msgControl, void *context);
void FontAnimator__SetTextPalette(FontAnimator *work, u32 paletteID);
void FontAnimator__AddCopy(FontAnimator *work, FontSpriteCopy *copy);
void FontAnimator__RemoveCopy(FontAnimator *work, FontSpriteCopy *copy);

#ifdef __cplusplus
}
#endif

#endif // RUSH_FONTANIMATOR_H
