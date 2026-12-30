#include <game/text/fontRect.h>

// --------------------
// FUNCTIONS
// --------------------

NONMATCH_FUNC void FontRect__Init(FontRect *work)
{
#ifdef NON_MATCHING
    MI_CpuClear16(work, sizeof(*work));
#else
    // clang-format off
	ldr ip, =MIi_CpuClear16
	mov r1, r0
	mov r0, #0
	mov r2, #8
	bx ip
// clang-format on
#endif
}

// Writes to 'result' the smallest rect that holds both. Either one can be NULL or empty, and then it doesn't count.
NONMATCH_FUNC void FontRect__Union(FontRect *lhs, FontRect *rhs, FontRect *result)
{
#ifdef NON_MATCHING
    FontRect both;

    if (lhs != NULL && !FontRect__IsEmpty(lhs))
    {
        if (rhs != NULL && !FontRect__IsEmpty(rhs))
        {
            both.left   = MATH_MIN(lhs->left, rhs->left);
            both.top    = MATH_MIN(lhs->top, rhs->top);
            both.right  = MATH_MAX(lhs->right, rhs->right);
            both.bottom = MATH_MAX(lhs->bottom, rhs->bottom);
        }
        else
        {
            MI_CpuCopy16(lhs, &both, sizeof(both));
        }
    }
    else if (rhs != NULL && !FontRect__IsEmpty(rhs))
    {
        MI_CpuCopy16(rhs, &both, sizeof(both));
    }
    else
    {
        FontRect__Init(&both);
    }

    MI_CpuCopy16(&both, result, sizeof(both));
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	movs r6, r0
	mov r5, r1
	mov r4, r2
	beq _02059714
	bl FontRect__IsEmpty
	cmp r0, #0
	bne _02059714
	cmp r5, #0
	beq _02059700
	mov r0, r5
	bl FontRect__IsEmpty
	cmp r0, #0
	bne _02059700
	ldrh r1, [r5, #0]
	ldrh r0, [r6, #0]
	cmp r0, r1
	strloh r0, [sp]
	strhsh r1, [sp]
	ldrh r1, [r5, #2]
	ldrh r0, [r6, #2]
	cmp r0, r1
	strloh r0, [sp, #2]
	strhsh r1, [sp, #2]
	ldrh r1, [r5, #4]
	ldrh r0, [r6, #4]
	cmp r0, r1
	strhih r0, [sp, #4]
	strlsh r1, [sp, #4]
	ldrh r1, [r5, #6]
	ldrh r0, [r6, #6]
	cmp r0, r1
	strhih r0, [sp, #6]
	strlsh r1, [sp, #6]
	b _02059748
_02059700:
	add r1, sp, #0
	mov r0, r6
	mov r2, #8
	bl MIi_CpuCopy16
	b _02059748
_02059714:
	cmp r5, #0
	beq _02059740
	mov r0, r5
	bl FontRect__IsEmpty
	cmp r0, #0
	bne _02059740
	add r1, sp, #0
	mov r0, r5
	mov r2, #8
	bl MIi_CpuCopy16
	b _02059748
_02059740:
	add r0, sp, #0
	bl FontRect__Init
_02059748:
	add r0, sp, #0
	mov r1, r4
	mov r2, #8
	bl MIi_CpuCopy16
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

NONMATCH_FUNC BOOL FontRect__IsEmpty(FontRect *work)
{
#ifdef NON_MATCHING
    return work->left >= work->right || work->top >= work->bottom;
#else
    // clang-format off
	ldrh r2, [r0, #0]
	ldrh r1, [r0, #4]
	cmp r2, r1
	ldrloh r1, [r0, #2]
	ldrloh r0, [r0, #6]
	cmplo r1, r0
	movhs r0, #1
	movlo r0, #0
	bx lr
// clang-format on
#endif
}
