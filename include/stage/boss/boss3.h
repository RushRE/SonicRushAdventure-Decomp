#ifndef RUSH_BOSS3_H
#define RUSH_BOSS3_H

#include <stage/gameObject.h>
#include <game/graphics/paletteAnimation.h>
#include <game/stage/bossHelpers.h>
#include <stage/boss/bossFX.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSS3_STAGE_START  0x40000
#define BOSS3_STAGE_END    0x6BAA99
#define BOSS3_STAGE_RADIUS 0x107FC0

// --------------------
// TYPES
// --------------------

typedef struct Boss3Stage_ Boss3Stage;
typedef struct Boss3_ Boss3;
typedef struct Boss3Arm_ Boss3Arm;
typedef struct Boss3SplatInk_ Boss3SplatInk;
typedef struct Boss3DimInk_ Boss3DimInk;
typedef struct Boss3InkSmoke_ Boss3InkSmoke;
typedef struct Boss3ScreenSplatInk_ Boss3ScreenSplatInk;

// --------------------
// ENUMS
// --------------------

// --------------------
// STRUCTS
// --------------------

typedef struct Boss3Assets_
{
    void *background;
    void *aniJoints;
    void *aniTextures;
    void *drawStateWater;
} Boss3Assets;

struct Boss3Stage_
{
    GameObjectTask gameWork;
    Boss3Assets assets;
    Boss3 *boss;
    Boss3SplatInk *inks[4];
    Boss3DimInk *dimInk;
    Boss3InkSmoke *smoke;
    Boss3SplatInk *splatInk;
    Boss3ScreenSplatInk *splatScreenInk;
    Boss3Arm *arms[4];
    s32 field_3A8;
    s32 field_3AC;
    s32 field_3B0;
    void (*stageStage)(struct Boss3Stage_ *);
    s16 health;
    u16 dryHits;
    u16 angerLevel;
    u16 floodedHits;
    s32 hitComboCount;
    u32 floorHeight;
    s32 waterSpeed;
    fx32 waterHeight;
    s32 splashHeight;
    u32 waterLow;
    u32 waterHigh;
    FXMatrix43 mtxStage; // where the stage model has its "stage_00" node
    s32 isScreenSplashed;
    s32 isDefeated;
    u32 isIntro;
    s32 isMusicChanged;
    s32 isPlayerHidden;
    s32 isScreenInked;
    BossLight bossLights1;
    BossLight bossLights2;
    OBS_RECT_WORK shockwave;
    OBS_RECT_WORK worldShockwave;
    AnimatorMDL aniStage;
    AnimatorMDL aniWater;
    AnimatorMDL aniWaterMotion;
    AnimatorMDL aniWaterSurface;
    AnimatorSprite3D aniSprites[5];
    fx32 bubbleRise[5];  // how far each column of bubbles has risen
    s32 bubbleDelay[5];  // frames before each one starts again
};

struct Boss3_
{
    GameObjectTask gameWork;
    GameObjectTask parts[2]; // the two sides of the head, each with its colliders
    Boss3Assets assets;
    Boss3Stage *stage;
    void (*stateBoss)(struct Boss3_ *);
    void (*stateDamage)(struct Boss3_ *);
    void (*statePalette)(struct Boss3_ *);
    s32 action;
    BOOL isFlooded;
    s32 field_A54;
    s32 field_A58;
    s32 field_A5C;
    s32 field_A60;
    s32 field_A64;
    s32 field_A68;
    s32 field_A6C;
    s32 field_A70;
    s32 field_A74;
    s32 field_A78;
    s32 field_A7C;
    s32 field_A80;
    s32 field_A84;
    s32 field_A88;
    s32 field_A8C;
    s32 field_A90;
    s32 field_A94;
    s32 field_A98;
    s32 field_A9C;
    s32 field_AA0;
    s32 field_AA4;
    s32 field_AA8;
    s32 field_AAC;
    s32 field_AB0;
    s32 field_AB4;
    s32 field_AB8;
    s32 field_ABC;
    s32 field_AC0;
    s32 field_AC4;
    s32 field_AC8;
    s32 field_ACC;
    s32 field_AD0;
    u16 angle;         // where the boss looks, round the arena
    u16 playerPos;     // the angle the arms are placed from
    s16 playerPosStep;
    u16 flags;
    u8 armCount;       // arms (or inks) the attack uses
    u8 armDone;        // how many of them have gone
    u8 field_ADE;
    u8 field_ADF;
    s32 armIndex;
    u8 inkCount;
    u8 field_AE5;
    u16 timer;
    BOOL armsSwept;    // the player is pushed by the arms while set
    BOOL inkUsed;
    union
    {
        fx32 offsets[4]; // the ink's four places, shuffled
        u16 half[8];     // half[1] is the next entry of the arm count table
        s32 word[4];
    } attackData;
    BOOL armReady;     // set by the arm when the next one can go
    s32 armDelay;
    u16 armCooldown;
    u8 armPattern;
    u8 field_B0B;
    FXMatrix43 mtxBody;
    FXMatrix43 mtxMouth;
    FXMatrix43 mtxArmLeft;
    FXMatrix43 mtxArmRight;
    PaletteAnimator aniPalette[16];
    AnimatorMDL aniBody;
    AnimatorMDL aniArmHit[2];
};

struct Boss3Arm_
{
    GameObjectTask gameWork;
    Boss3Assets assets;
    Boss3Stage *stage;
    void (*stateArm)(struct Boss3Arm_ *work);
    s32 actionState;
    BOOL armNumber; // 0 to 3; only arm 0 has no weak point
    OBS_RECT_WORK worldColliders[3];
    u16 angle;
    u16 turnSpeed;
    FXMatrix33 mtxRotation[1];
    s32 reach;
    s32 height;
    u16 stuckTimer;
    u16 hitCooldown;
    union
    {
        s32 side; // 0 or 1: which side of the pair the arm is
        struct
        {
            u16 speed;
            u16 max;
        } spin;
    } move;
    u16 counter;
    u16 targetAngle;
    union
    {
        Player *grabbed; // the player the arm holds
        u16 turnTimer;
    };
    u16 closeSpeed;
    u16 field_486;
    s32 hasGrabbed;
    s32 grabOffsetX;
    s32 grabOffsetY;
    s32 grabUnused;
    u16 waitTimer;
    u16 field_49A;
    FXMatrix43 mtxHand;
    AnimatorMDL aniArm;
};

struct Boss3SplatInk_
{
    GameObjectTask gameWork;
    Boss3Assets assets;
    Boss3Stage *stage;
    void (*stateInk)(struct Boss3SplatInk_ *);
    s32 action;
    OBS_RECT_WORK worldColliders[2];
    s32 field_400;
    VecFx32 cameraTarget;
    AnimatorMDL aniDrop;
    AnimatorMDL aniBurst;
};

struct Boss3DimInk_
{
    GameObjectTask gameWork;
    Boss3Assets assets;
    Boss3Stage *stage;
    void (*stateInk)(struct Boss3DimInk_ *);
    u16 angle;
    u16 field_37E;
    FXMatrix33 mtxCloud;
    FXMatrix33 mtxSpread;
    u16 shownModel; // 0: aniSpread, 1: aniMouth, 2: aniCloud
    u16 timer;
    fx32 darkness;
    AnimatorMDL aniCloud;
    AnimatorMDL aniSpread;
    AnimatorMDL aniMouth;
};

struct Boss3InkSmoke_
{
    GameObjectTask gameWork;
    s32 field_364;
    s32 field_368;
    s32 field_36C;
    s32 field_370;
    Boss3Stage *stage;
    void (*stateSmoke)(struct Boss3InkSmoke_ *);
    FXMatrix33 mtx;
    s16 angle;
    s16 spinSpeed;
    fx32 alpha;
    AnimatorSprite3D aniSprite[3];
};

struct Boss3ScreenSplatInk_
{
    GameObjectTask gameWork;
    Boss3Assets assets;
    Boss3Stage *stage;
    void (*stateInk)(struct Boss3ScreenSplatInk_ *);
    FXMatrix33 mtxRotation;
    u16 unused;
    s16 alpha;
    fx32 scrubAmount;
    AnimatorMDL aniInk;
};

// --------------------
// FUNCTIONS
// --------------------

Boss3Stage *Boss3Stage__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
Boss3 *Boss3__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);

GameObjectTask *Boss3Arm__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss3SplatInk__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss3DimInk__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss3InkSmoke__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss3ScreenSplatInk__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);

void Boss3__SetInkSplatFlag(void);
void Boss3Stage__LoadAssets(Boss3Assets *work);
void Boss3Stage__ProcessSpatialAudio(NNSSndHandle *handle, u16 angle);
void Boss3__DrawPlayer(void);
void Boss3Stage__CallPlayerDrawFunc(void);
void Boss3Stage__Action_PlayerRebound(Player *player);
void Boss3Stage__Action_PlayerKnockbackHigh(Player *player);
void Boss3Stage__Action_PlayerKnockbackLow(Player *player);
void Boss3Arm__PlayHitSfx(Boss3Arm *work);
void Boss3Stage__CheckHitComboEnd(Boss3Stage *work);
void Boss3Stage__ResetHitCombo(Boss3Stage *work);
BossFX3D *Boss3Stage__CreateHitFX(VecFx32 *position);
BossFX3D *Boss3Stage__CreateHitFXB(VecFx32 *position);
void Boss3Stage__ApplyScreenShake(Boss3Stage *work);
void Boss3Stage__SetupCameras(Boss3Stage *work);
void Boss3Stage__SetCameras_AnglePanSlow(Boss3Stage *work);
void Boss3Stage__SetCameras_Normal(Boss3Stage *work);
void Boss3Stage__SetCameras_Far(Boss3Stage *work);
void Boss3Stage__SetCameras_Flooded(Boss3Stage *work);
void Boss3Stage__SetCameras_Flooding(Boss3Stage *work);
void Boss3Stage__SetCameras_FloodingFast(Boss3Stage *work);
void Boss3Stage__SetCameras_Draining(Boss3Stage *work);
void Boss3Stage__SetCameras_Death(Boss3Stage *work);
void Boss3Stage__LoadWaterLights(Boss3Stage *work, BossLight *config);
void Boss3Stage__HandleWaterLights(Boss3Stage *work);
void Boss3Stage__ClearLights(void);
u16 Boss3Stage__GetPhase(Boss3Stage *work);
fx32 Boss3Stage__GetDamageMultiplier(Boss3Stage *work);
u16 Boss3Stage__GetBaseDamage(Boss3Stage *work);
u16 Boss3Stage__GetHitDamage(Boss3Stage *work);
u32 Boss3Stage__GetArmAimLead(Boss3Stage *work);
u16 Boss3Stage__GetArmStayTime(Boss3Stage *work);
u16 Boss3Stage__GetSpinSpeed(Boss3Stage *work);
u16 Boss3Stage__GetPairCloseSpeed(Boss3Stage *work);
u16 Boss3Stage__GetSweepSpeed(Boss3Stage *work);
u16 Boss3Stage__PickWeighted(const u16 *weights, u16 count);
u8 Boss3Stage__PickDryAttack(Boss3Stage *work);
u8 Boss3Stage__PickWaitEnding(Boss3Stage *work);
u8 Boss3Stage__PickFloodedAttack(Boss3Stage *work);
void Boss3Stage__ShuffleArmPlaces(Boss3 *work);
u8 Boss3Stage__PickArmPattern(void);
u8 Boss3Stage__PickArmCount(Boss3Stage *work);
void Boss3Stage__PickSlamArm(Boss3 *work);
u8 Boss3Stage__GetNextInkCount(Boss3Stage *work);
s32 Boss3Stage__GetFloodedArmCount(void);
void Boss3Stage__State_Active(Boss3Stage *work);
void Boss3Stage__Destructor(Task *task);
void Boss3Stage__Draw(void);
void Boss3Stage__State_Init(Boss3Stage *work);
void Boss3Stage__StageState_PlaceCameras(Boss3Stage *work);
void Boss3Stage__StageState_AwaitIntro(Boss3Stage *work);
void Boss3Stage__StageState_Idle(Boss3Stage *work);
u16 Boss3Stage__GetAngerLevel(Boss3Stage *work);
BOOL Boss3Stage__MoveWater(Boss3Stage *work, fx32 start, fx32 target);

void Boss3__State_Active(Boss3 *work);
void Boss3__Destructor(Task *task);
void Boss3__Draw(void);
void Boss3__Action_Hit(Boss3 *work);
void Boss3__CountDryHit(Boss3 *work, BOOL strong);
void Boss3__PushPlayerBySweep(Boss3 *work);
void Boss3__ChooseWaitEnding(Boss3 *work);
void Boss3__Action_DecideNextAction(Boss3 *work, s32 action);
void Boss3__Action_ChangeWater(Boss3 *work, s32 action);
void Boss3__TurnToPlayer(Boss3 *work, u16 step);
void Boss3__SetPaletteAnim(Boss3 *work, s32 anim);
void Boss3__SetAngerLevel(Boss3 *work, u16 level);
void Boss3__BossState_InitIdle(Boss3 *work);
void Boss3__BossState_Idle(Boss3 *work);
void Boss3__BossState_InkDelay(Boss3 *work);
void Boss3__BossState_StartArmAttack(Boss3 *work);
void Boss3__BossState_SendArms(Boss3 *work);
void Boss3__BossState_StartArmsStay(Boss3 *work);
void Boss3__BossState_RetractArms(Boss3 *work);
void Boss3__BossState_AwaitArmsBack(Boss3 *work);
void Boss3__BossState_StartSpin(Boss3 *work);
void Boss3__BossState_Spin(Boss3 *work);
void Boss3__BossState_AwaitSpinStop(Boss3 *work);
void Boss3__BossState_StartSecondSpin(Boss3 *work);
void Boss3__BossState_SecondSpin(Boss3 *work);
void Boss3__BossState_Slam(Boss3 *work);
void Boss3__BossState_SlamShockwave(Boss3 *work);
void Boss3__BossState_SlamNoShockwave(Boss3 *work);
void Boss3__SpitInkDrop(Boss3 *work);
void Boss3__BossState_InitInkSpit(Boss3 *work);
void Boss3__BossState_AimInkSpit(Boss3 *work);
void Boss3__BossState_HoldInkSpit(Boss3 *work);
void Boss3__BossState_TurnForInkSpit(Boss3 *work);
void Boss3__BossState_StartInkSpit(Boss3 *work);
void Boss3__BossState_SpitInkDrops(Boss3 *work);
void Boss3__BossState_CloseMouth(Boss3 *work);
void Boss3__BossState_AwaitMouthClosed(Boss3 *work);
void Boss3__BossState_StartInkGrab(Boss3 *work);
void Boss3__BossState_SendArmsToInk(Boss3 *work);
void Boss3__BossState_StartInkStrikeDelay(Boss3 *work);
void Boss3__BossState_InkStrike(Boss3 *work);
void Boss3__BossState_AwaitInkArmsBack(Boss3 *work);
void Boss3__BossState_InitFloodedIdle(Boss3 *work);
void Boss3__BossState_FloodedIdle(Boss3 *work);
void Boss3__BossState_StartFloodedArmAttack(Boss3 *work);
void Boss3__BossState_SendFloodedArms(Boss3 *work);
void Boss3__BossState_StartFloodedArmsStay(Boss3 *work);
void Boss3__BossState_RetractFloodedArms(Boss3 *work);
void Boss3__BossState_AwaitFloodedArmsBack(Boss3 *work);
void Boss3__BossState_StartSweep(Boss3 *work);
void Boss3__BossState_StartReverseSweep(Boss3 *work);
void Boss3__BossState_SendSweepArms(Boss3 *work);
void Boss3__BossState_AwaitSweepEnd(Boss3 *work);
void Boss3__CreateInk(Boss3 *work);
void Boss3__BossState_InitDimInk(Boss3 *work);
void Boss3__BossState_AwaitDimMouthOpen(Boss3 *work);
void Boss3__BossState_HoldDimMouth(Boss3 *work);
void Boss3__BossState_DimDelay(Boss3 *work);
void Boss3__BossState_StartDimSpit(Boss3 *work);
void Boss3__BossState_SpitDimInk(Boss3 *work);
void Boss3__BossState_CloseDimMouth(Boss3 *work);
void Boss3__BossState_AwaitDimMouthClosed(Boss3 *work);
void Boss3__BossState_EndDimInk(Boss3 *work);
void Boss3__BossState_AwaitDimCloud(Boss3 *work);
void Boss3__BossState_InitFlood(Boss3 *work);
void Boss3__BossState_ArmsRiseForFlood(Boss3 *work);
void Boss3__BossState_RaiseWater(Boss3 *work);
void Boss3__BossState_StartFloodedDelay(Boss3 *work);
void Boss3__BossState_AwaitFloodedFight(Boss3 *work);
void Boss3__BossState_InitDrain(Boss3 *work);
void Boss3__BossState_LowerWater(Boss3 *work);
void Boss3__BossState_LowerHeadArms(Boss3 *work);
void Boss3__BossState_AwaitArmsDown(Boss3 *work);
void Boss3__BossState_AwaitDryFight(Boss3 *work);
void Boss3__DamageState_Init(Boss3 *work);
void Boss3__DamageState_Flinch(Boss3 *work);
void Boss3__DamageState_Flash(Boss3 *work);
void Boss3__DamageState_Recover(Boss3 *work);
void Boss3__DamageState_End(Boss3 *work);
void Boss3__SetBodyPalette(Boss3 *work, s32 kind);
void Boss3__PaletteState_ShowAnger(Boss3 *work);
void Boss3__PaletteState_AwaitAnger(Boss3 *work);
void Boss3__SpitInkAtCamera(Boss3 *work);
void Boss3__SplashScreenInk(Boss3 *work);
void Boss3__BossState_InitDefeat(Boss3 *work);
void Boss3__BossState_DryDefeatPalette(Boss3 *work);
void Boss3__BossState_DryDefeatCry(Boss3 *work);
void Boss3__BossState_InitFloodedDefeat(Boss3 *work);
void Boss3__BossState_DefeatLowerWater(Boss3 *work);
void Boss3__BossState_DefeatLowerHeadArms(Boss3 *work);
void Boss3__BossState_DefeatAwaitArmsDown(Boss3 *work);
void Boss3__BossState_FloodedDefeatCry(Boss3 *work);
void Boss3__BossState_InitDeathSpit(Boss3 *work);
void Boss3__BossState_AwaitDeathMouthOpen(Boss3 *work);
void Boss3__BossState_HoldDeathMouth(Boss3 *work);
void Boss3__BossState_DeathSpitDelay(Boss3 *work);
void Boss3__BossState_StartDeathSpit(Boss3 *work);
void Boss3__BossState_DeathSpit(Boss3 *work);
void Boss3__BossState_AwaitDeathMouthClosed(Boss3 *work);
void Boss3__BossState_CloseDeathMouth(Boss3 *work);
void Boss3__BossState_EndDeathSpit(Boss3 *work);
void Boss3__BossState_StartLastAttack(Boss3 *work);
void Boss3__BossState_SendLastArms(Boss3 *work);
void Boss3__BossState_AwaitLastArmsOut(Boss3 *work);
void Boss3__BossState_WipeScreenInk(Boss3 *work);
void Boss3__BossState_RetractLastArms(Boss3 *work);
void Boss3__BossState_AwaitLastArmsBack(Boss3 *work);
void Boss3__BossState_StartLastChance(Boss3 *work);
void Boss3__BossState_LastChance(Boss3 *work);
void Boss3__BossState_FinishingHit(Boss3 *work);
void Boss3__BossState_StartDeathFade(Boss3 *work);
void Boss3__BossState_PrepareDarkening(Boss3 *work);
void Boss3__BossState_Explode(Boss3 *work);
void Boss3__BossState_FinalExplosion(Boss3 *work);
void Boss3__BossState_ShowResults(Boss3 *work);
void Boss3_BossState_ShowResultsScreen(Boss3 *work);

void Boss3SplatInk__State_Active(Boss3SplatInk *work);
void Boss3SplatInk__Destructor(Task *task);
void Boss3SplatInk__Draw(void);
void Boss3SplatInk__Collide(void);
void Boss3SplatInk__OnHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss3SplatInk__Action_DecideNextAction(Boss3SplatInk *work, s32 action);
void Boss3SplatInk__InkState_InitFall(Boss3SplatInk *work);
void Boss3SplatInk__InkState_StartFall(Boss3SplatInk *work);
void Boss3SplatInk__InkState_InitFlying(Boss3SplatInk *work);
void Boss3SplatInk__InkState_Flying(Boss3SplatInk *work);
void Boss3SplatInk__InkState_InitLanded(Boss3SplatInk *work);
void Boss3SplatInk__InkState_Landed(Boss3SplatInk *work);
void Boss3SplatInk__InkState_InitBurst(Boss3SplatInk *work);
void Boss3SplatInk__InkState_AwaitBurst(Boss3SplatInk *work);

void Boss3DimInk__State_Active(Boss3DimInk *work);
void Boss3DimInk__Destructor(Task *task);
void Boss3DimInk__Draw(void);
void Boss3DimInk__FollowPlayer(Boss3DimInk *work);
void Boss3DimInk__CreateSmoke(Boss3DimInk *work, u16 angle);
void Boss3DimInk__SetScreenDarkness(s32 a1);
void Boss3DimInk__InkState_InitSpread(Boss3DimInk *work);
void Boss3DimInk__InkState_AwaitSpread(Boss3DimInk *work);
void Boss3DimInk__InkState_InitCloud(Boss3DimInk *work);
void Boss3DimInk__InkState_CloudDelay(Boss3DimInk *work);
void Boss3DimInk__InkState_InitDarken(Boss3DimInk *work);
void Boss3DimInk__InkState_Darken(Boss3DimInk *work);
void Boss3DimInk__InkState_InitDark(Boss3DimInk *work);
void Boss3DimInk__InkState_Dark(Boss3DimInk *work);
void Boss3DimInk__InkState_InitClear(Boss3DimInk *work);
void Boss3DimInk__InkState_Clear(Boss3DimInk *work);

void Boss3InkSmoke__State_Active(Boss3InkSmoke *work);
void Boss3InkSmoke__Destructor(Task *task);
void Boss3InkSmoke__Draw(void);
void Boss3InkSmoke__SmokeState_Init(Boss3InkSmoke *work);
void Boss3InkSmoke__SmokeState_Appear(Boss3InkSmoke *work);
void Boss3InkSmoke__SmokeState_InitFade(Boss3InkSmoke *work);
void Boss3InkSmoke__SmokeState_Fade(Boss3InkSmoke *work);

void Boss3ScreenSplatInk__State_Active(Boss3ScreenSplatInk *work);
void Boss3ScreenSplatInk__Destructor(Task *task);
void Boss3ScreenSplatInk__Draw(void);
void Boss3ScreenSplatInk__InkState_Init(Boss3ScreenSplatInk *work);
void Boss3ScreenSplatInk__InkState_AwaitScrub(Boss3ScreenSplatInk *work);
void Boss3ScreenSplatInk__InkState_InitFade(Boss3ScreenSplatInk *work);
void Boss3ScreenSplatInk__InkState_Fade(Boss3ScreenSplatInk *work);

void Boss3Arm__State_Active(Boss3Arm *work);
void Boss3Arm__Destructor(Task *task);
void Boss3Arm__Draw(void);
void Boss3Arm__Collide(void);
void Boss3Arm__OnDefend_Regular(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss3Arm__OnHit_Spinning(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss3Arm__OnHit_Slam(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss3Arm__OnHit_InkArm(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss3Arm__OnHit_Sweep(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss3Arm__OnHit_Finisher(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss3Arm__OnHit_Deflect(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss3Arm__OnDefend_Weakpoint(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss3Arm__OnHitWeakpoint_Raised(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss3Arm__OnHitWeakpoint_Spinning(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss3Arm__OnHitWeakpoint_InkArm(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss3Arm__OnHitWeakpoint_Sweep(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss3Arm__OnDefend_Solid(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss3Arm__OnDefend_SolidAlways(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss3Arm__OnDefend_Grab(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss3Arm__SetHitHandlers(Boss3Arm *work, s32 kind);
void Boss3Arm__SetAction(Boss3Arm *work, s32 action);
void Boss3Stage__SetArmActions(Boss3Stage *work, s32 action);
void Boss3Arm__ArmState_Hidden(Boss3Arm *work);
void Boss3Arm__ArmState_Idle(Boss3Arm *work);
BOOL Boss3Arm__CheckAngleFree(Boss3Arm *work, u16 angle);
s32 Boss3Arm__GetTurnToFreeAngle(Boss3Arm *work, u16 angle);
void Boss3Arm__ArmState_Rise(Boss3Arm *work);
void Boss3Arm__ArmState_AwaitRise(Boss3Arm *work);
void Boss3Arm__ArmState_InitRaised(Boss3Arm *work);
void Boss3Arm__ArmState_Raised(Boss3Arm *work);
void Boss3Arm__ArmState_InitFollow(Boss3Arm *work);
void Boss3Arm__ArmState_Follow(Boss3Arm *work);
BOOL Boss3Arm__TryStrike(Boss3Arm *work);
void Boss3Arm__ArmState_StartStrike(Boss3Arm *work);
void Boss3Arm__ArmState_Strike(Boss3Arm *work);
void Boss3Arm__ArmState_InitLie(Boss3Arm *work);
void Boss3Arm__ArmState_StartLie(Boss3Arm *work);
void Boss3Arm__ArmState_Lie(Boss3Arm *work);
void Boss3Arm__ArmState_StartSink(Boss3Arm *work);
void Boss3Arm__ArmState_Sink(Boss3Arm *work);
void Boss3Arm__ArmState_StartHitSink(Boss3Arm *work);
void Boss3Arm__ArmState_HitSink(Boss3Arm *work);
void Boss3Arm__ArmState_InitStuck(Boss3Arm *work);
void Boss3Arm__ArmState_Stuck(Boss3Arm *work);
void Boss3Arm__AccelerateSpin(Boss3Arm *work);
void Boss3Arm__ArmState_SpinRise(Boss3Arm *work);
void Boss3Arm__ArmState_AwaitSpinRise(Boss3Arm *work);
void Boss3Arm__ArmState_StartSpin(Boss3Arm *work);
void Boss3Arm__ArmState_InitSpinning(Boss3Arm *work);
void Boss3Arm__ArmState_Spinning(Boss3Arm *work);
void Boss3Arm__ArmState_SlowSpin(Boss3Arm *work);
void Boss3Arm__ArmState_StartSpinSink(Boss3Arm *work);
void Boss3Arm__ArmState_SpinSink(Boss3Arm *work);
void Boss3Arm__ArmState_SpinHit(Boss3Arm *work);
void Boss3Arm__ArmState_SpinFall(Boss3Arm *work);
void Boss3Arm__ArmState_SpinUnderwater(Boss3Arm *work);
void Boss3Arm__ArmState_SpinRecover(Boss3Arm *work);
void Boss3Arm__Action_RiseSpinningAgain(Boss3Arm *work);
void Boss3Arm__ArmState_SpinRiseAgain(Boss3Arm *work);
void Boss3Arm__ArmState_AwaitSpinRiseAgain(Boss3Arm *work);
void Boss3Arm__ArmState_InitHold(Boss3Arm *work);
void Boss3Arm__ArmState_Hold(Boss3Arm *work);
void Boss3Arm__ArmState_PairRise(Boss3Arm *work);
void Boss3Arm__ArmState_AwaitPairRise(Boss3Arm *work);
void Boss3Arm__ArmState_PairDelay(Boss3Arm *work);
void Boss3Arm__ArmState_StartPairClose(Boss3Arm *work);
void Boss3Arm__ArmState_PairClose(Boss3Arm *work);
void Boss3Arm__ArmState_PairMeet(Boss3Arm *work);
void Boss3Arm__ArmState_AwaitPairMeet(Boss3Arm *work);
void Boss3Arm__ArmState_PairHold(Boss3Arm *work);
void Boss3Arm__ArmState_PairDecide(Boss3Arm *work);
void Boss3Arm__ArmState_PairSqueeze(Boss3Arm *work);
void Boss3Arm__ArmState_PairThrow(Boss3Arm *work);
void Boss3Arm__ArmState_PairRelease(Boss3Arm *work);
void Boss3Arm__ArmState_PairSink(Boss3Arm *work);
void Boss3Arm__ArmState_PairPart(Boss3Arm *work);
void Boss3Arm__ArmState_PairMissSink(Boss3Arm *work);
void Boss3Arm__ArmState_PairHit(Boss3Arm *work);
void Boss3Arm__ArmState_PairHitAwaitOther(Boss3Arm *work);
void Boss3Arm__ArmState_InkRise(Boss3Arm *work);
void Boss3Arm__ArmState_AwaitInkRise(Boss3Arm *work);
void Boss3Arm__ArmState_StartInkStrike(Boss3Arm *work);
void Boss3Arm__ArmState_InkStrike(Boss3Arm *work);
void Boss3Arm__ArmState_InitInkLie(Boss3Arm *work);
void Boss3Arm__ArmState_InkLie(Boss3Arm *work);
void Boss3Arm__ArmState_StartInkSink(Boss3Arm *work);
void Boss3Arm__ArmState_InkSink(Boss3Arm *work);
void Boss3Arm__ArmState_StartInkHitSink(Boss3Arm *work);
void Boss3Arm__ArmState_InkHitSink(Boss3Arm *work);
void Boss3Arm__ArmState_InitInkStuck(Boss3Arm *work);
void Boss3Arm__ArmState_InkStuck(Boss3Arm *work);
void Boss3Arm__AccelerateSweep(Boss3Arm *work);
void Boss3Arm__ArmState_SweepRise(Boss3Arm *work);
void Boss3Arm__ArmState_AwaitSweepRise(Boss3Arm *work);
void Boss3Arm__ArmState_StartSweep(Boss3Arm *work);
void Boss3Arm__ArmState_Sweep(Boss3Arm *work);
void Boss3Arm__ArmState_StartSweepSink(Boss3Arm *work);
void Boss3Arm__ArmState_SweepSink(Boss3Arm *work);
void Boss3Arm__Action_SweepHit(Boss3Arm *work);
void Boss3Arm__ArmState_SweepFall(Boss3Arm *work);
void Boss3Arm__ArmState_InitSweepHit(Boss3Arm *work);
void Boss3Arm__ArmState_SweepHit(Boss3Arm *work);
void Boss3Arm__ArmState_InitSweepGone(Boss3Arm *work);
void Boss3Arm__ArmState_SweepGone(Boss3Arm *work);
void Boss3Arm__ArmState_InitSweepDone(Boss3Arm *work);
void Boss3Arm__ArmState_SweepDone(Boss3Arm *work);
void Boss3Arm__ArmState_LastRise(Boss3Arm *work);
void Boss3Arm__ArmState_AwaitLastRise(Boss3Arm *work);
void Boss3Arm__ArmState_StartLastStrike(Boss3Arm *work);
void Boss3Arm__ArmState_LastStrike(Boss3Arm *work);
void Boss3Arm__ArmState_InitLastLie(Boss3Arm *work);
void Boss3Arm__ArmState_LastLie(Boss3Arm *work);
void Boss3Arm__ArmState_StartLastSink(Boss3Arm *work);
void Boss3Arm__ArmState_LastSink(Boss3Arm *work);

#endif // RUSH_BOSS3_H