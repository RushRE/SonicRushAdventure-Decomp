// Sonic Rush Adventure equivalence check: what GCC needs to read this project's headers.
// Included before every file when the check compiles the C (tools/equiv/compile.py); the project's
// own build never sees it.
//
// Version 0.1, 30-12-2026. Author: Sebastian Toyos.
#ifndef EQUIV_GCC_PREFIX_H
#define EQUIV_GCC_PREFIX_H

// mwcc finds these without being asked: its headers include one another.
#include <stdlib.h>
#include <time.h>

// mwcc's storage attributes, which don't change what a function does.
#define __declspec(attribute)

// nitro/types.h only defines it for mwcc (SDK_CW), which stays undefined: the project keeps standard C
// beside what only mwcc takes.
#define ATTRIBUTE_ALIGN(num) __attribute__((aligned(num)))

// The ARM9's CLZ gives 32 for 0 (ARM DDI 0100E, A4.1.12); __builtin_clz leaves that case undefined, so
// the instruction itself is used, as the SDK's inline version does.
static inline unsigned long equiv_count_leading_zeros(unsigned long value)
{
    unsigned long count;
    __asm__("clz %0, %1" : "=r"(count) : "r"(value));
    return count;
}
#define PLATFORM_INTRINSIC_FUNCTION_BIT_CLZ32(value) equiv_count_leading_zeros(value)

#endif // EQUIV_GCC_PREFIX_H
