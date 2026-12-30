#ifndef RUSH_VSSTAGESELECTMENU_H
#define RUSH_VSSTAGESELECTMENU_H

#include <global.h>

#ifdef __cplusplus
extern "C"
{
#endif

// The screen of the versus lobby to choose the stage of a race or of a ring battle, and the start of its loading. The
// host chooses, or it is chosen at random; the guest sees what was chosen.

// --------------------
// ENUMS
// --------------------

enum VSStageSelectMenuFlags_
{
    VSSTAGESELECTMENU_FLAG_NONE   = 0,
    VSSTAGESELECTMENU_FLAG_GUEST  = 1 << 0, // the other player chooses
    VSSTAGESELECTMENU_FLAG_RANDOM = 1 << 1, // the stage is chosen at random
};
typedef u32 VSStageSelectMenuFlags;

enum VSStageSelectMenuStatus_
{
    VSSTAGESELECTMENU_STATUS_NONE,
    VSSTAGESELECTMENU_STATUS_ACTIVE,
    VSSTAGESELECTMENU_STATUS_CLOSED, // on its own: with a stage, or back
    VSSTAGESELECTMENU_STATUS_UNUSED,
    VSSTAGESELECTMENU_STATUS_ABORTED, // the match was called off
};
typedef s32 VSStageSelectMenuStatus;

// --------------------
// FUNCTIONS
// --------------------

void VSStageSelectMenu__Alloc(void);
void VSStageSelectMenu__Release(void);
void VSStageSelectMenu__Create(VSStageSelectMenuFlags flags);
void VSStageSelectMenu__Abort(void);
BOOL VSStageSelectMenu__IsFinished(void);
VSStageSelectMenuStatus VSStageSelectMenu__GetStatus(void);
void VSStageSelectMenu__ReleaseStageAssets(void);

#ifdef __cplusplus
}
#endif

#endif // !RUSH_VSSTAGESELECTMENU_H
