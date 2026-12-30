
#ifndef RUSH_FONTWINDOWMWCONTROL_H
#define RUSH_FONTWINDOWMWCONTROL_H

#include <game/text/fontAnimatorCore.h>
#include <game/graphics/paletteAnimation.h>

#ifdef __cplusplus
extern "C"
{
#endif

// --------------------
// ENUMS
// --------------------

enum FontWindowMWFrames_
{
    FONTWINDOWMW_FRAME,
    FONTWINDOWMW_FILL,
    FONTWINDOWMW_FILL_MISSION,
    FONTWINDOWMW_FILL_VIEWER,
};
typedef u32 FontWindowMWFrames;

enum FontWindowMWFlags_
{
    FONTWINDOWMW_FLAG_NONE             = 0,
    FONTWINDOWMW_FLAG_NO_PALETTE       = 1 << 0,
    FONTWINDOWMW_FLAG_NO_PIXELS        = 1 << 1,
    FONTWINDOWMW_FLAG_LOAD_PALETTE_NOW = 1 << 2, // copy it at once, not through the queue of the next v-blank
    FONTWINDOWMW_FLAG_LOAD_PIXELS_NOW  = 1 << 3,
};
typedef u32 FontWindowMWFlags;

enum FontWindowMWPaletteAnim_
{
    FONTWINDOWMW_PALETTEANIM_0,
    FONTWINDOWMW_PALETTEANIM_1,

    FONTWINDOWMW_PALETTEANIM_NONE = 3,
};

// --------------------
// STRUCTS
// --------------------

// A box of sprites with an animated palette: a frame around something, or a bar filled behind a selected line
typedef struct FontWindowMWControl_
{
    FontAnimatorCore base;
    FontWindowMWFlags flags;
    u32 paletteAnimID;
    BOOL useEngineB;
    Vec2Fx16 pos; // in pixels, as the size
    u16 sizeX;
    u16 sizeY;
    u8 oamPriority;
    u8 oamOrder;
    u8 paletteRow;
    void *vramPixels;
    u16 name;      // the sprites' number of the first tile
    u16 pieceSize; // and what it grows by from one piece to the next
    BOOL loadedPixels;
    u16 tileCount;
    u16 frame;
    void *pixels;
    PaletteAnimator paletteAnim;
} FontWindowMWControl;

// --------------------
// FUNCTIONS
// --------------------

void FontWindowMWControl__Init(FontWindowMWControl *work);
void FontWindowMWControl__Load(FontWindowMWControl *work, FontWindow *window, s32 flags, FontWindowMWFrames frame, s16 sizeX, s16 sizeY, BOOL useEngineB, u8 oamPriority,
                               u8 oamOrder, u8 paletteRow);
void FontWindowMWControl__Release(FontWindowMWControl *work);
void FontWindowMWControl__SetPaletteAnim(FontWindowMWControl *work, u16 anim);
void FontWindowMWControl__ValidatePaletteAnim(FontWindowMWControl *work);
void FontWindowMWControl__SetPosition(FontWindowMWControl *work, s16 x, s16 y);
void FontWindowMWControl__SetSize(FontWindowMWControl *work, u16 x, u16 y);
void FontWindowMWControl__GetSize(FontWindowMWControl *work, u16 *x, u16 *y);
void FontWindowMWControl__Draw(FontWindowMWControl *work);
void FontWindowMWControl__DrawSprites(FontWindowMWControl *work);
void FontWindowMWControl__ApplyPaletteAnimFlags(FontWindowMWControl *work);
void FontWindowMWControl__InitFramePixels(u8 *pixels, void *background);
void FontWindowMWControl__InitFillPixels(u8 *pixels, void *background);
void FontWindowMWControl__InitFlatFillPixels(u8 *pixels, void *background);
void FontWindowMWControl__LoadPixels(FontWindowMWControl *work);
void FontWindowMWControl__DrawFrame(FontWindowMWControl *work);
void FontWindowMWControl__DrawFrameCorner(FontWindowMWControl *work, s16 x, s16 y, BOOL flipX, BOOL flipY);
void FontWindowMWControl__DrawFrameRow(FontWindowMWControl *work, s16 x, s16 y, u16 length, BOOL flipY);
void FontWindowMWControl__DrawFrameColumn(FontWindowMWControl *work, s16 x, s16 y, u16 length, BOOL flipX);
void FontWindowMWControl__DrawFill(FontWindowMWControl *work);
void FontWindowMWControl__DrawFillCorner(FontWindowMWControl *work, s16 x, s16 y, BOOL flipX, BOOL flipY);
void FontWindowMWControl__DrawFillSide(FontWindowMWControl *work, s16 x, s16 y, BOOL flipX);
void FontWindowMWControl__DrawFillEnd(FontWindowMWControl *work, s16 x, s16 y, BOOL flipY);
void FontWindowMWControl__DrawFillMiddle(FontWindowMWControl *work, s16 x, s16 y, u16 sizeX, u16 sizeY);
void FontWindowMWControl__DrawFillPiece(FontWindowMWControl *work, s16 x, s16 y, u16 sizeX, u16 sizeY);

#ifdef __cplusplus
}
#endif

#endif // RUSH_FONTWINDOWMWCONTROL_H
