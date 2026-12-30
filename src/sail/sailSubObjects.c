#include <sail/sailSubObjects.h>
#include <sail/sailManager.h>
#include <sail/sailPlayer.h>
#include <sail/sailVoyageManager.h>
#include <sail/sailHUD.h>
#include <sail/sailAudio.h>
#include <game/math/mtMath.h>
#include <game/object/objAction.h>
#include <game/object/objData.h>
#include <game/object/objRect.h>
#include <game/object/objectManager.h>
#include <game/object/obj.h>
#include <game/object/objTblWork.h>

// --------------------
// CONSTANTS
// --------------------

#define SAILSUB_TASK_PRIORITY 0x1010
#define SAILSUB_BOAT_SPEED    0x1C8D // how fast an enemy comes up
#define SAILSUB_SINK          0x10000 // how far above the map's height the enemies are
#define SAILSUB_LOCKON_TIME   0x12

// userFlag of a submarine course's enemies and of the rings on them
#define SAILSUB_FLAG_TOUCHED    (1 << 7)
#define SAILSUB_FLAG_BEATS      (1 << 8)
#define SAILSUB_FLAG_LOST       (1 << 10)
#define SAILSUB_FLAG_GOOD       (1 << 11)
#define SAILSUB_FLAG_GREAT      (1 << 12)
#define SAILSUB_FLAG_PERFECT    (1 << 13)
#define SAILSUB_FLAGS_JUDGED    (SAILSUB_FLAG_GOOD | SAILSUB_FLAG_GREAT | SAILSUB_FLAG_PERFECT)
#define SAILSUB_FLAGS_OVER      (SAILSUB_FLAG_LOST | SAILSUB_FLAGS_JUDGED)
#define SAILSUB_FLAG_ANY_TIME   (1 << 16) // the ring may be touched before it has closed

// --------------------
// EXTERNAL
// --------------------

NOT_DECOMPILED void EffectSailSubmarineWater2__Create(StageTask *parent);

// --------------------
// PROTOTYPES
// --------------------

static void SailSubTargetLockOnHUD_UpdateLockOnPos(StageTask *work);
static void SailSubTargetLockOnHUD_SetPosition(StageTask *work);
static void SailSubTargetHUD_State(StageTask *work);
static void SailSubTargetHUD_State_Beats(StageTask *work);
static void SailSubTouchHit_State(StageTask *work);
static void SailSubTargetLockOnHUD_State(StageTask *work);
static void SailSubArrowHUD_State(StageTask *work);
static void SailSubTouchPrompt_State(StageTask *work);
static void SailSubTargetLockOnHUD2_State(StageTask *work);
static void SailSubTorpedo_State(StageTask *work);
static BOOL SailSubTargetHUD_CheckHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void SailSubTargetHUD_OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void SailSubBoat_SetupObject(StageTask *work);
static void SailSubBoat_State_Approach(StageTask *work);
static void SailSubBoat_StartAim(StageTask *work);
static void SailSubBoat_State_Aim(StageTask *work);
static void SailSubItem_StartFire(StageTask *work);
static void SailSubItem_State_Fire(StageTask *work);
static void SailSubMine_SetupObject(StageTask *work);
static void SailSubMine_State(StageTask *work);
static void SailSubMine2_SetupObject(StageTask *work);
static void SailSubMine2_State_Rise(StageTask *work);
static void SailSubMine2_StartSink(StageTask *work);
static void SailSubMine2_State_Sink(StageTask *work);
static void SailSubShark_SetupObject(StageTask *work);
static void SailSubShark_State_Approach(StageTask *work);
static void SailSubShark_StartAim(StageTask *work);
static void SailSubShark_State_Aim(StageTask *work);
static void SailSubShark_StartPath(StageTask *work);
static void SailSubShark_State_Path(StageTask *work);
static void SailSubShark_StartCharge(StageTask *work);
static void SailSubShark_State_Charge(StageTask *work);
static void SailSubDepth_SetupObject(StageTask *work);
static void SailSubDepth_State_Approach(StageTask *work);
static void SailSubDepth_StartAim(StageTask *work);
static void SailSubDepth_State_Aim(StageTask *work);
static void SailSubDepth_StartPath(StageTask *work);
static void SailSubDepth_State_Path(StageTask *work);
static void SailSubDepth_StartFire(StageTask *work);
static void SailSubDepth_State_Fire(StageTask *work);

// the paths of the submarine course's enemies
static const OBS_MOVE_TBL sSailSubDepthPathA[2] = {
    { { 0, 0, 0 }, { 0, -0x110, 0 }, 8 },
    { { 0, 0, 0 }, { 0, 0, 0 }, 0 },
};
static const OBS_MOVE_TBL sSailSubSharkPath[2] = {
    { { 0, 0, 0 }, { 0xF0, 0, 0 }, 8 },
    { { 0, 0, 0 }, { 0, 0, 0 }, 0 },
};
static const OBS_MOVE_TBL sSailSubDepthPathB[4] = {
    { { 0, 0, 0 }, { 0, -0x110, 0 }, 8 },
    { { 0, -0x880, 0 }, { 0, 0, 0 }, 1 },
    { { 0, -0x880, 0 }, { -0x88, 0x88, 0 }, 16 },
    { { 0, 0, 0 }, { 0, 0, 0 }, 0 },
};
static const OBS_MOVE_TBL sSailSubDepthPathC[4] = {
    { { 0, 0, 0 }, { 0, -0x110, 0 }, 8 },
    { { 0, -0x880, 0 }, { 0, 0, 0 }, 19 },
    { { 0, -0x880, 0 }, { -0x88, 0x88, 0 }, 16 },
    { { 0, 0, 0 }, { 0, 0, 0 }, 0 },
};
static const OBS_MOVE_TBL sSailSubDepthPathD[6] = {
    { { 0, 0, 0 }, { 0, -0x110, 0 }, 8 },
    { { 0, -0x880, 0 }, { 0, 0, 0 }, 1 },
    { { 0, -0x880, 0 }, { -0x88, 0x88, 0 }, 16 },
    { { -0x880, 0, 0 }, { 0, 0, 0 }, 3 },
    { { -0x880, 0, 0 }, { 0x88, 0x88, 0 }, 16 },
    { { 0, 0, 0 }, { 0, 0, 0 }, 0 },
};
static const OBS_MOVE_TBL sSailSubDepthPathE[6] = {
    { { 0, 0, 0 }, { 0, -0x110, 0 }, 8 },
    { { 0, -0x880, 0 }, { 0, 0, 0 }, 1 },
    { { 0, -0x880, 0 }, { -0x88, 0x88, 0 }, 16 },
    { { -0x880, 0, 0 }, { 0, 0, 0 }, 3 },
    { { -0x880, 0, 0 }, { 0x88, -0x88, 0 }, 16 },
    { { 0, 0, 0 }, { 0, 0, 0 }, 0 },
};
static const OBS_MOVE_TBL sSailSubDepthPathF[7] = {
    { { 0, 0, 0 }, { 0, -0x1C0, 0 }, 8 },
    { { 0, -0xE00, 0 }, { 0, 0, 0 }, 22 },
    { { 0, -0xE00, 0 }, { -0xB0, 0x100, 0 }, 8 },
    { { -0x580, 0, 0 }, { 0, 0, 0 }, 14 },
    { { -0x580, 0, 0 }, { 0xB0, 0x1C0, 0 }, 8 },
    { { 0, 0xE00, 0 }, { 0, 0, 0 }, 50 },
    { { 0, 0, 0 }, { 0, 0, 0 }, 0 },
};
static const OBS_MOVE_TBL sSailSubDepthPathG[9] = {
    { { 0, 0, 0 }, { 0, -0x120, 0 }, 8 },
    { { 0, -0x900, 0 }, { 0, 0, 0 }, 22 },
    { { 0, -0x900, 0 }, { -0xD0, 0x100, 0 }, 8 },
    { { -0x680, 0, 0 }, { 0, 0, 0 }, 14 },
    { { -0x680, 0, 0 }, { 0xD0, 0x120, 0 }, 8 },
    { { 0, 0x900, 0 }, { 0, 0, 0 }, 22 },
    { { 0, 0x900, 0 }, { 0xD0, -0x120, 0 }, 8 },
    { { 0x680, 0, 0 }, { 0, 0, 0 }, 30 },
    { { 0, 0, 0 }, { 0, 0, 0 }, 0 },
};

// --------------------
// FUNCTIONS
// --------------------

// Makes the ring that closes on an enemy, with the pieces drawn around it.
NONMATCH_FUNC StageTask *SailSubTargetHUD__Create(StageTask *enemy, s32 time, u32 animSpeed)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILSUB_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);
    SailSubTargetHUD *worker = StageTask__AllocateWorker(work, sizeof(SailSubTargetHUD));

    ObjObjectAction3dBACLoad(work, NULL, "sb_sub_fix.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_44), SailManager__GetArchive());
    work->obj_2dIn3d->ani.polygonAttr.polygonID = 41;
    StageTask__SetAnimation(work, 0);
    SailObject_InitCommon(work);
    work->displayFlag |= 0x20000;
    work->userFlag |= 1;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    work->obj_2dIn3d->ani.animatorSprite.flags |= ANIMATOR_FLAG_USE_FRAME_REMAINDER;
    StageTask__SetParent(work, enemy, STAGE_TASK_FLAG_NO_DESTROY_WITH_PARENT);
    SailObject_SetSpriteColor(work, 0xCBF);

    StageTask__InitCollider(work, NULL, 0, 0);
    OBS_RECT_WORK *rect = StageTask__GetCollider(work, 0);
    ObjRect__SetOnDefend(rect, SailSubTargetHUD_OnDefend);
    rect->flag       = 0x80004 | OBS_RECT_WORK_FLAG_NO_HIT_CHECKS;
    rect->userData   = worker;
    rect->checkActive = SailSubTargetHUD_CheckHit;
    rect->groupFlags = 8;
    rect->hitPower   = 0;
    rect->defPower   = 10;

    worker->circle.radius = 0x1A000;
    worker->time          = time;
    SetTaskState(work, SailSubTargetHUD_State);

    if ((enemy->userFlag & SAILSUB_FLAG_ANY_TIME) != 0)
        work->userFlag |= SAILSUB_FLAG_ANY_TIME;

    if ((enemy->userFlag & SAILSUB_FLAG_BEATS) != 0)
    {
        worker->animSpeed = animSpeed;
        work->userFlag |= SAILSUB_FLAG_BEATS;
        SetTaskState(work, SailSubTargetHUD_State_Beats);
        SailSubTargetLockOnHUD2__Create(work);
        SailSubArrowHUD__Create(work, FALSE);
    }

    SailSubTouchPrompt__Create(work);
    StageTask__InitSeqPlayer(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #0xc
	mov r8, r0
	mov r7, r1
	ldr r0, =0x00001010
	mov r1, #1
	mov r6, r2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r1, #2
	bl StageTask__SetType
	mov r0, r4
	mov r1, #0x24
	bl StageTask__AllocateWorker
	mov r5, r0
	mov r0, #0x2c
	bl GetObjectFileWork
	mov r9, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbSubFixBac
	stmia sp, {r3, r9}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	ldr r3, [r4, #0x134]
	mov r0, r4
	ldr r2, [r3, #0xf4]
	mov r1, #0
	bic r2, r2, #0x3f000000
	orr r2, r2, #0x29000000
	str r2, [r3, #0xf4]
	bl StageTask__SetAnimation
	mov r0, r4
	bl SailObject_InitCommon
	ldr r0, [r4, #0x20]
	mov r1, #0x1000
	orr r0, r0, #0x20000
	str r0, [r4, #0x20]
	ldr r2, [r4, #0x24]
	mov r0, r4
	orr r2, r2, #1
	str r2, [r4, #0x24]
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	ldr ip, [r4, #0x134]
	mov r1, r8
	ldr r3, [ip, #0xcc]
	mov r2, #0x200
	orr r3, r3, #0x2000
	str r3, [ip, #0xcc]
	bl StageTask__SetParent
	ldr r1, =0x00000CBF
	mov r0, r4
	bl SailObject_SetSpriteColor
	mov r1, #0
	mov r0, r4
	mov r2, r1
	mov r3, r1
	bl StageTask__InitCollider
	mov r0, r4
	mov r1, #0
	bl StageTask__GetCollider
	ldr r2, =SailSubTargetHUD_OnDefend
	ldr r1, =0x00080004
	str r2, [r0, #0x24]
	orr r1, r1, #0x800
	str r1, [r0, #0x18]
	ldr r1, =SailSubTargetHUD_CheckHit
	str r5, [r0, #0x3c]
	str r1, [r0, #0x28]
	mov r1, #8
	strh r1, [r0, #0x34]
	mov r1, #0
	strh r1, [r0, #0x2c]
	mov r1, #0xa
	strh r1, [r0, #0x2e]
	mov r0, #0x1a000
	str r0, [r5]
	ldr r0, =SailSubTargetHUD_State
	str r7, [r5, #0x10]
	str r0, [r4, #0xf4]
	ldr r0, [r8, #0x24]
	tst r0, #0x10000
	ldrne r0, [r4, #0x24]
	orrne r0, r0, #0x10000
	strne r0, [r4, #0x24]
	ldr r0, [r8, #0x24]
	tst r0, #0x100
	beq _02180150
	str r6, [r5, #0x1c]
	ldr r0, [r4, #0x24]
	ldr r1, =SailSubTargetHUD_State_Beats
	orr r0, r0, #0x100
	str r0, [r4, #0x24]
	mov r0, r4
	str r1, [r4, #0xf4]
	bl SailSubTargetLockOnHUD2__Create
	mov r0, r4
	mov r1, #0
	bl SailSubArrowHUD__Create
_02180150:
	mov r0, r4
	bl SailSubTouchPrompt__Create
	mov r0, r4
	bl StageTask__InitSeqPlayer
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Makes what follows the stylus and breaks the rings and enemies it is held on.
NONMATCH_FUNC StageTask *SailUnknown2180190__Create(StageTask *player)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILSUB_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);
    SailSubHitCircle *worker = StageTask__AllocateWorker(work, sizeof(SailSubHitCircle));

    work->flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;

    StageTask__InitCollider(work, NULL, 0, 0);
    OBS_RECT_WORK *rect = StageTask__GetCollider(work, 0);
    rect->onDefend    = NULL;
    rect->flag        = 0x80004;
    rect->userData    = worker;
    rect->checkActive = SailSubTargetHUD_CheckHit;
    rect->groupFlags  = 0x804;
    rect->hitFlag |= 2;
    rect->hitPower = 10;
    rect->defPower = 10;

    worker->radius = FLOAT_TO_FX32(1.0);
    StageTask__SetParent(work, player, 0);
    StageTask__InitSeqPlayer(work);
    SetTaskState(work, SailSubTouchHit_State);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r5, r0
	mov r1, #2
	bl StageTask__SetType
	mov r0, r5
	mov r1, #0x10
	bl StageTask__AllocateWorker
	mov r4, r0
	ldr r1, [r5, #0x18]
	mov r0, r5
	orr r1, r1, #0x10
	str r1, [r5, #0x18]
	mov r1, #0
	mov r2, r1
	mov r3, r1
	bl StageTask__InitCollider
	mov r0, r5
	mov r1, #0
	bl StageTask__GetCollider
	mov r1, r6
	mov r2, #0
	str r2, [r0, #0x24]
	ldr ip, =0x00080004
	ldr r3, =SailSubTargetHUD_CheckHit
	str ip, [r0, #0x18]
	str r4, [r0, #0x3c]
	str r3, [r0, #0x28]
	ldr r3, =0x00000804
	mov ip, #0xa
	strh r3, [r0, #0x34]
	ldrh lr, [r0, #0x30]
	mov r3, #0x1000
	orr lr, lr, #2
	strh lr, [r0, #0x30]
	strh ip, [r0, #0x2c]
	strh ip, [r0, #0x2e]
	str r3, [r4]
	mov r0, r5
	bl StageTask__SetParent
	mov r0, r5
	bl StageTask__InitSeqPlayer
	ldr r1, =SailSubTouchHit_State
	mov r0, r5
	str r1, [r5, #0xf4]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the mark that sits on an enemy for as long as it is being locked on.
NONMATCH_FUNC StageTask *SailSubTargetLockOnHUD__Create(StageTask *enemy, s32 time)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILSUB_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_sub_fix.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_44), SailManager__GetArchive());
    StageTask__SetAnimation(work, 9);

    if ((enemy->userFlag & SAILSUB_FLAG_ANY_TIME) != 0)
    {
        StageTask__SetAnimation(work, 1);
        SailObject_SetAnimSpeed(work, FLOAT_TO_FX32(1.0));
    }

    SailObject_InitCommon(work);
    work->displayFlag |= 0x20000;
    work->userFlag |= 1;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    StageTask__SetParent(work, enemy, 0);
    work->userWork = time + 5;
    SetTaskState(work, SailSubTargetLockOnHUD_State);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r6, r0
	mov r5, r1
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x2c
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbSubFixBac
	stmia sp, {r3, r7}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, #9
	bl StageTask__SetAnimation
	ldr r0, [r6, #0x24]
	tst r0, #0x10000
	beq _021802EC
	mov r0, r4
	mov r1, #1
	bl StageTask__SetAnimation
	mov r0, r4
	mov r1, #0x1000
	bl SailObject_SetAnimSpeed
_021802EC:
	mov r0, r4
	bl SailObject_InitCommon
	ldr r0, [r4, #0x20]
	mov r3, #0x1000
	orr r0, r0, #0x20000
	str r0, [r4, #0x20]
	ldr r1, [r4, #0x24]
	mov r0, r4
	orr r1, r1, #1
	str r1, [r4, #0x24]
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	mov r1, r6
	mov r2, #0
	str r3, [r4, #0x40]
	bl StageTask__SetParent
	add r0, r5, #5
	ldr r1, =SailSubTargetLockOnHUD_State
	str r0, [r4, #0x28]
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes the words that say how well a ring was touched.
NONMATCH_FUNC StageTask *SailSubTouchPrompt__Create(StageTask *targetHUD)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILSUB_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_sub_logo_fix.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_88), SailManager__GetArchive());
    StageTask__SetAnimation(work, 0);

    if ((targetHUD->userFlag & SAILSUB_FLAG_BEATS) != 0)
        StageTask__SetAnimation(work, 4);

    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    SailObject_InitCommon(work);
    work->displayFlag |= 0x20000 | DISPLAY_FLAG_DISABLE_DRAW;
    work->userFlag |= 1;
    work->userWork = 0;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    StageTask__SetParent(work, targetHUD, STAGE_TASK_FLAG_NO_DESTROY_WITH_PARENT);
    SetTaskState(work, SailSubTouchPrompt_State);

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
	mov r0, #0x58
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbSubLogoFixBa
	stmia sp, {r3, r6}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, #0
	bl StageTask__SetAnimation
	ldr r0, [r5, #0x24]
	tst r0, #0x100
	beq _021803CC
	mov r0, r4
	mov r1, #4
	bl StageTask__SetAnimation
_021803CC:
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #4
	str r1, [r4, #0x20]
	bl SailObject_InitCommon
	ldr r1, [r4, #0x20]
	mov r0, #0
	orr r1, r1, #0x20000
	orr r1, r1, #0x20
	str r1, [r4, #0x20]
	ldr r1, [r4, #0x24]
	mov r3, #0x1000
	orr r1, r1, #1
	str r1, [r4, #0x24]
	str r0, [r4, #0x28]
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	mov r0, r4
	mov r1, r5
	mov r2, #0x200
	str r3, [r4, #0x40]
	bl StageTask__SetParent
	ldr r1, =SailSubTouchPrompt_State
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the arrow that points the way a beaten ring's enemy moves.
NONMATCH_FUNC StageTask *SailSubArrowHUD__Create(StageTask *targetHUD, BOOL far)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILSUB_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_sub_fix.bac", 0x80, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_44), SailManager__GetArchive());

    if (far)
        StageTask__SetAnimation(work, 17);
    else
        StageTask__SetAnimation(work, 14);

    SailObject_InitCommon(work);
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    work->displayFlag |= 0x20000;
    work->userFlag |= 1;
    StageTask__SetParent(work, targetHUD, 0);
    SetTaskState(work, SailSubArrowHUD_State);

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
	mov r0, #0x2c
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	ldr r2, =0x0000FFFF
	mov r1, #0
	stmia sp, {r2, r6}
	str r0, [sp, #8]
	ldr r2, =aSbSubFixBac
	mov r0, r4
	mov r3, #0x80
	bl ObjObjectAction3dBACLoad
	cmp r7, #0
	mov r0, r4
	beq _021804B8
	mov r1, #0x11
	bl StageTask__SetAnimation
	b _021804C0
_021804B8:
	mov r1, #0xe
	bl StageTask__SetAnimation
_021804C0:
	mov r0, r4
	bl SailObject_InitCommon
	mov r0, #0x1000
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #0x20000
	str r1, [r4, #0x20]
	ldr r2, [r4, #0x24]
	mov r1, r5
	orr r3, r2, #1
	mov r2, #0
	str r3, [r4, #0x24]
	bl StageTask__SetParent
	ldr r1, =SailSubArrowHUD_State
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes the ring drawn behind one that is touched to a beat.
NONMATCH_FUNC StageTask *SailSubTargetLockOnHUD2__Create(StageTask *targetHUD)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(SAILSUB_TASK_PRIORITY, TASK_GROUP(1));
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);

    ObjObjectAction3dBACLoad(work, NULL, "sb_sub_fix.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_44), SailManager__GetArchive());
    StageTask__SetAnimation(work, 9);
    SailObject_InitCommon(work);
    work->displayFlag |= 0x20000;
    work->userFlag |= 1;
    work->displayFlag |= 0x1000 | DISPLAY_FLAG_DISABLE_DRAW | DISPLAY_FLAG_DISABLE_LOOPING;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    work->obj_2dIn3d->ani.polygonAttr.polygonID = 40;
    StageTask__SetParent(work, targetHUD, 0);
    SetTaskState(work, SailSubTargetLockOnHUD2_State);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r6, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #2
	mov r4, r0
	bl StageTask__SetType
	mov r0, #0x2c
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbSubFixBac
	stmia sp, {r3, r5}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, #9
	bl StageTask__SetAnimation
	mov r0, r4
	bl SailObject_InitCommon
	ldr r0, [r4, #0x20]
	mov r3, #0x1000
	orr r0, r0, #0x20000
	str r0, [r4, #0x20]
	ldr r2, [r4, #0x24]
	mov r1, r6
	orr r2, r2, #1
	str r2, [r4, #0x24]
	ldr ip, [r4, #0x20]
	mov r0, r4
	orr ip, ip, #0x24
	orr ip, ip, #0x1000
	str ip, [r4, #0x20]
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	str r3, [r4, #0x40]
	ldr ip, [r4, #0x134]
	mov r2, #0
	ldr r3, [ip, #0xf4]
	bic r3, r3, #0x3f000000
	orr r3, r3, #0x28000000
	str r3, [ip, #0xf4]
	bl StageTask__SetParent
	ldr r1, =SailSubTargetLockOnHUD2_State
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Fires the player's torpedo at an enemy.
NONMATCH_FUNC StageTask *SailSubTorpedo1__Create(StageTask *player, StageTask *target)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_EFFECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_torpedo.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_35), SailManager__GetArchive());
    work->userFlag |= 0x20000000 | 0x40;
    SailObject_InitCommon(work);

    SailObject_GetCollisionOffset(player, &work->position);
    work->position.z += 0x12000;

    MtxFx33 rotation;
    MTX_RotY33(&rotation, SinFX((s32)(u16)-player->dir.y), CosFX((s32)(u16)-player->dir.y));
    MTX_MultVec33(&work->position, &rotation, &work->position);
    VEC_Add(&work->position, &player->position, &work->position);

    StageTask__SetParent(work, player, 0);
    SailObject_InitColliderForCommon(work, &worker->collider[0], 1);
    SailObject_InitColliderBox(work, 1, 0x800, NULL);

    worker->player               = target;
    worker->startEmissionColor.x = work->position.x;
    worker->startEmissionColor.y = work->position.y;
    worker->startEmissionColor.z = work->position.z;
    SailObject_LookAtPlayer(work);
    SailObject_HandleLookAt(work);
    EffectSailSubmarineWater2__Create(work);

    SailAudio__PlaySpatialSequence(NULL, 0x49, NULL);
    SetTaskState(work, SailSubTorpedo_State);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0x2c
	mov r7, r0
	mov r6, r1
	bl CreateStageTask_
	mov r5, r0
	mov r1, #2
	bl StageTask__SetType
	mov r0, r5
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r4, r0
	mov r0, #0x23
	bl GetObjectFileWork
	mov r8, r0
	bl SailManager__GetArchive
	str r8, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbTorpedoNsbmd_1
	mov r0, r5
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, [r5, #0x24]
	mov r0, r5
	orr r1, r1, #0x20000000
	orr r1, r1, #0x40
	str r1, [r5, #0x24]
	bl SailObject_InitCommon
	mov r0, r7
	add r1, r5, #0x44
	bl SailObject_GetCollisionOffset
	ldr r1, [r5, #0x4c]
	ldr r3, =FX_SinCosTable_
	add r1, r1, #0x12000
	str r1, [r5, #0x4c]
	ldrh r1, [r7, #0x32]
	add r0, sp, #8
	rsb r1, r1, #0
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	add r2, r2, #1
	mov r2, r2, lsl #1
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	add r0, r5, #0x44
	add r1, sp, #8
	mov r2, r0
	bl MTX_MultVec33
	add r0, r5, #0x44
	add r1, r7, #0x44
	mov r2, r0
	bl VEC_Add
	mov r1, r7
	mov r0, r5
	mov r2, #0
	bl StageTask__SetParent
	mov r0, r5
	add r1, r4, #0x28
	mov r2, #1
	bl SailObject_InitColliderForCommon
	mov r0, r5
	mov r1, #1
	mov r2, #0x800
	mov r3, #0
	bl SailObject_InitColliderBox
	str r6, [r4, #0x15c]
	ldr r1, [r5, #0x44]
	mov r0, r5
	str r1, [r4, #0x138]
	ldr r1, [r5, #0x48]
	str r1, [r4, #0x13c]
	ldr r1, [r5, #0x4c]
	str r1, [r4, #0x140]
	bl SailObject_LookAtPlayer
	mov r0, r5
	bl SailObject_HandleLookAt
	mov r0, r5
	bl EffectSailSubmarineWater2__Create
	mov r0, #0
	mov r2, r0
	mov r1, #0x49
	bl SailAudio__PlaySpatialSequence
	ldr r1, =SailSubTorpedo_State
	mov r0, r5
	str r1, [r5, #0xf4]
	add sp, sp, #0x2c
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Fires an enemy's torpedo at the player, from a place beside it.
NONMATCH_FUNC StageTask *SailSubTorpedo2__Create(StageTask *enemy, StageTask *target, const VecFx32 *offset)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_torpedo.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_35), SailManager__GetArchive());
    work->userFlag |= 0x20000000 | 0x40;
    SailObject_InitCommon(work);

    MtxFx33 rotation;
    MTX_RotY33(&rotation, SinFX((s32)(u16)-enemy->dir.y), CosFX((s32)(u16)-enemy->dir.y));
    MTX_MultVec33(offset, &rotation, &work->position);
    VEC_Add(&work->position, &enemy->position, &work->position);

    StageTask__SetParent(work, enemy, 0);
    SailObject_InitColliderForCommon(work, &worker->collider[0], 1);
    SailObject_InitColliderBox(work, 1, 0x800, NULL);

    worker->collider[0].atkPower = 0x12000;
    if (enemy->state == SailSubDepth_State_Path)
        worker->collider[0].atkPower = 0x40000;

    worker->player               = target;
    worker->startEmissionColor.x = work->position.x;
    worker->startEmissionColor.y = work->position.y;
    worker->startEmissionColor.z = work->position.z;
    SailObject_LookAtPlayer(work);
    SailObject_HandleLookAt(work);
    EffectSailSubmarineWater2__Create(work);
    StageTask__InitSeqPlayer(work);

    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x49, &work->position);
    SetTaskState(work, SailSubTorpedo_State);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #0x2c
	mov r8, r0
	mov r7, r1
	mov r6, r2
	bl CreateStageTask_
	mov r4, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r4
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r5, r0
	mov r0, #0x23
	bl GetObjectFileWork
	mov r9, r0
	bl SailManager__GetArchive
	str r9, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbTorpedoNsbmd_1
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, [r4, #0x24]
	mov r0, r4
	orr r1, r1, #0x20000000
	orr r1, r1, #0x40
	str r1, [r4, #0x24]
	bl SailObject_InitCommon
	ldrh r1, [r8, #0x32]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #8
	rsb r1, r1, #0
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	add r2, r2, #1
	mov r2, r2, lsl #1
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	mov r0, r6
	add r1, sp, #8
	add r2, r4, #0x44
	bl MTX_MultVec33
	add r0, r4, #0x44
	add r1, r8, #0x44
	mov r2, r0
	bl VEC_Add
	mov r0, r4
	mov r1, r8
	mov r2, #0
	bl StageTask__SetParent
	mov r0, r4
	add r1, r5, #0x28
	mov r2, #1
	bl SailObject_InitColliderForCommon
	mov r0, r4
	mov r1, #1
	mov r2, #0x800
	mov r3, #0
	bl SailObject_InitColliderBox
	mov r0, #0x12000
	str r0, [r5, #0x98]
	ldr r1, [r8, #0xf4]
	ldr r0, =SailSubDepth_State_Path
	cmp r1, r0
	moveq r0, #0x40000
	streq r0, [r5, #0x98]
	str r7, [r5, #0x15c]
	ldr r1, [r4, #0x44]
	mov r0, r4
	str r1, [r5, #0x138]
	ldr r1, [r4, #0x48]
	str r1, [r5, #0x13c]
	ldr r1, [r4, #0x4c]
	str r1, [r5, #0x140]
	bl SailObject_LookAtPlayer
	mov r0, r4
	bl SailObject_HandleLookAt
	mov r0, r4
	bl EffectSailSubmarineWater2__Create
	mov r0, r4
	bl StageTask__InitSeqPlayer
	ldr r0, [r4, #0x138]
	mov r1, #0x49
	add r2, r4, #0x44
	bl SailAudio__PlaySpatialSequence
	ldr r1, =SailSubTorpedo_State
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #0x2c
	ldmia sp!, {r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Makes an enemy boat.
NONMATCH_FUNC StageTask *SailSubBoat02__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_s_boat02.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_83), SailManager__GetArchive());
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);
    worker->voyagePosition.y -= SAILSUB_SINK;
    worker->score = 100;
    work->userFlag |= 2;

    VecFx32 offset;
    offset.x = 0;
    offset.z = 0;
    offset.y = FLOAT_TO_FX32(1.0);
    SailObject_SetCollisionOffset(work, &offset);

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x2000, NULL);
    StageTask__InitSeqPlayer(work);
    SailSubBoat_SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x14
	mov r7, r0
	bl CreateStageTask_
	mov r5, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r5
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r4, r0
	mov r0, #0x53
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	str r6, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbSBoat02Nsbmd_1
	mov r0, r5
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, [r5, #0x24]
	mov r0, r5
	orr r1, r1, #0x20000000
	str r1, [r5, #0x24]
	bl SailObject_InitCommon
	mov r1, r7
	mov r0, r5
	bl SailObject_InitFromMapObject
	ldr r1, [r4, #0x174]
	mov r0, #0x64
	sub r1, r1, #0x10000
	str r1, [r4, #0x174]
	str r0, [r4, #0x118]
	ldr r1, [r5, #0x24]
	mov r0, #0
	orr r1, r1, #2
	str r1, [r5, #0x24]
	str r0, [sp, #8]
	str r0, [sp, #0x10]
	mov r0, #0x1000
	str r0, [sp, #0xc]
	mov r0, r5
	add r1, sp, #8
	bl SailObject_SetCollisionOffset
	add r1, r4, #0x28
	mov r0, r5
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r5
	mov r2, #0x2000
	mov r3, r1
	bl SailObject_InitColliderBox
	mov r0, r5
	bl StageTask__InitSeqPlayer
	mov r0, r5
	bl SailSubBoat_SetupObject
	mov r0, r5
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes a diving enemy, which follows one of the paths after it has come up.
NONMATCH_FUNC StageTask *SailSubDepth__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_s_depth.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_84), SailManager__GetArchive());
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);
    worker->voyagePosition.y -= SAILSUB_SINK;
    worker->score = 500;

    // whether the path is mirrored
    worker->startEmissionColor.x = mapObject->viewRange;
    worker->startEmissionColor.y = mapObject->param;
    if ((mapObject->flags & SAILMAPOBJECT_FLAG_80000000) != 0)
        worker->startEmissionColor.y ^= 1;

    work->userFlag |= 2 | SAILSUB_FLAG_BEATS;

    VecFx32 offset = { 0 };
    SailObject_SetCollisionOffset(work, &offset);

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x2800, NULL);
    work->scale.x = work->scale.y = work->scale.z = 0xC00;

    StageTask__InitTblWork(work, NULL);

    switch (mapObject->type)
    {
        default:
            ObjTblWorkMoveSet(work->tbl_work, (OBS_MOVE_TBL *)sSailSubDepthPathA);
            break;

        case 15:
            ObjTblWorkMoveSet(work->tbl_work, (OBS_MOVE_TBL *)sSailSubDepthPathB);
            break;

        case 16:
            ObjTblWorkMoveSet(work->tbl_work, (OBS_MOVE_TBL *)sSailSubDepthPathC);
            break;

        case 17:
            ObjTblWorkMoveSet(work->tbl_work, (OBS_MOVE_TBL *)sSailSubDepthPathB);
            break;

        case 18:
            ObjTblWorkMoveSet(work->tbl_work, (OBS_MOVE_TBL *)sSailSubDepthPathE);
            break;

        case 19:
            ObjTblWorkMoveSet(work->tbl_work, (OBS_MOVE_TBL *)sSailSubDepthPathD);
            break;

        case 22:
            ObjTblWorkMoveSet(work->tbl_work, (OBS_MOVE_TBL *)sSailSubDepthPathF);
            break;

        case 23:
            ObjTblWorkMoveSet(work->tbl_work, (OBS_MOVE_TBL *)sSailSubDepthPathG);
            break;
    }

    if (worker->startEmissionColor.y != 0)
        work->tbl_work->flags ^= 0x20;

    work->tbl_work->angle.z = -mapObject->viewRange << 8;
    work->moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
    ObjObjectTblWork(work);

    StageTask__InitSeqPlayer(work);
    SailSubDepth_SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x14
	mov r6, r0
	bl CreateStageTask_
	mov r4, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r4
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r5, r0
	mov r0, #0x54
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbSDepthNsbmd_0
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, [r4, #0x24]
	mov r0, r4
	orr r1, r1, #0x20000000
	str r1, [r4, #0x24]
	bl SailObject_InitCommon
	mov r0, r4
	mov r1, r6
	bl SailObject_InitFromMapObject
	ldr r1, [r5, #0x174]
	mov r0, #0x1f4
	sub r1, r1, #0x10000
	str r1, [r5, #0x174]
	str r0, [r5, #0x118]
	ldr r0, [r6, #0x28]
	add r1, sp, #8
	str r0, [r5, #0x138]
	ldr r0, [r6, #0x38]
	str r0, [r5, #0x13c]
	ldr r0, [r6, #0x34]
	tst r0, #0x80000000
	ldrne r0, [r5, #0x13c]
	eorne r0, r0, #1
	strne r0, [r5, #0x13c]
	ldr r0, [r4, #0x24]
	orr r0, r0, #2
	orr r2, r0, #0x100
	str r2, [r4, #0x24]
	mov r2, #0
	mov r0, r4
	str r2, [sp, #8]
	str r2, [sp, #0xc]
	str r2, [sp, #0x10]
	bl SailObject_SetCollisionOffset
	mov r0, r4
	add r1, r5, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r4
	mov r3, r1
	mov r2, #0x2800
	bl SailObject_InitColliderBox
	mov r0, #0xc00
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	mov r0, r4
	mov r1, #0
	bl StageTask__InitTblWork
	ldrh r0, [r6, #0x30]
	sub r0, r0, #0xf
	cmp r0, #8
	addls pc, pc, r0, lsl #2
	b _02180B74
_02180B50:
	b _02180B84
	b _02180B94
	b _02180BA4
	b _02180BB4
	b _02180BC4
	b _02180B74
	b _02180B74
	b _02180BD4
	b _02180BE4
_02180B74:
	ldr r0, [r4, #0x140]
	ldr r1, =_0218C444
	bl ObjTblWorkMoveSet
	b _02180BF0
_02180B84:
	ldr r0, [r4, #0x140]
	ldr r1, =_0218C4B4
	bl ObjTblWorkMoveSet
	b _02180BF0
_02180B94:
	ldr r0, [r4, #0x140]
	ldr r1, =_0218C524
	bl ObjTblWorkMoveSet
	b _02180BF0
_02180BA4:
	ldr r0, [r4, #0x140]
	ldr r1, =_0218C4B4
	bl ObjTblWorkMoveSet
	b _02180BF0
_02180BB4:
	ldr r0, [r4, #0x140]
	ldr r1, =_0218C63C
	bl ObjTblWorkMoveSet
	b _02180BF0
_02180BC4:
	ldr r0, [r4, #0x140]
	ldr r1, =_0218C594
	bl ObjTblWorkMoveSet
	b _02180BF0
_02180BD4:
	ldr r0, [r4, #0x140]
	ldr r1, =_0218C6E4
	bl ObjTblWorkMoveSet
	b _02180BF0
_02180BE4:
	ldr r0, [r4, #0x140]
	ldr r1, =_0218C7A8
	bl ObjTblWorkMoveSet
_02180BF0:
	ldr r0, [r5, #0x13c]
	cmp r0, #0
	beq _02180C0C
	ldr r1, [r4, #0x140]
	ldr r0, [r1, #0x10]
	eor r0, r0, #0x20
	str r0, [r1, #0x10]
_02180C0C:
	ldr r1, [r6, #0x28]
	ldr r0, [r4, #0x140]
	rsb r1, r1, #0
	mov r1, r1, lsl #8
	strh r1, [r0, #0x30]
	ldr r1, [r4, #0x1c]
	mov r0, r4
	orr r1, r1, #0x2000
	str r1, [r4, #0x1c]
	bl ObjObjectTblWork
	mov r0, r4
	bl StageTask__InitSeqPlayer
	mov r0, r4
	bl SailSubDepth_SetupObject
	mov r0, r4
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes a mine that floats towards the player.
NONMATCH_FUNC StageTask *SailSubMine__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjObjectAction3dBACLoad(work, NULL, "sb_mine.bac", OBJ_DATA_GFX_NONE, OBJ_DATA_GFX_NONE, GetObjectDataWork(OBJDATAWORK_2), SailManager__GetArchive());
    ObjObjectActionAllocTexture(work, 0, 0, GetObjectFileWork(OBJDATAWORK_54));
    work->obj_2dIn3d->ani.animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS | ANIMATOR_FLAG_DISABLE_PALETTES;
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);
    worker->voyagePosition.y -= SAILSUB_SINK;
    worker->score = 200;
    work->userFlag |= 2;

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x2000, NULL);
    worker->collider[0].atkPower = 0x1E000;

    StageTask__InitSeqPlayer(work);
    SailSubMine_SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r7, r0
	bl CreateStageTask_
	mov r5, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r5
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r4, r0
	mov r0, #2
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r1, #0
	stmia sp, {r1, r6}
	str r0, [sp, #8]
	ldr r2, =aSbMineBac_1
	mov r0, r5
	mov r3, r1
	bl ObjObjectAction3dBACLoad
	mov r0, #0x36
	bl GetObjectFileWork
	mov r1, #0
	mov r3, r0
	mov r0, r5
	mov r2, r1
	bl ObjObjectActionAllocTexture
	ldr r2, [r5, #0x134]
	mov r0, r5
	ldr r1, [r2, #0xcc]
	orr r1, r1, #0x18
	str r1, [r2, #0xcc]
	bl SailObject_InitCommon
	mov r1, r7
	mov r0, r5
	bl SailObject_InitFromMapObject
	ldr r1, [r4, #0x174]
	mov r0, #0xc8
	sub r1, r1, #0x10000
	str r1, [r4, #0x174]
	str r0, [r4, #0x118]
	ldr r1, [r5, #0x24]
	mov r0, r5
	orr r1, r1, #2
	str r1, [r5, #0x24]
	add r1, r4, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r5
	mov r2, #0x2000
	mov r3, r1
	bl SailObject_InitColliderBox
	mov r0, #0x1e000
	str r0, [r4, #0x98]
	mov r0, r5
	bl StageTask__InitSeqPlayer
	mov r0, r5
	bl SailSubMine_SetupObject
	mov r0, r5
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes a mine that comes up from below, stops and sinks again.
NONMATCH_FUNC StageTask *SailSubMine2__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjObjectAction3dBACLoad(work, NULL, "sb_mine.bac", OBJ_DATA_GFX_NONE, OBJ_DATA_GFX_NONE, GetObjectDataWork(OBJDATAWORK_2), SailManager__GetArchive());
    ObjObjectActionAllocTexture(work, 0, 0, GetObjectFileWork(OBJDATAWORK_54));
    work->obj_2dIn3d->ani.animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS | ANIMATOR_FLAG_DISABLE_PALETTES;
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);
    worker->voyagePosition.y -= SAILSUB_SINK;
    worker->score = 200;
    work->userFlag |= 2;

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x2000, NULL);
    worker->collider[0].atkPower = 0x1E000;
    work->moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;

    StageTask__InitSeqPlayer(work);
    SailSubMine2_SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r7, r0
	bl CreateStageTask_
	mov r5, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r5
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r4, r0
	mov r0, #2
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	mov r1, #0
	stmia sp, {r1, r6}
	str r0, [sp, #8]
	ldr r2, =aSbMineBac_1
	mov r0, r5
	mov r3, r1
	bl ObjObjectAction3dBACLoad
	mov r0, #0x36
	bl GetObjectFileWork
	mov r1, #0
	mov r3, r0
	mov r0, r5
	mov r2, r1
	bl ObjObjectActionAllocTexture
	ldr r2, [r5, #0x134]
	mov r0, r5
	ldr r1, [r2, #0xcc]
	orr r1, r1, #0x18
	str r1, [r2, #0xcc]
	bl SailObject_InitCommon
	mov r1, r7
	mov r0, r5
	bl SailObject_InitFromMapObject
	ldr r1, [r4, #0x174]
	mov r0, #0xc8
	sub r1, r1, #0x10000
	str r1, [r4, #0x174]
	str r0, [r4, #0x118]
	ldr r1, [r5, #0x24]
	mov r0, r5
	orr r1, r1, #2
	str r1, [r5, #0x24]
	add r1, r4, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r5
	mov r2, #0x2000
	mov r3, r1
	bl SailObject_InitColliderBox
	mov r0, #0x1e000
	str r0, [r4, #0x98]
	ldr r1, [r5, #0x1c]
	mov r0, r5
	orr r1, r1, #0x2000
	str r1, [r5, #0x1c]
	bl StageTask__InitSeqPlayer
	mov r0, r5
	bl SailSubMine2_SetupObject
	mov r0, r5
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes a big shark.
NONMATCH_FUNC StageTask *SailSubShark__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_b_shark.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_85), SailManager__GetArchive());
    ObjAction3dNNMotionLoad(work, NULL, "sb_b_shark.nsbca", GetObjectDataWork(OBJDATAWORK_86), SailManager__GetArchive());
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);
    if ((mapObject->flags & SAILMAPOBJECT_FLAG_80000000) != 0)
        worker->startEmissionColor.y ^= 1;

    worker->voyagePosition.y -= SAILSUB_SINK;
    worker->score = 400;
    work->userFlag |= 2 | SAILSUB_FLAG_BEATS;

    VecFx32 offset = { 0 };
    SailObject_SetCollisionOffset(work, &offset);
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(3.0);

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x2800, NULL);
    worker->collider[0].atkPower = 0x30000;

    StageTask__InitTblWork(work, NULL);
    ObjTblWorkMoveSet(work->tbl_work, (OBS_MOVE_TBL *)sSailSubSharkPath);

    switch (mapObject->type)
    {
        case 6:
        case 8:
        case 10:
        case 21:
            work->tbl_work->flags |= 0x20;
            break;
    }

    if (worker->startEmissionColor.y != 0)
        work->tbl_work->flags ^= 0x20;

    work->tbl_work->angle.z = -mapObject->viewRange << 8;
    work->moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
    ObjObjectTblWork(work);

    StageTask__InitSeqPlayer(work);
    SailSubShark_SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x14
	mov r6, r0
	bl CreateStageTask_
	mov r4, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r4
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r5, r0
	mov r0, #0x55
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbBSharkNsbmd_0
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, #0x56
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r0, [sp]
	ldr r2, =aSbBSharkNsbca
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
	ldr r0, [r6, #0x34]
	tst r0, #0x80000000
	ldrne r0, [r5, #0x13c]
	eorne r0, r0, #1
	strne r0, [r5, #0x13c]
	ldr r1, [r5, #0x174]
	mov r0, #0x190
	sub r1, r1, #0x10000
	str r1, [r5, #0x174]
	str r0, [r5, #0x118]
	ldr r0, [r4, #0x24]
	add r1, sp, #8
	orr r0, r0, #2
	orr r2, r0, #0x100
	str r2, [r4, #0x24]
	mov r2, #0
	mov r0, r4
	str r2, [sp, #8]
	str r2, [sp, #0xc]
	str r2, [sp, #0x10]
	bl SailObject_SetCollisionOffset
	mov r3, #0x3000
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	mov r0, r4
	add r1, r5, #0x28
	mov r2, #0
	str r3, [r4, #0x40]
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r4
	mov r3, r1
	mov r2, #0x2800
	bl SailObject_InitColliderBox
	mov r0, #0x30000
	str r0, [r5, #0x98]
	mov r0, r4
	mov r1, #0
	bl StageTask__InitTblWork
	ldr r0, [r4, #0x140]
	ldr r1, =_0218C47C
	bl ObjTblWorkMoveSet
	ldrh r0, [r6, #0x30]
	cmp r0, #6
	cmpne r0, #8
	cmpne r0, #0xa
	cmpne r0, #0x15
	bne _0218100C
	ldr r1, [r4, #0x140]
	ldr r0, [r1, #0x10]
	orr r0, r0, #0x20
	str r0, [r1, #0x10]
_0218100C:
	ldr r0, [r5, #0x13c]
	cmp r0, #0
	beq _02181028
	ldr r1, [r4, #0x140]
	ldr r0, [r1, #0x10]
	eor r0, r0, #0x20
	str r0, [r1, #0x10]
_02181028:
	ldr r1, [r6, #0x28]
	ldr r0, [r4, #0x140]
	rsb r1, r1, #0
	mov r1, r1, lsl #8
	strh r1, [r0, #0x30]
	ldr r1, [r4, #0x1c]
	mov r0, r4
	orr r1, r1, #0x2000
	str r1, [r4, #0x1c]
	bl ObjObjectTblWork
	mov r0, r4
	bl StageTask__InitSeqPlayer
	mov r0, r4
	bl SailSubShark_SetupObject
	mov r0, r4
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes an item box floating in a submarine course.
NONMATCH_FUNC StageTask *SailSubItem__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjObjectAction3dBACLoad(work, NULL, "sb_item.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_37), SailManager__GetArchive());
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);
    worker->voyagePosition.y -= SAILSUB_SINK;
    worker->score = 100;
    work->userFlag |= SAILSUB_FLAG_ANY_TIME;

    work->userWork = mapObject->viewRange;
    if (work->userWork > 16)
        work->userWork = 0;

    if (manager->missionType == 6 && work->userWork <= 3)
        work->userWork = 11;

    work->displayFlag |= DISPLAY_FLAG_FLIP_X;
    StageTask__SetAnimation(work, (work->userWork >> 2) + 1);

    VecFx32 offset = { 0 };
    SailObject_SetCollisionOffset(work, &offset);

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x2000, NULL);
    StageTask__GetCollider(work, 0)->hitPower = 0;
    work->scale.x = work->scale.y = work->scale.z = 0x280;

    StageTask__InitSeqPlayer(work);
    SailSubBoat_SetupObject(work);
    CreateSailItemBoxCase(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0x18
	mov r7, r0
	bl SailManager__GetWork
	mov r6, r0
	bl CreateStageTask_
	mov r4, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r4
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r5, r0
	mov r0, #0x25
	bl GetObjectFileWork
	mov r8, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbItemBac_0
	stmia sp, {r3, r8}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	bl SailObject_InitCommon
	mov r0, r4
	mov r1, r7
	bl SailObject_InitFromMapObject
	ldr r1, [r5, #0x174]
	mov r0, #0x64
	sub r1, r1, #0x10000
	str r1, [r5, #0x174]
	str r0, [r5, #0x118]
	ldr r0, [r4, #0x24]
	orr r0, r0, #0x10000
	str r0, [r4, #0x24]
	ldr r0, [r7, #0x28]
	str r0, [r4, #0x28]
	cmp r0, #0x10
	movhi r0, #0
	strhi r0, [r4, #0x28]
	ldrh r0, [r6, #0x12]
	cmp r0, #6
	bne _0218113C
	ldr r0, [r4, #0x28]
	cmp r0, #3
	movls r0, #0xb
	strls r0, [r4, #0x28]
_0218113C:
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #1
	str r1, [r4, #0x20]
	ldr r1, [r4, #0x28]
	mov r1, r1, lsr #2
	add r1, r1, #1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	mov r2, #0
	add r1, sp, #0xc
	mov r0, r4
	str r2, [sp, #0xc]
	str r2, [sp, #0x10]
	str r2, [sp, #0x14]
	bl SailObject_SetCollisionOffset
	mov r0, r4
	add r1, r5, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r4
	mov r2, #0x2000
	mov r3, r1
	bl SailObject_InitColliderBox
	mov r0, r4
	mov r1, #0
	bl StageTask__GetCollider
	mov r1, #0
	strh r1, [r0, #0x2c]
	mov r0, #0x280
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	mov r0, r4
	bl StageTask__InitSeqPlayer
	mov r0, r4
	bl SailSubBoat_SetupObject
	mov r0, r4
	bl CreateSailItemBoxCase
	mov r0, r4
	add sp, sp, #0x18
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Notes where on the screen an enemy is, for the marks drawn on it.
NONMATCH_FUNC void SailSubTargetLockOnHUD_UpdateLockOnPos(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    VecFx32 position;
    SailObject_GetCollisionOffset(work, &position);
    position.y = -position.y;
    VEC_Add(&position, &work->position, &position);
    position.y = -position.y;

    int x, y;
    NNS_G3dWorldPosToScrPos(&position, &x, &y);
    worker->lockOnPos.x = x;
    worker->lockOnPos.y = y;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x14
	mov r5, r0
	add r1, sp, #8
	ldr r4, [r5, #0x124]
	bl SailObject_GetCollisionOffset
	ldr r1, [sp, #0xc]
	add r0, sp, #8
	rsb r1, r1, #0
	str r1, [sp, #0xc]
	mov r2, r0
	add r1, r5, #0x44
	bl VEC_Add
	ldr r1, [sp, #0xc]
	add r0, sp, #8
	rsb r3, r1, #0
	add r1, sp, #4
	add r2, sp, #0
	str r3, [sp, #0xc]
	bl NNS_G3dWorldPosToScrPos
	ldr r1, [sp, #4]
	add r0, r4, #0x100
	strh r1, [r0, #0x88]
	ldr r1, [sp]
	strh r1, [r0, #0x8a]
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Puts a mark where its enemy is on the screen.
NONMATCH_FUNC void SailSubTargetLockOnHUD_SetPosition(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *enemy = GetStageTaskWorker(work->parentObj, SailObject);

    work->position.x = enemy->lockOnPos.x << FX32_SHIFT;
    work->position.y = enemy->lockOnPos.y << FX32_SHIFT;
    work->position.z = 0;
#else
    // clang-format off
	ldr r1, [r0, #0x11c]
	mov r2, #0
	ldr r1, [r1, #0x124]
	add r1, r1, #0x100
	ldrsh r3, [r1, #0x88]
	mov r3, r3, lsl #0xc
	str r3, [r0, #0x44]
	ldrsh r1, [r1, #0x8a]
	mov r1, r1, lsl #0xc
	str r1, [r0, #0x48]
	str r2, [r0, #0x4c]
	bx lr
// clang-format on
#endif
}

// Closes a ring on its enemy and judges how close to its time it was touched.
NONMATCH_FUNC void SailSubTargetHUD_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailSubTargetHUD *worker = GetStageTaskWorker(work, SailSubTargetHUD);
    StageTask *enemy         = work->parentObj;
    OBS_RECT_WORK *rect      = StageTask__GetCollider(work, 0);

    if (work->userTimer <= worker->time + 5)
    {
        work->scale.x = work->scale.y = work->scale.z = MultiplyFX(FLOAT_TO_FX32(1.0), FX_Div((worker->time + 5 - work->userTimer) << FX32_SHIFT, (worker->time + 5) << FX32_SHIFT)) + 0xE00;

        if (work->userTimer == worker->time + 5 && (work->userFlag & SAILSUB_FLAG_TOUCHED) == 0)
        {
            StageTask__SetAnimation(work, 10);
            work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            SailObject_SetSpriteColor(work, 0x7FFF);
        }
    }

    if (work->userTimer == 4)
        rect->flag &= ~OBS_RECT_WORK_FLAG_NO_HIT_CHECKS;

    if ((rect->flag & OBS_RECT_WORK_FLAG_SYS_WILL_DEF_THIS_FRAME) != 0)
    {
        rect->flag &= ~OBS_RECT_WORK_FLAG_SYS_WILL_DEF_THIS_FRAME;

        s32 time = worker->time;
        if (work->userTimer < time && (work->userFlag & SAILSUB_FLAG_ANY_TIME) == 0)
        {
            work->userTimer = time + 30;
        }
        else
        {
            work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
            work->userFlag |= SAILSUB_FLAG_TOUCHED;
            StageTask__SetAnimation(work, 11);
            work->displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
            SailObject_SetSpriteColor(work, 0x7FFF);
            work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);

            s32 off = MATH_ABS(work->userTimer - (worker->time + 15));
            if (off <= 2)
                work->userFlag |= SAILSUB_FLAG_PERFECT;
            else if (off <= 8)
                work->userFlag |= SAILSUB_FLAG_GREAT;
            else
                work->userFlag |= SAILSUB_FLAG_GOOD;

            s32 sound = 0x45;
            if ((work->userFlag & SAILSUB_FLAG_PERFECT) != 0)
                sound = 0x74;

            if (enemy != NULL)
                SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, sound, &enemy->position);
            else
                SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, sound, NULL);
        }
    }

    if ((work->userFlag & SAILSUB_FLAG_TOUCHED) == 0 && (work->flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) == 0 && (work->userFlag & SAILSUB_FLAG_ANY_TIME) == 0
        && work->userTimer >= worker->time + 30)
    {
        work->userFlag |= SAILSUB_FLAG_LOST;
        StageTask__SetAnimation(work, 13);
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
        SailObject_SetSpriteColor(work, 0x7FFF);
        work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
        work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
        work->shakeTimer = FLOAT_TO_FX32(4.0);

        if (enemy != NULL)
            SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x47, &enemy->position);
        else
            SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x47, NULL);
    }

    if (StageTask__GetAnimID(work) >= 11 && (work->displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    if (enemy != NULL)
        SailSubTargetLockOnHUD_SetPosition(work);

    worker->circle.position = work->position;
    work->userTimer++;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	ldr r6, [r7, #0x124]
	mov r1, #0
	ldr r4, [r7, #0x11c]
	bl StageTask__GetCollider
	ldr r1, [r6, #0x10]
	ldr r2, [r7, #0x2c]
	add r1, r1, #5
	mov r5, r0
	cmp r2, r1
	bgt _02181344
	sub r0, r1, r2
	mov r0, r0, lsl #0xc
	mov r1, r1, lsl #0xc
	bl FX_Div
	mov r1, r0, asr #0x1f
	mov r2, r1, lsl #0xc
	mov r1, #0x800
	adds r1, r1, r0, lsl #12
	orr r2, r2, r0, lsr #20
	adc r0, r2, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r0, r1, #0xe00
	str r0, [r7, #0x38]
	str r0, [r7, #0x3c]
	str r0, [r7, #0x40]
	ldr r0, [r6, #0x10]
	ldr r1, [r7, #0x2c]
	add r0, r0, #5
	cmp r1, r0
	bne _02181344
	ldr r0, [r7, #0x24]
	tst r0, #0x80
	bne _02181344
	mov r0, r7
	mov r1, #0xa
	bl StageTask__SetAnimation
	ldr r0, [r7, #0x20]
	ldr r1, =0x00007FFF
	orr r2, r0, #4
	mov r0, r7
	str r2, [r7, #0x20]
	bl SailObject_SetSpriteColor
_02181344:
	ldr r0, [r7, #0x2c]
	cmp r0, #4
	ldreq r0, [r5, #0x18]
	biceq r0, r0, #0x800
	streq r0, [r5, #0x18]
	ldr r0, [r5, #0x18]
	tst r0, #0x100
	beq _02181450
	bic r0, r0, #0x100
	str r0, [r5, #0x18]
	ldr r1, [r6, #0x10]
	ldr r0, [r7, #0x2c]
	cmp r0, r1
	bge _02181390
	ldr r0, [r7, #0x24]
	tst r0, #0x10000
	addeq r0, r1, #0x1e
	streq r0, [r7, #0x2c]
	beq _02181450
_02181390:
	ldr r1, [r7, #0x18]
	mov r0, r7
	orr r1, r1, #2
	str r1, [r7, #0x18]
	ldr r2, [r7, #0x24]
	mov r1, #0xb
	orr r2, r2, #0x80
	str r2, [r7, #0x24]
	bl StageTask__SetAnimation
	ldr r0, [r7, #0x20]
	ldr r1, =0x00007FFF
	bic r2, r0, #4
	mov r0, r7
	str r2, [r7, #0x20]
	bl SailObject_SetSpriteColor
	mov r0, #0x1000
	str r0, [r7, #0x38]
	str r0, [r7, #0x3c]
	str r0, [r7, #0x40]
	ldr r0, [r6, #0x10]
	ldr r1, [r7, #0x2c]
	add r0, r0, #0xf
	subs r0, r1, r0
	rsbmi r0, r0, #0
	cmp r0, #2
	bgt _02181408
	ldr r0, [r7, #0x24]
	orr r0, r0, #0x2000
	str r0, [r7, #0x24]
	b _02181420
_02181408:
	cmp r0, #8
	ldr r0, [r7, #0x24]
	orrle r0, r0, #0x1000
	strle r0, [r7, #0x24]
	orrgt r0, r0, #0x800
	strgt r0, [r7, #0x24]
_02181420:
	ldr r0, [r7, #0x24]
	mov r1, #0x45
	tst r0, #0x2000
	movne r1, #0x74
	cmp r4, #0
	ldr r0, [r7, #0x138]
	beq _02181448
	add r2, r4, #0x44
	bl SailAudio__PlaySpatialSequence
	b _02181450
_02181448:
	mov r2, #0
	bl SailAudio__PlaySpatialSequence
_02181450:
	ldr r2, [r7, #0x24]
	tst r2, #0x80
	bne _021814F8
	ldr r0, [r7, #0x18]
	tst r0, #2
	bne _021814F8
	tst r2, #0x10000
	bne _021814F8
	ldr r0, [r6, #0x10]
	ldr r1, [r7, #0x2c]
	add r0, r0, #0x1e
	cmp r1, r0
	blt _021814F8
	orr r1, r2, #0x400
	str r1, [r7, #0x24]
	mov r0, r7
	mov r1, #0xd
	bl StageTask__SetAnimation
	ldr r0, [r7, #0x20]
	ldr r1, =0x00007FFF
	bic r2, r0, #4
	mov r0, r7
	str r2, [r7, #0x20]
	bl SailObject_SetSpriteColor
	ldr r1, [r7, #0x18]
	mov r0, #0x1000
	orr r1, r1, #2
	str r1, [r7, #0x18]
	str r0, [r7, #0x38]
	str r0, [r7, #0x3c]
	str r0, [r7, #0x40]
	mov r0, #0x4000
	str r0, [r7, #4]
	cmp r4, #0
	ldr r0, [r7, #0x138]
	mov r1, #0x47
	beq _021814F0
	add r2, r4, #0x44
	bl SailAudio__PlaySpatialSequence
	b _021814F8
_021814F0:
	mov r2, #0
	bl SailAudio__PlaySpatialSequence
_021814F8:
	mov r0, r7
	bl StageTask__GetAnimID
	cmp r0, #0xb
	blo _02181524
	ldr r0, [r7, #0x20]
	tst r0, #8
	beq _02181524
	ldr r0, [r7, #0x18]
	orr r0, r0, #4
	str r0, [r7, #0x18]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02181524:
	cmp r4, #0
	beq _02181534
	mov r0, r7
	bl SailSubTargetLockOnHUD_SetPosition
_02181534:
	add r0, r7, #0x44
	add r3, r6, #4
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r7, #0x2c]
	add r0, r0, #1
	str r0, [r7, #0x2c]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// As a ring that is touched once, but the enemy is beaten only by holding on to it to its animation's beat.
NONMATCH_FUNC void SailSubTargetHUD_State_Beats(StageTask *work)
{
#ifdef NON_MATCHING
    SailSubTargetHUD *worker = GetStageTaskWorker(work, SailSubTargetHUD);
    StageTask *enemy         = work->parentObj;
    OBS_RECT_WORK *rect      = StageTask__GetCollider(work, 0);

    if (StageTask__GetAnimID(work) < 9 && work->userTimer <= worker->time + 5)
    {
        work->scale.x = work->scale.y = work->scale.z = MultiplyFX(FLOAT_TO_FX32(1.0), FX_Div((worker->time + 5 - work->userTimer) << FX32_SHIFT, (worker->time + 5) << FX32_SHIFT)) + 0xE00;

        if (work->userTimer == worker->time + 5)
        {
            StageTask__SetAnimation(work, 22);
            work->displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
            SailObject_SetAnimSpeed(work, 0);
            worker->lastFrame = 0;
            work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
            SailObject_SetSpriteColor(work, 0x7FFF);
        }
    }

    if (work->userTimer == 4)
        rect->flag &= ~OBS_RECT_WORK_FLAG_NO_HIT_CHECKS;

    if ((rect->flag & OBS_RECT_WORK_FLAG_SYS_WILL_DEF_THIS_FRAME) != 0)
    {
        if (StageTask__GetAnimID(work) == 0)
        {
            work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
            StageTask__SetAnimation(work, 22);
            worker->lastFrame = 0;
            work->displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
            SailObject_SetSpriteColor(work, 0x7FFF);
            work->userTimer += (worker->time - work->userTimer) * 2;
        }

        rect->defPower = 5;
        rect->flag &= ~OBS_RECT_WORK_FLAG_SYS_WILL_DEF_THIS_FRAME;
        worker->circle.radius = 0x1E000;

        if ((work->userFlag & SAILSUB_FLAG_TOUCHED) == 0)
        {
            work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
            SailObject_SetAnimSpeed(work, worker->animSpeed);

            if (enemy != NULL)
                SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x45, &enemy->position);
            else
                SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x45, NULL);
        }

        if (StageTask__GetAnimID(work) == 22)
        {
            if ((work->displayFlag & DISPLAY_FLAG_DID_FINISH) != 0 || worker->lastFrame > work->obj_2dIn3d->ani.animatorSprite.animFrameIndex)
            {
                work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
                StageTask__SetAnimation(work, 21);
                SailObject_SetAnimSpeed(work, FLOAT_TO_FX32(1.0));

                s32 off = MATH_ABS(MATH_ABS(work->userTimer - (worker->time + 15)) - worker->beatTimer);
                if (off <= 2)
                    work->userFlag |= SAILSUB_FLAG_PERFECT;
                else if (off <= 8)
                    work->userFlag |= SAILSUB_FLAG_GREAT;
                else
                    work->userFlag |= SAILSUB_FLAG_GOOD;

                s32 sound = 0x45;
                if ((work->userFlag & SAILSUB_FLAG_PERFECT) != 0)
                    sound = 0x74;

                if (enemy != NULL)
                    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, sound, &enemy->position);
                else
                    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, sound, NULL);
            }
            else
            {
                worker->beatTimer++;
            }

            worker->lastFrame = work->obj_2dIn3d->ani.animatorSprite.animFrameIndex;
        }

        work->userFlag |= SAILSUB_FLAG_TOUCHED;
    }
    else if (StageTask__GetAnimID(work) == 22 && (work->userFlag & SAILSUB_FLAG_TOUCHED) != 0 && (work->flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) == 0)
    {
        SailObject_SetAnimSpeed(work, 0);
        work->userFlag &= ~SAILSUB_FLAG_TOUCHED;
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    }

    if (enemy != NULL && (enemy->userFlag & SAILSUB_FLAG_LOST) != 0 && StageTask__GetAnimID(work) != 13)
    {
        work->userFlag |= SAILSUB_FLAG_LOST;
        StageTask__SetAnimation(work, 13);
        SailObject_SetAnimSpeed(work, FLOAT_TO_FX32(1.0));
        SailObject_SetSpriteColor(work, 0x7FFF);
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
        work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
        work->shakeTimer = FLOAT_TO_FX32(4.0);
        SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x47, &enemy->position);
    }

    if ((StageTask__GetAnimID(work) == 11 || StageTask__GetAnimID(work) == 21) && (work->displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    if (StageTask__GetAnimID(work) == 13 && (work->displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
    {
        worker->closeTimer++;
        if (worker->closeTimer > 8)
            work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    if (enemy != NULL)
        SailSubTargetLockOnHUD_SetPosition(work);

    worker->circle.position = work->position;
    work->userTimer++;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	mov r1, #0
	ldr r6, [r7, #0x124]
	ldr r4, [r7, #0x11c]
	bl StageTask__GetCollider
	mov r5, r0
	mov r0, r7
	bl StageTask__GetAnimID
	cmp r0, #9
	bhs _02181630
	ldr r0, [r6, #0x10]
	ldr r2, [r7, #0x2c]
	add r1, r0, #5
	cmp r2, r1
	bgt _02181630
	sub r0, r1, r2
	mov r0, r0, lsl #0xc
	mov r1, r1, lsl #0xc
	bl FX_Div
	mov r1, r0, asr #0x1f
	mov r2, r1, lsl #0xc
	mov r1, #0x800
	adds r1, r1, r0, lsl #12
	orr r2, r2, r0, lsr #20
	adc r0, r2, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r0, r1, #0xe00
	str r0, [r7, #0x38]
	str r0, [r7, #0x3c]
	str r0, [r7, #0x40]
	ldr r0, [r6, #0x10]
	ldr r1, [r7, #0x2c]
	add r0, r0, #5
	cmp r1, r0
	bne _02181630
	mov r0, r7
	mov r1, #0x16
	bl StageTask__SetAnimation
	ldr r1, [r7, #0x20]
	mov r0, r7
	bic r2, r1, #4
	mov r1, #0
	str r2, [r7, #0x20]
	bl SailObject_SetAnimSpeed
	mov r0, #0
	strh r0, [r6, #0x20]
	ldr r0, [r7, #0x20]
	ldr r1, =0x00007FFF
	orr r2, r0, #0x20
	mov r0, r7
	str r2, [r7, #0x20]
	bl SailObject_SetSpriteColor
_02181630:
	ldr r0, [r7, #0x2c]
	cmp r0, #4
	ldreq r0, [r5, #0x18]
	biceq r0, r0, #0x800
	streq r0, [r5, #0x18]
	ldr r0, [r5, #0x18]
	tst r0, #0x100
	mov r0, r7
	beq _02181814
	bl StageTask__GetAnimID
	cmp r0, #0
	bne _021816B0
	mov r2, #0x1000
	str r2, [r7, #0x38]
	str r2, [r7, #0x3c]
	mov r0, r7
	mov r1, #0x16
	str r2, [r7, #0x40]
	bl StageTask__SetAnimation
	mov r0, #0
	strh r0, [r6, #0x20]
	ldr r0, [r7, #0x20]
	ldr r1, =0x00007FFF
	bic r2, r0, #4
	mov r0, r7
	str r2, [r7, #0x20]
	bl SailObject_SetSpriteColor
	ldr r1, [r7, #0x2c]
	ldr r0, [r6, #0x10]
	sub r0, r0, r1
	add r0, r1, r0, lsl #1
	str r0, [r7, #0x2c]
_021816B0:
	mov r0, #5
	strh r0, [r5, #0x2e]
	ldr r1, [r5, #0x18]
	mov r0, #0x1e000
	bic r1, r1, #0x100
	str r1, [r5, #0x18]
	str r0, [r6]
	ldr r0, [r7, #0x24]
	tst r0, #0x80
	bne _02181714
	ldr r1, [r7, #0x20]
	mov r0, r7
	bic r1, r1, #0x20
	str r1, [r7, #0x20]
	ldr r1, [r6, #0x1c]
	bl SailObject_SetAnimSpeed
	cmp r4, #0
	ldr r0, [r7, #0x138]
	mov r1, #0x45
	beq _0218170C
	add r2, r4, #0x44
	bl SailAudio__PlaySpatialSequence
	b _02181714
_0218170C:
	mov r2, #0
	bl SailAudio__PlaySpatialSequence
_02181714:
	mov r0, r7
	bl StageTask__GetAnimID
	cmp r0, #0x16
	bne _02181804
	ldr r0, [r7, #0x20]
	tst r0, #8
	bne _02181744
	ldr r0, [r7, #0x134]
	ldrh r1, [r6, #0x20]
	ldrh r0, [r0, #0x9e]
	cmp r1, r0
	bls _021817EC
_02181744:
	ldr r1, [r7, #0x18]
	mov r0, r7
	orr r2, r1, #2
	mov r1, #0x15
	str r2, [r7, #0x18]
	bl StageTask__SetAnimation
	mov r0, r7
	mov r1, #0x1000
	bl SailObject_SetAnimSpeed
	ldr r0, [r6, #0x10]
	ldr r1, [r7, #0x2c]
	add r0, r0, #0xf
	subs r1, r1, r0
	ldr r0, [r6, #0x18]
	rsbmi r1, r1, #0
	subs r0, r1, r0
	rsbmi r0, r0, #0
	cmp r0, #2
	bgt _021817A0
	ldr r0, [r7, #0x24]
	orr r0, r0, #0x2000
	str r0, [r7, #0x24]
	b _021817B8
_021817A0:
	cmp r0, #8
	ldr r0, [r7, #0x24]
	orrle r0, r0, #0x1000
	strle r0, [r7, #0x24]
	orrgt r0, r0, #0x800
	strgt r0, [r7, #0x24]
_021817B8:
	ldr r0, [r7, #0x24]
	mov r1, #0x45
	tst r0, #0x2000
	movne r1, #0x74
	cmp r4, #0
	ldr r0, [r7, #0x138]
	beq _021817E0
	add r2, r4, #0x44
	bl SailAudio__PlaySpatialSequence
	b _021817F8
_021817E0:
	mov r2, #0
	bl SailAudio__PlaySpatialSequence
	b _021817F8
_021817EC:
	ldr r0, [r6, #0x18]
	add r0, r0, #1
	str r0, [r6, #0x18]
_021817F8:
	ldr r0, [r7, #0x134]
	ldrh r0, [r0, #0x9e]
	strh r0, [r6, #0x20]
_02181804:
	ldr r0, [r7, #0x24]
	orr r0, r0, #0x80
	str r0, [r7, #0x24]
	b _0218185C
_02181814:
	bl StageTask__GetAnimID
	cmp r0, #0x16
	bne _0218185C
	ldr r0, [r7, #0x24]
	tst r0, #0x80
	beq _0218185C
	ldr r0, [r7, #0x18]
	tst r0, #2
	bne _0218185C
	mov r0, r7
	mov r1, #0
	bl SailObject_SetAnimSpeed
	ldr r0, [r7, #0x24]
	bic r0, r0, #0x80
	str r0, [r7, #0x24]
	ldr r0, [r7, #0x20]
	orr r0, r0, #0x20
	str r0, [r7, #0x20]
_0218185C:
	cmp r4, #0
	beq _021818F4
	ldr r0, [r4, #0x24]
	tst r0, #0x400
	beq _021818F4
	mov r0, r7
	bl StageTask__GetAnimID
	cmp r0, #0xd
	beq _021818F4
	ldr r1, [r7, #0x24]
	mov r0, r7
	orr r2, r1, #0x400
	mov r1, #0xd
	str r2, [r7, #0x24]
	bl StageTask__SetAnimation
	mov r0, r7
	mov r1, #0x1000
	bl SailObject_SetAnimSpeed
	ldr r1, =0x00007FFF
	mov r0, r7
	bl SailObject_SetSpriteColor
	ldr r0, [r7, #0x20]
	mov r1, #0x1000
	bic r0, r0, #4
	bic r0, r0, #0x20
	str r0, [r7, #0x20]
	ldr r2, [r7, #0x18]
	mov r0, #0x4000
	orr r2, r2, #2
	str r2, [r7, #0x18]
	str r1, [r7, #0x38]
	str r1, [r7, #0x3c]
	str r1, [r7, #0x40]
	str r0, [r7, #4]
	ldr r0, [r7, #0x138]
	add r2, r4, #0x44
	mov r1, #0x47
	bl SailAudio__PlaySpatialSequence
_021818F4:
	mov r0, r7
	bl StageTask__GetAnimID
	cmp r0, #0xb
	beq _02181914
	mov r0, r7
	bl StageTask__GetAnimID
	cmp r0, #0x15
	bne _02181930
_02181914:
	ldr r0, [r7, #0x20]
	tst r0, #8
	beq _02181930
	ldr r0, [r7, #0x18]
	orr r0, r0, #4
	str r0, [r7, #0x18]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02181930:
	mov r0, r7
	bl StageTask__GetAnimID
	cmp r0, #0xd
	bne _0218196C
	ldr r0, [r7, #0x20]
	tst r0, #8
	beq _0218196C
	ldr r0, [r6, #0x14]
	add r0, r0, #1
	str r0, [r6, #0x14]
	cmp r0, #8
	ldrgt r0, [r7, #0x18]
	orrgt r0, r0, #4
	strgt r0, [r7, #0x18]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0218196C:
	cmp r4, #0
	beq _0218197C
	mov r0, r7
	bl SailSubTargetLockOnHUD_SetPosition
_0218197C:
	add r0, r7, #0x44
	add r3, r6, #4
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r7, #0x2c]
	add r0, r0, #1
	str r0, [r7, #0x2c]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Follows the stylus, adding to the score and the combo while it is on something.
NONMATCH_FUNC void SailSubTouchHit_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailSubHitCircle *worker = GetStageTaskWorker(work, SailSubHitCircle);

    if (work->parentObj == NULL)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    OBS_RECT_WORK *rect = StageTask__GetCollider(work, 0);
    SailPlayer *player  = GetStageTaskWorker(work->parentObj, SailPlayer);

    if ((rect->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) != 0)
    {
        if ((player->touchFlags & 1) == 0)
            work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;

        if ((work->userTimer & 3) == 0)
        {
            player->scoreComboCurrent++;
            if (player->scoreComboCurrent > 999)
                player->scoreComboCurrent = 999;

            if (player->scoreComboBest < player->scoreComboCurrent)
                player->scoreComboBest = player->scoreComboCurrent;

            player->score += 20;
            if (player->score > 99999999)
                player->score = 99999999;

            SailScoreBonus__CreateScreen((s16)player->touchPos.x, (s16)((s16)player->touchPos.y - 16), 20, 1);
        }
    }
    else
    {
        if (work->userTimer >= 2)
        {
            work->userTimer = 2;
            SailAudio__FadeSequence(work->sequencePlayerPtr);
        }

        if ((player->touchFlags & 1) == 0)
        {
            work->flag |= STAGE_TASK_FLAG_DESTROYED;
            return;
        }
    }

    work->position.x = player->touchPos.x << FX32_SHIFT;
    work->position.y = player->touchPos.y << FX32_SHIFT;
    work->position.z = 0;

    if (work->userTimer == 1)
    {
        rect->hitPower = 5;
        if ((rect->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) == 0)
            SailAudio__PlaySpatialSequence(NULL, 0x44, NULL);
    }

    if (work->userTimer == 3 && (rect->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) != 0)
        SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x46, NULL);

    work->userTimer++;
    rect->flag &= ~OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME;

    worker->position = work->position;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	ldr r1, [r7, #0x11c]
	ldr r6, [r7, #0x124]
	cmp r1, #0
	bne _021819C8
	ldr r0, [r7, #0x18]
	orr r0, r0, #4
	str r0, [r7, #0x18]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_021819C8:
	mov r1, #0
	bl StageTask__GetCollider
	mov r5, r0
	ldr r1, [r7, #0x11c]
	ldr r0, [r5, #0x18]
	ldr r4, [r1, #0x124]
	tst r0, #0x200
	beq _02181A8C
	add r0, r4, #0x200
	ldrh r0, [r0, #0x3c]
	tst r0, #1
	ldreq r0, [r7, #0x18]
	orreq r0, r0, #2
	streq r0, [r7, #0x18]
	ldr r0, [r7, #0x2c]
	tst r0, #3
	bne _02181AC8
	add r0, r4, #0x100
	ldrh r2, [r0, #0xc4]
	ldr r1, =0x000003E7
	mov r3, #1
	add r2, r2, #1
	strh r2, [r0, #0xc4]
	ldrh r2, [r0, #0xc4]
	cmp r2, r1
	strhih r1, [r0, #0xc4]
	add r0, r4, #0x100
	ldrh r2, [r0, #0xc4]
	ldrh r1, [r0, #0xc6]
	cmp r1, r2
	strloh r2, [r0, #0xc6]
	ldr r1, [r4, #0x1a8]
	ldr r0, =0x05F5E0FF
	add r1, r1, #0x14
	str r1, [r4, #0x1a8]
	cmp r1, r0
	strhi r0, [r4, #0x1a8]
	ldr r0, [r4, #0x28]
	ldr r2, [r4, #0x24]
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	sub r1, r0, #0x10
	mov r0, r2, lsl #0x10
	mov r1, r1, lsl #0x10
	mov r0, r0, asr #0x10
	mov r1, r1, asr #0x10
	mov r2, #0x14
	bl SailScoreBonus__CreateScreen
	b _02181AC8
_02181A8C:
	ldr r0, [r7, #0x2c]
	cmp r0, #2
	blt _02181AA8
	mov r0, #2
	str r0, [r7, #0x2c]
	ldr r0, [r7, #0x138]
	bl SailAudio__FadeSequence
_02181AA8:
	add r0, r4, #0x200
	ldrh r0, [r0, #0x3c]
	tst r0, #1
	bne _02181AC8
	ldr r0, [r7, #0x18]
	orr r0, r0, #4
	str r0, [r7, #0x18]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02181AC8:
	ldr r1, [r4, #0x24]
	mov r0, #0
	mov r1, r1, lsl #0xc
	str r1, [r7, #0x44]
	ldr r1, [r4, #0x28]
	mov r1, r1, lsl #0xc
	str r1, [r7, #0x48]
	str r0, [r7, #0x4c]
	ldr r1, [r7, #0x2c]
	cmp r1, #1
	bne _02181B14
	mov r1, #5
	strh r1, [r5, #0x2c]
	ldr r1, [r5, #0x18]
	tst r1, #0x200
	bne _02181B14
	mov r2, r0
	mov r1, #0x44
	bl SailAudio__PlaySpatialSequence
_02181B14:
	ldr r0, [r7, #0x2c]
	cmp r0, #3
	bne _02181B3C
	ldr r0, [r5, #0x18]
	tst r0, #0x200
	beq _02181B3C
	ldr r0, [r7, #0x138]
	mov r1, #0x46
	mov r2, #0
	bl SailAudio__PlaySpatialSequence
_02181B3C:
	ldr r1, [r7, #0x2c]
	add r0, r7, #0x44
	add r1, r1, #1
	str r1, [r7, #0x2c]
	ldr r1, [r5, #0x18]
	add r3, r6, #4
	bic r1, r1, #0x200
	str r1, [r5, #0x18]
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Keeps a lock-on mark on its enemy until the ring takes over.
NONMATCH_FUNC void SailSubTargetLockOnHUD_State(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *enemy = work->parentObj;

    if (enemy == NULL)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    if (work->userWork == work->userTimer)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    if ((enemy->userFlag & (SAILSUB_FLAG_TOUCHED | SAILSUB_FLAG_LOST)) != 0)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    work->userTimer++;
    SailSubTargetLockOnHUD_SetPosition(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r3, [r0, #0x11c]
	cmp r3, #0
	bne _02181B90
	ldr r1, [r0, #0x18]
	orr r1, r1, #4
	str r1, [r0, #0x18]
	ldmia sp!, {r3, pc}
_02181B90:
	ldr r1, [r0, #0x28]
	ldr r2, [r0, #0x2c]
	cmp r1, r2
	bne _02181BB0
	ldr r1, [r0, #0x18]
	orr r1, r1, #4
	str r1, [r0, #0x18]
	ldmia sp!, {r3, pc}
_02181BB0:
	ldr r1, [r3, #0x24]
	tst r1, #0x480
	beq _02181BCC
	ldr r1, [r0, #0x18]
	orr r1, r1, #4
	str r1, [r0, #0x18]
	ldmia sp!, {r3, pc}
_02181BCC:
	add r1, r2, #1
	str r1, [r0, #0x2c]
	bl SailSubTargetLockOnHUD_SetPosition
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Points the arrow the way the enemy is moving on the screen.
NONMATCH_FUNC void SailSubArrowHUD_State(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *targetHUD = work->parentObj;

    if (targetHUD == NULL || (targetHUD->userFlag & SAILSUB_FLAGS_OVER) != 0)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    if (targetHUD->parentObj != NULL)
    {
        work->dir.z = FX_Atan2Idx(targetHUD->parentObj->velocity.y, targetHUD->parentObj->velocity.x);
        SailObject_ApplyRotation(work);

        if ((targetHUD->parentObj->velocity.y | targetHUD->parentObj->velocity.x) != 0)
            work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        else
            work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    }

    switch (StageTask__GetAnimID(targetHUD))
    {
        case 0:
            break;

        case 22:
            if ((targetHUD->displayFlag & DISPLAY_FLAG_DISABLE_DRAW) != 0)
            {
                if (StageTask__GetAnimID(work) >= 17)
                {
                    if (StageTask__GetAnimID(work) != 18)
                    {
                        StageTask__SetAnimation(work, 18);
                        work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
                    }
                }
                else if (StageTask__GetAnimID(work) != 15)
                {
                    StageTask__SetAnimation(work, 15);
                    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
                }
            }
            else
            {
                if (StageTask__GetAnimID(work) >= 17)
                {
                    if (StageTask__GetAnimID(work) != 19)
                    {
                        StageTask__SetAnimation(work, 19);
                        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
                    }
                }
                else if (StageTask__GetAnimID(work) != 16)
                {
                    StageTask__SetAnimation(work, 16);
                    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
                }
            }
            break;
    }

    work->position.x = targetHUD->position.x;
    work->position.y = targetHUD->position.y;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x11c]
	cmp r4, #0
	beq _02181BFC
	ldr r0, [r4, #0x24]
	tst r0, #0x3c00
	beq _02181C0C
_02181BFC:
	ldr r0, [r5, #0x18]
	orr r0, r0, #4
	str r0, [r5, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_02181C0C:
	ldr r1, [r4, #0x11c]
	cmp r1, #0
	beq _02181C54
	ldr r0, [r1, #0x9c]
	ldr r1, [r1, #0x98]
	bl FX_Atan2Idx
	strh r0, [r5, #0x34]
	mov r0, r5
	bl SailObject_ApplyRotation
	ldr r0, [r4, #0x11c]
	ldr r1, [r0, #0x9c]
	ldr r0, [r0, #0x98]
	orrs r0, r1, r0
	ldr r0, [r5, #0x20]
	bicne r0, r0, #0x20
	strne r0, [r5, #0x20]
	orreq r0, r0, #0x20
	streq r0, [r5, #0x20]
_02181C54:
	mov r0, r4
	bl StageTask__GetAnimID
	cmp r0, #0
	beq _02181D38
	cmp r0, #0x16
	bne _02181D38
	ldr r0, [r4, #0x20]
	tst r0, #0x20
	mov r0, r5
	beq _02181CDC
	bl StageTask__GetAnimID
	cmp r0, #0x11
	mov r0, r5
	blo _02181CB4
	bl StageTask__GetAnimID
	cmp r0, #0x12
	beq _02181D38
	mov r0, r5
	mov r1, #0x12
	bl StageTask__SetAnimation
	ldr r0, [r5, #0x20]
	orr r0, r0, #4
	str r0, [r5, #0x20]
	b _02181D38
_02181CB4:
	bl StageTask__GetAnimID
	cmp r0, #0xf
	beq _02181D38
	mov r0, r5
	mov r1, #0xf
	bl StageTask__SetAnimation
	ldr r0, [r5, #0x20]
	orr r0, r0, #4
	str r0, [r5, #0x20]
	b _02181D38
_02181CDC:
	bl StageTask__GetAnimID
	cmp r0, #0x11
	mov r0, r5
	blo _02181D14
	bl StageTask__GetAnimID
	cmp r0, #0x13
	beq _02181D38
	mov r0, r5
	mov r1, #0x13
	bl StageTask__SetAnimation
	ldr r0, [r5, #0x20]
	bic r0, r0, #4
	str r0, [r5, #0x20]
	b _02181D38
_02181D14:
	bl StageTask__GetAnimID
	cmp r0, #0x10
	beq _02181D38
	mov r0, r5
	mov r1, #0x10
	bl StageTask__SetAnimation
	ldr r0, [r5, #0x20]
	bic r0, r0, #4
	str r0, [r5, #0x20]
_02181D38:
	ldr r0, [r4, #0x44]
	str r0, [r5, #0x44]
	ldr r0, [r4, #0x48]
	str r0, [r5, #0x48]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Shows how well the ring was touched, and lingers a moment after it.
NONMATCH_FUNC void SailSubTouchPrompt_State(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *targetHUD = work->parentObj;

    if (targetHUD == NULL)
    {
        work->userWork++;
        if (work->userWork > 20)
            work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    if ((targetHUD->userFlag & SAILSUB_FLAG_LOST) != 0)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    if (StageTask__GetAnimID(work) == 0 || StageTask__GetAnimID(work) == 4)
    {
        if (StageTask__GetAnimID(targetHUD) == 9 || StageTask__GetAnimID(targetHUD) == 10 || StageTask__GetAnimID(targetHUD) == 22)
        {
            work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        }
        else if ((targetHUD->userFlag & SAILSUB_FLAGS_JUDGED) != 0)
        {
            work->userTimer++;
            if (work->userTimer > 4)
            {
                work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
                work->displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;

                if ((targetHUD->userFlag & SAILSUB_FLAG_GOOD) != 0)
                    StageTask__SetAnimation(work, 1);
                if ((targetHUD->userFlag & SAILSUB_FLAG_GREAT) != 0)
                    StageTask__SetAnimation(work, 2);
                if ((targetHUD->userFlag & SAILSUB_FLAG_PERFECT) != 0)
                    StageTask__SetAnimation(work, 3);
            }
        }
    }

    if (targetHUD != NULL)
    {
        work->position.x = targetHUD->position.x;
        work->position.y = targetHUD->position.y;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x11c]
	cmp r4, #0
	bne _02181D80
	ldr r0, [r5, #0x28]
	add r0, r0, #1
	str r0, [r5, #0x28]
	cmp r0, #0x14
	ldrhi r0, [r5, #0x18]
	orrhi r0, r0, #4
	strhi r0, [r5, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_02181D80:
	ldr r1, [r4, #0x24]
	tst r1, #0x400
	beq _02181D9C
	ldr r0, [r5, #0x18]
	orr r0, r0, #4
	str r0, [r5, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_02181D9C:
	bl StageTask__GetAnimID
	cmp r0, #0
	cmpne r0, #4
	bne _02181E64
	mov r0, r4
	bl StageTask__GetAnimID
	cmp r0, #9
	beq _02181DDC
	mov r0, r4
	bl StageTask__GetAnimID
	cmp r0, #0xa
	beq _02181DDC
	mov r0, r4
	bl StageTask__GetAnimID
	cmp r0, #0x16
	bne _02181DEC
_02181DDC:
	ldr r0, [r5, #0x20]
	bic r0, r0, #0x20
	str r0, [r5, #0x20]
	b _02181E64
_02181DEC:
	ldr r0, [r4, #0x24]
	tst r0, #0x3800
	beq _02181E64
	ldr r0, [r5, #0x2c]
	add r0, r0, #1
	str r0, [r5, #0x2c]
	cmp r0, #4
	ble _02181E64
	ldr r0, [r5, #0x20]
	bic r0, r0, #0x20
	bic r0, r0, #4
	str r0, [r5, #0x20]
	ldr r0, [r4, #0x24]
	tst r0, #0x800
	beq _02181E34
	mov r0, r5
	mov r1, #1
	bl StageTask__SetAnimation
_02181E34:
	ldr r0, [r4, #0x24]
	tst r0, #0x1000
	beq _02181E4C
	mov r0, r5
	mov r1, #2
	bl StageTask__SetAnimation
_02181E4C:
	ldr r0, [r4, #0x24]
	tst r0, #0x2000
	beq _02181E64
	mov r0, r5
	mov r1, #3
	bl StageTask__SetAnimation
_02181E64:
	cmp r4, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x44]
	str r0, [r5, #0x44]
	ldr r0, [r4, #0x48]
	str r0, [r5, #0x48]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Draws the ring behind a beat's ring, filling while it is held.
NONMATCH_FUNC void SailSubTargetLockOnHUD2_State(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *targetHUD = work->parentObj;

    if (targetHUD == NULL)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    work->position.x = targetHUD->position.x;
    work->position.y = targetHUD->position.y;

    if (StageTask__GetAnimID(targetHUD) == 22)
    {
        work->displayFlag &= ~(0x1000 | DISPLAY_FLAG_DISABLE_DRAW);

        if ((targetHUD->displayFlag & DISPLAY_FLAG_DISABLE_DRAW) != 0)
        {
            if (StageTask__GetAnimID(work) != 20)
            {
                StageTask__SetAnimation(work, 20);
                work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            }
        }
        else if (StageTask__GetAnimID(work) != 12)
        {
            StageTask__SetAnimation(work, 12);
            work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
        }
    }

    if ((targetHUD->userFlag & SAILSUB_FLAGS_OVER) != 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x11c]
	cmp r4, #0
	bne _02181EA4
	ldr r0, [r5, #0x18]
	orr r0, r0, #4
	str r0, [r5, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_02181EA4:
	ldr r1, [r4, #0x44]
	mov r0, r4
	str r1, [r5, #0x44]
	ldr r1, [r4, #0x48]
	str r1, [r5, #0x48]
	bl StageTask__GetAnimID
	cmp r0, #0x16
	bne _02181F30
	ldr r1, [r5, #0x20]
	ldr r0, =0xFFFFEFDF
	and r0, r1, r0
	str r0, [r5, #0x20]
	ldr r0, [r4, #0x20]
	tst r0, #0x20
	mov r0, r5
	beq _02181F0C
	bl StageTask__GetAnimID
	cmp r0, #0x14
	beq _02181F30
	mov r0, r5
	mov r1, #0x14
	bl StageTask__SetAnimation
	ldr r0, [r5, #0x20]
	orr r0, r0, #4
	str r0, [r5, #0x20]
	b _02181F30
_02181F0C:
	bl StageTask__GetAnimID
	cmp r0, #0xc
	beq _02181F30
	mov r0, r5
	mov r1, #0xc
	bl StageTask__SetAnimation
	ldr r0, [r5, #0x20]
	orr r0, r0, #4
	str r0, [r5, #0x20]
_02181F30:
	ldr r0, [r4, #0x24]
	tst r0, #0x3c00
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r5, #0x18]
	orr r0, r0, #4
	str r0, [r5, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Runs a torpedo from where it was fired to what it was fired at.
NONMATCH_FUNC void SailSubTorpedo_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    VecFx32 offset = { 0 };

    if (work->parentObj == NULL)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    if ((StageTask__GetCollider(work, 1)->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) != 0)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    if (worker->player == NULL)
    {
        work->velocity.x = work->prevPosition.x - work->position.x;
        work->velocity.y = work->prevPosition.y - work->position.y;
        work->velocity.z = work->prevPosition.z - work->position.z;
        return;
    }

    if (work->objType == SAILSTAGE_OBJ_TYPE_OBJECT)
        work->userTimer = ObjShiftSet(work->userTimer, FLOAT_TO_FX32(1.0), 1, 0x200, 0x40);
    else
        work->userTimer = ObjShiftSet(work->userTimer, FLOAT_TO_FX32(1.0), 1, 0x380, 0x40);

    SailObject_GetCollisionOffset(worker->player, &offset);
    work->prevPosition = work->position;

    work->position.x = ObjAlphaSet(worker->player->position.x, worker->startEmissionColor.x, work->userTimer);
    work->position.y = ObjAlphaSet(worker->player->position.y - offset.y, worker->startEmissionColor.y, work->userTimer);
    work->position.z = ObjAlphaSet(worker->player->position.z, worker->startEmissionColor.z, work->userTimer);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x10
	mov r5, r0
	ldr r4, [r5, #0x124]
	add r2, sp, #4
	mov r1, #0
	str r1, [r2]
	str r1, [r2, #4]
	str r1, [r2, #8]
	ldr r1, [r5, #0x11c]
	cmp r1, #0
	bne _02181F94
	ldr r0, [r5, #0x18]
	add sp, sp, #0x10
	orr r0, r0, #4
	str r0, [r5, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_02181F94:
	mov r1, #1
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x200
	beq _02181FBC
	ldr r0, [r5, #0x18]
	add sp, sp, #0x10
	orr r0, r0, #4
	str r0, [r5, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_02181FBC:
	ldr r0, [r4, #0x15c]
	cmp r0, #0
	bne _02182000
	ldr r1, [r5, #0x8c]
	ldr r0, [r5, #0x44]
	add sp, sp, #0x10
	sub r0, r1, r0
	str r0, [r5, #0x98]
	ldr r1, [r5, #0x90]
	ldr r0, [r5, #0x48]
	sub r0, r1, r0
	str r0, [r5, #0x9c]
	ldr r1, [r5, #0x94]
	ldr r0, [r5, #0x4c]
	sub r0, r1, r0
	str r0, [r5, #0xa0]
	ldmia sp!, {r3, r4, r5, pc}
_02182000:
	ldrh r0, [r5, #0]
	mov r1, #0x1000
	mov r2, #1
	cmp r0, #1
	mov r0, #0x40
	str r0, [sp]
	bne _0218202C
	ldr r0, [r5, #0x2c]
	mov r3, #0x200
	bl ObjShiftSet
	b _02182038
_0218202C:
	ldr r0, [r5, #0x2c]
	mov r3, #0x380
	bl ObjShiftSet
_02182038:
	str r0, [r5, #0x2c]
	ldr r0, [r4, #0x15c]
	add r1, sp, #4
	bl SailObject_GetCollisionOffset
	add r0, r5, #0x44
	add r3, r5, #0x8c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r4, #0x15c]
	ldr r1, [r5, #0x2c]
	ldr r0, [r0, #0x44]
	mov r2, r1, lsl #0x10
	ldr r1, [r4, #0x138]
	mov r2, r2, lsr #0x10
	bl ObjAlphaSet
	str r0, [r5, #0x44]
	ldr r1, [r4, #0x15c]
	ldr r0, [r5, #0x2c]
	ldr r3, [r1, #0x48]
	mov r2, r0, lsl #0x10
	ldr r1, [sp, #8]
	mov r2, r2, lsr #0x10
	sub r0, r3, r1
	ldr r1, [r4, #0x13c]
	bl ObjAlphaSet
	str r0, [r5, #0x48]
	ldr r0, [r4, #0x15c]
	ldr r2, [r5, #0x2c]
	ldr r1, [r4, #0x140]
	mov r2, r2, lsl #0x10
	ldr r0, [r0, #0x4c]
	mov r2, r2, lsr #0x10
	bl ObjAlphaSet
	str r0, [r5, #0x4c]
	add sp, sp, #0x10
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Whether two circles of a submarine course overlap.
NONMATCH_FUNC BOOL SailSubTargetHUD_CheckHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    SailSubHitCircle *circle1 = rect1->userData;
    SailSubHitCircle *circle2 = rect2->userData;

    if (circle1 == NULL || circle2 == NULL)
        return FALSE;

    VecFx32 between;
    VEC_Subtract(&circle1->position, &circle2->position, &between);

    fx32 distance = VEC_DotProduct(&between, &between);
    fx32 reach    = circle1->radius + circle2->radius;

    if (distance - MultiplyFX(reach, reach) <= 0)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	ldr r4, [r0, #0x3c]
	ldr r5, [r1, #0x3c]
	cmp r4, #0
	cmpne r5, #0
	addeq sp, sp, #0xc
	moveq r0, #0
	ldmeqia sp!, {r4, r5, pc}
	add r2, sp, #0
	add r0, r4, #4
	add r1, r5, #4
	bl VEC_Subtract
	add r0, sp, #0
	mov r1, r0
	bl VEC_DotProduct
	ldr r2, [r4, #0]
	ldr r1, [r5, #0]
	mov r4, #0
	add r3, r2, r1
	smull r2, r1, r3, r3
	adds r2, r2, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	sub r0, r0, r2
	cmp r0, #0
	movle r4, #1
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// A ring is touched: if it has nearly closed, the player fires at its enemy.
NONMATCH_FUNC void SailSubTargetHUD_OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    StageTask *targetHUD     = rect2->parent;
    StageTask *touch         = rect1->parent;
    StageTask *enemy         = targetHUD->parentObj;
    SailSubTargetHUD *worker = GetStageTaskWorker(targetHUD, SailSubTargetHUD);

    if (enemy == NULL)
        return;

    StageTask *player = touch->parentObj;
    if (player == NULL)
        return;

    if ((enemy->userFlag & SAILSUB_FLAG_BEATS) != 0)
        return;

    if ((targetHUD->userFlag & SAILSUB_FLAG_ANY_TIME) == 0)
    {
        s32 time = worker->time;
        if (targetHUD->userTimer < time || targetHUD->userTimer > time + 30)
            return;
    }

    SailSubTorpedo1__Create(player, enemy);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr ip, [r1, #0x1c]
	ldr r0, [r0, #0x1c]
	ldr r1, [ip, #0x11c]
	ldr r3, [ip, #0x124]
	cmp r1, #0
	ldrne r0, [r0, #0x11c]
	cmpne r0, #0
	ldmeqia sp!, {r3, pc}
	ldr r2, [r1, #0x24]
	tst r2, #0x100
	ldmneia sp!, {r3, pc}
	ldr r2, [ip, #0x24]
	tst r2, #0x10000
	bne _0218219C
	ldr r2, [r3, #0x10]
	ldr r3, [ip, #0x2c]
	cmp r3, r2
	ldmltia sp!, {r3, pc}
	add r2, r2, #0x1e
	cmp r3, r2
	ldmgtia sp!, {r3, pc}
_0218219C:
	bl SailSubTorpedo1__Create
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Sets an enemy that comes up and then aims.
NONMATCH_FUNC void SailSubBoat_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSubBoat_State_Approach);
    worker->voyageVelocity.z = -0x5000;
    work->userTimer          = 2;
    work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;

    SailSubTargetLockOnHUD__Create(work, SAILSUB_LOCKON_TIME);
    worker->targetHUD = SailSubTargetHUD__Create(work, SAILSUB_LOCKON_TIME, 0);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r2, =SailSubBoat_State_Approach
	mov r1, #0x5000
	str r2, [r5, #0xf4]
	rsb r1, r1, #0
	str r1, [r4, #0x184]
	mov r1, #2
	str r1, [r5, #0x2c]
	ldr r2, [r5, #0x18]
	mov r1, #0x12
	orr r2, r2, #2
	str r2, [r5, #0x18]
	bl SailSubTargetLockOnHUD__Create
	mov r0, r5
	mov r1, #0x12
	mov r2, #0
	bl SailSubTargetHUD__Create
	str r0, [r4, #0x160]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Comes up to speed.
NONMATCH_FUNC void SailSubBoat_State_Approach(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    if (work->userTimer != 0)
        work->userTimer--;
    else
        worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, 0x6C8, SAILSUB_BOAT_SPEED);

    if ((work->userFlag & SAILSUB_FLAG_ANY_TIME) == 0)
    {
        SailObject_LookAtPlayer(work);
        SailObject_HandleLookAt(work);
    }
    else if (worker->targetHUD != NULL)
    {
        if ((worker->targetHUD->userFlag & SAILSUB_FLAG_TOUCHED) != 0)
        {
            work->userFlag |= SAILSUB_FLAG_TOUCHED;
            work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
        }

        work->userFlag |= worker->targetHUD->userFlag & (SAILSUB_FLAG_GOOD | SAILSUB_FLAG_PERFECT);
    }

    SailObject_HandleVoyageVelocity(work);

    if (worker->voyageVelocity.z == SAILSUB_BOAT_SPEED)
        SailSubBoat_StartAim(work);

    SailSubTargetLockOnHUD_UpdateLockOnPos(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x2c]
	ldr r4, [r5, #0x124]
	cmp r0, #0
	subne r0, r0, #1
	strne r0, [r5, #0x2c]
	bne _02182230
	ldr r0, [r4, #0x184]
	ldr r1, =0x000006C8
	ldr r2, =0x00001C8D
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
_02182230:
	ldr r1, [r5, #0x24]
	tst r1, #0x10000
	bne _02182250
	mov r0, r5
	bl SailObject_LookAtPlayer
	mov r0, r5
	bl SailObject_HandleLookAt
	b _02182294
_02182250:
	ldr r0, [r4, #0x160]
	cmp r0, #0
	beq _02182294
	ldr r0, [r0, #0x24]
	tst r0, #0x80
	beq _0218227C
	orr r0, r1, #0x80
	str r0, [r5, #0x24]
	ldr r0, [r5, #0x18]
	bic r0, r0, #2
	str r0, [r5, #0x18]
_0218227C:
	ldr r0, [r4, #0x160]
	ldr r1, [r5, #0x24]
	ldr r0, [r0, #0x24]
	and r0, r0, #0x2800
	orr r0, r1, r0
	str r0, [r5, #0x24]
_02182294:
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r1, [r4, #0x184]
	ldr r0, =0x00001C8D
	cmp r1, r0
	bne _021822B4
	mov r0, r5
	bl SailSubBoat_StartAim
_021822B4:
	mov r0, r5
	bl SailSubTargetLockOnHUD_UpdateLockOnPos
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts the wait for the player's shot.
NONMATCH_FUNC void SailSubBoat_StartAim(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSubBoat_State_Aim);
    worker->voyageVelocity.z = SAILSUB_BOAT_SPEED;
    work->userTimer          = 30;
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	ldr r2, =SailSubBoat_State_Aim
	ldr r1, =0x00001C8D
	str r2, [r0, #0xf4]
	str r1, [r3, #0x184]
	mov r1, #0x1e
	str r1, [r0, #0x2c]
	bx lr
// clang-format on
#endif
}

// Waits to be touched; an item box left alone opens, and the enemy drifts off.
NONMATCH_FUNC void SailSubBoat_State_Aim(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    if ((work->userFlag & SAILSUB_FLAG_ANY_TIME) == 0)
    {
        SailObject_LookAtPlayer(work);
        SailObject_HandleLookAt(work);
    }

    SailObject_HandleVoyageVelocity(work);

    if (worker->targetHUD != NULL)
    {
        if ((worker->targetHUD->userFlag & SAILSUB_FLAG_TOUCHED) != 0)
        {
            work->userFlag |= SAILSUB_FLAG_TOUCHED;
            work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
        }

        if ((worker->targetHUD->userFlag & SAILSUB_FLAG_LOST) != 0)
        {
            work->userFlag |= SAILSUB_FLAG_LOST;
            work->userTimer = 1;
        }

        work->userFlag |= worker->targetHUD->userFlag & (SAILSUB_FLAG_GOOD | SAILSUB_FLAG_PERFECT);
    }

    SailSubTargetLockOnHUD_UpdateLockOnPos(work);

    if ((work->userFlag & SAILSUB_FLAG_TOUCHED) != 0)
        return;

    work->userTimer--;
    if (work->userTimer <= 0 && (work->userFlag & SAILSUB_FLAG_ANY_TIME) == 0 && (work->userFlag & SAILSUB_FLAG_LOST) != 0)
        SailSubItem_StartFire(work);

    if (work->userTimer < 0)
        worker->voyageVelocity.z = ObjSpdDownSet(worker->voyageVelocity.z, 0xC0);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r1, [r5, #0x24]
	ldr r4, [r5, #0x124]
	tst r1, #0x10000
	bne _02182314
	bl SailObject_LookAtPlayer
	mov r0, r5
	bl SailObject_HandleLookAt
_02182314:
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x160]
	cmp r0, #0
	beq _02182388
	ldr r0, [r0, #0x24]
	tst r0, #0x80
	beq _0218234C
	ldr r0, [r5, #0x24]
	orr r0, r0, #0x80
	str r0, [r5, #0x24]
	ldr r0, [r5, #0x18]
	bic r0, r0, #2
	str r0, [r5, #0x18]
_0218234C:
	ldr r0, [r4, #0x160]
	ldr r0, [r0, #0x24]
	tst r0, #0x400
	beq _02182370
	ldr r1, [r5, #0x24]
	mov r0, #1
	orr r1, r1, #0x400
	str r1, [r5, #0x24]
	str r0, [r5, #0x2c]
_02182370:
	ldr r0, [r4, #0x160]
	ldr r1, [r5, #0x24]
	ldr r0, [r0, #0x24]
	and r0, r0, #0x2800
	orr r0, r1, r0
	str r0, [r5, #0x24]
_02182388:
	mov r0, r5
	bl SailSubTargetLockOnHUD_UpdateLockOnPos
	ldr r0, [r5, #0x24]
	tst r0, #0x80
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r5, #0x2c]
	sub r0, r0, #1
	str r0, [r5, #0x2c]
	cmp r0, #0
	bgt _021823CC
	ldr r0, [r5, #0x24]
	tst r0, #0x10000
	bne _021823CC
	tst r0, #0x400
	beq _021823CC
	mov r0, r5
	bl SailSubItem_StartFire
_021823CC:
	ldr r0, [r5, #0x2c]
	cmp r0, #0
	ldmgeia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x184]
	mov r1, #0xc0
	bl ObjSpdDownSet
	str r0, [r4, #0x184]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Fires at the player and turns away.
NONMATCH_FUNC void SailSubItem_StartFire(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSubItem_State_Fire);
    worker->voyageVelocity.z = 0;
    work->userFlag |= 1 | SAILSUB_FLAG_LOST;
    work->dir.y = worker->objectAngle + work->userTimer;

    if ((worker->objectRef->flags & 1) == 0)
    {
        VecFx32 offset;
        offset.x = 0;
        offset.y = -0x3600;
        offset.z = 0x2000;
        SailSubTorpedo2__Create(work, worker->player, &offset);

        work->shakeTimer    = FLOAT_TO_FX32(4.0);
        work->hitstopTimer = FLOAT_TO_FX32(4.0);
    }

    work->userWork  = 0;
    work->userTimer = worker->voyagePosition.x > 0 ? 1 : -1;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r2, =SailSubItem_State_Fire
	mov r1, #0
	str r2, [r5, #0xf4]
	str r1, [r4, #0x184]
	ldr r3, [r5, #0x24]
	add r2, r4, #0x100
	orr r3, r3, #1
	orr r3, r3, #0x400
	str r3, [r5, #0x24]
	ldrh r3, [r2, #0x6e]
	ldr r2, [r5, #0x2c]
	add r2, r3, r2
	strh r2, [r5, #0x32]
	ldr r2, [r4, #0x164]
	ldr r2, [r2, #0x34]
	tst r2, #1
	bne _0218246C
	sub r3, r1, #0x3600
	mov r2, #0x2000
	str r2, [sp, #8]
	str r3, [sp, #4]
	str r1, [sp]
	ldr r1, [r4, #0x15c]
	add r2, sp, #0
	bl SailSubTorpedo2__Create
	mov r0, #0x4000
	str r0, [r5, #4]
	str r0, [r5, #8]
_0218246C:
	mov r1, #0
	str r1, [r5, #0x28]
	ldr r0, [r4, #0x170]
	cmp r0, #0
	movgt r0, #1
	suble r0, r1, #1
	str r0, [r5, #0x2c]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Turns away from the player, faster after a while.
NONMATCH_FUNC void SailSubItem_State_Fire(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    fx32 speed         = FLOAT_TO_FX32(1.0);

    if (work->hitstopTimer == 0)
    {
        work->dir.y = worker->objectAngle + work->userTimer;
        SailObject_ApplyRotation(work);
    }

    if (work->userTimer < 0)
        work->userTimer = ObjDiffSet(work->userTimer, -0x4800, 0, 1, 0x400, 0x20);
    else
        work->userTimer = ObjDiffSet(work->userTimer, 0x4800, 0, 1, 0x400, 0x20);

    work->userWork++;
    if (work->userWork > 40)
        speed <<= 12;

    worker->voyageVelocity.z = MultiplyFX(-speed, CosFX((s32)(u16)work->userTimer));
    worker->voyageVelocity.x = MultiplyFX(speed, SinFX((s32)(u16)work->userTimer));

    if (worker->voyageVelocity.z < 0)
        worker->voyageVelocity.z = 0;

    SailObject_HandleVoyageVelocity(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r6, r0
	ldr r1, [r6, #8]
	ldr r4, [r6, #0x124]
	cmp r1, #0
	mov r5, #0x1000
	bne _021824CC
	add r1, r4, #0x100
	ldrh r2, [r1, #0x6e]
	ldr r1, [r6, #0x2c]
	add r1, r2, r1
	strh r1, [r6, #0x32]
	bl SailObject_ApplyRotation
_021824CC:
	ldr r0, [r6, #0x2c]
	mov r3, #1
	cmp r0, #0
	bge _021824FC
	mov r2, #0x400
	str r2, [sp]
	mov r1, #0x20
	str r1, [sp, #4]
	sub r1, r2, #0x4c00
	mov r2, #0
	bl ObjDiffSet
	b _02182518
_021824FC:
	mov r1, #0x400
	str r1, [sp]
	mov ip, #0x20
	mov r1, #0x4800
	mov r2, #0
	str ip, [sp, #4]
	bl ObjDiffSet
_02182518:
	str r0, [r6, #0x2c]
	ldr r0, [r6, #0x28]
	mov r2, #0
	add r0, r0, #1
	str r0, [r6, #0x28]
	ldr r1, [r6, #0x2c]
	cmp r0, #0x28
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r1, r1, #1
	ldr r0, =FX_SinCosTable_
	mov r1, r1, lsl #1
	movhi r5, r5, lsl #0xc
	ldrsh r1, [r0, r1]
	rsb r3, r5, #0
	smull ip, r1, r3, r1
	adds r3, ip, #0x800
	adc r1, r1, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r1, lsl #20
	str r3, [r4, #0x184]
	ldr r1, [r6, #0x2c]
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #2
	ldrsh r0, [r0, r1]
	smull r1, r0, r5, r0
	adds r1, r1, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r4, #0x17c]
	ldr r0, [r4, #0x184]
	cmp r0, #0
	mov r0, r6
	strlt r2, [r4, #0x184]
	bl SailObject_HandleVoyageVelocity
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Sets a mine floating in.
NONMATCH_FUNC void SailSubMine_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSubMine_State);
    worker->voyageVelocity.y = 0;
    worker->voyageVelocity.z = FLOAT_TO_FX32(1.0);
    work->userTimer          = 66;
    work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;

    SailSubTargetLockOnHUD__Create(work, 36);
    worker->targetHUD = SailSubTargetHUD__Create(work, 36, 0);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r2, =SailSubMine_State
	mov r1, #0
	str r2, [r5, #0xf4]
	str r1, [r4, #0x180]
	mov r1, #0x1000
	str r1, [r4, #0x184]
	mov r1, #0x42
	str r1, [r5, #0x2c]
	ldr r2, [r5, #0x18]
	mov r1, #0x24
	orr r2, r2, #2
	str r2, [r5, #0x18]
	bl SailSubTargetLockOnHUD__Create
	mov r0, r5
	mov r1, #0x24
	mov r2, #0
	bl SailSubTargetHUD__Create
	str r0, [r4, #0x160]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Floats in, fast at first, and goes off if it is left alone.
NONMATCH_FUNC void SailSubMine_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    if (work->userTimer != 0)
    {
        work->userTimer--;
    }
    else if ((work->flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) != 0)
    {
        work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
        worker->collider[0].hitCheck.box.size.x = 0x4000;
        work->userFlag |= SAILSUB_FLAG_LOST;
    }

    if (worker->targetHUD != NULL && (worker->targetHUD->userFlag & SAILSUB_FLAG_TOUCHED) != 0)
    {
        work->userFlag |= SAILSUB_FLAG_TOUCHED;
        work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    }

    if ((StageTask__GetCollider(work, 0)->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) != 0)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    if (work->userTimer > 0 && work->userTimer <= 30)
        worker->voyageVelocity.z = SAILSUB_BOAT_SPEED;
    else
        worker->voyageVelocity.z = FLOAT_TO_FX32(1.0);

    SailObject_HandleVoyageVelocity(work);
    SailSubTargetLockOnHUD_UpdateLockOnPos(work);

    if (SailVoyageManager__GetVoyageVelocity()->z == 0)
        worker->voyageVelocity.z = 0;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x2c]
	ldr r4, [r5, #0x124]
	cmp r0, #0
	subne r0, r0, #1
	strne r0, [r5, #0x2c]
	bne _02182678
	ldr r0, [r5, #0x18]
	tst r0, #2
	beq _02182678
	bic r0, r0, #2
	str r0, [r5, #0x18]
	mov r0, #0x4000
	str r0, [r4, #0x50]
	ldr r0, [r5, #0x24]
	orr r0, r0, #0x400
	str r0, [r5, #0x24]
_02182678:
	ldr r0, [r4, #0x160]
	cmp r0, #0
	beq _021826A8
	ldr r0, [r0, #0x24]
	tst r0, #0x80
	beq _021826A8
	ldr r0, [r5, #0x24]
	orr r0, r0, #0x80
	str r0, [r5, #0x24]
	ldr r0, [r5, #0x18]
	bic r0, r0, #2
	str r0, [r5, #0x18]
_021826A8:
	mov r0, r5
	mov r1, #0
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x200
	beq _021826D0
	ldr r0, [r5, #0x18]
	orr r0, r0, #4
	str r0, [r5, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_021826D0:
	ldr r0, [r5, #0x2c]
	cmp r0, #0
	ble _021826EC
	cmp r0, #0x1e
	ldrle r0, =0x00001C8D
	strle r0, [r4, #0x184]
	ble _021826F4
_021826EC:
	mov r0, #0x1000
	str r0, [r4, #0x184]
_021826F4:
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	mov r0, r5
	bl SailSubTargetLockOnHUD_UpdateLockOnPos
	bl SailVoyageManager__GetVoyageVelocity
	ldr r0, [r0, #8]
	cmp r0, #0
	moveq r0, #0
	streq r0, [r4, #0x184]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Sets a mine coming up from below.
NONMATCH_FUNC void SailSubMine2_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSubMine2_State_Rise);
    work->userFlag |= SAILSUB_FLAG_BEATS;
    worker->voyagePosition.z -= 0x48000;
    worker->voyagePosition.y = -0x1C000;
    work->userFlag |= 1;

    worker->voyageVelocity.z = 0;
    worker->voyageVelocity.y = 0x500;
    worker->voyageVelocity.x = 0;
    work->velocity           = worker->voyageVelocity;
    work->userTimer          = 48;
    work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;

    SailSubTargetLockOnHUD__Create(work, SAILSUB_LOCKON_TIME);
    worker->targetHUD = SailSubTargetHUD__Create(work, SAILSUB_LOCKON_TIME, 0x6AAA);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r1, =SailSubMine2_State_Rise
	mov r0, #0x1c000
	str r1, [r5, #0xf4]
	ldr r1, [r5, #0x24]
	rsb r0, r0, #0
	orr r1, r1, #0x100
	str r1, [r5, #0x24]
	ldr r2, [r4, #0x178]
	mov r1, #0
	sub r2, r2, #0x48000
	str r2, [r4, #0x178]
	str r0, [r4, #0x174]
	ldr r2, [r5, #0x24]
	mov r0, #0x500
	orr r2, r2, #1
	str r2, [r5, #0x24]
	str r1, [r4, #0x184]
	str r0, [r4, #0x180]
	str r1, [r4, #0x17c]
	add r0, r4, #0x17c
	add r3, r5, #0x98
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, #0x30
	str r0, [r5, #0x2c]
	ldr r1, [r5, #0x18]
	mov r0, r5
	orr r2, r1, #2
	mov r1, #0x12
	str r2, [r5, #0x18]
	bl SailSubTargetLockOnHUD__Create
	ldr r2, =0x00006AAA
	mov r0, r5
	mov r1, #0x12
	bl SailSubTargetHUD__Create
	str r0, [r4, #0x160]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Comes up until it is level.
NONMATCH_FUNC void SailSubMine2_State_Rise(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    if (worker->targetHUD != NULL && (worker->targetHUD->userFlag & SAILSUB_FLAG_TOUCHED) != 0)
        work->userFlag |= SAILSUB_FLAG_TOUCHED;

    if (SailVoyageManager__GetVoyageVelocity()->z == 0)
        worker->voyageVelocity.z = 0;

    SailObject_HandleVoyageVelocity(work);

    if (work->userTimer <= 30)
        worker->voyageVelocity.y = 0;

    work->userTimer--;
    if (work->userTimer == 0 || (work->userFlag & SAILSUB_FLAG_TOUCHED) != 0)
        SailSubMine2_StartSink(work);

    SailSubTargetLockOnHUD_UpdateLockOnPos(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r0, [r4, #0x160]
	cmp r0, #0
	beq _021827F4
	ldr r0, [r0, #0x24]
	tst r0, #0x80
	ldrne r0, [r5, #0x24]
	orrne r0, r0, #0x80
	strne r0, [r5, #0x24]
_021827F4:
	bl SailVoyageManager__GetVoyageVelocity
	ldr r0, [r0, #8]
	cmp r0, #0
	moveq r0, #0
	streq r0, [r4, #0x184]
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r5, #0x2c]
	cmp r0, #0x1e
	movle r0, #0
	strle r0, [r4, #0x180]
	ldr r0, [r5, #0x2c]
	subs r0, r0, #1
	str r0, [r5, #0x2c]
	beq _0218283C
	ldr r0, [r5, #0x24]
	tst r0, #0x80
	beq _02182844
_0218283C:
	mov r0, r5
	bl SailSubMine2_StartSink
_02182844:
	mov r0, r5
	bl SailSubTargetLockOnHUD_UpdateLockOnPos
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts the mine back down.
NONMATCH_FUNC void SailSubMine2_StartSink(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSubMine2_State_Sink);
    worker->voyageVelocity.x = 0;
    worker->voyageVelocity.y = 0x500;
    worker->voyageVelocity.z = 0;
    work->userTimer          = 27;
    worker->voyageVelocity.y = 0x280;
    worker->voyageVelocity.z = -0x800;
#else
    // clang-format off
	ldr ip, [r0, #0x124]
	ldr r1, =SailSubMine2_State_Sink
	mov r3, #0
	str r1, [r0, #0xf4]
	mov r2, #0x12
	str r3, [ip, #0x17c]
	mov r1, #0x500
	str r1, [ip, #0x180]
	str r3, [ip, #0x184]
	add r2, r2, #9
	mov r1, #0x280
	str r2, [r0, #0x2c]
	str r1, [ip, #0x180]
	sub r0, r1, #0xa80
	str r0, [ip, #0x184]
	bx lr
// clang-format on
#endif
}

// Sinks, firing the player's torpedo back if the ring was beaten.
NONMATCH_FUNC void SailSubMine2_State_Sink(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    if (worker->targetHUD != NULL && (work->flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) != 0)
    {
        u32 judged = worker->targetHUD->userFlag & SAILSUB_FLAGS_JUDGED;
        if (judged != 0)
        {
            work->userFlag |= judged;
            SailSubTorpedo1__Create(worker->player, work);
            work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
            worker->voyageVelocity.y = 0;
        }
    }

    if ((StageTask__GetCollider(work, 0)->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) != 0)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    if (SailVoyageManager__GetVoyageVelocity()->z == 0)
        worker->voyageVelocity.z = 0;

    SailObject_HandleVoyageVelocity(work);

    work->userTimer--;
    if (work->userTimer == 0)
    {
        work->userFlag |= SAILSUB_FLAG_LOST;
        work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
        worker->collider[0].hitCheck.box.size.x = 0x10000;
    }

    if (work->userTimer > 0)
        SailSubTargetLockOnHUD_UpdateLockOnPos(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r1, [r4, #0x160]
	cmp r1, #0
	beq _021828F0
	ldr r0, [r5, #0x18]
	tst r0, #2
	beq _021828F0
	ldr r0, [r1, #0x24]
	ands r2, r0, #0x3800
	beq _021828F0
	ldr r0, [r5, #0x24]
	mov r1, r5
	orr r0, r0, r2
	str r0, [r5, #0x24]
	ldr r0, [r4, #0x15c]
	bl SailSubTorpedo1__Create
	ldr r1, [r5, #0x18]
	mov r0, #0
	bic r1, r1, #2
	str r1, [r5, #0x18]
	str r0, [r4, #0x180]
_021828F0:
	mov r0, r5
	mov r1, #0
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x200
	beq _02182918
	ldr r0, [r5, #0x18]
	orr r0, r0, #4
	str r0, [r5, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_02182918:
	bl SailVoyageManager__GetVoyageVelocity
	ldr r0, [r0, #8]
	cmp r0, #0
	moveq r0, #0
	streq r0, [r4, #0x184]
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r5, #0x2c]
	subs r0, r0, #1
	str r0, [r5, #0x2c]
	bne _02182964
	ldr r1, [r5, #0x24]
	mov r0, #0x10000
	orr r1, r1, #0x400
	str r1, [r5, #0x24]
	ldr r1, [r5, #0x18]
	bic r1, r1, #2
	str r1, [r5, #0x18]
	str r0, [r4, #0x50]
_02182964:
	ldr r0, [r5, #0x2c]
	cmp r0, #0
	ldmleia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl SailSubTargetLockOnHUD_UpdateLockOnPos
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Sets a shark coming up, with the rings' beat its kind has.
NONMATCH_FUNC void SailSubShark_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSubShark_State_Approach);
    worker->voyageVelocity.z = -0x5000;
    work->userTimer          = 2;
    u32 animSpeed            = 0x6AAA;
    work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;

    switch (worker->objectRef->type)
    {
        case 7:
        case 8:
            animSpeed >>= 1;
            break;

        case 9:
        case 10:
            animSpeed = 0x238E;
            break;

        case 20:
        case 21:
            animSpeed = 0xD555;
            break;
    }

    SailSubTargetLockOnHUD__Create(work, SAILSUB_LOCKON_TIME);
    worker->targetHUD = SailSubTargetHUD__Create(work, SAILSUB_LOCKON_TIME, animSpeed);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r4, [r6, #0x124]
	ldr r1, =SailSubShark_State_Approach
	mov r0, #0x5000
	str r1, [r6, #0xf4]
	rsb r0, r0, #0
	str r0, [r4, #0x184]
	mov r0, #2
	str r0, [r6, #0x2c]
	ldr r0, [r6, #0x18]
	ldr r5, =0x00006AAA
	orr r0, r0, #2
	str r0, [r6, #0x18]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #0x14
	bgt _02182A00
	bge _02182A1C
	cmp r0, #0xa
	addls pc, pc, r0, lsl #2
	b _02182A20
_021829D4:
	b _02182A20
	b _02182A20
	b _02182A20
	b _02182A20
	b _02182A20
	b _02182A20
	b _02182A20
	b _02182A0C
	b _02182A0C
	b _02182A14
	b _02182A14
_02182A00:
	cmp r0, #0x15
	beq _02182A1C
	b _02182A20
_02182A0C:
	mov r5, r5, lsr #1
	b _02182A20
_02182A14:
	ldr r5, =0x0000238E
	b _02182A20
_02182A1C:
	ldr r5, =0x0000D555
_02182A20:
	mov r0, r6
	mov r1, #0x12
	bl SailSubTargetLockOnHUD__Create
	mov r0, r6
	mov r2, r5
	mov r1, #0x12
	bl SailSubTargetHUD__Create
	str r0, [r4, #0x160]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Comes up to speed.
NONMATCH_FUNC void SailSubShark_State_Approach(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    if (work->userTimer != 0)
        work->userTimer--;
    else
        worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, 0x6C8, SAILSUB_BOAT_SPEED);

    work->dir.y = worker->objectAngle;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);

    if (worker->voyageVelocity.z == SAILSUB_BOAT_SPEED)
        SailSubShark_StartAim(work);

    SailSubTargetLockOnHUD_UpdateLockOnPos(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r0, [r4, #0x2c]
	ldr r5, [r4, #0x124]
	cmp r0, #0
	subne r0, r0, #1
	strne r0, [r4, #0x2c]
	bne _02182A88
	ldr r0, [r5, #0x184]
	ldr r1, =0x000006C8
	ldr r2, =0x00001C8D
	bl ObjSpdUpSet
	str r0, [r5, #0x184]
_02182A88:
	add r0, r5, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r4
	strh r1, [r4, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r4
	bl SailObject_HandleVoyageVelocity
	ldr r1, [r5, #0x184]
	ldr r0, =0x00001C8D
	cmp r1, r0
	bne _02182ABC
	mov r0, r4
	bl SailSubShark_StartAim
_02182ABC:
	mov r0, r4
	bl SailSubTargetLockOnHUD_UpdateLockOnPos
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts the wait before the shark takes its path.
NONMATCH_FUNC void SailSubShark_StartAim(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSubShark_State_Aim);
    worker->voyageVelocity.z = SAILSUB_BOAT_SPEED;
    work->userTimer          = 30;
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	ldr r2, =SailSubShark_State_Aim
	ldr r1, =0x00001C8D
	str r2, [r0, #0xf4]
	str r1, [r3, #0x184]
	mov r1, #0x1e
	str r1, [r0, #0x2c]
	bx lr
// clang-format on
#endif
}

// Waits to be touched.
NONMATCH_FUNC void SailSubShark_State_Aim(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->dir.y = worker->objectAngle;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);

    if (worker->targetHUD != NULL && (worker->targetHUD->userFlag & SAILSUB_FLAG_TOUCHED) != 0)
        work->userFlag |= SAILSUB_FLAG_TOUCHED;

    work->userTimer--;
    if (work->userTimer == 0 || (work->userFlag & SAILSUB_FLAG_TOUCHED) != 0)
        SailSubShark_StartPath(work);

    SailSubTargetLockOnHUD_UpdateLockOnPos(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r5, [r4, #0x124]
	add r1, r5, #0x100
	ldrh r1, [r1, #0x6e]
	strh r1, [r4, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r4
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r5, #0x160]
	cmp r0, #0
	beq _02182B3C
	ldr r0, [r0, #0x24]
	tst r0, #0x80
	ldrne r0, [r4, #0x24]
	orrne r0, r0, #0x80
	strne r0, [r4, #0x24]
_02182B3C:
	ldr r0, [r4, #0x2c]
	subs r0, r0, #1
	str r0, [r4, #0x2c]
	beq _02182B58
	ldr r0, [r4, #0x24]
	tst r0, #0x80
	beq _02182B60
_02182B58:
	mov r0, r4
	bl SailSubShark_StartPath
_02182B60:
	mov r0, r4
	bl SailSubTargetLockOnHUD_UpdateLockOnPos
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Sets how long the shark swims its path, by its kind.
NONMATCH_FUNC void SailSubShark_StartPath(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSubShark_State_Path);
    work->userTimer = 18;

    switch (worker->objectRef->type)
    {
        case 7:
        case 8:
            work->userTimer *= 2;
            break;

        case 9:
        case 10:
            work->userTimer *= 3;
            break;

        case 20:
        case 21:
            work->userTimer >>= 1;
            work->tbl_work->scale.x = work->tbl_work->scale.y = work->tbl_work->scale.z = 0x1800;
            break;
    }

    work->userTimer += 9;
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	ldr r2, =SailSubShark_State_Path
	mov r1, #0x12
	str r2, [r0, #0xf4]
	str r1, [r0, #0x2c]
	ldr r1, [r3, #0x164]
	ldrh r1, [r1, #0x30]
	cmp r1, #0x14
	bgt _02182BCC
	bge _02182BF8
	cmp r1, #0xa
	addls pc, pc, r1, lsl #2
	b _02182C18
_02182BA0:
	b _02182C18
	b _02182C18
	b _02182C18
	b _02182C18
	b _02182C18
	b _02182C18
	b _02182C18
	b _02182BD8
	b _02182BD8
	b _02182BE8
	b _02182BE8
_02182BCC:
	cmp r1, #0x15
	beq _02182BF8
	b _02182C18
_02182BD8:
	ldr r1, [r0, #0x2c]
	mov r1, r1, lsl #1
	str r1, [r0, #0x2c]
	b _02182C18
_02182BE8:
	ldr r1, [r0, #0x2c]
	add r1, r1, r1, lsl #1
	str r1, [r0, #0x2c]
	b _02182C18
_02182BF8:
	ldr r2, [r0, #0x2c]
	mov r1, #0x1800
	mov r2, r2, asr #1
	str r2, [r0, #0x2c]
	ldr r2, [r0, #0x140]
	str r1, [r2, #0x20]
	str r1, [r2, #0x24]
	str r1, [r2, #0x28]
_02182C18:
	ldr r1, [r0, #0x2c]
	add r1, r1, #9
	str r1, [r0, #0x2c]
	bx lr
// clang-format on
#endif
}

// Swims its path; a beaten ring fires the player's torpedo at it.
NONMATCH_FUNC void SailSubShark_State_Path(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    ObjObjectTblWork(work);
    worker->voyageVelocity.x = -work->velocity.x;
    worker->voyageVelocity.y = work->velocity.y;
    work->dir.y              = worker->objectAngle;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);

    if (worker->targetHUD != NULL && (work->flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) != 0)
    {
        u32 judged = worker->targetHUD->userFlag & SAILSUB_FLAGS_JUDGED;
        if (judged != 0)
        {
            work->userFlag |= judged;
            SailSubTorpedo1__Create(worker->player, work);
            work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
        }
    }

    work->userTimer--;
    if (work->userTimer == 0 && (work->flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) != 0)
    {
        SailSubShark_StartCharge(work);
    }
    else
    {
        if (work->userTimer <= 0)
            worker->voyageVelocity.x = 0;

        SailSubTargetLockOnHUD_UpdateLockOnPos(work);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl ObjObjectTblWork
	ldr r0, [r5, #0x98]
	add r1, r4, #0x100
	rsb r0, r0, #0
	str r0, [r4, #0x17c]
	ldr r2, [r5, #0x9c]
	mov r0, r5
	str r2, [r4, #0x180]
	ldrh r1, [r1, #0x6e]
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r1, [r4, #0x160]
	cmp r1, #0
	beq _02182CB4
	ldr r0, [r5, #0x18]
	tst r0, #2
	beq _02182CB4
	ldr r0, [r1, #0x24]
	ands r2, r0, #0x3800
	beq _02182CB4
	ldr r0, [r5, #0x24]
	mov r1, r5
	orr r0, r0, r2
	str r0, [r5, #0x24]
	ldr r0, [r4, #0x15c]
	bl SailSubTorpedo1__Create
	ldr r0, [r5, #0x18]
	bic r0, r0, #2
	str r0, [r5, #0x18]
_02182CB4:
	ldr r0, [r5, #0x2c]
	subs r1, r0, #1
	str r1, [r5, #0x2c]
	bne _02182CDC
	ldr r0, [r5, #0x18]
	tst r0, #2
	beq _02182CDC
	mov r0, r5
	bl SailSubShark_StartCharge
	ldmia sp!, {r3, r4, r5, pc}
_02182CDC:
	cmp r1, #0
	movle r0, #0
	strle r0, [r4, #0x17c]
	mov r0, r5
	bl SailSubTargetLockOnHUD_UpdateLockOnPos
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Turns on the player.
NONMATCH_FUNC void SailSubShark_StartCharge(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSubShark_State_Charge);
    work->userTimer = 30;
    work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    worker->collider[0].hitCheck.box.size.x = 0x5000;
    worker->camPos = work->position;

    VecFx32 ahead = { 0, 0, 0x1E000 };
    MtxFx33 rotation;
    MTX_RotY33(&rotation, SinFX((s32)worker->objectAngle), CosFX((s32)worker->objectAngle));
    MTX_MultVec33(&ahead, &rotation, &ahead);
    VEC_Add(&worker->camPos, &ahead, &worker->camPos);

    work->userTimer = 0;
    work->userWork  = 0;
    work->userFlag |= SAILSUB_FLAG_LOST;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x30
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r1, =SailSubShark_State_Charge
	mov r0, #0x1e
	str r1, [r5, #0xf4]
	str r0, [r5, #0x2c]
	ldr r1, [r5, #0x18]
	mov r0, #0x5000
	bic r1, r1, #2
	str r1, [r5, #0x18]
	str r0, [r4, #0x50]
	add r0, r5, #0x44
	add r3, r4, #0x10
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r1, #0
	mov r0, #0x1e000
	str r0, [sp, #0x2c]
	add r0, r4, #0x100
	str r1, [sp, #0x24]
	str r1, [sp, #0x28]
	ldrh r1, [r0, #0x6e]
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
	add r0, sp, #0x24
	add r1, sp, #0
	mov r2, r0
	bl MTX_MultVec33
	add r0, r4, #0x10
	add r1, sp, #0x24
	mov r2, r0
	bl VEC_Add
	mov r0, #0
	str r0, [r5, #0x2c]
	str r0, [r5, #0x28]
	ldr r0, [r5, #0x24]
	orr r0, r0, #0x400
	str r0, [r5, #0x24]
	add sp, sp, #0x30
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Charges at the player.
NONMATCH_FUNC void SailSubShark_State_Charge(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    fx32 sideways = worker->voyageVelocity.x;
    worker->voyageVelocity.x = ObjSpdDownSet(sideways, 0x280);

    if (worker->voyageVelocity.x == 0)
    {
        if (sideways != 0)
            work->userTimer = worker->voyagePosition.x;

        if ((worker->objectRef->flags & 1) == 0)
        {
            if (worker->voyagePosition.x < 0)
                worker->voyagePosition.x = ObjDiffSet(worker->voyagePosition.x, -0x4000, work->userTimer, 1, 0x800, 0xC0);
            else
                worker->voyagePosition.x = ObjDiffSet(worker->voyagePosition.x, 0x4000, work->userTimer, 1, 0x800, 0xC0);
        }
    }

    if (worker->voyagePosition.y >= -0xE000)
        worker->voyageVelocity.y = ObjSpdUpSet(worker->voyageVelocity.y, -0x40, 0x600);
    else
        worker->voyageVelocity.y = ObjSpdUpSet(worker->voyageVelocity.y, 0x40, 0x600);

    worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, -0x1C0, 0x2400);
    work->userWork           = ObjDiffSet(work->userWork, FLOAT_TO_FX32(1.0), 0, 1, 0x100, 0x20);

    VecFx32 point = worker->camPos;
    SailObject_LookAtPlayer(work);
    worker->camPos.x = ObjAlphaSet(worker->camPos.x, point.x, work->userWork);
    worker->camPos.y = ObjAlphaSet(worker->camPos.y, point.y, work->userWork);
    worker->camPos.z = ObjAlphaSet(worker->camPos.z, point.z, work->userWork);
    SailObject_HandleLookAt(work);
    worker->camPos = point;

    SailObject_HandleVoyageVelocity(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x14
	mov r5, r0
	ldr r4, [r5, #0x124]
	mov r1, #0x280
	ldr r6, [r4, #0x17c]
	mov r0, r6
	bl ObjSpdDownSet
	str r0, [r4, #0x17c]
	cmp r0, #0
	bne _02182E64
	cmp r6, #0
	ldrne r0, [r4, #0x170]
	strne r0, [r5, #0x2c]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #1
	bne _02182E64
	ldr r0, [r4, #0x170]
	cmp r0, #0
	bge _02182E40
	mov r3, #0x800
	str r3, [sp]
	mov r1, #0xc0
	str r1, [sp, #4]
	ldr r2, [r5, #0x2c]
	sub r1, r3, #0x4800
	mov r3, #1
	bl ObjDiffSet
	str r0, [r4, #0x170]
	b _02182E64
_02182E40:
	mov r1, #0x800
	str r1, [sp]
	mov r1, #0xc0
	str r1, [sp, #4]
	ldr r2, [r5, #0x2c]
	mov r1, #0x4000
	mov r3, #1
	bl ObjDiffSet
	str r0, [r4, #0x170]
_02182E64:
	mov r0, #0xe000
	ldr r1, [r4, #0x174]
	rsb r0, r0, #0
	cmp r1, r0
	ldr r0, [r4, #0x180]
	mov r2, #0x600
	bge _02182E8C
	mov r1, #0x40
	bl ObjSpdUpSet
	b _02182E94
_02182E8C:
	mvn r1, #0x3f
	bl ObjSpdUpSet
_02182E94:
	str r0, [r4, #0x180]
	mov r1, #0x1c0
	ldr r0, [r4, #0x184]
	rsb r1, r1, #0
	mov r2, #0x2400
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
	mov r0, #0x100
	str r0, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	ldr r0, [r5, #0x28]
	mov r1, #0x1000
	mov r2, #0
	mov r3, #1
	bl ObjDiffSet
	str r0, [r5, #0x28]
	add r0, r4, #0x10
	add r3, sp, #8
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r5
	bl SailObject_LookAtPlayer
	ldr r2, [r5, #0x28]
	ldr r0, [r4, #0x10]
	mov r2, r2, lsl #0x10
	ldr r1, [sp, #8]
	mov r2, r2, lsr #0x10
	bl ObjAlphaSet
	str r0, [r4, #0x10]
	ldr r2, [r5, #0x28]
	ldr r0, [r4, #0x14]
	mov r2, r2, lsl #0x10
	ldr r1, [sp, #0xc]
	mov r2, r2, lsr #0x10
	bl ObjAlphaSet
	str r0, [r4, #0x14]
	ldr r2, [r5, #0x28]
	ldr r0, [r4, #0x18]
	mov r2, r2, lsl #0x10
	ldr r1, [sp, #0x10]
	mov r2, r2, lsr #0x10
	bl ObjAlphaSet
	str r0, [r4, #0x18]
	mov r0, r5
	bl SailObject_HandleLookAt
	add r0, sp, #8
	add r3, r4, #0x10
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Sets a diving enemy coming up, with the rings' beat its path has.
NONMATCH_FUNC void SailSubDepth_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSubDepth_State_Approach);
    worker->voyageVelocity.z = -0x5000;
    work->userTimer          = 2;
    u32 animSpeed            = 0x6AAA;
    work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;

    switch (worker->objectRef->type)
    {
        case 12:
            break;

        case 13:
        case 15:
            animSpeed = 0x3555;
            break;

        case 22:
            animSpeed -= 0x5000;
            break;

        case 23:
            animSpeed = 0x1555;
            break;

        default:
            animSpeed = 0x238E;
            break;
    }

    SailSubTargetLockOnHUD__Create(work, SAILSUB_LOCKON_TIME);
    worker->targetHUD = SailSubTargetHUD__Create(work, SAILSUB_LOCKON_TIME, animSpeed);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r1, =SailSubDepth_State_Approach
	mov r0, #0x5000
	str r1, [r5, #0xf4]
	rsb r0, r0, #0
	str r0, [r4, #0x184]
	mov r0, #2
	str r0, [r5, #0x2c]
	ldr r0, [r5, #0x18]
	ldr r6, =0x00006AAA
	orr r0, r0, #2
	str r0, [r5, #0x18]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #0x16
	bgt _02182FDC
	bge _02182FF8
	cmp r0, #0xf
	bgt _02182FF0
	cmp r0, #0xc
	blt _02182FF0
	beq _02183004
	cmp r0, #0xd
	cmpne r0, #0xf
	beq _02182FE8
	b _02182FF0
_02182FDC:
	cmp r0, #0x17
	beq _02183000
	b _02182FF0
_02182FE8:
	ldr r6, =0x00003555
	b _02183004
_02182FF0:
	ldr r6, =0x0000238E
	b _02183004
_02182FF8:
	sub r6, r6, #0x5000
	b _02183004
_02183000:
	ldr r6, =0x00001555
_02183004:
	mov r0, r5
	mov r1, #0x12
	bl SailSubTargetLockOnHUD__Create
	mov r0, r5
	mov r2, r6
	mov r1, #0x12
	bl SailSubTargetHUD__Create
	str r0, [r4, #0x160]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Comes up to speed.
NONMATCH_FUNC void SailSubDepth_State_Approach(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    if (work->userTimer != 0)
        work->userTimer--;
    else
        worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, 0x6C8, SAILSUB_BOAT_SPEED);

    SailObject_LookAtPlayer(work);
    SailObject_HandleLookAt(work);
    SailObject_HandleVoyageVelocity(work);

    if (worker->voyageVelocity.z == SAILSUB_BOAT_SPEED)
        SailSubDepth_StartAim(work);

    SailSubTargetLockOnHUD_UpdateLockOnPos(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x2c]
	ldr r4, [r5, #0x124]
	cmp r0, #0
	subne r0, r0, #1
	strne r0, [r5, #0x2c]
	bne _02183070
	ldr r0, [r4, #0x184]
	ldr r1, =0x000006C8
	ldr r2, =0x00001C8D
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
_02183070:
	mov r0, r5
	bl SailObject_LookAtPlayer
	mov r0, r5
	bl SailObject_HandleLookAt
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r1, [r4, #0x184]
	ldr r0, =0x00001C8D
	cmp r1, r0
	bne _021830A0
	mov r0, r5
	bl SailSubDepth_StartAim
_021830A0:
	mov r0, r5
	bl SailSubTargetLockOnHUD_UpdateLockOnPos
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts the wait before the path.
NONMATCH_FUNC void SailSubDepth_StartAim(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSubDepth_State_Aim);
    worker->voyageVelocity.z = SAILSUB_BOAT_SPEED;
    work->userTimer          = 30;
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	ldr r2, =SailSubDepth_State_Aim
	ldr r1, =0x00001C8D
	str r2, [r0, #0xf4]
	str r1, [r3, #0x184]
	mov r1, #0x1e
	str r1, [r0, #0x2c]
	bx lr
// clang-format on
#endif
}

// Waits to be touched.
NONMATCH_FUNC void SailSubDepth_State_Aim(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SailObject_LookAtPlayer(work);
    SailObject_HandleLookAt(work);
    SailObject_HandleVoyageVelocity(work);

    if (worker->targetHUD != NULL && (worker->targetHUD->userFlag & SAILSUB_FLAG_TOUCHED) != 0)
        work->userFlag |= SAILSUB_FLAG_TOUCHED;

    work->userTimer--;
    if (work->userTimer == 0 || (work->userFlag & SAILSUB_FLAG_TOUCHED) != 0)
        SailSubDepth_StartPath(work);

    SailSubTargetLockOnHUD_UpdateLockOnPos(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r5, [r4, #0x124]
	bl SailObject_LookAtPlayer
	mov r0, r4
	bl SailObject_HandleLookAt
	mov r0, r4
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r5, #0x160]
	cmp r0, #0
	beq _0218311C
	ldr r0, [r0, #0x24]
	tst r0, #0x80
	ldrne r0, [r4, #0x24]
	orrne r0, r0, #0x80
	strne r0, [r4, #0x24]
_0218311C:
	ldr r0, [r4, #0x2c]
	subs r0, r0, #1
	str r0, [r4, #0x2c]
	beq _02183138
	ldr r0, [r4, #0x24]
	tst r0, #0x80
	beq _02183140
_02183138:
	mov r0, r4
	bl SailSubDepth_StartPath
_02183140:
	mov r0, r4
	bl SailSubTargetLockOnHUD_UpdateLockOnPos
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Sets how long the path lasts, by its kind.
NONMATCH_FUNC void SailSubDepth_StartPath(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSubDepth_State_Path);
    work->userTimer = 18;

    switch (worker->objectRef->type)
    {
        case 12:
            break;

        case 13:
        case 15:
            work->userTimer *= 2;
            break;

        case 22:
            work->userTimer *= 4;
            break;

        case 23:
            work->userTimer *= 6;
            break;

        default:
            work->userTimer *= 3;
            break;
    }

    work->userTimer += 9;
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	ldr r2, =SailSubDepth_State_Path
	mov r1, #0x12
	str r2, [r0, #0xf4]
	str r1, [r0, #0x2c]
	ldr r1, [r3, #0x164]
	ldrh r1, [r1, #0x30]
	cmp r1, #0x16
	bgt _02183198
	bge _021831C4
	cmp r1, #0xf
	bgt _021831B4
	cmp r1, #0xc
	blt _021831B4
	beq _021831E4
	cmp r1, #0xd
	cmpne r1, #0xf
	beq _021831A4
	b _021831B4
_02183198:
	cmp r1, #0x17
	beq _021831D4
	b _021831B4
_021831A4:
	ldr r1, [r0, #0x2c]
	mov r1, r1, lsl #1
	str r1, [r0, #0x2c]
	b _021831E4
_021831B4:
	ldr r1, [r0, #0x2c]
	add r1, r1, r1, lsl #1
	str r1, [r0, #0x2c]
	b _021831E4
_021831C4:
	ldr r1, [r0, #0x2c]
	mov r1, r1, lsl #2
	str r1, [r0, #0x2c]
	b _021831E4
_021831D4:
	ldr r2, [r0, #0x2c]
	mov r1, #6
	mul r1, r2, r1
	str r1, [r0, #0x2c]
_021831E4:
	ldr r1, [r0, #0x2c]
	add r1, r1, #9
	str r1, [r0, #0x2c]
	bx lr
// clang-format on
#endif
}

// Follows its path; a beaten ring fires the player's torpedo at it.
NONMATCH_FUNC void SailSubDepth_State_Path(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    ObjObjectTblWork(work);
    worker->voyageVelocity.x = -work->velocity.x;
    worker->voyageVelocity.y = work->velocity.y;
    SailObject_LookAtPlayer(work);
    SailObject_HandleLookAt(work);
    SailObject_HandleVoyageVelocity(work);

    if (worker->targetHUD != NULL && (work->flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) != 0)
    {
        u32 judged = worker->targetHUD->userFlag & SAILSUB_FLAGS_JUDGED;
        if (judged != 0)
        {
            work->userFlag |= judged;
            SailSubTorpedo1__Create(worker->player, work);
            work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
        }
    }

    work->userTimer--;
    if (work->userTimer == 0 && (work->flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) != 0)
    {
        SailSubDepth_StartFire(work);
    }
    else
    {
        if (work->userTimer <= 9)
        {
            work->velocity.x = ObjSpdDownSet(work->velocity.x, 0x180);
            work->velocity.y = ObjSpdDownSet(work->velocity.y, 0x180);
        }

        SailSubTargetLockOnHUD_UpdateLockOnPos(work);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl ObjObjectTblWork
	ldr r1, [r5, #0x98]
	mov r0, r5
	rsb r1, r1, #0
	str r1, [r4, #0x17c]
	ldr r1, [r5, #0x9c]
	str r1, [r4, #0x180]
	bl SailObject_LookAtPlayer
	mov r0, r5
	bl SailObject_HandleLookAt
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r1, [r4, #0x160]
	cmp r1, #0
	beq _0218327C
	ldr r0, [r5, #0x18]
	tst r0, #2
	beq _0218327C
	ldr r0, [r1, #0x24]
	ands r2, r0, #0x3800
	beq _0218327C
	ldr r0, [r5, #0x24]
	mov r1, r5
	orr r0, r0, r2
	str r0, [r5, #0x24]
	ldr r0, [r4, #0x15c]
	bl SailSubTorpedo1__Create
	ldr r0, [r5, #0x18]
	bic r0, r0, #2
	str r0, [r5, #0x18]
_0218327C:
	ldr r0, [r5, #0x2c]
	subs r1, r0, #1
	str r1, [r5, #0x2c]
	bne _021832A4
	ldr r0, [r5, #0x18]
	tst r0, #2
	beq _021832A4
	mov r0, r5
	bl SailSubDepth_StartFire
	ldmia sp!, {r3, r4, r5, pc}
_021832A4:
	cmp r1, #9
	bgt _021832CC
	ldr r0, [r5, #0x98]
	mov r1, #0x180
	bl ObjSpdDownSet
	str r0, [r5, #0x98]
	ldr r0, [r5, #0x9c]
	mov r1, #0x180
	bl ObjSpdDownSet
	str r0, [r5, #0x9c]
_021832CC:
	mov r0, r5
	bl SailSubTargetLockOnHUD_UpdateLockOnPos
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Fires at the player and turns away.
NONMATCH_FUNC void SailSubDepth_StartFire(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSubDepth_State_Fire);
    worker->voyageVelocity.z = 0;
    work->userFlag |= 1;
    work->dir.y = worker->objectAngle + work->userTimer;

    if ((worker->objectRef->flags & 1) == 0)
    {
        VecFx32 offset;
        offset.x = 0;
        offset.y = -0x3600;
        offset.z = 0x2000;
        SailSubTorpedo2__Create(work, worker->player, &offset);

        work->shakeTimer   = FLOAT_TO_FX32(4.0);
        work->hitstopTimer = FLOAT_TO_FX32(4.0);
    }

    work->userFlag |= SAILSUB_FLAG_LOST;
    work->userWork  = 0;
    work->userTimer = worker->voyagePosition.x > 0 ? 1 : -1;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r2, =SailSubDepth_State_Fire
	mov r1, #0
	str r2, [r5, #0xf4]
	str r1, [r4, #0x184]
	ldr r3, [r5, #0x24]
	add r2, r4, #0x100
	orr r3, r3, #1
	str r3, [r5, #0x24]
	ldrh r3, [r2, #0x6e]
	ldr r2, [r5, #0x2c]
	add r2, r3, r2
	strh r2, [r5, #0x32]
	ldr r2, [r4, #0x164]
	ldr r2, [r2, #0x34]
	tst r2, #1
	bne _02183354
	sub r3, r1, #0x3600
	mov r2, #0x2000
	str r2, [sp, #8]
	str r3, [sp, #4]
	str r1, [sp]
	ldr r1, [r4, #0x15c]
	add r2, sp, #0
	bl SailSubTorpedo2__Create
	mov r0, #0x4000
	str r0, [r5, #4]
	str r0, [r5, #8]
_02183354:
	ldr r0, [r5, #0x24]
	mov r1, #0
	orr r0, r0, #0x400
	str r0, [r5, #0x24]
	str r1, [r5, #0x28]
	ldr r0, [r4, #0x170]
	cmp r0, #0
	movgt r0, #1
	suble r0, r1, #1
	str r0, [r5, #0x2c]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Turns away from the player, faster after a while.
NONMATCH_FUNC void SailSubDepth_State_Fire(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    fx32 speed         = FLOAT_TO_FX32(1.0);

    if (work->hitstopTimer == 0)
    {
        work->dir.y = worker->objectAngle + work->userTimer;
        SailObject_ApplyRotation(work);
    }

    if (work->userTimer < 0)
        work->userTimer = ObjDiffSet(work->userTimer, -0x4800, 0, 1, 0x400, 0x20);
    else
        work->userTimer = ObjDiffSet(work->userTimer, 0x4800, 0, 1, 0x400, 0x20);

    work->userWork++;
    if (work->userWork > 40)
        speed <<= 12;

    worker->voyageVelocity.z = MultiplyFX(-speed, CosFX((s32)(u16)work->userTimer));
    worker->voyageVelocity.x = MultiplyFX(speed, SinFX((s32)(u16)work->userTimer));

    if (worker->voyageVelocity.z < 0)
        worker->voyageVelocity.z = 0;

    worker->voyageVelocity.y = ObjSpdDownSet(worker->voyageVelocity.y, 0x100);
    SailObject_HandleVoyageVelocity(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r6, r0
	ldr r1, [r6, #8]
	ldr r4, [r6, #0x124]
	cmp r1, #0
	mov r5, #0x1000
	bne _021833C0
	add r1, r4, #0x100
	ldrh r2, [r1, #0x6e]
	ldr r1, [r6, #0x2c]
	add r1, r2, r1
	strh r1, [r6, #0x32]
	bl SailObject_ApplyRotation
_021833C0:
	ldr r0, [r6, #0x2c]
	mov r3, #1
	cmp r0, #0
	bge _021833F0
	mov r2, #0x400
	str r2, [sp]
	mov r1, #0x20
	str r1, [sp, #4]
	sub r1, r2, #0x4c00
	mov r2, #0
	bl ObjDiffSet
	b _0218340C
_021833F0:
	mov r1, #0x400
	str r1, [sp]
	mov ip, #0x20
	mov r1, #0x4800
	mov r2, #0
	str ip, [sp, #4]
	bl ObjDiffSet
_0218340C:
	str r0, [r6, #0x2c]
	ldr r0, [r6, #0x28]
	mov r2, #0
	add r0, r0, #1
	str r0, [r6, #0x28]
	ldr r1, [r6, #0x2c]
	cmp r0, #0x28
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r1, r1, #1
	ldr r0, =FX_SinCosTable_
	mov r1, r1, lsl #1
	movhi r5, r5, lsl #0xc
	ldrsh r1, [r0, r1]
	rsb r3, r5, #0
	smull ip, r1, r3, r1
	adds r3, ip, #0x800
	adc r1, r1, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r1, lsl #20
	str r3, [r4, #0x184]
	ldr r1, [r6, #0x2c]
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #2
	ldrsh r0, [r0, r1]
	smull r1, r0, r5, r0
	adds r1, r1, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r4, #0x17c]
	ldr r0, [r4, #0x184]
	mov r1, #0x100
	cmp r0, #0
	strlt r2, [r4, #0x184]
	ldr r0, [r4, #0x180]
	bl ObjSpdDownSet
	str r0, [r4, #0x180]
	mov r0, r6
	bl SailObject_HandleVoyageVelocity
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}
