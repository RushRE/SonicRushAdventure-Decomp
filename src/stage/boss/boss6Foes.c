#include <stage/boss/boss6.h>
#include <stage/boss/bossPlayerHelpers.h>
#include <stage/player/player.h>
#include <game/stage/gameSystem.h>
#include <game/stage/mapSys.h>
#include <game/audio/audioSystem.h>
#include <game/math/mtMath.h>
#include <game/math/vecMath.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSS6_FOE_SPAWN_Z             (-0x320000)
#define BOSS6_FOE_END_Z               0x30000
#define BOSS6_ENEMY_IMPACT_Z          0x10000
#define BOSS6_ENEMY_END_Z             0x40000
#define BOSS6_ENEMY_SCALE_STEP        0x51
#define BOSS6_ENEMY_TARGET_Z          (-0x258000)
#define BOSS6_ENEMY_HEIGHT            0x28000 // above the ground
#define BOSS6_ENEMY_ATTACK_SCALE      0x5000
#define BOSS6_ENEMY_WOBBLE_SPEED      0x200
#define BOSS6_ENEMY_FLYIN_FACTOR      0x800 // half of what is left, each frame
#define BOSS6_ENEMY_FLYIN_DONE        4
#define BOSS6_ENEMY_RUSH_SPEED        0x3000
#define BOSS6_ENEMY_WAVE_ANGLE_LEFT   0xD555
#define BOSS6_ENEMY_WAVE_ANGLE_RIGHT  0x5555
#define BOSS6_ENEMY_WAVE_ANGLE_SPEED  0xB6
#define BOSS6_ENEMY_WAVE_RADIUS       0x14CC
#define BOSS6_ENEMY_HOMING_END_Z      0x1E000
#define BOSS6_ENEMY_HOP_STEP          0xCC
#define BOSS6_ENEMY_HOP_WAIT          0x3C
#define BOSS6_ENEMY_HOP_COLUMN        0x2A54A // a quarter of the arena
#define BOSS6_ENEMY_HOP_DEPTH         0x96000

#define BOSS6_MISSILE_DELAY           0x3C
#define BOSS6_MISSILE_SPIN_FACTOR     0x199
#define BOSS6_MISSILE_UP_LIMIT        0xF33 // past this the direction is too upright to take the up axis from
#define BOSS6_MISSILE_TIP_DISTANCE    (-0x14000)
#define BOSS6_MISSILE_LOCK_ANGLE      0x2AAA
#define BOSS6_MISSILE_TURN_FACTOR     0x1800 // the model turns half again as fast as the flight
#define BOSS6_MISSILE_COLLIDERS       3

#define BOSS6_SFX_ENEMY_IMPACT        0x95
#define BOSS6_SFX_MISSILE_BURST       0x99

// --------------------
// VARIABLES
// --------------------

extern Task *Boss6Stage__Singleton;
#ifdef NON_MATCHING
const fx32 Boss6__missileColliderOffsets[BOSS6_MISSILE_COLLIDERS] = { FLOAT_TO_FX32(-8.0), FLOAT_TO_FX32(-20.0), FLOAT_TO_FX32(-32.0) };
#else
extern const fx32 Boss6__missileColliderOffsets[BOSS6_MISSILE_COLLIDERS];
#endif

// --------------------
// FUNCTION DECLS
// --------------------

StageTask *Boss6__SpawnEnemyA(Boss6Stage *stage, u8 type, fx32 x);
void Boss6EnemyA__State_Active(Boss6EnemyA *work);
void Boss6EnemyA__Action_Init(Boss6EnemyA *work);
void Boss6EnemyA__State_InitImpact(Boss6EnemyA *work);
void Boss6EnemyA__State_Carried(Boss6EnemyA *work);
void Boss6__SpawnEnemyB(Boss6Stage *stage, u8 type, fx32 offsetX);
void Boss6EnemyB__State_Active(Boss6EnemyB *work);
void Boss6EnemyB__Destructor(Task *task);
void Boss6EnemyB__Draw(void);
void Boss6EnemyB__Action_Enter(Boss6EnemyB *work);
void Boss6EnemyB__Action_Attack(Boss6EnemyB *work);
void Boss6EnemyB__State_FlyIn(Boss6EnemyB *work);
void Boss6EnemyB__State_ChooseAttack(Boss6EnemyB *work);
void Boss6EnemyB__State_InitRush(Boss6EnemyB *work);
void Boss6EnemyB__State_Rush(Boss6EnemyB *work);
void Boss6EnemyB__ProcessWave(Boss6EnemyB *work, void *wave);
void Boss6EnemyB__State_InitWaveLeft(Boss6EnemyB *work);
void Boss6EnemyB__State_WaveLeft(Boss6EnemyB *work);
void Boss6EnemyB__State_InitWaveRight(Boss6EnemyB *work);
void Boss6EnemyB__State_WaveRight(Boss6EnemyB *work);
void Boss6EnemyB__State_InitHoming(Boss6EnemyB *work);
void Boss6EnemyB__State_Homing(Boss6EnemyB *work);
void Boss6EnemyB__PickHopTarget(Boss6EnemyB *work, Boss6EnemyHop *hop);
void Boss6EnemyB__State_InitHop(Boss6EnemyB *work);
void Boss6EnemyB__State_Hop(Boss6EnemyB *work);
void Boss6__SpawnMissile(Boss6Stage *stage, fx32 x, fx32 y, fx32 z, VecFx32 *direction, fx32 speed, u16 turnSpeed);
void Boss6Missile__Move(Boss6Missile *work);
void Boss6Missile__UpdateRotation(Boss6Missile *work);
void Boss6Missile__State_Active(Boss6Missile *work);
void Boss6Missile__Collide(void);
void Boss6Missile__OnHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss6Missile__Action_Fly(Boss6Missile *work);
void Boss6Missile__Action_Burst(Boss6Missile *work);
void Boss6Missile__State_Fly(Boss6Missile *work);
void Boss6Missile__State_Burst(Boss6Missile *work);
void Boss6Missile__State_Done(Boss6Missile *work);
void Boss6__SpawnRing(Boss6Stage *stage, fx32 x, fx32 height);
void Boss6Ring__State_Active(Boss6Ring *work);
void Boss6Ring__Draw(void);
void Boss6Ring__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);

// --------------------
// FUNCTIONS
// --------------------

// Drops one of the big enemies on the ground, far back in the arena.
NONMATCH_FUNC StageTask *Boss6__SpawnEnemyA(Boss6Stage *stage, u8 type, fx32 x)
{
#ifdef NON_MATCHING
    Boss6EnemyA *enemy = SpawnStageObjectParam(MAPOBJECT_298, x, -stage->groundHeight, Boss6EnemyA, type);

    enemy->gameWork.objWork.position.z = BOSS6_FOE_SPAWN_Z;
    enemy->stage                       = stage;

    return &enemy->gameWork.objWork;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x14
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	and r1, r1, #0xff
	str r3, [sp, #0xc]
	mov r4, r0
	str r1, [sp, #0x10]
	ldr ip, [r4, #0x38c]
	mov r1, r2
	ldr r0, =0x0000012A
	rsb r2, ip, #0
	bl GameObject__SpawnObject
	mov r1, #0x320000
	rsb r1, r1, #0
	str r1, [r0, #0x4c]
	str r4, [r0, #0x370]
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Each frame: runs the enemy's current step.
NONMATCH_FUNC void Boss6EnemyA__State_Active(Boss6EnemyA *work)
{
#ifdef NON_MATCHING
    work->state(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x374]
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Starts the enemy landing.
NONMATCH_FUNC void Boss6EnemyA__Action_Init(Boss6EnemyA *work)
{
#ifdef NON_MATCHING
    work->actionState = 0;
    work->state       = Boss6EnemyA__State_InitImpact;
#else
    // clang-format off
	mov r2, #0
	ldr r1, =Boss6EnemyA__State_InitImpact
	str r2, [r0, #0x37c]
	str r1, [r0, #0x374]
	bx lr
// clang-format on
#endif
}

// Kicks up dust where it lands.
NONMATCH_FUNC void Boss6EnemyA__State_InitImpact(Boss6EnemyA *work)
{
#ifdef NON_MATCHING
    BossFX3D *effect = BossFX__CreateCondorImpact(BOSSFX3D_FLAG_NONE, work->gameWork.objWork.position.x, -work->gameWork.objWork.position.y,
                                                  work->gameWork.objWork.position.z + BOSS6_ENEMY_IMPACT_Z);
    effect->objWork.velocity.z = work->stage->chunkList.velocity.z;

    PlaySfxEx(NULL, -1, -1, -1, 0, BOSS6_SFX_ENEMY_IMPACT);

    work->state = Boss6EnemyA__State_Carried;
    work->state(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r2, [r4, #0x48]
	ldr r0, [r4, #0x4c]
	ldr r1, [r4, #0x44]
	add r3, r0, #0x10000
	rsb r2, r2, #0
	mov r0, #0
	bl BossFX__CreateCondorImpact
	ldr r2, [r4, #0x370]
	mov ip, #0x95
	ldr r3, [r2, #0x3a4]
	sub r1, ip, #0x96
	str r3, [r0, #0xa0]
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, ip}
	bl PlaySfxEx
	ldr r1, =Boss6EnemyA__State_Carried
	mov r0, r4
	str r1, [r4, #0x374]
	blx r1
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Is carried forward with the ground until it is past the player.
NONMATCH_FUNC void Boss6EnemyA__State_Carried(Boss6EnemyA *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.z = work->stage->chunkList.velocity.z;

    if (work->gameWork.objWork.position.z > BOSS6_FOE_END_Z)
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
#else
    // clang-format off
	ldr r1, [r0, #0x370]
	ldr r1, [r1, #0x3a4]
	str r1, [r0, #0xa0]
	ldr r1, [r0, #0x4c]
	cmp r1, #0x30000
	ldrgt r1, [r0, #0x18]
	orrgt r1, r1, #8
	strgt r1, [r0, #0x18]
	bx lr
// clang-format on
#endif
}

// Releases one of the small enemies from the boss's cannon, to make for its place across the arena.
NONMATCH_FUNC void Boss6__SpawnEnemyB(Boss6Stage *stage, u8 type, fx32 offsetX)
{
#ifdef NON_MATCHING
    Boss6EnemyB *enemy = SpawnStageObjectParam(MAPOBJECT_299, 0, 0, Boss6EnemyB, type);

    enemy->stage = stage;

    enemy->gameWork.objWork.position   = *(VecFx32 *)stage->boss->mtxBodyMuzzle.m[3];
    enemy->gameWork.objWork.position.y = -enemy->gameWork.objWork.position.y;

    enemy->target.x = offsetX;

    Boss6Stage *stageWork = TaskGetWork(Boss6Stage__Singleton, Boss6Stage);
    enemy->target.y       = -stageWork->groundHeight - BOSS6_ENEMY_HEIGHT;
    enemy->target.z       = BOSS6_ENEMY_TARGET_Z;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x14
	mov r5, r2
	mov r2, #0
	str r2, [sp]
	str r2, [sp, #4]
	mov r6, r0
	str r2, [sp, #8]
	and r4, r1, #0xff
	str r2, [sp, #0xc]
	ldr r0, =0x0000012B
	mov r1, r2
	mov r3, r2
	str r4, [sp, #0x10]
	bl GameObject__SpawnObject
	mov r4, r0
	str r6, [r4, #0x370]
	ldr r0, [r6, #0x370]
	add r3, r4, #0x44
	add r0, r0, #0x88
	add r0, r0, #0x400
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r4, #0x48]
	ldr r0, =Boss6Stage__Singleton
	rsb r1, r1, #0
	str r1, [r4, #0x48]
	str r5, [r4, #0x3ec]
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r0, [r0, #0x38c]
	mov r1, #0x258000
	rsb r0, r0, #0
	sub r0, r0, #0x28000
	str r0, [r4, #0x3f0]
	rsb r1, r1, #0
	mov r0, r4
	str r1, [r4, #0x3f4]
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Each frame: runs the current step until it is past the player, and lets the sway settle.
NONMATCH_FUNC void Boss6EnemyB__State_Active(Boss6EnemyB *work)
{
#ifdef NON_MATCHING
    if (work->gameWork.objWork.position.z > BOSS6_ENEMY_END_Z)
    {
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
        return;
    }

    work->state(work);

    // only ever settles from above: the original's branch to grow it sits behind the same test and never runs
    if (work->wobble.scale > FLOAT_TO_FX32(1.0))
    {
        if (work->wobble.scale - FLOAT_TO_FX32(1.0) > BOSS6_ENEMY_SCALE_STEP)
            work->wobble.scale -= BOSS6_ENEMY_SCALE_STEP;
        else
            work->wobble.scale = FLOAT_TO_FX32(1.0);
    }

    Boss6Wobble__Process(&work->wobble);
    work->gameWork.objWork.flow = work->wobble.velocity;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x4c]
	cmp r1, #0x40000
	ble _0215BAAC
	ldr r0, [r4, #0x18]
	orr r0, r0, #8
	str r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
_0215BAAC:
	ldr r1, [r4, #0x390]
	blx r1
	ldr r1, [r4, #0x3e0]
	cmp r1, #0x1000
	ble _0215BAFC
	bge _0215BAE0
	rsb r0, r1, #0x1000
	cmp r0, #0x51
	addgt r0, r1, #0x51
	strgt r0, [r4, #0x3e0]
	movle r0, #0x1000
	strle r0, [r4, #0x3e0]
	b _0215BAFC
_0215BAE0:
	ble _0215BAFC
	sub r0, r1, #0x1000
	cmp r0, #0x51
	subgt r0, r1, #0x51
	strgt r0, [r4, #0x3e0]
	movle r0, #0x1000
	strle r0, [r4, #0x3e0]
_0215BAFC:
	add r0, r4, #0x39c
	bl Boss6Wobble__Process
	add r0, r4, #0x3b4
	add r3, r4, #0xb0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Releases the enemy's models.
NONMATCH_FUNC void Boss6EnemyB__Destructor(Task *task)
{
#ifdef NON_MATCHING
    Boss6EnemyB *work = TaskGetWork(task, Boss6EnemyB);

    BossHelpers__ReleaseAnimation(&work->aniEnemy);
    AnimatorMDL__Release(&work->aniEnemy.ani);
    BossHelpers__ReleaseAnimation(&work->aniShadow[0]);
    AnimatorMDL__Release(&work->aniShadow[0].ani);
    BossHelpers__ReleaseAnimation(&work->aniShadow[1]);
    AnimatorMDL__Release(&work->aniShadow[0].ani); // the original releases the first again: the second is never released

    GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	add r0, r4, #0x3f8
	bl BossHelpers__ReleaseAnimation
	add r0, r4, #0x3f8
	bl AnimatorMDL__Release
	add r0, r4, #0x174
	add r0, r0, #0x400
	bl BossHelpers__ReleaseAnimation
	add r0, r4, #0x174
	add r0, r0, #0x400
	bl AnimatorMDL__Release
	add r0, r4, #0x6f0
	bl BossHelpers__ReleaseAnimation
	add r0, r4, #0x174
	add r0, r0, #0x400
	bl AnimatorMDL__Release
	mov r0, r5
	bl GameObject__Destructor
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Draws the enemy and its shadow.
NONMATCH_FUNC void Boss6EnemyB__Draw(void)
{
#ifdef NON_MATCHING
    Boss6EnemyB *work = TaskGetWorkCurrent(Boss6EnemyB);

    StageTask__Draw3D(&work->gameWork.objWork, &work->aniEnemy.ani.work);
    Boss6Stage__DrawShadow(&work->gameWork.objWork, &work->aniShadow[0].ani, &work->aniShadow[1].ani, 0xF000);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	add r1, r4, #0x3f8
	bl StageTask__Draw3D
	add r1, r4, #0x174
	mov r0, r4
	add r1, r1, #0x400
	add r2, r4, #0x6f0
	mov r3, #0xf000
	bl Boss6Stage__DrawShadow
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts flying in.
NONMATCH_FUNC void Boss6EnemyB__Action_Enter(Boss6EnemyB *work)
{
#ifdef NON_MATCHING
    work->actionState = 0;
    work->state       = Boss6EnemyB__State_FlyIn;
#else
    // clang-format off
	mov r2, #0
	ldr r1, =Boss6EnemyB__State_FlyIn
	str r2, [r0, #0x398]
	str r1, [r0, #0x390]
	bx lr
// clang-format on
#endif
}

// Starts its attack.
NONMATCH_FUNC void Boss6EnemyB__Action_Attack(Boss6EnemyB *work)
{
#ifdef NON_MATCHING
    work->actionState = 1;
    work->state       = Boss6EnemyB__State_ChooseAttack;
    work->state(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov r2, #1
	ldr r1, =Boss6EnemyB__State_ChooseAttack
	str r2, [r0, #0x398]
	str r1, [r0, #0x390]
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Flies to its place, then puffs up.
NONMATCH_FUNC void Boss6EnemyB__State_FlyIn(Boss6EnemyB *work)
{
#ifdef NON_MATCHING
    BOOL arrived = TRUE;

    fx32 *velocity = &work->gameWork.objWork.velocity.x;
    for (s32 i = 0; i < 3; i++)
    {
        velocity[i] = FX_Mul(((fx32 *)&work->target)[i] - ((fx32 *)&work->gameWork.objWork.position)[i], BOSS6_ENEMY_FLYIN_FACTOR);
        if (MATH_ABS(velocity[i]) > BOSS6_ENEMY_FLYIN_DONE)
            arrived = FALSE;
    }

    if (!arrived)
        return;

    work->wobble.speed[1]        = BOSS6_ENEMY_WOBBLE_SPEED;
    work->wobble.angleSpeed[1]   = BOSS6_ENEMY_WOBBLE_SPEED;
    work->wobble.acceleration[1] = BOSS6_ENEMY_WOBBLE_SPEED;
    work->wobble.scale           = BOSS6_ENEMY_ATTACK_SCALE;

    Boss6EnemyB__Action_Attack(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	mov r4, #0
	add r2, r0, #0x98
	add r3, r0, #0x44
	add ip, r0, #0x3ec
	mov lr, #1
	mov r7, r4
	mov r6, r4
	mov r5, #0x800
_0215BBFC:
	ldr r8, [ip, r4, lsl #2]
	ldr r1, [r3, r4, lsl #2]
	sub r1, r8, r1
	mov r8, r1, asr #0x1f
	mov r8, r8, lsl #0xb
	adds r9, r5, r1, lsl #11
	orr r8, r8, r1, lsr #21
	adc r8, r8, r6
	mov r9, r9, lsr #0xc
	orrs r9, r9, r8, lsl #20
	str r9, [r2, r4, lsl #2]
	rsbmi r9, r9, #0
	cmp r9, #4
	add r4, r4, #1
	movgt lr, r7
	cmp r4, #3
	blt _0215BBFC
	cmp lr, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	add r1, r0, #0x300
	mov r2, #0x200
	strh r2, [r1, #0xce]
	strh r2, [r1, #0xd4]
	strh r2, [r1, #0xda]
	mov r1, #0x5000
	str r1, [r0, #0x3e0]
	bl Boss6EnemyB__Action_Attack
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Takes up the way of attacking it was released with.
NONMATCH_FUNC void Boss6EnemyB__State_ChooseAttack(Boss6EnemyB *work)
{
#ifdef NON_MATCHING
    switch (work->type)
    {
        case 0:
            work->state = Boss6EnemyB__State_InitRush;
            break;

        case 1:
            work->state = Boss6EnemyB__State_InitWaveLeft;
            break;

        case 2:
            work->state = Boss6EnemyB__State_InitWaveRight;
            break;

        case 3:
            work->state = Boss6EnemyB__State_InitHoming;
            break;

        case 4:
            work->state = Boss6EnemyB__State_InitHop;
            break;
    }
#else
    // clang-format off
	ldr r1, [r0, #0x394]
	cmp r1, #4
	addls pc, pc, r1, lsl #2
	bx lr
_0215BC7C:
	b _0215BC90
	b _0215BC9C
	b _0215BCA8
	b _0215BCB4
	b _0215BCC0
_0215BC90:
	ldr r1, =Boss6EnemyB__State_InitRush
	str r1, [r0, #0x390]
	bx lr
_0215BC9C:
	ldr r1, =Boss6EnemyB__State_InitWaveLeft
	str r1, [r0, #0x390]
	bx lr
_0215BCA8:
	ldr r1, =Boss6EnemyB__State_InitWaveRight
	str r1, [r0, #0x390]
	bx lr
_0215BCB4:
	ldr r1, =Boss6EnemyB__State_InitHoming
	str r1, [r0, #0x390]
	bx lr
_0215BCC0:
	ldr r1, =Boss6EnemyB__State_InitHop
	str r1, [r0, #0x390]
	bx lr
// clang-format on
#endif
}

// Comes straight at the player.
NONMATCH_FUNC void Boss6EnemyB__State_InitRush(Boss6EnemyB *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.z = BOSS6_ENEMY_RUSH_SPEED;
    work->state                       = Boss6EnemyB__State_Rush;
#else
    // clang-format off
	mov r2, #0x3000
	ldr r1, =Boss6EnemyB__State_Rush
	str r2, [r0, #0xa0]
	str r1, [r0, #0x390]
	bx lr
// clang-format on
#endif
}

// Keeps its speed.
NONMATCH_FUNC void Boss6EnemyB__State_Rush(Boss6EnemyB *work)
{
#ifdef NON_MATCHING

#else
    // clang-format off
	bx lr
// clang-format on
#endif
}

// Comes forward swinging from side to side.
NONMATCH_FUNC void Boss6EnemyB__ProcessWave(Boss6EnemyB *work, void *wave)
{
#ifdef NON_MATCHING
    typeof(work->action.wave) *data = wave;

    data->angle += data->angleSpeed;
    work->gameWork.objWork.velocity.x = FX_Mul(SinFX(data->angle), data->radius);
    work->gameWork.objWork.velocity.z = data->speedZ;
#else
    // clang-format off
	ldrh ip, [r1, #4]
	ldrh r2, [r1, #6]
	ldr r3, =FX_SinCosTable_
	add r2, ip, r2
	strh r2, [r1, #4]
	ldrh ip, [r1, #4]
	ldr r2, [r1, #8]
	mov ip, ip, asr #4
	mov ip, ip, lsl #2
	ldrsh r3, [r3, ip]
	smull ip, r2, r3, r2
	adds r3, ip, #0x800
	adc r2, r2, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r2, lsl #20
	str r3, [r0, #0x98]
	ldr r1, [r1, #0xc]
	str r1, [r0, #0xa0]
	bx lr
// clang-format on
#endif
}

// Starts a wave from where it is, swinging one way.
NONMATCH_FUNC void Boss6EnemyB__State_InitWaveLeft(Boss6EnemyB *work)
{
#ifdef NON_MATCHING
    MI_CpuClear16(&work->action.wave, sizeof(work->action.wave));
    work->action.wave.startX     = work->gameWork.objWork.position.x;
    work->action.wave.angle      = BOSS6_ENEMY_WAVE_ANGLE_LEFT;
    work->action.wave.angleSpeed = BOSS6_ENEMY_WAVE_ANGLE_SPEED;
    work->action.wave.radius     = BOSS6_ENEMY_WAVE_RADIUS;
    work->action.wave.speedZ     = BOSS6_ENEMY_RUSH_SPEED;

    work->state = Boss6EnemyB__State_WaveLeft;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	add r4, r5, #0x374
	mov r1, r4
	mov r0, #0
	mov r2, #0x10
	bl MIi_CpuClear16
	ldr r1, [r5, #0x44]
	ldr r0, =0x0000D555
	str r1, [r5, #0x374]
	strh r0, [r4, #4]
	mov r1, #0xb6
	ldr r0, =0x000014CC
	strh r1, [r4, #6]
	str r0, [r4, #8]
	mov r1, #0x3000
	ldr r0, =Boss6EnemyB__State_WaveLeft
	str r1, [r4, #0xc]
	str r0, [r5, #0x390]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Swings towards the player.
NONMATCH_FUNC void Boss6EnemyB__State_WaveLeft(Boss6EnemyB *work)
{
#ifdef NON_MATCHING
    Boss6EnemyB__ProcessWave(work, &work->action.wave);
#else
    // clang-format off
	ldr ip, =Boss6EnemyB__ProcessWave
	add r1, r0, #0x374
	bx ip
// clang-format on
#endif
}

// Starts a wave from where it is, swinging the other way.
NONMATCH_FUNC void Boss6EnemyB__State_InitWaveRight(Boss6EnemyB *work)
{
#ifdef NON_MATCHING
    MI_CpuClear16(&work->action.wave, sizeof(work->action.wave));
    work->action.wave.startX     = work->gameWork.objWork.position.x;
    work->action.wave.angle      = BOSS6_ENEMY_WAVE_ANGLE_RIGHT;
    work->action.wave.angleSpeed = BOSS6_ENEMY_WAVE_ANGLE_SPEED;
    work->action.wave.radius     = BOSS6_ENEMY_WAVE_RADIUS;
    work->action.wave.speedZ     = BOSS6_ENEMY_RUSH_SPEED;

    work->state = Boss6EnemyB__State_WaveRight;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	add r4, r5, #0x374
	mov r1, r4
	mov r0, #0
	mov r2, #0x10
	bl MIi_CpuClear16
	ldr r1, [r5, #0x44]
	ldr r0, =0x00005555
	str r1, [r5, #0x374]
	strh r0, [r4, #4]
	mov r1, #0xb6
	ldr r0, =0x000014CC
	strh r1, [r4, #6]
	str r0, [r4, #8]
	mov r1, #0x3000
	ldr r0, =Boss6EnemyB__State_WaveRight
	str r1, [r4, #0xc]
	str r0, [r5, #0x390]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Swings towards the player.
NONMATCH_FUNC void Boss6EnemyB__State_WaveRight(Boss6EnemyB *work)
{
#ifdef NON_MATCHING
    Boss6EnemyB__ProcessWave(work, &work->action.wave);
#else
    // clang-format off
	ldr ip, =Boss6EnemyB__ProcessWave
	add r1, r0, #0x374
	bx ip
// clang-format on
#endif
}

// Sets how quickly it steers.
NONMATCH_FUNC void Boss6EnemyB__State_InitHoming(Boss6EnemyB *work)
{
#ifdef NON_MATCHING
    MI_CpuClear16(&work->action.homing, sizeof(work->action.homing));
    work->action.homing.accel          = 0xCC;
    work->action.homing.stopSpeed      = 0x199;
    work->action.homing.maxSpeed       = 0x2800;
    work->action.homing.arriveDistance = 0xA000;
    work->action.homing.speedZ         = BOSS6_ENEMY_RUSH_SPEED;

    work->state = Boss6EnemyB__State_Homing;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x374
	mov r0, #0
	mov r2, #0x14
	bl MIi_CpuClear16
	mov r0, #0xcc
	str r0, [r4, #0x374]
	add r0, r0, #0xcd
	str r0, [r4, #0x378]
	mov r0, #0x2800
	str r0, [r4, #0x37c]
	mov r0, #0xa000
	str r0, [r4, #0x380]
	mov r1, #0x3000
	ldr r0, =Boss6EnemyB__State_Homing
	str r1, [r4, #0x384]
	str r0, [r4, #0x390]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Comes forward steering at the player until it is close.
NONMATCH_FUNC void Boss6EnemyB__State_Homing(Boss6EnemyB *work)
{
#ifdef NON_MATCHING
    if (work->gameWork.objWork.position.z < BOSS6_ENEMY_HOMING_END_Z)
    {
        work->gameWork.objWork.velocity.x =
            BossHelpers__Math__Func_20392BC(work->gameWork.objWork.position.x, gPlayer->objWork.position.x, work->gameWork.objWork.velocity.x, work->action.homing.accel,
                                            work->action.homing.stopSpeed, work->action.homing.maxSpeed, work->action.homing.arriveDistance);
    }

    work->gameWork.objWork.velocity.z = work->action.homing.speedZ;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	mov r4, r0
	ldr r0, [r4, #0x4c]
	cmp r0, #0x1e000
	bge _0215BEC4
	ldr r1, [r4, #0x378]
	ldr r0, =gPlayer
	str r1, [sp]
	ldr r1, [r4, #0x37c]
	str r1, [sp, #4]
	ldr r1, [r4, #0x380]
	str r1, [sp, #8]
	ldr r1, [r0, #0]
	ldr r0, [r4, #0x44]
	ldr r1, [r1, #0x44]
	ldr r2, [r4, #0x98]
	ldr r3, [r4, #0x374]
	bl BossHelpers__Math__Func_20392BC
	str r0, [r4, #0x98]
_0215BEC4:
	ldr r0, [r4, #0x384]
	str r0, [r4, #0xa0]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// The next hop: from where the last one ended, to one of four places across, a bit nearer.
NONMATCH_FUNC void Boss6EnemyB__PickHopTarget(Boss6EnemyB *work, Boss6EnemyHop *hop)
{
#ifdef NON_MATCHING
    hop->start = hop->target;

    hop->target.x = FX_ModS32(mtMathRand(), 4) * BOSS6_ENEMY_HOP_COLUMN + BOSS6_ENEMY_HOP_COLUMN / 2;
    hop->target.z += BOSS6_ENEMY_HOP_DEPTH;
    hop->progress = 0;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r1
	add r0, r4, #0xc
	ldmia r0, {r0, r1, r2}
	stmia r4, {r0, r1, r2}
	ldr r3, =_mt_math_rand
	ldr r0, =0x00196225
	ldr ip, [r3]
	ldr r2, =0x3C6EF35F
	mov r1, #4
	mla r2, ip, r0, r2
	mov r0, r2, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r2, [r3]
	bl FX_ModS32
	ldr r1, =0x0002A54A
	mov r2, #0
	mul r3, r0, r1
	add r0, r3, r1, lsr #1
	str r0, [r4, #0xc]
	ldr r0, [r4, #0x14]
	add r0, r0, #0x96000
	str r0, [r4, #0x14]
	strh r2, [r4, #0x18]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Picks the first hop.
NONMATCH_FUNC void Boss6EnemyB__State_InitHop(Boss6EnemyB *work)
{
#ifdef NON_MATCHING
    MI_CpuClear16(&work->action.hop, sizeof(work->action.hop));
    work->action.hop.target = work->gameWork.objWork.position;
    work->action.hop.start  = work->action.hop.target;
    Boss6EnemyB__PickHopTarget(work, &work->action.hop);

    work->state = Boss6EnemyB__State_Hop;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	add r4, r5, #0x374
	mov r1, r4
	mov r0, #0
	mov r2, #0x1c
	bl MIi_CpuClear16
	add r0, r5, #0x44
	add r3, r4, #0xc
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldmia r3, {r0, r1, r2}
	stmia r4, {r0, r1, r2}
	mov r0, r5
	mov r1, r4
	bl Boss6EnemyB__PickHopTarget
	ldr r0, =Boss6EnemyB__State_Hop
	str r0, [r5, #0x390]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Hops across the arena, resting between hops.
NONMATCH_FUNC void Boss6EnemyB__State_Hop(Boss6EnemyB *work)
{
#ifdef NON_MATCHING
    Boss6EnemyHop *hop = &work->action.hop;

    if (hop->waitTimer == 0)
    {
        BOOL done = FALSE;

        hop->progress += BOSS6_ENEMY_HOP_STEP;
        if (hop->progress >= FLOAT_TO_FX32(1.0))
        {
            hop->progress = FLOAT_TO_FX32(1.0);
            done          = TRUE;
        }

        work->gameWork.objWork.velocity.x = (hop->start.x + FX_Mul(hop->target.x - hop->start.x, hop->progress)) - work->gameWork.objWork.position.x;
        work->gameWork.objWork.velocity.z = (hop->start.z + FX_Mul(hop->target.z - hop->start.z, hop->progress)) - work->gameWork.objWork.position.z;

        if (done)
        {
            Boss6EnemyB__PickHopTarget(work, hop);
            hop->waitTimer = BOSS6_ENEMY_HOP_WAIT;
        }
    }
    else
    {
        work->gameWork.objWork.velocity.z = 0;
        work->gameWork.objWork.velocity.x = 0;
        hop->waitTimer--;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	add r4, r0, #0x374
	ldrh r1, [r4, #0x1a]
	cmp r1, #0
	mov r1, #0
	bne _0215C05C
	ldrsh r2, [r4, #0x18]
	add r2, r2, #0xcc
	strh r2, [r4, #0x18]
	ldrsh r2, [r4, #0x18]
	cmp r2, #0x1000
	movge r1, #0x1000
	strgeh r1, [r4, #0x18]
	ldr lr, [r4]
	ldr r2, [r4, #0xc]
	ldrsh r3, [r4, #0x18]
	sub r5, r2, lr
	movge r1, #1
	smull ip, r3, r5, r3
	adds r5, ip, #0x800
	adc r3, r3, #0
	mov r5, r5, lsr #0xc
	orr r5, r5, r3, lsl #20
	ldr r2, [r0, #0x44]
	add r3, lr, r5
	sub r2, r3, r2
	str r2, [r0, #0x98]
	ldr r5, [r4, #8]
	ldr r2, [r4, #0x14]
	ldrsh r3, [r4, #0x18]
	sub ip, r2, r5
	ldr r2, [r0, #0x4c]
	smull lr, r3, ip, r3
	adds ip, lr, #0x800
	adc r3, r3, #0
	mov ip, ip, lsr #0xc
	orr ip, ip, r3, lsl #20
	add r3, r5, ip
	sub r2, r3, r2
	str r2, [r0, #0xa0]
	cmp r1, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r1, r4
	bl Boss6EnemyB__PickHopTarget
	mov r0, #0x3c
	strh r0, [r4, #0x1a]
	ldmia sp!, {r3, r4, r5, pc}
_0215C05C:
	str r1, [r0, #0xa0]
	str r1, [r0, #0x98]
	ldrh r0, [r4, #0x1a]
	sub r0, r0, #1
	strh r0, [r4, #0x1a]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Fires a missile from the boss's cannon.
NONMATCH_FUNC void Boss6__SpawnMissile(Boss6Stage *stage, fx32 x, fx32 y, fx32 z, VecFx32 *direction, fx32 speed, u16 turnSpeed)
{
#ifdef NON_MATCHING
    Boss6Missile *missile = SpawnStageObject(MAPOBJECT_300, 0, 0, Boss6Missile);

    missile->stage     = stage;
    missile->turnSpeed = turnSpeed;
    missile->speed     = speed;

    missile->gameWork.objWork.position.x = x;
    missile->gameWork.objWork.position.y = y;
    missile->gameWork.objWork.position.z = z;

    missile->direction = *direction;
    missile->facing    = missile->direction;
    missile->delay     = BOSS6_MISSILE_DELAY;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0x14
	mov r7, r1
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r1, [sp, #8]
	mov r8, r0
	mov r6, r2
	mov r5, r3
	str r1, [sp, #0xc]
	mov r2, r1
	mov r3, r1
	mov r0, #0x12c
	str r1, [sp, #0x10]
	bl GameObject__SpawnObject
	mov r4, r0
	ldrh r1, [sp, #0x38]
	str r8, [r4, #0x370]
	add r3, r4, #0x300
	ldr r0, [sp, #0x34]
	strh r1, [r3, #0x98]
	str r0, [r4, #0x37c]
	str r7, [r4, #0x44]
	str r6, [r4, #0x48]
	ldr r0, [sp, #0x30]
	str r5, [r4, #0x4c]
	add lr, r4, #0x380
	ldmia r0, {r0, r1, r2}
	stmia lr, {r0, r1, r2}
	add ip, r4, #0x38c
	ldmia lr, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	mov r0, #0x3c
	strh r0, [r3, #0x9a]
	mov r0, r4
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Flies along its direction, without passing the player's depth between two frames.
NONMATCH_FUNC void Boss6Missile__Move(Boss6Missile *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = FX_Mul(work->direction.x, work->speed);
    work->gameWork.objWork.velocity.y = FX_Mul(work->direction.y, work->speed);
    work->gameWork.objWork.velocity.z = FX_Mul(work->direction.z, work->speed);

    fx32 distance = gPlayer->objWork.position.z - work->gameWork.objWork.position.z;
    if (distance == 0)
    {
        work->gameWork.objWork.velocity.z = 0;
        return;
    }

    fx32 after = distance + work->gameWork.objWork.velocity.z;
    if ((distance > 0 && after <= 0) || (distance < 0 && after >= 0))
        work->gameWork.objWork.velocity.z = distance;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r3, [r0, #0x380]
	ldr r2, [r0, #0x37c]
	ldr r1, =gPlayer
	smull ip, r2, r3, r2
	adds r3, ip, #0x800
	adc r2, r2, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r2, lsl #20
	str r3, [r0, #0x98]
	ldr ip, [r0, #0x384]
	ldr r3, [r0, #0x37c]
	mov r2, #0
	smull lr, r3, ip, r3
	adds ip, lr, #0x800
	adc r3, r3, #0
	mov ip, ip, lsr #0xc
	orr ip, ip, r3, lsl #20
	str ip, [r0, #0x9c]
	ldr ip, [r0, #0x388]
	ldr r3, [r0, #0x37c]
	smull lr, r3, ip, r3
	adds ip, lr, #0x800
	adc r3, r3, #0
	mov ip, ip, lsr #0xc
	orr ip, ip, r3, lsl #20
	str ip, [r0, #0xa0]
	ldr r3, [r1, #0]
	ldr r1, [r0, #0x4c]
	ldr r3, [r3, #0x4c]
	subs r3, r3, r1
	streq r2, [r0, #0xa0]
	ldmeqia sp!, {r3, pc}
	ldr r1, [r0, #0xa0]
	cmp r3, #0
	add r1, r3, r1
	ble _0215C1A8
	cmp r1, #0
	ble _0215C1B8
_0215C1A8:
	cmp r3, #0
	ldmgeia sp!, {r3, pc}
	cmp r1, #0
	ldmltia sp!, {r3, pc}
_0215C1B8:
	str r3, [r0, #0xa0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Turns the model to face the way it goes, spinning about it.
NONMATCH_FUNC void Boss6Missile__UpdateRotation(Boss6Missile *work)
{
#ifdef NON_MATCHING
    VecFx32 up      = { 0, FLOAT_TO_FX32(1.0), 0 };
    VecFx32 forward = { 0, 0, FLOAT_TO_FX32(1.0) };

    VecFx32 *axis = NULL;
    if (MATH_ABS(VEC_DotProduct(&work->direction, &up)) < BOSS6_MISSILE_UP_LIMIT)
        axis = &up;

    VecFx32 facing = work->facing;
    facing.y       = -facing.y;
    if (axis == NULL)
        axis = &forward;

    VecFx32 side;
    VecFx32 top;
    VEC_CrossProduct(axis, &facing, &side);
    VEC_Normalize(&side, &side);
    VEC_CrossProduct(&facing, &side, &top);

    VecFx32 *rows = (VecFx32 *)&work->aniMissile.ani.work.rotation;
    rows[0]       = side;
    rows[1]       = top;
    rows[2]       = facing;

    work->spin += FX_Mul(work->speed, BOSS6_MISSILE_SPIN_FACTOR);

    MtxFx33 mtxSpin;
    MTX_RotZ33(&mtxSpin, SinFX(work->spin), CosFX(work->spin));
    MTX_Concat33(&mtxSpin, (MtxFx33 *)&work->aniMissile.ani.work.rotation, (MtxFx33 *)&work->aniMissile.ani.work.rotation);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	sub sp, sp, #0x60
	ldr r1, =_02178884
	mov r5, r0
	ldr r4, =_0217880C
	add r6, sp, #0x54
	ldmia r1, {r0, r1, r2}
	stmia r6, {r0, r1, r2}
	add r3, sp, #0x48
	ldmia r4, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r1, r6
	add r0, r5, #0x380
	mov r6, #0
	bl VEC_DotProduct
	cmp r0, #0
	ldr r1, =0x00000F33
	rsblt r0, r0, #0
	cmp r0, r1
	add r0, r5, #0x38c
	addlt r6, sp, #0x54
	cmp r6, #0
	add r4, sp, #0x24
	ldmia r0, {r0, r1, r2}
	stmia r4, {r0, r1, r2}
	ldr r0, [sp, #0x28]
	mov r1, r4
	rsb r3, r0, #0
	addeq r6, sp, #0x48
	add r2, sp, #0x3c
	mov r0, r6
	str r3, [sp, #0x28]
	add r4, r5, #0x3cc
	bl VEC_CrossProduct
	add r0, sp, #0x3c
	mov r1, r0
	bl VEC_Normalize
	add r0, sp, #0x24
	add r1, sp, #0x3c
	add r2, sp, #0x30
	bl VEC_CrossProduct
	add r0, sp, #0x3c
	ldmia r0, {r0, r1, r2}
	stmia r4, {r0, r1, r2}
	add r10, sp, #0x30
	add r9, r4, #0xc
	ldmia r10, {r0, r1, r2}
	stmia r9, {r0, r1, r2}
	add r8, sp, #0x24
	add r7, r4, #0x18
	ldmia r8, {r0, r1, r2}
	stmia r7, {r0, r1, r2}
	ldr r4, [r5, #0x37c]
	ldr r3, =0x00000199
	add lr, r5, #0x300
	mov ip, #0
	umull r8, r7, r4, r3
	mla r7, r4, ip, r7
	mov r2, r4, asr #0x1f
	mla r7, r2, r3, r7
	adds r3, r8, #0x800
	ldrh r1, [lr, #0x9c]
	adc r2, r7, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r2, lsl #20
	mov r2, r3, lsl #0x10
	add r1, r1, r2, lsr #16
	strh r1, [lr, #0x9c]
	ldrh r1, [lr, #0x9c]
	ldr r6, =FX_SinCosTable_
	add r0, sp, #0
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	add r2, r2, #1
	mov r2, r2, lsl #1
	ldrsh r1, [r6, r1]
	ldrsh r2, [r6, r2]
	bl MTX_RotZ33_
	add r1, r5, #0x3cc
	add r0, sp, #0
	mov r2, r1
	bl MTX_Concat33
	add sp, sp, #0x60
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Each frame: runs the current step, moves and turns.
NONMATCH_FUNC void Boss6Missile__State_Active(Boss6Missile *work)
{
#ifdef NON_MATCHING
    work->state(work);
    Boss6Missile__Move(work);
    Boss6Missile__UpdateRotation(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x374]
	blx r1
	mov r0, r4
	bl Boss6Missile__Move
	mov r0, r4
	bl Boss6Missile__UpdateRotation
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Checks three boxes along the missile's length.
NONMATCH_FUNC void Boss6Missile__Collide(void)
{
#ifdef NON_MATCHING
    Boss6Missile *work = TaskGetWorkCurrent(Boss6Missile);

    if ((work->gameWork.objWork.flag & (STAGE_TASK_FLAG_DESTROYED | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME)) != 0)
        return;

    if ((work->gameWork.objWork.flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) != 0)
        return;

    for (s32 i = 0; i < BOSS6_MISSILE_COLLIDERS; i++)
    {
        if ((work->gameWork.colliders[i].flag & OBS_RECT_WORK_FLAG_ENABLED) != 0)
        {
            VecFx32 point;
            VEC_MultAdd(Boss6__missileColliderOffsets[i], &work->facing, &work->gameWork.objWork.position, &point);
            BossHelpers__Collision__HandleColliderSimple(&work->gameWork.colliders[i], point.x, point.y, point.z);
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0xc
	bl GetCurrentTaskWork_
	mov r6, r0
	ldr r0, [r6, #0x18]
	tst r0, #0xc
	addne sp, sp, #0xc
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, pc}
	tst r0, #2
	addne sp, sp, #0xc
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, pc}
	ldr r5, =Boss6__missileColliderOffsets
	add r8, r6, #0x218
	mov r7, #0
	add r4, sp, #0
_0215C38C:
	ldr r0, [r8, #0x18]
	tst r0, #4
	beq _0215C3C0
	ldr r0, [r5, r7, lsl #2]
	mov r3, r4
	add r1, r6, #0x38c
	add r2, r6, #0x44
	bl VEC_MultAdd
	ldr r1, [sp]
	ldr r2, [sp, #4]
	ldr r3, [sp, #8]
	mov r0, r8
	bl BossHelpers__Collision__HandleColliderSimple
_0215C3C0:
	add r7, r7, #1
	cmp r7, #3
	add r8, r8, #0x40
	blt _0215C38C
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// It hit the player: it goes off.
NONMATCH_FUNC void Boss6Missile__OnHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Boss6Missile *work = (Boss6Missile *)rect1->parent;

    if (rect2->parent->objType != STAGE_OBJ_TYPE_PLAYER)
        return;

    for (s32 i = 0; i < BOSS6_MISSILE_COLLIDERS; i++)
        work->gameWork.colliders[i].flag |= OBS_RECT_WORK_FLAG_NO_HIT_CHECKS;

    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
    work->stage->boss->attackCount--;

    VecFx32 point;
    VEC_MultAdd(BOSS6_MISSILE_TIP_DISTANCE, &work->facing, &work->gameWork.objWork.position, &point);
    BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, point.x, -point.y, point.z);
    PlaySfxEx(NULL, -1, -1, -1, 0, BOSS6_SFX_MISSILE_BURST);
#else
    // clang-format off
	stmdb sp!, {lr}
	sub sp, sp, #0x14
	ldr r1, [r1, #0x1c]
	ldr r2, [r0, #0x1c]
	ldrh r0, [r1, #0]
	cmp r0, #1
	addne sp, sp, #0x14
	ldmneia sp!, {pc}
	mov r3, #0
_0215C400:
	add r1, r2, r3, lsl #6
	ldr r0, [r1, #0x230]
	add r3, r3, #1
	orr r0, r0, #0x800
	str r0, [r1, #0x230]
	cmp r3, #3
	blt _0215C400
	ldr r1, [r2, #0x18]
	mov r0, #0x14000
	orr r1, r1, #8
	str r1, [r2, #0x18]
	ldr r1, [r2, #0x370]
	add r3, sp, #8
	ldr r1, [r1, #0x370]
	rsb r0, r0, #0
	add ip, r1, #0x400
	ldrh lr, [ip, #0x24]
	add r1, r2, #0x38c
	add r2, r2, #0x44
	sub lr, lr, #1
	strh lr, [ip, #0x24]
	bl VEC_MultAdd
	ldr r0, [sp, #0xc]
	ldr r1, [sp, #8]
	rsb r2, r0, #0
	ldr r3, [sp, #0x10]
	mov r0, #0
	bl BossFX__CreateBomb
	mov ip, #0x99
	sub r1, ip, #0x9a
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, ip}
	bl PlaySfxEx
	add sp, sp, #0x14
	ldmia sp!, {pc}
// clang-format on
#endif
}

// Starts it flying.
NONMATCH_FUNC void Boss6Missile__Action_Fly(Boss6Missile *work)
{
#ifdef NON_MATCHING
    work->actionState = 0;
    work->state       = Boss6Missile__State_Fly;
#else
    // clang-format off
	mov r2, #0
	ldr r1, =Boss6Missile__State_Fly
	str r2, [r0, #0x378]
	str r1, [r0, #0x374]
	bx lr
// clang-format on
#endif
}

// Blows it up.
NONMATCH_FUNC void Boss6Missile__Action_Burst(Boss6Missile *work)
{
#ifdef NON_MATCHING
    work->actionState = 1;
    work->state       = Boss6Missile__State_Burst;
#else
    // clang-format off
	mov r2, #1
	ldr r1, =Boss6Missile__State_Burst
	str r2, [r0, #0x378]
	str r1, [r0, #0x374]
	bx lr
// clang-format on
#endif
}

// Turns to the player, then flies straight while that still aims at them; bursts if they leave the platform.
NONMATCH_FUNC void Boss6Missile__State_Fly(Boss6Missile *work)
{
#ifdef NON_MATCHING
    if (work->delay != 0)
    {
        work->delay--;
        return;
    }

    if (!Boss6Stage__IsPlayerOnPlatform(work->stage))
    {
        Boss6Missile__Action_Burst(work);
        return;
    }

    VecFx32 toPlayer;
    VEC_Subtract(&gPlayer->objWork.position, &work->gameWork.objWork.position, &toPlayer);
    VEC_Normalize(&toPlayer, &toPlayer);

    if (work->onTarget)
    {
        if (work->homingFrames == 0)
            work->homingFrames = (mtMathRand() & 0x7F) + 0x3C;

        if (work->homingFrames >= work->homingTimer)
        {
            work->homingTimer++;
        }
        else
        {
            //? the distance is taken on a unit vector, so it is never past the limit
            if (CosFX(BOSS6_MISSILE_LOCK_ANGLE) > VEC_DotProduct(&toPlayer, &work->direction)
                || FX_Sqrt(FX_Mul(toPlayer.x, toPlayer.x) + FX_Mul(toPlayer.y, toPlayer.y)) > 0x32000)
                work->onTarget = FALSE;
        }

        VecMath__TurnToVector(&work->facing, &work->direction, (work->turnSpeed * BOSS6_MISSILE_TURN_FACTOR) >> FX32_SHIFT, &work->facing);
    }
    else
    {
        work->onTarget = VecMath__TurnToVector(&work->direction, &toPlayer, work->turnSpeed, &work->direction);
        VecMath__TurnToVector(&work->facing, &toPlayer, (work->turnSpeed * BOSS6_MISSILE_TURN_FACTOR) >> FX32_SHIFT, &work->facing);
        work->homingTimer  = 0;
        work->homingFrames = 0;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	mov r4, r0
	add r0, r4, #0x300
	ldrh r1, [r0, #0x9a]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x9a]
	addne sp, sp, #0xc
	ldmneia sp!, {r3, r4, pc}
	ldr r0, [r4, #0x370]
	bl Boss6Stage__IsPlayerOnPlatform
	cmp r0, #0
	bne _0215C50C
	mov r0, r4
	bl Boss6Missile__Action_Burst
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
_0215C50C:
	ldr r0, =gPlayer
	add r2, sp, #0
	ldr r0, [r0, #0]
	add r1, r4, #0x44
	add r0, r0, #0x44
	bl VEC_Subtract
	add r0, sp, #0
	mov r1, r0
	bl VEC_Normalize
	ldr r0, [r4, #0x3a0]
	cmp r0, #0
	beq _0215C630
	add r2, r4, #0x300
	ldrh r0, [r2, #0xa6]
	cmp r0, #0
	bne _0215C57C
	ldr r3, =_mt_math_rand
	ldr r0, =0x00196225
	ldr ip, [r3]
	ldr r1, =0x3C6EF35F
	mla r1, ip, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #0x7f
	str r1, [r3]
	add r0, r0, #0x3c
	strh r0, [r2, #0xa6]
_0215C57C:
	add r0, r4, #0x300
	ldrh r2, [r0, #0xa6]
	ldrh r1, [r0, #0xa4]
	cmp r2, r1
	bhs _0215C5F8
	add r0, sp, #0
	add r1, r4, #0x380
	bl VEC_DotProduct
	ldr r1, =FX_SinCosTable_+0x00000A00
	ldrsh r1, [r1, #0xaa]
	cmp r1, r0
	bgt _0215C5EC
	ldr r2, [sp, #4]
	ldr ip, [sp]
	smull r1, r0, r2, r2
	smull r3, r2, ip, ip
	adds r3, r3, #0x800
	adc r2, r2, #0
	adds r1, r1, #0x800
	mov r3, r3, lsr #0xc
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r3, r3, r2, lsl #20
	orr r1, r1, r0, lsl #20
	add r0, r3, r1
	bl FX_Sqrt
	cmp r0, #0x32000
	ble _0215C600
_0215C5EC:
	mov r0, #0
	str r0, [r4, #0x3a0]
	b _0215C600
_0215C5F8:
	add r1, r1, #1
	strh r1, [r0, #0xa4]
_0215C600:
	add r0, r4, #0x300
	ldrh r2, [r0, #0x98]
	mov r1, #0x1800
	add r0, r4, #0x38c
	mul r1, r2, r1
	mov r2, r1, lsl #4
	add r1, r4, #0x380
	mov r2, r2, lsr #0x10
	mov r3, r0
	bl VecMath__TurnToVector
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
_0215C630:
	add r0, r4, #0x300
	ldrh r2, [r0, #0x98]
	add r0, r4, #0x380
	add r1, sp, #0
	mov r3, r0
	bl VecMath__TurnToVector
	str r0, [r4, #0x3a0]
	add r0, r4, #0x300
	ldrh r2, [r0, #0x98]
	mov r0, #0x1800
	add r1, sp, #0
	mul r0, r2, r0
	mov r2, r0, lsl #4
	add r0, r4, #0x38c
	mov r2, r2, lsr #0x10
	mov r3, r0
	bl VecMath__TurnToVector
	add r0, r4, #0x300
	mov r1, #0
	strh r1, [r0, #0xa4]
	strh r1, [r0, #0xa6]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Swaps its boxes for one that hurts around the blast, for its last frame.
NONMATCH_FUNC void Boss6Missile__State_Burst(Boss6Missile *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;

    for (s32 i = 0; i < BOSS6_MISSILE_COLLIDERS; i++)
        work->gameWork.colliders[i].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

    for (s32 i = 0; i < BOSS6_MISSILE_COLLIDERS; i++)
    {
        OBS_RECT_WORK *collider = &work->gameWork.colliders[i];

        ObjRect__SetAttackStat(collider, 2, 64);
        ObjRect__SetDefenceStat(collider, 3, 64);
        ObjRect__SetBox3D(&collider->rect, -4, -4, -4, 4, 4, 4);
        collider->parent   = &work->gameWork.objWork;
        collider->onAttack = Boss6Missile__OnHit;
        collider->flag |= OBS_RECT_WORK_FLAG_ENABLED;
    }

    VecFx32 point;
    VEC_MultAdd(BOSS6_MISSILE_TIP_DISTANCE, &work->facing, &work->gameWork.objWork.position, &point);
    BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, point.x, -point.y, point.z);
    work->stage->boss->attackCount--;

    work->state = Boss6Missile__State_Done;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x18
	mov r10, r0
	ldr r0, [r10, #0x18]
	mov r2, #0
	orr r0, r0, #8
	str r0, [r10, #0x18]
_0215C6BC:
	add r1, r10, r2, lsl #6
	ldr r0, [r1, #0x230]
	add r2, r2, #1
	bic r0, r0, #4
	str r0, [r1, #0x230]
	cmp r2, #3
	blt _0215C6BC
	ldr r4, =Boss6Missile__OnHit
	add r8, r10, #0x218
	mov r9, #0
	mov r7, #2
	mov r11, #0x40
	mov r6, #4
	mvn r5, #3
_0215C6F4:
	mov r0, r8
	mov r1, r7
	mov r2, r11
	bl ObjRect__SetAttackStat
	mov r0, r8
	mov r1, #3
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	str r6, [sp]
	str r6, [sp, #4]
	str r6, [sp, #8]
	mov r0, r8
	mov r1, r5
	mov r2, r5
	mov r3, r5
	bl ObjRect__SetBox3D
	str r10, [r8, #0x1c]
	str r4, [r8, #0x20]
	ldr r0, [r8, #0x18]
	add r9, r9, #1
	orr r0, r0, #4
	str r0, [r8, #0x18]
	cmp r9, #3
	add r8, r8, #0x40
	blt _0215C6F4
	mov r0, #0x14000
	add r3, sp, #0xc
	rsb r0, r0, #0
	add r1, r10, #0x38c
	add r2, r10, #0x44
	bl VEC_MultAdd
	ldr r0, [sp, #0x10]
	ldr r1, [sp, #0xc]
	rsb r2, r0, #0
	ldr r3, [sp, #0x14]
	mov r0, #0
	bl BossFX__CreateBomb
	ldr r0, [r10, #0x370]
	ldr r1, =Boss6Missile__State_Done
	ldr r0, [r0, #0x370]
	add r0, r0, #0x400
	ldrh r2, [r0, #0x24]
	sub r2, r2, #1
	strh r2, [r0, #0x24]
	str r1, [r10, #0x374]
	add sp, sp, #0x18
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Nothing left to do.
NONMATCH_FUNC void Boss6Missile__State_Done(Boss6Missile *work)
{
#ifdef NON_MATCHING

#else
    // clang-format off
	bx lr
// clang-format on
#endif
}

// Puts a ring over the ground, far back in the arena.
NONMATCH_FUNC void Boss6__SpawnRing(Boss6Stage *stage, fx32 x, fx32 height)
{
#ifdef NON_MATCHING
    Boss6Ring *ring = SpawnStageObject(MAPOBJECT_301, x, -(stage->groundHeight + height), Boss6Ring);

    ring->gameWork.objWork.position.z = BOSS6_FOE_SPAWN_Z;
    ring->stage                       = stage;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x14
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	str r3, [sp, #0xc]
	mov r4, r0
	str r3, [sp, #0x10]
	ldr ip, [r4, #0x38c]
	ldr r0, =0x0000012D
	add r2, ip, r2
	rsb r2, r2, #0
	bl GameObject__SpawnObject
	mov r1, #0x320000
	rsb r1, r1, #0
	str r1, [r0, #0x4c]
	str r4, [r0, #0x364]
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Is carried forward with the ground until it is past the player.
NONMATCH_FUNC void Boss6Ring__State_Active(Boss6Ring *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.z = work->stage->chunkList.velocity.z;

    if (work->gameWork.objWork.position.z > BOSS6_FOE_END_Z)
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
#else
    // clang-format off
	ldr r1, [r0, #0x364]
	ldr r1, [r1, #0x3a4]
	str r1, [r0, #0xa0]
	ldr r1, [r0, #0x4c]
	cmp r1, #0x30000
	ldrgt r1, [r0, #0x18]
	orrgt r1, r1, #8
	strgt r1, [r0, #0x18]
	bx lr
// clang-format on
#endif
}

// Draws the ring, or its sparkle once it has been taken.
NONMATCH_FUNC void Boss6Ring__Draw(void)
{
#ifdef NON_MATCHING
    Boss6Ring *work = TaskGetWorkCurrent(Boss6Ring);
    AnimatorSprite3D *animator;

    if (!work->collected)
    {
        animator = work->ringAnimator;
    }
    else
    {
        animator = &work->aniRing;
        AnimatorSprite3D__ProcessAnimation(animator, NULL, NULL);
    }

    animator->work.translation   = work->gameWork.objWork.position;
    animator->work.translation.y = -animator->work.translation.y;
    AnimatorSprite3D__Draw(animator);

    if (work->collected && (animator->animatorSprite.flags & ANIMATOR_FLAG_DID_FINISH) != 0)
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x368]
	cmp r0, #0
	ldreq r5, [r4, #0x36c]
	beq _0215C864
	add r5, r4, #0x370
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite3D__ProcessAnimation
_0215C864:
	add r0, r4, #0x44
	add r3, r5, #0x48
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r5, #0x4c]
	mov r0, r5
	rsb r1, r1, #0
	str r1, [r5, #0x4c]
	bl AnimatorSprite3D__Draw
	ldr r0, [r4, #0x368]
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r5, #0xcc]
	tst r0, #0x40000000
	ldrne r0, [r4, #0x18]
	orrne r0, r0, #8
	strne r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// The player takes the ring.
NONMATCH_FUNC void Boss6Ring__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Player *player  = (Player *)rect1->parent;
    Boss6Ring *ring = (Boss6Ring *)rect2->parent;

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
        return;

    ring->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_NO_HIT_CHECKS;
    ring->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    ring->collected = TRUE;

    Player__GiveRings(player, 1);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r0, [r0, #0x1c]
	ldr r3, [r1, #0x1c]
	ldrh r1, [r0, #0]
	cmp r1, #1
	ldmneia sp!, {r3, pc}
	ldr r2, [r3, #0x230]
	mov r1, #1
	orr r2, r2, #0x800
	bic r2, r2, #4
	str r2, [r3, #0x230]
	str r1, [r3, #0x368]
	bl Player__GiveRings
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}
