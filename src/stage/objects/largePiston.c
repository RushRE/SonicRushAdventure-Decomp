#include <stage/objects/largePiston.h>
#include <game/object/objectManager.h>
#include <game/stage/gameSystem.h>
#include <stage/effects/piston.h>
#include <game/audio/audioSystem.h>
#include <game/math/mtMath.h>

// --------------------
// VARIABLES
// --------------------

NOT_DECOMPILED void *LargePiston__unknown2Table;
NOT_DECOMPILED void *LargePiston__unknownTable;

NOT_DECOMPILED void *aModGmkLPistonN;
NOT_DECOMPILED void *aActAcGmkLPisto;

// --------------------
// FUNCTIONS
// --------------------

// --------------------
// CONSTANTS
// --------------------

// The map object's "left" makes the piston longer, in steps.
#define LARGEPISTON_LENGTH_MAX  3
#define LARGEPISTON_LENGTH_STEP 32

// How fast the piston's head sinks, in frames of StageTask__DecrementBySpeed, and how long it waits at each end.
#define LARGEPISTON_SINK_SPEED FLOAT_TO_FX32(8.0)
#define LARGEPISTON_HOLD_TIME  16

// The second head is only drawn while it is nearer than this.
#define LARGEPISTON_HEAD2_DRAW_LIMIT FLOAT_TO_FX32(192.0)

#define LARGEPISTON_HEAD1_SCALE FLOAT_TO_FX32(3.629638671875)
#define LARGEPISTON_HEAD2_SCALE FLOAT_TO_FX32(2.6396484375)

// --------------------
// ENUMS
// --------------------

// Which of the two tables below is used.
enum LargePistonType
{
    LARGEPISTON_TYPE_FLOOR,      // MAPOBJECT_88
    LARGEPISTON_TYPE_WALL_LEFT,  // MAPOBJECT_171
    LARGEPISTON_TYPE_WALL_RIGHT, // MAPOBJECT_172

    LARGEPISTON_TYPE_COUNT,
};

// The points and speeds of the two heads of a piston.
enum LargePistonPoint
{
    LARGEPISTON_POINT_HEAD2_REST,
    LARGEPISTON_POINT_HEAD2_PUSHED,
    LARGEPISTON_POINT_HEAD2_SPEED,
    LARGEPISTON_POINT_HEAD2_RETURN_SPEED,
    LARGEPISTON_POINT_HEAD1_REST,
    LARGEPISTON_POINT_HEAD1_PUSHED,
    LARGEPISTON_POINT_HEAD1_SPEED,
    LARGEPISTON_POINT_HEAD1_RETURN_SPEED,

    LARGEPISTON_POINT_COUNT,
};

// --------------------
// DATA
// --------------------

// Both tables are still data of the original: these read them.
#define sLargePistonPoints ((const VecFx32(*)[LARGEPISTON_POINT_COUNT]) & LargePiston__unknownTable)
// The directions of the two heads, the second head's first.
#define sLargePistonDirections ((const VecU16(*)[2]) & LargePiston__unknown2Table)

// Makes a large piston: its 3D head (and the sprite of its housing when it is on a wall), the three boxes that find
// the player and the places and speeds of its two heads, from the tables.
NONMATCH_FUNC LargePiston *LargePiston__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type)
{
#ifdef NON_MATCHING
    s32 length = MTM_MATH_CLIP(mapObject->left, 0, LARGEPISTON_LENGTH_MAX);

    Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1800, TASK_GROUP(2), LargePiston);
    s32 width  = length * LARGEPISTON_LENGTH_STEP + 160;
    fx32 shift = FX32_FROM_WHOLE(width) >> 1;
    if (task == HeapNull)
        return NULL;

    LargePiston *work = TaskGetWork(task, LargePiston);
    TaskInitWork8(work);
    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;

    ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniPiston3D, "/mod/gmk_l_piston.nsbmd", 0, GetObjectDataWork(OBJDATAWORK_187), gGameArchiveStage);
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_ROTATE_CAMERA_DIR;

    if (mapObject->id == MAPOBJECT_171 || mapObject->id == MAPOBJECT_172)
    {
        ObjObjectAction2dBACLoad(&work->gameWork.objWork, &work->gameWork.animator, "/act/ac_gmk_l_piston.bac", GetObjectFileWork(OBJDATAWORK_188), gGameArchiveStage,
                                 OBJ_DATA_GFX_NONE);
        ObjObjectActionAllocSprite(&work->gameWork.objWork, 36, GetObjectSpriteRef(OBJDATAWORK_189));
        if ((GetObjectSpriteRef(OBJDATAWORK_189)->engineRef[0].referenceCount & ~0x8000) > 1)
            work->gameWork.objWork.obj_2d->ani.work.flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;
        ObjActionAllocSpritePalette(&work->gameWork.objWork, 0, 54);
        StageTask__SetAnimation(&work->gameWork.objWork, 0);
        StageTask__SetAnimatorOAMOrder(&work->gameWork.objWork, SPRITE_ORDER_23);
        StageTask__SetAnimatorPriority(&work->gameWork.objWork, SPRITE_PRIORITY_2);
    }

    work->gameWork.colliders[0].parent = &work->gameWork.objWork;
    ObjRect__SetBox2D(&work->gameWork.colliders[0].rect, -8, -16, 24, 16);
    ObjRect__SetAttackStat(&work->gameWork.colliders[0], OBS_RECT_WORK_ATTR_NONE, OBS_RECT_HITPOWER_VULNERABLE);
    ObjRect__SetDefenceStat(&work->gameWork.colliders[0], OBS_RECT_ATTR_NO_HIT(OBS_RECT_WORK_ATTR_BODY), OBS_RECT_DEFPOWER_VULNERABLE);
    ObjRect__SetOnDefend(&work->gameWork.colliders[0], LargePiston__OnDefend_2168194);
    work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;

    work->gameWork.colliders[1].parent = &work->gameWork.objWork;
    ObjRect__SetAttackStat(&work->gameWork.colliders[1], OBS_RECT_WORK_ATTR_NONE, OBS_RECT_HITPOWER_VULNERABLE);
    ObjRect__SetDefenceStat(&work->gameWork.colliders[1], OBS_RECT_ATTR_NO_HIT(OBS_RECT_WORK_ATTR_BODY), OBS_RECT_DEFPOWER_VULNERABLE);
    ObjRect__SetOnDefend(&work->gameWork.colliders[1], LargePiston__OnDefend_2168300);
    work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;

    work->gameWork.colliders[2].parent = &work->gameWork.objWork;
    ObjRect__SetAttackStat(&work->gameWork.colliders[2], OBS_RECT_WORK_ATTR_NONE, OBS_RECT_HITPOWER_VULNERABLE);
    ObjRect__SetDefenceStat(&work->gameWork.colliders[2], OBS_RECT_ATTR_NO_HIT(OBS_RECT_WORK_ATTR_BODY), OBS_RECT_DEFPOWER_VULNERABLE);
    ObjRect__SetOnDefend(&work->gameWork.colliders[2], LargePiston__OnDefend_21683F0);
    work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;

    s32 type2;
    if (mapObject->id == MAPOBJECT_88)
    {
        ObjRect__SetBox3D(&work->gameWork.colliders[1].rect, -16, -16, 112, (width >> 1) + 32, 16, 144);
        type2 = LARGEPISTON_TYPE_FLOOR;
        ObjRect__SetBox3D(&work->gameWork.colliders[2].rect, -16, -16, 39, (width >> 1) + 16, 16, 71);
    }
    else
    {
        s32 height = length * LARGEPISTON_LENGTH_STEP + 192;
        if (mapObject->id == MAPOBJECT_171)
        {
            type2      = LARGEPISTON_TYPE_WALL_LEFT;
            s32 bottom = 32 - (height >> 1);
            s32 top    = -32 - ((length * LARGEPISTON_LENGTH_STEP + 192) >> 1);
            ObjRect__SetBox3D(&work->gameWork.colliders[1].rect, -160, top, 112, -128, bottom, 144);
            ObjRect__SetBox3D(&work->gameWork.colliders[2].rect, -160, top, 39, -32, bottom + (length << 2), 71);
        }
        else
        {
            type2      = LARGEPISTON_TYPE_WALL_RIGHT;
            s32 bottom = 32 - (height >> 1);
            s32 top    = -32 - ((length * LARGEPISTON_LENGTH_STEP + 192) >> 1);
            ObjRect__SetBox3D(&work->gameWork.colliders[1].rect, 128, top, 112, 160, bottom, 144);
            ObjRect__SetBox3D(&work->gameWork.colliders[2].rect, 32, top, 39, 160, bottom + (length << 2), 71);
        }
    }

    SetTaskOutFunc(&work->gameWork.objWork, LargePiston__Draw);
    SetTaskState(&work->gameWork.objWork, LargePiston__State_2167CBC);

    work->dword4E0[1] = sLargePistonPoints[type2][LARGEPISTON_POINT_HEAD2_REST];
    work->dword4E0[0] = sLargePistonPoints[type2][LARGEPISTON_POINT_HEAD1_REST];
    work->dword51C    = sLargePistonPoints[type2][LARGEPISTON_POINT_HEAD2_REST];
    work->dword528    = sLargePistonPoints[type2][LARGEPISTON_POINT_HEAD2_PUSHED];
    work->dword534    = sLargePistonPoints[type2][LARGEPISTON_POINT_HEAD2_SPEED];
    work->dword540    = sLargePistonPoints[type2][LARGEPISTON_POINT_HEAD2_RETURN_SPEED];
    work->dword54C    = sLargePistonPoints[type2][LARGEPISTON_POINT_HEAD1_REST];
    work->dword558    = sLargePistonPoints[type2][LARGEPISTON_POINT_HEAD1_PUSHED];
    work->dword564    = sLargePistonPoints[type2][LARGEPISTON_POINT_HEAD1_SPEED];
    work->dword570    = sLargePistonPoints[type2][LARGEPISTON_POINT_HEAD1_RETURN_SPEED];

    work->direction2.x = sLargePistonDirections[type2][0].x;
    work->direction2.y = sLargePistonDirections[type2][0].y;
    work->direction2.z = sLargePistonDirections[type2][0].z;
    work->direction1.x = sLargePistonDirections[type2][1].x;
    work->direction1.y = sLargePistonDirections[type2][1].y;
    work->direction1.z = sLargePistonDirections[type2][1].z;

    if (mapObject->id == MAPOBJECT_88)
    {
        work->dword4E0[1].x += shift;
        work->dword51C.x += shift;
        work->dword528.x += shift;
    }
    else
    {
        work->dword4E0[1].y -= shift >> 1;
        work->dword51C.y -= shift >> 1;
        work->dword528.y -= shift >> 1;
    }

    return work;
#else
// clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x48
	mov r7, r0
	ldrsb r9, [r7, #6]
	mov r10, r1
	mov r11, r2
	cmp r9, #0
	movlt r9, #0
	blt _0216765C
	cmp r9, #3
	movgt r9, #3
_0216765C:
	mov r0, #0x1800
	str r0, [sp]
	mov r0, #2
	mov r5, r9, lsl #5
	mov r2, #0
	str r0, [sp, #4]
	ldr r4, =0x00000588
	add r8, r5, #0xa0
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	str r4, [sp, #8]
	mov r6, r8, lsl #0xb
	bl TaskCreate_
	mov r4, r0
	mov r0, #0
	bl OS_GetArenaLo
	cmp r4, r0
	addeq sp, sp, #0x48
	moveq r0, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r0, r4
	bl GetTaskWork_
	ldr r2, =0x00000588
	mov r4, r0
	mov r1, #0
	bl MI_CpuFill8
	mov r2, r10
	mov r3, r11
	mov r0, r4
	mov r1, r7
	bl GameObject__InitFromObject
	ldr r1, [r4, #0x1c]
	mov r0, #0xbb
	orr r1, r1, #0x2100
	str r1, [r4, #0x1c]
	bl GetObjectFileWork
	str r0, [sp]
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	add r1, r4, #0x364
	str r2, [sp, #4]
	ldr r2, =aModGmkLPistonN
	mov r3, #0
	bl ObjAction3dNNModelLoad
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x200
	str r0, [r4, #0x20]
	ldrh r0, [r7, #2]
	add r0, r0, #0x55
	add r0, r0, #0xff00
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #1
	bhi _021677E0
	mov r0, #0xbc
	bl GetObjectFileWork
	ldr r1, =gGameArchiveStage
	mov r3, r0
	ldr r1, [r1, #0]
	ldr r2, =aActAcGmkLPisto
	mov r0, r4
	str r1, [sp]
	mov r1, #0
	str r1, [sp, #4]
	add r1, r4, #0x168
	bl ObjObjectAction2dBACLoad
	mov r0, #0xbd
	bl GetObjectFileWork
	mov r2, r0
	mov r0, r4
	mov r1, #0x24
	bl ObjObjectActionAllocSprite
	mov r0, #0xbd
	bl GetObjectFileWork
	ldrh r0, [r0, #4]
	bic r0, r0, #0x8000
	cmp r0, #1
	ble _021677AC
	ldr r1, [r4, #0x128]
	ldr r0, [r1, #0x3c]
	orr r0, r0, #8
	str r0, [r1, #0x3c]
_021677AC:
	mov r0, r4
	mov r1, #0
	mov r2, #0x36
	bl ObjActionAllocSpritePalette
	mov r0, r4
	mov r1, #0
	bl StageTask__SetAnimation
	mov r0, r4
	mov r1, #0x17
	bl StageTask__SetAnimatorOAMOrder
	mov r0, r4
	mov r1, #2
	bl StageTask__SetAnimatorPriority
_021677E0:
	mov r10, #0x10
	str r4, [r4, #0x234]
	add r0, r4, #0x218
	sub r1, r10, #0x18
	sub r2, r10, #0x20
	mov r3, #0x18
	str r10, [sp]
	bl ObjRect__SetBox2D
	mov r1, #0
	mov r2, r1
	add r0, r4, #0x218
	bl ObjRect__SetAttackStat
	ldr r1, =0x0000FFFE
	add r0, r4, #0x218
	mov r2, #0
	bl ObjRect__SetDefenceStat
	ldr r1, =LargePiston__OnDefend_2168194
	add r0, r4, #0x258
	str r1, [r4, #0x23c]
	ldr r2, [r4, #0x230]
	mov r1, #0
	orr r2, r2, #0x400
	str r2, [r4, #0x230]
	str r4, [r4, #0x274]
	mov r2, r1
	bl ObjRect__SetAttackStat
	add r0, r4, #0x258
	ldr r1, =0x0000FFFE
	mov r2, #0
	bl ObjRect__SetDefenceStat
	ldr r1, =LargePiston__OnDefend_2168300
	add r0, r4, #0x298
	str r1, [r4, #0x27c]
	ldr r2, [r4, #0x270]
	mov r1, #0
	orr r2, r2, #0x400
	str r2, [r4, #0x270]
	str r4, [r4, #0x2b4]
	mov r2, r1
	bl ObjRect__SetAttackStat
	add r0, r4, #0x298
	ldr r1, =0x0000FFFE
	mov r2, #0
	bl ObjRect__SetDefenceStat
	ldr r0, =LargePiston__OnDefend_21683F0
	str r0, [r4, #0x2bc]
	ldr r0, [r4, #0x2b0]
	orr r0, r0, #0x400
	str r0, [r4, #0x2b0]
	ldrh r0, [r7, #2]
	cmp r0, #0x58
	bne _02167924
	mov r8, r8, asr #1
	add r0, r8, #0x20
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	mov r5, #0x90
	sub r1, r5, #0xa0
	str r0, [sp]
	mov r0, r10
	str r0, [sp, #4]
	str r5, [sp, #8]
	mov r2, r1
	add r0, r4, #0x258
	mov r3, #0x70
	mov r5, #0
	bl ObjRect__SetBox3D
	add r0, r8, #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	mov r8, #0x47
	sub r1, r8, #0x57
	str r0, [sp]
	mov r0, r10
	str r0, [sp, #4]
	mov r2, r1
	add r0, r4, #0x298
	mov r3, #0x27
	str r8, [sp, #8]
	bl ObjRect__SetBox3D
	b _02167A40
_02167924:
	cmp r0, #0xab
	add r0, r5, #0xc0
	mov r11, #0x90
	bne _021679BC
	mov r1, r0, asr #1
	mov r5, #1
	mov r0, r9, lsl #5
	rsb r8, r1, #0x20
	add r2, r0, #0xc0
	sub r0, r5, #0x21
	sub r3, r5, #0x81
	sub r10, r0, r2, asr #1
	mov r1, r8, lsl #0x10
	mov r2, r10, lsl #0x10
	str r3, [sp]
	mov r0, r1, asr #0x10
	str r0, [sp, #4]
	add r0, r4, #0x258
	sub r1, r11, #0x130
	mov r2, r2, asr #0x10
	mov r3, #0x70
	str r11, [sp, #8]
	bl ObjRect__SetBox3D
	add r0, r8, r9, lsl #2
	mov r0, r0, lsl #0x10
	mvn r1, #0x1f
	mov r2, r10, lsl #0x10
	mov r8, #0x47
	str r1, [sp]
	mov r0, r0, asr #0x10
	str r0, [sp, #4]
	add r0, r4, #0x298
	sub r1, r8, #0xe7
	mov r2, r2, asr #0x10
	mov r3, #0x27
	str r8, [sp, #8]
	bl ObjRect__SetBox3D
	b _02167A40
_021679BC:
	mov r1, r0, asr #1
	mov r0, r9, lsl #5
	rsb r8, r1, #0x20
	mov r3, #0xa0
	str r3, [sp]
	mov r5, #2
	add r2, r0, #0xc0
	sub r0, r5, #0x22
	sub r10, r0, r2, asr #1
	mov r1, r8, lsl #0x10
	mov r0, r1, asr #0x10
	str r0, [sp, #4]
	mov r2, r10, lsl #0x10
	add r0, r4, #0x258
	mov r2, r2, asr #0x10
	mov r1, #0x80
	mov r3, #0x70
	str r11, [sp, #8]
	bl ObjRect__SetBox3D
	add r0, r8, r9, lsl #2
	mov r0, r0, lsl #0x10
	mov r2, #0xa0
	mov r1, r10, lsl #0x10
	str r2, [sp]
	mov r0, r0, asr #0x10
	str r0, [sp, #4]
	mov r8, #0x47
	mov r2, r1, asr #0x10
	add r0, r4, #0x298
	mov r1, #0x20
	mov r3, #0x27
	str r8, [sp, #8]
	bl ObjRect__SetBox3D
_02167A40:
	mov r0, #0x60
	mul r0, r5, r0
	ldr r1, =LargePiston__Draw
	ldr r3, =LargePiston__unknownTable
	str r1, [r4, #0xfc]
	ldr r9, =LargePiston__State_2167CBC
	add r1, r4, #0x11c
	str r9, [r4, #0xf4]
	add r11, r3, r0
	ldr r10, =0x021891F0
	add lr, r1, #0x400
	add r1, r10, r0
	ldr ip, =0x02189214
	ldr r9, =0x021891FC
	str r1, [sp, #0x14]
	add r1, r9, r0
	add ip, ip, r0
	add r3, r4, #0x134
	str r1, [sp, #0x18]
	add r1, r3, #0x400
	str r1, [sp, #0x1c]
	ldr r1, =0x02189208
	add r2, r4, #0x128
	add r1, r1, r0
	str r1, [sp, #0x20]
	add r1, r4, #0x4e0
	str r1, [sp, #0x10]
	add r1, r4, #0x540
	str r1, [sp, #0x24]
	add r1, r4, #0x14c
	add r1, r1, #0x400
	str r1, [sp, #0x28]
	ldr r1, =0x02189220
	str ip, [sp, #0xc]
	add ip, r2, #0x400
	add r1, r1, r0
	add r8, r4, #0xec
	add r2, r4, #0x158
	str r1, [sp, #0x2c]
	add r1, r2, #0x400
	str r1, [sp, #0x30]
	ldr r1, =0x0218922C
	add r2, r4, #0x164
	add r1, r1, r0
	str r1, [sp, #0x34]
	add r1, r2, #0x400
	ldr r2, =0x02189238
	str r1, [sp, #0x38]
	add r0, r2, r0
	str r0, [sp, #0x3c]
	mov r0, #0xc
	mul r3, r5, r0
	ldr r0, =LargePiston__unknown2Table
	add r1, r4, #0x570
	add r8, r8, #0x400
	str r1, [sp, #0x40]
	add r10, r0, r3
	ldmia r11, {r0, r1, r2}
	stmia r8, {r0, r1, r2}
	ldr r0, =0x021891C6
	ldr r5, [sp, #0x10]
	add r0, r0, r3
	str r0, [sp, #0x44]
	ldr r0, [sp, #0xc]
	add r9, r4, #0x500
	ldmia r0, {r0, r1, r2}
	stmia r5, {r0, r1, r2}
	ldmia r11, {r0, r1, r2}
	stmia lr, {r0, r1, r2}
	ldr r0, [sp, #0x14]
	ldr r5, [sp, #0x1c]
	ldmia r0, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	ldr r0, [sp, #0x18]
	ldmia r0, {r0, r1, r2}
	stmia r5, {r0, r1, r2}
	ldr r0, [sp, #0x20]
	ldr r5, [sp, #0x24]
	ldmia r0, {r0, r1, r2}
	stmia r5, {r0, r1, r2}
	ldr r0, [sp, #0xc]
	ldr r5, [sp, #0x28]
	ldmia r0, {r0, r1, r2}
	stmia r5, {r0, r1, r2}
	ldr r0, [sp, #0x2c]
	ldr r5, [sp, #0x30]
	ldmia r0, {r0, r1, r2}
	stmia r5, {r0, r1, r2}
	ldr r0, [sp, #0x34]
	ldr r5, [sp, #0x38]
	ldmia r0, {r0, r1, r2}
	stmia r5, {r0, r1, r2}
	ldr r0, [sp, #0x3c]
	ldr r5, [sp, #0x40]
	ldmia r0, {r0, r1, r2}
	stmia r5, {r0, r1, r2}
	ldr r0, =LargePiston__unknown2Table
	ldrh r1, [r0, r3]
	ldrh r0, [r10, #2]
	strh r1, [r9, #0x7c]
	strh r0, [r9, #0x7e]
	ldrh r0, [r10, #4]
	strh r0, [r9, #0x80]
	ldr r0, =0x021891C6
	ldrh r1, [r0, r3]
	ldr r0, [sp, #0x44]
	ldrh r0, [r0, #2]
	strh r1, [r9, #0x82]
	strh r0, [r9, #0x84]
	ldr r0, [sp, #0x44]
	ldrh r0, [r0, #4]
	strh r0, [r9, #0x86]
	ldrh r0, [r7, #2]
	cmp r0, #0x58
	bne _02167C34
	ldr r0, [r8, #0]
	add r0, r0, r6
	str r0, [r8]
	ldr r0, [lr]
	add r0, r0, r6
	str r0, [lr]
	ldr r0, [ip]
	add r0, r0, r6
	str r0, [ip]
	b _02167C58
_02167C34:
	ldr r0, [r4, #0x4f0]
	sub r0, r0, r6, asr #1
	str r0, [r4, #0x4f0]
	ldr r0, [r4, #0x520]
	sub r0, r0, r6, asr #1
	str r0, [r4, #0x520]
	ldr r0, [r4, #0x52c]
	sub r0, r0, r6, asr #1
	str r0, [r4, #0x52c]
_02167C58:
	mov r0, r4
	add sp, sp, #0x48
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}

// Runs what each of the two heads is doing, if anything.
NONMATCH_FUNC void LargePiston__State_2167CBC(LargePiston *work)
{
#ifdef NON_MATCHING
    if (work->state1 != NULL)
        work->state1(work);

    if (work->state2 != NULL)
        work->state2(work);
#else
// clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x510]
	cmp r1, #0
	beq _02167CD4
	blx r1
_02167CD4:
	ldr r1, [r4, #0x514]
	cmp r1, #0
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	blx r1
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// The first head, with the player on it: it sinks shaking, is shot out, stays shaking and goes back. field_51A is the
// step.
NONMATCH_FUNC void LargePiston__State1_2167CEC(LargePiston *work)
{
#ifdef NON_MATCHING
    switch (work->field_51A)
    {
        case 0:
            work->gameWork.objWork.userWork = StageTask__DecrementBySpeed(work->gameWork.objWork.userWork);
            if ((playerGameStatus.stageTimer & 1) != 0)
            {
                work->field_4F8[0].x = FX32_FROM_WHOLE(mtMathRandRepeat(8) - 3);
                work->field_4F8[0].y = FX32_FROM_WHOLE(mtMathRandRepeat(8) - 3);
            }

            if (work->gameWork.objWork.userWork == 0)
                work->field_51A++;
            break;

        case 1:
            work->dword4E0[0].x += work->dword564.x;
            work->dword4E0[0].y += work->dword564.y;
            work->dword4E0[0].z += work->dword564.z;
            if (work->dword4E0[0].z >= work->dword558.z)
            {
                work->dword4E0[0].x = work->dword558.x;
                work->dword4E0[0].y = work->dword558.y;
                work->dword4E0[0].z = work->dword558.z;
                work->field_51A++;
                work->gameWork.objWork.userWork = LARGEPISTON_HOLD_TIME;
            }
            break;

        case 2:
            if ((playerGameStatus.stageTimer & 1) != 0)
            {
                work->field_4F8[0].x = FX32_FROM_WHOLE(mtMathRandRepeat(8) - 3);
                work->field_4F8[0].y = FX32_FROM_WHOLE(mtMathRandRepeat(8) - 3);
            }

            work->gameWork.objWork.userWork--;
            if (work->gameWork.objWork.userWork == 0)
            {
                work->field_51A++;
                work->field_4F8[0].x = 0;
                work->field_4F8[0].y = 0;
            }
            break;

        case 3:
            work->dword4E0[0].x += work->dword570.x;
            work->dword4E0[0].y += work->dword570.y;
            work->dword4E0[0].z += work->dword570.z;
            if (work->dword4E0[0].z <= work->dword54C.z)
            {
                work->state1        = NULL;
                work->dword4E0[0].x = work->dword54C.x;
                work->dword4E0[0].y = work->dword54C.y;
                work->dword4E0[0].z = work->dword54C.z;
            }
            break;
    }
#else
// clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x500
	ldrsh r1, [r0, #0x1a]
	cmp r1, #3
	addls pc, pc, r1, lsl #2
	ldmia sp!, {r4, pc}
_02167D08: // jump table
	b _02167D18 // case 0
	b _02167DB0 // case 1
	b _02167E1C // case 2
	b _02167EB8 // case 3
_02167D18:
	ldr r0, [r4, #0x28]
	bl StageTask__DecrementBySpeed
	ldr r1, =playerGameStatus
	str r0, [r4, #0x28]
	ldr r0, [r1, #0xc]
	tst r0, #1
	beq _02167D90
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r0, [r3, #0]
	ldr r2, =0x3C6EF35F
	mla ip, r0, r1, r2
	mov r0, ip, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #7
	sub r0, r0, #3
	str ip, [r3]
	mov r0, r0, lsl #0xc
	str r0, [r4, #0x4f8]
	ldr r0, [r3, #0]
	mla r1, r0, r1, r2
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #7
	sub r0, r0, #3
	str r1, [r3]
	mov r0, r0, lsl #0xc
	str r0, [r4, #0x4fc]
_02167D90:
	ldr r0, [r4, #0x28]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	add r0, r4, #0x500
	ldrsh r1, [r0, #0x1a]
	add r1, r1, #1
	strh r1, [r0, #0x1a]
	ldmia sp!, {r4, pc}
_02167DB0:
	ldr r2, [r4, #0x4e0]
	ldr r1, [r4, #0x564]
	add r1, r2, r1
	str r1, [r4, #0x4e0]
	ldr r2, [r4, #0x4e4]
	ldr r1, [r4, #0x568]
	add r1, r2, r1
	str r1, [r4, #0x4e4]
	ldr r2, [r4, #0x4e8]
	ldr r1, [r4, #0x56c]
	add r2, r2, r1
	str r2, [r4, #0x4e8]
	ldr r1, [r4, #0x560]
	cmp r2, r1
	ldmltia sp!, {r4, pc}
	ldr r2, [r4, #0x558]
	mov r1, #0x10
	str r2, [r4, #0x4e0]
	ldr r2, [r4, #0x55c]
	str r2, [r4, #0x4e4]
	ldr r2, [r4, #0x560]
	str r2, [r4, #0x4e8]
	ldrsh r2, [r0, #0x1a]
	add r2, r2, #1
	strh r2, [r0, #0x1a]
	str r1, [r4, #0x28]
	ldmia sp!, {r4, pc}
_02167E1C:
	ldr r0, =playerGameStatus
	ldr r0, [r0, #0xc]
	tst r0, #1
	beq _02167E88
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r0, [r3, #0]
	ldr r2, =0x3C6EF35F
	mla ip, r0, r1, r2
	mov r0, ip, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #7
	sub r0, r0, #3
	str ip, [r3]
	mov r0, r0, lsl #0xc
	str r0, [r4, #0x4f8]
	ldr r0, [r3, #0]
	mla r1, r0, r1, r2
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #7
	sub r0, r0, #3
	str r1, [r3]
	mov r0, r0, lsl #0xc
	str r0, [r4, #0x4fc]
_02167E88:
	ldr r0, [r4, #0x28]
	subs r0, r0, #1
	str r0, [r4, #0x28]
	ldmneia sp!, {r4, pc}
	add r0, r4, #0x500
	ldrsh r2, [r0, #0x1a]
	mov r1, #0
	add r2, r2, #1
	strh r2, [r0, #0x1a]
	str r1, [r4, #0x4f8]
	str r1, [r4, #0x4fc]
	ldmia sp!, {r4, pc}
_02167EB8:
	ldr r1, [r4, #0x4e0]
	ldr r0, [r4, #0x570]
	add r0, r1, r0
	str r0, [r4, #0x4e0]
	ldr r1, [r4, #0x4e4]
	ldr r0, [r4, #0x574]
	add r0, r1, r0
	str r0, [r4, #0x4e4]
	ldr r1, [r4, #0x4e8]
	ldr r0, [r4, #0x578]
	add r1, r1, r0
	str r1, [r4, #0x4e8]
	ldr r0, [r4, #0x554]
	cmp r1, r0
	ldmgtia sp!, {r4, pc}
	mov r0, #0
	str r0, [r4, #0x510]
	ldr r0, [r4, #0x54c]
	str r0, [r4, #0x4e0]
	ldr r0, [r4, #0x550]
	str r0, [r4, #0x4e4]
	ldr r0, [r4, #0x554]
	str r0, [r4, #0x4e8]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// The second head, the one that pushes the player: it goes out, stays shaking and goes back. field_518 is the step.
NONMATCH_FUNC void LargePiston__State2_2167F28(LargePiston *work)
{
#ifdef NON_MATCHING
    VecFx32 position;

    switch (work->field_518)
    {
        case 0:
            work->dword4E0[1].x += work->dword534.x;
            work->dword4E0[1].y += work->dword534.y;
            work->dword4E0[1].z += work->dword534.z;
            if ((work->dword528.z < work->dword51C.z && work->dword4E0[1].z <= work->dword528.z)
                || (work->dword528.z >= work->dword51C.z && work->dword4E0[1].z >= work->dword528.z))
            {
                work->dword4E0[1].x = work->dword528.x;
                work->dword4E0[1].y = work->dword528.y;
                work->dword4E0[1].z = work->dword528.z;
                work->field_518++;
                work->gameWork.objWork.userTimer = LARGEPISTON_HOLD_TIME;

                position.x = work->gameWork.objWork.position.x + work->dword4E0[1].x + work->field_4F8[1].x;
                position.y = work->gameWork.objWork.position.y + work->dword4E0[1].y + work->field_4F8[1].y;
                position.z = work->gameWork.objWork.position.z + work->dword4E0[1].z + work->field_4F8[1].z;
                EffectPiston__Create(&position, &work->direction2);
            }
            break;

        case 1:
            if ((playerGameStatus.stageTimer & 1) != 0)
            {
                work->field_4F8[1].x = (mtMathRandRepeat(8) - 3) << 13;
                work->field_4F8[1].y = (mtMathRandRepeat(8) - 3) << 13;
            }

            work->gameWork.objWork.userTimer--;
            if (work->gameWork.objWork.userTimer <= 0)
            {
                work->field_518++;
                work->field_4F8[1].x = 0;
                work->field_4F8[1].y = 0;
            }
            break;

        case 2:
            work->dword4E0[1].x += work->dword540.x;
            work->dword4E0[1].y += work->dword540.y;
            work->dword4E0[1].z += work->dword540.z;
            if ((work->dword528.z < work->dword51C.z && work->dword4E0[1].z >= work->dword51C.z)
                || (work->dword528.z >= work->dword51C.z && work->dword4E0[1].z <= work->dword51C.z))
            {
                work->state2        = NULL;
                work->dword4E0[1].x = work->dword51C.x;
                work->dword4E0[1].y = work->dword51C.y;
                work->dword4E0[1].z = work->dword51C.z;
            }
            break;
    }
#else
// clang-format off
	stmdb sp!, {lr}
	sub sp, sp, #0xc
	mov r2, r0
	add r0, r2, #0x500
	ldrsh r0, [r0, #0x18]
	cmp r0, #0
	beq _02167F5C
	cmp r0, #1
	beq _0216804C
	cmp r0, #2
	beq _021680F4
	add sp, sp, #0xc
	ldmia sp!, {pc}
_02167F5C:
	ldr r1, [r2, #0x4ec]
	ldr r0, [r2, #0x534]
	add r0, r1, r0
	str r0, [r2, #0x4ec]
	ldr r1, [r2, #0x4f0]
	ldr r0, [r2, #0x538]
	add r0, r1, r0
	str r0, [r2, #0x4f0]
	ldr r1, [r2, #0x4f4]
	ldr r0, [r2, #0x53c]
	add r0, r1, r0
	str r0, [r2, #0x4f4]
	ldr r3, [r2, #0x524]
	ldr r1, [r2, #0x530]
	cmp r1, r3
	bge _02167FA8
	ldr r0, [r2, #0x4f4]
	cmp r0, r1
	ble _02167FBC
_02167FA8:
	cmp r1, r3
	ldrge r0, [r2, #0x4f4]
	cmpge r0, r1
	addlt sp, sp, #0xc
	ldmltia sp!, {pc}
_02167FBC:
	ldr r0, [r2, #0x528]
	add r1, r2, #0x17c
	str r0, [r2, #0x4ec]
	ldr r0, [r2, #0x52c]
	add r3, r2, #0x500
	str r0, [r2, #0x4f0]
	ldr r0, [r2, #0x530]
	mov ip, #0x10
	str r0, [r2, #0x4f4]
	ldrsh lr, [r3, #0x18]
	add r0, sp, #0
	add r1, r1, #0x400
	add lr, lr, #1
	strh lr, [r3, #0x18]
	str ip, [r2, #0x2c]
	ldr ip, [r2, #0x44]
	ldr r3, [r2, #0x4ec]
	ldr lr, [r2, #0x504]
	add r3, ip, r3
	add r3, lr, r3
	str r3, [sp]
	ldr ip, [r2, #0x48]
	ldr r3, [r2, #0x4f0]
	ldr lr, [r2, #0x508]
	add r3, ip, r3
	add r3, lr, r3
	str r3, [sp, #4]
	ldr ip, [r2, #0x4c]
	ldr r3, [r2, #0x4f4]
	ldr lr, [r2, #0x50c]
	add r2, ip, r3
	add r2, lr, r2
	str r2, [sp, #8]
	bl EffectPiston__Create
	add sp, sp, #0xc
	ldmia sp!, {pc}
_0216804C:
	ldr r0, =playerGameStatus
	ldr r0, [r0, #0xc]
	tst r0, #1
	beq _021680B8
	ldr ip, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r0, [ip]
	ldr r3, =0x3C6EF35F
	mla lr, r0, r1, r3
	mov r0, lr, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #7
	sub r0, r0, #3
	str lr, [ip]
	mov r0, r0, lsl #0xd
	str r0, [r2, #0x504]
	ldr r0, [ip]
	mla r1, r0, r1, r3
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #7
	sub r0, r0, #3
	str r1, [ip]
	mov r0, r0, lsl #0xd
	str r0, [r2, #0x508]
_021680B8:
	ldr r0, [r2, #0x2c]
	sub r0, r0, #1
	cmp r0, #0
	str r0, [r2, #0x2c]
	addgt sp, sp, #0xc
	ldmgtia sp!, {pc}
	add r0, r2, #0x500
	ldrsh r3, [r0, #0x18]
	mov r1, #0
	add sp, sp, #0xc
	add r3, r3, #1
	strh r3, [r0, #0x18]
	str r1, [r2, #0x504]
	str r1, [r2, #0x508]
	ldmia sp!, {pc}
_021680F4:
	ldr r1, [r2, #0x4ec]
	ldr r0, [r2, #0x540]
	add r0, r1, r0
	str r0, [r2, #0x4ec]
	ldr r1, [r2, #0x4f0]
	ldr r0, [r2, #0x544]
	add r0, r1, r0
	str r0, [r2, #0x4f0]
	ldr r1, [r2, #0x4f4]
	ldr r0, [r2, #0x548]
	add r0, r1, r0
	str r0, [r2, #0x4f4]
	ldr r1, [r2, #0x524]
	ldr r3, [r2, #0x530]
	cmp r3, r1
	bge _02168140
	ldr r0, [r2, #0x4f4]
	cmp r0, r1
	bge _0216815C
_02168140:
	cmp r3, r1
	addlt sp, sp, #0xc
	ldmltia sp!, {pc}
	ldr r0, [r2, #0x4f4]
	cmp r0, r1
	addgt sp, sp, #0xc
	ldmgtia sp!, {pc}
_0216815C:
	mov r0, #0
	str r0, [r2, #0x514]
	ldr r0, [r2, #0x51c]
	str r0, [r2, #0x4ec]
	ldr r0, [r2, #0x520]
	str r0, [r2, #0x4f0]
	ldr r0, [r2, #0x524]
	str r0, [r2, #0x4f4]
	add sp, sp, #0xc
	ldmia sp!, {pc}

// clang-format on
#endif
}

// The player lands on the first head: the piston takes him and shoots him out, further the longer it is.
NONMATCH_FUNC void LargePiston__OnDefend_2168194(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    LargePiston *work = (LargePiston *)rect2->parent;
    Player *player    = (Player *)rect1->parent;

    s32 length = MTM_MATH_CLIP(work->gameWork.mapObject->left, 0, LARGEPISTON_LENGTH_MAX);

    if (work == NULL || player == NULL)
        return;

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER || player->controlID != PLAYER_CONTROL_P1)
        return;

    fx32 velX;
    fx32 velY;
    fx32 velZ;
    fx32 delay;
    if (work->gameWork.mapObject->id == MAPOBJECT_88)
    {
        velX  = length * FLOAT_TO_FX32(1.5) + FLOAT_TO_FX32(7.0);
        delay = FX32_FROM_WHOLE(length);
        velY  = 0;
        velZ  = FLOAT_TO_FX32(12.0);
    }
    else
    {
        delay = FX32_FROM_WHOLE(length);
        velY  = -delay - FLOAT_TO_FX32(6.5);
        velX  = FLOAT_TO_FX32(10.0);
        velZ  = FLOAT_TO_FX32(9.0);
        if (work->gameWork.mapObject->id == MAPOBJECT_171)
            velX = -FLOAT_TO_FX32(10.0);
    }
    Player__Action_LargePiston1(player, &work->gameWork, velX, velY, velZ, delay);

    work->gameWork.objWork.userWork = LARGEPISTON_SINK_SPEED;
    work->field_51A                 = 0;
    work->dword4E0[0]               = work->dword54C;
    work->state1                    = LargePiston__State1_2167CEC;

    VecFx32 position;
    position.x = work->gameWork.objWork.position.x + work->dword4E0[0].x + work->field_4F8[0].x;
    position.y = work->gameWork.objWork.position.y + work->dword4E0[0].y + work->field_4F8[0].y;
    position.z = work->gameWork.objWork.position.z + work->dword4E0[0].z + work->field_4F8[0].z;
    EffectPiston__Create(&position, &work->direction1);

    Player__Action_AllowTrickCombos(player, &work->gameWork);
    PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_PISTON);
#else
// clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x14
	ldr r4, [r1, #0x1c]
	ldr r5, [r0, #0x1c]
	ldr r1, [r4, #0x340]
	ldrsb r3, [r1, #6]
	cmp r3, #0
	movlt r3, #0
	blt _021681C0
	cmp r3, #3
	movgt r3, #3
_021681C0:
	cmp r4, #0
	cmpne r5, #0
	addeq sp, sp, #0x14
	ldmeqia sp!, {r4, r5, pc}
	ldrh r0, [r5, #0]
	cmp r0, #1
	ldreqb r0, [r5, #0x5d1]
	cmpeq r0, #0
	addne sp, sp, #0x14
	ldmneia sp!, {r4, r5, pc}
	ldrh r1, [r1, #2]
	cmp r1, #0x58
	bne _02168210
	mov r0, #0x1800
	mul r0, r3, r0
	add r2, r0, #0x7000
	mov ip, r3, lsl #0xc
	mov r3, #0
	mov r0, #0xc000
	b _0216822C
_02168210:
	mov ip, r3, lsl #0xc
	rsb r0, ip, #0
	sub r3, r0, #0x6800
	mov r2, #0xa000
	mov r0, #0x9000
	cmp r1, #0xab
	subeq r2, r0, #0x13000
_0216822C:
	str r0, [sp]
	mov r0, r5
	mov r1, r4
	str ip, [sp, #4]
	bl Player__Action_LargePiston1
	mov r0, #0x8000
	str r0, [r4, #0x28]
	add r1, r4, #0x14c
	add r0, r4, #0x500
	mov r2, #0
	strh r2, [r0, #0x1a]
	add r0, r1, #0x400
	add r3, r4, #0x4e0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, =LargePiston__State1_2167CEC
	add r1, r4, #0x82
	str r0, [r4, #0x510]
	ldr r2, [r4, #0x44]
	ldr r0, [r4, #0x4e0]
	ldr r3, [r4, #0x4f8]
	add r0, r2, r0
	add r0, r3, r0
	str r0, [sp, #8]
	ldr r2, [r4, #0x48]
	ldr r0, [r4, #0x4e4]
	ldr r3, [r4, #0x4fc]
	add r0, r2, r0
	add r0, r3, r0
	str r0, [sp, #0xc]
	ldr r2, [r4, #0x4c]
	ldr r0, [r4, #0x4e8]
	ldr r3, [r4, #0x500]
	add r0, r2, r0
	add r2, r3, r0
	add r0, sp, #8
	add r1, r1, #0x500
	str r2, [sp, #0x10]
	bl EffectPiston__Create
	mov r0, r5
	mov r1, r4
	bl Player__Action_AllowTrickCombos
	mov r0, #0
	str r0, [sp]
	mov r1, #0x56
	str r1, [sp, #4]
	sub r1, r1, #0x57
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, pc}

// clang-format on
#endif
}

// The player, carried by the first head, meets the second head's box: he is thrown the other way.
NONMATCH_FUNC void LargePiston__OnDefend_2168300(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    LargePiston *work = (LargePiston *)rect2->parent;
    Player *player    = (Player *)rect1->parent;

    s32 length = MTM_MATH_CLIP(work->gameWork.mapObject->left, 0, LARGEPISTON_LENGTH_MAX);

    if (work == NULL || player == NULL)
        return;

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER || player->controlID != PLAYER_CONTROL_P1)
        return;

    if (player->objWork.state != (StageTaskState)Player__State_LargePiston1)
        return;

    fx32 velX;
    fx32 velY;
    fx32 velZ;
    fx32 delay;
    if (work->gameWork.mapObject->id == MAPOBJECT_88)
    {
        velX  = length * FLOAT_TO_FX32(1.5) + FLOAT_TO_FX32(7.0);
        velY  = 0;
        velZ  = -FLOAT_TO_FX32(9.0);
        delay = FX32_FROM_WHOLE(length);
    }
    else
    {
        delay = FX32_FROM_WHOLE(length);
        velY  = ((-delay - FLOAT_TO_FX32(6.5)) * FLOAT_TO_FX32(0.75)) >> FX32_SHIFT;
        velX  = -FLOAT_TO_FX32(7.5);
        velZ  = -FLOAT_TO_FX32(8.0);
        if (work->gameWork.mapObject->id == MAPOBJECT_171)
            velX = FLOAT_TO_FX32(7.5);
    }
    Player__Action_LargePiston2(player, &work->gameWork, velX, velY, velZ, delay);
    PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_PISTON);
#else
// clang-format off
	stmdb sp!, {r3, lr}
	sub sp, sp, #8
	ldr r1, [r1, #0x1c]
	ldr r0, [r0, #0x1c]
	ldr lr, [r1, #0x340]
	ldrsb ip, [lr, #6]
	cmp ip, #0
	movlt ip, #0
	blt _0216832C
	cmp ip, #3
	movgt ip, #3
_0216832C:
	cmp r1, #0
	cmpne r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, pc}
	ldrh r2, [r0, #0]
	cmp r2, #1
	ldreqb r2, [r0, #0x5d1]
	cmpeq r2, #0
	addne sp, sp, #8
	ldmneia sp!, {r3, pc}
	ldr r3, [r0, #0xf4]
	ldr r2, =Player__State_LargePiston1
	cmp r3, r2
	addne sp, sp, #8
	ldmneia sp!, {r3, pc}
	ldrh lr, [lr, #2]
	cmp lr, #0x58
	bne _02168390
	mov r2, #0x1800
	mul r2, ip, r2
	mov r3, #0
	add r2, r2, #0x7000
	sub lr, r3, #0x9000
	mov ip, ip, lsl #0xc
	b _021683BC
_02168390:
	mov ip, ip, lsl #0xc
	rsb r2, ip, #0
	sub r2, r2, #0x6800
	add r3, r2, r2, lsl #1
	mov r2, #0x7800
	mov r3, r3, lsl #0xa
	rsb r2, r2, #0
	cmp lr, #0xab
	sub lr, r2, #0x800
	mov r3, r3, asr #0xc
	moveq r2, #0x7800
_021683BC:
	str lr, [sp]
	str ip, [sp, #4]
	bl Player__Action_LargePiston2
	mov ip, #0x56
	sub r1, ip, #0x57
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, ip}
	bl PlaySfxEx
	add sp, sp, #8
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// The player reaches the third box on his way: the second head starts to move.
NONMATCH_FUNC void LargePiston__OnDefend_21683F0(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    LargePiston *work = (LargePiston *)rect2->parent;
    Player *player    = (Player *)rect1->parent;

    if (work == NULL || player == NULL)
        return;

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER || player->controlID != PLAYER_CONTROL_P1)
        return;

    if (player->objWork.state != (StageTaskState)Player__State_LargePiston1 || work->state2 != NULL)
        return;

    work->gameWork.objWork.userTimer = 0;
    work->field_518                  = 0;
    work->dword4E0[1]                = work->dword51C;
    work->state2                     = LargePiston__State2_2167F28;
#else
// clang-format off
	ldr r3, [r1, #0x1c]
	ldr r1, [r0, #0x1c]
	cmp r3, #0
	cmpne r1, #0
	bxeq lr
	ldrh r0, [r1, #0]
	cmp r0, #1
	ldreqb r0, [r1, #0x5d1]
	cmpeq r0, #0
	bxne lr
	ldr r1, [r1, #0xf4]
	ldr r0, =Player__State_LargePiston1
	cmp r1, r0
	ldreq r0, [r3, #0x514]
	cmpeq r0, #0
	bxne lr
	mov ip, #0
	add r1, r3, #0x11c
	add r2, r3, #0xec
	str ip, [r3, #0x2c]
	add r0, r3, #0x500
	strh ip, [r0, #0x18]
	add r0, r1, #0x400
	add ip, r2, #0x400
	ldmia r0, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	ldr r0, =LargePiston__State2_2167F28
	str r0, [r3, #0x514]
	bx lr

// clang-format on
#endif
}

// Draws the two heads of the piston, and on a wall the sprite of its housing.
NONMATCH_FUNC void LargePiston__Draw(void)
{
#ifdef NON_MATCHING
    LargePiston *work = TaskGetWorkCurrent(LargePiston);

    OBS_ACTION3D_NN_WORK *aniModel  = work->gameWork.objWork.obj_3d;
    OBS_ACTION2D_BAC_WORK *aniSprite = work->gameWork.objWork.obj_2d;

    u32 displayFlag = work->gameWork.objWork.displayFlag;
    if (work->gameWork.mapObject->id != MAPOBJECT_88)
    {
        displayFlag |= DISPLAY_FLAG_LOCK_LIGHT_DIR;
        if (work->gameWork.mapObject->id == MAPOBJECT_171)
            displayFlag |= DISPLAY_FLAG_FLIP_X;
    }

    VecFx32 position = work->gameWork.objWork.position;
    position.x += work->dword4E0[0].x + work->field_4F8[0].x;
    position.y += work->dword4E0[0].y + work->field_4F8[0].y;
    position.z += work->dword4E0[0].z + work->field_4F8[0].z;

    work->aniPiston3D.ani.work.scale.x = LARGEPISTON_HEAD1_SCALE;
    work->aniPiston3D.ani.work.scale.y = LARGEPISTON_HEAD1_SCALE;
    work->aniPiston3D.ani.work.scale.z = LARGEPISTON_HEAD1_SCALE;
    StageTask__Draw3DEx(&aniModel->ani.work, &position, &work->direction1, &work->gameWork.objWork.scale, &displayFlag, NULL, NULL, NULL);

    if (work->gameWork.mapObject->id != MAPOBJECT_88)
    {
        aniSprite->ani.flags |= ANIMATORSPRITEDS_FLAG_DISABLE_A;
        StageTask__Draw2DEx(&aniSprite->ani, &position, NULL, NULL, &displayFlag, NULL, NULL);
    }

    if (work->dword4E0[1].z >= LARGEPISTON_HEAD2_DRAW_LIMIT)
        return;

    position = work->gameWork.objWork.position;
    position.x += work->dword4E0[1].x + work->field_4F8[1].x;
    position.y += work->dword4E0[1].y + work->field_4F8[1].y;
    position.z += work->dword4E0[1].z + work->field_4F8[1].z;

    work->aniPiston3D.ani.work.scale.x = LARGEPISTON_HEAD2_SCALE;
    work->aniPiston3D.ani.work.scale.y = LARGEPISTON_HEAD2_SCALE;
    work->aniPiston3D.ani.work.scale.z = LARGEPISTON_HEAD2_SCALE;
    StageTask__Draw3DEx(&aniModel->ani.work, &position, &work->direction2, &work->gameWork.objWork.scale, &displayFlag, NULL, NULL, NULL);
#else
// clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #0x20
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r5, [r4, #0x12c]
	ldr r6, [r4, #0x128]
	ldr r1, [r4, #0x20]
	str r1, [sp, #0x10]
	ldr r0, [r4, #0x340]
	ldrh r0, [r0, #2]
	cmp r0, #0x58
	beq _021684B8
	orr r1, r1, #0x800
	str r1, [sp, #0x10]
	ldr r0, [r4, #0x340]
	ldrh r0, [r0, #2]
	cmp r0, #0xab
	orreq r0, r1, #1
	streq r0, [sp, #0x10]
_021684B8:
	add r0, r4, #0x44
	add r3, sp, #0x14
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r4, #0x4e0]
	ldr r0, [r4, #0x4f8]
	ldr r2, [sp, #0x14]
	add r0, r1, r0
	add r0, r2, r0
	str r0, [sp, #0x14]
	ldr r1, [r4, #0x4e4]
	ldr r0, [r4, #0x4fc]
	ldr r2, [sp, #0x18]
	add r0, r1, r0
	add r0, r2, r0
	str r0, [sp, #0x18]
	ldr r1, [r4, #0x4e8]
	ldr r0, [r4, #0x500]
	ldr r2, [sp, #0x1c]
	add r0, r1, r0
	add r0, r2, r0
	str r0, [sp, #0x1c]
	ldr r1, =0x00003A13
	add r2, r4, #0x82
	str r1, [r4, #0x37c]
	str r1, [r4, #0x380]
	str r1, [r4, #0x384]
	add r0, sp, #0x10
	str r0, [sp]
	mov ip, #0
	str ip, [sp, #4]
	str ip, [sp, #8]
	mov r1, r3
	mov r0, r5
	str ip, [sp, #0xc]
	add r2, r2, #0x500
	add r3, r4, #0x38
	bl StageTask__Draw3DEx
	ldr r0, [r4, #0x340]
	ldrh r0, [r0, #2]
	cmp r0, #0x58
	beq _0216858C
	ldr r0, [r6, #0x64]
	mov r2, #0
	orr r1, r0, #1
	str r1, [r6, #0x64]
	add r0, sp, #0x10
	stmia sp, {r0, r2}
	add r1, sp, #0x14
	mov r0, r6
	mov r3, r2
	str r2, [sp, #8]
	bl StageTask__Draw2DEx
_0216858C:
	ldr r0, [r4, #0x4f4]
	cmp r0, #0xc0000
	addge sp, sp, #0x20
	ldmgeia sp!, {r4, r5, r6, pc}
	add r0, r4, #0x44
	add r3, sp, #0x14
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r4, #0x4ec]
	ldr r0, [r4, #0x504]
	ldr r2, [sp, #0x14]
	add r0, r1, r0
	add r0, r2, r0
	str r0, [sp, #0x14]
	ldr r1, [r4, #0x4f0]
	ldr r0, [r4, #0x508]
	ldr r2, [sp, #0x18]
	add r0, r1, r0
	add r0, r2, r0
	str r0, [sp, #0x18]
	ldr r1, [r4, #0x4f4]
	ldr r0, [r4, #0x50c]
	ldr r2, [sp, #0x1c]
	add r0, r1, r0
	add r0, r2, r0
	str r0, [sp, #0x1c]
	ldr r1, =0x00002A3C
	add r2, r4, #0x17c
	str r1, [r4, #0x37c]
	str r1, [r4, #0x380]
	str r1, [r4, #0x384]
	add r0, sp, #0x10
	str r0, [sp]
	mov r6, #0
	str r6, [sp, #4]
	str r6, [sp, #8]
	mov r1, r3
	mov r0, r5
	add r2, r2, #0x400
	add r3, r4, #0x38
	str r6, [sp, #0xc]
	bl StageTask__Draw3DEx
	add sp, sp, #0x20
	ldmia sp!, {r4, r5, r6, pc}

// clang-format on
#endif
}