#ifndef RUSH_SAILJETOBJECTS_H
#define RUSH_SAILJETOBJECTS_H

#include <sail/sailCommonObjects.h>
#include <sail/sailEventManager.h>

// --------------------
// FUNCTIONS
// --------------------

StageTask *EffectSailTrick3__Create(StageTask *parent, u16 trick);
StageTask *SailJetJumpRamp__Create(SailEventManagerObject *mapObject);
StageTask *SailJetCreateDashPanel(SailEventManagerObject *mapObject);
StageTask *SailJetBob__Create(SailEventManagerObject *mapObject);
StageTask *SailJetShark__Create(SailEventManagerObject *mapObject);
StageTask *SailJetBird__Create(SailEventManagerObject *mapObject);
void EffectSailFlash__CreateFromJohnny(StageTask *johnny);

#endif // RUSH_SAILJETOBJECTS_H
