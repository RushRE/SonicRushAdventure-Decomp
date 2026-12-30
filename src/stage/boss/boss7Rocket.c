#include <stage/boss/boss7.h>
#include <stage/gameObject.h>
#include <game/stage/bossHelpers.h>
#include <game/stage/gameSystem.h>
#include <game/audio/audioSystem.h>
#include <game/audio/spatialAudio.h>
#include <game/math/vecMath.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSS7_ROCKET_STOP_FRAMES 30     // fade of its sound when it goes
#define BOSS7_ROCKET_CHASE_TIME  0x78   // frames it homes on the player before giving up
#define BOSS7_ROCKET_CHASE_STEP  0x38E  // how fast it turns while it homes: 5 degrees
#define BOSS7_ROCKET_CHASE_DONE  0x71C  // the angle left that counts as on target: 10 degrees
#define BOSS7_ROCKET_CLOSE_DONE  0x2000 // 45 degrees: past this the target has slipped by
#define BOSS7_ROCKET_RETURN_STEP 0x4FA  // 7 degrees
#define BOSS7_ROCKET_RETURN_DONE 0xAAA  // 15 degrees
#define BOSS7_ROCKET_DOCK_RANGE  0x40000

#define BOSS7_SFX_ROCKET         0xE7
#define BOSS7_VOICE_PLAYER_HIT   0x107 //? heard when a rocket or the flames hit the player

// --------------------
// FUNCTIONS
// --------------------

static void Boss7Rocket__State_Chase(Boss7Rocket *work);
static void Boss7Rocket__State_Close(Boss7Rocket *work);
static void Boss7Rocket__State_Return(Boss7Rocket *work);
static void Boss7Rocket__State_Dock(Boss7Rocket *work);

// Each frame: runs the rocket's step and places its sound.
NONMATCH_FUNC void Boss7Rocket__State_Active(Boss7Rocket *work)
{
#ifdef NON_MATCHING
    if (work->state != NULL)
        work->state(work);

    ProcessSpatialSfx(work->gameWork.objWork.sequencePlayerPtr, &work->gameWork.objWork.position);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x378]
	cmp r1, #0
	beq _0216340C
	blx r1
_0216340C:
	ldr r0, [r4, #0x138]
	add r1, r4, #0x44
	bl ProcessSpatialSfx
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Silences the rocket and releases its two models.
NONMATCH_FUNC void Boss7Rocket__Destructor(Task *task)
{
#ifdef NON_MATCHING
    Boss7Rocket *work = TaskGetWork(task, Boss7Rocket);

    NNS_SndPlayerStopSeq(work->gameWork.objWork.sequencePlayerPtr, BOSS7_ROCKET_STOP_FRAMES);
    AnimatorMDL__Release(&work->aniRocket);
    AnimatorMDL__Release(&work->aniFire);
    GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x138]
	mov r1, #0x1e
	bl NNS_SndPlayerStopSeq
	add r0, r4, #0x3b4
	bl AnimatorMDL__Release
	add r0, r4, #0xf8
	add r0, r0, #0x400
	bl AnimatorMDL__Release
	mov r0, r5
	bl GameObject__Destructor
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Draws the rocket pointed along its pitch, and the fire behind it.
NONMATCH_FUNC void Boss7Rocket__Draw(void)
{
#ifdef NON_MATCHING
    Boss7Rocket *work = TaskGetWorkCurrent(Boss7Rocket);
    u16 angle;
    MtxFx33 mtxFire;
    MtxFx33 mtxTurn;

    if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW) != 0)
        return;

    work->aniRocket.work.translation   = work->gameWork.objWork.position;
    work->aniRocket.work.translation.y = -work->aniRocket.work.translation.y;
    MTX_Identity33((MtxFx33 *)&work->aniRocket.work.rotation);

    switch (work->type)
    {
        case 0:
            if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) == 0)
                angle = -work->pitch;
            else
                angle = FLOAT_DEG_TO_IDX(180.0) - work->pitch;
            break;

        case 1:
            if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
                angle = -work->pitch;
            else
                angle = FLOAT_DEG_TO_IDX(180.0) - work->pitch;
            break;
    }

    if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
    {
        MTX_RotZ33((MtxFx33 *)&work->aniRocket.work.rotation, SinFX(angle), CosFX(angle));
        MTX_RotY33(&mtxTurn, SinFX(FLOAT_DEG_TO_IDX(180.0)), CosFX(FLOAT_DEG_TO_IDX(180.0)));
    }
    else
    {
        MTX_RotZ33((MtxFx33 *)&work->aniRocket.work.rotation, SinFX(angle), CosFX(angle));
        MTX_RotY33(&mtxTurn, SinFX(0), CosFX(0));
    }
    MTX_Concat33(&mtxTurn, (MtxFx33 *)&work->aniRocket.work.rotation, (MtxFx33 *)&work->aniRocket.work.rotation);

    AnimatorMDL__ProcessAnimation(&work->aniRocket);
    AnimatorMDL__Draw(&work->aniRocket);

    work->aniFire.work.rotation    = work->aniRocket.work.rotation;
    work->aniFire.work.translation = work->aniRocket.work.translation;

    if (work->type == 0)
    {
        MTX_RotZ33(&mtxFire, SinFX(FLOAT_DEG_TO_IDX(180.0)), CosFX(FLOAT_DEG_TO_IDX(180.0)));
        MTX_Concat33(&mtxFire, (MtxFx33 *)&work->aniFire.work.rotation, (MtxFx33 *)&work->aniFire.work.rotation);
    }

    AnimatorMDL__ProcessAnimation(&work->aniFire);
    AnimatorMDL__Draw(&work->aniFire);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x48
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x20]
	tst r0, #0x20
	addne sp, sp, #0x48
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	add r0, r4, #0x44
	add r3, r4, #0x3fc
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r4, #0x400]
	add r0, r4, #0x3d8
	rsb r1, r1, #0
	str r1, [r4, #0x400]
	bl MTX_Identity33_
	ldr r0, [r4, #0x374]
	cmp r0, #0
	beq _021634E0
	cmp r0, #1
	bne _02163508
	ldr r0, [r4, #0x20]
	tst r0, #1
	ldr r0, [r4, #0x38c]
	beq _021634D0
	rsb r0, r0, #0
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	b _02163508
_021634D0:
	rsb r0, r0, #0x8000
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	b _02163508
_021634E0:
	ldr r0, [r4, #0x20]
	tst r0, #1
	ldr r0, [r4, #0x38c]
	rsbeq r0, r0, #0
	moveq r0, r0, lsl #0x10
	moveq r5, r0, lsr #0x10
	beq _02163508
	rsb r0, r0, #0x8000
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
_02163508:
	ldr r0, [r4, #0x20]
	tst r0, #1
	mov r0, r5, lsl #0x10
	mov r0, r0, lsr #0x10
	beq _0216355C
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r4, #0x3d8
	bl MTX_RotZ33_
	ldr r2, =FX_SinCosTable_+0x00002000
	add r0, sp, #0x24
	ldrsh r1, [r2, #0]
	ldrsh r2, [r2, #2]
	bl MTX_RotY33_
	b _02163598
_0216355C:
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r4, #0x3d8
	bl MTX_RotZ33_
	ldr r2, =FX_SinCosTable_
	add r0, sp, #0x24
	ldrsh r1, [r2, #0]
	ldrsh r2, [r2, #2]
	bl MTX_RotY33_
_02163598:
	add r1, r4, #0x3d8
	add r0, sp, #0x24
	mov r2, r1
	bl MTX_Concat33
	add r0, r4, #0x3b4
	bl AnimatorMDL__ProcessAnimation
	add r0, r4, #0x3b4
	bl AnimatorMDL__Draw
	add r0, r4, #0xf8
	add r5, r0, #0x400
	add r7, r4, #0x3d8
	ldmia r7!, {r0, r1, r2, r3}
	add r6, r5, #0x24
	stmia r6!, {r0, r1, r2, r3}
	ldmia r7!, {r0, r1, r2, r3}
	stmia r6!, {r0, r1, r2, r3}
	ldr r0, [r7, #0]
	add lr, r4, #0x3fc
	str r0, [r6]
	add ip, r5, #0x48
	ldmia lr, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	ldr r0, [r4, #0x374]
	cmp r0, #0
	bne _02163620
	ldr r2, =FX_SinCosTable_+0x00002000
	add r0, sp, #0
	ldrsh r1, [r2, #0]
	ldrsh r2, [r2, #2]
	bl MTX_RotZ33_
	add r1, r5, #0x24
	add r0, sp, #0
	mov r2, r1
	bl MTX_Concat33
_02163620:
	mov r0, r5
	bl AnimatorMDL__ProcessAnimation
	mov r0, r5
	bl AnimatorMDL__Draw
	add sp, sp, #0x48
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Checks each of the rocket's boxes that is switched on.
NONMATCH_FUNC void Boss7Rocket__Collide(void)
{
#ifdef NON_MATCHING
    Boss7Rocket *work = TaskGetWorkCurrent(Boss7Rocket);

    if ((work->gameWork.objWork.flag & (STAGE_TASK_FLAG_DESTROYED | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME)) != 0)
        return;

    if ((work->gameWork.objWork.flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) != 0)
        return;

    for (s32 i = 0; i < GAMEOBJECT_COLLIDER_COUNT; i++)
    {
        if ((work->gameWork.colliders[i].flag & OBS_RECT_WORK_FLAG_ENABLED) != 0)
            BossHelpers__Collision__HandleColliderSimple(&work->gameWork.colliders[i], work->gameWork.objWork.position.x, work->gameWork.objWork.position.y,
                                                         work->gameWork.objWork.position.z);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x18]
	tst r0, #0xc
	ldmneia sp!, {r4, r5, r6, pc}
	tst r0, #2
	ldmneia sp!, {r4, r5, r6, pc}
	add r6, r4, #0x218
	mov r5, #0
_02163668:
	ldr r0, [r6, #0x18]
	tst r0, #4
	beq _02163688
	ldr r1, [r4, #0x44]
	ldr r2, [r4, #0x48]
	ldr r3, [r4, #0x4c]
	mov r0, r6
	bl BossHelpers__Collision__HandleColliderSimple
_02163688:
	add r5, r5, #1
	cmp r5, #3
	add r6, r6, #0x40
	blt _02163668
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// A voice clip when the rocket hits a player that isn't blinking.
NONMATCH_FUNC void Boss7Rocket__OnHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    StageTask *player = rect2->parent;
    Boss7Rocket *work = (Boss7Rocket *)rect1->parent;

    if (player->objType != STAGE_OBJ_TYPE_PLAYER)
        return;

    if (gPlayer->blinkTimer != 0)
        return;

    PlayVoiceClipEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7_VOICE_PLAYER_HIT);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	sub sp, sp, #8
	ldr r1, [r1, #0x1c]
	ldr r2, [r0, #0x1c]
	ldrh r0, [r1, #0]
	cmp r0, #1
	addne sp, sp, #8
	ldmneia sp!, {r3, pc}
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	add r0, r0, #0x600
	ldrsh r0, [r0, #0x82]
	cmp r0, #0
	addne sp, sp, #8
	ldmneia sp!, {r3, pc}
	mov r1, #0
	ldr r0, =0x00000107
	str r1, [sp]
	sub r1, r0, #0x108
	str r0, [sp, #4]
	ldr r0, [r2, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlayVoiceClipEx
	add sp, sp, #8
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Fires one of the two rockets of the launcher of Whisker, towards where the player is.
NONMATCH_FUNC void Boss7Rocket__Spawn(Boss7Whisker *whisker, u32 type, fx32 speed)
{
#ifdef NON_MATCHING
    Boss7Stage *stage = whisker->stage;
    VecFx32 scale;

    Boss7Rocket *rocket  = SpawnStageObjectParam(MAPOBJECT_309, 0, 0, Boss7Rocket, type);
    stage->rockets[type] = rocket;
    rocket->stage        = stage;

    if (type == 1)
    {
        if ((whisker->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
        {
            rocket->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
            rocket->gameWork.objWork.dir.z = 0;
        }
        else
        {
            rocket->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
            rocket->gameWork.objWork.dir.z = FLOAT_DEG_TO_IDX(180.0);
        }
    }
    else if (type == 0)
    {
        if ((whisker->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
        {
            rocket->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
            rocket->gameWork.objWork.dir.z = 0;
        }
        else
        {
            rocket->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
            rocket->gameWork.objWork.dir.z = FLOAT_DEG_TO_IDX(180.0);
        }
    }

    VecMath__SplitMtx43(&whisker->mtxElbow[type], &scale, &rocket->rotation, &rocket->gameWork.objWork.position);
    rocket->gameWork.objWork.position.y = -rocket->gameWork.objWork.position.y;
    rocket->targetPos                   = gPlayer->objWork.position;
    rocket->gameWork.objWork.groundVel  = speed;
    rocket->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0x20
	mov r7, r0
	ldr r8, [r7, #0x370]
	mov r6, r1
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r1, [sp, #8]
	mov r5, r2
	ldr r0, =0x00000135
	mov r2, r1
	mov r3, r1
	str r1, [sp, #0xc]
	and r4, r6, #0xff
	str r4, [sp, #0x10]
	bl GameObject__SpawnObject
	add r1, r8, r6, lsl #2
	mov r4, r0
	str r0, [r1, #0x378]
	str r8, [r4, #0x370]
	cmp r6, #1
	bne _021637A0
	ldr r0, [r7, #0x20]
	ldr r1, [r4, #0x20]
	tst r0, #1
	beq _0216378C
	orr r1, r1, #1
	mov r0, #0
	str r1, [r4, #0x20]
	strh r0, [r4, #0x34]
	b _021637DC
_0216378C:
	bic r1, r1, #1
	mov r0, #0x8000
	str r1, [r4, #0x20]
	strh r0, [r4, #0x34]
	b _021637DC
_021637A0:
	cmp r6, #0
	bne _021637DC
	ldr r0, [r7, #0x20]
	ldr r1, [r4, #0x20]
	tst r0, #1
	beq _021637CC
	bic r1, r1, #1
	mov r0, #0
	str r1, [r4, #0x20]
	strh r0, [r4, #0x34]
	b _021637DC
_021637CC:
	orr r1, r1, #1
	mov r0, #0x8000
	str r1, [r4, #0x20]
	strh r0, [r4, #0x34]
_021637DC:
	add r0, r7, #0x1ec
	add r1, r0, #0x800
	mov r0, #0x30
	mla r0, r6, r0, r1
	add r1, sp, #0x14
	add r2, r4, #0x390
	add r3, r4, #0x44
	bl VecMath__SplitMtx43
	ldr r1, [r4, #0x48]
	ldr r0, =gPlayer
	rsb r1, r1, #0
	str r1, [r4, #0x48]
	ldr r0, [r0, #0]
	add r3, r4, #0x380
	add r0, r0, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	str r5, [r4, #0xc8]
	ldr r0, [r4, #0x1c]
	bic r0, r0, #0x80
	str r0, [r4, #0x1c]
	add sp, sp, #0x20
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// True once the rocket is back at its place in the launcher.
NONMATCH_FUNC BOOL Boss7Rocket__Func_2163840(Boss7Rocket *work)
{
#ifdef NON_MATCHING
    VecFx32 launcher = work->stage->whisker->mtxElbow[work->type].translation;
    launcher.y       = -launcher.y;

    return VEC_Distance(&work->gameWork.objWork.position, &launcher) <= BOSS7_ROCKET_DOCK_RANGE;
#else
    // clang-format off
	stmdb sp!, {lr}
	sub sp, sp, #0xc
	mov ip, r0
	ldr r0, [ip, #0x370]
	ldr r1, [ip, #0x374]
	ldr r2, [r0, #0x370]
	mov r0, #0x30
	mla r0, r1, r0, r2
	add r0, r0, #0xa10
	add r3, sp, #0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [sp, #4]
	mov r1, r3
	rsb r2, r0, #0
	add r0, ip, #0x44
	str r2, [sp, #4]
	bl VEC_Distance
	cmp r0, #0x40000
	movle r0, #1
	movgt r0, #0
	add sp, sp, #0xc
	ldmia sp!, {pc}
// clang-format on
#endif
}

// Takes the rocket off the stage.
NONMATCH_FUNC void Boss7Rocket__Func_216389C(Boss7Rocket *work)
{
#ifdef NON_MATCHING
    work->stage->rockets[work->type] = NULL;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
#else
    // clang-format off
	ldr r2, [r0, #0x370]
	ldr r1, [r0, #0x374]
	mov r3, #0
	add r1, r2, r1, lsl #2
	str r3, [r1, #0x378]
	ldr r1, [r0, #0x18]
	orr r1, r1, #8
	str r1, [r0, #0x18]
	bx lr
// clang-format on
#endif
}

// Turns a step towards a point, and tilts with the turn that is left. True once that is no more than doneAngle.
NONMATCH_FUNC BOOL Boss7Rocket__SteerTowards(Boss7Rocket *work, VecFx32 *target, u16 step, u16 doneAngle)
{
#ifdef NON_MATCHING
    VecFx32 distance;

    VEC_Subtract(target, &work->gameWork.objWork.position, &distance);

    u16 angle                      = FX_Atan2Idx(distance.y, distance.x);
    work->gameWork.objWork.dir.z   = BossHelpers__Math__Func_2039264(work->gameWork.objWork.dir.z, angle, step);
    u16 left                       = MATH_MIN(MATH_ABS(angle - work->gameWork.objWork.dir.z), MATH_ABS(work->gameWork.objWork.dir.z - angle));
    work->pitch                    = BossHelpers__Math__Func_2039264(work->gameWork.objWork.dir.z, angle, left >> 2);

    return left <= doneAngle;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r5, r0
	mov r6, r2
	mov r0, r1
	add r2, sp, #0
	add r1, r5, #0x44
	mov r4, r3
	bl VEC_Subtract
	ldr r0, [sp, #4]
	ldr r1, [sp]
	bl FX_Atan2Idx
	mov r7, r0
	ldrh r0, [r5, #0x34]
	mov r2, r6
	mov r1, r7
	bl BossHelpers__Math__Func_2039264
	strh r0, [r5, #0x34]
	ldrh r0, [r5, #0x34]
	subs r3, r7, r0
	rsbmi r1, r3, #0
	movpl r1, r3
	subs r6, r0, r7
	rsbmi r2, r6, #0
	movpl r2, r6
	cmp r2, r1
	bge _02163938
	cmp r6, #0
	rsblt r6, r6, #0
	b _02163944
_02163938:
	cmp r3, #0
	rsblt r3, r3, #0
	mov r6, r3
_02163944:
	mov r6, r6, lsl #0x10
	mov r1, r7
	mov r2, r6, lsr #0x12
	bl BossHelpers__Math__Func_2039264
	str r0, [r5, #0x38c]
	cmp r4, r6, lsr #16
	movhs r0, #1
	movlo r0, #0
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Sets the rocket off.
NONMATCH_FUNC void Boss7Rocket__Action_Launch(Boss7Rocket *work)
{
#ifdef NON_MATCHING
    work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7_SFX_ROCKET);
    work->homingTimer = BOSS7_ROCKET_CHASE_TIME;
    work->state       = Boss7Rocket__State_Chase;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r1, [r4, #0x270]
	mov r0, #0xe7
	orr r1, r1, #4
	str r1, [r4, #0x270]
	mov r1, #0
	str r1, [sp]
	sub r1, r0, #0xe8
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	add r0, r4, #0x300
	mov r2, #0x78
	ldr r1, =Boss7Rocket__State_Chase
	strh r2, [r0, #0x7e]
	str r1, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Homes on where the player was, for a while.
NONMATCH_FUNC void Boss7Rocket__State_Chase(Boss7Rocket *work)
{
#ifdef NON_MATCHING
    if (Boss7Rocket__SteerTowards(work, &work->targetPos, BOSS7_ROCKET_CHASE_STEP, BOSS7_ROCKET_CHASE_DONE))
    {
        work->state = Boss7Rocket__State_Close;
        return;
    }

    if (work->homingTimer != 0)
        work->homingTimer--;
    else
        work->state = Boss7Rocket__State_Return;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r2, =0x0000038E
	mov r4, r0
	add r1, r4, #0x380
	mov r3, r2, lsl #1
	bl Boss7Rocket__SteerTowards
	cmp r0, #0
	ldrne r0, =Boss7Rocket__State_Close
	strne r0, [r4, #0x378]
	ldmneia sp!, {r4, pc}
	add r0, r4, #0x300
	ldrh r1, [r0, #0x7e]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x7e]
	ldreq r0, =Boss7Rocket__State_Return
	streq r0, [r4, #0x378]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Flies at the point until it slips past, then goes back.
NONMATCH_FUNC void Boss7Rocket__State_Close(Boss7Rocket *work)
{
#ifdef NON_MATCHING
    VecFx32 distance;

    VEC_Subtract(&work->targetPos, &work->gameWork.objWork.position, &distance);

    if (!Boss7Rocket__SteerTowards(work, &work->targetPos, 0, BOSS7_ROCKET_CLOSE_DONE))
        work->state = Boss7Rocket__State_Return;
    else
        work->gameWork.objWork.dir.z = FX_Atan2Idx(distance.y, distance.x);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	mov r4, r0
	add r2, sp, #0
	add r0, r4, #0x380
	add r1, r4, #0x44
	bl VEC_Subtract
	mov r0, r4
	add r1, r4, #0x380
	mov r2, #0
	mov r3, #0x2000
	bl Boss7Rocket__SteerTowards
	cmp r0, #0
	ldreq r0, =Boss7Rocket__State_Return
	addeq sp, sp, #0xc
	streq r0, [r4, #0x378]
	ldmeqia sp!, {r3, r4, pc}
	ldr r0, [sp, #4]
	ldr r1, [sp]
	bl FX_Atan2Idx
	strh r0, [r4, #0x34]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Turns back towards the launcher.
NONMATCH_FUNC void Boss7Rocket__State_Return(Boss7Rocket *work)
{
#ifdef NON_MATCHING
    VecFx32 launcher = work->stage->whisker->mtxElbow[work->type].translation;
    launcher.y       = -launcher.y;

    if (Boss7Rocket__SteerTowards(work, &launcher, BOSS7_ROCKET_RETURN_STEP, BOSS7_ROCKET_RETURN_DONE))
        work->state = Boss7Rocket__State_Dock;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	mov r4, r0
	ldr r0, [r4, #0x370]
	ldr r1, [r4, #0x374]
	ldr r2, [r0, #0x370]
	mov r0, #0x30
	mla r0, r1, r0, r2
	add r0, r0, #0xa10
	add r3, sp, #0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [sp, #4]
	ldr r2, =0x000004FA
	rsb ip, r0, #0
	mov r1, r3
	mov r0, r4
	add r3, r2, #0x5b0
	str ip, [sp, #4]
	bl Boss7Rocket__SteerTowards
	cmp r0, #0
	ldrne r0, =Boss7Rocket__State_Dock
	strne r0, [r4, #0x378]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Heads straight for Whisker.
NONMATCH_FUNC void Boss7Rocket__State_Dock(Boss7Rocket *work)
{
#ifdef NON_MATCHING
    VecFx32 distance;

    VEC_Subtract(&work->stage->whisker->gameWork.objWork.position, &work->gameWork.objWork.position, &distance);
    work->gameWork.objWork.dir.z = FX_Atan2Idx(distance.y, distance.x);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	mov r4, r0
	ldr r0, [r4, #0x370]
	add r2, sp, #0
	ldr r0, [r0, #0x370]
	add r1, r4, #0x44
	add r0, r0, #0x44
	bl VEC_Subtract
	ldr r0, [sp, #4]
	ldr r1, [sp]
	bl FX_Atan2Idx
	strh r0, [r4, #0x34]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}
