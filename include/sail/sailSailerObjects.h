#ifndef RUSH_SAILSAILEROBJECTS_H
#define RUSH_SAILSAILEROBJECTS_H

#include <sail/sailCommonObjects.h>
#include <sail/sailEventManager.h>

// --------------------
// FUNCTIONS
// --------------------

StageTask *SailSailerBird__Create(SailEventManagerObject *mapObject);
StageTask *SailSailerBoat03__Create(SailEventManagerObject *mapObject);
StageTask *SailSailerBoat02__Create(SailEventManagerObject *mapObject);
StageTask *SailSailerBigBob01__Create(SailEventManagerObject *mapObject);
StageTask *SailSailerBigBob02__Create(SailEventManagerObject *mapObject);
StageTask *SailSailerCruiser__Create(SailEventManagerObject *mapObject);
StageTask *SailSailerBoat01__Create(SailEventManagerObject *mapObject);
StageTask *SailSailerBoat02_2__Create(SailEventManagerObject *mapObject);
StageTask *SailSailerCruiser02__Create(SailEventManagerObject *mapObject);
StageTask *SailShell3__Create(StageTask *parent, VecFx32 *position, fx32 speed, u16 angle, u16 loft);
StageTask *SailBomber3__Create(StageTask *parent, VecFx32 *position);
StageTask *SailTorpedo__Create(StageTask *parent, VecFx32 *position, u16 angle, fx32 speed);
StageTask *SailTorpedo2__Create(StageTask *parent, VecFx32 *position, VecFx32 *target, s32 speed);
StageTask *SailMissile__Create(StageTask *parent, VecFx32 *position, fx32 offset, s32 delay);
StageTask *SailTorpedo3__Create(StageTask *parent, VecFx32 *position);

#endif // RUSH_SAILSAILEROBJECTS_H
