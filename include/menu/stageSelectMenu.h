#ifndef RUSH_STAGESELECTMENU_H
#define RUSH_STAGESELECTMENU_H

#include <global.h>
#include <game/text/fontFile.h>

#ifdef __cplusplus
extern "C"
{
#endif

// The screen to choose a stage: a zone, and one of its acts. The stage goes to gameState.stageID.

// --------------------
// ENUMS
// --------------------

enum StageSelectMenuFlags_
{
    STAGESELECTMENU_FLAG_NONE = 0,

    STAGESELECTMENU_FLAG_FADE_IN                 = 1 << 0,
    STAGESELECTMENU_FLAG_FADE_ENGINE_A_ON_DECIDE = 1 << 1, // with both, or with the two of cancel, the music fades out too
    STAGESELECTMENU_FLAG_FADE_ENGINE_B_ON_DECIDE = 1 << 2,
    STAGESELECTMENU_FLAG_FADE_ENGINE_A_ON_CANCEL = 1 << 3,
    STAGESELECTMENU_FLAG_FADE_ENGINE_B_ON_CANCEL = 1 << 4,
    STAGESELECTMENU_FLAG_REVERSE_FADE_ON_DECIDE  = 1 << 5,
    STAGESELECTMENU_FLAG_REVERSE_FADE_ON_CANCEL  = 1 << 6,
    STAGESELECTMENU_FLAG_TIME_ATTACK             = 1 << 7, // the best times of each stage in the other engine, in place of its score
};
typedef u16 StageSelectMenuFlags;

enum StageSelectMenuSelection_
{
    STAGESELECTMENU_SELECTION_NONE,
    STAGESELECTMENU_SELECTION_DECIDED,
    STAGESELECTMENU_SELECTION_CANCELLED,
    STAGESELECTMENU_SELECTION_DECIDED_TUTORIAL,
};
typedef s32 StageSelectMenuSelection;

enum StageSelectMenuEvent_
{
    STAGESELECTMENU_EVENT_DECIDED,
    STAGESELECTMENU_EVENT_CANCELLED,
    STAGESELECTMENU_EVENT_OPENED,
};
typedef s32 StageSelectMenuEvent;

// --------------------
// STRUCTS
// --------------------

typedef void (*StageSelectMenuCallback)(StageSelectMenuEvent event, s32 unused, void *context);

typedef struct StageSelectMenuAssets_
{
    void *sprMenu;
    void *sprBackButton;
    FontFile font;
    StageSelectMenuSelection selection; // set when the menu ends
    StageSelectMenuCallback callback;
    void *context;
} StageSelectMenuAssets;

// --------------------
// FUNCTIONS
// --------------------

StageSelectMenuAssets *StageSelectMenu__LoadAssets(void);
void StageSelectMenu__ReleaseAssets(StageSelectMenuAssets *assets);
void StageSelectMenu__Create(StageSelectMenuAssets *assets, BOOL useEngineB, StageSelectMenuFlags flags);
BOOL StageSelectMenu__IsFinished(StageSelectMenuAssets *assets);
StageSelectMenuSelection StageSelectMenu__GetSelection(StageSelectMenuAssets *assets);
void StageSelectMenu__SetCallback(StageSelectMenuAssets *assets, StageSelectMenuCallback callback, void *context);
s32 StageSelectMenu__GetStage(void);
u32 StageSelectMenu__GetSpriteSizeFromAnims(void *file, BOOL useEngineB, ...);

#ifdef __cplusplus
}
#endif

#endif // RUSH_STAGESELECTMENU_H
