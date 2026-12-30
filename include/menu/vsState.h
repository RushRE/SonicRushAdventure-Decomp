#ifndef RUSH_VSSTATE_H
#define RUSH_VSSTATE_H

#include <game/text/fontFile.h>
#include <game/util/tweenTask.h>

#ifdef __cplusplus
extern "C"
{
#endif

// The part of the versus screens that shows both players: a plate for each, with its name (and score) and a tab
// under it that tells what the player is doing. It is used by the connection screen, the lobby and the versus
// results, in the local wireless versus and in the online one.

// --------------------
// CONSTANTS
// --------------------

// flags of VSState__AllocAssets, VSState__LoadAssets, VSState__InitSprites and VSState__Close
#define VSSTATE_FLAG_NO_NUMBERS        (1 << 0)  // set: online play (vsStageClear, network 2), which shows the scores
#define VSSTATE_FLAG_NO_OPEN_ANIM      (1 << 1)
#define VSSTATE_FLAG_NO_CLOSE_ANIM     (1 << 2)
#define VSSTATE_FLAG_USE_SYSTEM_HEAP   (1 << 30) // kept from VSState__LoadAssets

// --------------------
// ENUMS
// --------------------

// what the tab under a player's plate shows (VSState__SetPlayerStatus). The texts and pictures are those of
// dmwl_state.bac: which is which is only known by their animations
enum VSStateStatus_
{
    VSSTATE_STATUS_HIDDEN,
    VSSTATE_STATUS_TEXT_0,
    VSSTATE_STATUS_TEXT_1,
    VSSTATE_STATUS_TEXT_2,
    VSSTATE_STATUS_TEXT_3,
    VSSTATE_STATUS_TEXT_5,
    VSSTATE_STATUS_TEXT_4,
    VSSTATE_STATUS_CHOICE_14,     // picture 14, label 'value + 4'
    VSSTATE_STATUS_CHOICE_BY_16,  // picture 'value + 16'
    VSSTATE_STATUS_CHOICE_2,      // picture 2, label 'value + 4'
    VSSTATE_STATUS_CHOICE_3,      // picture 3, label 'value + 4'
    VSSTATE_STATUS_TEXT_6,
    VSSTATE_STATUS_CHOICE_BY_25,  // picture 'value + 25'
};

// what a VSStateCallback is told
enum VSStateEvent_
{
    VSSTATE_EVENT_OPEN_STARTED,
    VSSTATE_EVENT_OPENED,
    VSSTATE_EVENT_CLOSE_STARTED,
    VSSTATE_EVENT_CLOSED,
};

// --------------------
// TYPES
// --------------------

struct VSState_;
typedef void (*VSStateCallback)(u32 event, struct VSState_ *work, void *context);

// --------------------
// FUNCTIONS
// --------------------

void VSState__AllocAssets(u32 flags);
void VSState__LoadAssets(u32 flags, u32 useEngineB, u32 oamPriority, u32 oamOrder);
void VSState__InitSprites(u32 flags);
void VSState__Close(u32 flags);
void VSState__ReleaseAssets(void);
BOOL VSState__NotLoaded(void);
void VSState__ProcessAnimations(void);
void VSState__Draw(void);
void VSState__SetCallback(VSStateCallback callback, void *context);
void VSState__InitText(FontFile *font, u32 bgID, u32 paletteRow, u32 vramPos);
void VSState__DrawPlayerInfo(u32 slot, const char16 *name, u32 score);
void VSState__SetPlayerInfo(u8 slot, u32 score);
void VSState__SetPlayerInfoEx(u8 slot, const char16 *name, u16 nameLength, u32 score);
void VSState__SetPlayerMark(u32 slot, BOOL marked);
void VSState__SetPlayerStatus(u32 slot, u32 status, u32 value);
u32 VSState__GetFlags(void);

#ifdef __cplusplus
}
#endif

#endif // !RUSH_VSSTATE_H
