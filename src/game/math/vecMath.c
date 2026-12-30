#include <game/math/vecMath.h>

// --------------------
// CONSTANTS
// --------------------

#define ANGLE_HALF_TURN 0x8000
#define NEARLY_EQUAL    0xFFB // the cosine of two directions taken as the same one: 0.9988, less than 3 degrees

#define PACK_RANGE       FLOAT_TO_FX32(16.0) // what a vertex holds: from -8 to 8
#define PACK_SCALE_SHIFT 3                   // a larger range is taken to one of 8

// --------------------
// VARIABLES
// --------------------

// A triangle with two of its corners in the same place: a line from (0, 0, 0) to (1, 1, 1).
const u32 VecMath__lineDisplayList[] = {
    GX_PACK_OP(G3OP_BEGIN, G3OP_VTX_10, G3OP_VTX_10, G3OP_VTX_10),
    GX_PACK_BEGIN_PARAM(GX_BEGIN_TRIANGLES),
    GX_PACK_VTX10_PARAM(FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0)),
    GX_PACK_VTX10_PARAM(FLOAT_TO_FX32(1.0), FLOAT_TO_FX32(1.0), FLOAT_TO_FX32(1.0)),
    GX_PACK_VTX10_PARAM(FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0)),
    GX_PACK_OP(G3OP_END, 0, 0, 0),
};

// --------------------
// INLINE FUNCTIONS
// --------------------

RUSH_INLINE void VecMath__Scale(const VecFx32 *vec, fx32 scale, VecFx32 *dest)
{
    dest->x = MultiplyFX(vec->x, scale);
    dest->y = MultiplyFX(vec->y, scale);
    dest->z = MultiplyFX(vec->z, scale);
}

// --------------------
// FUNCTIONS
// --------------------

// Returns the angle that is a part of the way from start to end, by the shorter side.
NONMATCH_FUNC u16 VecMath__LerpAngle(u16 start, u16 end, fx32 percent)
{
#ifdef NON_MATCHING
    u16 distance = end - start;

    if (distance < ANGLE_HALF_TURN)
        return start + FX32_TO_WHOLE(distance * percent);

    distance = start - end;
    return start - FX32_TO_WHOLE(distance * percent);
#else
    // clang-format off
	sub r3, r1, r0
	mov r3, r3, lsl #0x10
	mov r3, r3, lsr #0x10
	cmp r3, #0x8000
	mullo r1, r3, r2
	addlo r0, r0, r1, asr #12
	movlo r0, r0, lsl #0x10
	movlo r0, r0, lsr #0x10
	bxlo lr
	sub r1, r0, r1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mul r2, r1, r2
	sub r0, r0, r2, asr #12
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bx lr
// clang-format on
#endif
}

// Returns the angle after a step to target by the shorter side, without going past it.
NONMATCH_FUNC u16 VecMath__TurnToAngle(u16 angle, u16 target, u16 step)
{
#ifdef NON_MATCHING
    u16 distance = target - angle;

    if (distance < ANGLE_HALF_TURN)
    {
        if (step < distance)
            return angle + step;
    }
    else
    {
        distance = angle - target;
        if (step < distance)
            return angle - step;
    }

    return target;
#else
    // clang-format off
	sub r3, r1, r0
	mov r3, r3, lsl #0x10
	mov r3, r3, lsr #0x10
	cmp r3, #0x8000
	bhs _02066580
	cmp r2, r3
	addlo r0, r0, r2
	movlo r0, r0, lsl #0x10
	movlo r1, r0, lsr #0x10
	mov r0, r1
	bx lr
_02066580:
	sub r3, r0, r1
	mov r3, r3, lsl #0x10
	cmp r2, r3, lsr #16
	sublo r0, r0, r2
	movlo r0, r0, lsl #0x10
	movlo r1, r0, lsr #0x10
	mov r0, r1
	bx lr
// clang-format on
#endif
}

// Mixes two matrices, number by number.
NONMATCH_FUNC void VecMath__LerpMtx43(FXMatrix43 *start, FXMatrix43 *end, fx32 percent, FXMatrix43 *dest)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < (s32)ARRAY_COUNT(dest->a); i++)
    {
        fx32 value = start->a[i];
        dest->a[i] = value + MultiplyFX(end->a[i] - value, percent);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	mov lr, #0
	mov r4, r2, asr #0x1f
	mov r6, lr
	mov r5, #0x800
_020665B4:
	ldr ip, [r0, lr, lsl #2]
	ldr r7, [r1, lr, lsl #2]
	sub r7, r7, ip
	umull r9, r8, r7, r2
	mla r8, r7, r4, r8
	mov r7, r7, asr #0x1f
	adds r9, r9, r5
	mla r8, r7, r2, r8
	adc r7, r8, r6
	mov r8, r9, lsr #0xc
	orr r8, r8, r7, lsl #20
	add r7, ip, r8
	str r7, [r3, lr, lsl #2]
	add lr, lr, #1
	cmp lr, #0xc
	blt _020665B4
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Leaves each axis of a matrix with length 1.
NONMATCH_FUNC void VecMath__RemoveScale(FXMatrix33 *src, FXMatrix33 *dest)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < (s32)ARRAY_COUNT(src->row); i++)
    {
        VecMath__Scale(&src->row[i], FX_Inv(VEC_Mag(&src->row[i])), &dest->row[i]);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	mov r4, r1
	bl VEC_Mag
	bl FX_Inv
	ldr r1, [r5, #0]
	smull r3, r2, r1, r0
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4]
	ldr r1, [r5, #4]
	smull r3, r2, r1, r0
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4, #4]
	ldr r1, [r5, #8]
	smull r2, r0, r1, r0
	adds r1, r2, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r4, #8]
	add r0, r5, #0xc
	bl VEC_Mag
	bl FX_Inv
	ldr r1, [r5, #0xc]
	smull r3, r2, r1, r0
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4, #0xc]
	ldr r1, [r5, #0x10]
	smull r3, r2, r1, r0
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4, #0x10]
	ldr r1, [r5, #0x14]
	smull r2, r0, r1, r0
	adds r1, r2, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r4, #0x14]
	add r0, r5, #0x18
	bl VEC_Mag
	bl FX_Inv
	ldr r1, [r5, #0x18]
	smull r3, r2, r1, r0
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4, #0x18]
	ldr r1, [r5, #0x1c]
	smull r3, r2, r1, r0
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4, #0x1c]
	ldr r1, [r5, #0x20]
	smull r2, r0, r1, r0
	adds r1, r2, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r4, #0x20]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Splits a matrix in its scale, its rotation and its translation.
NONMATCH_FUNC void VecMath__SplitMtx43(FXMatrix43 *mtx, VecFx32 *scale, FXMatrix33 *rotation, VecFx32 *translation)
{
#ifdef NON_MATCHING
    translation->x = mtx->translation.x;
    translation->y = mtx->translation.y;
    translation->z = mtx->translation.z;

    scale->x = VEC_Mag(&mtx->row[0]);
    scale->y = VEC_Mag(&mtx->row[1]);
    scale->z = VEC_Mag(&mtx->row[2]);

    MI_Copy36B(mtx, rotation);
    VecMath__Scale(&rotation->row[0], FX_Inv(scale->x), &rotation->row[0]);
    VecMath__Scale(&rotation->row[1], FX_Inv(scale->y), &rotation->row[1]);
    VecMath__Scale(&rotation->row[2], FX_Inv(scale->z), &rotation->row[2]);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r4, [r6, #0x24]
	mov r5, r1
	str r4, [r3]
	ldr r1, [r6, #0x28]
	mov r4, r2
	str r1, [r3, #4]
	ldr r1, [r6, #0x2c]
	str r1, [r3, #8]
	bl VEC_Mag
	str r0, [r5]
	add r0, r6, #0xc
	bl VEC_Mag
	str r0, [r5, #4]
	add r0, r6, #0x18
	bl VEC_Mag
	str r0, [r5, #8]
	mov r0, r6
	mov r1, r4
	bl MI_Copy36B
	ldr r0, [r5, #0]
	bl FX_Inv
	ldr r1, [r4, #0]
	smull r3, r2, r1, r0
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4]
	ldr r1, [r4, #4]
	smull r3, r2, r1, r0
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4, #4]
	ldr r1, [r4, #8]
	smull r2, r0, r1, r0
	adds r1, r2, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r4, #8]
	ldr r0, [r5, #4]
	bl FX_Inv
	ldr r1, [r4, #0xc]
	smull r3, r2, r1, r0
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4, #0xc]
	ldr r1, [r4, #0x10]
	smull r3, r2, r1, r0
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4, #0x10]
	ldr r1, [r4, #0x14]
	smull r2, r0, r1, r0
	adds r1, r2, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r4, #0x14]
	ldr r0, [r5, #8]
	bl FX_Inv
	mov r1, r0, asr #0x1f
	ldr r2, [r4, #0x18]
	mov r3, #0
	smull ip, r5, r2, r0
	adds ip, ip, #0x800
	adc r2, r5, #0
	mov r5, ip, lsr #0xc
	orr r5, r5, r2, lsl #20
	str r5, [r4, #0x18]
	mov r2, #0x800
	ldr r5, [r4, #0x1c]
	smull lr, ip, r5, r0
	adds lr, lr, #0x800
	adc r5, ip, #0
	mov ip, lr, lsr #0xc
	orr ip, ip, r5, lsl #20
	str ip, [r4, #0x1c]
	ldr r5, [r4, #0x20]
	umull lr, ip, r5, r0
	mla ip, r5, r1, ip
	mov r1, r5, asr #0x1f
	adds r2, lr, r2
	mla ip, r1, r0, ip
	adc r0, ip, r3
	mov r1, r2, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r4, #0x20]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Turns a vector around an axis of length 1 (Rodrigues' formula).
NONMATCH_FUNC void VecMath__RotateAroundAxis(VecFx32 *axis, u16 angle, VecFx32 *vec, VecFx32 *dest)
{
#ifdef NON_MATCHING
    VecFx32 cross;
    fx32 cos = CosFX(angle);

    VEC_CrossProduct(vec, axis, &cross);
    fx32 dot = VEC_DotProduct(axis, vec);
    fx32 sin = SinFX(angle);

    dest->x = MultiplyFX(vec->x, cos) + MultiplyFX(MultiplyFX(axis->x, dot), FLOAT_TO_FX32(1.0) - cos) - MultiplyFX(cross.x, sin);
    dest->y = MultiplyFX(vec->y, cos) + MultiplyFX(MultiplyFX(axis->y, dot), FLOAT_TO_FX32(1.0) - cos) - MultiplyFX(cross.y, sin);
    dest->z = MultiplyFX(vec->z, cos) + MultiplyFX(MultiplyFX(axis->z, dot), FLOAT_TO_FX32(1.0) - cos) - MultiplyFX(cross.z, sin);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0xc
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r8, r1, lsl #1
	mov r7, r0
	mov r6, r2
	add r0, r8, #1
	mov ip, r0, lsl #1
	ldr r4, =FX_SinCosTable_
	add r2, sp, #0
	mov r0, r6
	mov r1, r7
	mov r5, r3
	ldrsh r4, [r4, ip]
	bl VEC_CrossProduct
	mov r0, r7
	mov r1, r6
	bl VEC_DotProduct
	ldr r1, [r6, #0]
	ldr r3, [r7, #0]
	smull lr, ip, r1, r4
	adds r1, lr, #0x800
	mov r2, r8, lsl #1
	adc r8, ip, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r8, lsl #20
	smull ip, r8, r3, r0
	adds ip, ip, #0x800
	adc r3, r8, #0
	mov r8, ip, lsr #0xc
	orr r8, r8, r3, lsl #20
	rsb r3, r4, #0x1000
	smull lr, ip, r8, r3
	adds lr, lr, #0x800
	adc r8, ip, #0
	mov ip, lr, lsr #0xc
	orr ip, ip, r8, lsl #20
	add r1, r1, ip
	ldr ip, =FX_SinCosTable_
	ldr r8, [sp]
	ldrsh r2, [ip, r2]
	smull lr, ip, r8, r2
	adds lr, lr, #0x800
	adc r8, ip, #0
	mov ip, lr, lsr #0xc
	orr ip, ip, r8, lsl #20
	sub r1, r1, ip
	str r1, [r5]
	ldr r1, [r6, #4]
	ldr r8, [r7, #4]
	smull lr, ip, r1, r4
	adds r1, lr, #0x800
	adc ip, ip, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, ip, lsl #20
	smull lr, ip, r8, r0
	adds lr, lr, #0x800
	adc r8, ip, #0
	mov ip, lr, lsr #0xc
	orr ip, ip, r8, lsl #20
	smull lr, r8, ip, r3
	adds ip, lr, #0x800
	adc r8, r8, #0
	mov ip, ip, lsr #0xc
	orr ip, ip, r8, lsl #20
	ldr r8, [sp, #4]
	add r1, r1, ip
	smull lr, ip, r8, r2
	adds lr, lr, #0x800
	adc r8, ip, #0
	mov ip, lr, lsr #0xc
	orr ip, ip, r8, lsl #20
	sub r1, r1, ip
	str r1, [r5, #4]
	ldr r6, [r6, #8]
	ldr r1, [r7, #8]
	smull r8, r7, r6, r4
	smull r6, r4, r1, r0
	adds r0, r8, #0x800
	adc r1, r7, #0
	mov r0, r0, lsr #0xc
	adds r6, r6, #0x800
	orr r0, r0, r1, lsl #20
	adc r1, r4, #0
	mov r4, r6, lsr #0xc
	orr r4, r4, r1, lsl #20
	smull r3, r1, r4, r3
	adds r3, r3, #0x800
	adc r1, r1, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r1, lsl #20
	add r3, r0, r3
	ldr r0, [sp, #8]
	smull r2, r1, r0, r2
	adds r2, r2, #0x800
	adc r0, r1, #0
	mov r1, r2, lsr #0xc
	orr r1, r1, r0, lsl #20
	sub r0, r3, r1
	str r0, [r5, #8]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Makes the matrix of something in from that looks to to.
NONMATCH_FUNC void VecMath__LookAt(VecFx32 *from, VecFx32 *to, VecFx32 *up, FXMatrix43 *mtx)
{
#ifdef NON_MATCHING
    VEC_Subtract(to, from, &mtx->row[2]);
    VEC_Normalize(&mtx->row[2], &mtx->row[2]);

    VEC_CrossProduct(up, &mtx->row[2], &mtx->row[0]);
    VEC_Normalize(&mtx->row[0], &mtx->row[0]);

    VEC_CrossProduct(&mtx->row[2], &mtx->row[0], &mtx->row[1]);

    mtx->translation.x = from->x;
    mtx->translation.y = from->y;
    mtx->translation.z = from->z;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	mov r0, r1
	mov r4, r3
	mov r5, r2
	mov r1, r6
	add r2, r4, #0x18
	bl VEC_Subtract
	add r0, r4, #0x18
	mov r1, r0
	bl VEC_Normalize
	mov r0, r5
	mov r2, r4
	add r1, r4, #0x18
	bl VEC_CrossProduct
	mov r0, r4
	mov r1, r4
	bl VEC_Normalize
	add r0, r4, #0x18
	mov r1, r4
	add r2, r4, #0xc
	bl VEC_CrossProduct
	ldr r0, [r6, #0]
	str r0, [r4, #0x24]
	ldr r0, [r6, #4]
	str r0, [r4, #0x28]
	ldr r0, [r6, #8]
	str r0, [r4, #0x2c]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Turns a direction to another by step at most. Returns TRUE once it is there.
NONMATCH_FUNC BOOL VecMath__TurnToVector(VecFx32 *vec, VecFx32 *target, u16 step, VecFx32 *dest)
{
#ifdef NON_MATCHING
    MtxFx33 rotation;
    VecFx32 axis;

    fx32 cos = VEC_DotProduct(target, vec);
    if (cos > NEARLY_EQUAL || CosFX(step) <= cos)
    {
        *dest = *target;
        return TRUE;
    }

    VEC_CrossProduct(vec, target, &axis);
    VEC_Normalize(&axis, &axis);
    MTX_RotAxis33(&rotation, &axis, SinFX(step), CosFX(step));
    MTX_MultVec33(vec, &rotation, dest);
    VEC_Normalize(dest, dest);

    return FALSE;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0x30
	mov r7, r0
	mov r6, r1
	mov r0, r6
	mov r1, r7
	mov r4, r2
	mov r5, r3
	bl VEC_DotProduct
	ldr r1, =0x00000FFB
	cmp r0, r1
	bgt _02066B18
	mov r1, r4, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r4, r1, lsl #1
	add r2, r4, #1
	ldr r1, =FX_SinCosTable_
	mov r2, r2, lsl #1
	ldrsh r8, [r1, r2]
	cmp r8, r0
	bgt _02066B2C
_02066B18:
	add sp, sp, #0x30
	ldmia r6, {r0, r1, r2}
	stmia r5, {r0, r1, r2}
	mov r0, #1
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
_02066B2C:
	add r2, sp, #0x24
	mov r0, r7
	mov r1, r6
	bl VEC_CrossProduct
	add r0, sp, #0x24
	mov r1, r0
	bl VEC_Normalize
	ldr r0, =FX_SinCosTable_
	mov r1, r4, lsl #1
	ldrsh r2, [r0, r1]
	add r0, sp, #0
	add r1, sp, #0x24
	mov r3, r8
	bl MTX_RotAxis33
	add r1, sp, #0
	mov r0, r7
	mov r2, r5
	bl MTX_MultVec33
	mov r0, r5
	mov r1, r5
	bl VEC_Normalize
	mov r0, #0
	add sp, sp, #0x30
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Keeps a direction at no more than angle from center: one that is farther goes to the edge.
NONMATCH_FUNC void VecMath__KeepInCone(VecFx32 *center, s32 angle, VecFx32 *vec, VecFx32 *dest)
{
#ifdef NON_MATCHING
    if (VEC_DotProduct(center, vec) >= CosFX(angle))
    {
        *dest = *vec;
        return;
    }

    VecFx32 axis;
    VEC_CrossProduct(center, vec, &axis);
    VEC_Normalize(&axis, &axis);
    VecMath__RotateAroundAxis(&axis, angle, center, dest);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r5, r2
	mov r6, r1
	mov r1, r5
	mov r7, r0
	mov r4, r3
	bl VEC_DotProduct
	mov r1, r6, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r2, r1, #1
	ldr r1, =FX_SinCosTable_
	mov r2, r2, lsl #1
	ldrsh r1, [r1, r2]
	cmp r0, r1
	ldmgeia r5, {r0, r1, r2}
	addge sp, sp, #0xc
	stmgeia r4, {r0, r1, r2}
	ldmgeia sp!, {r4, r5, r6, r7, pc}
	add r2, sp, #0
	mov r0, r7
	mov r1, r5
	bl VEC_CrossProduct
	add r0, sp, #0
	mov r1, r0
	bl VEC_Normalize
	add r0, sp, #0
	mov r1, r6
	mov r2, r7
	mov r3, r4
	bl VecMath__RotateAroundAxis
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Draws a line of one color.
NONMATCH_FUNC void VecMath__DrawLine(VecFx32 *start, VecFx32 *end, GXRgb color)
{
#ifdef NON_MATCHING
    FXMatrix43 mtx;

    NNS_G3dGeMtxMode(GX_MTXMODE_POSITION);
    NNS_G3dGePushMtx();

    // takes the line of the list, from (0, 0, 0) to (1, 1, 1), to its place
    MTX_Identity43(mtx.nnMtx);
    mtx._00           = end->x - start->x;
    mtx._11           = end->y - start->y;
    mtx._22           = end->z - start->z;
    mtx.translation.x = start->x;
    mtx.translation.y = start->y;
    mtx.translation.z = start->z;
    NNS_G3dGeMultMtx43(mtx.nnMtx);

    NNS_G3dGePolygonAttr(GX_LIGHTMASK_NONE, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, GX_COLOR_FROM_888(0xFF), GX_POLYGON_ATTR_MISC_NONE);
    NNS_G3dGeColor(color);
    NNS_G3dGeSendDL(VecMath__lineDisplayList, sizeof(VecMath__lineDisplayList));

    NNS_G3dGePopMtx(1);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #0x40
	mov r5, r1
	mov r6, r0
	mov r4, r2
	mov r2, #1
	add r1, sp, #0xc
	mov r0, #0x10
	str r2, [sp, #0xc]
	bl NNS_G3dGeBufferOP_N
	mov r1, #0
	mov r2, r1
	mov r0, #0x11
	bl NNS_G3dGeBufferOP_N
	add r0, sp, #0x10
	bl MTX_Identity43_
	ldr r2, [r5, #0]
	ldr r1, [r6, #0]
	mov r0, #0x19
	sub r1, r2, r1
	str r1, [sp, #0x10]
	ldr r3, [r5, #4]
	ldr r2, [r6, #4]
	add r1, sp, #0x10
	sub r2, r3, r2
	str r2, [sp, #0x20]
	ldr r5, [r5, #8]
	ldr r3, [r6, #8]
	mov r2, #0xc
	sub r3, r5, r3
	str r3, [sp, #0x30]
	ldr r3, [r6, #0]
	str r3, [sp, #0x34]
	ldr r3, [r6, #4]
	str r3, [sp, #0x38]
	ldr r3, [r6, #8]
	str r3, [sp, #0x3c]
	bl NNS_G3dGeBufferOP_N
	ldr r1, =0x001F00C0
	mov r0, #0x29
	str r1, [sp, #8]
	add r1, sp, #8
	mov r2, #1
	bl NNS_G3dGeBufferOP_N
	mov r0, #0x20
	add r1, sp, #4
	mov r2, #1
	str r4, [sp, #4]
	bl NNS_G3dGeBufferOP_N
	ldr r0, =VecMath__lineDisplayList
	mov r1, #0x18
	bl NNS_G3dGeSendDL
	mov r2, #1
	mov r0, #0x12
	add r1, sp, #0
	str r2, [sp]
	bl NNS_G3dGeBufferOP_N
	add sp, sp, #0x40
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Puts positions in the 16 bits of a vertex, and makes the matrix that takes them back to their place: its translation
// is the middle of them all, and an axis they don't fit in is scaled.
NONMATCH_FUNC void VecMath__PackVertices(VecFx32 *positions, u16 count, VecFx16 *vertices, FXMatrix43 *mtx)
{
#ifdef NON_MATCHING
    fx32 inverseX = FLOAT_TO_FX32(1.0);
    fx32 inverseY = FLOAT_TO_FX32(1.0);
    fx32 inverseZ = FLOAT_TO_FX32(1.0);

    MTX_Identity33(mtx->nnMtx33);

    VecFx32 max = positions[0];
    VecFx32 min = max;
    for (u16 i = 1; i < count; i++)
    {
        VecFx32 *position = &positions[i];

        if (min.x > position->x)
            min.x = position->x;
        else if (max.x < position->x)
            max.x = position->x;

        if (min.y > position->y)
            min.y = position->y;
        else if (max.y < position->y)
            max.y = position->y;

        if (min.z > position->z)
            min.z = position->z;
        else if (max.z < position->z)
            max.z = position->z;
    }

    fx32 rangeX = max.x - min.x;
    fx32 rangeY = max.y - min.y;
    fx32 rangeZ = max.z - min.z;

    mtx->translation.x = (min.x + max.x) >> 1;
    mtx->translation.y = (min.y + max.y) >> 1;
    mtx->translation.z = (min.z + max.z) >> 1;

    if (rangeX >= PACK_RANGE)
    {
        mtx->_00 = rangeX >> PACK_SCALE_SHIFT;
        inverseX = FX_Inv(rangeX >> PACK_SCALE_SHIFT);
    }

    if (rangeY >= PACK_RANGE)
    {
        mtx->_11 = rangeY >> PACK_SCALE_SHIFT;
        inverseY = FX_Inv(rangeY >> PACK_SCALE_SHIFT);
    }

    if (rangeZ >= PACK_RANGE)
    {
        mtx->_22 = rangeZ >> PACK_SCALE_SHIFT;
        inverseZ = FX_Inv(rangeZ >> PACK_SCALE_SHIFT);
    }

    for (u16 i = 0; i < count; i++)
    {
        fx32 x = positions[i].x - mtx->translation.x;
        if (inverseX != FLOAT_TO_FX32(1.0))
            x = MultiplyFX(x, inverseX);
        vertices[i].x = x;

        fx32 y = positions[i].y - mtx->translation.y;
        if (inverseY != FLOAT_TO_FX32(1.0))
            y = MultiplyFX(y, inverseY);
        vertices[i].y = y;

        fx32 z = positions[i].z - mtx->translation.z;
        if (inverseZ != FLOAT_TO_FX32(1.0))
            z = MultiplyFX(z, inverseZ);
        vertices[i].z = z;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x24
	mov r5, r3
	mov r8, r0
	mov r0, r5
	mov r7, r1
	mov r6, r2
	bl MTX_Identity33_
	mov r4, #0x1000
	ldmia r8, {r0, r1, r2}
	add ip, sp, #0xc
	stmia ip, {r0, r1, r2}
	add r11, sp, #0x18
	ldmia ip, {r0, r1, r2}
	cmp r7, #1
	mov r9, r4
	str r4, [sp]
	add r3, r8, #0xc
	mov r10, #1
	stmia r11, {r0, r1, r2}
	bls _02066DE4
_02066D6C:
	ldr r1, [r3, #0]
	ldr r0, [sp, #0x18]
	cmp r0, r1
	strgt r1, [sp, #0x18]
	bgt _02066D8C
	ldr r0, [sp, #0xc]
	cmp r0, r1
	strlt r1, [sp, #0xc]
_02066D8C:
	ldr r1, [r3, #4]
	ldr r0, [sp, #0x1c]
	cmp r0, r1
	strgt r1, [sp, #0x1c]
	bgt _02066DAC
	ldr r0, [sp, #0x10]
	cmp r0, r1
	strlt r1, [sp, #0x10]
_02066DAC:
	ldr r1, [r3, #8]
	ldr r0, [sp, #0x20]
	cmp r0, r1
	strgt r1, [sp, #0x20]
	bgt _02066DCC
	ldr r0, [sp, #0x14]
	cmp r0, r1
	strlt r1, [sp, #0x14]
_02066DCC:
	add r0, r10, #1
	mov r0, r0, lsl #0x10
	cmp r7, r0, lsr #16
	mov r10, r0, lsr #0x10
	add r3, r3, #0xc
	bhi _02066D6C
_02066DE4:
	ldr r1, [sp, #0xc]
	ldr r0, [sp, #0x18]
	ldr ip, [sp, #0x1c]
	ldr r3, [sp, #0x10]
	sub r2, r1, r0
	add r10, r0, r1
	add r11, ip, r3
	sub r3, r3, ip
	ldr r1, [sp, #0x20]
	ldr r0, [sp, #0x14]
	mov ip, r10, asr #1
	str r3, [sp, #8]
	add r3, r1, r0
	sub r10, r0, r1
	str ip, [r5, #0x24]
	mov r0, r11, asr #1
	str r0, [r5, #0x28]
	mov r0, r3, asr #1
	str r0, [r5, #0x2c]
	cmp r2, #0x10000
	blt _02066E48
	mov r0, r2, asr #3
	str r0, [r5]
	bl FX_Inv
	str r0, [sp]
_02066E48:
	ldr r0, [sp, #8]
	cmp r0, #0x10000
	blt _02066E64
	mov r0, r0, asr #3
	str r0, [r5, #0x10]
	bl FX_Inv
	mov r9, r0
_02066E64:
	cmp r10, #0x10000
	blt _02066E7C
	mov r0, r10, asr #3
	str r0, [r5, #0x20]
	bl FX_Inv
	mov r4, r0
_02066E7C:
	cmp r7, #0
	addls sp, sp, #0x24
	mov r2, #0
	ldmlsia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, [sp]
	mov r11, r9, asr #0x1f
	mov r0, r0, asr #0x1f
	str r0, [sp, #4]
	mov r1, r4, asr #0x1f
_02066EA0:
	ldr r0, [sp]
	ldr r3, [r8, #0]
	cmp r0, #0x1000
	ldr r0, [r5, #0x24]
	sub r0, r3, r0
	beq _02066EE8
	ldr r3, [sp]
	mov ip, r0, asr #0x1f
	umull r10, lr, r0, r3
	ldr r3, [sp, #4]
	adds r10, r10, #0x800
	mla lr, r0, r3, lr
	ldr r0, [sp]
	mla lr, ip, r0, lr
	mov r0, #0
	adc r3, lr, r0
	mov r0, r10, lsr #0xc
	orr r0, r0, r3, lsl #20
_02066EE8:
	strh r0, [r6]
	cmp r9, #0x1000
	ldr r3, [r8, #4]
	ldr r0, [r5, #0x28]
	sub r10, r3, r0
	beq _02066F24
	umull lr, ip, r10, r9
	mla ip, r10, r11, ip
	mov r3, r10, asr #0x1f
	mov r0, #0x800
	adds r0, lr, r0
	mla ip, r3, r9, ip
	adc r3, ip, #0
	mov r10, r0, lsr #0xc
	orr r10, r10, r3, lsl #20
_02066F24:
	strh r10, [r6, #2]
	cmp r4, #0x1000
	ldr r3, [r8, #8]
	ldr r0, [r5, #0x2c]
	sub r10, r3, r0
	beq _02066F60
	umull lr, ip, r10, r4
	mla ip, r10, r1, ip
	mov r3, r10, asr #0x1f
	mov r0, #0x800
	adds r0, lr, r0
	mla ip, r3, r4, ip
	adc r3, ip, #0
	mov r10, r0, lsr #0xc
	orr r10, r10, r3, lsl #20
_02066F60:
	strh r10, [r6, #4]
	add r0, r2, #1
	mov r0, r0, lsl #0x10
	cmp r7, r0, lsr #16
	mov r2, r0, lsr #0x10
	add r8, r8, #0xc
	add r6, r6, #6
	bhi _02066EA0
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Makes the line that goes through two points.
NONMATCH_FUNC void VecMath__SetLine(const VecFx32 *start, VecFx32 *end, VecMathLine *line)
{
#ifdef NON_MATCHING
    VEC_Subtract(end, start, &line->direction);
    VEC_Normalize(&line->direction, &line->direction);
    VEC_MultAdd(-VEC_DotProduct(&line->direction, start), &line->direction, start, &line->point);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	mov r0, r1
	mov r4, r2
	mov r1, r5
	bl VEC_Subtract
	mov r0, r4
	mov r1, r4
	bl VEC_Normalize
	mov r0, r4
	mov r1, r5
	bl VEC_DotProduct
	mov r2, r5
	rsb r0, r0, #0
	mov r1, r4
	add r3, r4, #0xc
	bl VEC_MultAdd
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Makes the plane that goes through three points.
NONMATCH_FUNC void VecMath__SetPlaneFromPoints(VecMathPlane *plane, VecFx32 *a, VecFx32 *b, VecFx32 *c)
{
#ifdef NON_MATCHING
    VecFx32 sideAB;
    VecFx32 sideBC;

    VEC_Subtract(b, a, &sideAB);
    VEC_Subtract(c, b, &sideBC);
    VEC_CrossProduct(&sideAB, &sideBC, &plane->normal);
    VEC_Normalize(&plane->normal, &plane->normal);
    plane->d = -VEC_DotProduct(&plane->normal, a);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x18
	mov r5, r2
	mov r7, r0
	add r2, sp, #0xc
	mov r0, r5
	mov r4, r3
	mov r6, r1
	bl VEC_Subtract
	add r2, sp, #0
	mov r0, r4
	mov r1, r5
	bl VEC_Subtract
	add r0, sp, #0xc
	add r1, sp, #0
	mov r2, r7
	bl VEC_CrossProduct
	mov r0, r7
	mov r1, r7
	bl VEC_Normalize
	mov r1, r6
	mov r0, r7
	bl VEC_DotProduct
	rsb r0, r0, #0
	str r0, [r7, #0xc]
	add sp, sp, #0x18
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes the plane with a normal that goes through a point.
NONMATCH_FUNC void VecMath__SetPlane(VecMathPlane *plane, VecFx32 *normal, VecFx32 *point)
{
#ifdef NON_MATCHING
    plane->normal = *normal;
    plane->d      = MultiplyFX(normal->x, point->x) + MultiplyFX(normal->y, point->y) + MultiplyFX(normal->z, point->z);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r3, r0
	mov ip, r1
	mov lr, r2
	ldmia ip, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r4, [ip, #8]
	ldr r2, [lr, #8]
	ldr r0, [lr]
	smull r2, r5, r4, r2
	adds r6, r2, #0x800
	ldmia ip, {r1, ip}
	ldr r2, [lr, #4]
	smull lr, r4, r1, r0
	adc r0, r5, #0
	adds r5, lr, #0x800
	mov r1, r6, lsr #0xc
	smull lr, r2, ip, r2
	adc r4, r4, #0
	adds ip, lr, #0x800
	mov r5, r5, lsr #0xc
	adc r2, r2, #0
	mov ip, ip, lsr #0xc
	orr r5, r5, r4, lsl #20
	orr ip, ip, r2, lsl #20
	orr r1, r1, r0, lsl #20
	add r0, r5, ip
	add r0, r1, r0
	str r0, [r3, #0xc]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Returns how far a point is from a plane whose d has its sign changed, negative on the side its normal doesn't look to.
NONMATCH_FUNC s32 VecMath__GetPlaneDistance(VecMathPlane *plane, VecFx32 *point)
{
#ifdef NON_MATCHING
    return plane->d + VEC_DotProduct(&plane->normal, point);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl VEC_DotProduct
	ldr r1, [r4, #0xc]
	add r0, r1, r0
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Returns the cosine of the angle between two directions, always positive.
NONMATCH_FUNC s16 VecMath__GetAbsCos(VecFx32 *a, VecFx32 *b)
{
#ifdef NON_MATCHING
    s16 cos = VEC_DotProduct(b, a);

    if (cos < 0)
        cos = -cos;

    return cos;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov r2, r0
	mov r0, r1
	mov r1, r2
	bl VEC_DotProduct
	mov r0, r0, lsl #0x10
	movs r0, r0, asr #0x10
	rsbmi r0, r0, #0
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Takes the point of a line to the plane, along the line. It is where they cross only if the line goes as the normal
// does: the distance is measured on the normal.
NONMATCH_FUNC void VecMath__ProjectOnPlane(VecMathPlane *plane, VecMathLine *line, VecFx32 *dest)
{
#ifdef NON_MATCHING
    fx32 distance = plane->d - VEC_DotProduct(&plane->normal, &line->point);

    VEC_MultAdd(distance, &line->direction, &line->point, dest);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r1
	mov r6, r0
	add r1, r5, #0xc
	mov r4, r2
	bl VEC_DotProduct
	ldr r2, [r6, #0xc]
	mov r1, r5
	mov r3, r4
	sub r0, r2, r0
	add r2, r5, #0xc
	bl VEC_MultAdd
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}
