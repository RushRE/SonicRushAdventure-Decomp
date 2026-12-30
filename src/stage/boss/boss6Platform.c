#include <stage/boss/boss6.h>
#include <stage/boss/bossPlayerHelpers.h>
#include <game/stage/gameSystem.h>
#include <game/game/gameState.h>
#include <stage/player/player.h>
#include <game/audio/spatialAudio.h>
#include <game/audio/audioSystem.h>
#include <game/graphics/swapBuffer3D.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSS6_PLATFORM_SCALE_STEP     8     // the sway settles back by this much a frame
#define BOSS6_PLATFORM_FADE_STEP      0xCC  // the sway is brought in and out by this much a frame
#define BOSS6_PLATFORM_CIRCLE_RADIUS  0x64000
#define BOSS6_PLATFORM_CIRCLE_HEIGHT  0x20FF80 // above the ground
#define BOSS6_PLATFORM_REST_ANGLE     0xAAA    // how far off the side it started on still counts as back there
#define BOSS6_PLATFORM_ARRIVE         0x2000
#define BOSS6_PLATFORM_LEFT_X         0x20000 // how far to each side it follows the player
#define BOSS6_PLATFORM_RIGHT_X        0xE7FC0
#define BOSS6_PLATFORM_FOLLOW_HEIGHT  0x78000
#define BOSS6_PLATFORM_ROLL_STEP      0x16C
#define BOSS6_PLATFORM_OVER_DISTANCE  0x14000
#define BOSS6_PLATFORM_WAIT_FRAMES    0xB4
#define BOSS6_PLATFORM_COLLISION_Y    (-0x18)
#define BOSS6_PLATFORM_SPIN_SPEED     0x01E93000 // full speed of the wind up, as an angle a frame
#define BOSS6_PLATFORM_FLOOR_HEIGHT   0x5000
#define BOSS6_PLATFORM_SHAKE_FRAMES   5
#define BOSS6_PLATFORM_SINK_END_Z     0x12C000
#define BOSS6_PLATFORM_BEHIND_RADIUS  0x190000
#define BOSS6_PLATFORM_ATTACK_LEFT_X  0x28000
#define BOSS6_PLATFORM_ATTACK_RIGHT_X 0xDFFC0
#define BOSS6_PLATFORM_ATTACK_LOW_Y   0x50000 // above the ground
#define BOSS6_PLATFORM_ATTACK_HIGH_Y  0x28000
#define BOSS6_PLATFORM_CHARGE_LENGTH  0x12C000

#define BOSS6_SFX_PLATFORM_DROP 0x97
#define BOSS6_SFX_PLATFORM_LOCK 0x9A

#define BOSS6_PLATFORM_STAGE_WORK() TaskGetWork(Boss6Stage__Singleton, Boss6Stage)

// --------------------
// VARIABLES
// --------------------

extern Task *Boss6Stage__Singleton;

// --------------------
// FUNCTION DECLS
// --------------------

Boss6Platform *Boss6Platform__GetOtherPlatform(Boss6Platform *work);
void Boss6Platform__State_Active(Boss6Platform *work);
void Boss6Platform__Destructor(Task *task);
void Boss6Platform__Draw(void);
void Boss6Platform__State_InitCenter(Boss6Platform *work);
void Boss6Platform__State_Center(Boss6Platform *work);
void Boss6Platform__GetCircleOffset(u16 angle, fx32 radius, VecFx32 *offset);
BOOL Boss6Platform__IsAtRestSide(Boss6Platform *work);
void Boss6Platform__CircleBoss(Boss6Platform *work, BOOL forwards);
void Boss6Platform__State_InitAscend(Boss6Platform *work);
void Boss6Platform__State_Ascend(Boss6Platform *work);
void Boss6Platform__State_InitDescend(Boss6Platform *work);
void Boss6Platform__State_Descend(Boss6Platform *work);
void Boss6Platform__ApplyFollowRotation(Boss6Platform *work);
void Boss6Platform__State_InitFollow(Boss6Platform *work);
void Boss6Platform__State_RiseAbove(Boss6Platform *work);
void Boss6Platform__State_StartFollow(Boss6Platform *work);
void Boss6Platform__State_Follow(Boss6Platform *work);
void Boss6Platform__State_LockOn(Boss6Platform *work);
void Boss6Platform__State_WindUp(Boss6Platform *work);
void Boss6Platform__State_StartDrop(Boss6Platform *work);
void Boss6Platform__State_Drop(Boss6Platform *work);
void Boss6Platform__State_Sink(Boss6Platform *work);
void Boss6Platform__State_LeaveFollow(Boss6Platform *work);
void Boss6Platform__State_FlyBack(Boss6Platform *work);
void Boss6Platform__ApplyAttackRotation(Boss6Platform *work);
void Boss6Platform__State_InitAttack(Boss6Platform *work);
void Boss6Platform__State_StartAttack(Boss6Platform *work);
void Boss6Platform__State_AimAttack(Boss6Platform *work);
void Boss6Platform__State_SpinUp(Boss6Platform *work);
void Boss6Platform__State_StartCharge(Boss6Platform *work);
void Boss6Platform__State_Charge(Boss6Platform *work);
void Boss6Platform__State_LeaveAttack(Boss6Platform *work);
void Boss6Platform__State_FlyBackFromAttack(Boss6Platform *work);

// --------------------
// INLINE FUNCTIONS
// --------------------

// moves a value towards a target by a step a frame, without going past it
RUSH_INLINE void Boss6Platform__Approach(fx32 *value, fx32 target, fx32 step)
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

// where a platform coming back goes to: behind the boss, on the far side from the other one
RUSH_INLINE void Boss6Platform__SetBehindPosition(Boss6Platform *work, Boss6Platform *other)
{
    VecFx32 offset;

    if (other->actionState == BOSS6PLATFORM_ACTION_CENTER || other->actionState == BOSS6PLATFORM_ACTION_ASCEND || other->actionState == BOSS6PLATFORM_ACTION_DESCEND)
    {
        u16 angle = other->angle + 0x8000;
        if (angle >= 0x2000 && angle < 0x4000)
            angle = 0x2000;
        else if (angle >= 0x4000 && angle < 0x6000)
            angle = 0x6000;

        Boss6Platform__GetCircleOffset(angle, BOSS6_PLATFORM_BEHIND_RADIUS, &offset);
        VEC_Add(&offset, &other->basePosition, &work->gameWork.objWork.position);
        work->gameWork.objWork.position.z = 0;
    }
}

// flies to the place opposite the other platform and takes up what it is doing
RUSH_INLINE void Boss6Platform__FlyBack(Boss6Platform *work)
{
    Boss6Platform *other = Boss6Platform__GetOtherPlatform(work);
    VecFx32 offset;
    VecFx32 target;

    if (other->actionState == BOSS6PLATFORM_ACTION_CENTER || other->actionState == BOSS6PLATFORM_ACTION_ASCEND || other->actionState == BOSS6PLATFORM_ACTION_DESCEND)
    {
        work->angle = other->angle + 0x8000;
        Boss6Platform__GetCircleOffset(work->angle, BOSS6_PLATFORM_CIRCLE_RADIUS, &offset);
        VEC_Add(&offset, &other->basePosition, &target);
        target.z = 0;
    }

    //? while the other one follows or charges the target is never set: the original reads what is on the stack
    work->gameWork.objWork.velocity.x = BossHelpers__Math__Func_20392BC(work->gameWork.objWork.position.x, target.x, work->gameWork.objWork.velocity.x,
                                                                        0xCC, 0x199, 0x6000, 0x14000);
    work->gameWork.objWork.velocity.y = BossHelpers__Math__Func_20392BC(work->gameWork.objWork.position.y, target.y, work->gameWork.objWork.velocity.y,
                                                                        0xCC, 0x199, 0x6000, 0x14000);

    if (MATH_ABS(target.x - work->gameWork.objWork.position.x) >= 0x14000 || MATH_ABS(target.y - work->gameWork.objWork.position.y) >= 0x14000)
        return;

    switch (other->actionState)
    {
        case BOSS6PLATFORM_ACTION_CENTER:
            Boss6Platform__Action_Center(work);
            break;

        case BOSS6PLATFORM_ACTION_ASCEND:
            Boss6Platform__Action_Ascend(work);
            break;

        case BOSS6PLATFORM_ACTION_DESCEND:
            Boss6Platform__Action_Descend(work);
            break;
    }
}

// --------------------
// FUNCTIONS
// --------------------

// The platform that isn't this one.
NONMATCH_FUNC Boss6Platform *Boss6Platform__GetOtherPlatform(Boss6Platform *work)
{
#ifdef NON_MATCHING
    return work->stage->platforms[work->type == 0 ? 1 : 0];
#else
    // clang-format off
	ldr r1, [r0, #0x39c]
	ldr r0, [r0, #0x370]
	cmp r1, #0
	ldreq r0, [r0, #0x378]
	ldrne r0, [r0, #0x374]
	bx lr
// clang-format on
#endif
}

// Each frame: runs the current step and lets the sway settle.
NONMATCH_FUNC void Boss6Platform__State_Active(Boss6Platform *work)
{
#ifdef NON_MATCHING
    work->platformState(work);

    // only ever settles from above: the original's branch to grow it sits behind the same test and never runs
    if (work->wobble.scale > FLOAT_TO_FX32(1.0))
    {
        if (work->wobble.scale - FLOAT_TO_FX32(1.0) > BOSS6_PLATFORM_SCALE_STEP)
            work->wobble.scale -= BOSS6_PLATFORM_SCALE_STEP;
        else
            work->wobble.scale = FLOAT_TO_FX32(1.0);
    }

    Boss6Wobble__Process(&work->wobble);
    work->gameWork.objWork.flow = work->wobble.velocity;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x394]
	blx r1
	ldr r1, [r4, #0x3e4]
	cmp r1, #0x1000
	ble _0215A31C
	bge _0215A300
	rsb r0, r1, #0x1000
	cmp r0, #8
	addgt r0, r1, #8
	strgt r0, [r4, #0x3e4]
	movle r0, #0x1000
	strle r0, [r4, #0x3e4]
	b _0215A31C
_0215A300:
	ble _0215A31C
	sub r0, r1, #0x1000
	cmp r0, #8
	subgt r0, r1, #8
	strgt r0, [r4, #0x3e4]
	movle r0, #0x1000
	strle r0, [r4, #0x3e4]
_0215A31C:
	add r0, r4, #0x3a0
	bl Boss6Wobble__Process
	add r0, r4, #0x3b8
	add r3, r4, #0xb0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Releases the platform's models and sound.
NONMATCH_FUNC void Boss6Platform__Destructor(Task *task)
{
#ifdef NON_MATCHING
    Boss6Platform *work = TaskGetWork(task, Boss6Platform);

    work->gameWork.collisionObject.work.diff_data = NULL;

    BossHelpers__ReleaseAnimation(&work->aniPlatform);
    AnimatorMDL__Release(&work->aniPlatform.ani);
    BossHelpers__ReleaseAnimation(&work->aniGlow);
    AnimatorMDL__Release(&work->aniGlow.ani);
    BossHelpers__ReleaseAnimation(&work->aniShadow[0]);
    AnimatorMDL__Release(&work->aniShadow[0].ani);
    BossHelpers__ReleaseAnimation(&work->aniShadow[1]);
    AnimatorMDL__Release(&work->aniShadow[1].ani);

    FreeSndHandle(work->sndHandle);
    GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	add r0, r4, #0x4c
	mov r1, #0
	add r0, r0, #0x400
	str r1, [r4, #0x2fc]
	bl BossHelpers__ReleaseAnimation
	add r0, r4, #0x4c
	add r0, r0, #0x400
	bl AnimatorMDL__Release
	add r0, r4, #0x1c8
	add r0, r0, #0x400
	bl BossHelpers__ReleaseAnimation
	add r0, r4, #0x1c8
	add r0, r0, #0x400
	bl AnimatorMDL__Release
	add r0, r4, #0x344
	add r0, r0, #0x400
	bl BossHelpers__ReleaseAnimation
	add r0, r4, #0x344
	add r0, r0, #0x400
	bl AnimatorMDL__Release
	add r0, r4, #0x8c0
	bl BossHelpers__ReleaseAnimation
	add r0, r4, #0x8c0
	bl AnimatorMDL__Release
	ldr r0, [r4, #0xa3c]
	bl FreeSndHandle
	mov r0, r5
	bl GameObject__Destructor
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Draws the platform, its shadow turned with it and its glow while it is dangerous.
NONMATCH_FUNC void Boss6Platform__Draw(void)
{
#ifdef NON_MATCHING
    Boss6Platform *work = TaskGetWorkCurrent(Boss6Platform);
    BOOL draw           = FALSE;

    if (work->actionState == BOSS6PLATFORM_ACTION_FOLLOW || work->actionState == BOSS6PLATFORM_ACTION_ATTACK)
        draw = TRUE;
    else if (SwapBuffer3D_GetPrimaryScreen() != SWAPBUFFER3D_PRIMARY_BOTTOM)
        draw = TRUE;

    if (!draw)
        return;

    StageTask__Draw3D(&work->gameWork.objWork, &work->aniPlatform.ani.work);

    MtxFx33 rotation;
    if (work->actionState == BOSS6PLATFORM_ACTION_ATTACK)
    {
        MTX_Scale33(&rotation, FLOAT_TO_FX32(0.5), FLOAT_TO_FX32(1.0), FLOAT_TO_FX32(1.0));
    }
    else
    {
        rotation = *(MtxFx33 *)&work->aniPlatform.ani.work.rotation;

        // the shadow is never mirrored upside down
        if (rotation.m[1][1] < 0)
        {
            rotation.m[0][0] = -rotation.m[0][0];
            rotation.m[0][1] = -rotation.m[0][1];
            rotation.m[0][2] = -rotation.m[0][2];
            rotation.m[1][0] = -rotation.m[1][0];
            rotation.m[1][1] = -rotation.m[1][1];
            rotation.m[1][2] = -rotation.m[1][2];
        }
    }

    *(MtxFx33 *)&work->aniShadow[0].ani.work.rotation = rotation;
    *(MtxFx33 *)&work->aniShadow[1].ani.work.rotation = rotation;
    Boss6Stage__DrawShadow(&work->gameWork.objWork, &work->aniShadow[0].ani, &work->aniShadow[1].ani, 0xF000);

    if (!work->isGlowing)
        return;

    *(MtxFx33 *)&work->aniGlow.ani.work.rotation = *(MtxFx33 *)&work->aniPlatform.ani.work.rotation;
    StageTask__Draw3D(&work->gameWork.objWork, &work->aniGlow.ani.work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x24
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x398]
	mov r5, #0
	cmp r0, #3
	cmpne r0, #4
	bne _0215A3E8
	mov r5, #1
	b _0215A3F4
_0215A3E8:
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	movne r5, #1
_0215A3F4:
	cmp r5, #0
	addeq sp, sp, #0x24
	ldmeqia sp!, {r4, r5, pc}
	add r1, r4, #0x4c
	mov r0, r4
	add r1, r1, #0x400
	bl StageTask__Draw3D
	ldr r0, [r4, #0x398]
	cmp r0, #4
	bne _0215A434
	mov r2, #0x1000
	add r0, sp, #0
	mov r3, r2
	mov r1, #0x800
	bl MTX_Scale33_
	b _0215A4A4
_0215A434:
	add ip, r4, #0x470
	ldmia ip!, {r0, r1, r2, r3}
	add r5, sp, #0
	stmia r5!, {r0, r1, r2, r3}
	ldmia ip!, {r0, r1, r2, r3}
	stmia r5!, {r0, r1, r2, r3}
	ldr r0, [ip]
	str r0, [r5]
	ldr lr, [sp, #0x10]
	cmp lr, #0
	bge _0215A4A4
	ldr r5, [sp]
	ldr r3, [sp, #4]
	ldr r2, [sp, #8]
	ldr r1, [sp, #0xc]
	ldr r0, [sp, #0x14]
	rsb ip, r5, #0
	rsb r5, r3, #0
	rsb r3, r2, #0
	rsb r2, r1, #0
	rsb r1, lr, #0
	rsb r0, r0, #0
	str ip, [sp]
	str r5, [sp, #4]
	str r3, [sp, #8]
	str r2, [sp, #0xc]
	str r1, [sp, #0x10]
	str r0, [sp, #0x14]
_0215A4A4:
	add r0, r4, #0x368
	add ip, sp, #0
	add r5, r0, #0x400
	ldmia ip!, {r0, r1, r2, r3}
	stmia r5!, {r0, r1, r2, r3}
	ldmia ip!, {r0, r1, r2, r3}
	stmia r5!, {r0, r1, r2, r3}
	ldr r1, [ip]
	add r0, r4, #0xe4
	str r1, [r5]
	add lr, sp, #0
	add r5, r0, #0x800
	ldmia lr!, {r0, r1, r2, r3}
	stmia r5!, {r0, r1, r2, r3}
	ldmia lr!, {r0, r1, r2, r3}
	stmia r5!, {r0, r1, r2, r3}
	ldr r0, [lr]
	add ip, r4, #0x344
	str r0, [r5]
	add r1, ip, #0x400
	mov r0, r4
	add r2, r4, #0x8c0
	mov r3, #0xf000
	bl Boss6Stage__DrawShadow
	ldr r0, [r4, #0x448]
	cmp r0, #0
	addeq sp, sp, #0x24
	ldmeqia sp!, {r4, r5, pc}
	add r0, r4, #0x1c8
	add r5, r0, #0x400
	add lr, r4, #0x470
	add ip, r5, #0x24
	ldmia lr!, {r0, r1, r2, r3}
	stmia ip!, {r0, r1, r2, r3}
	ldmia lr!, {r0, r1, r2, r3}
	stmia ip!, {r0, r1, r2, r3}
	ldr r2, [lr]
	mov r0, r4
	mov r1, r5
	str r2, [ip]
	bl StageTask__Draw3D
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Goes back to circling the boss; while ascending or descending it first finishes its turn.
NONMATCH_FUNC void Boss6Platform__Action_Center(Boss6Platform *work)
{
#ifdef NON_MATCHING
    if (!work->wantsIdle && (work->actionState == BOSS6PLATFORM_ACTION_ASCEND || work->actionState == BOSS6PLATFORM_ACTION_DESCEND))
    {
        work->wantsIdle = TRUE;
        return;
    }

    work->wantsIdle     = FALSE;
    work->actionState   = BOSS6PLATFORM_ACTION_CENTER;
    work->platformState = Boss6Platform__State_InitCenter;
    work->platformState(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x444]
	cmp r1, #0
	bne _0215A578
	ldr r1, [r0, #0x398]
	sub r1, r1, #1
	cmp r1, #1
	movls r1, #1
	strls r1, [r0, #0x444]
	ldmlsia sp!, {r3, pc}
_0215A578:
	mov r2, #0
	str r2, [r0, #0x444]
	ldr r1, =Boss6Platform__State_InitCenter
	str r2, [r0, #0x398]
	str r1, [r0, #0x394]
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Circles the boss one way.
NONMATCH_FUNC void Boss6Platform__Action_Ascend(Boss6Platform *work)
{
#ifdef NON_MATCHING
    work->actionState   = BOSS6PLATFORM_ACTION_ASCEND;
    work->platformState = Boss6Platform__State_InitAscend;
    work->platformState(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov r2, #1
	ldr r1, =Boss6Platform__State_InitAscend
	str r2, [r0, #0x398]
	str r1, [r0, #0x394]
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Circles the boss the other way.
NONMATCH_FUNC void Boss6Platform__Action_Descend(Boss6Platform *work)
{
#ifdef NON_MATCHING
    work->actionState   = BOSS6PLATFORM_ACTION_DESCEND;
    work->platformState = Boss6Platform__State_InitDescend;
    work->platformState(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov r2, #2
	ldr r1, =Boss6Platform__State_InitDescend
	str r2, [r0, #0x398]
	str r1, [r0, #0x394]
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Turns upside down over the player and drops on them.
NONMATCH_FUNC void Boss6Platform__Action_Follow(Boss6Platform *work, const Boss6PlatformMoveConfig *config)
{
#ifdef NON_MATCHING
    MI_CpuClear16(&work->action.follow, sizeof(work->action.follow));
    work->action.follow.config = config;

    work->actionState   = BOSS6PLATFORM_ACTION_FOLLOW;
    work->platformState = Boss6Platform__State_InitFollow;
    work->platformState(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	mov r4, r1
	add r1, r5, #0x374
	mov r0, #0
	mov r2, #0x14
	bl MIi_CpuClear16
	ldr r1, =Boss6Platform__State_InitFollow
	str r4, [r5, #0x374]
	mov r0, #3
	str r0, [r5, #0x398]
	mov r0, r5
	str r1, [r5, #0x394]
	blx r1
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Goes to one side and charges across to the other.
NONMATCH_FUNC void Boss6Platform__Action_Attack(Boss6Platform *work, BOOL fromRight, BOOL low, const Boss6PlatformAttackConfig *config)
{
#ifdef NON_MATCHING
    MI_CpuClear16(&work->action.attack, sizeof(work->action.attack));
    work->action.attack.fromRight = fromRight;
    work->action.attack.low       = low;
    work->action.attack.config    = config;

    work->actionState   = BOSS6PLATFORM_ACTION_ATTACK;
    work->platformState = Boss6Platform__State_InitAttack;
    work->platformState(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	mov r6, r1
	mov r5, r2
	add r1, r7, #0x374
	mov r0, #0
	mov r2, #0x20
	mov r4, r3
	bl MIi_CpuClear16
	str r6, [r7, #0x378]
	str r5, [r7, #0x37c]
	ldr r1, =Boss6Platform__State_InitAttack
	str r4, [r7, #0x374]
	mov r0, #4
	str r0, [r7, #0x398]
	mov r0, r7
	str r1, [r7, #0x394]
	blx r1
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Starts circling from its own side of the boss.
NONMATCH_FUNC void Boss6Platform__State_InitCenter(Boss6Platform *work)
{
#ifdef NON_MATCHING
    work->isGlowing     = FALSE;
    work->angle         = work->type != 0 ? 0x8000 : 0;
    work->platformState = Boss6Platform__State_Center;
#else
    // clang-format off
	mov r2, #0
	str r2, [r0, #0x448]
	ldr r1, [r0, #0x39c]
	cmp r1, #0
	add r1, r0, #0x400
	movne r2, #0x8000
	strh r2, [r1, #0x3c]
	ldr r1, =Boss6Platform__State_Center
	str r1, [r0, #0x394]
	bx lr
// clang-format on
#endif
}

// Waits at its side of the boss, following it around while it rests.
NONMATCH_FUNC void Boss6Platform__State_Center(Boss6Platform *work)
{
#ifdef NON_MATCHING
    Boss6 *boss = work->stage->boss;
    if (boss->actionState == BOSS6_ACTION_IDLE)
    {
        work->basePosition   = *(VecFx32 *)boss->mtxBodyWeak.m[3];
        work->basePosition.y = BOSS6_CENTER_Z - work->basePosition.y;
        work->basePosition.z = 0;
    }

    VecFx32 target = work->basePosition;
    if (work->type != 0)
        target.x -= BOSS6_PLATFORM_CIRCLE_RADIUS;
    else
        target.x += BOSS6_PLATFORM_CIRCLE_RADIUS;

    fx32 *velocity = &work->gameWork.objWork.velocity.x;
    for (s32 i = 0; i < 3; i++)
    {
        velocity[i] = BossHelpers__Math__Func_20392BC(((fx32 *)&work->gameWork.objWork.position)[i], ((fx32 *)&target)[i], velocity[i], 0x28, 0x51, 0x1000, 0x6000);
    }

    Boss6Platform__Approach(&work->wobble.scale, FLOAT_TO_FX32(1.0), BOSS6_PLATFORM_FADE_STEP);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x18
	mov r10, r0
	ldr r0, [r10, #0x370]
	ldr r1, [r0, #0x370]
	ldr r0, [r1, #0x3c0]
	cmp r0, #1
	bne _0215A6DC
	add r0, r1, #0x58
	add r0, r0, #0x400
	add r3, r10, #0x430
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r10, #0x434]
	mov r0, #0
	rsb r1, r1, #0x1e000
	str r1, [r10, #0x434]
	str r0, [r10, #0x438]
_0215A6DC:
	add r0, r10, #0x430
	add r3, sp, #0xc
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r10, #0x39c]
	cmp r0, #0
	ldrne r0, [sp, #0xc]
	subne r0, r0, #0x64000
	strne r0, [sp, #0xc]
	bne _0215A710
	ldr r0, [sp, #0xc]
	add r0, r0, #0x64000
	str r0, [sp, #0xc]
_0215A710:
	add r8, sp, #0xc
	add r6, r10, #0x98
	add r7, r10, #0x44
	mov r9, #0
	mov r5, #0x51
	mov r4, #0x1000
	mov r11, #0x6000
_0215A72C:
	str r5, [sp]
	stmib sp, {r4, r11}
	ldr r0, [r7, r9, lsl #2]
	ldr r1, [r8, r9, lsl #2]
	ldr r2, [r6, r9, lsl #2]
	mov r3, #0x28
	bl BossHelpers__Math__Func_20392BC
	str r0, [r6, r9, lsl #2]
	add r9, r9, #1
	cmp r9, #3
	blt _0215A72C
	ldr r1, [r10, #0x3e4]
	cmp r1, #0x1000
	bge _0215A784
	rsb r0, r1, #0x1000
	cmp r0, #0xcc
	addgt r0, r1, #0xcc
	strgt r0, [r10, #0x3e4]
	movle r0, #0x1000
	add sp, sp, #0x18
	strle r0, [r10, #0x3e4]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_0215A784:
	addle sp, sp, #0x18
	ldmleia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	sub r0, r1, #0x1000
	cmp r0, #0xcc
	subgt r0, r1, #0xcc
	strgt r0, [r10, #0x3e4]
	movle r0, #0x1000
	strle r0, [r10, #0x3e4]
	add sp, sp, #0x18
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Where on the circle around the boss an angle falls.
NONMATCH_FUNC void Boss6Platform__GetCircleOffset(u16 angle, fx32 radius, VecFx32 *offset)
{
#ifdef NON_MATCHING
    offset->x = FX_Mul(CosFX(angle), radius);
    offset->y = FX_Mul(SinFX(angle), radius);
    offset->z = 0;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r4, r0, lsl #1
	add r0, r4, #1
	ldr r3, =FX_SinCosTable_
	mov ip, r0, lsl #1
	mov r0, r4, lsl #1
	ldrsh ip, [r3, ip]
	ldrsh r3, [r3, r0]
	mov r0, #0
	smull r4, lr, ip, r1
	adds r5, r4, #0x800
	smull ip, r1, r3, r1
	adc r4, lr, #0
	adds r3, ip, #0x800
	mov r5, r5, lsr #0xc
	orr r5, r5, r4, lsl #20
	adc r1, r1, #0
	mov r3, r3, lsr #0xc
	str r5, [r2]
	orr r3, r3, r1, lsl #20
	str r3, [r2, #4]
	str r0, [r2, #8]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Whether it is back near the side of the boss it belongs to.
NONMATCH_FUNC BOOL Boss6Platform__IsAtRestSide(Boss6Platform *work)
{
#ifdef NON_MATCHING
    s32 angle = work->type == 0 ? (s16)work->angle : (s16)(work->angle - 0x8000);

    return MATH_ABS(angle) <= BOSS6_PLATFORM_REST_ANGLE;
#else
    // clang-format off
	ldr r1, [r0, #0x39c]
	add r0, r0, #0x400
	cmp r1, #0
	ldreqsh r1, [r0, #0x3c]
	beq _0215A83C
	ldrh r0, [r0, #0x3c]
	sub r0, r0, #0x8000
	mov r0, r0, lsl #0x10
	mov r1, r0, asr #0x10
_0215A83C:
	ldr r0, =0x00000AAA
	cmp r1, #0
	rsblt r1, r1, #0
	cmp r1, r0
	movgt r0, #0
	movle r0, #1
	bx lr
// clang-format on
#endif
}

// Goes around the boss at the phase's speed, until it is told to stop and is back on its side.
NONMATCH_FUNC void Boss6Platform__CircleBoss(Boss6Platform *work, BOOL forwards)
{
#ifdef NON_MATCHING
    if (work->wantsIdle && Boss6Platform__IsAtRestSide(work))
    {
        Boss6Platform__Action_Center(work);
        return;
    }

    work->basePosition.x = BOSS6_CENTER_X;
    Boss6Stage *stage    = BOSS6_PLATFORM_STAGE_WORK();
    work->basePosition.y = -stage->groundHeight - BOSS6_PLATFORM_CIRCLE_HEIGHT;
    work->basePosition.z = 0;

    if (forwards)
        work->angle += Boss6Stage__GetPlatformRotateSpeed(work->stage);
    else
        work->angle -= Boss6Stage__GetPlatformRotateSpeed(work->stage);

    VecFx32 offset;
    VecFx32 target;
    Boss6Platform__GetCircleOffset(work->angle, BOSS6_PLATFORM_CIRCLE_RADIUS, &offset);
    VEC_Add(&offset, &work->basePosition, &target);

    if (!work->reachedTarget)
    {
        work->reachedTarget = TRUE;

        fx32 *velocity = &work->gameWork.objWork.velocity.x;
        for (s32 i = 0; i < 3; i++)
        {
            velocity[i] = BossHelpers__Math__Func_20392BC(((fx32 *)&work->gameWork.objWork.position)[i], ((fx32 *)&target)[i], velocity[i], 0x28, 0x199,
                                                          BOSS6_PLATFORM_ARRIVE, BOSS6_PLATFORM_ARRIVE);

            if (MATH_ABS(((fx32 *)&target)[i] - (((fx32 *)&work->gameWork.objWork.position)[i] + velocity[i])) > BOSS6_PLATFORM_ARRIVE)
                work->reachedTarget = FALSE;
        }
    }
    else
    {
        VEC_Subtract(&target, &work->gameWork.objWork.position, &work->gameWork.objWork.velocity);
    }

    Boss6Platform__Approach(&work->wobble.scale, 0, BOSS6_PLATFORM_FADE_STEP);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x24
	mov r10, r0
	ldr r2, [r10, #0x444]
	mov r4, r1
	cmp r2, #0
	beq _0215A894
	bl Boss6Platform__IsAtRestSide
	cmp r0, #0
	beq _0215A894
	mov r0, r10
	bl Boss6Platform__Action_Center
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
_0215A894:
	ldr r1, =0x00083FE0
	ldr r0, =Boss6Stage__Singleton
	str r1, [r10, #0x430]
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, [r0, #0x38c]
	ldr r0, =0xFFDF0080
	rsb r1, r1, #0
	add r0, r1, r0
	str r0, [r10, #0x434]
	mov r0, #0
	str r0, [r10, #0x438]
	cmp r4, #0
	ldr r0, [r10, #0x370]
	beq _0215A8E4
	bl Boss6Stage__GetPlatformRotateSpeed
	add r1, r10, #0x400
	ldrh r2, [r1, #0x3c]
	add r0, r2, r0
	b _0215A8F4
_0215A8E4:
	bl Boss6Stage__GetPlatformRotateSpeed
	add r1, r10, #0x400
	ldrh r2, [r1, #0x3c]
	sub r0, r2, r0
_0215A8F4:
	strh r0, [r1, #0x3c]
	add r0, r10, #0x400
	ldrh r0, [r0, #0x3c]
	add r2, sp, #0xc
	mov r1, #0x64000
	bl Boss6Platform__GetCircleOffset
	add r0, sp, #0xc
	add r2, sp, #0x18
	add r1, r10, #0x430
	bl VEC_Add
	ldr r0, [r10, #0x440]
	cmp r0, #0
	bne _0215A99C
	mov r0, #1
	mov r9, #0
	ldr r5, =0x00000199
	add r8, sp, #0x18
	str r0, [r10, #0x440]
	add r6, r10, #0x98
	add r7, r10, #0x44
	mov r11, r9
	mov r4, #0x2000
_0215A94C:
	str r5, [sp]
	str r4, [sp, #4]
	str r4, [sp, #8]
	ldr r0, [r7, r9, lsl #2]
	ldr r1, [r8, r9, lsl #2]
	ldr r2, [r6, r9, lsl #2]
	mov r3, #0x28
	bl BossHelpers__Math__Func_20392BC
	str r0, [r6, r9, lsl #2]
	ldr r1, [r7, r9, lsl #2]
	ldr r2, [r8, r9, lsl #2]
	add r0, r1, r0
	subs r0, r2, r0
	rsbmi r0, r0, #0
	cmp r0, #0x2000
	add r9, r9, #1
	strgt r11, [r10, #0x440]
	cmp r9, #3
	blt _0215A94C
	b _0215A9AC
_0215A99C:
	add r0, sp, #0x18
	add r1, r10, #0x44
	add r2, r10, #0x98
	bl VEC_Subtract
_0215A9AC:
	ldr r1, [r10, #0x3e4]
	cmp r1, #0
	bge _0215A9D8
	rsb r0, r1, #0
	cmp r0, #0xcc
	addgt r0, r1, #0xcc
	strgt r0, [r10, #0x3e4]
	movle r0, #0
	add sp, sp, #0x24
	strle r0, [r10, #0x3e4]
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
_0215A9D8:
	addle sp, sp, #0x24
	ldmleia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	cmp r1, #0xcc
	subgt r0, r1, #0xcc
	strgt r0, [r10, #0x3e4]
	movle r0, #0
	strle r0, [r10, #0x3e4]
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Starts flying to the circle.
NONMATCH_FUNC void Boss6Platform__State_InitAscend(Boss6Platform *work)
{
#ifdef NON_MATCHING
    work->isGlowing     = FALSE;
    work->reachedTarget = FALSE;
    work->platformState = Boss6Platform__State_Ascend;
#else
    // clang-format off
	mov r2, #0
	str r2, [r0, #0x448]
	ldr r1, =Boss6Platform__State_Ascend
	str r2, [r0, #0x440]
	str r1, [r0, #0x394]
	bx lr
// clang-format on
#endif
}

// Circles with a growing angle.
NONMATCH_FUNC void Boss6Platform__State_Ascend(Boss6Platform *work)
{
#ifdef NON_MATCHING
    Boss6Platform__CircleBoss(work, TRUE);
#else
    // clang-format off
	ldr ip, =Boss6Platform__CircleBoss
	mov r1, #1
	bx ip
// clang-format on
#endif
}

// Starts flying to the circle.
NONMATCH_FUNC void Boss6Platform__State_InitDescend(Boss6Platform *work)
{
#ifdef NON_MATCHING
    work->isGlowing     = FALSE;
    work->reachedTarget = FALSE;
    work->platformState = Boss6Platform__State_Descend;
#else
    // clang-format off
	mov r2, #0
	str r2, [r0, #0x448]
	ldr r1, =Boss6Platform__State_Descend
	str r2, [r0, #0x440]
	str r1, [r0, #0x394]
	bx lr
// clang-format on
#endif
}

// Circles with a shrinking angle.
NONMATCH_FUNC void Boss6Platform__State_Descend(Boss6Platform *work)
{
#ifdef NON_MATCHING
    Boss6Platform__CircleBoss(work, FALSE);
#else
    // clang-format off
	ldr ip, =Boss6Platform__CircleBoss
	mov r1, #0
	bx ip
// clang-format on
#endif
}

// Turns the model by the roll and yaw of the drop.
NONMATCH_FUNC void Boss6Platform__ApplyFollowRotation(Boss6Platform *work)
{
#ifdef NON_MATCHING
    MtxFx33 mtxZ;
    MtxFx33 mtxY;

    MTX_RotZ33(&mtxZ, SinFX(work->action.follow.roll), CosFX(work->action.follow.roll));
    MTX_RotY33(&mtxY, SinFX(work->action.follow.yaw), CosFX(work->action.follow.yaw));
    MTX_Concat33(&mtxY, &mtxZ, (MtxFx33 *)&work->aniPlatform.ani.work.rotation);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x48
	mov r5, r0
	add r4, r5, #0x374
	ldrh r1, [r4, #0xe]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	bl MTX_RotZ33_
	ldrh r1, [r4, #0x10]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0x24
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r4, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r4]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	add r0, sp, #0x24
	add r1, sp, #0
	add r2, r5, #0x470
	bl MTX_Concat33
	add sp, sp, #0x48
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Stops being solid to stand on while it turns over.
NONMATCH_FUNC void Boss6Platform__State_InitFollow(Boss6Platform *work)
{
#ifdef NON_MATCHING
    work->gameWork.collisionObject.work.parent = NULL;
    work->platformState                        = Boss6Platform__State_RiseAbove;
    work->platformState(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov r2, #0
	ldr r1, =Boss6Platform__State_RiseAbove
	str r2, [r0, #0x2d8]
	str r1, [r0, #0x394]
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Flies above the player, turning upside down.
NONMATCH_FUNC void Boss6Platform__State_RiseAbove(Boss6Platform *work)
{
#ifdef NON_MATCHING
    VecFx32 target;

    target.x = gPlayer->objWork.position.x;
    if (target.x < BOSS6_PLATFORM_LEFT_X)
        target.x = BOSS6_PLATFORM_LEFT_X;
    else if (target.x > BOSS6_PLATFORM_RIGHT_X)
        target.x = BOSS6_PLATFORM_RIGHT_X;

    Boss6Stage *stage = BOSS6_PLATFORM_STAGE_WORK();
    target.y          = -stage->groundHeight - BOSS6_PLATFORM_FOLLOW_HEIGHT;
    target.z          = gPlayer->objWork.position.z;

    fx32 *velocity = &work->gameWork.objWork.velocity.x;
    for (s32 i = 0; i < 3; i++)
    {
        velocity[i] = BossHelpers__Math__Func_20392BC(((fx32 *)&work->gameWork.objWork.position)[i], ((fx32 *)&target)[i], velocity[i], 0x4CC, 0x999, 0x4000, 0x5000);
    }

    work->action.follow.roll += BOSS6_PLATFORM_ROLL_STEP;
    if (work->action.follow.roll > 0x8000)
        work->action.follow.roll = 0x8000;
    Boss6Platform__ApplyFollowRotation(work);

    Boss6Platform__Approach(&work->wobble.scale, 0, BOSS6_PLATFORM_FADE_STEP);

    gPlayer->playerFlag &= ~PLAYER_FLAG_CHECK_WALL_CRUSH;
    gPlayer->playerFlag |= PLAYER_FLAG_DISABLE_OBJ_CRUSH_CHECK;

    if (work->gameWork.objWork.velocity.y == 0 && work->gameWork.objWork.velocity.z == 0 && work->action.follow.roll == 0x8000)
        work->platformState = Boss6Platform__State_StartFollow;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x18
	ldr r1, =gPlayer
	mov r10, r0
	ldr r0, [r1, #0]
	add r6, r10, #0x374
	ldr r1, [r0, #0x44]
	add r7, r10, #0x98
	str r1, [sp, #0xc]
	cmp r1, #0x20000
	add r8, r10, #0x44
	movlt r1, #0x20000
	blt _0215AB48
	ldr r0, =0x000E7FC0
	cmp r1, r0
	movgt r1, r0
_0215AB48:
	ldr r0, =Boss6Stage__Singleton
	str r1, [sp, #0xc]
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =gPlayer
	ldr r2, [r0, #0x38c]
	ldr r0, [r1, #0]
	rsb r1, r2, #0
	ldr r0, [r0, #0x4c]
	ldr r5, =0x00000999
	sub r1, r1, #0x78000
	str r1, [sp, #0x10]
	str r0, [sp, #0x14]
	mov r9, #0
	mov r11, #0x4000
	mov r4, r5, lsr #1
_0215AB88:
	stmia sp, {r5, r11}
	mov r0, #0x5000
	str r0, [sp, #8]
	add r1, sp, #0xc
	ldr r0, [r8, r9, lsl #2]
	ldr r1, [r1, r9, lsl #2]
	ldr r2, [r7, r9, lsl #2]
	mov r3, r4
	bl BossHelpers__Math__Func_20392BC
	str r0, [r7, r9, lsl #2]
	add r9, r9, #1
	cmp r9, #3
	blt _0215AB88
	ldrh r0, [r6, #0xe]
	add r0, r0, #0x16c
	strh r0, [r6, #0xe]
	ldrh r0, [r6, #0xe]
	cmp r0, #0x8000
	movhi r0, #0x8000
	strhih r0, [r6, #0xe]
	mov r0, r10
	bl Boss6Platform__ApplyFollowRotation
	ldr r1, [r10, #0x3e4]
	cmp r1, #0
	bge _0215AC08
	rsb r0, r1, #0
	cmp r0, #0xcc
	addgt r0, r1, #0xcc
	strgt r0, [r10, #0x3e4]
	movle r0, #0
	strle r0, [r10, #0x3e4]
	b _0215AC20
_0215AC08:
	ble _0215AC20
	cmp r1, #0xcc
	subgt r0, r1, #0xcc
	strgt r0, [r10, #0x3e4]
	movle r0, #0
	strle r0, [r10, #0x3e4]
_0215AC20:
	ldr r0, =gPlayer
	ldr r2, [r0, #0]
	ldr r1, [r2, #0x5d8]
	bic r1, r1, #0x800
	str r1, [r2, #0x5d8]
	ldr r1, [r0, #0]
	ldr r0, [r1, #0x5d8]
	orr r0, r0, #0x1000
	str r0, [r1, #0x5d8]
	ldr r0, [r7, #4]
	cmp r0, #0
	ldreq r0, [r7, #8]
	cmpeq r0, #0
	ldreqh r0, [r6, #0xe]
	cmpeq r0, #0x8000
	ldreq r0, =Boss6Platform__State_StartFollow
	streq r0, [r10, #0x394]
	add sp, sp, #0x18
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Becomes solid again, with its underside (now below) to the player.
NONMATCH_FUNC void Boss6Platform__State_StartFollow(Boss6Platform *work)
{
#ifdef NON_MATCHING
    work->gameWork.collisionObject.work.parent = &work->gameWork.objWork;
    work->gameWork.collisionObject.work.attr   = OBJ_COL_ATTR_NONE;
    work->gameWork.collisionObject.work.ofst_y = BOSS6_PLATFORM_COLLISION_Y;

    work->platformState = Boss6Platform__State_Follow;
    work->platformState(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov r2, #0
	str r0, [r0, #0x2d8]
	add r3, r0, #0x2d8
	strh r2, [r3, #0x22]
	sub r2, r2, #0x18
	ldr r1, =Boss6Platform__State_Follow
	strh r2, [r3, #0x1a]
	str r1, [r0, #0x394]
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Follows the player from above until the time is up, or it has been right over them long enough.
NONMATCH_FUNC void Boss6Platform__State_Follow(Boss6Platform *work)
{
#ifdef NON_MATCHING
    if (work->action.follow.timer < work->action.follow.config->maxFollowFrames)
        work->action.follow.timer++;

    fx32 x = gPlayer->objWork.position.x;
    if (x < BOSS6_PLATFORM_LEFT_X)
        x = BOSS6_PLATFORM_LEFT_X;
    else if (x > BOSS6_PLATFORM_RIGHT_X)
        x = BOSS6_PLATFORM_RIGHT_X;

    work->gameWork.objWork.velocity.x = BossHelpers__Math__Func_20392BC(work->gameWork.objWork.position.x, x, work->gameWork.objWork.velocity.x, 0x199, 0x199,
                                                                        0x2000, BOSS6_PLATFORM_OVER_DISTANCE);

    BOOL drop = FALSE;
    if (MATH_ABS(gPlayer->objWork.position.x - work->gameWork.objWork.position.x) < BOSS6_PLATFORM_OVER_DISTANCE)
        work->action.follow.followTimer++;
    else
        work->action.follow.followTimer = 0;

    if (work->action.follow.timer >= work->action.follow.config->maxFollowFrames)
    {
        if (work->action.follow.followTimer != 0)
            drop = TRUE;
        else if (work->action.follow.waitTimer++ > BOSS6_PLATFORM_WAIT_FRAMES)
            drop = TRUE;
    }
    else if (work->action.follow.timer >= work->action.follow.config->minFollowFrames)
    {
        if (work->action.follow.config->lockFrames < work->action.follow.followTimer)
            drop = TRUE;
    }

    if (drop)
        work->platformState = Boss6Platform__State_LockOn;

    gPlayer->playerFlag &= ~PLAYER_FLAG_CHECK_WALL_CRUSH;
    gPlayer->playerFlag |= PLAYER_FLAG_DISABLE_OBJ_CRUSH_CHECK;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r0, [r5, #0x374]
	add r4, r5, #0x374
	ldrh r1, [r4, #4]
	ldrh r0, [r0, #2]
	cmp r1, r0
	addlo r0, r1, #1
	strloh r0, [r4, #4]
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	ldr r1, [r0, #0x44]
	cmp r1, #0x20000
	movlt r1, #0x20000
	blt _0215ACFC
	ldr r0, =0x000E7FC0
	cmp r1, r0
	movgt r1, r0
_0215ACFC:
	ldr r3, =0x00000199
	mov r0, #0x2000
	str r3, [sp]
	str r0, [sp, #4]
	mov r0, #0x14000
	str r0, [sp, #8]
	ldr r0, [r5, #0x44]
	ldr r2, [r5, #0x98]
	bl BossHelpers__Math__Func_20392BC
	str r0, [r5, #0x98]
	ldr r0, =gPlayer
	ldr r1, [r5, #0x44]
	ldr r0, [r0, #0]
	mov r3, #0
	ldr r0, [r0, #0x44]
	subs r0, r0, r1
	rsbmi r0, r0, #0
	cmp r0, #0x14000
	ldrlth r0, [r4, #6]
	addlt r0, r0, #1
	movge r0, #0
	strh r0, [r4, #6]
	ldr r2, [r4, #0]
	ldrh r1, [r4, #4]
	ldrh r0, [r2, #2]
	cmp r1, r0
	blo _0215AD90
	ldrh r0, [r4, #6]
	cmp r0, #0
	movne r3, #1
	bne _0215ADAC
	ldrh r1, [r4, #0xc]
	add r0, r1, #1
	cmp r1, #0xb4
	strh r0, [r4, #0xc]
	movhi r3, #1
	b _0215ADAC
_0215AD90:
	ldrh r0, [r2, #0]
	cmp r1, r0
	blo _0215ADAC
	ldrh r1, [r2, #4]
	ldrh r0, [r4, #6]
	cmp r1, r0
	movlo r3, #1
_0215ADAC:
	cmp r3, #0
	ldrne r0, =Boss6Platform__State_LockOn
	strne r0, [r5, #0x394]
	ldr r0, =gPlayer
	ldr r2, [r0, #0]
	ldr r1, [r2, #0x5d8]
	bic r1, r1, #0x800
	str r1, [r2, #0x5d8]
	ldr r1, [r0, #0]
	ldr r0, [r1, #0x5d8]
	orr r0, r0, #0x1000
	str r0, [r1, #0x5d8]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Stops, lights up and swaps to the box that hurts.
NONMATCH_FUNC void Boss6Platform__State_LockOn(Boss6Platform *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->isGlowing = TRUE;

    PlaySfxEx(NULL, -1, -1, -1, 0, BOSS6_SFX_PLATFORM_LOCK);
    work->platformState = Boss6Platform__State_WindUp;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	mov r0, #0
	str r0, [r4, #0x98]
	ldr r1, [r4, #0x230]
	mov ip, #0x9a
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r2, [r4, #0x270]
	sub r1, ip, #0x9b
	orr r2, r2, #4
	str r2, [r4, #0x270]
	mov r2, #1
	str r2, [r4, #0x448]
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, ip}
	bl PlaySfxEx
	ldr r0, =Boss6Platform__State_WindUp
	str r0, [r4, #0x394]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Spins faster and faster before dropping.
NONMATCH_FUNC void Boss6Platform__State_WindUp(Boss6Platform *work)
{
#ifdef NON_MATCHING
    work->action.follow.windUpTimer++;

    s16 progress;
    if (work->action.follow.windUpTimer >= work->action.follow.config->windUpFrames)
    {
        work->platformState = Boss6Platform__State_StartDrop;
        progress            = FLOAT_TO_FX32(1.0);
    }
    else
    {
        progress = FX_Div(work->action.follow.windUpTimer << 12, work->action.follow.config->windUpFrames << 12);
    }

    work->action.follow.yawSpeed = FX_Mul(progress, BOSS6_PLATFORM_SPIN_SPEED) >> FX32_SHIFT;
    work->action.follow.yaw += work->action.follow.yawSpeed;
    Boss6Platform__ApplyFollowRotation(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	add r4, r5, #0x374
	ldrh r0, [r4, #8]
	add r0, r0, #1
	strh r0, [r4, #8]
	ldr r1, [r5, #0x374]
	ldrh r0, [r4, #8]
	ldrh r1, [r1, #6]
	cmp r0, r1
	ldrhs r0, =Boss6Platform__State_StartDrop
	movhs ip, #0x1000
	strhs r0, [r5, #0x394]
	bhs _0215AEA0
	mov r0, r0, lsl #0xc
	mov r1, r1, lsl #0xc
	bl FX_Div
	mov r0, r0, lsl #0x10
	mov ip, r0, asr #0x10
_0215AEA0:
	ldr r0, =0x01E93000
	mov r1, #0
	umull r3, r2, ip, r0
	mla r2, ip, r1, r2
	mov r1, ip, asr #0x1f
	adds r3, r3, #0x800
	mla r2, r1, r0, r2
	adc r0, r2, #0
	mov r1, r3, lsr #0xc
	orr r1, r1, r0, lsl #20
	mov r0, r1, asr #0xc
	strh r0, [r4, #0x12]
	ldrh r2, [r4, #0x10]
	ldrh r1, [r4, #0x12]
	mov r0, r5
	add r1, r2, r1
	strh r1, [r4, #0x10]
	bl Boss6Platform__ApplyFollowRotation
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Lets go.
NONMATCH_FUNC void Boss6Platform__State_StartDrop(Boss6Platform *work)
{
#ifdef NON_MATCHING
    work->gameWork.collisionObject.work.parent = NULL;
    work->gameWork.objWork.velocity.y          = work->action.follow.config->dropSpeed;

    work->platformState = Boss6Platform__State_Drop;
    work->platformState(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov r1, #0
	str r1, [r0, #0x2d8]
	ldr r2, [r0, #0x374]
	ldr r1, =Boss6Platform__State_Drop
	ldr r2, [r2, #8]
	str r2, [r0, #0x9c]
	str r1, [r0, #0x394]
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Falls until it hits the ground.
NONMATCH_FUNC void Boss6Platform__State_Drop(Boss6Platform *work)
{
#ifdef NON_MATCHING
    Boss6Stage *stage = BOSS6_PLATFORM_STAGE_WORK();
    if (work->gameWork.objWork.position.y > -stage->groundHeight - BOSS6_PLATFORM_FLOOR_HEIGHT)
    {
        stage                             = BOSS6_PLATFORM_STAGE_WORK();
        work->gameWork.objWork.position.y = -stage->groundHeight - BOSS6_PLATFORM_FLOOR_HEIGHT;
        work->gameWork.objWork.velocity.y = 0;
        work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
        work->action.follow.shakeTimer = BOSS6_PLATFORM_SHAKE_FRAMES;

        PlaySfxEx(work->sndHandle, -1, -1, -1, 0, BOSS6_SFX_PLATFORM_DROP);
        DisableSpatialVolume();
        ProcessSpatialVoiceClip(work->sndHandle, &work->gameWork.objWork.position);
        EnableSpatialVolume();

        work->platformState = Boss6Platform__State_Sink;
    }

    work->action.follow.yaw += work->action.follow.yawSpeed;
    Boss6Platform__ApplyFollowRotation(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	ldr r1, =Boss6Stage__Singleton
	mov r5, r0
	ldr r0, [r1, #0]
	add r4, r5, #0x374
	bl GetTaskWork_
	ldr r0, [r0, #0x38c]
	ldr r1, [r5, #0x48]
	rsb r0, r0, #0
	sub r0, r0, #0x5000
	cmp r1, r0
	ble _0215AFC8
	ldr r0, =Boss6Stage__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r0, [r0, #0x38c]
	mov r2, #0
	rsb r0, r0, #0
	sub r0, r0, #0x5000
	str r0, [r5, #0x48]
	str r2, [r5, #0x9c]
	ldr r1, [r5, #0x270]
	mov r0, #5
	bic r1, r1, #4
	str r1, [r5, #0x270]
	strh r0, [r4, #0xa]
	mov r0, #0x97
	sub r1, r0, #0x98
	str r2, [sp]
	str r0, [sp, #4]
	ldr r0, [r5, #0xa3c]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r5, #0xa3c]
	add r1, r5, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	ldr r0, =Boss6Platform__State_Sink
	str r0, [r5, #0x394]
_0215AFC8:
	ldrh r2, [r4, #0x10]
	ldrh r1, [r4, #0x12]
	mov r0, r5
	add r1, r2, r1
	strh r1, [r4, #0x10]
	bl Boss6Platform__ApplyFollowRotation
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Stays where it fell for a moment, then is carried back with the ground.
NONMATCH_FUNC void Boss6Platform__State_Sink(Boss6Platform *work)
{
#ifdef NON_MATCHING
    if (work->action.follow.shakeTimer != 0)
        work->action.follow.shakeTimer--;
    else
        work->gameWork.objWork.velocity.z = work->stage->chunkList.velocity.z;

    if (work->gameWork.objWork.position.z > BOSS6_PLATFORM_SINK_END_Z)
    {
        work->isGlowing     = FALSE;
        work->platformState = Boss6Platform__State_LeaveFollow;
    }

    work->action.follow.yaw += work->action.follow.yawSpeed;
    Boss6Platform__ApplyFollowRotation(work);
#else
    // clang-format off
	add r3, r0, #0x374
	ldrh r1, [r3, #0xa]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r3, #0xa]
	bne _0215B014
	ldr r1, [r0, #0x370]
	ldr r1, [r1, #0x3a4]
	str r1, [r0, #0xa0]
_0215B014:
	ldr r1, [r0, #0x4c]
	cmp r1, #0x12c000
	ble _0215B030
	mov r2, #0
	ldr r1, =Boss6Platform__State_LeaveFollow
	str r2, [r0, #0x448]
	str r1, [r0, #0x394]
_0215B030:
	ldrh r2, [r3, #0x10]
	ldrh r1, [r3, #0x12]
	ldr ip, =Boss6Platform__ApplyFollowRotation
	add r1, r2, r1
	strh r1, [r3, #0x10]
	bx ip
// clang-format on
#endif
}

// Turns the right way up again, off screen, and comes back behind the other platform.
NONMATCH_FUNC void Boss6Platform__State_LeaveFollow(Boss6Platform *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.objWork.velocity.y = 0;
    work->gameWork.objWork.velocity.z = 0;
    work->action.follow.yaw           = 0;
    work->action.follow.roll          = 0;
    Boss6Platform__ApplyFollowRotation(work);
    MTX_Identity33((MtxFx33 *)&work->aniPlatform.ani.work.rotation);

    work->gameWork.collisionObject.work.parent = &work->gameWork.objWork;
    work->gameWork.collisionObject.work.attr   = OBJ_COL_ATTR_TOP_SOLID;
    work->gameWork.collisionObject.work.ofst_y = 0;

    Boss6Platform__SetBehindPosition(work, Boss6Platform__GetOtherPlatform(work));
    work->platformState = Boss6Platform__State_FlyBack;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r4, r0
	mov r1, #0
	str r1, [r4, #0x98]
	str r1, [r4, #0x9c]
	str r1, [r4, #0xa0]
	add r2, r4, #0x374
	strh r1, [r2, #0x10]
	strh r1, [r2, #0xe]
	add r5, r4, #0x2d8
	bl Boss6Platform__ApplyFollowRotation
	add r0, r4, #0x470
	bl MTX_Identity33_
	str r4, [r4, #0x2d8]
	mov r1, #1
	strh r1, [r5, #0x22]
	mov r1, #0
	mov r0, r4
	strh r1, [r5, #0x1a]
	bl Boss6Platform__GetOtherPlatform
	mov r5, r0
	ldr r0, [r5, #0x398]
	cmp r0, #0
	cmpne r0, #1
	cmpne r0, #2
	bne _0215B118
	add r0, r5, #0x400
	ldrh r0, [r0, #0x3c]
	add r0, r0, #0x8000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #0x2000
	blo _0215B0E4
	cmp r0, #0x4000
	movlo r0, #0x2000
	blo _0215B0F4
_0215B0E4:
	cmp r0, #0x4000
	blo _0215B0F4
	cmp r0, #0x6000
	movlo r0, #0x6000
_0215B0F4:
	add r2, sp, #0
	mov r1, #0x190000
	bl Boss6Platform__GetCircleOffset
	add r0, sp, #0
	add r1, r5, #0x430
	add r2, r4, #0x44
	bl VEC_Add
	mov r0, #0
	str r0, [r4, #0x4c]
_0215B118:
	ldr r0, =Boss6Platform__State_FlyBack
	str r0, [r4, #0x394]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Flies back to join the other platform.
NONMATCH_FUNC void Boss6Platform__State_FlyBack(Boss6Platform *work)
{
#ifdef NON_MATCHING
    Boss6Platform__FlyBack(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x24
	mov r5, r0
	bl Boss6Platform__GetOtherPlatform
	mov r4, r0
	ldr r0, [r4, #0x398]
	cmp r0, #0
	cmpne r0, #1
	cmpne r0, #2
	bne _0215B190
	add r0, r4, #0x400
	ldrh r1, [r0, #0x3c]
	add r0, r5, #0x400
	add r2, sp, #0xc
	add r1, r1, #0x8000
	strh r1, [r0, #0x3c]
	ldrh r0, [r0, #0x3c]
	mov r1, #0x64000
	bl Boss6Platform__GetCircleOffset
	add r0, sp, #0xc
	add r2, sp, #0x18
	add r1, r4, #0x430
	bl VEC_Add
	mov r0, #0
	str r0, [sp, #0x20]
_0215B190:
	ldr r1, =0x00000199
	mov r0, #0x6000
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #0x14000
	str r0, [sp, #8]
	ldr r0, [r5, #0x44]
	ldr r1, [sp, #0x18]
	ldr r2, [r5, #0x98]
	mov r3, #0xcc
	bl BossHelpers__Math__Func_20392BC
	str r0, [r5, #0x98]
	ldr r1, =0x00000199
	mov r0, #0x6000
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #0x14000
	str r0, [sp, #8]
	ldr r0, [r5, #0x48]
	ldr r1, [sp, #0x1c]
	ldr r2, [r5, #0x9c]
	mov r3, #0xcc
	bl BossHelpers__Math__Func_20392BC
	str r0, [r5, #0x9c]
	ldr r3, [sp, #0x18]
	ldr r2, [r5, #0x44]
	ldr r1, [sp, #0x1c]
	subs r2, r3, r2
	ldr r0, [r5, #0x48]
	rsbmi r2, r2, #0
	cmp r2, #0x14000
	addge sp, sp, #0x24
	sub r0, r1, r0
	ldmgeia sp!, {r4, r5, pc}
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r0, #0x14000
	addge sp, sp, #0x24
	ldmgeia sp!, {r4, r5, pc}
	ldr r0, [r4, #0x398]
	cmp r0, #0
	beq _0215B250
	cmp r0, #1
	beq _0215B260
	cmp r0, #2
	beq _0215B270
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, pc}
_0215B250:
	mov r0, r5
	bl Boss6Platform__Action_Center
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, pc}
_0215B260:
	mov r0, r5
	bl Boss6Platform__Action_Ascend
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, pc}
_0215B270:
	mov r0, r5
	bl Boss6Platform__Action_Descend
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Turns the model by the roll and yaw of the charge.
NONMATCH_FUNC void Boss6Platform__ApplyAttackRotation(Boss6Platform *work)
{
#ifdef NON_MATCHING
    MtxFx33 mtxZ;
    MtxFx33 mtxY;

    MTX_RotZ33(&mtxZ, SinFX((u16)work->action.attack.roll), CosFX((u16)work->action.attack.roll));
    MTX_RotY33(&mtxY, SinFX(work->action.attack.yaw), CosFX(work->action.attack.yaw));
    MTX_Concat33(&mtxY, &mtxZ, (MtxFx33 *)&work->aniPlatform.ani.work.rotation);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x48
	mov r5, r0
	add r4, r5, #0x374
	ldrh r1, [r4, #0x18]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	bl MTX_RotZ33_
	ldrh r1, [r4, #0x1c]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0x24
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r4, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r4]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	add r0, sp, #0x24
	add r1, sp, #0
	add r2, r5, #0x470
	bl MTX_Concat33
	add sp, sp, #0x48
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Stops being solid to stand on.
NONMATCH_FUNC void Boss6Platform__State_InitAttack(Boss6Platform *work)
{
#ifdef NON_MATCHING
    work->gameWork.collisionObject.work.parent = NULL;
    work->platformState                        = Boss6Platform__State_StartAttack;
#else
    // clang-format off
	mov r2, #0
	ldr r1, =Boss6Platform__State_StartAttack
	str r2, [r0, #0x2d8]
	str r1, [r0, #0x394]
	bx lr
// clang-format on
#endif
}

// Picks the side and height to charge from.
NONMATCH_FUNC void Boss6Platform__State_StartAttack(Boss6Platform *work)
{
#ifdef NON_MATCHING
    work->action.attack.target.z = 0;

    if (work->action.attack.fromRight)
    {
        work->action.attack.target.x   = BOSS6_PLATFORM_ATTACK_RIGHT_X;
        work->action.attack.targetRoll = 0x4000;
        work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
    }
    else
    {
        work->action.attack.target.x   = BOSS6_PLATFORM_ATTACK_LEFT_X;
        work->action.attack.targetRoll = 0xC000;
        work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
    }

    if (work->action.attack.low)
    {
        Boss6Stage *stage            = BOSS6_PLATFORM_STAGE_WORK();
        work->action.attack.target.y = -stage->groundHeight - BOSS6_PLATFORM_ATTACK_LOW_Y;
    }
    else
    {
        Boss6Stage *stage            = BOSS6_PLATFORM_STAGE_WORK();
        work->action.attack.target.y = -stage->groundHeight - BOSS6_PLATFORM_ATTACK_HIGH_Y;
    }

    work->platformState = Boss6Platform__State_AimAttack;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	add r4, r5, #0x374
	mov r0, #0
	str r0, [r4, #0x14]
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _0215B35C
	ldr r1, =0x000DFFC0
	mov r0, #0x4000
	str r1, [r4, #0xc]
	strh r0, [r4, #0x1a]
	ldr r0, [r5, #0x20]
	bic r0, r0, #1
	b _0215B374
_0215B35C:
	mov r0, #0x28000
	str r0, [r4, #0xc]
	mov r0, #0xc000
	strh r0, [r4, #0x1a]
	ldr r0, [r5, #0x20]
	orr r0, r0, #1
_0215B374:
	str r0, [r5, #0x20]
	ldr r0, [r4, #8]
	cmp r0, #0
	beq _0215B3A0
	ldr r0, =Boss6Stage__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r0, [r0, #0x38c]
	rsb r0, r0, #0
	sub r0, r0, #0x50000
	b _0215B3B8
_0215B3A0:
	ldr r0, =Boss6Stage__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r0, [r0, #0x38c]
	rsb r0, r0, #0
	sub r0, r0, #0x28000
_0215B3B8:
	str r0, [r4, #0x10]
	ldr r0, =Boss6Platform__State_AimAttack
	str r0, [r5, #0x394]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Flies to where the charge starts, standing on its edge.
NONMATCH_FUNC void Boss6Platform__State_AimAttack(Boss6Platform *work)
{
#ifdef NON_MATCHING
    fx32 *velocity = &work->gameWork.objWork.velocity.x;
    for (s32 i = 0; i < 3; i++)
    {
        velocity[i] = BossHelpers__Math__Func_20392BC(((fx32 *)&work->gameWork.objWork.position)[i], ((fx32 *)&work->action.attack.target)[i], velocity[i], 0x4CC, 0x999,
                                                      0x4000, 0x5000);
    }

    s32 roll   = work->action.attack.roll;
    s32 target = work->action.attack.targetRoll;
    if (roll < target)
    {
        if (target - roll <= BOSS6_PLATFORM_ROLL_STEP)
            roll = target;
        else
            roll = (s16)(roll + BOSS6_PLATFORM_ROLL_STEP);
    }
    else if (roll > target)
    {
        if (roll - target <= BOSS6_PLATFORM_ROLL_STEP)
            roll = target;
        else
            roll = (s16)(roll - BOSS6_PLATFORM_ROLL_STEP);
    }
    work->action.attack.roll = roll;
    Boss6Platform__ApplyAttackRotation(work);

    Boss6Platform__Approach(&work->wobble.scale, 0, BOSS6_PLATFORM_FADE_STEP);

    if (work->gameWork.objWork.velocity.x != 0 || work->gameWork.objWork.velocity.y != 0 || work->gameWork.objWork.velocity.z != 0)
        return;

    if ((u16)work->action.attack.targetRoll != (u16)work->action.attack.roll)
        return;

    work->gameWork.objWork.userTimer = 0;
    work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->isGlowing = TRUE;

    PlaySfxEx(work->sndHandle, -1, -1, -1, 0, BOSS6_SFX_PLATFORM_LOCK);
    DisableSpatialVolume();
    ProcessSpatialVoiceClip(work->sndHandle, &work->gameWork.objWork.position);
    EnableSpatialVolume();

    work->platformState = Boss6Platform__State_SpinUp;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0xc
	mov r10, r0
	ldr r11, =0x00000999
	add r5, r10, #0x374
	add r6, r10, #0x98
	add r7, r10, #0x44
	add r8, r5, #0xc
	mov r9, #0
	mov r4, r11, lsr #1
_0215B3FC:
	str r11, [sp]
	mov r0, #0x4000
	str r0, [sp, #4]
	mov r0, #0x5000
	str r0, [sp, #8]
	ldr r0, [r7, r9, lsl #2]
	ldr r1, [r8, r9, lsl #2]
	ldr r2, [r6, r9, lsl #2]
	mov r3, r4
	bl BossHelpers__Math__Func_20392BC
	str r0, [r6, r9, lsl #2]
	add r9, r9, #1
	cmp r9, #3
	blt _0215B3FC
	ldrsh r2, [r5, #0x18]
	ldrsh r1, [r5, #0x1a]
	cmp r2, r1
	bge _0215B464
	sub r0, r1, r2
	cmp r0, #0x16c
	movle r2, r1
	ble _0215B484
	add r0, r2, #0x16c
	mov r0, r0, lsl #0x10
	mov r2, r0, asr #0x10
	b _0215B484
_0215B464:
	ble _0215B484
	sub r0, r2, r1
	cmp r0, #0x16c
	movle r2, r1
	ble _0215B484
	sub r0, r2, #0x16c
	mov r0, r0, lsl #0x10
	mov r2, r0, asr #0x10
_0215B484:
	mov r0, r10
	strh r2, [r5, #0x18]
	bl Boss6Platform__ApplyAttackRotation
	ldr r1, [r10, #0x3e4]
	cmp r1, #0
	bge _0215B4B8
	rsb r0, r1, #0
	cmp r0, #0xcc
	addgt r0, r1, #0xcc
	strgt r0, [r10, #0x3e4]
	movle r0, #0
	strle r0, [r10, #0x3e4]
	b _0215B4D0
_0215B4B8:
	ble _0215B4D0
	cmp r1, #0xcc
	subgt r0, r1, #0xcc
	strgt r0, [r10, #0x3e4]
	movle r0, #0
	strle r0, [r10, #0x3e4]
_0215B4D0:
	ldr r0, [r6, #0]
	cmp r0, #0
	ldreq r0, [r6, #4]
	cmpeq r0, #0
	ldreq r0, [r6, #8]
	cmpeq r0, #0
	ldreqh r1, [r5, #0x1a]
	ldreqh r0, [r5, #0x18]
	cmpeq r1, r0
	addne sp, sp, #0xc
	ldmneia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r3, #0
	str r3, [r10, #0x2c]
	ldr r1, [r10, #0x230]
	mov r0, #0x9a
	bic r1, r1, #4
	str r1, [r10, #0x230]
	ldr r2, [r10, #0x2b0]
	sub r1, r0, #0x9b
	orr r2, r2, #4
	str r2, [r10, #0x2b0]
	mov r2, #1
	str r2, [r10, #0x448]
	str r3, [sp]
	str r0, [sp, #4]
	ldr r0, [r10, #0xa3c]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, [r10, #0xa3c]
	add r1, r10, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	ldr r0, =Boss6Platform__State_SpinUp
	str r0, [r10, #0x394]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Spins faster and faster before charging.
NONMATCH_FUNC void Boss6Platform__State_SpinUp(Boss6Platform *work)
{
#ifdef NON_MATCHING
    s32 timer = work->gameWork.objWork.userTimer;

    s16 progress;
    if (timer + 1 >= work->action.attack.config->spinUpFrames)
    {
        work->platformState = Boss6Platform__State_StartCharge;
        progress            = FLOAT_TO_FX32(1.0);
    }
    else
    {
        progress = FX_Div((timer + 1) << 12, work->action.attack.config->spinUpFrames << 12);
    }

    work->gameWork.objWork.userTimer = timer + 1;
    work->action.attack.yawSpeed     = FX_Mul(progress, BOSS6_PLATFORM_SPIN_SPEED) >> FX32_SHIFT;
    work->action.attack.yaw += work->action.attack.yawSpeed;
    Boss6Platform__ApplyAttackRotation(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r0, [r6, #0x374]
	ldr r5, [r6, #0x2c]
	ldrh r1, [r0, #0]
	add r0, r5, #1
	add r4, r6, #0x374
	cmp r0, r1
	ldrge r0, =Boss6Platform__State_StartCharge
	movge ip, #0x1000
	strge r0, [r6, #0x394]
	bge _0215B5B4
	mov r0, r0, lsl #0xc
	mov r1, r1, lsl #0xc
	bl FX_Div
	mov r0, r0, lsl #0x10
	mov ip, r0, asr #0x10
_0215B5B4:
	ldr r0, =0x01E93000
	mov r1, #0
	umull r3, r2, ip, r0
	mla r2, ip, r1, r2
	mov r1, ip, asr #0x1f
	adds r3, r3, #0x800
	mla r2, r1, r0, r2
	add r5, r5, #1
	adc r0, r2, #0
	mov r1, r3, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r5, [r6, #0x2c]
	mov r0, r1, asr #0xc
	strh r0, [r4, #0x1e]
	ldrh r2, [r4, #0x1c]
	ldrh r1, [r4, #0x1e]
	mov r0, r6
	add r1, r2, r1
	strh r1, [r4, #0x1c]
	bl Boss6Platform__ApplyAttackRotation
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Sets off towards the other side.
NONMATCH_FUNC void Boss6Platform__State_StartCharge(Boss6Platform *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = work->action.attack.fromRight ? -work->action.attack.config->speed : work->action.attack.config->speed;

    work->platformState = Boss6Platform__State_Charge;
    work->platformState(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x378]
	cmp r1, #0
	ldr r1, [r0, #0x374]
	ldrne r1, [r1, #4]
	rsbne r1, r1, #0
	ldreq r1, [r1, #4]
	str r1, [r0, #0x98]
	ldr r1, =Boss6Platform__State_Charge
	str r1, [r0, #0x394]
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Charges until it is well past the other side.
NONMATCH_FUNC void Boss6Platform__State_Charge(Boss6Platform *work)
{
#ifdef NON_MATCHING
    BOOL done = FALSE;

    if (work->action.attack.fromRight)
    {
        if (work->gameWork.objWork.position.x < work->action.attack.target.x - BOSS6_PLATFORM_CHARGE_LENGTH)
            done = TRUE;
    }
    else
    {
        if (work->gameWork.objWork.position.x > work->action.attack.target.x + BOSS6_PLATFORM_CHARGE_LENGTH)
            done = TRUE;
    }

    if (done)
    {
        work->isGlowing     = FALSE;
        work->platformState = Boss6Platform__State_LeaveAttack;
    }

    work->action.attack.yaw += work->action.attack.yawSpeed;
    Boss6Platform__ApplyAttackRotation(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	add r1, r0, #0x374
	ldr r2, [r1, #4]
	mov ip, #0
	cmp r2, #0
	ldr r2, [r1, #0xc]
	ldr r3, [r0, #0x44]
	beq _0215B674
	sub r2, r2, #0x12c000
	cmp r3, r2
	movlt ip, #1
	b _0215B680
_0215B674:
	add r2, r2, #0x12c000
	cmp r3, r2
	movgt ip, #1
_0215B680:
	cmp ip, #0
	beq _0215B698
	mov r3, #0
	ldr r2, =Boss6Platform__State_LeaveAttack
	str r3, [r0, #0x448]
	str r2, [r0, #0x394]
_0215B698:
	ldrh r3, [r1, #0x1c]
	ldrh r2, [r1, #0x1e]
	add r2, r3, r2
	strh r2, [r1, #0x1c]
	bl Boss6Platform__ApplyAttackRotation
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Stands flat again, off screen, and comes back behind the other platform.
NONMATCH_FUNC void Boss6Platform__State_LeaveAttack(Boss6Platform *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.objWork.velocity.y = 0;
    work->gameWork.objWork.velocity.z = 0;
    MTX_Identity33((MtxFx33 *)&work->aniPlatform.ani.work.rotation);

    work->gameWork.collisionObject.work.parent = &work->gameWork.objWork;
    work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

    Boss6Platform__SetBehindPosition(work, Boss6Platform__GetOtherPlatform(work));
    work->platformState = Boss6Platform__State_FlyBackFromAttack;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r4, r0
	mov r0, #0
	str r0, [r4, #0x98]
	str r0, [r4, #0x9c]
	str r0, [r4, #0xa0]
	add r0, r4, #0x470
	bl MTX_Identity33_
	str r4, [r4, #0x2d8]
	ldr r1, [r4, #0x2b0]
	mov r0, r4
	bic r1, r1, #4
	str r1, [r4, #0x2b0]
	bl Boss6Platform__GetOtherPlatform
	mov r5, r0
	ldr r0, [r5, #0x398]
	cmp r0, #0
	cmpne r0, #1
	cmpne r0, #2
	bne _0215B764
	add r0, r5, #0x400
	ldrh r0, [r0, #0x3c]
	add r0, r0, #0x8000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #0x2000
	blo _0215B730
	cmp r0, #0x4000
	movlo r0, #0x2000
	blo _0215B740
_0215B730:
	cmp r0, #0x4000
	blo _0215B740
	cmp r0, #0x6000
	movlo r0, #0x6000
_0215B740:
	add r2, sp, #0
	mov r1, #0x190000
	bl Boss6Platform__GetCircleOffset
	add r0, sp, #0
	add r1, r5, #0x430
	add r2, r4, #0x44
	bl VEC_Add
	mov r0, #0
	str r0, [r4, #0x4c]
_0215B764:
	ldr r0, =Boss6Platform__State_FlyBackFromAttack
	str r0, [r4, #0x394]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Flies back to join the other platform.
NONMATCH_FUNC void Boss6Platform__State_FlyBackFromAttack(Boss6Platform *work)
{
#ifdef NON_MATCHING
    Boss6Platform__FlyBack(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x24
	mov r5, r0
	bl Boss6Platform__GetOtherPlatform
	mov r4, r0
	ldr r0, [r4, #0x398]
	cmp r0, #0
	cmpne r0, #1
	cmpne r0, #2
	bne _0215B7DC
	add r0, r4, #0x400
	ldrh r1, [r0, #0x3c]
	add r0, r5, #0x400
	add r2, sp, #0xc
	add r1, r1, #0x8000
	strh r1, [r0, #0x3c]
	ldrh r0, [r0, #0x3c]
	mov r1, #0x64000
	bl Boss6Platform__GetCircleOffset
	add r0, sp, #0xc
	add r2, sp, #0x18
	add r1, r4, #0x430
	bl VEC_Add
	mov r0, #0
	str r0, [sp, #0x20]
_0215B7DC:
	ldr r1, =0x00000199
	mov r0, #0x6000
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #0x14000
	str r0, [sp, #8]
	ldr r0, [r5, #0x44]
	ldr r1, [sp, #0x18]
	ldr r2, [r5, #0x98]
	mov r3, #0xcc
	bl BossHelpers__Math__Func_20392BC
	str r0, [r5, #0x98]
	ldr r1, =0x00000199
	mov r0, #0x6000
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #0x14000
	str r0, [sp, #8]
	ldr r0, [r5, #0x48]
	ldr r1, [sp, #0x1c]
	ldr r2, [r5, #0x9c]
	mov r3, #0xcc
	bl BossHelpers__Math__Func_20392BC
	str r0, [r5, #0x9c]
	ldr r3, [sp, #0x18]
	ldr r2, [r5, #0x44]
	ldr r1, [sp, #0x1c]
	subs r2, r3, r2
	ldr r0, [r5, #0x48]
	rsbmi r2, r2, #0
	cmp r2, #0x14000
	addge sp, sp, #0x24
	sub r0, r1, r0
	ldmgeia sp!, {r4, r5, pc}
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r0, #0x14000
	addge sp, sp, #0x24
	ldmgeia sp!, {r4, r5, pc}
	ldr r0, [r4, #0x398]
	cmp r0, #0
	beq _0215B89C
	cmp r0, #1
	beq _0215B8AC
	cmp r0, #2
	beq _0215B8BC
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, pc}
_0215B89C:
	mov r0, r5
	bl Boss6Platform__Action_Center
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, pc}
_0215B8AC:
	mov r0, r5
	bl Boss6Platform__Action_Ascend
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, pc}
_0215B8BC:
	mov r0, r5
	bl Boss6Platform__Action_Descend
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}
