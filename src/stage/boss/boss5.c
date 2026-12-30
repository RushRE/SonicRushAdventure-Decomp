#include <stage/boss/boss5.h>
#include <stage/boss/bossPlayerHelpers.h>
#include <stage/boss/bossFX.h>
#include <stage/core/titleCard.h>
#include <stage/core/bgmManager.h>
#include <game/stage/eventManager.h>
#include <game/object/objDraw.h>
#include <game/graphics/drawFadeTask.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/screenEffect.h>
#include <game/util/akUtil.h>
#include <game/stage/stageAssets.h>
#include <stage/core/hud.h>
#include <stage/player/player.h>
#include <game/game/gameState.h>
#include <game/stage/gameSystem.h>
#include <game/stage/bossArena.h>
#include <game/audio/spatialAudio.h>
#include <game/stage/mapFarSys.h>
#include <game/graphics/screenShake.h>
#include <game/graphics/background.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/pixelsQueue.h>
#include <game/graphics/swapBuffer3D.h>
#include <game/object/objectManager.h>
#include <game/object/objAction.h>
#include <game/math/mtMath.h>
#include <resources/narc/z5boss_act_lz7.h>

// --------------------
// VARIABLES
// --------------------

extern const struct PlayerPhysicsStats gPlayerPhysicsStats[CHARACTER_COUNT];

static Task *sBoss5StageTask;

static const char aZ5HandPl[] = "z5_hand_pl";
static const char aZ5HeadPl[] = "z5_head_pl";
static const char aZ5BodyPl[] = "z5_body_pl";
static const char aZ5WeekPl[] = "z5_week_pl";
static const char aZ5TailPl[] = "z5_tail_pl";
static const char aZ5SidePl[] = "z5_side_pl";
static const char aZ5FacePl[] = "z5_face_pl";
static const char aZ5JointPl[] = "z5_joint_pl";
static const char aZ5MousePl[] = "z5_mouse_pl";
static const char aZ5BackAPl[] = "z5_back_a_pl";
static const char aZ5SideToPl[] = "z5_side_to_pl";
static const char aZ5ToothAPl[] = "z5_tooth_a_pl";
static const char aZ5TailTopPl[] = "z5_tail_top_pl";
static const char aBoss5Nsbta[] = "/boss5.nsbta";
static const char aBoss5Nsbca[] = "/boss5.nsbca";
static const char aBodyWeak[] = "body_weak";
static const char aBodyCenter[] = "body_center";
static const char aExc_6[] = "exc";
static const char aBoss5Nsbma[] = "/boss5.nsbma";
static const char aBoss5Nsbva[] = "/boss5.nsbva";
static const u16 sBoss5MouthOpenTimeRematch[2] = { 300, 180 };
static const s16 sBoss5PhaseHealth[2] = { 675, 337 };
static const u16 sBoss5MouthOpenTime[4] = { 180, 60, 0x1000, 0 };
static const u16 sBoss5SecondsPositions[4] = { 123, 40, 103, 40 };
static const u16 sBoss5CentisecondsPositions[4] = { 160, 36, 149, 36 };
static u16 sBoss5CountdownDuration[2][3] = { { 1800, 1800, 1800 }, { 1800, 1800, 1800 } };
static const u32 sBoss5FloorDamage[3] = { 0, 1, 2 };
static const VecFx32 sBoss5MainCameraUp = { 0, 0x1000, 0 };
static const VecFx32 sBoss5SubCameraUp = { 0, 0x1000, 0 };
static const u16 sBoss5BiteRestTime[2][3] = { { 480, 420, 360 }, { 360, 300, 240 } };
static const u16 sBoss5FishDelay[2][3] = { { 120, 3, 30 }, { 60, 3, 30 } };
static const u16 sBoss5BiteRestTimeRematch[2][3] = { { 180, 150, 120 }, { 120, 90, 60 } };
static const fx32 sBoss5MissileSpeed[4] = { 0x1000, 0x1800, 0x2000, 0x2800 };
static const fx32 sBoss5IcicleSpeed[4] = { 0x1000, 0x1800, 0x2000, 0x2800 };
static const u16 sBoss5FishLimit[2][6] = { { 2, 2, 1, 1, 0, 0 }, { 3, 3, 2, 2, 1, 1 } };
static const fx32 sBoss5SeaWidth[6] = { 0x149FB0, 0x107FC0, 0xC5FD0, 0x83FE0, 0x41FF0, 0 };
static const u32 sBoss5InsidePartOrder[16] = { 0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0, 0 };

static const char *sBoss5PaletteNames[] = { aZ5BackAPl, aZ5BodyPl, aZ5FacePl, aZ5HandPl, aZ5HeadPl, aZ5JointPl, aZ5MousePl, aZ5SidePl, aZ5SideToPl, aZ5TailPl, aZ5TailTopPl, aZ5ToothAPl, aZ5WeekPl };
static const char sBoss5EmptyPath[] = "";

// --------------------
// FUNCTION DECLS
// --------------------

static void Boss5__GetSplashMatrix(FXMatrix43 *mtx);
static void Boss5__LoadAssets(Boss5Assets *assets);
static void Boss5__InitCountdownSprites(Boss5Stage *work);
static void Boss5__ReleaseCountdownSprites(Boss5Stage *work);
static void Boss5Stage__UpdateNumberSprites(Boss5Stage *work);
static void Boss5Stage__DrawSprites(Boss5Stage *work);
static BOOL Boss5Stage__ViewOutCheck(fx32 x, fx32 y, s16 offset, s16 sLeft, s16 sTop, s16 sRight, s16 sBottom);
static BOOL Boss5Stage__ViewCheck(StageTask *work);
static void Boss5SeaFish__Draw(void);
static void Boss5Stage__DrawCommonObject(void);
static void Boss5Stage__ResetLifeSupports(void);
static BOOL Boss5Stage__DestroyedLifeSupport(s32 id);
static void Boss5Stage__RemoveLifeSupport(s32 id, BOOL destroyed);
static void *Boss5Stage__GetHeightMasks(void);
static BOOL Boss5Stage__CheckCanSpawn(MapObject *mapObject);
static void Boss5Stage__AddEnemy(void);
static void Boss5Stage__RemoveEnemy(void);
static u16 Boss5__GetBossPhase(Boss5Stage *stage);
static u16 Boss5Stage__GetBiteRestTime(Boss5Stage *stage);
static u16 Boss5Stage__GetMouthOpenTime(Boss5Stage *stage);
static u16 Boss5Stage__GetCountdownDuration(Boss5Stage *stage);
static u16 Boss5Stage__GetFishLimit(Boss5Stage *stage);
static u16 Boss5__GetFishDelay(void);
static u32 Boss5Stage__GetFloorDamage(Boss5Stage *stage);
static void Boss5MapChunk__State_Active(Boss5Object *work);
static void Boss5MapChunk__Draw(void);
static void Boss5MissileLauncher__State_Active(Boss5Launcher *work);
static void Boss5Battery__State_Active(Boss5Battery *work);
static void Boss5Missile__Destructor(Task *task);
static void Boss5Missile__OnHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void Boss5IcicleSpawner__State_Active(Boss5IcicleSpawner *work);
static void Boss5HangingIcicle__State_Active(Boss5Icicle *work);
static void Boss5FreezeArea__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void Boss5WaterArea__State_Active(Boss5WaterArea *work);
static void Boss5EnemyFish__State_Active(Boss5Object *work);
static void Boss5EnemyFish__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void Boss5SeaFish__State_Active(Boss5Fish *work);
static void Boss5SeaFish__Destructor(Task *task);
static void Boss5SeaFish__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void Boss5Stage__SpawnFish(fx32 x);
static void Boss5LifeSupport__Destructor(Task *task);
static BOOL Boss5Stage__CheckCanSpawnLifeSupport(MapObject *mapObject);
static void Boss5LifeSupport__BurstBombs(StageTask *work);
static void Boss5LifeSupport__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void Boss5Shutter__Destructor(Task *task);
static void Boss5PlayerFreezeEffect__State_Active(Boss5FreezeEffect *work);
static Boss5Tsunami *Boss5Tsunami__Create(void);
static void Boss5Tsunami__State_Active(Boss5Tsunami *work);
static void Boss5Tsunami__Destructor(Task *task);
static void Boss5Core__State_Active(Boss5Object *work);
static void Boss5Core__Destructor(Task *task);
static void Boss5Core__Draw(void);
static void Boss5Core__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static BOOL Boss5Stage__IsInside(Boss5Stage *work);
static void Boss5Stage__ShakeCameras(void);
static void Boss5Stage__FollowMapCamera(Boss5Stage *work);
static void Boss5Stage__PlaceInsideParts(Boss5Stage *work);
static void Boss5Stage__HandleWarningLight(Boss5Stage *work);
static void Boss5Stage__StartWarningLight(Boss5Stage *work);
static void Boss5Stage__StopWarningLight(Boss5Stage *work);
static void Boss5Stage__State_Active(Boss5Stage *work);
static void Boss5Stage__Destructor(Task *task);
static void Boss5Stage__Draw(void);
static void Boss5Stage__StageState_Init(Boss5Stage *work);
static void Boss5Stage__StageState_WaitTitleCard(Boss5Stage *work);
static void Boss5Stage__StageState_Fight(Boss5Stage *work);
static fx32 Boss5Sea__GetWidth(u32 size);
static void Boss5Sea__State_Active(Boss5Sea *work);
static void Boss5Sea__Destructor(Task *task);
static void Boss5Sea__Draw(void);
static void Boss5Sea__SetSize(Boss5Sea *work, u32 size);
static fx32 Boss5__GetSeaLevel(Boss5Sea *work);
static fx32 Boss5__GetFrame(Boss5 *work);
static void Boss5__SetAnimation(Boss5 *work, u32 animID, BOOL loop);
static BOOL Boss5__IsAnimFinished(Boss5 *work);
static void Boss5__PlayHitPaletteAnim(Boss5 *work);
static void Boss5__HandleHitPaletteAnim(Boss5 *work);
static void Boss5__DisableCollider(s32 id, Boss5 *work);
static void Boss5__EnableCollider(s32 id, Boss5 *work);
static void Boss5__State_Active(Boss5 *work);
static void Boss5__Destructor(Task *task);
static void Boss5__Draw(void);
static void Boss5__Collide(void);
static void Boss5__OnDefend_WeakPoint(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void Boss5__OnDefend_MouthEntry(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
static void Boss5__InitEffect(Boss5 *work);
static void Boss5__ReleaseEffect(Boss5 *work);
static void Boss5__HandleRoar(Boss5 *work);
static void Boss5__StartRoar(Boss5 *work);
static void Boss5__StopRoar(Boss5 *work);
static void Boss5__Action_Init(Boss5 *work);
static void Boss5__Action_CirclePlayer(Boss5 *work);
static void Boss5__Action_Bite(Boss5 *work);
static void Boss5__Action_BiteAgain(Boss5 *work);
static void Boss5__Action_Devour(Boss5 *work);
static void Boss5__Action_OpenMouth(Boss5 *work);
static void Boss5__Action_HurtEject(Boss5 *work);
static void Boss5__Action_EnterMouth(Boss5 *work);
static void Boss5__Action_InsideBody(Boss5 *work);
static void Boss5__Action_CountdownEject(Boss5 *work);
static void Boss5__Action_Stun(Boss5 *work);
static void Boss5__Action_Die(Boss5 *work);
static void Boss5__BossState_Init(Boss5 *work);
static void Boss5__SetupMainCamera(Boss5 *work);
static void Boss5__SetupSubCamera(Boss5 *work);
static void Boss5__BossState_CircleStart(Boss5 *work);
static void Boss5__BossState_CircleWait(Boss5 *work);
static void Boss5__BossState_BiteStart(Boss5 *work);
static void Boss5__BossState_BiteDive(Boss5 *work);
static void Boss5__BossState_BiteDiveWait(Boss5 *work);
static void Boss5__BossState_BiteHideStart(Boss5 *work);
static void Boss5__BossState_BiteHide(Boss5 *work);
static void Boss5__BossState_BiteRushStart(Boss5 *work);
static void Boss5__BossState_BiteRush(Boss5 *work);
static void Boss5__BossState_BiteChomp(Boss5 *work);
static void Boss5__BossState_BiteChompWait(Boss5 *work);
static void Boss5__BossState_BiteRestStart(Boss5 *work);
static void Boss5__BossState_BiteRest(Boss5 *work);
static void Boss5__BossState_BiteLeave(Boss5 *work);
static void Boss5__BossState_BiteLeaveWait(Boss5 *work);
static void Boss5__BossState_BiteReturn(Boss5 *work);
static void Boss5__BossState_BiteReturnWait(Boss5 *work);
static void Boss5__BossState_DevourStart(Boss5 *work);
static void Boss5__BossState_DevourWait(Boss5 *work);
static void Boss5__BossState_Devour(Boss5 *work);
static void Boss5__BossState_DevourEnd(Boss5 *work);
static void Boss5__BossState_MouthRear(Boss5 *work);
static void Boss5__BossState_MouthRearWait(Boss5 *work);
static void Boss5__BossState_MouthOpenStart(Boss5 *work);
static void Boss5__BossState_MouthOpen(Boss5 *work);
static void Boss5__BossState_MouthClose(Boss5 *work);
static void Boss5__BossState_MouthCloseWait(Boss5 *work);
static void Boss5__BossState_HurtStart(Boss5 *work);
static void Boss5__BossState_HurtWait(Boss5 *work);
static void Boss5__BossState_EnterStart(Boss5 *work);
static void Boss5__BossState_EnterWaitLand(Boss5 *work);
static void Boss5__BossState_EnterWait(Boss5 *work);
static void Boss5__BossState_EnterFadeInit(Boss5 *work);
static void Boss5__BossState_EnterFadeOut(Boss5 *work);
static void Boss5__BossState_EnterWarp(Boss5 *work);
static void Boss5__BossState_EnterFadeInSub(Boss5 *work);
static void Boss5__BossState_EnterFadeInInit(Boss5 *work);
static void Boss5__BossState_EnterFadeInMain(Boss5 *work);
static void Boss5__BossState_InsideStart(Boss5 *work);
static void Boss5__BossState_InsideCountdown(Boss5 *work);
static void Boss5__BossState_EjectStart(Boss5 *work);
static void Boss5__BossState_EjectWaitWave(Boss5 *work);
static void Boss5__BossState_EjectHit(Boss5 *work);
static void Boss5__BossState_EjectCarry(Boss5 *work);
static void Boss5__BossState_EjectDarkStart(Boss5 *work);
static void Boss5__BossState_EjectDark(Boss5 *work);
static void Boss5__BossState_EjectSpout(Boss5 *work);
static void Boss5__BossState_EjectFly(Boss5 *work);
static void Boss5__BossState_EjectHide(Boss5 *work);
static void Boss5__BossState_EjectLand(Boss5 *work);
static void Boss5__BossState_EjectResume(Boss5 *work);
static void Boss5__BossState_EjectSurface(Boss5 *work);
static void Boss5__BossState_StunStart(Boss5 *work);
static void Boss5__BossState_StunFall(Boss5 *work);
static void Boss5__BossState_StunLie(Boss5 *work);
static void Boss5__BossState_StunFadeIn(Boss5 *work);
static void Boss5__BossState_StunBegin(Boss5 *work);
static void Boss5__BossState_StunWait(Boss5 *work);
static void Boss5__BossState_StunRecover(Boss5 *work);
static void Boss5__BossState_StunRecoverWait(Boss5 *work);
static void Boss5__BossState_StunGetUp(Boss5 *work);
static void Boss5__BossState_StunGetUpWait(Boss5 *work);
static void Boss5__BossState_StunDive(Boss5 *work);
static void Boss5__BossState_StunDiveWait(Boss5 *work);
static void Boss5__BossState_StunReturn(Boss5 *work);
static void Boss5__BossState_StunSurface(Boss5 *work);
static void Boss5__DarkenBackground(Boss5 *work);
static void Boss5__BossState_DieStart(Boss5 *work);
static void Boss5__BossState_DieWait(Boss5 *work);
static void Boss5__BossState_DieFadeInit(Boss5 *work);
static void Boss5__BossState_DieExplosions(Boss5 *work);
static void Boss5__BossState_DieBigExplosion(Boss5 *work);
static void Boss5__BossState_DieRestore(Boss5 *work);
static void Boss5__BossState_DieEnd(Boss5 *work);

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
// the whale's stage: sky, the inside of the whale, the back of the whale and the countdown
NONMATCH_FUNC Boss5Stage *Boss5Stage__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

Task *task = CreateStageTask(Boss5Stage__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5Stage);
sBoss5StageTask  = task;

Boss5Stage *work = TaskGetWork(task, Boss5Stage);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss5Stage__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss5Stage__Draw);
work->gameWork.objWork.flag |= 0x12;
work->gameWork.objWork.displayFlag |= 0x2184;
work->gameWork.objWork.moveFlag |= 0xA300;
work->gameWork.objWork.scale.x = 0x34CC;
work->gameWork.objWork.scale.y = 0x34CC;
work->gameWork.objWork.scale.z = 0x34CC;
work->health      = 1024;
work->waterHeight = -y;
work->fishTimer   = -1;
MI_CpuFill8(work->heightMasks, 0x88, sizeof(work->heightMasks));

Boss5__LoadAssets(&work->assets);
BossHelpers__InitLights(&work->lightConfig);
BossHelpers__InitLights(&work->lightConfigObject);
BossHelpers__Model__InitSystem();

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniSky, sBoss5EmptyPath, 0, &gBossAssetFileList[2], NULL);
work->gameWork.objWork.obj_3d = NULL;
{
    fx32 height = TaskGetWork(sBoss5StageTask, Boss5Stage)->waterHeight;
    fx32 width  = Boss5Sea__GetWidth(0);

    work->aniSky.ani.work.translation.x = width >> 1;
    work->aniSky.ani.work.translation.y = height;
    work->aniSky.ani.work.translation.z = 0;
}
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->aniSky, aBoss5Nsbta, NULL, gGameArchiveStage);
BossHelpers__SetAnimation(&work->aniSky.ani, B3D_ANIM_TEX_ANIM, work->aniSky.resources[B3D_RESOURCE_TEX_ANIM], 0, NULL, FALSE);

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniWhaleBack, sBoss5EmptyPath, 8, &gBossAssetFileList[2], NULL);
work->gameWork.objWork.obj_3d            = NULL;
work->aniWhaleBack.ani.work.scale.x      = 0x3E8000;
work->aniWhaleBack.ani.work.scale.y      = 0x3E8000;
work->aniWhaleBack.ani.work.scale.z      = 0x3E8000;
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->aniWhaleBack, aBoss5Nsbta, NULL, gGameArchiveStage);
BossHelpers__SetAnimation(&work->aniWhaleBack.ani, B3D_ANIM_TEX_ANIM, work->aniWhaleBack.resources[B3D_RESOURCE_TEX_ANIM], 1, NULL, TRUE);

for (s32 i = 0; i < 2; i++)
{
    ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniInside[i], sBoss5EmptyPath, i + 6, &gBossAssetFileList[2], NULL);
    work->gameWork.objWork.obj_3d = NULL;
}

for (s32 i = 0; i < 8; i++)
{
    InitPaletteAnimator(&work->aniPalette[i], work->assets.bpaStage, i, ANIMATORBPA_FLAG_CAN_LOOP, 0, VRAMKEY_TO_ADDR(VRAMSystem__VRAM_PALETTE_BG[0]));
}

work->boss = (Boss5 *)GameObject__SpawnObject(0x122, x, y, 0, 0, 0, 0, 0, 0);
work->sea  = (Boss5Sea *)GameObject__SpawnObject(0x123, Boss5Sea__GetWidth(0) >> 1, y, 0, 0, 0, 0, 0, 0);
InitSpatialAudioConfig();
work->stageState = Boss5Stage__StageState_Init;

return work;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x1c
	mov r5, r0
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	ldr r0, =0x00001130
	str r1, [sp, #0x14]
	str r2, [sp, #0x18]
	str r0, [sp, #8]
	mov r2, #0
	ldr r0, =StageTask_Main
	ldr r1, =Boss5Stage__Destructor
	mov r3, r2
	bl TaskCreate_
	ldr r1, =sBoss5StageTask
	str r0, [r1]
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x00001130
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	ldr r2, [sp, #0x14]
	ldr r3, [sp, #0x18]
	mov r0, r4
	mov r1, r5
	bl GameObject__InitFromObject
	mov r0, r4
	ldr r1, =Boss5Stage__State_Active
	add r0, #0xf4
	str r1, [r0]
	mov r0, r4
	ldr r1, =Boss5Stage__Draw
	add r0, #0xfc
	str r1, [r0]
	ldr r1, [r4, #0x18]
	mov r0, #0x12
	orr r1, r0
	str r1, [r4, #0x18]
	ldr r2, [r4, #0x20]
	ldr r1, =0x00002184
	sub r0, #0x13
	orr r1, r2
	str r1, [r4, #0x20]
	mov r1, #0xa3
	ldr r2, [r4, #0x1c]
	lsl r1, r1, #8
	orr r1, r2
	str r1, [r4, #0x1c]
	ldr r1, =0x000034CC
	mov r2, #1
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	lsl r2, r2, #0xa
	str r1, [r4, #0x40]
	mov r1, r2
	sub r1, #0x74
	strh r2, [r4, r1]
	ldr r1, [sp, #0x18]
	neg r3, r1
	mov r1, r2
	sub r1, #0x70
	str r3, [r4, r1]
	mov r1, r2
	sub r1, #0x7e
	strh r0, [r4, r1]
	mov r0, #0xd3
	lsl r0, r0, #4
	add r0, r4, r0
	mov r1, #0x88
	bl MI_CpuFill8
	mov r0, #0xd9
	lsl r0, r0, #2
	add r0, r4, r0
	bl Boss5__LoadAssets
	mov r0, #0xe5
	lsl r0, r0, #2
	add r0, r4, r0
	bl BossHelpers__InitLights
	ldr r0, =0x000003C6
	add r0, r4, r0
	bl BossHelpers__InitLights
	bl BossHelpers__Model__InitSystem
	ldr r0, =0x0000040C
	ldr r2, =sBoss5EmptyPath
	add r5, r4, r0
	ldr r0, =gBossAssetFileList+0x00000010
	mov r3, #0
	str r0, [sp]
	mov r0, r4
	mov r1, r5
	str r3, [sp, #4]
	bl ObjAction3dNNModelLoad
	mov r0, #0x4b
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r4, r0]
	ldr r0, =sBoss5StageTask
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x39
	lsl r1, r1, #4
	ldr r6, [r0, r1]
	mov r0, #0
	bl Boss5Sea__GetWidth
	asr r0, r0, #1
	str r0, [r5, #0x48]
	str r6, [r5, #0x4c]
	mov r3, #0
	ldr r0, =gGameArchiveStage
	str r3, [r5, #0x50]
	ldr r0, [r0, #0]
	ldr r2, =aBoss5Nsbta
	str r0, [sp]
	mov r0, r4
	mov r1, r5
	bl ObjAction3dNNMotionLoad
	mov r3, #0
	str r3, [sp]
	mov r2, #0x56
	ldr r0, =0x0000040C
	str r3, [sp, #4]
	lsl r2, r2, #4
	ldr r2, [r4, r2]
	add r0, r4, r0
	mov r1, #3
	bl BossHelpers__SetAnimation
	ldr r0, =0x00000898
	ldr r2, =sBoss5EmptyPath
	add r5, r4, r0
	ldr r0, =gBossAssetFileList+0x00000010
	mov r1, r5
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, r4
	mov r3, #8
	bl ObjAction3dNNModelLoad
	mov r0, #0x4b
	mov r3, #0
	lsl r0, r0, #2
	str r3, [r4, r0]
	mov r0, #0xfa
	lsl r0, r0, #0xe
	str r0, [r5, #0x18]
	str r0, [r5, #0x1c]
	str r0, [r5, #0x20]
	ldr r0, =gGameArchiveStage
	ldr r2, =aBoss5Nsbta
	ldr r0, [r0, #0]
	mov r1, r5
	str r0, [sp]
	mov r0, r4
	bl ObjAction3dNNMotionLoad
	mov r0, #0
	str r0, [sp]
	mov r3, #1
	mov r2, #0x55
	str r3, [sp, #4]
	lsl r2, r2, #2
	ldr r2, [r5, r2]
	mov r0, r5
	mov r1, #3
	bl BossHelpers__SetAnimation
	ldr r0, =0x00000588
	mov r6, #0
	add r7, r4, r0
	mov r5, r6
_02173B3C:
	ldr r0, =gBossAssetFileList+0x00000010
	ldr r2, =sBoss5EmptyPath
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, r4
	mov r1, r7
	add r3, r6, #6
	bl ObjAction3dNNModelLoad
	mov r0, #0x4b
	lsl r0, r0, #2
	str r5, [r4, r0]
	add r0, #0x50
	add r6, r6, #1
	add r7, r7, r0
	cmp r6, #2
	blt _02173B3C
	ldr r0, =0x00000A14
	add r6, r4, r0
	ldr r0, =VRAMSystem__VRAM_PALETTE_BG
	ldr r7, [r0, #0]
_02173B68:
	mov r0, #0
	str r0, [sp]
	mov r1, #0x37
	lsl r2, r5, #0x10
	str r7, [sp, #4]
	lsl r1, r1, #4
	ldr r1, [r4, r1]
	mov r0, r6
	lsr r2, r2, #0x10
	mov r3, #2
	bl InitPaletteAnimator
	add r5, r5, #1
	add r6, #0x20
	cmp r5, #8
	blt _02173B68
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	str r3, [sp, #0xc]
	ldr r0, =0x00000122
	ldr r1, [sp, #0x14]
	ldr r2, [sp, #0x18]
	str r3, [sp, #0x10]
	bl GameObject__SpawnObject
	mov r1, #0xdd
	lsl r1, r1, #2
	str r0, [r4, r1]
	mov r0, #0
	bl Boss5Sea__GetWidth
	mov r1, r0
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	str r3, [sp, #0xc]
	ldr r0, =0x00000123
	ldr r2, [sp, #0x18]
	asr r1, r1, #1
	str r3, [sp, #0x10]
	bl GameObject__SpawnObject
	mov r1, #0xde
	lsl r1, r1, #2
	str r0, [r4, r1]
	bl InitSpatialAudioConfig
	mov r0, #0xdf
	ldr r1, =Boss5Stage__StageState_Init
	lsl r0, r0, #2
	str r1, [r4, r0]
	mov r0, r4
	add sp, #0x1c
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the whale: its three boxes (the weak point, the body and the mouth), its model and its palettes
NONMATCH_FUNC Boss5 *Boss5__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

Task *task = CreateStageTask(Boss5__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5);

Boss5 *work = TaskGetWork(task, Boss5);
TaskInitWork16(work);
work->stage = TaskGetWork(sBoss5StageTask, Boss5Stage);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss5__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss5__Draw);
SetTaskCollideFunc(&work->gameWork.objWork, Boss5__Collide);
work->gameWork.objWork.flag |= 0x10;
work->gameWork.objWork.displayFlag |= 0x180;
work->gameWork.objWork.moveFlag |= 0x9F00;
work->gameWork.objWork.scale.x = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z = FLOAT_TO_FX32(1.0);
{
    fx32 height = -TaskGetWork(sBoss5StageTask, Boss5Stage)->waterHeight;

    work->gameWork.objWork.position.x = 0;
    work->gameWork.objWork.position.y = height;
    work->gameWork.objWork.position.z = 0;
}
Boss5__LoadAssets(&work->assets);
work->sndHandles[0] = AllocSndHandle();
work->sndHandles[1] = AllocSndHandle();

ObjRect__SetAttackStat(&work->gameWork.colliders[0], 0, 0);
ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 2, 0x3F);
ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -8, -48, -32, 32, 32, 32);
work->gameWork.colliders[0].parent = &work->gameWork.objWork;
ObjRect__SetOnDefend(&work->gameWork.colliders[0], Boss5__OnDefend_WeakPoint);
Boss5__DisableCollider(0, work);

ObjRect__SetAttackStat(&work->gameWork.colliders[1], 3, 0x40);
ObjRect__SetDefenceStat(&work->gameWork.colliders[1], 3, 0x3F);
ObjRect__SetBox3D(&work->gameWork.colliders[1].rect, -110, -120, -32, 120, 120, 32);
work->gameWork.colliders[1].parent = &work->gameWork.objWork;
Boss5__DisableCollider(1, work);

ObjRect__SetAttackStat(&work->gameWork.colliders[2], 0, 0);
ObjRect__SetDefenceStat(&work->gameWork.colliders[2], 2, 0x3F);
ObjRect__SetBox3D(&work->gameWork.colliders[2].rect, -120, -120, -32, 120, 120, 32);
work->gameWork.colliders[2].parent = &work->gameWork.objWork;
ObjRect__SetOnDefend(&work->gameWork.colliders[2], Boss5__OnDefend_MouthEntry);
Boss5__DisableCollider(2, work);

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniBody, sBoss5EmptyPath, 0, &gBossAssetFileList[0], NULL);
work->gameWork.objWork.obj_3d         = NULL;
work->aniBody.ani.work.scale.x        = 0x34CC;
work->aniBody.ani.work.scale.y        = 0x34CC;
work->aniBody.ani.work.scale.z        = 0x34CC;
work->aniBody.ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
work->aniBody.ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->aniBody, aBoss5Nsbca, NULL, gGameArchiveStage);
NNS_G3dRenderObjSetCallBack(&work->aniBody.ani.renderObj, BossHelpers__Model__RenderCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_C);
BossHelpers__Model__Init(work->aniBody.ani.renderObj.resMdl, aBodyWeak, 30, NULL, NULL);
BossHelpers__Model__Init(work->aniBody.ani.renderObj.resMdl, aBodyCenter, 29, NULL, NULL);

NNSFndArchive arc;
NNS_FndMountArchive(&arc, aExc_6, gGameArchiveStage);
for (s32 i = 0; i < 13; i++)
{
    void *file = NNS_FndGetArchiveFileByIndex(&arc, i + 11);
    InitPaletteAnimator(&work->aniPalette[i], file, 0, ANIMATORBPA_FLAG_NONE, 5,
                        VRAMKEY_TO_ADDR(Asset3DSetup_GetPaletteFromName(NNS_G3dGetTex(gBossAssetFileList[0].fileData), sBoss5PaletteNames[i])));
}
BossHelpers__SetPaletteAnimations(work->aniPalette, 13, 0, FALSE);
NNS_FndUnmountArchive(&arc);

Boss5__Action_Init(work);

return work;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x78
	mov r5, r0
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #0xb3
	lsl r0, r0, #4
	mov r6, r1
	mov r7, r2
	str r0, [sp, #8]
	mov r2, #0
	ldr r0, =StageTask_Main
	ldr r1, =Boss5__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r2, #0xb3
	mov r0, #0
	mov r1, r4
	lsl r2, r2, #4
	bl MIi_CpuClear16
	ldr r0, =sBoss5StageTask
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0xdd
	lsl r1, r1, #2
	str r0, [r4, r1]
	mov r0, r4
	mov r1, r5
	mov r2, r6
	mov r3, r7
	bl GameObject__InitFromObject
	mov r0, r4
	ldr r1, =Boss5__State_Active
	add r0, #0xf4
	str r1, [r0]
	mov r0, r4
	ldr r1, =Boss5__Draw
	add r0, #0xfc
	str r1, [r0]
	mov r1, #0x42
	ldr r0, =Boss5__Collide
	lsl r1, r1, #2
	str r0, [r4, r1]
	ldr r2, [r4, #0x18]
	mov r0, #0x10
	orr r2, r0
	str r2, [r4, #0x18]
	ldr r2, [r4, #0x20]
	add r1, #0x78
	orr r1, r2
	str r1, [r4, #0x20]
	mov r1, #0x9f
	ldr r2, [r4, #0x1c]
	lsl r1, r1, #8
	orr r1, r2
	str r1, [r4, #0x1c]
	lsl r0, r0, #8
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	ldr r0, =sBoss5StageTask
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x39
	lsl r1, r1, #4
	ldr r0, [r0, r1]
	sub r1, #0x2c
	neg r2, r0
	mov r0, #0
	str r0, [r4, #0x44]
	str r2, [r4, #0x48]
	str r0, [r4, #0x4c]
	add r0, r4, r1
	bl Boss5__LoadAssets
	bl AllocSndHandle
	mov r1, #0xb2
	lsl r1, r1, #4
	str r0, [r4, r1]
	bl AllocSndHandle
	ldr r1, =0x00000B24
	str r0, [r4, r1]
	mov r0, #0x86
	lsl r0, r0, #2
	add r5, r4, r0
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl ObjRect__SetAttackStat
	mov r0, r5
	mov r1, #2
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	mov r3, #0x20
	str r3, [sp]
	str r3, [sp, #4]
	mov r1, r3
	mov r2, r3
	str r3, [sp, #8]
	mov r0, r5
	sub r1, #0x28
	sub r2, #0x50
	sub r3, #0x40
	bl ObjRect__SetBox3D
	ldr r0, =Boss5__OnDefend_WeakPoint
	str r4, [r5, #0x1c]
	str r0, [r5, #0x24]
	mov r0, #0
	mov r1, r4
	bl Boss5__DisableCollider
	mov r0, #0x96
	lsl r0, r0, #2
	add r5, r4, r0
	mov r0, r5
	mov r1, #3
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	mov r0, r5
	mov r1, #3
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	mov r3, #0x20
	mov r0, #0x78
	str r0, [sp]
	str r0, [sp, #4]
	mov r1, r3
	mov r2, r3
	str r3, [sp, #8]
	mov r0, r5
	sub r1, #0x8e
	sub r2, #0x98
	sub r3, #0x40
	bl ObjRect__SetBox3D
	mov r0, #1
	mov r1, r4
	str r4, [r5, #0x1c]
	bl Boss5__DisableCollider
	mov r0, #0xa6
	lsl r0, r0, #2
	add r5, r4, r0
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl ObjRect__SetAttackStat
	mov r0, r5
	mov r1, #2
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	mov r0, #0x78
	mov r3, #0x20
	str r0, [sp]
	str r0, [sp, #4]
	mov r1, r3
	sub r1, #0x98
	str r3, [sp, #8]
	mov r0, r5
	mov r2, r1
	sub r3, #0x40
	bl ObjRect__SetBox3D
	ldr r0, =Boss5__OnDefend_MouthEntry
	str r4, [r5, #0x1c]
	str r0, [r5, #0x24]
	mov r0, #2
	mov r1, r4
	bl Boss5__DisableCollider
	mov r0, #0x9a
	lsl r0, r0, #4
	add r5, r4, r0
	ldr r0, =gBossAssetFileList
	ldr r2, =sBoss5EmptyPath
	str r0, [sp]
	mov r3, #0
	mov r0, r4
	mov r1, r5
	str r3, [sp, #4]
	bl ObjAction3dNNModelLoad
	mov r0, #0x4b
	mov r3, #0
	lsl r0, r0, #2
	str r3, [r4, r0]
	ldr r0, =0x000034CC
	ldr r2, =aBoss5Nsbca
	str r0, [r5, #0x18]
	str r0, [r5, #0x1c]
	str r0, [r5, #0x20]
	mov r0, #4
	strb r0, [r5, #0xa]
	ldr r0, =gGameArchiveStage
	strb r3, [r5, #0xb]
	ldr r0, [r0, #0]
	mov r1, r5
	str r0, [sp]
	mov r0, r4
	bl ObjAction3dNNMotionLoad
	mov r0, #3
	str r0, [sp]
	mov r0, r5
	ldr r1, =BossHelpers__Model__RenderCallback
	add r0, #0x90
	mov r2, #0
	mov r3, #6
	bl NNS_G3dRenderObjSetCallBack
	mov r3, #0
	mov r0, r5
	str r3, [sp]
	add r0, #0x94
	ldr r0, [r0, #0]
	ldr r1, =aBodyWeak
	mov r2, #0x1e
	bl BossHelpers__Model__Init
	mov r3, #0
	str r3, [sp]
	add r5, #0x94
	ldr r0, [r5, #0]
	ldr r1, =aBodyCenter
	mov r2, #0x1d
	bl BossHelpers__Model__Init
	ldr r2, =gGameArchiveStage
	ldr r1, =aExc_6
	ldr r2, [r2, #0]
	add r0, sp, #0x10
	bl NNS_FndMountArchive
	mov r0, #2
	lsl r0, r0, #0xa
	ldr r5, =sBoss5PaletteNames
	mov r7, #0
	add r6, r4, r0
_02173E34:
	mov r1, r7
	add r0, sp, #0x10
	add r1, #0xb
	bl NNS_FndGetArchiveFileByIndex
	str r0, [sp, #0xc]
	ldr r0, =gBossAssetFileList
	ldr r0, [r0, #0]
	bl NNS_G3dGetTex
	ldr r1, [r5, #0]
	bl Asset3DSetup_GetPaletteFromName
	mov r1, #5
	str r1, [sp]
	mov r2, #0
	str r0, [sp, #4]
	ldr r1, [sp, #0xc]
	mov r0, r6
	mov r3, r2
	bl InitPaletteAnimator
	add r7, r7, #1
	add r5, r5, #4
	add r6, #0x20
	cmp r7, #0xd
	blt _02173E34
	mov r0, #2
	lsl r0, r0, #0xa
	mov r2, #0
	add r0, r4, r0
	mov r1, #0xd
	mov r3, r2
	bl BossHelpers__SetPaletteAnimations
	add r0, sp, #0x10
	bl NNS_FndUnmountArchive
	mov r0, r4
	bl Boss5__Action_Init
	mov r0, r4
	add sp, #0x78
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the weak spot inside the whale
NONMATCH_FUNC GameObjectTask *Boss5Core__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

if (Boss5Stage__ViewOutCheck(x, y, (s16)(264 - GameObject__ViewOffsetTable[mapObject->id]), 0, 0, 0, 0))
    return NULL;

Task *task = CreateStageTask(Boss5Core__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5Object);

Boss5Object *work = TaskGetWork(task, Boss5Object);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss5Core__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss5Core__Draw);
work->gameWork.objWork.displayFlag |= 0x100;
work->gameWork.objWork.moveFlag |= 0x9F00;
work->gameWork.objWork.scale.x = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z = FLOAT_TO_FX32(1.0);

ObjRect__SetAttackStat(&work->gameWork.colliders[0], 0, 0);
ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 2, 0x3F);
ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -16, -80, -32, 16, 0, 32);
work->gameWork.colliders[0].parent = &work->gameWork.objWork;
ObjRect__SetOnDefend(&work->gameWork.colliders[0], Boss5Core__OnDefend);
work->gameWork.colliders[0].flag |= 4;

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->ani, sBoss5EmptyPath, 0, &gBossAssetFileList[1], NULL);
work->gameWork.objWork.obj_3d     = NULL;
work->ani.ani.work.scale.x        = 0x34CC;
work->ani.ani.work.scale.y        = 0x34CC;
work->ani.ani.work.scale.z        = 0x34CC;

return &work->gameWork;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r4, #0
	str r4, [sp]
	str r4, [sp, #4]
	mov r5, r0
	str r4, [sp, #8]
	mov r7, r2
	ldrh r3, [r5, #2]
	ldr r2, =GameObject__ViewOffsetTable
	mov r6, r1
	ldrb r3, [r2, r3]
	mov r2, #0x42
	lsl r2, r2, #2
	sub r2, r2, r3
	lsl r2, r2, #0x10
	mov r0, r6
	mov r1, r7
	asr r2, r2, #0x10
	mov r3, r4
	bl Boss5Stage__ViewOutCheck
	cmp r0, #0
	beq _02173F0E
	add sp, #0xc
	mov r0, r4
	pop {r4, r5, r6, r7, pc}
_02173F0E:
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #0x4e
	lsl r0, r0, #4
	str r0, [sp, #8]
	mov r2, r4
	ldr r0, =StageTask_Main
	ldr r1, =Boss5Core__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r2, #0x4e
	mov r0, #0
	mov r1, r4
	lsl r2, r2, #4
	bl MIi_CpuClear16
	mov r0, r4
	mov r1, r5
	mov r2, r6
	mov r3, r7
	bl GameObject__InitFromObject
	mov r0, r4
	ldr r1, =Boss5Core__State_Active
	add r0, #0xf4
	str r1, [r0]
	mov r0, r4
	ldr r1, =Boss5Core__Draw
	add r0, #0xfc
	str r1, [r0]
	mov r0, #1
	ldr r1, [r4, #0x20]
	lsl r0, r0, #8
	orr r1, r0
	str r1, [r4, #0x20]
	mov r1, #0x9f
	ldr r2, [r4, #0x1c]
	lsl r1, r1, #8
	orr r1, r2
	str r1, [r4, #0x1c]
	lsl r0, r0, #4
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	mov r0, #0x86
	lsl r0, r0, #2
	add r5, r4, r0
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl ObjRect__SetAttackStat
	mov r0, r5
	mov r1, #2
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	mov r3, #0x20
	mov r0, #0x10
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r1, r3
	mov r2, r3
	str r3, [sp, #8]
	mov r0, r5
	sub r1, #0x30
	sub r2, #0x70
	sub r3, #0x40
	bl ObjRect__SetBox3D
	ldr r0, =Boss5Core__OnDefend
	str r4, [r5, #0x1c]
	str r0, [r5, #0x24]
	ldr r1, [r5, #0x18]
	mov r0, #4
	orr r0, r1
	str r0, [r5, #0x18]
	mov r0, #0xd9
	lsl r0, r0, #2
	add r5, r4, r0
	ldr r0, =gBossAssetFileList+0x00000008
	ldr r2, =sBoss5EmptyPath
	str r0, [sp]
	mov r3, #0
	mov r0, r4
	mov r1, r5
	str r3, [sp, #4]
	bl ObjAction3dNNModelLoad
	mov r0, #0x4b
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r4, r0]
	ldr r0, =0x000034CC
	str r0, [r5, #0x18]
	str r0, [r5, #0x1c]
	str r0, [r5, #0x20]
	mov r0, r4
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the floor the fight happens on, afloat; the whale bites it shorter
NONMATCH_FUNC GameObjectTask *Boss5Sea__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

Task *task = CreateStageTask(Boss5Sea__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5Sea);

Boss5Sea *work = TaskGetWork(task, Boss5Sea);
TaskInitWork16(work);
work->stage = TaskGetWork(sBoss5StageTask, Boss5Stage);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y + 0x32000);

SetTaskState(&work->gameWork.objWork, Boss5Sea__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss5Sea__Draw);
work->gameWork.objWork.flag |= 0x10;
work->gameWork.objWork.displayFlag |= 0x180;
work->gameWork.objWork.moveFlag |= 0x9F00;
work->gameWork.objWork.scale.x = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z = FLOAT_TO_FX32(1.0);
Boss5__LoadAssets(&work->assets);

work->gameWork.collisionObject.work.parent    = &work->gameWork.objWork;
work->gameWork.collisionObject.work.diff_data = StageTask__DefaultDiffData;
work->gameWork.collisionObject.work.attr      = 0;
work->gameWork.collisionObject.work.width     = 400;
work->gameWork.collisionObject.work.height    = 8;
work->gameWork.collisionObject.work.ofst_x    = -200;
work->gameWork.collisionObject.work.ofst_y    = 0;

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniFloor, sBoss5EmptyPath, 1, &gBossAssetFileList[2], NULL);
work->gameWork.objWork.obj_3d     = NULL;
work->aniFloor.ani.work.scale.x   = 0x34CC;
work->aniFloor.ani.work.scale.y   = 0x34CC;
work->aniFloor.ani.work.scale.z   = 0x34CC;

return &work->gameWork;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r6, r0
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	ldr r0, =0x000004F8
	mov r7, r1
	mov r5, r2
	str r0, [sp, #8]
	mov r2, #0
	ldr r0, =StageTask_Main
	ldr r1, =Boss5Sea__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x000004F8
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	ldr r0, =sBoss5StageTask
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0xdd
	mov r3, #0x32
	lsl r1, r1, #2
	str r0, [r4, r1]
	lsl r3, r3, #0xc
	mov r0, r4
	mov r1, r6
	mov r2, r7
	add r3, r5, r3
	bl GameObject__InitFromObject
	mov r0, r4
	ldr r1, =Boss5Sea__State_Active
	add r0, #0xf4
	str r1, [r0]
	mov r0, r4
	ldr r1, =Boss5Sea__Draw
	add r0, #0xfc
	str r1, [r0]
	ldr r1, [r4, #0x18]
	mov r0, #0x10
	orr r1, r0
	str r1, [r4, #0x18]
	mov r1, #6
	ldr r2, [r4, #0x20]
	lsl r1, r1, #6
	orr r1, r2
	str r1, [r4, #0x20]
	mov r1, #0x9f
	ldr r2, [r4, #0x1c]
	lsl r1, r1, #8
	orr r1, r2
	str r1, [r4, #0x1c]
	lsl r0, r0, #8
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	mov r0, #0xd9
	lsl r0, r0, #2
	add r0, r4, r0
	bl Boss5__LoadAssets
	mov r0, #0xb6
	lsl r0, r0, #2
	add r3, r4, r0
	add r0, #0xa4
	add r5, r4, r0
	ldr r1, =StageTask__DefaultDiffData
	str r4, [r3]
	str r1, [r3, #0x24]
	mov r2, #0
	mov r1, #0x19
	strh r2, [r3, #0x22]
	lsl r1, r1, #4
	strh r1, [r3, #0x30]
	mov r1, #8
	strh r1, [r3, #0x32]
	sub r1, #0xd0
	strh r1, [r3, #0x18]
	strh r2, [r3, #0x1a]
	ldr r0, =gBossAssetFileList+0x00000010
	mov r1, r5
	str r0, [sp]
	str r2, [sp, #4]
	ldr r2, =sBoss5EmptyPath
	mov r0, r4
	mov r3, #1
	bl ObjAction3dNNModelLoad
	mov r0, #0x4b
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r4, r0]
	ldr r0, =0x000034CC
	str r0, [r5, #0x18]
	str r0, [r5, #0x1c]
	str r0, [r5, #0x20]
	mov r0, r4
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// a piece of the inside of the whale
NONMATCH_FUNC GameObjectTask *Boss5MapChunk__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

if (Boss5Stage__ViewOutCheck(x, y, (s16)(264 - GameObject__ViewOffsetTable[mapObject->id]), 0, 0, 0, 0))
    return NULL;

Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5Object);

Boss5Object *work = TaskGetWork(task, Boss5Object);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss5MapChunk__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss5MapChunk__Draw);
SetTaskViewCheckFunc(&work->gameWork.objWork, Boss5Stage__ViewCheck);
work->gameWork.objWork.displayFlag |= 0x100;
work->gameWork.objWork.moveFlag |= 0x9F00;
work->gameWork.objWork.scale.x = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z = FLOAT_TO_FX32(1.0);

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->ani, sBoss5EmptyPath, mapObject->left, &gBossAssetFileList[3], NULL);
work->ani.ani.work.scale.x = 0x8000;
work->ani.ani.work.scale.y = 0x8000;
work->ani.ani.work.scale.z = 0x8000;

return &work->gameWork;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r4, #0
	str r4, [sp]
	str r4, [sp, #4]
	mov r5, r0
	str r4, [sp, #8]
	mov r7, r2
	ldrh r3, [r5, #2]
	ldr r2, =GameObject__ViewOffsetTable
	mov r6, r1
	ldrb r3, [r2, r3]
	mov r2, #0x42
	lsl r2, r2, #2
	sub r2, r2, r3
	lsl r2, r2, #0x10
	mov r0, r6
	mov r1, r7
	asr r2, r2, #0x10
	mov r3, r4
	bl Boss5Stage__ViewOutCheck
	cmp r0, #0
	beq _02174146
	add sp, #0xc
	mov r0, r4
	pop {r4, r5, r6, r7, pc}
_02174146:
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #0x4e
	lsl r0, r0, #4
	str r0, [sp, #8]
	mov r2, r4
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r2, #0x4e
	mov r0, #0
	mov r1, r4
	lsl r2, r2, #4
	bl MIi_CpuClear16
	mov r0, r4
	mov r1, r5
	mov r2, r6
	mov r3, r7
	bl GameObject__InitFromObject
	mov r0, r4
	ldr r1, =Boss5MapChunk__State_Active
	add r0, #0xf4
	str r1, [r0]
	mov r0, r4
	ldr r1, =Boss5MapChunk__Draw
	add r0, #0xfc
	str r1, [r0]
	mov r0, #0x11
	ldr r1, =Boss5Stage__ViewCheck
	lsl r0, r0, #4
	str r1, [r4, r0]
	ldr r1, [r4, #0x20]
	sub r0, #0x10
	orr r0, r1
	str r0, [r4, #0x20]
	mov r0, #0x9f
	ldr r1, [r4, #0x1c]
	lsl r0, r0, #8
	orr r0, r1
	str r0, [r4, #0x1c]
	mov r0, #1
	lsl r0, r0, #0xc
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	mov r0, #0xd9
	lsl r0, r0, #2
	add r6, r4, r0
	ldr r0, =gBossAssetFileList+0x00000018
	mov r3, #6
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	ldrsb r3, [r5, r3]
	ldr r2, =sBoss5EmptyPath
	mov r0, r4
	mov r1, r6
	bl ObjAction3dNNModelLoad
	mov r0, #2
	lsl r0, r0, #0xe
	str r0, [r6, #0x18]
	str r0, [r6, #0x1c]
	str r0, [r6, #0x20]
	mov r0, r4
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// shoots missiles across the screen every so often
NONMATCH_FUNC GameObjectTask *Boss5MissileLauncher__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

if (!Boss5Stage__CheckCanSpawn(mapObject))
    return NULL;

if (Boss5Stage__ViewOutCheck(x, y, (s16)(264 - GameObject__ViewOffsetTable[mapObject->id]), 0, 0, 0, 0))
    return NULL;

Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5Launcher);

Boss5Launcher *work = TaskGetWork(task, Boss5Launcher);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss5MissileLauncher__State_Active);
SetTaskViewCheckFunc(&work->gameWork.objWork, Boss5Stage__ViewCheck);
work->gameWork.objWork.displayFlag |= 0x20;
work->gameWork.objWork.moveFlag |= 0x9F00;
work->delay = mapObject->left;
work->timer = mapObject->top;
work->shots = mapObject->width;
if (mapObject->flags & 4)
{
    work->delay *= 4;
    work->timer *= 4;
}

return &work->gameWork;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r5, r0
	mov r6, r1
	mov r7, r2
	bl Boss5Stage__CheckCanSpawn
	cmp r0, #0
	bne _02174218
	add sp, #0xc
	mov r0, #0
	pop {r4, r5, r6, r7, pc}
_02174218:
	mov r4, #0
	str r4, [sp]
	str r4, [sp, #4]
	str r4, [sp, #8]
	ldrh r3, [r5, #2]
	ldr r2, =GameObject__ViewOffsetTable
	mov r0, r6
	ldrb r3, [r2, r3]
	mov r2, #0x42
	lsl r2, r2, #2
	sub r2, r2, r3
	lsl r2, r2, #0x10
	mov r1, r7
	asr r2, r2, #0x10
	mov r3, r4
	bl Boss5Stage__ViewOutCheck
	cmp r0, #0
	beq _02174244
	add sp, #0xc
	mov r0, r4
	pop {r4, r5, r6, r7, pc}
_02174244:
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #0x37
	lsl r0, r0, #4
	str r0, [sp, #8]
	mov r2, r4
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r2, #0x37
	mov r0, #0
	mov r1, r4
	lsl r2, r2, #4
	bl MIi_CpuClear16
	mov r0, r4
	mov r1, r5
	mov r2, r6
	mov r3, r7
	bl GameObject__InitFromObject
	mov r0, r4
	ldr r1, =Boss5MissileLauncher__State_Active
	add r0, #0xf4
	str r1, [r0]
	mov r0, #0x11
	ldr r1, =Boss5Stage__ViewCheck
	lsl r0, r0, #4
	str r1, [r4, r0]
	ldr r1, [r4, #0x20]
	mov r0, #0x20
	orr r0, r1
	str r0, [r4, #0x20]
	mov r0, #0x9f
	ldr r1, [r4, #0x1c]
	lsl r0, r0, #8
	orr r0, r1
	str r0, [r4, #0x1c]
	mov r0, #6
	mov r1, #0xda
	ldrsb r0, [r5, r0]
	lsl r1, r1, #2
	strh r0, [r4, r1]
	mov r0, #7
	ldrsb r2, [r5, r0]
	add r0, r1, #2
	strh r2, [r4, r0]
	ldrb r2, [r5, #8]
	add r0, r1, #4
	strh r2, [r4, r0]
	ldrh r2, [r5, #4]
	mov r0, #4
	tst r0, r2
	beq _021742D0
	ldrh r0, [r4, r1]
	lsl r0, r0, #2
	strh r0, [r4, r1]
	add r0, r1, #2
	ldrh r0, [r4, r0]
	lsl r2, r0, #2
	add r0, r1, #2
	strh r2, [r4, r0]
_021742D0:
	mov r0, r4
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// a launcher that shows itself, on a wall
NONMATCH_FUNC GameObjectTask *Boss5Battery__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

if (!Boss5Stage__CheckCanSpawn(mapObject))
    return NULL;

if (Boss5Stage__ViewOutCheck(x, y, (s16)(264 - GameObject__ViewOffsetTable[mapObject->id]), 0, 0, 0, 0))
    return NULL;

Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5Battery);

Boss5Battery *work = TaskGetWork(task, Boss5Battery);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss5Battery__State_Active);
SetTaskViewCheckFunc(&work->gameWork.objWork, Boss5Stage__ViewCheck);
SetTaskOutFunc(&work->gameWork.objWork, Boss5Stage__DrawCommonObject);
work->gameWork.objWork.moveFlag |= 0x9F00;
if (mapObject->flags & 0x40)
    work->gameWork.objWork.displayFlag &= ~1;
else
    work->gameWork.objWork.displayFlag |= 1;
work->delay = mapObject->left;
work->timer = mapObject->top;
work->shots = mapObject->width;
if (mapObject->flags & 4)
{
    work->delay *= 4;
    work->timer *= 4;
}

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->ani, sBoss5EmptyPath, 9, &gBossAssetFileList[1], NULL);
work->ani.ani.work.scale.x = 0x34CC;
work->ani.ani.work.scale.y = 0x34CC;
work->ani.ani.work.scale.z = 0x34CC;

return &work->gameWork;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r5, r0
	mov r6, r1
	mov r7, r2
	bl Boss5Stage__CheckCanSpawn
	cmp r0, #0
	bne _02174304
	add sp, #0xc
	mov r0, #0
	pop {r4, r5, r6, r7, pc}
_02174304:
	mov r4, #0
	str r4, [sp]
	str r4, [sp, #4]
	str r4, [sp, #8]
	ldrh r3, [r5, #2]
	ldr r2, =GameObject__ViewOffsetTable
	mov r0, r6
	ldrb r3, [r2, r3]
	mov r2, #0x42
	lsl r2, r2, #2
	sub r2, r2, r3
	lsl r2, r2, #0x10
	mov r1, r7
	asr r2, r2, #0x10
	mov r3, r4
	bl Boss5Stage__ViewOutCheck
	cmp r0, #0
	beq _02174330
	add sp, #0xc
	mov r0, r4
	pop {r4, r5, r6, r7, pc}
_02174330:
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	ldr r0, =0x000004EC
	mov r2, r4
	str r0, [sp, #8]
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x000004EC
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	mov r0, r4
	mov r1, r5
	mov r2, r6
	mov r3, r7
	bl GameObject__InitFromObject
	mov r0, r4
	ldr r1, =Boss5Battery__State_Active
	add r0, #0xf4
	str r1, [r0]
	mov r0, #0x11
	ldr r1, =Boss5Stage__ViewCheck
	lsl r0, r0, #4
	str r1, [r4, r0]
	mov r0, r4
	ldr r1, =Boss5Stage__DrawCommonObject
	add r0, #0xfc
	str r1, [r0]
	mov r0, #0x9f
	ldr r1, [r4, #0x1c]
	lsl r0, r0, #8
	orr r0, r1
	str r0, [r4, #0x1c]
	ldrh r1, [r5, #4]
	mov r0, #0x40
	tst r0, r1
	ldr r1, [r4, #0x20]
	beq _0217439A
	mov r0, #1
	bic r1, r0
	str r1, [r4, #0x20]
	b _021743A0
_0217439A:
	mov r0, #1
	orr r0, r1
	str r0, [r4, #0x20]
_021743A0:
	mov r0, #6
	ldrsb r0, [r5, r0]
	ldr r1, =0x000004E4
	strh r0, [r4, r1]
	mov r0, #7
	ldrsb r2, [r5, r0]
	add r0, r1, #2
	strh r2, [r4, r0]
	ldrb r2, [r5, #8]
	add r0, r1, #4
	strh r2, [r4, r0]
	ldrh r2, [r5, #4]
	mov r0, #4
	tst r0, r2
	beq _021743CE
	ldrh r0, [r4, r1]
	lsl r0, r0, #2
	strh r0, [r4, r1]
	add r0, r1, #2
	ldrh r0, [r4, r0]
	lsl r2, r0, #2
	add r0, r1, #2
	strh r2, [r4, r0]
_021743CE:
	mov r0, #0xd9
	lsl r0, r0, #2
	add r5, r4, r0
	ldr r0, =gBossAssetFileList+0x00000008
	ldr r2, =sBoss5EmptyPath
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, r4
	mov r1, r5
	mov r3, #9
	bl ObjAction3dNNModelLoad
	ldr r0, =0x000034CC
	str r0, [r5, #0x18]
	str r0, [r5, #0x1c]
	str r0, [r5, #0x20]
	mov r0, r4
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// a missile
NONMATCH_FUNC GameObjectTask *Boss5Missile__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

Task *task = CreateStageTask(Boss5Missile__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5Object);

Boss5Object *work = TaskGetWork(task, Boss5Object);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskViewCheckFunc(&work->gameWork.objWork, Boss5Stage__ViewCheck);
SetTaskOutFunc(&work->gameWork.objWork, Boss5Stage__DrawCommonObject);
work->gameWork.objWork.moveFlag |= 0x9F00;
work->gameWork.objWork.scale.x = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.velocity.x = -sBoss5MissileSpeed[mapObject->flags & 3];
if (mapObject->flags & 0x40)
    work->gameWork.objWork.velocity.x = -work->gameWork.objWork.velocity.x;
else
    work->gameWork.objWork.displayFlag |= 1;

work->gameWork.collisionObject.work.parent    = &work->gameWork.objWork;
work->gameWork.collisionObject.work.diff_data = StageTask__DefaultDiffData;
work->gameWork.collisionObject.work.attr      = 0;
work->gameWork.collisionObject.work.width     = 32;
work->gameWork.collisionObject.work.height    = 24;
work->gameWork.collisionObject.work.ofst_x    = -16;
work->gameWork.collisionObject.work.ofst_y    = -13;

ObjRect__SetAttackStat(&work->gameWork.colliders[0], 2, 0x40);
ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 0xFFFF, 0xFF);
ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -10, 4, -32, 18, 8, 32);
work->gameWork.colliders[0].parent = &work->gameWork.objWork;
ObjRect__SetOnAttack(&work->gameWork.colliders[0], Boss5Missile__OnHit);
work->gameWork.colliders[0].flag |= 4;

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->ani, sBoss5EmptyPath, 1, &gBossAssetFileList[1], NULL);
work->ani.ani.work.scale.x = 0x34CC;
work->ani.ani.work.scale.y = 0x34CC;
work->ani.ani.work.scale.z = 0x34CC;

return &work->gameWork;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r5, r0
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #0x4e
	lsl r0, r0, #4
	mov r6, r1
	mov r7, r2
	str r0, [sp, #8]
	mov r2, #0
	ldr r0, =StageTask_Main
	ldr r1, =Boss5Missile__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r2, #0x4e
	mov r0, #0
	mov r1, r4
	lsl r2, r2, #4
	bl MIi_CpuClear16
	mov r0, r4
	mov r1, r5
	mov r2, r6
	mov r3, r7
	bl GameObject__InitFromObject
	mov r0, #0x11
	ldr r1, =Boss5Stage__ViewCheck
	lsl r0, r0, #4
	str r1, [r4, r0]
	mov r0, r4
	ldr r1, =Boss5Stage__DrawCommonObject
	add r0, #0xfc
	str r1, [r0]
	mov r0, #0x9f
	ldr r1, [r4, #0x1c]
	lsl r0, r0, #8
	orr r0, r1
	str r0, [r4, #0x1c]
	mov r0, #1
	lsl r0, r0, #0xc
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	ldrh r1, [r5, #4]
	mov r0, #3
	and r0, r1
	lsl r1, r0, #2
	ldr r0, =sBoss5MissileSpeed
	ldr r0, [r0, r1]
	neg r1, r0
	mov r0, r4
	add r0, #0x98
	str r1, [r0]
	ldrh r1, [r5, #4]
	mov r0, #0x40
	tst r0, r1
	beq _021744B8
	mov r0, r4
	add r0, #0x98
	ldr r0, [r0, #0]
	neg r1, r0
	mov r0, r4
	add r0, #0x98
	str r1, [r0]
	b _021744C0
_021744B8:
	ldr r1, [r4, #0x20]
	mov r0, #1
	orr r0, r1
	str r0, [r4, #0x20]
_021744C0:
	mov r1, #0xb6
	lsl r1, r1, #2
	add r0, r4, r1
	ldr r2, =StageTask__DefaultDiffData
	str r4, [r0]
	str r2, [r0, #0x24]
	mov r2, #0
	strh r2, [r0, #0x22]
	mov r2, #0x20
	sub r1, #0xc0
	add r5, r4, r1
	mov r3, #0x18
	strh r2, [r0, #0x30]
	mov r2, r3
	strh r3, [r0, #0x32]
	sub r2, #0x28
	strh r2, [r0, #0x18]
	sub r3, #0x25
	strh r3, [r0, #0x1a]
	mov r0, r5
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	ldr r1, =0x0000FFFF
	mov r0, r5
	mov r2, #0xff
	bl ObjRect__SetDefenceStat
	mov r0, #0x12
	str r0, [sp]
	mov r0, #8
	mov r2, #4
	str r0, [sp, #4]
	mov r1, #0x20
	mov r3, r2
	str r1, [sp, #8]
	mov r0, r5
	sub r1, #0x2a
	sub r3, #0x24
	bl ObjRect__SetBox3D
	ldr r0, =Boss5Missile__OnHit
	str r4, [r5, #0x1c]
	str r0, [r5, #0x20]
	ldr r1, [r5, #0x18]
	mov r0, #4
	orr r0, r1
	str r0, [r5, #0x18]
	mov r0, #0xd9
	lsl r0, r0, #2
	add r5, r4, r0
	ldr r0, =gBossAssetFileList+0x00000008
	ldr r2, =sBoss5EmptyPath
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, r4
	mov r1, r5
	mov r3, #1
	bl ObjAction3dNNModelLoad
	ldr r0, =0x000034CC
	str r0, [r5, #0x18]
	str r0, [r5, #0x1c]
	str r0, [r5, #0x20]
	mov r0, r4
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// drops an icicle every so often
NONMATCH_FUNC GameObjectTask *Boss5IcicleSpawner__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

if (!Boss5Stage__CheckCanSpawn(mapObject))
    return NULL;

if (Boss5Stage__ViewOutCheck(x, y, (s16)(264 - GameObject__ViewOffsetTable[mapObject->id]), 0, 0, 0, 0))
    return NULL;

Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5IcicleSpawner);

Boss5IcicleSpawner *work = TaskGetWork(task, Boss5IcicleSpawner);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss5IcicleSpawner__State_Active);
SetTaskViewCheckFunc(&work->gameWork.objWork, Boss5Stage__ViewCheck);
work->gameWork.objWork.displayFlag |= 0x20;
work->gameWork.objWork.moveFlag |= 0x9F00;
work->offsetY = mapObject->top * 0x1000;
work->delay   = mapObject->width;
work->timer   = mapObject->height;
if (mapObject->flags & 4)
{
    work->delay *= 4;
    work->timer *= 4;
}

return &work->gameWork;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r5, r0
	mov r6, r1
	mov r7, r2
	bl Boss5Stage__CheckCanSpawn
	cmp r0, #0
	bne _02174590
	add sp, #0xc
	mov r0, #0
	pop {r4, r5, r6, r7, pc}
_02174590:
	mov r4, #0
	str r4, [sp]
	str r4, [sp, #4]
	str r4, [sp, #8]
	ldrh r3, [r5, #2]
	ldr r2, =GameObject__ViewOffsetTable
	mov r0, r6
	ldrb r3, [r2, r3]
	mov r2, #0x42
	lsl r2, r2, #2
	sub r2, r2, r3
	lsl r2, r2, #0x10
	mov r1, r7
	asr r2, r2, #0x10
	mov r3, r4
	bl Boss5Stage__ViewOutCheck
	cmp r0, #0
	beq _021745BC
	add sp, #0xc
	mov r0, r4
	pop {r4, r5, r6, r7, pc}
_021745BC:
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #0xdb
	lsl r0, r0, #2
	str r0, [sp, #8]
	mov r2, r4
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r2, #0xdb
	mov r0, #0
	mov r1, r4
	lsl r2, r2, #2
	bl MIi_CpuClear16
	mov r0, r4
	mov r1, r5
	mov r2, r6
	mov r3, r7
	bl GameObject__InitFromObject
	mov r0, r4
	ldr r1, =Boss5IcicleSpawner__State_Active
	add r0, #0xf4
	str r1, [r0]
	mov r0, #0x11
	ldr r1, =Boss5Stage__ViewCheck
	lsl r0, r0, #4
	str r1, [r4, r0]
	ldr r1, [r4, #0x20]
	mov r0, #0x20
	orr r0, r1
	str r0, [r4, #0x20]
	mov r0, #0x9f
	ldr r1, [r4, #0x1c]
	lsl r0, r0, #8
	orr r0, r1
	str r0, [r4, #0x1c]
	mov r0, #7
	ldrsb r0, [r5, r0]
	mov r1, #0xd9
	lsl r1, r1, #2
	lsl r0, r0, #0xc
	str r0, [r4, r1]
	ldrb r2, [r5, #8]
	add r0, r1, #4
	strh r2, [r4, r0]
	ldrb r2, [r5, #9]
	add r0, r1, #6
	strh r2, [r4, r0]
	ldrh r2, [r5, #4]
	mov r0, #4
	tst r0, r2
	beq _0217464C
	add r0, r1, #4
	ldrh r0, [r4, r0]
	lsl r2, r0, #2
	add r0, r1, #4
	strh r2, [r4, r0]
	add r0, r1, #6
	ldrh r0, [r4, r0]
	lsl r2, r0, #2
	add r0, r1, #6
	strh r2, [r4, r0]
_0217464C:
	mov r0, r4
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// an icicle falling at once
NONMATCH_FUNC GameObjectTask *CreateBoss5Icicle(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5Object);

Boss5Object *work = TaskGetWork(task, Boss5Object);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskViewCheckFunc(&work->gameWork.objWork, Boss5Stage__ViewCheck);
SetTaskOutFunc(&work->gameWork.objWork, Boss5Stage__DrawCommonObject);
work->gameWork.objWork.displayFlag |= 0x100;
work->gameWork.objWork.moveFlag |= 0x9F80;
work->gameWork.objWork.scale.x = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.velocity.y = sBoss5IcicleSpeed[mapObject->flags & 3];

ObjRect__SetAttackStat(&work->gameWork.colliders[0], 2, 0x40);
ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 0xFFFF, 0xFF);
ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -20, -30, -32, 20, 30, 32);
work->gameWork.colliders[0].parent = &work->gameWork.objWork;
work->gameWork.colliders[0].flag |= 4;

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->ani, sBoss5EmptyPath, 2, &gBossAssetFileList[1], NULL);
work->ani.ani.work.scale.x = 0x34CC;
work->ani.ani.work.scale.y = 0x34CC;
work->ani.ani.work.scale.z = 0x34CC;

return &work->gameWork;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r5, r0
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #0x4e
	lsl r0, r0, #4
	mov r6, r1
	mov r7, r2
	str r0, [sp, #8]
	mov r2, #0
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r2, #0x4e
	mov r0, #0
	mov r1, r4
	lsl r2, r2, #4
	bl MIi_CpuClear16
	mov r0, r4
	mov r1, r5
	mov r2, r6
	mov r3, r7
	bl GameObject__InitFromObject
	mov r1, #0x11
	ldr r0, =Boss5Stage__ViewCheck
	lsl r1, r1, #4
	str r0, [r4, r1]
	mov r0, r4
	ldr r2, =Boss5Stage__DrawCommonObject
	add r0, #0xfc
	str r2, [r0]
	ldr r0, [r4, #0x20]
	sub r1, #0x10
	orr r0, r1
	str r0, [r4, #0x20]
	ldr r1, [r4, #0x1c]
	ldr r0, =0x00009F80
	mov r2, #0x40
	orr r0, r1
	str r0, [r4, #0x1c]
	mov r0, #1
	lsl r0, r0, #0xc
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	ldrh r0, [r5, #4]
	lsl r0, r0, #0x1e
	lsr r1, r0, #0x1c
	ldr r0, =sBoss5IcicleSpeed
	ldr r1, [r0, r1]
	mov r0, r4
	add r0, #0x9c
	str r1, [r0]
	mov r0, #0x86
	lsl r0, r0, #2
	add r5, r4, r0
	mov r0, r5
	mov r1, #2
	bl ObjRect__SetAttackStat
	ldr r1, =0x0000FFFF
	mov r0, r5
	mov r2, #0xff
	bl ObjRect__SetDefenceStat
	mov r3, #0x20
	mov r0, #0x14
	str r0, [sp]
	mov r0, #0x1e
	str r0, [sp, #4]
	mov r1, r3
	mov r2, r3
	str r3, [sp, #8]
	mov r0, r5
	sub r1, #0x34
	sub r2, #0x3e
	sub r3, #0x40
	bl ObjRect__SetBox3D
	str r4, [r5, #0x1c]
	ldr r1, [r5, #0x18]
	mov r0, #4
	orr r0, r1
	str r0, [r5, #0x18]
	mov r0, #0xd9
	lsl r0, r0, #2
	add r5, r4, r0
	ldr r0, =gBossAssetFileList+0x00000008
	ldr r2, =sBoss5EmptyPath
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, r4
	mov r1, r5
	mov r3, #2
	bl ObjAction3dNNModelLoad
	ldr r0, =0x000034CC
	str r0, [r5, #0x18]
	str r0, [r5, #0x1c]
	str r0, [r5, #0x20]
	mov r0, r4
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// an icicle that shakes and falls when the player passes under it
NONMATCH_FUNC GameObjectTask *Boss5HangingIcicle__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

if (!Boss5Stage__CheckCanSpawn(mapObject))
    return NULL;

if (Boss5Stage__ViewOutCheck(x, y, (s16)(264 - GameObject__ViewOffsetTable[mapObject->id]), 0, 0, 0, 0))
    return NULL;

Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5Icicle);

Boss5Icicle *work = TaskGetWork(task, Boss5Icicle);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss5HangingIcicle__State_Active);
SetTaskViewCheckFunc(&work->gameWork.objWork, Boss5Stage__ViewCheck);
SetTaskOutFunc(&work->gameWork.objWork, Boss5Stage__DrawCommonObject);
work->gameWork.objWork.displayFlag |= 0x100;
work->gameWork.objWork.moveFlag |= 0x9F00;
work->gameWork.objWork.scale.x = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z = FLOAT_TO_FX32(1.0);
work->gameWork.sndHandle = AllocSndHandle();

ObjRect__SetAttackStat(&work->gameWork.colliders[0], 2, 0x40);
ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 0xFFFF, 0xFF);
ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -20, -30, -32, 20, 30, 32);
work->gameWork.colliders[0].parent = &work->gameWork.objWork;
work->gameWork.colliders[0].flag |= 4;

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->ani, sBoss5EmptyPath, 2, &gBossAssetFileList[1], NULL);
work->ani.ani.work.scale.x = 0x34CC;
work->ani.ani.work.scale.y = 0x34CC;
work->ani.ani.work.scale.z = 0x34CC;

return &work->gameWork;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r5, r0
	mov r6, r1
	mov r7, r2
	bl Boss5Stage__CheckCanSpawn
	cmp r0, #0
	bne _02174790
	add sp, #0xc
	mov r0, #0
	pop {r4, r5, r6, r7, pc}
_02174790:
	mov r4, #0
	str r4, [sp]
	str r4, [sp, #4]
	str r4, [sp, #8]
	ldrh r3, [r5, #2]
	ldr r2, =GameObject__ViewOffsetTable
	mov r0, r6
	ldrb r3, [r2, r3]
	mov r2, #0x42
	lsl r2, r2, #2
	sub r2, r2, r3
	lsl r2, r2, #0x10
	mov r1, r7
	asr r2, r2, #0x10
	mov r3, r4
	bl Boss5Stage__ViewOutCheck
	cmp r0, #0
	beq _021747BC
	add sp, #0xc
	mov r0, r4
	pop {r4, r5, r6, r7, pc}
_021747BC:
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	ldr r0, =0x000004E8
	mov r2, r4
	str r0, [sp, #8]
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x000004E8
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	mov r0, r4
	mov r1, r5
	mov r2, r6
	mov r3, r7
	bl GameObject__InitFromObject
	mov r0, r4
	ldr r1, =Boss5HangingIcicle__State_Active
	add r0, #0xf4
	str r1, [r0]
	mov r1, #0x11
	ldr r0, =Boss5Stage__ViewCheck
	lsl r1, r1, #4
	str r0, [r4, r1]
	mov r0, r4
	ldr r2, =Boss5Stage__DrawCommonObject
	add r0, #0xfc
	str r2, [r0]
	ldr r0, [r4, #0x20]
	sub r1, #0x10
	orr r0, r1
	str r0, [r4, #0x20]
	mov r0, #0x9f
	ldr r1, [r4, #0x1c]
	lsl r0, r0, #8
	orr r0, r1
	str r0, [r4, #0x1c]
	mov r0, #1
	lsl r0, r0, #0xc
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	bl AllocSndHandle
	mov r1, #0xcf
	lsl r1, r1, #2
	str r0, [r4, r1]
	mov r0, #0x86
	lsl r0, r0, #2
	add r5, r4, r0
	mov r0, r5
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	ldr r1, =0x0000FFFF
	mov r0, r5
	mov r2, #0xff
	bl ObjRect__SetDefenceStat
	mov r3, #0x20
	mov r0, #0x14
	str r0, [sp]
	mov r0, #0x1e
	str r0, [sp, #4]
	mov r1, r3
	mov r2, r3
	str r3, [sp, #8]
	mov r0, r5
	sub r1, #0x34
	sub r2, #0x3e
	sub r3, #0x40
	bl ObjRect__SetBox3D
	str r4, [r5, #0x1c]
	ldr r1, [r5, #0x18]
	mov r0, #4
	orr r0, r1
	str r0, [r5, #0x18]
	mov r0, #0xd9
	lsl r0, r0, #2
	add r5, r4, r0
	ldr r0, =gBossAssetFileList+0x00000008
	ldr r2, =sBoss5EmptyPath
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, r4
	mov r1, r5
	mov r3, #2
	bl ObjAction3dNNModelLoad
	ldr r0, =0x000034CC
	str r0, [r5, #0x18]
	str r0, [r5, #0x1c]
	str r0, [r5, #0x20]
	mov r0, r4
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// a stretch of water inside the whale, where the player moves slower
NONMATCH_FUNC GameObjectTask *Boss5WaterArea__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

if (Boss5Stage__ViewOutCheck(x, y, (s16)(264 - GameObject__ViewOffsetTable[mapObject->id]), 0, 0, 0, 0))
    return NULL;

Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5WaterArea);

Boss5WaterArea *work = TaskGetWork(task, Boss5WaterArea);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss5WaterArea__State_Active);
SetTaskViewCheckFunc(&work->gameWork.objWork, Boss5Stage__ViewCheck);
work->gameWork.objWork.displayFlag |= 0x20;
work->gameWork.objWork.moveFlag |= 0x9F00;

return &work->gameWork;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r4, #0
	str r4, [sp]
	str r4, [sp, #4]
	mov r5, r0
	str r4, [sp, #8]
	mov r7, r2
	ldrh r3, [r5, #2]
	ldr r2, =GameObject__ViewOffsetTable
	mov r6, r1
	ldrb r3, [r2, r3]
	mov r2, #0x42
	lsl r2, r2, #2
	sub r2, r2, r3
	lsl r2, r2, #0x10
	mov r0, r6
	mov r1, r7
	asr r2, r2, #0x10
	mov r3, r4
	bl Boss5Stage__ViewOutCheck
	cmp r0, #0
	beq _021748FA
	add sp, #0xc
	mov r0, r4
	pop {r4, r5, r6, r7, pc}
_021748FA:
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #0xda
	lsl r0, r0, #2
	str r0, [sp, #8]
	mov r2, r4
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r2, #0xda
	mov r0, #0
	mov r1, r4
	lsl r2, r2, #2
	bl MIi_CpuClear16
	mov r0, r4
	mov r1, r5
	mov r2, r6
	mov r3, r7
	bl GameObject__InitFromObject
	mov r0, r4
	ldr r1, =Boss5WaterArea__State_Active
	add r0, #0xf4
	str r1, [r0]
	mov r0, #0x11
	ldr r1, =Boss5Stage__ViewCheck
	lsl r0, r0, #4
	str r1, [r4, r0]
	ldr r1, [r4, #0x20]
	mov r0, #0x20
	orr r0, r1
	str r0, [r4, #0x20]
	mov r0, #0x9f
	ldr r1, [r4, #0x1c]
	lsl r0, r0, #8
	orr r0, r1
	str r0, [r4, #0x1c]
	mov r0, r4
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// cold air that freezes the player
NONMATCH_FUNC GameObjectTask *Boss5FreezeArea__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

if (!Boss5Stage__CheckCanSpawn(mapObject))
    return NULL;

if (Boss5Stage__ViewOutCheck(x, y, (s16)(264 - GameObject__ViewOffsetTable[mapObject->id]), 0, 0, 0, 0))
    return NULL;

Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5Object);

Boss5Object *work = TaskGetWork(task, Boss5Object);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskViewCheckFunc(&work->gameWork.objWork, Boss5Stage__ViewCheck);
SetTaskOutFunc(&work->gameWork.objWork, Boss5Stage__DrawCommonObject);
work->gameWork.objWork.displayFlag |= 0x104;
work->gameWork.objWork.moveFlag |= 0x9F00;
work->gameWork.objWork.scale.x = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z = FLOAT_TO_FX32(1.0);

ObjRect__SetAttackStat(&work->gameWork.colliders[0], 0, 0);
ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 0, 0);
ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -32, -16, -32, 32, 0, 32);
work->gameWork.colliders[0].flag |= 0xC4;
ObjRect__SetOnDefend(&work->gameWork.colliders[0], Boss5FreezeArea__OnDefend);
work->gameWork.colliders[0].parent = &work->gameWork.objWork;

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->ani, sBoss5EmptyPath, 6, &gBossAssetFileList[1], NULL);
work->ani.ani.work.scale.x = 0x34CC;
work->ani.ani.work.scale.y = 0x34CC;
work->ani.ani.work.scale.z = 0x34CC;
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->ani, aBoss5Nsbca, NULL, gGameArchiveStage);
BossHelpers__SetAnimation(&work->ani.ani, B3D_ANIM_JOINT_ANIM, work->ani.resources[B3D_RESOURCE_JOINT_ANIM], 24, NULL, TRUE);
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->ani, aBoss5Nsbma, NULL, gGameArchiveStage);
BossHelpers__SetAnimation(&work->ani.ani, B3D_ANIM_MAT_ANIM, work->ani.resources[B3D_RESOURCE_MAT_ANIM], 0, NULL, TRUE);
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->ani, aBoss5Nsbta, NULL, gGameArchiveStage);
BossHelpers__SetAnimation(&work->ani.ani, B3D_ANIM_TEX_ANIM, work->ani.resources[B3D_RESOURCE_TEX_ANIM], 2, NULL, TRUE);

return &work->gameWork;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r5, r0
	mov r6, r1
	mov r7, r2
	bl Boss5Stage__CheckCanSpawn
	cmp r0, #0
	bne _02174988
	add sp, #0xc
	mov r0, #0
	pop {r4, r5, r6, r7, pc}
_02174988:
	mov r4, #0
	str r4, [sp]
	str r4, [sp, #4]
	str r4, [sp, #8]
	ldrh r3, [r5, #2]
	ldr r2, =GameObject__ViewOffsetTable
	mov r0, r6
	ldrb r3, [r2, r3]
	mov r2, #0x42
	lsl r2, r2, #2
	sub r2, r2, r3
	lsl r2, r2, #0x10
	mov r1, r7
	asr r2, r2, #0x10
	mov r3, r4
	bl Boss5Stage__ViewOutCheck
	cmp r0, #0
	beq _021749B4
	add sp, #0xc
	mov r0, r4
	pop {r4, r5, r6, r7, pc}
_021749B4:
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #0x4e
	lsl r0, r0, #4
	str r0, [sp, #8]
	mov r2, r4
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r2, #0x4e
	mov r0, #0
	mov r1, r4
	lsl r2, r2, #4
	bl MIi_CpuClear16
	mov r0, r4
	mov r1, r5
	mov r2, r6
	mov r3, r7
	bl GameObject__InitFromObject
	mov r1, #0x11
	ldr r0, =Boss5Stage__ViewCheck
	lsl r1, r1, #4
	str r0, [r4, r1]
	mov r0, r4
	ldr r2, =Boss5Stage__DrawCommonObject
	add r0, #0xfc
	str r2, [r0]
	ldr r0, [r4, #0x20]
	sub r1, #0xc
	orr r0, r1
	str r0, [r4, #0x20]
	mov r0, #0x9f
	ldr r1, [r4, #0x1c]
	lsl r0, r0, #8
	orr r0, r1
	str r0, [r4, #0x1c]
	mov r0, #1
	lsl r0, r0, #0xc
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	mov r0, #0x86
	lsl r0, r0, #2
	add r5, r4, r0
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl ObjRect__SetAttackStat
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl ObjRect__SetDefenceStat
	mov r0, #0x20
	mov r2, #0
	str r0, [sp]
	mov r1, r2
	str r2, [sp, #4]
	sub r1, #0x20
	str r0, [sp, #8]
	mov r0, r5
	sub r2, #0x10
	mov r3, r1
	bl ObjRect__SetBox3D
	ldr r1, [r5, #0x18]
	mov r0, #0xc4
	orr r0, r1
	str r0, [r5, #0x18]
	ldr r0, =Boss5FreezeArea__OnDefend
	ldr r2, =sBoss5EmptyPath
	str r0, [r5, #0x24]
	mov r0, #0xd9
	lsl r0, r0, #2
	str r4, [r5, #0x1c]
	add r5, r4, r0
	ldr r0, =gBossAssetFileList+0x00000008
	mov r1, r5
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, r4
	mov r3, #6
	bl ObjAction3dNNModelLoad
	ldr r0, =0x000034CC
	ldr r2, =aBoss5Nsbca
	str r0, [r5, #0x18]
	str r0, [r5, #0x1c]
	str r0, [r5, #0x20]
	ldr r0, =gGameArchiveStage
	mov r1, r5
	ldr r0, [r0, #0]
	mov r3, #0
	str r0, [sp]
	mov r0, r4
	bl ObjAction3dNNMotionLoad
	mov r1, #0
	mov r2, #0x52
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	lsl r2, r2, #2
	ldr r2, [r5, r2]
	mov r0, r5
	mov r3, #0x18
	bl BossHelpers__SetAnimation
	ldr r0, =gGameArchiveStage
	ldr r2, =aBoss5Nsbma
	ldr r0, [r0, #0]
	mov r1, r5
	str r0, [sp]
	mov r0, r4
	mov r3, #0
	bl ObjAction3dNNMotionLoad
	mov r3, #0
	mov r2, #0x53
	str r3, [sp]
	mov r1, #1
	str r1, [sp, #4]
	lsl r2, r2, #2
	ldr r2, [r5, r2]
	mov r0, r5
	bl BossHelpers__SetAnimation
	ldr r0, =gGameArchiveStage
	ldr r2, =aBoss5Nsbta
	ldr r0, [r0, #0]
	mov r1, r5
	str r0, [sp]
	mov r0, r4
	mov r3, #0
	bl ObjAction3dNNMotionLoad
	mov r0, #0
	str r0, [sp]
	mov r0, #1
	mov r2, #0x55
	str r0, [sp, #4]
	lsl r2, r2, #2
	ldr r2, [r5, r2]
	mov r0, r5
	mov r1, #3
	mov r3, #2
	bl BossHelpers__SetAnimation
	mov r0, r4
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the block of ice round a frozen player
NONMATCH_FUNC GameObjectTask *Boss5PlayerFreezeEffect__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5FreezeEffect);

Boss5FreezeEffect *work = TaskGetWork(task, Boss5FreezeEffect);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss5PlayerFreezeEffect__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss5Stage__DrawCommonObject);
work->gameWork.objWork.flag |= 0x10;
work->gameWork.objWork.displayFlag |= 0x100;
work->gameWork.objWork.moveFlag |= 0x9F00;
work->gameWork.objWork.scale.x = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z = FLOAT_TO_FX32(1.0);

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->ani, sBoss5EmptyPath, 8, &gBossAssetFileList[1], NULL);
work->ani.ani.work.scale.x = 0x34CC;
work->ani.ani.work.scale.y = 0x34CC;
work->ani.ani.work.scale.z = 0x34CC;
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->ani, aBoss5Nsbca, NULL, gGameArchiveStage);
BossHelpers__SetAnimation(&work->ani.ani, B3D_ANIM_JOINT_ANIM, work->ani.resources[B3D_RESOURCE_JOINT_ANIM], 25, NULL, FALSE);
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->ani, aBoss5Nsbva, NULL, gGameArchiveStage);
BossHelpers__SetAnimation(&work->ani.ani, B3D_ANIM_VIS_ANIM, work->ani.resources[B3D_RESOURCE_VIS_ANIM], 0, NULL, FALSE);
work->ani.ani.speedMultiplier = 0;
Boss5PlayerFreezeEffect__State_Active(work);

return &work->gameWork;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r5, r0
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	ldr r0, =0x000004E4
	mov r6, r1
	mov r7, r2
	str r0, [sp, #8]
	mov r2, #0
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x000004E4
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	mov r0, r4
	mov r1, r5
	mov r2, r6
	mov r3, r7
	bl GameObject__InitFromObject
	mov r0, r4
	ldr r1, =Boss5PlayerFreezeEffect__State_Active
	add r0, #0xf4
	str r1, [r0]
	mov r0, r4
	ldr r1, =Boss5Stage__DrawCommonObject
	add r0, #0xfc
	str r1, [r0]
	ldr r1, [r4, #0x18]
	mov r0, #0x10
	orr r1, r0
	str r1, [r4, #0x18]
	mov r1, r0
	ldr r2, [r4, #0x20]
	add r1, #0xf0
	orr r1, r2
	str r1, [r4, #0x20]
	mov r1, #0x9f
	ldr r2, [r4, #0x1c]
	lsl r1, r1, #8
	orr r1, r2
	str r1, [r4, #0x1c]
	lsl r0, r0, #8
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	mov r0, #0xd9
	lsl r0, r0, #2
	add r5, r4, r0
	ldr r0, =gBossAssetFileList+0x00000008
	ldr r2, =sBoss5EmptyPath
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, r4
	mov r1, r5
	mov r3, #8
	bl ObjAction3dNNModelLoad
	ldr r0, =0x000034CC
	ldr r2, =aBoss5Nsbca
	str r0, [r5, #0x18]
	str r0, [r5, #0x1c]
	str r0, [r5, #0x20]
	ldr r0, =gGameArchiveStage
	mov r1, r5
	ldr r0, [r0, #0]
	mov r3, #0
	str r0, [sp]
	mov r0, r4
	bl ObjAction3dNNMotionLoad
	mov r1, #0
	str r1, [sp]
	mov r2, #0x52
	str r1, [sp, #4]
	lsl r2, r2, #2
	ldr r2, [r5, r2]
	mov r0, r5
	mov r3, #0x19
	bl BossHelpers__SetAnimation
	ldr r0, =gGameArchiveStage
	ldr r2, =aBoss5Nsbva
	ldr r0, [r0, #0]
	mov r1, r5
	str r0, [sp]
	mov r0, r4
	mov r3, #0
	bl ObjAction3dNNMotionLoad
	mov r3, #0
	str r3, [sp]
	mov r2, #0x56
	str r3, [sp, #4]
	lsl r2, r2, #2
	ldr r2, [r5, r2]
	mov r0, r5
	mov r1, #4
	bl BossHelpers__SetAnimation
	mov r0, #0x46
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r5, r0]
	mov r0, r4
	bl Boss5PlayerFreezeEffect__State_Active
	mov r0, r4
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// a fish that hops about inside the whale
NONMATCH_FUNC GameObjectTask *Boss5EnemyFish__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

if (!Boss5Stage__CheckCanSpawn(mapObject))
    return NULL;

if (Boss5Stage__ViewOutCheck(x, y, (s16)(264 - GameObject__ViewOffsetTable[mapObject->id]), 0, 0, 0, 0))
    return NULL;

Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5Object);

Boss5Object *work = TaskGetWork(task, Boss5Object);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss5EnemyFish__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss5Stage__DrawCommonObject);
SetTaskViewCheckFunc(&work->gameWork.objWork, Boss5Stage__ViewCheck);
work->gameWork.objWork.displayFlag |= 0x100;
work->gameWork.objWork.moveFlag |= 0x8280;
work->gameWork.objWork.scale.x = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z = FLOAT_TO_FX32(1.0);
StageTask__SetHitbox(&work->gameWork.objWork, -8, -4, 8, 4);

ObjRect__SetAttackStat(&work->gameWork.colliders[0], 2, 0x40);
ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 1, 0x40);
ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -12, -24, -32, 12, 0, 32);
work->gameWork.colliders[0].parent = &work->gameWork.objWork;
ObjRect__SetOnDefend(&work->gameWork.colliders[0], Boss5EnemyFish__OnDefend);
work->gameWork.colliders[0].flag |= 4;

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->ani, sBoss5EmptyPath, 3, &gBossAssetFileList[1], NULL);
work->ani.ani.work.scale.x = 0x34CC;
work->ani.ani.work.scale.y = 0x34CC;
work->ani.ani.work.scale.z = 0x34CC;
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->ani, aBoss5Nsbca, NULL, gGameArchiveStage);
BossHelpers__SetAnimation(&work->ani.ani, B3D_ANIM_JOINT_ANIM, work->ani.resources[B3D_RESOURCE_JOINT_ANIM], 26, NULL, TRUE);

return &work->gameWork;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r5, r0
	mov r6, r1
	mov r7, r2
	bl Boss5Stage__CheckCanSpawn
	cmp r0, #0
	bne _02174C6C
	add sp, #0xc
	mov r0, #0
	pop {r4, r5, r6, r7, pc}
_02174C6C:
	mov r4, #0
	str r4, [sp]
	str r4, [sp, #4]
	str r4, [sp, #8]
	ldrh r3, [r5, #2]
	ldr r2, =GameObject__ViewOffsetTable
	mov r0, r6
	ldrb r3, [r2, r3]
	mov r2, #0x42
	lsl r2, r2, #2
	sub r2, r2, r3
	lsl r2, r2, #0x10
	mov r1, r7
	asr r2, r2, #0x10
	mov r3, r4
	bl Boss5Stage__ViewOutCheck
	cmp r0, #0
	beq _02174C98
	add sp, #0xc
	mov r0, r4
	pop {r4, r5, r6, r7, pc}
_02174C98:
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #0x4e
	lsl r0, r0, #4
	str r0, [sp, #8]
	mov r2, r4
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r2, #0x4e
	mov r0, #0
	mov r1, r4
	lsl r2, r2, #4
	bl MIi_CpuClear16
	mov r0, r4
	mov r1, r5
	mov r2, r6
	mov r3, r7
	bl GameObject__InitFromObject
	mov r0, r4
	ldr r1, =Boss5EnemyFish__State_Active
	add r0, #0xf4
	str r1, [r0]
	mov r0, r4
	ldr r1, =Boss5Stage__DrawCommonObject
	add r0, #0xfc
	str r1, [r0]
	mov r0, #0x11
	ldr r1, =Boss5Stage__ViewCheck
	lsl r0, r0, #4
	str r1, [r4, r0]
	ldr r1, [r4, #0x20]
	sub r0, #0x10
	orr r0, r1
	str r0, [r4, #0x20]
	ldr r1, [r4, #0x1c]
	ldr r0, =0x00008280
	mov r2, #4
	orr r0, r1
	str r0, [r4, #0x1c]
	mov r0, #1
	lsl r0, r0, #0xc
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	mov r1, r2
	str r2, [sp]
	mov r0, r4
	sub r1, #0xc
	sub r2, #8
	mov r3, #8
	bl StageTask__SetHitbox
	mov r0, #0x86
	lsl r0, r0, #2
	add r5, r4, r0
	mov r0, r5
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	mov r0, r5
	mov r1, #1
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	mov r3, #0x20
	mov r0, #0xc
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r1, r3
	mov r2, r3
	str r3, [sp, #8]
	mov r0, r5
	sub r1, #0x2c
	sub r2, #0x38
	sub r3, #0x40
	bl ObjRect__SetBox3D
	ldr r0, =Boss5EnemyFish__OnDefend
	str r4, [r5, #0x1c]
	str r0, [r5, #0x24]
	ldr r1, [r5, #0x18]
	mov r0, #4
	orr r0, r1
	str r0, [r5, #0x18]
	mov r0, #0xd9
	lsl r0, r0, #2
	add r5, r4, r0
	ldr r0, =gBossAssetFileList+0x00000008
	ldr r2, =sBoss5EmptyPath
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, r4
	mov r1, r5
	mov r3, #3
	bl ObjAction3dNNModelLoad
	ldr r0, =0x000034CC
	ldr r2, =aBoss5Nsbca
	str r0, [r5, #0x18]
	str r0, [r5, #0x1c]
	str r0, [r5, #0x20]
	ldr r0, =gGameArchiveStage
	mov r1, r5
	ldr r0, [r0, #0]
	mov r3, #0
	str r0, [sp]
	mov r0, r4
	bl ObjAction3dNNMotionLoad
	mov r1, #0
	mov r2, #0x52
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	lsl r2, r2, #2
	ldr r2, [r5, r2]
	mov r0, r5
	mov r3, #0x1a
	bl BossHelpers__SetAnimation
	mov r0, r4
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// a fish that jumps out of the sea onto the floor
NONMATCH_FUNC GameObjectTask *Boss5SeaFish__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

Task *task = CreateStageTask(Boss5SeaFish__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5Fish);

Boss5Fish *work = TaskGetWork(task, Boss5Fish);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskState(&work->gameWork.objWork, Boss5SeaFish__State_Active);
SetTaskOutFunc(&work->gameWork.objWork, Boss5SeaFish__Draw);
work->gameWork.objWork.flag |= 0x10;
work->gameWork.objWork.displayFlag |= 0x100;
work->gameWork.objWork.moveFlag |= 0x88280;
work->gameWork.objWork.scale.x = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z = FLOAT_TO_FX32(1.0);
StageTask__SetHitbox(&work->gameWork.objWork, -8, -4, 8, 4);

ObjRect__SetAttackStat(&work->gameWork.colliders[0], 2, 0x40);
ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 1, 0x40);
ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -12, -24, -32, 12, 0, 32);
work->gameWork.colliders[0].parent = &work->gameWork.objWork;
ObjRect__SetOnDefend(&work->gameWork.colliders[0], Boss5SeaFish__OnDefend);
work->gameWork.colliders[0].flag |= 4;

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->ani, sBoss5EmptyPath, 3, &gBossAssetFileList[1], NULL);
work->ani.ani.work.scale.x = 0x34CC;
work->ani.ani.work.scale.y = 0x34CC;
work->ani.ani.work.scale.z = 0x34CC;
ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->ani, aBoss5Nsbca, NULL, gGameArchiveStage);
BossHelpers__SetAnimation(&work->ani.ani, B3D_ANIM_JOINT_ANIM, work->ani.resources[B3D_RESOURCE_JOINT_ANIM], 26, NULL, TRUE);
Boss5Stage__AddEnemy();
work->gameWork.objWork.moveFlag |= 0x1F00;
work->gameWork.objWork.flag |= 2;

return &work->gameWork;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r5, r0
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	ldr r0, =0x000004E4
	mov r6, r1
	mov r7, r2
	str r0, [sp, #8]
	mov r2, #0
	ldr r0, =StageTask_Main
	ldr r1, =Boss5SeaFish__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x000004E4
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	mov r0, r4
	mov r1, r5
	mov r2, r6
	mov r3, r7
	bl GameObject__InitFromObject
	mov r0, r4
	ldr r1, =Boss5SeaFish__State_Active
	add r0, #0xf4
	str r1, [r0]
	mov r0, r4
	ldr r1, =Boss5SeaFish__Draw
	add r0, #0xfc
	str r1, [r0]
	ldr r1, [r4, #0x18]
	mov r0, #0x10
	orr r1, r0
	str r1, [r4, #0x18]
	mov r1, r0
	ldr r2, [r4, #0x20]
	add r1, #0xf0
	orr r1, r2
	str r1, [r4, #0x20]
	ldr r2, [r4, #0x1c]
	ldr r1, =0x00088280
	lsl r0, r0, #8
	orr r1, r2
	str r1, [r4, #0x1c]
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	mov r2, #4
	str r0, [r4, #0x40]
	mov r1, r2
	str r2, [sp]
	mov r0, r4
	sub r1, #0xc
	sub r2, #8
	mov r3, #8
	bl StageTask__SetHitbox
	mov r0, #0x86
	lsl r0, r0, #2
	add r5, r4, r0
	mov r0, r5
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	mov r0, r5
	mov r1, #1
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	mov r3, #0x20
	mov r0, #0xc
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r1, r3
	mov r2, r3
	str r3, [sp, #8]
	mov r0, r5
	sub r1, #0x2c
	sub r2, #0x38
	sub r3, #0x40
	bl ObjRect__SetBox3D
	ldr r0, =Boss5SeaFish__OnDefend
	str r4, [r5, #0x1c]
	str r0, [r5, #0x24]
	ldr r1, [r5, #0x18]
	mov r0, #4
	orr r0, r1
	str r0, [r5, #0x18]
	mov r0, #0xd9
	lsl r0, r0, #2
	add r5, r4, r0
	ldr r0, =gBossAssetFileList+0x00000008
	ldr r2, =sBoss5EmptyPath
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, r4
	mov r1, r5
	mov r3, #3
	bl ObjAction3dNNModelLoad
	ldr r0, =0x000034CC
	ldr r2, =aBoss5Nsbca
	str r0, [r5, #0x18]
	str r0, [r5, #0x1c]
	str r0, [r5, #0x20]
	ldr r0, =gGameArchiveStage
	mov r1, r5
	ldr r0, [r0, #0]
	mov r3, #0
	str r0, [sp]
	mov r0, r4
	bl ObjAction3dNNMotionLoad
	mov r1, #0
	mov r2, #0x52
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	lsl r2, r2, #2
	ldr r2, [r5, r2]
	mov r0, r5
	mov r3, #0x1a
	bl BossHelpers__SetAnimation
	bl Boss5Stage__AddEnemy
	mov r0, #0x1f
	ldr r1, [r4, #0x1c]
	lsl r0, r0, #8
	orr r0, r1
	str r0, [r4, #0x1c]
	ldr r1, [r4, #0x18]
	mov r0, #2
	orr r0, r1
	str r0, [r4, #0x18]
	mov r0, r4
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// one of the organs inside the whale; breaking them gives the player more time
NONMATCH_FUNC GameObjectTask *Boss5LifeSupport__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

if (!Boss5Stage__CheckCanSpawnLifeSupport(mapObject))
    return NULL;

if (Boss5Stage__ViewOutCheck(x, y, (s16)(264 - GameObject__ViewOffsetTable[mapObject->id]), 0, 0, 0, 0))
    return NULL;

if (Boss5Stage__DestroyedLifeSupport(mapObject->left))
    return NULL;

Task *task = CreateStageTask(Boss5LifeSupport__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5Object);

Boss5Object *work = TaskGetWork(task, Boss5Object);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskOutFunc(&work->gameWork.objWork, Boss5Stage__DrawCommonObject);
SetTaskViewCheckFunc(&work->gameWork.objWork, Boss5Stage__ViewCheck);
work->gameWork.objWork.displayFlag |= 0x100;
work->gameWork.objWork.moveFlag |= 0x9F00;
work->gameWork.objWork.scale.x = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z = FLOAT_TO_FX32(1.0);

ObjRect__SetAttackStat(&work->gameWork.colliders[0], 0, 0);
ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 1, 0x40);
switch (mapObject->flags & 3)
{
    case 0:
        ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -12, -24, -32, 12, 0, 32);
        work->gameWork.collisionObject.work.parent    = &work->gameWork.objWork;
        work->gameWork.collisionObject.work.diff_data = Boss5Stage__GetHeightMasks();
        work->gameWork.collisionObject.work.attr      = 0;
        work->gameWork.collisionObject.work.width     = 20;
        work->gameWork.collisionObject.work.height    = 16;
        work->gameWork.collisionObject.work.ofst_x    = -10;
        work->gameWork.collisionObject.work.ofst_y    = -16;
        break;

    case 1:
        ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -12, 0, -32, 12, 24, 32);
        break;

    case 2:
        ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -24, -12, -32, 0, 12, 32);
        break;

    case 3:
        ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, 0, -12, -32, 24, 12, 32);
        break;
}
work->gameWork.colliders[0].parent = &work->gameWork.objWork;
ObjRect__SetOnDefend(&work->gameWork.colliders[0], Boss5LifeSupport__OnDefend);
work->gameWork.colliders[0].flag |= 4;

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->ani, sBoss5EmptyPath, 4, &gBossAssetFileList[1], NULL);
work->ani.ani.work.scale.x = 0x34CC;
work->ani.ani.work.scale.y = 0x34CC;
work->ani.ani.work.scale.z = 0x34CC;
switch (mapObject->flags & 3)
{
    case 1:
        MTX_RotZ33(&work->ani.ani.work.rotation, SinFX(0x8000), CosFX(0x8000));
        break;

    case 2:
        MTX_RotZ33(&work->ani.ani.work.rotation, SinFX(0x4000), CosFX(0x4000));
        break;

    case 3:
        MTX_RotZ33(&work->ani.ani.work.rotation, SinFX(0xC000), CosFX(0xC000));
        break;
}

return &work->gameWork;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r7, r0
	mov r5, r1
	mov r6, r2
	bl Boss5Stage__CheckCanSpawnLifeSupport
	cmp r0, #0
	bne _02174F58
	add sp, #0xc
	mov r0, #0
	pop {r4, r5, r6, r7, pc}
_02174F58:
	mov r4, #0
	str r4, [sp]
	str r4, [sp, #4]
	str r4, [sp, #8]
	ldrh r3, [r7, #2]
	ldr r2, =GameObject__ViewOffsetTable
	mov r0, r5
	ldrb r3, [r2, r3]
	mov r2, #0x42
	lsl r2, r2, #2
	sub r2, r2, r3
	lsl r2, r2, #0x10
	mov r1, r6
	asr r2, r2, #0x10
	mov r3, r4
	bl Boss5Stage__ViewOutCheck
	cmp r0, #0
	beq _02174F84
	add sp, #0xc
	mov r0, r4
	pop {r4, r5, r6, r7, pc}
_02174F84:
	mov r0, #6
	ldrsb r0, [r7, r0]
	bl Boss5Stage__DestroyedLifeSupport
	cmp r0, #0
	beq _02174F96
	add sp, #0xc
	mov r0, r4
	pop {r4, r5, r6, r7, pc}
_02174F96:
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #0x4e
	lsl r0, r0, #4
	str r0, [sp, #8]
	mov r2, r4
	ldr r0, =StageTask_Main
	ldr r1, =Boss5LifeSupport__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r2, #0x4e
	mov r0, #0
	mov r1, r4
	lsl r2, r2, #4
	bl MIi_CpuClear16
	mov r0, r4
	mov r1, r7
	mov r2, r5
	mov r3, r6
	bl GameObject__InitFromObject
	mov r0, r4
	ldr r1, =Boss5Stage__DrawCommonObject
	add r0, #0xfc
	str r1, [r0]
	mov r0, #0x11
	ldr r1, =Boss5Stage__ViewCheck
	lsl r0, r0, #4
	str r1, [r4, r0]
	ldr r1, [r4, #0x20]
	sub r0, #0x10
	orr r0, r1
	str r0, [r4, #0x20]
	mov r0, #0x9f
	ldr r1, [r4, #0x1c]
	lsl r0, r0, #8
	orr r0, r1
	str r0, [r4, #0x1c]
	mov r0, #1
	lsl r0, r0, #0xc
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	mov r0, #0xb6
	lsl r0, r0, #2
	add r5, r4, r0
	sub r0, #0xc0
	add r6, r4, r0
	mov r1, #0
	mov r0, r6
	mov r2, r1
	bl ObjRect__SetAttackStat
	mov r0, r6
	mov r1, #1
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	ldrh r1, [r7, #4]
	mov r0, #3
	and r0, r1
	cmp r0, #3
	bhi _021750CA
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02175030:
	.hword _02175038 - _02175030 - 2
	.hword _02175074 - _02175030 - 2
	.hword _02175090 - _02175030 - 2
	.hword _021750AE - _02175030 - 2
_02175038:
	mov r0, #0xc
	mov r3, #0x20
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r1, r3
	mov r2, r3
	str r3, [sp, #8]
	mov r0, r6
	sub r1, #0x2c
	sub r2, #0x38
	sub r3, #0x40
	bl ObjRect__SetBox3D
	str r4, [r5]
	bl Boss5Stage__GetHeightMasks
	str r0, [r5, #0x24]
	mov r0, #0
	strh r0, [r5, #0x22]
	mov r0, #0x14
	mov r1, #0x10
	strh r0, [r5, #0x30]
	mov r0, r1
	strh r1, [r5, #0x32]
	sub r0, #0x1a
	strh r0, [r5, #0x18]
	sub r1, #0x20
	strh r1, [r5, #0x1a]
	b _021750CA
_02175074:
	mov r0, #0xc
	str r0, [sp]
	mov r0, #0x18
	mov r2, #0
	str r0, [sp, #4]
	mov r1, #0x20
	mov r3, r2
	str r1, [sp, #8]
	mov r0, r6
	sub r1, #0x2c
	sub r3, #0x20
	bl ObjRect__SetBox3D
	b _021750CA
_02175090:
	mov r0, #0
	mov r3, #0x20
	str r0, [sp]
	mov r0, #0xc
	str r0, [sp, #4]
	mov r1, r3
	mov r2, r3
	str r3, [sp, #8]
	mov r0, r6
	sub r1, #0x38
	sub r2, #0x2c
	sub r3, #0x40
	bl ObjRect__SetBox3D
	b _021750CA
_021750AE:
	mov r0, #0x18
	mov r3, #0
	str r0, [sp]
	mov r0, #0xc
	str r0, [sp, #4]
	mov r0, #0x20
	mov r2, r3
	str r0, [sp, #8]
	mov r1, r3
	mov r0, r6
	sub r2, #0xc
	sub r3, #0x20
	bl ObjRect__SetBox3D
_021750CA:
	ldr r0, =Boss5LifeSupport__OnDefend
	str r4, [r6, #0x1c]
	str r0, [r6, #0x24]
	ldr r0, [r6, #0x18]
	mov r3, #4
	orr r0, r3
	str r0, [r6, #0x18]
	mov r0, #0xd9
	lsl r0, r0, #2
	add r5, r4, r0
	ldr r0, =gBossAssetFileList+0x00000008
	ldr r2, =sBoss5EmptyPath
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, r4
	mov r1, r5
	bl ObjAction3dNNModelLoad
	ldr r0, =0x000034CC
	str r0, [r5, #0x18]
	str r0, [r5, #0x1c]
	str r0, [r5, #0x20]
	ldrh r1, [r7, #4]
	mov r0, #3
	and r0, r1
	cmp r0, #3
	bhi _02175150
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0217510E:
	.hword _02175150 - _0217510E - 2
	.hword _02175116 - _0217510E - 2
	.hword _0217512A - _0217510E - 2
	.hword _0217513E - _0217510E - 2
_02175116:
	ldr r3, =FX_SinCosTable_+0x00002000
	mov r1, #0
	mov r2, #2
	add r5, #0x24
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	mov r0, r5
	bl MTX_RotZ33_
	b _02175150
_0217512A:
	ldr r3, =FX_SinCosTable_+0x00001000
	mov r1, #0
	mov r2, #2
	add r5, #0x24
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	mov r0, r5
	bl MTX_RotZ33_
	b _02175150
_0217513E:
	ldr r3, =FX_SinCosTable_+0x00003000
	mov r1, #0
	mov r2, #2
	add r5, #0x24
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	mov r0, r5
	bl MTX_RotZ33_
_02175150:
	mov r0, r4
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// a gate inside the whale, open from a certain phase on
NONMATCH_FUNC GameObjectTask *Boss5Shutter__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
UNUSED(type);

if (sBoss5StageTask == NULL)
    return NULL;

if (mapObject->left == Boss5__GetBossPhase(TaskGetWork(sBoss5StageTask, Boss5Stage)))
    return NULL;

Task *task = CreateStageTask(Boss5Shutter__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2), Boss5Object);

Boss5Object *work = TaskGetWork(task, Boss5Object);
TaskInitWork16(work);
GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

SetTaskViewCheckFunc(&work->gameWork.objWork, Boss5Stage__ViewCheck);
SetTaskOutFunc(&work->gameWork.objWork, Boss5Stage__DrawCommonObject);
work->gameWork.objWork.displayFlag |= 0x100;
work->gameWork.objWork.moveFlag |= 0x9F00;
work->gameWork.objWork.scale.x = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.y = FLOAT_TO_FX32(1.0);
work->gameWork.objWork.scale.z = FLOAT_TO_FX32(1.0);

work->gameWork.collisionObject.work.parent    = &work->gameWork.objWork;
work->gameWork.collisionObject.work.diff_data = Boss5Stage__GetHeightMasks();
work->gameWork.collisionObject.work.attr      = 0;
if (mapObject->flags & 1)
{
    work->gameWork.collisionObject.work.width  = 128;
    work->gameWork.collisionObject.work.height = 64;
    work->gameWork.collisionObject.work.ofst_x = -64;
    work->gameWork.collisionObject.work.ofst_y = -32;
}
else
{
    work->gameWork.collisionObject.work.width  = 64;
    work->gameWork.collisionObject.work.height = 128;
    work->gameWork.collisionObject.work.ofst_x = -32;
    work->gameWork.collisionObject.work.ofst_y = -64;
}

ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->ani, sBoss5EmptyPath, 5, &gBossAssetFileList[1], NULL);
work->ani.ani.work.scale.x = 0x8000;
work->ani.ani.work.scale.y = 0x8000;
work->ani.ani.work.scale.z = 0x8000;
if (mapObject->flags & 1)
    MTX_RotZ33(&work->ani.ani.work.rotation, SinFX(0x4000), CosFX(0x4000));

return &work->gameWork;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r6, r0
	ldr r0, =sBoss5StageTask
	mov r5, r1
	ldr r0, [r0, #0]
	mov r7, r2
	cmp r0, #0
	bne _021751A0
	add sp, #0xc
	mov r0, #0
	pop {r4, r5, r6, r7, pc}
_021751A0:
	bl GetTaskWork_
	bl Boss5__GetBossPhase
	mov r1, #6
	ldrsb r1, [r6, r1]
	cmp r1, r0
	bne _021751B6
	add sp, #0xc
	mov r0, #0
	pop {r4, r5, r6, r7, pc}
_021751B6:
	mov r0, #0x15
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	mov r0, #0x4e
	lsl r0, r0, #4
	str r0, [sp, #8]
	mov r2, #0
	ldr r0, =StageTask_Main
	ldr r1, =Boss5Shutter__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r2, #0x4e
	mov r0, #0
	mov r1, r4
	lsl r2, r2, #4
	bl MIi_CpuClear16
	mov r0, r4
	mov r1, r6
	mov r2, r5
	mov r3, r7
	bl GameObject__InitFromObject
	mov r1, #0x11
	ldr r0, =Boss5Stage__ViewCheck
	lsl r1, r1, #4
	str r0, [r4, r1]
	mov r0, r4
	ldr r2, =Boss5Stage__DrawCommonObject
	add r0, #0xfc
	str r2, [r0]
	ldr r0, [r4, #0x20]
	sub r1, #0x10
	orr r0, r1
	str r0, [r4, #0x20]
	mov r0, #0x9f
	ldr r1, [r4, #0x1c]
	lsl r0, r0, #8
	orr r0, r1
	str r0, [r4, #0x1c]
	mov r0, #1
	lsl r0, r0, #0xc
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	mov r0, #0xb6
	lsl r0, r0, #2
	add r5, r4, r0
	str r4, [r5]
	bl Boss5Stage__GetHeightMasks
	str r0, [r5, #0x24]
	mov r0, #0
	strh r0, [r5, #0x22]
	ldrh r1, [r6, #4]
	mov r0, #1
	tst r0, r1
	beq _02175248
	mov r0, #0x80
	mov r1, #0x40
	strh r0, [r5, #0x30]
	mov r0, r1
	strh r1, [r5, #0x32]
	sub r0, #0x80
	strh r0, [r5, #0x18]
	sub r1, #0x60
	b _02175258
_02175248:
	mov r0, #0x40
	mov r1, #0x80
	strh r0, [r5, #0x30]
	mov r0, r1
	strh r1, [r5, #0x32]
	sub r0, #0xa0
	strh r0, [r5, #0x18]
	sub r1, #0xc0
_02175258:
	mov r0, #0xd9
	lsl r0, r0, #2
	strh r1, [r5, #0x1a]
	add r5, r4, r0
	ldr r0, =gBossAssetFileList+0x00000008
	ldr r2, =sBoss5EmptyPath
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, r4
	mov r1, r5
	mov r3, #5
	bl ObjAction3dNNModelLoad
	mov r0, #2
	lsl r0, r0, #0xe
	str r0, [r5, #0x18]
	str r0, [r5, #0x1c]
	str r0, [r5, #0x20]
	ldrh r1, [r6, #4]
	mov r0, #1
	tst r0, r1
	beq _02175298
	ldr r3, =FX_SinCosTable_+0x00001000
	mov r1, #0
	mov r2, #2
	add r5, #0x24
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	mov r0, r5
	bl MTX_RotZ33_
_02175298:
	mov r0, r4
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// where the whale's mouth is and how it is turned, for the splash it makes
NONMATCH_FUNC void Boss5__GetSplashMatrix(FXMatrix43 *mtx)
{
#ifdef NON_MATCHING
if (sBoss5StageTask == NULL)
{
    MTX_Identity43(mtx->nnMtx);
    return;
}

*mtx = TaskGetWork(sBoss5StageTask, Boss5Stage)->boss->mtxCenter;

mtx->nnMtx->m[1][0] = 0;
mtx->nnMtx->m[1][1] = FLOAT_TO_FX32(1.0);
mtx->nnMtx->m[1][2] = 0;
mtx->nnMtx->m[2][1] = 0;
VEC_Normalize((VecFx32 *)&mtx->nnMtx->m[2][0], (VecFx32 *)&mtx->nnMtx->m[2][0]);
VEC_CrossProduct((VecFx32 *)&mtx->nnMtx->m[1][0], (VecFx32 *)&mtx->nnMtx->m[2][0], (VecFx32 *)&mtx->nnMtx->m[0][0]);
mtx->nnMtx->m[3][1] -= 0x46000;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r1, =sBoss5StageTask
	mov r4, r0
	ldr r1, [r1, #0]
	cmp r1, #0
	bne _021752D2
	bl MTX_Identity43_
	pop {r3, r4, r5, pc}
_021752D2:
	mov r0, r1
	bl GetTaskWork_
	mov r1, #0xdd
	lsl r1, r1, #2
	ldr r1, [r0, r1]
	mov r0, #0x1f
	lsl r0, r0, #6
	add r5, r1, r0
	mov r3, r4
	mov r2, #6
_021752E8:
	ldmia r5!, {r0, r1}
	stmia r3!, {r0, r1}
	sub r2, r2, #1
	bne _021752E8
	mov r1, #0
	mov r0, #1
	str r1, [r4, #0xc]
	lsl r0, r0, #0xc
	str r0, [r4, #0x10]
	mov r0, r4
	str r1, [r4, #0x14]
	add r0, #0x18
	str r1, [r4, #0x1c]
	mov r1, r0
	bl VEC_Normalize
	mov r0, r4
	mov r1, r4
	add r0, #0xc
	add r1, #0x18
	mov r2, r4
	bl VEC_CrossProduct
	mov r0, #0x46
	ldr r1, [r4, #0x28]
	lsl r0, r0, #0xc
	sub r0, r1, r0
	str r0, [r4, #0x28]
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the far background, and the countdown's files from the stage's archive
NONMATCH_FUNC void Boss5__LoadAssets(Boss5Assets *assets)
{
#ifdef NON_MATCHING
assets->background = MapFarSys__GetAsset();

NNSFndArchive arc;
NNS_FndMountArchive(&arc, aExc_6, gGameArchiveStage);
assets->sprTimer = NNS_FndGetArchiveFileByIndex(&arc, 26);
assets->bpaTimer = NNS_FndGetArchiveFileByIndex(&arc, 24);
assets->bpaStage = NNS_FndGetArchiveFileByIndex(&arc, 25);
NNS_FndUnmountArchive(&arc);
#else
    // clang-format off
	push {r4, lr}
	sub sp, #0x68
	mov r4, r0
	bl MapFarSys__GetAsset
	str r0, [r4]
	ldr r2, =gGameArchiveStage
	ldr r1, =aExc_6
	ldr r2, [r2, #0]
	add r0, sp, #0
	bl NNS_FndMountArchive
	add r0, sp, #0
	mov r1, #0x1a
	bl NNS_FndGetArchiveFileByIndex
	str r0, [r4, #4]
	add r0, sp, #0
	mov r1, #0x18
	bl NNS_FndGetArchiveFileByIndex
	str r0, [r4, #8]
	add r0, sp, #0
	mov r1, #0x19
	bl NNS_FndGetArchiveFileByIndex
	str r0, [r4, #0xc]
	add r0, sp, #0
	bl NNS_FndUnmountArchive
	add sp, #0x68
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the digits of the time left inside the whale, on the top screen
NONMATCH_FUNC void Boss5__InitCountdownSprites(Boss5Stage *work)
{
#ifdef NON_MATCHING
if (work->timerLoaded)
    return;

s16 secondsPos[2][2] = { { sBoss5SecondsPositions[0], sBoss5SecondsPositions[1] }, { sBoss5SecondsPositions[2], sBoss5SecondsPositions[3] } };
u32 i;

for (i = 0; i < 2; i++)
{
    AnimatorSprite *animator = &work->aniSeconds[i];
    AnimatorSprite__Init(animator, work->assets.sprTimer, 0, ANIMATOR_FLAG_DISABLE_PALETTES, FALSE, PIXEL_MODE_SPRITE,
                         VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(work->assets.sprTimer, 0)), PALETTE_MODE_SPRITE,
                         VRAMSystem__VRAM_PALETTE_OBJ[0], SPRITE_PRIORITY_0, SPRITE_ORDER_0);
    animator->cParam.palette = ObjDrawAllocSpritePalette(work->assets.sprTimer, 0, 0x76);
    animator->pos.x          = secondsPos[i][0];
    animator->pos.y          = secondsPos[i][1];
}

AnimatorSprite__Init(&work->aniSeparator, work->assets.sprTimer, 20, ANIMATOR_FLAG_DISABLE_PALETTES, FALSE, PIXEL_MODE_SPRITE,
                     VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(work->assets.sprTimer, 20)), PALETTE_MODE_SPRITE,
                     VRAMSystem__VRAM_PALETTE_OBJ[0], SPRITE_PRIORITY_0, SPRITE_ORDER_0);
work->aniSeparator.cParam.palette = ObjDrawAllocSpritePalette(work->assets.sprTimer, 20, 0x76);
work->aniSeparator.pos.x          = 134;
work->aniSeparator.pos.y          = 30;
AnimatorSprite__ProcessAnimationFast(&work->aniSeparator);

s16 centisecondsPos[2][2] = { { sBoss5CentisecondsPositions[0], sBoss5CentisecondsPositions[1] }, { sBoss5CentisecondsPositions[2], sBoss5CentisecondsPositions[3] } };
AnimatorSprite *animator;

for (i = 0; i < 2; i++)
{
    animator = &work->aniCentiseconds[i];
    AnimatorSprite__Init(animator, work->assets.sprTimer, 10, ANIMATOR_FLAG_DISABLE_PALETTES, FALSE, PIXEL_MODE_SPRITE,
                         VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(work->assets.sprTimer, 10)), PALETTE_MODE_SPRITE,
                         VRAMSystem__VRAM_PALETTE_OBJ[0], SPRITE_PRIORITY_0, SPRITE_ORDER_0);
    animator->cParam.palette = ObjDrawAllocSpritePalette(work->assets.sprTimer, 10, 0x76);
    animator->pos.x          = centisecondsPos[i][0];
    animator->pos.y          = centisecondsPos[i][1];
}

InitPaletteAnimator(&work->aniTimerPalette, work->assets.bpaTimer, 0, ANIMATORBPA_FLAG_CAN_LOOP, 0,
                    VRAMKEY_TO_ADDR((u8 *)VRAMSystem__VRAM_PALETTE_OBJ[0] + animator->cParam.palette * 32));
work->timerLoaded = TRUE;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x38
	ldr r1, =0x00000B14
	mov r5, r0
	ldr r0, [r5, r1]
	cmp r0, #0
	beq _02175380
	b _02175512
_02175380:
	ldr r2, =sBoss5MouthOpenTimeRematch
	mov r0, #0
	ldrh r3, [r2, #0x10]
	str r0, [sp, #0x24]
	add r0, sp, #0x28
	strh r3, [r0, #8]
	ldrh r3, [r2, #0x12]
	add r6, sp, #0x30
	strh r3, [r0, #0xa]
	ldrh r3, [r2, #0x14]
	ldrh r2, [r2, #0x16]
	strh r3, [r0, #0xc]
	strh r2, [r0, #0xe]
	add r0, r1, #4
	add r4, r5, r0
	ldr r0, =VRAMSystem__VRAM_PALETTE_OBJ
	ldr r7, [r0, #0]
_021753A2:
	mov r0, #0xda
	lsl r0, r0, #2
	ldr r0, [r5, r0]
	mov r1, #0
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	str r7, [sp, #0x10]
	str r0, [sp, #0x14]
	mov r1, #0xda
	str r0, [sp, #0x18]
	lsl r1, r1, #2
	ldr r1, [r5, r1]
	mov r0, r4
	mov r2, #0
	mov r3, #0x10
	bl AnimatorSprite__Init
	mov r0, #0xda
	lsl r0, r0, #2
	ldr r0, [r5, r0]
	mov r1, #0
	mov r2, #0x76
	bl ObjDrawAllocSpritePalette
	mov r1, r4
	add r1, #0x50
	strh r0, [r1]
	mov r0, #0
	ldrsh r0, [r6, r0]
	strh r0, [r4, #8]
	mov r0, #2
	ldrsh r0, [r6, r0]
	add r6, r6, #4
	strh r0, [r4, #0xa]
	ldr r0, [sp, #0x24]
	add r4, #0x64
	add r0, r0, #1
	str r0, [sp, #0x24]
	cmp r0, #2
	blt _021753A2
	mov r0, #0xbe
	lsl r0, r0, #4
	add r4, r5, r0
	mov r0, #0xda
	lsl r0, r0, #2
	ldr r0, [r5, r0]
	mov r1, #0x14
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	str r7, [sp, #0x10]
	str r1, [sp, #0x14]
	str r1, [sp, #0x18]
	mov r1, #0xda
	lsl r1, r1, #2
	ldr r1, [r5, r1]
	mov r0, r4
	mov r2, #0x14
	mov r3, #0x10
	bl AnimatorSprite__Init
	mov r0, #0xda
	lsl r0, r0, #2
	ldr r0, [r5, r0]
	mov r1, #0x14
	mov r2, #0x76
	bl ObjDrawAllocSpritePalette
	mov r1, r4
	add r1, #0x50
	strh r0, [r1]
	mov r0, #0x86
	strh r0, [r4, #8]
	mov r0, #0x1e
	mov r1, #0
	strh r0, [r4, #0xa]
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, =sBoss5MouthOpenTimeRematch
	mov r0, #0
	str r0, [sp, #0x20]
	ldrh r2, [r1, #0x18]
	add r0, sp, #0x28
	add r6, sp, #0x28
	strh r2, [r0]
	ldrh r2, [r1, #0x1a]
	strh r2, [r0, #2]
	ldrh r2, [r1, #0x1c]
	ldrh r1, [r1, #0x1e]
	strh r2, [r0, #4]
	strh r1, [r0, #6]
	ldr r0, =0x00000C44
	add r4, r5, r0
_02175484:
	mov r0, #0xda
	lsl r0, r0, #2
	ldr r0, [r5, r0]
	mov r1, #0xa
	str r4, [sp, #0x1c]
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	str r7, [sp, #0x10]
	str r0, [sp, #0x14]
	mov r1, #0xda
	str r0, [sp, #0x18]
	lsl r1, r1, #2
	ldr r1, [r5, r1]
	mov r0, r4
	mov r2, #0xa
	mov r3, #0x10
	bl AnimatorSprite__Init
	mov r0, #0xda
	lsl r0, r0, #2
	ldr r0, [r5, r0]
	mov r1, #0xa
	mov r2, #0x76
	bl ObjDrawAllocSpritePalette
	mov r1, r4
	add r1, #0x50
	strh r0, [r1]
	mov r0, #0
	ldrsh r0, [r6, r0]
	strh r0, [r4, #8]
	mov r0, #2
	ldrsh r0, [r6, r0]
	add r6, r6, #4
	strh r0, [r4, #0xa]
	ldr r0, [sp, #0x20]
	add r4, #0x64
	add r0, r0, #1
	str r0, [sp, #0x20]
	cmp r0, #2
	blt _02175484
	ldr r0, [sp, #0x1c]
	mov r2, #0
	add r0, #0x50
	str r2, [sp]
	str r0, [sp, #0x1c]
	ldrh r0, [r0, #0]
	mov r1, #0xdb
	lsl r1, r1, #2
	lsl r0, r0, #5
	add r0, r7, r0
	str r0, [sp, #4]
	ldr r0, =0x00000D0C
	ldr r1, [r5, r1]
	add r0, r5, r0
	mov r3, #2
	bl InitPaletteAnimator
	ldr r0, =0x00000B14
	mov r1, #1
	str r1, [r5, r0]
_02175512:
	add sp, #0x38
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// releases the countdown's sprites and palettes
NONMATCH_FUNC void Boss5__ReleaseCountdownSprites(Boss5Stage *work)
{
#ifdef NON_MATCHING
if (!work->timerLoaded)
    return;

for (s32 i = 0; i < 2; i++)
{
    ObjDrawReleaseSpritePalette(work->aniSeconds[i].cParam.palette);
    AnimatorSprite__Release(&work->aniSeconds[i]);
}

ObjDrawReleaseSpritePalette(work->aniSeparator.cParam.palette);
AnimatorSprite__Release(&work->aniSeparator);

for (s32 i = 0; i < 2; i++)
{
    ObjDrawReleaseSpritePalette(work->aniCentiseconds[i].cParam.palette);
    AnimatorSprite__Release(&work->aniCentiseconds[i]);
}

ReleasePaletteAnimator(&work->aniTimerPalette);
work->timerLoaded = FALSE;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r6, r0
	ldr r0, =0x00000B14
	ldr r1, [r6, r0]
	cmp r1, #0
	beq _021755A4
	add r0, r0, #4
	mov r4, #0
	add r5, r6, r0
_0217553E:
	mov r0, r5
	add r0, #0x50
	ldrh r0, [r0, #0]
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	bl ObjDrawReleaseSpritePalette
	mov r0, r5
	bl AnimatorSprite__Release
	add r4, r4, #1
	add r5, #0x64
	cmp r4, #2
	blt _0217553E
	mov r4, #0xbe
	lsl r4, r4, #4
	add r0, r6, r4
	add r0, #0x50
	ldrh r0, [r0, #0]
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	bl ObjDrawReleaseSpritePalette
	add r0, r6, r4
	bl AnimatorSprite__Release
	mov r0, r4
	add r0, #0x64
	mov r5, #0
	add r4, r6, r0
_0217557A:
	mov r0, r4
	add r0, #0x50
	ldrh r0, [r0, #0]
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	bl ObjDrawReleaseSpritePalette
	mov r0, r4
	bl AnimatorSprite__Release
	add r5, r5, #1
	add r4, #0x64
	cmp r5, #2
	blt _0217557A
	ldr r0, =0x00000D0C
	add r0, r6, r0
	bl ReleasePaletteAnimator
	ldr r0, =0x00000B14
	mov r1, #0
	str r1, [r6, r0]
_021755A4:
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// writes the time left in the digits; they blink red in the last ten seconds
NONMATCH_FUNC void Boss5Stage__UpdateNumberSprites(Boss5Stage *work)
{
#ifdef NON_MATCHING
if (!work->timerLoaded)
    return;

u16 minutes;
u16 seconds;
u16 centiseconds;
AkUtilFrameToTime(work->countdown, &minutes, &seconds, &centiseconds);

u16 tens = FX_DivS32(seconds, 10);
AnimatorSprite__SetAnimation(&work->aniSeconds[1], tens);
AnimatorSprite__ProcessAnimationFast(&work->aniSeconds[1]);
AnimatorSprite__SetAnimation(&work->aniSeconds[0], (u16)(seconds - tens * 10));
AnimatorSprite__ProcessAnimationFast(&work->aniSeconds[0]);

u16 tens2 = FX_DivS32(centiseconds, 10);
AnimatorSprite__SetAnimation(&work->aniCentiseconds[1], (u16)(tens2 + 10));
AnimatorSprite__ProcessAnimationFast(&work->aniCentiseconds[1]);
AnimatorSprite__SetAnimation(&work->aniCentiseconds[0], (u16)((u16)(centiseconds - tens2 * 10) + 10));
AnimatorSprite__ProcessAnimationFast(&work->aniCentiseconds[0]);

if (work->countdown < 600)
{
    if (work->aniTimerPalette.animID != 1)
        SetPaletteAnimation(&work->aniTimerPalette, 1);
}
else
{
    if (work->aniTimerPalette.animID != 0)
        SetPaletteAnimation(&work->aniTimerPalette, 0);
}
AnimatePalette(&work->aniTimerPalette);
DrawAnimatedPalette(&work->aniTimerPalette);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #8
	mov r4, r0
	ldr r0, =0x00000B14
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _021756B2
	ldr r0, =0x00000404
	add r2, sp, #0
	ldrh r0, [r4, r0]
	add r1, sp, #4
	add r2, #2
	add r3, sp, #0
	bl AkUtilFrameToTime
	add r0, sp, #0
	ldrh r0, [r0, #2]
	mov r1, #0xa
	bl FX_DivS32
	lsl r0, r0, #0x10
	lsr r5, r0, #0x10
	ldr r0, =0x00000B7C
	lsl r1, r5, #0x10
	add r0, r4, r0
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	ldr r0, =0x00000B7C
	mov r1, #0
	add r0, r4, r0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, sp, #0
	ldrh r1, [r0, #2]
	mov r0, #0xa
	mul r0, r5
	sub r0, r1, r0
	lsl r0, r0, #0x10
	lsr r1, r0, #0x10
	ldr r0, =0x00000B18
	lsl r1, r1, #0x10
	add r0, r4, r0
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	ldr r0, =0x00000B18
	mov r1, #0
	add r0, r4, r0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, sp, #0
	ldrh r0, [r0, #0]
	mov r1, #0xa
	bl FX_DivS32
	lsl r0, r0, #0x10
	lsr r5, r0, #0x10
	mov r1, r5
	ldr r0, =0x00000CA8
	add r1, #0xa
	lsl r1, r1, #0x10
	add r0, r4, r0
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	ldr r0, =0x00000CA8
	mov r1, #0
	add r0, r4, r0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r1, sp, #0
	ldrh r2, [r1, #0]
	mov r1, #0xa
	mul r1, r5
	sub r1, r2, r1
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	ldr r0, =0x00000C44
	add r1, #0xa
	lsl r1, r1, #0x10
	add r0, r4, r0
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	ldr r0, =0x00000C44
	mov r1, #0
	add r0, r4, r0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, =0x00000404
	ldrh r1, [r4, r0]
	mov r0, #0x96
	lsl r0, r0, #2
	cmp r1, r0
	bhs _0217568E
	mov r0, #0xd1
	lsl r0, r0, #4
	ldrh r1, [r4, r0]
	cmp r1, #1
	beq _021756A2
	sub r0, r0, #4
	add r0, r4, r0
	mov r1, #1
	bl SetPaletteAnimation
	b _021756A2
_0217568E:
	mov r0, #0xd1
	lsl r0, r0, #4
	ldrh r1, [r4, r0]
	cmp r1, #0
	beq _021756A2
	sub r0, r0, #4
	add r0, r4, r0
	mov r1, #0
	bl SetPaletteAnimation
_021756A2:
	ldr r0, =0x00000D0C
	add r0, r4, r0
	bl AnimatePalette
	ldr r0, =0x00000D0C
	add r0, r4, r0
	bl DrawAnimatedPalette
_021756B2:
	add sp, #8
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// draws the countdown
NONMATCH_FUNC void Boss5Stage__DrawSprites(Boss5Stage *work)
{
#ifdef NON_MATCHING
if (!work->timerLoaded)
    return;

for (s32 i = 0; i < 2; i++)
{
    AnimatorSprite__DrawFrame(&work->aniSeconds[i]);
}
AnimatorSprite__DrawFrame(&work->aniSeparator);
for (s32 i = 0; i < 2; i++)
{
    AnimatorSprite__DrawFrame(&work->aniCentiseconds[i]);
}
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r6, r0
	ldr r0, =0x00000B14
	ldr r1, [r6, r0]
	cmp r1, #0
	beq _02175712
	add r0, r0, #4
	mov r4, #0
	add r5, r6, r0
_021756E6:
	mov r0, r5
	bl AnimatorSprite__DrawFrame
	add r4, r4, #1
	add r5, #0x64
	cmp r4, #2
	blt _021756E6
	mov r0, #0xbe
	lsl r0, r0, #4
	add r0, r6, r0
	bl AnimatorSprite__DrawFrame
	ldr r0, =0x00000C44
	mov r4, #0
	add r5, r6, r0
_02175704:
	mov r0, r5
	bl AnimatorSprite__DrawFrame
	add r4, r4, #1
	add r5, #0x64
	cmp r4, #2
	blt _02175704
_02175712:
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// TRUE when the place is off both screens (the stage's own copy of StageTask__ViewOutCheck)
NONMATCH_FUNC BOOL Boss5Stage__ViewOutCheck(fx32 x, fx32 y, s16 offset, s16 sLeft, s16 sTop, s16 sRight, s16 sBottom)
{
#ifdef NON_MATCHING
s32 testLeft, testTop;
s32 testRight, testBottom;

s16 screenWidth = HW_LCD_WIDTH, screenHeight = HW_LCD_HEIGHT;

if (g_obj.scale.x != FLOAT_TO_FX32(1.0))
    screenWidth = (s16)FX_Mul(screenWidth, (FLOAT_TO_FX32(2.0) - g_obj.scale.x));
if (g_obj.scale.y != FLOAT_TO_FX32(1.0))
    screenHeight = (s16)FX_Mul(screenHeight, (FLOAT_TO_FX32(2.0) - g_obj.scale.y));

if ((g_obj.flag & OBJECTMANAGER_FLAG_USE_DUAL_CAMERAS) != 0)
{
    if (g_obj.camera[GRAPHICS_ENGINE_A].y < g_obj.camera[GRAPHICS_ENGINE_B].y)
    {
        testLeft   = FX32_TO_WHOLE(g_obj.camera[GRAPHICS_ENGINE_A].x) - offset;
        testTop    = FX32_TO_WHOLE(g_obj.camera[GRAPHICS_ENGINE_A].y) - offset;
        testRight  = screenWidth + (offset << 1);
        testBottom = (FX32_TO_WHOLE(g_obj.camera[GRAPHICS_ENGINE_B].y) - FX32_TO_WHOLE(g_obj.camera[GRAPHICS_ENGINE_A].y)) + screenHeight + (offset << 1);
    }
    else
    {
        testLeft   = FX32_TO_WHOLE(g_obj.camera[GRAPHICS_ENGINE_B].x) - offset;
        testTop    = FX32_TO_WHOLE(g_obj.camera[GRAPHICS_ENGINE_B].y) - offset;
        testRight  = screenWidth + (offset << 1);
        testBottom = (FX32_TO_WHOLE(g_obj.camera[GRAPHICS_ENGINE_A].y) - FX32_TO_WHOLE(g_obj.camera[GRAPHICS_ENGINE_B].y)) + screenHeight + (offset << 1);
    }

    testLeft += sLeft;
    testTop += sTop;
    testBottom += -sTop + sBottom;
    testRight += -sLeft + sRight;

    if ((testLeft <= FX32_TO_WHOLE(x) && (testLeft + testRight >= FX32_TO_WHOLE(x))) && (testTop <= FX32_TO_WHOLE(y) && testTop + testBottom >= FX32_TO_WHOLE(y)))
        return FALSE;
}
else
{
    testLeft   = FX32_TO_WHOLE(g_obj.camera[GRAPHICS_ENGINE_A].x) - offset;
    testTop    = FX32_TO_WHOLE(g_obj.camera[GRAPHICS_ENGINE_A].y) - offset;
    testRight  = screenWidth + (offset << 1);
    testBottom = screenHeight + (offset << 1);

    testLeft += sLeft;
    testTop += sTop;
    testBottom += -sTop + sBottom;
    testRight += -sLeft + sRight;

    if ((testLeft <= FX32_TO_WHOLE(x) && testLeft + testRight >= FX32_TO_WHOLE(x)) && (testTop <= FX32_TO_WHOLE(y) && testTop + testBottom >= FX32_TO_WHOLE(y)))
        return FALSE;

    testLeft = FX32_TO_WHOLE(g_obj.camera[GRAPHICS_ENGINE_B].x) - offset;
    testTop  = FX32_TO_WHOLE(g_obj.camera[GRAPHICS_ENGINE_B].y) - offset;

    testLeft += sLeft;
    testTop += sTop;

    if ((testLeft <= FX32_TO_WHOLE(x) && testLeft + testRight >= FX32_TO_WHOLE(x)) && (testTop <= FX32_TO_WHOLE(y) && testTop + testBottom >= FX32_TO_WHOLE(y)))
        return FALSE;
}

return TRUE;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x14
	str r0, [sp]
	ldr r0, =g_obj
	mov r5, #1
	lsl r5, r5, #8
	mov r4, r2
	str r1, [sp, #4]
	ldr r0, [r0, #0]
	lsl r2, r5, #4
	mov r7, r3
	mov r1, #0xc0
	ldr r6, [sp, #0x28]
	cmp r0, r2
	beq _0217575A
	lsl r2, r5, #5
	sub r3, r2, r0
	asr r2, r3, #0x1f
	lsr r0, r3, #0x18
	lsl r2, r2, #8
	orr r2, r0
	lsl r0, r3, #8
	lsl r3, r5, #3
	add r0, r0, r3
	ldr r3, =0x00000000
	adc r2, r3
	lsl r2, r2, #0x14
	lsr r0, r0, #0xc
	orr r0, r2
	lsl r0, r0, #0x10
	asr r5, r0, #0x10
_0217575A:
	ldr r0, =g_obj
	mov r2, #1
	ldr r0, [r0, #4]
	lsl r2, r2, #0xc
	cmp r0, r2
	beq _0217578A
	lsl r1, r2, #1
	sub r0, r1, r0
	asr r1, r0, #0x1f
	mov r2, #0xc0
	mov r3, #0
	bl _ull_mul
	mov r2, r0
	mov r0, #2
	mov r3, #0
	lsl r0, r0, #0xa
	add r0, r2, r0
	adc r1, r3
	lsl r1, r1, #0x14
	lsr r0, r0, #0xc
	orr r0, r1
	lsl r0, r0, #0x10
	asr r1, r0, #0x10
_0217578A:
	ldr r0, =g_obj
	mov r2, #2
	ldr r3, [r0, #0x28]
	lsl r2, r2, #0xa
	tst r2, r3
	beq _02175812
	ldr r3, [r0, #0x38]
	ldr r2, [r0, #0x30]
	cmp r2, r3
	bge _021757BC
	ldr r0, [r0, #0x2c]
	asr r0, r0, #0xc
	sub r0, r0, r4
	str r0, [sp, #8]
	asr r0, r2, #0xc
	str r0, [sp, #0xc]
	lsl r2, r4, #1
	sub r0, r0, r4
	add r4, r5, r2
	asr r5, r3, #0xc
	ldr r3, [sp, #0xc]
	sub r3, r5, r3
	add r1, r1, r3
	add r2, r2, r1
	b _021757D8
_021757BC:
	ldr r0, [r0, #0x34]
	asr r2, r2, #0xc
	asr r0, r0, #0xc
	sub r0, r0, r4
	str r0, [sp, #8]
	asr r0, r3, #0xc
	mov ip, r0
	lsl r3, r4, #1
	sub r0, r0, r4
	add r4, r5, r3
	mov r5, ip
	sub r2, r2, r5
	add r1, r1, r2
	add r2, r3, r1
_021757D8:
	add r5, sp, #0x18
	mov r3, #0x18
	ldrsh r3, [r5, r3]
	ldr r1, [sp, #8]
	add r0, r0, r6
	sub r3, r3, r6
	add r2, r2, r3
	mov r3, #0x14
	ldrsh r3, [r5, r3]
	add r1, r1, r7
	sub r3, r3, r7
	add r4, r4, r3
	ldr r3, [sp]
	asr r3, r3, #0xc
	cmp r1, r3
	bgt _02175892
	add r1, r1, r4
	cmp r1, r3
	blt _02175892
	ldr r1, [sp, #4]
	asr r1, r1, #0xc
	cmp r0, r1
	bgt _02175892
	add r0, r0, r2
	cmp r0, r1
	blt _02175892
	add sp, #0x14
	mov r0, #0
	pop {r4, r5, r6, r7, pc}
_02175812:
	ldr r2, [r0, #0x2c]
	lsl r3, r4, #1
	asr r2, r2, #0xc
	add r5, r5, r3
	str r5, [sp, #0x10]
	sub r2, r2, r4
	add r3, r1, r3
	add r1, r2, r7
	mov r5, #0x18
	add r2, sp, #0x18
	ldrsh r2, [r2, r5]
	ldr r0, [r0, #0x30]
	sub r2, r2, r6
	add r5, r3, r2
	mov r3, #0x14
	add r2, sp, #0x18
	ldrsh r2, [r2, r3]
	asr r0, r0, #0xc
	sub r0, r0, r4
	sub r3, r2, r7
	ldr r2, [sp, #0x10]
	add r0, r0, r6
	add r3, r2, r3
	ldr r2, [sp]
	asr r2, r2, #0xc
	cmp r1, r2
	bgt _02175862
	add r1, r1, r3
	cmp r1, r2
	blt _02175862
	ldr r1, [sp, #4]
	asr r1, r1, #0xc
	cmp r0, r1
	bgt _02175862
	add r0, r0, r5
	cmp r0, r1
	blt _02175862
	add sp, #0x14
	mov r0, #0
	pop {r4, r5, r6, r7, pc}
_02175862:
	ldr r1, =g_obj
	ldr r0, [r1, #0x34]
	ldr r1, [r1, #0x38]
	asr r0, r0, #0xc
	sub r0, r0, r4
	asr r1, r1, #0xc
	sub r1, r1, r4
	add r0, r0, r7
	add r4, r1, r6
	cmp r0, r2
	bgt _02175892
	add r0, r0, r3
	cmp r0, r2
	blt _02175892
	ldr r0, [sp, #4]
	asr r1, r0, #0xc
	cmp r4, r1
	bgt _02175892
	add r0, r4, r5
	cmp r0, r1
	blt _02175892
	add sp, #0x14
	mov r0, #0
	pop {r4, r5, r6, r7, pc}
_02175892:
	mov r0, #1
	add sp, #0x14
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the view check of the stage's objects
NONMATCH_FUNC BOOL Boss5Stage__ViewCheck(StageTask *work)
{
#ifdef NON_MATCHING
return Boss5Stage__ViewOutCheck(work->position.x, work->position.y, work->viewOutOffset, work->viewOutOffsetBoundsLeft, work->viewOutOffsetBoundsTop,
                                work->viewOutOffsetBoundsRight, work->viewOutOffsetBoundsBottom);
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0xc
	mov r3, r0
	mov r0, #0x10
	ldrsh r0, [r3, r0]
	mov r2, #0xc
	mov r4, #0xe
	str r0, [sp]
	mov r0, #0x12
	ldrsh r0, [r3, r0]
	str r0, [sp, #4]
	mov r0, #0x14
	ldrsh r0, [r3, r0]
	str r0, [sp, #8]
	ldr r0, [r3, #0x44]
	ldr r1, [r3, #0x48]
	ldrsh r2, [r3, r2]
	ldrsh r3, [r3, r4]
	bl Boss5Stage__ViewOutCheck
	add sp, #0xc
	pop {r3, r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// draws the jumping fish, on the screen that isn't the whale's inside
NONMATCH_FUNC void Boss5SeaFish__Draw(void)
{
#ifdef NON_MATCHING
Boss5Stage *stage = TaskGetWork(sBoss5StageTask, Boss5Stage);
Boss5Fish *work   = TaskGetWorkCurrent(Boss5Fish);

if (GetSwapBuffer3DTask() == NULL || SwapBuffer3D_GetPrimaryScreen() == 0)
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;

BossHelpers__RevertModifiedLights(&stage->lightConfigObject);
StageTask__Draw3D(&work->gameWork.objWork, &work->ani.ani.work);
BossHelpers__ApplyModifiedLights(&stage->lightConfigObject);
work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	ldr r0, =sBoss5StageTask
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl GetCurrentTaskWork_
	mov r6, #0xd9
	mov r5, r0
	lsl r6, r6, #2
	bl GetSwapBuffer3DTask
	cmp r0, #0
	beq _021758F2
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	bne _021758FA
_021758F2:
	ldr r1, [r5, #0x20]
	mov r0, #0x20
	orr r0, r1
	str r0, [r5, #0x20]
_021758FA:
	ldr r0, =0x000003C6
	add r0, r4, r0
	bl BossHelpers__RevertModifiedLights
	mov r0, r5
	add r1, r5, r6
	bl StageTask__Draw3D
	ldr r0, =0x000003C6
	add r0, r4, r0
	bl BossHelpers__ApplyModifiedLights
	ldr r1, [r5, #0x20]
	mov r0, #0x20
	bic r1, r0
	str r1, [r5, #0x20]
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// draws an object of the stage, only on the first screen
NONMATCH_FUNC void Boss5Stage__DrawCommonObject(void)
{
#ifdef NON_MATCHING
Boss5Stage *stage = TaskGetWork(sBoss5StageTask, Boss5Stage);
Boss5Object *work = TaskGetWorkCurrent(Boss5Object);

if (GetSwapBuffer3DTask() == NULL || SwapBuffer3D_GetPrimaryScreen() != 0)
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;

BossHelpers__RevertModifiedLights(&stage->lightConfigObject);
StageTask__Draw3D(&work->gameWork.objWork, &work->ani.ani.work);
BossHelpers__ApplyModifiedLights(&stage->lightConfigObject);
work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	ldr r0, =sBoss5StageTask
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl GetCurrentTaskWork_
	mov r6, #0xd9
	mov r5, r0
	lsl r6, r6, #2
	bl GetSwapBuffer3DTask
	cmp r0, #0
	beq _0217594A
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	beq _02175952
_0217594A:
	ldr r1, [r5, #0x20]
	mov r0, #0x20
	orr r0, r1
	str r0, [r5, #0x20]
_02175952:
	ldr r0, =0x000003C6
	add r0, r4, r0
	bl BossHelpers__RevertModifiedLights
	mov r0, r5
	add r1, r5, r6
	bl StageTask__Draw3D
	ldr r0, =0x000003C6
	add r0, r4, r0
	bl BossHelpers__ApplyModifiedLights
	ldr r1, [r5, #0x20]
	mov r0, #0x20
	bic r1, r0
	str r1, [r5, #0x20]
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the organs grow back
NONMATCH_FUNC void Boss5Stage__ResetLifeSupports(void)
{
#ifdef NON_MATCHING
if (sBoss5StageTask != NULL)
    TaskGetWork(sBoss5StageTask, Boss5Stage)->destroyedLifeSupports = 0;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =sBoss5StageTask
	ldr r0, [r0, #0]
	cmp r0, #0
	beq _02175990
	bl GetTaskWork_
	ldr r1, =0x00000D2C
	mov r2, #0
	str r2, [r0, r1]
_02175990:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// whether that organ is already broken
NONMATCH_FUNC BOOL Boss5Stage__DestroyedLifeSupport(s32 id)
{
#ifdef NON_MATCHING
if (sBoss5StageTask == NULL)
    return TRUE;

return TaskGetWork(sBoss5StageTask, Boss5Stage)->destroyedLifeSupports & (1 << id);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =sBoss5StageTask
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _021759AC
	mov r0, #1
	pop {r4, pc}
_021759AC:
	bl GetTaskWork_
	ldr r1, =0x00000D2C
	ldr r1, [r0, r1]
	mov r0, #1
	lsl r0, r4
	and r0, r1
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// marks an organ broken, or whole again
NONMATCH_FUNC void Boss5Stage__RemoveLifeSupport(s32 id, BOOL destroyed)
{
#ifdef NON_MATCHING
if (sBoss5StageTask == NULL)
    return;

Boss5Stage *work = TaskGetWork(sBoss5StageTask, Boss5Stage);
if (destroyed)
    work->destroyedLifeSupports |= 1 << id;
else
    work->destroyedLifeSupports &= ~(1 << id);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =sBoss5StageTask
	mov r4, r1
	ldr r0, [r0, #0]
	cmp r0, #0
	beq _021759F4
	bl GetTaskWork_
	cmp r4, #0
	ldr r1, =0x00000D2C
	beq _021759E8
	mov r2, #1
	ldr r3, [r0, r1]
	lsl r2, r5
	orr r2, r3
	str r2, [r0, r1]
	pop {r3, r4, r5, pc}
_021759E8:
	mov r2, #1
	lsl r2, r5
	ldr r3, [r0, r1]
	mvn r2, r2
	and r2, r3
	str r2, [r0, r1]
_021759F4:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the collision shape the organs and gates stand on
NONMATCH_FUNC void *Boss5Stage__GetHeightMasks(void)
{
#ifdef NON_MATCHING
return TaskGetWork(sBoss5StageTask, Boss5Stage)->heightMasks;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =sBoss5StageTask
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0xd3
	lsl r1, r1, #4
	add r0, r0, r1
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// some objects are only there on the normal difficulty
NONMATCH_FUNC BOOL Boss5Stage__CheckCanSpawn(MapObject *mapObject)
{
#ifdef NON_MATCHING
if ((mapObject->flags & 0x80) == 0)
    return TRUE;

if (gameState.difficulty != 0)
    return TRUE;

return FALSE;
#else
    // clang-format off
	ldrh r1, [r0, #4]
	mov r0, #0x80
	tst r0, r1
	bne _02175A24
	mov r0, #1
	bx lr
_02175A24:
	ldr r0, =gameState
	ldr r0, [r0, #0x18]
	cmp r0, #0
	beq _02175A30
	mov r0, #1
	bx lr
_02175A30:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// counts a fish alive and waits again before the next ones
NONMATCH_FUNC void Boss5Stage__AddEnemy(void)
{
#ifdef NON_MATCHING
Boss5Stage *work = TaskGetWork(sBoss5StageTask, Boss5Stage);
work->enemyCount++;
work->fishTimer = Boss5__GetFishDelay();
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =sBoss5StageTask
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0xe
	lsl r0, r0, #6
	ldrh r1, [r4, r0]
	add r1, r1, #1
	strh r1, [r4, r0]
	bl Boss5__GetFishDelay
	ldr r1, =0x00000382
	strh r0, [r4, r1]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// counts a fish out
NONMATCH_FUNC void Boss5Stage__RemoveEnemy(void)
{
#ifdef NON_MATCHING
if (sBoss5StageTask != NULL)
    TaskGetWork(sBoss5StageTask, Boss5Stage)->enemyCount--;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =sBoss5StageTask
	ldr r0, [r0, #0]
	cmp r0, #0
	beq _02175A78
	bl GetTaskWork_
	mov r1, #0xe
	lsl r1, r1, #6
	ldrh r2, [r0, r1]
	sub r2, r2, #1
	strh r2, [r0, r1]
_02175A78:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// which of the three phases the fight is in, by the health left
NONMATCH_FUNC u16 Boss5__GetBossPhase(Boss5Stage *stage)
{
#ifdef NON_MATCHING
s16 health = stage->health;
u16 i;

for (i = 0; i < 2; i++)
{
    if (sBoss5PhaseHealth[i] < health)
        break;
}

return i;
#else
    // clang-format off
	mov r1, #0xe3
	lsl r1, r1, #2
	ldrsh r3, [r0, r1]
	ldr r1, =sBoss5PhaseHealth
	mov r2, #0
_02175A8A:
	lsl r0, r2, #1
	ldrsh r0, [r1, r0]
	cmp r0, r3
	bge _02175A96
	mov r0, r2
	bx lr
_02175A96:
	add r0, r2, #1
	lsl r0, r0, #0x10
	lsr r2, r0, #0x10
	cmp r2, #2
	blo _02175A8A
	mov r0, r2
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// frames the whale waits after a bite
NONMATCH_FUNC u16 Boss5Stage__GetBiteRestTime(Boss5Stage *stage)
{
#ifdef NON_MATCHING
if (gameState.gameMode == GAMEMODE_MISSION && gameState.missionType == MISSION_TYPE_BOSS_REMATCH)
    return sBoss5BiteRestTimeRematch[gameState.difficulty][Boss5__GetBossPhase(stage)];

return sBoss5BiteRestTime[gameState.difficulty][Boss5__GetBossPhase(stage)];
#else
    // clang-format off
	push {r3, lr}
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	bne _02175AD0
	ldr r1, [r1, #0x70]
	cmp r1, #0xf
	bne _02175AD0
	bl Boss5__GetBossPhase
	ldr r1, =gameState
	ldr r2, [r1, #0x18]
	mov r1, #6
	mov r3, r2
	mul r3, r1
	ldr r2, =sBoss5BiteRestTimeRematch
	lsl r1, r0, #1
	add r0, r2, r3
	ldrh r0, [r1, r0]
	pop {r3, pc}
_02175AD0:
	bl Boss5__GetBossPhase
	ldr r1, =gameState
	ldr r2, [r1, #0x18]
	mov r1, #6
	mov r3, r2
	mul r3, r1
	ldr r2, =sBoss5BiteRestTime
	lsl r1, r0, #1
	add r0, r2, r3
	ldrh r0, [r1, r0]
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// frames the whale keeps its mouth open
NONMATCH_FUNC u16 Boss5Stage__GetMouthOpenTime(Boss5Stage *stage)
{
#ifdef NON_MATCHING
UNUSED(stage);

if (gameState.gameMode == GAMEMODE_MISSION && gameState.missionType == MISSION_TYPE_BOSS_REMATCH)
    return sBoss5MouthOpenTime[gameState.difficulty];

return sBoss5MouthOpenTimeRematch[gameState.difficulty];
#else
    // clang-format off
	ldr r0, =gameState
	ldr r1, [r0, #0x14]
	cmp r1, #3
	bne _02175B0C
	ldr r1, [r0, #0x70]
	cmp r1, #0xf
	bne _02175B0C
	ldr r0, [r0, #0x18]
	lsl r1, r0, #1
	ldr r0, =sBoss5MouthOpenTime
	ldrh r0, [r0, r1]
	bx lr
_02175B0C:
	ldr r0, =gameState
	ldr r0, [r0, #0x18]
	lsl r1, r0, #1
	ldr r0, =sBoss5MouthOpenTimeRematch
	ldrh r0, [r0, r1]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// frames the player has inside the whale
NONMATCH_FUNC u16 Boss5Stage__GetCountdownDuration(Boss5Stage *stage)
{
#ifdef NON_MATCHING
return sBoss5CountdownDuration[gameState.difficulty][Boss5__GetBossPhase(stage)];
#else
    // clang-format off
	push {r3, lr}
	bl Boss5__GetBossPhase
	ldr r1, =gameState
	ldr r2, [r1, #0x18]
	mov r1, #6
	mov r3, r2
	mul r3, r1
	ldr r2, =sBoss5CountdownDuration
	lsl r1, r0, #1
	add r0, r2, r3
	ldrh r0, [r1, r0]
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// how many fish can be alive, fewer as the floor gets shorter
NONMATCH_FUNC u16 Boss5Stage__GetFishLimit(Boss5Stage *stage)
{
#ifdef NON_MATCHING
return sBoss5FishLimit[gameState.difficulty][stage->sea->size];
#else
    // clang-format off
	ldr r1, =gameState
	ldr r2, [r1, #0x18]
	mov r1, #0xc
	mov r3, r2
	mul r3, r1
	mov r1, #0xde
	lsl r1, r1, #2
	ldr r0, [r0, r1]
	ldr r2, =sBoss5FishLimit
	ldr r0, [r0, r1]
	lsl r1, r0, #1
	add r0, r2, r3
	ldrh r0, [r1, r0]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// frames before more fish jump out, at random
NONMATCH_FUNC u16 Boss5__GetFishDelay(void)
{
#ifdef NON_MATCHING
const u16 *times = sBoss5FishDelay[gameState.difficulty];

return times[0] + (mtMathRand() & times[1]) * times[2];
#else
    // clang-format off
	push {r3, r4, r5, r6}
	ldr r4, =_mt_math_rand
	ldr r0, =gameState
	ldr r5, [r4, #0]
	ldr r3, =0x00196225
	ldr r2, [r0, #0x18]
	mov r6, r5
	mov r0, #6
	mul r6, r3
	ldr r3, =0x3C6EF35F
	ldr r1, =sBoss5FishDelay
	mul r0, r2
	add r2, r1, r0
	add r5, r6, r3
	ldrh r0, [r1, r0]
	ldrh r3, [r2, #4]
	lsr r1, r5, #0x10
	lsl r1, r1, #0x10
	ldrh r2, [r2, #2]
	lsr r1, r1, #0x10
	str r5, [r4]
	and r1, r2
	mul r1, r3
	add r0, r0, r1
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	pop {r3, r4, r5, r6}
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// how much of the floor is gone after the weak spot is hit, by phase
NONMATCH_FUNC u32 Boss5Stage__GetFloorDamage(Boss5Stage *stage)
{
#ifdef NON_MATCHING
return sBoss5FloorDamage[Boss5__GetBossPhase(stage)];
#else
    // clang-format off
	push {r3, lr}
	bl Boss5__GetBossPhase
	lsl r1, r0, #2
	ldr r0, =sBoss5FloorDamage
	ldr r0, [r0, r1]
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the pieces of the inside of the whale don't move
NONMATCH_FUNC void Boss5MapChunk__State_Active(Boss5Object *work)
{
#ifdef NON_MATCHING
UNUSED(work);
#else
    // clang-format off
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// draws a piece of the inside of the whale
NONMATCH_FUNC void Boss5MapChunk__Draw(void)
{
#ifdef NON_MATCHING
Boss5Stage *stage = TaskGetWork(sBoss5StageTask, Boss5Stage);
Boss5Object *work = TaskGetWorkCurrent(Boss5Object);

if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW)
    return;

if (GetSwapBuffer3DTask() == NULL || SwapBuffer3D_GetPrimaryScreen() != 0)
    return;

BossHelpers__RevertModifiedLights(&stage->lightConfigObject);
StageTask__Draw3D(&work->gameWork.objWork, &work->ani.ani.work);
BossHelpers__ApplyModifiedLights(&stage->lightConfigObject);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =sBoss5StageTask
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r5, r0
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r1, [r4, #0x20]
	mov r0, #0x20
	tst r0, r1
	bne _02175C16
	bl GetSwapBuffer3DTask
	cmp r0, #0
	beq _02175C16
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	bne _02175C16
	ldr r0, =0x000003C6
	add r0, r5, r0
	bl BossHelpers__RevertModifiedLights
	mov r1, #0xd9
	lsl r1, r1, #2
	mov r0, r4
	add r1, r4, r1
	bl StageTask__Draw3D
	ldr r0, =0x000003C6
	add r0, r5, r0
	bl BossHelpers__ApplyModifiedLights
_02175C16:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// every so often shoots a missile from a side of the screen
NONMATCH_FUNC void Boss5MissileLauncher__State_Active(Boss5Launcher *work)
{
#ifdef NON_MATCHING
if (work->empty)
    return;

if (work->timer-- != 0)
    return;

u16 flags = work->gameWork.mapObject->flags;
fx32 x    = mapCamera.camera[0].disp_pos.x;

if (flags & 0x80)
    x -= 0x20000;
else
    x += mapCamera.camera[0].scale.x * 0x100 + 0x20000;

GameObject__SpawnObject(0x124, x, work->gameWork.objWork.position.y, flags, 0, 0, 0, 0, 0);
work->timer = work->delay;
if (work->shots != 0 && --work->shots == 0)
    work->empty = TRUE;
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0x14
	mov r1, #0xd9
	mov r4, r0
	lsl r1, r1, #2
	ldr r0, [r4, r1]
	cmp r0, #0
	bne _02175CA0
	add r0, r1, #6
	ldrh r3, [r4, r0]
	mov r0, r3
	sub r2, r0, #1
	add r0, r1, #6
	strh r2, [r4, r0]
	cmp r3, #0
	bne _02175CA0
	sub r1, #0x24
	ldr r1, [r4, r1]
	ldr r0, =mapCamera
	ldrh r3, [r1, #4]
	mov r1, #0x80
	mov r2, r3
	tst r2, r1
	ldr r2, [r0, #4]
	beq _02175C58
	lsl r0, r1, #0xa
	sub r1, r2, r0
	b _02175C62
_02175C58:
	ldr r0, [r0, #0x24]
	lsl r0, r0, #8
	add r2, r2, r0
	lsl r0, r1, #0xa
	add r1, r2, r0
_02175C62:
	mov r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	str r0, [sp, #8]
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #0x49
	ldr r2, [r4, #0x48]
	lsl r0, r0, #2
	bl GameObject__SpawnObject
	mov r1, #0xda
	lsl r1, r1, #2
	ldrh r2, [r4, r1]
	add r0, r1, #2
	strh r2, [r4, r0]
	add r0, r1, #4
	ldrh r0, [r4, r0]
	cmp r0, #0
	beq _02175CA0
	add r0, r1, #4
	ldrh r0, [r4, r0]
	sub r2, r0, #1
	add r0, r1, #4
	strh r2, [r4, r0]
	ldrh r0, [r4, r0]
	cmp r0, #0
	bne _02175CA0
	mov r2, #1
	sub r0, r1, #4
	str r2, [r4, r0]
_02175CA0:
	add sp, #0x14
	pop {r3, r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// every so often shoots a missile
NONMATCH_FUNC void Boss5Battery__State_Active(Boss5Battery *work)
{
#ifdef NON_MATCHING
if (work->empty)
    return;

if (work->timer-- != 0)
    return;

fx32 x    = work->gameWork.objWork.position.x;
u16 flags = work->gameWork.mapObject->flags;

if (flags & 0x80)
    x -= 0x20000;
else
    x += 0x20000;

GameObject__SpawnObject(0x124, x, work->gameWork.objWork.position.y, flags, 0, 0, 0, 0, 0);
work->timer = work->delay;
if (work->shots != 0 && --work->shots == 0)
    work->empty = TRUE;
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0x14
	mov r1, #0x4e
	mov r4, r0
	lsl r1, r1, #4
	ldr r0, [r4, r1]
	cmp r0, #0
	bne _02175D20
	add r0, r1, #6
	ldrh r3, [r4, r0]
	mov r0, r3
	sub r2, r0, #1
	add r0, r1, #6
	strh r2, [r4, r0]
	cmp r3, #0
	bne _02175D20
	mov r1, #0xd
	lsl r1, r1, #6
	ldr r1, [r4, r1]
	ldr r0, [r4, #0x44]
	ldrh r3, [r1, #4]
	mov r1, #0x80
	mov r2, r3
	tst r2, r1
	beq _02175CE0
	lsl r1, r1, #0xa
	sub r1, r0, r1
	b _02175CE4
_02175CE0:
	lsl r1, r1, #0xa
	add r1, r0, r1
_02175CE4:
	mov r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	str r0, [sp, #8]
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #0x49
	ldr r2, [r4, #0x48]
	lsl r0, r0, #2
	bl GameObject__SpawnObject
	ldr r1, =0x000004E4
	ldrh r2, [r4, r1]
	add r0, r1, #2
	strh r2, [r4, r0]
	add r0, r1, #4
	ldrh r0, [r4, r0]
	cmp r0, #0
	beq _02175D20
	add r0, r1, #4
	ldrh r0, [r4, r0]
	sub r2, r0, #1
	add r0, r1, #4
	strh r2, [r4, r0]
	ldrh r0, [r4, r0]
	cmp r0, #0
	bne _02175D20
	mov r2, #1
	sub r0, r1, #4
	str r2, [r4, r0]
_02175D20:
	add sp, #0x14
	pop {r3, r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// lets go of the shared collision and ends the object
NONMATCH_FUNC void Boss5Missile__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss5Object *work = TaskGetWork(task, Boss5Object);

work->gameWork.collisionObject.work.diff_data = NULL;
GameObject__Destructor(task);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl GetTaskWork_
	mov r1, #0xbf
	mov r2, #0
	lsl r1, r1, #2
	str r2, [r0, r1]
	mov r0, r4
	bl GameObject__Destructor
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the missile blows up on the player
NONMATCH_FUNC void Boss5Missile__OnHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
StageTask *missile = rect1->parent;

if (rect2->parent->objType != STAGE_OBJ_TYPE_PLAYER)
    return;

missile->flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, missile->position.x, -missile->position.y, missile->position.z);
PlaySfxEx(NULL, -1, -1, -1, 0, 0x99);
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	ldr r3, [r0, #0x1c]
	ldr r0, [r1, #0x1c]
	ldrh r0, [r0, #0]
	cmp r0, #1
	bne _02175D76
	ldr r1, [r3, #0x18]
	mov r0, #8
	orr r0, r1
	str r0, [r3, #0x18]
	ldr r2, [r3, #0x48]
	ldr r1, [r3, #0x44]
	ldr r3, [r3, #0x4c]
	mov r0, #0
	neg r2, r2
	bl BossFX__CreateBomb
	mov r0, #0
	str r0, [sp]
	mov r1, #0x99
	str r1, [sp, #4]
	sub r1, #0x9a
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_02175D76:
	add sp, #8
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// drops an icicle every so often
NONMATCH_FUNC void Boss5IcicleSpawner__State_Active(Boss5IcicleSpawner *work)
{
#ifdef NON_MATCHING
if (work->timer-- != 0)
    return;

StageTask *icicle = (StageTask *)GameObject__SpawnObject(0x125, work->gameWork.objWork.position.x, work->gameWork.objWork.position.y + work->offsetY,
                                                          work->gameWork.mapObject->flags, 0, 0, 0, 0, 0);
icicle->viewOutOffsetBoundsTop = work->offsetY >> 12;
work->timer                    = work->delay;
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0x14
	ldr r3, =0x0000036A
	mov r4, r0
	ldrh r1, [r4, r3]
	sub r0, r1, #1
	strh r0, [r4, r3]
	cmp r1, #0
	bne _02175DC2
	mov r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	str r0, [sp, #8]
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	sub r2, r3, #6
	sub r3, #0x2a
	ldr r3, [r4, r3]
	ldr r5, [r4, #0x48]
	ldr r2, [r4, r2]
	ldrh r3, [r3, #4]
	ldr r0, =0x00000125
	ldr r1, [r4, #0x44]
	add r2, r5, r2
	bl GameObject__SpawnObject
	mov r1, #0xd9
	lsl r1, r1, #2
	ldr r2, [r4, r1]
	asr r2, r2, #0xc
	strh r2, [r0, #0x10]
	add r0, r1, #4
	ldrh r2, [r4, r0]
	add r0, r1, #6
	strh r2, [r4, r0]
_02175DC2:
	add sp, #0x14
	pop {r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits for the player below, shakes, and falls
NONMATCH_FUNC void Boss5HangingIcicle__State_Active(Boss5Icicle *work)
{
#ifdef NON_MATCHING
switch (work->state)
{
    case 0: {
        VecFx32 position = gPlayer->objWork.position;
        fx32 left        = work->gameWork.objWork.position.x + work->gameWork.mapObject->left * 0x1000;
        fx32 right       = left + work->gameWork.mapObject->width * 0x1000;

        if (work->gameWork.objWork.position.y < position.y && left <= position.x && position.x <= right)
            work->state = 1;
    }
    break;

    case 1: {
        u32 shake = work->gameWork.objWork.userWork;

        if ((shake & 7) == 0)
        {
            work->gameWork.objWork.userWork = shake + 0x40;
            if ((u32)work->gameWork.objWork.userWork >> 6 < 16)
            {
                work->gameWork.objWork.userWork |= 4;
                work->gameWork.objWork.userWork ^= (mtMathRand() & 3) << 4;
            }
            else
            {
                work->gameWork.objWork.moveFlag |= 0x80;
                work->gameWork.objWork.velocity.y = 0x2000;
                work->state                       = 2;
            }
        }
        else
        {
            work->gameWork.objWork.userWork = shake - 1;
            switch (((u32)work->gameWork.objWork.userWork >> 4) & 3)
            {
                case 0:
                    work->gameWork.objWork.offset.x -= 0x2000;
                    break;

                case 1:
                    work->gameWork.objWork.offset.x += 0x2000;
                    break;

                case 2:
                    work->gameWork.objWork.offset.y -= 0x2000;
                    break;

                case 3:
                    work->gameWork.objWork.offset.y += 0x2000;
                    break;
            }
        }
    }
    break;

    case 2:
        if (work->gameWork.objWork.userFlag == 0)
        {
            work->gameWork.objWork.userFlag = 1;
            PlaySfxEx(work->gameWork.sndHandle, -1, -1, -1, 0, 0xDD);
            DisableSpatialVolume();
            ProcessSpatialVoiceClip(work->gameWork.sndHandle, &work->gameWork.objWork.position);
            EnableSpatialVolume();
        }
        break;
}
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0x14
	mov r2, #0x4e
	mov r4, r0
	lsl r2, r2, #4
	ldr r0, [r4, r2]
	cmp r0, #0
	beq _02175DEC
	cmp r0, #1
	beq _02175E2C
	cmp r0, #2
	beq _02175EE0
	add sp, #0x14
	pop {r4, r5, pc}
_02175DEC:
	ldr r0, =gPlayer
	add r3, sp, #8
	ldr r5, [r0, #0]
	add r5, #0x44
	ldmia r5!, {r0, r1}
	stmia r3!, {r0, r1}
	ldr r0, [r5, #0]
	str r0, [r3]
	mov r0, #0xd
	lsl r0, r0, #6
	ldr r1, [r4, r0]
	mov r0, #6
	ldrsb r0, [r1, r0]
	ldrb r1, [r1, #8]
	ldr r3, [r4, #0x44]
	lsl r0, r0, #0xc
	add r0, r3, r0
	lsl r1, r1, #0xc
	add r5, r0, r1
	ldr r3, [r4, #0x48]
	ldr r1, [sp, #0xc]
	cmp r3, r1
	bge _02175F18
	ldr r1, [sp, #8]
	cmp r0, r1
	bgt _02175F18
	cmp r1, r5
	bgt _02175F18
	mov r0, #1
	add sp, #0x14
	str r0, [r4, r2]
	pop {r4, r5, pc}
_02175E2C:
	ldr r1, [r4, #0x28]
	mov r0, #7
	tst r0, r1
	bne _02175E86
	add r1, #0x40
	mov r0, r4
	str r1, [r4, #0x28]
	lsr r1, r1, #6
	add r0, #0x28
	cmp r1, #0x10
	bhs _02175E6E
	ldr r2, [r0, #0]
	mov r1, #4
	orr r1, r2
	str r1, [r0]
	ldr r2, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r3, [r2, #0]
	add sp, #0x14
	mov r4, r3
	mul r4, r1
	ldr r1, =0x3C6EF35F
	add r1, r4, r1
	str r1, [r2]
	lsr r1, r1, #0x10
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	lsl r1, r1, #0x1e
	ldr r2, [r0, #0]
	lsr r1, r1, #0x1a
	eor r1, r2
	str r1, [r0]
	pop {r4, r5, pc}
_02175E6E:
	ldr r1, [r4, #0x1c]
	mov r0, #0x80
	orr r1, r0
	str r1, [r4, #0x1c]
	lsl r1, r0, #6
	mov r0, r4
	add r0, #0x9c
	str r1, [r0]
	mov r0, #2
	add sp, #0x14
	str r0, [r4, r2]
	pop {r4, r5, pc}
_02175E86:
	sub r0, r1, #1
	str r0, [r4, #0x28]
	lsr r1, r0, #4
	mov r0, #3
	and r0, r1
	cmp r0, #3
	bhi _02175F18
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02175EA0:
	.hword _02175EA8 - _02175EA0 - 2
	.hword _02175EB6 - _02175EA0 - 2
	.hword _02175EC4 - _02175EA0 - 2
	.hword _02175ED2 - _02175EA0 - 2
_02175EA8:
	mov r0, #2
	ldr r1, [r4, #0x50]
	lsl r0, r0, #0xc
	sub r0, r1, r0
	add sp, #0x14
	str r0, [r4, #0x50]
	pop {r4, r5, pc}
_02175EB6:
	mov r0, #2
	ldr r1, [r4, #0x50]
	lsl r0, r0, #0xc
	add r0, r1, r0
	add sp, #0x14
	str r0, [r4, #0x50]
	pop {r4, r5, pc}
_02175EC4:
	mov r0, #2
	ldr r1, [r4, #0x54]
	lsl r0, r0, #0xc
	sub r0, r1, r0
	add sp, #0x14
	str r0, [r4, #0x54]
	pop {r4, r5, pc}
_02175ED2:
	mov r0, #2
	ldr r1, [r4, #0x54]
	lsl r0, r0, #0xc
	add r0, r1, r0
	add sp, #0x14
	str r0, [r4, #0x54]
	pop {r4, r5, pc}
_02175EE0:
	ldr r0, [r4, #0x24]
	cmp r0, #0
	bne _02175F18
	mov r0, #1
	str r0, [r4, #0x24]
	mov r0, #0
	str r0, [sp]
	mov r1, #0xdd
	mov r0, #0xcf
	str r1, [sp, #4]
	sub r1, #0xde
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	mov r0, #0xcf
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	add r4, #0x44
	mov r1, r4
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
_02175F18:
	add sp, #0x14
	pop {r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// freezes the player that enters the cold air
NONMATCH_FUNC void Boss5FreezeArea__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
UNUSED(rect2);

Player *player = (Player *)rect1->parent;

if (player->objWork.objType == STAGE_OBJ_TYPE_PLAYER && player->blinkTimer == 0)
    BossPlayerHelpers_Action_Boss5Freeze(player);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, [r0, #0x1c]
	ldrh r1, [r0, #0]
	cmp r1, #1
	bne _02175F42
	ldr r1, =0x00000682
	ldrsh r1, [r0, r1]
	cmp r1, #0
	bne _02175F42
	bl BossPlayerHelpers_Action_Boss5Freeze
_02175F42:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the water slows the player down while inside it
NONMATCH_FUNC void Boss5WaterArea__State_Active(Boss5WaterArea *work)
{
#ifdef NON_MATCHING
BOOL inside    = FALSE;
Player *player = gPlayer;

if ((player->objWork.moveFlag & 0x10) == 0)
{
    VecFx32 position = player->objWork.position;
    fx32 left        = work->gameWork.objWork.position.x + work->gameWork.mapObject->left * 0x1000;
    fx32 right       = left + work->gameWork.mapObject->width * 0x1000;
    fx32 top         = work->gameWork.objWork.position.y + work->gameWork.mapObject->top * 0x1000;
    fx32 bottom      = top + work->gameWork.mapObject->height * 0x1000;

    if (left <= position.x && position.x <= right && top <= position.y && position.y <= bottom)
        inside = TRUE;
}

if (!work->playerInside && inside)
{
    player->acceleration        = MultiplyFX(gPlayerPhysicsStats[player->characterID].acceleration, 0x999);
    player->deceleration        = MultiplyFX(gPlayerPhysicsStats[player->characterID].deceleration, 0x199);
    player->rollingDeceleration = MultiplyFX(gPlayerPhysicsStats[player->characterID].rollingDeceleration, 0x199);
}
else if (work->playerInside && !inside)
{
    player->acceleration        = gPlayerPhysicsStats[player->characterID].acceleration;
    player->deceleration        = gPlayerPhysicsStats[player->characterID].deceleration;
    player->rollingDeceleration = gPlayerPhysicsStats[player->characterID].rollingDeceleration;
}
work->playerInside = inside;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r5, r0
	ldr r0, =gPlayer
	mov r6, #0
	ldr r4, [r0, #0]
	mov r0, #0x10
	ldr r1, [r4, #0x1c]
	tst r0, r1
	bne _02175FA6
	mov r3, r4
	add r3, #0x44
	ldmia r3!, {r0, r1}
	add r2, sp, #0
	stmia r2!, {r0, r1}
	ldr r0, [r3, #0]
	mov r1, #6
	str r0, [r2]
	mov r0, #0xd
	lsl r0, r0, #6
	ldr r2, [r5, r0]
	ldr r0, [r5, #0x44]
	ldrsb r1, [r2, r1]
	mov r3, #7
	ldrsb r3, [r2, r3]
	lsl r1, r1, #0xc
	add r1, r0, r1
	ldrb r0, [r2, #8]
	ldrb r2, [r2, #9]
	lsl r3, r3, #0xc
	lsl r0, r0, #0xc
	add r7, r1, r0
	ldr r0, [r5, #0x48]
	lsl r2, r2, #0xc
	add r0, r0, r3
	add r3, r0, r2
	ldr r2, [sp]
	cmp r1, r2
	bgt _02175FA6
	cmp r2, r7
	bgt _02175FA6
	ldr r1, [sp, #4]
	cmp r0, r1
	bgt _02175FA6
	cmp r1, r3
	bgt _02175FA6
	mov r6, #1
_02175FA6:
	mov r0, #0xd9
	lsl r0, r0, #2
	ldr r0, [r5, r0]
	cmp r0, #0
	bne _0217603A
	cmp r6, #0
	beq _0217603A
	mov r0, #0x5d
	lsl r0, r0, #4
	ldrb r1, [r4, r0]
	mov r0, #0x58
	mov r3, #0
	mov r2, r1
	mul r2, r0
	ldr r0, =gPlayerPhysicsStats
	ldr r0, [r0, r2]
	ldr r2, =0x00000999
	asr r1, r0, #0x1f
	bl _ull_mul
	mov r2, #2
	mov r3, #0
	lsl r2, r2, #0xa
	add r2, r0, r2
	adc r1, r3
	lsl r0, r1, #0x14
	lsr r1, r2, #0xc
	orr r1, r0
	mov r0, #6
	lsl r0, r0, #8
	str r1, [r4, r0]
	sub r0, #0x30
	ldrb r1, [r4, r0]
	mov r0, #0x58
	mov r2, r1
	mul r2, r0
	ldr r0, =0x0210E980
	ldr r0, [r0, r2]
	ldr r2, =0x00000199
	asr r1, r0, #0x1f
	bl _ull_mul
	mov r2, #2
	mov r3, #0
	lsl r2, r2, #0xa
	add r2, r0, r2
	adc r1, r3
	lsl r0, r1, #0x14
	lsr r1, r2, #0xc
	orr r1, r0
	ldr r0, =0x00000608
	str r1, [r4, r0]
	sub r0, #0x38
	ldrb r1, [r4, r0]
	mov r0, #0x58
	mov r2, r1
	mul r2, r0
	ldr r0, =0x0210E990
	ldr r0, [r0, r2]
	ldr r2, =0x00000199
	asr r1, r0, #0x1f
	bl _ull_mul
	mov r2, #2
	mov r3, #0
	lsl r2, r2, #0xa
	add r2, r0, r2
	adc r1, r3
	lsl r0, r1, #0x14
	lsr r1, r2, #0xc
	orr r1, r0
	ldr r0, =0x00000618
	str r1, [r4, r0]
	b _02176074
_0217603A:
	cmp r0, #0
	beq _02176074
	cmp r6, #0
	bne _02176074
	mov r2, #0x5d
	lsl r2, r2, #4
	ldrb r0, [r4, r2]
	mov r1, #0x58
	mov r3, r0
	ldr r0, =gPlayerPhysicsStats
	mul r3, r1
	ldr r3, [r0, r3]
	mov r0, r2
	add r0, #0x30
	str r3, [r4, r0]
	ldrb r0, [r4, r2]
	mov r3, r0
	ldr r0, =0x0210E980
	mul r3, r1
	ldr r3, [r0, r3]
	mov r0, r2
	add r0, #0x38
	str r3, [r4, r0]
	ldrb r0, [r4, r2]
	add r2, #0x48
	mul r1, r0
	ldr r0, =0x0210E990
	ldr r0, [r0, r1]
	str r0, [r4, r2]
_02176074:
	mov r0, #0xd9
	lsl r0, r0, #2
	str r6, [r5, r0]
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// hops inside its box, higher while the player is in it
NONMATCH_FUNC void Boss5EnemyFish__State_Active(Boss5Object *work)
{
#ifdef NON_MATCHING
Player *player = gPlayer;
MapObject *mapObject = work->gameWork.mapObject;
fx32 left      = work->gameWork.originPos.x + mapObject->left * 0x1000;
fx32 top       = work->gameWork.originPos.y + mapObject->top * 0x1000;
fx32 playerX   = player->objWork.position.x;
BOOL inside    = FALSE;
fx32 right     = left + mapObject->width * 0x1000;
fx32 bottom    = top + mapObject->height * 0x1000;

if (left <= playerX && playerX <= right && top <= player->objWork.position.y && player->objWork.position.y <= bottom)
    inside = TRUE;

if ((work->gameWork.objWork.moveFlag & 1) == 0)
    return;

work->gameWork.objWork.moveFlag |= 0x10;
work->gameWork.objWork.velocity.y = -0x1000;

if (inside)
{
    switch (mtMathRandRepeat(4))
    {
        case 0:
        case 1:
        case 2:
            work->gameWork.objWork.velocity.y -= 0x1000;
            break;

        case 3:
            work->gameWork.objWork.velocity.y -= 0x3000;
            break;
    }
}
else
{
    switch (mtMathRandRepeat(4))
    {
        case 0:
        case 1:
        case 2:
            work->gameWork.objWork.velocity.y -= 0x1000;
            break;

        case 3:
            work->gameWork.objWork.velocity.y -= 0x2800;
            break;
    }
}

if (work->gameWork.objWork.position.x < left + 0x8000)
{
    work->gameWork.objWork.velocity.x = 0x1000;
}
else if (right - 0x8000 < work->gameWork.objWork.position.x)
{
    work->gameWork.objWork.velocity.x = -0x1000;
}
else
{
    switch (mtMathRandRepeat(4))
    {
        case 0:
            work->gameWork.objWork.velocity.x = -0x1000;
            break;

        case 1:
            work->gameWork.objWork.velocity.x = 0x1000;
            break;

        case 2:
        case 3:
            work->gameWork.objWork.velocity.x = 0;
            break;
    }
}
#else
    // clang-format off
	push {r4, r5, r6, r7}
	mov r6, r0
	ldr r0, =gPlayer
	mov r1, #0xd
	lsl r1, r1, #6
	ldr r2, [r0, #0]
	mov r4, r1
	ldr r0, [r6, r1]
	mov r5, #6
	ldrsb r5, [r0, r5]
	add r1, #0xc
	add r4, #8
	ldr r7, [r6, r1]
	mov r1, #7
	ldrsb r1, [r0, r1]
	ldr r4, [r6, r4]
	lsl r5, r5, #0xc
	add r4, r4, r5
	ldrb r5, [r0, #8]
	ldrb r0, [r0, #9]
	lsl r1, r1, #0xc
	add r1, r7, r1
	lsl r5, r5, #0xc
	lsl r0, r0, #0xc
	ldr r7, [r2, #0x44]
	mov r3, #0
	add r5, r4, r5
	add r0, r1, r0
	cmp r4, r7
	bgt _021760EC
	cmp r7, r5
	bgt _021760EC
	ldr r2, [r2, #0x48]
	cmp r1, r2
	bgt _021760EC
	cmp r2, r0
	bgt _021760EC
	mov r3, #1
_021760EC:
	ldr r2, [r6, #0x1c]
	mov r0, #1
	tst r0, r2
	bne _021760F6
	b _02176222
_021760F6:
	mov r0, r2
	mov r1, #0x10
	orr r0, r1
	str r0, [r6, #0x1c]
	mov r0, r6
	add r0, #0x9c
	ldr r2, =0xFFFFF000
	cmp r3, #0
	str r2, [r0]
	ldr r3, =0x00196225
	beq _0217615E
	ldr r0, =_mt_math_rand
	ldr r2, [r0, #0]
	mul r3, r2
	ldr r2, =0x3C6EF35F
	add r2, r3, r2
	str r2, [r0]
	lsr r0, r2, #0x10
	lsl r0, r0, #0x10
	lsr r2, r0, #0x10
	mov r0, #3
	and r2, r0
	cmp r2, #3
	bhi _021761B0
	add r2, r2, r2
	add r2, pc
	ldrh r2, [r2, #6]
	lsl r2, r2, #0x10
	asr r2, r2, #0x10
	add pc, r2
_02176132:
	.hword _0217613A - _02176132 - 2
	.hword _0217613A - _02176132 - 2
	.hword _0217613A - _02176132 - 2
	.hword _0217614C - _02176132 - 2
_0217613A:
	mov r0, r6
	add r0, #0x9c
	ldr r2, [r0, #0]
	lsl r0, r1, #8
	sub r1, r2, r0
	mov r0, r6
	add r0, #0x9c
	str r1, [r0]
	b _021761B0
_0217614C:
	mov r1, r6
	add r1, #0x9c
	ldr r1, [r1, #0]
	lsl r0, r0, #0xc
	sub r1, r1, r0
	mov r0, r6
	add r0, #0x9c
	str r1, [r0]
	b _021761B0
_0217615E:
	ldr r0, =_mt_math_rand
	ldr r2, [r0, #0]
	mul r3, r2
	ldr r2, =0x3C6EF35F
	add r2, r3, r2
	str r2, [r0]
	lsr r0, r2, #0x10
	lsl r0, r0, #0x10
	lsr r2, r0, #0x10
	mov r0, #3
	and r0, r2
	cmp r0, #3
	bhi _021761B0
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02176184:
	.hword _0217618C - _02176184 - 2
	.hword _0217618C - _02176184 - 2
	.hword _0217618C - _02176184 - 2
	.hword _0217619E - _02176184 - 2
_0217618C:
	mov r0, r6
	add r0, #0x9c
	ldr r2, [r0, #0]
	lsl r0, r1, #8
	sub r1, r2, r0
	mov r0, r6
	add r0, #0x9c
	str r1, [r0]
	b _021761B0
_0217619E:
	mov r0, r6
	add r0, #0x9c
	ldr r1, [r0, #0]
	mov r0, #0xa
	lsl r0, r0, #0xa
	sub r1, r1, r0
	mov r0, r6
	add r0, #0x9c
	str r1, [r0]
_021761B0:
	mov r0, #2
	lsl r0, r0, #0xe
	ldr r2, [r6, #0x44]
	add r1, r4, r0
	cmp r2, r1
	bge _021761C6
	lsr r0, r0, #3
	add r6, #0x98
	str r0, [r6]
	pop {r4, r5, r6, r7}
	bx lr
_021761C6:
	sub r1, r5, r0
	cmp r1, r2
	bge _021761D6
	ldr r0, =0xFFFFF000
	add r6, #0x98
	str r0, [r6]
	pop {r4, r5, r6, r7}
	bx lr
_021761D6:
	ldr r2, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r3, [r2, #0]
	mov r4, r3
	mul r4, r1
	ldr r1, =0x3C6EF35F
	add r1, r4, r1
	str r1, [r2]
	lsr r1, r1, #0x10
	lsl r1, r1, #0x10
	lsr r2, r1, #0x10
	mov r1, #3
	and r1, r2
	cmp r1, #3
	bhi _02176222
	add r1, r1, r1
	add r1, pc
	ldrh r1, [r1, #6]
	lsl r1, r1, #0x10
	asr r1, r1, #0x10
	add pc, r1
_02176200:
	.hword _02176208 - _02176200 - 2
	.hword _02176212 - _02176200 - 2
	.hword _0217621C - _02176200 - 2
	.hword _0217621C - _02176200 - 2
_02176208:
	ldr r0, =0xFFFFF000
	add r6, #0x98
	str r0, [r6]
	pop {r4, r5, r6, r7}
	bx lr
_02176212:
	lsr r0, r0, #3
	add r6, #0x98
	str r0, [r6]
	pop {r4, r5, r6, r7}
	bx lr
_0217621C:
	mov r0, #0
	add r6, #0x98
	str r0, [r6]
_02176222:
	pop {r4, r5, r6, r7}
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the player breaks the fish
NONMATCH_FUNC void Boss5EnemyFish__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player  = (Player *)rect1->parent;
Boss5Object *fish = (Boss5Object *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

fish->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
fish->gameWork.colliders[0].flag |= 0x800;
BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, fish->gameWork.objWork.position.x, -fish->gameWork.objWork.position.y, fish->gameWork.objWork.position.z);
Player__Action_DestroyAttackRecoil(player);
PlaySfxEx(NULL, -1, -1, -1, 0, 0x99);
#else
    // clang-format off
	push {r4, lr}
	sub sp, #8
	ldr r4, [r0, #0x1c]
	ldr r3, [r1, #0x1c]
	ldrh r0, [r4, #0]
	cmp r0, #1
	bne _02176284
	ldr r1, [r3, #0x18]
	mov r0, #8
	orr r1, r0
	str r1, [r3, #0x18]
	mov r1, #0x23
	lsl r1, r1, #4
	ldr r2, [r3, r1]
	lsl r0, r0, #8
	orr r0, r2
	str r0, [r3, r1]
	ldr r2, [r3, #0x48]
	ldr r1, [r3, #0x44]
	ldr r3, [r3, #0x4c]
	mov r0, #0
	neg r2, r2
	bl BossFX__CreateBomb
	mov r0, r4
	bl Player__Action_DestroyAttackRecoil
	mov r0, #0
	str r0, [sp]
	mov r1, #0x99
	str r1, [sp, #4]
	sub r1, #0x9a
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_02176284:
	add sp, #8
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// jumps out of the sea, lands on the floor and hops about
NONMATCH_FUNC void Boss5SeaFish__State_Active(Boss5Fish *work)
{
#ifdef NON_MATCHING
Boss5Stage *stage = TaskGetWork(sBoss5StageTask, Boss5Stage);
u32 action        = stage->boss->action;

if (action != BOSS5_ACTION_CIRCLE && action != BOSS5_ACTION_BITE)
{
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
    BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, work->gameWork.objWork.position.x, -work->gameWork.objWork.position.y, work->gameWork.objWork.position.z);
    return;
}

if (work->gameWork.objWork.position.z != 0)
    work->gameWork.objWork.flow.z = MTM_MATH_CLIP(-work->gameWork.objWork.position.z, -0x2000, 0x2000);

switch (work->state)
{
    case 0:
        if (work->gameWork.objWork.velocity.y > 0)
        {
            work->gameWork.objWork.moveFlag = work->gameWork.objWork.moveFlag & ~0x1F00 & ~0x200;
            work->gameWork.objWork.flag &= ~2;
            work->state = 1;
        }
        break;

    case 1:
        if ((work->gameWork.objWork.moveFlag & 1) == 0)
            break;

        work->gameWork.objWork.moveFlag |= 0x10;
        switch (mtMathRandRepeat(4))
        {
            case 0:
            case 1:
            case 2:
                work->gameWork.objWork.velocity.y -= 0x2000;
                break;

            case 3:
                work->gameWork.objWork.velocity.y -= 0x3000;
                break;
        }

        switch (mtMathRandRepeat(8))
        {
            case 0:
                work->gameWork.objWork.velocity.x = -0x1000;
                break;

            case 1:
                work->gameWork.objWork.velocity.x = -0x2000;
                break;

            case 2:
                work->gameWork.objWork.velocity.x = 0x1000;
                break;

            case 3:
                work->gameWork.objWork.velocity.x = 0x2000;
                break;

            case 4:
            case 5:
                work->gameWork.objWork.velocity.x = 0;
                break;

            case 6:
                if (work->gameWork.objWork.position.x < gPlayer->objWork.position.x)
                    work->gameWork.objWork.velocity.x = 0x1000;
                else
                    work->gameWork.objWork.velocity.x = -0x1000;
                break;

            case 7:
                if (work->gameWork.objWork.position.x < gPlayer->objWork.position.x)
                    work->gameWork.objWork.velocity.x = 0x2000;
                else
                    work->gameWork.objWork.velocity.x = -0x2000;
                break;
        }
        break;
}
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r4, r0
	ldr r0, =sBoss5StageTask
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0xdd
	lsl r1, r1, #2
	ldr r1, [r0, r1]
	ldr r0, =0x0000078C
	ldr r0, [r1, r0]
	cmp r0, #1
	beq _021762BE
	cmp r0, #2
	beq _021762BE
	ldr r1, [r4, #0x18]
	mov r0, #8
	orr r0, r1
	str r0, [r4, #0x18]
	ldr r2, [r4, #0x48]
	ldr r1, [r4, #0x44]
	ldr r3, [r4, #0x4c]
	mov r0, #0
	neg r2, r2
	bl BossFX__CreateBomb
	pop {r3, r4, r5, pc}
_021762BE:
	ldr r0, [r4, #0x4c]
	cmp r0, #0
	beq _021762EC
	neg r1, r0
	mov r0, r4
	add r0, #0xb8
	str r1, [r0]
	mov r0, r4
	add r0, #0xb8
	ldr r1, [r0, #0]
	ldr r0, =0xFFFFE000
	cmp r1, r0
	bge _021762DC
	mov r1, r0
	b _021762E6
_021762DC:
	mov r0, #2
	lsl r0, r0, #0xc
	cmp r1, r0
	ble _021762E6
	mov r1, r0
_021762E6:
	mov r0, r4
	add r0, #0xb8
	str r1, [r0]
_021762EC:
	mov r1, #0x4e
	lsl r1, r1, #4
	ldr r0, [r4, r1]
	cmp r0, #0
	beq _021762FC
	cmp r0, #1
	beq _02176322
	pop {r3, r4, r5, pc}
_021762FC:
	mov r0, r4
	add r0, #0x9c
	ldr r0, [r0, #0]
	cmp r0, #0
	bgt _02176308
	b _02176424
_02176308:
	ldr r2, [r4, #0x1c]
	ldr r0, =0xFFFFE0FF
	and r2, r0
	ldr r0, =0xFFFFFDFF
	and r0, r2
	str r0, [r4, #0x1c]
	ldr r2, [r4, #0x18]
	mov r0, #2
	bic r2, r0
	str r2, [r4, #0x18]
	mov r0, #1
	str r0, [r4, r1]
	pop {r3, r4, r5, pc}
_02176322:
	ldr r1, [r4, #0x1c]
	mov r0, #1
	tst r0, r1
	beq _02176424
	mov r0, #0x10
	orr r1, r0
	str r1, [r4, #0x1c]
	ldr r2, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r3, [r2, #0]
	mov r5, r3
	mul r5, r1
	ldr r1, =0x3C6EF35F
	add r1, r5, r1
	str r1, [r2]
	lsr r1, r1, #0x10
	lsl r1, r1, #0x10
	lsr r2, r1, #0x10
	mov r1, #3
	and r2, r1
	cmp r2, #3
	bhi _02176384
	add r2, r2, r2
	add r2, pc
	ldrh r2, [r2, #6]
	lsl r2, r2, #0x10
	asr r2, r2, #0x10
	add pc, r2
_0217635A:
	.hword _02176362 - _0217635A - 2
	.hword _02176362 - _0217635A - 2
	.hword _02176362 - _0217635A - 2
	.hword _02176374 - _0217635A - 2
_02176362:
	mov r1, r4
	add r1, #0x9c
	ldr r1, [r1, #0]
	lsl r0, r0, #9
	sub r1, r1, r0
	mov r0, r4
	add r0, #0x9c
	str r1, [r0]
	b _02176384
_02176374:
	mov r0, r4
	add r0, #0x9c
	ldr r2, [r0, #0]
	lsl r0, r1, #0xc
	sub r1, r2, r0
	mov r0, r4
	add r0, #0x9c
	str r1, [r0]
_02176384:
	ldr r1, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r2, [r1, #0]
	mov r3, r2
	mul r3, r0
	ldr r0, =0x3C6EF35F
	add r0, r3, r0
	str r0, [r1]
	lsr r0, r0, #0x10
	lsl r0, r0, #0x10
	lsr r1, r0, #0x10
	mov r0, #7
	and r0, r1
	cmp r0, #7
	bhi _02176424
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_021763AE:
	.hword _021763BE - _021763AE - 2
	.hword _021763C6 - _021763AE - 2
	.hword _021763CE - _021763AE - 2
	.hword _021763D8 - _021763AE - 2
	.hword _021763E2 - _021763AE - 2
	.hword _021763E2 - _021763AE - 2
	.hword _021763EA - _021763AE - 2
	.hword _02176408 - _021763AE - 2
_021763BE:
	ldr r0, =0xFFFFF000
	add r4, #0x98
	str r0, [r4]
	pop {r3, r4, r5, pc}
_021763C6:
	ldr r0, =0xFFFFE000
	add r4, #0x98
	str r0, [r4]
	pop {r3, r4, r5, pc}
_021763CE:
	mov r0, #1
	lsl r0, r0, #0xc
	add r4, #0x98
	str r0, [r4]
	pop {r3, r4, r5, pc}
_021763D8:
	mov r0, #2
	lsl r0, r0, #0xc
	add r4, #0x98
	str r0, [r4]
	pop {r3, r4, r5, pc}
_021763E2:
	mov r0, #0
	add r4, #0x98
	str r0, [r4]
	pop {r3, r4, r5, pc}
_021763EA:
	ldr r0, =gPlayer
	ldr r1, [r4, #0x44]
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x44]
	cmp r1, r0
	bge _02176400
	mov r0, #1
	lsl r0, r0, #0xc
	add r4, #0x98
	str r0, [r4]
	pop {r3, r4, r5, pc}
_02176400:
	ldr r0, =0xFFFFF000
	add r4, #0x98
	str r0, [r4]
	pop {r3, r4, r5, pc}
_02176408:
	ldr r0, =gPlayer
	ldr r1, [r4, #0x44]
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x44]
	cmp r1, r0
	bge _0217641E
	mov r0, #2
	lsl r0, r0, #0xc
	add r4, #0x98
	str r0, [r4]
	pop {r3, r4, r5, pc}
_0217641E:
	ldr r0, =0xFFFFE000
	add r4, #0x98
	str r0, [r4]
_02176424:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// counts the fish out and ends the object
NONMATCH_FUNC void Boss5SeaFish__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss5Stage__RemoveEnemy();
GameObject__Destructor(task);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl Boss5Stage__RemoveEnemy
	mov r0, r4
	bl GameObject__Destructor
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the player breaks the fish
NONMATCH_FUNC void Boss5SeaFish__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player  = (Player *)rect1->parent;
Boss5Fish *fish = (Boss5Fish *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

fish->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
fish->gameWork.colliders[0].flag |= 0x800;
BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, fish->gameWork.objWork.position.x, -fish->gameWork.objWork.position.y, fish->gameWork.objWork.position.z);
Player__Action_DestroyAttackRecoil(player);
PlaySfxEx(NULL, -1, -1, -1, 0, 0x99);
#else
    // clang-format off
	push {r4, lr}
	sub sp, #8
	ldr r4, [r0, #0x1c]
	ldr r3, [r1, #0x1c]
	ldrh r0, [r4, #0]
	cmp r0, #1
	bne _021764A8
	ldr r1, [r3, #0x18]
	mov r0, #8
	orr r1, r0
	str r1, [r3, #0x18]
	mov r1, #0x23
	lsl r1, r1, #4
	ldr r2, [r3, r1]
	lsl r0, r0, #8
	orr r0, r2
	str r0, [r3, r1]
	ldr r2, [r3, #0x48]
	ldr r1, [r3, #0x44]
	ldr r3, [r3, #0x4c]
	mov r0, #0
	neg r2, r2
	bl BossFX__CreateBomb
	mov r0, r4
	bl Player__Action_DestroyAttackRecoil
	mov r0, #0
	str r0, [sp]
	mov r1, #0x99
	str r1, [sp, #4]
	sub r1, #0x9a
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_021764A8:
	add sp, #8
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// a fish jumps out of the sea at x, with its splash
NONMATCH_FUNC void Boss5Stage__SpawnFish(fx32 x)
{
#ifdef NON_MATCHING
Boss5Stage *work = TaskGetWork(sBoss5StageTask, Boss5Stage);

StageTask *fish   = (StageTask *)GameObject__SpawnObject(0x127, x, -work->waterHeight + 0x3C000, 0, 0, 0, 0, 0, 0);
fish->position.z = 0x96000;
fish->velocity.y = -0x7000;
BossFX__CreateWhaleSplashC(BOSSFX2D_FLAG_NONE, x, -(-TaskGetWork(sBoss5StageTask, Boss5Stage)->waterHeight + 0x3C000), 0x96000);
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0x14
	mov r5, r0
	ldr r0, =sBoss5StageTask
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	str r3, [sp, #0xc]
	mov r2, #0x39
	mov r4, r0
	str r3, [sp, #0x10]
	lsl r2, r2, #4
	ldr r2, [r4, r2]
	ldr r0, =0x00000127
	neg r4, r2
	mov r2, #0xf
	lsl r2, r2, #0xe
	mov r1, r5
	add r2, r4, r2
	bl GameObject__SpawnObject
	mov r4, r0
	mov r0, #0x96
	lsl r0, r0, #0xc
	str r0, [r4, #0x4c]
	mov r0, r4
	ldr r1, =0xFFFF9000
	add r0, #0x9c
	str r1, [r0]
	ldr r0, =sBoss5StageTask
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r2, #0x39
	mov r3, r0
	lsl r2, r2, #4
	ldr r2, [r3, r2]
	mov r0, #0
	neg r3, r2
	mov r2, #0xf
	lsl r2, r2, #0xe
	add r2, r3, r2
	mov r3, #0x96
	mov r1, r5
	neg r2, r2
	lsl r3, r3, #0xc
	bl BossFX__CreateWhaleSplashC
	mov r0, r4
	add sp, #0x14
	pop {r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// lets go of the shared collision and ends the object
NONMATCH_FUNC void Boss5LifeSupport__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss5Object *work = TaskGetWork(task, Boss5Object);

work->gameWork.collisionObject.work.diff_data = NULL;
GameObject__Destructor(task);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl GetTaskWork_
	mov r1, #0xbf
	mov r2, #0
	lsl r1, r1, #2
	str r2, [r0, r1]
	mov r0, r4
	bl GameObject__Destructor
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// some organs are only there on the easy difficulty
NONMATCH_FUNC BOOL Boss5Stage__CheckCanSpawnLifeSupport(MapObject *mapObject)
{
#ifdef NON_MATCHING
if ((mapObject->flags & 0x80) == 0)
    return TRUE;

if (gameState.difficulty != 0)
    return FALSE;

return TRUE;
#else
    // clang-format off
	ldrh r1, [r0, #4]
	mov r0, #0x80
	tst r0, r1
	bne _0217654C
	mov r0, #1
	bx lr
_0217654C:
	ldr r0, =gameState
	ldr r0, [r0, #0x18]
	cmp r0, #0
	bne _02176558
	mov r0, #1
	bx lr
_02176558:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// five bombs burst out of a broken organ, on the side it grows from
NONMATCH_FUNC void Boss5LifeSupport__BurstBombs(StageTask *work)
{
#ifdef NON_MATCHING
VecFx32 position = work->position;

switch (((GameObjectTask *)work)->mapObject->flags & 3)
{
    case 0:
        position.y -= 0x8000;
        break;

    case 1:
        position.y += 0x8000;
        break;

    case 2:
        position.x -= 0x8000;
        break;

    case 3:
        position.x += 0x8000;
        break;
}

for (u16 i = 0; i < 5; i++)
{
    BossFX2D *bomb = BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, position.x, -position.y, position.z);

    u16 angle              = (u16)(i << 13);
    bomb->objWork.velocity.x = MultiplyFX(CosFX(angle), FLOAT_TO_FX32(1.0));
    bomb->objWork.velocity.y = MultiplyFX(SinFX(angle), FLOAT_TO_FX32(1.0));
}
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r2, r0
	mov r4, r2
	add r4, #0x44
	ldmia r4!, {r0, r1}
	add r3, sp, #0
	stmia r3!, {r0, r1}
	ldr r0, [r4, #0]
	str r0, [r3]
	mov r0, #0xd
	lsl r0, r0, #6
	ldr r0, [r2, r0]
	ldrh r1, [r0, #4]
	mov r0, #3
	and r0, r1
	cmp r0, #3
	bhi _021765C6
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02176590:
	.hword _02176598 - _02176590 - 2
	.hword _021765A4 - _02176590 - 2
	.hword _021765B0 - _02176590 - 2
	.hword _021765BC - _02176590 - 2
_02176598:
	mov r0, #2
	ldr r1, [sp, #4]
	lsl r0, r0, #0xe
	sub r0, r1, r0
	str r0, [sp, #4]
	b _021765C6
_021765A4:
	mov r0, #2
	ldr r1, [sp, #4]
	lsl r0, r0, #0xe
	add r0, r1, r0
	str r0, [sp, #4]
	b _021765C6
_021765B0:
	mov r0, #2
	ldr r1, [sp]
	lsl r0, r0, #0xe
	sub r0, r1, r0
	str r0, [sp]
	b _021765C6
_021765BC:
	mov r0, #2
	ldr r1, [sp]
	lsl r0, r0, #0xe
	add r0, r1, r0
	str r0, [sp]
_021765C6:
	ldr r0, [sp, #4]
	ldr r7, [sp, #8]
	mov r4, #0
	neg r5, r0
_021765CE:
	ldr r1, [sp]
	mov r0, #0
	mov r2, r5
	mov r3, r7
	bl BossFX__CreateBomb
	mov r3, r0
	lsl r0, r4, #0x1d
	lsr r0, r0, #0x10
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	asr r0, r0, #4
	lsl r2, r0, #2
	ldr r0, =FX_SinCosTable_
	add r1, r0, r2
	mov r0, #2
	ldrsh r0, [r1, r0]
	asr r1, r0, #0x1f
	lsr r6, r0, #0x14
	lsl r1, r1, #0xc
	orr r1, r6
	lsl r6, r0, #0xc
	mov r0, #2
	lsl r0, r0, #0xa
	add r6, r6, r0
	ldr r0, =0x00000000
	adc r1, r0
	lsl r0, r1, #0x14
	lsr r1, r6, #0xc
	orr r1, r0
	mov r0, r3
	add r0, #0x98
	str r1, [r0]
	ldr r0, =FX_SinCosTable_
	ldrsh r0, [r0, r2]
	asr r1, r0, #0x1f
	lsr r2, r0, #0x14
	lsl r1, r1, #0xc
	orr r1, r2
	lsl r2, r0, #0xc
	mov r0, #2
	lsl r0, r0, #0xa
	add r0, r2, r0
	ldr r2, =0x00000000
	adc r1, r2
	lsl r1, r1, #0x14
	lsr r0, r0, #0xc
	orr r0, r1
	add r3, #0x9c
	str r0, [r3]
	add r0, r4, #1
	lsl r0, r0, #0x10
	lsr r4, r0, #0x10
	cmp r4, #5
	blo _021765CE
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the player breaks an organ: inside the whale, the countdown starts over
NONMATCH_FUNC void Boss5LifeSupport__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player       = (Player *)rect1->parent;
Boss5Object *support = (Boss5Object *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

Boss5Stage *stage = TaskGetWork(sBoss5StageTask, Boss5Stage);

support->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
support->gameWork.colliders[0].flag |= 0x800;
support->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
Boss5Stage__RemoveLifeSupport(support->gameWork.mapObject->left, TRUE);
if (stage->boss->action == BOSS5_ACTION_INSIDE)
    stage->countdown = stage->countdownStart;
CreateScreenEffect(NULL);
Boss5LifeSupport__BurstBombs(&support->gameWork.objWork);
Player__Action_DestroyAttackRecoil(player);
PlaySfxEx(NULL, -1, -1, -1, 0, 0xD8);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #8
	ldr r6, [r0, #0x1c]
	ldr r5, [r1, #0x1c]
	ldrh r0, [r6, #0]
	cmp r0, #1
	bne _021766C8
	ldr r0, =sBoss5StageTask
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r1, [r5, #0x18]
	mov r0, #8
	orr r1, r0
	str r1, [r5, #0x18]
	mov r1, #0x23
	lsl r1, r1, #4
	ldr r2, [r5, r1]
	lsl r0, r0, #8
	orr r0, r2
	str r0, [r5, r1]
	ldr r1, [r5, #0x20]
	mov r0, #0x20
	orr r0, r1
	str r0, [r5, #0x20]
	mov r0, #0xd
	lsl r0, r0, #6
	ldr r1, [r5, r0]
	mov r0, #6
	ldrsb r0, [r1, r0]
	mov r1, #1
	bl Boss5Stage__RemoveLifeSupport
	mov r1, #0xdd
	lsl r1, r1, #2
	ldr r2, [r4, r1]
	ldr r0, =0x0000078C
	ldr r0, [r2, r0]
	cmp r0, #9
	bne _021766A4
	mov r0, r1
	add r0, #0x8e
	ldrh r0, [r4, r0]
	add r1, #0x90
	strh r0, [r4, r1]
_021766A4:
	mov r0, #0
	bl CreateScreenEffect
	mov r0, r5
	bl Boss5LifeSupport__BurstBombs
	mov r0, r6
	bl Player__Action_DestroyAttackRecoil
	mov r0, #0
	str r0, [sp]
	mov r1, #0xd8
	str r1, [sp, #4]
	sub r1, #0xd9
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_021766C8:
	add sp, #8
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// lets go of the shared collision and ends the object
NONMATCH_FUNC void Boss5Shutter__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss5Object *work = TaskGetWork(task, Boss5Object);

work->gameWork.collisionObject.work.diff_data = NULL;
GameObject__Destructor(task);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl GetTaskWork_
	mov r1, #0xbf
	mov r2, #0
	lsl r1, r1, #2
	str r2, [r0, r1]
	mov r0, r4
	bl GameObject__Destructor
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// stays round the frozen player, then breaks
NONMATCH_FUNC void Boss5PlayerFreezeEffect__State_Active(Boss5FreezeEffect *work)
{
#ifdef NON_MATCHING
if (work->breaking)
{
    work->ani.ani.speedMultiplier = 0x1000;
    if (work->gameWork.objWork.displayFlag & 8)
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
}
else
{
    if (gPlayer->actionState != 0x78)
    {
        PlaySfxEx(NULL, -1, -1, -1, 0, 0xDB);
        work->breaking = TRUE;
    }

    work->gameWork.objWork.position   = gPlayer->aniPlayerModel.ani.work.translation;
    work->gameWork.objWork.position.y = -work->gameWork.objWork.position.y;
}
#else
    // clang-format off
	push {r4, lr}
	sub sp, #8
	mov r4, r0
	mov r0, #0x4e
	lsl r0, r0, #4
	ldr r1, [r4, r0]
	cmp r1, #0
	beq _02176716
	mov r1, #1
	lsl r1, r1, #0xc
	sub r0, #0x64
	str r1, [r4, r0]
	ldr r1, [r4, #0x20]
	mov r0, #8
	tst r1, r0
	beq _02176758
	ldr r1, [r4, #0x18]
	add sp, #8
	orr r0, r1
	str r0, [r4, #0x18]
	pop {r4, pc}
_02176716:
	ldr r1, =gPlayer
	add r0, #0xf4
	ldr r1, [r1, #0]
	ldrsh r0, [r1, r0]
	cmp r0, #0x78
	beq _0217673C
	mov r0, #0
	str r0, [sp]
	mov r1, #0xdb
	str r1, [sp, #4]
	sub r1, #0xdc
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r0, #0x4e
	mov r1, #1
	lsl r0, r0, #4
	str r1, [r4, r0]
_0217673C:
	ldr r0, =gPlayer
	mov r2, r4
	ldr r1, [r0, #0]
	mov r0, #0x1b
	lsl r0, r0, #4
	add r3, r1, r0
	ldmia r3!, {r0, r1}
	add r2, #0x44
	stmia r2!, {r0, r1}
	ldr r0, [r3, #0]
	str r0, [r2]
	ldr r0, [r4, #0x48]
	neg r0, r0
	str r0, [r4, #0x48]
_02176758:
	add sp, #8
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the wave that carries the player back into the whale's mouth
NONMATCH_FUNC Boss5Tsunami *Boss5Tsunami__Create(void)
{
#ifdef NON_MATCHING
Task *task = CreateStageTask(Boss5Tsunami__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1A00, TASK_GROUP(4), Boss5Tsunami);

Boss5Tsunami *work = TaskGetWork(task, Boss5Tsunami);
TaskInitWork16(work);
SetTaskState(&work->objWork, Boss5Tsunami__State_Active);
work->objWork.displayFlag = 0x20;
work->objWork.moveFlag    = 0x1F00;
work->objWork.flag        = 0x12;
work->offsetY             = 0x80000;

MapSysCamera *camera = MapSys__GetCameraA();

work->waves[0]                     = &BossFX__CreateWhaleTsunami1(BOSSFX3D_FLAG_NONE, 0, 0, 0)->objWork;
work->waves[0]->position.x         = camera->disp_pos.x + 0xEE000;
work->waves[0]->position.y         = camera->disp_pos.y;
work->waves[0]->position.z         = 0;
for (s32 i = 1; i < 3; i++)
{
    work->waves[i] = &BossFX__CreateWhaleTsunami2(BOSSFX3D_FLAG_NONE, 0, 0, 0)->objWork;
}

return work;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r0, #0x1a
	lsl r0, r0, #8
	str r0, [sp]
	mov r0, #4
	str r0, [sp, #4]
	mov r0, #0x5f
	lsl r0, r0, #2
	str r0, [sp, #8]
	mov r2, #0
	ldr r0, =StageTask_Main
	ldr r1, =Boss5Tsunami__Destructor
	mov r3, r2
	bl TaskCreate_
	bl GetTaskWork_
	mov r6, r0
	mov r2, #0x5f
	mov r0, #0
	mov r1, r6
	lsl r2, r2, #2
	bl MIi_CpuClear16
	mov r0, r6
	ldr r1, =Boss5Tsunami__State_Active
	add r0, #0xf4
	str r1, [r0]
	mov r1, #0x20
	mov r0, #0x1f
	str r1, [r6, #0x20]
	lsl r0, r0, #8
	str r0, [r6, #0x1c]
	mov r0, #0x12
	str r0, [r6, #0x18]
	mov r0, #0x5a
	lsl r1, r1, #0xe
	lsl r0, r0, #2
	str r1, [r6, r0]
	bl MapSys__GetCameraA
	mov r4, r0
	mov r0, #0
	mov r1, r0
	mov r2, r0
	mov r3, r0
	bl BossFX__CreateWhaleTsunami1
	mov r1, #0x17
	lsl r1, r1, #4
	str r0, [r6, r1]
	mov r0, #0xee
	ldr r2, [r4, #4]
	lsl r0, r0, #0xc
	add r2, r2, r0
	ldr r0, [r6, r1]
	add r5, r6, #4
	str r2, [r0, #0x44]
	ldr r2, [r4, #8]
	ldr r0, [r6, r1]
	mov r4, #1
	str r2, [r0, #0x48]
	ldr r0, [r6, r1]
	mov r2, #0
	str r2, [r0, #0x4c]
	mov r7, r1
_021767E6:
	mov r0, #0
	mov r1, r0
	mov r2, r0
	mov r3, r0
	bl BossFX__CreateWhaleTsunami2
	str r0, [r5, r7]
	add r4, r4, #1
	add r5, r5, #4
	cmp r4, #3
	blt _021767E6
	mov r0, r6
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// rolls the wave to the left in three pieces, adding one at the right as the left one leaves
NONMATCH_FUNC void Boss5Tsunami__State_Active(Boss5Tsunami *work)
{
#ifdef NON_MATCHING
MapSysCamera *camera = MapSys__GetCameraA();

if (work->waves[0]->position.x + 0x108000 < camera->disp_pos.x)
{
    work->waves[0]->flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
    for (s32 i = 1; i < 3; i++)
    {
        work->waves[i - 1] = work->waves[i];
    }
    work->waves[2] = &BossFX__CreateWhaleTsunami2(BOSSFX3D_FLAG_NONE, 0, 0, 0)->objWork;
}

u32 count = RenderCore_GetDMARenderCount() & 0xFFF;
s32 frame = FX_ModS32(count, FX32_TO_WHOLE(NNS_G3dAnmObjGetNumFrame(((BossFX3D *)work->waves[0])->aniModel.ani.currentAnimObj[0]) + 0xFFF));

work->waves[0]->position.x -= 0x6000;
work->waves[0]->position.y = camera->disp_pos.y + work->offsetY;
for (s32 i = 1; i < 3; i++)
{
    work->waves[i]->position = work->waves[i - 1]->position;
    work->waves[i]->position.x += 0xE8000;
}

for (s32 i = 0; i < 3; i++)
{
    for (s32 j = 0; j < 5; j++)
    {
        NNSG3dAnmObj *anim = ((BossFX3D *)work->waves[i])->aniModel.ani.currentAnimObj[j];
        if (anim != NULL)
            anim->frame = frame * 0x1000;
    }
}

if (work->timer++ > 60 && work->offsetY > 0x1E000)
    work->offsetY -= 0x800;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	str r0, [sp]
	bl MapSys__GetCameraA
	mov r4, r0
	mov r1, #0x17
	ldr r0, [sp]
	lsl r1, r1, #4
	ldr r0, [r0, r1]
	mov r1, #0x42
	ldr r2, [r0, #0x44]
	lsl r1, r1, #0xe
	add r2, r2, r1
	ldr r1, [r4, #4]
	cmp r2, r1
	bge _02176864
	ldr r2, [r0, #0x18]
	mov r1, #8
	orr r1, r2
	str r1, [r0, #0x18]
	ldr r0, [sp]
	mov r3, #1
	add r5, r0, #4
	mov r0, #0x17
	lsl r0, r0, #4
	sub r1, r0, #4
_02176844:
	ldr r2, [r5, r0]
	add r3, r3, #1
	str r2, [r5, r1]
	add r5, r5, #4
	cmp r3, #3
	blt _02176844
	mov r0, #0
	mov r1, r0
	mov r2, r0
	mov r3, r0
	bl BossFX__CreateWhaleTsunami2
	mov r2, #0x5e
	ldr r1, [sp]
	lsl r2, r2, #2
	str r0, [r1, r2]
_02176864:
	bl RenderCore_GetDMARenderCount
	mov r2, #0x17
	ldr r1, [sp]
	lsl r2, r2, #4
	ldr r1, [r1, r2]
	add r2, #0xdc
	ldr r1, [r1, r2]
	ldr r3, =0x00000FFF
	ldr r1, [r1, #8]
	and r0, r3
	ldrh r1, [r1, #4]
	lsl r1, r1, #0xc
	add r1, r1, r3
	asr r1, r1, #0xc
	bl FX_ModS32
	lsl r2, r0, #0xc
	mov r0, #0x17
	ldr r1, [sp]
	lsl r0, r0, #4
	ldr r5, [r1, r0]
	mov r1, #6
	mov r7, #0x3a
	ldr r3, [r5, #0x44]
	lsl r1, r1, #0xc
	sub r1, r3, r1
	str r1, [r5, #0x44]
	mov r3, r0
	ldr r1, [sp]
	sub r3, #8
	ldr r4, [r4, #8]
	ldr r1, [r1, r3]
	mov r6, #1
	add r3, r4, r1
	ldr r1, [sp]
	lsl r7, r7, #0xe
	ldr r0, [r1, r0]
	str r3, [r0, #0x48]
	mov r0, r1
	add r5, r0, #4
_021768B6:
	mov r0, #0x17
	lsl r0, r0, #4
	ldr r4, [r5, r0]
	sub r0, r0, #4
	ldr r3, [r5, r0]
	add r4, #0x44
	add r3, #0x44
	ldmia r3!, {r0, r1}
	stmia r4!, {r0, r1}
	ldr r0, [r3, #0]
	add r6, r6, #1
	str r0, [r4]
	mov r0, #0x17
	lsl r0, r0, #4
	ldr r1, [r5, r0]
	add r5, r5, #4
	ldr r0, [r1, #0x44]
	add r0, r0, r7
	str r0, [r1, #0x44]
	cmp r6, #3
	blt _021768B6
	mov r4, #0x17
	lsl r4, r4, #4
	mov r5, r4
	ldr r1, [sp]
	mov r7, #0
	add r5, #0xdc
_021768EC:
	mov r0, #0
	mov r3, r0
_021768F0:
	ldr r6, [r1, r4]
	add r6, r6, r3
	ldr r6, [r6, r5]
	cmp r6, #0
	beq _021768FC
	str r2, [r6]
_021768FC:
	add r0, r0, #1
	add r3, r3, #4
	cmp r0, #5
	blt _021768F0
	add r7, r7, #1
	add r1, r1, #4
	cmp r7, #3
	blt _021768EC
	mov r0, #0x5b
	ldr r1, [sp]
	lsl r0, r0, #2
	ldr r3, [r1, r0]
	add r2, r3, #1
	str r2, [r1, r0]
	cmp r3, #0x3c
	bls _0217693A
	sub r2, r0, #4
	ldr r2, [r1, r2]
	mov r1, #0x1e
	lsl r1, r1, #0xc
	cmp r2, r1
	ble _0217693A
	ldr r1, [sp]
	sub r2, r0, #4
	ldr r2, [r1, r2]
	mov r1, #2
	lsl r1, r1, #0xa
	sub r2, r2, r1
	sub r1, r0, #4
	ldr r0, [sp]
	str r2, [r0, r1]
_0217693A:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// ends the three pieces of the wave with it
NONMATCH_FUNC void Boss5Tsunami__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss5Tsunami *work = TaskGetWork(task, Boss5Tsunami);

for (s32 i = 0; i < 3; i++)
{
    if (work->waves[i] != NULL)
        work->waves[i]->flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
}

StageTask_Destructor(task);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r4, r0
	bl GetTaskWork_
	mov r5, #0x17
	mov r2, #0
	mov r3, #8
	lsl r5, r5, #4
_02176950:
	ldr r1, [r0, r5]
	cmp r1, #0
	beq _0217695C
	ldr r6, [r1, #0x18]
	orr r6, r3
	str r6, [r1, #0x18]
_0217695C:
	add r2, r2, #1
	add r0, r0, #4
	cmp r2, #3
	blt _02176950
	mov r0, r4
	bl StageTask_Destructor
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the weak spot doesn't move
NONMATCH_FUNC void Boss5Core__State_Active(Boss5Object *work)
{
#ifdef NON_MATCHING
UNUSED(work);
#else
    // clang-format off
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// releases the model
NONMATCH_FUNC void Boss5Core__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss5Object *work = TaskGetWork(task, Boss5Object);

BossHelpers__ReleaseAnimation(&work->ani);
AnimatorMDL__Release(&work->ani.ani);
GameObject__Destructor(task);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0xd9
	lsl r0, r0, #2
	add r0, r4, r0
	bl BossHelpers__ReleaseAnimation
	mov r0, #0xd9
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorMDL__Release
	mov r0, r5
	bl GameObject__Destructor
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// draws the weak spot
NONMATCH_FUNC void Boss5Core__Draw(void)
{
#ifdef NON_MATCHING
Boss5Stage *stage = TaskGetWork(sBoss5StageTask, Boss5Stage);
Boss5Object *work = TaskGetWorkCurrent(Boss5Object);

if (GetSwapBuffer3DTask() == NULL || SwapBuffer3D_GetPrimaryScreen() != 0)
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;

BossHelpers__RevertModifiedLights(&stage->lightConfigObject);
StageTask__Draw3D(&work->gameWork.objWork, &work->ani.ani.work);
BossHelpers__ApplyModifiedLights(&stage->lightConfigObject);
work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =0x0217AFB8
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	bl GetCurrentTaskWork_
	mov r5, r0
	bl GetSwapBuffer3DTask
	cmp r0, #0
	beq _021769BA
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	beq _021769C2
_021769BA:
	ldr r1, [r5, #0x20]
	mov r0, #0x20
	orr r0, r1
	str r0, [r5, #0x20]
_021769C2:
	ldr r0, =0x000003C6
	add r0, r4, r0
	bl BossHelpers__RevertModifiedLights
	mov r1, #0xd9
	lsl r1, r1, #2
	mov r0, r5
	add r1, r5, r1
	bl StageTask__Draw3D
	ldr r0, =0x000003C6
	add r0, r4, r0
	bl BossHelpers__ApplyModifiedLights
	ldr r1, [r5, #0x20]
	mov r0, #0x20
	bic r1, r0
	str r1, [r5, #0x20]
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the player hits the weak spot: the whale loses health, loses a piece of floor and spits them out
NONMATCH_FUNC void Boss5Core__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player    = (Player *)rect1->parent;
Boss5Object *core = (Boss5Object *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

Boss5Stage *stage = TaskGetWork(sBoss5StageTask, Boss5Stage);
Boss5 *boss       = stage->boss;

BossHelpers__Player__LockControl(gPlayer);
Player__Action_AttackRecoil(player);
player->objWork.flow.x =
    (core->gameWork.objWork.position.x + rect2->rect.left * 0x1000) - (player->objWork.position.x + rect1->rect.right * 0x1000);
player->objWork.velocity.x = -0x3000;

u16 phase = Boss5__GetBossPhase(stage);
if (phase != 2)
    stage->health = sBoss5PhaseHealth[phase];
else
    stage->health = 10;
UpdateBossHealthHUD(stage->health);

u32 size = Boss5Stage__GetFloorDamage(stage);
Boss5Sea__SetSize(boss->stage->sea, size);
boss->stage->sea->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
BossFX__CreateHitA(BOSSFX3D_FLAG_NONE, player->objWork.position.x, -player->objWork.position.y, player->objWork.position.z);
PlaySfxEx(NULL, -1, -1, -1, 0, 0x8C);
Boss5__PlayHitPaletteAnim(boss);
if (boss->action != BOSS5_ACTION_EJECT)
    Boss5__Action_HurtEject(boss);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x10
	mov r7, r0
	ldr r0, [r1, #0x1c]
	ldr r4, [r7, #0x1c]
	str r0, [sp, #0xc]
	ldrh r0, [r4, #0]
	str r1, [sp, #8]
	cmp r0, #1
	bne _02176ACA
	ldr r0, =0x0217AFB8
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r6, r0
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r5, [r6, r0]
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl BossHelpers__Player__LockControl
	mov r0, r4
	bl Player__Action_AttackRecoil
	ldr r0, [sp, #0xc]
	ldr r1, [sp, #8]
	mov r2, #0
	ldrsh r1, [r1, r2]
	mov r2, #6
	ldrsh r2, [r7, r2]
	ldr r0, [r0, #0x44]
	lsl r1, r1, #0xc
	add r1, r0, r1
	ldr r0, [r4, #0x44]
	lsl r2, r2, #0xc
	add r0, r0, r2
	sub r1, r1, r0
	mov r0, r4
	add r0, #0xb0
	str r1, [r0]
	mov r0, r4
	ldr r1, =0xFFFFD000
	add r0, #0x98
	str r1, [r0]
	mov r0, r6
	bl Boss5__GetBossPhase
	cmp r0, #2
	bne _02176A58
	mov r1, #0xa
	b _02176A5E
_02176A58:
	lsl r1, r0, #1
	ldr r0, =0x0217A13C
	ldrsh r1, [r0, r1]
_02176A5E:
	mov r0, #0xe3
	lsl r0, r0, #2
	strh r1, [r6, r0]
	mov r0, #0xe3
	lsl r0, r0, #2
	ldrsh r0, [r6, r0]
	bl UpdateBossHealthHUD
	mov r0, r6
	bl Boss5Stage__GetFloorDamage
	mov r1, r0
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r2, [r5, r0]
	add r0, r0, #4
	ldr r0, [r2, r0]
	bl Boss5Sea__SetSize
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r1, [r5, r0]
	add r0, r0, #4
	ldr r2, [r1, r0]
	mov r0, #0x20
	ldr r1, [r2, #0x20]
	orr r0, r1
	str r0, [r2, #0x20]
	ldr r2, [r4, #0x48]
	ldr r1, [r4, #0x44]
	ldr r3, [r4, #0x4c]
	mov r0, #0
	neg r2, r2
	bl BossFX__CreateHitA
	mov r0, #0
	str r0, [sp]
	mov r1, #0x8c
	str r1, [sp, #4]
	sub r1, #0x8d
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r0, r5
	bl Boss5__PlayHitPaletteAnim
	ldr r0, =0x0000078C
	ldr r0, [r5, r0]
	cmp r0, #0xa
	beq _02176ACA
	mov r0, r5
	bl Boss5__Action_HurtEject
_02176ACA:
	add sp, #0x10
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// whether the fight is inside the whale
NONMATCH_FUNC BOOL Boss5Stage__IsInside(Boss5Stage *work)
{
#ifdef NON_MATCHING
switch (work->boss->action)
{
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 6:
    case 7:
    case 11:
    case 12:
        return FALSE;
}

return TRUE;
#else
    // clang-format off
	mov r1, #0xdd
	lsl r1, r1, #2
	ldr r1, [r0, r1]
	ldr r0, =0x0000078C
	ldr r0, [r1, r0]
	cmp r0, #0xc
	bhi _02176B18
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02176AFE:
	.hword _02176B1C - _02176AFE - 2
	.hword _02176B1C - _02176AFE - 2
	.hword _02176B1C - _02176AFE - 2
	.hword _02176B1C - _02176AFE - 2
	.hword _02176B1C - _02176AFE - 2
	.hword _02176B18 - _02176AFE - 2
	.hword _02176B1C - _02176AFE - 2
	.hword _02176B1C - _02176AFE - 2
	.hword _02176B18 - _02176AFE - 2
	.hword _02176B18 - _02176AFE - 2
	.hword _02176B18 - _02176AFE - 2
	.hword _02176B1C - _02176AFE - 2
	.hword _02176B1C - _02176AFE - 2
_02176B18:
	mov r0, #1
	bx lr
_02176B1C:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the screen shake moves both cameras of the arena
NONMATCH_FUNC void Boss5Stage__ShakeCameras(void)
{
#ifdef NON_MATCHING
BossArenaCamera *camera = BossArena__GetCamera(1);
BossArena__SetNextPos(camera, GetScreenShakeOffsetX(), GetScreenShakeOffsetY(), 0);

camera = BossArena__GetCamera(2);
BossArena__SetNextPos(camera, GetScreenShakeOffsetX(), GetScreenShakeOffsetY(), 0);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r0, #1
	bl BossArena__GetCamera
	mov r5, r0
	bl GetScreenShakeOffsetX
	mov r4, r0
	bl GetScreenShakeOffsetY
	mov r2, r0
	mov r0, r5
	mov r1, r4
	mov r3, #0
	bl BossArena__SetNextPos
	mov r0, #2
	bl BossArena__GetCamera
	mov r5, r0
	bl GetScreenShakeOffsetX
	mov r4, r0
	bl GetScreenShakeOffsetY
	mov r2, r0
	mov r0, r5
	mov r1, r4
	mov r3, #0
	bl BossArena__SetNextPos
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// inside the whale the lower screen's camera follows the map's
NONMATCH_FUNC void Boss5Stage__FollowMapCamera(Boss5Stage *work)
{
#ifdef NON_MATCHING
UNUSED(work);

BossArenaCamera *camera = BossArena__GetCamera(2);
MapSysCamera *mapSysCamera = MapSys__GetCameraA();
Camera3D *config        = BossArena__GetCameraConfig(camera);

u16 fov          = config->projection.fov;
fx32 tangent     = FX_Div(SinFX(fov), CosFX(fov));
fx32 amplitude   = FX_Div(0x60000, tangent);
BossArena__SetAmplitudeXZTarget(camera, amplitude);
BossArena__SetTracker1TargetPos(camera, mapSysCamera->disp_pos.x + 0x80000, -(mapSysCamera->disp_pos.y + 0x60000), 0);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r0, #2
	bl BossArena__GetCamera
	mov r5, r0
	bl MapSys__GetCameraA
	mov r4, r0
	mov r0, r5
	bl BossArena__GetCameraConfig
	ldrh r2, [r0, #0]
	ldr r1, =FX_SinCosTable_
	asr r0, r2, #4
	asr r2, r2, #4
	lsl r2, r2, #1
	add r2, r2, #1
	lsl r0, r0, #2
	lsl r2, r2, #1
	ldrsh r0, [r1, r0]
	ldrsh r1, [r1, r2]
	bl FX_Div
	mov r1, r0
	mov r0, #6
	lsl r0, r0, #0x10
	bl FX_Div
	mov r1, r0
	mov r0, r5
	bl BossArena__SetAmplitudeXZTarget
	mov r1, #2
	ldr r2, [r4, #4]
	lsl r1, r1, #0x12
	add r1, r2, r1
	mov r2, #6
	ldr r3, [r4, #8]
	lsl r2, r2, #0x10
	add r2, r3, r2
	mov r0, r5
	neg r2, r2
	mov r3, #0
	bl BossArena__SetTracker1TargetPos
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// picks the three pieces of the whale's inside to draw around the camera
NONMATCH_FUNC void Boss5Stage__PlaceInsideParts(Boss5Stage *work)
{
#ifdef NON_MATCHING
BossArenaCamera *camera    = BossArena__GetCamera(2);
Camera3D *config           = BossArena__GetCameraConfig2(camera);
MapSysCamera *mapSysCamera = MapSys__GetCameraA();

s32 offset = FX_ModS32(mapSysCamera->disp_pos.x, 0x14A000);
s32 index  = FX_DivS32(mapSysCamera->disp_pos.x >> 12, 0x14A);

for (s32 i = 0; i < 3; i++)
{
    work->insideParts[i] = &work->aniInside[sBoss5InsidePartOrder[(index + i) & 15]];
}
work->insidePosition.x = mapSysCamera->disp_pos.x - offset;
work->insidePosition.y = config->view.camPos.y;
work->insidePosition.z = 0;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x10
	str r0, [sp]
	mov r0, #2
	bl BossArena__GetCamera
	bl BossArena__GetCameraConfig2
	str r0, [sp, #0xc]
	bl MapSys__GetCameraA
	str r0, [sp, #8]
	ldr r0, [r0, #4]
	ldr r1, =0x0014A000
	bl FX_ModS32
	str r0, [sp, #4]
	ldr r0, [sp, #8]
	ldr r1, =0x0000014A
	ldr r0, [r0, #4]
	asr r0, r0, #0xc
	bl FX_DivS32
	mov r7, #0x22
	ldr r3, [sp]
	mov r1, r0
	ldr r4, =0x00000588
	mov r0, r3
	ldr r6, =0x0217A208
	mov r2, #0
	add r0, r0, r4
	lsl r7, r7, #6
_02176C04:
	add r4, r1, r2
	lsl r4, r4, #0x1c
	lsr r4, r4, #0x1a
	ldr r5, [r6, r4]
	mov r4, #0x5f
	lsl r4, r4, #2
	mul r4, r5
	add r4, r0, r4
	str r4, [r3, r7]
	add r2, r2, #1
	add r3, r3, #4
	cmp r2, #3
	blt _02176C04
	ldr r0, [sp, #8]
	ldr r2, =0x0000088C
	ldr r1, [r0, #4]
	ldr r0, [sp, #4]
	sub r1, r1, r0
	ldr r0, [sp]
	str r1, [r0, r2]
	ldr r0, [sp, #0xc]
	add r1, r2, #4
	ldr r3, [r0, #0x24]
	ldr r0, [sp]
	add r2, #8
	str r3, [r0, r1]
	mov r1, #0
	str r1, [r0, r2]
	add sp, #0x10
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// inside the whale the light turns red and back, faster than a second when time runs out
NONMATCH_FUNC void Boss5Stage__HandleWarningLight(Boss5Stage *work)
{
#ifdef NON_MATCHING
if (work->timerBlinking)
{
    if (work->timerBlinkOn)
    {
        for (s32 i = 0; i < 3; i++)
        {
            LerpColors(&work->lightConfigObject.initialLights[i].color, &work->lightConfigObject.modifiedLights[i].color, &work->lightConfigObject.initialLights[i].color, 1, 1);
        }
    }
    else
    {
        for (s32 i = 0; i < 3; i++)
        {
            GXRgb color = work->lightConfigObject.modifiedLights[i].color;
            color       = ObjDraw__TintColor(color, 31, -16, -16);
            LerpColors(&work->lightConfigObject.initialLights[i].color, &color, &work->lightConfigObject.initialLights[i].color, 1, 1);
        }
    }

    if (work->timerBlinkFrame == 0 && !work->timerBlinkOn)
    {
        if (work->countdown > 60)
        {
            work->timerWarned = FALSE;
            if (work->boss->action == BOSS5_ACTION_INSIDE)
                PlaySfxEx(NULL, -1, -1, -1, 0, 0xD9);
        }
        else if (!work->timerWarned)
        {
            work->timerWarned = TRUE;
            if (work->boss->action == BOSS5_ACTION_INSIDE)
                PlaySfxEx(NULL, -1, -1, -1, 0, 0xDC);
        }
    }

    work->timerBlinkFrame++;
    if (work->timerBlinkFrame >= 30)
    {
        work->timerBlinkFrame = 0;
        work->timerBlinkOn    = work->timerBlinkOn == FALSE;
    }
}
else
{
    for (s32 i = 0; i < 3; i++)
    {
        LerpColors(&work->lightConfigObject.initialLights[i].color, &work->lightConfigObject.modifiedLights[i].color, &work->lightConfigObject.initialLights[i].color, 1, 1);
    }
    work->timerBlinkOn    = FALSE;
    work->timerBlinkFrame = 0;
}
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x18
	mov r7, r0
	mov r0, #0xfe
	lsl r0, r0, #2
	ldr r1, [r7, r0]
	cmp r1, #0
	bne _02176C66
	b _02176D80
_02176C66:
	add r1, r0, #4
	ldr r1, [r7, r1]
	cmp r1, #0
	beq _02176CA0
	mov r1, #0
	str r1, [sp, #0x10]
	mov r1, r0
	sub r1, #0x14
	add r4, r7, r1
	sub r0, #0x2c
	add r5, r7, r0
	mov r6, r4
_02176C7E:
	mov r0, #1
	str r0, [sp]
	mov r0, r6
	mov r1, r5
	mov r2, r4
	mov r3, #1
	bl LerpColors
	ldr r0, [sp, #0x10]
	add r4, #8
	add r0, r0, #1
	add r5, #8
	add r6, #8
	str r0, [sp, #0x10]
	cmp r0, #3
	blt _02176C7E
	b _02176CE8
_02176CA0:
	sub r0, #0x14
	mov r1, #0
	add r6, r7, r0
	str r1, [sp, #8]
	mov r4, r7
	mov r5, r6
_02176CAC:
	mov r0, #0xf3
	lsl r0, r0, #2
	ldrh r0, [r4, r0]
	add r1, sp, #0x14
	strh r0, [r1]
	mov r1, #0x1f
	mov r2, r1
	mov r3, r1
	sub r2, #0x2f
	sub r3, #0x2f
	bl ObjDraw__TintColor
	add r1, sp, #0x14
	strh r0, [r1]
	mov r0, #1
	str r0, [sp]
	mov r0, r5
	add r1, sp, #0x14
	mov r2, r6
	mov r3, #1
	bl LerpColors
	ldr r0, [sp, #8]
	add r4, #8
	add r0, r0, #1
	add r6, #8
	add r5, #8
	str r0, [sp, #8]
	cmp r0, #3
	blt _02176CAC
_02176CE8:
	mov r1, #1
	lsl r1, r1, #0xa
	ldrh r0, [r7, r1]
	cmp r0, #0
	bne _02176D58
	sub r0, r1, #4
	ldr r0, [r7, r0]
	cmp r0, #0
	bne _02176D58
	add r0, r1, #4
	ldrh r0, [r7, r0]
	cmp r0, #0x3c
	bls _02176D28
	mov r2, r1
	mov r0, #0
	add r2, #8
	sub r1, #0x8c
	str r0, [r7, r2]
	ldr r2, [r7, r1]
	ldr r1, =0x0000078C
	ldr r1, [r2, r1]
	cmp r1, #9
	bne _02176D58
	str r0, [sp]
	mov r1, #0xd9
	str r1, [sp, #4]
	sub r1, #0xda
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	b _02176D58
_02176D28:
	mov r0, r1
	add r0, #8
	ldr r0, [r7, r0]
	cmp r0, #0
	bne _02176D58
	mov r0, r1
	mov r2, #1
	add r0, #8
	str r2, [r7, r0]
	sub r1, #0x8c
	ldr r1, [r7, r1]
	ldr r0, =0x0000078C
	ldr r0, [r1, r0]
	cmp r0, #9
	bne _02176D58
	mov r0, #0
	str r0, [sp]
	mov r1, #0xdc
	str r1, [sp, #4]
	sub r1, #0xdd
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_02176D58:
	mov r0, #1
	lsl r0, r0, #0xa
	ldrh r1, [r7, r0]
	add r1, r1, #1
	strh r1, [r7, r0]
	ldrh r1, [r7, r0]
	cmp r1, #0x1e
	blo _02176DBC
	mov r1, #0
	strh r1, [r7, r0]
	sub r0, r0, #4
	ldr r0, [r7, r0]
	cmp r0, #0
	bne _02176D76
	mov r1, #1
_02176D76:
	mov r0, #0xff
	lsl r0, r0, #2
	add sp, #0x18
	str r1, [r7, r0]
	pop {r3, r4, r5, r6, r7, pc}
_02176D80:
	mov r1, #0
	str r1, [sp, #0xc]
	mov r1, r0
	sub r1, #0x14
	add r4, r7, r1
	sub r0, #0x2c
	add r5, r7, r0
	mov r6, r4
_02176D90:
	mov r0, #1
	str r0, [sp]
	mov r0, r6
	mov r1, r5
	mov r2, r4
	mov r3, #1
	bl LerpColors
	ldr r0, [sp, #0xc]
	add r4, #8
	add r0, r0, #1
	add r5, #8
	add r6, #8
	str r0, [sp, #0xc]
	cmp r0, #3
	blt _02176D90
	mov r0, #0xff
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r7, r0]
	add r0, r0, #4
	strh r1, [r7, r0]
_02176DBC:
	add sp, #0x18
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// starts the red light
NONMATCH_FUNC void Boss5Stage__StartWarningLight(Boss5Stage *work)
{
#ifdef NON_MATCHING
work->timerBlinking = TRUE;
#else
    // clang-format off
	mov r1, #0xfe
	mov r2, #1
	lsl r1, r1, #2
	str r2, [r0, r1]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// ends the red light
NONMATCH_FUNC void Boss5Stage__StopWarningLight(Boss5Stage *work)
{
#ifdef NON_MATCHING
work->timerBlinking = FALSE;
#else
    // clang-format off
	mov r1, #0xfe
	mov r2, #0
	lsl r1, r1, #2
	str r2, [r0, r1]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// every frame: the cameras, the lights, the countdown and the stage's own state
NONMATCH_FUNC void Boss5Stage__State_Active(Boss5Stage *work)
{
#ifdef NON_MATCHING
Boss5Stage__ShakeCameras();
if (work->cameraActive && Boss5Stage__IsInside(work) == TRUE)
    Boss5Stage__FollowMapCamera(work);

BossHelpers__ProcessLights(&work->lightConfig);
Boss5Stage__PlaceInsideParts(work);
Boss5Stage__HandleWarningLight(work);
Boss5Stage__UpdateNumberSprites(work);
work->stageState(work);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl Boss5Stage__ShakeCameras
	mov r0, #0xe1
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _02176DFE
	mov r0, r4
	bl Boss5Stage__IsInside
	cmp r0, #1
	bne _02176DFE
	mov r0, r4
	bl Boss5Stage__FollowMapCamera
_02176DFE:
	mov r0, #0xe5
	lsl r0, r0, #2
	add r0, r4, r0
	bl BossHelpers__ProcessLights
	mov r0, r4
	bl Boss5Stage__PlaceInsideParts
	mov r0, r4
	bl Boss5Stage__HandleWarningLight
	mov r0, r4
	bl Boss5Stage__UpdateNumberSprites
	mov r1, #0xdf
	lsl r1, r1, #2
	ldr r1, [r4, r1]
	mov r0, r4
	blx r1
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// releases the models, palettes and countdown
NONMATCH_FUNC void Boss5Stage__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss5Stage *work = TaskGetWork(task, Boss5Stage);

BossHelpers__ReleaseAnimation(&work->aniSky);
AnimatorMDL__Release(&work->aniSky.ani);
BossHelpers__ReleaseAnimation(&work->aniWhaleBack);
AnimatorMDL__Release(&work->aniWhaleBack.ani);
for (s32 i = 0; i < 2; i++)
{
    BossHelpers__ReleaseAnimation(&work->aniInside[i]);
    AnimatorMDL__Release(&work->aniInside[i].ani);
}
for (s32 i = 0; i < 8; i++)
{
    ReleasePaletteAnimator(&work->aniPalette[i]);
}
Boss5__ReleaseCountdownSprites(work);
sBoss5StageTask = NULL;
GameObject__Destructor(task);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	str r0, [sp]
	bl GetTaskWork_
	mov r6, r0
	ldr r0, =0x0000040C
	add r0, r6, r0
	bl BossHelpers__ReleaseAnimation
	ldr r0, =0x0000040C
	add r0, r6, r0
	bl AnimatorMDL__Release
	ldr r0, =0x00000898
	add r0, r6, r0
	bl BossHelpers__ReleaseAnimation
	ldr r0, =0x00000898
	add r0, r6, r0
	bl AnimatorMDL__Release
	ldr r0, =0x00000588
	mov r7, #0x5f
	mov r4, #0
	add r5, r6, r0
	lsl r7, r7, #2
_02176E5C:
	mov r0, r5
	bl BossHelpers__ReleaseAnimation
	mov r0, r5
	bl AnimatorMDL__Release
	add r4, r4, #1
	add r5, r5, r7
	cmp r4, #2
	blt _02176E5C
	ldr r0, =0x00000A14
	mov r5, #0
	add r4, r6, r0
_02176E76:
	mov r0, r4
	bl ReleasePaletteAnimator
	add r5, r5, #1
	add r4, #0x20
	cmp r5, #8
	blt _02176E76
	mov r0, r6
	bl Boss5__ReleaseCountdownSprites
	ldr r0, =0x0217AFB8
	mov r1, #0
	str r1, [r0]
	ldr r0, [sp]
	bl GameObject__Destructor
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// draws the sea and sky on one screen and the back of the whale or its inside on the other
NONMATCH_FUNC void Boss5Stage__Draw(void)
{
#ifdef NON_MATCHING
Boss5Stage *work = TaskGetWorkCurrent(Boss5Stage);

if (GetSwapBuffer3DTask() != NULL && SwapBuffer3D_GetPrimaryScreen() == 0)
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;

BossHelpers__RevertModifiedLights(&work->lightConfig);
StageTask__Draw3D(&work->gameWork.objWork, &work->aniSky.ani.work);
BossHelpers__ApplyModifiedLights(&work->lightConfig);
work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

BOOL drawBack = FALSE;
if (GetSwapBuffer3DTask() != NULL && SwapBuffer3D_GetPrimaryScreen() == 0 && !Boss5Stage__IsInside(work))
    drawBack = TRUE;

BossHelpers__RevertModifiedLights(&work->lightConfig);
work->aniWhaleBack.ani.work.translation = BossArena__GetCameraConfig2(BossArena__GetCamera(2))->view.camPos;
AnimatorMDL__ProcessAnimation(&work->aniWhaleBack.ani);
if (drawBack)
    AnimatorMDL__Draw(&work->aniWhaleBack.ani);
BossHelpers__ApplyModifiedLights(&work->lightConfig);

BOOL drawInside = FALSE;
if (GetSwapBuffer3DTask() != NULL)
{
    if (SwapBuffer3D_GetPrimaryScreen() == 0 && Boss5Stage__IsInside(work) == TRUE)
        drawInside = TRUE;

    if (!drawInside)
        work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
}

BossHelpers__RevertModifiedLights(&work->lightConfigObject);
for (s32 i = 0; i < 3; i++)
{
    OBS_ACTION3D_NN_WORK *part  = work->insideParts[i];
    part->ani.work.translation.x = work->insidePosition.x + i * 0x14A000;
    part->ani.work.translation.y = work->insidePosition.y;
    part->ani.work.translation.z = work->insidePosition.z;
    StageTask__Draw3D(&work->gameWork.objWork, &part->ani.work);
}
BossHelpers__ApplyModifiedLights(&work->lightConfigObject);

if (drawInside)
    Boss5Stage__DrawSprites(work);
work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

for (s32 i = 0; i < 8; i++)
{
    AnimatePalette(&work->aniPalette[i]);
    DrawAnimatedPalette(&work->aniPalette[i]);
}
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	mov r5, #0
	bl GetSwapBuffer3DTask
	cmp r0, #0
	beq _02176ED4
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	beq _02176EC8
	mov r5, #1
_02176EC8:
	cmp r5, #0
	bne _02176ED4
	ldr r1, [r4, #0x20]
	mov r0, #0x20
	orr r0, r1
	str r0, [r4, #0x20]
_02176ED4:
	mov r0, #0xe5
	lsl r0, r0, #2
	add r0, r4, r0
	bl BossHelpers__RevertModifiedLights
	ldr r1, =0x0000040C
	mov r0, r4
	add r1, r4, r1
	bl StageTask__Draw3D
	mov r0, #0xe5
	lsl r0, r0, #2
	add r0, r4, r0
	bl BossHelpers__ApplyModifiedLights
	ldr r1, [r4, #0x20]
	mov r0, #0x20
	bic r1, r0
	str r1, [r4, #0x20]
	mov r5, #0
	bl GetSwapBuffer3DTask
	cmp r0, #0
	beq _02176F18
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	bne _02176F18
	mov r0, r4
	bl Boss5Stage__IsInside
	cmp r0, #0
	bne _02176F18
	mov r5, #1
_02176F18:
	mov r0, #0xe5
	lsl r0, r0, #2
	add r0, r4, r0
	bl BossHelpers__RevertModifiedLights
	mov r0, #2
	ldr r6, =0x00000898
	bl BossArena__GetCamera
	bl BossArena__GetCameraConfig2
	mov r3, r0
	add r3, #0x20
	add r2, r4, r6
	ldmia r3!, {r0, r1}
	add r2, #0x48
	stmia r2!, {r0, r1}
	ldr r0, [r3, #0]
	str r0, [r2]
	add r0, r4, r6
	bl AnimatorMDL__ProcessAnimation
	cmp r5, #0
	beq _02176F4E
	add r0, r4, r6
	bl AnimatorMDL__Draw
_02176F4E:
	mov r0, #0xe5
	lsl r0, r0, #2
	add r0, r4, r0
	bl BossHelpers__ApplyModifiedLights
	mov r0, #0
	str r0, [sp]
	bl GetSwapBuffer3DTask
	cmp r0, #0
	beq _02176F88
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	bne _02176F7A
	mov r0, r4
	bl Boss5Stage__IsInside
	cmp r0, #1
	bne _02176F7A
	mov r0, #1
	str r0, [sp]
_02176F7A:
	ldr r0, [sp]
	cmp r0, #0
	bne _02176F88
	ldr r1, [r4, #0x20]
	mov r0, #0x20
	orr r0, r1
	str r0, [r4, #0x20]
_02176F88:
	ldr r0, =0x000003C6
	add r0, r4, r0
	bl BossHelpers__RevertModifiedLights
	mov r7, #0
	mov r6, r4
	mov r5, r7
_02176F96:
	mov r0, #0x22
	lsl r0, r0, #6
	ldr r2, [r6, r0]
	add r0, #0x14
	ldr r3, =0x0000088C
	ldr r1, [r4, r0]
	mov r0, #0x89
	lsl r0, r0, #4
	ldr r3, [r4, r3]
	ldr r0, [r4, r0]
	add r3, r3, r5
	str r3, [r2, #0x48]
	str r0, [r2, #0x4c]
	str r1, [r2, #0x50]
	mov r0, r4
	mov r1, r2
	bl StageTask__Draw3D
	ldr r0, =0x0014A000
	add r7, r7, #1
	add r6, r6, #4
	add r5, r5, r0
	cmp r7, #3
	blt _02176F96
	ldr r0, =0x000003C6
	add r0, r4, r0
	bl BossHelpers__ApplyModifiedLights
	ldr r0, [sp]
	cmp r0, #0
	beq _02176FDA
	mov r0, r4
	bl Boss5Stage__DrawSprites
_02176FDA:
	ldr r1, [r4, #0x20]
	mov r0, #0x20
	bic r1, r0
	ldr r0, =0x00000A14
	str r1, [r4, #0x20]
	mov r5, #0
	add r4, r4, r0
_02176FE8:
	mov r0, r4
	bl AnimatePalette
	mov r0, r4
	bl DrawAnimatedPalette
	add r5, r5, #1
	add r4, #0x20
	cmp r5, #8
	blt _02176FE8
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// sets up the two cameras, the far background and the second screen
NONMATCH_FUNC void Boss5Stage__StageState_Init(Boss5Stage *work)
{
#ifdef NON_MATCHING
BossArena__SetType(4);

ProjectionDisplayConfig config;
MI_CpuClear16(&config, sizeof(config));
config.fov = 0xE38;

BossArenaCamera *camera = BossArena__GetCamera(1);
BossArena__SetCameraType(camera, 1);
Boss5__SetupMainCamera(work->boss);
BossArena__UpdateTracker1TargetPos(camera);
BossArena__ApplyAmplitudeXZTarget(camera);
BossArena__ApplyAmplitudeYTarget(camera);
BossArena__ApplyAngleTarget(camera);
BossArena__DoProcess();
BossArena__UpdateTracker1TargetPos(camera);
BossArena__UpdateTracker0TargetPos(camera);

camera = BossArena__GetCamera(2);
BossArena__SetCameraType(camera, 1);
Boss5__SetupSubCamera(work->boss);
BossArena__UpdateTracker1TargetPos(camera);
BossArena__ApplyAmplitudeXZTarget(camera);
BossArena__ApplyAmplitudeYTarget(camera);
BossArena__ApplyAngleTarget(camera);
BossArena__DoProcess();
BossArena__UpdateTracker1TargetPos(camera);
BossArena__UpdateTracker0TargetPos(camera);

reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x6004;

BossArena__SetBackgroundType(2);
BossArenaUnknown4A8 *background = BossArena__GetField4A8();
background->background      = work->assets.background;
background->backgroundID    = 1;
background->screenBaseA     = 0;
background->screenBaseBlock = 0;

LoadCompressedPixels(GetBackgroundPixels(work->assets.background), PIXEL_MODE_SPRITE, (u8 *)VRAMSystem__VRAM_BG[0] + 0x4000);
LoadCompressedPalette(GetBackgroundPalette(work->assets.background), PALETTE_MODE_SPRITE, (size_t)VRAMSystem__VRAM_PALETTE_BG[0]);
BossArena__SetBoundsX(0, -256);
GX_SetVisiblePlane(GX_GetVisiblePlane() | GX_PLANEMASK_BG1);
CreateSwapBuffer3D();
UpdateBossHealthHUD(work->health);
SetHUDActiveScreen(0);
work->stageState = Boss5Stage__StageState_WaitTitleCard;
BossHelpers__InitBoss5Blending(0);
work->cameraActive = TRUE;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #0x20
	mov r4, r0
	mov r6, #0xd9
	mov r0, #4
	lsl r6, r6, #2
	bl BossArena__SetType
	mov r0, #0
	add r1, sp, #0
	mov r2, #0x20
	bl MIi_CpuClear16
	ldr r1, =0x00000E38
	add r0, sp, #0
	strh r1, [r0]
	mov r0, #1
	lsl r0, r0, #0xc
	str r0, [sp, #4]
	ldr r0, =0x00001555
	str r0, [sp, #0xc]
	mov r0, #1
	bl BossArena__GetCamera
	mov r1, #1
	mov r5, r0
	bl BossArena__SetCameraType
	mov r0, r6
	add r0, #0x10
	ldr r0, [r4, r0]
	bl Boss5__SetupMainCamera
	mov r0, r5
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r5
	bl BossArena__ApplyAmplitudeXZTarget
	mov r0, r5
	bl BossArena__ApplyAmplitudeYTarget
	mov r0, r5
	bl BossArena__ApplyAngleTarget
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
	mov r0, r6
	add r0, #0x10
	ldr r0, [r4, r0]
	bl Boss5__SetupSubCamera
	mov r0, r5
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r5
	bl BossArena__ApplyAmplitudeXZTarget
	mov r0, r5
	bl BossArena__ApplyAmplitudeYTarget
	mov r0, r5
	bl BossArena__ApplyAngleTarget
	bl BossArena__DoProcess
	mov r0, r5
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r5
	bl BossArena__UpdateTracker0TargetPos
	ldr r2, =0x0400000A
	mov r0, #0x43
	ldrh r1, [r2, #0]
	and r1, r0
	ldr r0, =0x00006004
	orr r0, r1
	strh r0, [r2]
	mov r0, #2
	bl BossArena__SetBackgroundType
	bl BossArena__GetField4A8
	mov r1, r6
	ldr r2, [r4, r1]
	str r2, [r0, #4]
	mov r2, #1
	strb r2, [r0, #0x14]
	mov r2, #0
	strh r2, [r0, #0x2c]
	strh r2, [r0, #0x2e]
	ldr r0, [r4, r1]
	bl GetBackgroundPixels
	ldr r2, =VRAMSystem__VRAM_BG
	mov r1, #0
	ldr r3, [r2, #0]
	mov r2, #1
	lsl r2, r2, #0xe
	add r2, r3, r2
	bl LoadCompressedPixels
	ldr r0, [r4, r6]
	bl GetBackgroundPalette
	ldr r2, =VRAMSystem__VRAM_PALETTE_BG
	mov r1, #0
	ldr r2, [r2, #0]
	bl LoadCompressedPalette
	mov r1, #0xff
	mov r0, #0
	mvn r1, r1
	bl BossArena__SetBoundsX
	mov r0, #1
	lsl r0, r0, #0x1a
	mov r1, #0x1f
	ldr r2, [r0, #0]
	lsl r1, r1, #8
	and r1, r2
	lsr r3, r1, #8
	ldr r2, [r0, #0]
	ldr r1, =0xFFFFE0FF
	and r2, r1
	mov r1, #2
	orr r1, r3
	lsl r1, r1, #8
	orr r1, r2
	str r1, [r0]
	bl CreateSwapBuffer3D
	mov r0, r6
	add r0, #0x28
	ldrsh r0, [r4, r0]
	bl UpdateBossHealthHUD
	mov r0, #0
	bl SetHUDActiveScreen
	mov r0, r6
	ldr r1, =Boss5Stage__StageState_WaitTitleCard
	add r0, #0x18
	str r1, [r4, r0]
	mov r0, #0
	bl BossHelpers__InitBoss5Blending
	mov r0, r6
	mov r1, #1
	add r0, #0x20
	str r1, [r4, r0]
	add sp, #0x20
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits for the title card
NONMATCH_FUNC void Boss5Stage__StageState_WaitTitleCard(Boss5Stage *work)
{
#ifdef NON_MATCHING
if (TitleCard__GetProgress() == 5)
{
    work->titleCardDone = TRUE;
    work->stageState    = Boss5Stage__StageState_Fight;
}
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl TitleCard__GetProgress
	cmp r0, #5
	bne _021771A2
	mov r0, #0xe2
	mov r1, #1
	lsl r0, r0, #2
	str r1, [r4, r0]
	ldr r1, =Boss5Stage__StageState_Fight
	sub r0, #0xc
	str r1, [r4, r0]
_021771A2:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// while the whale is outside, makes fish jump out of the sea near the player
NONMATCH_FUNC void Boss5Stage__StageState_Fight(Boss5Stage *work)
{
#ifdef NON_MATCHING
Boss5 *boss   = work->boss;
Boss5Sea *sea = work->sea;
u32 action    = boss->action;

if (action != BOSS5_ACTION_CIRCLE && action != BOSS5_ACTION_BITE)
{
    work->fishTimer = -1;
    return;
}

u16 count = Boss5Stage__GetFishLimit(work);
if (work->enemyCount >= count)
    return;

if (work->fishTimer < 0)
    return;

if (work->fishTimer-- != 0)
    return;

u16 previous = 0xFFFF;
while (work->enemyCount < count)
{
    fx32 fullWidth = Boss5Sea__GetWidth(0);
    fx32 left      = sea->gameWork.objWork.position.x - (fullWidth >> 1);
    fx32 min   = left + 0x10000;
    fx32 width = Boss5Sea__GetWidth(sea->size);
    fx32 max   = min + width - 0x10000;

    u16 place = mtMathRandRepeat(8);
    if (previous == place)
        place = (place + 1) & 7;
    previous = place;

    fx32 x = gPlayer->objWork.position.x + place * 0xA000 - 0x28000;
    if (x < min)
        x = min;
    else if (x > max)
        x = max;

    Boss5Stage__SpawnFish(x);

    if (!(gameState.gameMode == GAMEMODE_MISSION && gameState.missionType == MISSION_TYPE_BOSS_REMATCH))
        break;
}

PlaySfxEx(NULL, -1, -1, -1, 0, 0xD7);
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r6, r0
	mov r0, #0xde
	lsl r0, r0, #2
	sub r1, r0, #4
	ldr r2, [r6, r1]
	ldr r1, =0x0000078C
	ldr r4, [r6, r0]
	ldr r1, [r2, r1]
	cmp r1, #1
	beq _021771D0
	cmp r1, #2
	beq _021771D0
	mov r1, #0
	mvn r1, r1
	add r0, #0xa
	add sp, #0xc
	strh r1, [r6, r0]
	pop {r4, r5, r6, r7, pc}
_021771D0:
	mov r0, r6
	bl Boss5Stage__GetFishLimit
	str r0, [sp, #8]
	mov r0, #0xe
	lsl r0, r0, #6
	ldrh r2, [r6, r0]
	ldr r1, [sp, #8]
	cmp r2, r1
	bhs _021772AA
	add r1, r0, #2
	ldrsh r1, [r6, r1]
	cmp r1, #0
	blt _021772AA
	add r2, r0, #2
	ldrsh r2, [r6, r2]
	sub r3, r2, #1
	add r2, r0, #2
	strh r3, [r6, r2]
	cmp r1, #0
	bne _021772AA
	ldrh r1, [r6, r0]
	ldr r0, [sp, #8]
	ldr r7, =0x0000FFFF
	cmp r1, r0
	bhs _02177298
_02177204:
	mov r0, #0
	bl Boss5Sea__GetWidth
	ldr r1, [r4, #0x44]
	asr r0, r0, #1
	sub r1, r1, r0
	mov r0, #1
	lsl r0, r0, #0x10
	add r5, r1, r0
	mov r0, #0xde
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	bl Boss5Sea__GetWidth
	add r1, r5, r0
	mov r0, #1
	lsl r0, r0, #0x10
	sub r2, r1, r0
	ldr r0, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r0, [r0, #0]
	mul r1, r0
	ldr r0, =0x3C6EF35F
	add r1, r1, r0
	ldr r0, =_mt_math_rand
	str r1, [r0]
	lsr r0, r1, #0x10
	lsl r0, r0, #0x10
	lsr r1, r0, #0x10
	mov r0, #7
	and r0, r1
	lsl r0, r0, #0x10
	lsr r1, r0, #0x10
	cmp r7, r1
	bne _02177254
	add r1, r1, #1
	mov r0, #7
	and r0, r1
	lsl r0, r0, #0x10
	lsr r1, r0, #0x10
_02177254:
	ldr r0, =gPlayer
	mov r7, r1
	ldr r0, [r0, #0]
	ldr r3, [r0, #0x44]
	mov r0, #0xa
	lsl r0, r0, #0xe
	sub r0, r3, r0
	mov r3, #0xa
	lsl r3, r3, #0xc
	mul r3, r1
	add r0, r0, r3
	cmp r0, r5
	blt _02177276
	cmp r0, r2
	bgt _02177274
	mov r2, r0
_02177274:
	mov r5, r2
_02177276:
	mov r0, r5
	bl Boss5Stage__SpawnFish
	ldr r0, =gameState
	ldr r0, [r0, #0x14]
	cmp r0, #3
	bne _02177298
	ldr r0, =gameState
	ldr r0, [r0, #0x70]
	cmp r0, #0xf
	bne _02177298
	mov r0, #0xe
	lsl r0, r0, #6
	ldrh r1, [r6, r0]
	ldr r0, [sp, #8]
	cmp r1, r0
	blo _02177204
_02177298:
	mov r0, #0
	str r0, [sp]
	mov r1, #0xd7
	str r1, [sp, #4]
	sub r1, #0xd8
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_021772AA:
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the width of the floor, by how much of it the whale has bitten off
NONMATCH_FUNC fx32 Boss5Sea__GetWidth(u32 size)
{
#ifdef NON_MATCHING
return sBoss5SeaWidth[size];
#else
    // clang-format off
	lsl r1, r0, #2
	ldr r0, =0x0217A1F0
	ldr r0, [r0, r1]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// draws in the map's right edge to the end of the floor that is left
NONMATCH_FUNC void Boss5Sea__State_Active(Boss5Sea *work)
{
#ifdef NON_MATCHING
if (!Boss5Stage__IsInside(work->stage))
{
    s32 fullWidth = Boss5Sea__GetWidth(0) >> 12;

    if (fullWidth < stageCollision.right - stageCollision.left)
    {
        stageCollision.right = stageCollision.left + fullWidth;
    }
    else
    {
        s32 width = Boss5Sea__GetWidth(work->size) >> 12;

        for (s32 i = 0; i < 3; i++)
        {
            if (width < stageCollision.right - stageCollision.left)
                stageCollision.right--;
            else if (width > stageCollision.right - stageCollision.left)
                stageCollision.right++;
        }
    }
}
else
{
    stageCollision.right = stageCollision.blockWidth * 64;
}
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	bl Boss5Stage__IsInside
	cmp r0, #0
	bne _02177360
	mov r0, #0
	bl Boss5Sea__GetWidth
	asr r3, r0, #0xc
	ldr r0, =stageCollision
	ldr r2, [r0, #0x1c]
	ldr r1, [r0, #0x24]
	sub r1, r1, r2
	cmp r3, r1
	bge _02177304
	add r1, r2, r3
	str r1, [r0, #0x24]
	pop {r4, pc}
_02177304:
	mov r0, #0xde
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	bl Boss5Sea__GetWidth
	ldr r1, =stageCollision
	asr r0, r0, #0xc
	ldr r3, [r1, #0x24]
	ldr r2, [r1, #0x1c]
	sub r2, r3, r2
	cmp r0, r2
	bge _02177322
	sub r2, r3, #1
	str r2, [r1, #0x24]
	b _0217732A
_02177322:
	cmp r0, r2
	ble _0217732A
	add r2, r3, #1
	str r2, [r1, #0x24]
_0217732A:
	ldr r1, =stageCollision
	ldr r3, [r1, #0x24]
	ldr r2, [r1, #0x1c]
	sub r2, r3, r2
	cmp r0, r2
	bge _0217733C
	sub r2, r3, #1
	str r2, [r1, #0x24]
	b _02177344
_0217733C:
	cmp r0, r2
	ble _02177344
	add r2, r3, #1
	str r2, [r1, #0x24]
_02177344:
	ldr r1, =stageCollision
	ldr r3, [r1, #0x24]
	ldr r2, [r1, #0x1c]
	sub r2, r3, r2
	cmp r0, r2
	bge _02177356
	sub r0, r3, #1
	str r0, [r1, #0x24]
	pop {r4, pc}
_02177356:
	cmp r0, r2
	ble _02177368
	add r0, r3, #1
	str r0, [r1, #0x24]
	pop {r4, pc}
_02177360:
	ldr r0, =stageCollision
	ldrh r1, [r0, #0x18]
	lsl r1, r1, #6
	str r1, [r0, #0x24]
_02177368:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// releases the floor's model
NONMATCH_FUNC void Boss5Sea__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss5Sea *work = TaskGetWork(task, Boss5Sea);

BossHelpers__ReleaseAnimation(&work->aniFloor);
AnimatorMDL__Release(&work->aniFloor.ani);
work->gameWork.collisionObject.work.diff_data = NULL;
GameObject__Destructor(task);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0xdf
	lsl r0, r0, #2
	add r0, r4, r0
	bl BossHelpers__ReleaseAnimation
	mov r0, #0xdf
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorMDL__Release
	mov r0, #0xbf
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r4, r0]
	mov r0, r5
	bl GameObject__Destructor
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// draws the floor, on the screen that isn't the whale's inside
NONMATCH_FUNC void Boss5Sea__Draw(void)
{
#ifdef NON_MATCHING
Boss5Sea *work = TaskGetWorkCurrent(Boss5Sea);

if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW)
    return;

if (GetSwapBuffer3DTask() == NULL || SwapBuffer3D_GetPrimaryScreen() == 0)
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;

BossHelpers__RevertModifiedLights(&work->stage->lightConfig);
StageTask__Draw3D(&work->gameWork.objWork, &work->aniFloor.ani.work);
BossHelpers__ApplyModifiedLights(&work->stage->lightConfig);
work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r1, [r4, #0x20]
	mov r0, #0x20
	tst r0, r1
	bne _021773F8
	bl GetSwapBuffer3DTask
	cmp r0, #0
	beq _021773C0
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	bne _021773C8
_021773C0:
	ldr r1, [r4, #0x20]
	mov r0, #0x20
	orr r0, r1
	str r0, [r4, #0x20]
_021773C8:
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r0, #0x20
	add r0, r1, r0
	bl BossHelpers__RevertModifiedLights
	mov r1, #0xdf
	lsl r1, r1, #2
	mov r0, r4
	add r1, r4, r1
	bl StageTask__Draw3D
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r0, #0x20
	add r0, r1, r0
	bl BossHelpers__ApplyModifiedLights
	ldr r1, [r4, #0x20]
	mov r0, #0x20
	bic r1, r0
	str r1, [r4, #0x20]
_021773F8:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// swaps the floor's model for a shorter one; with nothing left it isn't drawn
NONMATCH_FUNC void Boss5Sea__SetSize(Boss5Sea *work, u32 size)
{
#ifdef NON_MATCHING
if (work->size == size)
    return;

work->size = size;
if (size == 5)
{
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
}
else
{
    OBS_ACTION3D_NN_WORK *ani = &work->aniFloor;

    BossHelpers__ReleaseAnimation(ani);
    AnimatorMDL__Release(&ani->ani);
    ObjAction3dNNModelLoad(&work->gameWork.objWork, ani, sBoss5EmptyPath, size + 1, &gBossAssetFileList[2], NULL);
    work->gameWork.objWork.obj_3d = NULL;
    ani->ani.work.scale.x         = 0x34CC;
    ani->ani.work.scale.y         = 0x34CC;
    ani->ani.work.scale.z         = 0x34CC;
    work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
}
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #8
	mov r5, r0
	mov r0, #0xde
	lsl r0, r0, #2
	mov r4, r1
	ldr r1, [r5, r0]
	cmp r1, r4
	beq _0217745C
	str r4, [r5, r0]
	cmp r4, #5
	bne _02177420
	ldr r1, [r5, #0x20]
	mov r0, #0x20
	orr r0, r1
	add sp, #8
	str r0, [r5, #0x20]
	pop {r4, r5, r6, pc}
_02177420:
	add r0, r0, #4
	add r6, r5, r0
	mov r0, r6
	bl BossHelpers__ReleaseAnimation
	mov r0, r6
	bl AnimatorMDL__Release
	ldr r0, =gBossAssetFileList+0x00000010
	ldr r2, =0x0217AEF4
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, r5
	mov r1, r6
	add r3, r4, #1
	bl ObjAction3dNNModelLoad
	mov r0, #0x4b
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r5, r0]
	ldr r0, =0x000034CC
	str r0, [r6, #0x18]
	str r0, [r6, #0x1c]
	str r0, [r6, #0x20]
	ldr r1, [r5, #0x20]
	mov r0, #0x20
	bic r1, r0
	str r1, [r5, #0x20]
_0217745C:
	add sp, #8
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the x of the middle of the floor that is left
NONMATCH_FUNC fx32 Boss5__GetSeaLevel(Boss5Sea *work)
{
#ifdef NON_MATCHING
fx32 fullWidth = Boss5Sea__GetWidth(0);
fx32 width     = Boss5Sea__GetWidth(work->size);

return work->gameWork.objWork.position.x - (fullWidth >> 1) + (width >> 1);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	mov r0, #0
	bl Boss5Sea__GetWidth
	mov r4, r0
	mov r0, #0xde
	lsl r0, r0, #2
	ldr r0, [r5, r0]
	bl Boss5Sea__GetWidth
	ldr r2, [r5, #0x44]
	asr r1, r4, #1
	sub r1, r2, r1
	asr r0, r0, #1
	add r0, r1, r0
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the frame of the whale's animation
NONMATCH_FUNC fx32 Boss5__GetFrame(Boss5 *work)
{
#ifdef NON_MATCHING
return work->aniBody.ani.currentAnimObj[B3D_ANIM_JOINT_ANIM]->frame;
#else
    // clang-format off
	ldr r1, =0x00000A84
	ldr r0, [r0, r1]
	ldr r0, [r0, #0]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// changes the whale's animation
NONMATCH_FUNC void Boss5__SetAnimation(Boss5 *work, u32 animID, BOOL loop)
{
#ifdef NON_MATCHING
if (loop)
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
else
    work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;

BossHelpers__SetAnimation(&work->aniBody.ani, B3D_ANIM_JOINT_ANIM, work->aniBody.resources[B3D_RESOURCE_JOINT_ANIM], animID, NULL, FALSE);
work->aniBody.ani.speedMultiplier = 0x1000;
work->animID                      = animID;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #8
	mov r5, r0
	mov r4, r1
	cmp r2, #0
	ldr r1, [r5, #0x20]
	beq _021774B2
	mov r0, #4
	orr r0, r1
	str r0, [r5, #0x20]
	b _021774B8
_021774B2:
	mov r0, #4
	bic r1, r0
	str r1, [r5, #0x20]
_021774B8:
	mov r1, #0
	str r1, [sp]
	mov r0, #0x9a
	lsl r0, r0, #4
	ldr r2, =0x00000AE8
	str r1, [sp, #4]
	ldr r2, [r5, r2]
	add r0, r5, r0
	mov r3, r4
	bl BossHelpers__SetAnimation
	mov r1, #1
	ldr r0, =0x00000AB8
	lsl r1, r1, #0xc
	str r1, [r5, r0]
	add r0, #0x64
	str r4, [r5, r0]
	add sp, #8
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the animation reached its end
NONMATCH_FUNC BOOL Boss5__IsAnimFinished(Boss5 *work)
{
#ifdef NON_MATCHING
return work->aniBody.ani.animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED;
#else
    // clang-format off
	ldr r1, =0x00000AAC
	ldrh r1, [r0, r1]
	mov r0, #2
	lsl r0, r0, #0xe
	and r0, r1
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the whale flashes when the weak spot is hit
NONMATCH_FUNC void Boss5__PlayHitPaletteAnim(Boss5 *work)
{
#ifdef NON_MATCHING
BossHelpers__SetPaletteAnimations(work->aniPalette, 13, 1, TRUE);
work->paletteFlashTimer = 120;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r0, #2
	lsl r0, r0, #0xa
	mov r2, #1
	add r0, r4, r0
	mov r1, #0xd
	mov r3, r2
	bl BossHelpers__SetPaletteAnimations
	ldr r0, =0x000007FC
	mov r1, #0x78
	strh r1, [r4, r0]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// ends the flash
NONMATCH_FUNC void Boss5__HandleHitPaletteAnim(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->paletteFlashTimer != 0 && --work->paletteFlashTimer == 0)
    BossHelpers__SetPaletteAnimations(work->aniPalette, 13, 0, FALSE);
#else
    // clang-format off
	push {r3, lr}
	ldr r1, =0x000007FC
	ldrh r2, [r0, r1]
	cmp r2, #0
	beq _0217753A
	sub r2, r2, #1
	strh r2, [r0, r1]
	ldrh r2, [r0, r1]
	cmp r2, #0
	bne _0217753A
	add r1, r1, #4
	mov r2, #0
	add r0, r0, r1
	mov r1, #0xd
	mov r3, r2
	bl BossHelpers__SetPaletteAnimations
_0217753A:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// turns one of the three boxes off
NONMATCH_FUNC void Boss5__DisableCollider(s32 id, Boss5 *work)
{
#ifdef NON_MATCHING
work->gameWork.colliders[id].flag &= ~4;
#else
    // clang-format off
	mov r2, #0x23
	lsl r2, r2, #4
	add r3, r1, r2
	lsl r2, r0, #6
	ldr r1, [r3, r2]
	mov r0, #4
	bic r1, r0
	str r1, [r3, r2]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// turns one of the three boxes on
NONMATCH_FUNC void Boss5__EnableCollider(s32 id, Boss5 *work)
{
#ifdef NON_MATCHING
work->gameWork.colliders[id].flag |= 4;
#else
    // clang-format off
	mov r2, #0x23
	lsl r2, r2, #4
	add r3, r1, r2
	lsl r2, r0, #6
	ldr r1, [r3, r2]
	mov r0, #4
	orr r0, r1
	str r0, [r3, r2]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// every frame: the whale's state, the flash and the roar
NONMATCH_FUNC void Boss5__State_Active(Boss5 *work)
{
#ifdef NON_MATCHING
work->bossState(work);
Boss5__HandleHitPaletteAnim(work);
Boss5__HandleRoar(work);
#else
    // clang-format off
	push {r4, lr}
	ldr r1, =0x00000784
	mov r4, r0
	ldr r1, [r4, r1]
	blx r1
	mov r0, r4
	bl Boss5__HandleHitPaletteAnim
	mov r0, r4
	bl Boss5__HandleRoar
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// releases the model, palettes and sounds
NONMATCH_FUNC void Boss5__Destructor(Task *task)
{
#ifdef NON_MATCHING
Boss5 *work = TaskGetWork(task, Boss5);

BossHelpers__ReleaseAnimation(&work->aniBody);
AnimatorMDL__Release(&work->aniBody.ani);
for (s32 i = 0; i < 13; i++)
{
    ReleasePaletteAnimator(&work->aniPalette[i]);
}
FreeSndHandle(work->sndHandles[0]);
FreeSndHandle(work->sndHandles[1]);
GameObject__Destructor(task);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	bl GetTaskWork_
	mov r6, r0
	mov r0, #0x9a
	lsl r0, r0, #4
	add r0, r6, r0
	bl BossHelpers__ReleaseAnimation
	mov r0, #0x9a
	lsl r0, r0, #4
	add r0, r6, r0
	bl AnimatorMDL__Release
	mov r0, #2
	lsl r0, r0, #0xa
	mov r4, #0
	add r5, r6, r0
_021775AA:
	mov r0, r5
	bl ReleasePaletteAnimator
	add r4, r4, #1
	add r5, #0x20
	cmp r4, #0xd
	blt _021775AA
	mov r0, #0xb2
	lsl r0, r0, #4
	ldr r0, [r6, r0]
	bl FreeSndHandle
	ldr r0, =0x00000B24
	ldr r0, [r6, r0]
	bl FreeSndHandle
	mov r0, r7
	bl GameObject__Destructor
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// draws the whale and reads back where its mouth and middle joints are
NONMATCH_FUNC void Boss5__Draw(void)
{
#ifdef NON_MATCHING
Boss5 *work = TaskGetWorkCurrent(Boss5);

for (s32 i = 0; i < 13; i++)
{
    AnimatePalette(&work->aniPalette[i]);
    DrawAnimatedPalette(&work->aniPalette[i]);
}

if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW)
    return;

if (GetSwapBuffer3DTask() == NULL || SwapBuffer3D_GetPrimaryScreen() == 0)
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;

StageTask__Draw3D(&work->gameWork.objWork, &work->aniBody.ani.work);
if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW) == 0)
{
    BossHelpers__Model__SetMatrixMode(30, &work->mtxMouth);
    BossHelpers__Model__SetMatrixMode(29, &work->mtxCenter);
}
work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	bl GetCurrentTaskWork_
	mov r6, r0
	mov r0, #2
	lsl r0, r0, #0xa
	mov r4, #0
	add r5, r6, r0
_021775E8:
	mov r0, r5
	bl AnimatePalette
	mov r0, r5
	bl DrawAnimatedPalette
	add r4, r4, #1
	add r5, #0x20
	cmp r4, #0xd
	blt _021775E8
	ldr r1, [r6, #0x20]
	mov r0, #0x20
	tst r0, r1
	bne _02177650
	bl GetSwapBuffer3DTask
	cmp r0, #0
	beq _02177614
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	bne _0217761C
_02177614:
	ldr r1, [r6, #0x20]
	mov r0, #0x20
	orr r0, r1
	str r0, [r6, #0x20]
_0217761C:
	mov r1, #0x9a
	lsl r1, r1, #4
	mov r0, r6
	add r1, r6, r1
	bl StageTask__Draw3D
	ldr r1, [r6, #0x20]
	mov r0, #0x20
	tst r0, r1
	bne _02177648
	mov r1, #0x79
	lsl r1, r1, #4
	mov r0, #0x1e
	add r1, r6, r1
	bl BossHelpers__Model__SetMatrixMode
	mov r1, #0x1f
	lsl r1, r1, #6
	mov r0, #0x1d
	add r1, r6, r1
	bl BossHelpers__Model__SetMatrixMode
_02177648:
	ldr r1, [r6, #0x20]
	mov r0, #0x20
	bic r1, r0
	str r1, [r6, #0x20]
_02177650:
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// checks the whale's three boxes, each at its joint
NONMATCH_FUNC void Boss5__Collide(void)
{
#ifdef NON_MATCHING
Boss5 *work = TaskGetWorkCurrent(Boss5);

if (work->gameWork.objWork.flag & (STAGE_TASK_FLAG_NO_OBJ_COLLISION | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME))
    return;

if (work->gameWork.objWork.flag & STAGE_TASK_FLAG_DESTROYED)
    return;

if (work->gameWork.colliders[0].flag & 4)
{
    BossHelpers__Collision__HandleColliderSimple(&work->gameWork.colliders[0], work->mtxMouth.nnMtx->m[3][0], -work->mtxMouth.nnMtx->m[3][1], work->mtxMouth.nnMtx->m[3][2]);
}

if (work->gameWork.colliders[1].flag & 4)
{
    VecFx32 direction = *(VecFx32 *)&work->mtxCenter.nnMtx->m[2][0];
    VEC_Normalize(&direction, &direction);
    fx32 x = work->mtxCenter.nnMtx->m[3][0] + MultiplyFX(direction.x, 0xE6000);
    fx32 y = -(work->mtxCenter.nnMtx->m[3][1] + MultiplyFX(direction.y, 0xE6000));
    BossHelpers__Collision__HandleColliderSimple(&work->gameWork.colliders[1], x, y, work->mtxCenter.nnMtx->m[3][2]);
}

if (work->gameWork.colliders[2].flag & 4)
{
    VecFx32 direction = *(VecFx32 *)&work->mtxCenter.nnMtx->m[2][0];
    VEC_Normalize(&direction, &direction);
    fx32 x = work->mtxCenter.nnMtx->m[3][0] + MultiplyFX(direction.x, 0xD2000);
    fx32 y = -(work->mtxCenter.nnMtx->m[3][1] + MultiplyFX(direction.y, 0xD2000));
    BossHelpers__Collision__HandleColliderSimple(&work->gameWork.colliders[2], x, y, work->mtxCenter.nnMtx->m[3][2]);
}
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #0x18
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r1, [r4, #0x18]
	mov r0, #0xc
	tst r0, r1
	bne _0217766C
	mov r0, #2
	tst r0, r1
	beq _0217766E
_0217766C:
	b _0217779A
_0217766E:
	mov r0, #0x86
	lsl r0, r0, #2
	add r0, r4, r0
	ldr r2, [r0, #0x18]
	mov r1, #4
	tst r1, r2
	beq _0217768E
	ldr r3, =0x000007B4
	add r2, r3, #4
	ldr r1, [r4, r3]
	ldr r2, [r4, r2]
	add r3, #8
	ldr r3, [r4, r3]
	neg r2, r2
	bl BossHelpers__Collision__HandleColliderSimple
_0217768E:
	mov r0, #0x96
	lsl r0, r0, #2
	add r5, r4, r0
	ldr r1, [r5, #0x18]
	mov r0, #4
	tst r0, r1
	beq _02177714
	ldr r0, =0x000007D8
	add r3, sp, #0xc
	add r6, r4, r0
	ldmia r6!, {r0, r1}
	mov r2, r3
	stmia r3!, {r0, r1}
	ldr r0, [r6, #0]
	mov r1, r2
	str r0, [r3]
	mov r0, r2
	bl VEC_Normalize
	ldr r0, [sp, #0xc]
	mov r2, #0xe6
	asr r1, r0, #0x1f
	lsl r2, r2, #0xc
	mov r3, #0
	bl _ull_mul
	mov r2, #2
	mov r3, #0
	lsl r2, r2, #0xa
	add r2, r0, r2
	adc r1, r3
	lsl r0, r1, #0x14
	lsr r1, r2, #0xc
	orr r1, r0
	mov r2, #0xe6
	ldr r0, [sp, #0x10]
	str r1, [sp, #0xc]
	asr r1, r0, #0x1f
	lsl r2, r2, #0xc
	bl _ull_mul
	mov r3, #2
	mov r6, #0
	lsl r3, r3, #0xa
	add r2, r0, r3
	adc r1, r6
	lsl r0, r1, #0x14
	lsr r2, r2, #0xc
	orr r2, r0
	mov r1, r3
	str r2, [sp, #0x10]
	str r6, [sp, #0x14]
	sub r1, #0x1c
	mov r0, r5
	ldr r5, [r4, r1]
	ldr r1, [sp, #0xc]
	add r1, r5, r1
	mov r5, r3
	sub r5, #0x18
	ldr r5, [r4, r5]
	sub r3, #0x14
	ldr r3, [r4, r3]
	add r2, r5, r2
	neg r2, r2
	add r3, r3, r6
	bl BossHelpers__Collision__HandleColliderSimple
_02177714:
	mov r0, #0xa6
	lsl r0, r0, #2
	add r5, r4, r0
	ldr r1, [r5, #0x18]
	mov r0, #4
	tst r0, r1
	beq _0217779A
	ldr r0, =0x000007D8
	add r3, sp, #0
	add r6, r4, r0
	ldmia r6!, {r0, r1}
	mov r2, r3
	stmia r3!, {r0, r1}
	ldr r0, [r6, #0]
	mov r1, r2
	str r0, [r3]
	mov r0, r2
	bl VEC_Normalize
	ldr r0, [sp]
	mov r2, #0xd2
	asr r1, r0, #0x1f
	lsl r2, r2, #0xc
	mov r3, #0
	bl _ull_mul
	mov r2, #2
	mov r3, #0
	lsl r2, r2, #0xa
	add r2, r0, r2
	adc r1, r3
	lsl r0, r1, #0x14
	lsr r1, r2, #0xc
	orr r1, r0
	mov r2, #0xd2
	ldr r0, [sp, #4]
	str r1, [sp]
	asr r1, r0, #0x1f
	lsl r2, r2, #0xc
	bl _ull_mul
	mov r3, #2
	mov r6, #0
	lsl r3, r3, #0xa
	add r2, r0, r3
	adc r1, r6
	lsl r0, r1, #0x14
	lsr r2, r2, #0xc
	orr r2, r0
	mov r1, r3
	str r2, [sp, #4]
	str r6, [sp, #8]
	sub r1, #0x1c
	mov r0, r5
	ldr r5, [r4, r1]
	ldr r1, [sp]
	add r1, r5, r1
	mov r5, r3
	sub r5, #0x18
	ldr r5, [r4, r5]
	sub r3, #0x14
	ldr r3, [r4, r3]
	add r2, r5, r2
	neg r2, r2
	add r3, r3, r6
	bl BossHelpers__Collision__HandleColliderSimple
_0217779A:
	add sp, #0x18
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// a hit on the head: it makes the whale open its mouth; in the last phase it ends it
NONMATCH_FUNC void Boss5__OnDefend_WeakPoint(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Player *player = (Player *)rect1->parent;
Boss5 *work    = (Boss5 *)rect2->parent;

if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
    return;

if (work->action == BOSS5_ACTION_STUNNED)
{
    work->stage->health = 0;
    UpdateBossHealthHUD(work->stage->health);
    Boss5__Action_Die(work);
    PlaySfxEx(NULL, -1, -1, -1, 0, 0xCE);
    return;
}

Player__Action_AttackRecoil(player);
player->objWork.flow.x     = (work->mtxMouth.nnMtx->m[3][0] + rect2->rect.left * 0x1000) - (player->objWork.position.x + rect1->rect.right * 0x1000);
player->objWork.velocity.x = -0x3000;
BossFX__CreateHitB(BOSSFX3D_FLAG_NONE, player->objWork.position.x, -player->objWork.position.y, player->objWork.position.z);
Boss5__Action_OpenMouth(work);
PlaySfxEx(NULL, -1, -1, -1, 0, 0xCF);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #8
	mov r6, r0
	ldr r5, [r6, #0x1c]
	mov r7, r1
	ldrh r0, [r5, #0]
	ldr r4, [r7, #0x1c]
	cmp r0, #1
	bne _02177846
	ldr r0, =0x0000078C
	ldr r0, [r4, r0]
	cmp r0, #6
	bne _021777F6
	mov r1, #0xdd
	lsl r1, r1, #2
	mov r0, r1
	ldr r2, [r4, r1]
	mov r3, #0
	add r0, #0x18
	strh r3, [r2, r0]
	ldr r0, [r4, r1]
	add r1, #0x18
	ldrsh r0, [r0, r1]
	bl UpdateBossHealthHUD
	mov r0, r4
	bl Boss5__Action_Die
	mov r0, #0
	str r0, [sp]
	mov r1, #0xce
	str r1, [sp, #4]
	sub r1, #0xcf
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
_021777F6:
	mov r0, r5
	bl Player__Action_AttackRecoil
	ldr r0, =0x000007B4
	mov r3, #6
	ldr r1, [r4, r0]
	mov r0, #0
	ldrsh r2, [r7, r0]
	ldrsh r3, [r6, r3]
	lsl r2, r2, #0xc
	add r2, r1, r2
	ldr r1, [r5, #0x44]
	lsl r3, r3, #0xc
	add r1, r1, r3
	sub r2, r2, r1
	mov r1, r5
	add r1, #0xb0
	str r2, [r1]
	mov r1, r5
	ldr r2, =0xFFFFD000
	add r1, #0x98
	str r2, [r1]
	ldr r2, [r5, #0x48]
	ldr r1, [r5, #0x44]
	ldr r3, [r5, #0x4c]
	neg r2, r2
	bl BossFX__CreateHitB
	mov r0, r4
	bl Boss5__Action_OpenMouth
	mov r0, #0
	str r0, [sp]
	mov r1, #0xcf
	str r1, [sp, #4]
	sub r1, #0xd0
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_02177846:
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the player jumps into the open mouth
NONMATCH_FUNC void Boss5__OnDefend_MouthEntry(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
Boss5 *work = (Boss5 *)rect2->parent;

if (rect1->parent->objType != STAGE_OBJ_TYPE_PLAYER)
    return;

Boss5__Action_EnterMouth(work);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, [r0, #0x1c]
	ldr r1, [r1, #0x1c]
	ldrh r0, [r0, #0]
	cmp r0, #1
	bne _0217786A
	mov r0, r1
	bl Boss5__Action_EnterMouth
_0217786A:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// nothing to start
NONMATCH_FUNC void Boss5__InitEffect(Boss5 *work)
{
#ifdef NON_MATCHING
UNUSED(work);
#else
    // clang-format off
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// ends the effect the whale carries
NONMATCH_FUNC void Boss5__ReleaseEffect(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->effect != NULL)
{
    work->effect->flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
    work->effect = NULL;
}
#else
    // clang-format off
	push {r3, r4}
	ldr r2, =0x00000788
	ldr r4, [r0, r2]
	cmp r4, #0
	beq _02177886
	ldr r3, [r4, #0x18]
	mov r1, #8
	orr r1, r3
	str r1, [r4, #0x18]
	mov r1, #0
	str r1, [r0, r2]
_02177886:
	pop {r3, r4}
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the roar, once a second while it is on
NONMATCH_FUNC void Boss5__HandleRoar(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->roaring && ++work->roarTimer > 60)
{
    PlaySfxEx(work->sndHandles[1], -1, -1, -1, 0, 0xD0);
    DisableSpatialVolume();
    ProcessSpatialVoiceClip(work->sndHandles[1], &work->gameWork.objWork.position);
    EnableSpatialVolume();
    work->roarTimer = 0;
}
#else
    // clang-format off
	push {r4, lr}
	sub sp, #8
	ldr r2, =0x00000B28
	mov r4, r0
	ldr r0, [r4, r2]
	cmp r0, #0
	beq _021778DE
	add r0, r2, #4
	ldrh r0, [r4, r0]
	add r1, r0, #1
	add r0, r2, #4
	strh r1, [r4, r0]
	ldrh r0, [r4, r0]
	cmp r0, #0x3c
	bls _021778DE
	mov r0, #0
	str r0, [sp]
	mov r1, #0xd0
	str r1, [sp, #4]
	sub r0, r2, #4
	sub r1, #0xd1
	ldr r0, [r4, r0]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	ldr r0, =0x00000B24
	mov r1, r4
	ldr r0, [r4, r0]
	add r1, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	ldr r0, =0x00000B2C
	mov r1, #0
	strh r1, [r4, r0]
_021778DE:
	add sp, #8
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// starts the roar, at once the first time
NONMATCH_FUNC void Boss5__StartRoar(Boss5 *work)
{
#ifdef NON_MATCHING
if (!work->roaring)
{
    work->roaring   = TRUE;
    work->roarTimer = 60;
}
#else
    // clang-format off
	ldr r1, =0x00000B28
	ldr r2, [r0, r1]
	cmp r2, #0
	bne _02177902
	mov r2, #1
	str r2, [r0, r1]
	mov r2, #0x3c
	add r1, r1, #4
	strh r2, [r0, r1]
_02177902:
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// ends the roar
NONMATCH_FUNC void Boss5__StopRoar(Boss5 *work)
{
#ifdef NON_MATCHING
work->roaring   = FALSE;
work->roarTimer = 0;
#else
    // clang-format off
	ldr r1, =0x00000B28
	mov r2, #0
	str r2, [r0, r1]
	add r1, r1, #4
	strh r2, [r0, r1]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// sets up the first state
NONMATCH_FUNC void Boss5__Action_Init(Boss5 *work)
{
#ifdef NON_MATCHING
work->action    = BOSS5_ACTION_INIT;
work->bossState = Boss5__BossState_Init;
#else
    // clang-format off
	ldr r1, =0x0000078C
	mov r2, #0
	str r2, [r0, r1]
	ldr r2, =Boss5__BossState_Init
	sub r1, #8
	str r2, [r0, r1]
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// swims round the player in the sea
NONMATCH_FUNC void Boss5__Action_CirclePlayer(Boss5 *work)
{
#ifdef NON_MATCHING
MI_CpuClear16(&work->state, 2);
work->action    = BOSS5_ACTION_CIRCLE;
work->bossState = Boss5__BossState_CircleStart;
work->bossState(work);
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0xde
	mov r4, r0
	lsl r1, r1, #2
	mov r0, #0
	add r1, r4, r1
	mov r2, #2
	bl MIi_CpuClear16
	ldr r1, =0x0000078C
	mov r0, #1
	str r0, [r4, r1]
	mov r0, r1
	ldr r2, =Boss5__BossState_CircleStart
	sub r0, #8
	str r2, [r4, r0]
	sub r1, #8
	ldr r1, [r4, r1]
	mov r0, r4
	blx r1
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// jumps out to bite the floor
NONMATCH_FUNC void Boss5__Action_Bite(Boss5 *work)
{
#ifdef NON_MATCHING
MI_CpuClear16(&work->state, 2);
work->action    = BOSS5_ACTION_BITE;
work->bossState = Boss5__BossState_BiteStart;
work->bossState(work);
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0xde
	mov r4, r0
	lsl r1, r1, #2
	mov r0, #0
	add r1, r4, r1
	mov r2, #2
	bl MIi_CpuClear16
	ldr r1, =0x0000078C
	mov r0, #2
	str r0, [r4, r1]
	mov r0, r1
	ldr r2, =Boss5__BossState_BiteStart
	sub r0, #8
	str r2, [r4, r0]
	sub r1, #8
	ldr r1, [r4, r1]
	mov r0, r4
	blx r1
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// bites the floor again from where it is
NONMATCH_FUNC void Boss5__Action_BiteAgain(Boss5 *work)
{
#ifdef NON_MATCHING
MI_CpuClear16(&work->state, 2);
work->action    = BOSS5_ACTION_BITE;
work->bossState = Boss5__BossState_BiteLeave;
work->bossState(work);
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0xde
	mov r4, r0
	lsl r1, r1, #2
	mov r0, #0
	add r1, r4, r1
	mov r2, #2
	bl MIi_CpuClear16
	ldr r1, =0x0000078C
	mov r0, #2
	str r0, [r4, r1]
	mov r0, r1
	ldr r2, =Boss5__BossState_BiteLeave
	sub r0, #8
	str r2, [r4, r0]
	sub r1, #8
	ldr r1, [r4, r1]
	mov r0, r4
	blx r1
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// with no floor left, jumps to swallow the player
NONMATCH_FUNC void Boss5__Action_Devour(Boss5 *work)
{
#ifdef NON_MATCHING
MI_CpuClear16(&work->state, 4);
for (s32 i = 0; i < 3; i++)
{
    Boss5__DisableCollider(i, work);
}
work->action    = BOSS5_ACTION_DEVOUR;
work->bossState = Boss5__BossState_DevourStart;
work->bossState(work);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r1, #0xde
	mov r4, r0
	lsl r1, r1, #2
	mov r0, #0
	add r1, r4, r1
	mov r2, #4
	bl MIi_CpuClear16
	mov r5, #0
_021779E0:
	mov r0, r5
	mov r1, r4
	bl Boss5__DisableCollider
	add r5, r5, #1
	cmp r5, #3
	blt _021779E0
	ldr r1, =0x0000078C
	mov r0, #3
	str r0, [r4, r1]
	mov r0, r1
	ldr r2, =Boss5__BossState_DevourStart
	sub r0, #8
	str r2, [r4, r0]
	sub r1, #8
	ldr r1, [r4, r1]
	mov r0, r4
	blx r1
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// opens its mouth after a hit on the head
NONMATCH_FUNC void Boss5__Action_OpenMouth(Boss5 *work)
{
#ifdef NON_MATCHING
MI_CpuClear16(&work->state, 2);
for (s32 i = 0; i < 3; i++)
{
    Boss5__DisableCollider(i, work);
}
work->action    = BOSS5_ACTION_OPEN_MOUTH;
work->bossState = Boss5__BossState_MouthRear;
work->bossState(work);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r1, #0xde
	mov r4, r0
	lsl r1, r1, #2
	mov r0, #0
	add r1, r4, r1
	mov r2, #2
	bl MIi_CpuClear16
	mov r5, #0
_02177A24:
	mov r0, r5
	mov r1, r4
	bl Boss5__DisableCollider
	add r5, r5, #1
	cmp r5, #3
	blt _02177A24
	ldr r1, =0x0000078C
	mov r0, #4
	str r0, [r4, r1]
	mov r0, r1
	ldr r2, =Boss5__BossState_MouthRear
	sub r0, #8
	str r2, [r4, r0]
	sub r1, #8
	ldr r1, [r4, r1]
	mov r0, r4
	blx r1
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// hurt from inside, spits the player out
NONMATCH_FUNC void Boss5__Action_HurtEject(Boss5 *work)
{
#ifdef NON_MATCHING
MI_CpuClear16(&work->state, 2);
work->action    = BOSS5_ACTION_HURT;
work->bossState = Boss5__BossState_HurtStart;
work->bossState(work);
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0xde
	mov r4, r0
	lsl r1, r1, #2
	mov r0, #0
	add r1, r4, r1
	mov r2, #2
	bl MIi_CpuClear16
	ldr r1, =0x0000078C
	mov r0, #5
	str r0, [r4, r1]
	mov r0, r1
	ldr r2, =Boss5__BossState_HurtStart
	sub r0, #8
	str r2, [r4, r0]
	sub r1, #8
	ldr r1, [r4, r1]
	mov r0, r4
	blx r1
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// swallows the player
NONMATCH_FUNC void Boss5__Action_EnterMouth(Boss5 *work)
{
#ifdef NON_MATCHING
MI_CpuClear16(&work->state, 4);
for (s32 i = 0; i < 3; i++)
{
    Boss5__DisableCollider(i, work);
}
work->action    = BOSS5_ACTION_SWALLOW;
work->bossState = Boss5__BossState_EnterStart;
work->bossState(work);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r1, #0xde
	mov r4, r0
	lsl r1, r1, #2
	mov r0, #0
	add r1, r4, r1
	mov r2, #4
	bl MIi_CpuClear16
	mov r5, #0
_02177A9C:
	mov r0, r5
	mov r1, r4
	bl Boss5__DisableCollider
	add r5, r5, #1
	cmp r5, #3
	blt _02177A9C
	ldr r1, =0x0000078C
	mov r0, #7
	str r0, [r4, r1]
	mov r0, r1
	ldr r2, =Boss5__BossState_EnterStart
	sub r0, #8
	str r2, [r4, r0]
	sub r1, #8
	ldr r1, [r4, r1]
	mov r0, r4
	blx r1
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the fight inside, against the clock
NONMATCH_FUNC void Boss5__Action_InsideBody(Boss5 *work)
{
#ifdef NON_MATCHING
MI_CpuClear16(&work->state, 8);
work->action    = BOSS5_ACTION_INSIDE;
work->bossState = Boss5__BossState_InsideStart;
work->bossState(work);
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0xde
	mov r4, r0
	lsl r1, r1, #2
	mov r0, #0
	add r1, r4, r1
	mov r2, #8
	bl MIi_CpuClear16
	ldr r1, =0x0000078C
	mov r0, #9
	str r0, [r4, r1]
	mov r0, r1
	ldr r2, =Boss5__BossState_InsideStart
	sub r0, #8
	str r2, [r4, r0]
	sub r1, #8
	ldr r1, [r4, r1]
	mov r0, r4
	blx r1
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// spits the player out with a wave
NONMATCH_FUNC void Boss5__Action_CountdownEject(Boss5 *work)
{
#ifdef NON_MATCHING
MI_CpuClear16(&work->state, 8);
work->action    = BOSS5_ACTION_EJECT;
work->bossState = Boss5__BossState_EjectStart;
work->bossState(work);
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0xde
	mov r4, r0
	lsl r1, r1, #2
	mov r0, #0
	add r1, r4, r1
	mov r2, #8
	bl MIi_CpuClear16
	ldr r1, =0x0000078C
	mov r0, #0xa
	str r0, [r4, r1]
	mov r0, r1
	ldr r2, =Boss5__BossState_EjectStart
	sub r0, #8
	str r2, [r4, r0]
	sub r1, #8
	ldr r1, [r4, r1]
	mov r0, r4
	blx r1
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// with little health left, lies stunned
NONMATCH_FUNC void Boss5__Action_Stun(Boss5 *work)
{
#ifdef NON_MATCHING
MI_CpuClear16(&work->state, 4);
work->action    = BOSS5_ACTION_STUNNED;
work->bossState = Boss5__BossState_StunStart;
work->bossState(work);
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0xde
	mov r4, r0
	lsl r1, r1, #2
	mov r0, #0
	add r1, r4, r1
	mov r2, #4
	bl MIi_CpuClear16
	ldr r1, =0x0000078C
	mov r0, #6
	str r0, [r4, r1]
	mov r0, r1
	ldr r2, =Boss5__BossState_StunStart
	sub r0, #8
	str r2, [r4, r0]
	sub r1, #8
	ldr r1, [r4, r1]
	mov r0, r4
	blx r1
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// dies
NONMATCH_FUNC void Boss5__Action_Die(Boss5 *work)
{
#ifdef NON_MATCHING
MI_CpuClear16(&work->state, 0x40A);
for (s32 i = 0; i < 3; i++)
{
    Boss5__DisableCollider(i, work);
}
work->action    = BOSS5_ACTION_DIE;
work->bossState = Boss5__BossState_DieStart;
work->bossState(work);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r2, #0xde
	mov r4, r0
	lsl r2, r2, #2
	add r1, r4, r2
	mov r0, #0
	add r2, #0x92
	bl MIi_CpuClear16
	mov r5, #0
_02177B7C:
	mov r0, r5
	mov r1, r4
	bl Boss5__DisableCollider
	add r5, r5, #1
	cmp r5, #3
	blt _02177B7C
	ldr r1, =0x0000078C
	mov r0, #0xc
	str r0, [r4, r1]
	mov r0, r1
	ldr r2, =Boss5__BossState_DieStart
	sub r0, #8
	str r2, [r4, r0]
	sub r1, #8
	ldr r1, [r4, r1]
	mov r0, r4
	blx r1
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the first frame: start circling
NONMATCH_FUNC void Boss5__BossState_Init(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__Action_CirclePlayer(work);
#else
    // clang-format off
	ldr r3, =Boss5__Action_CirclePlayer
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the upper camera over the middle of the floor
NONMATCH_FUNC void Boss5__SetupMainCamera(Boss5 *work)
{
#ifdef NON_MATCHING
VecFx32 up = sBoss5MainCameraUp;

ProjectionDisplayConfig config;
MI_CpuClear16(&config, sizeof(config));
config.fov = 0xE38;

BossArenaCamera *camera = BossArena__GetCamera(1);
BossArena__SetCameraConfig(camera, &config);
BossArena__SetTracker1TargetWork(camera, 0, 0, 0);
fx32 x = Boss5__GetSeaLevel(work->stage->sea);
BossArena__SetTracker1TargetPos(camera, x, TaskGetWork(sBoss5StageTask, Boss5Stage)->waterHeight + 0x50000, 0);
BossArena__SetTracker1Speed(camera, 0x400, 0x199);
BossArena__SetTracker1UseObj3D(camera, TRUE);
BossArena__SetTracker0Speed(camera, 0x400, 0x199);
BossArena__SetAmplitudeXZTarget(camera, 0x3E8000);
BossArena__SetAmplitudeXZSpeed(camera, 0xCC);
BossArena__SetAmplitudeYTarget(camera, -0x64000);
BossArena__SetAmplitudeYSpeed(camera, 0xCC);
BossArena__SetUpVector(camera, &up);
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0x2c
	ldr r3, =0x0217A170
	mov r4, r0
	ldmia r3!, {r0, r1}
	add r2, sp, #0
	stmia r2!, {r0, r1}
	ldr r0, [r3, #0]
	add r1, sp, #0xc
	str r0, [r2]
	mov r0, #0
	mov r2, #0x20
	bl MIi_CpuClear16
	ldr r1, =0x00000E38
	add r0, sp, #0
	strh r1, [r0, #0xc]
	mov r1, #1
	lsl r1, r1, #0xc
	lsl r0, r1, #0xc
	str r0, [sp, #0x14]
	ldr r0, =0x00001555
	str r1, [sp, #0x10]
	str r0, [sp, #0x18]
	lsr r0, r1, #1
	str r0, [sp, #0x1c]
	mov r0, #1
	bl BossArena__GetCamera
	add r1, sp, #0xc
	mov r5, r0
	bl BossArena__SetCameraConfig
	mov r1, #0
	mov r0, r5
	mov r2, r1
	mov r3, r1
	bl BossArena__SetTracker1TargetWork
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r0, r0, #4
	ldr r0, [r1, r0]
	bl Boss5__GetSeaLevel
	mov r4, r0
	ldr r0, =0x0217AFB8
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r2, #0x39
	mov r3, r0
	lsl r2, r2, #4
	ldr r3, [r3, r2]
	mov r2, #5
	lsl r2, r2, #0x10
	add r2, r3, r2
	mov r0, r5
	mov r1, r4
	mov r3, #0
	bl BossArena__SetTracker1TargetPos
	mov r1, #1
	ldr r2, =0x00000199
	mov r0, r5
	lsl r1, r1, #0xa
	bl BossArena__SetTracker1Speed
	mov r0, r5
	mov r1, #1
	bl BossArena__SetTracker1UseObj3D
	mov r1, #1
	ldr r2, =0x00000199
	mov r0, r5
	lsl r1, r1, #0xa
	bl BossArena__SetTracker0Speed
	mov r1, #0xfa
	mov r0, r5
	lsl r1, r1, #0xe
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r5
	mov r1, #0xcc
	bl BossArena__SetAmplitudeXZSpeed
	ldr r1, =0xFFF9C000
	mov r0, r5
	bl BossArena__SetAmplitudeYTarget
	mov r0, r5
	mov r1, #0xcc
	bl BossArena__SetAmplitudeYSpeed
	mov r0, r5
	add r1, sp, #0
	bl BossArena__SetUpVector
	add sp, #0x2c
	pop {r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the lower camera under the water
NONMATCH_FUNC void Boss5__SetupSubCamera(Boss5 *work)
{
#ifdef NON_MATCHING
VecFx32 up = sBoss5SubCameraUp;

ProjectionDisplayConfig config;
MI_CpuClear16(&config, sizeof(config));
config.fov = 0xE38;

BossArenaCamera *camera = BossArena__GetCamera(2);
BossArena__SetCameraConfig(camera, &config);
BossArena__SetTracker1TargetWork(camera, 0, 0, 0);
fx32 x = Boss5__GetSeaLevel(work->stage->sea);
BossArena__SetTracker1TargetPos(camera, x, TaskGetWork(sBoss5StageTask, Boss5Stage)->waterHeight - 0x258000, 0);
BossArena__SetTracker1Speed(camera, 0x400, 0x199);
BossArena__SetTracker1UseObj3D(camera, TRUE);
BossArena__SetTracker0Speed(camera, 0x400, 0x199);
BossArena__SetAmplitudeXZTarget(camera, 0x12C000);
BossArena__SetAmplitudeXZSpeed(camera, 0xCC);
BossArena__SetAmplitudeYTarget(camera, 0x32000);
BossArena__SetAmplitudeYSpeed(camera, 0xCC);
BossArena__SetUpVector(camera, &up);
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0x2c
	ldr r3, =0x0217A17C
	mov r4, r0
	ldmia r3!, {r0, r1}
	add r2, sp, #0
	stmia r2!, {r0, r1}
	ldr r0, [r3, #0]
	add r1, sp, #0xc
	str r0, [r2]
	mov r0, #0
	mov r2, #0x20
	bl MIi_CpuClear16
	ldr r1, =0x00000E38
	add r0, sp, #0
	strh r1, [r0, #0xc]
	mov r1, #1
	lsl r1, r1, #0xc
	lsl r0, r1, #0xc
	str r0, [sp, #0x14]
	ldr r0, =0x00001555
	str r1, [sp, #0x10]
	str r0, [sp, #0x18]
	lsr r0, r1, #1
	str r0, [sp, #0x1c]
	mov r0, #2
	bl BossArena__GetCamera
	add r1, sp, #0xc
	mov r5, r0
	bl BossArena__SetCameraConfig
	mov r1, #0
	mov r0, r5
	mov r2, r1
	mov r3, r1
	bl BossArena__SetTracker1TargetWork
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r0, r0, #4
	ldr r0, [r1, r0]
	bl Boss5__GetSeaLevel
	mov r4, r0
	ldr r0, =0x0217AFB8
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r2, #0x39
	mov r3, r0
	lsl r2, r2, #4
	ldr r3, [r3, r2]
	mov r2, #0x96
	lsl r2, r2, #0xe
	sub r2, r3, r2
	mov r0, r5
	mov r1, r4
	mov r3, #0
	bl BossArena__SetTracker1TargetPos
	mov r1, #1
	ldr r2, =0x00000199
	mov r0, r5
	lsl r1, r1, #0xa
	bl BossArena__SetTracker1Speed
	mov r0, r5
	mov r1, #1
	bl BossArena__SetTracker1UseObj3D
	mov r1, #1
	ldr r2, =0x00000199
	mov r0, r5
	lsl r1, r1, #0xa
	bl BossArena__SetTracker0Speed
	mov r1, #0x4b
	mov r0, r5
	lsl r1, r1, #0xe
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r5
	mov r1, #0xcc
	bl BossArena__SetAmplitudeXZSpeed
	mov r1, #0x32
	mov r0, r5
	lsl r1, r1, #0xc
	bl BossArena__SetAmplitudeYTarget
	mov r0, r5
	mov r1, #0xcc
	bl BossArena__SetAmplitudeYSpeed
	mov r0, r5
	add r1, sp, #0
	bl BossArena__SetUpVector
	add sp, #0x2c
	pop {r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// circling: from the middle of the arena, with both cameras on it and the roar on
NONMATCH_FUNC void Boss5__BossState_CircleStart(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_SWIM, FALSE);
work->gameWork.objWork.position = work->stage->gameWork.objWork.position;
Boss5__SetupMainCamera(work);
Boss5__SetupSubCamera(work);
Boss5__InitEffect(work);
Boss5__StartRoar(work);
work->bossState = Boss5__BossState_CircleWait;
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0
	mov r2, r1
	mov r4, r0
	bl Boss5__SetAnimation
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r3, [r4, r0]
	mov r2, r4
	add r3, #0x44
	ldmia r3!, {r0, r1}
	add r2, #0x44
	stmia r2!, {r0, r1}
	ldr r0, [r3, #0]
	str r0, [r2]
	mov r0, r4
	bl Boss5__SetupMainCamera
	mov r0, r4
	bl Boss5__SetupSubCamera
	mov r0, r4
	bl Boss5__InitEffect
	mov r0, r4
	bl Boss5__StartRoar
	ldr r1, =Boss5__BossState_CircleWait
	ldr r0, =0x00000784
	str r1, [r4, r0]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// circling: one extra lap, then the jump at the floor
NONMATCH_FUNC void Boss5__BossState_CircleWait(Boss5 *work)
{
#ifdef NON_MATCHING
if (!Boss5__IsAnimFinished(work))
    return;

if (work->animID == BOSS5_ANIM_SWIM_TURN)
{
    if (TitleCard__GetProgress() == 5 || TitleCard__GetProgress() == 0)
        work->state.timer++;

    Boss5__SetAnimation(work, BOSS5_ANIM_SWIM, FALSE);
}
else
{
    Boss5__Action_Bite(work);
}
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r4, #0xde
	mov r5, r0
	lsl r4, r4, #2
	bl Boss5__IsAnimFinished
	cmp r0, #0
	beq _02177E04
	ldr r0, =0x00000B1C
	ldr r0, [r5, r0]
	cmp r0, #1
	bne _02177DFE
	bl TitleCard__GetProgress
	cmp r0, #5
	beq _02177DEC
	bl TitleCard__GetProgress
	cmp r0, #0
	bne _02177DF2
_02177DEC:
	ldrh r0, [r5, r4]
	add r0, r0, #1
	strh r0, [r5, r4]
_02177DF2:
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl Boss5__SetAnimation
	pop {r3, r4, r5, pc}
_02177DFE:
	mov r0, r5
	bl Boss5__Action_Bite
_02177E04:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the jump: start at once
NONMATCH_FUNC void Boss5__BossState_BiteStart(Boss5 *work)
{
#ifdef NON_MATCHING
work->bossState = Boss5__BossState_BiteDive;
work->bossState(work);
#else
    // clang-format off
	push {r3, lr}
	ldr r2, =Boss5__BossState_BiteDive
	ldr r1, =0x00000784
	str r2, [r0, r1]
	ldr r1, [r0, r1]
	blx r1
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the jump: dive, with the camera turning to the floor's end
NONMATCH_FUNC void Boss5__BossState_BiteDive(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_DIVE, FALSE);

BossArenaCamera *camera = BossArena__GetCamera(1);
fx32 x                  = Boss5__GetSeaLevel(work->stage->sea);
BossArena__SetTracker1TargetPos(camera, x + 0x64000, TaskGetWork(sBoss5StageTask, Boss5Stage)->waterHeight + 0x50000, 0x64000);
BossArena__SetAmplitudeXZTarget(camera, 0x2BC000);
BossArena__SetAmplitudeYTarget(camera, 0);
BossArena__SetAngleTarget(camera, 0xD555);
BossArena__SetAngleTarget(BossArena__GetCamera(2), 0xD555);
Boss5__StartRoar(work);
work->bossState = Boss5__BossState_BiteDiveWait;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r1, #3
	mov r2, #0
	mov r5, r0
	bl Boss5__SetAnimation
	mov r0, #1
	bl BossArena__GetCamera
	mov r4, r0
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r1, [r5, r0]
	add r0, r0, #4
	ldr r0, [r1, r0]
	bl Boss5__GetSeaLevel
	mov r6, r0
	ldr r0, =0x0217AFB8
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r3, #0x19
	lsl r3, r3, #0xe
	add r1, r6, r3
	mov r6, #0x39
	mov r2, r0
	lsl r6, r6, #4
	ldr r6, [r2, r6]
	mov r2, #5
	lsl r2, r2, #0x10
	mov r0, r4
	add r2, r6, r2
	bl BossArena__SetTracker1TargetPos
	mov r1, #0xaf
	mov r0, r4
	lsl r1, r1, #0xe
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r4
	mov r1, #0
	bl BossArena__SetAmplitudeYTarget
	ldr r1, =0x0000D555
	mov r0, r4
	bl BossArena__SetAngleTarget
	mov r0, #2
	bl BossArena__GetCamera
	ldr r1, =0x0000D555
	bl BossArena__SetAngleTarget
	mov r0, r5
	bl Boss5__StartRoar
	ldr r1, =Boss5__BossState_BiteDiveWait
	ldr r0, =0x00000784
	str r1, [r5, r0]
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the jump: once under the water, remember where it comes up
NONMATCH_FUNC void Boss5__BossState_BiteDiveWait(Boss5 *work)
{
#ifdef NON_MATCHING
if (!Boss5__IsAnimFinished(work))
    return;

fx32 height              = work->stage->waterHeight;
fx32 z                   = work->mtxCenter.nnMtx->m[3][2];
work->surfacePosition.x  = work->mtxCenter.nnMtx->m[3][0];
work->surfacePosition.y  = -height;
work->surfacePosition.z  = z;
work->bossState          = Boss5__BossState_BiteHideStart;
work->bossState(work);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r4, r0
	bl Boss5__IsAnimFinished
	cmp r0, #0
	beq _02177EF2
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r1, =0x000007EC
	ldr r3, [r4, r0]
	add r0, #0x1c
	ldr r0, [r3, r0]
	mov r3, r1
	sub r3, #8
	ldr r5, [r4, r3]
	ldr r2, [r4, r1]
	add r3, r1, #4
	str r5, [r4, r3]
	mov r3, r1
	neg r0, r0
	add r3, #8
	str r0, [r4, r3]
	mov r0, r1
	add r0, #0xc
	str r2, [r4, r0]
	mov r0, r1
	ldr r2, =Boss5__BossState_BiteHideStart
	sub r0, #0x68
	str r2, [r4, r0]
	sub r1, #0x68
	ldr r1, [r4, r1]
	mov r0, r4
	blx r1
_02177EF2:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// swimming under the floor, out of sight
NONMATCH_FUNC void Boss5__BossState_BiteHideStart(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_UNDER_FLOOR, TRUE);
work->gameWork.objWork.position = work->surfacePosition;
Boss5__ReleaseEffect(work);
Boss5__StopRoar(work);
work->state.timer = 0;
work->bossState   = Boss5__BossState_BiteHide;
#else
    // clang-format off
	push {r4, lr}
	mov r1, #4
	mov r2, #1
	mov r4, r0
	bl Boss5__SetAnimation
	mov r0, #0x7f
	lsl r0, r0, #4
	add r3, r4, r0
	mov r2, r4
	ldmia r3!, {r0, r1}
	add r2, #0x44
	stmia r2!, {r0, r1}
	ldr r0, [r3, #0]
	str r0, [r2]
	mov r0, r4
	bl Boss5__ReleaseEffect
	mov r0, r4
	bl Boss5__StopRoar
	mov r0, #0xde
	mov r1, #0
	lsl r0, r0, #2
	strh r1, [r4, r0]
	ldr r1, =Boss5__BossState_BiteHide
	ldr r0, =0x00000784
	str r1, [r4, r0]
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// two seconds later, spreads a last shoal along the floor
NONMATCH_FUNC void Boss5__BossState_BiteHide(Boss5 *work)
{
#ifdef NON_MATCHING
if (!work->stage->titleCardDone)
    return;

if (++work->state.timer <= 120)
    return;

Boss5Stage *stage = work->stage;
Boss5Sea *sea     = stage->sea;

fx32 fullWidth = Boss5Sea__GetWidth(0);
fx32 left      = sea->gameWork.objWork.position.x - (fullWidth >> 1);
fx32 min       = left + 0x10000;
fx32 width     = Boss5Sea__GetWidth(sea->size);
fx32 max       = min + width - 0x10000;

s16 count = Boss5Stage__GetFishLimit(work->stage) - stage->enemyCount;
if (count > 0)
{
    fx32 step = FX_DivS32(max - min, count + 1);
    for (s16 i = 0; i < count; i++)
    {
        Boss5Stage__SpawnFish(min + (i + 1) * step);
    }

    PlaySfxEx(NULL, -1, -1, -1, 0, 0xD7);
}

work->bossState = Boss5__BossState_BiteRushStart;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	str r0, [sp, #8]
	mov r0, #0xde
	lsl r0, r0, #2
	ldr r1, [sp, #8]
	sub r2, r0, #4
	ldr r2, [r1, r2]
	mov r1, r0
	add r1, #0x10
	ldr r1, [r2, r1]
	cmp r1, #0
	beq _02177FF0
	ldr r1, [sp, #8]
	ldrh r1, [r1, r0]
	add r2, r1, #1
	ldr r1, [sp, #8]
	strh r2, [r1, r0]
	ldrh r1, [r1, r0]
	cmp r1, #0x78
	bls _02177FF0
	ldr r1, [sp, #8]
	sub r2, r0, #4
	ldr r5, [r1, r2]
	ldr r4, [r5, r0]
	mov r0, #0
	bl Boss5Sea__GetWidth
	ldr r1, [r4, #0x44]
	asr r0, r0, #1
	sub r1, r1, r0
	mov r0, #1
	lsl r0, r0, #0x10
	add r6, r1, r0
	mov r0, #0xde
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	bl Boss5Sea__GetWidth
	add r1, r6, r0
	mov r0, #1
	lsl r0, r0, #0x10
	sub r7, r1, r0
	mov r1, #0xdd
	ldr r0, [sp, #8]
	lsl r1, r1, #2
	ldr r0, [r0, r1]
	bl Boss5Stage__GetFishLimit
	mov r1, #0xe
	lsl r1, r1, #6
	ldrh r1, [r5, r1]
	sub r0, r0, r1
	lsl r0, r0, #0x10
	asr r4, r0, #0x10
	cmp r4, #0
	ble _02177FE8
	sub r0, r7, r6
	add r1, r4, #1
	bl FX_DivS32
	mov r7, r0
	mov r5, #0
	cmp r4, #0
	ble _02177FD6
_02177FC2:
	add r0, r5, #1
	mul r0, r7
	add r0, r6, r0
	bl Boss5Stage__SpawnFish
	add r0, r5, #1
	lsl r0, r0, #0x10
	asr r5, r0, #0x10
	cmp r5, r4
	blt _02177FC2
_02177FD6:
	mov r0, #0
	str r0, [sp]
	mov r1, #0xd7
	str r1, [sp, #4]
	sub r1, #0xd8
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_02177FE8:
	ldr r2, =Boss5__BossState_BiteRushStart
	ldr r1, =0x00000784
	ldr r0, [sp, #8]
	str r2, [r0, r1]
_02177FF0:
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// starts the run at the floor, roaring
NONMATCH_FUNC void Boss5__BossState_BiteRushStart(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_RUSH_START, FALSE);
Boss5__StartRoar(work);
work->bossState = Boss5__BossState_BiteRush;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r1, #5
	mov r2, #0
	bl Boss5__SetAnimation
	mov r0, r4
	bl Boss5__StartRoar
	ldr r1, =Boss5__BossState_BiteRush
	ldr r0, =0x00000784
	str r1, [r4, r0]
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// rushes to the right end of the floor, the camera following it round
NONMATCH_FUNC void Boss5__BossState_BiteRush(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->animID == BOSS5_ANIM_RUSH_START && Boss5__IsAnimFinished(work))
{
    Boss5__SetAnimation(work, BOSS5_ANIM_RUSH, TRUE);
    Boss5__InitEffect(work);
}

work->gameWork.objWork.velocity.x = -0x5000;

fx32 end = (stageCollision.right << 12) + 0xF77C4;
if (end >= work->gameWork.objWork.position.x - work->gameWork.objWork.velocity.x)
{
    work->gameWork.objWork.velocity.x = end - work->gameWork.objWork.position.x;
    work->bossState                   = Boss5__BossState_BiteChomp;
}

s16 done = FX_Div(work->gameWork.objWork.position.x - work->gameWork.objWork.velocity.x - end, work->surfacePosition.x - end);
s16 t    = 0x1000 - done; // how much of the way it has swum

BossArenaCamera *camera = BossArena__GetCamera(1);
fx32 offsetX            = mtLerpEx2(t, 0x64000, 0, 1);
fx32 offsetZ            = mtLerpEx2(t, 0x64000, 0, 1);
fx32 x                  = Boss5__GetSeaLevel(work->stage->sea);
fx32 height             = TaskGetWork(sBoss5StageTask, Boss5Stage)->waterHeight;
BossArena__SetTracker1TargetPos(camera, x + offsetX, height + (MultiplyFX(t, -0x1E000) + 0x50000), offsetZ);
BossArena__SetAmplitudeXZTarget(camera, MultiplyFX(t, -0xC8000) + 0x2BC000);
BossArena__SetAmplitudeYTarget(camera, MultiplyFX(t, 0x1E000));
BossArena__SetAngleTarget(camera, VecMath__LerpAngle(0xD555, 0xF8E3, t));

camera = BossArena__GetCamera(2);
BossArena__SetAngleTarget(camera, VecMath__LerpAngle(0xD555, 0xF8E3, t));
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x24
	ldr r2, =0x00000B1C
	mov r1, r0
	ldr r1, [r1, r2]
	str r0, [sp]
	cmp r1, #5
	bne _02178048
	bl Boss5__IsAnimFinished
	cmp r0, #0
	beq _02178048
	ldr r0, [sp]
	mov r1, #6
	mov r2, #1
	bl Boss5__SetAnimation
	ldr r0, [sp]
	bl Boss5__InitEffect
_02178048:
	ldr r0, [sp]
	ldr r1, =0xFFFFB000
	add r0, #0x98
	str r1, [r0]
	ldr r0, =stageCollision
	ldr r0, [r0, #0x24]
	lsl r1, r0, #0xc
	ldr r0, =0x000F77C4
	add r1, r1, r0
	ldr r0, [sp]
	ldr r2, [r0, #0x44]
	add r0, #0x98
	ldr r0, [r0, #0]
	sub r0, r2, r0
	cmp r1, r0
	blt _02178078
	ldr r0, [sp]
	sub r2, r1, r2
	add r0, #0x98
	str r2, [r0]
	ldr r3, =Boss5__BossState_BiteChomp
	ldr r2, =0x00000784
	ldr r0, [sp]
	str r3, [r0, r2]
_02178078:
	ldr r0, [sp]
	mov r3, #0x7f
	ldr r2, [r0, #0x44]
	add r0, #0x98
	ldr r0, [r0, #0]
	lsl r3, r3, #4
	sub r0, r2, r0
	ldr r2, [sp]
	sub r0, r0, r1
	ldr r2, [r2, r3]
	sub r1, r2, r1
	bl FX_Div
	lsl r0, r0, #0x10
	asr r1, r0, #0x10
	mov r0, #1
	lsl r0, r0, #0xc
	sub r0, r0, r1
	lsl r0, r0, #0x10
	asr r4, r0, #0x10
	mov r0, #1
	bl BossArena__GetCamera
	str r0, [sp, #8]
	mov r7, #1
	mov r6, #0
	asr r5, r4, #0x1f
_021780AE:
	mov r0, #0x19
	lsl r0, r0, #0xe
	sub r0, r6, r0
	asr r1, r0, #0x1f
	mov r2, r4
	mov r3, r5
	bl _ull_mul
	mov r2, #2
	lsl r2, r2, #0xa
	add r2, r0, r2
	ldr r0, =0x00000000
	adc r1, r0
	lsl r0, r1, #0x14
	lsr r1, r2, #0xc
	orr r1, r0
	mov r0, #0x19
	lsl r0, r0, #0xe
	add r6, r1, r0
	mov r0, r7
	sub r7, r7, #1
	cmp r0, #0
	bne _021780AE
	mov r0, #1
	str r0, [sp, #4]
	mov r7, #0
_021780E2:
	mov r0, #0x19
	lsl r0, r0, #0xe
	sub r0, r7, r0
	asr r1, r0, #0x1f
	mov r2, r4
	mov r3, r5
	bl _ull_mul
	mov r2, #2
	lsl r2, r2, #0xa
	add r2, r0, r2
	ldr r0, =0x00000000
	adc r1, r0
	lsl r0, r1, #0x14
	lsr r1, r2, #0xc
	orr r1, r0
	mov r0, #0x19
	lsl r0, r0, #0xe
	add r7, r1, r0
	ldr r1, [sp, #4]
	mov r0, r1
	sub r0, r0, #1
	str r0, [sp, #4]
	cmp r1, #0
	bne _021780E2
	mov r1, #0xdd
	ldr r0, [sp]
	lsl r1, r1, #2
	ldr r2, [r0, r1]
	add r0, r1, #4
	ldr r0, [r2, r0]
	bl Boss5__GetSeaLevel
	str r0, [sp, #0xc]
	ldr r0, =0x0217AFB8
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r2, =0xFFFE2000
	str r0, [sp, #0x10]
	mov r0, r4
	mov r1, r5
	asr r3, r2, #0x11
	bl _ull_mul
	mov r3, #0x39
	mov ip, r0
	str r1, [sp, #0x18]
	ldr r1, [sp, #0xc]
	ldr r2, [sp, #0x10]
	lsl r3, r3, #4
	ldr r2, [r2, r3]
	mov r3, ip
	str r2, [sp, #0x20]
	mov r2, #2
	lsl r2, r2, #0xa
	add r1, r1, r6
	add r6, r3, r2
	ldr r3, =0x00000000
	ldr r2, [sp, #0x18]
	ldr r0, [sp, #8]
	adc r2, r3
	str r2, [sp, #0x18]
	lsr r3, r6, #0xc
	lsl r2, r2, #0x14
	str r3, [sp, #0x1c]
	orr r3, r2
	str r3, [sp, #0x1c]
	mov r3, #5
	ldr r2, [sp, #0x1c]
	lsl r3, r3, #0x10
	add r3, r2, r3
	ldr r2, [sp, #0x20]
	add r2, r2, r3
	mov r3, r7
	bl BossArena__SetTracker1TargetPos
	ldr r2, =0xFFF38000
	mov r0, r4
	mov r1, r5
	asr r3, r2, #0x14
	bl _ull_mul
	mov r2, #2
	mov r6, r0
	mov r3, #0
	lsl r2, r2, #0xa
	add r2, r6, r2
	adc r1, r3
	lsl r1, r1, #0x14
	lsr r2, r2, #0xc
	orr r2, r1
	mov r1, #0xaf
	lsl r1, r1, #0xe
	ldr r0, [sp, #8]
	add r1, r2, r1
	bl BossArena__SetAmplitudeXZTarget
	mov r2, #0x1e
	mov r0, r4
	mov r1, r5
	lsl r2, r2, #0xc
	mov r3, #0
	bl _ull_mul
	mov r2, #2
	mov r5, r0
	mov r3, #0
	lsl r2, r2, #0xa
	add r5, r5, r2
	adc r1, r3
	lsl r2, r1, #0x14
	lsr r1, r5, #0xc
	ldr r0, [sp, #8]
	orr r1, r2
	bl BossArena__SetAmplitudeYTarget
	ldr r0, =0x0000D555
	ldr r1, =0x0000F8E3
	mov r2, r4
	bl VecMath__LerpAngle
	mov r1, r0
	ldr r0, [sp, #8]
	bl BossArena__SetAngleTarget
	mov r0, #2
	bl BossArena__GetCamera
	mov r5, r0
	ldr r0, =0x0000D555
	ldr r1, =0x0000F8E3
	mov r2, r4
	bl VecMath__LerpAngle
	mov r1, r0
	mov r0, r5
	bl BossArena__SetAngleTarget
	add sp, #0x24
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// bites the end of the floor, with a shower of ice
NONMATCH_FUNC void Boss5__BossState_BiteChomp(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_CHOMP, FALSE);
Boss5__EnableCollider(1, work);
work->gameWork.objWork.velocity.x = 0;

fx32 height = TaskGetWork(sBoss5StageTask, Boss5Stage)->waterHeight;
fx32 mouthX = work->mtxMouth.nnMtx->m[3][0];
BossFX__CreateWhaleBite(BOSSFX2D_FLAG_INVISIBLE_ON_ENGINE_B, mouthX, height - 0x40000, 0x10000);

fx32 baseX = mouthX + 0x10000;
for (s32 i = 0; i < 16; i++)
{
    fx32 z    = mtMathRandRepeat(32) * 0x1000;
    fx32 x    = mtMathRandRepeat(64) * 0x1000;
    fx32 velY = (mtMathRandRepeat(4) * 0x1000) + 0x4000;
    fx32 velX = -0x2000 - (mtMathRandRepeat(2) * 0x1000);

    BossFX2D *ice;
    if (mtMathRandRepeat(2))
        ice = BossFX__CreateWhaleIceA(BOSSFX2D_FLAG_INVISIBLE_ON_ENGINE_B, baseX + x, height, z, velX, velY, 0);
    else
        ice = BossFX__CreateWhaleIceB(BOSSFX2D_FLAG_INVISIBLE_ON_ENGINE_B, baseX + x, height, z, velX, velY, 0);

    u16 angle = mtMathRand();
    MTX_RotZ33(&ice->aniSprite.ani.work.rotation, SinFX(angle), CosFX(angle));
}

Boss5__ReleaseEffect(work);
PlaySfxEx(work->sndHandles[0], -1, -1, -1, 0, 0xD1);
DisableSpatialVolume();
ProcessSpatialVoiceClip(work->sndHandles[0], &work->gameWork.objWork.position);
EnableSpatialVolume();
Boss5__StopRoar(work);
work->bossState = Boss5__BossState_BiteChompWait;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x14
	str r0, [sp, #0xc]
	mov r1, #7
	mov r2, #0
	bl Boss5__SetAnimation
	ldr r1, [sp, #0xc]
	mov r0, #1
	bl Boss5__EnableCollider
	ldr r0, [sp, #0xc]
	mov r1, #0
	add r0, #0x98
	str r1, [r0]
	ldr r0, =0x0217AFB8
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x39
	lsl r1, r1, #4
	ldr r4, [r0, r1]
	ldr r1, =0x000007B4
	ldr r0, [sp, #0xc]
	ldr r5, [r0, r1]
	mov r0, #2
	lsl r2, r0, #0x11
	mov r1, r5
	sub r2, r4, r2
	lsl r3, r0, #0xf
	bl BossFX__CreateWhaleBite
	mov r0, #0
	str r0, [sp, #0x10]
	mov r0, #1
	lsl r0, r0, #0x10
	add r7, r5, r0
_02178276:
	ldr r0, =_mt_math_rand
	ldr r1, [r0, #0]
	ldr r0, =0x00196225
	mov r2, r1
	mul r2, r0
	ldr r0, =0x3C6EF35F
	add r0, r2, r0
	lsr r1, r0, #0x10
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	lsl r1, r1, #0x1b
	lsr r3, r1, #0xf
	ldr r1, =0x00196225
	ldr r2, =0x00196225
	mul r1, r0
	ldr r0, =0x3C6EF35F
	add r0, r1, r0
	lsr r1, r0, #0x10
	mul r2, r0
	ldr r0, =0x3C6EF35F
	lsl r1, r1, #0x10
	add r2, r2, r0
	lsr r0, r2, #0x10
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	lsl r0, r0, #0x1e
	lsr r5, r0, #0x12
	mov r0, #1
	lsl r0, r0, #0xe
	add r6, r5, r0
	ldr r0, =0x00196225
	lsr r1, r1, #0x10
	mul r0, r2
	ldr r2, =0x3C6EF35F
	lsl r1, r1, #0x1a
	add r5, r0, r2
	lsr r0, r5, #0x10
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	lsl r0, r0, #0x1f
	lsr r2, r0, #0x13
	ldr r0, =0xFFFFE000
	lsr r1, r1, #0xe
	sub r2, r0, r2
	ldr r0, =0x00196225
	mul r0, r5
	ldr r5, =0x3C6EF35F
	add r5, r0, r5
	ldr r0, =_mt_math_rand
	str r5, [r0]
	lsr r0, r5, #0x10
	lsl r0, r0, #0x10
	lsr r5, r0, #0x10
	mov r0, #1
	tst r0, r5
	str r2, [sp]
	beq _021782FA
	str r6, [sp, #4]
	mov r0, #0
	str r0, [sp, #8]
	mov r0, #2
	add r1, r7, r1
	mov r2, r4
	bl BossFX__CreateWhaleIceA
	b _0217830A
_021782FA:
	str r6, [sp, #4]
	mov r0, #0
	str r0, [sp, #8]
	mov r0, #2
	add r1, r7, r1
	mov r2, r4
	bl BossFX__CreateWhaleIceB
_0217830A:
	ldr r1, =_mt_math_rand
	ldr r2, [r1, #0]
	ldr r1, =0x00196225
	mov r3, r2
	mul r3, r1
	ldr r1, =0x3C6EF35F
	add r2, r3, r1
	ldr r1, =_mt_math_rand
	mov r3, #0x63
	str r2, [r1]
	lsr r1, r2, #0x10
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	lsl r3, r3, #2
	asr r1, r1, #4
	add r0, r0, r3
	ldr r2, =FX_SinCosTable_
	lsl r1, r1, #2
	ldr r3, =FX_SinCosTable_
	add r2, r2, r1
	ldrsh r1, [r3, r1]
	mov r3, #2
	ldrsh r2, [r2, r3]
	bl MTX_RotZ33_
	ldr r0, [sp, #0x10]
	add r0, r0, #1
	str r0, [sp, #0x10]
	cmp r0, #0x10
	blt _02178276
	ldr r0, [sp, #0xc]
	bl Boss5__ReleaseEffect
	mov r0, #0
	str r0, [sp]
	mov r1, #0xd1
	mov r2, #0xb2
	str r1, [sp, #4]
	sub r1, #0xd2
	ldr r0, [sp, #0xc]
	lsl r2, r2, #4
	ldr r0, [r0, r2]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	mov r1, #0xb2
	ldr r0, [sp, #0xc]
	lsl r1, r1, #4
	ldr r0, [r0, r1]
	ldr r1, [sp, #0xc]
	add r1, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	ldr r0, [sp, #0xc]
	bl Boss5__StopRoar
	ldr r2, =Boss5__BossState_BiteChompWait
	ldr r1, =0x00000784
	ldr r0, [sp, #0xc]
	str r2, [r0, r1]
	add sp, #0x14
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the jaws close: the floor gets shorter
NONMATCH_FUNC void Boss5__BossState_BiteChompWait(Boss5 *work)
{
#ifdef NON_MATCHING
if (Boss5__GetFrame(work) == 0x8000)
{
    Boss5__EnableCollider(0, work);
    Boss5__DisableCollider(1, work);
    Boss5Sea *sea = work->stage->sea;
    Boss5Sea__SetSize(sea, sea->size + 1);
    ShakeScreenCycle(0xC000, 0x2000, 0x199);
}

if (Boss5__IsAnimFinished(work))
    work->bossState = Boss5__BossState_BiteRestStart;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl Boss5__GetFrame
	mov r1, #2
	lsl r1, r1, #0xe
	cmp r0, r1
	bne _021783FA
	mov r0, #0
	mov r1, r4
	bl Boss5__EnableCollider
	mov r0, #1
	mov r1, r4
	bl Boss5__DisableCollider
	mov r1, #0xdd
	lsl r1, r1, #2
	ldr r2, [r4, r1]
	add r0, r1, #4
	ldr r0, [r2, r0]
	add r1, r1, #4
	ldr r1, [r0, r1]
	add r1, r1, #1
	bl Boss5Sea__SetSize
	mov r0, #3
	mov r1, #2
	ldr r2, =0x00000199
	lsl r0, r0, #0xe
	lsl r1, r1, #0xc
	bl ShakeScreenCycle
_021783FA:
	mov r0, r4
	bl Boss5__IsAnimFinished
	cmp r0, #0
	beq _0217840A
	ldr r1, =Boss5__BossState_BiteRestStart
	ldr r0, =0x00000784
	str r1, [r4, r0]
_0217840A:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// rests with its head on the floor: the chance to hit it
NONMATCH_FUNC void Boss5__BossState_BiteRestStart(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_REST, TRUE);
work->state.timer = Boss5Stage__GetBiteRestTime(work->stage);
work->bossState   = Boss5__BossState_BiteRest;
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0xa
	mov r2, #1
	mov r4, r0
	bl Boss5__SetAnimation
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	bl Boss5Stage__GetBiteRestTime
	mov r1, #0xde
	lsl r1, r1, #2
	strh r0, [r4, r1]
	ldr r1, =Boss5__BossState_BiteRest
	ldr r0, =0x00000784
	str r1, [r4, r0]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits, then leaves or, with little floor left, attacks
NONMATCH_FUNC void Boss5__BossState_BiteRest(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->state.timer-- != 0)
    return;

if (work->stage->sea->size == 4)
{
    Boss5__Action_Devour(work);
    return;
}

work->bossState = Boss5__BossState_BiteLeave;
#else
    // clang-format off
	push {r3, lr}
	mov r2, #0xde
	lsl r2, r2, #2
	ldrh r3, [r0, r2]
	sub r1, r3, #1
	strh r1, [r0, r2]
	cmp r3, #0
	bne _0217846C
	sub r1, r2, #4
	ldr r1, [r0, r1]
	ldr r1, [r1, r2]
	ldr r1, [r1, r2]
	cmp r1, #4
	bne _02178466
	bl Boss5__Action_Devour
	pop {r3, pc}
_02178466:
	ldr r2, =Boss5__BossState_BiteLeave
	ldr r1, =0x00000784
	str r2, [r0, r1]
_0217846C:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// slips back into the water with a splash
NONMATCH_FUNC void Boss5__BossState_BiteLeave(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_SUBMERGE, FALSE);
Boss5__DisableCollider(0, work);

FXMatrix43 mtx;
Boss5__GetSplashMatrix(&mtx);
BossFX__CreateWhaleSplashB(BOSSFX3D_FLAG_NONE, mtx.nnMtx->m[3][0], mtx.nnMtx->m[3][1], mtx.nnMtx->m[3][2], (FXMatrix33 *)&mtx);
PlaySfxEx(work->sndHandles[0], -1, -1, -1, 0, 0xD4);
DisableSpatialVolume();
ProcessSpatialVoiceClip(work->sndHandles[0], &work->gameWork.objWork.position);
EnableSpatialVolume();
work->bossState = Boss5__BossState_BiteLeaveWait;
#else
    // clang-format off
	push {r4, lr}
	sub sp, #0x38
	mov r4, r0
	mov r1, #8
	mov r2, #0
	bl Boss5__SetAnimation
	mov r0, #0
	mov r1, r4
	bl Boss5__DisableCollider
	add r0, sp, #8
	bl Boss5__GetSplashMatrix
	add r0, sp, #8
	str r0, [sp]
	ldr r1, [sp, #0x2c]
	ldr r2, [sp, #0x30]
	ldr r3, [sp, #0x34]
	mov r0, #0
	bl BossFX__CreateWhaleSplashB
	mov r0, #0
	str r0, [sp]
	mov r1, #0xd4
	mov r0, #0xb2
	str r1, [sp, #4]
	sub r1, #0xd5
	lsl r0, r0, #4
	ldr r0, [r4, r0]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	mov r0, #0xb2
	lsl r0, r0, #4
	mov r1, r4
	ldr r0, [r4, r0]
	add r1, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	ldr r1, =Boss5__BossState_BiteLeaveWait
	ldr r0, =0x00000784
	str r1, [r4, r0]
	add sp, #0x38
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits for the dive
NONMATCH_FUNC void Boss5__BossState_BiteLeaveWait(Boss5 *work)
{
#ifdef NON_MATCHING
if (Boss5__IsAnimFinished(work))
    work->bossState = Boss5__BossState_BiteReturn;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl Boss5__IsAnimFinished
	cmp r0, #0
	beq _021784F6
	ldr r1, =Boss5__BossState_BiteReturn
	ldr r0, =0x00000784
	str r1, [r4, r0]
_021784F6:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// back where it came up, the cameras turn to the floor's end again
NONMATCH_FUNC void Boss5__BossState_BiteReturn(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_RETURN, FALSE);
work->gameWork.objWork.position = work->surfacePosition;

BossArenaCamera *camera = BossArena__GetCamera(1);
fx32 x                  = Boss5__GetSeaLevel(work->stage->sea);
BossArena__SetTracker1TargetPos(camera, x + 0x64000, TaskGetWork(sBoss5StageTask, Boss5Stage)->waterHeight + 0x50000, 0x64000);
BossArena__SetAmplitudeXZTarget(camera, 0x2BC000);
BossArena__SetAmplitudeYTarget(camera, 0);
BossArena__SetAngleTarget(camera, 0xD555);

camera = BossArena__GetCamera(2);
BossArena__SetAmplitudeXZTarget(camera, 0x2BC000);
BossArena__SetAngleTarget(camera, 0xD555);
work->bossState = Boss5__BossState_BiteReturnWait;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r1, #9
	mov r2, #0
	mov r5, r0
	bl Boss5__SetAnimation
	mov r0, #0x7f
	lsl r0, r0, #4
	add r3, r5, r0
	mov r2, r5
	ldmia r3!, {r0, r1}
	add r2, #0x44
	stmia r2!, {r0, r1}
	ldr r0, [r3, #0]
	str r0, [r2]
	mov r0, #1
	bl BossArena__GetCamera
	mov r4, r0
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r1, [r5, r0]
	add r0, r0, #4
	ldr r0, [r1, r0]
	bl Boss5__GetSeaLevel
	mov r6, r0
	ldr r0, =0x0217AFB8
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r3, #0x19
	lsl r3, r3, #0xe
	add r1, r6, r3
	mov r6, #0x39
	mov r2, r0
	lsl r6, r6, #4
	ldr r6, [r2, r6]
	mov r2, #5
	lsl r2, r2, #0x10
	mov r0, r4
	add r2, r6, r2
	bl BossArena__SetTracker1TargetPos
	mov r1, #0xaf
	mov r0, r4
	lsl r1, r1, #0xe
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r4
	mov r1, #0
	bl BossArena__SetAmplitudeYTarget
	ldr r1, =0x0000D555
	mov r0, r4
	bl BossArena__SetAngleTarget
	mov r0, #2
	bl BossArena__GetCamera
	mov r1, #0xaf
	lsl r1, r1, #0xe
	mov r4, r0
	bl BossArena__SetAmplitudeXZTarget
	ldr r1, =0x0000D555
	mov r0, r4
	bl BossArena__SetAngleTarget
	ldr r1, =Boss5__BossState_BiteReturnWait
	ldr r0, =0x00000784
	str r1, [r5, r0]
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits, then swims under the floor again
NONMATCH_FUNC void Boss5__BossState_BiteReturnWait(Boss5 *work)
{
#ifdef NON_MATCHING
if (Boss5__IsAnimFinished(work))
    work->bossState = Boss5__BossState_BiteHideStart;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl Boss5__IsAnimFinished
	cmp r0, #0
	beq _021785B6
	ldr r1, =Boss5__BossState_BiteHideStart
	ldr r0, =0x00000784
	str r1, [r4, r0]
_021785B6:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the swallowing jump: the wind-up
NONMATCH_FUNC void Boss5__BossState_DevourStart(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_DEVOUR_START, FALSE);
work->bossState = Boss5__BossState_DevourWait;
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0xe
	mov r2, #0
	mov r4, r0
	bl Boss5__SetAnimation
	ldr r1, =Boss5__BossState_DevourWait
	ldr r0, =0x00000784
	str r1, [r4, r0]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the swallowing jump: waits for the wind-up
NONMATCH_FUNC void Boss5__BossState_DevourWait(Boss5 *work)
{
#ifdef NON_MATCHING
if (Boss5__IsAnimFinished(work))
{
    work->bossState = Boss5__BossState_Devour;
    work->bossState(work);
}
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl Boss5__IsAnimFinished
	cmp r0, #0
	beq _021785F4
	ldr r0, =Boss5__BossState_Devour
	ldr r1, =0x00000784
	str r0, [r4, r1]
	ldr r1, [r4, r1]
	mov r0, r4
	blx r1
_021785F4:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// takes what is left of the floor, and the player with it
NONMATCH_FUNC void Boss5__BossState_Devour(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_DEVOUR, FALSE);
Boss5Sea__SetSize(work->stage->sea, 5);
Player__Action_Die(gPlayer);

FXMatrix43 mtx;
Boss5__GetSplashMatrix(&mtx);
BossFX__CreateWhaleSplashB(BOSSFX3D_FLAG_NONE, mtx.nnMtx->m[3][0], -(-TaskGetWork(sBoss5StageTask, Boss5Stage)->waterHeight + 0x3C000), mtx.nnMtx->m[3][2], (FXMatrix33 *)&mtx);
PlaySfxEx(NULL, -1, -1, -1, 0, 0xD6);
work->bossState = Boss5__BossState_DevourEnd;
#else
    // clang-format off
	push {r4, lr}
	sub sp, #0x38
	mov r1, #0xf
	mov r2, #0
	mov r4, r0
	bl Boss5__SetAnimation
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	add r0, r0, #4
	ldr r0, [r1, r0]
	mov r1, #5
	bl Boss5Sea__SetSize
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl Player__Action_Die
	add r0, sp, #8
	bl Boss5__GetSplashMatrix
	ldr r0, =0x0217AFB8
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r3, r0
	add r0, sp, #8
	str r0, [sp]
	mov r2, #0x39
	lsl r2, r2, #4
	ldr r2, [r3, r2]
	ldr r1, [sp, #0x2c]
	neg r3, r2
	mov r2, #0xf
	lsl r2, r2, #0xe
	add r2, r3, r2
	ldr r3, [sp, #0x34]
	mov r0, #0
	neg r2, r2
	bl BossFX__CreateWhaleSplashB
	mov r0, #0
	str r0, [sp]
	mov r1, #0xd6
	str r1, [sp, #4]
	sub r1, #0xd7
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r1, =Boss5__BossState_DevourEnd
	ldr r0, =0x00000784
	str r1, [r4, r0]
	add sp, #0x38
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the player is lost: nothing more to do
NONMATCH_FUNC void Boss5__BossState_DevourEnd(Boss5 *work)
{
#ifdef NON_MATCHING
UNUSED(work);
#else
    // clang-format off
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// hit on the head: rears up
NONMATCH_FUNC void Boss5__BossState_MouthRear(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_REAR_UP, FALSE);
work->gameWork.objWork.velocity.x = 0;
work->gameWork.objWork.velocity.y = 0;
work->gameWork.objWork.velocity.z = 0;
PlaySfxEx(work->sndHandles[0], -1, -1, -1, 0, 0xD2);
DisableSpatialVolume();
ProcessSpatialVoiceClip(work->sndHandles[0], &work->gameWork.objWork.position);
EnableSpatialVolume();
work->bossState = Boss5__BossState_MouthRearWait;
#else
    // clang-format off
	push {r4, lr}
	sub sp, #8
	mov r4, r0
	mov r1, #0xb
	mov r2, #0
	bl Boss5__SetAnimation
	mov r0, r4
	mov r1, #0
	add r0, #0x98
	str r1, [r0]
	mov r0, r4
	add r0, #0x9c
	str r1, [r0]
	mov r0, r4
	add r0, #0xa0
	str r1, [r0]
	str r1, [sp]
	mov r1, #0xd2
	mov r0, #0xb2
	str r1, [sp, #4]
	sub r1, #0xd3
	lsl r0, r0, #4
	ldr r0, [r4, r0]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	mov r0, #0xb2
	lsl r0, r0, #4
	mov r1, r4
	ldr r0, [r4, r0]
	add r1, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	ldr r1, =Boss5__BossState_MouthRearWait
	ldr r0, =0x00000784
	str r1, [r4, r0]
	add sp, #8
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits for the mouth to open
NONMATCH_FUNC void Boss5__BossState_MouthRearWait(Boss5 *work)
{
#ifdef NON_MATCHING
if (Boss5__IsAnimFinished(work))
    work->bossState = Boss5__BossState_MouthOpenStart;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl Boss5__IsAnimFinished
	cmp r0, #0
	beq _021786F6
	ldr r1, =Boss5__BossState_MouthOpenStart
	ldr r0, =0x00000784
	str r1, [r4, r0]
_021786F6:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// holds the mouth open: the way in
NONMATCH_FUNC void Boss5__BossState_MouthOpenStart(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_MOUTH_OPEN, TRUE);
Boss5__EnableCollider(2, work);
work->state.timer = Boss5Stage__GetMouthOpenTime(work->stage);
work->bossState   = Boss5__BossState_MouthOpen;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r1, #0xc
	mov r2, #1
	bl Boss5__SetAnimation
	mov r0, #2
	mov r1, r4
	bl Boss5__EnableCollider
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	bl Boss5Stage__GetMouthOpenTime
	mov r1, #0xde
	lsl r1, r1, #2
	strh r0, [r4, r1]
	ldr r1, =Boss5__BossState_MouthOpen
	ldr r0, =0x00000784
	str r1, [r4, r0]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits with the mouth open
NONMATCH_FUNC void Boss5__BossState_MouthOpen(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->state.timer-- != 0)
    return;

work->bossState = Boss5__BossState_MouthClose;
#else
    // clang-format off
	mov r1, #0xde
	lsl r1, r1, #2
	ldrh r3, [r0, r1]
	sub r2, r3, #1
	strh r2, [r0, r1]
	cmp r3, #0
	bne _02178748
	ldr r2, =Boss5__BossState_MouthClose
	ldr r1, =0x00000784
	str r2, [r0, r1]
_02178748:
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// shuts the mouth
NONMATCH_FUNC void Boss5__BossState_MouthClose(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_MOUTH_CLOSE, FALSE);
Boss5__DisableCollider(2, work);
PlaySfxEx(work->sndHandles[0], -1, -1, -1, 0, 0xD3);
DisableSpatialVolume();
ProcessSpatialVoiceClip(work->sndHandles[0], &work->gameWork.objWork.position);
EnableSpatialVolume();
work->bossState = Boss5__BossState_MouthCloseWait;
#else
    // clang-format off
	push {r4, lr}
	sub sp, #8
	mov r4, r0
	mov r1, #0xd
	mov r2, #0
	bl Boss5__SetAnimation
	mov r0, #2
	mov r1, r4
	bl Boss5__DisableCollider
	mov r0, #0
	str r0, [sp]
	mov r1, #0xd3
	mov r0, #0xb2
	str r1, [sp, #4]
	sub r1, #0xd4
	lsl r0, r0, #4
	ldr r0, [r4, r0]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	mov r0, #0xb2
	lsl r0, r0, #4
	mov r1, r4
	ldr r0, [r4, r0]
	add r1, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	ldr r1, =Boss5__BossState_MouthCloseWait
	ldr r0, =0x00000784
	str r1, [r4, r0]
	add sp, #8
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// then bites again, or swallows with little floor left
NONMATCH_FUNC void Boss5__BossState_MouthCloseWait(Boss5 *work)
{
#ifdef NON_MATCHING
if (!Boss5__IsAnimFinished(work))
    return;

if (work->stage->sea->size == 4)
{
    Boss5__Action_Devour(work);
    return;
}

Boss5__Action_BiteAgain(work);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl Boss5__IsAnimFinished
	cmp r0, #0
	beq _021787D8
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r2, [r4, r0]
	add r1, r0, #4
	ldr r1, [r2, r1]
	add r0, r0, #4
	ldr r0, [r1, r0]
	cmp r0, #4
	bne _021787D2
	mov r0, r4
	bl Boss5__Action_Devour
	pop {r4, pc}
_021787D2:
	mov r0, r4
	bl Boss5__Action_BiteAgain
_021787D8:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// hurt from inside: the clock stops
NONMATCH_FUNC void Boss5__BossState_HurtStart(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_HURT, TRUE);
playerGameStatus.flags &= ~PLAYERGAMESTATUS_FLAG_FREEZE_TIME;
work->bossState = Boss5__BossState_HurtWait;
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0x13
	mov r2, #1
	mov r4, r0
	bl Boss5__SetAnimation
	ldr r1, =playerGameStatus
	mov r0, #1
	ldr r2, [r1, #0]
	bic r2, r0
	str r2, [r1]
	ldr r1, =Boss5__BossState_HurtWait
	ldr r0, =0x00000784
	str r1, [r4, r0]
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// a second later, spits the player out
NONMATCH_FUNC void Boss5__BossState_HurtWait(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->state.timer++ > 60)
    Boss5__Action_CountdownEject(work);
#else
    // clang-format off
	push {r3, lr}
	mov r1, #0xde
	lsl r1, r1, #2
	ldrh r3, [r0, r1]
	add r2, r3, #1
	strh r2, [r0, r1]
	cmp r3, #0x3c
	bls _0217881C
	bl Boss5__Action_CountdownEject
_0217881C:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// swallowing: stops the clock, takes the controls and brings the cameras down
NONMATCH_FUNC void Boss5__BossState_EnterStart(Boss5 *work)
{
#ifdef NON_MATCHING
playerGameStatus.flags &= ~PLAYERGAMESTATUS_FLAG_FREEZE_TIME;
BossHelpers__Player__LockControl(gPlayer);

BossArenaCamera *camera = BossArena__GetCamera(1);
BossArena__SetAmplitudeYTarget(camera, -0x1E000);
BossArena__SetAngleTarget(camera, 0xD555);
BossArena__SetAngleTarget(BossArena__GetCamera(2), 0xD555);
work->bossState = Boss5__BossState_EnterWaitLand;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r1, =playerGameStatus
	mov r4, r0
	ldr r2, [r1, #0]
	mov r0, #1
	bic r2, r0
	ldr r0, =gPlayer
	str r2, [r1]
	ldr r0, [r0, #0]
	bl BossHelpers__Player__LockControl
	mov r0, #1
	bl BossArena__GetCamera
	ldr r1, =0xFFFE2000
	mov r5, r0
	bl BossArena__SetAmplitudeYTarget
	ldr r1, =0x0000D555
	mov r0, r5
	bl BossArena__SetAngleTarget
	mov r0, #2
	bl BossArena__GetCamera
	ldr r1, =0x0000D555
	bl BossArena__SetAngleTarget
	ldr r1, =Boss5__BossState_EnterWaitLand
	ldr r0, =0x00000784
	str r1, [r4, r0]
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits for the player to land
NONMATCH_FUNC void Boss5__BossState_EnterWaitLand(Boss5 *work)
{
#ifdef NON_MATCHING
if ((gPlayer->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) == 0)
    work->bossState = Boss5__BossState_EnterWait;
#else
    // clang-format off
	ldr r1, =gPlayer
	ldr r1, [r1, #0]
	ldr r2, [r1, #0x1c]
	mov r1, #0x10
	tst r1, r2
	bne _0217888A
	ldr r2, =Boss5__BossState_EnterWait
	ldr r1, =0x00000784
	str r2, [r0, r1]
_0217888A:
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits a second more
NONMATCH_FUNC void Boss5__BossState_EnterWait(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->state.swallow.timer++ > 60)
    work->bossState = Boss5__BossState_EnterFadeInit;
#else
    // clang-format off
	mov r1, #0xde
	lsl r1, r1, #2
	add r3, r0, r1
	ldrh r2, [r3, #2]
	add r1, r2, #1
	strh r1, [r3, #2]
	cmp r2, #0x3c
	bls _021788AE
	ldr r2, =Boss5__BossState_EnterFadeInit
	ldr r1, =0x00000784
	str r2, [r0, r1]
_021788AE:
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// sets both screens to fade out
NONMATCH_FUNC void Boss5__BossState_EnterFadeInit(Boss5 *work)
{
#ifdef NON_MATCHING
work->state.swallow.brightness = 30;
work->state.swallow.timer      = 0;
RenderCore_SetBlendBrightness(VOID_TO_INT(&GetSwapBuffer3DWork()->gfxControl[0].blendManager), GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, 0);
RenderCore_SetBlendBrightness(VOID_TO_INT(&GetSwapBuffer3DWork()->gfxControl[1].blendManager), GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, 0);
work->bossState = Boss5__BossState_EnterFadeOut;
work->bossState(work);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r0, #0xde
	lsl r0, r0, #2
	add r1, r4, r0
	mov r0, #0x1e
	strh r0, [r1]
	mov r0, #0
	strh r0, [r1, #2]
	bl GetSwapBuffer3DWork
	add r0, #0x20
	mov r1, #0xf
	mov r2, #0
	bl RenderCore_SetBlendBrightness
	bl GetSwapBuffer3DWork
	add r0, #0x7c
	mov r1, #0xf
	mov r2, #0
	bl RenderCore_SetBlendBrightness
	ldr r0, =Boss5__BossState_EnterFadeOut
	ldr r1, =0x00000784
	str r0, [r4, r1]
	ldr r1, [r4, r1]
	mov r0, r4
	blx r1
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the player runs into the mouth on its own while the screens go dark
NONMATCH_FUNC void Boss5__BossState_EnterFadeOut(Boss5 *work)
{
#ifdef NON_MATCHING
BOOL faded = FALSE;

if (--work->state.swallow.brightness < -16)
{
    work->state.swallow.brightness = -16;
    faded                          = TRUE;
}

if (work->state.swallow.brightness < 0)
{
    RenderCore_ChangeBlendBrightness(VOID_TO_INT(&GetSwapBuffer3DWork()->gfxControl[0].blendManager), work->state.swallow.brightness);
    RenderCore_ChangeBlendBrightness(VOID_TO_INT(&GetSwapBuffer3DWork()->gfxControl[1].blendManager), work->state.swallow.brightness);
}

gPlayer->inputKeyDown |= PAD_BUTTON_A | PAD_BUTTON_B | PAD_KEY_RIGHT;

if (work->state.swallow.timer++ != 0)
    gPlayer->inputKeyPress = 0;
else
    gPlayer->inputKeyPress = gPlayer->inputKeyDown;

if (faded)
    work->bossState = Boss5__BossState_EnterWarp;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r6, r0
	mov r0, #0xde
	lsl r0, r0, #2
	ldrsh r1, [r6, r0]
	add r4, r6, r0
	mov r5, #0
	sub r1, r1, #1
	strh r1, [r4]
	ldrsh r1, [r6, r0]
	mov r0, r5
	sub r0, #0x10
	cmp r1, r0
	bge _0217891E
	sub r5, #0x10
	strh r5, [r4]
	mov r5, #1
_0217891E:
	mov r0, #0
	ldrsh r7, [r4, r0]
	cmp r7, #0
	bge _02178940
	bl GetSwapBuffer3DWork
	add r0, #0x20
	mov r1, r7
	bl RenderCore_ChangeBlendBrightness
	bl GetSwapBuffer3DWork
	mov r1, #0
	ldrsh r1, [r4, r1]
	add r0, #0x7c
	bl RenderCore_ChangeBlendBrightness
_02178940:
	ldr r3, =gPlayer
	mov r2, #0x72
	ldr r0, [r3, #0]
	lsl r2, r2, #4
	ldrh r7, [r0, r2]
	mov r1, #0x13
	orr r1, r7
	strh r1, [r0, r2]
	ldrh r1, [r4, #2]
	add r0, r1, #1
	strh r0, [r4, #2]
	cmp r1, #0
	beq _02178964
	ldr r1, [r3, #0]
	mov r4, #0
	add r0, r2, #2
	strh r4, [r1, r0]
	b _0217896C
_02178964:
	ldr r3, [r3, #0]
	add r0, r2, #2
	ldrh r1, [r3, r2]
	strh r1, [r3, r0]
_0217896C:
	cmp r5, #0
	beq _02178976
	ldr r1, =Boss5__BossState_EnterWarp
	ldr r0, =0x00000784
	str r1, [r6, r0]
_02178976:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// inside: puts the player there, points the cameras at them and starts the countdown
NONMATCH_FUNC void Boss5__BossState_EnterWarp(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5Stage *stage = work->stage;

work->action = BOSS5_ACTION_ENTER;
playerGameStatus.flags |= PLAYERGAMESTATUS_FLAG_FREEZE_TIME;
BossHelpers__Player__UnlockControl(gPlayer);
BossPlayerHelpers_Action_TryBoss5Warp(gPlayer, 0x50000, 0x5AA000);
gPlayer->blinkTimer = 0;

BossArenaCamera *camera = BossArena__GetCamera(1);
BossArena__SetTracker1TargetWork(camera, 0, 0, 0);
BossArena__SetTracker1TargetPos(camera, work->gameWork.objWork.position.x + 0x32000, 0x12C000 - work->gameWork.objWork.position.y, work->gameWork.objWork.position.z);
BossArena__SetTracker1Speed(camera, 0x1000, 0);
BossArena__SetTracker1UseObj3D(camera, TRUE);
BossArena__UpdateTracker1TargetPos(camera);
BossArena__SetAmplitudeXZTarget(camera, 0x4B0000);
BossArena__SetAmplitudeXZSpeed(camera, 0x1000);
BossArena__ApplyAmplitudeXZTarget(camera);
BossArena__SetAmplitudeYTarget(camera, 0);
BossArena__SetAmplitudeYSpeed(camera, 0x1000);
BossArena__ApplyAmplitudeYTarget(camera);
BossArena__SetAngleTarget(camera, 0);
BossArena__SetAngleSpeed(camera, 0x1000);
BossArena__ApplyAngleTarget(camera);
BossArena__DoProcess();
BossArena__UpdateTracker1TargetPos(camera);
BossArena__UpdateTracker0TargetPos(camera);

// filled in but never given to a camera
ProjectionDisplayConfig config;
MI_CpuClear16(&config, sizeof(config));
config.fov = 0xE38;

camera = BossArena__GetCamera(2);
BossArena__SetTracker1Speed(camera, 0x1000, 0);
BossArena__SetTracker0Speed(camera, 0x1000, 0);
BossArena__SetAmplitudeXZSpeed(camera, 0x1000);
BossArena__SetAmplitudeYTarget(camera, 0);
BossArena__SetAmplitudeYSpeed(camera, 0x1000);
BossArena__SetAngleTarget(camera, 0);
BossArena__SetAngleSpeed(camera, 0x1000);

work->stage->sea->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
SetHUDActiveScreen(1);
stage->countdownStart = Boss5Stage__GetCountdownDuration(work->stage);
stage->countdown      = stage->countdownStart;
Boss5__InitCountdownSprites(stage);
Boss5Stage__UpdateNumberSprites(stage);
ChangeBossBGMVariant(TRUE);
work->state.swallow.brightness = -16;
work->bossState                = Boss5__BossState_EnterFadeInSub;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #0x20
	mov r5, r0
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r6, [r5, r0]
	ldr r0, =0x0000078C
	mov r1, #8
	str r1, [r5, r0]
	ldr r1, =playerGameStatus
	mov r0, #1
	ldr r2, [r1, #0]
	orr r0, r2
	str r0, [r1]
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl BossHelpers__Player__UnlockControl
	ldr r0, =gPlayer
	mov r1, #5
	ldr r0, [r0, #0]
	ldr r2, =0x005AA000
	lsl r1, r1, #0x10
	bl BossPlayerHelpers_Action_TryBoss5Warp
	ldr r0, =gPlayer
	mov r2, #0
	ldr r1, [r0, #0]
	ldr r0, =0x00000682
	strh r2, [r1, r0]
	mov r0, #1
	bl BossArena__GetCamera
	mov r1, #0
	mov r2, r1
	mov r3, r1
	mov r4, r0
	bl BossArena__SetTracker1TargetWork
	mov r1, #0x32
	ldr r2, [r5, #0x44]
	lsl r1, r1, #0xc
	add r1, r2, r1
	mov r2, #0x4b
	ldr r3, [r5, #0x48]
	lsl r2, r2, #0xe
	sub r2, r2, r3
	ldr r3, [r5, #0x4c]
	mov r0, r4
	bl BossArena__SetTracker1TargetPos
	mov r1, #1
	mov r0, r4
	lsl r1, r1, #0xc
	mov r2, #0
	bl BossArena__SetTracker1Speed
	mov r0, r4
	mov r1, #1
	bl BossArena__SetTracker1UseObj3D
	mov r0, r4
	bl BossArena__UpdateTracker1TargetPos
	mov r1, #0x4b
	mov r0, r4
	lsl r1, r1, #0x10
	bl BossArena__SetAmplitudeXZTarget
	mov r1, #1
	mov r0, r4
	lsl r1, r1, #0xc
	bl BossArena__SetAmplitudeXZSpeed
	mov r0, r4
	bl BossArena__ApplyAmplitudeXZTarget
	mov r0, r4
	mov r1, #0
	bl BossArena__SetAmplitudeYTarget
	mov r1, #1
	mov r0, r4
	lsl r1, r1, #0xc
	bl BossArena__SetAmplitudeYSpeed
	mov r0, r4
	bl BossArena__ApplyAmplitudeYTarget
	mov r0, r4
	mov r1, #0
	bl BossArena__SetAngleTarget
	mov r1, #1
	mov r0, r4
	lsl r1, r1, #0xc
	bl BossArena__SetAngleSpeed
	mov r0, r4
	bl BossArena__ApplyAngleTarget
	bl BossArena__DoProcess
	mov r0, r4
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r4
	bl BossArena__UpdateTracker0TargetPos
	mov r0, #0
	add r1, sp, #0
	mov r2, #0x20
	bl MIi_CpuClear16
	ldr r1, =0x00000E38
	add r0, sp, #0
	strh r1, [r0]
	mov r1, #1
	lsl r1, r1, #0xc
	lsl r0, r1, #0xb
	str r0, [sp, #8]
	ldr r0, =0x00001555
	str r1, [sp, #4]
	str r0, [sp, #0xc]
	mov r0, #2
	str r1, [sp, #0x10]
	bl BossArena__GetCamera
	mov r1, #1
	lsl r1, r1, #0xc
	mov r2, #0
	mov r4, r0
	bl BossArena__SetTracker1Speed
	mov r1, #1
	mov r0, r4
	lsl r1, r1, #0xc
	mov r2, #0
	bl BossArena__SetTracker0Speed
	mov r1, #1
	mov r0, r4
	lsl r1, r1, #0xc
	bl BossArena__SetAmplitudeXZSpeed
	mov r0, r4
	mov r1, #0
	bl BossArena__SetAmplitudeYTarget
	mov r1, #1
	mov r0, r4
	lsl r1, r1, #0xc
	bl BossArena__SetAmplitudeYSpeed
	mov r0, r4
	mov r1, #0
	bl BossArena__SetAngleTarget
	mov r1, #1
	mov r0, r4
	lsl r1, r1, #0xc
	bl BossArena__SetAngleSpeed
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r1, [r5, r0]
	add r0, r0, #4
	ldr r2, [r1, r0]
	mov r0, #0x20
	ldr r1, [r2, #0x20]
	orr r0, r1
	str r0, [r2, #0x20]
	mov r0, #1
	bl SetHUDActiveScreen
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r0, [r5, r0]
	bl Boss5Stage__GetCountdownDuration
	ldr r1, =0x00000402
	strh r0, [r6, r1]
	ldrh r2, [r6, r1]
	add r0, r1, #2
	strh r2, [r6, r0]
	mov r0, r6
	bl Boss5__InitCountdownSprites
	mov r0, r6
	bl Boss5Stage__UpdateNumberSprites
	mov r0, #1
	bl ChangeBossBGMVariant
	mov r1, #0xf
	mov r0, #0xde
	mvn r1, r1
	lsl r0, r0, #2
	strh r1, [r5, r0]
	ldr r1, =Boss5__BossState_EnterFadeInSub
	ldr r0, =0x00000784
	str r1, [r5, r0]
	add sp, #0x20
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// fades the second screen in
NONMATCH_FUNC void Boss5__BossState_EnterFadeInSub(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->state.swallow.brightness < 0)
    work->state.swallow.brightness++;

RenderCore_ChangeBlendBrightness(VOID_TO_INT(&GetSwapBuffer3DWork()->gfxControl[1].blendManager), work->state.swallow.brightness);

if (work->state.swallow.brightness == 0)
    work->bossState = Boss5__BossState_EnterFadeInInit;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	mov r0, #0xde
	lsl r0, r0, #2
	add r4, r5, r0
	ldrsh r0, [r5, r0]
	cmp r0, #0
	bge _02178B58
	add r0, r0, #1
	strh r0, [r4]
_02178B58:
	bl GetSwapBuffer3DWork
	mov r1, #0
	ldrsh r1, [r4, r1]
	add r0, #0x7c
	bl RenderCore_ChangeBlendBrightness
	mov r0, #0
	ldrsh r0, [r4, r0]
	cmp r0, #0
	bne _02178B74
	ldr r1, =Boss5__BossState_EnterFadeInInit
	ldr r0, =0x00000784
	str r1, [r5, r0]
_02178B74:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// gets the first screen ready to fade in
NONMATCH_FUNC void Boss5__BossState_EnterFadeInInit(Boss5 *work)
{
#ifdef NON_MATCHING
BossHelpers__InitBoss5Blending(1);
work->state.swallow.timer      = 0;
work->state.swallow.brightness = -16;
work->bossState                = Boss5__BossState_EnterFadeInMain;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	mov r0, #0xde
	lsl r0, r0, #2
	add r4, r5, r0
	mov r0, #1
	bl BossHelpers__InitBoss5Blending
	mov r1, #0
	mov r0, #0xde
	strh r1, [r4, #2]
	sub r1, #0x10
	lsl r0, r0, #2
	strh r1, [r5, r0]
	ldr r1, =Boss5__BossState_EnterFadeInMain
	ldr r0, =0x00000784
	str r1, [r5, r0]
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// half a second later, fades the first screen in and the fight inside begins
NONMATCH_FUNC void Boss5__BossState_EnterFadeInMain(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->state.swallow.timer++ <= 30)
    return;

if (work->state.swallow.brightness < 0)
    work->state.swallow.brightness++;

RenderCore_ChangeBlendBrightness(VOID_TO_INT(&GetSwapBuffer3DWork()->gfxControl[0].blendManager), work->state.swallow.brightness);

if (work->state.swallow.brightness != 0)
    return;

BossHelpers__InitBoss5Blending(0);
Boss5__Action_InsideBody(work);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	mov r0, #0xde
	lsl r0, r0, #2
	add r4, r5, r0
	ldrh r1, [r4, #2]
	add r0, r1, #1
	strh r0, [r4, #2]
	cmp r1, #0x1e
	bls _02178BEC
	mov r0, #0
	ldrsh r0, [r4, r0]
	cmp r0, #0
	bge _02178BCC
	add r0, r0, #1
	strh r0, [r4]
_02178BCC:
	bl GetSwapBuffer3DWork
	mov r1, #0
	ldrsh r1, [r4, r1]
	add r0, #0x20
	bl RenderCore_ChangeBlendBrightness
	mov r0, #0
	ldrsh r1, [r4, r0]
	cmp r1, #0
	bne _02178BEC
	bl BossHelpers__InitBoss5Blending
	mov r0, r5
	bl Boss5__Action_InsideBody
_02178BEC:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the fight inside: start at once
NONMATCH_FUNC void Boss5__BossState_InsideStart(Boss5 *work)
{
#ifdef NON_MATCHING
work->bossState = Boss5__BossState_InsideCountdown;
work->bossState(work);
#else
    // clang-format off
	push {r3, lr}
	ldr r2, =Boss5__BossState_InsideCountdown
	ldr r1, =0x00000784
	str r2, [r0, r1]
	ldr r1, [r0, r1]
	blx r1
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// counts down; in the last ten seconds the whale heaves in step with the clock
NONMATCH_FUNC void Boss5__BossState_InsideCountdown(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5Stage *stage = work->stage;

if (stage->countdown != 0)
    stage->countdown--;

if (stage->countdown == 0)
{
    Boss5__SetAnimation(work, BOSS5_ANIM_TIME_UP, TRUE);
    Boss5__Action_CountdownEject(work);
    return;
}

if (stage->countdown < 600)
{
    if (work->animID != BOSS5_ANIM_HEAVE)
        Boss5__SetAnimation(work, BOSS5_ANIM_HEAVE, FALSE);

    fx32 speed = FX_Div(NNS_G3dAnmObjGetNumFrame(work->aniBody.ani.currentAnimObj[B3D_ANIM_JOINT_ANIM]), stage->countdown << 12);
    fx32 frame = MultiplyFX((600 - stage->countdown) << 12, speed);
    for (s32 i = 0; i < 5; i++)
    {
        if (work->aniBody.ani.currentAnimObj[i] != NULL)
            work->aniBody.ani.currentAnimObj[i]->frame = frame;
    }

    Boss5Stage__StartWarningLight(stage);
}
else
{
    if (work->animID != BOSS5_ANIM_MOUTH_OPEN)
        Boss5__SetAnimation(work, BOSS5_ANIM_MOUTH_OPEN, TRUE);

    Boss5Stage__StopWarningLight(stage);
}
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r1, #0xdd
	mov r4, r0
	lsl r1, r1, #2
	mov r0, r1
	ldr r5, [r4, r1]
	add r0, #0x90
	ldrh r0, [r5, r0]
	cmp r0, #0
	beq _02178C28
	mov r0, r1
	add r0, #0x90
	ldrh r0, [r5, r0]
	add r1, #0x90
	sub r0, r0, #1
	strh r0, [r5, r1]
_02178C28:
	ldr r0, =0x00000404
	ldrh r1, [r5, r0]
	cmp r1, #0
	bne _02178C42
	mov r0, r4
	mov r1, #0x11
	mov r2, #1
	bl Boss5__SetAnimation
	mov r0, r4
	bl Boss5__Action_CountdownEject
	pop {r3, r4, r5, pc}
_02178C42:
	mov r0, #0x96
	lsl r0, r0, #2
	cmp r1, r0
	ldr r0, =0x00000B1C
	bhs _02178CB0
	ldr r0, [r4, r0]
	cmp r0, #0x10
	beq _02178C5C
	mov r0, r4
	mov r1, #0x10
	mov r2, #0
	bl Boss5__SetAnimation
_02178C5C:
	ldr r0, =0x00000A84
	ldr r1, =0x00000404
	ldr r0, [r4, r0]
	ldrh r1, [r5, r1]
	ldr r0, [r0, #8]
	ldrh r0, [r0, #4]
	lsl r1, r1, #0xc
	lsl r0, r0, #0xc
	bl FX_Div
	mov r2, r0
	ldr r0, =0x00000404
	asr r3, r2, #0x1f
	ldrh r1, [r5, r0]
	mov r0, #0x96
	lsl r0, r0, #2
	sub r0, r0, r1
	lsl r0, r0, #0xc
	asr r1, r0, #0x1f
	bl _ull_mul
	mov r3, #2
	mov r2, #0
	lsl r3, r3, #0xa
	add r3, r0, r3
	adc r1, r2
	lsl r0, r1, #0x14
	lsr r3, r3, #0xc
	orr r3, r0
	ldr r0, =0x00000A84
_02178C98:
	ldr r1, [r4, r0]
	cmp r1, #0
	beq _02178CA0
	str r3, [r1]
_02178CA0:
	add r2, r2, #1
	add r4, r4, #4
	cmp r2, #5
	blt _02178C98
	mov r0, r5
	bl Boss5Stage__StartWarningLight
	pop {r3, r4, r5, pc}
_02178CB0:
	ldr r0, [r4, r0]
	cmp r0, #0xc
	beq _02178CC0
	mov r0, r4
	mov r1, #0xc
	mov r2, #1
	bl Boss5__SetAnimation
_02178CC0:
	mov r0, r5
	bl Boss5Stage__StopWarningLight
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// spitting out: the wave comes
NONMATCH_FUNC void Boss5__BossState_EjectStart(Boss5 *work)
{
#ifdef NON_MATCHING
work->state.eject.tsunami = Boss5Tsunami__Create();
PlaySfxEx(NULL, -1, -1, -1, 0, 0xDE);
work->state.eject.timer = 0;
work->bossState         = Boss5__BossState_EjectWaitWave;
work->bossState(work);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #8
	mov r5, r0
	mov r0, #0xde
	lsl r0, r0, #2
	add r4, r5, r0
	bl Boss5Tsunami__Create
	mov r1, #0xde
	lsl r1, r1, #2
	str r0, [r5, r1]
	mov r0, #0
	str r0, [sp]
	mov r1, #0xde
	str r1, [sp, #4]
	sub r1, #0xdf
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r0, #0
	strh r0, [r4, #6]
	ldr r0, =Boss5__BossState_EjectWaitWave
	ldr r1, =0x00000784
	str r0, [r5, r1]
	ldr r1, [r5, r1]
	mov r0, r5
	blx r1
	add sp, #8
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits for the wave
NONMATCH_FUNC void Boss5__BossState_EjectWaitWave(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->state.eject.timer++ > 90)
    work->bossState = Boss5__BossState_EjectHit;
#else
    // clang-format off
	mov r1, #0xde
	lsl r1, r1, #2
	add r3, r0, r1
	ldrh r2, [r3, #6]
	add r1, r2, #1
	strh r1, [r3, #6]
	cmp r2, #0x5a
	bls _02178D2E
	ldr r2, =Boss5__BossState_EjectHit
	ldr r1, =0x00000784
	str r2, [r0, r1]
_02178D2E:
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the wave knocks the player off their feet
NONMATCH_FUNC void Boss5__BossState_EjectHit(Boss5 *work)
{
#ifdef NON_MATCHING
if (!BossHelpers__Player__IsAlive(gPlayer))
    return;

playerGameStatus.flags &= ~PLAYERGAMESTATUS_FLAG_FREEZE_TIME;
Player__Action_Intangible(gPlayer);
Player__ChangeAction(gPlayer, PLAYER_ACTION_HURT_KNOCKBACK);
BossHelpers__Player__LockControl(gPlayer);
RenderCore_SetBlendBrightness(VOID_TO_INT(&GetSwapBuffer3DWork()->gfxControl[1].blendManager), GX_PLANEMASK_ALL, 0);
work->state.eject.timer      = 0;
work->state.eject.brightness = 0;
work->bossState              = Boss5__BossState_EjectCarry;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	mov r0, #0xde
	lsl r0, r0, #2
	add r4, r5, r0
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl BossHelpers__Player__IsAlive
	cmp r0, #0
	beq _02178D8C
	ldr r1, =playerGameStatus
	mov r0, #1
	ldr r2, [r1, #0]
	bic r2, r0
	ldr r0, =gPlayer
	str r2, [r1]
	ldr r0, [r0, #0]
	bl Player__Action_Intangible
	ldr r0, =gPlayer
	mov r1, #0xe
	ldr r0, [r0, #0]
	bl Player__ChangeAction
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl BossHelpers__Player__LockControl
	bl GetSwapBuffer3DWork
	add r0, #0x7c
	mov r1, #0x1f
	mov r2, #0
	bl RenderCore_SetBlendBrightness
	mov r0, #0
	strh r0, [r4, #6]
	strh r0, [r4, #4]
	ldr r1, =Boss5__BossState_EjectCarry
	ldr r0, =0x00000784
	str r1, [r5, r0]
_02178D8C:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// carries the player off while the second screen fades out
NONMATCH_FUNC void Boss5__BossState_EjectCarry(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->state.eject.timer++ > 30)
{
    if (work->state.eject.brightness > -16)
    {
        work->state.eject.brightness--;
        RenderCore_ChangeBlendBrightness(VOID_TO_INT(&GetSwapBuffer3DWork()->gfxControl[1].blendManager), work->state.eject.brightness);
    }
}

gPlayer->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING;
gPlayer->objWork.velocity.x = -0x2000;
gPlayer->objWork.velocity.y = -0x2000;

if (work->state.eject.brightness == -16)
    work->bossState = Boss5__BossState_EjectDarkStart;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	mov r0, #0xde
	lsl r0, r0, #2
	add r4, r5, r0
	ldrh r1, [r4, #6]
	add r0, r1, #1
	strh r0, [r4, #6]
	cmp r1, #0x1e
	bls _02178DD0
	mov r0, #4
	ldrsh r1, [r4, r0]
	sub r0, #0x14
	cmp r1, r0
	ble _02178DD0
	sub r0, r1, #1
	strh r0, [r4, #4]
	bl GetSwapBuffer3DWork
	mov r1, #4
	ldrsh r1, [r4, r1]
	add r0, #0x7c
	bl RenderCore_ChangeBlendBrightness
_02178DD0:
	ldr r1, =gPlayer
	mov r0, #0x10
	ldr r3, [r1, #0]
	ldr r2, [r3, #0x1c]
	orr r0, r2
	str r0, [r3, #0x1c]
	ldr r0, [r1, #0]
	ldr r2, =0xFFFFE000
	add r0, #0x98
	str r2, [r0]
	ldr r0, [r1, #0]
	add r0, #0x9c
	str r2, [r0]
	mov r0, #4
	ldrsh r1, [r4, r0]
	sub r0, #0x14
	cmp r1, r0
	bne _02178DFA
	ldr r1, =Boss5__BossState_EjectDarkStart
	ldr r0, =0x00000784
	str r1, [r5, r0]
_02178DFA:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// gives the HUD back to the first screen
NONMATCH_FUNC void Boss5__BossState_EjectDarkStart(Boss5 *work)
{
#ifdef NON_MATCHING
SetHUDActiveScreen(0);
work->state.eject.timer = 0;
work->bossState         = Boss5__BossState_EjectDark;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r0, #0
	bl SetHUDActiveScreen
	ldr r0, =0x0000037E
	mov r1, #0
	strh r1, [r4, r0]
	ldr r1, =Boss5__BossState_EjectDark
	ldr r0, =0x00000784
	str r1, [r4, r0]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits a second in the dark
NONMATCH_FUNC void Boss5__BossState_EjectDark(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->state.eject.timer++ > 60)
    work->bossState = Boss5__BossState_EjectSpout;
#else
    // clang-format off
	mov r1, #0xde
	lsl r1, r1, #2
	add r3, r0, r1
	ldrh r2, [r3, #6]
	add r1, r2, #1
	strh r1, [r3, #6]
	cmp r2, #0x3c
	bls _02178E46
	ldr r2, =Boss5__BossState_EjectSpout
	ldr r1, =0x00000784
	str r2, [r0, r1]
_02178E46:
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// outside again: the whale spouts the player out and the insides are reset
NONMATCH_FUNC void Boss5__BossState_EjectSpout(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5Stage *stage = work->stage;

gPlayer->objWork.position.x = work->gameWork.objWork.position.x - 0x3C000;
gPlayer->objWork.position.y = work->gameWork.objWork.position.y - 0x172000;
gPlayer->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_LIMIT_MAP_BOUNDS;

stage->countdown      = 0;
stage->countdownStart = stage->countdown;
Boss5__ReleaseCountdownSprites(stage);

if (work->animID == BOSS5_ANIM_HURT)
    Boss5__SetAnimation(work, BOSS5_ANIM_HURT_SPOUT, FALSE);
else
    Boss5__SetAnimation(work, BOSS5_ANIM_MOUTH_CLOSE, FALSE);

BossFX__CreateWhaleSpout(BOSSFX2D_FLAG_NONE, work->gameWork.objWork.position.x - 0x3C000, work->gameWork.objWork.position.y - 0x140000, work->gameWork.objWork.position.z);
PlaySfxEx(NULL, -1, -1, -1, 0, 0xDF);
work->state.eject.tsunami->objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
Boss5Stage__ResetLifeSupports();
Boss5Stage__StopWarningLight(stage);

if (work->stage->health > 10)
    ChangeBossBGMVariant(FALSE);

work->state.eject.timer = 0;
work->bossState         = Boss5__BossState_EjectFly;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #8
	mov r5, r0
	mov r0, #0xdd
	lsl r0, r0, #2
	add r1, r0, #4
	add r6, r5, r1
	mov r1, #0xf
	ldr r2, [r5, #0x44]
	lsl r1, r1, #0xe
	sub r3, r2, r1
	ldr r2, =gPlayer
	ldr r4, [r5, r0]
	ldr r1, [r2, #0]
	str r3, [r1, #0x44]
	ldr r3, [r5, #0x48]
	ldr r1, =0x00172000
	sub r3, r3, r1
	ldr r1, [r2, #0]
	str r3, [r1, #0x48]
	ldr r1, [r2, #0]
	ldr r2, =0xFFF7FFFF
	ldr r3, [r1, #0x1c]
	and r2, r3
	str r2, [r1, #0x1c]
	mov r1, r0
	mov r2, #0
	add r1, #0x90
	strh r2, [r4, r1]
	mov r1, r0
	add r1, #0x90
	ldrh r1, [r4, r1]
	add r0, #0x8e
	strh r1, [r4, r0]
	mov r0, r4
	bl Boss5__ReleaseCountdownSprites
	ldr r0, =0x00000B1C
	ldr r0, [r5, r0]
	cmp r0, #0x13
	bne _02178EAE
	mov r0, r5
	mov r1, #0x14
	mov r2, #0
	bl Boss5__SetAnimation
	b _02178EB8
_02178EAE:
	mov r0, r5
	mov r1, #0xd
	mov r2, #0
	bl Boss5__SetAnimation
_02178EB8:
	mov r1, #0xf
	ldr r2, [r5, #0x44]
	lsl r1, r1, #0xe
	sub r1, r2, r1
	mov r2, #5
	ldr r3, [r5, #0x48]
	lsl r2, r2, #0x12
	sub r2, r3, r2
	ldr r3, [r5, #0x4c]
	mov r0, #0
	bl BossFX__CreateWhaleSpout
	mov r0, #0
	str r0, [sp]
	mov r1, #0xdf
	str r1, [sp, #4]
	sub r1, #0xe0
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r2, [r6, #0]
	mov r0, #8
	ldr r1, [r2, #0x18]
	orr r0, r1
	str r0, [r2, #0x18]
	bl Boss5Stage__ResetLifeSupports
	mov r0, r4
	bl Boss5Stage__StopWarningLight
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r1, [r5, r0]
	add r0, #0x18
	ldrsh r0, [r1, r0]
	cmp r0, #0xa
	ble _02178F0A
	mov r0, #0
	bl ChangeBossBGMVariant
_02178F0A:
	mov r0, #0
	strh r0, [r6, #6]
	ldr r1, =Boss5__BossState_EjectFly
	ldr r0, =0x00000784
	str r1, [r5, r0]
	add sp, #8
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the player flies back over the floor; once landed the fight goes on
NONMATCH_FUNC void Boss5__BossState_EjectFly(Boss5 *work)
{
#ifdef NON_MATCHING
fx32 middle = Boss5__GetSeaLevel(work->stage->sea);

if (work->state.eject.timer == 60)
{
    BossArenaCamera *camera = BossArena__GetCamera(1);
    BossArena__SetTracker1TargetWork(camera, &gPlayer->objWork, &gPlayer->objWork, &gPlayer->objWork);
    BossArena__SetTracker1UseObj3D(camera, TRUE);
    BossArena__SetTracker1Speed(camera, 0x400, 0);
    BossArena__SetTracker0Speed(camera, 0x400, 0);
    BossArena__SetAmplitudeXZTarget(camera, 0x12C000);
    BossArena__SetAmplitudeXZSpeed(camera, 0xCC);
    BossArena__SetAmplitudeYTarget(camera, 0x1E000);
    BossArena__SetAmplitudeYSpeed(camera, 0xCC);
}

if (gPlayer->objWork.position.y > -0x320000)
{
    gPlayer->objWork.velocity.y = -0xC000;
}
else
{
    gPlayer->objWork.velocity.y = 0;
    gPlayer->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
}

gPlayer->objWork.velocity.x = middle < gPlayer->objWork.position.x ? -0x4000 : 0;

if (gPlayer->objWork.velocity.x == 0 && gPlayer->objWork.velocity.y == 0 && work->state.eject.timer > 180)
{
    work->action = BOSS5_ACTION_LANDED;

    BossArenaCamera *camera = BossArena__GetCamera(2);
    Boss5__SetupSubCamera(work);
    BossArena__UpdateTracker1TargetPos(camera);
    BossArena__ApplyAmplitudeXZTarget(camera);
    BossArena__ApplyAmplitudeYTarget(camera);
    BossArena__ApplyAngleTarget(camera);
    BossArena__DoProcess();
    BossArena__UpdateTracker1TargetPos(camera);
    BossArena__UpdateTracker0TargetPos(camera);
    Player__RemoveCollideEvent(gPlayer);
    Player__OnGroundIdle(gPlayer);
    gPlayer->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    work->stage->sea->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

    if (work->stage->health <= 10)
        Boss5__Action_Stun(work);
    else
        work->bossState = Boss5__BossState_EjectHide;
}

work->state.eject.timer++;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r1, #0xde
	lsl r1, r1, #2
	mov r5, r0
	sub r0, r1, #4
	ldr r0, [r5, r0]
	add r4, r5, r1
	ldr r0, [r0, r1]
	bl Boss5__GetSeaLevel
	mov r7, r0
	ldrh r0, [r4, #6]
	cmp r0, #0x3c
	bne _02178FA4
	mov r0, #1
	bl BossArena__GetCamera
	ldr r1, =gPlayer
	mov r6, r0
	ldr r1, [r1, #0]
	mov r2, r1
	mov r3, r1
	bl BossArena__SetTracker1TargetWork
	mov r0, r6
	mov r1, #1
	bl BossArena__SetTracker1UseObj3D
	mov r1, #1
	mov r0, r6
	lsl r1, r1, #0xa
	mov r2, #0
	bl BossArena__SetTracker1Speed
	mov r1, #1
	mov r0, r6
	lsl r1, r1, #0xa
	mov r2, #0
	bl BossArena__SetTracker0Speed
	mov r1, #0x4b
	mov r0, r6
	lsl r1, r1, #0xe
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r6
	mov r1, #0xcc
	bl BossArena__SetAmplitudeXZSpeed
	mov r1, #0x1e
	mov r0, r6
	lsl r1, r1, #0xc
	bl BossArena__SetAmplitudeYTarget
	mov r0, r6
	mov r1, #0xcc
	bl BossArena__SetAmplitudeYSpeed
_02178FA4:
	ldr r2, =gPlayer
	ldr r1, =0xFFCE0000
	ldr r0, [r2, #0]
	ldr r3, [r0, #0x48]
	cmp r3, r1
	ble _02178FB8
	ldr r1, =0xFFFF4000
	add r0, #0x9c
	str r1, [r0]
	b _02178FC8
_02178FB8:
	mov r1, #0
	add r0, #0x9c
	str r1, [r0]
	ldr r2, [r2, #0]
	mov r0, #0x80
	ldr r1, [r2, #0x1c]
	bic r1, r0
	str r1, [r2, #0x1c]
_02178FC8:
	ldr r0, =gPlayer
	ldr r1, [r0, #0]
	ldr r0, [r1, #0x44]
	cmp r7, r0
	bge _02178FD6
	ldr r0, =0xFFFFC000
	b _02178FD8
_02178FD6:
	mov r0, #0
_02178FD8:
	add r1, #0x98
	str r0, [r1]
	ldr r0, =gPlayer
	ldr r1, [r0, #0]
	mov r0, r1
	add r0, #0x98
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0217907A
	add r1, #0x9c
	ldr r0, [r1, #0]
	cmp r0, #0
	bne _0217907A
	ldrh r0, [r4, #6]
	cmp r0, #0xb4
	bls _0217907A
	ldr r0, =0x0000078C
	mov r1, #0xb
	str r1, [r5, r0]
	mov r0, #2
	bl BossArena__GetCamera
	mov r6, r0
	mov r0, r5
	bl Boss5__SetupSubCamera
	mov r0, r6
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r6
	bl BossArena__ApplyAmplitudeXZTarget
	mov r0, r6
	bl BossArena__ApplyAmplitudeYTarget
	mov r0, r6
	bl BossArena__ApplyAngleTarget
	bl BossArena__DoProcess
	mov r0, r6
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r6
	bl BossArena__UpdateTracker0TargetPos
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl Player__RemoveCollideEvent
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl Player__OnGroundIdle
	ldr r0, =gPlayer
	ldr r2, [r0, #0]
	mov r0, #0x80
	ldr r1, [r2, #0x1c]
	orr r0, r1
	mov r1, #0xdd
	lsl r1, r1, #2
	str r0, [r2, #0x1c]
	ldr r2, [r5, r1]
	add r0, r1, #4
	ldr r3, [r2, r0]
	mov r0, #0x20
	ldr r2, [r3, #0x20]
	bic r2, r0
	str r2, [r3, #0x20]
	ldr r0, [r5, r1]
	add r1, #0x18
	ldrsh r0, [r0, r1]
	cmp r0, #0xa
	bgt _02179074
	mov r0, r5
	bl Boss5__Action_Stun
	b _0217907A
_02179074:
	ldr r1, =Boss5__BossState_EjectHide
	ldr r0, =0x00000784
	str r1, [r5, r0]
_0217907A:
	ldrh r0, [r4, #6]
	add r0, r0, #1
	strh r0, [r4, #6]
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// hides the whale if there is floor to bite again
NONMATCH_FUNC void Boss5__BossState_EjectHide(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->stage->sea->size != 4)
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;

work->state.eject.brightness = -16;
work->bossState              = Boss5__BossState_EjectLand;
#else
    // clang-format off
	mov r3, #0xde
	lsl r3, r3, #2
	sub r2, r3, #4
	ldr r2, [r0, r2]
	add r1, r0, r3
	ldr r2, [r2, r3]
	ldr r2, [r2, r3]
	cmp r2, #4
	beq _021790BA
	ldr r3, [r0, #0x20]
	mov r2, #0x20
	orr r2, r3
	str r2, [r0, #0x20]
_021790BA:
	mov r2, #0xf
	mvn r2, r2
	strh r2, [r1, #4]
	ldr r2, =Boss5__BossState_EjectLand
	ldr r1, =0x00000784
	str r2, [r0, r1]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// fades the second screen in until the player lands
NONMATCH_FUNC void Boss5__BossState_EjectLand(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->state.eject.brightness < 0)
{
    work->state.eject.brightness++;
    RenderCore_ChangeBlendBrightness(VOID_TO_INT(&GetSwapBuffer3DWork()->gfxControl[1].blendManager), work->state.eject.brightness);
}
else
{
    BossHelpers__InitBoss5Blending(1);
}

if (gPlayer->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR)
    work->bossState = Boss5__BossState_EjectResume;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	mov r0, #0xde
	lsl r0, r0, #2
	add r4, r5, r0
	mov r0, #4
	ldrsh r0, [r4, r0]
	cmp r0, #0
	bge _021790F6
	add r0, r0, #1
	strh r0, [r4, #4]
	bl GetSwapBuffer3DWork
	mov r1, #4
	ldrsh r1, [r4, r1]
	add r0, #0x7c
	bl RenderCore_ChangeBlendBrightness
	b _021790FC
_021790F6:
	mov r0, #1
	bl BossHelpers__InitBoss5Blending
_021790FC:
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	ldr r1, [r0, #0x1c]
	mov r0, #1
	tst r0, r1
	beq _0217910E
	ldr r1, =Boss5__BossState_EjectResume
	ldr r0, =0x00000784
	str r1, [r5, r0]
_0217910E:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// hands the controls back; the whale comes up again, or swallows with little floor left
NONMATCH_FUNC void Boss5__BossState_EjectResume(Boss5 *work)
{
#ifdef NON_MATCHING
BossHelpers__Player__UnlockControl(gPlayer);
gPlayer->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_LIMIT_MAP_BOUNDS;
playerGameStatus.flags |= PLAYERGAMESTATUS_FLAG_FREEZE_TIME;

Boss5Stage *stage = work->stage;
if (stage->sea->size != 4)
{
    work->gameWork.objWork.position = stage->gameWork.objWork.position;
    work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    Boss5__SetAnimation(work, BOSS5_ANIM_SURFACE, FALSE);
}
else
{
    Boss5__Action_Devour(work);
    return;
}

work->state.eject.timer = 0;
work->bossState         = Boss5__BossState_EjectSurface;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	mov r0, #0xde
	lsl r0, r0, #2
	add r4, r5, r0
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl BossHelpers__Player__UnlockControl
	ldr r0, =gPlayer
	ldr r2, [r0, #0]
	mov r0, #2
	ldr r1, [r2, #0x1c]
	lsl r0, r0, #0x12
	orr r0, r1
	str r0, [r2, #0x1c]
	ldr r1, =playerGameStatus
	mov r0, #1
	ldr r2, [r1, #0]
	orr r0, r2
	str r0, [r1]
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r2, [r5, r0]
	add r1, r0, #4
	ldr r1, [r2, r1]
	add r0, r0, #4
	ldr r0, [r1, r0]
	cmp r0, #4
	beq _0217917A
	add r2, #0x44
	mov r3, r5
	ldmia r2!, {r0, r1}
	add r3, #0x44
	stmia r3!, {r0, r1}
	ldr r0, [r2, #0]
	mov r2, #0
	str r0, [r3]
	ldr r1, [r5, #0x20]
	mov r0, #0x20
	bic r1, r0
	str r1, [r5, #0x20]
	mov r0, r5
	mov r1, #2
	bl Boss5__SetAnimation
	b _02179182
_0217917A:
	mov r0, r5
	bl Boss5__Action_Devour
	pop {r3, r4, r5, pc}
_02179182:
	mov r0, #0
	strh r0, [r4, #6]
	ldr r1, =Boss5__BossState_EjectSurface
	ldr r0, =0x00000784
	str r1, [r5, r0]
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// surfaces with a splash, then circles again
NONMATCH_FUNC void Boss5__BossState_EjectSurface(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->state.eject.timer == 80)
{
    FXMatrix43 mtx;
    Boss5__GetSplashMatrix(&mtx);
    BossFX__CreateWhaleSplashB(BOSSFX3D_FLAG_INVISIBLE_ON_ENGINE_B, mtx.nnMtx->m[3][0], -(-TaskGetWork(sBoss5StageTask, Boss5Stage)->waterHeight + 0x3C000), mtx.nnMtx->m[3][2],
                               (FXMatrix33 *)&mtx);
}

if (work->state.eject.timer == 40)
    PlaySfxEx(NULL, -1, -1, -1, 0, 0xA8);

work->state.eject.timer++;
if (Boss5__IsAnimFinished(work))
    Boss5__Action_CirclePlayer(work);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #0x38
	mov r5, r0
	mov r0, #0xde
	lsl r0, r0, #2
	add r4, r5, r0
	ldrh r0, [r4, #6]
	cmp r0, #0x50
	bne _021791E0
	add r0, sp, #8
	bl Boss5__GetSplashMatrix
	ldr r0, =0x0217AFB8
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r3, r0
	add r0, sp, #8
	str r0, [sp]
	mov r2, #0x39
	lsl r2, r2, #4
	ldr r2, [r3, r2]
	ldr r1, [sp, #0x2c]
	neg r3, r2
	mov r2, #0xf
	lsl r2, r2, #0xe
	add r2, r3, r2
	ldr r3, [sp, #0x34]
	mov r0, #4
	neg r2, r2
	bl BossFX__CreateWhaleSplashB
_021791E0:
	ldrh r0, [r4, #6]
	cmp r0, #0x28
	bne _021791F8
	mov r0, #0
	str r0, [sp]
	mov r1, #0xa8
	str r1, [sp, #4]
	sub r1, #0xa9
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_021791F8:
	ldrh r0, [r4, #6]
	add r0, r0, #1
	strh r0, [r4, #6]
	mov r0, r5
	bl Boss5__IsAnimFinished
	cmp r0, #0
	beq _0217920E
	mov r0, r5
	bl Boss5__Action_CirclePlayer
_0217920E:
	add sp, #0x38
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// stunned: falls on its side
NONMATCH_FUNC void Boss5__BossState_StunStart(Boss5 *work)
{
#ifdef NON_MATCHING
for (s32 i = 0; i < 3; i++)
{
    Boss5__DisableCollider(i, work);
}
Boss5__SetAnimation(work, BOSS5_ANIM_STUN_FALL, FALSE);
work->bossState = Boss5__BossState_StunFall;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r4, r0
	mov r5, #0
_0217921E:
	mov r0, r5
	mov r1, r4
	bl Boss5__DisableCollider
	add r5, r5, #1
	cmp r5, #3
	blt _0217921E
	mov r0, r4
	mov r1, #0x15
	mov r2, #0
	bl Boss5__SetAnimation
	ldr r1, =Boss5__BossState_StunFall
	ldr r0, =0x00000784
	str r1, [r4, r0]
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits for the fall
NONMATCH_FUNC void Boss5__BossState_StunFall(Boss5 *work)
{
#ifdef NON_MATCHING
if (Boss5__IsAnimFinished(work))
    work->bossState = Boss5__BossState_StunLie;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl Boss5__IsAnimFinished
	cmp r0, #0
	beq _0217925A
	ldr r1, =Boss5__BossState_StunLie
	ldr r0, =0x00000784
	str r1, [r4, r0]
_0217925A:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// lies there while the screen comes back
NONMATCH_FUNC void Boss5__BossState_StunLie(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_STUNNED, TRUE);
work->state.swallow.brightness = -16;
work->bossState                = Boss5__BossState_StunFadeIn;
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0x16
	mov r2, #1
	mov r4, r0
	bl Boss5__SetAnimation
	mov r1, #0xf
	mov r0, #0xde
	mvn r1, r1
	lsl r0, r0, #2
	strh r1, [r4, r0]
	ldr r1, =Boss5__BossState_StunFadeIn
	ldr r0, =0x00000784
	str r1, [r4, r0]
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits for the fade and for the player to land
NONMATCH_FUNC void Boss5__BossState_StunFadeIn(Boss5 *work)
{
#ifdef NON_MATCHING
BOOL ready = TRUE;

if (work->state.swallow.brightness < 0)
{
    work->state.swallow.brightness++;
    RenderCore_ChangeBlendBrightness(VOID_TO_INT(&GetSwapBuffer3DWork()->gfxControl[1].blendManager), work->state.swallow.brightness);
    ready = FALSE;
}
else
{
    BossHelpers__InitBoss5Blending(ready);
}

if ((gPlayer->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) == 0)
    ready = FALSE;

if (ready)
    work->bossState = Boss5__BossState_StunBegin;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r6, r0
	mov r0, #0xde
	lsl r0, r0, #2
	add r4, r6, r0
	ldrsh r0, [r6, r0]
	mov r5, #1
	cmp r0, #0
	bge _021792B4
	add r0, r0, #1
	strh r0, [r4]
	bl GetSwapBuffer3DWork
	mov r1, #0
	ldrsh r1, [r4, r1]
	add r0, #0x7c
	bl RenderCore_ChangeBlendBrightness
	mov r5, #0
	b _021792BA
_021792B4:
	mov r0, r5
	bl BossHelpers__InitBoss5Blending
_021792BA:
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	ldr r1, [r0, #0x1c]
	mov r0, #1
	tst r0, r1
	bne _021792C8
	mov r5, #0
_021792C8:
	cmp r5, #0
	beq _021792D2
	ldr r1, =Boss5__BossState_StunBegin
	ldr r0, =0x00000784
	str r1, [r6, r0]
_021792D2:
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// ten seconds to give it the last hit
NONMATCH_FUNC void Boss5__BossState_StunBegin(Boss5 *work)
{
#ifdef NON_MATCHING
BossHelpers__Player__UnlockControl(gPlayer);
gPlayer->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_LIMIT_MAP_BOUNDS;
playerGameStatus.flags |= PLAYERGAMESTATUS_FLAG_FREEZE_TIME;
Boss5__EnableCollider(0, work);
BossArena__SetAmplitudeXZTarget(BossArena__GetCamera(1), 0x258000);
work->state.swallow.timer = 600;
work->bossState           = Boss5__BossState_StunWait;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl BossHelpers__Player__UnlockControl
	ldr r0, =gPlayer
	ldr r2, [r0, #0]
	mov r0, #2
	ldr r1, [r2, #0x1c]
	lsl r0, r0, #0x12
	orr r0, r1
	str r0, [r2, #0x1c]
	ldr r1, =playerGameStatus
	mov r0, #1
	ldr r2, [r1, #0]
	orr r0, r2
	str r0, [r1]
	mov r0, #0
	mov r1, r4
	bl Boss5__EnableCollider
	mov r0, #1
	bl BossArena__GetCamera
	mov r1, #0x96
	lsl r1, r1, #0xe
	bl BossArena__SetAmplitudeXZTarget
	mov r1, #0x96
	ldr r0, =0x0000037A
	lsl r1, r1, #2
	strh r1, [r4, r0]
	ldr r1, =Boss5__BossState_StunWait
	ldr r0, =0x00000784
	str r1, [r4, r0]
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits for the hit
NONMATCH_FUNC void Boss5__BossState_StunWait(Boss5 *work)
{
#ifdef NON_MATCHING
if (--work->state.swallow.timer != 0)
    return;

work->bossState = Boss5__BossState_StunRecover;
#else
    // clang-format off
	mov r1, #0xde
	lsl r1, r1, #2
	add r2, r0, r1
	ldrh r1, [r2, #2]
	sub r1, r1, #1
	strh r1, [r2, #2]
	ldrh r1, [r2, #2]
	cmp r1, #0
	bne _02179358
	ldr r2, =Boss5__BossState_StunRecover
	ldr r1, =0x00000784
	str r2, [r0, r1]
_02179358:
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// no hit in time: it recovers some health
NONMATCH_FUNC void Boss5__BossState_StunRecover(Boss5 *work)
{
#ifdef NON_MATCHING
for (s32 i = 0; i < 3; i++)
{
    Boss5__DisableCollider(i, work);
}
work->stage->health = 0x151;
UpdateBossHealthHUD(work->stage->health);
ChangeBossBGMVariant(FALSE);
work->bossState = Boss5__BossState_StunRecoverWait;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r4, r0
	mov r5, #0
_0217936A:
	mov r0, r5
	mov r1, r4
	bl Boss5__DisableCollider
	add r5, r5, #1
	cmp r5, #3
	blt _0217936A
	mov r1, #0xdd
	lsl r1, r1, #2
	mov r0, r1
	ldr r3, =0x00000151
	ldr r2, [r4, r1]
	add r0, #0x18
	strh r3, [r2, r0]
	ldr r0, [r4, r1]
	add r1, #0x18
	ldrsh r0, [r0, r1]
	bl UpdateBossHealthHUD
	mov r0, #0
	bl ChangeBossBGMVariant
	ldr r1, =Boss5__BossState_StunRecoverWait
	ldr r0, =0x00000784
	str r1, [r4, r0]
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits for the animation
NONMATCH_FUNC void Boss5__BossState_StunRecoverWait(Boss5 *work)
{
#ifdef NON_MATCHING
if (Boss5__IsAnimFinished(work))
    work->bossState = Boss5__BossState_StunGetUp;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl Boss5__IsAnimFinished
	cmp r0, #0
	beq _021793BE
	ldr r1, =Boss5__BossState_StunGetUp
	ldr r0, =0x00000784
	str r1, [r4, r0]
_021793BE:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// gets up
NONMATCH_FUNC void Boss5__BossState_StunGetUp(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_GET_UP, FALSE);
work->bossState = Boss5__BossState_StunGetUpWait;
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0x17
	mov r2, #0
	mov r4, r0
	bl Boss5__SetAnimation
	ldr r1, =Boss5__BossState_StunGetUpWait
	ldr r0, =0x00000784
	str r1, [r4, r0]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits for it to get up
NONMATCH_FUNC void Boss5__BossState_StunGetUpWait(Boss5 *work)
{
#ifdef NON_MATCHING
if (Boss5__IsAnimFinished(work))
    work->bossState = Boss5__BossState_StunDive;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl Boss5__IsAnimFinished
	cmp r0, #0
	beq _021793F6
	ldr r1, =Boss5__BossState_StunDive
	ldr r0, =0x00000784
	str r1, [r4, r0]
_021793F6:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// dives with a splash
NONMATCH_FUNC void Boss5__BossState_StunDive(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5__SetAnimation(work, BOSS5_ANIM_SUBMERGE, FALSE);

FXMatrix43 mtx;
Boss5__GetSplashMatrix(&mtx);
BossFX__CreateWhaleSplashB(BOSSFX3D_FLAG_NONE, mtx.nnMtx->m[3][0], mtx.nnMtx->m[3][1], mtx.nnMtx->m[3][2], (FXMatrix33 *)&mtx);
PlaySfxEx(work->sndHandles[0], -1, -1, -1, 0, 0xD4);
DisableSpatialVolume();
ProcessSpatialVoiceClip(work->sndHandles[0], &work->gameWork.objWork.position);
EnableSpatialVolume();
work->bossState = Boss5__BossState_StunDiveWait;
#else
    // clang-format off
	push {r4, lr}
	sub sp, #0x38
	mov r1, #8
	mov r2, #0
	mov r4, r0
	bl Boss5__SetAnimation
	add r0, sp, #8
	bl Boss5__GetSplashMatrix
	add r0, sp, #8
	str r0, [sp]
	ldr r1, [sp, #0x2c]
	ldr r2, [sp, #0x30]
	ldr r3, [sp, #0x34]
	mov r0, #0
	bl BossFX__CreateWhaleSplashB
	mov r0, #0
	str r0, [sp]
	mov r1, #0xd4
	mov r0, #0xb2
	str r1, [sp, #4]
	sub r1, #0xd5
	lsl r0, r0, #4
	ldr r0, [r4, r0]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	bl DisableSpatialVolume
	mov r0, #0xb2
	lsl r0, r0, #4
	mov r1, r4
	ldr r0, [r4, r0]
	add r1, #0x44
	bl ProcessSpatialVoiceClip
	bl EnableSpatialVolume
	ldr r1, =Boss5__BossState_StunDiveWait
	ldr r0, =0x00000784
	str r1, [r4, r0]
	add sp, #0x38
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// waits for the dive
NONMATCH_FUNC void Boss5__BossState_StunDiveWait(Boss5 *work)
{
#ifdef NON_MATCHING
if (Boss5__IsAnimFinished(work))
    work->bossState = Boss5__BossState_StunReturn;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl Boss5__IsAnimFinished
	cmp r0, #0
	beq _02179476
	ldr r1, =Boss5__BossState_StunReturn
	ldr r0, =0x00000784
	str r1, [r4, r0]
_02179476:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// comes up again in the middle
NONMATCH_FUNC void Boss5__BossState_StunReturn(Boss5 *work)
{
#ifdef NON_MATCHING
work->gameWork.objWork.position = work->stage->gameWork.objWork.position;
work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
Boss5__SetAnimation(work, BOSS5_ANIM_SURFACE, FALSE);
work->state.swallow.timer = 0;
work->bossState           = Boss5__BossState_StunSurface;
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r3, [r4, r0]
	mov r2, r4
	add r3, #0x44
	ldmia r3!, {r0, r1}
	add r2, #0x44
	stmia r2!, {r0, r1}
	ldr r0, [r3, #0]
	str r0, [r2]
	ldr r1, [r4, #0x20]
	mov r0, #0x20
	bic r1, r0
	str r1, [r4, #0x20]
	mov r0, r4
	mov r1, #2
	mov r2, #0
	bl Boss5__SetAnimation
	ldr r0, =0x0000037A
	mov r1, #0
	strh r1, [r4, r0]
	ldr r1, =Boss5__BossState_StunSurface
	ldr r0, =0x00000784
	str r1, [r4, r0]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// surfaces with a splash, then circles again
NONMATCH_FUNC void Boss5__BossState_StunSurface(Boss5 *work)
{
#ifdef NON_MATCHING
if (work->state.swallow.timer == 80)
{
    FXMatrix43 mtx;
    Boss5__GetSplashMatrix(&mtx);
    BossFX__CreateWhaleSplashB(BOSSFX3D_FLAG_INVISIBLE_ON_ENGINE_B, mtx.nnMtx->m[3][0], -(-TaskGetWork(sBoss5StageTask, Boss5Stage)->waterHeight + 0x3C000), mtx.nnMtx->m[3][2],
                               (FXMatrix33 *)&mtx);
}

if (work->state.swallow.timer == 40)
    PlaySfxEx(NULL, -1, -1, -1, 0, 0xA8);

work->state.swallow.timer++;
if (Boss5__IsAnimFinished(work))
    Boss5__Action_CirclePlayer(work);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #0x38
	mov r5, r0
	mov r0, #0xde
	lsl r0, r0, #2
	add r4, r5, r0
	ldrh r0, [r4, #2]
	cmp r0, #0x50
	bne _02179504
	add r0, sp, #8
	bl Boss5__GetSplashMatrix
	ldr r0, =0x0217AFB8
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r3, r0
	add r0, sp, #8
	str r0, [sp]
	mov r2, #0x39
	lsl r2, r2, #4
	ldr r2, [r3, r2]
	ldr r1, [sp, #0x2c]
	neg r3, r2
	mov r2, #0xf
	lsl r2, r2, #0xe
	add r2, r3, r2
	ldr r3, [sp, #0x34]
	mov r0, #4
	neg r2, r2
	bl BossFX__CreateWhaleSplashB
_02179504:
	ldrh r0, [r4, #2]
	cmp r0, #0x28
	bne _0217951C
	mov r0, #0
	str r0, [sp]
	mov r1, #0xa8
	str r1, [sp, #4]
	sub r1, #0xa9
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_0217951C:
	ldrh r0, [r4, #2]
	add r0, r0, #1
	strh r0, [r4, #2]
	mov r0, r5
	bl Boss5__IsAnimFinished
	cmp r0, #0
	beq _02179532
	mov r0, r5
	bl Boss5__Action_CirclePlayer
_02179532:
	add sp, #0x38
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// darkens the background's palette by the stage's brightness
NONMATCH_FUNC void Boss5__DarkenBackground(Boss5 *work)
{
#ifdef NON_MATCHING
s32 brightness = work->stage->lightConfig.brightness;
if (brightness < 0)
    brightness = -brightness;

DarkenColors(work->state.death.palette, work->state.death.darkPalette, 256, brightness);
DC_StoreRange(work->state.death.darkPalette, sizeof(work->state.death.darkPalette));
QueueUncompressedPalette(work->state.death.darkPalette, 256, PALETTE_MODE_SPRITE, (size_t)VRAMSystem__VRAM_PALETTE_BG[0]);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r2, #0xde
	lsl r2, r2, #2
	sub r1, r2, #4
	add r4, r0, r2
	ldr r0, [r0, r1]
	add r2, #0x4c
	ldrsh r3, [r0, r2]
	cmp r3, #0
	bge _02179552
	neg r3, r3
_02179552:
	mov r2, #2
	lsl r2, r2, #8
	lsl r3, r3, #0x18
	add r1, r4, r2
	mov r0, r4
	lsr r2, r2, #1
	lsr r3, r3, #0x18
	bl DarkenColors
	mov r5, #2
	lsl r5, r5, #8
	add r0, r4, r5
	mov r1, r5
	bl DC_StoreRange
	ldr r3, =VRAMSystem__VRAM_PALETTE_BG
	add r0, r4, r5
	ldr r3, [r3, #0]
	lsr r1, r5, #1
	mov r2, #0
	bl QueueUncompressedPalette
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// dying: stops the clock and the music, takes the controls and freezes everything
NONMATCH_FUNC void Boss5__BossState_DieStart(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5Stage *stage = work->stage;

MI_CpuClear16(&work->state, 0x40A);
playerGameStatus.flags &= ~PLAYERGAMESTATUS_FLAG_FREEZE_TIME;
StopStageBGM();
Player__Action_Blank(gPlayer);
Player__ChangeAction(gPlayer, PLAYER_ACTION_HOMING_ATTACK);
gPlayer->blinkTimer = 0;
BossHelpers__Player__LockControl(gPlayer);
stage->aniSky.ani.speedMultiplier  = 0;
work->aniBody.ani.speedMultiplier = 0;
EnableObjectManagerFlag2();
work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;
stage->gameWork.objWork.flag |= STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;
BossFX__CreateWhaleExplode2(BOSSFX3D_FLAG_NONE, gPlayer->objWork.position.x, -gPlayer->objWork.position.y, gPlayer->objWork.position.z);
PlaySfxEx(NULL, -1, -1, -1, 0, 0xD3);
work->state.death.frame = 0;
work->bossState         = Boss5__BossState_DieWait;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #8
	mov r2, #0xdd
	lsl r2, r2, #2
	mov r5, r0
	add r0, r2, #4
	add r6, r5, r0
	ldr r4, [r5, r2]
	mov r0, #0
	mov r1, r6
	add r2, #0x96
	bl MIi_CpuClear16
	ldr r1, =playerGameStatus
	mov r0, #1
	ldr r2, [r1, #0]
	bic r2, r0
	str r2, [r1]
	bl StopStageBGM
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl Player__Action_Blank
	ldr r0, =gPlayer
	mov r1, #0x12
	ldr r0, [r0, #0]
	bl Player__ChangeAction
	ldr r1, =gPlayer
	ldr r0, =0x00000682
	ldr r2, [r1, #0]
	mov r3, #0
	strh r3, [r2, r0]
	ldr r0, [r1, #0]
	bl BossHelpers__Player__LockControl
	ldr r0, =0x00000524
	mov r1, #0
	str r1, [r4, r0]
	ldr r0, =0x00000AB8
	str r1, [r5, r0]
	bl EnableObjectManagerFlag2
	ldr r1, [r5, #0x18]
	mov r0, #0x20
	orr r1, r0
	str r1, [r5, #0x18]
	ldr r1, [r4, #0x18]
	orr r0, r1
	str r0, [r4, #0x18]
	ldr r0, =gPlayer
	ldr r3, [r0, #0]
	mov r0, #0
	ldr r2, [r3, #0x48]
	ldr r1, [r3, #0x44]
	ldr r3, [r3, #0x4c]
	neg r2, r2
	bl BossFX__CreateWhaleExplode2
	mov r0, #0
	str r0, [sp]
	mov r1, #0xd3
	str r1, [sp, #4]
	sub r1, #0xd4
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, =0x00000408
	mov r1, #0
	strh r1, [r6, r0]
	ldr r1, =Boss5__BossState_DieWait
	ldr r0, =0x00000784
	str r1, [r5, r0]
	add sp, #8
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// a second and a half later, the camera goes to the whale
NONMATCH_FUNC void Boss5__BossState_DieWait(Boss5 *work)
{
#ifdef NON_MATCHING
if (++work->state.death.frame != 90)
    return;

BossArenaCamera *camera = BossArena__GetCamera(1);
BossArena__SetTracker1TargetWork(camera, 0, 0, 0);
BossArena__SetTracker1TargetPos(camera, work->mtxCenter.nnMtx->m[3][0], work->mtxCenter.nnMtx->m[3][1] + 0xC8000, work->mtxCenter.nnMtx->m[3][2]);
BossArena__SetAmplitudeXZTarget(camera, 0x3E8000);
BossArena__SetAmplitudeYTarget(camera, 0x64000);
BossArena__SetTracker1Speed(camera, 0x100, 0x199);
BossArena__SetTracker0Speed(camera, 0x100, 0x199);
work->bossState = Boss5__BossState_DieFadeInit;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r1, #0xde
	lsl r1, r1, #2
	mov r5, r0
	mov r0, r1
	add r3, r5, r1
	add r0, #0x90
	ldrh r0, [r3, r0]
	add r2, r0, #1
	mov r0, r1
	add r0, #0x90
	add r1, #0x90
	strh r2, [r3, r0]
	ldrh r0, [r3, r1]
	cmp r0, #0x5a
	bne Boss7__hitboxes
	mov r0, #1
	bl BossArena__GetCamera
	mov r1, #0
	mov r2, r1
	mov r3, r1
	mov r4, r0
	bl BossArena__SetTracker1TargetWork
	ldr r3, =0x000007E4
	mov r0, r4
	add r2, r3, #4
	ldr r1, [r5, r3]
	ldr r6, [r5, r2]
	mov r2, #0x32
	add r3, #8
	lsl r2, r2, #0xe
	ldr r3, [r5, r3]
	add r2, r6, r2
	bl BossArena__SetTracker1TargetPos
	mov r1, #0xfa
	mov r0, r4
	lsl r1, r1, #0xe
	bl BossArena__SetAmplitudeXZTarget
	mov r1, #0x19
	mov r0, r4
	lsl r1, r1, #0xe
	bl BossArena__SetAmplitudeYTarget
	mov r1, #1
	lsl r1, r1, #8
	mov r2, r1
	mov r0, r4
	add r2, #0x99
	bl BossArena__SetTracker1Speed
	mov r1, #1
	lsl r1, r1, #8
	mov r2, r1
	mov r0, r4
	add r2, #0x99
	bl BossArena__SetTracker0Speed
	ldr r1, =Boss5__BossState_DieFadeInit
	ldr r0, =0x00000784
	str r1, [r5, r0]
Boss7__hitboxes:
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// sets the second screen to fade to black and keeps the background's palette
NONMATCH_FUNC void Boss5__BossState_DieFadeInit(Boss5 *work)
{
#ifdef NON_MATCHING
BlendController *blend = &GetSwapBuffer3DWork()->gfxControl[1].blendManager;

MI_CpuClear16(blend, sizeof(*blend));
blend->blendControl.effect     = BLENDTYPE_FADEOUT;
blend->blendControl.plane1_BG0 = TRUE;
blend->blendControl.plane1_BG1 = TRUE;
blend->blendControl.plane1_BG2 = TRUE;
blend->blendControl.plane1_BG3 = TRUE;
blend->blendControl.plane1_OBJ = TRUE;
MI_CpuCopyFast(VRAMSystem__VRAM_PALETTE_BG[0], work->state.death.palette, sizeof(work->state.death.palette));
work->state.death.frame = 0;
work->bossState         = Boss5__BossState_DieExplosions;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r6, r0
	mov r0, #0xde
	lsl r0, r0, #2
	add r4, r6, r0
	bl GetSwapBuffer3DWork
	mov r5, r0
	add r5, #0x5c
	mov r1, r5
	mov r0, #0
	add r1, #0x20
	mov r2, #6
	bl MIi_CpuClear16
	ldrh r1, [r5, #0x20]
	mov r0, #0xc0
	mov r2, #0x10
	bic r1, r0
	mov r0, #0xc0
	orr r0, r1
	strh r0, [r5, #0x20]
	ldrh r1, [r5, #0x20]
	mov r0, #1
	bic r1, r0
	mov r0, #1
	orr r0, r1
	strh r0, [r5, #0x20]
	ldrh r1, [r5, #0x20]
	mov r0, #2
	orr r0, r1
	strh r0, [r5, #0x20]
	ldrh r1, [r5, #0x20]
	mov r0, #4
	orr r0, r1
	strh r0, [r5, #0x20]
	ldrh r1, [r5, #0x20]
	mov r0, #8
	orr r0, r1
	strh r0, [r5, #0x20]
	ldrh r0, [r5, #0x20]
	mov r1, r4
	orr r0, r2
	strh r0, [r5, #0x20]
	ldr r0, =VRAMSystem__VRAM_PALETTE_BG
	lsl r2, r2, #5
	ldr r0, [r0, #0]
	bl MIi_CpuCopyFast
	ldr r0, =0x00000408
	mov r1, #0
	strh r1, [r4, r0]
	ldr r1, =Boss5__BossState_DieExplosions
	ldr r0, =0x00000784
	str r1, [r6, r0]
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the explosions, while both screens darken
NONMATCH_FUNC void Boss5__BossState_DieExplosions(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5Stage *stage                = work->stage;
RenderCoreGFXControl *gfxControl = &GetSwapBuffer3DWork()->gfxControl[1];

if (stage->lightConfig.brightness != -16)
{
    if (++work->state.death.darkenFrame > 1)
    {
        work->state.death.darkenFrame = 0;
        stage->lightConfig.brightness--;
    }
}

if (gfxControl->blendManager.coefficient.value < 16)
{
    if (++work->state.death.brightenFrame > 2)
    {
        work->state.death.brightenFrame = 0;
        gfxControl->blendManager.coefficient.value++;
    }
}

Boss5__DarkenBackground(work);

for (s32 i = 0; i < 3; i++)
{
    if (work->state.death.frame == BossArena__explosionFXSpawnTime[i])
    {
        BossFX__CreateWhaleExplode0(BOSSFX3D_FLAG_NONE, work->mtxCenter.nnMtx->m[3][0], work->mtxCenter.nnMtx->m[3][1], work->mtxCenter.nnMtx->m[3][2]);
        PlaySfxEx(NULL, -1, -1, -1, 0, 0xCD);
        CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS | DRAW_FADE_TASK_FLAG_FADE_TO_BLACK | DRAW_FADE_TASK_FLAG_ENGINEA_ONLY, 0x2000);
        ShakeScreenCycle(0x3000, 0x3000, 0x600);
    }
}

if (work->state.death.frame++ > 210)
    work->bossState = Boss5__BossState_DieBigExplosion;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #8
	mov r5, r0
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r4, [r5, r0]
	add r0, r0, #4
	add r6, r5, r0
	bl GetSwapBuffer3DWork
	mov r1, #0xf1
	lsl r1, r1, #2
	mov r2, #0xf
	ldrsh r3, [r4, r1]
	mvn r2, r2
	add r0, #0x5c
	cmp r3, r2
	beq _0217979A
	mov r2, r1
	add r2, #0x3e
	ldrh r2, [r6, r2]
	add r3, r2, #1
	mov r2, r1
	add r2, #0x3e
	strh r3, [r6, r2]
	mov r2, r1
	add r2, #0x3e
	ldrh r2, [r6, r2]
	cmp r2, #1
	bls _0217979A
	mov r2, r1
	mov r3, #0
	add r2, #0x3e
	strh r3, [r6, r2]
	ldrsh r2, [r4, r1]
	sub r2, r2, #1
	strh r2, [r4, r1]
_0217979A:
	ldrh r1, [r0, #0x24]
	cmp r1, #0x10
	bhs _021797BA
	mov r1, #1
	lsl r1, r1, #0xa
	ldrh r2, [r6, r1]
	add r2, r2, #1
	strh r2, [r6, r1]
	ldrh r2, [r6, r1]
	cmp r2, #2
	bls _021797BA
	mov r2, #0
	strh r2, [r6, r1]
	ldrh r1, [r0, #0x24]
	add r1, r1, #1
	strh r1, [r0, #0x24]
_021797BA:
	mov r0, r5
	bl Boss5__DarkenBackground
	ldr r4, =BossArena__explosionFXSpawnTime
	mov r7, #0
_021797C4:
	ldr r0, =0x00000408
	ldrh r1, [r6, r0]
	ldr r0, [r4, #0]
	cmp r1, r0
	bne _0217980A
	ldr r1, =0x000007E4
	ldr r2, =0x000007E8
	ldr r3, =0x000007EC
	ldr r1, [r5, r1]
	ldr r2, [r5, r2]
	ldr r3, [r5, r3]
	mov r0, #0
	bl BossFX__CreateWhaleExplode0
	mov r0, #0
	str r0, [sp]
	mov r0, #0xcd
	str r0, [sp, #4]
	mov r0, #0
	sub r1, r0, #1
	sub r2, r0, #1
	sub r3, r0, #1
	bl PlaySfxEx
	mov r1, #2
	ldr r0, =0x00000103
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	mov r0, #3
	lsl r0, r0, #0xc
	mov r1, r0
	lsr r2, r0, #3
	bl ShakeScreenCycle
_0217980A:
	add r7, r7, #1
	add r4, r4, #4
	cmp r7, #3
	blt _021797C4
	ldr r0, =0x00000408
	ldrh r2, [r6, r0]
	add r1, r2, #1
	strh r1, [r6, r0]
	cmp r2, #0xd2
	bls _02179824
	ldr r1, =Boss5__BossState_DieBigExplosion
	ldr r0, =0x00000784
	str r1, [r5, r0]
_02179824:
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the last, big explosion
NONMATCH_FUNC void Boss5__BossState_DieBigExplosion(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5Stage *stage = work->stage;

BossFX3D *effect = BossFX__CreateWhaleExplode1(BOSSFX3D_FLAG_NONE, work->mtxCenter.nnMtx->m[3][0], work->mtxCenter.nnMtx->m[3][1], work->mtxCenter.nnMtx->m[3][2]);
effect->objWork.scale.x              = 0x8000;
effect->objWork.scale.y              = 0x8000;
effect->objWork.scale.z              = 0x8000;
effect->aniModel.ani.speedMultiplier = 0x555;
MTX_RotX33(&effect->aniModel.ani.work.rotation, SinFX(FLOAT_DEG_TO_IDX(30.0)), CosFX(FLOAT_DEG_TO_IDX(30.0)));
ShakeScreenCycle(0xA000, 0x3000, 0xE3);
PlaySfxEx(NULL, -1, -1, -1, 0, 0x8D);
stage->aniSky.ani.speedMultiplier = 0x1000;
work->state.death.frame           = 0;
work->bossState                   = Boss5__BossState_DieRestore;
work->bossState(work);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #8
	ldr r3, =0x000007E4
	mov r5, r0
	mov r0, #0xdd
	add r2, r3, #4
	ldr r1, [r5, r3]
	add r3, #8
	lsl r0, r0, #2
	ldr r4, [r5, r0]
	ldr r2, [r5, r2]
	ldr r3, [r5, r3]
	mov r0, #0
	bl BossFX__CreateWhaleExplode1
	mov r1, #2
	lsl r1, r1, #0xe
	str r1, [r0, #0x38]
	str r1, [r0, #0x3c]
	str r1, [r0, #0x40]
	mov r1, #0xa
	ldr r2, =0x00000555
	lsl r1, r1, #6
	str r2, [r0, r1]
	sub r1, #0xf4
	add r0, r0, r1
	ldr r3, =FX_SinCosTable_+0x00000540
	mov r1, #0x14
	mov r2, #0x16
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	bl MTX_RotX33_
	mov r0, #0xa
	mov r1, #3
	lsl r0, r0, #0xc
	lsl r1, r1, #0xc
	mov r2, #0xe3
	bl ShakeScreenCycle
	mov r0, #0
	str r0, [sp]
	mov r1, #0x8d
	str r1, [sp, #4]
	sub r1, #0x8e
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r1, #1
	ldr r0, =0x00000524
	lsl r1, r1, #0xc
	str r1, [r4, r0]
	mov r1, #0x1e
	mov r0, #0
	lsl r1, r1, #6
	strh r0, [r5, r1]
	add r0, r1, #4
	ldr r2, =Boss5__BossState_DieRestore
	add r1, r1, #4
	str r2, [r5, r0]
	ldr r1, [r5, r1]
	mov r0, r5
	blx r1
	add sp, #8
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// the background comes back while both screens go white
NONMATCH_FUNC void Boss5__BossState_DieRestore(Boss5 *work)
{
#ifdef NON_MATCHING
Boss5Stage *stage   = work->stage;
SwapBuffer3D *buffer = GetSwapBuffer3DWork();

BOOL white    = FALSE;
BOOL restored = FALSE;

if (stage->lightConfig.brightness != 0)
    stage->lightConfig.brightness++;
else
    restored = TRUE;

if (buffer->gfxControl[0].brightness < 16)
{
    if (work->state.death.frame > 180 && ++work->state.death.fadeFrame > 3)
    {
        buffer->gfxControl[0].brightness++;
        buffer->gfxControl[1].brightness++;
        work->state.death.fadeFrame = 0;
    }
}
else
{
    white = TRUE;
}

Boss5__DarkenBackground(work);
work->state.death.frame++;

if (restored && white)
    work->bossState = Boss5__BossState_DieEnd;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r6, r0
	mov r0, #0xdd
	lsl r0, r0, #2
	ldr r7, [r6, r0]
	add r0, r0, #4
	add r4, r6, r0
	bl GetSwapBuffer3DWork
	mov r1, #0xf1
	lsl r1, r1, #2
	mov r5, #0
	ldrsh r2, [r7, r1]
	str r5, [sp]
	cmp r2, #0
	beq _02179906
	add r2, r2, #1
	strh r2, [r7, r1]
	b _0217990A
_02179906:
	mov r1, #1
	str r1, [sp]
_0217990A:
	mov r7, #0x58
	ldrsh r1, [r0, r7]
	cmp r1, #0x10
	bge _02179946
	ldr r2, =0x00000408
	ldrh r1, [r4, r2]
	cmp r1, #0xb4
	bls _02179948
	sub r1, r2, #2
	ldrh r1, [r4, r1]
	add r3, r1, #1
	sub r1, r2, #2
	strh r3, [r4, r1]
	ldrh r1, [r4, r1]
	cmp r1, #3
	bls _02179948
	ldrsh r1, [r0, r7]
	add r3, r1, #1
	mov r1, r0
	add r1, #0x58
	strh r3, [r1]
	mov r1, #0xb4
	ldrsh r1, [r0, r1]
	add r0, #0xb4
	add r1, r1, #1
	strh r1, [r0]
	mov r1, #0
	sub r0, r2, #2
	strh r1, [r4, r0]
	b _02179948
_02179946:
	mov r5, #1
_02179948:
	mov r0, r6
	bl Boss5__DarkenBackground
	ldr r0, =0x00000408
	ldrh r1, [r4, r0]
	add r1, r1, #1
	strh r1, [r4, r0]
	ldr r0, [sp]
	cmp r0, #0
	beq _02179966
	cmp r5, #0
	beq _02179966
	ldr r1, =Boss5__BossState_DieEnd
	ldr r0, =0x00000784
	str r1, [r6, r0]
_02179966:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// dead: the stage may move on to the next event
NONMATCH_FUNC void Boss5__BossState_DieEnd(Boss5 *work)
{
#ifdef NON_MATCHING
playerGameStatus.flags |= PLAYERGAMESTATUS_FLAG_CAN_CHANGE_EVENT;
#else
    // clang-format off
	ldr r1, =playerGameStatus
	mov r0, #4
	ldr r2, [r1, #0]
	orr r0, r2
	str r0, [r1]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>
