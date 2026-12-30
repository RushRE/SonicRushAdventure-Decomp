#include <game/math/interpolate.h>
#include <game/math/mtMath.h>

// --------------------
// FUNCTIONS
// --------------------

// Finds the point of the line that goes through (x1, z1) and (x2, z2) that is closest to (x, z).
NONMATCH_FUNC void GetClosestPointOnLine(fx32 x1, fx32 z1, fx32 x2, fx32 z2, fx32 x, fx32 z, fx32 *outX, fx32 *outZ)
{
#ifdef NON_MATCHING
    fx32 lineX = x2 - x1;
    fx32 lineZ = z2 - z1;

    fx32 distance      = MultiplyFX(z, lineZ) + (MultiplyFX(x, lineX) - MultiplyFX(x1, lineX)) - MultiplyFX(z1, lineZ);
    fx32 lengthSquared = SquaredFX(lineX) + SquaredFX(lineZ);
    fx32 percent       = FX_Div(distance, lengthSquared);

    if (outX != NULL)
        *outX = x1 + MultiplyFX(lineX, percent);

    if (outZ != NULL)
        *outZ = z1 + MultiplyFX(lineZ, percent);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	mov r7, r0
	sub r4, r2, r7
	mov r6, r1
	sub r5, r3, r6
	ldr r1, [sp, #0x24]
	ldr r0, [sp, #0x20]
	smull r2, r8, r1, r5
	adds r9, r2, #0x800
	smull r2, r3, r0, r4
	adc r1, r8, #0
	adds r8, r2, #0x800
	mov r2, r9, lsr #0xc
	smull r0, r9, r7, r4
	adc lr, r3, #0
	adds ip, r0, #0x800
	mov r0, r8, lsr #0xc
	smull r3, r8, r6, r5
	orr r2, r2, r1, lsl #20
	orr r0, r0, lr, lsl #20
	adc r1, r9, #0
	mov r9, ip, lsr #0xc
	orr r9, r9, r1, lsl #20
	sub r0, r0, r9
	adds r9, r3, #0x800
	smull r1, r3, r4, r4
	add ip, r2, r0
	adc r0, r8, #0
	mov r2, r9, lsr #0xc
	orr r2, r2, r0, lsl #20
	sub r0, ip, r2
	adds r8, r1, #0x800
	smull r2, r1, r5, r5
	adc r3, r3, #0
	mov r8, r8, lsr #0xc
	orr r8, r8, r3, lsl #20
	adds r2, r2, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	add r1, r8, r2
	mov r8, r4, asr #0x1f
	mov r9, r5, asr #0x1f
	bl FX_Div
	ldr r1, [sp, #0x28]
	cmp r1, #0
	beq _02051418
	mov r2, r0, asr #0x1f
	umull ip, r3, r4, r0
	mla r3, r4, r2, r3
	adds r4, ip, #0x800
	mla r3, r8, r0, r3
	adc r2, r3, #0
	mov r3, r4, lsr #0xc
	orr r3, r3, r2, lsl #20
	add r2, r7, r3
	str r2, [r1]
_02051418:
	ldr r4, [sp, #0x2c]
	cmp r4, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	mov r1, r0, asr #0x1f
	umull r3, r2, r5, r0
	mla r2, r5, r1, r2
	adds r1, r3, #0x800
	mla r2, r9, r0, r2
	adc r0, r2, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r0, r6, r1
	str r0, [r4]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Keeps (x, z) from crossing the wall that goes from (wallX1, wallZ1) to (wallX2, wallZ2).
// When it is past the wall, the closest point on it is written to 'outX' and 'outZ', and TRUE is returned.
NONMATCH_FUNC BOOL CheckWallCollision2D(fx32 x, fx32 z, fx32 *outX, fx32 *outZ, fx32 wallX1, fx32 wallZ1, fx32 wallX2, fx32 wallZ2)
{
#ifdef NON_MATCHING
    fx32 side = MultiplyFX(wallZ2 - wallZ1, x - wallX1) - MultiplyFX(wallX2 - wallX1, z - wallZ1);
    if (side <= 0)
        return FALSE;

    GetClosestPointOnLine(wallX2, wallZ2, wallX1, wallZ1, x, z, outX, outZ);
    return TRUE;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	sub sp, sp, #0x10
	ldr r7, [sp, #0x30]
	ldr r8, [sp, #0x34]
	ldr r9, [sp, #0x3c]
	sub r4, r0, r7
	sub r5, r9, r8
	smull r4, r10, r5, r4
	adds ip, r4, #0x800
	ldr lr, [sp, #0x38]
	sub r5, r1, r8
	sub r4, lr, r7
	smull r6, r5, r4, r5
	adc r10, r10, #0
	adds r4, r6, #0x800
	mov r6, ip, lsr #0xc
	adc r5, r5, #0
	mov r4, r4, lsr #0xc
	orr r6, r6, r10, lsl #20
	orr r4, r4, r5, lsl #20
	sub r4, r6, r4
	cmp r4, #0
	mov r4, #0
	addle sp, sp, #0x10
	movle r0, r4
	ldmleia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
	stmia sp, {r0, r1, r2, r3}
	mov r0, lr
	mov r1, r9
	mov r2, r7
	mov r3, r8
	bl GetClosestPointOnLine
	mov r0, #1
	add sp, sp, #0x10
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Linear interpolation of the x and y of a vector. z is left as it was.
NONMATCH_FUNC void LerpVectorXY(VecFx32 *dest, VecFx32 *start, VecFx32 *end, fx32 percent)
{
#ifdef NON_MATCHING
    dest->x = start->x + MultiplyFX(end->x - start->x, percent);
    dest->y = start->y + MultiplyFX(end->y - start->y, percent);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r5, [r1, #0]
	ldr ip, [r2]
	sub ip, ip, r5
	smull r4, lr, ip, r3
	adds ip, r4, #0x800
	adc r4, lr, #0
	mov ip, ip, lsr #0xc
	orr ip, ip, r4, lsl #20
	add r4, r5, ip
	str r4, [r0]
	ldr ip, [r1, #4]
	ldr r1, [r2, #4]
	sub r1, r1, ip
	smull r3, r2, r1, r3
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	add r1, ip, r2
	str r1, [r0, #4]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// The value 'progress' steps into a move of 'duration' steps from 'start' to 'end'.
// 'curve' is how the move starts: INTERPOLATE_ACCELERATE, INTERPOLATE_LINEAR, INTERPOLATE_DECELERATE, or between.
NONMATCH_FUNC fx32 InterpolateEased(fx32 start, fx32 end, s32 duration, s32 progress, fx32 curve)
{
#ifdef NON_MATCHING
    fx32 range = end - start;

    if (curve == INTERPOLATE_LINEAR)
        return start + FX_DivS32(range * progress, duration);

    fx32 percent = FX_Div(FX32_FROM_WHOLE(progress), FX32_FROM_WHOLE(duration));

    fx32 eased;
    if (curve == INTERPOLATE_ACCELERATE)
        eased = SquaredFX(percent);
    else if (curve == INTERPOLATE_DECELERATE)
        eased = 2 * percent - SquaredFX(percent);
    else
        eased = MultiplyFX(percent, curve) + MultiplyFX(SquaredFX(percent), INTERPOLATE_LINEAR - curve);

    return start + FX32_TO_WHOLE(range * eased);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r5, [sp, #0x10]
	mov r6, r0
	cmp r5, #0x1000
	sub r4, r1, r6
	bne _02051560
	mul r0, r4, r3
	mov r1, r2
	bl FX_DivS32
	add r0, r6, r0
	ldmia sp!, {r4, r5, r6, pc}
_02051560:
	mov r0, r3, lsl #0xc
	mov r1, r2, lsl #0xc
	bl FX_Div
	cmp r5, #0
	bne _0205158C
	smull r2, r1, r0, r0
	adds r2, r2, #0x800
	adc r0, r1, #0
	mov r1, r2, lsr #0xc
	orr r1, r1, r0, lsl #20
	b _020515F4
_0205158C:
	cmp r5, #0x2000
	bne _020515B0
	smull r2, r1, r0, r0
	adds r2, r2, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	rsb r1, r2, r0, lsl #1
	b _020515F4
_020515B0:
	smull r1, r3, r0, r5
	adds ip, r1, #0x800
	smull r2, r1, r0, r0
	adc r0, r3, #0
	adds r2, r2, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	mov ip, ip, lsr #0xc
	orr r2, r2, r1, lsl #20
	rsb r1, r5, #0x1000
	smull r3, r1, r2, r1
	adds r2, r3, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr ip, ip, r0, lsl #20
	orr r2, r2, r1, lsl #20
	add r1, ip, r2
_020515F4:
	mul r0, r4, r1
	add r0, r6, r0, asr #12
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// The step of a linear move of 'duration' steps that has the value a move with 'curve' has at 'progress'.
NONMATCH_FUNC s32 GetEasedProgress(s32 duration, s32 progress, fx32 curve)
{
#ifdef NON_MATCHING
    if (curve == INTERPOLATE_LINEAR)
        return progress;

    fx32 percent = FX_Div(FX32_FROM_WHOLE(progress), FX32_FROM_WHOLE(duration));

    fx32 eased;
    if (curve == INTERPOLATE_ACCELERATE)
        eased = SquaredFX(percent);
    else if (curve == INTERPOLATE_DECELERATE)
        eased = 2 * percent - SquaredFX(percent);
    else
        eased = MultiplyFX(percent, curve) + MultiplyFX(SquaredFX(percent), INTERPOLATE_LINEAR - curve);

    return FX32_TO_WHOLE(duration * eased);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r2
	mov r5, r0
	cmp r4, #0x1000
	moveq r0, r1
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r1, lsl #0xc
	mov r1, r5, lsl #0xc
	bl FX_Div
	cmp r4, #0
	bne _02051644
	smull r2, r1, r0, r0
	adds r2, r2, #0x800
	adc r0, r1, #0
	mov r1, r2, lsr #0xc
	orr r1, r1, r0, lsl #20
	b _020516AC
_02051644:
	cmp r4, #0x2000
	bne _02051668
	smull r2, r1, r0, r0
	adds r2, r2, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	rsb r1, r2, r0, lsl #1
	b _020516AC
_02051668:
	smull r1, r3, r0, r4
	adds ip, r1, #0x800
	smull r2, r1, r0, r0
	adc r3, r3, #0
	adds r2, r2, #0x800
	adc r0, r1, #0
	mov r1, r2, lsr #0xc
	mov ip, ip, lsr #0xc
	orr r1, r1, r0, lsl #20
	rsb r0, r4, #0x1000
	smull r2, r0, r1, r0
	adds r1, r2, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr ip, ip, r3, lsl #20
	orr r1, r1, r0, lsl #20
	add r1, ip, r1
_020516AC:
	mul r0, r5, r1
	mov r0, r0, asr #0xc
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// The value 'progress' steps into a linear move of 'duration' steps from 'start' to 'end'.
NONMATCH_FUNC fx32 InterpolateLinear(fx32 start, fx32 end, s32 duration, s32 progress)
{
#ifdef NON_MATCHING
    fx32 range = end - start;

    if (progress == 0)
        return start;

    if (progress != duration)
        end = start + FX_DivS32(range * progress, duration);

    return end;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	cmp r3, #0
	sub ip, r1, r4
	ldmeqia sp!, {r4, pc}
	cmp r3, r2
	beq _020516E4
	mul r0, ip, r3
	mov r1, r2
	bl FX_DivS32
	add r1, r4, r0
_020516E4:
	mov r0, r1
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// One channel of InterpolateColor, kept in the range a channel has.
RUSH_INLINE s32 InterpolateColorChannel(s32 start, s32 end, s32 duration, s32 progress)
{
    s32 value = start + FX_DivS32(progress * (end - start), duration);
    return MTM_MATH_CLIP_3(value, 0, COLOR_CHANNEL_MAX);
}

// The color 'progress' steps into a fade of 'duration' steps from 'start' to 'end'.
NONMATCH_FUNC GXRgb InterpolateColor(GXRgb start, GXRgb end, s32 duration, s32 progress)
{
#ifdef NON_MATCHING
    s32 r = InterpolateColorChannel((start & GX_RGB_R_MASK) >> GX_RGB_R_SHIFT, (end & GX_RGB_R_MASK) >> GX_RGB_R_SHIFT, duration, progress);
    s32 g = InterpolateColorChannel((start & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT, (end & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT, duration, progress);
    s32 b = InterpolateColorChannel((start & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT, (end & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT, duration, progress);

    // the alpha bit stays as 'start' has it
    return (start & ~(GX_RGB_R_MASK | GX_RGB_G_MASK | GX_RGB_B_MASK)) | GX_RGB(r, g, b);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #4
	strh r1, [sp]
	strh r0, [sp, #2]
	ldrh r0, [sp]
	ldrh r1, [sp, #2]
	mov r4, r3
	mov r0, r0, lsl #0x1b
	mov r6, r1, lsl #0x1b
	mov r0, r0, lsr #0x1b
	sub r0, r0, r6, lsr #27
	mul r0, r4, r0
	mov r5, r2
	mov r1, r5
	bl FX_DivS32
	adds r0, r0, r6, lsr #27
	movmi r0, #0
	bmi _0205173C
	cmp r0, #0x1f
	movgt r0, #0x1f
_0205173C:
	ldrh r1, [sp, #2]
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bic r1, r1, #0x1f
	and r0, r0, #0x1f
	orr r0, r1, r0
	strh r0, [sp, #2]
	ldrh r0, [sp]
	ldrh r2, [sp, #2]
	mov r1, r5
	mov r0, r0, lsl #0x16
	mov r6, r2, lsl #0x16
	mov r0, r0, lsr #0x1b
	sub r0, r0, r6, lsr #27
	mul r0, r4, r0
	bl FX_DivS32
	adds r0, r0, r6, lsr #27
	movmi r0, #0
	bmi _02051790
	cmp r0, #0x1f
	movgt r0, #0x1f
_02051790:
	ldrh r1, [sp, #2]
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bic r1, r1, #0x3e0
	mov r0, r0, lsl #0x1b
	orr r0, r1, r0, lsr #22
	strh r0, [sp, #2]
	ldrh r0, [sp]
	ldrh r2, [sp, #2]
	mov r1, r5
	mov r0, r0, lsl #0x11
	mov r5, r2, lsl #0x11
	mov r0, r0, lsr #0x1b
	sub r0, r0, r5, lsr #27
	mul r0, r4, r0
	bl FX_DivS32
	adds r0, r0, r5, lsr #27
	movmi r0, #0
	bmi _020517E4
	cmp r0, #0x1f
	movgt r0, #0x1f
_020517E4:
	ldrh r1, [sp, #2]
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bic r1, r1, #0x7c00
	mov r0, r0, lsl #0x1b
	orr r0, r1, r0, lsr #17
	strh r0, [sp, #2]
	ldrh r0, [sp, #2]
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}
