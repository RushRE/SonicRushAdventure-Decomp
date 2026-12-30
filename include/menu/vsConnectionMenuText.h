#ifndef RUSH_VSCONNECTIONMENUTEXT_H
#define RUSH_VSCONNECTIONMENUTEXT_H

#include <game/graphics/tileCanvas.h>
#include <game/text/fontFile.h>

#ifdef __cplusplus
extern "C"
{
#endif

// The canvas of text of the versus connection screen (src/menu/vsConnectionMenu.c), where the rooms found are
// listed.

// --------------------
// STRUCTS
// --------------------

typedef struct VSConnectionMenuText_
{
    FontFile *font;
    TileCanvas canvas;
    void *pixels;
} VSConnectionMenuText;

// --------------------
// FUNCTIONS
// --------------------

void VSConnectionMenuText__Init(VSConnectionMenuText *work);
void VSConnectionMenuText__Release(VSConnectionMenuText *work);
void VSConnectionMenuText__Setup(VSConnectionMenuText *work, s32 unused, BOOL useEngineB, u16 bgID, u16 paletteRow, u16 vramPos, u16 left, u16 top, u16 right,
                                 u16 bottom, FontFile *font);
void VSConnectionMenuText__Print(VSConnectionMenuText *work, s32 charWidth, s16 x, s16 y, u16 colorOffset, BOOL transparent, FontFileAlign align,
                                 const char16 *format, ...);
void VSConnectionMenuText__SetVisible(VSConnectionMenuText *work, BOOL visible);

#ifdef __cplusplus
}
#endif

#endif // !RUSH_VSCONNECTIONMENUTEXT_H
