#ifndef RUSH_VSCHARACTERSELECTMENU_H
#define RUSH_VSCHARACTERSELECTMENU_H

#include <global.h>

#ifdef __cplusplus
extern "C"
{
#endif

// The screen of the versus lobby where the two players choose their characters: Sonic for one, Blaze for the other.

// --------------------
// ENUMS
// --------------------

enum VSCharacterSelectStatus_
{
    VSCHARACTERSELECT_STATUS_NONE,
    VSCHARACTERSELECT_STATUS_ACTIVE,
    VSCHARACTERSELECT_STATUS_CLOSED, // on its own
    VSCHARACTERSELECT_STATUS_UNUSED,
    VSCHARACTERSELECT_STATUS_ABORTED, // the match was called off
};
typedef s32 VSCharacterSelectStatus;

// --------------------
// FUNCTIONS
// --------------------

void VSCharacterSelect__Alloc(void);
void VSCharacterSelect__Free(void);
void VSCharacterSelect__Create(void);
void VSCharacterSelect__Abort(void);
BOOL VSCharacterSelect__IsFinished(void);

#ifdef __cplusplus
}
#endif

#endif // !RUSH_VSCHARACTERSELECTMENU_H
