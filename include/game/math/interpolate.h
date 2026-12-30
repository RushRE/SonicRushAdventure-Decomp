#ifndef RUSH_INTERPOLATE_H
#define RUSH_INTERPOLATE_H

#include <global.h>

#ifdef __cplusplus
extern "C"
{
#endif

// --------------------
// CONSTANTS
// --------------------

// how a move from one value to another starts
#define INTERPOLATE_ACCELERATE FLOAT_TO_FX32(0.0) // still at the start, fastest at the end
#define INTERPOLATE_LINEAR     FLOAT_TO_FX32(1.0) // the same speed all along
#define INTERPOLATE_DECELERATE FLOAT_TO_FX32(2.0) // fastest at the start, still at the end

#define COLOR_CHANNEL_MAX 31 // the most a channel of a GXRgb holds

// --------------------
// FUNCTIONS
// --------------------

void GetClosestPointOnLine(fx32 x1, fx32 z1, fx32 x2, fx32 z2, fx32 x, fx32 z, fx32 *outX, fx32 *outZ);
BOOL CheckWallCollision2D(fx32 x, fx32 z, fx32 *outX, fx32 *outZ, fx32 wallX1, fx32 wallZ1, fx32 wallX2, fx32 wallZ2);
void LerpVectorXY(VecFx32 *dest, VecFx32 *start, VecFx32 *end, fx32 percent);
fx32 InterpolateEased(fx32 start, fx32 end, s32 duration, s32 progress, fx32 curve);
s32 GetEasedProgress(s32 duration, s32 progress, fx32 curve);
fx32 InterpolateLinear(fx32 start, fx32 end, s32 duration, s32 progress);
GXRgb InterpolateColor(GXRgb start, GXRgb end, s32 duration, s32 progress);

#ifdef __cplusplus
}
#endif

#endif // RUSH_INTERPOLATE_H
