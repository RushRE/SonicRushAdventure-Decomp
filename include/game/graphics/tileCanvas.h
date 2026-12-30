#ifndef RUSH_TILECANVAS_H
#define RUSH_TILECANVAS_H

#include <game/system/task.h>

#ifdef __cplusplus
extern "C"
{
#endif

// --------------------
// ENUMS
// --------------------

enum TileCanvasFlags_
{
    TILECANVAS_FLAG_NONE = 0,

    TILECANVAS_FLAG_UPLOAD_NOW = 1 << 0, // the pixels go to VRAM at once, not on the next v-blank
};
typedef u32 TileCanvasFlags;

enum TileCanvasColorMode_
{
    TILECANVAS_COLORS_16,
    TILECANVAS_COLORS_256,
};
typedef u32 TileCanvasColorMode;

// --------------------
// STRUCTS
// --------------------

// A rectangle of a background with tiles of its own, to draw on it pixel by pixel.
// It is drawn in 'pixelBuffer', in memory, and then the tiles that changed are uploaded. All the sizes are in tiles
typedef struct TileCanvas_
{
    TileCanvasFlags flags;
    BOOL useEngineB;
    u16 startX;
    u16 startY;
    u16 sizeX;
    u16 sizeY;
    u16 bgID;
    u8 clearColor;
    u8 isStored; // whether the data cache was written to memory since the last change
    u16 dirtyLeft;
    u16 dirtyTop;
    u16 dirtyRight; // included, as 'dirtyBottom' is
    u16 dirtyBottom;
    TileCanvasColorMode colorMode;
    u32 vramPixels; // where the tiles go, from the start of the engine's background VRAM. The other two too
    u32 vramMappings;
    u32 vramCharacters;
    void *pixelBuffer;
} TileCanvas;

// --------------------
// FUNCTIONS
// --------------------

void TileCanvas__Init(TileCanvas *work, BOOL useEngineB, u16 bgID, TileCanvasFlags flags, u16 startX, u16 startY, u16 sizeX, u16 sizeY, void *pixelBuffer,
                      TileCanvasColorMode colorMode, u32 vramPos);
void TileCanvas__Release(TileCanvas *work);
void TileCanvas__WriteMappings(TileCanvas *work, s32 paletteRow);
u16 TileCanvas__GetSizeX(TileCanvas *work);
u16 TileCanvas__GetSizeY(TileCanvas *work);
void *TileCanvas__GetPixels(TileCanvas *work);
void TileCanvas__Clear(TileCanvas *work);
void TileCanvas__ClearRect(TileCanvas *work, u16 left, u16 top, u16 right, u16 bottom);
void TileCanvas__MarkDirty(TileCanvas *work, u16 left, u16 top, u16 right, u16 bottom);
void TileCanvas__StoreDirty(TileCanvas *work);
void TileCanvas__StoreAll(TileCanvas *work);
void TileCanvas__UploadDirty(TileCanvas *work);
void TileCanvas__UploadAll(TileCanvas *work);
u32 TileCanvas__GetClearPixels(TileCanvas *work);

#ifdef __cplusplus
}
#endif

#endif // RUSH_TILECANVAS_H
