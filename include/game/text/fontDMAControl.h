#ifndef RUSH_FONTDMACONTROL_H
#define RUSH_FONTDMACONTROL_H

#include <global.h>

#ifdef __cplusplus
extern "C"
{
#endif

// --------------------
// CONSTANTS
// --------------------

#define FONTDMACONTROL_ID_NONE 0xFF

// --------------------
// ENUMS
// --------------------

// which scrolls of the background change on each line
enum FontDMAControlType_
{
    FONTDMACONTROL_TYPE_X,
    FONTDMACONTROL_TYPE_Y,
    FONTDMACONTROL_TYPE_XY,
};
typedef u32 FontDMAControlType;

enum FontDMAControlFlags_
{
    FONTDMACONTROL_FLAG_NONE = 0,

    FONTDMACONTROL_FLAG_X = 1 << 0,
    FONTDMACONTROL_FLAG_Y = 1 << 1,
};
typedef u32 FontDMAControlFlags;

// --------------------
// STRUCTS
// --------------------

// Gives a background a scroll of its own on each line of the screen, with a DMA on every h-blank.
// The buffer has two sets of lines: the one on the screen and the one being written.
typedef struct FontDMAControl_
{
    FontDMAControlFlags flags;
    u8 useEngineB;
    u8 bgID;
    u8 dmaID;
    u16 *lines;
    u16 *buffer;
} FontDMAControl;

// --------------------
// FUNCTIONS
// --------------------

void FontDMAControl__Init(FontDMAControl *work);
void FontDMAControl__InitWithParams(FontDMAControl *work, u8 useEngineB, u8 bgID, FontDMAControlType type);
void FontDMAControl__Release(FontDMAControl *work);
void FontDMAControl__SetBackground(FontDMAControl *work, u8 useEngineB, u8 bgID);
void FontDMAControl__Start(FontDMAControl *work, s32 id);
void FontDMAControl__Stop(FontDMAControl *work);
void FontDMAControl__PrepareSwapBuffer(FontDMAControl *work);
void FontDMAControl__SetScrollX(FontDMAControl *work, u8 startLine, u8 endLine, u16 scroll);
void FontDMAControl__SetScrollY(FontDMAControl *work, int startLine, int endLine, u16 scroll);
void FontDMAControl__StretchRows(FontDMAControl *work, int startLine, int endLine, int startRow, s16 endRow);
void FontDMAControl__RepeatRow(FontDMAControl *work, int startLine, int endLine, u16 row);
void FontDMAControl__SetHubWaterRipple(FontDMAControl *work, u8 startLine, u8 endLine, s32 offset, s32 offsetStep, s32 amplitude, s32 amplitudeStep, s32 posStep,
                                       s32 posAcceleration, int startPos);
void FontDMAControl__AddRipple(u16 *lines, int startLine, int endLine, s32 offset, s32 offsetStep, s32 amplitude, s32 amplitudeStep, s32 posStep, s32 posAcceleration,
                               int startPos);
s16 FontDMAControl__GetRippleValue(u8 pos, s32 amplitude);

#ifdef __cplusplus
}
#endif

#endif // RUSH_FONTDMACONTROL_H
