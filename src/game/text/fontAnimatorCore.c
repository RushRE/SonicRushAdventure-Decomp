#include <game/text/fontAnimatorCore.h>

// --------------------
// FUNCTIONS
// --------------------

// Called with the font that is about to be used. Nothing is done with it.
NONMATCH_FUNC BOOL FontAnimatorCore__OnFontLoaded(FontWindow *font)
{
#ifdef NON_MATCHING
    return FALSE;
#else
    // clang-format off
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Called with the font that stops being used. Nothing is done with it.
NONMATCH_FUNC BOOL FontAnimatorCore__OnFontReleased(FontWindow *font)
{
#ifdef NON_MATCHING
    return FALSE;
#else
    // clang-format off
	mov r0, #0
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimatorCore__Init(FontAnimatorCore *work)
{
#ifdef NON_MATCHING
    work->type = 0;
    work->font = NULL;
#else
    // clang-format off
	mov r1, #0
	str r1, [r0]
	str r1, [r0, #4]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimatorCore__LoadFont(FontAnimatorCore *work, FontWindow *font)
{
#ifdef NON_MATCHING
    work->type = 0;
    work->font = font;

    FontAnimatorCore__OnFontLoaded(font);
#else
    // clang-format off
	mov r2, #0
	str r2, [r0]
	str r1, [r0, #4]
	ldr ip, =FontAnimatorCore__OnFontLoaded
	mov r0, r1
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void FontAnimatorCore__Release(FontAnimatorCore *work)
{
#ifdef NON_MATCHING
    if (work->font != NULL)
        FontAnimatorCore__OnFontReleased(work->font);

    FontAnimatorCore__Init(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _0205843C
	bl FontAnimatorCore__OnFontReleased
_0205843C:
	mov r0, r4
	bl FontAnimatorCore__Init
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}
