#include <stage/boss/bossF.h>
#include <stage/boss/bossPlayerHelpers.h>
#include <stage/boss/bossFX.h>
#include <stage/core/titleCard.h>
#include <stage/core/hud.h>
#include <stage/player/player.h>
#include <game/stage/gameSystem.h>
#include <game/stage/bossArena.h>
#include <game/stage/mapSys.h>
#include <game/stage/mapFarSys.h>
#include <game/stage/stageAssets.h>
#include <game/audio/spatialAudio.h>
#include <game/graphics/background.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/pixelsQueue.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/screenShake.h>
#include <game/object/obj.h>
#include <game/object/objectManager.h>
#include <game/object/objDraw.h>
#include <game/object/objData.h>
#include <game/object/objTblWork.h>
#include <game/game/gameState.h>
#include <game/math/mtMath.h>
#include <game/math/vecMath.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSSF_STAGE_HEALTH         1024
#define BOSSF_MODEL_SCALE          0x34CC // size of every model of the fight (3.3)
#define BOSSF_PHASE_COUNT          4
#define BOSSF_BGM_VOLUME_MAX       0x7F000
#define BOSSF_BGM_VOLUME_STEP      0x800
#define BOSSF_BGM_TRACKS_A         0x4000 // the tracks that get louder
#define BOSSF_BGM_TRACKS_B         0x8220 // and the ones that get quieter
#define BOSSF_ACTION_DELAY         60
#define BOSSF_SHOT_TIMER           240
#define BOSSF_CANNON_DELAY         180
#define BOSSF_ARENA_LEFT           0x8E000
#define BOSSF_ARENA_WIDTH          0x1D4000
#define BOSSF_ARENA_CENTER         0x178000
#define BOSSF_CAMERA_Z             0x12C000
#define BOSSF_CAMERA_SMOOTH        0xCC // part of what is left, each frame
#define BOSSF_CAMERA_SWAY_SPEED    0x1800
#define BOSSF_SHIPLIGHT_ID         2 // model of the ship's lights in the archive of the other parts

enum BossFAction_
{
    BOSSF_ACTION_NONE  = 0,
    BOSSF_ACTION_SHOTS = 1,
    BOSSF_ACTION_REST_UNLIT = 7, // the robot backs away
    BOSSF_ACTION_REST_LIT   = 8, // it comes back
    BOSSF_ACTION_COUNT = 7,      // actions from here on are not remembered
};

// --------------------
// VARIABLES
// --------------------

#ifdef NON_MATCHING
Task *BossFStage__Singleton;
#else
extern Task *BossFStage__Singleton;
#endif
extern NNSSndHandle gBGMHandle;

#ifdef NON_MATCHING
const u16 BossF__sHeadDamage[DIFFICULTY_COUNT] = { 129, 103 };
const u16 BossF__sCannonDamage[DIFFICULTY_COUNT] = { 513, 342 };
const u16 BossF__sBodyDamage[DIFFICULTY_COUNT] = { 52, 33 };
const u16 BossF__sArmDamage[DIFFICULTY_COUNT] = { 513, 342 };
const u16 BossF__sFollowUpActions[4] = { 4, 6, 5, 5 };
const u16 BossF__sFirstActions[4] = { 1, 1, 1, 4 };
const s16 BossF__sPhaseHealthMission[BOSSF_PHASE_COUNT] = { 1126, 1126, 972, 716 };
const s16 BossF__sPhaseHealth[BOSSF_PHASE_COUNT] = { 972, 563, 256, -100 };
const u16 BossF__sActionsA[16] = { 1, 1, 1, 1, 1, 1, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6 };
const u16 BossF__sActionsB[16] = { 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 6, 6, 6 };
OBS_MOVE_TBL BossF__sCameraMove0[4] = {
    { { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0) }, { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(-0.21875), FLOAT_TO_FX32(0.0) }, 8, 0 },
    { { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(-1.75), FLOAT_TO_FX32(0.0) }, { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0) }, 100, 0 },
    { { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(-1.75), FLOAT_TO_FX32(0.0) }, { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.21875), FLOAT_TO_FX32(0.0) }, 8, 0 },
    { { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0) }, { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0) }, 0, 0 },
};
OBS_MOVE_TBL BossF__sCameraMove1[4] = {
    { { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0) }, { FLOAT_TO_FX32(0.0), -704, FLOAT_TO_FX32(-0.03125) }, 8, 0 },
    { { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(-1.375), FLOAT_TO_FX32(-0.25) }, { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0) }, 100, 0 },
    {
        { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(-1.375), FLOAT_TO_FX32(-0.25) },
        { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.171875), FLOAT_TO_FX32(0.03125) }, 8, 0,
    },
    { { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0) }, { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0) }, 0, 0 },
};
OBS_MOVE_TBL BossF__sCameraMove2[4] = {
    { { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0) }, { FLOAT_TO_FX32(0.375), -320, FLOAT_TO_FX32(0.0) }, 8, 0 },
    { { FLOAT_TO_FX32(3.0), FLOAT_TO_FX32(-0.625), FLOAT_TO_FX32(0.0) }, { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0) }, 150, 0 },
    {
        { FLOAT_TO_FX32(3.0), FLOAT_TO_FX32(-0.625), FLOAT_TO_FX32(0.0) },
        { FLOAT_TO_FX32(-0.375), FLOAT_TO_FX32(0.078125), FLOAT_TO_FX32(0.0) }, 8, 0,
    },
    { { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0) }, { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0) }, 0, 0 },
};
OBS_MOVE_TBL BossF__sCameraMove3[4] = {
    { { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0) }, { FLOAT_TO_FX32(0.46875), -448, FLOAT_TO_FX32(-0.25) }, 8, 0 },
    { { FLOAT_TO_FX32(3.75), FLOAT_TO_FX32(-0.875), FLOAT_TO_FX32(-2.0) }, { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0) }, 150, 0 },
    {
        { FLOAT_TO_FX32(3.75), FLOAT_TO_FX32(-0.875), FLOAT_TO_FX32(-2.0) },
        { FLOAT_TO_FX32(-0.46875), FLOAT_TO_FX32(0.109375), FLOAT_TO_FX32(0.25) }, 8, 0,
    },
    { { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0) }, { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0) }, 0, 0 },
};
const char *BossF__sBodyPaletteNames[] = { "z8_arm_a_pl", "z8_dai_pl", "z8_gun_pl", "z8_h_dai_pl", "z8_head_pl", "z8_side_a_pl", "z8_top_pl", "z8_week_pl" };
const char *BossF__sArmPaletteNames[] = { "z8_arm_b_pl", "z8_arm_b2_pl", "z8_hand_pl", NULL, NULL, NULL, NULL, NULL };
const char *BossF__sCannonPaletteNames[] = { "z8_gun_pl", "z8_h_dai_pl", NULL, NULL, NULL, NULL, NULL, NULL };
#else
extern const u16 BossF__sHeadDamage[DIFFICULTY_COUNT];
extern const u16 BossF__sCannonDamage[DIFFICULTY_COUNT];
extern const u16 BossF__sBodyDamage[DIFFICULTY_COUNT];
extern const u16 BossF__sArmDamage[DIFFICULTY_COUNT];
extern const u16 BossF__sFollowUpActions[4];
extern const u16 BossF__sFirstActions[4];
extern const s16 BossF__sPhaseHealthMission[BOSSF_PHASE_COUNT];
extern const s16 BossF__sPhaseHealth[BOSSF_PHASE_COUNT];
extern const u16 BossF__sActionsA[16];
extern const u16 BossF__sActionsB[16];
extern OBS_MOVE_TBL BossF__sCameraMove0[4];
extern OBS_MOVE_TBL BossF__sCameraMove1[4];
extern OBS_MOVE_TBL BossF__sCameraMove2[4];
extern OBS_MOVE_TBL BossF__sCameraMove3[4];
extern const char *BossF__sBodyPaletteNames[];
extern const char *BossF__sArmPaletteNames[];
extern const char *BossF__sCannonPaletteNames[];
#endif

// --------------------
// FUNCTIONS
// --------------------

// the whole fight: the ship's stage, the robot, the ship's cannons and lights
NONMATCH_FUNC BossFStage *BossFStage__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    UNUSED(type);

    Task *task              = CreateStageTask(BossFStage__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x14F6, TASK_GROUP(2), BossFStage);
    BossFStage__Singleton = task;

    BossFStage *work = TaskGetWork(task, BossFStage);
    TaskInitWork8(work);
    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

    SetTaskState(&work->gameWork.objWork, BossFStage__State_Init);
    work->gameWork.objWork.flag |= 0x12;
    work->gameWork.objWork.displayFlag |= 0x2180;
    work->gameWork.objWork.moveFlag |= 0x2100;
    work->health            = BOSSF_STAGE_HEALTH;
    work->boundsLeft        = 0;
    work->boundsRight       = -0xB4000;
    work->boundsRightTarget = -0xB4000;
    work->boundsSpeed       = BOSSF_CAMERA_SMOOTH;
    work->amplitudeY1       = -0xC8000;
    work->amplitudeY2       = 0;
    work->bgmVolume         = 0x4000;
    work->phase             = BossFStage__GetPhase();
    BossFStage__SetCameraDistance(0);
    BossFStage__SetCameraHeight(0);
    BossFStage__GetBackground(&work->assets);
    BossHelpers__InitLights(&work->lights);
    work->stageState  = BossFStage__StageState_Init;
    work->stageWorker = BossFStage__CreateStageWorker();

    for (u16 i = 0; i < BOSSF_SHIPLIGHT_COUNT; i++)
    {
        BossFStage__CreateShipLight(work, i);
    }

    BossHelpers__Model__InitSystem();
    work->boss          = SpawnStageObject(0x139, (fx32)work, y, GameObjectTask);
    work->shipCannon[0] = SpawnStageObject(0x13C, (fx32)work, 0, GameObjectTask);
    work->shipCannon[1] = SpawnStageObjectEx(0x13C, (fx32)work, 0, GameObjectTask, 0, 1, 0, 0, 0, 0);
    BossFStage__CreateBarrier();
    BossFStage__InitBarrierAssets();

    SetSpatialAudioDropoffRate(0x1F4000);
    SetSpatialAudioDistanceThreshold(0x12C000);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x14
	ldr r3, =0x000014F6
	mov r7, r0
	str r3, [sp]
	mov r0, #2
	mov r6, r1
	mov r5, r2
	mov r2, #0
	str r0, [sp, #4]
	ldr r4, =0x00000598
	ldr r0, =StageTask_Main
	ldr r1, =BossFStage__Destructor
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	ldr r1, =BossFStage__Singleton
	str r0, [r1]
	bl GetTaskWork_
	mov r2, r4
	mov r4, r0
	mov r1, #0
	bl MI_CpuFill8
	mov r1, r7
	mov r2, r6
	mov r0, r4
	mov r3, r5
	bl GameObject__InitFromObject
	ldr r0, =BossFStage__State_Init
	mov r3, #0x400
	str r0, [r4, #0xf4]
	ldr r1, [r4, #0x18]
	add r0, r4, #0x300
	orr r1, r1, #0x12
	str r1, [r4, #0x18]
	ldr r1, [r4, #0x20]
	mov r2, #0
	orr r1, r1, #0x2180
	str r1, [r4, #0x20]
	ldr r6, [r4, #0x1c]
	sub r1, r2, #0xb4000
	orr r6, r6, #0x2100
	str r6, [r4, #0x1c]
	strh r3, [r0, #0x7c]
	str r2, [r4, #0x504]
	str r1, [r4, #0x508]
	str r1, [r4, #0x50c]
	mov r0, #0xcc
	str r0, [r4, #0x510]
	sub r0, r2, #0xc8000
	str r0, [r4, #0x514]
	str r2, [r4, #0x518]
	mov r0, #0x4000
	str r0, [r4, #0x594]
	bl BossFStage__GetPhase
	add r1, r4, #0x500
	strh r0, [r1, #0x36]
	mov r0, #0
	bl BossFStage__SetCameraDistance
	mov r0, #0
	bl BossFStage__SetCameraHeight
	add r0, r4, #0x364
	bl BossFStage__GetBackground
	add r0, r4, #0x550
	bl BossHelpers__InitLights
	ldr r1, =BossFStage__StageState_Init
	mov r0, r4
	str r1, [r4, #0x378]
	bl BossFStage__CreateStageWorker
	str r0, [r4, #0x368]
	mov r6, #0
_02167CAC:
	mov r0, r4
	mov r1, r6
	bl BossFStage__CreateShipLight
	add r0, r6, #1
	mov r0, r0, lsl #0x10
	mov r6, r0, lsr #0x10
	cmp r6, #5
	blo _02167CAC
	bl BossHelpers__Model__InitSystem
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	str r3, [sp, #0xc]
	ldr r0, =0x00000139
	mov r1, r4
	mov r2, r5
	str r3, [sp, #0x10]
	bl GameObject__SpawnObject
	str r0, [r4, #0x36c]
	mov r2, #0
	str r2, [sp]
	str r2, [sp, #4]
	str r2, [sp, #8]
	str r2, [sp, #0xc]
	mov r1, r4
	mov r3, r2
	str r2, [sp, #0x10]
	mov r0, #0x13c
	bl GameObject__SpawnObject
	str r0, [r4, #0x370]
	mov r0, #1
	str r0, [sp]
	mov r2, #0
	str r2, [sp, #4]
	str r2, [sp, #8]
	str r2, [sp, #0xc]
	str r2, [sp, #0x10]
	mov r0, #0x13c
	mov r1, r4
	mov r3, r2
	bl GameObject__SpawnObject
	str r0, [r4, #0x374]
	bl BossFStage__CreateBarrier
	bl BossFStage__InitBarrierAssets
	mov r0, #0x1f4000
	bl SetSpatialAudioDropoffRate
	mov r0, #0x12c000
	bl SetSpatialAudioDistanceThreshold
	mov r0, r4
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// the robot, x is the stage
NONMATCH_FUNC BossF *BossF__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    UNUSED(type);

    Task *task = CreateStageTask(BossF__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x14FF, TASK_GROUP(2), BossF);

    StageTask *work = TaskGetWork(task, StageTask);
    BossF *boss     = TaskGetWork(task, BossF);
    TaskInitWork8(boss);

    BossFWorker *worker = StageTask__AllocateWorker(work, sizeof(BossFWorker));

    ObjAction3dNNModelLoad(work, NULL, "bossF_body.nsbmd", 0, &gBossAssetFileList[0], NULL);
    work->obj_3d->ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
    work->obj_3d->ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
    ObjAction3dNNMotionLoad(work, NULL, "bossF_body.nsbca", NULL, gGameArchiveStage);
    StageTask__SetAnimation(work, 1);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    work->obj_3d->ani.ratioMultiplier = 0x200;
    work->obj_3d->ani.work.scale.x    = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.y    = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.z    = BOSSF_MODEL_SCALE;

    GameObject__InitFromObject(&boss->gameWork, mapObject, x, y);
    SetTaskInFunc(work, BossF__In);
    work->flag |= 0x10;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;
    worker->lastVulcanAttack = 2;
    StageTask__SetParent(work, (StageTask *)x, 0);
    work->position.x = 0x178000;
    work->position.y = 0x794000;
    work->position.z = -0x140000;

    NNS_G3dRenderObjSetCallBack(&work->obj_3d->ani.renderObj, BossHelpers__Model__RenderCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_C);
    BossHelpers__Model__Init(work->obj_3d->ani.renderObj.resMdl, "weak", 0x1E, NULL, NULL);
    BossHelpers__Model__Init(work->obj_3d->ani.renderObj.resMdl, "head", 0x1D, NULL, NULL);
    BossHelpers__Model__Init(work->obj_3d->ani.renderObj.resMdl, "arm_l", 0x1C, NULL, NULL);
    BossHelpers__Model__Init(work->obj_3d->ani.renderObj.resMdl, "arm_r", 0x1B, NULL, NULL);
    BossHelpers__Model__Init(work->obj_3d->ani.renderObj.resMdl, "cannon_l", 0x1A, NULL, NULL);
    BossHelpers__Model__Init(work->obj_3d->ani.renderObj.resMdl, "cannon_r", 0x19, NULL, NULL);
    BossHelpers__Model__Init(work->obj_3d->ani.renderObj.resMdl, "balkan_l", 0x18, BossF__RenderCallback_BalkanL, work);
    BossHelpers__Model__Init(work->obj_3d->ani.renderObj.resMdl, "balkan_r", 0x17, BossF__RenderCallback_BalkanR, work);
    BossHelpers__Model__Init(work->obj_3d->ani.renderObj.resMdl, "body", 0x14, NULL, NULL);

    worker->arms[0]    = SpawnStageObject(0x13A, (fx32)work, 0, GameObjectTask);
    worker->arms[1]    = SpawnStageObjectEx(0x13A, (fx32)work, 0, GameObjectTask, 0, 1, 0, 0, 0, 0);
    worker->cannons[0] = SpawnStageObject(0x13B, (fx32)work, 0, GameObjectTask);
    worker->cannons[1] = SpawnStageObjectEx(0x13B, (fx32)work, 0, GameObjectTask, 0, 1, 0, 0, 0, 0);
    SetTaskOutFunc(work, BossF__Draw);

    OBS_RECT_WORK *collider = &boss->gameWork.colliders[0];
    ObjRect__SetAttackStat(collider, 0, 0);
    ObjRect__SetDefenceStat(collider, 0, OBS_RECT_DEFPOWER_DEFAULT);
    ObjRect__SetBox3D(&collider->rect, -0xD, -0xF, -0x14, 0xD, 0xF, 0xF);
    collider->parent     = work;
    collider->groupFlags = 0x102;
    collider->flag |= 0x1000;
    ObjRect__SetOnDefend(collider, BossF__OnDefend_Head);

    NNSFndArchive arc;
    NNS_FndMountArchive(&arc, "exc", gGameArchiveStage);
    for (s32 i = 0; i < BOSSF_BODY_PALETTES; i++)
    {
        void *file         = NNS_FndGetArchiveFileByIndex(&arc, i + 0xC);
        u32 palette        = Asset3DSetup_GetPaletteFromName(NNS_G3dGetTex(gBossAssetFileList[0].fileData), BossF__sBodyPaletteNames[i]);
        InitPaletteAnimator(&worker->aniPalette[i], file, 0, ANIMATORBPA_FLAG_NONE, PALETTE_MODE_TEXTURE, VRAMKEY_TO_ADDR(palette));
    }
    BossHelpers__SetPaletteAnimations(worker->aniPalette, BOSSF_BODY_PALETTES, 0, FALSE);
    NNS_FndUnmountArchive(&arc);

    StageTask__InitSeqPlayer(work);
    BossF__Action_Idle((GameObjectTask *)work);

    return (BossF *)work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x7c
	ldr r3, =0x000014FF
	mov r9, r0
	mov r6, r1
	mov r5, r2
	mov r2, #0
	str r3, [sp]
	mov r4, #2
	str r4, [sp, #4]
	mov r4, #0x364
	ldr r0, =StageTask_Main
	ldr r1, =BossF__Destructor
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	mov r4, r0
	bl GetTaskWork_
	mov r7, r0
	mov r0, r4
	bl GetTaskWork_
	mov r1, #0
	mov r2, #0x364
	mov r4, r0
	bl MI_CpuFill8
	mov r0, r7
	mov r1, #0x36c
	bl StageTask__AllocateWorker
	mov r8, r0
	mov r1, #0
	ldr r0, =gBossAssetFileList
	ldr r2, =aBossfBodyNsbmd_0
	stmia sp, {r0, r1}
	mov r0, r7
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r1, #0
	ldr r0, [r7, #0x12c]
	mov r2, #4
	strb r2, [r0, #0xa]
	ldr r2, [r7, #0x12c]
	ldr r0, =gGameArchiveStage
	strb r1, [r2, #0xb]
	ldr r2, [r0, #0]
	mov r0, r7
	str r2, [sp]
	ldr r2, =aBossfBodyNsbca_0
	mov r3, r1
	bl ObjAction3dNNMotionLoad
	mov r0, r7
	mov r1, #1
	bl StageTask__SetAnimation
	ldr r0, [r7, #0x20]
	mov r3, r5
	orr r0, r0, #4
	str r0, [r7, #0x20]
	ldr r0, [r7, #0x12c]
	mov r5, #0x200
	add r0, r0, #0x100
	strh r5, [r0, #0x30]
	ldr r2, =0x000034CC
	ldr r5, [r7, #0x12c]
	mov r1, r9
	str r2, [r5, #0x18]
	str r2, [r5, #0x1c]
	str r2, [r5, #0x20]
	mov r0, r4
	mov r2, r6
	bl GameObject__InitFromObject
	ldr r0, =BossF__In
	str r0, [r7, #0xf8]
	ldr r1, [r7, #0x18]
	mov r0, r7
	orr r1, r1, #0x10
	str r1, [r7, #0x18]
	ldr r2, [r7, #0x20]
	mov r1, r6
	orr r2, r2, #0x180
	str r2, [r7, #0x20]
	ldr r2, [r7, #0x1c]
	add r3, r8, #0x100
	orr r2, r2, #0x2100
	str r2, [r7, #0x1c]
	mov r5, #2
	mov r2, #0
	strh r5, [r3, #0x8a]
	bl StageTask__SetParent
	mov r1, #0x178000
	ldr r0, =0x00794000
	str r1, [r7, #0x44]
	str r0, [r7, #0x48]
	sub r0, r1, #0x2b8000
	str r0, [r7, #0x4c]
	mov r0, #3
	str r0, [sp]
	ldr r0, [r7, #0x12c]
	ldr r1, =BossHelpers__Model__RenderCallback
	add r0, r0, #0x90
	mov r2, #0
	mov r3, #6
	bl NNS_G3dRenderObjSetCallBack
	mov r3, #0
	str r3, [sp]
	ldr r0, [r7, #0x12c]
	ldr r1, =aWeak_0
	ldr r0, [r0, #0x94]
	mov r2, #0x1e
	bl BossHelpers__Model__Init
	mov r3, #0
	str r3, [sp]
	ldr r0, [r7, #0x12c]
	ldr r1, =aHead_2
	ldr r0, [r0, #0x94]
	mov r2, #0x1d
	bl BossHelpers__Model__Init
	mov r3, #0
	str r3, [sp]
	ldr r0, [r7, #0x12c]
	ldr r1, =aArmL_0
	ldr r0, [r0, #0x94]
	mov r2, #0x1c
	bl BossHelpers__Model__Init
	mov r3, #0
	str r3, [sp]
	ldr r0, [r7, #0x12c]
	ldr r1, =aArmR_0
	ldr r0, [r0, #0x94]
	mov r2, #0x1b
	bl BossHelpers__Model__Init
	mov r3, #0
	str r3, [sp]
	ldr r0, [r7, #0x12c]
	ldr r1, =aCannonL_0
	ldr r0, [r0, #0x94]
	mov r2, #0x1a
	bl BossHelpers__Model__Init
	mov r3, #0
	str r3, [sp]
	ldr r0, [r7, #0x12c]
	ldr r1, =aCannonR_0
	ldr r0, [r0, #0x94]
	mov r2, #0x19
	bl BossHelpers__Model__Init
	str r7, [sp]
	ldr r0, [r7, #0x12c]
	ldr r1, =aBalkanL_0
	ldr r0, [r0, #0x94]
	ldr r3, =BossF__RenderCallback_BalkanL
	mov r2, #0x18
	bl BossHelpers__Model__Init
	str r7, [sp]
	ldr r0, [r7, #0x12c]
	ldr r1, =aBalkanR_0
	ldr r0, [r0, #0x94]
	ldr r3, =BossF__RenderCallback_BalkanR
	mov r2, #0x17
	bl BossHelpers__Model__Init
	mov r3, #0
	str r3, [sp]
	ldr r0, [r7, #0x12c]
	ldr r1, =aBody_0
	ldr r0, [r0, #0x94]
	mov r2, #0x14
	bl BossHelpers__Model__Init
	mov r2, #0
	str r2, [sp]
	str r2, [sp, #4]
	str r2, [sp, #8]
	str r2, [sp, #0xc]
	str r2, [sp, #0x10]
	ldr r0, =0x0000013A
	mov r1, r7
	mov r3, r2
	bl GameObject__SpawnObject
	str r0, [r8]
	mov r0, #1
	str r0, [sp]
	mov r2, #0
	str r2, [sp, #4]
	str r2, [sp, #8]
	str r2, [sp, #0xc]
	str r2, [sp, #0x10]
	ldr r0, =0x0000013A
	mov r1, r7
	mov r3, r2
	bl GameObject__SpawnObject
	str r0, [r8, #4]
	mov r2, #0
	str r2, [sp]
	str r2, [sp, #4]
	str r2, [sp, #8]
	str r2, [sp, #0xc]
	str r2, [sp, #0x10]
	ldr r0, =0x0000013B
	mov r1, r7
	mov r3, r2
	bl GameObject__SpawnObject
	str r0, [r8, #8]
	mov r0, #1
	str r0, [sp]
	rsb r0, r0, #0x13c
	mov r2, #0
	str r2, [sp, #4]
	str r2, [sp, #8]
	str r2, [sp, #0xc]
	str r2, [sp, #0x10]
	mov r1, r7
	mov r3, r2
	bl GameObject__SpawnObject
	mov r1, #0
	add r4, r4, #0x218
	str r0, [r8, #0xc]
	ldr r3, =BossF__Draw
	mov r0, r4
	mov r2, r1
	str r3, [r7, #0xfc]
	bl ObjRect__SetAttackStat
	mov r0, r4
	mov r1, #0
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	mov r3, #0xf
	mov r0, #0xd
	stmia sp, {r0, r3}
	mov r0, r4
	str r3, [sp, #8]
	sub r1, r3, #0x1c
	sub r2, r3, #0x1e
	sub r3, r3, #0x23
	bl ObjRect__SetBox3D
	ldr r0, =0x00000102
	str r7, [r4, #0x1c]
	strh r0, [r4, #0x34]
	ldr r2, [r4, #0x18]
	ldr r1, =BossF__OnDefend_Head
	orr r2, r2, #0x1000
	str r2, [r4, #0x18]
	str r1, [r4, #0x24]
	ldr r2, =gGameArchiveStage
	ldr r1, =aExc_3
	ldr r2, [r2, #0]
	add r0, sp, #0x14
	bl NNS_FndMountArchive
	ldr r5, =BossF__sBodyPaletteNames
	ldr r11, =gBossAssetFileList
	mov r9, #0
	add r10, r8, #0x2c
	mov r4, #5
_0216817C:
	add r0, sp, #0x14
	add r1, r9, #0xc
	bl NNS_FndGetArchiveFileByIndex
	mov r6, r0
	ldr r0, [r11, #0]
	bl NNS_G3dGetTex
	ldr r1, [r5, r9, lsl #2]
	bl Asset3DSetup_GetPaletteFromName
	str r4, [sp]
	mov r2, #0
	str r0, [sp, #4]
	mov r1, r6
	mov r0, r10
	mov r3, r2
	bl InitPaletteAnimator
	add r9, r9, #1
	add r10, r10, #0x20
	cmp r9, #8
	blt _0216817C
	mov r2, #0
	mov r3, r2
	add r0, r8, #0x2c
	mov r1, #8
	bl BossHelpers__SetPaletteAnimations
	add r0, sp, #0x14
	bl NNS_FndUnmountArchive
	mov r0, r7
	bl StageTask__InitSeqPlayer
	mov r0, r7
	bl BossF__Action_Idle
	mov r0, r7
	add sp, sp, #0x7c
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// one of the robot's arms, x is the body
NONMATCH_FUNC GameObjectTask *BossFArm__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    UNUSED(type);

    Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), GameObjectTask);

    StageTask *work      = TaskGetWork(task, StageTask);
    GameObjectTask *arm  = TaskGetWork(task, GameObjectTask);
    TaskInitWork8(arm);

    BossFArmWorker *worker = StageTask__AllocateWorker(work, sizeof(BossFArmWorker));

    if (mapObject->left == 0)
    {
        ObjAction3dNNModelLoad(work, NULL, "bossF_arm_l.nsbmd", 0, &gBossAssetFileList[1], NULL);
        ObjAction3dNNMotionLoad(work, NULL, "bossF_arm_l.nsbca", NULL, gGameArchiveStage);
        worker->matrixID = 0x16;
    }
    else
    {
        ObjAction3dNNModelLoad(work, NULL, "bossF_arm_r.nsbmd", 0, &gBossAssetFileList[2], NULL);
        ObjAction3dNNMotionLoad(work, NULL, "bossF_arm_r.nsbca", NULL, gGameArchiveStage);
        worker->matrixID = 0x15;
    }
    work->obj_3d->ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
    work->obj_3d->ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
    AnimatorMDL__SetAnimation(&work->obj_3d->ani, B3D_ANIM_JOINT_ANIM, work->obj_3d->resources[B3D_RESOURCE_JOINT_ANIM], 0, NULL);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    StageTask__SetParent(work, (StageTask *)x, 0);

    work->obj_3d->ani.work.scale.x = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.y = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.z = BOSSF_MODEL_SCALE;

    GameObject__InitFromObject(arm, mapObject, 0, 0);
    SetTaskInFunc(work, BossFArm__In_Default);
    work->userFlag |= 2;
    work->flag |= 0x10;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;
    SetTaskOutFunc(work, BossFArm__Draw);

    NNS_G3dRenderObjSetCallBack(&work->obj_3d->ani.renderObj, BossFArm__RenderCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_C);

    if (mapObject->left == 0)
        worker->jointID = NNS_G3dGetResDictIdxByName(&work->obj_3d->ani.renderObj.resMdl->nodeInfo.dict, (const NNSG3dResName *)"wrist_l");
    else
        worker->jointID = NNS_G3dGetResDictIdxByName(&work->obj_3d->ani.renderObj.resMdl->nodeInfo.dict, (const NNSG3dResName *)"wrist_r");

    OBS_RECT_WORK *collider = &arm->colliders[1];
    ObjRect__SetAttackStat(collider, 2, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetDefenceStat(collider, 1, OBS_RECT_DEFPOWER_DEFAULT);
    ObjRect__SetBox3D(&collider->rect, -0x28, -0x3C, -0x1E, 0x28, 0x28, 0x1E);
    collider->parent     = work;
    collider->groupFlags = 0x102;
    collider->flag |= 0x1020;
    ObjRect__SetOnDefend(collider, BossFArm__OnDefend);
    collider->flag &= ~4;

    OBS_RECT_WORK *attack = &arm->colliders[0];
    ObjRect__SetAttackStat(attack, 1, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetDefenceStat(attack, 0xFFFF, OBS_RECT_DEFPOWER_DEFAULT);
    ObjRect__SetBox3D(&attack->rect, -0x28, -0x3C, -0x1E, 0x28, 0x28, 0x1E);
    attack->parent     = work;
    attack->groupFlags = 0x201;
    attack->flag |= 0x1000;
    ObjRect__SetOnAttack(attack, BossFArm__OnHit);
    attack->flag &= ~4;

    s32 assetID = 1;
    if (mapObject->left != 0)
        assetID = 2;

    NNSFndArchive arc;
    NNS_FndMountArchive(&arc, "exc", gGameArchiveStage);
    for (s32 i = 0; i < BOSSF_ARM_PALETTES; i++)
    {
        PaletteAnimator *animator = &worker->aniPalette[i];
        void *file                = NNS_FndGetArchiveFileByIndex(&arc, i + 0x14);
        u32 palette               = Asset3DSetup_GetPaletteFromName(NNS_G3dGetTex(gBossAssetFileList[assetID].fileData), BossF__sArmPaletteNames[i]);
        InitPaletteAnimator(animator, file, 0, ANIMATORBPA_FLAG_NONE, PALETTE_MODE_TEXTURE, VRAMKEY_TO_ADDR(palette));
    }
    BossHelpers__SetPaletteAnimations(worker->aniPalette, BOSSF_ARM_PALETTES, 0, FALSE);
    NNS_FndUnmountArchive(&arc);

    StageTask__InitSeqPlayer(work);
    BossFArm__Action_Attached((GameObjectTask *)work);

    return (GameObjectTask *)work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x74
	mov r3, #0x1500
	mov r8, r0
	mov r5, r1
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
	bl GetTaskWork_
	mov r6, r0
	mov r0, r4
	bl GetTaskWork_
	mov r1, #0
	mov r2, #0x364
	mov r4, r0
	bl MI_CpuFill8
	mov r0, r6
	mov r1, #0x9c
	bl StageTask__AllocateWorker
	mov r7, r0
	ldrsb r0, [r8, #6]
	mov r1, #0
	cmp r0, #0
	bne _02168338
	ldr r0, =gBossAssetFileList+0x00000008
	ldr r2, =aBossfArmLNsbmd_0
	str r0, [sp]
	mov r0, r6
	mov r3, r1
	str r1, [sp, #4]
	bl ObjAction3dNNModelLoad
	ldr r0, =gGameArchiveStage
	mov r1, #0
	ldr r9, [r0, #0]
	ldr r2, =aBossfArmLNsbca_0
	mov r0, r6
	mov r3, r1
	str r9, [sp]
	bl ObjAction3dNNMotionLoad
	mov r0, #0x16
	b _02168378
_02168338:
	ldr r0, =gBossAssetFileList+0x00000010
	ldr r2, =aBossfArmRNsbmd_0
	str r0, [sp]
	mov r0, r6
	mov r3, r1
	str r1, [sp, #4]
	bl ObjAction3dNNModelLoad
	ldr r0, =gGameArchiveStage
	mov r1, #0
	ldr r9, [r0, #0]
	ldr r2, =aBossfArmRNsbca_0
	mov r0, r6
	mov r3, r1
	str r9, [sp]
	bl ObjAction3dNNMotionLoad
	mov r0, #0x15
_02168378:
	strh r0, [r7, #4]
	ldr r0, [r6, #0x12c]
	mov r1, #4
	strb r1, [r0, #0xa]
	mov r1, #0
	ldr r0, [r6, #0x12c]
	mov r3, r1
	strb r1, [r0, #0xb]
	str r1, [sp]
	ldr r0, [r6, #0x12c]
	ldr r2, [r0, #0x148]
	bl AnimatorMDL__SetAnimation
	ldr r1, [r6, #0x20]
	mov r0, r6
	orr r2, r1, #4
	str r2, [r6, #0x20]
	mov r1, r5
	mov r2, #0
	bl StageTask__SetParent
	ldr r3, [r6, #0x12c]
	ldr r1, =0x000034CC
	mov r2, #0
	str r1, [r3, #0x18]
	str r1, [r3, #0x1c]
	str r1, [r3, #0x20]
	mov r0, r4
	mov r1, r8
	mov r3, r2
	bl GameObject__InitFromObject
	ldr r0, =BossFArm__In_Default
	ldr r5, =BossFArm__Draw
	str r0, [r6, #0xf8]
	ldr r1, [r6, #0x24]
	mov r0, #3
	orr r1, r1, #2
	str r1, [r6, #0x24]
	ldr r2, [r6, #0x18]
	ldr r1, =BossFArm__RenderCallback
	orr r2, r2, #0x10
	str r2, [r6, #0x18]
	ldr r3, [r6, #0x20]
	mov r2, #0
	orr r3, r3, #0x180
	str r3, [r6, #0x20]
	ldr r9, [r6, #0x1c]
	mov r3, #6
	orr r9, r9, #0x2100
	str r9, [r6, #0x1c]
	str r5, [r6, #0xfc]
	str r0, [sp]
	ldr r0, [r6, #0x12c]
	add r0, r0, #0x90
	bl NNS_G3dRenderObjSetCallBack
	ldrsb r0, [r8, #6]
	cmp r0, #0
	ldr r0, [r6, #0x12c]
	bne _02168470
	ldr r0, [r0, #0x94]
	ldr r1, =aWristL
	add r0, r0, #0x40
	bl NNS_G3dGetResDictIdxByName
	b _02168480
_02168470:
	ldr r0, [r0, #0x94]
	ldr r1, =aWristR_0
	add r0, r0, #0x40
	bl NNS_G3dGetResDictIdxByName
_02168480:
	add r5, r4, #0x258
	str r0, [r7]
	mov r0, r5
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	mov r0, r5
	mov r1, #1
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	mov r3, #0x1e
	mov r0, #0x28
	str r0, [sp]
	stmib sp, {r0, r3}
	mov r0, r5
	sub r1, r3, #0x46
	sub r2, r3, #0x5a
	sub r3, r3, #0x3c
	bl ObjRect__SetBox3D
	ldr r3, =0x00000102
	str r6, [r5, #0x1c]
	strh r3, [r5, #0x34]
	ldr r2, [r5, #0x18]
	ldr r0, =BossFArm__OnDefend
	orr r2, r2, r3, lsl #4
	str r2, [r5, #0x18]
	str r0, [r5, #0x24]
	ldr r0, [r5, #0x18]
	mov r1, #1
	bic r0, r0, #4
	str r0, [r5, #0x18]
	add r5, r4, #0x218
	mov r2, #0x40
	mov r0, r5
	bl ObjRect__SetAttackStat
	ldr r1, =0x0000FFFF
	mov r0, r5
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	mov r3, #0x1e
	mov r0, #0x28
	str r0, [sp]
	str r0, [sp, #4]
	str r3, [sp, #8]
	mov r0, r5
	sub r1, r3, #0x46
	sub r2, r3, #0x5a
	sub r3, r3, #0x3c
	bl ObjRect__SetBox3D
	ldr r1, =0x00000201
	str r6, [r5, #0x1c]
	strh r1, [r5, #0x34]
	ldr r1, [r5, #0x18]
	ldr r0, =BossFArm__OnHit
	orr r1, r1, #0x1000
	str r1, [r5, #0x18]
	str r0, [r5, #0x20]
	ldr r0, [r5, #0x18]
	ldr r1, =gGameArchiveStage
	bic r0, r0, #4
	str r0, [r5, #0x18]
	ldrsb r0, [r8, #6]
	ldr r2, [r1, #0]
	ldr r1, =aExc_3
	cmp r0, #0
	mov r10, #1
	add r0, sp, #0xc
	movne r10, #2
	bl NNS_FndMountArchive
	mov r9, #0
	add r5, r7, #0xc
	ldr r11, =gBossAssetFileList
	b _021685F0
_021685A4:
	add r0, sp, #0xc
	add r1, r9, #0x14
	add r8, r5, r9, lsl #5
	bl NNS_FndGetArchiveFileByIndex
	mov r4, r0
	ldr r0, [r11, r10, lsl #3]
	bl NNS_G3dGetTex
	ldr r1, =BossF__sArmPaletteNames
	ldr r1, [r1, r9, lsl #2]
	bl Asset3DSetup_GetPaletteFromName
	mov r2, #5
	str r2, [sp]
	mov r2, #0
	str r0, [sp, #4]
	mov r1, r4
	mov r0, r8
	mov r3, r2
	bl InitPaletteAnimator
	add r9, r9, #1
_021685F0:
	cmp r9, #3
	blt _021685A4
	mov r2, #0
	mov r3, r2
	add r0, r7, #0xc
	mov r1, #3
	bl BossHelpers__SetPaletteAnimations
	add r0, sp, #0xc
	bl NNS_FndUnmountArchive
	mov r0, r6
	bl StageTask__InitSeqPlayer
	mov r0, r6
	bl BossFArm__Action_Attached
	mov r0, r6
	add sp, sp, #0x74
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// one of the cannons of the robot's body, x is the body
NONMATCH_FUNC GameObjectTask *BossFBodyCannon__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    UNUSED(type);

    Task *task = CreateStageTask(BossFBodyCannon__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), GameObjectTask);

    StageTask *work        = TaskGetWork(task, StageTask);
    GameObjectTask *cannon = TaskGetWork(task, GameObjectTask);
    TaskInitWork8(cannon);

    BossFBodyCannonWorker *worker = StageTask__AllocateWorker(work, sizeof(BossFBodyCannonWorker));

    ObjAction3dNNModelLoad(work, NULL, "bossF_etc.nsbmd", 0, NULL, gGameArchiveStage);
    work->obj_3d->ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
    work->obj_3d->ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
    if (mapObject->left == 0)
        NNS_G3dResDefaultSetup(ObjDataSearchArchive("bossF_etc.nsbmd", gGameArchiveStage));
    StageTask__SetParent(work, (StageTask *)x, 0);

    GameObject__InitFromObject(cannon, mapObject, 0, 0);
    SetTaskInFunc(work, BossFArm__In_Default);
    work->flag |= 0x12;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;

    if (mapObject->left == 0)
    {
        void *model = ObjDataSearchArchive("bossF_etc.nsbmd", gGameArchiveStage);
        NNSFndArchive arc;
        NNS_FndMountArchive(&arc, "exc", gGameArchiveStage);
        for (s32 i = 0; i < BOSSF_CANNON_PALETTES; i++)
        {
            void *file  = NNS_FndGetArchiveFileByIndex(&arc, i + 0xE);
            u32 palette = Asset3DSetup_GetPaletteFromName(NNS_G3dGetTex(model), BossF__sCannonPaletteNames[i]);
            InitPaletteAnimator(&worker->aniPalette[i], file, 0, ANIMATORBPA_FLAG_NONE, PALETTE_MODE_TEXTURE, VRAMKEY_TO_ADDR(palette));
        }
        BossHelpers__SetPaletteAnimations(worker->aniPalette, BOSSF_CANNON_PALETTES, 0, FALSE);
        NNS_FndUnmountArchive(&arc);
    }

    StageTask__InitSeqPlayer(work);
    BossFBodyCannon__Action_Attached((GameObjectTask *)work);

    return (GameObjectTask *)work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x78
	mov r3, #0x1500
	mov r6, r0
	mov r5, r1
	mov r2, #0
	str r3, [sp]
	mov r4, #2
	str r4, [sp, #4]
	mov r4, #0x364
	ldr r0, =StageTask_Main
	ldr r1, =BossFBodyCannon__Destructor
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	mov r4, r0
	bl GetTaskWork_
	mov r7, r0
	mov r0, r4
	bl GetTaskWork_
	mov r1, #0
	mov r2, #0x364
	mov r4, r0
	bl MI_CpuFill8
	mov r0, r7
	mov r1, #0x94
	bl StageTask__AllocateWorker
	mov r1, #0
	str r0, [sp, #0xc]
	ldr r2, =gGameArchiveStage
	str r1, [sp]
	ldr r3, [r2, #0]
	ldr r2, =aBossfEtcNsbmd_0
	str r3, [sp, #4]
	mov r0, r7
	mov r3, r1
	bl ObjAction3dNNModelLoad
	ldr r0, [r7, #0x12c]
	mov r2, #4
	strb r2, [r0, #0xa]
	ldr r0, [r7, #0x12c]
	mov r1, #0
	strb r1, [r0, #0xb]
	ldrsb r0, [r6, #6]
	cmp r0, #0
	bne _02168758
	ldr r1, =gGameArchiveStage
	ldr r0, =aBossfEtcNsbmd_0
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultSetup
_02168758:
	mov r0, r7
	mov r1, r5
	mov r2, #0
	bl StageTask__SetParent
	mov r2, #0
	mov r0, r4
	mov r1, r6
	mov r3, r2
	bl GameObject__InitFromObject
	ldr r0, =BossFArm__In_Default
	str r0, [r7, #0xf8]
	ldr r0, [r7, #0x18]
	orr r0, r0, #0x12
	str r0, [r7, #0x18]
	ldr r0, [r7, #0x20]
	orr r0, r0, #0x180
	str r0, [r7, #0x20]
	ldr r0, [r7, #0x1c]
	orr r0, r0, #0x2100
	str r0, [r7, #0x1c]
	ldrsb r0, [r6, #6]
	cmp r0, #0
	bne _02168858
	ldr r1, =gGameArchiveStage
	ldr r0, =aBossfEtcNsbmd_0
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	ldr r1, =gGameArchiveStage
	mov r9, r0
	ldr r2, [r1, #0]
	ldr r1, =aExc_3
	add r0, sp, #0x10
	bl NNS_FndMountArchive
	ldr r10, [sp, #0xc]
	ldr r5, =BossF__sCannonPaletteNames
	mov r8, #0
	add r11, sp, #0x10
	mov r4, #5
_021687F0:
	mov r0, r11
	add r1, r8, #0xe
	bl NNS_FndGetArchiveFileByIndex
	mov r6, r0
	mov r0, r9
	bl NNS_G3dGetTex
	ldr r1, [r5, r8, lsl #2]
	bl Asset3DSetup_GetPaletteFromName
	str r4, [sp]
	mov r2, #0
	str r0, [sp, #4]
	mov r1, r6
	mov r0, r10
	mov r3, r2
	bl InitPaletteAnimator
	add r8, r8, #1
	add r10, r10, #0x20
	cmp r8, #2
	blt _021687F0
	mov r2, #0
	ldr r0, [sp, #0xc]
	mov r3, r2
	mov r1, #2
	bl BossHelpers__SetPaletteAnimations
	add r0, sp, #0x10
	bl NNS_FndUnmountArchive
_02168858:
	mov r0, r7
	bl StageTask__InitSeqPlayer
	mov r0, r7
	bl BossFBodyCannon__Action_Attached
	mov r0, r7
	add sp, sp, #0x78
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// one of the big cannons of the ship, x is the stage
NONMATCH_FUNC GameObjectTask *BossFShipCannon__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    UNUSED(type);

    Task *task = CreateStageTask(BossFShipCannon__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), GameObjectTask);

    StageTask *work        = TaskGetWork(task, StageTask);
    GameObjectTask *cannon = TaskGetWork(task, GameObjectTask);
    TaskInitWork8(cannon);

    BossFShipCannonWorker *worker = StageTask__AllocateWorker(work, sizeof(BossFShipCannonWorker));

    if (mapObject->left != 0)
    {
        ObjAction3dNNModelLoad(work, NULL, "bossF_etc.nsbmd", 1, NULL, gGameArchiveStage);
    }
    else
    {
        ObjActionLoadArchiveFile(&worker->file, "bossF_etc.nsbmd", gGameArchiveStage);
        ObjAction3dNNModelLoad(work, NULL, "bossF_etc.nsbmd", 1, &worker->file, NULL);
        ObjDataRelease(&worker->file);
    }
    work->obj_3d->ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
    work->obj_3d->ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
    StageTask__SetParent(work, (StageTask *)x, 0);

    work->obj_3d->ani.work.scale.x = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.y = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.z = BOSSF_MODEL_SCALE;

    GameObject__InitFromObject(cannon, mapObject, 0, 0);
    SetTaskInFunc(work, BossFShipCannon__In_Default);
    work->flag |= 0x12;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;

    if (mapObject->left == 0)
    {
        work->position.x = 0x56000;
        work->position.y = 0x738000;
        work->position.z = 0;
        worker->angle    = 0x4000;
        work->displayFlag |= DISPLAY_FLAG_FLIP_X;
    }
    else
    {
        work->position.x = 0x29A000;
        work->position.y = 0x738000;
        work->position.z = 0;
        worker->angle    = 0xC000;
    }

    NNS_G3dRenderObjSetCallBack(&work->obj_3d->ani.renderObj, BossFShipCannon__RenderCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_C);
    worker->jointID = NNS_G3dGetResDictIdxByName(&work->obj_3d->ani.renderObj.resMdl->nodeInfo.dict, (const NNSG3dResName *)"barrel");

    OBS_RECT_WORK *collider = &cannon->colliders[0];
    ObjRect__SetAttackStat(collider, 0, 0);
    ObjRect__SetDefenceStat(collider, 2, OBS_RECT_DEFPOWER_DEFAULT);
    ObjRect__SetBox3D(&collider->rect, -0x3C, -0x118, -0x50, 0x58, -0xF, 0x1E);
    collider->parent     = work;
    collider->groupFlags = 0x102;
    ObjRect__SetOnDefend(collider, BossFShipCannon__OnDefend);

    OBS_RECT_WORK *collider2 = &cannon->colliders[1];
    ObjRect__SetAttackStat(collider2, 2, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetDefenceStat(collider2, 1, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetBox2D(&collider2->rect, -0x50, -0x3D, -0x30, -0x2D);
    collider2->parent     = work;
    collider2->groupFlags = 0x102;
    ObjRect__SetOnDefend(collider2, BossFShipCannon__OnDefendGun);

    worker->emission = NNS_G3dMdlGetMdlEmi(work->obj_3d->ani.renderObj.resMdl, 1);
    worker->flashTimer = 0;

    if (BossF__IsLeftPart((GameObjectTask *)work))
    {
        MtxFx33 mtxY;
        MtxFx33 mtxX;
        MTX_RotY33(&mtxY, SinFX(FLOAT_DEG_TO_IDX(90.0)), CosFX(FLOAT_DEG_TO_IDX(90.0)));
        MTX_RotX33(&mtxX, FX_SinIdx(0x700), FX_CosIdx(0x700));
        MTX_Concat33(&mtxX, &mtxY, &worker->rotation);
    }
    else
    {
        MtxFx33 mtxY;
        MtxFx33 mtxX;
        MTX_RotY33(&mtxY, SinFX(FLOAT_DEG_TO_IDX(270.0)), CosFX(FLOAT_DEG_TO_IDX(270.0)));
        MTX_RotX33(&mtxX, FX_SinIdx(0x700), FX_CosIdx(0x700));
        MTX_Concat33(&mtxX, &mtxY, &worker->rotation);
    }

    StageTask__InitSeqPlayer(work);
    worker->sndHandle = AllocSndHandle();
    BossFShipCannon__Action_Hide((GameObjectTask *)work);
    worker->cover = BossFCover__Create((GameObjectTask *)work);

    return (GameObjectTask *)work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0x54
	mov r3, #0x1500
	mov r8, r0
	mov r7, r1
	mov r2, #0
	str r3, [sp]
	mov r4, #2
	ldr r0, =StageTask_Main
	ldr r1, =BossFShipCannon__Destructor
	mov r3, r2
	str r4, [sp, #4]
	mov r4, #0x364
	str r4, [sp, #8]
	bl TaskCreate_
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	mov r0, r5
	bl GetTaskWork_
	mov r1, #0
	mov r5, r0
	mov r2, #0x364
	bl MI_CpuFill8
	mov r0, r4
	mov r1, #0x68
	bl StageTask__AllocateWorker
	mov r6, r0
	ldrsb r0, [r8, #6]
	cmp r0, #0
	beq _02168934
	mov r1, #0
	ldr r0, =gGameArchiveStage
	str r1, [sp]
	ldr ip, [r0]
	ldr r2, =aBossfEtcNsbmd_0
	mov r0, r4
	mov r3, #1
	str ip, [sp, #4]
	bl ObjAction3dNNModelLoad
	b _02168970
_02168934:
	ldr r0, =gGameArchiveStage
	ldr r1, =aBossfEtcNsbmd_0
	ldr r2, [r0, #0]
	add r0, r6, #0x60
	bl ObjActionLoadArchiveFile
	add r1, r6, #0x60
	ldr r2, =aBossfEtcNsbmd_0
	mov r0, r4
	str r1, [sp]
	mov r1, #0
	mov r3, #1
	str r1, [sp, #4]
	bl ObjAction3dNNModelLoad
	add r0, r6, #0x60
	bl ObjDataRelease
_02168970:
	ldr r0, [r4, #0x12c]
	mov r1, #4
	strb r1, [r0, #0xa]
	ldr r3, [r4, #0x12c]
	mov r2, #0
	mov r0, r4
	mov r1, r7
	strb r2, [r3, #0xb]
	bl StageTask__SetParent
	mov r2, #0
	ldr ip, [r4, #0x12c]
	ldr r7, =0x000034CC
	mov r0, r5
	str r7, [ip, #0x18]
	str r7, [ip, #0x1c]
	mov r1, r8
	mov r3, r2
	str r7, [ip, #0x20]
	bl GameObject__InitFromObject
	ldr r0, =BossFShipCannon__In_Default
	str r0, [r4, #0xf8]
	ldr r0, [r4, #0x18]
	orr r0, r0, #0x12
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x180
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x1c]
	orr r0, r0, #0x2100
	str r0, [r4, #0x1c]
	ldrsb r0, [r8, #6]
	cmp r0, #0
	ldr r0, =0x00738000
	bne _02168A24
	mov r1, #0x56000
	str r1, [r4, #0x44]
	str r0, [r4, #0x48]
	mov r0, #0
	str r0, [r4, #0x4c]
	mov r0, #0x4000
	strh r0, [r6, #0xa]
	ldr r0, [r4, #0x20]
	orr r0, r0, #1
	str r0, [r4, #0x20]
	b _02168A40
_02168A24:
	ldr r1, =0x0029A000
	str r1, [r4, #0x44]
	str r0, [r4, #0x48]
	mov r0, #0
	str r0, [r4, #0x4c]
	mov r0, #0xc000
	strh r0, [r6, #0xa]
_02168A40:
	mov r0, #3
	str r0, [sp]
	ldr r0, [r4, #0x12c]
	ldr r1, =BossFShipCannon__RenderCallback
	add r0, r0, #0x90
	mov r2, #0
	mov r3, #6
	bl NNS_G3dRenderObjSetCallBack
	ldr r0, [r4, #0x12c]
	ldr r1, =aBarrel_0
	ldr r0, [r0, #0x94]
	add r0, r0, #0x40
	bl NNS_G3dGetResDictIdxByName
	mov r1, #0
	add r7, r5, #0x218
	str r0, [r6]
	mov r0, r7
	mov r2, r1
	bl ObjRect__SetAttackStat
	mov r0, r7
	mov r1, #2
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	mov r1, #0x58
	str r1, [sp]
	sub r0, r1, #0x67
	str r0, [sp, #4]
	sub r2, r1, #0x170
	mov r3, #0x1e
	str r3, [sp, #8]
	mov r0, r7
	sub r1, r3, #0x5a
	sub r3, r3, #0x6e
	bl ObjRect__SetBox3D
	str r4, [r7, #0x1c]
	ldr r1, =0x00000102
	ldr r0, =BossFShipCannon__OnDefend
	strh r1, [r7, #0x34]
	str r0, [r7, #0x24]
	add r7, r5, #0x258
	mov r0, r7
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	mov r0, r7
	mov r1, #1
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	mvn r3, #0x2c
	str r3, [sp]
	mov r0, r7
	sub r1, r3, #0x23
	sub r2, r3, #0x10
	sub r3, r3, #3
	bl ObjRect__SetBox2D
	str r4, [r7, #0x1c]
	ldr r1, =0x00000102
	ldr r0, =BossFShipCannon__OnDefendGun
	strh r1, [r7, #0x34]
	str r0, [r7, #0x24]
	ldr r0, [r4, #0x12c]
	mov r1, #1
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlGetMdlEmi
	strh r0, [r6, #0x2c]
	mov r1, #0
	mov r0, r4
	strh r1, [r6, #0x14]
	bl BossF__IsLeftPart
	cmp r0, #0
	add r0, sp, #0xc
	beq _02168B98
	ldr r1, =FX_SinCosTable_+0x00001000
	ldrsh r2, [r1, #2]
	ldrsh r1, [r1, #0]
	bl MTX_RotY33_
	ldr r1, =FX_SinCosTable_+0x00000100
	add r0, sp, #0x30
	ldrsh r2, [r1, #0xc2]
	ldrsh r1, [r1, #0xc0]
	bl MTX_RotX33_
	add r0, sp, #0x30
	add r1, sp, #0xc
	add r2, r6, #0x30
	bl MTX_Concat33
	b _02168BCC
_02168B98:
	ldr r1, =FX_SinCosTable_+0x00003000
	ldrsh r2, [r1, #2]
	ldrsh r1, [r1, #0]
	bl MTX_RotY33_
	ldr r1, =FX_SinCosTable_+0x00000100
	add r0, sp, #0x30
	ldrsh r2, [r1, #0xc2]
	ldrsh r1, [r1, #0xc0]
	bl MTX_RotX33_
	add r0, sp, #0x30
	add r1, sp, #0xc
	add r2, r6, #0x30
	bl MTX_Concat33
_02168BCC:
	mov r0, r4
	bl StageTask__InitSeqPlayer
	bl AllocSndHandle
	str r0, [r6, #0x54]
	mov r0, r4
	bl BossFShipCannon__Action_Hide
	mov r0, r4
	bl BossFCover__Create
	str r0, [r6, #0x58]
	mov r0, r4
	add sp, sp, #0x54
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// the green missile
NONMATCH_FUNC GameObjectTask *BossFMissileGreen__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    UNUSED(type);

    Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), GameObjectTask);

    StageTask *work         = TaskGetWork(task, StageTask);
    GameObjectTask *missile = TaskGetWork(task, GameObjectTask);
    TaskInitWork8(missile);

    ObjAction3dNNModelLoad(work, NULL, "bossF_etc.nsbmd", 3, NULL, gGameArchiveStage);
    work->obj_3d->ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
    work->obj_3d->ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
    work->obj_3d->ani.work.scale.x        = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.y        = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.z        = BOSSF_MODEL_SCALE;

    GameObject__InitFromObject(missile, mapObject, x, y);
    work->flag |= 0x12;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x100;

    OBS_RECT_WORK *collider = &missile->colliders[0];
    ObjRect__SetAttackStat(collider, 2, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetDefenceStat(collider, 1, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetBox2D(&collider->rect, -0xF, -0xF, 0xF, 0xF);
    collider->parent     = work;
    collider->groupFlags = 0x102;
    ObjRect__SetOnDefend(collider, BossFHazard__OnDefend);

    BossFFX__CreateMissileJet(work);
    StageTask__InitSeqPlayer(work);
    BossFMissile__Action_Init(work);

    return (GameObjectTask *)work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0xc
	mov r3, #0x1500
	mov r8, r0
	mov r7, r1
	mov r6, r2
	mov r2, #0
	str r3, [sp]
	mov r4, #2
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	str r4, [sp, #4]
	mov r4, #0x364
	str r4, [sp, #8]
	bl TaskCreate_
	mov r4, r0
	bl GetTaskWork_
	mov r5, r0
	mov r0, r4
	bl GetTaskWork_
	mov r4, r0
	mov r1, #0
	mov r2, #0x364
	bl MI_CpuFill8
	mov r1, #0
	str r1, [sp]
	ldr r2, =gGameArchiveStage
	mov r0, r5
	ldr r3, [r2, #0]
	ldr r2, =aBossfEtcNsbmd_0
	str r3, [sp, #4]
	mov r3, #3
	bl ObjAction3dNNModelLoad
	mov r1, r8
	mov r2, r7
	mov r3, r6
	mov r6, #4
	ldr r0, [r5, #0x12c]
	mov r7, #0
	strb r6, [r0, #0xa]
	ldr r0, [r5, #0x12c]
	ldr r6, =0x000034CC
	strb r7, [r0, #0xb]
	ldr r7, [r5, #0x12c]
	mov r0, r4
	str r6, [r7, #0x18]
	str r6, [r7, #0x1c]
	str r6, [r7, #0x20]
	bl GameObject__InitFromObject
	add r4, r4, #0x218
	ldr r1, [r5, #0x18]
	mov r0, r4
	orr r1, r1, #0x12
	str r1, [r5, #0x18]
	ldr r2, [r5, #0x20]
	mov r1, #2
	orr r2, r2, #0x180
	str r2, [r5, #0x20]
	ldr r3, [r5, #0x1c]
	mov r2, #0x40
	orr r3, r3, #0x100
	str r3, [r5, #0x1c]
	bl ObjRect__SetAttackStat
	mov r0, r4
	mov r1, #1
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	mov r3, #0xf
	str r3, [sp]
	mov r0, r4
	sub r1, r3, #0x1e
	mov r2, r1
	bl ObjRect__SetBox2D
	ldr r0, =0x00000102
	str r5, [r4, #0x1c]
	ldr r1, =BossFHazard__OnDefend
	strh r0, [r4, #0x34]
	mov r0, r5
	str r1, [r4, #0x24]
	bl BossFFX__CreateMissileJet
	mov r0, r5
	bl StageTask__InitSeqPlayer
	mov r0, r5
	bl BossFMissile__Action_Init
	mov r0, r5
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// the red missile
NONMATCH_FUNC GameObjectTask *BossFMissileRed__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    UNUSED(type);

    Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), GameObjectTask);

    StageTask *work         = TaskGetWork(task, StageTask);
    GameObjectTask *missile = TaskGetWork(task, GameObjectTask);
    TaskInitWork8(missile);

    ObjAction3dNNModelLoad(work, NULL, "bossF_etc.nsbmd", 4, NULL, gGameArchiveStage);
    work->obj_3d->ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
    work->obj_3d->ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
    work->obj_3d->ani.work.scale.x        = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.y        = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.z        = BOSSF_MODEL_SCALE;

    GameObject__InitFromObject(missile, mapObject, x, y);
    work->flag |= 0x12;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x100;

    OBS_RECT_WORK *collider = &missile->colliders[0];
    ObjRect__SetAttackStat(collider, 2, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetDefenceStat(collider, 1, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetBox2D(&collider->rect, -0xF, -0xF, 0xF, 0xF);
    collider->parent     = work;
    collider->groupFlags = 0x102;
    ObjRect__SetOnDefend(collider, BossFHazard__OnDefend);

    BossFFX__CreateMissileJet(work);
    StageTask__InitSeqPlayer(work);
    BossFMissile__Action_Init(work);

    return (GameObjectTask *)work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0xc
	mov r3, #0x1500
	mov r8, r0
	mov r7, r1
	mov r6, r2
	mov r2, #0
	str r3, [sp]
	mov r4, #2
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	str r4, [sp, #4]
	mov r4, #0x364
	str r4, [sp, #8]
	bl TaskCreate_
	mov r4, r0
	bl GetTaskWork_
	mov r5, r0
	mov r0, r4
	bl GetTaskWork_
	mov r4, r0
	mov r1, #0
	mov r2, #0x364
	bl MI_CpuFill8
	mov r1, #0
	str r1, [sp]
	ldr r2, =gGameArchiveStage
	mov r0, r5
	ldr r3, [r2, #0]
	ldr r2, =aBossfEtcNsbmd_0
	str r3, [sp, #4]
	mov r3, #4
	bl ObjAction3dNNModelLoad
	mov r1, r8
	mov r2, r7
	mov r3, r6
	mov r6, #4
	ldr r0, [r5, #0x12c]
	mov r7, #0
	strb r6, [r0, #0xa]
	ldr r0, [r5, #0x12c]
	ldr r6, =0x000034CC
	strb r7, [r0, #0xb]
	ldr r7, [r5, #0x12c]
	mov r0, r4
	str r6, [r7, #0x18]
	str r6, [r7, #0x1c]
	str r6, [r7, #0x20]
	bl GameObject__InitFromObject
	add r4, r4, #0x218
	ldr r1, [r5, #0x18]
	mov r0, r4
	orr r1, r1, #0x12
	str r1, [r5, #0x18]
	ldr r2, [r5, #0x20]
	mov r1, #2
	orr r2, r2, #0x180
	str r2, [r5, #0x20]
	ldr r3, [r5, #0x1c]
	mov r2, #0x40
	orr r3, r3, #0x100
	str r3, [r5, #0x1c]
	bl ObjRect__SetAttackStat
	mov r0, r4
	mov r1, #1
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	mov r3, #0xf
	str r3, [sp]
	mov r0, r4
	sub r1, r3, #0x1e
	mov r2, r1
	bl ObjRect__SetBox2D
	ldr r0, =0x00000102
	str r5, [r4, #0x1c]
	ldr r1, =BossFHazard__OnDefend
	strh r0, [r4, #0x34]
	mov r0, r5
	str r1, [r4, #0x24]
	bl BossFFX__CreateMissileJet
	mov r0, r5
	bl StageTask__InitSeqPlayer
	mov r0, r5
	bl BossFMissile__Action_Init
	mov r0, r5
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFStage__Destructor(Task *task)
{
#ifdef NON_MATCHING
    BossFStage *work = TaskGetWork(task, BossFStage);
    UNUSED(work);

    BossFStage__Singleton = NULL;
    BossFStage__ReleaseBarrierAssets();
    SetObjSpeed(FLOAT_TO_FX32(1.0));
    GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl GetTaskWork_
	ldr r0, =BossFStage__Singleton
	mov r1, #0
	str r1, [r0]
	bl BossFStage__ReleaseBarrierAssets
	mov r0, #0x1000
	bl SetObjSpeed
	mov r0, r4
	bl GameObject__Destructor
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// prepares the models of the barrier and its effects
NONMATCH_FUNC void BossFStage__InitBarrierAssets(void)
{
#ifdef NON_MATCHING
    NNS_G3dResDefaultSetup(ObjDataSearchArchive("bsef_hit_b.nsbmd", gGameArchiveStage));
    NNS_G3dResDefaultSetup(ObjDataSearchArchive("bsef8_z_jet.nsbmd", gGameArchiveStage));
    NNS_G3dResDefaultSetup(ObjDataSearchArchive("bsef8_float1.nsbmd", gGameArchiveStage));
    NNS_G3dResDefaultSetup(ObjDataSearchArchive("bsef8_wave.nsbmd", gGameArchiveStage));
    NNS_G3dResDefaultSetup(ObjDataSearchArchive("bsef8_baria.nsbmd", gGameArchiveStage));
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gGameArchiveStage
	ldr r0, =aBsefHitBNsbmd_0
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultSetup
	ldr r1, =gGameArchiveStage
	ldr r0, =aBsef8ZJetNsbmd_0
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultSetup
	ldr r1, =gGameArchiveStage
	ldr r0, =aBsef8Float1Nsb_3
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultSetup
	ldr r1, =gGameArchiveStage
	ldr r0, =aBsef8WaveNsbmd_0
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultSetup
	ldr r1, =gGameArchiveStage
	ldr r0, =aBsef8BariaNsbm_0
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultSetup
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// releases them, and the beam's
NONMATCH_FUNC void BossFStage__ReleaseBarrierAssets(void)
{
#ifdef NON_MATCHING
    NNS_G3dResDefaultRelease(ObjDataSearchArchive("bsef_hit_b.nsbmd", gGameArchiveStage));
    NNS_G3dResDefaultRelease(ObjDataSearchArchive("bsef8_z_jet.nsbmd", gGameArchiveStage));
    NNS_G3dResDefaultRelease(ObjDataSearchArchive("bsef8_float1.nsbmd", gGameArchiveStage));
    NNS_G3dResDefaultRelease(ObjDataSearchArchive("bsef8_wave.nsbmd", gGameArchiveStage));
    NNS_G3dResDefaultRelease(ObjDataSearchArchive("bsef8_baria.nsbmd", gGameArchiveStage));
    BossFStage__ReleaseBeamAssets();
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gGameArchiveStage
	ldr r0, =aBsefHitBNsbmd_0
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultRelease
	ldr r1, =gGameArchiveStage
	ldr r0, =aBsef8ZJetNsbmd_0
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultRelease
	ldr r1, =gGameArchiveStage
	ldr r0, =aBsef8Float1Nsb_3
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultRelease
	ldr r1, =gGameArchiveStage
	ldr r0, =aBsef8WaveNsbmd_0
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultRelease
	ldr r1, =gGameArchiveStage
	ldr r0, =aBsef8BariaNsbm_0
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultRelease
	bl BossFStage__ReleaseBeamAssets
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// prepares the models of the beam
NONMATCH_FUNC void BossFStage__InitBeamAssets(void)
{
#ifdef NON_MATCHING
    NNS_G3dResDefaultSetup(ObjDataSearchArchive("bsef8_b_flash1.nsbmd", gGameArchiveStage));
    NNS_G3dResDefaultSetup(ObjDataSearchArchive("bsef8_b_flash2.nsbmd", gGameArchiveStage));
    NNS_G3dResDefaultSetup(ObjDataSearchArchive("bsef8_beam.nsbmd", gGameArchiveStage));
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gGameArchiveStage
	ldr r0, =aBsef8BFlash1Ns_1
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultSetup
	ldr r1, =gGameArchiveStage
	ldr r0, =aBsef8BFlash2Ns_1
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultSetup
	ldr r1, =gGameArchiveStage
	ldr r0, =aBsef8BeamNsbmd_0
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultSetup
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFStage__ReleaseBeamAssets(void)
{
#ifdef NON_MATCHING
    NNS_G3dResDefaultRelease(ObjDataSearchArchive("bsef8_b_flash1.nsbmd", gGameArchiveStage));
    NNS_G3dResDefaultRelease(ObjDataSearchArchive("bsef8_b_flash2.nsbmd", gGameArchiveStage));
    NNS_G3dResDefaultRelease(ObjDataSearchArchive("bsef8_beam.nsbmd", gGameArchiveStage));
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gGameArchiveStage
	ldr r0, =aBsef8BFlash1Ns_1
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultRelease
	ldr r1, =gGameArchiveStage
	ldr r0, =aBsef8BFlash2Ns_1
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultRelease
	ldr r1, =gGameArchiveStage
	ldr r0, =aBsef8BeamNsbmd_0
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultRelease
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// waits for the title card to be nearly over, then calls the first ship cannon
NONMATCH_FUNC void BossFStage__State_Init(BossFStage *work)
{
#ifdef NON_MATCHING
    BossHelpers__ProcessLights(&work->lights);
    BossHelpers__RevertModifiedLights(&work->lights);
    work->stageState(work);

    if (TitleCard__GetProgress() == TITLECARD_PROGRESS_SHOWING_GO_TEXT)
    {
        work->action = BOSSF_ACTION_REST_UNLIT;
        SetTaskState(&work->gameWork.objWork, BossFStage__State_Active);

        if (mtMathRandRepeat(2))
            work->flags |= BOSSFSTAGE_FLAG_CANNON_A;
        else
            work->flags |= BOSSFSTAGE_FLAG_CANNON_B;
    }

    BossFStage__HandleAudio(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x550
	bl BossHelpers__ProcessLights
	add r0, r4, #0x550
	bl BossHelpers__RevertModifiedLights
	ldr r1, [r4, #0x378]
	mov r0, r4
	blx r1
	bl TitleCard__GetProgress
	cmp r0, #5
	bne _0216919C
	add r0, r4, #0x500
	mov r2, #7
	strh r2, [r0, #0x3a]
	ldr r1, =BossFStage__State_Active
	ldr r2, =_mt_math_rand
	str r1, [r4, #0xf4]
	ldr r3, [r2, #0]
	ldr r0, =0x00196225
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	tst r0, #1
	ldr r0, [r4, #0x384]
	orrne r0, r0, #2
	strne r0, [r4, #0x384]
	orreq r0, r0, #4
	streq r0, [r4, #0x384]
_0216919C:
	mov r0, r4
	bl BossFStage__HandleAudio
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the lights and the lightning, the stage's state, the arena's edges and the attacks
NONMATCH_FUNC void BossFStage__State_Active(BossFStage *work)
{
#ifdef NON_MATCHING
    work->lights.brightness = work->brightness >> 12;
    if ((work->flags & BOSSFSTAGE_FLAG_DARK) == 0)
        BossHelpers__ProcessLights(&work->lights);
    BossHelpers__RevertModifiedLights(&work->lights);
    work->brightness = ObjShiftSet(work->brightness, work->brightnessTarget, 1, 0x400, 0x400);

    if ((work->flags & BOSSFSTAGE_FLAG_FLASH) != 0)
    {
        G3X_SetClearColor(GX_RGB(31, 31, 31), work->flash >> 12, 0x7FFF, 0x3F, FALSE);
        if (work->flash == 0)
            work->flags &= ~BOSSFSTAGE_FLAG_FLASH;
        work->flash = ObjShiftSet(work->flash, 0, 3, 0, 0);
    }

    work->stageState(work);

    if (work->boundsRightTarget - work->boundsRight != 0)
    {
        if (MATH_ABS(work->boundsRightTarget - work->boundsRight) <= 0x800)
            work->boundsRightTarget = work->boundsRight;
        work->boundsRight += FX_Mul(work->boundsRightTarget - work->boundsRight, work->boundsSpeed);
    }
    work->boundsLeft += 0x200;
    BossArena__SetBoundsX(work->boundsLeft >> 12, work->boundsRight >> 12);

    work->frame++;
    BOOL lightning = FALSE;
    if (work->phase != 0 && GetObjSpeed() != 0 && (work->frame & 7) == 0)
    {
        // ObjDispRand, written out: the compiler doesn't put it in place here
        _obj_disp_rand = (u32)(1663525 * (s32)_obj_disp_rand + 1013904223);
        lightning      = ((u16)(_obj_disp_rand >> 16) & 0xF) == 0;
    }
    if (lightning)
    {
        work->flags |= BOSSFSTAGE_FLAG_FLASH;
        work->flash      = 0x1F000;
        work->brightness = work->brightnessTarget - 0x8000;
        BossFFX__CreateLightning();
    }

    BossFStage__ChooseAction(work);
    BossFStage__HandleShipCannons(work);

    if (work->prevPhase != work->phase)
    {
        GetSwapBuffer3DWork();
        switch (work->phase)
        {
            case 1:
                break;

            case 2:
                work->brightnessTarget = -0x3000;
                break;

            case 3:
                work->brightnessTarget = -0x6000;
                break;
        }
    }
    work->prevPhase = work->phase;

    BossFStage__HandleAudio(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	ldr r1, [r4, #0x58c]
	add r0, r4, #0x500
	mov r1, r1, asr #0xc
	strh r1, [r0, #0x80]
	ldr r0, [r4, #0x384]
	tst r0, #0x100
	bne _021691E8
	add r0, r4, #0x550
	bl BossHelpers__ProcessLights
_021691E8:
	add r0, r4, #0x550
	bl BossHelpers__RevertModifiedLights
	mov r3, #0x400
	str r3, [sp]
	ldr r0, [r4, #0x58c]
	ldr r1, [r4, #0x590]
	mov r2, #1
	bl ObjShiftSet
	str r0, [r4, #0x58c]
	ldr r0, [r4, #0x384]
	tst r0, #0x80
	beq _02169268
	mov r0, #0
	str r0, [sp]
	ldr r1, [r4, #0x588]
	ldr r0, =0x00007FFF
	mov r1, r1, asr #0xc
	mov r2, r0
	mov r3, #0x3f
	bl G3X_SetClearColor
	ldr r0, [r4, #0x588]
	mov r1, #0
	cmp r0, #0
	ldreq r0, [r4, #0x384]
	mov r3, r1
	biceq r0, r0, #0x80
	streq r0, [r4, #0x384]
	str r1, [sp]
	ldr r0, [r4, #0x588]
	mov r2, #3
	bl ObjShiftSet
	str r0, [r4, #0x588]
_02169268:
	ldr r1, [r4, #0x378]
	mov r0, r4
	blx r1
	ldr r1, [r4, #0x508]
	ldr r0, [r4, #0x50c]
	subs r0, r0, r1
	beq _021692C0
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r0, #0x800
	strle r1, [r4, #0x50c]
	ldr r3, [r4, #0x508]
	ldr r1, [r4, #0x50c]
	ldr r0, [r4, #0x510]
	sub r1, r1, r3
	smull r2, r0, r1, r0
	adds r1, r2, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r0, r3, r1
	str r0, [r4, #0x508]
_021692C0:
	ldr r0, [r4, #0x504]
	add r0, r0, #0x200
	str r0, [r4, #0x504]
	ldr r1, [r4, #0x508]
	mov r0, r0, lsl #4
	mov r1, r1, lsl #4
	mov r0, r0, asr #0x10
	mov r1, r1, asr #0x10
	bl BossArena__SetBoundsX
	ldr r1, [r4, #0x584]
	add r0, r4, #0x500
	add r1, r1, #1
	str r1, [r4, #0x584]
	ldrh r0, [r0, #0x36]
	cmp r0, #0
	beq _02169368
	bl GetObjSpeed
	cmp r0, #0
	beq _02169368
	ldr r0, [r4, #0x584]
	tst r0, #7
	bne _02169368
	ldr r2, =_obj_disp_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	tst r0, #0xf
	bne _02169368
	ldr r1, [r4, #0x384]
	mov r0, #0x1f000
	orr r1, r1, #0x80
	str r1, [r4, #0x384]
	str r0, [r4, #0x588]
	ldr r0, [r4, #0x590]
	sub r0, r0, #0x8000
	str r0, [r4, #0x58c]
	bl BossFFX__CreateLightning
_02169368:
	mov r0, r4
	bl BossFStage__ChooseAction
	mov r0, r4
	bl BossFStage__HandleShipCannons
	add r0, r4, #0x500
	ldrh r1, [r0, #0x38]
	ldrh r0, [r0, #0x36]
	cmp r1, r0
	beq _021693C8
	bl GetSwapBuffer3DWork
	add r0, r4, #0x500
	ldrh r0, [r0, #0x36]
	cmp r0, #1
	beq _021693C8
	cmp r0, #2
	beq _021693BC
	cmp r0, #3
	moveq r0, #0x6000
	rsbeq r0, r0, #0
	streq r0, [r4, #0x590]
	b _021693C8
_021693BC:
	mov r0, #0x3000
	rsb r0, r0, #0
	str r0, [r4, #0x590]
_021693C8:
	add r1, r4, #0x500
	ldrh r2, [r1, #0x36]
	mov r0, r4
	strh r2, [r1, #0x38]
	bl BossFStage__HandleAudio
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// fades the music's two sets of tracks into each other
NONMATCH_FUNC void BossFStage__HandleAudio(BossFStage *work)
{
#ifdef NON_MATCHING
    u32 flags  = work->flags;
    fx32 volume = work->bgmVolume;

    if ((flags & BOSSFSTAGE_FLAG_BGM_KEEP) != 0)
        return;

    if ((flags & BOSSFSTAGE_FLAG_BGM_FADE) != 0)
        work->bgmVolume = ObjSpdUpSet(volume, BOSSF_BGM_VOLUME_STEP, BOSSF_BGM_VOLUME_MAX);
    else
        work->bgmVolume = ObjSpdDownSet(volume, BOSSF_BGM_VOLUME_STEP);

    if (work->bgmVolume < 0)
        work->bgmVolume = 0;
    if (work->bgmVolume > BOSSF_BGM_VOLUME_MAX)
        work->bgmVolume = BOSSF_BGM_VOLUME_MAX;

    if (volume != work->bgmVolume)
    {
        NNS_SndPlayerSetTrackVolume(&gBGMHandle, BOSSF_BGM_TRACKS_A, work->bgmVolume >> 12);
        NNS_SndPlayerSetTrackVolume(&gBGMHandle, BOSSF_BGM_TRACKS_B, 0x7F - (work->bgmVolume >> 12));
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x384]
	ldr r4, [r5, #0x594]
	tst r0, #0x400
	ldmneia sp!, {r3, r4, r5, pc}
	tst r0, #0x200
	mov r0, r4
	mov r1, #0x800
	beq _02169428
	mov r2, #0x7f000
	bl ObjSpdUpSet
	b _0216942C
_02169428:
	bl ObjSpdDownSet
_0216942C:
	str r0, [r5, #0x594]
	ldr r0, [r5, #0x594]
	cmp r0, #0
	movlt r0, #0
	strlt r0, [r5, #0x594]
	ldr r0, [r5, #0x594]
	cmp r0, #0x7f000
	movgt r0, #0x7f000
	strgt r0, [r5, #0x594]
	ldr r1, [r5, #0x594]
	cmp r4, r1
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, =gBGMHandle
	mov r2, r1, asr #0xc
	mov r1, #0x4000
	bl NNS_SndPlayerSetTrackVolume
	ldr r1, [r5, #0x594]
	ldr r0, =gBGMHandle
	mov r2, r1, asr #0xc
	ldr r1, =0x00008220
	rsb r2, r2, #0x7f
	bl NNS_SndPlayerSetTrackVolume
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// picks the robot's next attack
NONMATCH_FUNC void BossFStage__ChooseAction(BossFStage *work)
{
#ifdef NON_MATCHING
    if ((work->flags & BOSSFSTAGE_FLAG_NO_ACTIONS) != 0)
        return;

    if ((work->flags & BOSSFSTAGE_FLAG_SHIPLIGHTS) != 0)
        BossFStage__ChooseActionLit(work);
    else
        BossFStage__ChooseActionUnlit(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x384]
	tst r1, #0x10
	ldmneia sp!, {r3, pc}
	tst r1, #1
	beq _021694B0
	bl BossFStage__ChooseActionLit
	ldmia sp!, {r3, pc}
_021694B0:
	bl BossFStage__ChooseActionUnlit
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// while the ship's lights shine
NONMATCH_FUNC void BossFStage__ChooseActionLit(BossFStage *work)
{
#ifdef NON_MATCHING
    StageTask *cannonA  = &work->shipCannon[0]->objWork;
    GameObjectTask *boss = work->boss;

    if (cannonA->state == (StageTaskState)BossFShipCannon__State_Shoot || work->shipCannon[1]->objWork.state == (StageTaskState)BossFShipCannon__State_Shoot
        || cannonA->state == (StageTaskState)BossFShipCannon__State_Stunned || work->shipCannon[1]->objWork.state == (StageTaskState)BossFShipCannon__State_Stunned)
    {
        work->action = BOSSF_ACTION_NONE;
        return;
    }

    BossFWorker *worker = GetStageTaskWorker(&boss->objWork, BossFWorker);

    if ((gPlayer->playerFlag & PLAYER_FLAG_DISABLE_INPUT_READ) != 0 || gPlayer->objWork.position.z != 0)
    {
        work->action = BOSSF_ACTION_NONE;
        return;
    }

    if (boss->objWork.state == (StageTaskState)BossF__State_Idle)
    {
        work->action = BOSSF_ACTION_NONE;

        if (work->shotTimer != 0)
        {
            StageTask *shot = NULL;
            for (u16 i = 0; i < BOSSF_SHOT_SLOTS; i++)
            {
                if (worker->shots[i] != NULL)
                    shot = worker->shots[i];
            }

            work->shotTimer--;
            if (shot == NULL)
                work->shotTimer = 0;
            return;
        }

        if (work->actionDelay != 0)
            work->actionDelay--;
    }

    if (work->actionDelay != 0)
        return;

    if (work->phase == 0)
    {
        work->action = BossF__sFirstActions[mtMathRandRepeat(4)];
        if (work->lastAction == work->action)
            work->action = BossF__sFirstActions[mtMathRandRepeat(4)];
    }
    else
    {
        work->action = BossF__sActionsA[mtMathRandRepeat(16)];
        if (work->lastAction == work->action)
            work->action = BossF__sActionsA[mtMathRandRepeat(16)];
    }

    work->actionCountA++;
    work->actionDelay = BOSSF_ACTION_DELAY;

    u16 count = work->actionCountA;
    if (count > 5)
    {
        work->action = BOSSF_ACTION_REST_LIT;
    }
    else if (count > 3)
    {
        if (mtMathRandRepeat(4) == 0)
            work->action = BOSSF_ACTION_REST_LIT;
    }
    else if (count > 2)
    {
        if (mtMathRandRepeat(8) == 0)
            work->action = BOSSF_ACTION_REST_LIT;
    }

    if (worker->actionCount > 5)
        work->action = BOSSF_ACTION_SHOTS;

    if (work->queuedAction != 0)
    {
        work->action       = work->queuedAction;
        work->queuedAction = 0;
        work->actionCountA--;
    }

    if (work->phase == 0)
        work->actionCountA = 0;

    if (work->action == BOSSF_ACTION_SHOTS)
    {
        work->shotTimer     = BOSSF_SHOT_TIMER;
        worker->actionCount = 0;

        if (work->phase >= 3)
        {
            work->queuedAction = BossF__sFollowUpActions[mtMathRandRepeat(4)];
            work->shotTimer    = 0;
            work->actionDelay  = 1;
        }
    }

    if (work->action < BOSSF_ACTION_COUNT)
    {
        work->lastAction = work->action;
        if (work->action != BOSSF_ACTION_SHOTS)
            worker->actionCount++;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	ldr r2, [r0, #0x370]
	ldr r7, [r0, #0x36c]
	ldr r5, [r2, #0xf4]
	ldr r4, =BossFShipCannon__State_Shoot
	ldr r1, =gPlayer
	cmp r5, r4
	ldrne r2, [r0, #0x374]
	ldr r6, [r1, #0]
	ldrne r3, [r2, #0xf4]
	ldr ip, [r7, #0x124]
	cmpne r3, r4
	ldrne r2, =BossFShipCannon__State_Stunned
	mov r1, #0
	cmpne r5, r2
	cmpne r3, r2
	bne _0216950C
	add r0, r0, #0x500
	mov r1, #0
	strh r1, [r0, #0x3a]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0216950C:
	ldr r2, [r6, #0x5d8]
	tst r2, #0x200000
	ldreq r2, [r6, #0x4c]
	cmpeq r2, #0
	beq _02169530
	add r0, r0, #0x500
	mov r1, #0
	strh r1, [r0, #0x3a]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02169530:
	ldr r3, [r7, #0xf4]
	ldr r2, =BossF__State_Idle
	cmp r3, r2
	bne _021695AC
	add r2, r0, #0x500
	strh r1, [r2, #0x3a]
	ldrh r3, [r2, #0x42]
	cmp r3, #0
	beq _0216959C
	mov r3, r1
_02169558:
	add r2, ip, r3, lsl #2
	ldr r2, [r2, #0x10]
	cmp r2, #0
	movne r1, r2
	add r2, r3, #1
	mov r2, r2, lsl #0x10
	mov r3, r2, lsr #0x10
	cmp r3, #4
	blo _02169558
	add r0, r0, #0x500
	ldrh r2, [r0, #0x42]
	cmp r1, #0
	sub r1, r2, #1
	strh r1, [r0, #0x42]
	moveq r1, #0
	streqh r1, [r0, #0x42]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0216959C:
	ldrh r1, [r2, #0x40]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r2, #0x40]
_021695AC:
	add r1, r0, #0x500
	ldrh r2, [r1, #0x40]
	cmp r2, #0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	ldrh r2, [r1, #0x36]
	cmp r2, #0
	bne _02169638
	ldr r6, =_mt_math_rand
	ldr r4, =0x00196225
	ldr r7, [r6, #0]
	ldr r5, =0x3C6EF35F
	ldr r2, =BossF__sFirstActions
	mla r3, r7, r4, r5
	mov r7, r3, lsr #0x10
	mov lr, r7, lsl #0x10
	mov r7, lr, lsr #0x10
	mov r7, r7, lsl #0x1e
	mov r7, r7, lsr #0x1d
	ldrh r7, [r2, r7]
	str r3, [r6]
	strh r7, [r1, #0x3a]
	ldrh r3, [r1, #0x3e]
	cmp r3, r7
	bne _021696A4
	ldr r3, [r6, #0]
	mla r4, r3, r4, r5
	mov r3, r4, lsr #0x10
	mov r3, r3, lsl #0x10
	mov r3, r3, lsr #0x10
	mov r3, r3, lsl #0x1e
	mov r3, r3, lsr #0x1d
	ldrh r2, [r2, r3]
	str r4, [r6]
	strh r2, [r1, #0x3a]
	b _021696A4
_02169638:
	ldr r6, =_mt_math_rand
	ldr lr, =0x00196225
	ldr r5, [r6, #0]
	ldr r4, =0x3C6EF35F
	ldr r2, =BossF__sActionsA
	mla r3, r5, lr, r4
	mov r5, r3, lsr #0x10
	mov r5, r5, lsl #0x10
	mov r5, r5, lsr #0x10
	mov r5, r5, lsl #0x1c
	mov r5, r5, lsr #0x1b
	ldrh r5, [r2, r5]
	str r3, [r6]
	strh r5, [r1, #0x3a]
	ldrh r3, [r1, #0x3e]
	cmp r3, r5
	bne _021696A4
	ldr r3, [r6, #0]
	mla r4, r3, lr, r4
	mov r3, r4, lsr #0x10
	mov r3, r3, lsl #0x10
	mov r3, r3, lsr #0x10
	mov r3, r3, lsl #0x1c
	mov r3, r3, lsr #0x1b
	ldrh r2, [r2, r3]
	str r4, [r6]
	strh r2, [r1, #0x3a]
_021696A4:
	add r3, r0, #0x500
	ldrh r2, [r3, #0x44]
	mov r1, #0x3c
	add r2, r2, #1
	strh r2, [r3, #0x44]
	strh r1, [r3, #0x40]
	ldrh r1, [r3, #0x44]
	cmp r1, #5
	movhi r1, #8
	strhih r1, [r3, #0x3a]
	bhi _02169744
	cmp r1, #3
	bls _0216970C
	ldr r4, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r5, [r4, #0]
	ldr r2, =0x3C6EF35F
	mla r2, r5, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	tst r1, #3
	str r2, [r4]
	moveq r1, #8
	streqh r1, [r3, #0x3a]
	b _02169744
_0216970C:
	cmp r1, #2
	bls _02169744
	ldr r4, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r5, [r4, #0]
	ldr r2, =0x3C6EF35F
	mla r2, r5, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	tst r1, #7
	str r2, [r4]
	moveq r1, #8
	streqh r1, [r3, #0x3a]
_02169744:
	add r1, ip, #0x100
	ldrh r1, [r1, #0x8c]
	cmp r1, #5
	addhi r1, r0, #0x500
	movhi r2, #1
	strhih r2, [r1, #0x3a]
	add r1, r0, #0x500
	ldrh r2, [r1, #0x3c]
	cmp r2, #0
	beq _02169784
	strh r2, [r1, #0x3a]
	mov r2, #0
	strh r2, [r1, #0x3c]
	ldrh r2, [r1, #0x44]
	sub r2, r2, #1
	strh r2, [r1, #0x44]
_02169784:
	add r1, r0, #0x500
	ldrh r2, [r1, #0x36]
	add lr, r0, #0x500
	cmp r2, #0
	moveq r2, #0
	streqh r2, [r1, #0x44]
	ldrh r1, [lr, #0x3a]
	cmp r1, #1
	bne _0216980C
	mov r1, #0xf0
	strh r1, [lr, #0x42]
	add r2, ip, #0x100
	mov r1, #0
	strh r1, [r2, #0x8c]
	ldrh r2, [lr, #0x36]
	cmp r2, #3
	blo _0216980C
	ldr r4, =_mt_math_rand
	ldr r2, =0x00196225
	ldr r6, [r4, #0]
	ldr r3, =0x3C6EF35F
	ldr r5, =BossF__sFollowUpActions
	mla r7, r6, r2, r3
	mov r2, r7, lsr #0x10
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	mov r2, r2, lsl #0x1e
	mov r2, r2, lsr #0x1d
	ldrh r3, [r5, r2]
	str r7, [r4]
	mov r2, #1
	strh r3, [lr, #0x3c]
	strh r1, [lr, #0x42]
	strh r2, [lr, #0x40]
_0216980C:
	add r0, r0, #0x500
	ldrh r1, [r0, #0x3a]
	cmp r1, #7
	ldmhsia sp!, {r3, r4, r5, r6, r7, pc}
	strh r1, [r0, #0x3e]
	ldrh r0, [r0, #0x3a]
	cmp r0, #1
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	add r0, ip, #0x100
	ldrh r1, [r0, #0x8c]
	add r1, r1, #1
	strh r1, [r0, #0x8c]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// while they don't
NONMATCH_FUNC void BossFStage__ChooseActionUnlit(BossFStage *work)
{
#ifdef NON_MATCHING
    StageTask *cannonA   = &work->shipCannon[0]->objWork;
    GameObjectTask *boss = work->boss;
    BossFWorker *worker  = GetStageTaskWorker(&boss->objWork, BossFWorker);

    if (cannonA->state == (StageTaskState)BossFShipCannon__State_Shoot || work->shipCannon[1]->objWork.state == (StageTaskState)BossFShipCannon__State_Shoot
        || cannonA->state == (StageTaskState)BossFShipCannon__State_Stunned || work->shipCannon[1]->objWork.state == (StageTaskState)BossFShipCannon__State_Stunned)
    {
        work->actionCountB = 0;
        work->action       = BOSSF_ACTION_REST_UNLIT;
        return;
    }

    if ((gPlayer->playerFlag & PLAYER_FLAG_DISABLE_INPUT_READ) != 0 || gPlayer->objWork.position.z != 0)
    {
        work->action = BOSSF_ACTION_REST_UNLIT;
        return;
    }

    if (boss->objWork.state == (StageTaskState)BossF__State_Idle)
    {
        work->action = BOSSF_ACTION_NONE;
        if (work->actionDelay != 0)
            work->actionDelay--;
    }

    if (work->actionDelay != 0)
        return;

    work->action = BossF__sActionsB[mtMathRandRepeat(16)];
    if (work->lastAction == work->action)
        work->action = BossF__sActionsB[mtMathRandRepeat(16)];

    work->actionCountB++;
    work->actionDelay = BOSSF_ACTION_DELAY;

    u16 count = work->actionCountB;
    if (count > 5 || worker->actionCount > 8)
    {
        work->action = BOSSF_ACTION_REST_UNLIT;
    }
    else if (count > 4)
    {
        if (mtMathRandRepeat(4) == 0)
            work->action = BOSSF_ACTION_REST_UNLIT;
    }
    else if (count > 3)
    {
        if (mtMathRandRepeat(8) == 0)
            work->action = BOSSF_ACTION_REST_UNLIT;
    }
    else if (count > 2)
    {
        if (mtMathRandRepeat(16) == 0)
            work->action = BOSSF_ACTION_REST_UNLIT;
    }

    if (work->action == BOSSF_ACTION_REST_UNLIT)
        work->actionCountB = 0;

    if (work->action != BOSSF_ACTION_REST_UNLIT)
        work->actionCountA = 0;

    if (work->action < BOSSF_ACTION_COUNT)
    {
        work->lastAction = work->action;
        if (work->action != BOSSF_ACTION_SHOTS)
            worker->actionCount++;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r2, [r0, #0x370]
	ldr r1, =gPlayer
	ldr r5, [r2, #0xf4]
	ldr r4, =BossFShipCannon__State_Shoot
	ldr r6, [r1, #0]
	cmp r5, r4
	ldrne r1, [r0, #0x374]
	ldr ip, [r0, #0x36c]
	ldrne r2, [r1, #0xf4]
	ldr r3, [ip, #0x124]
	cmpne r2, r4
	ldrne r1, =BossFShipCannon__State_Stunned
	cmpne r5, r1
	cmpne r2, r1
	bne _021698C0
	add r0, r0, #0x500
	mov r1, #0
	strh r1, [r0, #0x46]
	mov r1, #7
	strh r1, [r0, #0x3a]
	ldmia sp!, {r4, r5, r6, pc}
_021698C0:
	ldr r1, [r6, #0x5d8]
	tst r1, #0x200000
	ldreq r1, [r6, #0x4c]
	cmpeq r1, #0
	beq _021698E4
	add r0, r0, #0x500
	mov r1, #7
	strh r1, [r0, #0x3a]
	ldmia sp!, {r4, r5, r6, pc}
_021698E4:
	ldr r2, [ip, #0xf4]
	ldr r1, =BossF__State_Idle
	cmp r2, r1
	bne _02169910
	add r1, r0, #0x500
	mov r2, #0
	strh r2, [r1, #0x3a]
	ldrh r2, [r1, #0x40]
	cmp r2, #0
	subne r2, r2, #1
	strneh r2, [r1, #0x40]
_02169910:
	add r5, r0, #0x500
	ldrh r1, [r5, #0x40]
	cmp r1, #0
	ldmneia sp!, {r4, r5, r6, pc}
	ldr r6, =_mt_math_rand
	ldr ip, =0x00196225
	ldr r4, [r6, #0]
	ldr lr, =0x3C6EF35F
	ldr r1, =BossF__sActionsB
	mla r2, r4, ip, lr
	mov r4, r2, lsr #0x10
	mov r4, r4, lsl #0x10
	mov r4, r4, lsr #0x10
	mov r4, r4, lsl #0x1c
	mov r4, r4, lsr #0x1b
	ldrh r4, [r1, r4]
	str r2, [r6]
	strh r4, [r5, #0x3a]
	ldrh r2, [r5, #0x3e]
	cmp r2, r4
	bne _0216998C
	ldr r2, [r6, #0]
	mla r4, r2, ip, lr
	mov r2, r4, lsr #0x10
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	mov r2, r2, lsl #0x1c
	mov r2, r2, lsr #0x1b
	ldrh r1, [r1, r2]
	str r4, [r6]
	strh r1, [r5, #0x3a]
_0216998C:
	add ip, r0, #0x500
	ldrh r2, [ip, #0x46]
	mov r1, #0x3c
	add r2, r2, #1
	strh r2, [ip, #0x46]
	strh r1, [ip, #0x40]
	ldrh r2, [ip, #0x46]
	cmp r2, #5
	addls r1, r3, #0x100
	ldrlsh r1, [r1, #0x8c]
	cmpls r1, #8
	bls _021699CC
	add r1, r0, #0x500
	mov r2, #7
	strh r2, [r1, #0x3a]
	b _02169A7C
_021699CC:
	cmp r2, #4
	bls _02169A08
	ldr r4, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r5, [r4, #0]
	ldr r2, =0x3C6EF35F
	mla r2, r5, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	tst r1, #3
	str r2, [r4]
	moveq r1, #7
	streqh r1, [ip, #0x3a]
	b _02169A7C
_02169A08:
	cmp r2, #3
	bls _02169A44
	ldr r4, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r5, [r4, #0]
	ldr r2, =0x3C6EF35F
	mla r2, r5, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	tst r1, #7
	str r2, [r4]
	moveq r1, #7
	streqh r1, [ip, #0x3a]
	b _02169A7C
_02169A44:
	cmp r2, #2
	bls _02169A7C
	ldr r4, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r5, [r4, #0]
	ldr r2, =0x3C6EF35F
	mla r2, r5, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	tst r1, #0xf
	str r2, [r4]
	moveq r1, #7
	streqh r1, [ip, #0x3a]
_02169A7C:
	add r1, r0, #0x500
	ldrh r2, [r1, #0x3a]
	cmp r2, #7
	moveq r2, #0
	streqh r2, [r1, #0x46]
	add r1, r0, #0x500
	ldrh r2, [r1, #0x3a]
	add r0, r0, #0x500
	cmp r2, #7
	movne r2, #0
	strneh r2, [r1, #0x44]
	ldrh r1, [r0, #0x3a]
	cmp r1, #7
	ldmhsia sp!, {r4, r5, r6, pc}
	strh r1, [r0, #0x3e]
	ldrh r0, [r0, #0x3a]
	cmp r0, #1
	ldmeqia sp!, {r4, r5, r6, pc}
	add r0, r3, #0x100
	ldrh r1, [r0, #0x8c]
	add r1, r1, #1
	strh r1, [r0, #0x8c]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// calls a ship cannon to fire at the player now and then, and keeps the player in the ship's part not being fired
NONMATCH_FUNC void BossFStage__HandleShipCannons(BossFStage *work)
{
#ifdef NON_MATCHING
    Player *player      = gPlayer;
    BossFWorker *worker = GetStageTaskWorker(&work->boss->objWork, BossFWorker);

    if ((work->flags & BOSSFSTAGE_FLAG_NO_ACTIONS) != 0)
        work->flags &= ~(BOSSFSTAGE_FLAG_CANNON_A | BOSSFSTAGE_FLAG_CANNON_B);

    if ((work->flags & BOSSFSTAGE_FLAG_CANNON_A) != 0 && work->shipCannon[0]->objWork.state == (StageTaskState)BossFShipCannon__State_Hidden)
    {
        work->flags &= ~BOSSFSTAGE_FLAG_CANNON_A;
        work->cannonDelayA = BOSSF_CANNON_DELAY;
    }

    if ((work->flags & BOSSFSTAGE_FLAG_CANNON_B) != 0 && work->shipCannon[1]->objWork.state == (StageTaskState)BossFShipCannon__State_Hidden)
    {
        work->flags &= ~BOSSFSTAGE_FLAG_CANNON_B;
        work->cannonDelayB = BOSSF_CANNON_DELAY;
    }

    BOOL busyA     = FALSE;
    BOOL busyB     = FALSE;
    Player *p      = gPlayer;
    u32 flags      = work->flags;

    if ((flags & BOSSFSTAGE_FLAG_CANNON_A) != 0)
    {
        StageTaskState state = work->shipCannon[0]->objWork.state;
        if (state != (StageTaskState)BossFShipCannon__State_Hidden && state != (StageTaskState)BossFShipCannon__State_WaitPlayer)
            busyA = TRUE;
    }

    if ((flags & BOSSFSTAGE_FLAG_CANNON_B) != 0)
    {
        StageTaskState state = work->shipCannon[1]->objWork.state;
        if (state != (StageTaskState)BossFShipCannon__State_Hidden && state != (StageTaskState)BossFShipCannon__State_WaitPlayer)
            busyB = TRUE;
    }

    if (busyA && busyB)
    {
        p->objWork.flag &= ~1;
    }
    else
    {
        p->objWork.flag |= 1;

        if (busyA && p->objWork.position.x < BOSSF_ARENA_CENTER)
            p->objWork.flag &= ~1;

        if (busyB && p->objWork.position.x > BOSSF_ARENA_CENTER)
            p->objWork.flag &= ~1;
    }

    if ((work->flags & BOSSFSTAGE_FLAG_NO_ACTIONS) != 0)
        return;

    if (work->attackDelay != 0)
        work->attackDelay--;
    if (work->cannonDelayA != 0)
        work->cannonDelayA--;
    if (work->cannonDelayB != 0)
        work->cannonDelayB--;

    if (work->phase < 2 && (work->flags & (BOSSFSTAGE_FLAG_CANNON_A | BOSSFSTAGE_FLAG_CANNON_B)) != 0)
        return;

    StageTask *shot = NULL;
    for (u16 i = 0; i < BOSSF_SHOT_SLOTS; i++)
    {
        if (worker->shots[i] != NULL)
            shot = worker->shots[i];
    }

    if (work->attackDelay != 0 || shot != NULL || (player->playerFlag & PLAYER_FLAG_DISABLE_INPUT_READ) != 0 || player->objWork.position.z != 0)
    {
        if (player->objWork.position.z != 0)
            work->attackDelay = 100;
        return;
    }

    if (work->attackStreak < 3 && mtMathRandRepeat(2))
    {
        work->attackStreak++;
    }
    else
    {
        BOOL cannonA;
        if ((work->flags & BOSSFSTAGE_FLAG_CANNON_A) != 0)
            cannonA = FALSE;
        else if ((work->flags & BOSSFSTAGE_FLAG_CANNON_B) != 0)
            cannonA = TRUE;
        else
            cannonA = mtMathRandRepeat(2);

        if (cannonA)
        {
            if (work->cannonDelayA == 0)
            {
                work->flags |= BOSSFSTAGE_FLAG_CANNON_A;
                work->attackStreak = 0;
            }
        }
        else
        {
            if (work->cannonDelayB == 0)
            {
                work->flags |= BOSSFSTAGE_FLAG_CANNON_B;
                work->attackStreak = 0;
            }
        }
    }

    work->attackDelay = 90;
    work->attackDelay = 90 - 10 * work->phase;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	ldr r1, =gPlayer
	ldr r3, [r0, #0x384]
	ldr r2, [r0, #0x36c]
	ldr r4, [r1, #0]
	ldr r1, [r2, #0x124]
	tst r3, #0x10
	bicne r3, r3, #6
	strne r3, [r0, #0x384]
	ldr r6, [r0, #0x384]
	mov r2, #0
	tst r6, #2
	beq _02169B54
	ldr r5, [r0, #0x370]
	ldr r3, =BossFShipCannon__State_Hidden
	ldr r5, [r5, #0xf4]
	cmp r5, r3
	bne _02169B54
	bic r3, r6, #2
	str r3, [r0, #0x384]
	add r3, r0, #0x500
	mov r5, #0xb4
	strh r5, [r3, #0x4a]
_02169B54:
	ldr r6, [r0, #0x384]
	tst r6, #4
	beq _02169B88
	ldr r5, [r0, #0x374]
	ldr r3, =BossFShipCannon__State_Hidden
	ldr r5, [r5, #0xf4]
	cmp r5, r3
	bne _02169B88
	bic r3, r6, #4
	str r3, [r0, #0x384]
	add r3, r0, #0x500
	mov r5, #0xb4
	strh r5, [r3, #0x48]
_02169B88:
	ldr r7, [r0, #0x384]
	ldr r3, =gPlayer
	mov ip, #0
	mov lr, ip
	tst r7, #2
	ldr r3, [r3, #0]
	beq _02169BC0
	ldr r6, [r0, #0x370]
	ldr r5, =BossFShipCannon__State_Hidden
	ldr r6, [r6, #0xf4]
	cmp r6, r5
	ldrne r5, =BossFShipCannon__State_WaitPlayer
	cmpne r6, r5
	movne ip, #1
_02169BC0:
	tst r7, #4
	beq _02169BE4
	ldr r6, [r0, #0x374]
	ldr r5, =BossFShipCannon__State_Hidden
	ldr r6, [r6, #0xf4]
	cmp r6, r5
	ldrne r5, =BossFShipCannon__State_WaitPlayer
	cmpne r6, r5
	movne lr, #1
_02169BE4:
	cmp ip, #0
	cmpne lr, #0
	ldr r5, [r3, #0x18]
	beq _02169C00
	bic r5, r5, #1
	str r5, [r3, #0x18]
	b _02169C40
_02169C00:
	orr r5, r5, #1
	cmp ip, #0
	str r5, [r3, #0x18]
	beq _02169C24
	ldr ip, [r3, #0x44]
	cmp ip, #0x178000
	ldrlt ip, [r3, #0x18]
	biclt ip, ip, #1
	strlt ip, [r3, #0x18]
_02169C24:
	cmp lr, #0
	beq _02169C40
	ldr ip, [r3, #0x44]
	cmp ip, #0x178000
	ldrgt ip, [r3, #0x18]
	bicgt ip, ip, #1
	strgt ip, [r3, #0x18]
_02169C40:
	ldr r3, [r0, #0x384]
	tst r3, #0x10
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	add r3, r0, #0x500
	ldrsh ip, [r3, #0x4c]
	cmp ip, #0
	subne ip, ip, #1
	strneh ip, [r3, #0x4c]
	add r3, r0, #0x500
	ldrsh ip, [r3, #0x4a]
	cmp ip, #0
	subne ip, ip, #1
	strneh ip, [r3, #0x4a]
	add r3, r0, #0x500
	ldrsh ip, [r3, #0x48]
	cmp ip, #0
	subne ip, ip, #1
	strneh ip, [r3, #0x48]
	add r3, r0, #0x500
	ldrh r3, [r3, #0x36]
	cmp r3, #2
	bhs _02169CA4
	ldr r3, [r0, #0x384]
	tst r3, #6
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
_02169CA4:
	mov r5, #0
_02169CA8:
	add r3, r1, r5, lsl #2
	ldr r3, [r3, #0x10]
	cmp r3, #0
	movne r2, r3
	add r3, r5, #1
	mov r3, r3, lsl #0x10
	mov r5, r3, lsr #0x10
	cmp r5, #4
	blo _02169CA8
	add r3, r0, #0x500
	ldrsh r1, [r3, #0x4c]
	cmp r1, #0
	cmpeq r2, #0
	bne _02169CF4
	ldr r1, [r4, #0x5d8]
	tst r1, #0x200000
	ldreq r1, [r4, #0x4c]
	cmpeq r1, #0
	beq _02169D0C
_02169CF4:
	ldr r1, [r4, #0x4c]
	cmp r1, #0
	addne r0, r0, #0x500
	movne r1, #0x64
	strneh r1, [r0, #0x4c]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02169D0C:
	ldrsh r1, [r3, #0x4e]
	cmp r1, #3
	bge _02169D44
	ldr r4, =_mt_math_rand
	ldr r1, =0x00196225
	ldr ip, [r4]
	ldr r2, =0x3C6EF35F
	mla r2, ip, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	str r2, [r4]
	tst r1, #1
	bne _02169DDC
_02169D44:
	ldr r1, [r0, #0x384]
	tst r1, #2
	movne r1, #0
	bne _02169D88
	tst r1, #4
	movne r1, #1
	bne _02169D88
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r4, [r3, #0]
	ldr r2, =0x3C6EF35F
	mla r2, r4, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	and r1, r1, #1
	str r2, [r3]
_02169D88:
	cmp r1, #0
	add r1, r0, #0x500
	beq _02169DB8
	ldrsh r2, [r1, #0x4a]
	cmp r2, #0
	bne _02169DE8
	ldr r3, [r0, #0x384]
	mov r2, #0
	orr r3, r3, #2
	str r3, [r0, #0x384]
	strh r2, [r1, #0x4e]
	b _02169DE8
_02169DB8:
	ldrsh r2, [r1, #0x48]
	cmp r2, #0
	bne _02169DE8
	ldr r3, [r0, #0x384]
	mov r2, #0
	orr r3, r3, #4
	str r3, [r0, #0x384]
	strh r2, [r1, #0x4e]
	b _02169DE8
_02169DDC:
	ldrsh r1, [r3, #0x4e]
	add r1, r1, #1
	strh r1, [r3, #0x4e]
_02169DE8:
	mov r3, #0x5a
	add r1, r0, #0x500
	strh r3, [r1, #0x4c]
	ldrh r2, [r1, #0x36]
	sub r0, r3, #0x64
	mla r0, r2, r0, r3
	strh r0, [r1, #0x4c]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFStage__GetBackground(BossFAssets *assets)
{
#ifdef NON_MATCHING
    assets->background = MapFarSys__GetAsset();
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl MapFarSys__GetAsset
	str r0, [r4]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// which of the screens a light of the ship is drawn on
NONMATCH_FUNC void BossFShipLight__HandleVisibility(StageTask *work, BOOL flip)
{
#ifdef NON_MATCHING
    BossFStage *stage = TaskGetWork(BossFStage__Singleton, BossFStage);

    if (stage->stageState == BossFStage__StageState_WaitTitleCard)
    {
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        return;
    }

    if (flip == FALSE)
    {
        if (SwapBuffer3D_GetPrimaryScreen() != 0)
            work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        else
            work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    }
    else
    {
        if (SwapBuffer3D_GetPrimaryScreen() != 0)
            work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
        else
            work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r2, =BossFStage__Singleton
	mov r4, r0
	ldr r0, [r2, #0]
	mov r5, r1
	bl GetTaskWork_
	ldr r1, [r0, #0x378]
	ldr r0, =BossFStage__StageState_WaitTitleCard
	cmp r1, r0
	bne _02169E6C
	ldr r0, [r4, #0x20]
	bic r0, r0, #0x20
	str r0, [r4, #0x20]
	ldmia sp!, {r3, r4, r5, pc}
_02169E6C:
	cmp r5, #0
	bne _02169E94
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	ldr r0, [r4, #0x20]
	bicne r0, r0, #0x20
	strne r0, [r4, #0x20]
	orreq r0, r0, #0x20
	streq r0, [r4, #0x20]
	ldmia sp!, {r3, r4, r5, pc}
_02169E94:
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	ldr r0, [r4, #0x20]
	orrne r0, r0, #0x20
	strne r0, [r4, #0x20]
	biceq r0, r0, #0x20
	streq r0, [r4, #0x20]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFStage__GetWeakPointPosition(VecFx32 *position)
{
#ifdef NON_MATCHING
    BossFStage *stage   = TaskGetWork(BossFStage__Singleton, BossFStage);
    BossFWorker *worker = GetStageTaskWorker(&stage->boss->objWork, BossFWorker);

    position->x = worker->weakPosition.x;
    position->y = -worker->weakPosition.y;
    position->z = worker->weakPosition.z;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =BossFStage__Singleton
	mov r4, r0
	ldr r0, [r1, #0]
	bl GetTaskWork_
	ldr r0, [r0, #0x36c]
	ldr r0, [r0, #0x124]
	ldr r1, [r0, #0x210]
	ldr r2, [r0, #0x214]
	ldr r0, [r0, #0x20c]
	rsb r1, r1, #0
	stmia r4, {r0, r1, r2}
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// stops the lights where they are, a little brighter in red
NONMATCH_FUNC void BossFStage__DarkenLights(void)
{
#ifdef NON_MATCHING
    BossFStage *stage = TaskGetWork(BossFStage__Singleton, BossFStage);

    stage->flags |= BOSSFSTAGE_FLAG_DARK;
    stage->lights.brightness = stage->brightnessTarget >> 12;
    BossHelpers__ProcessLights(&stage->lights);

    for (u16 i = 0; i < 3; i++)
    {
        stage->lights.initialLights[i].color = ObjDraw__TintColor(stage->lights.initialLights[i].color, 5, 0, -4);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	ldr r0, =BossFStage__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r7, r0
	ldr r0, [r7, #0x384]
	add r1, r7, #0x500
	orr r0, r0, #0x100
	str r0, [r7, #0x384]
	ldr r2, [r7, #0x590]
	add r0, r7, #0x550
	mov r2, r2, asr #0xc
	strh r2, [r1, #0x80]
	bl BossHelpers__ProcessLights
	mov r8, #0
	mov r6, #5
	mov r5, r8
	mvn r4, #3
_02169F3C:
	add r0, r7, r8, lsl #3
	add r0, r0, #0x500
	ldrh r0, [r0, #0x6e]
	mov r1, r6
	mov r2, r5
	mov r3, r4
	bl ObjDraw__TintColor
	add r1, r8, #1
	add r3, r7, r8, lsl #3
	mov r2, r1, lsl #0x10
	add r1, r3, #0x500
	mov r8, r2, lsr #0x10
	strh r0, [r1, #0x6e]
	cmp r8, #3
	blo _02169F3C
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// the phase the robot's health is in, 0 to 3
NONMATCH_FUNC u16 BossFStage__GetPhase(void)
{
#ifdef NON_MATCHING
    BossFStage *stage   = TaskGetWork(BossFStage__Singleton, BossFStage);
    const s16 *healths = BossF__sPhaseHealth;

    if (gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
        healths = BossF__sPhaseHealthMission;

    u16 i;
    for (i = 0; i < BOSSF_PHASE_COUNT; i++)
    {
        if (healths[i] <= stage->health)
            break;
    }

    return i;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r0, =BossFStage__Singleton
	ldr r4, =BossF__sPhaseHealth
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =gameState
	add r0, r0, #0x300
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r1, [r1, #0x70]
	ldrsh r2, [r0, #0x7c]
	cmpeq r1, #0xf
	ldreq r4, =BossF__sPhaseHealthMission
	mov r0, #0
_02169FB8:
	mov r1, r0, lsl #1
	ldrsh r1, [r4, r1]
	cmp r1, r2
	ldmleia sp!, {r4, pc}
	add r0, r0, #1
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #4
	blo _02169FB8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFStage__SetCameraAngle(u16 angle)
{
#ifdef NON_MATCHING
    BossFStage *stage  = TaskGetWork(BossFStage__Singleton, BossFStage);
    stage->cameraAngle = angle;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =BossFStage__Singleton
	mov r4, r0
	ldr r0, [r1, #0]
	bl GetTaskWork_
	add r0, r0, #0x500
	strh r4, [r0, #0x34]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFStage__SetCameraDistance(fx32 distance)
{
#ifdef NON_MATCHING
    BossFStage *stage     = TaskGetWork(BossFStage__Singleton, BossFStage);
    stage->cameraDistance = distance;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =BossFStage__Singleton
	mov r4, r0
	ldr r0, [r1, #0]
	bl GetTaskWork_
	str r4, [r0, #0x530]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFStage__SetCameraHeight(fx32 height)
{
#ifdef NON_MATCHING
    BossFStage *stage         = TaskGetWork(BossFStage__Singleton, BossFStage);
    stage->cameraHeightTarget = height;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =BossFStage__Singleton
	mov r4, r0
	ldr r0, [r1, #0]
	bl GetTaskWork_
	str r4, [r0, #0x524]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC u16 BossFStage__GetBodyDamage(void)
{
#ifdef NON_MATCHING
    return BossF__sBodyDamage[gameState.difficulty];
#else
    // clang-format off
	ldr r0, =gameState
	ldr r1, =BossF__sBodyDamage
	ldr r0, [r0, #0x18]
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC s32 BossFStage__GetHeadDamage(void)
{
#ifdef NON_MATCHING
    return BossF__sHeadDamage[gameState.difficulty];
#else
    // clang-format off
	ldr r0, =gameState
	ldr r1, =BossF__sHeadDamage
	ldr r0, [r0, #0x18]
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC u16 BossFStage__GetCannonDamage(void)
{
#ifdef NON_MATCHING
    return BossF__sCannonDamage[gameState.difficulty];
#else
    // clang-format off
	ldr r0, =gameState
	ldr r1, =BossF__sCannonDamage
	ldr r0, [r0, #0x18]
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC u16 BossFStage__GetArmDamage(void)
{
#ifdef NON_MATCHING
    return BossF__sArmDamage[gameState.difficulty];
#else
    // clang-format off
	ldr r0, =gameState
	ldr r1, =BossF__sArmDamage
	ldr r0, [r0, #0x18]
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	bx lr
// clang-format on
#endif
}

// takes the player out of play after a blow
NONMATCH_FUNC void BossFStage__LockPlayer(void)
{
#ifdef NON_MATCHING
    gPlayer->playerFlag |= PLAYER_FLAG_DISABLE_HOMING_ATTACK;
    gPlayer->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_CHANGE;
    gPlayer->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_PRECISE_FLOOR_CHECKS;
    gPlayer->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS;
#else
    // clang-format off
	ldr r0, =gPlayer
	ldr r2, [r0, #0]
	ldr r1, [r2, #0x5d8]
	orr r1, r1, #0x40
	str r1, [r2, #0x5d8]
	ldr r2, [r0, #0]
	ldr r1, [r2, #0x5d8]
	orr r1, r1, #0x400000
	str r1, [r2, #0x5d8]
	ldr r2, [r0, #0]
	ldr r1, [r2, #0x1c]
	bic r1, r1, #0x200000
	str r1, [r2, #0x1c]
	ldr r1, [r0, #0]
	ldr r0, [r1, #0x1c]
	orr r0, r0, #0x200
	str r0, [r1, #0x1c]
	bx lr
// clang-format on
#endif
}

// sets up the two cameras, the background and the blending of the screens
NONMATCH_FUNC void BossFStage__StageState_Init(BossFStage *work)
{
#ifdef NON_MATCHING
    VecFx32 camUp = { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(1.0), FLOAT_TO_FX32(0.0) };

    BossArena__SetType(BOSSARENA_TYPE_4);
    BossArena__SetField35C(0x1555);

    ProjectionDisplayConfig projection;
    MI_CpuClear8(&projection, sizeof(projection));
    projection.fov         = 0x0E38;
    projection.nearPlane   = FLOAT_TO_FX32(1.0);
    projection.farPlane    = FLOAT_TO_FX32(2048.0);
    projection.aspectRatio = 0x1555;
    projection.scaleW      = 0xCCC;

    BossArenaCamera *cameraA = BossArena__GetCamera(1);
    BossArena__SetCameraType(cameraA, BOSSARENACAMERA_TYPE_0);
    BossArena__SetCameraConfig(cameraA, &projection);
    StageTask *target = BossFStage__CreateCameraTarget(0);
    BossArena__SetTracker1TargetWork(cameraA, target, target, target);
    target = BossFStage__CreateCameraTarget(1);
    BossArena__SetTracker0TargetWork(cameraA, target, target, target);
    BossArena__SetUpVector(cameraA, &camUp);
    BossArena__UpdateTracker0TargetPos(cameraA);
    BossArena__UpdateTracker1TargetPos(cameraA);

    BossArenaCamera *cameraB = BossArena__GetCamera(2);
    BossArena__SetCameraType(cameraB, BOSSARENACAMERA_TYPE_0);
    BossArena__SetCameraConfig(cameraB, &projection);
    target = BossFStage__CreateCameraTarget(2);
    BossArena__SetTracker1TargetWork(cameraB, target, target, target);
    target = BossFStage__CreateCameraTarget(3);
    BossArena__SetTracker0TargetWork(cameraB, target, target, target);
    BossArena__SetUpVector(cameraB, &camUp);
    BossArena__UpdateTracker0TargetPos(cameraB);
    BossArena__UpdateTracker1TargetPos(cameraB);

    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_23);

    BossArena__SetBackgroundType(BOSSARENABACKGROUND_TYPE_3D);

    BossArenaUnknown4A8 *unknown = BossArena__GetField4A8();
    unknown->background          = work->assets.background;
    unknown->backgroundID        = BACKGROUND_1;
    unknown->screenBaseA         = 0;
    unknown->screenBaseBlock     = 0;

    LoadCompressedPixels(GetBackgroundPixels(work->assets.background), PIXEL_MODE_SPRITE, VRAMSystem__VRAM_BG[0] + 0x4000);
    LoadCompressedPalette(GetBackgroundPalette(work->assets.background), PALETTE_MODE_SPRITE, VRAMSystem__VRAM_PALETTE_BG[0]);

    BossArena__SetBoundsX(work->boundsLeft >> 12, work->boundsRight >> 12);

    GX_SetVisiblePlane(GX_GetVisiblePlane() | GX_PLANEMASK_BG1);

    CreateSwapBuffer3D();
    SwapBuffer3D *camera3D_A = GetSwapBuffer3DWork();
    SwapBuffer3D *camera3D_B = GetSwapBuffer3DWork();

    camera3D_A->gfxControl[GRAPHICS_ENGINE_A].blendManager.blendControl.value = camera3D_B->gfxControl[GRAPHICS_ENGINE_B].blendManager.blendControl.value = 0x00;
    camera3D_A->gfxControl[GRAPHICS_ENGINE_A].blendManager.blendControl.plane1_BG0 = camera3D_B->gfxControl[GRAPHICS_ENGINE_B].blendManager.blendControl.plane1_BG0 = TRUE;
    camera3D_A->gfxControl[GRAPHICS_ENGINE_A].blendManager.blendControl.plane2_BG1 = camera3D_B->gfxControl[GRAPHICS_ENGINE_B].blendManager.blendControl.plane2_BG1 = TRUE;
    camera3D_A->gfxControl[GRAPHICS_ENGINE_A].blendManager.blendControl.plane2_BG2 = camera3D_B->gfxControl[GRAPHICS_ENGINE_B].blendManager.blendControl.plane2_BG2 = TRUE;
    camera3D_A->gfxControl[GRAPHICS_ENGINE_A].blendManager.blendControl.plane2_BG3 = camera3D_B->gfxControl[GRAPHICS_ENGINE_B].blendManager.blendControl.plane2_BG3 = TRUE;
    camera3D_A->gfxControl[GRAPHICS_ENGINE_A].blendManager.blendControl.plane2_OBJ = camera3D_B->gfxControl[GRAPHICS_ENGINE_B].blendManager.blendControl.plane2_OBJ = TRUE;

    work->stageState = BossFStage__StageState_WaitTitleCard;

    BossFStage__LockPlayer();
    UpdateBossHealthHUD(work->health);
    SetHUDActiveScreen(GRAPHICS_ENGINE_B);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x2c
	ldr r1, =_0217903C
	add r3, sp, #0
	mov r5, r0
	ldmia r1, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, #4
	bl BossArena__SetType
	ldr r0, =0x00001555
	bl BossArena__SetField35C
	add r0, sp, #0xc
	mov r1, #0
	mov r2, #0x20
	bl MI_CpuFill8
	ldr r1, =0x00000E38
	mov r0, #0x1000
	str r0, [sp, #0x10]
	sub r0, r0, #0x334
	strh r1, [sp, #0xc]
	str r0, [sp, #0x1c]
	mov r0, #0x800000
	ldr r1, =0x00001555
	str r0, [sp, #0x14]
	mov r0, #1
	str r1, [sp, #0x18]
	bl BossArena__GetCamera
	mov r4, r0
	mov r1, #0
	bl BossArena__SetCameraType
	mov r0, r4
	add r1, sp, #0xc
	bl BossArena__SetCameraConfig
	mov r0, #0
	bl BossFStage__CreateCameraTarget
	mov r1, r0
	mov r0, r4
	mov r2, r1
	mov r3, r1
	bl BossArena__SetTracker1TargetWork
	mov r0, #1
	bl BossFStage__CreateCameraTarget
	mov r1, r0
	mov r0, r4
	mov r2, r1
	mov r3, r1
	bl BossArena__SetTracker0TargetWork
	mov r0, r4
	add r1, sp, #0
	bl BossArena__SetUpVector
	mov r0, r4
	bl BossArena__UpdateTracker0TargetPos
	mov r0, r4
	bl BossArena__UpdateTracker1TargetPos
	mov r0, #2
	bl BossArena__GetCamera
	mov r4, r0
	mov r1, #0
	bl BossArena__SetCameraType
	mov r0, r4
	add r1, sp, #0xc
	bl BossArena__SetCameraConfig
	mov r0, #2
	bl BossFStage__CreateCameraTarget
	mov r1, r0
	mov r0, r4
	mov r2, r1
	mov r3, r1
	bl BossArena__SetTracker1TargetWork
	mov r0, #3
	bl BossFStage__CreateCameraTarget
	mov r1, r0
	mov r0, r4
	mov r2, r1
	mov r3, r1
	bl BossArena__SetTracker0TargetWork
	add r1, sp, #0
	mov r0, r4
	bl BossArena__SetUpVector
	mov r0, r4
	bl BossArena__UpdateTracker0TargetPos
	mov r0, r4
	bl BossArena__UpdateTracker1TargetPos
	ldr r2, =0x0400000A
	mov r0, #2
	ldrh r1, [r2, #0]
	and r1, r1, #0x43
	orr r1, r1, #4
	orr r1, r1, #0x6000
	strh r1, [r2]
	bl BossArena__SetBackgroundType
	bl BossArena__GetField4A8
	ldr r2, [r5, #0x364]
	mov r1, #1
	str r2, [r0, #4]
	strb r1, [r0, #0x14]
	mov r1, #0
	strh r1, [r0, #0x2c]
	strh r1, [r0, #0x2e]
	ldr r0, [r5, #0x364]
	bl GetBackgroundPixels
	ldr r2, =VRAMSystem__VRAM_BG
	mov r1, #0
	ldr r2, [r2, #0]
	add r2, r2, #0x4000
	bl LoadCompressedPixels
	ldr r0, [r5, #0x364]
	bl GetBackgroundPalette
	ldr r2, =VRAMSystem__VRAM_PALETTE_BG
	mov r1, #0
	ldr r2, [r2, #0]
	bl LoadCompressedPalette
	ldr r0, [r5, #0x504]
	ldr r1, [r5, #0x508]
	mov r0, r0, lsl #4
	mov r1, r1, lsl #4
	mov r0, r0, asr #0x10
	mov r1, r1, asr #0x10
	bl BossArena__SetBoundsX
	mov r2, #0x4000000
	ldr r1, [r2, #0]
	ldr r0, [r2, #0]
	and r1, r1, #0x1f00
	mov r3, r1, lsr #8
	bic r1, r0, #0x1f00
	orr r0, r3, #2
	orr r0, r1, r0, lsl #8
	str r0, [r2]
	bl CreateSwapBuffer3D
	bl GetSwapBuffer3DWork
	mov r4, r0
	bl GetSwapBuffer3DWork
	mov r1, #0
	strh r1, [r0, #0x7c]
	strh r1, [r4, #0x20]
	ldrh r1, [r0, #0x7c]
	bic r1, r1, #1
	orr r1, r1, #1
	strh r1, [r0, #0x7c]
	ldrh r2, [r0, #0x7c]
	ldrh r3, [r4, #0x20]
	ldr r1, =BossFStage__StageState_WaitTitleCard
	mov r2, r2, lsl #0x1f
	mov r2, r2, lsr #0x1f
	bic r3, r3, #1
	and r2, r2, #1
	orr r2, r3, r2
	strh r2, [r4, #0x20]
	ldrh r2, [r0, #0x7c]
	orr r2, r2, #0x200
	strh r2, [r0, #0x7c]
	ldrh r2, [r0, #0x7c]
	ldrh r3, [r4, #0x20]
	mov r2, r2, lsl #0x16
	mov r2, r2, lsr #0x1f
	bic r3, r3, #0x200
	mov r2, r2, lsl #0x1f
	orr r2, r3, r2, lsr #22
	strh r2, [r4, #0x20]
	ldrh r2, [r0, #0x7c]
	orr r2, r2, #0x400
	strh r2, [r0, #0x7c]
	ldrh r2, [r0, #0x7c]
	ldrh r3, [r4, #0x20]
	mov r2, r2, lsl #0x15
	mov r2, r2, lsr #0x1f
	bic r3, r3, #0x400
	mov r2, r2, lsl #0x1f
	orr r2, r3, r2, lsr #21
	strh r2, [r4, #0x20]
	ldrh r2, [r0, #0x7c]
	orr r2, r2, #0x800
	strh r2, [r0, #0x7c]
	ldrh r2, [r0, #0x7c]
	ldrh r3, [r4, #0x20]
	mov r2, r2, lsl #0x14
	mov r2, r2, lsr #0x1f
	bic r3, r3, #0x800
	mov r2, r2, lsl #0x1f
	orr r2, r3, r2, lsr #20
	strh r2, [r4, #0x20]
	ldrh r2, [r0, #0x7c]
	orr r2, r2, #0x1000
	strh r2, [r0, #0x7c]
	ldrh r0, [r0, #0x7c]
	ldrh r2, [r4, #0x20]
	mov r0, r0, lsl #0x13
	mov r0, r0, lsr #0x1f
	bic r2, r2, #0x1000
	mov r0, r0, lsl #0x1f
	orr r0, r2, r0, lsr #19
	strh r0, [r4, #0x20]
	str r1, [r5, #0x378]
	bl BossFStage__LockPlayer
	add r0, r5, #0x300
	ldrsh r0, [r0, #0x7c]
	bl UpdateBossHealthHUD
	mov r0, #1
	bl SetHUDActiveScreen
	add sp, sp, #0x2c
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// waits for the title card, then the cameras follow the player
NONMATCH_FUNC void BossFStage__StageState_WaitTitleCard(BossFStage *work)
{
#ifdef NON_MATCHING
    if (TitleCard__GetProgress() != TITLECARD_PROGRESS_SHOWING_READY_TEXT)
        return;

    VecFx32 camUp = { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(1.0), FLOAT_TO_FX32(0.0) };

    ProjectionDisplayConfig projection;
    MI_CpuClear8(&projection, sizeof(projection));
    projection.fov         = 0x0E38;
    projection.nearPlane   = FLOAT_TO_FX32(1.0);
    projection.farPlane    = FLOAT_TO_FX32(2048.0);
    projection.aspectRatio = 0x1555;
    projection.scaleW      = 0xCCC;

    BossArenaCamera *camera = BossArena__GetCamera(1);
    BossArena__SetCameraType(camera, BOSSARENACAMERA_TYPE_1);
    BossArena__SetCameraConfig(camera, &projection);
    BossArena__SetTracker1TargetWork(camera, NULL, NULL, &gPlayer->objWork);
    BossArena__SetTracker1TargetPos(camera, BOSSF_ARENA_CENTER, -0x56C000, 0);
    BossArena__SetTracker1Speed(camera, 0x400, 0);
    BossArena__SetTracker1UseObj3D(camera, TRUE);
    BossArena__SetAmplitudeXZTarget(camera, BOSSF_CAMERA_Z);
    BossArena__SetAmplitudeXZSpeed(camera, BOSSF_CAMERA_SMOOTH);
    BossArena__ApplyAmplitudeXZTarget(camera);
    BossArena__SetAmplitudeYTarget(camera, work->amplitudeY1);
    BossArena__SetAmplitudeYSpeed(camera, BOSSF_CAMERA_SMOOTH);
    BossArena__ApplyAmplitudeYTarget(camera);
    BossArena__SetAngleTarget(camera, 0);
    BossArena__SetAngleSpeed(camera, BOSSF_CAMERA_SMOOTH);
    BossArena__ApplyAngleTarget(camera);
    BossArena__SetUpVector(camera, &camUp);
    BossArena__DoProcess();
    BossArena__UpdateTracker1TargetPos(camera);
    BossArena__UpdateTracker0TargetPos(camera);

    camera = BossArena__GetCamera(2);
    BossArena__SetCameraType(camera, BOSSARENACAMERA_TYPE_1);
    BossArena__SetCameraConfig(camera, &projection);
    BossArena__SetTracker1TargetWork(camera, NULL, NULL, &gPlayer->objWork);
    BossArena__SetTracker1TargetPos(camera, BOSSF_ARENA_CENTER, -0x6E8000, 0);
    BossArena__SetTracker1Speed(camera, 0x400, 0);
    BossArena__SetTracker1UseObj3D(camera, TRUE);
    BossArena__SetAmplitudeXZTarget(camera, BOSSF_CAMERA_Z);
    BossArena__SetAmplitudeXZSpeed(camera, BOSSF_CAMERA_SMOOTH);
    BossArena__ApplyAmplitudeXZTarget(camera);
    BossArena__SetAmplitudeYTarget(camera, work->amplitudeY2);
    BossArena__SetAmplitudeYSpeed(camera, BOSSF_CAMERA_SMOOTH);
    BossArena__ApplyAmplitudeYTarget(camera);
    BossArena__SetAngleTarget(camera, 0);
    BossArena__SetAngleSpeed(camera, BOSSF_CAMERA_SMOOTH);
    BossArena__ApplyAngleTarget(camera);
    BossArena__SetUpVector(camera, &camUp);
    BossArena__DoProcess();
    BossArena__UpdateTracker1TargetPos(camera);
    BossArena__UpdateTracker0TargetPos(camera);

    BossArena__GetCamera(1);
    work->stageState = BossFStage__StageState_Fight;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x2c
	mov r4, r0
	bl TitleCard__GetProgress
	cmp r0, #3
	addne sp, sp, #0x2c
	ldmneia sp!, {r4, r5, pc}
	ldr r0, =_0217909C
	add r3, sp, #0x20
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r0, sp, #0
	mov r1, #0
	mov r2, #0x20
	bl MI_CpuFill8
	mov r5, #0x1000
	ldr ip, =0x00000E38
	ldr r2, =0x00001555
	sub r1, r5, #0x334
	mov r3, #0x800000
	mov r0, #1
	strh ip, [sp]
	str r5, [sp, #4]
	str r3, [sp, #8]
	str r2, [sp, #0xc]
	str r1, [sp, #0x10]
	bl BossArena__GetCamera
	mov r1, #1
	mov r5, r0
	bl BossArena__SetCameraType
	mov r0, r5
	add r1, sp, #0
	bl BossArena__SetCameraConfig
	ldr r3, =gPlayer
	mov r1, #0
	ldr r3, [r3, #0]
	mov r0, r5
	mov r2, r1
	bl BossArena__SetTracker1TargetWork
	ldr r2, =0xFFA94000
	mov r0, r5
	mov r1, #0x178000
	mov r3, #0
	bl BossArena__SetTracker1TargetPos
	mov r0, r5
	mov r1, #0x400
	mov r2, #0
	bl BossArena__SetTracker1Speed
	mov r0, r5
	mov r1, #1
	bl BossArena__SetTracker1UseObj3D
	mov r0, r5
	mov r1, #0x12c000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r5
	mov r1, #0xcc
	bl BossArena__SetAmplitudeXZSpeed
	mov r0, r5
	bl BossArena__ApplyAmplitudeXZTarget
	ldr r1, [r4, #0x514]
	mov r0, r5
	bl BossArena__SetAmplitudeYTarget
	mov r0, r5
	mov r1, #0xcc
	bl BossArena__SetAmplitudeYSpeed
	mov r0, r5
	bl BossArena__ApplyAmplitudeYTarget
	mov r0, r5
	mov r1, #0
	bl BossArena__SetAngleTarget
	mov r0, r5
	mov r1, #0xcc
	bl BossArena__SetAngleSpeed
	mov r0, r5
	bl BossArena__ApplyAngleTarget
	mov r0, r5
	add r1, sp, #0x20
	bl BossArena__SetUpVector
	bl BossArena__DoProcess
	mov r0, r5
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r5
	bl BossArena__UpdateTracker0TargetPos
	mov r0, #2
	bl BossArena__GetCamera
	mov r1, #1
	mov r5, r0
	bl BossArena__SetCameraType
	add r1, sp, #0
	mov r0, r5
	bl BossArena__SetCameraConfig
	ldr r1, =gPlayer
	mov r0, r5
	ldr r3, [r1, #0]
	mov r1, #0
	mov r2, r1
	bl BossArena__SetTracker1TargetWork
	mov r1, #0x178000
	mov r0, r5
	sub r2, r1, #0x860000
	mov r3, #0
	bl BossArena__SetTracker1TargetPos
	mov r0, r5
	mov r1, #0x400
	mov r2, #0
	bl BossArena__SetTracker1Speed
	mov r0, r5
	mov r1, #1
	bl BossArena__SetTracker1UseObj3D
	mov r0, r5
	mov r1, #0x12c000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r5
	mov r1, #0xcc
	bl BossArena__SetAmplitudeXZSpeed
	mov r0, r5
	bl BossArena__ApplyAmplitudeXZTarget
	ldr r1, [r4, #0x518]
	mov r0, r5
	bl BossArena__SetAmplitudeYTarget
	mov r0, r5
	mov r1, #0xcc
	bl BossArena__SetAmplitudeYSpeed
	mov r0, r5
	bl BossArena__ApplyAmplitudeYTarget
	mov r0, r5
	mov r1, #0
	bl BossArena__SetAngleTarget
	mov r0, r5
	mov r1, #0xcc
	bl BossArena__SetAngleSpeed
	mov r0, r5
	bl BossArena__ApplyAngleTarget
	mov r0, r5
	add r1, sp, #0x20
	bl BossArena__SetUpVector
	bl BossArena__DoProcess
	mov r0, r5
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r5
	bl BossArena__UpdateTracker0TargetPos
	mov r0, #1
	bl BossArena__GetCamera
	ldr r0, =BossFStage__StageState_Fight
	str r0, [r4, #0x378]
	add sp, sp, #0x2c
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// the cameras follow the player, leaning away from a ship cannon that is out
NONMATCH_FUNC void BossFStage__StageState_Fight(BossFStage *work)
{
#ifdef NON_MATCHING
    Player *player      = gPlayer;
    u32 flags           = work->flags;
    BossFWorker *worker = GetStageTaskWorker(&work->boss->objWork, BossFWorker);
    fx32 distance       = work->cameraDistance;
    fx32 x              = player->objWork.position.x;
    BOOL stop           = FALSE;

    if ((flags & BOSSFSTAGE_FLAG_CANNON_A) != 0 && (flags & BOSSFSTAGE_FLAG_CANNON_B) != 0)
        stop = TRUE;
    if ((worker->flags & 0x40) != 0)
        stop = TRUE;
    if ((player->playerFlag & PLAYER_FLAG_DISABLE_INPUT_READ) != 0 || player->objWork.position.z != 0)
        stop = TRUE;
    if ((flags & BOSSFSTAGE_FLAG_NO_ACTIONS) != 0)
        stop = TRUE;

    if (!stop)
    {
        if ((flags & BOSSFSTAGE_FLAG_CANNON_A) != 0)
        {
            fx32 lean                = 0x38000;
            StageTaskState state = work->shipCannon[0]->objWork.state;

            if (state == (StageTaskState)BossFShipCannon__State_Shoot)
                lean = 0x6E000;
            if (state == (StageTaskState)BossFShipCannon__State_Aim || state == (StageTaskState)BossFShipCannon__State_Fire)
                lean = 0;
            if (x - lean < 0xB4000)
                lean = -MATH_MIN(0xB4000 - x, 0);

            if (lean != 0)
                work->cameraOffsetX = ObjSpdUpSet(work->cameraOffsetX, -BOSSF_CAMERA_SWAY_SPEED, lean);
            else
                work->cameraOffsetX = ObjSpdDownSet(work->cameraOffsetX, BOSSF_CAMERA_SWAY_SPEED);
        }
        else if ((flags & BOSSFSTAGE_FLAG_CANNON_B) != 0)
        {
            fx32 lean                = 0x38000;
            StageTaskState state = work->shipCannon[1]->objWork.state;

            if (state == (StageTaskState)BossFShipCannon__State_Shoot)
                lean = 0x6E000;
            if (state == (StageTaskState)BossFShipCannon__State_Aim || state == (StageTaskState)BossFShipCannon__State_Fire)
                lean = 0;
            if (x + lean > 0x23C000)
            {
                lean = 0x23C000 - x;
                if (lean < 0)
                    lean = 0;
            }

            if (lean != 0)
                work->cameraOffsetX = ObjSpdUpSet(work->cameraOffsetX, BOSSF_CAMERA_SWAY_SPEED, lean);
            else
                work->cameraOffsetX = ObjSpdDownSet(work->cameraOffsetX, BOSSF_CAMERA_SWAY_SPEED);
        }
        else
        {
            work->cameraOffsetX = ObjSpdDownSet(work->cameraOffsetX, BOSSF_CAMERA_SWAY_SPEED);
        }
    }
    else
    {
        work->cameraOffsetX = ObjSpdDownSet(work->cameraOffsetX, BOSSF_CAMERA_SWAY_SPEED);
    }

    x += work->cameraOffsetX;

    fx32 left  = BOSSF_ARENA_LEFT;
    fx32 right = BOSSF_ARENA_LEFT + BOSSF_ARENA_WIDTH;
    if (work->cameraDistance != 0)
    {
        fx32 wide = FX_Mul(FLOAT_TO_FX32(1.0) - FX_Div(work->cameraDistance, 0x200000), 0xEA000);
        left      = BOSSF_ARENA_CENTER - wide;
        right     = BOSSF_ARENA_CENTER + wide;
    }
    if (x >= left)
    {
        if (x <= right)
            right = x;
        left = right;
    }

    fx32 height = 0;
    if (gPlayer->objWork.position.y < 0x560000)
        height = 0x560000 - gPlayer->objWork.position.y;

    if (work->cameraHeightTarget - work->cameraHeight != 0)
    {
        if (MATH_ABS(work->cameraHeightTarget - work->cameraHeight) <= 0x100)
            work->cameraHeightTarget = work->cameraHeight;
        work->cameraHeight += FX_Mul(work->cameraHeightTarget - work->cameraHeight, BOSSF_CAMERA_SMOOTH);
    }
    height += work->cameraHeight;

    if (work->cameraHeight2Target - work->cameraHeight2 != 0)
    {
        if (MATH_ABS(work->cameraHeight2Target - work->cameraHeight2) <= 0x100)
            work->cameraHeight2Target = work->cameraHeight2;
        work->cameraHeight2 += FX_Mul(work->cameraHeight2Target - work->cameraHeight2, BOSSF_CAMERA_SMOOTH);
    }

    BossArenaCamera *camera = BossArena__GetCamera(1);
    BossArena__SetTracker1TargetPos(camera, left, height - 0x56C000 + work->cameraHeight2, 0);
    BossArena__SetAmplitudeYTarget(camera, work->amplitudeY1);
    BossArena__SetAngleTarget(camera, work->cameraAngle);
    BossArena__SetAmplitudeXZTarget(camera, BOSSF_CAMERA_Z + distance);
    fx32 shakeX = GetScreenShakeOffsetX();
    fx32 shakeY = GetScreenShakeOffsetY();
    BossArena__SetNextPos(camera, shakeX, shakeY, 0);

    camera = BossArena__GetCamera(2);
    BossArena__SetTracker1TargetPos(camera, left, height - 0x6E8000, 0);
    BossArena__SetAmplitudeYTarget(camera, work->amplitudeY2);
    BossArena__SetAngleTarget(camera, work->cameraAngle);
    BossArena__SetAmplitudeXZTarget(camera, BOSSF_CAMERA_Z + distance);
    shakeX = GetScreenShakeOffsetX();
    shakeY = GetScreenShakeOffsetY();
    BossArena__SetNextPos(camera, shakeX, shakeY, 0);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	ldr r1, =gPlayer
	mov r8, r0
	ldr r0, [r8, #0x36c]
	ldr r7, [r1, #0]
	ldr r3, [r8, #0x384]
	ldr r0, [r0, #0x124]
	ands r2, r3, #2
	ldr r4, [r8, #0x530]
	ldr r6, [r7, #0x44]
	mov r1, #0
	mov r5, #0x12c000
	beq _0216A700
	tst r3, #4
	movne r1, #1
_0216A700:
	ldr r0, [r0, #0x20]
	tst r0, #0x40
	ldr r0, [r7, #0x5d8]
	movne r1, #1
	tst r0, #0x200000
	ldreq r0, [r7, #0x4c]
	cmpeq r0, #0
	movne r1, #1
	tst r3, #0x10
	movne r1, #1
	cmp r1, #0
	bne _0216A82C
	cmp r2, #0
	mov r2, #0x38000
	beq _0216A7AC
	ldr r1, [r8, #0x370]
	ldr r0, =BossFShipCannon__State_Shoot
	ldr r1, [r1, #0xf4]
	cmp r1, r0
	ldr r0, =BossFShipCannon__State_Aim
	moveq r2, #0x6e000
	cmp r1, r0
	ldrne r0, =BossFShipCannon__State_Fire
	cmpne r1, r0
	moveq r2, #0
	sub r0, r6, r2
	cmp r0, #0xb4000
	bge _0216A780
	rsb r0, r6, #0xb4000
	cmp r0, #0
	movgt r0, #0
	rsb r2, r0, #0
_0216A780:
	cmp r2, #0
	mov r1, #0x1800
	ldr r0, [r8, #0x51c]
	beq _0216A7A0
	rsb r1, r1, #0
	bl ObjSpdUpSet
	str r0, [r8, #0x51c]
	b _0216A83C
_0216A7A0:
	bl ObjSpdDownSet
	str r0, [r8, #0x51c]
	b _0216A83C
_0216A7AC:
	tst r3, #4
	beq _0216A818
	ldr r1, [r8, #0x374]
	ldr r0, =BossFShipCannon__State_Shoot
	ldr r1, [r1, #0xf4]
	cmp r1, r0
	ldr r0, =BossFShipCannon__State_Aim
	moveq r2, #0x6e000
	cmp r1, r0
	ldrne r0, =BossFShipCannon__State_Fire
	cmpne r1, r0
	moveq r2, #0
	add r0, r6, r2
	cmp r0, #0x23c000
	ble _0216A7F0
	rsbs r2, r6, #0x23c000
	movmi r2, #0
_0216A7F0:
	cmp r2, #0
	ldr r0, [r8, #0x51c]
	mov r1, #0x1800
	beq _0216A80C
	bl ObjSpdUpSet
	str r0, [r8, #0x51c]
	b _0216A83C
_0216A80C:
	bl ObjSpdDownSet
	str r0, [r8, #0x51c]
	b _0216A83C
_0216A818:
	ldr r0, [r8, #0x51c]
	mov r1, #0x1800
	bl ObjSpdDownSet
	str r0, [r8, #0x51c]
	b _0216A83C
_0216A82C:
	ldr r0, [r8, #0x51c]
	mov r1, #0x1800
	bl ObjSpdDownSet
	str r0, [r8, #0x51c]
_0216A83C:
	ldr r1, [r8, #0x51c]
	ldr r0, [r8, #0x530]
	mov r7, #0x8e000
	cmp r0, #0
	add r6, r6, r1
	add r1, r7, #0x1d4000
	beq _0216A894
	mov r1, #0x200000
	bl FX_Div
	rsb r7, r0, #0x1000
	mov r0, #0xea000
	umull r3, r2, r7, r0
	mov r1, #0
	adds r3, r3, #0x800
	mla r2, r7, r1, r2
	mov r1, r7, asr #0x1f
	mla r2, r1, r0, r2
	adc r0, r2, #0
	mov r1, r3, lsr #0xc
	orr r1, r1, r0, lsl #20
	rsb r7, r1, #0x178000
	add r1, r1, #0x178000
_0216A894:
	cmp r6, r7
	blt _0216A8A8
	cmp r6, r1
	movle r1, r6
	mov r7, r1
_0216A8A8:
	ldr r0, =gPlayer
	mov r6, #0
	ldr r0, [r0, #0]
	ldr r1, [r8, #0x520]
	ldr r0, [r0, #0x48]
	cmp r0, #0x560000
	rsblt r6, r0, #0x560000
	ldr r0, [r8, #0x524]
	subs r0, r0, r1
	beq _0216A91C
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r0, #0x100
	strle r1, [r8, #0x524]
	ldr r0, [r8, #0x520]
	ldr r1, [r8, #0x524]
	mov r2, #0
	sub r3, r1, r0
	mov r1, #0xcc
	umull r10, r9, r3, r1
	mla r9, r3, r2, r9
	mov r2, r3, asr #0x1f
	mla r9, r2, r1, r9
	adds r3, r10, #0x800
	adc r1, r9, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	add r0, r0, r2
	str r0, [r8, #0x520]
_0216A91C:
	ldr r1, [r8, #0x520]
	ldr r2, [r8, #0x528]
	ldr r0, [r8, #0x52c]
	add r6, r6, r1
	subs r0, r0, r2
	beq _0216A980
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r0, #0x100
	strle r2, [r8, #0x52c]
	ldr r0, [r8, #0x528]
	ldr r1, [r8, #0x52c]
	mov r2, #0
	sub r3, r1, r0
	mov r1, #0xcc
	umull r10, r9, r3, r1
	mla r9, r3, r2, r9
	mov r2, r3, asr #0x1f
	mla r9, r2, r1, r9
	adds r3, r10, #0x800
	adc r1, r9, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	add r0, r0, r2
	str r0, [r8, #0x528]
_0216A980:
	mov r0, #1
	bl BossArena__GetCamera
	ldr r1, =0xFFA94000
	ldr r2, [r8, #0x528]
	add r3, r6, r1
	mov r1, r7
	add r2, r3, r2
	mov r3, #0
	mov r9, r0
	bl BossArena__SetTracker1TargetPos
	ldr r1, [r8, #0x514]
	mov r0, r9
	bl BossArena__SetAmplitudeYTarget
	mov r0, r9
	add r1, r8, #0x500
	ldrh r1, [r1, #0x34]
	bl BossArena__SetAngleTarget
	mov r0, r9
	add r1, r5, r4
	bl BossArena__SetAmplitudeXZTarget
	bl GetScreenShakeOffsetX
	mov r10, r0
	bl GetScreenShakeOffsetY
	mov r1, r10
	mov r2, r0
	mov r0, r9
	mov r3, #0
	bl BossArena__SetNextPos
	mov r0, #2
	bl BossArena__GetCamera
	mov r1, r7
	mov r7, r0
	ldr r2, =0xFF918000
	mov r3, #0
	add r2, r6, r2
	bl BossArena__SetTracker1TargetPos
	mov r0, r7
	ldr r1, [r8, #0x518]
	bl BossArena__SetAmplitudeYTarget
	add r0, r8, #0x500
	ldrh r1, [r0, #0x34]
	mov r0, r7
	bl BossArena__SetAngleTarget
	add r1, r5, r4
	mov r0, r7
	bl BossArena__SetAmplitudeXZTarget
	bl GetScreenShakeOffsetX
	mov r4, r0
	bl GetScreenShakeOffsetY
	mov r1, r4
	mov r2, r0
	mov r0, r7
	mov r3, #0
	bl BossArena__SetNextPos
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// a point the cameras of the opening move towards or from
NONMATCH_FUNC StageTask *BossFStage__CreateCameraTarget(u32 id)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(TASK_PRIORITY_UPDATE_LIST_START + 0x1A00, TASK_GROUP(4));
    StageTask__SetType(work, 5);
    work->flag |= 2;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x100;
    StageTask__InitTblWork(work, NULL);

    switch (id)
    {
        case 0:
            work->position.x = 0x178000;
            work->position.y = 0x718000;
            work->position.z = -0xC8000;
            ObjTblWorkMoveSet(work->tbl_work, BossF__sCameraMove0);
            break;

        case 1:
            work->position.x = 0x1DC000;
            work->position.y = 0x768000;
            work->position.z = 0x14000;
            ObjTblWorkMoveSet(work->tbl_work, BossF__sCameraMove1);
            break;

        case 2:
            work->position.x = 0x78000;
            work->position.y = 0x6DC000;
            work->position.z = 0xFA000;
            ObjTblWorkMoveSet(work->tbl_work, BossF__sCameraMove2);
            break;

        case 3:
            work->position.x = 0x3C000;
            work->position.y = 0x6DC000;
            work->position.z = 0x2BC000;
            ObjTblWorkMoveSet(work->tbl_work, BossF__sCameraMove3);
            break;
    }

    SetTaskState(work, BossFCameraTarget__State_Active);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	mov r0, #0x1a00
	mov r1, #4
	bl CreateStageTaskEx_
	mov r4, r0
	mov r1, #5
	bl StageTask__SetType
	ldr r1, [r4, #0x18]
	mov r0, r4
	orr r1, r1, #2
	str r1, [r4, #0x18]
	ldr r2, [r4, #0x20]
	mov r1, #0
	orr r2, r2, #0x180
	str r2, [r4, #0x20]
	ldr r2, [r4, #0x1c]
	orr r2, r2, #0x100
	str r2, [r4, #0x1c]
	bl StageTask__InitTblWork
	cmp r5, #3
	addls pc, pc, r5, lsl #2
	b _0216AB7C
_0216AAD0:
	b _0216AAE0
	b _0216AB08
	b _0216AB30
	b _0216AB58
_0216AAE0:
	mov r1, #0x178000
	str r1, [r4, #0x44]
	add r0, r1, #0x5a0000
	str r0, [r4, #0x48]
	sub r0, r1, #0x240000
	str r0, [r4, #0x4c]
	ldr r0, [r4, #0x140]
	ldr r1, =BossF__sCameraMove0
	bl ObjTblWorkMoveSet
	b _0216AB7C
_0216AB08:
	mov r1, #0x1dc000
	ldr r0, =0x00768000
	str r1, [r4, #0x44]
	str r0, [r4, #0x48]
	mov r0, #0x14000
	str r0, [r4, #0x4c]
	ldr r0, [r4, #0x140]
	ldr r1, =BossF__sCameraMove1
	bl ObjTblWorkMoveSet
	b _0216AB7C
_0216AB30:
	mov r1, #0x78000
	ldr r0, =0x006DC000
	str r1, [r4, #0x44]
	str r0, [r4, #0x48]
	mov r0, #0xfa000
	str r0, [r4, #0x4c]
	ldr r0, [r4, #0x140]
	ldr r1, =BossF__sCameraMove2
	bl ObjTblWorkMoveSet
	b _0216AB7C
_0216AB58:
	mov r0, #0x3c000
	str r0, [r4, #0x44]
	add r0, r0, #0x6a0000
	str r0, [r4, #0x48]
	mov r0, #0x2bc000
	str r0, [r4, #0x4c]
	ldr r0, [r4, #0x140]
	ldr r1, =BossF__sCameraMove3
	bl ObjTblWorkMoveSet
_0216AB7C:
	ldr r1, =BossFCameraTarget__State_Active
	mov r0, r4
	str r1, [r4, #0xf4]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFCameraTarget__State_Active(StageTask *work)
{
#ifdef NON_MATCHING
    ObjObjectTblWork(work);

    if (TitleCard__GetProgress() == TITLECARD_PROGRESS_SHOWING_READY_TEXT)
        work->flag |= 4;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl ObjObjectTblWork
	bl TitleCard__GetProgress
	cmp r0, #3
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #4
	streq r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the deck of the ship
NONMATCH_FUNC StageTask *BossFStage__CreateStageWorker(void)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2));
    StageTask__SetType(work, 6);
    SetTaskPauseLevel(work->taskRef, 0);
    SetTaskDestructorEvent(work->taskRef, BossFStageWorker__Destructor);

    ObjAction3dNNModelLoad(work, NULL, "bossF_stage.nsbmd", 0, NULL, gGameArchiveStage);
    work->obj_3d->ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
    work->obj_3d->ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
    NNS_G3dResDefaultSetup(ObjDataSearchArchive("bossF_stage.nsbmd", gGameArchiveStage));

    work->flag |= 0x12;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;
    work->position.x               = 0x178000;
    work->position.y               = 0x740000;
    work->position.z               = 0;
    work->obj_3d->ani.work.scale.x = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.y = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.z = BOSSF_MODEL_SCALE;
    SetTaskState(work, BossFStageWorker__State_Active);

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
	ldr r0, [r4, #0x120]
	ldr r1, =BossFStageWorker__Destructor
	bl SetTaskDestructorEvent
	mov r1, #0
	str r1, [sp]
	ldr r2, =gGameArchiveStage
	mov r0, r4
	ldr r3, [r2, #0]
	ldr r2, =aBossfStageNsbm_0
	str r3, [sp, #4]
	mov r3, r1
	bl ObjAction3dNNModelLoad
	mov r1, #4
	ldr r0, [r4, #0x12c]
	mov r2, #0
	strb r1, [r0, #0xa]
	ldr r1, [r4, #0x12c]
	ldr r0, =aBossfStageNsbm_0
	strb r2, [r1, #0xb]
	ldr r1, =gGameArchiveStage
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultSetup
	ldr r0, [r4, #0x18]
	mov r2, #0x178000
	orr r0, r0, #0x12
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	mov r1, #0x740000
	orr r0, r0, #0x180
	str r0, [r4, #0x20]
	ldr r3, [r4, #0x1c]
	mov r0, #0
	orr r3, r3, #0x2100
	str r3, [r4, #0x1c]
	str r2, [r4, #0x44]
	str r1, [r4, #0x48]
	str r0, [r4, #0x4c]
	ldr r2, [r4, #0x12c]
	ldr r1, =0x000034CC
	ldr r0, =BossFStageWorker__State_Active
	str r1, [r2, #0x18]
	str r1, [r2, #0x1c]
	str r1, [r2, #0x20]
	str r0, [r4, #0xf4]
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFStageWorker__Destructor(Task *task)
{
#ifdef NON_MATCHING
    NNS_G3dResDefaultRelease(ObjDataSearchArchive("bossF_stage.nsbmd", gGameArchiveStage));
    StageTask_Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =gGameArchiveStage
	mov r4, r0
	ldr r1, [r1, #0]
	ldr r0, =aBossfStageNsbm_0
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultRelease
	mov r0, r4
	bl StageTask_Destructor
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFStageWorker__State_Active(StageTask *work)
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

// one of the five lights on the ship, userFlag is which one, userWork its alpha
NONMATCH_FUNC StageTask *BossFStage__CreateShipLight(BossFStage *stage, u32 id)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_((u16)(id + TASK_PRIORITY_UPDATE_LIST_START + 0x1501), TASK_GROUP(2));
    StageTask__SetType(work, 6);
    SetTaskPauseLevel(work->taskRef, 0);

    ObjAction3dNNModelLoad(work, NULL, "bossF_etc.nsbmd", BOSSF_SHIPLIGHT_ID, NULL, gGameArchiveStage);
    work->obj_3d->ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
    work->obj_3d->ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
    work->flag |= 0x12;
    work->displayFlag |= 0x180;
    work->moveFlag |= 0x2100;
    work->userFlag = id;

    switch (id)
    {
        case 0:
        default: // the original sends every other number here too
            work->position.x = 0xA8000;
            work->position.y = 0x76A000;
            work->position.z = -0x136000;
            work->userTimer  = 0x120;
            break;

        case 1:
            work->position.x = 0x178000;
            work->position.y = 0x76A000;
            work->position.z = -0x98000;
            work->userTimer  = 0x80;
            break;

        case 2:
            work->position.x = 0x248000;
            work->position.y = 0x76A000;
            work->position.z = -0x136000;
            work->userTimer  = 0x20;
            break;

        case 3:
            work->position.x = 0xA8000;
            work->position.y = 0x6E0000;
            work->position.z = -0x3C4000;
            work->userTimer  = 0x100;
            break;

        case 4:
            work->position.x = 0x248000;
            work->position.y = 0x6E0000;
            work->position.z = -0x3C4000;
            work->userTimer  = 0;
            break;
    }

    work->obj_3d->ani.work.scale.x = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.y = BOSSF_MODEL_SCALE;
    work->obj_3d->ani.work.scale.z = BOSSF_MODEL_SCALE;
    work->userWork                 = 0;
    SetTaskState(work, BossFShipLight__State_Active);

    NNS_G3dMdlSetMdlPolygonIDAll(work->obj_3d->ani.renderObj.resMdl, work->userFlag + 0x14);
    NNS_G3dMdlSetMdlAlphaAll(work->obj_3d->ani.renderObj.resMdl, work->userWork >> 12);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r5, r1
	add r0, r5, #1
	add r0, r0, #0x1500
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r1, #6
	bl StageTask__SetType
	ldr r0, [r4, #0x120]
	mov r1, #0
	bl SetTaskPauseLevel
	mov r1, #0
	ldr r2, =gGameArchiveStage
	str r1, [sp]
	ldr r3, [r2, #0]
	ldr r2, =aBossfEtcNsbmd_0
	str r3, [sp, #4]
	mov r0, r4
	mov r3, #2
	bl ObjAction3dNNModelLoad
	ldr r1, [r4, #0x12c]
	mov r2, #4
	strb r2, [r1, #0xa]
	ldr r1, [r4, #0x12c]
	mov r0, #0
	strb r0, [r1, #0xb]
	ldr r1, [r4, #0x18]
	cmp r5, #4
	orr r1, r1, #0x12
	str r1, [r4, #0x18]
	ldr r1, [r4, #0x20]
	orr r1, r1, #0x180
	str r1, [r4, #0x20]
	ldr r1, [r4, #0x1c]
	orr r1, r1, #0x2100
	str r1, [r4, #0x1c]
	str r5, [r4, #0x24]
	addls pc, pc, r5, lsl #2
	b _0216ADCC
_0216ADB8:
	b _0216ADCC
	b _0216ADF0
	b _0216AE14
	b _0216AE38
	b _0216AE5C
_0216ADCC:
	mov r1, #0xa8000
	ldr r0, =0x0076A000
	str r1, [r4, #0x44]
	str r0, [r4, #0x48]
	sub r0, r0, #0x8a0000
	str r0, [r4, #0x4c]
	mov r0, #0x120
	str r0, [r4, #0x2c]
	b _0216AE78
_0216ADF0:
	mov r1, #0x178000
	ldr r0, =0x0076A000
	str r1, [r4, #0x44]
	str r0, [r4, #0x48]
	sub r0, r1, #0x210000
	str r0, [r4, #0x4c]
	mov r0, #0x80
	str r0, [r4, #0x2c]
	b _0216AE78
_0216AE14:
	mov r1, #0x248000
	ldr r0, =0x0076A000
	str r1, [r4, #0x44]
	str r0, [r4, #0x48]
	sub r0, r0, #0x8a0000
	str r0, [r4, #0x4c]
	mov r0, #0x20
	str r0, [r4, #0x2c]
	b _0216AE78
_0216AE38:
	mov r1, #0xa8000
	mov r0, #0x6e0000
	str r1, [r4, #0x44]
	str r0, [r4, #0x48]
	rsb r0, r0, #0x31c000
	str r0, [r4, #0x4c]
	mov r0, #0x100
	str r0, [r4, #0x2c]
	b _0216AE78
_0216AE5C:
	mov r2, #0x248000
	mov r1, #0x6e0000
	str r2, [r4, #0x44]
	str r1, [r4, #0x48]
	rsb r1, r1, #0x31c000
	str r1, [r4, #0x4c]
	str r0, [r4, #0x2c]
_0216AE78:
	ldr r2, [r4, #0x12c]
	ldr r0, =0x000034CC
	mov r1, #0
	str r0, [r2, #0x18]
	str r0, [r2, #0x1c]
	str r0, [r2, #0x20]
	ldr r0, =BossFShipLight__State_Active
	str r1, [r4, #0x28]
	str r0, [r4, #0xf4]
	ldr r0, [r4, #0x12c]
	ldr r1, [r4, #0x24]
	ldr r0, [r0, #0x94]
	add r1, r1, #0x14
	bl NNS_G3dMdlSetMdlPolygonIDAll
	ldr r0, [r4, #0x12c]
	ldr r1, [r4, #0x28]
	ldr r0, [r0, #0x94]
	mov r1, r1, lsr #0xc
	bl NNS_G3dMdlSetMdlAlphaAll
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the light turns and fades in and out with the second set of attacks
NONMATCH_FUNC void BossFShipLight__State_Active(StageTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage = TaskGetWork(BossFStage__Singleton, BossFStage);

    if (work->userWork == 0)
    {
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    }
    else
    {
        NNS_G3dMdlSetMdlPolygonIDAll(work->obj_3d->ani.renderObj.resMdl, work->userFlag + 0x14);
        NNS_G3dMdlSetMdlAlphaAll(work->obj_3d->ani.renderObj.resMdl, work->userWork >> 12);
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

        s32 timer   = work->userTimer + 1;
        work->dir.z = FX_SinIdx((u16)(((u32)timer << 23) >> 16));
        work->userTimer = timer;
        MTX_RotZ33(&work->obj_3d->ani.work.rotation.nnMtx, FX_SinIdx(work->dir.z), FX_CosIdx(work->dir.z));
    }

    if ((stage->flags & BOSSFSTAGE_FLAG_SHIPLIGHTS) != 0)
    {
        work->userWork = ObjSpdUpSet(work->userWork, 0x400, 0x10000);
    }
    else
    {
        work->userWork = ObjSpdDownSet(work->userWork, 0x400);
        if (work->userWork == 0 && (stage->flags & BOSSFSTAGE_FLAG_BGM_KEEP) != 0)
            work->flag |= 4;
    }

    if (work->userWork != 0 && (work->userFlag & 0x40) == 0)
        BossFShipLight__HandleVisibility(work, TRUE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r1, =BossFStage__Singleton
	mov r5, r0
	ldr r0, [r1, #0]
	bl GetTaskWork_
	ldr r1, [r5, #0x28]
	mov r4, r0
	cmp r1, #0
	bne _0216AF18
	ldr r0, [r5, #0x20]
	orr r0, r0, #0x20
	str r0, [r5, #0x20]
	b _0216AFA8
_0216AF18:
	ldr r0, [r5, #0x12c]
	ldr r1, [r5, #0x24]
	ldr r0, [r0, #0x94]
	add r1, r1, #0x14
	bl NNS_G3dMdlSetMdlPolygonIDAll
	ldr r0, [r5, #0x12c]
	ldr r1, [r5, #0x28]
	ldr r0, [r0, #0x94]
	mov r1, r1, lsr #0xc
	bl NNS_G3dMdlSetMdlAlphaAll
	ldr r1, [r5, #0x20]
	ldr r0, =FX_SinCosTable_
	bic r1, r1, #0x20
	str r1, [r5, #0x20]
	ldr r1, [r5, #0x2c]
	add r2, r1, #1
	mov r1, r2, lsl #0x17
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r1, r1, lsl #2
	ldrsh r1, [r0, r1]
	str r2, [r5, #0x2c]
	strh r1, [r5, #0x34]
	ldrh r1, [r5, #0x34]
	ldr ip, [r5, #0x12c]
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r3, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r0, r3]
	ldrsh r2, [r0, r2]
	add r0, ip, #0x24
	bl MTX_RotZ33_
_0216AFA8:
	ldr r0, [r4, #0x384]
	mov r1, #0x400
	tst r0, #1
	ldr r0, [r5, #0x28]
	beq _0216AFCC
	mov r2, #0x10000
	bl ObjSpdUpSet
	str r0, [r5, #0x28]
	b _0216AFF0
_0216AFCC:
	bl ObjSpdDownSet
	str r0, [r5, #0x28]
	cmp r0, #0
	bne _0216AFF0
	ldr r0, [r4, #0x384]
	tst r0, #0x400
	ldrne r0, [r5, #0x18]
	orrne r0, r0, #4
	strne r0, [r5, #0x18]
_0216AFF0:
	ldr r0, [r5, #0x28]
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r5, #0x24]
	tst r0, #0x40
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r5
	mov r1, #1
	bl BossFShipLight__HandleVisibility
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossF__Destructor(Task *task)
{
#ifdef NON_MATCHING
    BossF *work         = TaskGetWork(task, BossF);
    BossFWorker *worker = GetStageTaskWorker(&work->gameWork.objWork, BossFWorker);

    for (u16 i = 0; i < BOSSF_BODY_PALETTES; i++)
    {
        ReleasePaletteAnimator(&worker->aniPalette[i]);
    }

    GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	bl GetTaskWork_
	ldr r0, [r0, #0x124]
	mov r5, #0
	add r4, r0, #0x2c
_0216B038:
	add r0, r4, r5, lsl #5
	bl ReleasePaletteAnimator
	add r0, r5, #1
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	cmp r5, #8
	blo _0216B038
	mov r0, r6
	bl GameObject__Destructor
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}
