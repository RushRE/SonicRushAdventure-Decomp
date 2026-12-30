#ifndef RUSH_SAILSUBOBJECTS_H
#define RUSH_SAILSUBOBJECTS_H

#include <sail/sailCommonObjects.h>
#include <sail/sailEventManager.h>

// --------------------
// STRUCTS
// --------------------

// What a submarine course's collision check reads: a circle in the world.
typedef struct SailSubHitCircle_
{
    fx32 radius;
    VecFx32 position;
} SailSubHitCircle;

// The ring that closes on an enemy, to be touched in time.
typedef struct SailSubTargetHUD_
{
    SailSubHitCircle circle;
    s32 time;        // frames until the ring has closed
    s32 closeTimer;  // frames since it was broken off
    s32 beatTimer;   // frames a beat's animation has lasted
    fx32 animSpeed;  // of the rings that are touched to a beat
    u16 lastFrame;
} SailSubTargetHUD;

// --------------------
// FUNCTIONS
// --------------------

StageTask *SailSubTargetHUD__Create(StageTask *enemy, s32 time, u32 animSpeed);
StageTask *SailUnknown2180190__Create(StageTask *player);
StageTask *SailSubTargetLockOnHUD__Create(StageTask *enemy, s32 time);
StageTask *SailSubTouchPrompt__Create(StageTask *targetHUD);
StageTask *SailSubArrowHUD__Create(StageTask *targetHUD, BOOL far);
StageTask *SailSubTargetLockOnHUD2__Create(StageTask *targetHUD);
StageTask *SailSubTorpedo1__Create(StageTask *player, StageTask *target);
StageTask *SailSubTorpedo2__Create(StageTask *enemy, StageTask *target, const VecFx32 *offset);
StageTask *SailSubBoat02__Create(SailEventManagerObject *mapObject);
StageTask *SailSubDepth__Create(SailEventManagerObject *mapObject);
StageTask *SailSubMine__Create(SailEventManagerObject *mapObject);
StageTask *SailSubMine2__Create(SailEventManagerObject *mapObject);
StageTask *SailSubShark__Create(SailEventManagerObject *mapObject);
StageTask *SailSubItem__Create(SailEventManagerObject *mapObject);

#endif // RUSH_SAILSUBOBJECTS_H
