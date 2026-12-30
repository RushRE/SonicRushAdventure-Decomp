#ifndef RUSH_FONTRECT_H
#define RUSH_FONTRECT_H

#include <global.h>

#ifdef __cplusplus
extern "C"
{
#endif

// --------------------
// STRUCTS
// --------------------

// The part of a text's pixels that has changed. It is empty unless left < right and top < bottom
typedef struct FontRect_
{
    u16 left;
    u16 top;
    u16 right;
    u16 bottom;
} FontRect;

// --------------------
// FUNCTIONS
// --------------------

void FontRect__Init(FontRect *work);
void FontRect__Union(FontRect *lhs, FontRect *rhs, FontRect *result);
BOOL FontRect__IsEmpty(FontRect *work);

#ifdef __cplusplus
}
#endif

#endif // RUSH_FONTRECT_H
