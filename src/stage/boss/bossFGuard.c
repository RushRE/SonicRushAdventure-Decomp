#include <stage/boss/bossF.h>
#include <stage/boss/bossFX.h>
#include <stage/player/player.h>
#include <game/stage/gameSystem.h>
#include <game/stage/mapSys.h>
#include <game/stage/stageAssets.h>
#include <game/audio/spatialAudio.h>
#include <game/object/obj.h>
#include <game/object/objectManager.h>
#include <game/object/objData.h>
#include <game/math/mtMath.h>
#include <game/math/vecMath.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSSF_MODEL_SCALE       0x34CC // size of every model of the fight (3.3)
#define BOSSF_PRIORITY_HAZARD   (TASK_PRIORITY_UPDATE_LIST_START + 0x1500)
#define BOSSF_BARRIER_COUNT     2
#define BOSSF_COVER_BLINK       0x40 // frames a cover blinks after a hit
#define BOSSF_ITEM_BOMB_A       0x139
#define BOSSF_ITEM_BOMB_B       0x13C
#define BOSSF_ITEM_RETURNING    0x13E // the item that flies back at the weak point
#define BOSSF_GRAB_FLOOR        0x740000

// --------------------
// STRUCTS
// --------------------

typedef struct BossFCoverWorker_
{
    fx32 alpha;
    s16 blinkTimer;
    OBS_DATA_WORK file; // the model, for the second cannon
} BossFCoverWorker;

typedef struct BossFBarrierWorker_
{
    fx32 scale[BOSSF_BARRIER_COUNT];
    fx32 height[BOSSF_BARRIER_COUNT]; // how far it has risen
    fx32 speed[BOSSF_BARRIER_COUNT];
    fx32 accel[BOSSF_BARRIER_COUNT];
    fx32 maxSpeed[BOSSF_BARRIER_COUNT];
    u16 time[BOSSF_BARRIER_COUNT];
    u16 alpha[BOSSF_BARRIER_COUNT];
    u16 visible[BOSSF_BARRIER_COUNT];
    u16 angle[BOSSF_BARRIER_COUNT];
    VecFx32 position[BOSSF_BARRIER_COUNT];
} BossFBarrierWorker;

// --------------------
// FUNCTIONS
// --------------------

// the guard over a ship cannon
NONMATCH_FUNC StageTask *BossFCover__Create(GameObjectTask *cannon)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_HAZARD, TASK_GROUP(2));
    StageTask__SetType(work, 6);
    SetTaskPauseLevel(work->taskRef, 0);
    BossFCoverWorker *worker = StageTask__AllocateWorker(work, sizeof(BossFCoverWorker));

    if (BossF__IsLeftPart(cannon))
    {
        ObjAction3dNNModelLoad(work, NULL, "bossF_etc.nsbmd", 5, NULL, gGameArchiveStage);
    }
    else
    {
        ObjActionLoadArchiveFile(&worker->file, "bossF_etc.nsbmd", gGameArchiveStage);
        ObjAction3dNNModelLoad(work, NULL, "bossF_etc.nsbmd", 5, &worker->file, NULL);
        ObjDataRelease(&worker->file);
        SetTaskDestructorEvent(work->taskRef, BossFCover__Destructor);
    }

    work->obj_3d->ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
    work->obj_3d->ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
    work->flag |= 0x12;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;
    StageTask__SetParent(work, &cannon->objWork, 0);
    work->position                 = cannon->objWork.position;
    work->obj_3d->ani.work.scale.x = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.y = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.z = BOSSF_MODEL_SCALE;
    BossFCover__Action_Shield(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r5, r0
	mov r0, #0x1500
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r1, #6
	bl StageTask__SetType
	ldr r0, [r4, #0x120]
	mov r1, #0
	bl SetTaskPauseLevel
	mov r0, r4
	mov r1, #0x10
	bl StageTask__AllocateWorker
	mov r6, r0
	mov r0, r5
	bl BossF__IsLeftPart
	cmp r0, #0
	beq _02173E10
	mov r1, #0
	ldr r0, =gGameArchiveStage
	str r1, [sp]
	ldr ip, [r0]
	ldr r2, =aBossfEtcNsbmd_0
	mov r0, r4
	mov r3, #5
	str ip, [sp, #4]
	bl ObjAction3dNNModelLoad
	b _02173E58
_02173E10:
	ldr r0, =gGameArchiveStage
	ldr r1, =aBossfEtcNsbmd_0
	ldr r2, [r0, #0]
	add r0, r6, #8
	bl ObjActionLoadArchiveFile
	add r1, r6, #8
	ldr r2, =aBossfEtcNsbmd_0
	mov r0, r4
	str r1, [sp]
	mov r1, #0
	mov r3, #5
	str r1, [sp, #4]
	bl ObjAction3dNNModelLoad
	add r0, r6, #8
	bl ObjDataRelease
	ldr r0, [r4, #0x120]
	ldr r1, =BossFCover__Destructor
	bl SetTaskDestructorEvent
_02173E58:
	ldr r0, [r4, #0x12c]
	mov r1, #4
	strb r1, [r0, #0xa]
	ldr r0, [r4, #0x12c]
	mov r2, #0
	strb r2, [r0, #0xb]
	ldr r1, [r4, #0x18]
	mov r0, r4
	orr r1, r1, #0x12
	str r1, [r4, #0x18]
	ldr r3, [r4, #0x20]
	mov r1, r5
	orr r3, r3, #0x180
	str r3, [r4, #0x20]
	ldr r3, [r4, #0x1c]
	orr r3, r3, #0x2100
	str r3, [r4, #0x1c]
	bl StageTask__SetParent
	add r0, r5, #0x44
	add r3, r4, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r2, [r4, #0x12c]
	ldr r1, =0x000034CC
	mov r0, r4
	str r1, [r2, #0x18]
	str r1, [r2, #0x1c]
	str r1, [r2, #0x20]
	bl BossFCover__Action_Shield
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// drops the second cannon's own copy of the model
NONMATCH_FUNC void BossFCover__Destructor(Task *task)
{
#ifdef NON_MATCHING
    StageTask *work = TaskGetWork(task, StageTask);

    ObjDataRelease(work->obj_3d->file[B3D_RESOURCE_MODEL]);
    work->obj_3d->resources[B3D_RESOURCE_MODEL] = NULL;
    StageTask_Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x12c]
	ldr r0, [r0, #0x15c]
	bl ObjDataRelease
	ldr r1, [r4, #0x12c]
	mov r2, #0
	mov r0, r5
	str r2, [r1, #0x144]
	bl StageTask_Destructor
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFCover__Action_Shield(StageTask *work)
{
#ifdef NON_MATCHING
    BossFCoverWorker *worker = GetStageTaskWorker(work, BossFCoverWorker);

    SetTaskState(work, BossFCover__State_Shield);
    worker->alpha      = 0x1000;
    work->scale.x      = 0x1000;
    work->scale.y      = 0x1000;
    work->scale.z      = 0x1000;
    work->userTimer    = 0;
    worker->blinkTimer = 0;
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	ldr r2, =BossFCover__State_Shield
	mov r1, #0x1000
	str r2, [r0, #0xf4]
	str r1, [r3]
	str r1, [r0, #0x38]
	str r1, [r0, #0x3c]
	str r1, [r0, #0x40]
	mov r1, #0
	str r1, [r0, #0x2c]
	strh r1, [r3, #4]
	bx lr
// clang-format on
#endif
}

// wobbles over the cannon while it can be used, blinking when hit
NONMATCH_FUNC void BossFCover__State_Shield(StageTask *work)
{
#ifdef NON_MATCHING
    BossFCoverWorker *worker = GetStageTaskWorker(work, BossFCoverWorker);
    StageTask *cannon        = work->parentObj;

    NNS_G3dMdlSetMdlPolygonIDAll(work->obj_3d->ani.renderObj.resMdl, 0x1E);
    NNS_G3dMdlSetMdlAlphaAll(work->obj_3d->ani.renderObj.resMdl, worker->alpha >> 12);
    BossFShipLight__HandleVisibility(work, TRUE);

    if (cannon->state == (StageTaskState)BossFShipCannon__State_Hidden || cannon->state == (StageTaskState)BossFShipCannon__State_WaitPlayer)
    {
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    }
    else
    {
        worker->alpha = ObjShiftSet(worker->alpha, 0x10000, 3, 0x800, 0x10);

        work->userTimer++;
        work->scale.y = 0x1000 - MultiplyFX(SinFX((u16)(work->userTimer << 8)) >> 1, 0x800);

        work->scale.x = (work->userTimer & 4) != 0 ? 0x1000 : 0xF80;
        if ((work->userTimer & 2) != 0)
            work->scale.x = 0xF00;
        work->scale.z = work->scale.x;

        if (worker->blinkTimer != 0)
        {
            worker->blinkTimer--;
            if ((worker->blinkTimer & 2) != 0)
                NNS_G3dMdlSetMdlDiffAll(work->obj_3d->ani.renderObj.resMdl, 0x421F);
            else
                NNS_G3dMdlSetMdlDiffAll(work->obj_3d->ani.renderObj.resMdl, 0x7FFF);

            if (worker->blinkTimer == 0)
                NNS_G3dMdlSetMdlDiffAll(work->obj_3d->ani.renderObj.resMdl, 0x7FFF);
        }
    }

    if (cannon->state == (StageTaskState)BossFShipCannon__State_Open)
        BossFCover__Action_Break(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #4
	mov r6, r0
	ldr r0, [r6, #0x12c]
	ldr r4, [r6, #0x124]
	ldr r0, [r0, #0x94]
	mov r1, #0x1e
	ldr r5, [r6, #0x11c]
	bl NNS_G3dMdlSetMdlPolygonIDAll
	ldr r0, [r6, #0x12c]
	ldr r1, [r4, #0]
	ldr r0, [r0, #0x94]
	mov r1, r1, asr #0xc
	bl NNS_G3dMdlSetMdlAlphaAll
	mov r0, r6
	mov r1, #1
	bl BossFShipLight__HandleVisibility
	ldr r1, [r5, #0xf4]
	ldr r0, =BossFShipCannon__State_Hidden
	cmp r1, r0
	ldrne r0, =BossFShipCannon__State_WaitPlayer
	cmpne r1, r0
	bne _02173FBC
	ldr r0, [r6, #0x20]
	orr r0, r0, #0x20
	str r0, [r6, #0x20]
	b _021740C4
_02173FBC:
	mov r0, #0x10
	str r0, [sp]
	ldr r0, [r4, #0]
	mov r1, #0x10000
	mov r2, #3
	mov r3, #0x800
	bl ObjShiftSet
	str r0, [r4]
	ldr r0, [r6, #0x2c]
	ldr r1, =FX_SinCosTable_
	add r2, r0, #1
	mov r0, r2, lsl #0x18
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r1, [r1, r0]
	str r2, [r6, #0x2c]
	mov r0, #0x800
	mov r2, r1, asr #1
	mov r1, r2, asr #0x1f
	mov r1, r1, lsl #0xb
	adds r3, r0, r2, lsl #11
	orr r1, r1, r2, lsr #21
	adc r0, r1, #0
	mov r1, r3, lsr #0xc
	orr r1, r1, r0, lsl #20
	rsb r0, r1, #0x1000
	str r0, [r6, #0x3c]
	ldr r0, [r6, #0x2c]
	tst r0, #4
	beq _02174048
	mov r0, #0x1000
	b _0217404C
_02174048:
	mov r0, #0xf80
_0217404C:
	str r0, [r6, #0x38]
	ldr r0, [r6, #0x2c]
	tst r0, #2
	movne r0, #0xf00
	strne r0, [r6, #0x38]
	ldr r0, [r6, #0x38]
	str r0, [r6, #0x40]
	ldrsh r0, [r4, #4]
	cmp r0, #0
	beq _021740C4
	sub r0, r0, #1
	strh r0, [r4, #4]
	ldrsh r0, [r4, #4]
	tst r0, #2
	ldr r0, [r6, #0x12c]
	beq _0217409C
	ldr r1, =0x0000421F
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlDiffAll
	b _021740A8
_0217409C:
	ldr r1, =0x00007FFF
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlDiffAll
_021740A8:
	ldrsh r0, [r4, #4]
	cmp r0, #0
	bne _021740C4
	ldr r0, [r6, #0x12c]
	ldr r1, =0x00007FFF
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlDiffAll
_021740C4:
	ldr r1, [r5, #0xf4]
	ldr r0, =BossFShipCannon__State_Open
	cmp r1, r0
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, r5, r6, pc}
	mov r0, r6
	bl BossFCover__Action_Break
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFCover__Action_Break(StageTask *work)
{
#ifdef NON_MATCHING
    BossFCoverWorker *worker = GetStageTaskWorker(work, BossFCoverWorker);

    SetTaskState(work, BossFCover__State_Break);
    worker->alpha = 0x10000;
    work->scale.x = 0x1000;
    work->scale.z = 0x1000;
    NNS_G3dMdlSetMdlDiffAll(work->obj_3d->ani.renderObj.resMdl, 0x7FFF);
    BossFX__CreateTitanBreak(BOSSFX3D_FLAG_NONE, work->position.x, 0x40000 - work->position.y, work->position.z);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r2, [r4, #0x124]
	ldr r1, =BossFCover__State_Break
	mov r0, #0x10000
	str r1, [r4, #0xf4]
	str r0, [r2]
	mov r0, #0x1000
	str r0, [r4, #0x38]
	str r0, [r4, #0x40]
	ldr r0, [r4, #0x12c]
	ldr r1, =0x00007FFF
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlDiffAll
	ldr r0, [r4, #0x48]
	ldr r1, [r4, #0x44]
	ldr r3, [r4, #0x4c]
	rsb r2, r0, #0x40000
	mov r0, #0
	bl BossFX__CreateTitanBreak
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// stretches and fades out as it breaks, until the cannon is back
NONMATCH_FUNC void BossFCover__State_Break(StageTask *work)
{
#ifdef NON_MATCHING
    BossFCoverWorker *worker = GetStageTaskWorker(work, BossFCoverWorker);
    StageTask *cannon        = work->parentObj;

    NNS_G3dMdlSetMdlPolygonIDAll(work->obj_3d->ani.renderObj.resMdl, 0x1E);
    NNS_G3dMdlSetMdlAlphaAll(work->obj_3d->ani.renderObj.resMdl, worker->alpha >> 12);
    BossFShipLight__HandleVisibility(work, TRUE);

    worker->alpha = ObjSpdDownSet(worker->alpha, 0xC00);
    work->scale.x = ObjSpdUpSet(work->scale.x, 0x600, 0xC000);
    if (worker->alpha < 0x1000)
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;

    if (cannon->state == (StageTaskState)BossFShipCannon__State_Hidden)
        BossFCover__Action_Shield(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r0
	ldr r0, [r5, #0x12c]
	ldr r6, [r5, #0x124]
	ldr r0, [r0, #0x94]
	mov r1, #0x1e
	ldr r4, [r5, #0x11c]
	bl NNS_G3dMdlSetMdlPolygonIDAll
	ldr r0, [r5, #0x12c]
	ldr r1, [r6, #0]
	ldr r0, [r0, #0x94]
	mov r1, r1, asr #0xc
	bl NNS_G3dMdlSetMdlAlphaAll
	mov r0, r5
	mov r1, #1
	bl BossFShipLight__HandleVisibility
	ldr r0, [r6, #0]
	mov r1, #0xc00
	bl ObjSpdDownSet
	str r0, [r6]
	ldr r0, [r5, #0x38]
	mov r1, #0x600
	mov r2, #0xc000
	bl ObjSpdUpSet
	str r0, [r5, #0x38]
	ldr r0, [r6, #0]
	cmp r0, #0x1000
	ldrlt r0, [r5, #0x20]
	orrlt r0, r0, #0x20
	strlt r0, [r5, #0x20]
	ldr r1, [r4, #0xf4]
	ldr r0, =BossFShipCannon__State_Hidden
	cmp r1, r0
	ldmneia sp!, {r4, r5, r6, pc}
	mov r0, r5
	bl BossFCover__Action_Shield
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// a hit on the cover
NONMATCH_FUNC void BossFCover__Damage(StageTask *work)
{
#ifdef NON_MATCHING
    BossFCoverWorker *worker = GetStageTaskWorker(work, BossFCoverWorker);

    worker->blinkTimer = BOSSF_COVER_BLINK;
    work->shakeTimer   = work->hitstopTimer = 0x4000;
    BossFFX__CreateDamage(work);
#else
    // clang-format off
	ldr r2, [r0, #0x124]
	mov r3, #0x40
	mov r1, #0x4000
	strh r3, [r2, #4]
	str r1, [r0, #4]
	ldr ip, =BossFFX__CreateDamage
	str r1, [r0, #8]
	bx ip
// clang-format on
#endif
}

// the two barriers that rise in front of a ship cannon
NONMATCH_FUNC StageTask *BossFStage__CreateBarrier(void)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_HAZARD, TASK_GROUP(2));
    StageTask__SetType(work, 6);
    SetTaskPauseLevel(work->taskRef, 0);
    StageTask__AllocateWorker(work, sizeof(BossFBarrierWorker));
    ObjAction3dNNModelLoad(work, NULL, "bsef8_baria.nsbmd", 0, NULL, gGameArchiveStage);
    work->flag |= 0x12;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;
    SetTaskOutFunc(work, BossFBarrier__Draw);
    work->obj_3d->ani.work.scale.x = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.y = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.z = BOSSF_MODEL_SCALE;
    work->scale.x                  = 0xB00;
    work->scale.y                  = 0xB00;
    work->scale.z                  = 0xB00;
    BossFBarrier__Action_Rise(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r0, #0x1500
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r1, #6
	bl StageTask__SetType
	ldr r0, [r4, #0x120]
	mov r1, #0
	bl SetTaskPauseLevel
	mov r0, r4
	mov r1, #0x50
	bl StageTask__AllocateWorker
	mov r1, #0
	str r1, [sp]
	ldr r2, =gGameArchiveStage
	mov r0, r4
	ldr r3, [r2, #0]
	ldr r2, =aBsef8BariaNsbm_0
	str r3, [sp, #4]
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, [r4, #0x18]
	ldr r0, =BossFBarrier__Draw
	orr r1, r1, #0x12
	str r1, [r4, #0x18]
	ldr r1, [r4, #0x20]
	ldr r2, =0x000034CC
	orr r1, r1, #0x180
	str r1, [r4, #0x20]
	ldr r3, [r4, #0x1c]
	mov r1, #0xb00
	orr r3, r3, #0x2100
	str r3, [r4, #0x1c]
	str r0, [r4, #0xfc]
	ldr r3, [r4, #0x12c]
	mov r0, r4
	str r2, [r3, #0x18]
	str r2, [r3, #0x1c]
	str r2, [r3, #0x20]
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	bl BossFBarrier__Action_Rise
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// draws each barrier in front of each cannon that is up
NONMATCH_FUNC void BossFBarrier__Draw(void)
{
#ifdef NON_MATCHING
    StageTask *work            = TaskGetWorkCurrent(StageTask);
    BossFBarrierWorker *worker = GetStageTaskWorker(work, BossFBarrierWorker);
    VecFx32 saved              = work->position;
    BossFStage *stage          = TaskGetWork(BossFStage__Singleton, BossFStage);

    if ((work->displayFlag & DISPLAY_FLAG_DISABLE_DRAW) != 0)
        return;

    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_UPDATE;

    StageTask *cannons[BOSSF_BARRIER_COUNT] = { &stage->shipCannon[1]->objWork, &stage->shipCannon[0]->objWork };

    for (u16 i = 0; i < BOSSF_BARRIER_COUNT; i++)
    {
        StageTask *cannon = cannons[i];
        if (cannon->state == (StageTaskState)BossFShipCannon__State_Covered)
        {
            for (u16 j = 0; j < BOSSF_BARRIER_COUNT; j++)
            {
                if (worker->visible[j] != 0)
                {
                    MTX_RotY33(&work->obj_3d->ani.work.rotation.nnMtx, FX_SinIdx(worker->angle[j]), FX_CosIdx(worker->angle[j]));
                    work->position = worker->position[j];
                    work->position = cannon->position;
                    work->position.y -= worker->height[j];
                    NNS_G3dMdlSetMdlAlphaAll(work->obj_3d->ani.renderObj.resMdl, worker->alpha[j]);
                    work->scale.x = work->scale.y = work->scale.z = worker->scale[j];
                    StageTask__Draw(work);
                    work->displayFlag |= DISPLAY_FLAG_DISABLE_UPDATE;
                }
            }
        }
    }

    work->position = saved;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x14
	bl GetCurrentTaskWork_
	mov r8, r0
	add r0, r8, #0x44
	ldr r9, [r8, #0x124]
	add r4, sp, #8
	ldmia r0, {r0, r1, r2}
	ldr r3, =BossFStage__Singleton
	stmia r4, {r0, r1, r2}
	ldr r0, [r3, #0]
	bl GetTaskWork_
	ldr r1, [r8, #0x20]
	tst r1, #0x20
	addne sp, sp, #0x14
	ldmneia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	bic r1, r1, #0x1000
	str r1, [r8, #0x20]
	ldr r1, [r0, #0x374]
	ldr r0, [r0, #0x370]
	str r1, [sp]
	str r0, [sp, #4]
	mov r11, #0
_02174344:
	add r1, sp, #0
	ldr r2, [r1, r11, lsl #2]
	ldr r0, =BossFShipCannon__State_Covered
	ldr r1, [r2, #0xf4]
	cmp r1, r0
	bne _02174420
	ldr r7, =FX_SinCosTable_
	mov r10, #0
	add r6, r8, #0x44
	add r5, r2, #0x44
	mov r4, #0xc
_02174370:
	add r1, r9, r10, lsl #1
	ldrh r0, [r1, #0x30]
	cmp r0, #0
	beq _0217440C
	ldrh r0, [r1, #0x34]
	ldr r3, [r8, #0x12c]
	mov r0, r0, asr #4
	mov r0, r0, lsl #1
	mov r1, r0, lsl #1
	add r0, r7, r0, lsl #1
	ldrsh r1, [r7, r1]
	ldrsh r2, [r0, #2]
	add r0, r3, #0x24
	bl MTX_RotY33_
	mla r0, r10, r4, r9
	add r0, r0, #0x38
	ldmia r0, {r0, r1, r2}
	stmia r6, {r0, r1, r2}
	add ip, r9, r10, lsl #2
	add r3, r9, r10, lsl #1
	ldmia r5, {r0, r1, r2}
	stmia r6, {r0, r1, r2}
	ldr r0, [ip, #8]
	ldr r1, [r8, #0x48]
	sub r0, r1, r0
	str r0, [r8, #0x48]
	ldrh r1, [r3, #0x2c]
	ldr r0, [r8, #0x12c]
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlAlphaAll
	ldr r1, [r9, r10, lsl #2]
	mov r0, r8
	str r1, [r8, #0x38]
	str r1, [r8, #0x3c]
	str r1, [r8, #0x40]
	bl StageTask__Draw
	ldr r0, [r8, #0x20]
	orr r0, r0, #0x1000
	str r0, [r8, #0x20]
_0217440C:
	add r0, r10, #1
	mov r0, r0, lsl #0x10
	mov r10, r0, lsr #0x10
	cmp r10, #2
	blo _02174370
_02174420:
	add r0, r11, #1
	mov r0, r0, lsl #0x10
	mov r11, r0, lsr #0x10
	cmp r11, #2
	blo _02174344
	add r0, sp, #8
	add r3, r8, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFBarrier__Action_Rise(StageTask *work)
{
#ifdef NON_MATCHING
    BossFBarrierWorker *worker = GetStageTaskWorker(work, BossFBarrierWorker);

    SetTaskState(work, BossFBarrier__State_Rise);
    work->userTimer = 0;

    for (u16 i = 0; i < BOSSF_BARRIER_COUNT; i++)
    {
        worker->alpha[i]    = 0x14;
        worker->angle[i]    = i * 0x8000;
        worker->height[i]   = i * 0x58000;
        worker->speed[i]    = 0x1000;
        worker->time[i]     = 0;
        worker->accel[i]    = 0x1000;
        worker->maxSpeed[i] = 0x1000;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	ldr r6, [r0, #0x124]
	ldr r1, =BossFBarrier__State_Rise
	mov r7, #0
	str r1, [r0, #0xf4]
	str r7, [r0, #0x2c]
	mov r5, #0x14
	mov r3, #0x1000
	mov r2, r7
	mov r0, #0x58000
_02174480:
	mul lr, r7, r0
	add r4, r6, r7, lsl #1
	add r1, r7, #1
	strh r5, [r4, #0x2c]
	mov ip, r7, lsl #0xf
	strh ip, [r4, #0x34]
	add ip, r6, r7, lsl #2
	str lr, [ip, #8]
	str r3, [ip, #0x10]
	strh r2, [r4, #0x28]
	mov r1, r1, lsl #0x10
	str r3, [ip, #0x18]
	mov r7, r1, lsr #0x10
	str r3, [ip, #0x20]
	cmp r7, #2
	blo _02174480
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// the barriers rise one after the other, taking turns to show
NONMATCH_FUNC void BossFBarrier__State_Rise(StageTask *work)
{
#ifdef NON_MATCHING
    BossFBarrierWorker *worker = GetStageTaskWorker(work, BossFBarrierWorker);
    BossFStage *stage          = TaskGetWork(BossFStage__Singleton, BossFStage);

    if ((stage->flags & BOSSFSTAGE_FLAG_NO_ACTIONS) != 0)
    {
        work->flag |= 4;
        return;
    }

    BossFShipLight__HandleVisibility(work, TRUE);

    if (stage->shipCannon[1]->objWork.state == (StageTaskState)BossFShipCannon__State_Covered
        || stage->shipCannon[0]->objWork.state == (StageTaskState)BossFShipCannon__State_Covered)
    {
        for (u16 i = 0; i < BOSSF_BARRIER_COUNT; i++)
        {
            if (worker->alpha[i] == 1)
            {
                worker->alpha[i]    = 0x14;
                worker->speed[i]    = 0x1000;
                worker->accel[i]    = 0x1000;
                worker->maxSpeed[i] = 0x1000;
                worker->height[i]   = 0x8000;
                worker->scale[i]    = 0xB00;
                worker->time[i]     = 0;
            }

            worker->scale[i] = 0xA80 - MultiplyFX(SinFX((u16)(worker->time[i] << 11)) >> 1, 0x180);

            // ObjDispRand, written out: the compiler doesn't put it in place here
            _obj_disp_rand   = (u32)(1663525 * (s32)_obj_disp_rand + 1013904223);
            worker->angle[i] = _obj_disp_rand >> 16;

            worker->speed[i] = ObjSpdUpSet(worker->speed[i], worker->accel[i], worker->maxSpeed[i]);
            worker->height[i] += worker->speed[i];
            worker->time[i]++;

            if (worker->height[i] > 0x6C000)
            {
                s32 alpha = 0x1F - (((worker->height[i] >> 12) - 0x6C) >> 1);
                if (alpha < 1)
                    alpha = 1;
                if (worker->alpha[i] > alpha)
                    worker->alpha[i] = alpha;
            }

            worker->visible[i] = FALSE;
            if (((work->userTimer >> 1) & 1) == i)
                worker->visible[i] = TRUE;
        }
    }
    else
    {
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    }

    work->userTimer++;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	ldr r1, =BossFStage__Singleton
	mov r7, r0
	ldr r0, [r1, #0]
	ldr r5, [r7, #0x124]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x384]
	tst r0, #0x10
	beq _02174500
	ldr r0, [r7, #0x18]
	orr r0, r0, #4
	str r0, [r7, #0x18]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_02174500:
	mov r0, r7
	mov r1, #1
	bl BossFShipLight__HandleVisibility
	ldr r0, [r4, #0x374]
	ldr r1, =BossFShipCannon__State_Covered
	ldr r0, [r0, #0xf4]
	cmp r0, r1
	ldrne r0, [r4, #0x370]
	ldrne r0, [r0, #0xf4]
	cmpne r0, r1
	bne _021746A0
	ldr r9, =_obj_disp_rand
	mov r6, #0
	mov r4, #0x14
	mov r11, #0x1000
	mov r8, #0x180
_02174540:
	add r2, r5, r6, lsl #1
	ldrh r0, [r2, #0x2c]
	cmp r0, #1
	bne _0217457C
	strh r4, [r2, #0x2c]
	add r1, r5, r6, lsl #2
	str r11, [r1, #0x10]
	str r11, [r1, #0x18]
	str r11, [r1, #0x20]
	mov r0, #0x8000
	str r0, [r1, #8]
	mov r0, #0xb00
	str r0, [r5, r6, lsl #2]
	mov r0, #0
	strh r0, [r2, #0x28]
_0217457C:
	add r3, r5, r6, lsl #1
	ldrh r0, [r3, #0x28]
	add r2, r5, r6, lsl #2
	mov r0, r0, lsl #0x1b
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r1, r0, lsl #2
	ldr r0, =FX_SinCosTable_
	ldrsh r0, [r0, r1]
	mov ip, r0, asr #1
	mov r0, #0
	umull r10, lr, ip, r8
	mla lr, ip, r0, lr
	mov r1, ip, asr #0x1f
	mla lr, r1, r8, lr
	mov r0, #0x800
	adds r1, r10, r0
	mov r0, #0
	adc r0, lr, r0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	rsb r0, r1, #0xa80
	str r0, [r5, r6, lsl #2]
	ldr r10, [r9, #0]
	ldr r1, =0x00196225
	ldr r0, =0x3C6EF35F
	mla r0, r10, r1, r0
	str r0, [r9]
	mov r0, r0, lsr #0x10
	strh r0, [r3, #0x34]
	ldr r0, [r2, #0x10]
	ldr r1, [r2, #0x18]
	ldr r2, [r2, #0x20]
	bl ObjSpdUpSet
	add r1, r5, r6, lsl #2
	str r0, [r1, #0x10]
	ldr r3, [r1, #8]
	add r2, r5, r6, lsl #1
	add r0, r3, r0
	str r0, [r1, #8]
	ldrh r0, [r2, #0x28]
	add r0, r0, #1
	strh r0, [r2, #0x28]
	ldr r0, [r1, #8]
	cmp r0, #0x6c000
	ble _02174664
	mov r0, r0, asr #0xc
	sub r0, r0, #0x6c
	mov r0, r0, asr #1
	rsb r2, r0, #0x1f
	add r1, r5, r6, lsl #1
	cmp r2, #1
	ldrh r0, [r1, #0x2c]
	movlt r2, #1
	cmp r0, r2
	strgth r2, [r1, #0x2c]
_02174664:
	add r1, r5, r6, lsl #1
	mov r0, #0
	strh r0, [r1, #0x30]
	ldr r0, [r7, #0x2c]
	mov r0, r0, asr #1
	and r0, r0, #1
	cmp r0, r6
	moveq r0, #1
	streqh r0, [r1, #0x30]
	add r0, r6, #1
	mov r0, r0, lsl #0x10
	mov r6, r0, lsr #0x10
	cmp r6, #2
	blo _02174540
	b _021746AC
_021746A0:
	ldr r0, [r7, #0x20]
	orr r0, r0, #0x20
	str r0, [r7, #0x20]
_021746AC:
	ldr r0, [r7, #0x2c]
	add r0, r0, #1
	str r0, [r7, #0x2c]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// a row of bombs that sweeps the deck from a ship cannon
NONMATCH_FUNC StageTask *BossFFX__CreateBombSweep(StageTask *cannon)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_HAZARD, TASK_GROUP(2));
    StageTask__SetType(work, 6);
    SetTaskPauseLevel(work->taskRef, 0);
    work->flag |= 0x10;
    work->displayFlag |= 0x1A0;
    work->moveFlag |= 0x100;
    StageTask__SetParent(work, cannon, 0);
    work->position = cannon->position;

    StageTask__InitCollider(work, NULL, 0, 0);
    OBS_RECT_WORK *collider = StageTask__GetCollider(work, 0);
    ObjRect__SetAttackStat(collider, 2, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetDefenceStat(collider, 0xFFFF, 0);
    ObjRect__SetBox2D(&collider->rect, (s16)(BossFStage__GetPhase() * -6 - 0x30), -0x2E, -0x10, 0);
    collider->parent     = work;
    collider->groupFlags = 0x102;
    BossFFX__Action_BombSweep(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	mov r0, #0x1500
	mov r1, #2
	bl CreateStageTaskEx_
	mov r5, r0
	mov r1, #6
	bl StageTask__SetType
	ldr r0, [r5, #0x120]
	mov r1, #0
	bl SetTaskPauseLevel
	ldr r1, [r5, #0x18]
	mov r0, r5
	orr r1, r1, #0x10
	str r1, [r5, #0x18]
	ldr r2, [r5, #0x20]
	mov r1, r4
	orr r2, r2, #0x1a0
	str r2, [r5, #0x20]
	ldr r3, [r5, #0x1c]
	mov r2, #0
	orr r3, r3, #0x100
	str r3, [r5, #0x1c]
	bl StageTask__SetParent
	add r0, r4, #0x44
	add r3, r5, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r5
	mov r1, #0
	mov r2, r1
	mov r3, r1
	bl StageTask__InitCollider
	mov r0, r5
	mov r1, #0
	bl StageTask__GetCollider
	mov r4, r0
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	mov r0, r4
	ldr r1, =0x0000FFFF
	mov r2, #0
	bl ObjRect__SetDefenceStat
	bl BossFStage__GetPhase
	mov r2, r0
	mov r3, #0
	str r3, [sp]
	mov r0, r4
	sub r1, r3, #6
	mul r1, r2, r1
	sub r1, r1, #0x30
	mov r1, r1, lsl #0x10
	mov r1, r1, asr #0x10
	sub r2, r3, #0x2e
	sub r3, r3, #0x10
	bl ObjRect__SetBox2D
	str r5, [r4, #0x1c]
	ldr r1, =0x00000102
	mov r0, r5
	strh r1, [r4, #0x34]
	bl BossFFX__Action_BombSweep
	mov r0, r5
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// starts beside the cannon, towards the middle
NONMATCH_FUNC void BossFFX__Action_BombSweep(StageTask *work)
{
#ifdef NON_MATCHING
    GameObjectTask *cannon = (GameObjectTask *)work->parentObj;

    SetTaskState(work, BossFFX__State_BombSweep);

    if (BossF__IsLeftPart(cannon))
    {
        work->position.x += 0x98000;
    }
    else
    {
        work->position.x -= 0x98000;
        work->displayFlag |= DISPLAY_FLAG_FLIP_X;
    }

    work->position.z = 0;
    work->velocity.x = 0x4800;
    work->velocity.x += BossFStage__GetPhase() << 11;
    if (!BossF__IsLeftPart(cannon))
        work->velocity.x = -work->velocity.x;
    work->userTimer = 0;
    ShakeScreen(6);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x11c]
	ldr r1, =BossFFX__State_BombSweep
	mov r0, r4
	str r1, [r5, #0xf4]
	bl BossF__IsLeftPart
	cmp r0, #0
	ldr r0, [r5, #0x44]
	addne r0, r0, #0x98000
	strne r0, [r5, #0x44]
	bne _02174820
	sub r0, r0, #0x98000
	str r0, [r5, #0x44]
	ldr r0, [r5, #0x20]
	orr r0, r0, #1
	str r0, [r5, #0x20]
_02174820:
	mov r0, #0
	str r0, [r5, #0x4c]
	mov r0, #0x4800
	str r0, [r5, #0x98]
	bl BossFStage__GetPhase
	ldr r1, [r5, #0x98]
	add r1, r1, r0, lsl #11
	mov r0, r4
	str r1, [r5, #0x98]
	bl BossF__IsLeftPart
	cmp r0, #0
	ldreq r0, [r5, #0x98]
	mov r1, #0
	rsbeq r0, r0, #0
	streq r0, [r5, #0x98]
	mov r0, #6
	str r1, [r5, #0x2c]
	bl ShakeScreen
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFFX__State_BombSweep(StageTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage = TaskGetWork(BossFStage__Singleton, BossFStage);

    if ((work->userTimer & 7) == 0)
    {
        BossF__PlaySfx(work, 0x99);
        BossFX__CreateTitanBomb(BOSSFX2D_FLAG_NONE, work->position.x, -0x4000 - work->position.y, work->position.z + 0x4000);
    }

    if (work->velocity.x < 0)
    {
        fx32 left = (stage->flags & BOSSFSTAGE_FLAG_CANNON_A) != 0 ? 0xB4000 : 0;
        if (work->position.x <= left)
            work->flag |= 4;
    }
    else
    {
        fx32 right = (stage->flags & BOSSFSTAGE_FLAG_CANNON_B) != 0 ? 0x23C000 : 0x2F0000;
        if (work->position.x >= right)
            work->flag |= 4;
    }

    work->userTimer++;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r1, =BossFStage__Singleton
	mov r4, r0
	ldr r0, [r1, #0]
	bl GetTaskWork_
	ldr r1, [r4, #0x2c]
	mov r5, r0
	tst r1, #7
	bne _021748C0
	mov r0, r4
	mov r1, #0x99
	bl BossF__PlaySfx
	ldr r3, [r4, #0x4c]
	mov r0, #0
	ldr ip, [r4, #0x48]
	sub r2, r0, #0x4000
	ldr r1, [r4, #0x44]
	sub r2, r2, ip
	add r3, r3, #0x4000
	bl BossFX__CreateTitanBomb
_021748C0:
	ldr r0, [r4, #0x98]
	cmp r0, #0
	ldr r0, [r5, #0x384]
	bge _021748F8
	tst r0, #2
	mov r1, #0
	ldr r0, [r4, #0x44]
	movne r1, #0xb4000
	cmp r0, r1
	bgt _02174918
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	b _02174918
_021748F8:
	tst r0, #4
	mov r1, #0x2f0000
	ldr r0, [r4, #0x44]
	movne r1, #0x23c000
	cmp r0, r1
	ldrge r0, [r4, #0x18]
	orrge r0, r0, #4
	strge r0, [r4, #0x18]
_02174918:
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	str r0, [r4, #0x2c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the player touches an object that can be sent back
NONMATCH_FUNC void BossFHazard__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Player *player  = (Player *)rect1->parent;
    StageTask *work = rect2->parent;

    if (player->objWork.objType != 1)
        return;

    work->flag |= 2;
    BossFHazard__Action_Knocked(work, &player->objWork);

    if (player->objWork.move.y > -0x2000)
    {
        Player__Action_DestroyAttackRecoil(player);
        BossFStage__LockPlayer();
    }

    work->hitstopTimer = work->shakeTimer = 0x8000;
    player->objWork.hitstopTimer = player->objWork.shakeTimer = work->shakeTimer;

    fx32 x = ObjRect__HitCenterX(rect2, rect1);
    fx32 y = ObjRect__HitCenterY(rect2, rect1);
    BossFX__CreateHitB(1, x, -y, work->position.z);
    PlaySfxEx(work->sequencePlayerPtr, -1, -1, -1, 0, 0x28);
    ProcessSpatialSfx(work->sequencePlayerPtr, &work->position);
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
	ldr r1, [r4, #0x18]
	mov r0, r4
	orr r2, r1, #2
	mov r1, r5
	str r2, [r4, #0x18]
	bl BossFHazard__Action_Knocked
	mov r0, #0x2000
	ldr r1, [r5, #0xc0]
	rsb r0, r0, #0
	cmp r1, r0
	ble _0217498C
	mov r0, r5
	bl Player__Action_DestroyAttackRecoil
	bl BossFStage__LockPlayer
_0217498C:
	mov r0, #0x8000
	str r0, [r4, #4]
	str r0, [r4, #8]
	ldr r2, [r4, #4]
	mov r0, r6
	str r2, [r5, #4]
	mov r1, r7
	str r2, [r5, #8]
	bl ObjRect__HitCenterX
	mov r5, r0
	mov r0, r6
	mov r1, r7
	bl ObjRect__HitCenterY
	rsb r2, r0, #0
	ldr r3, [r4, #0x4c]
	mov r1, r5
	mov r0, #1
	bl BossFX__CreateHitB
	mov r0, #0
	str r0, [sp]
	mov r0, #0x28
	sub r1, r0, #0x29
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, [r4, #0x138]
	add r1, r4, #0x44
	bl ProcessSpatialSfx
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// what a knocked object hits: it blows up on the robot's targets
NONMATCH_FUNC void BossFHazard__OnHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    StageTask *target = rect2->parent;
    StageTask *work   = rect1->parent;

    if (target->objType == 2 || work->objType == 3)
    {
        u16 id = ((GameObjectTask *)target)->mapObject->id;
        if (id == BOSSF_ITEM_BOMB_A || id == BOSSF_ITEM_BOMB_B)
        {
            BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, work->position.x, -work->position.y, work->position.z);
            work->flag |= 0xA;
        }
        else
        {
            ObjRect__FuncNoHit(rect1, rect2);
        }
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r3, [r1, #0x1c]
	ldr r4, [r0, #0x1c]
	ldrh r2, [r3, #0]
	cmp r2, #2
	ldrneh r2, [r4, #0]
	cmpne r2, #3
	ldmneia sp!, {r4, pc}
	ldr r3, [r3, #0x340]
	ldr r2, =0x00000139
	ldrh r3, [r3, #2]
	cmp r3, r2
	cmpne r3, #0x13c
	bne _02174A6C
	ldr r0, [r4, #0x48]
	ldr r1, [r4, #0x44]
	rsb r2, r0, #0
	ldr r3, [r4, #0x4c]
	mov r0, #0
	bl BossFX__CreateBomb
	ldr r0, [r4, #0x18]
	orr r0, r0, #0xa
	str r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
_02174A6C:
	bl ObjRect__FuncNoHit
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// sends the object flying away from the player
NONMATCH_FUNC void BossFHazard__Action_Knocked(StageTask *work, StageTask *player)
{
#ifdef NON_MATCHING
    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

    OBS_RECT_WORK *solid = &((GameObjectTask *)work)->colliders[1];
    solid->flag          = (solid->flag & ~4) | 0x800;

    if (((GameObjectTask *)work)->mapObject->id == BOSSF_ITEM_RETURNING)
    {
        BossFHazard__Action_Returned(work);
        return;
    }

    SetTaskState(work, BossFHazard__State_Knocked);

    OBS_RECT_WORK *collider = &((GameObjectTask *)work)->colliders[0];
    collider->groupFlags    = 0x201;
    ObjRect__SetOnAttack(collider, BossFHazard__OnHit);
    ObjRect__SetAttackStat(collider, 1, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetDefenceStat(collider, 0xFFFF, 0);
    ObjRect__SetOnDefend(collider, NULL);
    work->flag &= ~2;

    work->dir.z = FX_Atan2Idx(work->position.y - player->position.y, work->position.x - player->position.x);

    fx32 speed = ((MATH_ABS(player->move.x) + MATH_ABS(player->move.y)) >> 1) + 0x8000;
    if (speed > 0xF000)
        speed = 0xF000;

    work->velocity.x = MultiplyFX(speed << 1, CosFX(work->dir.z));
    work->velocity.y = MultiplyFX(speed >> 2, SinFX(work->dir.z));
    work->velocity.x += player->move.x;

    if (work->velocity.x >= 0 && work->velocity.x < 0x4000)
        work->velocity.x = 0x4000;
    if (work->velocity.x < 0 && work->velocity.x > -0x4000)
        work->velocity.x = -0x4000;

    work->userTimer = 0;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r3, [r6, #0x20]
	ldr r2, =0x0000013E
	bic r3, r3, #0x20
	str r3, [r6, #0x20]
	ldr r3, [r6, #0x270]
	mov r5, r1
	bic r3, r3, #4
	orr r3, r3, #0x800
	str r3, [r6, #0x270]
	ldr r3, [r6, #0x340]
	ldrh r3, [r3, #2]
	cmp r3, r2
	bne _02174ABC
	bl BossFHazard__Action_Returned
	ldmia sp!, {r4, r5, r6, pc}
_02174ABC:
	ldr r0, =BossFHazard__State_Knocked
	add r4, r6, #0x218
	str r0, [r6, #0xf4]
	add r0, r2, #0xc3
	strh r0, [r4, #0x34]
	ldr r3, =BossFHazard__OnHit
	mov r0, r4
	mov r1, #1
	mov r2, #0x40
	str r3, [r4, #0x20]
	bl ObjRect__SetAttackStat
	ldr r1, =0x0000FFFF
	mov r0, r4
	mov r2, #0
	bl ObjRect__SetDefenceStat
	mov r0, #0
	str r0, [r4, #0x24]
	ldr r0, [r6, #0x18]
	bic r0, r0, #2
	str r0, [r6, #0x18]
	ldr r3, [r6, #0x48]
	ldr r0, [r5, #0x48]
	ldr r2, [r6, #0x44]
	ldr r1, [r5, #0x44]
	sub r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	strh r0, [r6, #0x34]
	ldr r0, [r5, #0xc0]
	ldr r2, [r5, #0xbc]
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r2, #0
	rsblt r2, r2, #0
	add r0, r2, r0
	mov r1, #0x8000
	add r1, r1, r0, asr #1
	ldrh r0, [r6, #0x34]
	cmp r1, #0xf000
	movgt r1, #0xf000
	mov r0, r0, asr #4
	mov r0, r0, lsl #1
	add r0, r0, #1
	mov r3, r1, lsl #1
	ldr r2, =FX_SinCosTable_
	mov r0, r0, lsl #1
	ldrsh r0, [r2, r0]
	mov r1, r1, asr #2
	smull r4, r0, r3, r0
	adds r3, r4, #0x800
	adc r0, r0, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r0, lsl #20
	str r3, [r6, #0x98]
	ldrh r0, [r6, #0x34]
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r0, [r2, r0]
	smull r2, r0, r1, r0
	adds r1, r2, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r6, #0x9c]
	ldr r1, [r6, #0x98]
	ldr r0, [r5, #0xbc]
	adds r0, r1, r0
	str r0, [r6, #0x98]
	bmi _02174BDC
	cmp r0, #0x4000
	movlt r0, #0x4000
	strlt r0, [r6, #0x98]
_02174BDC:
	ldr r1, [r6, #0x98]
	cmp r1, #0
	bge _02174BF8
	mov r0, #0x4000
	rsb r0, r0, #0
	cmp r1, r0
	strgt r0, [r6, #0x98]
_02174BF8:
	mov r0, #0
	str r0, [r6, #0x2c]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// spins away until it blows up
NONMATCH_FUNC void BossFHazard__State_Knocked(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer++;
    if (work->userTimer > 60 || work->position.y > BOSSF_GRAB_FLOOR)
    {
        BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, work->position.x, -work->position.y, work->position.z);
        work->flag |= 4;
        return;
    }

    work->dir.x += 0x800;
    work->dir.y += 0x400;
    MTX_RotX33(&work->obj_3d->ani.work.rotation.nnMtx, FX_SinIdx(work->dir.x), FX_CosIdx(work->dir.x));
    MtxFx33 mtxTurn;
    MTX_RotY33(&mtxTurn, FX_SinIdx(work->dir.y), FX_CosIdx(work->dir.y));
    MTX_Concat33((MtxFx33 *)&work->obj_3d->ani.work.rotation, &mtxTurn, (MtxFx33 *)&work->obj_3d->ani.work.rotation);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x24
	mov r4, r0
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	str r0, [r4, #0x2c]
	cmp r0, #0x3c
	ldrle r0, [r4, #0x48]
	cmple r0, #0x740000
	ble _02174C6C
	ldr r0, [r4, #0x48]
	ldr r1, [r4, #0x44]
	rsb r2, r0, #0
	ldr r3, [r4, #0x4c]
	mov r0, #0
	bl BossFX__CreateBomb
	ldr r0, [r4, #0x18]
	add sp, sp, #0x24
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r3, r4, pc}
_02174C6C:
	ldrh r0, [r4, #0x30]
	ldr r2, =FX_SinCosTable_
	add r0, r0, #0x800
	strh r0, [r4, #0x30]
	ldrh r0, [r4, #0x32]
	add r0, r0, #0x400
	strh r0, [r4, #0x32]
	ldrh r0, [r4, #0x30]
	ldr r3, [r4, #0x12c]
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotX33_
	ldrh r1, [r4, #0x32]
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
	ldr r2, [r4, #0x12c]
	add r1, sp, #0
	add r0, r2, #0x24
	add r2, r2, #0x24
	bl MTX_Concat33
	add sp, sp, #0x24
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// flies back at the robot's weak point
NONMATCH_FUNC void BossFHazard__Action_Returned(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, BossFHazard__State_Returned);

    OBS_RECT_WORK *collider = &((GameObjectTask *)work)->colliders[0];
    collider->groupFlags    = 0x201;
    ObjRect__SetOnAttack(collider, BossFHazard__OnHit);
    ObjRect__SetAttackStat(collider, 2, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetDefenceStat(collider, 0xFFFF, 0);
    ObjRect__SetOnDefend(collider, NULL);

    VecFx32 camUp   = { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(1.0), FLOAT_TO_FX32(0.0) };
    VecFx32 forward = { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(16.0) };
    VecFx32 from    = work->position;
    VecFx32 to;
    BossFStage__GetWeakPointPosition(&to);

    FXMatrix43 mtxLook;
    VecMath__LookAt(&from, &to, &camUp, &mtxLook);
    MtxFx33 mtxAim;
    MI_Copy36B(&mtxLook, &mtxAim);
    MTX_MultVec33(&forward, &mtxAim, &work->velocity);
    work->userTimer = 0;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x84
	ldr r1, =BossFHazard__State_Returned
	mov r5, r0
	str r1, [r5, #0xf4]
	ldr r0, =0x00000201
	add r4, r5, #0x218
	strh r0, [r4, #0x34]
	ldr r3, =BossFHazard__OnHit
	mov r0, r4
	mov r1, #2
	mov r2, #0x40
	str r3, [r4, #0x20]
	bl ObjRect__SetAttackStat
	ldr r1, =0x0000FFFF
	mov r0, r4
	mov r2, #0
	bl ObjRect__SetDefenceStat
	mov r1, #0
	ldr r0, =_02179060
	str r1, [r4, #0x24]
	add r3, sp, #0x60
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, =_02179084
	add r3, sp, #0x54
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r0, r5, #0x44
	add r3, sp, #0x6c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r0, sp, #0x78
	bl BossFStage__GetWeakPointPosition
	add r0, sp, #0x6c
	add r1, sp, #0x78
	add r2, sp, #0x60
	add r3, sp, #0x24
	bl VecMath__LookAt
	add r0, sp, #0x24
	add r1, sp, #0
	bl MI_Copy36B
	add r0, sp, #0x54
	add r1, sp, #0
	add r2, r5, #0x98
	bl MTX_MultVec33
	mov r0, #0
	str r0, [r5, #0x2c]
	add sp, sp, #0x84
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFHazard__State_Returned(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer++;
    if (work->userTimer > 120)
    {
        BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, work->position.x, -work->position.y, work->position.z);
        work->flag |= 4;
        return;
    }

    if (work->userTimer == 6)
        work->flag &= ~2;

    work->dir.x += 0x800;
    work->dir.y += 0x400;
    MTX_RotX33(&work->obj_3d->ani.work.rotation.nnMtx, FX_SinIdx(work->dir.x), FX_CosIdx(work->dir.x));
    MtxFx33 mtxTurn;
    MTX_RotY33(&mtxTurn, FX_SinIdx(work->dir.y), FX_CosIdx(work->dir.y));
    MTX_Concat33((MtxFx33 *)&work->obj_3d->ani.work.rotation, &mtxTurn, (MtxFx33 *)&work->obj_3d->ani.work.rotation);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x24
	mov r4, r0
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	str r0, [r4, #0x2c]
	cmp r0, #0x78
	ble _02174E2C
	ldr r0, [r4, #0x48]
	ldr r1, [r4, #0x44]
	rsb r2, r0, #0
	ldr r3, [r4, #0x4c]
	mov r0, #0
	bl BossFX__CreateBomb
	ldr r0, [r4, #0x18]
	add sp, sp, #0x24
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r3, r4, pc}
_02174E2C:
	cmp r0, #6
	ldreq r0, [r4, #0x18]
	ldr r2, =FX_SinCosTable_
	biceq r0, r0, #2
	streq r0, [r4, #0x18]
	ldrh r0, [r4, #0x30]
	add r0, r0, #0x800
	strh r0, [r4, #0x30]
	ldrh r0, [r4, #0x32]
	add r0, r0, #0x400
	strh r0, [r4, #0x32]
	ldrh r0, [r4, #0x30]
	ldr r3, [r4, #0x12c]
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotX33_
	ldrh r1, [r4, #0x32]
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
	ldr r2, [r4, #0x12c]
	add r1, sp, #0
	add r0, r2, #0x24
	add r2, r2, #0x24
	bl MTX_Concat33
	add sp, sp, #0x24
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}
