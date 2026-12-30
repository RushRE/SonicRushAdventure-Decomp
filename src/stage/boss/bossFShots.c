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

#define BOSSF_MODEL_SCALE        0x34CC // size of every model of the fight (3.3)
#define BOSSF_PRIORITY_EFFECT    (TASK_PRIORITY_UPDATE_LIST_START + 0x1A00)
#define BOSSF_PRIORITY_TARGET    (TASK_PRIORITY_UPDATE_LIST_START + 0x4800)
#define BOSSF_PRIORITY_BLAST     (TASK_PRIORITY_UPDATE_LIST_START + 0x1500)
#define BOSSF_WAVE_COUNT         4 // waves left behind the player
#define BOSSF_SPARK_COUNT        32
#define BOSSF_SPARK_DONE         (-100)
#define BOSSF_MISSILE_LANE_X     0x53000 // x of the first lane a missile falls in
#define BOSSF_MISSILE_LANE_WIDTH 0x32000

// --------------------
// STRUCTS
// --------------------

typedef struct BossFSparkWorker_
{
    VecFx32 position[BOSSF_SPARK_COUNT];
    VecFx32 prevPosition[BOSSF_SPARK_COUNT];
    s16 timer[BOSSF_SPARK_COUNT];
} BossFSparkWorker;

typedef struct BossFBeamWorker_
{
    s16 points[4][2]; // corners of the beam's hit area, around its origin
    u16 angle;
} BossFBeamWorker;

// --------------------
// VARIABLES
// --------------------

// one line of a spark, as commands for the geometry engine
#ifdef NON_MATCHING
const u8 BossF__sSparkDL[] = { 64, 36, 36, 36, 0, 0, 0, 0, 0, 0, 0, 0, 64, 0, 1, 4, 0, 0, 0, 0, 65, 0, 0, 0 };
#else
extern const u8 BossF__sSparkDL[];
#endif

// --------------------
// FUNCTIONS
// --------------------

void BossFBlast__Draw(void);
void BossFHazard__OnHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);

// a missile waits for its turn to take off
NONMATCH_FUNC void BossFMissile__Action_Init(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, BossFMissile__State_Launch);
    work->dir.x     = 0xC000;
    work->userTimer = ((GameObjectTask *)work)->mapObject->left + 1;
    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    work->moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
#else
    // clang-format off
	ldr r2, =BossFMissile__State_Launch
	mov r1, #0xc000
	str r2, [r0, #0xf4]
	strh r1, [r0, #0x30]
	ldr r1, [r0, #0x340]
	ldrsb r1, [r1, #6]
	add r1, r1, #1
	str r1, [r0, #0x2c]
	ldr r1, [r0, #0x20]
	orr r1, r1, #0x20
	str r1, [r0, #0x20]
	ldr r1, [r0, #0x1c]
	orr r1, r1, #0x2000
	str r1, [r0, #0x1c]
	bx lr
// clang-format on
#endif
}

// climbs off the screen towards its lane
NONMATCH_FUNC void BossFMissile__State_Launch(StageTask *work)
{
#ifdef NON_MATCHING
    struct
    {
        MtxFx33 roll;
        MtxFx33 launch;
    } mtx; // in one struct for their places on the stack
    if (work->userTimer != 0)
    {
        if (--work->userTimer != 0)
            return;

        MTX_RotX33(&mtx.launch, SinFX(FLOAT_DEG_TO_IDX(90.0)), CosFX(FLOAT_DEG_TO_IDX(90.0)));
        BossFX3D *flash = BossFX__CreateTitanFlashC(BOSSFX3D_FLAG_NONE, work->position.x, 0x38000 - work->position.y, work->position.z, (FXMatrix33 *)&mtx.launch);
        if (flash != NULL)
        {
            flash->state                       = (BossFX3DState)BossFFX__State_VisibleUpper;
            flash->aniModel.ani.speedMultiplier = 0x2000;
        }

        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        work->moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
        BossF__PlaySfx(work, 0x126);
    }

    fx32 laneX = ((GameObjectTask *)work)->mapObject->top * BOSSF_MISSILE_LANE_WIDTH + BOSSF_MISSILE_LANE_X;
    if (work->position.x < laneX)
        work->velocity.x = ObjSpdUpSet(work->velocity.x, 0x80, 0x3000);
    if (work->position.x > laneX)
        work->velocity.x = ObjSpdUpSet(work->velocity.x, -0x80, 0x3000);

    if (work->position.z < -0x190000)
        work->dir.x = ObjRoopMove16(work->dir.x, 0xF000, 0x140);

    MTX_RotX33(&work->obj_3d->ani.work.rotation.nnMtx, FX_SinIdx(work->dir.x), FX_CosIdx(work->dir.x));

    u16 roll = (-work->velocity.x << 14) >> 16;
    MTX_RotZ33(&mtx.roll, FX_SinIdx(roll), FX_CosIdx(roll));
    MTX_Concat33((MtxFx33 *)&work->obj_3d->ani.work.rotation, &mtx.roll, (MtxFx33 *)&work->obj_3d->ani.work.rotation);

    work->velocity.y = MultiplyFX(SinFX(work->dir.x), FLOAT_TO_FX32(8.0));
    work->velocity.z = MultiplyFX(CosFX(work->dir.x), FLOAT_TO_FX32(8.0));

    if (work->position.y < 0x226000)
    {
        BossFMissile__Action_Fall(work);
    }
    else if (work->position.z >= -0x140001 && work->position.y < 0x2BC000)
    {
        BossFMissile__Action_Fall(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x4c
	mov r4, r0
	ldr r0, [r4, #0x2c]
	cmp r0, #0
	beq _02174FA8
	subs r0, r0, #1
	addne sp, sp, #0x4c
	str r0, [r4, #0x2c]
	ldmneia sp!, {r4, r5, pc}
	ldr r2, =FX_SinCosTable_+0x00001000
	add r0, sp, #0x28
	ldrsh r1, [r2, #0]
	ldrsh r2, [r2, #2]
	bl MTX_RotX33_
	add r1, sp, #0x28
	str r1, [sp]
	ldr r2, [r4, #0x48]
	ldr r1, [r4, #0x44]
	ldr r3, [r4, #0x4c]
	mov r0, #0
	rsb r2, r2, #0x38000
	bl BossFX__CreateTitanFlashC
	cmp r0, #0
	beq _02174F84
	ldr r2, =BossFFX__State_VisibleUpper
	mov r1, #0x2000
	str r2, [r0, #0x2e4]
	str r1, [r0, #0x280]
_02174F84:
	ldr r0, [r4, #0x20]
	ldr r1, =0x00000126
	bic r0, r0, #0x20
	str r0, [r4, #0x20]
	ldr r2, [r4, #0x1c]
	mov r0, r4
	bic r2, r2, #0x2000
	str r2, [r4, #0x1c]
	bl BossF__PlaySfx
_02174FA8:
	ldr r0, [r4, #0x340]
	mov r3, #0x53000
	ldrsb r2, [r0, #7]
	mov r0, #0x32000
	ldr r1, [r4, #0x44]
	mla r5, r2, r0, r3
	cmp r1, r5
	bge _02174FDC
	ldr r0, [r4, #0x98]
	mov r1, #0x80
	mov r2, #0x3000
	bl ObjSpdUpSet
	str r0, [r4, #0x98]
_02174FDC:
	ldr r0, [r4, #0x44]
	cmp r0, r5
	ble _02174FFC
	ldr r0, [r4, #0x98]
	mvn r1, #0x7f
	mov r2, #0x3000
	bl ObjSpdUpSet
	str r0, [r4, #0x98]
_02174FFC:
	mov r0, #0x190000
	ldr r1, [r4, #0x4c]
	rsb r0, r0, #0
	cmp r1, r0
	bge _02175024
	ldrh r0, [r4, #0x30]
	mov r1, #0xf000
	mov r2, #0x140
	bl ObjRoopMove16
	strh r0, [r4, #0x30]
_02175024:
	ldrh r0, [r4, #0x30]
	ldr r2, =FX_SinCosTable_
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
	ldr r0, [r4, #0x98]
	ldr r2, =FX_SinCosTable_
	rsb r0, r0, #0
	mov r0, r0, lsl #0xe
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
	add r0, sp, #4
	bl MTX_RotZ33_
	ldr r2, [r4, #0x12c]
	add r1, sp, #4
	add r0, r2, #0x24
	add r2, r2, #0x24
	bl MTX_Concat33
	ldrh r1, [r4, #0x30]
	ldr ip, =FX_SinCosTable_
	mov r0, #0x800
	mov r1, r1, asr #4
	mov r1, r1, lsl #2
	ldrsh r3, [ip, r1]
	ldr r1, =0x00226000
	mov r2, r3, asr #0x1f
	mov r2, r2, lsl #0xf
	adds lr, r0, r3, lsl #15
	orr r2, r2, r3, lsr #17
	adc r2, r2, #0
	mov r3, lr, lsr #0xc
	orr r3, r3, r2, lsl #20
	str r3, [r4, #0x9c]
	ldrh r2, [r4, #0x30]
	mov r2, r2, asr #4
	mov r2, r2, lsl #1
	add r2, r2, #1
	mov r2, r2, lsl #1
	ldrsh r3, [ip, r2]
	mov r2, r3, asr #0x1f
	mov r2, r2, lsl #0xf
	adds ip, r0, r3, lsl #15
	orr r2, r2, r3, lsr #17
	adc r0, r2, #0
	mov r2, ip, lsr #0xc
	orr r2, r2, r0, lsl #20
	str r2, [r4, #0xa0]
	ldr r2, [r4, #0x48]
	cmp r2, r1
	bge _02175138
	mov r0, r4
	bl BossFMissile__Action_Fall
	add sp, sp, #0x4c
	ldmia sp!, {r4, r5, pc}
_02175138:
	ldr r1, [r4, #0x4c]
	mvn r0, #0x140000
	cmp r1, r0
	addlt sp, sp, #0x4c
	ldmltia sp!, {r4, r5, pc}
	cmp r2, #0x2bc000
	addge sp, sp, #0x4c
	ldmgeia sp!, {r4, r5, pc}
	mov r0, r4
	bl BossFMissile__Action_Fall
	add sp, sp, #0x4c
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// drops into its lane from above the arena
NONMATCH_FUNC void BossFMissile__Action_Fall(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, BossFMissile__State_Fall);
    work->position.x = ((GameObjectTask *)work)->mapObject->top * BOSSF_MISSILE_LANE_WIDTH + BOSSF_MISSILE_LANE_X;
    work->position.y = 0x44C000;
    work->position.z = 0;
    work->groundVel  = 0;
    work->velocity.x = 0;
    work->velocity.y = 0x4000;
    work->velocity.z = 0;
    work->dir.x      = 0x4000;
    MTX_RotX33(&work->obj_3d->ani.work.rotation.nnMtx, SinFX(FLOAT_DEG_TO_IDX(90.0)), CosFX(FLOAT_DEG_TO_IDX(90.0)));
    work->flag &= ~2;

    MapObject *mapObject = ((GameObjectTask *)work)->mapObject;
    if (mapObject->width == 0)
        work->velocity.y += mapObject->height << 12;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =BossFMissile__State_Fall
	mov r4, r0
	mov r3, #0x53000
	str r1, [r4, #0xf4]
	str r3, [r4, #0x44]
	ldr r0, [r4, #0x340]
	mov r2, #0x4000
	ldrsb r1, [r0, #7]
	mov r0, #0x32000
	mla r0, r1, r0, r3
	str r0, [r4, #0x44]
	ldr r3, =0x0044C000
	mov r0, r2, asr #4
	str r3, [r4, #0x48]
	mov r3, #0
	str r3, [r4, #0x4c]
	str r3, [r4, #0xc8]
	str r3, [r4, #0x98]
	str r2, [r4, #0x9c]
	mov r1, r0, lsl #1
	add r0, r1, #1
	str r3, [r4, #0xa0]
	strh r2, [r4, #0x30]
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldr r3, [r4, #0x12c]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotX33_
	ldr r0, [r4, #0x18]
	bic r0, r0, #2
	str r0, [r4, #0x18]
	ldr r1, [r4, #0x340]
	ldrb r0, [r1, #8]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	ldrb r0, [r1, #9]
	ldr r1, [r4, #0x9c]
	add r0, r1, r0, lsl #12
	str r0, [r4, #0x9c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// falls until it hits the floor, or turns round on the way
NONMATCH_FUNC void BossFMissile__State_Fall(StageTask *work)
{
#ifdef NON_MATCHING
    MapObject *mapObject = ((GameObjectTask *)work)->mapObject;
    if ((mapObject->width == 1 || mapObject->width == 2) && work->position.y > 0x6C0000)
    {
        BossFMissile__Action_Turn(work);
    }
    else if (work->position.y > 0x72C000)
    {
        BossF__PlaySfx(work, 0x99);
        BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, work->position.x, -work->position.y, work->position.z);
        work->flag |= 4;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x340]
	ldrb r0, [r0, #8]
	cmp r0, #1
	cmpne r0, #2
	bne _0217526C
	ldr r0, [r4, #0x48]
	cmp r0, #0x6c0000
	ble _0217526C
	mov r0, r4
	bl BossFMissile__Action_Turn
	ldmia sp!, {r4, pc}
_0217526C:
	ldr r1, [r4, #0x48]
	ldr r0, =0x0072C000
	cmp r1, r0
	ldmleia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0x99
	bl BossF__PlaySfx
	ldr r0, [r4, #0x48]
	ldr r1, [r4, #0x44]
	ldr r3, [r4, #0x4c]
	rsb r2, r0, #0
	mov r0, #0
	bl BossFX__CreateBomb
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFMissile__Action_Turn(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, BossFMissile__State_Turn);
#else
    // clang-format off
	ldr r1, =BossFMissile__State_Turn
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// slows down, levelling off, then aims or weaves
NONMATCH_FUNC void BossFMissile__State_Turn(StageTask *work)
{
#ifdef NON_MATCHING
    work->velocity.y = ObjShiftSet(work->velocity.y, 0, 2, 0x200, 8);
    work->dir.x      = MultiplyFX(FX_Div(work->velocity.y, 0x4000), 0x4000);
    MTX_RotX33(&work->obj_3d->ani.work.rotation.nnMtx, FX_SinIdx(work->dir.x), FX_CosIdx(work->dir.x));

    if (work->velocity.y == 0)
    {
        switch (((GameObjectTask *)work)->mapObject->width)
        {
            case 1:
            default:
                BossFMissile__Action_Aim(work);
                break;

            case 2:
                BossFMissile__Action_Weave(work);
                break;
        }
        return;
    }

    BossFShipLight__HandleVisibility(work, TRUE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r1, #8
	str r1, [sp]
	mov r4, r0
	ldr r0, [r4, #0x9c]
	mov r1, #0
	mov r2, #2
	mov r3, #0x200
	bl ObjShiftSet
	mov r1, #0x4000
	str r0, [r4, #0x9c]
	bl FX_Div
	mov r1, r0, asr #0x1f
	mov r2, r1, lsl #0xe
	mov r1, #0x800
	adds r1, r1, r0, lsl #14
	orr r2, r2, r0, lsr #18
	adc r0, r2, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	strh r1, [r4, #0x30]
	ldrh r1, [r4, #0x30]
	ldr r0, [r4, #0x12c]
	ldr r3, =FX_SinCosTable_
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r2, r1, #1
	mov r1, r1, lsl #1
	mov r2, r2, lsl #1
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	add r0, r0, #0x24
	bl MTX_RotX33_
	ldr r0, [r4, #0x9c]
	cmp r0, #0
	bne _02175390
	ldr r0, [r4, #0x340]
	ldrb r0, [r0, #8]
	cmp r0, #1
	beq _02175370
	cmp r0, #2
	beq _02175380
_02175370:
	mov r0, r4
	bl BossFMissile__Action_Aim
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
_02175380:
	mov r0, r4
	bl BossFMissile__Action_Weave
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
_02175390:
	mov r0, r4
	mov r1, #1
	bl BossFShipLight__HandleVisibility
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFMissile__Action_Aim(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, BossFMissile__State_Aim);
    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    work->userTimer = 0;
    work->dir.x     = 0;
    work->dir.y     = 0;
    ((GameObjectTask *)work)->parent = &gPlayer->objWork;
#else
    // clang-format off
	ldr r1, =BossFMissile__State_Aim
	mov r2, #0
	str r1, [r0, #0xf4]
	ldr r3, [r0, #0x20]
	ldr r1, =gPlayer
	bic r3, r3, #0x20
	str r3, [r0, #0x20]
	str r2, [r0, #0x2c]
	strh r2, [r0, #0x30]
	strh r2, [r0, #0x32]
	ldr r1, [r1, #0]
	str r1, [r0, #0x35c]
	bx lr
// clang-format on
#endif
}

// turns towards the player for a while
NONMATCH_FUNC void BossFMissile__State_Aim(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *target = ((GameObjectTask *)work)->parent;
    if (target != NULL)
    {
        if (target->position.x > work->position.x)
            work->dir.y = ObjRoopMove16(work->dir.y, 0x4000, 0x800);
        else
            work->dir.y = ObjRoopMove16(work->dir.y, 0xC000, 0x800);

        u16 angle = FX_Atan2Idx(target->position.y - work->position.y, target->position.x - work->position.x);
        s16 step  = (((GameObjectTask *)work)->mapObject->height << 7) + 0x100;
        if (angle >= 0x4000 && angle < 0xC000)
            angle = 0x8000 - angle;
        work->dir.x = ObjRoopMove16(work->dir.x, angle, step);

        MTX_RotX33(&work->obj_3d->ani.work.rotation.nnMtx, FX_SinIdx(work->dir.x), FX_CosIdx(work->dir.x));
        MtxFx33 mtxTurn;
        MTX_RotY33(&mtxTurn, FX_SinIdx(work->dir.y), FX_CosIdx(work->dir.y));
        MTX_Concat33((MtxFx33 *)&work->obj_3d->ani.work.rotation, &mtxTurn, (MtxFx33 *)&work->obj_3d->ani.work.rotation);
    }

    work->velocity.y = MultiplyFX(SinFX((u16)(work->userTimer << 10)), 0x1000);
    BossFShipLight__HandleVisibility(work, TRUE);

    if (work->dir.y == 0x4000 || work->dir.y == 0xC000)
    {
        work->userTimer++;
        if (work->userTimer > 120)
        {
            fx32 angle = work->dir.x;
            if (work->dir.y == 0xC000)
                angle = 0x8000 - angle;
            work->dir.z = angle;
            BossFMissile__Action_Dash(work);
        }
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x24
	mov r4, r0
	ldr r5, [r4, #0x35c]
	cmp r5, #0
	beq _021754F8
	ldr r1, [r5, #0x44]
	ldr r0, [r4, #0x44]
	mov r2, #0x800
	cmp r1, r0
	ldrh r0, [r4, #0x32]
	ble _02175420
	mov r1, #0x4000
	bl ObjRoopMove16
	b _02175428
_02175420:
	mov r1, #0xc000
	bl ObjRoopMove16
_02175428:
	strh r0, [r4, #0x32]
	ldr r3, [r5, #0x48]
	ldr r0, [r4, #0x48]
	ldr r2, [r5, #0x44]
	ldr r1, [r4, #0x44]
	sub r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	mov r1, r0
	ldr r2, [r4, #0x340]
	cmp r1, #0x4000
	ldrb r0, [r2, #9]
	mov r2, #0x100
	add r0, r2, r0, lsl #7
	mov r0, r0, lsl #0x10
	mov r2, r0, asr #0x10
	blo _0217547C
	cmp r1, #0xc000
	rsblo r0, r1, #0x8000
	movlo r0, r0, lsl #0x10
	movlo r1, r0, lsr #0x10
_0217547C:
	ldrh r0, [r4, #0x30]
	bl ObjRoopMove16
	strh r0, [r4, #0x30]
	ldrh r0, [r4, #0x30]
	ldr r2, =FX_SinCosTable_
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
_021754F8:
	ldr r0, [r4, #0x2c]
	ldr r1, =FX_SinCosTable_
	mov r0, r0, lsl #0x1a
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r3, [r1, r0]
	mov r1, #0x800
	mov r0, r4
	mov r2, r3, asr #0x1f
	mov r2, r2, lsl #0xc
	adds ip, r1, r3, lsl #12
	orr r2, r2, r3, lsr #20
	adc r1, r2, #0
	mov r2, ip, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4, #0x9c]
	mov r1, #1
	bl BossFShipLight__HandleVisibility
	ldrh r0, [r4, #0x32]
	cmp r0, #0x4000
	cmpne r0, #0xc000
	addne sp, sp, #0x24
	ldmneia sp!, {r4, r5, pc}
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	cmp r0, #0x78
	addle sp, sp, #0x24
	str r0, [r4, #0x2c]
	ldmleia sp!, {r4, r5, pc}
	ldrh r0, [r4, #0x32]
	cmp r0, #0xc000
	ldrh r0, [r4, #0x30]
	rsbeq r0, r0, #0x8000
	strh r0, [r4, #0x34]
	mov r0, r4
	bl BossFMissile__Action_Dash
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// shoots off the way it aims, harming the player
NONMATCH_FUNC void BossFMissile__Action_Dash(StageTask *work)
{
#ifdef NON_MATCHING
    OBS_RECT_WORK *collider = &((GameObjectTask *)work)->colliders[1];
    ObjRect__SetAttackStat(collider, 1, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetDefenceStat(collider, 0xFFFF, 0);
    ObjRect__SetBox2D(&collider->rect, -0xF, -0xF, 0xF, 0xF);
    collider->groupFlags = 0x201;
    ObjRect__SetOnAttack(collider, BossFHazard__OnHit);
    collider->parent = work;
    ObjRect__SetOnDefend(collider, NULL);

    SetTaskState(work, BossFMissile__State_Dash);
    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    work->userTimer = 0;

    fx32 speed       = 0x5800 + ((((GameObjectTask *)work)->mapObject->height * 3) << 10);
    work->velocity.x = MultiplyFX(speed, CosFX(work->dir.z));
    work->velocity.y = MultiplyFX(speed, SinFX(work->dir.z));
    work->velocity.z = 0;

    work->shakeTimer = work->hitstopTimer = FX32_FROM_WHOLE((s16)(16 - ((GameObjectTask *)work)->mapObject->height));
    BossF__PlaySfx(work, 0x6B);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #4
	mov r4, r0
	add r5, r4, #0x258
	mov r0, r5
	mov r1, #1
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	ldr r1, =0x0000FFFF
	mov r0, r5
	mov r2, #0
	bl ObjRect__SetDefenceStat
	mov r3, #0xf
	sub r1, r3, #0x1e
	mov r0, r5
	mov r2, r1
	str r3, [sp]
	bl ObjRect__SetBox2D
	ldr r1, =0x00000201
	ldr r0, =BossFHazard__OnHit
	strh r1, [r5, #0x34]
	str r0, [r5, #0x20]
	str r4, [r5, #0x1c]
	mov r3, #0
	str r3, [r5, #0x24]
	ldr r0, =BossFMissile__State_Dash
	mov r5, #0x5800
	str r0, [r4, #0xf4]
	ldr r0, [r4, #0x20]
	ldr lr, =FX_SinCosTable_
	bic r0, r0, #0x20
	str r0, [r4, #0x20]
	str r3, [r4, #0x2c]
	ldr r0, [r4, #0x340]
	ldrh r1, [r4, #0x34]
	ldrb r2, [r0, #9]
	mov r0, r4
	mov ip, r1, asr #4
	add r1, r2, r2, lsl #1
	add r2, r5, r1, lsl #10
	mov r1, ip, lsl #1
	add r1, r1, #1
	mov r1, r1, lsl #1
	ldrsh ip, [lr, r1]
	mov r1, #0x6b
	smull r5, ip, r2, ip
	adds r6, r5, #0x800
	adc r5, ip, #0
	mov r6, r6, lsr #0xc
	orr r6, r6, r5, lsl #20
	str r6, [r4, #0x98]
	ldrh ip, [r4, #0x34]
	mov ip, ip, asr #4
	mov ip, ip, lsl #2
	ldrsh ip, [lr, ip]
	smull lr, ip, r2, ip
	adds lr, lr, #0x800
	adc r2, ip, #0
	mov ip, lr, lsr #0xc
	orr ip, ip, r2, lsl #20
	str ip, [r4, #0x9c]
	str r3, [r4, #0xa0]
	ldr r2, [r4, #0x340]
	ldrb r2, [r2, #9]
	rsb r2, r2, #0x10
	mov r2, r2, lsl #0x10
	mov r2, r2, asr #4
	str r2, [r4, #4]
	str r2, [r4, #8]
	bl BossF__PlaySfx
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFMissile__State_Dash(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer++;
    if (work->userTimer > 120 || work->position.y > 0x740000)
    {
        BossF__PlaySfx(work, 0x99);
        BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, work->position.x, -work->position.y, work->position.z);
        work->flag |= 4;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	str r0, [r4, #0x2c]
	cmp r0, #0x78
	ldrle r0, [r4, #0x48]
	cmple r0, #0x740000
	ldmleia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0x99
	bl BossF__PlaySfx
	ldr r0, [r4, #0x48]
	ldr r1, [r4, #0x44]
	ldr r3, [r4, #0x4c]
	rsb r2, r0, #0
	mov r0, #0
	bl BossFX__CreateBomb
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFMissile__Action_Weave(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, BossFMissile__State_Weave);
    work->userTimer = 0;
    work->userWork  = 240;
    work->userWork += mtMathRand() & 0xFF;
    if ((mtMathRand() & 1) != 0)
        work->displayFlag |= DISPLAY_FLAG_FLIP_X;
    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r2, =BossFMissile__State_Weave
	mov r1, #0
	str r2, [r0, #0xf4]
	str r1, [r0, #0x2c]
	mov r1, #0xf0
	ldr ip, =_mt_math_rand
	str r1, [r0, #0x28]
	ldr r1, [ip]
	ldr r2, =0x00196225
	ldr r3, =0x3C6EF35F
	mla lr, r1, r2, r3
	mov r1, lr, lsr #0x10
	mov r1, r1, lsl #0x10
	str lr, [ip]
	mov r1, r1, lsr #0x10
	ldr lr, [r0, #0x28]
	and r1, r1, #0xff
	add r1, lr, r1
	str r1, [r0, #0x28]
	ldr r1, [ip]
	mla r2, r1, r2, r3
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	str r2, [ip]
	tst r1, #1
	ldrne r1, [r0, #0x20]
	orrne r1, r1, #1
	strne r1, [r0, #0x20]
	ldr r1, [r0, #0x20]
	bic r1, r1, #0x20
	str r1, [r0, #0x20]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// flies from side to side across the deck until its time is up
NONMATCH_FUNC void BossFMissile__State_Weave(StageTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage = TaskGetWork(BossFStage__Singleton, BossFStage);
    fx32 speed        = ((GameObjectTask *)work)->mapObject->height * 0x600;

    if ((work->userTimer & 0x7F) == 0)
        work->displayFlag ^= DISPLAY_FLAG_FLIP_X;

    fx32 left  = 0x40000;
    fx32 right = 0x2B0000;
    if ((stage->flags & BOSSFSTAGE_FLAG_CANNON_A) != 0)
        left = 0xB4000;
    if ((stage->flags & BOSSFSTAGE_FLAG_CANNON_B) != 0)
        right = 0x23C000;

    if (work->position.x <= left)
        work->displayFlag &= ~DISPLAY_FLAG_FLIP_X;
    if (work->position.x >= right)
        work->displayFlag |= DISPLAY_FLAG_FLIP_X;

    if ((work->displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
        work->velocity.x = ObjSpdUpSet(work->velocity.x, -0x400, speed + 0x1400);
    else
        work->velocity.x = ObjSpdUpSet(work->velocity.x, 0x400, speed + 0x1400);

    work->dir.y = MultiplyFX(FX_Div(work->velocity.x, speed + 0x1400), 0x4000);
    MTX_RotY33(&work->obj_3d->ani.work.rotation.nnMtx, FX_SinIdx(work->dir.y), FX_CosIdx(work->dir.y));
    work->velocity.y = MultiplyFX(SinFX((u16)(work->userTimer << 10)), 0x1000);

    work->userTimer++;
    if ((u32)work->userTimer > work->userWork || (stage->flags & BOSSFSTAGE_FLAG_SHIPLIGHTS) == 0)
    {
        BossF__PlaySfx(work, 0x99);
        BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, work->position.x, -work->position.y, work->position.z);
        work->flag |= 4;
    }

    BossFShipLight__HandleVisibility(work, TRUE);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r1, =BossFStage__Singleton
	mov r6, r0
	ldr r0, [r1, #0]
	bl GetTaskWork_
	ldr r1, [r6, #0x340]
	ldr r2, [r6, #0x2c]
	ldrb r3, [r1, #9]
	tst r2, #0x7f
	mov r5, r0
	ldreq r0, [r6, #0x20]
	mov r1, #0x600
	eoreq r0, r0, #1
	streq r0, [r6, #0x20]
	ldr r0, [r5, #0x384]
	smulbb r4, r3, r1
	mov r1, #0x40000
	tst r0, #2
	movne r1, #0xb4000
	tst r0, #4
	mov r2, #0x2b0000
	ldr r0, [r6, #0x44]
	movne r2, #0x23c000
	cmp r0, r1
	ldrle r0, [r6, #0x20]
	mov r1, #0x400
	bicle r0, r0, #1
	strle r0, [r6, #0x20]
	ldr r0, [r6, #0x44]
	cmp r0, r2
	ldrge r0, [r6, #0x20]
	orrge r0, r0, #1
	strge r0, [r6, #0x20]
	ldr r0, [r6, #0x20]
	tst r0, #1
	ldr r0, [r6, #0x98]
	beq _02175868
	rsb r1, r1, #0
	add r2, r4, #0x1400
	bl ObjSpdUpSet
	b _02175870
_02175868:
	add r2, r4, #0x1400
	bl ObjSpdUpSet
_02175870:
	str r0, [r6, #0x98]
	ldr r0, [r6, #0x98]
	add r1, r4, #0x1400
	bl FX_Div
	mov r1, r0, asr #0x1f
	mov r2, r1, lsl #0xe
	mov r1, #0x800
	adds r1, r1, r0, lsl #14
	orr r2, r2, r0, lsr #18
	adc r0, r2, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	strh r1, [r6, #0x32]
	ldrh r0, [r6, #0x32]
	ldr r2, =FX_SinCosTable_
	ldr r3, [r6, #0x12c]
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotY33_
	ldr r0, [r6, #0x2c]
	ldr r1, =FX_SinCosTable_
	mov r0, r0, lsl #0x1a
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r2, [r1, r0]
	mov r0, #0x800
	mov r1, r2, asr #0x1f
	mov r1, r1, lsl #0xc
	adds r3, r0, r2, lsl #12
	orr r1, r1, r2, lsr #20
	adc r0, r1, #0
	mov r1, r3, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r6, #0x9c]
	ldr r0, [r6, #0x2c]
	add r1, r0, #1
	str r1, [r6, #0x2c]
	ldr r0, [r6, #0x28]
	cmp r1, r0
	bhi _02175940
	ldr r0, [r5, #0x384]
	tst r0, #1
	bne _02175970
_02175940:
	mov r0, r6
	mov r1, #0x99
	bl BossF__PlaySfx
	ldr r0, [r6, #0x48]
	ldr r1, [r6, #0x44]
	ldr r3, [r6, #0x4c]
	rsb r2, r0, #0
	mov r0, #0
	bl BossFX__CreateBomb
	ldr r0, [r6, #0x18]
	orr r0, r0, #4
	str r0, [r6, #0x18]
_02175970:
	mov r0, r6
	mov r1, #1
	bl BossFShipLight__HandleVisibility
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// the wave an arm leaves as it swings, on the side the robot swings
NONMATCH_FUNC StageTask *BossFFX__CreateArmSwingWave(StageTask *body)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(body, BossFWorker);

    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_EFFECT, TASK_GROUP(4));
    StageTask__SetType(work, 5);
    ObjAction3dNNModelLoad(work, NULL, "bsef8_wave.nsbmd", 0, NULL, gGameArchiveStage);
    ObjAction3dNNMotionLoad(work, NULL, "bsef8_wave.nsbca", NULL, gGameArchiveStage);
    StageTask__SetAnimation(work, 0);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    work->flag |= 2;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;

    StageTask *arm;
    if ((worker->flags & 0x10) == 0)
    {
        arm = &worker->arms[1]->objWork;
    }
    else
    {
        arm            = &worker->arms[0]->objWork;
        work->userWork = 1;
    }

    BossFArmWorker *armWorker = GetStageTaskWorker(arm, BossFArmWorker);
    StageTask__SetParent(work, arm, 0);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

    work->position.x = armWorker->wristMatrix.m[3][0];
    work->position.y = -armWorker->wristMatrix.m[3][1];
    work->position.z = armWorker->wristMatrix.m[3][2];

    NNS_G3dMdlSetMdlAlphaAll(work->obj_3d->ani.renderObj.resMdl, 0x1F);
    SetTaskState(work, BossFFX__State_ArmSwingWave);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	ldr r5, [r0, #0x124]
	mov r0, #0x1a00
	mov r1, #4
	bl CreateStageTaskEx_
	mov r1, #5
	mov r4, r0
	bl StageTask__SetType
	mov r1, #0
	ldr r0, =gGameArchiveStage
	str r1, [sp]
	ldr r3, [r0, #0]
	ldr r2, =aBsef8WaveNsbmd_0
	str r3, [sp, #4]
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	mov r1, #0
	str r2, [sp]
	ldr r2, =aBsef8WaveNsbca_0
	mov r3, r1
	bl ObjAction3dNNMotionLoad
	mov r0, r4
	mov r1, #0
	bl StageTask__SetAnimation
	ldr r0, [r4, #0x20]
	orr r0, r0, #4
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x18]
	orr r0, r0, #2
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x180
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x1c]
	orr r0, r0, #0x2100
	str r0, [r4, #0x1c]
	ldr r0, [r5, #0x20]
	tst r0, #0x10
	ldreq r1, [r5, #4]
	beq _02175A48
	ldr r1, [r5, #0]
	mov r0, #1
	str r0, [r4, #0x28]
_02175A48:
	mov r0, r4
	mov r2, #0
	ldr r5, [r1, #0x124]
	bl StageTask__SetParent
	ldr r0, [r4, #0x20]
	mov r1, #0x1f
	orr r0, r0, #4
	str r0, [r4, #0x20]
	ldr r2, [r5, #0x94]
	ldr r3, [r5, #0x98]
	ldr r0, [r5, #0x90]
	rsb r2, r2, #0
	str r0, [r4, #0x44]
	str r2, [r4, #0x48]
	str r3, [r4, #0x4c]
	ldr r0, [r4, #0x12c]
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlAlphaAll
	ldr r1, =BossFFX__State_ArmSwingWave
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// follows the wrist until the swing ends
NONMATCH_FUNC void BossFFX__State_ArmSwingWave(StageTask *work)
{
#ifdef NON_MATCHING
    VecFx32 offset = { 0x12000, -0x10000, 0 };

    StageTask *arm            = work->parentObj;
    BossFArmWorker *armWorker = GetStageTaskWorker(arm, BossFArmWorker);

    work->position.x = armWorker->wristMatrix.m[3][0];
    work->position.y = -armWorker->wristMatrix.m[3][1];
    work->position.z = armWorker->wristMatrix.m[3][2];

    u16 angle = work->userWork != 0 ? 0x4000 : 0xC000;
    MtxFx33 mtxSide;
    MTX_RotY33(&mtxSide, FX_SinIdx(angle), FX_CosIdx(angle));
    MtxFx33 mtxWrist;
    MI_Copy36B(&armWorker->wristMatrix, &mtxWrist);
    MTX_Concat33(&mtxWrist, &mtxSide, (MtxFx33 *)&work->obj_3d->ani.work.rotation);

    if (work->userWork != 0)
        offset.x = -offset.x;
    MTX_MultVec33(&offset, &mtxWrist, &offset);
    VEC_Subtract(&work->position, &offset, &work->position);

    if ((GetStageTaskWorker(arm->parentObj, BossFWorker)->flags & 0x80) != 0)
    {
        work->userTimer = 0x1F000;
        SetTaskState(work, BossFFX__State_WaveFade);
    }

    BossFShipLight__HandleVisibility(work, TRUE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x54
	ldr r1, =_02179030
	add r3, sp, #0
	mov r6, r0
	ldmia r1, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r4, [r6, #0x11c]
	ldr r5, [r4, #0x124]
	ldr r1, [r5, #0x94]
	ldr r2, [r5, #0x98]
	ldr r0, [r5, #0x90]
	rsb r1, r1, #0
	str r0, [r6, #0x44]
	str r1, [r6, #0x48]
	str r2, [r6, #0x4c]
	ldr r0, [r6, #0x28]
	ldr r2, =FX_SinCosTable_
	cmp r0, #0
	movne r0, #0x4000
	moveq r0, #0xc000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, sp, #0xc
	bl MTX_RotY33_
	add r1, sp, #0x30
	add r0, r5, #0x6c
	bl MI_Copy36B
	ldr r2, [r6, #0x12c]
	add r0, sp, #0x30
	add r1, sp, #0xc
	add r2, r2, #0x24
	bl MTX_Concat33
	ldr r0, [r6, #0x28]
	add r1, sp, #0x30
	cmp r0, #0
	ldrne r0, [sp]
	rsbne r0, r0, #0
	strne r0, [sp]
	add r0, sp, #0
	mov r2, r0
	bl MTX_MultVec33
	add r0, r6, #0x44
	add r1, sp, #0
	mov r2, r0
	bl VEC_Subtract
	ldr r0, [r4, #0x11c]
	ldr r0, [r0, #0x124]
	ldr r0, [r0, #0x20]
	tst r0, #0x80
	beq _02175BAC
	mov r1, #0x1f000
	ldr r0, =BossFFX__State_WaveFade
	str r1, [r6, #0x2c]
	str r0, [r6, #0xf4]
_02175BAC:
	mov r0, r6
	mov r1, #1
	bl BossFShipLight__HandleVisibility
	add sp, sp, #0x54
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// the wave grows and fades away
NONMATCH_FUNC void BossFFX__State_WaveFade(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *parent = work->parentObj;

    work->scale.x = work->scale.y = work->scale.z = ObjShiftSet(work->scale.x, 0x3000, 1, 0, 0);
    work->userTimer                               = ObjSpdDownSet(work->userTimer, 0x2000);
    NNS_G3dMdlSetMdlPolygonIDAll(work->obj_3d->ani.renderObj.resMdl, 0xA);
    NNS_G3dMdlSetMdlAlphaAll(work->obj_3d->ani.renderObj.resMdl, work->userTimer >> 12);

    if (parent->objType == 1)
        BossFShipLight__HandleVisibility(work, FALSE);
    else
        BossFShipLight__HandleVisibility(work, TRUE);

    if (work->userTimer == 0)
    {
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
        work->flag |= 4;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r0, [r4, #0x38]
	ldr r5, [r4, #0x11c]
	mov r3, #0
	str r3, [sp]
	mov r1, #0x3000
	mov r2, #1
	bl ObjShiftSet
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	ldr r0, [r4, #0x2c]
	mov r1, #0x2000
	bl ObjSpdDownSet
	str r0, [r4, #0x2c]
	ldr r0, [r4, #0x12c]
	mov r1, #0xa
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlPolygonIDAll
	ldr r0, [r4, #0x12c]
	ldr r1, [r4, #0x2c]
	ldr r0, [r0, #0x94]
	mov r1, r1, asr #0xc
	bl NNS_G3dMdlSetMdlAlphaAll
	ldrh r0, [r5, #0]
	cmp r0, #1
	mov r0, r4
	bne _02175C4C
	mov r1, #0
	bl BossFShipLight__HandleVisibility
	b _02175C54
_02175C4C:
	mov r1, #1
	bl BossFShipLight__HandleVisibility
_02175C54:
	ldr r0, [r4, #0x2c]
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x20
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the wave shrinks and fades away
NONMATCH_FUNC void BossFFX__State_WaveShrink(StageTask *work)
{
#ifdef NON_MATCHING
    work->scale.x = work->scale.y = work->scale.z = ObjShiftSet(work->scale.x, 0, 4, 0, 0);
    work->userTimer                               = ObjSpdDownSet(work->userTimer, 0x1000);
    NNS_G3dMdlSetMdlPolygonIDAll(work->obj_3d->ani.renderObj.resMdl, 0xA);
    NNS_G3dMdlSetMdlAlphaAll(work->obj_3d->ani.renderObj.resMdl, work->userTimer >> 12);
    BossFShipLight__HandleVisibility(work, TRUE);

    if (work->userTimer == 0)
    {
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
        work->flag |= 4;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	ldr r0, [r4, #0x38]
	mov r1, #0
	mov r3, r1
	str r1, [sp]
	mov r2, #4
	bl ObjShiftSet
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	ldr r0, [r4, #0x2c]
	mov r1, #0x1000
	bl ObjSpdDownSet
	str r0, [r4, #0x2c]
	ldr r0, [r4, #0x12c]
	mov r1, #0xa
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlPolygonIDAll
	ldr r0, [r4, #0x12c]
	ldr r1, [r4, #0x2c]
	ldr r0, [r0, #0x94]
	mov r1, r1, asr #0xc
	bl NNS_G3dMdlSetMdlAlphaAll
	mov r0, r4
	mov r1, #1
	bl BossFShipLight__HandleVisibility
	ldr r0, [r4, #0x2c]
	cmp r0, #0
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, pc}
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x20
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// the wave at the wrist of the arm that slams the deck, 'side' 0 for the right one
NONMATCH_FUNC StageTask *BossFFX__CreateArmSlamWave(StageTask *body, s32 side)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(body, BossFWorker);

    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_EFFECT, TASK_GROUP(4));
    StageTask__SetType(work, 5);
    ObjAction3dNNModelLoad(work, NULL, "bsef8_wave.nsbmd", 0, NULL, gGameArchiveStage);
    ObjAction3dNNMotionLoad(work, NULL, "bsef8_wave.nsbca", NULL, gGameArchiveStage);
    StageTask__SetAnimation(work, 0);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    work->flag |= 2;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;
    work->obj_3d->ani.work.scale.x = 0x6998;
    work->obj_3d->ani.work.scale.y = 0x6998;
    work->obj_3d->ani.work.scale.z = 0x6998;
    work->scale.x                  = 0xE00;
    work->scale.y                  = 0xE00;
    work->scale.z                  = 0xE00;

    StageTask *arm;
    if (side == 0)
    {
        arm = &worker->arms[1]->objWork;
    }
    else
    {
        arm            = &worker->arms[0]->objWork;
        work->userWork = 1;
    }

    BossFArmWorker *armWorker = GetStageTaskWorker(arm, BossFArmWorker);
    StageTask__SetParent(work, arm, 0);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

    work->position.x = armWorker->wristMatrix.m[3][0];
    work->position.y = -armWorker->wristMatrix.m[3][1];
    work->position.z = armWorker->wristMatrix.m[3][2];

    NNS_G3dMdlSetMdlAlphaAll(work->obj_3d->ani.renderObj.resMdl, 0x1F);
    work->userTimer = 0;
    SetTaskState(work, BossFFX__State_ArmSlamWave);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r6, r1
	ldr r5, [r0, #0x124]
	mov r0, #0x1a00
	mov r1, #4
	bl CreateStageTaskEx_
	mov r1, #5
	mov r4, r0
	bl StageTask__SetType
	mov r1, #0
	ldr r0, =gGameArchiveStage
	str r1, [sp]
	ldr r2, [r0, #0]
	mov r0, r4
	str r2, [sp, #4]
	ldr r2, =aBsef8WaveNsbmd_0
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	mov r1, #0
	str r2, [sp]
	ldr r2, =aBsef8WaveNsbca_0
	mov r3, r1
	bl ObjAction3dNNMotionLoad
	mov r0, r4
	mov r1, #0
	bl StageTask__SetAnimation
	ldr r0, [r4, #0x20]
	ldr r1, =0x00006998
	orr r0, r0, #4
	str r0, [r4, #0x20]
	ldr r2, [r4, #0x18]
	mov r0, #0xe00
	orr r2, r2, #2
	str r2, [r4, #0x18]
	ldr r2, [r4, #0x20]
	cmp r6, #0
	orr r2, r2, #0x180
	str r2, [r4, #0x20]
	ldr r2, [r4, #0x1c]
	orr r2, r2, #0x2100
	str r2, [r4, #0x1c]
	ldr r2, [r4, #0x12c]
	str r1, [r2, #0x18]
	str r1, [r2, #0x1c]
	str r1, [r2, #0x20]
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	ldreq r1, [r5, #4]
	beq _02175E00
	ldr r1, [r5, #0]
	mov r0, #1
	str r0, [r4, #0x28]
_02175E00:
	mov r0, r4
	mov r2, #0
	ldr r5, [r1, #0x124]
	bl StageTask__SetParent
	ldr r0, [r4, #0x20]
	mov r1, #0x1f
	orr r0, r0, #4
	str r0, [r4, #0x20]
	ldr r2, [r5, #0x94]
	ldr r3, [r5, #0x98]
	ldr r0, [r5, #0x90]
	rsb r2, r2, #0
	str r0, [r4, #0x44]
	str r2, [r4, #0x48]
	str r3, [r4, #0x4c]
	ldr r0, [r4, #0x12c]
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlAlphaAll
	mov r0, #0
	ldr r1, =BossFFX__State_ArmSlamWave
	str r0, [r4, #0x2c]
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFFX__State_ArmSlamWave(StageTask *work)
{
#ifdef NON_MATCHING
    BossFArmWorker *armWorker = GetStageTaskWorker(work->parentObj, BossFArmWorker);

    work->position.x = armWorker->wristMatrix.m[3][0];
    work->position.y = -armWorker->wristMatrix.m[3][1];
    work->position.z = armWorker->wristMatrix.m[3][2];

    work->userTimer++;
    if (work->userTimer > 220)
    {
        work->userTimer = 0x1F000;
        SetTaskState(work, BossFFX__State_WaveShrink);
    }

    BossFShipLight__HandleVisibility(work, TRUE);
#else
    // clang-format off
	ldr r1, [r0, #0x11c]
	ldr r1, [r1, #0x124]
	ldr r2, [r1, #0x94]
	ldr r3, [r1, #0x98]
	ldr r1, [r1, #0x90]
	rsb r2, r2, #0
	str r1, [r0, #0x44]
	str r2, [r0, #0x48]
	str r3, [r0, #0x4c]
	ldr r1, [r0, #0x2c]
	add r1, r1, #1
	str r1, [r0, #0x2c]
	cmp r1, #0xdc
	ble _02175EC0
	mov r2, #0x1f000
	ldr r1, =BossFFX__State_WaveShrink
	str r2, [r0, #0x2c]
	str r1, [r0, #0xf4]
_02175EC0:
	ldr ip, =BossFShipLight__HandleVisibility
	mov r1, #1
	bx ip
// clang-format on
#endif
}

// the waves the player leaves when thrown off
NONMATCH_FUNC StageTask *BossFFX__CreatePlayerWave(StageTask *player)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_EFFECT, TASK_GROUP(4));
    StageTask__SetType(work, 5);
    ObjAction3dNNModelLoad(work, NULL, "bsef8_wave.nsbmd", 0, NULL, gGameArchiveStage);
    ObjAction3dNNMotionLoad(work, NULL, "bsef8_wave.nsbca", NULL, gGameArchiveStage);
    StageTask__SetAnimation(work, 0);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    work->flag |= 2;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;
    work->obj_3d->ani.work.scale.x = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.y = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.z = BOSSF_MODEL_SCALE;
    work->scale.x                  = 0xD00;
    work->scale.y                  = 0xD00;
    work->scale.z                  = 0xD00;
    NNS_G3dMdlSetMdlAlphaAll(work->obj_3d->ani.renderObj.resMdl, 0x1F);
    StageTask__SetParent(work, player, 0);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    work->userWork = 0;
    SetTaskState(work, BossFFX__State_PlayerWave);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r5, r0
	mov r0, #0x1a00
	mov r1, #4
	bl CreateStageTaskEx_
	mov r1, #5
	mov r4, r0
	bl StageTask__SetType
	mov r1, #0
	ldr r0, =gGameArchiveStage
	str r1, [sp]
	ldr r3, [r0, #0]
	ldr r2, =aBsef8WaveNsbmd_0
	mov r0, r4
	str r3, [sp, #4]
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	mov r1, #0
	str r2, [sp]
	ldr r2, =aBsef8WaveNsbca_0
	mov r3, r1
	bl ObjAction3dNNMotionLoad
	mov r0, r4
	mov r1, #0
	bl StageTask__SetAnimation
	ldr r0, [r4, #0x20]
	ldr r2, =0x000034CC
	orr r0, r0, #4
	str r0, [r4, #0x20]
	ldr r1, [r4, #0x18]
	mov r0, #0xd00
	orr r1, r1, #2
	str r1, [r4, #0x18]
	ldr r3, [r4, #0x20]
	mov r1, #0x1f
	orr r3, r3, #0x180
	str r3, [r4, #0x20]
	ldr r3, [r4, #0x1c]
	orr r3, r3, #0x2100
	str r3, [r4, #0x1c]
	ldr r3, [r4, #0x12c]
	str r2, [r3, #0x18]
	str r2, [r3, #0x1c]
	str r2, [r3, #0x20]
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	ldr r0, [r4, #0x12c]
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlAlphaAll
	mov r1, r5
	mov r0, r4
	mov r2, #0
	bl StageTask__SetParent
	ldr r1, [r4, #0x20]
	mov r0, #0
	orr r1, r1, #4
	str r1, [r4, #0x20]
	str r0, [r4, #0x28]
	ldr r1, =BossFFX__State_PlayerWave
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// stays on the player, pointing at the weak point
NONMATCH_FUNC void BossFFX__State_PlayerWave(StageTask *work)
{
#ifdef NON_MATCHING
    Player *player = (Player *)work->parentObj;

    work->position = player->objWork.position;

    if ((player->playerFlag & PLAYER_FLAG_DISABLE_INPUT_READ) == 0)
    {
        work->userTimer = 0x1F000;
        SetTaskState(work, BossFFX__State_WaveFade);
        return;
    }

    work->userWork++;
    if (work->userWork >= BOSSF_WAVE_COUNT)
        return;

    VecFx32 camUp = { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(1.0), FLOAT_TO_FX32(0.0) };

    VecFx32 from = work->position;
    from.y       = -from.y;

    VecFx32 to;
    BossFStage__GetWeakPointPosition(&to);
    to.y = -to.y;

    FXMatrix43 mtx;
    VecMath__LookAt(&from, &to, &camUp, &mtx);
    MI_Copy36B(&mtx, &work->obj_3d->ani.work.rotation);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x54
	mov r4, r0
	ldr r3, [r4, #0x11c]
	add ip, r4, #0x44
	add r0, r3, #0x44
	ldmia r0, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	ldr r0, [r3, #0x5d8]
	tst r0, #0x200000
	bne _0217603C
	mov r1, #0x1f000
	ldr r0, =BossFFX__State_WaveFade
	str r1, [r4, #0x2c]
	add sp, sp, #0x54
	str r0, [r4, #0xf4]
	ldmia sp!, {r3, r4, pc}
_0217603C:
	ldr r0, [r4, #0x28]
	add r0, r0, #1
	cmp r0, #4
	addhs sp, sp, #0x54
	str r0, [r4, #0x28]
	ldmhsia sp!, {r3, r4, pc}
	ldr r0, =_0217906C
	add r3, sp, #0x30
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r3, sp, #0x3c
	ldmia ip, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [sp, #0x40]
	add r0, sp, #0x48
	rsb r1, r1, #0
	str r1, [sp, #0x40]
	bl BossFStage__GetWeakPointPosition
	ldr r1, [sp, #0x4c]
	add r0, sp, #0x3c
	rsb r2, r1, #0
	str r2, [sp, #0x4c]
	add r1, sp, #0x48
	add r2, sp, #0x30
	add r3, sp, #0
	bl VecMath__LookAt
	ldr r1, [r4, #0x12c]
	add r0, sp, #0
	add r1, r1, #0x24
	bl MI_Copy36B
	add sp, sp, #0x54
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// the sparks thrown around the weak point towards the player
NONMATCH_FUNC StageTask *BossFFX__CreateSparks(StageTask *player)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_EFFECT, TASK_GROUP(4));
    StageTask__SetType(work, 5);
    BossFSparkWorker *worker = StageTask__AllocateWorker(work, sizeof(BossFSparkWorker));
    work->flag |= 2;
    work->displayFlag |= 0x1A0;
    work->moveFlag |= 0x2100;
    StageTask__SetParent(work, player, 0);

    for (u16 i = 0; i < BOSSF_SPARK_COUNT; i++)
    {
        worker->timer[i] = -(i & 3);
    }

    work->userWork  = 0;
    work->userTimer = 0;
    SetTaskState(work, BossFFX__State_Sparks);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	mov r0, #0x1a00
	mov r1, #4
	bl CreateStageTaskEx_
	mov r4, r0
	mov r1, #5
	bl StageTask__SetType
	mov r0, r4
	mov r1, #0x340
	bl StageTask__AllocateWorker
	ldr r1, [r4, #0x18]
	mov r5, r0
	orr r0, r1, #2
	str r0, [r4, #0x18]
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #0x1a0
	str r1, [r4, #0x20]
	ldr r2, [r4, #0x1c]
	mov r1, r6
	orr r2, r2, #0x2100
	str r2, [r4, #0x1c]
	mov r2, #0
	bl StageTask__SetParent
	mov r3, #0
_0217612C:
	add r0, r3, #1
	and r2, r3, #3
	add r1, r5, r3, lsl #1
	mov r0, r0, lsl #0x10
	mov r3, r0, lsr #0x10
	rsb r2, r2, #0
	add r0, r1, #0x300
	strh r2, [r0]
	cmp r3, #0x20
	blo _0217612C
	mov r0, #0
	str r0, [r4, #0x28]
	ldr r1, =BossFFX__State_Sparks
	str r0, [r4, #0x2c]
	mov r0, r4
	str r1, [r4, #0xf4]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// moves and draws the sparks, each from a circle around the player to one around the weak point
NONMATCH_FUNC void BossFFX__State_Sparks(StageTask *work)
{
#ifdef NON_MATCHING
    Player *player           = (Player *)work->parentObj;
    BossFSparkWorker *worker = GetStageTaskWorker(work, BossFSparkWorker);

    work->position = player->objWork.position;

    if ((player->playerFlag & PLAYER_FLAG_DISABLE_INPUT_READ) == 0)
    {
        work->userTimer++;
        if (work->userTimer > 16)
            work->userWork = 1;
    }

    NNS_G3dGlbFlushVP();
    NNS_G3dGeBufferOP_N(0x15, NULL, 0);

    u32 texture = 0x20000000;
    NNS_G3dGeBufferOP_N(0x2A, &texture, 1);

    VecFx32 offset;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;

    BOOL done = TRUE;
    VecFx32 weak;
    BossFStage__GetWeakPointPosition(&weak);

    for (u16 i = 0; i < BOSSF_SPARK_COUNT; i++)
    {
        if (worker->timer[i] == 0)
        {
            worker->position[i] = weak;

            u16 angle = mtMathRand();
            worker->position[i].x += MultiplyFX(SinFX(angle), 0x60000);
            worker->position[i].y += MultiplyFX(CosFX(angle), 0x60000);

            fx32 x = MultiplyFX(SinFX(angle), 0xC8000);
            fx32 y = MultiplyFX(CosFX(angle), 0xC8000);
            offset = player->objWork.position;
            offset.x += x;
            offset.y += y;
            worker->prevPosition[i] = offset;

            if (MATH_ABS(worker->position[i].y - worker->prevPosition[i].y) > 0x100000)
            {
                VEC_Subtract(&worker->position[i], &worker->prevPosition[i], &offset);
                offset.x -= MultiplyFX(offset.x, 0x700);
                offset.y -= MultiplyFX(offset.y, 0x700);
                offset.z -= MultiplyFX(offset.z, 0x700);
                VEC_Subtract(&worker->position[i], &offset, &worker->position[i]);
            }
        }

        if (worker->timer[i] >= 0)
        {
            VecFx32 from = worker->position[i];
            from.y       = -from.y;
            VecFx32 to = worker->prevPosition[i];
            to.y       = -to.y;
            BossFFX__DrawSpark(&from, &to, 0x7FFF, (u16)(16 - worker->timer[i] * 4));

            VEC_Subtract(&worker->position[i], &worker->prevPosition[i], &offset);
            offset.x >>= 2;
            offset.y >>= 2;
            offset.z >>= 2;
            VEC_Subtract(&worker->position[i], &offset, &worker->position[i]);
            VEC_Subtract(&worker->prevPosition[i], &offset, &worker->prevPosition[i]);

            if (work->userTimer == 0 || work->userTimer >= 12)
                worker->timer[i]++;

            if (worker->timer[i] > 4)
            {
                if (work->userWork != 0)
                    worker->timer[i] = BOSSF_SPARK_DONE;
                else
                    worker->timer[i] = 0;
            }

            done = FALSE;
        }
        else
        {
            worker->timer[i]++;
        }
    }

    if (done)
        work->flag |= 4;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x50
	ldr r5, [r0, #0x11c]
	ldr r6, [r0, #0x124]
	add r1, r5, #0x44
	add r3, r0, #0x44
	str r0, [sp]
	ldmia r1, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r5, #0x5d8]
	tst r0, #0x200000
	bne _021761C4
	ldr r0, [sp]
	ldr r0, [r0, #0x2c]
	add r1, r0, #1
	ldr r0, [sp]
	cmp r1, #0x10
	str r1, [r0, #0x2c]
	movgt r1, #1
	strgt r1, [r0, #0x28]
_021761C4:
	bl NNS_G3dGlbFlushVP
	mov r1, #0
	mov r2, r1
	mov r0, #0x15
	bl NNS_G3dGeBufferOP_N
	mov r3, #0x20000000
	add r1, sp, #0x1c
	mov r0, #0x2a
	mov r2, #1
	str r3, [sp, #0x1c]
	bl NNS_G3dGeBufferOP_N
	add r2, sp, #0x20
	mov r1, #0
	add r0, sp, #0x2c
	str r1, [r2]
	str r1, [r2, #4]
	str r1, [r2, #8]
	mov r1, #1
	str r1, [sp, #4]
	bl BossFStage__GetWeakPointPosition
	add r0, r5, #0x44
	str r0, [sp, #8]
	mvn r0, #0x63
	mov r7, #0
	add r4, r6, #0x180
	add r5, sp, #0x20
	str r0, [sp, #0x10]
_02176230:
	add r0, r6, r7, lsl #1
	add r0, r0, #0x300
	ldrsh r0, [r0, #0]
	cmp r0, #0
	bne _021764A8
	mov r0, #0xc
	mul r9, r7, r0
	add r8, r6, r9
	add r0, r8, #0x180
	str r0, [sp, #0x14]
	add r0, sp, #0x2c
	ldmia r0, {r0, r1, r2}
	stmia r8, {r0, r1, r2}
	ldr r0, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r2, [r0, #0]
	ldr r0, =0x3C6EF35F
	mla r1, r2, r1, r0
	ldr r0, =_mt_math_rand
	str r1, [r0]
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r3, r0, lsl #1
	ldr r0, =FX_SinCosTable_
	mov r1, r3, lsl #1
	ldrsh r2, [r0, r1]
	add r0, r0, r3, lsl #1
	mov r3, #0x60000
	umull ip, r3, r2, r3
	adds r10, ip, #0x800
	mov ip, #0
	mla r3, r2, ip, r3
	mov r1, r2, asr #0x1f
	mov ip, #0x60000
	mla r3, r1, ip, r3
	ldr r11, [r6, r9]
	mov r10, r10, lsr #0xc
	adc r3, r3, #0
	orr r10, r10, r3, lsl #20
	add r3, r11, r10
	str r3, [r6, r9]
	mov ip, #0
	ldrsh r11, [r0, #2]
	mov r0, #0xc8000
	mov r10, ip
	umull lr, r0, r2, r0
	mla r0, r2, r10, r0
	mov r2, #0xc8000
	mla r0, r1, r2, r0
	mov r1, #0x60000
	umull ip, r1, r11, r1
	adds r2, ip, #0x800
	mov ip, #0
	mla r1, r11, ip, r1
	mov r10, r11, asr #0x1f
	mov ip, #0x60000
	mla r1, r10, ip, r1
	ldr r3, [r8, #4]
	mov r2, r2, lsr #0xc
	adc r1, r1, #0
	orr r2, r2, r1, lsl #20
	add r1, r3, r2
	adds r2, lr, #0x800
	mov ip, #0
	str r1, [r8, #4]
	mov r1, ip
	mov r3, r2, lsr #0xc
	adc r0, r0, r1
	orr r3, r3, r0, lsl #20
	mov r0, #0xc8000
	mov r2, ip
	umull r1, r0, r11, r0
	mla r0, r11, r2, r0
	mov r2, #0xc8000
	mla r0, r10, r2, r0
	adds r2, r1, #0x800
	mov r1, ip
	adc r0, r0, r1
	mov r10, r2, lsr #0xc
	orr r10, r10, r0, lsl #20
	ldr r0, [sp, #8]
	ldmia r0, {r0, r1, r2}
	stmia r5, {r0, r1, r2}
	ldr r1, [sp, #0x20]
	ldr r0, [sp, #0x24]
	add r1, r1, r3
	add r0, r0, r10
	ldr r3, [sp, #0x14]
	str r1, [sp, #0x20]
	str r0, [sp, #0x24]
	ldmia r5, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r8, #4]
	ldr r0, [r8, #0x184]
	subs r0, r1, r0
	rsbmi r0, r0, #0
	cmp r0, #0x100000
	ble _021764A8
	add r0, r6, r9
	add r1, r4, r9
	mov r2, r5
	bl VEC_Subtract
	add r0, r6, r9
	ldr r9, [sp, #0x20]
	ldr r3, [sp, #0x28]
	mov r2, r8
	mov r8, r3, asr #0x1f
	str r8, [sp, #0xc]
	mov r8, #0x700
	umull r10, lr, r9, r8
	adds r8, r10, #0x800
	mov r10, #0
	mla lr, r9, r10, lr
	ldr ip, [sp, #0x24]
	mov r11, r9, asr #0x1f
	mov r10, #0x700
	mla lr, r11, r10, lr
	mov r8, r8, lsr #0xc
	adc r10, lr, #0
	orr r8, r8, r10, lsl #20
	sub r8, r9, r8
	str r8, [sp, #0x20]
	mov r8, #0x700
	umull r10, r8, ip, r8
	adds r9, r10, #0x800
	mov r10, #0
	mov r1, ip, asr #0x1f
	str r1, [sp, #0x18]
	mla r8, ip, r10, r8
	ldr r10, [sp, #0x18]
	mov r11, #0x700
	mla r8, r10, r11, r8
	mov r9, r9, lsr #0xc
	adc r8, r8, #0
	orr r9, r9, r8, lsl #20
	sub r8, ip, r9
	str r8, [sp, #0x24]
	mov r8, r11
	umull r10, r8, r3, r8
	adds r9, r10, #0x800
	mov r10, #0
	mla r8, r3, r10, r8
	ldr r11, [sp, #0xc]
	mov r10, #0x700
	mla r8, r11, r10, r8
	mov r9, r9, lsr #0xc
	adc r8, r8, #0
	orr r9, r9, r8, lsl #20
	sub r3, r3, r9
	mov r1, r5
	str r3, [sp, #0x28]
	bl VEC_Subtract
_021764A8:
	add r0, r6, r7, lsl #1
	add r10, r0, #0x300
	ldrsh r0, [r10, #0]
	cmp r0, #0
	blt _021765DC
	mov r0, #0xc
	mul r8, r7, r0
	add r9, r6, r8
	add r3, sp, #0x44
	ldmia r9, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [sp, #0x48]
	add r11, r9, #0x180
	rsb r0, r0, #0
	str r0, [sp, #0x48]
	add r3, sp, #0x38
	ldmia r11, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [sp, #0x3c]
	ldr r2, =0x00007FFF
	rsb r1, r1, #0
	str r1, [sp, #0x3c]
	ldrsh r3, [r10, #0]
	add r0, sp, #0x44
	add r1, sp, #0x38
	mov r3, r3, lsl #2
	rsb r3, r3, #0x10
	mov r3, r3, lsl #0x10
	mov r3, r3, lsr #0x10
	bl BossFFX__DrawSpark
	mov r0, r9
	add r1, r4, r8
	mov r2, r5
	bl VEC_Subtract
	ldr r1, [sp, #0x20]
	ldr r0, [sp, #0x24]
	mov r1, r1, asr #2
	str r1, [sp, #0x20]
	ldr r1, [sp, #0x28]
	mov r0, r0, asr #2
	mov r1, r1, asr #2
	str r0, [sp, #0x24]
	str r1, [sp, #0x28]
	mov r2, r9
	mov r0, r9
	mov r1, r5
	bl VEC_Subtract
	add r0, r4, r8
	mov r2, r0
	mov r1, r5
	bl VEC_Subtract
	ldr r0, [sp]
	ldr r0, [r0, #0x2c]
	cmp r0, #0
	beq _0217658C
	cmp r0, #0xc
	blt _021765A0
_0217658C:
	add r0, r6, r7, lsl #1
	add r0, r0, #0x300
	ldrsh r1, [r0, #0]
	add r1, r1, #1
	strh r1, [r0]
_021765A0:
	add r0, r6, r7, lsl #1
	add r1, r0, #0x300
	ldrsh r0, [r1, #0]
	cmp r0, #4
	ble _021765D0
	ldr r0, [sp]
	ldr r0, [r0, #0x28]
	cmp r0, #0
	ldrne r0, [sp, #0x10]
	strneh r0, [r1]
	moveq r0, #0
	streqh r0, [r1]
_021765D0:
	mov r0, #0
	str r0, [sp, #4]
	b _021765E4
_021765DC:
	add r0, r0, #1
	strh r0, [r10]
_021765E4:
	add r0, r7, #1
	mov r0, r0, lsl #0x10
	mov r7, r0, lsr #0x10
	cmp r7, #0x20
	blo _02176230
	ldr r0, [sp, #4]
	cmp r0, #0
	addeq sp, sp, #0x50
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, [sp]
	ldr r0, [r0, #0x18]
	orr r1, r0, #4
	ldr r0, [sp]
	str r1, [r0, #0x18]
	add sp, sp, #0x50
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// the flame behind a missile
NONMATCH_FUNC StageTask *BossFFX__CreateMissileJet(StageTask *missile)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_EFFECT, TASK_GROUP(4));
    StageTask__SetType(work, 5);
    ObjAction3dNNModelLoad(work, NULL, "bsef8_z_jet.nsbmd", 0, NULL, gGameArchiveStage);
    work->flag |= 2;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;
    work->obj_3d->ani.work.scale.x = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.y = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.z = BOSSF_MODEL_SCALE;
    StageTask__SetParent(work, missile, 0x400);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    work->userWork = 0x10000;
    SetTaskState(work, BossFFX__State_MissileJet);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r5, r0
	mov r0, #0x1a00
	mov r1, #4
	bl CreateStageTaskEx_
	mov r1, #5
	mov r4, r0
	bl StageTask__SetType
	mov r1, #0
	ldr r0, =gGameArchiveStage
	str r1, [sp]
	ldr r3, [r0, #0]
	ldr r2, =aBsef8ZJetNsbmd_0
	mov r0, r4
	str r3, [sp, #4]
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r0, [r4, #0x18]
	mov r1, r5
	orr r0, r0, #2
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	ldr r3, =0x000034CC
	orr r0, r0, #0x180
	str r0, [r4, #0x20]
	ldr r2, [r4, #0x1c]
	mov r0, r4
	orr r2, r2, #0x2100
	str r2, [r4, #0x1c]
	ldr ip, [r4, #0x12c]
	mov r2, #0x400
	str r3, [ip, #0x18]
	str r3, [ip, #0x1c]
	str r3, [ip, #0x20]
	bl StageTask__SetParent
	ldr r1, [r4, #0x20]
	mov r0, #0x10000
	orr r1, r1, #4
	str r1, [r4, #0x20]
	str r0, [r4, #0x28]
	ldr r1, =BossFFX__State_MissileJet
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// flickers, longer while the missile takes off
NONMATCH_FUNC void BossFFX__State_MissileJet(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *missile = work->parentObj;

    if (missile->state == (StageTaskState)BossFMissile__State_Launch)
        work->scale.z = 0x2000;
    else if (((GameObjectTask *)missile)->mapObject->width != 0)
        work->scale.z = 0x1000;

    if ((work->displayFlag & DISPLAY_FLAG_DISABLE_DRAW) != 0)
        return;

    fx32 scale = (work->userTimer & 4) != 0 ? 0x1000 : 0xA00;
    if ((work->userTimer & 2) != 0)
        scale = 0x600;
    work->scale.x = work->scale.y = scale;

    u16 alpha = work->userTimer * 2;
    if ((work->userTimer & 0x10) == 0)
        alpha &= 0x1F;
    else
        alpha = 0x1F - (alpha & 0x1F);
    if (alpha == 0)
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    work->userTimer++;

    NNS_G3dMdlSetMdlPolygonIDAll(work->obj_3d->ani.renderObj.resMdl, 5);
    NNS_G3dMdlSetMdlAlphaAll(work->obj_3d->ani.renderObj.resMdl, alpha);
    work->obj_3d->ani.work.rotation = missile->obj_3d->ani.work.rotation;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r4, [r6, #0x11c]
	ldr r0, =BossFMissile__State_Launch
	ldr r1, [r4, #0xf4]
	cmp r1, r0
	moveq r0, #0x2000
	streq r0, [r6, #0x40]
	beq _02176738
	ldr r0, [r4, #0x340]
	ldrb r0, [r0, #8]
	cmp r0, #0
	movne r0, #0x1000
	strne r0, [r6, #0x40]
_02176738:
	ldr r0, [r6, #0x20]
	tst r0, #0x20
	ldmneia sp!, {r4, r5, r6, pc}
	ldr r0, [r6, #0x2c]
	tst r0, #4
	beq _0217675C
	tst r0, #2
	mov r0, #0x1000
	b _02176764
_0217675C:
	tst r0, #2
	mov r0, #0xa00
_02176764:
	movne r0, #0x600
	str r0, [r6, #0x38]
	str r0, [r6, #0x3c]
	ldr r0, [r6, #0x2c]
	tst r0, #0x10
	mov r0, r0, lsl #1
	andeq r5, r0, #0x1f
	beq _02176794
	and r0, r0, #0x1f
	rsb r0, r0, #0x1f
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
_02176794:
	cmp r5, #0
	ldreq r0, [r6, #0x20]
	mov r1, #5
	orreq r0, r0, #0x20
	streq r0, [r6, #0x20]
	ldr r0, [r6, #0x2c]
	add r0, r0, #1
	str r0, [r6, #0x2c]
	ldr r0, [r6, #0x12c]
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlPolygonIDAll
	ldr r0, [r6, #0x12c]
	mov r1, r5
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlAlphaAll
	ldr r0, [r4, #0x12c]
	ldr r1, [r6, #0x12c]
	add r5, r0, #0x24
	add r4, r1, #0x24
	ldmia r5!, {r0, r1, r2, r3}
	stmia r4!, {r0, r1, r2, r3}
	ldmia r5!, {r0, r1, r2, r3}
	stmia r4!, {r0, r1, r2, r3}
	ldr r0, [r5, #0]
	str r0, [r4]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// the robot's float
NONMATCH_FUNC StageTask *BossFFX__CreateHover(StageTask *body)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_EFFECT, TASK_GROUP(4));
    StageTask__SetType(work, 5);
    ObjAction3dNNModelLoad(work, NULL, "bsef8_float1.nsbmd", 0, NULL, gGameArchiveStage);
    ObjAction3dNNMotionLoad(work, NULL, "bsef8_float1.nsbca", NULL, gGameArchiveStage);
    ObjAction3dNNMotionLoad(work, NULL, "bsef8_float1.nsbva", NULL, gGameArchiveStage);
    ObjAction3dNNMotionLoad(work, NULL, "bsef8_float1.nsbma", NULL, gGameArchiveStage);
    StageTask__SetAnimation(work, 0);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_VIS_ANIM, work->obj_3d->resources[B3D_RESOURCE_VIS_ANIM], 0, NULL);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_MAT_ANIM, work->obj_3d->resources[B3D_RESOURCE_MAT_ANIM], 0, NULL);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    work->flag |= 2;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;
    work->userTimer = 26;
    StageTask__SetParent(work, body, 0);
    SetTaskState(work, BossFFX__State_Hover);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r5, r0
	mov r0, #0x1a00
	mov r1, #4
	bl CreateStageTaskEx_
	mov r1, #5
	mov r4, r0
	bl StageTask__SetType
	mov r1, #0
	ldr r0, =gGameArchiveStage
	str r1, [sp]
	ldr r3, [r0, #0]
	ldr r2, =aBsef8Float1Nsb_3
	mov r0, r4
	str r3, [sp, #4]
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	mov r1, #0
	str r2, [sp]
	ldr r2, =aBsef8Float1Nsb_4
	mov r3, r1
	bl ObjAction3dNNMotionLoad
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	mov r1, #0
	str r2, [sp]
	ldr r2, =aBsef8Float1Nsb_5
	mov r3, r1
	bl ObjAction3dNNMotionLoad
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	mov r1, #0
	str r2, [sp]
	ldr r2, =aBsef8Float1Nsb_6
	mov r3, r1
	bl ObjAction3dNNMotionLoad
	mov r0, r4
	mov r1, #0
	bl StageTask__SetAnimation
	ldr r0, [r4, #0x12c]
	mov r3, #0
	str r3, [sp]
	mov r1, #4
	ldr r2, [r0, #0x158]
	bl AnimatorMDL__SetAnimation
	ldr r0, [r4, #0x12c]
	mov r3, #0
	str r3, [sp]
	mov r1, #1
	ldr r2, [r0, #0x14c]
	bl AnimatorMDL__SetAnimation
	ldr r0, [r4, #0x20]
	orr r0, r0, #4
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x18]
	orr r0, r0, #2
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x180
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x1c]
	orr r0, r0, #0x2100
	str r0, [r4, #0x1c]
	mov r3, #0x1a
	mov r0, r4
	mov r1, r5
	mov r2, #0
	str r3, [r4, #0x2c]
	bl StageTask__SetParent
	ldr r1, =BossFFX__State_Hover
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// stays on the robot's body while it floats
NONMATCH_FUNC void BossFFX__State_Hover(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *body   = work->parentObj;
    BossFStage *stage = TaskGetWork(BossFStage__Singleton, BossFStage);
    BossFWorker *worker = GetStageTaskWorker(body, BossFWorker);

    MI_Copy36B(&worker->bodyMatrix, &work->obj_3d->ani.work.rotation);
    work->position.x = worker->bodyMatrix.m[3][0];
    work->position.y = -worker->bodyMatrix.m[3][1];
    work->position.z = worker->bodyMatrix.m[3][2];

    if ((stage->flags & BOSSFSTAGE_FLAG_BGM_KEEP) != 0)
        work->flag |= 4;

    if ((stage->flags & BOSSFSTAGE_FLAG_NO_ACTIONS) != 0)
    {
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        return;
    }

    if ((stage->flags & BOSSFSTAGE_FLAG_SHIPLIGHTS) == 0)
    {
        work->userTimer--;
        if (work->userTimer == 0)
            work->flag |= 4;
    }

    BossFShipLight__HandleVisibility(work, FALSE);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r1, =BossFStage__Singleton
	mov r4, r0
	ldr r5, [r4, #0x11c]
	ldr r0, [r1, #0]
	bl GetTaskWork_
	ldr ip, [r5, #0x124]
	ldr r1, [r4, #0x12c]
	add r6, ip, #0x1b8
	mov lr, r0
	add r5, r1, #0x24
	ldmia r6!, {r0, r1, r2, r3}
	stmia r5!, {r0, r1, r2, r3}
	ldmia r6!, {r0, r1, r2, r3}
	stmia r5!, {r0, r1, r2, r3}
	ldr r0, [r6, #0]
	str r0, [r5]
	ldr r0, [ip, #0x1e0]
	ldr r2, [ip, #0x1e4]
	rsb r1, r0, #0
	ldr r0, [ip, #0x1dc]
	str r0, [r4, #0x44]
	str r1, [r4, #0x48]
	str r2, [r4, #0x4c]
	ldr r0, [lr, #0x384]
	tst r0, #0x400
	ldrne r0, [r4, #0x18]
	orrne r0, r0, #4
	strne r0, [r4, #0x18]
	ldr r0, [lr, #0x384]
	tst r0, #0x10
	beq _021769E8
	ldr r0, [r4, #0x20]
	bic r0, r0, #0x20
	str r0, [r4, #0x20]
	ldmia sp!, {r4, r5, r6, pc}
_021769E8:
	tst r0, #1
	bne _02176A08
	ldr r0, [r4, #0x2c]
	subs r0, r0, #1
	str r0, [r4, #0x2c]
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #4
	streq r0, [r4, #0x18]
_02176A08:
	mov r0, r4
	mov r1, #0
	bl BossFShipLight__HandleVisibility
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFFX__State_VisibleUpper(StageTask *work)
{
#ifdef NON_MATCHING
    BossFShipLight__HandleVisibility(work, FALSE);
#else
    // clang-format off
	ldr ip, =BossFShipLight__HandleVisibility
	mov r1, #0
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void BossFFX__State_VisibleLower(StageTask *work)
{
#ifdef NON_MATCHING
    BossFShipLight__HandleVisibility(work, TRUE);
#else
    // clang-format off
	ldr ip, =BossFShipLight__HandleVisibility
	mov r1, #1
	bx ip
// clang-format on
#endif
}

// the mark a ship cannon aims with, going round the screen while it charges
NONMATCH_FUNC StageTask *BossFFX__CreateTarget(StageTask *cannon)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_TARGET, TASK_GROUP(4));
    StageTask__SetType(work, 5);
    ObjObjectAction3dBACLoad(work, NULL, "bsef8_target.bac", 0xFFFF, 0xFFFF, NULL, gGameArchiveStage);
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_33;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    work->displayFlag |= DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;
    StageTask__SetAnimation(work, 0);
    work->flag |= 2;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;
    StageTask__SetParent(work, cannon, 0);
    work->userTimer = 1;
    SetTaskState(work, BossFFX__State_Target);
    work->userFlag |= mtMathRand() & 3;
    BossFFX__CreateKeyPrompt(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r5, r0
	mov r0, #0x4800
	mov r1, #4
	bl CreateStageTaskEx_
	mov r1, #5
	mov r4, r0
	bl StageTask__SetType
	ldr r3, =0x0000FFFF
	mov r1, #0
	str r3, [sp]
	ldr r0, =gGameArchiveStage
	str r1, [sp, #4]
	ldr r0, [r0, #0]
	ldr r2, =aBsef8TargetBac_0
	str r0, [sp, #8]
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	ldr r0, [r4, #0x134]
	mov r1, #0x1d
	strb r1, [r0, #0xa]
	ldr r0, [r4, #0x134]
	mov r1, #7
	strb r1, [r0, #0xb]
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #0x20000
	str r1, [r4, #0x20]
	mov r1, #0
	bl StageTask__SetAnimation
	mov r1, r5
	ldr r2, [r4, #0x18]
	mov r0, r4
	orr r2, r2, #2
	str r2, [r4, #0x18]
	ldr r3, [r4, #0x20]
	mov r2, #0
	orr r3, r3, #0x180
	str r3, [r4, #0x20]
	ldr r3, [r4, #0x1c]
	orr r3, r3, #0x2100
	str r3, [r4, #0x1c]
	bl StageTask__SetParent
	mov r0, #1
	str r0, [r4, #0x2c]
	ldr r0, =BossFFX__State_Target
	ldr r3, =_mt_math_rand
	str r0, [r4, #0xf4]
	ldr r5, [r3, #0]
	ldr r1, =0x00196225
	ldr r2, =0x3C6EF35F
	mov r0, r4
	mla r1, r5, r1, r2
	str r1, [r3]
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	and r1, r1, #3
	ldr r2, [r4, #0x24]
	orr r1, r2, r1
	str r1, [r4, #0x24]
	bl BossFFX__CreateKeyPrompt
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// the mark closes in on the player's height as the cannon charges
NONMATCH_FUNC void BossFFX__State_Target(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *cannon             = work->parentObj;
    BossFShipCannonWorker *worker = GetStageTaskWorker(cannon, BossFShipCannonWorker);
    BossFStage *stage             = TaskGetWork(BossFStage__Singleton, BossFStage);

    work->position.x = 0x80000;
    work->position.y = 0x60000;

    fx32 ratio = FX_Div(worker->pitch, 0x1F80);
    if (ratio >= 0x1000)
    {
        ratio = 0x1000;
        if ((work->moveFlag & STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT) != 0)
        {
            work->moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
            work->shakeTimer   = 0x8000;
            work->hitstopTimer = 0x8000;
        }
    }

    work->userWork = MultiplyFX(ratio, 0x110000);
    if (work->userWork < 0x88000)
    {
        work->position.y = work->position.y - work->userWork;
    }
    else
    {
        work->position.y += 0x110000;
        work->position.y -= work->userWork;
    }

    if (work->hitstopTimer == 0 && (work->moveFlag & STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT) == 0)
    {
        u16 phase = BossFStage__GetPhase();

        s32 speed = 0x100;
        if (phase == 3)
            speed += 0x40;
        if (stage->field_380 != 0)
            speed -= stage->field_380 * 0x24;

        u16 angle   = (worker->chargeTime - 8) * speed;
        u16 angleX  = angle;
        u16 angleY  = angle;
        fx32 radiusY = 0x38000;
        fx32 radiusX;

        switch (phase)
        {
            case 0:
                angleY  = 0;
                radiusX = 0x60000;
                break;

            case 1:
                angleX  = angle * 2;
                radiusX = 0x48000;
                radiusY = 0x40000;
                break;

            case 2:
                angleY  = angle * 2;
                radiusX = 0x5A000;
                radiusY = 0x48000;
                break;

            case 3:
                angleX  = angle * 4;
                angleY  = angle * 2;
                radiusX = 0x40000;
                break;

            default:
                angleX  = angle * 8;
                angleY  = angle * 4;
                radiusX = 0x40000;
                radiusY = 0x30000;
                break;
        }

        if ((work->userFlag & 1) != 0)
            radiusX = -radiusX;
        if ((work->userFlag & 2) != 0)
            radiusY = -radiusY;

        fx32 moveX = 0 + MultiplyFX(radiusX, SinFX(angleX));
        fx32 moveY = 0 - MultiplyFX(radiusY, SinFX(angleY));
        work->position.x += moveX;
        work->position.y += moveY;

        if (worker->chargeTime > 20)
        {
            if (MATH_ABS(moveX) <= 0x10000 && MATH_ABS(moveY) <= 0x10000)
            {
                work->scale.x = work->scale.y = work->scale.z = 0x1200;
                work->userFlag |= 8;
            }
            else
            {
                work->scale.x = work->scale.y = work->scale.z = 0x1000;
                work->userFlag &= ~8;
            }
        }
    }

    if (work->userTimer <= 0x1F)
    {
        work->obj_2dIn3d->ani.polygonAttr.alpha = work->userTimer;
        work->userTimer++;
    }

    if (cannon->state != (StageTaskState)BossFShipCannon__State_Aim)
    {
        if ((cannon->userFlag & 8) == 0)
        {
            work->flag |= 4;
        }
        else
        {
            work->userTimer  = 0;
            work->shakeTimer = 0x8000;
            SetTaskState(work, BossFFX__State_TargetFade);
        }
    }

    if (work->userWork < 0x88000)
        BossFShipLight__HandleVisibility(work, TRUE);
    else
        BossFShipLight__HandleVisibility(work, FALSE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r4, r0
	ldr r0, =BossFStage__Singleton
	ldr r5, [r4, #0x11c]
	ldr r0, [r0, #0]
	ldr r6, [r5, #0x124]
	bl GetTaskWork_
	mov r1, #0x80000
	str r1, [r4, #0x44]
	mov r1, #0x60000
	str r1, [r4, #0x48]
	mov r7, r0
	ldrh r0, [r6, #8]
	mov r1, #0x1f80
	bl FX_Div
	cmp r0, #0x1000
	blt _02176BC8
	ldr r1, [r4, #0x1c]
	mov r0, #0x1000
	tst r1, #0x2000
	beq _02176BC8
	bic r1, r1, #0x2000
	str r1, [r4, #0x1c]
	mov r1, #0x8000
	str r1, [r4, #4]
	str r1, [r4, #8]
_02176BC8:
	mov r1, #0x110000
	mov r2, #0
	umull ip, r3, r0, r1
	mla r3, r0, r2, r3
	mov r0, r0, asr #0x1f
	mla r3, r0, r1, r3
	adds r2, ip, #0x800
	adc r0, r3, #0
	mov r1, r2, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r4, #0x28]
	ldr r0, [r4, #0x48]
	cmp r1, #0x88000
	sublo r0, r0, r1
	blo _02176C14
	add r1, r0, #0x110000
	str r1, [r4, #0x48]
	ldr r0, [r4, #0x28]
	sub r0, r1, r0
_02176C14:
	str r0, [r4, #0x48]
	ldr r0, [r4, #8]
	cmp r0, #0
	bne _02176DE8
	ldr r0, [r4, #0x1c]
	tst r0, #0x2000
	bne _02176DE8
	bl BossFStage__GetPhase
	add r7, r7, #0x300
	ldrh ip, [r7, #0x80]
	mov r2, #0x100
	cmp r0, #3
	addeq r2, r2, #0x40
	cmp ip, #0
	movne r7, #0x24
	mulne r7, ip, r7
	subne r2, r2, r7
	ldr r7, [r6, #0x18]
	mov r3, #0
	sub r7, r7, #8
	mul r2, r7, r2
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	mov r1, #0x38000
	cmp r0, #3
	mov r7, r2
	addls pc, pc, r0, lsl #2
	b _02176CE0
_02176C84:
	b _02176C94
	b _02176CA0
	b _02176CB4
	b _02176CC8
_02176C94:
	mov r2, #0
	mov r0, #0x60000
	b _02176CF8
_02176CA0:
	mov r0, r2, lsl #0x11
	mov r7, r0, lsr #0x10
	mov r0, #0x48000
	mov r1, #0x40000
	b _02176CF8
_02176CB4:
	mov r0, r2, lsl #0x11
	mov r2, r0, lsr #0x10
	mov r0, #0x5a000
	mov r1, #0x48000
	b _02176CF8
_02176CC8:
	mov r0, r2, lsl #0x12
	mov r2, r2, lsl #0x11
	mov r7, r0, lsr #0x10
	mov r2, r2, lsr #0x10
	mov r0, #0x40000
	b _02176CF8
_02176CE0:
	mov r0, r7, lsl #0x13
	mov r1, r2, lsl #0x12
	mov r7, r0, lsr #0x10
	mov r2, r1, lsr #0x10
	mov r0, #0x40000
	mov r1, #0x30000
_02176CF8:
	ldr ip, [r4, #0x24]
	mov r2, r2, lsl #0x10
	tst ip, #1
	rsbne r0, r0, #0
	tst ip, #2
	mov ip, r2, lsr #0x10
	mov r7, r7, lsl #0x10
	mov r2, r7, lsr #0x10
	mov ip, ip, asr #4
	mov r2, r2, asr #4
	ldr r7, =FX_SinCosTable_
	mov ip, ip, lsl #2
	mov r2, r2, lsl #2
	ldrsh ip, [r7, ip]
	ldrsh r7, [r7, r2]
	rsbne r1, r1, #0
	smull lr, ip, r1, ip
	smull r7, r1, r0, r7
	adds lr, lr, #0x800
	adc r0, ip, #0
	mov ip, lr, lsr #0xc
	adds r7, r7, #0x800
	orr ip, ip, r0, lsl #20
	adc r0, r1, #0
	mov r1, r7, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r1, r3, r1
	ldr r2, [r4, #0x44]
	sub r3, r3, ip
	add r0, r2, r1
	str r0, [r4, #0x44]
	ldr r0, [r4, #0x48]
	add r0, r0, r3
	str r0, [r4, #0x48]
	ldr r0, [r6, #0x18]
	cmp r0, #0x14
	bls _02176DE8
	cmp r1, #0
	rsblt r1, r1, #0
	cmp r1, #0x10000
	bgt _02176DCC
	cmp r3, #0
	rsblt r3, r3, #0
	cmp r3, #0x10000
	bgt _02176DCC
	mov r0, #0x1200
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	ldr r0, [r4, #0x24]
	orr r0, r0, #8
	str r0, [r4, #0x24]
	b _02176DE8
_02176DCC:
	mov r0, #0x1000
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	ldr r0, [r4, #0x24]
	bic r0, r0, #8
	str r0, [r4, #0x24]
_02176DE8:
	ldr r0, [r4, #0x2c]
	cmp r0, #0x1f
	bgt _02176E18
	ldr r2, [r4, #0x134]
	mov r0, r0, lsl #0x1b
	ldr r1, [r2, #0xf4]
	bic r1, r1, #0x1f0000
	orr r0, r1, r0, lsr #11
	str r0, [r2, #0xf4]
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	str r0, [r4, #0x2c]
_02176E18:
	ldr r1, [r5, #0xf4]
	ldr r0, =BossFShipCannon__State_Aim
	cmp r1, r0
	beq _02176E58
	ldr r0, [r5, #0x24]
	tst r0, #8
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #4
	streq r0, [r4, #0x18]
	beq _02176E58
	mov r0, #0
	str r0, [r4, #0x2c]
	mov r1, #0x8000
	ldr r0, =BossFFX__State_TargetFade
	str r1, [r4, #4]
	str r0, [r4, #0xf4]
_02176E58:
	ldr r0, [r4, #0x28]
	cmp r0, #0x88000
	mov r0, r4
	bhs _02176E74
	mov r1, #1
	bl BossFShipLight__HandleVisibility
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02176E74:
	mov r1, #0
	bl BossFShipLight__HandleVisibility
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// the mark of a locked shot
NONMATCH_FUNC StageTask *BossFFX__CreateTargetLock(StageTask *cannon)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_TARGET, TASK_GROUP(4));
    StageTask__SetType(work, 5);
    ObjObjectAction3dBACLoad(work, NULL, "bsef8_target.bac", 0xFFFF, 0xFFFF, NULL, gGameArchiveStage);
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_33;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    work->displayFlag |= DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;
    StageTask__SetAnimation(work, 1);
    work->flag |= 2;
    work->displayFlag |= 0x1A0;
    work->moveFlag |= 0x2100;
    StageTask__SetParent(work, cannon, 0);
    work->scale.x    = 0x2000;
    work->scale.y    = 0x2000;
    work->scale.z    = 0x2000;
    work->position.x = 0x80000;
    work->position.y = 0x60000;
    work->userTimer  = 0;
    SetTaskState(work, BossFFX__State_TargetLock);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r5, r0
	mov r0, #0x4800
	mov r1, #4
	bl CreateStageTaskEx_
	mov r1, #5
	mov r4, r0
	bl StageTask__SetType
	ldr r3, =0x0000FFFF
	mov r1, #0
	str r3, [sp]
	ldr r0, =gGameArchiveStage
	str r1, [sp, #4]
	ldr r0, [r0, #0]
	ldr r2, =aBsef8TargetBac_0
	str r0, [sp, #8]
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	ldr r0, [r4, #0x134]
	mov r1, #0x1d
	strb r1, [r0, #0xa]
	ldr r0, [r4, #0x134]
	mov r1, #7
	strb r1, [r0, #0xb]
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #0x20000
	str r1, [r4, #0x20]
	mov r1, #1
	bl StageTask__SetAnimation
	mov r1, r5
	ldr r2, [r4, #0x18]
	mov r0, r4
	orr r2, r2, #2
	str r2, [r4, #0x18]
	ldr r3, [r4, #0x20]
	mov r2, #0
	orr r3, r3, #0x1a0
	str r3, [r4, #0x20]
	ldr r3, [r4, #0x1c]
	orr r3, r3, #0x2100
	str r3, [r4, #0x1c]
	bl StageTask__SetParent
	mov r0, #0x2000
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	mov r0, #0x80000
	str r0, [r4, #0x44]
	mov r0, #0x60000
	str r0, [r4, #0x48]
	mov r0, #0
	str r0, [r4, #0x2c]
	ldr r1, =BossFFX__State_TargetLock
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFFX__State_TargetLock(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *cannon = work->parentObj;

    if (work->userTimer > 0x38)
    {
        work->scale.x = work->scale.y = work->scale.z = ObjShiftSet(work->scale.x, 0x1000, 2, 0, 0x40);
        BossFShipLight__HandleVisibility(work, FALSE);
    }
    else
    {
        work->userTimer++;
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    }

    if (cannon->state == (StageTaskState)BossFShipCannon__State_Aim)
        return;

    if ((cannon->userFlag & 8) == 0)
    {
        work->flag |= 4;
        return;
    }

    work->userTimer  = 0;
    work->shakeTimer = 0x8000;
    SetTaskState(work, BossFFX__State_TargetFade);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x2c]
	ldr r4, [r5, #0x11c]
	cmp r0, #0x38
	ble _02176FE0
	mov r0, #0x40
	str r0, [sp]
	ldr r0, [r5, #0x38]
	mov r1, #0x1000
	mov r2, #2
	mov r3, #0
	bl ObjShiftSet
	mov r2, r0
	str r2, [r5, #0x38]
	str r2, [r5, #0x3c]
	mov r0, r5
	mov r1, #0
	str r2, [r5, #0x40]
	bl BossFShipLight__HandleVisibility
	b _02176FF4
_02176FE0:
	add r0, r0, #1
	str r0, [r5, #0x2c]
	ldr r0, [r5, #0x20]
	orr r0, r0, #0x20
	str r0, [r5, #0x20]
_02176FF4:
	ldr r1, [r4, #0xf4]
	ldr r0, =BossFShipCannon__State_Aim
	cmp r1, r0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x24]
	tst r0, #8
	ldreq r0, [r5, #0x18]
	orreq r0, r0, #4
	streq r0, [r5, #0x18]
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, #0
	str r0, [r5, #0x2c]
	mov r1, #0x8000
	ldr r0, =BossFFX__State_TargetFade
	str r1, [r5, #4]
	str r0, [r5, #0xf4]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the mark grows and fades out as the shot goes
NONMATCH_FUNC void BossFFX__State_TargetFade(StageTask *work)
{
#ifdef NON_MATCHING
    work->scale.x = work->scale.y = work->scale.z = ObjShiftSet(work->scale.x, 0x4000, 2, 0, 0x40);

    s32 alpha = 0x1F - work->userTimer * 8;
    if (alpha < 1)
        alpha = 1;
    work->obj_2dIn3d->ani.polygonAttr.alpha = alpha;
    work->userTimer++;

    if (work->obj_2dIn3d->ani.polygonAttr.alpha <= 1)
    {
        work->flag |= 4;
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    }

    BossFShipLight__HandleVisibility(work, FALSE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r1, #0x40
	str r1, [sp]
	mov r4, r0
	ldr r0, [r4, #0x38]
	mov r1, #0x4000
	mov r2, #2
	mov r3, #0
	bl ObjShiftSet
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	ldr r0, [r4, #0x2c]
	ldr r2, [r4, #0x134]
	mov r0, r0, lsl #3
	rsb r0, r0, #0x1f
	ldr r1, [r2, #0xf4]
	cmp r0, #1
	movlt r0, #1
	mov r0, r0, lsl #0x1b
	bic r1, r1, #0x1f0000
	orr r0, r1, r0, lsr #11
	str r0, [r2, #0xf4]
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	str r0, [r4, #0x2c]
	ldr r0, [r4, #0x134]
	ldr r0, [r0, #0xf4]
	mov r0, r0, lsl #0xb
	mov r0, r0, lsr #0x1b
	cmp r0, #1
	bhi _021770DC
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x20
	str r0, [r4, #0x20]
_021770DC:
	mov r0, r4
	mov r1, #0
	bl BossFShipLight__HandleVisibility
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// what a ship cannon draws in as it charges
NONMATCH_FUNC StageTask *BossFFX__CreateCharge(StageTask *cannon)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_EFFECT, TASK_GROUP(4));
    StageTask__SetType(work, 5);
    ObjAction3dNNModelLoad(work, NULL, "bsef8_in.nsbmd", 0, NULL, gGameArchiveStage);
    ObjAction3dNNMotionLoad(work, NULL, "bsef8_in.nsbca", NULL, gGameArchiveStage);
    ObjAction3dNNMotionLoad(work, NULL, "bsef8_in.nsbma", NULL, gGameArchiveStage);
    StageTask__SetAnimation(work, 0);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_MAT_ANIM, work->obj_3d->resources[B3D_RESOURCE_MAT_ANIM], 0, NULL);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    work->position = cannon->position;
    work->position.y -= 0x10000;
    work->obj_3d->ani.work.rotation = cannon->obj_3d->ani.work.rotation;
    work->flag |= 2;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;
    work->obj_3d->ani.work.scale.x = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.y = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.z = BOSSF_MODEL_SCALE;
    StageTask__SetParent(work, cannon, 0);
    SetTaskState(work, BossFFX__State_Charge);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r5, r0
	mov r0, #0x1a00
	mov r1, #4
	bl CreateStageTaskEx_
	mov r1, #5
	mov r4, r0
	bl StageTask__SetType
	mov r1, #0
	ldr r0, =gGameArchiveStage
	str r1, [sp]
	ldr r3, [r0, #0]
	ldr r2, =aBsef8InNsbmd_0
	mov r0, r4
	str r3, [sp, #4]
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	mov r1, #0
	str r2, [sp]
	ldr r2, =aBsef8InNsbca_0
	mov r3, r1
	bl ObjAction3dNNMotionLoad
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	mov r1, #0
	str r2, [sp]
	ldr r2, =aBsef8InNsbma_0
	mov r3, r1
	bl ObjAction3dNNMotionLoad
	mov r0, r4
	mov r1, #0
	bl StageTask__SetAnimation
	ldr r0, [r4, #0x12c]
	mov r3, #0
	str r3, [sp]
	mov r1, #1
	ldr r2, [r0, #0x14c]
	bl AnimatorMDL__SetAnimation
	ldr r1, [r4, #0x20]
	add r0, r5, #0x44
	orr r1, r1, #4
	str r1, [r4, #0x20]
	add r3, r4, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r4, #0x48]
	sub r0, r0, #0x10000
	str r0, [r4, #0x48]
	ldr r1, [r4, #0x12c]
	ldr r0, [r5, #0x12c]
	add ip, r1, #0x24
	add lr, r0, #0x24
	ldmia lr!, {r0, r1, r2, r3}
	stmia ip!, {r0, r1, r2, r3}
	ldmia lr!, {r0, r1, r2, r3}
	stmia ip!, {r0, r1, r2, r3}
	ldr r0, [lr]
	str r0, [ip]
	ldr r0, [r4, #0x18]
	orr r0, r0, #2
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x180
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x1c]
	orr r0, r0, #0x2100
	str r0, [r4, #0x1c]
	ldr ip, [r4, #0x12c]
	ldr r3, =0x000034CC
	mov r0, r4
	str r3, [ip, #0x18]
	str r3, [ip, #0x1c]
	mov r1, r5
	mov r2, #0
	str r3, [ip, #0x20]
	bl StageTask__SetParent
	ldr r1, =BossFFX__State_Charge
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFFX__State_Charge(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *cannon = work->parentObj;

    NNS_G3dMdlSetMdlAlphaAll(work->obj_3d->ani.renderObj.resMdl, 0x10);

    if (cannon->state != (StageTaskState)BossFShipCannon__State_Stunned)
        work->flag |= 4;

    BossFShipLight__HandleVisibility(work, TRUE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x12c]
	ldr r4, [r5, #0x11c]
	ldr r0, [r0, #0x94]
	mov r1, #0x10
	bl NNS_G3dMdlSetMdlAlphaAll
	ldr r1, [r4, #0xf4]
	ldr r0, =BossFShipCannon__State_Stunned
	cmp r1, r0
	ldrne r0, [r5, #0x18]
	mov r1, #1
	orrne r0, r0, #4
	strne r0, [r5, #0x18]
	mov r0, r5
	bl BossFShipLight__HandleVisibility
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the button the player is told to press on the mark
NONMATCH_FUNC StageTask *BossFFX__CreateKeyPrompt(StageTask *target)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_EFFECT, TASK_GROUP(4));
    StageTask__SetType(work, 5);
    ObjObjectAction2dBACLoad(work, NULL, "ac_fix_key.bac", NULL, gGameArchiveStage, 0xFFFF);
    work->flag |= 0x100;
    ObjActionAllocSpritePalette(work, 5, 0x5A);
    StageTask__SetAnimation(work, 5);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    work->flag |= 2;
    work->displayFlag |= 0x1A0;
    work->moveFlag |= 0x2100;
    StageTask__SetParent(work, target, 0);
    work->position.x = 0x80000;
    work->position.y = 0xA0000;
    work->userTimer  = 0;
    work->userWork   = 0;
    SetTaskState(work, BossFFX__State_KeyPrompt);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r5, r0
	mov r0, #0x1a00
	mov r1, #4
	bl CreateStageTaskEx_
	mov r1, #5
	mov r4, r0
	bl StageTask__SetType
	ldr r0, =gGameArchiveStage
	mov r1, #0
	ldr r0, [r0, #0]
	ldr r3, =0x0000FFFF
	str r0, [sp]
	ldr r2, =aAcFixKeyBac_0
	mov r0, r4
	str r3, [sp, #4]
	mov r3, r1
	bl ObjObjectAction2dBACLoad
	ldr r1, [r4, #0x18]
	mov r0, r4
	orr r1, r1, #0x100
	str r1, [r4, #0x18]
	mov r1, #5
	mov r2, #0x5a
	bl ObjActionAllocSpritePalette
	mov r0, r4
	mov r1, #5
	bl StageTask__SetAnimation
	mov r1, r5
	ldr r2, [r4, #0x20]
	mov r0, r4
	orr r2, r2, #4
	str r2, [r4, #0x20]
	ldr r3, [r4, #0x18]
	mov r2, #0
	orr r3, r3, #2
	str r3, [r4, #0x18]
	ldr r3, [r4, #0x20]
	orr r3, r3, #0x1a0
	str r3, [r4, #0x20]
	ldr r3, [r4, #0x1c]
	orr r3, r3, #0x2100
	str r3, [r4, #0x1c]
	bl StageTask__SetParent
	mov r0, #0x80000
	str r0, [r4, #0x44]
	mov r0, #0xa0000
	str r0, [r4, #0x48]
	mov r0, #0
	str r0, [r4, #0x2c]
	str r0, [r4, #0x28]
	ldr r1, =BossFFX__State_KeyPrompt
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// shown once the mark is on the player
NONMATCH_FUNC void BossFFX__State_KeyPrompt(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *target = work->parentObj;
    StageTask *cannon = target->parentObj;

    if ((target->userFlag & 8) != 0)
    {
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        work->userWork = 1;
    }

    if (cannon->state != (StageTaskState)BossFShipCannon__State_Aim)
        work->flag |= 4;

    if (work->userWork != 0)
        BossFShipLight__HandleVisibility(work, FALSE);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r2, [r0, #0x11c]
	ldr r1, [r2, #0x24]
	ldr r3, [r2, #0x11c]
	tst r1, #8
	beq _021773C8
	ldr r2, [r0, #0x20]
	mov r1, #1
	bic r2, r2, #0x20
	str r2, [r0, #0x20]
	str r1, [r0, #0x28]
_021773C8:
	ldr r2, [r3, #0xf4]
	ldr r1, =BossFShipCannon__State_Aim
	cmp r2, r1
	ldrne r1, [r0, #0x18]
	orrne r1, r1, #4
	strne r1, [r0, #0x18]
	ldr r1, [r0, #0x28]
	cmp r1, #0
	ldmeqia sp!, {r3, pc}
	mov r1, #0
	bl BossFShipLight__HandleVisibility
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// a row of four explosions that drifts off at growing speeds
NONMATCH_FUNC StageTask *BossFFX__CreateBombLine(StageTask *parent, VecFx32 *position, VecFx32 *velocity)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_BLAST, TASK_GROUP(2));
    StageTask__SetType(work, 6);
    SetTaskPauseLevel(work->taskRef, 0);
    BossFBlastWorker *worker = StageTask__AllocateWorker(work, sizeof(BossFBlastWorker));
    ObjObjectAction3dBACLoad(work, NULL, "bsef_bomb.bac", 0xFFFF, 0xFFFF, NULL, gGameArchiveStage);
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_33;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SetTaskOutFunc(work, BossFBlast__Draw);
    work->flag |= 0x12;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x100;
    StageTask__SetParent(work, parent, 0);
    work->position = *position;
    StageTask__InitSeqPlayer(work);
    BossF__PlaySfx(work, 0x80);

    worker->position[0] = work->position;
    worker->velocity[0].x = 0;
    worker->velocity[0].y = 0;
    worker->velocity[0].z = 0;
    worker->scale[0]      = 0x2000;

    worker->position[1] = work->position;
    worker->position[1].z -= 0x1000;
    worker->velocity[1] = *velocity;
    worker->scale[1]    = 0x2000;

    worker->position[2] = work->position;
    worker->position[2].z -= 0x2000;
    worker->velocity[2].x = velocity->x * 2;
    worker->velocity[2].y = velocity->y * 2;
    worker->velocity[2].z = velocity->z * 2;
    worker->scale[2]      = 0x2000;

    worker->position[3] = work->position;
    worker->position[3].z -= 0x3000;
    worker->velocity[3].x = velocity->x * 4;
    worker->velocity[3].y = velocity->y * 4;
    worker->velocity[3].z = velocity->z * 4;
    worker->scale[3]      = 0x2000;

    SetTaskState(work, BossFFX__State_BombLine);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #0xc
	mov r9, r0
	mov r7, r1
	mov r0, #0x1500
	mov r1, #2
	mov r6, r2
	bl CreateStageTaskEx_
	mov r5, r0
	mov r1, #6
	bl StageTask__SetType
	ldr r0, [r5, #0x120]
	mov r1, #0
	bl SetTaskPauseLevel
	mov r0, r5
	mov r1, #0x70
	bl StageTask__AllocateWorker
	mov r4, r0
	ldr r3, =0x0000FFFF
	mov r1, #0
	str r3, [sp]
	str r1, [sp, #4]
	ldr r2, =gGameArchiveStage
	mov r0, r5
	ldr r8, [r2, #0]
	ldr r2, =aBsefBombBac_1
	str r8, [sp, #8]
	bl ObjObjectAction3dBACLoad
	mov r1, r9
	mov r2, #0x1d
	ldr r0, [r5, #0x134]
	mov r3, #7
	strb r2, [r0, #0xa]
	ldr r2, [r5, #0x134]
	ldr r0, =BossFBlast__Draw
	strb r3, [r2, #0xb]
	str r0, [r5, #0xfc]
	ldr r2, [r5, #0x18]
	mov r0, r5
	orr r2, r2, #0x12
	str r2, [r5, #0x18]
	ldr r3, [r5, #0x20]
	mov r2, #0
	orr r3, r3, #0x180
	str r3, [r5, #0x20]
	ldr r3, [r5, #0x1c]
	orr r3, r3, #0x100
	str r3, [r5, #0x1c]
	bl StageTask__SetParent
	add r3, r5, #0x44
	ldmia r7, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r5
	bl StageTask__InitSeqPlayer
	mov r0, r5
	mov r1, #0x80
	bl BossF__PlaySfx
	ldr r3, [r5, #0x44]
	ldr r2, [r5, #0x48]
	ldr r1, [r5, #0x4c]
	mov r0, #0
	str r3, [r4]
	str r2, [r4, #4]
	str r1, [r4, #8]
	str r0, [r4, #0x30]
	str r0, [r4, #0x34]
	str r0, [r4, #0x38]
	mov r0, #0x2000
	str r0, [r4, #0x60]
	ldr lr, [r6]
	ldr ip, [r6, #4]
	ldr r8, [r6, #8]
	sub r7, r1, #0x1000
	str r3, [r4, #0xc]
	str r2, [r4, #0x10]
	str r7, [r4, #0x14]
	str lr, [r4, #0x3c]
	str ip, [r4, #0x40]
	str r8, [r4, #0x44]
	str r0, [r4, #0x64]
	ldmia r6, {r8, lr}
	ldr ip, [r6, #8]
	sub r7, r1, #0x2000
	str r3, [r4, #0x18]
	str r2, [r4, #0x1c]
	str r7, [r4, #0x20]
	mov r7, r8, lsl #1
	str r7, [r4, #0x48]
	mov r7, lr, lsl #1
	str r7, [r4, #0x4c]
	mov r7, ip, lsl #1
	str r7, [r4, #0x50]
	str r0, [r4, #0x68]
	ldr ip, [r6]
	ldr r7, [r6, #4]
	ldr r6, [r6, #8]
	sub r1, r1, #0x3000
	str r3, [r4, #0x24]
	str r2, [r4, #0x28]
	str r1, [r4, #0x2c]
	mov r1, ip, lsl #2
	str r1, [r4, #0x54]
	mov r1, r7, lsl #2
	str r1, [r4, #0x58]
	mov r1, r6, lsl #2
	str r1, [r4, #0x5c]
	str r0, [r4, #0x6c]
	ldr r1, =BossFFX__State_BombLine
	mov r0, r5
	str r1, [r5, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFFX__State_BombLine(StageTask *work)
{
#ifdef NON_MATCHING
    if ((work->displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
        work->flag |= 4;
#else
    // clang-format off
	ldr r1, [r0, #0x20]
	tst r1, #8
	ldrne r1, [r0, #0x18]
	orrne r1, r1, #4
	strne r1, [r0, #0x18]
	bx lr
// clang-format on
#endif
}

// an explosion somewhere on the robot's body
NONMATCH_FUNC void BossFFX__CreateBodyExplosion(StageTask *body)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(body, BossFWorker);

    u16 randX       = mtMathRand();
    VecFx32 position = body->position;
    u16 randY       = mtMathRand();
    u16 randY2      = mtMathRand();
    u16 randZ       = mtMathRand();

    position.x += (0x80 - (randX & 0xFF)) << 12;
    position.y += -(randY & 0xFF) << 12;
    position.y += -(randY2 & 0x1F) << 12;
    position.z += 0x80000 + (((u32)randZ << 26) >> 14);

    BossFX2D *bomb = BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, position.x, -position.y, position.z);
    if (bomb != NULL)
    {
        fx32 scale        = (mtMathRand() & 0xFFF) + 0x1800;
        bomb->objWork.scale.x    = scale;
        bomb->objWork.scale.y    = scale;
        bomb->objWork.scale.z    = scale;
        bomb->objWork.velocity.y = -0x2000;
        bomb->objWork.velocity.z = 0x2000;
        bomb->objWork.acceleration.y  = 0xC0;
    }

    if (worker->explosionTimer == 0)
        BossF__PlaySfx(NULL, 0x99);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	ldr ip, =_mt_math_rand
	ldr r4, [r0, #0x124]
	ldr r1, =0x00196225
	ldr r5, [ip]
	ldr r2, =0x3C6EF35F
	add r0, r0, #0x44
	mla r3, r5, r1, r2
	mla r5, r3, r1, r2
	mla r6, r5, r1, r2
	mla lr, r6, r1, r2
	mov r5, r5, lsr #0x10
	ldmia r0, {r0, r1, r2}
	add r7, sp, #0
	stmia r7, {r0, r1, r2}
	mov r5, r5, lsl #0x10
	mov r0, r6, lsr #0x10
	mov r2, r5, lsr #0x10
	mov r1, r0, lsl #0x10
	and r6, r2, #0xff
	mov r2, r1, lsr #0x10
	mov r1, lr, lsr #0x10
	mov r3, r3, lsr #0x10
	mov r0, r3, lsl #0x10
	mov r0, r0, lsr #0x10
	ldr r3, [sp, #8]
	and r0, r0, #0xff
	mov r1, r1, lsl #0x10
	and r5, r2, #0x1f
	mov r2, r1, lsr #0x10
	ldr r7, [sp, #4]
	rsb r1, r6, #0
	add r6, r7, r1, lsl #12
	rsb r1, r5, #0
	add r5, r6, r1, lsl #12
	ldr r1, [sp]
	rsb r0, r0, #0x80
	add r1, r1, r0, lsl #12
	mov r0, r2, lsl #0x1a
	add r3, r3, #0x80000
	add r3, r3, r0, lsr #14
	rsb r2, r5, #0
	mov r0, #0
	str r1, [sp]
	str r5, [sp, #4]
	str lr, [ip]
	str r3, [sp, #8]
	bl BossFX__CreateBomb
	cmp r0, #0
	beq _02177708
	ldr r5, =_mt_math_rand
	mov lr, #0x1800
	ldr ip, [r5]
	ldr r1, =0x00196225
	ldr r2, =0x3C6EF35F
	ldr r3, =0x00000FFF
	mla r2, ip, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	and r1, r3, r1, lsr #16
	str r2, [r5]
	add r1, r1, #0x1800
	str r1, [r0, #0x38]
	str r1, [r0, #0x3c]
	str r1, [r0, #0x40]
	sub r1, lr, #0x3800
	str r1, [r0, #0x9c]
	mov r1, #0x2000
	str r1, [r0, #0xa0]
	mov r1, #0xc0
	str r1, [r0, #0xa8]
_02177708:
	add r0, r4, #0x100
	ldrh r0, [r0, #0x8e]
	cmp r0, #0
	addne sp, sp, #0xc
	ldmneia sp!, {r4, r5, r6, r7, pc}
	mov r0, #0
	mov r1, #0x99
	bl BossF__PlaySfx
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// the first flash of the beam, on the weak point
NONMATCH_FUNC StageTask *BossFFX__CreateBeamFlash(StageTask *body)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_EFFECT, TASK_GROUP(4));
    StageTask__SetType(work, 5);
    ObjAction3dNNModelLoad(work, NULL, "bsef8_b_flash1.nsbmd", 0, NULL, gGameArchiveStage);
    ObjAction3dNNMotionLoad(work, NULL, "bsef8_b_flash1.nsbca", NULL, gGameArchiveStage);
    StageTask__SetAnimation(work, 0);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    work->flag |= 2;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;
    work->obj_3d->ani.work.scale.x = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.y = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.z = BOSSF_MODEL_SCALE;
    work->scale.x                  = 0x1800;
    work->scale.y                  = 0x1800;
    work->scale.z                  = 0x1800;
    StageTask__SetParent(work, body, 0);
    SetTaskState(work, BossFFX__State_BeamFlash);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r5, r0
	mov r0, #0x1a00
	mov r1, #4
	bl CreateStageTaskEx_
	mov r1, #5
	mov r4, r0
	bl StageTask__SetType
	mov r1, #0
	ldr r0, =gGameArchiveStage
	str r1, [sp]
	ldr r3, [r0, #0]
	ldr r2, =aBsef8BFlash1Ns_1
	mov r0, r4
	str r3, [sp, #4]
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	mov r1, #0
	str r2, [sp]
	ldr r2, =aBsef8BFlash1Ns_2
	mov r3, r1
	bl ObjAction3dNNMotionLoad
	mov r0, r4
	mov r1, #0
	bl StageTask__SetAnimation
	mov r1, r5
	ldr r0, [r4, #0x20]
	ldr ip, =0x000034CC
	orr r0, r0, #4
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x18]
	mov r3, #0x1800
	orr r0, r0, #2
	str r0, [r4, #0x18]
	ldr r2, [r4, #0x20]
	mov r0, r4
	orr r2, r2, #0x180
	str r2, [r4, #0x20]
	ldr lr, [r4, #0x1c]
	mov r2, #0
	orr lr, lr, #0x2100
	str lr, [r4, #0x1c]
	ldr lr, [r4, #0x12c]
	str ip, [lr, #0x18]
	str ip, [lr, #0x1c]
	str ip, [lr, #0x20]
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	str r3, [r4, #0x40]
	bl StageTask__SetParent
	ldr r1, =BossFFX__State_BeamFlash
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFFX__State_BeamFlash(StageTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(work->parentObj, BossFWorker);

    work->position.x = worker->weakPosition.x;
    work->position.y = -worker->weakPosition.y;
    work->position.z = worker->weakPosition.z;
#else
    // clang-format off
	ldr r1, [r0, #0x11c]
	ldr r1, [r1, #0x124]
	ldr r2, [r1, #0x210]
	ldr r3, [r1, #0x214]
	ldr r1, [r1, #0x20c]
	rsb r2, r2, #0
	str r1, [r0, #0x44]
	str r2, [r0, #0x48]
	str r3, [r0, #0x4c]
	bx lr
// clang-format on
#endif
}

// one of the two beams, 'side' 0 the left one
NONMATCH_FUNC StageTask *BossFFX__CreateBeam(StageTask *body, s32 side)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_EFFECT, TASK_GROUP(4));
    StageTask__SetType(work, 5);
    BossFBeamWorker *worker = StageTask__AllocateWorker(work, sizeof(BossFBeamWorker));
    ObjAction3dNNModelLoad(work, NULL, "bsef8_beam.nsbmd", 0, NULL, gGameArchiveStage);
    ObjAction3dNNMotionLoad(work, NULL, "bsef8_beam.nsbca", NULL, gGameArchiveStage);
    ObjAction3dNNMotionLoad(work, NULL, "bsef8_beam.nsbta", NULL, gGameArchiveStage);
    ObjAction3dNNMotionLoad(work, NULL, "bsef8_beam.nsbma", NULL, gGameArchiveStage);
    StageTask__SetAnimation(work, 0);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_TEX_ANIM, work->obj_3d->resources[B3D_RESOURCE_TEX_ANIM], 0, NULL);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_MAT_ANIM, work->obj_3d->resources[B3D_RESOURCE_MAT_ANIM], 0, NULL);
    work->displayFlag |= 0x184;
    work->moveFlag |= 0x2100;
    work->userWork                 = side;
    work->obj_3d->ani.work.scale.x = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.y = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.z = BOSSF_MODEL_SCALE;
    work->scale.x                  = 0x1800;
    work->scale.y                  = 0x1000;
    work->scale.z                  = 0x1000;
    StageTask__SetParent(work, body, 0);

    StageTask__InitCollider(work, NULL, 0, 0);
    OBS_RECT_WORK *collider = StageTask__GetCollider(work, 0);
    ObjRect__SetAttackStat(collider, 4, 0xFE);
    ObjRect__SetDefenceStat(collider, 0xFFFF, 0);
    collider->parent     = work;
    collider->groupFlags = 0x102;
    collider->flag |= 4;
    collider->userData    = worker;
    collider->checkActive = (OBS_RECT_ON_CHECK)BossFFX__CheckBeamHit;
    collider->flag |= 0x80000;

    worker->points[0][0] = -8;
    worker->points[0][1] = 0x18;
    worker->points[1][0] = 8;
    worker->points[1][1] = 0x18;
    worker->points[2][0] = 0x10;
    worker->points[2][1] = 500;
    worker->points[3][0] = -0x10;
    worker->points[3][1] = 500;

    SetTaskState(work, BossFFX__State_Beam);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r7, r0
	mov r4, r1
	mov r0, #0x1a00
	mov r1, #4
	bl CreateStageTaskEx_
	mov r6, r0
	mov r1, #5
	bl StageTask__SetType
	mov r0, r6
	mov r1, #0x12
	bl StageTask__AllocateWorker
	mov r1, #0
	mov r5, r0
	ldr r2, =gGameArchiveStage
	str r1, [sp]
	ldr r3, [r2, #0]
	ldr r2, =aBsef8BeamNsbmd_0
	str r3, [sp, #4]
	mov r0, r6
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, =gGameArchiveStage
	mov r0, r6
	ldr r2, [r1, #0]
	mov r1, #0
	str r2, [sp]
	ldr r2, =aBsef8BeamNsbca_0
	mov r3, r1
	bl ObjAction3dNNMotionLoad
	ldr r1, =gGameArchiveStage
	mov r0, r6
	ldr r2, [r1, #0]
	mov r1, #0
	str r2, [sp]
	ldr r2, =aBsef8BeamNsbta_0
	mov r3, r1
	bl ObjAction3dNNMotionLoad
	ldr r1, =gGameArchiveStage
	mov r0, r6
	ldr r2, [r1, #0]
	mov r1, #0
	str r2, [sp]
	ldr r2, =aBsef8BeamNsbma_0
	mov r3, r1
	bl ObjAction3dNNMotionLoad
	mov r0, r6
	mov r1, #0
	bl StageTask__SetAnimation
	ldr r0, [r6, #0x12c]
	mov r3, #0
	str r3, [sp]
	ldr r2, [r0, #0x154]
	mov r1, #3
	bl AnimatorMDL__SetAnimation
	ldr r0, [r6, #0x12c]
	mov r3, #0
	str r3, [sp]
	ldr r2, [r0, #0x14c]
	mov r1, #1
	bl AnimatorMDL__SetAnimation
	ldr r0, [r6, #0x20]
	orr r0, r0, #0x184
	str r0, [r6, #0x20]
	ldr r0, [r6, #0x1c]
	ldr r1, =0x000034CC
	orr r0, r0, #0x2100
	str r0, [r6, #0x1c]
	str r4, [r6, #0x28]
	ldr r2, [r6, #0x12c]
	mov r0, #0x1800
	str r1, [r2, #0x18]
	str r1, [r2, #0x1c]
	str r1, [r2, #0x20]
	str r0, [r6, #0x38]
	mov r3, #0x1000
	str r3, [r6, #0x3c]
	mov r0, r6
	mov r1, r7
	mov r2, #0
	str r3, [r6, #0x40]
	bl StageTask__SetParent
	mov r1, #0
	mov r0, r6
	mov r2, r1
	mov r3, r1
	bl StageTask__InitCollider
	mov r0, r6
	mov r1, #0
	bl StageTask__GetCollider
	mov r1, #4
	mov r2, #0xfe
	mov r4, r0
	bl ObjRect__SetAttackStat
	mov r0, r4
	ldr r1, =0x0000FFFF
	mov r2, #0
	bl ObjRect__SetDefenceStat
	str r6, [r4, #0x1c]
	ldr r1, =0x00000102
	ldr r0, =BossFFX__CheckBeamHit
	strh r1, [r4, #0x34]
	rsb r2, r1, #0xfa
	ldr r3, [r4, #0x18]
	mov r1, #0x18
	orr r3, r3, #4
	str r3, [r4, #0x18]
	str r5, [r4, #0x3c]
	str r0, [r4, #0x28]
	ldr r3, [r4, #0x18]
	mov r0, #8
	orr r3, r3, #0x80000
	str r3, [r4, #0x18]
	strh r2, [r5]
	strh r1, [r5, #2]
	strh r0, [r5, #4]
	strh r1, [r5, #6]
	mov r0, #0x10
	strh r0, [r5, #8]
	mov r1, #0x1f4
	strh r1, [r5, #0xa]
	sub r0, r1, #0x204
	strh r0, [r5, #0xc]
	strh r1, [r5, #0xe]
	ldr r1, =BossFFX__State_Beam
	mov r0, r6
	str r1, [r6, #0xf4]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// each beam starts at its side of the weak point and points at its target on the deck
NONMATCH_FUNC void BossFFX__State_Beam(StageTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *body       = GetStageTaskWorker(work->parentObj, BossFWorker);
    BossFBeamWorker *worker = GetStageTaskWorker(work, BossFBeamWorker);

    fx32 z = body->weakPosition.z;
    VecFx32 target;
    if (work->userWork == 0)
    {
        work->position.x = 0x16E000;
        work->position.y = -0x8000 - body->weakPosition.y;
        work->position.z = z;
        target           = body->beamTarget[0];
    }
    else
    {
        work->position.x = 0x182000;
        work->position.y = -0x8000 - body->weakPosition.y;
        work->position.z = z;
        target           = body->beamTarget[1];
    }

    work->dir.z   = FX_Atan2Idx(target.x - work->position.x, target.y - work->position.y);
    worker->angle = -work->dir.z;
    MTX_RotZ33(&work->obj_3d->ani.work.rotation.nnMtx, FX_SinIdx(work->dir.z), FX_CosIdx(work->dir.z));

    BossFShipLight__HandleVisibility(work, TRUE);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r0, [r5, #0x28]
	ldr r1, [r5, #0x11c]
	cmp r0, #0
	ldr r0, [r1, #0x124]
	ldr r4, [r5, #0x124]
	mov r1, #0x8000
	ldr ip, [r0, #0x214]
	bne _02177AEC
	ldr r3, [r0, #0x210]
	ldr r2, =0x0016E000
	rsb r1, r1, #0
	sub r1, r1, r3
	str r2, [r5, #0x44]
	str r1, [r5, #0x48]
	add r3, sp, #0
	str ip, [r5, #0x4c]
	add r0, r0, #0x19c
	b _02177B10
_02177AEC:
	ldr r3, [r0, #0x210]
	ldr r2, =0x00182000
	rsb r1, r1, #0
	sub r1, r1, r3
	str r2, [r5, #0x44]
	str r1, [r5, #0x48]
	add r3, sp, #0
	str ip, [r5, #0x4c]
	add r0, r0, #0x1a8
_02177B10:
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r3, [sp]
	ldr r0, [r5, #0x44]
	ldr r2, [sp, #4]
	ldr r1, [r5, #0x48]
	sub r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	strh r0, [r5, #0x34]
	ldrh r0, [r5, #0x34]
	ldr r2, =FX_SinCosTable_
	rsb r0, r0, #0
	strh r0, [r4, #0x10]
	ldrh r0, [r5, #0x34]
	ldr r3, [r5, #0x12c]
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotZ33_
	mov r0, r5
	mov r1, #1
	bl BossFShipLight__HandleVisibility
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// the flash where a beam meets the deck
NONMATCH_FUNC StageTask *BossFFX__CreateBeamImpact(StageTask *body, s32 side)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_EFFECT, TASK_GROUP(4));
    StageTask__SetType(work, 5);
    ObjAction3dNNModelLoad(work, NULL, "bsef8_b_flash2.nsbmd", 0, NULL, gGameArchiveStage);
    ObjAction3dNNMotionLoad(work, NULL, "bsef8_b_flash2.nsbca", NULL, gGameArchiveStage);
    StageTask__SetAnimation(work, 0);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    work->flag |= 2;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;
    work->userWork                 = side;
    work->obj_3d->ani.work.scale.x = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.y = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.z = BOSSF_MODEL_SCALE;
    work->scale.x                  = 0x1800;
    work->scale.y                  = 0x1800;
    work->scale.z                  = 0x1800;
    MTX_RotY33(&work->obj_3d->ani.work.rotation.nnMtx, SinFX(FLOAT_DEG_TO_IDX(180.0)), CosFX(FLOAT_DEG_TO_IDX(180.0)));
    if (side != 0)
        work->scale.x = -work->scale.x;
    StageTask__SetParent(work, body, 0);
    SetTaskState(work, BossFFX__State_BeamImpact);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r6, r0
	mov r5, r1
	mov r0, #0x1a00
	mov r1, #4
	bl CreateStageTaskEx_
	mov r1, #5
	mov r4, r0
	bl StageTask__SetType
	mov r1, #0
	ldr r0, =gGameArchiveStage
	str r1, [sp]
	ldr r2, [r0, #0]
	mov r0, r4
	str r2, [sp, #4]
	ldr r2, =aBsef8BFlash2Ns_1
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	mov r1, #0
	str r2, [sp]
	ldr r2, =aBsef8BFlash2Ns_2
	mov r3, r1
	bl ObjAction3dNNMotionLoad
	mov r0, r4
	mov r1, #0
	bl StageTask__SetAnimation
	ldr r0, [r4, #0x20]
	ldr ip, =0x000034CC
	orr r0, r0, #4
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x18]
	mov r3, #0x1800
	orr r0, r0, #2
	str r0, [r4, #0x18]
	ldr r1, [r4, #0x20]
	ldr r0, =FX_SinCosTable_+0x00002000
	orr r1, r1, #0x180
	str r1, [r4, #0x20]
	ldr r2, [r4, #0x1c]
	ldrsh r1, [r0, #0]
	orr r2, r2, #0x2100
	str r2, [r4, #0x1c]
	str r5, [r4, #0x28]
	ldrsh r2, [r0, #2]
	ldr r0, [r4, #0x12c]
	str ip, [r0, #0x18]
	str ip, [r0, #0x1c]
	str ip, [r0, #0x20]
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	str r3, [r4, #0x40]
	ldr r0, [r4, #0x12c]
	add r0, r0, #0x24
	bl MTX_RotY33_
	cmp r5, #0
	ldrne r0, [r4, #0x38]
	mov r1, r6
	rsbne r0, r0, #0
	strne r0, [r4, #0x38]
	mov r0, r4
	mov r2, #0
	bl StageTask__SetParent
	ldr r1, =BossFFX__State_BeamImpact
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// moves with its beam's target, throwing explosions
NONMATCH_FUNC void BossFFX__State_BeamImpact(StageTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *body = GetStageTaskWorker(work->parentObj, BossFWorker);
    BossFShipLight__HandleVisibility(work, TRUE);

    if (work->userWork == 0)
    {
        work->position = body->beamTarget[0];
        if (work->position.x > 0x10A000)
            return;
    }
    else
    {
        work->position = body->beamTarget[1];
        if (work->position.x < 0x1E6000)
            return;
    }

    if (GetObjSpeed() == 0)
        return;

    work->userTimer++;
    if ((work->userTimer & 0x1F) != 0)
        return;

    VecFx32 velocity = { 0, -0x2000, 0 };
    velocity.x       = 0x1000 - (mtMathRand() & 0x1FFF);
    BossFFX__CreateBombLine(work, &work->position, &velocity);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r4, r0
	ldr r2, [r4, #0x11c]
	mov r1, #1
	ldr r5, [r2, #0x124]
	bl BossFShipLight__HandleVisibility
	ldr r0, [r4, #0x28]
	cmp r0, #0
	bne _02177D18
	add r0, r5, #0x19c
	add r3, r4, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r4, #0x44]
	ldr r0, =0x0010A000
	cmp r1, r0
	ble _02177D3C
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
_02177D18:
	add r0, r5, #0x1a8
	add r3, r4, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r4, #0x44]
	ldr r0, =0x001E6000
	cmp r1, r0
	addlt sp, sp, #0xc
	ldmltia sp!, {r3, r4, r5, r6, pc}
_02177D3C:
	bl GetObjSpeed
	cmp r0, #0
	addeq sp, sp, #0xc
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	tst r0, #0x1f
	addne sp, sp, #0xc
	str r0, [r4, #0x2c]
	ldmneia sp!, {r3, r4, r5, r6, pc}
	ldr ip, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r2, [ip]
	ldr r1, =0x3C6EF35F
	ldr r6, =_02179054
	mla r5, r2, r0, r1
	add r3, sp, #0
	ldmia r6, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov lr, r5, lsr #0x10
	ldr r1, =0x00001FFF
	mov r0, lr, lsl #0x10
	and r0, r1, r0, lsr #16
	rsb lr, r0, #0x1000
	mov r0, r4
	mov r2, r3
	add r1, r4, #0x44
	str r5, [ip]
	str lr, [sp]
	bl BossFFX__CreateBombLine
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// the white light where a beam meets the deck
NONMATCH_FUNC StageTask *BossFFX__CreateBeamGlow(StageTask *body, s32 side)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_TARGET, TASK_GROUP(4));
    StageTask__SetType(work, 5);
    ObjObjectAction3dBACLoad(work, NULL, "bsef8_white.bac", 0xFFFF, 0xFFFF, NULL, gGameArchiveStage);
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_33;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    work->obj_2dIn3d->ani.polygonAttr.polygonID = side + 8;
    work->flag |= 2;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;
    StageTask__SetParent(work, body, 0);
    work->userWork = side;
    work->scale.x  = 0x4000;
    work->scale.y  = 0x80000;
    work->scale.z  = 0x1000;
    if (work->userWork != 0)
        work->scale.x = -work->scale.x;
    work->userTimer = 0;
    SetTaskState(work, BossFFX__State_BeamGlow);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r6, r0
	mov r5, r1
	mov r0, #0x4800
	mov r1, #4
	bl CreateStageTaskEx_
	mov r1, #5
	mov r4, r0
	bl StageTask__SetType
	ldr r3, =0x0000FFFF
	mov r1, #0
	str r3, [sp]
	ldr r2, =gGameArchiveStage
	str r1, [sp, #4]
	ldr ip, [r2]
	ldr r2, =aBsef8WhiteBac_0
	mov r0, r4
	str ip, [sp, #8]
	bl ObjObjectAction3dBACLoad
	ldr r0, [r4, #0x134]
	mov r2, #0x1d
	strb r2, [r0, #0xa]
	ldr r2, [r4, #0x134]
	mov r3, #7
	strb r3, [r2, #0xb]
	ldr lr, [r4, #0x134]
	add r0, r5, #8
	ldr ip, [lr, #0xf4]
	mov r3, r0, lsl #0x1a
	bic ip, ip, #0x3f000000
	orr r3, ip, r3, lsr #2
	str r3, [lr, #0xf4]
	ldr r3, [r4, #0x18]
	mov r1, r6
	orr r3, r3, #2
	str r3, [r4, #0x18]
	ldr r3, [r4, #0x20]
	mov r0, r4
	orr r3, r3, #0x180
	str r3, [r4, #0x20]
	ldr r3, [r4, #0x1c]
	mov r2, #0
	orr r3, r3, #0x2100
	str r3, [r4, #0x1c]
	bl StageTask__SetParent
	str r5, [r4, #0x28]
	mov r0, #0x4000
	str r0, [r4, #0x38]
	mov r0, #0x80000
	str r0, [r4, #0x3c]
	mov r0, #0x1000
	str r0, [r4, #0x40]
	ldr r0, [r4, #0x28]
	ldr r1, =BossFFX__State_BeamGlow
	cmp r0, #0
	ldrne r0, [r4, #0x38]
	rsbne r0, r0, #0
	strne r0, [r4, #0x38]
	mov r0, #0
	str r0, [r4, #0x2c]
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFFX__State_BeamGlow(StageTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *body = GetStageTaskWorker(work->parentObj, BossFWorker);

    work->position   = body->beamTarget[work->userWork != 0];
    work->position.z = (work->userWork + 0x70) << 12;
#else
    // clang-format off
	mov ip, r0
	ldr r1, [ip, #0x11c]
	ldr r0, [ip, #0x28]
	ldr r1, [r1, #0x124]
	cmp r0, #0
	addeq r0, r1, #0x19c
	addne r0, r1, #0x1a8
	add r3, ip, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [ip, #0x28]
	add r0, r0, #0x70
	mov r0, r0, lsl #0xc
	str r0, [ip, #0x4c]
	bx lr
// clang-format on
#endif
}

// the hurt look over a part, shrinking away
NONMATCH_FUNC StageTask *BossFFX__CreateDamage(StageTask *parent)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_EFFECT, TASK_GROUP(4));
    StageTask__SetType(work, 5);
    ObjAction3dNNModelLoad(work, NULL, "bsef8_b_dmg.nsbmd", 0, NULL, gGameArchiveStage);
    work->flag |= 2;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;
    work->position                 = parent->position;
    work->obj_3d->ani.work.scale.x = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.y = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.z = BOSSF_MODEL_SCALE;
    work->userWork                 = 0x1F000;
    work->hitstopTimer             = 0x4000;
    NNS_G3dMdlSetMdlPolygonIDAll(work->obj_3d->ani.renderObj.resMdl, 0x2D);
    NNS_G3dMdlSetMdlAlphaAll(work->obj_3d->ani.renderObj.resMdl, 0x1F);
    StageTask__SetParent(work, parent, 0);
    SetTaskState(work, BossFFX__State_Damage);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r5, r0
	mov r0, #0x1a00
	mov r1, #4
	bl CreateStageTaskEx_
	mov r1, #5
	mov r4, r0
	bl StageTask__SetType
	mov r1, #0
	ldr r0, =gGameArchiveStage
	str r1, [sp]
	ldr r3, [r0, #0]
	ldr r2, =aBsef8BDmgNsbmd_0
	mov r0, r4
	str r3, [sp, #4]
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, [r4, #0x18]
	add r0, r5, #0x44
	orr r1, r1, #2
	str r1, [r4, #0x18]
	ldr r1, [r4, #0x20]
	add r6, r4, #0x44
	orr r1, r1, #0x180
	str r1, [r4, #0x20]
	ldr r1, [r4, #0x1c]
	ldr lr, =0x000034CC
	orr r1, r1, #0x2100
	str r1, [r4, #0x1c]
	mov ip, #0x1f000
	mov r3, #0x4000
	ldmia r0, {r0, r1, r2}
	stmia r6, {r0, r1, r2}
	ldr r0, [r4, #0x12c]
	mov r1, #0x2d
	str lr, [r0, #0x18]
	str lr, [r0, #0x1c]
	str lr, [r0, #0x20]
	str ip, [r4, #0x28]
	str r3, [r4, #8]
	ldr r0, [r4, #0x12c]
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlPolygonIDAll
	ldr r0, [r4, #0x12c]
	mov r1, #0x1f
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlAlphaAll
	mov r1, r5
	mov r0, r4
	mov r2, #0
	bl StageTask__SetParent
	ldr r1, =BossFFX__State_Damage
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFFX__State_Damage(StageTask *work)
{
#ifdef NON_MATCHING
    s32 alpha = work->userWork >> 12;
    NNS_G3dMdlSetMdlAlphaAll(work->obj_3d->ani.renderObj.resMdl, alpha);

    if (work->hitstopTimer == 0)
        work->userWork = ObjShiftSet(work->userWork, 0, 3, 0, 8);

    if (alpha == 0)
        work->flag |= 4;

    BossFShipLight__HandleVisibility(work, TRUE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r1, [r4, #0x28]
	ldr r0, [r4, #0x12c]
	mov r5, r1, lsr #0xc
	ldr r0, [r0, #0x94]
	mov r1, r5
	bl NNS_G3dMdlSetMdlAlphaAll
	ldr r0, [r4, #8]
	cmp r0, #0
	bne _02178068
	mov r0, #8
	str r0, [sp]
	mov r1, #0
	ldr r0, [r4, #0x28]
	mov r3, r1
	mov r2, #3
	bl ObjShiftSet
	str r0, [r4, #0x28]
_02178068:
	cmp r5, #0
	ldreq r0, [r4, #0x18]
	mov r1, #1
	orreq r0, r0, #4
	streq r0, [r4, #0x18]
	mov r0, r4
	bl BossFShipLight__HandleVisibility
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// a bolt of lightning behind the ship
NONMATCH_FUNC BossFX2D *BossFFX__CreateLightning(void)
{
#ifdef NON_MATCHING
    // ObjDispRand, written out: the compiler doesn't put it in place here
    _obj_disp_rand = (u32)(1663525 * (s32)_obj_disp_rand + 1013904223);
    u16 randX      = _obj_disp_rand >> 16;
    _obj_disp_rand = (u32)(1663525 * (s32)_obj_disp_rand + 1013904223);
    u16 randY      = _obj_disp_rand >> 16;

    u32 height = (u32)(randY << 23) >> 11;
    fx32 scale = ((s32)height >> 7) + 0x2000;

    VecFx32 position;
    position.x = 0;
    position.y = 0;
    position.z = 0;
    position.x = ((0x200 - (randX & 0x3FF)) << 12) + 0x178000;
    position.y = 0x2EE000 - height;
    position.z = -0x3E8000;

    BossFX2D *bolt = BossFX__CreateTitanLightning(BOSSFX2D_FLAG_NONE, position.x, -position.y, position.z);
    if (bolt != NULL)
    {
        bolt->aniSprite.ani.polygonAttr.alpha = 0x1C;
        bolt->objWork.scale.x                 = scale;
        bolt->objWork.scale.y                 = scale;
        bolt->objWork.scale.z                 = scale;
        bolt->state                           = (BossFX2DState)BossFFX__State_Lightning;
        bolt->aniSprite.ani.polygonAttr.polygonID = 0x37;

        _obj_disp_rand        = (u32)(1663525 * (s32)_obj_disp_rand + 1013904223);
        bolt->objWork.userWork = 0x34 - ((u16)(_obj_disp_rand >> 16) & 0x1F);
    }

    return bolt;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	ldr r4, =_obj_disp_rand
	ldr r0, =0x00196225
	ldr r3, [r4, #0]
	ldr r1, =0x3C6EF35F
	mov lr, #0x2000
	mla r5, r3, r0, r1
	mla ip, r5, r0, r1
	mov r0, ip, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x17
	add r1, lr, #0x2ec000
	mov r3, r5, lsr #0x10
	sub r5, r1, r0, lsr #11
	mov r6, r0, lsr #0xb
	mov r0, r3, lsl #0x10
	ldr r1, =0x000003FF
	str ip, [r4]
	and r0, r1, r0, lsr #16
	rsb r1, r0, #0x200
	mov r2, #0x178000
	add r3, sp, #0
	mov r0, #0
	str r0, [r3, #4]
	str r0, [r3]
	add r1, r2, r1, lsl #12
	str r0, [r3, #8]
	sub r3, r2, #0x560000
	rsb r2, r5, #0
	str r3, [sp, #8]
	str r1, [sp]
	str r5, [sp, #4]
	add r4, lr, r6, asr #7
	bl BossFX__CreateTitanLightning
	cmp r0, #0
	addeq sp, sp, #0xc
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	ldr r2, [r0, #0x25c]
	ldr r1, =BossFFX__State_Lightning
	bic r2, r2, #0x1f0000
	orr r2, r2, #0x1c0000
	str r2, [r0, #0x25c]
	str r4, [r0, #0x38]
	str r4, [r0, #0x3c]
	str r4, [r0, #0x40]
	str r1, [r0, #0x27c]
	ldr r1, [r0, #0x25c]
	ldr r3, =_obj_disp_rand
	bic r1, r1, #0x3f000000
	orr r1, r1, #0x37000000
	str r1, [r0, #0x25c]
	ldr r4, [r3, #0]
	ldr r1, =0x00196225
	ldr r2, =0x3C6EF35F
	mla r2, r4, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	and r1, r1, #0x1f
	str r2, [r3]
	rsb r1, r1, #0x34
	str r1, [r0, #0x28]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// the thunder, and the bolt shows near the end
NONMATCH_FUNC void BossFFX__State_Lightning(StageTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage = TaskGetWork(BossFStage__Singleton, BossFStage);

    if ((stage->flags & BOSSFSTAGE_FLAG_NO_THUNDER) == 0 && work->userTimer == (s32)work->userWork)
    {
        _obj_disp_rand = (u32)(1663525 * (s32)_obj_disp_rand + 1013904223);
        if (((u16)(_obj_disp_rand >> 16) & 1) != 0)
            PlaySfxEx(NULL, -1, -1, -1, 0, 0x132);
        else
            PlaySfxEx(NULL, -1, -1, -1, 0, 0x133);

        NNS_SndPlayerMoveVolume(&gDefaultSfxPlayer, 0x78 - (0x3C - work->userWork), 0);
    }

    BossFShipLight__HandleVisibility(work, FALSE);

    if (work->userTimer < 0x34)
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	ldr r1, =BossFStage__Singleton
	mov r4, r0
	ldr r0, [r1, #0]
	bl GetTaskWork_
	ldr r0, [r0, #0x384]
	tst r0, #0x800
	ldreq r1, [r4, #0x2c]
	ldreq r0, [r4, #0x28]
	cmpeq r1, r0
	bne _02178250
	ldr r2, =_obj_disp_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	tst r0, #1
	str r1, [r2]
	mov r0, #0
	beq _02178220
	sub r1, r0, #1
	ldr ip, =0x00000132
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, ip}
	bl PlaySfxEx
	b _02178238
_02178220:
	ldr ip, =0x00000133
	sub r1, ip, #0x134
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, ip}
	bl PlaySfxEx
_02178238:
	ldr r1, [r4, #0x28]
	ldr r0, =gDefaultSfxPlayer
	rsb r1, r1, #0x3c
	rsb r1, r1, #0x78
	mov r2, #0
	bl NNS_SndPlayerMoveVolume
_02178250:
	mov r0, r4
	mov r1, #0
	bl BossFShipLight__HandleVisibility
	ldr r0, [r4, #0x2c]
	cmp r0, #0x34
	ldrlt r0, [r4, #0x20]
	orrlt r0, r0, #0x20
	strlt r0, [r4, #0x20]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// draws one spark as a line from 'position' to 'target'
NONMATCH_FUNC void BossFFX__DrawSpark(VecFx32 *position, VecFx32 *target, GXRgb color, u32 polygonID)
{
#ifdef NON_MATCHING
    u32 mode = 1;
    NNS_G3dGeBufferOP_N(0x10, &mode, 1);
    NNS_G3dGeBufferOP_N(0x11, NULL, 0);

    MtxFx43 mtx;
    MTX_Identity43_(&mtx);
    mtx.m[0][0] = target->x - position->x;
    mtx.m[1][1] = target->y - position->y;
    mtx.m[2][2] = target->z - position->z;
    mtx.m[3][0] = position->x;
    mtx.m[3][1] = position->y;
    mtx.m[3][2] = position->z;
    NNS_G3dGeBufferOP_N(0x19, (u32 *)&mtx, 12);

    u32 attr = ((polygonID & 0x31) << 16) | 0x20C0;
    NNS_G3dGeBufferOP_N(0x29, &attr, 1);

    u32 rgb = color;
    NNS_G3dGeBufferOP_N(0x20, &rgb, 1);
    NNS_G3dGeSendDL(BossF__sSparkDL, 0x18);

    u32 count = 1;
    NNS_G3dGeBufferOP_N(0x12, &count, 1);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x40
	mov r6, r1
	mov r7, r0
	mov r5, r2
	mov r2, #1
	add r1, sp, #0xc
	mov r0, #0x10
	mov r4, r3
	str r2, [sp, #0xc]
	bl NNS_G3dGeBufferOP_N
	mov r1, #0
	mov r2, r1
	mov r0, #0x11
	bl NNS_G3dGeBufferOP_N
	add r0, sp, #0x10
	bl MTX_Identity43_
	ldr r2, [r6, #0]
	ldr r1, [r7, #0]
	mov r0, #0x19
	sub r1, r2, r1
	str r1, [sp, #0x10]
	ldr r3, [r6, #4]
	ldr r2, [r7, #4]
	add r1, sp, #0x10
	sub r2, r3, r2
	str r2, [sp, #0x20]
	ldr r6, [r6, #8]
	ldr r3, [r7, #8]
	mov r2, #0xc
	sub r3, r6, r3
	str r3, [sp, #0x30]
	ldr r3, [r7, #0]
	str r3, [sp, #0x34]
	ldr r3, [r7, #4]
	str r3, [sp, #0x38]
	ldr r3, [r7, #8]
	str r3, [sp, #0x3c]
	bl NNS_G3dGeBufferOP_N
	and r0, r4, #0x31
	mov r0, r0, lsl #0x10
	orr r0, r0, #0x20c0
	str r0, [sp, #8]
	mov r0, #0x29
	add r1, sp, #8
	mov r2, #1
	bl NNS_G3dGeBufferOP_N
	mov r0, #0x20
	add r1, sp, #4
	mov r2, #1
	str r5, [sp, #4]
	bl NNS_G3dGeBufferOP_N
	ldr r0, =BossF__sSparkDL
	mov r1, #0x18
	bl NNS_G3dGeSendDL
	mov r2, #1
	mov r0, #0x12
	add r1, sp, #0
	str r2, [sp]
	bl NNS_G3dGeBufferOP_N
	add sp, sp, #0x40
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// whether the point at rect2's owner is inside the beam, turned by its angle
NONMATCH_FUNC BOOL BossFFX__CheckBeamHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    BossFBeamWorker *worker = (BossFBeamWorker *)rect1->userData;
    StageTask *beam         = rect1->parent;
    StageTask *target       = rect2->parent;

    VecFx32 unused; //? keeps nothing: room on the stack
    UNUSED(unused);

    struct
    {
        fx32 x;
        fx32 y;
    } corner[4];

    if (worker->angle != 0)
    {
        fx32 sin = FX_SinIdx(worker->angle);
        fx32 cos = FX_CosIdx(worker->angle);

        for (u16 i = 0; i < 4; i++)
        {
            fx32 x      = worker->points[i][0] << 12;
            fx32 y      = worker->points[i][1] << 12;
            corner[i].x = (MultiplyFX(x, cos) - MultiplyFX(y, sin)) >> 12;
            corner[i].y = (MultiplyFX(x, sin) + MultiplyFX(y, cos)) >> 12;
        }
    }
    else
    {
        for (u16 i = 0; i < 4; i++)
        {
            corner[i].x = worker->points[i][0];
            corner[i].y = worker->points[i][1];
        }
    }

    fx32 beamX = beam->position.x;
    fx32 beamY = beam->position.y;
    for (u16 i = 0; i < 4; i++)
    {
        corner[i].x += beamX >> 12;
        corner[i].y += beamY >> 12;
    }

    s32 x = target->position.x >> 12;
    s32 y = target->position.y >> 12;

    if (BossF__CheckPointInTriangle(x, y, corner[0].x, corner[0].y, corner[1].x, corner[1].y, corner[2].x, corner[2].y))
        return TRUE;

    return BossF__CheckPointInTriangle(x, y, corner[0].x, corner[0].y, corner[3].x, corner[3].y, corner[2].x, corner[2].y) != 0;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x40
	ldr ip, [r0, #0x3c]
	ldr r1, [r1, #0x1c]
	ldr r0, [r0, #0x1c]
	str r1, [sp, #0x10]
	ldrh r1, [ip, #0x10]
	str r0, [sp, #0x14]
	cmp r1, #0
	beq _021784E0
	mov r0, r1, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r3, r0, lsl #1
	add r0, r3, #1
	mov r2, r0, lsl #1
	ldr r1, =FX_SinCosTable_
	mov r0, r3, lsl #1
	ldrsh r7, [r1, r2]
	ldrsh r5, [r1, r0]
	mov lr, #0
	mov r6, r7, asr #0x1f
	mov r4, r5, asr #0x1f
_021783EC:
	mov r0, lr, lsl #2
	ldrsh r1, [ip, r0]
	add r8, sp, #0x20
	add r8, r8, lr, lsl #3
	str r8, [sp, #0x1c]
	add r8, lr, #1
	mov r3, r1, lsl #0xc
	mov r8, r8, lsl #0x10
	str r8, [sp, #0x18]
	umull r10, r8, r3, r7
	adds r9, r10, #0x800
	add r0, ip, lr, lsl #2
	ldrsh r0, [r0, #2]
	mla r8, r3, r6, r8
	mov r2, r3, asr #0x1f
	mla r8, r2, r7, r8
	mov r1, r0, lsl #0xc
	mov r9, r9, lsr #0xc
	adc r8, r8, #0
	mov r10, #0
	orr r9, r9, r8, lsl #20
	mov r8, r10
	add r11, r8, r9
	umull r10, r9, r1, r5
	adds r8, r10, #0x800
	mla r9, r1, r4, r9
	mov r0, r1, asr #0x1f
	mla r9, r0, r5, r9
	mov r10, r8, lsr #0xc
	adc r8, r9, #0
	orr r10, r10, r8, lsl #20
	sub r8, r11, r10
	mov r9, r8, asr #0xc
	add r8, sp, #0x20
	str r9, [r8, lr, lsl #3]
	ldr r8, [sp, #0x18]
	mov lr, r8, lsr #0x10
	umull r9, r8, r3, r5
	mla r8, r3, r4, r8
	adds r3, r9, #0x800
	mla r8, r2, r5, r8
	adc r2, r8, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r2, lsl #20
	add r2, r3, #0
	umull r8, r3, r1, r7
	mla r3, r1, r6, r3
	mla r3, r0, r7, r3
	mov r0, #0x800
	adds r1, r8, r0
	mov r0, #0
	adc r0, r3, r0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r0, r2, r1
	mov r1, r0, asr #0xc
	ldr r0, [sp, #0x1c]
	cmp lr, #4
	str r1, [r0, #4]
	blo _021783EC
	b _02178518
_021784E0:
	mov r4, #0
	add r3, sp, #0x20
_021784E8:
	mov r0, r4, lsl #2
	ldrsh r2, [ip, r0]
	add r0, r4, #1
	add r1, ip, r4, lsl #2
	str r2, [r3, r4, lsl #3]
	ldrsh r2, [r1, #2]
	mov r0, r0, lsl #0x10
	add r1, r3, r4, lsl #3
	mov r4, r0, lsr #0x10
	str r2, [r1, #4]
	cmp r4, #4
	blo _021784E8
_02178518:
	ldr r0, [sp, #0x14]
	mov r6, #0
	ldr r5, [r0, #0x44]
	ldr r4, [r0, #0x48]
	add r2, sp, #0x20
_0217852C:
	ldr r1, [r2, r6, lsl #3]
	add r0, r6, #1
	add r1, r1, r5, asr #12
	str r1, [r2, r6, lsl #3]
	add r3, r2, r6, lsl #3
	ldr r1, [r3, #4]
	mov r0, r0, lsl #0x10
	add r1, r1, r4, asr #12
	mov r6, r0, lsr #0x10
	str r1, [r3, #4]
	cmp r6, #4
	blo _0217852C
	ldr r0, [sp, #0x10]
	ldr r6, [sp, #0x24]
	ldr r2, [r0, #0x44]
	ldr r1, [r0, #0x48]
	ldr r4, [sp, #0x34]
	ldr r5, [sp, #0x30]
	ldr r0, [sp, #0x28]
	mov r8, r1, asr #0xc
	str r0, [sp]
	ldr r0, [sp, #0x2c]
	mov r7, r2, asr #0xc
	stmib sp, {r0, r5}
	str r4, [sp, #0xc]
	ldr r2, [sp, #0x20]
	mov r0, r7
	mov r1, r8
	mov r3, r6
	bl BossF__CheckPointInTriangle
	cmp r0, #0
	addne sp, sp, #0x40
	movne r0, #1
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r1, [sp, #0x38]
	mov r0, r7
	str r1, [sp]
	ldr r2, [sp, #0x3c]
	mov r1, r8
	stmib sp, {r2, r5}
	str r4, [sp, #0xc]
	ldr r2, [sp, #0x20]
	mov r3, r6
	bl BossF__CheckPointInTriangle
	cmp r0, #0
	movne r0, #1
	moveq r0, #0
	add sp, sp, #0x40
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// whether (x, y) is inside the triangle a, b, c
NONMATCH_FUNC u16 BossF__CheckPointInTriangle(s32 x, s32 y, s32 ax, s32 ay, s32 bx, s32 by, s32 cx, s32 cy)
{
#ifdef NON_MATCHING
    if ((ax - cx) * (ay - by) == (ax - bx) * (ay - cy))
        return FALSE;

    if (BossF__CompareLineSides(ax, ay, bx, by, x, y, cx, cy) < 0)
        return FALSE;

    if (BossF__CompareLineSides(ax, ay, cx, cy, x, y, bx, by) < 0)
        return FALSE;

    return BossF__CompareLineSides(bx, by, cx, cy, x, y, ax, ay) >= 0;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x10
	ldr r7, [sp, #0x38]
	mov r8, r2
	ldr r5, [sp, #0x40]
	ldr r6, [sp, #0x3c]
	mov r11, r3
	ldr r4, [sp, #0x44]
	sub r10, r8, r5
	sub r2, r11, r6
	mul r2, r10, r2
	sub r9, r8, r7
	sub r3, r11, r4
	mul r3, r9, r3
	cmp r2, r3
	mov r10, r0
	mov r9, r1
	addeq sp, sp, #0x10
	moveq r0, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	str r10, [sp]
	str r9, [sp, #4]
	str r5, [sp, #8]
	mov r0, r8
	mov r1, r11
	mov r2, r7
	mov r3, r6
	str r4, [sp, #0xc]
	bl BossF__CompareLineSides
	subs r0, r0, #0
	sbcs r0, r1, #0
	addlt sp, sp, #0x10
	mov r0, #0
	ldmltia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	str r10, [sp]
	str r9, [sp, #4]
	str r7, [sp, #8]
	mov r0, r8
	mov r1, r11
	mov r2, r5
	mov r3, r4
	str r6, [sp, #0xc]
	bl BossF__CompareLineSides
	subs r0, r0, #0
	sbcs r0, r1, #0
	addlt sp, sp, #0x10
	mov r0, #0
	ldmltia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	str r10, [sp]
	str r9, [sp, #4]
	str r8, [sp, #8]
	mov r0, r7
	mov r1, r6
	mov r2, r5
	mov r3, r4
	str r11, [sp, #0xc]
	bl BossF__CompareLineSides
	subs r0, r0, #0
	sbcs r0, r1, #0
	mov r0, #0
	movge r0, #1
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	add sp, sp, #0x10
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// not negative when p and c are on the same side of the line through a and b
NONMATCH_FUNC s64 BossF__CompareLineSides(s32 ax, s32 ay, s32 bx, s32 by, s32 px, s32 py, s32 cx, s32 cy)
{
#ifdef NON_MATCHING
    s32 sideP = (ay - by) * (ax - px) + (ax - bx) * (py - ay);
    s32 sideC = (ay - by) * (ax - cx) + (ax - bx) * (cy - ay);

    return (s64)sideP * sideC;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr lr, [sp, #0x10]
	ldr ip, [sp, #0x18]
	sub r5, r1, r3
	sub lr, r0, lr
	sub r3, r0, ip
	mul lr, r5, lr
	ldr r4, [sp, #0x14]
	ldr ip, [sp, #0x1c]
	mul r3, r5, r3
	sub r5, r0, r2
	sub r2, r4, r1
	sub r0, ip, r1
	mla r2, r5, r2, lr
	mla r0, r5, r0, r3
	smull r0, r1, r2, r0
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// a sound where 'work' is, heard from a quarter of the way there from the player's height
NONMATCH_FUNC void BossF__PlaySfx(StageTask *work, u32 sfx)
{
#ifdef NON_MATCHING
    if (work != NULL)
    {
        VecFx32 position = work->position;
        PlaySfxEx(work->sequencePlayerPtr, -1, -1, -1, 0, sfx);
        position.y = gPlayer->objWork.position.y + ((work->position.y - gPlayer->objWork.position.y) >> 2);
        position.z = 0;
        ProcessSpatialSfx(work->sequencePlayerPtr, &position);
    }
    else
    {
        PlaySfxEx(NULL, -1, -1, -1, 0, sfx);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x14
	movs r4, r0
	mov ip, r1
	beq _021787BC
	add r0, r4, #0x44
	add r3, sp, #8
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, #0
	sub r1, r0, #1
	stmia sp, {r0, ip}
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, =gPlayer
	mov r2, #0
	ldr r0, [r0, #0]
	add r1, sp, #8
	ldr ip, [r0, #0x48]
	str ip, [sp, #0xc]
	ldr r3, [r4, #0x48]
	ldr r0, [r0, #0x48]
	sub r0, r3, r0
	add r0, ip, r0, asr #2
	str r2, [sp, #0x10]
	str r0, [sp, #0xc]
	ldr r0, [r4, #0x138]
	bl ProcessSpatialSfx
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, pc}
_021787BC:
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, ip}
	bl PlaySfxEx
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}
