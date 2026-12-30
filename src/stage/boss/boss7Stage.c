#include <stage/boss/boss7.h>
#include <stage/player/player.h>
#include <game/stage/gameSystem.h>
#include <game/stage/stageAssets.h>
#include <game/stage/mapFarSys.h>
#include <game/stage/bossArena.h>
#include <game/graphics/vramSystem.h>
#include <game/graphics/sprite.h>
#include <game/audio/spatialAudio.h>
#include <game/object/objData.h>
#include <game/object/objectManager.h>
#include <game/game/gameState.h>
#include <game/system/task.h>
#include <stage/core/hud.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSS7_TASK_PRIORITY       0x1500
#define BOSS7_MODEL_SCALE         0x34CC
#define BOSS7_STAGE_MODEL_SCALE   0x4058A
#define BOSS7_SPATIAL_DROPOFF     0x400000
#define BOSS7_COL_THROUGH_DOT     10
#define BOSS7_HEALTH              0x400
#define BOSS7_GROUP_FLAGS         0x102
#define BOSS7_ATTACK_POWER        0x40
#define BOSS7_DEFENCE_POWER       0x3F

// where the two bosses come in, from the stage's place
#define BOSS7_WHISKER_SPAWN_X     0x40000
#define BOSS7_JOHNNY_SPAWN_X      0x60000
#define BOSS7_SPAWN_Y             0x1000

// entries of the boxes in Boss7__hitboxes
#define BOSS7_BOX_SAW             0
#define BOSS7_BOX_FLAMES          1
#define BOSS7_BOX_ROCKET          2
#define BOSS7_BOX_WHISKER_BODY    5
#define BOSS7_BOX_WHISKER_WEAK    6
#define BOSS7_BOX_WHISKER_BODY2   8
#define BOSS7_BOX_WHISKER_ATTACK  9
#define BOSS7_BOX_JOHNNY_BODY     11
#define BOSS7_BOX_JOHNNY_WEAK     12
#define BOSS7_BOX_JOHNNY_BODY2    14
#define BOSS7_BOX_JOHNNY_ATTACK   15

// files of the "exc" archive
#define BOSS7_FILE_JOINT_ANIM     6
#define BOSS7_FILE_VIS_ANIM       7
#define BOSS7_FILE_SAW_MODEL      9
#define BOSS7_FILE_THIRD_MODEL    10
#define BOSS7_FILE_THIRD_JOINT    11
#define BOSS7_FILE_THIRD_ANIM1    12
#define BOSS7_FILE_THIRD_ANIM4    13
#define BOSS7_FILE_SECOND_MODEL   14
#define BOSS7_FILE_SECOND_JOINT   15
#define BOSS7_FILE_SECOND_TEXANIM 16
#define BOSS7_FILE_FIRE_MODEL     25
#define BOSS7_FILE_FIRE_JOINT     26
#define BOSS7_FILE_FIRE_TEXANIM   27

// entries of the fight's model archive (gBossAssetFileList[0])
#define BOSS7_MODEL_WHISKER       0
#define BOSS7_MODEL_JOHNNY        1
#define BOSS7_MODEL_ROCKET_UPPER  2
#define BOSS7_MODEL_ROCKET_LOWER  3

// matrix stack slots of the joints whose places the game reads
#define BOSS7_MTX_JOHNNY_HEAD     25
#define BOSS7_MTX_JOHNNY_HIP      26
#define BOSS7_MTX_WHISKER_RELBOW  27
#define BOSS7_MTX_WHISKER_LELBOW  28
#define BOSS7_MTX_WHISKER_HEAD    29
#define BOSS7_MTX_WHISKER_HIP     30

#define BOSS7_ACTION_IDLE         1

// bits of the bosses' flags

// camera
#define BOSS7_CAMERA_SPEED        0xCC
#define BOSS7_CAMERA_SPEED_FAST   0x100
#define BOSS7_CAMERA_MARGIN       0x96000
#define BOSS7_CAMERA_MAX_WIDTH    0x160000
#define BOSS7_CAMERA_MAX_HEIGHT   0x108000
#define BOSS7_CAMERA_UPPER_FLOOR  0x1A0000
#define BOSS7_ARENA_WIDTH         0x2C0000

// --------------------
// VARIABLES
// --------------------

#ifdef NON_MATCHING
// the fight's boxes: left, top, right, bottom. The fourth and fifth are not boxes: the original has Boss7__playerRanges there
s16 Boss7__hitboxes[][4] = {
    { -30, -30, 30, 30 },
    { -16, -64, 16, 0 },
    { -16, -16, 16, 16 },
    { 0, 0, 0, 8 },
    { 0, 16, 0, 24 },
    { -10, -10, 10, 10 },
    { -10, -10, 10, 10 },
    { -10, -10, 10, 10 },
    { -20, -10, 20, 10 },
    { -20, -10, 20, 10 },
    { -20, -10, 20, 10 },
    { -10, -10, 10, 5 },
    { -10, -10, 10, 5 },
    { -10, -10, 10, 5 },
    { -12, -5, 12, 10 },
    { -12, -5, 12, 10 },
    { -12, -5, 12, 10 },
};
#else
extern s16 Boss7__hitboxes[][4]; // the fight's boxes: left, top, right, bottom
#endif
char boss7Stage__archiveName[] = "exc"; // the fight's part of the stage archive
char aBsef7FlameBac[]          = "bsef7_flame.bac";
char aHip[]                    = "hip"; // the joints whose places the game reads
char aHead_1[]                 = "head";
char aLElbow_0[]               = "l_elbow";
char aRElbow_0[]               = "r_elbow";

// --------------------
// FUNCTION DECLS
// --------------------

void Boss7Stage__State_Active(Boss7Stage *work);
void Boss7Stage__State_Init(Boss7Stage *work);
void Boss7Stage__Destructor(Task *task);
void Boss7Stage__Draw(void);
void Boss7Stage__Collide(void);
u32 Boss7Stage__ChooseWhiskerMove(Boss7Whisker *work);
BOOL Boss7Stage__ChooseWhiskerMove3(Boss7Whisker *work);
BOOL Boss7Stage__ChooseWhiskerMove4(Boss7Whisker *work);
u32 Boss7Stage__ChooseJohnnyMove(Boss7Johnny *work);
void Boss7Saw__State_Active(Boss7Saw *work);
void Boss7Saw__Destructor(Task *task);
void Boss7Saw__Draw(void);
void Boss7Saw__Collide(void);
void Boss7Saw__State_Init(Boss7Saw *work);
void Boss7Rocket__State_Active(Boss7Rocket *work);
void Boss7Rocket__Destructor(Task *task);
void Boss7Rocket__Draw(void);
void Boss7Rocket__Collide(void);
void Boss7Rocket__OnHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss7Rocket__Action_Launch(Boss7Rocket *work);
void Boss7Flames__State_Active(Boss7Flames *work);
void Boss7Flames__Destructor(Task *task);
void Boss7Flames__Draw(void);
void Boss7Flames__Collide(void);
void Boss7Flames__OnHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss7Flames__Action_Blow(Boss7Flames *work);
void Boss7Flames__Action_Crawl(Boss7Flames *work);
BOOL Boss7Stage__JohnnyIsAttacking(Boss7Johnny *work);

// --------------------
// FUNCTIONS
// --------------------

// Makes the object that runs the fight, loads what the objects of the arena share, and brings the two bosses in.
NONMATCH_FUNC Boss7Stage *Boss7Stage__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    Task *task;
    Boss7Stage *work;
    NNSFndArchive arc;
    void *flames;

    task = TaskCreate(StageTask_Main, Boss7Stage__Destructor, TASK_FLAG_NONE, 0, BOSS7_TASK_PRIORITY, TASK_GROUP(2), Boss7Stage);
    work = TaskGetWork(task, Boss7Stage);
    MI_CpuFill8(work, 0, sizeof(Boss7Stage));
    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

    work->gameWork.objWork.state     = (StageTaskState)Boss7Stage__State_Active;
    work->gameWork.objWork.ppOut     = (StageTaskOutFunc)Boss7Stage__Draw;
    work->gameWork.objWork.ppCollide = (StageTaskCollideFunc)Boss7Stage__Collide;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT | STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS
                                       | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->introActive = TRUE;

    Boss7__LoadAssets(&work->assets);
    BossHelpers__InitLights(&work->lights);
    BossHelpers__Model__InitSystem();
    SetSpatialAudioDropoffRate(BOSS7_SPATIAL_DROPOFF);

    AnimatorMDL__Init(&work->aniStage, ANIMATOR_FLAG_NONE);
    AnimatorMDL__SetResource(&work->aniStage, gBossAssetFileList[1].fileData, 0, FALSE, FALSE);
    work->aniStage.work.scale.x = BOSS7_STAGE_MODEL_SCALE;
    work->aniStage.work.scale.y = BOSS7_STAGE_MODEL_SCALE;
    work->aniStage.work.scale.z = BOSS7_STAGE_MODEL_SCALE;
    g_obj.col_through_dot       = BOSS7_COL_THROUGH_DOT;

    work->whisker = (Boss7Whisker *)GameObject__SpawnObject(MAPOBJECT_308, x + BOSS7_WHISKER_SPAWN_X, y - BOSS7_SPAWN_Y, 0, 0, 0, 0, 0, 0);
    work->whisker->stage = work;
    work->johnny = (Boss7Johnny *)GameObject__SpawnObject(MAPOBJECT_311, x + BOSS7_JOHNNY_SPAWN_X, y - BOSS7_SPAWN_Y, 0, 0, 0, 0, 0, 0);
    work->johnny->stage = work;
    work->state         = Boss7Stage__State_Init;

    NNS_FndMountArchive(&arc, boss7Stage__archiveName, gGameArchiveStage);
    NNS_G3dResDefaultSetup(NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_FIRE_MODEL));
    NNS_G3dResDefaultSetup(NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_THIRD_MODEL));
    NNS_G3dResDefaultSetup(NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_SECOND_MODEL));
    NNS_G3dResDefaultSetup(NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_SAW_MODEL));
    NNS_FndUnmountArchive(&arc);

    // one animator for each picture of the flames, each left on its own frame
    //? check.py has no case for this function: this loop waits for the frame the animator writes, which the checker's
    //? stubs never do. It was only compared with the original by reading.
    flames = ObjDataLoad(NULL, aBsef7FlameBac, gGameArchiveStage);
    for (s32 i = 0; i < 10; i++)
    {
        VRAMPixelKey texture   = VRAMSystem__AllocTexture((u16)Sprite__GetTextureSize(flames), FALSE);
        VRAMPaletteKey palette = VRAMSystem__AllocPalette(Sprite__GetPaletteSize(flames), FALSE);

        AnimatorSprite3D__Init(&work->aniFlame[i], 0, flames, 0, ANIMATOR_FLAG_NONE, texture, palette);
        work->aniFlame[i].animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_LOOPING;

        do
        {
            if (work->aniFlame[i].animatorSprite.animFrameIndex + 1 < i + 1)
                work->aniFlame[i].animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS | ANIMATOR_FLAG_DISABLE_PALETTES;
            else
                work->aniFlame[i].animatorSprite.flags &= ~(ANIMATOR_FLAG_DISABLE_SPRITE_PARTS | ANIMATOR_FLAG_DISABLE_PALETTES);

            AnimatorSprite3D__ProcessAnimation(&work->aniFlame[i], NULL, NULL);
        } while (i + 1 != work->aniFlame[i].animatorSprite.animFrameIndex);
    }

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x80
	mov r7, #0x1500
	mov r8, r0
	mov r5, r1
	mov r4, r2
	mov r2, #0
	str r7, [sp]
	mov r6, #2
	str r6, [sp, #4]
	sub r6, r7, #0x450
	ldr r0, =StageTask_Main
	ldr r1, =Boss7Stage__Destructor
	mov r3, r2
	str r6, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	ldr r2, =0x000010B0
	str r0, [sp, #0x14]
	mov r1, #0
	bl MI_CpuFill8
	ldr r0, [sp, #0x14]
	mov r1, r8
	mov r2, r5
	mov r3, r4
	bl GameObject__InitFromObject
	ldr r2, =Boss7Stage__State_Active
	ldr r0, [sp, #0x14]
	ldr r1, =Boss7Stage__Draw
	str r2, [r0, #0xf4]
	str r1, [r0, #0xfc]
	ldr r1, =Boss7Stage__Collide
	mov r2, #1
	str r1, [r0, #0x108]
	ldr r1, [r0, #0x18]
	add r0, r0, #0x364
	orr r3, r1, #0x12
	ldr r1, [sp, #0x14]
	str r3, [r1, #0x18]
	ldr r1, [r1, #0x1c]
	orr r3, r1, #0xb300
	ldr r1, [sp, #0x14]
	str r3, [r1, #0x1c]
	str r2, [r1, #0x3e0]
	bl Boss7__LoadAssets
	ldr r0, [sp, #0x14]
	add r0, r0, #0x3a8
	bl BossHelpers__InitLights
	bl BossHelpers__Model__InitSystem
	mov r0, #0x400000
	bl SetSpatialAudioDropoffRate
	ldr r0, [sp, #0x14]
	mov r1, #0
	add r0, r0, #0x400
	bl AnimatorMDL__Init
	mov r2, #0
	ldr r0, [sp, #0x14]
	ldr r1, =gBossAssetFileList
	str r2, [sp]
	ldr r1, [r1, #8]
	add r0, r0, #0x400
	mov r3, r2
	bl AnimatorMDL__SetResource
	ldr r2, =0x0004058A
	ldr r0, [sp, #0x14]
	mov r1, #0xa
	str r2, [r0, #0x418]
	str r2, [r0, #0x41c]
	str r2, [r0, #0x420]
	ldr r0, =g_obj
	mov r3, #0
	strb r1, [r0, #0x60]
	str r3, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	str r3, [sp, #0xc]
	mov r0, #0x134
	add r1, r5, #0x40000
	sub r2, r4, #0x1000
	str r3, [sp, #0x10]
	bl GameObject__SpawnObject
	ldr r1, [sp, #0x14]
	mov r3, #0
	str r0, [r1, #0x370]
	str r1, [r0, #0x370]
	str r3, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	str r3, [sp, #0xc]
	ldr r0, =0x00000137
	add r1, r5, #0x60000
	sub r2, r4, #0x1000
	str r3, [sp, #0x10]
	bl GameObject__SpawnObject
	ldr r1, [sp, #0x14]
	ldr r2, =Boss7Stage__State_Init
	str r0, [r1, #0x374]
	str r1, [r0, #0x370]
	ldr r0, [sp, #0x14]
	ldr r1, =gGameArchiveStage
	str r2, [r0, #0x38c]
	ldr r2, [r1, #0]
	ldr r1, =boss7Stage__archiveName
	add r0, sp, #0x18
	bl NNS_FndMountArchive
	add r0, sp, #0x18
	mov r1, #0x19
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dResDefaultSetup
	add r0, sp, #0x18
	mov r1, #0xa
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dResDefaultSetup
	add r0, sp, #0x18
	mov r1, #0xe
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dResDefaultSetup
	add r0, sp, #0x18
	mov r1, #9
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dResDefaultSetup
	add r0, sp, #0x18
	bl NNS_FndUnmountArchive
	ldr r2, =gGameArchiveStage
	ldr r1, =aBsef7FlameBac
	ldr r2, [r2, #0]
	mov r0, #0
	bl ObjDataLoad
	mov r7, r0
	ldr r0, [sp, #0x14]
	ldr r10, [sp, #0x14]
	add r0, r0, #0x288
	mov r11, #0
	add r9, r0, #0x400
_0215CAFC:
	mov r0, r7
	bl Sprite__GetTextureSize
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r1, #0
	bl VRAMSystem__AllocTexture
	mov r4, r0
	mov r0, r7
	bl Sprite__GetPaletteSize
	mov r1, #0
	bl VRAMSystem__AllocPalette
	mov r1, #0
	stmia sp, {r1, r4}
	str r0, [sp, #8]
	mov r0, r9
	mov r2, r7
	mov r3, r1
	bl AnimatorSprite3D__Init
	ldr r0, [r10, #0x754]
	add r5, r10, #0x354
	orr r0, r0, #4
	add r8, r11, #1
	str r0, [r10, #0x754]
	add r4, r10, #0x700
	mov r6, #0
_0215CB60:
	ldrh r0, [r4, #0x26]
	mov r1, r6
	mov r2, r6
	add r0, r0, #1
	cmp r0, r8
	ldr r0, [r5, #0x400]
	orrlt r0, r0, #0x18
	bicge r0, r0, #0x18
	str r0, [r5, #0x400]
	mov r0, r9
	bl AnimatorSprite3D__ProcessAnimation
	ldrh r0, [r4, #0x26]
	cmp r8, r0
	bne _0215CB60
	add r11, r11, #1
	cmp r11, #0xa
	add r9, r9, #0x104
	add r10, r10, #0x104
	blt _0215CAFC
	ldr r0, [sp, #0x14]
	add sp, sp, #0x80
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Makes a saw blade at a place, rolling to the side its type says.
NONMATCH_FUNC Boss7Saw *Boss7Saw__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    Task *task;
    Boss7Saw *work;
    OBS_RECT_WORK *collider;
    NNSFndArchive arc;

    task = TaskCreate(StageTask_Main, Boss7Saw__Destructor, TASK_FLAG_NONE, 0, BOSS7_TASK_PRIORITY, TASK_GROUP(2), Boss7Saw);
    work = TaskGetWork(task, Boss7Saw);
    MI_CpuFill8(work, 0, sizeof(Boss7Saw));
    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

    work->gameWork.objWork.state     = (StageTaskState)Boss7Saw__State_Active;
    work->gameWork.objWork.ppOut     = (StageTaskOutFunc)Boss7Saw__Draw;
    work->gameWork.objWork.ppCollide = (StageTaskCollideFunc)Boss7Saw__Collide;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    work->gameWork.objWork.moveFlag = STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT
                                      | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_USE_SLOPE_ACCELERATION | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_IDLE_ACCELERATION
                                      | STAGE_TASK_MOVE_FLAG_LIMIT_MAP_BOUNDS;
    work->gameWork.objWork.position.x = x;
    work->gameWork.objWork.position.y = y;
    work->type                        = type;

    collider = &work->gameWork.colliders[1];
    ObjRect__SetBox2D(&collider->rect, Boss7__hitboxes[BOSS7_BOX_SAW][0], Boss7__hitboxes[BOSS7_BOX_SAW][1], Boss7__hitboxes[BOSS7_BOX_SAW][2], Boss7__hitboxes[BOSS7_BOX_SAW][3]);
    collider->groupFlags = BOSS7_GROUP_FLAGS;
    ObjRect__SetAttackStat(collider, OBS_RECT_WORK_ATTR_NORMAL, BOSS7_ATTACK_POWER);
    ObjRect__SetDefenceStat(collider, 0, BOSS7_DEFENCE_POWER);
    collider->parent = &work->gameWork.objWork;

    work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    StageTask__SetHitbox(&work->gameWork.objWork, -4, -4, 4, 4);

    NNS_FndMountArchive(&arc, boss7Stage__archiveName, gGameArchiveStage);
    AnimatorMDL__Init(&work->aniSaw, ANIMATOR_FLAG_NONE);
    AnimatorMDL__SetResource(&work->aniSaw, NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_SAW_MODEL), 0, FALSE, FALSE);
    work->aniSaw.work.scale.x = 0;
    work->aniSaw.work.scale.y = 0;
    work->aniSaw.work.scale.z = 0;
    NNS_FndUnmountArchive(&arc);

    StageTask__InitSeqPlayer(&work->gameWork.objWork);
    Boss7Saw__State_Init(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0x74
	mov r4, #0x1500
	mov r5, r0
	str r4, [sp]
	mov r0, #2
	mov r8, r1
	mov r7, r2
	str r0, [sp, #4]
	ldr r4, =0x000004D8
	ldr r0, =StageTask_Main
	ldr r1, =Boss7Saw__Destructor
	mov r2, #0
	mov r6, r3
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	ldr r2, =0x000004D8
	mov r4, r0
	mov r1, #0
	bl MI_CpuFill8
	mov r1, r5
	mov r0, r4
	mov r2, r8
	mov r3, r7
	bl GameObject__InitFromObject
	ldr r1, =Boss7Saw__State_Active
	ldr r0, =Boss7Saw__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r1, =Boss7Saw__Collide
	ldr r0, =0x000E03C0
	str r1, [r4, #0x108]
	ldr r1, [r4, #0x18]
	ldr r3, =Boss7__hitboxes
	orr r1, r1, #0x10
	str r1, [r4, #0x18]
	bic r1, r0, #0x10
	ldr r0, =0xEFFF1FE0
	add r5, r4, #0x258
	and r0, r1, r0
	str r0, [r4, #0x1c]
	str r8, [r4, #0x44]
	str r7, [r4, #0x48]
	str r6, [r4, #0x36c]
	ldrsh r1, [r3, #6]
	mov r0, r5
	str r1, [sp]
	ldrsh r1, [r3, #0]
	ldrsh r2, [r3, #2]
	ldrsh r3, [r3, #4]
	bl ObjRect__SetBox2D
	ldr r1, =0x00000102
	mov r0, r5
	strh r1, [r5, #0x34]
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	mov r0, r5
	mov r1, #0
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	str r4, [r5, #0x1c]
	ldr r0, [r4, #0x230]
	bic r0, r0, #4
	str r0, [r4, #0x230]
	ldr r0, [r4, #0x2b0]
	bic r0, r0, #4
	str r0, [r4, #0x2b0]
	mov r3, #4
	sub r1, r3, #8
	mov r0, r4
	mov r2, r1
	str r3, [sp]
	bl StageTask__SetHitbox
	ldr r1, =gGameArchiveStage
	add r0, sp, #0xc
	ldr r2, [r1, #0]
	ldr r1, =boss7Stage__archiveName
	bl NNS_FndMountArchive
	add r0, r4, #0x394
	mov r1, #0
	bl AnimatorMDL__Init
	add r0, sp, #0xc
	mov r1, #9
	bl NNS_FndGetArchiveFileByIndex
	mov r2, #0
	mov r1, r0
	add r0, r4, #0x394
	mov r3, r2
	str r2, [sp]
	bl AnimatorMDL__SetResource
	mov r0, #0
	str r0, [r4, #0x3ac]
	str r0, [r4, #0x3b0]
	str r0, [r4, #0x3b4]
	add r0, sp, #0xc
	bl NNS_FndUnmountArchive
	mov r0, r4
	bl StageTask__InitSeqPlayer
	mov r0, r4
	bl Boss7Saw__State_Init
	mov r0, r4
	add sp, sp, #0x74
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Makes Captain Whisker: his five boxes, his model and the joints the game reads back.
NONMATCH_FUNC Boss7Whisker *Boss7Whisker__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    Task *task;
    Boss7Whisker *work;
    OBS_RECT_WORK *body, *body2, *weak, *attack;

    task = TaskCreate(StageTask_Main, Boss7Whisker__Destructor, TASK_FLAG_NONE, 0, BOSS7_TASK_PRIORITY, TASK_GROUP(2), Boss7Whisker);
    work = TaskGetWork(task, Boss7Whisker);
    MI_CpuFill8(work, 0, sizeof(Boss7Whisker));
    GameObject__InitFromObject(&work->gameWork, mapObject, 0, y);

    work->gameWork.objWork.state     = (StageTaskState)Boss7Whisker__State_Active;
    work->gameWork.objWork.ppOut     = (StageTaskOutFunc)Boss7Whisker__Draw;
    work->gameWork.objWork.ppCollide = (StageTaskCollideFunc)Boss7Whisker__Collide;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES
                                       | STAGE_TASK_MOVE_FLAG_LIMIT_MAP_BOUNDS;
    work->health                      = BOSS7_HEALTH;
    work->gameWork.objWork.position.x = x;
    work->gameWork.objWork.position.y = y;
    Boss7__LoadAssets(&work->assets);

    body = &work->headColliders[0];
    ObjRect__SetAttackStat(body, OBS_RECT_WORK_ATTR_NORMAL, 0);
    ObjRect__SetDefenceStat(body, 0, BOSS7_DEFENCE_POWER);
    ObjRect__SetBox2D(&body->rect, Boss7__hitboxes[BOSS7_BOX_WHISKER_BODY][0], Boss7__hitboxes[BOSS7_BOX_WHISKER_BODY][1], Boss7__hitboxes[BOSS7_BOX_WHISKER_BODY][2],
                      Boss7__hitboxes[BOSS7_BOX_WHISKER_BODY][3]);
    body->parent     = &work->gameWork.objWork;
    body->onDefend   = Boss7Whisker__OnDefend_2160D58;
    body->groupFlags = BOSS7_GROUP_FLAGS;
    body->flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;

    body2 = &work->hipColliders[0];
    ObjRect__SetAttackStat(body2, OBS_RECT_WORK_ATTR_NORMAL, 0);
    ObjRect__SetDefenceStat(body2, 0, BOSS7_DEFENCE_POWER);
    ObjRect__SetBox2D(&body2->rect, Boss7__hitboxes[BOSS7_BOX_WHISKER_BODY2][0], Boss7__hitboxes[BOSS7_BOX_WHISKER_BODY2][1], Boss7__hitboxes[BOSS7_BOX_WHISKER_BODY2][2],
                      Boss7__hitboxes[BOSS7_BOX_WHISKER_BODY2][3]);
    body2->parent     = &work->gameWork.objWork;
    body2->onDefend   = Boss7Whisker__OnDefend_2160D58;
    body2->groupFlags = BOSS7_GROUP_FLAGS;
    body2->flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;

    weak = &work->headColliders[1];
    ObjRect__SetAttackStat(weak, OBS_RECT_WORK_ATTR_NORMAL, BOSS7_ATTACK_POWER);
    ObjRect__SetDefenceStat(weak, 0, BOSS7_DEFENCE_POWER);
    ObjRect__SetBox2D(&weak->rect, Boss7__hitboxes[BOSS7_BOX_WHISKER_WEAK][0], Boss7__hitboxes[BOSS7_BOX_WHISKER_WEAK][1], Boss7__hitboxes[BOSS7_BOX_WHISKER_WEAK][2],
                      Boss7__hitboxes[BOSS7_BOX_WHISKER_WEAK][3]);
    weak->parent     = &work->gameWork.objWork;
    weak->onAttack   = Boss7Whisker__OnHit_2160F60;
    weak->groupFlags = BOSS7_GROUP_FLAGS;
    weak->flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

    attack = &work->hipColliders[1];
    ObjRect__SetAttackStat(attack, OBS_RECT_WORK_ATTR_NORMAL, BOSS7_ATTACK_POWER);
    ObjRect__SetDefenceStat(attack, 0, BOSS7_DEFENCE_POWER);
    ObjRect__SetBox2D(&attack->rect, Boss7__hitboxes[BOSS7_BOX_WHISKER_ATTACK][0], Boss7__hitboxes[BOSS7_BOX_WHISKER_ATTACK][1], Boss7__hitboxes[BOSS7_BOX_WHISKER_ATTACK][2],
                      Boss7__hitboxes[BOSS7_BOX_WHISKER_ATTACK][3]);
    attack->parent     = &work->gameWork.objWork;
    attack->onAttack   = Boss7Whisker__OnHit_2160F60;
    attack->groupFlags = BOSS7_GROUP_FLAGS;
    attack->flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

    AnimatorMDL__Init(&work->aniBody, ANIMATOR_FLAG_NONE);
    AnimatorMDL__SetResource(&work->aniBody, gBossAssetFileList[0].fileData, BOSS7_MODEL_WHISKER, FALSE, FALSE);
    work->aniBody.work.scale.x        = BOSS7_MODEL_SCALE;
    work->aniBody.work.scale.y        = BOSS7_MODEL_SCALE;
    work->aniBody.work.scale.z        = BOSS7_MODEL_SCALE;
    work->aniBody.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
    NNS_G3dRenderObjSetCallBack(&work->aniBody.renderObj, BossHelpers__Model__RenderCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_C);
    BossHelpers__Model__Init(work->aniBody.renderObj.resMdl, aHip, BOSS7_MTX_WHISKER_HIP, NULL, NULL);
    BossHelpers__Model__Init(work->aniBody.renderObj.resMdl, aHead_1, BOSS7_MTX_WHISKER_HEAD, NULL, NULL);
    BossHelpers__Model__Init(work->aniBody.renderObj.resMdl, aLElbow_0, BOSS7_MTX_WHISKER_LELBOW, NULL, NULL);
    BossHelpers__Model__Init(work->aniBody.renderObj.resMdl, aRElbow_0, BOSS7_MTX_WHISKER_RELBOW, NULL, NULL);

    StageTask__SetHitbox(&work->gameWork.objWork, -8, -10, 8, -2);
    Boss7Whisker__State2_2166D68(work);
    StageTask__InitSeqPlayer(&work->gameWork.objWork);
    Boss7Whisker__Action_21611C4(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r3, #0x1500
	mov r7, r0
	mov r6, r1
	mov r5, r2
	mov r2, #0
	str r3, [sp]
	mov r4, #2
	ldr r0, =StageTask_Main
	ldr r1, =Boss7Whisker__Destructor
	mov r3, r2
	str r4, [sp, #4]
	mov r4, #0xb90
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r1, #0
	mov r2, #0xb90
	bl MI_CpuFill8
	mov r1, r7
	mov r0, r4
	mov r2, #0
	mov r3, r5
	bl GameObject__InitFromObject
	ldr r1, =Boss7Whisker__State_Active
	ldr r0, =Boss7Whisker__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r0, =Boss7Whisker__Collide
	mov r2, #0x400
	str r0, [r4, #0x108]
	ldr r0, [r4, #0x18]
	add r1, r4, #0x300
	orr r0, r0, #0x10
	str r0, [r4, #0x18]
	ldr r3, [r4, #0x1c]
	add r0, r4, #0x364
	orr r3, r3, #0x280
	orr r3, r3, #0x88000
	str r3, [r4, #0x1c]
	strh r2, [r1, #0xd2]
	str r6, [r4, #0x44]
	str r5, [r4, #0x48]
	bl Boss7__LoadAssets
	add r5, r4, #0x3f8
	mov r0, r5
	mov r1, #2
	mov r2, #0
	bl ObjRect__SetAttackStat
	mov r0, r5
	mov r1, #0
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	ldr r3, =Boss7__hitboxes
	mov r0, r5
	ldrsh r1, [r3, #0x2e]
	str r1, [sp]
	ldrsh r1, [r3, #0x28]
	ldrsh r2, [r3, #0x2a]
	ldrsh r3, [r3, #0x2c]
	bl ObjRect__SetBox2D
	str r4, [r5, #0x1c]
	ldr r1, =Boss7Whisker__OnDefend_2160D58
	ldr r0, =0x00000102
	str r1, [r5, #0x24]
	strh r0, [r5, #0x34]
	ldr r1, [r5, #0x18]
	add r0, r4, #0xb8
	orr r1, r1, #0x400
	str r1, [r5, #0x18]
	add r6, r0, #0x400
	mov r0, r6
	mov r1, #2
	mov r2, #0
	bl ObjRect__SetAttackStat
	mov r0, r6
	mov r1, #0
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	ldr r3, =Boss7__hitboxes
	mov r0, r6
	ldrsh r1, [r3, #0x46]
	str r1, [sp]
	ldrsh r1, [r3, #0x40]
	ldrsh r2, [r3, #0x42]
	ldrsh r3, [r3, #0x44]
	bl ObjRect__SetBox2D
	add r0, r4, #0x38
	add r5, r0, #0x400
	ldr r1, =Boss7Whisker__OnDefend_2160D58
	str r4, [r6, #0x1c]
	ldr r0, =0x00000102
	str r1, [r6, #0x24]
	strh r0, [r6, #0x34]
	ldr r1, [r6, #0x18]
	mov r0, r5
	orr r2, r1, #0x400
	mov r1, #2
	str r2, [r6, #0x18]
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	mov r0, r5
	mov r1, #0
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	ldr r3, =Boss7__hitboxes
	mov r0, r5
	ldrsh r1, [r3, #0x36]
	str r1, [sp]
	ldrsh r1, [r3, #0x30]
	ldrsh r2, [r3, #0x32]
	ldrsh r3, [r3, #0x34]
	bl ObjRect__SetBox2D
	str r4, [r5, #0x1c]
	ldr r1, =Boss7Whisker__OnHit_2160F60
	ldr r0, =0x00000102
	str r1, [r5, #0x20]
	strh r0, [r5, #0x34]
	ldr r1, [r5, #0x18]
	add r0, r4, #0xf8
	bic r1, r1, #4
	str r1, [r5, #0x18]
	add r5, r0, #0x400
	mov r0, r5
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	mov r0, r5
	mov r1, #0
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	ldr r3, =Boss7__hitboxes
	mov r0, r5
	ldrsh r1, [r3, #0x4e]
	str r1, [sp]
	ldrsh r1, [r3, #0x48]
	ldrsh r2, [r3, #0x4a]
	ldrsh r3, [r3, #0x4c]
	bl ObjRect__SetBox2D
	str r4, [r5, #0x1c]
	ldr r1, =Boss7Whisker__OnHit_2160F60
	ldr r0, =0x00000102
	str r1, [r5, #0x20]
	strh r0, [r5, #0x34]
	ldr r0, [r5, #0x18]
	add r6, r4, #0x24c
	bic r0, r0, #4
	str r0, [r5, #0x18]
	add r0, r6, #0x800
	mov r1, #0
	bl AnimatorMDL__Init
	mov r2, #0
	ldr r0, =gBossAssetFileList
	str r2, [sp]
	ldr r1, [r0, #0]
	mov r3, r2
	add r0, r6, #0x800
	bl AnimatorMDL__SetResource
	ldr r1, =0x000034CC
	mov r0, #4
	str r1, [r6, #0x818]
	str r1, [r6, #0x81c]
	str r1, [r6, #0x820]
	ldr r1, =BossHelpers__Model__RenderCallback
	strb r0, [r6, #0x80a]
	mov r5, #3
	add r0, r6, #0x890
	mov r2, #0
	mov r3, #6
	str r5, [sp]
	bl NNS_G3dRenderObjSetCallBack
	mov r3, #0
	str r3, [sp]
	ldr r0, [r6, #0x894]
	ldr r1, =aHip
	mov r2, #0x1e
	bl BossHelpers__Model__Init
	mov r3, #0
	str r3, [sp]
	ldr r0, [r6, #0x894]
	ldr r1, =aHead_1
	mov r2, #0x1d
	bl BossHelpers__Model__Init
	mov r3, #0
	str r3, [sp]
	ldr r0, [r6, #0x894]
	ldr r1, =aLElbow_0
	mov r2, #0x1c
	bl BossHelpers__Model__Init
	mov r3, #0
	str r3, [sp]
	ldr r0, [r6, #0x894]
	ldr r1, =aRElbow_0
	mov r2, #0x1b
	bl BossHelpers__Model__Init
	mvn r2, #1
	str r2, [sp]
	mov r0, r4
	sub r1, r2, #6
	sub r2, r2, #8
	mov r3, #8
	bl StageTask__SetHitbox
	mov r0, r4
	bl Boss7Whisker__State2_2166D68
	mov r0, r4
	bl StageTask__InitSeqPlayer
	mov r0, r4
	bl Boss7Whisker__Action_21611C4
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes one of the rockets: its box, the model the type picks and the fire behind it.
NONMATCH_FUNC Boss7Rocket *Boss7Rocket__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    Task *task;
    Boss7Rocket *work;
    OBS_RECT_WORK *collider;
    NNSFndArchive arc;
    NNSG3dResFileHeader *texAnim;

    task = TaskCreate(StageTask_Main, Boss7Rocket__Destructor, TASK_FLAG_NONE, 0, BOSS7_TASK_PRIORITY, TASK_GROUP(2), Boss7Rocket);
    work = TaskGetWork(task, Boss7Rocket);
    MI_CpuFill8(work, 0, sizeof(Boss7Rocket));
    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

    work->gameWork.objWork.state     = (StageTaskState)Boss7Rocket__State_Active;
    work->gameWork.objWork.ppOut     = (StageTaskOutFunc)Boss7Rocket__Draw;
    work->gameWork.objWork.ppCollide = (StageTaskCollideFunc)Boss7Rocket__Collide;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS
                                       | STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS;
    work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    work->gameWork.objWork.position.x = x;
    work->gameWork.objWork.position.y = y;
    work->type                        = type;
    Boss7__LoadAssets(&work->assets);

    collider = &work->gameWork.colliders[1];
    ObjRect__SetBox3D(&collider->rect, Boss7__hitboxes[BOSS7_BOX_ROCKET][0], Boss7__hitboxes[BOSS7_BOX_ROCKET][1], -0x18, Boss7__hitboxes[BOSS7_BOX_ROCKET][2], Boss7__hitboxes[BOSS7_BOX_ROCKET][3],
                      0x18);
    collider->groupFlags = BOSS7_GROUP_FLAGS;
    ObjRect__SetAttackStat(collider, OBS_RECT_WORK_ATTR_NORMAL, BOSS7_ATTACK_POWER);
    ObjRect__SetDefenceStat(collider, 0, BOSS7_DEFENCE_POWER);
    collider->parent   = &work->gameWork.objWork;
    collider->onAttack = Boss7Rocket__OnHit;
    collider->flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

    AnimatorMDL__Init(&work->aniRocket, ANIMATOR_FLAG_NONE);
    if (work->type == 0)
        AnimatorMDL__SetResource(&work->aniRocket, gBossAssetFileList[0].fileData, BOSS7_MODEL_ROCKET_UPPER, FALSE, FALSE);
    else if (work->type == 1)
        AnimatorMDL__SetResource(&work->aniRocket, gBossAssetFileList[0].fileData, BOSS7_MODEL_ROCKET_LOWER, FALSE, FALSE);
    work->aniRocket.work.scale.x        = BOSS7_MODEL_SCALE;
    work->aniRocket.work.scale.y        = BOSS7_MODEL_SCALE;
    work->aniRocket.work.scale.z        = BOSS7_MODEL_SCALE;
    work->aniRocket.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
    NNS_G3dRenderObjSetCallBack(&work->aniRocket.renderObj, BossHelpers__Model__RenderCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_C);

    NNS_FndMountArchive(&arc, boss7Stage__archiveName, gGameArchiveStage);
    AnimatorMDL__Init(&work->aniFire, ANIMATOR_FLAG_NONE);
    AnimatorMDL__SetResource(&work->aniFire, NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_FIRE_MODEL), 0, FALSE, FALSE);
    BossHelpers__SetAnimation(&work->aniFire, B3D_ANIM_JOINT_ANIM, NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_FIRE_JOINT), 0, NULL, TRUE);
    texAnim = NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_FIRE_TEXANIM);
    BossHelpers__SetAnimation(&work->aniFire, B3D_ANIM_PAT_ANIM, texAnim, 0, NNS_G3dGetTex(NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_FIRE_MODEL)), TRUE);
    work->aniFire.work.scale.x = BOSS7_MODEL_SCALE;
    work->aniFire.work.scale.y = BOSS7_MODEL_SCALE;
    work->aniFire.work.scale.z = BOSS7_MODEL_SCALE;
    NNS_FndUnmountArchive(&arc);

    StageTask__InitSeqPlayer(&work->gameWork.objWork);
    Boss7Rocket__Action_Launch(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0x74
	mov r4, #0x1500
	mov r8, r0
	str r4, [sp]
	mov r0, #2
	mov r7, r1
	mov r6, r2
	str r0, [sp, #4]
	ldr r4, =0x0000063C
	ldr r0, =StageTask_Main
	ldr r1, =Boss7Rocket__Destructor
	mov r2, #0
	mov r5, r3
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	ldr r2, =0x0000063C
	mov r4, r0
	mov r1, #0
	bl MI_CpuFill8
	mov r1, r8
	mov r0, r4
	mov r2, r7
	mov r3, r6
	bl GameObject__InitFromObject
	ldr r1, =Boss7Rocket__State_Active
	ldr r0, =Boss7Rocket__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r1, =Boss7Rocket__Collide
	add r0, r4, #0x364
	str r1, [r4, #0x108]
	ldr r1, [r4, #0x18]
	orr r1, r1, #0x10
	str r1, [r4, #0x18]
	ldr r1, [r4, #0x1c]
	orr r1, r1, #0x1340
	bic r1, r1, #0x80
	str r1, [r4, #0x1c]
	str r7, [r4, #0x44]
	str r6, [r4, #0x48]
	str r5, [r4, #0x374]
	bl Boss7__LoadAssets
	ldr r2, =Boss7__hitboxes
	mov r1, #0x18
	ldrsh r6, [r2, #0x14]
	add r5, r4, #0x258
	sub r3, r1, #0x30
	str r6, [sp]
	ldrsh r6, [r2, #0x16]
	mov r0, r5
	str r6, [sp, #4]
	str r1, [sp, #8]
	ldrsh r1, [r2, #0x10]
	ldrsh r2, [r2, #0x12]
	bl ObjRect__SetBox3D
	ldr r1, =0x00000102
	mov r0, r5
	strh r1, [r5, #0x34]
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	mov r0, r5
	mov r1, #0
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	ldr r0, =Boss7Rocket__OnHit
	str r4, [r5, #0x1c]
	str r0, [r5, #0x20]
	ldr r0, [r5, #0x18]
	add r6, r4, #0x3b4
	bic r1, r0, #4
	str r1, [r5, #0x18]
	mov r0, r6
	mov r1, #0
	bl AnimatorMDL__Init
	ldr r0, [r4, #0x374]
	cmp r0, #0
	bne _0215D2C0
	mov r3, #0
	ldr r0, =gBossAssetFileList
	str r3, [sp]
	ldr r1, [r0, #0]
	mov r0, r6
	mov r2, #2
	bl AnimatorMDL__SetResource
	b _0215D2E4
_0215D2C0:
	cmp r0, #1
	bne _0215D2E4
	mov r3, #0
	ldr r0, =gBossAssetFileList
	str r3, [sp]
	ldr r1, [r0, #0]
	mov r0, r6
	mov r2, #3
	bl AnimatorMDL__SetResource
_0215D2E4:
	ldr r1, =0x000034CC
	mov r0, #4
	str r1, [r6, #0x18]
	str r1, [r6, #0x1c]
	str r1, [r6, #0x20]
	strb r0, [r6, #0xa]
	mov r5, #3
	ldr r1, =BossHelpers__Model__RenderCallback
	add r0, r6, #0x90
	mov r2, #0
	mov r3, #6
	str r5, [sp]
	bl NNS_G3dRenderObjSetCallBack
	ldr r1, =gGameArchiveStage
	add r0, sp, #0xc
	ldr r2, [r1, #0]
	ldr r1, =boss7Stage__archiveName
	bl NNS_FndMountArchive
	add r5, r4, #0xf8
	add r0, r5, #0x400
	mov r1, #0
	bl AnimatorMDL__Init
	add r0, sp, #0xc
	mov r1, #0x19
	bl NNS_FndGetArchiveFileByIndex
	mov r2, #0
	mov r1, r0
	add r0, r5, #0x400
	mov r3, r2
	str r2, [sp]
	bl AnimatorMDL__SetResource
	add r0, sp, #0xc
	mov r1, #0x1a
	bl NNS_FndGetArchiveFileByIndex
	mov r1, #0
	mov r2, r0
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	add r0, r5, #0x400
	mov r3, r1
	bl BossHelpers__SetAnimation
	add r0, sp, #0xc
	mov r1, #0x1b
	bl NNS_FndGetArchiveFileByIndex
	mov r6, r0
	add r0, sp, #0xc
	mov r1, #0x19
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dGetTex
	str r0, [sp]
	mov r0, #1
	str r0, [sp, #4]
	mov r2, r6
	add r0, r5, #0x400
	mov r1, #2
	mov r3, #0
	bl BossHelpers__SetAnimation
	ldr r0, =0x000034CC
	str r0, [r5, #0x418]
	str r0, [r5, #0x41c]
	str r0, [r5, #0x420]
	add r0, sp, #0xc
	bl NNS_FndUnmountArchive
	mov r0, r4
	bl StageTask__InitSeqPlayer
	mov r0, r4
	bl Boss7Rocket__Action_Launch
	mov r0, r4
	add sp, sp, #0x74
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Makes a stream of flames, with a box for each of its balls of fire.
NONMATCH_FUNC Boss7Flames *Boss7Unknown__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    Task *task;
    Boss7Flames *work;

    task = TaskCreate(StageTask_Main, Boss7Flames__Destructor, TASK_FLAG_NONE, 0, BOSS7_TASK_PRIORITY, TASK_GROUP(2), Boss7Flames);
    work = TaskGetWork(task, Boss7Flames);
    MI_CpuFill8(work, 0, sizeof(Boss7Flames));
    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

    work->gameWork.objWork.state     = (StageTaskState)Boss7Flames__State_Active;
    work->gameWork.objWork.ppOut     = (StageTaskOutFunc)Boss7Flames__Draw;
    work->gameWork.objWork.ppCollide = (StageTaskCollideFunc)Boss7Flames__Collide;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_X_COLLISION_CHECK
                                       | STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    work->gameWork.objWork.position.x = x;
    work->gameWork.objWork.position.y = y;
    work->type                        = type;

    for (s32 i = 0; i < 15; i++)
    {
        Boss7Flame *flame = &work->flames[i];

        ObjRect__SetBox2D(&flame->collider.rect, Boss7__hitboxes[BOSS7_BOX_FLAMES][0], Boss7__hitboxes[BOSS7_BOX_FLAMES][1], Boss7__hitboxes[BOSS7_BOX_FLAMES][2],
                          Boss7__hitboxes[BOSS7_BOX_FLAMES][3]);
        flame->collider.groupFlags = BOSS7_GROUP_FLAGS;
        ObjRect__SetAttackStat(&flame->collider, OBS_RECT_WORK_ATTR_NORMAL, BOSS7_ATTACK_POWER);
        ObjRect__SetDefenceStat(&flame->collider, 0, BOSS7_DEFENCE_POWER);
        flame->collider.parent   = &work->gameWork.objWork;
        flame->collider.onAttack = Boss7Flames__OnHit;
        flame->collider.flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    }
    work->loaded = FALSE;

    if (type == 0)
        Boss7Flames__Action_Blow(work);
    else if (type == 1)
        Boss7Flames__Action_Crawl(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0xc
	mov r7, #0x1500
	mov r6, r0
	str r7, [sp]
	mov r0, #2
	mov r5, r1
	mov r4, r2
	str r0, [sp, #4]
	ldr r7, =0x00000904
	ldr r0, =StageTask_Main
	ldr r1, =Boss7Flames__Destructor
	mov r2, #0
	mov r10, r3
	mov r3, r2
	str r7, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	ldr r2, =0x00000904
	mov r7, r0
	mov r1, #0
	bl MI_CpuFill8
	mov r1, r6
	mov r0, r7
	mov r2, r5
	mov r3, r4
	bl GameObject__InitFromObject
	ldr r1, =Boss7Flames__State_Active
	ldr r0, =Boss7Flames__Draw
	str r1, [r7, #0xf4]
	str r0, [r7, #0xfc]
	ldr r0, =Boss7Flames__Collide
	ldr r6, =0x00000102
	str r0, [r7, #0x108]
	ldr r0, [r7, #0x18]
	mov r8, #0
	orr r0, r0, #0x10
	str r0, [r7, #0x18]
	ldr r0, [r7, #0x1c]
	add r9, r7, #0x3b4
	orr r0, r0, #0x9700
	bic r0, r0, #0x80
	str r0, [r7, #0x1c]
	str r5, [r7, #0x44]
	str r4, [r7, #0x48]
	ldr r5, =Boss7Flames__OnHit
	ldr r4, =Boss7__hitboxes
	str r10, [r7, #0x374]
	mov r11, #2
_0215D4FC:
	ldrsh r1, [r4, #0xe]
	add r0, r9, #0xc
	str r1, [sp]
	ldrsh r1, [r4, #8]
	ldrsh r2, [r4, #0xa]
	ldrsh r3, [r4, #0xc]
	bl ObjRect__SetBox2D
	add r0, r9, #0xc
	mov r1, r11
	mov r2, #0x40
	strh r6, [r9, #0x40]
	bl ObjRect__SetAttackStat
	add r0, r9, #0xc
	mov r1, #0
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	str r7, [r9, #0x28]
	str r5, [r9, #0x2c]
	ldr r0, [r9, #0x24]
	add r8, r8, #1
	bic r0, r0, #4
	str r0, [r9, #0x24]
	cmp r8, #0xf
	add r9, r9, #0x58
	blt _0215D4FC
	mov r0, #0
	str r0, [r7, #0x3b0]
	cmp r10, #0
	bne _0215D57C
	mov r0, r7
	bl Boss7Flames__Action_Blow
	b _0215D58C
_0215D57C:
	cmp r10, #1
	bne _0215D58C
	mov r0, r7
	bl Boss7Flames__Action_Crawl
_0215D58C:
	mov r0, r7
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Makes Johnny: like Whisker, with two more models of the archive.
NONMATCH_FUNC Boss7Johnny *Boss7Johnny__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    Task *task;
    Boss7Johnny *work;
    OBS_RECT_WORK *body, *body2, *weak, *attack;
    NNSFndArchive arc;
    NNSG3dResFileHeader *texAnim;

    task = TaskCreate(StageTask_Main, Boss7Johnny__Destructor, TASK_FLAG_NONE, 0, BOSS7_TASK_PRIORITY, TASK_GROUP(2), Boss7Johnny);
    work = TaskGetWork(task, Boss7Johnny);
    MI_CpuFill8(work, 0, sizeof(Boss7Johnny));
    GameObject__InitFromObject(&work->gameWork, mapObject, 0, y);

    work->gameWork.objWork.state     = (StageTaskState)Boss7Johnny__State_Active;
    work->gameWork.objWork.ppOut     = (StageTaskOutFunc)Boss7Johnny__Draw;
    work->gameWork.objWork.ppCollide = (StageTaskCollideFunc)Boss7Johnny__Collide;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS
                                       | STAGE_TASK_MOVE_FLAG_LIMIT_MAP_BOUNDS;
    work->health                      = BOSS7_HEALTH;
    work->gameWork.objWork.position.x = x;
    work->gameWork.objWork.position.y = y;
    Boss7__LoadAssets(&work->assets);

    body = &work->headColliders[0];
    ObjRect__SetAttackStat(body, OBS_RECT_WORK_ATTR_NORMAL, 0);
    ObjRect__SetDefenceStat(body, 0, BOSS7_DEFENCE_POWER);
    ObjRect__SetBox2D(&body->rect, Boss7__hitboxes[BOSS7_BOX_JOHNNY_BODY][0], Boss7__hitboxes[BOSS7_BOX_JOHNNY_BODY][1], Boss7__hitboxes[BOSS7_BOX_JOHNNY_BODY][2],
                      Boss7__hitboxes[BOSS7_BOX_JOHNNY_BODY][3]);
    body->parent     = &work->gameWork.objWork;
    body->onDefend   = Boss7Johnny__OnDefend_2164BAC;
    body->groupFlags = BOSS7_GROUP_FLAGS;
    body->flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;

    body2 = &work->hipColliders[0];
    ObjRect__SetAttackStat(body2, OBS_RECT_WORK_ATTR_NORMAL, 0);
    ObjRect__SetDefenceStat(body2, 0, BOSS7_DEFENCE_POWER);
    ObjRect__SetBox2D(&body2->rect, Boss7__hitboxes[BOSS7_BOX_JOHNNY_BODY2][0], Boss7__hitboxes[BOSS7_BOX_JOHNNY_BODY2][1], Boss7__hitboxes[BOSS7_BOX_JOHNNY_BODY2][2],
                      Boss7__hitboxes[BOSS7_BOX_JOHNNY_BODY2][3]);
    body2->parent     = &work->gameWork.objWork;
    body2->onDefend   = Boss7Johnny__OnDefend_2164BAC;
    body2->groupFlags = BOSS7_GROUP_FLAGS;
    body2->flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR;

    weak = &work->headColliders[1];
    ObjRect__SetAttackStat(weak, OBS_RECT_WORK_ATTR_NORMAL, BOSS7_ATTACK_POWER);
    ObjRect__SetDefenceStat(weak, 0, BOSS7_DEFENCE_POWER);
    ObjRect__SetBox2D(&weak->rect, Boss7__hitboxes[BOSS7_BOX_JOHNNY_WEAK][0], Boss7__hitboxes[BOSS7_BOX_JOHNNY_WEAK][1], Boss7__hitboxes[BOSS7_BOX_JOHNNY_WEAK][2],
                      Boss7__hitboxes[BOSS7_BOX_JOHNNY_WEAK][3]);
    weak->parent     = &work->gameWork.objWork;
    weak->onAttack   = Boss7Johnny__OnHit_2164D8C;
    weak->groupFlags = BOSS7_GROUP_FLAGS;
    weak->flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

    attack = &work->hipColliders[1];
    ObjRect__SetAttackStat(attack, OBS_RECT_WORK_ATTR_NORMAL, BOSS7_ATTACK_POWER);
    ObjRect__SetDefenceStat(attack, 0, BOSS7_DEFENCE_POWER);
    ObjRect__SetBox2D(&attack->rect, Boss7__hitboxes[BOSS7_BOX_JOHNNY_ATTACK][0], Boss7__hitboxes[BOSS7_BOX_JOHNNY_ATTACK][1], Boss7__hitboxes[BOSS7_BOX_JOHNNY_ATTACK][2],
                      Boss7__hitboxes[BOSS7_BOX_JOHNNY_ATTACK][3]);
    attack->parent     = &work->gameWork.objWork;
    attack->onAttack   = Boss7Johnny__OnHit_2164D8C;
    attack->groupFlags = BOSS7_GROUP_FLAGS;
    attack->flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

    AnimatorMDL__Init(&work->aniBody, ANIMATOR_FLAG_NONE);
    AnimatorMDL__SetResource(&work->aniBody, gBossAssetFileList[0].fileData, BOSS7_MODEL_JOHNNY, FALSE, FALSE);
    work->aniBody.work.scale.x        = BOSS7_MODEL_SCALE;
    work->aniBody.work.scale.y        = BOSS7_MODEL_SCALE;
    work->aniBody.work.scale.z        = BOSS7_MODEL_SCALE;
    work->aniBody.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP;
    work->aniBody.work.matrixOpIDs[1] = MATRIX_OP_IDENTITY_ROTATE_TRANSLATE2_SCALE;
    NNS_G3dRenderObjSetCallBack(&work->aniBody.renderObj, BossHelpers__Model__RenderCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_C);
    BossHelpers__Model__Init(work->aniBody.renderObj.resMdl, aHip, BOSS7_MTX_JOHNNY_HIP, NULL, NULL);
    BossHelpers__Model__Init(work->aniBody.renderObj.resMdl, aHead_1, BOSS7_MTX_JOHNNY_HEAD, NULL, NULL);

    NNS_FndMountArchive(&arc, boss7Stage__archiveName, gGameArchiveStage);
    AnimatorMDL__Init(&work->aniEffect, ANIMATOR_FLAG_NONE);
    AnimatorMDL__SetResource(&work->aniEffect, NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_THIRD_MODEL), 0, FALSE, FALSE);
    BossHelpers__SetAnimation(&work->aniEffect, B3D_ANIM_JOINT_ANIM, NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_THIRD_JOINT), 0, NULL, TRUE);
    BossHelpers__SetAnimation(&work->aniEffect, B3D_ANIM_MAT_ANIM, NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_THIRD_ANIM1), 0, NULL, TRUE);
    BossHelpers__SetAnimation(&work->aniEffect, B3D_ANIM_VIS_ANIM, NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_THIRD_ANIM4), 0, NULL, TRUE);
    work->aniEffect.work.scale.x = BOSS7_MODEL_SCALE;
    work->aniEffect.work.scale.y = BOSS7_MODEL_SCALE;
    work->aniEffect.work.scale.z = BOSS7_MODEL_SCALE;

    AnimatorMDL__Init(&work->aniBoard, ANIMATOR_FLAG_NONE);
    AnimatorMDL__SetResource(&work->aniBoard, NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_SECOND_MODEL), 0, FALSE, FALSE);
    BossHelpers__SetAnimation(&work->aniBoard, B3D_ANIM_JOINT_ANIM, NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_SECOND_JOINT), 0, NULL, TRUE);
    texAnim = NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_SECOND_TEXANIM);
    BossHelpers__SetAnimation(&work->aniBoard, B3D_ANIM_PAT_ANIM, texAnim, 0, NNS_G3dGetTex(NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_SECOND_MODEL)), TRUE);
    work->aniBoard.work.scale.x = BOSS7_MODEL_SCALE;
    work->aniBoard.work.scale.y = BOSS7_MODEL_SCALE;
    work->aniBoard.work.scale.z = BOSS7_MODEL_SCALE;
    NNS_FndUnmountArchive(&arc);

    StageTask__SetHitbox(&work->gameWork.objWork, -8, -10, 8, -2);
    Boss7Johnny__State2_2167540(work);
    StageTask__InitSeqPlayer(&work->gameWork.objWork);
    Boss7Johnny__Action_21650F4(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x74
	mov r3, #0x1500
	mov r7, r0
	mov r6, r1
	mov r5, r2
	mov r2, #0
	str r3, [sp]
	mov r4, #2
	ldr r0, =StageTask_Main
	ldr r1, =Boss7Johnny__Destructor
	mov r3, r2
	str r4, [sp, #4]
	mov r4, #0xdc0
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r1, #0
	mov r2, #0xdc0
	bl MI_CpuFill8
	mov r1, r7
	mov r0, r4
	mov r2, #0
	mov r3, r5
	bl GameObject__InitFromObject
	ldr r1, =Boss7Johnny__State_Active
	ldr r0, =Boss7Johnny__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r0, =Boss7Johnny__Collide
	mov r2, #0x400
	str r0, [r4, #0x108]
	ldr r0, [r4, #0x18]
	add r1, r4, #0x300
	orr r0, r0, #0x10
	str r0, [r4, #0x18]
	ldr r3, [r4, #0x1c]
	add r0, r4, #0x364
	orr r3, r3, #0x2c0
	orr r3, r3, #0x80000
	str r3, [r4, #0x1c]
	strh r2, [r1, #0xd2]
	str r6, [r4, #0x44]
	str r5, [r4, #0x48]
	bl Boss7__LoadAssets
	add r5, r4, #0x3fc
	mov r0, r5
	mov r1, #2
	mov r2, #0
	bl ObjRect__SetAttackStat
	mov r0, r5
	mov r1, #0
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	ldr r3, =Boss7__hitboxes
	mov r0, r5
	ldrsh r1, [r3, #0x5e]
	str r1, [sp]
	ldrsh r1, [r3, #0x58]
	ldrsh r2, [r3, #0x5a]
	ldrsh r3, [r3, #0x5c]
	bl ObjRect__SetBox2D
	str r4, [r5, #0x1c]
	ldr r1, =Boss7Johnny__OnDefend_2164BAC
	ldr r0, =0x00000102
	str r1, [r5, #0x24]
	strh r0, [r5, #0x34]
	ldr r1, [r5, #0x18]
	add r0, r4, #0xbc
	orr r1, r1, #0x400
	str r1, [r5, #0x18]
	add r6, r0, #0x400
	mov r0, r6
	mov r1, #2
	mov r2, #0
	bl ObjRect__SetAttackStat
	mov r0, r6
	mov r1, #0
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	ldr r3, =Boss7__hitboxes
	mov r0, r6
	ldrsh r1, [r3, #0x76]
	str r1, [sp]
	ldrsh r1, [r3, #0x70]
	ldrsh r2, [r3, #0x72]
	ldrsh r3, [r3, #0x74]
	bl ObjRect__SetBox2D
	add r0, r4, #0x3c
	add r5, r0, #0x400
	ldr r1, =Boss7Johnny__OnDefend_2164BAC
	str r4, [r6, #0x1c]
	ldr r0, =0x00000102
	str r1, [r6, #0x24]
	strh r0, [r6, #0x34]
	ldr r1, [r6, #0x18]
	mov r0, r5
	orr r2, r1, #0x400
	mov r1, #2
	str r2, [r6, #0x18]
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	mov r0, r5
	mov r1, #0
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	ldr r3, =Boss7__hitboxes
	mov r0, r5
	ldrsh r1, [r3, #0x66]
	str r1, [sp]
	ldrsh r1, [r3, #0x60]
	ldrsh r2, [r3, #0x62]
	ldrsh r3, [r3, #0x64]
	bl ObjRect__SetBox2D
	str r4, [r5, #0x1c]
	ldr r1, =Boss7Johnny__OnHit_2164D8C
	ldr r0, =0x00000102
	str r1, [r5, #0x20]
	strh r0, [r5, #0x34]
	ldr r1, [r5, #0x18]
	add r0, r4, #0xfc
	bic r1, r1, #4
	str r1, [r5, #0x18]
	add r5, r0, #0x400
	mov r0, r5
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	mov r0, r5
	mov r1, #0
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	ldr r3, =Boss7__hitboxes
	mov r0, r5
	ldrsh r1, [r3, #0x7e]
	str r1, [sp]
	ldrsh r1, [r3, #0x78]
	ldrsh r2, [r3, #0x7a]
	ldrsh r3, [r3, #0x7c]
	bl ObjRect__SetBox2D
	str r4, [r5, #0x1c]
	ldr r1, =Boss7Johnny__OnHit_2164D8C
	ldr r0, =0x00000102
	str r1, [r5, #0x20]
	strh r0, [r5, #0x34]
	ldr r0, [r5, #0x18]
	add r6, r4, #0x1f4
	bic r0, r0, #4
	str r0, [r5, #0x18]
	add r0, r6, #0x800
	mov r1, #0
	bl AnimatorMDL__Init
	mov r3, #0
	ldr r0, =gBossAssetFileList
	str r3, [sp]
	ldr r1, [r0, #0]
	add r0, r6, #0x800
	mov r2, #1
	bl AnimatorMDL__SetResource
	ldr r1, =0x000034CC
	mov r0, #4
	str r1, [r6, #0x818]
	str r1, [r6, #0x81c]
	str r1, [r6, #0x820]
	strb r0, [r6, #0x80a]
	mov r0, #0xf
	strb r0, [r6, #0x80b]
	mov r5, #3
	ldr r1, =BossHelpers__Model__RenderCallback
	add r0, r6, #0x890
	mov r2, #0
	mov r3, #6
	str r5, [sp]
	bl NNS_G3dRenderObjSetCallBack
	mov r3, #0
	str r3, [sp]
	ldr r0, [r6, #0x894]
	ldr r1, =aHip
	mov r2, #0x1a
	bl BossHelpers__Model__Init
	mov r3, #0
	str r3, [sp]
	ldr r0, [r6, #0x894]
	ldr r1, =aHead_1
	mov r2, #0x19
	bl BossHelpers__Model__Init
	ldr r2, =gGameArchiveStage
	ldr r1, =boss7Stage__archiveName
	ldr r2, [r2, #0]
	add r0, sp, #0xc
	bl NNS_FndMountArchive
	add r6, r4, #0x7c
	add r0, r6, #0xc00
	mov r1, #0
	bl AnimatorMDL__Init
	add r0, sp, #0xc
	mov r1, #0xa
	bl NNS_FndGetArchiveFileByIndex
	mov r2, #0
	mov r1, r0
	add r0, r6, #0xc00
	mov r3, r2
	str r2, [sp]
	bl AnimatorMDL__SetResource
	add r0, sp, #0xc
	mov r1, #0xb
	bl NNS_FndGetArchiveFileByIndex
	mov r1, #0
	mov r2, r0
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	add r0, r6, #0xc00
	mov r3, r1
	bl BossHelpers__SetAnimation
	add r0, sp, #0xc
	mov r1, #0xc
	bl NNS_FndGetArchiveFileByIndex
	mov r3, #0
	mov r2, r0
	str r3, [sp]
	mov r1, #1
	add r0, r6, #0xc00
	str r1, [sp, #4]
	bl BossHelpers__SetAnimation
	add r0, sp, #0xc
	mov r1, #0xd
	bl NNS_FndGetArchiveFileByIndex
	mov r3, #0
	mov r2, r0
	str r3, [sp]
	mov r0, #1
	str r0, [sp, #4]
	add r0, r6, #0xc00
	mov r1, #4
	bl BossHelpers__SetAnimation
	ldr r0, =0x000034CC
	add r5, r4, #0x338
	str r0, [r6, #0xc18]
	str r0, [r6, #0xc1c]
	str r0, [r6, #0xc20]
	add r0, r5, #0x800
	mov r1, #0
	bl AnimatorMDL__Init
	add r0, sp, #0xc
	mov r1, #0xe
	bl NNS_FndGetArchiveFileByIndex
	mov r2, #0
	mov r1, r0
	add r0, r5, #0x800
	mov r3, r2
	str r2, [sp]
	bl AnimatorMDL__SetResource
	add r0, sp, #0xc
	mov r1, #0xf
	bl NNS_FndGetArchiveFileByIndex
	mov r1, #0
	mov r2, r0
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	add r0, r5, #0x800
	mov r3, r1
	bl BossHelpers__SetAnimation
	add r0, sp, #0xc
	mov r1, #0x10
	bl NNS_FndGetArchiveFileByIndex
	mov r6, r0
	add r0, sp, #0xc
	mov r1, #0xe
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dGetTex
	str r0, [sp]
	mov r0, #1
	str r0, [sp, #4]
	mov r2, r6
	add r0, r5, #0x800
	mov r1, #2
	mov r3, #0
	bl BossHelpers__SetAnimation
	ldr r1, =0x000034CC
	add r0, sp, #0xc
	str r1, [r5, #0x818]
	str r1, [r5, #0x81c]
	str r1, [r5, #0x820]
	bl NNS_FndUnmountArchive
	mvn r5, #1
	mov r0, r4
	sub r1, r5, #6
	sub r2, r5, #8
	mov r3, #8
	str r5, [sp]
	bl StageTask__SetHitbox
	mov r0, r4
	bl Boss7Johnny__State2_2167540
	mov r0, r4
	bl StageTask__InitSeqPlayer
	mov r0, r4
	bl Boss7Johnny__Action_21650F4
	mov r0, r4
	add sp, sp, #0x74
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Gets the files the objects of the fight share.
NONMATCH_FUNC void Boss7__LoadAssets(Boss7Assets *assets)
{
#ifdef NON_MATCHING
    NNSFndArchive arc;

    assets->background = MapFarSys__GetAsset();

    NNS_FndMountArchive(&arc, boss7Stage__archiveName, gGameArchiveStage);
    assets->jointAnim = NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_JOINT_ANIM);
    assets->visAnim   = NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_VIS_ANIM);
    NNS_FndUnmountArchive(&arc);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #0x68
	mov r4, r0
	bl MapFarSys__GetAsset
	str r0, [r4]
	ldr r1, =gGameArchiveStage
	add r0, sp, #0
	ldr r2, [r1, #0]
	ldr r1, =boss7Stage__archiveName
	bl NNS_FndMountArchive
	add r0, sp, #0
	mov r1, #6
	bl NNS_FndGetArchiveFileByIndex
	str r0, [r4, #4]
	add r0, sp, #0
	mov r1, #7
	bl NNS_FndGetArchiveFileByIndex
	str r0, [r4, #8]
	add r0, sp, #0
	bl NNS_FndUnmountArchive
	add sp, sp, #0x68
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Gives a boss his buttons for this frame: the ones his own code pressed.
NONMATCH_FUNC void Boss7__ReadInputs(GameObjectTask *work)
{
#ifdef NON_MATCHING
    PadInputState *input = (PadInputState *)work;
    u16 keys; // left unset for any other object, as in the original; only the two bosses call this

    if (work->mapObject->id == MAPOBJECT_308)
    {
        keys  = ((Boss7Whisker *)work)->aiButtons;
        input = &((Boss7Whisker *)work)->input;
    }
    else if (work->mapObject->id == MAPOBJECT_311)
    {
        keys  = ((Boss7Johnny *)work)->aiButtons;
        input = &((Boss7Johnny *)work)->input;
    }

    ReadPadInput(input, keys);
#else
    // clang-format off
	ldr r2, [r0, #0x340]
	ldrh r3, [r2, #2]
	cmp r3, #0x134
	bne _0215DB38
	add r1, r0, #0x300
	add r0, r0, #0x374
	ldrh r1, [r1, #0xd0]
	b _0215DB4C
_0215DB38:
	ldr r2, =0x00000137
	cmp r3, r2
	addeq r1, r0, #0x300
	ldreqh r1, [r1, #0xd0]
	addeq r0, r0, #0x374
_0215DB4C:
	ldr ip, =Input__ReadFromValue
	bx ip
// clang-format on
#endif
}

// Whether this is the mission against the rival and not a plain boss fight.
NONMATCH_FUNC BOOL Boss7__CheckRivalBattle(void)
{
#ifdef NON_MATCHING
    return gameState.gameMode == GAMEMODE_MISSION && gameState.missionType == MISSION_TYPE_DEFEAT_RIVAL;
#else
    // clang-format off
	ldr r0, =gameState
	ldr r1, [r0, #0x14]
	cmp r1, #3
	ldreq r0, [r0, #0x70]
	cmpeq r0, #0xe
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}

// Moves the camera to hold the player and the bosses, the nearer they are the closer.
NONMATCH_FUNC void Boss7Stage__HandleCamera(Boss7Stage *work)
{
#ifdef NON_MATCHING
    VecFx32 middle;
    VecFx32 diff;
    VecFx32 *focus;
    BossArenaCamera *camera;
    fx32 width, height, distance, half, top, bottom;
    s16 distanceSpeed;
    s32 speed = BOSS7_CAMERA_SPEED;

    if (work->whisker != NULL && work->johnny != NULL)
    {
        VEC_Add(&work->whisker->gameWork.objWork.position, &work->johnny->gameWork.objWork.position, &middle);
        middle.x >>= 1;
        middle.y >>= 1;
        focus = &middle;
    }
    else if (work->whisker != NULL)
        focus = &work->whisker->gameWork.objWork.position;
    else if (work->johnny != NULL)
        focus = &work->johnny->gameWork.objWork.position;
    else
        focus = (VecFx32 *)work; //? with no boss left the original reads the object itself as a place

    VEC_Subtract(focus, &gPlayer->objWork.position, &diff);
    work->cameraTarget.x = gPlayer->objWork.position.x + (diff.x >> 3);
    work->cameraTarget.y = gPlayer->objWork.position.y + (diff.y >> 3);
    work->cameraTarget.z = 0;

    if (MATH_ABS(diff.x) > MATH_ABS(diff.y))
    {
        width = MATH_ABS(diff.x) + BOSS7_CAMERA_MARGIN;
        if (width < 0)
            width = 0;
        else if (width > BOSS7_CAMERA_MAX_WIDTH)
            width = BOSS7_CAMERA_MAX_WIDTH;
        height = FX_Mul(width, 0xC00);
    }
    else
    {
        height = MATH_ABS(diff.y) + BOSS7_CAMERA_MARGIN;
        if (height < 0)
            height = 0;
        else if (height > BOSS7_CAMERA_MAX_HEIGHT)
            height = BOSS7_CAMERA_MAX_HEIGHT;
        width = FX_Mul(height, 0x1555);
    }

    // the zoom goes in four steps
    if (height <= 0x64000)
        height = 0x64000;
    else if (height <= 0xB4000)
        height = 0xB4000;
    else if (height <= 0xFA000)
        height = 0xFA000;
    else
        height = 0x17C000;

    half     = height >> 1;
    distance = FX_Mul(FX_Div(FX_SinIdx(FLOAT_DEG_TO_IDX(80.0)), FX_CosIdx(FLOAT_DEG_TO_IDX(80.0))), half);
    distanceSpeed        = work->cameraDistance > distance ? 0x100 : 0x80;
    work->cameraDistance = distance;

    top = half + FX_Mul(height, 0x355);

    work->cameraTarget.x = MTM_MATH_CLIP(work->cameraTarget.x, gPlayer->objWork.position.x - 0x100000, gPlayer->objWork.position.x + 0x100000);
    work->cameraTarget.x = MTM_MATH_CLIP(work->cameraTarget.x, (width >> 1) - 0x20000, BOSS7_ARENA_WIDTH + 0x20000 - (width >> 1));

    if (gPlayer->objWork.position.y <= BOSS7_CAMERA_UPPER_FLOOR)
    {
        bottom = -top;
        if (work->cameraTarget.y + half >= BOSS7_CAMERA_UPPER_FLOOR)
        {
            bottom               = -(fx32)(0.35f * (f32)height);
            work->cameraTarget.y = BOSS7_CAMERA_UPPER_FLOOR;
            speed                = BOSS7_CAMERA_SPEED_FAST;
        }
        SetHUDActiveScreen(GRAPHICS_ENGINE_A);
    }
    else
    {
        bottom = top;
        if (work->cameraTarget.y - half < BOSS7_CAMERA_UPPER_FLOOR)
        {
            bottom               = (fx32)(0.35f * (f32)height);
            work->cameraTarget.y = BOSS7_CAMERA_UPPER_FLOOR;
            speed                = BOSS7_CAMERA_SPEED_FAST;
        }
        SetHUDActiveScreen(GRAPHICS_ENGINE_B);
    }

    camera = BossArena__GetCamera(0);
    BossArena__SetTracker1TargetPos(camera, work->cameraTarget.x, bottom - work->cameraTarget.y, work->cameraTarget.z);
    BossArena__SetTracker1Speed(camera, speed, 0);
    BossArena__SetAmplitudeXZTarget(camera, work->cameraDistance << 1);
    BossArena__SetAmplitudeXZSpeed(camera, distanceSpeed);
    BossArena__SetAmplitudeYTarget(camera, 0x64000);
    BossArena__SetAmplitudeYSpeed(camera, 0x100);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #0x18
	mov r8, r0
	ldr r3, [r8, #0x370]
	mov r4, #0xcc
	cmp r3, #0
	ldrne r1, [r8, #0x374]
	cmpne r1, #0
	beq _0215DBD4
	add r2, sp, #0
	add r0, r3, #0x44
	add r1, r1, #0x44
	bl VEC_Add
	ldr r1, [sp]
	ldr r0, [sp, #4]
	mov r1, r1, asr #1
	mov r0, r0, asr #1
	str r0, [sp, #4]
	str r1, [sp]
	add r0, sp, #0
	b _0215DBEC
_0215DBD4:
	cmp r3, #0
	addne r0, r3, #0x44
	bne _0215DBEC
	ldr r1, [r8, #0x374]
	cmp r1, #0
	addne r0, r1, #0x44
_0215DBEC:
	ldr r1, =gPlayer
	add r2, sp, #0xc
	ldr r1, [r1, #0]
	add r1, r1, #0x44
	bl VEC_Subtract
	ldr r0, =gPlayer
	ldr r1, [sp, #0xc]
	ldr r3, [r0, #0]
	ldr r2, [sp, #0x10]
	ldr r0, [r3, #0x44]
	ldr r3, [r3, #0x48]
	add r0, r0, r1, asr #3
	str r0, [r8, #0x390]
	add r0, r3, r2, asr #3
	str r0, [r8, #0x394]
	mov r0, #0
	str r0, [r8, #0x398]
	ldr r3, [sp, #0x10]
	ldr r2, [sp, #0xc]
	cmp r3, #0
	rsblt r0, r3, #0
	movge r0, r3
	cmp r2, #0
	rsblt r1, r2, #0
	movge r1, r2
	cmp r1, r0
	ble _0215DCA0
	cmp r2, #0
	rsblt r2, r2, #0
	adds r6, r2, #0x96000
	movmi r6, #0
	bmi _0215DC74
	cmp r6, #0x160000
	movgt r6, #0x160000
_0215DC74:
	mov r0, #0xc00
	umull r3, r2, r6, r0
	mov r1, #0
	mla r2, r6, r1, r2
	mov r1, r6, asr #0x1f
	adds r3, r3, #0x800
	mla r2, r1, r0, r2
	adc r0, r2, #0
	mov r5, r3, lsr #0xc
	orr r5, r5, r0, lsl #20
	b _0215DCE4
_0215DCA0:
	cmp r3, #0
	rsblt r3, r3, #0
	adds r5, r3, #0x96000
	movmi r5, #0
	bmi _0215DCBC
	cmp r5, #0x108000
	movgt r5, #0x108000
_0215DCBC:
	ldr r0, =0x00001555
	mov r1, #0
	umull r3, r2, r5, r0
	mla r2, r5, r1, r2
	mov r1, r5, asr #0x1f
	adds r3, r3, #0x800
	mla r2, r1, r0, r2
	adc r0, r2, #0
	mov r6, r3, lsr #0xc
	orr r6, r6, r0, lsl #20
_0215DCE4:
	cmp r5, #0x64000
	movle r5, #0x64000
	ble _0215DD08
	cmp r5, #0xb4000
	movle r5, #0xb4000
	ble _0215DD08
	cmp r5, #0xfa000
	movle r5, #0xfa000
	movgt r5, #0x17c000
_0215DD08:
	ldr r1, =FX_SinCosTable_+0x00000E00
	ldrsh r0, [r1, #0x38]
	ldrsh r1, [r1, #0x3a]
	bl FX_Div
	mov r2, r5, asr #1
	smull r3, r1, r0, r2
	adds r0, r3, #0x800
	adc r3, r1, #0
	mov r1, r0, lsr #0xc
	orr r1, r1, r3, lsl #20
	ldr r0, [r8, #0x39c]
	ldr r3, =0x00000355
	cmp r0, r1
	mov ip, #0
	umull r9, r0, r5, r3
	mla r0, r5, ip, r0
	mov lr, r5, asr #0x1f
	movgt r7, #0x100
	mla r0, lr, r3, r0
	ldr ip, =gPlayer
	str r1, [r8, #0x39c]
	ldr r3, [ip]
	movle r7, #0x80
	adds r1, r9, #0x800
	ldr r3, [r3, #0x44]
	mov r9, r1, lsr #0xc
	adc r0, r0, #0
	orr r9, r9, r0, lsl #20
	ldr r1, [r8, #0x390]
	sub ip, r3, #0x100000
	cmp r1, ip
	add r0, r2, r9
	blt _0215DD98
	add ip, r3, #0x100000
	cmp r1, ip
	movle ip, r1
_0215DD98:
	mov r1, r6, asr #1
	sub r3, r1, #0x20000
	str ip, [r8, #0x390]
	cmp ip, r3
	blt _0215DDB8
	rsb r3, r1, #0x2e0000
	cmp ip, r3
	movle r3, ip
_0215DDB8:
	ldr r1, =gPlayer
	str r3, [r8, #0x390]
	ldr r1, [r1, #0]
	ldr r1, [r1, #0x48]
	cmp r1, #0x1a0000
	ldr r1, [r8, #0x394]
	bgt _0215DE20
	rsb r6, r0, #0
	sub r1, r1, r6
	sub r0, r1, r0
	add r0, r2, r0
	cmp r0, #0x1a0000
	blt _0215DE14
	mov r0, r5
	bl _f_itof
	mov r1, r0
	ldr r0, =0x3EB33333
	bl _f_mul
	bl _f_ftoi
	mov r1, #0x1a0000
	str r1, [r8, #0x394]
	rsb r6, r0, #0
	mov r4, #0x100
_0215DE14:
	mov r0, #0
	bl SetHUDActiveScreen
	b _0215DE60
_0215DE20:
	mov r6, r0
	sub r0, r1, r2
	cmp r0, #0x1a0000
	bge _0215DE58
	mov r0, r5
	bl _f_itof
	mov r1, r0
	ldr r0, =0x3EB33333
	bl _f_mul
	bl _f_ftoi
	mov r1, #0x1a0000
	mov r6, r0
	str r1, [r8, #0x394]
	mov r4, #0x100
_0215DE58:
	mov r0, #1
	bl SetHUDActiveScreen
_0215DE60:
	mov r0, #0
	bl BossArena__GetCamera
	ldr r2, [r8, #0x394]
	ldr r1, [r8, #0x390]
	ldr r3, [r8, #0x398]
	mov r5, r0
	sub r2, r6, r2
	bl BossArena__SetTracker1TargetPos
	mov r0, r5
	mov r1, r4
	mov r2, #0
	bl BossArena__SetTracker1Speed
	ldr r1, [r8, #0x39c]
	mov r0, r5
	mov r1, r1, lsl #1
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r5
	mov r1, r7
	bl BossArena__SetAmplitudeXZSpeed
	mov r0, r5
	mov r1, #0x64000
	bl BossArena__SetAmplitudeYTarget
	mov r0, r5
	mov r1, #0x100
	bl BossArena__SetAmplitudeYSpeed
	add sp, sp, #0x18
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Points the camera at Whisker's hip from the side the fight is being shown on.
NONMATCH_FUNC void Boss7Stage__Func_215DEE0(Boss7Whisker *whisker)
{
#ifdef NON_MATCHING
    BossArenaCamera *camera;
    fx32 offsetY, amplitudeY;
    VecFx32 hip;

    hip = whisker->mtxHip.translation;

    //? for any other screen the two are left unset, as in the original
    switch (whisker->stage->fadeScreen)
    {
        case 0:
            BossArena__GetCamera(2);
            offsetY    = 0x96000;
            amplitudeY = -0x19000;
            break;

        case 1:
            BossArena__GetCamera(1);
            offsetY    = -0x64000;
            amplitudeY = 0xC8000;
            break;
    }

    camera                     = BossArena__GetCamera(0);
    whisker->stage->cameraHeld = TRUE;
    BossArena__SetTracker1TargetWork(camera, NULL, NULL, NULL);
    BossArena__SetTracker1TargetPos(camera, hip.x, hip.y + offsetY, hip.z);
    BossArena__SetAmplitudeYTarget(camera, amplitudeY);
    BossArena__SetAmplitudeXZTarget(camera, 0x3E8000);
    if (whisker->gameWork.objWork.position.x <= BOSS7_CAMERA_MAX_WIDTH)
        BossArena__SetAngleTarget(camera, FLOAT_DEG_TO_IDX(45.0));
    else
        BossArena__SetAngleTarget(camera, FLOAT_DEG_TO_IDX(315.0));
    BossArena__SetTracker0Speed(camera, 0x100, 0x333);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r6, r0
	add r0, r6, #0x9b0
	add r3, sp, #0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r6, #0x370]
	ldr r0, [r0, #0x3fc]
	cmp r0, #0
	beq _0215DF18
	cmp r0, #1
	beq _0215DF2C
	b _0215DF40
_0215DF18:
	mov r0, #2
	bl BossArena__GetCamera
	mov r4, #0x96000
	sub r5, r4, #0xaf000
	b _0215DF40
_0215DF2C:
	mov r0, #1
	bl BossArena__GetCamera
	mov r4, #0x64000
	rsb r4, r4, #0
	mov r5, #0xc8000
_0215DF40:
	mov r0, #0
	bl BossArena__GetCamera
	mov r1, #0
	ldr ip, [r6, #0x370]
	mov lr, #1
	mov r2, r1
	mov r3, r1
	str lr, [ip, #0x3ec]
	mov r7, r0
	bl BossArena__SetTracker1TargetWork
	ldr r0, [sp, #4]
	ldr r1, [sp]
	add r2, r0, r4
	ldr r3, [sp, #8]
	mov r0, r7
	bl BossArena__SetTracker1TargetPos
	mov r0, r7
	mov r1, r5
	bl BossArena__SetAmplitudeYTarget
	mov r0, r7
	mov r1, #0x3e8000
	bl BossArena__SetAmplitudeXZTarget
	ldr r0, [r6, #0x44]
	cmp r0, #0x160000
	mov r0, r7
	bgt _0215DFB4
	mov r1, #0x2000
	bl BossArena__SetAngleTarget
	b _0215DFBC
_0215DFB4:
	mov r1, #0xe000
	bl BossArena__SetAngleTarget
_0215DFBC:
	ldr r2, =0x00000333
	mov r0, r7
	mov r1, #0x100
	bl BossArena__SetTracker0Speed
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// The same for Johnny.
NONMATCH_FUNC void Boss7Stage__Func_215DFD8(Boss7Johnny *johnny)
{
#ifdef NON_MATCHING
    BossArenaCamera *camera;
    fx32 offsetY, amplitudeY;
    VecFx32 hip;

    hip = johnny->mtxHip.translation;

    //? for any other screen the two are left unset, as in the original
    switch (johnny->stage->fadeScreen)
    {
        case 0:
            offsetY    = 0x96000;
            amplitudeY = -0x19000;
            break;

        case 1:
            offsetY    = -0x64000;
            amplitudeY = 0xC8000;
            break;
    }

    camera                    = BossArena__GetCamera(0);
    johnny->stage->cameraHeld = TRUE;
    BossArena__SetTracker1TargetWork(camera, NULL, NULL, NULL);
    BossArena__SetTracker1TargetPos(camera, hip.x, hip.y + offsetY, hip.z);
    BossArena__SetAmplitudeYTarget(camera, amplitudeY);
    BossArena__SetAmplitudeXZTarget(camera, 0x3E8000);
    if (johnny->gameWork.objWork.position.x <= BOSS7_CAMERA_MAX_WIDTH)
        BossArena__SetAngleTarget(camera, FLOAT_DEG_TO_IDX(45.0));
    else
        BossArena__SetAngleTarget(camera, FLOAT_DEG_TO_IDX(315.0));
    BossArena__SetTracker0Speed(camera, 0x100, 0x333);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r6, r0
	add r0, r6, #0x1b8
	add r0, r0, #0x800
	add r3, sp, #0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r6, #0x370]
	ldr r0, [r0, #0x3fc]
	cmp r0, #0
	beq _0215E01C
	cmp r0, #1
	moveq r4, #0x64000
	rsbeq r4, r4, #0
	moveq r5, #0xc8000
	b _0215E024
_0215E01C:
	mov r4, #0x96000
	sub r5, r4, #0xaf000
_0215E024:
	mov r0, #0
	bl BossArena__GetCamera
	mov r1, #0
	ldr ip, [r6, #0x370]
	mov lr, #1
	mov r2, r1
	mov r3, r1
	str lr, [ip, #0x3ec]
	mov r7, r0
	bl BossArena__SetTracker1TargetWork
	ldr r0, [sp, #4]
	ldr r1, [sp]
	add r2, r0, r4
	ldr r3, [sp, #8]
	mov r0, r7
	bl BossArena__SetTracker1TargetPos
	mov r0, r7
	mov r1, r5
	bl BossArena__SetAmplitudeYTarget
	mov r0, r7
	mov r1, #0x3e8000
	bl BossArena__SetAmplitudeXZTarget
	ldr r0, [r6, #0x44]
	cmp r0, #0x160000
	mov r0, r7
	bgt _0215E098
	mov r1, #0x2000
	bl BossArena__SetAngleTarget
	b _0215E0A0
_0215E098:
	mov r1, #0xe000
	bl BossArena__SetAngleTarget
_0215E0A0:
	ldr r2, =0x00000333
	mov r0, r7
	mov r1, #0x100
	bl BossArena__SetTracker0Speed
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Gives the camera back to the fight.
NONMATCH_FUNC void Boss7Stage__Func_215E0BC(Boss7Stage *work)
{
#ifdef NON_MATCHING
    BossArenaCamera *camera;

    work->cameraHeld = FALSE;
    BossArena__SetType(BOSSARENA_TYPE_2);
    camera = BossArena__GetCamera(0);
    BossArena__SetAngleTarget(camera, 0);
    BossArena__SetTracker0Speed(camera, 0x200, 0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0
	str r1, [r0, #0x3ec]
	mov r0, #2
	bl BossArena__SetType
	mov r0, #0
	bl BossArena__GetCamera
	mov r4, r0
	mov r1, #0
	bl BossArena__SetAngleTarget
	mov r0, r4
	mov r1, #0x200
	mov r2, #0
	bl BossArena__SetTracker0Speed
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Bounces the player off a boss: sideways away from him, and back up or down.
NONMATCH_FUNC void Boss7Stage__Action_RepelPlayer(StageTask *object, Player *player)
{
#ifdef NON_MATCHING
    fx32 velX, velY;

    if (object->velocity.x > 0)
        velX = 0x8000;
    else if (object->position.x >= player->objWork.position.x)
        velX = -0x8000;
    else
        velX = 0x8000;

    if (player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES)
        player->objWork.velocity.x = velX;
    else
        player->objWork.groundVel = velX;

    velY                       = -(player->objWork.velocity.y + (player->objWork.velocity.y >> 1));
    player->objWork.velocity.y = velY;
    player->objWork.velocity.y = MTM_MATH_CLIP(velY, -0x5000, 0x5000);
#else
    // clang-format off
	ldr r2, [r0, #0x98]
	cmp r2, #0
	movgt r2, #0x8000
	bgt _0215E128
	movgt r2, #0x8000
	rsbgt r2, r2, #0
	bgt _0215E128
	ldr r2, [r0, #0x44]
	ldr r0, [r1, #0x44]
	cmp r2, r0
	mov r2, #0x8000
	rsbge r2, r2, #0
_0215E128:
	ldr r0, [r1, #0x1c]
	tst r0, #0x8000
	strne r2, [r1, #0x98]
	streq r2, [r1, #0xc8]
	ldr r2, [r1, #0x9c]
	mov r0, #0x5000
	add r2, r2, r2, asr #1
	rsb r3, r2, #0
	rsb r0, r0, #0
	str r3, [r1, #0x9c]
	cmp r3, r0
	movlt r3, r0
	blt _0215E164
	cmp r3, #0x5000
	movgt r3, #0x5000
_0215E164:
	str r3, [r1, #0x9c]
	bx lr
// clang-format on
#endif
}

// Throws the player up and away from a boss.
NONMATCH_FUNC void Boss7Stage__Func_215E16C(StageTask *object, Player *player)
{
#ifdef NON_MATCHING
    Player__Action_GimmickLaunch(player, object->position.x >= player->objWork.position.x ? -0x3000 : 0x3000, -0x3000);
#else
    // clang-format off
	ldr r2, [r0, #0x44]
	ldr r0, [r1, #0x44]
	mov r3, #0x3000
	cmp r2, r0
	mov r2, #0x3000
	ldr ip, =Player__Action_GimmickLaunch
	rsbge r3, r3, #0
	mov r0, r1
	mov r1, r3
	rsb r2, r2, #0
	bx ip
// clang-format on
#endif
}

// Whether a boss is in the air (despite the name, true when he does not touch the floor).
NONMATCH_FUNC BOOL Boss7Stage__CheckWhiskerOnGround(StageTask *work)
{
#ifdef NON_MATCHING
    return !(work->moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR);
#else
    // clang-format off
	ldr r0, [r0, #0x1c]
	tst r0, #1
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}

// Keeps Whisker standing straight and facing the way his flags say while he is idle.
NONMATCH_FUNC void Boss7Stage__WhiskerFunc_215E1B0(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (work->gameWork.actionState != BOSS7_ACTION_IDLE)
        return;

    work->turnAngle = 0;
    if (work->bossFlags & BOSS7_FLAG_TURN_LEFT)
        work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
    else
        work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r1, [r1, #0x58]
	cmp r1, #1
	bxne lr
	add r1, r0, #0x500
	mov r2, #0
	strh r2, [r1, #0x7a]
	ldr r1, [r0, #0x3d4]
	tst r1, #2
	ldr r1, [r0, #0x20]
	bicne r1, r1, #1
	strne r1, [r0, #0x20]
	orreq r1, r1, #1
	streq r1, [r0, #0x20]
	bx lr
// clang-format on
#endif
}

// The same for Johnny.
NONMATCH_FUNC void Boss7Stage__JohnnyFunc_215E1EC(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (work->gameWork.actionState != BOSS7_ACTION_IDLE)
        return;

    work->turnAngle = 0;
    if (work->bossFlags & BOSS7_FLAG_TURN_LEFT)
        work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
    else
        work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r1, [r1, #0x58]
	cmp r1, #1
	bxne lr
	add r1, r0, #0x500
	mov r2, #0
	strh r2, [r1, #0x80]
	ldr r1, [r0, #0x3d4]
	tst r1, #2
	ldr r1, [r0, #0x20]
	bicne r1, r1, #1
	strne r1, [r0, #0x20]
	orreq r1, r1, #1
	streq r1, [r0, #0x20]
	bx lr
// clang-format on
#endif
}

// Whether Whisker is still fighting.
NONMATCH_FUNC BOOL Boss7Stage__Func_215E228(Boss7Stage *work)
{
#ifdef NON_MATCHING
    Boss7Whisker *boss = work->whisker;

    if (boss == NULL)
        return FALSE;
    if (boss->health <= 0)
        return FALSE;
    return !(boss->gameWork.objWork.flag & (STAGE_TASK_FLAG_DESTROYED | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME));
#else
    // clang-format off
	ldr r1, [r0, #0x370]
	cmp r1, #0
	moveq r0, #0
	bxeq lr
	add r0, r1, #0x300
	ldrsh r0, [r0, #0xd2]
	cmp r0, #0
	movle r0, #0
	bxle lr
	ldr r0, [r1, #0x18]
	tst r0, #0xc
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}

// Whether Johnny is still fighting.
NONMATCH_FUNC BOOL Boss7Stage__CheckJohnnyActive(Boss7Stage *work)
{
#ifdef NON_MATCHING
    Boss7Johnny *boss = work->johnny;

    if (boss == NULL)
        return FALSE;
    if (boss->health <= 0)
        return FALSE;
    return !(boss->gameWork.objWork.flag & (STAGE_TASK_FLAG_DESTROYED | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME));
#else
    // clang-format off
	ldr r1, [r0, #0x374]
	cmp r1, #0
	moveq r0, #0
	bxeq lr
	add r0, r1, #0x300
	ldrsh r0, [r0, #0xd2]
	cmp r0, #0
	movle r0, #0
	bxle lr
	ldr r0, [r1, #0x18]
	tst r0, #0xc
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}

// Picks Whisker's next move from where the player is.
NONMATCH_FUNC void Boss7Stage__WhiskerFunc_215E298(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    switch (Boss7Stage__ChooseWhiskerMove(work))
    {
        case 0:
            Boss7Whisker__State2_2166D68(work);
            break;

        case 1:
            if (gPlayer->objWork.position.y - work->gameWork.objWork.position.y < -0x80000 && (gPlayer->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR)
                && !Boss7Stage__WhiskerFunc_215E40C(work))
            {
                // the original takes Whisker's x from the player's y here
                if (gPlayer->objWork.position.y - work->gameWork.objWork.position.x > -0x100000
                    || MATH_ABS(gPlayer->objWork.position.x - work->gameWork.objWork.position.x) < 0x100000)
                    Boss7Whisker__Action_2166F00(work);
            }
            else if (gPlayer->objWork.position.y - work->gameWork.objWork.position.y > 0x40000 && (gPlayer->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR)
                     && !Boss7Stage__WhiskerFunc_215E40C(work))
            {
                Boss7Whisker__Action_2166FC4(work);
            }
            else
            {
                Boss7Whisker__Action_2166E54(work);
            }
            break;

        case 2:
            Boss7Whisker__Action_21670AC(work);
            break;

        case 3:
            if (!Boss7Stage__ChooseWhiskerMove3(work))
                Boss7Whisker__Action_2167294(work);
            else
                Boss7Whisker__Func_2167324(work);
            break;

        case 4:
            if (!Boss7Stage__ChooseWhiskerMove4(work))
                Boss7Whisker__Func_21673B4(work);
            else
                Boss7Whisker__Action_2167418(work);
            break;

        case 5:
            Boss7Whisker__Action_216747C(work);
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__ChooseWhiskerMove
	cmp r0, #5
	addls pc, pc, r0, lsl #2
	ldmia sp!, {r4, pc}
_0215E2B0:
	b _0215E2C8
	b _0215E2D4
	b _0215E3A8
	b _0215E3B4
	b _0215E3D8
	b _0215E3FC
_0215E2C8:
	mov r0, r4
	bl Boss7Whisker__State2_2166D68
	ldmia sp!, {r4, pc}
_0215E2D4:
	ldr r1, =gPlayer
	mov r0, #0x80000
	ldr r3, [r1, #0]
	ldr r1, [r4, #0x48]
	ldr r2, [r3, #0x48]
	rsb r0, r0, #0
	sub r1, r2, r1
	cmp r1, r0
	bge _0215E358
	ldr r0, [r3, #0x1c]
	tst r0, #1
	beq _0215E358
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E40C
	cmp r0, #0
	bne _0215E358
	ldr r1, =gPlayer
	mov r0, #0x100000
	ldr r2, [r1, #0]
	ldr r3, [r4, #0x44]
	ldr r1, [r2, #0x48]
	rsb r0, r0, #0
	sub r1, r1, r3
	cmp r1, r0
	bgt _0215E34C
	ldr r0, [r2, #0x44]
	subs r0, r0, r3
	rsbmi r0, r0, #0
	cmp r0, #0x100000
	ldmgeia sp!, {r4, pc}
_0215E34C:
	mov r0, r4
	bl Boss7Whisker__Action_2166F00
	ldmia sp!, {r4, pc}
_0215E358:
	ldr r0, =gPlayer
	ldr r1, [r4, #0x48]
	ldr r2, [r0, #0]
	ldr r0, [r2, #0x48]
	sub r0, r0, r1
	cmp r0, #0x40000
	ble _0215E39C
	ldr r0, [r2, #0x1c]
	tst r0, #1
	beq _0215E39C
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E40C
	cmp r0, #0
	bne _0215E39C
	mov r0, r4
	bl Boss7Whisker__Action_2166FC4
	ldmia sp!, {r4, pc}
_0215E39C:
	mov r0, r4
	bl Boss7Whisker__Action_2166E54
	ldmia sp!, {r4, pc}
_0215E3A8:
	mov r0, r4
	bl Boss7Whisker__Action_21670AC
	ldmia sp!, {r4, pc}
_0215E3B4:
	mov r0, r4
	bl Boss7Stage__ChooseWhiskerMove3
	cmp r0, #0
	mov r0, r4
	bne _0215E3D0
	bl Boss7Whisker__Action_2167294
	ldmia sp!, {r4, pc}
_0215E3D0:
	bl Boss7Whisker__Func_2167324
	ldmia sp!, {r4, pc}
_0215E3D8:
	mov r0, r4
	bl Boss7Stage__ChooseWhiskerMove4
	cmp r0, #0
	mov r0, r4
	bne _0215E3F4
	bl Boss7Whisker__Func_21673B4
	ldmia sp!, {r4, pc}
_0215E3F4:
	bl Boss7Whisker__Action_2167418
	ldmia sp!, {r4, pc}
_0215E3FC:
	mov r0, r4
	bl Boss7Whisker__Action_216747C
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Whisker is in one of his attacks.
NONMATCH_FUNC BOOL Boss7Stage__WhiskerFunc_215E40C(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState >= 5 && work->gameWork.actionState <= 39;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #5
	blo _0215E428
	cmp r0, #0x27
	movls r0, #1
	bxls lr
_0215E428:
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Whisker is in action 37.
NONMATCH_FUNC BOOL Boss7Stage__WhiskerFunc_215E430(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState == 37;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #0x25
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}

// Whisker is idle.
NONMATCH_FUNC BOOL Boss7Stage__WhiskerFunc_215E448(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState == 1;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #1
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}

// Whisker is in the attack of actions 5 to 9.
NONMATCH_FUNC BOOL Boss7Stage__WhiskerFunc_215E460(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState >= 5 && work->gameWork.actionState <= 9;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #5
	blo _0215E47C
	cmp r0, #9
	movls r0, #1
	bxls lr
_0215E47C:
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Whisker is in the attack of actions 10 to 18.
NONMATCH_FUNC BOOL Boss7Stage__WhiskerFunc_215E484(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState >= 10 && work->gameWork.actionState <= 18;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #0xa
	blo _0215E4A0
	cmp r0, #0x12
	movls r0, #1
	bxls lr
_0215E4A0:
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Whisker is in the attack of actions 19 to 22.
NONMATCH_FUNC BOOL Boss7Stage__WhiskerFunc_215E4A8(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState >= 19 && work->gameWork.actionState <= 22;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #0x13
	blo _0215E4C4
	cmp r0, #0x16
	movls r0, #1
	bxls lr
_0215E4C4:
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Whisker is in the attack of actions 23 to 26.
NONMATCH_FUNC BOOL Boss7Stage__WhiskerFunc_215E4CC(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState >= 23 && work->gameWork.actionState <= 26;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #0x17
	blo _0215E4E8
	cmp r0, #0x1a
	movls r0, #1
	bxls lr
_0215E4E8:
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Whisker is in the attack of actions 27 to 30.
NONMATCH_FUNC BOOL Boss7Stage__WhiskerFunc_215E4F0(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState >= 27 && work->gameWork.actionState <= 30;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #0x1b
	blo _0215E50C
	cmp r0, #0x1e
	movls r0, #1
	bxls lr
_0215E50C:
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Whisker is in the move of actions 37 to 39.
NONMATCH_FUNC BOOL Boss7Stage__WhiskerFunc_215E514(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState >= 37 && work->gameWork.actionState <= 39;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #0x25
	blo _0215E530
	cmp r0, #0x27
	movls r0, #1
	bxls lr
_0215E530:
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Whisker is in the move of actions 40 to 42.
NONMATCH_FUNC BOOL Boss7Stage__WhiskerFunc_215E538(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState >= 40 && work->gameWork.actionState <= 42;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #0x28
	blo _0215E554
	cmp r0, #0x2a
	movls r0, #1
	bxls lr
_0215E554:
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Picks Johnny's next move from where the player is.
NONMATCH_FUNC void Boss7Stage__JohnnyFunc_215E55C(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (work->bossFlags & BOSS7_FLAG_TEAM_CALLED)
    {
        work->bossFlags &= ~BOSS7_FLAG_TEAM_CALLED;
        Boss7Johnny__Action_2167A3C(work);
        return;
    }

    switch (Boss7Stage__ChooseJohnnyMove(work))
    {
        case 0:
            Boss7Johnny__State2_2167540(work);
            break;

        case 1:
            if (gPlayer->objWork.position.y - work->gameWork.objWork.position.y < -0x80000 && (gPlayer->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR)
                && !Boss7Stage__JohnnyIsAttacking(work))
            {
                // the original takes Johnny's x from the player's y here
                if (gPlayer->objWork.position.y - work->gameWork.objWork.position.x > -0x100000
                    || MATH_ABS(gPlayer->objWork.position.x - work->gameWork.objWork.position.x) < 0x100000)
                    Boss7Johnny__Action_21676D8(work);
            }
            else if (gPlayer->objWork.position.y - work->gameWork.objWork.position.y > 0x40000 && (gPlayer->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR)
                     && !Boss7Stage__JohnnyIsAttacking(work))
            {
                Boss7Johnny__Action_216779C(work);
            }
            else
            {
                Boss7Johnny__Func_216762C(work);
            }
            break;

        case 2:
            if (gPlayer->objWork.position.y - work->gameWork.objWork.position.y < -0x80000)
                Boss7Johnny__Action_21676D8(work);
            else
                Boss7Johnny__Action_2167884(work);
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x3d4]
	tst r1, #0x40
	beq _0215E580
	bic r1, r1, #0x40
	str r1, [r4, #0x3d4]
	bl Boss7Johnny__Action_2167A3C
	ldmia sp!, {r4, pc}
_0215E580:
	bl Boss7Stage__ChooseJohnnyMove
	cmp r0, #0
	beq _0215E5A0
	cmp r0, #1
	beq _0215E5AC
	cmp r0, #2
	beq _0215E680
	ldmia sp!, {r4, pc}
_0215E5A0:
	mov r0, r4
	bl Boss7Johnny__State2_2167540
	ldmia sp!, {r4, pc}
_0215E5AC:
	ldr r1, =gPlayer
	mov r0, #0x80000
	ldr r3, [r1, #0]
	ldr r1, [r4, #0x48]
	ldr r2, [r3, #0x48]
	rsb r0, r0, #0
	sub r1, r2, r1
	cmp r1, r0
	bge _0215E630
	ldr r0, [r3, #0x1c]
	tst r0, #1
	beq _0215E630
	mov r0, r4
	bl Boss7Stage__JohnnyIsAttacking
	cmp r0, #0
	bne _0215E630
	ldr r1, =gPlayer
	mov r0, #0x100000
	ldr r2, [r1, #0]
	ldr r3, [r4, #0x44]
	ldr r1, [r2, #0x48]
	rsb r0, r0, #0
	sub r1, r1, r3
	cmp r1, r0
	bgt _0215E624
	ldr r0, [r2, #0x44]
	subs r0, r0, r3
	rsbmi r0, r0, #0
	cmp r0, #0x100000
	ldmgeia sp!, {r4, pc}
_0215E624:
	mov r0, r4
	bl Boss7Johnny__Action_21676D8
	ldmia sp!, {r4, pc}
_0215E630:
	ldr r0, =gPlayer
	ldr r1, [r4, #0x48]
	ldr r2, [r0, #0]
	ldr r0, [r2, #0x48]
	sub r0, r0, r1
	cmp r0, #0x40000
	ble _0215E674
	ldr r0, [r2, #0x1c]
	tst r0, #1
	beq _0215E674
	mov r0, r4
	bl Boss7Stage__JohnnyIsAttacking
	cmp r0, #0
	bne _0215E674
	mov r0, r4
	bl Boss7Johnny__Action_216779C
	ldmia sp!, {r4, pc}
_0215E674:
	mov r0, r4
	bl Boss7Johnny__Func_216762C
	ldmia sp!, {r4, pc}
_0215E680:
	ldr r1, =gPlayer
	mov r0, #0x80000
	ldr r2, [r1, #0]
	ldr r1, [r4, #0x48]
	ldr r2, [r2, #0x48]
	rsb r0, r0, #0
	sub r1, r2, r1
	cmp r1, r0
	mov r0, r4
	bge _0215E6B0
	bl Boss7Johnny__Action_21676D8
	ldmia sp!, {r4, pc}
_0215E6B0:
	bl Boss7Johnny__Action_2167884
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Johnny is in one of his attacks.
NONMATCH_FUNC BOOL Boss7Stage__JohnnyIsAttacking(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState >= 5 && work->gameWork.actionState <= 27;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #5
	blo _0215E6D8
	cmp r0, #0x1b
	movls r0, #1
	bxls lr
_0215E6D8:
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Johnny is idle.
NONMATCH_FUNC BOOL Boss7Stage__JohnnyFunc_215E6E0(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState == 1;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #1
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}

// Johnny is in the attack of actions 5 to 7.
NONMATCH_FUNC BOOL Boss7Stage__JohnnyFunc_215E6F8(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState >= 5 && work->gameWork.actionState <= 7;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #5
	blo _0215E714
	cmp r0, #7
	movls r0, #1
	bxls lr
_0215E714:
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Johnny is in the attack of actions 8 to 13.
NONMATCH_FUNC BOOL Boss7Stage__JohnnyFunc_215E71C(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState >= 8 && work->gameWork.actionState <= 13;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #8
	blo _0215E738
	cmp r0, #0xd
	movls r0, #1
	bxls lr
_0215E738:
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Johnny is in action 10.
NONMATCH_FUNC BOOL Boss7Stage__JohnnyFunc_215E740(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState == 10;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #0xa
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}

// Johnny is in action 11.
NONMATCH_FUNC BOOL Boss7Stage__JohnnyFunc_215E758(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState == 11;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #0xb
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}

// Johnny is in the attack of actions 20 to 27.
NONMATCH_FUNC BOOL Boss7Stage__JohnnyFunc_215E770(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState >= 20 && work->gameWork.actionState <= 27;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #0x14
	blo _0215E78C
	cmp r0, #0x1b
	movls r0, #1
	bxls lr
_0215E78C:
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Johnny is in action 21.
NONMATCH_FUNC BOOL Boss7Stage__JohnnyFunc_215E794(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState == 21;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #0x15
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}

// Takes the news that Johnny has landed, once.
NONMATCH_FUNC BOOL Boss7Stage__JohnnyFunc_215E7AC(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (!(work->bossFlags & BOSS7_FLAG_LANDED))
        return FALSE;

    work->bossFlags &= ~BOSS7_FLAG_LANDED;
    return TRUE;
#else
    // clang-format off
	ldr r1, [r0, #0x3d4]
	tst r1, #0x100
	moveq r0, #0
	bxeq lr
	bic r1, r1, #0x100
	str r1, [r0, #0x3d4]
	mov r0, #1
	bx lr
// clang-format on
#endif
}

// Johnny is in action 25.
NONMATCH_FUNC BOOL Boss7Stage__JohnnyFunc_215E7CC(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    return work->gameWork.actionState == 25;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #0x19
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}
