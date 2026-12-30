#include <stage/boss/boss7.h>
#include <stage/boss/bossPlayerHelpers.h>
#include <game/audio/audioSystem.h>
#include <game/audio/spatialAudio.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSS7_SAW_Z            0x20000
#define BOSS7_SAW_SPEED        0x7000
#define BOSS7_SAW_SCALE        0x2D0AD // full size of the model
#define BOSS7_SAW_SCALE_STEP   0x4000
#define BOSS7_SAW_WARN_FRAMES  0x3C
#define BOSS7_SAW_SPIN_SPEED   0x4FA
#define BOSS7_SAW_WALL_RIGHT   0x2C0000 // the far wall of the arena; the near one is at 0

#define BOSS7_SFX_SAW          0xED

// --------------------
// FUNCTION DECLS
// --------------------


void Boss7Saw__State_Active(Boss7Saw *work);
void Boss7Saw__Destructor(Task *task);
void Boss7Saw__Draw(void);
void Boss7Saw__Collide(void);
void Boss7Saw__Action_Launch(Boss7Saw *work, fx32 x, fx32 y);
void Boss7Saw__State_Init(Boss7Saw *work);
void Boss7Saw__State_Grow(Boss7Saw *work);
void Boss7Saw__State_InitWarn(Boss7Saw *work);
void Boss7Saw__State_Warn(Boss7Saw *work);
void Boss7Saw__State_StartRoll(Boss7Saw *work);
void Boss7Saw__State_Roll(Boss7Saw *work);
void Boss7Saw__State_InitShrink(Boss7Saw *work);
void Boss7Saw__State_Shrink(Boss7Saw *work);

// --------------------
// FUNCTIONS
// --------------------

// Each frame: spins the blade, runs its current step and places its sound.
NONMATCH_FUNC void Boss7Saw__State_Active(Boss7Saw *work)
{
#ifdef NON_MATCHING
    work->spin += work->spinSpeed;

    if (work->state != NULL)
        work->state(work);

    ProcessSpatialSfx(work->gameWork.objWork.sequencePlayerPtr, &work->gameWork.objWork.position);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	ldrh r3, [r1, #0x80]
	ldrh r2, [r1, #0x82]
	add r2, r3, r2
	strh r2, [r1, #0x80]
	ldr r1, [r4, #0x368]
	cmp r1, #0
	beq _02160558
	blx r1
_02160558:
	ldr r0, [r4, #0x138]
	add r1, r4, #0x44
	bl ProcessSpatialSfx
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Releases the saw's model.
NONMATCH_FUNC void Boss7Saw__Destructor(Task *task)
{
#ifdef NON_MATCHING
    Boss7Saw *work = TaskGetWork(task, Boss7Saw);

    AnimatorMDL__Release(&work->aniSaw);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl GetTaskWork_
	add r0, r0, #0x394
	bl AnimatorMDL__Release
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Draws the blade at its depth, turned by its spin and grown to its size.
NONMATCH_FUNC void Boss7Saw__Draw(void)
{
#ifdef NON_MATCHING
    Boss7Saw *work = TaskGetWorkCurrent(Boss7Saw);

    if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW) != 0)
        return;

    work->aniSaw.work.translation   = work->gameWork.objWork.position;
    work->aniSaw.work.translation.y = -work->aniSaw.work.translation.y;
    work->aniSaw.work.translation.z = work->z;

    MTX_RotZ33((MtxFx33 *)&work->aniSaw.work.rotation, SinFX(work->spin), CosFX(work->spin));

    fx32 scale               = work->scale;
    work->aniSaw.work.scale.x = scale;
    work->aniSaw.work.scale.y = scale;
    work->aniSaw.work.scale.z = scale;

    AnimatorMDL__ProcessAnimation(&work->aniSaw);
    AnimatorMDL__Draw(&work->aniSaw);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x20]
	tst r0, #0x20
	ldmneia sp!, {r4, pc}
	add r0, r4, #0x44
	add r3, r4, #0x3dc
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r4, #0x3e0]
	add r0, r4, #0x300
	rsb r1, r1, #0
	str r1, [r4, #0x3e0]
	ldr r1, [r4, #0x384]
	ldr r3, =FX_SinCosTable_
	str r1, [r4, #0x3e4]
	ldrh r1, [r0, #0x80]
	add r0, r4, #0x3b8
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	bl MTX_RotZ33_
	ldr r1, [r4, #0x390]
	add r0, r4, #0x394
	str r1, [r4, #0x3ac]
	str r1, [r4, #0x3b0]
	str r1, [r4, #0x3b4]
	bl AnimatorMDL__ProcessAnimation
	add r0, r4, #0x394
	bl AnimatorMDL__Draw
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Checks the blade's box against the player while it rolls.
NONMATCH_FUNC void Boss7Saw__Collide(void)
{
#ifdef NON_MATCHING
    Boss7Saw *work = TaskGetWorkCurrent(Boss7Saw);

    if ((work->gameWork.objWork.flag & (STAGE_TASK_FLAG_DESTROYED | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME)) != 0)
        return;

    if ((work->gameWork.objWork.flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) != 0)
        return;

    if ((work->gameWork.colliders[1].flag & OBS_RECT_WORK_FLAG_ENABLED) == 0)
        return;

    BossHelpers__Collision__HandleColliderSimple(&work->gameWork.colliders[1], work->gameWork.objWork.position.x, work->gameWork.objWork.position.y,
                                                 work->gameWork.objWork.position.z);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl GetCurrentTaskWork_
	ldr r1, [r0, #0x18]
	tst r1, #0xc
	ldmneia sp!, {r3, pc}
	tst r1, #2
	ldmneia sp!, {r3, pc}
	ldr r1, [r0, #0x270]
	tst r1, #4
	ldmeqia sp!, {r3, pc}
	ldr r1, [r0, #0x44]
	ldr r2, [r0, #0x48]
	ldr r3, [r0, #0x4c]
	add r0, r0, #0x258
	bl BossHelpers__Collision__HandleColliderSimple
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Sends a saw out from the given place.
NONMATCH_FUNC void Boss7Saw__Action_Launch(Boss7Saw *work, fx32 x, fx32 y)
{
#ifdef NON_MATCHING
    work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->stopRequest                 = FALSE;
    work->finished                    = FALSE;
    work->bounceCount                 = 0;
    work->speed                       = 0;
    work->scale                       = 0;
    work->gameWork.objWork.groundVel  = 0;
    work->gameWork.objWork.position.x = x;
    work->gameWork.objWork.position.y = y;

    work->state = Boss7Saw__State_Init;
#else
    // clang-format off
	ldr ip, [r0, #0x270]
	mov r3, #0
	bic ip, ip, #4
	str ip, [r0, #0x270]
	str r3, [r0, #0x370]
	str r3, [r0, #0x374]
	str r3, [r0, #0x37c]
	str r3, [r0, #0x388]
	str r3, [r0, #0x390]
	str r3, [r0, #0xc8]
	str r1, [r0, #0x44]
	ldr r1, =Boss7Saw__State_Init
	str r2, [r0, #0x48]
	str r1, [r0, #0x368]
	bx lr
// clang-format on
#endif
}

// Starts from nothing, set to roll to its side.
NONMATCH_FUNC void Boss7Saw__State_Init(Boss7Saw *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    work->spinSpeed                   = 0;
    work->scale                       = 0;
    work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

    switch (work->type)
    {
        case 0:
            work->z          = BOSS7_SAW_Z;
            work->startSpeed = -BOSS7_SAW_SPEED;
            break;

        case 1:
            work->z          = BOSS7_SAW_Z;
            work->startSpeed = BOSS7_SAW_SPEED;
            break;
    }

    work->state = Boss7Saw__State_Grow;
#else
    // clang-format off
	mov r2, #0
	str r2, [r0, #0x98]
	add r1, r0, #0x300
	strh r2, [r1, #0x82]
	str r2, [r0, #0x390]
	ldr r1, [r0, #0x270]
	bic r1, r1, #4
	str r1, [r0, #0x270]
	ldr r1, [r0, #0x36c]
	cmp r1, #0
	beq _021606D8
	cmp r1, #1
	bne _021606E8
	mov r1, #0x20000
	str r1, [r0, #0x384]
	mov r1, #0x7000
	str r1, [r0, #0x38c]
	b _021606E8
_021606D8:
	mov r1, #0x20000
	str r1, [r0, #0x384]
	sub r1, r1, #0x27000
	str r1, [r0, #0x38c]
_021606E8:
	ldr r1, =Boss7Saw__State_Grow
	str r1, [r0, #0x368]
	bx lr
// clang-format on
#endif
}

// Grows to full size.
NONMATCH_FUNC void Boss7Saw__State_Grow(Boss7Saw *work)
{
#ifdef NON_MATCHING
    work->scale += BOSS7_SAW_SCALE_STEP;
    if (work->scale >= BOSS7_SAW_SCALE)
    {
        work->scale = BOSS7_SAW_SCALE;
        work->state = Boss7Saw__State_InitWarn;
    }
#else
    // clang-format off
	ldr r1, [r0, #0x390]
	ldr r2, =0x0002D0AD
	add r1, r1, #0x4000
	str r1, [r0, #0x390]
	cmp r1, r2
	ldrge r1, =Boss7Saw__State_InitWarn
	strge r2, [r0, #0x390]
	strge r1, [r0, #0x368]
	bx lr
// clang-format on
#endif
}

// Waits a moment before setting off.
NONMATCH_FUNC void Boss7Saw__State_InitWarn(Boss7Saw *work)
{
#ifdef NON_MATCHING
    work->timer = BOSS7_SAW_WARN_FRAMES;
    work->state = Boss7Saw__State_Warn;
#else
    // clang-format off
	mov r2, #0x3c
	ldr r1, =Boss7Saw__State_Warn
	str r2, [r0, #0x378]
	str r1, [r0, #0x368]
	bx lr
// clang-format on
#endif
}

// Waits, still.
NONMATCH_FUNC void Boss7Saw__State_Warn(Boss7Saw *work)
{
#ifdef NON_MATCHING
    if (work->timer != 0)
        work->timer--;
    else
        work->state = Boss7Saw__State_StartRoll;
#else
    // clang-format off
	ldr r1, [r0, #0x378]
	cmp r1, #0
	subne r1, r1, #1
	strne r1, [r0, #0x378]
	ldreq r1, =Boss7Saw__State_StartRoll
	streq r1, [r0, #0x368]
	bx lr
// clang-format on
#endif
}

// Starts spinning and rolling.
NONMATCH_FUNC void Boss7Saw__State_StartRoll(Boss7Saw *work)
{
#ifdef NON_MATCHING
    work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->speed                      = work->startSpeed;
    work->gameWork.objWork.groundVel = 0;
    work->spinSpeed                  = BOSS7_SAW_SPIN_SPEED;

    if (!Boss7Stage__Func_215FFDC(work->stage))
        PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7_SFX_SAW);

    work->state = Boss7Saw__State_Roll;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r1, [r4, #0x270]
	mov r0, #0
	orr r1, r1, #4
	str r1, [r4, #0x270]
	ldr r2, [r4, #0x38c]
	ldr r1, =0x000004FA
	str r2, [r4, #0x388]
	str r0, [r4, #0xc8]
	add r0, r4, #0x300
	strh r1, [r0, #0x82]
	ldr r0, [r4, #0x364]
	bl Boss7Stage__Func_215FFDC
	cmp r0, #0
	bne _021607C4
	mov r1, #0
	mov r0, #0xed
	str r1, [sp]
	sub r1, r0, #0xee
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_021607C4:
	ldr r0, =Boss7Saw__State_Roll
	str r0, [r4, #0x368]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Rolls, turning back at the walls, until the stage calls it off.
NONMATCH_FUNC void Boss7Saw__State_Roll(Boss7Saw *work)
{
#ifdef NON_MATCHING
    if ((work->gameWork.objWork.moveFlag & (STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL | STAGE_TASK_MOVE_FLAG_TOUCHING_RWALL)) != 0
        || (work->gameWork.objWork.collisionFlag & 1) != 0)
    {
        fx32 x = work->gameWork.objWork.position.x;
        if (x < 0)
            x = 0;
        else if (x > BOSS7_SAW_WALL_RIGHT)
            x = BOSS7_SAW_WALL_RIGHT;
        work->gameWork.objWork.position.x = x;

        work->speed                      = -work->speed;
        work->gameWork.objWork.groundVel = work->speed;
        NNS_SndPlayerStopSeq(work->gameWork.objWork.sequencePlayerPtr, 0);

        if (!Boss7Stage__Func_215FFDC(work->stage))
            PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7_SFX_SAW);

        work->bounceCount++;
    }

    // picks up speed until it is as fast as it should be
    if (MATH_ABS(work->gameWork.objWork.groundVel) >= MATH_ABS(work->speed))
        work->gameWork.objWork.groundVel = work->speed;
    else
        work->gameWork.objWork.groundVel += work->speed >> 6;

    if (work->stopRequest)
    {
        work->stopRequest = FALSE;
        NNS_SndPlayerStopSeq(work->gameWork.objWork.sequencePlayerPtr, 0);
        work->state = Boss7Saw__State_InitShrink;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x1c]
	tst r0, #0xc
	bne _02160800
	ldr r0, [r4, #0xe4]
	tst r0, #1
	beq _02160878
_02160800:
	ldr r0, [r4, #0x44]
	cmp r0, #0
	movlt r0, #0
	blt _02160818
	cmp r0, #0x2c0000
	movgt r0, #0x2c0000
_02160818:
	str r0, [r4, #0x44]
	ldr r0, [r4, #0x388]
	mov r1, #0
	rsb r0, r0, #0
	str r0, [r4, #0x388]
	str r0, [r4, #0xc8]
	ldr r0, [r4, #0x138]
	bl NNS_SndPlayerStopSeq
	ldr r0, [r4, #0x364]
	bl Boss7Stage__Func_215FFDC
	cmp r0, #0
	bne _0216086C
	mov r1, #0
	mov r0, #0xed
	str r1, [sp]
	sub r1, r0, #0xee
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_0216086C:
	ldr r0, [r4, #0x37c]
	add r0, r0, #1
	str r0, [r4, #0x37c]
_02160878:
	ldr r1, [r4, #0x388]
	ldr r2, [r4, #0xc8]
	cmp r1, #0
	rsblt r0, r1, #0
	movge r0, r1
	cmp r2, #0
	rsblt r2, r2, #0
	cmp r2, r0
	strge r1, [r4, #0xc8]
	bge _021608AC
	ldr r0, [r4, #0xc8]
	add r0, r0, r1, asr #6
	str r0, [r4, #0xc8]
_021608AC:
	ldr r0, [r4, #0x370]
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r1, #0
	str r1, [r4, #0x370]
	ldr r0, [r4, #0x138]
	bl NNS_SndPlayerStopSeq
	ldr r0, =Boss7Saw__State_InitShrink
	str r0, [r4, #0x368]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Stops where it is.
NONMATCH_FUNC void Boss7Saw__State_InitShrink(Boss7Saw *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.groundVel = 0;
    work->state                      = Boss7Saw__State_Shrink;
#else
    // clang-format off
	mov r2, #0
	ldr r1, =Boss7Saw__State_Shrink
	str r2, [r0, #0xc8]
	str r1, [r0, #0x368]
	bx lr
// clang-format on
#endif
}

// Shrinks to nothing.
NONMATCH_FUNC void Boss7Saw__State_Shrink(Boss7Saw *work)
{
#ifdef NON_MATCHING
    work->scale -= BOSS7_SAW_SCALE_STEP;
    if (work->scale <= 0)
    {
        work->scale    = 0;
        work->finished = TRUE;
    }
#else
    // clang-format off
	ldr r1, [r0, #0x390]
	sub r1, r1, #0x4000
	str r1, [r0, #0x390]
	cmp r1, #0
	bxgt lr
	mov r1, #0
	str r1, [r0, #0x390]
	mov r1, #1
	str r1, [r0, #0x374]
	bx lr
// clang-format on
#endif
}
