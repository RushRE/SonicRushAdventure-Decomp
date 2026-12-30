#ifndef RUSH_FONTWINDOW_H
#define RUSH_FONTWINDOW_H

#include <game/text/fontFile.h>
#include <game/text/fontDMAControl.h>

#ifdef __cplusplus
extern "C"
{
#endif

// --------------------
// ENUMS
// --------------------

enum FontWindowArchive_
{
    FONTWINDOW_ARCHIVE_WIN_SIMPLE, // the simple windows
    FONTWINDOW_ARCHIVE_MW_FRAME,   // the windows with a frame, a background and an animated palette for each

    FONTWINDOW_ARCHIVE_COUNT,
};

// --------------------
// STRUCTS
// --------------------

// A font and what the windows its text goes in are made of
typedef struct FontWindow_
{
    FontFile font;
    void *fontFileData;
    const char *filePath;
    u16 dmaID;
    FontDMAControl dmaControl;
    void *archives[FONTWINDOW_ARCHIVE_COUNT];
} FontWindow;

// --------------------
// FUNCTIONS
// --------------------

void FontWindow__Init(FontWindow *work);
void FontWindow__LoadFromMemory(FontWindow *work, void *fontData, BOOL loadWinSimple);
void FontWindow__LoadFromFile(FontWindow *work, const char *path, u32 mode, BOOL loadWinSimple);
void FontWindow__Load_mw_frame(FontWindow *work);
void FontWindow__Release(FontWindow *work);
void FontWindow__SetFontFile(FontWindow *work, const char *path, u32 mode);
void FontWindow__Clear(FontWindow *work);
void FontWindow__LoadWinSimple(FontWindow *work);
void FontWindow__SetDMA(FontWindow *work, u16 id);
void FontWindow__PrepareSwapBuffer(FontWindow *work);
void *FontWindow__GetFont(FontWindow *work);
FontDMAControl *FontWindow__GetDMAControl(FontWindow *work);
void *FontWindow__GetFileFromArchive(FontWindow *work, u32 archiveID, u32 fileID);
void *FontWindow__GetMWBackground(FontWindow *work, u32 id);
void *FontWindow__GetMWPaletteAnimation(FontWindow *work, u32 id);

#ifdef __cplusplus
}
#endif

#endif // RUSH_FONTWINDOW_H
