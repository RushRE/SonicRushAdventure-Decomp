#include <sail/sailJetObjects.h>
#include <sail/sailManager.h>
#include <sail/sailPlayer.h>
#include <sail/sailVoyageManager.h>
#include <sail/sailSea.h>
#include <sail/sailAudio.h>
#include <game/math/mtMath.h>
#include <game/object/objAction.h>
#include <game/object/objData.h>
#include <game/object/objRect.h>
#include <game/object/objectManager.h>
#include <game/object/obj.h>
#include <game/save/saveGame.h>

// --------------------
// CONSTANTS
// --------------------

#define SAILJET_TRICK_COUNT   6      // the tricks a ramp may show, each also mirrored
#define SAILJET_TRICK_ANIM    16     // the first of their animations in sb_trick.bac
#define SAILJET_RAMP_COUNT    31     // the ramp layouts a map can ask for
#define SAILJET_DODGE_TIME    20     // frames into an object's life at which the hover craft's enemies hop
#define SAILJET_SPLASH_SCALE  0x800

// what a bird or a bob does in the hover craft's courses
#define SAILJET_MAPFLAG_HOP   2
#define SAILJET_MAPFLAG_EARLY 8

// --------------------
// EXTERNAL
// --------------------

NOT_DECOMPILED void EffectSailFlash__Create(VecFx32 *position);
NOT_DECOMPILED StageTask *EffectSailWaterSplash2__Create(StageTask *parent);
NOT_DECOMPILED StageTask *SailTorpedo2__Create(StageTask *parent, VecFx32 *position, VecFx32 *target, s32 speed);
NOT_DECOMPILED u8 SailHover_GetShotDelay(u16 index);
NOT_DECOMPILED void SailHover_Attack(StageTask *work, s32 timer);

// --------------------
// PROTOTYPES
// --------------------

static void SailJetJumpRamp_SetupObject(StageTask *work);
static void SailJetJumpRamp_OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void SailJetJumpRamp_State(StageTask *work);
static void SailJetDashPanel_OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void SailJetBird_SetupObject(StageTask *work);
static void SailJetBird_State(StageTask *work);
static void SailJetBob_SetupObject(StageTask *work);
static void SailJetBob_State(StageTask *work);
static void SailJetBirdBob_SetupObject(StageTask *work);
static void SailJetBirdBob_State_Approach(StageTask *work);
static void SailJetBirdBob_StartFollow(StageTask *work);
static void SailJetBirdBob_State_Follow(StageTask *work);
static void SailJetBirdBob_StartLeave(StageTask *work);
static void SailJetBirdBob_State_Leave(StageTask *work);
static void SailJetShark_SetupSwimming(StageTask *work);
static void SailJetShark_State_Swimming(StageTask *work);
static void SailJetShark_SetupAmbush(StageTask *work);
static void SailJetShark_State_Wait(StageTask *work);
static void SailJetShark_StartRush(StageTask *work);
static void SailJetShark_State_Rush(StageTask *work);
static void SailJetShark_StartSurface(StageTask *work);
static void SailJetShark_State_Surface(StageTask *work);
static void SailJetShark_StartLeap(StageTask *work);
static void SailJetShark_State_Leap(StageTask *work);
static void EffectSailTrick3_SetupObject(StageTask *work);
static void EffectSailTrick3_State(StageTask *work);

// --------------------
// FUNCTIONS
// --------------------

// The length of (x, z), roughly: 0.96 of the longer side and 0.4 of the shorter.
RUSH_INLINE fx32 SailJet_GetRoughLength(fx32 x, fx32 z)
{
    if (x < 0)
        x = -x;
    if (z < 0)
        z = -z;

    if (x > z)
        return MultiplyFX(x, 0xF5E) + MultiplyFX(z, 0x65D);
    else
        return MultiplyFX(z, 0xF5E) + MultiplyFX(x, 0x65D);
}

// Makes the sign over a jump ramp that shows the trick to do on it.
NONMATCH_FUNC StageTask *EffectSailTrick3__Create(StageTask *parent, u16 trick)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(0x1010, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_trick.bac", 0x200, 0x10, GetObjectDataWork(OBJDATAWORK_83), SailManager__GetArchive());

    if (trick >= SAILJET_TRICK_COUNT)
    {
        work->displayFlag |= DISPLAY_FLAG_FLIP_X;
        trick -= SAILJET_TRICK_COUNT;
    }

    StageTask__SetAnimation(work, trick + SAILJET_TRICK_ANIM);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_33;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SailObject_InitCommon(work);

    StageTask__SetParent(work, parent, STAGE_TASK_FLAG_IS_CHILD_OBJ);
    work->parentOffset.y = -0x2200;

    if ((work->displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
        work->scale.x = -work->scale.x;

    EffectSailTrick3_SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r5, r0
	mov r7, r1
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x53
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r1, #0x10
	stmia sp, {r1, r6}
	str r0, [sp, #8]
	ldr r2, =aSbTrickBac_1
	mov r0, r4
	mov r1, #0
	mov r3, #0x200
	bl ObjObjectAction3dBACLoad
	cmp r7, #6
	blo _0216CCDC
	ldr r1, [r4, #0x20]
	sub r0, r7, #6
	orr r1, r1, #1
	mov r0, r0, lsl #0x10
	str r1, [r4, #0x20]
	mov r7, r0, lsr #0x10
_0216CCDC:
	add r0, r7, #0x10
	mov r1, r0, lsl #0x10
	mov r0, r4
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	ldr r0, [r4, #0x20]
	mov r2, #0x1d
	orr r0, r0, #4
	str r0, [r4, #0x20]
	ldr r1, [r4, #0x134]
	mov r0, r4
	strb r2, [r1, #0xa]
	ldr r1, [r4, #0x134]
	mov r2, #7
	strb r2, [r1, #0xb]
	bl SailObject_InitCommon
	mov r0, r4
	mov r1, r5
	mov r2, #0x400
	bl StageTask__SetParent
	mov r0, #0x2200
	rsb r0, r0, #0
	str r0, [r4, #0x6c]
	ldr r0, [r4, #0x20]
	tst r0, #1
	ldrne r0, [r4, #0x38]
	rsbne r0, r0, #0
	strne r0, [r4, #0x38]
	mov r0, r4
	bl EffectSailTrick3_SetupObject
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes a jump ramp with the sign of its trick; the maps mirror some of them.
NONMATCH_FUNC StageTask *SailJetJumpRamp__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    u8 tricks[SAILJET_RAMP_COUNT] = { 0, 2, 0, 0, 2, 2, 1, 7, 0, 0, 2, 2, 0, 0, 2, 2, 3, 9, 3, 9, 0, 0, 3, 9, 3, 9, 3, 9, 5, 5, 4 };

    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_jump.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_97), SailManager__GetArchive());
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);

    work->userWork = mapObject->viewRange;
    if ((mapObject->flags & SAILMAPOBJECT_FLAG_80000000) != 0 && work->userWork != 0 && work->userWork != 1 && work->userWork != 30)
    {
        if ((work->userWork & 1) != 0)
            work->userWork--;
        else
            work->userWork++;
    }

    EffectSailTrick3__Create(work, tricks[work->userWork]);

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0xC00, NULL);

    OBS_RECT_WORK *rect = StageTask__GetCollider(work, 0);
    rect->hitPower      = 0;
    rect->defPower      = 0;
    rect->defFlag       = 0xFFFE;
    ObjRect__SetOnDefend(rect, SailJetJumpRamp_OnDefend);

    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(0.5);
    SailJetJumpRamp_SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x28
	ldr r4, =_0218BC74
	add r3, sp, #8
	mov r6, r0
	mov r2, #0xf
_0216CD80:
	ldrb r1, [r4, #0]
	ldrb r0, [r4, #1]
	add r4, r4, #2
	strb r1, [r3]
	strb r0, [r3, #1]
	add r3, r3, #2
	subs r2, r2, #1
	bne _0216CD80
	ldrb r0, [r4, #0]
	strb r0, [r3]
	bl CreateStageTask_
	mov r4, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r4
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r5, r0
	mov r0, #0x61
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbJumpNsbmd_0
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, r4
	bl SailObject_InitCommon
	mov r0, r4
	mov r1, r6
	bl SailObject_InitFromMapObject
	ldr r0, [r6, #0x28]
	str r0, [r4, #0x28]
	ldr r0, [r6, #0x34]
	tst r0, #0x80000000
	ldrne r0, [r4, #0x28]
	cmpne r0, #0
	cmpne r0, #1
	cmpne r0, #0x1e
	beq _0216CE40
	tst r0, #1
	subne r0, r0, #1
	strne r0, [r4, #0x28]
	addeq r0, r0, #1
	streq r0, [r4, #0x28]
_0216CE40:
	ldr r2, [r4, #0x28]
	add r1, sp, #8
	ldrb r1, [r1, r2]
	mov r0, r4
	bl EffectSailTrick3__Create
	mov r0, r4
	add r1, r5, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r4
	mov r3, r1
	mov r2, #0xc00
	bl SailObject_InitColliderBox
	mov r0, r4
	mov r1, #0
	bl StageTask__GetCollider
	mov r1, #0
	strh r1, [r0, #0x2c]
	strh r1, [r0, #0x2e]
	ldr r2, =0x0000FFFE
	ldr r1, =SailJetJumpRamp_OnDefend
	strh r2, [r0, #0x32]
	str r1, [r0, #0x24]
	mov r1, #0x800
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	mov r0, r4
	str r1, [r4, #0x40]
	bl SailJetJumpRamp_SetupObject
	mov r0, r4
	add sp, sp, #0x28
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes a dash panel.
NONMATCH_FUNC StageTask *SailJetCreateDashPanel(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_dash.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_98), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_dash.nsbta", GetObjectDataWork(OBJDATAWORK_99), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_TEX_ANIM, work->obj_3d->resources[B3D_RESOURCE_TEX_ANIM], 0, NULL);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);
    work->userWork = mapObject->viewRange;

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0xC00, NULL);

    OBS_RECT_WORK *rect = StageTask__GetCollider(work, 0);
    rect->hitPower      = 0;
    rect->defPower      = 0;
    rect->defFlag       = 0xFFFE;
    ObjRect__SetOnDefend(rect, SailJetDashPanel_OnDefend);

    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    work->dir.y = worker->objectAngle + FLOAT_DEG_TO_IDX(180.0);
    SailObject_ApplyRotation(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r7, r0
	bl CreateStageTask_
	mov r5, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r5
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r4, r0
	mov r0, #0x62
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	str r6, [sp]
	str r0, [sp, #4]
	mov r0, r5
	mov r1, #0
	ldr r2, =aSbDashNsbmd_0
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #0x63
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r5
	mov r1, #0
	ldr r2, =aSbDashNsbta
	bl ObjAction3dNNMotionLoad
	ldr r0, [r5, #0x12c]
	mov r3, #0
	str r3, [sp]
	mov r1, #3
	ldr r2, [r0, #0x154]
	bl AnimatorMDL__SetAnimation
	ldr r1, [r5, #0x20]
	mov r0, r5
	orr r1, r1, #4
	str r1, [r5, #0x20]
	bl SailObject_InitCommon
	mov r0, r5
	mov r1, r7
	bl SailObject_InitFromMapObject
	ldr r1, [r7, #0x28]
	mov r0, r5
	str r1, [r5, #0x28]
	add r1, r4, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r0, r5
	mov r1, #0
	mov r2, #0xc00
	mov r3, r1
	bl SailObject_InitColliderBox
	mov r0, r5
	mov r1, #0
	bl StageTask__GetCollider
	mov r1, #0
	strh r1, [r0, #0x2c]
	strh r1, [r0, #0x2e]
	ldr r1, =0x0000FFFE
	strh r1, [r0, #0x32]
	ldr r2, =SailJetDashPanel_OnDefend
	mov r1, #0x1000
	str r2, [r0, #0x24]
	str r1, [r5, #0x38]
	str r1, [r5, #0x3c]
	str r1, [r5, #0x40]
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r5
	add r1, r1, #0x8000
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r5
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes a floating bob, which hops at the hover craft and comes after the jet ski.
NONMATCH_FUNC StageTask *SailJetBob__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_bob.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_19), SailManager__GetArchive());
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);
    work->position.y -= 0x1800;

    if (SailManager__GetShipType() == SHIP_HOVER)
    {
        worker->health = worker->maxHealth = 0x6000;
    }
    worker->score = 400;

    // the game keeps the enemy's own numbers where a flashing object keeps its colours
    worker->startEmissionColor.x = (((s16 *)&mapObject->param)[0] << 7) + 0xD00;
    work->userFlag |= 2;
    worker->explosionScale = 0xC00;

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0xA80, NULL);
    StageTask__InitSeqPlayer(work);

    if (mapObject->type != 11)
        SailJetBirdBob_SetupObject(work);
    else
        SailJetBob_SetupObject(work);

    if (!SaveGame__CheckZoneBeaten(2))
        work->flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r6, r0
	bl CreateStageTask_
	mov r4, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r4
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r5, r0
	mov r0, #0x13
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbBobNsbmd_0
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, r4
	bl SailObject_InitCommon
	mov r0, r4
	mov r1, r6
	bl SailObject_InitFromMapObject
	ldr r0, [r4, #0x48]
	sub r0, r0, #0x1800
	str r0, [r4, #0x48]
	bl SailManager__GetShipType
	cmp r0, #2
	moveq r0, #0x6000
	streq r0, [r5, #0x120]
	streq r0, [r5, #0x11c]
	mov r0, #0x190
	str r0, [r5, #0x118]
	ldrsh r2, [r6, #0x38]
	mov r0, r4
	add r1, r5, #0x28
	mov r2, r2, lsl #7
	add r2, r2, #0xd00
	str r2, [r5, #0x138]
	ldr r2, [r4, #0x24]
	mov r3, #0xc00
	orr r2, r2, #2
	str r2, [r4, #0x24]
	mov r2, #0
	str r3, [r5, #0x124]
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r4
	mov r3, r1
	mov r2, #0xa80
	bl SailObject_InitColliderBox
	mov r0, r4
	bl StageTask__InitSeqPlayer
	ldrh r0, [r6, #0x30]
	cmp r0, #0xb
	mov r0, r4
	beq _0216D120
	bl SailJetBirdBob_SetupObject
	b _0216D124
_0216D120:
	bl SailJetBob_SetupObject
_0216D124:
	mov r0, #2
	bl SaveGame__CheckZoneBeaten
	cmp r0, #0
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #8
	streq r0, [r4, #0x18]
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes a shark: one that swims by, or one that waits under the water and leaps.
NONMATCH_FUNC StageTask *SailJetShark__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_shark.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_20), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_shark.nsbca", GetObjectDataWork(OBJDATAWORK_21), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);
    worker->score = 500;

    if (SailManager__GetShipType() == SHIP_HOVER)
    {
        worker->health = worker->maxHealth = 0x4000;
    }

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x800, NULL);
    StageTask__InitSeqPlayer(work);

    if (mapObject->type != 6)
    {
        worker->startEmissionColor.x = ((s16 *)&mapObject->param)[0] << 8;
        if ((mapObject->flags & SAILMAPOBJECT_FLAG_80000000) != 0)
            worker->startEmissionColor.x = -worker->startEmissionColor.x;

        worker->startEmissionColor.y = (((s16 *)&mapObject->param)[1] << 7) + 0x400;
        work->position.y -= 0x800;
        SailJetShark_SetupSwimming(work);
    }
    else
    {
        SailJetShark_SetupAmbush(work);
    }

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r6, r0
	bl CreateStageTask_
	mov r4, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r4
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r5, r0
	mov r0, #0x14
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbSharkNsbmd_0
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #0x15
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r0, [sp]
	ldr r2, =aSbSharkNsbca
	mov r3, r7
	mov r0, r4
	mov r1, #0
	bl ObjAction3dNNMotionLoad
	mov r1, #0
	ldr r0, [r4, #0x12c]
	mov r3, r1
	str r1, [sp]
	ldr r2, [r0, #0x148]
	bl AnimatorMDL__SetAnimation
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #4
	str r1, [r4, #0x20]
	bl SailObject_InitCommon
	mov r0, r4
	mov r1, r6
	bl SailObject_InitFromMapObject
	mov r0, #0x1f4
	str r0, [r5, #0x118]
	bl SailManager__GetShipType
	cmp r0, #2
	moveq r0, #0x4000
	streq r0, [r5, #0x120]
	streq r0, [r5, #0x11c]
	mov r0, r4
	add r1, r5, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r4
	mov r3, r1
	mov r2, #0x800
	bl SailObject_InitColliderBox
	mov r0, r4
	bl StageTask__InitSeqPlayer
	ldrh r0, [r6, #0x30]
	cmp r0, #6
	beq _0216D2A0
	ldrsh r0, [r6, #0x38]
	mov r0, r0, lsl #8
	str r0, [r5, #0x138]
	ldr r0, [r6, #0x34]
	tst r0, #0x80000000
	ldrne r0, [r5, #0x138]
	rsbne r0, r0, #0
	strne r0, [r5, #0x138]
	ldrsh r1, [r6, #0x3a]
	mov r0, r4
	mov r1, r1, lsl #7
	add r1, r1, #0x400
	str r1, [r5, #0x13c]
	ldr r1, [r4, #0x48]
	sub r1, r1, #0x800
	str r1, [r4, #0x48]
	bl SailJetShark_SetupSwimming
	b _0216D2A8
_0216D2A0:
	mov r0, r4
	bl SailJetShark_SetupAmbush
_0216D2A8:
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes a bird: one that flies across, or one that comes after the jet ski.
NONMATCH_FUNC StageTask *SailJetBird__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_bird.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_22), SailManager__GetArchive());
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);
    work->position.y -= 0x1800;

    if (SailManager__GetShipType() == SHIP_HOVER)
    {
        worker->health = worker->maxHealth = 0x800;
    }
    worker->score = 200;

    worker->startEmissionColor.x = (((s16 *)&mapObject->param)[0] << 7) + 0xD00;
    work->userFlag |= 2;
    worker->explosionScale = 0x800;

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0xA80, NULL);
    StageTask__InitSeqPlayer(work);

    if (mapObject->type != 12)
    {
        SailJetBirdBob_SetupObject(work);
    }
    else
    {
        worker->startEmissionColor.x = ((s16 *)&mapObject->param)[0] << 8;
        if ((mapObject->flags & SAILMAPOBJECT_FLAG_80000000) != 0)
            worker->startEmissionColor.x = -worker->startEmissionColor.x;

        worker->startEmissionColor.y = (((s16 *)&mapObject->param)[1] << 7) + 0x400;
        SailJetBird_SetupObject(work);
    }

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r6, r0
	bl CreateStageTask_
	mov r4, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r4
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r5, r0
	mov r0, #0x16
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbBirdNsbmd_0
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, r4
	bl SailObject_InitCommon
	mov r0, r4
	mov r1, r6
	bl SailObject_InitFromMapObject
	ldr r0, [r4, #0x48]
	sub r0, r0, #0x1800
	str r0, [r4, #0x48]
	bl SailManager__GetShipType
	cmp r0, #2
	moveq r0, #0x800
	streq r0, [r5, #0x120]
	streq r0, [r5, #0x11c]
	mov r0, #0xc8
	str r0, [r5, #0x118]
	ldrsh r2, [r6, #0x38]
	mov r0, r4
	add r1, r5, #0x28
	mov r2, r2, lsl #7
	add r2, r2, #0xd00
	str r2, [r5, #0x138]
	ldr r2, [r4, #0x24]
	mov r3, #0x800
	orr r2, r2, #2
	str r2, [r4, #0x24]
	mov r2, #0
	str r3, [r5, #0x124]
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r4
	mov r3, r1
	mov r2, #0xa80
	bl SailObject_InitColliderBox
	mov r0, r4
	bl StageTask__InitSeqPlayer
	ldrh r0, [r6, #0x30]
	cmp r0, #0xc
	beq _0216D3B8
	mov r0, r4
	bl SailJetBirdBob_SetupObject
	b _0216D3F0
_0216D3B8:
	ldrsh r0, [r6, #0x38]
	mov r0, r0, lsl #8
	str r0, [r5, #0x138]
	ldr r0, [r6, #0x34]
	tst r0, #0x80000000
	ldrne r0, [r5, #0x138]
	rsbne r0, r0, #0
	strne r0, [r5, #0x138]
	ldrsh r1, [r6, #0x3a]
	mov r0, r4
	mov r1, r1, lsl #7
	add r1, r1, #0x400
	str r1, [r5, #0x13c]
	bl SailJetBird_SetupObject
_0216D3F0:
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Fires Johnny's two torpedoes, one from each side, towards where he is heading.
NONMATCH_FUNC void EffectSailFlash__CreateFromJohnny(StageTask *johnny)
{
#ifdef NON_MATCHING
    VecFx32 position  = { 0 };
    VecFx32 direction = { 0 };

    SailManager *manager = SailManager__GetWork();
    SailObject *worker   = GetStageTaskWorker(johnny, SailObject);

    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;
    s32 speed                        = 0x480 + (manager->rivalRaceID << 8);

    for (u16 i = 0; i < 2; i++)
    {
        VEC_Set(&position, 0x1000, -0x1000, 0);

        fx32 ahead = worker->voyagePosition.z - voyageManager->voyagePos;
        VEC_Set(&direction, -ahead >> 4, ahead >> 3, ahead >> 2);

        if (i != 0)
        {
            direction.x = -direction.x;
            position.x  = -0x1000;
        }

        MtxFx33 rotation;
        MTX_RotY33(&rotation, SinFX((s32)(u16)johnny->dir.y), CosFX((s32)(u16)johnny->dir.y));
        MTX_MultVec33(&position, &rotation, &position);
        VEC_Add(&position, &johnny->position, &position);
        MTX_MultVec33(&direction, &rotation, &direction);

        VecFx32 target = position;
        VEC_Add(&target, &direction, &target);

        SailTorpedo2__Create(johnny, &position, &target, speed);
        EffectSailFlash__Create(&position);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x50
	add r3, sp, #0x44
	mov r2, #0
	add r1, sp, #0x38
	mov r10, r0
	str r2, [r3]
	str r2, [r3, #4]
	str r2, [r3, #8]
	str r2, [r1]
	str r2, [r1, #4]
	str r2, [r1, #8]
	bl SailManager__GetWork
	mov r4, r0
	ldr r11, [r10, #0x124]
	bl SailManager__GetWork
	ldrh r1, [r4, #0x10]
	mov r7, #0x1000
	mov r2, #0x480
	ldr r8, [r0, #0x98]
	add r0, r2, r1, lsl #8
	str r0, [sp]
	mov r0, #0x1000
	rsb r0, r0, #0
	mov r9, #0
	rsb r7, r7, #0
	str r0, [sp, #4]
	add r6, sp, #8
	add r5, sp, #0x44
	add r4, sp, #0x2c
_0216D478:
	mov r0, #0x1000
	str r0, [sp, #0x44]
	mov r0, #0
	str r7, [sp, #0x48]
	str r0, [sp, #0x4c]
	ldr r1, [r11, #0x178]
	ldr r0, [r8, #0x44]
	cmp r9, #0
	sub r2, r1, r0
	rsb r0, r2, #0
	mov r1, r0, asr #4
	mov r0, r2, asr #3
	str r0, [sp, #0x3c]
	mov r0, r2, asr #2
	str r1, [sp, #0x38]
	str r0, [sp, #0x40]
	beq _0216D4CC
	rsb r0, r1, #0
	str r0, [sp, #0x38]
	ldr r0, [sp, #4]
	str r0, [sp, #0x44]
_0216D4CC:
	ldrh r1, [r10, #0x32]
	mov r0, r6
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	ldr r1, =FX_SinCosTable_
	mov r3, r2, lsl #1
	ldrsh r1, [r1, r3]
	ldr r3, =FX_SinCosTable_
	add r2, r3, r2, lsl #1
	ldrsh r2, [r2, #2]
	bl MTX_RotY33_
	mov r0, r5
	mov r1, r6
	mov r2, r5
	bl MTX_MultVec33
	mov r0, r5
	add r1, r10, #0x44
	mov r2, r5
	bl VEC_Add
	add r0, sp, #0x38
	mov r1, r6
	mov r2, r0
	bl MTX_MultVec33
	ldmia r5, {r0, r1, r2}
	stmia r4, {r0, r1, r2}
	mov r0, r4
	add r1, sp, #0x38
	mov r2, r4
	bl VEC_Add
	ldr r3, [sp]
	mov r0, r10
	mov r1, r5
	mov r2, r4
	bl SailTorpedo2__Create
	mov r0, r5
	bl EffectSailFlash__Create
	add r0, r9, #1
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
	cmp r9, #2
	blo _0216D478
	add sp, sp, #0x50
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Turns the ramp to face the way the course comes.
NONMATCH_FUNC void SailJetJumpRamp_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailJetJumpRamp_State);
    work->dir.y = worker->objectAngle + FLOAT_DEG_TO_IDX(180.0);
    SailObject_ApplyRotation(work);
#else
    // clang-format off
	ldr r1, [r0, #0x124]
	ldr r2, =SailJetJumpRamp_State
	add r1, r1, #0x100
	str r2, [r0, #0xf4]
	ldrh r1, [r1, #0x6e]
	ldr ip, =SailObject_ApplyRotation
	add r1, r1, #0x8000
	strh r1, [r0, #0x32]
	bx ip
// clang-format on
#endif
}

// The player is on the ramp: notes which ramp it is and sends them up.
NONMATCH_FUNC void SailJetJumpRamp_OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    SailColliderWork *collider1 = rect1->userData;
    SailColliderWork *collider2 = rect2->userData;

    SailPlayer *player = GetStageTaskWorker(collider1->stageTask, SailPlayer);
    SailObject *ramp   = GetStageTaskWorker(collider2->stageTask, SailObject);

    player->field_1DA = collider2->stageTask->userWork;
    player->field_1DC = ramp->objectRef->voyagePosition.x;
    player->field_1DC >>= 7;

    SailPlayer__Gimmick_JumpRamp(collider1->stageTask);
    collider2->stageTask->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r3, [r0, #0x3c]
	ldr r4, [r1, #0x3c]
	ldr r0, [r3, #0x6c]
	ldr r1, [r4, #0x6c]
	ldr r0, [r0, #0x124]
	ldr r2, [r1, #0x124]
	ldr r1, [r1, #0x28]
	add r0, r0, #0x100
	strh r1, [r0, #0xda]
	ldr r1, [r2, #0x164]
	ldr r1, [r1, #0x10]
	strh r1, [r0, #0xdc]
	ldrsh r1, [r0, #0xdc]
	mov r1, r1, asr #7
	strh r1, [r0, #0xdc]
	ldr r0, [r3, #0x6c]
	bl SailPlayer__Gimmick_JumpRamp
	ldr r1, [r4, #0x6c]
	ldr r0, [r1, #0x18]
	orr r0, r0, #2
	str r0, [r1, #0x18]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// The ramp only waits.
NONMATCH_FUNC void SailJetJumpRamp_State(StageTask *work)
{
#ifdef NON_MATCHING
    UNUSED(work);
#else
    // clang-format off
	bx lr
// clang-format on
#endif
}

// The player, on the water, is over the panel: speeds them up.
NONMATCH_FUNC void SailJetDashPanel_OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    SailColliderWork *collider2 = rect2->userData;
    StageTask *player           = ((SailColliderWork *)rect1->userData)->stageTask;

    if ((player->moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
    {
        SailPlayer__Gimmick_DashPanel(player, collider2->stageTask->userWork + 30, collider2->stageTask->userWork + 26);
        collider2->stageTask->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    }
    else
    {
        ObjRect__FuncNoHit(rect1, rect2);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r2, [r0, #0x3c]
	ldr r4, [r1, #0x3c]
	ldr r3, [r2, #0x6c]
	ldr r2, [r3, #0x1c]
	tst r2, #1
	beq _0216D660
	ldr r1, [r4, #0x6c]
	mov r0, r3
	ldr r2, [r1, #0x28]
	add r1, r2, #0x1e
	add r2, r2, #0x1a
	mov r1, r1, lsl #0x10
	mov r2, r2, lsl #0x10
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	bl SailPlayer__Gimmick_DashPanel
	ldr r1, [r4, #0x6c]
	ldr r0, [r1, #0x18]
	orr r0, r0, #2
	str r0, [r1, #0x18]
	ldmia sp!, {r4, pc}
_0216D660:
	bl ObjRect__FuncNoHit
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Sets the bird flying across.
NONMATCH_FUNC void SailJetBird_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    worker->voyageScrollSpeed = worker->startEmissionColor.y;
    worker->voyageScrollSpeed = MultiplyFX(worker->voyageScrollSpeed, CosFX((s32)(u16)worker->startEmissionColor.x));

    SetTaskState(work, SailJetBird_State);

    if (SailManager__GetShipType() == SHIP_HOVER)
    {
        worker->voyageScrollSpeed = worker->startEmissionColor.y * 3;
        worker->voyageScrollSpeed = MultiplyFX(worker->voyageScrollSpeed, CosFX((s32)(u16)worker->startEmissionColor.x));
        work->userFlag |= 1;

        worker->startEmissionColor.y = 5;
        if (worker->objectRef->viewRange != 0)
            worker->startEmissionColor.y = worker->objectRef->viewRange;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r3, =FX_SinCosTable_
	ldr r0, [r4, #0x13c]
	ldr r2, =SailJetBird_State
	str r0, [r4, #0x134]
	ldr r1, [r4, #0x138]
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r1, r1, #1
	mov r1, r1, lsl #1
	ldrsh r1, [r3, r1]
	smull r3, r1, r0, r1
	adds r3, r3, #0x800
	adc r0, r1, #0
	mov r1, r3, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r4, #0x134]
	str r2, [r5, #0xf4]
	bl SailManager__GetShipType
	cmp r0, #2
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x13c]
	ldr r2, =FX_SinCosTable_
	add r0, r0, r0, lsl #1
	str r0, [r4, #0x134]
	ldr r1, [r4, #0x138]
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r1, r1, #1
	mov r1, r1, lsl #1
	ldrsh r2, [r2, r1]
	mov r1, #5
	smull r3, r2, r0, r2
	adds r3, r3, #0x800
	adc r0, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r0, lsl #20
	str r2, [r4, #0x134]
	ldr r0, [r5, #0x24]
	orr r0, r0, #1
	str r0, [r5, #0x24]
	str r1, [r4, #0x13c]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x28]
	cmp r0, #0
	strne r0, [r4, #0x13c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Flies the bird across; against the hover craft it stops to hop in the air.
NONMATCH_FUNC void SailJetBird_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    if (SailManager__GetShipType() == SHIP_HOVER)
    {
        SailEventManagerObject *ref = worker->objectRef;

        if ((ref->flags & SAILJET_MAPFLAG_HOP) != 0 || ref->viewRange != 0)
        {
            if (worker->field_128 == 0 && work->userWork == SAILJET_DODGE_TIME)
                worker->field_128 = SailHover_GetShotDelay(worker->startEmissionColor.y);
        }

        if (worker->field_128 != 0)
        {
            worker->field_128--;
            SailHover_Attack(work, worker->field_128);
        }

        if (worker->field_128 == 0)
            work->userWork++;
    }

    if (worker->field_128 == 0)
        SailObject_HandleVoyageScroll(work, &work->velocity);

    u16 angle = worker->objectAngle + worker->startEmissionColor.x;
    if (worker->startEmissionColor.x != 0)
    {
        MtxFx33 rotation;
        MTX_RotY33(&rotation, SinFX((s32)(u16)worker->startEmissionColor.x), CosFX((s32)(u16)worker->startEmissionColor.x));
        MTX_MultVec33(&work->velocity, &rotation, &work->velocity);
    }

    work->velocity.y = 0;
    SailObject_Oscillate(work);
    work->dir.y = angle;
    SailObject_ApplyRotation(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x24
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetShipType
	cmp r0, #2
	bne _0216D7E0
	ldr r1, [r4, #0x164]
	ldr r0, [r1, #0x34]
	tst r0, #2
	ldreq r0, [r1, #0x28]
	cmpeq r0, #0
	beq _0216D7B0
	ldr r0, [r4, #0x128]
	cmp r0, #0
	ldreq r0, [r5, #0x28]
	cmpeq r0, #0x14
	bne _0216D7B0
	ldr r0, [r4, #0x13c]
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bl SailHover_GetShotDelay
	str r0, [r4, #0x128]
_0216D7B0:
	ldr r0, [r4, #0x128]
	cmp r0, #0
	beq _0216D7CC
	sub r1, r0, #1
	mov r0, r5
	str r1, [r4, #0x128]
	bl SailHover_Attack
_0216D7CC:
	ldr r0, [r4, #0x128]
	cmp r0, #0
	ldreq r0, [r5, #0x28]
	addeq r0, r0, #1
	streq r0, [r5, #0x28]
_0216D7E0:
	ldr r0, [r4, #0x128]
	cmp r0, #0
	bne _0216D7F8
	mov r0, r5
	add r1, r5, #0x98
	bl SailObject_HandleVoyageScroll
_0216D7F8:
	add r0, r4, #0x100
	ldrh r0, [r0, #0x6e]
	ldr r1, [r4, #0x138]
	add r0, r0, r1
	mov r0, r0, lsl #0x10
	cmp r1, #0
	mov r4, r0, lsr #0x10
	beq _0216D860
	mov r0, r1, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, sp, #0
	bl MTX_RotY33_
	add r0, r5, #0x98
	add r1, sp, #0
	mov r2, r0
	bl MTX_MultVec33
_0216D860:
	mov r1, #0
	mov r0, r5
	str r1, [r5, #0x9c]
	bl SailObject_Oscillate
	mov r0, r5
	strh r4, [r5, #0x32]
	bl SailObject_ApplyRotation
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Sets the bob that stays where it is.
NONMATCH_FUNC void SailJetBob_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailJetBob_State);

    if (SailManager__GetShipType() == SHIP_HOVER)
    {
        worker->startEmissionColor.y = 5;
        if (worker->objectRef->viewRange != 0)
            worker->startEmissionColor.y = worker->objectRef->viewRange;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r4, [r0, #0x124]
	ldr r1, =SailJetBob_State
	str r1, [r0, #0xf4]
	bl SailManager__GetShipType
	cmp r0, #2
	ldmneia sp!, {r4, pc}
	mov r0, #5
	str r0, [r4, #0x13c]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x28]
	cmp r0, #0
	strne r0, [r4, #0x13c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Keeps the bob facing the player; against the hover craft it hops.
NONMATCH_FUNC void SailJetBob_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    s32 hopTime = SAILJET_DODGE_TIME;
    if ((worker->objectRef->flags & SAILJET_MAPFLAG_EARLY) != 0)
        hopTime = 4;

    work->velocity.y = 0;
    SailObject_Oscillate(work);

    if (SailManager__GetShipType() == SHIP_HOVER)
    {
        SailEventManagerObject *ref = worker->objectRef;

        if ((ref->flags & SAILJET_MAPFLAG_HOP) != 0 || ref->viewRange != 0)
        {
            if (worker->field_128 == 0 && work->userWork == hopTime)
                worker->field_128 = SailHover_GetShotDelay(worker->startEmissionColor.y);
        }

        work->userFlag &= ~1;

        if (worker->field_128 != 0)
        {
            worker->voyageVelocity.x = 0;
            worker->field_128--;
            SailHover_Attack(work, worker->field_128);
            work->userFlag |= 1;
        }

        if (worker->field_128 == 0)
            work->userWork++;
    }

    SailObject_LookAtPlayer(work);
    worker->camPos.y = work->position.y;
    SailObject_HandleLookAt(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r4, [r6, #0x124]
	mov r5, #0x14
	ldr r0, [r4, #0x164]
	mov r1, #0
	ldr r0, [r0, #0x34]
	tst r0, #8
	mov r0, r6
	movne r5, #4
	str r1, [r6, #0x9c]
	bl SailObject_Oscillate
	bl SailManager__GetShipType
	cmp r0, #2
	bne _0216D994
	ldr r1, [r4, #0x164]
	ldr r0, [r1, #0x34]
	tst r0, #2
	ldreq r0, [r1, #0x28]
	cmpeq r0, #0
	beq _0216D940
	ldr r0, [r4, #0x128]
	cmp r0, #0
	ldreq r0, [r6, #0x28]
	cmpeq r0, r5
	bne _0216D940
	ldr r0, [r4, #0x13c]
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bl SailHover_GetShotDelay
	str r0, [r4, #0x128]
_0216D940:
	ldr r0, [r6, #0x24]
	bic r0, r0, #1
	str r0, [r6, #0x24]
	ldr r0, [r4, #0x128]
	cmp r0, #0
	beq _0216D980
	mov r0, #0
	str r0, [r4, #0x17c]
	ldr r1, [r4, #0x128]
	mov r0, r6
	sub r1, r1, #1
	str r1, [r4, #0x128]
	bl SailHover_Attack
	ldr r0, [r6, #0x24]
	orr r0, r0, #1
	str r0, [r6, #0x24]
_0216D980:
	ldr r0, [r4, #0x128]
	cmp r0, #0
	ldreq r0, [r6, #0x28]
	addeq r0, r0, #1
	streq r0, [r6, #0x28]
_0216D994:
	mov r0, r6
	bl SailObject_LookAtPlayer
	ldr r1, [r6, #0x48]
	mov r0, r6
	str r1, [r4, #0x14]
	bl SailObject_HandleLookAt
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Sets an enemy coming at the jet ski.
NONMATCH_FUNC void SailJetBirdBob_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    worker->voyageScrollSpeed = 0x800;
    SetTaskState(work, SailJetBirdBob_State_Approach);
#else
    // clang-format off
	ldr r2, [r0, #0x124]
	mov r3, #0x800
	ldr r1, =SailJetBirdBob_State_Approach
	str r3, [r2, #0x134]
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Comes closer until the player is near, then brakes.
NONMATCH_FUNC void SailJetBirdBob_State_Approach(StageTask *work)
{
#ifdef NON_MATCHING
    fx32 distance      = SailJet_GetRoughLength(work->position.x, work->position.z);
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->velocity.y = 0;
    SailObject_Oscillate(work);
    work->dir.y = worker->objectAngle;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageScroll(work, &work->velocity);

    if (distance < FLOAT_TO_FX32(22.0))
    {
        worker->voyageScrollSpeed = ObjSpdDownSet(worker->voyageScrollSpeed, 0x100);
        if (worker->voyageScrollSpeed == 0)
            SailJetBirdBob_StartFollow(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r5, r0
	ldr r1, [r5, #0x44]
	ldr r2, [r5, #0x4c]
	cmp r1, #0
	rsblt r1, r1, #0
	cmp r2, #0
	rsblt r2, r2, #0
	ldr r4, [r5, #0x124]
	cmp r1, r2
	ldr r3, =0x00000F5E
	ldr ip, =0x0000065D
	mov lr, #0
	ble _0216DA40
	umull r0, r8, r1, r3
	mla r8, r1, lr, r8
	umull r7, r6, r2, ip
	mov r1, r1, asr #0x1f
	mla r8, r1, r3, r8
	adds r0, r0, #0x800
	adc r3, r8, #0
	adds r1, r7, #0x800
	mov r7, r0, lsr #0xc
	mla r6, r2, lr, r6
	mov r0, r2, asr #0x1f
	mla r6, r0, ip, r6
	adc r0, r6, #0
	mov r1, r1, lsr #0xc
	b _0216DA78
_0216DA40:
	umull r0, r8, r2, r3
	mla r8, r2, lr, r8
	umull r7, r6, r1, ip
	mov r2, r2, asr #0x1f
	mla r8, r2, r3, r8
	adds r0, r0, #0x800
	adc r3, r8, #0
	adds r2, r7, #0x800
	mov r7, r0, lsr #0xc
	mla r6, r1, lr, r6
	mov r0, r1, asr #0x1f
	mla r6, r0, ip, r6
	adc r0, r6, #0
	mov r1, r2, lsr #0xc
_0216DA78:
	orr r1, r1, r0, lsl #20
	orr r7, r7, r3, lsl #20
	add r6, r7, r1
	mov r1, #0
	mov r0, r5
	str r1, [r5, #0x9c]
	bl SailObject_Oscillate
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r5
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r5
	add r1, r5, #0x98
	bl SailObject_HandleVoyageScroll
	cmp r6, #0x16000
	ldmgeia sp!, {r4, r5, r6, r7, r8, pc}
	ldr r0, [r4, #0x134]
	mov r1, #0x100
	bl ObjSpdDownSet
	str r0, [r4, #0x134]
	cmp r0, #0
	ldmneia sp!, {r4, r5, r6, r7, r8, pc}
	mov r0, r5
	bl SailJetBirdBob_StartFollow
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Starts to keep pace with the player.
NONMATCH_FUNC void SailJetBirdBob_StartFollow(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailJetBirdBob_State_Follow);
    worker->field_128 = 0;
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	ldr r2, =SailJetBirdBob_State_Follow
	mov r1, #0
	str r2, [r0, #0xf4]
	str r1, [r3, #0x128]
	bx lr
// clang-format on
#endif
}

// Keeps ahead of the player for a moment, shaking before it goes.
NONMATCH_FUNC void SailJetBirdBob_State_Follow(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    worker->voyageScrollSpeed = -GetStageTaskWorker(worker->player, SailPlayer)->speed;

    fx32 distance = SailJet_GetRoughLength(work->position.x, work->position.z);
    if (distance < FLOAT_TO_FX32(24.0))
        worker->voyageScrollSpeed -= 0x200;
    if (distance > FLOAT_TO_FX32(24.0))
        worker->voyageScrollSpeed += 0x200;

    SailObject_HandleVoyageScroll(work, &work->velocity);

    if (worker->field_128 >= 20)
        SailObject_ShakeScreen(work, worker->field_128);

    if (worker->field_128 > 24)
    {
        SailJetBirdBob_StartLeave(work);
    }
    else
    {
        worker->field_128++;
        SailObject_LookAtPlayer(work);
        SailObject_HandleLookAt(work);
        work->velocity.y = 0;
        SailObject_Oscillate(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r3, =0x00000F5E
	ldr r0, [r4, #0x15c]
	ldr ip, =0x0000065D
	ldr r0, [r0, #0x124]
	mov lr, #0
	ldr r0, [r0, #0x10]
	rsb r0, r0, #0
	str r0, [r4, #0x134]
	ldr r1, [r5, #0x44]
	ldr r2, [r5, #0x4c]
	cmp r1, #0
	rsblt r1, r1, #0
	cmp r2, #0
	rsblt r2, r2, #0
	cmp r1, r2
	ble _0216DB8C
	umull r0, r8, r1, r3
	mla r8, r1, lr, r8
	umull r7, r6, r2, ip
	mov r1, r1, asr #0x1f
	mla r8, r1, r3, r8
	adds r0, r0, #0x800
	adc r3, r8, #0
	adds r1, r7, #0x800
	mov r7, r0, lsr #0xc
	mla r6, r2, lr, r6
	mov r0, r2, asr #0x1f
	mla r6, r0, ip, r6
	adc r0, r6, #0
	mov r1, r1, lsr #0xc
	b _0216DBC4
_0216DB8C:
	umull r0, r8, r2, r3
	mla r8, r2, lr, r8
	umull r7, r6, r1, ip
	mov r2, r2, asr #0x1f
	mla r8, r2, r3, r8
	adds r0, r0, #0x800
	adc r3, r8, #0
	adds r2, r7, #0x800
	mov r7, r0, lsr #0xc
	mla r6, r1, lr, r6
	mov r0, r1, asr #0x1f
	mla r6, r0, ip, r6
	adc r0, r6, #0
	mov r1, r2, lsr #0xc
_0216DBC4:
	orr r7, r7, r3, lsl #20
	orr r1, r1, r0, lsl #20
	add r1, r7, r1
	cmp r1, #0x18000
	ldrlt r0, [r4, #0x134]
	sublt r0, r0, #0x200
	strlt r0, [r4, #0x134]
	cmp r1, #0x18000
	ldrgt r0, [r4, #0x134]
	add r1, r5, #0x98
	addgt r0, r0, #0x200
	strgt r0, [r4, #0x134]
	mov r0, r5
	bl SailObject_HandleVoyageScroll
	ldr r1, [r4, #0x128]
	cmp r1, #0x14
	blt _0216DC10
	mov r0, r5
	bl SailObject_ShakeScreen
_0216DC10:
	ldr r0, [r4, #0x128]
	cmp r0, #0x18
	ble _0216DC28
	mov r0, r5
	bl SailJetBirdBob_StartLeave
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
_0216DC28:
	add r1, r0, #1
	mov r0, r5
	str r1, [r4, #0x128]
	bl SailObject_LookAtPlayer
	mov r0, r5
	bl SailObject_HandleLookAt
	mov r1, #0
	mov r0, r5
	str r1, [r5, #0x9c]
	bl SailObject_Oscillate
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Starts to flee, and measures how far off it is.
NONMATCH_FUNC void SailJetBirdBob_StartLeave(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailJetBirdBob_State_Leave);
    worker->field_128            = 0;
    worker->startEmissionColor.y = SailJet_GetRoughLength(worker->camPos.x - work->position.x, worker->camPos.z - work->position.z);
    worker->startEmissionColor.z = 0;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	ldr r1, [r0, #0x124]
	ldr r3, =SailJetBirdBob_State_Leave
	mov r2, #0
	str r3, [r0, #0xf4]
	str r2, [r1, #0x128]
	ldr r2, [r0, #0x4c]
	ldr r4, [r1, #0x18]
	ldr r3, [r1, #0x10]
	ldr r0, [r0, #0x44]
	sub r2, r4, r2
	subs r0, r3, r0
	rsbmi r0, r0, #0
	cmp r2, #0
	rsblt r2, r2, #0
	cmp r0, r2
	ldr r3, =0x00000F5E
	ldr ip, =0x0000065D
	mov lr, #0
	ble _0216DCEC
	umull r7, r6, r0, r3
	mla r6, r0, lr, r6
	umull r5, r4, r2, ip
	mov r0, r0, asr #0x1f
	mla r6, r0, r3, r6
	adds r7, r7, #0x800
	adc r6, r6, #0
	adds r3, r5, #0x800
	mov r5, r7, lsr #0xc
	mla r4, r2, lr, r4
	mov r0, r2, asr #0x1f
	mla r4, r0, ip, r4
	adc r0, r4, #0
	mov r2, r3, lsr #0xc
	orr r5, r5, r6, lsl #20
	b _0216DD28
_0216DCEC:
	umull r7, r6, r2, r3
	mla r6, r2, lr, r6
	umull r5, r4, r0, ip
	mla r4, r0, lr, r4
	mov r2, r2, asr #0x1f
	mov r0, r0, asr #0x1f
	mla r6, r2, r3, r6
	adds r7, r7, #0x800
	adc r3, r6, #0
	adds r2, r5, #0x800
	mla r4, r0, ip, r4
	mov r5, r7, lsr #0xc
	adc r0, r4, #0
	mov r2, r2, lsr #0xc
	orr r5, r5, r3, lsl #20
_0216DD28:
	orr r2, r2, r0, lsl #20
	add r0, r5, r2
	str r0, [r1, #0x13c]
	mov r0, #0
	str r0, [r1, #0x140]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Flies off where it faces, dropping faster the farther it has gone.
NONMATCH_FUNC void SailJetBirdBob_State_Leave(StageTask *work)
{
#ifdef NON_MATCHING
    OBS_ACTION3D_NN_WORK *obj_3d = work->obj_3d;
    SailObject *worker           = GetStageTaskWorker(work, SailObject);

    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;
    if (voyageManager->angleMove != 0)
    {
        MtxFx33 rotation;
        MTX_RotY33(&rotation, SinFX((s32)(u16)voyageManager->angleMove), CosFX((s32)(u16)voyageManager->angleMove));
        MTX_MultVec33(&work->position, &rotation, &work->position);
        MTX_MultVec33(&worker->camPos, &rotation, &worker->camPos);
    }

    switch (worker->field_128)
    {
        default:
            SailObject_LookAtPlayerY(work);
            if (FX_Div(worker->startEmissionColor.z, worker->startEmissionColor.y) > FLOAT_TO_FX32(0.25))
                worker->field_128 = 1;
            break;

        case 1:
            worker->camPos.y -= 0x100;
            if (FX_Div(worker->startEmissionColor.z, worker->startEmissionColor.y) > FLOAT_TO_FX32(0.5))
                worker->field_128 = 2;
            break;

        case 2:
            worker->camPos.y -= 0x400;
            break;
    }

    SailObject_HandleLookAt(work);
    work->userFlag |= 1;

    VecFx32 forward;
    VEC_Set(&forward, 0, 0, worker->startEmissionColor.x);
    MTX_MultVec33(&forward, &obj_3d->ani.work.rotation, &work->velocity);
    work->velocity.y = -work->velocity.y;

    worker->startEmissionColor.z += SailJet_GetRoughLength(work->velocity.x, work->velocity.z);
    VEC_Add(&worker->camPos, &work->velocity, &worker->camPos);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0x30
	mov r6, r0
	ldr r4, [r6, #0x12c]
	ldr r5, [r6, #0x124]
	bl SailManager__GetWork
	ldr r0, [r0, #0x98]
	ldrsh r0, [r0, #0x38]
	cmp r0, #0
	beq _0216DDCC
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, sp, #0
	bl MTX_RotY33_
	add r0, r6, #0x44
	add r1, sp, #0
	mov r2, r0
	bl MTX_MultVec33
	add r0, r5, #0x10
	add r1, sp, #0
	mov r2, r0
	bl MTX_MultVec33
_0216DDCC:
	ldr r0, [r5, #0x128]
	cmp r0, #1
	beq _0216DE04
	cmp r0, #2
	beq _0216DE2C
	mov r0, r6
	bl SailObject_LookAtPlayerY
	ldr r0, [r5, #0x140]
	ldr r1, [r5, #0x13c]
	bl FX_Div
	cmp r0, #0x400
	movgt r0, #1
	strgt r0, [r5, #0x128]
	b _0216DE38
_0216DE04:
	ldr r0, [r5, #0x14]
	sub r0, r0, #0x100
	str r0, [r5, #0x14]
	ldr r0, [r5, #0x140]
	ldr r1, [r5, #0x13c]
	bl FX_Div
	cmp r0, #0x800
	movgt r0, #2
	strgt r0, [r5, #0x128]
	b _0216DE38
_0216DE2C:
	ldr r0, [r5, #0x14]
	sub r0, r0, #0x400
	str r0, [r5, #0x14]
_0216DE38:
	mov r0, r6
	bl SailObject_HandleLookAt
	ldr r0, [r6, #0x24]
	mov r1, #0
	orr r0, r0, #1
	str r0, [r6, #0x24]
	ldr r2, [r5, #0x138]
	add r0, sp, #0x24
	str r2, [sp, #0x2c]
	str r1, [sp, #0x24]
	str r1, [sp, #0x28]
	add r1, r4, #0x24
	add r2, r6, #0x98
	bl MTX_MultVec33
	ldr r0, [r6, #0x9c]
	ldr r3, =0x00000F5E
	rsb r0, r0, #0
	str r0, [r6, #0x9c]
	ldr r1, [r6, #0x98]
	ldr r2, [r6, #0xa0]
	cmp r1, #0
	rsblt r1, r1, #0
	cmp r2, #0
	rsblt r2, r2, #0
	cmp r1, r2
	ldr r4, =0x0000065D
	mov ip, #0
	ble _0216DEF0
	umull r0, lr, r1, r3
	mla lr, r1, ip, lr
	umull r8, r7, r2, r4
	mov r1, r1, asr #0x1f
	mla lr, r1, r3, lr
	adds r0, r0, #0x800
	adc r3, lr, #0
	adds r1, r8, #0x800
	mov r8, r0, lsr #0xc
	mla r7, r2, ip, r7
	mov r0, r2, asr #0x1f
	mla r7, r0, r4, r7
	adc r0, r7, #0
	mov r1, r1, lsr #0xc
	orr r8, r8, r3, lsl #20
	orr r1, r1, r0, lsl #20
	add r2, r8, r1
	b _0216DF34
_0216DEF0:
	umull r0, r8, r2, r3
	mla r8, r2, ip, r8
	umull r7, lr, r1, r4
	mov r2, r2, asr #0x1f
	mla r8, r2, r3, r8
	adds r0, r0, #0x800
	adc r3, r8, #0
	adds r2, r7, #0x800
	mov r7, r0, lsr #0xc
	mla lr, r1, ip, lr
	mov r0, r1, asr #0x1f
	mla lr, r0, r4, lr
	adc r0, lr, #0
	mov r1, r2, lsr #0xc
	orr r7, r7, r3, lsl #20
	orr r1, r1, r0, lsl #20
	add r2, r7, r1
_0216DF34:
	ldr r1, [r5, #0x140]
	add r0, r5, #0x10
	add r3, r1, r2
	add r1, r6, #0x98
	mov r2, r0
	str r3, [r5, #0x140]
	bl VEC_Add
	add sp, sp, #0x30
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Sets the shark swimming across the course.
NONMATCH_FUNC void SailJetShark_SetupSwimming(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    worker->voyageScrollSpeed = worker->startEmissionColor.y;
    worker->voyageScrollSpeed = MultiplyFX(worker->voyageScrollSpeed, CosFX((s32)(u16)worker->startEmissionColor.x));

    SetTaskState(work, SailJetShark_State_Swimming);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r2, [r0, #0x124]
	ldr lr, =FX_SinCosTable_
	ldr r1, [r2, #0x13c]
	ldr ip, =SailJetShark_State_Swimming
	str r1, [r2, #0x134]
	ldr r3, [r2, #0x138]
	mov r3, r3, lsl #0x10
	mov r3, r3, lsr #0x10
	mov r3, r3, lsl #0x10
	mov r3, r3, lsr #0x10
	mov r3, r3, asr #4
	mov r3, r3, lsl #1
	add r3, r3, #1
	mov r3, r3, lsl #1
	ldrsh r3, [lr, r3]
	smull lr, r3, r1, r3
	adds lr, lr, #0x800
	adc r1, r3, #0
	mov r3, lr, lsr #0xc
	orr r3, r3, r1, lsl #20
	str r3, [r2, #0x134]
	str ip, [r0, #0xf4]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Swims across, at its own angle to the course.
NONMATCH_FUNC void SailJetShark_State_Swimming(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SailObject_HandleVoyageScroll(work, &work->velocity);

    u16 angle = worker->objectAngle + worker->startEmissionColor.x;
    if (worker->startEmissionColor.x != 0)
    {
        MtxFx33 rotation;
        MTX_RotY33(&rotation, SinFX((s32)(u16)worker->startEmissionColor.x), CosFX((s32)(u16)worker->startEmissionColor.x));
        MTX_MultVec33(&work->velocity, &rotation, &work->velocity);
    }

    work->velocity.y = 0;
    SailObject_Oscillate(work);
    work->dir.y = angle;
    SailObject_ApplyRotation(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x24
	mov r5, r0
	ldr r4, [r5, #0x124]
	add r1, r5, #0x98
	bl SailObject_HandleVoyageScroll
	add r0, r4, #0x100
	ldr r1, [r4, #0x138]
	ldrh r0, [r0, #0x6e]
	cmp r1, #0
	add r0, r0, r1
	mov r0, r0, lsl #0x10
	mov r4, r0, lsr #0x10
	beq _0216E04C
	mov r0, r1, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, sp, #0
	bl MTX_RotY33_
	add r0, r5, #0x98
	add r1, sp, #0
	mov r2, r0
	bl MTX_MultVec33
_0216E04C:
	mov r1, #0
	mov r0, r5
	str r1, [r5, #0x9c]
	bl SailObject_Oscillate
	mov r0, r5
	strh r4, [r5, #0x32]
	bl SailObject_ApplyRotation
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Hides the shark under the water, frozen and untouchable.
NONMATCH_FUNC void SailJetShark_SetupAmbush(StageTask *work)
{
#ifdef NON_MATCHING
    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW | DISPLAY_FLAG_DISABLE_UPDATE;
    work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION | STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    work->position.y = 0x400;
    SetTaskState(work, SailJetShark_State_Wait);
#else
    // clang-format off
	ldr r1, [r0, #0x20]
	mov r2, #0x400
	orr r1, r1, #0x20
	orr r1, r1, #0x1000
	str r1, [r0, #0x20]
	ldr r3, [r0, #0x18]
	ldr r1, =SailJetShark_State_Wait
	orr r3, r3, #0x12
	str r3, [r0, #0x18]
	str r2, [r0, #0x48]
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Waits until the course has taken the player past it.
NONMATCH_FUNC void SailJetShark_State_Wait(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    u16 heading = SailManager__GetWork()->voyageManager->angle;

    VecFx32 forward;
    VEC_Set(&forward, MultiplyFX(SinFX((s32)heading), -FLOAT_TO_FX32(1.0)), 0, -MultiplyFX(CosFX((s32)heading), FLOAT_TO_FX32(1.0)));

    work->dir.y = worker->objectAngle + FLOAT_DEG_TO_IDX(180.0);
    SailObject_ApplyRotation(work);

    if (VEC_DotProduct(&forward, &work->position) < -FLOAT_TO_FX32(3.0))
        SailJetShark_StartRush(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r0, [r0, #0x98]
	mvn ip, #0
	ldrh r1, [r0, #0x34]
	ldr lr, =FX_SinCosTable_
	mov r0, #0
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	ldrsh r6, [lr, r1]
	mov r3, ip, lsl #0xc
	add r2, r2, #1
	umull r7, r1, r6, r3
	mla r1, r6, ip, r1
	mov ip, r6, asr #0x1f
	mov r2, r2, lsl #1
	ldrsh lr, [lr, r2]
	mla r1, ip, r3, r1
	adds r2, r7, #0x800
	mov r3, lr, asr #0x1f
	mov ip, r3, lsl #0xc
	str r0, [sp, #4]
	mov r3, #0x800
	adc r1, r1, #0
	mov r6, r2, lsr #0xc
	adds r3, r3, lr, lsl #12
	orr r6, r6, r1, lsl #20
	orr ip, ip, lr, lsr #20
	adc r1, ip, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	rsb r1, r2, #0
	str r6, [sp]
	add r0, r4, #0x100
	str r1, [sp, #8]
	ldrh r1, [r0, #0x6e]
	mov r0, r5
	add r1, r1, #0x8000
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	add r0, sp, #0
	add r1, r5, #0x44
	bl VEC_DotProduct
	mov r1, #0x3000
	rsb r1, r1, #0
	cmp r0, r1
	addge sp, sp, #0xc
	ldmgeia sp!, {r4, r5, r6, r7, pc}
	mov r0, r5
	bl SailJetShark_StartRush
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Shows the shark and sends it past the player, to one side or the other.
NONMATCH_FUNC void SailJetShark_StartRush(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_UPDATE;
    SetTaskState(work, SailJetShark_State_Rush);
    work->userTimer = 0;

    worker->startEmissionColor.z = 0x8000;
    if ((mtMathRand() & 1) != 0)
        worker->startEmissionColor.z = -worker->startEmissionColor.z;

    worker->startEmissionColor.y  = 0x1DC0;
    worker->targetEmissionColor.x = 0;
#else
    // clang-format off
	ldr r2, [r0, #0x20]
	ldr r1, [r0, #0x124]
	bic r2, r2, #0x20
	str r2, [r0, #0x20]
	bic r3, r2, #0x1000
	str r3, [r0, #0x20]
	ldr r2, =SailJetShark_State_Rush
	ldr r3, =_mt_math_rand
	str r2, [r0, #0xf4]
	mov r2, #0
	str r2, [r0, #0x2c]
	mov r0, #0x8000
	str r0, [r1, #0x140]
	ldr ip, [r3]
	ldr r0, =0x00196225
	ldr r2, =0x3C6EF35F
	mla r2, ip, r0, r2
	mov r0, r2, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r2, [r3]
	tst r0, #1
	ldrne r0, [r1, #0x140]
	rsbne r0, r0, #0
	strne r0, [r1, #0x140]
	mov r0, #0x1dc0
	str r0, [r1, #0x13c]
	mov r0, #0
	str r0, [r1, #0x144]
	bx lr
// clang-format on
#endif
}

// Runs ahead of the player, then dives as it slows down.
NONMATCH_FUNC void SailJetShark_State_Rush(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    worker->voyageScrollSpeed = -GetStageTaskWorker(worker->player, SailPlayer)->speed;
    worker->voyageScrollSpeed -= worker->startEmissionColor.y;
    SailObject_HandleVoyageScroll(work, &work->velocity);

    fx32 surface     = GetSailSeaSurfacePosition(&work->position);
    work->position.y = worker->targetEmissionColor.x + (surface + 0x400);
    work->dir.y      = worker->objectAngle + worker->startEmissionColor.z;
    SailObject_ApplyRotation(work);

    work->userTimer++;
    if (work->userTimer > 6)
    {
        worker->targetEmissionColor.x = ObjSpdUpSet(worker->targetEmissionColor.x, 0x80, 0x800);
        worker->startEmissionColor.y  = ObjSpdDownSet(worker->startEmissionColor.y, 0x2C0);

        if (worker->startEmissionColor.y == 0)
        {
            StageTask *splash = EffectSailWaterSplash2__Create(work);
            splash->userFlag |= 1;
            splash->scale.x = SAILJET_SPLASH_SCALE;
            splash->scale.y = FLOAT_TO_FX32(1.0);
            splash->scale.z = SAILJET_SPLASH_SCALE;
            SailJetShark_StartSurface(work);
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	add r1, r5, #0x98
	ldr r2, [r4, #0x15c]
	ldr r2, [r2, #0x124]
	ldr r2, [r2, #0x10]
	rsb r3, r2, #0
	str r3, [r4, #0x134]
	ldr r2, [r4, #0x13c]
	sub r2, r3, r2
	str r2, [r4, #0x134]
	bl SailObject_HandleVoyageScroll
	add r0, r5, #0x44
	bl GetSailSeaSurfacePosition
	add r1, r0, #0x400
	ldr r2, [r4, #0x144]
	add r0, r4, #0x100
	add r1, r2, r1
	str r1, [r5, #0x48]
	ldrh r2, [r0, #0x6e]
	ldr r1, [r4, #0x140]
	mov r0, r5
	add r1, r2, r1
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	ldr r0, [r5, #0x2c]
	add r0, r0, #1
	str r0, [r5, #0x2c]
	cmp r0, #6
	ldmleia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x144]
	mov r1, #0x80
	mov r2, #0x800
	bl ObjSpdUpSet
	str r0, [r4, #0x144]
	ldr r0, [r4, #0x13c]
	mov r1, #0x2c0
	bl ObjSpdDownSet
	str r0, [r4, #0x13c]
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl EffectSailWaterSplash2__Create
	ldr r1, [r0, #0x24]
	mov r2, #0x800
	orr r1, r1, #1
	str r1, [r0, #0x24]
	str r2, [r0, #0x38]
	mov r1, #0x1000
	str r1, [r0, #0x3c]
	str r2, [r0, #0x40]
	mov r0, r5
	bl SailJetShark_StartSurface
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts the pause under the water.
NONMATCH_FUNC void SailJetShark_StartSurface(StageTask *work)
{
#ifdef NON_MATCHING
    work->flag &= ~STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    work->userTimer = 0;
    SetTaskState(work, SailJetShark_State_Surface);
#else
    // clang-format off
	ldr r1, [r0, #0x18]
	mov r2, #0
	bic r1, r1, #0x10
	orr r1, r1, #2
	str r1, [r0, #0x18]
	ldr r1, =SailJetShark_State_Surface
	str r2, [r0, #0x2c]
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Sinks a little deeper before the leap.
NONMATCH_FUNC void SailJetShark_State_Surface(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    worker->voyageScrollSpeed = -GetStageTaskWorker(worker->player, SailPlayer)->speed;
    SailObject_HandleVoyageScroll(work, &work->velocity);

    worker->targetEmissionColor.x = ObjSpdUpSet(worker->targetEmissionColor.x, 0x80, 0x800);

    fx32 surface     = GetSailSeaSurfacePosition(&work->position);
    work->position.y = worker->targetEmissionColor.x + (surface + 0x400);
    work->dir.y      = worker->objectAngle + worker->startEmissionColor.z;
    SailObject_ApplyRotation(work);

    work->userTimer++;
    if (work->userTimer > 6)
        SailJetShark_StartLeap(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	add r1, r5, #0x98
	ldr r2, [r4, #0x15c]
	ldr r2, [r2, #0x124]
	ldr r2, [r2, #0x10]
	rsb r2, r2, #0
	str r2, [r4, #0x134]
	bl SailObject_HandleVoyageScroll
	ldr r0, [r4, #0x144]
	mov r1, #0x80
	mov r2, #0x800
	bl ObjSpdUpSet
	str r0, [r4, #0x144]
	add r0, r5, #0x44
	bl GetSailSeaSurfacePosition
	add r1, r0, #0x400
	ldr r2, [r4, #0x144]
	add r0, r4, #0x100
	add r1, r2, r1
	str r1, [r5, #0x48]
	ldrh r2, [r0, #0x6e]
	ldr r1, [r4, #0x140]
	mov r0, r5
	add r1, r2, r1
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	ldr r0, [r5, #0x2c]
	add r0, r0, #1
	str r0, [r5, #0x2c]
	cmp r0, #6
	ldmleia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl SailJetShark_StartLeap
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Leaps out of the water at the player.
NONMATCH_FUNC void SailJetShark_StartLeap(StageTask *work)
{
#ifdef NON_MATCHING
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 1, NULL);
    SailObject_SetAnimSpeed(work, FLOAT_TO_FX32(2.0));
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    work->moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    work->gravityStrength  = 0x30;
    work->terminalVelocity = 0xF00;
    work->userTimer        = 0;
    SetTaskState(work, SailJetShark_State_Leap);
    work->velocity.y = -0x3E0;
    work->userFlag |= 1;

    SailObject_LookAtPlayer(work);
    work->userTimer = -0xA000;
    work->userWork  = 0;

    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x11, &work->position);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	ldr r0, [r4, #0x12c]
	mov r1, #0
	str r1, [sp]
	ldr r2, [r0, #0x148]
	mov r3, #1
	bl AnimatorMDL__SetAnimation
	mov r0, r4
	mov r1, #0x2000
	bl SailObject_SetAnimSpeed
	ldr r0, [r4, #0x20]
	mov r1, #0
	orr r0, r0, #4
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x18]
	mov r2, #0x30
	bic r0, r0, #2
	str r0, [r4, #0x18]
	ldr r3, [r4, #0x1c]
	mov r0, #0xf00
	orr r3, r3, #0x80
	str r3, [r4, #0x1c]
	str r2, [r4, #0xd8]
	str r0, [r4, #0xdc]
	ldr r0, =SailJetShark_State_Leap
	str r1, [r4, #0x2c]
	str r0, [r4, #0xf4]
	sub r0, r1, #0x3e0
	str r0, [r4, #0x9c]
	ldr r1, [r4, #0x24]
	mov r0, r4
	orr r1, r1, #1
	str r1, [r4, #0x24]
	bl SailObject_LookAtPlayer
	mov r0, #0xa000
	rsb r0, r0, #0
	str r0, [r4, #0x2c]
	mov r0, #0
	str r0, [r4, #0x28]
	ldr r0, [r4, #0x138]
	add r2, r4, #0x44
	mov r1, #0x11
	bl SailAudio__PlaySpatialSequence
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Arcs through the air, and splashes on the way back in.
NONMATCH_FUNC void SailJetShark_State_Leap(StageTask *work)
{
#ifdef NON_MATCHING
    OBS_ACTION3D_NN_WORK *obj_3d = work->obj_3d;
    SailObject *worker           = GetStageTaskWorker(work, SailObject);

    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;
    if (voyageManager->angleMove != 0)
    {
        MtxFx33 rotation;
        MTX_RotY33(&rotation, SinFX((s32)(u16)voyageManager->angleMove), CosFX((s32)(u16)voyageManager->angleMove));
        MTX_MultVec33(&work->position, &rotation, &work->position);
        MTX_MultVec33(&worker->camPos, &rotation, &worker->camPos);
    }

    // the look is aimed a little off the point it swims to, which then goes back
    VecFx32 point = worker->camPos;
    worker->camPos.y += work->userTimer;
    SailObject_HandleLookAt(work);
    worker->camPos = point;

    work->userTimer = ObjSpdUpSet(work->userTimer, 0x800, 0x8000);

    VEC_Set(&point, 0, 0, 0x9D0);
    MTX_MultVec33(&point, &obj_3d->ani.work.rotation, &point);
    work->velocity.x = point.x;
    work->velocity.z = point.z;
    VEC_Add(&worker->camPos, &work->velocity, &worker->camPos);

    if (work->userWork == 0 && work->velocity.y > 0 && work->position.y > -0x800)
    {
        StageTask *splash = EffectSailWaterSplash2__Create(work);
        splash->userFlag |= 1;
        splash->scale.x = SAILJET_SPLASH_SCALE;
        splash->scale.y = FLOAT_TO_FX32(1.0);
        splash->scale.z = SAILJET_SPLASH_SCALE;
        work->userWork  = 1;

        SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 9, &work->position);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #0x30
	mov r6, r0
	ldr r4, [r6, #0x12c]
	ldr r5, [r6, #0x124]
	bl SailManager__GetWork
	ldr r0, [r0, #0x98]
	ldrsh r0, [r0, #0x38]
	cmp r0, #0
	beq _0216E4E8
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, sp, #0xc
	bl MTX_RotY33_
	add r0, r6, #0x44
	add r1, sp, #0xc
	mov r2, r0
	bl MTX_MultVec33
	add r0, r5, #0x10
	add r1, sp, #0xc
	mov r2, r0
	bl MTX_MultVec33
_0216E4E8:
	add r0, r5, #0x10
	add r3, sp, #0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r2, [r5, #0x14]
	ldr r1, [r6, #0x2c]
	mov r0, r6
	add r1, r2, r1
	str r1, [r5, #0x14]
	bl SailObject_HandleLookAt
	add r0, sp, #0
	add r3, r5, #0x10
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r6, #0x2c]
	mov r1, #0x800
	mov r2, #0x8000
	bl ObjSpdUpSet
	str r0, [r6, #0x2c]
	mov r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	mov r0, #0x9d0
	str r0, [sp, #8]
	add r0, sp, #0
	add r1, r4, #0x24
	mov r2, r0
	bl MTX_MultVec33
	ldr r1, [sp]
	add r0, r5, #0x10
	str r1, [r6, #0x98]
	ldr r3, [sp, #8]
	mov r2, r0
	add r1, r6, #0x98
	str r3, [r6, #0xa0]
	bl VEC_Add
	ldr r0, [r6, #0x28]
	cmp r0, #0
	addne sp, sp, #0x30
	ldmneia sp!, {r4, r5, r6, pc}
	ldr r0, [r6, #0x9c]
	cmp r0, #0
	addle sp, sp, #0x30
	ldmleia sp!, {r4, r5, r6, pc}
	mov r0, #0x800
	ldr r1, [r6, #0x48]
	rsb r0, r0, #0
	cmp r1, r0
	addle sp, sp, #0x30
	ldmleia sp!, {r4, r5, r6, pc}
	mov r0, r6
	bl EffectSailWaterSplash2__Create
	ldr r1, [r0, #0x24]
	mov r2, #0x800
	orr r1, r1, #1
	str r1, [r0, #0x24]
	str r2, [r0, #0x38]
	mov r1, #0x1000
	str r1, [r0, #0x3c]
	str r2, [r0, #0x40]
	mov r0, #1
	str r0, [r6, #0x28]
	ldr r0, [r6, #0x138]
	add r2, r6, #0x44
	mov r1, #9
	bl SailAudio__PlaySpatialSequence
	add sp, sp, #0x30
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Keeps the sign's width for its state.
NONMATCH_FUNC void EffectSailTrick3_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, EffectSailTrick3_State);
    work->userWork = work->scale.x;
#else
    // clang-format off
	ldr r1, =EffectSailTrick3_State
	str r1, [r0, #0xf4]
	ldr r1, [r0, #0x38]
	str r1, [r0, #0x28]
	bx lr
// clang-format on
#endif
}

// Ends the sign once its ramp has been used.
NONMATCH_FUNC void EffectSailTrick3_State(StageTask *work)
{
#ifdef NON_MATCHING
    if ((work->parentObj->flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) != 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;

    SailObject_Oscillate(work);
#else
    // clang-format off
	ldr r1, [r0, #0x11c]
	ldr ip, =SailObject_Oscillate
	ldr r1, [r1, #0x18]
	tst r1, #2
	ldrne r1, [r0, #0x18]
	orrne r1, r1, #4
	strne r1, [r0, #0x18]
	bx ip
// clang-format on
#endif
}
