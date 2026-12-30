#ifndef RUSH_VECMATH_H
#define RUSH_VECMATH_H

#include <game/math/mtMath.h>

#ifdef __cplusplus
extern "C"
{
#endif

// --------------------
// STRUCTS
// --------------------

typedef struct VecMathLine_
{
    VecFx32 direction; // of length 1
    VecFx32 point;     // the one of the line that is nearest to the origin
} VecMathLine;

typedef struct VecMathPlane_
{
    VecFx32 normal; // of length 1
    fx32 d;         // the normal by a point of the plane; VecMath__SetPlaneFromPoints leaves it with its sign changed
} VecMathPlane;

// --------------------
// FUNCTIONS
// --------------------

// Angles
u16 VecMath__LerpAngle(u16 start, u16 end, fx32 percent);
u16 VecMath__TurnToAngle(u16 angle, u16 target, u16 step);

// Matrices
void VecMath__LerpMtx43(FXMatrix43 *start, FXMatrix43 *end, fx32 percent, FXMatrix43 *dest);
void VecMath__RemoveScale(FXMatrix33 *src, FXMatrix33 *dest);
void VecMath__SplitMtx43(FXMatrix43 *mtx, VecFx32 *scale, FXMatrix33 *rotation, VecFx32 *translation);
void VecMath__LookAt(VecFx32 *from, VecFx32 *to, VecFx32 *up, FXMatrix43 *mtx);

// Vectors
void VecMath__RotateAroundAxis(VecFx32 *axis, u16 angle, VecFx32 *vec, VecFx32 *dest);
BOOL VecMath__TurnToVector(VecFx32 *vec, VecFx32 *target, u16 step, VecFx32 *dest);
void VecMath__KeepInCone(VecFx32 *center, s32 angle, VecFx32 *vec, VecFx32 *dest);

// Drawing
void VecMath__DrawLine(VecFx32 *start, VecFx32 *end, GXRgb color);
void VecMath__PackVertices(VecFx32 *positions, u16 count, VecFx16 *vertices, FXMatrix43 *mtx);

// Lines and planes
void VecMath__SetLine(const VecFx32 *start, VecFx32 *end, VecMathLine *line);
void VecMath__SetPlaneFromPoints(VecMathPlane *plane, VecFx32 *a, VecFx32 *b, VecFx32 *c);
void VecMath__SetPlane(VecMathPlane *plane, VecFx32 *normal, VecFx32 *point);
s32 VecMath__GetPlaneDistance(VecMathPlane *plane, VecFx32 *point);
s16 VecMath__GetAbsCos(VecFx32 *a, VecFx32 *b);
void VecMath__ProjectOnPlane(VecMathPlane *plane, VecMathLine *line, VecFx32 *dest);

#ifdef __cplusplus
}
#endif

#endif // RUSH_VECMATH_H
