#ifndef RUSH_BOSSF_H
#define RUSH_BOSSF_H

#include <stage/gameObject.h>
#include <stage/boss/bossFX.h>
#include <game/graphics/paletteAnimation.h>
#include <game/graphics/swapBuffer3D.h>
#include <game/object/objAction.h>
#include <game/stage/bossHelpers.h>
#include <game/audio/audioSystem.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSSF_ARM_COUNT         2 // the two arms
#define BOSSF_CANNON_COUNT      2 // the two cannons of the body, and of the ship
#define BOSSF_SHOT_SLOTS        4
#define BOSSF_SHIPLIGHT_COUNT   5
#define BOSSF_BODY_PALETTES     8
#define BOSSF_ARM_PALETTES      3
#define BOSSF_CANNON_PALETTES   2

// --------------------
// TYPES
// --------------------

typedef struct BossFStage_ BossFStage;
typedef struct BossF_ BossF;

typedef void (*BossFStageState)(BossFStage *work);

// --------------------
// ENUMS
// --------------------

// the bits of BossFStage.flags
enum BossFStageFlags_
{
    BOSSFSTAGE_FLAG_SHIPLIGHTS  = 1 << 0,  // the ship's lights shine, and the second set of attacks is out
    BOSSFSTAGE_FLAG_CANNON_A    = 1 << 1,  // the first ship cannon is called
    BOSSFSTAGE_FLAG_CANNON_B    = 1 << 2,  // the second ship cannon is called
    BOSSFSTAGE_FLAG_NO_ACTIONS  = 1 << 4,  // no more attacks are chosen
    BOSSFSTAGE_FLAG_FLASH       = 1 << 7,  // a flash of lightning
    BOSSFSTAGE_FLAG_DARK        = 1 << 8,  // the lights are not moved any more
    BOSSFSTAGE_FLAG_BGM_FADE    = 1 << 9,  // the music gets louder, else quieter
    BOSSFSTAGE_FLAG_BGM_KEEP    = 1 << 10, // the music is left alone, and the float goes away //? one flag for both: what it means is not settled
    BOSSFSTAGE_FLAG_NO_THUNDER  = 1 << 11, // the lightning falls without thunder
};

// --------------------
// STRUCTS
// --------------------

typedef struct BossFAssets_
{
    void *background;
} BossFAssets;

struct BossFStage_
{
    GameObjectTask gameWork;

    BossFAssets assets;
    StageTask *stageWorker;
    GameObjectTask *boss;
    GameObjectTask *shipCannon[BOSSF_CANNON_COUNT];
    BossFStageState stageState;
    s16 health;
    u16 hitCount;
    u16 field_380; //? counts up to 4
    u32 flags;
    u8 field_388[0x504 - 0x388];
    fx32 boundsLeft;
    fx32 boundsRight;
    fx32 boundsRightTarget;
    fx32 boundsSpeed;
    fx32 amplitudeY1; // the camera of the top screen
    fx32 amplitudeY2; // and of the bottom one
    fx32 cameraOffsetX;
    fx32 cameraHeight;
    fx32 cameraHeightTarget;
    fx32 cameraHeight2;
    fx32 cameraHeight2Target;
    fx32 cameraDistance;
    u16 cameraAngle;
    u16 phase; // 0 to 3, from the health
    u16 prevPhase;
    u16 action;
    u16 queuedAction;
    u16 lastAction;
    u16 actionDelay;
    u16 shotTimer;
    u16 actionCountA;
    u16 actionCountB;
    s16 cannonDelayB;
    s16 cannonDelayA;
    s16 attackDelay;
    s16 attackStreak;
    BossLight lights;
    u32 frame;
    fx32 flash;
    fx32 brightness;
    fx32 brightnessTarget;
    fx32 bgmVolume;
};

struct BossF_
{
    GameObjectTask gameWork;
};

// the body: more bits of BossFStage.flags
enum BossFStageBodyFlags_
{
    BOSSFSTAGE_FLAG_HEAD_KNOCK   = 1 << 3, // a ship cannon shot the player at the head: the next hit counts half and ends the run
    BOSSFSTAGE_FLAG_FINISH_READY = 1 << 6, // the head's health is under one hit
};

// the bits of BossFWorker.flags
enum BossFBodyFlags_
{
    BOSSFBODY_FLAG_STRIKE_L     = 1 << 0,  // the left arm is striking
    BOSSFBODY_FLAG_STRIKE_R     = 1 << 1,  // the right one
    BOSSFBODY_FLAG_ARM_DOWN     = 1 << 2,  // the arm rests on the deck
    BOSSFBODY_FLAG_ARM_KNOCKED  = 1 << 3,  // the arm was knocked away
    BOSSFBODY_FLAG_SWING_LEFT   = 1 << 4,  // the swing is with the left arm
    BOSSFBODY_FLAG_AIMED        = 1 << 5,  // the swing has faced the player
    BOSSFBODY_FLAG_VULCAN       = 1 << 6,  // the vulcans are out
    BOSSFBODY_FLAG_IMPACT       = 1 << 7,  // the arm has hit the deck
    BOSSFBODY_FLAG_BOMBARD_LEFT = 1 << 8,  // the bombardment is the left cannon's turn
    BOSSFBODY_FLAG_FIRE_LEFT    = 1 << 9,  // the left cannon bombards
    BOSSFBODY_FLAG_FIRE_RIGHT   = 1 << 10, // the right one
    BOSSFBODY_FLAG_FIRING       = 1 << 11, // the bombardment is charging
    BOSSFBODY_FLAG_BOMBARD_BOTH = 1 << 12, // both cannons at once
    BOSSFBODY_FLAG_CANNON_LEFT  = 1 << 13, // the left cannon is ordered to attack
    BOSSFBODY_FLAG_CANNON_RIGHT = 1 << 14, // the right one
    BOSSFBODY_FLAG_LAUNCH_L     = 1 << 15, // the left arm is sent flying
    BOSSFBODY_FLAG_LAUNCH_R     = 1 << 16, // the right one
};

// what the body keeps in its task's worker
typedef struct BossFWorker_
{
    GameObjectTask *arms[BOSSF_ARM_COUNT];
    GameObjectTask *cannons[BOSSF_CANNON_COUNT];
    StageTask *shots[BOSSF_SHOT_SLOTS];
    u32 flags;
    s16 noHitTimer; // frames the weak point cannot be hit
    u16 phase;
    u16 vulcanPitch;
    u8 field_2A[0x2C - 0x2A];
    PaletteAnimator aniPalette[BOSSF_BODY_PALETTES];
    VecFx32 moveStart;    // where a move of the whole body began
    VecFx32 strikeStart;  // where an arm's blow began,
    VecFx32 strikeTarget; // and where it goes; the middle of a double bombardment
    u16 percent;          // how far the move is
    u16 field_152;        //? only ever cleared
    s32 turnSpeed;        // of the body, after its arm is knocked away
    fx32 vulcanAimX;
    fx32 vulcanAimStep;
    fx32 vulcanAimRange;
    u16 vulcanPitchTarget;
    u8 field_166[0x168 - 0x166];
    VecFx32 bombardTargetL;
    VecFx32 bombardTargetR;
    fx32 bombardAngle;
    fx32 bombardRange;
    u16 swingCount;       // swings since the last flurry
    u16 lastVulcanAttack;
    u16 actionCount; // attacks since the last shot
    u16 explosionTimer; // frames without the sound of the body's explosions
    VecFx32 recoil;
    VecFx32 beamTarget[2]; // where each beam ends on the deck
    u16 paletteTimer;      // frames the palettes of a hit last
    u8 field_1B6[0x1B8 - 0x1B6];
    MtxFx43 bodyMatrix;
    u8 weakRotation[0x20C - 0x1E8]; // the matrix of the weak point starts here; its translation follows
    VecFx32 weakPosition; // where the weak point is, y up
    MtxFx43 headMatrix;
    MtxFx43 armMatrix[BOSSF_ARM_COUNT];
    MtxFx43 cannonMatrix[BOSSF_CANNON_COUNT];
    MtxFx43 vulcanMatrix[2];
    struct DrawFadeTask_ *fadeTask;
} BossFWorker;

typedef struct BossFArmWorker_
{
    u32 jointID; // the wrist
    u16 matrixID;
    s16 hurtTimer; // frames the arm can't be hit again
    fx32 distance; // how far from its place it still is when it comes back
    PaletteAnimator aniPalette[BOSSF_ARM_PALETTES];
    MtxFx43 wristMatrix;
} BossFArmWorker;

typedef struct BossFBodyCannonWorker_
{
    PaletteAnimator aniPalette[BOSSF_CANNON_PALETTES];
    u8 field_40[0x70 - 0x40];
    u16 sparkTimer;      // for the blinking of the aiming line
    u16 aimFrames;       // frames since the shot, 0 while it aims
    VecFx32 aimPosition; // what the cannon looks at after the shot
    VecFx32 recoil;
    fx32 speed;          // across the screen, when it flies
    s16 turnSpeed;
} BossFBodyCannonWorker;

typedef struct BossFShipCannonWorker_
{
    u32 jointID;      // the barrel
    fx32 barrelShift; // how far back along itself the barrel is drawn, after a shot
    u16 pitch;        // of the barrel
    u16 angle;        // of the whole gun
    fx32 riseOffset;  // how far below its place it still is when it comes up
    s16 coverHealth;
    s16 gunHealth;
    s16 flashTimer;  // frames it flashes from a hit
    s16 hitCooldown; // frames it can't be hit again
    u32 chargeTime;  // frames since the aim at the weak point locked
    u16 aimLocked;   // the barrel has reached the weak point once
    u8 field_1E[0x20 - 0x1E];
    VecFx32 grabPosition; // where the player got in
    u16 emission;         // of the model, to put it back after flashing
    u8 field_2E[0x30 - 0x2E];
    MtxFx33 rotation; // of the flash at its mouth
    NNSSndHandle *sndHandle;
    StageTask *cover;
    StageTask *target; // the mark on the weak point
    OBS_DATA_WORK file;
} BossFShipCannonWorker;

// the column of explosions a bomb makes
#define BOSSF_BLAST_COUNT 4

typedef struct BossFBlastWorker_
{
    VecFx32 position[BOSSF_BLAST_COUNT];
    VecFx32 velocity[BOSSF_BLAST_COUNT];
    fx32 scale[BOSSF_BLAST_COUNT];
} BossFBlastWorker;

// --------------------
// VARIABLES
// --------------------

extern Task *BossFStage__Singleton;
extern const u8 BossF__sSparkDL[];

// --------------------
// FUNCTIONS
// --------------------

BossFStage *BossFStage__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
BossF *BossF__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);

GameObjectTask *BossFArm__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *BossFBodyCannon__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *BossFShipCannon__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *BossFMissileGreen__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *BossFMissileRed__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);

void BossFStage__ReleaseBarrierAssets(void);
void BossFStage__InitBeamAssets(void);
void BossFStage__ReleaseBeamAssets(void);
void BossFStage__State_Init(BossFStage *work);
void BossFStage__State_Active(BossFStage *work);
void BossFStage__Destructor(Task *task);
void BossFStage__InitBarrierAssets(void);
void BossFStage__HandleAudio(BossFStage *work);
void BossFStage__ChooseAction(BossFStage *work);
void BossFStage__ChooseActionLit(BossFStage *work);
void BossFStage__ChooseActionUnlit(BossFStage *work);
void BossFStage__HandleShipCannons(BossFStage *work);
void BossFStage__GetBackground(BossFAssets *assets);
void BossFShipLight__HandleVisibility(StageTask *work, BOOL flip);
void BossFStage__GetWeakPointPosition(VecFx32 *position);
void BossFStage__DarkenLights(void);
u16 BossFStage__GetPhase(void);
void BossFStage__SetCameraAngle(u16 angle);
void BossFStage__SetCameraDistance(fx32 distance);
void BossFStage__SetCameraHeight(fx32 height);
u16 BossFStage__GetBodyDamage(void);
s32 BossFStage__GetHeadDamage(void);
u16 BossFStage__GetCannonDamage(void);
u16 BossFStage__GetArmDamage(void);
void BossFStage__LockPlayer(void);
void BossFStage__StageState_Init(BossFStage *work);
void BossFStage__StageState_WaitTitleCard(BossFStage *work);
void BossFStage__StageState_Fight(BossFStage *work);
StageTask *BossFStage__CreateCameraTarget(u32 id);
void BossFCameraTarget__State_Active(StageTask *work);
StageTask *BossFStage__CreateStageWorker(void);
void BossFStageWorker__Destructor(Task *task);
void BossFStageWorker__State_Active(StageTask *work);
StageTask *BossFStage__CreateShipLight(BossFStage *work, u32 id);
void BossFShipLight__State_Active(StageTask *work);
void BossF__Destructor(Task *task);

// the body
void BossF__RenderCallback_BalkanL(NNSG3dRS *context, void *userData);
void BossF__RenderCallback_BalkanR(NNSG3dRS *context, void *userData);
void BossF__Draw(void);
void BossF__In(void);
void BossF__OnDefend_Head(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void BossF__Action_Idle(GameObjectTask *work);
void BossF__State_Idle(GameObjectTask *work);

// the arms and the cannons
void BossFArm__Action_Attached(GameObjectTask *work);
void BossFBodyCannon__Destructor(Task *task);
void BossFArm__In_Default(void);
void BossFArm__Draw(void);
void BossFArm__RenderCallback(NNSG3dRS *context, void *userData);
void BossFArm__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void BossFArm__OnHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void BossFBodyCannon__Action_Attached(GameObjectTask *work);
void BossFShipCannon__Destructor(Task *task);
BOOL BossF__IsLeftPart(GameObjectTask *work);
void BossFShipCannon__In_Default(void);
void BossFShipCannon__RenderCallback(NNSG3dRS *context, void *userData);
void BossFShipCannon__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void BossFShipCannon__OnDefendGun(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void BossFShipCannon__Action_Hide(GameObjectTask *work);
void BossFShipCannon__State_Hidden(GameObjectTask *work);
void BossFShipCannon__State_WaitPlayer(GameObjectTask *work);
void BossFShipCannon__State_Covered(GameObjectTask *work);
void BossFShipCannon__State_Open(GameObjectTask *work);
void BossFShipCannon__State_Shoot(GameObjectTask *work);
void BossFShipCannon__State_Stunned(GameObjectTask *work);
void BossFShipCannon__State_Aim(GameObjectTask *work);
void BossFShipCannon__State_Fire(GameObjectTask *work);

// shots and effects
void BossFMissile__Action_Init(StageTask *work);
StageTask *BossFFX__CreateMissileJet(StageTask *missile);
BossFX2D *BossFFX__CreateLightning(void);
void BossFMissile__State_Launch(StageTask *work);
void BossFMissile__Action_Fall(StageTask *work);
void BossFMissile__State_Fall(StageTask *work);
void BossFMissile__Action_Turn(StageTask *work);
void BossFMissile__State_Turn(StageTask *work);
void BossFMissile__Action_Aim(StageTask *work);
void BossFMissile__State_Aim(StageTask *work);
void BossFMissile__Action_Dash(StageTask *work);
void BossFMissile__State_Dash(StageTask *work);
void BossFMissile__Action_Weave(StageTask *work);
void BossFMissile__State_Weave(StageTask *work);
StageTask *BossFFX__CreateArmSwingWave(StageTask *body);
void BossFFX__State_ArmSwingWave(StageTask *work);
void BossFFX__State_WaveFade(StageTask *work);
void BossFFX__State_WaveShrink(StageTask *work);
StageTask *BossFFX__CreateArmSlamWave(StageTask *body, s32 side);
void BossFFX__State_ArmSlamWave(StageTask *work);
StageTask *BossFFX__CreatePlayerWave(StageTask *player);
void BossFFX__State_PlayerWave(StageTask *work);
StageTask *BossFFX__CreateSparks(StageTask *player);
void BossFFX__State_Sparks(StageTask *work);
void BossFFX__State_MissileJet(StageTask *work);
StageTask *BossFFX__CreateHover(StageTask *body);
void BossFFX__State_Hover(StageTask *work);
void BossFFX__State_VisibleUpper(StageTask *work);
void BossFFX__State_VisibleLower(StageTask *work);
StageTask *BossFFX__CreateTarget(StageTask *cannon);
void BossFFX__State_Target(StageTask *work);
StageTask *BossFFX__CreateTargetLock(StageTask *cannon);
void BossFFX__State_TargetLock(StageTask *work);
void BossFFX__State_TargetFade(StageTask *work);
StageTask *BossFFX__CreateCharge(StageTask *cannon);
void BossFFX__State_Charge(StageTask *work);
StageTask *BossFFX__CreateKeyPrompt(StageTask *target);
void BossFFX__State_KeyPrompt(StageTask *work);
StageTask *BossFFX__CreateBombLine(StageTask *parent, VecFx32 *position, VecFx32 *velocity);
void BossFFX__State_BombLine(StageTask *work);
void BossFFX__CreateBodyExplosion(StageTask *body);
StageTask *BossFFX__CreateBeamFlash(StageTask *body);
void BossFFX__State_BeamFlash(StageTask *work);
StageTask *BossFFX__CreateBeam(StageTask *body, s32 side);
void BossFFX__State_Beam(StageTask *work);
StageTask *BossFFX__CreateBeamImpact(StageTask *body, s32 side);
void BossFFX__State_BeamImpact(StageTask *work);
StageTask *BossFFX__CreateBeamGlow(StageTask *body, s32 side);
void BossFFX__State_BeamGlow(StageTask *work);
StageTask *BossFFX__CreateDamage(StageTask *parent);
void BossFFX__State_Damage(StageTask *work);
void BossFFX__State_Lightning(StageTask *work);
void BossFFX__DrawSpark(VecFx32 *position, VecFx32 *target, GXRgb color, u32 polygonID);
BOOL BossFFX__CheckBeamHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
u16 BossF__CheckPointInTriangle(s32 x, s32 y, s32 ax, s32 ay, s32 bx, s32 by, s32 cx, s32 cy);
s64 BossF__CompareLineSides(s32 ax, s32 ay, s32 bx, s32 by, s32 px, s32 py, s32 cx, s32 cy);
void BossF__PlaySfx(StageTask *work, u32 sfx);
StageTask *BossFStage__CreateBarrier(void);
StageTask *BossFCover__Create(GameObjectTask *cannon);
void BossFCover__Destructor(Task *task);
void BossFCover__Action_Shield(StageTask *work);
void BossFCover__State_Shield(StageTask *work);
void BossFCover__Action_Break(StageTask *work);
void BossFCover__State_Break(StageTask *work);
void BossFCover__Damage(StageTask *work);
void BossFBarrier__Draw(void);
void BossFBarrier__Action_Rise(StageTask *work);
void BossFBarrier__State_Rise(StageTask *work);
StageTask *BossFFX__CreateBombSweep(StageTask *cannon);
void BossFFX__Action_BombSweep(StageTask *work);
void BossFFX__State_BombSweep(StageTask *work);
void BossFHazard__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void BossFHazard__OnHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void BossFHazard__Action_Knocked(StageTask *work, StageTask *player);
void BossFHazard__State_Knocked(StageTask *work);
void BossFHazard__Action_Returned(StageTask *work);
void BossFHazard__State_Returned(StageTask *work);
void BossF__Action_Retreat(GameObjectTask *work);
void BossF__State_Retreat(GameObjectTask *work);
void BossF__Action_Approach(GameObjectTask *work);
void BossF__State_Approach(GameObjectTask *work);
void BossF__Action_ArmSwing(GameObjectTask *work);
void BossF__Action_ArmSwingBack(GameObjectTask *work);
void BossF__State_ArmSwingAim(GameObjectTask *work);
void BossF__Action_ArmSwingStrike(GameObjectTask *work);
void BossF__State_ArmSwingStrike(GameObjectTask *work);
void BossF__KnockArmAway(StageTask *body, s32 speed);
void BossF__Action_ArmFlurry(GameObjectTask *work);
void BossF__State_ArmFlurry(GameObjectTask *work);
void BossF__Action_ArmLaunch(GameObjectTask *work);
void BossF__State_ArmLaunch(GameObjectTask *work);
void BossF__Action_Bombard(GameObjectTask *work);
void BossF__Action_BombardNext(GameObjectTask *work);
void BossF__State_BombardAim(GameObjectTask *work);
void BossF__Action_BombardFire(GameObjectTask *work);
void BossF__State_BombardFire(GameObjectTask *work);
void BossF__Action_CannonAttack(GameObjectTask *work);
void BossF__State_CannonAttack(GameObjectTask *work);
void BossF__Action_Vulcan(GameObjectTask *work);
void BossF__State_Vulcan(GameObjectTask *work);
void BossF__Action_VulcanTrack(GameObjectTask *work);
void BossF__State_VulcanTrack(GameObjectTask *work);
void BossF__Action_VulcanSweep(GameObjectTask *work);
void BossF__State_VulcanSweep(GameObjectTask *work);
void BossF__Action_VulcanChase(GameObjectTask *work);
void BossF__State_VulcanChase(GameObjectTask *work);
void BossF__Action_VulcanEnd(GameObjectTask *work);
void BossF__State_VulcanEnd(GameObjectTask *work);
void BossF__FireVulcans(GameObjectTask *work);
StageTask *BossFVulcanBlast__Create(GameObjectTask *body, VecFx32 *position);
void BossFVulcanBlast__Action_Init(StageTask *work);
void BossFVulcanBlast__State_Burst(StageTask *work);
void BossF__Action_Missiles(GameObjectTask *work);
void BossF__State_Missiles(GameObjectTask *work);
void BossF__LaunchMissiles(GameObjectTask *work);
void BossF__BouncePlayer(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void BossF__Action_Damage(GameObjectTask *work);
void BossF__State_Damage(GameObjectTask *work);
void BossF__Action_ShakeOff(GameObjectTask *work);
void BossF__State_ShakeOff(GameObjectTask *work);
void BossF__ThrowExplosion(GameObjectTask *work);
void BossF__Action_Rampage(GameObjectTask *work);
void BossF__State_Rampage(GameObjectTask *work);
void BossF__Action_LastStand(GameObjectTask *work);
void BossF__State_LastStand(GameObjectTask *work);
void BossF__Action_FinalBeam(GameObjectTask *work);
void BossF__State_FinalBeam(GameObjectTask *work);
void BossF__Action_FinishingBlow(GameObjectTask *work);
void BossF__State_FinishingBlow(GameObjectTask *work);

// the arms, the cannons of the body and their explosions, further functions
void BossFArm__State_Attached(GameObjectTask *work);
void BossFArm__Action_Launch(GameObjectTask *work);
void BossFArm__State_Launch(GameObjectTask *work);
void BossFArm__Action_Dive(GameObjectTask *work);
void BossFArm__State_Dive(GameObjectTask *work);
void BossFArm__Action_Return(GameObjectTask *work);
void BossFArm__State_Return(GameObjectTask *work);
void BossFBodyCannon__State_Attached(GameObjectTask *work);
void BossFBodyCannon__Action_Shoot(GameObjectTask *work);
void BossFBodyCannon__State_Shoot(GameObjectTask *work);
void BossFBodyCannon__Action_Launch(GameObjectTask *work);
void BossFBodyCannon__State_Launch(GameObjectTask *work);
void BossFBodyCannon__Action_Bombing(GameObjectTask *work);
void BossFBodyCannon__State_Bombing(GameObjectTask *work);
void BossFBodyCannon__Action_Leave(GameObjectTask *work);
void BossFBodyCannon__State_Leave(GameObjectTask *work);
void BossFBodyCannon__Action_Return(GameObjectTask *work);
void BossFBodyCannon__State_Return(GameObjectTask *work);
void BossFBlast__Create(StageTask *body, fx32 x, fx32 y);
void BossFBlast__Draw(void);
void BossFBlast__Action_Init(StageTask *work);
void BossFBlast__State_Active(StageTask *work);

// the ship cannons, further functions
void BossFShipCannon__Action_WaitPlayer(GameObjectTask *work);
void BossFShipCannon__Action_Cover(GameObjectTask *work);
void BossFShipCannon__Action_Open(GameObjectTask *work);
void BossFShipCannon__Action_Shoot(GameObjectTask *work);
void BossFShipCannon__Action_Stunned(GameObjectTask *work);
void BossFShipCannon__Action_Grab(GameObjectTask *work, Player *player);
void BossFShipCannon__Action_Fire(GameObjectTask *work);

#endif // RUSH_BOSSF_H
