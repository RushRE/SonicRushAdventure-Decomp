#ifndef RUSH_SAILEFFECTS_H
#define RUSH_SAILEFFECTS_H

#include <sail/sailCommonObjects.h>

// --------------------
// FUNCTIONS
// --------------------

StageTask *EffectSailWaterSprayFront__Create(StageTask *parent);
StageTask *EffectSailWaterSprayBack__Create(StageTask *parent);
StageTask *EffectSailSubmarineWater__Create(StageTask *parent);
StageTask *EffectSailSubmarineWater2__Create(StageTask *parent);
StageTask *EffectSailWaterSplash__Create(const VecFx32 *position);
StageTask *EffectSailHit__Create(const VecFx32 *position);
StageTask *EffectSailGuard__Create(const VecFx32 *position);
StageTask *EffectCreateSailBomb(VecFx32 *position);
StageTask *EffectSailBomb2__Create(const VecFx32 *position);
StageTask *EffectSailFire__Create(const VecFx32 *position);
StageTask *EffectSailSmoke__Create(const VecFx32 *position);
void EffectUnknown21614E4__Create(StageTask *parent);
void EffectUnknown2161544__Create(StageTask *parent, VecFx32 *position);
void EffectUnknown21615C8__Create(s32 duration);
void EffectUnknown2161638__Create(StageTask *player);
StageTask *EffectSailBoost__Create(StageTask *parent);
StageTask *EffectSailBoost02__Create(StageTask *parent);
StageTask *EffectSailCircle__Create(StageTask *parent);
StageTask *EffectSailTrick__Create(VecFx32 *position);
StageTask *SailJetHUDCross__Create(VecFx32 *position);
StageTask *EffectSailWaterSplash2__Create(StageTask *parent);
StageTask *EffectSailTrick2__Create(StageTask *parent, u16 type);
StageTask *EffectSailTrick4__Create(StageTask *parent);
StageTask *SailPlayerWeaponBullet__Create(StageTask *parent, VecFx32 *from, VecFx32 *target);
StageTask *EffectSailShell__Create(StageTask *parent, VecFx32 *from, VecFx32 *target);
void SailPlayerWeaponFlame__Func_2162400(VecFx32 *from, VecFx32 *direction, VecFx32 *target);
StageTask *SailPlayerWeaponFlame__Create(StageTask *parent, VecFx32 *from, VecFx32 *target);
StageTask *SailExplosionHazard__Create(VecFx32 *position);
void SailPlayerWeaponTorpedo__Create(StageTask *parent);
StageTask *EffectSailWater08__Create(const VecFx32 *position);
StageTask *EffectSailWater05__Create(const VecFx32 *position);
StageTask *EffectSailWater06__Create(const VecFx32 *position);
StageTask *EffectSailWater07__Create(const VecFx32 *position);
StageTask *EffectSailFlash__Create(const VecFx32 *position);
StageTask *EffectSailFlash2__Create(VecFx32 *position, BOOL right, s32 type);
StageTask *EffectSailBazooka__Create(VecFx32 *position, BOOL right);
void EffectEffectSailBullet2__Create(StageTask *parent, fx32 charge);
StageTask *EffectSailWater09__Create(StageTask *parent);

#endif // RUSH_SAILEFFECTS_H
