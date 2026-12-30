#ifndef RUSH_SAILJETRACEHUD_H
#define RUSH_SAILJETRACEHUD_H

#include <stage/stageTask.h>
#include <game/graphics/sprite.h>

// --------------------
// CONSTANTS
// --------------------

#define SAILJETRACEHUD_EMERALD_COUNT 7
#define SAILJETRACEHUD_COLOR_COUNT   16

// --------------------
// ENUMS
// --------------------

enum SailChallengeHUDFlag_
{
    SAILCHALLENGEHUD_FLAG_SLIDE_IN = 1 << 0,
};

enum SailJetRaceGoalHUDFlag_
{
    SAILJETRACEGOALHUD_FLAG_FINISH         = 1 << 0, // the race's last line, not a checkpoint
    SAILJETRACEGOALHUD_FLAG_PLAYER_PASSED  = 1 << 1,
    SAILJETRACEGOALHUD_FLAG_RIVAL_TIME_UP  = 1 << 2,
    SAILJETRACEGOALHUD_FLAG_PLAYER_SHOWN   = 1 << 3, // the player's time has been put on the screen
};

// --------------------
// STRUCTS
// --------------------

// The part of the screen's display a challenge keeps: the top screen's gauge and, against a rival, the emeralds and
// places.
typedef struct SailChallengeHUD_
{
    u32 timer;
    u16 flags;
    GXRgb palette1[SAILJETRACEHUD_COLOR_COUNT];
    GXRgb palette2[SAILJETRACEHUD_COLOR_COUNT];
    GXRgb paletteBlend[SAILJETRACEHUD_COLOR_COUNT];
    GXRgb emeraldDark[SAILJETRACEHUD_EMERALD_COUNT][SAILJETRACEHUD_COLOR_COUNT];
    GXRgb emeraldLight[SAILJETRACEHUD_EMERALD_COUNT][SAILJETRACEHUD_COLOR_COUNT];
    fx32 slide;
    AnimatorSprite aniEmeralds[SAILJETRACEHUD_EMERALD_COUNT];
    AnimatorSprite aniPrize;
    AnimatorSprite aniGauge;
    AnimatorSprite aniRivalFrame;
    AnimatorSprite aniPlace;
    AnimatorSprite aniExtra;
} SailChallengeHUD;

// Where, along the voyage, a checkpoint of a race is.
typedef struct SailJetRaceGoalHUD_
{
    fx32 position;
    fx32 markerPosition;
} SailJetRaceGoalHUD;

typedef struct SailJetRaceCheckpointHUD_
{
    GXRgb palette[SAILJETRACEHUD_COLOR_COUNT];
    GXRgb paletteFlash[SAILJETRACEHUD_COLOR_COUNT];
} SailJetRaceCheckpointHUD;

// --------------------
// FUNCTIONS
// --------------------

void SailChallengeHUD__Create(void);
void SailJetRaceGoalHUD__Create(s32 markerSegment, s32 goalSegment, BOOL isFinish);
void SailJetRaceProgressMarkerHUD__Create(BOOL isRival, BOOL isRival2);
void SailJetRaceOpponentWarningHUD__Create(StageTask *player);

#endif // RUSH_SAILJETRACEHUD_H
