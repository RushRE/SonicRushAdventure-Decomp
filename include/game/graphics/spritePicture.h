#ifndef RUSH_SPRITEPICTURE_H
#define RUSH_SPRITEPICTURE_H

#include <game/graphics/pixelsQueue.h>
#include <game/graphics/paletteQueue.h>

#ifdef __cplusplus
extern "C"
{
#endif

// --------------------
// ENUMS
// --------------------

// the flags of a sprite and of a picture
enum SpritePictureFlags_
{
    SPRITEPICTURE_FLAG_NONE             = 0,
    SPRITEPICTURE_FLAG_NO_PIXELS        = 1 << 0,
    SPRITEPICTURE_FLAG_NO_PALETTE       = 1 << 1,
    SPRITEPICTURE_FLAG_LOAD_PIXELS_NOW  = 1 << 2, // load them at once, not through the queue of the next v-blank
    SPRITEPICTURE_FLAG_LOAD_PALETTE_NOW = 1 << 3,
    SPRITEPICTURE_FLAG_COPY_PIXELS      = 1 << 4, // copy them with the CPU; the two flags above go first
    SPRITEPICTURE_FLAG_COPY_PALETTE     = 1 << 5,
    SPRITEPICTURE_FLAG_OWN_PIXELS       = 1 << 6, // its memory is freed on release
    SPRITEPICTURE_FLAG_OWN_VRAM         = 1 << 7,
    SPRITEPICTURE_FLAG_OWN_PALETTE      = 1 << 8,
    SPRITEPICTURE_FLAG_DOUBLE_SIZE      = 1 << 9, // twice the area to turn and scale in
    SPRITEPICTURE_FLAG_MOSAIC           = 1 << 10,
};
typedef u16 SpritePictureFlags;

enum SpritePictureState_
{
    SPRITEPICTURE_STATE_PIXELS_LOADED  = 1 << 0,
    SPRITEPICTURE_STATE_PALETTE_LOADED = 1 << 1,
    SPRITEPICTURE_STATE_256_COLORS     = 1 << 2,
};
typedef u16 SpritePictureState;

// --------------------
// STRUCTS
// --------------------

// one sprite, drawn from its own tiles
typedef struct PictureSprite_
{
    SpritePictureFlags flags;
    SpritePictureState state;
    s16 x;
    s16 y;
    s16 originX; // the point of it that goes in (x, y), and that it turns and scales around
    s16 originY;
    fx16 scaleX;
    fx16 scaleY;
    u16 angle;
    BOOL useEngineB;
    u16 width; // in tiles
    u16 height;
    void *pixels;
    PixelMode pixelMode;
    void *vramPixels;
    void *palette;
    PaletteMode paletteMode;
    size_t vramPalette; // an address, or a place in the extended palettes
    u16 paletteRow;
    u16 firstColor;
    u16 colorCount;
    u8 oamPriority;
    u8 oamOrder;
    u32 oamMode;
} PictureSprite;

// a picture of any size, cut in sprites of 4 by 4 tiles
typedef struct SpritePicture_
{
    SpritePictureFlags flags;
    SpritePictureState state;
    s16 x;
    s16 y;
    s16 originX;
    s16 originY;
    fx16 scaleX;
    fx16 scaleY;
    u16 angle;
    BOOL useEngineB;
    void *pixels;
    size_t pixelsSize;
    PixelMode pixelMode;
    void *vramPixels;
    void *palette;
    PaletteMode paletteMode;
    size_t vramPalette;
    u16 paletteRow;
    u16 firstColor;
    u16 colorCount;
    u8 oamPriority;
    u8 oamOrder;
    u32 oamMode;
    u16 spriteCount;
    u16 columnCount;
    PictureSprite *sprites;
} SpritePicture;

// --------------------
// FUNCTIONS
// --------------------

// PictureSprite
void PictureSprite__Init(PictureSprite *work);
void PictureSprite__Setup(PictureSprite *work, SpritePictureFlags flags, BOOL useEngineB, BOOL use256Colors, void *pixels, u16 width, u16 height, void *vramPixels, void *palette,
                          u16 colorCount, size_t vramPalette);
void PictureSprite__Release(PictureSprite *work);
void PictureSprite__LoadGraphics(PictureSprite *work);
void PictureSprite__Draw(PictureSprite *work);

// SpritePicture
void SpritePicture__Init(SpritePicture *work);
void SpritePicture__Setup(SpritePicture *work, BOOL useEngineB, BOOL use256Colors, void *pixels, u16 width, u16 height, void *paletteColors, u16 colorCount);
void SpritePicture__Release(SpritePicture *work);
void SpritePicture__SetChanged(SpritePicture *work, BOOL pixels, BOOL palette);
void SpritePicture__LoadGraphics(SpritePicture *work);
void SpritePicture__Draw(SpritePicture *work);

// PictureSprite, its parts
void PictureSprite__AddOAM(BOOL useEngineB, u16 x, u16 y, u16 sizeX, u16 sizeY, BOOL use256Colors, u16 name, u16 paletteRow, u16 oamPriority, u16 oamOrder, BOOL flipX, BOOL flipY, BOOL mosaic,
                           u32 oamMode, BOOL affine, u16 affineID, BOOL doubleSize);
void PictureSprite__DrawPlain(PictureSprite *work);
void PictureSprite__DrawAffine(PictureSprite *work, u16 affineID);
u16 PictureSprite__GetNameCount(BOOL useEngineB, u16 tileCount);
u16 PictureSprite__AddAffine(BOOL useEngineB, fx32 scaleX, fx32 scaleY, u16 angle);

#ifdef __cplusplus
}
#endif

#endif // RUSH_SPRITEPICTURE_H
