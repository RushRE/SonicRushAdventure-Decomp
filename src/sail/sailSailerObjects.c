#include <sail/sailSailerObjects.h>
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

// --------------------
// NOTES
// --------------------

// What the sailer's enemies keep in their SailObject worker:
//   field_128             frames left before the next move or shot
//   field_12C             how they steer (SAILSAILER_STEER_*)
//   startEmissionColor.x  the choice made for the present move; for birds and the two big boats, the view range or
//                         the frames left of the move
//   startEmissionColor.y  frames left of the present move, or how long to wait before it
//   startEmissionColor.z  how fast they weave; for the maneuvering boats, frames before the splash sound
//   targetEmissionColor.x how hard a maneuvering boat swerves
//   targetEmissionColor.y moves made in a row, or which round of shots is next
//   targetEmissionColor.z frames left of that round
//   voyagePosition        x across the course, y depth under the water, z along the course
//   voyageVelocity        the same, for their speed
// and in their StageTask: userWork and userTimer, the frames into the present move.

// --------------------
// CONSTANTS
// --------------------

// bits of the map object's flags
#define SAILSAILER_MAPFLAG_STRONG     1 // fires harder rounds, waits longer between them, carries extra options
#define SAILSAILER_MAPFLAG_PASS_LEFT  2 // the passing bird banks left
#define SAILSAILER_MAPFLAG_PASS_RIGHT 4 // the passing bird banks right
#define SAILSAILER_MAPFLAG_PASS_CLIMB 8 // the passing bird climbs

// how a boat steers
#define SAILSAILER_STEER_FASTER  1
#define SAILSAILER_STEER_SLOWER  2
#define SAILSAILER_STEER_RIGHT   4
#define SAILSAILER_STEER_LEFT    8
#define SAILSAILER_STEER_DIVING  0x10 // going under the water
#define SAILSAILER_STEER_FIRED   0x20 // the present move has made its shot

// the torpedo that homes in (in field_12C)
#define SAILSAILER_TORPEDO_ARRIVED 1 // it reached where it was launched at
#define SAILSAILER_TORPEDO_LOCKED  2 // it is close enough to stop turning

// the kinds of map object
#define SAILSAILER_TYPE_BOAT_A   0x3  // the first of the small boats' own kinds
#define SAILSAILER_TYPE_DIVER    0x7  // the first of the four kinds that come up from under the water
#define SAILSAILER_TYPE_BOB      0xB
#define SAILSAILER_TYPE_BOB_LEAP 0xC
#define SAILSAILER_TYPE_BIRD_SWEEP 0x14
#define SAILSAILER_TYPE_BOAT_B   0x15
#define SAILSAILER_TYPE_MANY     0x16
#define SAILSAILER_TYPE_CRUISER  0x17
#define SAILSAILER_TYPE_BOB_FACE 0x1A
#define SAILSAILER_TYPE_BIG_A    0x1B // the big boat03
#define SAILSAILER_TYPE_BIG_B    0x1C // the big boat02

#define SAILSAILER_ANGLE_NONE 0x7FFF // fire a shell with a random spread
#define SAILSAILER_DIVE_DEPTH 0x3400 // how far under the water a boat goes

// the nearest and the farthest a boat keeps across the course
#define SAILSAILER_LATERAL_MIN 0x2A000
#define SAILSAILER_LATERAL_MAX 0x51000

#define SailSailer_Abs(x) ((x) < 0 ? -(x) : (x))

// The length of a flat vector, nearly: the longer side and part of the shorter one.
#define SailSailer_Length(x, z)                                                                                                                                                \
    (SailSailer_Abs(x) > SailSailer_Abs(z) ? MultiplyFX(SailSailer_Abs(x), 0xF5E) + MultiplyFX(SailSailer_Abs(z), 0x65D)                                                      \
                                           : MultiplyFX(SailSailer_Abs(z), 0xF5E) + MultiplyFX(SailSailer_Abs(x), 0x65D))

// --------------------
// VARIABLES
// --------------------

// the move a boat picks after maneuvering: the kind with many moves, then the others
static const u8 sSailSailerAttacksMany[8] = { 0, 0, 0, 0, 1, 6, 6, 7 };
static const u8 sSailSailerAttacks[12]    = { 0, 1, 1, 0, 0, 0, 3, 3, 4, 0, 0, 0 };

// frames each round of shots lasts
static const u8 sSailSailerCruiserRounds[12] = { 10, 16, 22, 32, 16, 22, 28, 40, 10, 26, 42, 64 };
static const u8 sSailSailerWeaveRounds[14]   = { 12, 26, 32, 56, 30, 36, 48, 48, 86, 120, 120, 140, 180, 12 };

// --------------------
// PROTOTYPES
// --------------------

static void SailSailerBoat_Bob(StageTask *work);
static void SailSailerBoat_StartOncoming(StageTask *work);
static void SailSailerBoat_State_Oncoming(StageTask *work);
static void SailSailerBoat_StartDiveAhead(StageTask *work);
static void SailSailerBoat_State_DiveAhead(StageTask *work);
static void SailSailerBoat_StartFromBehind(StageTask *work);
static void SailSailerBoat_State_FromBehind(StageTask *work);
static void SailSailerBoat_StartDiveBack(StageTask *work);
static void SailSailerBoat_State_DiveBack(StageTask *work);
static void SailSailerBoat_StartBroadside(StageTask *work);
static void SailSailerBoat_State_Broadside(StageTask *work);
static void SailSailerBoat_StartSurface(StageTask *work);
static void SailSailerBoat_State_Surface(StageTask *work);
static void SailSailerBoat_StartManeuver(StageTask *work);
static void SailSailerBoat_State_Maneuver(StageTask *work);
static void SailSailerBoat_StartAttack(StageTask *work);
static void SailSailerBoat_State_Attack(StageTask *work);
static void SailSailerBoat_SetVoyagePos(StageTask *work, fx32 ahead, fx32 seaScale, fx32 turnScale);
static void SailSailerBoat_StartAmbush(StageTask *work);
static void SailSailerBoat_State_Ambush(StageTask *work);
static void SailSailerBoat_StartBomberRun(StageTask *work);
static void SailSailerBoat_State_BomberRun(StageTask *work);
static void SailSailerBoat_StartLeap(StageTask *work);
static void SailSailerBoat_State_Leap(StageTask *work);
static void SailSailerBoat_StartSweep(StageTask *work);
static void SailSailerBoat_State_Sweep(StageTask *work);
static void SailSailerBoat_StartFacing(StageTask *work);
static void SailSailerBoat_State_Facing(StageTask *work);
static void SailSailerBoat_StartEscortOncoming(StageTask *work);
static void SailSailerBoat_State_EscortOncoming(StageTask *work);
static void SailSailerBoat_StartSlowDown(StageTask *work);
static void SailSailerBoat_State_SlowDown(StageTask *work);
static void SailSailerBoat_StartPace(StageTask *work);
static void SailSailerBoat_State_Pace(StageTask *work);
static void SailSailerBoat_StartDropBack(StageTask *work);
static void SailSailerBoat_State_DropBack(StageTask *work);
static void SailSailerBoat_StartWander(StageTask *work);
static void SailSailerBoat_State_Wander(StageTask *work);
static void SailSailerBoat_HandleCruiserRounds(StageTask *work);
static void SailSailerBoat_StartWeave(StageTask *work);
static void SailSailerBoat_State_Weave(StageTask *work);
static void SailSailerBoat_HandleWeaveRounds(StageTask *work);
static void SailSailerBoat_StartCrossDive(StageTask *work);
static void SailSailerBoat_State_CrossDive(StageTask *work);
static void SailSailerBoat_StartPassBy(StageTask *work);
static void SailSailerBoat_State_PassBy(StageTask *work);
static void SailSailerBoat_FireShell(StageTask *work, fx32 x, fx32 y, fx32 z, s16 spread);
static void SailShell3_SetupObject(StageTask *work);
static void SailShell3_State(StageTask *work);
static void SailTorpedo_SetupObject(StageTask *work);
static void SailTorpedo_State(StageTask *work);
static void SailSailer_FireHomingTorpedo(StageTask *work, fx32 x, fx32 y, fx32 z);
static void SailTorpedo2_SetupObject(StageTask *work);
static void SailTorpedo2_State(StageTask *work);
static void SailSailer_FireMissile(StageTask *work, fx32 x, fx32 y, fx32 z, fx32 offset, s32 delay);
static void SailMissile_SetupObject(StageTask *work);
static void SailMissile_State_Climb(StageTask *work);
static void SailMissile_StartDive(StageTask *work);
static void SailMissile_State_Dive(StageTask *work);
static void SailMissile_StartReturn(StageTask *work);
static void SailMissile_State_Return(StageTask *work);
static void SailSailer_FireHeavyTorpedo(StageTask *work, fx32 x, fx32 y, fx32 z);
static void SailTorpedo3_SetupObject(StageTask *work);
static void SailTorpedo3_State(StageTask *work);
static void SailSailerBoat_LimitRange(StageTask *work);

// --------------------
// FUNCTIONS
// --------------------

// Creates a bird that flies over the sailer: it waits for it, or passes, sweeps or drops torpedoes.
NONMATCH_FUNC StageTask *SailSailerBird__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_bird.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_92), SailManager__GetArchive());
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);

    work->position.y -= 0x6000;
    worker->voyagePosition.y -= 0x6000;
    worker->maxHealth            = 0x1000;
    worker->health               = 0x1000;
    worker->score                = 200;
    worker->startEmissionColor.x = mapObject->viewRange;
    work->userFlag |= 2 | 0x40000;
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x1D00, NULL);
    worker->collider[0].atkPower = 0x1C000;
    work->scale.x = work->scale.y = work->scale.z = 0x600;
    StageTask__InitSeqPlayer(work);

    if (worker->objectRef->objectRef == NULL)
    {
        SailSailerBoat_StartAmbush(work);
    }
    else
    {
        switch (mapObject->type)
        {
            case 0x12:
            case 0x13:
                SailSailerBoat_StartCrossDive(work);
                break;

            case SAILSAILER_TYPE_BIRD_SWEEP:
                SailSailerBoat_StartSweep(work);
                break;

            case 0x18:
                SailSailerBoat_StartPassBy(work);
                break;
        }
    }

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
	mov r0, #0x5c
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbBirdNsbmd_1
	mov r0, r5
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r0, r5
	bl SailObject_InitCommon
	mov r0, r5
	mov r1, r6
	bl SailObject_InitFromMapObject
	ldr r1, [r5, #0x48]
	mov r0, #0x1000
	sub r1, r1, #0x6000
	str r1, [r5, #0x48]
	ldr r1, [r4, #0x174]
	sub r1, r1, #0x6000
	str r1, [r4, #0x174]
	str r0, [r4, #0x120]
	str r0, [r4, #0x11c]
	mov r0, #0xc8
	str r0, [r4, #0x118]
	ldr r1, [r6, #0x28]
	mov r0, r5
	str r1, [r4, #0x138]
	ldr r2, [r5, #0x24]
	add r1, r4, #0x28
	orr r2, r2, #2
	orr r2, r2, #0x40000
	str r2, [r5, #0x24]
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r5
	mov r2, #0x1d00
	mov r3, r1
	bl SailObject_InitColliderBox
	mov r0, #0x1c000
	str r0, [r4, #0x98]
	mov r0, #0x600
	str r0, [r5, #0x38]
	str r0, [r5, #0x3c]
	str r0, [r5, #0x40]
	mov r0, r5
	bl StageTask__InitSeqPlayer
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x3c]
	cmp r0, #0
	bne _02179788
	mov r0, r5
	bl SailSailerBoat_StartAmbush
	b _021797D8
_02179788:
	ldrh r0, [r6, #0x30]
	sub r0, r0, #0x12
	cmp r0, #6
	addls pc, pc, r0, lsl #2
	b _021797D8
_0217979C:
	b _021797B8
	b _021797B8
	b _021797C4
	b _021797D8
	b _021797D8
	b _021797D8
	b _021797D0
_021797B8:
	mov r0, r5
	bl SailSailerBoat_StartCrossDive
	b _021797D8
_021797C4:
	mov r0, r5
	bl SailSailerBoat_StartSweep
	b _021797D8
_021797D0:
	mov r0, r5
	bl SailSailerBoat_StartPassBy
_021797D8:
	mov r0, r5
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Creates a small boat (the third model); its kind says whether it meets the sailer or comes up behind it.
NONMATCH_FUNC StageTask *SailSailerBoat03__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_s_boat03.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_87), SailManager__GetArchive());
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);

    worker->maxHealth            = 0xF000;
    worker->health               = 0xF000;
    worker->score                = 600;
    worker->startEmissionColor.y = mapObject->viewRange;
    work->userFlag |= 1 | 2 | 0x40000;
    VecFx32 offset = { 0, 0xB00, 0 };
    SailObject_SetCollisionOffset(work, &offset);
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderForObject(work, 0);
    SailObject_InitColliderBox(work, 0, 0x1E00, NULL);
    work->scale.x = work->scale.y = work->scale.z = 0xB00;
    StageTask__InitSeqPlayer(work);

    switch (mapObject->type)
    {
        case SAILSAILER_TYPE_BOAT_A:
        case SAILSAILER_TYPE_BOAT_A + 2:
            SailSailerBoat_StartOncoming(work);
            break;

        case SAILSAILER_TYPE_BOAT_A + 1:
        case SAILSAILER_TYPE_BOAT_A + 3:
            SailSailerBoat_StartFromBehind(work);
            break;

        case SAILSAILER_TYPE_BIG_A:
            worker->maxHealth = 0x28000;
            worker->health    = 0x28000;
            if ((worker->objectRef->flags & SAILSAILER_MAPFLAG_STRONG) != 0)
                SailSailerBoat_StartOncoming(work);
            else
                SailSailerBoat_StartFromBehind(work);
            break;
    }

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
	mov r0, #0x57
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbSBoat03Nsbmd_0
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
	mov r0, #0xf000
	str r0, [r5, #0x120]
	str r0, [r5, #0x11c]
	mov r0, #0x258
	str r0, [r5, #0x118]
	ldr r0, [r6, #0x28]
	mov r1, #0
	str r0, [r5, #0x13c]
	ldr r2, [r4, #0x24]
	mov r0, #0xb00
	orr r2, r2, #3
	orr r2, r2, #0x40000
	str r2, [r4, #0x24]
	str r0, [sp, #0xc]
	str r1, [sp, #8]
	str r1, [sp, #0x10]
	mov r0, r4
	add r1, sp, #8
	bl SailObject_SetCollisionOffset
	mov r0, r4
	add r1, r5, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r0, r4
	mov r1, #0
	bl SailObject_InitColliderForObject
	mov r1, #0
	mov r0, r4
	mov r2, #0x1e00
	mov r3, r1
	bl SailObject_InitColliderBox
	mov r0, #0xb00
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	mov r0, r4
	bl StageTask__InitSeqPlayer
	ldrh r0, [r6, #0x30]
	cmp r0, #6
	bgt _02179928
	cmp r0, #0
	addge pc, pc, r0, lsl #2
	b _02179978
_0217990C:
	b _02179978
	b _02179978
	b _02179978
	b _02179934
	b _02179940
	b _02179934
	b _02179940
_02179928:
	cmp r0, #0x1b
	beq _0217994C
	b _02179978
_02179934:
	mov r0, r4
	bl SailSailerBoat_StartOncoming
	b _02179978
_02179940:
	mov r0, r4
	bl SailSailerBoat_StartFromBehind
	b _02179978
_0217994C:
	mov r0, #0x28000
	str r0, [r5, #0x120]
	str r0, [r5, #0x11c]
	ldr r0, [r5, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #1
	mov r0, r4
	beq _02179974
	bl SailSailerBoat_StartOncoming
	b _02179978
_02179974:
	bl SailSailerBoat_StartFromBehind
_02179978:
	mov r0, r4
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Creates a small boat (the second model) that starts under the water and comes up to fight.
NONMATCH_FUNC StageTask *SailSailerBoat02__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_s_boat02.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_86), SailManager__GetArchive());
    work->userFlag |= 0x20000000 | 0x4000;
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);

    worker->voyagePosition.y += SAILSAILER_DIVE_DEPTH;
    work->userFlag |= 0x8000;
    SailObject_SetLightColors(work, 5);
    worker->maxHealth            = 0xF000;
    worker->health               = 0xF000;
    worker->score                = 800;
    worker->startEmissionColor.y = mapObject->viewRange;
    work->userFlag |= 1 | 2 | 0x40000;
    VecFx32 offset = { 0, 0xB00, 0 };
    SailObject_SetCollisionOffset(work, &offset);
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderForObject(work, 0);
    SailObject_InitColliderBox(work, 0, 0x1E00, NULL);
    work->userFlag |= 0x20;
    work->scale.x = work->scale.y = work->scale.z = 0xB00;
    StageTask__InitSeqPlayer(work);

    switch (mapObject->type)
    {
        case SAILSAILER_TYPE_DIVER:
        case SAILSAILER_TYPE_DIVER + 2:
            SailSailerBoat_StartOncoming(work);
            break;

        case SAILSAILER_TYPE_DIVER + 1:
        case SAILSAILER_TYPE_DIVER + 3:
            SailSailerBoat_StartFromBehind(work);
            break;

        case SAILSAILER_TYPE_BIG_B:
            worker->maxHealth = 0x28000;
            worker->health    = 0x28000;
            if ((worker->objectRef->flags & SAILSAILER_MAPFLAG_STRONG) != 0)
                SailSailerBoat_StartOncoming(work);
            else
                SailSailerBoat_StartFromBehind(work);
            break;
    }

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
	mov r0, #0x56
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbSBoat02Nsbmd_0
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, [r4, #0x24]
	mov r0, r4
	orr r1, r1, #0x20000000
	orr r1, r1, #0x4000
	str r1, [r4, #0x24]
	bl SailObject_InitCommon
	mov r0, r4
	mov r1, r6
	bl SailObject_InitFromMapObject
	ldr r1, [r5, #0x174]
	mov r0, r4
	add r1, r1, #0x3400
	str r1, [r5, #0x174]
	ldr r2, [r4, #0x24]
	mov r1, #5
	orr r2, r2, #0x8000
	str r2, [r4, #0x24]
	bl SailObject_SetLightColors
	mov r0, #0xf000
	str r0, [r5, #0x120]
	str r0, [r5, #0x11c]
	mov r0, #0x320
	str r0, [r5, #0x118]
	ldr r0, [r6, #0x28]
	mov r1, #0
	str r0, [r5, #0x13c]
	ldr r2, [r4, #0x24]
	mov r0, #0xb00
	orr r2, r2, #3
	orr r2, r2, #0x40000
	str r2, [r4, #0x24]
	str r0, [sp, #0xc]
	str r1, [sp, #8]
	str r1, [sp, #0x10]
	mov r0, r4
	add r1, sp, #8
	bl SailObject_SetCollisionOffset
	mov r0, r4
	add r1, r5, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r0, r4
	mov r1, #0
	bl SailObject_InitColliderForObject
	mov r1, #0
	mov r0, r4
	mov r3, r1
	mov r2, #0x1e00
	bl SailObject_InitColliderBox
	ldr r0, [r4, #0x24]
	mov r1, #0xb00
	orr r0, r0, #0x20
	str r0, [r4, #0x24]
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	mov r0, r4
	str r1, [r4, #0x40]
	bl StageTask__InitSeqPlayer
	ldrh r0, [r6, #0x30]
	cmp r0, #0xa
	bgt _02179B0C
	cmp r0, #0
	addge pc, pc, r0, lsl #2
	b _02179B5C
_02179AE0:
	b _02179B5C
	b _02179B5C
	b _02179B5C
	b _02179B5C
	b _02179B5C
	b _02179B5C
	b _02179B5C
	b _02179B18
	b _02179B24
	b _02179B18
	b _02179B24
_02179B0C:
	cmp r0, #0x1c
	beq _02179B30
	b _02179B5C
_02179B18:
	mov r0, r4
	bl SailSailerBoat_StartOncoming
	b _02179B5C
_02179B24:
	mov r0, r4
	bl SailSailerBoat_StartFromBehind
	b _02179B5C
_02179B30:
	mov r0, #0x28000
	str r0, [r5, #0x120]
	str r0, [r5, #0x11c]
	ldr r0, [r5, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #1
	mov r0, r4
	beq _02179B58
	bl SailSailerBoat_StartOncoming
	b _02179B5C
_02179B58:
	bl SailSailerBoat_StartFromBehind
_02179B5C:
	mov r0, r4
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Creates the big bob (the first model): it lies in wait, leaps or turns to face the sailer.
NONMATCH_FUNC StageTask *SailSailerBigBob01__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_bigbob01.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_88), SailManager__GetArchive());
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);

    work->position.y -= 0x2700;
    worker->voyagePosition.y -= 0x2700;
    worker->maxHealth            = 0x8000;
    worker->health               = 0x8000;
    worker->score                = 300;
    worker->startEmissionColor.x = mapObject->viewRange;
    work->userFlag |= 2 | 0x40000;
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x2800, NULL);
    StageTask__GetCollider(work, 0)->hitPower = 0;
    StageTask__InitSeqPlayer(work);

    switch (mapObject->type)
    {
        case SAILSAILER_TYPE_BOB_LEAP:
            SailSailerBoat_StartLeap(work);
            break;

        case SAILSAILER_TYPE_BOB_FACE:
            SailSailerBoat_StartFacing(work);
            break;

        case SAILSAILER_TYPE_BOB:
        default:
            SailSailerBoat_StartAmbush(work);
            break;
    }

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
	mov r0, #0x58
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbBigbob01Nsbm_0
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
	ldr r1, [r5, #0x48]
	mov r0, #0x8000
	sub r1, r1, #0x2700
	str r1, [r5, #0x48]
	ldr r1, [r4, #0x174]
	mov r2, #0
	sub r1, r1, #0x2700
	str r1, [r4, #0x174]
	str r0, [r4, #0x120]
	str r0, [r4, #0x11c]
	mov r0, #0x12c
	str r0, [r4, #0x118]
	ldr r1, [r6, #0x28]
	mov r0, r5
	str r1, [r4, #0x138]
	ldr r3, [r5, #0x24]
	add r1, r4, #0x28
	orr r3, r3, #2
	orr r3, r3, #0x40000
	str r3, [r5, #0x24]
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r5
	mov r2, #0x2800
	mov r3, r1
	bl SailObject_InitColliderBox
	mov r0, r5
	mov r1, #0
	bl StageTask__GetCollider
	mov r1, #0
	strh r1, [r0, #0x2c]
	mov r0, r5
	bl StageTask__InitSeqPlayer
	ldrh r0, [r6, #0x30]
	cmp r0, #0xb
	beq _02179C84
	cmp r0, #0xc
	beq _02179C90
	cmp r0, #0x1a
	beq _02179C9C
_02179C84:
	mov r0, r5
	bl SailSailerBoat_StartAmbush
	b _02179CA4
_02179C90:
	mov r0, r5
	bl SailSailerBoat_StartLeap
	b _02179CA4
_02179C9C:
	mov r0, r5
	bl SailSailerBoat_StartFacing
_02179CA4:
	mov r0, r5
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Creates the big bob (the second model), which lies in wait.
NONMATCH_FUNC StageTask *SailSailerBigBob02__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_bigbob02.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_89), SailManager__GetArchive());
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);

    work->position.y -= 0x6000;
    worker->voyagePosition.y -= 0x6000;
    worker->maxHealth            = 0x8000;
    worker->health               = 0x8000;
    worker->score                = 400;
    worker->startEmissionColor.x = mapObject->viewRange;
    work->userFlag |= 2 | 0x40000;
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x2800, NULL);
    StageTask__GetCollider(work, 0)->hitPower = 0;
    StageTask__InitSeqPlayer(work);
    SailSailerBoat_StartAmbush(work);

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
	mov r0, #0x59
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbBigbob02Nsbm_0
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
	ldr r1, [r5, #0x48]
	mov r0, #0x8000
	sub r1, r1, #0x6000
	str r1, [r5, #0x48]
	ldr r1, [r4, #0x174]
	mov r2, #0
	sub r1, r1, #0x6000
	str r1, [r4, #0x174]
	str r0, [r4, #0x120]
	str r0, [r4, #0x11c]
	mov r0, #0x190
	str r0, [r4, #0x118]
	ldr r1, [r6, #0x28]
	mov r0, r5
	str r1, [r4, #0x138]
	ldr r3, [r5, #0x24]
	add r1, r4, #0x28
	orr r3, r3, #2
	orr r3, r3, #0x40000
	str r3, [r5, #0x24]
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r5
	mov r2, #0x2800
	mov r3, r1
	bl SailObject_InitColliderBox
	mov r0, r5
	mov r1, #0
	bl StageTask__GetCollider
	mov r1, #0
	strh r1, [r0, #0x2c]
	mov r0, r5
	bl StageTask__InitSeqPlayer
	mov r0, r5
	bl SailSailerBoat_StartAmbush
	mov r0, r5
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Creates a cruiser, which either meets the sailer or keeps pace with it.
NONMATCH_FUNC StageTask *SailSailerCruiser__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_cruiser.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_90), SailManager__GetArchive());
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);

    worker->maxHealth            = 0x44C000;
    worker->health               = 0x44C000;
    worker->score                = 5000;
    worker->startEmissionColor.x = mapObject->viewRange;
    work->userFlag |= 2 | 4 | 0x40000;
    VecFx32 offset = { 0, 0x1A00, 0 };
    SailObject_SetCollisionOffset(work, &offset);
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderForCommon(work, &worker->collider[1], 3);
    SailObject_InitColliderForObject(work, 0);
    SailObject_InitColliderForObject(work, 3);
    worker->collider[0].flags |= SAILCOLLIDER_FLAG_20;
    worker->collider[1].flags |= SAILCOLLIDER_FLAG_20;

    VecFx32 stern = { 0, 0, -0x4800 };
    SailObject_InitColliderBox(work, 0, 0x4C00, &stern);
    VecFx32 bow = { 0, 0x1000, 0x6200 };
    SailObject_InitColliderBox(work, 3, 0x6800, &bow);
    work->userFlag |= 1 | 0x1000000;
    StageTask__InitSeqPlayer(work);

    switch (mapObject->type)
    {
        case 0xE:
        case 0x10:
            SailSailerBoat_StartEscortOncoming(work);
            break;

        case 0xF:
        case 0x11:
            SailSailerBoat_StartPace(work);
            break;
    }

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
	mov r0, #0x5a
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbCruiserNsbmd_0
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
	ldr r1, =0x0044C000
	ldr r0, =0x00001388
	str r1, [r4, #0x120]
	str r1, [r4, #0x11c]
	str r0, [r4, #0x118]
	ldr r0, [r6, #0x28]
	mov r1, #0
	str r0, [r4, #0x138]
	ldr r2, [r5, #0x24]
	mov r0, #0x1a00
	orr r2, r2, #6
	orr r2, r2, #0x40000
	str r2, [r5, #0x24]
	str r0, [sp, #0xc]
	str r1, [sp, #8]
	str r1, [sp, #0x10]
	mov r0, r5
	add r1, sp, #8
	bl SailObject_SetCollisionOffset
	mov r0, r5
	add r1, r4, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r0, r5
	add r1, r4, #0xa0
	mov r2, #3
	bl SailObject_InitColliderForCommon
	mov r0, r5
	mov r1, #0
	bl SailObject_InitColliderForObject
	mov r0, r5
	mov r1, #3
	bl SailObject_InitColliderForObject
	ldrh r1, [r4, #0x9c]
	add r0, r4, #0x100
	add r3, sp, #8
	orr r1, r1, #0x20
	strh r1, [r4, #0x9c]
	ldrh r1, [r0, #0x14]
	mov r2, #0x4c00
	orr r1, r1, #0x20
	strh r1, [r0, #0x14]
	mov r1, #0
	sub r4, r1, #0x4800
	mov r0, r5
	str r1, [sp, #8]
	str r1, [sp, #0xc]
	str r4, [sp, #0x10]
	bl SailObject_InitColliderBox
	mov r4, #0
	mov r2, #0x1000
	mov r1, #0x6200
	str r2, [sp, #0xc]
	str r1, [sp, #0x10]
	add r3, sp, #8
	mov r0, r5
	str r4, [sp, #8]
	mov r1, #3
	mov r2, #0x6800
	bl SailObject_InitColliderBox
	ldr r1, [r5, #0x24]
	mov r0, r5
	orr r1, r1, #1
	orr r1, r1, #0x1000000
	str r1, [r5, #0x24]
	bl StageTask__InitSeqPlayer
	ldrh r0, [r6, #0x30]
	sub r0, r0, #0xe
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	b _02179F80
_02179F5C:
	b _02179F6C
	b _02179F78
	b _02179F6C
	b _02179F78
_02179F6C:
	mov r0, r5
	bl SailSailerBoat_StartEscortOncoming
	b _02179F80
_02179F78:
	mov r0, r5
	bl SailSailerBoat_StartPace
_02179F80:
	mov r0, r5
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Creates a big boat (the first model), which comes to meet the sailer.
NONMATCH_FUNC StageTask *SailSailerBoat01__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_s_boat01.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_85), SailManager__GetArchive());
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);

    worker->maxHealth = 0x1F4000;
    worker->health    = 0x1F4000;
    worker->score     = 2000;
    work->userFlag |= 1;
    worker->startEmissionColor.y = mapObject->viewRange;
    if (worker->startEmissionColor.y == 0)
        worker->startEmissionColor.y = 200;
    work->userFlag |= 2 | 4 | 0x40000;
    VecFx32 offset = { 0, 0x1600, 0 };
    SailObject_SetCollisionOffset(work, &offset);
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderForObject(work, 0);
    SailObject_InitColliderBox(work, 0, 0x3C00, NULL);
    worker->collider[0].flags |= SAILCOLLIDER_FLAG_20;
    StageTask__InitSeqPlayer(work);
    SailSailerBoat_StartOncoming(work);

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
	ldr r2, =aSbSBoat01Nsbmd_0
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
	mov r0, #0x1f4000
	str r0, [r5, #0x120]
	str r0, [r5, #0x11c]
	mov r0, #0x7d0
	str r0, [r5, #0x118]
	ldr r0, [r4, #0x24]
	add r1, sp, #8
	orr r0, r0, #1
	str r0, [r4, #0x24]
	ldr r0, [r6, #0x28]
	mov r3, #0
	str r0, [r5, #0x13c]
	cmp r0, #0
	moveq r0, #0xc8
	streq r0, [r5, #0x13c]
	ldr r0, [r4, #0x24]
	orr r0, r0, #6
	orr r2, r0, #0x40000
	str r2, [r4, #0x24]
	mov r2, #0x1600
	mov r0, r4
	str r3, [sp, #8]
	str r2, [sp, #0xc]
	str r3, [sp, #0x10]
	bl SailObject_SetCollisionOffset
	mov r0, r4
	add r1, r5, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r0, r4
	mov r1, #0
	bl SailObject_InitColliderForObject
	mov r1, #0
	mov r0, r4
	mov r2, #0x3c00
	mov r3, r1
	bl SailObject_InitColliderBox
	ldrh r1, [r5, #0x9c]
	mov r0, r4
	orr r1, r1, #0x20
	strh r1, [r5, #0x9c]
	bl StageTask__InitSeqPlayer
	mov r0, r4
	bl SailSailerBoat_StartOncoming
	mov r0, r4
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Creates a big boat of the second model, which comes up from under the water to meet the sailer.
NONMATCH_FUNC StageTask *SailSailerBoat02_2__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_s_boat02.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_86), SailManager__GetArchive());
    work->userFlag |= 0x20000000 | 0x4000;
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);

    worker->voyagePosition.y += SAILSAILER_DIVE_DEPTH;
    work->userFlag |= 0x8000;
    SailObject_SetLightColors(work, 5);
    worker->maxHealth = 0x1A4000;
    worker->health    = 0x1A4000;
    worker->score     = 2500;
    work->userFlag |= 1;
    worker->startEmissionColor.y = mapObject->viewRange;
    if (worker->startEmissionColor.y == 0)
        worker->startEmissionColor.y = 200;
    work->userFlag |= 2 | 4 | 0x40000;
    VecFx32 offset = { 0, 0x1600, 0 };
    SailObject_SetCollisionOffset(work, &offset);
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderForObject(work, 0);
    SailObject_InitColliderBox(work, 0, 0x3C00, NULL);
    worker->collider[0].flags |= SAILCOLLIDER_FLAG_20;
    work->userFlag |= 0x20;
    StageTask__InitSeqPlayer(work);
    SailSailerBoat_StartOncoming(work);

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
	mov r0, #0x56
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbSBoat02Nsbmd_0
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, [r4, #0x24]
	mov r0, r4
	orr r1, r1, #0x20000000
	orr r1, r1, #0x4000
	str r1, [r4, #0x24]
	bl SailObject_InitCommon
	mov r0, r4
	mov r1, r6
	bl SailObject_InitFromMapObject
	ldr r1, [r5, #0x174]
	mov r0, r4
	add r1, r1, #0x3400
	str r1, [r5, #0x174]
	ldr r2, [r4, #0x24]
	mov r1, #5
	orr r2, r2, #0x8000
	str r2, [r4, #0x24]
	bl SailObject_SetLightColors
	mov r0, #0x1a4000
	str r0, [r5, #0x120]
	str r0, [r5, #0x11c]
	ldr r0, =0x000009C4
	add r1, sp, #8
	str r0, [r5, #0x118]
	ldr r0, [r4, #0x24]
	mov r3, #0
	orr r0, r0, #1
	str r0, [r4, #0x24]
	ldr r0, [r6, #0x28]
	str r0, [r5, #0x13c]
	cmp r0, #0
	moveq r0, #0xc8
	streq r0, [r5, #0x13c]
	ldr r0, [r4, #0x24]
	orr r2, r0, #6
	orr r0, r2, #0x40000
	orr r2, r0, #2
	str r2, [r4, #0x24]
	mov r2, #0x1600
	mov r0, r4
	str r3, [sp, #8]
	str r2, [sp, #0xc]
	str r3, [sp, #0x10]
	bl SailObject_SetCollisionOffset
	mov r0, r4
	add r1, r5, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r0, r4
	mov r1, #0
	bl SailObject_InitColliderForObject
	mov r1, #0
	mov r0, r4
	mov r2, #0x3c00
	mov r3, r1
	bl SailObject_InitColliderBox
	ldrh r1, [r5, #0x9c]
	mov r0, r4
	orr r1, r1, #0x20
	strh r1, [r5, #0x9c]
	ldr r1, [r4, #0x24]
	orr r1, r1, #0x20
	str r1, [r4, #0x24]
	bl StageTask__InitSeqPlayer
	mov r0, r4
	bl SailSailerBoat_StartOncoming
	mov r0, r4
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Creates the second cruiser, which keeps pace with the sailer.
NONMATCH_FUNC StageTask *SailSailerCruiser02__Create(SailEventManagerObject *mapObject)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_cruiser02.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_93), SailManager__GetArchive());
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);
    SailObject_InitFromMapObject(work, mapObject);

    worker->maxHealth            = 0x690000;
    worker->health               = 0x690000;
    worker->score                = 5000;
    worker->startEmissionColor.x = mapObject->viewRange;
    work->userFlag |= 2 | 4 | 0x40000 | 0x1000000;
    VecFx32 offset = { 0, 0x1A00, 0 };
    SailObject_SetCollisionOffset(work, &offset);
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderForCommon(work, &worker->collider[1], 3);
    SailObject_InitColliderForObject(work, 0);
    SailObject_InitColliderForObject(work, 3);
    worker->collider[0].flags |= SAILCOLLIDER_FLAG_20;
    worker->collider[1].flags |= SAILCOLLIDER_FLAG_20;

    VecFx32 stern = { 0, 0, -0x4800 };
    SailObject_InitColliderBox(work, 0, 0x4C00, &stern);
    VecFx32 bow = { 0, 0x1000, 0x6200 };
    SailObject_InitColliderBox(work, 3, 0x6800, &bow);
    work->userFlag |= 1;
    StageTask__InitSeqPlayer(work);
    SailSailerBoat_StartPace(work);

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
	mov r0, #0x5d
	bl GetObjectFileWork
	mov r7, r0
	bl SailManager__GetArchive
	str r7, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbCruiser02Nsb_0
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
	mov r0, #0x690000
	str r0, [r4, #0x120]
	str r0, [r4, #0x11c]
	ldr r0, =0x00001388
	mov r1, #0x1a00
	str r0, [r4, #0x118]
	ldr r0, [r6, #0x28]
	mov r2, #0
	str r0, [r4, #0x138]
	ldr r3, [r5, #0x24]
	mov r0, r5
	orr r3, r3, #6
	orr r3, r3, #0x1040000
	str r3, [r5, #0x24]
	str r1, [sp, #0xc]
	add r1, sp, #8
	str r2, [sp, #8]
	str r2, [sp, #0x10]
	bl SailObject_SetCollisionOffset
	mov r0, r5
	add r1, r4, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r0, r5
	add r1, r4, #0xa0
	mov r2, #3
	bl SailObject_InitColliderForCommon
	mov r0, r5
	mov r1, #0
	bl SailObject_InitColliderForObject
	mov r0, r5
	mov r1, #3
	bl SailObject_InitColliderForObject
	ldrh r0, [r4, #0x9c]
	mov r1, #0
	add r3, sp, #8
	orr r0, r0, #0x20
	strh r0, [r4, #0x9c]
	add r0, r4, #0x100
	ldrh r2, [r0, #0x14]
	sub r4, r1, #0x4800
	orr r2, r2, #0x20
	strh r2, [r0, #0x14]
	mov r0, r5
	mov r2, #0x4c00
	str r1, [sp, #8]
	str r1, [sp, #0xc]
	str r4, [sp, #0x10]
	bl SailObject_InitColliderBox
	mov r4, #0
	mov r2, #0x1000
	mov r1, #0x6200
	str r2, [sp, #0xc]
	str r1, [sp, #0x10]
	add r3, sp, #8
	mov r0, r5
	str r4, [sp, #8]
	mov r1, #3
	mov r2, #0x6800
	bl SailObject_InitColliderBox
	ldr r1, [r5, #0x24]
	mov r0, r5
	orr r1, r1, #1
	str r1, [r5, #0x24]
	bl StageTask__InitSeqPlayer
	mov r0, r5
	bl SailSailerBoat_StartPace
	mov r0, r5
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Fires a shell in an arc.
NONMATCH_FUNC StageTask *SailShell3__Create(StageTask *parent, VecFx32 *position, fx32 speed, u16 angle, u16 loft)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjObjectAction3dBACLoad(work, NULL, "sb_shell.bac", 0, 0, GetObjectDataWork(OBJDATAWORK_50), SailManager__GetArchive());
    ObjObjectActionAllocTexture(work, 0, 0, GetObjectFileWork(OBJDATAWORK_64));
    work->obj_2dIn3d->ani.animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS | ANIMATOR_FLAG_DISABLE_PALETTES;
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_43;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    StageTask__SetAnimation(work, 1);
    SailObject_InitCommon(work);

    work->position = *position;
    worker->score  = 100;
    work->userFlag |= 1 | 2 | 0x800000;
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x1600, NULL);
    worker->collider[0].atkPower = 0x24000;

    work->moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    work->gravityStrength  = 0x60;
    work->terminalVelocity = 0x2000;
    work->velocity.x       = MultiplyFX(speed, SinFX((s32)angle));
    work->velocity.z       = MultiplyFX(speed, CosFX((s32)angle));
    work->velocity.y       = 0;
    work->velocity.y       = -(work->gravityStrength * (loft >> 1));
    work->velocity.y += mtMathRand() & 0x3FF;

    StageTask__InitSeqPlayer(work);
    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x2A, &work->position);
    SailShell3_SetupObject(work);
    work->scale.x = work->scale.y = work->scale.z = MultiplyFX(work->scale.x, 0xA00);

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
	ldr r2, =aSbShellBac_2
	mov r0, r5
	mov r3, r1
	bl ObjObjectAction3dBACLoad
	mov r0, #0x40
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
	mov r3, #0x64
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
	mov r2, #0x1600
	mov r3, r1
	bl SailObject_InitColliderBox
	mov r0, r6, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r2, r0, lsl #1
	add r0, r2, #1
	ldr r1, =FX_SinCosTable_
	mov r2, r2, lsl #1
	mov r0, r0, lsl #1
	ldrsh r2, [r1, r2]
	ldrsh r1, [r1, r0]
	mov r8, #0x24000
	smull r0, r3, r7, r2
	adds r6, r0, #0x800
	str r8, [r4, #0x98]
	ldr r2, [r5, #0x1c]
	ldrh r0, [sp, #0x28]
	orr r8, r2, #0x80
	smull r2, r1, r7, r1
	adc r3, r3, #0
	adds r2, r2, #0x800
	mov r4, r6, lsr #0xc
	str r8, [r5, #0x1c]
	mov r6, #0x60
	str r6, [r5, #0xd8]
	mov r6, #0x2000
	str r6, [r5, #0xdc]
	orr r4, r4, r3, lsl #20
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	str r4, [r5, #0x98]
	orr r2, r2, r1, lsl #20
	str r2, [r5, #0xa0]
	mov r1, #0
	str r1, [r5, #0x9c]
	ldr r1, [r5, #0xd8]
	mov r0, r0, asr #1
	mul r0, r1, r0
	rsb r0, r0, #0
	ldr r3, =_mt_math_rand
	str r0, [r5, #0x9c]
	ldr r4, [r3, #0]
	ldr r0, =0x00196225
	ldr r1, =0x3C6EF35F
	ldr r2, =0x000003FF
	mla r0, r4, r0, r1
	str r0, [r3]
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	ldr r1, [r5, #0x9c]
	and r0, r2, r0, lsr #16
	add r1, r1, r0
	mov r0, r5
	str r1, [r5, #0x9c]
	bl StageTask__InitSeqPlayer
	ldr r0, [r5, #0x138]
	add r2, r5, #0x44
	mov r1, #0x2a
	bl SailAudio__PlaySpatialSequence
	mov r0, r5
	bl SailShell3_SetupObject
	ldr r2, [r5, #0x38]
	mov r0, #0xa00
	umull r4, r3, r2, r0
	mov r1, #0
	adds r4, r4, #0x800
	mla r3, r2, r1, r3
	mov r1, r2, asr #0x1f
	mla r3, r1, r0, r3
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

// Drops a bomb, which falls as a shell does.
NONMATCH_FUNC StageTask *SailBomber3__Create(StageTask *parent, VecFx32 *position)
{
#ifdef NON_MATCHING
    if ((SailManager__GetWork()->flags & SAILMANAGER_FLAG_200) != 0)
        return NULL;

    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjObjectAction3dBACLoad(work, NULL, "sb_bomber.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_36), SailManager__GetArchive());
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_43;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SailObject_InitCommon(work);

    work->position = *position;
    worker->score  = 100;
    work->userFlag |= 1 | 2 | 0x800000;
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x2000, NULL);
    worker->collider[0].atkPower = 0x14000;

    work->moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    work->gravityStrength  = 0x60;
    work->terminalVelocity = 0x2000;

    StageTask__InitSeqPlayer(work);
    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x2A, &work->position);
    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x2C, &work->position);
    SailShell3_SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r6, r1
	bl SailManager__GetWork
	ldr r0, [r0, #0x24]
	tst r0, #0x200
	addne sp, sp, #0xc
	movne r0, #0
	ldmneia sp!, {r4, r5, r6, r7, pc}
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
	ldr r2, =aSbBomberBac_1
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
	add ip, r5, #0x44
	ldmia r6, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	mov r3, #0x64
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
	mov r2, #0x2000
	mov r3, r1
	bl SailObject_InitColliderBox
	mov r0, #0x14000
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
	mov r1, #0x2a
	add r2, r5, #0x44
	bl SailAudio__PlaySpatialSequence
	ldr r0, [r5, #0x138]
	mov r1, #0x2c
	add r2, r5, #0x44
	bl SailAudio__PlaySpatialSequence
	mov r0, r5
	bl SailShell3_SetupObject
	mov r0, r5
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Launches a torpedo that runs straight.
NONMATCH_FUNC StageTask *SailTorpedo__Create(StageTask *parent, VecFx32 *position, u16 angle, fx32 speed)
{
#ifdef NON_MATCHING
    if ((SailManager__GetWork()->flags & SAILMANAGER_FLAG_200) != 0)
        return NULL;

    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_torpedo.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_35), SailManager__GetArchive());
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);

    work->position = *position;
    worker->score  = 100;
    work->userFlag |= 8 | 0x800000;
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x1800, NULL);
    worker->collider[0].atkPower = 0x10000;

    work->moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    work->gravityStrength  = 0x60;
    work->terminalVelocity = 0x2000;
    work->velocity.x       = MultiplyFX(speed, SinFX((s32)angle));
    work->velocity.z       = MultiplyFX(speed, CosFX((s32)angle));
    work->userWork        = (u16)speed;
    work->dir.y            = angle;

    StageTask__InitSeqPlayer(work);
    SailTorpedo_SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #8
	mov r8, r1
	mov r7, r2
	mov r6, r3
	bl SailManager__GetWork
	ldr r0, [r0, #0x24]
	tst r0, #0x200
	addne sp, sp, #8
	movne r0, #0
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	bl CreateStageTask_
	mov r5, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r5
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r4, r0
	mov r0, #0x23
	bl GetObjectFileWork
	mov r9, r0
	bl SailManager__GetArchive
	str r9, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbTorpedoNsbmd_0
	mov r0, r5
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, [r5, #0x24]
	mov r0, r5
	orr r1, r1, #0x20000000
	str r1, [r5, #0x24]
	bl SailObject_InitCommon
	add ip, r5, #0x44
	ldmia r8, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	mov r3, #0x64
	str r3, [r4, #0x118]
	ldr r1, [r5, #0x24]
	mov r0, r5
	orr r1, r1, #8
	orr r1, r1, #0x800000
	str r1, [r5, #0x24]
	add r1, r4, #0x28
	mov r2, #0
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r5
	mov r2, #0x1800
	mov r3, r1
	bl SailObject_InitColliderBox
	mov r0, #0x10000
	str r0, [r4, #0x98]
	ldr r1, [r5, #0x1c]
	mov r0, #0x60
	orr r1, r1, #0x80
	str r1, [r5, #0x1c]
	str r0, [r5, #0xd8]
	mov r0, #0x2000
	str r0, [r5, #0xdc]
	mov r0, r7, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r0, r0, lsl #1
	mov r1, r0, lsl #1
	ldr r2, =FX_SinCosTable_
	add r0, r0, #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r0, [r2, r0]
	smull r2, r1, r6, r1
	adds r2, r2, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	smull r1, r0, r6, r0
	adds r1, r1, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r2, [r5, #0x98]
	mov r0, r6, lsl #0x10
	str r1, [r5, #0xa0]
	mov r0, r0, lsr #0x10
	str r0, [r5, #0x28]
	mov r0, r5
	strh r7, [r5, #0x32]
	bl StageTask__InitSeqPlayer
	mov r0, r5
	bl SailTorpedo_SetupObject
	mov r0, r5
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Launches a torpedo that homes in.
NONMATCH_FUNC StageTask *SailTorpedo2__Create(StageTask *parent, VecFx32 *position, VecFx32 *target, s32 speed)
{
#ifdef NON_MATCHING
    SailManager__GetWork();
    if ((SailManager__GetWork()->flags & SAILMANAGER_FLAG_200) != 0)
        return NULL;

    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_torpedo.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_35), SailManager__GetArchive());
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);

    work->position = *position;
    worker->score  = 100;
    work->userFlag |= 2 | 0x800000;
    work->userWork = speed;

    worker->camPos                                    = *target;
    *(VecFx32 *)&worker->targetEmissionColor.y        = worker->camPos;
    *(VecFx32 *)&worker->startEmissionColor.y         = work->position;

    u32 scale;
    fx32 size;
    switch (SailManager__GetShipType())
    {
        case SHIP_HOVER:
            work->userFlag |= 1;
            worker->maxHealth = 0x3000;
            worker->health    = 0x3000;
            // fallthrough
        case SHIP_JET:
            work->flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
            scale = 0xA00;
            size  = 0x700;
            break;

        case SHIP_BOAT:
            work->userFlag |= 1;
            scale = 0x1400;
            size  = 0x1C00;
            break;
    }
    work->scale.x = work->scale.y = work->scale.z = MultiplyFX(work->scale.x, scale);

    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, size, NULL);
    worker->collider[0].atkPower = 0x18000;
    if (SailManager__GetShipType() == SHIP_HOVER)
    {
        worker->collider[0].atkPower      = 0x30000;
        work->colliderList[0]->defPower = 11;
    }

    StageTask__InitSeqPlayer(work);
    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x2D, &work->position);
    SailTorpedo2_SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #8
	mov r10, r1
	mov r9, r2
	mov r8, r3
	bl SailManager__GetWork
	bl SailManager__GetWork
	ldr r0, [r0, #0x24]
	tst r0, #0x200
	addne sp, sp, #8
	movne r0, #0
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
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
	mov r11, r0
	bl SailManager__GetArchive
	str r11, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbTorpedoNsbmd_0
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, [r4, #0x24]
	mov r0, r4
	orr r1, r1, #0x20000000
	str r1, [r4, #0x24]
	bl SailObject_InitCommon
	add ip, r4, #0x44
	ldmia r10, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	mov r11, #0x64
	str r11, [r5, #0x118]
	ldr r0, [r4, #0x24]
	add r3, r5, #0x10
	orr r0, r0, #2
	orr r0, r0, #0x800000
	str r0, [r4, #0x24]
	str r8, [r4, #0x28]
	ldmia r9, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r5, #0x10]
	str r0, [r5, #0x148]
	ldr r0, [r5, #0x14]
	str r0, [r5, #0x14c]
	ldr r0, [r5, #0x18]
	str r0, [r5, #0x150]
	ldr r0, [r4, #0x44]
	str r0, [r5, #0x13c]
	ldr r0, [r4, #0x48]
	str r0, [r5, #0x140]
	ldr r0, [r4, #0x4c]
	str r0, [r5, #0x144]
	bl SailManager__GetShipType
	cmp r0, #0
	beq _0217AA14
	cmp r0, #1
	beq _0217AA2C
	cmp r0, #2
	bne _0217AA40
	ldr r1, [r4, #0x24]
	mov r0, #0x3000
	orr r1, r1, #1
	str r1, [r4, #0x24]
	str r0, [r5, #0x120]
	str r0, [r5, #0x11c]
_0217AA14:
	ldr r0, [r4, #0x18]
	mov r6, #0xa00
	orr r0, r0, #0x10
	str r0, [r4, #0x18]
	mov r7, #0x700
	b _0217AA40
_0217AA2C:
	ldr r0, [r4, #0x24]
	mov r6, #0x1400
	orr r0, r0, #1
	str r0, [r4, #0x24]
	mov r7, #0x1c00
_0217AA40:
	ldr r1, [r4, #0x38]
	mov r0, r4
	smull r3, r2, r1, r6
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r1, lsl #20
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	add r1, r5, #0x28
	mov r2, #0
	str r3, [r4, #0x40]
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r4
	mov r2, r7
	mov r3, r1
	bl SailObject_InitColliderBox
	mov r0, #0x18000
	str r0, [r5, #0x98]
	bl SailManager__GetShipType
	cmp r0, #2
	bne _0217AAB0
	mov r0, #0x30000
	str r0, [r5, #0x98]
	ldr r0, [r4, #0x144]
	mov r1, #0xb
	strh r1, [r0, #0x2e]
_0217AAB0:
	mov r0, r4
	bl StageTask__InitSeqPlayer
	ldr r0, [r4, #0x138]
	add r2, r4, #0x44
	mov r1, #0x2d
	bl SailAudio__PlaySpatialSequence
	mov r0, r4
	bl SailTorpedo2_SetupObject
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Fires a missile: it climbs, waits, then dives at the sailer; hit, it flies back at who fired it.
NONMATCH_FUNC StageTask *SailMissile__Create(StageTask *parent, VecFx32 *position, fx32 offset, s32 delay)
{
#ifdef NON_MATCHING
    SailManager__GetWork();
    if ((SailManager__GetWork()->flags & SAILMANAGER_FLAG_200) != 0)
        return NULL;

    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_missile.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_106), SailManager__GetArchive());
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);

    work->position = *position;

    VecFx32 ahead                = { 0, 0, offset };
    worker->startEmissionColor.x = offset;

    MtxFx33 rotation;
    MTX_RotY33(&rotation, SinFX((s32)parent->dir.y), CosFX((s32)parent->dir.y));
    MTX_MultVec33(&ahead, &rotation, &ahead);
    VEC_Add(&ahead, &work->position, &work->position);
    StageTask__SetParent(work, parent, 0x200);

    SailObject *parentWorker = GetStageTaskWorker(parent, SailObject);
    if ((parentWorker->objectRef->flags & SAILSAILER_MAPFLAG_STRONG) != 0)
        worker->field_12C |= SAILSAILER_STEER_RIGHT;

    work->userFlag |= 0x100000;
    work->userWork = delay;
    worker->score   = 100;
    work->userFlag |= 1 | 2 | 0x800000;
    work->scale.x = work->scale.y = work->scale.z = MultiplyFX(work->scale.x, 0x1400);
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x1C00, NULL);
    worker->collider[0].atkPower = 0x20000;

    StageTask__InitSeqPlayer(work);
    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x2B, &work->position);
    SailMissile_SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	sub sp, sp, #0x38
	mov r9, r0
	mov r8, r1
	mov r7, r2
	mov r6, r3
	bl SailManager__GetWork
	bl SailManager__GetWork
	ldr r0, [r0, #0x24]
	tst r0, #0x200
	addne sp, sp, #0x38
	movne r0, #0
	ldmneia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
	bl CreateStageTask_
	mov r4, r0
	mov r1, #1
	bl StageTask__SetType
	mov r0, r4
	mov r1, #0x1a0
	bl StageTask__AllocateWorker
	mov r5, r0
	mov r0, #0x6a
	bl GetObjectFileWork
	mov r10, r0
	bl SailManager__GetArchive
	str r10, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbMissileNsbmd_0
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, [r4, #0x24]
	mov r0, r4
	orr r1, r1, #0x20000000
	str r1, [r4, #0x24]
	bl SailObject_InitCommon
	add lr, r4, #0x44
	ldmia r8, {r0, r1, r2}
	stmia lr, {r0, r1, r2}
	mov ip, #0
	str ip, [sp, #8]
	str ip, [sp, #0xc]
	str r7, [sp, #0x10]
	str r7, [r5, #0x138]
	ldrh r1, [r9, #0x32]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0x14
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	add r2, r2, #1
	mov r2, r2, lsl #1
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	add r0, sp, #8
	add r1, sp, #0x14
	mov r2, r0
	bl MTX_MultVec33
	add r1, r4, #0x44
	add r0, sp, #8
	mov r2, r1
	bl VEC_Add
	mov r0, r4
	mov r1, r9
	mov r2, #0x200
	bl StageTask__SetParent
	ldr r0, [r9, #0x124]
	ldr r0, [r0, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #1
	beq _0217AC14
	add r0, r5, #0x100
	ldrh r1, [r0, #0x2c]
	orr r1, r1, #4
	strh r1, [r0, #0x2c]
_0217AC14:
	ldr r1, [r4, #0x24]
	mov r0, #0x64
	orr r1, r1, #0x100000
	str r1, [r4, #0x24]
	str r6, [r4, #0x28]
	str r0, [r5, #0x118]
	ldr r0, [r4, #0x24]
	mov r2, #0
	orr r0, r0, #3
	orr r0, r0, #0x800000
	str r0, [r4, #0x24]
	ldr r1, [r4, #0x38]
	mov r0, #0x1400
	umull r6, r3, r1, r0
	mla r3, r1, r2, r3
	mov r1, r1, asr #0x1f
	mla r3, r1, r0, r3
	adds r6, r6, #0x800
	adc r0, r3, #0
	mov r3, r6, lsr #0xc
	orr r3, r3, r0, lsl #20
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	mov r0, r4
	add r1, r5, #0x28
	str r3, [r4, #0x40]
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r4
	mov r3, r1
	mov r2, #0x1c00
	bl SailObject_InitColliderBox
	mov r1, #0x20000
	mov r0, r4
	str r1, [r5, #0x98]
	bl StageTask__InitSeqPlayer
	ldr r0, [r4, #0x138]
	mov r1, #0x2b
	add r2, r4, #0x44
	bl SailAudio__PlaySpatialSequence
	mov r0, r4
	bl SailMissile_SetupObject
	mov r0, r4
	add sp, sp, #0x38
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Launches a heavy torpedo at the sailer.
NONMATCH_FUNC StageTask *SailTorpedo3__Create(StageTask *parent, VecFx32 *position)
{
#ifdef NON_MATCHING
    SailManager__GetWork();
    if ((SailManager__GetWork()->flags & SAILMANAGER_FLAG_200) != 0)
        return NULL;

    StageTask *work = CreateStageTaskSimple();
    StageTask__SetType(work, SAILSTAGE_OBJ_TYPE_OBJECT);
    SailObject *worker = StageTask__AllocateWorker(work, sizeof(SailObject));

    ObjAction3dNNModelLoad(work, NULL, "sb_torpedo.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_35), SailManager__GetArchive());
    work->userFlag |= 0x20000000;
    SailObject_InitCommon(work);

    work->position = *position;
    worker->maxHealth = 0x5000;
    worker->health    = 0x5000;
    worker->score     = 500;
    work->userFlag |= 1 | 2 | 0x20000 | 0x200000 | 0x800000;

    SailObject *parentWorker = GetStageTaskWorker(parent, SailObject);
    if ((parentWorker->objectRef->flags & SAILSAILER_MAPFLAG_STRONG) != 0)
        worker->field_12C |= SAILSAILER_STEER_RIGHT;

    work->scale.x = work->scale.y = work->scale.z = MultiplyFX(work->scale.x, 0x3B00);
    SailObject_InitColliderForCommon(work, &worker->collider[0], 0);
    SailObject_InitColliderBox(work, 0, 0x2D00, NULL);
    worker->collider[0].atkPower = 0x64000;

    StageTask__InitSeqPlayer(work);
    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x2B, &work->position);
    SailTorpedo3_SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	sub sp, sp, #8
	mov r7, r0
	mov r6, r1
	bl SailManager__GetWork
	bl SailManager__GetWork
	ldr r0, [r0, #0x24]
	tst r0, #0x200
	addne sp, sp, #8
	movne r0, #0
	ldmneia sp!, {r4, r5, r6, r7, r8, pc}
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
	mov r8, r0
	bl SailManager__GetArchive
	str r8, [sp]
	mov r1, #0
	str r0, [sp, #4]
	ldr r2, =aSbTorpedoNsbmd_0
	mov r0, r4
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r1, [r4, #0x24]
	mov r0, r4
	orr r1, r1, #0x20000000
	str r1, [r4, #0x24]
	bl SailObject_InitCommon
	add lr, r4, #0x44
	ldmia r6, {r0, r1, r2}
	stmia lr, {r0, r1, r2}
	mov ip, #0x5000
	str ip, [r5, #0x120]
	mov r3, #0x1f4
	str ip, [r5, #0x11c]
	str r3, [r5, #0x118]
	ldr r0, [r4, #0x24]
	orr r0, r0, #2
	orr r0, r0, #0x20000
	orr r0, r0, #1
	orr r0, r0, #0xa00000
	str r0, [r4, #0x24]
	ldr r0, [r7, #0x124]
	ldr r0, [r0, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #1
	beq _0217ADB8
	add r0, r5, #0x100
	ldrh r1, [r0, #0x2c]
	orr r1, r1, #4
	strh r1, [r0, #0x2c]
_0217ADB8:
	ldr r1, [r4, #0x38]
	mov r0, #0x3b00
	umull r6, r3, r1, r0
	mov r2, #0
	mla r3, r1, r2, r3
	mov r1, r1, asr #0x1f
	adds r6, r6, #0x800
	mla r3, r1, r0, r3
	adc r0, r3, #0
	mov r3, r6, lsr #0xc
	orr r3, r3, r0, lsl #20
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	mov r0, r4
	add r1, r5, #0x28
	str r3, [r4, #0x40]
	bl SailObject_InitColliderForCommon
	mov r1, #0
	mov r0, r4
	mov r3, r1
	mov r2, #0x2d00
	bl SailObject_InitColliderBox
	mov r1, #0x64000
	mov r0, r4
	str r1, [r5, #0x98]
	bl StageTask__InitSeqPlayer
	ldr r0, [r4, #0x138]
	mov r1, #0x2b
	add r2, r4, #0x44
	bl SailAudio__PlaySpatialSequence
	mov r0, r4
	bl SailTorpedo3_SetupObject
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Rides the waves.
NONMATCH_FUNC void SailSailerBoat_Bob(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->velocity.y = 0;
    SailObject_Oscillate(work);
    worker->voyageVelocity.y = work->velocity.y;
    work->velocity.y         = 0;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	mov r1, #0
	str r1, [r5, #0x9c]
	bl SailObject_Oscillate
	ldr r1, [r5, #0x9c]
	mov r0, #0
	str r1, [r4, #0x180]
	str r0, [r5, #0x9c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts coming to meet the sailer.
NONMATCH_FUNC void SailSailerBoat_StartOncoming(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSailerBoat_State_Oncoming);
    worker->voyageVelocity.z = -0x600;
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	ldr r2, =SailSailerBoat_State_Oncoming
	mov r1, #0x600
	str r2, [r0, #0xf4]
	rsb r1, r1, #0
	str r1, [r3, #0x184]
	bx lr
// clang-format on
#endif
}

// Comes on until the sailer is near, then picks what to do.
NONMATCH_FUNC void SailSailerBoat_State_Oncoming(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    SailSailerBoat_Bob(work);
    work->dir.y = worker->objectAngle + 0x8000;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);

    fx32 range = SailSailer_Abs(voyageManager->segmentList[worker->segmentID].targetSeaAngle) >> 2;
    range      = MultiplyFX(range, -0x10000);
    fx32 limit = range + 0x14000;
    if (worker->objectRef->type >= SAILSAILER_TYPE_BIG_A)
        limit += worker->startEmissionColor.y << 13;

    if (worker->voyagePosition.z - voyageManager->voyagePos >= limit)
        return;

    if (worker->objectRef->type >= SAILSAILER_TYPE_BIG_A)
    {
        SailSailerBoat_StartBroadside(work);
        return;
    }

    if (worker->startEmissionColor.y != 0)
    {
        SailSailerBoat_StartManeuver(work);
    }
    else if ((work->userFlag & 0x8000) != 0)
    {
        SailSailerBoat_StartSurface(work);
    }
    else
    {
        SailSailerBoat_FireShell(work, 0, -0x2000, 0x4000, SAILSAILER_ANGLE_NONE);
        work->shakeTimer = 0x4000;

        switch (worker->objectRef->type)
        {
            case 3:
            case 6:
                SailSailerBoat_StartDiveBack(work);
                break;

            case 4:
            case 5:
                SailSailerBoat_StartDiveAhead(work);
                break;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #4
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	ldr r5, [r0, #0x98]
	mov r0, r6
	bl SailSailerBoat_Bob
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
_0217AEBC:
	mov r0, r6
	add r1, r1, #0x8000
	strh r1, [r6, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r6
	bl SailObject_HandleVoyageVelocity
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6c]
	ldr r2, [r5, #0xc0]
	mov r0, #0x28
	mla r0, r1, r0, r2
	ldrsh r0, [r0, #0xa]
	mvn r1, #0
	cmp r0, #0
	rsblt r0, r0, #0
	mov r2, r0, asr #2
	mov r0, r1, lsl #0x10
	umull ip, r3, r2, r0
	mla r3, r2, r1, r3
	mov r2, r2, asr #0x1f
	mla r3, r2, r0, r3
	ldr r1, [r4, #0x164]
	adds ip, ip, #0x800
	ldrh r0, [r1, #0x30]
	adc r1, r3, #0
	mov r2, ip, lsr #0xc
	orr r2, r2, r1, lsl #20
	cmp r0, #0x1b
	add r3, r2, #0x14000
	ldrhs r1, [r4, #0x13c]
	ldr r2, [r4, #0x178]
	addhs r3, r3, r1, lsl #13
	ldr r1, [r5, #0x44]
	sub r1, r2, r1
	cmp r1, r3
	addge sp, sp, #4
	ldmgeia sp!, {r3, r4, r5, r6, pc}
	cmp r0, #0x1b
	blo _0217AF68
	mov r0, r6
	bl SailSailerBoat_StartBroadside
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_0217AF68:
	ldr r0, [r4, #0x13c]
	cmp r0, #0
	bne _0217B004
	ldr r0, [r6, #0x24]
	tst r0, #0x8000
	beq _0217AF90
	mov r0, r6
	bl SailSailerBoat_StartSurface
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_0217AF90:
	ldr r5, =0x00007FFF
	mov r1, #0
	mov r0, r6
	sub r2, r1, #0x2000
	mov r3, #0x4000
	str r5, [sp]
	bl SailSailerBoat_FireShell
	mov r0, #0x4000
	str r0, [r6, #4]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #6
	addls pc, pc, r0, lsl #2
	b _0217B00C
_0217AFC8:
	b _0217B00C
	b _0217B00C
	b _0217B00C
	b _0217AFE4
	b _0217AFF4
	b _0217AFF4
	b _0217AFE4
_0217AFE4:
	mov r0, r6
	bl SailSailerBoat_StartDiveBack
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_0217AFF4:
	mov r0, r6
	bl SailSailerBoat_StartDiveAhead
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_0217B004:
	mov r0, r6
	bl SailSailerBoat_StartManeuver
_0217B00C:
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Starts drawing ahead and then going under.
NONMATCH_FUNC void SailSailerBoat_StartDiveAhead(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailSailerBoat_State_DiveAhead);
    work->userWork = 0;
#else
    // clang-format off
	ldr r2, =SailSailerBoat_State_DiveAhead
	mov r1, #0
	str r2, [r0, #0xf4]
	str r1, [r0, #0x28]
	bx lr
// clang-format on
#endif
}

// Draws ahead; the diving kinds then sink.
NONMATCH_FUNC void SailSailerBoat_State_DiveAhead(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SailManager__GetWork();

    if (worker->objectRef->type >= SAILSAILER_TYPE_DIVER && worker->objectRef->type <= SAILSAILER_TYPE_DIVER + 3)
    {
        if ((u32)work->userWork >= 0x2A)
        {
            if (work->userWork == 0x2A)
                SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x2E, &work->position);

            if (worker->voyagePosition.y >= SAILSAILER_DIVE_DEPTH)
            {
                work->userFlag |= 0x20 | 0x8000;
                SailObject_SetLightColors(work, 5);
                worker->voyageVelocity.y = 0;
                worker->voyagePosition.y = SAILSAILER_DIVE_DEPTH;
            }
            else
            {
                worker->voyageVelocity.y = ObjSpdUpSet(worker->voyageVelocity.y, 0x30, 0x300);
                if ((work->userWork & 0xF) == 0)
                {
                    StageTask *splash = EffectSailWaterSplash2__Create(work);
                    splash->userFlag |= 1;
                    splash->scale.x = splash->scale.y = splash->scale.z = MultiplyFX(splash->scale.x, 0x800);
                }
            }
            worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, 0x50, 0x600);
        }
        else
        {
            SailSailerBoat_Bob(work);
        }
        work->userWork++;
    }
    else
    {
        SailSailerBoat_Bob(work);
        worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, 0x50, 0x600);
    }

    worker->voyageVelocity.x = ObjSpdDownSet(worker->voyageVelocity.x, 0x40);
    work->dir.y = worker->objectAngle + 0x8000;
    work->dir.y -= 4 * worker->voyageVelocity.x;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #7
	blo _0217B148
	cmp r0, #0xa
	bhi _0217B148
	ldr r0, [r5, #0x28]
	cmp r0, #0x2a
	blo _0217B130
	bne _0217B078
	ldr r0, [r5, #0x138]
	add r2, r5, #0x44
	mov r1, #0x2e
	bl SailAudio__PlaySpatialSequence
_0217B078:
	ldr r0, [r4, #0x174]
	cmp r0, #0x3400
	blt _0217B0B4
	ldr r1, [r5, #0x24]
	mov r0, r5
	orr r1, r1, #0x20
	orr r2, r1, #0x8000
	mov r1, #5
	str r2, [r5, #0x24]
	bl SailObject_SetLightColors
	mov r0, #0
	str r0, [r4, #0x180]
	mov r0, #0x3400
	str r0, [r4, #0x174]
	b _0217B118
_0217B0B4:
	ldr r0, [r4, #0x180]
	mov r1, #0x30
	mov r2, #0x300
	bl ObjSpdUpSet
	str r0, [r4, #0x180]
	ldr r0, [r5, #0x28]
	tst r0, #0xf
	bne _0217B118
	mov r0, r5
	bl EffectSailWaterSplash2__Create
	ldr r2, [r0, #0x24]
	mov r1, #0x800
	orr r2, r2, #1
	str r2, [r0, #0x24]
	ldr r3, [r0, #0x38]
	mov r2, r3, asr #0x1f
	mov r2, r2, lsl #0xb
	adds ip, r1, r3, lsl #11
	orr r2, r2, r3, lsr #21
	adc r1, r2, #0
	mov r2, ip, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r0, #0x38]
	str r2, [r0, #0x3c]
	str r2, [r0, #0x40]
_0217B118:
	ldr r0, [r4, #0x184]
	mov r1, #0x50
	mov r2, #0x600
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
	b _0217B138
_0217B130:
	mov r0, r5
	bl SailSailerBoat_Bob
_0217B138:
	ldr r0, [r5, #0x28]
	add r0, r0, #1
	str r0, [r5, #0x28]
	b _0217B164
_0217B148:
	mov r0, r5
	bl SailSailerBoat_Bob
	ldr r0, [r4, #0x184]
	mov r1, #0x50
	mov r2, #0x600
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
_0217B164:
	ldr r0, [r4, #0x17c]
	mov r1, #0x40
	bl ObjSpdDownSet
	str r0, [r4, #0x17c]
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r5
	add r1, r1, #0x8000
	strh r1, [r5, #0x32]
	ldrh r2, [r5, #0x32]
	ldr r1, [r4, #0x17c]
	sub r1, r2, r1, lsl #2
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts behind the sailer, to overtake it.
NONMATCH_FUNC void SailSailerBoat_StartFromBehind(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSailerBoat_State_FromBehind);
    worker->voyageVelocity.z = 0x600;

    worker->voyagePosition.z = SailManager__GetWork()->voyageManager->voyagePos - 0x18000;
    SailVoyageSegment *segment = &SailManager__GetWork()->voyageManager->segmentList[worker->voyagePosition.z >> 19];
    worker->objectAngle        = SailVoyageManager__GetAngleForSegmentPos(segment, FX_Div(worker->voyagePosition.z & 0x7FFFF, SailVoyageManager__GetSegmentSize(segment)));
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r4, [r0, #0x124]
	ldr r2, =SailSailerBoat_State_FromBehind
	mov r1, #0x600
	str r2, [r0, #0xf4]
	str r1, [r4, #0x184]
	bl SailManager__GetWork
	ldr r3, [r0, #0x98]
	mov r0, #0x28
	ldr r1, [r3, #0x44]
	sub r2, r1, #0x18000
	mov r1, r2, asr #0x13
	str r2, [r4, #0x178]
	mul r5, r1, r0
	ldr r6, [r3, #0xc0]
	add r0, r6, r5
	bl SailVoyageManager__GetSegmentSize
	ldr r3, [r4, #0x178]
	ldr r2, =0x0007FFFF
	mov r1, r0
	and r0, r3, r2
	bl FX_Div
	mov r1, r0
	add r0, r6, r5
	bl SailVoyageManager__GetAngleForSegmentPos
	add r1, r4, #0x100
	strh r0, [r1, #0x6e]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Draws ahead of the sailer, then picks what to do.
NONMATCH_FUNC void SailSailerBoat_State_FromBehind(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    SailSailerBoat_Bob(work);
    work->dir.y = worker->objectAngle + 0x8000;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);

    fx32 range = SailSailer_Abs(voyageManager->segmentList[worker->segmentID].targetSeaAngle) >> 2;
    range      = MultiplyFX(range, -0x10000);
    fx32 limit = range + 0x14000;
    if (worker->objectRef->type >= SAILSAILER_TYPE_BIG_A)
        limit -= worker->startEmissionColor.y << 13;

    if (worker->voyagePosition.z - voyageManager->voyagePos <= limit)
        return;

    if (worker->objectRef->type >= SAILSAILER_TYPE_BIG_A)
    {
        SailSailerBoat_StartBroadside(work);
        return;
    }

    if (worker->startEmissionColor.y != 0)
    {
        SailSailerBoat_StartManeuver(work);
    }
    else if ((work->userFlag & 0x8000) != 0)
    {
        SailSailerBoat_StartSurface(work);
    }
    else
    {
        SailSailerBoat_FireShell(work, 0, -0x2000, 0x4000, SAILSAILER_ANGLE_NONE);
        work->shakeTimer = 0x4000;

        switch (worker->objectRef->type)
        {
            case 3:
            case 6:
            case SAILSAILER_TYPE_BOAT_B:
                SailSailerBoat_StartDiveBack(work);
                break;

            case 4:
            case 5:
                SailSailerBoat_StartDiveAhead(work);
                break;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #4
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	ldr r5, [r0, #0x98]
	mov r0, r6
	bl SailSailerBoat_Bob
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r6
	add r1, r1, #0x8000
	strh r1, [r6, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r6
	bl SailObject_HandleVoyageVelocity
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6c]
	ldr r2, [r5, #0xc0]
	mov r0, #0x28
	mla r0, r1, r0, r2
	ldrsh r0, [r0, #0xa]
	mvn r1, #0
	cmp r0, #0
	rsblt r0, r0, #0
	mov r2, r0, asr #2
	mov r0, r1, lsl #0x10
	umull ip, r3, r2, r0
	mla r3, r2, r1, r3
	mov r2, r2, asr #0x1f
	mla r3, r2, r0, r3
	ldr r1, [r4, #0x164]
	adds ip, ip, #0x800
	ldrh r0, [r1, #0x30]
	adc r1, r3, #0
	mov r2, ip, lsr #0xc
	orr r2, r2, r1, lsl #20
	cmp r0, #0x1b
	add r3, r2, #0x14000
	ldrhs r1, [r4, #0x13c]
	ldr r2, [r4, #0x178]
	subhs r3, r3, r1, lsl #13
	ldr r1, [r5, #0x44]
	sub r1, r2, r1
	cmp r1, r3
	addle sp, sp, #4
	ldmleia sp!, {r3, r4, r5, r6, pc}
	cmp r0, #0x1b
	blo _0217B2F4
	mov r0, r6
	bl SailSailerBoat_StartBroadside
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_0217B2F4:
	ldr r0, [r4, #0x13c]
	cmp r0, #0
	bne _0217B3A4
	ldr r0, [r6, #0x24]
	tst r0, #0x8000
	beq _0217B31C
	mov r0, r6
	bl SailSailerBoat_StartSurface
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_0217B31C:
	ldr r5, =0x00007FFF
	mov r1, #0
	mov r0, r6
	sub r2, r1, #0x2000
	mov r3, #0x4000
	str r5, [sp]
	bl SailSailerBoat_FireShell
	mov r0, #0x4000
	str r0, [r6, #4]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #6
	bgt _0217B378
	cmp r0, #0
	addge pc, pc, r0, lsl #2
	b _0217B3AC
_0217B35C:
	b _0217B3AC
	b _0217B3AC
	b _0217B3AC
	b _0217B384
	b _0217B394
	b _0217B394
	b _0217B384
_0217B378:
	cmp r0, #0x15
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, r5, r6, pc}
_0217B384:
	mov r0, r6
	bl SailSailerBoat_StartDiveBack
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_0217B394:
	mov r0, r6
	bl SailSailerBoat_StartDiveAhead
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_0217B3A4:
	mov r0, r6
	bl SailSailerBoat_StartManeuver
_0217B3AC:
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Starts falling back and then going under.
NONMATCH_FUNC void SailSailerBoat_StartDiveBack(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailSailerBoat_State_DiveBack);
#else
    // clang-format off
	ldr r1, =SailSailerBoat_State_DiveBack
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Falls back; the diving kinds then sink.
NONMATCH_FUNC void SailSailerBoat_State_DiveBack(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SailManager__GetWork();

    if (worker->objectRef->type >= SAILSAILER_TYPE_DIVER && worker->objectRef->type <= SAILSAILER_TYPE_DIVER + 3)
    {
        if ((u32)work->userWork >= 0x2A)
        {
            if (work->userWork == 0x2A)
                SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x2E, &work->position);

            if (worker->voyagePosition.y >= SAILSAILER_DIVE_DEPTH)
            {
                work->userFlag |= 0x20 | 0x8000;
                SailObject_SetLightColors(work, 5);
                worker->voyageVelocity.y = 0;
                worker->voyagePosition.y = SAILSAILER_DIVE_DEPTH;
            }
            else
            {
                worker->voyageVelocity.y = ObjSpdUpSet(worker->voyageVelocity.y, 0x30, 0x300);
                if ((work->userWork & 0xF) == 0)
                {
                    StageTask *splash = EffectSailWaterSplash2__Create(work);
                    splash->userFlag |= 1;
                    splash->scale.x = splash->scale.y = splash->scale.z = MultiplyFX(splash->scale.x, 0x800);
                }
            }
            worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, -0x80, 0x600);
        }
        else
        {
            SailSailerBoat_Bob(work);
        }
        work->userWork++;
    }
    else
    {
        SailSailerBoat_Bob(work);
        worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, -0x80, 0x600);
    }

    worker->voyageVelocity.x = ObjSpdDownSet(worker->voyageVelocity.x, 0x40);
    work->dir.y = worker->objectAngle + 0x8000;
    work->dir.y -= 4 * worker->voyageVelocity.x;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #7
	blo _0217B4E0
	cmp r0, #0xa
	bhi _0217B4E0
	ldr r0, [r5, #0x28]
	cmp r0, #0x2a
	blo _0217B4C8
	bne _0217B410
	ldr r0, [r5, #0x138]
	add r2, r5, #0x44
	mov r1, #0x2e
	bl SailAudio__PlaySpatialSequence
_0217B410:
	ldr r0, [r4, #0x174]
	cmp r0, #0x3400
	blt _0217B44C
	ldr r1, [r5, #0x24]
	mov r0, r5
	orr r1, r1, #0x20
	orr r2, r1, #0x8000
	mov r1, #5
	str r2, [r5, #0x24]
	bl SailObject_SetLightColors
	mov r0, #0
	str r0, [r4, #0x180]
	mov r0, #0x3400
	str r0, [r4, #0x174]
	b _0217B4B0
_0217B44C:
	ldr r0, [r4, #0x180]
	mov r1, #0x30
	mov r2, #0x300
	bl ObjSpdUpSet
	str r0, [r4, #0x180]
	ldr r0, [r5, #0x28]
	tst r0, #0xf
	bne _0217B4B0
	mov r0, r5
	bl EffectSailWaterSplash2__Create
	ldr r2, [r0, #0x24]
	mov r1, #0x800
	orr r2, r2, #1
	str r2, [r0, #0x24]
	ldr r3, [r0, #0x38]
	mov r2, r3, asr #0x1f
	mov r2, r2, lsl #0xb
	adds ip, r1, r3, lsl #11
	orr r2, r2, r3, lsr #21
	adc r1, r2, #0
	mov r2, ip, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r0, #0x38]
	str r2, [r0, #0x3c]
	str r2, [r0, #0x40]
_0217B4B0:
	ldr r0, [r4, #0x184]
	mvn r1, #0x7f
	mov r2, #0x600
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
	b _0217B4D0
_0217B4C8:
	mov r0, r5
	bl SailSailerBoat_Bob
_0217B4D0:
	ldr r0, [r5, #0x28]
	add r0, r0, #1
	str r0, [r5, #0x28]
	b _0217B4FC
_0217B4E0:
	mov r0, r5
	bl SailSailerBoat_Bob
	ldr r0, [r4, #0x184]
	mvn r1, #0x7f
	mov r2, #0x600
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
_0217B4FC:
	ldr r0, [r4, #0x17c]
	mov r1, #0x40
	bl ObjSpdDownSet
	str r0, [r4, #0x17c]
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r5
	add r1, r1, #0x8000
	strh r1, [r5, #0x32]
	ldrh r2, [r5, #0x32]
	ldr r1, [r4, #0x17c]
	sub r1, r2, r1, lsl #2
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts turning across the course to ram.
NONMATCH_FUNC void SailSailerBoat_StartBroadside(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    if ((work->userFlag & 0x8000) != 0)
    {
        SailSailerBoat_StartSurface(work);
        return;
    }

    SetTaskState(work, SailSailerBoat_State_Broadside);
    work->userWork = 0;
    SailObject_InitColliderForCommon(work, &worker->collider[1], 1);
    SailObject_InitColliderBox(work, 1, 0x1E00, NULL);
    worker->collider[1].atkPower = 0x40000;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r1, [r5, #0x24]
	ldr r4, [r5, #0x124]
	tst r1, #0x8000
	beq _0217B560
	bl SailSailerBoat_StartSurface
	ldmia sp!, {r3, r4, r5, pc}
_0217B560:
	ldr r2, =SailSailerBoat_State_Broadside
	add r1, r4, #0xa0
	str r2, [r5, #0xf4]
	mov r3, #0
	mov r2, #1
	str r3, [r5, #0x28]
	bl SailObject_InitColliderForCommon
	mov r0, r5
	mov r1, #1
	mov r2, #0x1e00
	mov r3, #0
	bl SailObject_InitColliderBox
	mov r0, #0x40000
	str r0, [r4, #0x110]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Turns towards the middle of the course and charges.
NONMATCH_FUNC void SailSailerBoat_State_Broadside(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SailManager__GetWork();

    if (worker->voyagePosition.x < 0)
    {
        work->userWork -= 0x200;
        if ((u32)work->userWork < (u32)-0x4000)
            work->userWork = -0x4000;
    }
    else
    {
        work->userWork += 0x200;
        if ((u32)work->userWork > 0x4000)
            work->userWork = 0x4000;
    }

    work->dir.y = worker->objectAngle + 0x8000;
    work->dir.y += work->userWork;
    SailObject_ApplyRotation(work);

    worker->voyageVelocity.x = MultiplyFX(SinFX((s32)(u16)work->userWork), -0x600);
    worker->voyageVelocity.z = MultiplyFX(CosFX((s32)(u16)work->userWork), 0x600);
    if ((worker->objectRef->flags & SAILSAILER_MAPFLAG_STRONG) != 0)
        worker->voyageVelocity.z = -worker->voyageVelocity.z;

    SailSailerBoat_Bob(work);
    worker->voyageVelocity.z = ObjSpdDownSet(worker->voyageVelocity.z, -0x80);
    SailObject_HandleVoyageVelocity(work);

    if ((StageTask__GetCollider(work, 1)->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) != 0)
    {
        StageTask *bomb = EffectCreateSailBomb(&work->position);
        bomb->scale.x = bomb->scale.y = bomb->scale.z = MultiplyFX(bomb->scale.x, 0x2000);
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r0, [r4, #0x170]
	cmp r0, #0
	bge _0217B5DC
	ldr r1, [r5, #0x28]
	mov r0, #0x4000
	sub r1, r1, #0x200
	rsb r0, r0, #0
	str r1, [r5, #0x28]
	cmp r1, r0
	strlo r0, [r5, #0x28]
	b _0217B5F4
_0217B5DC:
	ldr r0, [r5, #0x28]
	add r0, r0, #0x200
	str r0, [r5, #0x28]
	cmp r0, #0x4000
	movhi r0, #0x4000
	strhi r0, [r5, #0x28]
_0217B5F4:
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r5
	add r1, r1, #0x8000
	strh r1, [r5, #0x32]
	ldrh r2, [r5, #0x32]
	ldr r1, [r5, #0x28]
	add r1, r2, r1
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	ldr r0, [r5, #0x28]
	mov r1, #0x600
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r2, r0, asr #4
	ldr r0, =FX_SinCosTable_
	mov r2, r2, lsl #2
	ldrsh r3, [r0, r2]
	rsb r1, r1, #0
	mvn r2, #0
	umull lr, ip, r3, r1
	mla ip, r3, r2, ip
	mov r2, r3, asr #0x1f
	mla ip, r2, r1, ip
	adds lr, lr, #0x800
	adc r1, ip, #0
	mov r2, lr, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4, #0x17c]
	ldr r1, [r5, #0x28]
	mov r2, #0
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r1, r1, #1
	mov r1, r1, lsl #1
	ldrsh r1, [r0, r1]
	mov r0, #0x600
	umull ip, r3, r1, r0
	mla r3, r1, r2, r3
	mov r1, r1, asr #0x1f
	mla r3, r1, r0, r3
	adds ip, ip, #0x800
	adc r0, r3, #0
	mov r1, ip, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r4, #0x184]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #1
	ldrne r0, [r4, #0x184]
	rsbne r0, r0, #0
	strne r0, [r4, #0x184]
	mov r0, r5
	bl SailSailerBoat_Bob
	ldr r0, [r4, #0x184]
	mvn r1, #0x7f
	bl ObjSpdDownSet
	str r0, [r4, #0x184]
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	mov r0, r5
	mov r1, #1
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x200
	ldmeqia sp!, {r3, r4, r5, pc}
	add r0, r5, #0x44
	bl EffectCreateSailBomb
	ldr r3, [r0, #0x38]
	mov r1, #0x800
	mov r2, r3, asr #0x1f
	mov r2, r2, lsl #0xd
	adds r4, r1, r3, lsl #13
	orr r2, r2, r3, lsr #19
	adc r1, r2, #0
	mov r2, r4, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r0, #0x38]
	str r2, [r0, #0x3c]
	str r2, [r0, #0x40]
	ldr r0, [r5, #0x18]
	orr r0, r0, #4
	str r0, [r5, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts coming up from under the water.
NONMATCH_FUNC void SailSailerBoat_StartSurface(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailSailerBoat_State_Surface);
    work->userTimer  = 0;
    work->userWork = 0;
    work->userFlag &= ~0x20;
    work->userFlag &= ~0x8000;
    SailObject_SetLightColors(work, 0);
    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x2E, &work->position);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =SailSailerBoat_State_Surface
	mov r4, r0
	str r1, [r4, #0xf4]
	mov r1, #0
	str r1, [r4, #0x2c]
	str r1, [r4, #0x28]
	ldr r2, [r4, #0x24]
	bic r2, r2, #0x20
	bic r2, r2, #0x8000
	str r2, [r4, #0x24]
	bl SailObject_SetLightColors
	ldr r0, [r4, #0x138]
	add r2, r4, #0x44
	mov r1, #0x2e
	bl SailAudio__PlaySpatialSequence
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Rises to the surface, fires a shell and picks what to do.
NONMATCH_FUNC void SailSailerBoat_State_Surface(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SailManager__GetWork();

    if (worker->objectRef->type != SAILSAILER_TYPE_BIG_A)
        worker->voyageVelocity.z = ObjSpdDownSet(worker->voyageVelocity.z, 0x50);
    worker->voyageVelocity.y = ObjSpdUpSet(worker->voyageVelocity.y, -0x80, 0x600);
    work->dir.y = worker->objectAngle + 0x8000;
    SailObject_ApplyRotation(work);

    if (worker->voyagePosition.y < 0 || work->userTimer != 0)
    {
        if (work->userTimer == 0)
        {
            worker->voyagePosition.y = 0;
            worker->voyageVelocity.y = 0;
        }

        if (worker->objectRef->type >= SAILSAILER_TYPE_BIG_A)
        {
            SailObject_HandleVoyageVelocity(work);
            SailSailerBoat_StartBroadside(work);
            return;
        }

        SailSailerBoat_Bob(work);
        SailObject_HandleVoyageVelocity(work);

        if ((u32)work->userWork > 0x2A)
        {
            SailSailerBoat_FireShell(work, 0, -0x2000, 0x4000, SAILSAILER_ANGLE_NONE);
            work->shakeTimer = 0x4000;
            work->userTimer   = 0;
            work->userWork  = 0;

            switch (worker->objectRef->type)
            {
                case SAILSAILER_TYPE_DIVER:
                case SAILSAILER_TYPE_DIVER + 3:
                    SailSailerBoat_StartDiveBack(work);
                    break;

                case SAILSAILER_TYPE_DIVER + 1:
                case SAILSAILER_TYPE_DIVER + 2:
                    SailSailerBoat_StartDiveAhead(work);
                    break;
            }
            return;
        }
    }
    else
    {
        SailObject_HandleVoyageVelocity(work);
        if ((work->userWork & 7) == 0)
        {
            StageTask *splash = EffectSailWaterSplash2__Create(work);
            splash->userFlag |= 1;
            fx32 height     = splash->scale.x;
            splash->scale.x = splash->scale.z = MultiplyFX(height, 0x800);
            splash->scale.y = height;
        }
    }

    work->userWork++;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #0x1b
	beq _0217B7D8
	ldr r0, [r4, #0x184]
	mov r1, #0x50
	bl ObjSpdDownSet
	str r0, [r4, #0x184]
_0217B7D8:
	ldr r0, [r4, #0x180]
	mvn r1, #0x7f
	mov r2, #0x600
	bl ObjSpdUpSet
	str r0, [r4, #0x180]
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r5
	add r1, r1, #0x8000
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	ldr r0, [r4, #0x174]
	cmp r0, #0
	blt _0217B81C
	ldr r0, [r5, #0x2c]
	cmp r0, #0
	beq _0217B8F4
_0217B81C:
	ldr r0, [r5, #0x2c]
	cmp r0, #0
	moveq r0, #0
	streq r0, [r4, #0x174]
	streq r0, [r4, #0x180]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #0x1b
	mov r0, r5
	blo _0217B854
	bl SailObject_HandleVoyageVelocity
	mov r0, r5
	bl SailSailerBoat_StartBroadside
	ldmia sp!, {r3, r4, r5, pc}
_0217B854:
	bl SailSailerBoat_Bob
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r5, #0x28]
	cmp r0, #0x2a
	bls _0217B94C
	ldr ip, =0x00007FFF
	mov r1, #0
	mov r0, r5
	sub r2, r1, #0x2000
	mov r3, #0x4000
	str ip, [sp]
	bl SailSailerBoat_FireShell
	mov r0, #0x4000
	str r0, [r5, #4]
	mov r0, #0
	str r0, [r5, #0x2c]
	str r0, [r5, #0x28]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #0xa
	addls pc, pc, r0, lsl #2
	b _0217B8F0
_0217B8B0:
	b _0217B8F0
	b _0217B8F0
	b _0217B8F0
	b _0217B8F0
	b _0217B8F0
	b _0217B8F0
	b _0217B8F0
	b _0217B8DC
	b _0217B8E8
	b _0217B8E8
	b _0217B8DC
_0217B8DC:
	mov r0, r5
	bl SailSailerBoat_StartDiveBack
	ldmia sp!, {r3, r4, r5, pc}
_0217B8E8:
	mov r0, r5
	bl SailSailerBoat_StartDiveAhead
_0217B8F0:
	ldmia sp!, {r3, r4, r5, pc}
_0217B8F4:
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r5, #0x28]
	tst r0, #7
	bne _0217B94C
	mov r0, r5
	bl EffectSailWaterSplash2__Create
	ldr r2, [r0, #0x24]
	mov r1, #0x800
	orr r2, r2, #1
	str r2, [r0, #0x24]
	ldr r4, [r0, #0x38]
	mov r2, r4, asr #0x1f
	mov r2, r2, lsl #0xb
	adds r3, r1, r4, lsl #11
	orr r2, r2, r4, lsr #21
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r0, #0x38]
	str r4, [r0, #0x3c]
	str r2, [r0, #0x40]
_0217B94C:
	ldr r0, [r5, #0x28]
	add r0, r0, #1
	str r0, [r5, #0x28]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts a swerve: a new way to steer and for how long.
NONMATCH_FUNC void SailSailerBoat_StartManeuver(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSailerBoat_State_Maneuver);

    worker->field_12C &= ~(SAILSAILER_STEER_FASTER | SAILSAILER_STEER_SLOWER | SAILSAILER_STEER_RIGHT | SAILSAILER_STEER_LEFT);
    worker->field_12C |= mtMathRand() & 0xF;
    work->userWork              = 0x30 - (mtMathRand() & 0x1F);
    worker->targetEmissionColor.x = (mtMathRand() & 3) != 0 ? 0x1000 : 0x1C00;
    worker->field_128            = (mtMathRand() + 0x40) & 0x1F;
    worker->targetEmissionColor.y++;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r1, [r0, #0x124]
	ldr r2, =SailSailerBoat_State_Maneuver
	add r3, r1, #0x100
	str r2, [r0, #0xf4]
	ldrh r2, [r3, #0x2c]
	ldr r4, =_mt_math_rand
	ldr ip, =0x00196225
	bic r2, r2, #0xf
	strh r2, [r3, #0x2c]
	ldr r2, [r4, #0]
	ldr lr, =0x3C6EF35F
	mla r5, r2, ip, lr
	mov r2, r5, lsr #0x10
	mov r2, r2, lsl #0x10
	str r5, [r4]
	mov r2, r2, lsr #0x10
	and r2, r2, #0xf
	ldrh r5, [r3, #0x2c]
	mov r2, r2, lsl #0x10
	orr r2, r5, r2, lsr #16
	strh r2, [r3, #0x2c]
	ldr r2, [r4, #0]
	mla r3, r2, ip, lr
	mov r2, r3, lsr #0x10
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	and r2, r2, #0x1f
	str r3, [r4]
	rsb r2, r2, #0x30
	str r2, [r0, #0x28]
	ldr r0, [r4, #0]
	ldr r3, =_mt_math_rand
	mla r2, r0, ip, lr
	mov r0, r2, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	tst r0, #3
	movne r0, #0x1000
	str r2, [r4]
	moveq r0, #0x1c00
	str r0, [r1, #0x144]
	ldr r0, =0x00196225
	ldr r4, [r3, #0]
	ldr r2, =0x3C6EF35F
	mla r2, r4, r0, r2
	mov r0, r2, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	add r0, r0, #0x40
	str r2, [r3]
	and r0, r0, #0x1f
	str r0, [r1, #0x128]
	ldr r0, [r1, #0x148]
	add r0, r0, #1
	str r0, [r1, #0x148]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Swerves; the diving kinds may sink and lie hidden in between.
NONMATCH_FUNC void SailSailerBoat_State_Maneuver(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SailManager__GetWork();
    SetTaskState(work, SailSailerBoat_State_Maneuver);

    if (work->userWork != 0)
    {
        fx32 amount = worker->targetEmissionColor.x;
        fx32 turn   = MultiplyFX(amount, 0x40);
        fx32 turnMax = MultiplyFX(amount, 0x2C0);

        if ((worker->field_12C & SAILSAILER_STEER_FASTER) != 0)
        {
            worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, MultiplyFX(amount, -0x80), MultiplyFX(amount, 0x500));
        }
        else if ((worker->field_12C & SAILSAILER_STEER_SLOWER) != 0)
        {
            worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, MultiplyFX(amount, 0x80), MultiplyFX(amount, 0x500));
        }
        else if (worker->voyageVelocity.z > 0x500)
        {
            worker->voyageVelocity.z = ObjSpdDownSet(worker->voyageVelocity.z, 0x80);
        }
        else if (worker->voyageVelocity.z < 0x500)
        {
            worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, 0x80, 0x500);
        }

        if ((worker->field_12C & SAILSAILER_STEER_RIGHT) != 0)
            worker->voyageVelocity.x = ObjSpdUpSet(worker->voyageVelocity.x, turn, turnMax);
        else if ((worker->field_12C & SAILSAILER_STEER_LEFT) != 0)
            worker->voyageVelocity.x = ObjSpdUpSet(worker->voyageVelocity.x, -turn, turnMax);
        else
            worker->voyageVelocity.x = ObjSpdDownSet(worker->voyageVelocity.x, 0x40);

        work->userWork--;
    }
    else
    {
        worker->voyageVelocity.x = ObjSpdDownSet(worker->voyageVelocity.x, 0x40);
        worker->voyageVelocity.z = ObjSpdDownSet(worker->voyageVelocity.z, 0x80);
    }

    if ((work->userFlag & 0x4000) == 0 || ((work->userFlag & 0x20) != 0 && (worker->field_12C & SAILSAILER_STEER_DIVING) == 0))
        SailSailerBoat_Bob(work);
    work->dir.y = worker->objectAngle + 0x8000;
    work->dir.y -= 4 * worker->voyageVelocity.x;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);
    SailSailerBoat_LimitRange(work);

    if (--worker->startEmissionColor.y <= 0)
    {
        work->userTimer  = 0;
        work->userWork = 0;

        switch (worker->objectRef->type)
        {
            case 4:
            case 5:
            case 8:
            case 9:
                SailSailerBoat_StartDiveAhead(work);
                break;

            default:
                SailSailerBoat_StartDiveBack(work);
                break;
        }
        return;
    }

    if ((work->userFlag & 0x4000) != 0 && (work->userFlag & 0x20) == 0)
    {
        work->userTimer++;
        if (worker->startEmissionColor.z != 0)
        {
            if (--worker->startEmissionColor.z == 0)
                SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x2E, &work->position);
        }
        else
        {
            worker->voyageVelocity.y = ObjSpdUpSet(worker->voyageVelocity.y, 0x30, 0x300);
            if ((work->userTimer & 0xF) == 0)
            {
                StageTask *splash = EffectSailWaterSplash2__Create(work);
                splash->userFlag |= 1;
                splash->scale.x = splash->scale.y = splash->scale.z = MultiplyFX(splash->scale.x, 0x800);
            }

            if (worker->voyagePosition.y > SAILSAILER_DIVE_DEPTH)
            {
                work->userFlag |= 0x20 | 0x8000;
                SailObject_SetLightColors(work, 5);
                worker->voyageVelocity.y = 0;
                worker->voyagePosition.y = SAILSAILER_DIVE_DEPTH;
            }
        }
    }
    else if (--worker->field_128 < 0)
    {
        if ((mtMathRand() & 3) != 0 && worker->targetEmissionColor.y < 6)
            SailSailerBoat_StartManeuver(work);
        else
            SailSailerBoat_StartAttack(work);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	ldr r0, =SailSailerBoat_State_Maneuver
	str r0, [r6, #0xf4]
	ldr r0, [r6, #0x28]
	cmp r0, #0
	beq _0217BBE8
	ldr ip, [r4, #0x144]
	mvn r2, #0
	sub r5, r2, #0x7f
	umull r1, r3, ip, r5
	mov r0, ip, asr #0x1f
	mov r11, #0x500
	mla r3, ip, r2, r3
	mov r10, #0x2c0
	mov r9, r0, lsl #7
	mov r8, r0, lsl #6
	add r2, r4, #0x100
	adds r1, r1, #0x800
	mla r3, r0, r5, r3
	mov lr, #0
	adc r3, r3, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r3, lsl #20
	ldrh r7, [r2, #0x2c]
	mov r5, #0x800
	orr r9, r9, ip, lsr #25
	orr r8, r8, ip, lsr #26
	umull r2, r3, ip, r11
	adds r2, r2, #0x800
	mov r2, r2, lsr #0xc
	mla r3, ip, lr, r3
	mla r3, r0, r11, r3
	adc r3, r3, #0
	orr r2, r2, r3, lsl #20
	adds r3, r5, ip, lsl #7
	adc r9, r9, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r9, lsl #20
	adds r5, r5, ip, lsl #6
	adc r8, r8, #0
	mov r5, r5, lsr #0xc
	orr r5, r5, r8, lsl #20
	umull r9, r8, ip, r10
	mla r8, ip, lr, r8
	mla r8, r0, r10, r8
	adds r9, r9, #0x800
	adc r0, r8, #0
	mov r8, r9, lsr #0xc
	orr r8, r8, r0, lsl #20
	tst r7, #1
	beq _0217BB3C
	ldr r0, [r4, #0x184]
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
	b _0217BB84
_0217BB3C:
	tst r7, #2
	ldr r0, [r4, #0x184]
	beq _0217BB58
	mov r1, r3
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
	b _0217BB84
_0217BB58:
	cmp r0, #0x500
	ble _0217BB70
	mov r1, #0x80
	bl ObjSpdDownSet
	str r0, [r4, #0x184]
	b _0217BB84
_0217BB70:
	bge _0217BB84
	mov r2, r11
	mov r1, #0x80
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
_0217BB84:
	add r0, r4, #0x100
	ldrh r0, [r0, #0x2c]
	tst r0, #4
	beq _0217BBAC
	ldr r0, [r4, #0x17c]
	mov r1, r5
	mov r2, r8
	bl ObjSpdUpSet
	str r0, [r4, #0x17c]
	b _0217BBD8
_0217BBAC:
	tst r0, #8
	ldr r0, [r4, #0x17c]
	beq _0217BBCC
	mov r2, r8
	rsb r1, r5, #0
	bl ObjSpdUpSet
	str r0, [r4, #0x17c]
	b _0217BBD8
_0217BBCC:
	mov r1, #0x40
	bl ObjSpdDownSet
	str r0, [r4, #0x17c]
_0217BBD8:
	ldr r0, [r6, #0x28]
	sub r0, r0, #1
	str r0, [r6, #0x28]
	b _0217BC08
_0217BBE8:
	ldr r0, [r4, #0x17c]
	mov r1, #0x40
	bl ObjSpdDownSet
	str r0, [r4, #0x17c]
	ldr r0, [r4, #0x184]
	mov r1, #0x80
	bl ObjSpdDownSet
	str r0, [r4, #0x184]
_0217BC08:
	ldr r0, [r6, #0x24]
	tst r0, #0x4000
	beq _0217BC2C
	tst r0, #0x20
	beq _0217BC34
	add r0, r4, #0x100
	ldrh r0, [r0, #0x2c]
	tst r0, #0x10
	bne _0217BC34
_0217BC2C:
	mov r0, r6
	bl SailSailerBoat_Bob
_0217BC34:
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r6
	add r1, r1, #0x8000
	strh r1, [r6, #0x32]
	ldrh r2, [r6, #0x32]
	ldr r1, [r4, #0x17c]
	sub r1, r2, r1, lsl #2
	strh r1, [r6, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r6
	bl SailObject_HandleVoyageVelocity
	mov r0, r6
	bl SailSailerBoat_LimitRange
	ldr r0, [r4, #0x13c]
	sub r0, r0, #1
	str r0, [r4, #0x13c]
	cmp r0, #0
	bgt _0217BCE0
	mov r0, #0
	str r0, [r6, #0x2c]
	str r0, [r6, #0x28]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #9
	addls pc, pc, r0, lsl #2
	b _0217BCC8
_0217BCA0:
	b _0217BCC8
	b _0217BCC8
	b _0217BCC8
	b _0217BCC8
	b _0217BCD4
	b _0217BCD4
	b _0217BCC8
	b _0217BCC8
	b _0217BCD4
	b _0217BCD4
_0217BCC8:
	mov r0, r6
	bl SailSailerBoat_StartDiveBack
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_0217BCD4:
	mov r0, r6
	bl SailSailerBoat_StartDiveAhead
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_0217BCE0:
	ldr r0, [r6, #0x24]
	tst r0, #0x4000
	beq _0217BDCC
	tst r0, #0x20
	bne _0217BDCC
	ldr r0, [r6, #0x2c]
	add r0, r0, #1
	str r0, [r6, #0x2c]
	ldr r0, [r4, #0x140]
	cmp r0, #0
	beq _0217BD2C
	subs r0, r0, #1
	str r0, [r4, #0x140]
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, [r6, #0x138]
	add r2, r6, #0x44
	mov r1, #0x2e
	bl SailAudio__PlaySpatialSequence
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_0217BD2C:
	ldr r0, [r4, #0x180]
	mov r1, #0x30
	mov r2, #0x300
	bl ObjSpdUpSet
	str r0, [r4, #0x180]
	ldr r0, [r6, #0x2c]
	tst r0, #0xf
	bne _0217BD90
	mov r0, r6
	bl EffectSailWaterSplash2__Create
	ldr r2, [r0, #0x24]
	mov r1, #0x800
	orr r2, r2, #1
	str r2, [r0, #0x24]
	ldr r3, [r0, #0x38]
	mov r2, r3, asr #0x1f
	mov r2, r2, lsl #0xb
	adds r5, r1, r3, lsl #11
	orr r2, r2, r3, lsr #21
	adc r1, r2, #0
	mov r2, r5, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r0, #0x38]
	str r2, [r0, #0x3c]
	str r2, [r0, #0x40]
_0217BD90:
	ldr r0, [r4, #0x174]
	cmp r0, #0x3400
	ldmleia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r1, [r6, #0x24]
	mov r0, r6
	orr r1, r1, #0x20
	orr r2, r1, #0x8000
	mov r1, #5
	str r2, [r6, #0x24]
	bl SailObject_SetLightColors
	mov r0, #0
	str r0, [r4, #0x180]
	mov r0, #0x3400
	str r0, [r4, #0x174]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_0217BDCC:
	ldr r0, [r4, #0x128]
	subs r0, r0, #1
	str r0, [r4, #0x128]
	ldmplia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	tst r0, #3
	beq _0217BE20
	ldr r0, [r4, #0x148]
	cmp r0, #6
	bge _0217BE20
	mov r0, r6
	bl SailSailerBoat_StartManeuver
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_0217BE20:
	mov r0, r6
	bl SailSailerBoat_StartAttack
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Picks a way to attack and starts its warm up.
NONMATCH_FUNC void SailSailerBoat_StartAttack(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    s32 attack;
    if (worker->objectRef->type == SAILSAILER_TYPE_MANY)
        attack = sSailSailerAttacksMany[mtMathRand() & 7];
    else
        attack = sSailSailerAttacks[mtMathRand() & 7];
    worker->startEmissionColor.x = attack;

    worker->field_12C &= ~SAILSAILER_STEER_FIRED;
    SetTaskState(work, SailSailerBoat_State_Attack);
    worker->field_128 = 0;
    worker->field_12C = 0;

    if (attack == 0 || attack == 3 || attack == 6)
        work->userWork = 8;
    else
        work->userWork = 0x18;
    worker->field_128 = work->userWork + 12;

    switch (attack)
    {
        case 1:
        case 4:
        case 7:
            work->userWork += 8;
            worker->field_128 += 12;
            break;

        case 2:
        case 5:
        case 8:
            work->userWork += 14;
            worker->field_128 += 20;
            break;
    }

    if (attack < 6 || attack > 8)
    {
        if ((work->userFlag & 0x8000) != 0)
            work->userTimer = 0;
        work->userFlag &= ~0x20;
        worker->field_12C |= SAILSAILER_STEER_DIVING;
        work->userFlag &= ~0x8000;
        SailObject_SetLightColors(work, 0);
    }

    worker->targetEmissionColor.y = 0;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r4, [r0, #0x124]
	ldr r2, =0x3C6EF35F
	ldr r1, [r4, #0x164]
	ldrh r1, [r1, #0x30]
	cmp r1, #0x16
	ldr r1, =0x00196225
	beq _0217BE88
	ldr r3, =_mt_math_rand
	ldr ip, =_0218C41C
	ldr lr, [r3]
	mla r2, lr, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	and r1, r1, #7
	str r2, [r3]
	ldrb r1, [ip, r1]
	b _0217BEB0
_0217BE88:
	ldr r3, =_mt_math_rand
	ldr ip, =_0218C414
	ldr lr, [r3]
	mla r2, lr, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	and r1, r1, #7
	ldrb r1, [ip, r1]
	str r2, [r3]
_0217BEB0:
	str r1, [r4, #0x138]
	add r2, r4, #0x100
	ldrh lr, [r2, #0x2c]
	cmp r1, #0
	ldr ip, =SailSailerBoat_State_Attack
	bic lr, lr, #0x20
	strh lr, [r2, #0x2c]
	mov r3, #0
	str ip, [r0, #0xf4]
	str r3, [r4, #0x128]
	cmpne r1, #3
	strh r3, [r2, #0x2c]
	cmpne r1, #6
	moveq r2, #8
	streq r2, [r0, #0x28]
	movne r2, #0x18
	strne r2, [r0, #0x28]
	ldr r2, [r0, #0x28]
	cmp r1, #8
	add r2, r2, #0xc
	str r2, [r4, #0x128]
	addls pc, pc, r1, lsl #2
	b _0217BF64
_0217BF0C:
	b _0217BF64
	b _0217BF30
	b _0217BF4C
	b _0217BF64
	b _0217BF30
	b _0217BF4C
	b _0217BF64
	b _0217BF30
	b _0217BF4C
_0217BF30:
	ldr r2, [r0, #0x28]
	add r2, r2, #8
	str r2, [r0, #0x28]
	ldr r2, [r4, #0x128]
	add r2, r2, #0xc
	str r2, [r4, #0x128]
	b _0217BF64
_0217BF4C:
	ldr r2, [r0, #0x28]
	add r2, r2, #0xe
	str r2, [r0, #0x28]
	ldr r2, [r4, #0x128]
	add r2, r2, #0x14
	str r2, [r4, #0x128]
_0217BF64:
	cmp r1, #6
	blt _0217BF74
	cmp r1, #8
	ble _0217BFB4
_0217BF74:
	ldr r1, [r0, #0x24]
	add r2, r4, #0x100
	tst r1, #0x8000
	movne r1, #0
	strne r1, [r0, #0x2c]
	ldr r1, [r0, #0x24]
	bic r1, r1, #0x20
	str r1, [r0, #0x24]
	ldrh r3, [r2, #0x2c]
	mov r1, #0
	orr r3, r3, #0x10
	strh r3, [r2, #0x2c]
	ldr r2, [r0, #0x24]
	bic r2, r2, #0x8000
	str r2, [r0, #0x24]
	bl SailObject_SetLightColors
_0217BFB4:
	mov r0, #0
	str r0, [r4, #0x148]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Surfaces if it was diving, attacks, then maneuvers again or leaves.
NONMATCH_FUNC void SailSailerBoat_State_Attack(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    worker->voyageVelocity.x = ObjSpdDownSet(worker->voyageVelocity.x, 0x40);
    worker->voyageVelocity.z = ObjSpdDownSet(worker->voyageVelocity.z, 0x80);
    if ((work->userFlag & 0x4000) == 0 || ((work->userFlag & 0x20) != 0 && (worker->field_12C & SAILSAILER_STEER_DIVING) == 0))
        SailSailerBoat_Bob(work);
    work->dir.y = worker->objectAngle + 0x8000;
    work->dir.y -= 4 * worker->voyageVelocity.x;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);
    SailSailerBoat_LimitRange(work);

    if ((work->userFlag & 0x4000) != 0 && (worker->field_12C & SAILSAILER_STEER_DIVING) != 0)
    {
        if (work->userTimer == 0)
            SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x2E, &work->position);
        work->userTimer++;
        worker->voyageVelocity.y = ObjSpdUpSet(worker->voyageVelocity.y, -0x80, 0x600);
        if ((work->userTimer & 7) == 0)
        {
            StageTask *splash = EffectSailWaterSplash2__Create(work);
            splash->userFlag |= 1;
            fx32 height     = splash->scale.x;
            splash->scale.x = splash->scale.z = MultiplyFX(height, 0x800);
            splash->scale.y = height;
        }

        if (worker->voyagePosition.y < 0)
        {
            worker->voyagePosition.y = 0;
            worker->voyageVelocity.y = 0;
            worker->field_12C &= ~SAILSAILER_STEER_DIVING;
            worker->startEmissionColor.z = 20;
        }
        return;
    }

    if (work->userWork != 0)
    {
        work->userWork--;
        if ((worker->field_12C & SAILSAILER_STEER_FIRED) == 0 && work->shakeTimer == 0)
            work->shakeTimer = 0x4000;

        if (work->userWork == 0)
        {
            worker->field_12C |= SAILSAILER_STEER_FIRED;

            switch (worker->startEmissionColor.x)
            {
                case 1:
                case 2:
                    worker->startEmissionColor.x--;
                    work->userWork = 10;
                    // fallthrough
                case 0:
                    SailSailerBoat_FireShell(work, 0, -0x2000, 0x4000, SAILSAILER_ANGLE_NONE);
                    work->shakeTimer = 0x4000;
                    break;

                case 4:
                case 5:
                    worker->startEmissionColor.x--;
                    work->userWork = 10;
                    // fallthrough
                case 3:
                    SailSailer_FireHomingTorpedo(work, 0, -0x2000, 0);
                    work->shakeTimer = 0x4000;
                    break;

                case 7:
                case 8:
                    worker->startEmissionColor.x--;
                    work->userWork = 24;
                    // fallthrough
                case 6: {
                    u16 angle = FX_Atan2Idx(-work->position.x, -work->position.z);
                    SailTorpedo__Create(work, &work->position, (u16)(angle + (0xFFF - (mtMathRand() & 0x1FFE))), 0xA00);
                    work->shakeTimer = 0x4000;
                }
                break;
            }
        }
    }

    if (--worker->startEmissionColor.y <= 0)
    {
        work->userTimer  = 0;
        work->userWork = 0;

        switch (worker->objectRef->type)
        {
            case 4:
            case 5:
            case 8:
            case 9:
                SailSailerBoat_StartDiveAhead(work);
                break;

            default:
                SailSailerBoat_StartDiveBack(work);
                break;
        }
        return;
    }

    if (--worker->field_128 < 0)
        SailSailerBoat_StartManeuver(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #4
	mov r5, r0
	ldr r4, [r5, #0x124]
	mov r1, #0x40
	ldr r0, [r4, #0x17c]
	bl ObjSpdDownSet
	str r0, [r4, #0x17c]
	ldr r0, [r4, #0x184]
	mov r1, #0x80
	bl ObjSpdDownSet
	str r0, [r4, #0x184]
	ldr r0, [r5, #0x24]
	tst r0, #0x4000
	beq _0217C02C
	tst r0, #0x20
	beq _0217C034
	add r0, r4, #0x100
	ldrh r0, [r0, #0x2c]
	tst r0, #0x10
	bne _0217C034
_0217C02C:
	mov r0, r5
	bl SailSailerBoat_Bob
_0217C034:
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r5
	add r1, r1, #0x8000
	strh r1, [r5, #0x32]
	ldrh r2, [r5, #0x32]
	ldr r1, [r4, #0x17c]
	sub r1, r2, r1, lsl #2
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	mov r0, r5
	bl SailSailerBoat_LimitRange
	ldr r0, [r5, #0x24]
	tst r0, #0x4000
	beq _0217C150
	add r0, r4, #0x100
	ldrh r0, [r0, #0x2c]
	tst r0, #0x10
	beq _0217C150
	ldr r0, [r5, #0x2c]
	cmp r0, #0
	bne _0217C0A4
	ldr r0, [r5, #0x138]
	add r2, r5, #0x44
	mov r1, #0x2e
	bl SailAudio__PlaySpatialSequence
_0217C0A4:
	ldr r0, [r5, #0x2c]
	mvn r1, #0x7f
	add r0, r0, #1
	str r0, [r5, #0x2c]
	ldr r0, [r4, #0x180]
	mov r2, #0x600
	bl ObjSpdUpSet
	str r0, [r4, #0x180]
	ldr r0, [r5, #0x2c]
	tst r0, #7
	bne _0217C114
	mov r0, r5
	bl EffectSailWaterSplash2__Create
	ldr r2, [r0, #0x24]
	mov r1, #0x800
	orr r2, r2, #1
	str r2, [r0, #0x24]
	ldr r5, [r0, #0x38]
	mov r2, r5, asr #0x1f
	mov r2, r2, lsl #0xb
	adds r3, r1, r5, lsl #11
	orr r2, r2, r5, lsr #21
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r0, #0x38]
	str r5, [r0, #0x3c]
	str r2, [r0, #0x40]
_0217C114:
	ldr r0, [r4, #0x174]
	cmp r0, #0
	addge sp, sp, #4
	ldmgeia sp!, {r3, r4, r5, r6, pc}
	mov r0, #0
	str r0, [r4, #0x174]
	str r0, [r4, #0x180]
	add r0, r4, #0x100
	ldrh r2, [r0, #0x2c]
	mov r1, #0x14
	add sp, sp, #4
	bic r2, r2, #0x10
	strh r2, [r0, #0x2c]
	str r1, [r4, #0x140]
	ldmia sp!, {r3, r4, r5, r6, pc}
_0217C150:
	ldr r0, [r5, #0x28]
	cmp r0, #0
	beq _0217C2AC
	sub r0, r0, #1
	str r0, [r5, #0x28]
	add r0, r4, #0x100
	ldrh r0, [r0, #0x2c]
	tst r0, #0x20
	ldreq r0, [r5, #4]
	cmpeq r0, #0
	moveq r0, #0x4000
	streq r0, [r5, #4]
	ldr r0, [r5, #0x28]
	cmp r0, #0
	bne _0217C2AC
	add r0, r4, #0x100
	ldrh r1, [r0, #0x2c]
	orr r1, r1, #0x20
	strh r1, [r0, #0x2c]
	ldr r0, [r4, #0x138]
	cmp r0, #8
	addls pc, pc, r0, lsl #2
	b _0217C2AC
_0217C1AC:
	b _0217C1E0
	b _0217C1D0
	b _0217C1D0
	b _0217C218
	b _0217C208
	b _0217C208
	b _0217C248
	b _0217C238
	b _0217C238
_0217C1D0:
	sub r0, r0, #1
	str r0, [r4, #0x138]
	mov r0, #0xa
	str r0, [r5, #0x28]
_0217C1E0:
	ldr r6, =0x00007FFF
	mov r1, #0
	mov r0, r5
	sub r2, r1, #0x2000
	mov r3, #0x4000
	str r6, [sp]
	bl SailSailerBoat_FireShell
	mov r0, #0x4000
	str r0, [r5, #4]
	b _0217C2AC
_0217C208:
	sub r0, r0, #1
	str r0, [r4, #0x138]
	mov r0, #0xa
	str r0, [r5, #0x28]
_0217C218:
	mov r1, #0
	mov r0, r5
	mov r3, r1
	sub r2, r1, #0x2000
	bl SailSailer_FireHomingTorpedo
	mov r0, #0x4000
	str r0, [r5, #4]
	b _0217C2AC
_0217C238:
	sub r0, r0, #1
	str r0, [r4, #0x138]
	mov r0, #0x18
	str r0, [r5, #0x28]
_0217C248:
	ldr r0, [r5, #0x44]
	ldr r1, [r5, #0x4c]
	rsb r0, r0, #0
	rsb r1, r1, #0
	bl FX_Atan2Idx
	ldr ip, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r6, [ip]
	ldr r2, =0x3C6EF35F
	ldr r3, =0x00001FFE
	mla lr, r6, r1, r2
	mov r1, lr, lsr #0x10
	mov r1, r1, lsl #0x10
	and r1, r3, r1, lsr #16
	rsb r1, r1, r3, lsr #1
	add r0, r0, r1
	mov r1, r0, lsl #0x10
	mov r0, r5
	mov r2, r1, lsr #0x10
	add r1, r5, #0x44
	mov r3, #0xa00
	str lr, [ip]
	bl SailTorpedo__Create
	mov r0, #0x4000
	str r0, [r5, #4]
_0217C2AC:
	ldr r0, [r4, #0x13c]
	sub r0, r0, #1
	str r0, [r4, #0x13c]
	cmp r0, #0
	bgt _0217C328
	mov r0, #0
	str r0, [r5, #0x2c]
	str r0, [r5, #0x28]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #9
	addls pc, pc, r0, lsl #2
	b _0217C308
_0217C2E0:
	b _0217C308
	b _0217C308
	b _0217C308
	b _0217C308
	b _0217C318
	b _0217C318
	b _0217C308
	b _0217C308
	b _0217C318
	b _0217C318
_0217C308:
	mov r0, r5
	bl SailSailerBoat_StartDiveBack
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_0217C318:
	mov r0, r5
	bl SailSailerBoat_StartDiveAhead
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_0217C328:
	ldr r0, [r4, #0x128]
	subs r0, r0, #1
	addpl sp, sp, #4
	str r0, [r4, #0x128]
	ldmplia sp!, {r3, r4, r5, r6, pc}
	mov r0, r5
	bl SailSailerBoat_StartManeuver
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Puts it a distance ahead of the sailer, on the course.
NONMATCH_FUNC void SailSailerBoat_SetVoyagePos(StageTask *work, fx32 ahead, fx32 seaScale, fx32 turnScale)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    fx32 sea = SailSailer_Abs(voyageManager->segmentList[worker->voyagePosition.z >> 19].targetSeaAngle) >> 2;

    worker->voyagePosition.z = voyageManager->voyagePos + (ahead - MultiplyFX(seaScale, sea));
    worker->voyagePosition.z -= MultiplyFX(worker->startEmissionColor.x << 12, turnScale);

    SailVoyageSegment *segment = &voyageManager->segmentList[worker->voyagePosition.z >> 19];
    worker->objectAngle        = SailVoyageManager__GetAngleForSegmentPos(segment, FX_Div(worker->voyagePosition.z & 0x7FFFF, SailVoyageManager__GetSegmentSize(segment)));
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	ldr r4, [r0, #0x124]
	mov r7, r1
	mov r6, r2
	mov r5, r3
	bl SailManager__GetWork
	ldr r0, [r0, #0x98]
	ldr r1, [r4, #0x178]
	ldr r3, [r0, #0xc0]
	mov r2, r1, asr #0x13
	mov r1, #0x28
	mla r1, r2, r1, r3
	ldrsh r1, [r1, #0xa]
	ldr r3, [r0, #0x44]
	cmp r1, #0
	rsblt r1, r1, #0
	mov r1, r1, asr #2
	smull r2, r1, r6, r1
	adds r2, r2, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	sub r1, r7, r2
	add r6, r3, r1
	str r6, [r4, #0x178]
	ldr r1, [r4, #0x138]
	mov r1, r1, lsl #0xc
	smull r3, r2, r1, r5
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	sub r3, r6, r2
	str r3, [r4, #0x178]
	mov r2, r3, asr #0x13
	mov r1, #0x28
	mul r5, r2, r1
	ldr r6, [r0, #0xc0]
	add r0, r6, r5
	bl SailVoyageManager__GetSegmentSize
	ldr r3, [r4, #0x178]
	ldr r2, =0x0007FFFF
	mov r1, r0
	and r0, r3, r2
	bl FX_Div
	mov r1, r0
	add r0, r6, r5
	bl SailVoyageManager__GetAngleForSegmentPos
	add r1, r4, #0x100
	strh r0, [r1, #0x6e]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Waits unseen for the sailer to reach it.
NONMATCH_FUNC void SailSailerBoat_StartAmbush(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager__GetWork();

    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW | DISPLAY_FLAG_DISABLE_UPDATE;
    work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    SetTaskState(work, SailSailerBoat_State_Ambush);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl SailManager__GetWork
	ldr r1, [r4, #0x20]
	ldr r0, =SailSailerBoat_State_Ambush
	orr r1, r1, #0x20
	orr r1, r1, #0x1000
	str r1, [r4, #0x20]
	ldr r1, [r4, #0x18]
	orr r1, r1, #2
	str r1, [r4, #0x18]
	str r0, [r4, #0xf4]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Shows itself once the sailer is there.
NONMATCH_FUNC void SailSailerBoat_State_Ambush(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    if (worker->voyagePosition.z - voyageManager->voyagePos >= 0)
        return;

    work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_UPDATE;

    switch (worker->objectRef->type)
    {
        case 0xD:
        case SAILSAILER_TYPE_BIRD_SWEEP:
            SailSailerBoat_StartSweep(work);
            break;

        case 0x12:
        case 0x13:
            SailSailerBoat_StartCrossDive(work);
            break;

        default:
            SailSailerBoat_StartBomberRun(work);
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r0, [r0, #0x98]
	ldr r1, [r4, #0x178]
	ldr r0, [r0, #0x44]
	subs r0, r1, r0
	ldmplia sp!, {r3, r4, r5, pc}
	ldr r0, [r5, #0x18]
	bic r0, r0, #2
	str r0, [r5, #0x18]
	ldr r0, [r5, #0x20]
	bic r0, r0, #0x1000
	str r0, [r5, #0x20]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	sub r0, r0, #0xb
	cmp r0, #9
	addls pc, pc, r0, lsl #2
	b _0217C4E4
_0217C4BC:
	b _0217C4E4
	b _0217C4E4
	b _0217C4F0
	b _0217C4E4
	b _0217C4E4
	b _0217C4E4
	b _0217C4E4
	b _0217C4FC
	b _0217C4FC
	b _0217C4F0
_0217C4E4:
	mov r0, r5
	bl SailSailerBoat_StartBomberRun
	ldmia sp!, {r3, r4, r5, pc}
_0217C4F0:
	mov r0, r5
	bl SailSailerBoat_StartSweep
	ldmia sp!, {r3, r4, r5, pc}
_0217C4FC:
	mov r0, r5
	bl SailSailerBoat_StartCrossDive
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts a flight across the course to drop a bomb.
NONMATCH_FUNC void SailSailerBoat_StartBomberRun(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSailerBoat_State_BomberRun);
    work->userFlag |= 1;
    SailSailerBoat_SetVoyagePos(work, 0x10000, 0x8000, 0x400);

    work->dir.y = worker->objectAngle;
    fx32 speed  = 0x1A00;
    if (worker->voyagePosition.x < 0)
    {
        work->dir.y += 0x4000;
    }
    else
    {
        work->dir.y -= 0x4000;
        speed = -speed;
    }
    worker->voyageVelocity.x     = speed;
    work->userWork              = 0;
    worker->startEmissionColor.x = 0;

    if (worker->objectRef->objectRef != NULL)
    {
        s32 distance                 = SailSailer_Abs(worker->objectRef->objectRef->voyagePosition.x - 0x80) - 0x48;
        worker->startEmissionColor.y = MultiplyFX(distance, 0x900) + 0x10;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r2, =SailSailerBoat_State_BomberRun
	mov r1, #0x10000
	str r2, [r5, #0xf4]
	ldr r3, [r5, #0x24]
	mov r2, #0x8000
	orr ip, r3, #1
	mov r3, #0x400
	str ip, [r5, #0x24]
	bl SailSailerBoat_SetVoyagePos
	add r0, r4, #0x100
	ldrh r0, [r0, #0x6e]
	strh r0, [r5, #0x32]
	ldr r0, [r4, #0x170]
	ldrh r1, [r5, #0x32]
	cmp r0, #0
	mov r0, #0x1a00
	addlt r1, r1, #0x4000
	subge r1, r1, #0x4000
	rsbge r0, r0, #0
	strh r1, [r5, #0x32]
	str r0, [r4, #0x17c]
	mov r0, #0
	str r0, [r5, #0x28]
	str r0, [r4, #0x138]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x3c]
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r0, #0]
	mov r1, #0
	subs r0, r0, #0x80
	rsbmi r0, r0, #0
	sub r2, r0, #0x48
	mov r0, #0x900
	umull r5, r3, r2, r0
	mla r3, r2, r1, r3
	mov r1, r2, asr #0x1f
	mla r3, r1, r0, r3
	adds r2, r5, #0x800
	adc r0, r3, #0
	mov r1, r2, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r0, r1, #0x10
	str r0, [r4, #0x13c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Flies over, drops its bomb and climbs away.
NONMATCH_FUNC void SailSailerBoat_State_BomberRun(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

    s16 turn = voyageManager->angleMove;
    if (turn != 0)
        work->dir.y += turn;

    work->userWork++;
    if ((u32)work->userWork > worker->startEmissionColor.y)
    {
        worker->voyageVelocity.y = ObjSpdUpSet(worker->voyageVelocity.y, -0x100, 0x2800);
        if (work->userWork == worker->startEmissionColor.y + 20)
        {
            StageTask *bomb = SailBomber3__Create(work, &work->position);
            if (bomb != NULL)
            {
                bomb->velocity.z = MultiplyFX(CosFX((s32)work->dir.y), 0xD00);
                bomb->velocity.x = MultiplyFX(SinFX((s32)work->dir.y), 0xD00);
            }
            work->shakeTimer   = 0x4000;
            work->hitstopTimer = 0x4000;
        }
    }
    else
    {
        worker->voyageVelocity.y = 0;
    }

    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);

    if (worker->voyagePosition.y < -0x10000)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r1, [r5, #0x20]
	ldr r2, [r0, #0x98]
	bic r0, r1, #0x20
	str r0, [r5, #0x20]
	ldrsh r1, [r2, #0x38]
	cmp r1, #0
	ldrneh r0, [r5, #0x32]
	addne r0, r0, r1
	strneh r0, [r5, #0x32]
	ldr r0, [r5, #0x28]
	add r1, r0, #1
	str r1, [r5, #0x28]
	ldr r0, [r4, #0x13c]
	cmp r1, r0
	bls _0217C6E0
	ldr r0, [r4, #0x180]
	mvn r1, #0xff
	mov r2, #0x2800
	bl ObjSpdUpSet
	str r0, [r4, #0x180]
	ldr r0, [r4, #0x13c]
	ldr r1, [r5, #0x28]
	add r0, r0, #0x14
	cmp r1, r0
	bne _0217C6E8
	mov r0, r5
	add r1, r5, #0x44
	bl SailBomber3__Create
	cmp r0, #0
	beq _0217C6D0
	ldrh r1, [r5, #0x32]
	ldr ip, =FX_SinCosTable_
	mov r2, #0
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r1, r1, #1
	mov r1, r1, lsl #1
	ldrsh r3, [ip, r1]
	mov r1, #0xd00
	umull r6, lr, r3, r1
	mla lr, r3, r2, lr
	mov r3, r3, asr #0x1f
	adds r6, r6, #0x800
	mla lr, r3, r1, lr
	adc r3, lr, #0
	mov r6, r6, lsr #0xc
	orr r6, r6, r3, lsl #20
	str r6, [r0, #0xa0]
	ldrh r3, [r5, #0x32]
	mov r3, r3, asr #4
	mov r3, r3, lsl #2
	ldrsh r3, [ip, r3]
	umull lr, ip, r3, r1
	adds lr, lr, #0x800
	mla ip, r3, r2, ip
	mov r2, r3, asr #0x1f
	mla ip, r2, r1, ip
	adc r1, ip, #0
	mov r2, lr, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r0, #0x98]
_0217C6D0:
	mov r0, #0x4000
	str r0, [r5, #4]
	str r0, [r5, #8]
	b _0217C6E8
_0217C6E0:
	mov r0, #0
	str r0, [r4, #0x180]
_0217C6E8:
	mov r0, r5
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	mov r0, #0x10000
	ldr r1, [r4, #0x174]
	rsb r0, r0, #0
	cmp r1, r0
	ldmgeia sp!, {r4, r5, r6, pc}
	ldr r0, [r5, #0x18]
	orr r0, r0, #4
	str r0, [r5, #0x18]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Starts charging at the sailer before flying off.
NONMATCH_FUNC void SailSailerBoat_StartLeap(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSailerBoat_State_Leap);
    work->userFlag |= 1;
    SailObject_LookAtPlayer(work);
    work->dir.y     = FX_Atan2Idx(worker->camPos.x - work->position.x, worker->camPos.z - work->position.z);
    work->userTimer  = 0;
    work->userWork = 0;

    s32 distance                 = SailSailer_Abs(worker->objectRef->objectRef->voyagePosition.x - 0x80);
    worker->startEmissionColor.y = MultiplyFX(distance, 0x200) + 0x18;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r1, =SailSailerBoat_State_Leap
	str r1, [r5, #0xf4]
	ldr r1, [r5, #0x24]
	orr r1, r1, #1
	str r1, [r5, #0x24]
	bl SailObject_LookAtPlayer
	ldr r3, [r4, #0x10]
	ldr r0, [r5, #0x44]
	ldr r2, [r4, #0x18]
	ldr r1, [r5, #0x4c]
	sub r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	strh r0, [r5, #0x32]
	mov r0, #0
	str r0, [r5, #0x2c]
	str r0, [r5, #0x28]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x3c]
	ldr r0, [r0, #0]
	subs r3, r0, #0x80
	rsbmi r3, r3, #0
	mov r0, r3, asr #0x1f
	mov r1, r0, lsl #9
	mov r0, #0x800
	adds r2, r0, r3, lsl #9
	orr r1, r1, r3, lsr #23
	adc r0, r1, #0
	mov r1, r2, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r0, r1, #0x18
	str r0, [r4, #0x13c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Charges, drops a bomb and climbs away.
NONMATCH_FUNC void SailSailerBoat_State_Leap(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    s16 turn = voyageManager->angleMove;
    if (turn != 0)
    {
        MtxFx33 rotation;
        MTX_RotY33(&rotation, SinFX((s32)(u16)turn), CosFX((s32)(u16)turn));
        MTX_MultVec33(&work->position, &rotation, &work->position);
        work->dir.y += voyageManager->angleMove;
    }

    work->userWork++;
    if ((u32)work->userWork > worker->startEmissionColor.y)
    {
        work->velocity.y = ObjSpdUpSet(work->velocity.y, -0x100, 0x2800);
        if (work->userWork == worker->startEmissionColor.y + 20)
        {
            StageTask *bomb = SailBomber3__Create(work, &work->position);
            if (bomb != NULL)
            {
                bomb->velocity.x = work->velocity.x >> 1;
                bomb->velocity.z = work->velocity.z >> 1;
            }
            work->shakeTimer   = 0x4000;
            work->hitstopTimer = 0x4000;
        }
    }
    else
    {
        work->velocity.y = 0;
    }

    SailObject_ApplyRotation(work);
    work->velocity.z = MultiplyFX(CosFX((s32)work->dir.y), 0x1A00);
    work->velocity.x = MultiplyFX(SinFX((s32)work->dir.y), 0x1A00);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x24
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	ldr r5, [r0, #0x98]
	ldrsh r0, [r5, #0x38]
	cmp r0, #0
	beq _0217C830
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
	ldrh r1, [r6, #0x32]
	ldrsh r0, [r5, #0x38]
	add r0, r1, r0
	strh r0, [r6, #0x32]
_0217C830:
	ldr r0, [r6, #0x28]
	add r1, r0, #1
	str r1, [r6, #0x28]
	ldr r0, [r4, #0x13c]
	cmp r1, r0
	bls _0217C8AC
	ldr r0, [r6, #0x9c]
	mvn r1, #0xff
	mov r2, #0x2800
	bl ObjSpdUpSet
	str r0, [r6, #0x9c]
	ldr r0, [r4, #0x13c]
	ldr r1, [r6, #0x28]
	add r0, r0, #0x14
	cmp r1, r0
	bne _0217C8B4
	mov r0, r6
	add r1, r6, #0x44
	bl SailBomber3__Create
	cmp r0, #0
	beq _0217C89C
	ldr r1, [r6, #0x98]
	mov r1, r1, asr #1
	str r1, [r0, #0x98]
	ldr r1, [r6, #0xa0]
	mov r1, r1, asr #1
	str r1, [r0, #0xa0]
_0217C89C:
	mov r0, #0x4000
	str r0, [r6, #4]
	str r0, [r6, #8]
	b _0217C8B4
_0217C8AC:
	mov r0, #0
	str r0, [r6, #0x9c]
_0217C8B4:
	mov r0, r6
	bl SailObject_ApplyRotation
	ldrh r0, [r6, #0x32]
	ldr r3, =FX_SinCosTable_
	mov r1, #0
	mov r0, r0, asr #4
	mov r0, r0, lsl #1
	add r0, r0, #1
	mov r0, r0, lsl #1
	ldrsh r2, [r3, r0]
	mov r0, #0x1a00
	umull r5, r4, r2, r0
	mla r4, r2, r1, r4
	mov r2, r2, asr #0x1f
	adds r5, r5, #0x800
	mla r4, r2, r0, r4
	adc r2, r4, #0
	mov r4, r5, lsr #0xc
	orr r4, r4, r2, lsl #20
	str r4, [r6, #0xa0]
	ldrh r2, [r6, #0x32]
	mov r2, r2, asr #4
	mov r2, r2, lsl #2
	ldrsh r2, [r3, r2]
	umull r4, r3, r2, r0
	adds r4, r4, #0x800
	mla r3, r2, r1, r3
	mov r1, r2, asr #0x1f
	mla r3, r1, r0, r3
	adc r0, r3, #0
	mov r1, r4, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r6, #0x98]
	add sp, sp, #0x24
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Starts a turning pass across the course.
NONMATCH_FUNC void SailSailerBoat_StartSweep(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSailerBoat_State_Sweep);
    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_UPDATE;
    work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    work->userFlag |= 1;
    work->userTimer = 0;
    SailSailerBoat_SetVoyagePos(work, 0x28000, 0x8000, 0xC80);

    worker->startEmissionColor.x = worker->startEmissionColor.x > 0x20 ? 1 : 0;
    work->dir.y                  = worker->objectAngle;
    work->userWork              = 0x8000;
    if (worker->startEmissionColor.x != 0)
    {
        work->dir.y += 0x8000;
        work->userWork = 0;
    }
    worker->voyageVelocity.y = 0x800;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r1, =SailSailerBoat_State_Sweep
	mov ip, #0
	str r1, [r5, #0xf4]
	ldr r2, [r5, #0x20]
	mov r1, #0x28000
	bic r2, r2, #0x1000
	str r2, [r5, #0x20]
	ldr r3, [r5, #0x18]
	mov r2, #0x8000
	bic r3, r3, #2
	str r3, [r5, #0x18]
	ldr lr, [r5, #0x24]
	mov r3, #0xc80
	orr lr, lr, #1
	str lr, [r5, #0x24]
	str ip, [r5, #0x2c]
	bl SailSailerBoat_SetVoyagePos
	ldr r0, [r4, #0x138]
	cmp r0, #0x20
	movgt r0, #1
	movle r0, #0
	str r0, [r4, #0x138]
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, #0x8000
	strh r1, [r5, #0x32]
	str r0, [r5, #0x28]
	ldr r0, [r4, #0x138]
	cmp r0, #0
	beq _0217C9DC
	ldrh r1, [r5, #0x32]
	mov r0, #0
	add r1, r1, #0x8000
	strh r1, [r5, #0x32]
	str r0, [r5, #0x28]
_0217C9DC:
	mov r0, #0x800
	str r0, [r4, #0x180]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Circles past, launching a torpedo on the way.
NONMATCH_FUNC void SailSailerBoat_State_Sweep(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

    s16 turn = voyageManager->angleMove;
    if (turn != 0)
        work->dir.y += turn;

    work->userTimer++;
    if ((s32)work->userTimer >= 60)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
    }
    else if (worker->startEmissionColor.x != 0)
    {
        work->dir.y -= 0x260;
        work->userWork += 0x260;
    }
    else
    {
        work->dir.y += 0x260;
        work->userWork -= 0x260;
    }

    if ((s32)work->userTimer <= 16)
    {
        worker->voyageVelocity.y = ObjSpdDownSet(worker->voyageVelocity.y, 0x100);
    }
    else
    {
        worker->voyageVelocity.y = ObjSpdUpSet(worker->voyageVelocity.y, -0x80, 0x2000);
        work->dir.x -= 0xC0;
    }

    if (worker->objectRef->type != SAILSAILER_TYPE_BIRD_SWEEP && work->userTimer == 16)
    {
        SailTorpedo__Create(work, &work->position, FX_Atan2Idx(-work->position.x, -work->position.z), 0xA00);
        work->shakeTimer = 0x4000;
    }

    SailObject_ApplyRotation(work);
    worker->voyageVelocity.z = MultiplyFX(CosFX((s32)(u16)work->userWork), 0x1A00);
    worker->voyageVelocity.x = MultiplyFX(SinFX((s32)(u16)work->userWork), 0x1A00);
    SailObject_HandleVoyageVelocity(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r1, [r5, #0x20]
	ldr r2, [r0, #0x98]
	bic r0, r1, #0x20
	str r0, [r5, #0x20]
	ldrsh r1, [r2, #0x38]
	cmp r1, #0
	ldrneh r0, [r5, #0x32]
	addne r0, r0, r1
	strneh r0, [r5, #0x32]
	ldr r0, [r5, #0x2c]
	add r0, r0, #1
	str r0, [r5, #0x2c]
	cmp r0, #0x3c
	blt _0217CA44
	ldr r0, [r5, #0x18]
	orr r0, r0, #4
	str r0, [r5, #0x18]
	b _0217CA80
_0217CA44:
	ldr r0, [r4, #0x138]
	cmp r0, #0
	ldrh r0, [r5, #0x32]
	beq _0217CA6C
	sub r0, r0, #0x260
	strh r0, [r5, #0x32]
	ldr r0, [r5, #0x28]
	add r0, r0, #0x260
	str r0, [r5, #0x28]
	b _0217CA80
_0217CA6C:
	add r0, r0, #0x260
	strh r0, [r5, #0x32]
	ldr r0, [r5, #0x28]
	sub r0, r0, #0x260
	str r0, [r5, #0x28]
_0217CA80:
	ldr r0, [r5, #0x2c]
	cmp r0, #0x10
	ldr r0, [r4, #0x180]
	bgt _0217CAA0
	mov r1, #0x100
	bl ObjSpdDownSet
	str r0, [r4, #0x180]
	b _0217CABC
_0217CAA0:
	mvn r1, #0x7f
	mov r2, #0x2000
	bl ObjSpdUpSet
	str r0, [r4, #0x180]
	ldrh r0, [r5, #0x30]
	sub r0, r0, #0xc0
	strh r0, [r5, #0x30]
_0217CABC:
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #0x14
	beq _0217CB08
	ldr r0, [r5, #0x2c]
	cmp r0, #0x10
	bne _0217CB08
	ldr r0, [r5, #0x44]
	ldr r1, [r5, #0x4c]
	rsb r0, r0, #0
	rsb r1, r1, #0
	bl FX_Atan2Idx
	mov r2, r0
	mov r0, r5
	add r1, r5, #0x44
	mov r3, #0xa00
	bl SailTorpedo__Create
	mov r0, #0x4000
	str r0, [r5, #4]
_0217CB08:
	mov r0, r5
	bl SailObject_ApplyRotation
	ldr r0, [r5, #0x28]
	ldr r1, =FX_SinCosTable_
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r0, r0, lsl #1
	add r0, r0, #1
	mov r0, r0, lsl #1
	ldrsh r0, [r1, r0]
	mov r3, #0x1a00
	mov ip, #0
	umull lr, r2, r0, r3
	mla r2, r0, ip, r2
	mov r0, r0, asr #0x1f
	adds lr, lr, #0x800
	mla r2, r0, r3, r2
	adc r0, r2, #0
	mov r2, lr, lsr #0xc
	orr r2, r2, r0, lsl #20
	str r2, [r4, #0x184]
	ldr r2, [r5, #0x28]
	mov r0, r5
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	mov r2, r2, asr #4
	mov r2, r2, lsl #2
	ldrsh r1, [r1, r2]
	umull r5, r2, r1, r3
	adds r5, r5, #0x800
	mla r2, r1, ip, r2
	mov r1, r1, asr #0x1f
	mla r2, r1, r3, r2
	adc r1, r2, #0
	mov r2, r5, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4, #0x17c]
	bl SailObject_HandleVoyageVelocity
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts floating, always turned to the middle.
NONMATCH_FUNC void SailSailerBoat_StartFacing(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailSailerBoat_State_Facing);
    work->userFlag &= ~1;
#else
    // clang-format off
	ldr r1, =SailSailerBoat_State_Facing
	str r1, [r0, #0xf4]
	ldr r1, [r0, #0x24]
	bic r1, r1, #1
	str r1, [r0, #0x24]
	bx lr
// clang-format on
#endif
}

// Floats and turns to the middle.
NONMATCH_FUNC void SailSailerBoat_State_Facing(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager__GetWork();
    SailObject_Oscillate(work);
    SailObject_HandleVoyageVelocity(work);
    work->dir.y = FX_Atan2Idx(-work->position.x, -work->position.z);
    SailObject_ApplyRotation(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl SailManager__GetWork
	mov r0, r4
	bl SailObject_Oscillate
	mov r0, r4
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r4, #0x44]
	ldr r1, [r4, #0x4c]
	rsb r0, r0, #0
	rsb r1, r1, #0
	bl FX_Atan2Idx
	strh r0, [r4, #0x32]
	mov r0, r4
	bl SailObject_ApplyRotation
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts a cruiser towards the sailer.
NONMATCH_FUNC void SailSailerBoat_StartEscortOncoming(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSailerBoat_State_EscortOncoming);
    worker->voyageVelocity.z = -0x400;
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	ldr r2, =SailSailerBoat_State_EscortOncoming
	mov r1, #0x400
	str r2, [r0, #0xf4]
	rsb r1, r1, #0
	str r1, [r3, #0x184]
	bx lr
// clang-format on
#endif
}

// Comes on until near, then slows beside the sailer.
NONMATCH_FUNC void SailSailerBoat_State_EscortOncoming(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    SailSailerBoat_Bob(work);
    work->dir.y = worker->objectAngle + 0x8000;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);

    fx32 range = SailSailer_Abs(voyageManager->segmentList[worker->segmentID].targetSeaAngle) >> 2;
    range      = MultiplyFX(range, -0x10000);
    fx32 limit = range + 0x14000;
    if (worker->voyagePosition.z - voyageManager->voyagePos >= limit)
        return;

    if (worker->startEmissionColor.x == 0)
    {
        switch (worker->objectRef->type)
        {
            case 0xE:
            case 0x11:
                SailSailerBoat_StartDropBack(work);
                break;

            case 0xF:
            case 0x10:
                SailSailerBoat_StartSlowDown(work);
                break;
        }
    }
    else
    {
        SailSailerBoat_StartWander(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	ldr r5, [r0, #0x98]
	mov r0, r6
	bl SailSailerBoat_Bob
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r6
	add r1, r1, #0x8000
	strh r1, [r6, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r6
	bl SailObject_HandleVoyageVelocity
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6c]
	ldr r2, [r5, #0xc0]
	mov r0, #0x28
	mla r0, r1, r0, r2
	ldrsh r0, [r0, #0xa]
	mvn r1, #0
	cmp r0, #0
	rsblt r0, r0, #0
	mov r2, r0, asr #2
	mov r0, r1, lsl #0x10
	umull ip, r3, r2, r0
	mla r3, r2, r1, r3
	mov r1, r2, asr #0x1f
	mla r3, r1, r0, r3
	adds r2, ip, #0x800
	adc r0, r3, #0
	mov r1, r2, lsr #0xc
	orr r1, r1, r0, lsl #20
	ldr r3, [r4, #0x178]
	ldr r2, [r5, #0x44]
	add r0, r1, #0x14000
	sub r1, r3, r2
	cmp r1, r0
	ldmgeia sp!, {r4, r5, r6, pc}
	ldr r0, [r4, #0x138]
	cmp r0, #0
	bne _0217CD24
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	sub r0, r0, #0xe
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	ldmia sp!, {r4, r5, r6, pc}
_0217CCFC:
	b _0217CD0C
	b _0217CD18
	b _0217CD18
	b _0217CD0C
_0217CD0C:
	mov r0, r6
	bl SailSailerBoat_StartDropBack
	ldmia sp!, {r4, r5, r6, pc}
_0217CD18:
	mov r0, r6
	bl SailSailerBoat_StartSlowDown
	ldmia sp!, {r4, r5, r6, pc}
_0217CD24:
	mov r0, r6
	bl SailSailerBoat_StartWander
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Starts a cruiser matching the sailer's way.
NONMATCH_FUNC void SailSailerBoat_StartSlowDown(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailSailerBoat_State_SlowDown);
#else
    // clang-format off
	ldr r1, =SailSailerBoat_State_SlowDown
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Turns with the sailer and speeds up to its pace.
NONMATCH_FUNC void SailSailerBoat_State_SlowDown(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SailManager__GetWork();
    SailSailerBoat_Bob(work);
    worker->voyageVelocity.x = ObjSpdDownSet(worker->voyageVelocity.x, 0x18);
    worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, 0x20, 0x600);
    work->dir.y = worker->objectAngle + 0x8000;
    work->dir.y -= 4 * worker->voyageVelocity.x;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r5, [r4, #0x124]
	bl SailManager__GetWork
	mov r0, r4
	bl SailSailerBoat_Bob
	ldr r0, [r5, #0x17c]
	mov r1, #0x18
	bl ObjSpdDownSet
	str r0, [r5, #0x17c]
	ldr r0, [r5, #0x184]
	mov r1, #0x20
	mov r2, #0x600
	bl ObjSpdUpSet
	str r0, [r5, #0x184]
	add r0, r5, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r4
	add r1, r1, #0x8000
	strh r1, [r4, #0x32]
	ldr r1, [r5, #0x17c]
	ldrh r2, [r4, #0x32]
	sub r1, r2, r1, lsl #2
	strh r1, [r4, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r4
	bl SailObject_HandleVoyageVelocity
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts a cruiser behind the sailer, keeping pace.
NONMATCH_FUNC void SailSailerBoat_StartPace(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSailerBoat_State_Pace);
    worker->voyageVelocity.z = 0x600;

    worker->voyagePosition.z = SailManager__GetWork()->voyageManager->voyagePos - 0x18000;
    SailVoyageSegment *segment = &SailManager__GetWork()->voyageManager->segmentList[worker->voyagePosition.z >> 19];
    worker->objectAngle        = SailVoyageManager__GetAngleForSegmentPos(segment, FX_Div(worker->voyagePosition.z & 0x7FFFF, SailVoyageManager__GetSegmentSize(segment)));

    if (worker->objectRef->type == SAILSAILER_TYPE_CRUISER)
        worker->voyageVelocity.z = 0xA00;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r4, [r0, #0x124]
	ldr r2, =SailSailerBoat_State_Pace
	mov r1, #0x600
	str r2, [r0, #0xf4]
	str r1, [r4, #0x184]
	bl SailManager__GetWork
	ldr r3, [r0, #0x98]
	mov r0, #0x28
	ldr r1, [r3, #0x44]
	sub r2, r1, #0x18000
	mov r1, r2, asr #0x13
	str r2, [r4, #0x178]
	mul r5, r1, r0
	ldr r6, [r3, #0xc0]
	add r0, r6, r5
	bl SailVoyageManager__GetSegmentSize
	ldr r3, [r4, #0x178]
	ldr r2, =0x0007FFFF
	mov r1, r0
	and r0, r3, r2
	bl FX_Div
	mov r1, r0
	add r0, r6, r5
	bl SailVoyageManager__GetAngleForSegmentPos
	add r1, r4, #0x100
	strh r0, [r1, #0x6e]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #0x17
	moveq r0, #0xa00
	streq r0, [r4, #0x184]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Draws ahead of the sailer, then fights.
NONMATCH_FUNC void SailSailerBoat_State_Pace(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    SailSailerBoat_Bob(work);
    work->dir.y = worker->objectAngle + 0x8000;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);

    fx32 range = SailSailer_Abs(voyageManager->segmentList[worker->segmentID].targetSeaAngle) >> 2;
    range      = MultiplyFX(range, -0x10000);
    fx32 limit = range + 0x14000;
    if (worker->voyagePosition.z - voyageManager->voyagePos <= limit)
        return;

    if (worker->startEmissionColor.x == 0)
    {
        switch (worker->objectRef->type)
        {
            case 0xE:
            case 0x11:
                SailSailerBoat_StartDropBack(work);
                break;

            case 0xF:
            case 0x10:
                SailSailerBoat_StartSlowDown(work);
                break;
        }
    }
    else if (worker->objectRef->type == SAILSAILER_TYPE_CRUISER)
    {
        SailSailerBoat_StartWeave(work);
    }
    else
    {
        SailSailerBoat_StartWander(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	ldr r5, [r0, #0x98]
	mov r0, r6
	bl SailSailerBoat_Bob
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r6
	add r1, r1, #0x8000
	strh r1, [r6, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r6
	bl SailObject_HandleVoyageVelocity
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6c]
	ldr r2, [r5, #0xc0]
	mov r0, #0x28
	mla r0, r1, r0, r2
	ldrsh r0, [r0, #0xa]
	mvn r1, #0
	cmp r0, #0
	rsblt r0, r0, #0
	mov r2, r0, asr #2
	mov r0, r1, lsl #0x10
	umull ip, r3, r2, r0
	mla r3, r2, r1, r3
	mov r1, r2, asr #0x1f
	mla r3, r1, r0, r3
	adds r2, ip, #0x800
	adc r0, r3, #0
	mov r1, r2, lsr #0xc
	orr r1, r1, r0, lsl #20
	ldr r3, [r4, #0x178]
	ldr r2, [r5, #0x44]
	add r0, r1, #0x14000
	sub r1, r3, r2
	cmp r1, r0
	ldmleia sp!, {r4, r5, r6, pc}
	ldr r0, [r4, #0x138]
	cmp r0, #0
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	bne _0217CF28
	sub r0, r0, #0xe
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	ldmia sp!, {r4, r5, r6, pc}
_0217CF00:
	b _0217CF10
	b _0217CF1C
	b _0217CF1C
	b _0217CF10
_0217CF10:
	mov r0, r6
	bl SailSailerBoat_StartDropBack
	ldmia sp!, {r4, r5, r6, pc}
_0217CF1C:
	mov r0, r6
	bl SailSailerBoat_StartSlowDown
	ldmia sp!, {r4, r5, r6, pc}
_0217CF28:
	cmp r0, #0x17
	mov r0, r6
	bne _0217CF3C
	bl SailSailerBoat_StartWeave
	ldmia sp!, {r4, r5, r6, pc}
_0217CF3C:
	bl SailSailerBoat_StartWander
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Starts a cruiser falling back.
NONMATCH_FUNC void SailSailerBoat_StartDropBack(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailSailerBoat_State_DropBack);
#else
    // clang-format off
	ldr r1, =SailSailerBoat_State_DropBack
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Falls back towards the sailer.
NONMATCH_FUNC void SailSailerBoat_State_DropBack(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SailManager__GetWork();
    SailSailerBoat_Bob(work);
    worker->voyageVelocity.x = ObjSpdDownSet(worker->voyageVelocity.x, 0x18);
    if (worker->objectRef->type == SAILSAILER_TYPE_CRUISER)
        worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, -0x138, 0xA00);
    else
        worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, -0x20, 0x600);
    work->dir.y = worker->objectAngle + 0x8000;
    work->dir.y -= 4 * worker->voyageVelocity.x;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	mov r0, r5
	bl SailSailerBoat_Bob
	ldr r0, [r4, #0x17c]
	mov r1, #0x18
	bl ObjSpdDownSet
	str r0, [r4, #0x17c]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #0x17
	bne _0217CFA4
	mov r1, #0x138
	ldr r0, [r4, #0x184]
	rsb r1, r1, #0
	mov r2, #0xa00
	bl ObjSpdUpSet
	b _0217CFB4
_0217CFA4:
	ldr r0, [r4, #0x184]
	mvn r1, #0x1f
	mov r2, #0x600
	bl ObjSpdUpSet
_0217CFB4:
	str r0, [r4, #0x184]
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r5
	add r1, r1, #0x8000
	strh r1, [r5, #0x32]
	ldrh r2, [r5, #0x32]
	ldr r1, [r4, #0x17c]
	sub r1, r2, r1, lsl #2
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts a cruiser swerving about, firing.
NONMATCH_FUNC void SailSailerBoat_StartWander(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSailerBoat_State_Wander);
    if (worker->voyagePosition.x > 0)
        worker->field_12C |= SAILSAILER_STEER_SLOWER;
    else
        worker->field_12C |= SAILSAILER_STEER_FASTER;
    work->userWork = 100;
#else
    // clang-format off
	ldr r2, [r0, #0x124]
	ldr r1, =SailSailerBoat_State_Wander
	str r1, [r0, #0xf4]
	ldr r1, [r2, #0x170]
	cmp r1, #0
	add r1, r2, #0x100
	ldrgth r2, [r1, #0x2c]
	orrgt r2, r2, #2
	ldrleh r2, [r1, #0x2c]
	orrle r2, r2, #1
	strh r2, [r1, #0x2c]
	mov r1, #0x64
	str r1, [r0, #0x28]
	bx lr
// clang-format on
#endif
}

// Swerves and fires its rounds until its time is up.
NONMATCH_FUNC void SailSailerBoat_State_Wander(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    if (work->userWork != 0)
    {
        if ((worker->field_12C & SAILSAILER_STEER_FASTER) != 0)
            worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, 0x18, 0x300);
        else if ((worker->field_12C & SAILSAILER_STEER_SLOWER) != 0)
            worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, -0x18, 0x300);
        else
            worker->voyageVelocity.z = ObjSpdDownSet(worker->voyageVelocity.z, 0x18);

        if ((worker->field_12C & SAILSAILER_STEER_RIGHT) != 0)
            worker->voyageVelocity.x = ObjSpdUpSet(worker->voyageVelocity.x, 0x18, 0x300);
        else if ((worker->field_12C & SAILSAILER_STEER_LEFT) != 0)
            worker->voyageVelocity.x = ObjSpdUpSet(worker->voyageVelocity.x, -0x18, 0x300);
        else
            worker->voyageVelocity.x = ObjSpdDownSet(worker->voyageVelocity.x, 0x18);

        work->userWork--;
    }
    else
    {
        worker->voyageVelocity.x = ObjSpdDownSet(worker->voyageVelocity.x, 0x18);
        worker->voyageVelocity.z = ObjSpdDownSet(worker->voyageVelocity.z, 0x18);
    }

    SailSailerBoat_Bob(work);
    work->dir.y = worker->objectAngle + 0x8000;
    work->dir.y -= 4 * worker->voyageVelocity.x;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);
    SailSailerBoat_LimitRange(work);
    SailSailerBoat_HandleCruiserRounds(work);

    if (--worker->startEmissionColor.x > 0)
        return;

    switch (worker->objectRef->type)
    {
        case 0xE:
        case 0x11:
            SailSailerBoat_StartDropBack(work);
            break;

        case 0xF:
        case 0x10:
            SailSailerBoat_StartSlowDown(work);
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x28]
	ldr r4, [r5, #0x124]
	cmp r0, #0
	beq _0217D0F8
	add r0, r4, #0x100
	ldrh r0, [r0, #0x2c]
	tst r0, #1
	beq _0217D068
	ldr r0, [r4, #0x184]
	mov r1, #0x18
	mov r2, #0x300
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
	b _0217D094
_0217D068:
	tst r0, #2
	ldr r0, [r4, #0x184]
	beq _0217D088
	mvn r1, #0x17
	mov r2, #0x300
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
	b _0217D094
_0217D088:
	mov r1, #0x18
	bl ObjSpdDownSet
	str r0, [r4, #0x184]
_0217D094:
	add r0, r4, #0x100
	ldrh r0, [r0, #0x2c]
	tst r0, #4
	beq _0217D0BC
	ldr r0, [r4, #0x17c]
	mov r1, #0x18
	mov r2, #0x300
	bl ObjSpdUpSet
	str r0, [r4, #0x17c]
	b _0217D0E8
_0217D0BC:
	tst r0, #8
	ldr r0, [r4, #0x17c]
	beq _0217D0DC
	mvn r1, #0x17
	mov r2, #0x300
	bl ObjSpdUpSet
	str r0, [r4, #0x17c]
	b _0217D0E8
_0217D0DC:
	mov r1, #0x18
	bl ObjSpdDownSet
	str r0, [r4, #0x17c]
_0217D0E8:
	ldr r0, [r5, #0x28]
	sub r0, r0, #1
	str r0, [r5, #0x28]
	b _0217D118
_0217D0F8:
	ldr r0, [r4, #0x17c]
	mov r1, #0x18
	bl ObjSpdDownSet
	str r0, [r4, #0x17c]
	ldr r0, [r4, #0x184]
	mov r1, #0x18
	bl ObjSpdDownSet
	str r0, [r4, #0x184]
_0217D118:
	mov r0, r5
	bl SailSailerBoat_Bob
	add r0, r4, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r5
	add r1, r1, #0x8000
	strh r1, [r5, #0x32]
	ldrh r2, [r5, #0x32]
	ldr r1, [r4, #0x17c]
	sub r1, r2, r1, lsl #2
	strh r1, [r5, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	mov r0, r5
	bl SailSailerBoat_LimitRange
	mov r0, r5
	bl SailSailerBoat_HandleCruiserRounds
	ldr r0, [r4, #0x138]
	sub r0, r0, #1
	str r0, [r4, #0x138]
	cmp r0, #0
	ldmgtia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	sub r0, r0, #0xe
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	ldmia sp!, {r3, r4, r5, pc}
_0217D18C:
	b _0217D19C
	b _0217D1A8
	b _0217D1A8
	b _0217D19C
_0217D19C:
	mov r0, r5
	bl SailSailerBoat_StartDropBack
	ldmia sp!, {r3, r4, r5, pc}
_0217D1A8:
	mov r0, r5
	bl SailSailerBoat_StartSlowDown
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Picks the cruiser's rounds of shells and torpedoes and fires them.
NONMATCH_FUNC void SailSailerBoat_HandleCruiserRounds(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    if (worker->field_128 == 0)
    {
        s32 previous                  = worker->targetEmissionColor.y;
        worker->targetEmissionColor.y = mtMathRand() & 0xF;
        if (worker->targetEmissionColor.y >= 12)
            worker->targetEmissionColor.y -= 12;

        //? meant to move on to another round when the same one comes up again, it sets userWork instead
        if (worker->targetEmissionColor.y == (u16)previous)
        {
            work->userWork = (u16)previous + 1;
            if ((u16)previous == 12)
                work->userWork = 0;
        }

        if ((worker->objectRef->flags & SAILSAILER_MAPFLAG_STRONG) != 0)
        {
            switch (worker->targetEmissionColor.y)
            {
                case 3:
                    worker->targetEmissionColor.y = 0;
                    break;
                case 7:
                    worker->targetEmissionColor.y = 4;
                    break;
                case 10:
                    worker->targetEmissionColor.y = 7;
                    break;
                case 11:
                    worker->targetEmissionColor.y = 8;
                    break;
            }
        }

        worker->targetEmissionColor.z = sSailSailerCruiserRounds[worker->targetEmissionColor.y];
        worker->field_12C &= ~SAILSAILER_STEER_FIRED;
        worker->field_128 = (mtMathRand() & 0x1F) + 0x20;
        if ((worker->objectRef->flags & SAILSAILER_MAPFLAG_STRONG) != 0)
            worker->field_128 += 0x32;
        if (worker->health < worker->maxHealth >> 1)
            worker->field_128 -= worker->field_128 >> 2;
        worker->field_128 += worker->targetEmissionColor.z;

        if (work->userWork == 0 && (mtMathRand() & 3) == 0)
        {
            worker->field_12C &= ~(SAILSAILER_STEER_FASTER | SAILSAILER_STEER_SLOWER | SAILSAILER_STEER_RIGHT | SAILSAILER_STEER_LEFT);
            worker->field_12C |= (u16)(1 << (mtMathRand() & 3));
            work->userWork = (mtMathRand() & 0x1F) + 0x40;
            worker->field_128 += 8;
        }
    }

    worker->field_128--;
    if (worker->targetEmissionColor.z == 0)
        return;
    worker->targetEmissionColor.z--;

    if ((worker->objectRef->flags & SAILSAILER_MAPFLAG_PASS_LEFT) != 0)
        return;

    if ((worker->field_12C & SAILSAILER_STEER_FIRED) == 0 && work->shakeTimer == 0)
        work->shakeTimer = 0x4000;

    BOOL fire = FALSE;
    switch (worker->targetEmissionColor.y)
    {
        case 3:
            if (worker->targetEmissionColor.z == 22)
                fire = TRUE;
            // fallthrough
        case 2:
            if (worker->targetEmissionColor.z == 16)
                fire = TRUE;
            // fallthrough
        case 1:
            if (worker->targetEmissionColor.z == 10)
                fire = TRUE;
            // fallthrough
        case 0:
            if (worker->targetEmissionColor.z == 4)
            {
                fire = TRUE;
                worker->field_12C |= SAILSAILER_STEER_FIRED;
            }
            if (fire)
            {
                SailSailerBoat_FireShell(work, 0, -0x4000, -0x4000, SAILSAILER_ANGLE_NONE);
                work->shakeTimer = 0x4000;
            }
            break;

        case 7:
            if (worker->targetEmissionColor.z == 20)
                fire = TRUE;
            // fallthrough
        case 6:
            if (worker->targetEmissionColor.z == 16)
                fire = TRUE;
            // fallthrough
        case 5:
            if (worker->targetEmissionColor.z == 12)
                fire = TRUE;
            // fallthrough
        case 4:
            if (worker->targetEmissionColor.z == 4)
            {
                fire = TRUE;
                worker->field_12C |= SAILSAILER_STEER_FIRED;
            }
            if (fire)
            {
                SailSailer_FireHomingTorpedo(work, 0, -0x4000, 0);
                work->shakeTimer = 0x4000;
            }
            break;

        case 11:
            if (worker->targetEmissionColor.z == 50)
                fire = TRUE;
            // fallthrough
        case 10:
            if (worker->targetEmissionColor.z == 34)
                fire = TRUE;
            // fallthrough
        case 9:
            if (worker->targetEmissionColor.z == 18)
                fire = TRUE;
            // fallthrough
        case 8:
            if (worker->targetEmissionColor.z == 2)
            {
                fire = TRUE;
                worker->field_12C |= SAILSAILER_STEER_FIRED;
            }
            if (fire)
            {
                u16 angle = FX_Atan2Idx(-work->position.x, -work->position.z);

                VecFx32 muzzle;
                if (ObjRoopDiff16(worker->objectAngle, angle) >= 0)
                {
                    muzzle.x = 0x1000;
                    muzzle.y = 0;
                    muzzle.z = 0x2000 - (worker->targetEmissionColor.z << 9);
                }
                else
                {
                    muzzle.x = -0x1000;
                    muzzle.y = 0;
                    muzzle.z = 0x2000 - (worker->targetEmissionColor.z << 9);
                }

                MtxFx33 rotation;
                MTX_RotY33(&rotation, SinFX((s32)work->dir.y), CosFX((s32)work->dir.y));
                MTX_MultVec33(&muzzle, &rotation, &muzzle);
                VEC_Add(&muzzle, &work->position, &muzzle);

                angle = FX_Atan2Idx(-muzzle.x, -muzzle.z);
                SailTorpedo__Create(work, &muzzle, (u16)(angle + (0x200 - (worker->targetEmissionColor.z << 5))), 0x1000);
                work->shakeTimer = 0x4000;
            }
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x34
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r0, [r4, #0x128]
	cmp r0, #0
	bne _0217D3EC
	ldr r3, =_mt_math_rand
	ldr r0, [r4, #0x148]
	ldr r6, [r3, #0]
	ldr r1, =0x00196225
	ldr r2, =0x3C6EF35F
	mov r0, r0, lsl #0x10
	mla r2, r6, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	and r1, r1, #0xf
	str r2, [r3]
	str r1, [r4, #0x148]
	cmp r1, #0xc
	mov r2, r0, lsr #0x10
	subge r0, r1, #0xc
	strge r0, [r4, #0x148]
	ldr r0, [r4, #0x148]
	cmp r0, r2
	addeq r0, r2, #1
	streq r0, [r5, #0x28]
	cmpeq r2, #0xc
	moveq r0, #0
	streq r0, [r5, #0x28]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #1
	beq _0217D2B0
	ldr r0, [r4, #0x148]
	cmp r0, #0xb
	addls pc, pc, r0, lsl #2
	b _0217D2B0
_0217D254:
	b _0217D2B0
	b _0217D2B0
	b _0217D2B0
	b _0217D284
	b _0217D2B0
	b _0217D2B0
	b _0217D2B0
	b _0217D290
	b _0217D2B0
	b _0217D2B0
	b _0217D29C
	b _0217D2A8
_0217D284:
	mov r0, #0
	str r0, [r4, #0x148]
	b _0217D2B0
_0217D290:
	mov r0, #4
	str r0, [r4, #0x148]
	b _0217D2B0
_0217D29C:
	mov r0, #7
	str r0, [r4, #0x148]
	b _0217D2B0
_0217D2A8:
	mov r0, #8
	str r0, [r4, #0x148]
_0217D2B0:
	ldr r2, [r4, #0x148]
	ldr r1, =_0218C428
	add r0, r4, #0x100
	ldrb r2, [r1, r2]
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	str r2, [r4, #0x14c]
	ldrh r6, [r0, #0x2c]
	ldr r2, =0x3C6EF35F
	bic r6, r6, #0x20
	strh r6, [r0, #0x2c]
	ldr r0, [r3, #0]
	mla r1, r0, r1, r2
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #0x1f
	str r1, [r3]
	add r0, r0, #0x20
	str r0, [r4, #0x128]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #1
	ldrne r0, [r4, #0x128]
	addne r0, r0, #0x32
	strne r0, [r4, #0x128]
	ldr r1, [r4, #0x11c]
	ldr r0, [r4, #0x120]
	cmp r1, r0, asr #1
	ldrlt r0, [r4, #0x128]
	sublt r0, r0, r0, asr #2
	strlt r0, [r4, #0x128]
	ldr r1, [r4, #0x128]
	ldr r0, [r4, #0x14c]
	add r0, r1, r0
	str r0, [r4, #0x128]
	ldr r0, [r5, #0x28]
	cmp r0, #0
	bne _0217D3EC
	ldr ip, =_mt_math_rand
	ldr r2, =0x00196225
	ldr r0, [ip]
	ldr r3, =0x3C6EF35F
	mla r1, r0, r2, r3
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [ip]
	tst r0, #3
	bne _0217D3EC
	add r1, r4, #0x100
	ldrh r0, [r1, #0x2c]
	mov lr, #1
	bic r0, r0, #0xf
	strh r0, [r1, #0x2c]
	ldr r0, [ip]
	mla r6, r0, r2, r3
	mov r0, r6, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r6, [ip]
	and r0, r0, #3
	mov r0, lr, lsl r0
	ldrh lr, [r1, #0x2c]
	mov r0, r0, lsl #0x10
	orr r0, lr, r0, lsr #16
	strh r0, [r1, #0x2c]
	ldr r0, [ip]
	mla r1, r0, r2, r3
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #0x1f
	str r1, [ip]
	add r0, r0, #0x40
	str r0, [r5, #0x28]
	ldr r0, [r4, #0x128]
	add r0, r0, #8
	str r0, [r4, #0x128]
_0217D3EC:
	ldr r0, [r4, #0x128]
	sub r0, r0, #1
	str r0, [r4, #0x128]
	ldr r0, [r4, #0x14c]
	cmp r0, #0
	addeq sp, sp, #0x34
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	sub r0, r0, #1
	str r0, [r4, #0x14c]
	ldr r1, [r4, #0x164]
	mov r0, #0
	ldr r1, [r1, #0x34]
	tst r1, #2
	addne sp, sp, #0x34
	ldmneia sp!, {r3, r4, r5, r6, pc}
	add r1, r4, #0x100
	ldrh r1, [r1, #0x2c]
	tst r1, #0x20
	ldreq r1, [r5, #4]
	cmpeq r1, #0
	moveq r1, #0x4000
	streq r1, [r5, #4]
	ldr r1, [r4, #0x148]
	cmp r1, #0xb
	addls pc, pc, r1, lsl #2
	b _0217D6BC
_0217D454:
	b _0217D4A8
	b _0217D49C
	b _0217D490
	b _0217D484
	b _0217D524
	b _0217D518
	b _0217D50C
	b _0217D500
	b _0217D598
	b _0217D58C
	b _0217D580
	b _0217D574
_0217D484:
	ldr r1, [r4, #0x14c]
	cmp r1, #0x16
	moveq r0, #1
_0217D490:
	ldr r1, [r4, #0x14c]
	cmp r1, #0x10
	moveq r0, #1
_0217D49C:
	ldr r1, [r4, #0x14c]
	cmp r1, #0xa
	moveq r0, #1
_0217D4A8:
	ldr r1, [r4, #0x14c]
	cmp r1, #4
	bne _0217D4C8
	add r1, r4, #0x100
	ldrh r2, [r1, #0x2c]
	mov r0, #1
	orr r2, r2, #0x20
	strh r2, [r1, #0x2c]
_0217D4C8:
	cmp r0, #0
	addeq sp, sp, #0x34
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	mov r1, #0
	sub r2, r1, #0x4000
	ldr r4, =0x00007FFF
	mov r0, r5
	mov r3, r2
	str r4, [sp]
	bl SailSailerBoat_FireShell
	mov r0, #0x4000
	add sp, sp, #0x34
	str r0, [r5, #4]
	ldmia sp!, {r3, r4, r5, r6, pc}
_0217D500:
	ldr r1, [r4, #0x14c]
	cmp r1, #0x14
	moveq r0, #1
_0217D50C:
	ldr r1, [r4, #0x14c]
	cmp r1, #0x10
	moveq r0, #1
_0217D518:
	ldr r1, [r4, #0x14c]
	cmp r1, #0xc
	moveq r0, #1
_0217D524:
	ldr r1, [r4, #0x14c]
	cmp r1, #4
	bne _0217D544
	add r1, r4, #0x100
	ldrh r2, [r1, #0x2c]
	mov r0, #1
	orr r2, r2, #0x20
	strh r2, [r1, #0x2c]
_0217D544:
	cmp r0, #0
	addeq sp, sp, #0x34
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	mov r1, #0
	mov r0, r5
	mov r3, r1
	sub r2, r1, #0x4000
	bl SailSailer_FireHomingTorpedo
	mov r0, #0x4000
	add sp, sp, #0x34
	str r0, [r5, #4]
	ldmia sp!, {r3, r4, r5, r6, pc}
_0217D574:
	ldr r1, [r4, #0x14c]
	cmp r1, #0x32
	moveq r0, #1
_0217D580:
	ldr r1, [r4, #0x14c]
	cmp r1, #0x22
	moveq r0, #1
_0217D58C:
	ldr r1, [r4, #0x14c]
	cmp r1, #0x12
	moveq r0, #1
_0217D598:
	ldr r1, [r4, #0x14c]
	cmp r1, #2
	bne _0217D5B8
	add r1, r4, #0x100
	ldrh r2, [r1, #0x2c]
	mov r0, #1
	orr r2, r2, #0x20
	strh r2, [r1, #0x2c]
_0217D5B8:
	cmp r0, #0
	addeq sp, sp, #0x34
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	ldr r0, [r5, #0x44]
	ldr r1, [r5, #0x4c]
	rsb r0, r0, #0
	rsb r1, r1, #0
	bl FX_Atan2Idx
	add r2, r4, #0x100
	mov r1, r0
	ldrh r0, [r2, #0x6e]
	bl ObjRoopDiff16
	cmp r0, #0
	ldr r0, [r4, #0x14c]
	mov r1, #0x1000
	mov r0, r0, lsl #9
	bge _0217D618
	rsb r2, r0, #0x2000
	rsb r1, r1, #0
	mov r0, #0
	str r1, [sp, #0x28]
	str r0, [sp, #0x2c]
	str r2, [sp, #0x30]
	b _0217D62C
_0217D618:
	rsb r2, r0, #0x2000
	mov r0, #0
	str r1, [sp, #0x28]
	str r0, [sp, #0x2c]
	str r2, [sp, #0x30]
_0217D62C:
	ldrh r1, [r5, #0x32]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #4
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	add r0, sp, #0x28
	add r1, sp, #4
	mov r2, r0
	bl MTX_MultVec33
	add r0, sp, #0x28
	add r1, r5, #0x44
	mov r2, r0
	bl VEC_Add
	ldr r0, [sp, #0x28]
	ldr r1, [sp, #0x30]
	rsb r0, r0, #0
	rsb r1, r1, #0
	bl FX_Atan2Idx
	ldr r2, [r4, #0x14c]
	add r1, sp, #0x28
	mov r2, r2, lsl #5
	rsb r2, r2, #0x200
	add r0, r0, r2
	mov r0, r0, lsl #0x10
	mov r2, r0, lsr #0x10
	mov r0, r5
	mov r3, #0x1000
	bl SailTorpedo__Create
	mov r0, #0x4000
	str r0, [r5, #4]
_0217D6BC:
	add sp, sp, #0x34
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Starts a cruiser weaving ahead of the sailer.
NONMATCH_FUNC void SailSailerBoat_StartWeave(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSailerBoat_State_Weave);
    work->userWork              = 0;
    worker->startEmissionColor.z = 0xD60;
    worker->field_12C |= SAILSAILER_STEER_FASTER;
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	ldr r2, =SailSailerBoat_State_Weave
	mov r1, #0
	str r2, [r0, #0xf4]
	str r1, [r0, #0x28]
	mov r0, #0xd60
	str r0, [r3, #0x140]
	add r0, r3, #0x100
	ldrh r1, [r0, #0x2c]
	orr r1, r1, #1
	strh r1, [r0, #0x2c]
	bx lr
// clang-format on
#endif
}

// Weaves from side to side, keeping in front.
NONMATCH_FUNC void SailSailerBoat_State_Weave(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    fx32 top = 0xD60;
    if (worker->health < worker->maxHealth >> 1)
        top += 0x340;
    if (worker->targetEmissionColor.z != 0)
        top >>= 1;

    if (SailSailer_Abs(worker->startEmissionColor.z) > top)
        worker->startEmissionColor.z = ObjSpdDownSet(worker->startEmissionColor.z, 0x138);
    else if ((worker->field_12C & SAILSAILER_STEER_FASTER) != 0)
        worker->startEmissionColor.z = ObjSpdUpSet(worker->startEmissionColor.z, 0x138, top);
    else if ((worker->field_12C & SAILSAILER_STEER_SLOWER) != 0)
        worker->startEmissionColor.z = ObjSpdUpSet(worker->startEmissionColor.z, -0x138, top);
    else
        worker->startEmissionColor.z = ObjSpdDownSet(worker->startEmissionColor.z, 0x138);

    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;
    u16 steer                        = worker->field_12C;
    fx32 side                        = SailSailer_Abs(worker->voyagePosition.x);
    fx32 distance                    = worker->voyagePosition.z - voyageManager->voyagePos;

    // how much room there is before the end of the stretch it keeps to
    fx32 room;
    if ((steer & SAILSAILER_STEER_FASTER) != 0)
    {
        fx32 extra = MultiplyFX((side - 0x18000) >> 5, 0x5000);
        room       = extra + 0xA800 + 0x4000 + (extra >> 1) - distance;
    }
    if ((steer & SAILSAILER_STEER_SLOWER) != 0)
    {
        fx32 extra = MultiplyFX((side - 0x18000) >> 5, 0x5000);
        room       = distance - (-0xA800 - extra + (extra >> 1) + 0x4000);
    }

    if (room < 0x5000)
    {
        if ((steer & SAILSAILER_STEER_FASTER) != 0)
        {
            worker->field_12C &= ~SAILSAILER_STEER_FASTER;
            worker->field_12C |= SAILSAILER_STEER_SLOWER;
        }
        else if ((steer & SAILSAILER_STEER_SLOWER) != 0)
        {
            worker->field_12C |= SAILSAILER_STEER_FASTER;
            worker->field_12C &= ~SAILSAILER_STEER_SLOWER;
        }
    }
    else if ((mtMathRand() & 0x7F) == 0)
    {
        if ((worker->field_12C & SAILSAILER_STEER_FASTER) != 0)
        {
            worker->field_12C &= ~SAILSAILER_STEER_FASTER;
            worker->field_12C |= SAILSAILER_STEER_SLOWER;
        }
        else if ((worker->field_12C & SAILSAILER_STEER_SLOWER) != 0)
        {
            worker->field_12C |= SAILSAILER_STEER_FASTER;
            worker->field_12C &= ~SAILSAILER_STEER_SLOWER;
        }
    }

    if ((worker->field_12C & (SAILSAILER_STEER_RIGHT | SAILSAILER_STEER_LEFT)) != 0)
    {
        work->userWork += 0x200;
        if ((u32)work->userWork > 0x8000)
        {
            work->userWork = 0;
            worker->field_12C &= ~(SAILSAILER_STEER_RIGHT | SAILSAILER_STEER_LEFT);
        }
    }
    else if ((work->userTimer & 0x3F) == 0 && (mtMathRand() & 1) == 0)
    {
        if ((mtMathRand() & 1) != 0)
            worker->field_12C |= SAILSAILER_STEER_RIGHT;
        else
            worker->field_12C |= SAILSAILER_STEER_LEFT;
    }

    if ((worker->field_12C & SAILSAILER_STEER_RIGHT) != 0)
        worker->startEmissionColor.y = SinFX((s32)(u16)work->userWork);
    if ((worker->field_12C & SAILSAILER_STEER_LEFT) != 0)
        worker->startEmissionColor.y = -SinFX((s32)(u16)work->userWork);

    worker->voyageVelocity.z = MultiplyFX(worker->startEmissionColor.z, CosFX((s32)(u16)worker->startEmissionColor.y));
    worker->voyageVelocity.x = MultiplyFX(worker->startEmissionColor.z, SinFX((s32)(u16)worker->startEmissionColor.y));

    SailSailerBoat_Bob(work);
    work->dir.y = worker->objectAngle + 0x8000;
    work->dir.y -= worker->startEmissionColor.y;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);

    fx32 across = SailSailer_Abs(worker->voyagePosition.x);
    if (across < SAILSAILER_LATERAL_MIN)
        worker->voyagePosition.x = worker->voyagePosition.x < 0 ? -SAILSAILER_LATERAL_MIN : SAILSAILER_LATERAL_MIN;
    if (across > SAILSAILER_LATERAL_MAX)
        worker->voyagePosition.x = worker->voyagePosition.x < 0 ? -SAILSAILER_LATERAL_MAX : SAILSAILER_LATERAL_MAX;

    SailSailerBoat_HandleWeaveRounds(work);

    if (--worker->startEmissionColor.x > 0)
        return;

    SailSailerBoat_StartDropBack(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r4, r0
	ldr r5, [r4, #0x124]
	mov r2, #0xd60
	ldr r1, [r5, #0x11c]
	ldr r0, [r5, #0x120]
	cmp r1, r0, asr #1
	ldr r0, [r5, #0x14c]
	addlt r2, r2, #0x340
	cmp r0, #0
	ldr r0, [r5, #0x140]
	movne r2, r2, asr #1
	cmp r0, #0
	rsblt r1, r0, #0
	movge r1, r0
	cmp r1, r2
	ble _0217D764
	mov r1, #0x138
	bl ObjSpdDownSet
	str r0, [r5, #0x140]
	b _0217D7A8
_0217D764:
	add r1, r5, #0x100
	ldrh r1, [r1, #0x2c]
	tst r1, #1
	beq _0217D784
	mov r1, #0x138
	bl ObjSpdUpSet
	str r0, [r5, #0x140]
	b _0217D7A8
_0217D784:
	tst r1, #2
	mov r1, #0x138
	beq _0217D7A0
	rsb r1, r1, #0
	bl ObjSpdUpSet
	str r0, [r5, #0x140]
	b _0217D7A8
_0217D7A0:
	bl ObjSpdDownSet
	str r0, [r5, #0x140]
_0217D7A8:
	bl SailManager__GetWork
	ldr r2, [r0, #0x98]
	add r0, r5, #0x100
	ldrh r1, [r0, #0x2c]
	ldr r3, [r5, #0x170]
	ldr r7, [r5, #0x178]
	ldr r0, [r2, #0x44]
	cmp r3, #0
	rsblt r3, r3, #0
	ands r2, r1, #1
	sub r0, r7, r0
	beq _0217D81C
	sub r6, r3, #0x18000
	mov r7, r6, asr #5
	mov r6, #0x5000
	umull r8, lr, r7, r6
	mov ip, #0
	mla lr, r7, ip, lr
	mov r7, r7, asr #0x1f
	adds r8, r8, #0x800
	mla lr, r7, r6, lr
	adc r6, lr, #0
	mov r7, r8, lsr #0xc
	orr r7, r7, r6, lsl #20
	mov r6, r7, asr #1
	add r7, r7, #0xa800
	add r6, r6, #0x4000
	add r6, r7, r6
	sub r6, r6, r0
_0217D81C:
	ands r1, r1, #2
	beq _0217D870
	sub r3, r3, #0x18000
	mov ip, r3, asr #5
	mov r3, #0x5000
	umull r7, lr, ip, r3
	mov r6, #0
	mla lr, ip, r6, lr
	mov r6, ip, asr #0x1f
	adds r7, r7, #0x800
	mla lr, r6, r3, lr
	mov r3, #0x800
	adc r6, lr, #0
	mov r7, r7, lsr #0xc
	orr r7, r7, r6, lsl #20
	sub r3, r3, #0xb000
	mov r6, r7, asr #1
	sub ip, r3, r7
	add r3, r6, #0x4000
	add r3, ip, r3
	sub r6, r0, r3
_0217D870:
	cmp r6, #0x5000
	bge _0217D8C0
	cmp r2, #0
	beq _0217D8A0
	add r0, r5, #0x100
	ldrh r1, [r0, #0x2c]
	bic r1, r1, #1
	strh r1, [r0, #0x2c]
	ldrh r1, [r0, #0x2c]
	orr r1, r1, #2
	strh r1, [r0, #0x2c]
	b _0217D930
_0217D8A0:
	cmp r1, #0
	beq _0217D930
	add r0, r5, #0x100
	ldrh r1, [r0, #0x2c]
	orr r1, r1, #1
	bic r1, r1, #2
	strh r1, [r0, #0x2c]
	b _0217D930
_0217D8C0:
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	tst r0, #0x7f
	bne _0217D930
	add r0, r5, #0x100
	ldrh r1, [r0, #0x2c]
	tst r1, #1
	beq _0217D914
	bic r1, r1, #1
	strh r1, [r0, #0x2c]
	ldrh r1, [r0, #0x2c]
	orr r1, r1, #2
	strh r1, [r0, #0x2c]
	b _0217D930
_0217D914:
	tst r1, #2
	beq _0217D930
	orr r1, r1, #1
	strh r1, [r0, #0x2c]
	ldrh r1, [r0, #0x2c]
	bic r1, r1, #2
	strh r1, [r0, #0x2c]
_0217D930:
	add r3, r5, #0x100
	ldrh r0, [r3, #0x2c]
	tst r0, #0xc
	beq _0217D96C
	ldr r0, [r4, #0x28]
	add r0, r0, #0x200
	str r0, [r4, #0x28]
	cmp r0, #0x8000
	bls _0217D9D0
	mov r0, #0
	str r0, [r4, #0x28]
	ldrh r0, [r3, #0x2c]
	bic r0, r0, #0xc
	strh r0, [r3, #0x2c]
	b _0217D9D0
_0217D96C:
	ldr r0, [r4, #0x2c]
	tst r0, #0x3f
	bne _0217D9D0
	ldr r6, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r2, [r6, #0]
	ldr r1, =0x3C6EF35F
	mla ip, r2, r0, r1
	mov r2, ip, lsr #0x10
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	str ip, [r6]
	tst r2, #1
	bne _0217D9D0
	mla r1, ip, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r6]
	tst r0, #1
	ldrh r0, [r3, #0x2c]
	orrne r0, r0, #4
	strneh r0, [r3, #0x2c]
	orreq r0, r0, #8
	streqh r0, [r3, #0x2c]
_0217D9D0:
	add r0, r5, #0x100
	ldrh r0, [r0, #0x2c]
	tst r0, #4
	beq _0217DA08
	ldr r0, [r4, #0x28]
	ldr r1, =FX_SinCosTable_
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r0, [r1, r0]
	str r0, [r5, #0x13c]
_0217DA08:
	add r0, r5, #0x100
	ldrh r0, [r0, #0x2c]
	tst r0, #8
	beq _0217DA44
	ldr r0, [r4, #0x28]
	ldr r1, =FX_SinCosTable_
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r0, [r1, r0]
	rsb r0, r0, #0
	str r0, [r5, #0x13c]
_0217DA44:
	ldr r0, [r5, #0x13c]
	ldr r1, =FX_SinCosTable_
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r0, r0, lsl #1
	add r0, r0, #1
	mov r0, r0, lsl #1
	ldrsh r2, [r1, r0]
	ldr r3, [r5, #0x140]
	mov r0, r4
	smull r6, r2, r3, r2
	adds r3, r6, #0x800
	adc r2, r2, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r2, lsl #20
	str r3, [r5, #0x184]
	ldr r2, [r5, #0x13c]
	ldr r3, [r5, #0x140]
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	mov r2, r2, asr #4
	mov r2, r2, lsl #2
	ldrsh r1, [r1, r2]
	smull r2, r1, r3, r1
	adds r2, r2, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r5, #0x17c]
	bl SailSailerBoat_Bob
	add r0, r5, #0x100
	ldrh r1, [r0, #0x6e]
	mov r0, r4
	add r1, r1, #0x8000
	strh r1, [r4, #0x32]
	ldrh r2, [r4, #0x32]
	ldr r1, [r5, #0x13c]
	sub r1, r2, r1
	strh r1, [r4, #0x32]
	bl SailObject_ApplyRotation
	mov r0, r4
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r5, #0x170]
	cmp r0, #0
	rsblt r1, r0, #0
	movge r1, r0
	cmp r1, #0x2a000
	bge _0217DB2C
	cmp r0, #0
	mov r0, #0x2a000
	rsblt r0, r0, #0
	strlt r0, [r5, #0x170]
	strge r0, [r5, #0x170]
_0217DB2C:
	cmp r1, #0x51000
	ble _0217DB4C
	ldr r0, [r5, #0x170]
	cmp r0, #0
	mov r0, #0x51000
	rsblt r0, r0, #0
	strlt r0, [r5, #0x170]
	strge r0, [r5, #0x170]
_0217DB4C:
	mov r0, r4
	bl SailSailerBoat_HandleWeaveRounds
	ldr r0, [r5, #0x138]
	sub r0, r0, #1
	str r0, [r5, #0x138]
	cmp r0, #0
	ldmgtia sp!, {r4, r5, r6, r7, r8, pc}
	mov r0, r4
	bl SailSailerBoat_StartDropBack
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Picks the weaving cruiser's rounds of shells, missiles and torpedoes and fires them.
NONMATCH_FUNC void SailSailerBoat_HandleWeaveRounds(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailManager__GetWork();

    if (worker->field_128 == 0)
    {
        s32 previous                  = worker->targetEmissionColor.y;
        worker->targetEmissionColor.y = mtMathRand() & 0xF;
        if (worker->targetEmissionColor.y >= 14)
            worker->targetEmissionColor.y -= 14;

        //? meant to move on to another round when the same one comes up again, it sets userWork instead
        if (worker->targetEmissionColor.y == (u16)previous)
        {
            work->userWork = (u16)previous + 1;
            if ((u16)previous == 14)
                work->userWork = 0;
        }

        if ((worker->objectRef->flags & SAILSAILER_MAPFLAG_STRONG) != 0)
        {
            switch (worker->targetEmissionColor.y)
            {
                case 3:
                    worker->targetEmissionColor.y = 0;
                    break;
                case 9:
                    worker->targetEmissionColor.y = 6;
                    break;
                case 10:
                    worker->targetEmissionColor.y = 7;
                    break;
                case 12:
                    worker->targetEmissionColor.y = 11;
                    break;
            }
        }

        worker->targetEmissionColor.z = sSailSailerWeaveRounds[worker->targetEmissionColor.y];
        worker->field_12C &= ~SAILSAILER_STEER_FIRED;
        worker->field_128 = (mtMathRand() & 0x1F) + 0x2C;
        if ((worker->objectRef->flags & SAILSAILER_MAPFLAG_STRONG) != 0)
            worker->field_128 += 0x40;
        worker->field_128 += worker->targetEmissionColor.z;
    }

    worker->field_128--;
    if (worker->targetEmissionColor.z == 0)
        return;
    worker->targetEmissionColor.z--;

    if ((worker->field_12C & SAILSAILER_STEER_FIRED) == 0 && work->shakeTimer == 0)
        work->shakeTimer = 0x4000;

    BOOL fire = FALSE;
    switch (worker->targetEmissionColor.y)
    {
        case 3:
            if (worker->targetEmissionColor.z == 22)
                fire = TRUE;
            // fallthrough
        case 2:
            if (worker->targetEmissionColor.z == 16)
                fire = TRUE;
            // fallthrough
        case 1:
            if (worker->targetEmissionColor.z == 10)
                fire = TRUE;
            // fallthrough
        case 0:
            if (worker->targetEmissionColor.z == 4)
            {
                fire = TRUE;
                worker->field_12C |= SAILSAILER_STEER_FIRED;
            }
            if (fire)
            {
                SailSailerBoat_FireShell(work, 0, -0x4000, -0x4000, SAILSAILER_ANGLE_NONE);
                work->shakeTimer = 0x8000;
            }
            break;

        case 4:
            if (worker->targetEmissionColor.z != 6)
                return;
            SailSailerBoat_FireShell(work, 0, -0x4000, -0x4000, 0x4A0);
            SailSailerBoat_FireShell(work, 0, -0x4000, -0x4000, -0x4A0);
            work->shakeTimer = 0x8000;
            return;

        case 5:
            if (worker->targetEmissionColor.z != 6)
                return;
            SailSailerBoat_FireShell(work, 0, -0x4000, -0x4000, 0x380);
            SailSailerBoat_FireShell(work, 0, -0x4000, -0x4000, 0);
            SailSailerBoat_FireShell(work, 0, -0x4000, -0x4000, -0x380);
            work->shakeTimer = 0x8000;
            return;

        case 6:
            if (worker->targetEmissionColor.z != 0x1C)
                return;
            if ((mtMathRand() & 1) != 0)
            {
                SailSailer_FireMissile(work, 0, -0x4000, 0, 0x2000, 0xF);
                SailSailer_FireMissile(work, 0, -0x4000, 0, -0x2000, 0);
            }
            else
            {
                SailSailer_FireMissile(work, 0, -0x4000, 0, 0x2000, 0);
                SailSailer_FireMissile(work, 0, -0x4000, 0, -0x2000, 0xF);
            }
            work->shakeTimer = 0x8000;
            worker->field_12C |= SAILSAILER_STEER_FIRED;
            return;

        case 7:
            if (worker->targetEmissionColor.z != 0x1C)
                return;
            if ((mtMathRand() & 1) != 0)
            {
                SailSailer_FireMissile(work, 0, -0x4000, 0, 0x3000, 0);
                SailSailer_FireMissile(work, 0, -0x4000, 0, -0x3000, 0);
            }
            else
            {
                SailSailer_FireMissile(work, 0, -0x4000, 0, 0x5000, 0);
                SailSailer_FireMissile(work, 0, -0x4000, 0, -0x5000, 0);
            }
            work->shakeTimer = 0x8000;
            worker->field_12C |= SAILSAILER_STEER_FIRED;
            return;

        case 8:
            if (worker->targetEmissionColor.z != 0x3A)
                return;
            if ((mtMathRand() & 1) != 0)
            {
                SailSailer_FireMissile(work, 0, -0x4000, 0, 0x6000, 0x1E);
                SailSailer_FireMissile(work, 0, -0x4000, 0, 0x3000, 0);
                SailSailer_FireMissile(work, 0, -0x4000, 0, -0x3000, 0xF);
                SailSailer_FireMissile(work, 0, -0x4000, 0, -0x6000, 0x2D);
            }
            else
            {
                SailSailer_FireMissile(work, 0, -0x4000, 0, 0x6000, 0x1E);
                SailSailer_FireMissile(work, 0, -0x4000, 0, 0x3000, 0xF);
                SailSailer_FireMissile(work, 0, -0x4000, 0, -0x3000, 0);
                SailSailer_FireMissile(work, 0, -0x4000, 0, -0x6000, 0x2D);
            }
            work->shakeTimer = 0x8000;
            worker->field_12C |= SAILSAILER_STEER_FIRED;
            return;

        case 9:
        case 10: {
            s32 delayA = worker->targetEmissionColor.y == 10 ? 0x10 : 0;
            s32 delayB = worker->targetEmissionColor.y == 10 ? 0 : 0x10;

            if (worker->targetEmissionColor.z == 0x64)
            {
                SailSailer_FireMissile(work, 0, -0x4000, 0, 0x4000, delayA);
                SailSailer_FireMissile(work, 0, -0x4000, 0, -0x2000, delayB);
                work->shakeTimer = 0x8000;
            }
            if (worker->targetEmissionColor.z == 0x50)
            {
                SailSailer_FireMissile(work, 0, -0x4000, 0, 0x6000, delayA);
                SailSailer_FireMissile(work, 0, -0x4000, 0, -0x4000, delayB);
                work->shakeTimer = 0x8000;
            }
            if (worker->targetEmissionColor.z != 0x3C)
                return;
            SailSailer_FireMissile(work, 0, -0x4000, 0, -0x6000, delayA);
            SailSailer_FireMissile(work, 0, -0x4000, 0, 0x2000, delayB);
            work->shakeTimer = 0x8000;
            worker->field_12C |= SAILSAILER_STEER_FIRED;
            return;
        }

        case 11:
            if (worker->targetEmissionColor.z != 0x64)
                return;
            SailSailer_FireHeavyTorpedo(work, 0, -0x4000, 0);
            work->shakeTimer = 0x8000;
            worker->field_12C |= SAILSAILER_STEER_FIRED;
            return;

        case 12:
            if (worker->targetEmissionColor.z != 0x64)
                return;
            SailSailer_FireHeavyTorpedo(work, 0, -0x4000, 0x4000);
            SailSailer_FireHeavyTorpedo(work, 0, -0x4000, -0x4000);
            work->shakeTimer = 0x8000;
            worker->field_12C |= SAILSAILER_STEER_FIRED;
            return;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r7, r0
	ldr r4, [r7, #0x124]
	bl SailManager__GetWork
	ldr r0, [r4, #0x128]
	cmp r0, #0
	bne _0217DCFC
	ldr r3, =_mt_math_rand
	ldr r0, [r4, #0x148]
	ldr r5, [r3, #0]
	ldr r1, =0x00196225
	ldr r2, =0x3C6EF35F
	mov r0, r0, lsl #0x10
	mla r2, r5, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	and r1, r1, #0xf
	str r2, [r3]
	str r1, [r4, #0x148]
	cmp r1, #0xe
	mov r2, r0, lsr #0x10
	subge r0, r1, #0xe
	strge r0, [r4, #0x148]
	ldr r0, [r4, #0x148]
	cmp r0, r2
	addeq r0, r2, #1
	streq r0, [r7, #0x28]
	cmpeq r2, #0xe
	moveq r0, #0
	streq r0, [r7, #0x28]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #1
	beq _0217DC84
	ldr r0, [r4, #0x148]
	cmp r0, #0xc
	addls pc, pc, r0, lsl #2
	b _0217DC84
_0217DC24:
	b _0217DC84
	b _0217DC84
	b _0217DC84
	b _0217DC58
	b _0217DC84
	b _0217DC84
	b _0217DC84
	b _0217DC84
	b _0217DC84
	b _0217DC64
	b _0217DC70
	b _0217DC84
	b _0217DC7C
_0217DC58:
	mov r0, #0
	str r0, [r4, #0x148]
	b _0217DC84
_0217DC64:
	mov r0, #6
	str r0, [r4, #0x148]
	b _0217DC84
_0217DC70:
	mov r0, #7
	str r0, [r4, #0x148]
	b _0217DC84
_0217DC7C:
	mov r0, #0xb
	str r0, [r4, #0x148]
_0217DC84:
	ldr r2, [r4, #0x148]
	ldr r1, =_0218C434
	add r0, r4, #0x100
	ldrb r2, [r1, r2]
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	str r2, [r4, #0x14c]
	ldrh r5, [r0, #0x2c]
	ldr r2, =0x3C6EF35F
	bic r5, r5, #0x20
	strh r5, [r0, #0x2c]
	ldr r0, [r3, #0]
	mla r1, r0, r1, r2
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #0x1f
	str r1, [r3]
	add r0, r0, #0x2c
	str r0, [r4, #0x128]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #1
	ldrne r0, [r4, #0x128]
	addne r0, r0, #0x40
	strne r0, [r4, #0x128]
	ldr r1, [r4, #0x128]
	ldr r0, [r4, #0x14c]
	add r0, r1, r0
	str r0, [r4, #0x128]
_0217DCFC:
	ldr r0, [r4, #0x128]
	sub r0, r0, #1
	str r0, [r4, #0x128]
	ldr r0, [r4, #0x14c]
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	sub r0, r0, #1
	str r0, [r4, #0x14c]
	add r0, r4, #0x100
	ldrh r1, [r0, #0x2c]
	mov r0, #0
	tst r1, #0x20
	ldreq r1, [r7, #4]
	cmpeq r1, #0
	moveq r1, #0x4000
	streq r1, [r7, #4]
	ldr r1, [r4, #0x148]
	cmp r1, #0xc
	addls pc, pc, r1, lsl #2
	b _0217E3D4
_0217DD50:
	b _0217DE74
	b _0217DE68
	b _0217DE5C
	b _0217DE50
	b _0217DD84
	b _0217DDDC
	b _0217DECC
	b _0217DFB4
	b _0217E098
	b _0217E210
	b _0217E210
	b _0217E340
	b _0217E384
_0217DD84:
	ldr r0, [r4, #0x14c]
	cmp r0, #6
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r1, #0
	sub r2, r1, #0x4000
	mov r4, #0x4a0
	mov r0, r7
	mov r3, r2
	str r4, [sp]
	bl SailSailerBoat_FireShell
	mov r1, #0
	sub r2, r1, #0x4000
	rsb r4, r4, #0
	mov r0, r7
	mov r3, r2
	str r4, [sp]
	bl SailSailerBoat_FireShell
	mov r0, #0x8000
	add sp, sp, #8
	str r0, [r7, #4]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0217DDDC:
	ldr r0, [r4, #0x14c]
	cmp r0, #6
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r1, #0
	sub r2, r1, #0x4000
	mov r4, #0x380
	mov r0, r7
	mov r3, r2
	str r4, [sp]
	bl SailSailerBoat_FireShell
	mov r1, #0
	sub r2, r1, #0x4000
	mov r0, r7
	mov r3, r2
	str r1, [sp]
	bl SailSailerBoat_FireShell
	mov r1, #0
	mov r3, r4
	rsb r3, r3, #0
	sub r2, r1, #0x4000
	str r3, [sp]
	mov r0, r7
	mov r3, r2
	bl SailSailerBoat_FireShell
	mov r0, #0x8000
	add sp, sp, #8
	str r0, [r7, #4]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0217DE50:
	ldr r1, [r4, #0x14c]
	cmp r1, #0x16
	moveq r0, #1
_0217DE5C:
	ldr r1, [r4, #0x14c]
	cmp r1, #0x10
	moveq r0, #1
_0217DE68:
	ldr r1, [r4, #0x14c]
	cmp r1, #0xa
	moveq r0, #1
_0217DE74:
	ldr r1, [r4, #0x14c]
	cmp r1, #4
	bne _0217DE94
	add r1, r4, #0x100
	ldrh r2, [r1, #0x2c]
	mov r0, #1
	orr r2, r2, #0x20
	strh r2, [r1, #0x2c]
_0217DE94:
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	mov r1, #0
	sub r2, r1, #0x4000
	ldr r4, =0x00007FFF
	mov r0, r7
	mov r3, r2
	str r4, [sp]
	bl SailSailerBoat_FireShell
	mov r0, #0x8000
	add sp, sp, #8
	str r0, [r7, #4]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0217DECC:
	ldr r0, [r4, #0x14c]
	cmp r0, #0x1c
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mov r5, #0xf
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	tst r0, #1
	mov r1, #0
	beq _0217DF54
	mov r2, #0x2000
	str r2, [sp]
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	str r5, [sp, #4]
	bl SailSailer_FireMissile
	mov r1, #0
	mov r0, #0x2000
	rsb r0, r0, #0
	str r0, [sp]
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	str r1, [sp, #4]
	bl SailSailer_FireMissile
	b _0217DF94
_0217DF54:
	mov r0, #0x2000
	str r0, [sp]
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	str r1, [sp, #4]
	bl SailSailer_FireMissile
	mov r2, #0x2000
	mov r1, #0
	rsb r2, r2, #0
	str r2, [sp]
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	str r5, [sp, #4]
	bl SailSailer_FireMissile
_0217DF94:
	mov r0, #0x8000
	str r0, [r7, #4]
	add r0, r4, #0x100
	ldrh r1, [r0, #0x2c]
	add sp, sp, #8
	orr r1, r1, #0x20
	strh r1, [r0, #0x2c]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0217DFB4:
	ldr r0, [r4, #0x14c]
	cmp r0, #0x1c
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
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
	mov r1, #0
	beq _0217E038
	mov r0, #0x3000
	str r0, [sp]
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	str r1, [sp, #4]
	bl SailSailer_FireMissile
	mov r1, #0
	mov r0, #0x3000
	rsb r0, r0, #0
	str r0, [sp]
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	str r1, [sp, #4]
	bl SailSailer_FireMissile
	b _0217E078
_0217E038:
	mov r0, #0x5000
	str r0, [sp]
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	str r1, [sp, #4]
	bl SailSailer_FireMissile
	mov r1, #0
	mov r0, #0x5000
	rsb r0, r0, #0
	str r0, [sp]
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	str r1, [sp, #4]
	bl SailSailer_FireMissile
_0217E078:
	mov r0, #0x8000
	str r0, [r7, #4]
	add r0, r4, #0x100
	ldrh r1, [r0, #0x2c]
	add sp, sp, #8
	orr r1, r1, #0x20
	strh r1, [r0, #0x2c]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0217E098:
	ldr r0, [r4, #0x14c]
	cmp r0, #0x3a
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mov r5, #0x1e
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	str r1, [r2]
	mov r0, r0, lsr #0x10
	tst r0, #1
	mov r1, #0
	mov r2, #0x6000
	mov r0, r7
	beq _0217E16C
	str r2, [sp]
	mov r3, r1
	sub r2, r1, #0x4000
	str r5, [sp, #4]
	bl SailSailer_FireMissile
	mov r1, #0
	mov r0, #0x3000
	str r0, [sp]
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	str r1, [sp, #4]
	bl SailSailer_FireMissile
	mov r2, #0x3000
	rsb r2, r2, #0
	mov r1, #0
	str r2, [sp]
	mov r2, #0xf
	str r2, [sp, #4]
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	bl SailSailer_FireMissile
	mov r1, #0
	mov r0, #0x6000
	rsb r0, r0, #0
	str r0, [sp]
	mov r0, #0x2d
	str r0, [sp, #4]
	mov r0, r7
	sub r2, r1, #0x4000
	mov r3, r1
	bl SailSailer_FireMissile
	b _0217E1F0
_0217E16C:
	str r2, [sp]
	mov r3, r1
	sub r2, r1, #0x4000
	str r5, [sp, #4]
	bl SailSailer_FireMissile
	mov r1, #0
	mov r2, #0x3000
	str r2, [sp]
	mov r5, #0xf
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	str r5, [sp, #4]
	bl SailSailer_FireMissile
	mov r1, #0
	mov r0, #0x3000
	rsb r0, r0, #0
	str r0, [sp]
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	str r1, [sp, #4]
	bl SailSailer_FireMissile
	mov r1, #0
	mov r0, #0x6000
	rsb r0, r0, #0
	str r0, [sp]
	mov r0, #0x2d
	str r0, [sp, #4]
	mov r0, r7
	sub r2, r1, #0x4000
	mov r3, r1
	bl SailSailer_FireMissile
_0217E1F0:
	mov r0, #0x8000
	str r0, [r7, #4]
	add r0, r4, #0x100
	ldrh r1, [r0, #0x2c]
	add sp, sp, #8
	orr r1, r1, #0x20
	strh r1, [r0, #0x2c]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0217E210:
	mov r5, #0
	ldr r0, [r4, #0x14c]
	mov r6, r5
	cmp r1, #0xa
	moveq r5, #0x10
	movne r6, #0x10
	cmp r0, #0x64
	bne _0217E27C
	mov r1, #0
	mov r0, #0x4000
	str r0, [sp]
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	str r5, [sp, #4]
	bl SailSailer_FireMissile
	mov r1, #0
	mov r0, #0x2000
	rsb r0, r0, #0
	str r0, [sp]
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	str r6, [sp, #4]
	bl SailSailer_FireMissile
	mov r0, #0x8000
	str r0, [r7, #4]
_0217E27C:
	ldr r0, [r4, #0x14c]
	cmp r0, #0x50
	bne _0217E2CC
	mov r1, #0
	mov r0, #0x6000
	str r0, [sp]
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	str r5, [sp, #4]
	bl SailSailer_FireMissile
	mov r2, #0x4000
	mov r1, #0
	rsb r2, r2, #0
	mov r0, r7
	mov r3, r1
	stmia sp, {r2, r6}
	bl SailSailer_FireMissile
	mov r0, #0x8000
	str r0, [r7, #4]
_0217E2CC:
	ldr r0, [r4, #0x14c]
	cmp r0, #0x3c
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r0, #0x6000
	mov r1, #0
	rsb r0, r0, #0
	str r0, [sp]
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	str r5, [sp, #4]
	bl SailSailer_FireMissile
	mov r1, #0
	mov r0, #0x2000
	str r0, [sp]
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	str r6, [sp, #4]
	bl SailSailer_FireMissile
	mov r0, #0x8000
	str r0, [r7, #4]
	add r0, r4, #0x100
	ldrh r1, [r0, #0x2c]
	add sp, sp, #8
	orr r1, r1, #0x20
	strh r1, [r0, #0x2c]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0217E340:
	ldr r0, [r4, #0x14c]
	cmp r0, #0x64
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r1, #0
	mov r0, r7
	mov r3, r1
	sub r2, r1, #0x4000
	bl SailSailer_FireHeavyTorpedo
	mov r0, #0x8000
	str r0, [r7, #4]
	add r0, r4, #0x100
	ldrh r1, [r0, #0x2c]
	add sp, sp, #8
	orr r1, r1, #0x20
	strh r1, [r0, #0x2c]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0217E384:
	ldr r0, [r4, #0x14c]
	cmp r0, #0x64
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r1, #0
	mov r0, r7
	sub r2, r1, #0x4000
	mov r3, #0x4000
	bl SailSailer_FireHeavyTorpedo
	mov r1, #0
	sub r2, r1, #0x4000
	mov r0, r7
	mov r3, r2
	bl SailSailer_FireHeavyTorpedo
	mov r0, #0x8000
	str r0, [r7, #4]
	add r0, r4, #0x100
	ldrh r1, [r0, #0x2c]
	orr r1, r1, #0x20
	strh r1, [r0, #0x2c]
_0217E3D4:
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Starts a flight across the course that ends in a dive.
NONMATCH_FUNC void SailSailerBoat_StartCrossDive(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailSailerBoat_State_CrossDive);
    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_UPDATE;
    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    work->userFlag |= 1;
    work->userTimer = 0;
    SailSailerBoat_SetVoyagePos(work, 0x10000, 0x8000, 0x400);

    worker->startEmissionColor.x = worker->startEmissionColor.x >= 0x20 ? 1 : 0;
    work->dir.y                  = worker->objectAngle;
    fx32 speed                   = 0x1000;
    if (worker->voyagePosition.x < 0)
    {
        work->dir.y += 0x4000;
    }
    else
    {
        work->dir.y -= 0x4000;
        speed = -speed;
    }
    worker->voyageVelocity.x = speed;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r1, =SailSailerBoat_State_CrossDive
	mov ip, #0
	str r1, [r5, #0xf4]
	ldr r2, [r5, #0x20]
	mov r1, #0x10000
	bic r2, r2, #0x1000
	orr r2, r2, #0x20
	str r2, [r5, #0x20]
	ldr r3, [r5, #0x18]
	mov r2, #0x8000
	bic r3, r3, #2
	str r3, [r5, #0x18]
	ldr lr, [r5, #0x24]
	mov r3, #0x400
	orr lr, lr, #1
	str lr, [r5, #0x24]
	str ip, [r5, #0x2c]
	bl SailSailerBoat_SetVoyagePos
	ldr r0, [r4, #0x138]
	cmp r0, #0x20
	movge r0, #1
	movlt r0, #0
	str r0, [r4, #0x138]
	add r0, r4, #0x100
	ldrh r0, [r0, #0x6e]
	strh r0, [r5, #0x32]
	ldr r0, [r4, #0x170]
	cmp r0, #0
	ldrh r0, [r5, #0x32]
	addlt r0, r0, #0x4000
	subge r0, r0, #0x4000
	strh r0, [r5, #0x32]
	ldr r0, [r4, #0x170]
	cmp r0, #0
	mov r0, #0x1000
	rsbge r0, r0, #0
	str r0, [r4, #0x17c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Flies across and rolls over into the sea.
NONMATCH_FUNC void SailSailerBoat_State_CrossDive(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    work->dir.y = worker->objectAngle;
    if (worker->voyagePosition.x < 0)
        work->dir.y += 0x4000;
    else
        work->dir.y -= 0x4000;

    if (worker->objectRef->type == 0x13)
    {
        work->userTimer++;
        if ((s32)work->userTimer > 0x26)
        {
            worker->voyageVelocity.z = ObjSpdDownSet(worker->voyageVelocity.z, 0x80);
            work->userWork          = (u16)ObjShiftSet(work->userWork, 0, 2, 0x100, 0);
        }
        else if ((s32)work->userTimer > 0x14)
        {
            work->userWork = (u16)ObjShiftSet(work->userWork, 0x1000, 1, 0x200, 0);
            if (worker->startEmissionColor.x != 0)
                worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, 0x80, 0x2000);
            else
                worker->voyageVelocity.z = ObjSpdUpSet(worker->voyageVelocity.z, -0x80, 0x2000);
        }
    }

    work->dir.z = worker->startEmissionColor.x != 0 ? -work->userWork : work->userWork;
    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);

    if ((StageTask__GetCollider(work, 0)->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) != 0)
    {
        StageTask *bomb = EffectCreateSailBomb(&work->position);
        bomb->scale.x = bomb->scale.y = bomb->scale.z = MultiplyFX(bomb->scale.x, 0x800);
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x20]
	ldr r4, [r5, #0x124]
	bic r0, r0, #0x20
	str r0, [r5, #0x20]
	add r0, r4, #0x100
	ldrh r0, [r0, #0x6e]
	strh r0, [r5, #0x32]
	ldr r0, [r4, #0x170]
	cmp r0, #0
	ldrh r0, [r5, #0x32]
	addlt r0, r0, #0x4000
	subge r0, r0, #0x4000
	strh r0, [r5, #0x32]
	ldr r0, [r4, #0x164]
	ldrh r0, [r0, #0x30]
	cmp r0, #0x13
	bne _0217E590
	ldr r0, [r5, #0x2c]
	add r0, r0, #1
	str r0, [r5, #0x2c]
	cmp r0, #0x26
	ble _0217E530
	ldr r0, [r4, #0x184]
	mov r1, #0x80
	bl ObjSpdDownSet
	str r0, [r4, #0x184]
	mov r1, #0
	str r1, [sp]
	ldr r0, [r5, #0x28]
	mov r2, #2
	mov r3, #0x100
	bl ObjShiftSet
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [r5, #0x28]
	b _0217E590
_0217E530:
	cmp r0, #0x14
	ble _0217E590
	mov r0, #0
	str r0, [sp]
	ldr r0, [r5, #0x28]
	mov r1, #0x1000
	mov r2, #1
	mov r3, #0x200
	bl ObjShiftSet
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [r5, #0x28]
	ldr r0, [r4, #0x138]
	mov r2, #0x2000
	cmp r0, #0
	ldr r0, [r4, #0x184]
	beq _0217E584
	mov r1, #0x80
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
	b _0217E590
_0217E584:
	mvn r1, #0x7f
	bl ObjSpdUpSet
	str r0, [r4, #0x184]
_0217E590:
	ldr r0, [r4, #0x138]
	cmp r0, #0
	ldr r0, [r5, #0x28]
	rsbne r0, r0, #0
	strh r0, [r5, #0x34]
	mov r0, r5
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	mov r0, r5
	mov r1, #0
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x200
	ldmeqia sp!, {r3, r4, r5, pc}
	add r0, r5, #0x44
	bl EffectCreateSailBomb
	ldr r3, [r0, #0x38]
	mov r1, #0x800
	mov r2, r3, asr #0x1f
	mov r2, r2, lsl #0xb
	adds r4, r1, r3, lsl #11
	orr r2, r2, r3, lsr #21
	adc r1, r2, #0
	mov r2, r4, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r0, #0x38]
	str r2, [r0, #0x3c]
	str r2, [r0, #0x40]
	ldr r0, [r5, #0x18]
	orr r0, r0, #4
	str r0, [r5, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Starts a bird that only flies past.
NONMATCH_FUNC void SailSailerBoat_StartPassBy(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    SetTaskState(work, SailSailerBoat_State_PassBy);
    work->userFlag |= 1;

    if ((worker->objectRef->flags & SAILSAILER_MAPFLAG_STRONG) == 0)
    {
        worker->voyageVelocity.z = -0xE00;
        work->userTimer           = 0;
    }
    else
    {
        worker->voyagePosition.z = voyageManager->voyagePos - 0x18000;
        worker->voyageVelocity.z = 0xE00;
        work->userTimer           = 30;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r1, [r0, #0x98]
	ldr r0, =SailSailerBoat_State_PassBy
	str r0, [r5, #0xf4]
	ldr r0, [r5, #0x24]
	orr r0, r0, #1
	str r0, [r5, #0x24]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #1
	mov r0, #0xe00
	rsbeq r0, r0, #0
	streq r0, [r4, #0x184]
	moveq r0, #0
	streq r0, [r5, #0x2c]
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r1, [r1, #0x44]
	sub r1, r1, #0x18000
	str r1, [r4, #0x178]
	str r0, [r4, #0x184]
	mov r0, #0x1e
	str r0, [r5, #0x2c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Flies past, banking and climbing as the map says.
NONMATCH_FUNC void SailSailerBoat_State_PassBy(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    work->dir.y = worker->objectAngle;
    if ((worker->objectRef->flags & SAILSAILER_MAPFLAG_STRONG) != 0)
        work->dir.y += 0x8000;

    if ((s32)work->userTimer > 0x34)
    {
        if ((worker->objectRef->flags & SAILSAILER_MAPFLAG_PASS_LEFT) != 0)
            worker->voyageVelocity.x = ObjSpdUpSet(worker->voyageVelocity.x, -0x48, 0xA00);
        if ((worker->objectRef->flags & SAILSAILER_MAPFLAG_PASS_RIGHT) != 0)
            worker->voyageVelocity.x = ObjSpdUpSet(worker->voyageVelocity.x, 0x48, 0xA00);
        if ((worker->objectRef->flags & SAILSAILER_MAPFLAG_PASS_CLIMB) != 0)
            worker->voyageVelocity.y = ObjSpdUpSet(worker->voyageVelocity.y, -0x30, 0x400);

        work->dir.z = -worker->voyageVelocity.x * 2;
        work->dir.x = -worker->voyageVelocity.y * 2;
    }

    if ((s32)work->userTimer > 0x60)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;

    SailObject_ApplyRotation(work);
    SailObject_HandleVoyageVelocity(work);
    work->userTimer++;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x20]
	ldr r4, [r5, #0x124]
	bic r0, r0, #0x20
	str r0, [r5, #0x20]
	add r0, r4, #0x100
	ldrh r0, [r0, #0x6e]
	strh r0, [r5, #0x32]
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #1
	ldrneh r0, [r5, #0x32]
	addne r0, r0, #0x8000
	strneh r0, [r5, #0x32]
	ldr r0, [r5, #0x2c]
	cmp r0, #0x34
	ble _0217E754
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #2
	beq _0217E6EC
	ldr r0, [r4, #0x17c]
	mvn r1, #0x47
	mov r2, #0xa00
	bl ObjSpdUpSet
	str r0, [r4, #0x17c]
_0217E6EC:
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #4
	beq _0217E710
	ldr r0, [r4, #0x17c]
	mov r1, #0x48
	mov r2, #0xa00
	bl ObjSpdUpSet
	str r0, [r4, #0x17c]
_0217E710:
	ldr r0, [r4, #0x164]
	ldr r0, [r0, #0x34]
	tst r0, #8
	beq _0217E734
	ldr r0, [r4, #0x180]
	mvn r1, #0x2f
	mov r2, #0x400
	bl ObjSpdUpSet
	str r0, [r4, #0x180]
_0217E734:
	ldr r0, [r4, #0x17c]
	rsb r0, r0, #0
	mov r0, r0, lsl #1
	strh r0, [r5, #0x34]
	ldr r0, [r4, #0x180]
	rsb r0, r0, #0
	mov r0, r0, lsl #1
	strh r0, [r5, #0x30]
_0217E754:
	ldr r0, [r5, #0x2c]
	cmp r0, #0x60
	ldrgt r0, [r5, #0x18]
	orrgt r0, r0, #4
	strgt r0, [r5, #0x18]
	mov r0, r5
	bl SailObject_ApplyRotation
	mov r0, r5
	bl SailObject_HandleVoyageVelocity
	ldr r0, [r5, #0x2c]
	add r0, r0, #1
	str r0, [r5, #0x2c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Fires a shell from a point of the boat, with its smoke and flash.
NONMATCH_FUNC void SailSailerBoat_FireShell(StageTask *work, fx32 x, fx32 y, fx32 z, s16 spread)
{
#ifdef NON_MATCHING
    VecFx32 muzzle = { 0, 0, 0 };

    SailManager *manager = SailManager__GetWork();
    if ((manager->flags & SAILMANAGER_FLAG_200) != 0)
        return;

    muzzle.x = x;
    muzzle.y = y;
    muzzle.z = z;
    if ((FX_Atan2Idx(-work->position.x, -work->position.z) & 0x8000) == 0)
        muzzle.x = -muzzle.x;

    MtxFx33 rotation;
    MTX_RotY33(&rotation, SinFX((s32)work->dir.y), CosFX((s32)work->dir.y));
    MTX_MultVec33(&muzzle, &rotation, &muzzle);
    VEC_Add(&muzzle, &work->position, &muzzle);

    fx32 length = SailSailer_Length(work->position.x, work->position.z);

    u16 angle = FX_Atan2Idx(-muzzle.x, -muzzle.z);
    if (spread != SAILSAILER_ANGLE_NONE)
        angle += spread;
    else
        angle += 0x7FF - (mtMathRand() & 0xFFE);

    SailShell3__Create(work, &muzzle, length >> 6, angle, 0x40);

    StageTask *smoke    = EffectSailSmoke__Create(&muzzle);
    smoke->velocity.y   = -0x400;
    smoke->acceleration.y = 0x20;
    smoke->velocity.x   = MultiplyFX(CosFX((s32)(u16)-work->dir.y), 0x400);
    smoke->velocity.z   = MultiplyFX(SinFX((s32)(u16)-work->dir.y), 0x400);
    smoke->acceleration.x = -smoke->velocity.x >> 4;
    smoke->acceleration.z = -smoke->velocity.z >> 4;
    smoke->acceleration.x -= manager->velocity.x >> 8;
    smoke->acceleration.z -= manager->velocity.z >> 8;
    SailObject_SetSpriteColor(smoke, 0x739C);

    muzzle.y -= 0x3000;
    EffectSailFlash__Create(&muzzle);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0x34
	add ip, sp, #0x28
	mov r5, #0
	mov r4, r0
	mov r8, r1
	mov r7, r2
	mov r6, r3
	str r5, [ip]
	str r5, [ip, #4]
	str r5, [ip, #8]
	bl SailManager__GetWork
	mov r5, r0
	ldr r0, [r5, #0x24]
	tst r0, #0x200
	addne sp, sp, #0x34
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, pc}
	str r8, [sp, #0x28]
	str r7, [sp, #0x2c]
	str r6, [sp, #0x30]
	ldr r0, [r4, #0x44]
	ldr r1, [r4, #0x4c]
	rsb r0, r0, #0
	rsb r1, r1, #0
	bl FX_Atan2Idx
	tst r0, #0x8000
	ldreq r0, [sp, #0x28]
	ldr r3, =FX_SinCosTable_
	rsbeq r0, r0, #0
	streq r0, [sp, #0x28]
	ldrh r1, [r4, #0x32]
	add r0, sp, #4
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r6, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r6]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	add r0, sp, #0x28
	add r1, sp, #4
	mov r2, r0
	bl MTX_MultVec33
	add r0, sp, #0x28
	add r1, r4, #0x44
	mov r2, r0
	bl VEC_Add
	ldr r1, [r4, #0x44]
	ldr r2, [r4, #0x4c]
	cmp r1, #0
	rsblt r1, r1, #0
	cmp r2, #0
	rsblt r2, r2, #0
	cmp r1, r2
	ldr r3, =0x00000F5E
	ldr r6, =0x0000065D
	mov r7, #0
	ble _0217E8B0
	umull r0, lr, r1, r3
	mla lr, r1, r7, lr
	umull ip, r8, r2, r6
	mov r1, r1, asr #0x1f
	mla lr, r1, r3, lr
	adds r0, r0, #0x800
	adc r3, lr, #0
	adds r1, ip, #0x800
	mov ip, r0, lsr #0xc
	mla r8, r2, r7, r8
	mov r0, r2, asr #0x1f
	mla r8, r0, r6, r8
	adc r0, r8, #0
	mov r1, r1, lsr #0xc
	b _0217E8E8
_0217E8B0:
	umull r0, lr, r2, r3
	mla lr, r2, r7, lr
	umull ip, r8, r1, r6
	mov r2, r2, asr #0x1f
	mla lr, r2, r3, lr
	adds r0, r0, #0x800
	adc r3, lr, #0
	adds r2, ip, #0x800
	mov ip, r0, lsr #0xc
	mla r8, r1, r7, r8
	mov r0, r1, asr #0x1f
	mla r8, r0, r6, r8
	adc r0, r8, #0
	mov r1, r2, lsr #0xc
_0217E8E8:
	orr r1, r1, r0, lsl #20
	orr ip, ip, r3, lsl #20
	add r6, ip, r1
	ldr r0, [sp, #0x28]
	ldr r1, [sp, #0x30]
	rsb r0, r0, #0
	rsb r1, r1, #0
	bl FX_Atan2Idx
	ldrsh r2, [sp, #0x50]
	ldr r1, =0x00007FFF
	cmp r2, r1
	addne r0, r0, r2
	movne r0, r0, lsl #0x10
	bne _0217E954
	ldr r7, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r8, [r7, #0]
	ldr r2, =0x3C6EF35F
	ldr r3, =0x00000FFE
	mla r1, r8, r1, r2
	mov r2, r1, lsr #0x10
	mov r2, r2, lsl #0x10
	and r2, r3, r2, lsr #16
	rsb r2, r2, r3, lsr #1
	add r0, r0, r2
	mov r0, r0, lsl #0x10
	str r1, [r7]
_0217E954:
	mov r3, r0, lsr #0x10
	mov r7, #0x40
	add r1, sp, #0x28
	mov r0, r4
	mov r2, r6, asr #6
	str r7, [sp]
	bl SailShell3__Create
	add r0, sp, #0x28
	bl EffectSailSmoke__Create
	mov r1, #0x400
	rsb r1, r1, #0
	str r1, [r0, #0x9c]
	mov r1, #0x20
	str r1, [r0, #0xa8]
	ldrh r1, [r4, #0x32]
	ldr r2, =FX_SinCosTable_
	mov r6, #0x800
	rsb r1, r1, #0
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r1, r1, #1
	mov r1, r1, lsl #1
	ldrsh r7, [r2, r1]
	ldr r1, =0x0000739C
	mov r3, r7, asr #0x1f
	mov r3, r3, lsl #0xa
	adds r8, r6, r7, lsl #10
	orr r3, r3, r7, lsr #22
	adc r3, r3, #0
	mov r7, r8, lsr #0xc
	orr r7, r7, r3, lsl #20
	str r7, [r0, #0x98]
	ldrh r3, [r4, #0x32]
	rsb r3, r3, #0
	mov r3, r3, lsl #0x10
	mov r3, r3, lsr #0x10
	mov r3, r3, lsl #0x10
	mov r3, r3, lsr #0x10
	mov r3, r3, asr #4
	mov r3, r3, lsl #2
	ldrsh r3, [r2, r3]
	mov r2, r3, asr #0x1f
	mov r2, r2, lsl #0xa
	adds r4, r6, r3, lsl #10
	orr r2, r2, r3, lsr #22
	adc r2, r2, #0
	mov r3, r4, lsr #0xc
	orr r3, r3, r2, lsl #20
	str r3, [r0, #0xa0]
	ldr r2, [r0, #0x98]
	rsb r2, r2, #0
	mov r2, r2, asr #4
	str r2, [r0, #0xa4]
	ldr r2, [r0, #0xa0]
	rsb r2, r2, #0
	mov r2, r2, asr #4
	str r2, [r0, #0xac]
	ldr r3, [r0, #0xa4]
	ldr r2, [r5, #0x34]
	sub r2, r3, r2, asr #8
	str r2, [r0, #0xa4]
	ldr r3, [r0, #0xac]
	ldr r2, [r5, #0x3c]
	sub r2, r3, r2, asr #8
	str r2, [r0, #0xac]
	bl SailObject_SetSpriteColor
	ldr r1, [sp, #0x2c]
	add r0, sp, #0x28
	sub r1, r1, #0x3000
	str r1, [sp, #0x2c]
	bl EffectSailFlash__Create
	add sp, sp, #0x34
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Starts the shell's flight.
NONMATCH_FUNC void SailShell3_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailShell3_State);
#else
    // clang-format off
	ldr r1, =SailShell3_State
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Falls into the sea, or blows up on a hit.
NONMATCH_FUNC void SailShell3_State(StageTask *work)
{
#ifdef NON_MATCHING
    if (work->velocity.y > 0 && work->position.y > 0)
    {
        SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x1C, &work->position);
        StageTask *water = EffectSailWater08__Create(&work->position);
        water->scale.x = water->scale.y = water->scale.z = MultiplyFX(water->scale.x, 0x2000);
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
    }

    if ((StageTask__GetCollider(work, 0)->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) != 0)
    {
        EffectCreateSailBomb(&work->position);
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x9c]
	cmp r0, #0
	ldrgt r0, [r4, #0x48]
	cmpgt r0, #0
	ble _0217EB2C
	ldr r0, [r4, #0x138]
	add r2, r4, #0x44
	mov r1, #0x1c
	bl SailAudio__PlaySpatialSequence
	add r0, r4, #0x44
	bl EffectSailWater08__Create
	ldr r3, [r0, #0x38]
	mov r1, #0x800
	mov r2, r3, asr #0x1f
	mov r2, r2, lsl #0xd
	adds ip, r1, r3, lsl #13
	orr r2, r2, r3, lsr #19
	adc r1, r2, #0
	mov r2, ip, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r0, #0x38]
	str r2, [r0, #0x3c]
	str r2, [r0, #0x40]
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
_0217EB2C:
	mov r0, r4
	mov r1, #0
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x200
	ldmeqia sp!, {r4, pc}
	add r0, r4, #0x44
	bl EffectCreateSailBomb
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts the torpedo's run.
NONMATCH_FUNC void SailTorpedo_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    work->userFlag |= 1;
    SetTaskState(work, SailTorpedo_State);
#else
    // clang-format off
	ldr r2, [r0, #0x24]
	ldr r1, =SailTorpedo_State
	orr r2, r2, #1
	str r2, [r0, #0x24]
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Drops into the water and runs, leaving spray.
NONMATCH_FUNC void SailTorpedo_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    s16 turn = voyageManager->angleMove;
    if (turn != 0)
    {
        MtxFx33 rotation;
        MTX_RotY33(&rotation, SinFX((s32)(u16)turn), CosFX((s32)(u16)turn));
        MTX_MultVec33(&work->position, &rotation, &work->position);
        MTX_MultVec33(&work->velocity, &rotation, &work->velocity);
        work->dir.y += voyageManager->angleMove;
    }

    if ((work->moveFlag & STAGE_TASK_MOVE_FLAG_HAS_GRAVITY) != 0)
    {
        if (work->velocity.y > 0 && work->position.y > 0)
        {
            SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x2D, &work->position);
            EffectSailWater06__Create(&work->position);
            work->moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
            work->velocity.y = 0;
            work->position.y = 0;
            work->userFlag |= 0x8000;
            SailObject_SetLightColors(work, 5);
        }
    }
    else
    {
        work->userTimer++;
        if ((work->userTimer & 3) == 0)
            EffectSailWater06__Create(&work->position);
    }

    if ((StageTask__GetCollider(work, 0)->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) != 0)
    {
        SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x25, &work->position);
        EffectSailWater05__Create(&work->position);
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
    }

    SailObject_ApplyRotation(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x24
	mov r5, r0
	bl SailManager__GetWork
	ldr r4, [r0, #0x98]
	ldrsh r0, [r4, #0x38]
	cmp r0, #0
	beq _0217EC00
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
	add r0, r5, #0x44
	add r1, sp, #0
	mov r2, r0
	bl MTX_MultVec33
	add r0, r5, #0x98
	add r1, sp, #0
	mov r2, r0
	bl MTX_MultVec33
	ldrh r1, [r5, #0x32]
	ldrsh r0, [r4, #0x38]
	add r0, r1, r0
	strh r0, [r5, #0x32]
_0217EC00:
	ldr r0, [r5, #0x1c]
	tst r0, #0x80
	beq _0217EC6C
	ldr r0, [r5, #0x9c]
	cmp r0, #0
	ldrgt r0, [r5, #0x48]
	cmpgt r0, #0
	ble _0217EC88
	ldr r0, [r5, #0x138]
	add r2, r5, #0x44
	mov r1, #0x2d
	bl SailAudio__PlaySpatialSequence
	add r0, r5, #0x44
	bl EffectSailWater06__Create
	ldr r1, [r5, #0x1c]
	mov r0, #0
	bic r1, r1, #0x80
	str r1, [r5, #0x1c]
	str r0, [r5, #0x9c]
	str r0, [r5, #0x48]
	ldr r1, [r5, #0x24]
	mov r0, r5
	orr r2, r1, #0x8000
	mov r1, #5
	str r2, [r5, #0x24]
	bl SailObject_SetLightColors
	b _0217EC88
_0217EC6C:
	ldr r0, [r5, #0x2c]
	add r0, r0, #1
	str r0, [r5, #0x2c]
	tst r0, #3
	bne _0217EC88
	add r0, r5, #0x44
	bl EffectSailWater06__Create
_0217EC88:
	mov r0, r5
	mov r1, #0
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x200
	beq _0217ECC4
	ldr r0, [r5, #0x138]
	add r2, r5, #0x44
	mov r1, #0x25
	bl SailAudio__PlaySpatialSequence
	add r0, r5, #0x44
	bl EffectSailWater05__Create
	ldr r0, [r5, #0x18]
	orr r0, r0, #4
	str r0, [r5, #0x18]
_0217ECC4:
	mov r0, r5
	bl SailObject_ApplyRotation
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Launches a homing torpedo from a point of the boat, a little off its aim.
NONMATCH_FUNC void SailSailer_FireHomingTorpedo(StageTask *work, fx32 x, fx32 y, fx32 z)
{
#ifdef NON_MATCHING
    VecFx32 muzzle = { 0, 0, 0 };

    SailManager__GetWork();

    muzzle.x = x;
    muzzle.y = y;
    muzzle.z = z;
    if ((FX_Atan2Idx(-work->position.x, -work->position.z) & 0x8000) == 0)
        muzzle.x = -muzzle.x;

    MtxFx33 rotation;
    MTX_RotY33(&rotation, SinFX((s32)work->dir.y), CosFX((s32)work->dir.y));
    MTX_MultVec33(&muzzle, &rotation, &muzzle);
    VEC_Add(&muzzle, &work->position, &muzzle);

    u16 jitterX = mtMathRand();
    u16 jitterZ = mtMathRand();

    VecFx32 target = muzzle;
    muzzle.y += 0x1000;
    muzzle.x += 0xFFF - (jitterX & 0x1FFE);
    muzzle.z += 0xFFF - (jitterZ & 0x1FFE);
    if (muzzle.x == target.x)
        muzzle.x++;
    if (muzzle.z == target.z)
        muzzle.z++;

    SailTorpedo2__Create(work, &muzzle, &target, 0x2000);
    muzzle.y -= 0x1000;
    EffectSailFlash__Create(&muzzle);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0x3c
	add r5, sp, #0x30
	mov r4, #0
	mov r8, r1
	mov r7, r2
	mov r6, r3
	str r4, [r5]
	str r4, [r5, #4]
	str r4, [r5, #8]
	mov r4, r0
	bl SailManager__GetWork
	str r8, [sp, #0x30]
	str r7, [sp, #0x34]
	str r6, [sp, #0x38]
	ldr r0, [r4, #0x44]
	ldr r1, [r4, #0x4c]
	rsb r0, r0, #0
	rsb r1, r1, #0
	bl FX_Atan2Idx
	tst r0, #0x8000
	ldreq r0, [sp, #0x30]
	ldr r3, =FX_SinCosTable_
	rsbeq r0, r0, #0
	streq r0, [sp, #0x30]
	ldrh r1, [r4, #0x32]
	add r0, sp, #0
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r5, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r5]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	add r0, sp, #0x30
	add r1, sp, #0
	mov r2, r0
	bl MTX_MultVec33
	add r0, sp, #0x30
	add r1, r4, #0x44
	mov r2, r0
	bl VEC_Add
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr ip, [r3]
	ldr r2, =0x3C6EF35F
	add r0, sp, #0x30
	mla lr, ip, r1, r2
	mla r1, lr, r1, r2
	str r1, [r3]
	mov r2, lr, lsr #0x10
	ldr ip, [sp, #0x34]
	mov r1, r1, lsr #0x10
	add lr, ip, #0x1000
	add r5, sp, #0x24
	mov r3, r2, lsl #0x10
	mov ip, r1, lsl #0x10
	ldmia r0, {r0, r1, r2}
	stmia r5, {r0, r1, r2}
	ldr r0, =0x00001FFE
	str lr, [sp, #0x34]
	and r1, r0, r3, lsr #16
	and r2, r0, ip, lsr #16
	rsb r1, r1, r0, lsr #1
	ldr r3, [sp, #0x30]
	rsb r0, r2, r0, lsr #1
	add r3, r3, r1
	ldr r2, [sp, #0x38]
	ldr r1, [sp, #0x24]
	add r0, r2, r0
	cmp r3, r1
	str r0, [sp, #0x38]
	str r3, [sp, #0x30]
	addeq r0, r3, #1
	streq r0, [sp, #0x30]
	ldr r1, [sp, #0x38]
	ldr r0, [sp, #0x2c]
	add r2, sp, #0x24
	cmp r1, r0
	addeq r0, r1, #1
	streq r0, [sp, #0x38]
	add r1, sp, #0x30
	mov r0, r4
	mov r3, #0x2000
	bl SailTorpedo2__Create
	ldr r1, [sp, #0x34]
	add r0, sp, #0x30
	sub r1, r1, #0x1000
	str r1, [sp, #0x34]
	bl EffectSailFlash__Create
	add sp, sp, #0x3c
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Starts the homing torpedo.
NONMATCH_FUNC void SailTorpedo2_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailTorpedo2_State);
    worker->startEmissionColor.x = (u32)work->userWork >> 4;
#else
    // clang-format off
	ldr r2, [r0, #0x124]
	ldr r1, =SailTorpedo2_State
	str r1, [r0, #0xf4]
	ldr r0, [r0, #0x28]
	mov r0, r0, lsr #4
	str r0, [r2, #0x138]
	bx lr
// clang-format on
#endif
}

// Turns after the sailer until it is close, then runs on.
NONMATCH_FUNC void SailTorpedo2_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SailManager__GetWork();
    OBS_ACTION3D_NN_WORK *obj3d = work->obj_3d;
    SailManager *manager        = SailManager__GetWork();

    VecFx32 aim;
    fx32 accel;
    fx32 top;
    s32 delay;
    s32 life;

    switch (SailManager__GetShipType())
    {
        case SHIP_JET: {
            worker->field_12C &= ~SAILSAILER_TORPEDO_ARRIVED;
            aim = worker->player->position;
            VEC_Add(&aim, SailVoyageManager__GetVoyageVelocity(), &aim);

            delay = (s16)(4 - (manager->rivalRaceID >> 1));
            accel = manager->rivalRaceID * 0x20 + 0x140;
            top   = manager->rivalRaceID * 0x20 + 0x80;
            life  = 0x60;

            fx32 length = SailSailer_Length(worker->player->position.x - work->position.x, worker->player->position.z - work->position.z);
            if (length < 0x6800 - manager->rivalRaceID * 0x600)
                worker->field_12C |= SAILSAILER_TORPEDO_LOCKED;
        }
        break;

        case SHIP_HOVER: {
            accel = 0x80;
            top   = 0x80;
            worker->field_12C &= ~SAILSAILER_TORPEDO_ARRIVED;
            life  = 0xB4;
            delay = 10;
            aim   = worker->player->position;

            fx32 length = SailSailer_Length(worker->player->position.x - work->position.x, worker->player->position.z - work->position.z);
            if (length < 0x6000)
                worker->field_12C |= SAILSAILER_TORPEDO_LOCKED;
        }
        break;

        case SHIP_BOAT:
            life  = 0;
            aim.x = 0;
            aim.y = -0x4000;
            aim.z = 0;
            top   = 0x80;
            accel = 0x18;
            delay = 0x10;
            break;
    }

    VecFx32 *start  = (VecFx32 *)&worker->startEmissionColor.y;
    VecFx32 *launch = (VecFx32 *)&worker->targetEmissionColor.y;

    if ((worker->field_12C & SAILSAILER_TORPEDO_LOCKED) == 0)
    {
        worker->camPos.x = ObjAlphaSet(aim.x, launch->x, (u16)work->userTimer);
        worker->camPos.y = ObjAlphaSet(aim.y, launch->y, (u16)work->userTimer);
        worker->camPos.z = ObjAlphaSet(aim.z, launch->z, (u16)work->userTimer);

        VecFx32 from = *start;
        SailObject_LookAt(work, &from, &worker->camPos);
    }

    worker->field_128++;
    if (worker->field_128 > delay)
        work->userTimer = ObjSpdUpSet(work->userTimer, accel, 0x1000);

    if (life != 0 && worker->field_128 == life)
    {
        EffectCreateSailBomb(&work->position);
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
    }

    worker->startEmissionColor.x = ObjSpdUpSet(worker->startEmissionColor.x, top, work->userWork);
    work->velocity.x             = 0;
    work->velocity.y             = 0;
    work->velocity.z             = worker->startEmissionColor.x;
    MTX_MultVec33(&work->velocity, &obj3d->ani.work.rotation, &work->velocity);
    work->velocity.y = -work->velocity.y;

    if ((worker->field_12C & SAILSAILER_TORPEDO_ARRIVED) == 0)
    {
        if (SailManager__GetShipType() == SHIP_BOAT)
        {
            launch->x += work->velocity.x;
            launch->y += work->velocity.y;
            launch->z += work->velocity.z;
        }
        start->x += work->velocity.x;
        start->y += work->velocity.y;
        start->z += work->velocity.z;

        if ((work->userFlag & 1) == 0)
        {
            VecFx32 *voyage = SailVoyageManager__GetVoyageVelocity();
            launch->x -= voyage->x;
            launch->y -= voyage->y;
            launch->z -= voyage->z;
            start->x -= voyage->x;
            start->y -= voyage->y;
            start->z -= voyage->z;
        }

        if (SailSailer_Abs(start->x) < 0x8000 && SailSailer_Abs(start->z) < 0x8000)
            worker->field_12C |= SAILSAILER_TORPEDO_ARRIVED;
    }

    if ((StageTask__GetCollider(work, 0)->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) != 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0xc
	mov r9, r0
	ldr r4, [r9, #0x124]
	bl SailManager__GetWork
	ldr r11, [r9, #0x12c]
	bl SailManager__GetWork
	mov r10, r0
	bl SailManager__GetShipType
	cmp r0, #0
	beq _0217EEC0
	cmp r0, #1
	beq _0217F150
	cmp r0, #2
	beq _0217F024
	b _0217F170
_0217EEC0:
	add r0, r4, #0x100
	ldrh r1, [r0, #0x2c]
	bic r1, r1, #1
	strh r1, [r0, #0x2c]
	ldr r0, [r4, #0x15c]
	ldr r2, [r0, #0x4c]
	ldr r1, [r0, #0x48]
	ldr r0, [r0, #0x44]
	str r0, [sp]
	str r1, [sp, #4]
	str r2, [sp, #8]
	bl SailVoyageManager__GetVoyageVelocity
	mov r1, r0
	add r0, sp, #0
	mov r2, r0
	bl VEC_Add
	ldrh r1, [r10, #0x10]
	ldr r5, [r4, #0x15c]
	ldr r3, [r9, #0x4c]
	mov r2, r1, asr #1
	rsb r2, r2, #4
	ldr r6, [r5, #0x4c]
	mov r2, r2, lsl #0x10
	ldr r10, [r5, #0x44]
	mov r0, r1, lsl #5
	sub r3, r6, r3
	ldr r8, [r9, #0x44]
	mov r7, r2, asr #0x10
	subs r2, r10, r8
	rsbmi r2, r2, #0
	cmp r3, #0
	rsblt r3, r3, #0
	add r5, r0, #0x140
	add r6, r0, #0x80
	mov r8, #0x60
	cmp r2, r3
	ldr r0, =0x00000F5E
	mov ip, #0
	ble _0217EFA8
	umull r0, lr, r2, r0
	mla lr, r2, ip, lr
	mov r10, r2, asr #0x1f
	ldr r2, =0x00000F5E
	adds r0, r0, #0x800
	mla lr, r10, r2, lr
	mov r0, r0, lsr #0xc
	adc r2, lr, #0
	orr r0, r0, r2, lsl #20
	ldr r2, =0x0000065D
	mov r10, r3, asr #0x1f
	umull lr, ip, r3, r2
	mov r2, #0
	mla ip, r3, r2, ip
	ldr r2, =0x0000065D
	adds r3, lr, #0x800
	mla ip, r10, r2, ip
	adc r2, ip, #0
	b _0217EFF0
_0217EFA8:
	umull r0, lr, r3, r0
	mla lr, r3, ip, lr
	mov r10, r3, asr #0x1f
	ldr r3, =0x00000F5E
	adds r0, r0, #0x800
	mla lr, r10, r3, lr
	mov r0, r0, lsr #0xc
	adc r3, lr, #0
	orr r0, r0, r3, lsl #20
	ldr r3, =0x0000065D
	mov ip, r2, asr #0x1f
	umull r10, lr, r2, r3
	mov r3, #0
	mla lr, r2, r3, lr
	ldr r2, =0x0000065D
	adds r3, r10, #0x800
	mla lr, ip, r2, lr
	adc r2, lr, #0
_0217EFF0:
	mov r3, r3, lsr #0xc
	orr r3, r3, r2, lsl #20
	add r2, r0, r3
	mov r0, #0x600
	mul r0, r1, r0
	rsb r0, r0, #0x6800
	cmp r0, r2
	ble _0217F170
	add r0, r4, #0x100
	ldrh r1, [r0, #0x2c]
	orr r1, r1, #2
	strh r1, [r0, #0x2c]
	b _0217F170
_0217F024:
	add r0, r4, #0x100
	ldrh r1, [r0, #0x2c]
	mov r5, #0x80
	mov r6, r5
	bic r1, r1, #1
	strh r1, [r0, #0x2c]
	ldr r0, [r4, #0x15c]
	mov r8, #0xb4
	ldr r2, [r0, #0x4c]
	ldr r1, [r0, #0x48]
	ldr r0, [r0, #0x44]
	mov r7, #0xa
	str r1, [sp, #4]
	str r2, [sp, #8]
	str r0, [sp]
	ldr r0, [r4, #0x15c]
	ldr r1, [r9, #0x4c]
	ldr r3, [r0, #0x4c]
	ldr r2, [r0, #0x44]
	ldr r0, [r9, #0x44]
	sub r1, r3, r1
	subs r2, r2, r0
	rsbmi r2, r2, #0
	cmp r1, #0
	rsblt r1, r1, #0
	cmp r2, r1
	ldr lr, =0x0000065D
	ldr r0, =0x00000F5E
	ble _0217F0E8
	mov r3, #0
	umull r0, ip, r2, r0
	mla ip, r2, r3, ip
	mov r10, r2, asr #0x1f
	ldr r2, =0x00000F5E
	adds r0, r0, #0x800
	mla ip, r10, r2, ip
	adc r2, ip, #0
	umull ip, r10, r1, lr
	mov r0, r0, lsr #0xc
	orr r0, r0, r2, lsl #20
	mla r10, r1, r3, r10
	mov r2, r1, asr #0x1f
	mla r10, r2, lr, r10
	adds r2, ip, #0x800
	adc r1, r10, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	add r0, r0, r2
	b _0217F134
_0217F0E8:
	umull r3, r10, r1, r0
	mov r0, #0
	adds r3, r3, #0x800
	mov ip, r3, lsr #0xc
	mla r10, r1, r0, r10
	mov r3, r1, asr #0x1f
	ldr r1, =0x00000F5E
	mla r10, r3, r1, r10
	adc r1, r10, #0
	umull r10, r3, r2, lr
	orr ip, ip, r1, lsl #20
	mla r3, r2, r0, r3
	mov r1, r2, asr #0x1f
	mla r3, r1, lr, r3
	adds r1, r10, #0x800
	adc r0, r3, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r0, ip, r1
_0217F134:
	cmp r0, #0x6000
	bge _0217F170
	add r0, r4, #0x100
	ldrh r1, [r0, #0x2c]
	orr r1, r1, #2
	strh r1, [r0, #0x2c]
	b _0217F170
_0217F150:
	mov r8, #0
	sub r0, r8, #0x4000
	str r8, [sp]
	str r0, [sp, #4]
	str r8, [sp, #8]
	mov r6, #0x80
	mov r5, #0x18
	mov r7, #0x10
_0217F170:
	add r0, r4, #0x100
	ldrh r0, [r0, #0x2c]
	tst r0, #2
	bne _0217F1FC
	ldr r1, [r9, #0x2c]
	ldr r0, [sp]
	mov r2, r1, lsl #0x10
	ldr r1, [r4, #0x148]
	mov r2, r2, lsr #0x10
	bl ObjAlphaSet
	str r0, [r4, #0x10]
	ldr r1, [r9, #0x2c]
	ldr r0, [sp, #4]
	mov r2, r1, lsl #0x10
	ldr r1, [r4, #0x14c]
	mov r2, r2, lsr #0x10
	bl ObjAlphaSet
	str r0, [r4, #0x14]
	ldr r1, [r9, #0x2c]
	ldr r0, [sp, #8]
	mov r1, r1, lsl #0x10
	mov r2, r1, lsr #0x10
	ldr r1, [r4, #0x150]
	bl ObjAlphaSet
	str r0, [r4, #0x18]
	ldr r3, [r4, #0x144]
	ldr r2, [r4, #0x140]
	ldr r1, [r4, #0x13c]
	mov r0, r9
	str r1, [sp]
	str r2, [sp, #4]
	add r1, sp, #0
	add r2, r4, #0x10
	str r3, [sp, #8]
	bl SailObject_LookAt
_0217F1FC:
	ldr r0, [r4, #0x128]
	add r0, r0, #1
	str r0, [r4, #0x128]
	cmp r0, r7
	ble _0217F224
	ldr r0, [r9, #0x2c]
	mov r1, r5
	mov r2, #0x1000
	bl ObjSpdUpSet
	str r0, [r9, #0x2c]
_0217F224:
	cmp r8, #0
	beq _0217F24C
	ldr r0, [r4, #0x128]
	cmp r0, r8
	bne _0217F24C
	add r0, r9, #0x44
	bl EffectCreateSailBomb
	ldr r0, [r9, #0x18]
	orr r0, r0, #4
	str r0, [r9, #0x18]
_0217F24C:
	ldr r0, [r4, #0x138]
	ldr r2, [r9, #0x28]
	mov r1, r6
	bl ObjSpdUpSet
	str r0, [r4, #0x138]
	mov r1, #0
	str r1, [r9, #0x98]
	str r1, [r9, #0x9c]
	str r0, [r9, #0xa0]
	add r0, r9, #0x98
	add r1, r11, #0x24
	mov r2, r0
	bl MTX_MultVec33
	ldr r1, [r9, #0x9c]
	add r0, r4, #0x100
	rsb r1, r1, #0
	str r1, [r9, #0x9c]
	ldrh r0, [r0, #0x2c]
	tst r0, #1
	bne _0217F3B0
	bl SailManager__GetShipType
	cmp r0, #1
	bne _0217F2D8
	ldr r1, [r4, #0x148]
	ldr r0, [r9, #0x98]
	add r0, r1, r0
	str r0, [r4, #0x148]
	ldr r1, [r4, #0x14c]
	ldr r0, [r9, #0x9c]
	add r0, r1, r0
	str r0, [r4, #0x14c]
	ldr r1, [r4, #0x150]
	ldr r0, [r9, #0xa0]
	add r0, r1, r0
	str r0, [r4, #0x150]
_0217F2D8:
	ldr r1, [r4, #0x13c]
	ldr r0, [r9, #0x98]
	add r0, r1, r0
	str r0, [r4, #0x13c]
	ldr r1, [r4, #0x140]
	ldr r0, [r9, #0x9c]
	add r0, r1, r0
	str r0, [r4, #0x140]
	ldr r1, [r4, #0x144]
	ldr r0, [r9, #0xa0]
	add r0, r1, r0
	str r0, [r4, #0x144]
	ldr r0, [r9, #0x24]
	tst r0, #1
	bne _0217F378
	bl SailVoyageManager__GetVoyageVelocity
	ldr r2, [r4, #0x148]
	ldr r1, [r0, #0]
	sub r1, r2, r1
	str r1, [r4, #0x148]
	ldr r2, [r4, #0x14c]
	ldr r1, [r0, #4]
	sub r1, r2, r1
	str r1, [r4, #0x14c]
	ldr r2, [r4, #0x150]
	ldr r1, [r0, #8]
	sub r1, r2, r1
	str r1, [r4, #0x150]
	ldr r2, [r4, #0x13c]
	ldr r1, [r0, #0]
	sub r1, r2, r1
	str r1, [r4, #0x13c]
	ldr r2, [r4, #0x140]
	ldr r1, [r0, #4]
	sub r1, r2, r1
	str r1, [r4, #0x140]
	ldr r1, [r4, #0x144]
	ldr r0, [r0, #8]
	sub r0, r1, r0
	str r0, [r4, #0x144]
_0217F378:
	ldr r0, [r4, #0x13c]
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r0, #0x8000
	bge _0217F3B0
	ldr r0, [r4, #0x144]
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r0, #0x8000
	bge _0217F3B0
	add r0, r4, #0x100
	ldrh r1, [r0, #0x2c]
	orr r1, r1, #1
	strh r1, [r0, #0x2c]
_0217F3B0:
	mov r0, r9
	mov r1, #0
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x200
	ldrne r0, [r9, #0x18]
	orrne r0, r0, #4
	strne r0, [r9, #0x18]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Fires a missile from a point of the boat, with its flash.
NONMATCH_FUNC void SailSailer_FireMissile(StageTask *work, fx32 x, fx32 y, fx32 z, fx32 offset, s32 delay)
{
#ifdef NON_MATCHING
    VecFx32 muzzle = { 0, 0, 0 };

    SailManager__GetWork();

    muzzle.x = x;
    muzzle.y = y;
    muzzle.z = z;
    if ((FX_Atan2Idx(-work->position.x, -work->position.z) & 0x8000) == 0)
        muzzle.x = -muzzle.x;

    MtxFx33 rotation;
    MTX_RotY33(&rotation, SinFX((s32)work->dir.y), CosFX((s32)work->dir.y));
    MTX_MultVec33(&muzzle, &rotation, &muzzle);
    VEC_Add(&muzzle, &work->position, &muzzle);

    muzzle.y -= 0x2000;
    SailMissile__Create(work, &muzzle, offset, delay);
    EffectSailFlash__Create(&muzzle);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x30
	add ip, sp, #0x24
	mov r4, #0
	mov r7, r1
	mov r6, r2
	mov r5, r3
	str r4, [ip]
	str r4, [ip, #4]
	str r4, [ip, #8]
	mov r4, r0
	bl SailManager__GetWork
	str r7, [sp, #0x24]
	str r6, [sp, #0x28]
	str r5, [sp, #0x2c]
	ldr r0, [r4, #0x44]
	ldr r1, [r4, #0x4c]
	rsb r0, r0, #0
	rsb r1, r1, #0
	bl FX_Atan2Idx
	tst r0, #0x8000
	ldreq r0, [sp, #0x24]
	ldr r3, =FX_SinCosTable_
	rsbeq r0, r0, #0
	streq r0, [sp, #0x24]
	ldrh r1, [r4, #0x32]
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
	add r0, sp, #0x24
	add r1, r4, #0x44
	mov r2, r0
	bl VEC_Add
	ldr r1, [sp, #0x28]
	ldr r2, [sp, #0x48]
	sub r1, r1, #0x2000
	str r1, [sp, #0x28]
	ldr r3, [sp, #0x4c]
	mov r0, r4
	add r1, sp, #0x24
	bl SailMissile__Create
	add r0, sp, #0x24
	bl EffectSailFlash__Create
	add sp, sp, #0x30
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Starts the missile's climb.
NONMATCH_FUNC void SailMissile_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailMissile_State_Climb);
    work->userTimer   = 0;
    work->velocity.y = -0x1200;
    work->dir.x      = 0xC000;
    SailObject_ApplyRotation(work);
#else
    // clang-format off
	ldr r2, =SailMissile_State_Climb
	mov r1, #0
	str r2, [r0, #0xf4]
	str r1, [r0, #0x2c]
	sub r1, r1, #0x1200
	str r1, [r0, #0x9c]
	mov r1, #0xc000
	ldr ip, =SailObject_ApplyRotation
	strh r1, [r0, #0x30]
	bx ip
// clang-format on
#endif
}

// Goes straight up, then turns to dive.
NONMATCH_FUNC void SailMissile_State_Climb(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer++;
    if ((s32)work->userTimer > 10)
        work->velocity.y = 0;
    else
        work->velocity.y = ObjSpdUpSet(work->velocity.y, -0x200, 0x2000);

    if (work->userTimer > (u32)(work->userWork + 0x28))
        SailMissile_StartDive(work);

    if ((StageTask__GetCollider(work, 0)->flag & OBS_RECT_WORK_FLAG_SYS_WILL_DEF_THIS_FRAME) != 0)
        SailMissile_StartReturn(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	str r0, [r4, #0x2c]
	cmp r0, #0xa
	movgt r0, #0
	bgt _0217F524
	mov r1, #0x200
	ldr r0, [r4, #0x9c]
	rsb r1, r1, #0
	mov r2, #0x2000
	bl ObjSpdUpSet
_0217F524:
	str r0, [r4, #0x9c]
	ldr r0, [r4, #0x28]
	ldr r1, [r4, #0x2c]
	add r0, r0, #0x28
	cmp r1, r0
	bls _0217F544
	mov r0, r4
	bl SailMissile_StartDive
_0217F544:
	mov r0, r4
	mov r1, #0
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x100
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl SailMissile_StartReturn
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts falling from the sky in front of the sailer.
NONMATCH_FUNC void SailMissile_StartDive(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    SetTaskState(work, SailMissile_State_Dive);
    work->userTimer   = 0;
    work->velocity.y = 0x500;
    if ((worker->field_12C & SAILSAILER_STEER_RIGHT) != 0)
        work->velocity.y = 0x380;
    work->dir.x = 0x4000;
    SailObject_ApplyRotation(work);

    work->position.x = 0;
    work->position.y = -0x18000;
    work->position.z = 0;
    work->position.x += 0x3FF - (mtMathRand() & 0x7FE);
    work->position.z += 0x3FF - (mtMathRand() & 0x7FE);

    VecFx32 ahead = { 0, 0, worker->startEmissionColor.x };

    MtxFx33 rotation;
    MTX_RotY33(&rotation, SinFX((s32)voyageManager->angle), CosFX((s32)voyageManager->angle));
    MTX_MultVec33(&ahead, &rotation, &ahead);
    VEC_Add(&ahead, &work->position, &work->position);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x30
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	ldr r5, [r0, #0x98]
	ldr r1, =SailMissile_State_Dive
	mov r0, #0
	str r1, [r6, #0xf4]
	str r0, [r6, #0x2c]
	mov r0, #0x500
	str r0, [r6, #0x9c]
	add r0, r4, #0x100
	ldrh r0, [r0, #0x2c]
	mov r1, #0x4000
	tst r0, #4
	movne r0, #0x380
	strne r0, [r6, #0x9c]
	mov r0, r6
	strh r1, [r6, #0x30]
	bl SailObject_ApplyRotation
	mov r1, #0
	str r1, [r6, #0x44]
	sub r0, r1, #0x18000
	str r0, [r6, #0x48]
	ldr r7, =_mt_math_rand
	str r1, [r6, #0x4c]
	ldr r0, [r7, #0]
	ldr r3, =0x00196225
	ldr ip, =0x3C6EF35F
	ldr lr, =0x000007FE
	mla r2, r0, r3, ip
	mov r0, r2, lsr #0x10
	mov r0, r0, lsl #0x10
	str r2, [r7]
	and r0, lr, r0, lsr #16
	ldr r2, [r6, #0x44]
	rsb r0, r0, lr, lsr #1
	add r0, r2, r0
	str r0, [r6, #0x44]
	ldr r0, [r7, #0]
	ldr r2, =FX_SinCosTable_
	mla r3, r0, r3, ip
	mov r0, r3, lsr #0x10
	mov r0, r0, lsl #0x10
	str r3, [r7]
	and r0, lr, r0, lsr #16
	ldr r3, [r6, #0x4c]
	rsb r0, r0, lr, lsr #1
	add r0, r3, r0
	str r0, [r6, #0x4c]
	ldr r3, [r4, #0x138]
	add r0, sp, #0xc
	str r3, [sp, #8]
	str r1, [sp]
	str r1, [sp, #4]
	ldrh r1, [r5, #0x34]
	mov r1, r1, asr #4
	mov r3, r1, lsl #1
	add r1, r3, #1
	mov r4, r3, lsl #1
	mov r3, r1, lsl #1
	ldrsh r1, [r2, r4]
	ldrsh r2, [r2, r3]
	bl MTX_RotY33_
	add r0, sp, #0
	add r1, sp, #0xc
	mov r2, r0
	bl MTX_MultVec33
	add r1, r6, #0x44
	add r0, sp, #0
	mov r2, r1
	bl VEC_Add
	add sp, sp, #0x30
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Falls until it lands or is hit.
NONMATCH_FUNC void SailMissile_State_Dive(StageTask *work)
{
#ifdef NON_MATCHING
    OBS_RECT_WORK *collider = StageTask__GetCollider(work, 0);
    if ((collider->flag & OBS_RECT_WORK_FLAG_SYS_WILL_DEF_THIS_FRAME) != 0)
    {
        SailMissile_StartReturn(work);
        return;
    }

    if ((collider->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) != 0)
    {
        SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x28, &work->position);
        EffectCreateSailBomb(&work->position);
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
    }

    work->userTimer++;
    if ((s32)work->userTimer > 0x50)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0
	mov r4, r0
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x100
	beq _0217F6D4
	mov r0, r4
	bl SailMissile_StartReturn
	ldmia sp!, {r4, pc}
_0217F6D4:
	tst r0, #0x200
	beq _0217F700
	ldr r0, [r4, #0x138]
	add r2, r4, #0x44
	mov r1, #0x28
	bl SailAudio__PlaySpatialSequence
	add r0, r4, #0x44
	bl EffectCreateSailBomb
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
_0217F700:
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	str r0, [r4, #0x2c]
	cmp r0, #0x50
	ldrgt r0, [r4, #0x18]
	orrgt r0, r0, #4
	strgt r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Sends a missile the sailer struck back where it came from.
NONMATCH_FUNC void SailMissile_StartReturn(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    SailPlayer *player = GetStageTaskWorker(worker->player, SailPlayer);

    SetTaskState(work, SailMissile_State_Return);
    work->shakeTimer   = 0x4000;
    work->hitstopTimer = 0x4000;
    work->userTimer     = 0;
    work->userWork    = 0;
    work->velocity.y   = 0;
    work->dir.x        = 0;
    work->dir.y        = voyageManager->angle - player->seaAngle2;
    worker->startEmissionColor.y = 0x2800;

    OBS_RECT_WORK *collider = StageTask__GetCollider(work, 0);
    collider->groupFlags    = 1 | (2 << 8);
    collider->onDefend      = NULL;
    collider->hitPower      = 10;
    collider->defPower      = 100;
    worker->collider[0].atkPower *= 2;
    collider->flag &= ~OBS_RECT_WORK_FLAG_SYS_WILL_DEF_THIS_FRAME;
    worker->collider[0].flags |= SAILCOLLIDER_FLAG_1000;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r1, [r4, #0x15c]
	ldr r3, [r0, #0x98]
	ldr r2, [r1, #0x124]
	ldr r1, =SailMissile_State_Return
	mov r0, #0x4000
	str r1, [r5, #0xf4]
	str r0, [r5, #4]
	str r0, [r5, #8]
	mov r1, #0
	str r1, [r5, #0x2c]
	str r1, [r5, #0x28]
	str r1, [r5, #0x9c]
	strh r1, [r5, #0x30]
	add r0, r2, #0x100
	ldrh ip, [r3, #0x34]
	ldrsh r3, [r0, #0xca]
	mov r0, r5
	mov r2, #0x2800
	sub r3, ip, r3
	strh r3, [r5, #0x32]
	str r2, [r4, #0x13c]
	bl StageTask__GetCollider
	mov r1, #1
	orr r1, r1, #0x200
	strh r1, [r0, #0x34]
	mov r1, #0
	str r1, [r0, #0x24]
	mov r1, #0xa
	strh r1, [r0, #0x2c]
	mov r1, #0x64
	strh r1, [r0, #0x2e]
	ldr r1, [r4, #0x98]
	mov r1, r1, lsl #1
	str r1, [r4, #0x98]
	ldr r1, [r0, #0x18]
	bic r1, r1, #0x100
	str r1, [r0, #0x18]
	ldrh r0, [r4, #0x9c]
	orr r0, r0, #0x1000
	strh r0, [r4, #0x9c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Homes in on an enemy and blows up on it.
NONMATCH_FUNC void SailMissile_State_Return(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    StageTask *target = work->parentObj;

    if (target == NULL)
    {
        s16 i = 0;
        OBS_RECT_WORK *rect;
        while ((rect = ObjRect__RegistGet(1 << 1, i)) != NULL)
        {
            if ((rect->flag & OBS_RECT_WORK_FLAG_NO_HIT_CHECKS) == 0 && rect->parent != NULL && rect->parent->objType == SAILSTAGE_OBJ_TYPE_OBJECT
                && (rect->parent->flag & STAGE_TASK_FLAG_DESTROYED) == 0)
            {
                work->parentObj = rect->parent;
                target          = rect->parent;
            }
            i++;
        }
    }

    if (target != NULL && (u32)work->userWork > 8)
    {
        VecFx32 aim;
        SailObject_GetCollisionOffset(target, &aim);
        aim.y = -aim.y;
        VEC_Add(&aim, &target->position, &aim);

        if ((u32)work->userWork > 12)
        {
            u16 angle   = FX_Atan2Idx(aim.x - work->position.x, aim.z - work->position.z);
            work->dir.y = ObjRoopMove16(work->dir.y, angle, 0xC0);
        }

        if (work->position.y > aim.y)
            work->velocity.y = ObjSpdUpSet(work->velocity.y, -0x40, 0x420);
        else
            work->velocity.y = ObjSpdUpSet(work->velocity.y, 0x40, 0x420);
        work->dir.x = work->velocity.y << 2;
    }

    if (worker->startEmissionColor.y > 0xE00)
        worker->startEmissionColor.y = ObjSpdDownSet(worker->startEmissionColor.y, 0x280);

    work->velocity.x = MultiplyFX(worker->startEmissionColor.y, SinFX((s32)work->dir.y));
    work->velocity.z = MultiplyFX(worker->startEmissionColor.y, CosFX((s32)work->dir.y));
    SailObject_ApplyRotation(work);
    work->userWork++;

    if ((StageTask__GetCollider(work, 0)->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) == 0 && (u32)work->userWork <= 0x60)
        return;

    SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x28, &work->position);
    EffectCreateSailBomb(&work->position);
    work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0xc
	mov r8, r0
	ldr r6, [r8, #0x11c]
	ldr r5, [r8, #0x124]
	cmp r6, #0
	bne _0217F854
	mov r7, #0
	mov r4, #2
_0217F7FC:
	mov r0, r4
	mov r1, r7
	bl ObjRect__RegistGet
	cmp r0, #0
	beq _0217F854
	ldr r1, [r0, #0x18]
	tst r1, #0x800
	bne _0217F844
	ldr r2, [r0, #0x1c]
	cmp r2, #0
	beq _0217F844
	ldrh r1, [r2, #0]
	cmp r1, #1
	bne _0217F844
	ldr r1, [r2, #0x18]
	tst r1, #4
	streq r2, [r8, #0x11c]
	ldreq r6, [r0, #0x1c]
_0217F844:
	add r0, r7, #1
	mov r0, r0, lsl #0x10
	mov r7, r0, asr #0x10
	b _0217F7FC
_0217F854:
	cmp r6, #0
	beq _0217F908
	ldr r0, [r8, #0x28]
	cmp r0, #8
	bls _0217F908
	add r1, sp, #0
	mov r0, r6
	bl SailObject_GetCollisionOffset
	ldr r1, [sp, #4]
	add r0, sp, #0
	rsb r1, r1, #0
	str r1, [sp, #4]
	mov r2, r0
	add r1, r6, #0x44
	bl VEC_Add
	ldr r0, [r8, #0x28]
	cmp r0, #0xc
	bls _0217F8CC
	ldr r3, [sp]
	ldr r0, [r8, #0x44]
	ldr r2, [sp, #8]
	ldr r1, [r8, #0x4c]
	sub r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	mov r1, r0
	ldrh r0, [r8, #0x32]
	mov r2, #0xc0
	bl ObjRoopMove16
	strh r0, [r8, #0x32]
_0217F8CC:
	ldr r1, [r8, #0x48]
	ldr r0, [sp, #4]
	mov r2, #0x420
	cmp r1, r0
	ldr r0, [r8, #0x9c]
	ble _0217F8F0
	mvn r1, #0x3f
	bl ObjSpdUpSet
	b _0217F8F8
_0217F8F0:
	mov r1, #0x40
	bl ObjSpdUpSet
_0217F8F8:
	str r0, [r8, #0x9c]
	ldr r0, [r8, #0x9c]
	mov r0, r0, lsl #2
	strh r0, [r8, #0x30]
_0217F908:
	ldr r0, [r5, #0x13c]
	cmp r0, #0xe00
	ble _0217F920
	mov r1, #0x280
	bl ObjSpdDownSet
	str r0, [r5, #0x13c]
_0217F920:
	ldrh r0, [r8, #0x32]
	ldr r3, =FX_SinCosTable_
	ldr r2, [r5, #0x13c]
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r1, [r3, r0]
	mov r0, r8
	smull r4, r1, r2, r1
	adds r2, r4, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r8, #0x98]
	ldrh r1, [r8, #0x32]
	ldr r2, [r5, #0x13c]
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r1, r1, #1
	mov r1, r1, lsl #1
	ldrsh r1, [r3, r1]
	smull r3, r1, r2, r1
	adds r2, r3, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r8, #0xa0]
	bl SailObject_ApplyRotation
	ldr r1, [r8, #0x28]
	mov r0, r8
	add r1, r1, #1
	str r1, [r8, #0x28]
	mov r1, #0
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x200
	bne _0217F9C0
	ldr r0, [r8, #0x28]
	cmp r0, #0x60
	addls sp, sp, #0xc
	ldmlsia sp!, {r3, r4, r5, r6, r7, r8, pc}
_0217F9C0:
	ldr r0, [r8, #0x138]
	add r2, r8, #0x44
	mov r1, #0x28
	bl SailAudio__PlaySpatialSequence
	add r0, r8, #0x44
	bl EffectCreateSailBomb
	ldr r0, [r8, #0x18]
	orr r0, r0, #4
	str r0, [r8, #0x18]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Launches a heavy torpedo from a point of the boat, with its flash.
NONMATCH_FUNC void SailSailer_FireHeavyTorpedo(StageTask *work, fx32 x, fx32 y, fx32 z)
{
#ifdef NON_MATCHING
    VecFx32 muzzle = { 0, 0, 0 };

    SailManager__GetWork();

    muzzle.x = x;
    muzzle.y = y;
    muzzle.z = z;
    if ((FX_Atan2Idx(-work->position.x, -work->position.z) & 0x8000) == 0)
        muzzle.x = -muzzle.x;

    MtxFx33 rotation;
    MTX_RotY33(&rotation, SinFX((s32)work->dir.y), CosFX((s32)work->dir.y));
    MTX_MultVec33(&muzzle, &rotation, &muzzle);
    VEC_Add(&muzzle, &work->position, &muzzle);

    muzzle.y -= 0x2000;
    SailTorpedo3__Create(work, &muzzle);
    EffectSailFlash__Create(&muzzle);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x30
	add ip, sp, #0x24
	mov r4, #0
	mov r7, r1
	mov r6, r2
	mov r5, r3
	str r4, [ip]
	str r4, [ip, #4]
	str r4, [ip, #8]
	mov r4, r0
	bl SailManager__GetWork
	str r7, [sp, #0x24]
	str r6, [sp, #0x28]
	str r5, [sp, #0x2c]
	ldr r0, [r4, #0x44]
	ldr r1, [r4, #0x4c]
	rsb r0, r0, #0
	rsb r1, r1, #0
	bl FX_Atan2Idx
	tst r0, #0x8000
	ldreq r0, [sp, #0x24]
	ldr r3, =FX_SinCosTable_
	rsbeq r0, r0, #0
	streq r0, [sp, #0x24]
	ldrh r1, [r4, #0x32]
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
	add r0, sp, #0x24
	add r1, r4, #0x44
	mov r2, r0
	bl VEC_Add
	ldr r0, [sp, #0x28]
	add r1, sp, #0x24
	sub r2, r0, #0x2000
	mov r0, r4
	str r2, [sp, #0x28]
	bl SailTorpedo3__Create
	add r0, sp, #0x24
	bl EffectSailFlash__Create
	add sp, sp, #0x30
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Aims the heavy torpedo; the farther it starts, the faster.
NONMATCH_FUNC void SailTorpedo3_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    SetTaskState(work, SailTorpedo3_State);
    work->userTimer = 0x1400;

    fx32 length = SailSailer_Length(work->position.x, work->position.z);
    if ((worker->field_12C & SAILSAILER_STEER_RIGHT) != 0)
        work->userTimer = FX_Div(length, 0xA0000);
    else
        work->userTimer = FX_Div(length, 0x78000);

    work->userWork  = 0;
    work->dir.y      = FX_Atan2Idx(-work->position.x, -work->position.z);
    work->velocity.x = MultiplyFX(work->userTimer, SinFX((s32)work->dir.y));
    work->velocity.z = MultiplyFX(work->userTimer, CosFX((s32)work->dir.y));
    work->velocity.y = -0x300;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r4, r0
	ldr r2, [r4, #0x124]
	ldr r1, =SailTorpedo3_State
	mov r0, #0x1400
	str r1, [r4, #0xf4]
	str r0, [r4, #0x2c]
	add r0, r2, #0x100
	ldrh r0, [r0, #0x2c]
	ldr r1, [r4, #0x4c]
	ldr r2, =0x00000F5E
	tst r0, #4
	ldr r0, [r4, #0x44]
	beq _0217FBB4
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r1, #0
	rsblt r1, r1, #0
	cmp r0, r1
	ldr r3, =0x0000065D
	mov ip, #0
	ble _0217FB60
	umull lr, r7, r0, r2
	mla r7, r0, ip, r7
	umull r6, r5, r1, r3
	mov r0, r0, asr #0x1f
	mla r7, r0, r2, r7
	adds lr, lr, #0x800
	adc r7, r7, #0
	adds r2, r6, #0x800
	mov r6, lr, lsr #0xc
	mla r5, r1, ip, r5
	mov r0, r1, asr #0x1f
	mla r5, r0, r3, r5
	adc r0, r5, #0
	mov r1, r2, lsr #0xc
	orr r6, r6, r7, lsl #20
	b _0217FB9C
_0217FB60:
	umull lr, r7, r1, r2
	mla r7, r1, ip, r7
	umull r6, r5, r0, r3
	mla r5, r0, ip, r5
	mov r1, r1, asr #0x1f
	mov r0, r0, asr #0x1f
	mla r7, r1, r2, r7
	adds lr, lr, #0x800
	adc r2, r7, #0
	adds r1, r6, #0x800
	mla r5, r0, r3, r5
	mov r6, lr, lsr #0xc
	adc r0, r5, #0
	mov r1, r1, lsr #0xc
	orr r6, r6, r2, lsl #20
_0217FB9C:
	orr r1, r1, r0, lsl #20
	add r0, r6, r1
	mov r1, #0xa0000
	bl FX_Div
	str r0, [r4, #0x2c]
	b _0217FC6C
_0217FBB4:
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r1, #0
	rsblt r1, r1, #0
	cmp r0, r1
	ldr r3, =0x0000065D
	mov ip, #0
	ble _0217FC1C
	umull lr, r7, r0, r2
	mla r7, r0, ip, r7
	umull r6, r5, r1, r3
	mov r0, r0, asr #0x1f
	mla r7, r0, r2, r7
	adds lr, lr, #0x800
	adc r7, r7, #0
	adds r2, r6, #0x800
	mov r6, lr, lsr #0xc
	mla r5, r1, ip, r5
	mov r0, r1, asr #0x1f
	mla r5, r0, r3, r5
	adc r0, r5, #0
	mov r1, r2, lsr #0xc
	orr r6, r6, r7, lsl #20
	orr r1, r1, r0, lsl #20
	add r0, r6, r1
	b _0217FC60
_0217FC1C:
	umull r7, r6, r1, r2
	mla r6, r1, ip, r6
	umull r5, lr, r0, r3
	mla lr, r0, ip, lr
	mov r1, r1, asr #0x1f
	mov r0, r0, asr #0x1f
	mla r6, r1, r2, r6
	adds r7, r7, #0x800
	adc r2, r6, #0
	adds r1, r5, #0x800
	mla lr, r0, r3, lr
	mov r5, r7, lsr #0xc
	adc r0, lr, #0
	mov r1, r1, lsr #0xc
	orr r5, r5, r2, lsl #20
	orr r1, r1, r0, lsl #20
	add r0, r5, r1
_0217FC60:
	mov r1, #0x78000
	bl FX_Div
	str r0, [r4, #0x2c]
_0217FC6C:
	mov r0, #0
	str r0, [r4, #0x28]
	ldr r0, [r4, #0x44]
	ldr r1, [r4, #0x4c]
	rsb r0, r0, #0
	rsb r1, r1, #0
	bl FX_Atan2Idx
	strh r0, [r4, #0x32]
	ldrh r0, [r4, #0x32]
	ldr r3, =FX_SinCosTable_
	ldr r2, [r4, #0x2c]
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r1, [r3, r0]
	mov r0, #0x800
	sub r0, r0, #0xb00
	smull ip, r1, r2, r1
	adds r2, ip, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4, #0x98]
	ldrh r1, [r4, #0x32]
	ldr r2, [r4, #0x2c]
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r1, r1, #1
	mov r1, r1, lsl #1
	ldrsh r1, [r3, r1]
	smull r3, r1, r2, r1
	adds r2, r3, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4, #0xa0]
	str r0, [r4, #0x9c]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Arcs down at the sailer and blows up on it.
NONMATCH_FUNC void SailTorpedo3_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);

    if ((worker->field_12C & SAILSAILER_STEER_RIGHT) != 0)
        work->velocity.y = ObjSpdUpSet(work->velocity.y, 9, 0x500);
    else
        work->velocity.y = ObjSpdUpSet(work->velocity.y, 12, 0x500);

    work->velocity.x = MultiplyFX(work->userTimer, SinFX((s32)work->dir.y));
    work->velocity.z = MultiplyFX(work->userTimer, CosFX((s32)work->dir.y));
    work->dir.x      = work->velocity.y << 2;
    SailObject_ApplyRotation(work);

    if ((StageTask__GetCollider(work, 0)->flag & OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME) != 0)
    {
        SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x29, &work->position);
        StageTask *bomb = EffectCreateSailBomb(&work->position);
        bomb->scale.x = bomb->scale.y = bomb->scale.z = MultiplyFX(bomb->scale.x, 0x2000);
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
    }
    else if ((u32)work->userWork > 0x28)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x124]
	mov r2, #0x500
	add r0, r0, #0x100
	ldrh r0, [r0, #0x2c]
	tst r0, #4
	ldr r0, [r4, #0x9c]
	beq _0217FD40
	mov r1, #9
	bl ObjSpdUpSet
	b _0217FD48
_0217FD40:
	mov r1, #0xc
	bl ObjSpdUpSet
_0217FD48:
	str r0, [r4, #0x9c]
	ldrh r0, [r4, #0x32]
	ldr r3, =FX_SinCosTable_
	ldr r2, [r4, #0x2c]
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r1, [r3, r0]
	mov r0, r4
	smull ip, r1, r2, r1
	adds r2, ip, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4, #0x98]
	ldrh r1, [r4, #0x32]
	ldr r2, [r4, #0x2c]
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r1, r1, #1
	mov r1, r1, lsl #1
	ldrsh r1, [r3, r1]
	smull r3, r1, r2, r1
	adds r2, r3, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r4, #0xa0]
	ldr r1, [r4, #0x9c]
	mov r1, r1, lsl #2
	strh r1, [r4, #0x30]
	bl SailObject_ApplyRotation
	mov r0, r4
	mov r1, #0
	bl StageTask__GetCollider
	ldr r0, [r0, #0x18]
	tst r0, #0x200
	beq _0217FE34
	ldr r0, [r4, #0x138]
	add r2, r4, #0x44
	mov r1, #0x29
	bl SailAudio__PlaySpatialSequence
	add r0, r4, #0x44
	bl EffectCreateSailBomb
	ldr r3, [r0, #0x38]
	mov r1, #0x800
	mov r2, r3, asr #0x1f
	mov r2, r2, lsl #0xd
	adds ip, r1, r3, lsl #13
	orr r2, r2, r3, lsr #19
	adc r1, r2, #0
	mov r2, ip, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r0, #0x38]
	str r2, [r0, #0x3c]
	str r2, [r0, #0x40]
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
_0217FE34:
	ldr r0, [r4, #0x28]
	cmp r0, #0x28
	ldmlsia sp!, {r4, pc}
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Keeps it within reach across and along the course.
NONMATCH_FUNC void SailSailerBoat_LimitRange(StageTask *work)
{
#ifdef NON_MATCHING
    SailObject *worker = GetStageTaskWorker(work, SailObject);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    fx32 side = SailSailer_Abs(worker->voyagePosition.x);
    if (side < 0x18000)
    {
        if (worker->voyagePosition.x < 0)
        {
            worker->field_12C &= ~SAILSAILER_STEER_RIGHT;
            worker->voyagePosition.x = -0x18000;
        }
        else
        {
            worker->field_12C &= ~SAILSAILER_STEER_LEFT;
            worker->voyagePosition.x = 0x18000;
        }
    }
    if (side > SAILSAILER_LATERAL_MAX)
    {
        if (worker->voyagePosition.x < 0)
        {
            worker->field_12C &= ~SAILSAILER_STEER_LEFT;
            worker->voyagePosition.x = -SAILSAILER_LATERAL_MAX;
        }
        else
        {
            worker->field_12C &= ~SAILSAILER_STEER_RIGHT;
            worker->voyagePosition.x = SAILSAILER_LATERAL_MAX;
        }
    }

    fx32 extra    = MultiplyFX((SailSailer_Abs(worker->voyagePosition.x) - 0x18000) >> 5, 0x5000);
    fx32 front    = extra + 0xA800 + 0x4000 + (extra >> 1);
    fx32 back     = -0xA800 - extra + 0x4000 + (extra >> 1);
    fx32 distance = worker->voyagePosition.z - voyageManager->voyagePos;

    if (worker->voyageVelocity.z > 0 && distance > front)
    {
        worker->field_12C &= ~SAILSAILER_STEER_SLOWER;
        worker->voyagePosition.z = front + voyageManager->voyagePos;
    }
    if (worker->voyageVelocity.z < 0 && distance < back)
    {
        worker->field_12C &= ~SAILSAILER_STEER_FASTER;
        worker->voyagePosition.z = back + voyageManager->voyagePos;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r4, [r0, #0x124]
	bl SailManager__GetWork
	ldr r2, [r4, #0x170]
	ldr r1, [r0, #0x98]
	cmp r2, #0
	rsblt r5, r2, #0
	movge r5, r2
	cmp r5, #0x18000
	bge _0217FEB0
	add r0, r4, #0x100
	cmp r2, #0
	mov r2, #0x18000
	ldrh r3, [r0, #0x2c]
	bge _0217FEA4
	bic r3, r3, #4
	rsb r2, r2, #0
	strh r3, [r0, #0x2c]
	str r2, [r4, #0x170]
	b _0217FEB0
_0217FEA4:
	bic r3, r3, #8
	strh r3, [r0, #0x2c]
	str r2, [r4, #0x170]
_0217FEB0:
	cmp r5, #0x51000
	ble _0217FEF0
	ldr r0, [r4, #0x170]
	mov r2, #0x51000
	cmp r0, #0
	add r0, r4, #0x100
	ldrh r3, [r0, #0x2c]
	bge _0217FEE4
	bic r3, r3, #8
	rsb r2, r2, #0
	strh r3, [r0, #0x2c]
	str r2, [r4, #0x170]
	b _0217FEF0
_0217FEE4:
	bic r3, r3, #4
	strh r3, [r0, #0x2c]
	str r2, [r4, #0x170]
_0217FEF0:
	ldr r0, [r4, #0x170]
	mov r2, #0
	cmp r0, #0
	rsblt r0, r0, #0
	sub r0, r0, #0x18000
	mov r3, r0, asr #5
	mov r0, #0x5000
	umull lr, ip, r3, r0
	mla ip, r3, r2, ip
	mov r2, r3, asr #0x1f
	mla ip, r2, r0, ip
	adds r3, lr, #0x800
	adc r0, ip, #0
	mov lr, r3, lsr #0xc
	orr lr, lr, r0, lsl #20
	mov r2, #0xa800
	sub r0, r2, #0x15000
	sub r2, r0, lr
	add r3, lr, #0xa800
	ldr r0, [r4, #0x184]
	ldr r5, [r4, #0x178]
	ldr ip, [r1, #0x44]
	add r3, r3, #0x4000
	sub r5, r5, ip
	add r2, r2, #0x4000
	cmp r0, #0
	add ip, r3, lr, asr #1
	add r0, r2, lr, asr #1
	cmpgt r5, ip
	ble _0217FF84
	add r2, r4, #0x100
	ldrh r3, [r2, #0x2c]
	bic r3, r3, #2
	strh r3, [r2, #0x2c]
	ldr r2, [r1, #0x44]
	add r2, ip, r2
	str r2, [r4, #0x178]
_0217FF84:
	ldr r2, [r4, #0x184]
	cmp r2, #0
	cmplt r5, r0
	ldmgeia sp!, {r3, r4, r5, pc}
	add r2, r4, #0x100
	ldrh r3, [r2, #0x2c]
	bic r3, r3, #1
	strh r3, [r2, #0x2c]
	ldr r1, [r1, #0x44]
	add r0, r0, r1
	str r0, [r4, #0x178]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}
