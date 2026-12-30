#include <stage/boss/boss4.h>
#include <stage/boss/bossPlayerHelpers.h>
#include <stage/boss/bossFX.h>
#include <stage/core/bgmManager.h>
#include <game/graphics/drawFadeTask.h>
#include <game/graphics/paletteQueue.h>
#include <game/object/objectManager.h>
#include <game/math/vecMath.h>
#include <game/system/sysEvent.h>
#include <stage/core/hud.h>
#include <stage/player/player.h>
#include <game/game/gameState.h>
#include <game/stage/gameSystem.h>
#include <game/stage/bossArena.h>
#include <game/audio/spatialAudio.h>
#include <game/stage/mapFarSys.h>
#include <game/graphics/screenShake.h>
#include <game/graphics/background.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/pixelsQueue.h>
#include <game/graphics/swapBuffer3D.h>
#include <game/object/objectManager.h>
#include <game/object/objAction.h>
#include <game/math/mtMath.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSS4_PHASE_COUNT 4
#define BOSS4_PHASE_4     (BOSS4_PHASE_COUNT - 1) // the last one, which a boss rematch keeps to

#define BOSS4_MODEL_SCALE    FLOAT_TO_FX32(3.3)
#define BOSS4_FIREBALL_SCALE FLOAT_TO_FX32(1.65)

// what the scenery of the fight doesn't do: collide, move or follow slopes
#define BOSS4_MOVEFLAGS_SCENERY                                                                                                                                                    \
    (STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_X_COLLISION_CHECK                                     \
     | STAGE_TASK_MOVE_FLAG_DISABLE_Y_COLLISION_CHECK | STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES)

#define BOSS4_ARENA_MIDDLE_X      0x200000
#define BOSS4_ARENA_FLOOR_SPLIT_Y 0x280000

#define BOSS4_MTXSTACK_CENTER NNS_G3D_MTXSTACK_SYS // the joint whose matrix the object reads back

#define BOSS4_PALETTE_COUNT           16
#define BOSS4_ARCHIVE_PALETTE_FILE_CORE 12 // files of the stage's "exc" archive
#define BOSS4_ARCHIVE_PALETTE_FILES     13

#define BOSS4_NEAR_DISTANCE 0xA0000
#define BOSS4_FLASH_TIME 60

#define BOSS4SHIP_TILT_AMPLITUDE 0x222
#define BOSS4SHIP_TILT_SPEED     0xB6

#define BOSS4CORE_LOOSE_SCALE        FLOAT_TO_FX32(6.6)
#define BOSS4CORE_HOMING_TIME        180
#define BOSS4CORE_CHASE_TIME         600
#define BOSS4CORE_SOLID_TIME         60
#define BOSS4CORE_CHASE_SPEEDUP_TIME 240
#define BOSS4CORE_HITS_TO_FLY_OFF    5
#define BOSS4CORE_FADE_FLAGS         0x303

enum Boss4CoreAction_
{
    BOSS4CORE_ACTION_ATTACHED, // inside the boss
    BOSS4CORE_ACTION_EXPOSED,  // out, at the mast
    BOSS4CORE_ACTION_RETURN,   // flying back to the boss
    BOSS4CORE_ACTION_FLY_OFF,  // flying to the mast
    BOSS4CORE_ACTION_CHASE,    // loose, with no health left
    BOSS4CORE_ACTION_DEATH,
};

#define BOSS4_PULLEY_SWING_STEP 0x2D8
#define BOSS4_PULLEY_ARM_LENGTH 0xD0000
#define BOSS4_MAST_LENGTH       0x55000

// --------------------
// VARIABLES
// --------------------

static u16 sFireBallCounter;
static Task *sStageTask;

static const char aZ4TopPl[] = "z4_top_pl";
static const char aZ4ArmPl[] = "z4_arm_pl";
static const char aZ4LegPl[] = "z4_leg_pl";
static const char aZ4HatPl[] = "z4_hat_pl";
static const char aZ4BodyPl[] = "z4_body_pl";
static const char aZ4TunoPl[] = "z4_tuno_pl";
static const char aZ4CorePl[] = "z4_core_pl";
static const char aZ4NeckPl[] = "z4_neck_pl";
static const char aZ4SkullPl[] = "z4_skull_pl";
static const char aZ4WeastPl[] = "z4_weast_pl";
static const char aZ4HatUPl[] = "z4_hat_u_pl";
static const char aZ4StomacPl[] = "z4_stomac_pl";
static const char aZ4AsikubiPl[] = "z4_asikubi_pl";
static const char aZ4ArmbonePl[] = "z4_armbone_pl";
static const char aZ4SholderPl[] = "z4_sholder_pl";
static const char aZ4SholderBPl[] = "z4_sholder_b_pl";
static const char aZ4KokansetuPl[] = "z4_kokansetu_pl";
static const char aBoss4Nsbta[] = "/boss4.nsbta";
static const char aBoss4Nsbca[] = "/boss4.nsbca";
static const char aBodyCore[] = "body_core";
static const char aExc_5[] = "exc";
static const char aBoss4CoreNsbma[] = "/boss4_core.nsbma";
static const char aMast[] = "mast";
static const char aCenter2[] = "center2";
static const char aBsef4FcolNsbmd[] = "/bsef4_fcol.nsbmd";
static const char aBsef4FcolNsbca[] = "/bsef4_fcol.nsbca";
static const char aBsef4FcolNsbma[] = "/bsef4_fcol.nsbma";
static const char aBsef4FcolNsbta[] = "/bsef4_fcol.nsbta";
static const char aBsef4FcolNsbtp[] = "/bsef4_fcol.nsbtp";
static const char aBsef4FcolNsbva[] = "/bsef4_fcol.nsbva";
static const char aBsef4FballNsbm[] = "/bsef4_fball.nsbmd";
static const char aBsef4FballNsbc[] = "/bsef4_fball.nsbca";
static const char aBsef4FballNsbm_0[] = "/bsef4_fball.nsbma";
static const char aBsef4FballNsbt[] = "/bsef4_fball.nsbta";
static const char aBsef4FballNsbt_0[] = "/bsef4_fball.nsbtp";
static const char aExc_4[] = "exc:";
static const u32 sBoss4HitDamage[1] = { 0x280044 };
static const u32 sBoss4HitsToStagger[1] = { 0x50005 };
static const u32 sBoss4HitsToStaggerRematch[1] = { 0xA000A };
static const u32 sBoss4PhaseHealth[2] = { 0x2000400, 0x100 };
static const u32 sBoss4CameraUp[3] = { 0, 0x1000, 0 };
static const u16 sBoss4FinisherSpeed[11] = { 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x6000, 0x6000, 0x6000 };
static const u16 _02179EE6[5] = { 0x6000, 0x6000, 0x6000, 0x6000, 0x6000 };
static const u16 sBoss4DazeTime[3] = { 0x1E0, 0x1E0, 0x168 };
static const u16 _02179EF6[5] = { 0x12C, 0x12C, 0x12C, 0xF0, 0xB4 };
static const u16 sBoss4BreakApartChance[3] = { 0, 0x333, 0x4000 };
static const u16 _02179F06[5] = { 0x5000, 0, 0x800, 0x999, 0xC00 };
static const u16 sBoss4SlashSpeed[11] = { 0x1800, 0x1800, 0x2000, 0x2800, 0x2000, 0x2000, 0x2800, 0x3000, 0x3000, 0x3000, 0x3000 };
static const u16 _02179F26[5] = { 0x3000, 0x4000, 0x4000, 0x4000, 0x4000 };
static const u16 sBoss4AimTime[3] = { 2, 2, 2 };
static const u16 _02179F36[5] = { 2, 2, 2, 2, 2 };
static const u16 sBoss4KickSpeed[11] = { 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x4000, 0x4000, 0x4000 };
static const u16 _02179F56[5] = { 0x4000, 0x4000, 0x4000, 0x4000, 0x4000 };
static const u16 sBoss4FireBallShotCount[12] = { 1, 1, 2, 2, 1, 1, 2, 2, 2, 2, 3, 3 };
static const u16 _02179F78[4] = { 2, 3, 3, 3 };
static const u16 sBoss4SlashCount[16] = { 1, 1, 2, 2, 1, 1, 2, 2, 2, 3, 3, 3, 2, 3, 3, 3 };
static const u16 sBoss4CorePlaceX[2] = { 0xE000, 0x10 };
static const u32 sBoss4CorePlaceY[9] = { 0x352000, 0x64000, 0x352000, 0x1C2000, 0x352000, 0x8C000, 0x23A000, 0x1CC000, 0x23A000 };
static const u32 sBoss4FarAttackTimes[12] = { 0x30078, 0x64001E, 0x1E0003, 0x30050, 0x3C001E, 0x1E0003, 0x30050, 0x3C001E, 0x1E0003, 0x30028, 0x28001E, 0x140003 };
static const u32 sBoss4NearAttackTimes[16] = { 0x3005A, 0xF, 0x30046, 0x19000F, 0x30032, 0x33000F, 0x30032, 0x4C000F, 0x3003C, 0x19000F, 0x30028, 0x33000F, 0x30014, 0x4C000F, 0x30014, 0x99000F };
static const u32 sBoss4NearAttacks[32] = { 5, 5, 5, 5, 5, 7, 7, 7, 5, 5, 5, 5, 5, 7, 7, 7, 5, 5, 5, 5, 5, 7, 7, 8, 5, 5, 5, 5, 7, 7, 8, 8 };
static const u32 sBoss4FarAttacks[32] = { 6, 6, 6, 6, 6, 6, 9, 9, 6, 6, 6, 6, 6, 6, 9, 9, 6, 6, 6, 6, 9, 9, 8, 8, 6, 6, 6, 6, 9, 9, 8, 8 };
static const char *sBoss4CorePaletteNames[] = { aZ4CorePl };
static const char *sBoss4BossPaletteNames[] = { aZ4ArmPl, aZ4ArmbonePl, aZ4AsikubiPl, aZ4BodyPl, aZ4HatPl, aZ4HatUPl, aZ4KokansetuPl, aZ4LegPl, aZ4NeckPl, aZ4SholderPl, aZ4SholderBPl, aZ4SkullPl, aZ4StomacPl, aZ4TopPl, aZ4TunoPl, aZ4WeastPl };
static u32 sBoss4EmptyPath[1] = { 0 };

// --------------------
// FUNCTION DECLS
// --------------------

static void Boss4Stage__LoadAssets(Boss4Assets *assets);
static u16 Boss4Stage__GetBossPhase(Boss4Stage *work);
static u16 Boss4Stage__GetHitDamage(void);
static s16 Boss4Stage__GetSlashSpeed(Boss4Stage *work);
static s16 Boss4Stage__GetKickSpeed(Boss4Stage *work);
static s16 Boss4Stage__GetFinisherSpeed(Boss4Stage *work);
static u16 Boss4Stage__GetDazeTime(Boss4Stage *work);
static u16 Boss4Stage__GetHitsToStagger(Boss4Stage *work);
static u16 Boss4Stage__GetSlashCount(Boss4Stage *work);
static u16 Boss4Stage__GetFireBallShotCount(Boss4Stage *work);
static u16 Boss4Stage__GetAimTime(Boss4Stage *work);
static s16 Boss4Stage__GetBreakApartChance(Boss4Stage *work);
static fx32 Boss4Stage__GetWalkAcceleration(void);
static fx32 Boss4Stage__GetWalkDeceleration(void);
static fx32 Boss4Stage__GetTurnAcceleration(void);
static fx32 Boss4Stage__GetWalkTopSpeed(void);
static s32 Boss4Stage__GetArenaQuarter(StageTask *obj);
static void Boss4Stage__HandleCameraShake(void);
static void Boss4Stage__HandleCameraBounds(void);
static void Boss4Stage__HandleHUDScreen(Boss4Stage *work);
static void Boss4Stage__ClampToDeck(Boss4Stage *work, StageTask *obj);
static s16 Boss4Stage__AddFireBall(void);
static s16 Boss4Stage__RemoveFireBall(void);
static s16 Boss4Stage__AddFireColumn(void);
static s16 Boss4Stage__RemoveFireColumn(void);
static void Boss4Stage__State_Active(Boss4Stage *work);
static void Boss4Stage__Destructor(Task *task);
static void Boss4Stage__Draw(void);
static void Boss4Stage__StageState_Init(Boss4Stage *work);
static void Boss4Stage__StageState_Idle(Boss4Stage *work);
static void Boss4FireBall__Spawn(fx32 x, fx32 y, fx32 velX);
static void Boss4FireBall__State_Move(Boss4FireBall *work);
static void Boss4FireBall__Destructor(Task *task);
static void Boss4FireBall__Draw(void);
static void Boss4FireColumn__Spawn(fx32 x, fx32 y);
static void Boss4FireColumn__State_Burn(Boss4FireColumn *work);
static void Boss4FireColumn__Destructor(Task *task);
static void Boss4FireColumn__Draw(void);
static void Boss4FireColumn__SetAnimation(Boss4FireColumn *work, u32 animID, BOOL loop);
static void Boss4Pulley__State_FollowShip(Boss4Pulley *work);
static void Boss4Pulley__Destructor(Task *task);
static void Boss4Pulley__Draw(void);
static void Boss4Pulley__Collide(void);
static void Boss4Pulley__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void Boss4Pulley__Action_Idle(Boss4Pulley *work);
static void Boss4Pulley__Action_Ride(Boss4Pulley *work, Player *player);
static void Boss4Pulley__PulleyState_Idle(Boss4Pulley *work);
static void Boss4Pulley__PulleyState_Swing(Boss4Pulley *work);
static void Boss4Ship__GetMastPosition(Boss4Ship *work, VecFx32 *position);
static void Boss4Ship__State_Active(Boss4Ship *work);
static void Boss4Ship__Destructor(Task *task);
static void Boss4Ship__Draw(void);
static void Boss4Ship__HandleRocking(Boss4Ship *work);
static void Boss4Ship__RockFromRight(Boss4Ship *work, u16 amplitude);
static void Boss4Ship__RockFromLeft(Boss4Ship *work, u16 amplitude);
static void Boss4Ship__Action_Float(Boss4Ship *work);
static void Boss4Ship__ShipState_Float(Boss4Ship *work);
static void Boss4Core__Flash(Boss4Core *work);
static void Boss4Core__HandleFlash(Boss4Core *work);
static void Boss4Core__State_Active(Boss4Core *work);
static void Boss4Core__Destructor(Task *task);
static void Boss4Core__Draw(void);
static void Boss4Core__KnockBackPlayer(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void Boss4Core__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void Boss4Core__OnTouch(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void Boss4Core__EnableHurtBox(Boss4Core *work);
static void Boss4Core__DisableHurtBox(Boss4Core *work);
static void Boss4Core__EnableAttackBox(Boss4Core *work);
static void Boss4Core__DisableAttackBox(Boss4Core *work);
static void Boss4Core__Action_Attach(Boss4Core *work);
static void Boss4Core__Action_Expose(Boss4Core *work);
static void Boss4Core__Action_Return(Boss4Core *work, u16 angle);
static void Boss4Core__Action_FlyOff(Boss4Core *work, u16 angle);
static void Boss4Core__Action_Flee(Boss4Core *work, s32 side);
static void Boss4Core__Action_Die(Boss4Core *work);
static void Boss4Core__CoreState_Attached(Boss4Core *work);
static void Boss4Core__CoreState_Exposed(Boss4Core *work);
static void Boss4Core__CoreState_StartReturn(Boss4Core *work);
static void Boss4Core__CoreState_Return(Boss4Core *work);
static void Boss4Core__CoreState_StartFlyOff(Boss4Core *work);
static void Boss4Core__CoreState_FlyOff(Boss4Core *work);
static s32 Boss4Core__PickPlace(Boss4Core *work);
static void Boss4Core__CoreState_Flee(Boss4Core *work);
static void Boss4Core__CoreState_GiveUp(Boss4Core *work);
static BOOL Boss4Core__IsPlayerOnLowerDeck(Boss4Core *work);
static BOOL Boss4Core__IsPlayerNotOnLowerDeck(Boss4Core *work);
static void Boss4Core__DarkenBackground(Boss4Core *work);
static void Boss4Core__CoreState_Die(Boss4Core *work);
static void Boss4Core__CoreState_DieLook(Boss4Core *work);
static void Boss4Core__CoreState_DieFadeInit(Boss4Core *work);
static void Boss4Core__CoreState_DieExplode(Boss4Core *work);
static void Boss4Core__CoreState_DieBurst(Boss4Core *work);
static void Boss4Core__CoreState_DieFadeOut(Boss4Core *work);
static void Boss4Core__CoreState_Dead(Boss4Core *work);
static void Boss4__Flash(Boss4 *work);
static void Boss4__HandleFlash(Boss4 *work);
static void Boss4__State_Active(Boss4 *work);
static void Boss4__Destructor(Task *task);
static void Boss4__Draw(void);
static void Boss4__Collide(void);
static void Boss4__OnDefend_Core(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void Boss4__OnDefend_Body(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void Boss4__DisableCoreBox(Boss4 *work);
static void Boss4__EnableCoreBox(Boss4 *work);
static void Boss4__DisableWeaponBox(Boss4 *work);
static void Boss4__SetSlashBox(Boss4 *work);
static void Boss4__SetKickBox(Boss4 *work);
static void Boss4__SetFinisherBox(Boss4 *work);
static void Boss4__SetPiecesBox(Boss4 *work);
static void Boss4__SetLandingBox(Boss4 *work);
static void Boss4__DisableBodyBox(Boss4 *work);
static void Boss4__SetBodyBox(Boss4 *work);
static void Boss4__SetPirateBox(Boss4 *work);
static u32 Boss4__IsFacingLeft(Boss4 *work);
static void Boss4__SetAnimation(Boss4 *work, u32 animID, BOOL loop);
static void Boss4__SetAnimationSpeed(Boss4 *work, fx32 speed);
static fx32 Boss4__GetAnimationFrame(Boss4 *work);
static u32 Boss4__IsAnimationFinished(Boss4 *work);
static void Boss4__EnableAnimationBlending(Boss4 *work, u16 ratio);
static BOOL Boss4__IsBlendingFinished(Boss4 *work);
static void Boss4__ConfigureEffectRotation(Boss4 *work, FXMatrix33 *mtx);
static void Boss4__CreateSlashEffect(Boss4 *work, fx32 speed);
static void Boss4__CreateFinisherEffect(Boss4 *work, fx32 speed);
static void Boss4__CreateKickEffect(Boss4 *work);
static void Boss4__CreateShotEffect(Boss4 *work);
static void Boss4__AI_Observe(Boss4 *work);
static BOOL Boss4__AI_IsPlayerInQuarter(Boss4 *work);
static fx32 Boss4__AI_GetApproachDistance(Boss4 *work);
static s32 Boss4__AI_GetIdleTime(Boss4 *work);
static s32 Boss4__AI_GetNearAttackTime(Boss4 *work);
static s32 Boss4__AI_GetFarAttackTime(Boss4 *work);
static BOOL Boss4__AI_IsPlayerElsewhere(Boss4 *work);
static BOOL Boss4__AI_IsPlayerFar(Boss4 *work);
static s32 Boss4__AI_PickNearAttack(Boss4 *work);
static s32 Boss4__AI_PickFarAttack(Boss4 *work);
static u16 Boss4__AI_GetCrossTime(Boss4 *work);
static u16 Boss4__AI_GetTurnTime(Boss4 *work);
static void Boss4__AI_Start(Boss4 *work);
static void Boss4__AI_Decide(Boss4 *work);
static void Boss4__AI_Turn(Boss4 *work, fx32 x);
static void Boss4__AI_ChangeDeck(Boss4 *work, s32 area);
static void Boss4__AI_Approach(Boss4 *work);
static void Boss4__AI_SlashCombo(Boss4 *work, u16 count);
static void Boss4__AI_FireBalls(Boss4 *work, u16 count);
static void Boss4__AI_FireColumn(Boss4 *work);
static void Boss4__AI_Leap(Boss4 *work, s32 param);
static void Boss4__AI_BreakApart(Boss4 *work, s32 param);
static void Boss4__AI_Reassemble(Boss4 *work);
static void Boss4__AI_Taunt(Boss4 *work);
static void Boss4__AI_Wait(Boss4 *work);
static u16 Boss4__AIState_Start(Boss4 *work);
static u16 Boss4__AIState_Decide(Boss4 *work);
static u16 Boss4__AIState_Turn(Boss4 *work);
static u16 Boss4__AIState_ChangeDeck(Boss4 *work);
static u16 Boss4__AIState_DropDown(Boss4 *work);
static u16 Boss4__AIState_JumpUp(Boss4 *work);
static u16 Boss4__AIState_Approach(Boss4 *work);
static u16 Boss4__AIState_SlashCombo(Boss4 *work);
static u16 Boss4__AIState_FireBalls(Boss4 *work);
static u16 Boss4__AIState_FireColumn(Boss4 *work);
static u16 Boss4__AIState_Leap(Boss4 *work);
static u16 Boss4__AIState_BreakApart(Boss4 *work);
static u16 Boss4__AIState_Reassemble(Boss4 *work);
static u16 Boss4__AIState_Taunt(Boss4 *work);
static u16 Boss4__AIState_Wait(Boss4 *work);
static void Boss4__HandleWalking(Boss4 *work);
static void Boss4__HandleAirControl(Boss4 *work);
static void Boss4__HandleFlying(Boss4 *work);
static BOOL Boss4__CheckJump(Boss4 *work);
static BOOL Boss4__CheckFall(Boss4 *work);
static BOOL Boss4__CheckDropDown(Boss4 *work);
static BOOL Boss4__CheckAttack(Boss4 *work);
static BOOL Boss4__CheckLeap(Boss4 *work);
static BOOL Boss4__CheckTaunt(Boss4 *work);
static void Boss4__Action_Appear(Boss4 *work);
static void Boss4__Action_Idle(Boss4 *work);
static void Boss4__Action_Turn(Boss4 *work);
static void Boss4__Action_Walk(Boss4 *work);
static void Boss4__Action_Jump(Boss4 *work);
static void Boss4__Action_Fall(Boss4 *work);
static void Boss4__Action_Slash(Boss4 *work);
static void Boss4__Action_Kick(Boss4 *work);
static void Boss4__Action_Finisher(Boss4 *work);
static void Boss4__Action_FireBalls(Boss4 *work);
static void Boss4__Action_FireColumn(Boss4 *work);
static void Boss4__Action_BreakApart(Boss4 *work);
static void Boss4__Action_Reassemble(Boss4 *work);
static void Boss4__Action_Pieces(Boss4 *work);
static void Boss4__Action_Leap(Boss4 *work);
static void Boss4__Action_Daze(Boss4 *work, u16 time);
static void Boss4__Action_Recover(Boss4 *work);
static void Boss4__Action_Taunt(Boss4 *work);
static void Boss4__Action_Defeated(Boss4 *work);
static void Boss4__State_Appear(Boss4 *work);
static void Boss4__State_Idle(Boss4 *work);
static void Boss4__State_Turn(Boss4 *work);
static void Boss4__State_Walk(Boss4 *work);
static void Boss4__State_Air(Boss4 *work);
static void Boss4__State_Slash(Boss4 *work);
static void Boss4__State_Kick(Boss4 *work);
static void Boss4__State_Finisher(Boss4 *work);
static u32 Boss4__GetFireBallShots(Boss4 *work);
static void Boss4__State_FireBalls(Boss4 *work);
static void Boss4__State_FireBallsHold(Boss4 *work);
static void Boss4__State_FireColumn(Boss4 *work);
static void Boss4__State_BreakApart(Boss4 *work);
static void Boss4__State_Reassemble(Boss4 *work);
static void Boss4__State_Pieces(Boss4 *work);
static void Boss4__ShakePlayer(Boss4 *work, s32 side);
static void Boss4__State_Leap(Boss4 *work);
static void Boss4__State_Daze(Boss4 *work);
static void Boss4__State_Recover(Boss4 *work);
static void Boss4__State_Taunt(Boss4 *work);
static void Boss4__State_Defeated(Boss4 *work);

// --------------------
// FUNCTIONS
// --------------------

// the fight: the stage object, which spawns the ship, the boss, its core and the two pulleys
NONMATCH_FUNC Boss4Stage *Boss4Stage__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

sStageTask = CreateStageTask(Boss4Stage__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss4Stage);

Boss4Stage *work = TaskGetWork(sStageTask, Boss4Stage);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss4Stage__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss4Stage__Draw);
work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT | STAGE_TASK_FLAG_NO_OBJ_COLLISION;
work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING | DISPLAY_FLAG_SCREEN_RELATIVE | DISPLAY_FLAG_DISABLE_ROTATION;
work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_POSITION;
work->gameWork.objWork.moveFlag |= BOSS4_MOVEFLAGS_SCENERY | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
work->gameWork.objWork.scale.x = BOSS4_MODEL_SCALE;
work->gameWork.objWork.scale.y = BOSS4_MODEL_SCALE;
work->gameWork.objWork.scale.z = BOSS4_MODEL_SCALE;

work->health       = HUD_BOSS_HEALTH_MAX;
work->groundHeight = -y;

Boss4Stage__LoadAssets(&work->assets);

BossHelpers__InitLights(&work->lightConfig);
BossHelpers__Model__InitSystem();

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniStage, sBoss4EmptyPath, 1, &gBossAssetFileList[2], NULL);
work->gameWork.objWork.obj_3d            = NULL;
work->aniStage.ani.work.translation.x = 0;
work->aniStage.ani.work.translation.y = -y;
work->aniStage.ani.work.translation.z = 0;
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->aniStage, aBoss4Nsbta, NULL, gGameArchiveStage);
BossHelpers__SetAnimation(&work->aniStage.ani, B3D_ANIM_TEX_ANIM, work->aniStage.resources[B3D_ANIM_VIS_ANIM], 0, NULL, FALSE);

work->ship        = SpawnStageObject(MAPOBJECT_286, x, y, Boss4Ship);
work->boss        = SpawnStageObject(MAPOBJECT_284, x, y, Boss4);
work->core        = SpawnStageObject(MAPOBJECT_285, 0, 0, Boss4Core);
work->pulleys[0] = SpawnStageObjectParam(MAPOBJECT_287, 0, 0, Boss4Pulley, 0);
work->pulleys[1] = SpawnStageObjectParam(MAPOBJECT_287, 0, 0, Boss4Pulley, 1);

InitSpatialAudioConfig();

work->stageState = Boss4Stage__StageState_Init;

return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x14
	mov r3, #0x1500
	mov r7, r0
	mov r6, r1
	mov r5, r2
	mov r2, #0
	str r3, [sp]
	mov r4, #2
	ldr r0, =StageTask_Main
	ldr r1, =Boss4Stage__Destructor
	mov r3, r2
	str r4, [sp, #4]
	mov r4, #0x550
	str r4, [sp, #8]
	bl TaskCreate_
	ldr r1, =sFireBallCounter
	str r0, [r1, #4]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	mov r1, r4
	mov r2, #0x550
	bl MIi_CpuClear16
	mov r1, r7
	mov r0, r4
	mov r2, r6
	mov r3, r5
	bl GameObject__InitFromObject
	ldr r1, =Boss4Stage__State_Active
	ldr r0, =Boss4Stage__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r0, [r4, #0x18]
	ldr r2, =0x000034CC
	orr r0, r0, #0x12
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	mov r1, #0x400
	orr r0, r0, #0x184
	orr r0, r0, #0x2000
	str r0, [r4, #0x20]
	ldr r3, [r4, #0x1c]
	add r0, r4, #0x300
	orr r3, r3, #0xbf00
	str r3, [r4, #0x1c]
	str r2, [r4, #0x38]
	str r2, [r4, #0x3c]
	str r2, [r4, #0x40]
	strh r1, [r0, #0x94]
	rsb r7, r5, #0
	str r7, [r4, #0x398]
	add r0, r4, #0x364
	bl Boss4Stage__LoadAssets
	add r0, r4, #0x39c
	bl BossHelpers__InitLights
	bl BossHelpers__Model__InitSystem
	ldr r1, =gBossAssetFileList+0x00000010
	mov r0, #0
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, r4
	add r1, r4, #0x3d4
	ldr r2, =sBoss4EmptyPath
	mov r3, #1
	bl ObjAction3dNNModelLoad
	mov r3, #0
	str r3, [r4, #0x12c]
	str r3, [r4, #0x41c]
	str r7, [r4, #0x420]
	str r3, [r4, #0x424]
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	add r1, r4, #0x3d4
	str r2, [sp]
	ldr r2, =aBoss4Nsbta
	bl ObjAction3dNNMotionLoad
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	ldr r2, [r4, #0x528]
	add r0, r4, #0x3d4
	mov r1, #3
	bl BossHelpers__SetAnimation
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	str r3, [sp, #0xc]
	ldr r0, =0x0000011E
	mov r1, r6
	mov r2, r5
	str r3, [sp, #0x10]
	bl GameObject__SpawnObject
	str r0, [r4, #0x384]
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	str r3, [sp, #0xc]
	mov r1, r6
	mov r2, r5
	str r3, [sp, #0x10]
	mov r0, #0x11c
	bl GameObject__SpawnObject
	mov r1, #0
	str r0, [r4, #0x37c]
	str r1, [sp]
	str r1, [sp, #4]
	str r1, [sp, #8]
	str r1, [sp, #0xc]
	str r1, [sp, #0x10]
	ldr r0, =0x0000011D
	mov r2, r1
	mov r3, r1
	bl GameObject__SpawnObject
	str r0, [r4, #0x380]
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r1, [sp, #8]
	str r1, [sp, #0xc]
	str r1, [sp, #0x10]
	ldr r0, =0x0000011F
	mov r2, r1
	mov r3, r1
	bl GameObject__SpawnObject
	str r0, [r4, #0x388]
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r1, [sp, #8]
	str r1, [sp, #0xc]
	mov r0, #1
	str r0, [sp, #0x10]
	rsb r0, r0, #0x120
	mov r2, r1
	mov r3, r1
	bl GameObject__SpawnObject
	str r0, [r4, #0x38c]
	bl InitSpatialAudioConfig
	ldr r1, =Boss4Stage__StageState_Init
	mov r0, r4
	str r1, [r4, #0x390]
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// the boss itself, which runs around the arena pressing its own buttons
NONMATCH_FUNC Boss4 *Boss4__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

Task *task = CreateStageTask(Boss4__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss4);

Boss4 *work = TaskGetWork(task, Boss4);
TaskInitWork16(work);
work->stage = TaskGetWork(sStageTask, Boss4Stage);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss4__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss4__Draw);
SetTaskCollideFunc(&work->gameWork.objWork, Boss4__Collide);
work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X | DISPLAY_FLAG_SCREEN_RELATIVE;
work->gameWork.objWork.moveFlag = (work->gameWork.objWork.moveFlag | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS
                                   | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_LIMIT_MAP_BOUNDS)
                                  & ~STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS;
StageTask__SetHitbox(&work->gameWork.objWork, -8, -20, 8, 0);
work->gameWork.objWork.scale.x = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.position.x = x;
work->gameWork.objWork.position.y = y;
work->gameWork.objWork.position.z = 0;

InitPadInput(&work->input, NULL, NULL);
work->sndHandles[0] = AllocSndHandle();
work->sndHandles[1] = AllocSndHandle();

Boss4Stage__LoadAssets(&work->assets);

ObjRect__SetAttackStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_HITPOWER_DEFAULT);
ObjRect__SetDefenceStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], OBS_RECT_WORK_ATTR_BODY | OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_HITPOWER_DEFAULT);
ObjRect__SetBox3D(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].rect, 0, 0, -8, 0, 0, 8);
work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].parent = &work->gameWork.objWork;
work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;
Boss4__DisableWeaponBox(work);

ObjRect__SetAttackStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_ATK], OBS_RECT_WORK_ATTR_NONE, OBS_RECT_HITPOWER_VULNERABLE);
ObjRect__SetDefenceStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_ATK], OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_DEFPOWER_DEFAULT);
ObjRect__SetBox3D(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_ATK].rect, -16, -28, -64, 16, 36, 64);
work->gameWork.colliders[GAMEOBJECT_COLLIDER_ATK].parent = &work->gameWork.objWork;
ObjRect__SetOnDefend(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_ATK], Boss4__OnDefend_Core);
work->gameWork.colliders[GAMEOBJECT_COLLIDER_ATK].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;
Boss4__DisableCoreBox(work);

ObjRect__SetAttackStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_SOLID], OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_HITPOWER_DEFAULT);
ObjRect__SetDefenceStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_SOLID], OBS_RECT_WORK_ATTR_BODY, OBS_RECT_HITPOWER_DEFAULT);
ObjRect__SetBox3D(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_SOLID].rect, 0, 0, -8, 0, 0, 8);
work->gameWork.colliders[GAMEOBJECT_COLLIDER_SOLID].parent = &work->gameWork.objWork;
ObjRect__SetOnDefend(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_SOLID], Boss4__OnDefend_Body);
work->gameWork.colliders[GAMEOBJECT_COLLIDER_SOLID].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;
Boss4__DisableBodyBox(work);

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniBody, sBoss4EmptyPath, 0, &gBossAssetFileList[0], NULL);
work->gameWork.objWork.obj_3d     = NULL;
work->aniBody.ani.work.scale.x        = BOSS4_MODEL_SCALE;
work->aniBody.ani.work.scale.y        = BOSS4_MODEL_SCALE;
work->aniBody.ani.work.scale.z        = BOSS4_MODEL_SCALE;
work->aniBody.ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
work->aniBody.ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->aniBody, aBoss4Nsbca, NULL, gGameArchiveStage);
NNS_G3dRenderObjSetCallBack(&work->aniBody.ani.renderObj, BossHelpers__Model__RenderCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_C);
BossHelpers__Model__Init(work->aniBody.ani.renderObj.resMdl, aBodyCore, BOSS4_MTXSTACK_CENTER, NULL, NULL);

NNSFndArchive arc;
NNS_FndMountArchive(&arc, aExc_5, gGameArchiveStage);
for (s32 i = 0; i < (s32)ARRAY_COUNT(work->aniPalette); i++)
{
    void *file = NNS_FndGetArchiveFileByIndex(&arc, i + BOSS4_ARCHIVE_PALETTE_FILES);
    InitPaletteAnimator(&work->aniPalette[i], file, 0, ANIMATORBPA_FLAG_NONE, 5,
                        VRAMKEY_TO_ADDR(Asset3DSetup_GetPaletteFromName(NNS_G3dGetTex(gBossAssetFileList[0].fileData), sBoss4BossPaletteNames[i])));
}
BossHelpers__SetPaletteAnimations(work->aniPalette, (s32)ARRAY_COUNT(work->aniPalette), 0, FALSE);
NNS_FndUnmountArchive(&arc);

Boss4__AI_Start(work);
Boss4__Action_Appear(work);

return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x74
	mov r3, #0x1500
	mov r6, r0
	mov r5, r1
	mov r4, r2
	str r3, [sp]
	mov r0, #2
	mov r2, #0
	str r0, [sp, #4]
	ldr r7, =0x000007EC
	ldr r0, =StageTask_Main
	ldr r1, =Boss4__Destructor
	mov r3, r2
	str r7, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r8, r0
	mov r0, #0
	mov r1, r8
	mov r2, r7
	bl MIi_CpuClear16
	ldr r0, =sFireBallCounter
	ldr r0, [r0, #4]
	bl GetTaskWork_
	str r0, [r8, #0x37c]
	mov r1, r6
	mov r0, r8
	mov r2, r5
	mov r3, r4
	bl GameObject__InitFromObject
	ldr r1, =Boss4__State_Active
	ldr r0, =Boss4__Draw
	str r1, [r8, #0xf4]
	str r0, [r8, #0xfc]
	ldr r0, =Boss4__Collide
	mov r3, #0
	str r0, [r8, #0x108]
	ldr r1, [r8, #0x18]
	mov r0, r8
	orr r1, r1, #0x10
	str r1, [r8, #0x18]
	ldr r2, [r8, #0x20]
	sub r1, r3, #8
	orr r2, r2, #0x81
	str r2, [r8, #0x20]
	ldr r6, [r8, #0x1c]
	sub r2, r3, #0x14
	orr r6, r6, #0x1080
	orr r6, r6, #0x88000
	bic r6, r6, #0x200
	str r6, [r8, #0x1c]
	str r3, [sp]
	mov r3, #8
	bl StageTask__SetHitbox
	mov r0, #0x1000
	str r0, [r8, #0x38]
	str r0, [r8, #0x3c]
	str r0, [r8, #0x40]
	str r5, [r8, #0x44]
	mov r1, #0
	str r4, [r8, #0x48]
	str r1, [r8, #0x4c]
	add r0, r8, #0x380
	mov r2, r1
	bl InitPadInput
	bl AllocSndHandle
	str r0, [r8, #0x788]
	bl AllocSndHandle
	str r0, [r8, #0x78c]
	add r0, r8, #0x364
	bl Boss4Stage__LoadAssets
	add r0, r8, #0x218
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	add r0, r8, #0x218
	mov r1, #3
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	mov r0, #8
	str r0, [sp, #8]
	sub r3, r0, #0x10
	add r0, r8, #0x218
	mov r2, r1
	bl ObjRect__SetBox3D
	str r8, [r8, #0x234]
	ldr r1, [r8, #0x230]
	mov r0, r8
	orr r1, r1, #0x400
	str r1, [r8, #0x230]
	bl Boss4__DisableWeaponBox
	add r0, r8, #0x258
	mov r1, #0
	mov r2, r1
	bl ObjRect__SetAttackStat
	add r0, r8, #0x258
	mov r1, #2
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	mov r0, #0x10
	str r0, [sp]
	mov r0, #0x24
	str r0, [sp, #4]
	mov r3, #0x40
	str r3, [sp, #8]
	add r0, r8, #0x258
	sub r1, r3, #0x50
	sub r2, r3, #0x5c
	sub r3, r3, #0x80
	bl ObjRect__SetBox3D
	str r8, [r8, #0x274]
	ldr r1, =Boss4__OnDefend_Core
	mov r0, r8
	str r1, [r8, #0x27c]
	ldr r1, [r8, #0x270]
	orr r1, r1, #0x400
	str r1, [r8, #0x270]
	bl Boss4__DisableCoreBox
	add r0, r8, #0x298
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	add r0, r8, #0x298
	mov r1, #1
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	mov r0, #8
	str r0, [sp, #8]
	sub r3, r0, #0x10
	add r0, r8, #0x298
	mov r2, r1
	bl ObjRect__SetBox3D
	ldr r0, =Boss4__OnDefend_Body
	str r8, [r8, #0x2b4]
	str r0, [r8, #0x2bc]
	ldr r1, [r8, #0x2b0]
	mov r0, r8
	orr r1, r1, #0x400
	str r1, [r8, #0x2b0]
	bl Boss4__DisableBodyBox
	ldr r1, =gBossAssetFileList
	add r4, r8, #0x208
	str r1, [sp]
	mov r3, #0
	ldr r2, =sBoss4EmptyPath
	mov r0, r8
	add r1, r4, #0x400
	str r3, [sp, #4]
	bl ObjAction3dNNModelLoad
	mov r3, #0
	ldr r0, =0x000034CC
	str r3, [r8, #0x12c]
	str r0, [r4, #0x418]
	str r0, [r4, #0x41c]
	str r0, [r4, #0x420]
	mov r0, #4
	strb r0, [r4, #0x40a]
	ldr r0, =gGameArchiveStage
	strb r3, [r4, #0x40b]
	ldr r1, [r0, #0]
	ldr r2, =aBoss4Nsbca
	str r1, [sp]
	mov r0, r8
	add r1, r4, #0x400
	bl ObjAction3dNNMotionLoad
	mov r0, #3
	str r0, [sp]
	ldr r1, =BossHelpers__Model__RenderCallback
	add r0, r4, #0x490
	mov r2, #0
	mov r3, #6
	bl NNS_G3dRenderObjSetCallBack
	mov r3, #0
	str r3, [sp]
	ldr r0, [r4, #0x494]
	ldr r1, =aBodyCore
	mov r2, #0x1e
	bl BossHelpers__Model__Init
	ldr r2, =gGameArchiveStage
	ldr r1, =aExc_5
	ldr r2, [r2, #0]
	add r0, sp, #0xc
	bl NNS_FndMountArchive
	add r0, r8, #4
	ldr r6, =sBoss4BossPaletteNames
	ldr r4, =gBossAssetFileList
	mov r9, #0
	add r10, r0, #0x400
	add r11, sp, #0xc
	mov r5, #5
_0216BBD0:
	mov r0, r11
	add r1, r9, #0xd
	bl NNS_FndGetArchiveFileByIndex
	mov r7, r0
	ldr r0, [r4, #0]
	bl NNS_G3dGetTex
	ldr r1, [r6, r9, lsl #2]
	bl Asset3DSetup_GetPaletteFromName
	str r5, [sp]
	mov r2, #0
	str r0, [sp, #4]
	mov r1, r7
	mov r0, r10
	mov r3, r2
	bl InitPaletteAnimator
	add r9, r9, #1
	add r10, r10, #0x20
	cmp r9, #0x10
	blt _0216BBD0
	add r0, r8, #4
	mov r2, #0
	mov r3, r2
	add r0, r0, #0x400
	mov r1, #0x10
	bl BossHelpers__SetPaletteAnimations
	add r0, sp, #0xc
	bl NNS_FndUnmountArchive
	mov r0, r8
	bl Boss4__AI_Start
	mov r0, r8
	bl Boss4__Action_Appear
	mov r0, r8
	add sp, sp, #0x74
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// the core: the boss's weak point, which the player hits
NONMATCH_FUNC GameObjectTask *Boss4Core__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

Task *task = CreateStageTask(Boss4Core__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss4Core);

Boss4Core *work = TaskGetWork(task, Boss4Core);
TaskInitWork16(work);
work->stage = TaskGetWork(sStageTask, Boss4Stage);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss4Core__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss4Core__Draw);
work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING | DISPLAY_FLAG_SCREEN_RELATIVE;
work->gameWork.objWork.moveFlag |= BOSS4_MOVEFLAGS_SCENERY | STAGE_TASK_MOVE_FLAG_LIMIT_MAP_BOUNDS;
work->gameWork.objWork.scale.x    = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y    = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z    = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.position.x = x;
work->gameWork.objWork.position.y = y;
work->gameWork.objWork.position.z = 0;

work->sndHandle = AllocSndHandle();

Boss4Stage__LoadAssets(&work->assets);

ObjRect__SetAttackStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], OBS_RECT_WORK_ATTR_NONE, OBS_RECT_HITPOWER_VULNERABLE);
ObjRect__SetDefenceStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_DEFPOWER_DEFAULT);
ObjRect__SetBox3D(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].rect, -16, -16, -64, 16, 16, 64);
work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].parent = &work->gameWork.objWork;
ObjRect__SetOnDefend(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], Boss4Core__OnDefend);
Boss4Core__DisableHurtBox(work);
work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;

ObjRect__SetAttackStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_ATK], OBS_RECT_WORK_ATTR_NONE, OBS_RECT_HITPOWER_VULNERABLE);
ObjRect__SetDefenceStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_ATK], OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_DEFPOWER_DEFAULT);
ObjRect__SetBox3D(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_ATK].rect, -16, -16, -64, 16, 16, 64);
work->gameWork.colliders[GAMEOBJECT_COLLIDER_ATK].parent = &work->gameWork.objWork;
ObjRect__SetOnDefend(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_ATK], Boss4Core__OnTouch);
Boss4Core__DisableAttackBox(work);
work->gameWork.colliders[GAMEOBJECT_COLLIDER_ATK].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniCore, sBoss4EmptyPath, 0, &gBossAssetFileList[1], NULL);
work->gameWork.objWork.obj_3d         = NULL;
work->aniCore.ani.work.scale.x        = BOSS4_MODEL_SCALE;
work->aniCore.ani.work.scale.y        = BOSS4_MODEL_SCALE;
work->aniCore.ani.work.scale.z        = BOSS4_MODEL_SCALE;
work->aniCore.ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
work->aniCore.ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->aniCore, aBoss4CoreNsbma, NULL, gGameArchiveStage);
BossHelpers__SetAnimation(&work->aniCore.ani, B3D_ANIM_MAT_ANIM, work->aniCore.resources[B3D_ANIM_PAT_ANIM], 0, NULL, FALSE);

NNSFndArchive arc;
NNS_FndMountArchive(&arc, aExc_5, gGameArchiveStage);
void *file = NNS_FndGetArchiveFileByIndex(&arc, BOSS4_ARCHIVE_PALETTE_FILE_CORE);
InitPaletteAnimator(&work->aniPalette[0], file, 0, ANIMATORBPA_FLAG_NONE, 5,
                    VRAMKEY_TO_ADDR(Asset3DSetup_GetPaletteFromName(NNS_G3dGetTex(gBossAssetFileList[1].fileData), sBoss4CorePaletteNames[0])));
BossHelpers__SetPaletteAnimations(work->aniPalette, 1, 0, FALSE);
NNS_FndUnmountArchive(&arc);

Boss4Core__Action_Attach(work);

return &work->gameWork;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x74
	mov r3, #0x1500
	mov r7, r0
	mov r6, r1
	mov r5, r2
	mov r2, #0
	str r3, [sp]
	mov r0, #2
	ldr r4, =0x00000944
	str r0, [sp, #4]
	ldr r0, =StageTask_Main
	ldr r1, =Boss4Core__Destructor
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	mov r1, r4
	ldr r2, =0x00000944
	bl MIi_CpuClear16
	ldr r0, =sFireBallCounter
	ldr r0, [r0, #4]
	bl GetTaskWork_
	mov r1, r7
	str r0, [r4, #0x37c]
	mov r0, r4
	mov r2, r6
	mov r3, r5
	bl GameObject__InitFromObject
	ldr r1, =Boss4Core__State_Active
	ldr r0, =Boss4Core__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r0, [r4, #0x18]
	mov r1, #0x1000
	orr r0, r0, #0x10
	str r0, [r4, #0x18]
	ldr r2, [r4, #0x20]
	mov r0, #0
	orr r2, r2, #0x84
	str r2, [r4, #0x20]
	ldr r2, [r4, #0x1c]
	orr r2, r2, #0x9f00
	orr r2, r2, #0x80000
	str r2, [r4, #0x1c]
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	str r6, [r4, #0x44]
	str r5, [r4, #0x48]
	str r0, [r4, #0x4c]
	bl AllocSndHandle
	str r0, [r4, #0x7a0]
	add r0, r4, #0x364
	bl Boss4Stage__LoadAssets
	add r0, r4, #0x218
	mov r1, #0
	mov r2, r1
	bl ObjRect__SetAttackStat
	add r0, r4, #0x218
	mov r1, #2
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	mov r0, #0x10
	str r0, [sp]
	str r0, [sp, #4]
	mov r2, #0x40
	str r2, [sp, #8]
	add r0, r4, #0x218
	sub r1, r2, #0x50
	sub r3, r2, #0x80
	mov r2, r1
	bl ObjRect__SetBox3D
	ldr r1, =Boss4Core__OnDefend
	str r4, [r4, #0x234]
	mov r0, r4
	str r1, [r4, #0x23c]
	bl Boss4Core__DisableHurtBox
	ldr r0, [r4, #0x230]
	mov r1, #0
	orr r3, r0, #0x400
	mov r2, r1
	add r0, r4, #0x258
	str r3, [r4, #0x230]
	bl ObjRect__SetAttackStat
	add r0, r4, #0x258
	mov r1, #2
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	mov r2, #0x40
	mov r0, #0x10
	str r0, [sp]
	stmib sp, {r0, r2}
	sub r1, r2, #0x50
	sub r3, r2, #0x80
	add r0, r4, #0x258
	mov r2, r1
	bl ObjRect__SetBox3D
	ldr r1, =Boss4Core__OnTouch
	str r4, [r4, #0x274]
	mov r0, r4
	str r1, [r4, #0x27c]
	bl Boss4Core__DisableAttackBox
	ldr r0, [r4, #0x270]
	add r5, r4, #0x3c8
	orr r0, r0, #0x400
	str r0, [r4, #0x270]
	ldr r0, =gBossAssetFileList+0x00000008
	mov r3, #0
	stmia sp, {r0, r3}
	ldr r2, =sBoss4EmptyPath
	mov r0, r4
	add r1, r5, #0x400
	bl ObjAction3dNNModelLoad
	mov r3, #0
	ldr r1, =0x000034CC
	str r3, [r4, #0x12c]
	str r1, [r5, #0x418]
	str r1, [r5, #0x41c]
	str r1, [r5, #0x420]
	mov r0, #4
	strb r0, [r5, #0x40a]
	ldr r2, =gGameArchiveStage
	strb r3, [r5, #0x40b]
	add r1, r5, #0x400
	ldr r5, [r2, #0]
	ldr r2, =aBoss4CoreNsbma
	mov r0, r4
	str r5, [sp]
	bl ObjAction3dNNMotionLoad
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	add r0, r4, #0x3c8
	ldr r2, [r4, #0x914]
	add r0, r0, #0x400
	mov r1, #1
	bl BossHelpers__SetAnimation
	ldr r2, =gGameArchiveStage
	ldr r1, =aExc_5
	ldr r2, [r2, #0]
	add r0, sp, #0xc
	bl NNS_FndMountArchive
	add r0, sp, #0xc
	mov r1, #0xc
	bl NNS_FndGetArchiveFileByIndex
	ldr r1, =gBossAssetFileList
	mov r5, r0
	ldr r0, [r1, #8]
	bl NNS_G3dGetTex
	ldr r1, =sBoss4CorePaletteNames
	ldr r1, [r1, #0]
	bl Asset3DSetup_GetPaletteFromName
	mov r1, #5
	str r1, [sp]
	mov r2, #0
	str r0, [sp, #4]
	add r0, r4, #0x3a4
	mov r1, r5
	add r0, r0, #0x400
	mov r3, r2
	bl InitPaletteAnimator
	add r0, r4, #0x3a4
	mov r2, #0
	add r0, r0, #0x400
	mov r1, #1
	mov r3, r2
	bl BossHelpers__SetPaletteAnimations
	add r0, sp, #0xc
	bl NNS_FndUnmountArchive
	mov r0, r4
	bl Boss4Core__Action_Attach
	mov r0, r4
	add sp, sp, #0x74
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// the ship the boss fights on: its deck and its mast's platform hold the player
NONMATCH_FUNC GameObjectTask *Boss4Ship__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

Task *task = CreateStageTask(Boss4Ship__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss4Ship);

Boss4Ship *work = TaskGetWork(task, Boss4Ship);
TaskInitWork16(work);
work->stage = TaskGetWork(sStageTask, Boss4Stage);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss4Ship__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss4Ship__Draw);
work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_SCREEN_RELATIVE | DISPLAY_FLAG_DISABLE_ROTATION;
work->gameWork.objWork.moveFlag |= BOSS4_MOVEFLAGS_SCENERY;
work->gameWork.objWork.scale.x    = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y    = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z    = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.position.x = x;
work->gameWork.objWork.position.y = y;
work->gameWork.objWork.position.z = 0;
work->tiltAmplitude = FLOAT_DEG_TO_IDX(3.0);
work->tiltSpeed     = FLOAT_DEG_TO_IDX(1.0);

Boss4Stage__LoadAssets(&work->assets);

work->collisionWork[0].work.parent    = &work->gameWork.objWork;
work->collisionWork[0].work.diff_data = work->assets.archiveFiles[0];
work->collisionWork[0].work.width     = 576;
work->collisionWork[0].work.height    = 128;
work->collisionWork[0].work.ofst_x    = -336;
work->collisionWork[0].work.ofst_y    = -112;
work->collisionWork[0].work.flag |= STAGE_TASK_OBJCOLLISION_FLAG_ROTATE_USING_TILE_ANGLE;

work->collisionWork[1].work.parent    = &work->gameWork.objWork;
work->collisionWork[1].work.diff_data = StageTask__DefaultDiffData;
work->collisionWork[1].work.width     = 424;
work->collisionWork[1].work.height    = 8;
work->collisionWork[1].work.ofst_x    = -248;
work->collisionWork[1].work.ofst_y    = -335;
work->collisionWork[1].work.attr      = 1;
work->collisionWork[1].work.flag |= STAGE_TASK_OBJCOLLISION_FLAG_ROTATE_USING_TILE_ANGLE;

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniShip, sBoss4EmptyPath, 0, &gBossAssetFileList[2], NULL);
work->gameWork.objWork.obj_3d         = NULL;
work->aniShip.ani.work.scale.x        = BOSS4_MODEL_SCALE;
work->aniShip.ani.work.scale.y        = BOSS4_MODEL_SCALE;
work->aniShip.ani.work.scale.z        = BOSS4_MODEL_SCALE;
work->aniShip.ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
work->aniShip.ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
NNS_G3dRenderObjSetCallBack(&work->aniShip.ani.renderObj, BossHelpers__Model__RenderCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_C);
BossHelpers__Model__Init(work->aniShip.ani.renderObj.resMdl, aMast, BOSS4_MTXSTACK_CENTER, NULL, NULL);

work->shipState = Boss4Ship__Action_Float;

return &work->gameWork;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r3, #0x1500
	mov r7, r0
	mov r6, r1
	mov r5, r2
	mov r2, #0
	str r3, [sp]
	mov r4, #2
	ldr r0, =StageTask_Main
	ldr r1, =Boss4Ship__Destructor
	mov r3, r2
	str r4, [sp, #4]
	mov r4, #0x600
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	mov r1, r4
	mov r2, #0x600
	bl MIi_CpuClear16
	ldr r0, =sFireBallCounter
	ldr r0, [r0, #4]
	bl GetTaskWork_
	mov r1, r7
	str r0, [r4, #0x37c]
	mov r0, r4
	mov r2, r6
	mov r3, r5
	bl GameObject__InitFromObject
	ldr r1, =Boss4Ship__State_Active
	ldr r0, =Boss4Ship__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r0, [r4, #0x18]
	mov r3, #0x1000
	orr r0, r0, #0x10
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	mov r1, #0
	orr r0, r0, #0x180
	str r0, [r4, #0x20]
	ldr r2, [r4, #0x1c]
	add r0, r4, #0x7c
	orr r2, r2, #0x9f00
	str r2, [r4, #0x1c]
	add r2, r0, #0x400
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	str r3, [r4, #0x40]
	str r6, [r4, #0x44]
	str r5, [r4, #0x48]
	str r1, [r4, #0x4c]
	ldr r1, =0x00000222
	add r0, r4, #0x400
	strh r1, [r0, #0x7c]
	mov r0, #0xb6
	strh r0, [r2, #4]
	add r0, r4, #0x364
	bl Boss4Stage__LoadAssets
	str r4, [r4, #0x380]
	add r2, r4, #0x380
	ldr r1, [r4, #0x368]
	mov r0, #0x240
	str r1, [r2, #0x24]
	strh r0, [r2, #0x30]
	mov r1, #0x80
	strh r1, [r2, #0x32]
	sub r0, r1, #0x1d0
	strh r0, [r2, #0x18]
	sub r0, r1, #0xf0
	strh r0, [r2, #0x1a]
	ldr r0, [r2, #0x1c]
	orr r0, r0, #4
	str r0, [r2, #0x1c]
	ldr r0, =StageTask__DefaultDiffData
	str r4, [r4, #0x3e4]
	add r2, r4, #0x3e4
	mov r1, #0x1a8
	str r0, [r2, #0x24]
	mov r0, #8
	strh r1, [r2, #0x30]
	strh r0, [r2, #0x32]
	sub r0, r0, #0x100
	strh r0, [r2, #0x18]
	rsb r0, r1, #0x59
	add r5, r4, #0x84
	strh r0, [r2, #0x1a]
	mov r0, #1
	strh r0, [r2, #0x22]
	ldr r0, [r2, #0x1c]
	ldr r1, =gBossAssetFileList+0x00000010
	orr r0, r0, #4
	str r0, [r2, #0x1c]
	ldr r2, =sBoss4EmptyPath
	mov r0, r4
	str r1, [sp]
	mov r3, #0
	add r1, r5, #0x400
	str r3, [sp, #4]
	bl ObjAction3dNNModelLoad
	mov r2, #0
	ldr r0, =0x000034CC
	str r2, [r4, #0x12c]
	str r0, [r5, #0x418]
	str r0, [r5, #0x41c]
	str r0, [r5, #0x420]
	mov r0, #4
	strb r0, [r5, #0x40a]
	strb r2, [r5, #0x40b]
	mov r0, #3
	ldr r1, =BossHelpers__Model__RenderCallback
	str r0, [sp]
	add r0, r5, #0x490
	mov r3, #6
	bl NNS_G3dRenderObjSetCallBack
	ldr r0, [r5, #0x494]
	mov r3, #0
	ldr r1, =aMast
	mov r2, #0x1e
	str r3, [sp]
	bl BossHelpers__Model__Init
	ldr r1, =Boss4Ship__Action_Float
	mov r0, r4
	str r1, [r4, #0x478]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// a pulley hanging from the ship, on whose rope the player can swing
NONMATCH_FUNC GameObjectTask *Boss4Pulley__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
Task *task = CreateStageTask(Boss4Pulley__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss4Pulley);

Boss4Pulley *work = TaskGetWork(task, Boss4Pulley);
TaskInitWork16(work);
work->stage = TaskGetWork(sStageTask, Boss4Stage);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss4Pulley__State_FollowShip);
SetTaskOutFunc(&work->gameWork.objWork, Boss4Pulley__Draw);
SetTaskCollideFunc(&work->gameWork.objWork, Boss4Pulley__Collide);
work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_SCREEN_RELATIVE | DISPLAY_FLAG_DISABLE_ROTATION;
work->gameWork.objWork.moveFlag |= BOSS4_MOVEFLAGS_SCENERY;
work->gameWork.objWork.scale.x    = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y    = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z    = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.position.x = x;
work->gameWork.objWork.position.y = y;
work->gameWork.objWork.position.z = 0;
work->side = type;

Boss4Stage__LoadAssets(&work->assets);

ObjRect__SetAttackStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], OBS_RECT_WORK_ATTR_NONE, OBS_RECT_HITPOWER_VULNERABLE);
ObjRect__SetDefenceStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_DEFPOWER_DEFAULT);
ObjRect__SetBox3D(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].rect, -12, -12, -8, 12, 12, 8);
work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].parent = &work->gameWork.objWork;
ObjRect__SetOnDefend(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], Boss4Pulley__OnDefend);
work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].flag |= OBS_RECT_WORK_FLAG_ENABLED;

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniPulley, sBoss4EmptyPath, work->side == 0 ? 3 : 2, &gBossAssetFileList[2], NULL);
work->gameWork.objWork.obj_3d           = NULL;
work->aniPulley.ani.work.scale.x        = BOSS4_MODEL_SCALE;
work->aniPulley.ani.work.scale.y        = BOSS4_MODEL_SCALE;
work->aniPulley.ani.work.scale.z        = BOSS4_MODEL_SCALE;
work->aniPulley.ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP_CAMERA3D;
work->aniPulley.ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
NNS_G3dRenderObjSetCallBack(&work->aniPulley.ani.renderObj, BossHelpers__Model__RenderCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_C);
BossHelpers__Model__Init(work->aniPulley.ani.renderObj.resMdl, aCenter2, BOSS4_MTXSTACK_CENTER, NULL, NULL);
MTX_RotY33(&work->aniPulley.ani.work.rotation, FX_SinIdx((u16)FLOAT_DEG_TO_IDX(270.0)), FX_CosIdx((u16)FLOAT_DEG_TO_IDX(270.0)));

Boss4Pulley__Action_Idle(work);

return &work->gameWork;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0xc
	mov r4, #0x1500
	mov r8, r0
	mov r7, r1
	mov r6, r2
	str r4, [sp]
	mov r0, #2
	ldr r4, =0x0000053C
	str r0, [sp, #4]
	ldr r0, =StageTask_Main
	ldr r1, =Boss4Pulley__Destructor
	mov r2, #0
	mov r5, r3
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	mov r1, r4
	ldr r2, =0x0000053C
	bl MIi_CpuClear16
	ldr r0, =sFireBallCounter
	ldr r0, [r0, #4]
	bl GetTaskWork_
	mov r1, r8
	str r0, [r4, #0x37c]
	mov r0, r4
	mov r2, r7
	mov r3, r6
	bl GameObject__InitFromObject
	ldr r1, =Boss4Pulley__State_FollowShip
	ldr r0, =Boss4Pulley__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r0, =Boss4Pulley__Collide
	mov r2, #0x1000
	str r0, [r4, #0x108]
	ldr r0, [r4, #0x18]
	mov r1, #0
	orr r0, r0, #0x10
	str r0, [r4, #0x18]
	ldr r3, [r4, #0x20]
	add r0, r4, #0x364
	orr r3, r3, #0x180
	str r3, [r4, #0x20]
	ldr r3, [r4, #0x1c]
	orr r3, r3, #0x9f00
	str r3, [r4, #0x1c]
	str r2, [r4, #0x38]
	str r2, [r4, #0x3c]
	str r2, [r4, #0x40]
	str r7, [r4, #0x44]
	str r6, [r4, #0x48]
	str r1, [r4, #0x4c]
	str r5, [r4, #0x380]
	bl Boss4Stage__LoadAssets
	add r0, r4, #0x218
	mov r1, #0
	mov r2, r1
	bl ObjRect__SetAttackStat
	add r0, r4, #0x218
	mov r1, #2
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	mov r0, #0xc
	str r0, [sp]
	str r0, [sp, #4]
	mov r2, #8
	str r2, [sp, #8]
	add r0, r4, #0x218
	sub r1, r2, #0x14
	sub r3, r2, #0x10
	mov r2, r1
	bl ObjRect__SetBox3D
	ldr r0, =Boss4Pulley__OnDefend
	str r4, [r4, #0x234]
	str r0, [r4, #0x23c]
	ldr r0, [r4, #0x230]
	ldr r1, =gBossAssetFileList+0x00000010
	orr r0, r0, #4
	str r0, [r4, #0x230]
	ldr r0, [r4, #0x380]
	ldr r2, =sBoss4EmptyPath
	cmp r0, #0
	moveq r3, #3
	str r1, [sp]
	mov r5, #0
	movne r3, #2
	mov r0, r4
	add r1, r4, #0x3c0
	str r5, [sp, #4]
	bl ObjAction3dNNModelLoad
	mov r2, r5
	ldr r0, =0x000034CC
	str r2, [r4, #0x12c]
	str r0, [r4, #0x3d8]
	str r0, [r4, #0x3dc]
	str r0, [r4, #0x3e0]
	mov r0, #8
	strb r0, [r4, #0x3ca]
	ldr r1, =BossHelpers__Model__RenderCallback
	strb r2, [r4, #0x3cb]
	mov r5, #3
	add r0, r4, #0x450
	mov r3, #6
	str r5, [sp]
	bl NNS_G3dRenderObjSetCallBack
	mov r3, #0
	str r3, [sp]
	ldr r0, [r4, #0x454]
	ldr r1, =aCenter2
	mov r2, #0x1e
	bl BossHelpers__Model__Init
	ldr r2, =FX_SinCosTable_+0x00003000
	add r0, r4, #0x3e4
	ldrsh r1, [r2, #0]
	ldrsh r2, [r2, #2]
	bl MTX_RotY33_
	mov r0, r4
	bl Boss4Pulley__Action_Idle
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// a column of fire that rises from where a fire ball lands
NONMATCH_FUNC GameObjectTask *Boss4FireColumn__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

Task *task = CreateStageTask(Boss4FireColumn__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss4FireColumn);

Boss4FireColumn *work = TaskGetWork(task, Boss4FireColumn);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss4FireColumn__State_Burn);
SetTaskOutFunc(&work->gameWork.objWork, Boss4FireColumn__Draw);
work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW | DISPLAY_FLAG_SCREEN_RELATIVE | DISPLAY_FLAG_DISABLE_ROTATION;
work->gameWork.objWork.moveFlag |= BOSS4_MOVEFLAGS_SCENERY;
work->gameWork.objWork.scale.x    = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y    = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z    = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.position.x = x;
work->gameWork.objWork.position.y = y;
work->gameWork.objWork.position.z = 0;

ObjRect__SetAttackStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_HITPOWER_DEFAULT);
ObjRect__SetDefenceStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], OBS_RECT_WORK_ATTR_BODY | OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_HITPOWER_DEFAULT);
ObjRect__SetBox3D(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].rect, -2, -600, -32, 2, 0, 32);
work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].parent = &work->gameWork.objWork;
work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniColumn, aBsef4FcolNsbmd, 0, NULL, gGameArchiveStage);
work->gameWork.objWork.obj_3d           = NULL;
work->aniColumn.ani.work.scale.x        = BOSS4_MODEL_SCALE;
work->aniColumn.ani.work.scale.y        = BOSS4_MODEL_SCALE;
work->aniColumn.ani.work.scale.z        = BOSS4_MODEL_SCALE;
work->aniColumn.ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP_CAMERA3D;
work->aniColumn.ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
if (Boss4Stage__AddFireColumn() == 1)
    CreateAsset3DSetup(work->aniColumn.resources[B3D_ANIM_JOINT_ANIM]);
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->aniColumn, aBsef4FcolNsbca, NULL, gGameArchiveStage);
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->aniColumn, aBsef4FcolNsbma, NULL, gGameArchiveStage);
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->aniColumn, aBsef4FcolNsbta, NULL, gGameArchiveStage);
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->aniColumn, aBsef4FcolNsbtp, NULL, gGameArchiveStage);
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->aniColumn, aBsef4FcolNsbva, NULL, gGameArchiveStage);

return &work->gameWork;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r3, #0x1500
	mov r7, r0
	mov r6, r1
	mov r5, r2
	mov r2, #0
	str r3, [sp]
	mov r0, #2
	ldr r4, =0x000004E8
	str r0, [sp, #4]
	ldr r0, =StageTask_Main
	ldr r1, =Boss4FireColumn__Destructor
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	mov r1, r4
	ldr r2, =0x000004E8
	bl MIi_CpuClear16
	mov r1, r7
	mov r0, r4
	mov r2, r6
	mov r3, r5
	bl GameObject__InitFromObject
	ldr r1, =Boss4FireColumn__State_Burn
	ldr r0, =Boss4FireColumn__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r0, [r4, #0x18]
	mov r2, #0x1000
	orr r0, r0, #0x10
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	mov r1, #0
	orr r0, r0, #0x1a0
	str r0, [r4, #0x20]
	ldr r3, [r4, #0x1c]
	add r0, r4, #0x218
	orr r3, r3, #0x9f00
	str r3, [r4, #0x1c]
	str r2, [r4, #0x38]
	str r2, [r4, #0x3c]
	str r2, [r4, #0x40]
	str r6, [r4, #0x44]
	str r5, [r4, #0x48]
	str r1, [r4, #0x4c]
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	add r0, r4, #0x218
	mov r1, #3
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	mov r0, #2
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r3, #0x20
	str r3, [sp, #8]
	add r0, r4, #0x218
	sub r1, r3, #0x22
	sub r2, r3, #0x278
	sub r3, r3, #0x40
	bl ObjRect__SetBox3D
	str r4, [r4, #0x234]
	ldr r0, [r4, #0x230]
	bic r0, r0, #4
	str r0, [r4, #0x230]
	mov r3, #0
	ldr r0, =gGameArchiveStage
	str r3, [sp]
	ldr r5, [r0, #0]
	ldr r2, =aBsef4FcolNsbmd
	mov r0, r4
	add r1, r4, #0x36c
	str r5, [sp, #4]
	bl ObjAction3dNNModelLoad
	mov r1, #0
	ldr r0, =0x000034CC
	str r1, [r4, #0x12c]
	str r0, [r4, #0x384]
	str r0, [r4, #0x388]
	str r0, [r4, #0x38c]
	mov r0, #8
	strb r0, [r4, #0x376]
	strb r1, [r4, #0x377]
	bl Boss4Stage__AddFireColumn
	cmp r0, #1
	bne _0216C57C
	ldr r0, [r4, #0x4b0]
	bl CreateAsset3DSetup
_0216C57C:
	ldr r0, =gGameArchiveStage
	ldr r2, =aBsef4FcolNsbca
	ldr r5, [r0, #0]
	mov r0, r4
	add r1, r4, #0x36c
	mov r3, #0
	str r5, [sp]
	bl ObjAction3dNNMotionLoad
	ldr r0, =gGameArchiveStage
	ldr r2, =aBsef4FcolNsbma
	ldr r5, [r0, #0]
	mov r0, r4
	add r1, r4, #0x36c
	mov r3, #0
	str r5, [sp]
	bl ObjAction3dNNMotionLoad
	ldr r0, =gGameArchiveStage
	ldr r2, =aBsef4FcolNsbta
	ldr r5, [r0, #0]
	mov r0, r4
	add r1, r4, #0x36c
	mov r3, #0
	str r5, [sp]
	bl ObjAction3dNNMotionLoad
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	add r1, r4, #0x36c
	str r2, [sp]
	ldr r2, =aBsef4FcolNsbtp
	mov r3, #0
	bl ObjAction3dNNMotionLoad
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	add r1, r4, #0x36c
	str r2, [sp]
	ldr r2, =aBsef4FcolNsbva
	mov r3, #0
	bl ObjAction3dNNMotionLoad
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// a fire ball falling on the ship; parity spreads the ground checks over two frames
NONMATCH_FUNC GameObjectTask *Boss4FireBall__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
Task *task = CreateStageTask(Boss4FireBall__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss4FireBall);

Boss4FireBall *work = TaskGetWork(task, Boss4FireBall);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss4FireBall__State_Move);
SetTaskOutFunc(&work->gameWork.objWork, Boss4FireBall__Draw);
work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW | DISPLAY_FLAG_SCREEN_RELATIVE | DISPLAY_FLAG_DISABLE_ROTATION;
work->gameWork.objWork.moveFlag |= BOSS4_MOVEFLAGS_SCENERY;
work->gameWork.objWork.scale.x    = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y    = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z    = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.position.x = x;
work->gameWork.objWork.position.y = y;
work->gameWork.objWork.position.z = 0;
work->frameParity                 = type;

ObjRect__SetAttackStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_HITPOWER_DEFAULT);
ObjRect__SetDefenceStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], OBS_RECT_WORK_ATTR_BODY | OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_HITPOWER_DEFAULT);
ObjRect__SetBox3D(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].rect, -12, -24, -4, 12, 0, 4);
work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].parent = &work->gameWork.objWork;
work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].flag |= OBS_RECT_WORK_FLAG_ENABLED;

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniBall, aBsef4FballNsbm, 0, NULL, gGameArchiveStage);
work->gameWork.objWork.obj_3d         = NULL;
work->aniBall.ani.work.scale.x        = BOSS4_FIREBALL_SCALE;
work->aniBall.ani.work.scale.y        = BOSS4_FIREBALL_SCALE;
work->aniBall.ani.work.scale.z        = BOSS4_FIREBALL_SCALE;
work->aniBall.ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP_CAMERA3D;
work->aniBall.ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
if (Boss4Stage__AddFireBall() == 1)
    CreateAsset3DSetup(work->aniBall.resources[B3D_ANIM_JOINT_ANIM]);
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->aniBall, aBsef4FballNsbc, NULL, gGameArchiveStage);
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->aniBall, aBsef4FballNsbm_0, NULL, gGameArchiveStage);
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->aniBall, aBsef4FballNsbt, NULL, gGameArchiveStage);
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->aniBall, aBsef4FballNsbt_0, NULL, gGameArchiveStage);
BossHelpers__SetAnimation(&work->aniBall.ani, B3D_ANIM_JOINT_ANIM, work->aniBall.resources[B3D_ANIM_MAT_ANIM], 0, NULL, FALSE);
BossHelpers__SetAnimation(&work->aniBall.ani, B3D_ANIM_MAT_ANIM, work->aniBall.resources[B3D_ANIM_PAT_ANIM], 0, NULL, FALSE);
BossHelpers__SetAnimation(&work->aniBall.ani, B3D_ANIM_TEX_ANIM, work->aniBall.resources[B3D_ANIM_VIS_ANIM], 0, NULL, FALSE);
const NNSG3dResTex *texture = NNS_G3dGetTex(work->aniBall.resources[B3D_ANIM_JOINT_ANIM]);
BossHelpers__SetAnimation(&work->aniBall.ani, B3D_ANIM_PAT_ANIM, work->aniBall.resources[B3D_ANIM_TEX_ANIM], 0, texture, FALSE);
work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

return &work->gameWork;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0xc
	mov r4, #0x1500
	mov r8, r0
	mov r7, r1
	mov r6, r2
	str r4, [sp]
	mov r0, #2
	ldr r4, =0x000004EC
	str r0, [sp, #4]
	ldr r0, =StageTask_Main
	ldr r1, =Boss4FireBall__Destructor
	mov r2, #0
	mov r5, r3
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	mov r1, r4
	ldr r2, =0x000004EC
	bl MIi_CpuClear16
	mov r1, r8
	mov r0, r4
	mov r2, r7
	mov r3, r6
	bl GameObject__InitFromObject
	ldr r1, =Boss4FireBall__State_Move
	ldr r0, =Boss4FireBall__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r0, [r4, #0x18]
	mov r2, #0x1000
	orr r0, r0, #0x10
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	mov r1, #0
	orr r0, r0, #0x1a0
	str r0, [r4, #0x20]
	ldr r3, [r4, #0x1c]
	add r0, r4, #0x300
	orr r3, r3, #0x9f00
	str r3, [r4, #0x1c]
	str r2, [r4, #0x38]
	str r2, [r4, #0x3c]
	str r2, [r4, #0x40]
	str r7, [r4, #0x44]
	str r6, [r4, #0x48]
	str r1, [r4, #0x4c]
	strh r5, [r0, #0x6c]
	add r0, r4, #0x218
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	add r0, r4, #0x218
	mov r1, #3
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	mov r0, #0xc
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r3, #4
	str r3, [sp, #8]
	add r0, r4, #0x218
	sub r1, r3, #0x10
	sub r2, r3, #0x1c
	sub r3, r3, #8
	bl ObjRect__SetBox3D
	str r4, [r4, #0x234]
	ldr r0, [r4, #0x230]
	orr r0, r0, #4
	str r0, [r4, #0x230]
	mov r3, #0
	ldr r0, =gGameArchiveStage
	str r3, [sp]
	ldr r5, [r0, #0]
	ldr r2, =aBsef4FballNsbm
	mov r0, r4
	add r1, r4, #0x370
	str r5, [sp, #4]
	bl ObjAction3dNNModelLoad
	mov r1, #0
	ldr r0, =0x00001A66
	str r1, [r4, #0x12c]
	str r0, [r4, #0x388]
	str r0, [r4, #0x38c]
	str r0, [r4, #0x390]
	mov r0, #8
	strb r0, [r4, #0x37a]
	strb r1, [r4, #0x37b]
	bl Boss4Stage__AddFireBall
	cmp r0, #1
	bne _0216C7E0
	ldr r0, [r4, #0x4b4]
	bl CreateAsset3DSetup
_0216C7E0:
	ldr r0, =gGameArchiveStage
	ldr r2, =aBsef4FballNsbc
	ldr r5, [r0, #0]
	mov r0, r4
	add r1, r4, #0x370
	mov r3, #0
	str r5, [sp]
	bl ObjAction3dNNMotionLoad
	ldr r0, =gGameArchiveStage
	ldr r2, =aBsef4FballNsbm_0
	ldr r5, [r0, #0]
	mov r0, r4
	add r1, r4, #0x370
	mov r3, #0
	str r5, [sp]
	bl ObjAction3dNNMotionLoad
	ldr r0, =gGameArchiveStage
	ldr r2, =aBsef4FballNsbt
	ldr r5, [r0, #0]
	mov r0, r4
	add r1, r4, #0x370
	mov r3, #0
	str r5, [sp]
	bl ObjAction3dNNMotionLoad
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	add r1, r4, #0x370
	str r2, [sp]
	ldr r2, =aBsef4FballNsbt_0
	mov r3, #0
	bl ObjAction3dNNMotionLoad
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0x370
	ldr r2, [r4, #0x4b8]
	mov r3, r1
	bl BossHelpers__SetAnimation
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	add r0, r4, #0x370
	mov r1, #1
	ldr r2, [r4, #0x4bc]
	bl BossHelpers__SetAnimation
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	add r0, r4, #0x370
	mov r1, #3
	ldr r2, [r4, #0x4c4]
	bl BossHelpers__SetAnimation
	ldr r0, [r4, #0x4b4]
	bl NNS_G3dGetTex
	str r0, [sp]
	mov r3, #0
	str r3, [sp, #4]
	add r0, r4, #0x370
	mov r1, #2
	ldr r2, [r4, #0x4c0]
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #4
	str r1, [r4, #0x20]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// loads the far background and the boss's files from the stage's archive
NONMATCH_FUNC void Boss4Stage__LoadAssets(Boss4Assets *assets)
{
#ifdef NON_MATCHING
NNSFndArchive arc;

assets->background = MapFarSys__GetAsset();

NNS_FndMountArchive(&arc, aExc_5, gGameArchiveStage);
assets->archiveFiles[0] = NNS_FndGetArchiveFileByIndex(&arc, 10);
assets->archiveFiles[1] = NNS_FndGetArchiveFileByIndex(&arc, 11);
assets->archiveFiles[2] = NNS_FndGetArchiveFileByIndex(&arc, 7);
assets->archiveFiles[3] = NNS_FndGetArchiveFileByIndex(&arc, 8);
assets->archiveFiles[4] = NNS_FndGetArchiveFileByIndex(&arc, 9);
NNS_FndUnmountArchive(&arc);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #0x68
	mov r4, r0
	bl MapFarSys__GetAsset
	str r0, [r4]
	ldr r1, =gGameArchiveStage
	add r0, sp, #0
	ldr r2, [r1, #0]
	ldr r1, =aExc_5
	bl NNS_FndMountArchive
	add r0, sp, #0
	mov r1, #0xa
	bl NNS_FndGetArchiveFileByIndex
	str r0, [r4, #4]
	add r0, sp, #0
	mov r1, #0xb
	bl NNS_FndGetArchiveFileByIndex
	str r0, [r4, #8]
	add r0, sp, #0
	mov r1, #7
	bl NNS_FndGetArchiveFileByIndex
	str r0, [r4, #0xc]
	add r0, sp, #0
	mov r1, #8
	bl NNS_FndGetArchiveFileByIndex
	str r0, [r4, #0x10]
	add r0, sp, #0
	mov r1, #9
	bl NNS_FndGetArchiveFileByIndex
	str r0, [r4, #0x14]
	add r0, sp, #0
	bl NNS_FndUnmountArchive
	add sp, sp, #0x68
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the boss's phase, from how much health is left
NONMATCH_FUNC u16 Boss4Stage__GetBossPhase(Boss4Stage *work)
{
#ifdef NON_MATCHING
s16 health = work->health;

u16 i;
for (i = 0; i < BOSS4_PHASE_COUNT - 1; i++)
{
    if (((const u16 *)sBoss4PhaseHealth)[i] <= health)
        return i;
}

return i;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrsh r3, [r0, #0x94]
	ldr r2, =sBoss4PhaseHealth
	mov r0, #0
_0216C9C0:
	mov r1, r0, lsl #1
	ldrh r1, [r2, r1]
	cmp r1, r3
	bxle lr
	add r0, r0, #1
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #3
	blo _0216C9C0
	bx lr
// clang-format on
#endif
}

// how much health a hit takes
NONMATCH_FUNC u16 Boss4Stage__GetHitDamage(void)
{
#ifdef NON_MATCHING
return ((const u16 *)sBoss4HitDamage)[gameState.difficulty];
#else
    // clang-format off
	ldr r0, =gameState
	ldr r1, =sBoss4HitDamage
	ldr r0, [r0, #0x18]
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	bx lr
// clang-format on
#endif
}

// how fast the first swing of the sword plays
NONMATCH_FUNC s16 Boss4Stage__GetSlashSpeed(Boss4Stage *work)
{
#ifdef NON_MATCHING
if (gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
    return ((const s16 *)sBoss4SlashSpeed)[8 + gameState.difficulty * 4 + BOSS4_PHASE_4];

return ((const s16 *)sBoss4SlashSpeed)[gameState.difficulty * 4 + Boss4Stage__GetBossPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r2, [r1, #0x70]
	cmpeq r2, #0xf
	bne _0216CA3C
	ldr r1, [r1, #0x18]
	ldr r0, =_02179F26
	mov r1, r1, lsl #3
	ldrsh r0, [r0, r1]
	ldmia sp!, {r3, pc}
_0216CA3C:
	bl Boss4Stage__GetBossPhase
	ldr r1, =gameState
	ldr r2, =sBoss4SlashSpeed
	ldr r3, [r1, #0x18]
	mov r1, r0, lsl #1
	add r0, r2, r3, lsl #3
	ldrsh r0, [r1, r0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// how fast the kick plays
NONMATCH_FUNC s16 Boss4Stage__GetKickSpeed(Boss4Stage *work)
{
#ifdef NON_MATCHING
if (gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
    return ((const s16 *)sBoss4KickSpeed)[8 + gameState.difficulty * 4 + BOSS4_PHASE_4];

return ((const s16 *)sBoss4KickSpeed)[gameState.difficulty * 4 + Boss4Stage__GetBossPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r2, [r1, #0x70]
	cmpeq r2, #0xf
	bne _0216CA98
	ldr r1, [r1, #0x18]
	ldr r0, =_02179F56
	mov r1, r1, lsl #3
	ldrsh r0, [r0, r1]
	ldmia sp!, {r3, pc}
_0216CA98:
	bl Boss4Stage__GetBossPhase
	ldr r1, =gameState
	ldr r2, =sBoss4KickSpeed
	ldr r3, [r1, #0x18]
	mov r1, r0, lsl #1
	add r0, r2, r3, lsl #3
	ldrsh r0, [r1, r0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// how fast the third blow plays
NONMATCH_FUNC s16 Boss4Stage__GetFinisherSpeed(Boss4Stage *work)
{
#ifdef NON_MATCHING
if (gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
    return ((const s16 *)sBoss4FinisherSpeed)[8 + gameState.difficulty * 4 + BOSS4_PHASE_4];

return ((const s16 *)sBoss4FinisherSpeed)[gameState.difficulty * 4 + Boss4Stage__GetBossPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r2, [r1, #0x70]
	cmpeq r2, #0xf
	bne _0216CAF4
	ldr r1, [r1, #0x18]
	ldr r0, =_02179EE6
	mov r1, r1, lsl #3
	ldrsh r0, [r0, r1]
	ldmia sp!, {r3, pc}
_0216CAF4:
	bl Boss4Stage__GetBossPhase
	ldr r1, =gameState
	ldr r2, =sBoss4FinisherSpeed
	ldr r3, [r1, #0x18]
	mov r1, r0, lsl #1
	add r0, r2, r3, lsl #3
	ldrsh r0, [r1, r0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// frames the boss stays dazed after being staggered
NONMATCH_FUNC u16 Boss4Stage__GetDazeTime(Boss4Stage *work)
{
#ifdef NON_MATCHING
if (gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
    return ((const u16 *)sBoss4DazeTime)[gameState.difficulty * 4 + BOSS4_PHASE_4];

return ((const u16 *)sBoss4DazeTime)[gameState.difficulty * 4 + Boss4Stage__GetBossPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r2, [r1, #0x70]
	cmpeq r2, #0xf
	bne _0216CB50
	ldr r1, [r1, #0x18]
	ldr r0, =_02179EF6
	mov r1, r1, lsl #3
	ldrh r0, [r0, r1]
	ldmia sp!, {r3, pc}
_0216CB50:
	bl Boss4Stage__GetBossPhase
	ldr r1, =gameState
	ldr r2, =sBoss4DazeTime
	ldr r3, [r1, #0x18]
	mov r1, r0, lsl #1
	add r0, r2, r3, lsl #3
	ldrh r0, [r1, r0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// hits it takes to stagger the boss
NONMATCH_FUNC u16 Boss4Stage__GetHitsToStagger(Boss4Stage *work)
{
#ifdef NON_MATCHING
UNUSED(work);

if (gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
    return ((const u16 *)sBoss4HitsToStaggerRematch)[gameState.difficulty];

return ((const u16 *)sBoss4HitsToStagger)[gameState.difficulty];
#else
    // clang-format off
	ldr r0, =gameState
	ldr r1, [r0, #0x14]
	cmp r1, #3
	ldreq r1, [r0, #0x70]
	cmpeq r1, #0xf
	bne _0216CBA8
	ldr r1, [r0, #0x18]
	ldr r0, =sBoss4HitsToStaggerRematch
	mov r1, r1, lsl #1
	ldrh r0, [r0, r1]
	bx lr
_0216CBA8:
	ldr r0, =gameState
	ldr r1, =sBoss4HitsToStagger
	ldr r0, [r0, #0x18]
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	bx lr
// clang-format on
#endif
}

// one of the phase's four counts, at random
NONMATCH_FUNC u16 Boss4Stage__GetSlashCount(Boss4Stage *work)
{
#ifdef NON_MATCHING
u16 pick = mtMathRandRepeat(4);

return ((const u16 *)sBoss4SlashCount)[Boss4Stage__GetBossPhase(work) * 4 + pick];
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr ip, [r3]
	ldr r2, =0x3C6EF35F
	mla r2, ip, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	str r2, [r3]
	mov r4, r1, lsr #0x10
	bl Boss4Stage__GetBossPhase
	ldr r2, =sBoss4SlashCount
	mov r1, r4, lsl #0x1e
	mov r1, r1, lsr #0x1d
	add r0, r2, r0, lsl #3
	ldrh r0, [r1, r0]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// fire balls in one attack, picked at random for the phase
NONMATCH_FUNC u16 Boss4Stage__GetFireBallShotCount(Boss4Stage *work)
{
#ifdef NON_MATCHING
if (gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
{
    return ((const u16 *)sBoss4FireBallShotCount)[BOSS4_PHASE_4 * 4 + mtMathRandRepeat(4)];
}
else
{
    u16 pick = mtMathRandRepeat(4);

    return ((const u16 *)sBoss4FireBallShotCount)[Boss4Stage__GetBossPhase(work) * 4 + pick];
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r1, [r1, #0x70]
	cmpeq r1, #0xf
	bne _0216CC74
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr ip, [r2]
	ldr r1, =0x3C6EF35F
	ldr r3, =_02179F78
	mla r1, ip, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x1e
	mov r0, r0, lsr #0x1d
	str r1, [r2]
	ldrh r0, [r3, r0]
	ldmia sp!, {r4, pc}
_0216CC74:
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr ip, [r3]
	ldr r2, =0x3C6EF35F
	mla r2, ip, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	str r2, [r3]
	mov r4, r1, lsr #0x10
	bl Boss4Stage__GetBossPhase
	ldr r2, =sBoss4FireBallShotCount
	mov r1, r4, lsl #0x1e
	mov r1, r1, lsr #0x1d
	add r0, r2, r0, lsl #3
	ldrh r0, [r1, r0]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// frames the loose pieces follow the player before they drop
NONMATCH_FUNC u16 Boss4Stage__GetAimTime(Boss4Stage *work)
{
#ifdef NON_MATCHING
if (gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
    return ((const u16 *)sBoss4AimTime)[gameState.difficulty * 4 + BOSS4_PHASE_4];

return ((const u16 *)sBoss4AimTime)[gameState.difficulty * 4 + Boss4Stage__GetBossPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r2, [r1, #0x70]
	cmpeq r2, #0xf
	bne _0216CCFC
	ldr r1, [r1, #0x18]
	ldr r0, =_02179F36
	mov r1, r1, lsl #3
	ldrh r0, [r0, r1]
	ldmia sp!, {r3, pc}
_0216CCFC:
	bl Boss4Stage__GetBossPhase
	ldr r1, =gameState
	ldr r2, =sBoss4AimTime
	ldr r3, [r1, #0x18]
	mov r1, r0, lsl #1
	add r0, r2, r3, lsl #3
	ldrh r0, [r1, r0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// how likely it goes after a player in another quarter by breaking apart, out of 4096
NONMATCH_FUNC s16 Boss4Stage__GetBreakApartChance(Boss4Stage *work)
{
#ifdef NON_MATCHING
if (gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
    return ((const s16 *)sBoss4BreakApartChance)[gameState.difficulty * 4 + BOSS4_PHASE_4];

return ((const s16 *)sBoss4BreakApartChance)[gameState.difficulty * 4 + Boss4Stage__GetBossPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r2, [r1, #0x70]
	cmpeq r2, #0xf
	bne _0216CD58
	ldr r1, [r1, #0x18]
	ldr r0, =_02179F06
	mov r1, r1, lsl #3
	ldrsh r0, [r0, r1]
	ldmia sp!, {r3, pc}
_0216CD58:
	bl Boss4Stage__GetBossPhase
	ldr r1, =gameState
	ldr r2, =sBoss4BreakApartChance
	ldr r3, [r1, #0x18]
	mov r1, r0, lsl #1
	add r0, r2, r3, lsl #3
	ldrsh r0, [r1, r0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// how fast the boss gets up to speed
NONMATCH_FUNC fx32 Boss4Stage__GetWalkAcceleration(void)
{
#ifdef NON_MATCHING
if (gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
    return 0x133;
else
    return 0xCC;
#else
    // clang-format off
	ldr r0, =gameState
	ldr r1, [r0, #0x14]
	cmp r1, #3
	ldreq r0, [r0, #0x70]
	cmpeq r0, #0xf
	ldreq r0, =0x00000133
	movne r0, #0xcc
	bx lr
// clang-format on
#endif
}

// how fast it stops
NONMATCH_FUNC fx32 Boss4Stage__GetWalkDeceleration(void)
{
#ifdef NON_MATCHING
if (gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
    return 0x4CC;
else
    return 0x333;
#else
    // clang-format off
	ldr r0, =gameState
	ldr r1, [r0, #0x14]
	cmp r1, #3
	ldreq r0, [r0, #0x70]
	cmpeq r0, #0xf
	ldreq r0, =0x000004CC
	ldrne r0, =0x00000333
	bx lr
// clang-format on
#endif
}

// how fast it brakes when it steers the other way
NONMATCH_FUNC fx32 Boss4Stage__GetTurnAcceleration(void)
{
#ifdef NON_MATCHING
if (gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
    return 0x733;
else
    return 0x4CC;
#else
    // clang-format off
	ldr r0, =gameState
	ldr r1, [r0, #0x14]
	cmp r1, #3
	ldreq r0, [r0, #0x70]
	cmpeq r0, #0xf
	ldreq r0, =0x00000733
	ldrne r0, =0x000004CC
	bx lr
// clang-format on
#endif
}

// its top walking speed
NONMATCH_FUNC fx32 Boss4Stage__GetWalkTopSpeed(void)
{
#ifdef NON_MATCHING
if (gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
    return 0x3000;
else
    return 0x2000;
#else
    // clang-format off
	ldr r0, =gameState
	ldr r1, [r0, #0x14]
	cmp r1, #3
	ldreq r0, [r0, #0x70]
	cmpeq r0, #0xf
	moveq r0, #0x3000
	movne r0, #0x2000
	bx lr
// clang-format on
#endif
}

// which quarter of the arena the object is in: 1 and 2 below, 3 and 4 above, 0 for a dying player
NONMATCH_FUNC s32 Boss4Stage__GetArenaQuarter(StageTask *obj)
{
#ifdef NON_MATCHING
if (obj->objType == STAGE_OBJ_TYPE_PLAYER)
{
    s16 action = ((Player *)obj)->actionState;
    if (action == PLAYER_ACTION_DEATH_01 || action == PLAYER_ACTION_DEATH_02)
        return 0;
}

fx32 x = obj->position.x;
if (obj->position.y < BOSS4_ARENA_FLOOR_SPLIT_Y)
{
    if (x < BOSS4_ARENA_MIDDLE_X)
        return 3;
    else
        return 4;
}
else
{
    if (x < BOSS4_ARENA_MIDDLE_X)
        return 1;
    else
        return 2;
}
#else
    // clang-format off
	ldrh r1, [r0, #0]
	cmp r1, #1
	bne _0216CE50
	add r1, r0, #0x500
	ldrsh r1, [r1, #0xd4]
	cmp r1, #0x10
	cmpne r1, #0x11
	bne _0216CE50
	mov r0, #0
	bx lr
_0216CE50:
	ldr r1, [r0, #0x48]
	ldr r0, [r0, #0x44]
	cmp r1, #0x280000
	bge _0216CE70
	cmp r0, #0x200000
	movlt r0, #3
	movge r0, #4
	bx lr
_0216CE70:
	cmp r0, #0x200000
	movlt r0, #1
	movge r0, #2
	bx lr
// clang-format on
#endif
}

// the screen shake moves the boss arena's camera too
NONMATCH_FUNC void Boss4Stage__HandleCameraShake(void)
{
#ifdef NON_MATCHING
BossArenaCamera *camera = BossArena__GetCamera(1);
s32 shakeX = GetScreenShakeOffsetX();
BossArena__SetNextPos(camera, shakeX, GetScreenShakeOffsetY(), 0);

camera = BossArena__GetCamera(2);
shakeX = GetScreenShakeOffsetX();
BossArena__SetNextPos(camera, shakeX, GetScreenShakeOffsetY(), 0);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r0, #1
	bl BossArena__GetCamera
	mov r5, r0
	bl GetScreenShakeOffsetX
	mov r4, r0
	bl GetScreenShakeOffsetY
	mov r1, r4
	mov r2, r0
	mov r0, r5
	mov r3, #0
	bl BossArena__SetNextPos
	mov r0, #2
	bl BossArena__GetCamera
	mov r5, r0
	bl GetScreenShakeOffsetX
	mov r4, r0
	bl GetScreenShakeOffsetY
	mov r1, r4
	mov r2, r0
	mov r0, r5
	mov r3, #0
	bl BossArena__SetNextPos
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// keeps the camera's margins for the screen the player is on
NONMATCH_FUNC void Boss4Stage__HandleCameraBounds(void)
{
#ifdef NON_MATCHING
if (SwapBuffer3D_GetPrimaryScreen() != 0)
{
    BossArena__SetBoundsY(0x1C, 0x1C);
    BossArena__SetBoundsX(0, -0x46);
}
else
{
    BossArena__SetBoundsY(0, 0x1C);
    BossArena__SetBoundsX(0, -0x12C);
}
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	beq _0216CF0C
	mov r0, #0x1c
	mov r1, r0
	bl BossArena__SetBoundsY
	mov r0, #0
	sub r1, r0, #0x46
	bl BossArena__SetBoundsX
	ldmia sp!, {r3, pc}
_0216CF0C:
	mov r0, #0
	mov r1, #0x1c
	bl BossArena__SetBoundsY
	mov r0, #0
	sub r1, r0, #0x12c
	bl BossArena__SetBoundsX
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// the HUD goes to the screen where the boss is not
NONMATCH_FUNC void Boss4Stage__HandleHUDScreen(Boss4Stage *work)
{
#ifdef NON_MATCHING
switch (work->boss->ai.playerArea)
{
    case 1:
    case 2:
        SetHUDActiveScreen(1);
        break;

    case 3:
    case 4:
        SetHUDActiveScreen(0);
        break;
}
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r0, [r0, #0x37c]
	ldr r0, [r0, #0x798]
	cmp r0, #4
	addls pc, pc, r0, lsl #2
	ldmia sp!, {r3, pc}
_0216CF40:
	ldmia sp!, {r3, pc}
	b _0216CF54
	b _0216CF54
	b _0216CF60
	b _0216CF60
_0216CF54:
	mov r0, #1
	bl SetHUDActiveScreen
	ldmia sp!, {r3, pc}
_0216CF60:
	mov r0, #0
	bl SetHUDActiveScreen
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// keeps an object between the two ends of the deck, which move as the ship tilts
NONMATCH_FUNC void Boss4Stage__ClampToDeck(Boss4Stage *work, StageTask *obj)
{
#ifdef NON_MATCHING
s16 tilt = work->ship->gameWork.objWork.dir.z;

fx32 minX = 0x8000;
fx32 maxX = 0x21C000;
if (tilt > 0)
    minX += tilt << 5;
else if (tilt < 0)
    maxX += tilt << 5;

if (minX > obj->position.x + FX32_FROM_WHOLE(obj->hitboxRect.left))
{
    if (obj->velocity.x < 0)
        obj->velocity.x = 0;

    obj->flow.x = minX - (obj->position.x + FX32_FROM_WHOLE(obj->hitboxRect.left));
}
else if (maxX < obj->position.x + FX32_FROM_WHOLE(obj->hitboxRect.right))
{
    if (obj->velocity.x > 0)
        obj->velocity.x = 0;

    obj->flow.x = maxX - (obj->position.x + FX32_FROM_WHOLE(obj->hitboxRect.right));
}
#else
    // clang-format off
	ldr r0, [r0, #0x384]
	mov r3, #0x8000
	ldrsh r0, [r0, #0x34]
	mov ip, #0x21c000
	cmp r0, #0
	addgt r3, r3, r0, lsl #5
	bgt _0216CF8C
	addlt ip, ip, r0, lsl #5
_0216CF8C:
	ldrsh r0, [r1, #0xec]
	ldr r2, [r1, #0x44]
	add r0, r2, r0, lsl #12
	cmp r3, r0
	ble _0216CFC8
	ldr r0, [r1, #0x98]
	cmp r0, #0
	movlt r0, #0
	strlt r0, [r1, #0x98]
	ldrsh r0, [r1, #0xec]
	ldr r2, [r1, #0x44]
	add r0, r2, r0, lsl #12
	sub r0, r3, r0
	str r0, [r1, #0xb0]
	bx lr
_0216CFC8:
	ldrsh r0, [r1, #0xf0]
	add r0, r2, r0, lsl #12
	cmp ip, r0
	bxge lr
	ldr r0, [r1, #0x98]
	cmp r0, #0
	movgt r0, #0
	strgt r0, [r1, #0x98]
	ldrsh r0, [r1, #0xf0]
	ldr r2, [r1, #0x44]
	add r0, r2, r0, lsl #12
	sub r0, ip, r0
	str r0, [r1, #0xb0]
	bx lr
// clang-format on
#endif
}

// counts the fire balls alive; they share one model
NONMATCH_FUNC s16 Boss4Stage__AddFireBall(void)
{
#ifdef NON_MATCHING
Boss4Stage *work = TaskGetWork(sStageTask, Boss4Stage);

return ++work->fireBallCount;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r0, =sFireBallCounter
	ldr r0, [r0, #4]
	bl GetTaskWork_
	add r0, r0, #0x300
	ldrsh r1, [r0, #0xce]
	add r1, r1, #1
	strh r1, [r0, #0xce]
	ldrsh r0, [r0, #0xce]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// counts one fire ball out, -1 when the stage is already gone
NONMATCH_FUNC s16 Boss4Stage__RemoveFireBall(void)
{
#ifdef NON_MATCHING
if (sStageTask == NULL)
    return -1;

Boss4Stage *work = TaskGetWork(sStageTask, Boss4Stage);

return --work->fireBallCount;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r0, =sFireBallCounter
	ldr r0, [r0, #4]
	cmp r0, #0
	mvneq r0, #0
	ldmeqia sp!, {r3, pc}
	bl GetTaskWork_
	add r0, r0, #0x300
	ldrsh r1, [r0, #0xce]
	sub r1, r1, #1
	strh r1, [r0, #0xce]
	ldrsh r0, [r0, #0xce]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// counts the columns of fire alive; they share one model
NONMATCH_FUNC s16 Boss4Stage__AddFireColumn(void)
{
#ifdef NON_MATCHING
Boss4Stage *work = TaskGetWork(sStageTask, Boss4Stage);

return ++work->fireColumnCount;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r0, =sFireBallCounter
	ldr r0, [r0, #4]
	bl GetTaskWork_
	add r0, r0, #0x300
	ldrsh r1, [r0, #0xd0]
	add r1, r1, #1
	strh r1, [r0, #0xd0]
	ldrsh r0, [r0, #0xd0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// counts one column out, -1 when the stage is already gone
NONMATCH_FUNC s16 Boss4Stage__RemoveFireColumn(void)
{
#ifdef NON_MATCHING
if (sStageTask == NULL)
    return -1;

Boss4Stage *work = TaskGetWork(sStageTask, Boss4Stage);

return --work->fireColumnCount;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r0, =sFireBallCounter
	ldr r0, [r0, #4]
	cmp r0, #0
	mvneq r0, #0
	ldmeqia sp!, {r3, pc}
	bl GetTaskWork_
	add r0, r0, #0x300
	ldrsh r1, [r0, #0xd0]
	sub r1, r1, #1
	strh r1, [r0, #0xd0]
	ldrsh r0, [r0, #0xd0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// every frame: camera, lights, and everyone kept on the ship's deck
NONMATCH_FUNC void Boss4Stage__State_Active(Boss4Stage *work)
{
#ifdef NON_MATCHING
Boss4Stage__HandleCameraShake();
BossHelpers__ProcessLights(&work->lightConfig);
Boss4Stage__ClampToDeck(work, &gPlayer->objWork);
Boss4Stage__ClampToDeck(work, &work->boss->gameWork.objWork);
Boss4Stage__HandleHUDScreen(work);

gPlayer->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS;
gPlayer->playerFlag &= ~PLAYER_FLAG_CHECK_WALL_CRUSH;
gPlayer->playerFlag |= PLAYER_FLAG_DISABLE_OBJ_CRUSH_CHECK;

work->stageState(work);

Boss4Stage__HandleCameraBounds();
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss4Stage__HandleCameraShake
	add r0, r4, #0x39c
	bl BossHelpers__ProcessLights
	ldr r1, =gPlayer
	mov r0, r4
	ldr r1, [r1, #0]
	bl Boss4Stage__ClampToDeck
	ldr r1, [r4, #0x37c]
	mov r0, r4
	bl Boss4Stage__ClampToDeck
	mov r0, r4
	bl Boss4Stage__HandleHUDScreen
	ldr r1, =gPlayer
	mov r0, r4
	ldr r3, [r1, #0]
	ldr r2, [r3, #0x1c]
	orr r2, r2, #0x1000
	str r2, [r3, #0x1c]
	ldr r3, [r1, #0]
	ldr r2, [r3, #0x5d8]
	bic r2, r2, #0x800
	str r2, [r3, #0x5d8]
	ldr r2, [r1, #0]
	ldr r1, [r2, #0x5d8]
	orr r1, r1, #0x1000
	str r1, [r2, #0x5d8]
	ldr r1, [r4, #0x390]
	blx r1
	mov r0, r4
	bl Boss4Stage__HandleCameraBounds
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// releases the shared models and the stage's files
NONMATCH_FUNC void Boss4Stage__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss4Stage *work = TaskGetWork(task, Boss4Stage);

if (work->fireBallCount > 0)
{
    char path[0x40];
    NNSFndArchive arc;

    STD_CopyString(path, aExc_4);
    STD_ConcatenateString(path, aBsef4FballNsbm);
    NNS_FndMountArchive(&arc, aExc_5, gGameArchiveStage);
    NNS_G3dResDefaultRelease(NNS_FndGetArchiveFileByName(path));
    NNS_FndUnmountArchive(&arc);
}

BossHelpers__ReleaseAnimation(&work->aniStage);
AnimatorMDL__Release(&work->aniStage.ani);
sStageTask = NULL;

GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0xa8
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	add r0, r4, #0x300
	ldrsh r0, [r0, #0xce]
	cmp r0, #0
	ble _0216D1B4
	ldr r1, =aExc_4
	add r0, sp, #0
	bl STD_CopyString
	ldr r1, =aBsef4FballNsbm
	add r0, sp, #0
	bl STD_ConcatenateString
	ldr r1, =gGameArchiveStage
	add r0, sp, #0x40
	ldr r2, [r1, #0]
	ldr r1, =aExc_5
	bl NNS_FndMountArchive
	add r0, sp, #0
	bl NNS_FndGetArchiveFileByName
	bl NNS_G3dResDefaultRelease
	add r0, sp, #0x40
	bl NNS_FndUnmountArchive
_0216D1B4:
	add r0, r4, #0x3d4
	bl BossHelpers__ReleaseAnimation
	add r0, r4, #0x3d4
	bl AnimatorMDL__Release
	ldr r1, =sFireBallCounter
	mov r2, #0
	mov r0, r5
	str r2, [r1, #4]
	bl GameObject__Destructor
	add sp, sp, #0xa8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// draws the ship's deck and the far background of each screen
NONMATCH_FUNC void Boss4Stage__Draw(void)
{
#ifdef NON_MATCHING
Boss4Stage *work = TaskGetWorkCurrent(Boss4Stage);

if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW)
    return;

if (SwapBuffer3D_GetPrimaryScreen() != 0)
    return;

BossHelpers__RevertModifiedLights(&work->lightConfig);
StageTask__Draw3D(&work->gameWork.objWork, &work->aniStage.ani.work);
BossHelpers__ApplyModifiedLights(&work->lightConfig);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x20]
	tst r0, #0x20
	ldmneia sp!, {r4, pc}
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	add r0, r4, #0x39c
	bl BossHelpers__RevertModifiedLights
	mov r0, r4
	add r1, r4, #0x3d4
	bl StageTask__Draw3D
	add r0, r4, #0x39c
	bl BossHelpers__ApplyModifiedLights
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// sets up the two cameras and the far background, then waits
NONMATCH_FUNC void Boss4Stage__StageState_Init(Boss4Stage *work)
{
#ifdef NON_MATCHING
VecFx32 camUp = *(const VecFx32 *)sBoss4CameraUp;

BossArena__SetType(BOSSARENA_TYPE_4);

ProjectionDisplayConfig projection;
MI_CpuClear16(&projection, sizeof(projection));
projection.fov         = FLOAT_DEG_TO_IDX(30.0);
projection.nearPlane   = FLOAT_TO_FX32(1.0);
projection.farPlane    = FLOAT_TO_FX32(2048.0);
projection.aspectRatio = FLOAT_TO_FX32(1.3333);
projection.scaleW      = FLOAT_TO_FX32(1.0);

BossArenaCamera *cameraA = BossArena__GetCamera(1);
BossArena__SetCameraType(cameraA, BOSSARENACAMERA_TYPE_1);
BossArena__SetCameraConfig(cameraA, &projection);
BossArena__SetTracker1TargetWork(cameraA, &gPlayer->objWork, NULL, NULL);
BossArena__SetTracker1UseObj3D(cameraA, TRUE);
BossArena__SetTracker1TargetPos(cameraA, 0x12C000, TaskGetWork(sStageTask, Boss4Stage)->groundHeight + 0x190000, 0);
BossArena__SetTracker1Speed(cameraA, 1024, 0);
BossArena__UpdateTracker1TargetPos(cameraA);
BossArena__SetAmplitudeXZTarget(cameraA, 0xC8000);
BossArena__SetAmplitudeXZSpeed(cameraA, 0xCC);
BossArena__ApplyAmplitudeXZTarget(cameraA);
BossArena__SetAmplitudeYTarget(cameraA, -0xA000);
BossArena__SetAmplitudeYSpeed(cameraA, 0xCC);
BossArena__ApplyAmplitudeYTarget(cameraA);
BossArena__ApplyAngleTarget(cameraA);
BossArena__SetUpVector(cameraA, &camUp);
BossArena__DoProcess();
BossArena__UpdateTracker1TargetPos(cameraA);
BossArena__UpdateTracker0TargetPos(cameraA);

BossArenaCamera *cameraB = BossArena__GetCamera(2);
BossArena__SetCameraType(cameraB, BOSSARENACAMERA_TYPE_1);
BossArena__SetCameraConfig(cameraB, &projection);
BossArena__SetTracker1TargetWork(cameraB, &gPlayer->objWork, NULL, NULL);
BossArena__SetTracker1UseObj3D(cameraB, TRUE);
BossArena__SetTracker1TargetPos(cameraB, 0x12C000, TaskGetWork(sStageTask, Boss4Stage)->groundHeight + 0x50000, 0);
BossArena__SetTracker1Speed(cameraB, 1024, 0);
BossArena__UpdateTracker1TargetPos(cameraB);
BossArena__SetAmplitudeXZTarget(cameraB, 0xC8000);
BossArena__SetAmplitudeXZSpeed(cameraB, 0xCC);
BossArena__ApplyAmplitudeXZTarget(cameraB);
BossArena__SetAmplitudeYTarget(cameraB, 0);
BossArena__SetAmplitudeYSpeed(cameraB, 0xCC);
BossArena__ApplyAmplitudeYTarget(cameraB);
BossArena__ApplyAngleTarget(cameraB);
BossArena__SetUpVector(cameraB, &camUp);
BossArena__DoProcess();
BossArena__UpdateTracker1TargetPos(cameraB);
BossArena__UpdateTracker0TargetPos(cameraB);

G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_23);

BossArena__SetBackgroundType(BOSSARENABACKGROUND_TYPE_3D);

BossArenaUnknown4A8 *unknown = BossArena__GetField4A8();
unknown->background          = work->assets.background;
unknown->backgroundID        = BACKGROUND_1;
unknown->screenBaseA         = 0;
unknown->screenBaseBlock     = 0;

void *background = GetBackgroundPixels(work->assets.background);
LoadCompressedPixels(background, PIXEL_MODE_SPRITE, VRAMSystem__VRAM_BG[0] + 0x4000);
LoadCompressedPalette(GetBackgroundPalette(work->assets.background), PALETTE_MODE_SPRITE, VRAMSystem__VRAM_PALETTE_BG[0]);

BossArena__SetBoundsX(0, -96);

GX_SetVisiblePlane(GX_GetVisiblePlane() | GX_PLANEMASK_BG1);

CreateSwapBuffer3D();
SwapBuffer3D *camera3D_A = GetSwapBuffer3DWork();
SwapBuffer3D *camera3D_B = GetSwapBuffer3DWork();

camera3D_A->gfxControl[GRAPHICS_ENGINE_A].blendManager.blendControl.value = camera3D_B->gfxControl[GRAPHICS_ENGINE_B].blendManager.blendControl.value = 0x00;
camera3D_A->gfxControl[GRAPHICS_ENGINE_A].blendManager.blendControl.plane1_BG0 = camera3D_B->gfxControl[GRAPHICS_ENGINE_B].blendManager.blendControl.plane1_BG0 = TRUE;
camera3D_A->gfxControl[GRAPHICS_ENGINE_A].blendManager.blendControl.plane2_BG1 = camera3D_B->gfxControl[GRAPHICS_ENGINE_B].blendManager.blendControl.plane2_BG1 = TRUE;
camera3D_A->gfxControl[GRAPHICS_ENGINE_A].blendManager.blendControl.plane2_BG2 = camera3D_B->gfxControl[GRAPHICS_ENGINE_B].blendManager.blendControl.plane2_BG2 = TRUE;
camera3D_A->gfxControl[GRAPHICS_ENGINE_A].blendManager.blendControl.plane2_BG3 = camera3D_B->gfxControl[GRAPHICS_ENGINE_B].blendManager.blendControl.plane2_BG3 = TRUE;
camera3D_A->gfxControl[GRAPHICS_ENGINE_A].blendManager.blendControl.plane2_OBJ = camera3D_B->gfxControl[GRAPHICS_ENGINE_B].blendManager.blendControl.plane2_OBJ = TRUE;

UpdateBossHealthHUD(work->health);
SetHUDActiveScreen(1);

work->stageState = Boss4Stage__StageState_Idle;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x2c
	ldr r1, =sBoss4CameraUp
	add r3, sp, #0x20
	mov r5, r0
	ldmia r1, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, #4
	bl BossArena__SetType
	add r1, sp, #0
	mov r0, #0
	mov r2, #0x20
	bl MIi_CpuClear16
	mov r0, #0x1000
	ldr r1, =0x00001555
	str r0, [sp, #4]
	str r0, [sp, #0x10]
	mov r0, #0x800000
	str r0, [sp, #8]
	mov r0, #1
	strh r1, [sp]
	str r1, [sp, #0xc]
	bl BossArena__GetCamera
	mov r4, r0
	mov r1, #1
	bl BossArena__SetCameraType
	mov r0, r4
	add r1, sp, #0
	bl BossArena__SetCameraConfig
	ldr r1, =gPlayer
	mov r2, #0
	ldr r1, [r1, #0]
	mov r0, r4
	mov r3, r2
	bl BossArena__SetTracker1TargetWork
	mov r0, r4
	mov r1, #1
	bl BossArena__SetTracker1UseObj3D
	ldr r0, =sFireBallCounter
	ldr r0, [r0, #4]
	bl GetTaskWork_
	ldr r1, [r0, #0x398]
	mov r0, r4
	add r2, r1, #0x190000
	mov r1, #0x12c000
	mov r3, #0
	bl BossArena__SetTracker1TargetPos
	mov r0, r4
	mov r1, #0x400
	mov r2, #0
	bl BossArena__SetTracker1Speed
	mov r0, r4
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r4
	mov r1, #0xc8000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r4
	mov r1, #0xcc
	bl BossArena__SetAmplitudeXZSpeed
	mov r0, r4
	bl BossArena__ApplyAmplitudeXZTarget
	mov r1, #0xa000
	mov r0, r4
	rsb r1, r1, #0
	bl BossArena__SetAmplitudeYTarget
	mov r0, r4
	mov r1, #0xcc
	bl BossArena__SetAmplitudeYSpeed
	mov r0, r4
	bl BossArena__ApplyAmplitudeYTarget
	mov r0, r4
	bl BossArena__ApplyAngleTarget
	mov r0, r4
	add r1, sp, #0x20
	bl BossArena__SetUpVector
	bl BossArena__DoProcess
	mov r0, r4
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r4
	bl BossArena__UpdateTracker0TargetPos
	mov r0, #2
	bl BossArena__GetCamera
	mov r4, r0
	mov r1, #1
	bl BossArena__SetCameraType
	mov r0, r4
	add r1, sp, #0
	bl BossArena__SetCameraConfig
	ldr r1, =gPlayer
	mov r2, #0
	ldr r1, [r1, #0]
	mov r0, r4
	mov r3, r2
	bl BossArena__SetTracker1TargetWork
	mov r0, r4
	mov r1, #1
	bl BossArena__SetTracker1UseObj3D
	ldr r0, =sFireBallCounter
	ldr r0, [r0, #4]
	bl GetTaskWork_
	ldr r1, [r0, #0x398]
	mov r0, r4
	add r2, r1, #0x50000
	mov r1, #0x12c000
	mov r3, #0
	bl BossArena__SetTracker1TargetPos
	mov r0, r4
	mov r1, #0x400
	mov r2, #0
	bl BossArena__SetTracker1Speed
	mov r0, r4
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r4
	mov r1, #0xc8000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r4
	mov r1, #0xcc
	bl BossArena__SetAmplitudeXZSpeed
	mov r0, r4
	bl BossArena__ApplyAmplitudeXZTarget
	mov r0, r4
	mov r1, #0
	bl BossArena__SetAmplitudeYTarget
	mov r0, r4
	mov r1, #0xcc
	bl BossArena__SetAmplitudeYSpeed
	mov r0, r4
	bl BossArena__ApplyAmplitudeYTarget
	mov r0, r4
	bl BossArena__ApplyAngleTarget
	mov r0, r4
	add r1, sp, #0x20
	bl BossArena__SetUpVector
	bl BossArena__DoProcess
	mov r0, r4
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r4
	bl BossArena__UpdateTracker0TargetPos
	ldr r2, =0x0400000A
	mov r0, #2
	ldrh r1, [r2, #0]
	and r1, r1, #0x43
	orr r1, r1, #4
	orr r1, r1, #0x6000
	strh r1, [r2]
	bl BossArena__SetBackgroundType
	bl BossArena__GetField4A8
	ldr r1, [r5, #0x364]
	str r1, [r0, #4]
	mov r1, #1
	strb r1, [r0, #0x14]
	mov r1, #0
	strh r1, [r0, #0x2c]
	strh r1, [r0, #0x2e]
	ldr r0, [r5, #0x364]
	bl GetBackgroundPixels
	ldr r2, =VRAMSystem__VRAM_BG
	mov r1, #0
	ldr r2, [r2, #0]
	add r2, r2, #0x4000
	bl LoadCompressedPixels
	ldr r0, [r5, #0x364]
	bl GetBackgroundPalette
	ldr r2, =VRAMSystem__VRAM_PALETTE_BG
	mov r1, #0
	ldr r2, [r2, #0]
	bl LoadCompressedPalette
	mov r0, #0
	sub r1, r0, #0x60
	bl BossArena__SetBoundsX
	mov r2, #0x4000000
	ldr r1, [r2, #0]
	ldr r0, [r2, #0]
	and r1, r1, #0x1f00
	mov r3, r1, lsr #8
	bic r1, r0, #0x1f00
	orr r0, r3, #2
	orr r0, r1, r0, lsl #8
	str r0, [r2]
	bl CreateSwapBuffer3D
	bl GetSwapBuffer3DWork
	mov r4, r0
	bl GetSwapBuffer3DWork
	mov r1, #0
	strh r1, [r0, #0x7c]
	strh r1, [r4, #0x20]
	ldrh r1, [r0, #0x7c]
	bic r1, r1, #1
	orr r1, r1, #1
	strh r1, [r0, #0x7c]
	ldrh r1, [r0, #0x7c]
	ldrh r2, [r4, #0x20]
	mov r1, r1, lsl #0x1f
	mov r1, r1, lsr #0x1f
	bic r2, r2, #1
	and r1, r1, #1
	orr r1, r2, r1
	strh r1, [r4, #0x20]
	ldrh r1, [r0, #0x7c]
	orr r1, r1, #0x200
	strh r1, [r0, #0x7c]
	ldrh r1, [r0, #0x7c]
	ldrh r2, [r4, #0x20]
	mov r1, r1, lsl #0x16
	mov r1, r1, lsr #0x1f
	bic r2, r2, #0x200
	mov r1, r1, lsl #0x1f
	orr r1, r2, r1, lsr #22
	strh r1, [r4, #0x20]
	ldrh r1, [r0, #0x7c]
	orr r1, r1, #0x400
	strh r1, [r0, #0x7c]
	ldrh r2, [r0, #0x7c]
	ldrh r3, [r4, #0x20]
	add r1, r5, #0x300
	mov r2, r2, lsl #0x15
	mov r2, r2, lsr #0x1f
	bic r3, r3, #0x400
	mov r2, r2, lsl #0x1f
	orr r2, r3, r2, lsr #21
	strh r2, [r4, #0x20]
	ldrh r2, [r0, #0x7c]
	orr r2, r2, #0x800
	strh r2, [r0, #0x7c]
	ldrh r2, [r0, #0x7c]
	ldrh r3, [r4, #0x20]
	mov r2, r2, lsl #0x14
	mov r2, r2, lsr #0x1f
	bic r3, r3, #0x800
	mov r2, r2, lsl #0x1f
	orr r2, r3, r2, lsr #20
	strh r2, [r4, #0x20]
	ldrh r2, [r0, #0x7c]
	orr r2, r2, #0x1000
	strh r2, [r0, #0x7c]
	ldrh r0, [r0, #0x7c]
	ldrh r2, [r4, #0x20]
	mov r0, r0, lsl #0x13
	mov r0, r0, lsr #0x1f
	bic r2, r2, #0x1000
	mov r0, r0, lsl #0x1f
	orr r0, r2, r0, lsr #19
	strh r0, [r4, #0x20]
	ldrsh r0, [r1, #0x94]
	bl UpdateBossHealthHUD
	mov r0, #1
	bl SetHUDActiveScreen
	ldr r0, =Boss4Stage__StageState_Idle
	str r0, [r5, #0x390]
	add sp, sp, #0x2c
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// nothing left to do once the stage is set up
NONMATCH_FUNC void Boss4Stage__StageState_Idle(Boss4Stage *work)
{
#ifdef NON_MATCHING
UNUSED(work);
#else
    // clang-format off
	bx lr
// clang-format on
#endif
}

// drops a fire ball
NONMATCH_FUNC void Boss4FireBall__Spawn(fx32 x, fx32 y, fx32 velX)
{
#ifdef NON_MATCHING
Boss4FireBall *ball = SpawnStageObject(MAPOBJECT_289, x, y, Boss4FireBall);

u16 count          = sFireBallCounter;
ball->frameParity  = count & 1;
sFireBallCounter   = count + 1;
ball->gameWork.objWork.userWork = velX;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x14
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	mov lr, r0
	mov ip, r1
	str r3, [sp, #8]
	mov r4, r2
	str r3, [sp, #0xc]
	ldr r0, =0x00000121
	mov r1, lr
	mov r2, ip
	str r3, [sp, #0x10]
	bl GameObject__SpawnObject
	ldr r2, =sFireBallCounter
	add r1, r0, #0x300
	ldrh r3, [r2, #0]
	add ip, r3, #1
	and r3, r3, #1
	strh r3, [r1, #0x6c]
	strh ip, [r2]
	str r4, [r0, #0x28]
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// falls, bouncing on nothing, until it meets the deck or one of the rocks around it, then bursts
NONMATCH_FUNC void Boss4FireBall__State_Move(Boss4FireBall *work)
{
#ifdef NON_MATCHING
work->gameWork.objWork.offset.y -= FLOAT_TO_FX32(16.0);

if (!work->exploding)
{
    if (work->gameWork.objWork.userTimer > 0)
        work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

    work->gameWork.objWork.velocity.x = work->gameWork.objWork.userWork;

    if (work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR)
        work->gameWork.objWork.userFlag |= 1;

    if ((work->gameWork.objWork.userFlag & 1) == 0)
        work->gameWork.objWork.velocity.y = FLOAT_TO_FX32(2.0);
    else if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) == 0)
        work->gameWork.objWork.velocity.x = 0;

    u32 renderCount = RenderCore_GetDMARenderCount();
    if (work->frameParity == (renderCount & 1))
    {
        s32 offsetY = 0;
        if (work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR)
            offsetY -= 8;

        s32 distance = ObjCollisionObjectFastCheckDet(work->gameWork.objWork.position.x >> 12, offsetY + (work->gameWork.objWork.position.y >> 12), OBJ_COL_FLAG_USE_SIMPLE_CHECKS,
                                                      OBD_COL_Y, NULL, NULL);
        if (distance + offsetY > 2)
        {
            work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
        }
        else
        {
            work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
            work->gameWork.objWork.flow.y += distance << 12;
            work->gameWork.objWork.velocity.y = 0;
        }
    }

    if (work->gameWork.objWork.userTimer > 30)
    {
        fx32 y      = work->gameWork.objWork.position.y;
        fx32 ground = -TaskGetWork(sStageTask, Boss4Stage)->groundHeight + FLOAT_TO_FX32(100.0);
        fx32 x      = work->gameWork.objWork.position.x;

        if (ground < y || (x >= 0x32000 && x <= 0x3A000 && y >= 0x3B0000) || (x >= 0x1DC000 && x <= 0x1E4000 && y >= 0x390000)
            || (x >= 0x51000 && x <= 0x59000 && y <= 0x28A000) || (x >= 0x1E6000 && x <= 0x1EE000 && y <= 0x28A000))
        {
            BossHelpers__SetAnimation(&work->aniBall.ani, B3D_ANIM_JOINT_ANIM, work->aniBall.resources[B3D_ANIM_MAT_ANIM], 1, NULL, FALSE);
            BossHelpers__SetAnimation(&work->aniBall.ani, B3D_ANIM_MAT_ANIM, work->aniBall.resources[B3D_ANIM_PAT_ANIM], 1, NULL, FALSE);
            BossHelpers__SetAnimation(&work->aniBall.ani, B3D_ANIM_TEX_ANIM, work->aniBall.resources[B3D_ANIM_VIS_ANIM], 1, NULL, FALSE);
            const NNSG3dResTex *texture = NNS_G3dGetTex(work->aniBall.resources[B3D_ANIM_JOINT_ANIM]);
            BossHelpers__SetAnimation(&work->aniBall.ani, B3D_ANIM_PAT_ANIM, work->aniBall.resources[B3D_ANIM_TEX_ANIM], 1, texture, FALSE);

            work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
            work->gameWork.objWork.velocity.x = 0;
            work->gameWork.objWork.velocity.y = 0;
            work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
            work->exploding = TRUE;
        }
    }
}
else
{
    if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DID_FINISH)
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
}

work->gameWork.objWork.userTimer++;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r5, r0
	ldr r0, [r5, #0x54]
	sub r0, r0, #0x10000
	str r0, [r5, #0x54]
	ldr r0, [r5, #0x368]
	cmp r0, #0
	bne _0216D908
	ldr r0, [r5, #0x2c]
	cmp r0, #0
	ldrgt r0, [r5, #0x20]
	bicgt r0, r0, #0x20
	strgt r0, [r5, #0x20]
	ldr r0, [r5, #0x28]
	str r0, [r5, #0x98]
	ldr r0, [r5, #0x1c]
	tst r0, #1
	ldrne r0, [r5, #0x24]
	orrne r0, r0, #1
	strne r0, [r5, #0x24]
	ldr r0, [r5, #0x24]
	tst r0, #1
	moveq r0, #0x2000
	streq r0, [r5, #0x9c]
	beq _0216D72C
	ldr r0, [r5, #0x1c]
	tst r0, #1
	moveq r0, #0
	streq r0, [r5, #0x98]
_0216D72C:
	bl RenderCore_GetDMARenderCount
	add r1, r5, #0x300
	ldrh r1, [r1, #0x6c]
	and r0, r0, #1
	cmp r1, r0
	bne _0216D7B8
	ldr r0, [r5, #0x1c]
	mov r4, #0
	tst r0, #1
	mov r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	ldr r0, [r5, #0x44]
	ldr r1, [r5, #0x48]
	subne r4, r4, #8
	mov r0, r0, asr #0xc
	add r1, r4, r1, asr #12
	mov r2, #0x20
	mov r3, #2
	bl ObjCollisionObjectFastCheckDet
	add r1, r0, r4
	cmp r1, #2
	ble _0216D798
	ldr r0, [r5, #0x1c]
	bic r0, r0, #1
	str r0, [r5, #0x1c]
	b _0216D7B8
_0216D798:
	ldr r2, [r5, #0x1c]
	mov r1, #0
	orr r2, r2, #1
	str r2, [r5, #0x1c]
	ldr r2, [r5, #0xb4]
	add r0, r2, r0, lsl #12
	str r0, [r5, #0xb4]
	str r1, [r5, #0x9c]
_0216D7B8:
	ldr r0, [r5, #0x2c]
	cmp r0, #0x1e
	ble _0216D91C
	ldr r0, =sFireBallCounter
	ldr r4, [r5, #0x48]
	ldr r0, [r0, #4]
	bl GetTaskWork_
	ldr r0, [r0, #0x398]
	rsb r0, r0, #0
	add r0, r0, #0x64000
	cmp r0, r4
	blt _0216D854
	ldr r2, [r5, #0x44]
	cmp r2, #0x32000
	blt _0216D804
	cmp r2, #0x3a000
	bgt _0216D804
	cmp r4, #0x3b0000
	bge _0216D854
_0216D804:
	cmp r2, #0x1dc000
	blt _0216D81C
	cmp r2, #0x1e4000
	bgt _0216D81C
	cmp r4, #0x390000
	bge _0216D854
_0216D81C:
	cmp r2, #0x51000
	blt _0216D834
	cmp r2, #0x59000
	ldrle r0, =0x0028A000
	cmple r4, r0
	ble _0216D854
_0216D834:
	ldr r1, =0x001E6000
	cmp r2, r1
	blt _0216D91C
	add r0, r1, #0x8000
	cmp r2, r0
	addle r0, r1, #0xa4000
	cmple r4, r0
	bgt _0216D91C
_0216D854:
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	ldr r2, [r5, #0x4b8]
	add r0, r5, #0x370
	mov r3, #1
	bl BossHelpers__SetAnimation
	mov r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	mov r1, #1
	ldr r2, [r5, #0x4bc]
	mov r3, r1
	add r0, r5, #0x370
	bl BossHelpers__SetAnimation
	mov r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	ldr r2, [r5, #0x4c4]
	add r0, r5, #0x370
	mov r1, #3
	mov r3, #1
	bl BossHelpers__SetAnimation
	ldr r0, [r5, #0x4b4]
	bl NNS_G3dGetTex
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	add r0, r5, #0x370
	mov r1, #2
	ldr r2, [r5, #0x4c0]
	mov r3, #1
	bl BossHelpers__SetAnimation
	ldr r1, [r5, #0x20]
	mov r0, #0
	bic r1, r1, #4
	str r1, [r5, #0x20]
	str r0, [r5, #0x98]
	str r0, [r5, #0x9c]
	ldr r1, [r5, #0x230]
	mov r0, #1
	bic r1, r1, #4
	str r1, [r5, #0x230]
	str r0, [r5, #0x368]
	b _0216D91C
_0216D908:
	ldr r0, [r5, #0x20]
	tst r0, #8
	ldrne r0, [r5, #0x18]
	orrne r0, r0, #8
	strne r0, [r5, #0x18]
_0216D91C:
	ldr r0, [r5, #0x2c]
	add r0, r0, #1
	str r0, [r5, #0x2c]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// releases the model with the last fire ball
NONMATCH_FUNC void Boss4FireBall__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss4FireBall *work = TaskGetWork(task, Boss4FireBall);

if (Boss4Stage__RemoveFireBall() == 0)
    NNS_G3dResDefaultRelease(work->aniBall.resources[B3D_ANIM_JOINT_ANIM]);

BossHelpers__ReleaseAnimation(&work->aniBall);
AnimatorMDL__Release(&work->aniBall.ani);

GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	bl Boss4Stage__RemoveFireBall
	cmp r0, #0
	bne _0216D960
	ldr r0, [r4, #0x4b4]
	bl NNS_G3dResDefaultRelease
_0216D960:
	add r0, r4, #0x370
	bl BossHelpers__ReleaseAnimation
	add r0, r4, #0x370
	bl AnimatorMDL__Release
	mov r0, r5
	bl GameObject__Destructor
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// draws the fire ball
NONMATCH_FUNC void Boss4FireBall__Draw(void)
{
#ifdef NON_MATCHING
Boss4FireBall *work = TaskGetWorkCurrent(Boss4FireBall);

if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW)
    return;

StageTask__Draw3D(&work->gameWork.objWork, &work->aniBall.ani.work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl GetCurrentTaskWork_
	ldr r1, [r0, #0x20]
	tst r1, #0x20
	ldmneia sp!, {r3, pc}
	add r1, r0, #0x370
	bl StageTask__Draw3D
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// raises a column of fire
NONMATCH_FUNC void Boss4FireColumn__Spawn(fx32 x, fx32 y)
{
#ifdef NON_MATCHING
SpawnStageObject(MAPOBJECT_288, x, y, Boss4FireColumn);
#else
    // clang-format off
	stmdb sp!, {lr}
	sub sp, sp, #0x14
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	mov r2, r1
	str r3, [sp, #0xc]
	mov r1, r0
	mov r0, #0x120
	str r3, [sp, #0x10]
	bl GameObject__SpawnObject
	add sp, sp, #0x14
	ldmia sp!, {pc}
// clang-format on
#endif
}

// rises, holds for a second and dies out; its hitbox widens as it rises
NONMATCH_FUNC void Boss4FireColumn__State_Burn(Boss4FireColumn *work)
{
#ifdef NON_MATCHING
switch (work->columnState)
{
    case 0:
        Boss4FireColumn__SetAnimation(work, 0, FALSE);
        work->columnState = 1;
        break;

    case 1: {
        work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

        OBS_RECT_WORK *collider = &work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK];
        if (work->aniColumn.ani.currentAnimObj[B3D_ANIM_JOINT_ANIM]->frame == FLOAT_TO_FX32(15.0))
            collider->flag |= OBS_RECT_WORK_FLAG_ENABLED;

        if ((collider->flag & OBS_RECT_WORK_FLAG_ENABLED) && collider->rect.right < 20)
        {
            collider->rect.right += 2;
            collider->rect.left -= 2;
            if (collider->rect.right > 20)
            {
                // as in the original: the left edge is set to the right's limit, not its opposite
                collider->rect.right = 20;
                collider->rect.left  = 20;
            }
        }

        if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DID_FINISH)
        {
            work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].flag |= OBS_RECT_WORK_FLAG_ENABLED;
            work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].rect.right = 20;
            work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].rect.left  = -20;
            Boss4FireColumn__SetAnimation(work, 1, TRUE);
            work->columnState = 2;
        }
        break;
    }

    case 2:
        if (work->gameWork.objWork.userTimer++ > 60)
        {
            work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
            Boss4FireColumn__SetAnimation(work, 2, FALSE);
            work->columnState = 3;
        }
        break;

    case 3:
        if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DID_FINISH)
        {
            work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
            work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
        }
        break;
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x368]
	cmp r1, #3
	addls pc, pc, r1, lsl #2
	ldmia sp!, {r4, pc}
_0216D9EC:
	b _0216D9FC
	b _0216DA14
	b _0216DAC8
	b _0216DB00
_0216D9FC:
	mov r1, #0
	mov r2, r1
	bl Boss4FireColumn__SetAnimation
	mov r0, #1
	str r0, [r4, #0x368]
	ldmia sp!, {r4, pc}
_0216DA14:
	ldr r1, [r4, #0x20]
	add r0, r4, #0x218
	bic r1, r1, #0x20
	str r1, [r4, #0x20]
	ldr r1, [r4, #0x450]
	ldr r1, [r1, #0]
	cmp r1, #0xf000
	ldreq r1, [r0, #0x18]
	orreq r1, r1, #4
	streq r1, [r0, #0x18]
	ldr r1, [r0, #0x18]
	tst r1, #4
	beq _0216DA7C
	ldrsh r1, [r0, #6]
	cmp r1, #0x14
	bge _0216DA7C
	add r1, r1, #2
	strh r1, [r0, #6]
	ldrsh r1, [r0, #0]
	sub r1, r1, #2
	strh r1, [r0]
	ldrsh r1, [r0, #6]
	cmp r1, #0x14
	movgt r1, #0x14
	strgth r1, [r0, #6]
	strgth r1, [r0]
_0216DA7C:
	ldr r0, [r4, #0x20]
	tst r0, #8
	ldmeqia sp!, {r4, pc}
	add ip, r4, #0x218
	ldr r0, [ip, #0x18]
	mov r1, #1
	orr r0, r0, #4
	str r0, [ip, #0x18]
	mov r3, #0x14
	strh r3, [ip, #6]
	sub ip, r3, #0x28
	add r3, r4, #0x200
	mov r0, r4
	mov r2, r1
	strh ip, [r3, #0x18]
	bl Boss4FireColumn__SetAnimation
	mov r0, #2
	str r0, [r4, #0x368]
	ldmia sp!, {r4, pc}
_0216DAC8:
	ldr r2, [r4, #0x2c]
	add r1, r2, #1
	str r1, [r4, #0x2c]
	cmp r2, #0x3c
	ldmleia sp!, {r4, pc}
	ldr r2, [r4, #0x230]
	mov r1, #2
	bic r3, r2, #4
	mov r2, #0
	str r3, [r4, #0x230]
	bl Boss4FireColumn__SetAnimation
	mov r0, #3
	str r0, [r4, #0x368]
	ldmia sp!, {r4, pc}
_0216DB00:
	ldr r0, [r4, #0x20]
	tst r0, #8
	ldmeqia sp!, {r4, pc}
	ldr r0, [r4, #0x18]
	orr r0, r0, #8
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x20
	str r0, [r4, #0x20]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// releases the model with the last column
NONMATCH_FUNC void Boss4FireColumn__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss4FireColumn *work = TaskGetWork(task, Boss4FireColumn);

if (Boss4Stage__RemoveFireColumn() == 0)
    NNS_G3dResDefaultRelease(work->aniColumn.resources[B3D_ANIM_JOINT_ANIM]);

BossHelpers__ReleaseAnimation(&work->aniColumn);
AnimatorMDL__Release(&work->aniColumn.ani);

GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	bl Boss4Stage__RemoveFireColumn
	cmp r0, #0
	bne _0216DB4C
	ldr r0, [r4, #0x4b0]
	bl NNS_G3dResDefaultRelease
_0216DB4C:
	add r0, r4, #0x36c
	bl BossHelpers__ReleaseAnimation
	add r0, r4, #0x36c
	bl AnimatorMDL__Release
	mov r0, r5
	bl GameObject__Destructor
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// draws the column of fire
NONMATCH_FUNC void Boss4FireColumn__Draw(void)
{
#ifdef NON_MATCHING
Boss4FireColumn *work = TaskGetWorkCurrent(Boss4FireColumn);

if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW)
    return;

StageTask__Draw3D(&work->gameWork.objWork, &work->aniColumn.ani.work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl GetCurrentTaskWork_
	ldr r1, [r0, #0x20]
	tst r1, #0x20
	ldmneia sp!, {r3, pc}
	add r1, r0, #0x36c
	bl StageTask__Draw3D
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// sets every kind of animation of the column at once
NONMATCH_FUNC void Boss4FireColumn__SetAnimation(Boss4FireColumn *work, u32 animID, BOOL loop)
{
#ifdef NON_MATCHING
if (loop)
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
else
    work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;

BossHelpers__SetAnimation(&work->aniColumn.ani, B3D_ANIM_JOINT_ANIM, work->aniColumn.resources[B3D_ANIM_MAT_ANIM], animID, NULL, FALSE);
BossHelpers__SetAnimation(&work->aniColumn.ani, B3D_ANIM_MAT_ANIM, work->aniColumn.resources[B3D_ANIM_PAT_ANIM], animID, NULL, FALSE);
BossHelpers__SetAnimation(&work->aniColumn.ani, B3D_ANIM_TEX_ANIM, work->aniColumn.resources[B3D_ANIM_VIS_ANIM], animID, NULL, FALSE);
// as in the original: the model's header is taken from the render object, not from the loaded file
const NNSG3dResTex *texture = NNS_G3dGetTex((NNSG3dResFileHeader *)work->aniColumn.ani.renderObj.resMdl);
BossHelpers__SetAnimation(&work->aniColumn.ani, B3D_ANIM_PAT_ANIM, work->aniColumn.resources[B3D_ANIM_VIS_ANIM], animID, texture, FALSE);
BossHelpers__SetAnimation(&work->aniColumn.ani, B3D_ANIM_VIS_ANIM, work->aniColumn.resources[B3D_ANIM_MAX], animID, NULL, FALSE);
work->aniColumn.ani.speedMultiplier = FLOAT_TO_FX32(1.0);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r5, r0
	ldr r0, [r5, #0x20]
	mov r4, r1
	cmp r2, #0
	orrne r0, r0, #4
	biceq r0, r0, #4
	str r0, [r5, #0x20]
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	ldr r2, [r5, #0x4b4]
	mov r3, r4
	add r0, r5, #0x36c
	bl BossHelpers__SetAnimation
	mov r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	ldr r2, [r5, #0x4b8]
	mov r3, r4
	add r0, r5, #0x36c
	mov r1, #1
	bl BossHelpers__SetAnimation
	mov r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	ldr r2, [r5, #0x4c0]
	mov r3, r4
	add r0, r5, #0x36c
	mov r1, #3
	bl BossHelpers__SetAnimation
	ldr r0, [r5, #0x400]
	bl NNS_G3dGetTex
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	ldr r2, [r5, #0x4c0]
	add r0, r5, #0x36c
	mov r1, #2
	mov r3, r4
	bl BossHelpers__SetAnimation
	mov r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	ldr r2, [r5, #0x4c4]
	mov r3, r4
	add r0, r5, #0x36c
	mov r1, #4
	bl BossHelpers__SetAnimation
	mov r0, #0x1000
	str r0, [r5, #0x484]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// hangs from the ship, to the side of its mast, and runs its state
NONMATCH_FUNC void Boss4Pulley__State_FollowShip(Boss4Pulley *work)
{
#ifdef NON_MATCHING
Boss4Ship *ship = work->stage->ship;

fx32 z = ship->mtxMast.m[3][2];
fx32 y = -ship->mtxMast.m[3][1];
work->gameWork.objWork.position.x = ship->mtxMast.m[3][0];
work->gameWork.objWork.position.y = y;
work->gameWork.objWork.position.z = z;

u16 tilt = ship->gameWork.objWork.dir.z;
if (work->side == 0)
{
    work->gameWork.objWork.position.x -= MultiplyFX(FX_CosIdx(tilt), BOSS4_PULLEY_ARM_LENGTH);
    work->gameWork.objWork.position.y -= MultiplyFX(FX_SinIdx((u16)ship->gameWork.objWork.dir.z), BOSS4_PULLEY_ARM_LENGTH);
}
else
{
    work->gameWork.objWork.position.x += MultiplyFX(FX_CosIdx(tilt), BOSS4_PULLEY_ARM_LENGTH);
    work->gameWork.objWork.position.y += MultiplyFX(FX_SinIdx((u16)ship->gameWork.objWork.dir.z), BOSS4_PULLEY_ARM_LENGTH);
}

work->pulleyState(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r1, [r0, #0x37c]
	ldr r1, [r1, #0x384]
	ldr r3, [r1, #0x470]
	ldr r4, [r1, #0x474]
	ldr r2, [r1, #0x46c]
	rsb r3, r3, #0
	str r2, [r0, #0x44]
	str r3, [r0, #0x48]
	str r4, [r0, #0x4c]
	ldr r2, [r0, #0x380]
	mov r3, #0
	cmp r2, #0
	ldrh r2, [r1, #0x34]
	bne _0216DD20
	mov r2, r2, asr #4
	mov r2, r2, lsl #1
	add r2, r2, #1
	ldr r5, =FX_SinCosTable_
	mov r2, r2, lsl #1
	ldrsh r4, [r5, r2]
	mov r2, #0xd0000
	ldr lr, [r0, #0x44]
	umull ip, r6, r4, r2
	mla r6, r4, r3, r6
	mov r4, r4, asr #0x1f
	mla r6, r4, r2, r6
	adds ip, ip, #0x800
	adc r4, r6, #0
	mov r6, ip, lsr #0xc
	orr r6, r6, r4, lsl #20
	sub r4, lr, r6
	str r4, [r0, #0x44]
	ldrh r4, [r1, #0x34]
	ldr r1, [r0, #0x48]
	mov r4, r4, asr #4
	mov r4, r4, lsl #2
	ldrsh r4, [r5, r4]
	umull r6, r5, r4, r2
	mla r5, r4, r3, r5
	mov r3, r4, asr #0x1f
	mla r5, r3, r2, r5
	adds r6, r6, #0x800
	adc r2, r5, #0
	mov r3, r6, lsr #0xc
	orr r3, r3, r2, lsl #20
	sub r1, r1, r3
	b _0216DDA0
_0216DD20:
	mov r2, r2, asr #4
	mov r2, r2, lsl #1
	add r2, r2, #1
	ldr lr, =FX_SinCosTable_
	mov r2, r2, lsl #1
	ldrsh r4, [lr, r2]
	mov r2, #0xd0000
	ldr r6, [r0, #0x44]
	umull r5, ip, r4, r2
	mla ip, r4, r3, ip
	mov r4, r4, asr #0x1f
	adds r5, r5, #0x800
	mla ip, r4, r2, ip
	adc r4, ip, #0
	mov r5, r5, lsr #0xc
	orr r5, r5, r4, lsl #20
	add r4, r6, r5
	str r4, [r0, #0x44]
	ldrh ip, [r1, #0x34]
	ldr r1, [r0, #0x48]
	mov ip, ip, asr #4
	mov ip, ip, lsl #2
	ldrsh ip, [lr, ip]
	umull r4, lr, ip, r2
	mla lr, ip, r3, lr
	mov r3, ip, asr #0x1f
	mla lr, r3, r2, lr
	adds r4, r4, #0x800
	adc r2, lr, #0
	mov r3, r4, lsr #0xc
	orr r3, r3, r2, lsl #20
	add r1, r1, r3
_0216DDA0:
	str r1, [r0, #0x48]
	ldr r1, [r0, #0x3b4]
	blx r1
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// releases the pulley's model
NONMATCH_FUNC void Boss4Pulley__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss4Pulley *work = TaskGetWork(task, Boss4Pulley);

BossHelpers__ReleaseAnimation(&work->aniPulley);
AnimatorMDL__Release(&work->aniPulley.ani);

GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	add r0, r4, #0x3c0
	bl BossHelpers__ReleaseAnimation
	add r0, r4, #0x3c0
	bl AnimatorMDL__Release
	mov r0, r5
	bl GameObject__Destructor
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// draws the pulley's rope
NONMATCH_FUNC void Boss4Pulley__Draw(void)
{
#ifdef NON_MATCHING
Boss4Pulley *work = TaskGetWorkCurrent(Boss4Pulley);

if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW)
    return;

MTX_RotY33(&work->aniPulley.ani.work.rotation, FX_SinIdx((u16)FLOAT_DEG_TO_IDX(270.0)), FX_CosIdx((u16)FLOAT_DEG_TO_IDX(270.0)));

FXMatrix33 swing;
u16 angle = -work->swingAngle;
MTX_RotX33(&swing, FX_SinIdx(angle), FX_CosIdx(angle));
MTX_Concat33(&work->aniPulley.ani.work.rotation, &swing, &work->aniPulley.ani.work.rotation);

BossHelpers__RevertModifiedLights(&work->stage->lightConfig);
StageTask__Draw3D(&work->gameWork.objWork, &work->aniPulley.ani.work);
BossHelpers__ApplyModifiedLights(&work->stage->lightConfig);
BossHelpers__Model__SetMatrixMode(BOSS4_MTXSTACK_CENTER, &work->mtxCenter);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x24
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x20]
	tst r0, #0x20
	addne sp, sp, #0x24
	ldmneia sp!, {r3, r4, pc}
	ldr r2, =FX_SinCosTable_+0x00003000
	add r0, r4, #0x3e4
	ldrsh r1, [r2, #0]
	ldrsh r2, [r2, #2]
	bl MTX_RotY33_
	ldr r0, [r4, #0x3bc]
	ldr r2, =FX_SinCosTable_
	rsb r0, r0, #0
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, sp, #0
	bl MTX_RotX33_
	add r0, r4, #0x3e4
	add r1, sp, #0
	mov r2, r0
	bl MTX_Concat33
	ldr r0, [r4, #0x37c]
	add r0, r0, #0x39c
	bl BossHelpers__RevertModifiedLights
	mov r0, r4
	add r1, r4, #0x3c0
	bl StageTask__Draw3D
	ldr r0, [r4, #0x37c]
	add r0, r0, #0x39c
	bl BossHelpers__ApplyModifiedLights
	add r1, r4, #0x384
	mov r0, #0x1e
	bl BossHelpers__Model__SetMatrixMode
	add sp, sp, #0x24
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// checks whether the player grabs the rope
NONMATCH_FUNC void Boss4Pulley__Collide(void)
{
#ifdef NON_MATCHING
Boss4Pulley *work = TaskGetWorkCurrent(Boss4Pulley);

if (work->gameWork.objWork.flag & (STAGE_TASK_FLAG_DESTROYED | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME))
    return;

if (work->gameWork.objWork.flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION)
    return;

if (work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].flag & OBS_RECT_WORK_FLAG_ENABLED)
{
    BossHelpers__Collision__HandleColliderSimple(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], work->mtxCenter.m[3][0], -work->mtxCenter.m[3][1],
                                                 work->mtxCenter.m[3][2]);
}
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl GetCurrentTaskWork_
	ldr r1, [r0, #0x18]
	tst r1, #0xc
	ldmneia sp!, {r3, pc}
	tst r1, #2
	ldmneia sp!, {r3, pc}
	ldr r1, [r0, #0x230]
	tst r1, #4
	ldmeqia sp!, {r3, pc}
	ldr r2, [r0, #0x3ac]
	ldr r1, [r0, #0x3a8]
	ldr r3, [r0, #0x3b0]
	add r0, r0, #0x218
	rsb r2, r2, #0
	bl BossHelpers__Collision__HandleColliderSimple
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// a jumping or hovering player who touches the pulley takes its rope
NONMATCH_FUNC void Boss4Pulley__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player     = (Player *)rect1->parent;
Boss4Pulley *work = (Boss4Pulley *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

s16 action = player->actionState;
if (action == PLAYER_ACTION_HOMING_ATTACK || action == PLAYER_ACTION_JUMPFALL || action == PLAYER_ACTION_FLAMEHOVER)
    Boss4Pulley__Action_Ride(work, player);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r2, [r1, #0x1c]
	ldr r1, [r0, #0x1c]
	ldrh r0, [r1, #0]
	cmp r0, #1
	ldmneia sp!, {r3, pc}
	add r0, r1, #0x500
	ldrsh r0, [r0, #0xd4]
	cmp r0, #0x12
	cmpne r0, #0x13
	cmpne r0, #0x5f
	ldmneia sp!, {r3, pc}
	mov r0, r2
	bl Boss4Pulley__Action_Ride
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// back to waiting for a player
NONMATCH_FUNC void Boss4Pulley__Action_Idle(Boss4Pulley *work)
{
#ifdef NON_MATCHING
work->gameWork.objWork.flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
work->swingAngle  = 0;
work->pulleyState = Boss4Pulley__PulleyState_Idle;
#else
    // clang-format off
	ldr r1, [r0, #0x18]
	mov r2, #0
	bic r1, r1, #2
	str r1, [r0, #0x18]
	ldr r1, =Boss4Pulley__PulleyState_Idle
	str r2, [r0, #0x3bc]
	str r1, [r0, #0x3b4]
	bx lr
// clang-format on
#endif
}

// the player grabs the rope and is carried
NONMATCH_FUNC void Boss4Pulley__Action_Ride(Boss4Pulley *work, Player *player)
{
#ifdef NON_MATCHING
work->gameWork.objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
work->rider = player;
Player__Action_Launch(player);
BossHelpers__Player__LockControl(player);
PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_BUNGY_ROPE);
work->pulleyState = Boss4Pulley__PulleyState_Swing;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r5, r0
	ldr r0, [r5, #0x18]
	mov r4, r1
	orr r0, r0, #2
	str r0, [r5, #0x18]
	mov r0, r4
	str r4, [r5, #0x3b8]
	bl Player__Action_Launch
	mov r0, r4
	bl BossHelpers__Player__LockControl
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	str r0, [sp]
	mov r3, #0x110
	str r3, [sp, #4]
	mov r3, r1
	bl PlaySfxEx
	ldr r0, =Boss4Pulley__PulleyState_Swing
	str r0, [r5, #0x3b4]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// waits for a rider
NONMATCH_FUNC void Boss4Pulley__PulleyState_Idle(Boss4Pulley *work)
{
#ifdef NON_MATCHING
UNUSED(work);
#else
    // clang-format off
	bx lr
// clang-format on
#endif
}

// one full swing: the player is carried round, let go at the half turn
NONMATCH_FUNC void Boss4Pulley__PulleyState_Swing(Boss4Pulley *work)
{
#ifdef NON_MATCHING
work->swingAngle += BOSS4_PULLEY_SWING_STEP;
if (work->swingAngle >= 0x10000)
{
    Boss4Pulley__Action_Idle(work);
    return;
}

if (work->rider != NULL)
    work->rider->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_ALLOW_TOP_SOLID;

if (work->swingAngle >= FLOAT_DEG_TO_IDX(180.0))
{
    if (work->rider != NULL)
    {
        work->rider->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_ALLOW_TOP_SOLID;
        BossHelpers__Player__UnlockControl(work->rider);
    }
    work->rider = NULL;
}

// something else happening to the player also lets them go
if (work->rider != NULL && work->rider->actionState != PLAYER_ACTION_JUMPFALL)
{
    BossHelpers__Player__UnlockControl(work->rider);
    work->rider = NULL;
}

if (work->rider != NULL)
{
    fx32 x = work->mtxCenter.m[3][0];
    fx32 y = -work->mtxCenter.m[3][1];
    fx32 z = work->mtxCenter.m[3][2];

    work->rider->objWork.position.x = x;
    work->rider->objWork.position.y = y;
    work->rider->objWork.position.z = z;
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x3bc]
	add r1, r1, #0x2d8
	str r1, [r4, #0x3bc]
	cmp r1, #0x10000
	blo _0216DFD4
	bl Boss4Pulley__Action_Idle
	ldmia sp!, {r4, pc}
_0216DFD4:
	ldr r1, [r4, #0x3b8]
	cmp r1, #0
	ldrne r0, [r1, #0x1c]
	orrne r0, r0, #0x20
	strne r0, [r1, #0x1c]
	ldr r0, [r4, #0x3bc]
	cmp r0, #0x8000
	blo _0216E01C
	ldr r1, [r4, #0x3b8]
	cmp r1, #0
	beq _0216E014
	ldr r0, [r1, #0x1c]
	bic r0, r0, #0x20
	str r0, [r1, #0x1c]
	ldr r0, [r4, #0x3b8]
	bl BossHelpers__Player__UnlockControl
_0216E014:
	mov r0, #0
	str r0, [r4, #0x3b8]
_0216E01C:
	ldr r0, [r4, #0x3b8]
	cmp r0, #0
	addne r1, r0, #0x500
	ldrnesh r1, [r1, #0xd4]
	cmpne r1, #0x13
	beq _0216E040
	bl BossHelpers__Player__UnlockControl
	mov r0, #0
	str r0, [r4, #0x3b8]
_0216E040:
	ldr r3, [r4, #0x3b8]
	cmp r3, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, [r4, #0x3ac]
	ldr r2, [r4, #0x3b0]
	ldr r0, [r4, #0x3a8]
	rsb r1, r1, #0
	str r0, [r3, #0x44]
	str r1, [r3, #0x48]
	str r2, [r3, #0x4c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// where the fire balls come out of: below the mast, along the ship's tilt
NONMATCH_FUNC void Boss4Ship__GetMastPosition(Boss4Ship *work, VecFx32 *position)
{
#ifdef NON_MATCHING
position->x = work->mtxMast.m[3][0];
position->y = -work->mtxMast.m[3][1];
position->z = 0;

position->x += MultiplyFX(FX_SinIdx((u16)work->gameWork.objWork.dir.z), BOSS4_MAST_LENGTH);
position->y -= MultiplyFX(FX_CosIdx((u16)work->gameWork.objWork.dir.z), BOSS4_MAST_LENGTH);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r2, [r0, #0x46c]
	mov r3, #0
	str r2, [r1]
	ldr r2, [r0, #0x470]
	ldr lr, =FX_SinCosTable_
	rsb r2, r2, #0
	stmib r1, {r2, r3}
	ldrh r4, [r0, #0x34]
	mov ip, #0x55000
	ldr r2, [r1, #0]
	mov r4, r4, asr #4
	mov r4, r4, lsl #2
	ldrsh r4, [lr, r4]
	umull r6, r5, r4, ip
	mla r5, r4, r3, r5
	mov r4, r4, asr #0x1f
	mla r5, r4, ip, r5
	adds r6, r6, #0x800
	adc r4, r5, #0
	mov r5, r6, lsr #0xc
	orr r5, r5, r4, lsl #20
	add r2, r2, r5
	str r2, [r1]
	ldrh r2, [r0, #0x34]
	ldr r0, [r1, #4]
	mov r2, r2, asr #4
	mov r2, r2, lsl #1
	add r2, r2, #1
	mov r2, r2, lsl #1
	ldrsh r2, [lr, r2]
	umull r4, lr, r2, ip
	mla lr, r2, r3, lr
	mov r2, r2, asr #0x1f
	adds r4, r4, #0x800
	mla lr, r2, ip, lr
	adc r2, lr, #0
	mov r3, r4, lsr #0xc
	orr r3, r3, r2, lsl #20
	sub r0, r0, r3
	str r0, [r1, #4]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// the loose core's flight towards a point: faster turns and slower speed as time runs out
RUSH_INLINE void Boss4Core__FlyTowards(Boss4Core *work, const VecFx32 *target)
{
    s16 progress = FX_Div(work->homingTimer << 12, FX32_FROM_WHOLE(BOSS4CORE_HOMING_TIME));
    u16 angle    = FX_Atan2Idx(work->gameWork.objWork.position.x - target->x, work->gameWork.objWork.position.y - target->y);

    work->moveSpeed = MultiplyFX(progress, -0x3000) + 0x5000;
    work->moveAngle = VecMath__TurnToAngle(work->moveAngle, angle, (u16)((MultiplyFX(progress, 0xAAA000) + 0xB6000) >> 12));

    if (work->gameWork.objWork.position.z < 0)
    {
        if (-work->gameWork.objWork.position.z > 0x1000)
            work->gameWork.objWork.position.z += 0x1000;
        else
            work->gameWork.objWork.position.z = 0;
    }
    else if (work->gameWork.objWork.position.z > 0)
    {
        if (work->gameWork.objWork.position.z > 0x1000)
            work->gameWork.objWork.position.z -= 0x1000;
        else
            work->gameWork.objWork.position.z = 0;
    }
}

// every frame: rocks the ship and registers its floors
NONMATCH_FUNC void Boss4Ship__State_Active(Boss4Ship *work)
{
#ifdef NON_MATCHING
work->shipState(work);

ObjCollisionObjectRegist(&work->collisionWork[0].work);
ObjCollisionObjectRegist(&work->collisionWork[1].work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x478]
	blx r1
	add r0, r4, #0x380
	bl ObjCollisionObjectRegist
	add r0, r4, #0x3e4
	bl ObjCollisionObjectRegist
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// releases the ship's model
NONMATCH_FUNC void Boss4Ship__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss4Ship *work = TaskGetWork(task, Boss4Ship);

BossHelpers__ReleaseAnimation(&work->aniShip);
AnimatorMDL__Release(&work->aniShip.ani);

GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	add r0, r4, #0x84
	add r0, r0, #0x400
	bl BossHelpers__ReleaseAnimation
	add r0, r4, #0x84
	add r0, r0, #0x400
	bl AnimatorMDL__Release
	mov r0, r5
	bl GameObject__Destructor
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// draws the ship, tilted, and reads back where its mast is
NONMATCH_FUNC void Boss4Ship__Draw(void)
{
#ifdef NON_MATCHING
Boss4Ship *work = TaskGetWorkCurrent(Boss4Ship);

if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW)
    return;

MTX_RotY33(&work->aniShip.ani.work.rotation, FX_SinIdx((u16)FLOAT_DEG_TO_IDX(270.0)), FX_CosIdx((u16)FLOAT_DEG_TO_IDX(270.0)));

FXMatrix33 tilt;
u16 angle = -work->gameWork.objWork.dir.z;
MTX_RotZ33(&tilt, FX_SinIdx(angle), FX_CosIdx(angle));
MTX_Concat33(&work->aniShip.ani.work.rotation, &tilt, &work->aniShip.ani.work.rotation);

BossHelpers__RevertModifiedLights(&work->stage->lightConfig);
StageTask__Draw3D(&work->gameWork.objWork, &work->aniShip.ani.work);
BossHelpers__ApplyModifiedLights(&work->stage->lightConfig);
BossHelpers__Model__SetMatrixMode(BOSS4_MTXSTACK_CENTER, &work->mtxMast);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x24
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x20]
	tst r0, #0x20
	addne sp, sp, #0x24
	ldmneia sp!, {r4, r5, pc}
	ldr r2, =FX_SinCosTable_+0x00003000
	add r0, r4, #0x84
	ldrsh r1, [r2, #0]
	add r5, r0, #0x400
	ldrsh r2, [r2, #2]
	add r0, r5, #0x24
	bl MTX_RotY33_
	ldrh r1, [r4, #0x34]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0
	rsb r1, r1, #0
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	bl MTX_RotZ33_
	add r0, r5, #0x24
	add r1, sp, #0
	mov r2, r0
	bl MTX_Concat33
	ldr r0, [r4, #0x37c]
	add r0, r0, #0x39c
	bl BossHelpers__RevertModifiedLights
	mov r0, r4
	mov r1, r5
	bl StageTask__Draw3D
	ldr r0, [r4, #0x37c]
	add r0, r0, #0x39c
	bl BossHelpers__ApplyModifiedLights
	add r0, r4, #0x48
	add r1, r0, #0x400
	mov r0, #0x1e
	bl BossHelpers__Model__SetMatrixMode
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// rocks the ship: the amplitude and the speed ease back to their resting values
NONMATCH_FUNC void Boss4Ship__HandleRocking(Boss4Ship *work)
{
#ifdef NON_MATCHING
// (the original's code can also ease upwards, under a test that leaves that branch unreachable)
if (work->tiltAmplitude > BOSS4SHIP_TILT_AMPLITUDE)
{
    if (work->tiltAmplitude - BOSS4SHIP_TILT_AMPLITUDE > 0x18)
        work->tiltAmplitude -= 0x18;
    else
        work->tiltAmplitude = BOSS4SHIP_TILT_AMPLITUDE;
}

if (work->tiltSpeed > BOSS4SHIP_TILT_SPEED)
{
    if (work->tiltSpeed - BOSS4SHIP_TILT_SPEED > 8)
        work->tiltSpeed -= 8;
    else
        work->tiltSpeed = BOSS4SHIP_TILT_SPEED;
}

work->tiltPhase += work->tiltSpeed;
work->gameWork.objWork.dir.z = -((FX_SinIdx((u16)work->tiltPhase) * work->tiltAmplitude) >> 12);
#else
    // clang-format off
	add r1, r0, #0x400
	ldrh ip, [r1, #0x7c]
	ldr r3, =0x00000222
	add r1, r0, #0x7c
	cmp ip, r3
	add r1, r1, #0x400
	bls _0216E298
	cmp ip, r3
	bhs _0216E27C
	sub r2, r3, ip
	cmp r2, #0x18
	addgt r2, ip, #0x18
	strgth r2, [r1]
	strleh r3, [r1]
	b _0216E298
_0216E27C:
	bls _0216E298
	rsb r2, r3, #0
	add r2, ip, r2
	cmp r2, #0x18
	subgt r2, ip, #0x18
	strgth r2, [r1]
	strleh r3, [r1]
_0216E298:
	ldrh r3, [r1, #4]
	cmp r3, #0xb6
	bls _0216E2E0
	bhs _0216E2C4
	rsb r2, r3, #0xb6
	cmp r2, #8
	addgt r2, r3, #8
	strgth r2, [r1, #4]
	movle r2, #0xb6
	strleh r2, [r1, #4]
	b _0216E2E0
_0216E2C4:
	bls _0216E2E0
	sub r2, r3, #0xb6
	cmp r2, #8
	subgt r2, r3, #8
	strgth r2, [r1, #4]
	movle r2, #0xb6
	strleh r2, [r1, #4]
_0216E2E0:
	ldrh ip, [r1, #2]
	ldrh r3, [r1, #4]
	ldr r2, =FX_SinCosTable_
	add r3, ip, r3
	strh r3, [r1, #2]
	ldrh r3, [r1, #2]
	ldrh ip, [r1]
	mov r1, r3, asr #4
	mov r1, r1, lsl #2
	ldrsh r1, [r2, r1]
	mul r1, ip, r1
	mov r1, r1, asr #0xc
	rsb r1, r1, #0
	strh r1, [r0, #0x34]
	bx lr
// clang-format on
#endif
}

// starts a rocking that dips one side first
NONMATCH_FUNC void Boss4Ship__RockFromRight(Boss4Ship *work, u16 amplitude)
{
#ifdef NON_MATCHING
work->tiltAmplitude = amplitude;
work->tiltPhase     = 0x8000;
work->tiltSpeed     = 0x222;
#else
    // clang-format off
	add r2, r0, #0x7c
	add r0, r0, #0x400
	strh r1, [r0, #0x7c]
	add r2, r2, #0x400
	mov r1, #0x8000
	ldr r0, =0x00000222
	strh r1, [r2, #2]
	strh r0, [r2, #4]
	bx lr
// clang-format on
#endif
}

// starts a rocking that dips the other side first
NONMATCH_FUNC void Boss4Ship__RockFromLeft(Boss4Ship *work, u16 amplitude)
{
#ifdef NON_MATCHING
work->tiltAmplitude = amplitude;
work->tiltPhase     = 0x1555;
work->tiltSpeed     = 0x222;
#else
    // clang-format off
	add r2, r0, #0x7c
	add r0, r0, #0x400
	ldr r3, =0x00001555
	strh r1, [r0, #0x7c]
	add r1, r2, #0x400
	ldr r0, =0x00000222
	strh r3, [r1, #2]
	strh r0, [r1, #4]
	bx lr
// clang-format on
#endif
}

// goes back to rocking gently
NONMATCH_FUNC void Boss4Ship__Action_Float(Boss4Ship *work)
{
#ifdef NON_MATCHING
work->shipState = Boss4Ship__ShipState_Float;
#else
    // clang-format off
	ldr r1, =Boss4Ship__ShipState_Float
	str r1, [r0, #0x478]
	bx lr
// clang-format on
#endif
}

// rocks on the water
NONMATCH_FUNC void Boss4Ship__ShipState_Float(Boss4Ship *work)
{
#ifdef NON_MATCHING
Boss4Ship__HandleRocking(work);
#else
    // clang-format off
	ldr ip, =Boss4Ship__HandleRocking
	bx ip
// clang-format on
#endif
}

// the core flashes when it is hit
NONMATCH_FUNC void Boss4Core__Flash(Boss4Core *work)
{
#ifdef NON_MATCHING
BossHelpers__SetPaletteAnimations(work->aniPalette, 1, 1, TRUE);
work->paletteFlashTimer = BOSS4_FLASH_TIME;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #1
	add r0, r4, #0x3a4
	mov r2, r1
	mov r3, r1
	add r0, r0, #0x400
	bl BossHelpers__SetPaletteAnimations
	add r0, r4, #0x700
	mov r1, #0x3c
	strh r1, [r0, #0xc4]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// ends the flash of a hit
NONMATCH_FUNC void Boss4Core__HandleFlash(Boss4Core *work)
{
#ifdef NON_MATCHING
if (work->paletteFlashTimer == 0)
    return;

work->paletteFlashTimer--;
if (work->paletteFlashTimer == 0)
    BossHelpers__SetPaletteAnimations(work->aniPalette, 1, 0, FALSE);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	add r1, r0, #0x700
	ldrh r2, [r1, #0xc4]
	cmp r2, #0
	ldmeqia sp!, {r3, pc}
	sub r2, r2, #1
	strh r2, [r1, #0xc4]
	ldrh r1, [r1, #0xc4]
	cmp r1, #0
	ldmneia sp!, {r3, pc}
	add r0, r0, #0x3a4
	mov r2, #0
	mov r3, r2
	add r0, r0, #0x400
	mov r1, #1
	bl BossHelpers__SetPaletteAnimations
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// every frame: the core's state, then its flight along its angle
NONMATCH_FUNC void Boss4Core__State_Active(Boss4Core *work)
{
#ifdef NON_MATCHING
work->coreState(work);

work->gameWork.objWork.velocity.x = -MultiplyFX(work->moveSpeed, FX_SinIdx(work->moveAngle));
work->gameWork.objWork.velocity.y = -MultiplyFX(work->moveSpeed, FX_CosIdx(work->moveAngle));

Boss4Core__HandleFlash(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x78c]
	blx r1
	add r1, r4, #0x700
	ldrh r0, [r1, #0x96]
	ldr r3, =FX_SinCosTable_
	ldr ip, [r4, #0x798]
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r2, [r3, r0]
	mov r0, r4
	smull lr, r2, ip, r2
	adds ip, lr, #0x800
	adc r2, r2, #0
	mov ip, ip, lsr #0xc
	orr ip, ip, r2, lsl #20
	rsb r2, ip, #0
	str r2, [r4, #0x98]
	ldrh r1, [r1, #0x96]
	ldr r2, [r4, #0x798]
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r1, r1, #1
	mov r1, r1, lsl #1
	ldrsh r1, [r3, r1]
	smull r3, r1, r2, r1
	adds r2, r3, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	rsb r1, r2, #0
	str r1, [r4, #0x9c]
	bl Boss4Core__HandleFlash
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// releases the core's model, palette and sound
NONMATCH_FUNC void Boss4Core__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss4Core *work = TaskGetWork(task, Boss4Core);

BossHelpers__ReleaseAnimation(&work->aniCore);
AnimatorMDL__Release(&work->aniCore.ani);
ReleasePaletteAnimator(&work->aniPalette[0]);
FreeSndHandle(work->sndHandle);

GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	add r0, r4, #0x3c8
	add r0, r0, #0x400
	bl BossHelpers__ReleaseAnimation
	add r0, r4, #0x3c8
	add r0, r0, #0x400
	bl AnimatorMDL__Release
	add r0, r4, #0x3a4
	add r0, r0, #0x400
	bl ReleasePaletteAnimator
	ldr r0, [r4, #0x7a0]
	bl FreeSndHandle
	mov r0, r5
	bl GameObject__Destructor
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// draws the core
NONMATCH_FUNC void Boss4Core__Draw(void)
{
#ifdef NON_MATCHING
Boss4Core *work = TaskGetWorkCurrent(Boss4Core);

if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW)
    return;

StageTask__Draw3D(&work->gameWork.objWork, &work->aniCore.ani.work);
AnimatePalette(&work->aniPalette[0]);
DrawAnimatedPalette(&work->aniPalette[0]);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r1, [r4, #0x20]
	tst r1, #0x20
	ldmneia sp!, {r4, pc}
	add r1, r4, #0x3c8
	add r1, r1, #0x400
	bl StageTask__Draw3D
	add r4, r4, #0x3a4
	add r0, r4, #0x400
	bl AnimatePalette
	add r0, r4, #0x400
	bl DrawAnimatedPalette
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// knocks the player off the core
NONMATCH_FUNC void Boss4Core__KnockBackPlayer(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player   = (Player *)rect1->parent;
Boss4Core *work = (Boss4Core *)rect2->parent;

Player__Action_AttackRecoil(player);
player->objWork.velocity.y = 0x5000;

if (player->objWork.position.x <= work->gameWork.objWork.position.x)
{
    player->objWork.flow.x = (work->gameWork.objWork.position.x + FX32_FROM_WHOLE(rect2->rect.left)) - (player->objWork.position.x + FX32_FROM_WHOLE(rect1->rect.right));
    player->objWork.velocity.x = -0x3000;
}
else
{
    player->objWork.flow.x = (work->gameWork.objWork.position.x + FX32_FROM_WHOLE(rect2->rect.right)) - (player->objWork.position.x + FX32_FROM_WHOLE(rect1->rect.left));
    player->objWork.velocity.x = 0x3000;
}
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r5, r0
	ldr r4, [r5, #0x1c]
	mov r7, r1
	mov r0, r4
	ldr r6, [r7, #0x1c]
	bl Player__Action_AttackRecoil
	mov r0, #0x5000
	str r0, [r4, #0x9c]
	ldr ip, [r6, #0x44]
	ldr r3, [r4, #0x44]
	cmp r3, ip
	ldrlesh r2, [r7, #0]
	ldrlesh r1, [r5, #6]
	suble r0, r0, #0x8000
	addle r2, ip, r2, lsl #12
	addle r1, r3, r1, lsl #12
	suble r1, r2, r1
	strle r1, [r4, #0xb0]
	strle r0, [r4, #0x98]
	ldmleia sp!, {r3, r4, r5, r6, r7, pc}
	ldrsh r2, [r7, #6]
	ldrsh r1, [r5, #0]
	mov r0, #0x3000
	add r2, ip, r2, lsl #12
	add r1, r3, r1, lsl #12
	sub r1, r2, r1
	str r1, [r4, #0xb0]
	str r0, [r4, #0x98]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// the player hits the core: the boss loses health and the core flies off or gets knocked away
NONMATCH_FUNC void Boss4Core__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player   = (Player *)rect1->parent;
Boss4Core *work = (Boss4Core *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

s16 action       = player->actionState;
BOOL isAttacking = FALSE;
if (action == PLAYER_ACTION_HOMING_ATTACK || action == PLAYER_ACTION_JUMPFALL || action == PLAYER_ACTION_FLAMEHOVER)
    isAttacking = TRUE;

if (!isAttacking)
{
    Boss4Core__OnTouch(rect1, rect2);
    return;
}

u16 phase  = Boss4Stage__GetBossPhase(work->stage);
u16 damage = Boss4Stage__GetHitDamage();
work->stage->health -= damage;

if (work->stage->health <= 0)
{
    if (work->action != BOSS4CORE_ACTION_CHASE)
    {
        work->stage->health = 1;

        u16 angle;
        s32 side;
        if (work->gameWork.objWork.position.x < player->objWork.position.x)
        {
            angle = 0x2000;
            side  = 1;
        }
        else
        {
            angle = 0xE000;
            side  = 2;
        }

        Boss4Core__Action_Flee(work, side);
        work->moveAngle = angle;
        work->moveSpeed = 0x8000;
        PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_BOSS_DAMAGE);
    }
    else
    {
        work->stage->health = 0;
        UpdateBossHealthHUD(work->stage->health);
        Boss4Core__Action_Die(work);
        PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TODOME_HIT);
        return;
    }
}
else
{
    PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_BOSS_DAMAGE);
    Boss4Core__Flash(work);

    if (work->action == BOSS4CORE_ACTION_ATTACHED)
        Boss4__Flash(work->stage->boss);
}

u16 flyAngle = work->gameWork.objWork.position.x < player->objWork.position.x ? 0x6000 : 0xA000;

if (phase != Boss4Stage__GetBossPhase(work->stage) && phase == 0)
{
    Boss4Core__Action_FlyOff(work, flyAngle);
}
else
{
    work->hitCount++;
    if (work->hitCount >= BOSS4CORE_HITS_TO_FLY_OFF)
    {
        if (work->action == BOSS4CORE_ACTION_EXPOSED)
            Boss4Core__Action_Return(work, flyAngle);

        if (work->action == BOSS4CORE_ACTION_ATTACHED)
            Boss4Core__Action_FlyOff(work, flyAngle);
    }
}

if (phase != Boss4Stage__GetBossPhase(work->stage) && phase == 1)
    ChangeBossBGMVariant(TRUE);

UpdateBossHealthHUD(work->stage->health);
BossFX__CreateHitA(BOSSFX3D_FLAG_NONE, player->objWork.position.x, -player->objWork.position.y, player->objWork.position.z);
Boss4Core__KnockBackPlayer(rect1, rect2);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #8
	mov r9, r0
	ldr r5, [r9, #0x1c]
	mov r8, r1
	ldrh r0, [r5, #0]
	ldr r4, [r8, #0x1c]
	cmp r0, #1
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	add r0, r5, #0x500
	ldrsh r0, [r0, #0xd4]
	mov r1, #0
	cmp r0, #0x12
	cmpne r0, #0x13
	cmpne r0, #0x5f
	moveq r1, #1
	cmp r1, #0
	beq _0216E7E0
	ldr r0, [r4, #0x37c]
	bl Boss4Stage__GetBossPhase
	mov r6, r0
	bl Boss4Stage__GetHitDamage
	ldr r1, [r4, #0x37c]
	add r1, r1, #0x300
	ldrsh r2, [r1, #0x94]
	sub r0, r2, r0
	strh r0, [r1, #0x94]
	ldr r0, [r4, #0x37c]
	add r0, r0, #0x300
	ldrsh r1, [r0, #0x94]
	cmp r1, #0
	bgt _0216E6C0
	ldr r1, [r4, #0x790]
	cmp r1, #4
	beq _0216E67C
	mov r1, #1
	strh r1, [r0, #0x94]
	ldr r2, [r4, #0x44]
	ldr r0, [r5, #0x44]
	cmp r2, r0
	movlt r7, #0x2000
	movge r1, #2
	mov r0, r4
	movge r7, #0xe000
	bl Boss4Core__Action_Flee
	add r0, r4, #0x700
	mov ip, #0x8c
	sub r1, ip, #0x8d
	strh r7, [r0, #0x96]
	mov r0, #0x8000
	str r0, [r4, #0x798]
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, ip}
	bl PlaySfxEx
	b _0216E6FC
_0216E67C:
	mov r1, #0
	strh r1, [r0, #0x94]
	ldr r0, [r4, #0x37c]
	add r0, r0, #0x300
	ldrsh r0, [r0, #0x94]
	bl UpdateBossHealthHUD
	mov r0, r4
	bl Boss4Core__Action_Die
	mov r4, #0xce
	sub r1, r4, #0xcf
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, r4}
	bl PlaySfxEx
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_0216E6C0:
	mov r7, #0x8c
	sub r1, r7, #0x8d
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, r7}
	bl PlaySfxEx
	mov r0, r4
	bl Boss4Core__Flash
	ldr r0, [r4, #0x790]
	cmp r0, #0
	bne _0216E6FC
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x37c]
	bl Boss4__Flash
_0216E6FC:
	ldr r1, [r4, #0x44]
	ldr r0, [r5, #0x44]
	cmp r1, r0
	movlt r7, #0x6000
	ldr r0, [r4, #0x37c]
	movge r7, #0xa000
	bl Boss4Stage__GetBossPhase
	cmp r6, r0
	beq _0216E738
	cmp r6, #0
	bne _0216E738
	mov r0, r4
	mov r1, r7
	bl Boss4Core__Action_FlyOff
	b _0216E784
_0216E738:
	add r0, r4, #0x700
	ldrh r1, [r0, #0x94]
	add r1, r1, #1
	strh r1, [r0, #0x94]
	ldrh r0, [r0, #0x94]
	cmp r0, #5
	blo _0216E784
	ldr r0, [r4, #0x790]
	cmp r0, #1
	bne _0216E76C
	mov r0, r4
	mov r1, r7
	bl Boss4Core__Action_Return
_0216E76C:
	ldr r0, [r4, #0x790]
	cmp r0, #0
	bne _0216E784
	mov r0, r4
	mov r1, r7
	bl Boss4Core__Action_FlyOff
_0216E784:
	ldr r0, [r4, #0x37c]
	bl Boss4Stage__GetBossPhase
	cmp r6, r0
	beq _0216E7A4
	cmp r6, #1
	bne _0216E7A4
	mov r0, #1
	bl ChangeBossBGMVariant
_0216E7A4:
	ldr r0, [r4, #0x37c]
	add r0, r0, #0x300
	ldrsh r0, [r0, #0x94]
	bl UpdateBossHealthHUD
	ldr r0, [r5, #0x48]
	ldr r1, [r5, #0x44]
	rsb r2, r0, #0
	ldr r3, [r5, #0x4c]
	mov r0, #0
	bl BossFX__CreateHitA
	mov r0, r9
	mov r1, r8
	bl Boss4Core__KnockBackPlayer
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_0216E7E0:
	mov r0, r9
	mov r1, r8
	bl Boss4Core__OnTouch
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// the player touches the core without attacking
NONMATCH_FUNC void Boss4Core__OnTouch(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

Boss4Core__KnockBackPlayer(rect1, rect2);
BossFX__CreateHitB(BOSSFX3D_FLAG_NONE, player->objWork.position.x, -player->objWork.position.y, player->objWork.position.z);
PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_BOSS_DAMAGE);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	ldr r4, [r0, #0x1c]
	ldrh r2, [r4, #0]
	cmp r2, #1
	addne sp, sp, #8
	ldmneia sp!, {r4, pc}
	bl Boss4Core__KnockBackPlayer
	ldr r0, [r4, #0x48]
	ldr r1, [r4, #0x44]
	rsb r2, r0, #0
	ldr r3, [r4, #0x4c]
	mov r0, #0
	bl BossFX__CreateHitB
	mov ip, #0x8c
	sub r1, ip, #0x8d
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, ip}
	bl PlaySfxEx
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the core can be hit
NONMATCH_FUNC void Boss4Core__EnableHurtBox(Boss4Core *work)
{
#ifdef NON_MATCHING
work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].flag |= OBS_RECT_WORK_FLAG_ENABLED;
#else
    // clang-format off
	ldr r1, [r0, #0x230]
	orr r1, r1, #4
	str r1, [r0, #0x230]
	bx lr
// clang-format on
#endif
}

// the core can't be hit
NONMATCH_FUNC void Boss4Core__DisableHurtBox(Boss4Core *work)
{
#ifdef NON_MATCHING
work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
#else
    // clang-format off
	ldr r1, [r0, #0x230]
	bic r1, r1, #4
	str r1, [r0, #0x230]
	bx lr
// clang-format on
#endif
}

// the core pushes the player away on touch
NONMATCH_FUNC void Boss4Core__EnableAttackBox(Boss4Core *work)
{
#ifdef NON_MATCHING
work->gameWork.colliders[GAMEOBJECT_COLLIDER_ATK].flag |= OBS_RECT_WORK_FLAG_ENABLED;
#else
    // clang-format off
	ldr r1, [r0, #0x270]
	orr r1, r1, #4
	str r1, [r0, #0x270]
	bx lr
// clang-format on
#endif
}

// the core no longer pushes the player away
NONMATCH_FUNC void Boss4Core__DisableAttackBox(Boss4Core *work)
{
#ifdef NON_MATCHING
work->gameWork.colliders[GAMEOBJECT_COLLIDER_ATK].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
#else
    // clang-format off
	ldr r1, [r0, #0x270]
	bic r1, r1, #4
	str r1, [r0, #0x270]
	bx lr
// clang-format on
#endif
}

// the core goes back into the boss
NONMATCH_FUNC void Boss4Core__Action_Attach(Boss4Core *work)
{
#ifdef NON_MATCHING
work->action    = BOSS4CORE_ACTION_ATTACHED;
work->coreState = Boss4Core__CoreState_Attached;
work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_ROTATION;

Boss4__DisableCoreBox(work->stage->boss);
if (work->stage->boss->aiState == BOSS4_AI_WAIT)
    Boss4__AI_Decide(work->stage->boss);

work->hitCount = 0;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0
	ldr r0, =Boss4Core__CoreState_Attached
	str r1, [r4, #0x790]
	str r0, [r4, #0x78c]
	ldr r0, [r4, #0x20]
	bic r0, r0, #0x100
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x37c]
	bl Boss4__DisableCoreBox
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x37c]
	ldr r1, [r0, #0x7d4]
	cmp r1, #0xc
	bne _0216E8D8
	bl Boss4__AI_Decide
_0216E8D8:
	add r0, r4, #0x700
	mov r1, #0
	strh r1, [r0, #0x94]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the core comes out of the boss, to be hit
NONMATCH_FUNC void Boss4Core__Action_Expose(Boss4Core *work)
{
#ifdef NON_MATCHING
work->action    = BOSS4CORE_ACTION_EXPOSED;
work->coreState = Boss4Core__CoreState_Exposed;
Boss4Core__EnableHurtBox(work);
Boss4Core__DisableAttackBox(work);

work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_ROTATION;
MTX_RotZ33(&work->aniCore.ani.work.rotation, FX_SinIdx((u16)FLOAT_DEG_TO_IDX(180.0)), FX_CosIdx((u16)FLOAT_DEG_TO_IDX(180.0)));

Boss4__EnableCoreBox(work->stage->boss);
if (work->stage->boss->aiState == BOSS4_AI_WAIT)
    Boss4__AI_Decide(work->stage->boss);

work->hitCount = 0;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r2, #1
	ldr r1, =Boss4Core__CoreState_Exposed
	str r2, [r4, #0x790]
	str r1, [r4, #0x78c]
	bl Boss4Core__EnableHurtBox
	mov r0, r4
	bl Boss4Core__DisableAttackBox
	ldr r2, =FX_SinCosTable_+0x00002000
	ldr r1, [r4, #0x20]
	add r0, r4, #0x3ec
	orr r3, r1, #0x100
	ldrsh r1, [r2, #0]
	ldrsh r2, [r2, #2]
	str r3, [r4, #0x20]
	add r0, r0, #0x400
	bl MTX_RotZ33_
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x37c]
	bl Boss4__EnableCoreBox
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x37c]
	ldr r1, [r0, #0x7d4]
	cmp r1, #0xc
	bne _0216E958
	bl Boss4__AI_Decide
_0216E958:
	add r0, r4, #0x700
	mov r1, #0
	strh r1, [r0, #0x94]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the core heads back into the boss
NONMATCH_FUNC void Boss4Core__Action_Return(Boss4Core *work, u16 angle)
{
#ifdef NON_MATCHING
if (work->action != BOSS4CORE_ACTION_EXPOSED)
{
    work->coreState = Boss4Core__CoreState_Return;
}
else
{
    work->coreState = Boss4Core__CoreState_StartReturn;
    work->moveAngle = angle;
}

work->action = BOSS4CORE_ACTION_RETURN;
work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_ROTATION;
MTX_RotZ33(&work->aniCore.ani.work.rotation, FX_SinIdx((u16)FLOAT_DEG_TO_IDX(180.0)), FX_CosIdx((u16)FLOAT_DEG_TO_IDX(180.0)));

work->aniCore.ani.work.scale.x = BOSS4CORE_LOOSE_SCALE;
work->aniCore.ani.work.scale.y = BOSS4CORE_LOOSE_SCALE;
work->aniCore.ani.work.scale.z = BOSS4CORE_LOOSE_SCALE;
Boss4Core__DisableHurtBox(work);
Boss4Core__EnableAttackBox(work);
work->homingTimer = 0;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x790]
	cmp r0, #1
	ldrne r0, =Boss4Core__CoreState_Return
	strne r0, [r4, #0x78c]
	bne _0216E99C
	ldr r2, =Boss4Core__CoreState_StartReturn
	add r0, r4, #0x700
	str r2, [r4, #0x78c]
	strh r1, [r0, #0x96]
_0216E99C:
	ldr r2, =FX_SinCosTable_+0x00002000
	mov r0, #2
	str r0, [r4, #0x790]
	ldr r1, [r4, #0x20]
	add r0, r4, #0x3ec
	orr r3, r1, #0x100
	ldrsh r1, [r2, #0]
	ldrsh r2, [r2, #2]
	add r0, r0, #0x400
	str r3, [r4, #0x20]
	bl MTX_RotZ33_
	ldr r1, =0x00006999
	mov r0, r4
	str r1, [r4, #0x7e0]
	str r1, [r4, #0x7e4]
	str r1, [r4, #0x7e8]
	bl Boss4Core__DisableHurtBox
	mov r0, r4
	bl Boss4Core__EnableAttackBox
	add r0, r4, #0x700
	mov r1, #0
	strh r1, [r0, #0x9c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the core flies off to the ship's mast
NONMATCH_FUNC void Boss4Core__Action_FlyOff(Boss4Core *work, u16 angle)
{
#ifdef NON_MATCHING
if (work->action != BOSS4CORE_ACTION_ATTACHED)
{
    work->coreState = Boss4Core__CoreState_FlyOff;
}
else
{
    work->coreState = Boss4Core__CoreState_StartFlyOff;
    work->moveAngle = angle;
}

work->action = BOSS4CORE_ACTION_FLY_OFF;
work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_ROTATION;
MTX_RotZ33(&work->aniCore.ani.work.rotation, FX_SinIdx((u16)FLOAT_DEG_TO_IDX(180.0)), FX_CosIdx((u16)FLOAT_DEG_TO_IDX(180.0)));
Boss4Core__DisableHurtBox(work);
Boss4Core__EnableAttackBox(work);
Boss4__EnableCoreBox(work->stage->boss);
work->homingTimer = 0;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x790]
	cmp r0, #0
	ldrne r0, =Boss4Core__CoreState_FlyOff
	strne r0, [r4, #0x78c]
	bne _0216EA34
	ldr r2, =Boss4Core__CoreState_StartFlyOff
	add r0, r4, #0x700
	str r2, [r4, #0x78c]
	strh r1, [r0, #0x96]
_0216EA34:
	ldr r2, =FX_SinCosTable_+0x00002000
	mov r0, #3
	str r0, [r4, #0x790]
	ldr r1, [r4, #0x20]
	add r0, r4, #0x3ec
	orr r3, r1, #0x100
	ldrsh r1, [r2, #0]
	ldrsh r2, [r2, #2]
	add r0, r0, #0x400
	str r3, [r4, #0x20]
	bl MTX_RotZ33_
	mov r0, r4
	bl Boss4Core__DisableHurtBox
	mov r0, r4
	bl Boss4Core__EnableAttackBox
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x37c]
	bl Boss4__EnableCoreBox
	add r0, r4, #0x700
	mov r1, #0
	strh r1, [r0, #0x9c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the health is gone: the core breaks loose and flies between the places of the deck
NONMATCH_FUNC void Boss4Core__Action_Flee(Boss4Core *work, s32 side)
{
#ifdef NON_MATCHING
work->action    = BOSS4CORE_ACTION_CHASE;
work->coreState = Boss4Core__CoreState_Flee;
Boss4Core__EnableHurtBox(work);
Boss4Core__DisableAttackBox(work);
work->gameWork.objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;

MI_CpuClear16(&work->data.chase, sizeof(work->data.chase));
work->data.chase.side       = side;
work->data.chase.chaseTimer = BOSS4CORE_CHASE_TIME;
work->data.chase.solidTimer = BOSS4CORE_SOLID_TIME;

work->aniCore.ani.work.scale.x = BOSS4CORE_LOOSE_SCALE;
work->aniCore.ani.work.scale.y = BOSS4CORE_LOOSE_SCALE;
work->aniCore.ani.work.scale.z = BOSS4CORE_LOOSE_SCALE;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	mov r3, #4
	ldr r2, =Boss4Core__CoreState_Flee
	str r3, [r4, #0x790]
	mov r5, r1
	str r2, [r4, #0x78c]
	bl Boss4Core__EnableHurtBox
	mov r0, r4
	bl Boss4Core__DisableAttackBox
	ldr r0, [r4, #0x18]
	add r1, r4, #0x380
	orr r0, r0, #2
	str r0, [r4, #0x18]
	mov r0, #0
	mov r2, #0x10
	bl MIi_CpuClear16
	str r5, [r4, #0x380]
	mov r0, #0x258
	str r0, [r4, #0x384]
	mov r1, #0x3c
	ldr r0, =0x00006999
	str r1, [r4, #0x388]
	str r0, [r4, #0x7e0]
	str r0, [r4, #0x7e4]
	str r0, [r4, #0x7e8]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// starts the boss's death
NONMATCH_FUNC void Boss4Core__Action_Die(Boss4Core *work)
{
#ifdef NON_MATCHING
work->action    = BOSS4CORE_ACTION_DEATH;
work->coreState = Boss4Core__CoreState_Die;
work->coreState(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov r2, #5
	ldr r1, =Boss4Core__CoreState_Die
	str r2, [r0, #0x790]
	str r1, [r0, #0x78c]
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// inside the boss: follows the model's core joint
NONMATCH_FUNC void Boss4Core__CoreState_Attached(Boss4Core *work)
{
#ifdef NON_MATCHING
Boss4 *boss = work->stage->boss;

fx32 z = boss->mtxCore.m[3][2];
fx32 y = -boss->mtxCore.m[3][1];
work->gameWork.objWork.position.x = boss->mtxCore.m[3][0];
work->gameWork.objWork.position.y = y;
work->gameWork.objWork.position.z = z;
work->aniCore.ani.work.rotation   = *(const FXMatrix33 *)&boss->mtxCore;
work->aniCore.ani.work.scale.x    = BOSS4_MODEL_SCALE;
work->aniCore.ani.work.scale.y    = BOSS4_MODEL_SCALE;
work->aniCore.ani.work.scale.z    = BOSS4_MODEL_SCALE;

if (work->stage->boss->action == BOSS4_ACTION_PIECES)
    Boss4Core__DisableHurtBox(work);
else
    Boss4Core__EnableHurtBox(work);

Boss4Core__DisableAttackBox(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x37c]
	add r0, r4, #0x3ec
	ldr r3, [r1, #0x37c]
	add ip, r0, #0x400
	ldr r1, [r3, #0x3fc]
	ldr r2, [r3, #0x400]
	ldr r0, [r3, #0x3f8]
	rsb r1, r1, #0
	str r0, [r4, #0x44]
	str r1, [r4, #0x48]
	add lr, r3, #0x3d4
	str r2, [r4, #0x4c]
	ldmia lr!, {r0, r1, r2, r3}
	stmia ip!, {r0, r1, r2, r3}
	ldmia lr!, {r0, r1, r2, r3}
	stmia ip!, {r0, r1, r2, r3}
	ldr r1, [lr]
	ldr r0, =0x000034CC
	str r1, [ip]
	str r0, [r4, #0x7e0]
	str r0, [r4, #0x7e4]
	str r0, [r4, #0x7e8]
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x37c]
	ldr r0, [r0, #0x7e8]
	cmp r0, #0xc
	mov r0, r4
	bne _0216EBAC
	bl Boss4Core__DisableHurtBox
	b _0216EBB0
_0216EBAC:
	bl Boss4Core__EnableHurtBox
_0216EBB0:
	mov r0, r4
	bl Boss4Core__DisableAttackBox
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// rides on the ship's mast
NONMATCH_FUNC void Boss4Core__CoreState_Exposed(Boss4Core *work)
{
#ifdef NON_MATCHING
Boss4Ship__GetMastPosition(work->stage->ship, &work->gameWork.objWork.position);
#else
    // clang-format off
	ldr r2, [r0, #0x37c]
	ldr ip, =Boss4Ship__GetMastPosition
	add r1, r0, #0x44
	ldr r0, [r2, #0x384]
	bx ip
// clang-format on
#endif
}

// tells the boss's AI to wait, then flies back
NONMATCH_FUNC void Boss4Core__CoreState_StartReturn(Boss4Core *work)
{
#ifdef NON_MATCHING
work->homingTimer = 0;
Boss4__AI_Wait(work->stage->boss);
work->coreState = Boss4Core__CoreState_Return;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x700
	mov r1, #0
	strh r1, [r0, #0x9c]
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x37c]
	bl Boss4__AI_Wait
	ldr r0, =Boss4Core__CoreState_Return
	str r0, [r4, #0x78c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// flies back into the boss
NONMATCH_FUNC void Boss4Core__CoreState_Return(Boss4Core *work)
{
#ifdef NON_MATCHING
switch (work->stage->boss->action)
{
    case BOSS4_ACTION_SLASH:
    case BOSS4_ACTION_KICK:
    case BOSS4_ACTION_FINISHER:
    case BOSS4_ACTION_FIREBALLS:
    case BOSS4_ACTION_FIRECOLUMN:
        Boss4__Action_Idle(work->stage->boss);
        break;

    case BOSS4_ACTION_PIECES:
        Boss4__Action_Reassemble(work->stage->boss);
        break;

    case BOSS4_ACTION_DAZE:
        Boss4__Action_Recover(work->stage->boss);
        break;
}

if (work->homingTimer < BOSS4CORE_HOMING_TIME)
    work->homingTimer++;

Boss4 *boss = work->stage->boss;

VecFx32 target = *(const VecFx32 *)&boss->mtxCore.m[3][0];
target.y       = -target.y;

fx32 distanceY = MATH_ABS(work->gameWork.objWork.position.y - target.y);
fx32 distanceX = MATH_ABS(work->gameWork.objWork.position.x - target.x);
if (distanceX < 0x8000 && distanceY < 0x8000)
{
    if (boss->action != BOSS4_ACTION_IDLE)
        return;

    CreateDrawFadeTask(BOSS4CORE_FADE_FLAGS, 0x800);
    PlayHandleStageSfx(work->sndHandle, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_CORE_SET);
    DisableSpatialVolume();
    ProcessSpatialVoiceClip(work->sndHandle, &work->gameWork.objWork.position);
    EnableSpatialVolume();
    Boss4Core__Action_Attach(work);
    return;
}

Boss4Core__FlyTowards(work, &target);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x14
	mov r5, r0
	ldr r0, [r5, #0x37c]
	ldr r0, [r0, #0x37c]
	ldr r1, [r0, #0x7e8]
	cmp r1, #0xe
	addls pc, pc, r1, lsl #2
	b _0216EC7C
_0216EC2C:
	b _0216EC7C
	b _0216EC7C
	b _0216EC7C
	b _0216EC7C
	b _0216EC7C
	b _0216EC78
	b _0216EC78
	b _0216EC78
	b _0216EC78
	b _0216EC78
	b _0216EC7C
	b _0216EC7C
	b _0216EC68
	b _0216EC7C
	b _0216EC70
_0216EC68:
	bl Boss4__Action_Reassemble
	b _0216EC7C
_0216EC70:
	bl Boss4__Action_Recover
	b _0216EC7C
_0216EC78:
	bl Boss4__Action_Idle
_0216EC7C:
	add r0, r5, #0x700
	ldrh r1, [r0, #0x9c]
	add r3, sp, #8
	cmp r1, #0xb4
	addlo r1, r1, #1
	strloh r1, [r0, #0x9c]
	ldr r0, [r5, #0x37c]
	ldr r6, [r0, #0x37c]
	add r0, r6, #0x3f8
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [sp, #0xc]
	rsb r4, r0, #0
	str r4, [sp, #0xc]
	ldr r0, [r5, #0x48]
	ldr r1, [r5, #0x44]
	subs r2, r0, r4
	ldr r0, [sp, #8]
	rsbmi r2, r2, #0
	subs r0, r1, r0
	rsbmi r0, r0, #0
	cmp r0, #0x8000
	cmplt r2, #0x8000
	bge _0216ED40
	ldr r0, [r6, #0x7e8]
	cmp r0, #1
	addne sp, sp, #0x14
	ldmneia sp!, {r3, r4, r5, r6, pc}
	ldr r0, =0x00000303
	mov r1, #0x800
	bl CreateDrawFadeTask
	mov r2, #0
	mov r0, #0xbb
	sub r1, r0, #0xbc
	str r2, [sp]
	str r0, [sp, #4]
	ldr r0, [r5, #0x7a0]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r5, #0x7a0]
	add r1, r5, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	mov r0, r5
	bl Boss4Core__Action_Attach
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, r5, r6, pc}
_0216ED40:
	add r0, r5, #0x700
	ldrh r0, [r0, #0x9c]
	mov r1, #0xb4000
	mov r0, r0, lsl #0xc
	bl FX_Div
	ldr r1, [r5, #0x48]
	mov r2, r0, lsl #0x10
	ldr r3, [r5, #0x44]
	ldr r0, [sp, #8]
	sub r1, r1, r4
	sub r0, r3, r0
	mov r4, r2, asr #0x10
	bl FX_Atan2Idx
	mov r3, #0x3000
	rsb r3, r3, #0
	umull r2, r6, r4, r3
	mvn r1, #0
	ldr ip, =0x00AAA000
	mla r6, r4, r1, r6
	adds r1, r2, #0x800
	mov lr, r1, lsr #0xc
	mov r1, r0
	mov r2, r4, asr #0x1f
	mla r6, r2, r3, r6
	adc r0, r6, #0
	orr lr, lr, r0, lsl #20
	add r0, lr, #0x5000
	str r0, [r5, #0x798]
	mov r3, #0
	add r0, r5, #0x700
	ldrh r0, [r0, #0x96]
	umull r6, lr, r4, ip
	mla lr, r4, r3, lr
	mla lr, r2, ip, lr
	adds r3, r6, #0x800
	adc r2, lr, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r2, lsl #20
	add r2, r3, #0xb6000
	mov r2, r2, lsl #4
	mov r2, r2, lsr #0x10
	bl VecMath__TurnToAngle
	add r1, r5, #0x700
	strh r0, [r1, #0x96]
	ldr r1, [r5, #0x4c]
	cmp r1, #0
	bge _0216EE1C
	rsb r0, r1, #0
	cmp r0, #0x1000
	addgt r0, r1, #0x1000
	strgt r0, [r5, #0x4c]
	movle r0, #0
	add sp, sp, #0x14
	strle r0, [r5, #0x4c]
	ldmia sp!, {r3, r4, r5, r6, pc}
_0216EE1C:
	addle sp, sp, #0x14
	ldmleia sp!, {r3, r4, r5, r6, pc}
	cmp r1, #0x1000
	subgt r0, r1, #0x1000
	strgt r0, [r5, #0x4c]
	movle r0, #0
	strle r0, [r5, #0x4c]
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// tells the boss's AI to wait, then flies off
NONMATCH_FUNC void Boss4Core__CoreState_StartFlyOff(Boss4Core *work)
{
#ifdef NON_MATCHING
Boss4__AI_Wait(work->stage->boss);
Boss4__Action_Idle(work->stage->boss);

work->aniCore.ani.work.scale.x = BOSS4CORE_LOOSE_SCALE;
work->aniCore.ani.work.scale.y = BOSS4CORE_LOOSE_SCALE;
work->aniCore.ani.work.scale.z = BOSS4CORE_LOOSE_SCALE;
work->homingTimer              = 0;
work->coreState                = Boss4Core__CoreState_FlyOff;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x37c]
	bl Boss4__AI_Wait
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x37c]
	bl Boss4__Action_Idle
	ldr r1, =0x00006999
	add r0, r4, #0x700
	str r1, [r4, #0x7e0]
	str r1, [r4, #0x7e4]
	str r1, [r4, #0x7e8]
	mov r2, #0
	ldr r1, =Boss4Core__CoreState_FlyOff
	strh r2, [r0, #0x9c]
	str r1, [r4, #0x78c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// flies off to the ship's mast
NONMATCH_FUNC void Boss4Core__CoreState_FlyOff(Boss4Core *work)
{
#ifdef NON_MATCHING
if (work->homingTimer < BOSS4CORE_HOMING_TIME)
    work->homingTimer++;

VecFx32 target;
Boss4Ship__GetMastPosition(work->stage->ship, &target);

fx32 distanceZ = MATH_ABS(work->gameWork.objWork.position.z - target.z);
fx32 distanceY = MATH_ABS(work->gameWork.objWork.position.y - target.y);
fx32 distanceX = MATH_ABS(work->gameWork.objWork.position.x - target.x);
if (distanceX < 0x8000 && distanceY < 0x8000 && distanceZ == 0)
{
    CreateDrawFadeTask(BOSS4CORE_FADE_FLAGS, 0x800);
    PlayHandleStageSfx(work->sndHandle, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_CORE_SET);
    DisableSpatialVolume();
    ProcessSpatialVoiceClip(work->sndHandle, &work->gameWork.objWork.position);
    EnableSpatialVolume();
    Boss4Core__Action_Expose(work);
    return;
}

Boss4Core__FlyTowards(work, &target);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x14
	mov r5, r0
	add r0, r5, #0x700
	ldrh r1, [r0, #0x9c]
	cmp r1, #0xb4
	addlo r1, r1, #1
	strloh r1, [r0, #0x9c]
	ldr r0, [r5, #0x37c]
	add r1, sp, #8
	ldr r0, [r0, #0x384]
	bl Boss4Ship__GetMastPosition
	ldr r1, [r5, #0x4c]
	ldr r0, [sp, #0x10]
	subs r2, r1, r0
	ldr r1, [r5, #0x48]
	ldr r0, [sp, #0xc]
	rsbmi r2, r2, #0
	subs r3, r1, r0
	ldr r1, [r5, #0x44]
	ldr r0, [sp, #8]
	rsbmi r3, r3, #0
	subs r0, r1, r0
	rsbmi r0, r0, #0
	cmp r0, #0x8000
	cmplt r3, #0x8000
	bge _0216EF60
	cmp r2, #0
	bne _0216EF60
	ldr r0, =0x00000303
	mov r1, #0x800
	bl CreateDrawFadeTask
	mov r2, #0
	mov r0, #0xbb
	str r2, [sp]
	sub r1, r0, #0xbc
	str r0, [sp, #4]
	ldr r0, [r5, #0x7a0]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r5, #0x7a0]
	add r1, r5, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	mov r0, r5
	bl Boss4Core__Action_Expose
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, r5, r6, pc}
_0216EF60:
	add r0, r5, #0x700
	ldrh r0, [r0, #0x9c]
	mov r1, #0xb4000
	mov r0, r0, lsl #0xc
	bl FX_Div
	mov r2, r0, lsl #0x10
	ldr r4, [r5, #0x44]
	ldr r0, [sp, #8]
	ldr r3, [r5, #0x48]
	ldr r1, [sp, #0xc]
	sub r0, r4, r0
	sub r1, r3, r1
	mov r4, r2, asr #0x10
	bl FX_Atan2Idx
	mov r3, #0x3000
	rsb r3, r3, #0
	umull r2, r6, r4, r3
	mvn r1, #0
	ldr ip, =0x00AAA000
	mla r6, r4, r1, r6
	adds r1, r2, #0x800
	mov lr, r1, lsr #0xc
	mov r1, r0
	mov r2, r4, asr #0x1f
	mla r6, r2, r3, r6
	adc r0, r6, #0
	orr lr, lr, r0, lsl #20
	add r0, lr, #0x5000
	str r0, [r5, #0x798]
	mov r3, #0
	add r0, r5, #0x700
	ldrh r0, [r0, #0x96]
	umull r6, lr, r4, ip
	mla lr, r4, r3, lr
	mla lr, r2, ip, lr
	adds r3, r6, #0x800
	adc r2, lr, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r2, lsl #20
	add r2, r3, #0xb6000
	mov r2, r2, lsl #4
	mov r2, r2, lsr #0x10
	bl VecMath__TurnToAngle
	add r1, r5, #0x700
	strh r0, [r1, #0x96]
	ldr r1, [r5, #0x4c]
	cmp r1, #0
	bge _0216F040
	rsb r0, r1, #0
	cmp r0, #0x1000
	addgt r0, r1, #0x1000
	strgt r0, [r5, #0x4c]
	movle r0, #0
	add sp, sp, #0x14
	strle r0, [r5, #0x4c]
	ldmia sp!, {r3, r4, r5, r6, pc}
_0216F040:
	addle sp, sp, #0x14
	ldmleia sp!, {r3, r4, r5, r6, pc}
	cmp r1, #0x1000
	subgt r0, r1, #0x1000
	strgt r0, [r5, #0x4c]
	movle r0, #0
	strle r0, [r5, #0x4c]
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// picks where the loose core flies next: one of the four places it isn't at, nor the player's quarter
NONMATCH_FUNC s32 Boss4Core__PickPlace(Boss4Core *work)
{
#ifdef NON_MATCHING
// (one more than the places: the array then sits in the stack frame where the original has it)
s32 list[5];
s32 count  = 0;
Boss4 *boss = work->stage->boss;

s32 area = boss->ai.playerArea;
if (area == 0 || area == boss->ai.bossArea)
{
    s32 current = work->data.chase.side;
    for (s32 i = 1; i < 5; i++)
    {
        if (current != i)
            list[count++] = i;
    }
}
else
{
    s32 current = work->data.chase.side;
    for (s32 i = 1; i < 5; i++)
    {
        if (current != i && area != i)
            list[count++] = i;
    }
}

return list[FX_ModS32(mtMathRand(), count)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	sub sp, sp, #0x10
	ldr r2, [r0, #0x37c]
	mov r1, #0
	ldr r2, [r2, #0x37c]
	add r2, r2, #0x394
	ldr r3, [r2, #0x404]
	cmp r3, #0
	ldrne r2, [r2, #0x400]
	cmpne r3, r2
	bne _0216F0C0
	ldr r3, [r0, #0x380]
	mov r2, #1
	add r0, sp, #0
_0216F0A4:
	cmp r3, r2
	strne r2, [r0, r1, lsl #2]
	add r2, r2, #1
	addne r1, r1, #1
	cmp r2, #5
	blt _0216F0A4
	b _0216F0E8
_0216F0C0:
	ldr r2, [r0, #0x380]
	mov ip, #1
	add r0, sp, #0
_0216F0CC:
	cmp r2, ip
	cmpne r3, ip
	strne ip, [r0, r1, lsl #2]
	add ip, ip, #1
	addne r1, r1, #1
	cmp ip, #5
	blt _0216F0CC
_0216F0E8:
	ldr r3, =_mt_math_rand
	ldr r0, =0x00196225
	ldr ip, [r3]
	ldr r2, =0x3C6EF35F
	mla r2, ip, r0, r2
	mov r0, r2, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r2, [r3]
	bl FX_ModS32
	add r1, sp, #0
	ldr r0, [r1, r0, lsl #2]
	add sp, sp, #0x10
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// the loose core's flight: it jitters, homes on its place, then picks the next one
NONMATCH_FUNC void Boss4Core__CoreState_Flee(Boss4Core *work)
{
#ifdef NON_MATCHING
if (work->data.chase.chaseTimer > 0)
    work->data.chase.chaseTimer--;

if (work->data.chase.solidTimer > 0)
{
    work->data.chase.solidTimer--;
    if (work->data.chase.solidTimer == 0)
        work->gameWork.objWork.flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
}

if ((work->data.chase.frame++ & 3) == 0)
{
    work->gameWork.objWork.position.x += 0x14000 - MultiplyFX(mtMathRand() >> 4, 0x28000);
    work->gameWork.objWork.position.y += 0x14000 - MultiplyFX(mtMathRand() >> 4, 0x28000);
}

s32 side    = work->data.chase.side;
fx32 targetX = ((const fx32 *)sBoss4CorePlaceX)[side * 2];
fx32 targetY = ((const fx32 *)sBoss4CorePlaceY)[side * 2];

fx32 dx = work->gameWork.objWork.position.x - targetX;
fx32 dy = work->gameWork.objWork.position.y - targetY;

fx32 absX = MATH_ABS(dx);
fx32 absY = MATH_ABS(dy);

fx32 distance;
if (absX > absY)
    distance = MultiplyFX(absX, 0xF5E) + MultiplyFX(absY, 0x65D);
else
    distance = MultiplyFX(absY, 0xF5E) + MultiplyFX(absX, 0x65D);

u16 angle = FX_Atan2Idx(dx, dy);

s16 progress;
if (work->data.chase.chaseTimer >= BOSS4CORE_CHASE_SPEEDUP_TIME)
    progress = 0x1000;
else
    progress = FX_Div(work->data.chase.chaseTimer << 12, FX32_FROM_WHOLE(BOSS4CORE_CHASE_SPEEDUP_TIME));

fx32 speed = MultiplyFX(progress, 0x2000) + 0x1800;
if (work->moveSpeed < speed)
{
    if (speed - work->moveSpeed <= 0x199)
        work->moveSpeed = speed;
    else
        work->moveSpeed += 0x199;
}
else if (work->moveSpeed > speed)
{
    if (work->moveSpeed - speed > 0x199)
        work->moveSpeed -= 0x199;
    else
        work->moveSpeed = speed;
}

work->moveAngle = VecMath__TurnToAngle(work->moveAngle, angle, 0x2D8);

if (distance < 0xF000)
{
    if (work->data.chase.chaseTimer <= 0)
        work->coreState = Boss4Core__CoreState_GiveUp;
    else
        work->data.chase.side = Boss4Core__PickPlace(work);
}
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	mov r5, r0
	add r4, r5, #0x380
	ldr r0, [r4, #4]
	cmp r0, #0
	subgt r0, r0, #1
	strgt r0, [r4, #4]
	ldr r0, [r4, #8]
	cmp r0, #0
	ble _0216F168
	subs r0, r0, #1
	str r0, [r4, #8]
	ldreq r0, [r5, #0x18]
	biceq r0, r0, #2
	streq r0, [r5, #0x18]
_0216F168:
	ldrh r1, [r4, #0xc]
	add r0, r1, #1
	strh r0, [r4, #0xc]
	tst r1, #3
	bne _0216F228
	ldr r8, =_mt_math_rand
	ldr r2, =0x00196225
	ldr r1, [r8, #0]
	ldr r3, =0x3C6EF35F
	mov r7, #0
	mla r0, r1, r2, r3
	mov r1, r0, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r6, #0x28000
	umull r10, r9, r1, r6
	mla r9, r1, r7, r9
	mov r1, r1, asr #0x1f
	adds r10, r10, #0x800
	mla r9, r1, r6, r9
	str r0, [r8]
	adc r0, r9, #0
	mov r1, r10, lsr #0xc
	orr r1, r1, r0, lsl #20
	ldr r9, [r5, #0x44]
	rsb r0, r1, #0x14000
	add r0, r9, r0
	str r0, [r5, #0x44]
	ldr r1, [r8, #0]
	mla r0, r1, r2, r3
	mov r1, r0, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	umull r3, r2, r1, r6
	adds r3, r3, #0x800
	str r0, [r8]
	mla r2, r1, r7, r2
	mov r0, r1, asr #0x1f
	mla r2, r0, r6, r2
	adc r0, r2, #0
	mov r1, r3, lsr #0xc
	orr r1, r1, r0, lsl #20
	ldr r2, [r5, #0x48]
	rsb r0, r1, #0x14000
	add r0, r2, r0
	str r0, [r5, #0x48]
_0216F228:
	ldr r6, [r4, #0]
	ldr r0, =sBoss4CorePlaceX
	ldr r1, =sBoss4CorePlaceY
	ldr r2, [r5, #0x44]
	ldr r0, [r0, r6, lsl #3]
	ldr r3, [r5, #0x48]
	ldr r1, [r1, r6, lsl #3]
	subs r0, r2, r0
	sub r1, r3, r1
	rsbmi r3, r0, #0
	movpl r3, r0
	cmp r1, #0
	rsblt ip, r1, #0
	movge ip, r1
	cmp r3, ip
	ldr r10, =0x00000F5E
	ble _0216F2BC
	mov lr, #0
	umull r2, r9, r3, r10
	mla r9, r3, lr, r9
	ldr r6, =0x0000065D
	mov r3, r3, asr #0x1f
	umull r8, r7, ip, r6
	adds r2, r2, #0x800
	mla r9, r3, r10, r9
	adc r9, r9, #0
	adds r3, r8, #0x800
	mov r2, r2, lsr #0xc
	mla r7, ip, lr, r7
	mov r8, ip, asr #0x1f
	mla r7, r8, r6, r7
	adc r6, r7, #0
	mov r3, r3, lsr #0xc
	orr r2, r2, r9, lsl #20
	orr r3, r3, r6, lsl #20
	add r7, r2, r3
	b _0216F308
_0216F2BC:
	ldr lr, =0x0000065D
	umull r2, r9, ip, r10
	mov r6, #0
	mla r9, ip, r6, r9
	umull r8, r7, r3, lr
	mla r7, r3, r6, r7
	mov ip, ip, asr #0x1f
	mov r3, r3, asr #0x1f
	adds r2, r2, #0x800
	mla r9, ip, r10, r9
	adc r9, r9, #0
	adds r8, r8, #0x800
	mla r7, r3, lr, r7
	mov r2, r2, lsr #0xc
	adc r3, r7, #0
	mov r6, r8, lsr #0xc
	orr r2, r2, r9, lsl #20
	orr r6, r6, r3, lsl #20
	add r7, r2, r6
_0216F308:
	bl FX_Atan2Idx
	ldr r1, [r4, #4]
	mov r6, r0
	cmp r1, #0xf0
	movge r3, #0x1000
	bge _0216F334
	mov r0, r1, lsl #0xc
	mov r1, #0xf0000
	bl FX_Div
	mov r0, r0, lsl #0x10
	mov r3, r0, asr #0x10
_0216F334:
	mov r0, r3, asr #0x1f
	mov r1, r0, lsl #0xd
	mov r0, #0x800
	adds r2, r0, r3, lsl #13
	orr r1, r1, r3, lsr #19
	adc r0, r1, #0
	mov r1, r2, lsr #0xc
	orr r1, r1, r0, lsl #20
	ldr r2, [r5, #0x798]
	add r3, r1, #0x1800
	cmp r2, r3
	bge _0216F388
	ldr r0, =0x00000199
	sub r1, r3, r2
	cmp r1, r0
	strle r3, [r5, #0x798]
	ble _0216F3A4
	add r0, r2, #0x99
	add r0, r0, #0x100
	str r0, [r5, #0x798]
	b _0216F3A4
_0216F388:
	ble _0216F3A4
	ldr r0, =0x00000199
	sub r1, r2, r3
	cmp r1, r0
	subgt r0, r2, r0
	strgt r0, [r5, #0x798]
	strle r3, [r5, #0x798]
_0216F3A4:
	add r0, r5, #0x700
	ldrh r0, [r0, #0x96]
	mov r1, r6
	mov r2, #0x2d8
	bl VecMath__TurnToAngle
	add r1, r5, #0x700
	strh r0, [r1, #0x96]
	cmp r7, #0xf000
	ldmgeia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
	ldr r0, [r4, #4]
	cmp r0, #0
	ldrle r0, =Boss4Core__CoreState_GiveUp
	strle r0, [r5, #0x78c]
	ldmleia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
	mov r0, r5
	bl Boss4Core__PickPlace
	str r0, [r4]
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// the chase is over: back to the mast, with some health back
NONMATCH_FUNC void Boss4Core__CoreState_GiveUp(Boss4Core *work)
{
#ifdef NON_MATCHING
VecFx32 target;
Boss4Ship__GetMastPosition(work->stage->ship, &target);

fx32 distanceY = MATH_ABS(work->gameWork.objWork.position.y - target.y);
fx32 distanceX = MATH_ABS(work->gameWork.objWork.position.x - target.x);
if (distanceX < 0x8000 && distanceY < 0x8000)
{
    work->stage->health = HUD_BOSS_HEALTH_MAX / 4;
    UpdateBossHealthHUD(work->stage->health);
    CreateDrawFadeTask(BOSS4CORE_FADE_FLAGS, 0x800);
    PlayHandleStageSfx(work->sndHandle, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_CORE_SET);
    DisableSpatialVolume();
    ProcessSpatialVoiceClip(work->sndHandle, &work->gameWork.objWork.position);
    EnableSpatialVolume();
    Boss4Core__Action_Expose(work);
    return;
}

u16 angle = FX_Atan2Idx(work->gameWork.objWork.position.x - target.x, work->gameWork.objWork.position.y - target.y);

if (work->moveSpeed < 0x1800)
{
    if (0x1800 - work->moveSpeed <= 0x199)
        work->moveSpeed = 0x1800;
    else
        work->moveSpeed += 0x199;
}
else if (work->moveSpeed > 0x1800)
{
    if (work->moveSpeed - 0x1800 > 0x199)
        work->moveSpeed -= 0x199;
    else
        work->moveSpeed = 0x1800;
}

work->moveAngle = VecMath__TurnToAngle(work->moveAngle, angle, 0x2D8);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x14
	mov r4, r0
	ldr r0, [r4, #0x37c]
	add r1, sp, #8
	ldr r0, [r0, #0x384]
	bl Boss4Ship__GetMastPosition
	ldr r1, [r4, #0x48]
	ldr r0, [sp, #0xc]
	ldr r2, [r4, #0x44]
	subs r1, r1, r0
	rsbmi r3, r1, #0
	ldr r0, [sp, #8]
	movpl r3, r1
	subs r0, r2, r0
	rsbmi r2, r0, #0
	movpl r2, r0
	cmp r2, #0x8000
	cmplt r3, #0x8000
	bge _0216F4D4
	ldr r0, [r4, #0x37c]
	mov r1, #0x100
	add r0, r0, #0x300
	strh r1, [r0, #0x94]
	ldr r0, [r4, #0x37c]
	add r0, r0, #0x300
	ldrsh r0, [r0, #0x94]
	bl UpdateBossHealthHUD
	ldr r0, =0x00000303
	mov r1, #0x800
	bl CreateDrawFadeTask
	mov r2, #0
	mov r0, #0xbb
	str r2, [sp]
	sub r1, r0, #0xbc
	str r0, [sp, #4]
	ldr r0, [r4, #0x7a0]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r4, #0x7a0]
	add r1, r4, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	mov r0, r4
	bl Boss4Core__Action_Expose
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, pc}
_0216F4D4:
	bl FX_Atan2Idx
	ldr r3, [r4, #0x798]
	mov r1, r0
	cmp r3, #0x1800
	bge _0216F510
	ldr r0, =0x00000199
	rsb r2, r3, #0x1800
	cmp r2, r0
	movle r0, #0x1800
	strle r0, [r4, #0x798]
	ble _0216F530
	add r0, r3, #0x99
	add r0, r0, #0x100
	str r0, [r4, #0x798]
	b _0216F530
_0216F510:
	ble _0216F530
	ldr r0, =0x00000199
	sub r2, r3, #0x1800
	cmp r2, r0
	subgt r0, r3, r0
	strgt r0, [r4, #0x798]
	movle r0, #0x1800
	strle r0, [r4, #0x798]
_0216F530:
	add r0, r4, #0x700
	ldrh r0, [r0, #0x96]
	mov r2, #0x2d8
	bl VecMath__TurnToAngle
	add r1, r4, #0x700
	strh r0, [r1, #0x96]
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// the player is in one of the lower quarters
NONMATCH_FUNC BOOL Boss4Core__IsPlayerOnLowerDeck(Boss4Core *work)
{
#ifdef NON_MATCHING
s32 area = work->stage->boss->ai.playerArea;

return area == 1 || area == 2;
#else
    // clang-format off
	ldr r0, [r0, #0x37c]
	ldr r0, [r0, #0x37c]
	ldr r0, [r0, #0x798]
	cmp r0, #1
	cmpne r0, #2
	movne r0, #0
	moveq r0, #1
	bx lr
// clang-format on
#endif
}

// the player is on the upper deck, or nowhere
NONMATCH_FUNC BOOL Boss4Core__IsPlayerNotOnLowerDeck(Boss4Core *work)
{
#ifdef NON_MATCHING
return !Boss4Core__IsPlayerOnLowerDeck(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss4Core__IsPlayerOnLowerDeck
	cmp r0, #0
	moveq r0, #1
	movne r0, #0
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// darkens the far background's palette by as much as the stage's lights have gone out
NONMATCH_FUNC void Boss4Core__DarkenBackground(Boss4Core *work)
{
#ifdef NON_MATCHING
s16 brightness = work->stage->lightConfig.brightness;

DarkenColors(work->data.palette, work->fadedPalette, 256, MATH_ABS(brightness));
DC_StoreRange(work->fadedPalette, sizeof(work->fadedPalette));
QueueUncompressedPalette(work->fadedPalette, 256, PALETTE_MODE_SPRITE, VRAMSystem__VRAM_PALETTE_BG[0]);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x37c]
	add r1, r4, #0x580
	add r0, r0, #0x300
	ldrsh r2, [r0, #0xcc]
	add r0, r4, #0x380
	cmp r2, #0
	rsblt r2, r2, #0
	and r3, r2, #0xff
	mov r2, #0x100
	bl DarkenColors
	add r0, r4, #0x580
	mov r1, #0x200
	bl DC_StoreRange
	ldr r1, =VRAMSystem__VRAM_PALETTE_BG
	add r0, r4, #0x580
	ldr r3, [r1, #0]
	mov r1, #0x100
	mov r2, #0
	bl QueueUncompressedPalette
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the boss dies: everything stops but the three objects, and the explosions start
NONMATCH_FUNC void Boss4Core__CoreState_Die(Boss4Core *work)
{
#ifdef NON_MATCHING
MI_CpuClear16(&work->data, offsetof(Boss4Core, field_78A) - offsetof(Boss4Core, data));
Boss4Core__DisableHurtBox(work);
Boss4Core__DisableAttackBox(work);
Boss4__DisableCoreBox(work->stage->boss);
Boss4__DisableWeaponBox(work->stage->boss);
Boss4__DisableBodyBox(work->stage->boss);

playerGameStatus.flags &= ~PLAYERGAMESTATUS_FLAG_FREEZE_TIME;
StopStageBGM();

work->aniCore.ani.speedMultiplier = 0;
work->moveSpeed                   = 0;
Boss4__AI_Wait(work->stage->boss);
Boss4__Action_Defeated(work->stage->boss);
work->stage->aniStage.ani.speedMultiplier = 0;
EnableObjectManagerFlag2();

work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;
work->stage->boss->gameWork.objWork.flag |= STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;
work->stage->gameWork.objWork.flag |= STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;

BossFX__CreatePirateExplode2(BOSSFX3D_FLAG_NONE, gPlayer->objWork.position.x, -gPlayer->objWork.position.y, gPlayer->objWork.position.z);
PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TYRANNO_BITE);

work->deathTimer = 0;
work->coreState  = Boss4Core__CoreState_DieLook;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r2, =0x0000040A
	add r1, r4, #0x380
	mov r0, #0
	bl MIi_CpuClear16
	mov r0, r4
	bl Boss4Core__DisableHurtBox
	mov r0, r4
	bl Boss4Core__DisableAttackBox
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x37c]
	bl Boss4__DisableCoreBox
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x37c]
	bl Boss4__DisableWeaponBox
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x37c]
	bl Boss4__DisableBodyBox
	ldr r0, =playerGameStatus
	ldr r1, [r0, #0]
	bic r1, r1, #1
	str r1, [r0]
	bl StopStageBGM
	mov r0, #0
	str r0, [r4, #0x8e0]
	str r0, [r4, #0x798]
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x37c]
	bl Boss4__AI_Wait
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x37c]
	bl Boss4__Action_Defeated
	mov r1, #0
	ldr r0, [r4, #0x37c]
	str r1, [r0, #0x4ec]
	bl EnableObjectManagerFlag2
	ldr r0, [r4, #0x18]
	ldr r1, =gPlayer
	orr r0, r0, #0x20
	str r0, [r4, #0x18]
	ldr r2, [r4, #0x37c]
	mov r0, #0
	ldr r3, [r2, #0x37c]
	ldr r2, [r3, #0x18]
	orr r2, r2, #0x20
	str r2, [r3, #0x18]
	ldr r3, [r4, #0x37c]
	ldr r2, [r3, #0x18]
	orr r2, r2, #0x20
	str r2, [r3, #0x18]
	ldr r3, [r1, #0]
	ldr r1, [r3, #0x44]
	ldr r2, [r3, #0x48]
	ldr r3, [r3, #0x4c]
	rsb r2, r2, #0
	bl BossFX__CreatePirateExplode2
	mov r0, #0
	str r0, [sp]
	mov r1, #0x90
	str r1, [sp, #4]
	sub r1, r1, #0x91
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r1, #0
	add r0, r4, #0x780
	strh r1, [r0, #8]
	ldr r0, =Boss4Core__CoreState_DieLook
	str r0, [r4, #0x78c]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// after a moment, the camera of the other screen turns to the core
NONMATCH_FUNC void Boss4Core__CoreState_DieLook(Boss4Core *work)
{
#ifdef NON_MATCHING
work->deathTimer++;
if (work->deathTimer != 90)
    return;

BossArenaCamera *camera;
s32 area = work->stage->boss->ai.playerArea;
if (area == 1 || area == 2)
    camera = BossArena__GetCamera(2);
else
    camera = BossArena__GetCamera(1);

BossArena__SetTracker1TargetPos(camera, work->gameWork.objWork.position.x, -work->gameWork.objWork.position.y, work->gameWork.objWork.position.z);
BossArena__SetAmplitudeXZTarget(camera, 0x96000);
BossArena__SetAmplitudeYTarget(camera, 0);
BossArena__SetTracker1Speed(camera, 0xCC, 0xCC);
BossArena__SetTracker0Speed(camera, 0xCC, 0xCC);

work->coreState = Boss4Core__CoreState_DieFadeInit;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	add r0, r4, #0x780
	ldrh r1, [r0, #8]
	add r1, r1, #1
	strh r1, [r0, #8]
	ldrh r0, [r0, #8]
	cmp r0, #0x5a
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x37c]
	ldr r0, [r0, #0x798]
	cmp r0, #1
	cmpne r0, #2
	beq _0216F768
	mov r0, #1
	bl BossArena__GetCamera
	b _0216F770
_0216F768:
	mov r0, #2
	bl BossArena__GetCamera
_0216F770:
	ldr r2, [r4, #0x48]
	mov r5, r0
	ldr r1, [r4, #0x44]
	ldr r3, [r4, #0x4c]
	mov r0, r5
	rsb r2, r2, #0
	bl BossArena__SetTracker1TargetPos
	mov r0, r5
	mov r1, #0x96000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r5
	mov r1, #0
	bl BossArena__SetAmplitudeYTarget
	mov r1, #0xcc
	mov r0, r5
	mov r2, r1
	bl BossArena__SetTracker1Speed
	mov r1, #0xcc
	mov r0, r5
	mov r2, r1
	bl BossArena__SetTracker0Speed
	ldr r0, =Boss4Core__CoreState_DieFadeInit
	str r0, [r4, #0x78c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// that screen's backgrounds fade to black, and the palette is kept to be darkened
NONMATCH_FUNC void Boss4Core__CoreState_DieFadeInit(Boss4Core *work)
{
#ifdef NON_MATCHING
SwapBuffer3D *sb = GetSwapBuffer3DWork();

RenderCoreGFXControl *control = &sb->gfxControl[Boss4Core__IsPlayerNotOnLowerDeck(work)];

MI_CpuClear16(&control->blendManager, sizeof(control->blendManager));
control->blendManager.blendControl.effect     = BLENDTYPE_FADEOUT;
control->blendManager.blendControl.plane1_BG0 = TRUE;
control->blendManager.blendControl.value |= GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ;

MI_CpuCopyFast((const void *)VRAMSystem__VRAM_PALETTE_BG[0], work->data.palette, sizeof(work->data.palette));

work->deathTimer = 0;
work->coreState  = Boss4Core__CoreState_DieExplode;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl GetSwapBuffer3DWork
	mov r4, r0
	mov r0, r5
	bl Boss4Core__IsPlayerNotOnLowerDeck
	mov r1, #0x5c
	mla r4, r0, r1, r4
	add r1, r4, #0x20
	mov r0, #0
	mov r2, #6
	bl MIi_CpuClear16
	ldrh r2, [r4, #0x20]
	ldr r0, =VRAMSystem__VRAM_PALETTE_BG
	add r1, r5, #0x380
	bic r2, r2, #0xc0
	orr r2, r2, #0xc0
	strh r2, [r4, #0x20]
	ldrh r3, [r4, #0x20]
	ldr r0, [r0, #0]
	mov r2, #0x200
	bic r3, r3, #1
	orr r3, r3, #1
	strh r3, [r4, #0x20]
	ldrh r3, [r4, #0x20]
	orr r3, r3, #0x1e
	strh r3, [r4, #0x20]
	bl MIi_CpuCopyFast
	add r0, r5, #0x780
	mov r2, #0
	ldr r1, =Boss4Core__CoreState_DieExplode
	strh r2, [r0, #8]
	str r1, [r5, #0x78c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the lights go out while the boss explodes
NONMATCH_FUNC void Boss4Core__CoreState_DieExplode(Boss4Core *work)
{
#ifdef NON_MATCHING
if (work->stage->lightConfig.brightness != -16)
{
    work->fadeLightTimer++;
    if (work->fadeLightTimer > 1)
    {
        work->fadeLightTimer = 0;
        work->stage->lightConfig.brightness--;
    }
}

SwapBuffer3D *sb              = GetSwapBuffer3DWork();
RenderCoreGFXControl *control = &sb->gfxControl[Boss4Core__IsPlayerNotOnLowerDeck(work)];
if (control->blendManager.coefficient.value < 16)
{
    work->fadeCoefTimer++;
    if (work->fadeCoefTimer > 2)
    {
        work->fadeCoefTimer = 0;
        control->blendManager.coefficient.value++;
    }
}

Boss4Core__DarkenBackground(work);

for (s32 i = 0; i < (s32)ARRAY_COUNT(BossArena__explosionFXSpawnTime); i++)
{
    if (work->deathTimer == BossArena__explosionFXSpawnTime[i])
    {
        BossFX__CreatePirateExplode0(BOSSFX3D_FLAG_NONE, work->gameWork.objWork.position.x, -work->gameWork.objWork.position.y, work->gameWork.objWork.position.z);
        PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TODOME_EFFECT);
        CreateDrawFadeTask((u16)((Boss4Core__IsPlayerOnLowerDeck(work) ? 0x200 : 0x100) | 3), 0x2000);
        ShakeScreenCycle(0x3000, 0x3000, 0x600);
    }
}

if (work->deathTimer++ > 210)
    work->coreState = Boss4Core__CoreState_DieBurst;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #8
	mov r10, r0
	ldr r1, [r10, #0x37c]
	mvn r0, #0xf
	add r1, r1, #0x300
	ldrsh r2, [r1, #0xcc]
	cmp r2, r0
	beq _0216F8B8
	add r0, r10, #0x780
	ldrh r2, [r0, #2]
	add r2, r2, #1
	strh r2, [r0, #2]
	ldrh r2, [r0, #2]
	cmp r2, #1
	bls _0216F8B8
	mov r2, #0
	strh r2, [r0, #2]
	ldrsh r0, [r1, #0xcc]
	sub r0, r0, #1
	strh r0, [r1, #0xcc]
_0216F8B8:
	bl GetSwapBuffer3DWork
	mov r4, r0
	mov r0, r10
	bl Boss4Core__IsPlayerNotOnLowerDeck
	mov r1, #0x5c
	mla r2, r0, r1, r4
	ldrh r0, [r2, #0x24]
	cmp r0, #0x10
	bhs _0216F90C
	add r0, r10, #0x780
	ldrh r1, [r0, #0]
	add r1, r1, #1
	strh r1, [r0]
	ldrh r1, [r0, #0]
	cmp r1, #2
	bls _0216F90C
	mov r1, #0
	strh r1, [r0]
	ldrh r0, [r2, #0x24]
	add r0, r0, #1
	strh r0, [r2, #0x24]
_0216F90C:
	mov r0, r10
	bl Boss4Core__DarkenBackground
	mov r9, #0
	ldr r8, =BossArena__explosionFXSpawnTime
	add r4, r10, #0x780
	mov r7, r9
	mov r11, r9
	mov r6, #0xcd
	mvn r5, #0
_0216F930:
	ldrh r1, [r4, #8]
	ldr r0, [r8, r9, lsl #2]
	cmp r1, r0
	bne _0216F9AC
	ldr r1, [r10, #0x48]
	ldr r3, [r10, #0x4c]
	rsb r2, r1, #0
	ldr r1, [r10, #0x44]
	mov r0, r7
	bl BossFX__CreatePirateExplode0
	str r11, [sp]
	mov r0, r11
	mov r1, r5
	mov r2, r5
	mov r3, r5
	str r6, [sp, #4]
	bl PlaySfxEx
	mov r0, r10
	bl Boss4Core__IsPlayerOnLowerDeck
	cmp r0, #0
	moveq r0, #0x100
	movne r0, #0x200
	orr r0, r0, #3
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r1, #0x2000
	bl CreateDrawFadeTask
	mov r0, #0x3000
	mov r1, r0
	mov r2, #0x600
	bl ShakeScreenCycle
_0216F9AC:
	add r9, r9, #1
	cmp r9, #3
	blt _0216F930
	add r0, r10, #0x780
	ldrh r2, [r0, #8]
	add r1, r2, #1
	strh r1, [r0, #8]
	cmp r2, #0xd2
	ldrhi r0, =Boss4Core__CoreState_DieBurst
	strhi r0, [r10, #0x78c]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// the last, big explosion
NONMATCH_FUNC void Boss4Core__CoreState_DieBurst(Boss4Core *work)
{
#ifdef NON_MATCHING
BossFX3D *explosion = BossFX__CreatePirateExplode1(BOSSFX3D_FLAG_NONE, work->gameWork.objWork.position.x, -work->gameWork.objWork.position.y, work->gameWork.objWork.position.z);

explosion->objWork.scale.x                = FLOAT_TO_FX32(2.0);
explosion->objWork.scale.y                = FLOAT_TO_FX32(2.0);
explosion->objWork.scale.z                = FLOAT_TO_FX32(2.0);
explosion->aniModel.ani.speedMultiplier   = 0x555;
MTX_RotX33(&explosion->aniModel.ani.work.rotation, FX_SinIdx((u16)FLOAT_DEG_TO_IDX(30.0)), FX_CosIdx((u16)FLOAT_DEG_TO_IDX(30.0)));

ShakeScreenCycle(0xA000, 0x3000, 0xE3);
PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_BOSS_EXPLOSION);

work->stage->aniStage.ani.speedMultiplier = FLOAT_TO_FX32(1.0);
work->deathTimer                          = 0;
work->coreState                           = Boss4Core__CoreState_DieFadeOut;
work->coreState(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x48]
	ldr r1, [r4, #0x44]
	rsb r2, r0, #0
	ldr r3, [r4, #0x4c]
	mov r0, #0
	bl BossFX__CreatePirateExplode1
	ldr r2, =FX_SinCosTable_+0x00000500
	mov ip, #0x2000
	str ip, [r0, #0x38]
	str ip, [r0, #0x3c]
	ldrsh r1, [r2, #0x54]
	ldrsh r2, [r2, #0x56]
	ldr r3, =0x00000555
	str ip, [r0, #0x40]
	str r3, [r0, #0x280]
	add r0, r0, #0x18c
	bl MTX_RotX33_
	mov r0, #0xa000
	mov r1, #0x3000
	mov r2, #0xe3
	bl ShakeScreenCycle
	mov r0, #0
	str r0, [sp]
	mov r1, #0x8d
	str r1, [sp, #4]
	sub r1, r1, #0x8e
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, [r4, #0x37c]
	mov r2, #0x1000
	str r2, [r0, #0x4ec]
	mov r1, #0
	add r0, r4, #0x700
	strh r1, [r0, #0x88]
	ldr r1, =Boss4Core__CoreState_DieFadeOut
	mov r0, r4
	str r1, [r4, #0x78c]
	blx r1
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the lights come back and the screens fade to white
NONMATCH_FUNC void Boss4Core__CoreState_DieFadeOut(Boss4Core *work)
{
#ifdef NON_MATCHING
Boss4Stage *stage = work->stage;
SwapBuffer3D *sb  = GetSwapBuffer3DWork();

BOOL lightsBack  = FALSE;
BOOL screenFaded = FALSE;

if (stage->lightConfig.brightness != 0)
    stage->lightConfig.brightness++;
else
    lightsBack = TRUE;

if (sb->gfxControl[0].brightness < 16)
{
    if (work->deathTimer > 180)
    {
        work->fadeScreenTimer++;
        if (work->fadeScreenTimer > 3)
        {
            sb->gfxControl[0].brightness++;
            sb->gfxControl[1].brightness++;
            work->fadeScreenTimer = 0;
        }
    }
}
else
{
    screenFaded = TRUE;
}

Boss4Core__DarkenBackground(work);
work->deathTimer++;

if (lightsBack && screenFaded)
    work->coreState = Boss4Core__CoreState_Dead;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r4, [r6, #0x37c]
	bl GetSwapBuffer3DWork
	add r1, r4, #0x300
	ldrsh r2, [r1, #0xcc]
	mov r4, #0
	mov r5, r4
	cmp r2, #0
	addne r2, r2, #1
	strneh r2, [r1, #0xcc]
	ldrsh r1, [r0, #0x58]
	moveq r4, #1
	cmp r1, #0x10
	bge _0216FB28
	add r1, r6, #0x780
	ldrh r2, [r1, #8]
	cmp r2, #0xb4
	bls _0216FB2C
	ldrh r2, [r1, #6]
	add r2, r2, #1
	strh r2, [r1, #6]
	ldrh r2, [r1, #6]
	cmp r2, #3
	bls _0216FB2C
	ldrsh r3, [r0, #0x58]
	mov r2, #0
	add r3, r3, #1
	strh r3, [r0, #0x58]
	ldrsh r3, [r0, #0xb4]
	add r3, r3, #1
	strh r3, [r0, #0xb4]
	strh r2, [r1, #6]
	b _0216FB2C
_0216FB28:
	mov r5, #1
_0216FB2C:
	mov r0, r6
	bl Boss4Core__DarkenBackground
	add r0, r6, #0x780
	ldrh r1, [r0, #8]
	cmp r4, #0
	cmpne r5, #0
	add r1, r1, #1
	strh r1, [r0, #8]
	ldrne r0, =Boss4Core__CoreState_Dead
	strne r0, [r6, #0x78c]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// the stage may end
NONMATCH_FUNC void Boss4Core__CoreState_Dead(Boss4Core *work)
{
#ifdef NON_MATCHING
UNUSED(work);

playerGameStatus.flags |= PLAYERGAMESTATUS_FLAG_CAN_CHANGE_EVENT;
#else
    // clang-format off
	ldr r0, =playerGameStatus
	ldr r1, [r0, #0]
	orr r1, r1, #4
	str r1, [r0]
	bx lr
// clang-format on
#endif
}

// the boss flashes with its core
NONMATCH_FUNC void Boss4__Flash(Boss4 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetPaletteAnimations(work->aniPalette, BOSS4_PALETTE_COUNT, 1, TRUE);
work->paletteFlashTimer = BOSS4_FLASH_TIME;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #4
	mov r2, #1
	mov r3, r2
	add r0, r0, #0x400
	mov r1, #0x10
	bl BossHelpers__SetPaletteAnimations
	add r0, r4, #0x600
	mov r1, #0x3c
	strh r1, [r0, #4]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// ends the flash of a hit
NONMATCH_FUNC void Boss4__HandleFlash(Boss4 *work)
{
#ifdef NON_MATCHING
if (work->paletteFlashTimer == 0)
    return;

work->paletteFlashTimer--;
if (work->paletteFlashTimer == 0)
    BossHelpers__SetPaletteAnimations(work->aniPalette, BOSS4_PALETTE_COUNT, 0, FALSE);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	add r1, r0, #0x600
	ldrh r2, [r1, #4]
	cmp r2, #0
	ldmeqia sp!, {r3, pc}
	sub r2, r2, #1
	strh r2, [r1, #4]
	ldrh r1, [r1, #4]
	cmp r1, #0
	ldmneia sp!, {r3, pc}
	add r0, r0, #4
	mov r2, #0
	mov r3, r2
	add r0, r0, #0x400
	mov r1, #0x10
	bl BossHelpers__SetPaletteAnimations
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// the attack boxes of the boss's three colliders, set around its limbs
RUSH_INLINE void Boss4__SetAttackBox(OBS_RECT_WORK *collider, s16 left, s16 top, s16 back, s16 right, s16 bottom, s16 front)
{
    collider->flag |= OBS_RECT_WORK_FLAG_ENABLED;
    ObjRect__SetBox3D(&collider->rect, left, top, back, right, bottom, front);
}

// one frame of the boss: it "presses buttons" as a player would, and acts on them
NONMATCH_FUNC void Boss4__State_Active(Boss4 *work)
{
#ifdef NON_MATCHING
Boss4__AI_Observe(work);
u16 buttons = work->inputState(work);
ReadPadInput(&work->input, buttons);
work->bossState(work);
Boss4__HandleFlash(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss4__AI_Observe
	ldr r1, [r4, #0x7d0]
	mov r0, r4
	blx r1
	mov r1, r0
	add r0, r4, #0x380
	bl ReadPadInput
	ldr r1, [r4, #0x7e4]
	mov r0, r4
	blx r1
	mov r0, r4
	bl Boss4__HandleFlash
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// releases the boss's model, palettes and sounds
NONMATCH_FUNC void Boss4__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss4 *work = TaskGetWork(task, Boss4);

BossHelpers__ReleaseAnimation(&work->aniBody);
AnimatorMDL__Release(&work->aniBody.ani);

for (s32 i = 0; i < BOSS4_PALETTE_COUNT; i++)
{
    ReleasePaletteAnimator(&work->aniPalette[i]);
}

FreeSndHandle(work->sndHandles[0]);
FreeSndHandle(work->sndHandles[1]);

GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	bl GetTaskWork_
	mov r4, r0
	add r0, r4, #0x208
	add r0, r0, #0x400
	bl BossHelpers__ReleaseAnimation
	add r0, r4, #0x208
	add r0, r0, #0x400
	bl AnimatorMDL__Release
	add r0, r4, #4
	add r6, r0, #0x400
	mov r5, #0
_0216FC58:
	mov r0, r6
	bl ReleasePaletteAnimator
	add r5, r5, #1
	cmp r5, #0x10
	add r6, r6, #0x20
	blt _0216FC58
	ldr r0, [r4, #0x788]
	bl FreeSndHandle
	ldr r0, [r4, #0x78c]
	bl FreeSndHandle
	mov r0, r7
	bl GameObject__Destructor
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// draws the pirate and reads back where its core joint is
NONMATCH_FUNC void Boss4__Draw(void)
{
#ifdef NON_MATCHING
Boss4 *work = TaskGetWorkCurrent(Boss4);

if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW)
    return;

BossHelpers__RevertModifiedLights(&work->stage->lightConfig);
StageTask__Draw3D(&work->gameWork.objWork, &work->aniBody.ani.work);
BossHelpers__ApplyModifiedLights(&work->stage->lightConfig);
BossHelpers__Model__SetMatrixMode(BOSS4_MTXSTACK_CENTER, &work->mtxCore);

for (s32 i = 0; i < BOSS4_PALETTE_COUNT; i++)
{
    AnimatePalette(&work->aniPalette[i]);
    DrawAnimatedPalette(&work->aniPalette[i]);
}
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x20]
	tst r0, #0x20
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x37c]
	add r0, r0, #0x39c
	bl BossHelpers__RevertModifiedLights
	add r1, r4, #0x208
	mov r0, r4
	add r1, r1, #0x400
	bl StageTask__Draw3D
	ldr r0, [r4, #0x37c]
	add r0, r0, #0x39c
	bl BossHelpers__ApplyModifiedLights
	add r1, r4, #0x3d4
	mov r0, #0x1e
	bl BossHelpers__Model__SetMatrixMode
	add r0, r4, #4
	add r5, r0, #0x400
	mov r4, #0
_0216FCE4:
	mov r0, r5
	bl AnimatePalette
	mov r0, r5
	bl DrawAnimatedPalette
	add r4, r4, #1
	cmp r4, #0x10
	add r5, r5, #0x20
	blt _0216FCE4
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// checks its three boxes: the weapon's, the core's and the body's
NONMATCH_FUNC void Boss4__Collide(void)
{
#ifdef NON_MATCHING
Boss4 *work = TaskGetWorkCurrent(Boss4);

if (work->gameWork.objWork.flag & (STAGE_TASK_FLAG_DESTROYED | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME))
    return;

if (work->gameWork.objWork.flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION)
    return;

if (work->gameWork.colliders[0].flag & OBS_RECT_WORK_FLAG_ENABLED)
    StageTask__HandleCollider(work->gameWork.colliders[0].parent, &work->gameWork.colliders[0]);

if (work->gameWork.colliders[1].flag & OBS_RECT_WORK_FLAG_ENABLED)
    BossHelpers__Collision__HandleColliderSimple(&work->gameWork.colliders[1], work->mtxCore.m[3][0], -work->mtxCore.m[3][1], work->mtxCore.m[3][2]);

if (work->gameWork.colliders[2].flag & OBS_RECT_WORK_FLAG_ENABLED)
    StageTask__HandleCollider(work->gameWork.colliders[2].parent, &work->gameWork.colliders[2]);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x18]
	tst r0, #0xc
	ldmneia sp!, {r4, pc}
	tst r0, #2
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0x230]
	tst r0, #4
	beq _0216FD40
	ldr r0, [r4, #0x234]
	add r1, r4, #0x218
	bl StageTask__HandleCollider
_0216FD40:
	ldr r0, [r4, #0x270]
	tst r0, #4
	beq _0216FD64
	ldr r2, [r4, #0x3fc]
	ldr r1, [r4, #0x3f8]
	ldr r3, [r4, #0x400]
	add r0, r4, #0x258
	rsb r2, r2, #0
	bl BossHelpers__Collision__HandleColliderSimple
_0216FD64:
	ldr r0, [r4, #0x2b0]
	tst r0, #4
	ldmeqia sp!, {r4, pc}
	ldr r0, [r4, #0x2b4]
	add r1, r4, #0x298
	bl StageTask__HandleCollider
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the player hits the core while it is inside the boss: enough hits stagger the boss
NONMATCH_FUNC void Boss4__OnDefend_Core(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;
Boss4 *work    = (Boss4 *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

Player__Action_AttackRecoil(player);
player->objWork.velocity.y = player->objWork.position.y <= -work->mtxCore.m[3][1] ? -0x5000 : 0x5000;

fx32 velocity;
if (player->objWork.position.x > work->mtxCore.m[3][0])
{
    player->objWork.flow.x = (work->mtxCore.m[3][0] + FX32_FROM_WHOLE(rect2->rect.right)) - (player->objWork.position.x + FX32_FROM_WHOLE(rect1->rect.left));
    velocity               = 0x3000;
}
else
{
    player->objWork.flow.x = (work->mtxCore.m[3][0] + FX32_FROM_WHOLE(rect2->rect.left)) - (player->objWork.position.x + FX32_FROM_WHOLE(rect1->rect.right));
    velocity               = -0x3000;
}
player->objWork.velocity.x = velocity;

work->hitsToStagger--;
if (work->hitsToStagger == 0)
{
    Boss4__Action_Daze(work, Boss4Stage__GetDazeTime(work->stage));
    PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_Z4_DESTROY);
}
else
{
    PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_Z4_DAMAGE);
}

Boss4__Flash(work);
BossFX__CreateHitB(BOSSFX3D_FLAG_NONE, player->objWork.position.x, -player->objWork.position.y, player->objWork.position.z);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r7, r0
	ldr r5, [r7, #0x1c]
	mov r6, r1
	ldrh r0, [r5, #0]
	ldr r4, [r6, #0x1c]
	cmp r0, #1
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r0, r5
	bl Player__Action_AttackRecoil
	ldr r0, [r4, #0x3fc]
	ldr r1, [r5, #0x48]
	rsb r0, r0, #0
	cmp r1, r0
	mov r0, #0x5000
	rsble r0, r0, #0
	str r0, [r5, #0x9c]
	ldr ip, [r4, #0x3f8]
	ldr r3, [r5, #0x44]
	mov r0, #0x3000
	cmp r3, ip
	ble _0216FDFC
	ldrsh r2, [r6, #6]
	ldrsh r1, [r7, #0]
	add r2, ip, r2, lsl #12
	add r1, r3, r1, lsl #12
	sub r1, r2, r1
	str r1, [r5, #0xb0]
	b _0216FE18
_0216FDFC:
	ldrsh r2, [r6, #0]
	ldrsh r1, [r7, #6]
	rsb r0, r0, #0
	add r2, ip, r2, lsl #12
	add r1, r3, r1, lsl #12
	sub r1, r2, r1
	str r1, [r5, #0xb0]
_0216FE18:
	str r0, [r5, #0x98]
	add r0, r4, #0x300
	ldrsh r1, [r0, #0xd2]
	sub r1, r1, #1
	strh r1, [r0, #0xd2]
	ldrsh r0, [r0, #0xd2]
	cmp r0, #0
	bne _0216FE6C
	ldr r0, [r4, #0x37c]
	bl Boss4Stage__GetDazeTime
	mov r1, r0
	mov r0, r4
	bl Boss4__Action_Daze
	mov r3, #0xb0
	sub r1, r3, #0xb1
	mov r0, #0
	stmia sp, {r0, r3}
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	b _0216FE88
_0216FE6C:
	mov r6, #0xaf
	sub r1, r6, #0xb0
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, r6}
	bl PlaySfxEx
_0216FE88:
	mov r0, r4
	bl Boss4__Flash
	ldr r0, [r5, #0x48]
	ldr r1, [r5, #0x44]
	ldr r3, [r5, #0x4c]
	rsb r2, r0, #0
	mov r0, #0
	bl BossFX__CreateHitB
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// the player hits the boss's body, which only pushes it away
NONMATCH_FUNC void Boss4__OnDefend_Body(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;
Boss4 *work    = (Boss4 *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

fx32 velocity = 0x3000;
if (player->objWork.position.x > work->mtxCore.m[3][0])
{
    player->objWork.flow.x = (work->gameWork.objWork.position.x + FX32_FROM_WHOLE(rect2->rect.right)) - (player->objWork.position.x + FX32_FROM_WHOLE(rect1->rect.left));
}
else
{
    player->objWork.flow.x = (work->gameWork.objWork.position.x + FX32_FROM_WHOLE(rect2->rect.left)) - (player->objWork.position.x + FX32_FROM_WHOLE(rect1->rect.right));
    velocity               = -0x3000;
}

if (player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING)
{
    Player__Action_AttackRecoil(player);
    player->objWork.velocity.x = velocity;
    player->objWork.velocity.y = 0x5000;
}
else
{
    player->objWork.groundVel = velocity << 1;
}

BossFX__CreateHitB(BOSSFX3D_FLAG_NONE, player->objWork.position.x, -player->objWork.position.y, player->objWork.position.z);
PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_Z4_DAMAGE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	ldr r4, [r0, #0x1c]
	ldr ip, [r1, #0x1c]
	ldrh r2, [r4, #0]
	cmp r2, #1
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r3, [r4, #0x44]
	ldr r2, [ip, #0x3f8]
	mov r5, #0x3000
	cmp r3, r2
	ble _0216FF04
	ldrsh r0, [r0, #0]
	ldrsh r1, [r1, #6]
	ldr r2, [ip, #0x44]
	add r0, r3, r0, lsl #12
	add r1, r2, r1, lsl #12
	sub r0, r1, r0
	str r0, [r4, #0xb0]
	b _0216FF24
_0216FF04:
	ldrsh r0, [r0, #6]
	ldrsh r1, [r1, #0]
	ldr r2, [ip, #0x44]
	add r0, r3, r0, lsl #12
	add r1, r2, r1, lsl #12
	sub r0, r1, r0
	str r0, [r4, #0xb0]
	rsb r5, r5, #0
_0216FF24:
	ldr r0, [r4, #0x1c]
	tst r0, #0x10
	moveq r0, r5, lsl #1
	streq r0, [r4, #0xc8]
	beq _0216FF4C
	mov r0, r4
	bl Player__Action_AttackRecoil
	str r5, [r4, #0x98]
	mov r0, #0x5000
	str r0, [r4, #0x9c]
_0216FF4C:
	ldr r0, [r4, #0x48]
	ldr r1, [r4, #0x44]
	rsb r2, r0, #0
	ldr r3, [r4, #0x4c]
	mov r0, #0
	bl BossFX__CreateHitB
	mov r4, #0xaf
	sub r1, r4, #0xb0
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, r4}
	bl PlaySfxEx
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the core inside the boss can't be hit
NONMATCH_FUNC void Boss4__DisableCoreBox(Boss4 *work)
{
#ifdef NON_MATCHING
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
#else
    // clang-format off
	ldr r1, [r0, #0x270]
	bic r1, r1, #4
	str r1, [r0, #0x270]
	bx lr
// clang-format on
#endif
}

// the core inside the boss can be hit
NONMATCH_FUNC void Boss4__EnableCoreBox(Boss4 *work)
{
#ifdef NON_MATCHING
work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
#else
    // clang-format off
	ldr r1, [r0, #0x270]
	orr r1, r1, #4
	str r1, [r0, #0x270]
	bx lr
// clang-format on
#endif
}

// the sword and the feet no longer hurt
NONMATCH_FUNC void Boss4__DisableWeaponBox(Boss4 *work)
{
#ifdef NON_MATCHING
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
#else
    // clang-format off
	ldr r1, [r0, #0x230]
	bic r1, r1, #4
	str r1, [r0, #0x230]
	bx lr
// clang-format on
#endif
}

// the box of the sword's swing
NONMATCH_FUNC void Boss4__SetSlashBox(Boss4 *work)
{
#ifdef NON_MATCHING
Boss4__SetAttackBox(&work->gameWork.colliders[0], 0, -116, -8, 128, -56, 8);
#else
    // clang-format off
	stmdb sp!, {lr}
	sub sp, sp, #0xc
	ldr r2, [r0, #0x230]
	mov r1, #0
	orr r2, r2, #4
	str r2, [r0, #0x230]
	mov r2, #0x80
	str r2, [sp]
	sub r2, r2, #0xb8
	str r2, [sp, #4]
	mov ip, #8
	add r0, r0, #0x218
	sub r2, r1, #0x74
	sub r3, r1, #8
	str ip, [sp, #8]
	bl ObjRect__SetBox3D
	add sp, sp, #0xc
	ldmia sp!, {pc}
// clang-format on
#endif
}

// the box of the kick
NONMATCH_FUNC void Boss4__SetKickBox(Boss4 *work)
{
#ifdef NON_MATCHING
Boss4__SetAttackBox(&work->gameWork.colliders[0], 32, -48, -8, 128, 0, 8);
#else
    // clang-format off
	stmdb sp!, {lr}
	sub sp, sp, #0xc
	ldr r2, [r0, #0x230]
	mov r1, #0x20
	orr r2, r2, #4
	str r2, [r0, #0x230]
	mov r2, #0x80
	str r2, [sp]
	mov r2, #0
	str r2, [sp, #4]
	mov ip, #8
	add r0, r0, #0x218
	sub r2, r1, #0x50
	sub r3, r1, #0x28
	str ip, [sp, #8]
	bl ObjRect__SetBox3D
	add sp, sp, #0xc
	ldmia sp!, {pc}
// clang-format on
#endif
}

// the box of the third blow
NONMATCH_FUNC void Boss4__SetFinisherBox(Boss4 *work)
{
#ifdef NON_MATCHING
Boss4__SetAttackBox(&work->gameWork.colliders[0], 48, -140, -8, 128, 24, 8);
#else
    // clang-format off
	stmdb sp!, {lr}
	sub sp, sp, #0xc
	ldr r2, [r0, #0x230]
	mov r1, #0x30
	orr r2, r2, #4
	str r2, [r0, #0x230]
	mov r2, #0x80
	str r2, [sp]
	mov r2, #0x18
	str r2, [sp, #4]
	mov ip, #8
	add r0, r0, #0x218
	sub r2, r1, #0xbc
	sub r3, r1, #0x38
	str ip, [sp, #8]
	bl ObjRect__SetBox3D
	add sp, sp, #0xc
	ldmia sp!, {pc}
// clang-format on
#endif
}

// the box while it is in pieces
NONMATCH_FUNC void Boss4__SetPiecesBox(Boss4 *work)
{
#ifdef NON_MATCHING
Boss4__SetAttackBox(&work->gameWork.colliders[0], -25, -105, -8, 25, -55, 8);
#else
    // clang-format off
	stmdb sp!, {lr}
	sub sp, sp, #0xc
	ldr r1, [r0, #0x230]
	mov ip, #8
	orr r1, r1, #4
	str r1, [r0, #0x230]
	mov r1, #0x19
	str r1, [sp]
	sub r1, r1, #0x50
	str r1, [sp, #4]
	add r0, r0, #0x218
	sub r1, ip, #0x21
	sub r2, ip, #0x71
	sub r3, ip, #0x10
	str ip, [sp, #8]
	bl ObjRect__SetBox3D
	add sp, sp, #0xc
	ldmia sp!, {pc}
// clang-format on
#endif
}

// the box of the landing from the big jump
NONMATCH_FUNC void Boss4__SetLandingBox(Boss4 *work)
{
#ifdef NON_MATCHING
Boss4__SetAttackBox(&work->gameWork.colliders[0], -20, -50, -8, 20, -10, 8);
#else
    // clang-format off
	stmdb sp!, {lr}
	sub sp, sp, #0xc
	ldr r1, [r0, #0x230]
	mov ip, #8
	orr r1, r1, #4
	str r1, [r0, #0x230]
	mov r1, #0x14
	str r1, [sp]
	sub r1, r1, #0x1e
	str r1, [sp, #4]
	add r0, r0, #0x218
	sub r1, ip, #0x1c
	sub r2, ip, #0x3a
	sub r3, ip, #0x10
	str ip, [sp, #8]
	bl ObjRect__SetBox3D
	add sp, sp, #0xc
	ldmia sp!, {pc}
// clang-format on
#endif
}

// the body no longer pushes
NONMATCH_FUNC void Boss4__DisableBodyBox(Boss4 *work)
{
#ifdef NON_MATCHING
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
#else
    // clang-format off
	ldr r1, [r0, #0x2b0]
	bic r1, r1, #4
	str r1, [r0, #0x2b0]
	bx lr
// clang-format on
#endif
}

// the body's box as the whole pirate
NONMATCH_FUNC void Boss4__SetBodyBox(Boss4 *work)
{
#ifdef NON_MATCHING
Boss4__SetAttackBox(&work->gameWork.colliders[2], -20, -50, -8, 20, -10, 8);
#else
    // clang-format off
	stmdb sp!, {lr}
	sub sp, sp, #0xc
	ldr r1, [r0, #0x2b0]
	mov ip, #8
	orr r1, r1, #4
	str r1, [r0, #0x2b0]
	mov r1, #0x14
	str r1, [sp]
	sub r1, r1, #0x1e
	str r1, [sp, #4]
	add r0, r0, #0x298
	sub r1, ip, #0x1c
	sub r2, ip, #0x3a
	sub r3, ip, #0x10
	str ip, [sp, #8]
	bl ObjRect__SetBox3D
	add sp, sp, #0xc
	ldmia sp!, {pc}
// clang-format on
#endif
}

// the body's box for the shell left when the core is out
NONMATCH_FUNC void Boss4__SetPirateBox(Boss4 *work)
{
#ifdef NON_MATCHING
Boss4__SetAttackBox(&work->gameWork.colliders[2], -25, -105, -8, 25, -55, 8);
#else
    // clang-format off
	stmdb sp!, {lr}
	sub sp, sp, #0xc
	ldr r1, [r0, #0x2b0]
	mov ip, #8
	orr r1, r1, #4
	str r1, [r0, #0x2b0]
	mov r1, #0x19
	str r1, [sp]
	sub r1, r1, #0x50
	str r1, [sp, #4]
	add r0, r0, #0x298
	sub r1, ip, #0x21
	sub r2, ip, #0x71
	sub r3, ip, #0x10
	str ip, [sp, #8]
	bl ObjRect__SetBox3D
	add sp, sp, #0xc
	ldmia sp!, {pc}
// clang-format on
#endif
}

// the boss faces left
NONMATCH_FUNC u32 Boss4__IsFacingLeft(Boss4 *work)
{
#ifdef NON_MATCHING
return work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X;
#else
    // clang-format off
	ldr r0, [r0, #0x20]
	and r0, r0, #1
	bx lr
// clang-format on
#endif
}

// changes the pirate's animation
NONMATCH_FUNC void Boss4__SetAnimation(Boss4 *work, u32 animID, BOOL loop)
{
#ifdef NON_MATCHING
work->animID = animID;

if (loop)
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
else
    work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;

BossHelpers__SetAnimation(&work->aniBody.ani, B3D_ANIM_JOINT_ANIM, work->aniBody.resources[B3D_ANIM_MAT_ANIM], animID, NULL, FALSE);
work->aniBody.ani.speedMultiplier = FLOAT_TO_FX32(1.0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r3, r1
	mov r4, r0
	str r3, [r4, #0x784]
	ldr r0, [r4, #0x20]
	cmp r2, #0
	orrne r0, r0, #4
	biceq r0, r0, #4
	str r0, [r4, #0x20]
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0x208
	ldr r2, [r4, #0x750]
	add r0, r0, #0x400
	bl BossHelpers__SetAnimation
	mov r0, #0x1000
	str r0, [r4, #0x720]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// changes how fast it plays
NONMATCH_FUNC void Boss4__SetAnimationSpeed(Boss4 *work, fx32 speed)
{
#ifdef NON_MATCHING
work->aniBody.ani.speedMultiplier = speed;
#else
    // clang-format off
	str r1, [r0, #0x720]
	bx lr
// clang-format on
#endif
}

// the frame the body's animation is at
NONMATCH_FUNC fx32 Boss4__GetAnimationFrame(Boss4 *work)
{
#ifdef NON_MATCHING
return work->aniBody.ani.currentAnimObj[B3D_ANIM_JOINT_ANIM]->frame;
#else
    // clang-format off
	ldr r0, [r0, #0x6ec]
	ldr r0, [r0, #0]
	bx lr
// clang-format on
#endif
}

// the animation reached its end
NONMATCH_FUNC u32 Boss4__IsAnimationFinished(Boss4 *work)
{
#ifdef NON_MATCHING
return work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DID_FINISH;
#else
    // clang-format off
	ldr r0, [r0, #0x20]
	and r0, r0, #8
	bx lr
// clang-format on
#endif
}

// blends from the last animation into the new one
NONMATCH_FUNC void Boss4__EnableAnimationBlending(Boss4 *work, u16 ratio)
{
#ifdef NON_MATCHING
work->aniBody.ani.animFlags[B3D_ANIM_JOINT_ANIM] |= ANIMATORMDL_FLAG_BLEND_ANIMATIONS;
work->aniBody.ani.ratio[B3D_ANIM_JOINT_ANIM] = ratio;
#else
    // clang-format off
	add r0, r0, #0x700
	ldrh r2, [r0, #0x14]
	orr r2, r2, #4
	strh r2, [r0, #0x14]
	strh r1, [r0, #0x3a]
	bx lr
// clang-format on
#endif
}

// the blend between animations is over
NONMATCH_FUNC BOOL Boss4__IsBlendingFinished(Boss4 *work)
{
#ifdef NON_MATCHING
if ((work->aniBody.ani.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_BLEND_ANIMATIONS) == 0)
    return TRUE;

return (work->aniBody.ani.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_BLENDING_PAUSED) != 0;
#else
    // clang-format off
	add r0, r0, #0x700
	ldrh r0, [r0, #0x14]
	tst r0, #4
	moveq r0, #1
	bxeq lr
	tst r0, #0x4000
	movne r0, #1
	moveq r0, #0
	bx lr
// clang-format on
#endif
}

// turns an effect the way the boss faces
NONMATCH_FUNC void Boss4__ConfigureEffectRotation(Boss4 *work, FXMatrix33 *mtx)
{
#ifdef NON_MATCHING
if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X)
    MTX_RotY33(mtx, FX_SinIdx((u16)FLOAT_DEG_TO_IDX(270.0)), FX_CosIdx((u16)FLOAT_DEG_TO_IDX(270.0)));
else
    MTX_RotY33(mtx, FX_SinIdx((u16)FLOAT_DEG_TO_IDX(90.0)), FX_CosIdx((u16)FLOAT_DEG_TO_IDX(90.0)));
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r0, [r0, #0x20]
	tst r0, #1
	beq _021702A4
	ldr r2, =FX_SinCosTable_+0x00003000
	mov r0, r1
	ldrsh r1, [r2, #0]
	ldrsh r2, [r2, #2]
	bl MTX_RotY33_
	ldmia sp!, {r3, pc}
_021702A4:
	ldr r2, =FX_SinCosTable_+0x00001000
	mov r0, r1
	ldrsh r1, [r2, #0]
	ldrsh r2, [r2, #2]
	bl MTX_RotY33_
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// the trail of the sword
NONMATCH_FUNC void Boss4__CreateSlashEffect(Boss4 *work, fx32 speed)
{
#ifdef NON_MATCHING
BossFX3D *fx = BossFX__CreatePirateSwdui(BOSSFX3D_FLAG_NONE, work->gameWork.objWork.position.x, -work->gameWork.objWork.position.y, work->gameWork.objWork.position.z);
Boss4__ConfigureEffectRotation(work, &fx->aniModel.ani.work.rotation);
fx->aniModel.ani.speedMultiplier = speed;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r0, [r6, #0x48]
	mov r5, r1
	ldr r1, [r6, #0x44]
	ldr r3, [r6, #0x4c]
	rsb r2, r0, #0
	mov r0, #0
	bl BossFX__CreatePirateSwdui
	mov r4, r0
	mov r0, r6
	add r1, r4, #0x18c
	bl Boss4__ConfigureEffectRotation
	str r5, [r4, #0x280]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// the trail of the third blow
NONMATCH_FUNC void Boss4__CreateFinisherEffect(Boss4 *work, fx32 speed)
{
#ifdef NON_MATCHING
BossFX3D *fx = BossFX__CreatePirateSwdji(BOSSFX3D_FLAG_NONE, work->gameWork.objWork.position.x, -work->gameWork.objWork.position.y, work->gameWork.objWork.position.z);
Boss4__ConfigureEffectRotation(work, &fx->aniModel.ani.work.rotation);
fx->aniModel.ani.speedMultiplier = speed;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r0, [r6, #0x48]
	mov r5, r1
	ldr r1, [r6, #0x44]
	ldr r3, [r6, #0x4c]
	rsb r2, r0, #0
	mov r0, #0
	bl BossFX__CreatePirateSwdji
	mov r4, r0
	mov r0, r6
	add r1, r4, #0x18c
	bl Boss4__ConfigureEffectRotation
	str r5, [r4, #0x280]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// the trail of the kick
NONMATCH_FUNC void Boss4__CreateKickEffect(Boss4 *work)
{
#ifdef NON_MATCHING
BossFX3D *fx = BossFX__CreatePirateKick(BOSSFX3D_FLAG_NONE, work->gameWork.objWork.position.x, -work->gameWork.objWork.position.y, work->gameWork.objWork.position.z);
Boss4__ConfigureEffectRotation(work, &fx->aniModel.ani.work.rotation);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x48]
	ldr r1, [r4, #0x44]
	ldr r3, [r4, #0x4c]
	rsb r2, r0, #0
	mov r0, #0
	bl BossFX__CreatePirateKick
	mov r1, r0
	mov r0, r4
	add r1, r1, #0x18c
	bl Boss4__ConfigureEffectRotation
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the flash of the shot that raises a column of fire
NONMATCH_FUNC void Boss4__CreateShotEffect(Boss4 *work)
{
#ifdef NON_MATCHING
BossFX3D *fx = BossFX__CreatePirateShot(BOSSFX3D_FLAG_NONE, work->gameWork.objWork.position.x, -work->gameWork.objWork.position.y, work->gameWork.objWork.position.z);
Boss4__ConfigureEffectRotation(work, &fx->aniModel.ani.work.rotation);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x48]
	ldr r1, [r4, #0x44]
	ldr r3, [r4, #0x4c]
	rsb r2, r0, #0
	mov r0, #0
	bl BossFX__CreatePirateShot
	mov r1, r0
	mov r0, r4
	add r1, r1, #0x18c
	bl Boss4__ConfigureEffectRotation
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// looks at the player before deciding what to press
NONMATCH_FUNC void Boss4__AI_Observe(Boss4 *work)
{
#ifdef NON_MATCHING
work->ai.bossArea   = Boss4Stage__GetArenaQuarter(&work->gameWork.objWork);
work->ai.playerArea = Boss4Stage__GetArenaQuarter(&gPlayer->objWork);

s32 distance            = work->gameWork.objWork.position.x - gPlayer->objWork.position.x;
work->ai.playerDistance = distance;
if (distance < 0)
    work->ai.playerDistance = -distance;

switch (work->action)
{
    case BOSS4_ACTION_IDLE:
    case BOSS4_ACTION_TURN:
    case BOSS4_ACTION_WALK:
    case BOSS4_ACTION_AIR:
        if (work->ai.nearTimer > 0 && work->ai.playerDistance < BOSS4_NEAR_DISTANCE)
            work->ai.nearTimer--;

        if (work->ai.farTimer > 0 && work->ai.playerDistance >= BOSS4_NEAR_DISTANCE)
            work->ai.farTimer--;
        break;
}

BOOL isHurt = FALSE;
switch ((s16)gPlayer->actionState)
{
    case PLAYER_ACTION_HURT_KNOCKBACK:
    case PLAYER_ACTION_HURT_TUMBLE:
    case PLAYER_ACTION_DEATH_01:
    case PLAYER_ACTION_DEATH_02:
        isHurt = TRUE;
        break;
}

if (isHurt)
{
    if (!work->ai.playerWasHurt)
        work->ai.playerJustHurt = TRUE;
}
work->ai.playerWasHurt = isHurt;

if (work->aiState == BOSS4_AI_TAUNT)
    work->ai.playerJustHurt = FALSE;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	add r5, r4, #0x394
	bl Boss4Stage__GetArenaQuarter
	ldr r1, =gPlayer
	str r0, [r4, #0x794]
	ldr r0, [r1, #0]
	bl Boss4Stage__GetArenaQuarter
	str r0, [r5, #0x404]
	ldr r0, =gPlayer
	ldr r1, [r4, #0x44]
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x44]
	subs r0, r1, r0
	str r0, [r5, #0x410]
	rsbmi r0, r0, #0
	str r0, [r5, #0x410]
	ldr r0, [r4, #0x7e8]
	cmp r0, #4
	addls pc, pc, r0, lsl #2
	b _02170444
_021703F8:
	b _02170444
	b _0217040C
	b _0217040C
	b _0217040C
	b _0217040C
_0217040C:
	ldr r1, [r5, #0x41c]
	cmp r1, #0
	ble _02170428
	ldr r0, [r5, #0x410]
	cmp r0, #0xa0000
	sublt r0, r1, #1
	strlt r0, [r5, #0x41c]
_02170428:
	ldr r1, [r5, #0x420]
	cmp r1, #0
	ble _02170444
	ldr r0, [r5, #0x410]
	cmp r0, #0xa0000
	subge r0, r1, #1
	strge r0, [r5, #0x420]
_02170444:
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	add r0, r0, #0x500
	ldrsh r0, [r0, #0xd4]
	sub r0, r0, #0xe
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	b _02170474
_02170464:
	b _0217047C
	b _0217047C
	b _0217047C
	b _0217047C
_02170474:
	mov r0, #0
	b _02170490
_0217047C:
	ldr r0, [r5, #0x40c]
	cmp r0, #0
	moveq r0, #1
	streq r0, [r5, #0x408]
	mov r0, #1
_02170490:
	str r0, [r5, #0x40c]
	ldr r0, [r4, #0x7d4]
	cmp r0, #0xb
	moveq r0, #0
	streq r0, [r5, #0x408]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the player is in the boss's quarter of the arena, or one of them is in none
NONMATCH_FUNC BOOL Boss4__AI_IsPlayerInQuarter(Boss4 *work)
{
#ifdef NON_MATCHING
return work->ai.bossArea == 0 || work->ai.playerArea == 0 || work->ai.bossArea == work->ai.playerArea;
#else
    // clang-format off
	ldr r1, [r0, #0x794]
	add r0, r0, #0x394
	cmp r1, #0
	ldrne r0, [r0, #0x404]
	cmpne r0, #0
	moveq r0, #1
	bxeq lr
	cmp r1, r0
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}

// how close it walks up to the player
NONMATCH_FUNC fx32 Boss4__AI_GetApproachDistance(Boss4 *work)
{
#ifdef NON_MATCHING
UNUSED(work);

return 0x3C000 + FX32_FROM_WHOLE(mtMathRandRepeat(4) * 20);
#else
    // clang-format off
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #3
	add r0, r0, r0, lsl #2
	mov r0, r0, lsl #0xe
	str r1, [r2]
	add r0, r0, #0x3c000
	bx lr
// clang-format on
#endif
}

// how long it idles
NONMATCH_FUNC s32 Boss4__AI_GetIdleTime(Boss4 *work)
{
#ifdef NON_MATCHING
UNUSED(work);

return 30 + 15 * mtMathRandRepeat(4);
#else
    // clang-format off
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #3
	rsb r0, r0, r0, lsl #4
	str r1, [r2]
	add r0, r0, #0x1e
	bx lr
// clang-format on
#endif
}

// frames until the next attack on a near player: now and then, none
NONMATCH_FUNC s32 Boss4__AI_GetNearAttackTime(Boss4 *work)
{
#ifdef NON_MATCHING
const u16 *timing = &((const u16 *)sBoss4NearAttackTimes)[(gameState.difficulty * BOSS4_PHASE_COUNT + Boss4Stage__GetBossPhase(work->stage)) * 4];

if ((mtMathRand() & 0xFF) < timing[3])
    return 1;

return timing[0] + timing[2] * (timing[1] & mtMathRand());
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r0, [r0, #0x37c]
	bl Boss4Stage__GetBossPhase
	ldr ip, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r4, [ip]
	ldr r2, =0x3C6EF35F
	ldr r3, =gameState
	mla lr, r4, r1, r2
	ldr r5, [r3, #0x18]
	ldr r4, =sBoss4NearAttackTimes
	mov r3, lr, lsr #0x10
	add r4, r4, r5, lsl #5
	add r0, r4, r0, lsl #3
	mov r3, r3, lsl #0x10
	mov r4, r3, lsr #0x10
	ldrh r3, [r0, #6]
	and r4, r4, #0xff
	str lr, [ip]
	cmp r4, r3
	movlt r0, #1
	ldmltia sp!, {r3, r4, r5, pc}
	mla r4, lr, r1, r2
	mov r1, r4, lsr #0x10
	ldrh r2, [r0, #2]
	mov r1, r1, lsl #0x10
	ldrh lr, [r0]
	ldrh r3, [r0, #4]
	and r0, r2, r1, lsr #16
	str r4, [ip]
	mla r0, r3, r0, lr
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// frames until the next attack on a far player
NONMATCH_FUNC s32 Boss4__AI_GetFarAttackTime(Boss4 *work)
{
#ifdef NON_MATCHING
u16 phase         = Boss4Stage__GetBossPhase(work->stage);
const u16 *timing = &((const u16 *)sBoss4FarAttackTimes)[gameState.difficulty * BOSS4_PHASE_COUNT * 3 + phase * 3];

return timing[0] + timing[2] * (timing[1] & mtMathRand());
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r0, [r0, #0x37c]
	bl Boss4Stage__GetBossPhase
	ldr r1, =gameState
	ldr r3, =_mt_math_rand
	mov r2, #6
	ldr r4, [r1, #0x18]
	ldr ip, =sBoss4FarAttackTimes
	mov r1, #0x18
	mla r5, r4, r1, ip
	mul r4, r0, r2
	add r6, r5, r4
	ldr ip, [r3]
	ldr r0, =0x00196225
	ldr r1, =0x3C6EF35F
	ldrh r2, [r6, #2]
	mla lr, ip, r0, r1
	mov r0, lr, lsr #0x10
	mov r0, r0, lsl #0x10
	ldrh ip, [r5, r4]
	ldrh r1, [r6, #4]
	and r0, r2, r0, lsr #16
	str lr, [r3]
	mla r0, r1, r0, ip
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// the player is in another quarter than the boss
NONMATCH_FUNC BOOL Boss4__AI_IsPlayerElsewhere(Boss4 *work)
{
#ifdef NON_MATCHING
return !Boss4__AI_IsPlayerInQuarter(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss4__AI_IsPlayerInQuarter
	cmp r0, #0
	moveq r0, #1
	movne r0, #0
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// the player is farther than the boss walks up to
NONMATCH_FUNC BOOL Boss4__AI_IsPlayerFar(Boss4 *work)
{
#ifdef NON_MATCHING
return work->ai.approachDistance <= work->ai.playerDistance;
#else
    // clang-format off
	add r0, r0, #0x394
	ldr r1, [r0, #0x418]
	ldr r0, [r0, #0x410]
	cmp r1, r0
	movle r0, #1
	movgt r0, #0
	bx lr
// clang-format on
#endif
}

// picks the attack against a near player
NONMATCH_FUNC s32 Boss4__AI_PickNearAttack(Boss4 *work)
{
#ifdef NON_MATCHING
if (Boss4Stage__GetBossPhase(work->stage) == 2 && !work->sankDone)
{
    work->sankDone = TRUE;
    return BOSS4_AI_LEAP;
}

s32 attack;
do
{
    if (gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
    {
        attack = ((const u32(*)[8])sBoss4NearAttacks)[BOSS4_PHASE_4][mtMathRandRepeat(8)];
    }
    else
    {
        s32 roll = mtMathRand();
        attack   = ((const u32(*)[8])sBoss4NearAttacks)[Boss4Stage__GetBossPhase(work->stage)][roll & 7];
    }
} while (attack == BOSS4_AI_LEAP && work->lastAttack == BOSS4_AI_LEAP);

return attack;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	mov r7, r0
	ldr r0, [r7, #0x37c]
	bl Boss4Stage__GetBossPhase
	cmp r0, #2
	ldreq r0, [r7, #0x7e0]
	cmpeq r0, #0
	bne _021706CC
	mov r0, #1
	str r0, [r7, #0x7e0]
	mov r0, #8
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
_021706CC:
	ldr r6, =sBoss4NearAttacks
	ldr r5, =gameState
	ldr r4, =_mt_math_rand
	ldr r8, =0x00196225
	ldr r9, =0x3C6EF35F
_021706E0:
	ldr r0, [r5, #0x14]
	cmp r0, #3
	ldreq r0, [r5, #0x70]
	cmpeq r0, #0xf
	ldr r0, [r4, #0]
	bne _0217071C
	mla r1, r0, r8, r9
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x1d
	add r0, r6, r0, lsr #27
	str r1, [r4]
	ldr r0, [r0, #0x60]
	b _02170744
_0217071C:
	mla r1, r0, r8, r9
	str r1, [r4]
	mov r0, r1, lsr #0x10
	mov r1, r0, lsl #0x10
	ldr r0, [r7, #0x37c]
	mov r10, r1, lsr #0x10
	bl Boss4Stage__GetBossPhase
	and r1, r10, #7
	add r0, r6, r0, lsl #5
	ldr r0, [r0, r1, lsl #2]
_02170744:
	cmp r0, #8
	ldreq r1, [r7, #0x7d8]
	cmpeq r1, #8
	beq _021706E0
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// picks the attack against a far player
NONMATCH_FUNC s32 Boss4__AI_PickFarAttack(Boss4 *work)
{
#ifdef NON_MATCHING
if (Boss4Stage__GetBossPhase(work->stage) == 2 && !work->sankDone)
{
    work->sankDone = TRUE;
    return BOSS4_AI_LEAP;
}

s32 attack;
do
{
    if (gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
    {
        attack = ((const u32(*)[8])sBoss4FarAttacks)[BOSS4_PHASE_4][mtMathRandRepeat(8)];
    }
    else
    {
        s32 roll = mtMathRand();
        attack   = ((const u32(*)[8])sBoss4FarAttacks)[Boss4Stage__GetBossPhase(work->stage)][roll & 7];
    }
} while (attack == BOSS4_AI_LEAP && work->lastAttack == BOSS4_AI_LEAP);

return attack;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	mov r7, r0
	ldr r0, [r7, #0x37c]
	bl Boss4Stage__GetBossPhase
	cmp r0, #2
	ldreq r0, [r7, #0x7e0]
	cmpeq r0, #0
	bne _0217079C
	mov r0, #1
	str r0, [r7, #0x7e0]
	mov r0, #8
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
_0217079C:
	ldr r6, =sBoss4FarAttacks
	ldr r5, =gameState
	ldr r4, =_mt_math_rand
	ldr r8, =0x00196225
	ldr r9, =0x3C6EF35F
_021707B0:
	ldr r0, [r5, #0x14]
	cmp r0, #3
	ldreq r0, [r5, #0x70]
	cmpeq r0, #0xf
	ldr r0, [r4, #0]
	bne _021707EC
	mla r1, r0, r8, r9
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x1d
	add r0, r6, r0, lsr #27
	str r1, [r4]
	ldr r0, [r0, #0x60]
	b _02170814
_021707EC:
	mla r1, r0, r8, r9
	str r1, [r4]
	mov r0, r1, lsr #0x10
	mov r1, r0, lsl #0x10
	ldr r0, [r7, #0x37c]
	mov r10, r1, lsr #0x10
	bl Boss4Stage__GetBossPhase
	and r1, r10, #7
	add r0, r6, r0, lsl #5
	ldr r0, [r0, r1, lsl #2]
_02170814:
	cmp r0, #8
	ldreq r1, [r7, #0x7d8]
	cmpeq r1, #8
	beq _021707B0
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// how long it waits before going after a player in another quarter
NONMATCH_FUNC u16 Boss4__AI_GetCrossTime(Boss4 *work)
{
#ifdef NON_MATCHING
UNUSED(work);

return 60 + 30 * mtMathRandRepeat(4);
#else
    // clang-format off
	ldr r3, =_mt_math_rand
	ldr r0, =0x00196225
	ldr ip, [r3]
	ldr r1, =0x3C6EF35F
	mov r2, #0x1e
	mla r1, ip, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #3
	smulbb r0, r0, r2
	add r0, r0, #0x3c
	mov r0, r0, lsl #0x10
	str r1, [r3]
	mov r0, r0, lsr #0x10
	bx lr
// clang-format on
#endif
}

// how long it takes to turn round to a player behind it
NONMATCH_FUNC u16 Boss4__AI_GetTurnTime(Boss4 *work)
{
#ifdef NON_MATCHING
UNUSED(work);

return 45 + 15 * mtMathRandRepeat(4);
#else
    // clang-format off
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #3
	rsb r0, r0, r0, lsl #4
	add r0, r0, #0x2d
	mov r0, r0, lsl #0x10
	str r1, [r2]
	mov r0, r0, lsr #0x10
	bx lr
// clang-format on
#endif
}

// AI state 0: waits for the fight to begin
NONMATCH_FUNC void Boss4__AI_Start(Boss4 *work)
{
#ifdef NON_MATCHING
work->aiState    = BOSS4_AI_START;
work->inputState = Boss4__AIState_Start;
#else
    // clang-format off
	mov r2, #0
	ldr r1, =Boss4__AIState_Start
	str r2, [r0, #0x7d4]
	str r1, [r0, #0x7d0]
	bx lr
// clang-format on
#endif
}

// AI state 1: deciding
NONMATCH_FUNC void Boss4__AI_Decide(Boss4 *work)
{
#ifdef NON_MATCHING
work->aiState    = BOSS4_AI_DECIDE;
work->inputState = Boss4__AIState_Decide;
MI_CpuClear16(&work->ai.data, sizeof(s32));

work->ai.approachDistance = Boss4__AI_GetApproachDistance(work);
work->ai.idleTimer        = Boss4__AI_GetIdleTime(work);

if (work->ai.nearTimer < 0)
    work->ai.nearTimer = Boss4__AI_GetNearAttackTime(work);

if (work->ai.farTimer < 0)
    work->ai.farTimer = Boss4__AI_GetFarAttackTime(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	add r0, r5, #0x394
	add r4, r0, #0x400
	mov r0, #1
	ldr r3, =Boss4__AIState_Decide
	str r0, [r5, #0x7d4]
	add r1, r4, #0x24
	mov r0, #0
	mov r2, #4
	str r3, [r5, #0x7d0]
	bl MIi_CpuClear16
	mov r0, r5
	bl Boss4__AI_GetApproachDistance
	str r0, [r4, #0x18]
	mov r0, r5
	bl Boss4__AI_GetIdleTime
	str r0, [r4, #0x14]
	ldr r0, [r4, #0x1c]
	cmp r0, #0
	bge _02170948
	mov r0, r5
	bl Boss4__AI_GetNearAttackTime
	str r0, [r4, #0x1c]
_02170948:
	ldr r0, [r4, #0x20]
	cmp r0, #0
	ldmgeia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl Boss4__AI_GetFarAttackTime
	str r0, [r4, #0x20]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// AI state 2: walking to a place
NONMATCH_FUNC void Boss4__AI_Turn(Boss4 *work, fx32 x)
{
#ifdef NON_MATCHING
work->aiState    = BOSS4_AI_TURN;
work->inputState = Boss4__AIState_Turn;
MI_CpuClear16(&work->ai.data, sizeof(s32));
work->ai.data.value = x;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	mov r2, #2
	add r0, r5, #0x3b8
	mov r4, r1
	ldr r3, =Boss4__AIState_Turn
	str r2, [r5, #0x7d4]
	add r1, r0, #0x400
	mov r0, #0
	mov r2, #4
	str r3, [r5, #0x7d0]
	bl MIi_CpuClear16
	str r4, [r5, #0x7b8]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// AI state 3: going to another quarter of the arena
NONMATCH_FUNC void Boss4__AI_ChangeDeck(Boss4 *work, s32 area)
{
#ifdef NON_MATCHING
if (area == 0 || work->ai.bossArea == area)
    return;

work->aiState    = BOSS4_AI_CHANGEDECK;
work->inputState = Boss4__AIState_ChangeDeck;
MI_CpuClear16(&work->ai.data, sizeof(s32));
work->ai.data.value = area;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	movs r5, r1
	ldrne r1, [r0, #0x794]
	add r4, r0, #0x3b8
	cmpne r1, r5
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r2, #3
	ldr r1, =Boss4__AIState_ChangeDeck
	str r2, [r0, #0x7d4]
	str r1, [r0, #0x7d0]
	add r1, r4, #0x400
	mov r0, #0
	mov r2, #4
	bl MIi_CpuClear16
	str r5, [r4, #0x400]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// AI: walk up to the player
NONMATCH_FUNC void Boss4__AI_Approach(Boss4 *work)
{
#ifdef NON_MATCHING
work->aiState    = BOSS4_AI_APPROACH;
work->inputState = Boss4__AIState_Approach;
MI_CpuClear16(&work->ai.data, sizeof(s32));
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov ip, r0
	add r0, ip, #0x3b8
	mov r2, #4
	ldr r3, =Boss4__AIState_Approach
	str r2, [ip, #0x7d4]
	add r1, r0, #0x400
	mov r0, #0
	str r3, [ip, #0x7d0]
	bl MIi_CpuClear16
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// AI state 5: an attack on a near player
NONMATCH_FUNC void Boss4__AI_SlashCombo(Boss4 *work, u16 count)
{
#ifdef NON_MATCHING
work->aiState    = BOSS4_AI_SLASHCOMBO;
work->lastAttack = BOSS4_AI_SLASHCOMBO;
work->inputState = Boss4__AIState_SlashCombo;
MI_CpuClear16(&work->ai.data, 2 * sizeof(s32));
((Boss4AIAttack *)&work->ai.data)->count = count;
work->ai.nearTimer           = -1;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov ip, #5
	str ip, [r0, #0x7d4]
	add r2, r0, #0x394
	ldr r3, =Boss4__AIState_SlashCombo
	str ip, [r0, #0x7d8]
	str r3, [r0, #0x7d0]
	add r4, r2, #0x400
	mov r5, r1
	add r1, r4, #0x24
	mov r0, #0
	mov r2, #8
	bl MIi_CpuClear16
	strh r5, [r4, #0x28]
	mvn r0, #0
	str r0, [r4, #0x1c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// AI state 6: an attack on a far player
NONMATCH_FUNC void Boss4__AI_FireBalls(Boss4 *work, u16 count)
{
#ifdef NON_MATCHING
work->aiState    = BOSS4_AI_FIREBALLS;
work->lastAttack = BOSS4_AI_FIREBALLS;
work->inputState = Boss4__AIState_FireBalls;
MI_CpuClear16(&work->ai.data, 2 * sizeof(s32));
((Boss4AIAttack *)&work->ai.data)->count = count;
work->ai.farTimer            = -1;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov ip, #6
	str ip, [r0, #0x7d4]
	add r2, r0, #0x394
	ldr r3, =Boss4__AIState_FireBalls
	str ip, [r0, #0x7d8]
	str r3, [r0, #0x7d0]
	add r4, r2, #0x400
	mov r5, r1
	add r1, r4, #0x24
	mov r0, #0
	mov r2, #8
	bl MIi_CpuClear16
	strh r5, [r4, #0x28]
	mvn r0, #0
	str r0, [r4, #0x20]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// AI: raise a column of fire
NONMATCH_FUNC void Boss4__AI_FireColumn(Boss4 *work)
{
#ifdef NON_MATCHING
work->aiState    = BOSS4_AI_FIRECOLUMN;
work->lastAttack = BOSS4_AI_FIRECOLUMN;
work->inputState = Boss4__AIState_FireColumn;
MI_CpuClear16(&work->ai.data, sizeof(s32));
work->ai.nearTimer = -1;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r2, #7
	str r2, [r0, #0x7d4]
	add r1, r0, #0x394
	add r4, r1, #0x400
	ldr r1, =Boss4__AIState_FireColumn
	str r2, [r0, #0x7d8]
	str r1, [r0, #0x7d0]
	add r1, r4, #0x24
	mov r0, #0
	mov r2, #4
	bl MIi_CpuClear16
	mvn r0, #0
	str r0, [r4, #0x1c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// AI: the big jump, towards the direction given
NONMATCH_FUNC void Boss4__AI_Leap(Boss4 *work, s32 param)
{
#ifdef NON_MATCHING
work->aiState    = BOSS4_AI_LEAP;
work->lastAttack = BOSS4_AI_LEAP;
work->inputState = Boss4__AIState_Leap;
MI_CpuClear16(&work->ai.data, 2 * sizeof(s32));
work->ai.data.param = param;
work->ai.farTimer   = -1;
work->ai.nearTimer  = -1;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r2, #8
	str r2, [r0, #0x7d4]
	add r3, r0, #0x394
	ldr ip, =Boss4__AIState_Leap
	str r2, [r0, #0x7d8]
	str ip, [r0, #0x7d0]
	add r4, r3, #0x400
	mov r5, r1
	add r1, r4, #0x24
	mov r0, #0
	bl MIi_CpuClear16
	mvn r0, #0
	str r5, [r4, #0x28]
	str r0, [r4, #0x20]
	str r0, [r4, #0x1c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// AI: break apart and drop on the player
NONMATCH_FUNC void Boss4__AI_BreakApart(Boss4 *work, s32 param)
{
#ifdef NON_MATCHING
work->aiState    = BOSS4_AI_BREAKAPART;
work->inputState = Boss4__AIState_BreakApart;
MI_CpuClear16(&work->ai.data, sizeof(work->ai.data));
work->ai.data.param = param;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r3, #9
	ldr r2, =Boss4__AIState_BreakApart
	str r3, [r0, #0x7d4]
	add r4, r0, #0x3b8
	mov r5, r1
	str r2, [r0, #0x7d0]
	add r1, r4, #0x400
	mov r0, #0
	mov r2, #0x18
	bl MIi_CpuClear16
	str r5, [r4, #0x404]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// AI: put itself together again
NONMATCH_FUNC void Boss4__AI_Reassemble(Boss4 *work)
{
#ifdef NON_MATCHING
work->aiState    = BOSS4_AI_REASSEMBLE;
work->inputState = Boss4__AIState_Reassemble;
MI_CpuClear16(&work->ai.data, sizeof(s32));
work->ai.data.value = work->mtxCore.m[3][1];
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r2, #0xa
	add r0, r4, #0x3b8
	ldr r1, =Boss4__AIState_Reassemble
	str r2, [r4, #0x7d4]
	str r1, [r4, #0x7d0]
	add r1, r0, #0x400
	mov r0, #0
	mov r2, #4
	bl MIi_CpuClear16
	ldr r0, [r4, #0x3fc]
	str r0, [r4, #0x7b8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// AI: taunt, then play the taunt
NONMATCH_FUNC void Boss4__AI_Taunt(Boss4 *work)
{
#ifdef NON_MATCHING
work->aiState    = BOSS4_AI_TAUNT;
work->inputState = Boss4__AIState_Taunt;
MI_CpuClear16(&work->ai.data, sizeof(u16));
Boss4__Action_Taunt(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x3b8
	mov r1, #0xb
	ldr r3, =Boss4__AIState_Taunt
	str r1, [r4, #0x7d4]
	add r1, r0, #0x400
	mov r0, #0
	mov r2, #2
	str r3, [r4, #0x7d0]
	bl MIi_CpuClear16
	mov r0, r4
	bl Boss4__Action_Taunt
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// AI state 12: the core is out, it can only wait
NONMATCH_FUNC void Boss4__AI_Wait(Boss4 *work)
{
#ifdef NON_MATCHING
work->aiState    = BOSS4_AI_WAIT;
work->inputState = Boss4__AIState_Wait;
#else
    // clang-format off
	mov r2, #0xc
	ldr r1, =Boss4__AIState_Wait
	str r2, [r0, #0x7d4]
	str r1, [r0, #0x7d0]
	bx lr
// clang-format on
#endif
}

// waits for the title card to go
NONMATCH_FUNC u16 Boss4__AIState_Start(Boss4 *work)
{
#ifdef NON_MATCHING
if (GetSysEventManager()->currentEventID != SYSEVENT_TITLECARD)
    Boss4__AI_Decide(work);

return PAD_INPUT_NONE_MASK;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl GetSysEventManager
	ldrsh r0, [r0, #0xc]
	cmp r0, #0xd
	beq _02170C18
	mov r0, r4
	bl Boss4__AI_Decide
_02170C18:
	mov r0, #0
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// starts an AI state the first time: the boss turns towards the player before it presses the attack
RUSH_INLINE u16 Boss4__TurnToPlayer(Boss4 *work)
{
    if (gPlayer->objWork.position.x < work->gameWork.objWork.position.x && !Boss4__IsFacingLeft(work))
        return PAD_KEY_LEFT;

    if (work->gameWork.objWork.position.x < gPlayer->objWork.position.x && Boss4__IsFacingLeft(work))
        return PAD_KEY_RIGHT;

    return 0;
}

// AI state 1: picks what to do next from where the player is and which timers have run out
NONMATCH_FUNC u16 Boss4__AIState_Decide(Boss4 *work)
{
#ifdef NON_MATCHING
if (work->action == BOSS4_ACTION_PIECES)
{
    Boss4__AI_Reassemble(work);
    return 0;
}

if (work->ai.playerJustHurt)
{
    Boss4__AI_Taunt(work);
    return 0;
}

if (Boss4__AI_IsPlayerElsewhere(work))
{
    if (work->crossTimer == 0)
    {
        work->crossTimer = Boss4__AI_GetCrossTime(work);

        s32 roll = mtMathRand() >> 4;
        if (Boss4Stage__GetBreakApartChance(work->stage) <= roll)
            Boss4__AI_ChangeDeck(work, work->ai.playerArea);
        else
            Boss4__AI_BreakApart(work, Boss4Stage__GetAimTime(work->stage));

        return 0;
    }

    work->crossTimer--;
}

if (Boss4__AI_IsPlayerFar(work))
{
    if (work->ai.idleTimer <= 0)
    {
        Boss4__AI_Approach(work);
        return 0;
    }

    work->ai.idleTimer--;
}

if (gPlayer->objWork.position.x < work->gameWork.objWork.position.x && !Boss4__IsFacingLeft(work))
{
    if (work->turnTimer == 0)
    {
        work->turnTimer = Boss4__AI_GetTurnTime(work);
        Boss4__AI_Turn(work, 1);
        return 0;
    }

    work->turnTimer--;
}
else if (work->gameWork.objWork.position.x < gPlayer->objWork.position.x && Boss4__IsFacingLeft(work))
{
    Boss4__AI_Turn(work, 0);
    return 0;
}

if (work->ai.nearTimer == 0)
{
    switch (Boss4__AI_PickNearAttack(work))
    {
        case BOSS4_AI_SLASHCOMBO:
            Boss4__AI_SlashCombo(work, Boss4Stage__GetSlashCount(work->stage));
            break;

        case BOSS4_AI_FIRECOLUMN:
            Boss4__AI_FireColumn(work);
            break;

        case BOSS4_AI_LEAP:
            Boss4__AI_Leap(work, mtMathRandRepeat(4));
            break;

        case BOSS4_AI_BREAKAPART:
            Boss4__AI_BreakApart(work, Boss4Stage__GetAimTime(work->stage));
            break;
    }

    return 0;
}

if (work->ai.farTimer == 0)
{
    switch (Boss4__AI_PickFarAttack(work))
    {
        case BOSS4_AI_FIREBALLS:
            Boss4__AI_FireBalls(work, Boss4Stage__GetFireBallShotCount(work->stage));
            break;

        case BOSS4_AI_LEAP:
            Boss4__AI_Leap(work, mtMathRandRepeat(4));
            break;

        case BOSS4_AI_BREAKAPART:
            Boss4__AI_BreakApart(work, Boss4Stage__GetAimTime(work->stage));
            break;
    }

    return 0;
}

return 0;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r0
	ldr r1, [r5, #0x7e8]
	add r4, r5, #0x394
	cmp r1, #0xc
	bne _02170C44
	bl Boss4__AI_Reassemble
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
_02170C44:
	ldr r1, [r4, #0x408]
	cmp r1, #0
	beq _02170C5C
	bl Boss4__AI_Taunt
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
_02170C5C:
	bl Boss4__AI_IsPlayerElsewhere
	cmp r0, #0
	beq _02170CF0
	add r0, r5, #0x700
	ldrh r1, [r0, #0xdc]
	cmp r1, #0
	bne _02170CE8
	mov r0, r5
	bl Boss4__AI_GetCrossTime
	add r1, r5, #0x700
	ldr r2, =_mt_math_rand
	strh r0, [r1, #0xdc]
	ldr r3, [r2, #0]
	ldr r0, =0x00196225
	ldr r1, =0x3C6EF35F
	mla r0, r3, r0, r1
	str r0, [r2]
	mov r0, r0, lsr #0x10
	mov r1, r0, lsl #0x10
	ldr r0, [r5, #0x37c]
	mov r6, r1, lsr #0x10
	bl Boss4Stage__GetBreakApartChance
	cmp r0, r6, asr #4
	bgt _02170CCC
	ldr r1, [r4, #0x404]
	mov r0, r5
	bl Boss4__AI_ChangeDeck
	b _02170CE0
_02170CCC:
	ldr r0, [r5, #0x37c]
	bl Boss4Stage__GetAimTime
	mov r1, r0
	mov r0, r5
	bl Boss4__AI_BreakApart
_02170CE0:
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
_02170CE8:
	sub r1, r1, #1
	strh r1, [r0, #0xdc]
_02170CF0:
	mov r0, r5
	bl Boss4__AI_IsPlayerFar
	cmp r0, #0
	beq _02170D24
	ldr r0, [r4, #0x414]
	cmp r0, #0
	bgt _02170D1C
	mov r0, r5
	bl Boss4__AI_Approach
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
_02170D1C:
	sub r0, r0, #1
	str r0, [r4, #0x414]
_02170D24:
	ldr r0, =gPlayer
	ldr r1, [r5, #0x44]
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x44]
	cmp r0, r1
	bge _02170D8C
	mov r0, r5
	bl Boss4__IsFacingLeft
	cmp r0, #0
	bne _02170D8C
	add r0, r5, #0x700
	ldrh r1, [r0, #0xde]
	cmp r1, #0
	bne _02170D80
	mov r0, r5
	bl Boss4__AI_GetTurnTime
	add r1, r5, #0x700
	strh r0, [r1, #0xde]
	mov r0, r5
	mov r1, #1
	bl Boss4__AI_Turn
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
_02170D80:
	sub r1, r1, #1
	strh r1, [r0, #0xde]
	b _02170DC8
_02170D8C:
	ldr r0, =gPlayer
	ldr r1, [r5, #0x44]
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x44]
	cmp r1, r0
	bge _02170DC8
	mov r0, r5
	bl Boss4__IsFacingLeft
	cmp r0, #0
	beq _02170DC8
	mov r0, r5
	mov r1, #0
	bl Boss4__AI_Turn
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
_02170DC8:
	ldr r0, [r4, #0x41c]
	cmp r0, #0
	bne _02170E84
	mov r0, r5
	bl Boss4__AI_PickNearAttack
	cmp r0, #9
	addls pc, pc, r0, lsl #2
	b _02170E7C
_02170DE8:
	b _02170E7C
	b _02170E7C
	b _02170E7C
	b _02170E7C
	b _02170E7C
	b _02170E28
	b _02170E7C
	b _02170E40
	b _02170E4C
	b _02170E10
_02170E10:
	ldr r0, [r5, #0x37c]
	bl Boss4Stage__GetAimTime
	mov r1, r0
	mov r0, r5
	bl Boss4__AI_BreakApart
	b _02170E7C
_02170E28:
	ldr r0, [r5, #0x37c]
	bl Boss4Stage__GetSlashCount
	mov r1, r0
	mov r0, r5
	bl Boss4__AI_SlashCombo
	b _02170E7C
_02170E40:
	mov r0, r5
	bl Boss4__AI_FireColumn
	b _02170E7C
_02170E4C:
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r4, [r3, #0]
	ldr r2, =0x3C6EF35F
	mov r0, r5
	mla r2, r4, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	and r1, r1, #3
	str r2, [r3]
	bl Boss4__AI_Leap
_02170E7C:
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
_02170E84:
	ldr r0, [r4, #0x420]
	cmp r0, #0
	bne _02170F18
	mov r0, r5
	bl Boss4__AI_PickFarAttack
	cmp r0, #6
	beq _02170EC8
	cmp r0, #8
	beq _02170EE0
	cmp r0, #9
	bne _02170F10
	ldr r0, [r5, #0x37c]
	bl Boss4Stage__GetAimTime
	mov r1, r0
	mov r0, r5
	bl Boss4__AI_BreakApart
	b _02170F10
_02170EC8:
	ldr r0, [r5, #0x37c]
	bl Boss4Stage__GetFireBallShotCount
	mov r1, r0
	mov r0, r5
	bl Boss4__AI_FireBalls
	b _02170F10
_02170EE0:
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r4, [r3, #0]
	ldr r2, =0x3C6EF35F
	mov r0, r5
	mla r2, r4, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	and r1, r1, #3
	str r2, [r3]
	bl Boss4__AI_Leap
_02170F10:
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
_02170F18:
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// AI state 2: walks until it faces the wanted way
NONMATCH_FUNC u16 Boss4__AIState_Turn(Boss4 *work)
{
#ifdef NON_MATCHING
u16 buttons = 0;

if (work->action == BOSS4_ACTION_PIECES)
{
    Boss4__AI_Reassemble(work);
    return buttons;
}

if ((work->ai.data.value && Boss4__IsFacingLeft(work)) || (!work->ai.data.value && !Boss4__IsFacingLeft(work)))
{
    Boss4__AI_Decide(work);
    return 0;
}

if (work->action == BOSS4_ACTION_IDLE)
{
    if (work->ai.data.value == 0)
        buttons |= PAD_KEY_RIGHT;
    else
        buttons |= PAD_KEY_LEFT;
}

return buttons;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r1, [r6, #0x7e8]
	add r4, r6, #0x3b8
	cmp r1, #0xc
	mov r5, #0
	bne _02170F58
	bl Boss4__AI_Reassemble
	mov r0, r5
	ldmia sp!, {r4, r5, r6, pc}
_02170F58:
	ldr r1, [r4, #0x400]
	cmp r1, #0
	beq _02170F70
	bl Boss4__IsFacingLeft
	cmp r0, #0
	bne _02170F8C
_02170F70:
	ldr r0, [r4, #0x400]
	cmp r0, #0
	bne _02170F9C
	mov r0, r6
	bl Boss4__IsFacingLeft
	cmp r0, #0
	bne _02170F9C
_02170F8C:
	mov r0, r6
	bl Boss4__AI_Decide
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
_02170F9C:
	ldr r0, [r6, #0x7e8]
	cmp r0, #1
	bne _02170FCC
	ldr r0, [r4, #0x400]
	cmp r0, #0
	orreq r0, r5, #0x10
	moveq r0, r0, lsl #0x10
	moveq r5, r0, lsr #0x10
	beq _02170FCC
	orr r0, r5, #0x20
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
_02170FCC:
	mov r0, r5
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// AI state 3: goes to the quarter in the data, down (1, 2) or up (3, 4)
NONMATCH_FUNC u16 Boss4__AIState_ChangeDeck(Boss4 *work)
{
#ifdef NON_MATCHING
if (work->action == BOSS4_ACTION_PIECES)
{
    Boss4__AI_Reassemble(work);
    return 0;
}

switch (work->ai.data.value)
{
    case 1:
    case 2:
        work->inputState = Boss4__AIState_DropDown;
        break;

    default:
        work->inputState = Boss4__AIState_JumpUp;
        break;
}

return 0;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r2, [r0, #0x7e8]
	add r1, r0, #0x3b8
	cmp r2, #0xc
	bne _02170FF4
	bl Boss4__AI_Reassemble
	mov r0, #0
	ldmia sp!, {r3, pc}
_02170FF4:
	ldr r1, [r1, #0x400]
	sub r1, r1, #1
	cmp r1, #1
	ldrls r1, =Boss4__AIState_DropDown
	ldrhi r1, =Boss4__AIState_JumpUp
	str r1, [r0, #0x7d0]
	mov r0, #0
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// drops through the floor to the lower deck
NONMATCH_FUNC u16 Boss4__AIState_DropDown(Boss4 *work)
{
#ifdef NON_MATCHING
u16 buttons = 0;

if (work->ai.bossArea == 1 || work->ai.bossArea == 2)
{
    Boss4__AI_Decide(work);
    return 0;
}

if (work->action == BOSS4_ACTION_IDLE)
    buttons |= PAD_BUTTON_A | PAD_KEY_DOWN;

return buttons;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x794]
	mov r2, #0
	sub r1, r1, #1
	cmp r1, #1
	bhi _02171040
	bl Boss4__AI_Decide
	mov r0, #0
	ldmia sp!, {r3, pc}
_02171040:
	ldr r0, [r0, #0x7e8]
	cmp r0, #1
	orreq r0, r2, #0x81
	moveq r0, r0, lsl #0x10
	moveq r2, r0, lsr #0x10
	mov r0, r2
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// jumps to the upper deck, steering in the air to stay near the mast
NONMATCH_FUNC u16 Boss4__AIState_JumpUp(Boss4 *work)
{
#ifdef NON_MATCHING
u16 buttons = 0;

if (work->ai.bossArea == 3 || work->ai.bossArea == 4)
{
    Boss4__AI_Decide(work);
    return 0;
}

switch (work->action)
{
    case BOSS4_ACTION_IDLE:
        buttons |= PAD_BUTTON_A;
        break;

    case BOSS4_ACTION_AIR: {
        if (work->gameWork.objWork.velocity.y < 0)
            buttons |= PAD_BUTTON_A;

        fx32 x     = work->gameWork.objWork.position.x;
        fx32 mastX = work->stage->ship->mtxMast.m[3][0];
        if (x < mastX - 0x87000)
            buttons |= PAD_KEY_RIGHT;
        if (x > mastX + 0x87000)
            buttons |= PAD_KEY_LEFT;
        break;
    }
}

return buttons;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x794]
	mov r2, #0
	sub r1, r1, #3
	cmp r1, #1
	bhi _02171080
	bl Boss4__AI_Decide
	mov r0, #0
	ldmia sp!, {r3, pc}
_02171080:
	ldr r1, [r0, #0x7e8]
	cmp r1, #1
	beq _02171098
	cmp r1, #4
	beq _021710A8
	b _021710F4
_02171098:
	orr r0, r2, #1
	mov r0, r0, lsl #0x10
	mov r2, r0, lsr #0x10
	b _021710F4
_021710A8:
	ldr r1, [r0, #0x9c]
	ldr r3, [r0, #0x44]
	cmp r1, #0
	orrlt r1, r2, #1
	movlt r1, r1, lsl #0x10
	movlt r2, r1, lsr #0x10
	ldr r1, [r0, #0x37c]
	ldr r0, [r1, #0x384]
	ldr r1, [r0, #0x46c]
	sub r0, r1, #0x87000
	cmp r3, r0
	orrlt r0, r2, #0x10
	movlt r0, r0, lsl #0x10
	add r1, r1, #0x87000
	movlt r2, r0, lsr #0x10
	cmp r3, r1
	orrgt r0, r2, #0x20
	movgt r0, r0, lsl #0x10
	movgt r2, r0, lsr #0x10
_021710F4:
	mov r0, r2
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// AI state 4: walks up to the player
NONMATCH_FUNC u16 Boss4__AIState_Approach(Boss4 *work)
{
#ifdef NON_MATCHING
u16 buttons = 0;

if (work->action == BOSS4_ACTION_PIECES)
{
    Boss4__AI_Reassemble(work);
    return buttons;
}

if (!Boss4__AI_IsPlayerFar(work))
{
    Boss4__AI_Decide(work);
    return buttons;
}

if (Boss4__AI_IsPlayerElsewhere(work))
{
    Boss4__AI_ChangeDeck(work, work->ai.playerArea);
    return buttons;
}

if (work->gameWork.objWork.position.x < gPlayer->objWork.position.x)
    buttons |= PAD_KEY_RIGHT;
else
    buttons |= PAD_KEY_LEFT;

return buttons;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r1, [r6, #0x7e8]
	add r4, r6, #0x394
	cmp r1, #0xc
	mov r5, #0
	bne _02171124
	bl Boss4__AI_Reassemble
	mov r0, r5
	ldmia sp!, {r4, r5, r6, pc}
_02171124:
	bl Boss4__AI_IsPlayerFar
	cmp r0, #0
	mov r0, r6
	bne _02171140
	bl Boss4__AI_Decide
	mov r0, r5
	ldmia sp!, {r4, r5, r6, pc}
_02171140:
	bl Boss4__AI_IsPlayerElsewhere
	cmp r0, #0
	beq _02171160
	ldr r1, [r4, #0x404]
	mov r0, r6
	bl Boss4__AI_ChangeDeck
	mov r0, r5
	ldmia sp!, {r4, r5, r6, pc}
_02171160:
	ldr r0, =gPlayer
	ldr r1, [r6, #0x44]
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x44]
	cmp r1, r0
	orrlt r0, r5, #0x10
	orrge r0, r5, #0x20
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	mov r0, r5
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// AI state 5: the attack on a near player, B pressed every other frame to chain it
NONMATCH_FUNC u16 Boss4__AIState_SlashCombo(Boss4 *work)
{
#ifdef NON_MATCHING
u16 buttons = 0;

if (work->action == BOSS4_ACTION_PIECES)
{
    Boss4__AI_Reassemble(work);
    return buttons;
}

Boss4AIAttack *attack = (Boss4AIAttack *)&work->ai.data;

attack->frame++;
if (attack->started)
{
    switch (work->action)
    {
        case BOSS4_ACTION_IDLE:
        case BOSS4_ACTION_TURN:
            break;

        case BOSS4_ACTION_SLASH:
            if (attack->count <= 1)
            {
                if (work->animID == BOSS4_ANIM_SLASH_END)
                    Boss4__AI_Decide(work);
                return 0;
            }
            break;

        case BOSS4_ACTION_KICK:
            if (attack->count <= 2)
            {
                if (work->animID == BOSS4_ANIM_KICK_END)
                    Boss4__AI_Decide(work);
                return 0;
            }
            break;

        case BOSS4_ACTION_FINISHER:
            if (work->animID == BOSS4_ANIM_FINISHER_END)
                Boss4__AI_Decide(work);
            return 0;

        default:
            Boss4__AI_Decide(work);
            return 0;
    }

    if ((attack->frame & 1) == 0)
        buttons |= PAD_BUTTON_B;
}
else if (work->action == BOSS4_ACTION_IDLE)
{
    buttons |= Boss4__TurnToPlayer(work);
    attack->started = TRUE;
}

return buttons;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r2, [r6, #0x7e8]
	add r1, r6, #0x3b8
	cmp r2, #0xc
	add r4, r1, #0x400
	mov r5, #0
	bne _021711BC
	bl Boss4__AI_Reassemble
	mov r0, r5
	ldmia sp!, {r4, r5, r6, pc}
_021711BC:
	ldrh r1, [r4, #6]
	add r1, r1, #1
	strh r1, [r4, #6]
	ldr r1, [r4, #0]
	cmp r1, #0
	ldr r1, [r6, #0x7e8]
	beq _02171290
	cmp r1, #7
	addls pc, pc, r1, lsl #2
	b _02171264
_021711E4:
	b _02171264
	b _02171274
	b _02171274
	b _02171264
	b _02171264
	b _02171204
	b _02171228
	b _0217124C
_02171204:
	ldrh r1, [r4, #4]
	cmp r1, #1
	bhi _02171274
	ldr r1, [r6, #0x784]
	cmp r1, #0x14
	bne _02171220
	bl Boss4__AI_Decide
_02171220:
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
_02171228:
	ldrh r1, [r4, #4]
	cmp r1, #2
	bhi _02171274
	ldr r1, [r6, #0x784]
	cmp r1, #0x17
	bne _02171244
	bl Boss4__AI_Decide
_02171244:
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
_0217124C:
	ldr r1, [r6, #0x784]
	cmp r1, #0x1a
	bne _0217125C
	bl Boss4__AI_Decide
_0217125C:
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
_02171264:
	mov r0, r6
	bl Boss4__AI_Decide
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
_02171274:
	ldrh r0, [r4, #6]
	tst r0, #1
	bne _02171304
	orr r0, r5, #2
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	b _02171304
_02171290:
	cmp r1, #1
	bne _02171304
	ldr r1, =gPlayer
	ldr r2, [r6, #0x44]
	ldr r1, [r1, #0]
	ldr r1, [r1, #0x44]
	cmp r1, r2
	bge _021712CC
	bl Boss4__IsFacingLeft
	cmp r0, #0
	bne _021712CC
	orr r0, r5, #0x20
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	b _021712FC
_021712CC:
	ldr r0, =gPlayer
	ldr r1, [r6, #0x44]
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x44]
	cmp r1, r0
	bge _021712FC
	mov r0, r6
	bl Boss4__IsFacingLeft
	cmp r0, #0
	orrne r0, r5, #0x10
	movne r0, r0, lsl #0x10
	movne r5, r0, lsr #0x10
_021712FC:
	mov r0, #1
	str r0, [r4]
_02171304:
	mov r0, r5
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// AI state 6: the attack on a far player, B held with down
NONMATCH_FUNC u16 Boss4__AIState_FireBalls(Boss4 *work)
{
#ifdef NON_MATCHING
u16 buttons = 0;

if (work->action == BOSS4_ACTION_PIECES)
{
    Boss4__AI_Reassemble(work);
    return buttons;
}

Boss4AIAttack *attack = (Boss4AIAttack *)&work->ai.data;

if (attack->started)
{
    if (work->action != BOSS4_ACTION_IDLE && work->action != BOSS4_ACTION_TURN && (work->action != BOSS4_ACTION_FIREBALLS || work->animID == BOSS4_ANIM_FIREBALLS_END))
    {
        Boss4__AI_Decide(work);
        return 0;
    }

    if (work->action == BOSS4_ACTION_FIREBALLS && attack->count <= Boss4__GetFireBallShots(work))
    {
        Boss4__AI_Decide(work);
        return 0;
    }

    buttons |= PAD_BUTTON_B | PAD_KEY_DOWN;
}
else if (work->action == BOSS4_ACTION_IDLE)
{
    buttons |= Boss4__TurnToPlayer(work);
    attack->started = TRUE;
}

return buttons;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r2, [r6, #0x7e8]
	add r1, r6, #0x3b8
	cmp r2, #0xc
	add r4, r1, #0x400
	mov r5, #0
	bne _0217133C
	bl Boss4__AI_Reassemble
	mov r0, r5
	ldmia sp!, {r4, r5, r6, pc}
_0217133C:
	ldr r1, [r4, #0]
	cmp r1, #0
	beq _021713B4
	cmp r2, #1
	cmpne r2, #2
	beq _02171378
	cmp r2, #8
	bne _02171368
	ldr r0, [r6, #0x784]
	cmp r0, #0x1d
	bne _02171378
_02171368:
	mov r0, r6
	bl Boss4__AI_Decide
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
_02171378:
	cmp r2, #8
	bne _021713A4
	mov r0, r6
	bl Boss4__GetFireBallShots
	ldrh r1, [r4, #4]
	cmp r1, r0
	bhi _021713A4
	mov r0, r6
	bl Boss4__AI_Decide
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
_021713A4:
	orr r0, r5, #0x82
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	b _02171428
_021713B4:
	cmp r2, #1
	bne _02171428
	ldr r1, =gPlayer
	ldr r2, [r6, #0x44]
	ldr r1, [r1, #0]
	ldr r1, [r1, #0x44]
	cmp r1, r2
	bge _021713F0
	bl Boss4__IsFacingLeft
	cmp r0, #0
	bne _021713F0
	orr r0, r5, #0x20
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	b _02171420
_021713F0:
	ldr r0, =gPlayer
	ldr r1, [r6, #0x44]
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x44]
	cmp r1, r0
	bge _02171420
	mov r0, r6
	bl Boss4__IsFacingLeft
	cmp r0, #0
	orrne r0, r5, #0x10
	movne r0, r0, lsl #0x10
	movne r5, r0, lsr #0x10
_02171420:
	mov r0, #1
	str r0, [r4]
_02171428:
	mov r0, r5
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// AI state 7: an attack with B held and up
NONMATCH_FUNC u16 Boss4__AIState_FireColumn(Boss4 *work)
{
#ifdef NON_MATCHING
u16 buttons = 0;

if (work->action == BOSS4_ACTION_PIECES)
{
    Boss4__AI_Reassemble(work);
    return buttons;
}

if (work->ai.data.value)
{
    if (work->action != BOSS4_ACTION_IDLE && work->action != BOSS4_ACTION_TURN && (work->action != BOSS4_ACTION_FIRECOLUMN || work->animID == BOSS4_ANIM_COLUMN_END))
    {
        Boss4__AI_Decide(work);
        return 0;
    }

    buttons |= PAD_BUTTON_B | PAD_KEY_UP;
}
else if (work->action == BOSS4_ACTION_IDLE)
{
    buttons |= Boss4__TurnToPlayer(work);
    work->ai.data.value = TRUE;
}

return buttons;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r0
	ldr r2, [r5, #0x7e8]
	add r6, r5, #0x3b8
	cmp r2, #0xc
	mov r4, #0
	bne _0217145C
	bl Boss4__AI_Reassemble
	mov r0, r4
	ldmia sp!, {r4, r5, r6, pc}
_0217145C:
	ldr r1, [r6, #0x400]
	cmp r1, #0
	beq _021714A8
	cmp r2, #1
	cmpne r2, #2
	beq _02171498
	cmp r2, #9
	bne _02171488
	ldr r0, [r5, #0x784]
	cmp r0, #0x20
	bne _02171498
_02171488:
	mov r0, r5
	bl Boss4__AI_Decide
	mov r0, #0
	ldmia sp!, {r4, r5, r6, pc}
_02171498:
	orr r0, r4, #0x42
	mov r0, r0, lsl #0x10
	mov r4, r0, lsr #0x10
	b _0217151C
_021714A8:
	cmp r2, #1
	bne _0217151C
	ldr r1, =gPlayer
	ldr r2, [r5, #0x44]
	ldr r1, [r1, #0]
	ldr r1, [r1, #0x44]
	cmp r1, r2
	bge _021714E4
	bl Boss4__IsFacingLeft
	cmp r0, #0
	bne _021714E4
	orr r0, r4, #0x20
	mov r0, r0, lsl #0x10
	mov r4, r0, lsr #0x10
	b _02171514
_021714E4:
	ldr r0, =gPlayer
	ldr r1, [r5, #0x44]
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x44]
	cmp r1, r0
	bge _02171514
	mov r0, r5
	bl Boss4__IsFacingLeft
	cmp r0, #0
	orrne r0, r4, #0x10
	movne r0, r0, lsl #0x10
	movne r4, r0, lsr #0x10
_02171514:
	mov r0, #1
	str r0, [r6, #0x400]
_0217151C:
	mov r0, r4
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// AI state 8: a jump attack (A with up), and the direction in the data while it is in the air
NONMATCH_FUNC u16 Boss4__AIState_Leap(Boss4 *work)
{
#ifdef NON_MATCHING
if (work->action == BOSS4_ACTION_PIECES)
{
    Boss4__AI_Reassemble(work);
    return 0;
}

u16 buttons = 0;

if (work->ai.data.value)
{
    if (work->action != BOSS4_ACTION_IDLE)
    {
        if (work->action != BOSS4_ACTION_LEAP)
        {
            Boss4__AI_Decide(work);
            return 0;
        }

        if (work->animID == BOSS4_ANIM_LEAP_LAND)
        {
            work->ai.nearTimer = 1;
            work->ai.farTimer  = 1;
            Boss4__AI_Decide(work);
            return 0;
        }
    }

    if (work->animID == BOSS4_ANIM_LEAP_RISE)
    {
        switch (work->ai.data.param)
        {
            case 0:
                buttons |= PAD_KEY_LEFT;
                break;

            case 1:
                buttons |= PAD_KEY_UP;
                break;

            case 2:
                buttons |= PAD_KEY_DOWN;
                break;

            case 3:
                buttons |= PAD_KEY_RIGHT;
                break;
        }
    }
    else
    {
        buttons |= PAD_BUTTON_A | PAD_KEY_UP;
    }
}
else if (work->action == BOSS4_ACTION_IDLE)
{
    work->ai.data.value = TRUE;
}

return buttons;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r2, [r0, #0x7e8]
	add r1, r0, #0x394
	cmp r2, #0xc
	add r3, r1, #0x400
	mov ip, #0
	bne _02171550
	bl Boss4__AI_Reassemble
	mov r0, #0
	ldmia sp!, {r3, pc}
_02171550:
	ldr r1, [r3, #0x24]
	cmp r1, #0
	beq _0217160C
	cmp r2, #1
	beq _02171590
	cmp r2, #0xd
	bne _02171584
	ldr r1, [r0, #0x784]
	cmp r1, #0x25
	bne _02171590
	mov r1, #1
	str r1, [r3, #0x1c]
	str r1, [r3, #0x20]
_02171584:
	bl Boss4__AI_Decide
	mov r0, #0
	ldmia sp!, {r3, pc}
_02171590:
	ldr r0, [r0, #0x784]
	cmp r0, #0x22
	bne _021715FC
	ldr r0, [r3, #0x28]
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	b _02171618
_021715AC:
	b _021715BC
	b _021715CC
	b _021715DC
	b _021715EC
_021715BC:
	orr r0, ip, #0x20
	mov r0, r0, lsl #0x10
	mov ip, r0, lsr #0x10
	b _02171618
_021715CC:
	orr r0, ip, #0x40
	mov r0, r0, lsl #0x10
	mov ip, r0, lsr #0x10
	b _02171618
_021715DC:
	orr r0, ip, #0x80
	mov r0, r0, lsl #0x10
	mov ip, r0, lsr #0x10
	b _02171618
_021715EC:
	orr r0, ip, #0x10
	mov r0, r0, lsl #0x10
	mov ip, r0, lsr #0x10
	b _02171618
_021715FC:
	orr r0, ip, #0x41
	mov r0, r0, lsl #0x10
	mov ip, r0, lsr #0x10
	b _02171618
_0217160C:
	cmp r2, #1
	moveq r0, #1
	streq r0, [r3, #0x24]
_02171618:
	mov r0, ip
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// AI state 9: jumps up (R), steers to where the player was, and drops on them
NONMATCH_FUNC u16 Boss4__AIState_BreakApart(Boss4 *work)
{
#ifdef NON_MATCHING
VecFx32 position = *(const VecFx32 *)work->mtxCore.m[3];
position.y       = 0x10000 - position.y;

u16 buttons = 0;

if (work->ai.data.value)
{
    switch (work->action)
    {
        case BOSS4_ACTION_BREAKAPART:
        case BOSS4_ACTION_REASSEMBLE:
            break;

        case BOSS4_ACTION_PIECES:
            if (work->ai.data.aimed)
            {
                if (work->ai.data.target.y - position.y >= 0x50000)
                    buttons |= PAD_BUTTON_R;
                else
                    buttons |= PAD_KEY_UP;
                break;
            }

            // the count down goes on past zero: it stops waiting 120 frames later
            if (--work->ai.data.param >= 0)
                work->ai.data.target = gPlayer->objWork.position;
            else if (MATH_ABS(work->ai.data.param) > 0x78)
                work->ai.data.aimed = TRUE;

            fx32 distanceX = MATH_ABS(work->ai.data.target.x - position.x);
            fx32 distanceY = work->ai.data.target.y - position.y;
            if (distanceX < 0x8000)
            {
                if (MATH_ABS(distanceY) < 0x8000)
                    work->ai.data.aimed = TRUE;
            }

            if (position.x < work->ai.data.target.x)
                buttons |= PAD_KEY_RIGHT;
            else
                buttons |= PAD_KEY_LEFT;

            if (position.y < work->ai.data.target.y)
                buttons |= PAD_KEY_DOWN;
            else
                buttons |= PAD_KEY_UP;
            break;

        default:
            Boss4__AI_Decide(work);
            return 0;
    }
}
else if (work->action == BOSS4_ACTION_IDLE)
{
    buttons |= PAD_BUTTON_R;
    work->ai.data.value = TRUE;
}
else
{
    switch (work->action)
    {
        case BOSS4_ACTION_BREAKAPART:
        case BOSS4_ACTION_REASSEMBLE:
        case BOSS4_ACTION_PIECES:
            work->ai.data.value = TRUE;
            break;
    }
}

return buttons;
#else
    // clang-format off
	stmdb sp!, {lr}
	sub sp, sp, #0xc
	mov lr, r0
	add r0, lr, #0x3f8
	add r3, sp, #0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [sp, #4]
	add r0, lr, #0x3b8
	rsb r2, r1, #0x10000
	str r2, [sp, #4]
	ldr r1, [lr, #0x7b8]
	add r3, r0, #0x400
	cmp r1, #0
	mov ip, #0
	ldr r0, [lr, #0x7e8]
	beq _0217178C
	cmp r0, #0xa
	cmpne r0, #0xb
	beq _021717BC
	cmp r0, #0xc
	bne _02171778
	ldr r0, [r3, #0x14]
	cmp r0, #0
	beq _021716B4
	ldr r0, [r3, #0xc]
	sub r0, r0, r2
	cmp r0, #0x50000
	blt _021716A4
	orr r0, ip, #0x100
	mov r0, r0, lsl #0x10
	mov ip, r0, lsr #0x10
	b _021717BC
_021716A4:
	orr r0, ip, #0x40
	mov r0, r0, lsl #0x10
	mov ip, r0, lsr #0x10
	b _021717BC
_021716B4:
	ldr r0, [r3, #4]
	subs r0, r0, #1
	str r0, [r3, #4]
	bmi _021716E0
	ldr r0, =gPlayer
	add lr, r3, #8
	ldr r0, [r0, #0]
	add r0, r0, #0x44
	ldmia r0, {r0, r1, r2}
	stmia lr, {r0, r1, r2}
	b _021716F8
_021716E0:
	cmp r0, #0
	bge _021716F8
	rsblt r0, r0, #0
	cmp r0, #0x78
	movgt r0, #1
	strgt r0, [r3, #0x14]
_021716F8:
	ldr lr, [r3, #8]
	ldr r2, [sp]
	ldr r0, [sp, #4]
	ldr r1, [r3, #0xc]
	subs r2, lr, r2
	rsbmi r2, r2, #0
	sub r1, r1, r0
	cmp r2, #0x8000
	bge _02171730
	cmp r1, #0
	rsblt r1, r1, #0
	cmp r1, #0x8000
	movlt r1, #1
	strlt r1, [r3, #0x14]
_02171730:
	ldr r2, [sp]
	ldr r1, [r3, #8]
	cmp r2, r1
	orrlt r1, ip, #0x10
	orrge r1, ip, #0x20
	mov r1, r1, lsl #0x10
	mov ip, r1, lsr #0x10
	ldr r1, [r3, #0xc]
	cmp r0, r1
	bge _02171768
	orr r0, ip, #0x80
	mov r0, r0, lsl #0x10
	mov ip, r0, lsr #0x10
	b _021717BC
_02171768:
	orr r0, ip, #0x40
	mov r0, r0, lsl #0x10
	mov ip, r0, lsr #0x10
	b _021717BC
_02171778:
	mov r0, lr
	bl Boss4__AI_Decide
	add sp, sp, #0xc
	mov r0, #0
	ldmia sp!, {pc}
_0217178C:
	cmp r0, #1
	bne _021717AC
	orr r0, ip, #0x100
	mov r0, r0, lsl #0x10
	mov r1, #1
	str r1, [r3]
	mov ip, r0, lsr #0x10
	b _021717BC
_021717AC:
	sub r0, r0, #0xa
	cmp r0, #2
	movls r0, #1
	strls r0, [r3]
_021717BC:
	mov r0, ip
	add sp, sp, #0xc
	ldmia sp!, {pc}
// clang-format on
#endif
}

// AI state 10: climbs back to the height it left
NONMATCH_FUNC u16 Boss4__AIState_Reassemble(Boss4 *work)
{
#ifdef NON_MATCHING
VecFx32 position = *(const VecFx32 *)work->mtxCore.m[3];

u16 buttons = 0;

if (work->action == BOSS4_ACTION_BREAKAPART)
    return 0;

if (work->action != BOSS4_ACTION_PIECES)
{
    Boss4__AI_Decide(work);
    return 0;
}

if (position.y - work->ai.data.value < 0x50000)
    buttons |= PAD_KEY_UP;
else
    buttons |= PAD_BUTTON_R;

return buttons;
#else
    // clang-format off
	stmdb sp!, {lr}
	sub sp, sp, #0xc
	mov ip, r0
	add r0, ip, #0x3f8
	add r3, sp, #0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r2, [ip, #0x7e8]
	add r1, ip, #0x3b8
	cmp r2, #0xa
	addeq sp, sp, #0xc
	mov r0, #0
	ldmeqia sp!, {pc}
	cmp r2, #0xc
	bne _02171844
	ldr r2, [sp, #4]
	ldr r1, [r1, #0x400]
	sub r1, r2, r1
	cmp r1, #0x50000
	bge _02171830
	orr r0, r0, #0x40
	mov r0, r0, lsl #0x10
	add sp, sp, #0xc
	mov r0, r0, lsr #0x10
	ldmia sp!, {pc}
_02171830:
	orr r0, r0, #0x100
	mov r0, r0, lsl #0x10
	add sp, sp, #0xc
	mov r0, r0, lsr #0x10
	ldmia sp!, {pc}
_02171844:
	mov r0, ip
	bl Boss4__AI_Decide
	mov r0, #0
	add sp, sp, #0xc
	ldmia sp!, {pc}
// clang-format on
#endif
}

// AI state 11: waits out its own celebration
NONMATCH_FUNC u16 Boss4__AIState_Taunt(Boss4 *work)
{
#ifdef NON_MATCHING
if (work->action != BOSS4_ACTION_TAUNT)
    Boss4__AI_Decide(work);

return 0;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x7e8]
	cmp r1, #0x10
	beq _0217186C
	bl Boss4__AI_Decide
_0217186C:
	mov r0, #0
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// presses nothing
NONMATCH_FUNC u16 Boss4__AIState_Wait(Boss4 *work)
{
#ifdef NON_MATCHING
UNUSED(work);

return 0;
#else
    // clang-format off
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// walks the way the boss's buttons say, speeding up and slowing down as a player does
NONMATCH_FUNC void Boss4__HandleWalking(Boss4 *work)
{
#ifdef NON_MATCHING
u16 direction = work->input.btnDown & PAD_KEY_LEFT;
if (direction || (work->input.btnDown & PAD_KEY_RIGHT))
{
    if (direction)
    {
        if (work->gameWork.objWork.velocity.x > 0)
            work->gameWork.objWork.velocity.x -= Boss4Stage__GetTurnAcceleration();
        else
            work->gameWork.objWork.velocity.x -= Boss4Stage__GetWalkAcceleration();
    }

    if (work->input.btnDown & PAD_KEY_RIGHT)
    {
        if (work->gameWork.objWork.velocity.x < 0)
            work->gameWork.objWork.velocity.x += Boss4Stage__GetTurnAcceleration();
        else
            work->gameWork.objWork.velocity.x += Boss4Stage__GetWalkAcceleration();
    }

    fx32 velocity = work->gameWork.objWork.velocity.x;
    if (velocity < -Boss4Stage__GetWalkTopSpeed())
        velocity = -Boss4Stage__GetWalkTopSpeed();
    else if (velocity > Boss4Stage__GetWalkTopSpeed())
        velocity = Boss4Stage__GetWalkTopSpeed();
    work->gameWork.objWork.velocity.x = velocity;
}
else if (work->gameWork.objWork.velocity.x < 0)
{
    if (Boss4Stage__GetWalkDeceleration() >= -work->gameWork.objWork.velocity.x)
        work->gameWork.objWork.velocity.x = 0;
    else
        work->gameWork.objWork.velocity.x += Boss4Stage__GetWalkDeceleration();
}
else if (work->gameWork.objWork.velocity.x > 0)
{
    if (Boss4Stage__GetWalkDeceleration() >= work->gameWork.objWork.velocity.x)
        work->gameWork.objWork.velocity.x = 0;
    else
        work->gameWork.objWork.velocity.x -= Boss4Stage__GetWalkDeceleration();
}
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	add r0, r4, #0x300
	ldrh r0, [r0, #0x80]
	ands r1, r0, #0x20
	bne _0217189C
	tst r0, #0x10
	beq _02171950
_0217189C:
	cmp r1, #0
	beq _021718D4
	ldr r0, [r4, #0x98]
	cmp r0, #0
	ble _021718C4
	bl Boss4Stage__GetTurnAcceleration
	ldr r1, [r4, #0x98]
	sub r0, r1, r0
	str r0, [r4, #0x98]
	b _021718D4
_021718C4:
	bl Boss4Stage__GetWalkAcceleration
	ldr r1, [r4, #0x98]
	sub r0, r1, r0
	str r0, [r4, #0x98]
_021718D4:
	add r0, r4, #0x300
	ldrh r0, [r0, #0x80]
	tst r0, #0x10
	beq _02171914
	ldr r0, [r4, #0x98]
	cmp r0, #0
	bge _02171904
	bl Boss4Stage__GetTurnAcceleration
	ldr r1, [r4, #0x98]
	add r0, r1, r0
	str r0, [r4, #0x98]
	b _02171914
_02171904:
	bl Boss4Stage__GetWalkAcceleration
	ldr r1, [r4, #0x98]
	add r0, r1, r0
	str r0, [r4, #0x98]
_02171914:
	ldr r5, [r4, #0x98]
	bl Boss4Stage__GetWalkTopSpeed
	rsb r0, r0, #0
	cmp r5, r0
	bge _02171934
	bl Boss4Stage__GetWalkTopSpeed
	rsb r5, r0, #0
	b _02171948
_02171934:
	bl Boss4Stage__GetWalkTopSpeed
	cmp r5, r0
	ble _02171948
	bl Boss4Stage__GetWalkTopSpeed
	mov r5, r0
_02171948:
	str r5, [r4, #0x98]
	ldmia sp!, {r3, r4, r5, pc}
_02171950:
	ldr r0, [r4, #0x98]
	cmp r0, #0
	bge _0217198C
	bl Boss4Stage__GetWalkDeceleration
	ldr r1, [r4, #0x98]
	rsb r1, r1, #0
	cmp r0, r1
	movge r0, #0
	strge r0, [r4, #0x98]
	ldmgeia sp!, {r3, r4, r5, pc}
	bl Boss4Stage__GetWalkDeceleration
	ldr r1, [r4, #0x98]
	add r0, r1, r0
	str r0, [r4, #0x98]
	ldmia sp!, {r3, r4, r5, pc}
_0217198C:
	ldmleia sp!, {r3, r4, r5, pc}
	bl Boss4Stage__GetWalkDeceleration
	ldr r1, [r4, #0x98]
	cmp r0, r1
	movge r0, #0
	strge r0, [r4, #0x98]
	ldmgeia sp!, {r3, r4, r5, pc}
	bl Boss4Stage__GetWalkDeceleration
	ldr r1, [r4, #0x98]
	sub r0, r1, r0
	str r0, [r4, #0x98]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the slower steering it has during an attack
NONMATCH_FUNC void Boss4__HandleAirControl(Boss4 *work)
{
#ifdef NON_MATCHING
if (work->input.btnDown & (PAD_KEY_LEFT | PAD_KEY_RIGHT))
{
    if (work->input.btnDown & PAD_KEY_LEFT)
        work->gameWork.objWork.velocity.x -= 0x333;

    if (work->input.btnDown & PAD_KEY_RIGHT)
        work->gameWork.objWork.velocity.x += 0x333;

    work->gameWork.objWork.velocity.x = MTM_MATH_CLIP(work->gameWork.objWork.velocity.x, -0x4000, 0x4000);
}
else if (work->gameWork.objWork.velocity.x < 0)
{
    if (-work->gameWork.objWork.velocity.x <= 0x4CC)
        work->gameWork.objWork.velocity.x = 0;
    else
        work->gameWork.objWork.velocity.x += 0x4CC;
}
else if (work->gameWork.objWork.velocity.x > 0)
{
    if (work->gameWork.objWork.velocity.x > 0x4CC)
        work->gameWork.objWork.velocity.x -= 0x4CC;
    else
        work->gameWork.objWork.velocity.x = 0;
}
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r1, [r1, #0x80]
	tst r1, #0x30
	beq _02171A2C
	tst r1, #0x20
	beq _021719E4
	ldr r1, [r0, #0x98]
	sub r1, r1, #0x33
	sub r1, r1, #0x300
	str r1, [r0, #0x98]
_021719E4:
	add r1, r0, #0x300
	ldrh r1, [r1, #0x80]
	tst r1, #0x10
	beq _02171A04
	ldr r1, [r0, #0x98]
	add r1, r1, #0x33
	add r1, r1, #0x300
	str r1, [r0, #0x98]
_02171A04:
	mov r1, #0x4000
	ldr r2, [r0, #0x98]
	rsb r1, r1, #0
	cmp r2, r1
	movlt r2, r1
	blt _02171A24
	cmp r2, #0x4000
	movgt r2, #0x4000
_02171A24:
	str r2, [r0, #0x98]
	bx lr
_02171A2C:
	ldr r3, [r0, #0x98]
	cmp r3, #0
	bge _02171A60
	ldr r1, =0x000004CC
	rsb r2, r3, #0
	cmp r2, r1
	movle r1, #0
	strle r1, [r0, #0x98]
	bxle lr
	add r1, r3, #0xcc
	add r1, r1, #0x400
	str r1, [r0, #0x98]
	bx lr
_02171A60:
	bxle lr
	ldr r1, =0x000004CC
	cmp r3, r1
	subgt r1, r3, r1
	strgt r1, [r0, #0x98]
	movle r1, #0
	strle r1, [r0, #0x98]
	bx lr
// clang-format on
#endif
}

// flies the way the buttons say
NONMATCH_FUNC void Boss4__HandleFlying(Boss4 *work)
{
#ifdef NON_MATCHING
if (work->input.btnDown & (PAD_KEY_LEFT | PAD_KEY_RIGHT))
{
    if (work->input.btnDown & PAD_KEY_LEFT)
    {
        if (work->gameWork.objWork.velocity.x > 0)
            work->gameWork.objWork.velocity.x = 0;
        else
            work->gameWork.objWork.velocity.x -= 0x800;
    }

    if (work->input.btnDown & PAD_KEY_RIGHT)
    {
        if (work->gameWork.objWork.velocity.x < 0)
            work->gameWork.objWork.velocity.x = 0;
        else
            work->gameWork.objWork.velocity.x += 0x800;
    }

    work->gameWork.objWork.velocity.x = MTM_MATH_CLIP(work->gameWork.objWork.velocity.x, -0x8000, 0x8000);
}
else
{
    work->gameWork.objWork.velocity.x = 0;
}

if (work->input.btnDown & (PAD_KEY_UP | PAD_KEY_DOWN))
{
    if (work->input.btnDown & PAD_KEY_UP)
    {
        if (work->gameWork.objWork.velocity.y > 0)
            work->gameWork.objWork.velocity.y = 0;
        else
            work->gameWork.objWork.velocity.y -= 0x800;
    }

    if (work->input.btnDown & PAD_KEY_DOWN)
    {
        if (work->gameWork.objWork.velocity.y < 0)
            work->gameWork.objWork.velocity.y = 0;
        else
            work->gameWork.objWork.velocity.y += 0x800;
    }

    work->gameWork.objWork.velocity.y = MTM_MATH_CLIP(work->gameWork.objWork.velocity.y, -0x8000, 0x8000);
}
else
{
    work->gameWork.objWork.velocity.y = 0;
}
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r1, [r1, #0x80]
	tst r1, #0x30
	beq _02171B04
	tst r1, #0x20
	beq _02171AB4
	ldr r1, [r0, #0x98]
	cmp r1, #0
	movgt r1, #0
	strgt r1, [r0, #0x98]
	suble r1, r1, #0x800
	strle r1, [r0, #0x98]
_02171AB4:
	add r1, r0, #0x300
	ldrh r1, [r1, #0x80]
	tst r1, #0x10
	beq _02171ADC
	ldr r1, [r0, #0x98]
	cmp r1, #0
	movlt r1, #0
	strlt r1, [r0, #0x98]
	addge r1, r1, #0x800
	strge r1, [r0, #0x98]
_02171ADC:
	mov r1, #0x8000
	ldr r2, [r0, #0x98]
	rsb r1, r1, #0
	cmp r2, r1
	movlt r2, r1
	blt _02171AFC
	cmp r2, #0x8000
	movgt r2, #0x8000
_02171AFC:
	str r2, [r0, #0x98]
	b _02171B0C
_02171B04:
	mov r1, #0
	str r1, [r0, #0x98]
_02171B0C:
	add r1, r0, #0x300
	ldrh r1, [r1, #0x80]
	tst r1, #0xc0
	beq _02171B8C
	tst r1, #0x40
	beq _02171B3C
	ldr r1, [r0, #0x9c]
	cmp r1, #0
	movgt r1, #0
	strgt r1, [r0, #0x9c]
	suble r1, r1, #0x800
	strle r1, [r0, #0x9c]
_02171B3C:
	add r1, r0, #0x300
	ldrh r1, [r1, #0x80]
	tst r1, #0x80
	beq _02171B64
	ldr r1, [r0, #0x9c]
	cmp r1, #0
	movlt r1, #0
	strlt r1, [r0, #0x9c]
	addge r1, r1, #0x800
	strge r1, [r0, #0x9c]
_02171B64:
	mov r1, #0x8000
	ldr r2, [r0, #0x9c]
	rsb r1, r1, #0
	cmp r2, r1
	movlt r2, r1
	blt _02171B84
	cmp r2, #0x8000
	movgt r2, #0x8000
_02171B84:
	str r2, [r0, #0x9c]
	bx lr
_02171B8C:
	mov r1, #0
	str r1, [r0, #0x9c]
	bx lr
// clang-format on
#endif
}

// jumps, if on the floor and A was just pressed
NONMATCH_FUNC BOOL Boss4__CheckJump(Boss4 *work)
{
#ifdef NON_MATCHING
if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) && (work->input.btnPress & PAD_BUTTON_A))
{
    Boss4__Action_Jump(work);
    return TRUE;
}

return FALSE;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x1c]
	tst r1, #1
	beq _02171BC4
	add r1, r0, #0x300
	ldrh r1, [r1, #0x84]
	tst r1, #1
	beq _02171BC4
	bl Boss4__Action_Jump
	mov r0, #1
	ldmia sp!, {r3, pc}
_02171BC4:
	mov r0, #0
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// falls, if it left the floor
NONMATCH_FUNC BOOL Boss4__CheckFall(Boss4 *work)
{
#ifdef NON_MATCHING
if (!(work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) && work->action != BOSS4_ACTION_AIR)
{
    Boss4__Action_Fall(work);
    return TRUE;
}

return FALSE;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x1c]
	tst r1, #1
	bne _02171BF4
	ldr r1, [r0, #0x7e8]
	cmp r1, #4
	beq _02171BF4
	bl Boss4__Action_Fall
	mov r0, #1
	ldmia sp!, {r3, pc}
_02171BF4:
	mov r0, #0
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// drops through the deck, with down and A, if standing on the ship high enough
NONMATCH_FUNC BOOL Boss4__CheckDropDown(Boss4 *work)
{
#ifdef NON_MATCHING
if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) && work->gameWork.objWork.rideObj == &work->stage->ship->gameWork.objWork
    && work->gameWork.objWork.position.y < 0x300000 && (work->input.btnPress & PAD_BUTTON_A) && (work->input.btnDown & PAD_KEY_DOWN))
{
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_ALLOW_TOP_SOLID;
    work->gameWork.objWork.position.y += 0x20000;
    Boss4__Action_Fall(work);
    return TRUE;
}

return FALSE;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r3, [r0, #0x1c]
	tst r3, #1
	beq _02171C68
	ldr r2, [r0, #0x37c]
	ldr r1, [r0, #0x114]
	ldr r2, [r2, #0x384]
	cmp r2, r1
	bne _02171C68
	ldr r1, [r0, #0x48]
	cmp r1, #0x300000
	bge _02171C68
	add r1, r0, #0x300
	ldrh r2, [r1, #0x84]
	tst r2, #1
	beq _02171C68
	ldrh r1, [r1, #0x80]
	tst r1, #0x80
	beq _02171C68
	orr r1, r3, #0x20
	str r1, [r0, #0x1c]
	ldr r1, [r0, #0x48]
	add r1, r1, #0x20000
	str r1, [r0, #0x48]
	bl Boss4__Action_Fall
	mov r0, #1
	ldmia sp!, {r3, pc}
_02171C68:
	mov r0, #0
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// attacks with B: down, up or plain
NONMATCH_FUNC BOOL Boss4__CheckAttack(Boss4 *work)
{
#ifdef NON_MATCHING
if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) && (work->input.btnPress & PAD_BUTTON_B))
{
    if ((work->input.btnDown & (PAD_BUTTON_B | PAD_KEY_DOWN)) == (PAD_BUTTON_B | PAD_KEY_DOWN))
        Boss4__Action_FireBalls(work);
    else if ((work->input.btnDown & (PAD_BUTTON_B | PAD_KEY_UP)) == (PAD_BUTTON_B | PAD_KEY_UP))
        Boss4__Action_FireColumn(work);
    else
        Boss4__Action_Slash(work);

    return TRUE;
}

return FALSE;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x1c]
	tst r1, #1
	beq _02171CC8
	add r1, r0, #0x300
	ldrh r2, [r1, #0x84]
	tst r2, #2
	beq _02171CC8
	ldrh r2, [r1, #0x80]
	and r1, r2, #0x82
	cmp r1, #0x82
	bne _02171CA8
	bl Boss4__Action_FireBalls
	b _02171CC0
_02171CA8:
	and r1, r2, #0x42
	cmp r1, #0x42
	bne _02171CBC
	bl Boss4__Action_FireColumn
	b _02171CC0
_02171CBC:
	bl Boss4__Action_Slash
_02171CC0:
	mov r0, #1
	ldmia sp!, {r3, pc}
_02171CC8:
	mov r0, #0
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// the big jump: up and A
NONMATCH_FUNC BOOL Boss4__CheckLeap(Boss4 *work)
{
#ifdef NON_MATCHING
if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) && (work->input.btnPress & PAD_BUTTON_A) && (work->input.btnDown & PAD_KEY_UP))
{
    Boss4__Action_Leap(work);
    return TRUE;
}

return FALSE;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x1c]
	tst r1, #1
	beq _02171D08
	add r1, r0, #0x300
	ldrh r2, [r1, #0x84]
	tst r2, #1
	beq _02171D08
	ldrh r1, [r1, #0x80]
	tst r1, #0x40
	beq _02171D08
	bl Boss4__Action_Leap
	mov r0, #1
	ldmia sp!, {r3, pc}
_02171D08:
	mov r0, #0
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// celebrates, with SELECT
NONMATCH_FUNC BOOL Boss4__CheckTaunt(Boss4 *work)
{
#ifdef NON_MATCHING
if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) && (work->input.btnPress & PAD_BUTTON_SELECT))
{
    Boss4__Action_Taunt(work);
    return TRUE;
}

return FALSE;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x1c]
	tst r1, #1
	beq _02171D3C
	add r1, r0, #0x300
	ldrh r1, [r1, #0x84]
	tst r1, #4
	beq _02171D3C
	bl Boss4__Action_Taunt
	mov r0, #1
	ldmia sp!, {r3, pc}
_02171D3C:
	mov r0, #0
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// the entrance: waits to land
NONMATCH_FUNC void Boss4__Action_Appear(Boss4 *work)
{
#ifdef NON_MATCHING
work->action    = BOSS4_ACTION_APPEAR;
work->bossState = Boss4__State_Appear;
#else
    // clang-format off
	mov r2, #0
	ldr r1, =Boss4__State_Appear
	str r2, [r0, #0x7e8]
	str r1, [r0, #0x7e4]
	bx lr
// clang-format on
#endif
}

// back on its feet: the colliders and both screens' cameras as for the fight
NONMATCH_FUNC void Boss4__Action_Idle(Boss4 *work)
{
#ifdef NON_MATCHING
work->action = BOSS4_ACTION_IDLE;
work->gameWork.objWork.moveFlag = (work->gameWork.objWork.moveFlag | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY) & ~STAGE_TASK_MOVE_FLAG_IS_FALLING;

if (work->hitsToStagger <= 0)
    work->hitsToStagger = Boss4Stage__GetHitsToStagger(work->stage);

if (work->stage->core->action != BOSS4CORE_ACTION_ATTACHED)
    Boss4__EnableCoreBox(work);
else
    Boss4__DisableCoreBox(work);

Boss4__SetBodyBox(work);
Boss4__DisableWeaponBox(work);
work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS;

BossArena__SetAmplitudeXZTarget(BossArena__GetCamera(1), 0xC8000);
BossArenaCamera *camera = BossArena__GetCamera(1);
BossArena__SetTracker1TargetPos(camera, 0, TaskGetWork(sStageTask, Boss4Stage)->groundHeight + 0x190000, 0);
BossArena__SetAmplitudeXZTarget(BossArena__GetCamera(2), 0xC8000);
camera = BossArena__GetCamera(2);
BossArena__SetTracker1TargetPos(camera, 0, TaskGetWork(sStageTask, Boss4Stage)->groundHeight + 0x50000, 0);

Boss4__SetAnimation(work, BOSS4_ANIM_IDLE, TRUE);
work->bossState = Boss4__State_Idle;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	mov r0, #1
	str r0, [r4, #0x7e8]
	ldr r1, [r4, #0x1c]
	add r0, r4, #0x300
	orr r1, r1, #0x80
	bic r1, r1, #0x10
	str r1, [r4, #0x1c]
	ldrsh r0, [r0, #0xd2]
	cmp r0, #0
	bgt _02171D9C
	ldr r0, [r4, #0x37c]
	bl Boss4Stage__GetHitsToStagger
	add r1, r4, #0x300
	strh r0, [r1, #0xd2]
_02171D9C:
	ldr r0, [r4, #0x37c]
	ldr r0, [r0, #0x380]
	ldr r0, [r0, #0x790]
	cmp r0, #0
	mov r0, r4
	beq _02171DBC
	bl Boss4__EnableCoreBox
	b _02171DC0
_02171DBC:
	bl Boss4__DisableCoreBox
_02171DC0:
	mov r0, r4
	bl Boss4__SetBodyBox
	mov r0, r4
	bl Boss4__DisableWeaponBox
	ldr r1, [r4, #0x1c]
	mov r0, #1
	bic r1, r1, #0x200
	str r1, [r4, #0x1c]
	bl BossArena__GetCamera
	mov r1, #0xc8000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, #1
	bl BossArena__GetCamera
	mov r5, r0
	ldr r0, =sFireBallCounter
	ldr r0, [r0, #4]
	bl GetTaskWork_
	mov r1, r0
	mov r0, r5
	ldr r2, [r1, #0x398]
	mov r1, #0
	add r2, r2, #0x190000
	mov r3, r1
	bl BossArena__SetTracker1TargetPos
	mov r0, #2
	bl BossArena__GetCamera
	mov r1, #0xc8000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, #2
	bl BossArena__GetCamera
	mov r5, r0
	ldr r0, =sFireBallCounter
	ldr r0, [r0, #4]
	bl GetTaskWork_
	mov r1, r0
	mov r0, r5
	ldr r2, [r1, #0x398]
	mov r1, #0
	add r2, r2, #0x50000
	mov r3, r1
	bl BossArena__SetTracker1TargetPos
	mov r0, r4
	mov r1, #0
	mov r2, #1
	bl Boss4__SetAnimation
	ldr r0, =Boss4__State_Idle
	str r0, [r4, #0x7e4]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// turns round
NONMATCH_FUNC void Boss4__Action_Turn(Boss4 *work)
{
#ifdef NON_MATCHING
work->action = BOSS4_ACTION_TURN;
Boss4__SetAnimation(work, BOSS4_ANIM_TURN, FALSE);
work->bossState = Boss4__State_Turn;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r3, #2
	mov r1, #7
	mov r2, #0
	str r3, [r4, #0x7e8]
	bl Boss4__SetAnimation
	ldr r0, =Boss4__State_Turn
	str r0, [r4, #0x7e4]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// walks
NONMATCH_FUNC void Boss4__Action_Walk(Boss4 *work)
{
#ifdef NON_MATCHING
work->action    = BOSS4_ACTION_WALK;
work->bossState = Boss4__State_Walk;
#else
    // clang-format off
	mov r2, #3
	ldr r1, =Boss4__State_Walk
	str r2, [r0, #0x7e8]
	str r1, [r0, #0x7e4]
	bx lr
// clang-format on
#endif
}

// jumps
NONMATCH_FUNC void Boss4__Action_Jump(Boss4 *work)
{
#ifdef NON_MATCHING
work->action    = BOSS4_ACTION_AIR;
work->bossState = Boss4__State_Air;
#else
    // clang-format off
	mov r2, #4
	ldr r1, =Boss4__State_Air
	str r2, [r0, #0x7e8]
	str r1, [r0, #0x7e4]
	bx lr
// clang-format on
#endif
}

// falls
NONMATCH_FUNC void Boss4__Action_Fall(Boss4 *work)
{
#ifdef NON_MATCHING
work->action = BOSS4_ACTION_AIR;
Boss4__SetAnimation(work, BOSS4_ANIM_JUMP_APEX, FALSE);
work->bossState = Boss4__State_Air;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r3, #4
	mov r1, #0xf
	mov r2, #0
	str r3, [r4, #0x7e8]
	bl Boss4__SetAnimation
	ldr r0, =Boss4__State_Air
	str r0, [r4, #0x7e4]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the first swing of the sword
NONMATCH_FUNC void Boss4__Action_Slash(Boss4 *work)
{
#ifdef NON_MATCHING
work->action                      = BOSS4_ACTION_SLASH;
work->gameWork.objWork.velocity.x = 0;
work->bossState                   = Boss4__State_Slash;
#else
    // clang-format off
	mov r1, #5
	str r1, [r0, #0x7e8]
	mov r2, #0
	ldr r1, =Boss4__State_Slash
	str r2, [r0, #0x98]
	str r1, [r0, #0x7e4]
	bx lr
// clang-format on
#endif
}

// the kick that follows it
NONMATCH_FUNC void Boss4__Action_Kick(Boss4 *work)
{
#ifdef NON_MATCHING
work->action    = BOSS4_ACTION_KICK;
work->bossState = Boss4__State_Kick;
#else
    // clang-format off
	mov r2, #6
	ldr r1, =Boss4__State_Kick
	str r2, [r0, #0x7e8]
	str r1, [r0, #0x7e4]
	bx lr
// clang-format on
#endif
}

// the third blow
NONMATCH_FUNC void Boss4__Action_Finisher(Boss4 *work)
{
#ifdef NON_MATCHING
work->action    = BOSS4_ACTION_FINISHER;
work->bossState = Boss4__State_Finisher;
#else
    // clang-format off
	mov r2, #7
	ldr r1, =Boss4__State_Finisher
	str r2, [r0, #0x7e8]
	str r1, [r0, #0x7e4]
	bx lr
// clang-format on
#endif
}

// throws fire balls
NONMATCH_FUNC void Boss4__Action_FireBalls(Boss4 *work)
{
#ifdef NON_MATCHING
work->action                      = BOSS4_ACTION_FIREBALLS;
work->gameWork.objWork.velocity.x = 0;
work->bossState                   = Boss4__State_FireBalls;
work->gameWork.objWork.userWork   = 0;
#else
    // clang-format off
	mov r1, #8
	str r1, [r0, #0x7e8]
	mov r2, #0
	ldr r1, =Boss4__State_FireBalls
	str r2, [r0, #0x98]
	str r1, [r0, #0x7e4]
	str r2, [r0, #0x28]
	bx lr
// clang-format on
#endif
}

// raises a column of fire
NONMATCH_FUNC void Boss4__Action_FireColumn(Boss4 *work)
{
#ifdef NON_MATCHING
work->action                      = BOSS4_ACTION_FIRECOLUMN;
work->gameWork.objWork.velocity.x = 0;
work->bossState                   = Boss4__State_FireColumn;
#else
    // clang-format off
	mov r1, #9
	str r1, [r0, #0x7e8]
	mov r2, #0
	ldr r1, =Boss4__State_FireColumn
	str r2, [r0, #0x98]
	str r1, [r0, #0x7e4]
	bx lr
// clang-format on
#endif
}

// comes apart and lets the core out
NONMATCH_FUNC void Boss4__Action_BreakApart(Boss4 *work)
{
#ifdef NON_MATCHING
Boss4__DisableBodyBox(work);
work->action                      = BOSS4_ACTION_BREAKAPART;
work->gameWork.objWork.velocity.x = 0;
work->bossState                   = Boss4__State_BreakApart;
Boss4__DisableCoreBox(work);
Boss4__DisableWeaponBox(work);
Boss4__SetPirateBox(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss4__DisableBodyBox
	mov r0, #0xa
	str r0, [r4, #0x7e8]
	mov r0, #0
	ldr r1, =Boss4__State_BreakApart
	str r0, [r4, #0x98]
	mov r0, r4
	str r1, [r4, #0x7e4]
	bl Boss4__DisableCoreBox
	mov r0, r4
	bl Boss4__DisableWeaponBox
	mov r0, r4
	bl Boss4__SetPirateBox
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// puts itself together
NONMATCH_FUNC void Boss4__Action_Reassemble(Boss4 *work)
{
#ifdef NON_MATCHING
work->action = BOSS4_ACTION_REASSEMBLE;
work->gameWork.objWork.moveFlag = (work->gameWork.objWork.moveFlag | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY) & ~STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS;
work->gameWork.objWork.velocity.x = 0;
Boss4__DisableCoreBox(work);
Boss4__DisableWeaponBox(work);
Boss4__SetPirateBox(work);
work->bossState = Boss4__State_Reassemble;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xb
	str r1, [r4, #0x7e8]
	ldr r2, [r4, #0x1c]
	mov r1, #0
	orr r2, r2, #0x80
	bic r2, r2, #0x200
	str r2, [r4, #0x1c]
	str r1, [r4, #0x98]
	bl Boss4__DisableCoreBox
	mov r0, r4
	bl Boss4__DisableWeaponBox
	mov r0, r4
	bl Boss4__SetPirateBox
	ldr r0, =Boss4__State_Reassemble
	str r0, [r4, #0x7e4]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// floats about in pieces, without gravity
NONMATCH_FUNC void Boss4__Action_Pieces(Boss4 *work)
{
#ifdef NON_MATCHING
work->action = BOSS4_ACTION_PIECES;
work->gameWork.objWork.moveFlag = (work->gameWork.objWork.moveFlag & ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY) | STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS;
Boss4__DisableCoreBox(work);
Boss4__SetPiecesBox(work);
Boss4__DisableBodyBox(work);
work->gameWork.objWork.userTimer = 0;
work->bossState                  = Boss4__State_Pieces;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xc
	str r1, [r4, #0x7e8]
	ldr r1, [r4, #0x1c]
	bic r1, r1, #0x80
	orr r1, r1, #0x210
	str r1, [r4, #0x1c]
	bl Boss4__DisableCoreBox
	mov r0, r4
	bl Boss4__SetPiecesBox
	mov r0, r4
	bl Boss4__DisableBodyBox
	mov r1, #0
	ldr r0, =Boss4__State_Pieces
	str r1, [r4, #0x2c]
	str r0, [r4, #0x7e4]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the big jump
NONMATCH_FUNC void Boss4__Action_Leap(Boss4 *work)
{
#ifdef NON_MATCHING
work->action    = BOSS4_ACTION_LEAP;
work->bossState = Boss4__State_Leap;
#else
    // clang-format off
	mov r2, #0xd
	ldr r1, =Boss4__State_Leap
	str r2, [r0, #0x7e8]
	str r1, [r0, #0x7e4]
	bx lr
// clang-format on
#endif
}

// knocked back after too many hits, for the time given
NONMATCH_FUNC void Boss4__Action_Daze(Boss4 *work, u16 time)
{
#ifdef NON_MATCHING
work->action                      = BOSS4_ACTION_DAZE;
work->bossState                   = Boss4__State_Daze;
work->gameWork.objWork.velocity.x = 0;
work->gameWork.objWork.velocity.y = 0;
work->gameWork.objWork.userTimer  = time;
Boss4__DisableCoreBox(work);
Boss4__DisableWeaponBox(work);
Boss4__DisableBodyBox(work);
work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r3, #0xe
	ldr r2, =Boss4__State_Daze
	str r3, [r4, #0x7e8]
	str r2, [r4, #0x7e4]
	mov r2, #0
	str r2, [r4, #0x98]
	str r2, [r4, #0x9c]
	str r1, [r4, #0x2c]
	bl Boss4__DisableCoreBox
	mov r0, r4
	bl Boss4__DisableWeaponBox
	mov r0, r4
	bl Boss4__DisableBodyBox
	ldr r0, [r4, #0x1c]
	bic r0, r0, #0x200
	str r0, [r4, #0x1c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// gets up from the daze
NONMATCH_FUNC void Boss4__Action_Recover(Boss4 *work)
{
#ifdef NON_MATCHING
work->action                      = BOSS4_ACTION_RECOVER;
work->bossState                   = Boss4__State_Recover;
work->gameWork.objWork.velocity.x = 0;
work->gameWork.objWork.velocity.y = 0;
Boss4__DisableCoreBox(work);
Boss4__DisableWeaponBox(work);
Boss4__DisableBodyBox(work);
work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r2, #0xf
	ldr r1, =Boss4__State_Recover
	str r2, [r4, #0x7e8]
	str r1, [r4, #0x7e4]
	mov r1, #0
	str r1, [r4, #0x98]
	str r1, [r4, #0x9c]
	bl Boss4__DisableCoreBox
	mov r0, r4
	bl Boss4__DisableWeaponBox
	mov r0, r4
	bl Boss4__DisableBodyBox
	ldr r0, [r4, #0x1c]
	bic r0, r0, #0x200
	str r0, [r4, #0x1c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// taunts
NONMATCH_FUNC void Boss4__Action_Taunt(Boss4 *work)
{
#ifdef NON_MATCHING
work->action                      = BOSS4_ACTION_TAUNT;
work->bossState                   = Boss4__State_Taunt;
work->gameWork.objWork.velocity.x = 0;
work->gameWork.objWork.velocity.y = 0;
#else
    // clang-format off
	mov r2, #0x10
	ldr r1, =Boss4__State_Taunt
	str r2, [r0, #0x7e8]
	str r1, [r0, #0x7e4]
	mov r1, #0
	str r1, [r0, #0x98]
	str r1, [r0, #0x9c]
	bx lr
// clang-format on
#endif
}

// defeated: stands still where it is
NONMATCH_FUNC void Boss4__Action_Defeated(Boss4 *work)
{
#ifdef NON_MATCHING
work->action                        = BOSS4_ACTION_DEFEATED;
work->bossState                     = Boss4__State_Defeated;
work->gameWork.objWork.velocity.x   = 0;
work->gameWork.objWork.velocity.y   = 0;
work->aniBody.ani.speedMultiplier   = 0;
work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
Boss4__DisableCoreBox(work);
Boss4__DisableWeaponBox(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r2, #0x11
	ldr r1, =Boss4__State_Defeated
	str r2, [r4, #0x7e8]
	str r1, [r4, #0x7e4]
	mov r1, #0
	str r1, [r4, #0x98]
	str r1, [r4, #0x9c]
	str r1, [r4, #0x720]
	ldr r1, [r4, #0x1c]
	bic r1, r1, #0x80
	str r1, [r4, #0x1c]
	bl Boss4__DisableCoreBox
	mov r0, r4
	bl Boss4__DisableWeaponBox
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// action 0: stands up once it has landed
NONMATCH_FUNC void Boss4__State_Appear(Boss4 *work)
{
#ifdef NON_MATCHING
if (work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR)
    Boss4__Action_Idle(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x1c]
	tst r1, #1
	ldmeqia sp!, {r3, pc}
	bl Boss4__Action_Idle
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// action 1: idle, the first thing its buttons ask for wins
NONMATCH_FUNC void Boss4__State_Idle(Boss4 *work)
{
#ifdef NON_MATCHING
Boss4__HandleWalking(work);

if (Boss4__CheckFall(work))
    return;
if (Boss4__CheckDropDown(work))
    return;
if (Boss4__CheckTaunt(work))
    return;
if (Boss4__CheckLeap(work))
    return;
if (Boss4__CheckJump(work))
    return;
if (Boss4__CheckAttack(work))
    return;

if (work->input.btnPress & PAD_BUTTON_R)
{
    Boss4__Action_BreakApart(work);
    return;
}

if (work->input.btnDown & (PAD_KEY_LEFT | PAD_KEY_RIGHT))
{
    if ((Boss4__IsFacingLeft(work) && (work->input.btnDown & PAD_KEY_RIGHT)) || (!Boss4__IsFacingLeft(work) && (work->input.btnDown & PAD_KEY_LEFT)))
        Boss4__Action_Turn(work);
    else
        Boss4__Action_Walk(work);
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss4__HandleWalking
	mov r0, r4
	bl Boss4__CheckFall
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__CheckDropDown
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__CheckTaunt
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__CheckLeap
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__CheckJump
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__CheckAttack
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	add r0, r4, #0x300
	ldrh r1, [r0, #0x84]
	tst r1, #0x100
	beq _02172240
	mov r0, r4
	bl Boss4__Action_BreakApart
	ldmia sp!, {r4, pc}
_02172240:
	ldrh r0, [r0, #0x80]
	tst r0, #0x30
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__IsFacingLeft
	cmp r0, #0
	beq _0217226C
	add r0, r4, #0x300
	ldrh r0, [r0, #0x80]
	tst r0, #0x10
	bne _0217228C
_0217226C:
	mov r0, r4
	bl Boss4__IsFacingLeft
	cmp r0, #0
	bne _02172298
	add r0, r4, #0x300
	ldrh r0, [r0, #0x80]
	tst r0, #0x20
	beq _02172298
_0217228C:
	mov r0, r4
	bl Boss4__Action_Turn
	ldmia sp!, {r4, pc}
_02172298:
	mov r0, r4
	bl Boss4__Action_Walk
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// action 2: turning round; it faces the other way when the turn ends or is cut short
NONMATCH_FUNC void Boss4__State_Turn(Boss4 *work)
{
#ifdef NON_MATCHING
Boss4__HandleWalking(work);

if (Boss4__CheckFall(work))
{
    work->gameWork.objWork.displayFlag ^= DISPLAY_FLAG_FLIP_X;
    return;
}

if (Boss4__CheckLeap(work))
{
    work->gameWork.objWork.displayFlag ^= DISPLAY_FLAG_FLIP_X;
    return;
}

if (Boss4__CheckJump(work))
{
    work->gameWork.objWork.displayFlag ^= DISPLAY_FLAG_FLIP_X;
    return;
}

if (Boss4__CheckAttack(work))
{
    work->gameWork.objWork.displayFlag ^= DISPLAY_FLAG_FLIP_X;
    return;
}

if (Boss4__IsAnimationFinished(work))
{
    work->gameWork.objWork.displayFlag ^= DISPLAY_FLAG_FLIP_X;
    Boss4__Action_Idle(work);
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss4__HandleWalking
	mov r0, r4
	bl Boss4__CheckFall
	cmp r0, #0
	beq _021722D0
	ldr r0, [r4, #0x20]
	eor r0, r0, #1
	str r0, [r4, #0x20]
	ldmia sp!, {r4, pc}
_021722D0:
	mov r0, r4
	bl Boss4__CheckLeap
	cmp r0, #0
	beq _021722F0
	ldr r0, [r4, #0x20]
	eor r0, r0, #1
	str r0, [r4, #0x20]
	ldmia sp!, {r4, pc}
_021722F0:
	mov r0, r4
	bl Boss4__CheckJump
	cmp r0, #0
	beq _02172310
	ldr r0, [r4, #0x20]
	eor r0, r0, #1
	str r0, [r4, #0x20]
	ldmia sp!, {r4, pc}
_02172310:
	mov r0, r4
	bl Boss4__CheckAttack
	cmp r0, #0
	beq _02172330
	ldr r0, [r4, #0x20]
	eor r0, r0, #1
	str r0, [r4, #0x20]
	ldmia sp!, {r4, pc}
_02172330:
	mov r0, r4
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, [r4, #0x20]
	mov r0, r4
	eor r1, r1, #1
	str r1, [r4, #0x20]
	bl Boss4__Action_Idle
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// action 3: walking
NONMATCH_FUNC void Boss4__State_Walk(Boss4 *work)
{
#ifdef NON_MATCHING
Boss4__HandleWalking(work);

if (Boss4__CheckFall(work))
    return;
if (Boss4__CheckDropDown(work))
    return;
if (Boss4__CheckLeap(work))
    return;
if (Boss4__CheckJump(work))
    return;
if (Boss4__CheckAttack(work))
    return;

if (work->input.btnDown & (PAD_KEY_LEFT | PAD_KEY_RIGHT))
{
    if (((work->input.btnDown & PAD_KEY_LEFT) && !Boss4__IsFacingLeft(work)) || ((work->input.btnDown & PAD_KEY_RIGHT) && Boss4__IsFacingLeft(work)))
    {
        Boss4__State_Turn(work);
    }
    else
    {
        switch (work->animID)
        {
            case BOSS4_ANIM_WALK:
                break;

            case BOSS4_ANIM_WALK_START:
            case BOSS4_ANIM_WALK_6:
                if (Boss4__IsAnimationFinished(work))
                    Boss4__SetAnimation(work, BOSS4_ANIM_WALK, TRUE);
                break;

            default:
                Boss4__SetAnimation(work, BOSS4_ANIM_WALK_START, TRUE);
                break;
        }
    }
}
else
{
    Boss4__Action_Idle(work);
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss4__HandleWalking
	mov r0, r4
	bl Boss4__CheckFall
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__CheckDropDown
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__CheckLeap
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__CheckJump
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__CheckAttack
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	add r0, r4, #0x300
	ldrh r0, [r0, #0x80]
	tst r0, #0x30
	beq _0217245C
	tst r0, #0x20
	beq _021723DC
	mov r0, r4
	bl Boss4__IsFacingLeft
	cmp r0, #0
	beq _021723FC
_021723DC:
	add r0, r4, #0x300
	ldrh r0, [r0, #0x80]
	tst r0, #0x10
	beq _02172408
	mov r0, r4
	bl Boss4__IsFacingLeft
	cmp r0, #0
	beq _02172408
_021723FC:
	mov r0, r4
	bl Boss4__State_Turn
	ldmia sp!, {r4, pc}
_02172408:
	ldr r0, [r4, #0x784]
	cmp r0, #4
	beq _02172438
	cmp r0, #5
	ldmeqia sp!, {r4, pc}
	cmp r0, #6
	beq _02172438
	mov r0, r4
	mov r1, #4
	mov r2, #1
	bl Boss4__SetAnimation
	ldmia sp!, {r4, pc}
_02172438:
	mov r0, r4
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	mov r1, #5
	mov r2, #1
	bl Boss4__SetAnimation
	ldmia sp!, {r4, pc}
_0217245C:
	mov r0, r4
	bl Boss4__Action_Idle
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// a sound of the boss, heard from where it is
RUSH_INLINE void Boss4__PlaySfx(Boss4 *work, s32 handle, enum SND_ZONE_SEQARC_GAME_SE sfxID)
{
    PlayHandleStageSfx(work->sndHandles[handle], sfxID);
    DisableSpatialVolume();
    ProcessSpatialVoiceClip(work->sndHandles[handle], &work->gameWork.objWork.position);
    EnableSpatialVolume();
}

// both screens' cameras, at their heights over the deck
RUSH_INLINE void Boss4__SetCameras(fx32 amplitude, fx32 height1, fx32 height2)
{
    BossArena__SetAmplitudeXZTarget(BossArena__GetCamera(1), amplitude);
    BossArenaCamera *camera = BossArena__GetCamera(1);
    BossArena__SetTracker1TargetPos(camera, 0, TaskGetWork(sStageTask, Boss4Stage)->groundHeight + height1, 0);
    BossArena__SetAmplitudeXZTarget(BossArena__GetCamera(2), amplitude);
    camera = BossArena__GetCamera(2);
    BossArena__SetTracker1TargetPos(camera, 0, TaskGetWork(sStageTask, Boss4Stage)->groundHeight + height2, 0);
}

// slows a walking boss down to a stop
RUSH_INLINE void Boss4__ApplyFriction(Boss4 *work)
{
    if (work->gameWork.objWork.velocity.x < 0)
    {
        if (Boss4Stage__GetWalkDeceleration() >= -work->gameWork.objWork.velocity.x)
            work->gameWork.objWork.velocity.x = 0;
        else
            work->gameWork.objWork.velocity.x += Boss4Stage__GetWalkDeceleration();
    }
    else if (work->gameWork.objWork.velocity.x > 0)
    {
        if (Boss4Stage__GetWalkDeceleration() >= work->gameWork.objWork.velocity.x)
            work->gameWork.objWork.velocity.x = 0;
        else
            work->gameWork.objWork.velocity.x -= Boss4Stage__GetWalkDeceleration();
    }
}

// action 4: the jump (crouch, rise, turn over, fall, land) and the fall that starts half way
NONMATCH_FUNC void Boss4__State_Air(Boss4 *work)
{
#ifdef NON_MATCHING
Boss4__HandleAirControl(work);

switch (work->animID)
{
    case BOSS4_ANIM_JUMP_CROUCH:
        work->gameWork.objWork.velocity.x = 0;
        if (Boss4__IsAnimationFinished(work))
        {
            Boss4__SetAnimation(work, BOSS4_ANIM_JUMP_RISE, TRUE);
            work->gameWork.objWork.userWork   = 0;
            work->gameWork.objWork.userTimer  = 0;
            work->gameWork.objWork.velocity.y = -0x8000;
            work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING;
            Boss4__PlaySfx(work, 1, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_Z4_JUMP);
        }
        break;

    case BOSS4_ANIM_JUMP_RISE:
        // the longer A is held, the longer it keeps rising
        if (work->gameWork.objWork.userWork == 0 && (work->input.btnDown & PAD_BUTTON_A))
        {
            if (work->gameWork.objWork.userTimer++ < 20)
                work->gameWork.objWork.velocity.y = -0x8000;
        }
        else
        {
            if (work->gameWork.objWork.velocity.y < -0x1000)
                work->gameWork.objWork.velocity.y += 0xCC;
            work->gameWork.objWork.userWork = 1;
        }

        if (work->gameWork.objWork.velocity.y >= 0)
            Boss4__SetAnimation(work, BOSS4_ANIM_JUMP_APEX, FALSE);
        break;

    case BOSS4_ANIM_JUMP_APEX:
        if (Boss4__IsAnimationFinished(work))
            Boss4__SetAnimation(work, BOSS4_ANIM_JUMP_FALL, FALSE);
        break;

    case BOSS4_ANIM_JUMP_FALL:
        if (work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR)
        {
            work->gameWork.objWork.userFlag = 0;
            Boss4__SetAnimation(work, BOSS4_ANIM_JUMP_LAND, FALSE);
            work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_IS_FALLING;
            Boss4__PlaySfx(work, 1, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_Z4_LAND);
        }
        break;

    case BOSS4_ANIM_JUMP_LAND:
        work->gameWork.objWork.velocity.x = 0;
        ShakeScreenCycle(0x2000, 0x1800, 0x111);
        if (Boss4__IsAnimationFinished(work))
        {
            Boss4__EnableCoreBox(work);
            Boss4__Action_Idle(work);
        }
        break;

    default:
        Boss4__SetAnimation(work, BOSS4_ANIM_JUMP_CROUCH, FALSE);
        break;
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	bl Boss4__HandleAirControl
	ldr r0, [r4, #0x784]
	sub r0, r0, #0xd
	cmp r0, #4
	addls pc, pc, r0, lsl #2
	b _021724A0
_0217248C:
	b _021724B8
	b _02172540
	b _021725C8
	b _021725F4
	b _02172664
_021724A0:
	mov r0, r4
	mov r1, #0xd
	mov r2, #0
	bl Boss4__SetAnimation
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_021724B8:
	mov r1, #0
	mov r0, r4
	str r1, [r4, #0x98]
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0xe
	mov r2, #1
	bl Boss4__SetAnimation
	mov r3, #0
	str r3, [r4, #0x28]
	str r3, [r4, #0x2c]
	sub r0, r3, #0x8000
	str r0, [r4, #0x9c]
	ldr r2, [r4, #0x1c]
	mov r0, #0xb1
	orr r2, r2, #0x10
	str r2, [r4, #0x1c]
	str r3, [sp]
	sub r1, r0, #0xb2
	str r0, [sp, #4]
	ldr r0, [r4, #0x78c]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r4, #0x78c]
	add r1, r4, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02172540:
	ldr r0, [r4, #0x28]
	cmp r0, #0
	bne _02172580
	add r0, r4, #0x300
	ldrh r0, [r0, #0x80]
	tst r0, #1
	beq _02172580
	ldr r1, [r4, #0x2c]
	add r0, r1, #1
	str r0, [r4, #0x2c]
	cmp r1, #0x14
	bge _021725A0
	mov r0, #0x8000
	rsb r0, r0, #0
	str r0, [r4, #0x9c]
	b _021725A0
_02172580:
	mov r0, #0x1000
	ldr r1, [r4, #0x9c]
	rsb r0, r0, #0
	cmp r1, r0
	addlt r0, r1, #0xcc
	strlt r0, [r4, #0x9c]
	mov r0, #1
	str r0, [r4, #0x28]
_021725A0:
	ldr r0, [r4, #0x9c]
	cmp r0, #0
	addlt sp, sp, #8
	ldmltia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0xf
	mov r2, #0
	bl Boss4__SetAnimation
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_021725C8:
	mov r0, r4
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0x10
	mov r2, #0
	bl Boss4__SetAnimation
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_021725F4:
	ldr r0, [r4, #0x1c]
	tst r0, #1
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r2, #0
	mov r0, r4
	str r2, [r4, #0x24]
	mov r1, #0x11
	bl Boss4__SetAnimation
	ldr r2, [r4, #0x1c]
	mov r0, #0xb4
	bic r2, r2, #0x10
	str r2, [r4, #0x1c]
	mov r2, #0
	str r2, [sp]
	sub r1, r0, #0xb5
	str r0, [sp, #4]
	ldr r0, [r4, #0x78c]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r4, #0x78c]
	add r1, r4, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02172664:
	ldr r2, =0x00000111
	mov r3, #0
	mov r0, #0x2000
	mov r1, #0x1800
	str r3, [r4, #0x98]
	bl ShakeScreenCycle
	mov r0, r4
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__EnableCoreBox
	mov r0, r4
	bl Boss4__Action_Idle
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// action 5: the first swing of the sword, with a lunge; B again makes it a kick
NONMATCH_FUNC void Boss4__State_Slash(Boss4 *work)
{
#ifdef NON_MATCHING
switch (work->animID)
{
    case BOSS4_ANIM_SLASH_START:
        if (work->input.btnPress & PAD_BUTTON_B)
            work->gameWork.objWork.userWork = 1;

        if (Boss4__IsAnimationFinished(work))
        {
            Boss4__CreateSlashEffect(work, 0x3000);
            Boss4__SetAnimation(work, BOSS4_ANIM_SLASH, FALSE);
            Boss4__SetAnimationSpeed(work, 0x3000);
            work->attackTimer = 0;
        }
        break;

    case BOSS4_ANIM_SLASH: {
        if (work->attackTimer++ == 5)
            Boss4__PlaySfx(work, 0, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_Z4_SEQUENCE1);

        fx32 frame = Boss4__GetAnimationFrame(work);
        if (frame > 0x1E000 && frame < 0x32000)
            Boss4__SetSlashBox(work);
        else
            Boss4__DisableWeaponBox(work);

        if (frame > 0x1E000)
        {
            if (work->gameWork.objWork.userFlag == 0)
            {
                work->gameWork.objWork.velocity.x = Boss4__IsFacingLeft(work) ? -0x5000 : 0x5000;
                work->gameWork.objWork.userFlag   = 1;
            }
        }
        else
        {
            Boss4__ApplyFriction(work);
        }

        if (work->input.btnPress & PAD_BUTTON_B)
            work->gameWork.objWork.userWork = 1;

        if (Boss4__IsAnimationFinished(work))
        {
            Boss4__DisableWeaponBox(work);
            work->gameWork.objWork.velocity.x = 0;

            if (work->gameWork.objWork.userWork)
            {
                Boss4__Action_Kick(work);
            }
            else
            {
                Boss4__SetAnimation(work, BOSS4_ANIM_SLASH_END, FALSE);
                Boss4__SetAnimationSpeed(work, 0x3000);
            }
        }
        break;
    }

    case BOSS4_ANIM_SLASH_END:
        if (Boss4__IsAnimationFinished(work))
            Boss4__Action_Idle(work);
        break;

    default:
        Boss4__SetAnimation(work, BOSS4_ANIM_SLASH_START, FALSE);
        Boss4__SetAnimationSpeed(work, Boss4Stage__GetSlashSpeed(work->stage));
        work->gameWork.objWork.userWork = 0;
        work->gameWork.objWork.userFlag = 0;
        break;
}
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r1, [r4, #0x784]
	cmp r1, #0x12
	beq _02172708
	cmp r1, #0x13
	beq _0217276C
	cmp r1, #0x14
	beq _021728FC
	mov r1, #0x12
	mov r2, #0
	bl Boss4__SetAnimation
	ldr r0, [r4, #0x37c]
	bl Boss4Stage__GetSlashSpeed
	mov r1, r0
	mov r0, r4
	bl Boss4__SetAnimationSpeed
	mov r0, #0
	str r0, [r4, #0x28]
	add sp, sp, #8
	str r0, [r4, #0x24]
	ldmia sp!, {r3, r4, r5, pc}
_02172708:
	add r0, r4, #0x300
	ldrh r0, [r0, #0x84]
	tst r0, #2
	movne r0, #1
	strne r0, [r4, #0x28]
	mov r0, r4
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r4
	mov r1, #0x3000
	bl Boss4__CreateSlashEffect
	mov r0, r4
	mov r1, #0x13
	mov r2, #0
	bl Boss4__SetAnimation
	mov r0, r4
	mov r1, #0x3000
	bl Boss4__SetAnimationSpeed
	add r0, r4, #0x700
	mov r1, #0
	strh r1, [r0, #0x90]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
_0217276C:
	add r0, r4, #0x700
	ldrh r2, [r0, #0x90]
	add r1, r2, #1
	strh r1, [r0, #0x90]
	cmp r2, #5
	bne _021727BC
	mov r1, #0
	mov r0, #0xa9
	str r1, [sp]
	sub r1, r0, #0xaa
	str r0, [sp, #4]
	ldr r0, [r4, #0x788]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r4, #0x788]
	add r1, r4, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
_021727BC:
	mov r0, r4
	bl Boss4__GetAnimationFrame
	mov r5, r0
	cmp r5, #0x1e000
	ble _021727E4
	cmp r5, #0x32000
	bge _021727E4
	mov r0, r4
	bl Boss4__SetSlashBox
	b _021727EC
_021727E4:
	mov r0, r4
	bl Boss4__DisableWeaponBox
_021727EC:
	cmp r5, #0x1e000
	ble _02172824
	ldr r0, [r4, #0x24]
	cmp r0, #0
	bne _0217288C
	mov r0, r4
	bl Boss4__IsFacingLeft
	cmp r0, #0
	mov r0, #0x5000
	rsbne r0, r0, #0
	str r0, [r4, #0x98]
	mov r0, #1
	str r0, [r4, #0x24]
	b _0217288C
_02172824:
	ldr r0, [r4, #0x98]
	cmp r0, #0
	bge _02172860
	bl Boss4Stage__GetWalkDeceleration
	ldr r1, [r4, #0x98]
	rsb r1, r1, #0
	cmp r0, r1
	movge r0, #0
	strge r0, [r4, #0x98]
	bge _0217288C
	bl Boss4Stage__GetWalkDeceleration
	ldr r1, [r4, #0x98]
	add r0, r1, r0
	str r0, [r4, #0x98]
	b _0217288C
_02172860:
	ble _0217288C
	bl Boss4Stage__GetWalkDeceleration
	ldr r1, [r4, #0x98]
	cmp r0, r1
	movge r0, #0
	strge r0, [r4, #0x98]
	bge _0217288C
	bl Boss4Stage__GetWalkDeceleration
	ldr r1, [r4, #0x98]
	sub r0, r1, r0
	str r0, [r4, #0x98]
_0217288C:
	add r0, r4, #0x300
	ldrh r0, [r0, #0x84]
	tst r0, #2
	movne r0, #1
	strne r0, [r4, #0x28]
	mov r0, r4
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r4
	bl Boss4__DisableWeaponBox
	mov r2, #0
	str r2, [r4, #0x98]
	ldr r0, [r4, #0x28]
	cmp r0, #0
	mov r0, r4
	beq _021728E0
	bl Boss4__Action_Kick
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
_021728E0:
	mov r1, #0x14
	bl Boss4__SetAnimation
	mov r0, r4
	mov r1, #0x3000
	bl Boss4__SetAnimationSpeed
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
_021728FC:
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r4
	bl Boss4__Action_Idle
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// action 6: the kick; B again makes it the third blow
NONMATCH_FUNC void Boss4__State_Kick(Boss4 *work)
{
#ifdef NON_MATCHING
switch (work->animID)
{
    case BOSS4_ANIM_KICK_START:
        if (work->input.btnPress & PAD_BUTTON_B)
            work->gameWork.objWork.userWork = 1;

        if (Boss4__IsAnimationFinished(work))
        {
            Boss4__CreateKickEffect(work);
            Boss4__SetAnimation(work, BOSS4_ANIM_KICK, FALSE);
            Boss4__SetAnimationSpeed(work, 0x3000);
            Boss4__PlaySfx(work, 0, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_Z4_SEQUENCE2);
        }
        break;

    case BOSS4_ANIM_KICK: {
        fx32 frame = Boss4__GetAnimationFrame(work);
        if (frame > 0x10000 && frame < 0x1C000)
        {
            Boss4__SetKickBox(work);
        }
        else
        {
            Boss4__DisableWeaponBox(work);
            Boss4__SetAnimationSpeed(work, 0x3000);
        }

        if (work->input.btnPress & PAD_BUTTON_B)
            work->gameWork.objWork.userWork = 1;

        if (Boss4__IsAnimationFinished(work))
        {
            Boss4__DisableWeaponBox(work);

            if (work->gameWork.objWork.userWork)
                Boss4__Action_Finisher(work);
            else
                Boss4__SetAnimation(work, BOSS4_ANIM_KICK_END, FALSE);
        }
        break;
    }

    case BOSS4_ANIM_KICK_END:
        if (Boss4__IsAnimationFinished(work))
            Boss4__Action_Idle(work);
        break;

    default:
        Boss4__SetAnimation(work, BOSS4_ANIM_KICK_START, FALSE);
        Boss4__SetAnimationSpeed(work, Boss4Stage__GetKickSpeed(work->stage));
        work->gameWork.objWork.userWork = 0;
        break;
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r1, [r4, #0x784]
	cmp r1, #0x15
	beq _02172974
	cmp r1, #0x16
	beq _02172A00
	cmp r1, #0x17
	beq _02172A94
	mov r1, #0x15
	mov r2, #0
	bl Boss4__SetAnimation
	ldr r0, [r4, #0x37c]
	bl Boss4Stage__GetKickSpeed
	mov r1, r0
	mov r0, r4
	bl Boss4__SetAnimationSpeed
	mov r0, #0
	add sp, sp, #8
	str r0, [r4, #0x28]
	ldmia sp!, {r4, pc}
_02172974:
	add r0, r4, #0x300
	ldrh r0, [r0, #0x84]
	tst r0, #2
	movne r0, #1
	strne r0, [r4, #0x28]
	mov r0, r4
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__CreateKickEffect
	mov r0, r4
	mov r1, #0x16
	mov r2, #0
	bl Boss4__SetAnimation
	mov r0, r4
	mov r1, #0x3000
	bl Boss4__SetAnimationSpeed
	mov r0, #0
	str r0, [sp]
	mov r0, #0xaa
	sub r1, r0, #0xab
	str r0, [sp, #4]
	ldr r0, [r4, #0x788]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r4, #0x788]
	add r1, r4, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02172A00:
	bl Boss4__GetAnimationFrame
	cmp r0, #0x10000
	ble _02172A20
	cmp r0, #0x1c000
	bge _02172A20
	mov r0, r4
	bl Boss4__SetKickBox
	b _02172A34
_02172A20:
	mov r0, r4
	bl Boss4__DisableWeaponBox
	mov r0, r4
	mov r1, #0x3000
	bl Boss4__SetAnimationSpeed
_02172A34:
	add r0, r4, #0x300
	ldrh r0, [r0, #0x84]
	tst r0, #2
	movne r0, #1
	strne r0, [r4, #0x28]
	mov r0, r4
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__DisableWeaponBox
	ldr r0, [r4, #0x28]
	cmp r0, #0
	mov r0, r4
	beq _02172A80
	bl Boss4__Action_Finisher
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02172A80:
	mov r1, #0x17
	mov r2, #0
	bl Boss4__SetAnimation
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02172A94:
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__Action_Idle
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// action 7: the third blow of the chain
NONMATCH_FUNC void Boss4__State_Finisher(Boss4 *work)
{
#ifdef NON_MATCHING
switch (work->animID)
{
    case BOSS4_ANIM_FINISHER_START:
        if (Boss4__IsAnimationFinished(work))
        {
            Boss4__CreateFinisherEffect(work, 0x3000);
            Boss4__SetAnimation(work, BOSS4_ANIM_FINISHER, FALSE);
            Boss4__SetAnimationSpeed(work, 0x3000);
            work->attackTimer = 0;
        }
        break;

    case BOSS4_ANIM_FINISHER: {
        if (work->attackTimer++ == 30)
            Boss4__PlaySfx(work, 0, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_Z4_SEQUENCE3);

        fx32 frame = Boss4__GetAnimationFrame(work);
        if (frame > 0x68000 && frame < 0x84000)
            Boss4__SetFinisherBox(work);
        else
            Boss4__DisableWeaponBox(work);

        if (Boss4__IsAnimationFinished(work))
        {
            Boss4__DisableWeaponBox(work);
            work->gameWork.objWork.velocity.x = 0;
            Boss4__SetAnimation(work, BOSS4_ANIM_FINISHER_END, FALSE);
            Boss4__SetAnimationSpeed(work, 0x3000);
        }
        break;
    }

    case BOSS4_ANIM_FINISHER_END:
        if (Boss4__IsAnimationFinished(work))
            Boss4__Action_Idle(work);
        break;

    default:
        Boss4__SetAnimation(work, BOSS4_ANIM_FINISHER_START, FALSE);
        Boss4__SetAnimationSpeed(work, Boss4Stage__GetFinisherSpeed(work->stage));

        if (Boss4__IsFacingLeft(work))
            work->gameWork.objWork.velocity.x = -0x1000;
        else
            work->gameWork.objWork.velocity.x = 0x1000;
        break;
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r1, [r4, #0x784]
	cmp r1, #0x18
	beq _02172B20
	cmp r1, #0x19
	beq _02172B6C
	cmp r1, #0x1a
	beq _02172C2C
	mov r1, #0x18
	mov r2, #0
	bl Boss4__SetAnimation
	ldr r0, [r4, #0x37c]
	bl Boss4Stage__GetFinisherSpeed
	mov r1, r0
	mov r0, r4
	bl Boss4__SetAnimationSpeed
	mov r0, r4
	bl Boss4__IsFacingLeft
	cmp r0, #0
	mov r0, #0x1000
	rsbne r0, r0, #0
	strne r0, [r4, #0x98]
	add sp, sp, #8
	streq r0, [r4, #0x98]
	ldmia sp!, {r4, pc}
_02172B20:
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0x3000
	bl Boss4__CreateFinisherEffect
	mov r0, r4
	mov r1, #0x19
	mov r2, #0
	bl Boss4__SetAnimation
	mov r0, r4
	mov r1, #0x3000
	bl Boss4__SetAnimationSpeed
	add r0, r4, #0x700
	mov r1, #0
	strh r1, [r0, #0x90]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02172B6C:
	add r0, r4, #0x700
	ldrh r2, [r0, #0x90]
	add r1, r2, #1
	strh r1, [r0, #0x90]
	cmp r2, #0x1e
	bne _02172BBC
	mov r1, #0
	mov r0, #0xab
	str r1, [sp]
	sub r1, r0, #0xac
	str r0, [sp, #4]
	ldr r0, [r4, #0x788]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r4, #0x788]
	add r1, r4, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
_02172BBC:
	mov r0, r4
	bl Boss4__GetAnimationFrame
	cmp r0, #0x68000
	ble _02172BE0
	cmp r0, #0x84000
	bge _02172BE0
	mov r0, r4
	bl Boss4__SetFinisherBox
	b _02172BE8
_02172BE0:
	mov r0, r4
	bl Boss4__DisableWeaponBox
_02172BE8:
	mov r0, r4
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__DisableWeaponBox
	mov r2, #0
	mov r0, r4
	mov r1, #0x1a
	str r2, [r4, #0x98]
	bl Boss4__SetAnimation
	mov r0, r4
	mov r1, #0x3000
	bl Boss4__SetAnimationSpeed
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02172C2C:
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__Action_Idle
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// how many shots this attack has fired
NONMATCH_FUNC u32 Boss4__GetFireBallShots(Boss4 *work)
{
#ifdef NON_MATCHING
return work->gameWork.objWork.userWork;
#else
    // clang-format off
	ldr r0, [r0, #0x28]
	bx lr
// clang-format on
#endif
}

// action 8: throws fire balls, one more for as long as down and B are held
NONMATCH_FUNC void Boss4__State_FireBalls(Boss4 *work)
{
#ifdef NON_MATCHING
switch (work->animID)
{
    case BOSS4_ANIM_FIREBALLS_START:
        if (Boss4__IsAnimationFinished(work))
        {
            Boss4__SetAnimation(work, BOSS4_ANIM_FIREBALLS_THROW, FALSE);
            work->gameWork.objWork.userWork++;
        }
        break;

    case BOSS4_ANIM_FIREBALLS_THROW:
        if (Boss4__IsAnimationFinished(work))
        {
            Boss4__PlaySfx(work, 0, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_Z4_FIREBALL);

            fx32 x = (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) ? work->gameWork.objWork.position.x - 0x3C000 : work->gameWork.objWork.position.x + 0x3C000;
            Boss4FireBall__Spawn(x, work->gameWork.objWork.position.y - 0x20000, (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) ? -0x2000 : 0x2000);

            if ((work->input.btnDown & (PAD_BUTTON_B | PAD_KEY_DOWN)) == (PAD_BUTTON_B | PAD_KEY_DOWN))
            {
                work->gameWork.objWork.userTimer = 0;
                work->bossState                  = Boss4__State_FireBallsHold;
            }
            else
            {
                Boss4__SetAnimation(work, BOSS4_ANIM_FIREBALLS_END, FALSE);
            }
        }
        break;

    case BOSS4_ANIM_FIREBALLS_END:
        if (Boss4__IsAnimationFinished(work))
            Boss4__Action_Idle(work);
        break;

    default:
        Boss4__SetAnimation(work, BOSS4_ANIM_FIREBALLS_START, FALSE);
        break;
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r1, [r4, #0x784]
	cmp r1, #0x1b
	beq _02172C90
	cmp r1, #0x1c
	beq _02172CC4
	cmp r1, #0x1d
	beq _02172D78
	mov r1, #0x1b
	mov r2, #0
	bl Boss4__SetAnimation
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02172C90:
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0x1c
	mov r2, #0
	bl Boss4__SetAnimation
	ldr r0, [r4, #0x28]
	add sp, sp, #8
	add r0, r0, #1
	str r0, [r4, #0x28]
	ldmia sp!, {r4, pc}
_02172CC4:
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r1, #0
	mov r0, #0xac
	str r1, [sp]
	sub r1, r0, #0xad
	str r0, [sp, #4]
	ldr r0, [r4, #0x788]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r4, #0x788]
	add r1, r4, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	ldr r0, [r4, #0x20]
	ldr r1, [r4, #0x44]
	tst r0, #1
	subne r0, r1, #0x3c000
	addeq r0, r1, #0x3c000
	ldr r1, [r4, #0x48]
	mov r2, #0x2000
	rsbne r2, r2, #0
	sub r1, r1, #0x20000
	bl Boss4FireBall__Spawn
	add r0, r4, #0x300
	ldrh r0, [r0, #0x80]
	and r0, r0, #0x82
	cmp r0, #0x82
	bne _02172D60
	mov r1, #0
	ldr r0, =Boss4__State_FireBallsHold
	str r1, [r4, #0x2c]
	add sp, sp, #8
	str r0, [r4, #0x7e4]
	ldmia sp!, {r4, pc}
_02172D60:
	mov r0, r4
	mov r1, #0x1d
	mov r2, #0
	bl Boss4__SetAnimation
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02172D78:
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__Action_Idle
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// after a moment, another shot
NONMATCH_FUNC void Boss4__State_FireBallsHold(Boss4 *work)
{
#ifdef NON_MATCHING
if (work->gameWork.objWork.userTimer++ >= 10)
{
    Boss4__SetAnimation(work, BOSS4_ANIM_FIREBALLS_THROW, FALSE);
    work->gameWork.objWork.userWork++;
    work->bossState = Boss4__State_FireBalls;
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r2, [r4, #0x2c]
	add r1, r2, #1
	str r1, [r4, #0x2c]
	cmp r2, #0xa
	ldmltia sp!, {r4, pc}
	mov r1, #0x1c
	mov r2, #0
	bl Boss4__SetAnimation
	ldr r1, [r4, #0x28]
	ldr r0, =Boss4__State_FireBalls
	add r1, r1, #1
	str r1, [r4, #0x28]
	str r0, [r4, #0x7e4]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// action 9: shoots, and a column of fire rises in front of it
NONMATCH_FUNC void Boss4__State_FireColumn(Boss4 *work)
{
#ifdef NON_MATCHING
switch (work->animID)
{
    case BOSS4_ANIM_COLUMN_START:
        if (Boss4__IsAnimationFinished(work))
            Boss4__SetAnimation(work, BOSS4_ANIM_COLUMN_AIM, FALSE);
        break;

    case BOSS4_ANIM_COLUMN_AIM:
        if (work->gameWork.objWork.userTimer++ == 15)
            Boss4__CreateShotEffect(work);

        if (Boss4__IsAnimationFinished(work))
        {
            Boss4__SetAnimation(work, BOSS4_ANIM_COLUMN_END, FALSE);

            fx32 x = (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) ? work->gameWork.objWork.position.x - 0x64000 : work->gameWork.objWork.position.x + 0x64000;
            Boss4FireColumn__Spawn(x, work->gameWork.objWork.position.y);
            Boss4__PlaySfx(work, 0, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_FIREBALL_EXP);
        }
        break;

    case BOSS4_ANIM_COLUMN_END:
        if (Boss4__IsAnimationFinished(work))
            Boss4__Action_Idle(work);
        break;

    default:
        Boss4__SetAnimation(work, BOSS4_ANIM_COLUMN_START, FALSE);
        work->gameWork.objWork.userTimer = 0;
        break;
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r1, [r4, #0x784]
	cmp r1, #0x1e
	beq _02172E24
	cmp r1, #0x1f
	beq _02172E4C
	cmp r1, #0x20
	beq _02172EE4
	mov r1, #0x1e
	mov r2, #0
	bl Boss4__SetAnimation
	mov r0, #0
	add sp, sp, #8
	str r0, [r4, #0x2c]
	ldmia sp!, {r4, pc}
_02172E24:
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0x1f
	mov r2, #0
	bl Boss4__SetAnimation
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02172E4C:
	ldr r2, [r4, #0x2c]
	add r1, r2, #1
	str r1, [r4, #0x2c]
	cmp r2, #0xf
	bne _02172E64
	bl Boss4__CreateShotEffect
_02172E64:
	mov r0, r4
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0x20
	mov r2, #0
	bl Boss4__SetAnimation
	ldr r0, [r4, #0x20]
	ldr r1, [r4, #0x44]
	tst r0, #1
	subne r0, r1, #0x64000
	addeq r0, r1, #0x64000
	ldr r1, [r4, #0x48]
	bl Boss4FireColumn__Spawn
	mov r2, #0
	mov r0, #0xb6
	str r2, [sp]
	sub r1, r0, #0xb7
	str r0, [sp, #4]
	ldr r0, [r4, #0x788]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r4, #0x788]
	add r1, r4, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02172EE4:
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__Action_Idle
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// action 10: the pirate comes apart, and the core gets out
NONMATCH_FUNC void Boss4__State_BreakApart(Boss4 *work)
{
#ifdef NON_MATCHING
if (work->animID != BOSS4_ANIM_BREAKAPART)
{
    Boss4__EnableAnimationBlending(work, 0x88);
    Boss4__SetAnimation(work, BOSS4_ANIM_BREAKAPART, FALSE);
    Boss4__PlaySfx(work, 1, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_Z4_BREAKUP);
}
else if (Boss4__IsAnimationFinished(work))
{
    Boss4__Action_Pieces(work);
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r1, [r4, #0x784]
	cmp r1, #8
	beq _02172F74
	mov r1, #0x88
	bl Boss4__EnableAnimationBlending
	mov r0, r4
	mov r1, #8
	mov r2, #0
	bl Boss4__SetAnimation
	mov r2, #0
	mov r0, #0xb2
	str r2, [sp]
	sub r1, r0, #0xb3
	str r0, [sp, #4]
	ldr r0, [r4, #0x78c]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r4, #0x78c]
	add r1, r4, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02172F74:
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__Action_Pieces
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// action 11: it puts itself together again
NONMATCH_FUNC void Boss4__State_Reassemble(Boss4 *work)
{
#ifdef NON_MATCHING
if (work->animID != BOSS4_ANIM_REASSEMBLE)
{
    if (Boss4__IsBlendingFinished(work))
    {
        Boss4__EnableAnimationBlending(work, 0x88);
        Boss4__SetAnimation(work, BOSS4_ANIM_REASSEMBLE, FALSE);
        Boss4__SetAnimationSpeed(work, 0x2000);
        Boss4__PlaySfx(work, 1, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_Z4_RESTORE);
    }
}
else if (Boss4__IsAnimationFinished(work))
{
    Boss4__Action_Idle(work);
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r1, [r4, #0x784]
	cmp r1, #0xa
	beq _02173024
	bl Boss4__IsBlendingFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0x88
	bl Boss4__EnableAnimationBlending
	mov r0, r4
	mov r1, #0xa
	mov r2, #0
	bl Boss4__SetAnimation
	mov r0, r4
	mov r1, #0x2000
	bl Boss4__SetAnimationSpeed
	mov r0, #0
	str r0, [sp]
	mov r0, #0xb3
	sub r1, r0, #0xb4
	str r0, [sp, #4]
	ldr r0, [r4, #0x78c]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r4, #0x78c]
	add r1, r4, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02173024:
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__Action_Idle
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// action 12: the pieces float about, until R or after five seconds
NONMATCH_FUNC void Boss4__State_Pieces(Boss4 *work)
{
#ifdef NON_MATCHING
Boss4__HandleFlying(work);

if ((work->input.btnPress & PAD_BUTTON_R) || work->gameWork.objWork.userTimer++ > 300)
{
    Boss4__Action_Reassemble(work);
    return;
}

fx32 speedX = MATH_ABS(work->gameWork.objWork.velocity.x);
fx32 speedY = MATH_ABS(work->gameWork.objWork.velocity.y);

if (speedX > 0x333 || speedY > 0x333 || (work->input.btnDown & (PAD_KEY_RIGHT | PAD_KEY_LEFT | PAD_KEY_UP | PAD_KEY_DOWN)))
{
    if (speedX > speedY)
    {
        if (work->animID != BOSS4_ANIM_PIECES_SIDEWAYS && Boss4__IsBlendingFinished(work))
        {
            Boss4__EnableAnimationBlending(work, 0x2D);
            Boss4__SetAnimation(work, BOSS4_ANIM_PIECES_SIDEWAYS, TRUE);
        }
    }
    else
    {
        if (work->animID != BOSS4_ANIM_PIECES_UPWARDS && Boss4__IsBlendingFinished(work))
        {
            Boss4__EnableAnimationBlending(work, 0x2D);
            Boss4__SetAnimation(work, BOSS4_ANIM_PIECES_UPWARDS, TRUE);
        }
    }
}
else
{
    if (work->animID != BOSS4_ANIM_PIECES && Boss4__IsBlendingFinished(work))
    {
        Boss4__EnableAnimationBlending(work, 0x2D);
        Boss4__SetAnimation(work, BOSS4_ANIM_PIECES, TRUE);
    }
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss4__HandleFlying
	add r0, r4, #0x300
	ldrh r0, [r0, #0x84]
	tst r0, #0x100
	bne _02173074
	ldr r1, [r4, #0x2c]
	add r0, r1, #1
	str r0, [r4, #0x2c]
	cmp r1, #0x12c
	ble _02173080
_02173074:
	mov r0, r4
	bl Boss4__Action_Reassemble
	ldmia sp!, {r4, pc}
_02173080:
	ldr r1, [r4, #0x98]
	ldr r2, [r4, #0x9c]
	cmp r1, #0
	rsblt r1, r1, #0
	cmp r2, #0
	ldr r0, =0x00000333
	rsblt r2, r2, #0
	cmp r1, r0
	cmple r2, r0
	bgt _021730B8
	add r0, r4, #0x300
	ldrh r0, [r0, #0x80]
	tst r0, #0xf0
	beq _02173134
_021730B8:
	cmp r1, r2
	ldr r0, [r4, #0x784]
	ble _021730FC
	cmp r0, #0xb
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__IsBlendingFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0x2d
	bl Boss4__EnableAnimationBlending
	mov r0, r4
	mov r1, #0xb
	mov r2, #1
	bl Boss4__SetAnimation
	ldmia sp!, {r4, pc}
_021730FC:
	cmp r0, #0xc
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__IsBlendingFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0x2d
	bl Boss4__EnableAnimationBlending
	mov r0, r4
	mov r1, #0xc
	mov r2, #1
	bl Boss4__SetAnimation
	ldmia sp!, {r4, pc}
_02173134:
	ldr r0, [r4, #0x784]
	cmp r0, #9
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__IsBlendingFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0x2d
	bl Boss4__EnableAnimationBlending
	mov r0, r4
	mov r1, #9
	mov r2, #1
	bl Boss4__SetAnimation
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the landing shakes the ship: a player on the upper deck is thrown, one on the lower deck drops through
NONMATCH_FUNC void Boss4__ShakePlayer(Boss4 *work, s32 side)
{
#ifdef NON_MATCHING
if (!BossHelpers__Player__IsAlive(gPlayer))
    return;

if (!(gPlayer->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR))
    return;

switch (Boss4Stage__GetArenaQuarter(&gPlayer->objWork))
{
    case 1:
    case 2: {
        fx32 offset = FX_Div(gPlayer->objWork.position.x - work->stage->ship->gameWork.objWork.position.x, 0xFA000);
        fx32 velX = 0, lift = 0;

        switch (side)
        {
            case 0:
            case 1:
                if (offset > 0)
                {
                    velX = -MultiplyFX(offset, 0x4000);
                    lift = MultiplyFX(offset, 0x5000);
                }
                break;

            case 2:
            case 3:
                if (offset < 0)
                {
                    velX = -MultiplyFX(offset, 0x4000);
                    lift = MultiplyFX(offset, 0x5000);
                }
                break;
        }

        Player__Action_Knockback_NoHurt(gPlayer, velX, -0x4000 - MATH_ABS(lift));
        gPlayer->objWork.position.y -= 0x8000;
        break;
    }

    case 3:
    case 4:
        gPlayer->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_ALLOW_TOP_SOLID;
        gPlayer->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_IS_FALLING;
        gPlayer->objWork.position.y += 0x8000;
        break;
}
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r2, =gPlayer
	mov r4, r0
	ldr r0, [r2, #0]
	mov r6, r1
	bl BossHelpers__Player__IsAlive
	cmp r0, #0
	ldmeqia sp!, {r4, r5, r6, pc}
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	ldr r1, [r0, #0x1c]
	tst r1, #1
	ldmeqia sp!, {r4, r5, r6, pc}
	bl Boss4Stage__GetArenaQuarter
	cmp r0, #4
	addls pc, pc, r0, lsl #2
	ldmia sp!, {r4, r5, r6, pc}
_021731B8:
	ldmia sp!, {r4, r5, r6, pc}
	b _021731CC
	b _021731CC
	b _021732F4
	b _021732F4
_021731CC:
	ldr r1, [r4, #0x37c]
	ldr r0, =gPlayer
	ldr r1, [r1, #0x384]
	ldr r2, [r0, #0]
	ldr r0, [r1, #0x44]
	ldr r1, [r2, #0x44]
	mov r4, #0
	sub r0, r1, r0
	mov r1, #0xfa000
	mov r5, r4
	bl FX_Div
	cmp r6, #3
	addls pc, pc, r6, lsl #2
	b _021732B8
_02173204:
	b _02173214
	b _02173214
	b _02173268
	b _02173268
_02173214:
	cmp r0, #0
	ble _021732B8
	mov r1, #0x5000
	mov r2, r4
	umull r4, r3, r0, r1
	mla r3, r0, r2, r3
	mov ip, r0, asr #0x1f
	mov r5, ip, lsl #0xe
	mov r2, #0x800
	adds r2, r2, r0, lsl #14
	orr r5, r5, r0, lsr #18
	mla r3, ip, r1, r3
	adc r0, r5, #0
	mov r6, r2, lsr #0xc
	adds r2, r4, #0x800
	orr r6, r6, r0, lsl #20
	adc r0, r3, #0
	mov r5, r2, lsr #0xc
	rsb r4, r6, #0
	orr r5, r5, r0, lsl #20
	b _021732B8
_02173268:
	cmp r0, #0
	bge _021732B8
	mov r1, #0x5000
	mov r2, r4
	umull r4, r3, r0, r1
	mla r3, r0, r2, r3
	mov ip, r0, asr #0x1f
	mov r5, ip, lsl #0xe
	mov r2, #0x800
	adds r2, r2, r0, lsl #14
	orr r5, r5, r0, lsr #18
	mla r3, ip, r1, r3
	adc r0, r5, #0
	mov r6, r2, lsr #0xc
	adds r2, r4, #0x800
	orr r6, r6, r0, lsl #20
	adc r0, r3, #0
	mov r5, r2, lsr #0xc
	rsb r4, r6, #0
	orr r5, r5, r0, lsl #20
_021732B8:
	ldr r0, =gPlayer
	mov r2, #0x4000
	cmp r5, #0
	rsblt r5, r5, #0
	rsb r2, r2, #0
	ldr r0, [r0, #0]
	mov r1, r4
	sub r2, r2, r5
	bl Player__Action_Knockback_NoHurt
	ldr r0, =gPlayer
	ldr r1, [r0, #0]
	ldr r0, [r1, #0x48]
	sub r0, r0, #0x8000
	str r0, [r1, #0x48]
	ldmia sp!, {r4, r5, r6, pc}
_021732F4:
	ldr r0, =gPlayer
	ldr r2, [r0, #0]
	ldr r1, [r2, #0x1c]
	orr r1, r1, #0x20
	str r1, [r2, #0x1c]
	ldr r2, [r0, #0]
	ldr r1, [r2, #0x1c]
	bic r1, r1, #0x10
	str r1, [r2, #0x1c]
	ldr r1, [r0, #0]
	ldr r0, [r1, #0x48]
	add r0, r0, #0x8000
	str r0, [r1, #0x48]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// action 13: leaps off the screen and comes down where the direction held says, rocking the ship
NONMATCH_FUNC void Boss4__State_Leap(Boss4 *work)
{
#ifdef NON_MATCHING
switch (work->animID)
{
    case BOSS4_ANIM_LEAP_CROUCH:
        work->gameWork.objWork.velocity.x = 0;
        if (Boss4__IsAnimationFinished(work))
        {
            Boss4__SetAnimation(work, BOSS4_ANIM_LEAP_RISE, TRUE);
            work->gameWork.objWork.velocity.y = -0xA000;
            work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING;
            Boss4__PlaySfx(work, 1, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_SHAKE_JUMP);
        }
        break;

    case BOSS4_ANIM_LEAP_RISE:
        if (work->gameWork.objWork.position.y > -0x190000)
            break;

        work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
        work->gameWork.objWork.velocity.y = 0xA000;

        if (work->input.btnDown & PAD_KEY_LEFT)
        {
            work->gameWork.objWork.userWork = 0;
            work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
            work->gameWork.objWork.position.x = 0x4B000;
        }
        else if (work->input.btnDown & PAD_KEY_UP)
        {
            work->gameWork.objWork.userWork = 0; //? 1 expected, as the four places count; the original writes 0
            work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
            work->gameWork.objWork.position.x = 0xAF000;
        }
        else
        {
            work->gameWork.objWork.userWork = 3;
            if (work->input.btnDown & PAD_KEY_DOWN)
            {
                work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
                work->gameWork.objWork.position.x = 0x190000;
            }
            else
            {
                work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
                work->gameWork.objWork.position.x = 0x1F4000;
            }
        }

        Boss4__SetAnimation(work, BOSS4_ANIM_LEAP_DIVE, FALSE);
        Boss4__SetLandingBox(work);
        Boss4__DisableBodyBox(work);
        break;

    case BOSS4_ANIM_LEAP_DIVE:
        if (Boss4__IsAnimationFinished(work))
            Boss4__SetAnimation(work, BOSS4_ANIM_LEAP_FALL, FALSE);
        break;

    case BOSS4_ANIM_LEAP_FALL: {
        s32 area = Boss4Stage__GetArenaQuarter(&work->gameWork.objWork);
        if (area != 1 && area != 2)
            break;

        work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS;
        if (!(work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR))
            break;

        Boss4__SetAnimation(work, BOSS4_ANIM_LEAP_LAND, FALSE);
        work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_IS_FALLING;

        switch (work->gameWork.objWork.userWork)
        {
            case 0:
                Boss4Ship__RockFromLeft(work->stage->ship, 0xE38);
                break;

            case 1:
                Boss4Ship__RockFromLeft(work->stage->ship, 0xAAA);
                break;

            case 2:
                Boss4Ship__RockFromRight(work->stage->ship, 0xAAA);
                break;

            case 3:
                Boss4Ship__RockFromRight(work->stage->ship, 0xE38);
                break;
        }

        Boss4__ShakePlayer(work, work->gameWork.objWork.userWork);
        Boss4__SetAnimationSpeed(work, 0x2000);
        Boss4__DisableWeaponBox(work);
        Boss4__SetBodyBox(work);
        Boss4__SetCameras(0xC8000, 0x190000, 0x50000);
        BossFX__CreatePirateLand(BOSSFX3D_FLAG_NONE, work->gameWork.objWork.position.x, -work->gameWork.objWork.position.y, work->gameWork.objWork.position.z);
        Boss4__PlaySfx(work, 1, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_SHAKE_SHIP);
        PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_SHAKE_LR);
        break;
    }

    case BOSS4_ANIM_LEAP_LAND:
        work->gameWork.objWork.velocity.x = 0;
        if (Boss4__IsAnimationFinished(work))
        {
            Boss4__EnableCoreBox(work);
            Boss4__Action_Idle(work);
        }
        break;

    default:
        Boss4__DisableCoreBox(work);
        work->gameWork.objWork.moveFlag = (work->gameWork.objWork.moveFlag | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS)
                                          & ~(STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR);
        Boss4__SetAnimation(work, BOSS4_ANIM_LEAP_CROUCH, FALSE);
        Boss4__SetCameras(0x1C2000, 0x2BC000, 0xB4000);
        break;
}
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r1, [r4, #0x784]
	sub r1, r1, #0x21
	cmp r1, #4
	addls pc, pc, r1, lsl #2
	b _02173364
_02173350:
	b _0217341C
	b _0217349C
	b _02173584
	b _021735AC
	b _02173788
_02173364:
	mov r0, r4
	bl Boss4__DisableCoreBox
	ldr r1, [r4, #0x1c]
	mov r0, r4
	orr r1, r1, #0x200
	bic r3, r1, #0x81
	mov r1, #0x21
	mov r2, #0
	str r3, [r4, #0x1c]
	bl Boss4__SetAnimation
	mov r0, #1
	bl BossArena__GetCamera
	ldr r1, =0x001C2000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, #1
	bl BossArena__GetCamera
	mov r4, r0
	ldr r0, =sFireBallCounter
	ldr r0, [r0, #4]
	bl GetTaskWork_
	mov r1, r0
	ldr r2, [r1, #0x398]
	mov r1, #0
	mov r0, r4
	add r2, r2, #0x2bc000
	mov r3, r1
	bl BossArena__SetTracker1TargetPos
	mov r0, #2
	bl BossArena__GetCamera
	ldr r1, =0x001C2000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, #2
	bl BossArena__GetCamera
	mov r4, r0
	ldr r0, =sFireBallCounter
	ldr r0, [r0, #4]
	bl GetTaskWork_
	mov r1, r0
	ldr r2, [r1, #0x398]
	mov r1, #0
	mov r0, r4
	add r2, r2, #0xb4000
	mov r3, r1
	bl BossArena__SetTracker1TargetPos
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
_0217341C:
	mov r1, #0
	str r1, [r4, #0x98]
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r4
	mov r1, #0x22
	mov r2, #1
	bl Boss4__SetAnimation
	mov r0, #0xa000
	rsb r0, r0, #0
	str r0, [r4, #0x9c]
	ldr r2, [r4, #0x1c]
	mov r0, #0xad
	orr r2, r2, #0x10
	str r2, [r4, #0x1c]
	mov r2, #0
	str r2, [sp]
	sub r1, r0, #0xae
	str r0, [sp, #4]
	ldr r0, [r4, #0x78c]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r4, #0x78c]
	add r1, r4, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
_0217349C:
	mov r0, #0x190000
	ldr r1, [r4, #0x48]
	rsb r0, r0, #0
	cmp r1, r0
	addgt sp, sp, #8
	ldmgtia sp!, {r3, r4, r5, pc}
	ldr r1, [r4, #0x1c]
	mov r0, #0xa000
	orr r1, r1, #0x80
	str r1, [r4, #0x1c]
	str r0, [r4, #0x9c]
	add r0, r4, #0x300
	ldrh r0, [r0, #0x80]
	tst r0, #0x20
	beq _021734F8
	mov r0, #0
	str r0, [r4, #0x28]
	ldr r1, [r4, #0x20]
	mov r0, #0x4b000
	bic r1, r1, #1
	str r1, [r4, #0x20]
	str r0, [r4, #0x44]
	b _0217355C
_021734F8:
	tst r0, #0x40
	beq _02173520
	mov r0, #0
	str r0, [r4, #0x28]
	ldr r1, [r4, #0x20]
	mov r0, #0xaf000
	bic r1, r1, #1
	str r1, [r4, #0x20]
	str r0, [r4, #0x44]
	b _0217355C
_02173520:
	tst r0, #0x80
	mov r0, #3
	str r0, [r4, #0x28]
	beq _02173548
	ldr r1, [r4, #0x20]
	mov r0, #0x190000
	orr r1, r1, #1
	str r1, [r4, #0x20]
	str r0, [r4, #0x44]
	b _0217355C
_02173548:
	ldr r1, [r4, #0x20]
	mov r0, #0x1f4000
	orr r1, r1, #1
	str r1, [r4, #0x20]
	str r0, [r4, #0x44]
_0217355C:
	mov r0, r4
	mov r1, #0x23
	mov r2, #0
	bl Boss4__SetAnimation
	mov r0, r4
	bl Boss4__SetLandingBox
	mov r0, r4
	bl Boss4__DisableBodyBox
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
_02173584:
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r4
	mov r1, #0x24
	mov r2, #0
	bl Boss4__SetAnimation
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
_021735AC:
	bl Boss4Stage__GetArenaQuarter
	cmp r0, #1
	cmpne r0, #2
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x1c]
	bic r0, r0, #0x200
	tst r0, #1
	addeq sp, sp, #8
	str r0, [r4, #0x1c]
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r4
	mov r1, #0x25
	mov r2, #0
	bl Boss4__SetAnimation
	ldr r0, [r4, #0x1c]
	bic r0, r0, #0x10
	str r0, [r4, #0x1c]
	ldr r0, [r4, #0x28]
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	b _02173660
_02173604:
	b _02173614
	b _02173628
	b _0217363C
	b _02173650
_02173614:
	ldr r0, [r4, #0x37c]
	ldr r1, =0x00000E38
	ldr r0, [r0, #0x384]
	bl Boss4Ship__RockFromLeft
	b _02173660
_02173628:
	ldr r0, [r4, #0x37c]
	ldr r1, =0x00000AAA
	ldr r0, [r0, #0x384]
	bl Boss4Ship__RockFromLeft
	b _02173660
_0217363C:
	ldr r0, [r4, #0x37c]
	ldr r1, =0x00000AAA
	ldr r0, [r0, #0x384]
	bl Boss4Ship__RockFromRight
	b _02173660
_02173650:
	ldr r0, [r4, #0x37c]
	ldr r1, =0x00000E38
	ldr r0, [r0, #0x384]
	bl Boss4Ship__RockFromRight
_02173660:
	ldr r1, [r4, #0x28]
	mov r0, r4
	bl Boss4__ShakePlayer
	mov r0, r4
	mov r1, #0x2000
	bl Boss4__SetAnimationSpeed
	mov r0, r4
	bl Boss4__DisableWeaponBox
	mov r0, r4
	bl Boss4__SetBodyBox
	mov r0, #1
	bl BossArena__GetCamera
	mov r1, #0xc8000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, #1
	bl BossArena__GetCamera
	mov r5, r0
	ldr r0, =sFireBallCounter
	ldr r0, [r0, #4]
	bl GetTaskWork_
	mov r1, r0
	mov r0, r5
	ldr r2, [r1, #0x398]
	mov r1, #0
	add r2, r2, #0x190000
	mov r3, r1
	bl BossArena__SetTracker1TargetPos
	mov r0, #2
	bl BossArena__GetCamera
	mov r1, #0xc8000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, #2
	bl BossArena__GetCamera
	mov r5, r0
	ldr r0, =sFireBallCounter
	ldr r0, [r0, #4]
	bl GetTaskWork_
	mov r1, r0
	mov r0, r5
	ldr r2, [r1, #0x398]
	mov r1, #0
	add r2, r2, #0x50000
	mov r3, r1
	bl BossArena__SetTracker1TargetPos
	mov r0, #0
	ldr r1, [r4, #0x44]
	ldr r2, [r4, #0x48]
	ldr r3, [r4, #0x4c]
	rsb r2, r2, #0
	bl BossFX__CreatePirateLand
	mov r0, #0
	str r0, [sp]
	mov r0, #0xb7
	str r0, [sp, #4]
	sub r1, r0, #0xb8
	ldr r0, [r4, #0x78c]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r4, #0x78c]
	add r1, r4, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	mov r0, #0
	str r0, [sp]
	mov r1, #0xb8
	str r1, [sp, #4]
	sub r1, r1, #0xb9
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
_02173788:
	mov r1, #0
	str r1, [r4, #0x98]
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r4
	bl Boss4__EnableCoreBox
	mov r0, r4
	bl Boss4__Action_Idle
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// action 14: knocked back, dazed for its time
NONMATCH_FUNC void Boss4__State_Daze(Boss4 *work)
{
#ifdef NON_MATCHING
switch (work->animID)
{
    case BOSS4_ANIM_DAZE_START:
        if (Boss4__IsAnimationFinished(work))
            Boss4__SetAnimation(work, BOSS4_ANIM_DAZE, TRUE);
        break;

    case BOSS4_ANIM_DAZE:
        if (work->gameWork.objWork.userTimer-- == 0)
            Boss4__Action_Recover(work);
        break;

    default:
        Boss4__SetAnimation(work, BOSS4_ANIM_DAZE_START, FALSE);
        break;
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x784]
	cmp r1, #0x26
	beq _021737F4
	cmp r1, #0x27
	beq _02173814
	mov r1, #0x26
	mov r2, #0
	bl Boss4__SetAnimation
	ldmia sp!, {r4, pc}
_021737F4:
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0x27
	mov r2, #1
	bl Boss4__SetAnimation
	ldmia sp!, {r4, pc}
_02173814:
	ldr r2, [r4, #0x2c]
	sub r1, r2, #1
	str r1, [r4, #0x2c]
	cmp r2, #0
	ldmneia sp!, {r4, pc}
	bl Boss4__Action_Recover
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// action 15: comes out of the daze
NONMATCH_FUNC void Boss4__State_Recover(Boss4 *work)
{
#ifdef NON_MATCHING
if (work->animID != BOSS4_ANIM_RECOVER)
{
    Boss4__SetAnimation(work, BOSS4_ANIM_RECOVER, TRUE);
    work->attackTimer = 0;
}
else
{
    if (work->attackTimer++ == 35)
        Boss4__PlaySfx(work, 1, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_Z4_RESTORE);

    if (Boss4__IsAnimationFinished(work))
        Boss4__Action_Idle(work);
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r1, [r4, #0x784]
	cmp r1, #0x28
	beq _02173868
	mov r1, #0x28
	mov r2, #1
	bl Boss4__SetAnimation
	add r0, r4, #0x700
	mov r1, #0
	strh r1, [r0, #0x90]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02173868:
	add r0, r4, #0x700
	ldrh r2, [r0, #0x90]
	add r1, r2, #1
	strh r1, [r0, #0x90]
	cmp r2, #0x23
	bne _021738B8
	mov r1, #0
	mov r0, #0xb3
	str r1, [sp]
	sub r1, r0, #0xb4
	str r0, [sp, #4]
	ldr r0, [r4, #0x78c]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r4, #0x78c]
	add r1, r4, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
_021738B8:
	mov r0, r4
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__Action_Idle
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// action 16: taunts the player it just hurt
NONMATCH_FUNC void Boss4__State_Taunt(Boss4 *work)
{
#ifdef NON_MATCHING
switch (work->animID)
{
    case BOSS4_ANIM_TAUNT_1:
        if (Boss4__IsAnimationFinished(work))
            Boss4__SetAnimation(work, BOSS4_ANIM_TAUNT_2, FALSE);
        break;

    case BOSS4_ANIM_TAUNT_2:
        if (Boss4__IsAnimationFinished(work))
            Boss4__SetAnimation(work, BOSS4_ANIM_TAUNT_3, FALSE);
        break;

    case BOSS4_ANIM_TAUNT_3:
        if (Boss4__IsAnimationFinished(work))
            Boss4__Action_Idle(work);
        break;

    default:
        Boss4__SetAnimation(work, BOSS4_ANIM_TAUNT_1, FALSE);
        Boss4__PlaySfx(work, 1, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_Z4_PROVOCATION);
        break;
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r1, [r4, #0x784]
	cmp r1, #1
	beq _02173950
	cmp r1, #2
	beq _02173978
	cmp r1, #3
	beq _021739A0
	mov r1, #1
	mov r2, #0
	bl Boss4__SetAnimation
	mov r2, #0
	mov r0, #0xae
	str r2, [sp]
	sub r1, r0, #0xaf
	str r0, [sp, #4]
	ldr r0, [r4, #0x78c]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r4, #0x78c]
	add r1, r4, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02173950:
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	mov r1, #2
	mov r2, #0
	bl Boss4__SetAnimation
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02173978:
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	mov r1, #3
	mov r2, #0
	bl Boss4__SetAnimation
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_021739A0:
	bl Boss4__IsAnimationFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss4__Action_Idle
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// action 17: defeated, does nothing
NONMATCH_FUNC void Boss4__State_Defeated(Boss4 *work)
{
#ifdef NON_MATCHING
UNUSED(work);
#else
    // clang-format off
	bx lr
// clang-format on
#endif
}
