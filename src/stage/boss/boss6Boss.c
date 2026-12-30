#include <stage/boss/boss6.h>
#include <stage/boss/bossPlayerHelpers.h>
#include <stage/core/hud.h>
#include <stage/core/bgmManager.h>
#include <game/game/gameState.h>
#include <game/stage/gameSystem.h>
#include <game/stage/bossArena.h>
#include <game/audio/spatialAudio.h>
#include <game/audio/audioSystem.h>
#include <game/graphics/screenShake.h>
#include <game/graphics/drawFadeTask.h>
#include <game/graphics/swapBuffer3D.h>
#include <game/graphics/renderCore.h>
#include <game/object/objectManager.h>
#include <game/math/mtMath.h>
#include <game/math/vecMath.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSS6_HIT_FLASH_FRAMES      0x3C
#define BOSS6_SCALE_STEP            8     // the model's sway settles back by this much a frame
#define BOSS6_SPAWN_SCRIPT_COUNT    7     // scripts to choose among
#define BOSS6_SPAWN_SCRIPT_ID       0x10
#define BOSS6_SPAWN_SPACING_Z       (-0x320000)
#define BOSS6_SPAWN_MUZZLE_DISTANCE 0xA000
#define BOSS6_SPIN_BASE             0x71C // smallest angle it turns to (10 degrees)
#define BOSS6_SPIN_RANDOM           0x7FF
#define BOSS6_SPIN_DRIFT            0x1800
#define BOSS6_SWEEP_ANGLE           0x1555 // the sweep goes from 30 degrees to one side to 30 to the other
#define BOSS6_SWEEP_WIDTH           0x107FC0
#define BOSS6_DIVE_PROGRESS_STEP    0x51
#define BOSS6_RETURN_PROGRESS_STEP  0x28
#define BOSS6_DIVE_TOP_Y            (-0x1F4000)
#define BOSS6_DIVE_LIFT             0x50000 // height over the ground it leaves from
#define BOSS6_TACKLE_SPEED          0x6000
#define BOSS6_TACKLE_ACCEL          0x333
#define BOSS6_TACKLE_LIMIT_X        0x3000
#define BOSS6_TACKLE_LIMIT_ANGLE    0xAAA
#define BOSS6_TACKLE_MAX_PITCH      0xE38
#define BOSS6_TACKLE_MAX_ROLL       0x888
#define BOSS6_TACKLE_HOMING_Z       (-0x12C000) // past this it stops steering at the player
#define BOSS6_TACKLE_END_Z          0x1F4000
#define BOSS6_ENTRY_HEIGHT          0x20FF80 // the boss hovers this far above the ground
#define BOSS6_RIGHT_SIDE_X          0x277FE0
#define BOSS6_LEFT_SIDE_X           (-0x170020)
#define BOSS6_AIM_CONE              0x2AAA
#define BOSS6_AIM_DEADZONE          0x7A
#define BOSS6_AIM_MAX_SPEED         0x28
#define BOSS6_SHOOT_AIM_FRAMES      0x78
#define BOSS6_SHOT_SPEED            0x1333
#define BOSS6_SHOT_PARAM            0x16C
#define BOSS6_SHOT_DISTANCE         0x14000
#define BOSS6_RECOIL_SPEED          0x5000
#define BOSS6_HIT_LEFT_X            0x14000
#define BOSS6_HIT_RIGHT_X           0xF3FC0
#define BOSS6_HIT_DRIFT_SPEED       0x4000
#define BOSS6_HIT_SWAY_STEP         0x71C
#define BOSS6_HIT_SWAY_SIZE         0xF000
#define BOSS6_HIT_FRAMES            0x258 // how long it stays open before recovering
#define BOSS6_DIE_CAMERA_X          0xA4FD8
#define BOSS6_DIE_BLAST_FRAMES      0xD2

#define BOSS6_SFX_HIT        0x8C
#define BOSS6_SFX_EXPLOSION  0x8D
#define BOSS6_SFX_DEATH      0x95
#define BOSS6_SFX_SHOT       0x96
#define BOSS6_SFX_SWEEP_END  0x98
#define BOSS6_SFX_TACKLE     0x9B
#define BOSS6_SFX_BLAST      0xCD
#define BOSS6_SFX_HIT_BIG    0xCE

#define BOSS6_STAGE_WORK() TaskGetWork(Boss6Stage__Singleton, Boss6Stage)

// --------------------
// VARIABLES
// --------------------

extern Task *Boss6Stage__Singleton;

#ifdef NON_MATCHING
static const u32 Boss6__spawnScriptsEasy_0[] = { 10, 0, 0x6ED39, 0, 2, 0, 0x99283, 0, 4, 1, 0x447EF, 0x96000, 2, 1, 0xC37CD, 0, 0xFFFF, 2, 0, 0 };
static const u32 Boss6__spawnScriptsEasy_1[] = { 10, 1, 0x6ED39, 0, 4, 0, 0xC37CD, 0x12C000, 4, 1, 0x447EF, 0x12C000, 0xFFFF, 2, 0, 0 };
static const u32 Boss6__spawnScriptsEasy_2[] = { 10, 0, 0xC37CD, 0, 4, 0, 0x1A2A5, 0x12C000, 4, 0, 0x99283, 0x12C000, 0xFFFF, 2, 0, 0 };
static const u32 Boss6__spawnScriptsEasy_3[] = { 10, 0, 0x447EF, 0, 4, 0, 0xC37CD, 0x96000, 4, 0, 0x6ED39, 0x12C000, 4, 0, 0x99283, 0x12C000, 0xFFFF, 2, 0, 0 };
static const u32 Boss6__spawnScriptsEasy_4[] = { 10, 1, 0x6ED39, 0, 4, 1, 0xC37CD, 0x96000, 4, 0, 0xEDD17, 0x12C000, 4, 1, 0x99283, 0x12C000, 0xFFFF, 2, 0, 0 };
static const u32 Boss6__spawnScriptsEasy_5[] = {
    10, 1, 0x447EF, 0, 4, 1, 0x99283, 0x12C000, 4, 1, 0x6ED39, 0x96000, 4, 1, 0xC37CD, 0x12C000, 4, 0, 0x447EF, 0x1C2000, 4, 1, 0x99283, 0x12C000, 0xFFFF,
    2, 0, 0,
};
static const u32 Boss6__spawnScriptsEasy_6[] = { 10, 1, 0x99283, 0, 4, 1, 0x6ED39, 0x1C2000, 4, 0, 0x447EF, 0x1C2000, 4, 0, 0xC37CD, 0x12C000, 4, 1, 0x6ED39, 0x12C000, 0xFFFF, 2, 0, 0 };
const void *const Boss6__spawnScriptsEasy[BOSS6_SPAWN_SCRIPT_COUNT] = {
    Boss6__spawnScriptsEasy_0, Boss6__spawnScriptsEasy_1, Boss6__spawnScriptsEasy_2, Boss6__spawnScriptsEasy_3, Boss6__spawnScriptsEasy_4,
    Boss6__spawnScriptsEasy_5, Boss6__spawnScriptsEasy_6,
};
const void *const Boss6__spawnScripts[BOSS6_SPAWN_SCRIPT_COUNT] = {
    Boss6__spawnScriptsEasy_0, Boss6__spawnScriptsEasy_1, Boss6__spawnScriptsEasy_2, Boss6__spawnScriptsEasy_3, Boss6__spawnScriptsEasy_4,
    Boss6__spawnScriptsEasy_5, Boss6__spawnScriptsEasy_6,
};
#else
extern const void *const Boss6__spawnScriptsEasy[BOSS6_SPAWN_SCRIPT_COUNT];
extern const void *const Boss6__spawnScripts[BOSS6_SPAWN_SCRIPT_COUNT];
#endif

// --------------------
// FUNCTION DECLS
// --------------------

// parts of boss6 that are written in other files

void Boss6__StartHitFlash(Boss6 *work);
BOOL Boss6__TurnTo(Boss6 *work, u16 step);
BOOL Boss6__MoveToCenter(Boss6 *work, fx32 accel, fx32 stopSpeed, fx32 maxSpeed, fx32 arriveDistance);
void Boss6__ProcessPlatformAttacks(Boss6 *work);
void Boss6__State_Active(Boss6 *work);
void Boss6__Destructor(Task *task);
void Boss6__Draw(void);
BOOL Boss6__ShouldDraw(Boss6 *work);
void Boss6__Collide(void);
void Boss6__OnDefend_Weak(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss6__BouncePlayer(Boss6 *work, OBS_RECT_WORK *bossRect, Player *player, OBS_RECT_WORK *playerRect);
void Boss6__Action_Init(Boss6 *work);
void Boss6__Action_Idle(Boss6 *work, u16 delay);
void Boss6__Action_SpawnEnemiesA(Boss6 *work);
void Boss6__Action_SpawnEnemiesB(Boss6 *work, const Boss6AttackPattern *pattern);
void Boss6__Action_Dive(Boss6 *work);
void Boss6__Action_Shoot(Boss6 *work);
void Boss6__Action_Hit(Boss6 *work);
void Boss6__Action_Die(Boss6 *work);
void Boss6__BossState_WaitStart(Boss6 *work);
void Boss6__BossState_StartIdle(Boss6 *work);
void Boss6__BossState_Idle(Boss6 *work);
void Boss6__BossState_ChooseAttack(Boss6 *work);
void Boss6__PickSpinTarget(Boss6SpawnA *spawnA);
void Boss6__ProcessSpin(Boss6SpawnA *spawnA);
BOOL Boss6__StopSpin(Boss6SpawnA *spawnA);
void Boss6__ApplySpin(Boss6 *work);
BOOL Boss6__CanSpawnEnemyA(Boss6SpawnA *spawnA);
void Boss6__SpawnNextEnemyA(Boss6 *work);
void Boss6__BossState_InitSpawnA(Boss6 *work);
void Boss6__BossState_StartSpawnA(Boss6 *work);
void Boss6__BossState_WindUpSpawnA(Boss6 *work);
void Boss6__BossState_SpawningA(Boss6 *work);
void Boss6__BossState_EndSpawnA(Boss6 *work);
void Boss6__BossState_FinishSpawnA(Boss6 *work);
BOOL Boss6__ProcessTurn(Boss6SpawnB *spawnB);
void Boss6__ApplyTurn(Boss6 *work);
BOOL Boss6__StopTurn(Boss6SpawnB *spawnB);
u16 Boss6__GetSweepAngle(Boss6SpawnB *spawnB);
fx32 Boss6__GetSweepOffsetX(Boss6SpawnB *spawnB);
void Boss6__BossState_InitSpawnB(Boss6 *work);
void Boss6__BossState_StartSpawnB(Boss6 *work);
void Boss6__BossState_WindUpSpawnB(Boss6 *work);
void Boss6__BossState_StartSweep(Boss6 *work);
void Boss6__BossState_Sweeping(Boss6 *work);
void Boss6__BossState_EndSpawnB(Boss6 *work);
void Boss6__BossState_FinishSpawnB(Boss6 *work);
void Boss6__BossState_InitDive(Boss6 *work);
void Boss6__BossState_StartDive(Boss6 *work);
void Boss6__BossState_DiveRise(Boss6 *work);
void Boss6__BossState_StartDiveLeave(Boss6 *work);
void Boss6__BossState_DiveLeave(Boss6 *work);
void Boss6__BossState_StartTackle(Boss6 *work);
void Boss6__BossState_Tackle(Boss6 *work);
void Boss6__BossState_StartDiveReturn(Boss6 *work);
void Boss6__BossState_DiveReturn(Boss6 *work);
void Boss6__BossState_DiveSettle(Boss6 *work);
BOOL Boss6__AimAtPlayer(Boss6 *work);
void Boss6__BossState_InitShoot(Boss6 *work);
void Boss6__BossState_StartShoot(Boss6 *work);
void Boss6__BossState_Aim(Boss6 *work);
void Boss6__BossState_Fire(Boss6 *work);
void Boss6__BossState_StartRecoil(Boss6 *work);
void Boss6__BossState_Recoil(Boss6 *work);
void Boss6__BossState_ReturnFromShot(Boss6 *work);
void Boss6__ProcessShake(Boss6 *work, Boss6Hit *hit);
void Boss6__ProcessSway(Boss6 *work, Boss6Hit *hit);
void Boss6__BossState_InitHit(Boss6 *work);
void Boss6__BossState_StartKnockback(Boss6 *work);
void Boss6__BossState_Knockback(Boss6 *work);
void Boss6__BossState_Dazed(Boss6 *work);
void Boss6__BossState_Recover(Boss6 *work);
void Boss6__BossState_ReturnFromHit(Boss6 *work);
void Boss6__BossState_InitDie(Boss6 *work);
void Boss6__BossState_DieWait(Boss6 *work);
void Boss6__BossState_StartDieFade(Boss6 *work);
void Boss6__BossState_DieBlasts(Boss6 *work);
void Boss6__BossState_StartExplode(Boss6 *work);
void Boss6__BossState_DieFadeOut(Boss6 *work);
void Boss6__BossState_DieDone(Boss6 *work);

// --------------------
// INLINE FUNCTIONS
// --------------------

// moves a value towards a target by a step a frame, without going past it
RUSH_INLINE void Boss6__Approach(fx32 *value, fx32 target, fx32 step)
{
    if (*value < target)
    {
        if (target - *value <= step)
            *value = target;
        else
            *value += step;
    }
    else if (*value > target)
    {
        if (*value - target > step)
            *value -= step;
        else
            *value = target;
    }
}

// builds the model's rotation so that it faces a direction, with its head up
RUSH_INLINE void Boss6__SetFacing(Boss6 *work, const VecFx32 *up, VecFx32 *forward)
{
    VecFx32 side;
    VecFx32 top;

    VEC_CrossProduct(up, forward, &side);
    VEC_Normalize(&side, &side);
    VEC_CrossProduct(forward, &side, &top);

    VecFx32 *rows = (VecFx32 *)&work->aniBody.ani.work.rotation;
    rows[0]       = side;
    rows[1]       = top;
    rows[2]       = *forward;
}

// --------------------
// FUNCTIONS
// --------------------

// Flashes the boss's palettes for a while after a hit.
NONMATCH_FUNC void Boss6__StartHitFlash(Boss6 *work)
{
#ifdef NON_MATCHING
    BossHelpers__SetPaletteAnimations(work->aniPalette, BOSS6_BODY_PALETTES, 1, TRUE);
    work->paletteTimer = BOSS6_HIT_FLASH_FRAMES;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x94
	mov r2, #1
	mov r3, r2
	add r0, r0, #0x400
	mov r1, #0xc
	bl BossHelpers__SetPaletteAnimations
	add r0, r4, #0x400
	mov r1, #0x3c
	strh r1, [r0, #0x1c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Turns the boss back towards facing the player's side; TRUE once it does.
NONMATCH_FUNC BOOL Boss6__TurnTo(Boss6 *work, u16 step)
{
#ifdef NON_MATCHING
    VecFx32 up      = { 0, FLOAT_TO_FX32(1.0), 0 };
    VecFx32 forward = { 0, 0, FLOAT_TO_FX32(1.0) };
    VecFx32 current = ((VecFx32 *)&work->aniBody.ani.work.rotation)[2];

    BOOL done = VecMath__TurnToVector(&((VecFx32 *)&work->aniBody.ani.work.rotation)[2], &forward, step, &current);
    Boss6__SetFacing(work, &up, &current);

    return done;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x3c
	ldr r2, =_02178878
	add r3, sp, #0x30
	mov r5, r0
	mov ip, r1
	ldmia r2, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, =_02178818
	add r6, sp, #0x24
	ldmia r0, {r0, r1, r2}
	add r3, sp, #0
	add r4, r5, #0x650
	stmia r6, {r0, r1, r2}
	ldmia r4, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r4
	mov r1, r6
	mov r2, ip
	bl VecMath__TurnToVector
	mov r4, r0
	add r0, sp, #0x30
	add r1, sp, #0
	add r2, sp, #0x18
	bl VEC_CrossProduct
	add r0, sp, #0x18
	mov r1, r0
	bl VEC_Normalize
	add r0, sp, #0
	add r1, sp, #0x18
	add r2, sp, #0xc
	bl VEC_CrossProduct
	add r0, r5, #0x238
	add r6, r0, #0x400
	add r0, r5, #0x244
	add r3, r5, #0x650
	add r1, sp, #0x18
	add ip, r0, #0x400
	ldmia r1, {r0, r1, r2}
	stmia r6, {r0, r1, r2}
	add lr, sp, #0xc
	ldmia lr, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	add r5, sp, #0
	ldmia r5, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r4
	add sp, sp, #0x3c
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Flies the boss back to its place in the middle; TRUE once it has stopped there.
NONMATCH_FUNC BOOL Boss6__MoveToCenter(Boss6 *work, fx32 accel, fx32 stopSpeed, fx32 maxSpeed, fx32 arriveDistance)
{
#ifdef NON_MATCHING
    VecFx32 weak;
    VecFx32 target;
    BOOL arrived = TRUE;

    weak.x = work->mtxBodyWeak.m[3][0];
    weak.y = -work->mtxBodyWeak.m[3][1];
    weak.z = work->mtxBodyWeak.m[3][2];

    Boss6Stage *stage = BOSS6_STAGE_WORK();
    target.x          = BOSS6_CENTER_X;
    target.y          = -stage->groundHeight - BOSS6_ENTRY_HEIGHT;
    target.z          = BOSS6_CENTER_Z;

    fx32 *velocity = &work->gameWork.objWork.velocity.x;
    for (s32 i = 0; i < 3; i++)
    {
        fx32 current = ((fx32 *)&weak)[i];
        fx32 goal    = ((fx32 *)&target)[i];

        velocity[i] = BossHelpers__Math__Func_20392BC(current, goal, velocity[i], accel, stopSpeed, maxSpeed, arriveDistance);

        if (MATH_ABS(goal - current) > arriveDistance || MATH_ABS(velocity[i]) > stopSpeed)
            arrived = FALSE;
        else
            velocity[i] = 0;
    }

    return arrived;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x28
	ldr r6, =Boss6Stage__Singleton
	ldr r9, [r0, #0x45c]
	ldr r5, [r0, #0x458]
	rsb ip, r9, #0
	ldr r8, [r0, #0x460]
	add r4, r0, #0x98
	ldr r7, =0x00083FE0
	mov r11, r1
	mov r1, #1
	str r8, [sp, #0x24]
	ldr r0, [r6, #0]
	mov r10, r2
	mov r9, r3
	str r5, [sp, #0x1c]
	str ip, [sp, #0x20]
	str r7, [sp, #0x10]
	ldr r8, [sp, #0x50]
	str r1, [sp, #0xc]
	bl GetTaskWork_
	ldr r2, [r0, #0x38c]
	mov r1, #0x1e000
	ldr r0, =0xFFDF0080
	rsb r2, r2, #0
	add r0, r2, r0
	str r0, [sp, #0x14]
	str r1, [sp, #0x18]
	mov r5, #0
_02156B40:
	str r10, [sp]
	add r0, sp, #0x10
	ldr r7, [r0, r5, lsl #2]
	str r9, [sp, #4]
	add r0, sp, #0x1c
	str r8, [sp, #8]
	ldr r6, [r0, r5, lsl #2]
	ldr r2, [r4, r5, lsl #2]
	mov r0, r6
	mov r1, r7
	mov r3, r11
	bl BossHelpers__Math__Func_20392BC
	subs r1, r7, r6
	rsbmi r1, r1, #0
	str r0, [r4, r5, lsl #2]
	cmp r8, r1
	blt _02156B98
	ldr r0, [r4, r5, lsl #2]
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r10, r0
	bge _02156BA4
_02156B98:
	mov r0, #0
	str r0, [sp, #0xc]
	b _02156BAC
_02156BA4:
	mov r0, #0
	str r0, [r4, r5, lsl #2]
_02156BAC:
	add r5, r5, #1
	cmp r5, #3
	blt _02156B40
	ldr r0, [sp, #0xc]
	add sp, sp, #0x28
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// While the player is up on a platform, every so often sends one of them after the player.
NONMATCH_FUNC void Boss6__ProcessPlatformAttacks(Boss6 *work)
{
#ifdef NON_MATCHING
    if (Boss6Stage__IsPlayerOnPlatform(work->stage))
        return;

    if (work->actionState != BOSS6_ACTION_IDLE && work->actionState != BOSS6_ACTION_SPAWN_ENEMIES_A && work->actionState != BOSS6_ACTION_SPAWN_ENEMIES_B)
        return;

    if (work->platformTimer == 0)
        return;

    if (--work->platformTimer != 0)
        return;

    work->platformTimer = Boss6Stage__GetPlatformActionDelay(work->stage);

    u32 index = (mtMathRand() & 1) != 0 ? 0 : 1;
    if (!Boss6Stage__IsPlatformBusy(work->stage))
    {
        Boss6Platform *platform = work->stage->platforms[index];
        switch (mtMathRand() & 1)
        {
            case 0:
                Boss6Platform__Action_Follow(platform, Boss6Stage__GetPlatformMoveConfig(work->stage));
                break;

            case 1: {
                u16 first  = mtMathRand();
                u16 second = mtMathRand();
                Boss6Platform__Action_Attack(platform, second & 1, first & 1, Boss6Stage__GetPlatformAttackConfig(work->stage));
                break;
            }
        }
    }

    work->platformToggle = !work->platformToggle;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r5, r0
	ldr r0, [r5, #0x370]
	bl Boss6Stage__IsPlayerOnPlatform
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r0, [r5, #0x3c0]
	cmp r0, #1
	cmpne r0, #2
	cmpne r0, #3
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	add r0, r5, #0x400
	ldrh r1, [r0, #0x2c]
	cmp r1, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	sub r1, r1, #1
	strh r1, [r0, #0x2c]
	ldrh r0, [r0, #0x2c]
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r0, [r5, #0x370]
	bl Boss6Stage__GetPlatformActionDelay
	add r1, r5, #0x400
	strh r0, [r1, #0x2c]
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	tst r0, #1
	str r1, [r2]
	movne r6, #0
	ldr r0, [r5, #0x370]
	moveq r6, #1
	bl Boss6Stage__IsPlatformBusy
	cmp r0, #0
	bne _02156D0C
	ldr r3, =_mt_math_rand
	ldr r4, [r5, #0x370]
	ldr r2, [r3, #0]
	ldr r0, =0x00196225
	ldr r1, =0x3C6EF35F
	add r4, r4, r6, lsl #2
	mla ip, r2, r0, r1
	mov r2, ip, lsr #0x10
	mov r2, r2, lsl #0x10
	ldr r4, [r4, #0x374]
	mov r2, r2, lsr #0x10
	str ip, [r3]
	ands r2, r2, #1
	beq _02156CB4
	cmp r2, #1
	beq _02156CCC
	b _02156D0C
_02156CB4:
	ldr r0, [r5, #0x370]
	bl Boss6Stage__GetPlatformMoveConfig
	mov r1, r0
	mov r0, r4
	bl Boss6Platform__Action_Follow
	b _02156D0C
_02156CCC:
	mla r2, ip, r0, r1
	mla r0, r2, r0, r1
	str r0, [r3]
	mov r1, r2, lsr #0x10
	mov r0, r0, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r2, r0, lsl #0x10
	ldr r0, [r5, #0x370]
	mov r6, r1, lsr #0x10
	mov r7, r2, lsr #0x10
	bl Boss6Stage__GetPlatformAttackConfig
	mov r3, r0
	mov r0, r4
	and r1, r7, #1
	and r2, r6, #1
	bl Boss6Platform__Action_Attack
_02156D0C:
	ldr r0, [r5, #0x430]
	cmp r0, #0
	moveq r0, #1
	streq r0, [r5, #0x430]
	movne r0, #0
	strne r0, [r5, #0x430]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Each frame: runs the current action, the platform attacks, the sway, the hit flash and the screen shake.
NONMATCH_FUNC void Boss6__State_Active(Boss6 *work)
{
#ifdef NON_MATCHING
    work->bossState(work);
    Boss6__ProcessPlatformAttacks(work);

    // only ever settles from above: the original's branch to grow it sits behind the same test and never runs
    if (work->wobble.scale > FLOAT_TO_FX32(1.0))
    {
        if (work->wobble.scale - FLOAT_TO_FX32(1.0) > BOSS6_SCALE_STEP)
            work->wobble.scale -= BOSS6_SCALE_STEP;
        else
            work->wobble.scale = FLOAT_TO_FX32(1.0);
    }

    Boss6Wobble__Process(&work->wobble);
    work->gameWork.objWork.flow = work->wobble.velocity;

    if (work->paletteTimer != 0)
    {
        if (--work->paletteTimer == 0)
            BossHelpers__SetPaletteAnimations(work->aniPalette, BOSS6_BODY_PALETTES, 0, FALSE);
    }

    fx32 shakeY = GetScreenShakeOffsetY();
    fx32 shakeX = GetScreenShakeOffsetX();
    BossArena__SetNextPos(BossArena__GetCamera(1), FX_Mul(shakeX, FLOAT_TO_FX32(1.0)), FX_Mul(shakeY, FLOAT_TO_FX32(1.0)), 0);

    shakeY = GetScreenShakeOffsetY();
    shakeX = GetScreenShakeOffsetX();
    BossArena__SetNextPos(BossArena__GetCamera(2), FX_Mul(shakeX, FLOAT_TO_FX32(1.0)), FX_Mul(shakeY, FLOAT_TO_FX32(1.0)), 0);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r1, [r4, #0x3bc]
	blx r1
	mov r0, r4
	bl Boss6__ProcessPlatformAttacks
	ldr r1, [r4, #0x408]
	cmp r1, #0x1000
	ble _02156D94
	bge _02156D78
	rsb r0, r1, #0x1000
	cmp r0, #8
	addgt r0, r1, #8
	strgt r0, [r4, #0x408]
	movle r0, #0x1000
	strle r0, [r4, #0x408]
	b _02156D94
_02156D78:
	ble _02156D94
	sub r0, r1, #0x1000
	cmp r0, #8
	subgt r0, r1, #8
	strgt r0, [r4, #0x408]
	movle r0, #0x1000
	strle r0, [r4, #0x408]
_02156D94:
	add r0, r4, #0x3c4
	bl Boss6Wobble__Process
	add r0, r4, #0x3dc
	add r3, r4, #0xb0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r0, r4, #0x400
	ldrh r1, [r0, #0x1c]
	cmp r1, #0
	beq _02156DE8
	sub r1, r1, #1
	strh r1, [r0, #0x1c]
	ldrh r0, [r0, #0x1c]
	cmp r0, #0
	bne _02156DE8
	add r0, r4, #0x94
	mov r2, #0
	mov r3, r2
	add r0, r0, #0x400
	mov r1, #0xc
	bl BossHelpers__SetPaletteAnimations
_02156DE8:
	bl GetScreenShakeOffsetY
	mov r4, r0
	bl GetScreenShakeOffsetX
	mov r5, r0
	mov r0, #1
	bl BossArena__GetCamera
	mov r1, r5, asr #0x1f
	mov r1, r1, lsl #0xc
	orr r1, r1, r5, lsr #20
	mov r3, #0
	mov r2, #0x800
	adds ip, r2, r5, lsl #12
	adc r5, r1, #0
	mov r1, ip, lsr #0xc
	orr r1, r1, r5, lsl #20
	adds r2, r2, r4, lsl #12
	mov r2, r2, lsr #0xc
	mov r5, r4, asr #0x1f
	mov r5, r5, lsl #0xc
	orr r5, r5, r4, lsr #20
	adc r4, r5, #0
	orr r2, r2, r4, lsl #20
	bl BossArena__SetNextPos
	bl GetScreenShakeOffsetY
	mov r4, r0
	bl GetScreenShakeOffsetX
	mov r5, r0
	mov r0, #2
	bl BossArena__GetCamera
	mov r1, r5, asr #0x1f
	mov r1, r1, lsl #0xc
	orr r1, r1, r5, lsr #20
	mov r3, #0
	mov r2, #0x800
	adds lr, r2, r5, lsl #12
	adc ip, r1, #0
	mov r1, lr, lsr #0xc
	orr r1, r1, ip, lsl #20
	adds r2, r2, r4, lsl #12
	mov r2, r2, lsr #0xc
	mov ip, r4, asr #0x1f
	mov ip, ip, lsl #0xc
	orr ip, ip, r4, lsr #20
	adc r4, ip, #0
	orr r2, r2, r4, lsl #20
	bl BossArena__SetNextPos
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Releases the boss's models, palettes and sound.
NONMATCH_FUNC void Boss6__Destructor(Task *task)
{
#ifdef NON_MATCHING
    Boss6 *work = TaskGetWork(task, Boss6);

    BossHelpers__ReleaseAnimation(&work->aniBody);
    AnimatorMDL__Release(&work->aniBody.ani);
    BossHelpers__ReleaseAnimation(&work->aniShadow[0]);
    AnimatorMDL__Release(&work->aniShadow[0].ani);
    BossHelpers__ReleaseAnimation(&work->aniShadow[1]);
    AnimatorMDL__Release(&work->aniShadow[1].ani);

    for (s32 i = 0; i < BOSS6_BODY_PALETTES; i++)
        ReleasePaletteAnimator(&work->aniPalette[i]);

    FreeSndHandle(work->sndHandle);
    GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r4, r0
	bl GetTaskWork_
	mov r5, r0
	add r0, r5, #0x214
	add r0, r0, #0x400
	bl BossHelpers__ReleaseAnimation
	add r0, r5, #0x214
	add r0, r0, #0x400
	bl AnimatorMDL__Release
	add r0, r5, #0x790
	bl BossHelpers__ReleaseAnimation
	add r0, r5, #0x790
	bl AnimatorMDL__Release
	add r0, r5, #0x10c
	add r0, r0, #0x800
	bl BossHelpers__ReleaseAnimation
	add r0, r5, #0x10c
	add r0, r0, #0x800
	bl AnimatorMDL__Release
	add r0, r5, #0x94
	add r7, r0, #0x400
	mov r6, #0
_02156F00:
	mov r0, r7
	bl ReleasePaletteAnimator
	add r6, r6, #1
	cmp r6, #0xc
	add r7, r7, #0x20
	blt _02156F00
	ldr r0, [r5, #0xa88]
	bl FreeSndHandle
	mov r0, r4
	bl GameObject__Destructor
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Draws the boss, records where its weak point and cannon are, and casts its shadow.
NONMATCH_FUNC void Boss6__Draw(void)
{
#ifdef NON_MATCHING
    Boss6 *work = TaskGetWorkCurrent(Boss6);

    if (!Boss6__ShouldDraw(work))
        work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;

    StageTask__Draw3D(&work->gameWork.objWork, &work->aniBody.ani.work);

    if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW) == 0)
    {
        BossHelpers__Model__SetMatrixMode(30, &work->mtxBodyWeak);
        BossHelpers__Model__SetMatrixMode(29, &work->mtxBodyMuzzle);
        Boss6Stage__DrawShadow(&work->gameWork.objWork, &work->aniShadow[0].ani, &work->aniShadow[1].ani, 0xF000);
    }

    work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

    for (s32 i = 0; i < BOSS6_BODY_PALETTES; i++)
    {
        AnimatePalette(&work->aniPalette[i]);
        DrawAnimatedPalette(&work->aniPalette[i]);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	add r5, r4, #0x214
	bl Boss6__ShouldDraw
	cmp r0, #0
	ldreq r0, [r4, #0x20]
	add r1, r5, #0x400
	orreq r0, r0, #0x20
	streq r0, [r4, #0x20]
	mov r0, r4
	bl StageTask__Draw3D
	ldr r0, [r4, #0x20]
	tst r0, #0x20
	bne _02156FA0
	add r0, r4, #0x34
	add r1, r0, #0x400
	mov r0, #0x1e
	bl BossHelpers__Model__SetMatrixMode
	add r0, r4, #0x64
	add r1, r0, #0x400
	mov r0, #0x1d
	bl BossHelpers__Model__SetMatrixMode
	add r2, r4, #0x10c
	mov r0, r4
	add r1, r4, #0x790
	add r2, r2, #0x800
	mov r3, #0xf000
	bl Boss6Stage__DrawShadow
_02156FA0:
	ldr r1, [r4, #0x20]
	add r0, r4, #0x94
	bic r1, r1, #0x20
	str r1, [r4, #0x20]
	add r5, r0, #0x400
	mov r4, #0
_02156FB8:
	mov r0, r5
	bl AnimatePalette
	mov r0, r5
	bl DrawAnimatedPalette
	add r4, r4, #1
	cmp r4, #0xc
	add r5, r5, #0x20
	blt _02156FB8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// The boss is only drawn on one screen, except in the actions that take it across both.
NONMATCH_FUNC BOOL Boss6__ShouldDraw(Boss6 *work)
{
#ifdef NON_MATCHING
    BOOL draw = FALSE;

    if (work->hasDrawn)
    {
        if (work->actionState == BOSS6_ACTION_DIVE || work->actionState == BOSS6_ACTION_HIT || work->actionState == BOSS6_ACTION_DIE)
            draw = TRUE;
        else if (SwapBuffer3D_GetPrimaryScreen() != SWAPBUFFER3D_PRIMARY_BOTTOM)
            draw = TRUE;
    }
    else
    {
        draw           = TRUE;
        work->hasDrawn = TRUE;
    }

    return draw;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, [r0, #0x420]
	mov r4, #0
	cmp r1, #0
	beq _0215701C
	ldr r0, [r0, #0x3c0]
	cmp r0, #4
	cmpne r0, #6
	cmpne r0, #7
	bne _0215700C
	mov r4, #1
	b _02157024
_0215700C:
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	movne r4, #1
	b _02157024
_0215701C:
	mov r4, #1
	str r4, [r0, #0x420]
_02157024:
	mov r0, r4
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Checks the boss's two boxes against the player: the body and the weak point.
NONMATCH_FUNC void Boss6__Collide(void)
{
#ifdef NON_MATCHING
    Boss6 *work = TaskGetWorkCurrent(Boss6);

    if ((work->gameWork.objWork.flag & (STAGE_TASK_FLAG_DESTROYED | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME)) != 0)
        return;

    if ((work->gameWork.objWork.flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) != 0)
        return;

    if ((work->gameWork.colliders[0].flag & OBS_RECT_WORK_FLAG_ENABLED) != 0)
        StageTask__HandleCollider(work->gameWork.colliders[0].parent, &work->gameWork.colliders[0]);

    if ((work->gameWork.colliders[1].flag & OBS_RECT_WORK_FLAG_ENABLED) != 0)
    {
        BossHelpers__Collision__HandleColliderSimple(&work->gameWork.colliders[1], work->mtxBodyWeak.m[3][0], -work->mtxBodyWeak.m[3][1], work->mtxBodyWeak.m[3][2]);
    }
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
	beq _02157064
	ldr r0, [r4, #0x234]
	add r1, r4, #0x218
	bl StageTask__HandleCollider
_02157064:
	ldr r0, [r4, #0x270]
	tst r0, #4
	ldmeqia sp!, {r4, pc}
	ldr r2, [r4, #0x45c]
	ldr r1, [r4, #0x458]
	ldr r3, [r4, #0x460]
	add r0, r4, #0x258
	rsb r2, r2, #0
	bl BossHelpers__Collision__HandleColliderSimple
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// The player hit the weak point: bounce them off, take health and react (recoil, or die if it was stunned).
NONMATCH_FUNC void Boss6__OnDefend_Weak(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Player *player = (Player *)rect1->parent;
    Boss6 *work    = (Boss6 *)rect2->parent;

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
        return;

    Boss6__BouncePlayer(work, rect2, player, rect1);

    Boss6Stage__AddHitCount(work->stage);
    if (Boss6Stage__GetHitCount(work->stage) >= 2)
        Boss6Stage__SetPlayerOnPlatform(work->stage);

    Boss6Phase phase = Boss6Stage__GetPhase(work->stage);

    fx32 multiplier = Boss6Stage__GetDamageMultiplier(work->stage);
    s32 damage      = FX_Mul(Boss6Stage__GetBossDmg(), multiplier);
    work->stage->health -= damage;

    if (work->stage->health <= 0)
    {
        if (work->actionState == BOSS6_ACTION_HIT)
        {
            work->stage->health = 0;
            Boss6__Action_Die(work);
        }
        else
        {
            // only a stunned boss can be finished off: it keeps one point and is knocked back
            work->stage->health = 1;
            Boss6__Action_Hit(work);
            Boss6__StartHitFlash(work);
            BossFX__CreateHitA(BOSSFX3D_FLAG_NONE, player->objWork.position.x, -player->objWork.position.y, player->objWork.position.z);
            PlaySfxEx(NULL, -1, -1, -1, 0, BOSS6_SFX_HIT_BIG);
        }
    }
    else
    {
        Boss6__StartHitFlash(work);
        BossFX__CreateHitA(BOSSFX3D_FLAG_NONE, player->objWork.position.x, -player->objWork.position.y, player->objWork.position.z);
        PlaySfxEx(NULL, -1, -1, -1, 0, BOSS6_SFX_HIT);
        NNS_SndPlayerSetTrackPitch(&gDefaultSfxPlayer, 0xFFFF, (Boss6Stage__GetHitLevel(work->stage) - 1) * 0x40);
    }

    UpdateBossHealthHUD(work->stage->health);

    Boss6Phase newPhase = Boss6Stage__GetPhase(work->stage);
    if (phase == newPhase)
        return;

    if (work->platformTimer == 0)
    {
        work->platformTimer = Boss6Stage__GetPlatformActionDelay(work->stage);
        if (work->platformTimer != 0)
            work->platformTimer = 1;
    }

    if (newPhase >= BOSS6_PHASE_3)
        ChangeBossBGMVariant(TRUE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r3, r0
	ldr r5, [r3, #0x1c]
	ldr r4, [r1, #0x1c]
	ldrh r0, [r5, #0]
	cmp r0, #1
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r0, r4
	mov r2, r5
	bl Boss6__BouncePlayer
	ldr r0, [r4, #0x370]
	bl Boss6Stage__AddHitCount
	ldr r0, [r4, #0x370]
	bl Boss6Stage__GetHitCount
	cmp r0, #2
	blo _021570DC
	ldr r0, [r4, #0x370]
	bl Boss6Stage__SetPlayerOnPlatform
_021570DC:
	ldr r0, [r4, #0x370]
	bl Boss6Stage__GetPhase
	mov r6, r0
	ldr r0, [r4, #0x370]
	bl Boss6Stage__GetDamageMultiplier
	mov r7, r0
	bl Boss6Stage__GetBossDmg
	smull r2, r1, r0, r7
	adds r2, r2, #0x800
	ldr r0, [r4, #0x370]
	adc r1, r1, #0
	add r0, r0, #0x300
	mov r3, r2, lsr #0xc
	ldrsh ip, [r0, #0x80]
	orr r3, r3, r1, lsl #20
	mov r2, #0
	sub r1, ip, r3
	strh r1, [r0, #0x80]
	ldr r0, [r4, #0x370]
	add r1, r0, #0x300
	ldrsh r0, [r1, #0x80]
	cmp r0, #0
	bgt _021571A8
	ldr r0, [r4, #0x3c0]
	cmp r0, #6
	bne _02157154
	mov r0, r4
	strh r2, [r1, #0x80]
	bl Boss6__Action_Die
	b _02157200
_02157154:
	mov r2, #1
	mov r0, r4
	strh r2, [r1, #0x80]
	bl Boss6__Action_Hit
	mov r0, r4
	bl Boss6__StartHitFlash
	ldr r0, [r5, #0x48]
	ldr r1, [r5, #0x44]
	ldr r3, [r5, #0x4c]
	rsb r2, r0, #0
	mov r0, #0
	bl BossFX__CreateHitA
	mov r0, #0
	str r0, [sp]
	mov r1, #0xce
	str r1, [sp, #4]
	sub r1, r1, #0xcf
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	b _02157200
_021571A8:
	mov r0, r4
	bl Boss6__StartHitFlash
	ldr r0, [r5, #0x48]
	ldr r1, [r5, #0x44]
	rsb r2, r0, #0
	ldr r3, [r5, #0x4c]
	mov r0, #0
	bl BossFX__CreateHitA
	mov r3, #0x8c
	mov r0, #0
	sub r1, r3, #0x8d
	stmia sp, {r0, r3}
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, [r4, #0x370]
	bl Boss6Stage__GetHitLevel
	sub r0, r0, #1
	mov r2, r0, lsl #6
	ldr r0, =gDefaultSfxPlayer
	ldr r1, =0x0000FFFF
	bl NNS_SndPlayerSetTrackPitch
_02157200:
	ldr r0, [r4, #0x370]
	add r0, r0, #0x300
	ldrsh r0, [r0, #0x80]
	bl UpdateBossHealthHUD
	ldr r0, [r4, #0x370]
	bl Boss6Stage__GetPhase
	mov r5, r0
	cmp r6, r5
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	add r0, r4, #0x400
	ldrh r0, [r0, #0x2c]
	cmp r0, #0
	bne _02157258
	ldr r0, [r4, #0x370]
	bl Boss6Stage__GetPlatformActionDelay
	add r1, r4, #0x400
	strh r0, [r1, #0x2c]
	ldrh r0, [r1, #0x2c]
	cmp r0, #0
	movne r0, #1
	strneh r0, [r1, #0x2c]
_02157258:
	cmp r5, #2
	addlo sp, sp, #8
	ldmloia sp!, {r3, r4, r5, r6, r7, pc}
	mov r0, #1
	bl ChangeBossBGMVariant
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Sends the player flying away from the boss, at an angle set by where they hit it.
NONMATCH_FUNC void Boss6__BouncePlayer(Boss6 *work, OBS_RECT_WORK *bossRect, Player *player, OBS_RECT_WORK *playerRect)
{
#ifdef NON_MATCHING
    u16 angle = FX_Atan2Idx(work->gameWork.objWork.position.x - player->objWork.position.x, work->gameWork.objWork.position.y - player->objWork.position.y);

    u16 limit = Boss6Stage__GetHitAngleLimit(work->stage);
    if (limit > angle)
        angle = limit;
    else if (angle > (u16)-limit)
        angle = -limit;

    u16 spread = Boss6Stage__GetHitAngleSpread(work->stage);
    if (angle < 0x2000)
        angle += spread;
    else if (angle > 0xE000)
        angle -= spread;

    fx32 forceX = Boss6Stage__GetHitForceX(work->stage);
    fx32 forceY = Boss6Stage__GetHitForceY(work->stage);

    StageTask *parent = bossRect->parent;
    fx32 x            = parent->position.x + bossRect->rect.pos.x;
    fx32 y            = parent->position.y + bossRect->rect.pos.y;

    Player__Action_Spring(player, -FX_Mul(forceX, SinFX(angle)), -FX_Mul(forceY, CosFX(angle)));

    // the boxes are pushed apart so that the player doesn't hit it again on the way out
    if (angle < 0x8000)
    {
        player->objWork.flow.x = (x + FX32_FROM_WHOLE(bossRect->rect.left)) - (player->objWork.position.x + FX32_FROM_WHOLE(playerRect->rect.right));
        if (player->objWork.flow.x > -0xA000)
            player->objWork.flow.x = -0xA000;
    }
    else
    {
        player->objWork.flow.x = (x + FX32_FROM_WHOLE(bossRect->rect.right)) - (player->objWork.position.x + FX32_FROM_WHOLE(playerRect->rect.left));
        if (player->objWork.flow.x < 0xA000)
            player->objWork.flow.x = 0xA000;
    }

    if (angle >= 0x4000 && angle < 0xC000)
    {
        player->objWork.flow.y = (y + FX32_FROM_WHOLE(bossRect->rect.bottom)) - (player->objWork.position.y + FX32_FROM_WHOLE(playerRect->rect.top));
        if (player->objWork.flow.y < 0xA000)
            player->objWork.flow.y = 0xA000;
    }
    else
    {
        player->objWork.flow.y = (y + FX32_FROM_WHOLE(bossRect->rect.top)) - (player->objWork.position.y + FX32_FROM_WHOLE(playerRect->rect.bottom));
        if (player->objWork.flow.y > -0xA000)
            player->objWork.flow.y = -0xA000;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	mov r6, r0
	mov r9, r2
	ldr r5, [r6, #0x44]
	ldr r0, [r9, #0x44]
	ldr r4, [r6, #0x48]
	ldr r2, [r9, #0x48]
	mov r10, r1
	sub r0, r5, r0
	sub r1, r4, r2
	mov r8, r3
	bl FX_Atan2Idx
	mov r5, r0
	ldr r0, [r6, #0x370]
	bl Boss6Stage__GetHitAngleLimit
	cmp r0, r5
	movhi r5, r0
	bhi _021572D8
	rsb r0, r0, #0
	mov r0, r0, lsl #0x10
	cmp r5, r0, lsr #16
	mov r0, r0, lsr #0x10
	movhi r5, r0
_021572D8:
	ldr r0, [r6, #0x370]
	bl Boss6Stage__GetHitAngleSpread
	cmp r5, #0x2000
	bhs _021572F8
	add r0, r5, r0
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	b _02157308
_021572F8:
	cmp r5, #0xe000
	subhi r0, r5, r0
	movhi r0, r0, lsl #0x10
	movhi r5, r0, lsr #0x10
_02157308:
	ldr r0, [r6, #0x370]
	bl Boss6Stage__GetHitForceX
	mov r4, r0
	ldr r0, [r6, #0x370]
	bl Boss6Stage__GetHitForceY
	mov r1, r5, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r3, r0
	mov r2, r2, lsl #1
	mov r1, r1, lsl #1
	ldr r7, [r10, #0x1c]
	ldr r0, [r10, #0xc]
	ldr r6, [r7, #0x44]
	ldr ip, [r7, #0x48]
	add r6, r6, r0
	ldr r7, [r10, #0x10]
	mov r0, r9
	add r7, ip, r7
	ldr ip, =FX_SinCosTable_
	ldrsh r2, [ip, r2]
	ldrsh ip, [ip, r1]
	smull r2, r1, r4, r2
	smull ip, r4, r3, ip
	adds r2, r2, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	rsb r1, r2, #0
	adds r3, ip, #0x800
	adc r2, r4, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r2, lsl #20
	rsb r2, r3, #0
	bl Player__Action_Spring
	cmp r5, #0x8000
	bhs _021573D4
	ldrsh r2, [r10, #0]
	ldrsh r0, [r8, #6]
	ldr r1, [r9, #0x44]
	add r2, r6, r2, lsl #12
	add r0, r1, r0, lsl #12
	sub r1, r2, r0
	mov r0, #0xa000
	rsb r0, r0, #0
	str r1, [r9, #0xb0]
	cmp r1, r0
	strgt r0, [r9, #0xb0]
	b _021573FC
_021573D4:
	ldrsh r2, [r10, #6]
	ldrsh r0, [r8, #0]
	ldr r1, [r9, #0x44]
	add r2, r6, r2, lsl #12
	add r0, r1, r0, lsl #12
	sub r0, r2, r0
	str r0, [r9, #0xb0]
	cmp r0, #0xa000
	movlt r0, #0xa000
	strlt r0, [r9, #0xb0]
_021573FC:
	cmp r5, #0x4000
	blo _02157438
	cmp r5, #0xc000
	bhs _02157438
	ldrsh r2, [r10, #8]
	ldrsh r0, [r8, #2]
	ldr r1, [r9, #0x48]
	add r2, r7, r2, lsl #12
	add r0, r1, r0, lsl #12
	sub r0, r2, r0
	str r0, [r9, #0xb4]
	cmp r0, #0xa000
	movlt r0, #0xa000
	strlt r0, [r9, #0xb4]
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
_02157438:
	ldrsh r2, [r10, #2]
	ldrsh r0, [r8, #8]
	ldr r1, [r9, #0x48]
	add r2, r7, r2, lsl #12
	add r0, r1, r0, lsl #12
	sub r1, r2, r0
	mov r0, #0xa000
	rsb r0, r0, #0
	str r1, [r9, #0xb4]
	cmp r1, r0
	strgt r0, [r9, #0xb4]
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Starts the boss waiting for the fight to begin.
NONMATCH_FUNC void Boss6__Action_Init(Boss6 *work)
{
#ifdef NON_MATCHING
    work->actionState = BOSS6_ACTION_WAIT;
    work->bossState   = Boss6__BossState_WaitStart;
#else
    // clang-format off
	mov r2, #0
	ldr r1, =Boss6__BossState_WaitStart
	str r2, [r0, #0x3c0]
	str r1, [r0, #0x3bc]
	bx lr
// clang-format on
#endif
}

// Rests for the given frames before choosing the next attack.
NONMATCH_FUNC void Boss6__Action_Idle(Boss6 *work, u16 delay)
{
#ifdef NON_MATCHING
    MI_CpuClear16(&work->action.idle, sizeof(work->action.idle));
    work->action.idle.delay = delay;

    work->actionState = BOSS6_ACTION_IDLE;
    work->bossState   = Boss6__BossState_StartIdle;
    work->bossState(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	mov r4, r1
	add r1, r5, #0x374
	mov r0, #0
	mov r2, #4
	bl MIi_CpuClear16
	add r0, r5, #0x300
	strh r4, [r0, #0x74]
	mov r0, #1
	str r0, [r5, #0x3c0]
	ldr r1, =Boss6__BossState_StartIdle
	mov r0, r5
	str r1, [r5, #0x3bc]
	blx r1
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Picks two to four scripts and releases enemies along them while spinning.
NONMATCH_FUNC void Boss6__Action_SpawnEnemiesA(Boss6 *work)
{
#ifdef NON_MATCHING
    MI_CpuClear16(&work->action.spawnA, sizeof(work->action));

    const void *const *scripts = gameState.difficulty == DIFFICULTY_EASY ? Boss6__spawnScriptsEasy : Boss6__spawnScripts;

    u16 count = 2 + FX_ModS32(mtMathRand(), 3);
    for (u16 i = 0; i < count; i++)
        work->action.spawnA.scripts[i] = scripts[FX_ModS32(mtMathRand(), BOSS6_SPAWN_SCRIPT_COUNT)];

    BossHelpers__Unknown2038AEC__Init(&work->action.spawnA.spawner, (void *)work->action.spawnA.scripts[0], BOSS6_SPAWN_SCRIPT_ID);

    work->actionState = BOSS6_ACTION_SPAWN_ENEMIES_A;
    work->bossState   = Boss6__BossState_InitSpawnA;
    work->bossState(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	add r6, r0, #0x374
	str r0, [sp]
	mov r1, r6
	mov r0, #0
	mov r2, #0x48
	bl MIi_CpuClear16
	ldr r0, =gameState
	ldr r3, =_mt_math_rand
	ldr r0, [r0, #0x18]
	ldr r4, [r3, #0]
	cmp r0, #0
	ldr r0, =0x00196225
	ldr r2, =0x3C6EF35F
	ldreq r7, =Boss6__spawnScriptsEasy
	mla r2, r4, r0, r2
	mov r0, r2, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r1, #3
	mov r0, r0, lsr #0x10
	ldrne r7, =Boss6__spawnScripts
	mov r10, #7
	str r2, [r3]
	bl FX_ModS32
	add r0, r0, #2
	mov r0, r0, lsl #0x10
	movs r8, r0, lsr #0x10
	mov r9, #0
	beq _02157584
	ldr r5, =_mt_math_rand
	ldr r11, =0x00196225
	ldr r4, =0x3C6EF35F
_02157548:
	ldr r0, [r5, #0]
	mov r1, r10
	mla r2, r0, r11, r4
	mov r0, r2, lsr #0x10
	mov r0, r0, lsl #0x10
	str r2, [r5]
	mov r0, r0, lsr #0x10
	bl FX_ModS32
	add r1, r9, #1
	ldr r2, [r7, r0, lsl #2]
	mov r0, r1, lsl #0x10
	str r2, [r6, r9, lsl #2]
	cmp r8, r0, lsr #16
	mov r9, r0, lsr #0x10
	bhi _02157548
_02157584:
	ldr r1, [r6, #0]
	add r0, r6, #0x24
	mov r2, #0x10
	bl BossHelpers__Unknown2038AEC__Init
	ldr r0, [sp]
	mov r1, #2
	str r1, [r0, #0x3c0]
	ldr r2, =Boss6__BossState_InitSpawnA
	mov r1, r0
	str r2, [r1, #0x3bc]
	blx r2
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Sweeps across the screen, leaving the enemies of the given pattern.
NONMATCH_FUNC void Boss6__Action_SpawnEnemiesB(Boss6 *work, const Boss6AttackPattern *pattern)
{
#ifdef NON_MATCHING
    MI_CpuClear16(&work->action.spawnB, sizeof(work->action.spawnB));
    work->action.spawnB.pattern = pattern;

    work->actionState = BOSS6_ACTION_SPAWN_ENEMIES_B;
    work->bossState   = Boss6__BossState_InitSpawnB;
    work->bossState(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	mov r4, r1
	add r1, r5, #0x374
	mov r0, #0
	mov r2, #0xc
	bl MIi_CpuClear16
	ldr r1, =Boss6__BossState_InitSpawnB
	str r4, [r5, #0x374]
	mov r0, #3
	str r0, [r5, #0x3c0]
	mov r0, r5
	str r1, [r5, #0x3bc]
	blx r1
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Leaves upwards and comes back tackling through the arena.
NONMATCH_FUNC void Boss6__Action_Dive(Boss6 *work)
{
#ifdef NON_MATCHING
    work->actionState = BOSS6_ACTION_DIVE;
    work->bossState   = Boss6__BossState_InitDive;
    work->bossState(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov r2, #4
	ldr r1, =Boss6__BossState_InitDive
	str r2, [r0, #0x3c0]
	str r1, [r0, #0x3bc]
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Aims at the player and fires its cannon.
NONMATCH_FUNC void Boss6__Action_Shoot(Boss6 *work)
{
#ifdef NON_MATCHING
    work->actionState = BOSS6_ACTION_SHOOT;
    work->bossState   = Boss6__BossState_InitShoot;
    work->bossState(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov r2, #5
	ldr r1, =Boss6__BossState_InitShoot
	str r2, [r0, #0x3c0]
	str r1, [r0, #0x3bc]
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Knocked back and left open to the final hit.
NONMATCH_FUNC void Boss6__Action_Hit(Boss6 *work)
{
#ifdef NON_MATCHING
    work->actionState = BOSS6_ACTION_HIT;
    work->bossState   = Boss6__BossState_InitHit;
    work->bossState(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov r2, #6
	ldr r1, =Boss6__BossState_InitHit
	str r2, [r0, #0x3c0]
	str r1, [r0, #0x3bc]
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Destroyed.
NONMATCH_FUNC void Boss6__Action_Die(Boss6 *work)
{
#ifdef NON_MATCHING
    work->actionState = BOSS6_ACTION_DIE;
    work->bossState   = Boss6__BossState_InitDie;
    work->bossState(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov r2, #7
	ldr r1, =Boss6__BossState_InitDie
	str r2, [r0, #0x3c0]
	str r1, [r0, #0x3bc]
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Waits for the stage to start the fight.
NONMATCH_FUNC void Boss6__BossState_WaitStart(Boss6 *work)
{
#ifdef NON_MATCHING
    if (work->stage->isActive)
        Boss6__Action_Idle(work, 0);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x370]
	ldr r1, [r1, #0x388]
	cmp r1, #0
	ldmeqia sp!, {r3, pc}
	mov r1, #0
	bl Boss6__Action_Idle
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Closes the body box and opens the weak point for the rest.
NONMATCH_FUNC void Boss6__BossState_StartIdle(Boss6 *work)
{
#ifdef NON_MATCHING
    work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;

    if (work->platformTimer == 0)
        work->platformTimer = Boss6Stage__GetPlatformActionDelay(work->stage);

    work->bossState = Boss6__BossState_Idle;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x230]
	add r0, r4, #0x400
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	orr r1, r1, #4
	str r1, [r4, #0x270]
	ldrh r0, [r0, #0x2c]
	cmp r0, #0
	bne _021576F0
	ldr r0, [r4, #0x370]
	bl Boss6Stage__GetPlatformActionDelay
	add r1, r4, #0x400
	strh r0, [r1, #0x2c]
_021576F0:
	ldr r0, =Boss6__BossState_Idle
	str r0, [r4, #0x3bc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Flies to the middle and waits out the delay.
NONMATCH_FUNC void Boss6__BossState_Idle(Boss6 *work)
{
#ifdef NON_MATCHING
    BOOL arrived = Boss6__MoveToCenter(work, 0xA3, 0xA3, FLOAT_TO_FX32(1.0), 0x10000);

    if (work->action.idle.delay != 0)
    {
        work->action.idle.delay--;
        return;
    }

    if (arrived)
        work->bossState = Boss6__BossState_ChooseAttack;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r1, #0xa3
	mov r5, r0
	mov ip, #0x10000
	mov r2, r1
	mov r3, #0x1000
	str ip, [sp]
	add r4, r5, #0x374
	bl Boss6__MoveToCenter
	add r1, r5, #0x300
	ldrh r1, [r1, #0x74]
	cmp r1, #0
	subne r0, r1, #1
	strneh r0, [r4]
	ldmneia sp!, {r3, r4, r5, pc}
	cmp r0, #0
	ldrne r0, =Boss6__BossState_ChooseAttack
	strne r0, [r5, #0x3bc]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Chooses what to do next: on a platform the player only gets shot at, until the boss has had enough.
NONMATCH_FUNC void Boss6__BossState_ChooseAttack(Boss6 *work)
{
#ifdef NON_MATCHING
    if (Boss6Stage__IsPlayerOnPlatform(work->stage))
    {
        u16 count = Boss6Stage__GetAttackCount(work->stage);
        u16 bonus = Boss6Stage__GetAttackIntervalBonus(work->stage);
        if (work->attackCount < (u16)(count + bonus))
            Boss6__Action_Shoot(work);
        return;
    }

    switch (Boss6Stage__GetNextAttack(work->stage, &work->attackSelector))
    {
        case 0:
            Boss6__Action_SpawnEnemiesA(work);
            break;

        case 1:
            Boss6__Action_SpawnEnemiesB(work, Boss6Stage__GetAttackPattern(work->stage));
            break;

        case 2:
            Boss6__Action_Dive(work);
            break;

        case 3: {
            u32 index               = (mtMathRand() & 1) != 0 ? 0 : 1;
            Boss6Platform *platform = work->stage->platforms[index];
            Boss6Platform__Action_Follow(platform, Boss6Stage__GetPlatformMoveConfig(work->stage));
            break;
        }

        case 4: {
            u32 index               = (mtMathRand() & 1) != 0 ? 0 : 1;
            u16 first               = mtMathRand();
            u16 second              = mtMathRand();
            Boss6Platform *platform = work->stage->platforms[index];
            Boss6Platform__Action_Attack(platform, second & 1, first & 1, Boss6Stage__GetPlatformAttackConfig(work->stage));
            break;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r4, r0
	ldr r0, [r4, #0x370]
	bl Boss6Stage__IsPlayerOnPlatform
	cmp r0, #0
	beq _021577A0
	ldr r0, [r4, #0x370]
	bl Boss6Stage__GetAttackCount
	mov r5, r0
	ldr r0, [r4, #0x370]
	bl Boss6Stage__GetAttackIntervalBonus
	add r1, r4, #0x400
	add r0, r5, r0
	ldrh r1, [r1, #0x24]
	mov r0, r0, lsl #0x10
	cmp r1, r0, lsr #16
	ldmhsia sp!, {r4, r5, r6, pc}
	mov r0, r4
	bl Boss6__Action_Shoot
	ldmia sp!, {r4, r5, r6, pc}
_021577A0:
	add r1, r4, #0x14
	ldr r0, [r4, #0x370]
	add r1, r1, #0x400
	bl Boss6Stage__GetNextAttack
	cmp r0, #4
	addls pc, pc, r0, lsl #2
	ldmia sp!, {r4, r5, r6, pc}
_021577BC:
	b _021577D0
	b _021577E0
	b _021577F8
	b _02157804
	b _02157854
_021577D0:
	ldr r1, =_02178AAC
	mov r0, r4
	bl Boss6__Action_SpawnEnemiesA
	ldmia sp!, {r4, r5, r6, pc}
_021577E0:
	ldr r0, [r4, #0x370]
	bl Boss6Stage__GetAttackPattern
	mov r1, r0
	mov r0, r4
	bl Boss6__Action_SpawnEnemiesB
	ldmia sp!, {r4, r5, r6, pc}
_021577F8:
	mov r0, r4
	bl Boss6__Action_Dive
	ldmia sp!, {r4, r5, r6, pc}
_02157804:
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	tst r0, #1
	movne r1, #0
	ldr r0, [r4, #0x370]
	moveq r1, #1
	add r1, r0, r1, lsl #2
	ldr r4, [r1, #0x374]
	bl Boss6Stage__GetPlatformMoveConfig
	mov r1, r0
	mov r0, r4
	bl Boss6Platform__Action_Follow
	ldmia sp!, {r4, r5, r6, pc}
_02157854:
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r5, r3, r0, r1
	mov r0, r5, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	tst r0, #1
	str r5, [r2]
	ldr r0, =0x00196225
	ldr r1, =0x3C6EF35F
	movne r6, #0
	mla r2, r5, r0, r1
	mla r3, r2, r0, r1
	mov r0, r2, lsr #0x10
	mov r1, r3, lsr #0x10
	ldr ip, [r4, #0x370]
	moveq r6, #1
	add ip, ip, r6, lsl #2
	mov r0, r0, lsl #0x10
	ldr r5, [ip, #0x374]
	ldr r2, =_mt_math_rand
	mov r1, r1, lsl #0x10
	str r3, [r2]
	mov r6, r0, lsr #0x10
	ldr r0, [r4, #0x370]
	mov r4, r1, lsr #0x10
	bl Boss6Stage__GetPlatformAttackConfig
	mov r3, r0
	mov r0, r5
	and r1, r4, #1
	and r2, r6, #1
	bl Boss6Platform__Action_Attack
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Picks the angle to spin to next, on the other side from the last one.
NONMATCH_FUNC void Boss6__PickSpinTarget(Boss6SpawnA *spawnA)
{
#ifdef NON_MATCHING
    u16 angle = (mtMathRand() & BOSS6_SPIN_RANDOM) + BOSS6_SPIN_BASE;

    u16 last = spawnA->targetAngle;
    if (last == 0)
    {
        if ((mtMathRand() & 1) != 0)
            angle = -angle;
    }
    else if ((s16)last > 0)
    {
        angle = -angle;
    }

    spawnA->targetAngle = angle;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r4, =_mt_math_rand
	ldr r2, =0x00196225
	ldr ip, [r4]
	ldr r3, =0x3C6EF35F
	ldr lr, =0x000007FF
	mla r1, ip, r2, r3
	mov ip, r1, lsr #0x10
	mov ip, ip, lsl #0x10
	str r1, [r4]
	and ip, lr, ip, lsr #16
	add ip, ip, #0x31c
	ldrh lr, [r0, #0x42]
	add ip, ip, #0x400
	mov ip, ip, lsl #0x10
	cmp lr, #0
	mov ip, ip, lsr #0x10
	bne _02157964
	mla r2, r1, r2, r3
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	str r2, [r4]
	tst r1, #1
	beq _0215797C
	rsb r1, ip, #0
	mov r1, r1, lsl #0x10
	mov ip, r1, lsr #0x10
	b _0215797C
_02157964:
	mov r1, lr, lsl #0x10
	mov r1, r1, asr #0x10
	cmp r1, #0
	rsbgt r1, ip, #0
	movgt r1, r1, lsl #0x10
	movgt ip, r1, lsr #0x10
_0215797C:
	strh ip, [r0, #0x42]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Spins towards the target angle, picking a new one when it gets there.
NONMATCH_FUNC void Boss6__ProcessSpin(Boss6SpawnA *spawnA)
{
#ifdef NON_MATCHING
    spawnA->angleSpeed = BossHelpers__Math__Func_20392BC((s16)spawnA->angle, (s16)spawnA->targetAngle,
                                                                    (s16)spawnA->angleSpeed, 0xA, 4, 0x5B, 0x222);
    spawnA->angle += (s16)spawnA->angleSpeed;

    if (MATH_ABS((s16)(spawnA->targetAngle - spawnA->angle)) < 0x222)
        Boss6__PickSpinTarget(spawnA);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	mov r1, #4
	str r1, [sp]
	mov r2, #0x5b
	ldr r1, =0x00000222
	str r2, [sp, #4]
	mov r4, r0
	str r1, [sp, #8]
	ldrsh r0, [r4, #0x40]
	ldrsh r1, [r4, #0x42]
	ldrsh r2, [r4, #0x44]
	mov r3, #0xa
	bl BossHelpers__Math__Func_20392BC
	strh r0, [r4, #0x44]
	ldrh r1, [r4, #0x40]
	ldrsh r0, [r4, #0x44]
	add r0, r1, r0
	strh r0, [r4, #0x40]
	ldrh r1, [r4, #0x42]
	ldrh r0, [r4, #0x40]
	sub r0, r1, r0
	mov r0, r0, lsl #0x10
	movs r1, r0, asr #0x10
	ldr r0, =0x00000222
	rsbmi r1, r1, #0
	cmp r1, r0
	addge sp, sp, #0xc
	ldmgeia sp!, {r3, r4, pc}
	mov r0, r4
	bl Boss6__PickSpinTarget
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Spins back to facing forward; TRUE once it has.
NONMATCH_FUNC BOOL Boss6__StopSpin(Boss6SpawnA *spawnA)
{
#ifdef NON_MATCHING
    spawnA->angleSpeed = BossHelpers__Math__Func_20392BC((s16)spawnA->angle, 0, (s16)spawnA->angleSpeed, 0x10, 0x10, 0x5B, 0x5B);
    spawnA->angle += (s16)spawnA->angleSpeed;

    if (MATH_ABS((s16)(0 - spawnA->angle)) < 0x5B && MATH_ABS((s16)spawnA->angleSpeed) < 0x5B)
    {
        spawnA->angleSpeed = 0;
        spawnA->angle      = 0;
        return TRUE;
    }

    return FALSE;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	mov r3, #0x10
	str r3, [sp]
	mov r1, #0x5b
	str r1, [sp, #4]
	str r1, [sp, #8]
	mov r4, r0
	ldrsh r0, [r4, #0x40]
	ldrsh r2, [r4, #0x44]
	mov r1, #0
	bl BossHelpers__Math__Func_20392BC
	strh r0, [r4, #0x44]
	ldrh r1, [r4, #0x40]
	ldrsh r0, [r4, #0x44]
	add r0, r1, r0
	strh r0, [r4, #0x40]
	ldrh r0, [r4, #0x40]
	rsb r0, r0, #0
	mov r0, r0, lsl #0x10
	movs r0, r0, asr #0x10
	rsbmi r0, r0, #0
	cmp r0, #0x5b
	bge _02157AA8
	ldrsh r0, [r4, #0x44]
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r0, #0x5b
	bge _02157AA8
	mov r0, #0
	strh r0, [r4, #0x44]
	strh r0, [r4, #0x40]
	add sp, sp, #0xc
	mov r0, #1
	ldmia sp!, {r3, r4, pc}
_02157AA8:
	mov r0, #0
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Turns the model by the spin angle, drifting sideways with it.
NONMATCH_FUNC void Boss6__ApplySpin(Boss6 *work)
{
#ifdef NON_MATCHING
    MtxFx33 mtxY;
    MtxFx33 mtxZ;

    MTX_RotY33(&mtxY, SinFX(work->action.spawnA.angle), CosFX(work->action.spawnA.angle));
    MTX_RotZ33(&mtxZ, SinFX(work->action.spawnA.angle), CosFX(work->action.spawnA.angle));
    MTX_Concat33(&mtxZ, &mtxY, (MtxFx33 *)&work->aniBody.ani.work.rotation);

    work->gameWork.objWork.position.x -= FX_Mul(SinFX(work->action.spawnA.angle), BOSS6_SPIN_DRIFT);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x48
	mov r5, r0
	add r4, r5, #0x374
	ldrh r1, [r4, #0x40]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	ldrh r1, [r4, #0x40]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0x24
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	bl MTX_RotZ33_
	add r2, r5, #0x238
	add r0, sp, #0x24
	add r1, sp, #0
	add r2, r2, #0x400
	bl MTX_Concat33
	ldrh r2, [r4, #0x40]
	ldr r0, =FX_SinCosTable_
	mov r1, #0
	mov r2, r2, asr #4
	mov r2, r2, lsl #2
	ldrsh r2, [r0, r2]
	mov r0, #0x1800
	ldr ip, [r5, #0x44]
	umull r4, r3, r2, r0
	mla r3, r2, r1, r3
	mov r1, r2, asr #0x1f
	mla r3, r1, r0, r3
	adds r1, r4, #0x800
	adc r0, r3, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	sub r0, ip, r1
	str r0, [r5, #0x44]
	add sp, sp, #0x48
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Whether the last enemy released has moved far enough for the next one.
NONMATCH_FUNC BOOL Boss6__CanSpawnEnemyA(Boss6SpawnA *spawnA)
{
#ifdef NON_MATCHING
    if (spawnA->lastEnemy == NULL)
        return TRUE;

    fx32 *command = BossHelpers__Unknown2038AEC__Func_2038B7C(&spawnA->spawner);
    return spawnA->lastEnemy->position.z - command[3] >= BOSS6_SPAWN_SPACING_Z;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x38]
	cmp r0, #0
	moveq r0, #1
	ldmeqia sp!, {r4, pc}
	add r0, r4, #0x24
	bl BossHelpers__Unknown2038AEC__Func_2038B7C
	ldr r2, [r4, #0x38]
	mov r1, #0x320000
	ldr r2, [r2, #0x4c]
	ldr r0, [r0, #0xc]
	rsb r1, r1, #0
	sub r0, r2, r0
	cmp r0, r1
	movge r0, #1
	movlt r0, #0
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Releases the next enemy of the script out of the cannon.
NONMATCH_FUNC void Boss6__SpawnNextEnemyA(Boss6 *work)
{
#ifdef NON_MATCHING
    fx32 *command = BossHelpers__Unknown2038AEC__Func_2038B7C(&work->action.spawnA.spawner);

    StageTask *enemy = Boss6__SpawnEnemyA(work->stage, work->mirrorAttack != FALSE ? 1 : command[1], command[2]);
    if (work->action.spawnA.lastEnemy != NULL)
        enemy->position.z = work->action.spawnA.lastEnemy->position.z - command[3];
    work->action.spawnA.lastEnemy = enemy;

    VecFx32 muzzle;
    Boss6__GetMuzzlePosition(work, BOSS6_SPAWN_MUZZLE_DISTANCE, &muzzle);
    BossFX__CreateCondorFire(BOSSFX2D_FLAG_NONE, muzzle.x, muzzle.y, muzzle.z);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r5, r0
	add r0, r5, #0x398
	bl BossHelpers__Unknown2038AEC__Func_2038B7C
	mov r4, r0
	ldr r1, [r5, #0x428]
	ldr r0, [r5, #0x370]
	cmp r1, #0
	ldr r1, [r4, #4]
	ldr r2, [r4, #8]
	movne r1, #1
	bl Boss6__SpawnEnemyA
	ldr r1, [r5, #0x3ac]
	cmp r1, #0
	beq _02157C1C
	ldr r2, [r1, #0x4c]
	ldr r1, [r4, #0xc]
	sub r1, r2, r1
	str r1, [r0, #0x4c]
_02157C1C:
	str r0, [r5, #0x3ac]
	add r2, sp, #0
	mov r0, r5
	mov r1, #0xa000
	bl Boss6__GetMuzzlePosition
	ldr r1, [sp]
	ldr r2, [sp, #4]
	ldr r3, [sp, #8]
	mov r0, #0
	bl BossFX__CreateCondorFire
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// First script of the attack is played mirrored.
NONMATCH_FUNC void Boss6__BossState_InitSpawnA(Boss6 *work)
{
#ifdef NON_MATCHING
    work->mirrorAttack = TRUE;
    work->bossState    = Boss6__BossState_StartSpawnA;
#else
    // clang-format off
	mov r2, #1
	ldr r1, =Boss6__BossState_StartSpawnA
	str r2, [r0, #0x428]
	str r1, [r0, #0x3bc]
	bx lr
// clang-format on
#endif
}

// Stops and starts the animation that opens the cannon.
NONMATCH_FUNC void Boss6__BossState_StartSpawnA(Boss6 *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.objWork.velocity.y = 0;
    work->gameWork.objWork.velocity.z = 0;

    BossHelpers__SetAnimation(&work->aniBody.ani, B3D_ANIM_JOINT_ANIM, work->aniBody.resources[B3D_RESOURCE_JOINT_ANIM], 3, NULL, FALSE);
    work->bossState = Boss6__BossState_WindUpSpawnA;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	mov r1, #0
	str r1, [r4, #0x98]
	str r1, [r4, #0x9c]
	str r1, [r4, #0xa0]
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0x214
	ldr r2, [r4, #0x75c]
	add r0, r0, #0x400
	mov r3, #3
	bl BossHelpers__SetAnimation
	ldr r0, =Boss6__BossState_WindUpSpawnA
	str r0, [r4, #0x3bc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Waits for the cannon to open.
NONMATCH_FUNC void Boss6__BossState_WindUpSpawnA(Boss6 *work)
{
#ifdef NON_MATCHING
    if (BossHelpers__IsAnimFinished(&work->aniBody.ani, B3D_ANIM_JOINT_ANIM))
        work->bossState = Boss6__BossState_SpawningA;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x214
	add r0, r0, #0x400
	mov r1, #0
	bl BossHelpers__IsAnimFinished
	cmp r0, #0
	ldrne r0, =Boss6__BossState_SpawningA
	strne r0, [r4, #0x3bc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Spins around releasing enemies, script after script, until they run out or the player gets on a platform.
NONMATCH_FUNC void Boss6__BossState_SpawningA(Boss6 *work)
{
#ifdef NON_MATCHING
    Boss6__ProcessSpin(&work->action.spawnA);
    Boss6__ApplySpin(work);
    Boss6__MoveToCenter(work, 0xA3, 0xA3, FLOAT_TO_FX32(1.0), 0x10000);

    if (Boss6Stage__IsPlayerOnPlatform(work->stage))
    {
        BossHelpers__Unknown2038AEC__Func_2038B24(&work->action.spawnA.spawner);
        work->bossState = Boss6__BossState_EndSpawnA;
        return;
    }

    if (work->action.spawnA.lastEnemy != NULL && (work->action.spawnA.lastEnemy->flag & STAGE_TASK_FLAG_DESTROY_NEXT_FRAME) != 0)
        work->action.spawnA.lastEnemy = NULL;

    if (work->action.spawnA.pending)
    {
        if (!Boss6__CanSpawnEnemyA(&work->action.spawnA))
            return;

        Boss6__SpawnNextEnemyA(work);
        work->action.spawnA.pending = FALSE;
        return;
    }

    u32 result = BossHelpers__Unknown2038AEC__Func_2038B28(&work->action.spawnA.spawner);
    if (result == 1)
    {
        if (!Boss6__CanSpawnEnemyA(&work->action.spawnA))
        {
            work->action.spawnA.pending = TRUE;
            return;
        }

        Boss6__SpawnNextEnemyA(work);
    }
    else if (result == 2)
    {
        BossHelpers__Unknown2038AEC__Func_2038B24(&work->action.spawnA.spawner);
        work->action.spawnA.index++;
        work->mirrorAttack = work->mirrorAttack == FALSE ? TRUE : FALSE;

        if (work->action.spawnA.index < BOSS6_SPAWN_SCRIPT_SLOTS && work->action.spawnA.scripts[work->action.spawnA.index] != NULL)
        {
            BossHelpers__Unknown2038AEC__Init(&work->action.spawnA.spawner, (void *)work->action.spawnA.scripts[work->action.spawnA.index], BOSS6_SPAWN_SCRIPT_ID);
            work->action.spawnA.lastEnemy = NULL;
        }
        else
        {
            work->bossState = Boss6__BossState_EndSpawnA;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	add r4, r5, #0x374
	mov r0, r4
	bl Boss6__ProcessSpin
	mov r0, r5
	bl Boss6__ApplySpin
	mov r2, #0x10000
	mov r1, #0xa3
	mov r0, r5
	str r2, [sp]
	mov r2, r1
	mov r3, #0x1000
	bl Boss6__MoveToCenter
	ldr r0, [r5, #0x370]
	bl Boss6Stage__IsPlayerOnPlatform
	cmp r0, #0
	beq _02157D38
	add r0, r4, #0x24
	bl BossHelpers__Unknown2038AEC__Func_2038B24
	ldr r0, =Boss6__BossState_EndSpawnA
	str r0, [r5, #0x3bc]
	ldmia sp!, {r3, r4, r5, pc}
_02157D38:
	ldr r0, [r4, #0x38]
	cmp r0, #0
	beq _02157D54
	ldr r0, [r0, #0x18]
	tst r0, #8
	movne r0, #0
	strne r0, [r4, #0x38]
_02157D54:
	ldr r0, [r4, #0x3c]
	cmp r0, #0
	beq _02157D84
	mov r0, r4
	bl Boss6__CanSpawnEnemyA
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl Boss6__SpawnNextEnemyA
	mov r0, #0
	str r0, [r4, #0x3c]
	ldmia sp!, {r3, r4, r5, pc}
_02157D84:
	add r0, r4, #0x24
	bl BossHelpers__Unknown2038AEC__Func_2038B28
	cmp r0, #1
	beq _02157DA0
	cmp r0, #2
	beq _02157DC4
	ldmia sp!, {r3, r4, r5, pc}
_02157DA0:
	mov r0, r4
	bl Boss6__CanSpawnEnemyA
	cmp r0, #0
	moveq r0, #1
	streq r0, [r4, #0x3c]
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl Boss6__SpawnNextEnemyA
	ldmia sp!, {r3, r4, r5, pc}
_02157DC4:
	add r0, r4, #0x24
	bl BossHelpers__Unknown2038AEC__Func_2038B24
	ldrh r0, [r4, #0x20]
	add r0, r0, #1
	strh r0, [r4, #0x20]
	ldr r0, [r5, #0x428]
	cmp r0, #0
	moveq r0, #1
	movne r0, #0
	str r0, [r5, #0x428]
	ldrh r0, [r4, #0x20]
	cmp r0, #8
	bhs _02157E04
	ldr r1, [r4, r0, lsl #2]
	cmp r1, #0
	bne _02157E10
_02157E04:
	ldr r0, =Boss6__BossState_EndSpawnA
	str r0, [r5, #0x3bc]
	ldmia sp!, {r3, r4, r5, pc}
_02157E10:
	add r0, r4, #0x24
	mov r2, #0x10
	bl BossHelpers__Unknown2038AEC__Init
	mov r0, #0
	str r0, [r4, #0x38]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts closing the cannon.
NONMATCH_FUNC void Boss6__BossState_EndSpawnA(Boss6 *work)
{
#ifdef NON_MATCHING
    BossHelpers__SetAnimation(&work->aniBody.ani, B3D_ANIM_JOINT_ANIM, work->aniBody.resources[B3D_RESOURCE_JOINT_ANIM], 4, NULL, FALSE);
    work->bossState = Boss6__BossState_FinishSpawnA;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0x214
	ldr r2, [r4, #0x75c]
	add r0, r0, #0x400
	mov r3, #4
	bl BossHelpers__SetAnimation
	ldr r0, =Boss6__BossState_FinishSpawnA
	str r0, [r4, #0x3bc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Stops spinning, flies back and rests.
NONMATCH_FUNC void Boss6__BossState_FinishSpawnA(Boss6 *work)
{
#ifdef NON_MATCHING
    BOOL stopped = Boss6__StopSpin(&work->action.spawnA);
    Boss6__ApplySpin(work);
    Boss6__MoveToCenter(work, 0xA3, 0xA3, FLOAT_TO_FX32(1.0), 0x10000);

    if (BossHelpers__IsAnimFinished(&work->aniBody.ani, B3D_ANIM_JOINT_ANIM) && stopped)
        Boss6__Action_Idle(work, Boss6Stage__GetAttackDelay(work->stage));
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	add r0, r5, #0x374
	bl Boss6__StopSpin
	mov r4, r0
	mov r0, r5
	bl Boss6__ApplySpin
	mov r2, #0x10000
	mov r1, #0xa3
	str r2, [sp]
	mov r0, r5
	mov r2, r1
	mov r3, #0x1000
	bl Boss6__MoveToCenter
	add r0, r5, #0x214
	add r0, r0, #0x400
	mov r1, #0
	bl BossHelpers__IsAnimFinished
	cmp r0, #0
	cmpne r4, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r5, #0x370]
	bl Boss6Stage__GetAttackDelay
	mov r1, r0
	mov r0, r5
	bl Boss6__Action_Idle
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Turns towards the target angle of the sweep; TRUE once it is still there.
NONMATCH_FUNC BOOL Boss6__ProcessTurn(Boss6SpawnB *spawnB)
{
#ifdef NON_MATCHING
    spawnB->angleSpeed = BossHelpers__Math__Func_20392BC((s16)spawnB->angle, (s16)spawnB->targetAngle,
                                                                    (s16)spawnB->angleSpeed, 0x10, 0x10, 0xB6, 0x38E);
    spawnB->angle += (s16)spawnB->angleSpeed;

    if (MATH_ABS((s16)(spawnB->targetAngle - spawnB->angle)) < 0x38E && (s16)spawnB->angleSpeed == 0)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	mov r3, #0x10
	mov r1, #0xb6
	str r3, [sp]
	str r1, [sp, #4]
	add r1, r1, #0x2d8
	mov r4, r0
	str r1, [sp, #8]
	ldrsh r0, [r4, #6]
	ldrsh r1, [r4, #8]
	ldrsh r2, [r4, #0xa]
	bl BossHelpers__Math__Func_20392BC
	strh r0, [r4, #0xa]
	ldrh r1, [r4, #6]
	ldrsh r0, [r4, #0xa]
	add r0, r1, r0
	strh r0, [r4, #6]
	ldrh r1, [r4, #8]
	ldrh r0, [r4, #6]
	sub r0, r1, r0
	mov r0, r0, lsl #0x10
	movs r1, r0, asr #0x10
	ldr r0, =0x0000038E
	rsbmi r1, r1, #0
	cmp r1, r0
	bge _02157F58
	ldrsh r0, [r4, #0xa]
	cmp r0, #0
	addeq sp, sp, #0xc
	moveq r0, #1
	ldmeqia sp!, {r3, r4, pc}
_02157F58:
	mov r0, #0
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Turns the model by the sweep's angle.
NONMATCH_FUNC void Boss6__ApplyTurn(Boss6 *work)
{
#ifdef NON_MATCHING
    MTX_RotY33((MtxFx33 *)&work->aniBody.ani.work.rotation, SinFX(work->action.spawnB.angle), CosFX(work->action.spawnB.angle));
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	add r1, r0, #0x300
	ldrh r1, [r1, #0x7a]
	add r0, r0, #0x238
	ldr r3, =FX_SinCosTable_
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	add r0, r0, #0x400
	bl MTX_RotY33_
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Turns back to facing forward; TRUE once it has.
NONMATCH_FUNC BOOL Boss6__StopTurn(Boss6SpawnB *spawnB)
{
#ifdef NON_MATCHING
    spawnB->angleSpeed = BossHelpers__Math__Func_20392BC((s16)spawnB->angle, 0, (s16)spawnB->angleSpeed, 0x10, 0x10, 0x5B, 0x5B);
    spawnB->angle += (s16)spawnB->angleSpeed;

    if (MATH_ABS((s16)(0 - spawnB->angle)) < 0x5B && MATH_ABS((s16)spawnB->angleSpeed) < 0x5B)
    {
        spawnB->angleSpeed = 0;
        spawnB->angle      = 0;
        return TRUE;
    }

    return FALSE;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	mov r3, #0x10
	str r3, [sp]
	mov r1, #0x5b
	str r1, [sp, #4]
	str r1, [sp, #8]
	mov r4, r0
	ldrsh r0, [r4, #6]
	ldrsh r2, [r4, #0xa]
	mov r1, #0
	bl BossHelpers__Math__Func_20392BC
	strh r0, [r4, #0xa]
	ldrh r1, [r4, #6]
	ldrsh r0, [r4, #0xa]
	add r0, r1, r0
	strh r0, [r4, #6]
	ldrh r0, [r4, #6]
	rsb r0, r0, #0
	mov r0, r0, lsl #0x10
	movs r0, r0, asr #0x10
	rsbmi r0, r0, #0
	cmp r0, #0x5b
	bge _02158034
	ldrsh r0, [r4, #0xa]
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r0, #0x5b
	bge _02158034
	mov r0, #0
	strh r0, [r4, #0xa]
	strh r0, [r4, #6]
	add sp, sp, #0xc
	mov r0, #1
	ldmia sp!, {r3, r4, pc}
_02158034:
	mov r0, #0
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// The angle at which the next enemy of the sweep is left.
NONMATCH_FUNC u16 Boss6__GetSweepAngle(Boss6SpawnB *spawnB)
{
#ifdef NON_MATCHING
    return BOSS6_SWEEP_ANGLE - FX_DivS32((spawnB->index + 1) * (BOSS6_SWEEP_ANGLE * 2), (u16)spawnB->pattern->count + 1);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldrh r2, [r0, #4]
	ldr r1, [r0, #0]
	ldr r0, =0x00002AAA
	add r2, r2, #1
	mul r0, r2, r0
	ldrh r1, [r1, #4]
	add r1, r1, #1
	bl FX_DivS32
	ldr r1, =0x00001555
	sub r0, r1, r0
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// How far across the arena the next enemy of the sweep goes.
NONMATCH_FUNC fx32 Boss6__GetSweepOffsetX(Boss6SpawnB *spawnB)
{
#ifdef NON_MATCHING
    return FX_DivS32((spawnB->index + 1) * BOSS6_SWEEP_WIDTH, (u16)spawnB->pattern->count + 1);
#else
    // clang-format off
	ldrh r2, [r0, #4]
	ldr r1, [r0, #0]
	ldr r0, =0x00107FC0
	add r2, r2, #1
	ldrh r1, [r1, #4]
	mul r0, r2, r0
	ldr ip, =FX_DivS32
	add r1, r1, #1
	bx ip
// clang-format on
#endif
}

// Gives the sweep a frame before it starts.
NONMATCH_FUNC void Boss6__BossState_InitSpawnB(Boss6 *work)
{
#ifdef NON_MATCHING
    work->bossState = Boss6__BossState_StartSpawnB;
#else
    // clang-format off
	ldr r1, =Boss6__BossState_StartSpawnB
	str r1, [r0, #0x3bc]
	bx lr
// clang-format on
#endif
}

// Turns to one side and opens the cannon.
NONMATCH_FUNC void Boss6__BossState_StartSpawnB(Boss6 *work)
{
#ifdef NON_MATCHING
    work->action.spawnB.targetAngle = BOSS6_SWEEP_ANGLE;

    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.objWork.velocity.y = 0;
    work->gameWork.objWork.velocity.z = 0;

    BossHelpers__SetAnimation(&work->aniBody.ani, B3D_ANIM_JOINT_ANIM, work->aniBody.resources[B3D_RESOURCE_JOINT_ANIM], 3, NULL, FALSE);
    work->bossState = Boss6__BossState_WindUpSpawnB;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r1, =0x00001555
	add r0, r4, #0x300
	strh r1, [r0, #0x7c]
	mov r1, #0
	str r1, [r4, #0x98]
	str r1, [r4, #0x9c]
	str r1, [r4, #0xa0]
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0x214
	ldr r2, [r4, #0x75c]
	add r0, r0, #0x400
	mov r3, #3
	bl BossHelpers__SetAnimation
	ldr r0, =Boss6__BossState_WindUpSpawnB
	str r0, [r4, #0x3bc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Waits to be turned with the cannon open.
NONMATCH_FUNC void Boss6__BossState_WindUpSpawnB(Boss6 *work)
{
#ifdef NON_MATCHING
    BOOL turned = Boss6__ProcessTurn(&work->action.spawnB);
    Boss6__ApplyTurn(work);

    if (BossHelpers__IsAnimFinished(&work->aniBody.ani, B3D_ANIM_JOINT_ANIM) && turned)
        work->bossState = Boss6__BossState_StartSweep;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	add r0, r5, #0x374
	bl Boss6__ProcessTurn
	mov r4, r0
	mov r0, r5
	bl Boss6__ApplyTurn
	add r0, r5, #0x214
	add r0, r0, #0x400
	mov r1, #0
	bl BossHelpers__IsAnimFinished
	cmp r0, #0
	cmpne r4, #0
	ldrne r0, =Boss6__BossState_StartSweep
	strne r0, [r5, #0x3bc]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Sets off towards the other side.
NONMATCH_FUNC void Boss6__BossState_StartSweep(Boss6 *work)
{
#ifdef NON_MATCHING
    work->action.spawnB.targetAngle = -BOSS6_SWEEP_ANGLE;
    work->bossState                 = Boss6__BossState_Sweeping;
#else
    // clang-format off
	ldr r3, =0x0000EAAB
	add r1, r0, #0x300
	ldr r2, =Boss6__BossState_Sweeping
	strh r3, [r1, #0x7c]
	str r2, [r0, #0x3bc]
	bx lr
// clang-format on
#endif
}

// Sweeps across, leaving an enemy each time it passes the angle of the next one.
NONMATCH_FUNC void Boss6__BossState_Sweeping(Boss6 *work)
{
#ifdef NON_MATCHING
    if (Boss6Stage__IsPlayerOnPlatform(work->stage))
    {
        work->bossState = Boss6__BossState_EndSpawnB;
        return;
    }

    BOOL turned = Boss6__ProcessTurn(&work->action.spawnB);
    Boss6__ApplyTurn(work);

    if (work->action.spawnB.index < (u16)work->action.spawnB.pattern->count)
    {
        if ((s16)work->action.spawnB.angle <= (s16)Boss6__GetSweepAngle(&work->action.spawnB))
        {
            fx32 offsetX = Boss6__GetSweepOffsetX(&work->action.spawnB);
            Boss6__SpawnEnemyB(work->stage, work->action.spawnB.pattern->list[work->action.spawnB.index], offsetX);
            work->action.spawnB.index++;
        }
    }

    if (turned)
        work->bossState = Boss6__BossState_EndSpawnB;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r0, [r6, #0x370]
	add r4, r6, #0x374
	bl Boss6Stage__IsPlayerOnPlatform
	cmp r0, #0
	ldrne r0, =Boss6__BossState_EndSpawnB
	strne r0, [r6, #0x3bc]
	ldmneia sp!, {r4, r5, r6, pc}
	mov r0, r4
	bl Boss6__ProcessTurn
	mov r5, r0
	mov r0, r6
	bl Boss6__ApplyTurn
	ldr r0, [r4, #0]
	ldrh r1, [r4, #4]
	ldrh r0, [r0, #4]
	cmp r1, r0
	bhs _02158210
	mov r0, r4
	bl Boss6__GetSweepAngle
	ldrsh r1, [r4, #6]
	mov r0, r0, lsl #0x10
	cmp r1, r0, asr #16
	bgt _02158210
	mov r0, r4
	bl Boss6__GetSweepOffsetX
	ldr r3, [r4, #0]
	mov r2, r0
	ldrh r1, [r4, #4]
	ldr r3, [r3, #0]
	ldr r0, [r6, #0x370]
	ldr r1, [r3, r1, lsl #2]
	bl Boss6__SpawnEnemyB
	ldrh r0, [r4, #4]
	add r0, r0, #1
	strh r0, [r4, #4]
_02158210:
	cmp r5, #0
	ldrne r0, =Boss6__BossState_EndSpawnB
	strne r0, [r6, #0x3bc]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Starts closing the cannon.
NONMATCH_FUNC void Boss6__BossState_EndSpawnB(Boss6 *work)
{
#ifdef NON_MATCHING
    PlaySfxEx(NULL, -1, -1, -1, 0, BOSS6_SFX_SWEEP_END);
    BossHelpers__SetAnimation(&work->aniBody.ani, B3D_ANIM_JOINT_ANIM, work->aniBody.resources[B3D_RESOURCE_JOINT_ANIM], 4, NULL, FALSE);
    work->bossState = Boss6__BossState_FinishSpawnB;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov ip, #0x98
	sub r1, ip, #0x99
	mov r4, r0
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, ip}
	bl PlaySfxEx
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0x214
	ldr r2, [r4, #0x75c]
	add r0, r0, #0x400
	mov r3, #4
	bl BossHelpers__SetAnimation
	ldr r0, =Boss6__BossState_FinishSpawnB
	str r0, [r4, #0x3bc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Turns back and rests.
NONMATCH_FUNC void Boss6__BossState_FinishSpawnB(Boss6 *work)
{
#ifdef NON_MATCHING
    BOOL turned = Boss6__StopTurn(&work->action.spawnB);
    Boss6__ApplyTurn(work);

    if (BossHelpers__IsAnimFinished(&work->aniBody.ani, B3D_ANIM_JOINT_ANIM) && turned)
        Boss6__Action_Idle(work, Boss6Stage__GetAttackDelay(work->stage));
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	add r0, r5, #0x374
	bl Boss6__StopTurn
	mov r4, r0
	mov r0, r5
	bl Boss6__ApplyTurn
	add r0, r5, #0x214
	add r0, r0, #0x400
	mov r1, #0
	bl BossHelpers__IsAnimFinished
	cmp r0, #0
	cmpne r4, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r5, #0x370]
	bl Boss6Stage__GetAttackDelay
	mov r1, r0
	mov r0, r5
	bl Boss6__Action_Idle
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Closes both boxes and tilts the camera up to follow it.
NONMATCH_FUNC void Boss6__BossState_InitDive(Boss6 *work)
{
#ifdef NON_MATCHING
    MI_CpuClear16(&work->action.dive, sizeof(work->action.dive));

    work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.objWork.velocity.y = 0;
    work->gameWork.objWork.velocity.z = 0;

    Boss6Stage__SetupMainCamera(work->stage);
    BossArena__SetAmplitudeYTarget(BossArena__GetCamera(1), -0x64000);
    BossArena__SetAmplitudeYSpeed(BossArena__GetCamera(1), 0x80);

    BossHelpers__SetAnimation(&work->aniBody.ani, B3D_ANIM_JOINT_ANIM, work->aniBody.resources[B3D_RESOURCE_JOINT_ANIM], 5, NULL, FALSE);
    work->bossState = Boss6__BossState_StartDive;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r1, r4, #0x374
	mov r0, #0
	mov r2, #0x28
	bl MIi_CpuClear16
	ldr r1, [r4, #0x230]
	mov r0, #0
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	bic r1, r1, #4
	str r1, [r4, #0x270]
	str r0, [r4, #0x98]
	str r0, [r4, #0x9c]
	str r0, [r4, #0xa0]
	ldr r0, [r4, #0x370]
	bl Boss6Stage__SetupMainCamera
	mov r0, #1
	bl BossArena__GetCamera
	mov r1, #0x64000
	rsb r1, r1, #0
	bl BossArena__SetAmplitudeYTarget
	mov r0, #1
	bl BossArena__GetCamera
	mov r1, #0x80
	bl BossArena__SetAmplitudeYSpeed
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0x214
	add r0, r0, #0x400
	ldr r2, [r4, #0x75c]
	mov r3, #5
	bl BossHelpers__SetAnimation
	ldr r0, =Boss6__BossState_StartDive
	str r0, [r4, #0x3bc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Plots the climb out of the screen.
NONMATCH_FUNC void Boss6__BossState_StartDive(Boss6 *work)
{
#ifdef NON_MATCHING
    work->action.dive.start    = work->gameWork.objWork.position;
    work->action.dive.target.x = work->action.dive.start.x + FX_Mul(BOSS6_CENTER_X - work->action.dive.start.x, FLOAT_TO_FX32(0.5));

    Boss6Stage *stage          = BOSS6_STAGE_WORK();
    work->action.dive.target.y = work->action.dive.start.y + FX_Mul((-stage->groundHeight - BOSS6_DIVE_LIFT) - work->action.dive.start.y, FLOAT_TO_FX32(0.5));
    work->action.dive.target.z = work->action.dive.start.z + FX_Mul(BOSS6_DIVE_TOP_Y - work->action.dive.start.z, FLOAT_TO_FX32(0.5));
    work->action.dive.progress = 0;

    work->bossState = Boss6__BossState_DiveRise;
    work->bossState(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	add r4, r5, #0x374
	add r0, r5, #0x44
	add r3, r4, #0xc
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r3, [r4, #0xc]
	ldr r0, =0x00083FE0
	mov r1, #0x800
	sub r2, r0, r3
	mov r0, r2, asr #0x1f
	mov r0, r0, lsl #0xb
	adds r1, r1, r2, lsl #11
	orr r0, r0, r2, lsr #21
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r1, r3, r1
	ldr r0, =Boss6Stage__Singleton
	str r1, [r4, #0x18]
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r0, [r0, #0x38c]
	ldr lr, [r4, #0x10]
	rsb r0, r0, #0
	sub r0, r0, #0x50000
	sub r2, r0, lr
	mov r0, r2, asr #0x1f
	mov r0, r0, lsl #0xb
	mov r1, #0x800
	adds ip, r1, r2, lsl #11
	orr r0, r0, r2, lsr #21
	adc r0, r0, #0
	mov ip, ip, lsr #0xc
	orr ip, ip, r0, lsl #20
	add r0, lr, ip
	str r0, [r4, #0x1c]
	mov r3, #0
	ldr lr, [r4, #0x14]
	sub r0, r3, #0x1f4000
	sub ip, r0, lr
	adds r0, r1, ip, lsl #11
	mov r1, r0, lsr #0xc
	mov r0, ip, asr #0x1f
	mov r0, r0, lsl #0xb
	orr r0, r0, ip, lsr #21
	adc r0, r0, #0
	orr r1, r1, r0, lsl #20
	add r0, lr, r1
	str r0, [r4, #0x20]
	ldr r2, =Boss6__BossState_DiveRise
	strh r3, [r4, #0xa]
	mov r0, r5
	str r2, [r5, #0x3bc]
	blx r2
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Climbs, pitching over as it goes.
NONMATCH_FUNC void Boss6__BossState_DiveRise(Boss6 *work)
{
#ifdef NON_MATCHING
    BOOL done = FALSE;

    work->action.dive.progress += BOSS6_DIVE_PROGRESS_STEP;
    if (work->action.dive.progress > FLOAT_TO_FX32(1.0))
    {
        work->action.dive.progress = FLOAT_TO_FX32(1.0);
        done                       = TRUE;
    }

    work->gameWork.objWork.position.x = mtLerpEx2(work->action.dive.progress, work->action.dive.start.x, work->action.dive.target.x, 2);
    work->gameWork.objWork.position.y = mtLerpEx2(work->action.dive.progress, work->action.dive.start.y, work->action.dive.target.y, 2);
    work->gameWork.objWork.position.z = mtLerpEx2(work->action.dive.progress, work->action.dive.start.z, work->action.dive.target.z, 2);

    u16 angle;
    if (work->action.dive.progress >= FLOAT_TO_FX32(0.5))
        angle = 0xE000;
    else
        angle = -(work->action.dive.progress * 0x4000) >> FX32_SHIFT;

    MTX_RotX33((MtxFx33 *)&work->aniBody.ani.work.rotation, SinFX(angle), CosFX(angle));

    if (done)
        work->bossState = Boss6__BossState_StartDiveLeave;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	mov r4, r0
	add r0, r4, #0x374
	ldrsh r1, [r0, #0xa]
	mov r5, #0
	mov r2, #2
	add r1, r1, #0x51
	strh r1, [r0, #0xa]
	ldrsh r1, [r0, #0xa]
	mov lr, #0
	mov r6, #0x800
	cmp r1, #0x1000
	movgt r1, #0x1000
	strgth r1, [r0, #0xa]
	ldrsh ip, [r0, #0xa]
	ldr r7, [r0, #0x18]
	ldr r1, [r0, #0xc]
	movgt r5, #1
	mov r3, ip, asr #0x1f
_021584B0:
	sub r7, r7, r1
	umull r9, r8, r7, ip
	mla r8, r7, r3, r8
	mov r7, r7, asr #0x1f
	mla r8, r7, ip, r8
	adds r9, r9, r6
	adc r7, r8, lr
	mov r8, r9, lsr #0xc
	orr r8, r8, r7, lsl #20
	cmp r2, #0
	add r7, r1, r8
	sub r2, r2, #1
	bne _021584B0
	str r7, [r4, #0x44]
	ldrsh ip, [r0, #0xa]
	ldr r7, [r0, #0x1c]
	ldr r1, [r0, #0x10]
	mov r3, ip, asr #0x1f
	mov r2, #2
	mov lr, #0
	mov r6, #0x800
_02158504:
	sub r7, r7, r1
	umull r9, r8, r7, ip
	mla r8, r7, r3, r8
	mov r7, r7, asr #0x1f
	mla r8, r7, ip, r8
	adds r9, r9, r6
	adc r7, r8, lr
	mov r8, r9, lsr #0xc
	orr r8, r8, r7, lsl #20
	cmp r2, #0
	add r7, r1, r8
	sub r2, r2, #1
	bne _02158504
	str r7, [r4, #0x48]
	ldrsh ip, [r0, #0xa]
	ldr r7, [r0, #0x20]
	ldr r1, [r0, #0x14]
	mov r3, ip, asr #0x1f
	mov r2, #2
	mov r6, #0
	mov lr, #0x800
_02158558:
	sub r7, r7, r1
	umull r9, r8, r7, ip
	mla r8, r7, r3, r8
	mov r7, r7, asr #0x1f
	mla r8, r7, ip, r8
	adds r9, r9, lr
	adc r7, r8, r6
	mov r8, r9, lsr #0xc
	orr r8, r8, r7, lsl #20
	cmp r2, #0
	add r7, r1, r8
	sub r2, r2, #1
	bne _02158558
	str r7, [r4, #0x4c]
	ldrsh r0, [r0, #0xa]
	cmp r0, #0x800
	movge r0, #0xe000
	bge _021585B0
	mov r0, r0, lsl #0xe
	rsb r0, r0, #0
	mov r0, r0, lsl #4
	mov r0, r0, lsr #0x10
_021585B0:
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r2, r0, lsl #1
	ldr r3, =FX_SinCosTable_
	mov r1, r1, lsl #1
	add r0, r4, #0x238
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	add r0, r0, #0x400
	bl MTX_RotX33_
	cmp r5, #0
	ldrne r0, =Boss6__BossState_StartDiveLeave
	strne r0, [r4, #0x3bc]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Plots the flight up through the other screen.
NONMATCH_FUNC void Boss6__BossState_StartDiveLeave(Boss6 *work)
{
#ifdef NON_MATCHING
    work->action.dive.start = work->action.dive.target;

    Boss6Stage *stage          = BOSS6_STAGE_WORK();
    work->action.dive.target.x = BOSS6_CENTER_X;
    work->action.dive.target.y = -stage->groundHeight - BOSS6_DIVE_LIFT;
    work->action.dive.target.z = BOSS6_DIVE_TOP_Y;
    work->action.dive.progress = 0;

    Boss6Stage__SetupSubCamera(work->stage);
    BossArena__SetAmplitudeYTarget(BossArena__GetCamera(2), -0x1E000);
    BossArena__SetAmplitudeYSpeed(BossArena__GetCamera(2), 0x80);
    BossArena__SetAmplitudeXZTarget(BossArena__GetCamera(2), 0x96000);
    BossArena__SetAmplitudeYSpeed(BossArena__GetCamera(2), 0x80);

    work->bossState = Boss6__BossState_DiveLeave;
    work->bossState(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	add r4, r5, #0x374
	add r0, r4, #0x18
	add ip, r4, #0xc
	ldmia r0, {r0, r1, r2}
	ldr r3, =Boss6Stage__Singleton
	stmia ip, {r0, r1, r2}
	ldr r0, [r3, #0]
	bl GetTaskWork_
	ldr r0, [r0, #0x38c]
	ldr r1, =0x00083FE0
	rsb r2, r0, #0
	mov r0, #0x1f4000
	str r1, [r4, #0x18]
	sub r1, r2, #0x50000
	str r1, [r4, #0x1c]
	rsb r0, r0, #0
	str r0, [r4, #0x20]
	mov r0, #0
	strh r0, [r4, #0xa]
	ldr r0, [r5, #0x370]
	bl Boss6Stage__SetupSubCamera
	mov r0, #2
	bl BossArena__GetCamera
	mov r1, #0x1e000
	rsb r1, r1, #0
	bl BossArena__SetAmplitudeYTarget
	mov r0, #2
	bl BossArena__GetCamera
	mov r1, #0x80
	bl BossArena__SetAmplitudeYSpeed
	mov r0, #2
	bl BossArena__GetCamera
	mov r1, #0x96000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, #2
	bl BossArena__GetCamera
	mov r1, #0x80
	bl BossArena__SetAmplitudeYSpeed
	ldr r1, =Boss6__BossState_DiveLeave
	mov r0, r5
	str r1, [r5, #0x3bc]
	blx r1
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Flies away, levelling out.
NONMATCH_FUNC void Boss6__BossState_DiveLeave(Boss6 *work)
{
#ifdef NON_MATCHING
    BOOL done = FALSE;

    work->action.dive.progress += BOSS6_DIVE_PROGRESS_STEP;
    if (work->action.dive.progress > FLOAT_TO_FX32(1.0))
    {
        work->action.dive.progress = FLOAT_TO_FX32(1.0);
        done                       = TRUE;
    }

    work->gameWork.objWork.position.x = mtLerpEx(work->action.dive.progress, work->action.dive.start.x, work->action.dive.target.x, 2);
    work->gameWork.objWork.position.y = mtLerpEx(work->action.dive.progress, work->action.dive.start.y, work->action.dive.target.y, 2);
    work->gameWork.objWork.position.z = mtLerpEx(work->action.dive.progress, work->action.dive.start.z, work->action.dive.target.z, 2);

    u16 angle = -((FLOAT_TO_FX32(1.0) - work->action.dive.progress) * 0x2000) >> FX32_SHIFT;
    MTX_RotX33((MtxFx33 *)&work->aniBody.ani.work.rotation, SinFX(angle), CosFX(angle));

    if (done)
        work->bossState = Boss6__BossState_StartTackle;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	mov r5, r0
	add r2, r5, #0x374
	ldrsh r0, [r2, #0xa]
	mov r4, #0
	mov lr, #2
	add r0, r0, #0x51
	strh r0, [r2, #0xa]
	ldrsh r0, [r2, #0xa]
	mov r9, #0
	mov r8, #0x800
	cmp r0, #0x1000
	movgt r0, #0x1000
	strgth r0, [r2, #0xa]
	ldrsh r7, [r2, #0xa]
	ldr ip, [r2, #0x18]
	ldr r3, [r2, #0xc]
	movgt r4, #1
	mov r6, r7, asr #0x1f
_02158708:
	sub r10, ip, r3
	umull r1, r0, r10, r7
	mla r0, r10, r6, r0
	mov r10, r10, asr #0x1f
	adds r1, r1, r8
	mla r0, r10, r7, r0
	adc r0, r0, r9
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	cmp lr, #0
	add r3, r3, r1
	sub lr, lr, #1
	bne _02158708
	str r3, [r5, #0x44]
	ldrsh r7, [r2, #0xa]
	ldr ip, [r2, #0x1c]
	ldr r3, [r2, #0x10]
	mov r6, r7, asr #0x1f
	mov lr, #2
	mov r9, #0
	mov r8, #0x800
_0215875C:
	sub r10, ip, r3
	umull r1, r0, r10, r7
	mla r0, r10, r6, r0
	mov r10, r10, asr #0x1f
	adds r1, r1, r8
	mla r0, r10, r7, r0
	adc r0, r0, r9
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	cmp lr, #0
	add r3, r3, r1
	sub lr, lr, #1
	bne _0215875C
	str r3, [r5, #0x48]
	ldrsh r7, [r2, #0xa]
	ldr ip, [r2, #0x20]
	ldr r3, [r2, #0x14]
	mov r6, r7, asr #0x1f
	mov lr, #2
	mov r9, #0
	mov r8, #0x800
_021587B0:
	sub r10, ip, r3
	umull r1, r0, r10, r7
	mla r0, r10, r6, r0
	mov r10, r10, asr #0x1f
	adds r1, r1, r8
	mla r0, r10, r7, r0
	adc r0, r0, r9
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	cmp lr, #0
	add r3, r3, r1
	sub lr, lr, #1
	bne _021587B0
	str r3, [r5, #0x4c]
	ldrsh r0, [r2, #0xa]
	ldr r2, =FX_SinCosTable_
	add r3, r5, #0x238
	rsb r0, r0, #0x1000
	mov r0, r0, lsl #0xd
	rsb r0, r0, #0
	mov r0, r0, lsl #4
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
	add r0, r3, #0x400
	bl MTX_RotX33_
	cmp r4, #0
	ldrne r0, =Boss6__BossState_StartTackle
	strne r0, [r5, #0x3bc]
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Turns around and charges, with the trail of its tackle.
NONMATCH_FUNC void Boss6__BossState_StartTackle(Boss6 *work)
{
#ifdef NON_MATCHING
    work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->gameWork.objWork.velocity.z = -0x5000;

    work->action.dive.rollSpeed = -1;
    work->action.dive.pitch     = 0;
    work->action.dive.yaw       = 0;
    work->action.dive.roll      = 0;
    work->action.dive.effect    = BossFX__CreateCondorTackle(BOSSFX3D_FLAG_NONE, 0, 0, 0);
    work->action.dive.timer     = 0;

    work->bossState = Boss6__BossState_Tackle;
    work->bossState(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r1, [r4, #0x230]
	mov r0, #0x5000
	orr r1, r1, #4
	str r1, [r4, #0x230]
	rsb r0, r0, #0
	str r0, [r4, #0xa0]
	add r5, r4, #0x374
	mov r0, r0, asr #0xf
	strh r0, [r5, #6]
	add r1, r4, #0x300
	mov r0, #0
	strh r0, [r1, #0x74]
	strh r0, [r5, #2]
	strh r0, [r5, #4]
	bl BossFX__CreateCondorTackle
	str r0, [r5, #0x24]
	mov r0, #0
	strh r0, [r5, #8]
	ldr r1, =Boss6__BossState_Tackle
	mov r0, r4
	str r1, [r4, #0x3bc]
	blx r1
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Comes through the arena rolling from side to side, steering at the player until it is close.
NONMATCH_FUNC void Boss6__BossState_Tackle(Boss6 *work)
{
#ifdef NON_MATCHING
    Boss6__Approach(&work->gameWork.objWork.velocity.z, BOSS6_TACKLE_SPEED, BOSS6_TACKLE_ACCEL);

    if (work->action.dive.timer++ == 0x3C)
        PlaySfxEx(NULL, -1, -1, -1, 0, BOSS6_SFX_TACKLE);

    if (work->gameWork.objWork.velocity.z < 0)
    {
        work->action.dive.pitch += 0xB6;
        if (work->action.dive.pitch > BOSS6_TACKLE_MAX_PITCH)
            work->action.dive.pitch = BOSS6_TACKLE_MAX_PITCH;
    }
    else
    {
        work->action.dive.pitch -= 0x16;
        if ((s16)work->action.dive.pitch < 0)
            work->action.dive.pitch = 0;
    }

    if (work->gameWork.objWork.velocity.z > 0)
    {
        if (work->action.dive.rollSpeed > 0)
            work->action.dive.rollSpeed += 0x10;
        else
            work->action.dive.rollSpeed -= 0x10;
        work->action.dive.rollSpeed = MTM_MATH_CLIP(work->action.dive.rollSpeed, -BOSS6_TACKLE_MAX_ROLL, BOSS6_TACKLE_MAX_ROLL);
        work->action.dive.roll -= work->action.dive.rollSpeed;
    }

    if (work->gameWork.objWork.position.z > BOSS6_TACKLE_HOMING_Z)
    {
        work->gameWork.objWork.velocity.x = BossHelpers__Math__Func_20392BC(work->gameWork.objWork.position.x, gPlayer->objWork.position.x, work->gameWork.objWork.velocity.x,
                                                                            0x147, 0x199, 0x1000, 0x2000);
        if (work->action.dive.rollSpeed > 0)
            work->action.dive.yaw += 0xB6;
        else
            work->action.dive.yaw -= 0xB6;

        work->gameWork.objWork.velocity.x = MTM_MATH_CLIP(work->gameWork.objWork.velocity.x, -BOSS6_TACKLE_LIMIT_X, BOSS6_TACKLE_LIMIT_X);
        work->action.dive.yaw             = MTM_MATH_CLIP((s16)work->action.dive.yaw, -BOSS6_TACKLE_LIMIT_ANGLE, BOSS6_TACKLE_LIMIT_ANGLE);
    }

    MtxFx33 mtxPitch;
    MtxFx33 mtxYaw;
    MtxFx33 mtxRoll;
    MTX_RotX33(&mtxPitch, SinFX(work->action.dive.pitch), CosFX(work->action.dive.pitch));
    MTX_RotX33(&mtxYaw, SinFX(work->action.dive.yaw), CosFX(work->action.dive.yaw));
    MTX_RotZ33(&mtxRoll, SinFX(work->action.dive.roll), CosFX(work->action.dive.roll));
    MTX_Concat33(&mtxRoll, &mtxPitch, (MtxFx33 *)&work->aniBody.ani.work.rotation);
    MTX_Concat33((MtxFx33 *)&work->aniBody.ani.work.rotation, &mtxYaw, (MtxFx33 *)&work->aniBody.ani.work.rotation);

    // the trail follows a little behind and above, facing the same way
    work->action.dive.effect->objWork.position = work->gameWork.objWork.position;
    work->action.dive.effect->objWork.position.z += 0x96000;
    work->action.dive.effect->objWork.position.y += 0x1E000;

    VecFx32 forward = ((VecFx32 *)&work->aniBody.ani.work.rotation)[2];
    MtxFx33 facing;
    VecFx32 *rows = (VecFx32 *)&facing;
    rows[2]       = forward;
    rows[1].x     = 0;
    rows[1].y     = FLOAT_TO_FX32(1.0);
    rows[1].z     = 0;
    VEC_CrossProduct(&rows[1], &rows[2], &rows[0]);
    *(MtxFx33 *)&work->action.dive.effect->aniModel.ani.work.rotation = facing;

    if (work->gameWork.objWork.position.z > BOSS6_TACKLE_END_Z)
    {
        work->gameWork.objWork.velocity.x = 0;
        work->gameWork.objWork.velocity.y = 0;
        work->gameWork.objWork.velocity.z = 0;
        work->bossState                   = Boss6__BossState_StartDiveReturn;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x9c
	mov r5, r0
	ldr r2, [r5, #0xa0]
	add r4, r5, #0x374
	cmp r2, #0x6000
	bge _021588F8
	ldr r0, =0x00000333
	rsb r1, r2, #0x6000
	cmp r1, r0
	movle r0, #0x6000
	strle r0, [r5, #0xa0]
	ble _02158918
	add r0, r2, #0x33
	add r0, r0, #0x300
	str r0, [r5, #0xa0]
	b _02158918
_021588F8:
	ble _02158918
	ldr r0, =0x00000333
	sub r1, r2, #0x6000
	cmp r1, r0
	subgt r0, r2, r0
	strgt r0, [r5, #0xa0]
	movle r0, #0x6000
	strle r0, [r5, #0xa0]
_02158918:
	ldrh r1, [r4, #8]
	add r0, r1, #1
	strh r0, [r4, #8]
	cmp r1, #0x3c
	bne _02158948
	mov r6, #0x9b
	sub r1, r6, #0x9c
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, r6}
	bl PlaySfxEx
_02158948:
	ldr r0, [r5, #0xa0]
	cmp r0, #0
	bge _02158974
	ldrh r1, [r4, #0]
	ldr r0, =0x00000E38
	add r1, r1, #0xb6
	strh r1, [r4]
	ldrh r1, [r4, #0]
	cmp r1, r0
	strhih r0, [r4]
	b _02158990
_02158974:
	ldrh r0, [r4, #0]
	sub r0, r0, #0x16
	strh r0, [r4]
	ldrsh r0, [r4, #0]
	cmp r0, #0
	movlt r0, #0
	strlth r0, [r4]
_02158990:
	ldr r0, [r5, #0xa0]
	cmp r0, #0
	ble _021589E4
	ldrsh r0, [r4, #6]
	ldr r1, =0xFFFFF778
	cmp r0, #0
	addgt r0, r0, #0x10
	suble r0, r0, #0x10
	strh r0, [r4, #6]
	ldrsh r2, [r4, #6]
	cmp r2, r1
	movlt r2, r1
	blt _021589D0
	rsb r0, r1, #0
	cmp r2, r0
	movgt r2, r0
_021589D0:
	strh r2, [r4, #6]
	ldrh r1, [r4, #4]
	ldrsh r0, [r4, #6]
	sub r0, r1, r0
	strh r0, [r4, #4]
_021589E4:
	mov r0, #0x12c000
	ldr r1, [r5, #0x4c]
	rsb r0, r0, #0
	cmp r1, r0
	ble _02158A90
	ldr r3, =0x00000199
	mov r0, #0x1000
	str r3, [sp]
	str r0, [sp, #4]
	mov r0, #0x2000
	str r0, [sp, #8]
	ldr r1, =gPlayer
	ldr r0, [r5, #0x44]
	ldr r1, [r1, #0]
	ldr r2, [r5, #0x98]
	ldr r1, [r1, #0x44]
	sub r3, r3, #0x52
	bl BossHelpers__Math__Func_20392BC
	str r0, [r5, #0x98]
	ldrsh r0, [r4, #6]
	cmp r0, #0
	ldrh r0, [r4, #2]
	addgt r0, r0, #0xb6
	suble r0, r0, #0xb6
	strh r0, [r4, #2]
	mov r0, #0x3000
	ldr r1, [r5, #0x98]
	rsb r0, r0, #0
	cmp r1, r0
	movlt r1, r0
	blt _02158A68
	cmp r1, #0x3000
	movgt r1, #0x3000
_02158A68:
	str r1, [r5, #0x98]
	ldrsh r2, [r4, #2]
	ldr r1, =0xFFFFF556
	cmp r2, r1
	movlt r2, r1
	blt _02158A8C
	rsb r0, r1, #0
	cmp r2, r0
	movgt r2, r0
_02158A8C:
	strh r2, [r4, #2]
_02158A90:
	ldrh r1, [r4, #0]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0x78
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r6, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r6]
	ldrsh r2, [r3, r2]
	bl MTX_RotX33_
	ldrh r1, [r4, #2]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0x54
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r6, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r6]
	ldrsh r2, [r3, r2]
	bl MTX_RotX33_
	ldrh r1, [r4, #4]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0x30
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r6, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r6]
	ldrsh r2, [r3, r2]
	bl MTX_RotZ33_
	add r2, r5, #0x238
	add r0, sp, #0x30
	add r1, sp, #0x78
	add r2, r2, #0x400
	bl MTX_Concat33
	add r1, r5, #0x238
	add r0, r1, #0x400
	mov r2, r0
	add r1, sp, #0x54
	bl MTX_Concat33
	ldr r1, [r4, #0x24]
	add r0, r5, #0x44
	add r7, r1, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r7, {r0, r1, r2}
	ldr r1, [r4, #0x24]
	add r6, r5, #0x650
	ldr r0, [r1, #0x4c]
	add lr, sp, #0x24
	add r0, r0, #0x96000
	str r0, [r1, #0x4c]
	ldr r1, [r4, #0x24]
	mov ip, #0
	ldr r0, [r1, #0x48]
	mov r3, #0x1000
	add r0, r0, #0x1e000
	str r0, [r1, #0x48]
	ldmia r6, {r0, r1, r2}
	stmia lr, {r0, r1, r2}
	mov r1, lr
	add r0, sp, #0x18
	add r2, sp, #0xc
	str r3, [sp, #0x1c]
	str ip, [sp, #0x18]
	str ip, [sp, #0x20]
	bl VEC_CrossProduct
	ldr r0, [r4, #0x24]
	add ip, sp, #0xc
	add r4, r0, #0x18c
	ldmia ip!, {r0, r1, r2, r3}
	stmia r4!, {r0, r1, r2, r3}
	ldmia ip!, {r0, r1, r2, r3}
	stmia r4!, {r0, r1, r2, r3}
	ldr r0, [ip]
	str r0, [r4]
	ldr r0, [r5, #0x4c]
	cmp r0, #0x1f4000
	addle sp, sp, #0x9c
	ldmleia sp!, {r4, r5, r6, r7, pc}
	mov r1, #0
	str r1, [r5, #0x98]
	str r1, [r5, #0x9c]
	ldr r0, =Boss6__BossState_StartDiveReturn
	str r1, [r5, #0xa0]
	str r0, [r5, #0x3bc]
	add sp, sp, #0x9c
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Plots the way back to the middle, entering from the side it was rolling to.
NONMATCH_FUNC void Boss6__BossState_StartDiveReturn(Boss6 *work)
{
#ifdef NON_MATCHING
    work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;

    Boss6Stage *stage                 = BOSS6_STAGE_WORK();
    work->gameWork.objWork.position.y = -stage->groundHeight - 0x403F80;
    work->gameWork.objWork.position.z = -(work->mtxBodyWeak.m[3][2] - work->gameWork.objWork.position.z);

    if (work->action.dive.rollSpeed > 0)
    {
        work->action.dive.start.x = BOSS6_RIGHT_SIDE_X;
        work->action.dive.start.y = work->gameWork.objWork.position.y;
    }
    else
    {
        work->action.dive.start.x = BOSS6_LEFT_SIDE_X;
        work->action.dive.start.y = work->gameWork.objWork.position.y;
    }
    work->action.dive.start.z = work->gameWork.objWork.position.z;

    fx32 z                     = work->gameWork.objWork.position.z;
    stage                      = BOSS6_STAGE_WORK();
    work->action.dive.target.x = BOSS6_CENTER_X;
    work->action.dive.target.y = -stage->groundHeight - BOSS6_ENTRY_HEIGHT;
    work->action.dive.target.z = z;
    work->action.dive.progress = 0;
    work->wobble.scale         = 0;

    BossHelpers__SetAnimation(&work->aniBody.ani, B3D_ANIM_JOINT_ANIM, work->aniBody.resources[B3D_RESOURCE_JOINT_ANIM], 6, NULL, FALSE);
    work->action.dive.effect->objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;

    Boss6Stage__SetupMainCamera(work->stage);
    Boss6Stage__SetupSubCamera(work->stage);

    work->bossState = Boss6__BossState_DiveReturn;
    work->bossState(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r6, r0
	ldr r1, [r6, #0x270]
	ldr r0, =Boss6Stage__Singleton
	orr r1, r1, #4
	str r1, [r6, #0x270]
	ldr r0, [r0, #0]
	add r4, r6, #0x374
	bl GetTaskWork_
	ldr r1, [r0, #0x38c]
	ldr r0, =0xFFBFC080
	rsb r1, r1, #0
	add r0, r1, r0
	str r0, [r6, #0x48]
	ldr r1, [r6, #0x460]
	ldr r0, [r6, #0x4c]
	sub r0, r1, r0
	rsb r0, r0, #0
	str r0, [r6, #0x4c]
	ldrsh r0, [r4, #6]
	ldr r2, [r6, #0x4c]
	cmp r0, #0
	ldrgt r1, [r6, #0x48]
	ldrgt r0, =0x00277FE0
	ldrle r1, [r6, #0x48]
	ldrle r0, =0xFFE8FFE0
	str r0, [r4, #0xc]
	str r1, [r4, #0x10]
	str r2, [r4, #0x14]
	ldr r0, =Boss6Stage__Singleton
	ldr r5, [r6, #0x4c]
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r2, [r0, #0x38c]
	ldr r1, =0x00083FE0
	ldr r0, =0xFFDF0080
	rsb r2, r2, #0
	str r1, [r4, #0x18]
	add r0, r2, r0
	str r0, [r4, #0x1c]
	add r0, r6, #0x214
	str r5, [r4, #0x20]
	mov r1, #0
	strh r1, [r4, #0xa]
	str r1, [r6, #0x408]
	str r1, [sp]
	str r1, [sp, #4]
	ldr r2, [r6, #0x75c]
	add r0, r0, #0x400
	mov r3, #6
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x24]
	ldr r0, [r1, #0x18]
	orr r0, r0, #8
	str r0, [r1, #0x18]
	ldr r0, [r6, #0x370]
	bl Boss6Stage__SetupMainCamera
	ldr r0, [r6, #0x370]
	bl Boss6Stage__SetupSubCamera
	ldr r1, =Boss6__BossState_DiveReturn
	mov r0, r6
	str r1, [r6, #0x3bc]
	blx r1
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Flies back, rolled as it arrives.
NONMATCH_FUNC void Boss6__BossState_DiveReturn(Boss6 *work)
{
#ifdef NON_MATCHING
    BOOL done = FALSE;

    work->action.dive.progress += BOSS6_RETURN_PROGRESS_STEP;
    if (work->action.dive.progress > FLOAT_TO_FX32(1.0))
    {
        work->action.dive.progress = FLOAT_TO_FX32(1.0);
        done                       = TRUE;
    }

    work->gameWork.objWork.position.x = mtLerpEx(work->action.dive.progress, work->action.dive.start.x, work->action.dive.target.x, 2);
    work->gameWork.objWork.position.y = mtLerpEx(work->action.dive.progress, work->action.dive.start.y, work->action.dive.target.y, 2);
    work->gameWork.objWork.position.z = mtLerpEx(work->action.dive.progress, work->action.dive.start.z, work->action.dive.target.z, 2);

    work->action.dive.roll = mtLerpEx(work->action.dive.progress, 0, FLOAT_TO_FX32(1.0), 2) * 16;
    work->action.dive.roll += 0x71C;
    if (work->action.dive.rollSpeed < 0)
        work->action.dive.roll = -work->action.dive.roll;

    MTX_RotZ33((MtxFx33 *)&work->aniBody.ani.work.rotation, SinFX(work->action.dive.roll), CosFX(work->action.dive.roll));

    if (done)
        work->bossState = Boss6__BossState_DiveSettle;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	mov r5, r0
	add r2, r5, #0x374
	ldrsh r0, [r2, #0xa]
	mov r4, #0
	mov lr, #2
	add r0, r0, #0x28
	strh r0, [r2, #0xa]
	ldrsh r0, [r2, #0xa]
	mov r9, #0
	mov r8, #0x800
	cmp r0, #0x1000
	movgt r0, #0x1000
	strgth r0, [r2, #0xa]
	ldrsh r7, [r2, #0xa]
	ldr ip, [r2, #0x18]
	ldr r3, [r2, #0xc]
	movgt r4, #1
	mov r6, r7, asr #0x1f
_02158D88:
	sub r10, ip, r3
	umull r1, r0, r10, r7
	mla r0, r10, r6, r0
	mov r10, r10, asr #0x1f
	adds r1, r1, r8
	mla r0, r10, r7, r0
	adc r0, r0, r9
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	cmp lr, #0
	add r3, r3, r1
	sub lr, lr, #1
	bne _02158D88
	str r3, [r5, #0x44]
	ldrsh r7, [r2, #0xa]
	ldr ip, [r2, #0x1c]
	ldr r3, [r2, #0x10]
	mov r6, r7, asr #0x1f
	mov lr, #2
	mov r9, #0
	mov r8, #0x800
_02158DDC:
	sub r10, ip, r3
	umull r1, r0, r10, r7
	mla r0, r10, r6, r0
	mov r10, r10, asr #0x1f
	adds r1, r1, r8
	mla r0, r10, r7, r0
	adc r0, r0, r9
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	cmp lr, #0
	add r3, r3, r1
	sub lr, lr, #1
	bne _02158DDC
	str r3, [r5, #0x48]
	ldrsh r7, [r2, #0xa]
	ldr ip, [r2, #0x20]
	ldr r3, [r2, #0x14]
	mov r6, r7, asr #0x1f
	mov lr, #2
	mov r9, #0
	mov r8, #0x800
_02158E30:
	sub r10, ip, r3
	umull r1, r0, r10, r7
	mla r0, r10, r6, r0
	mov r10, r10, asr #0x1f
	adds r1, r1, r8
	mla r0, r10, r7, r0
	adc r0, r0, r9
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	cmp lr, #0
	add r3, r3, r1
	sub lr, lr, #1
	bne _02158E30
	str r3, [r5, #0x4c]
	ldrsh ip, [r2, #0xa]
	mov r0, #0
	mov r1, #2
	mov r3, ip, asr #0x1f
	mov r7, r0
	mov r6, #0x800
_02158E80:
	rsb r8, r0, #0x1000
	umull lr, r9, r8, ip
	mla r9, r8, r3, r9
	mov r8, r8, asr #0x1f
	mla r9, r8, ip, r9
	adds lr, lr, r6
	adc r8, r9, r7
	mov r9, lr, lsr #0xc
	orr r9, r9, r8, lsl #20
	cmp r1, #0
	add r0, r0, r9
	sub r1, r1, #1
	bne _02158E80
	mov r0, r0, lsl #4
	strh r0, [r2, #4]
	ldrh r0, [r2, #4]
	ldr r3, =FX_SinCosTable_
	add r0, r0, #0x31c
	add r0, r0, #0x400
	strh r0, [r2, #4]
	ldrsh r0, [r2, #6]
	cmp r0, #0
	ldrlth r0, [r2, #4]
	rsblt r0, r0, #0
	strlth r0, [r2, #4]
	ldrh r1, [r2, #4]
	add r0, r5, #0x238
	add r0, r0, #0x400
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r6, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r6]
	ldrsh r2, [r3, r2]
	bl MTX_RotZ33_
	cmp r4, #0
	ldrne r0, =Boss6__BossState_DiveSettle
	strne r0, [r5, #0x3bc]
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Levels out and starts swaying again, then rests.
NONMATCH_FUNC void Boss6__BossState_DiveSettle(Boss6 *work)
{
#ifdef NON_MATCHING
    s32 roll = (s16)work->action.dive.roll;
    if (roll < 0)
    {
        if (-roll <= 0x24)
            roll = 0;
        else
            roll = (s16)(roll + 0x24);
    }
    else if (roll > 0)
    {
        if (roll <= 0x24)
            roll = 0;
        else
            roll = (s16)(roll - 0x24);
    }
    work->action.dive.roll = roll;

    MTX_RotZ33((MtxFx33 *)&work->aniBody.ani.work.rotation, SinFX(work->action.dive.roll), CosFX(work->action.dive.roll));
    Boss6__Approach(&work->wobble.scale, FLOAT_TO_FX32(1.0), 0xCC);

    if (work->action.dive.roll == 0 && work->wobble.scale == FLOAT_TO_FX32(1.0))
        Boss6__BossState_StartIdle(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	add r4, r5, #0x374
	ldrsh r1, [r4, #4]
	cmp r1, #0
	bge _02158F60
	rsb r0, r1, #0
	cmp r0, #0x24
	movle r1, #0
	ble _02158F7C
	add r0, r1, #0x24
	mov r0, r0, lsl #0x10
	mov r1, r0, asr #0x10
	b _02158F7C
_02158F60:
	ble _02158F7C
	cmp r1, #0x24
	movle r1, #0
	ble _02158F7C
	sub r0, r1, #0x24
	mov r0, r0, lsl #0x10
	mov r1, r0, asr #0x10
_02158F7C:
	strh r1, [r4, #4]
	ldrh r1, [r4, #4]
	add r0, r5, #0x238
	ldr r3, =FX_SinCosTable_
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	add r0, r0, #0x400
	bl MTX_RotZ33_
	ldr r1, [r5, #0x408]
	cmp r1, #0x1000
	bge _02158FD8
	rsb r0, r1, #0x1000
	cmp r0, #0xcc
	addgt r0, r1, #0xcc
	strgt r0, [r5, #0x408]
	movle r0, #0x1000
	strle r0, [r5, #0x408]
	b _02158FF4
_02158FD8:
	ble _02158FF4
	sub r0, r1, #0x1000
	cmp r0, #0xcc
	subgt r0, r1, #0xcc
	strgt r0, [r5, #0x408]
	movle r0, #0x1000
	strle r0, [r5, #0x408]
_02158FF4:
	ldrh r0, [r4, #4]
	cmp r0, #0
	ldreq r0, [r5, #0x408]
	cmpeq r0, #0x1000
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl Boss6__BossState_StartIdle
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Turns the cannon towards the player, speeding up and down as it goes; TRUE once it points at them.
NONMATCH_FUNC BOOL Boss6__AimAtPlayer(Boss6 *work)
{
#ifdef NON_MATCHING
    VecFx32 forward = ((VecFx32 *)&work->aniBody.ani.work.rotation)[2];
    VecFx32 cone    = { 0, 0, FLOAT_TO_FX32(1.0) };
    VecFx32 toPlayer;
    VecFx32 difference;
    BOOL aimed = TRUE;

    VEC_Subtract(&gPlayer->aniPlayerModel.ani.work.translation, &work->aniBody.ani.work.translation, &toPlayer);
    VEC_Normalize(&toPlayer, &toPlayer);
    VecMath__KeepInCone(&cone, BOSS6_AIM_CONE, &toPlayer, &toPlayer);
    VEC_Subtract(&toPlayer, &forward, &difference);

    fx32 *speed = &work->action.shoot.aimSpeed.x;
    for (s32 i = 0; i < 3; i++)
    {
        fx32 delta = ((fx32 *)&difference)[i];
        if (MATH_ABS(delta) > BOSS6_AIM_DEADZONE)
        {
            if (delta > 0)
                speed[i] += 2;
            else
                speed[i] -= 2;
            speed[i] = MTM_MATH_CLIP(speed[i], -BOSS6_AIM_MAX_SPEED, BOSS6_AIM_MAX_SPEED);
            aimed    = FALSE;
        }
        else
        {
            Boss6__Approach(&speed[i], 0, 2);
        }

        ((fx32 *)&forward)[i] += speed[i];
    }

    VEC_Normalize(&forward, &forward);
    VecFx32 up = { 0, FLOAT_TO_FX32(1.0), 0 };
    Boss6__SetFacing(work, &up, &forward);

    return aimed;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x54
	mov r6, r0
	add r0, r6, #0x650
	ldmia r0, {r0, r1, r2}
	add r4, sp, #0x48
	stmia r4, {r0, r1, r2}
	ldr r5, =_02178890
	ldr r3, =gPlayer
	ldmia r5, {r0, r1, r2}
	add r4, sp, #0x30
	stmia r4, {r0, r1, r2}
	ldr r0, [r3, #0]
	add r1, r6, #0x25c
	add r2, sp, #0x3c
	add r0, r0, #0x1b0
	add r1, r1, #0x400
	add r4, r6, #0x374
	mov r5, #1
	bl VEC_Subtract
	add r0, sp, #0x3c
	mov r1, r0
	bl VEC_Normalize
	add r2, sp, #0x3c
	ldr r1, =0x00002AAA
	add r0, sp, #0x30
	mov r3, r2
	bl VecMath__KeepInCone
	add r0, sp, #0x3c
	add r1, sp, #0x48
	add r2, sp, #0x24
	bl VEC_Subtract
	mov r9, #0
	add r7, r4, #4
	mov ip, #0x28
	mvn lr, #0x27
	mov r2, r9
	mov r3, r9
	mov r11, r9
	add r0, sp, #0x48
	add r8, sp, #0x24
_021590BC:
	ldr r1, [r8, r9, lsl #2]
	cmp r1, #0
	rsblt r10, r1, #0
	movge r10, r1
	cmp r10, #0x7a
	ble _02159114
	cmp r1, #0
	ldr r1, [r7, r9, lsl #2]
	addgt r1, r1, #2
	suble r1, r1, #2
	str r1, [r7, r9, lsl #2]
	add r1, r4, r9, lsl #2
	ldr r10, [r1, #4]
	cmp r10, lr
	movlt r10, lr
	blt _02159104
	cmp r10, #0x28
	movgt r10, ip
_02159104:
	add r1, r4, r9, lsl #2
	mov r5, r11
	str r10, [r1, #4]
	b _02159160
_02159114:
	add r1, r4, r9, lsl #2
	ldr r10, [r1, #4]
	cmp r10, #0
	bge _02159144
	rsb r10, r10, #0
	cmp r10, #2
	strle r3, [r1, #4]
	ble _02159160
	ldr r1, [r7, r9, lsl #2]
	add r1, r1, #2
	str r1, [r7, r9, lsl #2]
	b _02159160
_02159144:
	ble _02159160
	cmp r10, #2
	strle r2, [r1, #4]
	ble _02159160
	ldr r1, [r7, r9, lsl #2]
	sub r1, r1, #2
	str r1, [r7, r9, lsl #2]
_02159160:
	add r10, r4, r9, lsl #2
	ldr r1, [r0, r9, lsl #2]
	ldr r10, [r10, #4]
	add r1, r1, r10
	str r1, [r0, r9, lsl #2]
	add r9, r9, #1
	cmp r9, #3
	blt _021590BC
	mov r1, r0
	bl VEC_Normalize
	ldr r0, =_02178854
	add r3, sp, #0x18
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r1, sp, #0x48
	add r2, sp, #0xc
	mov r0, r3
	bl VEC_CrossProduct
	add r0, sp, #0xc
	mov r1, r0
	bl VEC_Normalize
	add r0, sp, #0x48
	add r1, sp, #0xc
	add r2, sp, #0
	bl VEC_CrossProduct
	add r0, r6, #0x238
	add r9, r0, #0x400
	add r0, r6, #0x244
	add r1, sp, #0xc
	add r7, r0, #0x400
	ldmia r1, {r0, r1, r2}
	stmia r9, {r0, r1, r2}
	add r8, sp, #0
	ldmia r8, {r0, r1, r2}
	stmia r7, {r0, r1, r2}
	add r4, sp, #0x48
	add r3, r6, #0x650
	ldmia r4, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r5
	add sp, sp, #0x54
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Stops where it is.
NONMATCH_FUNC void Boss6__BossState_InitShoot(Boss6 *work)
{
#ifdef NON_MATCHING
    MI_CpuClear16(&work->action.shoot, sizeof(work->action.shoot));

    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.objWork.velocity.y = 0;
    work->gameWork.objWork.velocity.z = 0;

    work->bossState = Boss6__BossState_StartShoot;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x374
	mov r0, #0
	mov r2, #0x38
	bl MIi_CpuClear16
	mov r1, #0
	str r1, [r4, #0x98]
	str r1, [r4, #0x9c]
	ldr r0, =Boss6__BossState_StartShoot
	str r1, [r4, #0xa0]
	str r0, [r4, #0x3bc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts aiming, remembering where its weak point is.
NONMATCH_FUNC void Boss6__BossState_StartShoot(Boss6 *work)
{
#ifdef NON_MATCHING
    BossHelpers__SetAnimation(&work->aniBody.ani, B3D_ANIM_JOINT_ANIM, work->aniBody.resources[B3D_RESOURCE_JOINT_ANIM], 1, NULL, FALSE);
    work->action.shoot.timer = BOSS6_SHOOT_AIM_FRAMES;

    work->action.shoot.target   = *(VecFx32 *)work->mtxBodyWeak.m[3];
    work->action.shoot.target.y = -work->action.shoot.target.y;
    work->action.shoot.start    = work->gameWork.objWork.position;

    work->bossState = Boss6__BossState_Aim;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0x214
	ldr r2, [r4, #0x75c]
	add r0, r0, #0x400
	mov r3, #1
	bl BossHelpers__SetAnimation
	add r1, r4, #0x58
	add r0, r4, #0x300
	mov r2, #0x78
	strh r2, [r0, #0x74]
	add r0, r1, #0x400
	add r3, r4, #0x384
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r4, #0x388]
	add r0, r4, #0x44
	rsb r1, r1, #0
	str r1, [r4, #0x388]
	add r3, r4, #0x390
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, =Boss6__BossState_Aim
	str r0, [r4, #0x3bc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Follows the player with the cannon until it points at them or the time is up, holding its place.
NONMATCH_FUNC void Boss6__BossState_Aim(Boss6 *work)
{
#ifdef NON_MATCHING
    if (!Boss6Stage__IsPlayerOnPlatform(work->stage))
    {
        work->bossState = Boss6__BossState_ReturnFromShot;
        return;
    }

    BOOL done = Boss6__AimAtPlayer(work);

    if (work->action.shoot.timer != 0)
        work->action.shoot.timer--;
    else
        done = TRUE;

    VecFx32 weak;
    weak.x = work->mtxBodyWeak.m[3][0];
    weak.y = -work->mtxBodyWeak.m[3][1];
    weak.z = work->mtxBodyWeak.m[3][2];

    fx32 *velocity = &work->gameWork.objWork.velocity.x;
    for (s32 i = 0; i < 3; i++)
    {
        velocity[i] = BossHelpers__Math__Func_20392BC(((fx32 *)&weak)[i], ((fx32 *)&work->action.shoot.target)[i], velocity[i], 0xCC, 0xCC, 0x1000, 0x5000);
    }

    if (!done)
        return;

    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.objWork.velocity.y = 0;
    work->gameWork.objWork.velocity.z = 0;
    work->bossState                   = Boss6__BossState_Fire;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x1c
	mov r10, r0
	ldr r0, [r10, #0x370]
	add r4, r10, #0x374
	bl Boss6Stage__IsPlayerOnPlatform
	cmp r0, #0
	ldreq r0, =Boss6__BossState_ReturnFromShot
	addeq sp, sp, #0x1c
	streq r0, [r10, #0x3bc]
	ldmeqia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r0, r10
	bl Boss6__AimAtPlayer
	ldrh r1, [r4, #0]
	str r0, [sp, #0xc]
	add r7, r10, #0x98
	cmp r1, #0
	subne r0, r1, #1
	strneh r0, [r4]
	moveq r0, #1
	ldr r1, [r10, #0x45c]
	streq r0, [sp, #0xc]
	ldr r2, [r10, #0x458]
	ldr r0, [r10, #0x460]
	rsb r1, r1, #0
	add r8, r4, #0x10
	str r2, [sp, #0x10]
	str r1, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r9, #0
	mov r11, #0xcc
	mov r6, #0x1000
	mov r5, #0x5000
	add r4, sp, #0x10
_02159354:
	str r11, [sp]
	str r6, [sp, #4]
	str r5, [sp, #8]
	ldr r0, [r4, r9, lsl #2]
	ldr r1, [r8, r9, lsl #2]
	ldr r2, [r7, r9, lsl #2]
	mov r3, r11
	bl BossHelpers__Math__Func_20392BC
	str r0, [r7, r9, lsl #2]
	add r9, r9, #1
	cmp r9, #3
	blt _02159354
	ldr r0, [sp, #0xc]
	cmp r0, #0
	addeq sp, sp, #0x1c
	ldmeqia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r1, #0
	str r1, [r10, #0x98]
	str r1, [r10, #0x9c]
	ldr r0, =Boss6__BossState_Fire
	str r1, [r10, #0xa0]
	str r0, [r10, #0x3bc]
	add sp, sp, #0x1c
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Fires a shot from the cannon.
NONMATCH_FUNC void Boss6__BossState_Fire(Boss6 *work)
{
#ifdef NON_MATCHING
    VecFx32 position;
    VecFx32 direction;

    Boss6__GetMuzzlePosition(work, BOSS6_SHOT_DISTANCE, &position);
    position.y = -position.y;
    Boss6__GetMuzzleDirection(work, &direction);
    direction.y = -direction.y;
    VEC_Normalize(&direction, &direction);

    Boss6__SpawnMissile(work->stage, position.x, position.y, position.z, &direction, BOSS6_SHOT_SPEED, BOSS6_SHOT_PARAM);
    work->attackCount++;
    BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, position.x, -position.y, position.z);

    PlaySfxEx(work->sndHandle, -1, -1, -1, 0, BOSS6_SFX_SHOT);
    DisableSpatialVolume();
    ProcessSpatialVoiceClip(work->sndHandle, (VecFx32 *)work->mtxBodyMuzzle.m[3]);
    EnableSpatialVolume();

    work->bossState = Boss6__BossState_StartRecoil;
    work->bossState(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x24
	add r2, sp, #0x18
	mov r1, #0x14000
	mov r4, r0
	bl Boss6__GetMuzzlePosition
	ldr r0, [sp, #0x1c]
	add r1, sp, #0xc
	rsb r2, r0, #0
	mov r0, r4
	str r2, [sp, #0x1c]
	bl Boss6__GetMuzzleDirection
	ldr r1, [sp, #0x10]
	add r0, sp, #0xc
	rsb r2, r1, #0
	mov r1, r0
	str r2, [sp, #0x10]
	bl VEC_Normalize
	add r1, sp, #0xc
	ldr r0, =0x00001333
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #0x16c
	str r0, [sp, #8]
	ldr r0, [r4, #0x370]
	ldr r1, [sp, #0x18]
	ldr r2, [sp, #0x1c]
	ldr r3, [sp, #0x20]
	bl Boss6__SpawnMissile
	add r1, r4, #0x400
	ldrh r2, [r1, #0x24]
	mov r0, #0
	add r2, r2, #1
	strh r2, [r1, #0x24]
	ldr r2, [sp, #0x1c]
	ldr r1, [sp, #0x18]
	ldr r3, [sp, #0x20]
	rsb r2, r2, #0
	bl BossFX__CreateBomb
	mov r0, #0
	str r0, [sp]
	mov r0, #0x96
	sub r1, r0, #0x97
	str r0, [sp, #4]
	ldr r0, [r4, #0xa88]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	add r1, r4, #0x88
	ldr r0, [r4, #0xa88]
	add r1, r1, #0x400
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	ldr r1, =Boss6__BossState_StartRecoil
	mov r0, r4
	str r1, [r4, #0x3bc]
	blx r1
	add sp, sp, #0x24
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Pushes itself back from the shot.
NONMATCH_FUNC void Boss6__BossState_StartRecoil(Boss6 *work)
{
#ifdef NON_MATCHING
    Boss6__GetMuzzleDirection(work, &work->action.shoot.direction);
    work->action.shoot.direction.x = -work->action.shoot.direction.x;
    work->action.shoot.direction.z = -work->action.shoot.direction.z;
    VEC_Normalize(&work->action.shoot.direction, &work->action.shoot.direction);
    work->action.shoot.speed = BOSS6_RECOIL_SPEED;

    work->bossState = Boss6__BossState_Recoil;
    work->bossState(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x39c
	bl Boss6__GetMuzzleDirection
	ldr r1, [r4, #0x39c]
	add r0, r4, #0x39c
	rsb r1, r1, #0
	str r1, [r4, #0x39c]
	ldr r2, [r4, #0x3a4]
	mov r1, r0
	rsb r2, r2, #0
	str r2, [r4, #0x3a4]
	bl VEC_Normalize
	mov r0, #0x5000
	str r0, [r4, #0x3a8]
	ldr r1, =Boss6__BossState_Recoil
	mov r0, r4
	str r1, [r4, #0x3bc]
	blx r1
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Slows down from the recoil, its sway fading out.
NONMATCH_FUNC void Boss6__BossState_Recoil(Boss6 *work)
{
#ifdef NON_MATCHING
    Boss6__Approach(&work->action.shoot.speed, 0, 0x333);

    work->gameWork.objWork.velocity.x = FX_Mul(work->action.shoot.speed, work->action.shoot.direction.x);
    work->gameWork.objWork.velocity.y = FX_Mul(work->action.shoot.speed, work->action.shoot.direction.y);
    work->gameWork.objWork.velocity.z = FX_Mul(work->action.shoot.speed, work->action.shoot.direction.z);

    Boss6__Approach(&work->wobble.scale, 0, 0x199);

    if (work->action.shoot.speed == 0)
        work->bossState = Boss6__BossState_ReturnFromShot;
#else
    // clang-format off
	ldr r3, [r0, #0x3a8]
	cmp r3, #0
	bge _0215953C
	ldr r1, =0x00000333
	rsb r2, r3, #0
	cmp r2, r1
	movle r1, #0
	strle r1, [r0, #0x3a8]
	ble _02159558
	add r1, r3, #0x33
	add r1, r1, #0x300
	str r1, [r0, #0x3a8]
	b _02159558
_0215953C:
	ble _02159558
	ldr r1, =0x00000333
	cmp r3, r1
	subgt r1, r3, r1
	strgt r1, [r0, #0x3a8]
	movle r1, #0
	strle r1, [r0, #0x3a8]
_02159558:
	ldr r3, [r0, #0x3a8]
	ldr r1, [r0, #0x39c]
	mov r2, #0
	smull ip, r1, r3, r1
	adds r3, ip, #0x800
	adc r1, r1, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r1, lsl #20
	str r3, [r0, #0x98]
	ldr r3, [r0, #0x3a8]
	ldr r1, [r0, #0x3a0]
	smull ip, r1, r3, r1
	adds r3, ip, #0x800
	adc r1, r1, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r1, lsl #20
	str r3, [r0, #0x9c]
	ldr r3, [r0, #0x3a8]
	ldr r1, [r0, #0x3a4]
	smull ip, r1, r3, r1
	adds r3, ip, #0x800
	adc r1, r1, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r1, lsl #20
	str r3, [r0, #0xa0]
	ldr ip, [r0, #0x408]
	cmp ip, #0
	bge _021595EC
	ldr r1, =0x00000199
	rsb r3, ip, #0
	cmp r3, r1
	strle r2, [r0, #0x408]
	ble _02159604
	add r1, ip, #0x99
	add r1, r1, #0x100
	str r1, [r0, #0x408]
	b _02159604
_021595EC:
	ble _02159604
	ldr r1, =0x00000199
	cmp ip, r1
	subgt r1, ip, r1
	strgt r1, [r0, #0x408]
	strle r2, [r0, #0x408]
_02159604:
	ldr r1, [r0, #0x3a8]
	cmp r1, #0
	ldreq r1, =Boss6__BossState_ReturnFromShot
	streq r1, [r0, #0x3bc]
	bx lr
// clang-format on
#endif
}

// Turns forward again and drifts back to where it aimed from, then rests.
NONMATCH_FUNC void Boss6__BossState_ReturnFromShot(Boss6 *work)
{
#ifdef NON_MATCHING
    BOOL done    = FALSE;
    BOOL turned  = Boss6__TurnTo(work, 0xB6);
    BOOL arrived = TRUE;

    fx32 *velocity = &work->gameWork.objWork.velocity.x;
    for (s32 i = 0; i < 3; i++)
    {
        fx32 difference = ((fx32 *)&work->action.shoot.start)[i] - ((fx32 *)&work->gameWork.objWork.position)[i];
        if (MATH_ABS(difference) < 0xA000)
        {
            Boss6__Approach(&velocity[i], 0, 0x333);
            if (MATH_ABS(velocity[i]) <= 0x1000)
                velocity[i] = 0;
            if (velocity[i] != 0)
                arrived = FALSE;
        }
        else
        {
            Boss6__Approach(&velocity[i], difference, 0x333 >> 1);
            velocity[i] = MTM_MATH_CLIP(velocity[i], -0x2000, 0x2000);
            arrived     = FALSE;
        }
    }

    if (arrived)
    {
        Boss6__Approach(&work->wobble.scale, FLOAT_TO_FX32(1.0), 0x199);
        if (work->wobble.scale == FLOAT_TO_FX32(1.0))
            done = TRUE;
    }

    if (done && turned && arrived)
        Boss6__Action_Idle(work, Boss6Stage__GetAttackDelay(work->stage));
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	mov r6, r0
	mov r2, #0
	mov r1, #0xb6
	add r4, r6, #0x374
	str r2, [sp]
	mov r5, #1
	bl Boss6__TurnTo
	mov r1, #0
	mov r3, #0x2000
	ldr r2, =0x00000333
	add r8, r6, #0x98
	rsb r3, r3, #0
	mov lr, r1
	mov r7, r1
	mov ip, r1
	mov r11, r1
_02159668:
	add r9, r4, r1, lsl #2
	add r10, r6, r1, lsl #2
	ldr r9, [r9, #0x1c]
	ldr r10, [r10, #0x44]
	subs r9, r9, r10
	rsbmi r10, r9, #0
	movpl r10, r9
	cmp r10, #0xa000
	bge _0215970C
	add r9, r6, r1, lsl #2
	ldr r10, [r9, #0x98]
	cmp r10, #0
	bge _021596C0
	rsb r10, r10, #0
	cmp r10, r2
	strle r7, [r9, #0x98]
	ble _021596DC
	ldr r9, [r8, r1, lsl #2]
	add r9, r9, #0x33
	add r9, r9, #0x300
	str r9, [r8, r1, lsl #2]
	b _021596DC
_021596C0:
	ble _021596DC
	cmp r10, r2
	strle lr, [r9, #0x98]
	ble _021596DC
	ldr r9, [r8, r1, lsl #2]
	sub r9, r9, r2
	str r9, [r8, r1, lsl #2]
_021596DC:
	add r9, r6, r1, lsl #2
	ldr r9, [r9, #0x98]
	cmp r9, #0
	rsblt r9, r9, #0
	cmp r9, #0x1000
	addle r9, r6, r1, lsl #2
	strle ip, [r9, #0x98]
	add r9, r6, r1, lsl #2
	ldr r9, [r9, #0x98]
	cmp r9, #0
	movne r5, r11
	b _02159788
_0215970C:
	add r5, r6, r1, lsl #2
	ldr r10, [r5, #0x98]
	cmp r10, r9
	bge _02159740
	sub r10, r9, r10
	cmp r10, r2, lsr #1
	strle r9, [r5, #0x98]
	ble _02159760
	ldr r5, [r8, r1, lsl #2]
	add r5, r5, #0x99
	add r5, r5, #0x100
	str r5, [r8, r1, lsl #2]
	b _02159760
_02159740:
	ble _02159760
	sub r10, r10, r9
	cmp r10, r2, lsr #1
	strle r9, [r5, #0x98]
	ble _02159760
	ldr r5, [r8, r1, lsl #2]
	sub r5, r5, r2, lsr #1
	str r5, [r8, r1, lsl #2]
_02159760:
	add r5, r6, r1, lsl #2
	ldr r9, [r5, #0x98]
	cmp r9, r3
	movlt r9, r3
	blt _0215977C
	cmp r9, #0x2000
	movgt r9, #0x2000
_0215977C:
	add r5, r6, r1, lsl #2
	str r9, [r5, #0x98]
	mov r5, #0
_02159788:
	add r1, r1, #1
	cmp r1, #3
	blt _02159668
	cmp r5, #0
	beq _02159800
	ldr r3, [r6, #0x408]
	cmp r3, #0x1000
	bge _021597D0
	ldr r1, =0x00000199
	rsb r2, r3, #0x1000
	cmp r2, r1
	movle r1, #0x1000
	strle r1, [r6, #0x408]
	ble _021597F0
	add r1, r3, #0x99
	add r1, r1, #0x100
	str r1, [r6, #0x408]
	b _021597F0
_021597D0:
	ble _021597F0
	ldr r1, =0x00000199
	sub r2, r3, #0x1000
	cmp r2, r1
	subgt r1, r3, r1
	strgt r1, [r6, #0x408]
	movle r1, #0x1000
	strle r1, [r6, #0x408]
_021597F0:
	ldr r1, [r6, #0x408]
	cmp r1, #0x1000
	moveq r1, #1
	streq r1, [sp]
_02159800:
	ldr r1, [sp]
	cmp r1, #0
	cmpne r0, #0
	cmpne r5, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, [r6, #0x370]
	bl Boss6Stage__GetAttackDelay
	mov r1, r0
	mov r0, r6
	bl Boss6__Action_Idle
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Picks a new jitter every few frames while dazed.
NONMATCH_FUNC void Boss6__ProcessShake(Boss6 *work, Boss6Hit *hit)
{
#ifdef NON_MATCHING
    if (hit->shakeTimer != 0)
        hit->shakeTimer--;

    if (hit->shakeTimer != 0)
        return;

    hit->shakeRadius = FX_Mul(mtMathRand() & 0xF00, 0xF000);
    hit->shakeAngle  = mtMathRand() & 0xFF00;
    hit->shake.x     = FX_Mul(hit->shakeRadius, CosFX(hit->shakeAngle));
    hit->shake.y     = FX_Mul(hit->shakeRadius, SinFX(hit->shakeAngle));
    hit->shakeTimer  = 4;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	ldrh r0, [r1, #6]
	cmp r0, #0
	subne r0, r0, #1
	strneh r0, [r1, #6]
	ldrh r0, [r1, #6]
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r4, =_mt_math_rand
	ldr r3, =0x00196225
	ldr r2, [r4, #0]
	ldr ip, =0x3C6EF35F
	mov lr, #0
	mla r0, r2, r3, ip
	mov r2, r0, lsr #0x10
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	and r5, r2, #0xf00
	mov r2, #0xf000
	umull r7, r6, r5, r2
	mla r6, r5, lr, r6
	mov lr, r5, asr #0x1f
	adds r5, r7, #0x800
	mla r6, lr, r2, r6
	adc r2, r6, #0
	mov r5, r5, lsr #0xc
	str r0, [r4]
	orr r5, r5, r2, lsl #20
	str r5, [r1]
	ldr r0, [r4, #0]
	ldr lr, =FX_SinCosTable_
	mla r2, r0, r3, ip
	mov r0, r2, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r2, [r4]
	bic r0, r0, #0xff
	strh r0, [r1, #4]
	ldrh r2, [r1, #4]
	ldr r3, [r1, #0]
	mov r0, #4
	mov r2, r2, asr #4
	mov r2, r2, lsl #1
	add r2, r2, #1
	mov r2, r2, lsl #1
	ldrsh r2, [lr, r2]
	smull r4, r2, r3, r2
	adds r3, r4, #0x800
	adc r2, r2, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r2, lsl #20
	str r3, [r1, #8]
	ldrh r2, [r1, #4]
	ldr r3, [r1, #0]
	mov r2, r2, asr #4
	mov r2, r2, lsl #2
	ldrsh r2, [lr, r2]
	smull r4, r2, r3, r2
	adds r3, r4, #0x800
	adc r2, r2, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r2, lsl #20
	str r3, [r1, #0xc]
	strh r0, [r1, #6]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Drifts from one side of the arena to the other, bobbing.
NONMATCH_FUNC void Boss6__ProcessSway(Boss6 *work, Boss6Hit *hit)
{
#ifdef NON_MATCHING
    if (work->gameWork.objWork.position.x <= BOSS6_HIT_LEFT_X)
        hit->moveRight = TRUE;
    if (work->gameWork.objWork.position.x >= BOSS6_HIT_RIGHT_X)
        hit->moveRight = FALSE;

    work->gameWork.objWork.velocity.x = hit->moveRight ? BOSS6_HIT_DRIFT_SPEED : -BOSS6_HIT_DRIFT_SPEED;

    hit->swayAngle += BOSS6_HIT_SWAY_STEP;
    hit->sway.y = FX_Mul(SinFX(hit->swayAngle), BOSS6_HIT_SWAY_SIZE);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r2, [r0, #0x44]
	cmp r2, #0x14000
	movle r2, #1
	strle r2, [r1, #0x14]
	ldr r3, [r0, #0x44]
	ldr r2, =0x000F3FC0
	cmp r3, r2
	movge r2, #0
	strge r2, [r1, #0x14]
	ldr r2, [r1, #0x14]
	ldr r3, =FX_SinCosTable_
	cmp r2, #0
	mov r2, #0x4000
	rsbeq r2, r2, #0
	str r2, [r0, #0x98]
	ldrh r0, [r1, #0x18]
	mov r2, #0
	add r0, r0, #0x31c
	add r0, r0, #0x400
	strh r0, [r1, #0x18]
	ldrh ip, [r1, #0x18]
	mov r0, #0xf000
	mov ip, ip, asr #4
	mov ip, ip, lsl #2
	ldrsh r3, [r3, ip]
	umull lr, ip, r3, r0
	mla ip, r3, r2, ip
	mov r2, r3, asr #0x1f
	mla ip, r2, r0, ip
	adds r3, lr, #0x800
	adc r0, ip, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r0, lsl #20
	str r2, [r1, #0x20]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Loses its balance, to one side or the other.
NONMATCH_FUNC void Boss6__BossState_InitHit(Boss6 *work)
{
#ifdef NON_MATCHING
    MI_CpuClear16(&work->action.hit, sizeof(work->action.hit));
    work->action.hit.moveRight = mtMathRand() & 1;

    work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.objWork.velocity.y = 0;
    work->gameWork.objWork.velocity.z = 0;

    BossHelpers__SetAnimation(&work->aniBody.ani, B3D_ANIM_JOINT_ANIM, work->aniBody.resources[B3D_RESOURCE_JOINT_ANIM], 5, NULL, FALSE);
    work->bossState = Boss6__BossState_StartKnockback;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r1, r4, #0x374
	mov r0, #0
	mov r2, #0x2c
	bl MIi_CpuClear16
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr ip, [r2]
	ldr r1, =0x3C6EF35F
	add r3, r4, #0x214
	mla r1, ip, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	and r0, r0, #1
	str r0, [r4, #0x388]
	ldr r0, [r4, #0x270]
	mov r1, #0
	bic r0, r0, #4
	str r0, [r4, #0x270]
	str r1, [r4, #0x98]
	str r1, [r4, #0x9c]
	str r1, [r4, #0xa0]
	str r1, [sp]
	str r1, [sp, #4]
	ldr r2, [r4, #0x75c]
	add r0, r3, #0x400
	mov r3, #5
	bl BossHelpers__SetAnimation
	ldr r0, =Boss6__BossState_StartKnockback
	str r0, [r4, #0x3bc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Is thrown back and down.
NONMATCH_FUNC void Boss6__BossState_StartKnockback(Boss6 *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.z = -0x5000;
    work->gameWork.objWork.velocity.y = 0x5000;
    work->bossState                   = Boss6__BossState_Knockback;
#else
    // clang-format off
	mov r1, #0x5000
	rsb r1, r1, #0
	str r1, [r0, #0xa0]
	mov r2, #0x5000
	ldr r1, =Boss6__BossState_Knockback
	str r2, [r0, #0x9c]
	str r1, [r0, #0x3bc]
	bx lr
// clang-format on
#endif
}

// Slows down from the blow.
NONMATCH_FUNC void Boss6__BossState_Knockback(Boss6 *work)
{
#ifdef NON_MATCHING
    Boss6__Approach(&work->gameWork.objWork.velocity.z, 0, 0x199);
    Boss6__Approach(&work->gameWork.objWork.velocity.y, FLOAT_TO_FX32(1.0), 0xCC);
    Boss6__TurnTo(work, 0xB6);

    if (work->gameWork.objWork.velocity.z == 0)
        work->bossState = Boss6__BossState_Dazed;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r2, [r4, #0xa0]
	cmp r2, #0
	bge _02159AE0
	ldr r0, =0x00000199
	rsb r1, r2, #0
	cmp r1, r0
	movle r0, #0
	strle r0, [r4, #0xa0]
	ble _02159AFC
	add r0, r2, #0x99
	add r0, r0, #0x100
	str r0, [r4, #0xa0]
	b _02159AFC
_02159AE0:
	ble _02159AFC
	ldr r0, =0x00000199
	cmp r2, r0
	subgt r0, r2, r0
	strgt r0, [r4, #0xa0]
	movle r0, #0
	strle r0, [r4, #0xa0]
_02159AFC:
	ldr r1, [r4, #0x9c]
	cmp r1, #0x1000
	bge _02159B24
	rsb r0, r1, #0x1000
	cmp r0, #0xcc
	addgt r0, r1, #0xcc
	strgt r0, [r4, #0x9c]
	movle r0, #0x1000
	strle r0, [r4, #0x9c]
	b _02159B40
_02159B24:
	ble _02159B40
	sub r0, r1, #0x1000
	cmp r0, #0xcc
	subgt r0, r1, #0xcc
	strgt r0, [r4, #0x9c]
	movle r0, #0x1000
	strle r0, [r4, #0x9c]
_02159B40:
	mov r0, r4
	mov r1, #0xb6
	bl Boss6__TurnTo
	ldr r0, [r4, #0xa0]
	cmp r0, #0
	ldreq r0, =Boss6__BossState_Dazed
	streq r0, [r4, #0x3bc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Sinks and shakes, its weak point open once it has come back close enough, until it recovers.
NONMATCH_FUNC void Boss6__BossState_Dazed(Boss6 *work)
{
#ifdef NON_MATCHING
    // the jitter is added on top of the position, so last frame's is taken off first
    VEC_Subtract(&work->gameWork.objWork.position, &work->action.hit.shake, &work->gameWork.objWork.position);
    VEC_Subtract(&work->gameWork.objWork.position, &work->action.hit.sway, &work->gameWork.objWork.position);

    Boss6__TurnTo(work, 0xB6);

    if (work->gameWork.objWork.position.z < -0x64000)
    {
        Boss6__Approach(&work->gameWork.objWork.velocity.z, FLOAT_TO_FX32(1.0), 0x199);
    }
    else
    {
        work->gameWork.objWork.velocity.z = 0;
        work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    }

    Boss6__Approach(&work->gameWork.objWork.velocity.y, FLOAT_TO_FX32(1.0), 0xCC);

    Boss6Stage *stage = BOSS6_STAGE_WORK();
    if (-stage->groundHeight - 0x6E000 < work->gameWork.objWork.position.y)
        work->gameWork.objWork.velocity.y = 0;

    Boss6__ProcessShake(work, &work->action.hit);
    Boss6__ProcessSway(work, &work->action.hit);

    VEC_Add(&work->gameWork.objWork.position, &work->action.hit.shake, &work->gameWork.objWork.position);
    VEC_Add(&work->gameWork.objWork.position, &work->action.hit.sway, &work->gameWork.objWork.position);

    if ((work->gameWork.colliders[1].flag & OBS_RECT_WORK_FLAG_ENABLED) == 0)
        return;

    if (work->action.hit.timer++ > BOSS6_HIT_FRAMES)
        work->bossState = Boss6__BossState_Recover;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	add r4, r5, #0x374
	add r0, r5, #0x44
	add r1, r4, #8
	mov r2, r0
	bl VEC_Subtract
	add r0, r5, #0x44
	add r1, r4, #0x1c
	mov r2, r0
	bl VEC_Subtract
	mov r0, r5
	mov r1, #0xb6
	bl Boss6__TurnTo
	mov r0, #0x64000
	ldr r1, [r5, #0x4c]
	rsb r0, r0, #0
	cmp r1, r0
	bge _02159C0C
	ldr r2, [r5, #0xa0]
	cmp r2, #0x1000
	bge _02159BE8
	ldr r0, =0x00000199
	rsb r1, r2, #0x1000
	cmp r1, r0
	movle r0, #0x1000
	strle r0, [r5, #0xa0]
	ble _02159C20
	add r0, r2, #0x99
	add r0, r0, #0x100
	str r0, [r5, #0xa0]
	b _02159C20
_02159BE8:
	ble _02159C20
	ldr r0, =0x00000199
	sub r1, r2, #0x1000
	cmp r1, r0
	subgt r0, r2, r0
	strgt r0, [r5, #0xa0]
	movle r0, #0x1000
	strle r0, [r5, #0xa0]
	b _02159C20
_02159C0C:
	mov r0, #0
	str r0, [r5, #0xa0]
	ldr r0, [r5, #0x270]
	orr r0, r0, #4
	str r0, [r5, #0x270]
_02159C20:
	ldr r1, [r5, #0x9c]
	cmp r1, #0x1000
	bge _02159C48
	rsb r0, r1, #0x1000
	cmp r0, #0xcc
	addgt r0, r1, #0xcc
	strgt r0, [r5, #0x9c]
	movle r0, #0x1000
	strle r0, [r5, #0x9c]
	b _02159C64
_02159C48:
	ble _02159C64
	sub r0, r1, #0x1000
	cmp r0, #0xcc
	subgt r0, r1, #0xcc
	strgt r0, [r5, #0x9c]
	movle r0, #0x1000
	strle r0, [r5, #0x9c]
_02159C64:
	ldr r0, =Boss6Stage__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, [r0, #0x38c]
	ldr r0, [r5, #0x48]
	rsb r1, r1, #0
	sub r1, r1, #0x6e000
	cmp r1, r0
	movlt r0, #0
	strlt r0, [r5, #0x9c]
	mov r0, r5
	mov r1, r4
	bl Boss6__ProcessShake
	mov r0, r5
	mov r1, r4
	bl Boss6__ProcessSway
	add r0, r5, #0x44
	add r1, r4, #8
	mov r2, r0
	bl VEC_Add
	add r0, r5, #0x44
	add r1, r4, #0x1c
	mov r2, r0
	bl VEC_Add
	ldr r0, [r5, #0x270]
	tst r0, #4
	ldmeqia sp!, {r3, r4, r5, pc}
	ldrh r1, [r4, #0x28]
	add r0, r1, #1
	strh r0, [r4, #0x28]
	cmp r1, #0x258
	ldrhi r0, =Boss6__BossState_Recover
	strhi r0, [r5, #0x3bc]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Nobody finished it: it gets some health back and returns.
NONMATCH_FUNC void Boss6__BossState_Recover(Boss6 *work)
{
#ifdef NON_MATCHING
    BossHelpers__SetAnimation(&work->aniBody.ani, B3D_ANIM_JOINT_ANIM, work->aniBody.resources[B3D_RESOURCE_JOINT_ANIM], 6, NULL, FALSE);
    work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

    work->stage->health = 0x199;
    UpdateBossHealthHUD(work->stage->health);

    work->bossState = Boss6__BossState_ReturnFromHit;
    work->bossState(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0x214
	ldr r2, [r4, #0x75c]
	add r0, r0, #0x400
	mov r3, #6
	bl BossHelpers__SetAnimation
	ldr r0, [r4, #0x270]
	ldr r1, =0x00000199
	bic r0, r0, #4
	str r0, [r4, #0x270]
	ldr r0, [r4, #0x370]
	add r0, r0, #0x300
	strh r1, [r0, #0x80]
	ldr r0, [r4, #0x370]
	add r0, r0, #0x300
	ldrsh r0, [r0, #0x80]
	bl UpdateBossHealthHUD
	ldr r1, =Boss6__BossState_ReturnFromHit
	mov r0, r4
	str r1, [r4, #0x3bc]
	blx r1
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Flies back to the middle.
NONMATCH_FUNC void Boss6__BossState_ReturnFromHit(Boss6 *work)
{
#ifdef NON_MATCHING
    if (Boss6__MoveToCenter(work, 0xCC, 0x199, 0x3000, 0x5000))
        Boss6__Action_Idle(work, 0);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r1, #0xcc
	mov ip, #0x5000
	add r2, r1, #0xcd
	mov r3, #0x3000
	mov r4, r0
	str ip, [sp]
	bl Boss6__MoveToCenter
	cmp r0, #0
	addeq sp, sp, #4
	ldmeqia sp!, {r3, r4, pc}
	mov r0, r4
	mov r1, #0
	bl Boss6__Action_Idle
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Stops everything, takes the player out of control and explodes.
NONMATCH_FUNC void Boss6__BossState_InitDie(Boss6 *work)
{
#ifdef NON_MATCHING
    MI_CpuClear16(&work->action.die, sizeof(work->action.die));

    work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    playerGameStatus.flags &= ~PLAYERGAMESTATUS_FLAG_FREEZE_TIME;
    StopStageBGM();

    Player__Action_Blank(gPlayer);
    Player__ChangeAction(gPlayer, PLAYER_ACTION_HOMING_ATTACK);
    gPlayer->blinkTimer = 0;
    BossHelpers__Player__LockControl(gPlayer);

    work->aniBody.ani.speedMultiplier = 0;
    work->wobble.scale                = 0;
    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.objWork.velocity.y = 0;
    work->gameWork.objWork.velocity.z = 0;

    work->stage->stopScroll                               = TRUE;
    BossArena__GetBackgroundAnimator()->speedMultiplier = 0;
    EnableObjectManagerFlag2();
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;
    work->stage->gameWork.objWork.flag |= STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;

    BossFX__CreateCondorExplode2(BOSSFX3D_FLAG_NONE, work->gameWork.objWork.position.x, -work->gameWork.objWork.position.y, work->gameWork.objWork.position.z);
    PlaySfxEx(NULL, -1, -1, -1, 0, BOSS6_SFX_DEATH);

    work->action.die.timer = 0;
    work->bossState        = Boss6__BossState_DieWait;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r5, r0
	add r4, r5, #0x374
	mov r1, r4
	mov r0, #0
	mov r2, #0xa
	bl MIi_CpuClear16
	ldr r1, [r5, #0x270]
	ldr r0, =playerGameStatus
	bic r1, r1, #4
	str r1, [r5, #0x270]
	ldr r1, [r0, #0]
	bic r1, r1, #1
	str r1, [r0]
	bl StopStageBGM
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl Player__Action_Blank
	ldr r0, =gPlayer
	mov r1, #0x12
	ldr r0, [r0, #0]
	bl Player__ChangeAction
	mov r2, #0
	ldr r1, =gPlayer
	ldr r0, [r1, #0]
	add r0, r0, #0x600
	strh r2, [r0, #0x82]
	ldr r0, [r1, #0]
	bl BossHelpers__Player__LockControl
	mov r0, #0
	str r0, [r5, #0x72c]
	str r0, [r5, #0x408]
	str r0, [r5, #0x98]
	str r0, [r5, #0x9c]
	str r0, [r5, #0xa0]
	mov r1, #1
	ldr r0, [r5, #0x370]
	str r1, [r0, #0xa2c]
	bl BossArena__GetBackgroundAnimator
	mov r1, #0
	str r1, [r0, #0x118]
	bl EnableObjectManagerFlag2
	ldr r1, [r5, #0x18]
	mov r0, #0
	orr r1, r1, #0x20
	str r1, [r5, #0x18]
	ldr r2, [r5, #0x370]
	ldr r1, [r2, #0x18]
	orr r1, r1, #0x20
	str r1, [r2, #0x18]
	ldr r1, [r5, #0x44]
	ldr r2, [r5, #0x48]
	ldr r3, [r5, #0x4c]
	rsb r2, r2, #0
	bl BossFX__CreateCondorExplode2
	mov r0, #0
	str r0, [sp]
	mov r1, #0x95
	str r1, [sp, #4]
	sub r1, r1, #0x96
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r0, #0
	strh r0, [r4, #8]
	ldr r0, =Boss6__BossState_DieWait
	str r0, [r5, #0x3bc]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Then the touch screen's camera closes in on it.
NONMATCH_FUNC void Boss6__BossState_DieWait(Boss6 *work)
{
#ifdef NON_MATCHING
    if (++work->action.die.timer != 0x5A)
        return;

    BossArenaCamera *camera = BossArena__GetCamera(2);
    BossArena__SetTracker1TargetPos(camera, work->gameWork.objWork.position.x, -work->gameWork.objWork.position.y, work->gameWork.objWork.position.z + 0x32000);
    BossArena__SetAmplitudeXZTarget(camera, 0xC8000);
    BossArena__SetAmplitudeYTarget(camera, 0);

    if (gPlayer->objWork.position.x < BOSS6_DIE_CAMERA_X)
        BossArena__SetAngleTarget(camera, 0x1555);
    else
        BossArena__SetAngleTarget(camera, 0xEAAB);

    BossArena__SetTracker1Speed(camera, 0xCC, 0xCC);
    BossArena__SetTracker0Speed(camera, 0xCC, 0xCC);

    work->bossState = Boss6__BossState_StartDieFade;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	add r1, r5, #0x374
	ldrh r0, [r1, #8]
	add r0, r0, #1
	strh r0, [r1, #8]
	ldrh r0, [r1, #8]
	cmp r0, #0x5a
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, #2
	bl BossArena__GetCamera
	ldr r2, [r5, #0x48]
	ldr r3, [r5, #0x4c]
	ldr r1, [r5, #0x44]
	mov r4, r0
	rsb r2, r2, #0
	add r3, r3, #0x32000
	bl BossArena__SetTracker1TargetPos
	mov r0, r4
	mov r1, #0xc8000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r4
	mov r1, #0
	bl BossArena__SetAmplitudeYTarget
	ldr r1, =gPlayer
	ldr r0, =0x000A4FD8
	ldr r1, [r1, #0]
	ldr r1, [r1, #0x44]
	cmp r1, r0
	bge _02159F60
	ldr r1, =0x00001555
	mov r0, r4
	bl BossArena__SetAngleTarget
	b _02159F6C
_02159F60:
	ldr r1, =0x0000EAAB
	mov r0, r4
	bl BossArena__SetAngleTarget
_02159F6C:
	mov r1, #0xcc
	mov r0, r4
	mov r2, r1
	bl BossArena__SetTracker1Speed
	mov r1, #0xcc
	mov r0, r4
	mov r2, r1
	bl BossArena__SetTracker0Speed
	ldr r0, =Boss6__BossState_StartDieFade
	str r0, [r5, #0x3bc]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Sets up the 3D screen to fade out to black.
NONMATCH_FUNC void Boss6__BossState_StartDieFade(Boss6 *work)
{
#ifdef NON_MATCHING
    SwapBuffer3D *camera3D = GetSwapBuffer3DWork();

    MI_CpuClear16(&camera3D->gfxControl[GRAPHICS_ENGINE_A].blendManager, sizeof(camera3D->gfxControl[GRAPHICS_ENGINE_A].blendManager));
    camera3D->gfxControl[GRAPHICS_ENGINE_A].blendManager.blendControl.effect     = BLENDTYPE_FADEOUT;
    camera3D->gfxControl[GRAPHICS_ENGINE_A].blendManager.blendControl.plane1_BG0 = TRUE;
    camera3D->gfxControl[GRAPHICS_ENGINE_A].blendManager.blendControl.value |= GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ;

    work->action.die.timer = 0;
    work->bossState        = Boss6__BossState_DieBlasts;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl GetSwapBuffer3DWork
	mov r4, r0
	add r1, r4, #0x20
	mov r0, #0
	mov r2, #6
	bl MIi_CpuClear16
	ldrh r1, [r4, #0x20]
	add r0, r5, #0x300
	mov r2, #0
	bic r1, r1, #0xc0
	orr r1, r1, #0xc0
	strh r1, [r4, #0x20]
	ldrh r3, [r4, #0x20]
	ldr r1, =Boss6__BossState_DieBlasts
	bic r3, r3, #1
	orr r3, r3, #1
	strh r3, [r4, #0x20]
	ldrh r3, [r4, #0x20]
	orr r3, r3, #0x1e
	strh r3, [r4, #0x20]
	strh r2, [r0, #0x7c]
	str r1, [r5, #0x3bc]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Dims the lights while the blasts go off.
NONMATCH_FUNC void Boss6__BossState_DieBlasts(Boss6 *work)
{
#ifdef NON_MATCHING
    Boss6Stage *stage      = work->stage;
    SwapBuffer3D *camera3D = GetSwapBuffer3DWork();

    if (stage->light.brightness != RENDERCORE_BRIGHTNESS_BLACK && ++work->action.die.lightTimer > 1)
    {
        work->action.die.lightTimer = 0;
        stage->light.brightness--;
    }

    if (camera3D->gfxControl[GRAPHICS_ENGINE_A].blendManager.coefficient.value < RENDERCORE_BRIGHTNESS_WHITE && ++work->action.die.brightTimer > 2)
    {
        work->action.die.brightTimer = 0;
        camera3D->gfxControl[GRAPHICS_ENGINE_A].blendManager.coefficient.value++;
    }

    for (s32 i = 0; i < 3; i++)
    {
        if (work->action.die.timer == BossArena__explosionFXSpawnTime[i])
        {
            BossFX__CreateCondorExplode0(BOSSFX3D_FLAG_NONE, work->gameWork.objWork.position.x, -work->gameWork.objWork.position.y, work->gameWork.objWork.position.z);
            PlaySfxEx(NULL, -1, -1, -1, 0, BOSS6_SFX_BLAST);
            CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_ENGINEB_ONLY | DRAW_FADE_TASK_FLAG_FADE_TO_BLACK | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS, FLOAT_TO_FX32(2.0));
            ShakeScreenCycle(0x3000, 0x3000, 0x600);
        }
    }

    if (work->action.die.timer++ > BOSS6_DIE_BLAST_FRAMES)
        work->bossState = Boss6__BossState_StartExplode;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #8
	mov r10, r0
	ldr r4, [r10, #0x370]
	add r8, r10, #0x374
	bl GetSwapBuffer3DWork
	add r1, r4, #0xd00
	ldrsh r3, [r1, #0x84]
	mvn r2, #0xf
	cmp r3, r2
	beq _0215A06C
	ldrh r2, [r8, #2]
	add r2, r2, #1
	strh r2, [r8, #2]
	ldrh r2, [r8, #2]
	cmp r2, #1
	bls _0215A06C
	mov r2, #0
	strh r2, [r8, #2]
	ldrsh r2, [r1, #0x84]
	sub r2, r2, #1
	strh r2, [r1, #0x84]
_0215A06C:
	ldrh r1, [r0, #0x24]
	cmp r1, #0x10
	bhs _0215A0A4
	ldrh r1, [r8, #0]
	add r1, r1, #1
	strh r1, [r8]
	ldrh r1, [r8, #0]
	cmp r1, #2
	bls _0215A0A4
	mov r1, #0
	strh r1, [r8]
	ldrh r1, [r0, #0x24]
	add r1, r1, #1
	strh r1, [r0, #0x24]
_0215A0A4:
	mov r9, #0
	ldr r7, =BossArena__explosionFXSpawnTime
	mov r6, r9
	mov r11, r9
	mov r5, #0xcd
	mvn r4, #0
_0215A0BC:
	ldrh r1, [r8, #8]
	ldr r0, [r7, r9, lsl #2]
	cmp r1, r0
	bne _0215A11C
	ldr r0, [r10, #0x48]
	ldr r1, [r10, #0x44]
	rsb r2, r0, #0
	ldr r3, [r10, #0x4c]
	mov r0, r6
	bl BossFX__CreateCondorExplode0
	str r11, [sp]
	mov r0, r11
	mov r1, r4
	mov r2, r4
	mov r3, r4
	str r5, [sp, #4]
	bl PlaySfxEx
	add r0, r4, #0x204
	mov r1, #0x2000
	bl CreateDrawFadeTask
	mov r0, #0x3000
	mov r1, r0
	mov r2, #0x600
	bl ShakeScreenCycle
_0215A11C:
	add r9, r9, #1
	cmp r9, #3
	blt _0215A0BC
	ldrh r1, [r8, #8]
	add r0, r1, #1
	strh r0, [r8, #8]
	cmp r1, #0xd2
	ldrhi r0, =Boss6__BossState_StartExplode
	strhi r0, [r10, #0x3bc]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// The last explosion.
NONMATCH_FUNC void Boss6__BossState_StartExplode(Boss6 *work)
{
#ifdef NON_MATCHING
    BossFX3D *effect = BossFX__CreateCondorExplode1(BOSSFX3D_FLAG_NONE, work->gameWork.objWork.position.x, -work->gameWork.objWork.position.y, work->gameWork.objWork.position.z);
    effect->objWork.scale.x              = FLOAT_TO_FX32(2.0);
    effect->objWork.scale.y              = FLOAT_TO_FX32(2.0);
    effect->objWork.scale.z              = FLOAT_TO_FX32(2.0);
    effect->aniModel.ani.speedMultiplier = 0x555;

    ShakeScreenCycle(0xA000, 0x3000, 0xE3);
    PlaySfxEx(NULL, -1, -1, -1, 0, BOSS6_SFX_EXPLOSION);

    work->action.die.timer = 0;
    work->bossState        = Boss6__BossState_DieFadeOut;
    work->bossState(work);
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
	bl BossFX__CreateCondorExplode1
	mov r2, #0x2000
	str r2, [r0, #0x38]
	str r2, [r0, #0x3c]
	str r2, [r0, #0x40]
	ldr r1, =0x00000555
	mov r2, #0xe3
	str r1, [r0, #0x280]
	mov r0, #0xa000
	mov r1, #0x3000
	bl ShakeScreenCycle
	mov r3, #0x8d
	sub r1, r3, #0x8e
	mov r0, #0
	stmia sp, {r0, r3}
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r1, =Boss6__BossState_DieFadeOut
	add r0, r4, #0x300
	mov r2, #0
	strh r2, [r0, #0x7c]
	mov r0, r4
	str r1, [r4, #0x3bc]
	blx r1
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Brings the lights back and fades both screens to white.
NONMATCH_FUNC void Boss6__BossState_DieFadeOut(Boss6 *work)
{
#ifdef NON_MATCHING
    Boss6Stage *stage      = work->stage;
    SwapBuffer3D *camera3D = GetSwapBuffer3DWork();
    BOOL doneLights        = FALSE;
    BOOL doneFading        = FALSE;

    if (stage->light.brightness != RENDERCORE_BRIGHTNESS_DEFAULT)
        stage->light.brightness++;
    else
        doneLights = TRUE;

    if (camera3D->gfxControl[GRAPHICS_ENGINE_A].brightness < RENDERCORE_BRIGHTNESS_WHITE)
    {
        if (work->action.die.timer > 0xB4 && ++work->action.die.whiteTimer > 3)
        {
            camera3D->gfxControl[GRAPHICS_ENGINE_A].brightness++;
            camera3D->gfxControl[GRAPHICS_ENGINE_B].brightness++;
            work->action.die.whiteTimer = 0;
        }
    }
    else
    {
        doneFading = TRUE;
    }

    work->action.die.timer++;

    if (doneLights && doneFading)
        work->bossState = Boss6__BossState_DieDone;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r0
	ldr r6, [r5, #0x370]
	add r4, r5, #0x374
	bl GetSwapBuffer3DWork
	add r3, r6, #0xd00
	ldrsh ip, [r3, #0x84]
	mov r1, #0
	mov r2, r1
	cmp ip, #0
	addne ip, ip, #1
	strneh ip, [r3, #0x84]
	ldrsh r3, [r0, #0x58]
	moveq r1, #1
	cmp r3, #0x10
	bge _0215A26C
	ldrh r3, [r4, #8]
	cmp r3, #0xb4
	bls _0215A270
	ldrh r3, [r4, #6]
	add r3, r3, #1
	strh r3, [r4, #6]
	ldrh r3, [r4, #6]
	cmp r3, #3
	bls _0215A270
	ldrsh ip, [r0, #0x58]
	mov r3, #0
	add ip, ip, #1
	strh ip, [r0, #0x58]
	ldrsh ip, [r0, #0xb4]
	add ip, ip, #1
	strh ip, [r0, #0xb4]
	strh r3, [r4, #6]
	b _0215A270
_0215A26C:
	mov r2, #1
_0215A270:
	ldrh r0, [r4, #8]
	cmp r1, #0
	cmpne r2, #0
	add r0, r0, #1
	strh r0, [r4, #8]
	ldrne r0, =Boss6__BossState_DieDone
	strne r0, [r5, #0x3bc]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Lets the game move on to the results.
NONMATCH_FUNC void Boss6__BossState_DieDone(Boss6 *work)
{
#ifdef NON_MATCHING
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
