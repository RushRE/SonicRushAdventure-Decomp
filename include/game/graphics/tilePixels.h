#ifndef RUSH_TILEPIXELS_H
#define RUSH_TILEPIXELS_H

#include <global.h>

#ifdef __cplusplus
extern "C"
{
#endif

// Copies and clears any rectangle, in pixels, of an image made of 8x8 tiles. The width of an image is given in tiles.

// --------------------
// FUNCTIONS
// --------------------

// 16 colors
void TilePixels__ClearBackground(BOOL useEngineB, u8 backgroundID);
void TilePixels__Copy(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 width, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY, s16 colorOffset);
void TilePixels__CopyTransparent(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 width, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY, s16 colorOffset);

// 256 colors
void TilePixels__Copy256(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 width, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY, u16 colorOffset);
void TilePixels__CopyTransparent256(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 width, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY, u16 colorOffset);

// 16 colors
void TilePixels__Clear(void *pixels, s32 tileWidth, u16 x, u16 y, u16 width, u16 height);
void TilePixels__FlipTile(const void *src, void *dst, BOOL flipX, BOOL flipY);

// The parts of TilePixels__Copy, 16 colors
void TilePixels__CopyArea(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 width, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY, u16 colorOffset);
void TilePixels__CopyTiles(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 width, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY);
void TilePixels__CopyTileColumns(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 width, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY);
void TilePixels__CopyEvenColumns(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 width, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY);
void TilePixels__CopyEachPixel(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 width, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY);
void TilePixels__CopyColumns8(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY);
void TilePixels__CopyColumns6(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY);
void TilePixels__CopyColumns4(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY);
void TilePixels__CopyColumns2(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY);
void TilePixels__CopyColumns1(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY);

// The parts of TilePixels__Copy256
void TilePixels__CopyArea256(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 width, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY, u16 colorOffset);
void TilePixels__CopyTiles256(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 width, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY);
void TilePixels__CopyTileColumns256(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 width, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY);
void TilePixels__CopyAnyColumns256(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 width, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY);
void TilePixels__CopyColumns8Of256(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY);
void TilePixels__CopyFewColumns256(const void *src, s32 srcTileWidth, u16 srcX, u16 srcY, u16 width, u16 height, void *dst, u16 dstTileWidth, u16 dstX, u16 dstY);

// The parts of TilePixels__Clear, 16 colors
void TilePixels__ClearEdges(void *pixels, s32 tileWidth, u16 x, u16 y, u16 width, u16 height);
void TilePixels__ClearInTileColumn(void *pixels, s32 tileWidth, u16 x, u16 y, u16 width, u16 height);
void TilePixels__ClearInTileRow(void *pixels, s32 tileWidth, u16 x, u16 y, u16 width, u16 height);
void TilePixels__ClearInTile(void *pixels, s32 tileWidth, u16 x, u16 y, u16 width, u16 height);

// Unused: the same for 256 colors
void TilePixels__ClearEdges256(void *pixels, s32 tileWidth, u16 x, u16 y, u16 width, u16 height);
void TilePixels__ClearInTileColumn256(void *pixels, s32 tileWidth, u16 x, u16 y, u16 width, u16 height);
void TilePixels__ClearInTileRow256(void *pixels, s32 tileWidth, u16 x, u16 y, u16 width, u16 height);
void TilePixels__ClearInTile256(void *pixels, s32 tileWidth, u16 x, u16 y, u16 width, u16 height);

#ifdef __cplusplus
}
#endif

#endif // RUSH_TILEPIXELS_H
