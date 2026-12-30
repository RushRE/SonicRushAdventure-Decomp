#ifndef RUSH_TIMEATTACKLEADERBOARDSMENU_H
#define RUSH_TIMEATTACKLEADERBOARDSMENU_H

#include <global.h>
#include <game/system/task.h>
#include <menu/timeAttackRecordsMenu.h>

#ifdef __cplusplus
extern "C"
{
#endif

// The leaderboards of the Time Attack: the best times of the players of Nintendo Wi-Fi Connection.

// --------------------
// CONSTANTS
// --------------------

#define TIMEATTACKLEADERBOARDSMENU_NONE 0xFFFF

// --------------------
// STRUCTS
// --------------------

typedef struct TimeAttackLeaderboardsMenuAssets_
{
    Task *task;
    u16 leaderboard; // the one to download when the menu ends, or TIMEATTACKLEADERBOARDSMENU_NONE
    u16 firstPage;   // the one it opens with, or TIMEATTACKLEADERBOARDSMENU_NONE
    void *archive;
    void *sprStages;
    TimeAttackRecordsMenuAssets *owner; // whose files it uses, or NULL if they are its own
} TimeAttackLeaderboardsMenuAssets;

// --------------------
// FUNCTIONS
// --------------------

NOT_DECOMPILED void TimeAttackLeaderboardsMenu__LoadAssets(TimeAttackLeaderboardsMenuAssets *assets, TimeAttackRecordsMenuAssets *owner);
NOT_DECOMPILED void TimeAttackLeaderboardsMenu__ReleaseAssets(TimeAttackLeaderboardsMenuAssets *assets);
NOT_DECOMPILED void TimeAttackLeaderboardsMenu__SetFirstPage(TimeAttackLeaderboardsMenuAssets *assets, s32 leaderboard);
NOT_DECOMPILED void TimeAttackLeaderboardsMenu__Create(TimeAttackLeaderboardsMenuAssets *assets, BOOL connected);
NOT_DECOMPILED BOOL TimeAttackLeaderboardsMenu__IsFinished(TimeAttackLeaderboardsMenuAssets *assets);
NOT_DECOMPILED u16 TimeAttackLeaderboardsMenu__GetLeaderboard(TimeAttackLeaderboardsMenuAssets *assets);

#ifdef __cplusplus
}
#endif

#endif // RUSH_TIMEATTACKLEADERBOARDSMENU_H
