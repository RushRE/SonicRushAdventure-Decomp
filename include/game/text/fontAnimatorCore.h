#ifndef RUSH_FONTANIMATORCORE_H
#define RUSH_FONTANIMATORCORE_H

#include <game/text/fontWindow.h>

#ifdef __cplusplus
extern "C"
{
#endif

// --------------------
// STRUCTS
// --------------------

// What everything that writes with a font has in common: the font
typedef struct FontAnimatorCore_
{
    u32 type;
    FontWindow *font;
} FontAnimatorCore;

// --------------------
// FUNCTIONS
// --------------------

BOOL FontAnimatorCore__OnFontLoaded(FontWindow *font);
BOOL FontAnimatorCore__OnFontReleased(FontWindow *font);
void FontAnimatorCore__Init(FontAnimatorCore *work);
void FontAnimatorCore__LoadFont(FontAnimatorCore *work, FontWindow *font);
void FontAnimatorCore__Release(FontAnimatorCore *work);

#ifdef __cplusplus
}
#endif

#endif // RUSH_FONTANIMATORCORE_H
