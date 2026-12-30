#include <stage/objects/truck.h>
#include <game/object/objectManager.h>
#include <game/object/obj.h>
#include <game/stage/gameSystem.h>
#include <game/game/gameState.h>
#include <game/math/akMath.h>
#include <game/graphics/screenShake.h>
#include <stage/objects/itembox.h>
#include <stage/effects/explosion.h>
#include <stage/effects/truckJewel.h>

// --------------------
// VARIABLES
// --------------------

NOT_DECOMPILED void *Truck__byte_21885A4;
NOT_DECOMPILED void *Truck__stru_21885AA;
NOT_DECOMPILED void *Truck__stru_21885B0;
NOT_DECOMPILED void *Truck__stru_21885BC;
NOT_DECOMPILED void *Truck__stru_21885DC;
NOT_DECOMPILED void *Truck__TruckJewelPositionTable;
NOT_DECOMPILED void *Truck__stru_218866C;
NOT_DECOMPILED void *Truck__TruckJewelTypeTable;
NOT_DECOMPILED void *Truck__TruckJewelFlagTable;

NOT_DECOMPILED void * Truck__stru_21895C0;

NOT_DECOMPILED void *aActAcGmkTruckB_0;
NOT_DECOMPILED void *aModGmkTruckNsb;
NOT_DECOMPILED void *aActAcItmRing3d_0;
NOT_DECOMPILED void *aActAcGmkTruckC;
NOT_DECOMPILED void *aBpaGmkTruckCan;
NOT_DECOMPILED void *aActAcItmBox3dB;
NOT_DECOMPILED void *aActAcGmkTruckB_1;
NOT_DECOMPILED void *aActAcGmkTruckS;
NOT_DECOMPILED void *aActAcGmkTruckL;
NOT_DECOMPILED void *aBpaGmkTruckLav;

// --------------------
// FUNCTIONS
// --------------------

// --------------------
// CONSTANTS
// --------------------

#define TRUCK_TASK_PRIORITY   (TASK_PRIORITY_UPDATE_LIST_START + 0x10F6)
#define TRUCK_HEIGHT_NONE     0x7FFFFFFF // trackHeight outside the 3D part
#define TRUCK_SLOT_NONE       -1         // no part marked as the last one
#define TRUCK_LANE_NONE       -1         // the truck's way out of a part is not chosen yet
#define TRUCK_CRUISE_SPEED    FLOAT_TO_FX32(6.0)
#define TRUCK_TOP_SPEED       FLOAT_TO_FX32(9.0)
#define TRUCK_PART_LENGTH     FLOAT_TO_FX32(300.0)
#define TRUCK_CURVE_RADIUS    0x000BF153
#define TRUCK_STRAIGHT_LENGTH 0x0012C000 // from the start of a straight way out to its end
#define TRUCK_BENT_LENGTH     0x0010E3B5 // the same for a way out bent by 45 degrees
#define TRUCK_TRACK_DEPTH     FLOAT_TO_FX32(21.0) // how far below trackHeight the truck rides
#define TRUCK_TRACK_CLEAR_SIZE 0x2EA4 //? clears from trackList up to the first word of trackPosition
#define TRUCK_CMDLIST_SIZE    0x800
#define TRUCK_LAVA_DL_SIZE    0x100

#define TRUCK_GEM_COUNT   8
#define TRUCK_TRACK_MODELS 6

#define TruckTrackLaneTable ((const u8 *)&Truck__byte_21885A4)            // ways out of each part shape, a bit each
#define TruckLaneAngles     ((const u16 *)&Truck__stru_21885AA)           // heading of each way out
#define TruckLavaScale      (*(const VecFx32 *)&Truck__stru_21885B0)
#define TruckLavaTexCoords  ((const fx32(*)[2])&Truck__stru_21885BC)
#define TruckLavaVertices   ((const VecFx32 *)&Truck__stru_21885DC)
#define TruckGemVelocities  ((const VecFx32 *)&Truck__TruckJewelPositionTable)
#define TruckTunnelCorners  ((const VecFx32 *)&Truck__stru_218866C) // pairs: near and far corner of each side
#define TruckGemTypes       ((const u8 *)&Truck__TruckJewelTypeTable)
#define TruckGemFlags       ((const u8 *)&Truck__TruckJewelFlagTable)
#define TruckObjectOffsets  ((const fx32(*)[4][2])&Truck__stru_21895C0) // per column: {along, across} of each place

// --------------------
// ENUMS
// --------------------

// gameWork.flags of the truck
enum TruckFlags
{
    TRUCK_FLAG_RIDDEN      = 1 << 0, // the player has got in
    TRUCK_FLAG_IN_3D       = 1 << 1, // it has gone into the 3D tunnel
    TRUCK_FLAG_NO_AIR_JUMP = 1 << 2, // falling on the rails: the jump can no longer be cut
    TRUCK_FLAG_JUMPING_3D  = 1 << 3, // in the air in the 3D tunnel
    TRUCK_FLAG_ROLL_SOUND  = 1 << 4, // the empty truck's rolling sound is playing
};

#define TRUCK_RING_FLAG_COLLECTED (1 << 0)
#define TRUCK_BOMB_FLAG_FALLING   (1 << 0)

// --------------------
// INLINE FUNCTIONS
// --------------------

// What every 3D sprite of the truck's part of the game gets: the camera's turn and fog.
RUSH_INLINE void Truck__SetupObjectSprite(AnimatorSprite3D *animator)
{
    animator->work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_33;
    animator->work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    animator->polygonAttr.enableFog = TRUE;
    AnimatorSprite3D__ProcessAnimationFast(animator);
    animator->animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_PALETTES;
}

RUSH_INLINE void Truck__SetupSprite3D(AnimatorSprite3D *animator, void *file, u16 animID, AnimatorFlags flags, VRAMPixelKey texture, VRAMPaletteKey palette)
{
    AnimatorSprite3D__Init(animator, 0, file, animID, flags, texture, palette);
    animator->work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_33;
    animator->work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    animator->polygonAttr.enableFog = TRUE;
    AnimatorSprite3D__ProcessAnimationFast(animator);
}

RUSH_INLINE void Truck__GetCamera(fx32 *x, fx32 *y)
{
    if (g_obj.cameraFunc != NULL)
    {
        g_obj.cameraFunc(x, y);
    }
    else
    {
        *x = g_obj.camera[GRAPHICS_ENGINE_A].x;
        *y = g_obj.camera[GRAPHICS_ENGINE_A].y;
    }
}

// Puts an object on one way out of a part, at one of the places of a column.
RUSH_INLINE void Truck__PlaceOnTrack(Truck3DObject *object, Truck3DTrack *part, s32 lane, s32 column, s32 place, fx32 y)
{
    fx32 along;
    fx32 across;

    AkMath__Func_2002C98(TruckObjectOffsets[column][place][1], TruckObjectOffsets[column][place][0], &along, &across,
                         (u16)(part->dir[lane].y - FLOAT_DEG_TO_IDX(180.0)));

    object->position.x = across + part->position[lane].x;
    object->position.y = y;
    object->position.z = along + part->position[lane].z;
}

// The matrix that carries a place of the track (x, z from the origin) to where the camera sees it: turned by the
// way out's heading, turned back by the truck's, and moved by the camera's offset along the part.
RUSH_INLINE void Truck__MakeViewMtx(Truck *work, MtxFx43 *mtxView, MtxFx43 *mtxStep, u16 laneAngle, u16 truckAngle, fx32 x, fx32 z)
{
    MTX_RotY43(mtxView, SinFX(laneAngle), CosFX(laneAngle));
    MTX_Identity43(mtxStep);
    MTX_TransApply43(mtxStep, mtxStep, x, 0, z);
    MTX_Concat43(mtxView, mtxStep, mtxView);
    MTX_RotY43(mtxStep, SinFX(truckAngle), CosFX(truckAngle));
    MTX_Concat43(mtxView, mtxStep, mtxView);
    MTX_Identity43(mtxStep);
    MTX_TransApply43(mtxStep, mtxStep, work->cameraOffset.x, work->cameraOffset.y, work->cameraOffset.z);
    MTX_Concat43(mtxView, mtxStep, mtxView);
}

// The truck falls back to the 3D track after a jump.
RUSH_INLINE void Truck__Fall3D(Truck *work)
{
    work->gameWork.objWork.velocity.y += MultiplyFX(work->gameWork.objWork.gravityStrength, g_obj.speed);
    if (work->gameWork.objWork.velocity.y > work->gameWork.objWork.terminalVelocity)
        work->gameWork.objWork.velocity.y = work->gameWork.objWork.terminalVelocity;

    work->gameWork.objWork.position.y += work->gameWork.objWork.velocity.y;

    fx32 floor = work->trackHeight - TRUCK_TRACK_DEPTH;
    if (work->gameWork.objWork.position.y >= floor)
    {
        work->gameWork.objWork.position.y = floor;
        work->gameWork.flags &= ~TRUCK_FLAG_JUMPING_3D;
        work->gameWork.objWork.velocity.y = 0;
        u8 volume = GetSfxVolume();
        NNS_SndPlayerSetVolume(work->gameWork.objWork.sequencePlayerPtr, volume);
    }
}

// A point given from the part's start, turned to the heading of one of its ways out.
RUSH_INLINE void Truck__RotateToLane(const Truck3DTrack *part, s32 lane, fx32 *x, fx32 *z)
{
    AkMath__Func_2002C98(*x, *z, x, z, (u16)(part->dir[lane].y - FLOAT_DEG_TO_IDX(180.0)));
}

// A candle's height over the track, a little random.
RUSH_INLINE fx32 Truck__CandleHeight(s32 base)
{
    return FX32_FROM_WHOLE(mtMathRandRepeat(32) - base);
}

// Two candle walls along a curve: one candle each step of the arc, at random left out.
RUSH_INLINE void Truck__PlaceCandleArc(Truck3DTrack *part, s32 lane, VecFx32 *inner, VecFx32 *outer, s32 count, u16 angle, fx32 centre, s32 turn)
{
    s32 i;

    for (i = 0; i < count; i++)
    {
        fx32 along;
        fx32 across;

        if ((mtMathRand() & 2) != 0)
        {
            inner[i].y = 0;
            continue;
        }

        AkMath__Func_2002C98(0, TRUCK_CURVE_RADIUS + 0x30000, &along, &across, angle);
        across += centre;
        Truck__RotateToLane(part, lane, &along, &across);
        inner[i].x = across + part->position[lane].x;
        inner[i].y = Truck__CandleHeight(100);
        inner[i].z = along + part->position[lane].z;

        s32 angle2 = angle + ((mtMathRand() & 1) != 0 ? 0x555 : -0x555);
        AkMath__Func_2002C98(0, TRUCK_CURVE_RADIUS + 0x38000, &along, &across, angle2);
        across += centre;
        Truck__RotateToLane(part, lane, &along, &across);
        outer[i].x = across + part->position[lane].x;
        angle += turn;
        outer[i].y = Truck__CandleHeight(90);
        outer[i].z = along + part->position[lane].z;
    }

    for (; i < TRUCK_CANDLE_COUNT; i++)
        inner[i].y = 0;
}

// Two candle walls along a straight stretch, at one side of it.
RUSH_INLINE void Truck__PlaceCandleRow(Truck3DTrack *part, s32 lane, VecFx32 *inner, VecFx32 *outer, s32 count, fx32 width, fx32 outerWidth)
{
    fx32 distance = -0xFA000;
    s32 i;

    for (i = 0; i < count; i++)
    {
        fx32 along;
        fx32 across;

        if ((mtMathRand() & 2) != 0)
        {
            inner[i].y = 0;
            continue;
        }

        AkMath__Func_2002C98(distance, width, &along, &across, (u16)(part->dir[lane].y - FLOAT_DEG_TO_IDX(180.0)));
        inner[i].x = across + part->position[lane].x;
        inner[i].y = Truck__CandleHeight(100);
        inner[i].z = along + part->position[lane].z;

        s32 offset = (mtMathRand() & 1) != 0 ? 0x19000 : -0x19000;
        AkMath__Func_2002C98(distance + offset, outerWidth, &along, &across, (u16)(part->dir[lane].y - FLOAT_DEG_TO_IDX(180.0)));
        distance += 0x64000;
        outer[i].x = across + part->position[lane].x;
        outer[i].y = Truck__CandleHeight(90);
        outer[i].z = along + part->position[lane].z;
    }

    for (; i < TRUCK_CANDLE_COUNT; i++)
        inner[i].y = 0;
}

// Sets up the mine truck: its sprite, the 3D models of the truck and of the tunnel track, the shared ring, sparkle and
// candle animations, the dark tunnel drawn around the 3D part, and the gems it carries.
NONMATCH_FUNC Truck *Truck__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type)
{
#ifdef NON_MATCHING
    Task *task = CreateStageTask(Truck__Destructor, TASK_FLAG_NONE, 0, TRUCK_TASK_PRIORITY, TASK_GROUP(2), Truck);
    if (task == HeapNull)
        return NULL;

    Truck *work = TaskGetWork(task, Truck);
    TaskInitWork8(work);

    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

    work->cmdList = HeapAllocHead(HEAP_SYSTEM, TRUCK_CMDLIST_SIZE);

    work->gameWork.objWork.moveFlag = (work->gameWork.objWork.moveFlag & ~STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS)
                                      | (STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_USE_SLOPE_ACCELERATION
                                         | STAGE_TASK_MOVE_FLAG_STEP_TOWARDS_ANGLES | STAGE_TASK_MOVE_FLAG_CAN_BE_PUSHED);
    work->trackHeight  = TRUCK_HEIGHT_NONE;
    work->endTrackSlot = TRUCK_SLOT_NONE;

    ObjObjectAction2dBACLoad(&work->gameWork.objWork, &work->gameWork.animator, "/act/ac_gmk_truck.bac", GetObjectDataWork(OBJDATAWORK_180), gGameArchiveStage, 24);
    ObjActionAllocSpritePalette(&work->gameWork.objWork, 0, 57);
    StageTask__SetAnimatorOAMOrder(&work->gameWork.objWork, SPRITE_ORDER_23);
    StageTask__SetAnimatorPriority(&work->gameWork.objWork, SPRITE_PRIORITY_2);
    StageTask__SetAnimation(&work->gameWork.objWork, 0);

    OBS_DATA_WORK *modelFile = GetObjectDataWork(OBJDATAWORK_183);
    ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniTruck, "/mod/gmk_truck.nsbmd", 0, modelFile, gGameArchiveStage);
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_ROTATE_CAMERA_DIR;
    work->aniTruck.ani.work.scale.x = 0x4F32;
    work->aniTruck.ani.work.scale.y = 0x4F32;
    work->aniTruck.ani.work.scale.z = 0x4F32;

    s32 i;
    for (i = 0; i < TRUCK_TRACK_MODELS; i++)
    {
        AnimatorMDL *model = &work->aniTruckTrack[i];
        AnimatorMDL__Init(model, ANIMATOR_FLAG_NONE);
        AnimatorMDL__SetResource(model, (NNSG3dResFileHeader *)modelFile->fileData, i + 1, FALSE, FALSE);
        model->work.scale.x = 0x4F32;
        model->work.scale.y = 0x4F32;
        model->work.scale.z = 0x4F32;
    }

    void *ringFile = ObjDataLoad(NULL, "/act/ac_itm_ring3d.bac", gGameArchiveStage);
    Truck__SetupSprite3D(&work->aniRing, ringFile, 0, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_UNCOMPRESSED_PALETTES | ANIMATOR_FLAG_DISABLE_LOOPING,
                         VRAMSystem__AllocTexture(0x80, FALSE), VRAMSystem__AllocPalette(0x10, FALSE));
    work->aniRing.animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_PALETTES;
    Truck__SetupSprite3D(&work->aniRingSparkle, ringFile, 1, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_UNCOMPRESSED_PALETTES | ANIMATOR_FLAG_UNCOMPRESSED_PIXELS,
                         VRAMSystem__AllocTexture(0x300, FALSE), VRAMSystem__AllocPalette(0x10, FALSE));
    work->aniRingSparkle.animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_PALETTES | ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;

    void *candleFile = ObjDataLoad(NULL, "/act/ac_gmk_truck_candle3d.bac", gGameArchiveStage);
    Truck__SetupSprite3D(&work->aniCandle1, candleFile, 0, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_UNCOMPRESSED_PALETTES,
                         VRAMSystem__AllocTexture(0x400, FALSE), VRAMSystem__AllocPalette(0x10, FALSE));
    work->aniCandle1.animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_PALETTES;
    Truck__SetupSprite3D(&work->aniCandle2, candleFile, 1, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_PALETTES,
                         VRAMSystem__AllocTexture(0x400, FALSE), work->aniCandle1.animatorSprite.vramPalette);

    InitPaletteAnimator(&work->palCandle, ObjDataLoad(NULL, "/bpa/gmk_truck_candle.bpa", gGameArchiveStage), 0, ANIMATORBPA_FLAG_CAN_LOOP, PALETTE_MODE_TEXTURE,
                        work->aniCandle2.animatorSprite.vramPalette);

    VecFx32 step[6];
    for (i = 0; i < 6; i++)
    {
        step[i].x = FX_DivS32(TruckTunnelCorners[2 * i].x - TruckTunnelCorners[2 * i + 1].x, 0x88);
        step[i].y = TruckTunnelCorners[2 * i + 1].y;
        step[i].z = FX_DivS32(TruckTunnelCorners[2 * i].z - TruckTunnelCorners[2 * i + 1].z, 0x88);
    }

    // the tunnel: 16 rings of six walls, each ring longer and more opaque than the one before
    G3_BeginMakeDL(&work->gxInfo, work->cmdList, TRUCK_CMDLIST_SIZE);
    G3C_MtxMode(&work->gxInfo, GX_MTXMODE_POSITION);
    G3C_Color(&work->gxInfo, GX_RGB(0, 0, 0));

    s32 ringIndex;
    s32 length     = 0;
    s32 prevLength = 0;
    for (ringIndex = 0; ringIndex < 16; ringIndex++)
    {
        length += ringIndex + 1;
        G3C_PolygonAttr(&work->gxInfo, 0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, ((ringIndex * 28) / 16 + 3) & 0x1F, GX_POLYGON_ATTR_MISC_NONE);
        G3C_Begin(&work->gxInfo, GX_BEGIN_QUAD_STRIP);

        for (i = 0; i < 6; i++)
        {
            VecFx32 vertex;

            vertex.x = TruckTunnelCorners[2 * i + 1].x + length * step[i].x;
            vertex.y = step[i].y;
            vertex.z = TruckTunnelCorners[2 * i + 1].z + length * step[i].z;
            G3C_Vtx(&work->gxInfo, vertex.x >> 9, vertex.y >> 9, vertex.z >> 9);

            VecFx32 prevVertex;

            prevVertex.x = TruckTunnelCorners[2 * i + 1].x + prevLength * step[i].x;
            prevVertex.y = step[i].y;
            prevVertex.z = TruckTunnelCorners[2 * i + 1].z + prevLength * step[i].z;
            G3C_Vtx(&work->gxInfo, prevVertex.x >> 9, prevVertex.y >> 9, prevVertex.z >> 9);
        }

        G3C_End(&work->gxInfo);
        prevLength = length;
    }
    G3_EndMakeDL(&work->gxInfo);
    DC_FlushRange(work->cmdList, TRUCK_CMDLIST_SIZE);

    work->gameWork.colliders[0].parent = &work->gameWork.objWork;
    ObjRect__SetGroupFlags(&work->gameWork.colliders[0], 1, 2);
    work->gameWork.colliders[0].flag &= ~(OBS_RECT_WORK_FLAG_SYS_WILL_DEF_THIS_FRAME | OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME);
    work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ALLOW_MULTI_ATK_PER_FRAME;
    ObjRect__SetBox2D(&work->gameWork.colliders[0].rect, -32, -32, 32, 32);
    ObjRect__SetAttackStat(&work->gameWork.colliders[0], 0, 0);
    ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 0xFFFF, 0xFF);
    work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;
    work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

    work->gameWork.colliders[1].parent = &work->gameWork.objWork;
    ObjRect__SetBox2D(&work->gameWork.colliders[1].rect, -32, -32, 32, 32);
    ObjRect__SetAttackStat(&work->gameWork.colliders[1], 0, 0);
    ObjRect__SetDefenceStat(&work->gameWork.colliders[1], 0xFFEF, 0);
    work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;
    ObjRect__SetOnDefend(&work->gameWork.colliders[1], Truck__OnDefend_21712A4);

    work->gameWork.colliders[2].parent = NULL;
    StageTask__SetHitbox(&work->gameWork.objWork, -32, 5, 32, 21);

    work->gameWork.collisionObject.work.parent    = &work->gameWork.objWork;
    work->gameWork.collisionObject.work.diff_data = StageTask__DefaultDiffData;
    work->gameWork.collisionObject.work.width     = 64;
    work->gameWork.collisionObject.work.height    = 64;
    work->gameWork.collisionObject.work.ofst_x    = -32;
    work->gameWork.collisionObject.work.ofst_y    = -34;

    work->gameWork.objWork.pushCap           = FLOAT_TO_FX32(12.0);
    work->gameWork.objWork.slopeAcceleration = FLOAT_TO_FX32(0.125);
    work->gameWork.objWork.maxSlopeSpeed     = FLOAT_TO_FX32(11.0);
    SetTaskState(&work->gameWork.objWork, Truck__State_2170D44);
    work->gameWork.objWork.viewOutOffsetBoundsLeft  = -128;
    work->gameWork.objWork.viewOutOffsetBoundsRight = 256;

    for (i = 0; i < TRUCK_GEM_COUNT; i++)
    {
        EffectTruckJewel__Create(&work->gameWork.objWork, TruckGemVelocities[i].x, TruckGemVelocities[i].y, TruckGemVelocities[i].z, TruckGemTypes[i], TruckGemFlags[i]);
    }

    work->gameWork.objWork.sequencePlayerPtr = AllocSndHandle();

    return work;
#else
// clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x6c
	ldr r3, =0x000010F6
	mov r6, r0
	str r3, [sp]
	mov r0, #2
	mov r5, r1
	mov r4, r2
	mov r2, #0
	str r0, [sp, #4]
	ldr r7, =0x00003F84
	ldr r0, =StageTask_Main
	ldr r1, =Truck__Destructor
	mov r3, r2
	str r7, [sp, #8]
	bl TaskCreate_
	mov r7, r0
	mov r0, #0
	bl OS_GetArenaLo
	cmp r7, r0
	addeq sp, sp, #0x6c
	moveq r0, #0
	ldmeqia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r0, r7
	bl GetTaskWork_
	ldr r2, =0x00003F84
	mov r11, r0
	mov r1, #0
	bl MI_CpuFill8
	mov r0, r11
	mov r1, r6
	mov r2, r5
	mov r3, r4
	bl GameObject__InitFromObject
	mov r0, #0x800
	bl _AllocHeadHEAP_SYSTEM
	add r1, r11, #0x3000
	str r0, [r1, #0xd58]
	ldr r1, [r11, #0x1c]
	ldr r0, =0x048200C0
	bic r1, r1, #0x200
	orr r0, r1, r0
	str r0, [r11, #0x1c]
	mvn r0, #0x80000000
	str r0, [r11, #0xe80]
	sub r1, r0, #0x80000000
	add r0, r11, #0x3d00
	strh r1, [r0, #0x36]
	mov r0, #0xb4
	bl GetObjectFileWork
	mov r3, r0
	ldr r0, =gGameArchiveStage
	mov r1, #0x18
	ldr r2, [r0, #0]
	mov r0, r11
	str r2, [sp]
	str r1, [sp, #4]
	ldr r2, =aActAcGmkTruckB_0
	add r1, r11, #0x168
	bl ObjObjectAction2dBACLoad
	mov r0, r11
	mov r1, #0
	mov r2, #0x39
	bl ObjActionAllocSpritePalette
	mov r0, r11
	mov r1, #0x17
	bl StageTask__SetAnimatorOAMOrder
	mov r0, r11
	mov r1, #2
	bl StageTask__SetAnimatorPriority
	mov r0, r11
	mov r1, #0
	bl StageTask__SetAnimation
	mov r0, #0xb7
	bl GetObjectFileWork
	mov r4, r0
	ldr r1, =gGameArchiveStage
	str r4, [sp]
	ldr r2, [r1, #0]
	mov r0, r11
	str r2, [sp, #4]
	ldr r2, =aModGmkTruckNsb
	add r1, r11, #0x364
	mov r3, #0
	bl ObjAction3dNNModelLoad
	mov r7, #0
	ldr r0, [r11, #0x20]
	ldr r8, =0x00004F32
	orr r0, r0, #0x200
	str r0, [r11, #0x20]
	str r8, [r11, #0x37c]
	str r8, [r11, #0x380]
	str r8, [r11, #0x384]
	add r9, r11, #0x4e0
	mov r6, r7
	mov r5, r7
	b _0216EC80
_0216EC48:
	mov r0, r9
	mov r1, r6
	bl AnimatorMDL__Init
	str r5, [sp]
	ldr r1, [r4, #0]
	mov r0, r9
	mov r3, r5
	add r2, r7, #1
	bl AnimatorMDL__SetResource
	str r8, [r9, #0x18]
	str r8, [r9, #0x1c]
	str r8, [r9, #0x20]
	add r7, r7, #1
	add r9, r9, #0x144
_0216EC80:
	cmp r7, #6
	blt _0216EC48
	ldr r0, =gGameArchiveStage
	ldr r1, =aActAcItmRing3d_0
	ldr r2, [r0, #0]
	mov r0, #0
	bl ObjDataLoad
	mov r4, r0
	mov r0, #0x80
	mov r1, #0
	add r5, r11, #0x78
	bl VRAMSystem__AllocTexture
	mov r6, r0
	mov r0, #0x10
	mov r1, #0
	bl VRAMSystem__AllocPalette
	ldr r2, =0x00000844
	mov r1, #0
	stmia sp, {r2, r6}
	str r0, [sp, #8]
	add r0, r5, #0xc00
	mov r2, r4
	mov r3, r1
	bl AnimatorSprite3D__Init
	mov r0, #0x1d
	strb r0, [r5, #0xc0a]
	mov r0, #7
	strb r0, [r5, #0xc0b]
	ldr r1, [r5, #0xcf4]
	add r0, r5, #0xc00
	orr r1, r1, #0x8000
	str r1, [r5, #0xcf4]
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite3D__ProcessAnimation
	ldr r0, [r5, #0xccc]
	mov r1, #0
	orr r0, r0, #0x10
	str r0, [r5, #0xccc]
	mov r0, #0x300
	add r6, r11, #0x17c
	bl VRAMSystem__AllocTexture
	mov r5, r0
	mov r0, #0x10
	mov r1, #0
	bl VRAMSystem__AllocPalette
	mov r1, #0x860
	stmia sp, {r1, r5}
	str r0, [sp, #8]
	mov r2, r4
	add r0, r6, #0xc00
	mov r1, #0
	mov r3, #1
	bl AnimatorSprite3D__Init
	mov r0, #0x1d
	strb r0, [r6, #0xc0a]
	mov r0, #7
	strb r0, [r6, #0xc0b]
	ldr r1, [r6, #0xcf4]
	add r0, r6, #0xc00
	orr r1, r1, #0x8000
	str r1, [r6, #0xcf4]
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite3D__ProcessAnimation
	ldr r1, [r6, #0xccc]
	ldr r0, =gGameArchiveStage
	orr r1, r1, #0x18
	str r1, [r6, #0xccc]
	ldr r2, [r0, #0]
	ldr r1, =aActAcGmkTruckC
	mov r0, #0
	bl ObjDataLoad
	mov r4, r0
	add r2, r11, #0x15c
	mov r0, #0x400
	mov r1, #0
	add r5, r2, #0x3c00
	bl VRAMSystem__AllocTexture
	mov r6, r0
	mov r0, #0x10
	mov r1, #0
	bl VRAMSystem__AllocPalette
	mov r1, #0x840
	stmia sp, {r1, r6}
	mov r1, #0
	str r0, [sp, #8]
	mov r0, r5
	mov r2, r4
	mov r3, r1
	bl AnimatorSprite3D__Init
	mov r0, #0x1d
	strb r0, [r5, #0xa]
	mov r0, #7
	strb r0, [r5, #0xb]
	ldr r1, [r5, #0xf4]
	mov r0, r5
	orr r1, r1, #0x8000
	str r1, [r5, #0xf4]
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite3D__ProcessAnimation
	ldr r1, [r5, #0xcc]
	add r0, r11, #0xe60
	orr r1, r1, #0x10
	str r1, [r5, #0xcc]
	add r5, r0, #0x3000
	mov r0, #0x400
	mov r1, #0
	bl VRAMSystem__AllocTexture
	mov r1, #0x810
	str r1, [sp]
	str r0, [sp, #4]
	add r0, r11, #0x3000
	ldr r1, [r0, #0xe38]
	mov r2, r4
	str r1, [sp, #8]
	mov r0, r5
	mov r1, #0
	mov r3, #1
	bl AnimatorSprite3D__Init
	mov r0, #0x1d
	strb r0, [r5, #0xa]
	mov r0, #7
	strb r0, [r5, #0xb]
	ldr r1, [r5, #0xf4]
	mov r0, r5
	orr r1, r1, #0x8000
	str r1, [r5, #0xf4]
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite3D__ProcessAnimation
	ldr r2, =gGameArchiveStage
	ldr r1, =aBpaGmkTruckCan
	ldr r2, [r2, #0]
	mov r0, #0
	bl ObjDataLoad
	mov r1, r0
	mov r0, #5
	str r0, [sp]
	add r0, r11, #0x364
	ldr r4, [r5, #0xdc]
	add r0, r0, #0x3c00
	mov r2, #0
	mov r3, #2
	str r4, [sp, #4]
	bl InitPaletteAnimator
	mov r10, #0xc
	mov r8, #0
	ldr r9, =Truck__stru_218866C
	add r7, sp, #0x24
	mov r4, r10
	mov r5, r10
	mov r6, r10
	b _0216EF5C
_0216EEEC:
	mov r1, r8, lsl #1
	mov r0, #0xc
	mul r0, r1, r0
	add r2, r1, #1
	mov r1, #0xc
	mul r1, r2, r1
	ldr r2, [r9, r1]
	ldr r0, [r9, r0]
	mov r1, #0x88
	sub r0, r0, r2
	bl FX_DivS32
	mul r1, r8, r10
	str r0, [r7, r1]
	add r2, r7, r1
	mov r1, r8, lsl #1
	add r0, r1, #1
	mla ip, r0, r4, r9
	mla r0, r1, r5, r9
	ldr r1, [r0, #8]
	ldr r0, [ip, #8]
	ldr r3, [ip, #4]
	sub r0, r1, r0
	mov r1, #0x88
	str r3, [r2, #4]
	bl FX_DivS32
	mla r1, r8, r6, r7
	str r0, [r1, #8]
	add r8, r8, #1
_0216EF5C:
	cmp r8, #6
	blt _0216EEEC
	add r0, r11, #0x3000
	add r4, r11, #0x144
	ldr r1, [r0, #0xd58]
	add r0, r4, #0x3c00
	mov r2, #0x800
	bl G3_BeginMakeDL
	add r0, r4, #0x3c00
	mov r1, #1
	bl G3C_MtxMode
	add r0, r4, #0x3c00
	mov r1, #0
	bl G3C_Color
	mov r7, #0
	mov r9, r7
	mov r10, r7
	b _0216F0E4
_0216EFA4:
	mov r0, #0x1c
	mul r1, r7, r0
	mov r0, r1, asr #3
	add r0, r1, r0, lsr #28
	mov r0, r0, asr #4
	mov r1, #0
	add r0, r0, #3
	add r5, r7, #1
	str r1, [sp]
	and r0, r0, #0x1f
	str r0, [sp, #4]
	mov r2, r1
	add r0, r4, #0x3c00
	mov r3, #3
	str r1, [sp, #8]
	add r9, r9, r5
	bl G3C_PolygonAttr
	add r0, r4, #0x3c00
	mov r1, #3
	bl G3C_Begin
	mov r8, #0
	ldr r6, =Truck__stru_218866C
	add r5, sp, #0x24
	b _0216F0CC
_0216F004:
	mov r0, r8, lsl #1
	add r1, r0, #1
	mov r0, #0xc
	mul r2, r1, r0
	mul r3, r8, r0
	add r0, r6, r2
	ldr r1, [r6, r2]
	ldr r2, [r5, r3]
	ldr r0, [r0, #8]
	mla r1, r9, r2, r1
	add r3, r5, r3
	ldmib r3, {r2, r3}
	mla r3, r9, r3, r0
	str r1, [sp, #0x18]
	mov r1, r1, lsl #7
	mov r0, r2, lsl #7
	str r2, [sp, #0x1c]
	mov r2, r0, asr #0x10
	mov r0, r3, lsl #7
	str r3, [sp, #0x20]
	mov r3, r0, asr #0x10
	mov r1, r1, asr #0x10
	add r0, r4, #0x3c00
	bl G3C_Vtx
	mov r0, r8, lsl #1
	add r1, r0, #1
	mov r0, #0xc
	mul r0, r1, r0
	mov r2, #0xc
	mul r3, r8, r2
	ldr r1, [r6, r0]
	ldr r2, [r5, r3]
	add r0, r6, r0
	mla r1, r10, r2, r1
	add r3, r5, r3
	ldmib r3, {r2, r3}
	ldr r0, [r0, #8]
	str r1, [sp, #0xc]
	mla r3, r10, r3, r0
	mov r1, r1, lsl #7
	mov r0, r2, lsl #7
	str r2, [sp, #0x10]
	mov r2, r0, asr #0x10
	mov r0, r3, lsl #7
	str r3, [sp, #0x14]
	mov r3, r0, asr #0x10
	mov r1, r1, asr #0x10
	add r0, r4, #0x3c00
	bl G3C_Vtx
	add r8, r8, #1
_0216F0CC:
	cmp r8, #6
	blt _0216F004
	add r0, r4, #0x3c00
	bl G3C_End
	mov r10, r9
	add r7, r7, #1
_0216F0E4:
	cmp r7, #0x10
	blt _0216EFA4
	add r0, r4, #0x3c00
	bl G3_EndMakeDL
	add r0, r11, #0x3000
	ldr r0, [r0, #0xd58]
	mov r1, #0x800
	bl DC_FlushRange
	mov r3, #0x20
	ldr r2, =0x00000201
	str r11, [r11, #0x234]
	add r0, r11, #0x200
	strh r2, [r0, #0x4c]
	ldr r0, [r11, #0x230]
	sub r1, r3, #0x40
	bic r0, r0, #0x300
	orr r0, r0, #0x20
	str r0, [r11, #0x230]
	mov r2, r1
	add r0, r11, #0x218
	str r3, [sp]
	bl ObjRect__SetBox2D
	mov r1, #0
	add r0, r11, #0x218
	mov r2, r1
	bl ObjRect__SetAttackStat
	ldr r1, =0x0000FFFF
	add r0, r11, #0x218
	mov r2, #0xff
	bl ObjRect__SetDefenceStat
	ldr r0, [r11, #0x230]
	mov r3, #0x20
	orr r0, r0, #0x400
	bic r0, r0, #4
	str r0, [r11, #0x230]
	sub r1, r3, #0x40
	str r11, [r11, #0x274]
	add r0, r11, #0x258
	mov r2, r1
	str r3, [sp]
	bl ObjRect__SetBox2D
	mov r1, #0
	add r0, r11, #0x258
	mov r2, r1
	bl ObjRect__SetAttackStat
	ldr r1, =0x0000FFEF
	add r0, r11, #0x258
	mov r2, #0
	bl ObjRect__SetDefenceStat
	ldr r1, [r11, #0x270]
	ldr r0, =Truck__OnDefend_21712A4
	orr r1, r1, #0x400
	str r1, [r11, #0x270]
	str r0, [r11, #0x27c]
	mov r0, #0
	str r0, [r11, #0x2b4]
	mov r0, #0x15
	str r0, [sp]
	sub r1, r0, #0x35
	mov r0, r11
	mov r2, #5
	mov r3, #0x20
	bl StageTask__SetHitbox
	ldr r0, =StageTask__DefaultDiffData
	str r11, [r11, #0x2d8]
	mov r3, #0x40
	str r0, [r11, #0x2fc]
	add r0, r11, #0x300
	strh r3, [r0, #8]
	strh r3, [r0, #0xa]
	sub r1, r3, #0x60
	add r0, r11, #0x200
	strh r1, [r0, #0xf0]
	sub r1, r3, #0x62
	strh r1, [r0, #0xf2]
	mov r0, #0xc000
	str r0, [r11, #0xe0]
	mov r2, #0x200
	str r2, [r11, #0xd0]
	mov r1, #0xb000
	ldr r0, =Truck__State_2170D44
	str r1, [r11, #0xd4]
	str r0, [r11, #0xf4]
	sub r0, r2, #0x280
	strh r0, [r11, #0xe]
	mov r0, #0x100
	strh r0, [r11, #0x12]
	mov r7, #0
	ldr r5, =Truck__TruckJewelTypeTable
	ldr r4, =Truck__TruckJewelFlagTable
	ldr r8, =Truck__TruckJewelPositionTable
	mov r6, #0xc
	b _0216F284
_0216F258:
	mul r1, r7, r6
	ldrb r3, [r5, r7]
	ldrb r2, [r4, r7]
	add r0, r8, r1
	str r3, [sp]
	str r2, [sp, #4]
	ldmib r0, {r2, r3}
	ldr r1, [r8, r1]
	mov r0, r11
	bl EffectTruckJewel__Create
	add r7, r7, #1
_0216F284:
	cmp r7, #8
	blt _0216F258
	bl AllocSndHandle
	str r0, [r11, #0x138]
	mov r0, r11
	add sp, sp, #0x6c
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}

// The player hops into a resting truck: it becomes solid no longer, takes his speed and starts to roll.
NONMATCH_FUNC void Truck__Action_PlayerEnter(Player *player, Truck *truck)
{
#ifdef NON_MATCHING
    if (truck->gameWork.mapObject->id != MAPOBJECT_173 || (truck->gameWork.flags & TRUCK_FLAG_RIDDEN) != 0)
        return;

    truck->gameWork.flags |= TRUCK_FLAG_RIDDEN;
    truck->gameWork.parent                        = &player->objWork;
    truck->gameWork.collisionObject.work.parent = NULL;
    truck->gameWork.collisionObject.work.flag |= STAGE_TASK_OBJCOLLISION_FLAG_DISABLED;
    truck->gameWork.objWork.groundVel = truck->gameWork.objWork.velocity.x = truck->gameWork.objWork.move.x;
    SetTaskState(&truck->gameWork.objWork, Truck__State_2170E10);
    StageTask__SetHitbox(&truck->gameWork.objWork, -6, 5, 6, 21);
    truck->gameWork.flags &= ~TRUCK_FLAG_ROLL_SOUND;
    NNS_SndPlayerStopSeq(truck->gameWork.objWork.sequencePlayerPtr, 0);
    PlayHandleStageSfx(truck->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TRUCK_RUN);
#else
// clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r1
	ldr r1, [r4, #0x340]
	ldrh r1, [r1, #2]
	cmp r1, #0xad
	addne sp, sp, #8
	ldmneia sp!, {r4, pc}
	ldr r1, [r4, #0x354]
	tst r1, #1
	addne sp, sp, #8
	ldmneia sp!, {r4, pc}
	orr r1, r1, #1
	str r1, [r4, #0x354]
	str r0, [r4, #0x35c]
	mov r0, #0
	str r0, [r4, #0x2d8]
	ldr r0, [r4, #0x2f4]
	mov r1, #0x15
	orr r0, r0, #0x100
	str r0, [r4, #0x2f4]
	ldr r2, [r4, #0xbc]
	ldr r0, =Truck__State_2170E10
	str r2, [r4, #0x98]
	str r2, [r4, #0xc8]
	str r0, [r4, #0xf4]
	str r1, [sp]
	mov r0, r4
	sub r1, r1, #0x1b
	mov r2, #5
	mov r3, #6
	bl StageTask__SetHitbox
	ldr r0, [r4, #0x354]
	mov r1, #0
	bic r0, r0, #0x10
	str r0, [r4, #0x354]
	ldr r0, [r4, #0x138]
	bl NNS_SndPlayerStopSeq
	mov r2, #0
	mov r0, #0x62
	str r2, [sp]
	sub r1, r0, #0x63
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// Sets up the barrier at the end of a stretch of rails: solid to the player, and it throws him out of the truck.
NONMATCH_FUNC TruckBarrier *TruckBarrier__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type)
{
#ifdef NON_MATCHING
    Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1800, TASK_GROUP(2), TruckBarrier);
    if (task == HeapNull)
        return NULL;

    TruckBarrier *work = TaskGetWork(task, TruckBarrier);
    TaskInitWork8(work);

    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;

    ObjObjectAction2dBACLoad(&work->gameWork.objWork, &work->gameWork.animator, "/act/ac_gmk_truck.bac", GetObjectDataWork(OBJDATAWORK_180), gGameArchiveStage, 26);
    ObjActionAllocSpritePalette(&work->gameWork.objWork, 0, 57);
    StageTask__SetAnimatorOAMOrder(&work->gameWork.objWork, SPRITE_ORDER_23);
    StageTask__SetAnimatorPriority(&work->gameWork.objWork, SPRITE_PRIORITY_1);
    StageTask__SetAnimation(&work->gameWork.objWork, 4);

    work->gameWork.colliders[0].parent = &work->gameWork.objWork;
    ObjRect__SetGroupFlags(&work->gameWork.colliders[0], 1, 2);
    ObjRect__SetBox2D(&work->gameWork.colliders[0].rect, -32, -64, 8, 0);
    ObjRect__SetAttackStat(&work->gameWork.colliders[0], 0x10, 0x40);
    ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 0xFFFF, 0xFF);
    ObjRect__SetOnDefend(&work->gameWork.colliders[0], NULL);
    work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;

    work->gameWork.objWork.collisionObj           = NULL;
    work->gameWork.collisionObject.work.parent    = &work->gameWork.objWork;
    work->gameWork.collisionObject.work.diff_data = StageTask__DefaultDiffData;
    work->gameWork.collisionObject.work.width     = 16;
    work->gameWork.collisionObject.work.height    = 32;
    work->gameWork.collisionObject.work.ofst_x    = -8;
    work->gameWork.collisionObject.work.ofst_y    = -32;

    return work;
#else
// clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r3, #0x1800
	mov r7, r0
	mov r6, r1
	mov r5, r2
	mov r2, #0
	str r3, [sp]
	mov r4, #2
	str r4, [sp, #4]
	mov r4, #0x364
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	mov r4, r0
	mov r0, #0
	bl OS_GetArenaLo
	cmp r4, r0
	addeq sp, sp, #0xc
	moveq r0, #0
	ldmeqia sp!, {r4, r5, r6, r7, pc}
	mov r0, r4
	bl GetTaskWork_
	mov r4, r0
	mov r1, #0
	mov r2, #0x364
	bl MI_CpuFill8
	mov r0, r4
	mov r1, r7
	mov r2, r6
	mov r3, r5
	bl GameObject__InitFromObject
	ldr r1, [r4, #0x1c]
	mov r0, #0xb4
	orr r1, r1, #0x2100
	str r1, [r4, #0x1c]
	bl GetObjectFileWork
	mov r3, r0
	ldr r0, =gGameArchiveStage
	mov r1, #0x1a
	ldr r2, [r0, #0]
	mov r0, r4
	str r2, [sp]
	str r1, [sp, #4]
	add r1, r4, #0x168
	ldr r2, =aActAcGmkTruckB_0
	bl ObjObjectAction2dBACLoad
	mov r0, r4
	mov r1, #0
	mov r2, #0x39
	bl ObjActionAllocSpritePalette
	mov r0, r4
	mov r1, #0x17
	bl StageTask__SetAnimatorOAMOrder
	mov r0, r4
	mov r1, #1
	bl StageTask__SetAnimatorPriority
	mov r0, r4
	mov r1, #4
	bl StageTask__SetAnimation
	str r4, [r4, #0x234]
	ldr r1, =0x00000201
	add r0, r4, #0x200
	strh r1, [r0, #0x4c]
	mov r2, #0
	str r2, [sp]
	add r0, r4, #0x218
	sub r1, r2, #0x20
	sub r2, r2, #0x40
	mov r3, #8
	bl ObjRect__SetBox2D
	add r0, r4, #0x218
	mov r1, #0x10
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	add r0, r4, #0x218
	ldr r1, =0x0000FFFF
	mov r2, #0xff
	bl ObjRect__SetDefenceStat
	mov r2, #0
	str r2, [r4, #0x23c]
	ldr r1, [r4, #0x230]
	ldr r0, =StageTask__DefaultDiffData
	orr r1, r1, #0x400
	str r1, [r4, #0x230]
	str r2, [r4, #0x13c]
	str r4, [r4, #0x2d8]
	str r0, [r4, #0x2fc]
	mov r1, #0x10
	add r0, r4, #0x300
	strh r1, [r0, #8]
	mov r2, #0x20
	strh r2, [r0, #0xa]
	sub r0, r2, #0x28
	add r1, r4, #0x200
	strh r0, [r1, #0xf0]
	sub r2, r2, #0x40
	mov r0, r4
	strh r2, [r1, #0xf2]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}

// clang-format on
#endif
}

// Takes the truck into the 3D tunnel: the track list starts empty and the entry sequence begins.
NONMATCH_FUNC void Truck__Action_Enter3D(Truck *work)
{
#ifdef NON_MATCHING
    if (work->gameWork.mapObject->id != MAPOBJECT_173)
        return;

    if (work->gameWork.objWork.state == (StageTaskState)Truck__State_2171064 || (work->gameWork.flags & TRUCK_FLAG_IN_3D) != 0)
        return;

    work->gameWork.flags |= TRUCK_FLAG_IN_3D;
    work->gameWork.flags &= ~TRUCK_FLAG_JUMPING_3D;
    work->gameWork.objWork.flag &= ~STAGE_TASK_FLAG_ON_PLANE_B;
    SetTaskState(&work->gameWork.objWork, Truck__State_2171368);
    work->gameWork.objWork.userWork = 0;
    work->trackHeight               = TRUCK_HEIGHT_NONE;
    work->endTrackSlot              = TRUCK_SLOT_NONE;
    MI_CpuFill8(work->trackList, 0, TRUCK_TRACK_CLEAR_SIZE);
    work->trackDir.y  = FLOAT_DEG_TO_IDX(180.0);
    work->targetDir.y = FLOAT_DEG_TO_IDX(180.0);
#else
// clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x340]
	ldrh r0, [r0, #2]
	cmp r0, #0xad
	ldmneia sp!, {r4, pc}
	ldr r1, [r4, #0xf4]
	ldr r0, =Truck__State_2171064
	cmp r1, r0
	ldmeqia sp!, {r4, pc}
	ldr r0, [r4, #0x354]
	tst r0, #2
	ldmneia sp!, {r4, pc}
	orr r0, r0, #2
	bic r0, r0, #8
	str r0, [r4, #0x354]
	ldr r1, [r4, #0x18]
	ldr r0, =Truck__State_2171368
	bic r2, r1, #1
	str r2, [r4, #0x18]
	mov r1, #0
	str r0, [r4, #0xf4]
	add r0, r4, #0x284
	str r1, [r4, #0x28]
	sub r3, r1, #0x80000001
	str r3, [r4, #0xe80]
	ldr r2, =0x00002EA4
	sub ip, r1, #1
	add r3, r4, #0x3d00
	add r0, r0, #0xc00
	strh ip, [r3, #0x36]
	bl MI_CpuFill8
	add r0, r4, #0x3d00
	mov r1, #0x8000
	strh r1, [r0, #0x32]
	strh r1, [r0, #0x1e]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// Sets up an invisible trigger on the way into the 3D tunnel; how wide it is depends on what it does.
NONMATCH_FUNC Truck3DTrigger *Truck3DTrigger__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type)
{
#ifdef NON_MATCHING
    Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1800, TASK_GROUP(2), Truck3DTrigger);
    if (task == HeapNull)
        return NULL;

    Truck3DTrigger *work = TaskGetWork(task, Truck3DTrigger);
    TaskInitWork8(work);

    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;

    s16 width;
    if (mapObject->id == MAPOBJECT_178)
        width = 92;
    else if (mapObject->id >= MAPOBJECT_180 && mapObject->id <= MAPOBJECT_182)
        width = 32;
    else
        width = 64;

    work->gameWork.colliders[0].parent = &work->gameWork.objWork;
    ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -64, -96, -256, width, 0, 256);
    ObjRect__SetAttackStat(&work->gameWork.colliders[0], 0, 0);
    ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 0xFFFE, 0);
    ObjRect__SetOnDefend(&work->gameWork.colliders[0], Truck3DTrigger__OnDefend_2173030);
    work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;

    return work;
#else
// clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r3, #0x1800
	mov r7, r0
	mov r6, r1
	mov r5, r2
	mov r2, #0
	str r3, [sp]
	mov r4, #2
	str r4, [sp, #4]
	mov r4, #0x364
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	mov r4, r0
	mov r0, #0
	bl OS_GetArenaLo
	cmp r4, r0
	addeq sp, sp, #0xc
	moveq r0, #0
	ldmeqia sp!, {r4, r5, r6, r7, pc}
	mov r0, r4
	bl GetTaskWork_
	mov r4, r0
	mov r1, #0
	mov r2, #0x364
	bl MI_CpuFill8
	mov r0, r4
	mov r1, r7
	mov r2, r6
	mov r3, r5
	bl GameObject__InitFromObject
	ldr r0, [r4, #0x1c]
	orr r0, r0, #0x2100
	str r0, [r4, #0x1c]
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x20
	str r0, [r4, #0x20]
	ldrh r0, [r7, #2]
	cmp r0, #0xb2
	moveq r0, #0x5c
	beq _0216F6E4
	cmp r0, #0xb4
	blo _0216F6E0
	cmp r0, #0xb6
	movls r0, #0x20
	bls _0216F6E4
_0216F6E0:
	mov r0, #0x40
_0216F6E4:
	str r4, [r4, #0x234]
	mov r5, #0x100
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	add r0, r4, #0x218
	sub r1, r5, #0x140
	sub r2, r5, #0x160
	sub r3, r5, #0x200
	str r5, [sp, #8]
	bl ObjRect__SetBox3D
	mov r1, #0
	mov r2, r1
	add r0, r4, #0x218
	bl ObjRect__SetAttackStat
	ldr r1, =0x0000FFFE
	add r0, r4, #0x218
	mov r2, #0
	bl ObjRect__SetDefenceStat
	ldr r1, =Truck3DTrigger__OnDefend_2173030
	mov r0, r4
	str r1, [r4, #0x23c]
	ldr r1, [r4, #0x230]
	orr r1, r1, #0x400
	str r1, [r4, #0x230]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}

// clang-format on
#endif
}

// Places what a new part of the track holds: for each way out it has, the objects of its three columns.
NONMATCH_FUNC void Truck__Func_216F760(Truck *work, Truck3DTrack *trackPart)
{
#ifdef NON_MATCHING
    Truck3DObject *object;
    s32 lane;
    s32 column;

    for (lane = 0; lane < TRUCK_TRACK_LANES; lane++)
    {
        if ((trackPart->trackFlags & (1 << lane)) == 0)
            continue;

        for (column = 0; column < TRUCK_TRACK_COLUMNS; column++)
        {
            s32 type = trackPart->objectType[1 + column];
            fx32 x;
            fx32 y;

            if (type == 0)
                continue;

            if (type == 1 && !(gameState.gameMode == GAMEMODE_MISSION && gameState.missionType == MISSION_TYPE_REACH_GOAL_DEFEAT_BOSS_1RING))
            {
                // a row of up to three rings
                x = work->gameWork.objWork.position.x - FLOAT_TO_FX32(256.0);
                y = work->trackHeight - FLOAT_TO_FX32(48.0);

                if (trackPart->count[column] > 2)
                    trackPart->count[column] = 2;

                s32 place = (trackPart->count[column] == 1 || trackPart->count[column] == 2) ? 0 : 1;
                s32 i;
                for (i = 0; i <= trackPart->count[column]; i++, place++)
                {
                    Truck3DRing *ring = (Truck3DRing *)GameObject__SpawnObject(MAPOBJECT_322, x, y, 0, 0, 0, 0, 0, 0);
                    if (ring != NULL)
                    {
                        MI_CpuCopy8(&work->aniRingSparkle, &ring->aniRing, sizeof(ring->aniRing));
                        ring->trackWork.gameWork.objWork.parentObj = &work->gameWork.objWork;
                        Truck__PlaceOnTrack(&ring->trackWork, trackPart, lane, column, place, y);
                        trackPart->objectPtr[lane][column][i] = &ring->trackWork;
                    }
                }
            }
            else
            {
                s32 place = 1;
                x         = work->gameWork.objWork.position.x - FLOAT_TO_FX32(512.0);

                switch (type)
                {
                    case 2: // item box
                        y      = work->trackHeight - FLOAT_TO_FX32(48.0);
                        object = (Truck3DObject *)GameObject__SpawnObject(MAPOBJECT_323, x, y, 0, trackPart->count[column], 0, 0, 0, 0);
                        break;

                    case 3: // bomb, hanging when it has a parameter
                        y      = trackPart->count[column] != 0 ? work->trackHeight - FLOAT_TO_FX32(107.0) : work->trackHeight + TRUCK_TRACK_DEPTH;
                        object = (Truck3DObject *)GameObject__SpawnObject(MAPOBJECT_324, x, y, 0, trackPart->count[column], 0, 0, 0, 0);
                        break;

                    case 4: // spike ball
                        y      = work->trackHeight + TRUCK_TRACK_DEPTH;
                        object = (Truck3DObject *)GameObject__SpawnObject(MAPOBJECT_325, x, y, 0, 0, 0, 0, 0, 0);
                        break;

                    case 5: // lava
                        y      = work->trackHeight + TRUCK_TRACK_DEPTH;
                        place  = 3;
                        object = (Truck3DObject *)GameObject__SpawnObject(MAPOBJECT_326, x, y, 0, trackPart->count[column], 0, 0, 0, 0);
                        break;
                }

                //? for rings in the mission above, and unknown types, `object` and `y` keep what the last spawn left
                if (object != NULL)
                {
                    object->gameWork.objWork.parentObj = &work->gameWork.objWork;
                    Truck__PlaceOnTrack(object, trackPart, lane, column, place, y);
                    trackPart->objectPtr[lane][column][0] = object;
                }
            }
        }
    }
#else
// clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x3c
	mov r10, r0
	mov r0, r1
	str r0, [sp, #0x1c]
	str r0, [sp, #0x18]
	mov r0, #0
	str r1, [sp, #0x14]
	mov r9, r1
	str r0, [sp, #0x28]
_0216F788:
	ldr r0, [sp, #0x14]
	mov r1, #1
	ldrb r2, [r0, #0xae]
	ldr r0, [sp, #0x28]
	tst r2, r1, lsl r0
	beq _0216FB28
	mov r0, #0
	str r0, [sp, #0x24]
	add r0, r10, #0x17c
	ldr r11, [sp, #0x18]
	str r0, [sp, #0x30]
_0216F7B4:
	ldr r1, [sp, #0x14]
	ldr r0, [sp, #0x24]
	add r0, r1, r0
	ldrb r0, [r0, #1]
	cmp r0, #0
	beq _0216FB10
	cmp r0, #1
	bne _0216F93C
	ldr r1, =gameState
	ldr r1, [r1, #0x14]
	cmp r1, #3
	ldreq r1, =gameState
	ldreq r1, [r1, #0x70]
	cmpeq r1, #0xb
	beq _0216F93C
	ldr r0, [r10, #0x44]
	ldr r1, [r10, #0xe80]
	sub r0, r0, #0x100000
	str r0, [sp, #0x20]
	sub r8, r1, #0x30000
	ldr r1, [sp, #0x14]
	ldr r0, [sp, #0x24]
	add r1, r1, r0, lsl #1
	ldrh r0, [r1, #4]
	cmp r0, #2
	movhi r0, #2
	strhih r0, [r1, #4]
	ldr r1, [sp, #0x14]
	ldr r0, [sp, #0x24]
	add r0, r1, r0, lsl #1
	ldrh r0, [r0, #4]
	cmp r0, #0
	beq _0216F844
	cmp r0, #1
	cmpne r0, #2
	beq _0216F84C
_0216F844:
	mov r6, #1
	b _0216F850
_0216F84C:
	mov r6, #0
_0216F850:
	cmp r0, #0
	mov r5, #0
	cmpge r0, #0
	blt _0216FB10
	ldr r1, =Truck__stru_21895C0
	ldr r0, [sp, #0x24]
	add r4, r1, r0, lsl #5
	ldr r1, [sp, #0x14]
	add r0, r1, r0, lsl #1
	str r0, [sp, #0x2c]
_0216F878:
	mov r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	str r0, [sp, #8]
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	ldr r0, =0x00000142
	ldr r1, [sp, #0x20]
	mov r2, r8
	mov r3, #0
	bl GameObject__SpawnObject
	movs r7, r0
	beq _0216F920
	ldr r0, [sp, #0x30]
	add r1, r7, #0x370
	add r0, r0, #0xc00
	mov r2, #0x104
	str r10, [r7, #0x11c]
	bl MI_CpuCopy8
	ldr r0, [sp, #0x1c]
	add r1, r4, r6, lsl #3
	ldrh r0, [r0, #0x9e]
	add r2, sp, #0x34
	add r3, sp, #0x38
	sub r0, r0, #0x8000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [sp]
	ldr r0, [r1, #4]
	ldr r1, [r4, r6, lsl #3]
	bl AkMath__Func_2002C98
	ldr r2, [sp, #0x38]
	ldr r1, [r9, #0x78]
	add r0, r11, r5, lsl #2
	add r1, r2, r1
	str r1, [r7, #0x364]
	str r8, [r7, #0x368]
	ldr r2, [sp, #0x34]
	ldr r1, [r9, #0x80]
	add r1, r2, r1
	str r1, [r7, #0x36c]
	str r7, [r0, #0xc]
_0216F920:
	ldr r0, [sp, #0x2c]
	add r5, r5, #1
	ldrh r0, [r0, #4]
	add r6, r6, #1
	cmp r5, r0
	ble _0216F878
	b _0216FB10
_0216F93C:
	ldr r1, [r10, #0x44]
	cmp r0, #5
	mov r4, #1
	sub r1, r1, #0x200000
	addls pc, pc, r0, lsl #2
	b _0216FAA0
_0216F954: // jump table
	b _0216FAA0 // case 0
	b _0216FAA0 // case 1
	b _0216F96C // case 2
	b _0216F9BC // case 3
	b _0216FA14 // case 4
	b _0216FA50 // case 5
_0216F96C:
	ldr r2, [sp, #0x14]
	ldr r0, [sp, #0x24]
	ldr r3, [r10, #0xe80]
	add r0, r2, r0, lsl #1
	sub r8, r3, #0x30000
	ldrh r3, [r0, #4]
	ldr r0, =0x00000142
	mov r2, r8
	mov r3, r3, lsl #0x18
	mov r3, r3, asr #0x18
	str r3, [sp]
	mov r3, #0
	str r3, [sp, #4]
	str r3, [sp, #8]
	str r3, [sp, #0xc]
	add r0, r0, #1
	str r3, [sp, #0x10]
	bl GameObject__SpawnObject
	mov r7, r0
	b _0216FAA0
_0216F9BC:
	ldr r2, [sp, #0x14]
	ldr r0, [sp, #0x24]
	mov r3, #0
	add r0, r2, r0, lsl #1
	ldrh r2, [r0, #4]
	ldr r0, [r10, #0xe80]
	cmp r2, #0
	subne r8, r0, #0x6b000
	addeq r8, r0, #0x15000
	mov r0, r2, lsl #0x18
	mov r0, r0, asr #0x18
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	str r0, [sp, #8]
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #0x144
	mov r2, r8
	bl GameObject__SpawnObject
	mov r7, r0
	b _0216FAA0
_0216FA14:
	ldr r2, [r10, #0xe80]
	ldr r0, =0x00000142
	add r8, r2, #0x15000
	mov r2, #0
	str r2, [sp]
	str r2, [sp, #4]
	str r2, [sp, #8]
	str r2, [sp, #0xc]
	str r2, [sp, #0x10]
	add r0, r0, #3
	mov r2, r8
	mov r3, #0
	bl GameObject__SpawnObject
	mov r7, r0
	b _0216FAA0
_0216FA50:
	ldr r2, [sp, #0x14]
	ldr r0, [sp, #0x24]
	ldr r3, [r10, #0xe80]
	add r0, r2, r0, lsl #1
	add r8, r3, #0x15000
	ldrh r3, [r0, #4]
	ldr r0, =0x00000142
	mov r2, r8
	mov r3, r3, lsl #0x18
	mov r3, r3, asr #0x18
	str r3, [sp]
	mov r3, #0
	str r3, [sp, #4]
	str r3, [sp, #8]
	str r3, [sp, #0xc]
	add r0, r0, #4
	mov r4, #3
	str r3, [sp, #0x10]
	bl GameObject__SpawnObject
	mov r7, r0
_0216FAA0:
	cmp r7, #0
	beq _0216FB10
	ldr r0, [sp, #0x1c]
	str r10, [r7, #0x11c]
	ldrh r3, [r0, #0x9e]
	ldr r1, =Truck__stru_21895C0
	ldr r0, [sp, #0x24]
	add r1, r1, r0, lsl #5
	sub r0, r3, #0x8000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	add r2, r1, r4, lsl #3
	str r0, [sp]
	ldr r0, [r2, #4]
	ldr r1, [r1, r4, lsl #3]
	add r2, sp, #0x34
	add r3, sp, #0x38
	bl AkMath__Func_2002C98
	ldr r1, [sp, #0x38]
	ldr r0, [r9, #0x78]
	add r0, r1, r0
	str r0, [r7, #0x364]
	str r8, [r7, #0x368]
	ldr r1, [sp, #0x34]
	ldr r0, [r9, #0x80]
	add r0, r1, r0
	str r0, [r7, #0x36c]
	str r7, [r11, #0xc]
_0216FB10:
	ldr r0, [sp, #0x24]
	add r11, r11, #0xc
	add r0, r0, #1
	str r0, [sp, #0x24]
	cmp r0, #3
	blt _0216F7B4
_0216FB28:
	ldr r0, [sp, #0x28]
	add r9, r9, #0xc
	add r0, r0, #1
	str r0, [sp, #0x28]
	cmp r0, #3
	ldr r0, [sp, #0x1c]
	add r0, r0, #6
	str r0, [sp, #0x1c]
	ldr r0, [sp, #0x18]
	add r0, r0, #0x24
	str r0, [sp, #0x18]
	blt _0216F788
	add sp, sp, #0x3c
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}

// Removes the objects of the ways out that a part no longer has.
NONMATCH_FUNC void Truck__Func_216FB6C(Truck3DTrack *trackPart)
{
#ifdef NON_MATCHING
    s32 lane;

    for (lane = 0; lane < TRUCK_TRACK_LANES; lane++)
    {
        if ((trackPart->trackFlags & (1 << lane)) != 0)
            continue;

        Truck3DObject **objects = &trackPart->objectPtr[lane][0][0];
        s32 i;
        for (i = 0; i < TRUCK_TRACK_COLUMNS * TRUCK_COLUMN_OBJECTS; i++)
        {
            Truck3DObject *object = objects[i];
            if (object != NULL && (object->gameWork.objWork.flag & (STAGE_TASK_FLAG_DESTROYED | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME)) == 0)
            {
                object->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
                objects[i] = NULL;
            }
        }
    }
#else
// clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r4, #0
	add r7, r0, #0xc
	mov r1, r4
	mov ip, r4
	mov lr, #1
_0216FB84:
	ldrb r2, [r0, #0xae]
	tst r2, lr, lsl r4
	bne _0216FBC8
	mov r6, r7
	mov r5, ip
_0216FB98:
	ldr r3, [r6, #0]
	cmp r3, #0
	beq _0216FBB8
	ldr r2, [r3, #0x18]
	tst r2, #0xc
	orreq r2, r2, #8
	streq r2, [r3, #0x18]
	streq r1, [r6]
_0216FBB8:
	add r5, r5, #1
	cmp r5, #9
	add r6, r6, #4
	blt _0216FB98
_0216FBC8:
	add r4, r4, #1
	cmp r4, #3
	add r7, r7, #0x24
	blt _0216FB84
	ldmia sp!, {r3, r4, r5, r6, r7, pc}

// clang-format on
#endif
}

// Sets up a ring of the 3D track.
NONMATCH_FUNC Truck3DRing *Truck3DRing__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type)
{
#ifdef NON_MATCHING
    Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1800, TASK_GROUP(2), Truck3DRing);
    if (task == HeapNull)
        return NULL;

    Truck3DRing *work = TaskGetWork(task, Truck3DRing);
    TaskInitWork8(work);

    GameObject__InitFromObject(&work->trackWork.gameWork, mapObject, x, y);

    work->trackWork.gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    work->trackWork.gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    SetTaskOutFunc(&work->trackWork.gameWork.objWork, Truck3DRing__Draw_216FD0C);

    work->trackWork.gameWork.colliders[0].parent = &work->trackWork.gameWork.objWork;
    ObjRect__SetBox3D(&work->trackWork.gameWork.colliders[0].rect, -8, -16, -4, 8, 0, 4);
    ObjRect__SetAttackStat(&work->trackWork.gameWork.colliders[0], 0, 0);
    ObjRect__SetDefenceStat(&work->trackWork.gameWork.colliders[0], 0xFFFE, 0);
    work->trackWork.gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;
    ObjRect__SetOnDefend(&work->trackWork.gameWork.colliders[0], Truck3DRing__OnDefend_216FDE8);

    return work;
#else
// clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r3, #0x1800
	mov r7, r0
	mov r6, r1
	mov r5, r2
	str r3, [sp]
	mov r0, #2
	mov r2, #0
	str r0, [sp, #4]
	ldr r4, =0x00000474
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	mov r4, r0
	mov r0, #0
	bl OS_GetArenaLo
	cmp r4, r0
	addeq sp, sp, #0xc
	moveq r0, #0
	ldmeqia sp!, {r4, r5, r6, r7, pc}
	mov r0, r4
	bl GetTaskWork_
	ldr r2, =0x00000474
	mov r4, r0
	mov r1, #0
	bl MI_CpuFill8
	mov r0, r4
	mov r1, r7
	mov r2, r6
	mov r3, r5
	bl GameObject__InitFromObject
	mov r3, #4
	ldr r0, [r4, #0x1c]
	ldr r1, =Truck3DRing__Draw_216FD0C
	orr r0, r0, #0x2100
	str r0, [r4, #0x1c]
	ldr r2, [r4, #0x18]
	mov r0, #8
	orr r2, r2, #0x10
	str r2, [r4, #0x18]
	str r1, [r4, #0xfc]
	str r4, [r4, #0x234]
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	add r0, r4, #0x218
	str r3, [sp, #8]
	sub r1, r3, #0xc
	sub r2, r3, #0x14
	sub r3, r3, #8
	bl ObjRect__SetBox3D
	add r0, r4, #0x218
	mov r1, #0
	mov r2, r1
	bl ObjRect__SetAttackStat
	add r0, r4, #0x218
	ldr r1, =0x0000FFFE
	mov r2, #0
	bl ObjRect__SetDefenceStat
	ldr r1, [r4, #0x230]
	ldr r0, =Truck3DRing__OnDefend_216FDE8
	orr r1, r1, #0x400
	str r1, [r4, #0x230]
	str r0, [r4, #0x23c]
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}

// clang-format on
#endif
}

// Draws a ring with the truck's shared ring animation; a collected one plays its own sparkle and then goes.
NONMATCH_FUNC void Truck3DRing__Draw_216FD0C(void)
{
#ifdef NON_MATCHING
    Truck3DRing *work = TaskGetWorkCurrent(Truck3DRing);
    StageTask *parent = work->trackWork.gameWork.objWork.parentObj;

    if (parent == NULL || (parent->flag & (STAGE_TASK_FLAG_DESTROYED | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME)) != 0)
        return;

    StageDisplayFlags displayFlag;
    if ((work->trackWork.gameWork.flags & TRUCK_RING_FLAG_COLLECTED) != 0)
    {
        displayFlag = DISPLAY_FLAG_DISABLE_ROTATION;
        StageTask__Draw3DEx(&work->aniRing.work, &work->trackWork.gameWork.objWork.position, NULL, &work->trackWork.gameWork.objWork.scale, &displayFlag, NULL, NULL,
                            NULL);
        if ((displayFlag & DISPLAY_FLAG_UNKNOWN_40000000) != 0)
            work->trackWork.gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROYED;
    }
    else if (work->trackWork.gameWork.objWork.parentObj != NULL)
    {
        Truck *truck = (Truck *)work->trackWork.gameWork.objWork.parentObj;

        displayFlag = DISPLAY_FLAG_DISABLE_UPDATE | DISPLAY_FLAG_DISABLE_ROTATION | DISPLAY_FLAG_DISABLE_LOOPING;
        StageTask__Draw3DEx(&truck->aniRing.work, &work->trackWork.gameWork.objWork.position, NULL, &work->trackWork.gameWork.objWork.scale, &displayFlag, NULL, NULL,
                            NULL);
    }
#else
// clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x14
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r3, [r4, #0x11c]
	cmp r3, #0
	addeq sp, sp, #0x14
	ldmeqia sp!, {r3, r4, pc}
	ldr r0, [r3, #0x18]
	tst r0, #0xc
	addne sp, sp, #0x14
	ldmneia sp!, {r3, r4, pc}
	ldr r0, [r4, #0x354]
	tst r0, #1
	beq _0216FD9C
	mov r1, #0x100
	str r1, [sp, #0x10]
	add r0, sp, #0x10
	str r0, [sp]
	mov r2, #0
	str r2, [sp, #4]
	str r2, [sp, #8]
	str r2, [sp, #0xc]
	add r0, r4, #0x370
	add r1, r4, #0x44
	add r3, r4, #0x38
	bl StageTask__Draw3DEx
	ldr r0, [sp, #0x10]
	tst r0, #0x40000000
	addeq sp, sp, #0x14
	ldmeqia sp!, {r3, r4, pc}
	ldr r0, [r4, #0x18]
	add sp, sp, #0x14
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r3, r4, pc}
_0216FD9C:
	cmp r3, #0
	addeq sp, sp, #0x14
	ldmeqia sp!, {r3, r4, pc}
	ldr r1, =0x00001104
	add r0, sp, #0x10
	str r1, [sp, #0x10]
	str r0, [sp]
	add r0, r3, #0x78
	mov r2, #0
	str r2, [sp, #4]
	str r2, [sp, #8]
	add r0, r0, #0xc00
	add r1, r4, #0x44
	add r3, r4, #0x38
	str r2, [sp, #0xc]
	bl StageTask__Draw3DEx
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, pc}

// clang-format on
#endif
}

// The player touches a ring of the track.
NONMATCH_FUNC void Truck3DRing__OnDefend_216FDE8(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Truck3DRing *ring = (Truck3DRing *)rect2->parent;
    Player *player    = (Player *)rect1->parent;

    if (ring == NULL || player == NULL)
        return;

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER || player->controlID != PLAYER_CONTROL_P1)
        return;

    Player__GiveRings(player, 1);
    ring->trackWork.gameWork.flags |= TRUCK_RING_FLAG_COLLECTED;
    ring->trackWork.gameWork.colliders[0].parent = NULL;
#else
// clang-format off
	stmdb sp!, {r4, lr}
	ldr r4, [r1, #0x1c]
	ldr r0, [r0, #0x1c]
	cmp r4, #0
	ldmeqia sp!, {r4, pc}
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldrh r1, [r0, #0]
	cmp r1, #1
	ldreqb r1, [r0, #0x5d1]
	cmpeq r1, #0
	ldmneia sp!, {r4, pc}
	mov r1, #1
	bl Player__GiveRings
	ldr r1, [r4, #0x354]
	mov r0, #0
	orr r1, r1, #1
	str r1, [r4, #0x354]
	str r0, [r4, #0x234]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// Sets up an item box of the 3D track, with the picture of what it holds.
NONMATCH_FUNC Truck3DItemBox *Truck3DItemBox__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type)
{
#ifdef NON_MATCHING
    Task *task = CreateStageTask(Truck3DItemBox__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1800, TASK_GROUP(2), Truck3DItemBox);
    if (task == HeapNull)
        return NULL;

    Truck3DItemBox *work = TaskGetWork(task, Truck3DItemBox);
    TaskInitWork8(work);

    GameObject__InitFromObject(&work->trackWork.gameWork, mapObject, x, y);

    work->trackWork.gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    work->trackWork.gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_ROTATION;
    work->trackWork.gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;

    void *boxFile = ObjDataLoad(GetObjectDataWork(OBJDATAWORK_190), "/act/ac_itm_box3d.bac", gGameArchiveStage);
    Truck__SetupSprite3D(&work->aniBox, boxFile, 0, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_UNCOMPRESSED_PALETTES,
                         VRAMSystem__AllocTexture(0x200, FALSE), VRAMSystem__AllocPalette(0x10, FALSE));
    work->aniBox.animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_PALETTES;
    Truck__SetupSprite3D(&work->aniIcon, boxFile, mapObject->left + 1, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_UNCOMPRESSED_PALETTES,
                         VRAMSystem__AllocTexture(0x80, FALSE), VRAMSystem__AllocPalette(0x10, FALSE));
    work->aniIcon.animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_PALETTES;

    SetTaskOutFunc(&work->trackWork.gameWork.objWork, Truck3DItemBox__Draw);

    work->trackWork.gameWork.colliders[0].parent = &work->trackWork.gameWork.objWork;
    ObjRect__SetBox3D(&work->trackWork.gameWork.colliders[0].rect, -13, -14, -4, 13, 12, 4);
    ObjRect__SetAttackStat(&work->trackWork.gameWork.colliders[0], 0, 0);
    ObjRect__SetDefenceStat(&work->trackWork.gameWork.colliders[0], 0xFFFE, 0);
    work->trackWork.gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;
    ObjRect__SetOnDefend(&work->trackWork.gameWork.colliders[0], Truck3DItemBox__OnDefend_21701EC);

    SetTaskState(&work->trackWork.gameWork.objWork, Truck3DItemBox__State_21700D4);

    return work;
#else
// clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0xc
	mov r3, #0x1800
	mov r7, r0
	mov r6, r1
	mov r4, r2
	str r3, [sp]
	mov r0, #2
	mov r2, #0
	str r0, [sp, #4]
	ldr r5, =0x00000578
	ldr r0, =StageTask_Main
	ldr r1, =Truck3DItemBox__Destructor
	mov r3, r2
	str r5, [sp, #8]
	bl TaskCreate_
	mov r5, r0
	mov r0, #0
	bl OS_GetArenaLo
	cmp r5, r0
	addeq sp, sp, #0xc
	moveq r0, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, pc}
	mov r0, r5
	bl GetTaskWork_
	ldr r2, =0x00000578
	mov r5, r0
	mov r1, #0
	bl MI_CpuFill8
	mov r0, r5
	mov r1, r7
	mov r2, r6
	mov r3, r4
	bl GameObject__InitFromObject
	ldr r1, [r5, #0x1c]
	mov r0, #0xbe
	orr r1, r1, #0x2100
	str r1, [r5, #0x1c]
	ldr r1, [r5, #0x20]
	orr r1, r1, #0x100
	str r1, [r5, #0x20]
	ldr r1, [r5, #0x18]
	orr r1, r1, #0x10
	str r1, [r5, #0x18]
	bl GetObjectFileWork
	ldr r2, =gGameArchiveStage
	ldr r1, =aActAcItmBox3dB
	ldr r2, [r2, #0]
	bl ObjDataLoad
	mov r4, r0
	mov r0, #0x200
	mov r1, #0
	bl VRAMSystem__AllocTexture
	mov r6, r0
	mov r0, #0x10
	mov r1, #0
	bl VRAMSystem__AllocPalette
	mov r1, #0x840
	stmia sp, {r1, r6}
	mov r1, #0
	str r0, [sp, #8]
	add r0, r5, #0x370
	mov r2, r4
	mov r3, r1
	bl AnimatorSprite3D__Init
	mov r0, #0x1d
	strb r0, [r5, #0x37a]
	mov r0, #7
	strb r0, [r5, #0x37b]
	ldr r1, [r5, #0x464]
	add r0, r5, #0x370
	orr r1, r1, #0x8000
	str r1, [r5, #0x464]
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite3D__ProcessAnimation
	ldr r0, [r5, #0x43c]
	mov r1, #0
	orr r0, r0, #0x10
	str r0, [r5, #0x43c]
	mov r0, #0x80
	add r6, r5, #0x74
	bl VRAMSystem__AllocTexture
	mov r8, r0
	mov r0, #0x10
	mov r1, #0
	bl VRAMSystem__AllocPalette
	mov r1, #0x840
	stmia sp, {r1, r8}
	str r0, [sp, #8]
	ldrsb r1, [r7, #6]
	mov r2, r4
	add r0, r6, #0x400
	add r1, r1, #1
	mov r1, r1, lsl #0x10
	mov r3, r1, lsr #0x10
	mov r1, #0
	bl AnimatorSprite3D__Init
	mov r0, #0x1d
	strb r0, [r6, #0x40a]
	mov r0, #7
	strb r0, [r6, #0x40b]
	ldr r0, [r6, #0x4f4]
	mov r1, #0
	orr r0, r0, #0x8000
	str r0, [r6, #0x4f4]
	mov r2, r1
	add r0, r6, #0x400
	bl AnimatorSprite3D__ProcessAnimation
	ldr r1, [r6, #0x4cc]
	mov r3, #4
	orr r1, r1, #0x10
	str r1, [r6, #0x4cc]
	ldr r0, =Truck3DItemBox__Draw
	sub r1, r3, #0x11
	str r0, [r5, #0xfc]
	str r5, [r5, #0x234]
	mov r0, #0xd
	str r0, [sp]
	mov r0, #0xc
	stmib sp, {r0, r3}
	sub r2, r3, #0x12
	add r0, r5, #0x218
	sub r3, r3, #8
	bl ObjRect__SetBox3D
	mov r1, #0
	add r0, r5, #0x218
	mov r2, r1
	bl ObjRect__SetAttackStat
	ldr r1, =0x0000FFFE
	add r0, r5, #0x218
	mov r2, #0
	bl ObjRect__SetDefenceStat
	ldr r1, [r5, #0x230]
	ldr r0, =Truck3DItemBox__OnDefend_21701EC
	orr r1, r1, #0x400
	str r1, [r5, #0x230]
	str r0, [r5, #0x23c]
	ldr r1, =Truck3DItemBox__State_21700D4
	mov r0, r5
	str r1, [r5, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}

// clang-format on
#endif
}

// Releases the box's two animations and its sprite file.
NONMATCH_FUNC void Truck3DItemBox__Destructor(Task *task)
{
#ifdef NON_MATCHING
    Truck3DItemBox *work = TaskGetWork(task, Truck3DItemBox);

    AnimatorSprite3D__Release(&work->aniBox);
    AnimatorSprite3D__Release(&work->aniIcon);
    ObjDataRelease(GetObjectDataWork(OBJDATAWORK_190));
    GameObject__Destructor(task);
#else
// clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	add r0, r4, #0x370
	bl AnimatorSprite3D__Release
	add r0, r4, #0x74
	add r0, r0, #0x400
	bl AnimatorSprite3D__Release
	mov r0, #0xbe
	bl GetObjectFileWork
	bl ObjDataRelease
	mov r0, r5
	bl GameObject__Destructor
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// Bobs the box up and down.
NONMATCH_FUNC void Truck3DItemBox__State_21700D4(Truck3DItemBox *work)
{
#ifdef NON_MATCHING
    work->trackWork.gameWork.objWork.userWork += 0x400;
    work->trackWork.gameWork.objWork.offset.y = (SinFX((u16)work->trackWork.gameWork.objWork.userWork) * 97) >> 4;
#else
// clang-format off
	ldr r1, [r0, #0x28]
	ldr r2, =FX_SinCosTable_
	add r3, r1, #0x400
	mov r1, r3, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #2
	ldrsh r2, [r2, r1]
	mov r1, #0x61
	str r3, [r0, #0x28]
	smulbb r1, r2, r1
	mov r1, r1, asr #4
	str r1, [r0, #0x54]
	bx lr

// clang-format on
#endif
}

// Draws the box and the picture inside it.
NONMATCH_FUNC void Truck3DItemBox__Draw(void)
{
#ifdef NON_MATCHING
    Truck3DItemBox *work = TaskGetWorkCurrent(Truck3DItemBox);
    StageTask *parent    = work->trackWork.gameWork.objWork.parentObj;

    StageDisplayFlags displayFlag = work->trackWork.gameWork.objWork.displayFlag;

    if (parent == NULL || (parent->flag & (STAGE_TASK_FLAG_DESTROYED | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME)) != 0)
        return;

    VecFx32 position = work->trackWork.gameWork.objWork.position;
    position.x += work->trackWork.gameWork.objWork.offset.x;
    position.y += work->trackWork.gameWork.objWork.offset.y;
    position.z += work->trackWork.gameWork.objWork.offset.z;

    StageTask__Draw3DEx(&work->aniBox.work, &position, NULL, &work->trackWork.gameWork.objWork.scale, &work->trackWork.gameWork.objWork.displayFlag, NULL, NULL, NULL);
    StageTask__Draw3DEx(&work->aniIcon.work, &position, NULL, &work->trackWork.gameWork.objWork.scale, &displayFlag, NULL, NULL, NULL);
#else
// clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #0x20
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r1, [r4, #0x11c]
	ldr r0, [r4, #0x20]
	cmp r1, #0
	str r0, [sp, #0x10]
	addeq sp, sp, #0x20
	ldmeqia sp!, {r4, pc}
	ldr r0, [r1, #0x18]
	tst r0, #0xc
	addne sp, sp, #0x20
	ldmneia sp!, {r4, pc}
	add r0, r4, #0x44
	add r3, sp, #0x14
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r2, [sp, #0x14]
	ldr r0, [r4, #0x50]
	ldr r1, [sp, #0x18]
	add r0, r2, r0
	str r0, [sp, #0x14]
	ldr r0, [r4, #0x54]
	ldr r2, [sp, #0x1c]
	add r0, r1, r0
	str r0, [sp, #0x18]
	ldr r1, [r4, #0x58]
	add r0, r4, #0x20
	add r1, r2, r1
	str r1, [sp, #0x1c]
	str r0, [sp]
	mov r2, #0
	str r2, [sp, #4]
	str r2, [sp, #8]
	mov r1, r3
	add r0, r4, #0x370
	add r3, r4, #0x38
	str r2, [sp, #0xc]
	bl StageTask__Draw3DEx
	add r1, sp, #0x10
	str r1, [sp]
	mov r2, #0
	add r0, r4, #0x74
	str r2, [sp, #4]
	str r2, [sp, #8]
	add r1, sp, #0x14
	add r0, r0, #0x400
	add r3, r4, #0x38
	str r2, [sp, #0xc]
	bl StageTask__Draw3DEx
	add sp, sp, #0x20
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// The player breaks an item box of the track and gets what it holds.
NONMATCH_FUNC void Truck3DItemBox__OnDefend_21701EC(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Truck3DItemBox *box = (Truck3DItemBox *)rect2->parent;
    Player *player      = (Player *)rect1->parent;

    if (box == NULL || player == NULL)
        return;

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER || player->controlID != PLAYER_CONTROL_P1)
        return;

    PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_ITEM_BREAK);
    CreateEffectExplosion(&box->trackWork.gameWork.objWork, 0, 0, EXPLOSION_SMALL);
    BreakItemBox((ItemBox *)box, player, box->trackWork.gameWork.mapObject->left);
    CreateItemBoxReward(box->trackWork.gameWork.mapObject->left);
    box->trackWork.gameWork.objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
#else
// clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	ldr r4, [r1, #0x1c]
	ldr r5, [r0, #0x1c]
	cmp r4, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	cmp r5, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	ldrh r0, [r5, #0]
	cmp r0, #1
	ldreqb r0, [r5, #0x5d1]
	cmpeq r0, #0
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	mov ip, #0x29
	sub r1, ip, #0x2a
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, ip}
	bl PlaySfxEx
	mov r1, #0
	mov r0, r4
	mov r2, r1
	mov r3, #1
	bl CreateEffectExplosion
	ldr r1, [r4, #0x340]
	mov r0, r4
	ldrsb r2, [r1, #6]
	mov r1, r5
	bl BreakItemBox
	ldr r0, [r4, #0x340]
	ldrsb r0, [r0, #6]
	bl CreateItemBoxReward
	ldr r0, [r4, #0x18]
	orr r0, r0, #0xa
	str r0, [r4, #0x18]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// Sets up a bomb of the 3D track; one with a parameter waits above the track and drops when the truck comes near.
NONMATCH_FUNC Truck3DBomb *TruckBomb3D__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type)
{
#ifdef NON_MATCHING
    Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1800, TASK_GROUP(2), Truck3DBomb);
    if (task == HeapNull)
        return NULL;

    Truck3DBomb *work = TaskGetWork(task, Truck3DBomb);
    TaskInitWork8(work);

    GameObject__InitFromObject(&work->trackWork.gameWork, mapObject, x, y);

    work->trackWork.gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    work->trackWork.gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_ROTATION;
    work->trackWork.gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;

    ObjObjectAction3dBACLoad(&work->trackWork.gameWork.objWork, &work->aniBomb, "/act/ac_gmk_truck_bomb3d.bac", 0x800, 0x10, GetObjectDataWork(OBJDATAWORK_191),
                             gGameArchiveStage);
    Truck__SetupObjectSprite(&work->aniBomb.ani);
    work->trackWork.gameWork.objWork.scale.x = FLOAT_TO_FX32(1.5);
    work->trackWork.gameWork.objWork.scale.y = FLOAT_TO_FX32(1.5);
    work->trackWork.gameWork.objWork.scale.z = FLOAT_TO_FX32(1.5);

    work->trackWork.gameWork.colliders[1].parent = &work->trackWork.gameWork.objWork;
    ObjRect__SetBox3D(&work->trackWork.gameWork.colliders[1].rect, -16, -32, -8, 16, 0, 8);
    ObjRect__SetDefenceStat(&work->trackWork.gameWork.colliders[1], 0xFFFF, 0xFF);
    work->trackWork.gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->trackWork.gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;
    ObjRect__SetOnAttack(&work->trackWork.gameWork.colliders[1], TruckBomb3D__OnHit_217050C);

    if (mapObject->left != 0)
        SetTaskState(&work->trackWork.gameWork.objWork, TruckBomb3D__State_217044C);

    return work;
#else
// clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r3, #0x1800
	mov r7, r0
	mov r6, r1
	mov r5, r2
	str r3, [sp]
	mov r0, #2
	mov r2, #0
	str r0, [sp, #4]
	ldr r4, =0x00000484
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	mov r4, r0
	mov r0, #0
	bl OS_GetArenaLo
	cmp r4, r0
	addeq sp, sp, #0xc
	moveq r0, #0
	ldmeqia sp!, {r4, r5, r6, r7, pc}
	mov r0, r4
	bl GetTaskWork_
	ldr r2, =0x00000484
	mov r4, r0
	mov r1, #0
	bl MI_CpuFill8
	mov r0, r4
	mov r1, r7
	mov r2, r6
	mov r3, r5
	bl GameObject__InitFromObject
	ldr r1, [r4, #0x1c]
	mov r0, #0xbf
	orr r1, r1, #0x2100
	str r1, [r4, #0x1c]
	ldr r1, [r4, #0x20]
	orr r1, r1, #0x100
	str r1, [r4, #0x20]
	ldr r1, [r4, #0x18]
	orr r1, r1, #0x10
	str r1, [r4, #0x18]
	bl GetObjectFileWork
	mov r1, #0x10
	str r1, [sp]
	str r0, [sp, #4]
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	add r1, r4, #0x370
	str r2, [sp, #8]
	ldr r2, =aActAcGmkTruckB_1
	mov r3, #0x800
	bl ObjObjectAction3dBACLoad
	mov r0, #0x1d
	strb r0, [r4, #0x37a]
	mov r0, #7
	strb r0, [r4, #0x37b]
	ldr r1, [r4, #0x464]
	add r0, r4, #0x370
	orr r1, r1, #0x8000
	str r1, [r4, #0x464]
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite3D__ProcessAnimation
	ldr r1, [r4, #0x43c]
	mov r0, #0x1800
	orr r1, r1, #0x10
	str r1, [r4, #0x43c]
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	str r4, [r4, #0x274]
	mov r0, #0x10
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r3, #8
	str r3, [sp, #8]
	add r0, r4, #0x258
	sub r1, r3, #0x18
	sub r2, r3, #0x28
	sub r3, r3, #0x10
	bl ObjRect__SetBox3D
	add r0, r4, #0x258
	ldr r1, =0x0000FFFF
	mov r2, #0xff
	bl ObjRect__SetDefenceStat
	ldr r1, [r4, #0x270]
	ldr r0, =TruckBomb3D__OnHit_217050C
	orr r1, r1, #4
	orr r1, r1, #0x400
	str r1, [r4, #0x270]
	str r0, [r4, #0x278]
	ldrsb r0, [r7, #6]
	cmp r0, #0
	ldrne r0, =TruckBomb3D__State_217044C
	strne r0, [r4, #0xf4]
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}

// clang-format on
#endif
}

// A hanging bomb waits for the truck to come near, then falls to the track.
NONMATCH_FUNC void TruckBomb3D__State_217044C(Truck3DBomb *work)
{
#ifdef NON_MATCHING
    StageTask *parent = work->trackWork.gameWork.objWork.parentObj;
    if (parent == NULL)
        return;

    if ((work->trackWork.gameWork.flags & TRUCK_BOMB_FLAG_FALLING) != 0)
    {
        work->trackWork.gameWork.objWork.velocity.y += MultiplyFX(work->trackWork.gameWork.objWork.gravityStrength, g_obj.speed);
        if (work->trackWork.gameWork.objWork.velocity.y > work->trackWork.gameWork.objWork.terminalVelocity)
            work->trackWork.gameWork.objWork.velocity.y = work->trackWork.gameWork.objWork.terminalVelocity;

        work->trackWork.position.y += work->trackWork.gameWork.objWork.velocity.y;

        fx32 floor = ((Truck *)parent)->trackHeight + TRUCK_TRACK_DEPTH;
        if (floor <= work->trackWork.position.y)
        {
            work->trackWork.position.y = floor;
            SetTaskState(&work->trackWork.gameWork.objWork, NULL);
        }
    }
    else
    {
        s32 z = (parent->position.z - work->trackWork.gameWork.objWork.position.z) >> 12;
        s32 x = (parent->position.x - work->trackWork.gameWork.objWork.position.x) >> 12;

        if (x * x + z * z <= 240 * 240)
            work->trackWork.gameWork.flags |= TRUCK_BOMB_FLAG_FALLING;
    }
#else
// clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x11c]
	cmp r1, #0
	ldmeqia sp!, {r3, pc}
	ldr lr, [r0, #0x354]
	tst lr, #1
	beq _021704D0
	ldr r2, =g_obj
	ldr r3, [r0, #0xd8]
	ldr r2, [r2, #0x10]
	ldr lr, [r0, #0x9c]
	smull ip, r2, r3, r2
	adds r3, ip, #0x800
	adc r2, r2, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r2, lsl #20
	add r3, lr, r3
	str r3, [r0, #0x9c]
	ldr r2, [r0, #0xdc]
	cmp r3, r2
	strgt r2, [r0, #0x9c]
	ldr r3, [r0, #0x368]
	ldr r2, [r0, #0x9c]
	add r2, r3, r2
	str r2, [r0, #0x368]
	ldr r1, [r1, #0xe80]
	add r1, r1, #0x15000
	cmp r1, r2
	ldmgtia sp!, {r3, pc}
	str r1, [r0, #0x368]
	mov r1, #0
	str r1, [r0, #0xf4]
	ldmia sp!, {r3, pc}
_021704D0:
	ldr r3, [r1, #0x4c]
	ldr r2, [r0, #0x4c]
	ldr ip, [r1, #0x44]
	sub r1, r3, r2
	mov r2, r1, asr #0xc
	mul r1, r2, r2
	ldr r2, [r0, #0x44]
	sub r2, ip, r2
	mov r2, r2, asr #0xc
	mla r1, r2, r2, r1
	cmp r1, #0xe100
	orrle r1, lr, #1
	strle r1, [r0, #0x354]
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// The bomb blows up on what it touches.
NONMATCH_FUNC void TruckBomb3D__OnHit_217050C(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Truck3DBomb *bomb = (Truck3DBomb *)rect1->parent;
    StageTask *other  = rect2->parent;

    if (bomb == NULL)
        return;

    PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_ZAKO_DOWN);
    CreateEffectExplosion(other, 0, -FLOAT_TO_FX32(16.0), EXPLOSION_BIG);
    bomb->trackWork.gameWork.objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
#else
// clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	ldr r4, [r0, #0x1c]
	ldr r5, [r1, #0x1c]
	cmp r4, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	mov ip, #0x28
	sub r1, ip, #0x29
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, ip}
	bl PlaySfxEx
	mov r1, #0
	mov r0, r5
	sub r2, r1, #0x10000
	mov r3, #2
	bl CreateEffectExplosion
	ldr r0, [r4, #0x18]
	orr r0, r0, #0xa
	str r0, [r4, #0x18]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// Sets up a spike ball of the 3D track, which bounces.
NONMATCH_FUNC Truck3DSpike *TruckSpike3D__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type)
{
#ifdef NON_MATCHING
    Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1800, TASK_GROUP(2), Truck3DSpike);
    if (task == HeapNull)
        return NULL;

    Truck3DSpike *work = TaskGetWork(task, Truck3DSpike);
    TaskInitWork8(work);

    GameObject__InitFromObject(&work->trackWork.gameWork, mapObject, x, y);

    work->trackWork.gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    work->trackWork.gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_ROTATION;
    work->trackWork.gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;

    ObjObjectAction3dBACLoad(&work->trackWork.gameWork.objWork, &work->aniSpike, "/act/ac_gmk_truck_spike3d.bac", 0x800, 0x10, GetObjectDataWork(OBJDATAWORK_192),
                             gGameArchiveStage);
    Truck__SetupObjectSprite(&work->aniSpike.ani);
    work->trackWork.gameWork.objWork.scale.x = FLOAT_TO_FX32(1.5);
    work->trackWork.gameWork.objWork.scale.y = FLOAT_TO_FX32(1.5);
    work->trackWork.gameWork.objWork.scale.z = FLOAT_TO_FX32(1.5);

    work->trackWork.gameWork.colliders[1].parent = &work->trackWork.gameWork.objWork;
    ObjRect__SetBox3D(&work->trackWork.gameWork.colliders[1].rect, -16, -32, -8, 16, 0, 8);
    ObjRect__SetDefenceStat(&work->trackWork.gameWork.colliders[1], 0xFFFF, 0xFF);
    work->trackWork.gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->trackWork.gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;

    SetTaskState(&work->trackWork.gameWork.objWork, TruckSpike3D__State_2170714);

    return work;
#else
// clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r3, #0x1800
	mov r7, r0
	mov r6, r1
	mov r5, r2
	str r3, [sp]
	mov r0, #2
	mov r2, #0
	str r0, [sp, #4]
	ldr r4, =0x00000484
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	mov r4, r0
	mov r0, #0
	bl OS_GetArenaLo
	cmp r4, r0
	addeq sp, sp, #0xc
	moveq r0, #0
	ldmeqia sp!, {r4, r5, r6, r7, pc}
	mov r0, r4
	bl GetTaskWork_
	ldr r2, =0x00000484
	mov r4, r0
	mov r1, #0
	bl MI_CpuFill8
	mov r0, r4
	mov r1, r7
	mov r2, r6
	mov r3, r5
	bl GameObject__InitFromObject
	ldr r1, [r4, #0x1c]
	mov r0, #0xc0
	orr r1, r1, #0x2100
	str r1, [r4, #0x1c]
	ldr r1, [r4, #0x20]
	orr r1, r1, #0x100
	str r1, [r4, #0x20]
	ldr r1, [r4, #0x18]
	orr r1, r1, #0x10
	str r1, [r4, #0x18]
	bl GetObjectFileWork
	mov r1, #0x10
	str r1, [sp]
	str r0, [sp, #4]
	ldr r1, =gGameArchiveStage
	mov r0, r4
	ldr r2, [r1, #0]
	add r1, r4, #0x370
	str r2, [sp, #8]
	ldr r2, =aActAcGmkTruckS
	mov r3, #0x800
	bl ObjObjectAction3dBACLoad
	mov r0, #0x1d
	strb r0, [r4, #0x37a]
	mov r0, #7
	strb r0, [r4, #0x37b]
	ldr r1, [r4, #0x464]
	add r0, r4, #0x370
	orr r1, r1, #0x8000
	str r1, [r4, #0x464]
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite3D__ProcessAnimation
	ldr r1, [r4, #0x43c]
	mov r0, #0x1800
	orr r1, r1, #0x10
	str r1, [r4, #0x43c]
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	str r4, [r4, #0x274]
	mov r0, #0x10
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r3, #8
	str r3, [sp, #8]
	add r0, r4, #0x258
	sub r1, r3, #0x18
	sub r2, r3, #0x28
	sub r3, r3, #0x10
	bl ObjRect__SetBox3D
	add r0, r4, #0x258
	ldr r1, =0x0000FFFF
	mov r2, #0xff
	bl ObjRect__SetDefenceStat
	ldr r0, [r4, #0x270]
	ldr r1, =TruckSpike3D__State_2170714
	orr r0, r0, #4
	orr r0, r0, #0x400
	str r0, [r4, #0x270]
	mov r0, r4
	str r1, [r4, #0xf4]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}

// clang-format on
#endif
}

// Makes the spike ball fall and bounce on the track.
NONMATCH_FUNC void TruckSpike3D__State_2170714(Truck3DSpike *work)
{
#ifdef NON_MATCHING
    StageTask *parent = work->trackWork.gameWork.objWork.parentObj;
    if (parent == NULL)
        return;

    work->trackWork.gameWork.objWork.velocity.y += MultiplyFX(work->trackWork.gameWork.objWork.gravityStrength, g_obj.speed);
    if (work->trackWork.gameWork.objWork.velocity.y > work->trackWork.gameWork.objWork.terminalVelocity)
        work->trackWork.gameWork.objWork.velocity.y = work->trackWork.gameWork.objWork.terminalVelocity;

    work->trackWork.position.y += work->trackWork.gameWork.objWork.velocity.y;

    if (((Truck *)parent)->trackHeight + TRUCK_TRACK_DEPTH <= work->trackWork.position.y)
        work->trackWork.gameWork.objWork.velocity.y = -0x3D00;
#else
// clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x11c]
	cmp r1, #0
	ldmeqia sp!, {r3, pc}
	ldr r2, =g_obj
	ldr r3, [r0, #0xd8]
	ldr r2, [r2, #0x10]
	ldr lr, [r0, #0x9c]
	smull ip, r2, r3, r2
	adds r3, ip, #0x800
	adc r2, r2, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r2, lsl #20
	add r3, lr, r3
	str r3, [r0, #0x9c]
	ldr r2, [r0, #0xdc]
	cmp r3, r2
	strgt r2, [r0, #0x9c]
	ldr r3, [r0, #0x368]
	ldr r2, [r0, #0x9c]
	add r2, r3, r2
	str r2, [r0, #0x368]
	ldr r1, [r1, #0xe80]
	add r1, r1, #0x15000
	cmp r1, r2
	movle r1, #0x3d00
	rsble r1, r1, #0
	strle r1, [r0, #0x9c]
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// Sets up a pool of lava of the 3D track: a textured quad with an animated palette, which hurts unless the map
// object's parameter says otherwise.
NONMATCH_FUNC Truck3DLava *TruckLava3D__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type)
{
#ifdef NON_MATCHING
    Task *task = CreateStageTask(TruckLava3D__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1800, TASK_GROUP(2), Truck3DLava);
    if (task == HeapNull)
        return NULL;

    Truck3DLava *work = TaskGetWork(task, Truck3DLava);
    TaskInitWork8(work);

    GameObject__InitFromObject(&work->trackWork.gameWork, mapObject, x, y);

    work->drawData = HeapAllocHead(HEAP_SYSTEM, TRUCK_LAVA_DL_SIZE);
    work->trackWork.gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    work->trackWork.gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_ROTATION;
    work->trackWork.gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;

    u16 animID = mapObject->left == 0 ? 1 : 0;

    void *lavaFile      = ObjDataLoad(NULL, "/act/ac_gmk_truck_lava.bac", gGameArchiveStage);
    work->vramTexture = VRAMSystem__AllocTexture(0x800, FALSE);
    work->vramPalette = VRAMSystem__AllocPalette(0x10, FALSE);

    AnimatorSprite3D aniLava;
    AnimatorSprite3D__Init(&aniLava, 0, lavaFile, animID, ANIMATOR_FLAG_NONE, work->vramTexture, work->vramPalette);
    AnimatorSprite3D__ProcessAnimationFast(&aniLava);

    InitPaletteAnimator(&work->aniPalette, ObjDataLoad(NULL, "/bpa/gmk_truck_lava.bpa", gGameArchiveStage), 0, ANIMATORBPA_FLAG_CAN_LOOP, PALETTE_MODE_TEXTURE,
                        work->vramPalette);

    G3_BeginMakeDL(&work->gxdlInfo, work->drawData, TRUCK_LAVA_DL_SIZE);
    G3C_PolygonAttr(&work->gxdlInfo, 0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31, GX_POLYGON_ATTR_MISC_FOG);
    G3C_TexPlttBase(&work->gxdlInfo, VRAMKEY_TO_KEY(work->vramPalette) & 0x1FFFF, GX_TEXFMT_PLTT16);
    G3C_TexImageParam(&work->gxdlInfo, GX_TEXFMT_PLTT16, GX_TEXGEN_TEXCOORD, GX_TEXSIZE_S64, GX_TEXSIZE_T64, GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE,
                      GX_TEXPLTTCOLOR0_TRNS, VRAMKEY_TO_KEY(work->vramTexture) & 0x7FFFF);
    G3C_MtxMode(&work->gxdlInfo, GX_MTXMODE_TEXTURE);

    MtxFx43 mtx;
    MTX_Identity43(&mtx);
    G3C_LoadMtx43(&work->gxdlInfo, &mtx);

    G3C_MtxMode(&work->gxdlInfo, GX_MTXMODE_POSITION);
    G3C_Begin(&work->gxdlInfo, GX_BEGIN_QUAD_STRIP);
    G3C_Color(&work->gxdlInfo, GX_RGB(31, 31, 31));

    s32 i;
    for (i = 0; i < 4; i++)
    {
        G3C_TexCoord(&work->gxdlInfo, TruckLavaTexCoords[i][0], TruckLavaTexCoords[i][1]);
        G3C_Vtx(&work->gxdlInfo, TruckLavaVertices[i].x >> 9, TruckLavaVertices[i].y >> 9, TruckLavaVertices[i].z >> 9);
    }

    G3C_End(&work->gxdlInfo);
    G3_EndMakeDL(&work->gxdlInfo);
    DC_FlushRange(work->drawData, TRUCK_LAVA_DL_SIZE);

    SetTaskOutFunc(&work->trackWork.gameWork.objWork, TruckLava3D__Draw_2170B24);

    work->trackWork.gameWork.colliders[1].parent = &work->trackWork.gameWork.objWork;
    ObjRect__SetBox3D(&work->trackWork.gameWork.colliders[1].rect, -24, -64, -70, 24, 0, 70);
    if (mapObject->left != 0)
        ObjRect__SetAttackStat(&work->trackWork.gameWork.colliders[1], 4, 0x40);
    ObjRect__SetDefenceStat(&work->trackWork.gameWork.colliders[1], 0xFFFF, 0xFF);
    work->trackWork.gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;

    return work;
#else
// clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0x148
	mov r3, #0x1800
	mov r8, r0
	mov r6, r1
	mov r4, r2
	mov r2, #0
	str r3, [sp]
	mov r5, #2
	str r5, [sp, #4]
	mov r5, #0x3b0
	ldr r0, =StageTask_Main
	ldr r1, =TruckLava3D__Destructor
	mov r3, r2
	str r5, [sp, #8]
	bl TaskCreate_
	mov r5, r0
	mov r0, #0
	bl OS_GetArenaLo
	cmp r5, r0
	addeq sp, sp, #0x148
	moveq r0, #0
	ldmeqia sp!, {r4, r5, r6, r7, r8, pc}
	mov r0, r5
	bl GetTaskWork_
	mov r5, r0
	mov r1, #0
	mov r2, #0x3b0
	bl MI_CpuFill8
	mov r0, r5
	mov r1, r8
	mov r2, r6
	mov r3, r4
	bl GameObject__InitFromObject
	mov r0, #0x100
	bl _AllocHeadHEAP_SYSTEM
	str r0, [r5, #0x3ac]
	ldr r0, [r5, #0x1c]
	orr r0, r0, #0x2100
	str r0, [r5, #0x1c]
	ldr r0, [r5, #0x20]
	orr r0, r0, #0x100
	str r0, [r5, #0x20]
	ldr r0, [r5, #0x18]
	orr r0, r0, #0x10
	str r0, [r5, #0x18]
	ldrsb r0, [r8, #6]
	cmp r0, #0
	moveq r1, #1
	movne r1, #0
	ldr r0, =gGameArchiveStage
	mov r3, r1, lsl #0x10
	ldr r2, [r0, #0]
	ldr r1, =aActAcGmkTruckL
	mov r0, #0
	mov r6, r3, lsr #0x10
	bl ObjDataLoad
	mov r4, r0
	mov r0, #0x800
	mov r1, #0
	bl VRAMSystem__AllocTexture
	str r0, [r5, #0x390]
	mov r0, #0x10
	mov r1, #0
	bl VRAMSystem__AllocPalette
	str r0, [r5, #0x394]
	mov r1, #0
	str r1, [sp]
	mov r2, r4
	ldr r4, [r5, #0x390]
	mov r3, r6
	str r4, [sp, #4]
	ldr r4, [r5, #0x394]
	add r0, sp, #0x44
	str r4, [sp, #8]
	bl AnimatorSprite3D__Init
	mov r1, #0
	add r0, sp, #0x44
	mov r2, r1
	bl AnimatorSprite3D__ProcessAnimation
	ldr r2, =gGameArchiveStage
	ldr r1, =aBpaGmkTruckLav
	ldr r2, [r2, #0]
	mov r0, #0
	bl ObjDataLoad
	mov r1, r0
	mov r0, #5
	str r0, [sp]
	ldr r2, [r5, #0x394]
	add r0, r5, #0x370
	str r2, [sp, #4]
	mov r2, #0
	mov r3, #2
	bl InitPaletteAnimator
	ldr r1, [r5, #0x3ac]
	add r0, r5, #0x398
	mov r2, #0x100
	bl G3_BeginMakeDL
	mov r1, #0
	str r1, [sp]
	mov r0, #0x1f
	str r0, [sp, #4]
	mov r0, #0x8000
	str r0, [sp, #8]
	add r0, r5, #0x398
	mov r2, r1
	mov r3, #3
	bl G3C_PolygonAttr
	ldr r3, [r5, #0x394]
	ldr r1, =0x0001FFFF
	add r0, r5, #0x398
	mov r2, #3
	and r1, r3, r1
	bl G3C_TexPlttBase
	mov r1, #3
	str r1, [sp]
	mov r0, #0
	str r0, [sp, #4]
	str r0, [sp, #8]
	mov r2, #1
	str r2, [sp, #0xc]
	ldr r3, [r5, #0x390]
	rsb r0, r2, #0x80000
	and r0, r3, r0
	str r0, [sp, #0x10]
	add r0, r5, #0x398
	mov r3, r1
	bl G3C_TexImageParam
	add r0, r5, #0x398
	mov r1, #3
	bl G3C_MtxMode
	add r0, sp, #0x14
	bl MTX_Identity43_
	add r1, sp, #0x14
	add r0, r5, #0x398
	bl G3C_LoadMtx43
	add r0, r5, #0x398
	mov r1, #1
	bl G3C_MtxMode
	add r0, r5, #0x398
	mov r1, #3
	bl G3C_Begin
	ldr r1, =0x00007FFF
	add r0, r5, #0x398
	bl G3C_Color
	ldr r7, =Truck__stru_21885DC
	ldr r4, =Truck__stru_21885BC
	mov r6, #0
_021709DC:
	add r0, r4, r6, lsl #3
	ldmia r0, {r1, r2}
	add r0, r5, #0x398
	bl G3C_TexCoord
	ldmia r7, {r1, r2}
	ldr r0, [r7, #8]
	mov r1, r1, lsl #7
	mov r3, r0, lsl #7
	mov r2, r2, lsl #7
	add r0, r5, #0x398
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	mov r3, r3, asr #0x10
	bl G3C_Vtx
	add r6, r6, #1
	cmp r6, #4
	add r7, r7, #0xc
	blt _021709DC
	add r0, r5, #0x398
	bl G3C_End
	add r0, r5, #0x398
	bl G3_EndMakeDL
	ldr r0, [r5, #0x3ac]
	mov r1, #0x100
	bl DC_FlushRange
	ldr r1, =TruckLava3D__Draw_2170B24
	mov r0, #0x18
	str r1, [r5, #0xfc]
	str r5, [r5, #0x274]
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r3, #0x46
	str r3, [sp, #8]
	add r0, r5, #0x258
	sub r1, r3, #0x5e
	sub r2, r3, #0x86
	sub r3, r3, #0x8c
	bl ObjRect__SetBox3D
	ldrsb r0, [r8, #6]
	cmp r0, #0
	beq _02170A94
	add r0, r5, #0x258
	mov r1, #4
	mov r2, #0x40
	bl ObjRect__SetAttackStat
_02170A94:
	ldr r1, =0x0000FFFF
	add r0, r5, #0x258
	mov r2, #0xff
	bl ObjRect__SetDefenceStat
	ldr r1, [r5, #0x270]
	mov r0, r5
	orr r1, r1, #0x400
	str r1, [r5, #0x270]
	add sp, sp, #0x148
	ldmia sp!, {r4, r5, r6, r7, r8, pc}

// clang-format on
#endif
}

// Releases the lava's palette animation, display list and video memory.
NONMATCH_FUNC void TruckLava3D__Destructor(Task *task)
{
#ifdef NON_MATCHING
    Truck3DLava *work = TaskGetWork(task, Truck3DLava);

    ReleasePaletteAnimator(&work->aniPalette);
    HeapFree(HEAP_SYSTEM, work->drawData);
    VRAMSystem__FreeTexture(work->vramTexture);
    VRAMSystem__FreePalette(work->vramPalette);
    GameObject__Destructor(task);
#else
// clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	add r0, r4, #0x370
	bl ReleasePaletteAnimator
	ldr r0, [r4, #0x3ac]
	bl _FreeHEAP_SYSTEM
	ldr r0, [r4, #0x390]
	bl VRAMSystem__FreeTexture
	ldr r0, [r4, #0x394]
	bl VRAMSystem__FreePalette
	mov r0, r5
	bl GameObject__Destructor
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// Draws the lava quad under the truck's camera, turned with the track.
NONMATCH_FUNC void TruckLava3D__Draw_2170B24(void)
{
#ifdef NON_MATCHING
    Truck3DLava *work = TaskGetWorkCurrent(Truck3DLava);
    StageTask *parent = work->trackWork.gameWork.objWork.parentObj;

    if (parent == NULL || (parent->flag & (STAGE_TASK_FLAG_DESTROYED | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME)) != 0)
        return;

    AnimatePalette(&work->aniPalette);
    if (CheckPaletteAnimationIsValid(&work->aniPalette))
        DrawAnimatedPalette(&work->aniPalette);

    VecFx32 scale = TruckLavaScale;

    fx32 camX;
    fx32 camY;
    Truck__GetCamera(&camX, &camY);

    FXMatrix33 rotation;
    u16 angle = -work->trackWork.gameWork.objWork.dir.y;
    MTX_RotY33(rotation.nnMtx, SinFX(angle), CosFX(angle));

    VecFx32 translation;
    translation.x = work->trackWork.gameWork.objWork.position.x - camX;
    translation.y = -(work->trackWork.gameWork.objWork.position.y - camY);
    translation.z = work->trackWork.gameWork.objWork.position.z;

    NNS_G3dGlbSetBaseScale(&scale);
    NNS_G3dGlbSetBaseRot(rotation.nnMtx);
    NNS_G3dGlbSetBaseTrans(&translation);
    NNS_G3dGeMtxMode(GX_MTXMODE_POSITION);
    NNS_G3dGlbFlushP();
    NNS_G3dGeSendDL(work->drawData, G3_GetDLSize(&work->gxdlInfo));
#else
// clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #0x48
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x11c]
	cmp r0, #0
	addeq sp, sp, #0x48
	ldmeqia sp!, {r4, pc}
	ldr r0, [r0, #0x18]
	tst r0, #0xc
	addne sp, sp, #0x48
	ldmneia sp!, {r4, pc}
	add r0, r4, #0x370
	bl AnimatePalette
	add r0, r4, #0x370
	bl CheckPaletteAnimationIsValid
	cmp r0, #0
	beq _02170B74
	add r0, r4, #0x370
	bl DrawAnimatedPalette
_02170B74:
	ldr r0, =Truck__stru_21885B0
	add r3, sp, #0x3c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, =g_obj
	ldr r2, [r0, #0x40]
	cmp r2, #0
	beq _02170BA4
	add r0, sp, #8
	add r1, sp, #4
	blx r2
	b _02170BB4
_02170BA4:
	ldr r1, [r0, #0x2c]
	str r1, [sp, #8]
	ldr r0, [r0, #0x30]
	str r0, [sp, #4]
_02170BB4:
	ldrh r1, [r4, #0x32]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0xc
	rsb r1, r1, #0
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	ldr r2, [r4, #0x44]
	ldr r0, [sp, #8]
	ldr r1, [sp, #4]
	sub r0, r2, r0
	str r0, [sp, #0x30]
	ldr r2, [r4, #0x48]
	add r0, sp, #0x3c
	sub r1, r2, r1
	rsb r1, r1, #0
	str r1, [sp, #0x34]
	ldr r1, [r4, #0x4c]
	str r1, [sp, #0x38]
	bl NNS_G3dGlbSetBaseScale
	ldr r1, =NNS_G3dGlb+0x000000BC
	add r0, sp, #0xc
	bl MI_Copy36B
	ldr r1, =NNS_G3dGlb
	add r0, sp, #0x30
	ldr r2, [r1, #0xfc]
	bic r2, r2, #0xa4
	str r2, [r1, #0xfc]
	bl NNS_G3dGlbSetBaseTrans
	mov r2, #1
	str r2, [sp]
	mov r0, #0x10
	add r1, sp, #0
	bl NNS_G3dGeBufferOP_N
	bl NNS_G3dGlbFlushP
	ldr r1, [r4, #0x398]
	ldr r0, [r4, #0x3a0]
	tst r1, #3
	ldrne r1, [r4, #0x39c]
	sub r1, r1, r0
	ldr r0, [r4, #0x3ac]
	bl NNS_G3dGeSendDL
	add sp, sp, #0x48
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// Releases everything the truck loaded.
NONMATCH_FUNC void Truck__Destructor(Task *task)
{
#ifdef NON_MATCHING
    Truck *work = TaskGetWork(task, Truck);

    work->gameWork.collisionObject.work.parent    = NULL;
    work->gameWork.collisionObject.work.diff_data = NULL;
    HeapFree(HEAP_SYSTEM, work->cmdList);

    s32 i;
    for (i = 0; i < TRUCK_TRACK_MODELS; i++)
    {
        AnimatorMDL__Release(&work->aniTruckTrack[i]);
    }

    AnimatorSprite3D__Release(&work->aniRing);
    AnimatorSprite3D__Release(&work->aniRingSparkle);
    AnimatorSprite3D__Release(&work->aniCandle1);
    work->aniCandle2.animatorSprite.vramPalette = NULL; // shared with the first candle, freed there
    AnimatorSprite3D__Release(&work->aniCandle2);
    ReleasePaletteAnimator(&work->palCandle);
    NNS_SndPlayerStopSeq(work->gameWork.objWork.sequencePlayerPtr, 0);
    GameObject__Destructor(task);
#else
// clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	str r0, [r4, #0x2d8]
	str r0, [r4, #0x2fc]
	add r0, r4, #0x3000
	ldr r0, [r0, #0xd58]
	bl _FreeHEAP_SYSTEM
	add r7, r4, #0x4e0
	mov r6, #0
_02170CCC:
	mov r0, r7
	bl AnimatorMDL__Release
	add r6, r6, #1
	cmp r6, #6
	add r7, r7, #0x144
	blt _02170CCC
	add r0, r4, #0x78
	add r0, r0, #0xc00
	bl AnimatorSprite3D__Release
	add r0, r4, #0x17c
	add r0, r0, #0xc00
	bl AnimatorSprite3D__Release
	add r0, r4, #0x15c
	add r0, r0, #0x3c00
	bl AnimatorSprite3D__Release
	add r0, r4, #0xe60
	add r1, r4, #0x3000
	mov r2, #0
	add r0, r0, #0x3000
	str r2, [r1, #0xf3c]
	bl AnimatorSprite3D__Release
	add r0, r4, #0x364
	add r0, r0, #0x3c00
	bl ReleasePaletteAnimator
	ldr r0, [r4, #0x138]
	mov r1, #0
	bl NNS_SndPlayerStopSeq
	mov r0, r5
	bl GameObject__Destructor
	ldmia sp!, {r3, r4, r5, r6, r7, pc}

// clang-format on
#endif
}

// The empty truck rolls to a stop, with its rolling sound while it moves.
NONMATCH_FUNC void Truck__State_2170D44(Truck *work)
{
#ifdef NON_MATCHING
    if ((work->gameWork.flags & TRUCK_FLAG_ROLL_SOUND) == 0 && (work->gameWork.objWork.move.x != 0 || work->gameWork.objWork.move.y != 0))
    {
        work->gameWork.flags |= TRUCK_FLAG_ROLL_SOUND;
        PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TRUCK_START);
    }
    else if ((work->gameWork.flags & TRUCK_FLAG_ROLL_SOUND) != 0 && work->gameWork.objWork.move.x == 0 && work->gameWork.objWork.move.y == 0)
    {
        work->gameWork.flags &= ~TRUCK_FLAG_ROLL_SOUND;
        NNS_SndPlayerStopSeq(work->gameWork.objWork.sequencePlayerPtr, 0);
    }

    work->gameWork.objWork.groundVel  = ObjSpdDownSet(work->gameWork.objWork.groundVel, FLOAT_TO_FX32(0.03125));
    work->gameWork.objWork.velocity.x = ObjSpdDownSet(work->gameWork.objWork.velocity.x, FLOAT_TO_FX32(0.03125));
    if (work->gameWork.objWork.flow.x < 0)
        work->gameWork.objWork.flow.x = 0;
#else
// clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x354]
	ands r1, r0, #0x10
	bne _02170DA4
	ldr r0, [r4, #0xbc]
	cmp r0, #0
	ldreq r0, [r4, #0xc0]
	cmpeq r0, #0
	beq _02170DA4
	ldr r1, [r4, #0x354]
	mov r0, #0x61
	orr r1, r1, #0x10
	str r1, [r4, #0x354]
	mov r1, #0
	str r1, [sp]
	sub r1, r0, #0x62
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	b _02170DD8
_02170DA4:
	cmp r1, #0
	beq _02170DD8
	ldr r0, [r4, #0xbc]
	cmp r0, #0
	ldreq r0, [r4, #0xc0]
	cmpeq r0, #0
	bne _02170DD8
	ldr r0, [r4, #0x354]
	mov r1, #0
	bic r0, r0, #0x10
	str r0, [r4, #0x354]
	ldr r0, [r4, #0x138]
	bl NNS_SndPlayerStopSeq
_02170DD8:
	ldr r0, [r4, #0xc8]
	mov r1, #0x80
	bl ObjSpdDownSet
	str r0, [r4, #0xc8]
	ldr r0, [r4, #0x98]
	mov r1, #0x80
	bl ObjSpdDownSet
	str r0, [r4, #0x98]
	ldr r0, [r4, #0xb0]
	cmp r0, #0
	movlt r0, #0
	strlt r0, [r4, #0xb0]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// The truck rides the rails with the player in it: it leaves them over a gap, or jumps when A or B is pressed.
NONMATCH_FUNC void Truck__State_2170E10(Truck *work)
{
#ifdef NON_MATCHING
    Truck__Func_21711D8(work);

    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) == 0)
    {
        work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
        SetTaskState(&work->gameWork.objWork, Truck__State_2171064);
        work->gameWork.objWork.velocity.x = MultiplyFX(work->gameWork.objWork.groundVel, CosFX(work->gameWork.objWork.dir.z));
        work->gameWork.objWork.velocity.y = MultiplyFX(work->gameWork.objWork.groundVel, SinFX(work->gameWork.objWork.dir.z));
        work->gameWork.flags |= TRUCK_FLAG_NO_AIR_JUMP;
        NNS_SndPlayerStopSeq(work->gameWork.objWork.sequencePlayerPtr, 0);
        return;
    }

    Player *player = (Player *)work->gameWork.parent;
    if (player == NULL || player->gimmickObj != &work->gameWork || (player->playerFlag & PLAYER_FLAG_DEATH) != 0)
        return;

    if ((player->inputKeyPress & (PAD_BUTTON_A | PAD_BUTTON_B)) == 0)
        return;

    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    SetTaskState(&work->gameWork.objWork, Truck__State_2171064);
    work->gameWork.objWork.velocity.x = MultiplyFX(work->gameWork.objWork.groundVel, CosFX(work->gameWork.objWork.dir.z));
    work->gameWork.objWork.velocity.y = MultiplyFX(work->gameWork.objWork.groundVel, SinFX(work->gameWork.objWork.dir.z));
    work->gameWork.objWork.velocity.x += MultiplyFX(SinFX(work->gameWork.objWork.dir.z), FLOAT_TO_FX32(4.0));
    work->gameWork.objWork.velocity.y += MultiplyFX(CosFX(work->gameWork.objWork.dir.z), -FLOAT_TO_FX32(4.0));
    work->gameWork.flags &= ~TRUCK_FLAG_NO_AIR_JUMP;
    ObjRect__SetAttackStat(&work->gameWork.colliders[0], 2, 0x40);
    NNS_SndPlayerStopSeq(work->gameWork.objWork.sequencePlayerPtr, 0);
    PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_JUMP);
#else
// clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #8
	mov r4, r0
	bl Truck__Func_21711D8
	ldr r2, [r4, #0x1c]
	tst r2, #1
	bne _02170EC4
	orr r1, r2, #0x10
	orr r1, r1, #0x8000
	str r1, [r4, #0x1c]
	ldr r0, =Truck__State_2171064
	ldr r3, =FX_SinCosTable_
	str r0, [r4, #0xf4]
	ldrh r0, [r4, #0x34]
	ldr r2, [r4, #0xc8]
	mov r1, #0
	mov r0, r0, asr #4
	mov r0, r0, lsl #1
	add r0, r0, #1
	mov r0, r0, lsl #1
	ldrsh r0, [r3, r0]
	smull r5, r0, r2, r0
	adds r2, r5, #0x800
	adc r0, r0, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r0, lsl #20
	str r2, [r4, #0x98]
	ldrh r0, [r4, #0x34]
	ldr r2, [r4, #0xc8]
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r0, [r3, r0]
	smull r3, r0, r2, r0
	adds r2, r3, #0x800
	adc r0, r0, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r0, lsl #20
	str r2, [r4, #0x9c]
	ldr r0, [r4, #0x354]
	orr r0, r0, #4
	str r0, [r4, #0x354]
	ldr r0, [r4, #0x138]
	bl NNS_SndPlayerStopSeq
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_02170EC4:
	ldr r1, [r4, #0x35c]
	cmp r1, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldr r0, [r1, #0x6d8]
	cmp r0, r4
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldr r0, [r1, #0x5d8]
	tst r0, #0x400
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	add r0, r1, #0x700
	ldrh r0, [r0, #0x22]
	tst r0, #3
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	orr r1, r2, #0x10
	orr r1, r1, #0x8000
	ldr r0, =Truck__State_2171064
	str r1, [r4, #0x1c]
	str r0, [r4, #0xf4]
	ldrh r1, [r4, #0x34]
	mov r6, #0x800
	mov r0, #0
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r1, r1, #1
	ldr ip, =FX_SinCosTable_
	mov r1, r1, lsl #1
	ldrsh r1, [ip, r1]
	ldr r2, [r4, #0xc8]
	sub r5, r0, #1
	smull r1, r0, r2, r1
	adds r1, r1, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r4, #0x98]
	ldrh r0, [r4, #0x34]
	ldr r3, [r4, #0xc8]
	sub lr, r6, #0x4800
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r2, [ip, r0]
	add r0, r4, #0x218
	mov r1, #2
	smull r7, r2, r3, r2
	adds r3, r7, #0x800
	adc r2, r2, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r2, lsl #20
	str r3, [r4, #0x9c]
	ldrh r7, [r4, #0x34]
	ldr r3, [r4, #0x98]
	mov r2, #0x40
	mov r7, r7, asr #4
	mov r7, r7, lsl #2
	ldrsh r8, [ip, r7]
	mov r7, r8, asr #0x1f
	mov r7, r7, lsl #0xe
	adds r9, r6, r8, lsl #14
	orr r7, r7, r8, lsr #18
	adc r6, r7, #0
	mov r7, r9, lsr #0xc
	orr r7, r7, r6, lsl #20
	add r3, r3, r7
	str r3, [r4, #0x98]
	ldrh r6, [r4, #0x34]
	ldr r3, [r4, #0x9c]
	mov r6, r6, asr #4
	mov r6, r6, lsl #1
	add r6, r6, #1
	mov r6, r6, lsl #1
	ldrsh r6, [ip, r6]
	umull r7, ip, r6, lr
	mla ip, r6, r5, ip
	mov r5, r6, asr #0x1f
	mla ip, r5, lr, ip
	adds r6, r7, #0x800
	adc r5, ip, #0
	mov r6, r6, lsr #0xc
	orr r6, r6, r5, lsl #20
	add r3, r3, r6
	str r3, [r4, #0x9c]
	ldr r3, [r4, #0x354]
	bic r3, r3, #4
	str r3, [r4, #0x354]
	bl ObjRect__SetAttackStat
	ldr r0, [r4, #0x138]
	mov r1, #0
	bl NNS_SndPlayerStopSeq
	mov r0, #0
	str r0, [sp]
	mov r1, #2
	str r1, [sp, #4]
	sub r1, r1, #3
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}

// clang-format on
#endif
}

// The truck is in the air: it levels out, and lands back on the rails.
NONMATCH_FUNC void Truck__State_2171064(Truck *work)
{
#ifdef NON_MATCHING
    Truck__Func_21711D8(work);

    work->gameWork.objWork.dir.z = ObjRoopMove16(work->gameWork.objWork.dir.z, FLOAT_DEG_TO_IDX(0.0), FLOAT_DEG_TO_IDX(2.8125));

    Player *player = (Player *)work->gameWork.parent;
    if (player != NULL && player->gimmickObj == &work->gameWork && (player->playerFlag & PLAYER_FLAG_DEATH) == 0 && (work->gameWork.flags & TRUCK_FLAG_NO_AIR_JUMP) == 0
        && (player->inputKeyPress & (PAD_BUTTON_A | PAD_BUTTON_B)) != 0)
    {
        if (work->gameWork.objWork.velocity.y < -FLOAT_TO_FX32(0.25))
            work->gameWork.objWork.velocity.y = -FLOAT_TO_FX32(0.015625);
    }

    if (work->gameWork.objWork.velocity.y > 0)
        work->gameWork.flags |= TRUCK_FLAG_NO_AIR_JUMP;

    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) == 0)
        return;

    work->gameWork.objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES);
    SetTaskState(&work->gameWork.objWork, Truck__State_2170E10);
    if (MATH_ABS(work->gameWork.objWork.groundVel) < MATH_ABS(work->gameWork.objWork.velocity.x))
        work->gameWork.objWork.groundVel = work->gameWork.objWork.velocity.x;
    work->gameWork.objWork.groundVel += MultiplyFX(MATH_ABS(work->gameWork.objWork.velocity.x), SinFX(work->gameWork.objWork.dir.z));
    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.objWork.velocity.y = 0;
    ObjRect__SetAttackStat(&work->gameWork.colliders[0], 0, 0);
    work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TRUCK_RUN);
#else
// clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	bl Truck__Func_21711D8
	ldrh r0, [r4, #0x34]
	mov r1, #0
	mov r2, #0x200
	bl ObjRoopMove16
	strh r0, [r4, #0x34]
	ldr r1, [r4, #0x35c]
	cmp r1, #0
	beq _021710E0
	ldr r0, [r1, #0x6d8]
	cmp r0, r4
	bne _021710E0
	ldr r0, [r1, #0x5d8]
	tst r0, #0x400
	bne _021710E0
	ldr r0, [r4, #0x354]
	tst r0, #4
	bne _021710E0
	add r0, r1, #0x700
	ldrh r0, [r0, #0x22]
	tst r0, #3
	beq _021710E0
	mov r0, #0x400
	ldr r1, [r4, #0x9c]
	rsb r0, r0, #0
	cmp r1, r0
	addlt r0, r0, #0x3c0
	strlt r0, [r4, #0x9c]
_021710E0:
	ldr r0, [r4, #0x9c]
	cmp r0, #0
	ldrgt r0, [r4, #0x354]
	orrgt r0, r0, #4
	strgt r0, [r4, #0x354]
	ldr r2, [r4, #0x1c]
	tst r2, #1
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	ldr r0, =0xFFFF7FEF
	ldr r1, =Truck__State_2170E10
	and r0, r2, r0
	str r0, [r4, #0x1c]
	str r1, [r4, #0xf4]
	ldr r0, [r4, #0x98]
	ldr r2, [r4, #0xc8]
	cmp r0, #0
	rsblt r1, r0, #0
	movge r1, r0
	cmp r2, #0
	rsblt r2, r2, #0
	cmp r2, r1
	strlt r0, [r4, #0xc8]
	ldrh r1, [r4, #0x34]
	ldr r2, [r4, #0x98]
	ldr r0, =FX_SinCosTable_
	mov r1, r1, asr #4
	mov r1, r1, lsl #2
	cmp r2, #0
	ldrsh r0, [r0, r1]
	rsblt r2, r2, #0
	smull r1, r0, r2, r0
	adds r1, r1, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	ldr r2, [r4, #0xc8]
	orr r1, r1, r0, lsl #20
	add r0, r2, r1
	mov r1, #0
	str r0, [r4, #0xc8]
	str r1, [r4, #0x98]
	mov r2, r1
	str r1, [r4, #0x9c]
	add r0, r4, #0x218
	bl ObjRect__SetAttackStat
	ldr r2, [r4, #0x230]
	mov r0, #0x62
	bic r2, r2, #4
	str r2, [r4, #0x230]
	mov r2, #0
	str r2, [sp]
	sub r1, r0, #0x63
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// The truck's speed: it loses a little each frame and is pushed back up, never settling under the cruise speed.
NONMATCH_FUNC void Truck__Func_21711D8(Truck *work)
{
#ifdef NON_MATCHING
    fx32 groundVel = work->gameWork.objWork.groundVel;
    fx32 velocity  = work->gameWork.objWork.velocity.x;

    work->gameWork.objWork.groundVel  = ObjSpdDownSet(work->gameWork.objWork.groundVel, FLOAT_TO_FX32(0.015625));
    work->gameWork.objWork.velocity.x = ObjSpdDownSet(work->gameWork.objWork.velocity.x, FLOAT_TO_FX32(0.015625));

    if (groundVel < TRUCK_CRUISE_SPEED)
        work->gameWork.objWork.groundVel = ObjSpdUpSet(work->gameWork.objWork.groundVel, FLOAT_TO_FX32(0.5), TRUCK_TOP_SPEED);
    if (groundVel > TRUCK_CRUISE_SPEED && work->gameWork.objWork.groundVel < TRUCK_CRUISE_SPEED)
        work->gameWork.objWork.groundVel = TRUCK_CRUISE_SPEED;

    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) == 0)
        return;

    if (velocity < TRUCK_CRUISE_SPEED)
        work->gameWork.objWork.velocity.x = ObjSpdUpSet(work->gameWork.objWork.velocity.x, FLOAT_TO_FX32(0.5), TRUCK_TOP_SPEED);
    if (velocity > TRUCK_CRUISE_SPEED && work->gameWork.objWork.velocity.x < TRUCK_CRUISE_SPEED)
        work->gameWork.objWork.velocity.x = TRUCK_CRUISE_SPEED;
#else
// clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r4, r0
	ldr r6, [r4, #0xc8]
	ldr r5, [r4, #0x98]
	mov r0, r6
	mov r1, #0x40
	bl ObjSpdDownSet
	str r0, [r4, #0xc8]
	ldr r0, [r4, #0x98]
	mov r1, #0x40
	bl ObjSpdDownSet
	str r0, [r4, #0x98]
	cmp r6, #0x6000
	bge _02171224
	ldr r0, [r4, #0xc8]
	mov r1, #0x800
	mov r2, #0x9000
	bl ObjSpdUpSet
	str r0, [r4, #0xc8]
_02171224:
	cmp r6, #0x6000
	ble _0217123C
	ldr r0, [r4, #0xc8]
	cmp r0, #0x6000
	movlt r0, #0x6000
	strlt r0, [r4, #0xc8]
_0217123C:
	ldr r0, [r4, #0x1c]
	tst r0, #0x10
	ldmeqia sp!, {r4, r5, r6, pc}
	cmp r5, #0x6000
	bge _02171264
	ldr r0, [r4, #0x98]
	mov r1, #0x800
	mov r2, #0x9000
	bl ObjSpdUpSet
	str r0, [r4, #0x98]
_02171264:
	cmp r5, #0x6000
	ldmleia sp!, {r4, r5, r6, pc}
	ldr r0, [r4, #0x98]
	cmp r0, #0x6000
	movlt r0, #0x6000
	strlt r0, [r4, #0x98]
	ldmia sp!, {r4, r5, r6, pc}

// clang-format on
#endif
}

// The crashed truck tips over and is gone.
NONMATCH_FUNC void Truck__State_2171280(Truck *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.dir.z += FLOAT_DEG_TO_IDX(11.25);
    if (work->gameWork.objWork.dir.z >= FLOAT_DEG_TO_IDX(45.0))
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROYED;
#else
// clang-format off
	ldrh r1, [r0, #0x34]
	add r1, r1, #0x800
	strh r1, [r0, #0x34]
	ldrh r1, [r0, #0x34]
	cmp r1, #0x2000
	ldrhs r1, [r0, #0x18]
	orrhs r1, r1, #4
	strhs r1, [r0, #0x18]
	bx lr

// clang-format on
#endif
}

// The truck hits a barrier: it stops and the player is thrown out, one way or the other.
NONMATCH_FUNC void Truck__OnDefend_21712A4(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Truck *truck     = (Truck *)rect2->parent;
    StageTask *other = rect1->parent;

    if (truck == NULL || other == NULL)
        return;

    if (other->objType != STAGE_OBJ_TYPE_OBJECT || ((GameObjectTask *)other)->mapObject->id != MAPOBJECT_174)
        return;

    truck->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;

    Player *player = (Player *)truck->gameWork.parent;
    if (player != NULL && player->gimmickObj == &truck->gameWork && (player->playerFlag & PLAYER_FLAG_DEATH) == 0)
        Player__Action_TruckLaunch(player, &truck->gameWork, (((GameObjectTask *)other)->mapObject->flags & 1) != 0 ? 0 : 1);

    SetTaskState(&truck->gameWork.objWork, Truck__State_2171280);
    NNS_SndPlayerStopSeq(truck->gameWork.objWork.sequencePlayerPtr, 0);
    PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TRUCK_COLLISION);
#else
// clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	ldr r4, [r1, #0x1c]
	ldr r2, [r0, #0x1c]
	cmp r4, #0
	cmpne r2, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	ldrh r0, [r2, #0]
	cmp r0, #3
	ldreq r0, [r2, #0x340]
	ldreqh r0, [r0, #2]
	cmpeq r0, #0xae
	addne sp, sp, #8
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0x1c]
	orr r0, r0, #0x2100
	str r0, [r4, #0x1c]
	ldr r0, [r4, #0x35c]
	cmp r0, #0
	beq _0217132C
	ldr r1, [r0, #0x6d8]
	cmp r1, r4
	bne _0217132C
	ldr r1, [r0, #0x5d8]
	tst r1, #0x400
	bne _0217132C
	ldr r1, [r2, #0x340]
	ldrh r1, [r1, #4]
	tst r1, #1
	moveq r2, #1
	movne r2, #0
	mov r1, r4
	bl Player__Action_TruckLaunch
_0217132C:
	ldr r0, =Truck__State_2171280
	mov r1, #0
	str r0, [r4, #0xf4]
	ldr r0, [r4, #0x138]
	bl NNS_SndPlayerStopSeq
	mov r4, #0x63
	sub r1, r4, #0x64
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, r4}
	bl PlaySfxEx
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// The way into the 3D tunnel: the truck flies off the rails, stops in the air, turns away from the screen into the
// depth while the fog comes up, drops onto the 3D track and sets off.
NONMATCH_FUNC void Truck__State_2171368(Truck *work)
{
#ifdef NON_MATCHING
    switch (work->gameWork.objWork.userWork)
    {
        case 0:
            if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
                return;

            work->gameWork.objWork.userWork++;
            work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
            work->gameWork.objWork.velocity.y = 0;
            if (MATH_ABS(work->gameWork.objWork.groundVel) > MATH_ABS(work->gameWork.objWork.velocity.x))
                work->gameWork.objWork.velocity.x = work->gameWork.objWork.groundVel;
            work->gameWork.objWork.groundVel = 0;
            work->gameWork.objWork.userTimer = work->gameWork.objWork.velocity.x;
            {
                fx32 frames                           = FX_Div(FLOAT_TO_FX32(192.0), work->gameWork.objWork.velocity.x);
                work->gameWork.objWork.acceleration.x = -FX_Div(work->gameWork.objWork.velocity.x, frames);
            }
            work->gameWork.objWork.velocity.x += work->gameWork.objWork.acceleration.x;
            NNS_SndPlayerStopSeq(work->gameWork.objWork.sequencePlayerPtr, 0);
            break;

        case 1:
            if ((work->gameWork.objWork.userTimer >= 0 && work->gameWork.objWork.velocity.x <= 0)
                || (work->gameWork.objWork.userTimer < 0 && work->gameWork.objWork.velocity.x >= 0))
            {
                work->gameWork.objWork.userWork++;
                work->gameWork.objWork.velocity.x     = 0;
                work->gameWork.objWork.acceleration.x = 0;
                work->gameWork.objWork.userTimer      = 30;
            }
            break;

        case 2:
            if (--work->gameWork.objWork.userTimer == 0)
            {
                work->gameWork.objWork.userWork++;
                work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;

                Player *player = (Player *)work->gameWork.parent;
                if (player != NULL && player->gimmickObj == &work->gameWork && (player->playerFlag & PLAYER_FLAG_DEATH) == 0)
                    Player__Func_2021A84(player, &work->gameWork);

                work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_ROTATE_CAMERA_DIR;
                work->gameWork.objWork.userTimer = 0;
            }
            break;

        case 3:
            work->gameWork.objWork.userTimer += 0x800;
            work->gameWork.objWork.position.z += 0xCCC;
            if (work->gameWork.objWork.position.z >= FLOAT_TO_FX32(48.0))
                work->gameWork.objWork.position.z = FLOAT_TO_FX32(48.0);

            if (work->gameWork.objWork.userTimer >= FLOAT_TO_FX32(44.0))
            {
                work->gameWork.objWork.userWork++;
                work->gameWork.objWork.userTimer = FLOAT_TO_FX32(44.0);

                G3X_SetFog(TRUE, GX_FOGBLEND_COLOR_ALPHA, GX_FOGSLOPE_0x1000, 0x400);
                G3X_SetFogColor(GX_RGB(0, 0, 0), 31);

                u32 fogTable[8];
                u8 *density = (u8 *)fogTable;
                s32 i;
                for (i = 0; i < 8; i++)
                {
                    density[4 * i + 0] = 16 * i;
                    density[4 * i + 1] = 16 * i + 4;
                    density[4 * i + 2] = 16 * i + 8;
                    density[4 * i + 3] = 16 * i + 12;
                }
                density[31] = 127;
                G3X_SetFogTable(fogTable);
            }

            work->gameWork.objWork.dir.y = work->gameWork.objWork.userTimer;
            break;

        case 4:
            if (work->gameWork.objWork.ppOut == NULL && work->trackHeight != TRUCK_HEIGHT_NONE)
            {
                work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_USE_DEFAULT_DRAW;
                SetTaskOutFunc(&work->gameWork.objWork, Truck__Draw_21724F4);
                work->trackPosition.y  = work->trackHeight;
                work->trackPosition.z  = 0;
                work->trackPosition.x  = 0;
                work->cameraPosition.x = work->gameWork.objWork.position.x;
                work->cameraPosition.y = work->trackHeight;
                work->cameraPosition.z = 0;
            }

            if (work->gameWork.objWork.position.y >= work->trackHeight - TRUCK_TRACK_DEPTH)
            {
                work->gameWork.objWork.userWork++;
                work->gameWork.objWork.position.y = work->trackHeight - TRUCK_TRACK_DEPTH;
                work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
                work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
                work->gameWork.objWork.velocity.y = 0;
                ShakeScreen(SCREENSHAKE_MEDIUM_MIDDLE);
                work->gameWork.objWork.userTimer = 8;

                Player *player = (Player *)work->gameWork.parent;
                if (player != NULL && player->gimmickObj == &work->gameWork && (player->playerFlag & PLAYER_FLAG_DEATH) == 0)
                    Player__Func_2021AE8(player, &work->gameWork);
            }
            break;

        case 5:
            if (--work->gameWork.objWork.userTimer <= 0)
            {
                SetTaskState(&work->gameWork.objWork, Truck__State_2171724);
                PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_INDY_RUN);
            }
            break;
    }
#else
// clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x28
	mov r4, r0
	ldr r1, [r4, #0x28]
	cmp r1, #5
	addls pc, pc, r1, lsl #2
	b _02171710
_02171384: // jump table
	b _0217139C // case 0
	b _0217143C // case 1
	b _02171498 // case 2
	b _0217150C // case 3
	b _021715D8 // case 4
	b _021716CC // case 5
_0217139C:
	ldr r0, [r4, #0x1c]
	tst r0, #1
	addne sp, sp, #0x28
	ldmneia sp!, {r3, r4, r5, pc}
	add r0, r1, #1
	str r0, [r4, #0x28]
	ldr r1, [r4, #0x1c]
	mov r0, #0
	bic r1, r1, #0x80
	str r1, [r4, #0x1c]
	str r0, [r4, #0x9c]
	ldr r1, [r4, #0x98]
	ldr r0, [r4, #0xc8]
	cmp r1, #0
	rsblt r1, r1, #0
	cmp r0, #0
	rsblt r2, r0, #0
	movge r2, r0
	cmp r2, r1
	strgt r0, [r4, #0x98]
	mov r0, #0
	str r0, [r4, #0xc8]
	ldr r1, [r4, #0x98]
	mov r0, #0xc0000
	str r1, [r4, #0x2c]
	ldr r1, [r4, #0x98]
	bl FX_Div
	mov r1, r0
	ldr r0, [r4, #0x98]
	bl FX_Div
	rsb r1, r0, #0
	str r1, [r4, #0xa4]
	ldr r0, [r4, #0x98]
	add r0, r0, r1
	str r0, [r4, #0x98]
	ldr r0, [r4, #0x138]
	mov r1, #0
	bl NNS_SndPlayerStopSeq
	add sp, sp, #0x28
	ldmia sp!, {r3, r4, r5, pc}
_0217143C:
	ldr r1, [r4, #0x2c]
	cmp r1, #0
	blt _02171454
	ldr r0, [r4, #0x98]
	cmp r0, #0
	ble _02171470
_02171454:
	cmp r1, #0
	addge sp, sp, #0x28
	ldmgeia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x98]
	cmp r0, #0
	addlt sp, sp, #0x28
	ldmltia sp!, {r3, r4, r5, pc}
_02171470:
	ldr r1, [r4, #0x28]
	mov r0, #0
	add r1, r1, #1
	str r1, [r4, #0x28]
	str r0, [r4, #0x98]
	str r0, [r4, #0xa4]
	mov r0, #0x1e
	add sp, sp, #0x28
	str r0, [r4, #0x2c]
	ldmia sp!, {r3, r4, r5, pc}
_02171498:
	ldr r0, [r4, #0x2c]
	subs r0, r0, #1
	addne sp, sp, #0x28
	str r0, [r4, #0x2c]
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x28]
	add r0, r0, #1
	str r0, [r4, #0x28]
	ldr r0, [r4, #0x1c]
	orr r0, r0, #0x80
	str r0, [r4, #0x1c]
	ldr r0, [r4, #0x35c]
	cmp r0, #0
	beq _021714F0
	ldr r1, [r0, #0x6d8]
	cmp r1, r4
	bne _021714F0
	ldr r1, [r0, #0x5d8]
	tst r1, #0x400
	bne _021714F0
	mov r1, r4
	bl Player__Func_2021A84
_021714F0:
	ldr r1, [r4, #0x20]
	mov r0, #0
	bic r1, r1, #0x200
	str r1, [r4, #0x20]
	add sp, sp, #0x28
	str r0, [r4, #0x2c]
	ldmia sp!, {r3, r4, r5, pc}
_0217150C:
	ldr r0, [r4, #0x2c]
	add r0, r0, #0x800
	str r0, [r4, #0x2c]
	ldr r0, [r4, #0x4c]
	add r0, r0, #0xcc
	add r0, r0, #0xc00
	str r0, [r4, #0x4c]
	cmp r0, #0x30000
	movge r0, #0x30000
	strge r0, [r4, #0x4c]
	ldr r0, [r4, #0x2c]
	cmp r0, #0x2c000
	blt _021715C8
	ldr r0, [r4, #0x28]
	mov ip, #0x2c000
	add r0, r0, #1
	str r0, [r4, #0x28]
	mov r0, #1
	mov r1, #0
	mov r2, #3
	mov r3, #0x400
	str ip, [r4, #0x2c]
	bl G3X_SetFog
	mov r2, #0
	ldr r0, =0x04000358
	mov r1, #0x1f0000
	str r1, [r0]
	mov r3, r2
	mov ip, #4
	mov lr, #8
	mov r5, #0xc
	add r0, sp, #8
_0217158C:
	strb r3, [r0, r2, lsl #2]
	add r1, r0, r2, lsl #2
	strb ip, [r1, #1]
	strb lr, [r1, #2]
	add r2, r2, #1
	strb r5, [r1, #3]
	cmp r2, #8
	add r3, r3, #0x10
	add ip, ip, #0x10
	add lr, lr, #0x10
	add r5, r5, #0x10
	blt _0217158C
	mov r1, #0x7f
	strb r1, [sp, #0x27]
	bl G3X_SetFogTable
_021715C8:
	ldr r0, [r4, #0x2c]
	add sp, sp, #0x28
	strh r0, [r4, #0x32]
	ldmia sp!, {r3, r4, r5, pc}
_021715D8:
	ldr r0, [r4, #0xfc]
	cmp r0, #0
	bne _02171634
	ldr r1, [r4, #0xe80]
	mvn r0, #0x80000000
	cmp r1, r0
	beq _02171634
	ldr r0, [r4, #0x20]
	mov r2, #0
	orr r1, r0, #0x40
	ldr r0, =Truck__Draw_21724F4
	str r1, [r4, #0x20]
	str r0, [r4, #0xfc]
	ldr r1, [r4, #0xe80]
	add r0, r4, #0x3000
	str r1, [r0, #0xd28]
	str r2, [r0, #0xd2c]
	str r2, [r0, #0xd24]
	ldr r1, [r4, #0x44]
	str r1, [r0, #0xd38]
	ldr r1, [r4, #0xe80]
	str r1, [r0, #0xd3c]
	str r2, [r0, #0xd40]
_02171634:
	ldr r0, [r4, #0xe80]
	ldr r1, [r4, #0x48]
	sub r0, r0, #0x15000
	cmp r1, r0
	addlt sp, sp, #0x28
	ldmltia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x28]
	mov r1, #0
	add r0, r0, #1
	str r0, [r4, #0x28]
	ldr r2, [r4, #0xe80]
	mov r0, #8
	sub r2, r2, #0x15000
	str r2, [r4, #0x48]
	ldr r2, [r4, #0x1c]
	bic r2, r2, #0x80
	orr r2, r2, #0x2000
	str r2, [r4, #0x1c]
	str r1, [r4, #0x9c]
	bl ShakeScreen
	mov r0, #8
	str r0, [r4, #0x2c]
	ldr r0, [r4, #0x35c]
	cmp r0, #0
	addeq sp, sp, #0x28
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r1, [r0, #0x6d8]
	cmp r1, r4
	addne sp, sp, #0x28
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r1, [r0, #0x5d8]
	tst r1, #0x400
	addne sp, sp, #0x28
	ldmneia sp!, {r3, r4, r5, pc}
	mov r1, r4
	bl Player__Func_2021AE8
	add sp, sp, #0x28
	ldmia sp!, {r3, r4, r5, pc}
_021716CC:
	ldr r0, [r4, #0x2c]
	sub r0, r0, #1
	cmp r0, #0
	addgt sp, sp, #0x28
	str r0, [r4, #0x2c]
	ldmgtia sp!, {r3, r4, r5, pc}
	ldr r1, =Truck__State_2171724
	mov r0, #0x64
	str r1, [r4, #0xf4]
	mov r1, #0
	str r1, [sp]
	sub r1, r0, #0x65
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_02171710:
	add sp, sp, #0x28
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// The run through the 3D tunnel. The truck gathers speed, the player leans left or right to choose the way out of the
// next part and can jump, and as each part is left behind it is freed and the parts ahead are filled.
NONMATCH_FUNC void Truck__State_2171724(Truck *work)
{
#ifdef NON_MATCHING
    if (work->speed3D < FLOAT_TO_FX32(0.625))
    {
        work->speed3D += FLOAT_TO_FX32(0.0078125);
        if (work->speed3D >= FLOAT_TO_FX32(0.625))
            work->speed3D = FLOAT_TO_FX32(0.625);
    }

    work->gameWork.objWork.prevPosition = work->gameWork.objWork.position;
    work->gameWork.objWork.position.x += work->speed3D;

    if ((work->gameWork.flags & TRUCK_FLAG_JUMPING_3D) != 0)
    {
        Truck__Fall3D(work);
    }
    else
    {
        Player *player = (Player *)work->gameWork.parent;
        if (player != NULL && player->gimmickObj == &work->gameWork && (player->playerFlag & PLAYER_FLAG_DEATH) == 0
            && (player->inputKeyPress & (PAD_BUTTON_A | PAD_BUTTON_B)) != 0)
        {
            work->gameWork.flags |= TRUCK_FLAG_JUMPING_3D;
            work->gameWork.objWork.velocity.y = -FLOAT_TO_FX32(4.0);
            NNS_SndPlayerSetVolume(work->gameWork.objWork.sequencePlayerPtr, 0);
            PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_JUMP);
        }
    }

    work->gameWork.objWork.move.x = work->gameWork.objWork.position.x - work->gameWork.objWork.prevPosition.x;
    work->gameWork.objWork.move.y = work->gameWork.objWork.position.y - work->gameWork.objWork.prevPosition.y;
    work->gameWork.objWork.move.z = work->gameWork.objWork.position.z - work->gameWork.objWork.prevPosition.z;

    work->trackProgress += MultiplyFX(work->speed3D, 0x9600);
    work->cameraPosition.x = work->gameWork.objWork.position.x;

    if (work->trackProgress > TRUCK_PART_LENGTH && ((work->currentTrackSlot + 1) & (TRUCK_TRACK_PARTS - 1)) != work->nextTrackSlot)
    {
        work->trackProgress -= TRUCK_PART_LENGTH;

        Truck3DTrack *oldPart = &work->trackList[work->currentTrackSlot];
        oldPart->trackFlags   = 0;
        Truck__Func_216FB6C(oldPart);
        work->currentTrackSlot = (work->currentTrackSlot + 1) & (TRUCK_TRACK_PARTS - 1);

        Truck3DTrack *part = &work->trackList[work->currentTrackSlot];
        if (part->objectType[0] >= 3 && part->objectType[0] <= 5)
            PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_INDY_DIV);

        if (part->exitLane == TRUCK_LANE_NONE)
        {
            part->exitLane                                                              = 1;
            work->trackList[(work->currentTrackSlot + 1) & (TRUCK_TRACK_PARTS - 1)].entryLane = 1;
        }

        work->trackPosition = part->position[oldPart->exitLane];
        work->trackDir      = part->dir[oldPart->exitLane];
        work->targetDir     = work->trackDir;
        part->trackFlags &= (u8)(1 << oldPart->exitLane);
        Truck__Func_216FB6C(part);

        if (work->endTrackSlot == work->currentTrackSlot)
        {
            SetTaskState(&work->gameWork.objWork, Truck__State_2171F98);
            work->speed3D                   = 0;
            work->gameWork.objWork.userWork = 0;

            Player *player = (Player *)work->gameWork.parent;
            if (player != NULL && player->gimmickObj == &work->gameWork && (player->playerFlag & PLAYER_FLAG_DEATH) == 0)
            {
                player->gimmickFlag |= PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_Y;
                ((Player *)work->gameWork.parent)->gimmickCamOffsetY = 64;
            }
        }
    }

    Truck3DTrack *part = &work->trackList[work->currentTrackSlot];
    if (part->exitLane == 1)
    {
        work->cameraOffset.x = 0;
        work->cameraOffset.z = work->trackProgress;
    }
    else
    {
        u16 turn   = FX_Div(work->trackProgress, TRUCK_PART_LENGTH) << 2;
        fx32 radius = -TRUCK_CURVE_RADIUS;
        if (part->exitLane == 2)
        {
            turn   = -turn;
            radius = TRUCK_CURVE_RADIUS;
        }

        work->targetDir.y = work->trackDir.y + turn;

        u16 heading = work->trackDir.y;
        u16 side    = heading - FLOAT_DEG_TO_IDX(90.0);
        fx32 x      = work->trackPosition.x + MultiplyFX(radius, SinFX(side));
        fx32 z      = work->trackPosition.z + MultiplyFX(radius, CosFX(side));

        switch (heading)
        {
            case FLOAT_DEG_TO_IDX(180.0):
                work->cameraOffset.x = x - work->trackPosition.x;
                work->cameraOffset.z = z - work->trackPosition.z;
                break;

            case FLOAT_DEG_TO_IDX(270.0):
                work->cameraOffset.x = -(z - work->trackPosition.z);
                work->cameraOffset.z = x - work->trackPosition.x;
                break;

            case FLOAT_DEG_TO_IDX(0.0):
                work->cameraOffset.x = -(x - work->trackPosition.x);
                work->cameraOffset.z = -(z - work->trackPosition.z);
                break;

            default:
                work->cameraOffset.x = z - work->trackPosition.z;
                work->cameraOffset.z = -(x - work->trackPosition.x);
                break;
        }
    }

    s16 next = (work->currentTrackSlot + 1) & (TRUCK_TRACK_PARTS - 1);
    if (next != work->nextTrackSlot)
    {
        Truck3DTrack *nextPart = &work->trackList[next];
        if (nextPart->exitLane == TRUCK_LANE_NONE)
        {
            u8 type = nextPart->objectType[0];
            if (type >= 3)
            {
                // a fork: the way out is the one the player leans to
                if (work->trackProgress >= FLOAT_TO_FX32(150.0))
                {
                    u16 keys = ((Player *)work->gameWork.parent)->inputKeyDown;
                    if ((keys & PAD_KEY_LEFT) != 0)
                    {
                        switch (type)
                        {
                            case 2:
                            case 4:
                            case 5:
                                nextPart->exitLane = 0;
                                break;
                        }
                    }
                    else if ((keys & PAD_KEY_RIGHT) != 0)
                    {
                        switch (type)
                        {
                            case 1:
                            case 3:
                            case 5:
                                nextPart->exitLane = 2;
                                break;
                        }
                    }
                }
            }
            else
            {
                switch (type)
                {
                    case 0:
                        nextPart->exitLane = 1;
                        break;

                    case 1:
                        nextPart->exitLane = 2;
                        break;

                    case 2:
                        nextPart->exitLane = 0;
                        break;
                }
            }

            s32 after = (next + 1) & (TRUCK_TRACK_PARTS - 1);
            if (after != work->nextTrackSlot && work->trackList[after].trackFlags == 0)
            {
                Truck__Func_2173304(&work->trackList[after], nextPart);
                if (work->endTrackSlot != TRUCK_SLOT_NONE && after == work->endTrackSlot + 1)
                {
                    work->trackList[after].candles[0].rowFlags &= ~0xC;
                    work->trackList[after].candles[1].rowFlags &= ~0xC;
                    work->trackList[after].candles[2].rowFlags &= ~0xC;
                }
                Truck__Func_216F760(work, &work->trackList[after]);
            }

            if (nextPart->exitLane != TRUCK_LANE_NONE && after != work->nextTrackSlot)
                work->trackList[after].entryLane = nextPart->exitLane;
        }
    }

    // the truck sways towards the way out it takes, or towards the one the player leans to
    Player *player = (Player *)work->gameWork.parent;
    if ((work->gameWork.flags & TRUCK_FLAG_JUMPING_3D) != 0 || player == NULL || player->gimmickObj != &work->gameWork || (player->playerFlag & PLAYER_FLAG_DEATH) != 0)
    {
        work->gameWork.objWork.dir.z = ObjRoopMove16(work->gameWork.objWork.dir.z, FLOAT_DEG_TO_IDX(0.0), 0x80);
    }
    else if (part->exitLane == 1)
    {
        s32 following = (work->currentTrackSlot + 1) & (TRUCK_TRACK_PARTS - 1);
        if (following == work->nextTrackSlot)
            return;

        s8 lane = work->trackList[following].exitLane;
        if (lane == 1 || lane == TRUCK_LANE_NONE)
        {
            u16 keys = player->inputKeyDown;
            if ((keys & PAD_KEY_LEFT) != 0)
                work->gameWork.objWork.dir.z = ObjRoopMove16(work->gameWork.objWork.dir.z, 0xFA00, 0x40);
            else if ((keys & PAD_KEY_RIGHT) != 0)
                work->gameWork.objWork.dir.z = ObjRoopMove16(work->gameWork.objWork.dir.z, 0x600, 0x40);
            else
                work->gameWork.objWork.dir.z = ObjRoopMove16(work->gameWork.objWork.dir.z, 0, 0x80);
        }
        else if (lane == 0)
        {
            work->gameWork.objWork.dir.z = ObjRoopMove16(work->gameWork.objWork.dir.z, 0xFA00, 0x40);
        }
        else if (lane == 2)
        {
            work->gameWork.objWork.dir.z = ObjRoopMove16(work->gameWork.objWork.dir.z, 0x600, 0x40);
        }
    }
    else if (part->exitLane == 0)
    {
        work->gameWork.objWork.dir.z = ObjRoopMove16(work->gameWork.objWork.dir.z, 0xF600, 0x80);
    }
    else
    {
        work->gameWork.objWork.dir.z = ObjRoopMove16(work->gameWork.objWork.dir.z, 0xA00, 0x80);
    }
#else
// clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #8
	mov r5, r0
	add r0, r5, #0x3000
	ldr r1, [r0, #0xd08]
	cmp r1, #0xa00
	bge _02171754
	add r1, r1, #0x20
	str r1, [r0, #0xd08]
	cmp r1, #0xa00
	movge r1, #0xa00
	strge r1, [r0, #0xd08]
_02171754:
	add r0, r5, #0x44
	add r3, r5, #0x8c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r0, r5, #0x3000
	ldr r1, [r5, #0x44]
	ldr r0, [r0, #0xd08]
	add r0, r1, r0
	str r0, [r5, #0x44]
	ldr r2, [r5, #0x354]
	tst r2, #8
	beq _02171808
	ldr r0, =g_obj
	ldr r1, [r5, #0xd8]
	ldr r0, [r0, #0x10]
	ldr r3, [r5, #0x9c]
	smull r2, r0, r1, r0
	adds r1, r2, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r1, r3, r1
	str r1, [r5, #0x9c]
	ldr r0, [r5, #0xdc]
	cmp r1, r0
	strgt r0, [r5, #0x9c]
	ldr r1, [r5, #0x48]
	ldr r0, [r5, #0x9c]
	add r1, r1, r0
	str r1, [r5, #0x48]
	ldr r0, [r5, #0xe80]
	sub r0, r0, #0x15000
	cmp r1, r0
	blt _02171878
	str r0, [r5, #0x48]
	ldr r1, [r5, #0x354]
	mov r0, #0
	bic r1, r1, #8
	str r1, [r5, #0x354]
	str r0, [r5, #0x9c]
	bl GetSfxVolume
	mov r1, r0
	ldr r0, [r5, #0x138]
	bl NNS_SndPlayerSetVolume
	b _02171878
_02171808:
	ldr r1, [r5, #0x35c]
	cmp r1, #0
	beq _02171878
	ldr r0, [r1, #0x6d8]
	cmp r0, r5
	bne _02171878
	ldr r0, [r1, #0x5d8]
	tst r0, #0x400
	bne _02171878
	add r0, r1, #0x700
	ldrh r0, [r0, #0x22]
	tst r0, #3
	beq _02171878
	orr r1, r2, #8
	mov r0, #0x4000
	str r1, [r5, #0x354]
	rsb r0, r0, #0
	str r0, [r5, #0x9c]
	ldr r0, [r5, #0x138]
	mov r1, #0
	bl NNS_SndPlayerSetVolume
	mov r4, #2
	sub r1, r4, #3
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, r4}
	bl PlaySfxEx
_02171878:
	ldr r2, [r5, #0x44]
	ldr r1, [r5, #0x8c]
	add r0, r5, #0x10c
	sub r1, r2, r1
	str r1, [r5, #0xbc]
	ldr r3, [r5, #0x48]
	ldr r1, [r5, #0x90]
	add r2, r5, #0x3000
	sub r1, r3, r1
	str r1, [r5, #0xc0]
	ldr r4, [r5, #0x4c]
	ldr r1, [r5, #0x94]
	mov r3, #0
	sub r1, r4, r1
	str r1, [r5, #0xc4]
	ldr r4, [r2, #0xd08]
	mov r1, #0x9600
	umull r7, r6, r4, r1
	mla r6, r4, r3, r6
	mov r4, r4, asr #0x1f
	adds r7, r7, #0x800
	mla r6, r4, r1, r6
	adc r1, r6, #0
	mov r4, r7, lsr #0xc
	ldr r6, [r2, #0xd0c]
	orr r4, r4, r1, lsl #20
	add r1, r6, r4
	str r1, [r2, #0xd0c]
	ldr r1, [r5, #0x44]
	add r0, r0, #0x3c00
	str r1, [r2, #0xd38]
	ldr r1, [r2, #0xd0c]
	cmp r1, #0x12c000
	ble _02171AC8
	add r2, r5, #0x3d00
	ldrsh r4, [r2, #4]
	ldrsh r1, [r2, #6]
	add r4, r4, #1
	and r4, r4, #7
	cmp r4, r1
	beq _02171AC8
	ldr r4, [r0, #0]
	add r1, r5, #0x284
	sub r4, r4, #0x12c000
	str r4, [r0]
	ldrsh r2, [r2, #4]
	add r1, r1, #0xc00
	mov r0, #0x5d0
	smlabb r4, r2, r0, r1
	mov r0, r4
	strb r3, [r4, #0xae]
	bl Truck__Func_216FB6C
	add r1, r5, #0x3d00
	ldrsh r3, [r1, #4]
	add r0, r5, #0x284
	mov r2, #0x5d0
	add r3, r3, #1
	and r3, r3, #7
	strh r3, [r1, #4]
	ldrsh r1, [r1, #4]
	add r3, r0, #0xc00
	smulbb r1, r1, r2
	ldrb r0, [r3, r1]
	add r6, r3, r1
	cmp r0, #3
	blo _021719A4
	cmp r0, #5
	bhi _021719A4
	mov r7, #0x65
	sub r1, r7, #0x66
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, r7}
	bl PlaySfxEx
_021719A4:
	ldrsb r1, [r6, #0xb0]
	mvn r0, #0
	cmp r1, r0
	bne _021719D8
	mov r2, #1
	strb r2, [r6, #0xb0]
	add r0, r5, #0x3d00
	ldrsh r1, [r0, #4]
	mov r0, #0x5d0
	add r1, r1, #1
	and r1, r1, #7
	smlabb r0, r1, r0, r5
	strb r2, [r0, #0xf33]
_021719D8:
	ldrsb r2, [r4, #0xb0]
	mov r0, #0xc
	add r1, r5, #0x124
	mla r0, r2, r0, r6
	add r0, r0, #0x78
	add r3, r1, #0x3c00
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldrsb r2, [r4, #0xb0]
	mov r0, #6
	add r1, r5, #0x3d00
	mla r8, r2, r0, r6
	ldrh r7, [r8, #0x9c]
	ldrh r3, [r8, #0x9e]
	mov r2, #1
	mov r0, r6
	strh r7, [r1, #0x30]
	strh r3, [r1, #0x32]
	ldrh r3, [r8, #0xa0]
	strh r3, [r1, #0x34]
	ldrh r7, [r1, #0x30]
	ldrh r3, [r1, #0x32]
	strh r7, [r1, #0x1c]
	strh r3, [r1, #0x1e]
	ldrh r3, [r1, #0x34]
	strh r3, [r1, #0x20]
	ldrsb r1, [r4, #0xb0]
	ldrb r3, [r6, #0xae]
	mov r1, r2, lsl r1
	and r1, r1, #0xff
	and r1, r3, r1
	strb r1, [r6, #0xae]
	bl Truck__Func_216FB6C
	add r0, r5, #0x3d00
	ldrsh r1, [r0, #0x36]
	ldrsh r0, [r0, #4]
	cmp r1, r0
	bne _02171AC8
	ldr r1, =Truck__State_2171F98
	add r0, r5, #0x3000
	str r1, [r5, #0xf4]
	mov r1, #0
	str r1, [r0, #0xd08]
	str r1, [r5, #0x28]
	ldr r2, [r5, #0x35c]
	cmp r2, #0
	beq _02171AC8
	ldr r0, [r2, #0x6d8]
	cmp r0, r5
	bne _02171AC8
	ldr r0, [r2, #0x5d8]
	tst r0, #0x400
	bne _02171AC8
	ldr r0, [r2, #0x5dc]
	mov r1, #0x40
	orr r0, r0, #0x20
	str r0, [r2, #0x5dc]
	ldr r0, [r5, #0x35c]
	add r0, r0, #0x600
	strh r1, [r0, #0xde]
_02171AC8:
	add r0, r5, #0x3d00
	ldrsh r1, [r0, #4]
	add r0, r5, #0x284
	add r2, r0, #0xc00
	mov r0, #0x5d0
	smlabb r4, r1, r0, r2
	ldrsb r0, [r4, #0xb0]
	cmp r0, #1
	add r0, r5, #0x3000
	bne _02171B04
	mov r1, #0
	str r1, [r0, #0xd10]
	ldr r1, [r0, #0xd0c]
	str r1, [r0, #0xd18]
	b _02171C40
_02171B04:
	ldr r0, [r0, #0xd0c]
	mov r1, #0x12c000
	bl FX_Div
	ldrsb r1, [r4, #0xb0]
	mov r0, r0, lsl #0x12
	mov r3, r0, lsr #0x10
	cmp r1, #2
	ldrne r6, =0xFFF40EAD
	bne _02171B38
	rsb r0, r3, #0x10000
	mov r0, r0, lsl #0x10
	ldr r6, =0x000BF153
	mov r3, r0, lsr #0x10
_02171B38:
	add r0, r5, #0x3d00
	ldrh r2, [r0, #0x32]
	ldr r1, =FX_SinCosTable_
	add r8, r5, #0x3000
	add r2, r2, r3
	strh r2, [r0, #0x1e]
	ldrh r3, [r0, #0x32]
	ldr r2, [r8, #0xd24]
	ldr r0, [r8, #0xd2c]
	sub r7, r3, #0x4000
	mov r7, r7, lsl #0x10
	mov r7, r7, lsr #0x10
	mov r7, r7, lsl #0x10
	mov r7, r7, lsr #0x10
	mov r7, r7, asr #4
	mov r9, r7, lsl #1
	add r7, r9, #1
	mov r9, r9, lsl #1
	mov r7, r7, lsl #1
	ldrsh r9, [r1, r9]
	ldrsh r7, [r1, r7]
	smull r1, ip, r6, r9
	adds r1, r1, #0x800
	smull r9, r7, r6, r7
	adc ip, ip, #0
	adds r6, r9, #0x800
	mov r9, r1, lsr #0xc
	adc r1, r7, #0
	mov r6, r6, lsr #0xc
	orr r9, r9, ip, lsl #20
	orr r6, r6, r1, lsl #20
	cmp r3, #0x8000
	add r1, r2, r9
	add r6, r0, r6
	bne _02171BDC
	sub r0, r1, r2
	str r0, [r8, #0xd10]
	ldr r0, [r8, #0xd2c]
	sub r0, r6, r0
	str r0, [r8, #0xd18]
	b _02171C40
_02171BDC:
	cmp r3, #0xc000
	bne _02171C00
	sub r0, r6, r0
	rsb r0, r0, #0
	str r0, [r8, #0xd10]
	ldr r0, [r8, #0xd24]
	sub r0, r1, r0
	str r0, [r8, #0xd18]
	b _02171C40
_02171C00:
	cmp r3, #0
	bne _02171C28
	sub r0, r1, r2
	rsb r0, r0, #0
	str r0, [r8, #0xd10]
	ldr r0, [r8, #0xd2c]
	sub r0, r6, r0
	rsb r0, r0, #0
	str r0, [r8, #0xd18]
	b _02171C40
_02171C28:
	sub r0, r6, r0
	str r0, [r8, #0xd10]
	ldr r0, [r8, #0xd24]
	sub r0, r1, r0
	rsb r0, r0, #0
	str r0, [r8, #0xd18]
_02171C40:
	add r0, r5, #0x3d00
	ldrsh r1, [r0, #4]
	ldrsh r0, [r0, #6]
	add r1, r1, #1
	and r3, r1, #7
	cmp r3, r0
	beq _02171E00
	add r0, r5, #0x284
	add r1, r0, #0xc00
	mov r0, #0x5d0
	smlabb r7, r3, r0, r1
	ldrsb r2, [r7, #0xb0]
	mov r0, r3, lsl #0x10
	mvn r1, #0
	cmp r2, r1
	mov r0, r0, asr #0x10
	bne _02171E00
	ldrb r2, [r7, #0]
	cmp r2, #3
	blo _02171CF8
	add r1, r5, #0x3000
	ldr r1, [r1, #0xd0c]
	cmp r1, #0x96000
	blt _02171D2C
	ldr r1, [r5, #0x35c]
	add r1, r1, #0x700
	ldrh r1, [r1, #0x20]
	tst r1, #0x20
	beq _02171CD8
	cmp r2, #2
	beq _02171CCC
	add r1, r2, #0xfc
	and r1, r1, #0xff
	cmp r1, #1
	bhi _02171D2C
_02171CCC:
	mov r1, #0
	strb r1, [r7, #0xb0]
	b _02171D2C
_02171CD8:
	tst r1, #0x10
	beq _02171D2C
	cmp r2, #1
	cmpne r2, #3
	cmpne r2, #5
	moveq r1, #2
	streqb r1, [r7, #0xb0]
	b _02171D2C
_02171CF8:
	cmp r2, #0
	beq _02171D18
	cmp r2, #1
	beq _02171D24
	cmp r2, #2
	moveq r1, #0
	streqb r1, [r7, #0xb0]
	b _02171D2C
_02171D18:
	mov r1, #1
	strb r1, [r7, #0xb0]
	b _02171D2C
_02171D24:
	mov r1, #2
	strb r1, [r7, #0xb0]
_02171D2C:
	add r0, r0, #1
	add r1, r5, #0x3d00
	and r8, r0, #7
	ldrsh r0, [r1, #6]
	cmp r8, r0
	beq _02171DD8
	mov r0, #0x5d0
	mul r9, r8, r0
	add r0, r5, r9
	ldrb r0, [r0, #0xf32]
	cmp r0, #0
	bne _02171DD8
	add r0, r5, #0x284
	add r6, r0, #0xc00
	mov r1, r7
	add r0, r6, r9
	bl Truck__Func_2173304
	add r0, r5, #0x3d00
	ldrsh r1, [r0, #0x36]
	mvn r0, #0
	cmp r1, r0
	beq _02171DCC
	add r0, r1, #1
	cmp r8, r0
	bne _02171DCC
	add r0, r5, #0xe8
	add r3, r0, #0x1000
	ldrh r2, [r3, r9]
	add r0, r5, #0x29c
	add r1, r5, #0x450
	bic r2, r2, #0xc
	strh r2, [r3, r9]
	add r2, r0, #0x1000
	ldrh r0, [r2, r9]
	add r1, r1, #0x1000
	bic r0, r0, #0xc
	strh r0, [r2, r9]
	ldrh r0, [r1, r9]
	bic r0, r0, #0xc
	strh r0, [r1, r9]
_02171DCC:
	mov r0, r5
	add r1, r6, r9
	bl Truck__Func_216F760
_02171DD8:
	ldrsb r1, [r7, #0xb0]
	mvn r0, #0
	cmp r1, r0
	addne r0, r5, #0x3d00
	ldrnesh r0, [r0, #6]
	cmpne r8, r0
	beq _02171E00
	mov r0, #0x5d0
	smlabb r0, r8, r0, r5
	strb r1, [r0, #0xf33]
_02171E00:
	ldr r0, [r5, #0x354]
	tst r0, #8
	bne _02171E30
	ldr r0, [r5, #0x35c]
	cmp r0, #0
	beq _02171E30
	ldr r1, [r0, #0x6d8]
	cmp r1, r5
	bne _02171E30
	ldr r1, [r0, #0x5d8]
	tst r1, #0x400
	beq _02171E4C
_02171E30:
	ldrh r0, [r5, #0x34]
	mov r1, #0
	mov r2, #0x80
	bl ObjRoopMove16
	add sp, sp, #8
	strh r0, [r5, #0x34]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_02171E4C:
	ldrsb r1, [r4, #0xb0]
	cmp r1, #1
	bne _02171F4C
	add r1, r5, #0x3d00
	ldrsh r2, [r1, #4]
	ldrsh r1, [r1, #6]
	add r2, r2, #1
	and r2, r2, #7
	cmp r2, r1
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	mov r1, #0x5d0
	mla r1, r2, r1, r5
	add r1, r1, #0xf00
	ldrsb r2, [r1, #0x34]
	cmp r2, #1
	mvnne r1, #0
	cmpne r2, r1
	bne _02171F00
	add r0, r0, #0x700
	ldrh r0, [r0, #0x20]
	tst r0, #0x20
	beq _02171EC4
	ldrh r0, [r5, #0x34]
	mov r1, #0xfa00
	mov r2, #0x40
	bl ObjRoopMove16
	add sp, sp, #8
	strh r0, [r5, #0x34]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_02171EC4:
	tst r0, #0x10
	ldrh r0, [r5, #0x34]
	beq _02171EE8
	mov r1, #0x600
	mov r2, #0x40
	bl ObjRoopMove16
	add sp, sp, #8
	strh r0, [r5, #0x34]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_02171EE8:
	mov r1, #0
	mov r2, #0x80
	bl ObjRoopMove16
	add sp, sp, #8
	strh r0, [r5, #0x34]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_02171F00:
	cmp r2, #0
	bne _02171F24
	ldrh r0, [r5, #0x34]
	mov r1, #0xfa00
	mov r2, #0x40
	bl ObjRoopMove16
	add sp, sp, #8
	strh r0, [r5, #0x34]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_02171F24:
	cmp r2, #2
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldrh r0, [r5, #0x34]
	mov r1, #0x600
	mov r2, #0x40
	bl ObjRoopMove16
	add sp, sp, #8
	strh r0, [r5, #0x34]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_02171F4C:
	cmp r1, #0
	ldrh r0, [r5, #0x34]
	mov r2, #0x80
	bne _02171F70
	mov r1, #0xf600
	bl ObjRoopMove16
	add sp, sp, #8
	strh r0, [r5, #0x34]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_02171F70:
	mov r1, #0xa00
	bl ObjRoopMove16
	strh r0, [r5, #0x34]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}

// clang-format on
#endif
}

// The last part of the 3D tunnel: the truck turns a last corner out of it, towards the screen, and is back on rails.
NONMATCH_FUNC void Truck__State_2171F98(Truck *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.prevPosition = work->gameWork.objWork.position;
    work->gameWork.objWork.position.x += work->speed3D;

    if ((work->gameWork.flags & TRUCK_FLAG_JUMPING_3D) != 0)
        Truck__Fall3D(work);

    work->gameWork.objWork.move.x = work->gameWork.objWork.position.x - work->gameWork.objWork.prevPosition.x;
    work->gameWork.objWork.move.y = work->gameWork.objWork.position.y - work->gameWork.objWork.prevPosition.y;
    work->gameWork.objWork.move.z = work->gameWork.objWork.position.z - work->gameWork.objWork.prevPosition.z;

    work->trackProgress += 0x5DC0;

    switch (work->gameWork.objWork.userWork)
    {
        case 0:
            if (work->gameWork.objWork.position.z != 0)
            {
                work->gameWork.objWork.position.z += -0xCCC;
                if (work->gameWork.objWork.position.z <= 0)
                    work->gameWork.objWork.position.z = 0;
            }
            work->gameWork.objWork.dir.z = ObjRoopMove16(work->gameWork.objWork.dir.z, FLOAT_DEG_TO_IDX(0.0), 0x100);

            if (work->trackProgress > TRUCK_PART_LENGTH)
            {
                work->trackProgress -= TRUCK_PART_LENGTH;

                Truck3DTrack *nextPart = &work->trackList[(work->currentTrackSlot + 1) & (TRUCK_TRACK_PARTS - 1)];
                work->trackPosition    = nextPart->position[work->trackList[work->currentTrackSlot].exitLane];
                work->speed3D          = 0x5DC0;
                work->gameWork.objWork.dir.y = 1;
                work->gameWork.objWork.userWork++;
                work->cameraOffset.x = -work->trackProgress;
                work->cameraOffset.z = 0;
            }
            else
            {
                u16 turn                     = FX_Div(work->trackProgress, TRUCK_PART_LENGTH) << 2;
                work->gameWork.objWork.dir.y = turn + FLOAT_DEG_TO_IDX(270.0);

                u16 back = -turn;
                u16 side = work->trackDir.y + back - FLOAT_DEG_TO_IDX(90.0);
                fx32 x   = MultiplyFX(SinFX(side), TRUCK_CURVE_RADIUS);
                fx32 z   = MultiplyFX(CosFX(side), TRUCK_CURVE_RADIUS);

                switch (work->trackDir.y)
                {
                    case FLOAT_DEG_TO_IDX(180.0):
                        work->cameraOffset.x = x;
                        work->cameraOffset.z = z;
                        break;

                    case FLOAT_DEG_TO_IDX(270.0):
                        work->cameraOffset.x = -z;
                        work->cameraOffset.z = x;
                        break;

                    case FLOAT_DEG_TO_IDX(0.0):
                        work->cameraOffset.x = -x;
                        work->cameraOffset.z = -z;
                        break;

                    default:
                        work->cameraOffset.x = z;
                        work->cameraOffset.z = -x;
                        break;
                }

                u16 around             = (u16)(-back) & 0x3FFF;
                work->cameraPosition.x = MultiplyFX(SinFX(around), TRUCK_CURVE_RADIUS);
                fx32 depth             = MultiplyFX(CosFX(around), TRUCK_CURVE_RADIUS);
                work->cameraPosition.x = work->gameWork.objWork.position.x - (work->cameraPosition.x * 2 + (work->cameraPosition.x >> 2));
                work->cameraPosition.z = -(depth - TRUCK_CURVE_RADIUS);
            }
            break;

        case 1: {
            work->cameraOffset.x = -work->trackProgress;
            work->cameraOffset.z = 0;

            Player *player = (Player *)work->gameWork.parent;
            if (player != NULL && player->gimmickObj == &work->gameWork && (player->playerFlag & PLAYER_FLAG_DEATH) == 0)
            {
                if (player->gimmickCamOffsetY > 0)
                    player->gimmickCamOffsetY -= 2;

                if (((Player *)work->gameWork.parent)->gimmickCamOffsetY <= 0)
                {
                    ((Player *)work->gameWork.parent)->gimmickCamOffsetY = 0;
                    ((Player *)work->gameWork.parent)->gimmickFlag &= ~PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_Y;
                }
            }

            if (work->gameWork.objWork.position.z != 0)
            {
                work->gameWork.objWork.position.z += -0xCCC;
                if (work->gameWork.objWork.position.z <= 0)
                {
                    work->gameWork.objWork.position.z = 0;

                    player = (Player *)work->gameWork.parent;
                    if (player != NULL && player->gimmickObj == &work->gameWork && (player->playerFlag & PLAYER_FLAG_DEATH) == 0)
                        player->objWork.displayFlag |= DISPLAY_FLAG_ROTATE_CAMERA_DIR;

                    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_ROTATE_CAMERA_DIR;
                }
            }

            if (work->trackProgress > FLOAT_TO_FX32(428.0))
            {
                work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;
                work->gameWork.flags &= ~TRUCK_FLAG_IN_3D;
                work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
                work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
                work->gameWork.objWork.groundVel  = work->speed3D;
                work->gameWork.objWork.velocity.y = 0;
                work->gameWork.objWork.dir.y      = 0;
                work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_USE_DEFAULT_DRAW;
                SetTaskOutFunc(&work->gameWork.objWork, NULL);
                work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_ROTATE_CAMERA_DIR;
                SetTaskState(&work->gameWork.objWork, Truck__State_2170E10);
                Player__Func_2021B44((Player *)work->gameWork.parent, &work->gameWork);
                NNS_SndPlayerStopSeq(work->gameWork.objWork.sequencePlayerPtr, 0);
                PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TRUCK_RUN);
            }
            break;
        }
    }
#else
// clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #8
	mov r4, r0
	add r0, r4, #0x44
	add r3, r4, #0x8c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r0, r4, #0x3000
	ldr r1, [r4, #0x44]
	ldr r0, [r0, #0xd08]
	add r0, r1, r0
	str r0, [r4, #0x44]
	ldr r0, [r4, #0x354]
	tst r0, #8
	beq _02172054
	ldr r0, =g_obj
	ldr r1, [r4, #0xd8]
	ldr r0, [r0, #0x10]
	ldr r3, [r4, #0x9c]
	smull r2, r0, r1, r0
	adds r1, r2, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r1, r3, r1
	str r1, [r4, #0x9c]
	ldr r0, [r4, #0xdc]
	cmp r1, r0
	strgt r0, [r4, #0x9c]
	ldr r1, [r4, #0x48]
	ldr r0, [r4, #0x9c]
	add r1, r1, r0
	str r1, [r4, #0x48]
	ldr r0, [r4, #0xe80]
	sub r0, r0, #0x15000
	cmp r1, r0
	blt _02172054
	str r0, [r4, #0x48]
	ldr r1, [r4, #0x354]
	mov r0, #0
	bic r1, r1, #8
	str r1, [r4, #0x354]
	str r0, [r4, #0x9c]
	bl GetSfxVolume
	mov r1, r0
	ldr r0, [r4, #0x138]
	bl NNS_SndPlayerSetVolume
_02172054:
	ldr r2, [r4, #0x44]
	ldr r0, [r4, #0x8c]
	add r1, r4, #0x3000
	sub r0, r2, r0
	str r0, [r4, #0xbc]
	ldr r2, [r4, #0x48]
	ldr r0, [r4, #0x90]
	sub r0, r2, r0
	str r0, [r4, #0xc0]
	ldr r2, [r4, #0x4c]
	ldr r0, [r4, #0x94]
	sub r0, r2, r0
	str r0, [r4, #0xc4]
	ldr r0, [r1, #0xd0c]
	add r0, r0, #0x1dc0
	add r0, r0, #0x4000
	str r0, [r1, #0xd0c]
	ldr r0, [r4, #0x28]
	cmp r0, #0
	beq _021720B4
	cmp r0, #1
	beq _02172348
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_021720B4:
	ldr r1, [r4, #0x4c]
	cmp r1, #0
	beq _021720D8
	ldr r0, =0xFFFFF334
	add r0, r1, r0
	str r0, [r4, #0x4c]
	cmp r0, #0
	movle r0, #0
	strle r0, [r4, #0x4c]
_021720D8:
	ldrh r0, [r4, #0x34]
	mov r1, #0
	mov r2, #0x100
	bl ObjRoopMove16
	add r3, r4, #0x3000
	strh r0, [r4, #0x34]
	ldr r0, [r3, #0xd0c]
	cmp r0, #0x12c000
	ble _02172180
	sub r0, r0, #0x12c000
	str r0, [r3, #0xd0c]
	add r0, r4, #0x3d00
	ldrsh r5, [r0, #4]
	mov r0, #0x5d0
	add r2, r4, #0x124
	smlabb r1, r5, r0, r4
	add r5, r5, #1
	add r1, r1, #0xf00
	and r5, r5, #7
	smlabb r5, r5, r0, r4
	ldrsb r1, [r1, #0x34]
	mov r0, #0xc
	add sp, sp, #8
	mla r0, r1, r0, r5
	add r0, r0, #0x2fc
	add r0, r0, #0xc00
	add r5, r2, #0x3c00
	ldmia r0, {r0, r1, r2}
	stmia r5, {r0, r1, r2}
	ldr r1, =0x00005DC0
	mov r0, #1
	str r1, [r3, #0xd08]
	strh r0, [r4, #0x32]
	ldr r1, [r4, #0x28]
	mov r0, #0
	add r1, r1, #1
	str r1, [r4, #0x28]
	ldr r1, [r3, #0xd0c]
	rsb r1, r1, #0
	str r1, [r3, #0xd10]
	str r0, [r3, #0xd18]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_02172180:
	mov r1, #0x12c000
	bl FX_Div
	mov r0, r0, lsl #0x12
	mov r0, r0, lsr #0x10
	add r1, r0, #0xc000
	rsb r0, r0, #0x10000
	mov r3, r0, lsl #0x10
	strh r1, [r4, #0x32]
	add r0, r4, #0x3d00
	ldrh r2, [r0, #0x32]
	ldr r1, =FX_SinCosTable_
	ldr ip, =0x000BF153
	add r0, r2, r3, lsr #16
	sub r0, r0, #0x4000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r5, r0, lsl #1
	mov r0, r5, lsl #1
	ldrsh r7, [r1, r0]
	add r0, r5, #1
	mov r0, r0, lsl #1
	ldrsh r5, [r1, r0]
	umull r0, r8, r7, ip
	mov lr, #0
	umull r1, r6, r5, ip
	adds r9, r0, #0x800
	mla r8, r7, lr, r8
	mov r0, r7, asr #0x1f
	mla r8, r0, ip, r8
	adc r0, r8, #0
	adds r7, r1, #0x800
	mov r1, r9, lsr #0xc
	mla r6, r5, lr, r6
	mov r5, r5, asr #0x1f
	mla r6, r5, ip, r6
	adc r5, r6, #0
	mov r6, r7, lsr #0xc
	cmp r2, #0x8000
	mov r3, r3, lsr #0x10
	orr r1, r1, r0, lsl #20
	orr r6, r6, r5, lsl #20
	bne _02172244
	add r0, r4, #0x3000
	str r1, [r0, #0xd10]
	str r6, [r0, #0xd18]
	b _02172290
_02172244:
	cmp r2, #0xc000
	bne _02172260
	rsb r2, r6, #0
	add r0, r4, #0x3000
	str r2, [r0, #0xd10]
	str r1, [r0, #0xd18]
	b _02172290
_02172260:
	cmp r2, #0
	bne _02172280
	rsb r1, r1, #0
	add r0, r4, #0x3000
	str r1, [r0, #0xd10]
	rsb r1, r6, #0
	str r1, [r0, #0xd18]
	b _02172290
_02172280:
	add r0, r4, #0x3000
	str r6, [r0, #0xd10]
	rsb r1, r1, #0
	str r1, [r0, #0xd18]
_02172290:
	ldr r0, =0x00003FFF
	rsb r1, r3, #0x10000
	and r0, r1, r0
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r5, r0, lsl #1
	ldr r2, =FX_SinCosTable_
	mov r0, r5, lsl #1
	ldrsh r3, [r2, r0]
	add r0, r5, #1
	mov r0, r0, lsl #1
	ldrsh ip, [r2, r0]
	ldr r1, =0x000BF153
	mov r2, #0
	umull r0, r6, r3, r1
	umull r5, lr, ip, r1
	adds r7, r0, #0x800
	mla r6, r3, r2, r6
	mla lr, ip, r2, lr
	mov r0, r3, asr #0x1f
	mla r6, r0, r1, r6
	mov r2, ip, asr #0x1f
	adc r3, r6, #0
	mov r0, r7, lsr #0xc
	orr r0, r0, r3, lsl #20
	add r3, r4, #0x3000
	str r0, [r3, #0xd38]
	adds r5, r5, #0x800
	mla lr, r2, r1, lr
	mov r6, r0, asr #2
	ldr r4, [r4, #0x44]
	add r0, r6, r0, lsl #1
	sub r4, r4, r0
	adc r2, lr, #0
	mov r5, r5, lsr #0xc
	orr r5, r5, r2, lsl #20
	rsb r0, r1, #0
	add r0, r5, r0
	str r4, [r3, #0xd38]
	rsb r0, r0, #0
	add sp, sp, #8
	str r0, [r3, #0xd40]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_02172348:
	ldr r2, [r1, #0xd0c]
	mov r0, #0
	rsb r2, r2, #0
	str r2, [r1, #0xd10]
	str r0, [r1, #0xd18]
	ldr r1, [r4, #0x35c]
	cmp r1, #0
	beq _021723C0
	ldr r0, [r1, #0x6d8]
	cmp r0, r4
	bne _021723C0
	ldr r0, [r1, #0x5d8]
	tst r0, #0x400
	bne _021723C0
	add r0, r1, #0x600
	ldrsh r1, [r0, #0xde]
	cmp r1, #0
	subgt r1, r1, #2
	strgth r1, [r0, #0xde]
	ldr r0, [r4, #0x35c]
	add r0, r0, #0x600
	ldrsh r1, [r0, #0xde]
	cmp r1, #0
	bgt _021723C0
	mov r1, #0
	strh r1, [r0, #0xde]
	ldr r1, [r4, #0x35c]
	ldr r0, [r1, #0x5dc]
	bic r0, r0, #0x20
	str r0, [r1, #0x5dc]
_021723C0:
	ldr r1, [r4, #0x4c]
	cmp r1, #0
	beq _02172420
	ldr r0, =0xFFFFF334
	add r0, r1, r0
	str r0, [r4, #0x4c]
	cmp r0, #0
	bgt _02172420
	mov r0, #0
	str r0, [r4, #0x4c]
	ldr r1, [r4, #0x35c]
	cmp r1, #0
	beq _02172414
	ldr r0, [r1, #0x6d8]
	cmp r0, r4
	bne _02172414
	ldr r0, [r1, #0x5d8]
	tst r0, #0x400
	ldreq r0, [r1, #0x20]
	orreq r0, r0, #0x200
	streq r0, [r1, #0x20]
_02172414:
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x200
	str r0, [r4, #0x20]
_02172420:
	add r0, r4, #0x3000
	ldr r1, [r0, #0xd0c]
	cmp r1, #0x1ac000
	addle sp, sp, #8
	ldmleia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldr r1, [r4, #0x18]
	mov r3, #0
	orr r1, r1, #1
	str r1, [r4, #0x18]
	ldr r1, [r4, #0x354]
	ldr r2, =Truck__State_2170E10
	bic r1, r1, #2
	str r1, [r4, #0x354]
	ldr ip, [r4, #0x1c]
	mov r1, r4
	orr ip, ip, #0x80
	bic ip, ip, #0x2000
	str ip, [r4, #0x1c]
	ldr r0, [r0, #0xd08]
	str r0, [r4, #0xc8]
	str r3, [r4, #0x9c]
	strh r3, [r4, #0x32]
	ldr r0, [r4, #0x20]
	bic r0, r0, #0x40
	str r0, [r4, #0x20]
	str r3, [r4, #0xfc]
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x200
	str r0, [r4, #0x20]
	str r2, [r4, #0xf4]
	ldr r0, [r4, #0x35c]
	bl Player__Func_2021B44
	ldr r0, [r4, #0x138]
	mov r1, #0
	bl NNS_SndPlayerStopSeq
	mov r2, #0
	mov r0, #0x62
	str r2, [sp]
	sub r1, r0, #0x63
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}

// clang-format on
#endif
}

// Draws the 3D tunnel: each part of the track kept, what stands on it and its candles, all moved and turned around the
// truck; then the dark tunnel around them.
NONMATCH_FUNC void Truck__Draw_21724F4(void)
{
#ifdef NON_MATCHING
    Truck *work = TaskGetWorkCurrent(Truck);

    VecU16 dir = { 0, 0, 0 };

    StageDisplayFlags displayFlag = DISPLAY_FLAG_DISABLE_ROTATION | DISPLAY_FLAG_DISABLE_POSITION | DISPLAY_FLAG_DISABLE_SCALE;

    fx32 camX;
    fx32 camY;
    Truck__GetCamera(&camX, &camY);

    s32 slot           = work->currentTrackSlot;
    Truck3DTrack *part = &work->trackList[slot];

    fx32 originX;
    fx32 originZ;
    if ((work->targetDir.y & 0x3FFF) != 0 || work->gameWork.objWork.state == (StageTaskState)Truck__State_2171F98)
    {
        fx32 radius = part->exitLane == 2 ? TRUCK_CURVE_RADIUS : -TRUCK_CURVE_RADIUS;
        u16 side    = work->trackDir.y - FLOAT_DEG_TO_IDX(90.0);

        originX = work->trackPosition.x + MultiplyFX(radius, SinFX(side));
        originZ = work->trackPosition.z + MultiplyFX(radius, CosFX(side));
    }
    else
    {
        originX = work->trackPosition.x;
        originZ = work->trackPosition.z;
    }

    MtxFx43 mtxView;
    MtxFx43 mtxStep;

    while (part->trackFlags != 0)
    {
        s32 lane;
        for (lane = 0; lane < TRUCK_TRACK_LANES; lane++)
        {
            if ((part->trackFlags & (1 << lane)) == 0)
                continue;

            VecFx32 position;
            position.x = work->gameWork.objWork.position.x;
            position.y = part->position[lane].y;
            position.z = work->gameWork.objWork.position.z;

            AnimatorMDL *model = &work->aniTruckTrack[part->objectType[0]];
            dir.y              = work->targetDir.y - FLOAT_DEG_TO_IDX(180.0);

            Truck__MakeViewMtx(work, &mtxView, &mtxStep, part->dir[lane].y - FLOAT_DEG_TO_IDX(180.0), -dir.y, part->position[lane].x - originX,
                               part->position[lane].z - originZ);

            MI_Copy36B(&mtxView, &model->work.rotation);
            model->work.translation.x = position.x - camX;
            model->work.translation.y = -(position.y - camY);
            model->work.translation.z = position.z;
            model->work.translation.x += FX32_FROM_WHOLE(g_obj.offset.x);
            model->work.translation.y += FX32_FROM_WHOLE(g_obj.offset.y);
            model->work.translation.x += mtxView.m[3][0];
            model->work.translation.y -= mtxView.m[3][1];
            model->work.translation.z += mtxView.m[3][2];
            StageTask__Draw3DEx(&work->aniTruckTrack[part->objectType[0]].work, &position, &dir, NULL, &displayFlag, NULL, NULL, NULL);

            s32 column;
            for (column = 0; column < TRUCK_TRACK_COLUMNS; column++)
            {
                s32 i;
                for (i = 0; i < TRUCK_COLUMN_OBJECTS; i++)
                {
                    Truck3DObject *object = part->objectPtr[lane][column][i];
                    if (object == NULL || (object->gameWork.objWork.flag & (STAGE_TASK_FLAG_DESTROYED | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME)) != 0)
                    {
                        part->objectPtr[lane][column][i] = NULL;
                        continue;
                    }

                    Truck__MakeViewMtx(work, &mtxView, &mtxStep, part->dir[lane].y - FLOAT_DEG_TO_IDX(180.0), -dir.y, object->position.x - originX,
                                       object->position.z - originZ);

                    object->gameWork.objWork.position.x = position.x + mtxView.m[3][0];
                    object->gameWork.objWork.position.y = object->position.y;
                    object->gameWork.objWork.position.z = position.z + mtxView.m[3][2];
                    object->gameWork.objWork.dir.y      = dir.y + (part->dir[lane].y - FLOAT_DEG_TO_IDX(180.0));
                    if (column == 0)
                        object->gameWork.objWork.dir.y -= FLOAT_DEG_TO_IDX(90.0);
                    else if (column == 2)
                        object->gameWork.objWork.dir.y += FLOAT_DEG_TO_IDX(90.0);
                }
            }

            s32 stretch;
            for (stretch = 0; stretch < TRUCK_CANDLE_STRETCHES; stretch++)
            {
                u16 rows = (part->candles[lane].rowFlags >> (stretch * TRUCK_CANDLE_ROWS)) & ((1 << TRUCK_CANDLE_ROWS) - 1);
                s32 row;
                for (row = 0; row < TRUCK_CANDLE_ROWS; row++)
                {
                    if ((rows & (1 << row)) == 0)
                        continue;

                    StageDisplayFlags candleFlag = (row == 0 ? DISPLAY_FLAG_FLIP_X : 0) | DISPLAY_FLAG_DISABLE_ROTATION | DISPLAY_FLAG_DISABLE_SCALE;

                    s32 i;
                    for (i = 0; i < TRUCK_CANDLE_COUNT; i++)
                    {
                        VecFx32 *candle = &part->candles[lane].position[0][stretch][row][i];
                        if (candle->y == 0)
                            continue;

                        VecFx32 candlePos;

                        Truck__MakeViewMtx(work, &mtxView, &mtxStep, part->dir[lane].y - FLOAT_DEG_TO_IDX(180.0), -dir.y, candle->x - originX, candle->z - originZ);
                        candlePos.x = position.x + mtxView.m[3][0];
                        candlePos.y = work->trackHeight + candle->y;
                        candlePos.z = position.z + mtxView.m[3][2];
                        StageTask__Draw3DEx(&work->aniCandle1.work, &candlePos, NULL, NULL, &candleFlag, NULL, NULL, NULL);

                        VecFx32 *other = &part->candles[lane].position[1][stretch][row][i];

                        Truck__MakeViewMtx(work, &mtxView, &mtxStep, part->dir[lane].y - FLOAT_DEG_TO_IDX(180.0), -dir.y, other->x - originX, other->z - originZ);
                        candlePos.x = position.x + mtxView.m[3][0];
                        candlePos.y = work->trackHeight + other->y;
                        candlePos.z = position.z + mtxView.m[3][2];
                        StageTask__Draw3DEx(&work->aniCandle2.work, &candlePos, NULL, NULL, &candleFlag, NULL, NULL, NULL);
                    }
                }
            }
        }

        if (slot == work->nextTrackSlot)
            break;

        slot = (slot + 1) & (TRUCK_TRACK_PARTS - 1);
        part = &work->trackList[slot];
    }

    VecFx32 baseScale;
    VecFx32 baseTranslation;
    FXMatrix33 baseRot;

    baseScale.x = FLOAT_TO_FX32(512.0);
    baseScale.y = FLOAT_TO_FX32(512.0);
    baseScale.z = FLOAT_TO_FX32(512.0);

    baseTranslation.x = work->cameraPosition.x - camX;
    baseTranslation.y = -(work->cameraPosition.y - camY);
    baseTranslation.z = work->cameraPosition.z;

    MTX_Identity33(baseRot.nnMtx);

    NNS_G3dGlbSetBaseScale(&baseScale);
    NNS_G3dGlbSetBaseRot(baseRot.nnMtx);
    NNS_G3dGlbSetBaseTrans(&baseTranslation);
    NNS_G3dGeMtxMode(GX_MTXMODE_POSITION);
    NNS_G3dGlbFlushP();
    NNS_G3dGeSendDL(work->cmdList, G3_GetDLSize(&work->gxInfo));

    AnimatePalette(&work->palCandle);
    if (CheckPaletteAnimationIsValid(&work->palCandle))
        DrawAnimatedPalette(&work->palCandle);
#else
// clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x150
	bl GetCurrentTaskWork_
	ldr r2, =0x00012100
	add r4, sp, #0x8c
	mov r3, #0
	ldr r1, =g_obj
	strh r3, [r4]
	strh r3, [r4, #2]
	strh r3, [r4, #4]
	str r2, [sp, #0x88]
	ldr r2, [r1, #0x40]
	str r0, [sp, #0x5c]
	cmp r2, #0
	beq _02172540
	add r0, sp, #0x98
	add r1, sp, #0x94
	blx r2
	b _02172550
_02172540:
	ldr r0, [r1, #0x2c]
	str r0, [sp, #0x98]
	ldr r0, [r1, #0x30]
	str r0, [sp, #0x94]
_02172550:
	ldr r0, [sp, #0x5c]
	ldr r2, =0x00003FFF
	add r1, r0, #0x3d00
	ldrsh r0, [r1, #4]
	str r0, [sp, #0x54]
	ldr r0, [sp, #0x5c]
	ldrh r3, [r1, #0x1e]
	add r0, r0, #0x284
	add r4, r0, #0xc00
	ldr r0, [sp, #0x54]
	mov r1, #0x5d0
	smlabb r0, r0, r1, r4
	str r0, [sp, #0x58]
	tst r3, r2
	bne _021725A0
	ldr r0, [sp, #0x5c]
	ldr r1, [r0, #0xf4]
	ldr r0, =Truck__State_2171F98
	cmp r1, r0
	bne _0217263C
_021725A0:
	ldr r0, [sp, #0x58]
	ldr r3, =FX_SinCosTable_
	ldrsb r0, [r0, #0xb0]
	cmp r0, #2
	ldr r0, [sp, #0x5c]
	ldreq r1, =0x000BF153
	add r0, r0, #0x3d00
	ldrh r4, [r0, #0x32]
	ldr r0, [sp, #0x5c]
	ldrne r1, =0xFFF40EAD
	add r2, r0, #0x3000
	sub r0, r4, #0x4000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r4, r0, lsl #1
	add r0, r4, #1
	mov r4, r4, lsl #1
	ldrsh r4, [r3, r4]
	mov r0, r0, lsl #1
	ldrsh r3, [r3, r0]
	smull r4, r5, r1, r4
	adds r6, r4, #0x800
	smull r4, r3, r1, r3
	adc r1, r5, #0
	ldr r0, [r2, #0xd24]
	mov r5, r6, lsr #0xc
	orr r5, r5, r1, lsl #20
	adds r4, r4, #0x800
	adc r1, r3, #0
	mov r3, r4, lsr #0xc
	add r0, r0, r5
	ldr r2, [r2, #0xd2c]
	orr r3, r3, r1, lsl #20
	str r0, [sp, #0x50]
	add r11, r2, r3
	b _02172650
_0217263C:
	ldr r0, [sp, #0x5c]
	add r1, r0, #0x3000
	ldr r0, [r1, #0xd24]
	ldr r11, [r1, #0xd2c]
	str r0, [sp, #0x50]
_02172650:
	ldr r0, [sp, #0x58]
	ldrb r0, [r0, #0xae]
	cmp r0, #0
	beq _02172F0C
_02172660:
	ldr r0, [sp, #0x58]
	ldr r7, =FX_SinCosTable_
	str r0, [sp, #0x44]
	mov r4, r0
	str r0, [sp, #0x40]
	add r0, r0, #0xb4
	str r0, [sp, #0x3c]
	mov r0, #0
	str r0, [sp, #0x64]
	ldr r0, [sp, #0x5c]
	add r8, sp, #0x114
	add r0, r0, #0x15c
	str r0, [sp, #0x70]
	ldr r0, [sp, #0x5c]
	add r6, sp, #0xe4
	add r0, r0, #0xe60
	str r0, [sp, #0x6c]
	ldr r0, [sp, #0x5c]
	add r0, r0, #0x4e0
	str r0, [sp, #0x68]
	ldr r0, [sp, #0x5c]
	add r5, r0, #0x3000
	add r0, r0, #0x3d00
	str r0, [sp, #0x74]
_021726C0:
	ldr r0, [sp, #0x58]
	mov r1, #1
	ldrb r2, [r0, #0xae]
	ldr r0, [sp, #0x64]
	tst r2, r1, lsl r0
	beq _02172E84
	ldr r0, [sp, #0x5c]
	mov r2, #0x144
	ldr r1, [r0, #0x44]
	mov r0, r8
	str r1, [sp, #0x144]
	ldr r1, [sp, #0x44]
	ldr r1, [r1, #0x7c]
	str r1, [sp, #0x148]
	ldr r1, [sp, #0x5c]
	ldr r1, [r1, #0x4c]
	str r1, [sp, #0x14c]
	ldr r1, [sp, #0x58]
	ldrb r10, [r1, #0]
	ldr r1, [sp, #0x74]
	ldrh r3, [r1, #0x1e]
	ldr r1, [sp, #0x68]
	mla r9, r10, r2, r1
	sub r1, r3, #0x8000
	strh r1, [sp, #0x8e]
	ldr r1, [sp, #0x44]
	ldr r2, [r1, #0x80]
	ldr r3, [r1, #0x78]
	ldr r1, [sp, #0x50]
	sub r10, r2, r11
	sub r1, r3, r1
	str r1, [sp, #0x4c]
	ldrh r1, [r4, #0x9e]
	sub r1, r1, #0x8000
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	add r2, r7, r2, lsl #1
	ldrsh r1, [r7, r1]
	ldrsh r2, [r2, #2]
	bl MTX_RotY43_
	mov r0, r6
	bl MTX_Identity43_
	ldr r2, [sp, #0x4c]
	mov r0, r6
	mov r1, r6
	mov r3, #0
	str r10, [sp]
	bl MTX_TransApply43
	mov r0, r8
	mov r1, r6
	mov r2, r8
	bl MTX_Concat43
	ldrh r1, [sp, #0x8e]
	mov r0, r6
	rsb r1, r1, #0
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	add r2, r7, r2, lsl #1
	ldrsh r1, [r7, r1]
	ldrsh r2, [r2, #2]
	bl MTX_RotY43_
	mov r0, r8
	mov r1, r6
	mov r2, r8
	bl MTX_Concat43
	mov r0, r6
	bl MTX_Identity43_
	ldr r1, [r5, #0xd18]
	mov r0, r6
	str r1, [sp]
	ldr r2, [r5, #0xd10]
	ldr r3, [r5, #0xd14]
	mov r1, r6
	bl MTX_TransApply43
	mov r0, r8
	mov r1, r6
	mov r2, r8
	bl MTX_Concat43
	mov r0, r8
	add r1, r9, #0x24
	bl MI_Copy36B
	ldr r2, [sp, #0x144]
	ldr r0, [sp, #0x98]
	add r1, sp, #0x144
	sub r0, r2, r0
	str r0, [r9, #0x48]
	ldr r3, [sp, #0x148]
	ldr r0, [sp, #0x94]
	add r2, sp, #0x8c
	sub r0, r3, r0
	rsb r0, r0, #0
	str r0, [r9, #0x4c]
	ldr r0, [sp, #0x14c]
	mov r3, #0
	str r0, [r9, #0x50]
	ldr r0, =g_obj
	ldr r10, [r9, #0x48]
	ldrsh r0, [r0, #0xc]
	add r0, r10, r0, lsl #12
	str r0, [r9, #0x48]
	ldr r0, =g_obj
	ldr r10, [r9, #0x4c]
	ldrsh r0, [r0, #0xe]
	add r0, r10, r0, lsl #12
	str r0, [r9, #0x4c]
	ldr r10, [r9, #0x48]
	ldr r0, [sp, #0x138]
	add r0, r10, r0
	str r0, [r9, #0x48]
	ldr r10, [r9, #0x4c]
	ldr r0, [sp, #0x13c]
	sub r0, r10, r0
	str r0, [r9, #0x4c]
	ldr r10, [r9, #0x50]
	ldr r0, [sp, #0x140]
	add r0, r10, r0
	str r0, [r9, #0x50]
	add r0, sp, #0x88
	str r0, [sp]
	mov r0, r3
	str r0, [sp, #4]
	str r0, [sp, #8]
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x58]
	mov r9, #0x144
	ldrb r10, [r0, #0]
	ldr r0, [sp, #0x68]
	mla r0, r10, r9, r0
	bl StageTask__Draw3DEx
	mov r0, #0
	str r0, [sp, #0x60]
	ldr r0, [sp, #0x40]
	str r0, [sp, #0x2c]
_021728FC:
	mov r9, #0
_02172900:
	ldr r0, [sp, #0x2c]
	add r0, r0, r9, lsl #2
	ldr r10, [r0, #0xc]
	cmp r10, #0
	beq _02172920
	ldr r0, [r10, #0x18]
	tst r0, #0xc
	beq _02172934
_02172920:
	ldr r0, [sp, #0x2c]
	add r1, r0, r9, lsl #2
	mov r0, #0
	str r0, [r1, #0xc]
	b _02172AA4
_02172934:
	ldr r2, [r10, #0x364]
	ldr r0, [sp, #0x50]
	ldr r1, [r10, #0x36c]
	sub r0, r2, r0
	str r0, [sp, #0x20]
	sub r0, r1, r11
	ldrh r1, [r4, #0x9e]
	str r0, [sp, #0x14]
	mov r0, r8
	sub r1, r1, #0x8000
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	add r2, r7, r2, lsl #1
	ldrsh r1, [r7, r1]
	ldrsh r2, [r2, #2]
	bl MTX_RotY43_
	mov r0, r6
	bl MTX_Identity43_
	ldr r0, [sp, #0x14]
	ldr r2, [sp, #0x20]
	str r0, [sp]
	mov r0, r6
	mov r1, r6
	mov r3, #0
	bl MTX_TransApply43
	mov r0, r8
	mov r1, r6
	mov r2, r8
	bl MTX_Concat43
	ldrh r1, [sp, #0x8e]
	mov r0, r6
	rsb r1, r1, #0
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	add r2, r7, r2, lsl #1
	ldrsh r1, [r7, r1]
	ldrsh r2, [r2, #2]
	bl MTX_RotY43_
	mov r0, r8
	mov r1, r6
	mov r2, r8
	bl MTX_Concat43
	mov r0, r6
	bl MTX_Identity43_
	ldr r1, [r5, #0xd18]
	mov r0, r6
	str r1, [sp]
	ldr r2, [r5, #0xd10]
	ldr r3, [r5, #0xd14]
	mov r1, r6
	bl MTX_TransApply43
	mov r0, r8
	mov r1, r6
	mov r2, r8
	bl MTX_Concat43
	ldr r1, [sp, #0x144]
	ldr r0, [sp, #0x138]
	add r0, r1, r0
	str r0, [r10, #0x44]
	ldr r0, [r10, #0x368]
	str r0, [r10, #0x48]
	ldr r1, [sp, #0x14c]
	ldr r0, [sp, #0x140]
	add r0, r1, r0
	str r0, [r10, #0x4c]
	ldr r0, [sp, #0x60]
	ldrh r1, [sp, #0x8e]
	cmp r0, #0
	ldrh r0, [r4, #0x9e]
	sub r0, r0, #0x8000
	add r0, r1, r0
	strh r0, [r10, #0x32]
	bne _02172A90
	ldrh r0, [r10, #0x32]
	sub r0, r0, #0x4000
	strh r0, [r10, #0x32]
	b _02172AA4
_02172A90:
	ldr r0, [sp, #0x60]
	cmp r0, #2
	ldreqh r0, [r10, #0x32]
	addeq r0, r0, #0x4000
	streqh r0, [r10, #0x32]
_02172AA4:
	add r9, r9, #1
	cmp r9, #3
	blt _02172900
	ldr r0, [sp, #0x2c]
	add r0, r0, #0xc
	str r0, [sp, #0x2c]
	ldr r0, [sp, #0x60]
	add r0, r0, #1
	str r0, [sp, #0x60]
	cmp r0, #3
	blt _021728FC
	mov r0, #0
	str r0, [sp, #0x10]
	str r0, [sp, #0x38]
	ldr r0, [sp, #0x3c]
	str r0, [sp, #0x34]
	add r0, r0, #0x100
	str r0, [sp, #0x7c]
_02172AEC:
	ldr r0, [sp, #0x34]
	mov r9, #0
	str r0, [sp, #0x30]
	ldr r0, [sp, #0x7c]
	ldrh r1, [r0, #0xb0]
	ldr r0, [sp, #0x38]
	mov r0, r1, asr r0
	and r0, r0, #3
	mov r0, r0, lsl #0x10
	str r0, [sp, #0x78]
_02172B14:
	mov r0, #1
	mov r1, r0, lsl r9
	ldr r0, [sp, #0x78]
	tst r1, r0, lsr #16
	beq _02172E40
	cmp r9, #0
	moveq r1, #1
	movne r1, #0
	orr r0, r1, #0x100
	orr r0, r0, #0x10000
	str r0, [sp, #0x84]
	mov r0, #0
	ldr r10, [sp, #0x30]
	str r0, [sp, #0x48]
_02172B4C:
	ldr r0, [r10, #4]
	cmp r0, #0
	beq _02172E28
	ldr r2, [r10, #0]
	ldr r0, [sp, #0x50]
	ldr r1, [r10, #8]
	sub r0, r2, r0
	str r0, [sp, #0x24]
	sub r0, r1, r11
	ldrh r1, [r4, #0x9e]
	str r0, [sp, #0x18]
	mov r0, r8
	sub r1, r1, #0x8000
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	add r2, r7, r2, lsl #1
	ldrsh r1, [r7, r1]
	ldrsh r2, [r2, #2]
	bl MTX_RotY43_
	mov r0, r6
	bl MTX_Identity43_
	ldr r0, [sp, #0x18]
	ldr r2, [sp, #0x24]
	str r0, [sp]
	mov r0, r6
	mov r1, r6
	mov r3, #0
	bl MTX_TransApply43
	mov r0, r8
	mov r1, r6
	mov r2, r8
	bl MTX_Concat43
	ldrh r1, [sp, #0x8e]
	mov r0, r6
	rsb r1, r1, #0
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	add r2, r7, r2, lsl #1
	ldrsh r1, [r7, r1]
	ldrsh r2, [r2, #2]
	bl MTX_RotY43_
	mov r0, r8
	mov r1, r6
	mov r2, r8
	bl MTX_Concat43
	mov r0, r6
	bl MTX_Identity43_
	ldr r1, [r5, #0xd18]
	mov r0, r6
	str r1, [sp]
	ldr r2, [r5, #0xd10]
	ldr r3, [r5, #0xd14]
	mov r1, r6
	bl MTX_TransApply43
	mov r0, r8
	mov r1, r6
	mov r2, r8
	bl MTX_Concat43
	ldr r2, [sp, #0x144]
	ldr r0, [sp, #0x138]
	ldr r1, [sp, #0x14c]
	add r0, r2, r0
	str r0, [sp, #0xd8]
	ldr r0, [sp, #0x5c]
	ldr r2, [r10, #4]
	ldr r3, [r0, #0xe80]
	ldr r0, [sp, #0x140]
	add r2, r3, r2
	add r0, r1, r0
	str r2, [sp, #0xdc]
	str r0, [sp, #0xe0]
	add r0, sp, #0x84
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	str r0, [sp, #8]
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x70]
	mov r2, #0
	add r0, r0, #0x3c00
	add r1, sp, #0xd8
	mov r3, r2
	bl StageTask__Draw3DEx
	ldr r2, [r10, #0xd8]
	ldr r0, [sp, #0x50]
	ldr r1, [r10, #0xe0]
	sub r0, r2, r0
	str r0, [sp, #0x28]
	sub r0, r1, r11
	ldrh r1, [r4, #0x9e]
	str r0, [sp, #0x1c]
	mov r0, r8
	sub r1, r1, #0x8000
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	add r2, r7, r2, lsl #1
	ldrsh r1, [r7, r1]
	ldrsh r2, [r2, #2]
	bl MTX_RotY43_
	mov r0, r6
	bl MTX_Identity43_
	ldr r0, [sp, #0x1c]
	ldr r2, [sp, #0x28]
	str r0, [sp]
	mov r0, r6
	mov r1, r6
	mov r3, #0
	bl MTX_TransApply43
	mov r0, r8
	mov r1, r6
	mov r2, r8
	bl MTX_Concat43
	ldrh r1, [sp, #0x8e]
	mov r0, r6
	rsb r1, r1, #0
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	add r2, r7, r2, lsl #1
	ldrsh r1, [r7, r1]
	ldrsh r2, [r2, #2]
	bl MTX_RotY43_
	mov r0, r8
	mov r1, r6
	mov r2, r8
	bl MTX_Concat43
	mov r0, r6
	bl MTX_Identity43_
	ldr r1, [r5, #0xd18]
	mov r0, r6
	str r1, [sp]
	ldr r2, [r5, #0xd10]
	ldr r3, [r5, #0xd14]
	mov r1, r6
	bl MTX_TransApply43
	mov r0, r8
	mov r1, r6
	mov r2, r8
	bl MTX_Concat43
	ldr r2, [sp, #0x144]
	ldr r0, [sp, #0x138]
	ldr r1, [sp, #0x14c]
	add r0, r2, r0
	str r0, [sp, #0xd8]
	ldr r0, [sp, #0x5c]
	ldr r2, [r10, #0xdc]
	ldr r3, [r0, #0xe80]
	ldr r0, [sp, #0x140]
	add r2, r3, r2
	add r0, r1, r0
	str r2, [sp, #0xdc]
	str r0, [sp, #0xe0]
	add r0, sp, #0x84
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	str r0, [sp, #8]
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x6c]
	mov r2, #0
	add r0, r0, #0x3000
	add r1, sp, #0xd8
	mov r3, r2
	bl StageTask__Draw3DEx
_02172E28:
	ldr r0, [sp, #0x48]
	add r10, r10, #0xc
	add r0, r0, #1
	str r0, [sp, #0x48]
	cmp r0, #3
	blt _02172B4C
_02172E40:
	ldr r0, [sp, #0x30]
	add r9, r9, #1
	add r0, r0, #0x24
	str r0, [sp, #0x30]
	cmp r9, #2
	blt _02172B14
	ldr r0, [sp, #0x38]
	add r0, r0, #2
	str r0, [sp, #0x38]
	ldr r0, [sp, #0x34]
	add r0, r0, #0x48
	str r0, [sp, #0x34]
	ldr r0, [sp, #0x10]
	add r0, r0, #1
	str r0, [sp, #0x10]
	cmp r0, #3
	blt _02172AEC
_02172E84:
	ldr r0, [sp, #0x44]
	add r4, r4, #6
	add r0, r0, #0xc
	str r0, [sp, #0x44]
	ldr r0, [sp, #0x40]
	add r0, r0, #0x24
	str r0, [sp, #0x40]
	ldr r0, [sp, #0x3c]
	add r0, r0, #0x1b4
	str r0, [sp, #0x3c]
	ldr r0, [sp, #0x64]
	add r0, r0, #1
	str r0, [sp, #0x64]
	cmp r0, #3
	blt _021726C0
	ldr r0, [sp, #0x5c]
	add r0, r0, #0x3d00
	ldrsh r1, [r0, #6]
	ldr r0, [sp, #0x54]
	cmp r0, r1
	beq _02172F0C
	add r2, r0, #1
	ldr r0, [sp, #0x5c]
	add r1, r0, #0x284
	and r0, r2, #7
	str r0, [sp, #0x54]
	add r2, r1, #0xc00
	mov r1, #0x5d0
	mov r0, r0
	smlabb r0, r0, r1, r2
	str r0, [sp, #0x58]
	ldrb r0, [r0, #0xae]
	cmp r0, #0
	bne _02172660
_02172F0C:
	mov r0, #0x200000
	str r0, [sp, #0xd4]
	str r0, [sp, #0xd0]
	str r0, [sp, #0xcc]
	ldr r0, [sp, #0x5c]
	ldr r2, [sp, #0x94]
	add r1, r0, #0x3000
	ldr r3, [r1, #0xd38]
	ldr r0, [sp, #0x98]
	sub r0, r3, r0
	str r0, [sp, #0xc0]
	ldr r3, [r1, #0xd3c]
	add r0, sp, #0x9c
	sub r2, r3, r2
	rsb r2, r2, #0
	str r2, [sp, #0xc4]
	ldr r1, [r1, #0xd40]
	str r1, [sp, #0xc8]
	bl MTX_Identity33_
	add r0, sp, #0xcc
	bl NNS_G3dGlbSetBaseScale
	ldr r1, =NNS_G3dGlb+0x000000BC
	add r0, sp, #0x9c
	bl MI_Copy36B
	ldr r1, =NNS_G3dGlb
	add r0, sp, #0xc0
	ldr r2, [r1, #0xfc]
	bic r2, r2, #0xa4
	str r2, [r1, #0xfc]
	bl NNS_G3dGlbSetBaseTrans
	mov r2, #1
	mov r0, #0x10
	add r1, sp, #0x80
	str r2, [sp, #0x80]
	bl NNS_G3dGeBufferOP_N
	bl NNS_G3dGlbFlushP
	ldr r0, [sp, #0x5c]
	add r0, r0, #0x3000
	ldr r1, [r0, #0xd44]
	tst r1, #3
	ldrne r1, [r0, #0xd48]
	ldr r0, [r0, #0xd4c]
	sub r1, r1, r0
	ldr r0, [sp, #0x5c]
	add r0, r0, #0x3000
	ldr r0, [r0, #0xd58]
	bl NNS_G3dGeSendDL
	ldr r0, [sp, #0x5c]
	add r0, r0, #0x364
	add r0, r0, #0x3c00
	bl AnimatePalette
	ldr r0, [sp, #0x5c]
	add r0, r0, #0x364
	add r0, r0, #0x3c00
	bl CheckPaletteAnimationIsValid
	cmp r0, #0
	addeq sp, sp, #0x150
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, [sp, #0x5c]
	add r0, r0, #0x364
	add r0, r0, #0x3c00
	bl DrawAnimatedPalette
	add sp, sp, #0x150
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}

// The truck reaches a trigger: the first one starts the 3D track, one marks where it ends, and the others add a part
// to it.
NONMATCH_FUNC void Truck3DTrigger__OnDefend_2173030(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Truck3DTrigger *trigger = (Truck3DTrigger *)rect2->parent;
    Player *player          = (Player *)rect1->parent;

    if (trigger == NULL || player == NULL || player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
        return;

    Truck *truck = (Truck *)player->gimmickObj;
    if (truck == NULL)
        return;

    if (truck->gameWork.objWork.objType != STAGE_OBJ_TYPE_OBJECT || truck->gameWork.mapObject->id != MAPOBJECT_173)
        return;

    switch (trigger->gameWork.mapObject->id)
    {
        case MAPOBJECT_178:
            truck->trackHeight = trigger->gameWork.objWork.position.y + FLOAT_TO_FX32(384.0);
            Truck__Func_217322C(truck, 0, 0, 0, 0);
            Truck__Func_217322C(truck, 0, 0, 0, 0);
            Truck__Func_217322C(truck, 0, 0, 0, 0);

            truck->trackList[0].entryLane     = 1;
            truck->trackList[0].position[1].y = truck->trackHeight + TRUCK_TRACK_DEPTH;
            truck->trackList[0].dir[1].y      = FLOAT_DEG_TO_IDX(180.0);
            truck->trackList[0].trackFlags    = 1 << 1;
            Truck__Func_2173304(&truck->trackList[1], &truck->trackList[0]);
            truck->trackList[0].exitLane  = 1;
            truck->trackList[1].entryLane = 1;
            Truck__Func_2173304(&truck->trackList[2], &truck->trackList[1]);
            truck->trackList[1].exitLane  = 1;
            truck->trackList[2].entryLane = 1;

            truck->trackProgress = player->objWork.position.x - trigger->gameWork.objWork.position.x;
            break;

        case MAPOBJECT_179:
            truck->endTrackSlot = truck->nextTrackSlot;
            Truck__Func_217322C(truck, 1, 0, 0, 0);
            Truck__Func_217322C(truck, 0, 0, 0, 0);
            break;

        default:
            if (trigger->gameWork.mapObject->id >= MAPOBJECT_183)
                Truck__Func_217322C(truck, 0, 0, 0, 0);
            Truck__Func_2173204(truck, trigger->gameWork.mapObject);
            break;
    }

    trigger->gameWork.objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
#else
// clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #4
	ldr r4, [r1, #0x1c]
	ldr r5, [r0, #0x1c]
	cmp r4, #0
	cmpne r5, #0
	addeq sp, sp, #4
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	ldrh r0, [r5, #0]
	cmp r0, #1
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, r5, r6, pc}
	ldr r6, [r5, #0x6d8]
	cmp r6, #0
	addeq sp, sp, #4
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	ldrh r0, [r6, #0]
	cmp r0, #3
	ldreq r0, [r6, #0x340]
	ldreqh r0, [r0, #2]
	cmpeq r0, #0xad
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, r5, r6, pc}
	ldr r0, [r4, #0x340]
	ldrh r0, [r0, #2]
	cmp r0, #0xb2
	beq _021730A8
	cmp r0, #0xb3
	beq _02173184
	b _021731C4
_021730A8:
	ldr r0, [r4, #0x48]
	mov r1, #0
	add r0, r0, #0x180000
	str r0, [r6, #0xe80]
	mov r0, r6
	mov r2, r1
	mov r3, r1
	str r1, [sp]
	bl Truck__Func_217322C
	mov r1, #0
	mov r0, r6
	mov r2, r1
	mov r3, r1
	str r1, [sp]
	bl Truck__Func_217322C
	mov r1, #0
	mov r0, r6
	mov r2, r1
	str r1, [sp]
	mov r3, r1
	bl Truck__Func_217322C
	mov r0, #1
	strb r0, [r6, #0xf33]
	ldr r0, [r6, #0xe80]
	mov r1, #0x8000
	add r0, r0, #0x15000
	str r0, [r6, #0xf0c]
	add r0, r6, #0xf00
	strh r1, [r0, #0x28]
	add r0, r6, #0x54
	add r0, r0, #0x1400
	mov r1, #2
	strb r1, [r6, #0xf32]
	add r1, r6, #0x284
	add r1, r1, #0xc00
	bl Truck__Func_2173304
	mov r1, #1
	strb r1, [r6, #0xf34]
	add r0, r6, #0x1000
	strb r1, [r0, #0x503]
	add r0, r6, #0x224
	add r0, r0, #0x1800
	add r1, r6, #0x54
	add r1, r1, #0x1400
	bl Truck__Func_2173304
	mov r2, #1
	add r0, r6, #0x1000
	add r1, r6, #0x3000
	strb r2, [r0, #0x504]
	strb r2, [r0, #0xad3]
	ldr r2, [r5, #0x44]
	ldr r0, [r4, #0x44]
	sub r0, r2, r0
	str r0, [r1, #0xd0c]
	b _021731F0
_02173184:
	add r1, r6, #0x3d00
	ldrsh r3, [r1, #6]
	mov r2, #0
	mov r0, r6
	strh r3, [r1, #0x36]
	mov r3, r2
	mov r1, #1
	str r2, [sp]
	bl Truck__Func_217322C
	mov r1, #0
	mov r0, r6
	mov r2, r1
	mov r3, r1
	str r1, [sp]
	bl Truck__Func_217322C
	b _021731F0
_021731C4:
	cmp r0, #0xb7
	blo _021731E4
	mov r1, #0
	mov r0, r6
	mov r2, r1
	mov r3, r1
	str r1, [sp]
	bl Truck__Func_217322C
_021731E4:
	ldr r1, [r4, #0x340]
	mov r0, r6
	bl Truck__Func_2173204
_021731F0:
	ldr r0, [r4, #0x18]
	orr r0, r0, #2
	str r0, [r4, #0x18]
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}

// clang-format on
#endif
}

// Adds the track part a trigger describes.
NONMATCH_FUNC void Truck__Func_2173204(Truck *work, MapObject *mapObject)
{
#ifdef NON_MATCHING
    Truck__Func_217322C(work, mapObject->id - MAPOBJECT_180, mapObject->left, mapObject->top, mapObject->width);
#else
// clang-format off
	stmdb sp!, {r3, lr}
	ldrb r2, [r1, #8]
	str r2, [sp]
	ldrh ip, [r1, #2]
	ldrb r2, [r1, #6]
	ldrb r3, [r1, #7]
	sub r1, ip, #0xb4
	and r1, r1, #0xff
	bl Truck__Func_217322C
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// Adds a part of the given shape to the end of the track, with what its three columns hold (low nibble: what, high
// nibble: its parameter). Nothing is added when the list is full.
NONMATCH_FUNC void Truck__Func_217322C(Truck *work, u8 type, u8 column0, u8 column1, u8 column2)
{
#ifdef NON_MATCHING
    s16 used = work->nextTrackSlot - work->currentTrackSlot;
    if (used >= 6 || used == -2)
        return;

    s32 slot            = work->nextTrackSlot;
    work->nextTrackSlot = (work->nextTrackSlot + 1) & (TRUCK_TRACK_PARTS - 1);

    Truck3DTrack *part  = &work->trackList[slot];
    part->objectType[0] = type;
    part->objectType[1] = column0 & 0xF;
    part->objectType[2] = column1 & 0xF;
    part->objectType[3] = column2 & 0xF;
    part->count[0]      = (column0 >> 4) & 0xF;
    part->count[1]      = (column1 >> 4) & 0xF;
    part->count[2]      = (column2 >> 4) & 0xF;
    part->entryLane = part->exitLane = TRUCK_LANE_NONE;

    if (part->objectType[0] >= 6)
        part->objectType[0] = 0;

    s32 i;
    for (i = 0; i < TRUCK_TRACK_COLUMNS; i++)
    {
        if (part->objectType[1 + i] >= 6)
            part->objectType[1 + i] = 0;
    }
#else
// clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	add r4, r0, #0x3d00
	ldrsh r9, [r4, #6]
	ldrsh r5, [r4, #4]
	sub r5, r9, r5
	mov r5, r5, lsl #0x10
	mov r5, r5, asr #0x10
	cmp r5, #6
	ldmgeia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
	mvn lr, #1
	cmp r5, lr
	ldmeqia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
	add r5, r9, #1
	and r8, r5, #7
	mov ip, #0x5d0
	strh r8, [r4, #6]
	mov r6, r2, asr #4
	add r10, r0, #0x284
	smulbb ip, r9, ip
	ldrb r7, [sp, #0x20]
	add r9, r10, #0xc00
	strb r1, [r9, ip]
	mov r0, r7, asr #4
	add r1, r9, ip
	and r2, r2, #0xf
	strb r2, [r1, #1]
	and r2, r3, #0xf
	strb r2, [r1, #2]
	and r2, r7, #0xf
	strb r2, [r1, #3]
	and r2, r6, #0xf
	mov r5, r3, asr #4
	strh r2, [r1, #4]
	and r2, r5, #0xf
	strh r2, [r1, #6]
	and r0, r0, #0xf
	strh r0, [r1, #8]
	add r0, lr, #1
	strb r0, [r1, #0xb0]
	strb r0, [r1, #0xaf]
	ldrb r0, [r9, ip]
	mov r4, #0
	cmp r0, #6
	movhs r0, #0
	strhsb r0, [r1]
	mov r0, r4
_021732E4:
	add r3, r1, r4
	ldrb r2, [r3, #1]
	add r4, r4, #1
	cmp r2, #6
	strhsb r0, [r3, #1]
	cmp r4, #3
	blt _021732E4
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}

// clang-format on
#endif
}

// Lays out a part after the one before it: the ways out its shape has, where each one ends and which way it heads, and
// the candles along them, with random heights and gaps.
NONMATCH_FUNC void Truck__Func_2173304(Truck3DTrack *work, Truck3DTrack *previous)
{
#ifdef NON_MATCHING
    u8 laneTable[6];
    u16 laneAngles[TRUCK_TRACK_LANES];
    s32 i;

    for (i = 0; i < 6; i++)
        laneTable[i] = TruckTrackLaneTable[i];
    for (i = 0; i < TRUCK_TRACK_LANES; i++)
        laneAngles[i] = TruckLaneAngles[i];

    work->trackFlags = laneTable[previous->objectType[0]];

    for (i = 0; i < TRUCK_TRACK_LANES; i++)
    {
        if ((work->trackFlags & (1 << i)) == 0)
            continue;

        work->position[i] = previous->position[previous->entryLane];
        work->dir[i]      = previous->dir[previous->entryLane];
        work->dir[i].y += laneAngles[i];

        u16 angle = previous->dir[previous->entryLane].y;
        if (laneAngles[i] != 0)
        {
            angle += laneAngles[i] < 0x8000 ? FLOAT_DEG_TO_IDX(45.0) : FLOAT_DEG_TO_IDX(315.0);
            work->position[i].x += MultiplyFX(SinFX(angle), TRUCK_BENT_LENGTH);
            work->position[i].z += MultiplyFX(CosFX(angle), TRUCK_BENT_LENGTH);
        }
        else
        {
            work->position[i].x += MultiplyFX(SinFX(angle), TRUCK_STRAIGHT_LENGTH);
            work->position[i].z += MultiplyFX(CosFX(angle), TRUCK_STRAIGHT_LENGTH);
        }

        u8 lanes   = laneTable[work->objectType[0]];
        s32 count2 = (lanes & 2) != 0 ? 1 : TRUCK_CANDLE_COUNT;
        s32 count1 = (lanes & 1) != 0 ? 1 : TRUCK_CANDLE_COUNT;
        s32 count4 = (lanes & 4) != 0 ? 1 : TRUCK_CANDLE_COUNT;

        s32 stretch;
        for (stretch = 0; stretch < TRUCK_CANDLE_STRETCHES; stretch++)
        {
            if ((laneTable[work->objectType[0]] & (1 << stretch)) == 0)
                continue;

            TruckTrackCandles *candles = &work->candles[i];

            if (stretch == 0)
            {
                Truck__PlaceCandleArc(work, i, &candles->position[0][0][1][0], &candles->position[1][0][1][0], count2, 0x3556, -TRUCK_CURVE_RADIUS, -0x1555);
                candles->rowFlags |= 1 << 1;
            }
            else if (stretch == 1)
            {
                Truck__PlaceCandleRow(work, i, &candles->position[0][1][0][0], &candles->position[1][1][0][0], count1, -0x30000, -0x38000);
                Truck__PlaceCandleRow(work, i, &candles->position[0][1][1][0], &candles->position[1][1][1][0], count4, 0x30000, 0x38000);
                candles->rowFlags |= (1 << 2) | (1 << 3);
            }
            else
            {
                Truck__PlaceCandleArc(work, i, &candles->position[0][2][0][0], &candles->position[1][2][0][0], count2, 0x8000 - 0x3556, TRUCK_CURVE_RADIUS, 0x1555);
                candles->rowFlags |= 1 << 4;
            }
        }
    }
#else
// clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x88
	ldr r2, =Truck__byte_21885A4
	str r1, [sp, #8]
	str r0, [sp, #4]
	ldr r0, [sp, #8]
	ldrb r9, [r2, #0]
	ldrb r8, [r2, #1]
	ldrb r7, [r2, #2]
	ldrb r6, [r2, #3]
	ldrb r5, [r2, #4]
	ldrb r1, [r2, #5]
	strb r8, [sp, #0x83]
	ldrh r4, [r2, #6]
	ldrh r3, [r2, #8]
	ldrh r2, [r2, #0xa]
	ldrb r0, [r0, #0]
	add r10, sp, #0x82
	strb r9, [sp, #0x82]
	ldr r8, [sp, #4]
	strb r7, [sp, #0x84]
	strb r6, [sp, #0x85]
	strb r5, [sp, #0x86]
	strb r1, [sp, #0x87]
	ldrb r1, [r10, r0]
	mov r0, r8
	mov r9, r8
	strb r1, [r0, #0xae]
	add r0, r0, #0xb4
	str r0, [sp, #0x34]
	mov r0, #0
	strh r4, [sp, #0x7c]
	strh r3, [sp, #0x7e]
	strh r2, [sp, #0x80]
	str r0, [sp, #0x44]
_02173390:
	ldr r0, [sp, #4]
	mov r1, #1
	ldrb r2, [r0, #0xae]
	ldr r0, [sp, #0x44]
	tst r2, r1, lsl r0
	beq _02173E44
	ldr r0, [sp, #8]
	mov r1, #0xc
	ldrsb r2, [r0, #0xaf]
	add r3, r8, #0x78
	mla r0, r2, r1, r0
	add r0, r0, #0x78
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [sp, #8]
	mov r1, #6
	ldrsb r4, [r0, #0xaf]
	add r2, sp, #0x7c
	mla r7, r4, r1, r0
	ldr r0, [sp, #0x44]
	ldrh r6, [r7, #0x9c]
	ldrh r5, [r7, #0x9e]
	mov r0, r0, lsl #1
	ldrh r4, [r2, r0]
	strh r6, [r9, #0x9c]
	strh r5, [r9, #0x9e]
	ldrh r0, [r7, #0xa0]
	cmp r4, #0
	strh r0, [r9, #0xa0]
	ldrh r0, [r9, #0x9e]
	add r0, r0, r4
	strh r0, [r9, #0x9e]
	ldr r0, [sp, #8]
	ldrsb r2, [r0, #0xaf]
	mla r0, r2, r1, r0
	ldrh r0, [r0, #0x9e]
	mov r1, #0
	beq _02173490
	cmp r4, #0x8000
	addlo r0, r0, #0x2000
	addhs r0, r0, #0xe000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r6, r0, lsl #1
	ldr r2, =FX_SinCosTable_
	mov r0, r6, lsl #1
	ldrsh r3, [r2, r0]
	ldr r0, =0x0010E3B5
	add r2, r2, r6, lsl #1
	umull r5, r4, r3, r0
	mla r4, r3, r1, r4
	mov r3, r3, asr #0x1f
	mla r4, r3, r0, r4
	adds r5, r5, #0x800
	adc r3, r4, #0
	mov r4, r5, lsr #0xc
	ldr r5, [r8, #0x78]
	orr r4, r4, r3, lsl #20
	add r3, r5, r4
	str r3, [r8, #0x78]
	b _021734E0
_02173490:
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r7, r0, lsl #1
	ldr r2, =FX_SinCosTable_
	mov r0, r7, lsl #1
	ldrsh r4, [r2, r0]
	mov r0, #0x12c000
	add r2, r2, r7, lsl #1
	umull r6, r5, r4, r0
	mla r5, r4, r1, r5
	mov r4, r4, asr #0x1f
	mla r5, r4, r0, r5
	adds r6, r6, #0x800
	adc r4, r5, #0
	mov r5, r6, lsr #0xc
	orr r5, r5, r4, lsl #20
	ldr r4, [r3, #0]
	add r4, r4, r5
	str r4, [r3]
_021734E0:
	ldrsh r2, [r2, #2]
	ldr r5, [r8, #0x80]
	ldr r6, =_mt_math_rand
	umull r4, r3, r2, r0
	mla r3, r2, r1, r3
	mov r1, r2, asr #0x1f
	mla r3, r1, r0, r3
	adds r1, r4, #0x800
	adc r0, r3, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r0, r5, r1
	str r0, [r8, #0x80]
	ldr r0, [sp, #4]
	ldr r4, =0x00196225
	ldrb r1, [r0, #0]
	add r0, sp, #0x82
	ldr r5, =0x3C6EF35F
	ldrb r1, [r0, r1]
	add r7, sp, #0x74
	add r11, sp, #0x78
	tst r1, #2
	movne r0, #1
	strne r0, [sp, #0x14]
	moveq r0, #3
	streq r0, [sp, #0x14]
	tst r1, #1
	movne r0, #1
	strne r0, [sp, #0x10]
	moveq r0, #3
	streq r0, [sp, #0x10]
	tst r1, #4
	movne r0, #1
	strne r0, [sp, #0xc]
	moveq r0, #3
	streq r0, [sp, #0xc]
	ldr r0, [sp, #0x34]
	str r0, [sp, #0x30]
	mov r0, #0
	str r0, [sp, #0x40]
	mov r0, #0x30000
	str r0, [sp, #0x54]
	ldr r0, =0xFFFFFAAB
	rsb r0, r0, #0
	str r0, [sp, #0x48]
	ldr r0, [sp, #0x54]
	rsb r0, r0, #0
	str r0, [sp, #0x54]
	sub r0, r0, #0x8000
	str r0, [sp, #0x58]
	ldr r0, [sp, #0x54]
	sub r0, r0, #0xca000
	str r0, [sp, #0x50]
	ldr r0, =0x00003556
	rsb r0, r0, #0x8000
	str r0, [sp, #0x5c]
	ldr r0, [sp, #0x34]
	add r0, r0, #0x1b0
	str r0, [sp, #0x4c]
	ldr r0, =0x000EF153
	sub r0, r0, #0x30000
	str r0, [sp, #0x60]
	ldr r0, =0x000EF153
	sub r0, r0, #0x30000
	str r0, [sp, #0x68]
	ldr r0, =0xFFFFFAAB
	rsb r0, r0, #0x1000
	str r0, [sp, #0x64]
	ldr r0, =0x000EF153
	sub r0, r0, #0x30000
	str r0, [sp, #0x6c]
	ldr r0, =0x000EF153
	sub r0, r0, #0x30000
	str r0, [sp, #0x70]
_02173608:
	ldr r0, [sp, #4]
	ldrb r1, [r0, #0]
	add r0, sp, #0x82
	ldrb r2, [r0, r1]
	ldr r0, [sp, #0x40]
	mov r1, #1
	tst r2, r1, lsl r0
	beq _02173E24
	cmp r0, #0
	bne _02173864
	ldr r0, [sp, #0x14]
	cmp r0, #0
	ldr r0, =0x00003556
	str r0, [sp, #0x2c]
	mov r0, #0
	str r0, [sp, #0x3c]
	ble _02173810
	ldr r10, [sp, #0x30]
_02173650:
	ldr r0, [r6, #0]
	mla r1, r0, r4, r5
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	tst r0, #2
	str r1, [r6]
	movne r0, #0
	strne r0, [r10, #0x28]
	bne _021737F4
	ldr r0, [sp, #0x2c]
	ldr r1, =0x000EF153
	str r0, [sp]
	mov r0, #0
	mov r2, r7
	mov r3, r11
	bl AkMath__Func_2002C98
	ldr r1, [sp, #0x78]
	ldr r0, [sp, #0x60]
	mov r2, r7
	sub r0, r1, r0
	str r0, [sp, #0x78]
	ldrh r0, [r9, #0x9e]
	mov r3, r11
	sub r0, r0, #0x8000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [sp]
	ldr r0, [sp, #0x74]
	ldr r1, [sp, #0x78]
	bl AkMath__Func_2002C98
	ldr r1, [sp, #0x78]
	ldr r0, [r8, #0x78]
	mov r2, r7
	add r0, r1, r0
	str r0, [r10, #0x24]
	ldr r0, [r6, #0]
	mov r3, r11
	mla r1, r0, r4, r5
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #0x1f
	sub r0, r0, #0x64
	str r1, [r6]
	mov r0, r0, lsl #0xc
	str r0, [r10, #0x28]
	ldr r1, [sp, #0x74]
	ldr r0, [r8, #0x80]
	add r0, r1, r0
	str r0, [r10, #0x2c]
	ldr r0, [r6, #0]
	mla r1, r0, r4, r5
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	tst r0, #1
	str r1, [r6]
	ldrne r1, [sp, #0x48]
	ldr r0, [sp, #0x2c]
	ldreq r1, =0xFFFFFAAB
	add r0, r0, r1
	ldr r1, =0x000EF153
	str r0, [sp]
	mov r0, #0
	add r1, r1, #0x8000
	bl AkMath__Func_2002C98
	ldr r1, [sp, #0x78]
	ldr r0, [sp, #0x68]
	mov r2, r7
	sub r0, r1, r0
	str r0, [sp, #0x78]
	ldrh r0, [r9, #0x9e]
	mov r3, r11
	sub r0, r0, #0x8000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [sp]
	ldr r0, [sp, #0x74]
	ldr r1, [sp, #0x78]
	bl AkMath__Func_2002C98
	ldr r1, [sp, #0x2c]
	ldr r0, [sp, #0x64]
	ldr r3, [sp, #0x78]
	sub r0, r1, r0
	ldr r2, [r8, #0x78]
	mov r0, r0, lsl #0x10
	add r1, r3, r2
	mov r0, r0, lsr #0x10
	str r1, [r10, #0xfc]
	str r0, [sp, #0x2c]
	ldr r0, [r6, #0]
	mla r1, r0, r4, r5
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #0x1f
	sub r0, r0, #0x5a
	str r1, [r6]
	mov r0, r0, lsl #0xc
	str r0, [r10, #0x100]
	ldr r1, [sp, #0x74]
	ldr r0, [r8, #0x80]
	add r0, r1, r0
	str r0, [r10, #0x104]
_021737F4:
	ldr r0, [sp, #0x3c]
	add r10, r10, #0xc
	add r1, r0, #1
	ldr r0, [sp, #0x14]
	str r1, [sp, #0x3c]
	cmp r1, r0
	blt _02173650
_02173810:
	ldr r0, [sp, #0x3c]
	cmp r0, #3
	bge _0217384C
	mov r2, r0
	ldr r0, [sp, #0x30]
	mov r1, #0xc
	mla r1, r2, r1, r0
_0217382C:
	mov r0, #0
	str r0, [r1, #0x28]
	ldr r0, [sp, #0x3c]
	add r1, r1, #0xc
	add r0, r0, #1
	str r0, [sp, #0x3c]
	cmp r0, #3
	blt _0217382C
_0217384C:
	ldr r0, [sp, #0x4c]
	ldrh r0, [r0, #0]
	orr r1, r0, #2
	ldr r0, [sp, #0x4c]
	strh r1, [r0]
	b _02173E24
_02173864:
	cmp r0, #1
	bne _02173BF4
	ldr r0, [sp, #0x10]
	cmp r0, #0
	ldr r0, [sp, #0x50]
	str r0, [sp, #0x38]
	mov r0, #0
	str r0, [sp, #0x1c]
	ble _021739E8
	ldr r10, [sp, #0x30]
_0217388C:
	ldr r0, [r6, #0]
	mla r1, r0, r4, r5
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	tst r0, #2
	str r1, [r6]
	movne r0, #0
	strne r0, [r10, #4]
	bne _021739CC
	ldrh r2, [r9, #0x9e]
	ldr r0, [sp, #0x38]
	ldr r1, [sp, #0x54]
	sub r2, r2, #0x8000
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	str r2, [sp]
	mov r2, r7
	mov r3, r11
	bl AkMath__Func_2002C98
	ldr r1, [sp, #0x78]
	ldr r0, [r8, #0x78]
	mov r2, r7
	add r0, r1, r0
	str r0, [r10]
	ldr r0, [r6, #0]
	mla r1, r0, r4, r5
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #0x1f
	sub r0, r0, #0x64
	str r1, [r6]
	mov r0, r0, lsl #0xc
	str r0, [r10, #4]
	ldr r1, [sp, #0x74]
	ldr r0, [r8, #0x80]
	add r0, r1, r0
	str r0, [r10, #8]
	ldr r0, [r6, #0]
	mla r1, r0, r4, r5
	mov r0, r1, lsr #0x10
	str r1, [r6]
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	tst r0, #1
	ldrh r3, [r9, #0x9e]
	ldreq r0, [sp, #0x54]
	movne r1, #0x19000
	addeq r1, r0, #0x17000
	ldr r0, [sp, #0x38]
	sub r3, r3, #0x8000
	mov r3, r3, lsl #0x10
	add r0, r0, r1
	mov r3, r3, lsr #0x10
	str r3, [sp]
	ldr r1, [sp, #0x58]
	mov r3, r11
	bl AkMath__Func_2002C98
	ldr r0, [sp, #0x38]
	ldr r2, [sp, #0x78]
	add r0, r0, #0x64000
	ldr r1, [r8, #0x78]
	str r0, [sp, #0x38]
	add r0, r2, r1
	str r0, [r10, #0xd8]
	ldr r0, [r6, #0]
	mla r1, r0, r4, r5
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #0x1f
	sub r0, r0, #0x5a
	str r1, [r6]
	mov r0, r0, lsl #0xc
	str r0, [r10, #0xdc]
	ldr r1, [sp, #0x74]
	ldr r0, [r8, #0x80]
	add r0, r1, r0
	str r0, [r10, #0xe0]
_021739CC:
	ldr r0, [sp, #0x1c]
	add r10, r10, #0xc
	add r1, r0, #1
	ldr r0, [sp, #0x10]
	str r1, [sp, #0x1c]
	cmp r1, r0
	blt _0217388C
_021739E8:
	ldr r0, [sp, #0x1c]
	cmp r0, #3
	bge _02173A24
	mov r2, r0
	ldr r0, [sp, #0x30]
	mov r1, #0xc
	mla r1, r2, r1, r0
_02173A04:
	mov r0, #0
	str r0, [r1, #4]
	ldr r0, [sp, #0x1c]
	add r1, r1, #0xc
	add r0, r0, #1
	str r0, [sp, #0x1c]
	cmp r0, #3
	blt _02173A04
_02173A24:
	ldr r0, [sp, #0xc]
	cmp r0, #0
	ldr r0, [sp, #0x50]
	str r0, [sp, #0x18]
	mov r0, #0
	str r0, [sp, #0x20]
	ble _02173BA0
	ldr r10, [sp, #0x30]
_02173A44:
	ldr r0, [r6, #0]
	mla r1, r0, r4, r5
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	tst r0, #2
	str r1, [r6]
	movne r0, #0
	strne r0, [r10, #0x28]
	bne _02173B84
	ldrh r2, [r9, #0x9e]
	ldr r0, [sp, #0x18]
	mov r1, #0x30000
	sub r2, r2, #0x8000
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	str r2, [sp]
	mov r2, r7
	mov r3, r11
	bl AkMath__Func_2002C98
	ldr r1, [sp, #0x78]
	ldr r0, [r8, #0x78]
	mov r2, r7
	add r0, r1, r0
	str r0, [r10, #0x24]
	ldr r0, [r6, #0]
	mla r1, r0, r4, r5
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #0x1f
	sub r0, r0, #0x64
	str r1, [r6]
	mov r0, r0, lsl #0xc
	str r0, [r10, #0x28]
	ldr r1, [sp, #0x74]
	ldr r0, [r8, #0x80]
	add r0, r1, r0
	str r0, [r10, #0x2c]
	ldr r0, [r6, #0]
	mla r1, r0, r4, r5
	str r1, [r6]
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	ldrh r3, [r9, #0x9e]
	mov r0, r0, lsr #0x10
	tst r0, #1
	sub r3, r3, #0x8000
	mov r3, r3, lsl #0x10
	mov r3, r3, lsr #0x10
	str r3, [sp]
	ldreq r0, [sp, #0x54]
	movne r1, #0x19000
	addeq r1, r0, #0x17000
	ldr r0, [sp, #0x18]
	mov r3, r11
	add r0, r0, r1
	mov r1, #0x38000
	bl AkMath__Func_2002C98
	ldr r0, [sp, #0x18]
	ldr r2, [sp, #0x78]
	add r0, r0, #0x64000
	ldr r1, [r8, #0x78]
	str r0, [sp, #0x18]
	add r0, r2, r1
	str r0, [r10, #0xfc]
	ldr r0, [r6, #0]
	mla r1, r0, r4, r5
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #0x1f
	sub r0, r0, #0x5a
	str r1, [r6]
	mov r0, r0, lsl #0xc
	str r0, [r10, #0x100]
	ldr r1, [sp, #0x74]
	ldr r0, [r8, #0x80]
	add r0, r1, r0
	str r0, [r10, #0x104]
_02173B84:
	ldr r0, [sp, #0x20]
	add r10, r10, #0xc
	add r1, r0, #1
	ldr r0, [sp, #0xc]
	str r1, [sp, #0x20]
	cmp r1, r0
	blt _02173A44
_02173BA0:
	ldr r0, [sp, #0x20]
	cmp r0, #3
	bge _02173BDC
	mov r2, r0
	ldr r0, [sp, #0x30]
	mov r1, #0xc
	mla r1, r2, r1, r0
_02173BBC:
	mov r0, #0
	str r0, [r1, #0x28]
	ldr r0, [sp, #0x20]
	add r1, r1, #0xc
	add r0, r0, #1
	str r0, [sp, #0x20]
	cmp r0, #3
	blt _02173BBC
_02173BDC:
	ldr r0, [sp, #0x4c]
	ldrh r0, [r0, #0]
	orr r1, r0, #0xc
	ldr r0, [sp, #0x4c]
	strh r1, [r0]
	b _02173E24
_02173BF4:
	ldr r0, [sp, #0x14]
	cmp r0, #0
	ldr r0, [sp, #0x5c]
	str r0, [sp, #0x28]
	mov r0, #0
	str r0, [sp, #0x24]
	ble _02173DD4
	ldr r10, [sp, #0x30]
_02173C14:
	ldr r0, [r6, #0]
	mla r1, r0, r4, r5
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	tst r0, #2
	str r1, [r6]
	movne r0, #0
	strne r0, [r10, #4]
	bne _02173DB8
	ldr r0, [sp, #0x28]
	ldr r1, =0x000EF153
	str r0, [sp]
	mov r0, #0
	mov r2, r7
	mov r3, r11
	bl AkMath__Func_2002C98
	ldr r1, [sp, #0x78]
	ldr r0, [sp, #0x6c]
	mov r2, r7
	add r0, r1, r0
	str r0, [sp, #0x78]
	ldrh r0, [r9, #0x9e]
	mov r3, r11
	sub r0, r0, #0x8000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [sp]
	ldr r0, [sp, #0x74]
	ldr r1, [sp, #0x78]
	bl AkMath__Func_2002C98
	ldr r1, [sp, #0x78]
	ldr r0, [r8, #0x78]
	mov r2, r7
	add r0, r1, r0
	str r0, [r10]
	ldr r0, [r6, #0]
	mov r3, r11
	mla r1, r0, r4, r5
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #0x1f
	sub r0, r0, #0x64
	str r1, [r6]
	mov r0, r0, lsl #0xc
	str r0, [r10, #4]
	ldr r1, [sp, #0x74]
	ldr r0, [r8, #0x80]
	add r0, r1, r0
	str r0, [r10, #8]
	ldr r0, [r6, #0]
	mla r1, r0, r4, r5
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r6]
	tst r0, #1
	ldrne r1, [sp, #0x48]
	ldr r0, [sp, #0x28]
	ldreq r1, =0xFFFFFAAB
	add r0, r0, r1
	ldr r1, =0x000EF153
	str r0, [sp]
	mov r0, #0
	add r1, r1, #0x8000
	bl AkMath__Func_2002C98
	ldr r1, [sp, #0x78]
	ldr r0, [sp, #0x70]
	mov r2, r7
	add r0, r1, r0
	str r0, [sp, #0x78]
	ldrh r0, [r9, #0x9e]
	mov r3, r11
	sub r0, r0, #0x8000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [sp]
	ldr r0, [sp, #0x74]
	ldr r1, [sp, #0x78]
	bl AkMath__Func_2002C98
	ldr r0, [sp, #0x28]
	ldr r2, [sp, #0x78]
	ldr r1, [r8, #0x78]
	add r0, r0, #0x55
	add r0, r0, #0x1500
	add r1, r2, r1
	mov r0, r0, lsl #0x10
	str r1, [r10, #0xd8]
	mov r0, r0, lsr #0x10
	str r0, [sp, #0x28]
	ldr r0, [r6, #0]
	mla r1, r0, r4, r5
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #0x1f
	sub r0, r0, #0x5a
	str r1, [r6]
	mov r0, r0, lsl #0xc
	str r0, [r10, #0xdc]
	ldr r1, [sp, #0x74]
	ldr r0, [r8, #0x80]
	add r0, r1, r0
	str r0, [r10, #0xe0]
_02173DB8:
	ldr r0, [sp, #0x24]
	add r10, r10, #0xc
	add r1, r0, #1
	ldr r0, [sp, #0x14]
	str r1, [sp, #0x24]
	cmp r1, r0
	blt _02173C14
_02173DD4:
	ldr r0, [sp, #0x24]
	cmp r0, #3
	bge _02173E10
	mov r2, r0
	ldr r0, [sp, #0x30]
	mov r1, #0xc
	mla r1, r2, r1, r0
_02173DF0:
	mov r0, #0
	str r0, [r1, #4]
	ldr r0, [sp, #0x24]
	add r1, r1, #0xc
	add r0, r0, #1
	str r0, [sp, #0x24]
	cmp r0, #3
	blt _02173DF0
_02173E10:
	ldr r0, [sp, #0x4c]
	ldrh r0, [r0, #0]
	orr r1, r0, #0x10
	ldr r0, [sp, #0x4c]
	strh r1, [r0]
_02173E24:
	ldr r0, [sp, #0x30]
	add r0, r0, #0x48
	str r0, [sp, #0x30]
	ldr r0, [sp, #0x40]
	add r0, r0, #1
	str r0, [sp, #0x40]
	cmp r0, #3
	blt _02173608
_02173E44:
	ldr r0, [sp, #0x44]
	add r8, r8, #0xc
	add r0, r0, #1
	str r0, [sp, #0x44]
	cmp r0, #3
	ldr r0, [sp, #0x34]
	add r9, r9, #6
	add r0, r0, #0x1b4
	str r0, [sp, #0x34]
	blt _02173390
	add sp, sp, #0x88
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}