#ifndef RUSH_TIMEATTACKRECORDSMENU_H
#define RUSH_TIMEATTACKRECORDSMENU_H

#include <global.h>
#include <game/game/gameState.h>
#include <game/system/task.h>

#ifdef __cplusplus
extern "C"
{
#endif

// The best times of each stage, a page for each one. The stages are numbered as in the save data here:
// MenuHelpers__GetStageIDForTimeAttackRecordsMenu gives the StageID.

// --------------------
// CONSTANTS
// --------------------

#define TIMEATTACKRECORDSMENU_NO_LEADERBOARD 0xFFFF

// --------------------
// STRUCTS
// --------------------

typedef struct TimeAttackRecordsMenuAssets_
{
    Task *task;
    u16 leaderboard; // the one to open when the menu ends, or TIMEATTACKRECORDSMENU_NO_LEADERBOARD
    void *archive;
    void *sprStages;
} TimeAttackRecordsMenuAssets;

// --------------------
// VARIABLES
// --------------------

// By the stage's number in the save data. The leaderboards use them too
extern const u8 TimeAttackRecordsMenu__stagePaletteAnims[STAGE_COUNT];
extern const u8 TimeAttackRecordsMenu__stageNameAnims[STAGE_COUNT];
extern const u8 TimeAttackRecordsMenu__stagePictureAnims[STAGE_COUNT];
extern const u8 TimeAttackRecordsMenu__stageActAnims[STAGE_COUNT];

// --------------------
// FUNCTIONS
// --------------------

void TimeAttackRecordsMenu__LoadAssets(TimeAttackRecordsMenuAssets *assets);
void TimeAttackRecordsMenu__ReleaseAssets(TimeAttackRecordsMenuAssets *assets);
void TimeAttackRecordsMenu__Create(TimeAttackRecordsMenuAssets *assets);
BOOL TimeAttackRecordsMenu__IsFinished(TimeAttackRecordsMenuAssets *assets);
u16 TimeAttackRecordsMenu__GetLeaderboard(TimeAttackRecordsMenuAssets *assets);

#ifdef __cplusplus
}
#endif

#endif // RUSH_TIMEATTACKRECORDSMENU_H
