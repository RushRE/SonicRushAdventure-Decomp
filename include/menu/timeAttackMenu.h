#ifndef RUSH_TIMEATTACKMENU_H
#define RUSH_TIMEATTACKMENU_H

#include <game/input/touchField.h>
#include <game/text/fontWindow.h>
#include <game/util/confirmDialog.h>

#ifdef __cplusplus
extern "C"
{
#endif

// The Time Attack menu, which opens the others: the character, the stage, the records and the leaderboards.
// What it lends to them is here.

// --------------------
// TYPES
// --------------------

typedef void (*TimeAttackMenuBackCallback)(void *context);

// --------------------
// FUNCTIONS
// --------------------

void TimeAttackMenu__Create(void);
FontWindow *TimeAttackMenu__GetFontWindow(void);
void *TimeAttackMenu__GetMessages(void);
void TimeAttackMenu__SetBackButtonCallback(TimeAttackMenuBackCallback callback, void *context);
TouchAreaResponseFlags TimeAttackMenu__GetBackButtonFlags(void);
ConfirmDialog *TimeAttackMenu__GetConfirmDialog(void);
void TimeAttackMenu__RestoreDisplay(void);

#ifdef __cplusplus
}
#endif

#endif // RUSH_TIMEATTACKMENU_H
