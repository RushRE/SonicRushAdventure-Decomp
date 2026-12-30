#include <sail/sailEffects.h>
#include <sail/sailManager.h>
#include <sail/sailPlayer.h>
#include <sail/sailVoyageManager.h>
#include <sail/sailEventManager.h>
#include <sail/sailAudio.h>
#include <game/math/mtMath.h>
#include <game/math/vecMath.h>
#include <game/object/objAction.h>
#include <game/object/objData.h>
#include <game/object/objRect.h>
#include <game/object/objectManager.h>
#include <game/object/obj.h>
#include <game/graphics/swapBuffer3D.h>
#include <seaMap/seaMapCommon.h>

// --------------------
// CONSTANTS
// --------------------

#define SAILEFFECT_TASK_PRIORITY   0x1010
#define SAILEFFECT_MARK_PRIORITY   0xFF6
#define SAILEFFECT_SPEEDLINE_COUNT 64

// --------------------
// STRUCTS
// --------------------

typedef struct SailSmokeSpread_
{
    StageTask *parent;
    u16 timer;
} SailSmokeSpread;

typedef struct SailSmokeTrail_
{
    StageTask *parent;
    VecFx32 offset; // from the smoke to the object
    u16 timer;
} SailSmokeTrail;

typedef struct SailSpeedLines_
{
    s16 timer;
    StageTask *player;
    u8 unused[0x18];
    u8 age[SAILEFFECT_SPEEDLINE_COUNT]; // 0 while the line is not there
    s16 x[SAILEFFECT_SPEEDLINE_COUNT];
    s16 y[SAILEFFECT_SPEEDLINE_COUNT];
} SailSpeedLines;

// --------------------
// PROTOTYPES
// --------------------

static void SailExplosionHazard_State(StageTask *work);
static void SailPlayerWeaponFlame_State(StageTask *work);
static void SailPlayerWeaponBullet_State(StageTask *work);
static void SailPlayerWeaponTorpedo_State(StageTask *work);
static void SailPlayerWeaponShell_State(StageTask *work);
static void SailTrick2_State(StageTask *work);
static void SailTrick4_State(StageTask *work);
static void SailWaterSplash2_State(StageTask *work);
static void SailTrickMark_State(StageTask *work);
static void SailBoost_State(StageTask *work);
static void SailCircle_State(StageTask *work);
static void EffectUnknown2161638__Main(void);
static void EffectUnknown21615C8__Main(void);
static void EffectUnknown21614E4__Main(void);
static void EffectUnknown2161544__Main(void);
static void SailWaterSpray_State(StageTask *work);
static void SailSubmarineWater_State(StageTask *work);
static void SailSubmarineWater2_State(StageTask *work);
static void SailEffectSprite_State_Anim(StageTask *work);
static void SailEffectSprite_State_Lit(StageTask *work);
static void SailFlash2_State(StageTask *work);
static void SailBazooka_State(StageTask *work);
static void SailBullet2_State(StageTask *work);
static void SailWater09_State(StageTask *work);

// --------------------
// FUNCTIONS
// --------------------

// Makes the water thrown up ahead of the ship.
NONMATCH_FUNC StageTask *EffectSailWaterSprayFront__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjAction3dNNModelLoad(work, NULL, "sb_water00.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_3), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_water00.nsbca", GetObjectDataWork(OBJDATAWORK_4), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_water00.nsbtp", GetObjectDataWork(OBJDATAWORK_5), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
    OBS_ACTION3D_NN_WORK *obj3d = work->obj_3d; // read once: the call below is not given a second look at it
    NNSG3dResTex *texture = NNS_G3dGetTex(obj3d->resources[B3D_RESOURCE_MODEL]);
    AnimatorMDL__SetAnimation(&obj3d->ani, B3D_ANIM_PAT_ANIM, obj3d->resources[B3D_RESOURCE_PAT_ANIM], 0, texture);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    SailObject_InitCommon(work);
    SetTaskState(work, SailWaterSpray_State);
    StageTask__SetParent(work, parent, 0);

    SailPlayer *player = GetStageTaskWorker(parent, SailPlayer);
    switch (player->shipType)
    {
        case SHIP_JET:
        case SHIP_HOVER:
            work->parentOffset.y = -0x400;
            work->parentOffset.z = 0x1800;
            work->userTimer = 0x400;
            break;

        case SHIP_BOAT:
            work->parentOffset.y = -0x400;
            work->parentOffset.z = 0x9C00;
            work->userTimer = 0x400;
            break;
    }

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #3
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	str r6, [sp]
	str r0, [sp, #4]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbWater00Nsbmd_0
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #4
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbWater00Nsbca
	bl ObjAction3dNNMotionLoad
	mov r0, #5
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbWater00Nsbtp
	bl ObjAction3dNNMotionLoad
	ldr r0, [r4, #0x12c]
	mov r1, #0
	str r1, [sp]
	ldr r2, [r0, #0x148]
	mov r3, r1
	bl AnimatorMDL__SetAnimation
	ldr r6, [r4, #0x12c]
	ldr r0, [r6, #0x144]
	bl NNS_G3dGetTex
	str r0, [sp]
	mov r0, r6
	ldr r2, [r6, #0x150]
	mov r1, #2
	mov r3, #0
	bl AnimatorMDL__SetAnimation
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #4
	str r1, [r4, #0x20]
	bl SailObject_InitCommon
	ldr r1, =SailWaterSpray_State
	mov r0, r4
	str r1, [r4, #0xf4]
	mov r1, r5
	mov r2, #0
	bl StageTask__SetParent
	ldr r0, [r5, #0x124]
	ldrh r0, [r0, #0]
	cmp r0, #0
	beq _021608F0
	cmp r0, #1
	beq _02160910
	cmp r0, #2
	bne _0216092C
_021608F0:
	mov r0, #0x400
	rsb r0, r0, #0
	str r0, [r4, #0x6c]
	mov r0, #0x1800
	str r0, [r4, #0x70]
	mov r0, #0x400
	str r0, [r4, #0x2c]
	b _0216092C
_02160910:
	mov r0, #0x400
	rsb r0, r0, #0
	str r0, [r4, #0x6c]
	mov r0, #0x9c00
	str r0, [r4, #0x70]
	mov r0, #0x400
	str r0, [r4, #0x2c]
_0216092C:
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the wake left behind the ship.
NONMATCH_FUNC StageTask *EffectSailWaterSprayBack__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjAction3dNNModelLoad(work, NULL, "sb_water01.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_6), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_water01.nsbca", GetObjectDataWork(OBJDATAWORK_7), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_water01.nsbta", GetObjectDataWork(OBJDATAWORK_8), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_TEX_ANIM, work->obj_3d->resources[B3D_RESOURCE_TEX_ANIM], 0, NULL);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    SailObject_InitCommon(work);
    SetTaskState(work, SailWaterSpray_State);
    StageTask__SetParent(work, parent, 0);

    SailPlayer *player = GetStageTaskWorker(parent, SailPlayer);
    switch (player->shipType)
    {
        case SHIP_JET:
        case SHIP_HOVER:
            work->parentOffset.y = -0x400;
            work->parentOffset.z = -0x1000;
            work->userTimer = 0x400;
            work->scale.x = work->scale.y = work->scale.z = 0x400;
            break;

        case SHIP_BOAT:
            work->parentOffset.x = -0x3A00;
            work->parentOffset.y = -0x400;
            work->parentOffset.z = -0x9600;
            work->userTimer = 0x400;
            work->scale.x = work->scale.y = work->scale.z = 0x400;
            break;
    }

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #6
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	str r6, [sp]
	str r0, [sp, #4]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbWater01Nsbmd_0
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #7
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbWater01Nsbca
	bl ObjAction3dNNMotionLoad
	mov r0, #8
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbWater01Nsbta
	bl ObjAction3dNNMotionLoad
	ldr r0, [r4, #0x12c]
	mov r1, #0
	str r1, [sp]
	ldr r2, [r0, #0x148]
	mov r3, r1
	bl AnimatorMDL__SetAnimation
	ldr r0, [r4, #0x12c]
	mov r3, #0
	str r3, [sp]
	mov r1, #3
	ldr r2, [r0, #0x154]
	bl AnimatorMDL__SetAnimation
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #4
	str r1, [r4, #0x20]
	bl SailObject_InitCommon
	ldr r1, =SailWaterSpray_State
	mov r0, r4
	str r1, [r4, #0xf4]
	mov r1, r5
	mov r2, #0
	bl StageTask__SetParent
	ldr r0, [r5, #0x124]
	ldrh r0, [r0, #0]
	cmp r0, #0
	beq _02160A68
	cmp r0, #1
	beq _02160A94
	cmp r0, #2
	bne _02160AC4
_02160A68:
	mov r0, #0x400
	rsb r0, r0, #0
	str r0, [r4, #0x6c]
	sub r0, r0, #0xc00
	str r0, [r4, #0x70]
	mov r0, #0x400
	str r0, [r4, #0x2c]
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	b _02160AC4
_02160A94:
	mov r1, #0x3a00
	rsb r1, r1, #0
	str r1, [r4, #0x68]
	add r0, r1, #0x3600
	str r0, [r4, #0x6c]
	sub r0, r1, #0x5c00
	str r0, [r4, #0x70]
	mov r0, #0x400
	str r0, [r4, #0x2c]
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
_02160AC4:
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the bubbles trailing the submarine.
NONMATCH_FUNC StageTask *EffectSailSubmarineWater__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjAction3dNNModelLoad(work, NULL, "sb_sub_water.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_6), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_sub_water.nsbca", GetObjectDataWork(OBJDATAWORK_7), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_sub_water.nsbta", GetObjectDataWork(OBJDATAWORK_8), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_TEX_ANIM, work->obj_3d->resources[B3D_RESOURCE_TEX_ANIM], 0, NULL);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    SailObject_InitCommon(work);
    SetTaskState(work, SailSubmarineWater_State);
    StageTask__SetParent(work, parent, 0);

    SailPlayer *player = GetStageTaskWorker(parent, SailPlayer);
    if (player->shipType == SHIP_SUBMARINE)
    {
        work->parentOffset.x = -0x1400;
        work->parentOffset.y = 0x2E00;
        work->parentOffset.z = -0x9200;
        work->scale.x = work->scale.y = work->scale.z = 0x500;
    }

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #6
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	str r6, [sp]
	str r0, [sp, #4]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbSubWaterNsbm_0
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #7
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbSubWaterNsbc
	bl ObjAction3dNNMotionLoad
	mov r0, #8
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbSubWaterNsbt
	bl ObjAction3dNNMotionLoad
	ldr r0, [r4, #0x12c]
	mov r1, #0
	str r1, [sp]
	ldr r2, [r0, #0x148]
	mov r3, r1
	bl AnimatorMDL__SetAnimation
	ldr r0, [r4, #0x12c]
	mov r3, #0
	str r3, [sp]
	mov r1, #3
	ldr r2, [r0, #0x154]
	bl AnimatorMDL__SetAnimation
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #4
	str r1, [r4, #0x20]
	bl SailObject_InitCommon
	ldr r1, =SailSubmarineWater_State
	mov r0, r4
	str r1, [r4, #0xf4]
	mov r1, r5
	mov r2, #0
	bl StageTask__SetParent
	ldr r0, [r5, #0x124]
	ldrh r0, [r0, #0]
	cmp r0, #3
	bne _02160C1C
	mov r1, #0x1400
	rsb r1, r1, #0
	mov r0, #0x2e00
	str r1, [r4, #0x68]
	str r0, [r4, #0x6c]
	sub r0, r0, #0xc000
	str r0, [r4, #0x70]
	mov r0, #0x500
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
_02160C1C:
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the bubbles trailing a torpedo, turned as its model is.
NONMATCH_FUNC StageTask *EffectSailSubmarineWater2__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjAction3dNNModelLoad(work, NULL, "sb_sub_water.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_6), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_sub_water.nsbca", GetObjectDataWork(OBJDATAWORK_7), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_sub_water.nsbta", GetObjectDataWork(OBJDATAWORK_8), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_TEX_ANIM, work->obj_3d->resources[B3D_RESOURCE_TEX_ANIM], 0, NULL);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    SailObject_InitCommon(work);
    SetTaskState(work, SailSubmarineWater2_State);
    StageTask__SetParent(work, parent, 0);
    work->obj_3d->ani.work.rotation = parent->obj_3d->ani.work.rotation;
    work->parentOffset.x = 0;
    work->parentOffset.y = 0;
    work->parentOffset.z = 0;
    work->scale.x = 0x400;
    work->scale.y = 0x400;
    work->scale.z = 0x800;

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #6
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	str r6, [sp]
	str r0, [sp, #4]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbSubWaterNsbm_0
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #7
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbSubWaterNsbc
	bl ObjAction3dNNMotionLoad
	mov r0, #8
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbSubWaterNsbt
	bl ObjAction3dNNMotionLoad
	ldr r0, [r4, #0x12c]
	mov r1, #0
	str r1, [sp]
	ldr r2, [r0, #0x148]
	mov r3, r1
	bl AnimatorMDL__SetAnimation
	ldr r0, [r4, #0x12c]
	mov r3, #0
	str r3, [sp]
	mov r1, #3
	ldr r2, [r0, #0x154]
	bl AnimatorMDL__SetAnimation
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #4
	str r1, [r4, #0x20]
	bl SailObject_InitCommon
	ldr r1, =SailSubmarineWater2_State
	mov r0, r4
	str r1, [r4, #0xf4]
	mov r1, r5
	mov r2, #0
	bl StageTask__SetParent
	ldr r1, [r4, #0x12c]
	ldr r0, [r5, #0x12c]
	add r5, r1, #0x24
	add ip, r0, #0x24
	ldmia ip!, {r0, r1, r2, r3}
	stmia r5!, {r0, r1, r2, r3}
	ldmia ip!, {r0, r1, r2, r3}
	stmia r5!, {r0, r1, r2, r3}
	ldr r1, [ip]
	mov r0, #0
	str r1, [r5]
	str r0, [r4, #0x68]
	str r0, [r4, #0x6c]
	str r0, [r4, #0x70]
	mov r0, #0x400
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	mov r1, #0x800
	mov r0, r4
	str r1, [r4, #0x40]
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes a small splash.
NONMATCH_FUNC StageTask *EffectSailWaterSplash__Create(const VecFx32 *position)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_water.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_12), SailManager__GetArchive());
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_33;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SailObject_InitCommon(work);
    SetTaskState(work, SailEffectSprite_State_Anim);
    work->scale.x = work->scale.y = work->scale.z = 0x40;
    work->position = *position;

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0xc
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbWaterBac
	stmia sp, {r3, r6}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	ldr r0, [r4, #0x134]
	mov r1, #0x1d
	strb r1, [r0, #0xa]
	ldr r1, [r4, #0x134]
	mov r2, #7
	mov r0, r4
	strb r2, [r1, #0xb]
	bl SailObject_InitCommon
	ldr r1, =SailEffectSprite_State_Anim
	mov r0, #0x40
	str r1, [r4, #0xf4]
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	add r3, r4, #0x44
	ldmia r5, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the flash of a hit.
NONMATCH_FUNC StageTask *EffectSailHit__Create(const VecFx32 *position)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_hit.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_25), SailManager__GetArchive());
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_43;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SailObject_InitCommon(work);
    work->position = *position;
    work->userFlag |= 1;
    SetTaskState(work, SailEffectSprite_State_Anim);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x19
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbHitBac
	stmia sp, {r3, r6}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	ldr r0, [r4, #0x134]
	mov r1, #0x1c
	strb r1, [r0, #0xa]
	ldr r1, [r4, #0x134]
	mov r2, #7
	mov r0, r4
	strb r2, [r1, #0xb]
	bl SailObject_InitCommon
	add ip, r4, #0x44
	ldmia r5, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	ldr r3, =SailEffectSprite_State_Anim
	mov r0, r4
	str r3, [r4, #0xf4]
	ldr r1, [r4, #0x24]
	orr r1, r1, #1
	str r1, [r4, #0x24]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the flash of a blocked hit.
NONMATCH_FUNC StageTask *EffectSailGuard__Create(const VecFx32 *position)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_guard.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_26), SailManager__GetArchive());
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_43;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SailObject_InitCommon(work);
    work->position = *position;
    SetTaskState(work, SailEffectSprite_State_Anim);
    work->userFlag |= 1;
    work->scale.x = work->scale.y = work->scale.z = MultiplyFX(work->scale.x, FLOAT_TO_FX32(2.0));

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x1a
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbGuardBac
	stmia sp, {r3, r6}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	ldr r0, [r4, #0x134]
	mov r1, #0x1c
	strb r1, [r0, #0xa]
	ldr r1, [r4, #0x134]
	mov r2, #7
	mov r0, r4
	strb r2, [r1, #0xb]
	bl SailObject_InitCommon
	add lr, r4, #0x44
	ldmia r5, {r0, r1, r2}
	stmia lr, {r0, r1, r2}
	ldr ip, =SailEffectSprite_State_Anim
	mov r3, #0x800
	str ip, [r4, #0xf4]
	ldr r1, [r4, #0x24]
	mov r0, r4
	orr r1, r1, #1
	str r1, [r4, #0x24]
	ldr r2, [r4, #0x38]
	adds r1, r3, r2, lsl #13
	mov r3, r1, lsr #0xc
	mov r1, r2, asr #0x1f
	mov r1, r1, lsl #0xd
	orr r1, r1, r2, lsr #19
	adc r1, r1, #0
	orr r3, r3, r1, lsl #20
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	str r3, [r4, #0x40]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes an explosion; a submarine's rises, with more beside it the fewer things there are in view.
NONMATCH_FUNC StageTask *EffectCreateSailBomb(VecFx32 *position)
{
#ifdef NON_MATCHING
    SailEventManager *eventManager = SailManager__GetWork()->eventManager;
    u16 count                      = 5;

    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_bomb.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_24), SailManager__GetArchive());
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_33;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SailObject_InitCommon(work);
    work->position = *position;

    switch (SailManager__GetShipType())
    {
        case SHIP_BOAT:
            work->position.y -= 0x2000;
            break;

        case SHIP_HOVER:
            work->position.y -= 0x800;
            break;

        case SHIP_SUBMARINE:
            work->position.y -= 0x400;
            work->velocity.y     = -0xA1 - (ObjDispRand() & 0x1FE);
            work->acceleration.y = -1 - (ObjDispRand() & 0x3E);

            if (eventManager->activeObjectCount > 4)
                count = 2;
            if (eventManager->activeObjectCount > 6)
                count = 1;
            if (eventManager->activeObjectCount > 8)
                count = 0;

            for (u16 i = 0; i < count; i++)
            {
                EffectSailBomb2__Create(&work->position);
            }
            break;

        default:
            work->position.y -= 0x400;
            break;
    }

    SetTaskState(work, SailEffectSprite_State_Anim);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0xc
	mov r7, r0
	bl SailManager__GetWork
	ldr r5, [r0, #0xa0]
	ldr r0, =0x00001010
	mov r1, #1
	mov r6, #5
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x18
	bl GetObjectFileWork
	mov r8, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbBombBac
	stmia sp, {r3, r8}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	ldr r0, [r4, #0x134]
	mov r1, #0x1d
	strb r1, [r0, #0xa]
	ldr r1, [r4, #0x134]
	mov r2, #7
	mov r0, r4
	strb r2, [r1, #0xb]
	bl SailObject_InitCommon
	add r3, r4, #0x44
	ldmia r7, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	bl SailManager__GetShipType
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	b _02161084
_02161074:
	b _02161084
	b _021610A4
	b _02161094
	b _021610B4
_02161084:
	ldr r0, [r4, #0x48]
	sub r0, r0, #0x400
	str r0, [r4, #0x48]
	b _02161160
_02161094:
	ldr r0, [r4, #0x48]
	sub r0, r0, #0x800
	str r0, [r4, #0x48]
	b _02161160
_021610A4:
	ldr r0, [r4, #0x48]
	sub r0, r0, #0x2000
	str r0, [r4, #0x48]
	b _02161160
_021610B4:
	ldr r0, [r4, #0x48]
	ldr ip, =_obj_disp_rand
	sub r0, r0, #0x400
	str r0, [r4, #0x48]
	ldr r0, [ip]
	ldr r3, =0x00196225
	ldr r7, =0x3C6EF35F
	ldr r1, =0x000001FE
	mla lr, r0, r3, r7
	mov r0, lr, lsr #0x10
	mov r0, r0, lsl #0x10
	mvn r2, #0xa0
	and r0, r1, r0, lsr #16
	str lr, [ip]
	sub r0, r2, r0
	str r0, [r4, #0x9c]
	ldr r0, [ip]
	add r1, r2, #0xa0
	mla r2, r0, r3, r7
	mov r0, r2, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #0x3e
	str r2, [ip]
	sub r0, r1, r0
	str r0, [r4, #0xa8]
	ldrh r0, [r5, #0x40]
	mov r5, #0
	cmp r0, #4
	movhi r6, #2
	cmp r0, #6
	movhi r6, #1
	cmp r0, #8
	movhi r6, #0
	cmp r6, #0
	bls _02161160
_02161144:
	add r0, r4, #0x44
	bl EffectSailBomb2__Create
	add r0, r5, #1
	mov r0, r0, lsl #0x10
	cmp r6, r0, lsr #16
	mov r5, r0, lsr #0x10
	bhi _02161144
_02161160:
	ldr r1, =SailEffectSprite_State_Anim
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Makes one of the smaller explosions scattered about a submarine's.
NONMATCH_FUNC StageTask *EffectSailBomb2__Create(const VecFx32 *position)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_bomb.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_24), SailManager__GetArchive());
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_33;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    StageTask__SetAnimation(work, 1);
    SailObject_InitCommon(work);
    work->position = *position;
    work->userFlag |= 1;
    work->position.x += 0x3FFF - (ObjDispRand() & 0x7FFE);
    work->position.y += 0x1FFF - (ObjDispRand() & 0x3FFE);
    work->position.z += 0x3FFF - (ObjDispRand() & 0x7FFE);
    work->velocity.y     = -1 - (ObjDispRand() & 0x1FE);
    work->acceleration.y = -1 - (ObjDispRand() & 0x3E);
    work->velocity.x     = 0x7F - (ObjDispRand() & 0xFE);
    work->velocity.z     = 0x7F - (ObjDispRand() & 0xFE);
    SetTaskState(work, SailEffectSprite_State_Anim);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x18
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbBombBac
	stmia sp, {r3, r6}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	ldr r0, [r4, #0x134]
	mov r1, #0x1d
	strb r1, [r0, #0xa]
	ldr r1, [r4, #0x134]
	mov r2, #7
	strb r2, [r1, #0xb]
	mov r0, r4
	mov r1, #1
	bl StageTask__SetAnimation
	mov r0, r4
	bl SailObject_InitCommon
	add r7, r4, #0x44
	ldmia r5, {r0, r1, r2}
	stmia r7, {r0, r1, r2}
	ldr r0, [r4, #0x24]
	ldr r6, =0x00007FFE
	orr r0, r0, #1
	ldr lr, =_obj_disp_rand
	str r0, [r4, #0x24]
	ldr r3, =0x00196225
	ldr ip, =0x3C6EF35F
	ldr r0, [lr]
	sub r1, r6, #0x4000
	mla r2, r0, r3, ip
	mov r0, r2, lsr #0x10
	mov r0, r0, lsl #0x10
	str r2, [lr]
	and r0, r6, r0, lsr #16
	ldr r2, [r4, #0x44]
	rsb r0, r0, r6, lsr #1
	add r0, r2, r0
	str r0, [r4, #0x44]
	ldr r0, [lr]
	mla r2, r0, r3, ip
	mov r0, r2, lsr #0x10
	mov r0, r0, lsl #0x10
	and r0, r1, r0, lsr #16
	str r2, [lr]
	ldr r1, [r4, #0x48]
	rsb r0, r0, r6, lsr #2
	add r0, r1, r0
	str r0, [r4, #0x48]
	ldr r0, [lr]
	mla r1, r0, r3, ip
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	str r1, [lr]
	and r0, r6, r0, lsr #16
	ldr r1, [r4, #0x4c]
	rsb r0, r0, r6, lsr #1
	add r0, r1, r0
	str r0, [r4, #0x4c]
	ldr r0, [lr]
	mla r1, r0, r3, ip
	str r1, [lr]
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	sub r1, r6, #0x7e00
	and r0, r1, r0, lsr #16
	mvn r1, #0
	sub r0, r1, r0
	str r0, [r4, #0x9c]
	ldr r0, [lr]
	ldr r2, =SailEffectSprite_State_Anim
	mla r5, r0, r3, ip
	mov r0, r5, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #0x3e
	str r5, [lr]
	sub r0, r1, r0
	str r0, [r4, #0xa8]
	ldr r1, [lr]
	mov r0, r4
	mla r5, r1, r3, ip
	mov r1, r5, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	and r1, r1, #0xfe
	str r5, [lr]
	rsb r1, r1, #0x7f
	str r1, [r4, #0x98]
	ldr r1, [lr]
	mla r3, r1, r3, ip
	mov r1, r3, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	and r1, r1, #0xfe
	str r3, [lr]
	rsb r1, r1, #0x7f
	str r1, [r4, #0xa0]
	str r2, [r4, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes a burst of the flame thrower's fire.
NONMATCH_FUNC StageTask *EffectSailFire__Create(const VecFx32 *position)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_fire.bac", OBJ_DATA_GFX_NONE, OBJ_DATA_GFX_NONE, GetObjectDataWork(OBJDATAWORK_84), SailManager__GetArchive());
    ObjObjectActionAllocTexture(work, 0, 0, GetObjectFileWork(OBJDATAWORK_107));
    work->obj_2dIn3d->ani.animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS | ANIMATOR_FLAG_DISABLE_PALETTES;
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_43;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SailObject_InitCommon(work);
    work->position = *position;
    SetTaskState(work, SailEffectSprite_State_Anim);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x54
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r1, #0
	stmia sp, {r1, r6}
	str r0, [sp, #8]
	ldr r2, =aSbFireBac_0
	mov r0, r4
	mov r3, r1
	bl ObjObjectAction3dBACLoad
	mov r0, #0x6b
	bl GetObjectFileWork
	mov r1, #0
	mov r3, r0
	mov r0, r4
	mov r2, r1
	bl ObjObjectActionAllocTexture
	ldr r1, [r4, #0x134]
	mov r3, #0x1c
	ldr r0, [r1, #0xcc]
	mov r2, #7
	orr r0, r0, #0x18
	str r0, [r1, #0xcc]
	ldr r1, [r4, #0x134]
	mov r0, r4
	strb r3, [r1, #0xa]
	ldr r1, [r4, #0x134]
	strb r2, [r1, #0xb]
	bl SailObject_InitCommon
	add ip, r4, #0x44
	ldmia r5, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	ldr r3, =SailEffectSprite_State_Anim
	mov r0, r4
	str r3, [r4, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes a puff of smoke.
NONMATCH_FUNC StageTask *EffectSailSmoke__Create(const VecFx32 *position)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_smoke.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_27), SailManager__GetArchive());
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_33;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SailObject_InitCommon(work);
    work->position = *position;
    SetTaskState(work, SailEffectSprite_State_Anim);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x1b
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbSmokeBac
	stmia sp, {r3, r6}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	ldr r0, [r4, #0x134]
	mov r1, #0x1d
	strb r1, [r0, #0xa]
	ldr r1, [r4, #0x134]
	mov r2, #7
	mov r0, r4
	strb r2, [r1, #0xb]
	bl SailObject_InitCommon
	add ip, r4, #0x44
	ldmia r5, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	ldr r3, =SailEffectSprite_State_Anim
	mov r0, r4
	str r3, [r4, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Trails smoke behind an object for a while.
NONMATCH_FUNC void EffectUnknown21614E4__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    Task *task = TaskCreate(EffectUnknown21614E4__Main, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1000, TASK_GROUP(1), SailSmokeSpread);

    SailSmokeSpread *work = TaskGetWork(task, SailSmokeSpread);
    TaskInitWork8(work);
    work->parent = parent;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r2, #0x1000
	mov r1, #0
	mov r5, r0
	str r2, [sp]
	mov r4, #1
	ldr r0, =EffectUnknown21614E4__Main
	mov r2, r1
	mov r3, r1
	str r4, [sp, #4]
	mov r4, #8
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r1, r4
	mov r0, #0
	mov r2, #8
	bl MIi_CpuClear16
	str r5, [r4]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Leaves smoke where an object was, or a little away from it.
NONMATCH_FUNC void EffectUnknown2161544__Create(StageTask *parent, VecFx32 *position)
{
#ifdef NON_MATCHING
    Task *task = TaskCreate(EffectUnknown2161544__Main, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1000, TASK_GROUP(1), SailSmokeTrail);

    SailSmokeTrail *work = TaskGetWork(task, SailSmokeTrail);
    TaskInitWork8(work);
    work->parent = parent;

    if (position != NULL)
        VEC_Subtract(&work->parent->position, position, &work->offset);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r2, #0x1000
	mov r6, r0
	mov r5, r1
	mov r1, #0
	str r2, [sp]
	mov r4, #1
	str r4, [sp, #4]
	mov r4, #0x14
	ldr r0, =EffectUnknown2161544__Main
	mov r2, r1
	mov r3, r1
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r1, r4
	mov r0, #0
	mov r2, #0x14
	bl MIi_CpuClear16
	cmp r5, #0
	addeq sp, sp, #0xc
	str r6, [r4]
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	ldr r0, [r4, #0]
	mov r1, r5
	add r0, r0, #0x44
	add r2, r4, #4
	bl VEC_Subtract
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Freezes the game for some frames, as a hit is felt.
NONMATCH_FUNC void EffectUnknown21615C8__Create(s32 duration)
{
#ifdef NON_MATCHING
    Task *task = TaskCreate(EffectUnknown21615C8__Main, NULL, TASK_FLAG_NONE, 1, TASK_PRIORITY_UPDATE_LIST_START + 0x1000, TASK_GROUP(1), s32);

    s32 *timer = TaskGetWork(task, s32);
    TaskInitWork8(timer);
    *timer = duration;

    BeginSysPause(0, TRUE, TRUE, TRUE);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r2, #0x1000
	mov r5, r0
	mov r1, #0
	str r2, [sp]
	mov r3, #1
	ldr r0, =EffectUnknown21615C8__Main
	mov r2, r1
	str r3, [sp, #4]
	mov r4, #4
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r1, r4
	mov r0, #0
	mov r2, #4
	bl MIi_CpuClear16
	str r5, [r4]
	mov r1, #1
	mov r2, r1
	mov r0, #0
	mov r3, r1
	bl BeginSysPause
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Draws the lines of speed that stream past the ship while it boosts.
NONMATCH_FUNC void EffectUnknown2161638__Create(StageTask *player)
{
#ifdef NON_MATCHING
    Task *task = TaskCreate(EffectUnknown2161638__Main, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1000, TASK_GROUP(1), SailSpeedLines);

    SailSpeedLines *work = TaskGetWork(task, SailSpeedLines);
    TaskInitWork8(work);
    work->player = player;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r2, #0x1000
	mov r1, #0
	mov r5, r0
	str r2, [sp]
	mov r4, #1
	ldr r0, =EffectUnknown2161638__Main
	mov r2, r1
	mov r3, r1
	str r4, [sp, #4]
	mov r4, #0x160
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r1, r4
	mov r0, #0
	mov r2, #0x160
	bl MIi_CpuClear16
	str r5, [r4, #4]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Makes the flames of the jet ski's boost.
NONMATCH_FUNC StageTask *EffectSailBoost__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjAction3dNNModelLoad(work, NULL, "sb_boost01.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_87), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_boost01.nsbca", GetObjectDataWork(OBJDATAWORK_88), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_boost01.nsbta", GetObjectDataWork(OBJDATAWORK_89), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_boost01.nsbva", GetObjectDataWork(OBJDATAWORK_90), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_TEX_ANIM, work->obj_3d->resources[B3D_RESOURCE_TEX_ANIM], 0, NULL);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_VIS_ANIM, work->obj_3d->resources[B3D_RESOURCE_VIS_ANIM], 0, NULL);
    SailObject_InitCommon(work);
    SetTaskState(work, SailBoost_State);
    StageTask__SetParent(work, parent, 0);

    SailPlayer *player = GetStageTaskWorker(parent, SailPlayer);
    if (player->shipType == SHIP_JET || player->shipType == SHIP_HOVER)
    {
        work->parentOffset.y = 0;
        work->parentOffset.z = 0;
    }

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r6, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x57
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	str r5, [sp]
	str r0, [sp, #4]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbBoost01Nsbmd_0
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #0x58
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	mov r3, r5
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbBoost01Nsbca
	bl ObjAction3dNNMotionLoad
	mov r0, #0x59
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	mov r3, r5
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbBoost01Nsbta
	bl ObjAction3dNNMotionLoad
	mov r0, #0x5a
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	mov r3, r5
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbBoost01Nsbva
	bl ObjAction3dNNMotionLoad
	ldr r0, [r4, #0x12c]
	mov r1, #0
	str r1, [sp]
	ldr r2, [r0, #0x148]
	mov r3, r1
	bl AnimatorMDL__SetAnimation
	ldr r0, [r4, #0x12c]
	mov r3, #0
	str r3, [sp]
	mov r1, #3
	ldr r2, [r0, #0x154]
	bl AnimatorMDL__SetAnimation
	ldr r0, [r4, #0x12c]
	mov r3, #0
	str r3, [sp]
	ldr r2, [r0, #0x158]
	mov r1, #4
	bl AnimatorMDL__SetAnimation
	mov r0, r4
	bl SailObject_InitCommon
	ldr r2, =SailBoost_State
	mov r0, r4
	str r2, [r4, #0xf4]
	mov r1, r6
	mov r2, #0
	bl StageTask__SetParent
	ldr r0, [r6, #0x124]
	ldrh r0, [r0, #0]
	cmp r0, #0
	cmpne r0, #2
	moveq r0, #0
	streq r0, [r4, #0x6c]
	streq r0, [r4, #0x70]
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the spray of the jet ski's boost.
NONMATCH_FUNC StageTask *EffectSailBoost02__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjAction3dNNModelLoad(work, NULL, "sb_boost02.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_91), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_boost02.nsbca", GetObjectDataWork(OBJDATAWORK_92), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_boost02.nsbtp", GetObjectDataWork(OBJDATAWORK_93), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
    OBS_ACTION3D_NN_WORK *obj3d = work->obj_3d; // read once: the call below is not given a second look at it
    NNSG3dResTex *texture = NNS_G3dGetTex(obj3d->resources[B3D_RESOURCE_MODEL]);
    AnimatorMDL__SetAnimation(&obj3d->ani, B3D_ANIM_PAT_ANIM, obj3d->resources[B3D_RESOURCE_PAT_ANIM], 0, texture);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    SailObject_InitCommon(work);
    SetTaskState(work, SailBoost_State);
    StageTask__SetParent(work, parent, 0);

    SailPlayer *player = GetStageTaskWorker(parent, SailPlayer);
    if (player->shipType == SHIP_JET || player->shipType == SHIP_HOVER)
    {
        work->parentOffset.y = -0x400;
        work->parentOffset.z = 0x1800;
    }

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x5b
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	str r6, [sp]
	str r0, [sp, #4]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbBoost02Nsbmd_0
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #0x5c
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbBoost02Nsbca
	bl ObjAction3dNNMotionLoad
	mov r0, #0x5d
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbBoost02Nsbtp
	bl ObjAction3dNNMotionLoad
	ldr r0, [r4, #0x12c]
	mov r1, #0
	str r1, [sp]
	ldr r2, [r0, #0x148]
	mov r3, r1
	bl AnimatorMDL__SetAnimation
	ldr r6, [r4, #0x12c]
	ldr r0, [r6, #0x144]
	bl NNS_G3dGetTex
	str r0, [sp]
	mov r0, r6
	ldr r2, [r6, #0x150]
	mov r1, #2
	mov r3, #0
	bl AnimatorMDL__SetAnimation
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #4
	str r1, [r4, #0x20]
	bl SailObject_InitCommon
	ldr r1, =SailBoost_State
	mov r0, r4
	str r1, [r4, #0xf4]
	mov r1, r5
	mov r2, #0
	bl StageTask__SetParent
	ldr r0, [r5, #0x124]
	ldrh r0, [r0, #0]
	cmp r0, #0
	cmpne r0, #2
	bne _02161938
	mov r0, #0x400
	rsb r0, r0, #0
	str r0, [r4, #0x6c]
	mov r0, #0x1800
	str r0, [r4, #0x70]
_02161938:
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the ring of water thrown out around the ship, which knocks back what it meets.
NONMATCH_FUNC StageTask *EffectSailCircle__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_circle.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_94), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_circle.nsbca", GetObjectDataWork(OBJDATAWORK_95), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_circle.nsbma", GetObjectDataWork(OBJDATAWORK_96), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_MAT_ANIM, work->obj_3d->resources[B3D_RESOURCE_MAT_ANIM], 0, NULL);
    SailObject_SetAnimSpeed(work, FLOAT_TO_FX32(2.0));
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    SailObject_InitCommon(work);
    work->flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    SetTaskState(work, SailCircle_State);

    work->position   = parent->position;
    work->position.y = 0;
    work->moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
    work->dir.y = parent->dir.y;
    SailObject_ApplyRotation(work);

    SailObject_InitColliderForCommon(work, &worker->collider[0], 1);
    SailObject_InitColliderBox(work, 1, 0x1E00, NULL);
    worker->collider[0].flags |= SAILCOLLIDER_FLAG_100;
    work->colliderList[1]->flag |= OBS_RECT_WORK_FLAG_DISABLE_DEF_RESPONSE;
    StageTask__GetCollider(work, 1)->hitPower = 20;

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r6, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r5, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r5
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r4, r0
	mov r0, #0x5e
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	str r0, [sp, #4]
	mov r0, r5
	mov r1, #0
	ldr r2, =aSbCircleNsbmd_0
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #0x5f
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	mov r3, r7
	str r0, [sp]
	mov r0, r5
	mov r1, #0
	ldr r2, =aSbCircleNsbca
	bl ObjAction3dNNMotionLoad
	mov r0, #0x60
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	mov r3, r7
	str r0, [sp]
	mov r0, r5
	mov r1, #0
	ldr r2, =aSbCircleNsbma
	bl ObjAction3dNNMotionLoad
	ldr r0, [r5, #0x12c]
	mov r1, #0
	str r1, [sp]
	ldr r2, [r0, #0x148]
	mov r3, r1
	bl AnimatorMDL__SetAnimation
	ldr r0, [r5, #0x12c]
	mov r3, #0
	str r3, [sp]
	mov r1, #1
	ldr r2, [r0, #0x14c]
	bl AnimatorMDL__SetAnimation
	mov r0, r5
	mov r1, #0x2000
	bl SailObject_SetAnimSpeed
	ldr r0, [r5, #0x20]
	orr r0, r0, #4
	str r0, [r5, #0x20]
	mov r0, r5
	bl SailObject_InitCommon
	ldr r1, [r5, #0x18]
	ldr r0, =SailCircle_State
	orr r1, r1, #0x10
	str r1, [r5, #0x18]
	str r0, [r5, #0xf4]
	add r0, r6, #0x44
	add r3, r5, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, #0
	str r0, [r5, #0x48]
	ldr r1, [r5, #0x1c]
	mov r0, r5
	orr r1, r1, #0x2000
	str r1, [r5, #0x1c]
	ldrh r1, [r6, #0x32]
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r5
	add r1, r4, #0x28
	mov r2, #1
	bl SailObject_InitColliderForCommon
	mov r0, r5
	mov r1, #1
	mov r2, #0x1e00
	mov r3, #0
	bl SailObject_InitColliderBox
	ldrh r2, [r4, #0x9c]
	mov r0, r5
	mov r1, #1
	orr r2, r2, #0x100
	strh r2, [r4, #0x9c]
	ldr r3, [r5, #0x148]
	ldr r2, [r3, #0x18]
	orr r2, r2, #0x80
	str r2, [r3, #0x18]
	bl StageTask__GetCollider
	mov r1, #0x14
	strh r1, [r0, #0x2c]
	mov r0, r5
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes the word shown over a trick.
NONMATCH_FUNC StageTask *EffectSailTrick__Create(VecFx32 *position)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_MARK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_trick.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_83), SailManager__GetArchive());
    StageTask__SetAnimation(work, 15);
    work->displayFlag |= 0x20000;
    SetTaskState(work, SailTrickMark_State);
    work->position   = *position;
    work->position.z = 1;
    work->shakeTimer = FLOAT_TO_FX32(8.0);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r0, =0x00000FF6
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x53
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbTrickBac
	stmia sp, {r3, r6}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, #0xf
	bl StageTask__SetAnimation
	ldr r1, [r4, #0x20]
	ldr r0, =SailTrickMark_State
	orr r1, r1, #0x20000
	str r1, [r4, #0x20]
	str r0, [r4, #0xf4]
	add lr, r4, #0x44
	ldmia r5, {r0, r1, r2}
	stmia lr, {r0, r1, r2}
	mov ip, #1
	mov r3, #0x8000
	str ip, [r4, #0x4c]
	str r3, [r4, #4]
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the cross shown where a jet ski's move failed.
NONMATCH_FUNC StageTask *SailJetHUDCross__Create(VecFx32 *position)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_MARK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_jet_logo_fix.bac", 0x4A0, 0x10, GetObjectDataWork(OBJDATAWORK_112), SailManager__GetArchive());
    StageTask__SetAnimation(work, 0);
    work->displayFlag |= 0x20000;
    SetTaskState(work, SailTrickMark_State);
    work->position   = *position;
    work->position.z = 1;

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r0, =0x00000FF6
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x70
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r1, #0x10
	stmia sp, {r1, r6}
	str r0, [sp, #8]
	ldr r2, =aSbJetLogoFixBa_0
	mov r0, r4
	mov r1, #0
	mov r3, #0x4a0
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, #0
	bl StageTask__SetAnimation
	ldr r1, [r4, #0x20]
	ldr r0, =SailTrickMark_State
	orr r1, r1, #0x20000
	str r1, [r4, #0x20]
	str r0, [r4, #0xf4]
	add ip, r4, #0x44
	ldmia r5, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	mov r3, #1
	str r3, [r4, #0x4c]
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the splash of the ship landing.
NONMATCH_FUNC StageTask *EffectSailWaterSplash2__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjAction3dNNModelLoad(work, NULL, "sb_water02.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_9), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_water02.nsbca", GetObjectDataWork(OBJDATAWORK_10), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_water02.nsbta", GetObjectDataWork(OBJDATAWORK_11), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_TEX_ANIM, work->obj_3d->resources[B3D_RESOURCE_TEX_ANIM], 0, NULL);
    SailObject_InitCommon(work);
    SetTaskState(work, SailWaterSplash2_State);
    StageTask__SetParent(work, parent, 0);

    SailPlayer *player = GetStageTaskWorker(parent, SailPlayer);
    if (player->shipType == SHIP_JET || player->shipType == SHIP_HOVER)
        work->parentOffset.y = -0x400;

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r6, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #9
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	str r5, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbWater02Nsbmd_0
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #0xa
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	str r0, [sp]
	ldr r2, =aSbWater02Nsbca
	mov r3, r5
	mov r0, r4
	mov r1, #0
	bl ObjAction3dNNMotionLoad
	mov r0, #0xb
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	str r0, [sp]
	ldr r2, =aSbWater02Nsbta
	mov r3, r5
	mov r0, r4
	mov r1, #0
	bl ObjAction3dNNMotionLoad
	mov r1, #0
	ldr r0, [r4, #0x12c]
	mov r3, r1
	str r1, [sp]
	ldr r2, [r0, #0x148]
	bl AnimatorMDL__SetAnimation
	ldr r0, [r4, #0x12c]
	mov r3, #0
	str r3, [sp]
	ldr r2, [r0, #0x154]
	mov r1, #3
	bl AnimatorMDL__SetAnimation
	mov r0, r4
	bl SailObject_InitCommon
	ldr r1, =SailWaterSplash2_State
	mov r0, r4
	str r1, [r4, #0xf4]
	mov r1, r6
	mov r2, #0
	bl StageTask__SetParent
	ldr r0, [r6, #0x124]
	ldrh r0, [r0, #0]
	cmp r0, #0
	cmpne r0, #2
	moveq r0, #0x400
	rsbeq r0, r0, #0
	streq r0, [r4, #0x6c]
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the sparks of a trick, of the kind asked for.
NONMATCH_FUNC StageTask *EffectSailTrick2__Create(StageTask *parent, u16 type)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjAction3dNNModelLoad(work, NULL, "sb_trick.nsbmd", type, GetObjectDataWork(OBJDATAWORK_84), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_trick.nsbca", GetObjectDataWork(OBJDATAWORK_85), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_trick.nsbtp", GetObjectDataWork(OBJDATAWORK_86), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], type, NULL);
    OBS_ACTION3D_NN_WORK *obj3d = work->obj_3d; // read once: the call below is not given a second look at it
    NNSG3dResTex *texture = NNS_G3dGetTex(obj3d->resources[B3D_RESOURCE_MODEL]);
    AnimatorMDL__SetAnimation(&obj3d->ani, B3D_ANIM_PAT_ANIM, obj3d->resources[B3D_RESOURCE_PAT_ANIM], type, texture);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    SailObject_InitCommon(work);
    SetTaskState(work, SailTrick2_State);
    StageTask__SetParent(work, parent, 0);
    work->userWork = parent->userWork;

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r5, r0
	mov r7, r1
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x54
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	str r6, [sp]
	str r0, [sp, #4]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbTrickNsbmd_0
	mov r3, r7
	bl ObjAction3dNNModelLoad
	mov r0, #0x55
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbTrickNsbca
	bl ObjAction3dNNMotionLoad
	mov r0, #0x56
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbTrickNsbtp
	bl ObjAction3dNNMotionLoad
	ldr r0, [r4, #0x12c]
	mov r1, #0
	str r1, [sp]
	ldr r2, [r0, #0x148]
	mov r3, r7
	bl AnimatorMDL__SetAnimation
	ldr r6, [r4, #0x12c]
	ldr r0, [r6, #0x144]
	bl NNS_G3dGetTex
	mov r3, r7
	str r0, [sp]
	mov r0, r6
	ldr r2, [r6, #0x150]
	mov r1, #2
	bl AnimatorMDL__SetAnimation
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #4
	str r1, [r4, #0x20]
	bl SailObject_InitCommon
	ldr r1, =SailTrick2_State
	mov r0, r4
	str r1, [r4, #0xf4]
	mov r1, r5
	mov r2, #0
	bl StageTask__SetParent
	ldr r1, [r5, #0x28]
	mov r0, r4
	str r1, [r4, #0x28]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes the sparks that last as long as the player's move.
NONMATCH_FUNC StageTask *EffectSailTrick4__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjAction3dNNModelLoad(work, NULL, "sb_trick.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_84), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_trick.nsbca", GetObjectDataWork(OBJDATAWORK_85), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_trick.nsbtp", GetObjectDataWork(OBJDATAWORK_86), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
    OBS_ACTION3D_NN_WORK *obj3d = work->obj_3d; // read once: the call below is not given a second look at it
    NNSG3dResTex *texture = NNS_G3dGetTex(obj3d->resources[B3D_RESOURCE_MODEL]);
    AnimatorMDL__SetAnimation(&obj3d->ani, B3D_ANIM_PAT_ANIM, obj3d->resources[B3D_RESOURCE_PAT_ANIM], 0, texture);
    SailObject_SetAnimSpeed(work, FLOAT_TO_FX32(2.0));
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    SailObject_InitCommon(work);
    SetTaskState(work, SailTrick4_State);
    StageTask__SetParent(work, parent, 0);

    SailPlayer *player = GetStageTaskWorker(parent, SailPlayer);
    work->userWork     = player->action;
    if (player->action == 16)
        work->scale.x = -FLOAT_TO_FX32(1.0);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x54
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	str r6, [sp]
	str r0, [sp, #4]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbTrickNsbmd_0
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #0x55
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbTrickNsbca
	bl ObjAction3dNNMotionLoad
	mov r0, #0x56
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbTrickNsbtp
	bl ObjAction3dNNMotionLoad
	ldr r0, [r4, #0x12c]
	mov r1, #0
	str r1, [sp]
	ldr r2, [r0, #0x148]
	mov r3, r1
	bl AnimatorMDL__SetAnimation
	ldr r6, [r4, #0x12c]
	ldr r0, [r6, #0x144]
	bl NNS_G3dGetTex
	str r0, [sp]
	mov r0, r6
	ldr r2, [r6, #0x150]
	mov r1, #2
	mov r3, #0
	bl AnimatorMDL__SetAnimation
	mov r0, r4
	mov r1, #0x2000
	bl SailObject_SetAnimSpeed
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #4
	str r1, [r4, #0x20]
	bl SailObject_InitCommon
	ldr r2, =SailTrick4_State
	mov r0, r4
	str r2, [r4, #0xf4]
	mov r1, r5
	mov r2, #0
	bl StageTask__SetParent
	ldr r0, [r5, #0x124]
	add r0, r0, #0x100
	ldrh r1, [r0, #0xc0]
	str r1, [r4, #0x28]
	ldrh r0, [r0, #0xc0]
	cmp r0, #0x10
	moveq r0, #0x1000
	rsbeq r0, r0, #0
	streq r0, [r4, #0x38]
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Fires a bullet of the machine gun along the line of sight.
NONMATCH_FUNC StageTask *SailPlayerWeaponBullet__Create(StageTask *parent, VecFx32 *from, VecFx32 *target)
{
#ifdef NON_MATCHING
    SailPlayer *player = GetStageTaskWorker(parent, SailPlayer);

    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);
    StageTask__InitSeqPlayer(work);
    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x17, NULL);
    SetTaskState(work, SailPlayerWeaponBullet_State);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    work->position   = *from;
    work->position.y = -work->position.y;
    work->flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;

    SailObject_InitColliderForCommon(work, &worker->collider[0], 1);
    VecFx32 zero = { 0 };
    VecFx32 line;
    VEC_Subtract(target, from, &line);
    SailObject_InitColliderLine(work, 1, FLOAT_TO_FX32(1.0), &zero, &line, NULL);
    worker->collider[0].flags |= SAILCOLLIDER_FLAG_1 | SAILCOLLIDER_FLAG_10;
    worker->collider[0].atkPower = 0x4000;
    if (player->upgradeLevel != 0)
        worker->collider[0].atkPower += worker->collider[0].atkPower >> 1;
    if (player->upgradeLevel >= 2)
        worker->collider[0].atkPower *= 2;

    StageTask__SetParent(work, parent, 0);
    SailPlayerWeaponFlame__Func_2162400(from, &worker->collider[0].hitCheck.line.direction, &worker->camPos);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #0x20
	mov r9, r0
	mov r8, r1
	ldr r0, =0x00001010
	mov r1, #1
	mov r7, r2
	ldr r6, [r9, #0x124]
	bl CreateStageTaskEx_
	mov r4, r0
	mov r1, #2
	bl StageTask__SetType
	mov r0, r4
	bl StageTask__InitSeqPlayer
	ldr r0, [r4, #0x138]
	mov r1, #0x17
	mov r2, #0
	bl SailAudio__PlaySpatialSequence
	ldr r1, =SailPlayerWeaponBullet_State
	mov r0, r4
	str r1, [r4, #0xf4]
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r5, r0
	add r3, r4, #0x44
	ldmia r8, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r4, #0x48]
	mov r0, r4
	rsb r1, r1, #0
	str r1, [r4, #0x48]
	ldr r2, [r4, #0x18]
	add r1, r5, #0x28
	orr r2, r2, #0x10
	str r2, [r4, #0x18]
	mov r2, #1
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r7
	str r1, [sp, #0x14]
	str r1, [sp, #0x18]
	str r1, [sp, #0x1c]
	mov r1, r8
	add r2, sp, #8
	bl VEC_Subtract
	add r1, sp, #8
	str r1, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, r4
	mov r1, #1
	mov r2, #0x1000
	add r3, sp, #0x14
	bl SailObject_InitColliderLine
	ldrh r2, [r5, #0x9c]
	mov r1, #0x4000
	add r0, r6, #0x100
	orr r2, r2, #0x11
	strh r2, [r5, #0x9c]
	str r1, [r5, #0x98]
	ldrh r0, [r0, #0xce]
	mov r1, r9
	mov r2, #0
	cmp r0, #0
	ldrne r0, [r5, #0x98]
	addne r0, r0, r0, asr #1
	strne r0, [r5, #0x98]
	add r0, r6, #0x100
	ldrh r0, [r0, #0xce]
	cmp r0, #2
	ldrhs r0, [r5, #0x98]
	movhs r0, r0, lsl #1
	strhs r0, [r5, #0x98]
	mov r0, r4
	bl StageTask__SetParent
	mov r0, r8
	add r1, r5, #0x7c
	add r2, r5, #0x10
	bl SailPlayerWeaponFlame__Func_2162400
	mov r0, r4
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Lobs a shell that falls on the place touched.
NONMATCH_FUNC StageTask *EffectSailShell__Create(StageTask *parent, VecFx32 *from, VecFx32 *target)
{
#ifdef NON_MATCHING
    SailPlayer *player = GetStageTaskWorker(parent, SailPlayer);

    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);
    StageTask__InitSeqPlayer(work);
    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x1B, NULL);

    ObjObjectAction3dBACLoad(work, NULL, "sb_shell.bac", OBJ_DATA_GFX_NONE, OBJ_DATA_GFX_NONE, GetObjectDataWork(OBJDATAWORK_50), SailManager__GetArchive());
    ObjObjectActionAllocTexture(work, 0, 0, GetObjectFileWork(OBJDATAWORK_62));
    work->obj_2dIn3d->ani.animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS | ANIMATOR_FLAG_DISABLE_PALETTES;
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_43;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SailObject_InitCommon(work);
    SetTaskState(work, SailPlayerWeaponShell_State);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    work->position = *from;
    work->flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;

    SailObject_InitColliderForCommon(work, &worker->collider[0], 1);
    SailObject_InitColliderBox(work, 1, 0x1800, NULL);
    worker->collider[0].atkPower = 0x20000;
    worker->collider[0].flags |= SAILCOLLIDER_FLAG_8000;
    if (player->upgradeLevel != 0)
        worker->collider[0].atkPower += worker->collider[0].atkPower >> 1;

    StageTask__SetParent(work, parent, 0);
    work->moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    work->gravityStrength  = 0x240;
    work->terminalVelocity = 0x3000;

    fx32 x     = from->x - target->x;
    fx32 z     = from->z - target->z;
    fx32 speed = FX_Div(FX_Sqrt(MultiplyFX(x, x) + MultiplyFX(z, z)), 0xF000);
    if (speed > 0x6000)
        speed = 0x6000;

    u16 angle        = FX_Atan2Idx(target->x - from->x, target->z - from->z);
    work->velocity.x = MultiplyFX(speed, SinFX((s32)angle));
    work->velocity.z = MultiplyFX(speed, CosFX((s32)angle));
    work->velocity.y = -0xC00;
    work->scale.x = work->scale.y = work->scale.z = MultiplyFX(work->scale.x, 0xA00);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #0xc
	mov r9, r0
	mov r8, r1
	ldr r0, =0x00001010
	mov r1, #1
	mov r7, r2
	ldr r6, [r9, #0x124]
	bl CreateStageTaskEx_
	mov r5, r0
	mov r1, #2
	bl StageTask__SetType
	mov r0, r5
	bl StageTask__InitSeqPlayer
	ldr r0, [r5, #0x138]
	mov r1, #0x1b
	mov r2, #0
	bl SailAudio__PlaySpatialSequence
	mov r0, #0x32
	bl GetObjectFileWork
	mov r4, r0
	bl SailManager__GetArchive
	mov r1, #0
	stmia sp, {r1, r4}
	str r0, [sp, #8]
	ldr r2, =aSbShellBac_0
	mov r0, r5
	mov r3, r1
	bl ObjObjectAction3dBACLoad
	mov r0, #0x3e
	bl GetObjectFileWork
	mov r1, #0
	mov r3, r0
	mov r0, r5
	mov r2, r1
	bl ObjObjectActionAllocTexture
	ldr r1, [r5, #0x134]
	mov r3, #0x1c
	ldr r0, [r1, #0xcc]
	mov r2, #7
	orr r0, r0, #0x18
	str r0, [r1, #0xcc]
	ldr r1, [r5, #0x134]
	mov r0, r5
	strb r3, [r1, #0xa]
	ldr r1, [r5, #0x134]
	strb r2, [r1, #0xb]
	bl SailObject_InitCommon
	ldr r1, =SailPlayerWeaponShell_State
	mov r0, r5
	str r1, [r5, #0xf4]
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r4, r0
	add r3, r5, #0x44
	ldmia r8, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r5, #0x18]
	mov r0, r5
	orr r1, r1, #0x10
	str r1, [r5, #0x18]
	add r1, r4, #0x28
	mov r2, #1
	bl SailObject_InitColliderForCommon
	mov r0, r5
	mov r1, #1
	mov r2, #0x1800
	mov r3, #0
	bl SailObject_InitColliderBox
	mov r0, #0x20000
	str r0, [r4, #0x98]
	ldrh r1, [r4, #0x9c]
	add r0, r6, #0x100
	mov r2, #0
	orr r1, r1, #0x8000
	strh r1, [r4, #0x9c]
	ldrh r0, [r0, #0xce]
	mov r1, r9
	cmp r0, #0
	ldrne r0, [r4, #0x98]
	addne r0, r0, r0, asr #1
	strne r0, [r4, #0x98]
	mov r0, r5
	bl StageTask__SetParent
	ldr r1, [r5, #0x1c]
	mov r0, #0x240
	orr r1, r1, #0x80
	str r1, [r5, #0x1c]
	str r0, [r5, #0xd8]
	mov r0, #0x3000
	str r0, [r5, #0xdc]
	ldr r1, [r8, #0]
	ldr r0, [r7, #0]
	ldr r3, [r8, #8]
	ldr r2, [r7, #8]
	sub r1, r1, r0
	sub r4, r3, r2
	smull r0, r2, r1, r1
	adds r3, r0, #0x800
	smull r1, r0, r4, r4
	adc r2, r2, #0
	adds r1, r1, #0x800
	mov r3, r3, lsr #0xc
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r3, r3, r2, lsl #20
	orr r1, r1, r0, lsl #20
	add r0, r3, r1
	bl FX_Sqrt
	mov r1, #0xf000
	bl FX_Div
	mov r4, r0
	cmp r4, #0x6000
	ldr r3, [r7, #0]
	ldr r0, [r8, #0]
	ldr r2, [r7, #8]
	ldr r1, [r8, #8]
	sub r0, r3, r0
	sub r1, r2, r1
	movgt r4, #0x6000
	bl FX_Atan2Idx
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r2, r0, lsl #1
	add r0, r2, #1
	ldr r1, =FX_SinCosTable_
	mov r2, r2, lsl #1
	ldrsh r2, [r1, r2]
	mov r0, r0, lsl #1
	ldrsh r1, [r1, r0]
	smull r2, r3, r4, r2
	adds r6, r2, #0x800
	smull r2, r1, r4, r1
	adc r3, r3, #0
	adds r2, r2, #0x800
	mov r4, r6, lsr #0xc
	orr r4, r4, r3, lsl #20
	mov r0, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r4, [r5, #0x98]
	str r2, [r5, #0xa0]
	sub r0, r0, #0x1400
	str r0, [r5, #0x9c]
	ldr r2, [r5, #0x38]
	mov r0, #0xa00
	umull r4, r3, r2, r0
	mov r1, #0
	mla r3, r2, r1, r3
	mov r1, r2, asr #0x1f
	mla r3, r1, r0, r3
	adds r4, r4, #0x800
	adc r0, r3, #0
	mov r1, r4, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r5, #0x38]
	str r1, [r5, #0x3c]
	mov r0, r5
	str r1, [r5, #0x40]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Finds where a line meets the water.
NONMATCH_FUNC void SailPlayerWeaponFlame__Func_2162400(VecFx32 *from, VecFx32 *direction, VecFx32 *target)
{
#ifdef NON_MATCHING
    VecFx32 normal = { 0, FLOAT_TO_FX32(1.0), 0 };
    VecFx32 origin = { 0 };
    VecFx32 between;

    VEC_Subtract(&origin, from, &between);
    fx32 height = VEC_DotProduct(&between, &normal);
    fx32 slope  = VEC_DotProduct(direction, &normal);
    if (slope == 0)
        return;

    VecFx32 point;
    VEC_MultAdd(FX_Div(height, slope), direction, from, &point);
    *target = point;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x30
	ldr r7, =_0218BC40
	add r3, sp, #0xc
	add lr, sp, #0x18
	mov ip, #0
	mov r6, r0
	mov r5, r1
	mov r4, r2
	ldmia r7, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r2, sp, #0
	mov r0, lr
	mov r1, r6
	str ip, [lr]
	str ip, [lr, #4]
	str ip, [lr, #8]
	bl VEC_Subtract
	add r0, sp, #0
	add r1, sp, #0xc
	bl VEC_DotProduct
	mov r7, r0
	mov r0, r5
	add r1, sp, #0xc
	bl VEC_DotProduct
	movs r1, r0
	addeq sp, sp, #0x30
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	mov r0, r7
	bl FX_Div
	add r3, sp, #0x24
	mov r1, r5
	mov r2, r6
	bl VEC_MultAdd
	add r0, sp, #0x24
	ldmia r0, {r0, r1, r2}
	stmia r4, {r0, r1, r2}
	add sp, sp, #0x30
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Breathes the flame thrower's fire at the water where it is aimed.
NONMATCH_FUNC StageTask *SailPlayerWeaponFlame__Create(StageTask *parent, VecFx32 *from, VecFx32 *target)
{
#ifdef NON_MATCHING
    SailPlayer *player = GetStageTaskWorker(parent, SailPlayer);

    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);
    StageTask__InitSeqPlayer(work);
    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x1E, NULL);
    SetTaskLastFunc(work, SailObject_Last_Default);
    SetTaskState(work, SailPlayerWeaponFlame_State);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    VecFx32 direction;
    VEC_Subtract(target, from, &direction);
    VEC_Normalize(&direction, &direction);
    SailPlayerWeaponFlame__Func_2162400(from, &direction, &work->position);

    SailObject_InitColliderForCommon(work, &worker->collider[0], 1);
    SailObject_InitColliderBox(work, 1, 0x2C00, NULL);
    worker->collider[0].atkPower = 0x4800;
    worker->collider[0].flags |= SAILCOLLIDER_FLAG_4 | SAILCOLLIDER_FLAG_800;
    worker->collider[0].flags |= SAILCOLLIDER_FLAG_400;
    worker->collider[0].flags |= SAILCOLLIDER_FLAG_40;
    if (player->upgradeLevel != 0)
        worker->collider[0].atkPower += worker->collider[0].atkPower >> 1;

    StageTask__SetParent(work, parent, 0);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #0xc
	mov r9, r0
	mov r8, r1
	ldr r0, =0x00001010
	mov r1, #1
	mov r7, r2
	ldr r6, [r9, #0x124]
	bl CreateStageTaskEx_
	mov r5, r0
	mov r1, #2
	bl StageTask__SetType
	mov r0, r5
	bl StageTask__InitSeqPlayer
	ldr r0, [r5, #0x138]
	mov r1, #0x1e
	mov r2, #0
	bl SailAudio__PlaySpatialSequence
	ldr r1, =SailObject_Last_Default
	ldr r0, =SailPlayerWeaponFlame_State
	str r1, [r5, #0x10c]
	str r0, [r5, #0xf4]
	mov r0, r5
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r4, r0
	mov r0, r7
	mov r1, r8
	add r2, sp, #0
	bl VEC_Subtract
	add r0, sp, #0
	mov r1, r0
	bl VEC_Normalize
	mov r0, r8
	add r1, sp, #0
	add r2, r5, #0x44
	bl SailPlayerWeaponFlame__Func_2162400
	mov r0, r5
	add r1, r4, #0x28
	mov r2, #1
	bl SailObject_InitColliderForCommon
	mov r0, r5
	mov r1, #1
	mov r2, #0x2c00
	mov r3, #0
	bl SailObject_InitColliderBox
	mov r1, #0x4800
	str r1, [r4, #0x98]
	ldrh r1, [r4, #0x9c]
	add r0, r6, #0x100
	mov r2, #0
	orr r1, r1, #4
	orr r1, r1, #0x800
	strh r1, [r4, #0x9c]
	ldrh r1, [r4, #0x9c]
	orr r1, r1, #0x400
	strh r1, [r4, #0x9c]
	ldrh r1, [r4, #0x9c]
	orr r1, r1, #0x40
	strh r1, [r4, #0x9c]
	ldrh r0, [r0, #0xce]
	mov r1, r9
	cmp r0, #0
	ldrne r0, [r4, #0x98]
	addne r0, r0, r0, asr #1
	strne r0, [r4, #0x98]
	mov r0, r5
	bl StageTask__SetParent
	mov r0, r5
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Makes an unseen blast that hurts everything around it for a moment.
NONMATCH_FUNC StageTask *SailExplosionHazard__Create(VecFx32 *position)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);
    SetTaskLastFunc(work, SailObject_Last_Default);
    SetTaskState(work, SailExplosionHazard_State);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    work->position = *position;

    SailObject_InitColliderForCommon(work, &worker->collider[0], 1);
    SailObject_InitColliderBox(work, 1, 0x8000, NULL);
    worker->collider[0].atkPower = 0x168000;
    worker->collider[0].flags |= SAILCOLLIDER_FLAG_400;
    work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    StageTask__SetParent(work, SailManager__GetWork()->sailPlayer, 0);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	ldr r0, =SailObject_Last_Default
	ldr r2, =SailExplosionHazard_State
	str r0, [r4, #0x10c]
	mov r0, r4
	mov r1, #0x1a0
	str r2, [r4, #0xf4]
	bl StageTask__AllocateWorker
	mov r5, r0
	add r3, r4, #0x44
	ldmia r6, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r4
	add r1, r5, #0x28
	mov r2, #1
	bl SailObject_InitColliderForCommon
	mov r0, r4
	mov r1, #1
	mov r2, #0x8000
	mov r3, #0
	bl SailObject_InitColliderBox
	mov r0, #0x168000
	str r0, [r5, #0x98]
	ldrh r0, [r5, #0x9c]
	orr r0, r0, #0x400
	strh r0, [r5, #0x9c]
	ldr r0, [r4, #0x18]
	orr r0, r0, #2
	str r0, [r4, #0x18]
	bl SailManager__GetWork
	ldr r1, [r0, #0x70]
	mov r0, r4
	mov r2, #0
	bl StageTask__SetParent
	mov r0, r4
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the torpedo that goes where the stylus is.
NONMATCH_FUNC void SailPlayerWeaponTorpedo__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);
    SetTaskState(work, SailPlayerWeaponTorpedo_State);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    work->flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    SailObject_InitColliderForCommon(work, &worker->collider[0], 1);

    OBS_RECT_WORK *rect = StageTask__GetCollider(work, 1);
    rect->hitFlag       = 0;
    rect->hitPower      = 0;
    rect->defPower      = 10;

    StageTask__SetParent(work, parent, 0);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	ldr r1, =SailPlayerWeaponTorpedo_State
	mov r0, r4
	str r1, [r4, #0xf4]
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r2, r0
	ldr r1, [r4, #0x18]
	mov r0, r4
	orr r1, r1, #0x10
	str r1, [r4, #0x18]
	add r1, r2, #0x28
	mov r2, #1
	bl SailObject_InitColliderForCommon
	mov r0, r4
	mov r1, #1
	bl StageTask__GetCollider
	mov r1, r5
	mov r2, #0
	strh r2, [r0, #0x30]
	strh r2, [r0, #0x2c]
	mov r3, #0xa
	strh r3, [r0, #0x2e]
	mov r0, r4
	bl StageTask__SetParent
	mov r0, r4
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Makes the splash of a shell hitting the water.
NONMATCH_FUNC StageTask *EffectSailWater08__Create(const VecFx32 *position)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_water08.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_13), SailManager__GetArchive());
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_43;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SailObject_InitCommon(work);
    work->position = *position;
    SetTaskState(work, SailEffectSprite_State_Lit);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0xd
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbWater08Bac
	stmia sp, {r3, r6}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	ldr r0, [r4, #0x134]
	mov r1, #0x1c
	strb r1, [r0, #0xa]
	ldr r1, [r4, #0x134]
	mov r2, #7
	mov r0, r4
	strb r2, [r1, #0xb]
	bl SailObject_InitCommon
	add ip, r4, #0x44
	ldmia r5, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	ldr r3, =SailEffectSprite_State_Lit
	mov r0, r4
	str r3, [r4, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes a splash.
NONMATCH_FUNC StageTask *EffectSailWater05__Create(const VecFx32 *position)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_water05.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_14), SailManager__GetArchive());
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_43;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SailObject_InitCommon(work);
    work->position = *position;
    SetTaskState(work, SailEffectSprite_State_Lit);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0xe
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbWater05Bac
	stmia sp, {r3, r6}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	ldr r0, [r4, #0x134]
	mov r1, #0x1c
	strb r1, [r0, #0xa]
	ldr r1, [r4, #0x134]
	mov r2, #7
	mov r0, r4
	strb r2, [r1, #0xb]
	bl SailObject_InitCommon
	add ip, r4, #0x44
	ldmia r5, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	ldr r3, =SailEffectSprite_State_Lit
	mov r0, r4
	str r3, [r4, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes a smaller splash.
NONMATCH_FUNC StageTask *EffectSailWater06__Create(const VecFx32 *position)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_water06.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_15), SailManager__GetArchive());
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_33;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SailObject_InitCommon(work);
    work->position = *position;
    SetTaskState(work, SailEffectSprite_State_Lit);
    work->scale.x = work->scale.y = work->scale.z = MultiplyFX(work->scale.x, FLOAT_TO_FX32(0.5));

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0xf
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbWater06Bac
	stmia sp, {r3, r6}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	ldr r0, [r4, #0x134]
	mov r1, #0x1d
	strb r1, [r0, #0xa]
	ldr r1, [r4, #0x134]
	mov r2, #7
	mov r0, r4
	strb r2, [r1, #0xb]
	bl SailObject_InitCommon
	add lr, r4, #0x44
	ldmia r5, {r0, r1, r2}
	stmia lr, {r0, r1, r2}
	ldr ip, =SailEffectSprite_State_Lit
	mov r3, #0x800
	str ip, [r4, #0xf4]
	ldr r2, [r4, #0x38]
	mov r0, r4
	adds r1, r3, r2, lsl #11
	mov r3, r1, lsr #0xc
	mov r1, r2, asr #0x1f
	mov r1, r1, lsl #0xb
	orr r1, r1, r2, lsr #21
	adc r1, r1, #0
	orr r3, r3, r1, lsl #20
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	str r3, [r4, #0x40]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the splash of a bullet hitting the water.
NONMATCH_FUNC StageTask *EffectSailWater07__Create(const VecFx32 *position)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_water07.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_16), SailManager__GetArchive());
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_43;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SailObject_InitCommon(work);
    work->position = *position;
    SetTaskState(work, SailEffectSprite_State_Lit);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x10
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbWater07Bac
	stmia sp, {r3, r6}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	ldr r0, [r4, #0x134]
	mov r1, #0x1c
	strb r1, [r0, #0xa]
	ldr r1, [r4, #0x134]
	mov r2, #7
	mov r0, r4
	strb r2, [r1, #0xb]
	bl SailObject_InitCommon
	add ip, r4, #0x44
	ldmia r5, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	ldr r3, =SailEffectSprite_State_Lit
	mov r0, r4
	str r3, [r4, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes a flash.
NONMATCH_FUNC StageTask *EffectSailFlash__Create(const VecFx32 *position)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_flash.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_17), SailManager__GetArchive());
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_43;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SailObject_InitCommon(work);
    work->position = *position;
    SetTaskState(work, SailEffectSprite_State_Lit);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x11
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbFlashBac
	stmia sp, {r3, r6}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	ldr r0, [r4, #0x134]
	mov r1, #0x1c
	strb r1, [r0, #0xa]
	ldr r1, [r4, #0x134]
	mov r2, #7
	mov r0, r4
	strb r2, [r1, #0xb]
	bl SailObject_InitCommon
	add ip, r4, #0x44
	ldmia r5, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	ldr r3, =SailEffectSprite_State_Lit
	mov r0, r4
	str r3, [r4, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the flash at the muzzle of the player's gun, to the side asked for, shorter the more the ship leans.
NONMATCH_FUNC StageTask *EffectSailFlash2__Create(VecFx32 *position, BOOL right, s32 type)
{
#ifdef NON_MATCHING
    StageTask *playerTask = SailManager__GetWork()->sailPlayer;
    SailPlayer *player    = NULL;
    if (playerTask != NULL)
        player = GetStageTaskWorker(playerTask, SailPlayer);

    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjAction3dNNModelLoad(work, NULL, "sb_flash.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_94), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_flash.nsbca", GetObjectDataWork(OBJDATAWORK_95), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_flash.nsbva", GetObjectDataWork(OBJDATAWORK_96), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_flash.nsbma", GetObjectDataWork(OBJDATAWORK_97), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_flash.nsbtp", GetObjectDataWork(OBJDATAWORK_98), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_MAT_ANIM, work->obj_3d->resources[B3D_RESOURCE_MAT_ANIM], 0, NULL);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_VIS_ANIM, work->obj_3d->resources[B3D_RESOURCE_VIS_ANIM], 0, NULL);
    OBS_ACTION3D_NN_WORK *obj3d = work->obj_3d; // read once: the call below is not given a second look at it
    NNSG3dResTex *texture = NNS_G3dGetTex(obj3d->resources[B3D_RESOURCE_MODEL]);
    AnimatorMDL__SetAnimation(&obj3d->ani, B3D_ANIM_PAT_ANIM, obj3d->resources[B3D_RESOURCE_PAT_ANIM], 0, texture);
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);

    work->userTimer = 0x4000;
    if (right)
        work->userTimer += 0x8000;
    work->userTimer = (u16)work->userTimer;
    work->position  = *position;

    if (player != NULL)
    {
        if (type == 0)
            work->scale.z = 0xB00 - MultiplyFX((0x4000 - MATH_ABS(player->seaAngle2)) >> 3, 0x1200);
        else
            work->scale.z = 0x1000 - MultiplyFX((0x4000 - MATH_ABS(player->seaAngle2)) >> 3, 0x1400);
    }

    SetTaskState(work, SailFlash2_State);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #8
	mov r8, r0
	mov r7, r1
	mov r6, r2
	bl SailManager__GetWork
	ldr r0, [r0, #0x70]
	mov r5, #0
	cmp r0, #0
	ldrne r5, [r0, #0x124]
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x5e
	bl GetObjectFileWork
	mov r9, r0
	bl SailManager__GetArchive
	str r9, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbFlashNsbmd_0
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #0x5f
	bl GetObjectFileWork
	mov r9, r0
	bl SailManager__GetArchive
	str r0, [sp]
	ldr r2, =aSbFlashNsbca
	mov r3, r9
	mov r0, r4
	mov r1, #0
	bl ObjAction3dNNMotionLoad
	mov r0, #0x60
	bl GetObjectFileWork
	mov r9, r0
	bl SailManager__GetArchive
	str r0, [sp]
	ldr r2, =aSbFlashNsbva
	mov r3, r9
	mov r0, r4
	mov r1, #0
	bl ObjAction3dNNMotionLoad
	mov r0, #0x61
	bl GetObjectFileWork
	mov r9, r0
	bl SailManager__GetArchive
	str r0, [sp]
	ldr r2, =aSbFlashNsbma
	mov r3, r9
	mov r0, r4
	mov r1, #0
	bl ObjAction3dNNMotionLoad
	mov r0, #0x62
	bl GetObjectFileWork
	mov r9, r0
	bl SailManager__GetArchive
	str r0, [sp]
	ldr r2, =aSbFlashNsbtp
	mov r3, r9
	mov r0, r4
	mov r1, #0
	bl ObjAction3dNNMotionLoad
	mov r1, #0
	ldr r0, [r4, #0x12c]
	mov r3, r1
	str r1, [sp]
	ldr r2, [r0, #0x148]
	bl AnimatorMDL__SetAnimation
	ldr r0, [r4, #0x12c]
	mov r3, #0
	str r3, [sp]
	ldr r2, [r0, #0x14c]
	mov r1, #1
	bl AnimatorMDL__SetAnimation
	ldr r0, [r4, #0x12c]
	mov r3, #0
	str r3, [sp]
	ldr r2, [r0, #0x158]
	mov r1, #4
	bl AnimatorMDL__SetAnimation
	ldr r9, [r4, #0x12c]
	ldr r0, [r9, #0x144]
	bl NNS_G3dGetTex
	str r0, [sp]
	ldr r2, [r9, #0x150]
	mov r0, r9
	mov r1, #2
	mov r3, #0
	bl AnimatorMDL__SetAnimation
	ldr r1, [r4, #0x24]
	mov r0, r4
	orr r1, r1, #0x20000000
	str r1, [r4, #0x24]
	bl SailObject_InitCommon
	mov r0, #0x4000
	cmp r7, #0
	str r0, [r4, #0x2c]
	ldrne r0, [r4, #0x2c]
	add r3, r4, #0x44
	addne r0, r0, #0x8000
	strne r0, [r4, #0x2c]
	ldr r0, [r4, #0x2c]
	cmp r5, #0
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [r4, #0x2c]
	ldmia r8, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	beq _02162CB8
	add r0, r5, #0x100
	cmp r6, #0
	ldrsh r0, [r0, #0xca]
	mov r1, #0
	bne _02162C7C
	cmp r0, #0
	rsblt r0, r0, #0
	rsb r0, r0, #0x4000
	mov r2, r0, asr #3
	mov r0, #0x1200
	umull r5, r3, r2, r0
	mla r3, r2, r1, r3
	mov r1, r2, asr #0x1f
	mla r3, r1, r0, r3
	adds r2, r5, #0x800
	adc r0, r3, #0
	mov r1, r2, lsr #0xc
	orr r1, r1, r0, lsl #20
	rsb r0, r1, #0xb00
	str r0, [r4, #0x40]
	b _02162CB8
_02162C7C:
	cmp r0, #0
	rsblt r0, r0, #0
	rsb r0, r0, #0x4000
	mov r2, r0, asr #3
	mov r0, #0x1400
	umull r5, r3, r2, r0
	mla r3, r2, r1, r3
	mov r1, r2, asr #0x1f
	mla r3, r1, r0, r3
	adds r2, r5, #0x800
	adc r0, r3, #0
	mov r1, r2, lsr #0xc
	orr r1, r1, r0, lsl #20
	rsb r0, r1, #0x1000
	str r0, [r4, #0x40]
_02162CB8:
	ldr r1, =SailFlash2_State
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Makes the blast of the bazooka, to the side asked for.
NONMATCH_FUNC StageTask *EffectSailBazooka__Create(VecFx32 *position, BOOL right)
{
#ifdef NON_MATCHING
    SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjAction3dNNModelLoad(work, NULL, "sb_bazooka.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_99), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_bazooka.nsbca", GetObjectDataWork(OBJDATAWORK_100), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_bazooka.nsbva", GetObjectDataWork(OBJDATAWORK_101), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_bazooka.nsbtp", GetObjectDataWork(OBJDATAWORK_102), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_VIS_ANIM, work->obj_3d->resources[B3D_RESOURCE_VIS_ANIM], 0, NULL);
    OBS_ACTION3D_NN_WORK *obj3d = work->obj_3d; // read once: the call below is not given a second look at it
    NNSG3dResTex *texture = NNS_G3dGetTex(obj3d->resources[B3D_RESOURCE_MODEL]);
    AnimatorMDL__SetAnimation(&obj3d->ani, B3D_ANIM_PAT_ANIM, obj3d->resources[B3D_RESOURCE_PAT_ANIM], 0, texture);
    SailObject_InitCommon(work);

    work->userTimer = 0x4000;
    if (right)
        work->userTimer += 0x8000;
    work->userTimer = (u16)work->userTimer;
    work->dir.x     = 0x4000;
    work->position  = *position;
    work->scale.x = work->scale.y = work->scale.z = 0x800;

    SetTaskState(work, SailBazooka_State);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r6, r0
	mov r5, r1
	bl SailManager__GetWork
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x63
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	str r0, [sp, #4]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbBazookaNsbmd_0
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #0x64
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	mov r3, r7
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbBazookaNsbca
	bl ObjAction3dNNMotionLoad
	mov r0, #0x65
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	mov r3, r7
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbBazookaNsbva
	bl ObjAction3dNNMotionLoad
	mov r0, #0x66
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	mov r3, r7
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbBazookaNsbtp
	bl ObjAction3dNNMotionLoad
	ldr r0, [r4, #0x12c]
	mov r1, #0
	str r1, [sp]
	ldr r2, [r0, #0x148]
	mov r3, r1
	bl AnimatorMDL__SetAnimation
	ldr r0, [r4, #0x12c]
	mov r3, #0
	str r3, [sp]
	mov r1, #4
	ldr r2, [r0, #0x158]
	bl AnimatorMDL__SetAnimation
	ldr r7, [r4, #0x12c]
	ldr r0, [r7, #0x144]
	bl NNS_G3dGetTex
	str r0, [sp]
	ldr r2, [r7, #0x150]
	mov r0, r7
	mov r1, #2
	mov r3, #0
	bl AnimatorMDL__SetAnimation
	mov r0, r4
	bl SailObject_InitCommon
	mov r0, #0x4000
	str r0, [r4, #0x2c]
	cmp r5, #0
	ldrne r0, [r4, #0x2c]
	mov r1, #0x4000
	addne r0, r0, #0x8000
	strne r0, [r4, #0x2c]
	ldr r0, [r4, #0x2c]
	add r3, r4, #0x44
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [r4, #0x2c]
	strh r1, [r4, #0x30]
	ldmia r6, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, #0x800
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	ldr r1, =SailBazooka_State
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Fires one of the player's cannon balls, bigger and stronger the longer it was charged.
NONMATCH_FUNC void EffectEffectSailBullet2__Create(StageTask *parent, fx32 charge)
{
#ifdef NON_MATCHING
    SailPlayer *player = GetStageTaskWorker(parent, SailPlayer);
    fx32 scale         = FLOAT_TO_FX32(1.0);
    fx32 size          = 0x4000;
    s32 power          = 0xC00;

    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));
    StageTask__InitSeqPlayer(work);

    s32 level = charge < 0x60000 ? 0 : (charge < 0x120000 ? 1 : 2);

    switch (level)
    {
        default:
    ObjAction3dNNModelLoad(work, NULL, "sb_bullet1.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_115), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_bullet1.nsbca", GetObjectDataWork(OBJDATAWORK_116), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
            work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            work->userWork = 1;
            SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x71, NULL);
            break;

        case 1:
    ObjAction3dNNModelLoad(work, NULL, "sb_bullet2.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_117), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_bullet2.nsbca", GetObjectDataWork(OBJDATAWORK_118), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
            work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            scale = 0x4000;
            size  = 0x5000;
            power = 0x9000;
            work->userWork = 4;
            SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x72, NULL);
            break;

        case 2:
    ObjAction3dNNModelLoad(work, NULL, "sb_bullet3.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_119), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_bullet3.nsbca", GetObjectDataWork(OBJDATAWORK_120), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
            work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            work->userWork = 0xFFFF;
            scale = 0x8000;
            size  = 0x6000;
            power = 0x10000;
            SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x73, NULL);
            break;
    }

    if (player->upgradeLevel >= 2)
        power += power >> 1;

    SailObject_InitCommon(work);
    work->position = parent->position;
    work->position.y -= 0x800;
    work->userFlag |= 1;
    work->scale.x = work->scale.y = work->scale.z = scale;

    SailObject_InitColliderForCommon(work, &worker->collider[0], 1);
    SailObject_InitColliderBox(work, 1, size, NULL);
    worker->collider[0].hitCheck.box.size.z = 0xC00;
    worker->collider[0].flags |= SAILCOLLIDER_FLAG_400;
    worker->collider[0].flags |= SAILCOLLIDER_FLAG_800;
    worker->collider[0].flags |= SAILCOLLIDER_FLAG_10;
    worker->collider[0].atkPower = power;
    StageTask__SetParent(work, parent, 0);

    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    VecFx32 ahead;
    ahead.x = MultiplyFX(SinFX((s32)voyageManager->angle), -0xA00);
    ahead.z = MultiplyFX(CosFX((s32)voyageManager->angle), -0xA00);
    worker->voyageVelocity.z = 0x4C00;

    fx32 x      = parent->position.x - ahead.x;
    fx32 z      = parent->position.z - ahead.z;
    x           = MATH_ABS(x);
    z           = MATH_ABS(z);
    fx32 length = x > z ? MultiplyFX(x, 0xF5E) + MultiplyFX(z, 0x65D) : MultiplyFX(z, 0xF5E) + MultiplyFX(x, 0x65D);

    worker->voyagePosition.x = length;
    worker->voyagePosition.y = -0x800;
    worker->voyagePosition.z = voyageManager->voyagePos - 0x1000;

    ahead   = parent->position;
    ahead.y = 0;

    VecFx32 side = { 0 };
    side.x       = MultiplyFX(FLOAT_TO_FX32(1.0), CosFX((s32)(u16)-voyageManager->angle));
    side.z       = MultiplyFX(FLOAT_TO_FX32(1.0), SinFX((s32)(u16)-voyageManager->angle));

    if (VEC_DotProduct(&ahead, &side) < 0)
        worker->voyagePosition.x = -worker->voyagePosition.x;

    SetTaskState(work, SailBullet2_State);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x20
	mov r8, #0xc00
	mov r10, r0
	mov r9, r1
	add r0, r8, #0x410
	mov r1, #1
	ldr r11, [r10, #0x124]
	mov r6, #0x1000
	mov r7, #0x4000
	bl CreateStageTaskEx_
	mov r4, r0
	mov r1, #2
	bl StageTask__SetType
	mov r0, r4
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r5, r0
	mov r0, r4
	bl StageTask__InitSeqPlayer
	cmp r9, #0x60000
	movlt r0, #0
	blt _02162EF4
	cmp r9, #0x120000
	movlt r0, #1
	movge r0, #2
_02162EF4:
	cmp r0, #1
	beq _02162F98
	cmp r0, #2
	beq _02163038
	mov r0, #0x73
	bl GetObjectFileWork
	mov r9, r0
	bl SailManager__GetArchive
	str r9, [sp]
	str r0, [sp, #4]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbBullet1Nsbmd_0
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #0x74
	bl GetObjectFileWork
	mov r9, r0
	bl SailManager__GetArchive
	mov r3, r9
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbBullet1Nsbca
	bl ObjAction3dNNMotionLoad
	ldr r0, [r4, #0x12c]
	mov r1, #0
	str r1, [sp]
	ldr r2, [r0, #0x148]
	mov r3, r1
	bl AnimatorMDL__SetAnimation
	ldr r1, [r4, #0x20]
	mov r0, #1
	orr r1, r1, #4
	str r1, [r4, #0x20]
	str r0, [r4, #0x28]
	ldr r0, [r4, #0x138]
	mov r1, #0x71
	mov r2, #0
	bl SailAudio__PlaySpatialSequence
	b _021630D4
_02162F98:
	mov r0, #0x75
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	str r6, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbBullet2Nsbmd_0
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #0x76
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbBullet2Nsbca
	bl ObjAction3dNNMotionLoad
	ldr r0, [r4, #0x12c]
	mov r1, #0
	str r1, [sp]
	ldr r2, [r0, #0x148]
	mov r3, r1
	bl AnimatorMDL__SetAnimation
	ldr r0, [r4, #0x20]
	mov r6, #0x4000
	orr r0, r0, #4
	str r0, [r4, #0x20]
	mov r7, #0x5000
	mov r8, #0x9000
	mov r0, #4
	str r0, [r4, #0x28]
	ldr r0, [r4, #0x138]
	mov r1, #0x72
	mov r2, #0
	bl SailAudio__PlaySpatialSequence
	b _021630D4
_02163038:
	mov r0, #0x77
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	str r6, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbBullet3Nsbmd_0
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #0x78
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r3, r6
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbBullet3Nsbca
	bl ObjAction3dNNMotionLoad
	ldr r0, [r4, #0x12c]
	mov r1, #0
	str r1, [sp]
	ldr r2, [r0, #0x148]
	mov r3, r1
	bl AnimatorMDL__SetAnimation
	ldr r1, [r4, #0x20]
	ldr r0, =0x0000FFFF
	orr r1, r1, #4
	str r1, [r4, #0x20]
	str r0, [r4, #0x28]
	mov r6, #0x8000
	mov r7, #0x6000
	mov r8, #0x10000
	ldr r0, [r4, #0x138]
	mov r1, #0x73
	mov r2, #0
	bl SailAudio__PlaySpatialSequence
_021630D4:
	add r0, r11, #0x100
	ldrh r0, [r0, #0xce]
	cmp r0, #2
	mov r0, r4
	addhs r8, r8, r8, asr #1
	bl SailObject_InitCommon
	add r0, r10, #0x44
	add r3, r4, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r4, #0x48]
	mov r0, r4
	sub r1, r1, #0x800
	str r1, [r4, #0x48]
	ldr r2, [r4, #0x24]
	add r1, r5, #0x28
	orr r2, r2, #1
	str r2, [r4, #0x24]
	str r6, [r4, #0x38]
	str r6, [r4, #0x3c]
	mov r2, #1
	str r6, [r4, #0x40]
	bl SailObject_InitColliderForCommon
	mov r2, r7
	mov r0, r4
	mov r1, #1
	mov r3, #0
	bl SailObject_InitColliderBox
	mov r0, #0xc00
	str r0, [r5, #0x58]
	ldrh r2, [r5, #0x9c]
	mov r0, r4
	mov r1, r10
	orr r2, r2, #0x400
	strh r2, [r5, #0x9c]
	ldrh r3, [r5, #0x9c]
	mov r2, #0
	orr r3, r3, #0x800
	strh r3, [r5, #0x9c]
	ldrh r3, [r5, #0x9c]
	orr r3, r3, #0x10
	strh r3, [r5, #0x9c]
	str r8, [r5, #0x98]
	bl StageTask__SetParent
	bl SailManager__GetWork
	ldr r3, [r0, #0x98]
	mov r1, #0xa00
	ldrh r6, [r3, #0x34]
	ldr r0, =FX_SinCosTable_
	mvn r2, #0
	mov r6, r6, asr #4
	mov r6, r6, lsl #2
	ldrsh r8, [r0, r6]
	rsb r1, r1, #0
	mov r6, #0x4c00
	umull r11, r9, r8, r1
	mla r9, r8, r2, r9
	mov r7, r8, asr #0x1f
	adds r8, r11, #0x800
	mla r9, r7, r1, r9
	adc r7, r9, #0
	mov r8, r8, lsr #0xc
	orr r8, r8, r7, lsl #20
	str r8, [sp, #0x14]
	ldrh r7, [r3, #0x34]
	ldr ip, =0x00000F5E
	mov r7, r7, asr #4
	mov r7, r7, lsl #1
	add r7, r7, #1
	mov r7, r7, lsl #1
	ldrsh r7, [r0, r7]
	umull r9, r8, r7, r1
	mla r8, r7, r2, r8
	mov r0, r7, asr #0x1f
	mla r8, r0, r1, r8
	adds r1, r9, #0x800
	adc r0, r8, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [sp, #0x1c]
	str r6, [r5, #0x184]
	ldr r2, [r10, #0x4c]
	ldr r0, [sp, #0x1c]
	ldr r1, [r10, #0x44]
	sub r2, r2, r0
	ldr r0, [sp, #0x14]
	ldr r6, =0x0000065D
	subs r1, r1, r0
	rsbmi r1, r1, #0
	cmp r2, #0
	rsblt r2, r2, #0
	cmp r1, r2
	mov r7, #0
	ble _02163294
	umull r0, r11, r1, ip
	mla r11, r1, r7, r11
	umull r9, r8, r2, r6
	mla r8, r2, r7, r8
	mov r1, r1, asr #0x1f
	mov r2, r2, asr #0x1f
	adds r0, r0, #0x800
	mla r11, r1, ip, r11
	adc r11, r11, #0
	adds r1, r9, #0x800
	mla r8, r2, r6, r8
	mov r0, r0, lsr #0xc
	adc r2, r8, #0
	mov r1, r1, lsr #0xc
	orr r0, r0, r11, lsl #20
	orr r1, r1, r2, lsl #20
	add r1, r0, r1
	b _021632D8
_02163294:
	umull r0, r11, r2, ip
	mla r11, r2, r7, r11
	umull r9, r8, r1, r6
	mla r8, r1, r7, r8
	mov r2, r2, asr #0x1f
	mov r1, r1, asr #0x1f
	adds r0, r0, #0x800
	mla r11, r2, ip, r11
	adc r11, r11, #0
	adds r2, r9, #0x800
	mla r8, r1, r6, r8
	mov r0, r0, lsr #0xc
	adc r1, r8, #0
	mov r2, r2, lsr #0xc
	orr r0, r0, r11, lsl #20
	orr r2, r2, r1, lsl #20
	add r1, r0, r2
_021632D8:
	mov r0, #0x800
	str r1, [r5, #0x170]
	rsb r0, r0, #0
	str r0, [r5, #0x174]
	ldr r0, [r3, #0x44]
	mov r7, #0
	sub r0, r0, #0x1000
	str r0, [r5, #0x178]
	add r6, sp, #0x14
	str r7, [sp, #8]
	str r7, [sp, #0xc]
	str r7, [sp, #0x10]
	add r0, r10, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r6, {r0, r1, r2}
	str r7, [sp, #0x18]
	ldrh r0, [r3, #0x34]
	ldr r2, =FX_SinCosTable_
	mov r7, #0x800
	rsb r0, r0, #0
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r0, r0, lsl #1
	add r0, r0, #1
	mov r0, r0, lsl #1
	ldrsh r8, [r2, r0]
	mov r0, r6
	add r1, sp, #8
	mov r6, r8, asr #0x1f
	mov r6, r6, lsl #0xc
	adds r9, r7, r8, lsl #12
	orr r6, r6, r8, lsr #20
	adc r6, r6, #0
	mov r8, r9, lsr #0xc
	orr r8, r8, r6, lsl #20
	str r8, [sp, #8]
	ldrh r3, [r3, #0x34]
	rsb r3, r3, #0
	mov r3, r3, lsl #0x10
	mov r3, r3, lsr #0x10
	mov r3, r3, lsl #0x10
	mov r3, r3, lsr #0x10
	mov r3, r3, asr #4
	mov r3, r3, lsl #2
	ldrsh r3, [r2, r3]
	mov r2, r3, asr #0x1f
	mov r2, r2, lsl #0xc
	adds r6, r7, r3, lsl #12
	orr r2, r2, r3, lsr #20
	adc r2, r2, #0
	mov r3, r6, lsr #0xc
	orr r3, r3, r2, lsl #20
	str r3, [sp, #0x10]
	bl VEC_DotProduct
	cmp r0, #0
	ldrlt r0, [r5, #0x170]
	ldr r1, =SailBullet2_State
	rsblt r0, r0, #0
	strlt r0, [r5, #0x170]
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Makes the water around a cannon ball's path.
NONMATCH_FUNC StageTask *EffectSailWater09__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILEFFECT_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjAction3dNNModelLoad(work, NULL, "sb_water09.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_109), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_water09.nsbca", GetObjectDataWork(OBJDATAWORK_110), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_water09.nsbta", GetObjectDataWork(OBJDATAWORK_111), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_TEX_ANIM, work->obj_3d->resources[B3D_RESOURCE_TEX_ANIM], 0, NULL);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    SailObject_InitCommon(work);
    StageTask__SetParent(work, parent, 0);
    work->scale.x = work->scale.y = work->scale.z = 0x300;
    SetTaskState(work, SailWater09_State);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r6, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x6d
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	str r5, [sp]
	str r0, [sp, #4]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbWater09Nsbmd_0
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #0x6e
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	mov r3, r5
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbWater09Nsbca
	bl ObjAction3dNNMotionLoad
	mov r0, #0x6f
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	mov r3, r5
	str r0, [sp]
	mov r0, r4
	mov r1, #0
	ldr r2, =aSbWater09Nsbta
	bl ObjAction3dNNMotionLoad
	ldr r0, [r4, #0x12c]
	mov r1, #0
	str r1, [sp]
	ldr r2, [r0, #0x148]
	mov r3, r1
	bl AnimatorMDL__SetAnimation
	ldr r0, [r4, #0x12c]
	mov r3, #0
	str r3, [sp]
	mov r1, #3
	ldr r2, [r0, #0x154]
	bl AnimatorMDL__SetAnimation
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #4
	str r1, [r4, #0x20]
	bl SailObject_InitCommon
	mov r1, r6
	mov r0, r4
	mov r2, #0
	bl StageTask__SetParent
	mov r0, #0x300
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	ldr r1, =SailWater09_State
	str r0, [r4, #0x40]
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Lasts a few frames, hurting from the third on.
NONMATCH_FUNC void SailExplosionHazard_State(StageTask *work)
{
#ifdef NON_MATCHING
    if (work->userTimer == 2)
        work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;

    work->userTimer++;
    if (work->userTimer > 4)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	ldr r1, [r0, #0x2c]
	cmp r1, #2
	ldreq r1, [r0, #0x18]
	biceq r1, r1, #2
	streq r1, [r0, #0x18]
	ldr r1, [r0, #0x2c]
	add r1, r1, #1
	str r1, [r0, #0x2c]
	cmp r1, #4
	ldrgt r1, [r0, #0x18]
	orrgt r1, r1, #4
	strgt r1, [r0, #0x18]
	bx lr
// clang-format on
#endif
}

// Keeps the fire burning where it was aimed, turning with the course.
NONMATCH_FUNC void SailPlayerWeaponFlame_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    if (work->parentObj == NULL)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    if ((s16)voyageManager->angleMove != 0)
    {
        MtxFx33 rotation;
        MTX_RotY33(&rotation, SinFX((s32)(u16)(s16)voyageManager->angleMove), CosFX((s32)(u16)(s16)voyageManager->angleMove));
        MTX_MultVec33(&work->position, &rotation, &work->position);
    }

    if (work->userTimer < 69 && (work->userTimer & 0xF) == 0)
    {
        StageTask *fire = EffectSailFire__Create(&work->position);
        fire->scale.x = fire->scale.y = fire->scale.z = MultiplyFX(fire->scale.x, 0xC00);
    }

    if ((work->userTimer & 7) == 0)
    {
        StageTask__GetCollider(work, 1)->flag &= ~OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME;
        SailManager__AddPlayerWeaponTask(work);
    }

    if (work->userTimer == 0)
        SailManager__AddPlayerWeaponTask(work);

    work->userTimer++;
    if (work->userTimer > 79)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x24
	mov r4, r0
	bl SailManager__GetWork
	ldr r1, [r4, #0x11c]
	ldr r0, [r0, #0x98]
	cmp r1, #0
	bne _021635A0
	ldr r0, [r4, #0x18]
	add sp, sp, #0x24
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r3, r4, pc}
_021635A0:
	ldrsh r0, [r0, #0x38]
	cmp r0, #0
	beq _021635F4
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
	add r0, r4, #0x44
	add r1, sp, #0
	mov r2, r0
	bl MTX_MultVec33
_021635F4:
	ldr r0, [r4, #0x2c]
	cmp r0, #0x45
	bge _02163648
	tst r0, #0xf
	bne _02163648
	add r0, r4, #0x44
	bl EffectSailFire__Create
	ldr r3, [r0, #0x38]
	mov r1, #0xc00
	umull lr, ip, r3, r1
	mov r2, #0
	adds lr, lr, #0x800
	mla ip, r3, r2, ip
	mov r2, r3, asr #0x1f
	mla ip, r2, r1, ip
	adc r1, ip, #0
	mov r2, lr, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r0, #0x38]
	str r2, [r0, #0x3c]
	str r2, [r0, #0x40]
_02163648:
	ldr r0, [r4, #0x2c]
	tst r0, #7
	bne _02163674
	mov r0, r4
	mov r1, #1
	bl StageTask__GetCollider
	ldr r1, [r0, #0x18]
	bic r1, r1, #0x200
	str r1, [r0, #0x18]
	mov r0, r4
	bl SailManager__AddPlayerWeaponTask
_02163674:
	ldr r0, [r4, #0x2c]
	cmp r0, #0
	bne _02163688
	mov r0, r4
	bl SailManager__AddPlayerWeaponTask
_02163688:
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	str r0, [r4, #0x2c]
	cmp r0, #0x4f
	ldrgt r0, [r4, #0x18]
	orrgt r0, r0, #4
	strgt r0, [r4, #0x18]
	add sp, sp, #0x24
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Splashes where the bullet fell if it hit nothing, which breaks the combo.
NONMATCH_FUNC void SailPlayerWeaponBullet_State(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *parent  = work->parentObj;
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    if (parent == NULL || (work->flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) != 0)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    SailPlayer *player = GetStageTaskWorker(parent, SailPlayer);

    if (work->userTimer == 0)
        SailManager__AddPlayerWeaponTask(work);

    work->userTimer++;
    if (work->userTimer <= 1)
        return;

    if ((StageTask__GetCollider(work, 1)->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) == 0)
    {
        SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x18, &worker->camPos);

        if ((work->userFlag & 0x10) == 0)
            player->scoreComboCurrent = 0;

        StageTask *splash = EffectSailWater07__Create(&worker->camPos);
        splash->scale.x = splash->scale.y = splash->scale.z = MultiplyFX(splash->scale.x, 0xC00);
    }

    work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r2, [r6, #0x11c]
	ldr r4, [r6, #0x124]
	cmp r2, #0
	beq _021636D4
	ldr r1, [r6, #0x18]
	tst r1, #2
	beq _021636E4
_021636D4:
	ldr r0, [r6, #0x18]
	orr r0, r0, #4
	str r0, [r6, #0x18]
	ldmia sp!, {r4, r5, r6, pc}
_021636E4:
	ldr r1, [r6, #0x2c]
	ldr r5, [r2, #0x124]
	cmp r1, #0
	bne _021636F8
	bl SailManager__AddPlayerWeaponTask
_021636F8:
	ldr r0, [r6, #0x2c]
	add r0, r0, #1
	str r0, [r6, #0x2c]
	cmp r0, #1
	ldmleia sp!, {r4, r5, r6, pc}
	mov r0, r6
	mov r1, #1
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x200
	bne _02163788
	ldr r0, [r6, #0x138]
	add r2, r4, #0x10
	mov r1, #0x18
	bl SailAudio__PlaySpatialSequence
	ldr r0, [r6, #0x24]
	tst r0, #0x10
	addeq r0, r5, #0x100
	moveq r1, #0
	streqh r1, [r0, #0xc4]
	add r0, r4, #0x10
	bl EffectSailWater07__Create
	ldr r3, [r0, #0x38]
	mov r1, #0xc00
	umull r5, r4, r3, r1
	mov r2, #0
	mla r4, r3, r2, r4
	mov r2, r3, asr #0x1f
	mla r4, r2, r1, r4
	adds r5, r5, #0x800
	adc r1, r4, #0
	mov r2, r5, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r0, #0x38]
	str r2, [r0, #0x3c]
	str r2, [r0, #0x40]
_02163788:
	ldr r0, [r6, #0x18]
	orr r0, r0, #4
	str r0, [r6, #0x18]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Turns the torpedo's line of attack towards the stylus while it is held.
NONMATCH_FUNC void SailPlayerWeaponTorpedo_State(StageTask *work)
{
#ifdef NON_MATCHING
    if (work->parentObj == NULL)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    SailPlayer *player = GetStageTaskWorker(work->parentObj, SailPlayer);
    if ((player->touchFlags & 1) == 0)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    VecFx32 lineStart;
    VecFx32 lineEnd;
    NNS_G3dScrPosToWorldLine(player->touchOn.x, player->touchOn.y, &lineStart, &lineEnd);

    work->position   = lineStart;
    work->position.y = -work->position.y;

    VecFx32 zero = { 0 };
    VecFx32 line;
    VEC_Subtract(&lineEnd, &lineStart, &line);
    SailObject_InitColliderLine(work, 1, FLOAT_TO_FX32(1.0), &zero, &line, NULL);
    SailManager__AddPlayerWeaponTask(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #0x38
	mov r4, r0
	ldr r0, [r4, #0x11c]
	cmp r0, #0
	bne _021637C4
	ldr r0, [r4, #0x18]
	add sp, sp, #0x38
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
_021637C4:
	ldr r0, [r0, #0x124]
	add r1, r0, #0x200
	ldrh r0, [r1, #0x3c]
	tst r0, #1
	bne _021637EC
	ldr r0, [r4, #0x18]
	add sp, sp, #0x38
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
_021637EC:
	ldrh r0, [r1, #0x30]
	ldrh r1, [r1, #0x32]
	add r2, sp, #0x2c
	add r3, sp, #0x20
	bl NNS_G3dScrPosToWorldLine
	add ip, sp, #0x2c
	add r3, r4, #0x44
	ldmia ip, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r4, #0x48]
	add r0, sp, #0x20
	rsb r3, r1, #0
	str r3, [r4, #0x48]
	mov r3, #0
	add r2, sp, #8
	mov r1, ip
	str r3, [sp, #0x14]
	str r3, [sp, #0x18]
	str r3, [sp, #0x1c]
	bl VEC_Subtract
	add r0, sp, #8
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	add r3, sp, #0x14
	mov r0, r4
	mov r1, #1
	mov r2, #0x1000
	bl SailObject_InitColliderLine
	mov r0, r4
	bl SailManager__AddPlayerWeaponTask
	add sp, sp, #0x38
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Flies until it hits something or the water.
NONMATCH_FUNC void SailPlayerWeaponShell_State(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *parent = work->parentObj;

    if (parent == NULL || (work->flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) != 0)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    SailPlayer *player = GetStageTaskWorker(parent, SailPlayer);
    SailManager__AddPlayerWeaponTask(work);

    if ((StageTask__GetCollider(work, 1)->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) == 0)
    {
        if (work->position.y <= 0)
            return;

        SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x1C, &work->position);

        if ((work->userFlag & 0x10) == 0)
            player->scoreComboCurrent = 0;

        work->position.y = 0;
        EffectSailWater08__Create(&work->position);
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r2, [r4, #0x11c]
	cmp r2, #0
	beq _02163890
	ldr r1, [r4, #0x18]
	tst r1, #2
	beq _021638A0
_02163890:
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_021638A0:
	ldr r5, [r2, #0x124]
	bl SailManager__AddPlayerWeaponTask
	mov r0, r4
	mov r1, #1
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x200
	bne _02163910
	ldr r0, [r4, #0x48]
	cmp r0, #0
	ldmleia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x138]
	add r2, r4, #0x44
	mov r1, #0x1c
	bl SailAudio__PlaySpatialSequence
	ldr r0, [r4, #0x24]
	tst r0, #0x10
	addeq r0, r5, #0x100
	moveq r1, #0
	streqh r1, [r0, #0xc4]
	mov r0, #0
	str r0, [r4, #0x48]
	add r0, r4, #0x44
	bl EffectSailWater08__Create
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_02163910:
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Follows the object until it takes off or starts another trick.
NONMATCH_FUNC void SailTrick2_State(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *parent = work->parentObj;

    if (parent == NULL)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    SailObject_HandleParentFollow(work);
    SailObject_ApplyRotation(work);

    if (work->userWork != parent->userWork || (parent->moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r5, [r4, #0x11c]
	cmp r5, #0
	bne _02163944
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_02163944:
	bl SailObject_HandleParentFollow
	mov r0, r4
	bl SailObject_ApplyRotation
	ldr r1, [r4, #0x28]
	ldr r0, [r5, #0x28]
	cmp r1, r0
	bne _0216396C
	ldr r0, [r5, #0x1c]
	tst r0, #1
	ldmeqia sp!, {r3, r4, r5, pc}
_0216396C:
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Follows the player for as long as the move lasts.
NONMATCH_FUNC void SailTrick4_State(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *parent = work->parentObj;

    if (parent == NULL)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    SailPlayer *player = GetStageTaskWorker(parent, SailPlayer);
    SailObject_HandleParentFollow(work);
    SailObject_ApplyRotation(work);

    if ((s16)player->field_1F8 == 0)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    if (work->userWork != player->action)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r1, [r4, #0x11c]
	cmp r1, #0
	bne _021639A0
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_021639A0:
	ldr r5, [r1, #0x124]
	bl SailObject_HandleParentFollow
	mov r0, r4
	bl SailObject_ApplyRotation
	add r0, r5, #0x100
	ldrsh r1, [r0, #0xf8]
	cmp r1, #0
	bne _021639D0
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_021639D0:
	ldrh r0, [r0, #0xc0]
	ldr r1, [r4, #0x28]
	cmp r1, r0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Plays once beside the object, and lets it go if it leaves the water.
NONMATCH_FUNC void SailWaterSplash2_State(StageTask *work)
{
#ifdef NON_MATCHING
    if ((work->displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;

    StageTask *parent = work->parentObj;
    if (parent == NULL)
        return;

    SailObject_HandleParentFollow(work);
    SailObject_ApplyRotation(work);

    if ((parent->moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) == 0)
        work->parentObj = NULL;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x20]
	tst r0, #8
	ldrne r0, [r5, #0x18]
	orrne r0, r0, #4
	strne r0, [r5, #0x18]
	ldr r4, [r5, #0x11c]
	cmp r4, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl SailObject_HandleParentFollow
	mov r0, r5
	bl SailObject_ApplyRotation
	ldr r0, [r4, #0x1c]
	tst r0, #1
	moveq r0, #0
	streq r0, [r5, #0x11c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Removes the word after a moment.
NONMATCH_FUNC void SailTrickMark_State(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer++;
    if (work->userTimer > 24)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	ldr r1, [r0, #0x2c]
	add r1, r1, #1
	str r1, [r0, #0x2c]
	cmp r1, #0x18
	ldrgt r1, [r0, #0x18]
	orrgt r1, r1, #4
	strgt r1, [r0, #0x18]
	bx lr
// clang-format on
#endif
}

// Follows the ship while it boosts.
NONMATCH_FUNC void SailBoost_State(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *parent = work->parentObj;

    if (parent == NULL)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    SailObject_HandleParentFollow(work);
    SailObject_ApplyRotation(work);

    if ((work->displayFlag & DISPLAY_FLAG_DISABLE_LOOPING) != 0)
    {
        if ((parent->userFlag & 1) == 0)
            work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    if ((work->displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r5, [r4, #0x11c]
	cmp r5, #0
	bne _02163A80
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_02163A80:
	bl SailObject_HandleParentFollow
	mov r0, r4
	bl SailObject_ApplyRotation
	ldr r0, [r4, #0x20]
	tst r0, #4
	beq _02163AB0
	ldr r0, [r5, #0x24]
	tst r0, #1
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #4
	streq r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_02163AB0:
	tst r0, #8
	ldrne r0, [r4, #0x18]
	orrne r0, r0, #4
	strne r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Spreads the ring once, then plays its fading animations.
NONMATCH_FUNC void SailCircle_State(StageTask *work)
{
#ifdef NON_MATCHING
    if ((work->colliderList[1]->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) != 0)
        work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;

    if (work->userWork != 0)
    {
        if ((work->displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
            work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    work->userTimer++;
    if (work->userTimer <= 60)
        return;

    AnimatorMDL__SetResource(&work->obj_3d->ani, work->obj_3d->resources[B3D_RESOURCE_MODEL], 1, FALSE, FALSE);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 1, NULL);
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_MAT_ANIM, work->obj_3d->resources[B3D_RESOURCE_MAT_ANIM], 1, NULL);
    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
    work->userWork = 1;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	ldr r0, [r4, #0x148]
	ldr r0, [r0, #0x18]
	tst r0, #0x200
	ldrne r0, [r4, #0x18]
	orrne r0, r0, #2
	strne r0, [r4, #0x18]
	ldr r0, [r4, #0x28]
	cmp r0, #0
	beq _02163B10
	ldr r0, [r4, #0x20]
	add sp, sp, #4
	tst r0, #8
	ldrne r0, [r4, #0x18]
	orrne r0, r0, #4
	strne r0, [r4, #0x18]
	ldmia sp!, {r3, r4, pc}
_02163B10:
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	cmp r0, #0x3c
	addle sp, sp, #4
	str r0, [r4, #0x2c]
	ldmleia sp!, {r3, r4, pc}
	ldr r0, [r4, #0x12c]
	mov r3, #0
	str r3, [sp]
	ldr r1, [r0, #0x144]
	mov r2, #1
	bl AnimatorMDL__SetResource
	ldr r0, [r4, #0x12c]
	mov r1, #0
	str r1, [sp]
	ldr r2, [r0, #0x148]
	mov r3, #1
	bl AnimatorMDL__SetAnimation
	mov r1, #1
	ldr r0, [r4, #0x12c]
	mov r2, #0
	str r2, [sp]
	ldr r2, [r0, #0x14c]
	mov r3, r1
	bl AnimatorMDL__SetAnimation
	ldr r1, [r4, #0x20]
	mov r0, #1
	bic r1, r1, #4
	str r1, [r4, #0x20]
	str r0, [r4, #0x28]
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Draws each line of speed as it comes from far ahead, and starts new ones.
NONMATCH_FUNC void EffectUnknown2161638__Main(void)
{
#ifdef NON_MATCHING
    SailSpeedLines *work = TaskGetWorkCurrent(SailSpeedLines);

    VecFx32 scale       = { FLOAT_TO_FX32(1.0), FLOAT_TO_FX32(1.0), FLOAT_TO_FX32(1.0) };
    VecFx32 translation = { 0 };

    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;
    u16 angle                        = voyageManager->angle;
    u16 lineAngle                    = angle + ((s16)voyageManager->angleMove << 2);

    MtxFx33 rotation;
    MTX_Identity33(&rotation);
    NNS_G3dGlbSetBaseScale(&scale);
    NNS_G3dGlbSetBaseRot(&rotation);
    NNS_G3dGlbSetBaseTrans(&translation);
    NNS_G3dGlbFlushP();

    u32 param = 0x20000000;
    NNS_G3dGeBufferOP_N(G3OP_TEXIMAGE_PARAM, &param, 1);

    VecFx32 far;
    far.x = MultiplyFX(SinFX((s32)lineAngle), -0x96000);
    far.y = -0x1000;
    far.z = MultiplyFX(CosFX((s32)lineAngle), -0x96000);

    BOOL drawn = FALSE;
    for (u16 i = 0; i < SAILEFFECT_SPEEDLINE_COUNT; i++)
    {
        if (work->age[i] == 0)
        {
            if (work->player != NULL && (work->timer >> 1) == (i >> 2))
            {
                u16 around   = ObjDispRand();
                work->x[i]   = MultiplyFX(SinFX((s32)around), 0x2000);
                work->y[i]   = MultiplyFX(CosFX((s32)around), 0x2000) + 0x2800;
                work->age[i] = 112;
            }
        }
        else
        {
            VecFx32 near;
            near.x = MultiplyFX(work->x[i], CosFX((s32)(u16)-angle));
            near.z = MultiplyFX(work->x[i], SinFX((s32)(u16)-angle));
            near.y = work->y[i];

            VecFx32 between;
            VEC_Subtract(&near, &far, &between);
            work->age[i] += 3;

            VecFx32 start;
            VecFx32 end;
            start.x = far.x + (between.x >> 7) * (work->age[i] + 6);
            start.y = far.y + (between.y >> 7) * (work->age[i] + 6);
            start.z = far.z + (between.z >> 7) * (work->age[i] + 6);
            end.x   = far.x + (between.x >> 7) * work->age[i];
            end.y   = far.y + (between.y >> 7) * work->age[i];
            end.z   = far.z + (between.z >> 7) * work->age[i];
            VecMath__DrawLine(&end, &start, 0x7FFF);
            drawn = TRUE;

            if (work->age[i] >= 144)
                work->age[i] = 0;
        }
    }

    work->timer++;
    if (work->timer >= 16)
        work->timer = 0;

    if (work->player != NULL)
    {
        if ((work->player->userFlag & 1) != 0)
            return;

        if ((work->player->userFlag & 0x80) == 0)
            work->player = NULL;

        return;
    }

    if (!drawn)
        DestroyCurrentTask();
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x7c
	bl GetCurrentTaskWork_
	ldr r1, =_0218BC4C
	mov r5, r0
	add r3, sp, #0x64
	ldmia r1, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r0, sp, #0x70
	mov r8, #0
	str r8, [r0]
	str r8, [r0, #4]
	str r8, [r0, #8]
	bl SailManager__GetWork
	ldr r1, [r0, #0x98]
	add r0, sp, #0x40
	ldrh r6, [r1, #0x34]
	ldrsh r1, [r1, #0x38]
	add r1, r6, r1, lsl #2
	mov r1, r1, lsl #0x10
	mov r4, r1, lsr #0x10
	bl MTX_Identity33_
	add r0, sp, #0x64
	bl NNS_G3dGlbSetBaseScale
	ldr r1, =NNS_G3dGlb+0x000000BC
	add r0, sp, #0x40
	bl MI_Copy36B
	ldr r1, =NNS_G3dGlb
	add r0, sp, #0x70
	ldr r2, [r1, #0xfc]
	bic r2, r2, #0xa4
	str r2, [r1, #0xfc]
	bl NNS_G3dGlbSetBaseTrans
	bl NNS_G3dGlbFlushP
	mov r0, #0x20000000
	str r0, [sp, #0xc]
	mov r0, #0x2a
	add r1, sp, #0xc
	mov r2, #1
	bl NNS_G3dGeBufferOP_N
	mov r0, r4, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	rsb r0, r6, #0
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r2, r0, lsl #1
	add r0, r1, #1
	mov r3, r1, lsl #1
	mov r1, r0, lsl #1
	ldr r4, =FX_SinCosTable_
	mvn r0, #0
	str r0, [sp, #8]
	mov r0, #0x800
	ldrsh r10, [r4, r3]
	ldrsh r7, [r4, r1]
	sub r0, r0, #0x1800
	mov r1, #0x96000
	str r0, [sp, #0x20]
	rsb r1, r1, #0
	ldr r0, [sp, #8]
	umull ip, r11, r10, r1
	mla r11, r10, r0, r11
	mov r9, r10, asr #0x1f
	mla r11, r9, r1, r11
	adds r9, ip, #0x800
	adc r0, r11, #0
	mov r9, r9, lsr #0xc
	orr r9, r9, r0, lsl #20
	str r9, [sp, #0x1c]
	ldr r0, [sp, #8]
	umull r10, r9, r7, r1
	mla r9, r7, r0, r9
	mov r3, r7, asr #0x1f
	mla r9, r3, r1, r9
	adds r1, r10, #0x800
	add lr, r2, #1
	adc r0, r9, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	mov r0, lr, lsl #1
	str r0, [sp]
	mov r0, r2, lsl #1
	mov r6, r8
	str r1, [sp, #0x24]
	str r0, [sp, #4]
_02163CF8:
	add r7, r5, r6
	ldrb r0, [r7, #0x20]
	cmp r0, #0
	bne _02163DD0
	ldr r0, [r5, #4]
	cmp r0, #0
	beq _02163EEC
	ldrsh r0, [r5, #0]
	mov r0, r0, asr #1
	cmp r0, r6, asr #2
	bne _02163EEC
	ldr r0, =_obj_disp_rand
	ldr r2, =0x00196225
	ldr r3, [r0, #0]
	ldr r1, =0x3C6EF35F
	add r0, r5, r6, lsl #1
	mla r2, r3, r2, r1
	ldr r1, =_obj_disp_rand
	str r2, [r1]
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	ldrsh r3, [r4, r1]
	add r2, r4, r2, lsl #1
	mov r1, r3, asr #0x1f
	mov r9, r1, lsl #0xd
_02163D7C:
	mov r1, #0x800
	orr r9, r9, r3, lsr #19
	adds r3, r1, r3, lsl #13
	adc r1, r9, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r1, lsl #20
	strh r3, [r0, #0x60]
	ldrsh r2, [r2, #2]
	mov r1, r2, asr #0x1f
	mov r3, r1, lsl #0xd
	mov r1, #0x800
	orr r3, r3, r2, lsr #19
	adds r2, r1, r2, lsl #13
	adc r1, r3, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	add r1, r2, #0x2800
	strh r1, [r0, #0xe0]
	mov r0, #0x70
	strb r0, [r7, #0x20]
	b _02163EEC
_02163DD0:
	add r1, r5, r6, lsl #1
	ldrsh r0, [r1, #0x60]
	ldrsh r3, [r1, #0xe0]
	ldr r1, [sp]
	ldrsh r2, [r4, r1]
	ldr r1, [sp, #4]
	str r3, [sp, #0x14]
	ldrsh r1, [r4, r1]
	smull r8, r3, r0, r2
	smull r2, r1, r0, r1
	mov r0, #0x800
	adds r8, r8, r0
	mov r0, #0
	adc r0, r3, r0
	mov r3, r8, lsr #0xc
	orr r3, r3, r0, lsl #20
	mov r0, #0x800
	adds r2, r2, r0
	mov r0, #0
	adc r0, r1, r0
	mov r1, r2, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [sp, #0x18]
	str r3, [sp, #0x10]
	add r0, sp, #0x10
	add r1, sp, #0x1c
	add r2, sp, #0x34
	bl VEC_Subtract
	ldrb r2, [r7, #0x20]
	add r0, sp, #0x28
	add r1, sp, #0x10
	add r2, r2, #3
	strb r2, [r7, #0x20]
	ldr r3, [sp, #0x34]
	and r2, r2, #0xff
	ldr r10, [sp, #0x1c]
	add r2, r2, #6
	mov r11, r3, asr #7
	mla r2, r11, r2, r10
	str r2, [sp, #0x10]
	ldrb r3, [r7, #0x20]
	ldr r2, [sp, #0x38]
	ldr r8, [sp, #0x20]
	mov r9, r2, asr #7
	add r3, r3, #6
	mla r3, r9, r3, r8
	str r3, [sp, #0x14]
	ldrb r3, [r7, #0x20]
	ldr r2, [sp, #0x3c]
	ldr ip, [sp, #0x24]
	mov lr, r2, asr #7
	add r3, r3, #6
	mla r3, lr, r3, ip
	str r3, [sp, #0x18]
	ldrb r3, [r7, #0x20]
	ldr r2, [sp, #8]
	mla r3, r11, r3, r10
	str r3, [sp, #0x28]
	ldrb r3, [r7, #0x20]
	add r2, r2, #0x8000
	mla r3, r9, r3, r8
	str r3, [sp, #0x2c]
	ldrb r3, [r7, #0x20]
	mla r3, lr, r3, ip
	str r3, [sp, #0x30]
	bl VecMath__DrawLine
	ldrb r0, [r7, #0x20]
	mov r8, #1
	cmp r0, #0x90
	movhs r0, #0
	strhsb r0, [r7, #0x20]
_02163EEC:
	add r0, r6, #1
	mov r0, r0, lsl #0x10
	mov r6, r0, lsr #0x10
	cmp r6, #0x40
	blo _02163CF8
	ldrsh r0, [r5, #0]
	add r0, r0, #1
	strh r0, [r5]
	ldrsh r0, [r5, #0]
	cmp r0, #0x10
	movge r0, #0
	strgeh r0, [r5]
	ldr r0, [r5, #4]
	cmp r0, #0
	beq _02163F4C
	ldr r0, [r0, #0x24]
	tst r0, #1
	addne sp, sp, #0x7c
	ldmneia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	tst r0, #0x80
	moveq r0, #0
	add sp, sp, #0x7c
	streq r0, [r5, #4]
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
_02163F4C:
	cmp r8, #0
	addne sp, sp, #0x7c
	ldmneia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	bl DestroyCurrentTask
	add sp, sp, #0x7c
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Ends the freeze.
NONMATCH_FUNC void EffectUnknown21615C8__Main(void)
{
#ifdef NON_MATCHING
    s32 *timer = TaskGetWorkCurrent(s32);

    (*timer)--;
    if (*timer <= 0)
    {
        EndSysPause();
        DestroyCurrentTask();
    }
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl GetCurrentTaskWork_
	ldr r1, [r0, #0]
	sub r1, r1, #1
	str r1, [r0]
	cmp r1, #0
	ldmgtia sp!, {r3, pc}
	bl EndSysPause
	bl DestroyCurrentTask
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Throws a puff of smoke out each frame, all around the object.
NONMATCH_FUNC void EffectUnknown21614E4__Main(void)
{
#ifdef NON_MATCHING
    SailSmokeSpread *work = TaskGetWorkCurrent(SailSmokeSpread);

    u16 timer        = work->timer;
    StageTask *smoke = EffectSailSmoke__Create(&work->parent->position);

    s32 turn  = timer << 13;
    u16 angle = turn;
    if (turn >= 0x10000)
        angle += 0x1000;

    smoke->velocity.y     = MultiplyFX(SinFX((s32)angle), -0x260);
    smoke->velocity.x     = MultiplyFX(MultiplyFX(CosFX((s32)angle), -0x260), CosFX((s32)work->parent->dir.y));
    smoke->velocity.z     = MultiplyFX(MultiplyFX(CosFX((s32)angle), -0x260), SinFX((s32)work->parent->dir.y));
    smoke->acceleration.x = -smoke->velocity.x >> 5;
    smoke->acceleration.y = -smoke->velocity.y >> 5;
    smoke->acceleration.z = -smoke->velocity.z >> 5;
    smoke->userFlag |= 1;
    SailObject_SetSpriteColor(smoke, 0x5294);

    work->timer++;
    if (work->timer >= 16 || (work->parent->flag & STAGE_TASK_FLAG_DESTROYED) != 0)
        DestroyCurrentTask();
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0]
	ldrh r5, [r4, #4]
	add r0, r0, #0x44
	bl EffectSailSmoke__Create
	mov r2, r5, lsl #0xd
	mov r1, #0
	cmp r2, #0x10000
	addge r1, r1, #0x1000
	movge r1, r1, lsl #0x10
	movge r1, r1, lsr #0x10
	add r1, r1, r2
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r6, r1, lsl #1
	mov ip, #0x260
	ldr r3, =FX_SinCosTable_
	mov r1, r6, lsl #1
	ldrsh r2, [r3, r1]
	rsb ip, ip, #0
	add r1, r6, #1
	umull r7, r5, r2, ip
	mvn lr, #0
	mov r1, r1, lsl #1
	ldrsh r6, [r3, r1]
	adds r7, r7, #0x800
	mla r5, r2, lr, r5
	mov r1, r2, asr #0x1f
	mla r5, r1, ip, r5
	umull r2, r1, r6, ip
	adc r5, r5, #0
	mov r7, r7, lsr #0xc
	orr r7, r7, r5, lsl #20
	mla r1, r6, lr, r1
	str r7, [r0, #0x9c]
	ldr r5, [r4, #0]
	mov lr, r6, asr #0x1f
	ldrh r5, [r5, #0x32]
	adds r2, r2, #0x800
	mla r1, lr, ip, r1
	mov r5, r5, asr #4
	mov r5, r5, lsl #1
	add r5, r5, #1
	mov r5, r5, lsl #1
	ldrsh ip, [r3, r5]
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	smull r5, r1, r2, ip
	adds r5, r5, #0x800
	adc r1, r1, #0
	mov r5, r5, lsr #0xc
	orr r5, r5, r1, lsl #20
	str r5, [r0, #0x98]
	ldr ip, [r4]
	ldr r1, =0x00005294
	ldrh ip, [ip, #0x32]
	mov ip, ip, asr #4
	mov ip, ip, lsl #2
	ldrsh r3, [r3, ip]
	smull ip, r3, r2, r3
	adds ip, ip, #0x800
	adc r2, r3, #0
	mov r3, ip, lsr #0xc
	orr r3, r3, r2, lsl #20
	str r3, [r0, #0xa0]
	ldr r2, [r0, #0x98]
	rsb r2, r2, #0
	mov r2, r2, asr #5
	str r2, [r0, #0xa4]
	ldr r2, [r0, #0x9c]
	rsb r2, r2, #0
	mov r2, r2, asr #5
	str r2, [r0, #0xa8]
	ldr r2, [r0, #0xa0]
	rsb r2, r2, #0
	mov r2, r2, asr #5
	str r2, [r0, #0xac]
	ldr r2, [r0, #0x24]
	orr r2, r2, #1
	str r2, [r0, #0x24]
	bl SailObject_SetSpriteColor
	ldrh r0, [r4, #4]
	add r0, r0, #1
	strh r0, [r4, #4]
	ldrh r0, [r4, #4]
	cmp r0, #0x10
	bhs _0216412C
	ldr r0, [r4, #0]
	ldr r0, [r0, #0x18]
	tst r0, #4
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
_0216412C:
	bl DestroyCurrentTask
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Puffs smoke from a damaged object, less often as time passes.
NONMATCH_FUNC void EffectUnknown2161544__Main(void)
{
#ifdef NON_MATCHING
    SailSmokeTrail *work = TaskGetWorkCurrent(SailSmokeTrail);
    SailManager *manager = SailManager__GetWork();

    work->timer++;
    if (work->timer > 64 || (work->parent->flag & STAGE_TASK_FLAG_DESTROYED) != 0)
    {
        DestroyCurrentTask();
        return;
    }

    if (SailPlayer__HasRetired(work->parent) && work->timer == 64)
        work->timer = 32;

    if (work->timer >= 32)
    {
        if ((work->timer & 7) != 0)
            return;
    }
    else
    {
        if ((work->timer & 3) != 0)
            return;
    }

    VecFx32 position;
    VEC_Subtract(&work->parent->position, &work->offset, &position);
    StageTask *smoke = EffectSailSmoke__Create(&position);

    smoke->velocity.y     = -0x3C1 - (ObjDispRand() & 0x1FE);
    smoke->velocity.x     = 0x1FF - (ObjDispRand() & 0x3FE);
    smoke->velocity.z     = 0x1FF - (ObjDispRand() & 0x3FE);
    smoke->acceleration.x = -smoke->velocity.x >> 5;
    smoke->acceleration.y = smoke->velocity.y >> 5;
    smoke->acceleration.z = -smoke->velocity.z >> 5;
    smoke->acceleration.x -= manager->velocity.x >> 8;
    smoke->acceleration.z -= manager->velocity.z >> 8;
    SailObject_SetSpriteColor(smoke, 0x5294);

    smoke->scale.x = smoke->scale.y = smoke->scale.z = MultiplyFX(smoke->scale.x, 0xDFF - (ObjDispRand() & 0x3FE));
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	bl GetCurrentTaskWork_
	mov r4, r0
	bl SailManager__GetWork
	ldrh r1, [r4, #0x10]
	mov r5, r0
	add r0, r1, #1
	strh r0, [r4, #0x10]
	ldrh r0, [r4, #0x10]
	cmp r0, #0x40
	bhi _0216417C
	ldr r0, [r4, #0]
	ldr r1, [r0, #0x18]
	tst r1, #4
	beq _02164188
_0216417C:
	bl DestroyCurrentTask
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
_02164188:
	bl SailPlayer__HasRetired
	cmp r0, #0
	beq _021641A4
	ldrh r0, [r4, #0x10]
	cmp r0, #0x40
	moveq r0, #0x20
	streqh r0, [r4, #0x10]
_021641A4:
	ldrh r0, [r4, #0x10]
	cmp r0, #0x20
	blo _021641C0
	tst r0, #7
	beq _021641CC
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
_021641C0:
	tst r0, #3
	addne sp, sp, #0xc
	ldmneia sp!, {r4, r5, r6, r7, pc}
_021641CC:
	ldr r0, [r4, #0]
	add r2, sp, #0
	add r0, r0, #0x44
	add r1, r4, #4
	bl VEC_Subtract
	add r0, sp, #0
	bl EffectSailSmoke__Create
	ldr r1, =_obj_disp_rand
	ldr r6, =0x00196225
	ldr r2, [r1, #0]
	ldr r7, =0x3C6EF35F
	ldr r3, =0x000001FE
	mla lr, r2, r6, r7
	mov r2, lr, lsr #0x10
	mov r2, r2, lsl #0x10
	mvn ip, #0x3c0
	and r2, r3, r2, lsr #16
	str lr, [r1]
	mov r4, r0
	sub r2, ip, r2
	str r2, [r4, #0x9c]
	ldr r3, [r1, #0]
	rsb lr, ip, #0x3d
	mla r2, r3, r6, r7
	mov r3, r2, lsr #0x10
	mov r3, r3, lsl #0x10
	and lr, lr, r3, lsr #16
	add r3, ip, #0x5c0
	str r2, [r1]
	sub r2, r3, lr
	str r2, [r4, #0x98]
	ldr r2, [r1, #0]
	rsb r3, ip, #0x3d
	mla r6, r2, r6, r7
	mov r2, r6, lsr #0x10
	mov r2, r2, lsl #0x10
	and r3, r3, r2, lsr #16
	add r2, ip, #0x5c0
	str r6, [r1]
	sub r1, r2, r3
	str r1, [r4, #0xa0]
	ldr r2, [r4, #0x98]
	ldr r1, =0x00005294
	rsb r2, r2, #0
	mov r2, r2, asr #5
	str r2, [r4, #0xa4]
	ldr r2, [r4, #0x9c]
	mov r2, r2, asr #5
	str r2, [r4, #0xa8]
	ldr r2, [r4, #0xa0]
	rsb r2, r2, #0
	mov r2, r2, asr #5
	str r2, [r4, #0xac]
	ldr r3, [r4, #0xa4]
	ldr r2, [r5, #0x34]
	sub r2, r3, r2, asr #8
	str r2, [r4, #0xa4]
	ldr r3, [r4, #0xac]
	ldr r2, [r5, #0x3c]
	sub r2, r3, r2, asr #8
	str r2, [r4, #0xac]
	bl SailObject_SetSpriteColor
	ldr r3, =_obj_disp_rand
	ldr r0, =0x00196225
	ldr r5, [r3, #0]
	mov r1, r7
	mla r1, r5, r0, r1
	mov r0, r1, lsr #0x10
	str r1, [r3]
	ldr r2, =0x000003FE
	mov r0, r0, lsl #0x10
	and r0, r2, r0, lsr #16
	ldr r1, =0x00000DFF
	ldr r2, [r4, #0x38]
	sub r0, r1, r0
	smull r1, r0, r2, r0
	adds r1, r1, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Sizes the spray by the ship's speed and hides it when the ship is still or in the air.
NONMATCH_FUNC void SailWaterSpray_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager__GetWork();

    StageTask *parent  = work->parentObj;
    SailPlayer *player = GetStageTaskWorker(parent, SailPlayer);

    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

    if ((parent->velocity.z | (player->speed | parent->velocity.x)) == 0 || (parent->moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) != 0)
    {
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
        return;
    }

    if (SailManager__GetShipType() == SHIP_JET || SailManager__GetShipType() == SHIP_HOVER)
    {
        fx32 speed = MATH_ABS(player->speed);
        if (player->speed == 0)
            speed = MATH_ABS(parent->move.x) + MATH_ABS(parent->move.z);

        fx32 height = MultiplyFX(work->userTimer, (s16)speed);
        if (height < work->userTimer >> 1)
            height = work->userTimer >> 1;
        work->scale.y = height;

        if (height < work->userTimer)
            height = work->userTimer;
        work->scale.x = work->scale.z = height;

        if (speed < 0x3E0)
            NNS_G3dMdlSetMdlAlphaAll(work->obj_3d->ani.renderObj.resMdl, speed >> 5);
        else
            NNS_G3dMdlSetMdlAlphaAll(work->obj_3d->ani.renderObj.resMdl, 31);
    }
    else
    {
        work->scale.x = work->scale.y = work->scale.z = work->userTimer;
    }

    SailObject_HandleParentFollow(work);
    SailObject_ApplyRotation(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	bl SailManager__GetWork
	ldr r5, [r6, #0x11c]
	ldr r0, [r6, #0x20]
	ldr r4, [r5, #0x124]
	ldr r1, [r5, #0x98]
	ldr r2, [r4, #0x10]
	ldr r3, [r5, #0xa0]
	orr r1, r2, r1
	bic r0, r0, #0x20
	str r0, [r6, #0x20]
	orrs r0, r3, r1
	beq _02164380
	ldr r0, [r5, #0x1c]
	tst r0, #0x10
	beq _02164390
_02164380:
	ldr r0, [r6, #0x20]
	orr r0, r0, #0x20
	str r0, [r6, #0x20]
	ldmia sp!, {r4, r5, r6, pc}
_02164390:
	bl SailManager__GetShipType
	cmp r0, #0
	beq _021643A8
	bl SailManager__GetShipType
	cmp r0, #2
	bne _02164450
_021643A8:
	ldr r1, [r4, #0x10]
	cmp r1, #0
	rsblt r0, r1, #0
	movge r0, r1
	cmp r1, #0
	bne _021643DC
	ldr r0, [r5, #0xc4]
	ldr r1, [r5, #0xbc]
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r1, #0
	rsblt r1, r1, #0
	add r0, r1, r0
_021643DC:
	mov r1, r0, lsl #0x10
	ldr r3, [r6, #0x2c]
	mov r1, r1, asr #0x10
	smull r2, r1, r3, r1
	adds r2, r2, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	mov r1, r3, asr #1
	cmp r2, r3, asr #1
	movlt r2, r1
	str r2, [r6, #0x3c]
	ldr r1, [r6, #0x2c]
	cmp r2, r1
	movlt r2, r1
	str r2, [r6, #0x38]
	str r2, [r6, #0x40]
	cmp r0, #0x3e0
	bge _0216443C
	ldr r2, [r6, #0x12c]
	mov r1, r0, asr #5
	ldr r0, [r2, #0x94]
	bl NNS_G3dMdlSetMdlAlphaAll
	b _02164460
_0216443C:
	ldr r0, [r6, #0x12c]
	mov r1, #0x1f
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlAlphaAll
	b _02164460
_02164450:
	ldr r0, [r6, #0x2c]
	str r0, [r6, #0x38]
	str r0, [r6, #0x3c]
	str r0, [r6, #0x40]
_02164460:
	mov r0, r6
	bl SailObject_HandleParentFollow
	mov r0, r6
	bl SailObject_ApplyRotation
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Follows the submarine, hidden while the game holds it still or it faces the other way.
NONMATCH_FUNC void SailSubmarineWater_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();
    StageTask *parent    = work->parentObj;

    if ((manager->flags & SAILMANAGER_FLAG_1) != 0)
    {
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW | DISPLAY_FLAG_DISABLE_UPDATE;
    }
    else
    {
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_UPDATE;
    }

    if (work->parentOffset.x < 0 && (parent->userFlag & 0x1000) != 0)
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;

    SailObject_HandleParentFollow(work);
    SailObject_ApplyRotation(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl SailManager__GetWork
	ldr r0, [r0, #0x24]
	ldr r1, [r4, #0x11c]
	tst r0, #1
	ldr r0, [r4, #0x20]
	orrne r0, r0, #0x20
	orrne r0, r0, #0x1000
	biceq r0, r0, #0x20
	biceq r0, r0, #0x1000
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x68]
	cmp r0, #0
	bge _021644C4
	ldr r0, [r1, #0x24]
	tst r0, #0x1000
	ldrne r0, [r4, #0x20]
	orrne r0, r0, #0x20
	strne r0, [r4, #0x20]
_021644C4:
	mov r0, r4
	bl SailObject_HandleParentFollow
	mov r0, r4
	bl SailObject_ApplyRotation
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Follows the torpedo.
NONMATCH_FUNC void SailSubmarineWater2_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject_HandleParentFollow(work);
#else
    // clang-format off
	ldr ip, =SailObject_HandleParentFollow
	bx ip
// clang-format on
#endif
}

// Removes a picture once it has played.
NONMATCH_FUNC void SailEffectSprite_State_Anim(StageTask *work)
{
#ifdef NON_MATCHING
    if ((work->displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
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

// As the above, lit by the sky.
NONMATCH_FUNC void SailEffectSprite_State_Lit(StageTask *work)
{
#ifdef NON_MATCHING
    if ((work->displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;

    SailObject_SetSpriteColor(work, SailObject_ApplyFogBrightness(0x7FFF));
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x20]
	tst r0, #8
	ldrne r0, [r4, #0x18]
	orrne r0, r0, #4
	strne r0, [r4, #0x18]
	ldr r0, =0x00007FFF
	bl SailObject_ApplyFogBrightness
	mov r1, r0
	mov r0, r4
	bl SailObject_SetSpriteColor
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Keeps the muzzle flash turned with the course.
NONMATCH_FUNC void SailFlash2_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    work->dir.y = manager->voyageManager->angle - work->userTimer;
    SailObject_ApplyRotation(work);

    if ((work->displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl SailManager__GetWork
	ldr r0, [r0, #0x98]
	ldr r1, [r4, #0x2c]
	ldrh r2, [r0, #0x34]
	mov r0, r4
	sub r1, r2, r1
	strh r1, [r4, #0x32]
	bl SailObject_ApplyRotation
	ldr r0, [r4, #0x20]
	tst r0, #8
	ldrne r0, [r4, #0x18]
	orrne r0, r0, #4
	strne r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Keeps the bazooka's blast turned with the course and the lean of the ship.
NONMATCH_FUNC void SailBazooka_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;
    SailPlayer *player               = GetStageTaskWorker(SailManager__GetWork()->sailPlayer, SailPlayer);

    work->dir.y = voyageManager->angle - work->userTimer;
    work->dir.y += (0x4000 - MATH_ABS(player->seaAngle2)) >> 3;
    SailObject_ApplyRotation(work);

    if ((work->displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	bl SailManager__GetWork
	ldr r5, [r0, #0x98]
	bl SailManager__GetWork
	ldr r2, [r0, #0x70]
	ldrh r1, [r5, #0x34]
	ldr r0, [r4, #0x2c]
	ldr r2, [r2, #0x124]
	sub r0, r1, r0
	strh r0, [r4, #0x32]
	add r0, r2, #0x100
	ldrsh r0, [r0, #0xca]
	ldrh r2, [r4, #0x32]
	cmp r0, #0
	rsblt r0, r0, #0
	rsb r1, r0, #0x4000
	add r1, r2, r1, asr #3
	mov r0, r4
	strh r1, [r4, #0x32]
	bl SailObject_ApplyRotation
	ldr r0, [r4, #0x20]
	tst r0, #8
	ldrne r0, [r4, #0x18]
	orrne r0, r0, #4
	strne r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Flies ahead, losing a life and size for each thing it goes through.
NONMATCH_FUNC void SailBullet2_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SailObject_HandleVoyageVelocity(work);
    work->dir.y = worker->objectAngle + 0x8000;
    SailObject_ApplyRotation(work);

    if ((StageTask__GetCollider(work, 1)->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) != 0 && work->userWork < 100)
    {
        work->userWork--;
        work->scale.x = work->scale.y = work->scale.z = ObjShiftSet(work->scale.x, 0, 1, 0, 0x10);

        if (work->userWork == 0)
            work->flag |= STAGE_TASK_FLAG_DESTROYED;
    }

    work->userTimer++;
    if (work->userTimer > 18)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r5, [r4, #0x124]
	bl SailObject_HandleVoyageVelocity
	add r0, r5, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r4
	add r1, r1, #0x8000
	strh r1, [r4, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r4
	mov r1, #1
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x200
	beq _02164670
	ldr r0, [r4, #0x28]
	cmp r0, #0x64
	bhs _02164670
	sub r0, r0, #1
	str r0, [r4, #0x28]
	mov r0, #0x10
	str r0, [sp]
	mov r1, #0
	ldr r0, [r4, #0x38]
	mov r3, r1
	mov r2, #1
	bl ObjShiftSet
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	ldr r0, [r4, #0x28]
	cmp r0, #0
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #4
	streq r0, [r4, #0x18]
_02164670:
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	str r0, [r4, #0x2c]
	cmp r0, #0x12
	ldrgt r0, [r4, #0x18]
	orrgt r0, r0, #4
	strgt r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Follows the object, hidden while it is in the air.
NONMATCH_FUNC void SailWater09_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager__GetWork();
    StageTask *parent = work->parentObj;

    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    if ((parent->moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) != 0)
    {
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
        return;
    }

    SailObject_HandleParentFollow(work);
    SailObject_ApplyRotation(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl SailManager__GetWork
	ldr r0, [r4, #0x20]
	ldr r1, [r4, #0x11c]
	bic r0, r0, #0x20
	str r0, [r4, #0x20]
	ldr r0, [r1, #0x1c]
	tst r0, #0x10
	beq _021646C8
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x20
	str r0, [r4, #0x20]
	ldmia sp!, {r4, pc}
_021646C8:
	mov r0, r4
	bl SailObject_HandleParentFollow
	mov r0, r4
	bl SailObject_ApplyRotation
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}
