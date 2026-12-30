
#ifndef RUSH_FONTWINDOWANIMATOR_H
#define RUSH_FONTWINDOWANIMATOR_H

#include <game/text/fontAnimatorCore.h>
#include <game/text/fontWindow.h>
#include <game/text/fontWindowFrame.h>
#include <game/graphics/tileHelpers.h>

// resources
#include <resources/narc/win_simple_lz7.h>
#include <resources/narc/mw_frame_lz7.h>

#ifdef __cplusplus
extern "C"
{
#endif

// --------------------
// ENUMS
// --------------------

enum FontWindowAnimatorArchive
{
    FONTWINDOWANIMATOR_ARC_WIN_SIMPLE,
    FONTWINDOWANIMATOR_ARC_MW_FRAME,
    FONTWINDOWANIMATOR_ARC_COUNT,
};

enum FontWindowAnimatorType_
{
    FONTWINDOWANIMATOR_TYPE_BACKGROUND,
    FONTWINDOWANIMATOR_TYPE_SPRITES,

    FONTWINDOWANIMATOR_TYPE_COUNT,
    FONTWINDOWANIMATOR_TYPE_NONE,
};
typedef u32 FontWindowAnimatorType;

enum FontWindowAnimatorFlags_
{
    FONTWINDOWANIMATOR_FLAG_NONE              = 0,
    FONTWINDOWANIMATOR_FLAG_NO_PALETTE        = 1 << 0,
    FONTWINDOWANIMATOR_FLAG_NO_PIXELS         = 1 << 1,
    FONTWINDOWANIMATOR_FLAG_NO_MAPPINGS       = 1 << 2,
    FONTWINDOWANIMATOR_FLAG_LOAD_PALETTE_NOW  = 1 << 3, // copy it at once, not through the queue of the next v-blank
    FONTWINDOWANIMATOR_FLAG_LOAD_PIXELS_NOW   = 1 << 4,
    FONTWINDOWANIMATOR_FLAG_LOAD_MAPPINGS_NOW = 1 << 5,
    FONTWINDOWANIMATOR_FLAG_NO_DRAW           = 1 << 6,
};
typedef u32 FontWindowAnimatorFlags;

// how a window appears or goes away, and the side that stays in its place
enum FontWindowAnimatorAnim_
{
    FONTWINDOWANIMATOR_ANIM_OPEN_TOP,
    FONTWINDOWANIMATOR_ANIM_OPEN_CENTER,
    FONTWINDOWANIMATOR_ANIM_OPEN_BOTTOM,
    FONTWINDOWANIMATOR_ANIM_CLOSE_TOP,
    FONTWINDOWANIMATOR_ANIM_CLOSE_CENTER,
    FONTWINDOWANIMATOR_ANIM_CLOSE_BOTTOM,

    FONTWINDOWANIMATOR_ANIM_COUNT,
    FONTWINDOWANIMATOR_ANIM_NONE,
};

// what a background's window does while it isn't at its whole height
enum FontWindowAnimatorMode_
{
    FONTWINDOWANIMATOR_MODE_STRETCH, // it's squeezed into the lines it has
    FONTWINDOWANIMATOR_MODE_SCROLL,  // it slides in
};

// --------------------
// STRUCTS
// --------------------

// A window that opens and closes. One on a background changes the background's scroll on each line; one of sprites
// changes their scale.
typedef struct FontWindowAnimator_
{
    FontAnimatorCore base;
    FontWindowAnimatorFlags flags;
    FontWindowFrame frame;
    FontWindowAnimatorType type;
    BOOL useEngineB;
    union
    {
        struct
        {
            u16 bgID;
        } bg;

        struct
        {
            s16 scaleX;
            s16 scaleY;
            s16 pivotX; // in pixels from the window's corner
            s16 pivotY;
        } sprite;
    };
    s32 animType;
    BOOL isAnimating;
    u16 duration;
    u16 delay;
    u16 timer;
    s16 emptyRow; // the row of the background shown where the window isn't yet
} FontWindowAnimator;

// --------------------
// FUNCTIONS
// --------------------

void FontWindowAnimator__Init(FontWindowAnimator *work);
void FontWindowAnimator__Load1(FontWindowAnimator *work, FontWindow *file, u32 flags, u32 archiveID, u16 fileID, u16 startX, u16 startY, u16 sizeX, u16 sizeY, BOOL useEngineB,
                               u8 bgID, u8 paletteRow, u16 startTile, u16 fillTile);
void FontWindowAnimator__Load2(FontWindowAnimator *work, FontWindow *font, u32 flags, u32 archiveID, u16 fileID, u16 startX, u16 startY, u16 sizeX, u16 sizeY, BOOL useEngineB,
                               u8 oamPriority, u8 oamOrder, u8 paletteRow);
void FontWindowAnimator__Release(FontWindowAnimator *work);
void FontWindowAnimator__EnableFlags(FontWindowAnimator *work, u32 flags);
void FontWindowAnimator__DisableFlags(FontWindowAnimator *work, u32 flags);
void FontWindowAnimator__LoadGraphics(FontWindowAnimator *work);
void FontWindowAnimator__ReloadGraphics(FontWindowAnimator *work);
void FontWindowAnimator__Draw(FontWindowAnimator *work);
void FontWindowAnimator__InitAnimation(FontWindowAnimator *work, s32 type, u16 duration, u16 delay, u16 emptyRow);
void FontWindowAnimator__StartAnimating(FontWindowAnimator *work);
void FontWindowAnimator__ProcessWindowAnim(FontWindowAnimator *work);
void FontWindowAnimator__SetWindowOpen(FontWindowAnimator *work);
BOOL FontWindowAnimator__IsTimerPaused(FontWindowAnimator *work);
BOOL FontWindowAnimator__IsFinishedAnimating(FontWindowAnimator *work);
void FontWindowAnimator__SetWindowClosed(FontWindowAnimator *work);
void FontWindowAnimator__SetSpritePosition(FontWindowAnimator *work, s32 x, s32 y);
void FontWindowAnimator__UpdateFrameFlags(FontWindowAnimator *work);
void FontWindowAnimator__StartBackgroundOpen(FontWindowAnimator *work);
void FontWindowAnimator__StartBackgroundClose(FontWindowAnimator *work);
void FontWindowAnimator__StartSpriteOpenTop(FontWindowAnimator *work);
void FontWindowAnimator__StartSpriteOpenCenter(FontWindowAnimator *work);
void FontWindowAnimator__StartSpriteOpenBottom(FontWindowAnimator *work);
void FontWindowAnimator__StartSpriteCloseTop(FontWindowAnimator *work);
void FontWindowAnimator__StartSpriteCloseCenter(FontWindowAnimator *work);
void FontWindowAnimator__StartSpriteCloseBottom(FontWindowAnimator *work);
void FontWindowAnimator__UpdateBackgroundOpenTop(FontWindowAnimator *work);
void FontWindowAnimator__UpdateBackgroundOpenCenter(FontWindowAnimator *work);
void FontWindowAnimator__UpdateBackgroundOpenBottom(FontWindowAnimator *work);
void FontWindowAnimator__UpdateBackgroundCloseTop(FontWindowAnimator *work);
void FontWindowAnimator__UpdateBackgroundCloseCenter(FontWindowAnimator *work);
void FontWindowAnimator__UpdateBackgroundCloseBottom(FontWindowAnimator *work);
void FontWindowAnimator__ScrollFromTop(FontWindowAnimator *work, s32 progress, s32 duration, s32 mode);
void FontWindowAnimator__ScrollFromCenter(FontWindowAnimator *work, s32 progress, s32 duration, s32 mode);
void FontWindowAnimator__ScrollFromBottom(FontWindowAnimator *work, s32 progress, s32 duration, s32 mode);
void FontWindowAnimator__UpdateSpriteOpen(FontWindowAnimator *work);
void FontWindowAnimator__UpdateSpriteClose(FontWindowAnimator *work);

#ifdef __cplusplus
}
#endif

#endif // RUSH_FONTWINDOWANIMATOR_H
