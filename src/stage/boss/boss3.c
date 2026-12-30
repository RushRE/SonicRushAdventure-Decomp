#include <stage/boss/boss3.h>
#include <stage/boss/bossPlayerHelpers.h>
#include <stage/core/hud.h>
#include <stage/core/titleCard.h>
#include <stage/core/bgmManager.h>
#include <stage/core/ringManager.h>
#include <game/game/gameState.h>
#include <game/stage/gameSystem.h>
#include <game/stage/bossArena.h>
#include <game/audio/spatialAudio.h>
#include <game/stage/mapFarSys.h>
#include <game/graphics/screenShake.h>
#include <game/graphics/drawFadeTask.h>
#include <game/graphics/background.h>
#include <game/object/objectManager.h>
#include <game/math/vecMath.h>
#include <game/graphics/drawState.h>

// resources
#include <resources/narc/z3boss_act_lz7.h>

// --------------------
// ENUMS
// --------------------

// --------------------
// STRUCTS
// --------------------

struct TEMP_VARS
{
    Task *Boss3Stage__TaskSingleton;
    void (*Boss3__PlayerDrawFunc)(void);
    u8 Boss3__Unused217AF90[0x20];
};

// --------------------
// VARIABLES
// --------------------

static struct TEMP_VARS Boss3Stage__sVars;

// NOT_DECOMPILED Task *Boss3Stage__TaskSingleton;
// NOT_DECOMPILED void (*Boss3__PlayerDrawFunc)(void);
// NOT_DECOMPILED u8 Boss3__Unused217AF90[0x20];

#ifdef NON_MATCHING
u8 Boss3__armOrder[4] = { 0, 1, 2, 3 };
u16 Boss3__angerThresholds[2] = { 3, 9 };
u16 Boss3__armPatternChances[3] = { 0x5555, 0x5555, 0x5555 };
u16 Boss3__smokeAnims[3] = { 0, 1, 2 };
u16 Boss3__phaseThresholds[3] = { 819, 512, 204 };
u16 Boss3__floodedAttackChances[3] = { 0x5999, 0x5999, 0x4CCC };
u16 Boss3__spinSpeeds[4] = { 227, 273, 318, 364 };
u16 Boss3__baseDamageTable[4] = { 48, 48, 48, 48 };
fx32 Boss3__damageMultipliers[2] = { FLOAT_TO_FX32(1.0), 3276 };
u16 Boss3__sweepSpeeds[4] = { 136, 136, 136, 136 };
u16 Boss3__pairCloseSpeeds[4] = { 182, 182, 182, 182 };
u16 Boss3__armStayTimes[4] = { 60, 60, 60, 60 };
u16 Boss3__armHitMatrixIDs[2][2] = { { 27, 26 }, { 25, 24 } };
u16 Boss3__bubbleDelays[6] = { 50, 110, 25, 80, 1, 0 };
VecFx32 Boss3__cameraUp = { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(1.0), FLOAT_TO_FX32(0.0) };
u16 Boss3__armCountChances[4][2] = {
    { 0xFFFF, 0 },
    { 0xB332, 0x4CCC },
    { 0x4CCC, 0xB332 },
    { 0, 0xFFFF },
};
u32 Boss3__armAimLeads[4] = { 819, 1638, 2457, 3276 };
u16 Boss3__inkCounts[4][2] = {
    { 3, 3 },
    { 3, 3 },
    { 3, 4 },
    { 3, 4 },
};
fx32 Boss3__armOffsets[4] = { FLOAT_TO_FX32(2.0), 2730, -2730, FLOAT_TO_FX32(-2.0) };
u16 Boss3__waitEndingChances[4][2] = {
    { 0x3333, 0xCCCC },
    { 0x4CCC, 0xB332 },
    { 0x6666, 0x9999 },
    { 0x7FFF, 0x7FFF },
};
u16 Boss3__dryAttackChances[4][3] = {
    { 0x4CCC, 0x7FFF, 0x3333 },
    { 0x6666, 0x6666, 0x6666 },
    { 0x7FFF, 0x3333, 0x4CCC },
    { 0x9999, 0x3333, 0x3333 },
};
VecFx32 Boss3__bubblePlaces[5] = {
    { FLOAT_TO_FX32(208.0), FLOAT_TO_FX32(15.0), FLOAT_TO_FX32(0.0) },
    { FLOAT_TO_FX32(215.0), FLOAT_TO_FX32(15.0), FLOAT_TO_FX32(-215.0) },
    { FLOAT_TO_FX32(-140.0), FLOAT_TO_FX32(15.0), FLOAT_TO_FX32(-140.0) },
    { FLOAT_TO_FX32(-215.0), FLOAT_TO_FX32(15.0), FLOAT_TO_FX32(215.0) },
    { FLOAT_TO_FX32(150.0), FLOAT_TO_FX32(15.0), FLOAT_TO_FX32(260.0) },
};
#else
NOT_DECOMPILED u8 Boss3__armOrder[4];
NOT_DECOMPILED u16 Boss3__angerThresholds[2];
NOT_DECOMPILED u16 Boss3__armPatternChances[3];
NOT_DECOMPILED u16 Boss3__smokeAnims[3];
NOT_DECOMPILED u16 Boss3__phaseThresholds[3];
NOT_DECOMPILED u16 Boss3__floodedAttackChances[3];
NOT_DECOMPILED u16 Boss3__spinSpeeds[4];
NOT_DECOMPILED u16 Boss3__baseDamageTable[4];
NOT_DECOMPILED fx32 Boss3__damageMultipliers[2];
NOT_DECOMPILED u16 Boss3__sweepSpeeds[4];
NOT_DECOMPILED u16 Boss3__pairCloseSpeeds[4];
NOT_DECOMPILED u16 Boss3__armStayTimes[4];
NOT_DECOMPILED u16 Boss3__armHitMatrixIDs[2][2];
NOT_DECOMPILED u16 Boss3__bubbleDelays[6];
NOT_DECOMPILED VecFx32 Boss3__cameraUp;
NOT_DECOMPILED u16 Boss3__armCountChances[4][2];
NOT_DECOMPILED u32 Boss3__armAimLeads[4];
NOT_DECOMPILED u16 Boss3__inkCounts[4][2];
NOT_DECOMPILED fx32 Boss3__armOffsets[4];
NOT_DECOMPILED u16 Boss3__waitEndingChances[4][2];
NOT_DECOMPILED u16 Boss3__dryAttackChances[4][3];
NOT_DECOMPILED VecFx32 Boss3__bubblePlaces[5];
#endif

#ifdef NON_MATCHING
u16 Boss3__pairStartAngles[2] = { 0x2000, 0xE000 };
s16 Boss3__spinHitbox[4] = { -24, -16, 24, 24 };
u16 Boss3__spinStartAngles[4] = { 0x6000, 0xE000, 0x2000, 0xA000 };
s16 Boss3__slamHitbox[4] = { -24, -24, 24, 24 };
s16 Boss3__inkDropHitbox[4] = { -16, -16, 16, 16 };
#else
NOT_DECOMPILED u16 Boss3__pairStartAngles[2];
NOT_DECOMPILED s16 Boss3__spinHitbox[4];
NOT_DECOMPILED u16 Boss3__spinStartAngles[4];
NOT_DECOMPILED s16 Boss3__slamHitbox[4];
NOT_DECOMPILED s16 Boss3__inkDropHitbox[4];
#endif
NOT_DECOMPILED void *Boss3__unused;
#ifdef NON_MATCHING
s16 Boss3__armHitboxes[3][4] = { { -26, -24, 26, -8 }, { -30, -50, 30, 24 }, { -31, -8, 31, 24 } };
s16 Boss3__armBodyHitboxes[3][4] = { { -50, -30, 16, -24 }, { -50, -30, 24, 30 }, { -20, -24, 20, 31 } };
u16 Boss3__inkAngles[4][4] = {
    { 0, 0, 0, 0 },
    { 0x18E3, 0, 0, 0 },
    { 0x18E3, 0xE71C, 0, 0 },
    { 0x31C7, 0xE71C, 0x18E3, 0 },
};
s32 Boss3__sweepArmOrders[3][4] = { { 3, 0, 2, 1 }, { 3, 2, 0, 1 }, { 3, 2, 1, 0 } };
const char *Boss3__paletteNames[16] = {
    "z3_atama1_pl", "z3_atama2_pl", "z3_atama3_pl", "z3_body_pl", "z3_eye_pl", "z3_fm_pl", "z3_hand_pl", "z3_htop1_pl", "z3_htop2_pl", "z3_htop3_pl",
    "z3_neck_pl", "z3_omeme_pl", "z3_r_pl", "z3_side_pl", "z3_under_pl", "z3_weakp_pl",
};
VecFx32 Boss3__smokePlaces[6] = {
    { 0x107FC0, FLOAT_TO_FX32(60.0), 0x83FE0 },
    { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(210.0), 0x107FC0 },
    { 0x83FE0, FLOAT_TO_FX32(40.0), FLOAT_TO_FX32(0.0) },
    { 0x107FC0, FLOAT_TO_FX32(110.0), FLOAT_TO_FX32(0.0) },
    { 0x83FE0, FLOAT_TO_FX32(20.0), 0x107FC0 },
    { 0x83FE0, FLOAT_TO_FX32(200.0), 0x107FC0 },
};
#else
NOT_DECOMPILED s16 Boss3__armHitboxes[3][4];
NOT_DECOMPILED s16 Boss3__armBodyHitboxes[3][4];
NOT_DECOMPILED u16 Boss3__inkAngles[4][4];
NOT_DECOMPILED s32 Boss3__sweepArmOrders[3][4];
NOT_DECOMPILED const char *Boss3__paletteNames[16];
NOT_DECOMPILED VecFx32 Boss3__smokePlaces[6];
#endif

#ifdef NON_MATCHING
#define aStage00 "stage_00"
#define aExc_3   "exc"
#define aBody_0  "body"
#define aMouth   "mouth"
#define aArmHit  "arm_hit"
#else
NOT_DECOMPILED const char aStage00[];
NOT_DECOMPILED const char aExc_3[];
NOT_DECOMPILED const char aBody_0[];
NOT_DECOMPILED const char aMouth[];
NOT_DECOMPILED const char aArmHit[];
#endif

// --------------------
// FUNCTION DECLS
// --------------------


// --------------------
// FUNCTIONS
// --------------------

// creates the arena: its models, lights, bubbles, the head and the four arms
NONMATCH_FUNC Boss3Stage *Boss3Stage__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

Task *task = CreateStageTask(Boss3Stage__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss3Stage);
Boss3Stage__sVars.Boss3Stage__TaskSingleton = task;

Boss3Stage *work = TaskGetWork(task, Boss3Stage);
TaskInitWork16(work);

GameObject__InitFromObject(&work->gameWork, mapObject, x, y);
SetTaskState(&work->gameWork.objWork, Boss3Stage__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss3Stage__Draw);
work->gameWork.objWork.flag |= 0x12;
work->gameWork.objWork.moveFlag |= 0xA300;

work->health       = 0x400;
work->floorHeight    = y;
work->waterHeight   = y;
work->waterLow    = y;
work->waterHigh    = y - 0x19C000;
work->stageStage  = Boss3Stage__State_Init;
work->isIntro    = 1;

BossHelpers__InitLights(&work->bossLights1);
Boss3Stage__LoadAssets(&work->assets);
Boss3Stage__LoadWaterLights(work, &work->bossLights2);
BossHelpers__Model__InitSystem();

AnimatorMDL__Init(&work->aniStage, ANIMATOR_FLAG_NONE);
AnimatorMDL__SetResource(&work->aniStage, gBossAssetFileList[1].fileData, 0, FALSE, FALSE);
work->aniStage.work.translation.x = 0;
work->aniStage.work.translation.y = -y;
work->aniStage.work.translation.z = 0;
work->aniStage.work.scale.x = 0x34CC;
work->aniStage.work.scale.y = 0x34CC;
work->aniStage.work.scale.z = 0x34CC;

AnimatorMDL__Init(&work->aniWater, ANIMATOR_FLAG_NONE);
AnimatorMDL__SetResource(&work->aniWater, gBossAssetFileList[2].fileData, 0, FALSE, FALSE);
work->aniWater.work.translation = work->aniStage.work.translation;
work->aniWater.work.scale       = work->aniStage.work.scale;

AnimatorMDL__Init(&work->aniWaterMotion, ANIMATOR_FLAG_NONE);
AnimatorMDL__SetResource(&work->aniWaterMotion, gBossAssetFileList[3].fileData, 0, FALSE, FALSE);
work->aniWaterMotion.work.translation = work->aniStage.work.translation;
work->aniWaterMotion.work.scale       = work->aniStage.work.scale;

AnimatorMDL__Init(&work->aniWaterSurface, ANIMATOR_FLAG_NONE);
AnimatorMDL__SetResource(&work->aniWaterSurface, gBossAssetFileList[4].fileData, 0, FALSE, FALSE);
BossHelpers__SetAnimation(&work->aniWaterSurface, B3D_ANIM_TEX_ANIM, work->assets.aniTextures, 0, NULL, TRUE);
work->aniWaterSurface.work.translation = work->aniStage.work.translation;
work->aniWaterSurface.work.scale       = work->aniStage.work.scale;
BossHelpers__SetAnimation(&work->aniWaterMotion, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 2, NULL, TRUE);

work->aniStage.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
NNS_G3dRenderObjSetCallBack(&work->aniStage.renderObj, BossHelpers__Model__RenderCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_C);
BossHelpers__Model__Init(work->aniStage.renderObj.resMdl, aStage00, 30, NULL, NULL);

NNSFndArchive arc;
NNS_FndMountArchive(&arc, aExc_3, gGameArchiveStage);
void *bubbleFile = NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_BOMB_WATER_BAC);
for (s32 i = 0; i < 5; i++)
{
    VRAMPixelKey pixels    = VRAMSystem__AllocTexture((u16)Sprite__GetTextureSize(bubbleFile), FALSE);
    VRAMPaletteKey palette = VRAMSystem__AllocPalette(Sprite__GetPaletteSize(bubbleFile), FALSE);
    AnimatorSprite3D__Init(&work->aniSprites[i], 0, bubbleFile, 1, ANIMATOR_FLAG_NONE, pixels, palette);
    work->aniSprites[i].work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_43;
    work->aniSprites[i].work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    work->aniSprites[i].animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
    work->aniSprites[i].work.scale.x = 0x1A66;
    work->aniSprites[i].work.scale.y = 0x1A66;
    work->aniSprites[i].work.scale.z = 0x1A66;
    work->bubbleDelay[i] = Boss3__bubbleDelays[i];
}
NNS_FndUnmountArchive(&arc);

Boss3 *boss = SpawnStageObject(MAPOBJECT_302, x, y, Boss3);
work->boss  = boss;
boss->stage = work;
for (s32 i = 0; i < 4; i++)
{
    Boss3Arm *arm = SpawnStageObjectParam(MAPOBJECT_303, x, y, Boss3Arm, (u8)i);
    work->arms[i] = arm;
    arm->stage    = work;
}

NNSFndArchive arcInk;
NNS_FndMountArchive(&arcInk, aExc_3, gGameArchiveStage);
NNS_G3dResDefaultSetup(NNS_FndGetArchiveFileByIndex(&arcInk, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_INK_NSBMD));
NNS_G3dResDefaultSetup(NNS_FndGetArchiveFileByIndex(&arcInk, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_BLD_NSBMD));
NNS_G3dResDefaultSetup(NNS_FndGetArchiveFileByIndex(&arcInk, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_C_INK_NSBMD));
NNS_FndUnmountArchive(&arcInk);

StageTask__InitSeqPlayer(&work->gameWork.objWork);
DisableSpatialVolume();

return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0xe4
	mov r3, #0x1500
	mov r4, r0
	mov r11, r1
	mov r10, r2
	mov r2, #0
	str r3, [sp]
	mov r0, #2
	ldr r5, =0x00000F54
	str r0, [sp, #4]
	ldr r0, =StageTask_Main
	ldr r1, =Boss3Stage__Destructor
	mov r3, r2
	str r5, [sp, #8]
	bl TaskCreate_
	ldr r1, =Boss3Stage__sVars
	str r0, [r1]
	bl GetTaskWork_
	mov r5, r0
	mov r0, #0
	mov r1, r5
	ldr r2, =0x00000F54
	bl MIi_CpuClear16
	mov r1, r4
	mov r0, r5
	mov r2, r11
	mov r3, r10
	bl GameObject__InitFromObject
	ldr r1, =Boss3Stage__State_Active
	ldr r0, =Boss3Stage__Draw
	str r1, [r5, #0xf4]
	str r0, [r5, #0xfc]
	ldr r0, [r5, #0x18]
	mov r1, #0x400
	orr r0, r0, #0x12
	str r0, [r5, #0x18]
	ldr r2, [r5, #0x1c]
	add r0, r5, #0x300
	orr r2, r2, #0xa300
	str r2, [r5, #0x1c]
	strh r1, [r0, #0xb8]
	str r10, [r5, #0x3c4]
	str r10, [r5, #0x3cc]
	str r10, [r5, #0x3d4]
	sub r0, r10, #0x19c000
	str r0, [r5, #0x3d8]
	ldr r1, =Boss3Stage__State_Init
	mov r0, #1
	str r1, [r5, #0x3b4]
	str r0, [r5, #0x414]
	add r0, r5, #0x24
	add r0, r0, #0x400
	bl BossHelpers__InitLights
	add r0, r5, #0x364
	bl Boss3Stage__LoadAssets
	mov r0, r5
	add r1, r5, #0x56
	add r1, r1, #0x400
	bl Boss3Stage__LoadWaterLights
	bl BossHelpers__Model__InitSystem
	add r4, r5, #0x108
	add r0, r4, #0x400
	mov r1, #0
	bl AnimatorMDL__Init
	mov r2, #0
	str r2, [sp]
	add r0, r4, #0x400
	ldr r1, =gBossAssetFileList
	mov r3, r2
	ldr r1, [r1, #8]
	bl AnimatorMDL__SetResource
	mov r1, #0
	str r1, [r4, #0x448]
	rsb r0, r10, #0
	str r0, [r4, #0x44c]
	str r1, [r4, #0x450]
	ldr r0, =0x000034CC
	str r0, [r4, #0x418]
	str r0, [r4, #0x41c]
	str r0, [r4, #0x420]
	add r0, r5, #0x24c
	add r6, r0, #0x400
	mov r0, r6
	bl AnimatorMDL__Init
	mov r2, #0
	ldr r0, =gBossAssetFileList
	str r2, [sp]
	ldr r1, [r0, #0x10]
	mov r0, r6
	mov r3, r2
	bl AnimatorMDL__SetResource
	add r0, r5, #0x550
	add r4, r6, #0x48
	ldmia r0, {r0, r1, r2}
	stmia r4, {r0, r1, r2}
	add r0, r5, #0x520
	add r3, r6, #0x18
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r4, r5, #0x790
	mov r0, r4
	mov r1, #0
	bl AnimatorMDL__Init
	mov r2, #0
	ldr r1, =gBossAssetFileList
	str r2, [sp]
	ldr r1, [r1, #0x18]
	mov r0, r4
	mov r3, r2
	bl AnimatorMDL__SetResource
	add r1, r5, #0x550
	add r7, r4, #0x48
	add r0, r5, #0xd4
	add r3, r4, #0x18
	add r4, r0, #0x800
	ldmia r1, {r0, r1, r2}
	stmia r7, {r0, r1, r2}
	add r6, r5, #0x520
	ldmia r6, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r4
	mov r1, #0
	bl AnimatorMDL__Init
	mov r2, #0
	ldr r1, =gBossAssetFileList
	str r2, [sp]
	ldr r1, [r1, #0x20]
	mov r0, r4
	mov r3, r2
	bl AnimatorMDL__SetResource
	mov r3, #0
	str r3, [sp]
	mov r0, #1
	str r0, [sp, #4]
	ldr r2, [r5, #0x36c]
	mov r0, r4
	mov r1, #3
	bl BossHelpers__SetAnimation
	add r0, r5, #0x550
	add r8, r4, #0x48
	ldmia r0, {r0, r1, r2}
	add r6, r4, #0x18
	stmia r8, {r0, r1, r2}
	add r7, r5, #0x520
	ldmia r7, {r0, r1, r2}
	stmia r6, {r0, r1, r2}
	mov r4, #1
	mov r1, #0
	stmia sp, {r1, r4}
	ldr r2, [r5, #0x368]
	mov r3, #2
	add r0, r5, #0x790
	bl BossHelpers__SetAnimation
	add r4, r5, #0x108
	mov r0, #4
	strb r0, [r4, #0x40a]
	mov r6, #3
	ldr r1, =BossHelpers__Model__RenderCallback
	add r0, r4, #0x490
	mov r2, #0
	mov r3, #6
	str r6, [sp]
	bl NNS_G3dRenderObjSetCallBack
	mov r3, #0
	str r3, [sp]
	ldr r0, [r4, #0x494]
	ldr r1, =aStage00
	mov r2, #0x1e
	bl BossHelpers__Model__Init
	ldr r1, =gGameArchiveStage
	add r0, sp, #0x7c
	ldr r2, [r1, #0]
	ldr r1, =aExc_3
	bl NNS_FndMountArchive
	add r0, sp, #0x7c
	mov r1, #0x31
	bl NNS_FndGetArchiveFileByIndex
	add r1, r5, #0x218
	mov r6, r0
	add r8, r1, #0x800
	mov r7, #0
	mov r9, r5
_02160D4C:
	mov r0, r6
	bl Sprite__GetTextureSize
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r1, #0
	bl VRAMSystem__AllocTexture
	mov r4, r0
	mov r0, r6
	bl Sprite__GetPaletteSize
	mov r1, #0
	bl VRAMSystem__AllocPalette
	mov r1, #0
	stmia sp, {r1, r4}
	str r0, [sp, #8]
	mov r0, r8
	mov r2, r6
	mov r3, #1
	bl AnimatorSprite3D__Init
	mov r0, #0x1c
	strb r0, [r9, #0xa22]
	mov r0, #7
	strb r0, [r9, #0xa23]
	ldr r0, [r9, #0xae4]
	mov r1, r7, lsl #1
	orr r0, r0, #4
	str r0, [r9, #0xae4]
	ldr r0, =Boss3__bubbleDelays
	add r8, r8, #0x104
	ldrh r1, [r0, r1]
	ldr r0, =0x00001A66
	str r0, [r9, #0xa30]
	str r0, [r9, #0xa34]
	str r0, [r9, #0xa38]
	add r0, r5, r7, lsl #2
	add r7, r7, #1
	str r1, [r0, #0xf40]
	add r9, r9, #0x104
	cmp r7, #5
	blt _02160D4C
	add r0, sp, #0x7c
	bl NNS_FndUnmountArchive
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	str r3, [sp, #0xc]
	ldr r0, =0x0000012E
	mov r1, r11
	mov r2, r10
	str r3, [sp, #0x10]
	bl GameObject__SpawnObject
	str r0, [r5, #0x374]
	mov r6, #0
	ldr r7, =0x0000012F
	str r5, [r0, #0xa3c]
	mov r4, r6
_02160E2C:
	str r4, [sp]
	str r4, [sp, #4]
	str r4, [sp, #8]
	mov r0, r7
	mov r1, r11
	mov r2, r10
	mov r3, r4
	str r4, [sp, #0xc]
	and r8, r6, #0xff
	str r8, [sp, #0x10]
	bl GameObject__SpawnObject
	add r1, r5, r6, lsl #2
	add r6, r6, #1
	str r0, [r1, #0x398]
	str r5, [r0, #0x374]
	cmp r6, #4
	blt _02160E2C
	ldr r1, =gGameArchiveStage
	add r0, sp, #0x14
	ldr r2, [r1, #0]
	ldr r1, =aExc_3
	bl NNS_FndMountArchive
	add r0, sp, #0x14
	mov r1, #0x19
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dResDefaultSetup
	add r0, sp, #0x14
	mov r1, #0x1c
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dResDefaultSetup
	add r0, sp, #0x14
	mov r1, #0x20
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dResDefaultSetup
	add r0, sp, #0x14
	bl NNS_FndUnmountArchive
	mov r0, r5
	bl StageTask__InitSeqPlayer
	bl DisableSpatialVolume
	mov r0, r5
	add sp, sp, #0xe4
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}

// creates the head of the octopus, with its model, the two arm hits and the palette animations
NONMATCH_FUNC Boss3 *Boss3__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

Task *task = CreateStageTask(Boss3__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss3);

Boss3 *work = TaskGetWork(task, Boss3);
TaskInitWork16(work);

GameObject__InitFromObject(&work->gameWork, mapObject, 0, y);
SetTaskState(&work->gameWork.objWork, Boss3__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss3__Draw);
work->gameWork.objWork.flag |= 0x10;
work->gameWork.objWork.moveFlag |= 0x8300;
Boss3Stage__LoadAssets(&work->assets);

AnimatorMDL__Init(&work->aniBody, ANIMATOR_FLAG_NONE);
AnimatorMDL__SetResource(&work->aniBody, gBossAssetFileList[0].fileData, 0, FALSE, FALSE);
work->aniBody.work.scale.x = 0x34CC;
work->aniBody.work.scale.y = 0x34CC;
work->aniBody.work.scale.z = 0x34CC;
work->aniBody.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
NNS_G3dRenderObjSetCallBack(&work->aniBody.renderObj, BossHelpers__Model__RenderCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_C);
BossHelpers__Model__Init(work->aniBody.renderObj.resMdl, aBody_0, 29, NULL, NULL);
BossHelpers__Model__Init(work->aniBody.renderObj.resMdl, aMouth, 28, NULL, NULL);

u16 matrixIDs[2][2];
matrixIDs[0][0] = Boss3__armHitMatrixIDs[0][0];
matrixIDs[0][1] = Boss3__armHitMatrixIDs[0][1];
matrixIDs[1][0] = Boss3__armHitMatrixIDs[1][0];
matrixIDs[1][1] = Boss3__armHitMatrixIDs[1][1];

for (s32 i = 0; i < 2; i++)
{
    AnimatorMDL__Init(&work->aniArmHit[i], ANIMATOR_FLAG_NONE);
    AnimatorMDL__SetResource(&work->aniArmHit[i], gBossAssetFileList[0].fileData, 3, FALSE, FALSE);
    work->aniArmHit[i].work.translation.x = 0;
    work->aniArmHit[i].work.translation.y = 0;
    work->aniArmHit[i].work.translation.z = 0;
    work->aniArmHit[i].work.scale.x = 0x34CC;
    work->aniArmHit[i].work.scale.y = 0x34CC;
    work->aniArmHit[i].work.scale.z = 0x34CC;
    work->aniArmHit[i].work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
    NNS_G3dRenderObjSetCallBack(&work->aniArmHit[i].renderObj, BossHelpers__Model__RenderCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_C);
    BossHelpers__Model__Init(work->aniArmHit[i].renderObj.resMdl, aArmHit, matrixIDs[i][1], NULL, NULL);
}

NNSFndArchive arc;
NNS_FndMountArchive(&arc, aExc_3, gGameArchiveStage);
for (s32 i = 0; i < 16; i++)
{
    void *file = NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BOSS3_Z3_ATAMA1_BPA + i);
    InitPaletteAnimator(&work->aniPalette[i], file, 0, ANIMATORBPA_FLAG_NONE, 5,
                        VRAMKEY_TO_ADDR(Asset3DSetup_GetPaletteFromName(NNS_G3dGetTex(gBossAssetFileList[0].fileData), Boss3__paletteNames[i])));
}
Boss3__SetPaletteAnim(work, 2);
NNS_FndUnmountArchive(&arc);

StageTask__InitSeqPlayer(&work->gameWork.objWork);
Boss3__Action_DecideNextAction(work, 0);

return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x7c
	mov r5, #0x1500
	mov r7, r0
	mov r6, r2
	mov r2, #0
	str r5, [sp]
	mov r4, #2
	ldr r0, =StageTask_Main
	ldr r1, =Boss3__Destructor
	mov r3, r2
	str r4, [sp, #4]
	sub r4, r5, #0x368
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r8, r0
	ldr r2, =0x00001198
	mov r1, r8
	mov r0, #0
	bl MIi_CpuClear16
	mov r1, r7
	mov r3, r6
	mov r0, r8
	mov r2, #0
	bl GameObject__InitFromObject
	ldr r1, =Boss3__State_Active
	ldr r0, =Boss3__Draw
	str r1, [r8, #0xf4]
	str r0, [r8, #0xfc]
	ldr r1, [r8, #0x18]
	add r0, r8, #0x22c
	orr r1, r1, #0x10
	str r1, [r8, #0x18]
	add r0, r0, #0x800
	ldr r1, [r8, #0x1c]
	orr r1, r1, #0x8300
	str r1, [r8, #0x1c]
	bl Boss3Stage__LoadAssets
	add r4, r8, #0x1cc
	add r0, r4, #0xc00
	mov r1, #0
	bl AnimatorMDL__Init
	mov r2, #0
	str r2, [sp]
	add r0, r4, #0xc00
	ldr r1, =gBossAssetFileList
	mov r3, r2
	ldr r1, [r1, #0]
	bl AnimatorMDL__SetResource
	ldr r1, =0x000034CC
	mov r0, #4
	str r1, [r4, #0xc18]
	str r1, [r4, #0xc1c]
	str r1, [r4, #0xc20]
	strb r0, [r4, #0xc0a]
	mov r0, #3
	str r0, [sp]
	add r0, r4, #0xc90
	ldr r1, =BossHelpers__Model__RenderCallback
	mov r2, #0
	mov r3, #6
	bl NNS_G3dRenderObjSetCallBack
	mov r3, #0
	str r3, [sp]
	ldr r0, [r4, #0xc94]
	ldr r1, =aBody_0
	mov r2, #0x1d
	bl BossHelpers__Model__Init
	mov r3, #0
	str r3, [sp]
	ldr r0, [r4, #0xc94]
	ldr r1, =aMouth
	mov r2, #0x1c
	bl BossHelpers__Model__Init
	ldr r0, =Boss3__armOrder
	mov r9, #0
	ldrh r2, [r0, #0x50]
	ldrh r1, [r0, #0x52]
	ldr r6, =0x000034CC
	strh r2, [sp, #0xc]
	strh r1, [sp, #0xe]
	ldrh r1, [r0, #0x54]
	ldrh r0, [r0, #0x56]
	add r7, sp, #0xc
	add r10, r8, #0xf10
	strh r1, [sp, #0x10]
	strh r0, [sp, #0x12]
	mov r5, #4
	mov r11, #3
	mov r4, r9
_02161084:
	mov r0, r10
	mov r1, #0
	bl AnimatorMDL__Init
	mov r0, #0
	str r0, [sp]
	ldr r1, =gBossAssetFileList
	mov r0, r10
	ldr r1, [r1, #0]
	mov r2, #3
	mov r3, #0
	bl AnimatorMDL__SetResource
	mov r0, #0
	str r0, [r10, #0x48]
	str r0, [r10, #0x4c]
	str r0, [r10, #0x50]
	str r6, [r10, #0x18]
	str r6, [r10, #0x1c]
	str r6, [r10, #0x20]
	strb r5, [r10, #0xa]
	ldr r1, =BossHelpers__Model__RenderCallback
	str r11, [sp]
	add r0, r10, #0x90
	mov r2, #0
	mov r3, #6
	bl NNS_G3dRenderObjSetCallBack
	str r4, [sp]
	add r2, r7, r9, lsl #2
	ldrh r2, [r2, #2]
	ldr r0, [r10, #0x94]
	ldr r1, =aArmHit
	mov r3, r4
	bl BossHelpers__Model__Init
	add r9, r9, #1
	add r10, r10, #0x144
	cmp r9, #2
	blt _02161084
	ldr r1, =gGameArchiveStage
	add r0, sp, #0x14
	ldr r2, [r1, #0]
	ldr r1, =aExc_3
	bl NNS_FndMountArchive
	add r0, r8, #0x3cc
	ldr r6, =Boss3__paletteNames
	ldr r4, =gBossAssetFileList
	add r10, r0, #0x800
	mov r9, #0
	add r11, sp, #0x14
	mov r5, #5
_02161144:
	mov r0, r11
	add r1, r9, #9
	bl NNS_FndGetArchiveFileByIndex
	mov r7, r0
	ldr r0, [r4, #0]
	bl NNS_G3dGetTex
	ldr r1, [r6, r9, lsl #2]
	bl Asset3DSetup_GetPaletteFromName
	str r5, [sp]
	mov r2, #0
	str r0, [sp, #4]
	mov r1, r7
	mov r0, r10
	mov r3, r2
	bl InitPaletteAnimator
	add r9, r9, #1
	add r10, r10, #0x20
	cmp r9, #0x10
	blt _02161144
	mov r0, r8
	mov r1, #2
	bl Boss3__SetPaletteAnim
	add r0, sp, #0x14
	bl NNS_FndUnmountArchive
	mov r0, r8
	bl StageTask__InitSeqPlayer
	mov r0, r8
	mov r1, #0
	bl Boss3__Action_DecideNextAction
	mov r0, r8
	add sp, sp, #0x7c
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}

// creates the ink ball the octopus spits
NONMATCH_FUNC GameObjectTask *Boss3SplatInk__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
Task *task = CreateStageTask(Boss3SplatInk__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss3SplatInk);

Boss3SplatInk *work = TaskGetWork(task, Boss3SplatInk);
TaskInitWork16(work);

GameObject__InitFromObject(&work->gameWork, mapObject, x, y);
SetTaskState(&work->gameWork.objWork, Boss3SplatInk__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss3SplatInk__Draw);
SetTaskCollideFunc(&work->gameWork.objWork, Boss3SplatInk__Collide);
work->gameWork.objWork.flag |= 0x10;
work->gameWork.objWork.moveFlag |= 0x8200;
Boss3Stage__LoadAssets(&work->assets);

ObjRect__SetBox2D(&work->gameWork.colliders[1].rect, Boss3__inkDropHitbox[0], Boss3__inkDropHitbox[1], Boss3__inkDropHitbox[2], Boss3__inkDropHitbox[3]);
work->gameWork.colliders[1].parent   = &work->gameWork.objWork;
work->gameWork.colliders[1].onAttack = Boss3SplatInk__OnHit;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

NNSFndArchive arc;
NNS_FndMountArchive(&arc, aExc_3, gGameArchiveStage);
AnimatorMDL__Init(&work->aniDrop, ANIMATOR_FLAG_NONE);
AnimatorMDL__SetResource(&work->aniDrop, NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_INK_NSBMD), 0, FALSE, FALSE);
work->aniDrop.work.translation.x = 0;
work->aniDrop.work.translation.y = 0;
work->aniDrop.work.translation.z = 0;
work->aniDrop.work.scale.x = 0x34CC;
work->aniDrop.work.scale.y = 0x34CC;
work->aniDrop.work.scale.z = 0x34CC;
AnimatorMDL__Init(&work->aniBurst, ANIMATOR_FLAG_NONE);
AnimatorMDL__SetResource(&work->aniBurst, NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_INK_NSBMD), 1, FALSE, FALSE);
work->aniBurst.work.translation.x = 0;
work->aniBurst.work.translation.y = 0;
work->aniBurst.work.translation.z = 0;
work->aniBurst.work.scale.x = 0x34CC;
work->aniBurst.work.scale.y = 0x34CC;
work->aniBurst.work.scale.z = 0x34CC;
NNS_FndUnmountArchive(&arc);

StageTask__InitSeqPlayer(&work->gameWork.objWork);
Boss3SplatInk__Action_DecideNextAction(work, 0);

return (GameObjectTask *)work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x74
	mov r3, #0x1500
	mov r7, r0
	mov r6, r1
	mov r5, r2
	str r3, [sp]
	mov r0, #2
	mov r2, #0
	str r0, [sp, #4]
	ldr r4, =0x00000698
	ldr r0, =StageTask_Main
	ldr r1, =Boss3SplatInk__Destructor
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x00000698
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	mov r1, r7
	mov r2, r6
	mov r3, r5
	mov r0, r4
	bl GameObject__InitFromObject
	ldr r1, =Boss3SplatInk__State_Active
	ldr r0, =Boss3SplatInk__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r1, =Boss3SplatInk__Collide
	add r0, r4, #0x364
	str r1, [r4, #0x108]
	ldr r1, [r4, #0x18]
	orr r1, r1, #0x10
	str r1, [r4, #0x18]
	ldr r1, [r4, #0x1c]
	orr r1, r1, #0x8200
	str r1, [r4, #0x1c]
	bl Boss3Stage__LoadAssets
	ldr r3, =Boss3__pairStartAngles
	add r0, r4, #0x258
	ldrsh r1, [r3, #0x22]
	str r1, [sp]
	ldrsh r1, [r3, #0x1c]
	ldrsh r2, [r3, #0x1e]
	ldrsh r3, [r3, #0x20]
	bl ObjRect__SetBox2D
	ldr r1, =Boss3SplatInk__OnHit
	str r4, [r4, #0x274]
	str r1, [r4, #0x278]
	ldr r2, [r4, #0x270]
	ldr r1, =aExc_3
	bic r2, r2, #4
	str r2, [r4, #0x270]
	ldr r2, =gGameArchiveStage
	add r0, sp, #0xc
	ldr r2, [r2, #0]
	bl NNS_FndMountArchive
	add r0, r4, #0x410
	mov r1, #0
	bl AnimatorMDL__Init
	add r0, sp, #0xc
	mov r1, #0x19
	bl NNS_FndGetArchiveFileByIndex
	mov r2, #0
	mov r1, r0
	add r0, r4, #0x410
	mov r3, r2
	str r2, [sp]
	bl AnimatorMDL__SetResource
	mov r1, #0
	str r1, [r4, #0x458]
	str r1, [r4, #0x45c]
	ldr r2, =0x000034CC
	str r1, [r4, #0x460]
	str r2, [r4, #0x428]
	add r5, r4, #0x154
	str r2, [r4, #0x42c]
	add r0, r5, #0x400
	str r2, [r4, #0x430]
	bl AnimatorMDL__Init
	add r0, sp, #0xc
	mov r1, #0x19
	bl NNS_FndGetArchiveFileByIndex
	mov r1, r0
	mov r3, #0
	add r0, r5, #0x400
	mov r2, #1
	str r3, [sp]
	bl AnimatorMDL__SetResource
	mov r0, #0
	str r0, [r5, #0x448]
	str r0, [r5, #0x44c]
	str r0, [r5, #0x450]
	ldr r1, =0x000034CC
	add r0, sp, #0xc
	str r1, [r5, #0x418]
	str r1, [r5, #0x41c]
	str r1, [r5, #0x420]
	bl NNS_FndUnmountArchive
	mov r0, r4
	bl StageTask__InitSeqPlayer
	mov r0, r4
	mov r1, #0
	bl Boss3SplatInk__Action_DecideNextAction
	mov r0, r4
	add sp, sp, #0x74
	ldmia sp!, {r4, r5, r6, r7, pc}

// clang-format on
#endif
}

// creates the ink that darkens the arena
NONMATCH_FUNC GameObjectTask *Boss3DimInk__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
Task *task = CreateStageTask(Boss3DimInk__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss3DimInk);

Boss3DimInk *work = TaskGetWork(task, Boss3DimInk);
TaskInitWork16(work);

GameObject__InitFromObject(&work->gameWork, mapObject, x, y);
SetTaskState(&work->gameWork.objWork, Boss3DimInk__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss3DimInk__Draw);
work->gameWork.objWork.flag |= 0x10;
work->gameWork.objWork.moveFlag |= 0x8300;
Boss3Stage__LoadAssets(&work->assets);

NNSFndArchive arc;
NNS_FndMountArchive(&arc, aExc_3, gGameArchiveStage);
AnimatorMDL__Init(&work->aniCloud, ANIMATOR_FLAG_NONE);
AnimatorMDL__SetResource(&work->aniCloud, NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_BLD_NSBMD), 0, FALSE, FALSE);
work->aniCloud.work.translation.x = 0;
work->aniCloud.work.translation.y = 0;
work->aniCloud.work.translation.z = 0;
work->aniCloud.work.scale.x = 0xC5FD0;
work->aniCloud.work.scale.y = 0xE6FC8;
work->aniCloud.work.scale.z = 0x1ACF98;
AnimatorMDL__Init(&work->aniSpread, ANIMATOR_FLAG_NONE);
AnimatorMDL__SetResource(&work->aniSpread, NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_BLD_NSBMD), 1, FALSE, FALSE);
work->aniSpread.work.translation.x = 0;
work->aniSpread.work.translation.y = 0;
work->aniSpread.work.translation.z = 0;
work->aniSpread.work.scale.x = 0x34CC;
work->aniSpread.work.scale.y = 0x34CC;
work->aniSpread.work.scale.z = 0x34CC;
AnimatorMDL__Init(&work->aniMouth, ANIMATOR_FLAG_NONE);
AnimatorMDL__SetResource(&work->aniMouth, NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_BLD_NSBMD), 2, FALSE, FALSE);
work->aniMouth.work.translation.x = 0;
work->aniMouth.work.translation.y = 0;
work->aniMouth.work.translation.z = 0;
work->aniMouth.work.scale.x = 0x34CC;
work->aniMouth.work.scale.y = 0x34CC;
work->aniMouth.work.scale.z = 0x34CC;
NNS_FndUnmountArchive(&arc);

work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
work->stateInk = Boss3DimInk__InkState_InitSpread;

return (GameObjectTask *)work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x74
	mov r3, #0x1500
	mov r7, r0
	mov r6, r1
	mov r5, r2
	str r3, [sp]
	mov r0, #2
	mov r2, #0
	str r0, [sp, #4]
	ldr r4, =0x0000079C
	ldr r0, =StageTask_Main
	ldr r1, =Boss3DimInk__Destructor
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x0000079C
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	mov r1, r7
	mov r2, r6
	mov r3, r5
	mov r0, r4
	bl GameObject__InitFromObject
	ldr r1, =Boss3DimInk__State_Active
	ldr r0, =Boss3DimInk__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r1, [r4, #0x18]
	add r0, r4, #0x364
	orr r1, r1, #0x10
	str r1, [r4, #0x18]
	ldr r1, [r4, #0x1c]
	orr r1, r1, #0x8300
	str r1, [r4, #0x1c]
	bl Boss3Stage__LoadAssets
	ldr r2, =gGameArchiveStage
	ldr r1, =aExc_3
	ldr r2, [r2, #0]
	add r0, sp, #0xc
	bl NNS_FndMountArchive
	add r0, r4, #0x3d0
	mov r1, #0
	bl AnimatorMDL__Init
	add r0, sp, #0xc
	mov r1, #0x1c
	bl NNS_FndGetArchiveFileByIndex
	mov r2, #0
	mov r1, r0
	add r0, r4, #0x3d0
	mov r3, r2
	str r2, [sp]
	bl AnimatorMDL__SetResource
	mov r1, #0
	str r1, [r4, #0x418]
	str r1, [r4, #0x41c]
	ldr r2, =0x000C5FD0
	str r1, [r4, #0x420]
	ldr r0, =0x000E6FC8
	str r2, [r4, #0x3e8]
	str r0, [r4, #0x3ec]
	ldr r0, =0x001ACF98
	add r6, r4, #0x114
	str r0, [r4, #0x3f0]
	add r0, r6, #0x400
	bl AnimatorMDL__Init
	add r0, sp, #0xc
	mov r1, #0x1c
	bl NNS_FndGetArchiveFileByIndex
	mov r1, r0
	mov r3, #0
	add r0, r6, #0x400
	mov r2, #1
	str r3, [sp]
	bl AnimatorMDL__SetResource
	mov r1, #0
	str r1, [r6, #0x448]
	str r1, [r6, #0x44c]
	add r5, r4, #0x258
	ldr r2, =0x000034CC
	str r1, [r6, #0x450]
	str r2, [r6, #0x418]
	str r2, [r6, #0x41c]
	add r0, r5, #0x400
	str r2, [r6, #0x420]
	bl AnimatorMDL__Init
	add r0, sp, #0xc
	mov r1, #0x1c
	bl NNS_FndGetArchiveFileByIndex
	mov r1, r0
	mov r3, #0
	add r0, r5, #0x400
	mov r2, #2
	str r3, [sp]
	bl AnimatorMDL__SetResource
	mov r0, #0
	str r0, [r5, #0x448]
	str r0, [r5, #0x44c]
	str r0, [r5, #0x450]
	ldr r1, =0x000034CC
	add r0, sp, #0xc
	str r1, [r5, #0x418]
	str r1, [r5, #0x41c]
	str r1, [r5, #0x420]
	bl NNS_FndUnmountArchive
	ldr r1, [r4, #0x20]
	ldr r0, =Boss3DimInk__InkState_InitSpread
	orr r1, r1, #0x20
	str r1, [r4, #0x20]
	str r0, [r4, #0x378]
	mov r0, r4
	add sp, sp, #0x74
	ldmia sp!, {r4, r5, r6, r7, pc}

// clang-format on
#endif
}

// creates the puffs of smoke of an ink hit
NONMATCH_FUNC GameObjectTask *Boss3InkSmoke__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(mapObject);
UNUSED(x);
UNUSED(y);
UNUSED(type);

Task *task = CreateStageTask(Boss3InkSmoke__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1A00, TASK_GROUP(4), Boss3InkSmoke);

Boss3InkSmoke *work = TaskGetWork(task, Boss3InkSmoke);
TaskInitWork16(work);

SetTaskState(&work->gameWork.objWork, Boss3InkSmoke__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss3InkSmoke__Draw);
work->gameWork.objWork.flag |= 0x10;
work->gameWork.objWork.moveFlag |= 0x1300;

NNSFndArchive arc;
NNS_FndMountArchive(&arc, aExc_3, gGameArchiveStage);
void *smokeFile = NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_INKSMOKE_BAC);
for (s32 i = 0; i < 3; i++)
{
    VRAMPixelKey pixels    = VRAMSystem__AllocTexture((u16)Sprite__GetTextureSize(smokeFile), FALSE);
    VRAMPaletteKey palette = VRAMSystem__AllocPalette(Sprite__GetPaletteSize(smokeFile), FALSE);
    AnimatorSprite3D__Init(&work->aniSprite[i], 0, smokeFile, Boss3__smokeAnims[i], ANIMATOR_FLAG_NONE, pixels, palette);
    work->aniSprite[i].work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_43;
    work->aniSprite[i].work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    work->aniSprite[i].animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
    work->aniSprite[i].work.scale.x = 0x34CC;
    work->aniSprite[i].work.scale.y = 0x34CC;
    work->aniSprite[i].work.scale.z = 0x34CC;
    AnimatorSprite3D__ProcessAnimation(&work->aniSprite[i], NULL, NULL);
}
NNS_FndUnmountArchive(&arc);

work->stateSmoke = Boss3InkSmoke__SmokeState_Init;

return (GameObjectTask *)work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x74
	mov r0, #0x1a00
	str r0, [sp]
	mov r4, #4
	mov r2, #0
	str r4, [sp, #4]
	add r4, r4, #0x6b0
	ldr r0, =StageTask_Main
	ldr r1, =Boss3InkSmoke__Destructor
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r6, r0
	ldr r2, =0x000006B4
	mov r1, r6
	mov r0, #0
	bl MIi_CpuClear16
	ldr r1, =Boss3InkSmoke__State_Active
	ldr r0, =Boss3InkSmoke__Draw
	str r1, [r6, #0xf4]
	str r0, [r6, #0xfc]
	ldr r0, [r6, #0x18]
	ldr r1, =gGameArchiveStage
	orr r0, r0, #0x10
	str r0, [r6, #0x18]
	ldr r2, [r6, #0x1c]
	add r0, sp, #0xc
	orr r2, r2, #0x1300
	str r2, [r6, #0x1c]
	ldr r2, [r1, #0]
	ldr r1, =aExc_3
	bl NNS_FndMountArchive
	add r0, sp, #0xc
	mov r1, #0x1f
	bl NNS_FndGetArchiveFileByIndex
	mov r8, #0
	ldr r11, =Boss3__smokeAnims
	mov r7, r0
	mov r10, r6
	add r9, r6, #0x3a8
	mov r4, r8
_02161690:
	mov r0, r7
	bl Sprite__GetTextureSize
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r1, #0
	bl VRAMSystem__AllocTexture
	mov r5, r0
	mov r0, r7
	bl Sprite__GetPaletteSize
	mov r1, #0
	bl VRAMSystem__AllocPalette
	mov r3, r8, lsl #1
	stmia sp, {r4, r5}
	str r0, [sp, #8]
	ldrh r3, [r11, r3]
	mov r0, r9
	mov r1, r4
	mov r2, r7
	bl AnimatorSprite3D__Init
	mov r0, #0x1c
	strb r0, [r10, #0x3b2]
	mov r0, #7
	strb r0, [r10, #0x3b3]
	ldr r1, [r10, #0x474]
	mov r0, r9
	orr r1, r1, #4
	str r1, [r10, #0x474]
	ldr r1, =0x000034CC
	str r1, [r10, #0x3c0]
	str r1, [r10, #0x3c4]
	str r1, [r10, #0x3c8]
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite3D__ProcessAnimation
	add r8, r8, #1
	add r9, r9, #0x104
	add r10, r10, #0x104
	cmp r8, #3
	blt _02161690
	add r0, sp, #0xc
	bl NNS_FndUnmountArchive
	ldr r1, =Boss3InkSmoke__SmokeState_Init
	mov r0, r6
	str r1, [r6, #0x378]
	add sp, sp, #0x74
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}

// creates the ink that covers the screen
NONMATCH_FUNC GameObjectTask *Boss3ScreenSplatInk__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
Task *task = CreateStageTask(Boss3ScreenSplatInk__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss3ScreenSplatInk);

Boss3ScreenSplatInk *work = TaskGetWork(task, Boss3ScreenSplatInk);
TaskInitWork16(work);

GameObject__InitFromObject(&work->gameWork, mapObject, x, y);
SetTaskState(&work->gameWork.objWork, Boss3ScreenSplatInk__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss3ScreenSplatInk__Draw);
work->gameWork.objWork.flag |= 0x10;
work->gameWork.objWork.moveFlag |= 0x8300;
Boss3Stage__LoadAssets(&work->assets);

NNSFndArchive arc;
NNS_FndMountArchive(&arc, aExc_3, gGameArchiveStage);
AnimatorMDL__Init(&work->aniInk, ANIMATOR_FLAG_NONE);
AnimatorMDL__SetResource(&work->aniInk, NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_C_INK_NSBMD), 0, FALSE, FALSE);
work->aniInk.work.translation.x = 0;
work->aniInk.work.translation.y = 0;
work->aniInk.work.translation.z = 0;
work->aniInk.work.scale.x = 0x34CC;
work->aniInk.work.scale.y = 0x34CC;
work->aniInk.work.scale.z = 0x34CC;
NNS_FndUnmountArchive(&arc);

return (GameObjectTask *)work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x74
	mov r3, #0x1500
	mov r7, r0
	mov r6, r1
	mov r5, r2
	str r3, [sp]
	mov r0, #2
	mov r2, #0
	str r0, [sp, #4]
	ldr r4, =0x000004EC
	ldr r0, =StageTask_Main
	ldr r1, =Boss3ScreenSplatInk__Destructor
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x000004EC
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	mov r1, r7
	mov r2, r6
	mov r3, r5
	mov r0, r4
	bl GameObject__InitFromObject
	ldr r1, =Boss3ScreenSplatInk__State_Active
	ldr r0, =Boss3ScreenSplatInk__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r1, [r4, #0x18]
	add r0, r4, #0x364
	orr r1, r1, #0x10
	str r1, [r4, #0x18]
	ldr r1, [r4, #0x1c]
	orr r1, r1, #0x8300
	str r1, [r4, #0x1c]
	bl Boss3Stage__LoadAssets
	ldr r2, =gGameArchiveStage
	ldr r1, =aExc_3
	ldr r2, [r2, #0]
	add r0, sp, #0xc
	bl NNS_FndMountArchive
	add r0, r4, #0x3a8
	mov r1, #0
	bl AnimatorMDL__Init
	add r0, sp, #0xc
	mov r1, #0x20
	bl NNS_FndGetArchiveFileByIndex
	mov r2, #0
	mov r1, r0
	add r0, r4, #0x3a8
	mov r3, r2
	str r2, [sp]
	bl AnimatorMDL__SetResource
	mov r0, #0
	str r0, [r4, #0x3f0]
	str r0, [r4, #0x3f4]
	str r0, [r4, #0x3f8]
	ldr r1, =0x000034CC
	add r0, sp, #0xc
	str r1, [r4, #0x3c0]
	str r1, [r4, #0x3c4]
	str r1, [r4, #0x3c8]
	bl NNS_FndUnmountArchive
	mov r0, r4
	add sp, sp, #0x74
	ldmia sp!, {r4, r5, r6, r7, pc}

// clang-format on
#endif
}

// creates one of the four arms; type is its number
NONMATCH_FUNC GameObjectTask *Boss3Arm__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
Task *task = CreateStageTask(Boss3Arm__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss3Arm);

Boss3Arm *work = TaskGetWork(task, Boss3Arm);
TaskInitWork16(work);

GameObject__InitFromObject(&work->gameWork, mapObject, x, y);
SetTaskState(&work->gameWork.objWork, Boss3Arm__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss3Arm__Draw);
SetTaskCollideFunc(&work->gameWork.objWork, Boss3Arm__Collide);
work->gameWork.objWork.flag |= 0x10;
work->gameWork.objWork.moveFlag |= 0x8300;
work->armNumber = type;
Boss3Stage__LoadAssets(&work->assets);

ObjRect__SetAttackStat(&work->gameWork.colliders[0], 0, 0);
ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 0, 0x3F);
ObjRect__SetBox2D(&work->gameWork.colliders[0].rect, Boss3__armHitboxes[0][0], Boss3__armHitboxes[0][1], Boss3__armHitboxes[0][2], Boss3__armHitboxes[0][3]);
work->gameWork.colliders[0].parent = &work->gameWork.objWork;
ObjRect__SetOnDefend(&work->gameWork.colliders[0], work->armNumber == 0 ? Boss3Arm__OnDefend_Regular : Boss3Arm__OnDefend_Weakpoint);
work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

ObjRect__SetAttackStat(&work->gameWork.colliders[1], 2, 0x40);
ObjRect__SetDefenceStat(&work->gameWork.colliders[1], 0, 0x3F);
ObjRect__SetBox2D(&work->gameWork.colliders[1].rect, Boss3__armHitboxes[1][0], Boss3__armHitboxes[1][1], Boss3__armHitboxes[1][2], Boss3__armHitboxes[1][3]);
work->gameWork.colliders[1].parent = &work->gameWork.objWork;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

ObjRect__SetAttackStat(&work->gameWork.colliders[2], 2, 0);
ObjRect__SetDefenceStat(&work->gameWork.colliders[2], 0, 0);
work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_DISABLE_ATK_RESPONSE | OBS_RECT_WORK_FLAG_DISABLE_DEF_RESPONSE;
ObjRect__SetOnDefend(&work->gameWork.colliders[2], Boss3Arm__OnDefend_Solid);
ObjRect__SetBox2D(&work->gameWork.colliders[2].rect, Boss3__armHitboxes[2][0], Boss3__armHitboxes[2][1], Boss3__armHitboxes[2][2], Boss3__armHitboxes[2][3]);
work->gameWork.colliders[2].parent = &work->gameWork.objWork;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

AnimatorMDL__Init(&work->aniArm, ANIMATOR_FLAG_NONE);
if (type == 0)
    AnimatorMDL__SetResource(&work->aniArm, gBossAssetFileList[0].fileData, 1, FALSE, FALSE);
else if ((u32)type >= 1)
    AnimatorMDL__SetResource(&work->aniArm, gBossAssetFileList[0].fileData, 2, FALSE, FALSE);

work->aniArm.work.translation.x = 0;
work->aniArm.work.translation.y = 0;
work->aniArm.work.translation.z = 0;
work->aniArm.work.scale.x = 0x34CC;
work->aniArm.work.scale.y = 0x34CC;
work->aniArm.work.scale.z = 0x34CC;
work->aniArm.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
NNS_G3dRenderObjSetCallBack(&work->aniArm.renderObj, BossHelpers__Model__RenderCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_C);

if (type == 0)
    BossHelpers__Model__Init(work->aniArm.renderObj.resMdl, aArmHit, 29, NULL, NULL);
else if (type == 1)
    BossHelpers__Model__Init(work->aniArm.renderObj.resMdl, aArmHit, 29, NULL, NULL);

work->reach = 0x78000;
work->height = 0x32000;
StageTask__InitSeqPlayer(&work->gameWork.objWork);
Boss3Arm__SetAction(work, 0);

return (GameObjectTask *)work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0xc
	mov r4, #0x1500
	mov r8, r0
	mov r7, r1
	mov r6, r2
	str r4, [sp]
	mov r4, #2
	str r4, [sp, #4]
	mov r4, #0x610
	ldr r0, =StageTask_Main
	ldr r1, =Boss3Arm__Destructor
	mov r2, #0
	mov r5, r3
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	mov r1, r4
	mov r2, #0x610
	bl MIi_CpuClear16
	mov r1, r8
	mov r2, r7
	mov r3, r6
	mov r0, r4
	bl GameObject__InitFromObject
	ldr r1, =Boss3Arm__State_Active
	ldr r0, =Boss3Arm__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r1, =Boss3Arm__Collide
	add r0, r4, #0x364
	str r1, [r4, #0x108]
	ldr r1, [r4, #0x18]
	orr r1, r1, #0x10
	str r1, [r4, #0x18]
	ldr r1, [r4, #0x1c]
	orr r1, r1, #0x8300
	str r1, [r4, #0x1c]
	str r5, [r4, #0x380]
	bl Boss3Stage__LoadAssets
	mov r1, #0
	add r0, r4, #0x218
	mov r2, r1
	bl ObjRect__SetAttackStat
	add r0, r4, #0x218
	mov r1, #0
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	ldr r3, =Boss3__pairStartAngles
	add r0, r4, #0x218
	ldrsh r1, [r3, #0x42]
	str r1, [sp]
	ldrsh r1, [r3, #0x3c]
	ldrsh r2, [r3, #0x3e]
	ldrsh r3, [r3, #0x40]
	bl ObjRect__SetBox2D
	str r4, [r4, #0x234]
	ldr r0, [r4, #0x380]
	cmp r0, #0
	ldreq r0, =Boss3Arm__OnDefend_Regular
	ldrne r0, =Boss3Arm__OnDefend_Weakpoint
	str r0, [r4, #0x23c]
	ldr r1, [r4, #0x230]
	add r0, r4, #0x258
	orr r1, r1, #0x400
	bic r3, r1, #4
	mov r1, #2
	mov r2, #0x40
	str r3, [r4, #0x230]
	bl ObjRect__SetAttackStat
	add r0, r4, #0x258
	mov r1, #0
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	ldr r3, =Boss3__pairStartAngles
	add r0, r4, #0x258
	ldrsh r1, [r3, #0x4a]
	str r1, [sp]
	ldrsh r1, [r3, #0x44]
	ldrsh r2, [r3, #0x46]
	ldrsh r3, [r3, #0x48]
	bl ObjRect__SetBox2D
	str r4, [r4, #0x274]
	ldr r1, [r4, #0x270]
	add r0, r4, #0x298
	bic r1, r1, #4
	str r1, [r4, #0x270]
	mov r1, #2
	mov r2, #0
	bl ObjRect__SetAttackStat
	mov r1, #0
	add r0, r4, #0x298
	mov r2, r1
	bl ObjRect__SetDefenceStat
	ldr r1, [r4, #0x2b0]
	ldr r0, =Boss3Arm__OnDefend_Solid
	orr r1, r1, #0xc0
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x2bc]
	ldr r3, =Boss3__pairStartAngles
	add r0, r4, #0x298
	ldrsh r1, [r3, #0x52]
	str r1, [sp]
	ldrsh r1, [r3, #0x4c]
	ldrsh r2, [r3, #0x4e]
	ldrsh r3, [r3, #0x50]
	bl ObjRect__SetBox2D
	str r4, [r4, #0x2b4]
	ldr r0, [r4, #0x2b0]
	add r6, r4, #0xcc
	bic r0, r0, #4
	str r0, [r4, #0x2b0]
	add r0, r6, #0x400
	mov r1, #0
	bl AnimatorMDL__Init
	cmp r5, #0
	bne _02161AA4
	mov r3, #0
	ldr r0, =gBossAssetFileList
	str r3, [sp]
	ldr r1, [r0, #0]
	add r0, r6, #0x400
	mov r2, #1
	bl AnimatorMDL__SetResource
	b _02161AC8
_02161AA4:
	cmp r5, #1
	blo _02161AC8
	mov r3, #0
	ldr r0, =gBossAssetFileList
	str r3, [sp]
	ldr r1, [r0, #0]
	add r0, r6, #0x400
	mov r2, #2
	bl AnimatorMDL__SetResource
_02161AC8:
	mov r2, #0
	str r2, [r6, #0x448]
	str r2, [r6, #0x44c]
	ldr r0, =0x000034CC
	str r2, [r6, #0x450]
	str r0, [r6, #0x418]
	str r0, [r6, #0x41c]
	str r0, [r6, #0x420]
	mov r0, #4
	ldr r1, =BossHelpers__Model__RenderCallback
	strb r0, [r6, #0x40a]
	mov r7, #3
	add r0, r6, #0x490
	mov r3, #6
	str r7, [sp]
	bl NNS_G3dRenderObjSetCallBack
	cmp r5, #0
	bne _02161B2C
	mov r3, #0
	str r3, [sp]
	ldr r0, [r6, #0x494]
	ldr r1, =aArmHit
	mov r2, #0x1d
	bl BossHelpers__Model__Init
	b _02161B4C
_02161B2C:
	cmp r5, #1
	bne _02161B4C
	mov r3, #0
	str r3, [sp]
	ldr r0, [r6, #0x494]
	ldr r1, =aArmHit
	mov r2, #0x1d
	bl BossHelpers__Model__Init
_02161B4C:
	mov r1, #0x78000
	mov r0, r4
	str r1, [r4, #0x46c]
	mov r1, #0x32000
	str r1, [r4, #0x470]
	bl StageTask__InitSeqPlayer
	mov r0, r4
	mov r1, #0
	bl Boss3Arm__SetAction
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}

// clang-format on
#endif
}

// marks that ink is on the screen
void Boss3__SetInkSplatFlag(void)
{
    Boss3Stage *work = TaskGetWork(Boss3Stage__sVars.Boss3Stage__TaskSingleton, Boss3Stage);
    work->isScreenSplashed  = 1;
}

// the stage's files, taken from the boss archive
void Boss3Stage__LoadAssets(Boss3Assets *work)
{
    work->background = MapFarSys__GetAsset();

    NNSFndArchive arc;
    NNS_FndMountArchive(&arc, aExc_3, gGameArchiveStage);
    work->aniJoints      = NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BOSS3_NSBCA);
    work->aniTextures    = NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BOSS3_NSBTA);
    work->drawStateWater = NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_Z3BOSS_WATER_BSD);
    NNS_FndUnmountArchive(&arc);
}

//? matched C. The check differs in position.x, likely from the order GCC reads the player's x and calls GetSpatialAudioDropoffRate: not verified
void Boss3Stage__ProcessSpatialAudio(NNSSndHandle *handle, u16 angle)
{
    VecFx32 position = { 0 };

    s16 angleSigned = angle - BossHelpers__Arena__GetAngle(gPlayer->objWork.position.x, 0x40000, 0x6BAA99);
    u16 angleFinal  = angleSigned;
    if (angleFinal >= 0x8000)
    {
        angleFinal = angleSigned - 0x8000;
        position.x = gPlayer->objWork.position.x - MultiplyFX(GetSpatialAudioDropoffRate(), SinFX((u16)(s32)angleFinal));
        ProcessSpatialSfx(handle, &position);
    }
    else
    {
        position.x = gPlayer->objWork.position.x + MultiplyFX(GetSpatialAudioDropoffRate(), SinFX((u16)(s32)angleFinal));
        ProcessSpatialSfx(handle, &position);
    }
}

// draws the player, unless the stage hides him or the water covers him
void Boss3__DrawPlayer(void)
{
    Player *work      = TaskGetWorkCurrent(Player);
    Boss3Stage *stage = TaskGetWork(Boss3Stage__sVars.Boss3Stage__TaskSingleton, Boss3Stage);

    if ((work->objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW) == 0)
    {
        Boss3Stage__HandleWaterLights(stage);
        if (stage->isScreenSplashed && (gPlayer->objWork.position.y <= stage->waterHeight || SwapBuffer3D_GetPrimaryScreen()))
            Boss3Stage__ClearLights();

        u16 angle = BossHelpers__Arena__GetPlayerDrawMtx(work, 0x40000, 0x6BAA99, 0x107FC0);

        Boss3Stage__CallPlayerDrawFunc();
        BossHelpers__ApplyModifiedLights(&stage->bossLights1);

        if (!stage->isPlayerHidden)
        {
            BossArena__SetAngleTarget(BossArena__GetCamera(1), angle);
            BossArena__SetAngleTarget(BossArena__GetCamera(2), angle);
        }
    }
}

// draws the player as the game would, through the function the stage saved
void Boss3Stage__CallPlayerDrawFunc(void)
{
    Boss3Stage__sVars.Boss3__PlayerDrawFunc();
}

// the player bounces off what he hit
void Boss3Stage__Action_PlayerRebound(Player *player)
{
    if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) != 0)
    {
        Player__Action_DestroyAttackRecoil(player);
        player->overSpeedLimitTimer = 24;

        if (player->objWork.move.x < 0)
        {
            player->objWork.velocity.x = -FLOAT_TO_FX32(2.0);
            player->objWork.groundVel  = FLOAT_TO_FX32(0.0);
        }
        else
        {
            player->objWork.velocity.x = FLOAT_TO_FX32(2.0);
            player->objWork.groundVel  = FLOAT_TO_FX32(0.0);
        }
        player->objWork.velocity.y = -FLOAT_TO_FX32(4.0);
    }
}

// throws an airborne player back, against his own movement
void Boss3Stage__Action_PlayerKnockbackHigh(Player *player)
{
    if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) != 0)
    {
        Player__Action_DestroyAttackRecoil(player);
        player->overSpeedLimitTimer = 24;

        if (player->objWork.move.x < 0)
        {
            player->objWork.velocity.x = -FLOAT_TO_FX32(2.0);
            player->objWork.groundVel  = FLOAT_TO_FX32(0.0);
        }
        else
        {
            player->objWork.velocity.x = FLOAT_TO_FX32(2.0);
            player->objWork.groundVel  = FLOAT_TO_FX32(0.0);
        }
        player->objWork.velocity.y = -FLOAT_TO_FX32(5.5);
    }
}

// throws an airborne player back the way he moves, a little lower
void Boss3Stage__Action_PlayerKnockbackLow(Player *player)
{
    if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) != 0)
    {
        Player__Action_DestroyAttackRecoil(player);
        player->overSpeedLimitTimer = 24;

        if (player->objWork.move.x > 0)
        {
            player->objWork.velocity.x = FLOAT_TO_FX32(2.0);
            player->objWork.groundVel  = FLOAT_TO_FX32(0.0);
        }
        else if (player->objWork.move.x == 0)
        {
            if ((player->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
            {
                player->objWork.velocity.x = -FLOAT_TO_FX32(2.0);
            }
            else
            {
                player->objWork.velocity.x = FLOAT_TO_FX32(2.0);
            }
                player->objWork.groundVel  = FLOAT_TO_FX32(0.0);
        }
		else
        {
            player->objWork.velocity.x = -FLOAT_TO_FX32(2.0);
            player->objWork.groundVel  = FLOAT_TO_FX32(0.0);
        }

        player->objWork.velocity.y = -FLOAT_TO_FX32(5.0);
    }
}

// the sound of a hit on an arm, placed where the arm is
void Boss3Arm__PlayHitSfx(Boss3Arm *work)
{
    PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_BOSS_DAMAGE);
    NNS_SndPlayerSetTrackPitch(work->stage->gameWork.objWork.sequencePlayerPtr, 0xFFFF, work->stage->hitComboCount << 6);
    work->stage->hitComboCount++;
}

// ends the hit combo when the player touches the floor
void Boss3Stage__CheckHitComboEnd(Boss3Stage *work)
{
    if ((gPlayer->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
        Boss3Stage__ResetHitCombo(work);
}

// forgets the hits of the combo
void Boss3Stage__ResetHitCombo(Boss3Stage *work)
{
    work->hitComboCount = 0;
}

// the effect of a hit
BossFX3D *Boss3Stage__CreateHitFX(VecFx32 *position)
{
    return BossFX__CreateHitA(BOSSFX3D_FLAG_NONE, position->x, position->y, position->z);
}

// the effect of a hit
BossFX3D *Boss3Stage__CreateHitFXB(VecFx32 *position)
{
    return BossFX__CreateHitB(BOSSFX3D_FLAG_NONE, position->x, position->y, position->z);
}

// shakes the two cameras with the screen shake
void Boss3Stage__ApplyScreenShake(Boss3Stage *work)
{
    BossArena__SetNextPos(BossArena__GetCamera(1), GetScreenShakeOffsetX(), GetScreenShakeOffsetY(), FLOAT_TO_FX32(0.0));
    BossArena__SetNextPos(BossArena__GetCamera(2), GetScreenShakeOffsetX(), GetScreenShakeOffsetY(), FLOAT_TO_FX32(0.0));
}

// places both cameras on the player, round the arena
NONMATCH_FUNC void Boss3Stage__SetupCameras(Boss3Stage *work)
{
    // will match when 'Boss3__cameraUp' is decompiled
#ifdef NON_MATCHING
VecFx32 up = Boss3__cameraUp;

BossArena__SetType(4);

BossArenaCamera *camera = BossArena__GetCamera(1);
BossArena__SetUpVector(camera, &up);
BossArena__SetCameraType(camera, 1);
BossArena__SetTracker1TargetWork(camera, &gPlayer->objWork, 0, &gPlayer->objWork);
BossArena__SetTracker1TargetPos(camera, 0, 0x64000 - work->waterHeight, 0);
BossArena__SetTracker1Speed(camera, 0x400, 0);
BossArena__SetTracker1UseObj3D(camera, TRUE);
BossArena__UpdateTracker1TargetPos(camera);
BossArena__SetAmplitudeXZTarget(camera, 0xE6000);
BossArena__SetAmplitudeXZSpeed(camera, 0x200);
BossArena__ApplyAmplitudeXZTarget(camera);
BossArena__SetAmplitudeYTarget(camera, 0x5000);
BossArena__SetAmplitudeYSpeed(camera, 0x100);
BossArena__ApplyAmplitudeYTarget(camera);
BossArena__SetAngleTarget(camera, BossHelpers__Arena__GetAngle(gPlayer->objWork.position.x, BOSS3_STAGE_START, BOSS3_STAGE_END));
BossArena__ApplyAngleTarget(camera);
BossArena__DoProcess();
BossArena__UpdateTracker1TargetPos(camera);
BossArena__UpdateTracker0TargetPos(camera);

camera = BossArena__GetCamera(2);
BossArena__SetUpVector(camera, &up);
BossArena__SetCameraType(camera, 1);
BossArena__SetTracker1TargetWork(camera, &gPlayer->objWork, 0, &gPlayer->objWork);
BossArena__SetTracker1TargetPos(camera, 0, -0x1C2000 - work->waterHeight, 0);
BossArena__SetTracker1Speed(camera, 0x400, 0);
BossArena__SetTracker1UseObj3D(camera, TRUE);
BossArena__UpdateTracker1TargetPos(camera);
BossArena__SetAmplitudeXZTarget(camera, 0xE6000);
BossArena__SetAmplitudeXZSpeed(camera, 0x200);
BossArena__ApplyAmplitudeXZTarget(camera);
BossArena__SetAmplitudeYTarget(camera, 0x64000);
BossArena__SetAmplitudeYSpeed(camera, 0x100);
BossArena__ApplyAmplitudeYTarget(camera);
BossArena__SetAngleTarget(camera, BossHelpers__Arena__GetAngle(gPlayer->objWork.position.x, BOSS3_STAGE_START, BOSS3_STAGE_END));
BossArena__ApplyAngleTarget(camera);
BossArena__DoProcess();
BossArena__UpdateTracker1TargetPos(camera);
BossArena__UpdateTracker0TargetPos(camera);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	ldr r1, =Boss3__cameraUp
	add r3, sp, #0
	mov r4, r0
	ldmia r1, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, #4
	bl BossArena__SetType
	mov r0, #1
	bl BossArena__GetCamera
	add r1, sp, #0
	mov r5, r0
	bl BossArena__SetUpVector
	mov r0, r5
	mov r1, #1
	bl BossArena__SetCameraType
	ldr r1, =gPlayer
	mov r0, r5
	ldr r1, [r1, #0]
	mov r2, #0
	mov r3, r1
	bl BossArena__SetTracker1TargetWork
	ldr r2, [r4, #0x3cc]
	mov r1, #0
	mov r0, r5
	mov r3, r1
	rsb r2, r2, #0x64000
	bl BossArena__SetTracker1TargetPos
	mov r0, r5
	mov r1, #0x400
	mov r2, #0
	bl BossArena__SetTracker1Speed
	mov r0, r5
	mov r1, #1
	bl BossArena__SetTracker1UseObj3D
	mov r0, r5
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r5
	mov r1, #0xe6000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r5
	mov r1, #0x200
	bl BossArena__SetAmplitudeXZSpeed
	mov r0, r5
	bl BossArena__ApplyAmplitudeXZTarget
	mov r0, r5
	mov r1, #0x5000
	bl BossArena__SetAmplitudeYTarget
	mov r0, r5
	mov r1, #0x100
	bl BossArena__SetAmplitudeYSpeed
	mov r0, r5
	bl BossArena__ApplyAmplitudeYTarget
	ldr r0, =gPlayer
	ldr r2, =0x006BAA99
	ldr r0, [r0, #0]
	mov r1, #0x40000
	ldr r0, [r0, #0x44]
	bl BossHelpers__Arena__GetAngle
	mov r1, r0
	mov r0, r5
	bl BossArena__SetAngleTarget
	mov r0, r5
	bl BossArena__ApplyAngleTarget
	bl BossArena__DoProcess
	mov r0, r5
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r5
	bl BossArena__UpdateTracker0TargetPos
	mov r0, #2
	bl BossArena__GetCamera
	add r1, sp, #0
	mov r5, r0
	bl BossArena__SetUpVector
	mov r0, r5
	mov r1, #1
	bl BossArena__SetCameraType
	ldr r1, =gPlayer
	mov r0, r5
	ldr r1, [r1, #0]
	mov r2, #0
	mov r3, r1
	bl BossArena__SetTracker1TargetWork
	mov r1, #0
	ldr r4, [r4, #0x3cc]
	ldr r2, =0xFFE3E000
	mov r0, r5
	mov r3, r1
	sub r2, r2, r4
	bl BossArena__SetTracker1TargetPos
	mov r0, r5
	mov r1, #0x400
	mov r2, #0
	bl BossArena__SetTracker1Speed
	mov r0, r5
	mov r1, #1
	bl BossArena__SetTracker1UseObj3D
	mov r0, r5
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r5
	mov r1, #0xe6000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r5
	mov r1, #0x200
	bl BossArena__SetAmplitudeXZSpeed
	mov r0, r5
	bl BossArena__ApplyAmplitudeXZTarget
	mov r0, r5
	mov r1, #0x64000
	bl BossArena__SetAmplitudeYTarget
	mov r0, r5
	mov r1, #0x100
	bl BossArena__SetAmplitudeYSpeed
	mov r0, r5
	bl BossArena__ApplyAmplitudeYTarget
	ldr r0, =gPlayer
	mov r1, #0x40000
	ldr r0, [r0, #0]
	ldr r2, =0x006BAA99
	ldr r0, [r0, #0x44]
	bl BossHelpers__Arena__GetAngle
	mov r1, r0
	mov r0, r5
	bl BossArena__SetAngleTarget
	mov r0, r5
	bl BossArena__ApplyAngleTarget
	bl BossArena__DoProcess
	mov r0, r5
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r5
	bl BossArena__UpdateTracker0TargetPos
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}

// clang-format on
#endif
}

// the cameras ease to the normal view
void Boss3Stage__SetCameras_AnglePanSlow(Boss3Stage *work)
{
    BossArenaCamera *camera1 = BossArena__GetCamera(1);
    BossArena__SetAmplitudeXZTarget(camera1, 0xE6000);
    BossArena__SetTracker1TargetPos(camera1, FLOAT_TO_FX32(0.0), 0x64000 - work->waterHeight, FLOAT_TO_FX32(0.0));
    BossArena__SetAmplitudeYTarget(camera1, 0x5000);
    BossArena__SetAmplitudeXZSpeed(camera1, 0x80);
    BossArena__SetTracker1Speed(camera1, 0x80, 0);

    BossArenaCamera *camera2 = BossArena__GetCamera(2);
    BossArena__SetAmplitudeXZTarget(camera2, 0xE6000);
    BossArena__SetTracker1TargetPos(camera2, FLOAT_TO_FX32(0.0), -0x1C2000 - work->waterHeight, FLOAT_TO_FX32(0.0));
    BossArena__SetAmplitudeYTarget(camera2, 0x64000);
    BossArena__SetAmplitudeXZSpeed(camera2, 0x80);
    BossArena__SetTracker1Speed(camera2, 0x80, 0);
}

// the cameras go to the normal view
void Boss3Stage__SetCameras_Normal(Boss3Stage *work)
{
    BossArenaCamera *camera1 = BossArena__GetCamera(1);
    BossArena__SetAmplitudeXZTarget(camera1, 0xE6000);
    BossArena__SetTracker1TargetPos(camera1, FLOAT_TO_FX32(0.0), 0x64000 - work->waterHeight, FLOAT_TO_FX32(0.0));
    BossArena__SetAmplitudeYTarget(camera1, 0x5000);
    BossArena__SetAmplitudeXZSpeed(camera1, 0x200);
    BossArena__SetTracker1Speed(camera1, 0x400, 0);

    BossArenaCamera *camera2 = BossArena__GetCamera(2);
    BossArena__SetAmplitudeXZTarget(camera2, 0xE6000);
    BossArena__SetTracker1TargetPos(camera2, FLOAT_TO_FX32(0.0), -0x1C2000 - work->waterHeight, FLOAT_TO_FX32(0.0));
    BossArena__SetAmplitudeYTarget(camera2, 0x64000);
    BossArena__SetAmplitudeXZSpeed(camera2, 0x200);
    BossArena__SetTracker1Speed(camera2, 0x400, 0);
}

// the cameras move farther out
void Boss3Stage__SetCameras_Far(Boss3Stage *work)
{
    BossArenaCamera *camera1 = BossArena__GetCamera(1);
    BossArena__SetAmplitudeXZTarget(camera1, 0x136000);
    BossArena__SetTracker1TargetPos(camera1, FLOAT_TO_FX32(0.0), 0x64000 - work->waterHeight, FLOAT_TO_FX32(0.0));
    BossArena__SetAmplitudeYTarget(camera1, 0x5000);
    BossArena__SetAmplitudeXZSpeed(camera1, 0x200);
    BossArena__SetTracker1Speed(camera1, 0x400, 0);

    BossArenaCamera *camera2 = BossArena__GetCamera(2);
    BossArena__SetAmplitudeXZTarget(camera2, 0x136000);
    BossArena__SetTracker1TargetPos(camera2, FLOAT_TO_FX32(0.0), -0x1C2000 - work->waterHeight, FLOAT_TO_FX32(0.0));
    BossArena__SetAmplitudeYTarget(camera2, 0x64000);
    BossArena__SetAmplitudeXZSpeed(camera2, 0x200);
    BossArena__SetTracker1Speed(camera2, 0x400, 0);
}

// the cameras ease to the view of the flooded arena
void Boss3Stage__SetCameras_Flooded(Boss3Stage *work)
{
    BossArenaCamera *camera1 = BossArena__GetCamera(1);
    BossArena__SetAmplitudeXZTarget(camera1, 0x136000);
    BossArena__SetTracker1TargetPos(camera1, FLOAT_TO_FX32(0.0), -0x64000 - work->waterHeight, FLOAT_TO_FX32(0.0));
    BossArena__SetAmplitudeYTarget(camera1, -0xC8000);
    BossArena__SetAmplitudeXZSpeed(camera1, 0x80);
    BossArena__SetTracker1Speed(camera1, 0x80, 0);
    BossArena__SetAmplitudeYSpeed(camera1, 0x80);

    BossArenaCamera *camera2 = BossArena__GetCamera(2);
    BossArena__SetAmplitudeXZTarget(camera2, 0x136000);
    BossArena__SetTracker1TargetPos(camera2, FLOAT_TO_FX32(0.0), -0x1F4000 - work->waterHeight, FLOAT_TO_FX32(0.0));
    BossArena__SetAmplitudeYTarget(camera2, 0xC8000);
    BossArena__SetAmplitudeXZSpeed(camera2, 0x80);
    BossArena__SetTracker1Speed(camera2, 0x80, 0);
    BossArena__SetAmplitudeYSpeed(camera2, 0x80);
}

// the cameras ease to the view used while the water rises
void Boss3Stage__SetCameras_Flooding(Boss3Stage *work)
{
    BossArenaCamera *camera1 = BossArena__GetCamera(1);
    BossArena__SetAmplitudeXZTarget(camera1, 0xE6000);
    BossArena__SetTracker1TargetPos(camera1, FLOAT_TO_FX32(0.0), 0x1F4000 - work->waterHeight, FLOAT_TO_FX32(0.0));
    BossArena__SetAmplitudeYTarget(camera1, -0xC8000);
    BossArena__SetAmplitudeXZSpeed(camera1, 0x80);
    BossArena__SetTracker1Speed(camera1, 0x80, 0);

    BossArenaCamera *camera2 = BossArena__GetCamera(2);
    BossArena__SetAmplitudeXZTarget(camera2, 0xE6000);
    BossArena__SetTracker1TargetPos(camera2, FLOAT_TO_FX32(0.0), 0x64000 - work->floorHeight, FLOAT_TO_FX32(0.0));
    BossArena__SetAmplitudeYTarget(camera2, 0x5000);
    BossArena__SetAmplitudeXZSpeed(camera2, 0x80);
    BossArena__SetTracker1Speed(camera2, 0x80, 0);
}

// the same view, moving faster
void Boss3Stage__SetCameras_FloodingFast(Boss3Stage *work)
{
    BossArenaCamera *camera1 = BossArena__GetCamera(1);
    BossArena__SetAmplitudeXZTarget(camera1, 0xE6000);
    BossArena__SetTracker1TargetPos(camera1, 0, 0x1F4000 - work->waterHeight, FLOAT_TO_FX32(0.0));
    BossArena__SetAmplitudeYTarget(camera1, -0xC8000);
    BossArena__SetAmplitudeXZSpeed(camera1, 0x200);
    BossArena__SetTracker1Speed(camera1, 0x400, 0);

    BossArenaCamera *camera2 = BossArena__GetCamera(2);
    BossArena__SetAmplitudeXZTarget(camera2, 0xE6000);
    BossArena__SetTracker1TargetPos(camera2, 0, 0x64000 - work->floorHeight, FLOAT_TO_FX32(0.0));
    BossArena__SetAmplitudeYTarget(camera2, 0x5000);
    BossArena__SetAmplitudeXZSpeed(camera2, 0x200);
    BossArena__SetTracker1Speed(camera2, 0x400, 0);
}

// the cameras' view while the water goes down
void Boss3Stage__SetCameras_Draining(Boss3Stage *work)
{
    BossArenaCamera *camera1 = BossArena__GetCamera(1);
    BossArena__SetAmplitudeXZTarget(camera1, 0xE6000);
    BossArena__SetTracker1TargetPos(camera1, FLOAT_TO_FX32(0.0), 0x1F4000 - work->waterHeight, FLOAT_TO_FX32(0.0));
    BossArena__SetAmplitudeYTarget(camera1, -0xC8000);
    BossArena__SetAmplitudeXZSpeed(camera1, 0x200);
    BossArena__SetTracker1Speed(camera1, 0x80, 0);

    BossArenaCamera *camera2 = BossArena__GetCamera(2);
    BossArena__SetAmplitudeXZTarget(camera2, 0xE6000);
    BossArena__SetTracker1TargetPos(camera2, FLOAT_TO_FX32(0.0), 0x64000 - work->floorHeight, FLOAT_TO_FX32(0.0));
    BossArena__SetAmplitudeYTarget(camera2, 0x5000);
    BossArena__SetAmplitudeXZSpeed(camera2, 0x80);
    BossArena__SetTracker1Speed(camera2, 0x80, 0);
}

// the lower screen's camera looks at the first arm
void Boss3Stage__SetCameras_Death(Boss3Stage *work)
{
    BossArenaCamera *camera2 = BossArena__GetCamera(2);

    VecFx32 position = work->arms[0]->mtxHand.translation;

    work->isPlayerHidden = 1;
    BossArena__SetTracker1TargetWork(camera2, NULL, NULL, NULL);
    BossArena__SetTracker1TargetPos(camera2, position.x, position.y, position.z);
    BossArena__SetAmplitudeYTarget(camera2, 0x32000);
    BossArena__SetAmplitudeXZTarget(camera2, 0xB4000);
    BossArena__SetAngleTarget(camera2, work->arms[0]->angle - 0x2000);
    BossArena__SetTracker1Speed(camera2, 0xCC, 0xCC);
    BossArena__SetTracker0Speed(camera2, 0xCC, 0xCC);
}

// takes the lights of the water
void Boss3Stage__LoadWaterLights(Boss3Stage *work, BossLight *config)
{
    MI_CpuClear16(config, sizeof(*config));

    for (s32 l = 0; l < 3; l++)
    {
        GetDrawStateLight(work->assets.drawStateWater, &config->modifiedLights[l], (GXLightId)l);
        config->initialLights[l] = config->modifiedLights[l];
    }
}

// gives the lights back when the camera is above the water
void Boss3Stage__HandleWaterLights(Boss3Stage *work)
{
    Camera3D *camera1 = BossArena__GetCameraConfig2(BossArena__GetCamera(1));
    Camera3D *camera2 = BossArena__GetCameraConfig2(BossArena__GetCamera(2));

    if ((SwapBuffer3D_GetPrimaryScreen() != SWAPBUFFER3D_PRIMARY_BOTTOM && -camera1->view.camPos.y >= work->waterHeight)
        || (SwapBuffer3D_GetPrimaryScreen() == SWAPBUFFER3D_PRIMARY_BOTTOM && -camera2->view.camPos.y >= work->waterHeight))
    {
        BossHelpers__RevertModifiedLights(&work->bossLights2);
    }
}

// turns the three lights off, pointing down
NONMATCH_FUNC void Boss3Stage__ClearLights(void)
{
	// https://decomp.me/scratch/1Hp3J -> 87.11%
#ifdef NON_MATCHING
DirLight light;

for (s32 i = 0; i < 3; i++)
{
    light.dir.x = 0;
    light.dir.y = -FLOAT_TO_FX32(1.0);
    light.dir.z = 0;
    light.color = 0;
    SwapBuffer3D_SetLight(i, &light);
}
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r7, #0
	mov r4, #0x1000
	rsb r4, r4, #0
	add r6, sp, #0
	mov r5, r7
_021629AC:
	mov r0, r7
	mov r1, r6
	strh r5, [sp]
	strh r4, [sp, #2]
	strh r5, [sp, #4]
	strh r5, [sp, #6]
	bl SwapBuffer3D_SetLight
	add r7, r7, #1
	cmp r7, #3
	blt _021629AC
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}

// clang-format on
#endif
}

// which phase the fight is in, by the health left; the rematch mission starts at the last
NONMATCH_FUNC u16 Boss3Stage__GetPhase(Boss3Stage *work)
{
#ifdef NON_MATCHING
if (gameState.gameMode == GAMEMODE_MISSION && gameState.missionType == MISSION_TYPE_BOSS_REMATCH)
    return 3;

s16 health = work->health;
for (u16 i = 0; i < 3; i++)
{
    if (Boss3__phaseThresholds[i] < health)
        return i;
}

return 3;
#else
    // clang-format off
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r1, [r1, #0x70]
	cmpeq r1, #0xf
	moveq r0, #3
	bxeq lr
	add r0, r0, #0x300
	ldrsh r3, [r0, #0xb8]
	ldr r2, =Boss3__phaseThresholds
	mov r0, #0
_02162A08:
	mov r1, r0, lsl #1
	ldrh r1, [r2, r1]
	cmp r1, r3
	bxlt lr
	add r0, r0, #1
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #3
	blo _02162A08
	bx lr

// clang-format on
#endif
}

// by the difficulty
NONMATCH_FUNC fx32 Boss3Stage__GetDamageMultiplier(Boss3Stage *work)
{
#ifdef NON_MATCHING
return Boss3__damageMultipliers[gameState.difficulty];
#else
    // clang-format off
	ldr r0, =gameState
	ldr r1, =Boss3__damageMultipliers
	ldr r0, [r0, #0x18]
	ldr r0, [r1, r0, lsl #2]
	bx lr

// clang-format on
#endif
}

// the health a hit takes, by phase
NONMATCH_FUNC u16 Boss3Stage__GetBaseDamage(Boss3Stage *work)
{
#ifdef NON_MATCHING
return Boss3__baseDamageTable[Boss3Stage__GetPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss3Stage__GetPhase
	ldr r1, =Boss3__baseDamageTable
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// the health a hit takes
NONMATCH_FUNC u16 Boss3Stage__GetHitDamage(Boss3Stage *work)
{
#ifdef NON_MATCHING
fx32 multiplier = Boss3Stage__GetDamageMultiplier(work);

return (multiplier * Boss3Stage__GetBaseDamage(work)) >> 12;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl Boss3Stage__GetDamageMultiplier
	mov r4, r0
	mov r0, r5
	bl Boss3Stage__GetBaseDamage
	mul r0, r4, r0
	mov r0, r0, lsl #4
	mov r0, r0, lsr #0x10
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// how many frames ahead of the player the arms aim, by the phase
NONMATCH_FUNC u32 Boss3Stage__GetArmAimLead(Boss3Stage *work)
{
#ifdef NON_MATCHING
return Boss3__armAimLeads[Boss3Stage__GetPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss3Stage__GetPhase
	ldr r1, =Boss3__armAimLeads
	ldr r0, [r1, r0, lsl #2]
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// how long the arms stay out, by the phase
NONMATCH_FUNC u16 Boss3Stage__GetArmStayTime(Boss3Stage *work)
{
#ifdef NON_MATCHING
return Boss3__armStayTimes[Boss3Stage__GetPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss3Stage__GetPhase
	ldr r1, =Boss3__armStayTimes
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// the top speed of the arms' spin, by the phase
NONMATCH_FUNC u16 Boss3Stage__GetSpinSpeed(Boss3Stage *work)
{
#ifdef NON_MATCHING
return Boss3__spinSpeeds[Boss3Stage__GetPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss3Stage__GetPhase
	ldr r1, =Boss3__spinSpeeds
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// how fast the two arms of a pair close on the player, by the phase
NONMATCH_FUNC u16 Boss3Stage__GetPairCloseSpeed(Boss3Stage *work)
{
#ifdef NON_MATCHING
return Boss3__pairCloseSpeeds[Boss3Stage__GetPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss3Stage__GetPhase
	ldr r1, =Boss3__pairCloseSpeeds
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// the top speed of the arms' sweep, by the phase
NONMATCH_FUNC u16 Boss3Stage__GetSweepSpeed(Boss3Stage *work)
{
#ifdef NON_MATCHING
return Boss3__sweepSpeeds[Boss3Stage__GetPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss3Stage__GetPhase
	ldr r1, =Boss3__sweepSpeeds
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// picks an entry at random, each as likely as its share of 0xFFFF
NONMATCH_FUNC u16 Boss3Stage__PickWeighted(const u16 *weights, u16 count)
{
#ifdef NON_MATCHING
u16 total = 0;
u16 i     = 0;
u16 roll  = mtMathRand();

for (; i < count; i++)
{
    total += weights[i];
    if (roll <= total)
        return i;
}

return i - 1;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r4, =_mt_math_rand
	mov r3, #0
	ldr r5, [r4, #0]
	ldr ip, =0x00196225
	ldr lr, =0x3C6EF35F
	mov r2, r3
	mla lr, r5, ip, lr
	mov ip, lr, lsr #0x10
	mov ip, ip, lsl #0x10
	str lr, [r4]
	cmp r1, #0
	mov r5, ip, lsr #0x10
	bls _02162B8C
_02162B58:
	mov r4, r2, lsl #1
	ldrh r4, [r0, r4]
	add r3, r3, r4
	mov r3, r3, lsl #0x10
	cmp r5, r3, lsr #16
	mov r3, r3, lsr #0x10
	movls r0, r2
	ldmlsia sp!, {r3, r4, r5, pc}
	add r2, r2, #1
	mov r2, r2, lsl #0x10
	cmp r1, r2, lsr #16
	mov r2, r2, lsr #0x10
	bhi _02162B58
_02162B8C:
	sub r0, r2, #1
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// picks one of three, by the phase's chances
NONMATCH_FUNC u8 Boss3Stage__PickDryAttack(Boss3Stage *work)
{
#ifdef NON_MATCHING
return Boss3Stage__PickWeighted(Boss3__dryAttackChances[Boss3Stage__GetPhase(work)], 3);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss3Stage__GetPhase
	ldr r2, =Boss3__dryAttackChances
	mov r1, #6
	mla r0, r1, r0, r2
	mov r1, #3
	bl Boss3Stage__PickWeighted
	and r0, r0, #0xff
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// picks one of two, by the phase's chances
NONMATCH_FUNC u8 Boss3Stage__PickWaitEnding(Boss3Stage *work)
{
#ifdef NON_MATCHING
return Boss3Stage__PickWeighted(Boss3__waitEndingChances[Boss3Stage__GetPhase(work)], 2);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss3Stage__GetPhase
	ldr r2, =Boss3__waitEndingChances
	mov r1, #2
	add r0, r2, r0, lsl #2
	bl Boss3Stage__PickWeighted
	and r0, r0, #0xff
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// picks one of three; the third isn't offered again while the boss's flag is set
NONMATCH_FUNC u8 Boss3Stage__PickFloodedAttack(Boss3Stage *work)
{
#ifdef NON_MATCHING
u8 pick;
while (TRUE)
{
    pick = Boss3Stage__PickWeighted(Boss3__floodedAttackChances, 3);
    if (pick != 2 || work->boss->inkUsed == 0)
        break;
}

return pick;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r5, =Boss3__floodedAttackChances
	mov r6, r0
	mov r4, #3
_02162C04:
	mov r0, r5
	mov r1, r4
	bl Boss3Stage__PickWeighted
	and r0, r0, #0xff
	cmp r0, #2
	ldmneia sp!, {r4, r5, r6, pc}
	ldr r1, [r6, #0x374]
	ldr r1, [r1, #0xaec]
	cmp r1, #0
	bne _02162C04
	ldmia sp!, {r4, r5, r6, pc}

// clang-format on
#endif
}

// chooses at random where the next arms come up: two of them, or all four
NONMATCH_FUNC void Boss3Stage__ShuffleArmPlaces(Boss3 *work)
{
#ifdef NON_MATCHING
MIi_CpuClear16(0, &work->attackData, sizeof(work->attackData));

if (work->armCount == 2)
{
    u16 first = mtMathRandRepeat(2);

    work->attackData.offsets[0] = Boss3__armOffsets[first];
    work->attackData.offsets[1] = Boss3__armOffsets[first == 0 ? 1 : 0];
}
else if (work->armCount == 4)
{
    u8 order[4];
    order[0] = Boss3__armOrder[0];
    order[1] = Boss3__armOrder[1];
    order[2] = Boss3__armOrder[2];
    order[3] = Boss3__armOrder[3];

    for (s32 n = 0; n < 5; n++)
    {
        for (s32 i = 1; i < 4; i++)
        {
            u16 pick = MATH_ABS(FX_ModS32(mtMathRand(), i));

            order[pick] ^= order[i];
            order[i] ^= order[pick];
            order[pick] ^= order[i];
        }
    }

    for (s32 i = 0; i < 4; i++)
    {
        work->attackData.offsets[i] = Boss3__armOffsets[order[i]];
    }
}
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	mov r11, r0
	add r1, r11, #0xaf0
	mov r0, #0
	mov r2, #0x10
	bl MIi_CpuClear16
	ldrb r0, [r11, #0xadc]
	cmp r0, #2
	bne _02162CAC
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r4, [r2, #0]
	ldr r1, =0x3C6EF35F
	ldr r3, =Boss3__armOffsets
	mla r1, r4, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #1
	mov r0, r0, lsl #0x10
	movs r0, r0, lsr #0x10
	str r1, [r2]
	ldr r0, [r3, r0, lsl #2]
	moveq r1, #1
	str r0, [r11, #0xaf0]
	ldr r0, =Boss3__armOffsets
	movne r1, #0
	ldr r0, [r0, r1, lsl #2]
	str r0, [r11, #0xaf4]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_02162CAC:
	cmp r0, #4
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, =Boss3__armOrder
	mov r8, #0
	ldrb r2, [r0, #0]
	ldrb r1, [r0, #1]
	strb r2, [sp]
	strb r1, [sp, #1]
	ldrb r1, [r0, #2]
	ldrb r0, [r0, #3]
	strb r1, [sp, #2]
	strb r0, [sp, #3]
_02162CDC:
	ldr r6, =_mt_math_rand
	ldr r4, =0x00196225
	ldr r5, =0x3C6EF35F
	add r10, sp, #1
	mov r7, #1
	add r9, sp, #0
_02162CF4:
	ldr r0, [r6, #0]
	mov r1, r7
	mla r2, r0, r4, r5
	mov r0, r2, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r2, [r6]
	bl FX_ModS32
	cmp r0, #0
	ldr r0, [r6, #0]
	mov r1, r7
	bge _02162D44
	mla r2, r0, r4, r5
	mov r0, r2, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r2, [r6]
	bl FX_ModS32
	rsb r0, r0, #0
	b _02162D5C
_02162D44:
	mla r2, r0, r4, r5
	mov r0, r2, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r2, [r6]
	bl FX_ModS32
_02162D5C:
	mov r0, r0, lsl #0x10
	ldrb r2, [r9, r0, lsr #16]
	ldrb r1, [r10, #0]
	add r7, r7, #1
	cmp r7, #4
	eor r1, r2, r1
	strb r1, [r9, r0, lsr #16]
	ldrb r2, [r10, #0]
	and r1, r1, #0xff
	eor r1, r2, r1
	strb r1, [r10], #1
	ldrb r2, [r9, r0, lsr #16]
	and r1, r1, #0xff
	eor r1, r2, r1
	strb r1, [r9, r0, lsr #16]
	blt _02162CF4
	add r8, r8, #1
	cmp r8, #5
	blt _02162CDC
	ldr r2, =Boss3__armOffsets
	mov r3, #0
_02162DB0:
	ldrb r1, [r9], #1
	add r0, r11, r3, lsl #2
	add r3, r3, #1
	ldr r1, [r2, r1, lsl #2]
	cmp r3, #4
	str r1, [r0, #0xaf0]
	blt _02162DB0
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}

// picks one of three, all alike
NONMATCH_FUNC u8 Boss3Stage__PickArmPattern(void)
{
#ifdef NON_MATCHING
return Boss3Stage__PickWeighted(Boss3__armPatternChances, 3);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r0, =Boss3__armPatternChances
	mov r1, #3
	bl Boss3Stage__PickWeighted
	and r0, r0, #0xff
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// picks what the boss does next, by the phase's chances
NONMATCH_FUNC u8 Boss3Stage__PickArmCount(Boss3Stage *work)
{
#ifdef NON_MATCHING
u8 action; // left as it was when the pick is neither

u8 pick = Boss3Stage__PickWeighted(Boss3__armCountChances[Boss3Stage__GetPhase(work)], 2);
if (pick == 0)
    action = 2;
else if (pick == 1)
    action = 4;

return action;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	bl Boss3Stage__GetPhase
	ldr r2, =Boss3__armCountChances
	mov r1, #2
	add r0, r2, r0, lsl #2
	bl Boss3Stage__PickWeighted
	ands r0, r0, #0xff
	moveq r4, #2
	beq _02162E2C
	cmp r0, #1
	moveq r4, #4
_02162E2C:
	mov r0, r4
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// picks which of the first two arms is told to go
NONMATCH_FUNC void Boss3Stage__PickSlamArm(Boss3 *work)
{
#ifdef NON_MATCHING
if (mtMathRandRepeat(2))
{
    work->stage->arms[0]->move.side = 1;
    work->stage->arms[1]->move.side = 0;
}
else
{
    work->stage->arms[0]->move.side = 0;
    work->stage->arms[1]->move.side = 1;
}
#else
    // clang-format off
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr ip, [r3]
	ldr r2, =0x3C6EF35F
	mla r2, ip, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	and r1, r1, #1
	mov r1, r1, lsl #0x10
	str r2, [r3]
	movs r1, r1, lsr #0x10
	ldr r1, [r0, #0xa3c]
	movne r3, #1
	ldrne r2, [r1, #0x398]
	movne r1, #0
	strne r3, [r2, #0x478]
	ldrne r0, [r0, #0xa3c]
	ldrne r0, [r0, #0x39c]
	strne r1, [r0, #0x478]
	bxne lr
	ldr r2, [r1, #0x398]
	mov r3, #0
	mov r1, #1
	str r3, [r2, #0x478]
	ldr r0, [r0, #0xa3c]
	ldr r0, [r0, #0x39c]
	str r1, [r0, #0x478]
	bx lr

// clang-format on
#endif
}

// the next of the phase's two entries, in turn
NONMATCH_FUNC u8 Boss3Stage__GetNextInkCount(Boss3Stage *work)
{
#ifdef NON_MATCHING
if (work->boss->attackData.half[1] >= 2)
    work->boss->attackData.half[1] = 0;

u16 phase = Boss3Stage__GetPhase(work);
return Boss3__inkCounts[phase][work->boss->attackData.half[1]++];
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x374]
	add r0, r0, #0xa00
	ldrh r1, [r0, #0xf2]
	cmp r1, #2
	movhs r1, #0
	strhsh r1, [r0, #0xf2]
	mov r0, r4
	bl Boss3Stage__GetPhase
	ldr r1, [r4, #0x374]
	ldr r2, =Boss3__inkCounts
	add r1, r1, #0xa00
	ldrh r3, [r1, #0xf2]
	add r0, r2, r0, lsl #2
	mov r2, r3, lsl #1
	ldrh r2, [r2, r0]
	add r0, r3, #1
	strh r0, [r1, #0xf2]
	and r0, r2, #0xff
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// always two
NONMATCH_FUNC s32 Boss3Stage__GetFloodedArmCount(void)
{
#ifdef NON_MATCHING
return 2;
#else
    // clang-format off
	mov r0, #2
	bx lr

// clang-format on
#endif
}

// every frame: the lights and the stage's own state
NONMATCH_FUNC void Boss3Stage__State_Active(Boss3Stage *work)
{
#ifdef NON_MATCHING
Boss3Stage__CheckHitComboEnd(work);
if (work->isScreenInked == 0)
    Boss3Stage__ApplyScreenShake(work);

BossHelpers__ProcessLights(&work->bossLights1);
work->stageStage(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss3Stage__CheckHitComboEnd
	ldr r0, [r4, #0x420]
	cmp r0, #0
	bne _02162F38
	mov r0, r4
	bl Boss3Stage__ApplyScreenShake
_02162F38:
	add r0, r4, #0x24
	add r0, r0, #0x400
	bl BossHelpers__ProcessLights
	ldr r1, [r4, #0x3b4]
	mov r0, r4
	blx r1
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// releases the models, the inks' resources and the bubbles
NONMATCH_FUNC void Boss3Stage__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss3Stage *work = TaskGetWork(task, Boss3Stage);

AnimatorMDL *animator = &work->aniStage;
for (s32 i = 0; i < 4; i++)
{
    AnimatorMDL__Release(&animator[i]);
}
EnableSpatialVolume();

NNSFndArchive arc;
NNS_FndMountArchive(&arc, aExc_3, gGameArchiveStage);
NNS_G3dResDefaultRelease(NNS_FndGetArchiveFileByIndex(&arc, 25));
NNS_G3dResDefaultRelease(NNS_FndGetArchiveFileByIndex(&arc, 28));
NNS_G3dResDefaultRelease(NNS_FndGetArchiveFileByIndex(&arc, 32));
NNS_FndUnmountArchive(&arc);

for (s32 i = 0; i < 5; i++)
{
    AnimatorSprite3D__Release(&work->aniSprites[i]);
}
renderCoreSwapBuffer.sortMode = 0;
GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x68
	mov r4, r0
	bl GetTaskWork_
	mov r5, r0
	add r0, r5, #0x108
	add r7, r0, #0x400
	mov r6, #0
_02162F74:
	mov r0, r7
	bl AnimatorMDL__Release
	add r6, r6, #1
	cmp r6, #4
	add r7, r7, #0x144
	blt _02162F74
	bl EnableSpatialVolume
	ldr r1, =gGameArchiveStage
	add r0, sp, #0
	ldr r2, [r1, #0]
	ldr r1, =aExc_3
	bl NNS_FndMountArchive
	add r0, sp, #0
	mov r1, #0x19
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dResDefaultRelease
	add r0, sp, #0
	mov r1, #0x1c
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dResDefaultRelease
	add r0, sp, #0
	mov r1, #0x20
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dResDefaultRelease
	add r0, sp, #0
	bl NNS_FndUnmountArchive
	add r0, r5, #0x218
	add r5, r0, #0x800
	mov r6, #0
_02162FE8:
	mov r0, r5
	bl AnimatorSprite3D__Release
	add r6, r6, #1
	cmp r6, #5
	add r5, r5, #0x104
	blt _02162FE8
	ldr r1, =renderCoreSwapBuffer
	mov r2, #0
	mov r0, r4
	str r2, [r1, #4]
	bl GameObject__Destructor
	add sp, sp, #0x68
	ldmia sp!, {r3, r4, r5, r6, r7, pc}

// clang-format on
#endif
}

// draws the water and the arena, and the columns of bubbles while the water is low enough
NONMATCH_FUNC void Boss3Stage__Draw(void)
{
#ifdef NON_MATCHING
Boss3Stage *work = TaskGetWorkCurrent(Boss3Stage);

if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW)
    return;

BossHelpers__RevertModifiedLights(&work->bossLights1);
Boss3Stage__HandleWaterLights(work);

fx32 height                    = work->floorHeight;
work->aniStage.work.translation.x = 0;
work->aniStage.work.translation.y = 0 - height;
work->aniStage.work.translation.z = 0;
AnimatorMDL__Draw(&work->aniStage);

height                           = work->waterHeight;
work->aniWater.work.translation.x = 0;
work->aniWater.work.translation.y = 0 - height;
work->aniWater.work.translation.z = 0;
AnimatorMDL__Draw(&work->aniWater);

height                           = work->waterHeight;
work->aniWaterMotion.work.translation.x = 0;
work->aniWaterMotion.work.translation.y = 0 - height;
work->aniWaterMotion.work.translation.z = 0;
AnimatorMDL__ProcessAnimation(&work->aniWaterMotion);
AnimatorMDL__Draw(&work->aniWaterMotion);

height                           = work->waterHeight;
work->aniWaterSurface.work.translation.x = 0;
work->aniWaterSurface.work.translation.y = 0 - height;
work->aniWaterSurface.work.translation.z = 0;
AnimatorMDL__ProcessAnimation(&work->aniWaterSurface);
AnimatorMDL__Draw(&work->aniWaterSurface);

BossArena__GetCameraConfig2(BossArena__GetCamera(1));

if ((fx32)work->floorHeight > work->waterHeight + 0x32000)
{
    for (s32 i = 0; i < 5; i++)
    {
        if (work->bubbleDelay[i] != 0)
        {
            work->bubbleDelay[i]--;
        }
        else
        {
            fx32 rise                              = work->bubbleRise[i];
            work->aniSprites[i].work.translation.x = Boss3__bubblePlaces[i].x;
            work->aniSprites[i].work.translation.y = Boss3__bubblePlaces[i].y - work->floorHeight + rise;
            work->aniSprites[i].work.translation.z = Boss3__bubblePlaces[i].z;
            AnimatorSprite3D__ProcessAnimation(&work->aniSprites[i], 0, 0);

            if (work->aniSprites[i].animatorSprite.flags & ANIMATOR_FLAG_DID_FINISH)
            {
                work->bubbleRise[i]  = 0;
                work->bubbleDelay[i] = 120;
            }
            else
            {
                work->bubbleRise[i] += 0x2000;
                AnimatorSprite3D__Draw(&work->aniSprites[i]);
            }
        }
    }
}

BossHelpers__ApplyModifiedLights(&work->bossLights1);
BossHelpers__Model__SetMatrixMode(30, &work->mtxStage);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	bl GetCurrentTaskWork_
	mov r7, r0
	ldr r0, [r7, #0x20]
	tst r0, #0x20
	ldmneia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
	add r0, r7, #0x24
	add r0, r0, #0x400
	bl BossHelpers__RevertModifiedLights
	mov r0, r7
	bl Boss3Stage__HandleWaterLights
	ldr r2, [r7, #0x3c4]
	add r0, r7, #0x108
	mov r1, #0
	str r1, [r0, #0x448]
	rsb r2, r2, #0
	str r2, [r0, #0x44c]
	str r1, [r0, #0x450]
	add r0, r0, #0x400
	bl AnimatorMDL__Draw
	ldr r2, [r7, #0x3cc]
	add r0, r7, #0x24c
	mov r1, #0
	str r1, [r0, #0x448]
	rsb r2, r2, #0
	str r2, [r0, #0x44c]
	str r1, [r0, #0x450]
	add r0, r0, #0x400
	bl AnimatorMDL__Draw
	ldr r0, [r7, #0x3cc]
	mov r1, #0
	str r1, [r7, #0x7d8]
	rsb r0, r0, #0
	str r0, [r7, #0x7dc]
	add r0, r7, #0x790
	str r1, [r7, #0x7e0]
	bl AnimatorMDL__ProcessAnimation
	add r0, r7, #0x790
	bl AnimatorMDL__Draw
	ldr r0, [r7, #0x3cc]
	add r4, r7, #0xd4
	mov r1, #0
	str r1, [r4, #0x848]
	rsb r0, r0, #0
	str r0, [r4, #0x84c]
	add r0, r4, #0x800
	str r1, [r4, #0x850]
	bl AnimatorMDL__ProcessAnimation
	add r0, r4, #0x800
	bl AnimatorMDL__Draw
	mov r0, #1
	bl BossArena__GetCamera
	bl BossArena__GetCameraConfig2
	ldr r0, [r7, #0x3cc]
	ldr r1, [r7, #0x3c4]
	add r0, r0, #0x32000
	cmp r1, r0
	ble _021631C0
	mov r8, #0
	add r0, r7, #0x218
	ldr r10, =Boss3__bubblePlaces
	add r9, r0, #0x800
	mov r6, r8
	mov r5, r8
	mov r4, #0x78
_0216312C:
	add r1, r7, r8, lsl #2
	ldr r0, [r1, #0xf40]
	cmp r0, #0
	subne r0, r0, #1
	strne r0, [r1, #0xf40]
	bne _021631AC
	ldr r2, [r7, #0x3c4]
	ldr r1, [r1, #0xf2c]
	ldmia r10, {r0, r3}
	sub r2, r3, r2
	str r0, [r9, #0x48]
	add r0, r2, r1
	str r0, [r9, #0x4c]
	ldr r3, [r10, #8]
	mov r0, r9
	mov r1, r6
	mov r2, r6
	str r3, [r9, #0x50]
	bl AnimatorSprite3D__ProcessAnimation
	ldr r0, [r9, #0xcc]
	tst r0, #0x40000000
	beq _02163194
	add r0, r7, r8, lsl #2
	str r5, [r0, #0xf2c]
	str r4, [r0, #0xf40]
	b _021631AC
_02163194:
	add r2, r7, r8, lsl #2
	ldr r1, [r2, #0xf2c]
	mov r0, r9
	add r1, r1, #0x2000
	str r1, [r2, #0xf2c]
	bl AnimatorSprite3D__Draw
_021631AC:
	add r8, r8, #1
	cmp r8, #5
	add r9, r9, #0x104
	add r10, r10, #0xc
	blt _0216312C
_021631C0:
	add r0, r7, #0x24
	add r0, r0, #0x400
	bl BossHelpers__ApplyModifiedLights
	add r1, r7, #0x3dc
	mov r0, #0x1e
	bl BossHelpers__Model__SetMatrixMode
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}

// clang-format on
#endif
}

// sets up the cameras, the far background, the second screen and the player
NONMATCH_FUNC void Boss3Stage__State_Init(Boss3Stage *work)
{
#ifdef NON_MATCHING
Boss3Stage__SetupCameras(work);

reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x6004;

BossArena__SetBackgroundType(2);
BossArenaUnknown4A8 *background = BossArena__GetField4A8();
background->background      = work->assets.background;
background->backgroundID    = 1;
background->screenBaseA     = 0;
background->screenBaseBlock = 0;

LoadCompressedPixels(GetBackgroundPixels(work->assets.background), PIXEL_MODE_SPRITE, (u8 *)VRAMSystem__VRAM_BG[0] + 0x4000);
LoadCompressedPalette(GetBackgroundPalette(work->assets.background), PALETTE_MODE_SPRITE, (size_t)VRAMSystem__VRAM_PALETTE_BG[0]);
BossArena__SetBoundsX(0, -260);
GX_SetVisiblePlane(GX_GetVisiblePlane() | GX_PLANEMASK_BG1);
CreateSwapBuffer3D();

BlendController *blendA = &GetSwapBuffer3DWork()->gfxControl[0].blendManager;
BlendController *blendB = &GetSwapBuffer3DWork()->gfxControl[1].blendManager;
blendA->blendControl.value = 0;
blendB->blendControl.value = 0;
blendB->blendControl.plane1_BG0 = blendA->blendControl.plane1_BG0 = TRUE;
blendB->blendControl.plane2_BG1 = blendA->blendControl.plane2_BG1 = TRUE;
blendB->blendControl.plane2_BG2 = blendA->blendControl.plane2_BG2 = TRUE;
blendB->blendControl.plane2_BG3 = blendA->blendControl.plane2_BG3 = TRUE;
blendB->blendControl.plane2_OBJ = blendA->blendControl.plane2_OBJ = TRUE;

BossPlayerHelpers_Action_SetBoss3DefendEvent(gPlayer);
Boss3Stage__sVars.Boss3__PlayerDrawFunc = gPlayer->objWork.ppOut;
gPlayer->objWork.ppOut                  = Boss3__DrawPlayer;
gPlayer->objWork.displayFlag |= 0x2000;
UpdateBossHealthHUD(work->health);
SetHUDActiveScreen(0);
work->stageStage = Boss3Stage__StageState_PlaceCameras;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl Boss3Stage__SetupCameras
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
	mov r0, #0
	sub r1, r0, #0x104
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
	strh r1, [r4, #0x20]
	strh r1, [r0, #0x7c]
	ldrh r1, [r4, #0x20]
	bic r1, r1, #1
	orr r1, r1, #1
	strh r1, [r4, #0x20]
	ldrh r1, [r4, #0x20]
	ldrh r2, [r0, #0x7c]
	mov r1, r1, lsl #0x1f
	mov r1, r1, lsr #0x1f
	bic r2, r2, #1
	and r1, r1, #1
	orr r1, r2, r1
	strh r1, [r0, #0x7c]
	ldrh r1, [r4, #0x20]
	orr r1, r1, #0x200
	strh r1, [r4, #0x20]
	ldrh r2, [r4, #0x20]
	ldrh r3, [r0, #0x7c]
	ldr r1, =gPlayer
	mov r2, r2, lsl #0x16
	mov r2, r2, lsr #0x1f
	bic r3, r3, #0x200
	mov r2, r2, lsl #0x1f
	orr r2, r3, r2, lsr #22
	strh r2, [r0, #0x7c]
	ldrh r2, [r4, #0x20]
	orr r2, r2, #0x400
	strh r2, [r4, #0x20]
	ldrh r2, [r4, #0x20]
	ldrh r3, [r0, #0x7c]
	mov r2, r2, lsl #0x15
	mov r2, r2, lsr #0x1f
	bic r3, r3, #0x400
	mov r2, r2, lsl #0x1f
	orr r2, r3, r2, lsr #21
	strh r2, [r0, #0x7c]
	ldrh r2, [r4, #0x20]
	orr r2, r2, #0x800
	strh r2, [r4, #0x20]
	ldrh r2, [r4, #0x20]
	ldrh r3, [r0, #0x7c]
	mov r2, r2, lsl #0x14
	mov r2, r2, lsr #0x1f
	bic r3, r3, #0x800
	mov r2, r2, lsl #0x1f
	orr r2, r3, r2, lsr #20
	strh r2, [r0, #0x7c]
	ldrh r2, [r4, #0x20]
	orr r2, r2, #0x1000
	strh r2, [r4, #0x20]
	ldrh r2, [r4, #0x20]
	ldrh r3, [r0, #0x7c]
	mov r2, r2, lsl #0x13
	mov r2, r2, lsr #0x1f
	bic r3, r3, #0x1000
	mov r2, r2, lsl #0x1f
	orr r2, r3, r2, lsr #19
	strh r2, [r0, #0x7c]
	ldr r0, [r1, #0]
	bl BossPlayerHelpers_Action_SetBoss3DefendEvent
	ldr r2, =gPlayer
	ldr r1, =Boss3Stage__sVars
	ldr ip, [r2]
	ldr r3, =Boss3__DrawPlayer
	ldr r4, [ip, #0xfc]
	add r0, r5, #0x300
	str r4, [r1, #4]
	str r3, [ip, #0xfc]
	ldr r2, [r2, #0]
	ldr r1, [r2, #0x20]
	orr r1, r1, #0x2000
	str r1, [r2, #0x20]
	ldrsh r0, [r0, #0xb8]
	bl UpdateBossHealthHUD
	mov r0, #0
	bl SetHUDActiveScreen
	ldr r0, =Boss3Stage__StageState_PlaceCameras
	str r0, [r5, #0x3b4]
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// places the cameras once more
NONMATCH_FUNC void Boss3Stage__StageState_PlaceCameras(Boss3Stage *work)
{
#ifdef NON_MATCHING
Boss3Stage__SetupCameras(work);
work->stageStage = Boss3Stage__StageState_AwaitIntro;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss3Stage__SetupCameras
	ldr r0, =Boss3Stage__StageState_AwaitIntro
	str r0, [r4, #0x3b4]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits for the boss and the title card
NONMATCH_FUNC void Boss3Stage__StageState_AwaitIntro(Boss3Stage *work)
{
#ifdef NON_MATCHING
if (work->boss == NULL)
    return;

if (TitleCard__GetProgress() == 5)
{
    work->isIntro   = 0;
    work->stageStage = Boss3Stage__StageState_Idle;
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x374]
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	bl TitleCard__GetProgress
	cmp r0, #5
	ldmneia sp!, {r4, pc}
	mov r1, #0
	ldr r0, =Boss3Stage__StageState_Idle
	str r1, [r4, #0x414]
	str r0, [r4, #0x3b4]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// Do nothing
void Boss3Stage__StageState_Idle(Boss3Stage *work)
{
    // Do nothing
}

// how far the hits have got, by two thresholds
NONMATCH_FUNC u16 Boss3Stage__GetAngerLevel(Boss3Stage *work)
{
#ifdef NON_MATCHING
s16 count = work->dryHits;
u16 i;

for (i = 0; i < 2; i++)
{
    if (Boss3__angerThresholds[i] > count)
        break;
}

return i;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrsh r3, [r0, #0xba]
	ldr r2, =Boss3__angerThresholds
	mov r0, #0
_02163468:
	mov r1, r0, lsl #1
	ldrh r1, [r2, r1]
	cmp r1, r3
	bxgt lr
	add r0, r0, #1
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #2
	blo _02163468
	bx lr

// clang-format on
#endif
}

// moves the water from one height to another, speeding up and then down, with a splash as it passes the arena
NONMATCH_FUNC BOOL Boss3Stage__MoveWater(Boss3Stage *work, fx32 start, fx32 target)
{
#ifdef NON_MATCHING
if (start < target)
{
    fx32 surface = (fx32)work->floorHeight - 0x14000;
    if (work->waterHeight > surface && work->splashHeight < surface)
        PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, 0xA7);

    fx32 speed = work->waterSpeed;
    if (work->waterHeight >= (start + target) >> 1)
    {
        work->waterSpeed = speed - 0x400;
        if (work->waterSpeed <= 0 || work->waterHeight >= target)
        {
            work->waterSpeed = 0;
            work->splashHeight = target;
            work->waterHeight = target;
            return TRUE;
        }
    }
    else
    {
        work->waterSpeed = speed + 0x400;
    }
}
else if (start >= target)
{
    fx32 surface = (fx32)work->floorHeight - 0x14000;
    if (work->waterHeight < surface && work->splashHeight > surface)
        PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, 0xA8);

    fx32 speed = work->waterSpeed;
    if (work->waterHeight <= (start + target) >> 1)
    {
        work->waterSpeed = speed + 0x400;
        if (work->waterSpeed >= 0 || work->waterHeight <= target)
        {
            work->waterSpeed = 0;
            work->splashHeight = target;
            work->waterHeight = target;
            return TRUE;
        }
    }
    else
    {
        work->waterSpeed = speed - 0x400;
    }
}

work->splashHeight = work->waterHeight;
work->waterHeight += work->waterSpeed;
return FALSE;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r5, r2
	mov r6, r0
	cmp r1, r5
	add r4, r1, r5
	bge _02163548
	ldr r1, [r6, #0x3c4]
	ldr r0, [r6, #0x3cc]
	sub r1, r1, #0x14000
	cmp r0, r1
	ble _021634F4
	ldr r0, [r6, #0x3d0]
	cmp r0, r1
	bge _021634F4
	mov r1, #0
	mov r0, #0xa7
	str r1, [sp]
	sub r1, r0, #0xa8
	str r0, [sp, #4]
	ldr r0, [r6, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_021634F4:
	ldr r0, [r6, #0x3cc]
	cmp r0, r4, asr #1
	ldr r0, [r6, #0x3c8]
	blt _0216353C
	sub r0, r0, #0x400
	str r0, [r6, #0x3c8]
	cmp r0, #0
	ble _02163520
	ldr r0, [r6, #0x3cc]
	cmp r0, r5
	blt _021635E0
_02163520:
	mov r0, #0
	str r0, [r6, #0x3c8]
	str r5, [r6, #0x3d0]
	add sp, sp, #8
	str r5, [r6, #0x3cc]
	mov r0, #1
	ldmia sp!, {r4, r5, r6, pc}
_0216353C:
	add r0, r0, #0x400
	str r0, [r6, #0x3c8]
	b _021635E0
_02163548:
	cmp r1, r5
	blt _021635E0
	ldr r1, [r6, #0x3c4]
	ldr r0, [r6, #0x3cc]
	sub r1, r1, #0x14000
	cmp r0, r1
	bge _02163594
	ldr r0, [r6, #0x3d0]
	cmp r0, r1
	ble _02163594
	mov r1, #0
	mov r0, #0xa8
	str r1, [sp]
	sub r1, r0, #0xa9
	str r0, [sp, #4]
	ldr r0, [r6, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_02163594:
	ldr r0, [r6, #0x3cc]
	cmp r0, r4, asr #1
	ldr r0, [r6, #0x3c8]
	bgt _021635D8
	adds r0, r0, #0x400
	str r0, [r6, #0x3c8]
	bpl _021635BC
	ldr r0, [r6, #0x3cc]
	cmp r0, r5
	bgt _021635E0
_021635BC:
	mov r0, #0
	str r0, [r6, #0x3c8]
	str r5, [r6, #0x3d0]
	add sp, sp, #8
	str r5, [r6, #0x3cc]
	mov r0, #1
	ldmia sp!, {r4, r5, r6, pc}
_021635D8:
	sub r0, r0, #0x400
	str r0, [r6, #0x3c8]
_021635E0:
	ldr r1, [r6, #0x3cc]
	mov r0, #0
	str r1, [r6, #0x3d0]
	ldr r2, [r6, #0x3cc]
	ldr r1, [r6, #0x3c8]
	add r1, r2, r1
	str r1, [r6, #0x3cc]
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}

// clang-format on
#endif
}

// every frame: the two sides of the head follow the body, the next action is chosen by the hits taken, and the states run
NONMATCH_FUNC void Boss3__State_Active(Boss3 *work)
{
#ifdef NON_MATCHING
for (s32 i = 0; i < 2; i++)
{
    FXMatrix43 mtx;
    VecFx32 *position = &work->parts[i].objWork.position;

    work->parts[i].objWork.position = *(VecFx32 *)work->mtxBody.m[3];
    work->parts[i].objWork.position.z += 0x14A000;
    work->parts[i].objWork.position.y = work->stage->floorHeight + 0x41FF0;

    u16 angle = work->playerPos + 0x2000 - i * 0x4000;
    MTX_RotY43(&mtx, SinFX(angle), CosFX(angle));
    MTX_MultVec43(position, &mtx, position);
}

if (work->stage->isDefeated != 0 && (work->action == 0 || work->action == 7))
{
    Boss3__Action_DecideNextAction(work, 14);
    work->stage->isDefeated    = 0;
    work->stage->dryHits    = 0;
    work->stage->floodedHits    = 0;
}
else if ((s16)work->stage->dryHits >= 9 && work->action == 0)
{
    Boss3__Action_ChangeWater(work, 11);
    work->stage->dryHits = 0;
}
else if ((s16)work->stage->floodedHits >= 7 && work->action == 7)
{
    Boss3__Action_ChangeWater(work, 12);
    work->stage->floodedHits = 0;
}
else
{
    work->stateBoss(work);
    if (work->stateDamage != NULL)
        work->stateDamage(work);
}

if (work->statePalette != NULL)
    work->statePalette(work);

if (work->armsSwept)
    Boss3__PushPlayerBySweep(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x30
	mov r10, r0
	add r8, r10, #0x3a8
	mov r5, #0
	mov r6, r10
	mov r7, r5
	mov r9, r8
	add r4, r10, #0xb30
	add r11, r10, #0xa00
_0216362C:
	add r3, r6, #0x3a8
	ldmia r4, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r6, #0x3b0]
	add r0, sp, #0
	add r1, r1, #0x4a000
	add r1, r1, #0x100000
	str r1, [r6, #0x3b0]
	ldr r1, [r10, #0xa3c]
	ldr r1, [r1, #0x3c4]
	add r1, r1, #0xff0
	add r1, r1, #0x41000
	str r1, [r6, #0x3ac]
	ldrh r1, [r11, #0xd6]
	add r1, r1, #0x2000
	sub r1, r1, r7
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	ldr r1, =FX_SinCosTable_
	mov r3, r2, lsl #1
	ldrsh r1, [r1, r3]
	ldr r3, =FX_SinCosTable_
	add r2, r3, r2, lsl #1
	ldrsh r2, [r2, #2]
	bl MTX_RotY43_
	mov r0, r9
	add r1, sp, #0
	mov r2, r8
	bl MTX_MultVec43
	add r5, r5, #1
	add r6, r6, #0x364
	add r7, r7, #0x4000
	add r8, r8, #0x364
	add r9, r9, #0x364
	cmp r5, #2
	blt _0216362C
	ldr r1, [r10, #0xa3c]
	ldr r0, [r1, #0x410]
	cmp r0, #0
	beq _02163720
	ldr r0, [r10, #0xa4c]
	cmp r0, #0
	cmpne r0, #7
	bne _02163720
	mov r0, r10
	mov r1, #0xe
	bl Boss3__Action_DecideNextAction
	ldr r0, [r10, #0xa3c]
	mov r1, #0
	str r1, [r0, #0x410]
	ldr r0, [r10, #0xa3c]
	add r0, r0, #0x300
	strh r1, [r0, #0xba]
	ldr r0, [r10, #0xa3c]
	add r0, r0, #0x300
	strh r1, [r0, #0xbe]
	b _021637B8
_02163720:
	add r0, r1, #0x300
	ldrsh r0, [r0, #0xba]
	cmp r0, #9
	blt _0216375C
	ldr r0, [r10, #0xa4c]
	cmp r0, #0
	bne _0216375C
	mov r0, r10
	mov r1, #0xb
	bl Boss3__Action_ChangeWater
	ldr r0, [r10, #0xa3c]
	mov r1, #0
	add r0, r0, #0x300
	strh r1, [r0, #0xba]
	b _021637B8
_0216375C:
	add r0, r1, #0x300
	ldrsh r0, [r0, #0xbe]
	cmp r0, #7
	blt _02163798
	ldr r0, [r10, #0xa4c]
	cmp r0, #7
	bne _02163798
	mov r0, r10
	mov r1, #0xc
	bl Boss3__Action_ChangeWater
	ldr r0, [r10, #0xa3c]
	mov r1, #0
	add r0, r0, #0x300
	strh r1, [r0, #0xbe]
	b _021637B8
_02163798:
	ldr r1, [r10, #0xa40]
	mov r0, r10
	blx r1
	ldr r1, [r10, #0xa44]
	cmp r1, #0
	beq _021637B8
	mov r0, r10
	blx r1
_021637B8:
	ldr r1, [r10, #0xa48]
	cmp r1, #0
	beq _021637CC
	mov r0, r10
	blx r1
_021637CC:
	ldr r0, [r10, #0xae8]
	cmp r0, #0
	addeq sp, sp, #0x30
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r0, r10
	bl Boss3__PushPlayerBySweep
	add sp, sp, #0x30
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}

// releases the body and the two arm models
NONMATCH_FUNC void Boss3__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss3 *work = TaskGetWork(task, Boss3);

AnimatorMDL__Release(&work->aniBody);
for (s32 i = 0; i < 2; i++)
{
    AnimatorMDL__Release(&work->aniArmHit[i]);
}
GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	bl GetTaskWork_
	mov r4, r0
	add r0, r4, #0x1cc
	add r0, r0, #0xc00
	bl AnimatorMDL__Release
	add r5, r4, #0xf10
	mov r4, #0
_02163814:
	mov r0, r5
	bl AnimatorMDL__Release
	add r4, r4, #1
	cmp r4, #2
	add r5, r5, #0x144
	blt _02163814
	mov r0, r6
	bl GameObject__Destructor
	ldmia sp!, {r4, r5, r6, pc}

// clang-format on
#endif
}

// draws the body and the arms the parts show, places the model matrices and animates the palettes
NONMATCH_FUNC void Boss3__Draw(void)
{
#ifdef NON_MATCHING
Boss3 *work = TaskGetWorkCurrent(Boss3);

if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW)
    return;

Boss3Stage__HandleWaterLights(work->stage);

work->aniBody.work.translation   = work->gameWork.objWork.position;
work->aniBody.work.translation.y = -work->gameWork.objWork.position.y;
MTX_RotY33(&work->aniBody.work.rotation, SinFX(work->angle), CosFX(work->angle));
AnimatorMDL__ProcessAnimation(&work->aniBody);
AnimatorMDL__Draw(&work->aniBody);

BossHelpers__Model__SetMatrixMode(29, &work->mtxBody);
BossHelpers__Model__SetMatrixMode(28, &work->mtxMouth);

for (s32 i = 0; i < 2; i++)
{
    if ((work->parts[i].objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW) == 0)
    {
        work->aniArmHit[i].work.translation   = work->parts[i].objWork.position;
        work->aniArmHit[i].work.translation.y = -work->parts[i].objWork.position.y;

        u16 angle = work->playerPos + 0x2000 - i * 0x4000;
        MTX_RotY33(&work->aniArmHit[i].work.rotation, SinFX(angle), CosFX(angle));
        AnimatorMDL__ProcessAnimation(&work->aniArmHit[i]);
        AnimatorMDL__Draw(&work->aniArmHit[i]);
    }
}

BossHelpers__Model__SetMatrixMode(26, &work->mtxArmLeft);
BossHelpers__Model__SetMatrixMode(24, &work->mtxArmRight);

for (s32 i = 0; i < 16; i++)
{
    AnimatePalette(&work->aniPalette[i]);
    DrawAnimatedPalette(&work->aniPalette[i]);
}

BossHelpers__ApplyModifiedLights(&work->stage->bossLights1);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	bl GetCurrentTaskWork_
	mov r5, r0
	ldr r0, [r5, #0x20]
	tst r0, #0x20
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, [r5, #0xa3c]
	bl Boss3Stage__HandleWaterLights
	add r0, r5, #0x214
	add r1, r5, #0x44
	add r3, r0, #0xc00
	ldmia r1, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r5, #0x48]
	add r0, r5, #0xa00
	rsb r1, r1, #0
	str r1, [r5, #0xe18]
	ldrh r1, [r0, #0xd4]
	add r0, r5, #0x1cc
	add r4, r0, #0xc00
	mov r0, r1, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r4, #0x24
	bl MTX_RotY33_
	mov r0, r4
	bl AnimatorMDL__ProcessAnimation
	mov r0, r4
	bl AnimatorMDL__Draw
	add r0, r5, #0x30c
	add r1, r0, #0x800
	mov r0, #0x1d
	bl BossHelpers__Model__SetMatrixMode
	add r1, r5, #0x33c
	mov r0, #0x1c
	add r1, r1, #0x800
	bl BossHelpers__Model__SetMatrixMode
	mov r6, #0
	ldr r11, =FX_SinCosTable_
	mov r7, r5
	mov r8, r5
	add r9, r5, #0xf10
	mov r10, r6
	add r4, r5, #0xa00
_021638FC:
	ldr r0, [r7, #0x384]
	tst r0, #0x20
	bne _02163974
	add r0, r8, #0x358
	add r1, r7, #0x3a8
	add r3, r0, #0xc00
	ldmia r1, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r7, #0x3ac]
	add r0, r9, #0x24
	rsb r1, r1, #0
	str r1, [r8, #0xf5c]
	ldrh r1, [r4, #0xd6]
	add r1, r1, #0x2000
	sub r1, r1, r10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	ldrsh r1, [r11, r1]
	add r2, r11, r2, lsl #1
	ldrsh r2, [r2, #2]
	bl MTX_RotY33_
	mov r0, r9
	bl AnimatorMDL__ProcessAnimation
	mov r0, r9
	bl AnimatorMDL__Draw
_02163974:
	add r6, r6, #1
	cmp r6, #2
	add r7, r7, #0x364
	add r8, r8, #0x144
	add r9, r9, #0x144
	add r10, r10, #0x4000
	blt _021638FC
	add r0, r5, #0x36c
	add r1, r0, #0x800
	mov r0, #0x1a
	bl BossHelpers__Model__SetMatrixMode
	add r0, r5, #0x39c
	add r1, r0, #0x800
	mov r0, #0x18
	bl BossHelpers__Model__SetMatrixMode
	add r0, r5, #0x3cc
	add r6, r0, #0x800
	mov r4, #0
_021639BC:
	mov r0, r6
	bl AnimatePalette
	mov r0, r6
	bl DrawAnimatedPalette
	add r4, r4, #1
	cmp r4, #0x10
	add r6, r6, #0x20
	blt _021639BC
	ldr r0, [r5, #0xa3c]
	add r0, r0, #0x24
	add r0, r0, #0x400
	bl BossHelpers__ApplyModifiedLights
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}

// takes the hit's health off, starts the hurt state, and changes the music when little is left
NONMATCH_FUNC void Boss3__Action_Hit(Boss3 *work)
{
#ifdef NON_MATCHING
work->stage->health -= Boss3Stage__GetHitDamage(work->stage);

if (work->isFlooded == 1)
    work->stage->floodedHits++;

if ((s16)work->stage->health <= 0)
{
    work->stage->health = 1;
    PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TODOME_HIT);
    work->stage->isDefeated = 1;
}
work->stateDamage = Boss3__DamageState_Init;

UpdateBossHealthHUD((s16)work->stage->health);

if ((s16)work->stage->health < 0x200 && work->stage->isMusicChanged == 0)
{
    ChangeBossBGMVariant(TRUE);
    work->stage->isMusicChanged = 1;
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__GetHitDamage
	ldr r1, [r4, #0xa3c]
	add r1, r1, #0x300
	ldrsh r2, [r1, #0xb8]
	sub r0, r2, r0
	strh r0, [r1, #0xb8]
	ldr r0, [r4, #0xa50]
	cmp r0, #1
	bne _02163A3C
	ldr r0, [r4, #0xa3c]
	add r0, r0, #0x300
	ldrsh r1, [r0, #0xbe]
	add r1, r1, #1
	strh r1, [r0, #0xbe]
_02163A3C:
	ldr r0, [r4, #0xa3c]
	add r0, r0, #0x300
	ldrsh r1, [r0, #0xb8]
	cmp r1, #0
	ldrgt r0, =Boss3__DamageState_Init
	bgt _02163A94
	mov r1, #1
	strh r1, [r0, #0xb8]
	mov r1, #0
	mov r0, #0xce
	str r1, [sp]
	sub r1, r0, #0xcf
	str r0, [sp, #4]
	ldr r0, [r4, #0xa3c]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
	ldr r1, [r4, #0xa3c]
	mov r2, #1
	ldr r0, =Boss3__DamageState_Init
	str r2, [r1, #0x410]
_02163A94:
	str r0, [r4, #0xa44]
	ldr r0, [r4, #0xa3c]
	add r0, r0, #0x300
	ldrsh r0, [r0, #0xb8]
	bl UpdateBossHealthHUD
	ldr r1, [r4, #0xa3c]
	add r0, r1, #0x300
	ldrsh r0, [r0, #0xb8]
	cmp r0, #0x200
	addge sp, sp, #8
	ldmgeia sp!, {r4, pc}
	ldr r0, [r1, #0x418]
	cmp r0, #0
	addne sp, sp, #8
	ldmneia sp!, {r4, pc}
	mov r0, #1
	bl ChangeBossBGMVariant
	ldr r0, [r4, #0xa3c]
	mov r1, #1
	str r1, [r0, #0x418]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// counts a hit on an arm or a weak point while the arena is dry, and updates the anger level
NONMATCH_FUNC void Boss3__CountDryHit(Boss3 *work, BOOL strong)
{
#ifdef NON_MATCHING
if (work->isFlooded != 0)
    return;

if (!strong)
    work->stage->dryHits += 1;
else
    work->stage->dryHits += 4;

Boss3__SetAngerLevel(work, Boss3Stage__GetAngerLevel(work->stage));
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0xa50]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0xa3c]
	cmp r1, #0
	addeq r0, r0, #0x300
	ldreqsh r1, [r0, #0xba]
	addeq r1, r1, #1
	beq _02163B28
	add r0, r0, #0x300
	ldrsh r1, [r0, #0xba]
	add r1, r1, #4
_02163B28:
	strh r1, [r0, #0xba]
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__GetAngerLevel
	mov r1, r0
	mov r0, r4
	bl Boss3__SetAngerLevel
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// while the arms sweep, throws the player away from the side they are on
NONMATCH_FUNC void Boss3__PushPlayerBySweep(Boss3 *work)
{
#ifdef NON_MATCHING
if (!BossHelpers__Player__IsAlive(gPlayer))
    return;

u16 angle = BossHelpers__Arena__GetAngle(gPlayer->objWork.position.x, BOSS3_STAGE_START, BOSS3_STAGE_END);
u16 diff  = (s16)angle - (s16)work->playerPos;

if (diff > 0x1C72 && diff < 0x8000)
{
    BossHelpers__SetAnimation(&work->aniArmHit[0], B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 41, NULL, FALSE);
    gPlayer->objWork.flow.x = -0xA000;
    BossPlayerHelpers_Action_Boss3ArmKnockback(gPlayer, -0x2000, 0x1000);
}
else if (diff < 0xE38E && diff > 0x8000)
{
    BossHelpers__SetAnimation(&work->aniArmHit[1], B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 41, NULL, FALSE);
    gPlayer->objWork.flow.x = 0xA000;
    BossPlayerHelpers_Action_Boss3ArmKnockback(gPlayer, 0x2000, 0x1000);
}

if (work->aniArmHit[0].animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
    BossHelpers__SetAnimation(&work->aniArmHit[0], B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 39, NULL, FALSE);

if (work->aniArmHit[1].animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
    BossHelpers__SetAnimation(&work->aniArmHit[1], B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 39, NULL, FALSE);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	ldr r1, =gPlayer
	mov r4, r0
	ldr r0, [r1, #0]
	bl BossHelpers__Player__IsAlive
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	ldr r0, =gPlayer
	ldr r2, =0x006BAA99
	ldr r0, [r0, #0]
	mov r1, #0x40000
	ldr r0, [r0, #0x44]
	bl BossHelpers__Arena__GetAngle
	add r1, r4, #0xa00
	mov r0, r0, lsl #0x10
	ldrsh r2, [r1, #0xd6]
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	rsb r0, r2, r0, asr #16
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	ldr r1, =0x00001C72
	mov r0, r0, lsl #0x10
	cmp r1, r0, lsr #16
	mov r1, r0, lsr #0x10
	cmplt r1, #0x8000
	bge _02163BFC
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	ldr r2, [r4, #0xa30]
	add r0, r4, #0xf10
	mov r3, #0x29
	bl BossHelpers__SetAnimation
	ldr r0, =gPlayer
	mov r3, #0xa000
	rsb r3, r3, #0
	ldr r2, [r0, #0]
	add r1, r3, #0x8000
	str r3, [r2, #0xb0]
	ldr r0, [r0, #0]
	mov r2, #0x1000
	bl BossPlayerHelpers_Action_Boss3ArmKnockback
	b _02163C50
_02163BFC:
	ldr r0, =0x0000E38E
	cmp r1, r0
	bge _02163C50
	cmp r1, #0x8000
	ble _02163C50
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0x54
	ldr r2, [r4, #0xa30]
	add r0, r0, #0x1000
	mov r3, #0x29
	bl BossHelpers__SetAnimation
	ldr r0, =gPlayer
	mov r3, #0xa000
	ldr r2, [r0, #0]
	mov r1, #0x2000
	str r3, [r2, #0xb0]
	ldr r0, [r0, #0]
	mov r2, #0x1000
	bl BossPlayerHelpers_Action_Boss3ArmKnockback
_02163C50:
	add r0, r4, #0x1000
	ldrh r0, [r0, #0x1c]
	tst r0, #0x8000
	beq _02163C7C
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	ldr r2, [r4, #0xa30]
	add r0, r4, #0xf10
	mov r3, #0x27
	bl BossHelpers__SetAnimation
_02163C7C:
	add r0, r4, #0x1100
	ldrh r0, [r0, #0x60]
	tst r0, #0x8000
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0x54
	ldr r2, [r4, #0xa30]
	add r0, r0, #0x1000
	mov r3, #0x27
	bl BossHelpers__SetAnimation
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// sometimes marks that the next wait ends the other way
NONMATCH_FUNC void Boss3__ChooseWaitEnding(Boss3 *work)
{
#ifdef NON_MATCHING
u8 pick = Boss3Stage__PickWaitEnding(work->stage);
if (pick == 1)
    work->flags &= ~0x10;
else if (pick == 0)
    work->flags |= 0x10;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__PickWaitEnding
	cmp r0, #1
	bne _02163CF4
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	bic r1, r1, #0x10
	strh r1, [r0, #0xda]
	ldmia sp!, {r4, pc}
_02163CF4:
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	orr r1, r1, #0x10
	strh r1, [r0, #0xda]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// starts the action, which picks the state that runs it
NONMATCH_FUNC void Boss3__Action_DecideNextAction(Boss3 *work, s32 action)
{
#ifdef NON_MATCHING
work->action = action;

switch (action)
{
    case 0:
        work->stateBoss = Boss3__BossState_InitIdle;
        break;

    case 1:
        work->stateBoss = Boss3__BossState_StartArmAttack;
        break;

    case 2:
        work->stateBoss = Boss3__BossState_StartSpin;
        break;

    case 3:
        work->stateBoss = Boss3__BossState_StartSecondSpin;
        break;

    case 4:
        work->stateBoss = Boss3__BossState_Slam;
        break;

    case 5:
        work->stateBoss = Boss3__BossState_SlamNoShockwave;
        break;

    case 6:
        work->stateBoss = Boss3__BossState_InitInkSpit;
        break;

    case 7:
        work->stateBoss = Boss3__BossState_InitFloodedIdle;
        break;

    case 8:
        work->stateBoss = Boss3__BossState_StartFloodedArmAttack;
        break;

    case 9:
        work->stateBoss = Boss3__BossState_StartSweep;
        break;

    case 10:
        work->stateBoss = Boss3__BossState_InitDimInk;
        break;

    case 14:
        work->stateBoss = Boss3__BossState_InitDefeat;
        break;
}

work->stateBoss(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	str r1, [r0, #0xa4c]
	cmp r1, #0xe
	addls pc, pc, r1, lsl #2
	b _02163DEC
_02163D24: // jump table
	b _02163D60 // case 0
	b _02163D6C // case 1
	b _02163D78 // case 2
	b _02163D84 // case 3
	b _02163D90 // case 4
	b _02163D9C // case 5
	b _02163DA8 // case 6
	b _02163DB4 // case 7
	b _02163DC0 // case 8
	b _02163DCC // case 9
	b _02163DD8 // case 10
	b _02163DEC // case 11
	b _02163DEC // case 12
	b _02163DEC // case 13
	b _02163DE4 // case 14
_02163D60:
	ldr r1, =Boss3__BossState_InitIdle
	str r1, [r0, #0xa40]
	b _02163DEC
_02163D6C:
	ldr r1, =Boss3__BossState_StartArmAttack
	str r1, [r0, #0xa40]
	b _02163DEC
_02163D78:
	ldr r1, =Boss3__BossState_StartSpin
	str r1, [r0, #0xa40]
	b _02163DEC
_02163D84:
	ldr r1, =Boss3__BossState_StartSecondSpin
	str r1, [r0, #0xa40]
	b _02163DEC
_02163D90:
	ldr r1, =Boss3__BossState_Slam
	str r1, [r0, #0xa40]
	b _02163DEC
_02163D9C:
	ldr r1, =Boss3__BossState_SlamNoShockwave
	str r1, [r0, #0xa40]
	b _02163DEC
_02163DA8:
	ldr r1, =Boss3__BossState_InitInkSpit
	str r1, [r0, #0xa40]
	b _02163DEC
_02163DB4:
	ldr r1, =Boss3__BossState_InitFloodedIdle
	str r1, [r0, #0xa40]
	b _02163DEC
_02163DC0:
	ldr r1, =Boss3__BossState_StartFloodedArmAttack
	str r1, [r0, #0xa40]
	b _02163DEC
_02163DCC:
	ldr r1, =Boss3__BossState_StartSweep
	str r1, [r0, #0xa40]
	b _02163DEC
_02163DD8:
	ldr r1, =Boss3__BossState_InitDimInk
	str r1, [r0, #0xa40]
	b _02163DEC
_02163DE4:
	ldr r1, =Boss3__BossState_InitDefeat
	str r1, [r0, #0xa40]
_02163DEC:
	ldr r1, [r0, #0xa40]
	blx r1
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// starts the flood (11) or the draining (12)
NONMATCH_FUNC void Boss3__Action_ChangeWater(Boss3 *work, s32 action)
{
#ifdef NON_MATCHING
work->action = action;

if (action == 11)
    work->stateBoss = Boss3__BossState_InitFlood;
else if (action == 12)
    work->stateBoss = Boss3__BossState_InitDrain;

work->stateBoss(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	str r1, [r0, #0xa4c]
	cmp r1, #0xb
	beq _02163E48
	cmp r1, #0xc
	ldreq r1, =Boss3__BossState_InitDrain
	streq r1, [r0, #0xa40]
	b _02163E50
_02163E48:
	ldr r1, =Boss3__BossState_InitFlood
	str r1, [r0, #0xa40]
_02163E50:
	ldr r1, [r0, #0xa40]
	blx r1
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// turns towards the player, by the step at most
NONMATCH_FUNC void Boss3__TurnToPlayer(Boss3 *work, u16 step)
{
#ifdef NON_MATCHING
work->angle = BossHelpers__Math__Func_2039264(work->angle, BossHelpers__Arena__GetAngle(gPlayer->objWork.position.x, BOSS3_STAGE_START, BOSS3_STAGE_END), step);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r2, =gPlayer
	mov r4, r1
	ldr r1, [r2, #0]
	mov r5, r0
	ldr r0, [r1, #0x44]
	ldr r2, =0x006BAA99
	mov r1, #0x40000
	bl BossHelpers__Arena__GetAngle
	add r2, r5, #0xa00
	mov r1, r0
	ldrh r0, [r2, #0xd4]
	mov r2, r4
	bl BossHelpers__Math__Func_2039264
	add r1, r5, #0xa00
	strh r0, [r1, #0xd4]
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// sets the palette animation of the whole body; the two anger flashes play once
NONMATCH_FUNC void Boss3__SetPaletteAnim(Boss3 *work, s32 anim)
{
#ifdef NON_MATCHING
BOOL canLoop = FALSE;

switch (anim)
{
    case 0:
    case 1:
    case 2:
    case 4:
    case 6:
        canLoop = TRUE;
    case 3:
    case 5:
        break;

    default:
        return;
}

BossHelpers__SetPaletteAnimations(work->aniPalette, 16, anim, canLoop);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	cmp r1, #6
	mov r3, #0
	addls pc, pc, r1, lsl #2
	ldmia sp!, {r3, pc}
_02163EC4: // jump table
	b _02163EE0 // case 0
	b _02163EE0 // case 1
	b _02163EE0 // case 2
	b _02163EE4 // case 3
	b _02163EE0 // case 4
	b _02163EE4 // case 5
	b _02163EE0 // case 6
_02163EE0:
	mov r3, #1
_02163EE4:
	add r0, r0, #0x3cc
	mov r1, r1, lsl #0x10
	add r0, r0, #0x800
	mov r2, r1, lsr #0x10
	mov r1, #0x10
	bl BossHelpers__SetPaletteAnimations
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// when the anger level changes, starts the state that shows it
NONMATCH_FUNC void Boss3__SetAngerLevel(Boss3 *work, u16 level)
{
#ifdef NON_MATCHING
if (work->stage->angerLevel != level)
{
    work->stage->angerLevel = level;
    work->statePalette     = Boss3__PaletteState_ShowAnger;
}
#else
    // clang-format off
	ldr r2, [r0, #0xa3c]
	add r2, r2, #0x300
	ldrh r3, [r2, #0xbc]
	cmp r3, r1
	ldrne r3, =Boss3__PaletteState_ShowAnger
	strneh r1, [r2, #0xbc]
	strne r3, [r0, #0xa48]
	bx lr

// clang-format on
#endif
}

// back to the idle pose, with the two sides of the head hidden
NONMATCH_FUNC void Boss3__BossState_InitIdle(Boss3 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 0, NULL, TRUE);
BossHelpers__SetAnimation(&work->aniArmHit[0], B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 1, NULL, TRUE);
BossHelpers__SetAnimation(&work->aniArmHit[1], B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 1, NULL, TRUE);

work->parts[0].objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
work->parts[1].objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
work->timer = 120;

if (work->flags & 0x10)
    work->stateBoss = Boss3__BossState_InkDelay;
else
    work->stateBoss = Boss3__BossState_Idle;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	mov r4, r0
	add r0, r4, #0x1cc
	str r1, [sp]
	mov r2, #1
	str r2, [sp, #4]
	ldr r2, [r4, #0xa30]
	mov r3, r1
	add r0, r0, #0xc00
	bl BossHelpers__SetAnimation
	mov r1, #0
	str r1, [sp]
	mov r3, #1
	str r3, [sp, #4]
	ldr r2, [r4, #0xa30]
	add r0, r4, #0xf10
	bl BossHelpers__SetAnimation
	mov r1, #0
	add r0, r4, #0x54
	str r1, [sp]
	mov r3, #1
	str r3, [sp, #4]
	ldr r2, [r4, #0xa30]
	add r0, r0, #0x1000
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x384]
	add r0, r4, #0xa00
	orr r1, r1, #0x20
	str r1, [r4, #0x384]
	ldr r2, [r4, #0x6e8]
	mov r1, #0x78
	orr r2, r2, #0x20
	str r2, [r4, #0x6e8]
	strh r1, [r0, #0xe6]
	ldrh r0, [r0, #0xda]
	tst r0, #0x10
	ldrne r0, =Boss3__BossState_InkDelay
	ldreq r0, =Boss3__BossState_Idle
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits, then picks one of the arm attacks
NONMATCH_FUNC void Boss3__BossState_Idle(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->stage->isIntro != 0)
    return;

if (work->timer != 0)
    work->timer--;

if ((work->flags & 2) != 0 || work->timer != 0)
    return;

u8 pick = Boss3Stage__PickDryAttack(work->stage);
if (pick == 0)
{
    Boss3__Action_DecideNextAction(work, 1);
    work->flags |= 2;
}
else if (pick == 1)
{
    Boss3__Action_DecideNextAction(work, 2);
    work->flags |= 2;
}
else if (pick == 2)
{
    Boss3__Action_DecideNextAction(work, 4);
    work->flags |= 2;
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	ldr r0, [r4, #0xa3c]
	ldr r0, [r0, #0x414]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	tst r1, #2
	ldreqh r0, [r0, #0xe6]
	cmpeq r0, #0
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__PickDryAttack
	cmp r0, #0
	bne _02164054
	mov r0, r4
	mov r1, #1
	bl Boss3__Action_DecideNextAction
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	orr r1, r1, #2
	strh r1, [r0, #0xda]
	ldmia sp!, {r4, pc}
_02164054:
	cmp r0, #1
	bne _0216407C
	mov r0, r4
	mov r1, #2
	bl Boss3__Action_DecideNextAction
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	orr r1, r1, #2
	strh r1, [r0, #0xda]
	ldmia sp!, {r4, pc}
_0216407C:
	cmp r0, #2
	ldmneia sp!, {r4, pc}
	mov r0, r4
	mov r1, #4
	bl Boss3__Action_DecideNextAction
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	orr r1, r1, #2
	strh r1, [r0, #0xda]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits, then sends out the ink
NONMATCH_FUNC void Boss3__BossState_InkDelay(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->timer != 0)
    work->timer--;

if ((work->flags & 2) != 0 || work->timer != 0)
    return;

Boss3__Action_DecideNextAction(work, 6);
work->flags |= 2;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	tst r1, #2
	ldreqh r0, [r0, #0xe6]
	cmpeq r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	mov r1, #6
	bl Boss3__Action_DecideNextAction
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	orr r1, r1, #2
	strh r1, [r0, #0xda]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// starts an attack of two or four arms, and picks the order of the four
NONMATCH_FUNC void Boss3__BossState_StartArmAttack(Boss3 *work)
{
#ifdef NON_MATCHING
work->stateBoss = Boss3__BossState_SendArms;
work->armCount  = Boss3Stage__PickArmCount(work->stage);
work->armDone   = 0;

if (work->armCount == 2)
{
    work->flags |= 8;
    Boss3Stage__ShuffleArmPlaces(work);
    work->armPattern = 0;
    work->armIndex   = 1;
    for (s32 i = 0; i < 2; i++)
    {
        Boss3Arm__SetAction(work->stage->arms[i], 1);
    }
}
else if (work->armCount == 4)
{
    work->flags &= ~8;
    Boss3Stage__ShuffleArmPlaces(work);
    work->armPattern = Boss3Stage__PickArmPattern();
    work->armIndex   = Boss3__sweepArmOrders[work->armPattern][work->armDone];
    Boss3Stage__SetArmActions(work->stage, 1);
}

work->flags &= ~4;
work->armReady    = FALSE;
work->timer       = 120;
work->armCooldown = 140;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r1, =Boss3__BossState_SendArms
	mov r4, r0
	str r1, [r4, #0xa40]
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__PickArmCount
	strb r0, [r4, #0xadc]
	mov r0, #0
	strb r0, [r4, #0xadd]
	ldrb r0, [r4, #0xadc]
	cmp r0, #2
	bne _02164180
	add r1, r4, #0xa00
	ldrh r2, [r1, #0xda]
	mov r0, r4
	orr r2, r2, #8
	strh r2, [r1, #0xda]
	bl Boss3Stage__ShuffleArmPlaces
	mov r6, #0
	mov r0, #1
	strb r6, [r4, #0xb0a]
	str r0, [r4, #0xae0]
	mov r5, r0
_0216415C:
	ldr r0, [r4, #0xa3c]
	mov r1, r5
	add r0, r0, r6, lsl #2
	ldr r0, [r0, #0x398]
	bl Boss3Arm__SetAction
	add r6, r6, #1
	cmp r6, #2
	blt _0216415C
	b _021641CC
_02164180:
	cmp r0, #4
	bne _021641CC
	add r1, r4, #0xa00
	ldrh r2, [r1, #0xda]
	mov r0, r4
	bic r2, r2, #8
	strh r2, [r1, #0xda]
	bl Boss3Stage__ShuffleArmPlaces
	bl Boss3Stage__PickArmPattern
	strb r0, [r4, #0xb0a]
	ldrb r1, [r4, #0xadd]
	ldr r2, =Boss3__sweepArmOrders
	and r0, r0, #0xff
	add r0, r2, r0, lsl #4
	ldr r0, [r0, r1, lsl #2]
	mov r1, #1
	str r0, [r4, #0xae0]
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetArmActions
_021641CC:
	add r0, r4, #0xa00
	ldrh r3, [r0, #0xda]
	mov r2, #0
	mov r1, #0x78
	bic r3, r3, #4
	strh r3, [r0, #0xda]
	str r2, [r4, #0xb00]
	strh r1, [r0, #0xe6]
	add r0, r4, #0xb00
	mov r1, #0x8c
	strh r1, [r0, #8]
	ldmia sp!, {r4, r5, r6, pc}

// clang-format on
#endif
}

// sends the arms one after the other, as each one reports it is ready
NONMATCH_FUNC void Boss3__BossState_SendArms(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->timer == 0 && (work->flags & 4) == 0 && work->armDone < work->armCount)
{
    if (work->armDone < work->armCount)
    {
        if (work->flags & 8)
            work->armIndex = Boss3__sweepArmOrders[2][work->armDone + 2];
        else
            work->armIndex = Boss3__sweepArmOrders[work->armPattern][work->armDone];
    }

    if (work->armReady && work->armDelay != 0)
        work->armDelay--;

    if (work->armReady && work->armCooldown == 0 && work->armDelay == 0)
    {
        work->flags |= 4;
        work->timer       = 10;
        work->armCooldown = 30;

        if (work->armDone == 0)
        {
            if (!Boss3Arm__TryStrike(work->stage->arms[work->armIndex]))
            {
                work->flags &= ~4;
                return;
            }
            work->armReady = FALSE;
            work->armDone++;
        }
        else
        {
            if (!Boss3Arm__TryStrike(work->stage->arms[work->armIndex]))
            {
                work->flags &= ~4;
                return;
            }
            work->armReady = FALSE;
            work->armDone++;
        }
    }
}

if (work->armDone == work->armCount && (work->flags & 4) == 0)
{
    work->stateBoss = Boss3__BossState_StartArmsStay;
    return;
}

if ((work->flags & 4) == 0)
{
    if (work->timer != 0)
        work->timer--;

    if (work->armCooldown != 0)
        work->armCooldown--;
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	bne _02164360
	ldrh r1, [r0, #0xda]
	tst r1, #4
	bne _02164360
	ldrb r0, [r4, #0xadc]
	ldrb r2, [r4, #0xadd]
	cmp r2, r0
	bhs _02164360
	bhs _02164274
	tst r1, #8
	beq _02164260
	ldr r0, =Boss3__sweepArmOrders+0x20
	add r1, r2, #2
	ldr r0, [r0, r1, lsl #2]
	str r0, [r4, #0xae0]
	b _02164274
_02164260:
	ldrb r1, [r4, #0xb0a]
	ldr r0, =Boss3__sweepArmOrders
	add r0, r0, r1, lsl #4
	ldr r0, [r0, r2, lsl #2]
	str r0, [r4, #0xae0]
_02164274:
	ldr r0, [r4, #0xb00]
	cmp r0, #0
	ldrne r0, [r4, #0xb04]
	cmpne r0, #0
	subne r0, r0, #1
	strne r0, [r4, #0xb04]
	ldr r0, [r4, #0xb00]
	cmp r0, #0
	beq _02164360
	add r1, r4, #0xb00
	ldrh r0, [r1, #8]
	cmp r0, #0
	ldreq r0, [r4, #0xb04]
	cmpeq r0, #0
	bne _02164360
	add r0, r4, #0xa00
	ldrh ip, [r0, #0xda]
	mov r3, #0xa
	mov r2, #0x1e
	orr ip, ip, #4
	strh ip, [r0, #0xda]
	strh r3, [r0, #0xe6]
	strh r2, [r1, #8]
	ldrb r0, [r4, #0xadd]
	ldr r1, [r4, #0xa3c]
	cmp r0, #0
	ldr r0, [r4, #0xae0]
	bne _02164324
	add r0, r1, r0, lsl #2
	ldr r0, [r0, #0x398]
	bl Boss3Arm__TryStrike
	cmp r0, #0
	bne _0216430C
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	bic r1, r1, #4
	strh r1, [r0, #0xda]
	ldmia sp!, {r4, pc}
_0216430C:
	mov r0, #0
	str r0, [r4, #0xb00]
	ldrb r0, [r4, #0xadd]
	add r0, r0, #1
	strb r0, [r4, #0xadd]
	b _02164360
_02164324:
	add r0, r1, r0, lsl #2
	ldr r0, [r0, #0x398]
	bl Boss3Arm__TryStrike
	cmp r0, #0
	bne _0216434C
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	bic r1, r1, #4
	strh r1, [r0, #0xda]
	ldmia sp!, {r4, pc}
_0216434C:
	mov r0, #0
	str r0, [r4, #0xb00]
	ldrb r0, [r4, #0xadd]
	add r0, r0, #1
	strb r0, [r4, #0xadd]
_02164360:
	ldrb r1, [r4, #0xadd]
	ldrb r0, [r4, #0xadc]
	cmp r1, r0
	bne _02164388
	add r0, r4, #0xa00
	ldrh r0, [r0, #0xda]
	tst r0, #4
	ldreq r0, =Boss3__BossState_StartArmsStay
	streq r0, [r4, #0xa40]
	ldmeqia sp!, {r4, pc}
_02164388:
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	tst r1, #4
	ldmneia sp!, {r4, pc}
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xb00
	ldrh r1, [r0, #8]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #8]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// how long the arms stay out: three times as long for the first one
NONMATCH_FUNC void Boss3__BossState_StartArmsStay(Boss3 *work)
{
#ifdef NON_MATCHING
if (work->armIndex == 0)
    work->timer = 3 * Boss3Stage__GetArmStayTime(work->stage);
else
    work->timer = Boss3Stage__GetArmStayTime(work->stage);

work->stateBoss = Boss3__BossState_RetractArms;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0xae0]
	cmp r0, #0
	ldr r0, [r4, #0xa3c]
	bne _021643F8
	bl Boss3Stage__GetArmStayTime
	add r1, r0, r0, lsl #1
	add r0, r4, #0xa00
	strh r1, [r0, #0xe6]
	b _02164404
_021643F8:
	bl Boss3Stage__GetArmStayTime
	add r1, r4, #0xa00
	strh r0, [r1, #0xe6]
_02164404:
	ldr r0, =Boss3__BossState_RetractArms
	str r0, [r4, #0xa40]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// draws back the arms that are waiting
NONMATCH_FUNC void Boss3__BossState_RetractArms(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->timer != 0)
    work->timer--;

if (work->timer != 0)
    return;

for (s32 i = 0; i < 4; i++)
{
    Boss3Arm *arm = work->stage->arms[i];
    if (arm->actionState == 2)
        arm->stateArm = Boss3Arm__ArmState_StartSink;
}

work->stateBoss = Boss3__BossState_AwaitArmsBack;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r0, [r0, #0xe6]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	ldr r0, =Boss3Arm__ArmState_StartSink
	mov r3, #0
_02164450:
	ldr r1, [r4, #0xa3c]
	add r1, r1, r3, lsl #2
	ldr r2, [r1, #0x398]
	add r3, r3, #1
	ldr r1, [r2, #0x37c]
	cmp r1, #2
	streq r0, [r2, #0x378]
	cmp r3, #4
	blt _02164450
	ldr r0, =Boss3__BossState_AwaitArmsBack
	str r0, [r4, #0xa40]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits for the arms to be back, then rests
NONMATCH_FUNC void Boss3__BossState_AwaitArmsBack(Boss3 *work)
{
#ifdef NON_MATCHING
for (s32 i = 0; i < 4; i++)
{
    if ((u32)(work->stage->arms[i]->actionState - 1) <= 3)
        return;
}

work->flags &= ~2;
Boss3__ChooseWaitEnding(work);
Boss3__Action_DecideNextAction(work, 0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r2, [r4, #0xa3c]
	mov r1, #0
_02164498:
	add r0, r2, r1, lsl #2
	ldr r0, [r0, #0x398]
	ldr r0, [r0, #0x37c]
	sub r0, r0, #1
	cmp r0, #3
	ldmlsia sp!, {r4, pc}
	add r1, r1, #1
	cmp r1, #4
	blt _02164498
	add r1, r4, #0xa00
	ldrh r2, [r1, #0xda]
	mov r0, r4
	bic r2, r2, #2
	strh r2, [r1, #0xda]
	bl Boss3__ChooseWaitEnding
	mov r0, r4
	mov r1, #0
	bl Boss3__Action_DecideNextAction
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the spinning attack: every arm gets a hit box
NONMATCH_FUNC void Boss3__BossState_StartSpin(Boss3 *work)
{
#ifdef NON_MATCHING
work->timer     = 0x3FC;
work->stateBoss = Boss3__BossState_Spin;

for (s32 i = 0; i < 4; i++)
{
    ObjRect__SetBox2D(&work->stage->arms[i]->gameWork.colliders[1].rect, Boss3__spinHitbox[0], Boss3__spinHitbox[1], Boss3__spinHitbox[2], Boss3__spinHitbox[3]);
}

PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_SPIN);
Boss3Stage__SetArmActions(work->stage, 5);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r4, r0
	add r0, r4, #0xa00
	mov r2, #0x3fc
	ldr r1, =Boss3__BossState_Spin
	strh r2, [r0, #0xe6]
	ldr r5, =Boss3__pairStartAngles
	str r1, [r4, #0xa40]
	mov r6, #0
_0216450C:
	ldrsh r0, [r5, #0xa]
	str r0, [sp]
	ldr r0, [r4, #0xa3c]
	ldrsh r1, [r5, #4]
	add r0, r0, r6, lsl #2
	ldr r0, [r0, #0x398]
	ldrsh r2, [r5, #6]
	ldrsh r3, [r5, #8]
	add r0, r0, #0x258
	bl ObjRect__SetBox2D
	add r6, r6, #1
	cmp r6, #4
	blt _0216450C
	mov r1, #0
	mov r0, #0xa1
	str r1, [sp]
	sub r1, r0, #0xa2
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, [r4, #0xa3c]
	mov r1, #5
	bl Boss3Stage__SetArmActions
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}

// clang-format on
#endif
}

// spins for the time set, then stops the arms
NONMATCH_FUNC void Boss3__BossState_Spin(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->timer != 0)
    work->timer--;

if (work->timer != 0)
    return;

for (s32 i = 0; i < 4; i++)
{
    work->stage->arms[i]->stateArm = Boss3Arm__ArmState_Spinning;
}

work->stateBoss = Boss3__BossState_AwaitSpinStop;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r0, [r0, #0xe6]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	ldr r1, =Boss3Arm__ArmState_Spinning
	mov r2, #0
_021645BC:
	ldr r0, [r4, #0xa3c]
	add r0, r0, r2, lsl #2
	ldr r0, [r0, #0x398]
	add r2, r2, #1
	str r1, [r0, #0x378]
	cmp r2, #4
	blt _021645BC
	ldr r0, =Boss3__BossState_AwaitSpinStop
	str r0, [r4, #0xa40]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits for the arms to stop, then takes the hit boxes back and rests
NONMATCH_FUNC void Boss3__BossState_AwaitSpinStop(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3Arm **arms = work->stage->arms;

Boss3__TurnToPlayer(work, 0xF0);

for (s32 i = 0; i < 4; i++)
{
    if (arms[i]->actionState != 0)
    {
        if (arms[i]->actionState == 6)
            Boss3Arm__SetAction(arms[i], 0);
        return;
    }
}

for (s32 i = 0; i < 4; i++)
{
    ObjRect__SetBox2D(&work->stage->arms[i]->gameWork.colliders[1].rect, Boss3__armHitboxes[1][0], Boss3__armHitboxes[1][1], Boss3__armHitboxes[1][2], Boss3__armHitboxes[1][3]);
}

NNS_SndPlayerStopSeq(work->gameWork.objWork.sequencePlayerPtr, 30);
Boss3__ChooseWaitEnding(work);
Boss3__Action_DecideNextAction(work, 0);
work->flags &= ~2;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #4
	mov r4, r0
	ldr r2, [r4, #0xa3c]
	mov r1, #0xf0
	add r5, r2, #0x398
	bl Boss3__TurnToPlayer
	mov r2, #0
_0216460C:
	ldr r0, [r5, r2, lsl #2]
	ldr r1, [r0, #0x37c]
	cmp r1, #0
	beq _02164638
	cmp r1, #6
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, r5, r6, pc}
	mov r1, #0
	bl Boss3Arm__SetAction
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_02164638:
	add r2, r2, #1
	cmp r2, #4
	blt _0216460C
	ldr r5, =Boss3__pairStartAngles
	mov r6, #0
_0216464C:
	ldrsh r0, [r5, #0x4a]
	str r0, [sp]
	ldr r0, [r4, #0xa3c]
	ldrsh r1, [r5, #0x44]
	add r0, r0, r6, lsl #2
	ldr r0, [r0, #0x398]
	ldrsh r2, [r5, #0x46]
	ldrsh r3, [r5, #0x48]
	add r0, r0, #0x258
	bl ObjRect__SetBox2D
	add r6, r6, #1
	cmp r6, #4
	blt _0216464C
	ldr r0, [r4, #0x138]
	mov r1, #0x1e
	bl NNS_SndPlayerStopSeq
	mov r0, r4
	bl Boss3__ChooseWaitEnding
	mov r0, r4
	mov r1, #0
	bl Boss3__Action_DecideNextAction
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	bic r1, r1, #2
	strh r1, [r0, #0xda]
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}

// clang-format on
#endif
}

// the arms' second spin
NONMATCH_FUNC void Boss3__BossState_StartSecondSpin(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3Stage__SetArmActions(work->stage, 7);
work->attackData.half[0] = 180;
NNS_SndPlayerStopSeq(work->gameWork.objWork.sequencePlayerPtr, 30);
work->stateBoss = Boss3__BossState_SecondSpin;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0xa3c]
	mov r1, #7
	bl Boss3Stage__SetArmActions
	add r0, r4, #0xa00
	mov r1, #0xb4
	strh r1, [r0, #0xf0]
	ldr r0, [r4, #0x138]
	mov r1, #0x1e
	bl NNS_SndPlayerStopSeq
	ldr r0, =Boss3__BossState_SecondSpin
	str r0, [r4, #0xa40]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits the second spin out
NONMATCH_FUNC void Boss3__BossState_SecondSpin(Boss3 *work)
{
#ifdef NON_MATCHING
if (work->attackData.half[0] != 0)
    work->attackData.half[0]--;

if (work->attackData.half[0] == 0)
    work->stateBoss = Boss3__BossState_AwaitSpinStop;
#else
    // clang-format off
	add r1, r0, #0xa00
	ldrh r2, [r1, #0xf0]
	cmp r2, #0
	subne r2, r2, #1
	strneh r2, [r1, #0xf0]
	add r1, r0, #0xa00
	ldrh r1, [r1, #0xf0]
	cmp r1, #0
	ldreq r1, =Boss3__BossState_AwaitSpinStop
	streq r1, [r0, #0xa40]
	bx lr

// clang-format on
#endif
}

// the slam of the two front arms: one of them is told to go, and the stage gets an attack box
NONMATCH_FUNC void Boss3__BossState_Slam(Boss3 *work)
{
#ifdef NON_MATCHING
work->stateBoss = Boss3__BossState_SlamShockwave;
Boss3Stage__PickSlamArm(work);

for (s32 i = 0; i < 2; i++)
{
    Boss3Arm *arm              = work->stage->arms[i];
    OBS_RECT_WORK *colliders = arm->gameWork.colliders;

    if (arm->move.side == 1)
    {
        for (s32 j = 0; j < 3; j++)
        {
            ObjRect__SetBox2D(&colliders[j].rect, Boss3__armBodyHitboxes[j][0], Boss3__armBodyHitboxes[j][1], Boss3__armBodyHitboxes[j][2], Boss3__armBodyHitboxes[j][3]);
        }
    }
    else
    {
        for (s32 j = 0; j < 3; j++)
        {
            ObjRect__SetBox2D(&colliders[j].rect, -Boss3__armBodyHitboxes[j][2], Boss3__armBodyHitboxes[j][1], -Boss3__armBodyHitboxes[j][0], Boss3__armBodyHitboxes[j][3]);
        }
    }
}

OBS_RECT_WORK *attack = &work->stage->shockwave;
ObjRect__SetAttackStat(attack, OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_HITPOWER_DEFAULT);
ObjRect__SetDefenceStat(attack, 0, OBS_RECT_DEFPOWER_DEFAULT);
ObjRect__SetBox2D(&attack->rect, Boss3__slamHitbox[0], Boss3__slamHitbox[1], Boss3__slamHitbox[2], Boss3__slamHitbox[3]);
attack->groupFlags = 0x102;
attack->parent     = &gPlayer->objWork;
attack->flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

for (s32 i = 0; i < 2; i++)
{
    Boss3Arm__SetAction(work->stage->arms[i], 8);
}
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #4
	ldr r1, =Boss3__BossState_SlamShockwave
	mov r4, r0
	str r1, [r4, #0xa40]
	bl Boss3Stage__PickSlamArm
	mov r6, #0
_02164744:
	ldr r0, [r4, #0xa3c]
	add r0, r0, r6, lsl #2
	ldr r1, [r0, #0x398]
	ldr r0, [r1, #0x478]
	add r7, r1, #0x218
	cmp r0, #1
	bne _021647A0
	ldr r8, =Boss3__armBodyHitboxes
	mov r5, #0
_02164768:
	add r3, r8, r5, lsl #3
	ldrsh r1, [r3, #6]
	mov r2, r5, lsl #3
	mov r0, r7
	str r1, [sp]
	ldrsh r1, [r8, r2]
	ldrsh r2, [r3, #2]
	ldrsh r3, [r3, #4]
	bl ObjRect__SetBox2D
	add r5, r5, #1
	cmp r5, #3
	add r7, r7, #0x40
	blt _02164768
	b _021647F4
_021647A0:
	ldr r5, =Boss3__armBodyHitboxes
	mov r8, #0
_021647A8:
	add r2, r5, r8, lsl #3
	ldrsh r1, [r2, #6]
	mov ip, r8, lsl #3
	mov r0, r7
	str r1, [sp]
	ldrsh r3, [r2, #4]
	ldrsh r1, [r5, ip]
	ldrsh r2, [r2, #2]
	rsb ip, r3, #0
	rsb r3, r1, #0
	mov r1, ip, lsl #0x10
	mov r3, r3, lsl #0x10
	mov r1, r1, asr #0x10
	mov r3, r3, asr #0x10
	bl ObjRect__SetBox2D
	add r8, r8, #1
	cmp r8, #3
	add r7, r7, #0x40
	blt _021647A8
_021647F4:
	add r6, r6, #1
	cmp r6, #2
	blt _02164744
	ldr r0, [r4, #0xa3c]
	mov r1, #2
	add r0, r0, #0x88
	add r5, r0, #0x400
	mov r0, r5
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	mov r0, r5
	mov r1, #0
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	ldr r3, =Boss3__pairStartAngles
	mov r0, r5
	ldrsh r1, [r3, #0x1a]
	str r1, [sp]
	ldrsh r1, [r3, #0x14]
	ldrsh r2, [r3, #0x16]
	ldrsh r3, [r3, #0x18]
	bl ObjRect__SetBox2D
	ldr r1, =0x00000102
	ldr r0, =gPlayer
	strh r1, [r5, #0x34]
	ldr r0, [r0, #0]
	mov r6, #0
	str r0, [r5, #0x1c]
	ldr r0, [r5, #0x18]
	bic r0, r0, #4
	str r0, [r5, #0x18]
	mov r5, #8
_02164874:
	ldr r0, [r4, #0xa3c]
	mov r1, r5
	add r0, r0, r6, lsl #2
	ldr r0, [r0, #0x398]
	bl Boss3Arm__SetAction
	add r6, r6, #1
	cmp r6, #2
	blt _02164874
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}

// clang-format on
#endif
}

// while the slam's box is on, places it round the arena; waits for the arms and takes the hit boxes back
NONMATCH_FUNC void Boss3__BossState_SlamShockwave(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->stage->shockwave.flag & OBS_RECT_WORK_FLAG_ENABLED)
    BossHelpers__Collision__InitArenaCollider(&work->stage->shockwave, &work->stage->worldShockwave, gPlayer->objWork.position.x, work->stage->floorHeight, BOSS3_STAGE_START, BOSS3_STAGE_END,
                                              BOSS3_STAGE_RADIUS);

for (s32 i = 0; i < 2; i++)
{
    if (work->stage->arms[i]->actionState != 0)
        return;
}

for (s32 i = 0; i < 2; i++)
{
    OBS_RECT_WORK *colliders = work->stage->arms[i]->gameWork.colliders;
    for (s32 j = 0; j < 3; j++)
    {
        ObjRect__SetBox2D(&colliders[j].rect, Boss3__armHitboxes[j][0], Boss3__armHitboxes[j][1], Boss3__armHitboxes[j][2], Boss3__armHitboxes[j][3]);
    }
}

work->flags &= ~2;
Boss3__ChooseWaitEnding(work);
Boss3__Action_DecideNextAction(work, 0);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #0xc
	mov r9, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	ldr r3, [r9, #0xa3c]
	ldr r0, [r3, #0x4a0]
	tst r0, #4
	beq _02164910
	mov r0, #0x40000
	ldr r1, =0x006BAA99
	str r0, [sp]
	ldr r0, =0x00107FC0
	str r1, [sp, #4]
	str r0, [sp, #8]
	ldr r1, =gPlayer
	add r0, r3, #0x88
	ldr r2, [r1, #0]
	add r1, r3, #0xc8
	ldr r2, [r2, #0x44]
	ldr r3, [r3, #0x3c4]
	add r0, r0, #0x400
	add r1, r1, #0x400
	bl BossHelpers__Collision__InitArenaCollider
_02164910:
	ldr r2, [r9, #0xa3c]
	mov r1, #0
_02164918:
	add r0, r2, r1, lsl #2
	ldr r0, [r0, #0x398]
	ldr r0, [r0, #0x37c]
	cmp r0, #0
	addne sp, sp, #0xc
	ldmneia sp!, {r4, r5, r6, r7, r8, r9, pc}
	add r1, r1, #1
	cmp r1, #2
	blt _02164918
	mov r8, #0
	ldr r4, =Boss3__armHitboxes
	mov r5, r8
_02164948:
	ldr r0, [r9, #0xa3c]
	mov r6, r5
	add r0, r0, r8, lsl #2
	ldr r0, [r0, #0x398]
	add r7, r0, #0x218
_0216495C:
	add r3, r4, r6, lsl #3
	ldrsh r1, [r3, #6]
	mov r2, r6, lsl #3
	mov r0, r7
	str r1, [sp]
	ldrsh r1, [r4, r2]
	ldrsh r2, [r3, #2]
	ldrsh r3, [r3, #4]
	bl ObjRect__SetBox2D
	add r6, r6, #1
	cmp r6, #3
	add r7, r7, #0x40
	blt _0216495C
	add r8, r8, #1
	cmp r8, #2
	blt _02164948
	add r1, r9, #0xa00
	ldrh r2, [r1, #0xda]
	mov r0, r9
	bic r2, r2, #2
	strh r2, [r1, #0xda]
	bl Boss3__ChooseWaitEnding
	mov r0, r9
	mov r1, #0
	bl Boss3__Action_DecideNextAction
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, pc}

// clang-format on
#endif
}

// a slam of the two front arms without the box
NONMATCH_FUNC void Boss3__BossState_SlamNoShockwave(Boss3 *work)
{
#ifdef NON_MATCHING
for (s32 i = 0; i < 2; i++)
{
    Boss3Arm__SetAction(work->stage->arms[i], 10);
}

work->stateBoss = Boss3__BossState_SlamShockwave;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	mov r5, #0
	mov r4, #0xa
_021649E8:
	ldr r0, [r6, #0xa3c]
	mov r1, r4
	add r0, r0, r5, lsl #2
	ldr r0, [r0, #0x398]
	bl Boss3Arm__SetAction
	add r5, r5, #1
	cmp r5, #2
	blt _021649E8
	ldr r0, =Boss3__BossState_SlamShockwave
	str r0, [r6, #0xa40]
	ldmia sp!, {r4, r5, r6, pc}

// clang-format on
#endif
}

// spits one drop of ink from the mouth, thrown towards its own place on the ring
NONMATCH_FUNC void Boss3__SpitInkDrop(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3Stage *stage = work->stage;

stage->inks[work->armCount - 1] = SpawnStageObject(MAPOBJECT_304, 0, 0, Boss3SplatInk);

Boss3SplatInk *ink = stage->inks[work->armCount - 1];
ink->stage         = stage;

ink->gameWork.objWork.position   = *(VecFx32 *)work->mtxMouth.m[3];
ink->gameWork.objWork.position.y = -ink->gameWork.objWork.position.y;

u16 angle = work->attackData.half[0] + Boss3__inkAngles[work->inkCount - 1][work->armCount - 1];

ink->gameWork.objWork.velocity.x = (FX_Mul(SinFX(angle), BOSS3_STAGE_RADIUS) - ink->gameWork.objWork.position.x) >> 5;
ink->gameWork.objWork.velocity.y = -0xCCC;
ink->gameWork.objWork.velocity.z = (FX_Mul(CosFX(angle), BOSS3_STAGE_RADIUS) - ink->gameWork.objWork.position.z) >> 5;
ink->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x14
	mov r5, r0
	ldr r4, [r5, #0xa3c]
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r1, [sp, #8]
	str r1, [sp, #0xc]
	mov r2, r1
	mov r3, r1
	str r1, [sp, #0x10]
	mov r0, #0x130
	bl GameObject__SpawnObject
	ldrb r2, [r5, #0xadc]
	add r1, r5, #0xb60
	ldr ip, =Boss3__inkAngles
	sub r2, r2, #1
	add r2, r4, r2, lsl #2
	str r0, [r2, #0x378]
	ldrb r0, [r5, #0xadc]
	add r6, r5, #0xa00
	ldr r3, =FX_SinCosTable_
	sub r0, r0, #1
	add r0, r4, r0, lsl #2
	ldr lr, [r0, #0x378]
	ldr r7, =0x00107FC0
	str r4, [lr, #0x374]
	add r4, lr, #0x44
	ldmia r1, {r0, r1, r2}
	stmia r4, {r0, r1, r2}
	ldr r0, [lr, #0x48]
	mov r1, #0
	rsb r0, r0, #0
	str r0, [lr, #0x48]
	ldrb r4, [r5, #0xae4]
	ldrb r2, [r5, #0xadc]
	ldrh r0, [r6, #0xf0]
	sub r5, r4, #1
	sub r2, r2, #1
	mov r4, r2, lsl #1
	add r2, ip, r5, lsl #3
	ldrh r5, [r4, r2]
	ldr r2, [lr, #0x44]
	ldr r4, =0xFFFFF334
	add r0, r0, r5
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r6, r0, lsl #1
	mov r0, r6, lsl #1
	ldrsh r5, [r3, r0]
	add r0, r6, #1
	mov r0, r0, lsl #1
	umull ip, r6, r5, r7
	ldrsh r0, [r3, r0]
	adds ip, ip, #0x800
	mla r6, r5, r1, r6
	mov r3, r5, asr #0x1f
	mla r6, r3, r7, r6
	adc r3, r6, #0
	mov r5, ip, lsr #0xc
	orr r5, r5, r3, lsl #20
	sub r5, r5, r2
	umull r3, r2, r0, r7
	mov r5, r5, asr #5
	str r5, [lr, #0x98]
	str r4, [lr, #0x9c]
	adds r3, r3, #0x800
	mla r2, r0, r1, r2
	mov r0, r0, asr #0x1f
	mla r2, r0, r7, r2
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	ldr r0, [lr, #0x4c]
	orr r2, r2, r1, lsl #20
	sub r0, r2, r0
	mov r0, r0, asr #5
	str r0, [lr, #0xa0]
	ldr r0, [lr, #0x1c]
	orr r0, r0, #0x80
	str r0, [lr, #0x1c]
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}

// clang-format on
#endif
}

// opens the mouth for the ink
NONMATCH_FUNC void Boss3__BossState_InitInkSpit(Boss3 *work)
{
#ifdef NON_MATCHING
work->inkCount = Boss3Stage__GetNextInkCount(work->stage);
work->armCount = 0;
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 34, NULL, FALSE);
work->attackData.half[0] = 0;
work->stateBoss         = Boss3__BossState_AimInkSpit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__GetNextInkCount
	strb r0, [r4, #0xae4]
	mov r1, #0
	strb r1, [r4, #0xadc]
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	add r0, r0, #0xc00
	mov r3, #0x22
	bl BossHelpers__SetAnimation
	add r0, r4, #0xa00
	mov r2, #0
	ldr r1, =Boss3__BossState_AimInkSpit
	strh r2, [r0, #0xf0]
	str r1, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// takes aim at where the player is when the mouth is open
NONMATCH_FUNC void Boss3__BossState_AimInkSpit(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if ((work->aniBody.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

work->attackData.half[0] = BossHelpers__Arena__GetAngle(gPlayer->objWork.position.x, BOSS3_STAGE_START, BOSS3_STAGE_END);
work->stateBoss         = Boss3__BossState_HoldInkSpit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	add r0, r4, #0xe00
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	ldmeqia sp!, {r4, pc}
	ldr r0, =gPlayer
	ldr r2, =0x006BAA99
	ldr r0, [r0, #0]
	mov r1, #0x40000
	ldr r0, [r0, #0x44]
	bl BossHelpers__Arena__GetAngle
	add r1, r4, #0xa00
	ldr r2, =Boss3__BossState_HoldInkSpit
	strh r0, [r1, #0xf0]
	str r2, [r4, #0xa40]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// holds the open mouth
NONMATCH_FUNC void Boss3__BossState_HoldInkSpit(Boss3 *work)
{
#ifdef NON_MATCHING
work->timer = 5;
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 35, NULL, TRUE);
work->stateBoss = Boss3__BossState_TurnForInkSpit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r0, r4, #0xa00
	mov r1, #5
	strh r1, [r0, #0xe6]
	mov r1, #0
	add r0, r4, #0x1cc
	str r1, [sp]
	mov r2, #1
	str r2, [sp, #4]
	ldr r2, [r4, #0xa30]
	add r0, r0, #0xc00
	mov r3, #0x23
	bl BossHelpers__SetAnimation
	ldr r0, =Boss3__BossState_TurnForInkSpit
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits, turning fast
NONMATCH_FUNC void Boss3__BossState_TurnForInkSpit(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF00);

if (work->timer != 0)
    work->timer--;

if (work->timer == 0)
    work->stateBoss = Boss3__BossState_StartInkSpit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf00
	bl Boss3__TurnToPlayer
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r0, [r0, #0xe6]
	cmp r0, #0
	ldreq r0, =Boss3__BossState_StartInkSpit
	streq r0, [r4, #0xa40]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// starts the spit
NONMATCH_FUNC void Boss3__BossState_StartInkSpit(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF00);
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 36, NULL, FALSE);
work->stateBoss = Boss3__BossState_SpitInkDrops;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0xf00
	mov r4, r0
	bl Boss3__TurnToPlayer
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	add r0, r0, #0xc00
	mov r3, #0x24
	bl BossHelpers__SetAnimation
	ldr r0, =Boss3__BossState_SpitInkDrops
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// at the first frame after the start, spits all the drops
NONMATCH_FUNC void Boss3__BossState_SpitInkDrops(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF00);

if (work->aniBody.currentAnimObj[B3D_ANIM_JOINT_ANIM]->frame == FLOAT_TO_FX32(1.0))
{
    for (s32 i = 0; i < work->inkCount; i++)
    {
        work->armCount++;
        Boss3__SpitInkDrop(work);
    }
    PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_SUMI);
}

if (work->aniBody.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
    work->stateBoss = Boss3__BossState_CloseMouth;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r4, r0
	mov r1, #0xf00
	bl Boss3__TurnToPlayer
	ldr r0, [r4, #0xeb0]
	ldr r0, [r0, #0]
	cmp r0, #0x1000
	bne _02164D88
	ldrb r0, [r4, #0xae4]
	mov r5, #0
	cmp r0, #0
	ble _02164D64
_02164D40:
	ldrb r1, [r4, #0xadc]
	mov r0, r4
	add r1, r1, #1
	strb r1, [r4, #0xadc]
	bl Boss3__SpitInkDrop
	ldrb r0, [r4, #0xae4]
	add r5, r5, #1
	cmp r5, r0
	blt _02164D40
_02164D64:
	mov r1, #0
	mov r0, #0xa4
	str r1, [sp]
	sub r1, r0, #0xa5
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_02164D88:
	add r0, r4, #0xe00
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	ldrne r0, =Boss3__BossState_CloseMouth
	strne r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// closes the mouth
NONMATCH_FUNC void Boss3__BossState_CloseMouth(Boss3 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 37, NULL, FALSE);
work->stateBoss = Boss3__BossState_AwaitMouthClosed;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	add r0, r0, #0xc00
	mov r3, #0x25
	bl BossHelpers__SetAnimation
	ldr r0, =Boss3__BossState_AwaitMouthClosed
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// back to the idle pose when the mouth is closed
NONMATCH_FUNC void Boss3__BossState_AwaitMouthClosed(Boss3 *work)
{
#ifdef NON_MATCHING
if ((work->aniBody.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 0, NULL, TRUE);
work->stateBoss = Boss3__BossState_StartInkGrab;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r0, r4, #0xe00
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r1, #0
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	mov r3, r1
	add r0, r0, #0xc00
	bl BossHelpers__SetAnimation
	ldr r0, =Boss3__BossState_StartInkGrab
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// starts the count between one arm and the next
NONMATCH_FUNC void Boss3__BossState_StartInkGrab(Boss3 *work)
{
#ifdef NON_MATCHING
work->timer     = 0;
work->stateBoss = Boss3__BossState_SendArmsToInk;
#else
    // clang-format off
	add r1, r0, #0xa00
	mov r3, #0
	ldr r2, =Boss3__BossState_SendArmsToInk
	strh r3, [r1, #0xe6]
	str r2, [r0, #0xa40]
	bx lr

// clang-format on
#endif
}

// sends an arm to each drop of ink, one after the other
NONMATCH_FUNC void Boss3__BossState_SendArmsToInk(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->timer != 0)
    work->timer--;

if (work->timer != 0)
    return;

work->stage->arms[work->armCount - 1]->angle = work->attackData.half[0] + Boss3__inkAngles[work->inkCount - 1][work->inkCount - work->armCount];
Boss3Arm__SetAction(work->stage->arms[work->armCount - 1], 11);

if (work->armCount != 0)
    work->armCount--;

if (work->armCount == 0)
    work->stateBoss = Boss3__BossState_StartInkStrikeDelay;
else
    work->timer = 0;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	ldmneia sp!, {r3, r4, r5, pc}
	ldrb r1, [r4, #0xae4]
	ldrb r5, [r4, #0xadc]
	ldr ip, =Boss3__inkAngles
	ldr r2, [r4, #0xa3c]
	sub r3, r1, r5
	sub lr, r1, #1
	sub r1, r5, #1
	add r1, r2, r1, lsl #2
	add r2, ip, lr, lsl #3
	mov r3, r3, lsl #1
	ldrh ip, [r0, #0xf0]
	ldrh r2, [r3, r2]
	ldr r1, [r1, #0x398]
	add r0, r1, #0x400
	add r2, ip, r2
	strh r2, [r0, #0x44]
	ldrb r0, [r4, #0xadc]
	ldr r2, [r4, #0xa3c]
	mov r1, #0xb
	sub r0, r0, #1
	add r0, r2, r0, lsl #2
	ldr r0, [r0, #0x398]
	bl Boss3Arm__SetAction
	ldrb r0, [r4, #0xadc]
	cmp r0, #0
	subne r0, r0, #1
	strneb r0, [r4, #0xadc]
	ldrb r0, [r4, #0xadc]
	cmp r0, #0
	ldreq r0, =Boss3__BossState_StartInkStrikeDelay
	movne r1, #0
	streq r0, [r4, #0xa40]
	addne r0, r4, #0xa00
	strneh r1, [r0, #0xe6]
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// starts the wait before the arms strike
NONMATCH_FUNC void Boss3__BossState_StartInkStrikeDelay(Boss3 *work)
{
#ifdef NON_MATCHING
work->timer     = 140;
work->stateBoss = Boss3__BossState_InkStrike;
#else
    // clang-format off
	add r1, r0, #0xa00
	mov r3, #0x8c
	ldr r2, =Boss3__BossState_InkStrike
	strh r3, [r1, #0xe6]
	str r2, [r0, #0xa40]
	bx lr

// clang-format on
#endif
}

// when the arms are in place and the wait is over, they strike and the ink bursts
NONMATCH_FUNC void Boss3__BossState_InkStrike(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

for (s32 i = work->armCount - 1; i >= 0; i--)
{
    s32 state = work->stage->arms[i]->actionState;
    if (state != 12 && state != 0 && state != 13)
        return;
}

if (work->timer != 0)
    work->timer--;

if (work->timer != 0)
    return;

for (s32 i = 0; i < 4; i++)
{
    Boss3Arm *arm = work->stage->arms[i];
    if (arm->actionState == 12)
        arm->stateArm = Boss3Arm__ArmState_StartInkSink;
}

for (s32 i = 0; i < work->inkCount; i++)
{
    Boss3SplatInk__Action_DecideNextAction(work->stage->inks[i], 3);
}

work->stateBoss = Boss3__BossState_AwaitInkArmsBack;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	ldrb r0, [r4, #0xadc]
	subs r1, r0, #1
	bmi _02164F84
	ldr r2, [r4, #0xa3c]
_02164F60:
	add r0, r2, r1, lsl #2
	ldr r0, [r0, #0x398]
	ldr r0, [r0, #0x37c]
	cmp r0, #0xc
	cmpne r0, #0
	cmpne r0, #0xd
	ldmneia sp!, {r4, r5, r6, pc}
	subs r1, r1, #1
	bpl _02164F60
_02164F84:
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r0, [r0, #0xe6]
	cmp r0, #0
	ldmneia sp!, {r4, r5, r6, pc}
	ldr r0, =Boss3Arm__ArmState_StartInkSink
	mov r3, #0
_02164FB0:
	ldr r1, [r4, #0xa3c]
	add r1, r1, r3, lsl #2
	ldr r2, [r1, #0x398]
	add r3, r3, #1
	ldr r1, [r2, #0x37c]
	cmp r1, #0xc
	streq r0, [r2, #0x378]
	cmp r3, #4
	blt _02164FB0
	ldrb r0, [r4, #0xae4]
	mov r6, #0
	cmp r0, #0
	ble _0216500C
	mov r5, #3
_02164FE8:
	ldr r0, [r4, #0xa3c]
	mov r1, r5
	add r0, r0, r6, lsl #2
	ldr r0, [r0, #0x378]
	bl Boss3SplatInk__Action_DecideNextAction
	ldrb r0, [r4, #0xae4]
	add r6, r6, #1
	cmp r6, r0
	blt _02164FE8
_0216500C:
	ldr r0, =Boss3__BossState_AwaitInkArmsBack
	str r0, [r4, #0xa40]
	ldmia sp!, {r4, r5, r6, pc}

// clang-format on
#endif
}

// waits for the arms to be back, then rests
NONMATCH_FUNC void Boss3__BossState_AwaitInkArmsBack(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

for (s32 i = 0; i < 4; i++)
{
    if (work->stage->arms[i]->actionState != 0)
        return;
}

work->flags &= ~2;
work->flags &= ~0x10;
Boss3__Action_DecideNextAction(work, 0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0xf0
	mov r4, r0
	bl Boss3__TurnToPlayer
	ldr r2, [r4, #0xa3c]
	mov r1, #0
_02165038:
	add r0, r2, r1, lsl #2
	ldr r0, [r0, #0x398]
	ldr r0, [r0, #0x37c]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	add r1, r1, #1
	cmp r1, #4
	blt _02165038
	add r2, r4, #0xa00
	ldrh r3, [r2, #0xda]
	mov r0, r4
	mov r1, #0
	bic r3, r3, #2
	strh r3, [r2, #0xda]
	ldrh r3, [r2, #0xda]
	bic r3, r3, #0x10
	strh r3, [r2, #0xda]
	bl Boss3__Action_DecideNextAction
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the idle pose while the arena is flooded, with the two sides of the head shown
NONMATCH_FUNC void Boss3__BossState_InitFloodedIdle(Boss3 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 0, NULL, TRUE);
BossHelpers__SetAnimation(&work->aniArmHit[0], B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 39, NULL, TRUE);
BossHelpers__SetAnimation(&work->aniArmHit[1], B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 39, NULL, TRUE);

work->parts[0].objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
work->parts[1].objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
work->timer     = 120;
work->stateBoss = Boss3__BossState_FloodedIdle;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r2, #1
	mov r4, r0
	str r2, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	mov r3, r1
	add r0, r0, #0xc00
	bl BossHelpers__SetAnimation
	mov r1, #0
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	ldr r2, [r4, #0xa30]
	add r0, r4, #0xf10
	mov r3, #0x27
	bl BossHelpers__SetAnimation
	mov r1, #0
	add r0, r4, #0x54
	str r1, [sp]
	mov r2, #1
	str r2, [sp, #4]
	ldr r2, [r4, #0xa30]
	add r0, r0, #0x1000
	mov r3, #0x27
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x384]
	add r0, r4, #0xa00
	bic r1, r1, #0x20
	str r1, [r4, #0x384]
	ldr r1, [r4, #0x6e8]
	mov r2, #0x78
	bic r1, r1, #0x20
	str r1, [r4, #0x6e8]
	ldr r1, =Boss3__BossState_FloodedIdle
	strh r2, [r0, #0xe6]
	str r1, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits, then picks one of the flooded arena's attacks
NONMATCH_FUNC void Boss3__BossState_FloodedIdle(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->timer != 0)
    work->timer--;

if ((work->flags & 2) != 0 || work->timer != 0)
    return;

u8 pick = Boss3Stage__PickFloodedAttack(work->stage);
if (pick == 0)
{
    Boss3__Action_DecideNextAction(work, 8);
    work->flags |= 2;
}
else if (pick == 1)
{
    Boss3__Action_DecideNextAction(work, 9);
    work->flags |= 2;
}
else if (pick == 2)
{
    Boss3__Action_DecideNextAction(work, 10);
    work->flags |= 2;
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	tst r1, #2
	ldreqh r0, [r0, #0xe6]
	cmpeq r0, #0
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__PickFloodedAttack
	cmp r0, #0
	bne _0216519C
	mov r0, r4
	mov r1, #8
	bl Boss3__Action_DecideNextAction
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	orr r1, r1, #2
	strh r1, [r0, #0xda]
	ldmia sp!, {r4, pc}
_0216519C:
	cmp r0, #1
	bne _021651C4
	mov r0, r4
	mov r1, #9
	bl Boss3__Action_DecideNextAction
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	orr r1, r1, #2
	strh r1, [r0, #0xda]
	ldmia sp!, {r4, pc}
_021651C4:
	cmp r0, #2
	ldmneia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0xa
	bl Boss3__Action_DecideNextAction
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	orr r1, r1, #2
	strh r1, [r0, #0xda]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the arm attack of the flooded arena: two or four arms
NONMATCH_FUNC void Boss3__BossState_StartFloodedArmAttack(Boss3 *work)
{
#ifdef NON_MATCHING
work->stateBoss = Boss3__BossState_SendFloodedArms;
work->armCount  = Boss3Stage__GetFloodedArmCount();
work->armDone   = 0;

if (work->armCount == 2)
{
    work->flags |= 8;
    Boss3Stage__ShuffleArmPlaces(work);
    work->armPattern = 0;
    work->armIndex   = 1;
    for (s32 i = 0; i < 2; i++)
    {
        Boss3Arm__SetAction(work->stage->arms[i], 1);
    }
}
else if (work->armCount == 4)
{
    work->flags &= ~8;
    Boss3Stage__ShuffleArmPlaces(work);
    work->armPattern = Boss3Stage__PickArmPattern();
    work->armIndex   = Boss3__sweepArmOrders[work->armPattern][work->armDone];
    Boss3Stage__SetArmActions(work->stage, 1);
}

work->flags &= ~4;
work->armReady = FALSE;
work->timer    = 140;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r1, =Boss3__BossState_SendFloodedArms
	mov r4, r0
	str r1, [r4, #0xa40]
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__GetFloodedArmCount
	strb r0, [r4, #0xadc]
	mov r0, #0
	strb r0, [r4, #0xadd]
	ldrb r0, [r4, #0xadc]
	cmp r0, #2
	bne _0216526C
	add r1, r4, #0xa00
	ldrh r2, [r1, #0xda]
	mov r0, r4
	orr r2, r2, #8
	strh r2, [r1, #0xda]
	bl Boss3Stage__ShuffleArmPlaces
	mov r6, #0
	mov r0, #1
	strb r6, [r4, #0xb0a]
	str r0, [r4, #0xae0]
	mov r5, r0
_02165248:
	ldr r0, [r4, #0xa3c]
	mov r1, r5
	add r0, r0, r6, lsl #2
	ldr r0, [r0, #0x398]
	bl Boss3Arm__SetAction
	add r6, r6, #1
	cmp r6, #2
	blt _02165248
	b _021652B8
_0216526C:
	cmp r0, #4
	bne _021652B8
	add r1, r4, #0xa00
	ldrh r2, [r1, #0xda]
	mov r0, r4
	bic r2, r2, #8
	strh r2, [r1, #0xda]
	bl Boss3Stage__ShuffleArmPlaces
	bl Boss3Stage__PickArmPattern
	strb r0, [r4, #0xb0a]
	ldrb r1, [r4, #0xadd]
	ldr r2, =Boss3__sweepArmOrders
	and r0, r0, #0xff
	add r0, r2, r0, lsl #4
	ldr r0, [r0, r1, lsl #2]
	mov r1, #1
	str r0, [r4, #0xae0]
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetArmActions
_021652B8:
	add r0, r4, #0xa00
	ldrh r3, [r0, #0xda]
	mov r2, #0
	mov r1, #0x8c
	bic r3, r3, #4
	strh r3, [r0, #0xda]
	str r2, [r4, #0xb00]
	strh r1, [r0, #0xe6]
	ldmia sp!, {r4, r5, r6, pc}

// clang-format on
#endif
}

// sends the arms one after the other in the flooded arena
NONMATCH_FUNC void Boss3__BossState_SendFloodedArms(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->timer == 0 && (work->flags & 4) == 0 && work->armDone < work->armCount)
{
    if (work->armDone < work->armCount)
    {
        if (work->flags & 8)
            work->armIndex = Boss3__sweepArmOrders[2][work->armDone + 2];
        else
            work->armIndex = Boss3__sweepArmOrders[work->armPattern][work->armDone];
    }

    if (work->armReady && work->armCooldown == 0)
    {
        work->flags |= 4;
        work->timer       = 10;
        work->armCooldown = 30;

        if (work->armDone == 0)
        {
            if (!Boss3Arm__TryStrike(work->stage->arms[work->armIndex]))
            {
                work->flags &= ~4;
                return;
            }
            work->armReady = FALSE;
            work->armDone++;
        }
        else
        {
            if (!Boss3Arm__TryStrike(work->stage->arms[work->armIndex]))
            {
                work->flags &= ~4;
                return;
            }
            work->armReady = FALSE;
            work->armDone++;
        }
    }
}

if (work->armDone == work->armCount && (work->flags & 4) == 0)
{
    work->stateBoss = Boss3__BossState_StartFloodedArmsStay;
    return;
}

if ((work->flags & 4) == 0)
{
    if (work->timer != 0)
        work->timer--;

    if (work->armCooldown != 0)
        work->armCooldown--;
}
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	bne _02165420
	ldrh r1, [r0, #0xda]
	tst r1, #4
	bne _02165420
	ldrb r0, [r4, #0xadc]
	ldrb r2, [r4, #0xadd]
	cmp r2, r0
	bhs _02165420
	bhs _02165354
	tst r1, #8
	beq _02165340
	ldr r0, =Boss3__sweepArmOrders+0x20
	add r1, r2, #2
	ldr r0, [r0, r1, lsl #2]
	str r0, [r4, #0xae0]
	b _02165354
_02165340:
	ldrb r1, [r4, #0xb0a]
	ldr r0, =Boss3__sweepArmOrders
	add r0, r0, r1, lsl #4
	ldr r0, [r0, r2, lsl #2]
	str r0, [r4, #0xae0]
_02165354:
	ldr r0, [r4, #0xb00]
	cmp r0, #0
	beq _02165420
	add r1, r4, #0xb00
	ldrh r0, [r1, #8]
	cmp r0, #0
	bne _02165420
	add r0, r4, #0xa00
	ldrh ip, [r0, #0xda]
	mov r3, #0xa
	mov r2, #0x1e
	orr ip, ip, #4
	strh ip, [r0, #0xda]
	strh r3, [r0, #0xe6]
	strh r2, [r1, #8]
	ldrb r0, [r4, #0xadd]
	ldr r1, [r4, #0xa3c]
	cmp r0, #0
	ldr r0, [r4, #0xae0]
	bne _021653E4
	add r0, r1, r0, lsl #2
	ldr r0, [r0, #0x398]
	bl Boss3Arm__TryStrike
	cmp r0, #0
	bne _021653CC
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	bic r1, r1, #4
	strh r1, [r0, #0xda]
	ldmia sp!, {r4, pc}
_021653CC:
	mov r0, #0
	str r0, [r4, #0xb00]
	ldrb r0, [r4, #0xadd]
	add r0, r0, #1
	strb r0, [r4, #0xadd]
	b _02165420
_021653E4:
	add r0, r1, r0, lsl #2
	ldr r0, [r0, #0x398]
	bl Boss3Arm__TryStrike
	cmp r0, #0
	bne _0216540C
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	bic r1, r1, #4
	strh r1, [r0, #0xda]
	ldmia sp!, {r4, pc}
_0216540C:
	mov r0, #0
	str r0, [r4, #0xb00]
	ldrb r0, [r4, #0xadd]
	add r0, r0, #1
	strb r0, [r4, #0xadd]
_02165420:
	ldrb r1, [r4, #0xadd]
	ldrb r0, [r4, #0xadc]
	cmp r1, r0
	bne _02165448
	add r0, r4, #0xa00
	ldrh r0, [r0, #0xda]
	tst r0, #4
	ldreq r0, =Boss3__BossState_StartFloodedArmsStay
	streq r0, [r4, #0xa40]
	ldmeqia sp!, {r4, pc}
_02165448:
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	tst r1, #4
	ldmneia sp!, {r4, pc}
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xb00
	ldrh r1, [r0, #8]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #8]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// how long the arms stay out
NONMATCH_FUNC void Boss3__BossState_StartFloodedArmsStay(Boss3 *work)
{
#ifdef NON_MATCHING
if (work->armIndex == 0)
    work->timer = 3 * Boss3Stage__GetArmStayTime(work->stage);
else
    work->timer = Boss3Stage__GetArmStayTime(work->stage);

work->stateBoss = Boss3__BossState_RetractFloodedArms;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0xae0]
	cmp r0, #0
	ldr r0, [r4, #0xa3c]
	bne _021654B8
	bl Boss3Stage__GetArmStayTime
	add r1, r0, r0, lsl #1
	add r0, r4, #0xa00
	strh r1, [r0, #0xe6]
	b _021654C4
_021654B8:
	bl Boss3Stage__GetArmStayTime
	add r1, r4, #0xa00
	strh r0, [r1, #0xe6]
_021654C4:
	ldr r0, =Boss3__BossState_RetractFloodedArms
	str r0, [r4, #0xa40]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// draws back the arms that are waiting
NONMATCH_FUNC void Boss3__BossState_RetractFloodedArms(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->timer != 0)
    work->timer--;

if (work->timer != 0)
    return;

for (s32 i = 0; i < 4; i++)
{
    Boss3Arm *arm = work->stage->arms[i];
    if (arm->actionState == 2)
        arm->stateArm = Boss3Arm__ArmState_StartSink;
}

work->stateBoss = Boss3__BossState_AwaitFloodedArmsBack;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r0, [r0, #0xe6]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	ldr r0, =Boss3Arm__ArmState_StartSink
	mov r3, #0
_02165510:
	ldr r1, [r4, #0xa3c]
	add r1, r1, r3, lsl #2
	ldr r2, [r1, #0x398]
	add r3, r3, #1
	ldr r1, [r2, #0x37c]
	cmp r1, #2
	streq r0, [r2, #0x378]
	cmp r3, #4
	blt _02165510
	ldr r0, =Boss3__BossState_AwaitFloodedArmsBack
	str r0, [r4, #0xa40]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits for the arms to be back, then idles again
NONMATCH_FUNC void Boss3__BossState_AwaitFloodedArmsBack(Boss3 *work)
{
#ifdef NON_MATCHING
for (s32 i = 0; i < 4; i++)
{
    s32 state = work->stage->arms[i]->actionState;
    if (state == 16)
        return;
    if ((u32)(state - 2) <= 2)
        return;
}

work->flags &= ~2;
Boss3Stage__SetArmActions(work->stage, 15);
Boss3__Action_DecideNextAction(work, 7);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r2, [r4, #0xa3c]
	mov r1, #0
_02165558:
	add r0, r2, r1, lsl #2
	ldr r0, [r0, #0x398]
	ldr r0, [r0, #0x37c]
	cmp r0, #0x10
	ldmeqia sp!, {r4, pc}
	sub r0, r0, #2
	cmp r0, #2
	ldmlsia sp!, {r4, pc}
	add r1, r1, #1
	cmp r1, #4
	blt _02165558
	add r0, r4, #0xa00
	ldrh r2, [r0, #0xda]
	mov r1, #0xf
	bic r2, r2, #2
	strh r2, [r0, #0xda]
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetArmActions
	mov r0, r4
	mov r1, #7
	bl Boss3__Action_DecideNextAction
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the sweep: picks the side to start from and gives the arms a hit box
NONMATCH_FUNC void Boss3__BossState_StartSweep(Boss3 *work)
{
#ifdef NON_MATCHING
u16 angle = BossHelpers__Arena__GetAngle(gPlayer->objWork.position.x, BOSS3_STAGE_START, BOSS3_STAGE_END);
u16 diff  = (s16)(u16)(work->playerPos + 0x2000) - (s16)angle;

if (diff <= 0x2000)
    work->attackData.word[0] = 0;
else
    work->attackData.word[0] = 1;

for (s32 i = 0; i < 4; i++)
{
    ObjRect__SetBox2D(&work->stage->arms[i]->gameWork.colliders[1].rect, Boss3__spinHitbox[0], Boss3__spinHitbox[1], Boss3__spinHitbox[2], Boss3__spinHitbox[3]);
}

work->attackData.word[1] = 1;
work->timer             = 60;
work->armIndex          = 3;
PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_SPIN);
work->stateBoss = Boss3__BossState_SendSweepArms;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	ldr r1, =gPlayer
	mov r4, r0
	ldr r0, [r1, #0]
	ldr r2, =0x006BAA99
	ldr r0, [r0, #0x44]
	mov r1, #0x40000
	bl BossHelpers__Arena__GetAngle
	add r1, r4, #0xa00
	mov r0, r0, lsl #0x10
	ldrh r1, [r1, #0xd6]
	mov r2, r0, lsr #0x10
	ldr r5, =Boss3__pairStartAngles
	add r0, r1, #0x2000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r1, r2, lsl #0x10
	mov r0, r0, lsl #0x10
	mov r1, r1, asr #0x10
	rsb r0, r1, r0, asr #16
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #0x2000
	movls r0, #0
	movhi r0, #1
	str r0, [r4, #0xaf0]
	mov r6, #0
_02165628:
	ldrsh r0, [r5, #0xa]
	str r0, [sp]
	ldr r0, [r4, #0xa3c]
	ldrsh r1, [r5, #4]
	add r0, r0, r6, lsl #2
	ldr r0, [r0, #0x398]
	ldrsh r2, [r5, #6]
	ldrsh r3, [r5, #8]
	add r0, r0, #0x258
	bl ObjRect__SetBox2D
	add r6, r6, #1
	cmp r6, #4
	blt _02165628
	mov r0, #1
	str r0, [r4, #0xaf4]
	add r0, r4, #0xa00
	mov r1, #0x3c
	strh r1, [r0, #0xe6]
	mov r0, #3
	mov r2, #0xa1
	str r0, [r4, #0xae0]
	mov r0, #0
	sub r1, r2, #0xa2
	stmia sp, {r0, r2}
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, =Boss3__BossState_SendSweepArms
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}

// clang-format on
#endif
}

// the sweep once more, from the other side
NONMATCH_FUNC void Boss3__BossState_StartReverseSweep(Boss3 *work)
{
#ifdef NON_MATCHING
work->attackData.word[1] = 0;

if (work->attackData.word[0] != 0)
    work->attackData.word[0] = 0;
else
    work->attackData.word[0] = 1;

work->timer    = 60;
work->armIndex = 3;
PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_SPIN);
work->stateBoss = Boss3__BossState_SendSweepArms;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	mov r1, #0
	str r1, [r4, #0xaf4]
	ldr r0, [r4, #0xaf0]
	mov r2, #3
	cmp r0, #0
	strne r1, [r4, #0xaf0]
	moveq r0, #1
	streq r0, [r4, #0xaf0]
	add r0, r4, #0xa00
	mov r1, #0x3c
	strh r1, [r0, #0xe6]
	str r2, [r4, #0xae0]
	mov r2, #0
	mov r0, #0xa1
	str r2, [sp]
	sub r1, r0, #0xa2
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, =Boss3__BossState_SendSweepArms
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// sends the arms round one after the other
NONMATCH_FUNC void Boss3__BossState_SendSweepArms(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->timer != 0)
    work->timer--;

if (work->timer != 0)
    return;

Boss3Arm__SetAction(work->stage->arms[work->armIndex], 17);
work->timer = 60;

if (work->armIndex == 0)
    work->stateBoss = Boss3__BossState_AwaitSweepEnd;
else
    work->armIndex--;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r0, [r0, #0xe6]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	ldr r2, [r4, #0xa3c]
	ldr r0, [r4, #0xae0]
	mov r1, #0x11
	add r0, r2, r0, lsl #2
	ldr r0, [r0, #0x398]
	bl Boss3Arm__SetAction
	add r0, r4, #0xa00
	mov r1, #0x3c
	strh r1, [r0, #0xe6]
	ldr r0, [r4, #0xae0]
	cmp r0, #0
	ldreq r0, =Boss3__BossState_AwaitSweepEnd
	streq r0, [r4, #0xa40]
	subne r0, r0, #1
	strne r0, [r4, #0xae0]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// when all the arms have gone round, repeats once or takes the hit boxes back
NONMATCH_FUNC void Boss3__BossState_AwaitSweepEnd(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3Arm **arms = work->stage->arms;

Boss3__TurnToPlayer(work, 0xF0);

for (s32 i = 0; i < 4; i++)
{
    if (arms[i]->actionState != 15)
        return;
}

NNS_SndPlayerStopSeq(work->gameWork.objWork.sequencePlayerPtr, 30);

if (work->attackData.word[1] != 0)
{
    work->stateBoss = Boss3__BossState_StartReverseSweep;
    return;
}

for (s32 i = 0; i < 4; i++)
{
    ObjRect__SetBox2D(&work->stage->arms[i]->gameWork.colliders[1].rect, Boss3__armHitboxes[1][0], Boss3__armHitboxes[1][1], Boss3__armHitboxes[1][2], Boss3__armHitboxes[1][3]);
}

Boss3__Action_DecideNextAction(work, 7);
work->flags &= ~2;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #4
	mov r4, r0
	ldr r2, [r4, #0xa3c]
	mov r1, #0xf0
	add r5, r2, #0x398
	bl Boss3__TurnToPlayer
	mov r1, #0
_021657C4:
	ldr r0, [r5, r1, lsl #2]
	ldr r0, [r0, #0x37c]
	cmp r0, #0xf
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, r5, r6, pc}
	add r1, r1, #1
	cmp r1, #4
	blt _021657C4
	ldr r0, [r4, #0x138]
	mov r1, #0x1e
	bl NNS_SndPlayerStopSeq
	ldr r0, [r4, #0xaf4]
	cmp r0, #0
	ldrne r0, =Boss3__BossState_StartReverseSweep
	addne sp, sp, #4
	strne r0, [r4, #0xa40]
	ldmneia sp!, {r3, r4, r5, r6, pc}
	ldr r5, =Boss3__pairStartAngles
	mov r6, #0
_02165810:
	ldrsh r0, [r5, #0x4a]
	str r0, [sp]
	ldr r0, [r4, #0xa3c]
	ldrsh r1, [r5, #0x44]
	add r0, r0, r6, lsl #2
	ldr r0, [r0, #0x398]
	ldrsh r2, [r5, #0x46]
	ldrsh r3, [r5, #0x48]
	add r0, r0, #0x258
	bl ObjRect__SetBox2D
	add r6, r6, #1
	cmp r6, #4
	blt _02165810
	mov r0, r4
	mov r1, #7
	bl Boss3__Action_DecideNextAction
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	bic r1, r1, #2
	strh r1, [r0, #0xda]
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}

// clang-format on
#endif
}

// puts the cloud of ink in the water
NONMATCH_FUNC void Boss3__CreateInk(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3Stage *stage = work->stage;

stage->dimInk        = SpawnStageObject(MAPOBJECT_305, 0, 0, Boss3DimInk);
stage->dimInk->stage = stage;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x14
	ldr r4, [r0, #0xa3c]
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r1, [sp, #8]
	str r1, [sp, #0xc]
	ldr r0, =0x00000131
	mov r2, r1
	mov r3, r1
	str r1, [sp, #0x10]
	bl GameObject__SpawnObject
	str r0, [r4, #0x388]
	str r4, [r0, #0x374]
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, pc}

// clang-format on
#endif
}

// opens the mouth to darken the water
NONMATCH_FUNC void Boss3__BossState_InitDimInk(Boss3 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 34, NULL, FALSE);
work->inkUsed   = TRUE;
work->stateBoss = Boss3__BossState_AwaitDimMouthOpen;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	add r0, r0, #0xc00
	mov r3, #0x22
	bl BossHelpers__SetAnimation
	mov r1, #1
	ldr r0, =Boss3__BossState_AwaitDimMouthOpen
	str r1, [r4, #0xaec]
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits for the mouth to open
NONMATCH_FUNC void Boss3__BossState_AwaitDimMouthOpen(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->aniBody.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
    work->stateBoss = Boss3__BossState_HoldDimMouth;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	add r0, r4, #0xe00
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	ldrne r0, =Boss3__BossState_HoldDimMouth
	strne r0, [r4, #0xa40]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// holds the open mouth
NONMATCH_FUNC void Boss3__BossState_HoldDimMouth(Boss3 *work)
{
#ifdef NON_MATCHING
work->timer = 5;
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 35, NULL, TRUE);
work->stateBoss = Boss3__BossState_DimDelay;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r0, r4, #0xa00
	mov r1, #5
	strh r1, [r0, #0xe6]
	mov r1, #0
	add r0, r4, #0x1cc
	str r1, [sp]
	mov r2, #1
	str r2, [sp, #4]
	ldr r2, [r4, #0xa30]
	add r0, r0, #0xc00
	mov r3, #0x23
	bl BossHelpers__SetAnimation
	ldr r0, =Boss3__BossState_DimDelay
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits
NONMATCH_FUNC void Boss3__BossState_DimDelay(Boss3 *work)
{
#ifdef NON_MATCHING
if (work->timer != 0)
    work->timer--;

if (work->timer == 0)
    work->stateBoss = Boss3__BossState_StartDimSpit;
#else
    // clang-format off
	add r1, r0, #0xa00
	ldrh r2, [r1, #0xe6]
	cmp r2, #0
	subne r2, r2, #1
	strneh r2, [r1, #0xe6]
	add r1, r0, #0xa00
	ldrh r1, [r1, #0xe6]
	cmp r1, #0
	ldreq r1, =Boss3__BossState_StartDimSpit
	streq r1, [r0, #0xa40]
	bx lr

// clang-format on
#endif
}

// starts the spit
NONMATCH_FUNC void Boss3__BossState_StartDimSpit(Boss3 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 36, NULL, FALSE);
work->stateBoss = Boss3__BossState_SpitDimInk;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	add r0, r0, #0xc00
	mov r3, #0x24
	bl BossHelpers__SetAnimation
	ldr r0, =Boss3__BossState_SpitDimInk
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// at the first frame after the start, spits the ink
NONMATCH_FUNC void Boss3__BossState_SpitDimInk(Boss3 *work)
{
#ifdef NON_MATCHING
if (work->aniBody.currentAnimObj[B3D_ANIM_JOINT_ANIM]->frame == FLOAT_TO_FX32(1.0))
{
    Boss3__CreateInk(work);
    PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_SUMI);
}

if (work->aniBody.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
    work->stateBoss = Boss3__BossState_CloseDimMouth;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r1, [r4, #0xeb0]
	ldr r1, [r1, #0]
	cmp r1, #0x1000
	bne _02165A30
	bl Boss3__CreateInk
	mov r2, #0
	mov r0, #0xa4
	sub r1, r0, #0xa5
	str r2, [sp]
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_02165A30:
	add r0, r4, #0xe00
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	ldrne r0, =Boss3__BossState_CloseDimMouth
	strne r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// closes the mouth
NONMATCH_FUNC void Boss3__BossState_CloseDimMouth(Boss3 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 37, NULL, FALSE);
work->stateBoss = Boss3__BossState_AwaitDimMouthClosed;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	add r0, r0, #0xc00
	mov r3, #0x25
	bl BossHelpers__SetAnimation
	ldr r0, =Boss3__BossState_AwaitDimMouthClosed
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits for the mouth to close
NONMATCH_FUNC void Boss3__BossState_AwaitDimMouthClosed(Boss3 *work)
{
#ifdef NON_MATCHING
if (work->aniBody.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
    work->stateBoss = Boss3__BossState_EndDimInk;
#else
    // clang-format off
	add r1, r0, #0xe00
	ldrh r1, [r1, #0xd8]
	tst r1, #0x8000
	ldrne r1, =Boss3__BossState_EndDimInk
	strne r1, [r0, #0xa40]
	bx lr

// clang-format on
#endif
}

// back to the idle pose
NONMATCH_FUNC void Boss3__BossState_EndDimInk(Boss3 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 0, NULL, TRUE);
work->stateBoss = Boss3__BossState_AwaitDimCloud;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r2, #1
	mov r4, r0
	str r2, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	mov r3, r1
	add r0, r0, #0xc00
	bl BossHelpers__SetAnimation
	ldr r0, =Boss3__BossState_AwaitDimCloud
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits for the cloud to have spread
NONMATCH_FUNC void Boss3__BossState_AwaitDimCloud(Boss3 *work)
{
#ifdef NON_MATCHING
if (work->stage->dimInk->shownModel != 2)
    return;

Boss3__Action_DecideNextAction(work, 7);
work->flags &= ~2;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0xa3c]
	ldr r1, [r1, #0x388]
	add r1, r1, #0x300
	ldrh r1, [r1, #0xc8]
	cmp r1, #2
	ldmneia sp!, {r4, pc}
	mov r1, #7
	bl Boss3__Action_DecideNextAction
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xda]
	bic r1, r1, #2
	strh r1, [r0, #0xda]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the flood: the two sides of the head lift their arms and the screens change
NONMATCH_FUNC void Boss3__BossState_InitFlood(Boss3 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArmHit[0], B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 38, NULL, FALSE);
BossHelpers__SetAnimation(&work->aniArmHit[1], B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 38, NULL, FALSE);

work->parts[0].objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
work->parts[1].objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
work->playerPos     = BossHelpers__Arena__GetAngle(gPlayer->objWork.position.x, BOSS3_STAGE_START, BOSS3_STAGE_END);
work->playerPosStep = 0;

Boss3Stage__SetArmActions(work->stage, 19);
PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_APPEAR);
SetHUDActiveScreen(1);
work->stateBoss = Boss3__BossState_ArmsRiseForFlood;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	ldr r2, [r4, #0xa30]
	add r0, r4, #0xf10
	mov r3, #0x26
	bl BossHelpers__SetAnimation
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0x54
	ldr r2, [r4, #0xa30]
	add r0, r0, #0x1000
	mov r3, #0x26
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x384]
	ldr r0, =gPlayer
	bic r1, r1, #0x20
	str r1, [r4, #0x384]
	ldr r1, [r4, #0x6e8]
	ldr r2, =0x006BAA99
	bic r1, r1, #0x20
	str r1, [r4, #0x6e8]
	ldr r0, [r0, #0]
	mov r1, #0x40000
	ldr r0, [r0, #0x44]
	bl BossHelpers__Arena__GetAngle
	add r1, r4, #0xa00
	strh r0, [r1, #0xd6]
	mov r0, #0
	strh r0, [r1, #0xd8]
	ldr r0, [r4, #0xa3c]
	mov r1, #0x13
	bl Boss3Stage__SetArmActions
	mov r0, #0
	str r0, [sp]
	mov r0, #0x9f
	str r0, [sp, #4]
	sub r1, r0, #0xa0
	ldr r0, [r4, #0xa3c]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
	mov r0, #1
	bl SetHUDActiveScreen
	ldr r0, =Boss3__BossState_ArmsRiseForFlood
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the arms rise, following the player, until they are up and start to sweep him
NONMATCH_FUNC void Boss3__BossState_ArmsRiseForFlood(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);
Boss3Stage__SetCameras_Far(work->stage);

u16 angle           = BossHelpers__Arena__GetAngle(gPlayer->objWork.position.x, BOSS3_STAGE_START, BOSS3_STAGE_END);
work->playerPosStep = BossHelpers__Math__Func_2039360(work->playerPos, angle, work->playerPosStep, 11, 22, 0x222, 0x222);
work->playerPos += work->playerPosStep;

if (work->aniArmHit[0].currentAnimObj[B3D_ANIM_JOINT_ANIM]->frame == FLOAT_TO_FX32(51.0))
    PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_ATTACK);

if (work->aniArmHit[0].animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
{
    work->armsSwept = TRUE;
    work->stateBoss = Boss3__BossState_RaiseWater;
}
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetCameras_Far
	ldr r0, =gPlayer
	ldr r2, =0x006BAA99
	ldr r0, [r0, #0]
	mov r1, #0x40000
	ldr r0, [r0, #0x44]
	bl BossHelpers__Arena__GetAngle
	mov r1, #0x16
	str r1, [sp]
	add r1, r1, #0x20c
	str r1, [sp, #4]
	str r1, [sp, #8]
	add r2, r4, #0xa00
	mov r1, r0
	ldrh r0, [r2, #0xd6]
	ldrsh r2, [r2, #0xd8]
	mov r3, #0xb
	bl BossHelpers__Math__Func_2039360
	add r1, r4, #0xa00
	strh r0, [r1, #0xd8]
	ldrh r2, [r1, #0xd6]
	ldrsh r0, [r1, #0xd8]
	add r0, r2, r0
	strh r0, [r1, #0xd6]
	ldr r0, [r4, #0xff4]
	ldr r0, [r0, #0]
	cmp r0, #0x33000
	bne _02165CB8
	mov r0, #0
	mov r1, #0xa0
	stmia sp, {r0, r1}
	sub r1, r1, #0xa1
	ldr r0, [r4, #0xa3c]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
_02165CB8:
	add r0, r4, #0x1000
	ldrh r0, [r0, #0x1c]
	tst r0, #0x8000
	addeq sp, sp, #0xc
	ldmeqia sp!, {r3, r4, pc}
	mov r1, #1
	ldr r0, =Boss3__BossState_RaiseWater
	str r1, [r4, #0xae8]
	str r0, [r4, #0xa40]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}

// clang-format on
#endif
}

// the water rises
NONMATCH_FUNC void Boss3__BossState_RaiseWater(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3Stage *stage = work->stage;

Boss3__TurnToPlayer(work, 0xF0);
Boss3Stage__SetCameras_Flooded(work->stage);

if (Boss3Stage__MoveWater(stage, stage->waterLow, stage->waterHigh))
    work->stateBoss = Boss3__BossState_StartFloodedDelay;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	mov r1, #0xf0
	ldr r4, [r5, #0xa3c]
	bl Boss3__TurnToPlayer
	ldr r0, [r5, #0xa3c]
	bl Boss3Stage__SetCameras_Flooded
	ldr r1, [r4, #0x3d4]
	ldr r2, [r4, #0x3d8]
	mov r0, r4
	bl Boss3Stage__MoveWater
	cmp r0, #0
	ldrne r0, =Boss3__BossState_StartFloodedDelay
	strne r0, [r5, #0xa40]
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// starts the wait with the water up
NONMATCH_FUNC void Boss3__BossState_StartFloodedDelay(Boss3 *work)
{
#ifdef NON_MATCHING
work->timer     = 120;
work->stateBoss = Boss3__BossState_AwaitFloodedFight;
#else
    // clang-format off
	add r1, r0, #0xa00
	mov r3, #0x78
	ldr r2, =Boss3__BossState_AwaitFloodedFight
	strh r3, [r1, #0xe6]
	str r2, [r0, #0xa40]
	bx lr

// clang-format on
#endif
}

// after the wait, the flooded arena's fight starts
NONMATCH_FUNC void Boss3__BossState_AwaitFloodedFight(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);
Boss3Stage__SetCameras_Flooding(work->stage);

if (work->timer != 0)
    work->timer--;

if (work->timer != 0)
    return;

Boss3Stage__SetCameras_FloodingFast(work->stage);

if (work->stage->isScreenSplashed != 0)
    work->stage->isScreenSplashed = 0;

Boss3__Action_DecideNextAction(work, 7);
Boss3Stage__SetArmActions(work->stage, 15);
work->flags &= ~2;
work->isFlooded = TRUE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetCameras_Flooding
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r0, [r0, #0xe6]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetCameras_FloodingFast
	ldr r1, [r4, #0xa3c]
	ldr r0, [r1, #0x40c]
	cmp r0, #0
	movne r0, #0
	strne r0, [r1, #0x40c]
	mov r0, r4
	mov r1, #7
	bl Boss3__Action_DecideNextAction
	ldr r0, [r4, #0xa3c]
	mov r1, #0xf
	bl Boss3Stage__SetArmActions
	add r0, r4, #0xa00
	ldrh r2, [r0, #0xda]
	mov r1, #1
	bic r2, r2, #2
	strh r2, [r0, #0xda]
	str r1, [r4, #0xa50]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the draining: the ink cloud is told to go and the arms rest
NONMATCH_FUNC void Boss3__BossState_InitDrain(Boss3 *work)
{
#ifdef NON_MATCHING
if (work->stage->dimInk != NULL)
    work->stage->dimInk->stateInk = Boss3DimInk__InkState_InitClear;

Boss3Stage__SetArmActions(work->stage, 0);
SetHUDActiveScreen(0);
work->stateBoss = Boss3__BossState_LowerWater;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0xa3c]
	ldr r1, [r0, #0x388]
	cmp r1, #0
	ldrne r0, =Boss3DimInk__InkState_InitClear
	strne r0, [r1, #0x378]
	ldr r0, [r4, #0xa3c]
	mov r1, #0
	bl Boss3Stage__SetArmActions
	mov r0, #0
	bl SetHUDActiveScreen
	ldr r0, =Boss3__BossState_LowerWater
	str r0, [r4, #0xa40]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the water goes down
NONMATCH_FUNC void Boss3__BossState_LowerWater(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3Stage *stage = work->stage;

Boss3__TurnToPlayer(work, 0xF0);
Boss3Stage__SetCameras_Flooded(work->stage);

if (Boss3Stage__MoveWater(stage, stage->waterHigh, stage->waterLow))
    work->stateBoss = Boss3__BossState_LowerHeadArms;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	mov r1, #0xf0
	ldr r4, [r5, #0xa3c]
	bl Boss3__TurnToPlayer
	ldr r0, [r5, #0xa3c]
	bl Boss3Stage__SetCameras_Flooded
	ldr r1, [r4, #0x3d8]
	ldr r2, [r4, #0x3d4]
	mov r0, r4
	bl Boss3Stage__MoveWater
	cmp r0, #0
	ldrne r0, =Boss3__BossState_LowerHeadArms
	strne r0, [r5, #0xa40]
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// the two sides of the head put their arms down
NONMATCH_FUNC void Boss3__BossState_LowerHeadArms(Boss3 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArmHit[0], B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 40, NULL, FALSE);
BossHelpers__SetAnimation(&work->aniArmHit[1], B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 40, NULL, FALSE);
work->armsSwept = FALSE;
work->stateBoss = Boss3__BossState_AwaitArmsDown;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	ldr r2, [r4, #0xa30]
	add r0, r4, #0xf10
	mov r3, #0x28
	bl BossHelpers__SetAnimation
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0x54
	ldr r2, [r4, #0xa30]
	add r0, r0, #0x1000
	mov r3, #0x28
	bl BossHelpers__SetAnimation
	mov r1, #0
	ldr r0, =Boss3__BossState_AwaitArmsDown
	str r1, [r4, #0xae8]
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// following the player until the arms are down, then the anger starts over
NONMATCH_FUNC void Boss3__BossState_AwaitArmsDown(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);
Boss3Stage__SetCameras_Far(work->stage);

u16 angle           = BossHelpers__Arena__GetAngle(gPlayer->objWork.position.x, BOSS3_STAGE_START, BOSS3_STAGE_END);
work->playerPosStep = BossHelpers__Math__Func_2039360(work->playerPos, angle, work->playerPosStep, 11, 22, 0x222, 0x222);
work->playerPos += work->playerPosStep;

if ((work->aniArmHit[0].animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

work->parts[0].objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
work->parts[1].objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
work->stage->dryHits = 0;
Boss3__SetAngerLevel(work, Boss3Stage__GetAngerLevel(work->stage));
work->stateBoss = Boss3__BossState_AwaitDryFight;
work->timer     = 120;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetCameras_Far
	ldr r0, =gPlayer
	ldr r2, =0x006BAA99
	ldr r0, [r0, #0]
	mov r1, #0x40000
	ldr r0, [r0, #0x44]
	bl BossHelpers__Arena__GetAngle
	mov r1, #0x16
	str r1, [sp]
	add r1, r1, #0x20c
	str r1, [sp, #4]
	str r1, [sp, #8]
	add r2, r4, #0xa00
	mov r1, r0
	ldrh r0, [r2, #0xd6]
	ldrsh r2, [r2, #0xd8]
	mov r3, #0xb
	bl BossHelpers__Math__Func_2039360
	add r1, r4, #0xa00
	strh r0, [r1, #0xd8]
	ldrh r3, [r1, #0xd6]
	ldrsh r2, [r1, #0xd8]
	add r0, r4, #0x1000
	add r2, r3, r2
	strh r2, [r1, #0xd6]
	ldrh r0, [r0, #0x1c]
	tst r0, #0x8000
	addeq sp, sp, #0xc
	ldmeqia sp!, {r3, r4, pc}
	ldr r0, [r4, #0x384]
	mov r1, #0
	orr r0, r0, #0x20
	str r0, [r4, #0x384]
	ldr r0, [r4, #0x6e8]
	orr r0, r0, #0x20
	str r0, [r4, #0x6e8]
	ldr r0, [r4, #0xa3c]
	add r0, r0, #0x300
	strh r1, [r0, #0xba]
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__GetAngerLevel
	mov r1, r0
	mov r0, r4
	bl Boss3__SetAngerLevel
	ldr r1, =Boss3__BossState_AwaitDryFight
	add r0, r4, #0xa00
	str r1, [r4, #0xa40]
	mov r1, #0x78
	strh r1, [r0, #0xe6]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}

// clang-format on
#endif
}

// after the wait, the dry arena's fight starts
NONMATCH_FUNC void Boss3__BossState_AwaitDryFight(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);
Boss3Stage__SetCameras_AnglePanSlow(work->stage);

if (work->timer != 0)
    work->timer--;

if (work->timer != 0)
    return;

Boss3Stage__SetCameras_Normal(work->stage);
Boss3__Action_DecideNextAction(work, 0);
Boss3Stage__SetArmActions(work->stage, 0);
work->flags &= ~2;
work->isFlooded = FALSE;
work->inkUsed   = FALSE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetCameras_AnglePanSlow
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r0, [r0, #0xe6]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetCameras_Normal
	mov r0, r4
	mov r1, #0
	bl Boss3__Action_DecideNextAction
	ldr r0, [r4, #0xa3c]
	mov r1, #0
	bl Boss3Stage__SetArmActions
	add r0, r4, #0xa00
	ldrh r2, [r0, #0xda]
	mov r1, #0
	bic r2, r2, #2
	strh r2, [r0, #0xda]
	str r1, [r4, #0xa50]
	str r1, [r4, #0xaec]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// starts the hurt state at the next frame
NONMATCH_FUNC void Boss3__DamageState_Init(Boss3 *work)
{
#ifdef NON_MATCHING
work->stateDamage = Boss3__DamageState_Flinch;
#else
    // clang-format off
	ldr r1, =Boss3__DamageState_Flinch
	str r1, [r0, #0xa44]
	bx lr

// clang-format on
#endif
}

// the flinch
NONMATCH_FUNC void Boss3__DamageState_Flinch(Boss3 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 31, NULL, FALSE);
Boss3__SetPaletteAnim(work, 1);
work->stateDamage = Boss3__DamageState_Flash;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	add r0, r0, #0xc00
	mov r3, #0x1f
	bl BossHelpers__SetAnimation
	mov r0, r4
	mov r1, #1
	bl Boss3__SetPaletteAnim
	ldr r0, =Boss3__DamageState_Flash
	str r0, [r4, #0xa44]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// flashes between the hurt palette and the anger's one
NONMATCH_FUNC void Boss3__DamageState_Flash(Boss3 *work)
{
#ifdef NON_MATCHING
if ((work->aniBody.currentAnimObj[B3D_ANIM_JOINT_ANIM]->frame >> 12) & 4)
    Boss3__SetBodyPalette(work, work->stage->angerLevel);
else
    Boss3__SetPaletteAnim(work, 1);

if (work->aniBody.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
    work->stateDamage = Boss3__DamageState_Recover;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0xeb0]
	ldr r1, [r1, #0]
	mov r1, r1, asr #0xc
	tst r1, #4
	beq _021660B8
	ldr r1, [r4, #0xa3c]
	add r1, r1, #0x300
	ldrh r1, [r1, #0xbc]
	bl Boss3__SetBodyPalette
	b _021660C0
_021660B8:
	mov r1, #1
	bl Boss3__SetPaletteAnim
_021660C0:
	add r0, r4, #0xe00
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	ldrne r0, =Boss3__DamageState_Recover
	strne r0, [r4, #0xa44]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the recovery
NONMATCH_FUNC void Boss3__DamageState_Recover(Boss3 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 32, NULL, FALSE);
Boss3__SetBodyPalette(work, work->stage->angerLevel);
work->stateDamage = Boss3__DamageState_End;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	add r0, r0, #0xc00
	mov r3, #0x20
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0xa3c]
	mov r0, r4
	add r1, r1, #0x300
	ldrh r1, [r1, #0xbc]
	bl Boss3__SetBodyPalette
	ldr r0, =Boss3__DamageState_End
	str r0, [r4, #0xa44]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// back to the idle pose
NONMATCH_FUNC void Boss3__DamageState_End(Boss3 *work)
{
#ifdef NON_MATCHING
if ((work->aniBody.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 0, NULL, TRUE);
work->stateDamage = NULL;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r0, r4, #0xe00
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r1, #0
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	mov r3, r1
	add r0, r0, #0xc00
	bl BossHelpers__SetAnimation
	mov r0, #0
	str r0, [r4, #0xa44]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the body's palette for an anger level
NONMATCH_FUNC void Boss3__SetBodyPalette(Boss3 *work, s32 kind)
{
#ifdef NON_MATCHING
switch (kind)
{
    case 0:
        Boss3__SetPaletteAnim(work, 2);
        break;

    case 1:
        Boss3__SetPaletteAnim(work, 4);
        break;

    case 2:
        Boss3__SetPaletteAnim(work, 6);
        break;
}
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	cmp r1, #0
	beq _021661A4
	cmp r1, #1
	beq _021661B0
	cmp r1, #2
	beq _021661BC
	ldmia sp!, {r3, pc}
_021661A4:
	mov r1, #2
	bl Boss3__SetPaletteAnim
	ldmia sp!, {r3, pc}
_021661B0:
	mov r1, #4
	bl Boss3__SetPaletteAnim
	ldmia sp!, {r3, pc}
_021661BC:
	mov r1, #6
	bl Boss3__SetPaletteAnim
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// shows the change of anger level: a flash, and at the last one a cry and its effect
NONMATCH_FUNC void Boss3__PaletteState_ShowAnger(Boss3 *work)
{
#ifdef NON_MATCHING
switch (work->stage->angerLevel)
{
    case 0:
        Boss3__SetPaletteAnim(work, 3);
        break;

    case 1:
        Boss3__SetPaletteAnim(work, 3);
        break;

    case 2:
        Boss3__SetPaletteAnim(work, 5);
        PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_ANGER);
        BossFX__CreateKrackenAngry(0, work->gameWork.objWork.position.x, -work->gameWork.objWork.position.y, work->gameWork.objWork.position.z);
        break;
}

BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 31, NULL, FALSE);
work->statePalette = Boss3__PaletteState_AwaitAnger;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r1, [r4, #0xa3c]
	add r1, r1, #0x300
	ldrh r1, [r1, #0xbc]
	cmp r1, #0
	beq _021661FC
	cmp r1, #1
	beq _02166208
	cmp r1, #2
	beq _02166214
	b _0216625C
_021661FC:
	mov r1, #3
	bl Boss3__SetPaletteAnim
	b _0216625C
_02166208:
	mov r1, #3
	bl Boss3__SetPaletteAnim
	b _0216625C
_02166214:
	mov r1, #5
	bl Boss3__SetPaletteAnim
	mov r2, #0
	mov r0, #0xa6
	sub r1, r0, #0xa7
	str r2, [sp]
	str r0, [sp, #4]
	ldr r0, [r4, #0xa3c]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
	ldr r0, [r4, #0x48]
	ldr r1, [r4, #0x44]
	ldr r3, [r4, #0x4c]
	rsb r2, r0, #0
	mov r0, #0
	bl BossFX__CreateKrackenAngry
_0216625C:
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	add r0, r0, #0xc00
	mov r3, #0x1f
	bl BossHelpers__SetAnimation
	ldr r0, =Boss3__PaletteState_AwaitAnger
	str r0, [r4, #0xa48]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// ends when the flash and the body's animation are over
NONMATCH_FUNC void Boss3__PaletteState_AwaitAnger(Boss3 *work)
{
#ifdef NON_MATCHING
BOOL flashDone = FALSE;
BOOL animDone  = FALSE;

if (work->aniPalette[1].userFlags & ANIMATORBPA_FLAG_DID_LOOP)
{
    Boss3__SetBodyPalette(work, work->stage->angerLevel);
    flashDone = TRUE;
}

if (work->aniBody.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
{
    BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 0, NULL, TRUE);
    animDone = TRUE;
}

if (flashDone && animDone)
    work->statePalette = NULL;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r6, r0
	add r1, r6, #0xb00
	ldrh r1, [r1, #0xec]
	mov r4, #0
	mov r5, r4
	tst r1, #0x8000
	beq _021662C8
	ldr r1, [r6, #0xa3c]
	add r1, r1, #0x300
	ldrh r1, [r1, #0xbc]
	bl Boss3__SetBodyPalette
	mov r4, #1
_021662C8:
	add r0, r6, #0xe00
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	beq _02166300
	mov r1, #0
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	add r0, r6, #0x1cc
	ldr r2, [r6, #0xa30]
	mov r3, r1
	add r0, r0, #0xc00
	bl BossHelpers__SetAnimation
	mov r5, #1
_02166300:
	cmp r4, #0
	cmpne r5, #0
	movne r0, #0
	strne r0, [r6, #0xa48]
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}

// clang-format on
#endif
}

// spits a drop of ink at the camera of the lower screen
NONMATCH_FUNC void Boss3__SpitInkAtCamera(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3Stage *stage = work->stage;

Camera3D *config = BossArena__GetCameraConfig2(BossArena__GetCamera(2));

stage->splatInk    = SpawnStageObject(MAPOBJECT_304, 0, 0, Boss3SplatInk);
Boss3SplatInk *ink = stage->splatInk;
ink->stage         = stage;

ink->gameWork.objWork.position   = *(VecFx32 *)work->mtxMouth.m[3];
ink->gameWork.objWork.position.y = -ink->gameWork.objWork.position.y;
ink->cameraTarget                   = config->view.camPos;
ink->cameraTarget.y                 = -ink->cameraTarget.y;

VecFx32 velocity;
VEC_Subtract(&ink->cameraTarget, &ink->gameWork.objWork.position, &velocity);
velocity.x >>= 4;
velocity.y >>= 4;
velocity.z >>= 4;
ink->gameWork.objWork.velocity = velocity;

ink->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
ink->gameWork.objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #0x20
	mov r6, r0
	ldr r5, [r6, #0xa3c]
	mov r0, #2
	bl BossArena__GetCamera
	bl BossArena__GetCameraConfig2
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r1, [sp, #8]
	str r1, [sp, #0xc]
	mov r4, r0
	mov r2, r1
	mov r3, r1
	str r1, [sp, #0x10]
	mov r0, #0x130
	bl GameObject__SpawnObject
	add ip, r4, #0x20
	mov r4, r0
	str r0, [r5, #0x390]
	add r1, r6, #0xb60
	str r5, [r4, #0x374]
	add lr, r4, #0x44
	ldmia r1, {r0, r1, r2}
	stmia lr, {r0, r1, r2}
	ldr r1, [r4, #0x48]
	add r0, r4, #4
	rsb r1, r1, #0
	str r1, [r4, #0x48]
	add r3, r0, #0x400
	ldmia ip, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r3
	ldr r3, [r4, #0x408]
	mov r1, lr
	rsb r3, r3, #0
	add r2, sp, #0x14
	str r3, [r4, #0x408]
	bl VEC_Subtract
	ldr r1, [sp, #0x14]
	ldr r0, [sp, #0x18]
	mov r1, r1, asr #4
	str r1, [sp, #0x14]
	ldr r1, [sp, #0x1c]
	mov r0, r0, asr #4
	mov r1, r1, asr #4
	str r0, [sp, #0x18]
	add r0, sp, #0x14
	str r1, [sp, #0x1c]
	add r3, r4, #0x98
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r4, #0x1c]
	bic r0, r0, #0x80
	str r0, [r4, #0x1c]
	ldr r0, [r4, #0x18]
	orr r0, r0, #2
	str r0, [r4, #0x18]
	add sp, sp, #0x20
	ldmia sp!, {r4, r5, r6, pc}

// clang-format on
#endif
}

// splashes ink over the screen
NONMATCH_FUNC void Boss3__SplashScreenInk(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3Stage *stage = work->stage;

stage->splatScreenInk           = SpawnStageObject(MAPOBJECT_307, 0, 0, Boss3ScreenSplatInk);
stage->splatScreenInk->stage    = stage;
stage->splatScreenInk->stateInk = Boss3ScreenSplatInk__InkState_Init;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x14
	ldr r4, [r0, #0xa3c]
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r1, [sp, #8]
	str r1, [sp, #0xc]
	ldr r0, =0x00000133
	mov r2, r1
	mov r3, r1
	str r1, [sp, #0x10]
	bl GameObject__SpawnObject
	str r0, [r4, #0x394]
	ldr r1, =Boss3ScreenSplatInk__InkState_Init
	str r4, [r0, #0x374]
	str r1, [r0, #0x378]
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, pc}

// clang-format on
#endif
}

// the defeat starts, in the way that fits the water
NONMATCH_FUNC void Boss3__BossState_InitDefeat(Boss3 *work)
{
#ifdef NON_MATCHING
if (work->isFlooded == 0)
    work->stateBoss = Boss3__BossState_DryDefeatPalette;
else if (work->isFlooded == 1)
    work->stateBoss = Boss3__BossState_InitFloodedDefeat;
#else
    // clang-format off
	ldr r1, [r0, #0xa50]
	cmp r1, #0
	ldreq r1, =Boss3__BossState_DryDefeatPalette
	streq r1, [r0, #0xa40]
	bxeq lr
	cmp r1, #1
	ldreq r1, =Boss3__BossState_InitFloodedDefeat
	streq r1, [r0, #0xa40]
	bx lr

// clang-format on
#endif
}

// the defeat in the dry arena: the palette calms down
NONMATCH_FUNC void Boss3__BossState_DryDefeatPalette(Boss3 *work)
{
#ifdef NON_MATCHING
work->stateBoss = Boss3__BossState_DryDefeatCry;
work->stage->dryHits = 0;
Boss3__SetAngerLevel(work, Boss3Stage__GetAngerLevel(work->stage));
work->timer = 120;
SetHUDActiveScreen(1);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =Boss3__BossState_DryDefeatCry
	mov r4, r0
	str r1, [r4, #0xa40]
	ldr r0, [r4, #0xa3c]
	mov r1, #0
	add r0, r0, #0x300
	strh r1, [r0, #0xba]
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__GetAngerLevel
	mov r1, r0
	mov r0, r4
	bl Boss3__SetAngerLevel
	add r1, r4, #0xa00
	mov r2, #0x78
	mov r0, #1
	strh r2, [r1, #0xe6]
	bl SetHUDActiveScreen
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// after the wait, the death cry
NONMATCH_FUNC void Boss3__BossState_DryDefeatCry(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);
Boss3Stage__SetCameras_Flooding(work->stage);

if (work->timer != 0)
    work->timer--;

if (work->timer != 0)
    return;

Boss3Stage__SetCameras_FloodingFast(work->stage);
work->stateBoss = Boss3__BossState_InitDeathSpit;
Boss3Stage__SetArmActions(work->stage, 0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetCameras_Flooding
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r0, [r0, #0xe6]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetCameras_FloodingFast
	ldr r0, =Boss3__BossState_InitDeathSpit
	mov r1, #0
	str r0, [r4, #0xa40]
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetArmActions
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the defeat in the flooded arena: the ink cloud goes
NONMATCH_FUNC void Boss3__BossState_InitFloodedDefeat(Boss3 *work)
{
#ifdef NON_MATCHING
if (work->stage->dimInk != NULL)
{
    work->stage->dimInk->stateInk = Boss3DimInk__InkState_InitClear;
    work->stage->dimInk->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
}

SetHUDActiveScreen(1);
work->stateBoss = Boss3__BossState_DefeatLowerWater;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0xa3c]
	ldr r1, [r0, #0x388]
	cmp r1, #0
	beq _02166570
	ldr r0, =Boss3DimInk__InkState_InitClear
	str r0, [r1, #0x378]
	ldr r0, [r4, #0xa3c]
	ldr r1, [r0, #0x388]
	ldr r0, [r1, #0x20]
	orr r0, r0, #0x20
	str r0, [r1, #0x20]
_02166570:
	mov r0, #1
	bl SetHUDActiveScreen
	ldr r0, =Boss3__BossState_DefeatLowerWater
	str r0, [r4, #0xa40]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the water goes down
NONMATCH_FUNC void Boss3__BossState_DefeatLowerWater(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3Stage *stage = work->stage;

Boss3__TurnToPlayer(work, 0xF0);
Boss3Stage__SetCameras_Draining(work->stage);

if (Boss3Stage__MoveWater(stage, stage->waterHigh, stage->waterLow))
    work->stateBoss = Boss3__BossState_DefeatLowerHeadArms;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	mov r1, #0xf0
	ldr r4, [r5, #0xa3c]
	bl Boss3__TurnToPlayer
	ldr r0, [r5, #0xa3c]
	bl Boss3Stage__SetCameras_Draining
	ldr r1, [r4, #0x3d8]
	ldr r2, [r4, #0x3d4]
	mov r0, r4
	bl Boss3Stage__MoveWater
	cmp r0, #0
	ldrne r0, =Boss3__BossState_DefeatLowerHeadArms
	strne r0, [r5, #0xa40]
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// the two sides of the head put their arms down
NONMATCH_FUNC void Boss3__BossState_DefeatLowerHeadArms(Boss3 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArmHit[0], B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 40, NULL, FALSE);
BossHelpers__SetAnimation(&work->aniArmHit[1], B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 40, NULL, FALSE);
work->armsSwept = FALSE;
work->stateBoss = Boss3__BossState_DefeatAwaitArmsDown;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	ldr r2, [r4, #0xa30]
	add r0, r4, #0xf10
	mov r3, #0x28
	bl BossHelpers__SetAnimation
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0x54
	ldr r2, [r4, #0xa30]
	add r0, r0, #0x1000
	mov r3, #0x28
	bl BossHelpers__SetAnimation
	mov r1, #0
	ldr r0, =Boss3__BossState_DefeatAwaitArmsDown
	str r1, [r4, #0xae8]
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// following the player until the arms are down
NONMATCH_FUNC void Boss3__BossState_DefeatAwaitArmsDown(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);
Boss3Stage__SetCameras_Draining(work->stage);

u16 angle           = BossHelpers__Arena__GetAngle(gPlayer->objWork.position.x, BOSS3_STAGE_START, BOSS3_STAGE_END);
work->playerPosStep = BossHelpers__Math__Func_2039360(work->playerPos, angle, work->playerPosStep, 11, 22, 0x222, 0x222);
work->playerPos += work->playerPosStep;

if ((work->aniArmHit[0].animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

work->parts[0].objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
work->parts[1].objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
work->stage->dryHits = 0;
Boss3__SetAngerLevel(work, Boss3Stage__GetAngerLevel(work->stage));
work->stateBoss = Boss3__BossState_FloodedDefeatCry;
work->timer     = 120;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetCameras_Draining
	ldr r0, =gPlayer
	ldr r2, =0x006BAA99
	ldr r0, [r0, #0]
	mov r1, #0x40000
	ldr r0, [r0, #0x44]
	bl BossHelpers__Arena__GetAngle
	mov r1, #0x16
	str r1, [sp]
	add r1, r1, #0x20c
	str r1, [sp, #4]
	str r1, [sp, #8]
	add r2, r4, #0xa00
	mov r1, r0
	ldrh r0, [r2, #0xd6]
	ldrsh r2, [r2, #0xd8]
	mov r3, #0xb
	bl BossHelpers__Math__Func_2039360
	add r1, r4, #0xa00
	strh r0, [r1, #0xd8]
	ldrh r3, [r1, #0xd6]
	ldrsh r2, [r1, #0xd8]
	add r0, r4, #0x1000
	add r2, r3, r2
	strh r2, [r1, #0xd6]
	ldrh r0, [r0, #0x1c]
	tst r0, #0x8000
	addeq sp, sp, #0xc
	ldmeqia sp!, {r3, r4, pc}
	ldr r0, [r4, #0x384]
	mov r1, #0
	orr r0, r0, #0x20
	str r0, [r4, #0x384]
	ldr r0, [r4, #0x6e8]
	orr r0, r0, #0x20
	str r0, [r4, #0x6e8]
	ldr r0, [r4, #0xa3c]
	add r0, r0, #0x300
	strh r1, [r0, #0xba]
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__GetAngerLevel
	mov r1, r0
	mov r0, r4
	bl Boss3__SetAngerLevel
	ldr r1, =Boss3__BossState_FloodedDefeatCry
	add r0, r4, #0xa00
	str r1, [r4, #0xa40]
	mov r1, #0x78
	strh r1, [r0, #0xe6]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}

// clang-format on
#endif
}

// after the wait, the death cry
NONMATCH_FUNC void Boss3__BossState_FloodedDefeatCry(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);
Boss3Stage__SetCameras_Draining(work->stage);

if (work->timer != 0)
    work->timer--;

if (work->timer != 0)
    return;

Boss3Stage__SetCameras_FloodingFast(work->stage);
work->stateBoss = Boss3__BossState_InitDeathSpit;
Boss3Stage__SetArmActions(work->stage, 0);
work->isFlooded = FALSE;
work->inkUsed   = FALSE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetCameras_Draining
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r0, [r0, #0xe6]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetCameras_FloodingFast
	ldr r0, =Boss3__BossState_InitDeathSpit
	mov r1, #0
	str r0, [r4, #0xa40]
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetArmActions
	mov r0, #0
	str r0, [r4, #0xa50]
	str r0, [r4, #0xaec]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the death: opens the mouth
NONMATCH_FUNC void Boss3__BossState_InitDeathSpit(Boss3 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 34, NULL, FALSE);
work->stateBoss = Boss3__BossState_AwaitDeathMouthOpen;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	add r0, r0, #0xc00
	mov r3, #0x22
	bl BossHelpers__SetAnimation
	ldr r0, =Boss3__BossState_AwaitDeathMouthOpen
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits for the mouth to open
NONMATCH_FUNC void Boss3__BossState_AwaitDeathMouthOpen(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->aniBody.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
    work->stateBoss = Boss3__BossState_HoldDeathMouth;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	add r0, r4, #0xe00
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	ldrne r0, =Boss3__BossState_HoldDeathMouth
	strne r0, [r4, #0xa40]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// holds the open mouth
NONMATCH_FUNC void Boss3__BossState_HoldDeathMouth(Boss3 *work)
{
#ifdef NON_MATCHING
work->timer = 5;
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 35, NULL, TRUE);
work->stateBoss = Boss3__BossState_DeathSpitDelay;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r0, r4, #0xa00
	mov r1, #5
	strh r1, [r0, #0xe6]
	mov r1, #0
	add r0, r4, #0x1cc
	str r1, [sp]
	mov r2, #1
	str r2, [sp, #4]
	ldr r2, [r4, #0xa30]
	add r0, r0, #0xc00
	mov r3, #0x23
	bl BossHelpers__SetAnimation
	ldr r0, =Boss3__BossState_DeathSpitDelay
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits
NONMATCH_FUNC void Boss3__BossState_DeathSpitDelay(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->timer != 0)
    work->timer--;

if (work->timer == 0)
    work->stateBoss = Boss3__BossState_StartDeathSpit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r0, [r0, #0xe6]
	cmp r0, #0
	ldreq r0, =Boss3__BossState_StartDeathSpit
	streq r0, [r4, #0xa40]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// starts the last spit
NONMATCH_FUNC void Boss3__BossState_StartDeathSpit(Boss3 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 36, NULL, FALSE);
work->stateBoss = Boss3__BossState_DeathSpit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	add r0, r0, #0xc00
	mov r3, #0x24
	bl BossHelpers__SetAnimation
	ldr r0, =Boss3__BossState_DeathSpit
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// spits ink at the camera, and when it arrives covers the screen with it
NONMATCH_FUNC void Boss3__BossState_DeathSpit(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->aniBody.currentAnimObj[B3D_ANIM_JOINT_ANIM]->frame == FLOAT_TO_FX32(1.0))
{
    Boss3__SpitInkAtCamera(work);
    PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_SUMI);
}

Boss3SplatInk *ink = work->stage->splatInk;
if (ink == NULL)
    return;

if (ink->gameWork.objWork.position.y > ink->cameraTarget.y)
    return;

ink->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
work->stage->splatInk = NULL;
Boss3__SplashScreenInk(work);
PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_SUMI + 1);
work->stateBoss = Boss3__BossState_AwaitDeathMouthClosed;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	ldr r0, [r4, #0xeb0]
	ldr r0, [r0, #0]
	cmp r0, #0x1000
	bne _02166918
	mov r0, r4
	bl Boss3__SpitInkAtCamera
	mov r2, #0
	mov r0, #0xa4
	sub r1, r0, #0xa5
	str r2, [sp]
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_02166918:
	ldr r0, [r4, #0xa3c]
	ldr r2, [r0, #0x390]
	cmp r2, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	ldr r1, [r2, #0x48]
	ldr r0, [r2, #0x408]
	cmp r1, r0
	addgt sp, sp, #8
	ldmgtia sp!, {r4, pc}
	ldr r1, [r2, #0x18]
	mov r0, r4
	orr r1, r1, #8
	str r1, [r2, #0x18]
	ldr r1, [r4, #0xa3c]
	mov r2, #0
	str r2, [r1, #0x390]
	bl Boss3__SplashScreenInk
	mov r2, #0
	mov r0, #0xa5
	sub r1, r0, #0xa6
	str r2, [sp]
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, =Boss3__BossState_AwaitDeathMouthClosed
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits for the mouth to close
NONMATCH_FUNC void Boss3__BossState_AwaitDeathMouthClosed(Boss3 *work)
{
#ifdef NON_MATCHING
if (work->aniBody.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
    work->stateBoss = Boss3__BossState_CloseDeathMouth;
#else
    // clang-format off
	add r1, r0, #0xe00
	ldrh r1, [r1, #0xd8]
	tst r1, #0x8000
	ldrne r1, =Boss3__BossState_CloseDeathMouth
	strne r1, [r0, #0xa40]
	bx lr

// clang-format on
#endif
}

// closes the mouth
NONMATCH_FUNC void Boss3__BossState_CloseDeathMouth(Boss3 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 37, NULL, FALSE);
work->stateBoss = Boss3__BossState_EndDeathSpit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	add r0, r0, #0xc00
	mov r3, #0x25
	bl BossHelpers__SetAnimation
	ldr r0, =Boss3__BossState_EndDeathSpit
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// back to the idle pose
NONMATCH_FUNC void Boss3__BossState_EndDeathSpit(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if ((work->aniBody.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 0, NULL, TRUE);
work->stateBoss = Boss3__BossState_StartLastAttack;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	add r0, r4, #0xe00
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r1, #0
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	add r0, r4, #0x1cc
	ldr r2, [r4, #0xa30]
	mov r3, r1
	add r0, r0, #0xc00
	bl BossHelpers__SetAnimation
	ldr r0, =Boss3__BossState_StartLastAttack
	str r0, [r4, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// starts the count for the arms' last attack
NONMATCH_FUNC void Boss3__BossState_StartLastAttack(Boss3 *work)
{
#ifdef NON_MATCHING
work->timer     = 0;
work->stateBoss = Boss3__BossState_SendLastArms;
#else
    // clang-format off
	add r1, r0, #0xa00
	mov r3, #0
	ldr r2, =Boss3__BossState_SendLastArms
	strh r3, [r1, #0xe6]
	str r2, [r0, #0xa40]
	bx lr

// clang-format on
#endif
}

// sends the four arms to the four quarters of the ring, turned at random
NONMATCH_FUNC void Boss3__BossState_SendLastArms(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->timer != 0)
    work->timer--;

if (work->timer != 0)
    return;

u16 turn = mtMathRandRepeat(4) << 14;
for (s32 i = 0; i < 4; i++)
{
    work->stage->arms[i]->angle = (u16)(i * 0x4000) + turn;
    Boss3Stage__SetArmActions(work->stage, 21);
}

work->stateBoss = Boss3__BossState_AwaitLastArmsOut;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r6, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	add r0, r6, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r6, #0xa00
	ldrh r0, [r0, #0xe6]
	cmp r0, #0
	ldmneia sp!, {r4, r5, r6, r7, r8, pc}
	ldr r2, =_mt_math_rand
	mov r4, #0
	ldr r3, [r2, #0]
	ldr r0, =0x00196225
	ldr r1, =0x3C6EF35F
	mov r5, r4
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #3
	str r1, [r2]
	mov r7, r0, lsl #0x1e
	mov r8, #0x15
_02166ADC:
	ldr r1, [r6, #0xa3c]
	mov r0, r5, lsl #0x10
	add r1, r1, r4, lsl #2
	ldr r1, [r1, #0x398]
	mov r0, r0, lsr #0x10
	add r2, r0, r7, lsr #16
	add r0, r1, #0x400
	strh r2, [r0, #0x44]
	ldr r0, [r6, #0xa3c]
	mov r1, r8
	bl Boss3Stage__SetArmActions
	add r4, r4, #1
	cmp r4, #4
	add r5, r5, #0x4000
	blt _02166ADC
	ldr r0, =Boss3__BossState_AwaitLastArmsOut
	str r0, [r6, #0xa40]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}

// clang-format on
#endif
}

// waits for the arms to be out
NONMATCH_FUNC void Boss3__BossState_AwaitLastArmsOut(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

for (s32 i = 0; i < 4; i++)
{
    s32 state = work->stage->arms[i]->actionState;
        if (state != 22 && state != 0 && state != 15)
        return;
}

work->timer     = 600;
work->stateBoss = Boss3__BossState_WipeScreenInk;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0xf0
	mov r4, r0
	bl Boss3__TurnToPlayer
	ldr r2, [r4, #0xa3c]
	mov r1, #0
_02166B4C:
	add r0, r2, r1, lsl #2
	ldr r0, [r0, #0x398]
	ldr r0, [r0, #0x37c]
	cmp r0, #0x16
	cmpne r0, #0
	cmpne r0, #0xf
	ldmneia sp!, {r4, pc}
	add r1, r1, #1
	cmp r1, #4
	blt _02166B4C
	add r0, r4, #0xa00
	mov r2, #0x258
	ldr r1, =Boss3__BossState_WipeScreenInk
	strh r2, [r0, #0xe6]
	str r1, [r4, #0xa40]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// after the wait, takes the ink off the screen
NONMATCH_FUNC void Boss3__BossState_WipeScreenInk(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

if (work->timer != 0)
    work->timer--;

if (work->timer != 0)
    return;

work->stateBoss = Boss3__BossState_RetractLastArms;

work->stage->splatScreenInk->stateInk = Boss3ScreenSplatInk__InkState_InitFade;
work->stage->splatScreenInk           = NULL;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0xf0
	bl Boss3__TurnToPlayer
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r0, [r0, #0xe6]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	ldr r0, =Boss3__BossState_RetractLastArms
	ldr r2, =Boss3ScreenSplatInk__InkState_InitFade
	str r0, [r4, #0xa40]
	ldr r0, [r4, #0xa3c]
	mov r1, #0
	ldr r0, [r0, #0x394]
	str r2, [r0, #0x378]
	ldr r0, [r4, #0xa3c]
	str r1, [r0, #0x394]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// draws the arms back
NONMATCH_FUNC void Boss3__BossState_RetractLastArms(Boss3 *work)
{
#ifdef NON_MATCHING
for (s32 i = 0; i < 4; i++)
{
    Boss3Arm *arm = work->stage->arms[i];
    if (arm->actionState == 22)
        arm->stateArm = Boss3Arm__ArmState_StartLastSink;
}

work->stateBoss = Boss3__BossState_AwaitLastArmsBack;
#else
    // clang-format off
	ldr r1, =Boss3Arm__ArmState_StartLastSink
	mov ip, #0
_02166BFC:
	ldr r2, [r0, #0xa3c]
	add r2, r2, ip, lsl #2
	ldr r3, [r2, #0x398]
	add ip, ip, #1
	ldr r2, [r3, #0x37c]
	cmp r2, #0x16
	streq r1, [r3, #0x378]
	cmp ip, #4
	blt _02166BFC
	ldr r1, =Boss3__BossState_AwaitLastArmsBack
	str r1, [r0, #0xa40]
	bx lr

// clang-format on
#endif
}

// waits for the arms to be back
NONMATCH_FUNC void Boss3__BossState_AwaitLastArmsBack(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3__TurnToPlayer(work, 0xF0);

for (s32 i = 0; i < 4; i++)
{
    s32 state = work->stage->arms[i]->actionState;
        if (state != 0 && state != 15)
        return;
}

work->flags &= ~2;
work->flags &= ~0x10;
work->stateBoss = Boss3__BossState_StartLastChance;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0xf0
	mov r4, r0
	bl Boss3__TurnToPlayer
	ldr r2, [r4, #0xa3c]
	mov r1, #0
_02166C4C:
	add r0, r2, r1, lsl #2
	ldr r0, [r0, #0x398]
	ldr r0, [r0, #0x37c]
	cmp r0, #0
	cmpne r0, #0xf
	ldmneia sp!, {r4, pc}
	add r1, r1, #1
	cmp r1, #4
	blt _02166C4C
	add r0, r4, #0xa00
	ldrh r2, [r0, #0xda]
	ldr r1, =Boss3__BossState_StartLastChance
	bic r2, r2, #2
	strh r2, [r0, #0xda]
	ldrh r2, [r0, #0xda]
	bic r2, r2, #0x10
	strh r2, [r0, #0xda]
	str r1, [r4, #0xa40]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the fight is not over yet: waits with the HUD back
NONMATCH_FUNC void Boss3__BossState_StartLastChance(Boss3 *work)
{
#ifdef NON_MATCHING
work->stateBoss = Boss3__BossState_LastChance;
work->timer     = 120;
SetHUDActiveScreen(0);
#else
    // clang-format off
	ldr r2, =Boss3__BossState_LastChance
	ldr ip, =SetHUDActiveScreen
	str r2, [r0, #0xa40]
	add r1, r0, #0xa00
	mov r2, #0x78
	mov r0, #0
	strh r2, [r1, #0xe6]
	bx ip

// clang-format on
#endif
}

// after the wait, the fight goes on with a last bit of health
NONMATCH_FUNC void Boss3__BossState_LastChance(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3Stage__SetCameras_AnglePanSlow(work->stage);

if (work->timer != 0)
    work->timer--;

if (work->timer != 0)
    return;

Boss3Stage__SetCameras_Normal(work->stage);
work->stage->dryHits = 0;
Boss3__SetAngerLevel(work, Boss3Stage__GetAngerLevel(work->stage));
work->stage->health = 0xCC;
UpdateBossHealthHUD((s16)work->stage->health);
Boss3__Action_DecideNextAction(work, 0);
Boss3Stage__SetArmActions(work->stage, 0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetCameras_AnglePanSlow
	add r0, r4, #0xa00
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe6]
	add r0, r4, #0xa00
	ldrh r0, [r0, #0xe6]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetCameras_Normal
	ldr r0, [r4, #0xa3c]
	mov r1, #0
	add r0, r0, #0x300
	strh r1, [r0, #0xba]
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__GetAngerLevel
	mov r1, r0
	mov r0, r4
	bl Boss3__SetAngerLevel
	ldr r0, [r4, #0xa3c]
	mov r1, #0xcc
	add r0, r0, #0x300
	strh r1, [r0, #0xb8]
	ldr r0, [r4, #0xa3c]
	add r0, r0, #0x300
	ldrsh r0, [r0, #0xb8]
	bl UpdateBossHealthHUD
	mov r0, r4
	mov r1, #0
	bl Boss3__Action_DecideNextAction
	ldr r0, [r4, #0xa3c]
	mov r1, #0
	bl Boss3Stage__SetArmActions
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the finishing hit: freezes the player and the stage and starts the explosions
NONMATCH_FUNC void Boss3__BossState_FinishingHit(Boss3 *work)
{
#ifdef NON_MATCHING
MIi_CpuClear16(0, &work->attackData, 10);

for (s32 i = 0; i < 4; i++)
{
    work->stage->arms[i]->worldColliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->stage->arms[i]->worldColliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->stage->arms[i]->worldColliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
}

playerGameStatus.flags &= ~PLAYERGAMESTATUS_FLAG_FREEZE_TIME;
StopStageBGM();
Player__Action_Blank(gPlayer);
Player__ChangeAction(gPlayer, PLAYER_ACTION_HOMING_ATTACK);
gPlayer->blinkTimer = 0;
BossHelpers__Player__LockControl(gPlayer);
work->aniBody.speedMultiplier = 0;
EnableObjectManagerFlag2();

work->gameWork.objWork.flag |= 0x20;
work->stage->gameWork.objWork.flag |= 0x20;
work->stage->splatScreenInk->gameWork.objWork.flag |= 0x20;

BossFX__CreateKrackenExplode2(0, gPlayer->aniPlayerModel.ani.work.translation.x, gPlayer->aniPlayerModel.ani.work.translation.y, gPlayer->aniPlayerModel.ani.work.translation.z);
PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TODOME_HIT);

work->stage->splatScreenInk->stateInk = Boss3ScreenSplatInk__InkState_InitFade;
work->stage->splatScreenInk           = NULL;

work->attackData.half[4] = 0;
work->stateBoss         = Boss3__BossState_StartDeathFade;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r5, r0
	add r4, r5, #0xaf0
	mov r1, r4
	mov r0, #0
	mov r2, #0xa
	bl MIi_CpuClear16
	mov r0, #0
_02166D84:
	ldr r1, [r5, #0xa3c]
	add r1, r1, r0, lsl #2
	ldr r2, [r1, #0x398]
	ldr r1, [r2, #0x39c]
	bic r1, r1, #4
	str r1, [r2, #0x39c]
	ldr r1, [r5, #0xa3c]
	add r1, r1, r0, lsl #2
	ldr r2, [r1, #0x398]
	ldr r1, [r2, #0x3dc]
	bic r1, r1, #4
	str r1, [r2, #0x3dc]
	ldr r1, [r5, #0xa3c]
	add r1, r1, r0, lsl #2
	ldr r2, [r1, #0x398]
	add r0, r0, #1
	ldr r1, [r2, #0x41c]
	cmp r0, #4
	bic r1, r1, #4
	str r1, [r2, #0x41c]
	blt _02166D84
	ldr r0, =playerGameStatus
	ldr r1, [r0, #0]
	bic r1, r1, #1
	str r1, [r0]
	bl StopStageBGM
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl Player__Action_Blank
	ldr r0, =gPlayer
	mov r1, #0x12
	ldr r0, [r0, #0]
	bl Player__ChangeAction
	mov r2, #0
	ldr r1, =gPlayer
	ldr r0, [r1, #0]
	add r0, r0, #0x600
	strh r2, [r0, #0x82]
	ldr r0, [r1, #0]
	bl BossHelpers__Player__LockControl
	mov r0, #0
	str r0, [r5, #0xee4]
	bl EnableObjectManagerFlag2
	ldr r0, [r5, #0x18]
	ldr r1, =gPlayer
	orr r0, r0, #0x20
	str r0, [r5, #0x18]
	ldr r3, [r5, #0xa3c]
	mov r0, #0
	ldr r2, [r3, #0x18]
	orr r2, r2, #0x20
	str r2, [r3, #0x18]
	ldr r2, [r5, #0xa3c]
	ldr r3, [r2, #0x394]
	ldr r2, [r3, #0x18]
	orr r2, r2, #0x20
	str r2, [r3, #0x18]
	ldr r3, [r1, #0]
	ldr r1, [r3, #0x1b0]
	ldr r2, [r3, #0x1b4]
	ldr r3, [r3, #0x1b8]
	bl BossFX__CreateKrackenExplode2
	mov r0, #0
	str r0, [sp]
	mov r1, #0xce
	str r1, [sp, #4]
	sub r1, r1, #0xcf
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r3, =Boss3ScreenSplatInk__InkState_InitFade
	ldr r0, [r5, #0xa3c]
	mov r2, #0
	ldr r1, [r0, #0x394]
	ldr r0, =Boss3__BossState_StartDeathFade
	str r3, [r1, #0x378]
	ldr r1, [r5, #0xa3c]
	str r2, [r1, #0x394]
	strh r2, [r4, #8]
	str r0, [r5, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// holds the picture, then starts the light's fade
NONMATCH_FUNC void Boss3__BossState_StartDeathFade(Boss3 *work)
{
#ifdef NON_MATCHING
if (++work->attackData.half[4] != 90)
    return;

Boss3Stage__SetCameras_Death(work->stage);
work->stateBoss = Boss3__BossState_PrepareDarkening;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0xaf0
	ldrh r0, [r1, #8]
	add r0, r0, #1
	strh r0, [r1, #8]
	ldrh r0, [r1, #8]
	cmp r0, #0x5a
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0xa3c]
	bl Boss3Stage__SetCameras_Death
	ldr r0, =Boss3__BossState_PrepareDarkening
	str r0, [r4, #0xa40]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// prepares the darkening of the whole screen
NONMATCH_FUNC void Boss3__BossState_PrepareDarkening(Boss3 *work)
{
#ifdef NON_MATCHING
RenderCoreGFXControl *control = &GetSwapBuffer3DWork()->gfxControl[0];

MIi_CpuClear16(0, &control->blendManager, 6);
control->blendManager.blendControl.effect     = BLENDTYPE_FADEOUT;
control->blendManager.blendControl.plane1_BG0 = TRUE;
control->blendManager.blendControl.value |= 0x1E;

work->attackData.half[4] = 0;
work->stateBoss         = Boss3__BossState_Explode;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl GetSwapBuffer3DWork
	mov r4, r0
	add r1, r4, #0x20
	mov r0, #0
	mov r2, #6
	bl MIi_CpuClear16
	ldrh r1, [r4, #0x20]
	add r0, r5, #0xa00
	mov r2, #0
	bic r1, r1, #0xc0
	orr r1, r1, #0xc0
	strh r1, [r4, #0x20]
	ldrh r3, [r4, #0x20]
	ldr r1, =Boss3__BossState_Explode
	bic r3, r3, #1
	orr r3, r3, #1
	strh r3, [r4, #0x20]
	ldrh r3, [r4, #0x20]
	orr r3, r3, #0x1e
	strh r3, [r4, #0x20]
	strh r2, [r0, #0xf8]
	str r1, [r5, #0xa40]
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// the three explosions, while the light and the picture darken
NONMATCH_FUNC void Boss3__BossState_Explode(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3Stage *stage   = work->stage;
SwapBuffer3D *buffer = GetSwapBuffer3DWork();

if (stage->bossLights1.brightness != -16)
{
    if (++work->attackData.half[1] > 1)
    {
        work->attackData.half[1] = 0;
        stage->bossLights1.brightness--;
    }
}

if (buffer->gfxControl[0].blendManager.coefficient.value < 16)
{
    if (++work->attackData.half[0] > 2)
    {
        work->attackData.half[0] = 0;
        buffer->gfxControl[0].blendManager.coefficient.value++;
    }
}

for (s32 i = 0; i < 3; i++)
{
    if (work->attackData.half[4] == BossArena__explosionFXSpawnTime[i])
    {
        Boss3Arm *arm = work->stage->arms[0];
        BossFX__CreateKrackenExplode0(0, arm->mtxHand.m[3][0], arm->mtxHand.m[3][1], arm->mtxHand.m[3][2]);
        PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TODOME_EFFECT);
        CreateDrawFadeTask(0x203, 0x2000);
        ShakeScreenCycle(0x3000, 0x3000, 0x600);
    }
}

if (work->attackData.half[4]++ > 210)
    work->stateBoss = Boss3__BossState_FinalExplosion;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #8
	mov r10, r0
	ldr r4, [r10, #0xa3c]
	add r8, r10, #0xaf0
	bl GetSwapBuffer3DWork
	add r1, r4, #0x400
	ldrsh r3, [r1, #0x54]
	mvn r2, #0xf
	cmp r3, r2
	beq _02166FD8
	ldrh r2, [r8, #2]
	add r2, r2, #1
	strh r2, [r8, #2]
	ldrh r2, [r8, #2]
	cmp r2, #1
	bls _02166FD8
	mov r2, #0
	strh r2, [r8, #2]
	ldrsh r2, [r1, #0x54]
	sub r2, r2, #1
	strh r2, [r1, #0x54]
_02166FD8:
	ldrh r1, [r0, #0x24]
	cmp r1, #0x10
	bhs _02167010
	ldrh r1, [r8, #0]
	add r1, r1, #1
	strh r1, [r8]
	ldrh r1, [r8, #0]
	cmp r1, #2
	bls _02167010
	mov r1, #0
	strh r1, [r8]
	ldrh r1, [r0, #0x24]
	add r1, r1, #1
	strh r1, [r0, #0x24]
_02167010:
	mov r9, #0
	ldr r7, =BossArena__explosionFXSpawnTime
	mov r11, r9
	mov r6, r9
	mov r5, #0xcd
	mvn r4, #0
_02167028:
	ldrh r1, [r8, #8]
	ldr r0, [r7, r9, lsl #2]
	cmp r1, r0
	bne _02167090
	ldr r1, [r10, #0xa3c]
	mov r0, r11
	ldr r3, [r1, #0x398]
	ldr r1, [r3, #0x4c0]
	ldr r2, [r3, #0x4c4]
	ldr r3, [r3, #0x4c8]
	bl BossFX__CreateKrackenExplode0
	str r6, [sp]
	str r5, [sp, #4]
	ldr r0, [r10, #0xa3c]
	mov r1, r4
	ldr r0, [r0, #0x138]
	mov r2, r4
	mov r3, r4
	bl PlaySfxEx
	add r0, r4, #0x204
	mov r1, #0x2000
	bl CreateDrawFadeTask
	mov r0, #0x3000
	mov r1, r0
	mov r2, #0x600
	bl ShakeScreenCycle
_02167090:
	add r9, r9, #1
	cmp r9, #3
	blt _02167028
	ldrh r1, [r8, #8]
	add r0, r1, #1
	strh r0, [r8, #8]
	cmp r1, #0xd2
	ldrhi r0, =Boss3__BossState_FinalExplosion
	strhi r0, [r10, #0xa40]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}

// the last, larger explosion
NONMATCH_FUNC void Boss3__BossState_FinalExplosion(Boss3 *work)
{
#ifdef NON_MATCHING
Boss3Arm *arm    = work->stage->arms[0];
BossFX3D *effect = BossFX__CreateKrackenExplode1(0, arm->mtxHand.m[3][0], arm->mtxHand.m[3][1], arm->mtxHand.m[3][2]);

effect->objWork.scale.x              = FLOAT_TO_FX32(2.0);
effect->objWork.scale.y              = FLOAT_TO_FX32(2.0);
effect->objWork.scale.z              = FLOAT_TO_FX32(2.0);
effect->aniModel.ani.speedMultiplier = 0x555;

ShakeScreenCycle(0xA000, 0x3000, 0xE3);
PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TODOME_EFFECT - 0xCD + 0x8D);

work->attackData.half[4] = 0;
work->stateBoss         = Boss3__BossState_ShowResults;
work->stateBoss(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r1, [r4, #0xa3c]
	mov r0, #0
	ldr r3, [r1, #0x398]
	ldr r1, [r3, #0x4c0]
	ldr r2, [r3, #0x4c4]
	ldr r3, [r3, #0x4c8]
	bl BossFX__CreateKrackenExplode1
	mov r2, #0x2000
	str r2, [r0, #0x38]
	str r2, [r0, #0x3c]
	str r2, [r0, #0x40]
	ldr r1, =0x00000555
	mov r2, #0xe3
	str r1, [r0, #0x280]
	mov r0, #0xa000
	mov r1, #0x3000
	bl ShakeScreenCycle
	mov r2, #0
	mov r0, #0x8d
	str r2, [sp]
	sub r1, r0, #0x8e
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r1, =Boss3__BossState_ShowResults
	add r0, r4, #0xa00
	mov r2, #0
	strh r2, [r0, #0xf8]
	mov r0, r4
	str r1, [r4, #0xa40]
	blx r1
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// bombs round the mouth while the picture goes white, then the results
NONMATCH_FUNC void Boss3__BossState_ShowResults(Boss3 *work)
{
#ifdef NON_MATCHING
BOOL lightBack = FALSE;
BOOL whiteDone = FALSE;
Boss3Stage *stage    = work->stage;
SwapBuffer3D *buffer = GetSwapBuffer3DWork();

if (++work->attackData.half[2] > 3)
{
    s32 offsetX = FX_Mul(mtMathRand() >> 4, 0xC8000) - 0x64000;
    s32 offsetZ = FX_Mul(mtMathRand() >> 4, 0xC8000) - 0x64000;
    s32 offsetY = FX_Mul(mtMathRand() >> 4, 0x96000) + 0x1E000;

    VecFx32 position = *(VecFx32 *)work->mtxMouth.m[3];
    position.x += offsetX;
    position.y += offsetY;
    position.z += offsetZ;
    BossFX__CreateBomb2(0, position.x, position.y, position.z);

    work->attackData.half[2] = 0;
}

if (stage->bossLights1.brightness != 0)
    stage->bossLights1.brightness++;
else
    lightBack = TRUE;

if (buffer->gfxControl[0].brightness < 16)
{
    if (work->attackData.half[4] > 180)
    {
        if (++work->attackData.half[3] > 3)
        {
            buffer->gfxControl[0].brightness++;
            buffer->gfxControl[1].brightness++;
            work->attackData.half[3] = 0;
        }
    }
}
else
{
    whiteDone = TRUE;
}

work->attackData.half[4]++;

if (lightBack && whiteDone)
    work->stateBoss = Boss3_BossState_ShowResultsScreen;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x18
	mov r7, r0
	ldr r0, [r7, #0xa3c]
	add r4, r7, #0xaf0
	str r0, [sp, #4]
	bl GetSwapBuffer3DWork
	ldrh r1, [r4, #4]
	mov r5, r0
	mov r6, #0
	add r0, r1, #1
	strh r0, [r4, #4]
	ldrh r0, [r4, #4]
	str r6, [sp]
	cmp r0, #3
	bls _021672B8
	ldr r1, =_mt_math_rand
	ldr r2, =0x3C6EF35F
	ldr r3, [r1, #0]
	ldr r1, =0x00196225
	mov r11, #0xc8000
	mla r8, r3, r1, r2
	mla r3, r8, r1, r2
	mla r10, r3, r1, r2
	mov r2, r8, lsr #0x10
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	mov r1, r3, lsr #0x10
	mov r9, r1, lsl #0x10
	mov r2, r2, asr #4
	umull r8, r3, r2, r11
	mov r1, r10, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov ip, r1, asr #4
	adds r8, r8, #0x800
	mov r9, r9, lsr #0x10
	mov lr, r9, asr #4
	mla r3, r2, r6, r3
	mov r1, r2, asr #0x1f
	mla r3, r1, r11, r3
	adc r1, r3, r6
	mov r8, r8, lsr #0xc
	orr r8, r8, r1, lsl #20
	mov r1, ip, asr #0x1f
	add r0, r7, #0xb60
	str r1, [sp, #8]
	ldmia r0, {r0, r1, r2}
	ldr r9, =_mt_math_rand
	mov r3, lr, asr #0x1f
	str r10, [r9]
	add r9, sp, #0xc
	stmia r9, {r0, r1, r2}
	umull r10, r9, lr, r11
	mla r9, lr, r6, r9
	mla r9, r3, r11, r9
	adds r10, r10, #0x800
	adc r3, r9, r6
	mov r9, r10, lsr #0xc
	orr r9, r9, r3, lsl #20
	sub r3, r9, #0x64000
	ldr r2, [sp, #0x14]
	ldr r9, [sp, #8]
	add r3, r2, r3
	mov r2, #0x96000
	umull r11, r10, ip, r2
	mla r10, ip, r6, r10
	mla r10, r9, r2, r10
	adds r9, r11, #0x800
	ldr r0, [sp, #0xc]
	sub r8, r8, #0x64000
	add r1, r0, r8
	adc r2, r10, r6
	mov r9, r9, lsr #0xc
	orr r9, r9, r2, lsl #20
	ldr r8, [sp, #0x10]
	add r2, r9, #0x1e000
	add r2, r8, r2
	mov r0, r6
	str r1, [sp, #0xc]
	str r3, [sp, #0x14]
	str r2, [sp, #0x10]
	bl BossFX__CreateBomb2
	mov r0, r6
	strh r0, [r4, #4]
_021672B8:
	ldr r0, [sp, #4]
	add r0, r0, #0x400
	ldrsh r1, [r0, #0x54]
	cmp r1, #0
	addne r1, r1, #1
	strneh r1, [r0, #0x54]
	ldrsh r0, [r5, #0x58]
	moveq r6, #1
	cmp r0, #0x10
	bge _02167328
	ldrh r0, [r4, #8]
	cmp r0, #0xb4
	bls _02167330
	ldrh r0, [r4, #6]
	add r0, r0, #1
	strh r0, [r4, #6]
	ldrh r0, [r4, #6]
	cmp r0, #3
	bls _02167330
	ldrsh r1, [r5, #0x58]
	mov r0, #0
	add r1, r1, #1
	strh r1, [r5, #0x58]
	ldrsh r1, [r5, #0xb4]
	add r1, r1, #1
	strh r1, [r5, #0xb4]
	strh r0, [r4, #6]
	b _02167330
_02167328:
	mov r0, #1
	str r0, [sp]
_02167330:
	ldrh r0, [r4, #8]
	cmp r6, #0
	add r0, r0, #1
	strh r0, [r4, #8]
	ldrne r0, [sp]
	cmpne r0, #0
	ldrne r0, =Boss3_BossState_ShowResultsScreen
	strne r0, [r7, #0xa40]
	add sp, sp, #0x18
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}

// the results screen
void Boss3_BossState_ShowResultsScreen(Boss3 *work)
{
    playerGameStatus.flags |= PLAYERGAMESTATUS_FLAG_CAN_CHANGE_EVENT;
}

// runs the drop's state
void Boss3SplatInk__State_Active(Boss3SplatInk *work)
{
    work->stateInk(work);
}

// releases the drop's models
void Boss3SplatInk__Destructor(Task *task)
{
    Boss3SplatInk *work = TaskGetWork(task, Boss3SplatInk);

    AnimatorMDL__Release(&work->aniDrop);
    AnimatorMDL__Release(&work->aniBurst);

    GameObject__Destructor(task);
}

// draws the drop along its flight, or its burst
void Boss3SplatInk__Draw(void)
{
    Boss3SplatInk *work = TaskGetWorkCurrent(Boss3SplatInk);

    if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW) == 0)
    {
        AnimatorMDL *aniMDL;
        if (work->action == 2 || work->action == 3)
        {
            aniMDL = &work->aniBurst;
        }
        else
        {
            VecFx32 right;
            right.x = FLOAT_TO_FX32(1.0);
            right.y = FLOAT_TO_FX32(0.0);
            right.z = FLOAT_TO_FX32(0.0);

            aniMDL = &work->aniDrop;

            VecFx32 dir;
            VEC_Normalize(&work->gameWork.objWork.velocity, &dir);
            fx32 x = dir.x;
            dir.y  = -dir.y;

            s32 angle = FX_Atan2Idx(FX_Sqrt(MultiplyFX(dir.y, dir.y) + MultiplyFX(dir.z, dir.z)), x);

            VecFx32 cross;
            VEC_CrossProduct(&right, &dir, &cross);
            VEC_Normalize(&cross, &cross);
            MTX_RotAxis33(aniMDL->work.rotation.nnMtx, &cross, SinFX(angle), CosFX(angle));
        }

        aniMDL->work.translation   = work->gameWork.objWork.position;
        aniMDL->work.translation.y = -aniMDL->work.translation.y;
        AnimatorMDL__ProcessAnimation(aniMDL);
        AnimatorMDL__Draw(aniMDL);
    }
}

// places the drop's boxes round the arena
void Boss3SplatInk__Collide(void)
{
    Boss3SplatInk *work = TaskGetWorkCurrent(Boss3SplatInk);

    if ((work->gameWork.objWork.flag & (STAGE_TASK_FLAG_DESTROY_NEXT_FRAME | STAGE_TASK_FLAG_DESTROYED)) != 0)
        return;

    if ((work->gameWork.objWork.flag & (STAGE_TASK_FLAG_NO_OBJ_COLLISION)) != 0)
        return;

    for (s32 i = 0; i < 2; i++)
    {
        OBS_RECT_WORK *colliderSrc = &work->gameWork.colliders[i];
        OBS_RECT_WORK *colliderDst = &work->worldColliders[i];

        VecFx32 translation = work->gameWork.objWork.position;
        translation.y       = -translation.y;

        if ((colliderSrc->flag & OBS_RECT_WORK_FLAG_ENABLED) == 0)
            continue;

        BossHelpers__Collision__HandleArenaCollider(colliderSrc, colliderDst, &translation, BOSS3_STAGE_START, BOSS3_STAGE_END, BOSS3_STAGE_RADIUS);
    }
}

// Do nothing
void Boss3SplatInk__OnHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
    // Do nothing
}

// gives the drop its next action
void Boss3SplatInk__Action_DecideNextAction(Boss3SplatInk *work, s32 action)
{
    work->action = action;

    switch (action)
    {
        case 0:
            work->stateInk = Boss3SplatInk__InkState_InitFall;
            break;

        case 1:
            work->stateInk = Boss3SplatInk__InkState_InitFlying;
            break;

        case 2:
            work->stateInk = Boss3SplatInk__InkState_InitLanded;
            break;

        case 3:
            work->stateInk = Boss3SplatInk__InkState_InitBurst;
            break;
    }

    work->stateInk(work);
}

// starts the drop's animation
void Boss3SplatInk__InkState_InitFall(Boss3SplatInk *work)
{
    work->stateInk = Boss3SplatInk__InkState_StartFall;

    NNSFndArchive arc;
    NNS_FndMountArchive(&arc, aExc_3, gGameArchiveStage);
    BossHelpers__SetAnimation(&work->aniDrop, B3D_ANIM_JOINT_ANIM, NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_INK_NSBCA), 0, NULL, TRUE);
    NNS_FndUnmountArchive(&arc);
}

// the drop starts to fly
void Boss3SplatInk__InkState_StartFall(Boss3SplatInk *work)
{
    Boss3SplatInk__Action_DecideNextAction(work, 1);
}

// one frame
void Boss3SplatInk__InkState_InitFlying(Boss3SplatInk *work)
{
    work->stateInk = Boss3SplatInk__InkState_Flying;
}

// the drop hurts once it is out by the ring, and lands on the floor
void Boss3SplatInk__InkState_Flying(Boss3SplatInk *work)
{
    VecFx32 translation;
    translation   = work->aniDrop.work.translation;
    translation.y = FLOAT_TO_FX32(0.0);

    if (MATH_ABS(VEC_Mag(&translation)) >= FLOAT_TO_FX32(211.1875))
        work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;

    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_ANY) == 0)
        return;

    work->gameWork.objWork.velocity.x = FLOAT_TO_FX32(0.0);
    work->gameWork.objWork.velocity.y = FLOAT_TO_FX32(0.0);
    work->gameWork.objWork.velocity.z = FLOAT_TO_FX32(0.0);
    work->gameWork.objWork.position.y = work->stage->floorHeight - FLOAT_TO_FX32(1.0);
    PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_SUMI_GROUND);
    Boss3SplatInk__Action_DecideNextAction(work, 2);
}

// takes the drop's hit box back
void Boss3SplatInk__InkState_InitLanded(Boss3SplatInk *work)
{
    work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->stateInk = Boss3SplatInk__InkState_Landed;
}

// Do nothing
void Boss3SplatInk__InkState_Landed(Boss3SplatInk *work)
{
    // Do nothing
}

// starts the burst of the drop
void Boss3SplatInk__InkState_InitBurst(Boss3SplatInk *work)
{
    NNSFndArchive arc;
    NNS_FndMountArchive(&arc, aExc_3, gGameArchiveStage);
    BossHelpers__SetAnimation(&work->aniBurst, B3D_ANIM_MAT_ANIM, NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_INK_NSBMA), 0, NULL, FALSE);
    NNS_FndUnmountArchive(&arc);

    work->stateInk = Boss3SplatInk__InkState_AwaitBurst;
}

// ends when the burst's animation has played
void Boss3SplatInk__InkState_AwaitBurst(Boss3SplatInk *work)
{
    if ((work->aniBurst.animFlags[B3D_ANIM_MAT_ANIM] & ANIMATORMDL_FLAG_FINISHED) != 0)
        work->gameWork.objWork.flag |= OBS_RECT_WORK_FLAG_ENABLED;
}

// places the ink: at the mouth, or in front of the player once it is a cloud
void Boss3DimInk__State_Active(Boss3DimInk *work)
{
    if (work->shownModel == 2)
    {
        FXMatrix43 mtx;

        work->gameWork.objWork.position.x = FLOAT_TO_FX32(0.0);
        work->gameWork.objWork.position.y = gPlayer->objWork.position.y;
        work->gameWork.objWork.position.z = FLOAT_TO_FX32(527.96875);
        MTX_RotY43(mtx.nnMtx, SinFX(work->angle), CosFX(work->angle));
        work->mtxCloud = mtx.mtx33;

        MTX_MultVec43(&work->gameWork.objWork.position, mtx.nnMtx, &work->gameWork.objWork.position);
    }
    else
    {
        VecFx32 dir;
        dir.x = SinFX((s32)(u16)(work->stage->boss->angle + FLOAT_DEG_TO_IDX(90.0)));
        dir.y = FLOAT_TO_FX32(0.0);
        dir.z = CosFX((s32)(u16)(work->stage->boss->angle + FLOAT_DEG_TO_IDX(90.0)));
        VEC_Normalize(&dir, &dir);

        MTX_RotAxis33(work->mtxSpread.nnMtx, &dir, SinFX(FLOAT_DEG_TO_IDX(45.0)), CosFX(FLOAT_DEG_TO_IDX(45.0)));
    }

    work->stateInk(work);
}

// releases the ink's models
void Boss3DimInk__Destructor(Task *task)
{
    Boss3DimInk *work = TaskGetWork(task, Boss3DimInk);

    AnimatorMDL__Release(&work->aniCloud);
    AnimatorMDL__Release(&work->aniSpread);
    AnimatorMDL__Release(&work->aniMouth);

    GameObject__Destructor(task);
}

// draws the ink in the shape it has now
void Boss3DimInk__Draw(void)
{
    Boss3DimInk *work = TaskGetWorkCurrent(Boss3DimInk);

    Boss3 *boss = work->stage->boss;

    if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW) == 0)
    {
        AnimatorMDL *aniMDL;

        switch (work->shownModel)
        {
            case 0:
                work->aniSpread.work.rotation = work->mtxSpread;
                VecMath__RemoveScale(&work->aniSpread.work.rotation, &work->aniSpread.work.rotation);
                aniMDL = &work->aniSpread;

                aniMDL->work.translation = boss->mtxMouth.row[3];
                break;

            case 1:
                work->aniMouth.work.rotation = work->mtxSpread;
                VecMath__RemoveScale(&work->aniMouth.work.rotation, &work->aniMouth.work.rotation);
                aniMDL = &work->aniMouth;

                aniMDL->work.translation = boss->mtxMouth.row[3];
                break;

            case 2:
                work->aniCloud.work.rotation = work->mtxCloud;

                aniMDL                     = &work->aniCloud;
                aniMDL->work.translation   = work->gameWork.objWork.position;
                aniMDL->work.translation.y = -aniMDL->work.translation.y;
                break;
        }

        if (SwapBuffer3D_GetPrimaryScreen() != SWAPBUFFER3D_PRIMARY_BOTTOM)
            NNS_G3dMdlSetMdlDepthTestCondAll(aniMDL->renderObj.resMdl, TRUE);
        else
            NNS_G3dMdlSetMdlDepthTestCondAll(aniMDL->renderObj.resMdl, FALSE);
        AnimatorMDL__ProcessAnimation(aniMDL);
        AnimatorMDL__Draw(aniMDL);
    }
}

// keeps the cloud at the player's height and place round the ring
void Boss3DimInk__FollowPlayer(Boss3DimInk *work)
{
    work->gameWork.objWork.position.y = gPlayer->objWork.position.y;
    work->angle                       = BossHelpers__Arena__GetAngle(gPlayer->objWork.position.x, BOSS3_STAGE_START, BOSS3_STAGE_END);
}

// creates the smoke of ink turning round the arena
void Boss3DimInk__CreateSmoke(Boss3DimInk *work, u16 angle)
{
    Boss3Stage *stage = work->stage;

    Boss3InkSmoke *smoke = SpawnStageObject(MAPOBJECT_306, 0, 0, Boss3InkSmoke);
    stage->smoke         = smoke;
    smoke->stage         = stage;

    VEC_Set(&smoke->gameWork.objWork.position, FLOAT_TO_FX32(0.0), stage->boss->gameWork.objWork.position.y, FLOAT_TO_FX32(0.0));

    smoke->angle     = angle;
    smoke->spinSpeed = -46;
}

// fades the lower screen towards black, from 0 to 1
void Boss3DimInk__SetScreenDarkness(s32 a1)
{
    SwapBuffer3D *swapBuffer = GetSwapBuffer3DWork();

    MI_CpuClear16(&swapBuffer->gfxControl[GRAPHICS_ENGINE_B].blendManager, sizeof(swapBuffer->gfxControl[GRAPHICS_ENGINE_B].blendManager));

    swapBuffer->gfxControl[GRAPHICS_ENGINE_B].blendManager.blendControl.plane1_BG0 = TRUE;
    swapBuffer->gfxControl[GRAPHICS_ENGINE_B].blendManager.blendControl.effect     = BLENDTYPE_FADEOUT;
    swapBuffer->gfxControl[GRAPHICS_ENGINE_B].blendManager.coefficient.value5      = MATH_ABS(FX32_TO_WHOLE(MultiplyFX(a1, FLOAT_TO_FX32(16.0))));
}

// the ink leaves the mouth
void Boss3DimInk__InkState_InitSpread(Boss3DimInk *work)
{
    work->darkness = FLOAT_TO_FX32(0.0);
    work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    work->shownModel = 0;

    NNSFndArchive arc;
    NNS_FndMountArchive(&arc, aExc_3, gGameArchiveStage);
    BossHelpers__SetAnimation(&work->aniSpread, B3D_ANIM_JOINT_ANIM, NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_BLD_NSBCA), 0, NULL, FALSE);
    BossHelpers__SetAnimation(&work->aniSpread, B3D_ANIM_TEX_ANIM, NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_BLD_NSBTA), 0, NULL, FALSE);
    NNS_FndUnmountArchive(&arc);

    work->stateInk = Boss3DimInk__InkState_AwaitSpread;
}

// waits for the animation
void Boss3DimInk__InkState_AwaitSpread(Boss3DimInk *work)
{
    if ((work->aniSpread.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) != 0)
        work->stateInk = Boss3DimInk__InkState_InitCloud;
}

// starts the cloud and its smoke
void Boss3DimInk__InkState_InitCloud(Boss3DimInk *work)
{
    work->shownModel = 1;

    NNSFndArchive arc;
    NNS_FndMountArchive(&arc, aExc_3, gGameArchiveStage);
    BossHelpers__SetAnimation(&work->aniMouth, B3D_ANIM_JOINT_ANIM, NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_BLD_NSBCA), 1, NULL, TRUE);
    BossHelpers__SetAnimation(&work->aniMouth, B3D_ANIM_TEX_ANIM, NNS_FndGetArchiveFileByIndex(&arc, ARCHIVE_Z3BOSS_ACT_LZ7_FILE_BSEF3_BLD_NSBTA), 1, NULL, TRUE);
    NNS_FndUnmountArchive(&arc);

    work->timer = 120;
    Boss3DimInk__CreateSmoke(work, work->stage->boss->playerPos);

    work->stateInk = Boss3DimInk__InkState_CloudDelay;
}

// waits two seconds
void Boss3DimInk__InkState_CloudDelay(Boss3DimInk *work)
{
    if (work->timer != 0)
        work->timer--;
    else
        work->stateInk = Boss3DimInk__InkState_InitDarken;
}

// one frame
void Boss3DimInk__InkState_InitDarken(Boss3DimInk *work)
{
    work->stateInk = Boss3DimInk__InkState_Darken;
}

// darkens the screen until the ink covers it
void Boss3DimInk__InkState_Darken(Boss3DimInk *work)
{
    Boss3DimInk__FollowPlayer(work);

    if (work->darkness < FLOAT_TO_FX32(1.0))
    {
        work->darkness += FLOAT_TO_FX32(1.0 / 32.0);
    }
    else
    {
        work->shownModel                = 2;
        work->stage->smoke->stateSmoke = Boss3InkSmoke__SmokeState_InitFade;
        work->stateInk                 = Boss3DimInk__InkState_InitDark;
    }

    Boss3DimInk__SetScreenDarkness(work->darkness);
}

// starts the time the dark lasts
void Boss3DimInk__InkState_InitDark(Boss3DimInk *work)
{
    work->timer = 1000;
    work->stateInk  = Boss3DimInk__InkState_Dark;
}

// stays half dark for that time
void Boss3DimInk__InkState_Dark(Boss3DimInk *work)
{
    Boss3DimInk__FollowPlayer(work);

    if (work->darkness > FLOAT_TO_FX32(0.5))
        work->darkness -= FLOAT_TO_FX32(0.015625);

    Boss3DimInk__SetScreenDarkness(work->darkness);

    if (work->timer != 0)
        work->timer--;

    if (work->timer == 0)
        work->stateInk = Boss3DimInk__InkState_InitClear;
}

// starts the clearing; the smoke goes
void Boss3DimInk__InkState_InitClear(Boss3DimInk *work)
{
    work->timer = 120;

    if (work->stage->smoke)
        work->stage->smoke->stateSmoke = Boss3InkSmoke__SmokeState_InitFade;

    work->stateInk = Boss3DimInk__InkState_Clear;
}

// lightens the screen, then removes the ink
void Boss3DimInk__InkState_Clear(Boss3DimInk *work)
{
    Boss3DimInk__FollowPlayer(work);

    if (work->darkness > FLOAT_TO_FX32(0.0))
        work->darkness -= FLOAT_TO_FX32(0.0078125);
    else
        work->darkness = FLOAT_TO_FX32(0.0);

    Boss3DimInk__SetScreenDarkness(work->darkness);

    if (work->timer != 0)
        work->timer--;

    if (work->timer == 0)
    {
        DestroyStageTask(&work->gameWork.objWork);
        work->stage->dimInk = NULL;
    }
}

// turns the smoke and runs its state
void Boss3InkSmoke__State_Active(Boss3InkSmoke *work)
{
    MTX_RotY33(work->mtx.nnMtx, SinFX(work->angle), CosFX(work->angle));

    if (work->stateSmoke)
        work->stateSmoke(work);
}

// releases the smoke's sprites
void Boss3InkSmoke__Destructor(Task *task)
{
    Boss3InkSmoke *work = TaskGetWork(task, Boss3InkSmoke);

    work->stage->smoke = NULL;

    for (s32 i = 0; i < 3; i++)
    {
        AnimatorSprite3D__Release(&work->aniSprite[i]);
    }

    StageTask_Destructor(task);
}

// draws the smoke at its places round the arena
void Boss3InkSmoke__Draw(void)
{
    Boss3InkSmoke *work = TaskGetWorkCurrent(Boss3InkSmoke);

    if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW) == 0)
    {
        AnimatorSprite3D *aniSprite;
        s32 i;
        VecFx32 offset1;
        VecFx32 offset2;
        FXMatrix33 mtx;

        for (i = 0; i < 6; i++)
        {
            offset1 = Boss3__smokePlaces[i];

            aniSprite = &work->aniSprite[i % 3];

            aniSprite->work.translation   = work->gameWork.objWork.position;
            aniSprite->work.translation.y = -aniSprite->work.translation.y;

            VEC_Add(&aniSprite->work.translation, &offset1, &aniSprite->work.translation);
            MTX_MultVec33(&aniSprite->work.translation, work->mtx.nnMtx, &aniSprite->work.translation);
            aniSprite->polygonAttr.alpha = FX32_TO_WHOLE(work->alpha);
            AnimatorSprite3D__Draw(aniSprite);
        }

        for (i = 0; i < 6; i++)
        {
            offset2 = Boss3__smokePlaces[i];

            aniSprite = &work->aniSprite[i % 3];

            aniSprite->work.translation   = work->gameWork.objWork.position;
            aniSprite->work.translation.y = -aniSprite->work.translation.y;
            aniSprite->work.translation.y += FLOAT_TO_FX32(60.0);

            VEC_Add(&aniSprite->work.translation, &offset2, &aniSprite->work.translation);
            MTX_Transpose33(work->mtx.nnMtx, mtx.nnMtx);
            MTX_MultVec33(&aniSprite->work.translation, mtx.nnMtx, &aniSprite->work.translation);
            aniSprite->polygonAttr.alpha = FX32_TO_WHOLE(work->alpha);
            AnimatorSprite3D__Draw(aniSprite);
        }
    }
}

// starts faint
void Boss3InkSmoke__SmokeState_Init(Boss3InkSmoke *work)
{
    for (s32 i = 0; i < 3; i++)
    {
        work->aniSprite[i].polygonAttr.alpha = GX_COLOR_FROM_888(0x8);
    }
    work->alpha = FX32_FROM_WHOLE(GX_COLOR_FROM_888(0x8));

    work->stateSmoke = Boss3InkSmoke__SmokeState_Appear;
}

// turns and fades in
void Boss3InkSmoke__SmokeState_Appear(Boss3InkSmoke *work)
{
    work->angle += work->spinSpeed;

    work->alpha += FLOAT_TO_FX32(0.25); // RGBA8888 -> 0x2
    if (work->alpha > FX32_FROM_WHOLE(GX_COLOR_FROM_888(0xFF)))
        work->alpha = FX32_FROM_WHOLE(GX_COLOR_FROM_888(0xFF));
}

// one frame
void Boss3InkSmoke__SmokeState_InitFade(Boss3InkSmoke *work)
{
    work->stateSmoke = Boss3InkSmoke__SmokeState_Fade;
}

// fades out, then removes itself
void Boss3InkSmoke__SmokeState_Fade(Boss3InkSmoke *work)
{
    work->alpha -= FX32_FROM_WHOLE(GX_COLOR_FROM_888(0x8));

    if (work->alpha <= 0)
    {
        work->alpha = FX32_FROM_WHOLE(GX_COLOR_FROM_888(0x0));
        DestroyStageTask(&work->gameWork.objWork);
        work->stage->smoke = NULL;
    }
}

// keeps the ink in front of the lower screen's camera
void Boss3ScreenSplatInk__State_Active(Boss3ScreenSplatInk *work)
{
    FXMatrix43 mtx;

    Camera3D *config = BossArena__GetCameraConfig2(BossArena__GetCamera(2));

    work->stage->isScreenInked = TRUE;
    VecMath__LookAt(&config->view.camPos, &config->view.camTarget, &config->view.camUp, &mtx);

    work->gameWork.objWork.position   = mtx.translation;
    work->gameWork.objWork.position.y = -work->gameWork.objWork.position.y;

    work->mtxRotation = mtx.mtx33;

    if (work->stateInk)
        work->stateInk(work);
}

// releases the model and lets the cameras shake again
void Boss3ScreenSplatInk__Destructor(Task *task)
{
    Boss3ScreenSplatInk *work = TaskGetWork(task, Boss3ScreenSplatInk);

    work->stage->isScreenInked = FALSE;
    AnimatorMDL__Release(&work->aniInk);

    GameObject__Destructor(task);
}

// draws the ink with its current opacity
void Boss3ScreenSplatInk__Draw(void)
{
    Boss3ScreenSplatInk *work = TaskGetWorkCurrent(Boss3ScreenSplatInk);

    if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW) == 0)
    {
        work->aniInk.work.rotation = work->mtxRotation;

        work->aniInk.work.translation   = work->gameWork.objWork.position;
        work->aniInk.work.translation.y = -work->aniInk.work.translation.y;

        if (work->alpha > 0)
            NNS_G3dGlbPolygonAttr(GX_LIGHTID_0, GX_POLYGONMODE_SHADOW, GX_CULL_NONE, 0, work->alpha, GX_POLYGON_ATTR_MISC_NONE);
        else
            NNS_G3dGlbPolygonAttr(GX_LIGHTID_0, GX_POLYGONMODE_SHADOW, GX_CULL_NONE, 0, GX_COLOR_FROM_888(0x8), GX_POLYGON_ATTR_MISC_NONE);

        NNS_G3dMdlUseGlbAlpha(work->aniInk.renderObj.resMdl);
        AnimatorMDL__ProcessAnimation(&work->aniInk);
        AnimatorMDL__Draw(&work->aniInk);
    }
}

// the ink starts fully opaque
void Boss3ScreenSplatInk__InkState_Init(Boss3ScreenSplatInk *work)
{
    work->alpha       = GX_COLOR_FROM_888(0xFF);
    work->scrubAmount = FLOAT_TO_FX32(0.0);
    work->stateInk    = Boss3ScreenSplatInk__InkState_AwaitScrub;
}

// the player rubs the ink off with the stylus
void Boss3ScreenSplatInk__InkState_AwaitScrub(Boss3ScreenSplatInk *work)
{
    fx32 curScrubAmount;

    if (IsTouchInputEnabled() && TouchInput__IsTouchOn(&touchInput))
    {
        u16 deltaX = MATH_ABS(touchInput.prev.x - touchInput.on.x);
        u16 deltaY = MATH_ABS(touchInput.prev.y - touchInput.on.y);

        curScrubAmount = FX_Sqrt(FX32_FROM_WHOLE(MT_SQUARED(deltaX) + MT_SQUARED(deltaY)));
        if (curScrubAmount > 0)
            work->scrubAmount += curScrubAmount;
    }

    if (work->scrubAmount >= FLOAT_TO_FX32(256.0) && work->alpha != 0)
    {
        work->alpha -= GX_COLOR_FROM_888(0x10);
        if (work->alpha < 0)
            work->alpha = 0;

        work->scrubAmount -= FLOAT_TO_FX32(256.0);
    }

    if (work->alpha == 0)
        DestroyStageTask(&work->gameWork.objWork);
}

// one frame
void Boss3ScreenSplatInk__InkState_InitFade(Boss3ScreenSplatInk *work)
{
    work->stateInk = Boss3ScreenSplatInk__InkState_Fade;
}

// the ink fades away by itself
void Boss3ScreenSplatInk__InkState_Fade(Boss3ScreenSplatInk *work)
{
    if (work->alpha != 0)
        work->alpha--;
    else
        DestroyStageTask(&work->gameWork.objWork);
}

// every frame: places the arm round the head, by its angle, and runs its state
NONMATCH_FUNC void Boss3Arm__State_Active(Boss3Arm *work)
{
#ifdef NON_MATCHING
Boss3 *boss = work->stage->boss;
FXMatrix43 mtx;

work->gameWork.objWork.position.x = 0;
work->gameWork.objWork.position.y = work->height;
work->gameWork.objWork.position.z = work->reach;

MTX_RotY43(&mtx, SinFX(work->angle), CosFX(work->angle));
work->mtxRotation[0] = *(FXMatrix33 *)&mtx;
MTX_MultVec43(&work->gameWork.objWork.position, &mtx, &work->gameWork.objWork.position);

work->gameWork.objWork.position.x += boss->mtxBody.m[3][0];
work->gameWork.objWork.position.y += work->stage->floorHeight;
work->gameWork.objWork.position.z += boss->mtxBody.m[3][2];

work->stateArm(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x30
	mov r5, r0
	ldr r1, [r5, #0x374]
	mov r0, #0
	ldr r4, [r1, #0x374]
	add r1, r5, #0x400
	str r0, [r5, #0x44]
	ldr r0, [r5, #0x470]
	ldr r3, =FX_SinCosTable_
	str r0, [r5, #0x48]
	ldr r2, [r5, #0x46c]
	add r0, sp, #0
	str r2, [r5, #0x4c]
	ldrh r1, [r1, #0x44]
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	bl MTX_RotY43_
	add r0, r5, #0x48
	add lr, sp, #0
	add ip, r0, #0x400
	ldmia lr!, {r0, r1, r2, r3}
	stmia ip!, {r0, r1, r2, r3}
	ldmia lr!, {r0, r1, r2, r3}
	stmia ip!, {r0, r1, r2, r3}
	ldr r1, [lr]
	add r0, r5, #0x44
	str r1, [ip]
	add r1, sp, #0
	mov r2, r0
	bl MTX_MultVec43
	ldr r2, [r5, #0x44]
	ldr r1, [r4, #0xb30]
	mov r0, r5
	add r1, r2, r1
	str r1, [r5, #0x44]
	ldr r1, [r5, #0x374]
	ldr r2, [r5, #0x48]
	ldr r1, [r1, #0x3c4]
	add r1, r2, r1
	str r1, [r5, #0x48]
	ldr r1, [r4, #0xb38]
	ldr r2, [r5, #0x4c]
	add r1, r2, r1
	str r1, [r5, #0x4c]
	ldr r1, [r5, #0x378]
	blx r1
	add sp, sp, #0x30
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// releases the arm's model
NONMATCH_FUNC void Boss3Arm__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss3Arm *work = TaskGetWork(task, Boss3Arm);

AnimatorMDL__Release(&work->aniArm);
GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl GetTaskWork_
	add r0, r0, #0xcc
	add r0, r0, #0x400
	bl AnimatorMDL__Release
	mov r0, r4
	bl GameObject__Destructor
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// draws the arm; it is depth tested only on the lower screen while the arena is dry
NONMATCH_FUNC void Boss3Arm__Draw(void)
{
#ifdef NON_MATCHING
Boss3Arm *work = TaskGetWorkCurrent(Boss3Arm);

if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW)
    return;

work->aniArm.work.rotation    = work->mtxRotation[0];
work->aniArm.work.translation = work->gameWork.objWork.position;
work->aniArm.work.translation.y = -work->aniArm.work.translation.y;

Boss3Stage__HandleWaterLights(work->stage);
AnimatorMDL__ProcessAnimation(&work->aniArm);

if (SwapBuffer3D_GetPrimaryScreen() == SWAPBUFFER3D_PRIMARY_BOTTOM && work->stage->boss->isFlooded == 0 && work->stage->boss->action != 14)
    NNS_G3dMdlSetMdlDepthTestCondAll(work->aniArm.renderObj.resMdl, TRUE);
else
    NNS_G3dMdlSetMdlDepthTestCondAll(work->aniArm.renderObj.resMdl, FALSE);

AnimatorMDL__Draw(&work->aniArm);
BossHelpers__ApplyModifiedLights(&work->stage->bossLights1);
BossHelpers__Model__SetMatrixMode(29, &work->mtxHand);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x20]
	tst r0, #0x20
	ldmneia sp!, {r3, r4, r5, pc}
	add r0, r4, #0x48
	add ip, r0, #0x400
	add r5, r4, #0x4f0
	ldmia ip!, {r0, r1, r2, r3}
	stmia r5!, {r0, r1, r2, r3}
	ldmia ip!, {r0, r1, r2, r3}
	stmia r5!, {r0, r1, r2, r3}
	ldr r1, [ip]
	add r0, r4, #0x114
	str r1, [r5]
	add r1, r4, #0x44
	add r3, r0, #0x400
	ldmia r1, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r4, #0x518]
	rsb r0, r0, #0
	str r0, [r4, #0x518]
	ldr r0, [r4, #0x374]
	bl Boss3Stage__HandleWaterLights
	add r5, r4, #0xcc
	add r0, r5, #0x400
	bl AnimatorMDL__ProcessAnimation
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	bne _021686CC
	ldr r0, [r4, #0x374]
	ldr r1, [r0, #0x374]
	ldr r0, [r1, #0xa50]
	cmp r0, #0
	bne _021686CC
	ldr r0, [r1, #0xa4c]
	cmp r0, #0xe
	beq _021686CC
	ldr r0, [r5, #0x494]
	mov r1, #1
	bl NNS_G3dMdlSetMdlDepthTestCondAll
	b _021686D8
_021686CC:
	ldr r0, [r5, #0x494]
	mov r1, #0
	bl NNS_G3dMdlSetMdlDepthTestCondAll
_021686D8:
	add r0, r5, #0x400
	bl AnimatorMDL__Draw
	ldr r0, [r4, #0x374]
	add r0, r0, #0x24
	add r0, r0, #0x400
	bl BossHelpers__ApplyModifiedLights
	add r0, r4, #0x9c
	add r1, r0, #0x400
	mov r0, #0x1d
	bl BossHelpers__Model__SetMatrixMode
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// places the arm's boxes round the arena; the first one is left out while the player attacks
NONMATCH_FUNC void Boss3Arm__Collide(void)
{
#ifdef NON_MATCHING
Boss3Arm *work = TaskGetWorkCurrent(Boss3Arm);

if (work->gameWork.objWork.flag & (STAGE_TASK_FLAG_DESTROYED | 8))
    return;

if (work->gameWork.objWork.flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION)
    return;

if (work->hitCooldown != 0)
{
    work->hitCooldown--;
    return;
}

for (s32 i = 0; i < 3; i++)
{
    if (work->gameWork.colliders[i].flag & OBS_RECT_WORK_FLAG_ENABLED)
    {
        if ((u16)(gPlayer->actionState - 14) > 1 || i != 0)
            BossHelpers__Collision__HandleArenaCollider(&work->gameWork.colliders[i], &work->worldColliders[i], (VecFx32 *)work->mtxHand.m[3], BOSS3_STAGE_START, BOSS3_STAGE_END,
                                                        BOSS3_STAGE_RADIUS);
    }
}
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #8
	bl GetCurrentTaskWork_
	mov r7, r0
	ldr r0, [r7, #0x18]
	tst r0, #0xc
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	tst r0, #2
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	add r0, r7, #0x400
	ldrh r1, [r0, #0x76]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x76]
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r6, =0x006BAA99
	ldr r5, =0x00107FC0
	ldr r4, =gPlayer
	add r9, r7, #0x218
	add r10, r7, #0x384
	mov r8, #0
	mov r11, #0x40000
_02168768:
	ldr r0, [r9, #0x18]
	tst r0, #4
	beq _021687C0
	ldr r0, [r4, #0]
	add r0, r0, #0x500
	ldrsh r0, [r0, #0xd4]
	sub r0, r0, #0xe
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #1
	bhi _021687A4
	cmp r8, #0
	beq _021687C0
_021687A4:
	str r6, [sp]
	mov r0, r9
	mov r1, r10
	mov r3, r11
	add r2, r7, #0x4c0
	str r5, [sp, #4]
	bl BossHelpers__Collision__HandleArenaCollider
_021687C0:
	add r8, r8, #1
	cmp r8, #3
	add r9, r9, #0x40
	add r10, r10, #0x40
	blt _02168768
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}

// a hit on the arm
NONMATCH_FUNC void Boss3Arm__OnDefend_Regular(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;
Boss3Arm *arm  = (Boss3Arm *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

Boss3__Action_Hit(arm->stage->boss);
Boss3__CountDryHit(arm->stage->boss, FALSE);
Boss3Arm__SetAction(arm, 3);
Boss3Stage__CreateHitFX(&player->aniPlayerModel.ani.work.translation);
Boss3Arm__PlayHitSfx(arm);
Boss3Stage__Action_PlayerRebound(player);
arm->hitCooldown = 4;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r5, [r0, #0x1c]
	ldr r4, [r1, #0x1c]
	ldrh r0, [r5, #0]
	cmp r0, #1
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x374]
	ldr r0, [r0, #0x374]
	bl Boss3__Action_Hit
	ldr r0, [r4, #0x374]
	mov r1, #0
	ldr r0, [r0, #0x374]
	bl Boss3__CountDryHit
	mov r0, r4
	mov r1, #3
	bl Boss3Arm__SetAction
	add r0, r5, #0x1b0
	bl Boss3Stage__CreateHitFX
	mov r0, r4
	bl Boss3Arm__PlayHitSfx
	mov r0, r5
	bl Boss3Stage__Action_PlayerRebound
	add r0, r4, #0x400
	mov r1, #4
	strh r1, [r0, #0x76]
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// a hit while the arm spins: the boss changes to the second spin
NONMATCH_FUNC void Boss3Arm__OnHit_Spinning(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;
Boss3Arm *arm  = (Boss3Arm *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

Boss3__Action_Hit(arm->stage->boss);
Boss3__CountDryHit(arm->stage->boss, FALSE);
Boss3__Action_DecideNextAction(arm->stage->boss, 3);
Boss3Stage__CreateHitFX(&player->aniPlayerModel.ani.work.translation);
Boss3Arm__PlayHitSfx(arm);
Boss3Stage__Action_PlayerKnockbackHigh(player);
arm->hitCooldown = 4;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r5, [r0, #0x1c]
	ldr r4, [r1, #0x1c]
	ldrh r0, [r5, #0]
	cmp r0, #1
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x374]
	ldr r0, [r0, #0x374]
	bl Boss3__Action_Hit
	ldr r0, [r4, #0x374]
	mov r1, #0
	ldr r0, [r0, #0x374]
	bl Boss3__CountDryHit
	ldr r0, [r4, #0x374]
	mov r1, #3
	ldr r0, [r0, #0x374]
	bl Boss3__Action_DecideNextAction
	add r0, r5, #0x1b0
	bl Boss3Stage__CreateHitFX
	mov r0, r4
	bl Boss3Arm__PlayHitSfx
	mov r0, r5
	bl Boss3Stage__Action_PlayerKnockbackHigh
	add r0, r4, #0x400
	mov r1, #4
	strh r1, [r0, #0x76]
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// a hit on an arm that slammed
NONMATCH_FUNC void Boss3Arm__OnHit_Slam(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;
Boss3Arm *arm  = (Boss3Arm *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

Boss3__Action_Hit(arm->stage->boss);
Boss3__CountDryHit(arm->stage->boss, FALSE);
Boss3Arm__SetAction(arm, 9);
Boss3Stage__CreateHitFX(&player->aniPlayerModel.ani.work.translation);
Boss3Arm__PlayHitSfx(arm);
Boss3Stage__Action_PlayerRebound(player);
arm->hitCooldown = 4;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r5, [r0, #0x1c]
	ldr r4, [r1, #0x1c]
	ldrh r0, [r5, #0]
	cmp r0, #1
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x374]
	ldr r0, [r0, #0x374]
	bl Boss3__Action_Hit
	ldr r0, [r4, #0x374]
	mov r1, #0
	ldr r0, [r0, #0x374]
	bl Boss3__CountDryHit
	mov r0, r4
	mov r1, #9
	bl Boss3Arm__SetAction
	add r0, r5, #0x1b0
	bl Boss3Stage__CreateHitFX
	mov r0, r4
	bl Boss3Arm__PlayHitSfx
	mov r0, r5
	bl Boss3Stage__Action_PlayerRebound
	add r0, r4, #0x400
	mov r1, #4
	strh r1, [r0, #0x76]
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// a hit on an arm waiting by the ink
NONMATCH_FUNC void Boss3Arm__OnHit_InkArm(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;
Boss3Arm *arm  = (Boss3Arm *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

Boss3__Action_Hit(arm->stage->boss);
Boss3__CountDryHit(arm->stage->boss, FALSE);
Boss3Arm__SetAction(arm, 13);
Boss3Stage__CreateHitFX(&player->aniPlayerModel.ani.work.translation);
Boss3Arm__PlayHitSfx(arm);
Boss3Stage__Action_PlayerRebound(player);
arm->hitCooldown = 4;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r5, [r0, #0x1c]
	ldr r4, [r1, #0x1c]
	ldrh r0, [r5, #0]
	cmp r0, #1
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x374]
	ldr r0, [r0, #0x374]
	bl Boss3__Action_Hit
	ldr r0, [r4, #0x374]
	mov r1, #0
	ldr r0, [r0, #0x374]
	bl Boss3__CountDryHit
	mov r0, r4
	mov r1, #0xd
	bl Boss3Arm__SetAction
	add r0, r5, #0x1b0
	bl Boss3Stage__CreateHitFX
	mov r0, r4
	bl Boss3Arm__PlayHitSfx
	mov r0, r5
	bl Boss3Stage__Action_PlayerRebound
	add r0, r4, #0x400
	mov r1, #4
	strh r1, [r0, #0x76]
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// a hit on a sweeping arm: the sweep is not repeated
NONMATCH_FUNC void Boss3Arm__OnHit_Sweep(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;
Boss3Arm *arm  = (Boss3Arm *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

arm->stage->boss->attackData.word[1] = 0;
Boss3__Action_Hit(arm->stage->boss);
Boss3__CountDryHit(arm->stage->boss, FALSE);
Boss3Arm__SetAction(arm, 18);
Boss3Stage__CreateHitFX(&player->aniPlayerModel.ani.work.translation);
Boss3Arm__PlayHitSfx(arm);
Boss3Stage__Action_PlayerKnockbackLow(player);
arm->hitCooldown = 4;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r5, [r0, #0x1c]
	ldr r4, [r1, #0x1c]
	ldrh r0, [r5, #0]
	cmp r0, #1
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x374]
	mov r1, #0
	ldr r0, [r0, #0x374]
	str r1, [r0, #0xaf4]
	ldr r0, [r4, #0x374]
	ldr r0, [r0, #0x374]
	bl Boss3__Action_Hit
	ldr r0, [r4, #0x374]
	mov r1, #0
	ldr r0, [r0, #0x374]
	bl Boss3__CountDryHit
	mov r0, r4
	mov r1, #0x12
	bl Boss3Arm__SetAction
	add r0, r5, #0x1b0
	bl Boss3Stage__CreateHitFX
	mov r0, r4
	bl Boss3Arm__PlayHitSfx
	mov r0, r5
	bl Boss3Stage__Action_PlayerKnockbackLow
	add r0, r4, #0x400
	mov r1, #4
	strh r1, [r0, #0x76]
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// the finishing hit on the arm
NONMATCH_FUNC void Boss3Arm__OnHit_Finisher(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;
Boss3Arm *arm  = (Boss3Arm *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

arm->stage->health = 0;
UpdateBossHealthHUD((s16)arm->stage->health);
arm->stage->boss->stateBoss = Boss3__BossState_FinishingHit;
Boss3Stage__Action_PlayerRebound(player);
arm->hitCooldown = 4;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r5, [r0, #0x1c]
	ldr r4, [r1, #0x1c]
	ldrh r0, [r5, #0]
	cmp r0, #1
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x374]
	mov r1, #0
	add r0, r0, #0x300
	strh r1, [r0, #0xb8]
	ldr r0, [r4, #0x374]
	add r0, r0, #0x300
	ldrsh r0, [r0, #0xb8]
	bl UpdateBossHealthHUD
	ldr r0, [r4, #0x374]
	ldr r2, =Boss3__BossState_FinishingHit
	ldr r1, [r0, #0x374]
	mov r0, r5
	str r2, [r1, #0xa40]
	bl Boss3Stage__Action_PlayerRebound
	add r0, r4, #0x400
	mov r1, #4
	strh r1, [r0, #0x76]
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// a hit that leaves the arm doing what it did
NONMATCH_FUNC void Boss3Arm__OnHit_Deflect(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;
Boss3Arm *arm  = (Boss3Arm *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

Boss3__Action_Hit(arm->stage->boss);
Boss3__CountDryHit(arm->stage->boss, FALSE);
Boss3Stage__CreateHitFX(&player->aniPlayerModel.ani.work.translation);
Boss3Arm__PlayHitSfx(arm);
Boss3Stage__Action_PlayerRebound(player);
arm->hitCooldown = 4;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r5, [r0, #0x1c]
	ldr r4, [r1, #0x1c]
	ldrh r0, [r5, #0]
	cmp r0, #1
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x374]
	ldr r0, [r0, #0x374]
	bl Boss3__Action_Hit
	ldr r0, [r4, #0x374]
	mov r1, #0
	ldr r0, [r0, #0x374]
	bl Boss3__CountDryHit
	add r0, r5, #0x1b0
	bl Boss3Stage__CreateHitFX
	mov r0, r4
	bl Boss3Arm__PlayHitSfx
	mov r0, r5
	bl Boss3Stage__Action_PlayerRebound
	add r0, r4, #0x400
	mov r1, #4
	strh r1, [r0, #0x76]
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// a hit on the weak point
NONMATCH_FUNC void Boss3Arm__OnDefend_Weakpoint(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;
Boss3Arm *arm  = (Boss3Arm *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

Boss3__CountDryHit(arm->stage->boss, TRUE);
Boss3Arm__SetAction(arm, 4);
Boss3Stage__CreateHitFXB(&player->aniPlayerModel.ani.work.translation);
PlayHandleStageSfx(arm->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TODOME_HIT + 1);
Boss3Stage__Action_PlayerRebound(player);
arm->hitCooldown = 4;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	ldr r5, [r0, #0x1c]
	ldr r4, [r1, #0x1c]
	ldrh r0, [r5, #0]
	cmp r0, #1
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x374]
	mov r1, #1
	ldr r0, [r0, #0x374]
	bl Boss3__CountDryHit
	mov r0, r4
	mov r1, #4
	bl Boss3Arm__SetAction
	add r0, r5, #0x1b0
	bl Boss3Stage__CreateHitFXB
	mov r0, #0
	str r0, [sp]
	mov r0, #0xcf
	str r0, [sp, #4]
	sub r1, r0, #0xd0
	ldr r0, [r4, #0x374]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
	mov r0, r5
	bl Boss3Stage__Action_PlayerRebound
	add r0, r4, #0x400
	mov r1, #4
	strh r1, [r0, #0x76]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// a hit on the weak point of a raised arm
NONMATCH_FUNC void Boss3Arm__OnHitWeakpoint_Raised(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;
Boss3Arm *arm  = (Boss3Arm *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

Boss3__CountDryHit(arm->stage->boss, TRUE);
arm->stateArm = Boss3Arm__ArmState_SpinHit;
Boss3Stage__CreateHitFXB(&player->aniPlayerModel.ani.work.translation);
PlayHandleStageSfx(arm->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TODOME_HIT + 1);
Boss3Stage__Action_PlayerKnockbackHigh(player);
arm->hitCooldown = 4;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	ldr r5, [r0, #0x1c]
	ldr r4, [r1, #0x1c]
	ldrh r0, [r5, #0]
	cmp r0, #1
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x374]
	mov r1, #1
	ldr r0, [r0, #0x374]
	bl Boss3__CountDryHit
	ldr r1, =Boss3Arm__ArmState_SpinHit
	add r0, r5, #0x1b0
	str r1, [r4, #0x378]
	bl Boss3Stage__CreateHitFXB
	mov r2, #0
	mov r0, #0xcf
	sub r1, r0, #0xd0
	str r2, [sp]
	str r0, [sp, #4]
	ldr r0, [r4, #0x374]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
	mov r0, r5
	bl Boss3Stage__Action_PlayerKnockbackHigh
	add r0, r4, #0x400
	mov r1, #4
	strh r1, [r0, #0x76]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// a hit on the weak point while the arms spin
NONMATCH_FUNC void Boss3Arm__OnHitWeakpoint_Spinning(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;
Boss3Arm *arm  = (Boss3Arm *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

Boss3__CountDryHit(arm->stage->boss, TRUE);
Boss3__Action_DecideNextAction(arm->stage->boss, 5);
Boss3Stage__CreateHitFXB(&player->aniPlayerModel.ani.work.translation);
PlayHandleStageSfx(arm->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TODOME_HIT + 1);
Boss3Stage__Action_PlayerRebound(player);
arm->hitCooldown = 4;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	ldr r5, [r0, #0x1c]
	ldr r4, [r1, #0x1c]
	ldrh r0, [r5, #0]
	cmp r0, #1
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x374]
	mov r1, #1
	ldr r0, [r0, #0x374]
	bl Boss3__CountDryHit
	ldr r0, [r4, #0x374]
	mov r1, #5
	ldr r0, [r0, #0x374]
	bl Boss3__Action_DecideNextAction
	add r0, r5, #0x1b0
	bl Boss3Stage__CreateHitFXB
	mov r0, #0
	str r0, [sp]
	mov r0, #0xcf
	str r0, [sp, #4]
	sub r1, r0, #0xd0
	ldr r0, [r4, #0x374]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
	mov r0, r5
	bl Boss3Stage__Action_PlayerRebound
	add r0, r4, #0x400
	mov r1, #4
	strh r1, [r0, #0x76]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// a hit on the weak point of an arm waiting by the ink
NONMATCH_FUNC void Boss3Arm__OnHitWeakpoint_InkArm(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;
Boss3Arm *arm  = (Boss3Arm *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

Boss3__CountDryHit(arm->stage->boss, TRUE);
Boss3Arm__SetAction(arm, 14);
Boss3Stage__CreateHitFXB(&player->aniPlayerModel.ani.work.translation);
PlayHandleStageSfx(arm->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TODOME_HIT + 1);
Boss3Stage__Action_PlayerRebound(player);
arm->hitCooldown = 4;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	ldr r5, [r0, #0x1c]
	ldr r4, [r1, #0x1c]
	ldrh r0, [r5, #0]
	cmp r0, #1
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x374]
	mov r1, #1
	ldr r0, [r0, #0x374]
	bl Boss3__CountDryHit
	mov r0, r4
	mov r1, #0xe
	bl Boss3Arm__SetAction
	add r0, r5, #0x1b0
	bl Boss3Stage__CreateHitFXB
	mov r0, #0
	str r0, [sp]
	mov r0, #0xcf
	str r0, [sp, #4]
	sub r1, r0, #0xd0
	ldr r0, [r4, #0x374]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
	mov r0, r5
	bl Boss3Stage__Action_PlayerRebound
	add r0, r4, #0x400
	mov r1, #4
	strh r1, [r0, #0x76]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// a hit on the weak point of a sweeping arm
NONMATCH_FUNC void Boss3Arm__OnHitWeakpoint_Sweep(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;
Boss3Arm *arm  = (Boss3Arm *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

Boss3__CountDryHit(arm->stage->boss, TRUE);
Boss3Arm__Action_SweepHit(arm);
Boss3Stage__CreateHitFXB(&player->aniPlayerModel.ani.work.translation);
PlayHandleStageSfx(arm->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TODOME_HIT + 1);
Boss3Stage__Action_PlayerKnockbackLow(player);
arm->hitCooldown = 4;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	ldr r5, [r0, #0x1c]
	ldr r4, [r1, #0x1c]
	ldrh r0, [r5, #0]
	cmp r0, #1
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x374]
	mov r1, #1
	ldr r0, [r0, #0x374]
	bl Boss3__CountDryHit
	mov r0, r4
	bl Boss3Arm__Action_SweepHit
	add r0, r5, #0x1b0
	bl Boss3Stage__CreateHitFXB
	mov r0, #0
	str r0, [sp]
	mov r0, #0xcf
	str r0, [sp, #4]
	sub r1, r0, #0xd0
	ldr r0, [r4, #0x374]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
	mov r0, r5
	bl Boss3Stage__Action_PlayerKnockbackLow
	add r0, r4, #0x400
	mov r1, #4
	strh r1, [r0, #0x76]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// the arm is solid: pushes the player out of it, unless he is moving away
NONMATCH_FUNC void Boss3Arm__OnDefend_Solid(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

fx32 velX;
if (player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES)
    velX = player->objWork.velocity.x;
else
    velX = player->objWork.groundVel;

fx32 armX    = rect2->parent->position.x + (rect2->rect.pos.x << 12);
fx32 playerX = player->objWork.position.x + (rect1->rect.pos.x << 12);

if (armX < playerX)
{
    if (velX > 0)
        return;
    player->objWork.flow.x = armX + (rect2->rect.right << 12) - (rect1->rect.left << 12) - playerX;
}
else
{
    if (velX < 0)
        return;
    player->objWork.flow.x = armX + (rect2->rect.left << 12) - (rect1->rect.right << 12) - playerX;
}

player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL;
player->objWork.velocity.x = 0;
player->objWork.velocity.z = 0;
player->objWork.groundVel  = 0;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r2, [r0, #0x1c]
	ldrh r3, [r2, #0]
	cmp r3, #1
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r3, [r2, #0x1c]
	ldr r4, [r1, #0xc]
	tst r3, #0x8000
	ldr r3, [r1, #0x1c]
	ldr ip, [r2, #0x44]
	ldr lr, [r3, #0x44]
	ldr r3, [r0, #0xc]
	ldrne r5, [r2, #0x98]
	add r4, lr, r4, lsl #12
	add ip, ip, r3, lsl #12
	ldreq r5, [r2, #0xc8]
	cmp r4, ip
	bge _02168DF4
	cmp r5, #0
	ldmgtia sp!, {r3, r4, r5, pc}
	ldrsh r3, [r1, #6]
	ldrsh r1, [r0, #0]
	mov r0, #0
	add r3, r4, r3, lsl #12
	sub r1, r3, r1, lsl #12
	sub r1, r1, ip
	str r1, [r2, #0xb0]
	ldr r1, [r2, #0x1c]
	orr r1, r1, #4
	str r1, [r2, #0x1c]
	str r0, [r2, #0x98]
	str r0, [r2, #0xa0]
	str r0, [r2, #0xc8]
	ldmia sp!, {r3, r4, r5, pc}
_02168DF4:
	cmp r5, #0
	ldmltia sp!, {r3, r4, r5, pc}
	ldrsh r3, [r1, #0]
	ldrsh r1, [r0, #6]
	mov r0, #0
	add r3, r4, r3, lsl #12
	sub r1, r3, r1, lsl #12
	sub r1, r1, ip
	str r1, [r2, #0xb0]
	ldr r1, [r2, #0x1c]
	orr r1, r1, #4
	str r1, [r2, #0x1c]
	str r0, [r2, #0x98]
	str r0, [r2, #0xa0]
	str r0, [r2, #0xc8]
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// the arm is solid: pushes the player out of it
NONMATCH_FUNC void Boss3Arm__OnDefend_SolidAlways(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

fx32 armX    = rect2->parent->position.x + (rect2->rect.pos.x << 12);
fx32 playerX = player->objWork.position.x + (rect1->rect.pos.x << 12);

if (armX < playerX)
{
    player->objWork.flow.x = armX + (rect2->rect.right << 12) - (rect1->rect.left << 12) - playerX;
}
else
{
    player->objWork.flow.x = armX + (rect2->rect.left << 12) - (rect1->rect.right << 12) - playerX;
}

player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL;
player->objWork.velocity.x = 0;
player->objWork.velocity.z = 0;
player->objWork.groundVel  = 0;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r2, [r0, #0x1c]
	ldrh r3, [r2, #0]
	cmp r3, #1
	ldmneia sp!, {r4, pc}
	ldr r3, [r1, #0x1c]
	ldr r4, [r1, #0xc]
	ldr lr, [r3, #0x44]
	ldr ip, [r2, #0x44]
	ldr r3, [r0, #0xc]
	add r4, lr, r4, lsl #12
	add ip, ip, r3, lsl #12
	cmp r4, ip
	bge _02168EA4
	ldrsh r3, [r1, #6]
	ldrsh r1, [r0, #0]
	mov r0, #0
	add r3, r4, r3, lsl #12
	sub r1, r3, r1, lsl #12
	sub r1, r1, ip
	str r1, [r2, #0xb0]
	ldr r1, [r2, #0x1c]
	orr r1, r1, #4
	str r1, [r2, #0x1c]
	str r0, [r2, #0x98]
	str r0, [r2, #0xa0]
	str r0, [r2, #0xc8]
	ldmia sp!, {r4, pc}
_02168EA4:
	ldrsh r3, [r1, #0]
	ldrsh r1, [r0, #6]
	mov r0, #0
	add r3, r4, r3, lsl #12
	sub r1, r3, r1, lsl #12
	sub r1, r1, ip
	str r1, [r2, #0xb0]
	ldr r1, [r2, #0x1c]
	orr r1, r1, #4
	str r1, [r2, #0x1c]
	str r0, [r2, #0x98]
	str r0, [r2, #0xa0]
	str r0, [r2, #0xc8]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the arm catches the player
NONMATCH_FUNC void Boss3Arm__OnDefend_Grab(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;
Boss3Arm *arm  = (Boss3Arm *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

arm->grabOffsetX = player->objWork.position.x - (arm->gameWork.objWork.position.x + (rect2->rect.pos.x << 12));
arm->grabOffsetY = player->objWork.position.y - (0 - arm->mtxHand.m[3][1]);
arm->hasGrabbed = 1;
arm->grabbed   = player;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr ip, [r0, #0x1c]
	ldr lr, [r1, #0x1c]
	ldrh r0, [ip]
	cmp r0, #1
	ldmneia sp!, {r3, pc}
	ldr r1, [r1, #0xc]
	ldr r0, [lr, #0x44]
	ldr r3, [lr, #0x4c4]
	ldr r2, [ip, #0x44]
	add r0, r0, r1, lsl #12
	sub r0, r2, r0
	str r0, [lr, #0x48c]
	ldr r0, [ip, #0x48]
	rsb r1, r3, #0
	sub r0, r0, r1
	str r0, [lr, #0x490]
	mov r0, #1
	str r0, [lr, #0x488]
	str ip, [lr, #0x480]
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

#ifdef NON_MATCHING
// what an arm does when it is hit, by what it is doing: for each of its colliders
static const OBS_RECT_ON_DEF Boss3__armHandlers[][3] = {
    { Boss3Arm__OnDefend_Regular, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnDefend_Regular, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnHit_Deflect, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnHit_Spinning, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnHit_Deflect, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnHit_Slam, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnHit_Slam, NULL, Boss3Arm__OnDefend_SolidAlways },
    { Boss3Arm__OnHit_Slam, NULL, Boss3Arm__OnDefend_SolidAlways },
    { Boss3Arm__OnHit_Deflect, NULL, NULL },
    { Boss3Arm__OnHit_InkArm, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnHit_Deflect, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnHit_Sweep, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnHit_Deflect, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnHit_Finisher, NULL, Boss3Arm__OnDefend_Solid },
};
// the same while the weak point shows
static const OBS_RECT_ON_DEF Boss3__weakpointHandlers[][3] = {
    { Boss3Arm__OnDefend_Weakpoint, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnDefend_Weakpoint, NULL, Boss3Arm__OnDefend_Solid },
    { NULL, NULL, NULL },
    { Boss3Arm__OnHitWeakpoint_Raised, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnHitWeakpoint_Raised, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnHitWeakpoint_Spinning, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnHitWeakpoint_Spinning, NULL, Boss3Arm__OnDefend_SolidAlways },
    { Boss3Arm__OnHitWeakpoint_Spinning, NULL, Boss3Arm__OnDefend_Grab },
    { Boss3Arm__OnHitWeakpoint_Spinning, NULL, NULL },
    { Boss3Arm__OnHitWeakpoint_InkArm, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnHitWeakpoint_InkArm, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnHitWeakpoint_Sweep, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnHitWeakpoint_Sweep, NULL, Boss3Arm__OnDefend_Solid },
    { Boss3Arm__OnHitWeakpoint_InkArm, NULL, Boss3Arm__OnDefend_Solid },
};
OBS_RECT_ON_DEF (*Boss3__armHitHandlers[4])[3] = {
    (OBS_RECT_ON_DEF(*)[3])Boss3__armHandlers,
    (OBS_RECT_ON_DEF(*)[3])Boss3__weakpointHandlers,
    (OBS_RECT_ON_DEF(*)[3])Boss3__weakpointHandlers,
    (OBS_RECT_ON_DEF(*)[3])Boss3__weakpointHandlers,
};
#else
NOT_DECOMPILED OBS_RECT_ON_DEF (*Boss3__armHitHandlers[4])[3];
NOT_DECOMPILED void *Boss3__armHandlers;
NOT_DECOMPILED void *Boss3__weakpointHandlers;
#endif

// sets the arm's answers to hits for what it is doing
NONMATCH_FUNC void Boss3Arm__SetHitHandlers(Boss3Arm *work, s32 kind)
{
#ifdef NON_MATCHING
for (s32 i = 0; i < 3; i++)
{
    OBS_RECT_ON_DEF onDefend = Boss3__armHitHandlers[work->armNumber][kind][i];
    if (onDefend != NULL)
        work->gameWork.colliders[i].onDefend = onDefend;

    work->gameWork.colliders[i].flag &= ~(OBS_RECT_WORK_FLAG_SYS_WILL_DEF_THIS_FRAME | OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME);
}
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov r2, #0xc
	mul ip, r1, r2
	ldr r3, =Boss3__armHitHandlers
	mov lr, #0
_02168F44:
	ldr r1, [r0, #0x380]
	ldr r1, [r3, r1, lsl #2]
	add r1, ip, r1
	ldr r2, [r1, lr, lsl #2]
	cmp r2, #0
	addne r1, r0, lr, lsl #6
	strne r2, [r1, #0x23c]
	add r2, r0, lr, lsl #6
	ldr r1, [r2, #0x230]
	add lr, lr, #1
	bic r1, r1, #0x300
	str r1, [r2, #0x230]
	cmp lr, #3
	blt _02168F44
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// gives the arm its next action
NONMATCH_FUNC void Boss3Arm__SetAction(Boss3Arm *work, s32 action)
{
#ifdef NON_MATCHING
work->actionState = action;

switch (action)
{
    case 0:
        work->stateArm = Boss3Arm__ArmState_Hidden;
        break;

    case 1:
        work->stateArm = Boss3Arm__ArmState_Rise;
        break;

    case 2:
        work->stateArm = Boss3Arm__ArmState_InitLie;
        break;

    case 3:
        work->stateArm = Boss3Arm__ArmState_InitStuck;
        break;

    case 4:
        work->stateArm = Boss3Arm__ArmState_StartHitSink;
        break;

    case 5:
        work->stateArm = Boss3Arm__ArmState_SpinRise;
        break;

    case 6:
        work->stateArm = Boss3Arm__ArmState_SpinUnderwater;
        break;

    case 7:
        work->stateArm = Boss3Arm__ArmState_InitHold;
        break;

    case 8:
        work->stateArm = Boss3Arm__ArmState_PairRise;
        break;

    case 9:
        work->stateArm = Boss3Arm__ArmState_PairHit;
        break;

    case 10:
        work->stateArm = Boss3Arm__ArmState_PairPart;
        break;

    case 11:
        work->stateArm = Boss3Arm__ArmState_InkRise;
        break;

    case 12:
        work->stateArm = Boss3Arm__ArmState_InitInkLie;
        break;

    case 13:
        work->stateArm = Boss3Arm__ArmState_InitInkStuck;
        break;

    case 14:
        work->stateArm = Boss3Arm__ArmState_StartInkHitSink;
        break;

    case 15:
        work->stateArm = Boss3Arm__ArmState_Hidden;
        break;

    case 16:
        work->stateArm = Boss3Arm__ArmState_Rise;
        break;

    case 17:
        work->stateArm = Boss3Arm__ArmState_SweepRise;
        break;

    case 18:
        work->stateArm = Boss3Arm__ArmState_InitSweepHit;
        break;

    case 19:
        work->stateArm = Boss3Arm__ArmState_InitSweepGone;
        break;

    case 20:
        work->stateArm = Boss3Arm__ArmState_InitSweepDone;
        break;

    case 21:
        work->stateArm = Boss3Arm__ArmState_LastRise;
        break;

    case 22:
        work->stateArm = Boss3Arm__ArmState_InitLastLie;
        break;

}

work->stateArm(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	str r1, [r0, #0x37c]
	cmp r1, #0x16
	addls pc, pc, r1, lsl #2
	b _02169104
_02168F98: // jump table
	b _02168FF4 // case 0
	b _02169000 // case 1
	b _0216900C // case 2
	b _02169018 // case 3
	b _02169024 // case 4
	b _02169030 // case 5
	b _0216903C // case 6
	b _02169048 // case 7
	b _02169054 // case 8
	b _02169060 // case 9
	b _0216906C // case 10
	b _02169078 // case 11
	b _02169084 // case 12
	b _02169090 // case 13
	b _0216909C // case 14
	b _021690A8 // case 15
	b _021690B4 // case 16
	b _021690C0 // case 17
	b _021690CC // case 18
	b _021690D8 // case 19
	b _021690E4 // case 20
	b _021690F0 // case 21
	b _021690FC // case 22
_02168FF4:
	ldr r1, =Boss3Arm__ArmState_Hidden
	str r1, [r0, #0x378]
	b _02169104
_02169000:
	ldr r1, =Boss3Arm__ArmState_Rise
	str r1, [r0, #0x378]
	b _02169104
_0216900C:
	ldr r1, =Boss3Arm__ArmState_InitLie
	str r1, [r0, #0x378]
	b _02169104
_02169018:
	ldr r1, =Boss3Arm__ArmState_InitStuck
	str r1, [r0, #0x378]
	b _02169104
_02169024:
	ldr r1, =Boss3Arm__ArmState_StartHitSink
	str r1, [r0, #0x378]
	b _02169104
_02169030:
	ldr r1, =Boss3Arm__ArmState_SpinRise
	str r1, [r0, #0x378]
	b _02169104
_0216903C:
	ldr r1, =Boss3Arm__ArmState_SpinUnderwater
	str r1, [r0, #0x378]
	b _02169104
_02169048:
	ldr r1, =Boss3Arm__ArmState_InitHold
	str r1, [r0, #0x378]
	b _02169104
_02169054:
	ldr r1, =Boss3Arm__ArmState_PairRise
	str r1, [r0, #0x378]
	b _02169104
_02169060:
	ldr r1, =Boss3Arm__ArmState_PairHit
	str r1, [r0, #0x378]
	b _02169104
_0216906C:
	ldr r1, =Boss3Arm__ArmState_PairPart
	str r1, [r0, #0x378]
	b _02169104
_02169078:
	ldr r1, =Boss3Arm__ArmState_InkRise
	str r1, [r0, #0x378]
	b _02169104
_02169084:
	ldr r1, =Boss3Arm__ArmState_InitInkLie
	str r1, [r0, #0x378]
	b _02169104
_02169090:
	ldr r1, =Boss3Arm__ArmState_InitInkStuck
	str r1, [r0, #0x378]
	b _02169104
_0216909C:
	ldr r1, =Boss3Arm__ArmState_StartInkHitSink
	str r1, [r0, #0x378]
	b _02169104
_021690A8:
	ldr r1, =Boss3Arm__ArmState_Hidden
	str r1, [r0, #0x378]
	b _02169104
_021690B4:
	ldr r1, =Boss3Arm__ArmState_Rise
	str r1, [r0, #0x378]
	b _02169104
_021690C0:
	ldr r1, =Boss3Arm__ArmState_SweepRise
	str r1, [r0, #0x378]
	b _02169104
_021690CC:
	ldr r1, =Boss3Arm__ArmState_InitSweepHit
	str r1, [r0, #0x378]
	b _02169104
_021690D8:
	ldr r1, =Boss3Arm__ArmState_InitSweepGone
	str r1, [r0, #0x378]
	b _02169104
_021690E4:
	ldr r1, =Boss3Arm__ArmState_InitSweepDone
	str r1, [r0, #0x378]
	b _02169104
_021690F0:
	ldr r1, =Boss3Arm__ArmState_LastRise
	str r1, [r0, #0x378]
	b _02169104
_021690FC:
	ldr r1, =Boss3Arm__ArmState_InitLastLie
	str r1, [r0, #0x378]
_02169104:
	ldr r1, [r0, #0x378]
	blx r1
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// gives the four arms the same action
NONMATCH_FUNC void Boss3Stage__SetArmActions(Boss3Stage *work, s32 action)
{
#ifdef NON_MATCHING
for (s32 i = 0; i < 4; i++)
{
    Boss3Arm__SetAction(work->arms[i], action);
}
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	mov r5, r1
	mov r4, #0
_02169174:
	add r0, r6, r4, lsl #2
	ldr r0, [r0, #0x398]
	mov r1, r5
	bl Boss3Arm__SetAction
	add r4, r4, #1
	cmp r4, #4
	blt _02169174
	ldmia sp!, {r4, r5, r6, pc}

// clang-format on
#endif
}

// the arm under the water, out of the way
NONMATCH_FUNC void Boss3Arm__ArmState_Hidden(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 1, NULL, TRUE);
work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->reach = 0x78000;
work->height = 0x32000;
work->stateArm = Boss3Arm__ArmState_Idle;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r3, #1
	mov r4, r0
	str r3, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	bl BossHelpers__SetAnimation
	ldr r0, [r4, #0x20]
	mov r2, #0x78000
	orr r0, r0, #0x20
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x230]
	mov r1, #0x32000
	bic r0, r0, #4
	str r0, [r4, #0x230]
	ldr r3, [r4, #0x270]
	ldr r0, =Boss3Arm__ArmState_Idle
	bic r3, r3, #4
	str r3, [r4, #0x270]
	ldr r3, [r4, #0x2b0]
	bic r3, r3, #4
	str r3, [r4, #0x2b0]
	str r2, [r4, #0x46c]
	str r1, [r4, #0x470]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// Do nothing
void Boss3Arm__ArmState_Idle(Boss3Arm *work)
{
    // Do nothing
}

// TRUE if no other raised arm is near this angle
NONMATCH_FUNC BOOL Boss3Arm__CheckAngleFree(Boss3Arm *work, u16 angle)
{
#ifdef NON_MATCHING
Boss3Stage *stage = work->stage;

for (s32 i = 0; i < 4; i++)
{
    Boss3Arm *other = stage->arms[i];
    if (work->armNumber != other->armNumber && (u32)(other->actionState - 2) <= 2)
    {
        s32 distance = (s16)((s16)other->angle - (s16)angle);
        if (distance < 0)
            distance = -distance;

        if ((s16)distance < 0xAAA)
            return FALSE;
    }
}

return TRUE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r2, [r0, #0x374]
	mov ip, r1, lsl #0x10
	ldr r0, [r0, #0x380]
	ldr r1, =0x00000AAA
	mov r4, #0
_02169230:
	add r3, r2, r4, lsl #2
	ldr lr, [r3, #0x398]
	ldr r3, [lr, #0x380]
	cmp r0, r3
	beq _02169278
	ldr r3, [lr, #0x37c]
	sub r3, r3, #2
	cmp r3, #2
	bhi _02169278
	add r3, lr, #0x400
	ldrsh r3, [r3, #0x44]
	sub r3, r3, ip, asr #16
	mov r3, r3, lsl #0x10
	movs r3, r3, asr #0x10
	rsbmi r3, r3, #0
	cmp r3, r1
	movlt r0, #0
	ldmltia sp!, {r4, pc}
_02169278:
	add r4, r4, #1
	cmp r4, #4
	blt _02169230
	mov r0, #1
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the turn from this angle to the nearest free place beside another arm, 0 if there is none
NONMATCH_FUNC s32 Boss3Arm__GetTurnToFreeAngle(Boss3Arm *work, u16 angle)
{
#ifdef NON_MATCHING
s32 best = -0x8000;

for (s32 i = 0; i < 4; i++)
{
    Boss3Arm *other = work->stage->arms[i];
    if (work->armNumber != other->armNumber && (u32)(other->actionState - 2) <= 2)
    {
        u16 places[2];
        places[0] = (s16)other->angle + 0xB60;
        places[1] = (s16)other->angle - 0xB60;

        for (s32 p = 0; p < 2; p++)
        {
            s16 turn = (s16)places[p] - (s16)angle;
            if (Boss3Arm__CheckAngleFree(work, places[p]))
            {
                s32 bestSize = best < 0 ? -best : best;
                s32 turnSize = turn < 0 ? -turn : turn;
                if ((u16)turnSize < (u16)bestSize)
                    best = turn;
            }
        }
    }
}

if (best == 0x8000)
    best = 0;

return best;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, lr}
	sub sp, sp, #4
	mov r9, #0x8000
	mov r10, r0
	rsb r9, r9, #0
	mov r4, r1, lsl #0x10
	mov r7, #0
_021692AC:
	ldr r0, [r10, #0x374]
	ldr r1, [r10, #0x380]
	add r0, r0, r7, lsl #2
	ldr r2, [r0, #0x398]
	ldr r0, [r2, #0x380]
	cmp r1, r0
	beq _0216935C
	ldr r0, [r2, #0x37c]
	sub r0, r0, #2
	cmp r0, #2
	bhi _0216935C
	add r0, r2, #0x400
	ldrsh r0, [r0, #0x44]
	mov r8, #0
	add r5, sp, #0
	add r1, r0, #0xb60
	sub r0, r0, #0xb60
	strh r1, [sp]
	strh r0, [sp, #2]
_021692F8:
	mov r0, r8, lsl #1
	ldrh r1, [r5, r0]
	mov r0, r10
	mov r2, r1, lsl #0x10
	mov r2, r2, asr #0x10
	sub r2, r2, r4, asr #16
	mov r2, r2, lsl #0x10
	mov r6, r2, asr #0x10
	bl Boss3Arm__CheckAngleFree
	cmp r0, #0
	beq _02169350
	cmp r9, #0
	rsblt r2, r9, #0
	movge r2, r9
	cmp r6, #0
	rsblt r0, r6, #0
	movge r0, r6
	mov r0, r0, lsl #0x10
	mov r1, r0, lsr #0x10
	mov r0, r2, lsl #0x10
	cmp r1, r0, lsr #16
	movlo r9, r6
_02169350:
	add r8, r8, #1
	cmp r8, #2
	blt _021692F8
_0216935C:
	add r7, r7, #1
	cmp r7, #4
	blt _021692AC
	cmp r9, #0x8000
	moveq r9, #0
	mov r0, r9
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, pc}

// clang-format on
#endif
}

// the arm comes up next to the player
NONMATCH_FUNC void Boss3Arm__ArmState_Rise(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 3, NULL, FALSE);
work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

if (work->stage->boss->isFlooded == 0)
{
    PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_APPEAR);
    Boss3Stage__ProcessSpatialAudio(work->gameWork.objWork.sequencePlayerPtr, work->angle);
}

Boss3Arm__SetHitHandlers(work, 1);

work->angle = BossHelpers__Arena__GetAngle(gPlayer->objWork.position.x, BOSS3_STAGE_START, BOSS3_STAGE_END);
work->angle += work->stage->boss->attackData.word[work->armNumber];

work->move.side = 0;
work->counter      = 0;
work->targetAngle      = 0;
work->turnTimer      = 0;
work->stateArm = Boss3Arm__ArmState_AwaitRise;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #3
	bl BossHelpers__SetAnimation
	ldr r0, [r4, #0x20]
	bic r0, r0, #0x20
	str r0, [r4, #0x20]
	ldr r2, [r4, #0x374]
	ldr r0, [r2, #0x374]
	ldr r0, [r0, #0xa50]
	cmp r0, #0
	bne _021693FC
	mov r1, #0
	mov r0, #0x9f
	str r1, [sp]
	sub r1, r0, #0xa0
	str r0, [sp, #4]
	ldr r0, [r2, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	add r0, r4, #0x400
	ldrh r1, [r0, #0x44]
	ldr r0, [r4, #0x138]
	bl Boss3Stage__ProcessSpatialAudio
_021693FC:
	mov r0, r4
	mov r1, #1
	bl Boss3Arm__SetHitHandlers
	ldr r0, =gPlayer
	ldr r2, =0x006BAA99
	ldr r0, [r0, #0]
	mov r1, #0x40000
	ldr r0, [r0, #0x44]
	bl BossHelpers__Arena__GetAngle
	add r1, r4, #0x400
	strh r0, [r1, #0x44]
	ldr r2, [r4, #0x374]
	ldr r0, [r4, #0x380]
	ldr r2, [r2, #0x374]
	ldrh r3, [r1, #0x44]
	add r0, r2, r0, lsl #2
	ldr r0, [r0, #0xaf0]
	mov r2, #0
	add r0, r3, r0
	strh r0, [r1, #0x44]
	str r2, [r4, #0x478]
	strh r2, [r1, #0x7c]
	strh r2, [r1, #0x7e]
	ldr r0, =Boss3Arm__ArmState_AwaitRise
	strh r2, [r1, #0x80]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits for the arm to be up
NONMATCH_FUNC void Boss3Arm__ArmState_AwaitRise(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
    work->stateArm = Boss3Arm__ArmState_InitRaised;
#else
    // clang-format off
	add r1, r0, #0x500
	ldrh r1, [r1, #0xd8]
	tst r1, #0x8000
	ldrne r1, =Boss3Arm__ArmState_InitRaised
	strne r1, [r0, #0x378]
	bx lr

// clang-format on
#endif
}

// the raised arm
NONMATCH_FUNC void Boss3Arm__ArmState_InitRaised(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 4, NULL, TRUE);
work->stateArm = Boss3Arm__ArmState_Raised;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r2, #1
	mov r4, r0
	str r2, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #4
	bl BossHelpers__SetAnimation
	ldr r0, =Boss3Arm__ArmState_Raised
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// one frame
NONMATCH_FUNC void Boss3Arm__ArmState_Raised(Boss3Arm *work)
{
#ifdef NON_MATCHING
work->stateArm = Boss3Arm__ArmState_InitFollow;
#else
    // clang-format off
	ldr r1, =Boss3Arm__ArmState_InitFollow
	str r1, [r0, #0x378]
	bx lr

// clang-format on
#endif
}

// starts to follow the player
NONMATCH_FUNC void Boss3Arm__ArmState_InitFollow(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 4, NULL, TRUE);
work->turnSpeed = 0;
work->turnTimer = 0x78;
work->stateArm = Boss3Arm__ArmState_Follow;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r2, #1
	mov r4, r0
	str r2, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #4
	bl BossHelpers__SetAnimation
	add r0, r4, #0x400
	mov r1, #0
	strh r1, [r0, #0x46]
	mov r2, #0x78
	ldr r1, =Boss3Arm__ArmState_Follow
	strh r2, [r0, #0x80]
	str r1, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the raised arm follows the player round the ring; the others copy the one that leads
NONMATCH_FUNC void Boss3Arm__ArmState_Follow(Boss3Arm *work)
{
#ifdef NON_MATCHING
Boss3Stage *stage = work->stage;
s32 leader        = stage->boss->armIndex;
s32 diff;

if (leader == work->armNumber)
{
    s16 playerAngle = BossHelpers__Arena__GetAngle(gPlayer->objWork.position.x, BOSS3_STAGE_START, BOSS3_STAGE_END);
    fx32 speed      = (gPlayer->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES) ? gPlayer->objWork.velocity.x : gPlayer->objWork.groundVel;

    // where the player will be some frames later, as an angle
    fx32 ahead = FX_Mul(speed, Boss3Stage__GetArmAimLead(work->stage));
    s32 target = playerAngle + (s16)(FX_Mul(ahead, 0x38E000) >> 12);
    s32 turn;

    if (Boss3Arm__CheckAngleFree(work, target))
        turn = 0;
    else
        turn = Boss3Arm__GetTurnToFreeAngle(work, target);

    if (work->turnTimer != 0 || !Boss3Arm__CheckAngleFree(work, target))
    {
        if (work->turnTimer != 0)
            work->turnTimer--;

        work->targetAngle = turn + target;
    }
}
else
{
    work->targetAngle = stage->arms[leader]->targetAngle;
    work->targetAngle += work->stage->boss->attackData.word[work->armNumber] - work->stage->boss->attackData.word[work->stage->boss->armIndex];
}

diff = (s16)work->angle - (s16)work->targetAngle;
s32 size = diff < 0 ? -diff : diff;
if (size > 0xB6)
    work->move.side = 1;

if (work->stage->boss->armIndex == work->armNumber)
{
    s32 size2 = diff < 0 ? -diff : diff;
    if (size2 <= 0x16C && work->stage->boss->armReady == FALSE)
    {
        work->stage->boss->armDelay  = 0;
        work->stage->boss->armReady = TRUE;
    }
}

if (work->move.side != 0 && work->counter == 0)
    work->counter++;

if (work->counter == 0)
    return;

work->turnSpeed = BossHelpers__Math__Func_2039360(work->angle, work->targetAngle, work->turnSpeed, 5, 0x22, 0x280, 0);

if (diff < 0)
    diff = -diff;

work->angle += (s16)work->turnSpeed;

if (diff < 0xB6)
{
    work->move.side = 0;
    work->counter      = 0;
}
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r6, r0
	ldr r2, [r6, #0x374]
	ldr r0, [r6, #0x380]
	ldr r1, [r2, #0x374]
	ldr r1, [r1, #0xae0]
	cmp r1, r0
	bne _02169668
	ldr r0, =gPlayer
	ldr r2, =0x006BAA99
	ldr r0, [r0, #0]
	mov r1, #0x40000
	ldr r0, [r0, #0x44]
	bl BossHelpers__Arena__GetAngle
	ldr r1, =gPlayer
	mov r4, r0
	ldr r1, [r1, #0]
	ldr r0, [r1, #0x1c]
	tst r0, #0x8000
	ldrne r5, [r1, #0x98]
	ldr r0, [r6, #0x374]
	ldreq r5, [r1, #0xc8]
	bl Boss3Stage__GetArmAimLead
	smull r1, r0, r5, r0
	adds r1, r1, #0x800
	mov r2, r1, lsr #0xc
	adc r0, r0, #0
	orr r2, r2, r0, lsl #20
	ldr r0, =0x0038E000
	mov r1, #0
	umull r5, r3, r2, r0
	mla r3, r2, r1, r3
	mov r1, r2, asr #0x1f
	mla r3, r1, r0, r3
	adds r5, r5, #0x800
	adc r0, r3, #0
	mov r1, r5, lsr #0xc
	orr r1, r1, r0, lsl #20
	mov r1, r1, lsl #4
	mov r0, r4, lsl #0x10
	mov r1, r1, asr #0x10
	add r4, r1, r0, asr #16
	mov r1, r4, lsl #0x10
	mov r0, r6
	mov r1, r1, lsr #0x10
	bl Boss3Arm__CheckAngleFree
	cmp r0, #0
	movne r5, #0
	bne _0216961C
	mov r1, r4, lsl #0x10
	mov r0, r6
	mov r1, r1, lsr #0x10
	bl Boss3Arm__GetTurnToFreeAngle
	mov r5, r0
_0216961C:
	add r0, r6, #0x400
	ldrh r0, [r0, #0x80]
	cmp r0, #0
	bne _02169644
	mov r1, r4, lsl #0x10
	mov r0, r6
	mov r1, r1, lsr #0x10
	bl Boss3Arm__CheckAngleFree
	cmp r0, #0
	bne _021696AC
_02169644:
	add r0, r6, #0x400
	ldrh r1, [r0, #0x80]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x80]
	add r1, r5, r4
	add r0, r6, #0x400
	strh r1, [r0, #0x7e]
	b _021696AC
_02169668:
	add r0, r2, r1, lsl #2
	ldr r0, [r0, #0x398]
	add r1, r6, #0x400
	add r0, r0, #0x400
	ldrh r4, [r0, #0x7e]
	strh r4, [r1, #0x7e]
	ldr r0, [r6, #0x374]
	ldr r2, [r6, #0x380]
	ldr r3, [r0, #0x374]
	ldr r0, [r3, #0xae0]
	add r2, r3, r2, lsl #2
	add r0, r3, r0, lsl #2
	ldr r2, [r2, #0xaf0]
	ldr r0, [r0, #0xaf0]
	sub r0, r2, r0
	add r0, r4, r0
	strh r0, [r1, #0x7e]
_021696AC:
	add r0, r6, #0x400
	ldrsh r1, [r0, #0x44]
	ldrsh r0, [r0, #0x7e]
	subs r4, r1, r0
	rsbmi r0, r4, #0
	movpl r0, r4
	cmp r0, #0xb6
	movgt r0, #1
	strgt r0, [r6, #0x478]
	ldr r1, [r6, #0x374]
	ldr r0, [r6, #0x380]
	ldr r2, [r1, #0x374]
	ldr r1, [r2, #0xae0]
	cmp r1, r0
	bne _02169720
	cmp r4, #0
	rsblt r0, r4, #0
	movge r0, r4
	cmp r0, #0x16c
	bgt _02169720
	ldr r0, [r2, #0xb00]
	cmp r0, #0
	bne _02169720
	mov r0, #0
	str r0, [r2, #0xb04]
	ldr r0, [r6, #0x374]
	mov r1, #1
	ldr r0, [r0, #0x374]
	str r1, [r0, #0xb00]
_02169720:
	ldr r0, [r6, #0x478]
	cmp r0, #0
	beq _02169740
	add r0, r6, #0x400
	ldrh r1, [r0, #0x7c]
	cmp r1, #0
	addeq r1, r1, #1
	streqh r1, [r0, #0x7c]
_02169740:
	add r2, r6, #0x400
	ldrh r0, [r2, #0x7c]
	cmp r0, #0
	addeq sp, sp, #0xc
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	mov r0, #0x22
	str r0, [sp]
	mov r0, #0x280
	str r0, [sp, #4]
	mov r0, #0
	str r0, [sp, #8]
	ldrh r0, [r2, #0x44]
	ldrh r1, [r2, #0x7e]
	ldrsh r2, [r2, #0x46]
	mov r3, #5
	bl BossHelpers__Math__Func_2039360
	add r1, r6, #0x400
	strh r0, [r1, #0x46]
	cmp r4, #0
	rsblt r4, r4, #0
	cmp r4, #0xb6
	ldrh r2, [r1, #0x44]
	ldrsh r0, [r1, #0x46]
	addge sp, sp, #0xc
	add r0, r2, r0
	strh r0, [r1, #0x44]
	ldmgeia sp!, {r3, r4, r5, r6, pc}
	mov r1, #0
	str r1, [r6, #0x478]
	add r0, r6, #0x400
	strh r1, [r0, #0x7c]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}

// clang-format on
#endif
}

// strikes if no other arm is in the way
NONMATCH_FUNC BOOL Boss3Arm__TryStrike(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (Boss3Arm__CheckAngleFree(work, work->angle))
{
    work->stateArm = Boss3Arm__ArmState_StartStrike;
    return TRUE;
}

return FALSE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x400
	ldrh r1, [r1, #0x44]
	bl Boss3Arm__CheckAngleFree
	cmp r0, #0
	ldrne r1, =Boss3Arm__ArmState_StartStrike
	moveq r0, #0
	movne r0, #1
	strne r1, [r4, #0x378]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// starts the strike, slower in the water
NONMATCH_FUNC void Boss3Arm__ArmState_StartStrike(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 5, NULL, FALSE);
work->aniArm.speed[B3D_ANIM_JOINT_ANIM] = work->stage->boss->isFlooded == TRUE ? FLOAT_TO_FX32(0.5) : FLOAT_TO_FX32(1.0);
work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_Strike;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #5
	bl BossHelpers__SetAnimation
	ldr r0, [r4, #0x374]
	ldr r0, [r0, #0x374]
	ldr r0, [r0, #0xa50]
	cmp r0, #1
	moveq r0, #0x800
	movne r0, #0x1000
	str r0, [r4, #0x5e8]
	ldr r1, [r4, #0x270]
	ldr r0, =Boss3Arm__ArmState_Strike
	orr r1, r1, #4
	str r1, [r4, #0x270]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the strike: the arm reaches out
NONMATCH_FUNC void Boss3Arm__ArmState_Strike(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (work->reach < 0xAA000)
    work->reach += 0x5000;

if ((work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

work->stage->boss->flags &= ~4;
PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_ATTACK);
Boss3Stage__ProcessSpatialAudio(work->gameWork.objWork.sequencePlayerPtr, work->angle);
Boss3Arm__SetAction(work, 2);
work->aniArm.speed[B3D_ANIM_JOINT_ANIM] = FLOAT_TO_FX32(1.0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x46c]
	cmp r0, #0xaa000
	addlt r0, r0, #0x5000
	strlt r0, [r4, #0x46c]
	add r0, r4, #0x500
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	ldr r0, [r4, #0x374]
	mov r3, #0xa0
	ldr r0, [r0, #0x374]
	sub r1, r3, #0xa1
	add r0, r0, #0xa00
	ldrh lr, [r0, #0xda]
	mov ip, #0
	mov r2, r1
	bic lr, lr, #4
	strh lr, [r0, #0xda]
	str ip, [sp]
	str r3, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r3, r1
	bl PlaySfxEx
	add r0, r4, #0x400
	ldrh r1, [r0, #0x44]
	ldr r0, [r4, #0x138]
	bl Boss3Stage__ProcessSpatialAudio
	mov r0, r4
	mov r1, #2
	bl Boss3Arm__SetAction
	mov r0, #0x1000
	str r0, [r4, #0x5e8]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the arm lies where it struck
NONMATCH_FUNC void Boss3Arm__ArmState_InitLie(Boss3Arm *work)
{
#ifdef NON_MATCHING
work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_StartLie;
#else
    // clang-format off
	ldr r2, [r0, #0x230]
	ldr r1, =Boss3Arm__ArmState_StartLie
	orr r2, r2, #4
	str r2, [r0, #0x230]
	ldr r2, [r0, #0x270]
	bic r2, r2, #4
	str r2, [r0, #0x270]
	ldr r2, [r0, #0x2b0]
	orr r2, r2, #4
	str r2, [r0, #0x2b0]
	str r1, [r0, #0x378]
	bx lr

// clang-format on
#endif
}

// lies
NONMATCH_FUNC void Boss3Arm__ArmState_StartLie(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 6, NULL, TRUE);
work->stateArm = Boss3Arm__ArmState_Lie;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r2, #1
	mov r4, r0
	str r2, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #6
	bl BossHelpers__SetAnimation
	ldr r0, =Boss3Arm__ArmState_Lie
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// Do nothing
void Boss3Arm__ArmState_Lie(Boss3Arm *work)
{
    // Do nothing
}

// goes back down
NONMATCH_FUNC void Boss3Arm__ArmState_StartSink(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 7, NULL, FALSE);
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_Sink;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #7
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_Sink
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	bic r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	bic r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// under the water again
NONMATCH_FUNC void Boss3Arm__ArmState_Sink(Boss3Arm *work)
{
#ifdef NON_MATCHING
if ((work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

Boss3Arm__SetAction(work, 0);

if (work->stage->boss->isFlooded)
    return;

PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_ESCAPE);
Boss3Stage__ProcessSpatialAudio(work->gameWork.objWork.sequencePlayerPtr, work->angle);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r1, r4, #0x500
	ldrh r1, [r1, #0xd8]
	tst r1, #0x8000
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r1, #0
	bl Boss3Arm__SetAction
	ldr r2, [r4, #0x374]
	ldr r0, [r2, #0x374]
	ldr r0, [r0, #0xa50]
	cmp r0, #0
	addne sp, sp, #8
	ldmneia sp!, {r4, pc}
	mov r1, #0
	mov r0, #0xa3
	str r1, [sp]
	sub r1, r0, #0xa4
	str r0, [sp, #4]
	ldr r0, [r2, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	add r0, r4, #0x400
	ldrh r1, [r0, #0x44]
	ldr r0, [r4, #0x138]
	bl Boss3Stage__ProcessSpatialAudio
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// goes back down after a hit
NONMATCH_FUNC void Boss3Arm__ArmState_StartHitSink(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 8, NULL, FALSE);
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_HitSink;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #8
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_HitSink
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	bic r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	bic r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// under the water again
NONMATCH_FUNC void Boss3Arm__ArmState_HitSink(Boss3Arm *work)
{
#ifdef NON_MATCHING
if ((work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

if (work->stage->boss->isFlooded == 0)
{
    PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_ESCAPE);
    Boss3Stage__ProcessSpatialAudio(work->gameWork.objWork.sequencePlayerPtr, work->angle);
}

Boss3Arm__SetAction(work, 0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r0, r4, #0x500
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	ldr r2, [r4, #0x374]
	ldr r0, [r2, #0x374]
	ldr r0, [r0, #0xa50]
	cmp r0, #0
	bne _02169B28
	mov r1, #0
	mov r0, #0xa3
	str r1, [sp]
	sub r1, r0, #0xa4
	str r0, [sp, #4]
	ldr r0, [r2, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	add r0, r4, #0x400
	ldrh r1, [r0, #0x44]
	ldr r0, [r4, #0x138]
	bl Boss3Stage__ProcessSpatialAudio
_02169B28:
	mov r0, r4
	mov r1, #0
	bl Boss3Arm__SetAction
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the arm is stuck and can be hit for three seconds
NONMATCH_FUNC void Boss3Arm__ArmState_InitStuck(Boss3Arm *work)
{
#ifdef NON_MATCHING
work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] |= ANIMATORMDL_FLAG_STOPPED;
work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_ENABLED;
Boss3Arm__SetHitHandlers(work, 2);
work->stuckTimer = 180;
work->stateArm = Boss3Arm__ArmState_Stuck;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r2, r4, #0x500
	ldrh r3, [r2, #0xd8]
	mov r1, #2
	orr r3, r3, #1
	strh r3, [r2, #0xd8]
	ldr r2, [r4, #0x230]
	orr r2, r2, #4
	str r2, [r4, #0x230]
	ldr r2, [r4, #0x270]
	bic r2, r2, #4
	str r2, [r4, #0x270]
	ldr r2, [r4, #0x2b0]
	orr r2, r2, #4
	str r2, [r4, #0x2b0]
	bl Boss3Arm__SetHitHandlers
	add r0, r4, #0x400
	mov r2, #0xb4
	ldr r1, =Boss3Arm__ArmState_Stuck
	strh r2, [r0, #0x74]
	str r1, [r4, #0x378]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// gets loose
NONMATCH_FUNC void Boss3Arm__ArmState_Stuck(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (work->stuckTimer != 0)
    work->stuckTimer--;

if (work->stuckTimer != 0)
    return;

Boss3Arm__SetAction(work, 4);
Boss3Arm__SetHitHandlers(work, 1);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x400
	ldrh r1, [r0, #0x74]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x74]
	add r0, r4, #0x400
	ldrh r0, [r0, #0x74]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	mov r1, #4
	bl Boss3Arm__SetAction
	mov r0, r4
	mov r1, #1
	bl Boss3Arm__SetHitHandlers
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// turns the arm round the ring, faster each frame
NONMATCH_FUNC void Boss3Arm__AccelerateSpin(Boss3Arm *work)
{
#ifdef NON_MATCHING
work->angle += work->move.spin.speed;
work->move.spin.speed += 5;
if (work->move.spin.speed > work->move.spin.max)
    work->move.spin.speed = work->move.spin.max;
#else
    // clang-format off
	add r0, r0, #0x400
	ldrh r2, [r0, #0x44]
	ldrh r1, [r0, #0x78]
	add r1, r2, r1
	strh r1, [r0, #0x44]
	ldrh r1, [r0, #0x78]
	add r1, r1, #5
	strh r1, [r0, #0x78]
	ldrh r2, [r0, #0x7a]
	ldrh r1, [r0, #0x78]
	cmp r1, r2
	strhih r2, [r0, #0x78]
	bx lr

// clang-format on
#endif
}

// the arm comes up to spin round the ring
NONMATCH_FUNC void Boss3Arm__ArmState_SpinRise(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 9, NULL, FALSE);
work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_ENABLED;
Boss3Arm__SetHitHandlers(work, 3);

work->angle = BossHelpers__Arena__GetAngle(gPlayer->objWork.position.x, BOSS3_STAGE_START, BOSS3_STAGE_END);
work->angle += Boss3__spinStartAngles[work->armNumber];
work->move.spin.speed = 0;
work->counter           = 0;
work->move.spin.max   = Boss3Stage__GetSpinSpeed(work->stage);

PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_APPEAR);
Boss3Stage__ProcessSpatialAudio(work->gameWork.objWork.sequencePlayerPtr, work->angle);
work->stateArm = Boss3Arm__ArmState_AwaitSpinRise;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #9
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x20]
	mov r0, r4
	bic r1, r1, #0x20
	str r1, [r4, #0x20]
	ldr r2, [r4, #0x230]
	mov r1, #3
	bic r2, r2, #4
	str r2, [r4, #0x230]
	ldr r2, [r4, #0x270]
	bic r2, r2, #4
	str r2, [r4, #0x270]
	ldr r2, [r4, #0x2b0]
	orr r2, r2, #4
	str r2, [r4, #0x2b0]
	bl Boss3Arm__SetHitHandlers
	ldr r0, =gPlayer
	ldr r2, =0x006BAA99
	ldr r0, [r0, #0]
	mov r1, #0x40000
	ldr r0, [r0, #0x44]
	bl BossHelpers__Arena__GetAngle
	add r1, r4, #0x400
	strh r0, [r1, #0x44]
	ldrh r3, [r1, #0x44]
	ldr r2, [r4, #0x380]
	ldr r0, =Boss3__spinStartAngles
	mov r2, r2, lsl #1
	ldrh r2, [r0, r2]
	mov r0, #0
	add r2, r3, r2
	strh r2, [r1, #0x44]
	strh r0, [r1, #0x78]
	strh r0, [r1, #0x7c]
	ldr r0, [r4, #0x374]
	bl Boss3Stage__GetSpinSpeed
	add r1, r4, #0x400
	strh r0, [r1, #0x7a]
	mov r0, #0
	str r0, [sp]
	mov r0, #0x9f
	str r0, [sp, #4]
	sub r1, r0, #0xa0
	ldr r0, [r4, #0x374]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
	ldr r0, [r4, #0x138]
	add r1, r4, #0x400
	ldrh r1, [r1, #0x44]
	bl Boss3Stage__ProcessSpatialAudio
	ldr r0, =Boss3Arm__ArmState_AwaitSpinRise
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits for the arm to be up
NONMATCH_FUNC void Boss3Arm__ArmState_AwaitSpinRise(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
    work->stateArm = Boss3Arm__ArmState_StartSpin;
#else
    // clang-format off
	add r1, r0, #0x500
	ldrh r1, [r1, #0xd8]
	tst r1, #0x8000
	ldrne r1, =Boss3Arm__ArmState_StartSpin
	strne r1, [r0, #0x378]
	bx lr

// clang-format on
#endif
}

// starts to spin
NONMATCH_FUNC void Boss3Arm__ArmState_StartSpin(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 10, NULL, TRUE);
work->move.spin.speed = 0;
work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_InitSpinning;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r2, #1
	mov r4, r0
	str r2, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0xa
	bl BossHelpers__SetAnimation
	add r0, r4, #0x400
	mov r1, #0
	strh r1, [r0, #0x78]
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_InitSpinning
	orr r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	orr r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	bic r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// spins
NONMATCH_FUNC void Boss3Arm__ArmState_InitSpinning(Boss3Arm *work)
{
#ifdef NON_MATCHING
Boss3Arm__AccelerateSpin(work);
#else
    // clang-format off
	ldr ip, =Boss3Arm__AccelerateSpin
	bx ip

// clang-format on
#endif
}

// one frame
NONMATCH_FUNC void Boss3Arm__ArmState_Spinning(Boss3Arm *work)
{
#ifdef NON_MATCHING
work->stateArm = Boss3Arm__ArmState_SlowSpin;
#else
    // clang-format off
	ldr r1, =Boss3Arm__ArmState_SlowSpin
	str r1, [r0, #0x378]
	bx lr

// clang-format on
#endif
}

// slows down
NONMATCH_FUNC void Boss3Arm__ArmState_SlowSpin(Boss3Arm *work)
{
#ifdef NON_MATCHING
work->angle += work->move.spin.speed;

s16 speed = (s16)work->move.spin.speed - 5;
if (speed < 0)
    work->stateArm = Boss3Arm__ArmState_StartSpinSink;
else
    work->move.spin.speed = speed;
#else
    // clang-format off
	add r1, r0, #0x400
	ldrh r3, [r1, #0x44]
	ldrh r2, [r1, #0x78]
	add r2, r3, r2
	strh r2, [r1, #0x44]
	ldrsh r2, [r1, #0x78]
	sub r2, r2, #5
	mov r2, r2, lsl #0x10
	movs r2, r2, asr #0x10
	ldrmi r1, =Boss3Arm__ArmState_StartSpinSink
	strmi r1, [r0, #0x378]
	strplh r2, [r1, #0x78]
	bx lr

// clang-format on
#endif
}

// goes down after the spin
NONMATCH_FUNC void Boss3Arm__ArmState_StartSpinSink(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 11, NULL, FALSE);
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_SpinSink;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0xb
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_SpinSink
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	bic r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	orr r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// under the water again
NONMATCH_FUNC void Boss3Arm__ArmState_SpinSink(Boss3Arm *work)
{
#ifdef NON_MATCHING
if ((work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0 && (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW) == 0)
    return;

work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_ESCAPE);
Boss3Stage__ProcessSpatialAudio(work->gameWork.objWork.sequencePlayerPtr, work->angle);
Boss3Arm__SetAction(work, 0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r0, r4, #0x500
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	bne _02169EA4
	ldr r0, [r4, #0x20]
	tst r0, #0x20
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
_02169EA4:
	ldr r1, [r4, #0x230]
	mov r0, #0xa3
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r2, [r4, #0x270]
	sub r1, r0, #0xa4
	bic r2, r2, #4
	str r2, [r4, #0x270]
	ldr r3, [r4, #0x2b0]
	mov r2, #0
	bic r3, r3, #4
	str r3, [r4, #0x2b0]
	str r2, [sp]
	str r0, [sp, #4]
	ldr r0, [r4, #0x374]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
	add r0, r4, #0x400
	ldrh r1, [r0, #0x44]
	ldr r0, [r4, #0x138]
	bl Boss3Stage__ProcessSpatialAudio
	mov r0, r4
	mov r1, #0
	bl Boss3Arm__SetAction
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// hit on the weak point while it spins
NONMATCH_FUNC void Boss3Arm__ArmState_SpinHit(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 12, NULL, FALSE);
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_SpinFall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0xc
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_SpinFall
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	bic r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	bic r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// falls, still turning
NONMATCH_FUNC void Boss3Arm__ArmState_SpinFall(Boss3Arm *work)
{
#ifdef NON_MATCHING
Boss3Arm__AccelerateSpin(work);

if ((work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_ESCAPE);
Boss3Stage__ProcessSpatialAudio(work->gameWork.objWork.sequencePlayerPtr, work->angle);
Boss3Arm__SetAction(work, 6);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	bl Boss3Arm__AccelerateSpin
	add r0, r4, #0x500
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, #0
	mov r1, #0xa3
	stmia sp, {r0, r1}
	sub r1, r1, #0xa4
	ldr r0, [r4, #0x374]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
	add r0, r4, #0x400
	ldrh r1, [r0, #0x44]
	ldr r0, [r4, #0x138]
	bl Boss3Stage__ProcessSpatialAudio
	mov r0, r4
	mov r1, #6
	bl Boss3Arm__SetAction
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// turns under the water
NONMATCH_FUNC void Boss3Arm__ArmState_SpinUnderwater(Boss3Arm *work)
{
#ifdef NON_MATCHING
Boss3Arm__AccelerateSpin(work);
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 1, NULL, TRUE);
work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
work->counter = 127;
work->stateArm = Boss3Arm__ArmState_SpinRecover;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	bl Boss3Arm__AccelerateSpin
	mov r1, #0
	add r0, r4, #0xcc
	str r1, [sp]
	mov r3, #1
	str r3, [sp, #4]
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x20]
	add r0, r4, #0x400
	orr r1, r1, #0x20
	str r1, [r4, #0x20]
	mov r2, #0x7f
	ldr r1, =Boss3Arm__ArmState_SpinRecover
	strh r2, [r0, #0x7c]
	str r1, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// after a while comes up again, unless the boss changed its attack
NONMATCH_FUNC void Boss3Arm__ArmState_SpinRecover(Boss3Arm *work)
{
#ifdef NON_MATCHING
Boss3Arm__AccelerateSpin(work);

if (work->counter != 0)
    work->counter--;

if (work->counter != 0)
    return;

if (work->stage->boss->action == 3)
    Boss3Arm__SetAction(work, 0);
else
    Boss3Arm__Action_RiseSpinningAgain(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss3Arm__AccelerateSpin
	add r0, r4, #0x400
	ldrh r1, [r0, #0x7c]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x7c]
	add r0, r4, #0x400
	ldrh r0, [r0, #0x7c]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0x374]
	ldr r0, [r0, #0x374]
	ldr r0, [r0, #0xa4c]
	cmp r0, #3
	mov r0, r4
	bne _0216A094
	mov r1, #0
	bl Boss3Arm__SetAction
	ldmia sp!, {r4, pc}
_0216A094:
	bl Boss3Arm__Action_RiseSpinningAgain
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// comes up spinning again
NONMATCH_FUNC void Boss3Arm__Action_RiseSpinningAgain(Boss3Arm *work)
{
#ifdef NON_MATCHING
work->actionState = 5;
work->stateArm = Boss3Arm__ArmState_SpinRiseAgain;
#else
    // clang-format off
	mov r2, #5
	ldr r1, =Boss3Arm__ArmState_SpinRiseAgain
	str r2, [r0, #0x37c]
	str r1, [r0, #0x378]
	bx lr

// clang-format on
#endif
}

// comes up, turning
NONMATCH_FUNC void Boss3Arm__ArmState_SpinRiseAgain(Boss3Arm *work)
{
#ifdef NON_MATCHING
Boss3Arm__AccelerateSpin(work);
work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 9, NULL, FALSE);
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_AwaitSpinRiseAgain;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	bl Boss3Arm__AccelerateSpin
	ldr r0, [r4, #0x20]
	mov r1, #0
	bic r0, r0, #0x20
	str r0, [r4, #0x20]
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #9
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_AwaitSpinRiseAgain
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	bic r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	orr r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// spins again once it is up
NONMATCH_FUNC void Boss3Arm__ArmState_AwaitSpinRiseAgain(Boss3Arm *work)
{
#ifdef NON_MATCHING
Boss3Arm__AccelerateSpin(work);

if ((work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

work->stateArm = Boss3Arm__ArmState_InitSpinning;
work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss3Arm__AccelerateSpin
	add r0, r4, #0x500
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	ldmeqia sp!, {r4, pc}
	ldr r0, =Boss3Arm__ArmState_InitSpinning
	str r0, [r4, #0x378]
	ldr r0, [r4, #0x230]
	orr r0, r0, #4
	str r0, [r4, #0x230]
	ldr r0, [r4, #0x270]
	orr r0, r0, #4
	str r0, [r4, #0x270]
	ldr r0, [r4, #0x2b0]
	bic r0, r0, #4
	str r0, [r4, #0x2b0]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// holds still while the boss is busy
NONMATCH_FUNC void Boss3Arm__ArmState_InitHold(Boss3Arm *work)
{
#ifdef NON_MATCHING
work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] |= ANIMATORMDL_FLAG_STOPPED;
work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_ENABLED;
Boss3Arm__SetHitHandlers(work, 4);
work->stateArm = Boss3Arm__ArmState_Hold;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r2, r4, #0x500
	ldrh r3, [r2, #0xd8]
	mov r1, #4
	orr r3, r3, #1
	strh r3, [r2, #0xd8]
	ldr r2, [r4, #0x230]
	orr r2, r2, #4
	str r2, [r4, #0x230]
	ldr r2, [r4, #0x270]
	bic r2, r2, #4
	str r2, [r4, #0x270]
	ldr r2, [r4, #0x2b0]
	orr r2, r2, #4
	str r2, [r4, #0x2b0]
	bl Boss3Arm__SetHitHandlers
	ldr r0, =Boss3Arm__ArmState_Hold
	str r0, [r4, #0x378]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// goes down when the boss lets go
NONMATCH_FUNC void Boss3Arm__ArmState_Hold(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (work->stage->boss->attackData.half[0] != 0)
    return;

work->stateArm = Boss3Arm__ArmState_StartSpinSink;
work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] &= ~ANIMATORMDL_FLAG_STOPPED;
Boss3Arm__SetHitHandlers(work, 0);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x374]
	ldr r1, [r1, #0x374]
	add r1, r1, #0xa00
	ldrh r1, [r1, #0xf0]
	cmp r1, #0
	ldmneia sp!, {r3, pc}
	ldr r1, =Boss3Arm__ArmState_StartSpinSink
	add r2, r0, #0x500
	str r1, [r0, #0x378]
	ldrh r3, [r2, #0xd8]
	mov r1, #0
	bic r3, r3, #1
	strh r3, [r2, #0xd8]
	bl Boss3Arm__SetHitHandlers
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// one of the pair that closes on the player comes up
NONMATCH_FUNC void Boss3Arm__ArmState_PairRise(Boss3Arm *work)
{
#ifdef NON_MATCHING
switch (work->move.side)
{
    case 0:
        BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 13, NULL, FALSE);
        break;

    case 1:
        BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 20, NULL, FALSE);
        break;
}

work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
Boss3Arm__SetHitHandlers(work, 5);
work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_ENABLED;

work->counter = BossHelpers__Arena__GetAngle(gPlayer->objWork.position.x, BOSS3_STAGE_START, BOSS3_STAGE_END);
work->angle     = work->counter;
work->angle += Boss3__pairStartAngles[work->move.side];

work->height = 0x37000;
work->grabbed   = NULL;
work->closeSpeed = 0;
work->hasGrabbed = 0;
work->grabUnused = 0;
work->grabOffsetY = 0;
work->grabOffsetX = 0;

PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_APPEAR);
Boss3Stage__ProcessSpatialAudio(work->gameWork.objWork.sequencePlayerPtr, work->angle);
work->stateArm = Boss3Arm__ArmState_AwaitPairRise;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x478]
	cmp r0, #0
	bne _0216A24C
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0xd
	bl BossHelpers__SetAnimation
	b _0216A274
_0216A24C:
	cmp r0, #1
	bne _0216A274
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0x14
	bl BossHelpers__SetAnimation
_0216A274:
	ldr r1, [r4, #0x20]
	mov r0, r4
	bic r1, r1, #0x20
	str r1, [r4, #0x20]
	mov r1, #5
	bl Boss3Arm__SetHitHandlers
	ldr r1, [r4, #0x230]
	ldr r0, =gPlayer
	orr r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	ldr r2, =0x006BAA99
	bic r1, r1, #4
	str r1, [r4, #0x270]
	ldr r3, [r4, #0x2b0]
	mov r1, #0x40000
	orr r3, r3, #4
	str r3, [r4, #0x2b0]
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x44]
	bl BossHelpers__Arena__GetAngle
	add r1, r4, #0x400
	strh r0, [r1, #0x7c]
	ldrh ip, [r1, #0x7c]
	ldr r0, =Boss3__pairStartAngles
	mov r2, #0
	strh ip, [r1, #0x44]
	ldr r3, [r4, #0x478]
	mov r3, r3, lsl #1
	ldrh r3, [r0, r3]
	mov r0, #0x37000
	add r3, ip, r3
	strh r3, [r1, #0x44]
	str r0, [r4, #0x470]
	str r2, [r4, #0x480]
	strh r2, [r1, #0x84]
	str r2, [r4, #0x488]
	str r2, [r4, #0x494]
	str r2, [r4, #0x490]
	str r2, [r4, #0x48c]
	mov r0, #0x9f
	str r2, [sp]
	sub r1, r0, #0xa0
	str r0, [sp, #4]
	ldr r0, [r4, #0x374]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
	add r0, r4, #0x400
	ldrh r1, [r0, #0x44]
	ldr r0, [r4, #0x138]
	bl Boss3Stage__ProcessSpatialAudio
	ldr r0, =Boss3Arm__ArmState_AwaitPairRise
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits for the arm to be up
NONMATCH_FUNC void Boss3Arm__ArmState_AwaitPairRise(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
{
    work->stateArm = Boss3Arm__ArmState_PairDelay;
    work->waitTimer = 60;
}
#else
    // clang-format off
	add r1, r0, #0x500
	ldrh r1, [r1, #0xd8]
	tst r1, #0x8000
	bxeq lr
	ldr r2, =Boss3Arm__ArmState_PairDelay
	add r1, r0, #0x400
	str r2, [r0, #0x378]
	mov r0, #0x3c
	strh r0, [r1, #0x98]
	bx lr

// clang-format on
#endif
}

// waits a second
NONMATCH_FUNC void Boss3Arm__ArmState_PairDelay(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (work->waitTimer != 0)
    work->waitTimer--;

if (work->waitTimer == 0)
    work->stateArm = Boss3Arm__ArmState_StartPairClose;
#else
    // clang-format off
	add r1, r0, #0x400
	ldrh r2, [r1, #0x98]
	cmp r2, #0
	subne r2, r2, #1
	strneh r2, [r1, #0x98]
	add r1, r0, #0x400
	ldrh r1, [r1, #0x98]
	cmp r1, #0
	ldreq r1, =Boss3Arm__ArmState_StartPairClose
	streq r1, [r0, #0x378]
	bx lr

// clang-format on
#endif
}

// starts to close
NONMATCH_FUNC void Boss3Arm__ArmState_StartPairClose(Boss3Arm *work)
{
#ifdef NON_MATCHING
switch (work->move.side)
{
    case 0:
        BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 14, NULL, TRUE);
        break;

    case 1:
        BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 21, NULL, TRUE);
        break;
}

work->closeSpeed = Boss3Stage__GetPairCloseSpeed(work->stage);
Boss3Arm__SetHitHandlers(work, 6);
work->stateArm = Boss3Arm__ArmState_PairClose;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x478]
	cmp r0, #0
	bne _0216A404
	mov r1, #0
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0xe
	bl BossHelpers__SetAnimation
	b _0216A430
_0216A404:
	cmp r0, #1
	bne _0216A430
	mov r1, #0
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0x15
	bl BossHelpers__SetAnimation
_0216A430:
	ldr r0, [r4, #0x374]
	bl Boss3Stage__GetPairCloseSpeed
	add r1, r4, #0x400
	strh r0, [r1, #0x84]
	mov r0, r4
	mov r1, #6
	bl Boss3Arm__SetHitHandlers
	ldr r0, =Boss3Arm__ArmState_PairClose
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the two arms turn towards each other until they meet
NONMATCH_FUNC void Boss3Arm__ArmState_PairClose(Boss3Arm *work)
{
#ifdef NON_MATCHING
u16 target;
u16 distance;

if (work->move.side == 0)
{
    work->angle -= work->closeSpeed;
    if (work->stage->arms[0]->move.side == 1)
        target = work->stage->arms[0]->angle;
    else
        target = work->stage->arms[1]->angle;
    distance = work->angle - target;
}
else if (work->move.side == 1)
{
    work->angle += work->closeSpeed;
    if (work->stage->arms[0]->move.side == 0)
        target = work->stage->arms[0]->angle;
    else
        target = work->stage->arms[1]->angle;
    distance = target - work->angle;
}

if (SinFX(distance) > 0)
    return;

work->angle    = target;
work->stateArm = Boss3Arm__ArmState_PairMeet;
#else
    // clang-format off
	ldr r2, [r0, #0x478]
	cmp r2, #0
	bne _0216A4D0
	add r2, r0, #0x400
	ldrh r3, [r2, #0x44]
	ldrh r1, [r2, #0x84]
	sub r1, r3, r1
	strh r1, [r2, #0x44]
	ldr ip, [r0, #0x374]
	ldr r3, [ip, #0x398]
	ldr r1, [r3, #0x478]
	cmp r1, #1
	bne _0216A4B0
	add r1, r3, #0x400
	ldrh r1, [r1, #0x44]
	ldrh r2, [r2, #0x44]
	sub r2, r2, r1
	mov r2, r2, lsl #0x10
	mov r3, r2, lsr #0x10
	b _0216A538
_0216A4B0:
	ldr r1, [ip, #0x39c]
	ldrh r2, [r2, #0x44]
	add r1, r1, #0x400
	ldrh r1, [r1, #0x44]
	sub r2, r2, r1
	mov r2, r2, lsl #0x10
	mov r3, r2, lsr #0x10
	b _0216A538
_0216A4D0:
	cmp r2, #1
	bne _0216A538
	add r2, r0, #0x400
	ldrh r3, [r2, #0x44]
	ldrh r1, [r2, #0x84]
	add r1, r3, r1
	strh r1, [r2, #0x44]
	ldr ip, [r0, #0x374]
	ldr r3, [ip, #0x398]
	ldr r1, [r3, #0x478]
	cmp r1, #0
	bne _0216A51C
	add r1, r3, #0x400
	ldrh r1, [r1, #0x44]
	ldrh r2, [r2, #0x44]
	sub r2, r1, r2
	mov r2, r2, lsl #0x10
	mov r3, r2, lsr #0x10
	b _0216A538
_0216A51C:
	ldr r1, [ip, #0x39c]
	ldrh r2, [r2, #0x44]
	add r1, r1, #0x400
	ldrh r1, [r1, #0x44]
	sub r2, r1, r2
	mov r2, r2, lsl #0x10
	mov r3, r2, lsr #0x10
_0216A538:
	mov r2, r3, lsl #0x10
	mov r2, r2, lsr #0x10
	mov r3, r2, asr #4
	ldr r2, =FX_SinCosTable_
	mov r3, r3, lsl #2
	ldrsh r2, [r2, r3]
	cmp r2, #0
	bxgt lr
	add r2, r0, #0x400
	ldr r3, =Boss3Arm__ArmState_PairMeet
	strh r1, [r2, #0x44]
	str r3, [r0, #0x378]
	bx lr

// clang-format on
#endif
}

// the arms meet
NONMATCH_FUNC void Boss3Arm__ArmState_PairMeet(Boss3Arm *work)
{
#ifdef NON_MATCHING
switch (work->move.side)
{
    case 0:
        BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 15, NULL, FALSE);
        break;

    case 1:
        BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 22, NULL, FALSE);
        break;
}

work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_AwaitPairMeet;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x478]
	cmp r0, #0
	bne _0216A5B0
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0xf
	bl BossHelpers__SetAnimation
	b _0216A5D8
_0216A5B0:
	cmp r0, #1
	bne _0216A5D8
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0x16
	bl BossHelpers__SetAnimation
_0216A5D8:
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_AwaitPairMeet
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	bic r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	orr r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits for the movement to end
NONMATCH_FUNC void Boss3Arm__ArmState_AwaitPairMeet(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
    work->stateArm = Boss3Arm__ArmState_PairHold;
#else
    // clang-format off
	add r1, r0, #0x500
	ldrh r1, [r1, #0xd8]
	tst r1, #0x8000
	ldrne r1, =Boss3Arm__ArmState_PairHold
	strne r1, [r0, #0x378]
	bx lr

// clang-format on
#endif
}

// holds together; the second arm is the one that shows it
NONMATCH_FUNC void Boss3Arm__ArmState_PairHold(Boss3Arm *work)
{
#ifdef NON_MATCHING
switch (work->move.side)
{
    case 0:
        BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 16, NULL, TRUE);
        break;

    case 1:
        BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 23, NULL, TRUE);
        break;
}

if (work->armNumber == 1)
{
    Boss3Arm__SetHitHandlers(work, 7);
    PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_CATCH);
    Boss3Stage__ProcessSpatialAudio(work->gameWork.objWork.sequencePlayerPtr, work->angle);
}

work->stateArm = Boss3Arm__ArmState_PairDecide;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x478]
	cmp r0, #0
	bne _0216A66C
	mov r1, #0
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0x10
	bl BossHelpers__SetAnimation
	b _0216A698
_0216A66C:
	cmp r0, #1
	bne _0216A698
	mov r1, #0
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0x17
	bl BossHelpers__SetAnimation
_0216A698:
	ldr r0, [r4, #0x380]
	cmp r0, #1
	bne _0216A6E4
	mov r0, r4
	mov r1, #7
	bl Boss3Arm__SetHitHandlers
	mov r2, #0
	mov r0, #0xa2
	sub r1, r0, #0xa3
	str r2, [sp]
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	add r0, r4, #0x400
	ldrh r1, [r0, #0x44]
	ldr r0, [r4, #0x138]
	bl Boss3Stage__ProcessSpatialAudio
_0216A6E4:
	ldr r0, =Boss3Arm__ArmState_PairDecide
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// with the player caught the arms go on, else they part
NONMATCH_FUNC void Boss3Arm__ArmState_PairDecide(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (work->armNumber != 1 || work->hasGrabbed != 0)
{
    work->stateArm = Boss3Arm__ArmState_PairSqueeze;
    return;
}

work->stateArm = Boss3Arm__ArmState_PairPart;
work->stage->arms[0]->stateArm = Boss3Arm__ArmState_PairPart;
#else
    // clang-format off
	ldr r1, [r0, #0x380]
	cmp r1, #1
	ldreq r1, [r0, #0x488]
	cmpeq r1, #0
	ldrne r1, =Boss3Arm__ArmState_PairSqueeze
	strne r1, [r0, #0x378]
	bxne lr
	ldr r1, =Boss3Arm__ArmState_PairPart
	str r1, [r0, #0x378]
	ldr r0, [r0, #0x374]
	ldr r0, [r0, #0x398]
	str r1, [r0, #0x378]
	bx lr

// clang-format on
#endif
}

// squeezes
NONMATCH_FUNC void Boss3Arm__ArmState_PairSqueeze(Boss3Arm *work)
{
#ifdef NON_MATCHING
switch (work->move.side)
{
    case 0:
        BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 17, NULL, FALSE);
        break;

    case 1:
        BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 24, NULL, FALSE);
        break;
}

work->stateArm = Boss3Arm__ArmState_PairThrow;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x478]
	cmp r0, #0
	bne _0216A770
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0x11
	bl BossHelpers__SetAnimation
	b _0216A798
_0216A770:
	cmp r0, #1
	bne _0216A798
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0x18
	bl BossHelpers__SetAnimation
_0216A798:
	ldr r0, =Boss3Arm__ArmState_PairThrow
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// carries the caught player, and throws him down
NONMATCH_FUNC void Boss3Arm__ArmState_PairThrow(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (work->hasGrabbed != 0)
{
    VecFx32 position;
    BossHelpers__Arena__GetPosition(&position.x, BOSS3_STAGE_START, BOSS3_STAGE_END, BOSS3_STAGE_RADIUS, work->gameWork.objWork.position.x,
                                    work->gameWork.objWork.position.z);
    fx32 height = -work->mtxHand.m[3][1];

    if (BossHelpers__Player__IsAlive(work->grabbed))
    {
        work->grabbed->objWork.position.x = position.x;
        work->grabbed->objWork.position.y = height + work->grabOffsetY;
    }
}

if (work->aniArm.currentAnimObj[B3D_ANIM_JOINT_ANIM]->frame == FLOAT_TO_FX32(45.0))
{
    if (work->hasGrabbed != 0)
    {
        work->stage->shockwave.flag |= OBS_RECT_WORK_FLAG_ENABLED;

        if (BossHelpers__Player__IsAlive(work->grabbed))
        {
            work->grabbed->objWork.flow.y     = 0xA000;
            work->grabbed->objWork.velocity.y = 0x32000;
        }
    }

    Boss3Arm__SetHitHandlers(work, 5);
    work->hasGrabbed = 0;
    work->grabbed   = NULL;
}

if (work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
    work->stateArm = Boss3Arm__ArmState_PairRelease;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r4, r0
	ldr r0, [r4, #0x488]
	cmp r0, #0
	beq _0216A81C
	ldr r1, [r4, #0x44]
	ldr r2, =0x006BAA99
	str r1, [sp]
	ldr r1, [r4, #0x4c]
	ldr r3, =0x00107FC0
	str r1, [sp, #4]
	add r0, sp, #8
	mov r1, #0x40000
	bl BossHelpers__Arena__GetPosition
	ldr r1, [r4, #0x4c4]
	ldr r0, [r4, #0x480]
	rsb r5, r1, #0
	bl BossHelpers__Player__IsAlive
	cmp r0, #0
	beq _0216A81C
	ldr r1, [sp, #8]
	ldr r0, [r4, #0x480]
	str r1, [r0, #0x44]
	ldr r1, [r4, #0x490]
	ldr r0, [r4, #0x480]
	add r1, r5, r1
	str r1, [r0, #0x48]
_0216A81C:
	ldr r0, [r4, #0x5b0]
	ldr r0, [r0, #0]
	cmp r0, #0x2d000
	bne _0216A888
	ldr r0, [r4, #0x488]
	cmp r0, #0
	beq _0216A870
	ldr r1, [r4, #0x374]
	ldr r0, [r1, #0x4a0]
	orr r0, r0, #4
	str r0, [r1, #0x4a0]
	ldr r0, [r4, #0x480]
	bl BossHelpers__Player__IsAlive
	cmp r0, #0
	beq _0216A870
	ldr r0, [r4, #0x480]
	mov r1, #0xa000
	str r1, [r0, #0xb4]
	ldr r0, [r4, #0x480]
	mov r1, #0x32000
	str r1, [r0, #0x9c]
_0216A870:
	mov r0, r4
	mov r1, #5
	bl Boss3Arm__SetHitHandlers
	mov r0, #0
	str r0, [r4, #0x488]
	str r0, [r4, #0x480]
_0216A888:
	add r0, r4, #0x500
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	ldrne r0, =Boss3Arm__ArmState_PairRelease
	strne r0, [r4, #0x378]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}

// clang-format on
#endif
}

// lets go
NONMATCH_FUNC void Boss3Arm__ArmState_PairRelease(Boss3Arm *work)
{
#ifdef NON_MATCHING
switch (work->move.side)
{
    case 0:
        BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 18, NULL, FALSE);
        break;

    case 1:
        BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 25, NULL, FALSE);
        break;
}

work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_PairSink;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x478]
	cmp r0, #0
	bne _0216A8EC
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0x12
	bl BossHelpers__SetAnimation
	b _0216A914
_0216A8EC:
	cmp r0, #1
	bne _0216A914
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0x19
	bl BossHelpers__SetAnimation
_0216A914:
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_PairSink
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	bic r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	bic r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// under the water again
NONMATCH_FUNC void Boss3Arm__ArmState_PairSink(Boss3Arm *work)
{
#ifdef NON_MATCHING
if ((work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_ESCAPE);
Boss3Stage__ProcessSpatialAudio(work->gameWork.objWork.sequencePlayerPtr, work->angle);
Boss3Arm__SetAction(work, 0);
Boss3Arm__SetHitHandlers(work, 0);
work->height = 0x32000;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r0, r4, #0x500
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, #0
	mov r1, #0xa3
	stmia sp, {r0, r1}
	sub r1, r1, #0xa4
	ldr r0, [r4, #0x374]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
	add r0, r4, #0x400
	ldrh r1, [r0, #0x44]
	ldr r0, [r4, #0x138]
	bl Boss3Stage__ProcessSpatialAudio
	mov r0, r4
	mov r1, #0
	bl Boss3Arm__SetAction
	mov r0, r4
	mov r1, #0
	bl Boss3Arm__SetHitHandlers
	mov r0, #0x32000
	str r0, [r4, #0x470]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// parts without having caught him
NONMATCH_FUNC void Boss3Arm__ArmState_PairPart(Boss3Arm *work)
{
#ifdef NON_MATCHING
switch (work->move.side)
{
    case 0:
        BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 19, NULL, FALSE);
        break;

    case 1:
        BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 26, NULL, FALSE);
        break;
}

Boss3Arm__SetHitHandlers(work, 0);
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_PairMissSink;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x478]
	cmp r0, #0
	bne _0216AA04
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0x13
	bl BossHelpers__SetAnimation
	b _0216AA2C
_0216AA04:
	cmp r0, #1
	bne _0216AA2C
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0x1a
	bl BossHelpers__SetAnimation
_0216AA2C:
	mov r0, r4
	mov r1, #0
	bl Boss3Arm__SetHitHandlers
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_PairMissSink
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	bic r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	bic r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// under the water again
NONMATCH_FUNC void Boss3Arm__ArmState_PairMissSink(Boss3Arm *work)
{
#ifdef NON_MATCHING
if ((work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_ESCAPE);
Boss3Stage__ProcessSpatialAudio(work->gameWork.objWork.sequencePlayerPtr, work->angle);
work->height = 0x32000;
Boss3Arm__SetAction(work, 0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r0, r4, #0x500
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, #0
	mov r1, #0xa3
	stmia sp, {r0, r1}
	sub r1, r1, #0xa4
	ldr r0, [r4, #0x374]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
	add r0, r4, #0x400
	ldrh r1, [r0, #0x44]
	ldr r0, [r4, #0x138]
	bl Boss3Stage__ProcessSpatialAudio
	mov r2, #0x32000
	mov r0, r4
	mov r1, #0
	str r2, [r4, #0x470]
	bl Boss3Arm__SetAction
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// a pair arm that was hit holds still
NONMATCH_FUNC void Boss3Arm__ArmState_PairHit(Boss3Arm *work)
{
#ifdef NON_MATCHING
work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] |= ANIMATORMDL_FLAG_STOPPED;
work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_ENABLED;
Boss3Arm__SetHitHandlers(work, 8);
work->stateArm = Boss3Arm__ArmState_PairHitAwaitOther;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r2, r4, #0x500
	ldrh r3, [r2, #0xd8]
	mov r1, #8
	orr r3, r3, #1
	strh r3, [r2, #0xd8]
	ldr r2, [r4, #0x230]
	orr r2, r2, #4
	str r2, [r4, #0x230]
	ldr r2, [r4, #0x270]
	bic r2, r2, #4
	str r2, [r4, #0x270]
	ldr r2, [r4, #0x2b0]
	orr r2, r2, #4
	str r2, [r4, #0x2b0]
	bl Boss3Arm__SetHitHandlers
	ldr r0, =Boss3Arm__ArmState_PairHitAwaitOther
	str r0, [r4, #0x378]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits for the other arm to reach it
NONMATCH_FUNC void Boss3Arm__ArmState_PairHitAwaitOther(Boss3Arm *work)
{
#ifdef NON_MATCHING
u16 target = work->stage->arms[1]->angle;
u16 distance;

if (work->move.side == 0)
    distance = work->angle - target;
else if (work->move.side == 1)
    distance = target - work->angle;

if (SinFX(distance) > 0)
    return;

work->angle    = target;
work->stateArm = Boss3Arm__ArmState_PairMeet;
work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] &= ~ANIMATORMDL_FLAG_STOPPED;
#else
    // clang-format off
	ldr r1, [r0, #0x374]
	ldr r2, [r0, #0x478]
	ldr r1, [r1, #0x39c]
	cmp r2, #0
	add r1, r1, #0x400
	ldrh r1, [r1, #0x44]
	bne _0216AB68
	add r2, r0, #0x400
	ldrh r2, [r2, #0x44]
	sub r2, r2, r1
	mov r2, r2, lsl #0x10
	mov r3, r2, lsr #0x10
	b _0216AB84
_0216AB68:
	cmp r2, #1
	bne _0216AB84
	add r2, r0, #0x400
	ldrh r2, [r2, #0x44]
	sub r2, r1, r2
	mov r2, r2, lsl #0x10
	mov r3, r2, lsr #0x10
_0216AB84:
	mov r2, r3, lsl #0x10
	mov r2, r2, lsr #0x10
	mov r3, r2, asr #4
	ldr r2, =FX_SinCosTable_
	mov r3, r3, lsl #2
	ldrsh r2, [r2, r3]
	cmp r2, #0
	bxgt lr
	add r2, r0, #0x400
	ldr r3, =Boss3Arm__ArmState_PairMeet
	strh r1, [r2, #0x44]
	str r3, [r0, #0x378]
	add r0, r0, #0x500
	ldrh r1, [r0, #0xd8]
	bic r1, r1, #1
	strh r1, [r0, #0xd8]
	bx lr

// clang-format on
#endif
}

// an arm comes up by the ink
NONMATCH_FUNC void Boss3Arm__ArmState_InkRise(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 3, NULL, FALSE);
work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
Boss3Arm__SetHitHandlers(work, 9);
PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_APPEAR);
Boss3Stage__ProcessSpatialAudio(work->gameWork.objWork.sequencePlayerPtr, work->angle);
work->stateArm = Boss3Arm__ArmState_AwaitInkRise;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #3
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x20]
	mov r0, r4
	bic r2, r1, #0x20
	mov r1, #9
	str r2, [r4, #0x20]
	bl Boss3Arm__SetHitHandlers
	mov r2, #0
	mov r0, #0x9f
	sub r1, r0, #0xa0
	str r2, [sp]
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	add r0, r4, #0x400
	ldrh r1, [r0, #0x44]
	ldr r0, [r4, #0x138]
	bl Boss3Stage__ProcessSpatialAudio
	ldr r0, =Boss3Arm__ArmState_AwaitInkRise
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits for the arm to be up
NONMATCH_FUNC void Boss3Arm__ArmState_AwaitInkRise(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
    work->stateArm = Boss3Arm__ArmState_StartInkStrike;
#else
    // clang-format off
	add r1, r0, #0x500
	ldrh r1, [r1, #0xd8]
	tst r1, #0x8000
	ldrne r1, =Boss3Arm__ArmState_StartInkStrike
	strne r1, [r0, #0x378]
	bx lr

// clang-format on
#endif
}

// starts to strike
NONMATCH_FUNC void Boss3Arm__ArmState_StartInkStrike(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 5, NULL, FALSE);
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_InkStrike;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #5
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_InkStrike
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	orr r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	bic r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// strikes
NONMATCH_FUNC void Boss3Arm__ArmState_InkStrike(Boss3Arm *work)
{
#ifdef NON_MATCHING
if ((work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_ATTACK);
Boss3Stage__ProcessSpatialAudio(work->gameWork.objWork.sequencePlayerPtr, work->angle);
work->stage->isScreenSplashed = 0;
Boss3Arm__SetAction(work, 12);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r0, r4, #0x500
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r1, #0
	mov r0, #0xa0
	str r1, [sp]
	sub r1, r0, #0xa1
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	add r0, r4, #0x400
	ldrh r1, [r0, #0x44]
	ldr r0, [r4, #0x138]
	bl Boss3Stage__ProcessSpatialAudio
	ldr r2, [r4, #0x374]
	mov r3, #0
	mov r0, r4
	mov r1, #0xc
	str r3, [r2, #0x40c]
	bl Boss3Arm__SetAction
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// lies where it struck
NONMATCH_FUNC void Boss3Arm__ArmState_InitInkLie(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 6, NULL, TRUE);
work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_InkLie;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r2, #1
	mov r4, r0
	str r2, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #6
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_InkLie
	orr r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	bic r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	orr r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// Do nothing
void Boss3Arm__ArmState_InkLie(Boss3Arm *work)
{
    // Do nothing
}

// goes back down
NONMATCH_FUNC void Boss3Arm__ArmState_StartInkSink(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 7, NULL, FALSE);
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_InkSink;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #7
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_InkSink
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	bic r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	bic r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// under the water again
NONMATCH_FUNC void Boss3Arm__ArmState_InkSink(Boss3Arm *work)
{
#ifdef NON_MATCHING
if ((work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_ESCAPE);
Boss3Stage__ProcessSpatialAudio(work->gameWork.objWork.sequencePlayerPtr, work->angle);
Boss3Arm__SetAction(work, 0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r0, r4, #0x500
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, #0
	mov r1, #0xa3
	stmia sp, {r0, r1}
	sub r1, r1, #0xa4
	ldr r0, [r4, #0x374]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
	add r0, r4, #0x400
	ldrh r1, [r0, #0x44]
	ldr r0, [r4, #0x138]
	bl Boss3Stage__ProcessSpatialAudio
	mov r0, r4
	mov r1, #0
	bl Boss3Arm__SetAction
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// goes back down after a hit
NONMATCH_FUNC void Boss3Arm__ArmState_StartInkHitSink(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 8, NULL, FALSE);
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_InkHitSink;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #8
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_InkHitSink
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	bic r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	bic r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// under the water again
NONMATCH_FUNC void Boss3Arm__ArmState_InkHitSink(Boss3Arm *work)
{
#ifdef NON_MATCHING
if ((work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

PlayHandleStageSfx(work->stage->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_ESCAPE);
Boss3Stage__ProcessSpatialAudio(work->gameWork.objWork.sequencePlayerPtr, work->angle);
Boss3Arm__SetAction(work, 0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r0, r4, #0x500
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, #0
	mov r1, #0xa3
	stmia sp, {r0, r1}
	sub r1, r1, #0xa4
	ldr r0, [r4, #0x374]
	mov r2, r1
	ldr r0, [r0, #0x138]
	mov r3, r1
	bl PlaySfxEx
	add r0, r4, #0x400
	ldrh r1, [r0, #0x44]
	ldr r0, [r4, #0x138]
	bl Boss3Stage__ProcessSpatialAudio
	mov r0, r4
	mov r1, #0
	bl Boss3Arm__SetAction
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// the arm is stuck and can be hit for three seconds
NONMATCH_FUNC void Boss3Arm__ArmState_InitInkStuck(Boss3Arm *work)
{
#ifdef NON_MATCHING
work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] |= ANIMATORMDL_FLAG_STOPPED;
work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_ENABLED;
Boss3Arm__SetHitHandlers(work, 10);
work->stuckTimer = 180;
work->stateArm = Boss3Arm__ArmState_InkStuck;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r2, r4, #0x500
	ldrh r3, [r2, #0xd8]
	mov r1, #0xa
	orr r3, r3, #1
	strh r3, [r2, #0xd8]
	ldr r2, [r4, #0x230]
	orr r2, r2, #4
	str r2, [r4, #0x230]
	ldr r2, [r4, #0x270]
	bic r2, r2, #4
	str r2, [r4, #0x270]
	ldr r2, [r4, #0x2b0]
	orr r2, r2, #4
	str r2, [r4, #0x2b0]
	bl Boss3Arm__SetHitHandlers
	add r0, r4, #0x400
	mov r2, #0xb4
	ldr r1, =Boss3Arm__ArmState_InkStuck
	strh r2, [r0, #0x74]
	str r1, [r4, #0x378]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// gets loose
NONMATCH_FUNC void Boss3Arm__ArmState_InkStuck(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (work->stuckTimer != 0)
    work->stuckTimer--;

if (work->stuckTimer != 0)
    return;

Boss3Arm__SetAction(work, 14);
Boss3Arm__SetHitHandlers(work, 9);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x400
	ldrh r1, [r0, #0x74]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x74]
	add r0, r4, #0x400
	ldrh r0, [r0, #0x74]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0xe
	bl Boss3Arm__SetAction
	mov r0, r4
	mov r1, #9
	bl Boss3Arm__SetHitHandlers
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// turns a sweeping arm, to one side or the other, faster each frame
NONMATCH_FUNC void Boss3Arm__AccelerateSweep(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (work->stage->boss->attackData.word[0] == 0)
    work->angle = (s16)work->angle - (s16)work->move.spin.speed;
else
    work->angle = (s16)work->angle + (s16)work->move.spin.speed;

work->move.spin.speed += 5;
if (work->move.spin.speed > work->move.spin.max)
    work->move.spin.speed = work->move.spin.max;
#else
    // clang-format off
	ldr r1, [r0, #0x374]
	ldr r1, [r1, #0x374]
	ldr r1, [r1, #0xaf0]
	cmp r1, #0
	add r1, r0, #0x400
	ldreqsh r3, [r1, #0x44]
	ldreqsh r2, [r1, #0x78]
	subeq r2, r3, r2
	beq _0216B02C
	ldrsh r3, [r1, #0x44]
	ldrsh r2, [r1, #0x78]
	add r2, r3, r2
_0216B02C:
	add r0, r0, #0x400
	strh r2, [r1, #0x44]
	ldrh r1, [r0, #0x78]
	add r1, r1, #5
	strh r1, [r0, #0x78]
	ldrh r2, [r0, #0x7a]
	ldrh r1, [r0, #0x78]
	cmp r1, r2
	strhih r2, [r0, #0x78]
	bx lr

// clang-format on
#endif
}

// an arm comes up beside the player to sweep at him
NONMATCH_FUNC void Boss3Arm__ArmState_SweepRise(Boss3Arm *work)
{
#ifdef NON_MATCHING
Boss3 *boss = work->stage->boss;

BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 9, NULL, FALSE);
work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
Boss3Arm__SetHitHandlers(work, 11);

if (boss->attackData.word[0] != 0)
    work->angle = boss->playerPos - 0x18E4;
else
    work->angle = boss->playerPos + 0x18E4;

work->counter            = work->angle;
work->move.spin.speed = 0;
work->move.spin.max   = Boss3Stage__GetSweepSpeed(work->stage);
work->stateArm = Boss3Arm__ArmState_AwaitSweepRise;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r5, r0
	ldr r1, [r5, #0x374]
	add r0, r5, #0xcc
	ldr r4, [r1, #0x374]
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	ldr r2, [r5, #0x368]
	add r0, r0, #0x400
	mov r3, #9
	bl BossHelpers__SetAnimation
	ldr r1, [r5, #0x20]
	mov r0, r5
	bic r1, r1, #0x20
	str r1, [r5, #0x20]
	ldr r2, [r5, #0x230]
	mov r1, #0xb
	bic r2, r2, #4
	str r2, [r5, #0x230]
	ldr r2, [r5, #0x270]
	orr r2, r2, #4
	str r2, [r5, #0x270]
	ldr r2, [r5, #0x2b0]
	bic r2, r2, #4
	str r2, [r5, #0x2b0]
	bl Boss3Arm__SetHitHandlers
	ldr r0, [r4, #0xaf0]
	cmp r0, #0
	add r0, r4, #0xa00
	beq _0216B0E8
	ldrsh r2, [r0, #0xd6]
	ldr r0, =0xFFFFE71C
	add r1, r5, #0x400
	add r0, r2, r0
	b _0216B0F8
_0216B0E8:
	ldrsh r0, [r0, #0xd6]
	add r1, r5, #0x400
	add r0, r0, #0xe4
	add r0, r0, #0x1800
_0216B0F8:
	strh r0, [r1, #0x44]
	ldrh r0, [r1, #0x44]
	strh r0, [r1, #0x7c]
	add r0, r5, #0x400
	mov r1, #0
	strh r1, [r0, #0x78]
	ldr r0, [r5, #0x374]
	bl Boss3Stage__GetSweepSpeed
	add r1, r5, #0x400
	ldr r2, =Boss3Arm__ArmState_AwaitSweepRise
	strh r0, [r1, #0x7a]
	str r2, [r5, #0x378]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// waits for the arm to be up
NONMATCH_FUNC void Boss3Arm__ArmState_AwaitSweepRise(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
    work->stateArm = Boss3Arm__ArmState_StartSweep;
#else
    // clang-format off
	add r1, r0, #0x500
	ldrh r1, [r1, #0xd8]
	tst r1, #0x8000
	ldrne r1, =Boss3Arm__ArmState_StartSweep
	strne r1, [r0, #0x378]
	bx lr

// clang-format on
#endif
}

// starts to sweep
NONMATCH_FUNC void Boss3Arm__ArmState_StartSweep(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 10, NULL, TRUE);
work->move.spin.speed = 0;
work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_Sweep;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r2, #1
	mov r4, r0
	str r2, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0xa
	bl BossHelpers__SetAnimation
	add r0, r4, #0x400
	mov r1, #0
	strh r1, [r0, #0x78]
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_Sweep
	orr r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	orr r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	bic r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// sweeps until it has turned far enough
NONMATCH_FUNC void Boss3Arm__ArmState_Sweep(Boss3Arm *work)
{
#ifdef NON_MATCHING
s32 turned;
if (work->stage->boss->attackData.word[0] != 0)
    turned = (s16)work->angle - (s16)work->counter;
else
    turned = (s16)work->counter - (s16)work->angle;

if ((u16)turned >= 0x31C8)
{
    work->stateArm = Boss3Arm__ArmState_StartSweepSink;
    return;
}

Boss3Arm__AccelerateSweep(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x374]
	ldr r1, [r1, #0x374]
	ldr r1, [r1, #0xaf0]
	cmp r1, #0
	add r1, r0, #0x400
	ldrnesh r2, [r1, #0x44]
	ldrnesh r1, [r1, #0x7c]
	ldreqsh r2, [r1, #0x7c]
	ldreqsh r1, [r1, #0x44]
	sub r1, r2, r1
	mov r1, r1, lsl #0x10
	mov r2, r1, lsr #0x10
	ldr r1, =0x000031C8
	cmp r2, r1
	ldrhs r1, =Boss3Arm__ArmState_StartSweepSink
	strhs r1, [r0, #0x378]
	ldmhsia sp!, {r3, pc}
	bl Boss3Arm__AccelerateSweep
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// goes down after the sweep
NONMATCH_FUNC void Boss3Arm__ArmState_StartSweepSink(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 11, NULL, FALSE);
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_SweepSink;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0xb
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_SweepSink
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	bic r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	orr r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// under the water again
NONMATCH_FUNC void Boss3Arm__ArmState_SweepSink(Boss3Arm *work)
{
#ifdef NON_MATCHING
if ((work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
Boss3Arm__SetAction(work, 15);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	add r1, r0, #0x500
	ldrh r1, [r1, #0xd8]
	tst r1, #0x8000
	ldmeqia sp!, {r3, pc}
	ldr r2, [r0, #0x230]
	mov r1, #0xf
	bic r2, r2, #4
	str r2, [r0, #0x230]
	ldr r2, [r0, #0x270]
	bic r2, r2, #4
	str r2, [r0, #0x270]
	ldr r2, [r0, #0x2b0]
	bic r2, r2, #4
	str r2, [r0, #0x2b0]
	bl Boss3Arm__SetAction
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// a sweeping arm hit on the weak point
NONMATCH_FUNC void Boss3Arm__Action_SweepHit(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 12, NULL, FALSE);
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_SweepFall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #0xc
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_SweepFall
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	bic r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	bic r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// falls
NONMATCH_FUNC void Boss3Arm__ArmState_SweepFall(Boss3Arm *work)
{
#ifdef NON_MATCHING
if ((work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

Boss3Arm__SetAction(work, 15);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	add r1, r0, #0x500
	ldrh r1, [r1, #0xd8]
	tst r1, #0x8000
	ldmeqia sp!, {r3, pc}
	mov r1, #0xf
	bl Boss3Arm__SetAction
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}

// a sweeping arm that was hit holds still for three seconds
NONMATCH_FUNC void Boss3Arm__ArmState_InitSweepHit(Boss3Arm *work)
{
#ifdef NON_MATCHING
work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] |= ANIMATORMDL_FLAG_STOPPED;
work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_ENABLED;
Boss3Arm__SetHitHandlers(work, 12);
work->stuckTimer = 180;
work->stateArm = Boss3Arm__ArmState_SweepHit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r2, r4, #0x500
	ldrh r3, [r2, #0xd8]
	mov r1, #0xc
	orr r3, r3, #1
	strh r3, [r2, #0xd8]
	ldr r2, [r4, #0x230]
	orr r2, r2, #4
	str r2, [r4, #0x230]
	ldr r2, [r4, #0x270]
	bic r2, r2, #4
	str r2, [r4, #0x270]
	ldr r2, [r4, #0x2b0]
	orr r2, r2, #4
	str r2, [r4, #0x2b0]
	bl Boss3Arm__SetHitHandlers
	add r0, r4, #0x400
	mov r2, #0xb4
	ldr r1, =Boss3Arm__ArmState_SweepHit
	strh r2, [r0, #0x74]
	str r1, [r4, #0x378]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// gives way
NONMATCH_FUNC void Boss3Arm__ArmState_SweepHit(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (work->stuckTimer != 0)
    work->stuckTimer--;

if (work->stuckTimer != 0)
    return;

Boss3Arm__Action_SweepHit(work);
Boss3Arm__SetHitHandlers(work, 0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x400
	ldrh r1, [r0, #0x74]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x74]
	add r0, r4, #0x400
	ldrh r0, [r0, #0x74]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss3Arm__Action_SweepHit
	mov r0, r4
	mov r1, #0
	bl Boss3Arm__SetHitHandlers
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// one frame
NONMATCH_FUNC void Boss3Arm__ArmState_InitSweepGone(Boss3Arm *work)
{
#ifdef NON_MATCHING
work->stateArm = Boss3Arm__ArmState_SweepGone;
#else
    // clang-format off
	ldr r1, =Boss3Arm__ArmState_SweepGone
	str r1, [r0, #0x378]
	bx lr

// clang-format on
#endif
}

// back under the water
NONMATCH_FUNC void Boss3Arm__ArmState_SweepGone(Boss3Arm *work)
{
#ifdef NON_MATCHING
Boss3Arm__SetAction(work, 0);
#else
    // clang-format off
	ldr ip, =Boss3Arm__SetAction
	mov r1, #0
	bx ip

// clang-format on
#endif
}

// one frame
NONMATCH_FUNC void Boss3Arm__ArmState_InitSweepDone(Boss3Arm *work)
{
#ifdef NON_MATCHING
work->stateArm = Boss3Arm__ArmState_SweepDone;
#else
    // clang-format off
	ldr r1, =Boss3Arm__ArmState_SweepDone
	str r1, [r0, #0x378]
	bx lr

// clang-format on
#endif
}

// back under the water
NONMATCH_FUNC void Boss3Arm__ArmState_SweepDone(Boss3Arm *work)
{
#ifdef NON_MATCHING
Boss3Arm__SetAction(work, 0);
#else
    // clang-format off
	ldr ip, =Boss3Arm__SetAction
	mov r1, #0
	bx ip

// clang-format on
#endif
}

// an arm comes up for the last attack
NONMATCH_FUNC void Boss3Arm__ArmState_LastRise(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 3, NULL, FALSE);
work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
Boss3Arm__SetHitHandlers(work, 13);
work->stateArm = Boss3Arm__ArmState_AwaitLastRise;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #3
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x20]
	mov r0, r4
	bic r2, r1, #0x20
	mov r1, #0xd
	str r2, [r4, #0x20]
	bl Boss3Arm__SetHitHandlers
	ldr r0, =Boss3Arm__ArmState_AwaitLastRise
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// waits for the arm to be up
NONMATCH_FUNC void Boss3Arm__ArmState_AwaitLastRise(Boss3Arm *work)
{
#ifdef NON_MATCHING
if (work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED)
    work->stateArm = Boss3Arm__ArmState_StartLastStrike;
#else
    // clang-format off
	add r1, r0, #0x500
	ldrh r1, [r1, #0xd8]
	tst r1, #0x8000
	ldrne r1, =Boss3Arm__ArmState_StartLastStrike
	strne r1, [r0, #0x378]
	bx lr

// clang-format on
#endif
}

// starts the last strike
NONMATCH_FUNC void Boss3Arm__ArmState_StartLastStrike(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 5, NULL, FALSE);
work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_LastStrike;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #5
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x270]
	ldr r0, =Boss3Arm__ArmState_LastStrike
	orr r1, r1, #4
	str r1, [r4, #0x270]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// strikes
NONMATCH_FUNC void Boss3Arm__ArmState_LastStrike(Boss3Arm *work)
{
#ifdef NON_MATCHING
if ((work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

PlayHandleStageSfx(work->gameWork.objWork.sequencePlayerPtr, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OCTOPUS_ATTACK);
Boss3Arm__SetAction(work, 22);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r0, r4, #0x500
	ldrh r0, [r0, #0xd8]
	tst r0, #0x8000
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r1, #0
	mov r0, #0xa0
	str r1, [sp]
	sub r1, r0, #0xa1
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r0, r4
	mov r1, #0x16
	bl Boss3Arm__SetAction
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// lies where it struck
NONMATCH_FUNC void Boss3Arm__ArmState_InitLastLie(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 6, NULL, TRUE);
work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag |= OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_LastLie;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r2, #1
	mov r4, r0
	str r2, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #6
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_LastLie
	orr r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	bic r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	orr r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// Do nothing
void Boss3Arm__ArmState_LastLie(Boss3Arm *work)
{
    // Do nothing
}

// goes back down
NONMATCH_FUNC void Boss3Arm__ArmState_StartLastSink(Boss3Arm *work)
{
#ifdef NON_MATCHING
BossHelpers__SetAnimation(&work->aniArm, B3D_ANIM_JOINT_ANIM, work->assets.aniJoints, 7, NULL, FALSE);
work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
work->stateArm = Boss3Arm__ArmState_LastSink;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	str r1, [sp]
	mov r4, r0
	str r1, [sp, #4]
	add r0, r4, #0xcc
	ldr r2, [r4, #0x368]
	add r0, r0, #0x400
	mov r3, #7
	bl BossHelpers__SetAnimation
	ldr r1, [r4, #0x230]
	ldr r0, =Boss3Arm__ArmState_LastSink
	bic r1, r1, #4
	str r1, [r4, #0x230]
	ldr r1, [r4, #0x270]
	bic r1, r1, #4
	str r1, [r4, #0x270]
	ldr r1, [r4, #0x2b0]
	bic r1, r1, #4
	str r1, [r4, #0x2b0]
	str r0, [r4, #0x378]
	add sp, sp, #8
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

// under the water again
NONMATCH_FUNC void Boss3Arm__ArmState_LastSink(Boss3Arm *work)
{
#ifdef NON_MATCHING
if ((work->aniArm.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) == 0)
    return;

Boss3Arm__SetAction(work, 0);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	add r1, r0, #0x500
	ldrh r1, [r1, #0xd8]
	tst r1, #0x8000
	ldmeqia sp!, {r3, pc}
	mov r1, #0
	bl Boss3Arm__SetAction
	ldmia sp!, {r3, pc}

// clang-format on
#endif
}