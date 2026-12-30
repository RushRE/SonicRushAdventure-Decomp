#ifndef RUSH_SAILHOVEROBJECTS_H
#define RUSH_SAILHOVEROBJECTS_H

#include <sail/sailCommonObjects.h>
#include <sail/sailEventManager.h>

// --------------------
// FUNCTIONS
// --------------------

u8 SailHover_GetShotDelay(u16 index);
void SailHover_Attack(StageTask *work, s32 timer);
StageTask *SailHoverEnemyHover1__Create(SailEventManagerObject *mapObject);
StageTask *SailHoverEnemyHover2__Create(SailEventManagerObject *mapObject);
StageTask *SailHoverBoat02__Create(SailEventManagerObject *mapObject);
StageTask *SailHoverBoat01__Create(SailEventManagerObject *mapObject);
StageTask *SailHoverBob__Create(SailEventManagerObject *mapObject);
StageTask *SailHoverBobBird__Create(SailEventManagerObject *mapObject);

#endif // RUSH_SAILHOVEROBJECTS_H
