#include <menu/vsMenu.h>

// --------------------
// FUNCTIONS
// --------------------

// Chooses the planes shown on the top screen.
NONMATCH_FUNC void VSMenuBackground__UpdateMain(u32 planes)
{
#ifdef NON_MATCHING
    GX_SetVisiblePlane(planes);
#else
    // clang-format off
	mov r2, #0x4000000
	ldr r1, [r2, #0]
	bic r1, r1, #0x1f00
	orr r0, r1, r0, lsl #8
	str r0, [r2]
	bx lr
// clang-format on
#endif
}

// Chooses the planes shown on the bottom screen.
NONMATCH_FUNC void VSMenuBackground__UpdateSub(u32 planes)
{
#ifdef NON_MATCHING
    GXS_SetVisiblePlane(planes);
#else
    // clang-format off
	ldr r2, =0x04001000
	ldr r1, [r2, #0]
	bic r1, r1, #0x1f00
	orr r0, r1, r0, lsl #8
	str r0, [r2]
	bx lr
// clang-format on
#endif
}
