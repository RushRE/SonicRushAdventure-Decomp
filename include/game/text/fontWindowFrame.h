#ifndef RUSH_FONTWINDOWFRAME_H
#define RUSH_FONTWINDOWFRAME_H

#include <global.h>

#ifdef __cplusplus
extern "C"
{
#endif

// --------------------
// ENUMS
// --------------------

// what a window is drawn on
enum FontWindowFrameType_
{
    FONTWINDOWFRAME_TYPE_BACKGROUND,
    FONTWINDOWFRAME_TYPE_SPRITES,

    FONTWINDOWFRAME_TYPE_COUNT,
    FONTWINDOWFRAME_TYPE_NONE,
};
typedef u32 FontWindowFrameType;

enum FontWindowFrameFlags_
{
    FONTWINDOWFRAME_FLAG_NONE              = 0,
    FONTWINDOWFRAME_FLAG_NO_PALETTE        = 1 << 0,
    FONTWINDOWFRAME_FLAG_NO_PIXELS         = 1 << 1,
    FONTWINDOWFRAME_FLAG_NO_MAPPINGS       = 1 << 2,
    FONTWINDOWFRAME_FLAG_LOAD_PALETTE_NOW  = 1 << 3, // copy it at once, not through the queue of the next v-blank
    FONTWINDOWFRAME_FLAG_LOAD_PIXELS_NOW   = 1 << 4,
    FONTWINDOWFRAME_FLAG_LOAD_MAPPINGS_NOW = 1 << 5,
};
typedef u32 FontWindowFrameFlags;

// what is already in the video memory
enum FontWindowFrameLoaded_
{
    FONTWINDOWFRAME_LOADED_NONE     = 0,
    FONTWINDOWFRAME_LOADED_PALETTE  = 1 << 0,
    FONTWINDOWFRAME_LOADED_PIXELS   = 1 << 1,
    FONTWINDOWFRAME_LOADED_MAPPINGS = 1 << 2,
};
typedef u16 FontWindowFrameLoaded;

// --------------------
// STRUCTS
// --------------------

// A window made from a background file of 5 by 5 tiles: its corners are two tiles on each side, and the tiles in the
// middle are repeated up to the size asked for. The places and sizes are in tiles.
typedef struct FontWindowFrame_
{
    FontWindowFrameFlags flags;
    s16 startX;
    s16 startY;
    u16 sizeX;
    u16 sizeY;
    void *background;
    u32 archiveID;
    FontWindowFrameType type;
    BOOL useEngineB;
    union
    {
        struct
        {
            u16 bgID;
            u16 paletteRow;
            u16 startTile;
            FontWindowFrameLoaded loaded;
            u16 mapX; // the part of the window that is on the screen
            u16 mapY;
            u16 mapWidth;
            u16 mapHeight;
            u16 *mappings; // the window's, and after them the ones that clear it
        } bg;

        struct
        {
            s16 posX; // in pixels, added to the place in tiles
            s16 posY;
            u8 oamPriority;
            u8 oamOrder;
            u8 paletteRow;
            FontWindowFrameLoaded loaded;
            u16 tileCount;
            u8 *pixels;
            void *vramPixels;
            s16 scaleX;
            s16 scaleY;
            s16 offsetX; // what the pivot of the scale moves the window by
            s16 offsetY;
        } sprite;
    };
} FontWindowFrame;

// --------------------
// FUNCTIONS
// --------------------

void FontWindowFrame__Init(FontWindowFrame *work);
void FontWindowFrame__SetupBackground(FontWindowFrame *work, u32 archiveID, void *background, FontWindowFrameFlags flags, s16 startX, s16 startY, u16 sizeX, u16 sizeY,
                                      BOOL useEngineB, u16 bgID, u16 paletteRow, u16 startTile, u16 fillTile);
void FontWindowFrame__SetupSprites(FontWindowFrame *work, u32 archiveID, void *background, FontWindowFrameFlags flags, s16 startX, s16 startY, u16 sizeX, u16 sizeY,
                                   BOOL useEngineB, u8 oamPriority, u8 oamOrder, u16 paletteRow);
void FontWindowFrame__Release(FontWindowFrame *work);
void FontWindowFrame__LoadGraphics(FontWindowFrame *work);
void FontWindowFrame__Draw(FontWindowFrame *work);
void FontWindowFrame__ClearMappings(FontWindowFrame *work);
void FontWindowFrame__SetSpritePosition(FontWindowFrame *work, s16 x, s16 y);
void FontWindowFrame__SetSpriteScale(FontWindowFrame *work, s16 scaleX, s16 scaleY, s16 pivotX, s16 pivotY);
void FontWindowFrame__LoadBackground(FontWindowFrame *work);
void FontWindowFrame__LoadSprites(FontWindowFrame *work);
void FontWindowFrame__DrawBackground(FontWindowFrame *work);
void FontWindowFrame__DrawSprites(FontWindowFrame *work);
void FontWindowFrame__DrawSpriteWindow(BOOL useEngineB, s16 x, s16 y, u16 sizeX, u16 sizeY, u32 oamPriority, u32 oamOrder, u32 paletteRow, u16 name, u16 nameShift, u32 affineID,
                                       s32 scaleX, s32 scaleY);
void FontWindowFrame__DrawPiece(BOOL useEngineB, s32 x, s32 y, u16 name, u8 oamPriority, u8 oamOrder, u16 paletteRow, u32 width, u32 height, u16 affineID, s16 originX, s16 originY,
                                s16 scaleX, s16 scaleY);
void FontWindowFrame__InitMappings(FontWindowFrame *work, u16 fillTile);
void FontWindowFrame__InitSpritePixels(u8 *pixels, void *background);

#ifdef __cplusplus
}
#endif

#endif // RUSH_FONTWINDOWFRAME_H
