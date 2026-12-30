#include <sail/sailHoverObjects.h>
#include <sail/sailManager.h>
#include <sail/sailPlayer.h>
#include <sail/sailVoyageManager.h>
#include <sail/sailEffects.h>
#include <sail/sailAudio.h>
#include <game/math/mtMath.h>
#include <game/object/objAction.h>
#include <game/object/objData.h>
#include <game/object/objDraw.h>
#include <game/object/objRect.h>
#include <game/object/objectManager.h>
#include <game/object/obj.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/screenShake.h>
#include <game/graphics/swapBuffer3D.h>

// --------------------
// NOTES
// --------------------

// What these enemies keep in their SailObject worker:
//   field_128            frames left of the attack being made (0 while none is); the diving boats and the bird use it
//                        as their attack counter or as a count of frames
//   startEmissionColor.x a choice made when an attack starts (a side, a stronger form), or where a move began
//   startEmissionColor.y which attack this enemy makes, from the map (its view range)
//   startEmissionColor.z as field_128, for the objects whose field_128 counts their frames
//   voyageVelocity       how they move along the course
// and in their StageTask: userWork, the frames into the present move or the turn away from the course.

// --------------------
// CONSTANTS
// --------------------

// bits of the map object's flags
#define SAILHOVER_MAPFLAG_STRONG 1    // swings or moves wider
#define SAILHOVER_MAPFLAG_ATTACK 2    // attacks even with no kind of attack set
#define SAILHOVER_MAPFLAG_BOB    4    // the bird is a bob
#define SAILHOVER_MAPFLAG_EARLY  8    // attacks sooner
#define SAILHOVER_MAPFLAG_FAR    0x10 // the passing enemy starts farther away
#define SAILHOVER_MAPFLAG_BIG    0x20 // the giant bird

// the kinds of map object
#define SAILHOVER_TYPE_BOAT01      0xB // its shells are faster
#define SAILHOVER_TYPE_HOVER2      0xF
#define SAILHOVER_TYPE_BOAT01_HELD 0x13
#define SAILHOVER_TYPE_BIRD        0x15
#define SAILHOVER_TYPE_BIRD2       0x16
#define SAILHOVER_TYPE_BIRD3       0x17
#define SAILHOVER_TYPE_BIRD4       0x18
#define SAILHOVER_TYPE_BIRD5       0x19

// how a shell flies
#define SAILHOVER_SHELL_AIMED  0 // straight at what it is aimed at
#define SAILHOVER_SHELL_LEVEL  1
#define SAILHOVER_SHELL_UPWARD 2
#define SAILHOVER_SHELL_SPREAD 3 // bursts out and gathers towards a slower speed

// --------------------
// EXTERNAL
// --------------------

NOT_DECOMPILED StageTask *SailTorpedo2__Create(StageTask *parent, VecFx32 *position, VecFx32 *target, s32 speed);

// --------------------
// VARIABLES
// --------------------

// frames each attack warms up for
static const u8 sSailHoverShotDelays[18] = { 12, 24, 64, 12, 80, 6, 36, 110, 48, 96, 42, 96, 40, 96, 40, 96, 12, 40 };

// --------------------
// PROTOTYPES
// --------------------

static StageTask *SailHoverShell2__Create(StageTask *parent, VecFx32 *from, VecFx32 *target, fx32 speed, u16 angle, s32 type);
static StageTask *SailHoverShell1__Create(StageTask *parent, VecFx32 *from, VecFx32 *target, BOOL fast);
static StageTask *SailHoverBomber__Create(StageTask *parent, VecFx32 *from);
static void SailHover_SpawnTorpedoAhead(StageTask *parent);
static void SailHover_SpawnTorpedo(StageTask *parent, u16 roll);
static void SailHoverBob_SetupObject(StageTask *work);
static void SailHoverBob_State(StageTask *work);
static void SailHoverEnemy_SetupObject(StageTask *work);
static void SailHoverEnemy_State_Wait(StageTask *work);
static void SailHoverEnemy_StartDrift(StageTask *work);
static void SailHoverEnemy_State_Drift(StageTask *work);
static void SailHoverEnemy_StartSurge(StageTask *work);
static void SailHoverEnemy_State_Surge(StageTask *work);
static void SailHoverEnemy_StartOvertake(StageTask *work);
static void SailHoverEnemy_State_Overtake(StageTask *work);
static void SailHoverBird_SetupPass(StageTask *work);
static void SailHoverBird_State_Pass(StageTask *work);
static void SailHoverBird_SetupSway(StageTask *work);
static void SailHoverBird_State_Sway(StageTask *work);
static void SailHoverBird_SetupBank(StageTask *work);
static void SailHoverBird_State_Bank(StageTask *work);
static void SailHoverBird_SetupLoop(StageTask *work);
static void SailHoverBird_State_Loop(StageTask *work);
static void SailHoverBird_SetupCross(StageTask *work);
static void SailHoverBird_State_Cross(StageTask *work);
static void SailHoverBigBird_SetupObject(StageTask *work);
static void SailHoverBigBird_State_Arrive(StageTask *work);
static void SailHoverBigBird_StartIdle(StageTask *work);
static void SailHoverBigBird_State_Idle(StageTask *work);
static void SailHoverBigBird_StartMove(StageTask *work);
static void SailHoverBigBird_State_Move(StageTask *work);
static void SailHoverBigBird_GetAim(StageTask *work, VecFx32 *from, VecFx32 *target);
static void SailHoverBigBird_StartFan(StageTask *work);
static void SailHoverBigBird_State_Fan(StageTask *work);
static void SailHoverBigBird_StartSweep(StageTask *work);
static void SailHoverBigBird_State_Sweep(StageTask *work);
static void SailHoverBigBird_StartPairs(StageTask *work);
static void SailHoverBigBird_State_Pairs(StageTask *work);
static void SailHoverBigBird_StartTorpedoes(StageTask *work);
static void SailHoverBigBird_State_Torpedoes(StageTask *work);
static void SailHoverBigBird_StartTorpedoRing(StageTask *work);
static void SailHoverBigBird_State_TorpedoRing(StageTask *work);
static void SailHoverBigBird_StartRain(StageTask *work);
static void SailHoverBigBird_State_Rain(StageTask *work);
static void SailHoverBigBird_StartBurst(StageTask *work);
static void SailHoverBigBird_State_Burst(StageTask *work);
static void SailHoverBigBird_StartDive(StageTask *work);
static void SailHoverBigBird_State_Dive(StageTask *work);
static void SailHoverShell2_State(StageTask *work);
static void SailHoverShell1_State(StageTask *work);
static void SailHoverBoat02_SetupObject(StageTask *work);
static void SailHoverBoat02_State(StageTask *work);
static void SailHoverEnemy_StartPassBy(StageTask *work);
static void SailHoverEnemy_State_PassBy(StageTask *work);
static void SailHoverEnemy_StartWeave(StageTask *work);
static void SailHoverEnemy_State_Weave(StageTask *work);
static void SailHoverEnemy_StartEscape(StageTask *work);
static void SailHoverEnemy_State_Escape(StageTask *work);

// --------------------
// FUNCTIONS
// --------------------

// The frames an attack of this kind warms up for.
NONMATCH_FUNC u8 SailHover_GetShotDelay(u16 index)
{
#ifdef NON_MATCHING
    return sSailHoverShotDelays[index];
#else
    // clang-format off
	ldr r1, =_0218C8C8
	ldrb r0, [r1, r0]
	bx lr
// clang-format on
#endif
}

// Makes the first hover craft enemy, which drifts from the side and fires.
NONMATCH_FUNC StageTask *SailHoverEnemyHover1__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_s_hover1.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_104), SailManager__GetArchive());
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);

    worker->score     = 1500;
    worker->maxHealth = 0xC000;
    worker->health    = 0xC000;
    work->userFlag |= 2;
    worker->startEmissionColor.y = 5;
    if (mapObject->viewRange != 0)
        worker->startEmissionColor.y = mapObject->viewRange;

    VecFx32 offset = { 0, 0xC00, 0 };
    SailObject_SetCollisionOffset(work, &offset);
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0xE00, NULL);

    work->scale.x = work->scale.y = work->scale.z = 0x800;

    worker->voyagePosition.x = mapObject->voyagePosition.x < 0 ? 0x5800 : -0x5800;
    worker->voyagePosition.y = -0x1000;

    StageTask__InitSeqPlayer(work);
    SailHoverEnemy_SetupObject(work);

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
	mov r0, #0x68
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbSHover1Nsbmd_0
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
	ldr r1, =0x000005DC
	mov r0, #0xc000
	str r1, [r5, #0x118]
	str r0, [r5, #0x120]
	str r0, [r5, #0x11c]
	ldr r1, [r4, #0x24]
	mov r0, #5
	orr r1, r1, #2
	str r1, [r4, #0x24]
	str r0, [r5, #0x13c]
	ldr r0, [r6, #0x28]
	add r1, sp, #8
	cmp r0, #0
	strne r0, [r5, #0x13c]
	mov r3, #0
	mov r2, #0xc00
	mov r0, r4
	str r3, [sp, #8]
	str r2, [sp, #0xc]
	str r3, [sp, #0x10]
	bl SailObject_SetCollisionOffset
	mov r0, r4
	add r1, r5, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r4
	mov r3, r1
	mov r2, #0xe00
	bl SailObject_InitColliderBox
	mov r1, #0x800
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	ldr r0, [r6, #0x10]
	cmp r0, #0
	movlt r0, #0x5800
	subge r0, r1, #0x6000
	mov r1, #0x1000
	str r0, [r5, #0x170]
	rsb r1, r1, #0
	mov r0, r4
	str r1, [r5, #0x174]
	bl StageTask__InitSeqPlayer
	mov r0, r4
	bl SailHoverEnemy_SetupObject
	mov r0, r4
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes the second hover craft enemy.
NONMATCH_FUNC StageTask *SailHoverEnemyHover2__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_s_hover2.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_105), SailManager__GetArchive());
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);

    worker->score     = 1800;
    worker->maxHealth = 0x10000;
    worker->health    = 0x10000;
    work->userFlag |= 2;
    worker->startEmissionColor.y = 3;
    if (mapObject->viewRange != 0)
        worker->startEmissionColor.y = mapObject->viewRange;

    VecFx32 offset = { 0, 0xC00, 0 };
    SailObject_SetCollisionOffset(work, &offset);
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0xE00, NULL);

    work->scale.x = work->scale.y = work->scale.z = 0x800;

    worker->voyagePosition.x = mapObject->voyagePosition.x < 0 ? 0x5800 : -0x5800;
    worker->voyagePosition.y = -0x1000;

    StageTask__InitSeqPlayer(work);
    SailHoverEnemy_SetupObject(work);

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
	mov r0, #0x69
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbSHover2Nsbmd_0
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
	ldr r1, =0x00000708
	mov r0, #0x10000
	str r1, [r5, #0x118]
	str r0, [r5, #0x120]
	str r0, [r5, #0x11c]
	ldr r1, [r4, #0x24]
	mov r0, #3
	orr r1, r1, #2
	str r1, [r4, #0x24]
	str r0, [r5, #0x13c]
	ldr r0, [r6, #0x28]
	add r1, sp, #8
	cmp r0, #0
	strne r0, [r5, #0x13c]
	mov r3, #0
	mov r2, #0xc00
	mov r0, r4
	str r3, [sp, #8]
	str r2, [sp, #0xc]
	str r3, [sp, #0x10]
	bl SailObject_SetCollisionOffset
	mov r0, r4
	add r1, r5, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r4
	mov r3, r1
	mov r2, #0xe00
	bl SailObject_InitColliderBox
	mov r1, #0x800
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	ldr r0, [r6, #0x10]
	cmp r0, #0
	movlt r0, #0x5800
	subge r0, r1, #0x6000
	mov r1, #0x1000
	str r0, [r5, #0x170]
	rsb r1, r1, #0
	mov r0, r4
	str r1, [r5, #0x174]
	bl StageTask__InitSeqPlayer
	mov r0, r4
	bl SailHoverEnemy_SetupObject
	mov r0, r4
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Fires a shell along a direction turned by an angle from the line to the target.
NONMATCH_FUNC StageTask *SailHoverShell2__Create(StageTask *parent, VecFx32 *from, VecFx32 *target, fx32 speed, u16 angle, s32 type)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjObjectAction3dBACLoad(work, NULL, "sb_shell.bac", OBJ_DATA_GFX_NONE, OBJ_DATA_GFX_NONE, GetObjectDataWork(OBJDATAWORK_50), SailManager__GetArchive());
    ObjObjectActionAllocTexture(work, 0, 0, GetObjectFileWork(OBJDATAWORK_64));
    work->obj_2dIn3d->ani.animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS | ANIMATOR_FLAG_DISABLE_PALETTES;
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_43;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    StageTask__SetAnimation(work, 1);
    SailObject_InitCommon(work);

    work->position = *from;
    worker->score  = 50;
    work->userFlag |= 1 | 0x800000;

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x2C0, NULL);
    work->colliderList[0]->defPower = 11;
    worker->collider[0].atkPower    = 0x24000;
    if (type != SAILHOVER_SHELL_AIMED)
        worker->collider[0].hitCheck.box.size.x = 0x140;

    VecFx32 velocity = { 0 };
    velocity.z       = speed - 0x400;
    if (angle != 0)
    {
        MtxFx33 rotation;
        MTX_RotY33(&rotation, SinFX((s32)(u16)angle), CosFX((s32)(u16)angle));
        MTX_MultVec33(&velocity, &rotation, &velocity);
    }

    VecFx32 up        = { 0, FLOAT_TO_FX32(1.0), 0 };
    VecFx32 eye       = *from;
    VecFx32 aimTarget = *target;
    if (type == SAILHOVER_SHELL_LEVEL)
    {
        eye.y       = -eye.y;
        aimTarget.y = -aimTarget.y;
    }

    MtxFx43 look;
    VecMath__LookAt(&eye, &aimTarget, &up, &look);

    MtxFx33 rotation;
    MI_Copy36B(&look, &rotation);
    MTX_MultVec33(&velocity, &rotation, &velocity);
    work->velocity = velocity;

    if (type == SAILHOVER_SHELL_SPREAD)
    {
        work->userWork   = 1;
        worker->camPos.x = work->velocity.x >> 4;
        worker->camPos.y = work->velocity.y >> 4;
        worker->camPos.z = work->velocity.z >> 4;
    }

    u16 kind   = type - 1;
    fx32 scale = MultiplyFX(work->scale.x, kind <= 1 ? 0x700 : 0xA00);
    work->scale.x = work->scale.y = work->scale.z = scale;

    StageTask__InitSeqPlayer(work);
    SetTaskState(work, SailHoverShell2_State);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	sub sp, sp, #0x90
	mov r9, r1
	mov r8, r2
	mov r7, r3
	ldr r6, [sp, #0xb4]
	bl CreateStageTask_
	mov r4, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r4
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r5, r0
	mov r0, #0x32
	bl GetObjectFileWork
	mov r10, r0
	bl SailManager__GetArchive
	mov r1, #0
	stmia sp, {r1, r10}
	str r0, [sp, #8]
	ldr r2, =aSbShellBac_1
	mov r0, r4
	mov r3, r1
	bl ObjObjectAction3dBACLoad
	mov r0, #0x40
	bl GetObjectFileWork
	mov r1, #0
	mov r3, r0
	mov r0, r4
	mov r2, r1
	bl ObjObjectActionAllocTexture
	ldr r1, [r4, #0x134]
	mov r2, #0x1c
	ldr r0, [r1, #0xcc]
	mov r3, #7
	orr r0, r0, #0x18
	str r0, [r1, #0xcc]
	ldr r1, [r4, #0x134]
	mov r0, r4
	strb r2, [r1, #0xa]
	ldr r2, [r4, #0x134]
	mov r1, #1
	strb r3, [r2, #0xb]
	bl StageTask__SetAnimation
	mov r0, r4
	bl SailObject_InitCommon
	add ip, r4, #0x44
	ldmia r9, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	mov r3, #0x32
	str r3, [r5, #0x118]
	ldr r1, [r4, #0x24]
	mov r0, r4
	orr r1, r1, #1
	orr r1, r1, #0x800000
	str r1, [r4, #0x24]
	add r1, r5, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r4
	mov r2, #0x2c0
	mov r3, r1
	bl SailObject_InitColliderBox
	ldr r0, [r4, #0x144]
	mov r1, #0xb
	strh r1, [r0, #0x2e]
	mov r0, #0x24000
	str r0, [r5, #0x98]
	cmp r6, #0
	movne r0, #0x140
	strne r0, [r5, #0x50]
	mov r2, #0
	ldrh r0, [sp, #0xb0]
	sub r1, r7, #0x400
	str r2, [sp, #0x60]
	str r2, [sp, #0x64]
	str r1, [sp, #0x68]
	cmp r0, #0
	beq _021838F4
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
	add r0, sp, #0x6c
	bl MTX_RotY33_
	add r0, sp, #0x60
	add r1, sp, #0x6c
	mov r2, r0
	bl MTX_MultVec33
_021838F4:
	ldr r0, =_0218C8B0
	add r3, sp, #0x24
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldmia r9, {r0, r1, r2}
	add r7, sp, #0x18
	stmia r7, {r0, r1, r2}
	add r3, sp, #0xc
	ldmia r8, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	cmp r6, #1
	bne _0218393C
	ldr r1, [sp, #0x1c]
	ldr r0, [sp, #0x10]
	rsb r1, r1, #0
	rsb r0, r0, #0
	str r1, [sp, #0x1c]
	str r0, [sp, #0x10]
_0218393C:
	add r0, sp, #0x18
	add r1, sp, #0xc
	add r2, sp, #0x24
	add r3, sp, #0x30
	bl VecMath__LookAt
	add r0, sp, #0x30
	add r1, sp, #0x6c
	bl MI_Copy36B
	add r0, sp, #0x60
	add r1, sp, #0x6c
	mov r2, r0
	bl MTX_MultVec33
	add r0, sp, #0x60
	add r3, r4, #0x98
	ldmia r0, {r0, r1, r2}
	cmp r6, #3
	stmia r3, {r0, r1, r2}
	bne _021839B0
	mov r0, #1
	str r0, [r4, #0x28]
	ldr r0, [r4, #0x98]
	ldr r2, [r4, #0xa0]
	ldr r1, [r4, #0x9c]
	mov r0, r0, asr #4
	str r0, [r5, #0x10]
	mov r0, r1, asr #4
	str r0, [r5, #0x14]
	mov r0, r2, asr #4
	str r0, [r5, #0x18]
_021839B0:
	add r0, r6, #0xff
	add r0, r0, #0xff00
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #1
	movls r0, #0x700
	ldr r5, [r4, #0x38]
	movhi r0, #0xa00
	umull r3, r2, r5, r0
	mov r1, #0
	mla r2, r5, r1, r2
	mov r1, r5, asr #0x1f
	mla r2, r1, r0, r2
	adds r3, r3, #0x800
	adc r0, r2, #0
	mov r1, r3, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	mov r0, r4
	str r1, [r4, #0x40]
	bl StageTask__InitSeqPlayer
	ldr r1, =SailHoverShell2_State
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #0x90
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Lobs a shell that falls on the target.
NONMATCH_FUNC StageTask *SailHoverShell1__Create(StageTask *parent, VecFx32 *from, VecFx32 *target, BOOL fast)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjObjectAction3dBACLoad(work, NULL, "sb_shell.bac", OBJ_DATA_GFX_NONE, OBJ_DATA_GFX_NONE, GetObjectDataWork(OBJDATAWORK_50), SailManager__GetArchive());
    ObjObjectActionAllocTexture(work, 0, 0, GetObjectFileWork(OBJDATAWORK_62));
    work->obj_2dIn3d->ani.animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS | ANIMATOR_FLAG_DISABLE_PALETTES;
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_43;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    StageTask__SetAnimation(work, 1);
    SailObject_InitCommon(work);

    work->position = *from;
    worker->score  = 200;
    work->userFlag |= 1 | 0x800000;

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x600, NULL);
    work->colliderList[0]->defPower = 11;
    worker->collider[0].atkPower    = 0x44000;
    work->moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;

    s32 time;
    if (fast)
    {
        work->gravityStrength  = 0x60;
        work->terminalVelocity = 0x2000;
        work->velocity.y       = -0x600;
        time                   = 34;
    }
    else
    {
        work->gravityStrength  = 0x30;
        work->terminalVelocity = 0x1200;
        work->velocity.y       = -0x580;
        time                   = 60;
    }

    fx32 x     = from->x - target->x;
    fx32 z     = from->z - target->z;
    fx32 speed = FX_Div(FX_Sqrt(MultiplyFX(x, x) + MultiplyFX(z, z)), FX32_FROM_WHOLE(time));

    u16 angle        = FX_Atan2Idx(target->x - from->x, target->z - from->z);
    work->velocity.x = MultiplyFX(speed, SinFX((s32)angle));
    work->velocity.z = MultiplyFX(speed, CosFX((s32)angle));
    work->scale.x = work->scale.y = work->scale.z = MultiplyFX(work->scale.x, 0xE00);

    StageTask__InitSeqPlayer(work);
    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x2A, &work->position);
    SetTaskState(work, SailHoverShell1_State);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #0xc
	mov r8, r1
	mov r7, r2
	mov r6, r3
	bl CreateStageTask_
	mov r5, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r5
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r4, r0
	mov r0, #0x32
	bl GetObjectFileWork
	mov r9, r0
	bl SailManager__GetArchive
	mov r1, #0
	stmia sp, {r1, r9}
	str r0, [sp, #8]
	ldr r2, =aSbShellBac_1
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
	mov r2, #0x1c
	ldr r0, [r1, #0xcc]
	mov r3, #7
	orr r0, r0, #0x18
	str r0, [r1, #0xcc]
	ldr r1, [r5, #0x134]
	mov r0, r5
	strb r2, [r1, #0xa]
	ldr r2, [r5, #0x134]
	mov r1, #1
	strb r3, [r2, #0xb]
	bl StageTask__SetAnimation
	mov r0, r5
	bl SailObject_InitCommon
	add ip, r5, #0x44
	ldmia r8, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	mov r3, #0xc8
	str r3, [r4, #0x118]
	ldr r1, [r5, #0x24]
	mov r0, r5
	orr r1, r1, #1
	orr r1, r1, #0x800000
	str r1, [r5, #0x24]
	add r1, r4, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r5
	mov r2, #0x600
	mov r3, r1
	bl SailObject_InitColliderBox
	ldr r0, [r5, #0x144]
	mov r1, #0xb
	strh r1, [r0, #0x2e]
	mov r0, #0x44000
	str r0, [r4, #0x98]
	ldr r0, [r5, #0x1c]
	cmp r6, #0
	orr r0, r0, #0x80
	str r0, [r5, #0x1c]
	beq _02183B74
	mov r1, #0x60
	mov r0, #0x2000
	str r1, [r5, #0xd8]
	str r0, [r5, #0xdc]
	sub r0, r0, #0x2600
	str r0, [r5, #0x9c]
	mov r4, #0x22
	b _02183B90
_02183B74:
	mov r1, #0x30
	mov r0, #0x1200
	str r1, [r5, #0xd8]
	str r0, [r5, #0xdc]
	sub r0, r0, #0x1780
	str r0, [r5, #0x9c]
	mov r4, #0x3c
_02183B90:
	ldr r3, [r8, #8]
	ldr r2, [r7, #8]
	ldr r1, [r8, #0]
	ldr r0, [r7, #0]
	sub r6, r3, r2
	sub r1, r1, r0
	smull r0, r2, r1, r1
	adds r3, r0, #0x800
	smull r1, r0, r6, r6
	adc r2, r2, #0
	adds r1, r1, #0x800
	mov r3, r3, lsr #0xc
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r3, r3, r2, lsl #20
	orr r1, r1, r0, lsl #20
	add r0, r3, r1
	bl FX_Sqrt
	mov r1, r4, lsl #0xc
	bl FX_Div
	ldr r6, [r7, #0]
	ldr r3, [r8, #0]
	mov r4, r0
	ldr r2, [r7, #8]
	ldr r1, [r8, #8]
	sub r0, r6, r3
	sub r1, r2, r1
	bl FX_Atan2Idx
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r3, r1, lsl #1
	mov r0, r0, lsl #1
	ldr r1, =FX_SinCosTable_
	mov r2, #0
	ldrsh r3, [r1, r3]
	ldrsh r0, [r1, r0]
	mov r1, #0xe00
	smull r7, r6, r4, r3
	smull r3, r0, r4, r0
	adds r7, r7, #0x800
	adc r4, r6, #0
	mov r6, r7, lsr #0xc
	orr r6, r6, r4, lsl #20
	str r6, [r5, #0x98]
	adds r3, r3, #0x800
	adc r0, r0, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r0, lsl #20
	str r3, [r5, #0xa0]
	ldr r4, [r5, #0x38]
	mov r0, r5
	mov r3, r4, asr #0x1f
	umull r7, r6, r4, r1
	mla r6, r4, r2, r6
	mla r6, r3, r1, r6
	adds r2, r7, #0x800
	adc r1, r6, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r5, #0x38]
	str r2, [r5, #0x3c]
	str r2, [r5, #0x40]
	bl StageTask__InitSeqPlayer
	ldr r0, [r5, #0x138]
	mov r1, #0x2a
	add r2, r5, #0x44
	bl SailAudio__PlaySpatialSequence
	ldr r1, =SailHoverShell1_State
	mov r0, r5
	str r1, [r5, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Drops a bomb.
NONMATCH_FUNC StageTask *SailHoverBomber__Create(StageTask *parent, VecFx32 *from)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjObjectAction3dBACLoad(work, NULL, "sb_bomber.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_36), SailManager__GetArchive());
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_43;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SailObject_InitCommon(work);

    work->position               = *from;
    worker->startEmissionColor.y = 16;
    worker->score                = 200;
    work->userFlag |= 1 | 2 | 0x800000;

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0xA00, NULL);
    work->colliderList[0]->defPower = 11;
    worker->collider[0].atkPower    = 0x34000;
    work->moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    work->gravityStrength  = 0x60;
    work->terminalVelocity = 0x2000;

    StageTask__InitSeqPlayer(work);
    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x2C, &work->position);
    SetTaskState(work, SailHoverShell1_State);
    work->scale.x = work->scale.y = work->scale.z = MultiplyFX(work->scale.x, 0xF00);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r6, r1
	bl CreateStageTask_
	mov r5, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r5
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r4, r0
	mov r0, #0x24
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbBomberBac_0
	stmia sp, {r3, r7}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r5
	bl ObjObjectAction3dBACLoad
	ldr r0, [r5, #0x134]
	mov r1, #0x1c
	strb r1, [r0, #0xa]
	ldr r1, [r5, #0x134]
	mov r2, #7
	mov r0, r5
	strb r2, [r1, #0xb]
	bl SailObject_InitCommon
	add lr, r5, #0x44
	ldmia r6, {r0, r1, r2}
	stmia lr, {r0, r1, r2}
	mov ip, #0x10
	mov r3, #0xc8
	str ip, [r4, #0x13c]
	str r3, [r4, #0x118]
	ldr r1, [r5, #0x24]
	mov r0, r5
	orr r1, r1, #3
	orr r1, r1, #0x800000
	str r1, [r5, #0x24]
	add r1, r4, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r5
	mov r2, #0xa00
	mov r3, r1
	bl SailObject_InitColliderBox
	ldr r1, [r5, #0x144]
	mov r2, #0xb
	mov r0, #0x34000
	strh r2, [r1, #0x2e]
	str r0, [r4, #0x98]
	ldr r1, [r5, #0x1c]
	mov r0, #0x60
	orr r1, r1, #0x80
	str r1, [r5, #0x1c]
	str r0, [r5, #0xd8]
	mov r0, #0x2000
	str r0, [r5, #0xdc]
	mov r0, r5
	bl StageTask__InitSeqPlayer
	ldr r0, [r5, #0x138]
	mov r1, #0x2c
	add r2, r5, #0x44
	bl SailAudio__PlaySpatialSequence
	ldr r0, =SailHoverShell1_State
	mov r1, #0
	str r0, [r5, #0xf4]
	ldr r2, [r5, #0x38]
	mov r0, #0xf00
	umull r4, r3, r2, r0
	mla r3, r2, r1, r3
	mov r1, r2, asr #0x1f
	adds r2, r4, #0x800
	mla r3, r1, r0, r3
	adc r0, r3, #0
	mov r1, r2, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r5, #0x38]
	str r1, [r5, #0x3c]
	mov r0, r5
	str r1, [r5, #0x40]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes the second kind of gun boat.
NONMATCH_FUNC StageTask *SailHoverBoat02__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_s_boat02.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_107), SailManager__GetArchive());
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);

    worker->score                = 2000;
    worker->maxHealth            = 0x14000;
    worker->health               = 0x14000;
    worker->startEmissionColor.y = 0;
    if (mapObject->viewRange != 0)
        worker->startEmissionColor.y = mapObject->viewRange;
    work->userFlag |= 2;
    worker->explosionScale = 0x2000;

    VecFx32 offset = { 0, FLOAT_TO_FX32(1.0), 0 };
    SailObject_SetCollisionOffset(work, &offset);
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x1100, NULL);

    work->scale.x = work->scale.y = work->scale.z = 0x600;

    StageTask__InitSeqPlayer(work);
    SailHoverBoat02_SetupObject(work);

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
	mov r0, #0x6b
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbSBoat02Nsbmd_2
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
	mov r0, #0x7d0
	str r0, [r5, #0x118]
	mov r0, #0x14000
	str r0, [r5, #0x120]
	str r0, [r5, #0x11c]
	mov r0, #0
	str r0, [r5, #0x13c]
	ldr r0, [r6, #0x28]
	mov r2, #0x2000
	cmp r0, #0
	strne r0, [r5, #0x13c]
	ldr r0, [r4, #0x24]
	add r1, sp, #8
	orr r0, r0, #2
	str r0, [r4, #0x24]
	str r2, [r5, #0x124]
	mov r3, #0
	mov r2, #0x1000
	mov r0, r4
	str r3, [sp, #8]
	str r2, [sp, #0xc]
	str r3, [sp, #0x10]
	bl SailObject_SetCollisionOffset
	mov r0, r4
	add r1, r5, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r4
	mov r3, r1
	mov r2, #0x1100
	bl SailObject_InitColliderBox
	mov r1, #0x600
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	mov r0, r4
	str r1, [r4, #0x40]
	bl StageTask__InitSeqPlayer
	mov r0, r4
	bl SailHoverBoat02_SetupObject
	mov r0, r4
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes the first kind of gun boat, which moves as the hover craft do.
NONMATCH_FUNC StageTask *SailHoverBoat01__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_s_boat01.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_106), SailManager__GetArchive());
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);

    worker->score     = 5000;
    worker->maxHealth = 0x48000;
    worker->health    = 0x48000;
    work->userFlag |= 2;
    worker->explosionScale = 0x4000;

    VecFx32 offset = { 0, FLOAT_TO_FX32(1.0), 0 };
    SailObject_SetCollisionOffset(work, &offset);
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x1300, NULL);

    work->scale.x = work->scale.y = work->scale.z = 0xA00;

    worker->voyagePosition.x = mapObject->voyagePosition.x < 0 ? 0x5800 : -0x5800;

    StageTask__InitSeqPlayer(work);
    SailHoverEnemy_SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x14
	mov r6, r0
	bl CreateStageTask_
	mov r5, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r5
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r4, r0
	mov r0, #0x6a
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbSBoat01Nsbmd_1
	mov r0, r5
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, [r5, #0x24]
	mov r0, r5
	orr r1, r1, #0x20000000
	str r1, [r5, #0x24]
	bl SailObject_InitCommon
	mov r0, r5
	mov r1, r6
	bl SailObject_InitFromMapObject
	ldr r1, =0x00001388
	mov r0, #0x48000
	str r1, [r4, #0x118]
	str r0, [r4, #0x120]
	str r0, [r4, #0x11c]
	ldr r1, [r5, #0x24]
	mov r0, #0x4000
	orr r1, r1, #2
	str r1, [r5, #0x24]
	str r0, [r4, #0x124]
	mov r0, #0
	str r0, [sp, #8]
	str r0, [sp, #0x10]
	mov r0, #0x1000
	str r0, [sp, #0xc]
	mov r0, r5
	add r1, sp, #8
	bl SailObject_SetCollisionOffset
	mov r0, r5
	add r1, r4, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r5
	mov r2, #0x1300
	mov r3, r1
	bl SailObject_InitColliderBox
	mov r1, #0xa00
	str r1, [r5, #0x38]
	str r1, [r5, #0x3c]
	str r1, [r5, #0x40]
	ldr r0, [r6, #0x10]
	cmp r0, #0
	movlt r0, #0x5800
	subge r0, r1, #0x6200
	str r0, [r4, #0x170]
	mov r0, r5
	bl StageTask__InitSeqPlayer
	mov r0, r5
	bl SailHoverEnemy_SetupObject
	mov r0, r5
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Fires a torpedo from over the object, led by how far ahead of the ship it is.
NONMATCH_FUNC void SailHover_SpawnTorpedoAhead(StageTask *parent)
{
#ifdef NON_MATCHING
    VecFx32 muzzle = { 0 };
    VecFx32 lead   = { 0 };

    SailManager__GetWork();
    SailObject *worker               = GetStageTaskWorker(parent, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    muzzle.x = 0;
    muzzle.y = -0x2000;
    muzzle.z = 0;

    fx32 distance = worker->voyagePosition.z - voyageManager->voyagePos;
    lead.x        = 0;
    lead.y        = -distance >> 3;
    lead.z        = distance;

    MtxFx33 rotation;
    MTX_RotY33(&rotation, SinFX((s32)parent->dir.y), CosFX((s32)parent->dir.y));
    MTX_MultVec33(&muzzle, &rotation, &muzzle);
    VEC_Add(&muzzle, &parent->position, &muzzle);
    MTX_MultVec33(&lead, &rotation, &lead);

    VecFx32 target = muzzle;
    VEC_Add(&target, &lead, &target);

    SailTorpedo2__Create(parent, &muzzle, &target, 0x700);
    EffectSailFlash__Create(&muzzle);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x48
	add r3, sp, #0x3c
	mov r2, #0
	add r1, sp, #0x30
	mov r4, r0
	str r2, [r3]
	str r2, [r3, #4]
	str r2, [r3, #8]
	str r2, [r1]
	str r2, [r1, #4]
	str r2, [r1, #8]
	bl SailManager__GetWork
	ldr r5, [r4, #0x124]
	bl SailManager__GetWork
	ldr r3, [r0, #0x98]
	mov r2, #0
	sub r0, r2, #0x2000
	str r0, [sp, #0x40]
	str r2, [sp, #0x3c]
	str r2, [sp, #0x44]
	ldr r0, [r3, #0x44]
	ldr r1, [r5, #0x178]
	ldr r3, =FX_SinCosTable_
	sub r1, r1, r0
	rsb r0, r1, #0
	mov r0, r0, asr #3
	str r0, [sp, #0x34]
	str r2, [sp, #0x30]
	str r1, [sp, #0x38]
	ldrh r1, [r4, #0x32]
	add r0, sp, #0
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r2, r1, #1
	mov r1, r1, lsl #1
	mov r2, r2, lsl #1
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	add r0, sp, #0x3c
	add r1, sp, #0
	mov r2, r0
	bl MTX_MultVec33
	add r0, sp, #0x3c
	add r1, r4, #0x44
	mov r2, r0
	bl VEC_Add
	add r0, sp, #0x30
	add r1, sp, #0
	mov r2, r0
	bl MTX_MultVec33
	add r0, sp, #0x3c
	add r3, sp, #0x24
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r3
	mov r2, r3
	add r1, sp, #0x30
	bl VEC_Add
	mov r0, r4
	add r1, sp, #0x3c
	add r2, sp, #0x24
	mov r3, #0x700
	bl SailTorpedo2__Create
	add r0, sp, #0x3c
	bl EffectSailFlash__Create
	add sp, sp, #0x48
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Fires a torpedo as above, rolled around the line ahead.
NONMATCH_FUNC void SailHover_SpawnTorpedo(StageTask *parent, u16 roll)
{
#ifdef NON_MATCHING
    VecFx32 muzzle = { 0 };
    VecFx32 lead   = { 0 };

    SailManager *manager             = SailManager__GetWork();
    SailObject *worker               = GetStageTaskWorker(parent, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    if ((manager->flags & SAILMANAGER_FLAG_1) != 0)
        return;

    muzzle.x = 0;
    muzzle.y = -0x800;
    muzzle.z = 0;

    fx32 distance = worker->voyagePosition.z - voyageManager->voyagePos;
    lead.x        = 0;
    lead.y        = -distance >> 3;
    lead.z        = distance;

    s32 speed = 0x600;
    if (roll != 0)
    {
        speed    = 0x800;
        distance = worker->voyagePosition.z - voyageManager->voyagePos;
        lead.x   = 0;
        lead.y   = -distance >> 1;
        lead.z   = distance;
    }

    MtxFx33 rotation;
    MTX_RotY33(&rotation, SinFX((s32)parent->dir.y), CosFX((s32)parent->dir.y));
    if (roll != 0)
    {
        MtxFx33 rotationZ;
        MTX_RotZ33(&rotationZ, SinFX((s32)(u16)roll), CosFX((s32)(u16)roll));
        MTX_Concat33(&rotationZ, &rotation, &rotation);
    }

    MTX_MultVec33(&muzzle, &rotation, &muzzle);
    VEC_Add(&muzzle, &parent->position, &muzzle);
    MTX_MultVec33(&lead, &rotation, &lead);

    VecFx32 target = muzzle;
    VEC_Add(&target, &lead, &target);

    StageTask *torpedo = SailTorpedo2__Create(parent, &muzzle, &target, speed);
    if (torpedo == NULL)
        return;

    torpedo->scale.x = torpedo->scale.y = torpedo->scale.z = MultiplyFX(torpedo->scale.x, 0xD00);
    EffectSailFlash__Create(&muzzle);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x6c
	add r4, sp, #0x60
	mov r3, #0
	add r2, sp, #0x54
	mov r7, r0
	mov r6, r1
	str r3, [r4]
	str r3, [r4, #4]
	str r3, [r4, #8]
	str r3, [r2]
	str r3, [r2, #4]
	str r3, [r2, #8]
	bl SailManager__GetWork
	mov r4, r0
	ldr r5, [r7, #0x124]
	bl SailManager__GetWork
	ldr r2, [r4, #0x24]
	ldr r1, [r0, #0x98]
	tst r2, #1
	addne sp, sp, #0x6c
	ldmneia sp!, {r4, r5, r6, r7, pc}
	mov r0, #0
	sub r2, r0, #0x800
	str r0, [sp, #0x60]
	str r2, [sp, #0x64]
	str r0, [sp, #0x68]
	ldr r3, [r5, #0x178]
	ldr r2, [r1, #0x44]
	cmp r6, #0
	sub r3, r3, r2
	rsb r2, r3, #0
	mov r2, r2, asr #3
	str r0, [sp, #0x54]
	str r2, [sp, #0x58]
	str r3, [sp, #0x5c]
	mov r4, #0x600
	beq _02184258
	ldr r2, [r5, #0x178]
	ldr r1, [r1, #0x44]
	mov r4, #0x800
	sub r2, r2, r1
	rsb r1, r2, #0
	mov r1, r1, asr #1
	str r0, [sp, #0x54]
	str r1, [sp, #0x58]
	str r2, [sp, #0x5c]
_02184258:
	ldrh r1, [r7, #0x32]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0x24
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r5, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r5]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	cmp r6, #0
	beq _021842CC
	mov r0, r6, lsl #0x10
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
	bl MTX_RotZ33_
	add r1, sp, #0x24
	add r0, sp, #0
	mov r2, r1
	bl MTX_Concat33
_021842CC:
	add r0, sp, #0x60
	add r1, sp, #0x24
	mov r2, r0
	bl MTX_MultVec33
	add r0, sp, #0x60
	add r1, r7, #0x44
	mov r2, r0
	bl VEC_Add
	add r0, sp, #0x54
	add r1, sp, #0x24
	mov r2, r0
	bl MTX_MultVec33
	add r0, sp, #0x60
	add r3, sp, #0x48
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r3
	mov r2, r3
	add r1, sp, #0x54
	bl VEC_Add
	mov r0, r7
	mov r3, r4
	add r1, sp, #0x60
	add r2, sp, #0x48
	bl SailTorpedo2__Create
	cmp r0, #0
	addeq sp, sp, #0x6c
	ldmeqia sp!, {r4, r5, r6, r7, pc}
	ldr r3, [r0, #0x38]
	mov r1, #0xd00
	mov r2, #0
	umull r5, r4, r3, r1
	mla r4, r3, r2, r4
	mov r2, r3, asr #0x1f
	mla r4, r2, r1, r4
	adds r3, r5, #0x800
	adc r1, r4, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r0, #0x38]
	str r2, [r0, #0x3c]
	str r2, [r0, #0x40]
	add r0, sp, #0x60
	bl EffectSailFlash__Create
	add sp, sp, #0x6c
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes a bob to be met by the hover craft.
NONMATCH_FUNC StageTask *SailHoverBob__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_bob.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_19), SailManager__GetArchive());
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);

    worker->voyagePosition.y -= 0x1800;
    worker->maxHealth = 0x4000;
    worker->health    = 0x4000;
    worker->score     = 400;
    work->userFlag |= 2;
    worker->explosionScale       = 0xC00;
    worker->startEmissionColor.y = 16;

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0xA80, NULL);
    StageTask__InitSeqPlayer(work);

    if (mapObject->voyagePosition.x < 0)
        worker->voyagePosition.x += 0x8000;
    else
        worker->voyagePosition.x -= 0x8000;

    SailHoverBob_SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r6, r0
	bl CreateStageTask_
	mov r5, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r5
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r4, r0
	mov r0, #0x13
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbBobNsbmd_1
	mov r0, r5
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, r5
	bl SailObject_InitCommon
	mov r0, r5
	mov r1, r6
	bl SailObject_InitFromMapObject
	ldr r1, [r4, #0x174]
	mov r0, #0x4000
	sub r1, r1, #0x1800
	str r1, [r4, #0x174]
	str r0, [r4, #0x120]
	str r0, [r4, #0x11c]
	mov r0, #0x190
	str r0, [r4, #0x118]
	ldr r1, [r5, #0x24]
	mov r0, #0xc00
	orr r1, r1, #2
	str r1, [r5, #0x24]
	str r0, [r4, #0x124]
	mov r0, #0x10
	str r0, [r4, #0x13c]
	mov r0, r5
	add r1, r4, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r5
	mov r2, #0xa80
	mov r3, r1
	bl SailObject_InitColliderBox
	mov r0, r5
	bl StageTask__InitSeqPlayer
	ldr r0, [r6, #0x10]
	cmp r0, #0
	ldr r0, [r4, #0x170]
	addlt r0, r0, #0x8000
	subge r0, r0, #0x8000
	str r0, [r4, #0x170]
	mov r0, r5
	bl SailHoverBob_SetupObject
	mov r0, r5
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes a bird, or a bob that behaves as one, with the move its kind asks for.
NONMATCH_FUNC StageTask *SailHoverBobBird__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    fx32 size = 0xA80;

    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    if ((mapObject->flags & SAILHOVER_MAPFLAG_BOB) != 0)
        ObjAction3dNNModelLoad(work, NULL, "sb_bob.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_19), SailManager__GetArchive());
    else
        ObjAction3dNNModelLoad(work, NULL, "sb_bird.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_22), SailManager__GetArchive());

    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);

    if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_BIG) != 0)
    {
        worker->voyagePosition.y -= 0x1800;
        worker->maxHealth = 0xE0000;
        worker->health    = 0xE0000;
        worker->score     = 9000;
        work->scale.x = work->scale.y = work->scale.z = MultiplyFX(work->scale.x, FLOAT_TO_FX32(2.0));
        size = 0x1500;

        // the giant bird takes the colors of the model with red and blue exchanged
        ObjDraw__PaletteTex__Init(GetObjectDataWork(OBJDATAWORK_22)->fileData, &worker->paletteTex);
        u16 *source = worker->paletteTex.palettePtr2;
        u16 *colors = worker->paletteTex.palettePtr1;
        for (s32 i = 0; i < NNS_G3dPlttGetRequiredSize(worker->paletteTex.texture) >> 1; i++)
        {
            u16 color = source[i];
            s32 red   = color & 0x1F;
            s32 blue  = (color & 0x7C00) >> 10;
            red ^= blue;
            blue ^= red;
            red ^= blue;
            colors[i] = red | (color & 0x3E0) | (blue << 10);
        }

        u32 colorCount = NNS_G3dPlttGetRequiredSize(worker->paletteTex.texture);
        QueueUncompressedPalette(colors, colorCount >> 1, PALETTE_MODE_TEXTURE, Asset3DSetup_GetPaletteFromIndex(worker->paletteTex.texture, 0));
    }
    else if ((mapObject->flags & SAILHOVER_MAPFLAG_BOB) != 0)
    {
        worker->voyagePosition.y -= 0x1800;
        worker->maxHealth = 0x4000;
        worker->health    = 0x4000;
        worker->score     = 400;
    }
    else
    {
        worker->voyagePosition.y -= 0x1800;
        worker->maxHealth = 0x800;
        worker->health    = 0x800;
        worker->score     = 200;
    }

    worker->startEmissionColor.y = 5;
    if (mapObject->viewRange != 0)
        worker->startEmissionColor.y = mapObject->viewRange;
    work->userFlag |= 2;
    worker->explosionScale = 0x800;

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, size, NULL);
    StageTask__InitSeqPlayer(work);

    if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_BIG) != 0)
    {
        OBS_RECT_WORK *rect = StageTask__GetCollider(work, 0);
        rect->defFlag |= 4;
        worker->collider[0].atkPower = 0x40000;
        rect->hitPower               = 20;
        SailHoverBigBird_SetupObject(work);
        return work;
    }

    switch (mapObject->type)
    {
        default:
            SailHoverBird_SetupPass(work);
            break;

        case SAILHOVER_TYPE_BIRD2:
            SailHoverBird_SetupSway(work);
            break;

        case SAILHOVER_TYPE_BIRD3:
            SailHoverBird_SetupBank(work);
            break;

        case SAILHOVER_TYPE_BIRD4:
            SailHoverBird_SetupLoop(work);
            break;

        case SAILHOVER_TYPE_BIRD5:
            SailHoverBird_SetupCross(work);
            break;
    }

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	sub sp, sp, #8
	mov r9, r0
	mov r10, #0xa80
	bl CreateStageTask_
	mov r4, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r4
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	ldr r1, [r9, #0x34]
	mov r5, r0
	tst r1, #4
	beq _021844F8
	mov r0, #0x13
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	str r6, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbBobNsbmd_1
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	b _02184524
_021844F8:
	mov r0, #0x16
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	str r6, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbBirdNsbmd_2
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
_02184524:
	mov r0, r4
	bl SailObject_InitCommon
	mov r0, r4
	mov r1, r9
	bl SailObject_InitFromMapObject
	ldr r0, [r5, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #0x20
	beq _02184644
	ldr r0, [r5, #0x174]
	mov r1, #0xe0000
	sub r0, r0, #0x1800
	str r0, [r5, #0x174]
	str r1, [r5, #0x120]
	ldr r0, =0x00002328
	str r1, [r5, #0x11c]
	str r0, [r5, #0x118]
	ldr r2, [r4, #0x38]
	mov r0, #0x800
	mov r1, r2, asr #0x1f
	mov r1, r1, lsl #0xd
	adds r3, r0, r2, lsl #13
	orr r1, r1, r2, lsr #19
	adc r0, r1, #0
	mov r1, r3, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	mov r0, #0x16
	mov r10, #0x1500
	bl GetObjectFileWork
	ldr r0, [r0, #0]
	add r1, r5, #0x18c
	bl ObjDraw__PaletteTex__Init
	ldr r0, [r5, #0x194]
	ldr r7, [r5, #0x190]
	ldr r6, [r5, #0x18c]
	mov r8, #0
	bl NNS_G3dPlttGetRequiredSize
	movs r0, r0, lsr #1
	beq _02184610
_021845CC:
	mov r2, r8, lsl #1
	ldrh r1, [r7, r2]
	add r8, r8, #1
	and r3, r1, #0x1f
	and r0, r1, #0x7c00
	eor r3, r3, r0, asr #10
	eor r0, r3, r0, asr #10
	and r1, r1, #0x3e0
	eor r3, r3, r0
	bic r1, r1, #0x1f
	orr r1, r3, r1
	orr r0, r1, r0, lsl #10
	strh r0, [r6, r2]
	ldr r0, [r5, #0x194]
	bl NNS_G3dPlttGetRequiredSize
	cmp r8, r0, lsr #1
	blo _021845CC
_02184610:
	ldr r0, [r5, #0x194]
	bl NNS_G3dPlttGetRequiredSize
	mov r7, r0
	ldr r0, [r5, #0x194]
	mov r1, #0
	bl Asset3DSetup_GetPaletteFromIndex
	mov r1, r7, lsl #0xf
	mov r1, r1, lsr #0x10
	mov r3, r0
	mov r0, r6
	mov r2, #5
	bl QueueUncompressedPalette
	b _02184690
_02184644:
	ldr r0, [r9, #0x34]
	ldr r1, [r5, #0x174]
	tst r0, #4
	beq _02184674
	sub r1, r1, #0x1800
	mov r0, #0x4000
	str r1, [r5, #0x174]
	str r0, [r5, #0x120]
	str r0, [r5, #0x11c]
	mov r0, #0x190
	str r0, [r5, #0x118]
	b _02184690
_02184674:
	sub r1, r1, #0x1800
	mov r0, #0x800
	str r1, [r5, #0x174]
	str r0, [r5, #0x120]
	str r0, [r5, #0x11c]
	mov r0, #0xc8
	str r0, [r5, #0x118]
_02184690:
	mov r0, #5
	str r0, [r5, #0x13c]
	ldr r0, [r9, #0x28]
	mov r3, #0x800
	cmp r0, #0
	strne r0, [r5, #0x13c]
	ldr r1, [r4, #0x24]
	mov r0, r4
	orr r1, r1, #2
	str r1, [r4, #0x24]
	add r1, r5, #0x28
	mov r2, #0
	str r3, [r5, #0x124]
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r4
	mov r2, r10
	mov r3, r1
	bl SailObject_InitColliderBox
	mov r0, r4
	bl StageTask__InitSeqPlayer
	ldr r0, [r5, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #0x20
	beq _02184730
	mov r0, r4
	mov r1, #0
	bl StageTask__GetCollider
	ldrh r3, [r0, #0x32]
	mov r2, #0x40000
	mov r1, #0x14
	orr r3, r3, #4
	strh r3, [r0, #0x32]
	str r2, [r5, #0x98]
	strh r1, [r0, #0x2c]
	mov r0, r4
	bl SailHoverBigBird_SetupObject
	add sp, sp, #8
	mov r0, r4
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
_02184730:
	ldrh r0, [r9, #0x30]
	sub r0, r0, #0x15
	cmp r0, #4
	addls pc, pc, r0, lsl #2
	b _02184758
_02184744:
	b _02184758
	b _02184764
	b _02184770
	b _0218477C
	b _02184788
_02184758:
	mov r0, r4
	bl SailHoverBird_SetupPass
	b _02184790
_02184764:
	mov r0, r4
	bl SailHoverBird_SetupSway
	b _02184790
_02184770:
	mov r0, r4
	bl SailHoverBird_SetupBank
	b _02184790
_0218477C:
	mov r0, r4
	bl SailHoverBird_SetupLoop
	b _02184790
_02184788:
	mov r0, r4
	bl SailHoverBird_SetupCross
_02184790:
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Starts a bob that waits for the ship to come close.
NONMATCH_FUNC void SailHoverBob_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW | DISPLAY_FLAG_DISABLE_UPDATE;
    work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION | 0x10;
    SetTaskState(work, SailHoverBob_State);
#else
    // clang-format off
	ldr r2, [r0, #0x20]
	ldr r1, =SailHoverBob_State
	orr r2, r2, #0x20
	orr r2, r2, #0x1000
	str r2, [r0, #0x20]
	ldr r2, [r0, #0x18]
	orr r2, r2, #0x12
	str r2, [r0, #0x18]
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Waits until the ship is near, then shows itself.
NONMATCH_FUNC void SailHoverBob_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker               = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    work->dir.y = worker->objectAngle;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);

    if (worker->voyagePosition.z - voyageManager->voyagePos < 0xC000)
        SailHoverEnemy_StartOvertake(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r4, r0
	ldr r5, [r4, #0x124]
	bl SailManager__GetWork
	add r1, r5, #0x100
	ldr r6, [r0, #0x98]
	ldrh r1, [r1, #0x6e]
	mov r0, r4
	strh r1, [r4, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r4
	bl SailObject_HandleVoyageVelocity
	ldr r1, [r5, #0x178]
	ldr r0, [r6, #0x44]
	sub r0, r1, r0
	cmp r0, #0xc000
	ldmgeia sp!, {r4, r5, r6, pc}
	mov r0, r4
	bl SailHoverEnemy_StartOvertake
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Starts an enemy that waits for the ship to come close.
NONMATCH_FUNC void SailHoverEnemy_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW | DISPLAY_FLAG_DISABLE_UPDATE;
    work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION | 0x10;
    SetTaskState(work, SailHoverEnemy_State_Wait);
#else
    // clang-format off
	ldr r2, [r0, #0x20]
	ldr r1, =SailHoverEnemy_State_Wait
	orr r2, r2, #0x20
	orr r2, r2, #0x1000
	str r2, [r0, #0x20]
	ldr r2, [r0, #0x18]
	orr r2, r2, #0x12
	str r2, [r0, #0x18]
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Waits until the ship is near, then makes the move of its kind.
NONMATCH_FUNC void SailHoverEnemy_State_Wait(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker               = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    work->dir.y = worker->objectAngle;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);

    if (worker->voyagePosition.z - voyageManager->voyagePos < 0x8000)
    {
        switch (worker->objectRef->type)
        {
            case SAILHOVER_TYPE_HOVER2:
                SailHoverEnemy_StartSurge(work);
                break;

            case SAILHOVER_TYPE_BOAT01_HELD:
                SailHoverEnemy_StartPassBy(work);
                break;

            default:
                SailHoverEnemy_StartDrift(work);
                break;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r4, r0
	ldr r5, [r4, #0x124]
	bl SailManager__GetWork
	add r1, r5, #0x100
	ldr r6, [r0, #0x98]
	ldrh r1, [r1, #0x6e]
	mov r0, r4
	strh r1, [r4, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r4
	bl SailObject_HandleVoyageVelocity
	ldr r1, [r5, #0x178]
	ldr r0, [r6, #0x44]
	sub r0, r1, r0
	cmp r0, #0x8000
	ldmgeia sp!, {r4, r5, r6, pc}
	ldr r0, [r5, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #0xf
	beq _021848B8
	cmp r0, #0x13
	mov r0, r4
	beq _021848C4
	bl SailHoverEnemy_StartDrift
	ldmia sp!, {r4, r5, r6, pc}
_021848B8:
	mov r0, r4
	bl SailHoverEnemy_StartSurge
	ldmia sp!, {r4, r5, r6, pc}
_021848C4:
	bl SailHoverEnemy_StartPassBy
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Shows the enemy and lets it drift from side to side.
NONMATCH_FUNC void SailHoverEnemy_StartDrift(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_UPDATE;
    work->flag &= ~0x10;
    work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    work->userFlag |= 1;
    SetTaskState(work, SailHoverEnemy_State_Drift);

    worker->voyageVelocity.z = 0x800;
#else
    // clang-format off
	ldr r1, [r0, #0x20]
	ldr ip, [r0, #0x124]
	bic r1, r1, #0x20
	bic r1, r1, #0x1000
	str r1, [r0, #0x20]
	ldr r1, [r0, #0x18]
	ldr r2, =SailHoverEnemy_State_Drift
	bic r1, r1, #0x10
	bic r1, r1, #2
	str r1, [r0, #0x18]
	ldr r3, [r0, #0x24]
	mov r1, #0x800
	orr r3, r3, #1
	str r3, [r0, #0x24]
	str r2, [r0, #0xf4]
	str r1, [ip, #0x184]
	bx lr
// clang-format on
#endif
}

// Drifts across the course, firing once, and goes after a while.
NONMATCH_FUNC void SailHoverEnemy_State_Drift(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    u32 shotTime = 56;
    if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_EARLY) != 0)
        shotTime = 32;

    worker->voyageVelocity.x = SinFX((s32)(u16)(work->userWork << 9)) >> 2;
    if (worker->objectRef->voyagePosition.x < 0)
        worker->voyageVelocity.x = -worker->voyageVelocity.x;

    if (work->userWork > 8 && work->userWork < 72)
    {
        worker->voyageVelocity.z = ObjSpdDownSet(worker->voyageVelocity.z, 0x14);

        if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_ATTACK) != 0 || worker->objectRef->viewRange != 0)
        {
            if (worker->field_128 == 0 && work->userWork == shotTime)
                worker->field_128 = sSailHoverShotDelays[worker->startEmissionColor.y];
        }
    }
    else if (work->userWork >= 72)
    {
        worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, 0x48, 0xC00);
    }

    if (worker->field_128 != 0)
    {
        worker->voyageVelocity.x = 0;
        worker->field_128--;
        SailHover_Attack(work, worker->field_128);
    }

    work->dir.y = worker->objectAngle;
    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    if (worker->field_128 == 0)
        work->userWork++;

    if (work->userWork > 178)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	ldr r0, [r4, #0x164]
	ldr r1, =FX_SinCosTable_
	ldr r0, [r0, #0x34]
	mov r5, #0x38
	tst r0, #8
	ldr r0, [r6, #0x28]
	movne r5, #0x20
	mov r0, r0, lsl #0x19
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r0, [r1, r0]
	mov r0, r0, asr #2
	str r0, [r4, #0x17c]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x10]
	cmp r0, #0
	ldrlt r0, [r4, #0x17c]
	rsblt r0, r0, #0
	strlt r0, [r4, #0x17c]
	ldr r0, [r6, #0x28]
	cmp r0, #8
	bls _021849E0
	cmp r0, #0x48
	bhs _021849E0
	ldr r0, [r4, #0x184]
	mov r1, #0x14
	bl ObjSpdDownSet
	str r0, [r4, #0x184]
	ldr r1, [r4, #0x164]
	ldr r0, [r1, #0x34]
	tst r0, #2
	ldreq r0, [r1, #0x28]
	cmpeq r0, #0
	beq _021849FC
	ldr r0, [r4, #0x128]
	cmp r0, #0
	ldreq r0, [r6, #0x28]
	cmpeq r0, r5
	bne _021849FC
	ldr r1, [r4, #0x13c]
	ldr r0, =_0218C8C8
	ldrb r0, [r0, r1]
	str r0, [r4, #0x128]
	b _021849FC
_021849E0:
	cmp r0, #0x48
	blo _021849FC
	ldr r0, [r4, #0x184]
	mov r1, #0x48
	mov r2, #0xc00
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
_021849FC:
	ldr r0, [r4, #0x128]
	cmp r0, #0
	beq _02184A24
	mov r0, #0
	str r0, [r4, #0x17c]
	ldr r1, [r4, #0x128]
	mov r0, r6
	sub r1, r1, #1
	str r1, [r4, #0x128]
	bl SailHover_Attack
_02184A24:
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r6
	strh r1, [r6, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r6
	bl SailObject_Oscillate
	mov r0, r6
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x128]
	cmp r0, #0
	ldreq r0, [r6, #0x28]
	addeq r0, r0, #1
	streq r0, [r6, #0x28]
	ldr r0, [r6, #0x28]
	cmp r0, #0xb2
	ldrhi r0, [r6, #0x18]
	orrhi r0, r0, #4
	strhi r0, [r6, #0x18]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Shows the enemy and lets it surge forward and back.
NONMATCH_FUNC void SailHoverEnemy_StartSurge(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_UPDATE;
    work->flag &= ~0x10;
    work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    work->userFlag |= 1;
    SetTaskState(work, SailHoverEnemy_State_Surge);

    worker->voyageVelocity.z = 0x800;
    worker->voyageVelocity.x = 0x180;
    if (worker->objectRef->voyagePosition.x < 0)
        worker->voyageVelocity.x = -worker->voyageVelocity.x;
#else
    // clang-format off
	ldr r2, [r0, #0x20]
	ldr r1, [r0, #0x124]
	bic r2, r2, #0x20
	bic r2, r2, #0x1000
	str r2, [r0, #0x20]
	ldr r2, [r0, #0x18]
	ldr r3, =SailHoverEnemy_State_Surge
	bic r2, r2, #0x10
	bic r2, r2, #2
	str r2, [r0, #0x18]
	ldr ip, [r0, #0x24]
	mov r2, #0x800
	orr ip, ip, #1
	str ip, [r0, #0x24]
	str r3, [r0, #0xf4]
	str r2, [r1, #0x184]
	mov r0, #0x180
	str r0, [r1, #0x17c]
	ldr r0, [r1, #0x164]
	ldr r0, [r0, #0x10]
	cmp r0, #0
	ldrlt r0, [r1, #0x17c]
	rsblt r0, r0, #0
	strlt r0, [r1, #0x17c]
	bx lr
// clang-format on
#endif
}

// Weaves ahead of the ship, holding still while it fires.
NONMATCH_FUNC void SailHoverEnemy_State_Surge(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    u32 shotTime = 64;
    if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_EARLY) != 0)
        shotTime = 32;

    worker->voyageVelocity.z = CosFX((s32)(u16)(work->userWork << 8)) >> 1;

    fx32 sideways = worker->voyageVelocity.x;

    if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_ATTACK) != 0 || worker->objectRef->viewRange != 0)
    {
        if (worker->field_128 == 0 && work->userWork == shotTime)
            worker->field_128 = sSailHoverShotDelays[worker->startEmissionColor.y];
    }

    if (worker->field_128 != 0)
    {
        worker->voyageVelocity.x = 0;
        worker->field_128--;
        SailHover_Attack(work, worker->field_128);
    }

    work->dir.y = worker->objectAngle;
    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    worker->voyageVelocity.x = sideways;

    if (worker->field_128 == 0)
        work->userWork++;

    if (work->userWork > 136)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	ldr r1, [r4, #0x164]
	ldr r2, =FX_SinCosTable_
	ldr r1, [r1, #0x34]
	mov r0, #0x40
	tst r1, #8
	ldr r1, [r6, #0x28]
	movne r0, #0x20
	mov r1, r1, lsl #0x18
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r1, r1, #1
	mov r1, r1, lsl #1
	ldrsh r1, [r2, r1]
	mov r1, r1, asr #1
	str r1, [r4, #0x184]
	ldr r2, [r4, #0x164]
	ldr r5, [r4, #0x17c]
	ldr r1, [r2, #0x34]
	tst r1, #2
	ldreq r1, [r2, #0x28]
	cmpeq r1, #0
	beq _02184B7C
	ldr r1, [r4, #0x128]
	cmp r1, #0
	ldreq r1, [r6, #0x28]
	cmpeq r1, r0
	bne _02184B7C
	ldr r1, [r4, #0x13c]
	ldr r0, =_0218C8C8
	ldrb r0, [r0, r1]
	str r0, [r4, #0x128]
_02184B7C:
	ldr r0, [r4, #0x128]
	cmp r0, #0
	beq _02184BA4
	mov r0, #0
	str r0, [r4, #0x17c]
	ldr r1, [r4, #0x128]
	mov r0, r6
	sub r1, r1, #1
	str r1, [r4, #0x128]
	bl SailHover_Attack
_02184BA4:
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r6
	strh r1, [r6, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r6
	bl SailObject_Oscillate
	mov r0, r6
	bl SailObject_HandleVoyageVelocity
	str r5, [r4, #0x17c]
	ldr r0, [r4, #0x128]
	cmp r0, #0
	ldreq r0, [r6, #0x28]
	addeq r0, r0, #1
	streq r0, [r6, #0x28]
	ldr r0, [r6, #0x28]
	cmp r0, #0x88
	ldrhi r0, [r6, #0x18]
	orrhi r0, r0, #4
	strhi r0, [r6, #0x18]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Shows the enemy as it overtakes the ship.
NONMATCH_FUNC void SailHoverEnemy_StartOvertake(StageTask *work)
{
#ifdef NON_MATCHING
    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_UPDATE;
    work->flag &= ~0x10;
    work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    work->userFlag |= 1;
    SetTaskState(work, SailHoverEnemy_State_Overtake);
#else
    // clang-format off
	ldr r2, [r0, #0x20]
	ldr r1, =SailHoverEnemy_State_Overtake
	bic r2, r2, #0x20
	bic r2, r2, #0x1000
	str r2, [r0, #0x20]
	ldr r2, [r0, #0x18]
	bic r2, r2, #0x10
	bic r2, r2, #2
	str r2, [r0, #0x18]
	ldr r2, [r0, #0x24]
	orr r2, r2, #1
	str r2, [r0, #0x24]
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Swings out past the ship, slowing, and fires once.
NONMATCH_FUNC void SailHoverEnemy_State_Overtake(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    worker->voyageVelocity.x = MultiplyFX(CosFX((s32)(u16)(work->userWork << 8)), 0x2E0);
    worker->voyageVelocity.z = -SinFX((s32)(u16)(work->userWork << 8)) >> 1;
    if (worker->objectRef->voyagePosition.x < 0)
        worker->voyageVelocity.x = -worker->voyageVelocity.x;

    fx32 height = worker->voyageVelocity.y;
    if (work->userWork > 20)
        worker->voyageVelocity.y = ObjSpdUpSet(worker->voyageVelocity.y, -0x28, 0x400);

    if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_ATTACK) != 0 || worker->objectRef->viewRange != 0)
    {
        if (worker->field_128 == 0 && work->userWork == 44)
            worker->field_128 = sSailHoverShotDelays[worker->startEmissionColor.y];
    }

    if (worker->field_128 != 0)
    {
        worker->voyageVelocity.x = 0;
        worker->voyageVelocity.y = 0;
        worker->voyageVelocity.z = 0;
        worker->field_128--;
        SailHover_Attack(work, worker->field_128);
    }

    work->dir.y = worker->objectAngle;
    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    if (worker->field_128 != 0)
        worker->voyageVelocity.y = height;
    else
        work->userWork++;

    if (work->userWork > 136)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	ldr r1, [r6, #0x28]
	ldr r0, =FX_SinCosTable_
	mov r1, r1, lsl #0x18
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r1, r1, #1
	mov r1, r1, lsl #1
	ldrsh r3, [r0, r1]
	mov r1, #0x2e0
	mov r2, #0
	umull ip, r5, r3, r1
	mla r5, r3, r2, r5
	mov r2, r3, asr #0x1f
	mla r5, r2, r1, r5
	adds ip, ip, #0x800
	adc r1, r5, #0
	mov r2, ip, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4, #0x17c]
	ldr r1, [r6, #0x28]
	mov r1, r1, lsl #0x18
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #2
	ldrsh r0, [r0, r1]
	rsb r0, r0, #0
	mov r0, r0, asr #1
	str r0, [r4, #0x184]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x10]
	cmp r0, #0
	ldrlt r0, [r4, #0x17c]
	rsblt r0, r0, #0
	strlt r0, [r4, #0x17c]
	ldr r0, [r6, #0x28]
	ldr r5, [r4, #0x180]
	cmp r0, #0x14
	bls _02184D0C
	mov r0, r5
	mvn r1, #0x27
	mov r2, #0x400
	bl ObjSpdUpSet
	str r0, [r4, #0x180]
_02184D0C:
	ldr r1, [r4, #0x164]
	ldr r0, [r1, #0x34]
	tst r0, #2
	ldreq r0, [r1, #0x28]
	cmpeq r0, #0
	beq _02184D48
	ldr r0, [r4, #0x128]
	cmp r0, #0
	ldreq r0, [r6, #0x28]
	cmpeq r0, #0x2c
	bne _02184D48
	ldr r1, [r4, #0x13c]
	ldr r0, =_0218C8C8
	ldrb r0, [r0, r1]
	str r0, [r4, #0x128]
_02184D48:
	ldr r0, [r4, #0x128]
	cmp r0, #0
	beq _02184D78
	mov r0, #0
	str r0, [r4, #0x17c]
	str r0, [r4, #0x180]
	str r0, [r4, #0x184]
	ldr r1, [r4, #0x128]
	mov r0, r6
	sub r1, r1, #1
	str r1, [r4, #0x128]
	bl SailHover_Attack
_02184D78:
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r6
	strh r1, [r6, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r6
	bl SailObject_Oscillate
	mov r0, r6
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x128]
	cmp r0, #0
	strne r5, [r4, #0x180]
	bne _02184DB8
	ldr r0, [r6, #0x28]
	add r0, r0, #1
	str r0, [r6, #0x28]
_02184DB8:
	ldr r0, [r6, #0x28]
	cmp r0, #0x88
	ldrhi r0, [r6, #0x18]
	orrhi r0, r0, #4
	strhi r0, [r6, #0x18]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// The frames of an attack are counted down in startEmissionColor.z while the object keeps still.
#define SailHoverBird_Attack(work, worker, shotTime)                                                                                                                              \
    VecFx32 velocity;                                                                                                                                                             \
    if (((worker)->objectRef->flags & SAILHOVER_MAPFLAG_ATTACK) != 0 || (worker)->objectRef->viewRange != 0)                                                                       \
    {                                                                                                                                                                             \
        if ((worker)->startEmissionColor.z == 0 && (worker)->field_128 == (shotTime))                                                                                             \
            (worker)->startEmissionColor.z = sSailHoverShotDelays[(worker)->startEmissionColor.y];                                                                                \
                                                                                                                                                                                  \
        if ((worker)->startEmissionColor.z != 0)                                                                                                                                  \
        {                                                                                                                                                                         \
            velocity = (worker)->voyageVelocity;                                                                                                                                  \
            (worker)->startEmissionColor.z--;                                                                                                                                     \
            if ((worker)->startEmissionColor.z != 0)                                                                                                                              \
            {                                                                                                                                                                     \
                (worker)->voyageVelocity.x = 0;                                                                                                                                   \
                (worker)->voyageVelocity.y = 0;                                                                                                                                   \
                (worker)->voyageVelocity.z = 0;                                                                                                                                   \
            }                                                                                                                                                                     \
            SailHover_Attack((work), (worker)->startEmissionColor.z);                                                                                                             \
        }                                                                                                                                                                         \
    }

// ...and once the object has moved, its speed is given back, or the count of frames goes on.
#define SailHoverBird_Move(work, worker)                                                                                                                                          \
    SailObject_ApplyRotation(work);                                                                                                                                               \
    SailObject_Oscillate(work);                                                                                                                                                   \
    SailObject_HandleVoyageVelocity(work);                                                                                                                                        \
    if ((worker)->startEmissionColor.z == 0)                                                                                                                                      \
        (worker)->field_128++;                                                                                                                                                    \
    else                                                                                                                                                                          \
        (worker)->voyageVelocity = velocity;

// Starts a bird that comes at the ship and veers off.
NONMATCH_FUNC void SailHoverBird_SetupPass(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->userWork           = 0;
    worker->voyageVelocity.z = -FLOAT_TO_FX32(1.0);
    SetTaskState(work, SailHoverBird_State_Pass);
    work->userFlag |= 1;
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	mov r1, #0
	str r1, [r0, #0x28]
	sub r2, r1, #0x1000
	ldr r1, =SailHoverBird_State_Pass
	str r2, [r3, #0x184]
	str r1, [r0, #0xf4]
	ldr r1, [r0, #0x24]
	orr r1, r1, #1
	str r1, [r0, #0x24]
	bx lr
// clang-format on
#endif
}

// Flies at the ship, then turns aside.
NONMATCH_FUNC void SailHoverBird_State_Pass(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    s32 shotTime = 56;
    if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_EARLY) != 0)
        shotTime = 8;

    if (worker->field_128 > 58)
    {
        worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, 0xCC, FLOAT_TO_FX32(1.0));

        if (worker->objectRef->voyagePosition.x < 0)
        {
            work->userWork += 0x400;
            if (work->userWork > 0x8000)
                work->userWork = 0x8000;
        }
        else
        {
            work->userWork -= 0x400;
            if (work->userWork < (u32)-0x8000)
                work->userWork = -0x8000;
        }

        worker->voyageVelocity.x = SinFX((s32)(u16)work->userWork) >> 2;
        if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_STRONG) == 0)
            worker->voyageVelocity.x >>= 1;
    }

    SailHoverBird_Attack(work, worker, shotTime);

    work->dir.y = worker->objectAngle + work->userWork;
    SailHoverBird_Move(work, worker);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	ldr r0, [r4, #0x164]
	mov r5, #0x38
	ldr r0, [r0, #0x34]
	tst r0, #8
	ldr r0, [r4, #0x128]
	movne r5, #8
	cmp r0, #0x3a
	ble _02184EDC
	ldr r0, [r4, #0x184]
	mov r1, #0xcc
	mov r2, #0x1000
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x10]
	cmp r0, #0
	bge _02184E7C
	ldr r0, [r6, #0x28]
	add r0, r0, #0x400
	str r0, [r6, #0x28]
	cmp r0, #0x8000
	movhi r0, #0x8000
	strhi r0, [r6, #0x28]
	b _02184E98
_02184E7C:
	ldr r1, [r6, #0x28]
	mov r0, #0x8000
	sub r1, r1, #0x400
	rsb r0, r0, #0
	str r1, [r6, #0x28]
	cmp r1, r0
	strlo r0, [r6, #0x28]
_02184E98:
	ldr r0, [r6, #0x28]
	ldr r1, =FX_SinCosTable_
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r0, [r1, r0]
	mov r0, r0, asr #2
	str r0, [r4, #0x17c]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #1
	ldreq r0, [r4, #0x17c]
	moveq r0, r0, asr #1
	streq r0, [r4, #0x17c]
_02184EDC:
	ldr r1, [r4, #0x164]
	ldr r0, [r1, #0x34]
	tst r0, #2
	ldreq r0, [r1, #0x28]
	cmpeq r0, #0
	beq _02184F60
	ldr r0, [r4, #0x140]
	cmp r0, #0
	ldreq r0, [r4, #0x128]
	cmpeq r0, r5
	bne _02184F18
	ldr r1, [r4, #0x13c]
	ldr r0, =_0218C8C8
	ldrb r0, [r0, r1]
	str r0, [r4, #0x140]
_02184F18:
	ldr r0, [r4, #0x140]
	cmp r0, #0
	beq _02184F60
	add r0, r4, #0x17c
	add r3, sp, #0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r4, #0x140]
	subs r0, r0, #1
	str r0, [r4, #0x140]
	beq _02184F54
	mov r0, #0
	str r0, [r4, #0x17c]
	str r0, [r4, #0x180]
	str r0, [r4, #0x184]
_02184F54:
	ldr r1, [r4, #0x140]
	mov r0, r6
	bl SailHover_Attack
_02184F60:
	add r0, r4, #0x100
	ldrh r2, [r0, #0x6e]
	ldr r1, [r6, #0x28]
	mov r0, r6
	add r1, r2, r1
	strh r1, [r6, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r6
	bl SailObject_Oscillate
	mov r0, r6
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x140]
	cmp r0, #0
	bne _02184FAC
	ldr r0, [r4, #0x128]
	add sp, sp, #0xc
	add r0, r0, #1
	str r0, [r4, #0x128]
	ldmia sp!, {r3, r4, r5, r6, pc}
_02184FAC:
	add r0, sp, #0
	add r3, r4, #0x17c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Starts a bird that sways as it comes.
NONMATCH_FUNC void SailHoverBird_SetupSway(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->userWork           = 0;
    worker->voyageVelocity.z = -0xD00;
    SetTaskState(work, SailHoverBird_State_Sway);
    work->userFlag |= 1;
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	mov r1, #0
	str r1, [r0, #0x28]
	sub r2, r1, #0xd00
	ldr r1, =SailHoverBird_State_Sway
	str r2, [r3, #0x184]
	str r1, [r0, #0xf4]
	ldr r1, [r0, #0x24]
	orr r1, r1, #1
	str r1, [r0, #0x24]
	bx lr
// clang-format on
#endif
}

// Sways from side to side, banking as it goes.
NONMATCH_FUNC void SailHoverBird_State_Sway(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    s32 shotTime = 60;
    if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_EARLY) != 0)
        shotTime = 10;

    fx32 bank = SinFX((s32)(u16)(worker->field_128 << 10));
    fx32 side = SinFX((s32)(u16)bank);

    work->userWork           = bank;
    worker->voyageVelocity.x = side;
    if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_STRONG) == 0)
        worker->voyageVelocity.x >>= 1;
    if (worker->objectRef->voyagePosition.x < 0)
        worker->voyageVelocity.x = -worker->voyageVelocity.x;

    SailHoverBird_Attack(work, worker, shotTime);

    work->dir.z = work->userWork;
    work->dir.y = worker->objectAngle;
    SailHoverBird_Move(work, worker);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r1, [r4, #0x164]
	ldr r3, =FX_SinCosTable_
	ldr r1, [r1, #0x34]
	mov r0, #0x3c
	tst r1, #8
	ldr r1, [r4, #0x128]
	movne r0, #0xa
	mov r1, r1, lsl #0x1a
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #2
	ldrsh r2, [r3, r1]
	mov r1, r2, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #2
	ldrsh r1, [r3, r1]
	str r2, [r5, #0x28]
	str r1, [r4, #0x17c]
	ldr r1, [r4, #0x164]
	ldr r1, [r1, #0x34]
	tst r1, #1
	ldreq r1, [r4, #0x17c]
	moveq r1, r1, asr #1
	streq r1, [r4, #0x17c]
	ldr r1, [r4, #0x164]
	ldr r1, [r1, #0x10]
	cmp r1, #0
	ldrlt r1, [r4, #0x17c]
	rsblt r1, r1, #0
	strlt r1, [r4, #0x17c]
	ldr r2, [r4, #0x164]
	ldr r1, [r2, #0x34]
	tst r1, #2
	ldreq r1, [r2, #0x28]
	cmpeq r1, #0
	beq _02185120
	ldr r1, [r4, #0x140]
	cmp r1, #0
	ldreq r1, [r4, #0x128]
	cmpeq r1, r0
	bne _021850D8
	ldr r1, [r4, #0x13c]
	ldr r0, =_0218C8C8
	ldrb r0, [r0, r1]
	str r0, [r4, #0x140]
_021850D8:
	ldr r0, [r4, #0x140]
	cmp r0, #0
	beq _02185120
	add r0, r4, #0x17c
	add r3, sp, #0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r4, #0x140]
	subs r0, r0, #1
	str r0, [r4, #0x140]
	beq _02185114
	mov r0, #0
	str r0, [r4, #0x17c]
	str r0, [r4, #0x180]
	str r0, [r4, #0x184]
_02185114:
	ldr r1, [r4, #0x140]
	mov r0, r5
	bl SailHover_Attack
_02185120:
	ldr r1, [r5, #0x28]
	add r0, r4, #0x100
	strh r1, [r5, #0x34]
	ldrh r1, [r0, #0x6e]
	mov r0, r5
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_Oscillate
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x140]
	cmp r0, #0
	bne _0218516C
	ldr r0, [r4, #0x128]
	add sp, sp, #0xc
	add r0, r0, #1
	str r0, [r4, #0x128]
	ldmia sp!, {r4, r5, pc}
_0218516C:
	add r0, sp, #0
	add r3, r4, #0x17c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Starts a bird that banks to one side.
NONMATCH_FUNC void SailHoverBird_SetupBank(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->userWork           = 0;
    worker->voyageVelocity.z = -0xE00;
    SetTaskState(work, SailHoverBird_State_Bank);
    work->userFlag |= 1;
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	mov r1, #0
	str r1, [r0, #0x28]
	sub r2, r1, #0xe00
	ldr r1, =SailHoverBird_State_Bank
	str r2, [r3, #0x184]
	str r1, [r0, #0xf4]
	ldr r1, [r0, #0x24]
	orr r1, r1, #1
	str r1, [r0, #0x24]
	bx lr
// clang-format on
#endif
}

// Banks away after a while.
NONMATCH_FUNC void SailHoverBird_State_Bank(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    s32 shotTime = 70;
    if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_EARLY) != 0)
        shotTime = 12;

    if (worker->field_128 > 36)
    {
        if (worker->objectRef->voyagePosition.x > 0)
        {
            work->userWork += 0x80;
            if (work->userWork > 0x2000)
                work->userWork = 0x2000;
        }
        else
        {
            work->userWork -= 0x80;
            if (work->userWork < (u32)-0x2000)
                work->userWork = -0x2000;
        }

        worker->voyageVelocity.x = -SinFX((s32)(u16)work->userWork) >> 1;
    }

    SailHoverBird_Attack(work, worker, shotTime);

    work->dir.z = work->userWork;
    work->dir.y = worker->objectAngle;
    SailHoverBird_Move(work, worker);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r2, [r4, #0x164]
	mov r0, #0x46
	ldr r1, [r2, #0x34]
	tst r1, #8
	ldr r1, [r4, #0x128]
	movne r0, #0xc
	cmp r1, #0x24
	ble _02185264
	ldr r1, [r2, #0x10]
	cmp r1, #0
	ble _02185218
	ldr r1, [r5, #0x28]
	add r1, r1, #0x80
	str r1, [r5, #0x28]
	cmp r1, #0x2000
	movhi r1, #0x2000
	strhi r1, [r5, #0x28]
	b _02185234
_02185218:
	ldr r2, [r5, #0x28]
	mov r1, #0x2000
	sub r2, r2, #0x80
	rsb r1, r1, #0
	str r2, [r5, #0x28]
	cmp r2, r1
	strlo r1, [r5, #0x28]
_02185234:
	ldr r1, [r5, #0x28]
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #2
	ldrsh r1, [r2, r1]
	rsb r1, r1, #0
	mov r1, r1, asr #1
	str r1, [r4, #0x17c]
_02185264:
	ldr r2, [r4, #0x164]
	ldr r1, [r2, #0x34]
	tst r1, #2
	ldreq r1, [r2, #0x28]
	cmpeq r1, #0
	beq _021852E8
	ldr r1, [r4, #0x140]
	cmp r1, #0
	ldreq r1, [r4, #0x128]
	cmpeq r1, r0
	bne _021852A0
	ldr r1, [r4, #0x13c]
	ldr r0, =_0218C8C8
	ldrb r0, [r0, r1]
	str r0, [r4, #0x140]
_021852A0:
	ldr r0, [r4, #0x140]
	cmp r0, #0
	beq _021852E8
	add r0, r4, #0x17c
	add r3, sp, #0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r4, #0x140]
	subs r0, r0, #1
	str r0, [r4, #0x140]
	beq _021852DC
	mov r0, #0
	str r0, [r4, #0x17c]
	str r0, [r4, #0x180]
	str r0, [r4, #0x184]
_021852DC:
	ldr r1, [r4, #0x140]
	mov r0, r5
	bl SailHover_Attack
_021852E8:
	ldr r1, [r5, #0x28]
	add r0, r4, #0x100
	strh r1, [r5, #0x34]
	ldrh r1, [r0, #0x6e]
	mov r0, r5
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_Oscillate
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x140]
	cmp r0, #0
	bne _02185334
	ldr r0, [r4, #0x128]
	add sp, sp, #0xc
	add r0, r0, #1
	str r0, [r4, #0x128]
	ldmia sp!, {r4, r5, pc}
_02185334:
	add r0, sp, #0
	add r3, r4, #0x17c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Starts a bird that loops.
NONMATCH_FUNC void SailHoverBird_SetupLoop(StageTask *work)
{
#ifdef NON_MATCHING
    work->userWork = 0;
    SetTaskState(work, SailHoverBird_State_Loop);
    work->userFlag |= 1;
#else
    // clang-format off
	mov r2, #0
	ldr r1, =SailHoverBird_State_Loop
	str r2, [r0, #0x28]
	str r1, [r0, #0xf4]
	ldr r1, [r0, #0x24]
	orr r1, r1, #1
	str r1, [r0, #0x24]
	bx lr
// clang-format on
#endif
}

// Turns a full circle.
NONMATCH_FUNC void SailHoverBird_State_Loop(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    s32 shotTime = 104;
    if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_EARLY) != 0)
        shotTime = 52;

    if (worker->field_128 > 52)
    {
        if (worker->objectRef->voyagePosition.x < 0)
        {
            work->userWork += 0x400;
            if (work->userWork > 0x10000)
                work->userWork = 0x10000;
        }
        else
        {
            work->userWork -= 0x400;
            if (work->userWork < (u32)-0x10000)
                work->userWork = -0x10000;
        }
    }

    worker->voyageVelocity.z = -CosFX((s32)(u16)work->userWork);
    worker->voyageVelocity.x = SinFX((s32)(u16)work->userWork) >> 2;

    SailHoverBird_Attack(work, worker, shotTime);

    work->dir.y = worker->objectAngle + work->userWork;
    SailHoverBird_Move(work, worker);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r2, [r4, #0x164]
	mov r1, #0x68
	ldr r0, [r2, #0x34]
	tst r0, #8
	ldr r0, [r4, #0x128]
	movne r1, #0x34
	cmp r0, #0x34
	ble _021853F0
	ldr r0, [r2, #0x10]
	cmp r0, #0
	bge _021853D4
	ldr r0, [r5, #0x28]
	add r0, r0, #0x400
	str r0, [r5, #0x28]
	cmp r0, #0x10000
	movhi r0, #0x10000
	strhi r0, [r5, #0x28]
	b _021853F0
_021853D4:
	ldr r2, [r5, #0x28]
	mov r0, #0x10000
	sub r2, r2, #0x400
	rsb r0, r0, #0
	str r2, [r5, #0x28]
	cmp r2, r0
	strlo r0, [r5, #0x28]
_021853F0:
	ldr r2, [r5, #0x28]
	ldr r0, =FX_SinCosTable_
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	mov r2, r2, asr #4
	mov r2, r2, lsl #1
	add r2, r2, #1
	mov r2, r2, lsl #1
	ldrsh r2, [r0, r2]
	rsb r2, r2, #0
	str r2, [r4, #0x184]
	ldr r2, [r5, #0x28]
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	mov r2, r2, asr #4
	mov r2, r2, lsl #2
	ldrsh r0, [r0, r2]
	mov r0, r0, asr #2
	str r0, [r4, #0x17c]
	ldr r2, [r4, #0x164]
	ldr r0, [r2, #0x34]
	tst r0, #2
	ldreq r0, [r2, #0x28]
	cmpeq r0, #0
	beq _021854D0
	ldr r0, [r4, #0x140]
	cmp r0, #0
	ldreq r0, [r4, #0x128]
	cmpeq r0, r1
	bne _02185488
	ldr r1, [r4, #0x13c]
	ldr r0, =_0218C8C8
	ldrb r0, [r0, r1]
	str r0, [r4, #0x140]
_02185488:
	ldr r0, [r4, #0x140]
	cmp r0, #0
	beq _021854D0
	add r0, r4, #0x17c
	add r3, sp, #0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r4, #0x140]
	subs r0, r0, #1
	str r0, [r4, #0x140]
	beq _021854C4
	mov r0, #0
	str r0, [r4, #0x17c]
	str r0, [r4, #0x180]
	str r0, [r4, #0x184]
_021854C4:
	ldr r1, [r4, #0x140]
	mov r0, r5
	bl SailHover_Attack
_021854D0:
	add r0, r4, #0x100
	ldrh r2, [r0, #0x6e]
	ldr r1, [r5, #0x28]
	mov r0, r5
	add r1, r2, r1
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_Oscillate
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x140]
	cmp r0, #0
	bne _0218551C
	ldr r0, [r4, #0x128]
	add sp, sp, #0xc
	add r0, r0, #1
	str r0, [r4, #0x128]
	ldmia sp!, {r4, r5, pc}
_0218551C:
	add r0, sp, #0
	add r3, r4, #0x17c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Starts a bird that flies across the course.
NONMATCH_FUNC void SailHoverBird_SetupCross(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->userWork = 0;
    if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_FAR) != 0)
        worker->voyageVelocity.z = -0xA00;
    else
        worker->voyageVelocity.z = -FLOAT_TO_FX32(1.0);

    SetTaskState(work, SailHoverBird_State_Cross);
    work->userFlag |= 1;

    if (worker->objectRef->voyagePosition.x > 0)
    {
        work->userWork           = -0x4000;
        worker->voyagePosition.x = 0xC800;
        if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_FAR) != 0)
            worker->voyagePosition.x = 0x13800;
    }
    else
    {
        work->userWork           = 0x4000;
        worker->voyagePosition.x = -0xC800;
        if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_FAR) != 0)
            worker->voyagePosition.x = -0x13800;
    }

    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION | 0x10;
#else
    // clang-format off
	ldr r1, [r0, #0x124]
	mov r3, #0
	str r3, [r0, #0x28]
	ldr r2, [r1, #0x164]
	ldr r2, [r2, #0x34]
	tst r2, #0x10
	subne r2, r3, #0xa00
	subeq r2, r3, #0x1000
	str r2, [r1, #0x184]
	ldr r2, =SailHoverBird_State_Cross
	str r2, [r0, #0xf4]
	ldr r2, [r0, #0x24]
	orr r2, r2, #1
	str r2, [r0, #0x24]
	ldr r2, [r1, #0x164]
	ldr r2, [r2, #0x10]
	cmp r2, #0
	ble _021855AC
	mov r2, #0x4000
	rsb r2, r2, #0
	str r2, [r0, #0x28]
	mov r2, #0xc800
	str r2, [r1, #0x170]
	ldr r2, [r1, #0x164]
	ldr r2, [r2, #0x34]
	tst r2, #0x10
	movne r2, #0x13800
	b _021855CC
_021855AC:
	mov r3, #0x4000
	str r3, [r0, #0x28]
	sub r2, r3, #0x10800
	str r2, [r1, #0x170]
	ldr r2, [r1, #0x164]
	ldr r2, [r2, #0x34]
	tst r2, #0x10
	subne r2, r3, #0x17800
_021855CC:
	strne r2, [r1, #0x170]
	ldr r1, [r0, #0x20]
	orr r1, r1, #0x20
	str r1, [r0, #0x20]
	ldr r1, [r0, #0x18]
	orr r1, r1, #0x12
	str r1, [r0, #0x18]
	bx lr
// clang-format on
#endif
}

// Waits out of sight, then shoots across.
NONMATCH_FUNC void SailHoverBird_State_Cross(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    u16 shotTime = 90;
    if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_EARLY) != 0)
        shotTime = 78;
    if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_FAR) != 0)
        shotTime += 20;

    if (worker->field_128 == 52)
    {
        worker->voyageVelocity.z = -0x100;
        worker->voyageVelocity.x = worker->objectRef->voyagePosition.x > 0 ? -0x600 : 0x600;
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        work->flag &= ~0x10;
        work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    }

    SailHoverBird_Attack(work, worker, shotTime);

    work->dir.y = worker->objectAngle + work->userWork;
    SailHoverBird_Move(work, worker);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r1, [r4, #0x164]
	mov r0, #0x5a
	ldr r1, [r1, #0x34]
	tst r1, #8
	movne r0, #0x4e
	tst r1, #0x10
	addne r0, r0, #0x14
	movne r0, r0, lsl #0x10
	ldr r1, [r4, #0x128]
	movne r0, r0, lsr #0x10
	cmp r1, #0x34
	bne _02185670
	mvn r2, #0xff
	str r2, [r4, #0x184]
	ldr r1, [r4, #0x164]
	ldr r1, [r1, #0x10]
	cmp r1, #0
	subgt r1, r2, #0x500
	movle r1, #0x600
	str r1, [r4, #0x17c]
	ldr r1, [r5, #0x20]
	bic r1, r1, #0x20
	str r1, [r5, #0x20]
	ldr r1, [r5, #0x18]
	bic r1, r1, #0x10
	bic r1, r1, #2
	str r1, [r5, #0x18]
_02185670:
	ldr r2, [r4, #0x164]
	ldr r1, [r2, #0x34]
	tst r1, #2
	ldreq r1, [r2, #0x28]
	cmpeq r1, #0
	beq _021856F4
	ldr r1, [r4, #0x140]
	cmp r1, #0
	ldreq r1, [r4, #0x128]
	cmpeq r1, r0
	bne _021856AC
	ldr r1, [r4, #0x13c]
	ldr r0, =_0218C8C8
	ldrb r0, [r0, r1]
	str r0, [r4, #0x140]
_021856AC:
	ldr r0, [r4, #0x140]
	cmp r0, #0
	beq _021856F4
	add r0, r4, #0x17c
	add r3, sp, #0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r4, #0x140]
	subs r0, r0, #1
	str r0, [r4, #0x140]
	beq _021856E8
	mov r0, #0
	str r0, [r4, #0x17c]
	str r0, [r4, #0x180]
	str r0, [r4, #0x184]
_021856E8:
	ldr r1, [r4, #0x140]
	mov r0, r5
	bl SailHover_Attack
_021856F4:
	add r0, r4, #0x100
	ldrh r2, [r0, #0x6e]
	ldr r1, [r5, #0x28]
	mov r0, r5
	add r1, r2, r1
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_Oscillate
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x140]
	cmp r0, #0
	bne _02185740
	ldr r0, [r4, #0x128]
	add sp, sp, #0xc
	add r0, r0, #1
	str r0, [r4, #0x128]
	ldmia sp!, {r4, r5, pc}
_02185740:
	add r0, sp, #0
	add r3, r4, #0x17c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Starts the giant bird, which flies in from behind the ship.
NONMATCH_FUNC void SailHoverBigBird_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->userWork           = 0;
    work->userTimer          = 0;
    worker->voyageVelocity.z = -FLOAT_TO_FX32(1.0);
    SetTaskState(work, SailHoverBigBird_State_Arrive);
    work->userFlag |= 1;
    work->dir.y = worker->objectAngle;
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	mov r1, #0
	str r1, [r0, #0x28]
	str r1, [r0, #0x2c]
	sub r2, r1, #0x1000
	ldr r1, =SailHoverBigBird_State_Arrive
	str r2, [r3, #0x184]
	str r1, [r0, #0xf4]
	ldr r2, [r0, #0x24]
	add r1, r3, #0x100
	orr r2, r2, #1
	str r2, [r0, #0x24]
	ldrh r1, [r1, #0x6e]
	strh r1, [r0, #0x32]
	bx lr
// clang-format on
#endif
}

// Slows down to its place ahead of the ship.
NONMATCH_FUNC void SailHoverBigBird_State_Arrive(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    work->userWork++;
    if (work->userWork > 31)
        worker->voyageVelocity.z = ObjSpdDownSet(worker->voyageVelocity.z, 0xA0);

    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    if (worker->voyageVelocity.z == 0)
        SailHoverBigBird_StartIdle(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r0, [r5, #0x28]
	add r0, r0, #1
	str r0, [r5, #0x28]
	cmp r0, #0x1f
	bls _021857D0
	ldr r0, [r4, #0x184]
	mov r1, #0xa0
	bl ObjSpdDownSet
	str r0, [r4, #0x184]
_021857D0:
	mov r0, r5
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_Oscillate
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x184]
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl SailHoverBigBird_StartIdle
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Keeps the giant bird in place before its next attack.
NONMATCH_FUNC void SailHoverBigBird_StartIdle(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->userWork           = 40;
    worker->voyageVelocity.x = 0;
    worker->voyageVelocity.y = 0;
    worker->voyageVelocity.z = 0;
    SetTaskState(work, SailHoverBigBird_State_Idle);
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	mov r1, #0x28
	str r1, [r0, #0x28]
	mov r2, #0
	str r2, [r3, #0x17c]
	str r2, [r3, #0x180]
	ldr r1, =SailHoverBigBird_State_Idle
	str r2, [r3, #0x184]
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Waits, then picks one of its eight attacks; flees once the game is over.
NONMATCH_FUNC void SailHoverBigBird_State_Idle(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();
    SailManager *manager = SailManager__GetWork();

    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    if ((manager->flags & SAILMANAGER_FLAG_1) != 0)
    {
        work->flag &= ~0x10;
        worker->voyageVelocity.z = -FLOAT_TO_FX32(1.0);
        return;
    }

    if (work->userWork == 0)
    {
        switch (mtMathRandRepeat(8))
        {
            default:
                SailHoverBigBird_StartFan(work);
                break;

            case 1:
                SailHoverBigBird_StartSweep(work);
                break;

            case 2:
                SailHoverBigBird_StartPairs(work);
                break;

            case 3:
                SailHoverBigBird_StartTorpedoes(work);
                break;

            case 4:
                SailHoverBigBird_StartTorpedoRing(work);
                break;

            case 5:
                SailHoverBigBird_StartRain(work);
                break;

            case 6:
                SailHoverBigBird_StartBurst(work);
                break;

            case 7:
                SailHoverBigBird_StartDive(work);
                break;
        }
    }
    else
    {
        work->userWork--;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	bl SailManager__GetWork
	mov r6, r0
	mov r0, r5
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_Oscillate
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r6, #0x24]
	tst r0, #1
	beq _02185884
	ldr r1, [r5, #0x18]
	mov r0, #0x1000
	bic r1, r1, #0x10
	str r1, [r5, #0x18]
	rsb r0, r0, #0
	str r0, [r4, #0x184]
	ldmia sp!, {r4, r5, r6, pc}
_02185884:
	ldr r0, [r5, #0x28]
	cmp r0, #0
	bne _02185944
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #7
	str r1, [r2]
	cmp r0, #7
	addls pc, pc, r0, lsl #2
	b _021858E4
_021858C4:
	b _021858E4
	b _021858F0
	b _021858FC
	b _02185908
	b _02185914
	b _02185920
	b _0218592C
	b _02185938
_021858E4:
	mov r0, r5
	bl SailHoverBigBird_StartFan
	ldmia sp!, {r4, r5, r6, pc}
_021858F0:
	mov r0, r5
	bl SailHoverBigBird_StartSweep
	ldmia sp!, {r4, r5, r6, pc}
_021858FC:
	mov r0, r5
	bl SailHoverBigBird_StartPairs
	ldmia sp!, {r4, r5, r6, pc}
_02185908:
	mov r0, r5
	bl SailHoverBigBird_StartTorpedoes
	ldmia sp!, {r4, r5, r6, pc}
_02185914:
	mov r0, r5
	bl SailHoverBigBird_StartTorpedoRing
	ldmia sp!, {r4, r5, r6, pc}
_02185920:
	mov r0, r5
	bl SailHoverBigBird_StartRain
	ldmia sp!, {r4, r5, r6, pc}
_0218592C:
	mov r0, r5
	bl SailHoverBigBird_StartBurst
	ldmia sp!, {r4, r5, r6, pc}
_02185938:
	mov r0, r5
	bl SailHoverBigBird_StartDive
	ldmia sp!, {r4, r5, r6, pc}
_02185944:
	sub r0, r0, #1
	str r0, [r5, #0x28]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Picks a new place to the side of the course, and ahead or behind.
NONMATCH_FUNC void SailHoverBigBird_StartMove(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker               = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    worker->voyageVelocity.x = 0;
    worker->voyageVelocity.y = 0;
    worker->voyageVelocity.z = 0;
    worker->camPos           = worker->voyagePosition;

    u16 amount = mtMathRand();
    u16 sign   = mtMathRand();
    s32 move   = 0x2BFF - (amount & 0x7FE);
    if ((sign & 1) != 0)
        move = -move;

    if (move < 0 && worker->camPos.x + move < -0x3C00)
        move = -move;
    if (move > 0 && worker->camPos.x + move > 0x3C00)
        move = -move;
    worker->camPos.x += move;

    switch (mtMathRand() & 3)
    {
        case 0:
            worker->voyageVelocity.z = -0x200;
            if (worker->voyagePosition.z <= voyageManager->voyagePos + 0x1D000)
                worker->voyageVelocity.z = -worker->voyageVelocity.z;
            break;

        case 1:
            worker->voyageVelocity.z = 0x200;
            if (worker->voyagePosition.z >= voyageManager->voyagePos + 0x1F000)
                worker->voyageVelocity.z = -worker->voyageVelocity.z;
            break;
    }

    worker->field_128 = 0;
    SetTaskState(work, SailHoverBigBird_State_Move);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r3, [r0, #0x98]
	mov r0, #0
	str r0, [r4, #0x17c]
	str r0, [r4, #0x180]
	str r0, [r4, #0x184]
	add r0, r4, #0x170
	ldr ip, =_mt_math_rand
	add r6, r4, #0x10
	ldmia r0, {r0, r1, r2}
	stmia r6, {r0, r1, r2}
	ldr r0, =0x00196225
	ldr r6, [ip]
	ldr r2, =0x3C6EF35F
	ldr r1, =0x000007FE
	mla lr, r6, r0, r2
	mla r6, lr, r0, r2
	mov r2, r6, lsr #0x10
	mov r0, lr, lsr #0x10
	mov r2, r2, lsl #0x10
	mov lr, r2, lsr #0x10
	mov r0, r0, lsl #0x10
	ldr r2, =0x00002BFF
	and r0, r1, r0, lsr #16
	str r6, [ip]
	sub r6, r2, r0
	tst lr, #1
	rsbne r6, r6, #0
	cmp r6, #0
	bge _021859F8
	ldr r1, [r4, #0x10]
	mov r0, #0x3c00
	add r1, r1, r6
	rsb r0, r0, #0
	cmp r1, r0
	rsblt r6, r6, #0
_021859F8:
	cmp r6, #0
	ldrgt r0, [r4, #0x10]
	ldr r2, =_mt_math_rand
	addgt r0, r0, r6
	cmpgt r0, #0x3c00
	ldr r0, [r4, #0x10]
	rsbgt r6, r6, #0
	add r0, r0, r6
	str r0, [r4, #0x10]
	ldr ip, [r2]
	ldr r0, =0x00196225
	ldr r1, =0x3C6EF35F
	mla r1, ip, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	ands r0, r0, #3
	beq _02185A50
	cmp r0, #1
	beq _02185A80
	b _02185AA4
_02185A50:
	mov r0, #0x200
	rsb r0, r0, #0
	str r0, [r4, #0x184]
	ldr r0, [r3, #0x44]
	ldr r1, [r4, #0x178]
	add r0, r0, #0x1d000
	cmp r1, r0
	bgt _02185AA4
	ldr r0, [r4, #0x184]
	rsb r0, r0, #0
	str r0, [r4, #0x184]
	b _02185AA4
_02185A80:
	mov r0, #0x200
	str r0, [r4, #0x184]
	ldr r0, [r3, #0x44]
	ldr r1, [r4, #0x178]
	add r0, r0, #0x1f000
	cmp r1, r0
	ldrge r0, [r4, #0x184]
	rsbge r0, r0, #0
	strge r0, [r4, #0x184]
_02185AA4:
	mov r1, #0
	ldr r0, =SailHoverBigBird_State_Move
	str r1, [r4, #0x128]
	str r0, [r5, #0xf4]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Glides to the new place, rolling with the turn.
NONMATCH_FUNC void SailHoverBigBird_State_Move(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    worker->voyageVelocity.x = ObjShiftSet(worker->voyagePosition.x, worker->camPos.x, 3, 0, 0xA0) - worker->voyagePosition.x;
    if (worker->voyageVelocity.x == 0)
        worker->voyageVelocity.z = 0;

    work->dir.z = -worker->voyageVelocity.x * 4;
    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    if (worker->voyageVelocity.x == 0 && worker->voyageVelocity.z == 0)
        SailHoverBigBird_StartIdle(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	mov r0, #0xa0
	str r0, [sp]
	ldr r0, [r4, #0x170]
	ldr r1, [r4, #0x10]
	mov r2, #3
	mov r3, #0
	bl ObjShiftSet
	ldr r1, [r4, #0x170]
	subs r0, r0, r1
	str r0, [r4, #0x17c]
	moveq r0, #0
	streq r0, [r4, #0x184]
	ldr r1, [r4, #0x17c]
	mov r0, r5
	rsb r1, r1, #0
	mov r1, r1, lsl #2
	strh r1, [r5, #0x34]
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_Oscillate
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x17c]
	cmp r0, #0
	ldreq r0, [r4, #0x184]
	cmpeq r0, #0
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl SailHoverBigBird_StartIdle
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts firing fans of three shells.
NONMATCH_FUNC void SailHoverBigBird_StartFan(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->userWork           = (mtMathRand() & 0x1F) + 60;
    worker->voyageVelocity.x = 0;
    worker->voyageVelocity.y = 0;
    worker->voyageVelocity.z = 0;
    SetTaskState(work, SailHoverBigBird_State_Fan);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr ip, [r3]
	ldr r2, =0x3C6EF35F
	ldr lr, [r0, #0x124]
	mla r2, ip, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	and r1, r1, #0x1f
	str r2, [r3]
	add r1, r1, #0x3c
	str r1, [r0, #0x28]
	mov r2, #0
	str r2, [lr, #0x17c]
	str r2, [lr, #0x180]
	ldr r1, =SailHoverBigBird_State_Fan
	str r2, [lr, #0x184]
	str r1, [r0, #0xf4]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Where the giant bird fires from, and at whom.
NONMATCH_FUNC void SailHoverBigBird_GetAim(StageTask *work, VecFx32 *from, VecFx32 *target)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    VecFx32 offset;
    VecFx32 playerOffset;
    SailObject_GetCollisionOffset(work, &offset);
    SailObject_GetCollisionOffset(worker->player, &playerOffset);
    VEC_Subtract(&work->position, &offset, &offset);
    VEC_Subtract(&worker->player->position, &playerOffset, &playerOffset);

    *from   = offset;
    *target = playerOffset;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x18
	mov r7, r0
	ldr r4, [r7, #0x124]
	mov r6, r1
	add r1, sp, #0xc
	mov r5, r2
	bl SailObject_GetCollisionOffset
	ldr r0, [r4, #0x15c]
	add r1, sp, #0
	bl SailObject_GetCollisionOffset
	add r1, sp, #0xc
	add r0, r7, #0x44
	mov r2, r1
	bl VEC_Subtract
	ldr r0, [r4, #0x15c]
	add r1, sp, #0
	add r0, r0, #0x44
	mov r2, r1
	bl VEC_Subtract
	add r0, sp, #0xc
	ldmia r0, {r0, r1, r2}
	stmia r6, {r0, r1, r2}
	add r3, sp, #0
	ldmia r3, {r0, r1, r2}
	stmia r5, {r0, r1, r2}
	add sp, sp, #0x18
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Fires a fan of three every few frames.
NONMATCH_FUNC void SailHoverBigBird_State_Fan(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager__GetWork();

    if ((work->userWork & 7) == 0)
    {
        VecFx32 from;
        VecFx32 target;

        work->shakeTimer = FLOAT_TO_FX32(6.0);
        SailHoverBigBird_GetAim(work, &from, &target);
        SailHoverShell2__Create(work, &from, &target, 0xE00, 0, SAILHOVER_SHELL_AIMED);
        SailHoverShell2__Create(work, &from, &target, 0xDC0, 0x1A0, SAILHOVER_SHELL_AIMED);
        SailHoverShell2__Create(work, &from, &target, 0xDC0, (u16)-0x1A0, SAILHOVER_SHELL_AIMED);
    }

    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    work->userWork--;
    if (work->userWork == 0)
        SailHoverBigBird_StartMove(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #0x20
	mov r4, r0
	bl SailManager__GetWork
	ldr r0, [r4, #0x28]
	tst r0, #7
	bne _02185CC8
	mov r3, #0x6000
	add r1, sp, #0x14
	add r2, sp, #8
	mov r0, r4
	str r3, [r4, #4]
	bl SailHoverBigBird_GetAim
	mov ip, #0
	str ip, [sp]
	add r1, sp, #0x14
	add r2, sp, #8
	mov r0, r4
	mov r3, #0xe00
	str ip, [sp, #4]
	bl SailHoverShell2__Create
	mov r3, #0x1a0
	str r3, [sp]
	mov ip, #0
	add r1, sp, #0x14
	add r2, sp, #8
	mov r0, r4
	mov r3, #0xdc0
	str ip, [sp, #4]
	bl SailHoverShell2__Create
	ldr r1, =0x0000FE60
	mov r0, #0
	str r1, [sp]
	str r0, [sp, #4]
	add r1, sp, #0x14
	mov r0, r4
	add r2, sp, #8
	mov r3, #0xdc0
	bl SailHoverShell2__Create
_02185CC8:
	mov r0, r4
	bl SailObject_ApplyRotation
	mov r0, r4
	bl SailObject_Oscillate
	mov r0, r4
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x28]
	subs r0, r0, #1
	addne sp, sp, #0x20
	str r0, [r4, #0x28]
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl SailHoverBigBird_StartMove
	add sp, sp, #0x20
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts sweeping shells across the course.
NONMATCH_FUNC void SailHoverBigBird_StartSweep(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->userWork           = 128;
    worker->voyageVelocity.x = 0;
    worker->voyageVelocity.y = 0;
    worker->voyageVelocity.z = 0;
    SetTaskState(work, SailHoverBigBird_State_Sweep);

    worker->field_128            = 0;
    worker->startEmissionColor.x = mtMathRand() & 1;
    worker->startEmissionColor.y = 1;
    if (worker->health < worker->maxHealth >> 1)
        worker->startEmissionColor.y = 0;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r2, [r0, #0x124]
	mov r1, #0x80
	str r1, [r0, #0x28]
	mov r1, #0
	str r1, [r2, #0x17c]
	str r1, [r2, #0x180]
	ldr r3, =SailHoverBigBird_State_Sweep
	str r1, [r2, #0x184]
	str r3, [r0, #0xf4]
	ldr ip, =_mt_math_rand
	str r1, [r2, #0x128]
	ldr r4, [ip]
	ldr r0, =0x00196225
	ldr r3, =0x3C6EF35F
	mov lr, #1
	mla r3, r4, r0, r3
	mov r0, r3, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r3, [ip]
	and r0, r0, #1
	str r0, [r2, #0x138]
	str lr, [r2, #0x13c]
	ldr r3, [r2, #0x11c]
	ldr r0, [r2, #0x120]
	cmp r3, r0, asr #1
	strlt r1, [r2, #0x13c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Sweeps one line of shells across the ship's side of the course, or two once badly hurt.
NONMATCH_FUNC void SailHoverBigBird_State_Sweep(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker               = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    if ((work->userWork & 3) == 0)
    {
        VecFx32 target       = { 0 };
        VecFx32 playerOffset = { 0 };
        VecFx32 position     = worker->voyagePosition;
        VecFx32 from;

        work->shakeTimer = FLOAT_TO_FX32(6.0);
        SailObject_GetCollisionOffset(work, &from);
        VEC_Subtract(&work->position, &from, &from);
        SailObject_GetCollisionOffset(worker->player, &playerOffset);
        worker->voyagePosition.z = voyageManager->voyagePos;

        if (worker->startEmissionColor.x == 0)
            worker->voyagePosition.x = 0x3800 - (s32)((u32)(worker->field_128 << 29) >> 17);
        else
            worker->voyagePosition.x = (s32)((u32)(worker->field_128 << 29) >> 17) - 0x3800;
        SailObject_Func_2166C04(work, &target);
        VEC_Subtract(&target, &playerOffset, &target);
        SailHoverShell2__Create(work, &from, &target, 0x1300, 0, SAILHOVER_SHELL_AIMED);

        if (worker->startEmissionColor.y == 0)
        {
            if (worker->startEmissionColor.x != 0)
                worker->voyagePosition.x = 0x3800 - (s32)((u32)(worker->field_128 << 29) >> 17);
            else
                worker->voyagePosition.x = (s32)((u32)(worker->field_128 << 29) >> 17) - 0x3800;
            SailObject_Func_2166C04(work, &target);
            VEC_Subtract(&target, &playerOffset, &target);
            SailHoverShell2__Create(work, &from, &target, 0x1300, 0, SAILHOVER_SHELL_AIMED);
        }

        worker->voyagePosition = position;
        worker->field_128++;
    }

    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    work->userWork--;
    if (work->userWork == 0)
        SailHoverBigBird_StartMove(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #0x38
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	ldr r1, [r6, #0x28]
	ldr r5, [r0, #0x98]
	tst r1, #3
	bne _02185F0C
	mov r0, #0
	add r3, sp, #8
	str r0, [sp, #0x20]
	str r0, [sp, #0x24]
	str r0, [sp, #0x28]
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	str r0, [sp, #0x1c]
	add r0, r4, #0x170
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r2, #0x6000
	add r1, sp, #0x2c
	mov r0, r6
	str r2, [r6, #4]
	bl SailObject_GetCollisionOffset
	add r1, sp, #0x2c
	add r0, r6, #0x44
	mov r2, r1
	bl VEC_Subtract
	ldr r0, [r4, #0x15c]
	add r1, sp, #0x14
	bl SailObject_GetCollisionOffset
	ldr r0, [r5, #0x44]
	str r0, [r4, #0x178]
	ldr r0, [r4, #0x138]
	cmp r0, #0
	ldr r0, [r4, #0x128]
	moveq r0, r0, lsl #0x1d
	moveq r0, r0, lsr #0x11
	rsbeq r0, r0, #0x3800
	beq _02185E3C
	mov r0, r0, lsl #0x1d
	mov r0, r0, lsr #0x11
	sub r0, r0, #0x3800
_02185E3C:
	str r0, [r4, #0x170]
	add r1, sp, #0x20
	mov r0, r6
	bl SailObject_Func_2166C04
	add r0, sp, #0x20
	add r1, sp, #0x14
	mov r2, r0
	bl VEC_Subtract
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	add r1, sp, #0x2c
	add r2, sp, #0x20
	mov r0, r6
	mov r3, #0x1300
	bl SailHoverShell2__Create
	ldr r0, [r4, #0x13c]
	cmp r0, #0
	bne _02185EF0
	ldr r0, [r4, #0x138]
	cmp r0, #0
	ldr r0, [r4, #0x128]
	movne r0, r0, lsl #0x1d
	movne r0, r0, lsr #0x11
	rsbne r0, r0, #0x3800
	bne _02185EB0
	mov r0, r0, lsl #0x1d
	mov r0, r0, lsr #0x11
	sub r0, r0, #0x3800
_02185EB0:
	str r0, [r4, #0x170]
	add r1, sp, #0x20
	mov r0, r6
	bl SailObject_Func_2166C04
	add r0, sp, #0x20
	add r1, sp, #0x14
	mov r2, r0
	bl VEC_Subtract
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	add r1, sp, #0x2c
	add r2, sp, #0x20
	mov r0, r6
	mov r3, #0x1300
	bl SailHoverShell2__Create
_02185EF0:
	add r0, sp, #8
	add r3, r4, #0x170
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r4, #0x128]
	add r0, r0, #1
	str r0, [r4, #0x128]
_02185F0C:
	mov r0, r6
	bl SailObject_ApplyRotation
	mov r0, r6
	bl SailObject_Oscillate
	mov r0, r6
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r6, #0x28]
	subs r0, r0, #1
	addne sp, sp, #0x38
	str r0, [r6, #0x28]
	ldmneia sp!, {r4, r5, r6, pc}
	mov r0, r6
	bl SailHoverBigBird_StartMove
	add sp, sp, #0x38
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Starts firing volleys that close in.
NONMATCH_FUNC void SailHoverBigBird_StartPairs(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->userWork           = 16;
    worker->voyageVelocity.x = 0;
    worker->voyageVelocity.y = 0;
    worker->voyageVelocity.z = 0;
    SetTaskState(work, SailHoverBigBird_State_Pairs);

    worker->field_128            = 0;
    worker->startEmissionColor.x = 0;
    worker->startEmissionColor.y = 0;
    if (worker->health < worker->maxHealth >> 1)
    {
        worker->startEmissionColor.x = 2;
        work->userWork               = 40;
    }
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	mov r1, #0x10
	str r1, [r0, #0x28]
	mov r2, #0
	str r2, [r3, #0x17c]
	str r2, [r3, #0x180]
	ldr r1, =SailHoverBigBird_State_Pairs
	str r2, [r3, #0x184]
	str r1, [r0, #0xf4]
	str r2, [r3, #0x128]
	str r2, [r3, #0x138]
	str r2, [r3, #0x13c]
	ldr r2, [r3, #0x11c]
	ldr r1, [r3, #0x120]
	cmp r2, r1, asr #1
	bxge lr
	mov r1, #2
	str r1, [r3, #0x138]
	mov r1, #0x28
	str r1, [r0, #0x28]
	bx lr
// clang-format on
#endif
}

// Fires two shells apart, two closer and one between them; once badly hurt, more than once to each side.
NONMATCH_FUNC void SailHoverBigBird_State_Pairs(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    if (worker->startEmissionColor.x != 0)
    {
        if (work->userWork == 30)
        {
            worker->field_128            = 0;
            worker->startEmissionColor.y = 0x1200;
            if ((mtMathRand() & 1) != 0)
                worker->startEmissionColor.y = -worker->startEmissionColor.y;
        }

        if (work->userWork == 18)
        {
            worker->field_128            = 0;
            worker->startEmissionColor.y = -worker->startEmissionColor.y;
        }
    }

    if ((work->userWork & 3) == 0 && worker->field_128 < 3)
    {
        VecFx32 from;
        VecFx32 target;

        work->shakeTimer = FLOAT_TO_FX32(6.0);
        SailHoverBigBird_GetAim(work, &from, &target);

        switch (worker->field_128)
        {
            case 0:
                target.x = from.x + 0x1000 + worker->startEmissionColor.y;
                SailHoverShell2__Create(work, &from, &target, 0x1200, 0, SAILHOVER_SHELL_AIMED);
                target.x = from.x - 0x1000 + worker->startEmissionColor.y;
                SailHoverShell2__Create(work, &from, &target, 0x1200, 0, SAILHOVER_SHELL_AIMED);
                SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x2A, &work->position);
                break;

            case 1:
                target.x = from.x + 0x800 + worker->startEmissionColor.y;
                SailHoverShell2__Create(work, &from, &target, 0x1600, 0, SAILHOVER_SHELL_AIMED);
                target.x = from.x - 0x800 + worker->startEmissionColor.y;
                SailHoverShell2__Create(work, &from, &target, 0x1600, 0, SAILHOVER_SHELL_AIMED);
                break;

            case 2:
                target.x = from.x + worker->startEmissionColor.y;
                SailHoverShell2__Create(work, &from, &target, 0x1B00, 0, SAILHOVER_SHELL_AIMED);
                break;
        }

        worker->field_128++;
    }

    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    work->userWork--;
    if (work->userWork == 0)
        SailHoverBigBird_StartMove(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x20
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r0, [r4, #0x138]
	cmp r0, #0
	beq _02186030
	ldr r0, [r5, #0x28]
	cmp r0, #0x1e
	bne _02186010
	mov r0, #0
	str r0, [r4, #0x128]
	mov r0, #0x1200
	str r0, [r4, #0x13c]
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
	ldrne r0, [r4, #0x13c]
	rsbne r0, r0, #0
	strne r0, [r4, #0x13c]
_02186010:
	ldr r0, [r5, #0x28]
	cmp r0, #0x12
	bne _02186030
	mov r0, #0
	str r0, [r4, #0x128]
	ldr r0, [r4, #0x13c]
	rsb r0, r0, #0
	str r0, [r4, #0x13c]
_02186030:
	ldr r0, [r5, #0x28]
	tst r0, #3
	bne _021861A4
	ldr r0, [r4, #0x128]
	cmp r0, #3
	bge _021861A4
	mov r3, #0x6000
	add r1, sp, #0x14
	add r2, sp, #8
	mov r0, r5
	str r3, [r5, #4]
	bl SailHoverBigBird_GetAim
	ldr r0, [r4, #0x128]
	cmp r0, #0
	beq _02186080
	cmp r0, #1
	beq _021860FC
	cmp r0, #2
	beq _02186168
	b _02186198
_02186080:
	ldr r1, [sp, #0x14]
	ldr r0, [r4, #0x13c]
	add r1, r1, #0x1000
	add r0, r1, r0
	str r0, [sp, #8]
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	add r1, sp, #0x14
	add r2, sp, #8
	mov r0, r5
	mov r3, #0x1200
	bl SailHoverShell2__Create
	ldr r1, [sp, #0x14]
	ldr r0, [r4, #0x13c]
	sub r1, r1, #0x1000
	add r0, r1, r0
	str r0, [sp, #8]
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	add r1, sp, #0x14
	add r2, sp, #8
	mov r0, r5
	mov r3, #0x1200
	bl SailHoverShell2__Create
	ldr r0, [r5, #0x138]
	add r2, r5, #0x44
	mov r1, #0x2a
	bl SailAudio__PlaySpatialSequence
	b _02186198
_021860FC:
	ldr r1, [sp, #0x14]
	ldr r0, [r4, #0x13c]
	add r1, r1, #0x800
	add r0, r1, r0
	str r0, [sp, #8]
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	add r1, sp, #0x14
	add r2, sp, #8
	mov r0, r5
	mov r3, #0x1600
	bl SailHoverShell2__Create
	ldr r1, [sp, #0x14]
	ldr r0, [r4, #0x13c]
	sub r1, r1, #0x800
	add r0, r1, r0
	str r0, [sp, #8]
	mov ip, #0
	str ip, [sp]
	add r1, sp, #0x14
	add r2, sp, #8
	mov r0, r5
	mov r3, #0x1600
	str ip, [sp, #4]
	bl SailHoverShell2__Create
	b _02186198
_02186168:
	ldr r1, [sp, #0x14]
	ldr r0, [r4, #0x13c]
	mov ip, #0
	add r0, r1, r0
	str r0, [sp, #8]
	str ip, [sp]
	add r1, sp, #0x14
	add r2, sp, #8
	mov r0, r5
	mov r3, #0x1b00
	str ip, [sp, #4]
	bl SailHoverShell2__Create
_02186198:
	ldr r0, [r4, #0x128]
	add r0, r0, #1
	str r0, [r4, #0x128]
_021861A4:
	mov r0, r5
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_Oscillate
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r5, #0x28]
	subs r0, r0, #1
	addne sp, sp, #0x20
	str r0, [r5, #0x28]
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl SailHoverBigBird_StartMove
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts firing torpedoes one after another.
NONMATCH_FUNC void SailHoverBigBird_StartTorpedoes(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->userWork           = 16;
    worker->voyageVelocity.x = 0;
    worker->voyageVelocity.y = 0;
    worker->voyageVelocity.z = 0;
    SetTaskState(work, SailHoverBigBird_State_Torpedoes);

    worker->field_128 = 0;
    if (worker->health < worker->maxHealth >> 1)
        work->userWork = 32;
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	mov r1, #0x10
	str r1, [r0, #0x28]
	mov r2, #0
	str r2, [r3, #0x17c]
	str r2, [r3, #0x180]
	ldr r1, =SailHoverBigBird_State_Torpedoes
	str r2, [r3, #0x184]
	str r1, [r0, #0xf4]
	str r2, [r3, #0x128]
	ldr r2, [r3, #0x11c]
	ldr r1, [r3, #0x120]
	cmp r2, r1, asr #1
	movlt r1, #0x20
	strlt r1, [r0, #0x28]
	bx lr
// clang-format on
#endif
}

// Fires a torpedo every few frames.
NONMATCH_FUNC void SailHoverBigBird_State_Torpedoes(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager__GetWork();

    if ((work->userWork & 3) == 0)
    {
        work->shakeTimer = FLOAT_TO_FX32(6.0);
        SailHover_SpawnTorpedo(work, 0);
    }

    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    work->userWork--;
    if (work->userWork == 0)
        SailHoverBigBird_StartMove(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl SailManager__GetWork
	ldr r0, [r4, #0x28]
	tst r0, #3
	bne _0218625C
	mov r2, #0x6000
	mov r0, r4
	mov r1, #0
	str r2, [r4, #4]
	bl SailHover_SpawnTorpedo
_0218625C:
	mov r0, r4
	bl SailObject_ApplyRotation
	mov r0, r4
	bl SailObject_Oscillate
	mov r0, r4
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x28]
	subs r0, r0, #1
	str r0, [r4, #0x28]
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl SailHoverBigBird_StartMove
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts firing rings of torpedoes.
NONMATCH_FUNC void SailHoverBigBird_StartTorpedoRing(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->userWork           = 16;
    worker->voyageVelocity.x = 0;
    worker->voyageVelocity.y = 0;
    worker->voyageVelocity.z = 0;
    SetTaskState(work, SailHoverBigBird_State_TorpedoRing);

    worker->field_128            = 0;
    worker->startEmissionColor.x = 0;
    worker->startEmissionColor.y = 0;
    if (worker->health < worker->maxHealth >> 1)
    {
        worker->startEmissionColor.x = 1;
        work->userWork               = 32;
    }
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	mov r1, #0x10
	str r1, [r0, #0x28]
	mov r2, #0
	str r2, [r3, #0x17c]
	str r2, [r3, #0x180]
	ldr r1, =SailHoverBigBird_State_TorpedoRing
	str r2, [r3, #0x184]
	str r1, [r0, #0xf4]
	str r2, [r3, #0x128]
	str r2, [r3, #0x138]
	str r2, [r3, #0x13c]
	ldr r2, [r3, #0x11c]
	ldr r1, [r3, #0x120]
	cmp r2, r1, asr #1
	bxge lr
	mov r1, #1
	str r1, [r3, #0x138]
	mov r1, #0x20
	str r1, [r0, #0x28]
	bx lr
// clang-format on
#endif
}

// Fires eight torpedoes all around, or two rings of four once badly hurt.
NONMATCH_FUNC void SailHoverBigBird_State_TorpedoRing(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    if (work->userWork == 16 || work->userWork == 32)
    {
        work->shakeTimer = FLOAT_TO_FX32(6.0);

        if (worker->startEmissionColor.x != 0)
        {
            if (work->userWork == 32)
            {
                for (u16 i = 0; i < 4; i++)
                {
                    SailHover_SpawnTorpedo(work, (i << 14) + 1);
                }
            }
            else
            {
                for (u16 i = 0; i < 4; i++)
                {
                    SailHover_SpawnTorpedo(work, (i << 14) + 0x2000);
                }
            }
        }
        else
        {
            for (u16 i = 0; i < 8; i++)
            {
                SailHover_SpawnTorpedo(work, (i << 13) + 1);
            }
        }
    }

    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    work->userWork--;
    if (work->userWork == 0)
        SailHoverBigBird_StartMove(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r5, [r4, #0x124]
	bl SailManager__GetWork
	ldr r0, [r4, #0x28]
	cmp r0, #0x10
	cmpne r0, #0x20
	bne _021863B8
	mov r0, #0x6000
	str r0, [r4, #4]
	ldr r0, [r5, #0x138]
	mov r5, #0
	cmp r0, #0
	beq _0218638C
	ldr r0, [r4, #0x28]
	cmp r0, #0x20
	bne _0218635C
_0218632C:
	mov r0, r5, lsl #0xe
	add r0, r0, #1
	mov r1, r0, lsl #0x10
	mov r0, r4
	mov r1, r1, lsr #0x10
	bl SailHover_SpawnTorpedo
	add r0, r5, #1
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	cmp r5, #4
	blo _0218632C
	b _021863B8
_0218635C:
	mov r0, r5, lsl #0xe
	add r0, r0, #0x2000
	mov r1, r0, lsl #0x10
	mov r0, r4
	mov r1, r1, lsr #0x10
	bl SailHover_SpawnTorpedo
	add r0, r5, #1
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	cmp r5, #4
	blo _0218635C
	b _021863B8
_0218638C:
	mov r0, r5, lsl #0xd
	add r0, r0, #1
	mov r1, r0, lsl #0x10
	mov r0, r4
	mov r1, r1, lsr #0x10
	bl SailHover_SpawnTorpedo
	add r0, r5, #1
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	cmp r5, #8
	blo _0218638C
_021863B8:
	mov r0, r4
	bl SailObject_ApplyRotation
	mov r0, r4
	bl SailObject_Oscillate
	mov r0, r4
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x28]
	subs r0, r0, #1
	str r0, [r4, #0x28]
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r4
	bl SailHoverBigBird_StartMove
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts showering shells upwards.
NONMATCH_FUNC void SailHoverBigBird_StartRain(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->userWork           = 48;
    worker->voyageVelocity.x = 0;
    worker->voyageVelocity.y = 0;
    worker->voyageVelocity.z = 0;
    SetTaskState(work, SailHoverBigBird_State_Rain);

    worker->field_128 = 0;
    if (worker->health < (worker->maxHealth >> 2) + (worker->maxHealth >> 1))
        work->userWork = 128;
#else
    // clang-format off
	ldr ip, [r0, #0x124]
	mov r1, #0x30
	str r1, [r0, #0x28]
	mov r2, #0
	str r2, [ip, #0x17c]
	str r2, [ip, #0x180]
	ldr r1, =SailHoverBigBird_State_Rain
	str r2, [ip, #0x184]
	str r1, [r0, #0xf4]
	str r2, [ip, #0x128]
	ldr r3, [ip, #0x120]
	ldr r2, [ip, #0x11c]
	mov r1, r3, asr #2
	add r1, r1, r3, asr #1
	cmp r2, r1
	movlt r1, #0x80
	strlt r1, [r0, #0x28]
	bx lr
// clang-format on
#endif
}

// Showers rows of shells over the course, five and four in turn.
NONMATCH_FUNC void SailHoverBigBird_State_Rain(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker               = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    if ((work->userWork & 0xF) == 0)
    {
        VecFx32 target       = { 0 };
        VecFx32 playerOffset = { 0 };
        VecFx32 position     = worker->voyagePosition;
        VecFx32 from;

        work->shakeTimer = FLOAT_TO_FX32(6.0);
        SailObject_GetCollisionOffset(work, &from);
        VEC_Subtract(&work->position, &from, &from);
        SailObject_GetCollisionOffset(worker->player, &playerOffset);
        worker->voyagePosition.z = voyageManager->voyagePos;
        worker->voyagePosition.x = 0;
        if ((worker->field_128 & 1) != 0)
            worker->voyagePosition.y += FLOAT_TO_FX32(1.0);
        SailObject_Func_2166C04(work, &target);
        VEC_Subtract(&target, &playerOffset, &target);

        if ((worker->field_128 & 1) != 0)
        {
            SailHoverShell2__Create(work, &from, &target, 0xB00, 0x120, SAILHOVER_SHELL_UPWARD);
            SailHoverShell2__Create(work, &from, &target, 0xB00, (u16)-0x120, SAILHOVER_SHELL_UPWARD);
            SailHoverShell2__Create(work, &from, &target, 0xAE0, 0x360, SAILHOVER_SHELL_UPWARD);
            SailHoverShell2__Create(work, &from, &target, 0xAE0, (u16)-0x360, SAILHOVER_SHELL_UPWARD);
        }
        else
        {
            SailHoverShell2__Create(work, &from, &target, 0xB00, 0, SAILHOVER_SHELL_UPWARD);
            SailHoverShell2__Create(work, &from, &target, 0xAE0, 0x240, SAILHOVER_SHELL_UPWARD);
            SailHoverShell2__Create(work, &from, &target, 0xAE0, (u16)-0x240, SAILHOVER_SHELL_UPWARD);
            SailHoverShell2__Create(work, &from, &target, 0xAC0, 0x480, SAILHOVER_SHELL_UPWARD);
            SailHoverShell2__Create(work, &from, &target, 0xAC0, (u16)-0x480, SAILHOVER_SHELL_UPWARD);
        }

        worker->voyagePosition = position;
        worker->field_128++;
    }

    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    work->userWork--;
    if (work->userWork == 0)
        SailHoverBigBird_StartMove(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #0x38
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	ldr r1, [r6, #0x28]
	ldr r5, [r0, #0x98]
	tst r1, #0xf
	bne _02186658
	mov r0, #0
	add r3, sp, #8
	str r0, [sp, #0x20]
	str r0, [sp, #0x24]
	str r0, [sp, #0x28]
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	str r0, [sp, #0x1c]
	add r0, r4, #0x170
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r2, #0x6000
	add r1, sp, #0x2c
	mov r0, r6
	str r2, [r6, #4]
	bl SailObject_GetCollisionOffset
	add r1, sp, #0x2c
	add r0, r6, #0x44
	mov r2, r1
	bl VEC_Subtract
	ldr r0, [r4, #0x15c]
	add r1, sp, #0x14
	bl SailObject_GetCollisionOffset
	ldr r1, [r5, #0x44]
	mov r0, #0
	str r1, [r4, #0x178]
	str r0, [r4, #0x170]
	ldr r0, [r4, #0x128]
	add r1, sp, #0x20
	tst r0, #1
	ldrne r0, [r4, #0x174]
	addne r0, r0, #0x1000
	strne r0, [r4, #0x174]
	mov r0, r6
	bl SailObject_Func_2166C04
	add r0, sp, #0x20
	add r1, sp, #0x14
	mov r2, r0
	bl VEC_Subtract
	ldr r0, [r4, #0x128]
	add r1, sp, #0x2c
	tst r0, #1
	add r2, sp, #0x20
	beq _02186594
	mov r3, #0x120
	str r3, [sp]
	mov r5, #2
	mov r0, r6
	mov r3, #0xb00
	str r5, [sp, #4]
	bl SailHoverShell2__Create
	ldr r3, =0x0000FEE0
	add r1, sp, #0x2c
	str r3, [sp]
	add r2, sp, #0x20
	mov r0, r6
	mov r3, #0xb00
	str r5, [sp, #4]
	bl SailHoverShell2__Create
	mov r3, #0x360
	str r3, [sp]
	mov r3, r5
	str r3, [sp, #4]
	add r1, sp, #0x2c
	add r2, sp, #0x20
	mov r0, r6
	mov r3, #0xae0
	bl SailHoverShell2__Create
	ldr r1, =0x0000FCA0
	mov r0, r5
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, r6
	add r1, sp, #0x2c
	add r2, sp, #0x20
	mov r3, #0xae0
	bl SailHoverShell2__Create
	b _0218663C
_02186594:
	mov r3, #0
	str r3, [sp]
	mov r5, #2
	mov r0, r6
	mov r3, #0xb00
	str r5, [sp, #4]
	bl SailHoverShell2__Create
	mov r3, #0x240
	str r3, [sp]
	add r1, sp, #0x2c
	add r2, sp, #0x20
	mov r0, r6
	mov r3, #0xae0
	str r5, [sp, #4]
	bl SailHoverShell2__Create
	ldr r3, =0x0000FDC0
	add r1, sp, #0x2c
	str r3, [sp]
	mov r3, r5
	str r3, [sp, #4]
	add r2, sp, #0x20
	mov r0, r6
	mov r3, #0xae0
	bl SailHoverShell2__Create
	mov r0, #0x480
	str r0, [sp]
	mov r0, r5
	str r0, [sp, #4]
	mov r0, r6
	add r1, sp, #0x2c
	add r2, sp, #0x20
	mov r3, #0xac0
	bl SailHoverShell2__Create
	ldr r1, =0x0000FB80
	mov r0, r5
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, r6
	add r1, sp, #0x2c
	add r2, sp, #0x20
	mov r3, #0xac0
	bl SailHoverShell2__Create
_0218663C:
	add r0, sp, #8
	add r3, r4, #0x170
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r4, #0x128]
	add r0, r0, #1
	str r0, [r4, #0x128]
_02186658:
	mov r0, r6
	bl SailObject_ApplyRotation
	mov r0, r6
	bl SailObject_Oscillate
	mov r0, r6
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r6, #0x28]
	subs r0, r0, #1
	addne sp, sp, #0x38
	str r0, [r6, #0x28]
	ldmneia sp!, {r4, r5, r6, pc}
	mov r0, r6
	bl SailHoverBigBird_StartMove
	add sp, sp, #0x38
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Starts firing shells that burst apart.
NONMATCH_FUNC void SailHoverBigBird_StartBurst(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->userWork           = 64;
    worker->voyageVelocity.x = 0;
    worker->voyageVelocity.y = 0;
    worker->voyageVelocity.z = 0;
    SetTaskState(work, SailHoverBigBird_State_Burst);

    worker->field_128            = 0;
    worker->startEmissionColor.x = 0;
    if (worker->health < worker->maxHealth >> 1)
    {
        work->userWork               = 96;
        worker->startEmissionColor.x = 1;
    }
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	mov r1, #0x40
	str r1, [r0, #0x28]
	mov r2, #0
	str r2, [r3, #0x17c]
	str r2, [r3, #0x180]
	ldr r1, =SailHoverBigBird_State_Burst
	str r2, [r3, #0x184]
	str r1, [r0, #0xf4]
	str r2, [r3, #0x128]
	str r2, [r3, #0x138]
	ldr r2, [r3, #0x11c]
	ldr r1, [r3, #0x120]
	cmp r2, r1, asr #1
	bxge lr
	mov r1, #0x60
	str r1, [r0, #0x28]
	mov r0, #1
	str r0, [r3, #0x138]
	bx lr
// clang-format on
#endif
}

// Fires three bursting shells every few frames, five once badly hurt.
NONMATCH_FUNC void SailHoverBigBird_State_Burst(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    if ((work->userWork & 0xF) == 0)
    {
        VecFx32 from;
        VecFx32 target;

        work->shakeTimer = FLOAT_TO_FX32(6.0);
        SailHoverBigBird_GetAim(work, &from, &target);
        SailHoverShell2__Create(work, &from, &target, 0x3B80, 0, SAILHOVER_SHELL_SPREAD);
        SailHoverShell2__Create(work, &from, &target, 0x3B00, 0xC0, SAILHOVER_SHELL_SPREAD);
        SailHoverShell2__Create(work, &from, &target, 0x3B00, (u16)-0xC0, SAILHOVER_SHELL_SPREAD);

        if (worker->startEmissionColor.x != 0)
        {
            SailHoverShell2__Create(work, &from, &target, 0x3A00, 0x180, SAILHOVER_SHELL_SPREAD);
            SailHoverShell2__Create(work, &from, &target, 0x3A00, (u16)-0x180, SAILHOVER_SHELL_SPREAD);
        }

        SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x2A, &work->position);
    }

    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    work->userWork--;
    if (work->userWork == 0)
        SailHoverBigBird_StartMove(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x20
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r0, [r5, #0x28]
	tst r0, #0xf
	bne _021867FC
	mov r3, #0x6000
	add r1, sp, #0x14
	add r2, sp, #8
	mov r0, r5
	str r3, [r5, #4]
	bl SailHoverBigBird_GetAim
	mov r3, #0
	str r3, [sp]
	mov ip, #3
	add r1, sp, #0x14
	add r2, sp, #8
	mov r0, r5
	mov r3, #0x3b80
	str ip, [sp, #4]
	bl SailHoverShell2__Create
	mov r3, #0xc0
	str r3, [sp]
	mov r3, #3
	str r3, [sp, #4]
	add r1, sp, #0x14
	add r2, sp, #8
	mov r0, r5
	mov r3, #0x3b00
	bl SailHoverShell2__Create
	ldr r1, =0x0000FF40
	mov r0, #3
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, r5
	add r1, sp, #0x14
	add r2, sp, #8
	mov r3, #0x3b00
	bl SailHoverShell2__Create
	ldr r0, [r4, #0x138]
	cmp r0, #0
	beq _021867EC
	mov r3, #0x180
	str r3, [sp]
	mov r4, #3
	add r1, sp, #0x14
	add r2, sp, #8
	mov r0, r5
	mov r3, #0x3a00
	str r4, [sp, #4]
	bl SailHoverShell2__Create
	ldr r3, =0x0000FE80
	add r1, sp, #0x14
	str r3, [sp]
	add r2, sp, #8
	mov r0, r5
	mov r3, #0x3a00
	str r4, [sp, #4]
	bl SailHoverShell2__Create
_021867EC:
	ldr r0, [r5, #0x138]
	add r2, r5, #0x44
	mov r1, #0x2a
	bl SailAudio__PlaySpatialSequence
_021867FC:
	mov r0, r5
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_Oscillate
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r5, #0x28]
	subs r0, r0, #1
	addne sp, sp, #0x20
	str r0, [r5, #0x28]
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl SailHoverBigBird_StartMove
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts the dive at the ship, which cannot be hit meanwhile.
NONMATCH_FUNC void SailHoverBigBird_StartDive(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->userWork           = 0;
    worker->voyageVelocity.x = 0;
    worker->voyageVelocity.y = 0;
    worker->voyageVelocity.z = 0;
    SetTaskState(work, SailHoverBigBird_State_Dive);

    worker->field_128            = 0;
    worker->startEmissionColor.x = 0;
    worker->startEmissionColor.y = 0;
    if (worker->health < (worker->maxHealth >> 2) + (worker->maxHealth >> 1))
        worker->startEmissionColor.x = 1;

    work->flag |= 0x10;
    ObjRect__HitAgain(StageTask__GetCollider(work, 0));
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr ip, [r0, #0x124]
	mov r2, #0
	str r2, [r0, #0x28]
	str r2, [ip, #0x17c]
	str r2, [ip, #0x180]
	ldr r1, =SailHoverBigBird_State_Dive
	str r2, [ip, #0x184]
	str r1, [r0, #0xf4]
	str r2, [ip, #0x128]
	str r2, [ip, #0x138]
	str r2, [ip, #0x13c]
	ldr r3, [ip, #0x120]
	ldr r2, [ip, #0x11c]
	mov r1, r3, asr #2
	add r1, r1, r3, asr #1
	cmp r2, r1
	movlt r1, #1
	strlt r1, [ip, #0x138]
	ldr r2, [r0, #0x18]
	mov r1, #0
	orr r2, r2, #0x10
	str r2, [r0, #0x18]
	bl StageTask__GetCollider
	bl ObjRect__HitAgain
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Rears up, dives past the ship, climbs back firing once badly hurt, and levels out.
NONMATCH_FUNC void SailHoverBigBird_State_Dive(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker               = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    switch (worker->field_128)
    {
        case 0:
            if (work->userWork < 16)
            {
                worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, 0x200, 0x1800);
                if (work->userWork == 15)
                    work->shakeTimer = FLOAT_TO_FX32(8.0);
            }
            else if (work->userWork < 24)
            {
                worker->voyageVelocity.z = ObjSpdDownSet(worker->voyageVelocity.z, 0x300);
            }
            else
            {
                worker->field_128++;
                SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x6D, &work->position);
            }
            work->userWork++;
            break;

        case 1:
            worker->voyageVelocity.z = -(worker->startEmissionColor.x != 0 ? 0x5000 : 0x4000);
            work->dir.z += 0x1000;

            if (voyageManager->voyagePos > worker->voyagePosition.z)
            {
                work->userWork = 0;
                worker->field_128++;
            }
            break;

        case 2:
            worker->voyageVelocity.z = 0x1800;
            work->dir.x              = -0x1800;
            work->dir.z              = 0;

            if (voyageManager->voyagePos + 0x1B000 < worker->voyagePosition.z)
                worker->field_128++;

            if (worker->startEmissionColor.x != 0)
            {
                work->userWork++;
                if (work->userWork > 5)
                {
                    VecFx32 target       = { 0 };
                    VecFx32 playerOffset = { 0 };
                    VecFx32 position     = worker->voyagePosition;
                    VecFx32 from;

                    u16 random       = mtMathRand();
                    work->shakeTimer = FLOAT_TO_FX32(6.0);
                    u16 angle        = 0x4FF - (random & 0x1FE);
                    SailObject_GetCollisionOffset(work, &from);
                    VEC_Subtract(&work->position, &from, &from);
                    SailObject_GetCollisionOffset(worker->player, &playerOffset);
                    worker->voyagePosition.z = voyageManager->voyagePos;
                    SailObject_Func_2166C04(work, &target);
                    VEC_Subtract(&target, &playerOffset, &target);
                    SailHoverShell2__Create(work, &from, &target, 0xDC0, angle, SAILHOVER_SHELL_AIMED);
                    SailHoverShell2__Create(work, &from, &target, 0xDC0, (u16)-angle, SAILHOVER_SHELL_AIMED);

                    worker->voyagePosition = position;
                    worker->startEmissionColor.y++;
                }
            }
            break;

        case 3:
            worker->voyageVelocity.z = ObjSpdDownSet(worker->voyageVelocity.z, 0x200);
            work->dir.x              = -worker->voyageVelocity.z;
            break;
    }

    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    if (worker->field_128 == 3 && worker->voyageVelocity.z == 0)
    {
        work->flag &= ~0x10;
        SailHoverBigBird_StartMove(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0x38
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	ldr r1, [r4, #0x128]
	ldr r5, [r0, #0x98]
	cmp r1, #3
	addls pc, pc, r1, lsl #2
	b _02186B38
_021868D4:
	b _021868E4
	b _0218695C
	b _021869A8
	b _02186B20
_021868E4:
	ldr r0, [r6, #0x28]
	cmp r0, #0x10
	bhs _02186918
	ldr r0, [r4, #0x184]
	mov r1, #0x200
	mov r2, #0x1800
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
	ldr r0, [r6, #0x28]
	cmp r0, #0xf
	moveq r0, #0x8000
	streq r0, [r6, #4]
	b _0218694C
_02186918:
	cmp r0, #0x18
	bhs _02186934
	ldr r0, [r4, #0x184]
	mov r1, #0x300
	bl ObjSpdDownSet
	str r0, [r4, #0x184]
	b _0218694C
_02186934:
	add r0, r1, #1
	str r0, [r4, #0x128]
	ldr r0, [r6, #0x138]
	add r2, r6, #0x44
	mov r1, #0x6d
	bl SailAudio__PlaySpatialSequence
_0218694C:
	ldr r0, [r6, #0x28]
	add r0, r0, #1
	str r0, [r6, #0x28]
	b _02186B38
_0218695C:
	ldr r0, [r4, #0x138]
	cmp r0, #0
	movne r0, #0x5000
	moveq r0, #0x4000
	rsb r0, r0, #0
	str r0, [r4, #0x184]
	ldrh r0, [r6, #0x34]
	add r0, r0, #0x1000
	strh r0, [r6, #0x34]
	ldr r1, [r5, #0x44]
	ldr r0, [r4, #0x178]
	cmp r1, r0
	ble _02186B38
	mov r0, #0
	str r0, [r6, #0x28]
	ldr r0, [r4, #0x128]
	add r0, r0, #1
	str r0, [r4, #0x128]
	b _02186B38
_021869A8:
	mov r0, #0x1800
	str r0, [r4, #0x184]
	rsb r0, r0, #0
	strh r0, [r6, #0x30]
	mov r0, #0
	strh r0, [r6, #0x34]
	ldr r1, [r5, #0x44]
	ldr r0, [r4, #0x178]
	add r1, r1, #0x1b000
	cmp r1, r0
	ldrlt r0, [r4, #0x128]
	addlt r0, r0, #1
	strlt r0, [r4, #0x128]
	ldr r0, [r4, #0x138]
	cmp r0, #0
	beq _02186B38
	ldr r0, [r6, #0x28]
	add r0, r0, #1
	str r0, [r6, #0x28]
	cmp r0, #5
	bls _02186B38
	ldr r3, =_mt_math_rand
	mov r8, #0
	ldr r2, [r3, #0]
	ldr r0, =0x00196225
	ldr r1, =0x3C6EF35F
	str r8, [sp, #0x20]
	mla ip, r2, r0, r1
	mov r7, ip, lsr #0x10
	str r8, [sp, #0x24]
	str r8, [sp, #0x28]
	str r8, [sp, #0x14]
	str r8, [sp, #0x18]
	str r8, [sp, #0x1c]
	add r0, r4, #0x170
	ldmia r0, {r0, r1, r2}
	add r8, sp, #8
	stmia r8, {r0, r1, r2}
	str ip, [r3]
	mov r3, #0x6000
	ldr lr, =0x000001FE
	mov r0, r7, lsl #0x10
	ldr r1, =0x000004FF
	and r0, lr, r0, lsr #16
	sub r0, r1, r0
	mov r2, r0, lsl #0x10
	add r1, sp, #0x2c
	mov r0, r6
	str r3, [r6, #4]
	mov r7, r2, lsr #0x10
	bl SailObject_GetCollisionOffset
	add r1, sp, #0x2c
	add r0, r6, #0x44
	mov r2, r1
	bl VEC_Subtract
	ldr r0, [r4, #0x15c]
	add r1, sp, #0x14
	bl SailObject_GetCollisionOffset
	ldr r1, [r5, #0x44]
	mov r0, r6
	str r1, [r4, #0x178]
	add r1, sp, #0x20
	bl SailObject_Func_2166C04
	add r0, sp, #0x20
	add r1, sp, #0x14
	mov r2, r0
	bl VEC_Subtract
	str r7, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, r6
	add r1, sp, #0x2c
	add r2, sp, #0x20
	mov r3, #0xdc0
	bl SailHoverShell2__Create
	rsb r0, r7, #0
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, r6
	add r1, sp, #0x2c
	add r2, sp, #0x20
	mov r3, #0xdc0
	bl SailHoverShell2__Create
	mov r0, r8
	add r3, r4, #0x170
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r4, #0x13c]
	add r0, r0, #1
	str r0, [r4, #0x13c]
	b _02186B38
_02186B20:
	ldr r0, [r4, #0x184]
	mov r1, #0x200
	bl ObjSpdDownSet
	str r0, [r4, #0x184]
	rsb r0, r0, #0
	strh r0, [r6, #0x30]
_02186B38:
	mov r0, r6
	bl SailObject_ApplyRotation
	mov r0, r6
	bl SailObject_Oscillate
	mov r0, r6
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x128]
	cmp r0, #3
	ldreq r0, [r4, #0x184]
	cmpeq r0, #0
	addne sp, sp, #0x38
	ldmneia sp!, {r4, r5, r6, r7, r8, pc}
	ldr r1, [r6, #0x18]
	mov r0, r6
	bic r1, r1, #0x10
	str r1, [r6, #0x18]
	bl SailHoverBigBird_StartMove
	add sp, sp, #0x38
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Slows a bursting shell down, and removes the shell once it has fallen or hit.
NONMATCH_FUNC void SailHoverShell2_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    if (work->userWork != 0)
    {
        work->velocity.x = ObjShiftSet(work->velocity.x, worker->camPos.x, 3, 0, 0);
        work->velocity.y = ObjShiftSet(work->velocity.y, worker->camPos.y, 3, 0, 0);
        work->velocity.z = ObjShiftSet(work->velocity.z, worker->camPos.z, 3, 0, 0);
    }

    if (work->velocity.y > 0 && work->position.y > 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;

    if ((StageTask__GetCollider(work, 0)->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) != 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r0, [r4, #0x28]
	ldr r5, [r4, #0x124]
	cmp r0, #0
	beq _02186C04
	mov r3, #0
	str r3, [sp]
	ldr r0, [r4, #0x98]
	ldr r1, [r5, #0x10]
	mov r2, #3
	bl ObjShiftSet
	str r0, [r4, #0x98]
	mov r3, #0
	str r3, [sp]
	ldr r0, [r4, #0x9c]
	ldr r1, [r5, #0x14]
	mov r2, #3
	bl ObjShiftSet
	str r0, [r4, #0x9c]
	mov r3, #0
	str r3, [sp]
	ldr r0, [r4, #0xa0]
	ldr r1, [r5, #0x18]
	mov r2, #3
	bl ObjShiftSet
	str r0, [r4, #0xa0]
_02186C04:
	ldr r0, [r4, #0x9c]
	mov r1, #0
	cmp r0, #0
	ldrgt r0, [r4, #0x48]
	cmpgt r0, #0
	ldrgt r0, [r4, #0x18]
	orrgt r0, r0, #4
	strgt r0, [r4, #0x18]
	mov r0, r4
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x200
	ldrne r0, [r4, #0x18]
	orrne r0, r0, #4
	strne r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Splashes a lobbed shell into the water.
NONMATCH_FUNC void SailHoverShell1_State(StageTask *work)
{
#ifdef NON_MATCHING
    if (work->velocity.y > 0 && work->position.y > 0)
    {
        if ((work->userFlag & 2) != 0)
            SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 9, &work->position);
        else
            SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x1C, &work->position);

        StageTask *splash = EffectSailWater08__Create(&work->position);
        splash->userFlag |= 1;
        ShakeScreen(SCREENSHAKE_SMALL_SHORT);
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
    }

    if ((StageTask__GetCollider(work, 0)->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) != 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x9c]
	cmp r0, #0
	ldrgt r0, [r4, #0x48]
	cmpgt r0, #0
	ble _02186CB0
	ldr r0, [r4, #0x24]
	add r2, r4, #0x44
	tst r0, #2
	ldr r0, [r4, #0x138]
	beq _02186C80
	mov r1, #9
	bl SailAudio__PlaySpatialSequence
	b _02186C88
_02186C80:
	mov r1, #0x1c
	bl SailAudio__PlaySpatialSequence
_02186C88:
	add r0, r4, #0x44
	bl EffectSailWater08__Create
	ldr r1, [r0, #0x24]
	orr r1, r1, #1
	str r1, [r0, #0x24]
	mov r0, #2
	bl ShakeScreen
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
_02186CB0:
	mov r0, r4
	mov r1, #0
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x200
	ldrne r0, [r4, #0x18]
	orrne r0, r0, #4
	strne r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts the second gun boat.
NONMATCH_FUNC void SailHoverBoat02_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailHoverBoat02_State);
#else
    // clang-format off
	ldr r1, =SailHoverBoat02_State
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Runs ahead of the ship, firing once it is at range.
NONMATCH_FUNC void SailHoverBoat02_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker               = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    worker->voyageVelocity.z = (worker->objectRef->flags & SAILHOVER_MAPFLAG_STRONG) != 0 ? 0xB00 : 0x800;
    if (worker->voyagePosition.z - voyageManager->voyagePos > 0x51000)
        worker->voyageVelocity.z = 0;

    VecFx32 velocity;
    if (worker->voyagePosition.z - voyageManager->voyagePos > 0x10000)
    {
        if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_ATTACK) != 0 || worker->objectRef->viewRange != 0)
        {
            if (worker->field_128 == 0 && work->userWork == 24)
                worker->field_128 = sSailHoverShotDelays[worker->startEmissionColor.y];
        }
    }

    if (worker->field_128 != 0)
    {
        velocity = worker->voyageVelocity;
        worker->field_128--;
        SailHover_Attack(work, worker->field_128);
    }

    work->dir.y = worker->objectAngle + 0x8000;
    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    if (worker->field_128 == 0)
        work->userWork++;
    else
        worker->voyageVelocity = velocity;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r1, [r4, #0x164]
	ldr r2, [r0, #0x98]
	ldr r0, [r1, #0x34]
	tst r0, #1
	movne r0, #0xb00
	moveq r0, #0x800
	str r0, [r4, #0x184]
	ldr r1, [r4, #0x178]
	ldr r0, [r2, #0x44]
	sub r0, r1, r0
	cmp r0, #0x51000
	movgt r0, #0
	strgt r0, [r4, #0x184]
	ldr r1, [r4, #0x178]
	ldr r0, [r2, #0x44]
	sub r0, r1, r0
	cmp r0, #0x10000
	ble _02186D7C
	ldr r1, [r4, #0x164]
	ldr r0, [r1, #0x34]
	tst r0, #2
	ldreq r0, [r1, #0x28]
	cmpeq r0, #0
	beq _02186D7C
	ldr r0, [r4, #0x128]
	cmp r0, #0
	ldreq r0, [r5, #0x28]
	cmpeq r0, #0x18
	bne _02186D7C
	ldr r1, [r4, #0x13c]
	ldr r0, =_0218C8C8
	ldrb r0, [r0, r1]
	str r0, [r4, #0x128]
_02186D7C:
	ldr r0, [r4, #0x128]
	cmp r0, #0
	beq _02186DAC
	add r0, r4, #0x17c
	add r3, sp, #0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r4, #0x128]
	mov r0, r5
	sub r1, r1, #1
	str r1, [r4, #0x128]
	bl SailHover_Attack
_02186DAC:
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r5
	add r1, r1, #0x8000
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_Oscillate
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x128]
	cmp r0, #0
	bne _02186DF4
	ldr r0, [r5, #0x28]
	add sp, sp, #0xc
	add r0, r0, #1
	str r0, [r5, #0x28]
	ldmia sp!, {r4, r5, pc}
_02186DF4:
	add r0, sp, #0
	add r3, r4, #0x17c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Shows the boat that comes from behind.
NONMATCH_FUNC void SailHoverEnemy_StartPassBy(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_UPDATE;
    work->flag &= ~0x10;
    work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    work->userFlag |= 1;
    SetTaskState(work, SailHoverEnemy_State_PassBy);

    worker->voyageVelocity.z     = 0x800;
    worker->startEmissionColor.x = worker->voyagePosition.z;
#else
    // clang-format off
	ldr r1, [r0, #0x20]
	ldr ip, [r0, #0x124]
	bic r1, r1, #0x20
	bic r1, r1, #0x1000
	str r1, [r0, #0x20]
	ldr r1, [r0, #0x18]
	ldr r2, =SailHoverEnemy_State_PassBy
	bic r1, r1, #0x10
	bic r1, r1, #2
	str r1, [r0, #0x18]
	ldr r3, [r0, #0x24]
	mov r1, #0x800
	orr r3, r3, #1
	str r3, [r0, #0x24]
	str r2, [r0, #0xf4]
	str r1, [ip, #0x184]
	ldr r0, [ip, #0x178]
	str r0, [ip, #0x138]
	bx lr
// clang-format on
#endif
}

// Crosses over to the middle of the course.
NONMATCH_FUNC void SailHoverEnemy_State_PassBy(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    fx32 previous            = worker->voyagePosition.x;
    worker->voyageVelocity.x = SinFX((s32)(u16)(work->userWork << 9)) >> 2;
    if (worker->objectRef->voyagePosition.x < 0)
        worker->voyageVelocity.x = -worker->voyageVelocity.x;

    if (work->userWork > 8 && work->userWork < 72)
        worker->voyageVelocity.z = ObjSpdDownSet(worker->voyageVelocity.z, 0x14);
    else if (work->userWork >= 72)
        worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, 0x48, 0xC00);

    work->dir.y = worker->objectAngle;
    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    work->userWork++;
    if (work->userWork >= 72)
    {
        if ((worker->voyagePosition.x <= 0 && previous > 0) || (worker->voyagePosition.x >= 0 && previous < 0))
        {
            worker->voyagePosition.x = 0;
            SailHoverEnemy_StartWeave(work);
        }
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	ldr r0, [r6, #0x28]
	ldr r1, =FX_SinCosTable_
	mov r0, r0, lsl #0x19
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r0, [r1, r0]
	ldr r5, [r4, #0x170]
	mov r0, r0, asr #2
	str r0, [r4, #0x17c]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x10]
	cmp r0, #0
	ldrlt r0, [r4, #0x17c]
	rsblt r0, r0, #0
	strlt r0, [r4, #0x17c]
	ldr r0, [r6, #0x28]
	cmp r0, #8
	bls _02186EE0
	cmp r0, #0x48
	bhs _02186EE0
	ldr r0, [r4, #0x184]
	mov r1, #0x14
	bl ObjSpdDownSet
	str r0, [r4, #0x184]
	b _02186EFC
_02186EE0:
	cmp r0, #0x48
	blo _02186EFC
	ldr r0, [r4, #0x184]
	mov r1, #0x48
	mov r2, #0xc00
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
_02186EFC:
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r6
	strh r1, [r6, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r6
	bl SailObject_Oscillate
	mov r0, r6
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r6, #0x28]
	add r0, r0, #1
	str r0, [r6, #0x28]
	cmp r0, #0x48
	ldmloia sp!, {r4, r5, r6, pc}
	ldr r0, [r4, #0x170]
	cmp r0, #0
	bgt _02186F48
	cmp r5, #0
	bgt _02186F58
_02186F48:
	cmp r0, #0
	ldmltia sp!, {r4, r5, r6, pc}
	cmp r5, #0
	ldmgeia sp!, {r4, r5, r6, pc}
_02186F58:
	mov r1, #0
	mov r0, r6
	str r1, [r4, #0x170]
	bl SailHoverEnemy_StartWeave
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Starts weaving once in the middle.
NONMATCH_FUNC void SailHoverEnemy_StartWeave(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailHoverEnemy_State_Weave);
    work->userWork = 0;
#else
    // clang-format off
	ldr r2, =SailHoverEnemy_State_Weave
	mov r1, #0
	str r2, [r0, #0xf4]
	str r1, [r0, #0x28]
	bx lr
// clang-format on
#endif
}

// Weaves about the middle, firing at times, until far enough along.
NONMATCH_FUNC void SailHoverEnemy_State_Weave(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    worker->voyageVelocity.x = CosFX((s32)(u16)(work->userWork << 9)) >> 2;
    worker->voyageVelocity.z = SinFX((s32)(u16)(work->userWork << 10)) >> 2;
    worker->voyageVelocity.x = -worker->voyageVelocity.x;
    if (worker->objectRef->voyagePosition.x < 0)
        worker->voyageVelocity.x = -worker->voyageVelocity.x;

    if (worker->field_128 == 0)
    {
        if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_ATTACK) != 0 || worker->objectRef->viewRange != 0)
        {
            if ((work->userWork & 0x1F) == 0)
            {
                worker->startEmissionColor.y = mtMathRand() & 0xF;
                if ((worker->objectRef->flags & SAILHOVER_MAPFLAG_BOB) != 0)
                    worker->startEmissionColor.y &= 7;
                worker->field_128 = sSailHoverShotDelays[worker->startEmissionColor.y];
            }
        }
    }

    if (worker->field_128 != 0)
    {
        worker->field_128--;
        worker->voyageVelocity.x = 0;
        worker->voyageVelocity.z = 0;
        SailHover_Attack(work, worker->field_128);
    }

    work->dir.y = worker->objectAngle;
    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    if (worker->field_128 == 0)
        work->userWork++;

    if (worker->voyagePosition.z - worker->startEmissionColor.x > 0x200000)
        SailHoverEnemy_StartEscape(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r0, [r5, #0x28]
	ldr r1, =FX_SinCosTable_
	mov r0, r0, lsl #0x19
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r0, r0, lsl #1
	add r0, r0, #1
	mov r0, r0, lsl #1
	ldrsh r0, [r1, r0]
	mov r0, r0, asr #2
	str r0, [r4, #0x17c]
	ldr r0, [r5, #0x28]
	mov r0, r0, lsl #0x1a
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r0, [r1, r0]
	mov r0, r0, asr #2
	str r0, [r4, #0x184]
	ldr r0, [r4, #0x17c]
	rsb r0, r0, #0
	str r0, [r4, #0x17c]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x10]
	cmp r0, #0
	ldrlt r0, [r4, #0x17c]
	rsblt r0, r0, #0
	strlt r0, [r4, #0x17c]
	ldr r0, [r4, #0x128]
	cmp r0, #0
	bne _0218709C
	ldr r1, [r4, #0x164]
	ldr r0, [r1, #0x34]
	tst r0, #2
	ldreq r0, [r1, #0x28]
	cmpeq r0, #0
	beq _0218709C
	ldr r0, [r5, #0x28]
	tst r0, #0x1f
	bne _0218709C
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	and r0, r0, #0xf
	str r0, [r4, #0x13c]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #4
	ldrne r0, [r4, #0x13c]
	andne r0, r0, #7
	strne r0, [r4, #0x13c]
	ldr r1, [r4, #0x13c]
	ldr r0, =_0218C8C8
	ldrb r0, [r0, r1]
	str r0, [r4, #0x128]
_0218709C:
	ldr r0, [r4, #0x128]
	cmp r0, #0
	beq _021870C8
	sub r0, r0, #1
	str r0, [r4, #0x128]
	mov r0, #0
	str r0, [r4, #0x17c]
	str r0, [r4, #0x184]
	ldr r1, [r4, #0x128]
	mov r0, r5
	bl SailHover_Attack
_021870C8:
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r5
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_Oscillate
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x128]
	cmp r0, #0
	ldreq r0, [r5, #0x28]
	addeq r0, r0, #1
	streq r0, [r5, #0x28]
	ldr r1, [r4, #0x178]
_02187104:
	ldr r0, [r4, #0x138]
	sub r0, r1, r0
	cmp r0, #0x200000
	ldmleia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl SailHoverEnemy_StartEscape
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// The attack of the kind an enemy was given, called each frame of its warm up with the frames left.
NONMATCH_FUNC void SailHover_Attack(StageTask *work, s32 timer)
{
#ifdef NON_MATCHING
    SailObject *worker               = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    switch (worker->startEmissionColor.y)
    {
        case 0:
            if (timer == 8)
            {
                work->shakeTimer = FLOAT_TO_FX32(4.0);
                VecFx32 from     = work->position;
                from.y -= 0x1800;
                SailHoverShell1__Create(work, &from, &worker->player->position, FALSE);
                EffectSailFlash__Create(&from);
            }
            break;

        case 1:
            if (timer == 12)
            {
                VecFx32 side     = { 0x2000, 0, 0 };
                work->shakeTimer = FLOAT_TO_FX32(8.0);
                VecFx32 from     = work->position;
                from.y -= 0x1800;

                MtxFx33 rotation;
                MTX_RotY33(&rotation, SinFX((s32)voyageManager->angle), CosFX((s32)voyageManager->angle));
                MTX_MultVec33(&side, &rotation, &side);

                VecFx32 target = worker->player->position;
                VEC_Add(&target, &side, &target);
                SailHoverShell1__Create(work, &from, &target, FALSE);

                target = worker->player->position;
                VEC_Subtract(&target, &side, &target);
                SailHoverShell1__Create(work, &from, &target, FALSE);
                EffectSailFlash__Create(&from);
            }
            break;

        case 2:
            if (timer == 16 || timer == 32 || timer == 48)
            {
                work->shakeTimer = FLOAT_TO_FX32(4.0);
                VecFx32 from     = work->position;
                from.y -= 0x1800;
                SailHoverShell1__Create(work, &from, &worker->player->position, FALSE);
                EffectSailFlash__Create(&from);
            }
            break;

        case 3:
            if (timer == 8)
            {
                work->shakeTimer = FLOAT_TO_FX32(4.0);
                SailHover_SpawnTorpedoAhead(work);
            }
            break;

        case 4:
            if (timer == 30 || timer == 50 || timer == 70)
            {
                work->shakeTimer = FLOAT_TO_FX32(4.0);
                SailHover_SpawnTorpedoAhead(work);
            }
            break;

        case 5:
            if (timer == 2)
            {
                VecFx32 from;
                VecFx32 target;

                work->shakeTimer = FLOAT_TO_FX32(4.0);
                SailHoverBigBird_GetAim(work, &from, &target);
                if (worker->objectRef->type < SAILHOVER_TYPE_BIRD)
                    from.y -= FLOAT_TO_FX32(1.0);

                fx32 speed = 0x1300;
                if (worker->objectRef->type == SAILHOVER_TYPE_BOAT01)
                    speed += 0x600;
                SailHoverShell2__Create(work, &from, &target, speed, 0, SAILHOVER_SHELL_AIMED);
            }
            break;

        case 6:
            if (timer == 16)
            {
                VecFx32 from;
                VecFx32 target;

                work->shakeTimer = FLOAT_TO_FX32(6.0);
                SailHoverBigBird_GetAim(work, &from, &target);
                if (worker->objectRef->type < SAILHOVER_TYPE_BIRD)
                    from.y -= FLOAT_TO_FX32(1.0);

                fx32 speed = 0xE00;
                if (worker->objectRef->type == SAILHOVER_TYPE_BOAT01)
                    speed += 0x700;
                SailHoverShell2__Create(work, &from, &target, speed, 0, SAILHOVER_SHELL_AIMED);

                speed = 0xDC0;
                if (worker->objectRef->type == SAILHOVER_TYPE_BOAT01)
                    speed += 0x700;
                SailHoverShell2__Create(work, &from, &target, speed, 0x1A0, SAILHOVER_SHELL_AIMED);
                SailHoverShell2__Create(work, &from, &target, speed, (u16)-0x1A0, SAILHOVER_SHELL_AIMED);
            }
            break;

        case 7:
            if (timer < 90 && timer > 24 && (timer & 3) == 0)
            {
                VecFx32 from;
                VecFx32 target;

                work->shakeTimer = FLOAT_TO_FX32(8.0);
                SailObject_GetCollisionOffset(work, &from);
                SailObject_GetCollisionOffset(worker->player, &target);
                VEC_Subtract(&work->position, &from, &from);
                VEC_Subtract(&worker->player->position, &target, &target);

                if (worker->objectRef->type < SAILHOVER_TYPE_BOAT01_HELD)
                    target.y -= 0x3400;
                if (worker->objectRef->type == SAILHOVER_TYPE_BOAT01_HELD)
                    target.y -= 0x2000;
                if (worker->objectRef->type >= SAILHOVER_TYPE_BIRD)
                    target.y -= FLOAT_TO_FX32(1.0);
                else
                    from.y -= FLOAT_TO_FX32(1.0);

                u16 angle  = 0x7F - (mtMathRand() & 0xFE);
                fx32 speed = 0x1300;
                if (worker->objectRef->type == SAILHOVER_TYPE_BOAT01)
                    speed += 0x600;
                SailHoverShell2__Create(work, &from, &target, speed, angle, SAILHOVER_SHELL_LEVEL);
            }
            break;

        case 8:
            if (timer == 20)
            {
                VecFx32 side     = { 0x2000, 0, 0 };
                work->shakeTimer = FLOAT_TO_FX32(8.0);
                VecFx32 from     = work->position;
                from.y -= 0x1800;

                MtxFx33 rotation;
                MTX_RotY33(&rotation, SinFX((s32)voyageManager->angle), CosFX((s32)voyageManager->angle));
                MTX_MultVec33(&side, &rotation, &side);

                VecFx32 target = worker->player->position;
                VEC_Add(&target, &side, &target);
                SailHoverShell1__Create(work, &from, &target, FALSE);

                target = worker->player->position;
                VEC_Subtract(&target, &side, &target);
                SailHoverShell1__Create(work, &from, &target, FALSE);

                side.x = 0;
                side.y = 0;
                side.z = 0x4000;
                MTX_MultVec33(&side, &rotation, &side);

                target = worker->player->position;
                VEC_Add(&target, &side, &target);
                SailHoverShell1__Create(work, &from, &target, FALSE);

                target = worker->player->position;
                VEC_Subtract(&target, &side, &target);
                SailHoverShell1__Create(work, &from, &target, FALSE);
                EffectSailFlash__Create(&from);
            }
            break;

        case 9:
            if (timer == 20 || timer == 36 || timer == 52 || timer == 68 || timer == 84)
            {
                work->shakeTimer = FLOAT_TO_FX32(4.0);
                VecFx32 from     = work->position;
                from.y -= 0x1800;
                SailHoverShell1__Create(work, &from, &worker->player->position, FALSE);
                EffectSailFlash__Create(&from);
            }
            break;

        case 10:
            if (timer == 2 || timer == 18 || timer == 34)
            {
                VecFx32 from;
                VecFx32 target;

                work->shakeTimer = FLOAT_TO_FX32(8.0);
                SailHoverBigBird_GetAim(work, &from, &target);
                if (worker->objectRef->type < SAILHOVER_TYPE_BIRD)
                    from.y -= FLOAT_TO_FX32(1.0);

                fx32 speed = 0x1300;
                if (worker->objectRef->type == SAILHOVER_TYPE_BOAT01)
                    speed += 0x600;
                SailHoverShell2__Create(work, &from, &target, speed, 0, SAILHOVER_SHELL_AIMED);
            }
            break;

        case 11:
            if (timer == 16 || timer == 48 || timer == 80)
            {
                VecFx32 from;
                VecFx32 target;

                work->shakeTimer = FLOAT_TO_FX32(6.0);
                SailHoverBigBird_GetAim(work, &from, &target);
                if (worker->objectRef->type < SAILHOVER_TYPE_BIRD)
                    from.y -= FLOAT_TO_FX32(1.0);

                fx32 speed = 0xE00;
                if (worker->objectRef->type == SAILHOVER_TYPE_BOAT01)
                    speed += 0x700;
                SailHoverShell2__Create(work, &from, &target, speed, 0, SAILHOVER_SHELL_AIMED);

                speed = 0xDC0;
                if (worker->objectRef->type == SAILHOVER_TYPE_BOAT01)
                    speed += 0x700;
                SailHoverShell2__Create(work, &from, &target, speed, 0x1A0, SAILHOVER_SHELL_AIMED);
                SailHoverShell2__Create(work, &from, &target, speed, (u16)-0x1A0, SAILHOVER_SHELL_AIMED);
            }
            break;

        case 17:
            if (timer == 16)
            {
                VecFx32 from;
                VecFx32 target;

                work->shakeTimer = FLOAT_TO_FX32(6.0);
                SailHoverBigBird_GetAim(work, &from, &target);
                if (worker->objectRef->type < SAILHOVER_TYPE_BIRD)
                    from.y -= FLOAT_TO_FX32(1.0);

                fx32 speed = 0xE00;
                if (worker->objectRef->type == SAILHOVER_TYPE_BOAT01)
                    speed += 0x700;
                SailHoverShell2__Create(work, &from, &target, speed, 0, SAILHOVER_SHELL_AIMED);

                speed = 0xDC0;
                if (worker->objectRef->type == SAILHOVER_TYPE_BOAT01)
                    speed += 0x700;
                SailHoverShell2__Create(work, &from, &target, speed, 0x280, SAILHOVER_SHELL_AIMED);
                SailHoverShell2__Create(work, &from, &target, speed, (u16)-0x280, SAILHOVER_SHELL_AIMED);

                speed = 0xD80;
                if (worker->objectRef->type == SAILHOVER_TYPE_BOAT01)
                    speed += 0x700;
                SailHoverShell2__Create(work, &from, &target, speed, 0x500, SAILHOVER_SHELL_AIMED);
                SailHoverShell2__Create(work, &from, &target, speed, (u16)-0x500, SAILHOVER_SHELL_AIMED);
            }
            break;

        case 12:
        case 14:
            if (timer == 2 || timer == 6 || timer == 10 || timer == 14 || timer == 18)
            {
                VecFx32 target       = { 0 };
                VecFx32 playerOffset = { 0 };
                VecFx32 position     = worker->voyagePosition;
                VecFx32 from;

                work->shakeTimer = FLOAT_TO_FX32(4.0);
                SailObject_GetCollisionOffset(work, &from);
                VEC_Subtract(&work->position, &from, &from);
                SailObject_GetCollisionOffset(worker->player, &playerOffset);
                worker->voyagePosition.z = voyageManager->voyagePos;
                worker->voyagePosition.x = (10 - timer) << 11;
                if (worker->startEmissionColor.y == 14)
                    worker->voyagePosition.x = -worker->voyagePosition.x;
                SailObject_Func_2166C04(work, &target);
                VEC_Subtract(&target, &playerOffset, &target);
                if (worker->objectRef->type < SAILHOVER_TYPE_BIRD)
                    from.y -= FLOAT_TO_FX32(1.0);
                worker->voyagePosition = position;

                fx32 speed = 0x1300;
                if (worker->objectRef->type == SAILHOVER_TYPE_BOAT01)
                    speed = 0x4000;
                SailHoverShell2__Create(work, &from, &target, speed, 0, SAILHOVER_SHELL_AIMED);
            }
            break;

        case 13:
        case 15:
            if (timer == 16 || timer == 32 || timer == 48 || timer == 64 || timer == 80)
            {
                VecFx32 target   = { 0 };
                VecFx32 position = worker->voyagePosition;

                work->shakeTimer = FLOAT_TO_FX32(8.0);
                VecFx32 from     = work->position;
                from.y -= 0x1800;
                worker->voyagePosition.z = voyageManager->voyagePos;
                worker->voyagePosition.x = (48 - timer) * 5 << 6;
                if (worker->startEmissionColor.y == 15)
                    worker->voyagePosition.x = -worker->voyagePosition.x;
                SailObject_Func_2166C04(work, &target);
                worker->voyagePosition = position;
                SailHoverShell1__Create(work, &from, &target, FALSE);
                EffectSailFlash__Create(&from);
            }
            break;

        case 16:
            if (timer == 8)
            {
                work->shakeTimer = FLOAT_TO_FX32(4.0);
                SailHoverBomber__Create(work, &work->position);
            }
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x1a0
	mov r7, r0
	ldr r4, [r7, #0x124]
	mov r6, r1
	bl SailManager__GetWork
	ldr r1, [r4, #0x13c]
	ldr r5, [r0, #0x98]
	cmp r1, #0x11
	addls pc, pc, r1, lsl #2
	b _02187C98
_02187160:
	b _021871A8
	b _02187200
	b _0218748C
	b _02187554
	b _02187578
	b _021875A4
	b _02187694
	b _02187964
	b _021872FC
	b _021874EC
	b _02187618
	b _02187764
	b _02187A90
	b _02187BAC
	b _02187A90
	b _02187BAC
	b _02187C78
	b _0218783C
_021871A8:
	cmp r6, #8
	addne sp, sp, #0x1a0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r0, #0x4000
	str r0, [r7, #4]
	add r0, r7, #0x44
	add r3, sp, #0x194
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [sp, #0x198]
	mov r0, r7
	sub r1, r1, #0x1800
	str r1, [sp, #0x198]
	ldr r2, [r4, #0x15c]
	mov r1, r3
	add r2, r2, #0x44
	mov r3, #0
	bl SailHoverShell1__Create
	add r0, sp, #0x194
	bl EffectSailFlash__Create
	add sp, sp, #0x1a0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02187200:
	cmp r6, #0xc
	addne sp, sp, #0x1a0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r0, =_0218C8BC
	add r3, sp, #0x170
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, #0x8000
	str r0, [r7, #4]
	add r0, r7, #0x44
	add r3, sp, #0x188
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [sp, #0x18c]
	ldr r3, =FX_SinCosTable_
	sub r0, r0, #0x1800
	str r0, [sp, #0x18c]
	ldrh r1, [r5, #0x34]
	add r0, sp, #0x14c
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r5, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r5]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	add r0, sp, #0x170
	add r1, sp, #0x14c
	mov r2, r0
	bl MTX_MultVec33
	ldr r0, [r4, #0x15c]
	add r3, sp, #0x17c
	add r0, r0, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r3
	mov r2, r3
	add r1, sp, #0x170
	bl VEC_Add
	mov r0, r7
	add r1, sp, #0x188
	add r2, sp, #0x17c
	mov r3, #0
	bl SailHoverShell1__Create
	ldr r0, [r4, #0x15c]
	add r3, sp, #0x17c
	add r0, r0, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r3
	mov r2, r3
	add r1, sp, #0x170
	bl VEC_Subtract
	mov r0, r7
	add r1, sp, #0x188
	add r2, sp, #0x17c
	mov r3, #0
	bl SailHoverShell1__Create
	add r0, sp, #0x188
	bl EffectSailFlash__Create
	add sp, sp, #0x1a0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_021872FC:
	cmp r6, #0x14
	addne sp, sp, #0x1a0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r0, =_0218C8A4
	add r3, sp, #0x128
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, #0x8000
	str r0, [r7, #4]
	add r0, r7, #0x44
	add r3, sp, #0x140
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [sp, #0x144]
	ldr r3, =FX_SinCosTable_
	sub r0, r0, #0x1800
	str r0, [sp, #0x144]
	ldrh r1, [r5, #0x34]
	add r0, sp, #0x104
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r5, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r5]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	add r0, sp, #0x128
	add r1, sp, #0x104
	mov r2, r0
	bl MTX_MultVec33
	ldr r0, [r4, #0x15c]
	add r3, sp, #0x134
	add r0, r0, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r3
	mov r2, r3
	add r1, sp, #0x128
	bl VEC_Add
	mov r0, r7
	add r1, sp, #0x140
	add r2, sp, #0x134
	mov r3, #0
	bl SailHoverShell1__Create
	ldr r0, [r4, #0x15c]
	add r3, sp, #0x134
	add r0, r0, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r3
	mov r2, r3
	add r1, sp, #0x128
	bl VEC_Subtract
	mov r0, r7
	add r1, sp, #0x140
	add r2, sp, #0x134
	mov r3, #0
	bl SailHoverShell1__Create
	mov r0, #0
	str r0, [sp, #0x128]
	str r0, [sp, #0x12c]
	mov r0, #0x4000
	str r0, [sp, #0x130]
	add r0, sp, #0x128
	add r1, sp, #0x104
	mov r2, r0
	bl MTX_MultVec33
	ldr r0, [r4, #0x15c]
	add r3, sp, #0x134
	add r0, r0, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r1, sp, #0x128
	mov r0, r3
	mov r2, r3
	bl VEC_Add
	add r1, sp, #0x140
	add r2, sp, #0x134
	mov r0, r7
	mov r3, #0
	bl SailHoverShell1__Create
	ldr r0, [r4, #0x15c]
	add r3, sp, #0x134
	add r0, r0, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r1, sp, #0x128
	mov r0, r3
	mov r2, r3
	bl VEC_Subtract
	mov r0, r7
	add r1, sp, #0x140
	add r2, sp, #0x134
	mov r3, #0
	bl SailHoverShell1__Create
	add r0, sp, #0x140
	bl EffectSailFlash__Create
	add sp, sp, #0x1a0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0218748C:
	cmp r6, #0x10
	cmpne r6, #0x20
	cmpne r6, #0x30
	addne sp, sp, #0x1a0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r0, #0x4000
	str r0, [r7, #4]
	add r0, r7, #0x44
	add r3, sp, #0xf8
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [sp, #0xfc]
	mov r0, r7
	sub r1, r1, #0x1800
	str r1, [sp, #0xfc]
	ldr r2, [r4, #0x15c]
	mov r1, r3
	add r2, r2, #0x44
	mov r3, #0
	bl SailHoverShell1__Create
	add r0, sp, #0xf8
	bl EffectSailFlash__Create
	add sp, sp, #0x1a0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_021874EC:
	cmp r6, #0x14
	cmpne r6, #0x24
	cmpne r6, #0x34
	cmpne r6, #0x44
	cmpne r6, #0x54
	addne sp, sp, #0x1a0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r0, #0x4000
	str r0, [r7, #4]
	add r0, r7, #0x44
	add r3, sp, #0xec
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [sp, #0xf0]
	mov r0, r7
	sub r1, r1, #0x1800
	str r1, [sp, #0xf0]
	ldr r2, [r4, #0x15c]
	mov r1, r3
	add r2, r2, #0x44
	mov r3, #0
	bl SailHoverShell1__Create
	add r0, sp, #0xec
	bl EffectSailFlash__Create
	add sp, sp, #0x1a0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02187554:
	cmp r6, #8
	addne sp, sp, #0x1a0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r1, #0x4000
	mov r0, r7
	str r1, [r7, #4]
	bl SailHover_SpawnTorpedoAhead
	add sp, sp, #0x1a0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02187578:
	cmp r6, #0x1e
	cmpne r6, #0x32
	cmpne r6, #0x46
	addne sp, sp, #0x1a0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r1, #0x4000
	mov r0, r7
	str r1, [r7, #4]
	bl SailHover_SpawnTorpedoAhead
	add sp, sp, #0x1a0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_021875A4:
	cmp r6, #2
	addne sp, sp, #0x1a0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r3, #0x4000
	add r1, sp, #0xe0
	add r2, sp, #0xd4
	mov r0, r7
	str r3, [r7, #4]
	bl SailHoverBigBird_GetAim
	ldr r0, [r4, #0x164]
	mov r3, #0x1300
	ldrh r0, [r0, #0x30]
	add r1, sp, #0xe0
	add r2, sp, #0xd4
	cmp r0, #0x15
	ldrlo r0, [sp, #0xe4]
	sublo r0, r0, #0x1000
	strlo r0, [sp, #0xe4]
	ldr r0, [r4, #0x164]
	mov r4, #0
	ldrh r0, [r0, #0x30]
	cmp r0, #0xb
	str r4, [sp]
	addeq r3, r3, #0x600
	mov r0, r7
	str r4, [sp, #4]
	bl SailHoverShell2__Create
	add sp, sp, #0x1a0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02187618:
	cmp r6, #2
	cmpne r6, #0x12
	cmpne r6, #0x22
	addne sp, sp, #0x1a0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r3, #0x8000
	add r1, sp, #0xc8
	add r2, sp, #0xbc
	mov r0, r7
	str r3, [r7, #4]
	bl SailHoverBigBird_GetAim
	ldr r0, [r4, #0x164]
	mov r3, #0x1300
	ldrh r0, [r0, #0x30]
	add r1, sp, #0xc8
	add r2, sp, #0xbc
	cmp r0, #0x15
	ldrlo r0, [sp, #0xcc]
	sublo r0, r0, #0x1000
	strlo r0, [sp, #0xcc]
	ldr r0, [r4, #0x164]
	mov r4, #0
	ldrh r0, [r0, #0x30]
	cmp r0, #0xb
	str r4, [sp]
	addeq r3, r3, #0x600
	mov r0, r7
	str r4, [sp, #4]
	bl SailHoverShell2__Create
	add sp, sp, #0x1a0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02187694:
	cmp r6, #0x10
	addne sp, sp, #0x1a0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r3, #0x6000
	add r1, sp, #0xb0
	add r2, sp, #0xa4
	mov r0, r7
	str r3, [r7, #4]
	bl SailHoverBigBird_GetAim
	ldr r0, [r4, #0x164]
	mov r5, #0
	ldrh r0, [r0, #0x30]
	mov r3, #0xe00
	add r1, sp, #0xb0
	cmp r0, #0x15
	ldrlo r0, [sp, #0xb4]
	add r2, sp, #0xa4
	sublo r0, r0, #0x1000
	strlo r0, [sp, #0xb4]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #0xb
	str r5, [sp]
	addeq r3, r3, #0x700
	mov r0, r7
	str r5, [sp, #4]
	bl SailHoverShell2__Create
	ldr r0, [r4, #0x164]
	mov r5, #0xdc0
	ldrh r0, [r0, #0x30]
	mov r4, #0x1a0
	add r1, sp, #0xb0
	cmp r0, #0xb
	addeq r5, r5, #0x700
	str r4, [sp]
	mov r4, #0
	add r2, sp, #0xa4
	mov r0, r7
	mov r3, r5
	str r4, [sp, #4]
	bl SailHoverShell2__Create
	ldr r4, =0x0000FE60
	add r1, sp, #0xb0
	str r4, [sp]
	mov r4, #0
	add r2, sp, #0xa4
	mov r0, r7
	mov r3, r5
	str r4, [sp, #4]
	bl SailHoverShell2__Create
	add sp, sp, #0x1a0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02187764:
	cmp r6, #0x10
	cmpne r6, #0x30
	cmpne r6, #0x50
	addne sp, sp, #0x1a0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r3, #0x6000
	add r1, sp, #0x98
	add r2, sp, #0x8c
	mov r0, r7
	str r3, [r7, #4]
	bl SailHoverBigBird_GetAim
	ldr r0, [r4, #0x164]
	mov r5, #0
	ldrh r0, [r0, #0x30]
	mov r3, #0xe00
	add r1, sp, #0x98
	cmp r0, #0x15
	ldrlo r0, [sp, #0x9c]
	add r2, sp, #0x8c
	sublo r0, r0, #0x1000
	strlo r0, [sp, #0x9c]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #0xb
	str r5, [sp]
	addeq r3, r3, #0x700
	mov r0, r7
	str r5, [sp, #4]
	bl SailHoverShell2__Create
	ldr r0, [r4, #0x164]
	mov r5, #0xdc0
	ldrh r0, [r0, #0x30]
	mov r4, #0x1a0
	add r1, sp, #0x98
	cmp r0, #0xb
	addeq r5, r5, #0x700
	str r4, [sp]
	mov r4, #0
	add r2, sp, #0x8c
	mov r0, r7
	mov r3, r5
	str r4, [sp, #4]
	bl SailHoverShell2__Create
	ldr r4, =0x0000FE60
	add r1, sp, #0x98
	str r4, [sp]
	mov r4, #0
	add r2, sp, #0x8c
	mov r0, r7
	mov r3, r5
	str r4, [sp, #4]
	bl SailHoverShell2__Create
	add sp, sp, #0x1a0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0218783C:
	cmp r6, #0x10
	addne sp, sp, #0x1a0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r3, #0x6000
	add r1, sp, #0x80
	add r2, sp, #0x74
	mov r0, r7
	str r3, [r7, #4]
	bl SailHoverBigBird_GetAim
	ldr r0, [r4, #0x164]
	mov r5, #0
	ldrh r0, [r0, #0x30]
	mov r3, #0xe00
	add r1, sp, #0x80
	cmp r0, #0x15
	ldrlo r0, [sp, #0x84]
	add r2, sp, #0x74
	sublo r0, r0, #0x1000
	strlo r0, [sp, #0x84]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #0xb
	str r5, [sp]
	addeq r3, r3, #0x700
	mov r0, r7
	str r5, [sp, #4]
	bl SailHoverShell2__Create
	ldr r0, [r4, #0x164]
	mov r5, #0xdc0
	ldrh r0, [r0, #0x30]
	mov r6, #0x280
	add r1, sp, #0x80
	cmp r0, #0xb
	addeq r5, r5, #0x700
	str r6, [sp]
	mov r6, #0
	add r2, sp, #0x74
	mov r0, r7
	mov r3, r5
	str r6, [sp, #4]
	bl SailHoverShell2__Create
	ldr r0, =0x0000FD80
	add r1, sp, #0x80
	str r0, [sp]
	add r2, sp, #0x74
	mov r0, r7
	mov r3, r5
	str r6, [sp, #4]
	bl SailHoverShell2__Create
	ldr r0, [r4, #0x164]
	mov r5, #0xd80
	ldrh r0, [r0, #0x30]
	mov r4, #0x500
	add r1, sp, #0x80
	cmp r0, #0xb
	addeq r5, r5, #0x700
	str r4, [sp]
	mov r4, #0
	add r2, sp, #0x74
	mov r0, r7
	mov r3, r5
	str r4, [sp, #4]
	bl SailHoverShell2__Create
	mov r4, #0xfb00
	str r4, [sp]
	mov r4, #0
	add r1, sp, #0x80
	add r2, sp, #0x74
	mov r0, r7
	mov r3, r5
	str r4, [sp, #4]
	bl SailHoverShell2__Create
	add sp, sp, #0x1a0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02187964:
	cmp r6, #0x5a
	addge sp, sp, #0x1a0
	ldmgeia sp!, {r3, r4, r5, r6, r7, pc}
	cmp r6, #0x18
	addle sp, sp, #0x1a0
	ldmleia sp!, {r3, r4, r5, r6, r7, pc}
	tst r6, #3
	addne sp, sp, #0x1a0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r2, #0x8000
	add r1, sp, #0x68
	mov r0, r7
	str r2, [r7, #4]
	bl SailObject_GetCollisionOffset
	ldr r0, [r4, #0x15c]
	add r1, sp, #0x5c
	bl SailObject_GetCollisionOffset
	add r1, sp, #0x68
	add r0, r7, #0x44
	mov r2, r1
	bl VEC_Subtract
	ldr r0, [r4, #0x15c]
	add r1, sp, #0x5c
	add r0, r0, #0x44
	mov r2, r1
	bl VEC_Subtract
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #0x13
	ldrlo r0, [sp, #0x60]
	sublo r0, r0, #0x3400
	strlo r0, [sp, #0x60]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #0x13
	ldreq r0, [sp, #0x60]
	subeq r0, r0, #0x2000
	streq r0, [sp, #0x60]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #0x15
	ldrhs r0, [sp, #0x60]
	subhs r0, r0, #0x1000
	strhs r0, [sp, #0x60]
	bhs _02187A24
	ldr r0, [sp, #0x6c]
	sub r0, r0, #0x1000
	str r0, [sp, #0x6c]
_02187A24:
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r5, [r2, #0]
	ldr r1, =0x3C6EF35F
	mov r3, #0x1300
	mla r0, r5, r0, r1
	str r0, [r2]
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	ldr r1, [r4, #0x164]
	mov r0, r0, lsr #0x10
	and r0, r0, #0xfe
	ldrh r1, [r1, #0x30]
	rsb r0, r0, #0x7f
	mov r0, r0, lsl #0x10
	mov r4, r0, lsr #0x10
	cmp r1, #0xb
	str r4, [sp]
	mov r4, #1
	addeq r3, r3, #0x600
	add r1, sp, #0x68
	add r2, sp, #0x5c
	mov r0, r7
	str r4, [sp, #4]
	bl SailHoverShell2__Create
	add sp, sp, #0x1a0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02187A90:
	cmp r6, #2
	cmpne r6, #6
	cmpne r6, #0xa
	cmpne r6, #0xe
	cmpne r6, #0x12
	addne sp, sp, #0x1a0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r0, #0
	add r3, sp, #0x2c
	str r0, [sp, #0x38]
	str r0, [sp, #0x3c]
	str r0, [sp, #0x40]
	str r0, [sp, #0x44]
	str r0, [sp, #0x48]
	str r0, [sp, #0x4c]
	add r0, r4, #0x170
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r2, #0x4000
	add r1, sp, #0x50
	mov r0, r7
	str r2, [r7, #4]
	bl SailObject_GetCollisionOffset
	add r1, sp, #0x50
	add r0, r7, #0x44
	mov r2, r1
	bl VEC_Subtract
	ldr r0, [r4, #0x15c]
	add r1, sp, #0x44
	bl SailObject_GetCollisionOffset
	ldr r1, [r5, #0x44]
	rsb r0, r6, #0xa
	str r1, [r4, #0x178]
	mov r0, r0, lsl #0xb
	str r0, [r4, #0x170]
	ldr r0, [r4, #0x13c]
	add r1, sp, #0x38
	cmp r0, #0xe
	ldreq r0, [r4, #0x170]
	rsbeq r0, r0, #0
	streq r0, [r4, #0x170]
	mov r0, r7
	bl SailObject_Func_2166C04
	add r0, sp, #0x38
	add r1, sp, #0x44
	mov r2, r0
	bl VEC_Subtract
	ldr r0, [r4, #0x164]
	add r3, r4, #0x170
	ldrh r0, [r0, #0x30]
	cmp r0, #0x15
	ldrlo r0, [sp, #0x54]
	sublo r0, r0, #0x1000
	strlo r0, [sp, #0x54]
	add r0, sp, #0x2c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r4, #0x164]
	mov r3, #0x1300
	ldrh r0, [r0, #0x30]
	mov r4, #0
	add r1, sp, #0x50
	cmp r0, #0xb
	str r4, [sp]
	moveq r3, #0x4000
	add r2, sp, #0x38
	mov r0, r7
	str r4, [sp, #4]
	bl SailHoverShell2__Create
	add sp, sp, #0x1a0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02187BAC:
	cmp r6, #0x10
	cmpne r6, #0x20
	cmpne r6, #0x30
	cmpne r6, #0x40
	cmpne r6, #0x50
	addne sp, sp, #0x1a0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r0, #0
	add r3, sp, #8
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	str r0, [sp, #0x1c]
	add r0, r4, #0x170
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	rsb r0, r6, #0x30
	mov r1, #0x8000
	add r3, r0, r0, lsl #2
	add r6, sp, #0x20
	str r1, [r7, #4]
	add r0, r7, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r6, {r0, r1, r2}
	ldr r1, [sp, #0x24]
	mov r0, r3, lsl #6
	sub r1, r1, #0x1800
	str r1, [sp, #0x24]
	ldr r1, [r5, #0x44]
	str r1, [r4, #0x178]
	str r0, [r4, #0x170]
	ldr r0, [r4, #0x13c]
	add r1, sp, #0x14
	cmp r0, #0xf
	ldreq r0, [r4, #0x170]
	rsbeq r0, r0, #0
	streq r0, [r4, #0x170]
	mov r0, r7
	bl SailObject_Func_2166C04
	add r0, sp, #8
	add r3, r4, #0x170
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r1, sp, #0x20
	add r2, sp, #0x14
	mov r0, r7
	mov r3, #0
	bl SailHoverShell1__Create
	add r0, sp, #0x20
	bl EffectSailFlash__Create
	add sp, sp, #0x1a0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02187C78:
	cmp r6, #8
	addne sp, sp, #0x1a0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r2, #0x4000
	mov r0, r7
	add r1, r7, #0x44
	str r2, [r7, #4]
	bl SailHoverBomber__Create
_02187C98:
	add sp, sp, #0x1a0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Starts the escape.
NONMATCH_FUNC void SailHoverEnemy_StartEscape(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailHoverEnemy_State_Escape);
    work->userWork = 0;
#else
    // clang-format off
	ldr r2, =SailHoverEnemy_State_Escape
	mov r1, #0
	str r2, [r0, #0xf4]
	str r1, [r0, #0x28]
	bx lr
// clang-format on
#endif
}

// Speeds away from the ship.
NONMATCH_FUNC void SailHoverEnemy_State_Escape(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    worker->voyageVelocity.x = CosFX((s32)(u16)(work->userWork << 9)) >> 2;
    worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, 0x48, 0x800);
    worker->voyageVelocity.x = -worker->voyageVelocity.x;
    if (worker->objectRef->voyagePosition.x < 0)
        worker->voyageVelocity.x = -worker->voyageVelocity.x;

    work->dir.y = worker->objectAngle;
    SailObject_ApplyRotation(work);
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);

    work->userWork++;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r0, [r5, #0x28]
	ldr r1, =FX_SinCosTable_
	mov r0, r0, lsl #0x19
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r0, r0, lsl #1
	add r0, r0, #1
	mov r0, r0, lsl #1
	ldrsh r0, [r1, r0]
	mov r1, #0x48
	mov r2, #0x800
	mov r0, r0, asr #2
	str r0, [r4, #0x17c]
	ldr r0, [r4, #0x184]
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
	ldr r0, [r4, #0x17c]
	rsb r0, r0, #0
	str r0, [r4, #0x17c]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x10]
	cmp r0, #0
	ldrlt r0, [r4, #0x17c]
	rsblt r0, r0, #0
	strlt r0, [r4, #0x17c]
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r5
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_Oscillate
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r5, #0x28]
	add r0, r0, #1
	str r0, [r5, #0x28]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}
