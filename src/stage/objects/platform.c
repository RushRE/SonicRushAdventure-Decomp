#include <stage/objects/platform.h>
#include <game/game/gameState.h>
#include <game/stage/gameSystem.h>
#include <game/object/objectManager.h>
#include <game/object/obj.h>
#include <game/graphics/oamSystem.h>
#include <game/audio/spatialAudio.h>

// --------------------
// MAPOBJECT PARAMS
// --------------------

#define mapObjectParam_startX mapObject->left
#define mapObjectParam_startY mapObject->top
#define mapObjectParam_sizeX  mapObject->width
#define mapObjectParam_sizeY  mapObject->height

// --------------------
// VARIABLES
// --------------------

static s16 sActiveInstanceCount;
static u32 sUnknownValue;

// --------------------
// FUNCTIONS
// --------------------

Platform *Platform__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type)
{
    static u8 collisionTable[] = { 0, 1, 2, 0, 0, 3, 0, 0 };
    static u16 animTable[]     = { 0, 1, 2, 3, 0, 4, 0 };
    static u16 spriteTable[]   = { 0x10, 0x18, 0x20, 0x10, 0x10, 8, 0x10 };

    Task *task;
    Platform *work;

    size_t workSize = sizeof(Platform);
    if ((s32)mapObject->id == MAPOBJECT_190 || mapObject->id == MAPOBJECT_191)
        workSize = sizeof(Platform2);

#ifdef RUSH_DEBUG
    task = TaskCreate_(StageTask_Main, Platform__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x10F6, TASK_GROUP(2), workSize, "Platform");
#else
    task = TaskCreate_(StageTask_Main, Platform__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x10F6, TASK_GROUP(2), workSize);
#endif
    if (task == HeapNull)
        return NULL;

    work = TaskGetWork(task, Platform);
    MI_CpuFill8(work, 0, workSize);

    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;

    u32 platformType;
    if (mapObject->id == MAPOBJECT_329)
    {
        platformType = 6;
    }
    else if (mapObject->id == MAPOBJECT_190)
    {
        platformType = 3;
    }
    else if (mapObject->id == MAPOBJECT_332)
    {
        platformType = 5;
    }
    else
    {
        platformType = mapObject->id - MAPOBJECT_187;
    }

    volatile MapObject *mapObjectCopy = mapObject;
    switch (mapObjectCopy->id)
    {
        case MAPOBJECT_191:
            ObjObjectAction2dBACLoad(&work->gameWork.objWork, &work->gameWork.animator, "/act/ac_gmk_land.bac", GetObjectDataWork(OBJDATAWORK_74), gGameArchiveStage,
                                     OBJ_DATA_GFX_NONE);
            break;

        default:
            ObjObjectAction2dBACLoad(&work->gameWork.objWork, &work->gameWork.animator, "/act/ac_gmk_land.bac", GetObjectDataWork(OBJDATAWORK_73), gGameArchiveStage,
                                     OBJ_DATA_GFX_NONE);
            break;
    }
    ObjObjectActionAllocSprite(&work->gameWork.objWork, spriteTable[platformType], GetObjectSpriteRef(2 * platformType + OBJDATAWORK_75));
    ObjActionAllocSpritePalette(&work->gameWork.objWork, 0, 74);
    StageTask__SetAnimatorOAMOrder(&work->gameWork.objWork, SPRITE_ORDER_23);
    StageTask__SetAnimatorPriority(&work->gameWork.objWork, SPRITE_PRIORITY_2);
    StageTask__SetAnimation(&work->gameWork.objWork, animTable[platformType]);

    work->gameWork.collisionObject.work.parent    = &work->gameWork.objWork;
    work->gameWork.collisionObject.work.diff_data = StageTask__DefaultDiffData;
    if ((mapObject->flags & 0x80) == 0 && mapObject->id != MAPOBJECT_189)
        work->gameWork.collisionObject.work.attr = 1;

    switch (collisionTable[platformType])
    {
        case 0:
            work->gameWork.collisionObject.work.width  = 48;
            work->gameWork.collisionObject.work.height = 24;
            work->gameWork.collisionObject.work.ofst_x = -24;
            work->gameWork.collisionObject.work.ofst_y = -11;
            if (work->gameWork.collisionObject.work.attr_data != NULL)
            {
                work->gameWork.collisionObject.work.height = 8;
                work->gameWork.collisionObject.work.ofst_y += 4;
            }
            break;

        case 1:
            work->gameWork.collisionObject.work.width  = 96;
            work->gameWork.collisionObject.work.height = 24;
            work->gameWork.collisionObject.work.ofst_x = -48;
            work->gameWork.collisionObject.work.ofst_y = -11;
            break;

        case 2:
            work->gameWork.collisionObject.work.width  = 48;
            work->gameWork.collisionObject.work.height = 48;
            work->gameWork.collisionObject.work.ofst_x = -24;
            work->gameWork.collisionObject.work.ofst_y = -23;
            break;

        case 3:
            work->gameWork.collisionObject.work.width  = 32;
            work->gameWork.collisionObject.work.height = 32;
            work->gameWork.collisionObject.work.ofst_x = -16;
            work->gameWork.collisionObject.work.ofst_y = -15;
            break;
    }

    if (mapObject->id == MAPOBJECT_193)
    {
        if (sActiveInstanceCount == 0 && sUnknownValue == 0)
            sUnknownValue = playerGameStatus.stageTimer;

        sActiveInstanceCount++;
    }

    if (Player__UseUpsideDownGravity(work->gameWork.objWork.position.x, work->gameWork.objWork.position.y))
    {
        work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_Y;
        work->gameWork.collisionObject.work.ofst_y -= 2;
    }

    work->gameWork.objWork.sequencePlayerPtr = AllocSndHandle();

    if (mapObject->id != MAPOBJECT_191 && mapObject->id != MAPOBJECT_193 && mapObject->id != MAPOBJECT_329)
    {
        Platform__Action_Init(work);
        SetTaskState(&work->gameWork.objWork, Platform__State_Move);
    }

    return work;
}

void Platform__Destructor(Task *task)
{
    Platform *work = TaskGetWork(task, Platform);

    work->gameWork.objWork.collisionObj = NULL;

    if (work->gameWork.mapObject->id == MAPOBJECT_193)
    {
        if (sActiveInstanceCount != 0)
            sActiveInstanceCount--;

        if (sActiveInstanceCount == 0)
            sUnknownValue = 0;
    }

    GameObject__Destructor(task);
}

void Platform__State_Move(Platform *work)
{
    StageTaskCollisionWork *collisionObj = work->gameWork.objWork.collisionObj;

    if (work->gameWork.objWork.userWork < 30)
        Platform__HandleMovement(work);

    if (collisionObj->work.riderObj != NULL && (Platform *)collisionObj->work.riderObj->rideObj == work)
    {
        work->gameWork.flags |= 1;

        if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_Y) != 0)
            work->gameWork.objWork.offset.y = -FLOAT_TO_FX32(2.0);
        else
            work->gameWork.objWork.offset.y = FLOAT_TO_FX32(2.0);
    }

    if (((work->gameWork.mapObject->flags & 0x40) != 0 || work->gameWork.mapObject->id == MAPOBJECT_190) && (work->gameWork.flags & 1) != 0)
    {
        work->gameWork.objWork.userWork++;
        if (work->gameWork.objWork.userWork == 30)
        {
            if (work->gameWork.mapObject->id == MAPOBJECT_190)
            {
                Platform__Action_Collapse(work);
            }
            else
            {
                work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
                work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
                work->gameWork.objWork.prevPosition.x = work->gameWork.objWork.position.x;
                work->gameWork.objWork.prevPosition.y = work->gameWork.objWork.position.y;
                SetTaskState(&work->gameWork.objWork, NULL);
            }
        }
    }
}

void Platform__Action_Init(Platform *work)
{
    work->gameWork.objWork.prevPosition.x = FX32_TO_WHOLE(work->gameWork.objWork.position.x) + work->gameWork.mapObjectParam_startX + (work->gameWork.mapObjectParam_sizeX >> 1);
    work->gameWork.objWork.prevPosition.y = FX32_TO_WHOLE(work->gameWork.objWork.position.y) + work->gameWork.mapObjectParam_startY + (work->gameWork.mapObjectParam_sizeY >> 1);

    if ((work->gameWork.mapObjectParam_sizeX | work->gameWork.mapObjectParam_sizeY) != 0)
    {
        s32 size;
        fx32 curPos;
        fx32 prevPos;
        if (work->gameWork.mapObjectParam_sizeY < (u32)work->gameWork.mapObjectParam_sizeX)
        {
            size    = work->gameWork.mapObjectParam_sizeX >> 1;
            curPos  = FX32_TO_WHOLE(work->gameWork.objWork.position.x);
            prevPos = work->gameWork.objWork.prevPosition.x;
        }
        else
        {
            size    = work->gameWork.mapObjectParam_sizeY >> 1;
            curPos  = FX32_TO_WHOLE(work->gameWork.objWork.position.y);
            prevPos = work->gameWork.objWork.prevPosition.y;
        }

        u16 i = 0x300;
        for (; i > 0x100; i -= 4)
        {
            if (prevPos + FX32_TO_WHOLE(size * SinFX((u16)(s32)(u16)(s32)(i << 6))) > curPos)
                break;
        }

        work->gameWork.objWork.userTimer = i;
        work->gameWork.objWork.userTimer -= (s16)((work->gameWork.mapObject->flags & 0x30) >> 4 << 8);
        work->gameWork.objWork.userTimer &= 0x3FFF;
    }
}

void Platform__HandleMovement(Platform *work)
{
    fx32 moveX;
    fx32 moveY;
    u8 spd    = (work->gameWork.mapObject->flags & 7);
    u16 timer = work->gameWork.objWork.userTimer;

    fx32 centerX = work->gameWork.objWork.prevPosition.x;
    fx32 centerY = work->gameWork.objWork.prevPosition.y;

    s16 sizeX = work->gameWork.mapObject->width >> 1;
    s16 sizeY = work->gameWork.mapObject->height >> 1;

    if (spd)
    {
        timer = (u16)(((playerGameStatus.stageTimer * spd) + timer) & 0x3FF);
    }
    else
    {
        timer = (u16)(((playerGameStatus.stageTimer + (timer >> 2)) & 0xFF) << 2);
    }

    if ((work->gameWork.mapObject->flags & 8) != 0)
    {
        moveX = FX32_FROM_WHOLE(centerX + FX32_TO_WHOLE(sizeX * SinFX((s32)(u16)((timer << 6) + 0x8000))));
        moveY = FX32_FROM_WHOLE(centerY + FX32_TO_WHOLE(sizeY * SinFX((s32)(u16)(timer << 6))));
    }
    else
    {
        moveX = FX32_FROM_WHOLE(centerX + FX32_TO_WHOLE(sizeX * SinFX((s32)(u16)(timer << 6))));
        moveY = FX32_FROM_WHOLE(centerY + FX32_TO_WHOLE(sizeY * SinFX((s32)(u16)(timer << 6))));
    }

    work->gameWork.objWork.move.x     = moveX - work->gameWork.objWork.position.x;
    work->gameWork.objWork.move.y     = moveY - work->gameWork.objWork.position.y;
    work->gameWork.objWork.position.x = moveX;
    work->gameWork.objWork.position.y = moveY;
}

void Platform__Action_Collapse(Platform *work)
{
    work->gameWork.animator.ani.work.flags &= ~ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK;
    work->gameWork.objWork.userTimer = 0;

    PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_COLLAPSE);
    ProcessSpatialSfx(work->gameWork.objWork.sequencePlayerPtr, &work->gameWork.objWork.position);

    SetTaskState(&work->gameWork.objWork, Platform__State_Collapse);
    SetTaskOutFunc(&work->gameWork.objWork, Platform__Draw_Collapse);
}

NONMATCH_FUNC void Platform__State_Collapse(Platform2 *work)
{
    // https://decomp.me/scratch/xPfQt -> 67.24%
#ifdef NON_MATCHING
    work->gameWork.objWork.userTimer++;

    s8 top   = 8;
    s8 width = 10;
    if (work->gameWork.mapObject->id == MAPOBJECT_191)
    {
        if (work->gameWork.mapObjectParam_startY != 0)
            top = work->gameWork.mapObjectParam_startY;

        if (work->gameWork.mapObjectParam_sizeX != 0)
            width = work->gameWork.mapObjectParam_sizeX;
    }

    if (work->gameWork.objWork.collisionObj->work.riderObj != NULL && (Platform2 *)work->gameWork.objWork.collisionObj->work.riderObj->rideObj == work)
    {
        if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_Y) != 0)
            work->gameWork.objWork.offset.y = -FLOAT_TO_FX32(2.0);
        else
            work->gameWork.objWork.offset.y = FLOAT_TO_FX32(2.0);
    }

    s32 timer = work->gameWork.objWork.userTimer;

    // the three rows from the bottom up, and each from its right end: each block falls a little after the one before
    u8 order = 0;
    for (s32 row = 2; row >= 0; row--)
    {
        for (s32 column = 2; column >= 0; column--)
        {
            s32 blockTime = order * top - (3 - row) * width;
            if (blockTime < timer)
            {
                // stored before the limit, as the original does
                *(vs32 *)&work->fallPosition[row][column].y += work->fallVelocity[row][column].y;
                work->fallPosition[row][column].y = MTM_MATH_CLIP(work->fallPosition[row][column].y, -FLOAT_TO_FX32(4096.0), FLOAT_TO_FX32(4096.0));

                work->fallVelocity[row][column].y = ObjSpdUpSet(work->fallVelocity[row][column].y, 32 * (timer - blockTime) + 128, FLOAT_TO_FX32(48.0));
            }

            order++;
        }
    }

    if (work->fallPosition[0][0].y != 0)
    {
        work->gameWork.collisionObject.work.parent = NULL;
    }
    else if (work->fallPosition[0][1].y != 0)
    {
        work->gameWork.collisionObject.work.width  = 16;
        work->gameWork.collisionObject.work.ofst_x = -8;
    }
    else if (work->fallPosition[0][2].y != 0)
    {
        work->gameWork.collisionObject.work.width  = 32;
        work->gameWork.collisionObject.work.ofst_x = -16;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #8
	str r0, [sp]
	ldr r0, [r0, #0x2c]
	mov r8, #8
	add r1, r0, #1
	ldr r0, [sp]
	str r1, [r0, #0x2c]
	ldr r1, [r0, #0x340]
	mov r0, #0xa
	str r0, [sp, #4]
	ldrh r0, [r1, #2]
	cmp r0, #0xbf
	bne _02175A60
	ldrsb r0, [r1, #7]
	cmp r0, #0
	movne r8, r0
	ldrb r0, [r1, #8]
	cmp r0, #0
	movne r0, r0, lsl #0x18
	movne r0, r0, asr #0x18
	strne r0, [sp, #4]
_02175A60:
	ldr r0, [sp]
	ldr r0, [r0, #0x13c]
	ldr r0, [r0, #4]
	cmp r0, #0
	beq _02175AA8
	ldr r1, [r0, #0x114]
	ldr r0, [sp]
	cmp r1, r0
	bne _02175AA8
	ldr r0, [r0, #0x20]
	mov r1, #0x2000
	tst r0, #2
	ldreq r0, [sp]
	streq r1, [r0, #0x54]
	beq _02175AA8
	ldr r0, [sp]
	rsb r1, r1, #0
	str r1, [r0, #0x54]
_02175AA8:
	mov r0, #3
	sub r1, r0, #1
	ldr r0, [sp]
	and r7, r1, #0xff
	ldr r6, [r0, #0x2c]
	mov r5, #0
_02175AC0:
	ldr r0, [sp, #4]
	rsb r1, r7, #3
	mul r9, r1, r0
	mov r0, #3
	sub r0, r0, #1
	and r10, r0, #0xff
	ldr r0, [sp]
	add r1, r7, r7, lsl #1
	add r4, r0, r1, lsl #3
	mov r11, #0xff000000
_02175AE8:
	mul r0, r5, r8
	sub r3, r0, r9
	cmp r3, r6
	bge _02175B48
	add r2, r4, r10, lsl #3
	ldr r1, [r2, #0x368]
	ldr r0, [r2, #0x3b0]
	add r0, r1, r0
	str r0, [r2, #0x368]
	cmp r0, #0xff000000
	movlt r0, r11
	blt _02175B20
	cmp r0, #0x1000000
	movgt r0, #0x1000000
_02175B20:
	sub r1, r6, r3
	add r2, r4, r10, lsl #3
	mov r1, r1, lsl #5
	str r0, [r2, #0x368]
	ldr r0, [r2, #0x3b0]
	add r1, r1, #0x80
	mov r2, #0x30000
	bl ObjSpdUpSet
	add r1, r4, r10, lsl #3
	str r0, [r1, #0x3b0]
_02175B48:
	add r1, r5, #1
	sub r0, r10, #1
	cmp r10, #0
	and r5, r1, #0xff
	and r10, r0, #0xff
	bne _02175AE8
	sub r0, r7, #1
	cmp r7, #0
	and r7, r0, #0xff
	bne _02175AC0
	ldr r0, [sp]
	ldr r0, [r0, #0x368]
	cmp r0, #0
	beq _02175B94
	ldr r0, [sp]
	mov r1, #0
	str r1, [r0, #0x2d8]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_02175B94:
	ldr r0, [sp]
	ldr r0, [r0, #0x370]
	cmp r0, #0
	beq _02175BCC
	ldr r0, [sp]
	mov r1, #0x10
	add r0, r0, #0x300
	strh r1, [r0, #8]
	ldr r0, [sp]
	sub r1, r1, #0x18
	add r0, r0, #0x200
	strh r1, [r0, #0xf0]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_02175BCC:
	ldr r0, [sp]
	ldr r0, [r0, #0x378]
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, [sp]
	mov r1, #0x20
	add r0, r0, #0x300
	strh r1, [r0, #8]
	ldr r0, [sp]
	sub r1, r1, #0x30
	add r0, r0, #0x200
	strh r1, [r0, #0xf0]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}

NONMATCH_FUNC void Platform__Draw_Collapse(void)
{
#ifdef NON_MATCHING
    Platform2 *work = TaskGetWorkCurrent(Platform2);

    StageTask__Draw2D(&work->gameWork.objWork, &work->gameWork.animator.ani);

    for (fx32 e = 0; e < GRAPHICS_ENGINE_COUNT; e++)
    {
        Vec2Fx32 *pos = (Vec2Fx32 *)work->fallPosition;

        GXOamAttr *sprite = work->gameWork.animator.ani.firstSprite[e];
        s16 spriteX       = work->gameWork.animator.ani.position[e].x;
        s16 spriteY       = work->gameWork.animator.ani.position[e].y;

        for (s32 i = 0; i < 9 && sprite != NULL; i++, pos++)
        {
            s32 column = FX_DivS32(i, 3);
            fx32 fallX = pos->x; // both are read after the division, before the remainder
            fx32 fallY = pos->y;

            s16 drawX = spriteX + FX32_TO_WHOLE(fallX) + 16 * column - 24;
            s16 drawY = spriteY + FX32_TO_WHOLE(fallY) + 8 * FX_ModS32(i, 3) - 12;

            vu16 *oam = &sprite->attr0; // attr0 and attr1 are read and written whole, as the original does

            s16 x;
            s16 y;
            if (drawX + 16 >= 0 && drawX < HW_LCD_WIDTH && drawY + 8 >= 0 && drawY < HW_LCD_HEIGHT)
            {
                x = FX32_TO_WHOLE(pos->x) + (oam[1] & 0x1FF);
                y = FX32_TO_WHOLE(fallY) + (oam[0] & 0xFF);
            }
            else
            {
                x = 0;
                y = HW_LCD_HEIGHT; // just below the screen
            }

            oam[1] = (oam[1] & ~0x1FF) | (x & 0x1FF); // the X of the sprite, 9 bits
            oam[0] = (oam[0] & ~0xFF) | (y & 0xFF);   // its Y, 8 bits

            sprite = OAMSystem__Func_207D624(e, sprite);
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x10
	bl GetCurrentTaskWork_
	add r1, r0, #0x168
	str r0, [sp, #0xc]
	str r1, [sp, #8]
	bl StageTask__Draw2D
	mov r9, #0
_02175C28:
	ldr r0, [sp, #8]
	mov r11, #0x200
	add r1, r0, r9, lsl #2
	ldr r0, [sp, #0xc]
	ldr r5, [r1, #0x94]
	add r8, r0, #0x364
	ldrsh r0, [r1, #0x68]
	mov r6, #0
	rsb r11, r11, #0
	str r0, [sp, #4]
	ldrsh r0, [r1, #0x6a]
	str r0, [sp]
	b _02175D64
_02175C5C:
	mov r0, r6
	mov r1, #3
	bl FX_DivS32
	ldmia r8, {r2, r4}
	ldr r1, [sp, #4]
	mov r10, r4, asr #0xc
	add r1, r1, r2, asr #12
	add r0, r1, r0, lsl #4
	sub r0, r0, #0x18
	mov r0, r0, lsl #0x10
	mov r7, r0, asr #0x10
	mov r0, r6
	mov r1, #3
	bl FX_ModS32
	ldr r1, [sp]
	add r1, r1, r4, asr #12
	add r0, r1, r0, lsl #3
	sub r0, r0, #0xc
	mov r0, r0, lsl #0x10
	mov r1, r0, asr #0x10
	adds r0, r7, #0x10
	bmi _02175CCC
	cmp r7, #0x100
	bge _02175CCC
	adds r0, r1, #8
	bmi _02175CCC
	cmp r1, #0xc0
	blt _02175CD8
_02175CCC:
	mov r1, #0
	mov r2, #0xc0
	b _02175D20
_02175CD8:
	ldrh r1, [r5, #0]
	mov r0, r10, lsl #0x10
	ldrh r4, [r5, #2]
	mov r2, r0, asr #0x10
	ldr r0, =0x000001FF
	and r1, r1, #0xff
	mov r1, r1, lsl #0x10
	and r0, r4, r0
	ldr r3, [r8, #0]
	add r2, r2, r1, asr #16
	mov r1, r3, lsl #4
	mov r0, r0, lsl #0x10
	mov r1, r1, asr #0x10
	add r0, r1, r0, asr #16
	mov r0, r0, lsl #0x10
	mov r1, r0, asr #0x10
	mov r0, r2, lsl #0x10
	mov r2, r0, asr #0x10
_02175D20:
	ldrh r4, [r5, #2]
	ldr r0, =0x000001FF
	and r2, r2, #0xff
	and r3, r1, r0
	and r4, r4, r11
	orr r3, r4, r3
	strh r3, [r5, #2]
	ldrh r3, [r5, #0]
	mov r0, r9
	mov r1, r5
	bic r3, r3, #0xff
	orr r2, r3, r2
	strh r2, [r5]
	bl OAMSystem__Func_207D624
	mov r5, r0
	add r6, r6, #1
	add r8, r8, #8
_02175D64:
	cmp r6, #9
	bge _02175D74
	cmp r5, #0
	bne _02175C5C
_02175D74:
	add r9, r9, #1
	cmp r9, #2
	blt _02175C28
	add sp, sp, #0x10
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}