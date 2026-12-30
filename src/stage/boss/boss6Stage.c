#include <stage/boss/boss6.h>
#include <stage/boss/bossPlayerHelpers.h>
#include <stage/core/hud.h>
#include <stage/core/titleCard.h>
#include <stage/core/bgmManager.h>
#include <stage/core/ringManager.h>
#include <game/game/gameState.h>
#include <game/stage/gameSystem.h>
#include <game/stage/bossArena.h>
#include <game/stage/mapSys.h>
#include <game/audio/spatialAudio.h>
#include <game/audio/audioSystem.h>
#include <game/graphics/screenShake.h>
#include <game/graphics/drawFadeTask.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/background.h>
#include <game/object/objectManager.h>
#include <game/math/mtMath.h>
#include <game/math/vecMath.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSS6_STAGE_SCALE       0x34CC   // size of every model of the stage (3.3)
#define BOSS6_STAGE_HEALTH      0x400
#define BOSS6_CHUNK_SPACING     0x149FB0 // distance between two pieces of the background
#define BOSS6_CHUNK_LAST_Z      (-BOSS6_CHUNK_SPACING)
#define BOSS6_CHUNK_BEND_Z      0x3DDF10 // the background bends down past this depth
#define BOSS6_GROUND_DEPTH      0x1EEF88
#define BOSS6_BOSS_DROP         0x20FF80 // the boss starts this far above the stage
#define BOSS6_SCROLL_ACCEL      0xCC
#define BOSS6_RESET_HITS_Y      0x230000 // below this the hits taken are forgotten
#define BOSS6_OFF_PLATFORM_Y    0x320000 // below this the player isn't on a platform
#define BOSS6_NO_MAP_BOUNDS_Y   0x30F000
#define BOSS6_NARROW_Y          0x253000
#define BOSS6_NARROW_HEIGHT     0xBC000
#define BOSS6_RING_SPAWN_Z      (-0x320000) // the next ring waits until the last is this far
#define BOSS6_SPRING_VELOCITY   (-0xE000)
#define BOSS6_SPRING_BOMB_Y     0x20000
#define BOSS6_SHADOW_MAX        0xB2000 // height above the ground at which shadows are gone
#define BOSS6_SHADOW_MIN        0x30000
#define BOSS6_SHADOW_RANGE      0x82000

// the camera's two views
#define BOSS6_CAMERA_MAIN 1
#define BOSS6_CAMERA_SUB  2

#define BOSS6_SFX_BOUNCE  0x99
#define BOSS6_STAGE_PRIORITY           (TASK_PRIORITY_UPDATE_LIST_START + 0x1500) // task priority of the stage's objects
#define BOSS6_ENEMY_B_PRIORITY         (TASK_PRIORITY_UPDATE_LIST_START + 0x1501)
#define BOSS6_SKY_SCALE                0xA000 // size of the sky model
#define BOSS6_BACKGROUND_SCALE         0x5DC000 // size of the far background
#define BOSS6_MISSILE_SCALE            0x1A66 // size of the boss's shots
#define BOSS6_FILE_JOINT_ANIM          7 // files of the stage's archive
#define BOSS6_FILE_MATERIAL_ANIM       8
#define BOSS6_FILE_TEXTURE_ANIM        9
#define BOSS6_FILE_BODY_PALETTES       10 // the first of the boss's palettes
#define BOSS6_FILE_CHUNK_PALETTE       0x16
#define BOSS6_FILE_SKY_PALETTES        0x17
#define BOSS6_FILE_LINE_PALETTE        0x1B
#define BOSS6_MAX_HIT_LEVEL            5 // hits in a row past which nothing grows
#define BOSS6_SEQUENCE_LENGTH          4 // attacks in a sequence, and sequences per phase
#define BOSS6_NARROW_AMOUNT            0x107FC0 // width the arena loses at its bottom
#define BOSS6_SHADOW_HEIGHT_SCALE      0x1199 // how much a shadow's volume grows per unit of height
#define BOSS6_HUD_SWITCH_Y             0x2B1000 // above this the player is on the other screen
#define BOSS6_CAMERA_MAIN_Y            0x1F4000 // heights of the camera's target over the ground
#define BOSS6_CAMERA_SUB_Y             0x50000
#define BOSS6_CAMERA_ABOVE_Y           0x21C000
#define BOSS6_CAMERA_RIDE_Y            0x230000
#define BOSS6_CAMERA_RIDE_BOB          0x14000
#define BOSS6_CAMERA_TILT              0x1555 // 30 degrees: how far the camera turns towards a platform

// --------------------
// STRUCTS
// --------------------

// a random number in [base, base + (mask & random) * step]
typedef struct Boss6RandomRange_
{
    u16 base;
    u16 mask;
    u16 step;
} Boss6RandomRange;

// --------------------
// VARIABLES
// --------------------

Task *Boss6Stage__Singleton;
extern RingManager *gRingManagerWork;

#ifdef NON_MATCHING
const char *Boss6__paletteNames[BOSS6_BODY_PALETTES] = {
    "face_pl", "eye_a_pl", "jet_b_pl", "kaiten_pl", "kaiten_b_pl", "kaiten_side_pl", "p_d_pl", "p_db_pl", "side_a_pl", "side_b_pl", "stomac_pl", "tuno_pl",
};
const char Boss6Stage__emptyPath[] = "";
const char Boss6Stage__archiveName[] = "exc";
const char aZ6TaLinePl[] = "z6_ta_line_pl";
const char *Boss6Stage__skyPaletteNames[BOSS6_SKY_PALETTES] = { "z6_cloud_pl", "z6_sky_1_pl", "z6_sky_2_pl", "z6_sky_3_pl" };
const char *Boss6Stage__linePaletteName = "z6_b_a_pl";
const u32 Boss6Stage__ringScript[] = {
    10, 0x76539, 0, 2, 0x91A83, 0, 2, 0x76539, 0x32000, 2, 0x91A83, 0, 2, 0x76539, 0x32000, 2, 0x91A83, 0, 2, 0x3FAA5, 0xC8000, 2, 0x5AFEF, 0, 2, 0x3FAA5,
    0x32000, 2, 0x5AFEF, 0, 2, 0x3FAA5, 0x32000, 2, 0x5AFEF, 0, 2, 0xACFCD, 0xC8000, 2, 0xC8517, 0, 2, 0xACFCD, 0x32000, 2, 0xC8517, 0, 2, 0xACFCD,
    0x32000, 2, 0xC8517, 0, 0xFFFF, 0, 0,
};
const s16 Boss6Stage__phaseHealthThreshold[] = { 716, 409 };
const u16 Boss6Stage__damageTable[] = { 64, 51 };
const fx32 Boss6Stage__damageMultiplierTable[] = { FLOAT_TO_FX32(1.0), 3686, 3276, 2457, FLOAT_TO_FX32(0.5), 1638 };
const fx32 Boss6Stage__scrollSpeedTable[BOSS6_PHASE_COUNT] = { FLOAT_TO_FX32(5.0), FLOAT_TO_FX32(8.0), FLOAT_TO_FX32(11.0) };
const Boss6RandomRange Boss6Stage__attackDelayTable[BOSS6_PHASE_COUNT] = { { 30, 7, 10 }, { 20, 3, 10 }, { 5, 3, 5 } };
const Boss6PlatformMoveConfig Boss6Stage__platformMoveTable[BOSS6_PHASE_COUNT] = { { 60, 120, 60, 60, FLOAT_TO_FX32(8.0) }, { 60, 180, 90, 45, FLOAT_TO_FX32(8.5) }, { 60, 240, 120, 30, FLOAT_TO_FX32(9.0) } };
const Boss6PlatformAttackConfig Boss6Stage__platformAttackTable[BOSS6_PHASE_COUNT] = { { 60, 0, FLOAT_TO_FX32(3.0) }, { 45, 0, FLOAT_TO_FX32(3.5) }, { 30, 0, FLOAT_TO_FX32(4.0) } };
const u16 Boss6Stage__platformRotateSpeedTable[BOSS6_PHASE_COUNT] = { 0, 60, 91 };
const u16 Boss6Stage__attackCountTable[BOSS6_PHASE_COUNT] = { 1, 1, 2 };
const Boss6RandomRange Boss6Stage__platformCooldownTable[] = { { 0, 0, 0 }, { 1200, 15, 30 }, { 900, 7, 30 } };
static const s32 Boss6Stage__attackPatterns_0_0_list[] = { 0 };
static const s32 Boss6Stage__attackPatterns_0_2_list[] = { 0, 0 };
static const s32 Boss6Stage__attackPatterns_1_1_list[] = { 1, 2 };
static const s32 Boss6Stage__attackPatterns_1_2_list[] = { 1, 0, 2 };
static const s32 Boss6Stage__attackPatterns_1_3_list[] = { 3, 0, 3 };
static const s32 Boss6Stage__attackPatterns_2_3_list[] = { 4, 4 };
const Boss6AttackPattern Boss6Stage__attackPatterns[BOSS6_PHASE_COUNT][4] = {
    {
        { Boss6Stage__attackPatterns_0_0_list, 1 },
        { Boss6Stage__attackPatterns_0_0_list, 1 },
        { Boss6Stage__attackPatterns_0_2_list, 2 },
        { Boss6Stage__attackPatterns_0_2_list, 2 },
    },
    {
        { Boss6Stage__attackPatterns_0_2_list, 2 },
        { Boss6Stage__attackPatterns_1_1_list, 2 },
        { Boss6Stage__attackPatterns_1_2_list, 3 },
        { Boss6Stage__attackPatterns_1_3_list, 3 },
    },
    {
        { Boss6Stage__attackPatterns_1_1_list, 2 },
        { Boss6Stage__attackPatterns_1_2_list, 3 },
        { Boss6Stage__attackPatterns_1_3_list, 3 },
        { Boss6Stage__attackPatterns_2_3_list, 2 },
    },
};
static const s32 Boss6Stage__attackSequences_0_0[] = { 0, 0, 1, 0 };
static const s32 Boss6Stage__attackSequences_0_2[] = { 0, 1, 0, 0 };
static const s32 Boss6Stage__attackSequences_0_3[] = { 0, 0, 0, 1 };
static const s32 *const Boss6Stage__attackSequences_0[] = { Boss6Stage__attackSequences_0_0, Boss6Stage__attackSequences_0_0, Boss6Stage__attackSequences_0_2, Boss6Stage__attackSequences_0_3 };
static const s32 Boss6Stage__attackSequences_1_0[] = { 0, 1, 0, 0 };
static const s32 Boss6Stage__attackSequences_1_1[] = { 0, 1, 0, 0 };
static const s32 Boss6Stage__attackSequences_1_2[] = { 0, 0, 1, 0 };
static const s32 Boss6Stage__attackSequences_1_3[] = { 0, 0, 1, 0 };
static const s32 *const Boss6Stage__attackSequences_1[] = { Boss6Stage__attackSequences_1_0, Boss6Stage__attackSequences_1_1, Boss6Stage__attackSequences_1_2, Boss6Stage__attackSequences_1_3 };
static const s32 Boss6Stage__attackSequences_2_0[] = { 2, 0, 1, 0 };
static const s32 Boss6Stage__attackSequences_2_1[] = { 2, 0, 1, 0 };
static const s32 Boss6Stage__attackSequences_2_2[] = { 2, 0, 0, 0 };
static const s32 Boss6Stage__attackSequences_2_3[] = { 2, 0, 1, 0 };
static const s32 *const Boss6Stage__attackSequences_2[] = { Boss6Stage__attackSequences_2_0, Boss6Stage__attackSequences_2_1, Boss6Stage__attackSequences_2_2, Boss6Stage__attackSequences_2_3 };
const s32 *const *const Boss6Stage__attackSequences[BOSS6_PHASE_COUNT] = { Boss6Stage__attackSequences_0, Boss6Stage__attackSequences_1, Boss6Stage__attackSequences_2 };
const u16 Boss6Stage__hitAngleLimitTable[] = { 182, 728, 1456, 2184, 2912, 3640 };
const Boss6RandomRange Boss6Stage__platformActionDelayTable[][BOSS6_PHASE_COUNT] = { { { 0, 0, 0 }, { 900, 15, 30 }, { 600, 15, 30 } }, { { 0, 0, 0 }, { 600, 7, 30 }, { 300, 7, 30 } } };
// the smallest angle of a hit and the bits of a random number that go on top of it, by hit level
const u16 Boss6Stage__hitAngleSpreadTable[][2] = {
    { 0, 1023 },
    { 364, 1023 },
    { 728, 1023 },
    { 1820, 1023 },
    { 2912, 1023 },
    { 3640, 1023 },
};
// sideways and upwards: the assembly has a second name, hitForceYTable, for the second column
const fx32 Boss6Stage__hitForceXTable[][2] = {
    { FLOAT_TO_FX32(2.0), FLOAT_TO_FX32(6.0) },
    { FLOAT_TO_FX32(2.5), 0x5999 },
    { FLOAT_TO_FX32(3.0), 0x5333 },
    { FLOAT_TO_FX32(4.0), 0x4CCC },
    { FLOAT_TO_FX32(4.5), 0x4666 },
    { FLOAT_TO_FX32(5.0), FLOAT_TO_FX32(4.0) },
};
const u16 Boss6Stage__attackIntervalBonusTable[] = { 0, 0, 0, 1, 1, 2 };
const VecFx32 Boss6Stage__cameraUpMain = { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(1.0), FLOAT_TO_FX32(0.0) };
const VecFx32 Boss6Stage__cameraUpSub = { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(1.0), FLOAT_TO_FX32(0.0) };
#else
extern const char *Boss6__paletteNames[BOSS6_BODY_PALETTES];
extern const char Boss6Stage__emptyPath[];
extern const char Boss6Stage__archiveName[];
extern const char aZ6TaLinePl[];
extern const char *Boss6Stage__skyPaletteNames[BOSS6_SKY_PALETTES];
extern const char *Boss6Stage__linePaletteName;
extern const u32 Boss6Stage__ringScript[];
extern const s16 Boss6Stage__phaseHealthThreshold[];
extern const u16 Boss6Stage__damageTable[];
extern const fx32 Boss6Stage__damageMultiplierTable[];
extern const fx32 Boss6Stage__scrollSpeedTable[BOSS6_PHASE_COUNT];
extern const Boss6RandomRange Boss6Stage__attackDelayTable[BOSS6_PHASE_COUNT];
extern const Boss6PlatformMoveConfig Boss6Stage__platformMoveTable[BOSS6_PHASE_COUNT];
extern const Boss6PlatformAttackConfig Boss6Stage__platformAttackTable[BOSS6_PHASE_COUNT];
extern const u16 Boss6Stage__platformRotateSpeedTable[BOSS6_PHASE_COUNT];
extern const u16 Boss6Stage__attackCountTable[BOSS6_PHASE_COUNT];
extern const Boss6RandomRange Boss6Stage__platformCooldownTable[];
extern const Boss6AttackPattern Boss6Stage__attackPatterns[BOSS6_PHASE_COUNT][4];
extern const s32 *const *const Boss6Stage__attackSequences[BOSS6_PHASE_COUNT];
extern const u16 Boss6Stage__hitAngleLimitTable[];
extern const Boss6RandomRange Boss6Stage__platformActionDelayTable[][BOSS6_PHASE_COUNT];
extern const u16 Boss6Stage__hitAngleSpreadTable[][2];
extern const fx32 Boss6Stage__hitForceXTable[][2];
extern const fx32 Boss6Stage__hitForceYTable[][2];
extern const u16 Boss6Stage__attackIntervalBonusTable[];
extern const VecFx32 Boss6Stage__cameraUpMain;
extern const VecFx32 Boss6Stage__cameraUpSub;
#endif

// --------------------
// FUNCTION DECLS
// --------------------

// parts of boss6 that are written in other files
extern void Boss6__State_Active(Boss6 *work);
extern void Boss6__Destructor(Task *task);
extern void Boss6__Draw(void);
extern void Boss6__Collide(void);
extern void Boss6__OnDefend_Weak(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
extern void Boss6__Action_Init(Boss6 *work);
extern void Boss6Platform__State_Active(Boss6Platform *work);
extern void Boss6Platform__Destructor(Task *task);
extern void Boss6Platform__Draw(void);
extern void Boss6Platform__Action_Center(Boss6Platform *work);
extern void Boss6Platform__Action_Ascend(Boss6Platform *work);
extern void Boss6Platform__Action_Descend(Boss6Platform *work);
extern void Boss6EnemyA__State_Active(Boss6EnemyA *work);
extern void Boss6EnemyA__Action_Init(Boss6EnemyA *work);
extern void Boss6EnemyB__State_Active(Boss6EnemyB *work);
extern void Boss6EnemyB__Destructor(Task *task);
extern void Boss6EnemyB__Draw(void);
extern void Boss6EnemyB__Action_Enter(Boss6EnemyB *work);
extern void Boss6Missile__State_Active(Boss6Missile *work);
extern void Boss6Missile__Collide(void);
extern void Boss6Missile__OnHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
extern void Boss6Missile__Action_Fly(Boss6Missile *work);
extern void Boss6Ring__State_Active(Boss6Ring *work);
extern void Boss6Ring__Draw(void);
extern void Boss6Ring__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
extern StageTask *Boss6__SpawnRing(StageTask *parent, fx32 x, fx32 y);

fx32 Boss6Stage__GetScrollSpeed(void);
void Boss6Stage__PlayerDraw(void);
void Boss6Stage__DrawPlayer(Player *player, Boss6Stage *stage);
fx32 Boss6Stage__GetShadowDistance(Player *player, OBS_RECT_WORK *collider);
void Boss6Stage__LoadAssets(Boss6Assets *assets);
void Boss6Wobble__Init(Boss6Wobble *wobble, fx32 amplitudeX, fx32 amplitudeY, fx32 amplitudeZ, u16 speedX, u16 speedY, u16 speedZ);
void Boss6Wobble__Process(Boss6Wobble *wobble);
u16 Boss6Wobble__GetRandomAcceleration(u16 speed);
void Boss6Enemy__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
Boss6Platform *Boss6Stage__FindStoodPlatform(Boss6Stage *work);
void Boss6__GetMuzzleDirection(Boss6 *work, VecFx32 *direction);
void Boss6__GetMuzzlePosition(Boss6 *work, fx32 distance, VecFx32 *position);
void Boss6Stage__DrawShadow(StageTask *work, AnimatorMDL *aniShadow, AnimatorMDL *aniCircle, fx32 offset);
BOOL Boss6RingSpawner__CanSpawn(Boss6RingSpawner *spawner);
void Boss6RingSpawner__Spawn(Boss6Stage *work, Boss6RingSpawner *spawner);
void Boss6RingSpawner__Process(Boss6Stage *work, Boss6RingSpawner *spawner);
s32 Boss6Stage__GetNextAttack(Boss6Stage *work, Boss6AttackSelector *selector);
BOOL Boss6Stage__IsPlatformBusy(Boss6Stage *work);
void Boss6Stage__ProcessPlatforms(Boss6Stage *work, u16 *timer);
void Boss6Stage__CheckForgetHits(Boss6Stage *work);
void Boss6Stage__ResetHitCount(Boss6Stage *work);
void Boss6Stage__AddHitCount(Boss6Stage *work);
u16 Boss6Stage__GetHitCount(Boss6Stage *work);
u16 Boss6Stage__GetHitLevel(Boss6Stage *work);
void Boss6Stage__UpdatePlayerOnPlatform(Boss6Stage *work);
void Boss6Stage__SetPlayerOnPlatform(Boss6Stage *work);
BOOL Boss6Stage__IsPlayerOnPlatform(Boss6Stage *work);
void Boss6Stage__ProcessPlayerBounds(void);
Boss6Phase Boss6Stage__GetPhase(Boss6Stage *work);
u16 Boss6Stage__GetBossDmg(void);
fx32 Boss6Stage__GetDamageMultiplier(Boss6Stage *work);
fx32 Boss6Stage__GetTargetScrollSpeed(Boss6Stage *work);
u16 Boss6Stage__GetAttackDelay(Boss6Stage *work);
const Boss6PlatformMoveConfig *Boss6Stage__GetPlatformMoveConfig(Boss6Stage *work);
const Boss6PlatformAttackConfig *Boss6Stage__GetPlatformAttackConfig(Boss6Stage *work);
u16 Boss6Stage__GetPlatformRotateSpeed(Boss6Stage *work);
u16 Boss6Stage__GetPlatformCooldown(Boss6Stage *work);
u16 Boss6Stage__GetAttackCount(Boss6Stage *work);
const Boss6AttackPattern *Boss6Stage__GetAttackPattern(Boss6Stage *work);
u16 Boss6Stage__GetHitAngleLimit(Boss6Stage *work);
u16 Boss6Stage__GetHitAngleSpread(Boss6Stage *work);
fx32 Boss6Stage__GetHitForceX(Boss6Stage *work);
fx32 Boss6Stage__GetHitForceY(Boss6Stage *work);
u16 Boss6Stage__GetAttackIntervalBonus(Boss6Stage *work);
u16 Boss6Stage__GetPlatformActionDelay(Boss6Stage *work);
void Boss6Stage__SetupMainCamera(Boss6Stage *work);
void Boss6Stage__SetupSubCamera(Boss6Stage *work);
void Boss6Stage__SetCameraAbove(Boss6Stage *work);
void Boss6Stage__SetCameraPlatform(Boss6Stage *work);
void Boss6Stage__InitChunkList(Boss6ChunkList *chunkList);
void Boss6Stage__HandleStageChunks(Boss6Stage *work);
void Boss6Stage__DrawStage(Boss6Stage *work);
void Boss6Stage__HandleChunkAngle(MtxFx33 *rotation, fx32 z);
void Boss6Stage__HandleHUDSwitch(Boss6Stage *work);
void Boss6Stage__State_Active(Boss6Stage *work);
void Boss6Stage__Destructor(Task *task);
void Boss6Stage__Draw(void);
void Boss6Stage__StageState_Init(Boss6Stage *work);
void Boss6Stage__StageState_WaitTitleCard(Boss6Stage *work);

// --------------------
// INLINE FUNCTIONS
// --------------------

// the last boss of the rematch mission has a setting of its own
RUSH_INLINE BOOL IsBossRematchFinal(void)
{
    return gameState.gameMode == GAMEMODE_MISSION && gameState.missionType == MISSION_TYPE_BOSS_REMATCH;
}

// --------------------
// FUNCTIONS
// --------------------

// Sets up the fight: the falling stage, its background pieces and palettes, then the boss and the two platforms.
NONMATCH_FUNC Boss6Stage *Boss6Stage__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    Task *task = TaskCreate(StageTask_Main, Boss6Stage__Destructor, TASK_FLAG_NONE, 0, BOSS6_STAGE_PRIORITY, TASK_GROUP(2), Boss6Stage);
    Boss6Stage *work;
    NNSFndArchive arc;

    Boss6Stage__Singleton = task;
    work                  = TaskGetWork(task, Boss6Stage);
    MI_CpuClear16(work, sizeof(Boss6Stage));
    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

    work->gameWork.objWork.state = (StageTaskState)Boss6Stage__State_Active;
    work->gameWork.objWork.ppOut = (StageTaskOutFunc)Boss6Stage__Draw;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT | STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_POSITION | DISPLAY_FLAG_DISABLE_ROTATION | DISPLAY_FLAG_SCREEN_RELATIVE;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS
                                        | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->gameWork.objWork.scale.x = BOSS6_STAGE_SCALE;
    work->gameWork.objWork.scale.y = BOSS6_STAGE_SCALE;
    work->gameWork.objWork.scale.z = BOSS6_STAGE_SCALE;

    work->health       = BOSS6_STAGE_HEALTH;
    work->groundHeight = -y;
    work->stageState   = Boss6Stage__StageState_Init;
    Boss6Stage__InitChunkList(&work->chunkList);
    work->chunkList.origin.x = BOSS6_CENTER_X;
    work->chunkList.origin.y = -y;
    work->chunkList.origin.z = BOSS6_GROUND_DEPTH;
    fx32 scrollSpeed         = Boss6Stage__GetTargetScrollSpeed(work);
    work->chunkList.velocity.x = 0;
    work->chunkList.velocity.y = 0;
    work->chunkList.velocity.z = scrollSpeed;

    BossHelpers__Unknown2038AEC__Init(&work->ringSpawner.script, (void *)Boss6Stage__ringScript, 12);
    BossHelpers__InitLights(&work->light);
    Boss6Stage__LoadAssets(&work->assets);
    BossHelpers__Model__InitSystem();

    for (u32 i = 0; i < BOSS6_CHUNK_TYPES; i++)
    {
        ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->chunkList.aniChunk[i], Boss6Stage__emptyPath, i, &gBossAssetFileList[2], NULL);
        work->gameWork.objWork.obj_3d = NULL;
    }
    ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniSky[0], Boss6Stage__emptyPath, 9, &gBossAssetFileList[0], NULL);
    work->gameWork.objWork.obj_3d            = NULL;
    work->aniSky[0].ani.work.scale.z         = BOSS6_SKY_SCALE;
    work->aniSky[0].ani.work.scale.x         = BOSS6_SKY_SCALE;
    work->aniSky[0].ani.work.matrixOpIDs[0]  = MATRIX_OP_IDENTITY_TRANSLATE;
    work->aniSky[0].ani.work.matrixOpIDs[1]  = MATRIX_OP_SCALE;
    work->aniSky[0].ani.work.matrixOpIDs[2]  = MATRIX_OP_NONE;
    ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniSky[1], Boss6Stage__emptyPath, 10, &gBossAssetFileList[0], NULL);
    work->gameWork.objWork.obj_3d           = NULL;
    work->aniSky[1].ani.work.matrixOpIDs[0] = MATRIX_OP_NONE;

    NNS_FndMountArchive(&arc, Boss6Stage__archiveName, gGameArchiveStage);
    for (s32 i = 0; i < BOSS6_CHUNK_TYPES; i++)
    {
        void *file = NNS_FndGetArchiveFileByIndex(&arc, BOSS6_FILE_CHUNK_PALETTE);
        InitPaletteAnimator(&work->chunkList.aniPalette[i], file, 0, ANIMATORBPA_FLAG_CAN_LOOP, PALETTE_MODE_TEXTURE,
                            Asset3DSetup_GetPaletteFromName(NNS_G3dGetTex((NNSG3dResFileHeader *)gBossAssetFileList[2].fileData), aZ6TaLinePl));
    }

    for (s32 i = 0; i < BOSS6_SKY_PALETTES; i++)
    {
        void *file = NNS_FndGetArchiveFileByIndex(&arc, i + BOSS6_FILE_SKY_PALETTES);
        InitPaletteAnimator(&work->aniSkyPalette[i], file, 0, ANIMATORBPA_FLAG_NONE, PALETTE_MODE_TEXTURE,
                            Asset3DSetup_GetPaletteFromName(NNS_G3dGetTex((NNSG3dResFileHeader *)gBossAssetFileList[3].fileData), Boss6Stage__skyPaletteNames[i]));
    }
    BossHelpers__SetPaletteAnimations(work->aniSkyPalette, BOSS6_SKY_PALETTES, 0, FALSE);

    void *file = NNS_FndGetArchiveFileByIndex(&arc, BOSS6_FILE_LINE_PALETTE);
    InitPaletteAnimator(work->aniLinePalette, file, 0, ANIMATORBPA_FLAG_NONE, PALETTE_MODE_TEXTURE,
                        Asset3DSetup_GetPaletteFromName(NNS_G3dGetTex((NNSG3dResFileHeader *)gBossAssetFileList[0].fileData), Boss6Stage__linePaletteName));
    BossHelpers__SetPaletteAnimations(work->aniLinePalette, 1, 1, TRUE);
    NNS_FndUnmountArchive(&arc);

    Boss6 *boss = SpawnStageObject(MAPOBJECT_296, BOSS6_CENTER_X, y - BOSS6_BOSS_DROP, Boss6);
    work->boss  = boss;
    boss->stage = work;
    for (s32 i = 0; i < BOSS6_PLATFORM_COUNT; i++)
    {
        Boss6Platform *platform = SpawnStageObjectParam(MAPOBJECT_297, work->boss->gameWork.objWork.position.x, work->boss->gameWork.objWork.position.y, Boss6Platform, i);
        work->platforms[i]      = platform;
        platform->stage         = work;
    }

    InitSpatialAudioConfig();
    renderCoreSwapBuffer.sortMode = GX_SORTMODE_MANUAL;

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x80
	mov r3, #0x1500
	mov r6, r0
	mov r5, r1
	str r2, [sp, #0x14]
	str r3, [sp]
	mov r0, #2
	mov r2, #0
	str r0, [sp, #4]
	ldr r4, =0x00000E28
	ldr r0, =StageTask_Main
	ldr r1, =Boss6Stage__Destructor
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	ldr r1, =Boss6Stage__Singleton
	str r0, [r1]
	bl GetTaskWork_
	mov r8, r0
	mov r0, #0
	mov r1, r8
	mov r2, r4
	bl MIi_CpuClear16
	ldr r3, [sp, #0x14]
	mov r1, r6
	mov r2, r5
	mov r0, r8
	bl GameObject__InitFromObject
	ldr r1, =Boss6Stage__State_Active
	ldr r0, =Boss6Stage__Draw
	str r1, [r8, #0xf4]
	str r0, [r8, #0xfc]
	ldr r0, [r8, #0x18]
	ldr r2, =0x000034CC
	orr r0, r0, #0x12
	str r0, [r8, #0x18]
	ldr r0, [r8, #0x20]
	mov r1, #0x400
	orr r0, r0, #0x2180
	str r0, [r8, #0x20]
	ldr r3, [r8, #0x1c]
	add r0, r8, #0x300
	orr r3, r3, #0xa300
	str r3, [r8, #0x1c]
	str r2, [r8, #0x38]
	str r2, [r8, #0x3c]
	str r2, [r8, #0x40]
	strh r1, [r0, #0x80]
	ldr r0, [sp, #0x14]
	ldr r1, =Boss6Stage__StageState_Init
	rsb r4, r0, #0
	str r4, [r8, #0x38c]
	add r0, r8, #0x390
	str r1, [r8, #0x37c]
	bl Boss6Stage__InitChunkList
	ldr r1, =0x00083FE0
	ldr r0, =0x001EEF88
	str r1, [r8, #0x390]
	str r4, [r8, #0x394]
	str r0, [r8, #0x398]
	mov r0, r8
	bl Boss6Stage__GetTargetScrollSpeed
	mov r1, #0
	str r1, [r8, #0x39c]
	str r1, [r8, #0x3a0]
	str r0, [r8, #0x3a4]
	add r0, r8, #0x23c
	ldr r1, =Boss6Stage__ringScript
	add r0, r0, #0x800
	mov r2, #0xc
	bl BossHelpers__Unknown2038AEC__Init
	add r0, r8, #0x154
	add r0, r0, #0xc00
	bl BossHelpers__InitLights
	add r0, r8, #0x364
	bl Boss6Stage__LoadAssets
	bl BossHelpers__Model__InitSystem
	mov r9, #0
	add r0, r8, #0x158
	ldr r7, =gBossAssetFileList+0x00000010
	ldr r4, =Boss6Stage__emptyPath
	add r10, r0, #0x400
	mov r6, r9
	mov r5, r9
_02153B18:
	str r7, [sp]
	mov r0, r8
	mov r1, r10
	mov r2, r4
	mov r3, r9
	str r6, [sp, #4]
	bl ObjAction3dNNModelLoad
	add r9, r9, #1
	str r5, [r8, #0x12c]
	cmp r9, #3
	add r10, r10, #0x17c
	blt _02153B18
	ldr r0, =gBossAssetFileList
	add r4, r8, #0x258
	str r0, [sp]
	ldr r2, =Boss6Stage__emptyPath
	mov r0, r8
	add r1, r4, #0x800
	mov r3, #9
	str r5, [sp, #4]
	bl ObjAction3dNNModelLoad
	mov r6, #0
	add r5, r8, #0x3d4
	mov r0, #0xa000
	str r6, [r8, #0x12c]
	str r0, [r4, #0x820]
	str r0, [r4, #0x818]
	mov r0, #0xc
	strb r0, [r4, #0x80a]
	mov r0, #0x13
	strb r0, [r4, #0x80b]
	ldr r0, =gBossAssetFileList
	strb r6, [r4, #0x80c]
	str r0, [sp]
	ldr r2, =Boss6Stage__emptyPath
	mov r0, r8
	add r1, r5, #0x800
	mov r3, #0xa
	str r6, [sp, #4]
	bl ObjAction3dNNModelLoad
	mov r1, r6
	str r1, [r8, #0x12c]
	strb r1, [r5, #0x80a]
	ldr r0, =gGameArchiveStage
	ldr r1, =Boss6Stage__archiveName
	ldr r2, [r0, #0]
	add r0, sp, #0x18
	bl NNS_FndMountArchive
	add r0, r8, #0x1cc
	ldr r4, =gBossAssetFileList
	add r10, r0, #0x800
	mov r9, r6
	add r7, sp, #0x18
	mov r11, #0x16
	mov r5, #5
_02153BF4:
	mov r0, r7
	mov r1, r11
	bl NNS_FndGetArchiveFileByIndex
	mov r6, r0
	ldr r0, [r4, #0x10]
	bl NNS_G3dGetTex
	ldr r1, =aZ6TaLinePl
	bl Asset3DSetup_GetPaletteFromName
	str r5, [sp]
	str r0, [sp, #4]
	mov r1, r6
	mov r0, r10
	mov r2, #0
	mov r3, #2
	bl InitPaletteAnimator
	add r9, r9, #1
	add r10, r10, #0x20
	cmp r9, #3
	blt _02153BF4
	add r0, r8, #0x188
	ldr r6, =Boss6Stage__skyPaletteNames
	ldr r4, =gBossAssetFileList
	add r9, r0, #0xc00
	mov r10, #0
	add r11, sp, #0x18
	mov r5, #5
_02153C5C:
	mov r0, r11
	add r1, r10, #0x17
	bl NNS_FndGetArchiveFileByIndex
	mov r7, r0
	ldr r0, [r4, #0x18]
	bl NNS_G3dGetTex
	ldr r1, [r6, r10, lsl #2]
	bl Asset3DSetup_GetPaletteFromName
	str r5, [sp]
	mov r2, #0
	str r0, [sp, #4]
	mov r1, r7
	mov r0, r9
	mov r3, r2
	bl InitPaletteAnimator
	add r10, r10, #1
	add r9, r9, #0x20
	cmp r10, #4
	blt _02153C5C
	add r0, r8, #0x188
	mov r2, #0
	mov r3, r2
	add r0, r0, #0xc00
	mov r1, #4
	bl BossHelpers__SetPaletteAnimations
	add r0, sp, #0x18
	mov r1, #0x1b
	bl NNS_FndGetArchiveFileByIndex
	ldr r1, =gBossAssetFileList
	mov r4, r0
	ldr r0, [r1, #0]
	bl NNS_G3dGetTex
	ldr r1, =Boss6Stage__finalConfig
	ldr r1, [r1, #0]
	bl Asset3DSetup_GetPaletteFromName
	mov r2, #5
	str r2, [sp]
	str r0, [sp, #4]
	add r0, r8, #0x208
	mov r2, #0
	mov r1, r4
	add r0, r0, #0xc00
	mov r3, r2
	bl InitPaletteAnimator
	mov r1, #1
	add r0, r8, #0x208
	add r0, r0, #0xc00
	mov r2, r1
	mov r3, r1
	bl BossHelpers__SetPaletteAnimations
	add r0, sp, #0x18
	bl NNS_FndUnmountArchive
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	str r3, [sp, #0xc]
	ldr r4, =0xFFDF0080
	ldr r2, [sp, #0x14]
	ldr r1, =0x00083FE0
	mov r0, #0x128
	add r2, r2, r4
	str r3, [sp, #0x10]
	bl GameObject__SpawnObject
	str r0, [r8, #0x370]
	mov r6, #0
	ldr r4, =0x00000129
	str r8, [r0, #0x370]
	mov r5, r6
_02153D70:
	ldr r2, [r8, #0x370]
	and r0, r6, #0xff
	str r5, [sp]
	str r5, [sp, #4]
	str r5, [sp, #8]
	str r5, [sp, #0xc]
	str r0, [sp, #0x10]
	ldr r1, [r2, #0x44]
	ldr r2, [r2, #0x48]
	mov r0, r4
	mov r3, r5
	bl GameObject__SpawnObject
	add r1, r8, r6, lsl #2
	add r6, r6, #1
	str r0, [r1, #0x374]
	str r8, [r0, #0x370]
	cmp r6, #2
	blt _02153D70
	bl InitSpatialAudioConfig
	ldr r1, =renderCoreSwapBuffer
	mov r2, #1
	mov r0, r8
	str r2, [r1, #4]
	add sp, sp, #0x80
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Spawns the boss above the stage with its two hit boxes (body and weak point), model, shadows and palettes.
NONMATCH_FUNC Boss6 *Boss6__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    Task *task  = TaskCreate(StageTask_Main, Boss6__Destructor, TASK_FLAG_NONE, 0, BOSS6_STAGE_PRIORITY, TASK_GROUP(2), Boss6);
    Boss6 *work = TaskGetWork(task, Boss6);
    NNSFndArchive arc;

    MI_CpuClear16(work, sizeof(Boss6));
    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

    work->gameWork.objWork.state     = (StageTaskState)Boss6__State_Active;
    work->gameWork.objWork.ppOut     = (StageTaskOutFunc)Boss6__Draw;
    work->gameWork.objWork.ppCollide = (StageTaskCollideFunc)Boss6__Collide;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_ROTATION | DISPLAY_FLAG_SCREEN_RELATIVE;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->gameWork.objWork.scale.x    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.scale.y    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.scale.z    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.position.x = x;
    work->gameWork.objWork.position.y = y;
    work->gameWork.objWork.position.z = 0;

    work->sndHandle = AllocSndHandle();
    Boss6Wobble__Init(&work->wobble, 0x20000, 0x10000, 0xA000, 0x49, 0x137, 0x112);

    ObjRect__SetAttackStat(&work->gameWork.colliders[0], 3, 64);
    ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 3, 63);
    ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -39, -39, -92, 39, 79, 105);
    work->gameWork.colliders[0].parent = &work->gameWork.objWork;
    work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;

    ObjRect__SetAttackStat(&work->gameWork.colliders[1], 0, 0);
    ObjRect__SetDefenceStat(&work->gameWork.colliders[1], 2, 63);
    ObjRect__SetBox3D(&work->gameWork.colliders[1].rect, -14, 0, -79, 14, 19, 52);
    work->gameWork.colliders[1].parent    = &work->gameWork.objWork;
    work->gameWork.colliders[1].onDefend  = Boss6__OnDefend_Weak;
    work->gameWork.colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;

    Boss6Stage__LoadAssets(&work->assets);

    ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniBody, Boss6Stage__emptyPath, 0, &gBossAssetFileList[0], NULL);
    work->gameWork.objWork.obj_3d           = NULL;
    work->aniBody.ani.work.scale.x          = BOSS6_STAGE_SCALE;
    work->aniBody.ani.work.scale.y          = BOSS6_STAGE_SCALE;
    work->aniBody.ani.work.scale.z          = BOSS6_STAGE_SCALE;
    work->aniBody.ani.work.matrixOpIDs[0]   = MATRIX_OP_FLUSH_VP;
    work->aniBody.ani.work.matrixOpIDs[1]   = MATRIX_OP_NONE;
    ObjAction3dNNMotionLoad(&work->gameWork.objWork, &work->aniBody, "/boss6.nsbca", NULL, gGameArchiveStage);
    BossHelpers__SetAnimation(&work->aniBody.ani, B3D_ANIM_JOINT_ANIM, work->aniBody.resources[B3D_RESOURCE_JOINT_ANIM], 3, NULL, TRUE);
    NNS_G3dRenderObjSetCallBack(&work->aniBody.ani.renderObj, BossHelpers__Model__RenderCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_C);
    BossHelpers__Model__Init(work->aniBody.ani.renderObj.resMdl, "body_weak", 30, NULL, NULL);
    BossHelpers__Model__Init(work->aniBody.ani.renderObj.resMdl, "body_muzzle", 29, NULL, NULL);
    ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniShadow[0], Boss6Stage__emptyPath, 1, &gBossAssetFileList[0], NULL);
    work->gameWork.objWork.obj_3d = NULL;
    ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniShadow[1], Boss6Stage__emptyPath, 2, &gBossAssetFileList[0], NULL);
    work->gameWork.objWork.obj_3d = NULL;

    NNS_FndMountArchive(&arc, Boss6Stage__archiveName, gGameArchiveStage);
    for (s32 i = 0; i < BOSS6_BODY_PALETTES; i++)
    {
        void *file = NNS_FndGetArchiveFileByIndex(&arc, i + BOSS6_FILE_BODY_PALETTES);
        InitPaletteAnimator(&work->aniPalette[i], file, 0, ANIMATORBPA_FLAG_NONE, PALETTE_MODE_TEXTURE,
                            Asset3DSetup_GetPaletteFromName(NNS_G3dGetTex((NNSG3dResFileHeader *)gBossAssetFileList[0].fileData), Boss6__paletteNames[i]));
    }
    BossHelpers__SetPaletteAnimations(work->aniPalette, BOSS6_BODY_PALETTES, 0, FALSE);
    NNS_FndUnmountArchive(&arc);

    Boss6__Action_Init(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x74
	mov r3, #0x1500
	mov r7, r0
	mov r5, r1
	mov r4, r2
	str r3, [sp]
	mov r0, #2
	mov r2, #0
	str r0, [sp, #4]
	ldr r6, =0x00000A8C
	ldr r0, =StageTask_Main
	ldr r1, =Boss6__Destructor
	mov r3, r2
	str r6, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r8, r0
	mov r0, #0
	mov r1, r8
	mov r2, r6
	bl MIi_CpuClear16
	mov r1, r7
	mov r0, r8
	mov r2, r5
	mov r3, r4
	bl GameObject__InitFromObject
	ldr r1, =Boss6__State_Active
	ldr r0, =Boss6__Draw
	str r1, [r8, #0xf4]
	str r0, [r8, #0xfc]
	ldr r0, =Boss6__Collide
	mov r1, #0x1000
	str r0, [r8, #0x108]
	ldr r2, [r8, #0x18]
	mov r0, #0
	orr r2, r2, #0x10
	str r2, [r8, #0x18]
	ldr r2, [r8, #0x20]
	orr r2, r2, #0x180
	str r2, [r8, #0x20]
	ldr r2, [r8, #0x1c]
	orr r2, r2, #0x8300
	str r2, [r8, #0x1c]
	str r1, [r8, #0x38]
	str r1, [r8, #0x3c]
	str r1, [r8, #0x40]
	str r5, [r8, #0x44]
	str r4, [r8, #0x48]
	str r0, [r8, #0x4c]
	bl AllocSndHandle
	str r0, [r8, #0xa88]
	mov r1, #0x49
	str r1, [sp]
	add r0, r1, #0xee
	str r0, [sp, #4]
	add r0, r1, #0xc9
	str r0, [sp, #8]
	add r0, r8, #0x3c4
	mov r1, #0x20000
	mov r2, #0x10000
	mov r3, #0xa000
	bl Boss6Wobble__Init
	add r0, r8, #0x218
	mov r1, #3
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	add r0, r8, #0x218
	mov r1, #3
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	mov r0, #0x27
	mov r3, #0x69
	str r0, [sp]
	mov r0, #0x4f
	sub r1, r3, #0x90
	stmib sp, {r0, r3}
	mov r2, r1
	add r0, r8, #0x218
	sub r3, r3, #0xc5
	bl ObjRect__SetBox3D
	str r8, [r8, #0x234]
	ldr r0, [r8, #0x230]
	mov r1, #0
	orr r3, r0, #4
	mov r2, r1
	add r0, r8, #0x258
	str r3, [r8, #0x230]
	bl ObjRect__SetAttackStat
	add r0, r8, #0x258
	mov r1, #2
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	mov r0, #0xe
	str r0, [sp]
	mov r0, #0x13
	str r0, [sp, #4]
	mov r0, #0x34
	mov r2, #0
	str r0, [sp, #8]
	sub r1, r0, #0x42
	add r0, r8, #0x258
	sub r3, r2, #0x4f
	bl ObjRect__SetBox3D
	ldr r1, =Boss6__OnDefend_Weak
	str r8, [r8, #0x274]
	str r1, [r8, #0x27c]
	ldr r1, [r8, #0x270]
	add r0, r8, #0x364
	orr r1, r1, #4
	str r1, [r8, #0x270]
	bl Boss6Stage__LoadAssets
	add r4, r8, #0x214
	ldr r0, =gBossAssetFileList
	mov r3, #0
	stmia sp, {r0, r3}
	ldr r2, =Boss6Stage__emptyPath
	mov r0, r8
	add r1, r4, #0x400
	bl ObjAction3dNNModelLoad
	mov r3, #0
	str r3, [r8, #0x12c]
	add r1, r6, #0x2a40
	str r1, [r4, #0x418]
	str r1, [r4, #0x41c]
	str r1, [r4, #0x420]
	mov r0, #4
	strb r0, [r4, #0x40a]
	ldr r1, =gGameArchiveStage
	strb r3, [r4, #0x40b]
	ldr r2, [r1, #0]
	mov r0, r8
	str r2, [sp]
	ldr r2, =aBoss6Nsbca
	add r1, r4, #0x400
	bl ObjAction3dNNMotionLoad
	mov r1, #0
	str r1, [sp]
	mov r0, #1
	str r0, [sp, #4]
	ldr r2, [r4, #0x548]
	add r0, r4, #0x400
	mov r3, #3
	bl BossHelpers__SetAnimation
	ldr r1, =BossHelpers__Model__RenderCallback
	mov r5, #3
	add r0, r4, #0x490
	mov r2, #0
	mov r3, #6
	str r5, [sp]
	bl NNS_G3dRenderObjSetCallBack
	mov r3, #0
	str r3, [sp]
	ldr r0, [r4, #0x494]
	ldr r1, =aBodyWeak_0
	mov r2, #0x1e
	bl BossHelpers__Model__Init
	mov r3, #0
	str r3, [sp]
	ldr r0, [r4, #0x494]
	ldr r1, =aBodyMuzzle_0
	mov r2, #0x1d
	bl BossHelpers__Model__Init
	ldr r1, =gBossAssetFileList
	mov r0, #0
	str r1, [sp]
	str r0, [sp, #4]
	ldr r2, =Boss6Stage__emptyPath
	mov r0, r8
	add r1, r8, #0x790
	mov r3, #1
	bl ObjAction3dNNModelLoad
	mov r2, #0
	ldr r1, =gBossAssetFileList
	str r2, [r8, #0x12c]
	stmia sp, {r1, r2}
	add r1, r8, #0x10c
	ldr r2, =Boss6Stage__emptyPath
	mov r0, r8
	add r1, r1, #0x800
	mov r3, #2
	bl ObjAction3dNNModelLoad
	mov r0, #0
	str r0, [r8, #0x12c]
	ldr r2, =gGameArchiveStage
	ldr r1, =Boss6Stage__archiveName
	ldr r2, [r2, #0]
	add r0, sp, #0xc
	bl NNS_FndMountArchive
	add r0, r8, #0x94
	ldr r6, =Boss6__paletteNames
	ldr r4, =gBossAssetFileList
	mov r9, #0
	add r10, r0, #0x400
	add r11, sp, #0xc
	mov r5, #5
_0215413C:
	mov r0, r11
	add r1, r9, #0xa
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
	cmp r9, #0xc
	blt _0215413C
	add r0, r8, #0x94
	mov r2, #0
	mov r3, r2
	add r0, r0, #0x400
	mov r1, #0xc
	bl BossHelpers__SetPaletteAnimations
	add r0, sp, #0xc
	bl NNS_FndUnmountArchive
	mov r0, r8
	bl Boss6__Action_Init
	mov r0, r8
	add sp, sp, #0x74
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Spawns one of the two platforms the player can stand on, with its glow and shadow models.
NONMATCH_FUNC Boss6Platform *Boss6Platform__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    Task *task          = TaskCreate(StageTask_Main, Boss6Platform__Destructor, TASK_FLAG_NONE, 0, BOSS6_STAGE_PRIORITY, TASK_GROUP(2), Boss6Platform);
    Boss6Platform *work = TaskGetWork(task, Boss6Platform);

    MI_CpuClear16(work, sizeof(Boss6Platform));
    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

    work->gameWork.objWork.state = (StageTaskState)Boss6Platform__State_Active;
    work->gameWork.objWork.ppOut = (StageTaskOutFunc)Boss6Platform__Draw;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_ROTATION | DISPLAY_FLAG_SCREEN_RELATIVE;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->gameWork.objWork.scale.x    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.scale.y    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.scale.z    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.position.x = x;
    work->gameWork.objWork.position.y = y;
    work->gameWork.objWork.position.z = 0;
    work->basePosition.x              = x;
    work->basePosition.y              = y;
    work->basePosition.z              = 0;
    work->type                        = type;

    work->sndHandle = AllocSndHandle();
    Boss6Wobble__Init(&work->wobble, 0x4000, 0x4000, 0x2000, 0x112, 0x137, 0x49);

    work->gameWork.collisionObject.work.parent    = &work->gameWork.objWork;
    work->gameWork.collisionObject.work.diff_data = StageTask__DefaultDiffData;
    work->gameWork.collisionObject.work.attr      = OBJ_COL_ATTR_TOP_SOLID;
    work->gameWork.collisionObject.work.width     = 64;
    work->gameWork.collisionObject.work.height    = 24;
    work->gameWork.collisionObject.work.ofst_x    = -32;
    work->gameWork.collisionObject.work.ofst_y    = 0;

    ObjRect__SetAttackStat(&work->gameWork.colliders[0], 2, 64);
    ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 3, 64);
    ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -26, -26, -13, 26, 0, 13);
    work->gameWork.colliders[0].parent = &work->gameWork.objWork;
    work->gameWork.colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    ObjRect__SetAttackStat(&work->gameWork.colliders[1], 2, 64);
    ObjRect__SetDefenceStat(&work->gameWork.colliders[1], 3, 64);
    ObjRect__SetBox3D(&work->gameWork.colliders[1].rect, -26, 0, -13, 26, 26, 13);
    work->gameWork.colliders[1].parent = &work->gameWork.objWork;
    work->gameWork.colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    ObjRect__SetAttackStat(&work->gameWork.colliders[2], 2, 64);
    ObjRect__SetDefenceStat(&work->gameWork.colliders[2], 3, 64);
    ObjRect__SetBox3D(&work->gameWork.colliders[2].rect, -13, -26, -13, 0, 26, 13);
    work->gameWork.colliders[2].parent = &work->gameWork.objWork;
    work->gameWork.colliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    ObjRect__SetBox3D(&work->collider.rect, -26, 0, -26, 26, 13, 26);
    work->collider.parent = &work->gameWork.objWork;

    if (work->type == 0)
    {
        work->gameWork.objWork.position.x += 0x64000;
        work->angle = 0;
    }
    else
    {
        work->gameWork.objWork.position.x -= 0x64000;
        work->angle = 0x8000;
    }

    Boss6Stage__LoadAssets(&work->assets);

    ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniPlatform, Boss6Stage__emptyPath, 3, &gBossAssetFileList[0], NULL);
    work->gameWork.objWork.obj_3d              = NULL;
    work->aniPlatform.ani.work.scale.x         = BOSS6_STAGE_SCALE;
    work->aniPlatform.ani.work.scale.y         = BOSS6_STAGE_SCALE;
    work->aniPlatform.ani.work.scale.z         = BOSS6_STAGE_SCALE;
    work->aniPlatform.ani.work.matrixOpIDs[0]  = MATRIX_OP_FLUSH_VP_CAMERA3D;
    work->aniPlatform.ani.work.matrixOpIDs[1]  = MATRIX_OP_NONE;
    ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniGlow, Boss6Stage__emptyPath, 6, &gBossAssetFileList[0], NULL);
    work->gameWork.objWork.obj_3d         = NULL;
    work->aniGlow.ani.work.scale.x        = BOSS6_STAGE_SCALE;
    work->aniGlow.ani.work.scale.y        = BOSS6_STAGE_SCALE;
    work->aniGlow.ani.work.scale.z        = BOSS6_STAGE_SCALE;
    work->aniGlow.ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP_CAMERA3D;
    work->aniGlow.ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
    ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniShadow[0], Boss6Stage__emptyPath, 4, &gBossAssetFileList[0], NULL);
    work->gameWork.objWork.obj_3d = NULL;
    ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniShadow[1], Boss6Stage__emptyPath, 5, &gBossAssetFileList[0], NULL);
    work->gameWork.objWork.obj_3d = NULL;

    Boss6Platform__Action_Center(work);

    return work;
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
	ldr r0, =StageTask_Main
	ldr r1, =Boss6Platform__Destructor
	mov r2, #0
	mov r5, r3
	mov r3, r2
	str r4, [sp, #4]
	mov r4, #0xa40
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	mov r1, r4
	mov r2, #0xa40
	bl MIi_CpuClear16
	mov r1, r8
	mov r0, r4
	mov r2, r7
	mov r3, r6
	bl GameObject__InitFromObject
	ldr r1, =Boss6Platform__State_Active
	ldr r0, =Boss6Platform__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r0, [r4, #0x18]
	mov r1, #0x1000
	orr r0, r0, #0x10
	str r0, [r4, #0x18]
	ldr r2, [r4, #0x20]
	mov r0, #0
	orr r2, r2, #0x180
	str r2, [r4, #0x20]
	ldr r2, [r4, #0x1c]
	orr r2, r2, #0x8300
	str r2, [r4, #0x1c]
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	str r7, [r4, #0x44]
	str r6, [r4, #0x48]
	str r0, [r4, #0x4c]
	str r7, [r4, #0x430]
	str r6, [r4, #0x434]
	str r0, [r4, #0x438]
	str r5, [r4, #0x39c]
	bl AllocSndHandle
	str r0, [r4, #0xa3c]
	ldr r1, =0x00000112
	mov r0, #0x49
	str r1, [sp]
	add r1, r1, #0x25
	str r1, [sp, #4]
	str r0, [sp, #8]
	add r0, r4, #0x3a0
	mov r1, #0x4000
	mov r2, r1
	mov r3, #0x2000
	bl Boss6Wobble__Init
	str r4, [r4, #0x2d8]
	add r5, r4, #0x2d8
	ldr r1, =StageTask__DefaultDiffData
	mov r0, #1
	str r1, [r5, #0x24]
	strh r0, [r5, #0x22]
	mov r2, #0x40
	mov r0, #0x18
	strh r2, [r5, #0x30]
	strh r0, [r5, #0x32]
	sub r0, r0, #0x38
	strh r0, [r5, #0x18]
	mov r3, #0
	add r0, r4, #0x218
	mov r1, #2
	strh r3, [r5, #0x1a]
	bl ObjRect__SetAttackStat
	add r0, r4, #0x218
	mov r1, #3
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	mov r0, #0x1a
	mov r3, #0xd
	str r0, [sp]
	mov r0, #0
	sub r1, r3, #0x27
	stmib sp, {r0, r3}
	mov r2, r1
	add r0, r4, #0x218
	sub r3, r3, #0x1a
	bl ObjRect__SetBox3D
	str r4, [r4, #0x234]
	ldr r1, [r4, #0x230]
	add r0, r4, #0x258
	bic r1, r1, #4
	str r1, [r4, #0x230]
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	add r0, r4, #0x258
	mov r1, #3
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	mov r0, #0x1a
	str r0, [sp]
	str r0, [sp, #4]
	mov r0, #0xd
	mov r2, #0
	str r0, [sp, #8]
	sub r1, r0, #0x27
	add r0, r4, #0x258
	sub r3, r2, #0xd
	bl ObjRect__SetBox3D
	str r4, [r4, #0x274]
	ldr r1, [r4, #0x270]
	add r0, r4, #0x298
	bic r1, r1, #4
	str r1, [r4, #0x270]
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	add r0, r4, #0x298
	mov r1, #3
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	mov r0, #0
	str r0, [sp]
	mov r0, #0x1a
	mov r2, #0xd
	str r0, [sp, #4]
	sub r1, r2, #0x1a
	str r2, [sp, #8]
	add r0, r4, #0x298
	sub r2, r2, #0x27
	mov r3, r1
	bl ObjRect__SetBox3D
	str r4, [r4, #0x2b4]
	ldr r1, [r4, #0x2b0]
	mov r2, #0x1a
	bic r1, r1, #4
	str r1, [r4, #0x2b0]
	mov r0, #0xd
	str r2, [sp]
	sub r1, r0, #0x27
	stmib sp, {r0, r2}
	mov r3, r1
	add r0, r4, #0x3f0
	mov r2, #0
	bl ObjRect__SetBox3D
	str r4, [r4, #0x40c]
	ldr r0, [r4, #0x39c]
	ldr r1, [r4, #0x44]
	cmp r0, #0
	add r0, r4, #0x400
	bne _02154490
	add r1, r1, #0x64000
	str r1, [r4, #0x44]
	mov r1, #0
	b _0215449C
_02154490:
	sub r1, r1, #0x64000
	str r1, [r4, #0x44]
	mov r1, #0x8000
_0215449C:
	strh r1, [r0, #0x3c]
	add r0, r4, #0x364
	bl Boss6Stage__LoadAssets
	ldr r1, =gBossAssetFileList
	add r5, r4, #0x4c
	str r1, [sp]
	mov r6, #0
	ldr r2, =Boss6Stage__emptyPath
	mov r0, r4
	add r1, r5, #0x400
	mov r3, #3
	str r6, [sp, #4]
	bl ObjAction3dNNModelLoad
	mov r3, r6
	add r6, r4, #0x1c8
	ldr r0, =0x000034CC
	str r3, [r4, #0x12c]
	str r0, [r5, #0x418]
	str r0, [r5, #0x41c]
	str r0, [r5, #0x420]
	mov r0, #8
	strb r0, [r5, #0x40a]
	ldr r0, =gBossAssetFileList
	strb r3, [r5, #0x40b]
	str r0, [sp]
	str r3, [sp, #4]
	ldr r2, =Boss6Stage__emptyPath
	mov r0, r4
	add r1, r6, #0x400
	mov r3, #6
	bl ObjAction3dNNModelLoad
	mov r3, #0
	ldr r1, =0x000034CC
	str r3, [r4, #0x12c]
	str r1, [r6, #0x418]
	str r1, [r6, #0x41c]
	mov r0, #8
	str r1, [r6, #0x420]
	strb r0, [r6, #0x40a]
	add r0, r4, #0x344
	add r1, r0, #0x400
	ldr r2, =gBossAssetFileList
	strb r3, [r6, #0x40b]
	stmia sp, {r2, r3}
	ldr r2, =Boss6Stage__emptyPath
	mov r0, r4
	mov r3, #4
	bl ObjAction3dNNModelLoad
	mov r2, #0
	ldr r1, =gBossAssetFileList
	str r2, [r4, #0x12c]
	stmia sp, {r1, r2}
	ldr r2, =Boss6Stage__emptyPath
	mov r0, r4
	add r1, r4, #0x8c0
	mov r3, #5
	bl ObjAction3dNNModelLoad
	mov r0, #0
	str r0, [r4, #0x12c]
	mov r0, r4
	bl Boss6Platform__Action_Center
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Spawns the first kind of small enemy the boss releases.
NONMATCH_FUNC Boss6EnemyA *Boss6EnemyA__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    Task *task        = TaskCreate(StageTask_Main, GameObject__Destructor, TASK_FLAG_NONE, 0, BOSS6_STAGE_PRIORITY, TASK_GROUP(2), Boss6EnemyA);
    Boss6EnemyA *work = TaskGetWork(task, Boss6EnemyA);

    MI_CpuClear16(work, sizeof(Boss6EnemyA));
    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

    work->gameWork.objWork.state = (StageTaskState)Boss6EnemyA__State_Active;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_ROTATION | DISPLAY_FLAG_SCREEN_RELATIVE;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->gameWork.objWork.scale.x    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.scale.y    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.scale.z    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.position.x = x;
    work->gameWork.objWork.position.y = y;
    work->gameWork.objWork.position.z = 0;
    work->type                        = type;

    if (type == 0)
    {
        ObjRect__SetAttackStat(&work->gameWork.colliders[0], 2, 64);
        ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 1, 64);
        ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -16, -54, -54, 16, 0, 16);
    }
    else
    {
        ObjRect__SetAttackStat(&work->gameWork.colliders[0], 2, 64);
        ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 3, 64);
        ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -16, -26, -16, 16, 0, 16);
    }
    work->gameWork.colliders[0].parent   = &work->gameWork.objWork;
    work->gameWork.colliders[0].onDefend = Boss6Enemy__OnDefend;
    work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;

    Boss6Stage__LoadAssets(&work->assets);

    if (work->type == 0)
        ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniEnemy, Boss6Stage__emptyPath, 0, &gBossAssetFileList[1], NULL);
    else
        ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniEnemy, Boss6Stage__emptyPath, 8, &gBossAssetFileList[0], NULL);
    work->aniEnemy.ani.work.scale.x        = BOSS6_STAGE_SCALE;
    work->aniEnemy.ani.work.scale.y        = BOSS6_STAGE_SCALE;
    work->aniEnemy.ani.work.scale.z        = BOSS6_STAGE_SCALE;
    work->aniEnemy.ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_P_CAMERA3D;
    work->aniEnemy.ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;

    Boss6EnemyA__Action_Init(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0xc
	mov r4, #0x1500
	mov r8, r0
	str r4, [sp]
	mov r0, #2
	mov r7, r1
	mov r6, r2
	str r0, [sp, #4]
	ldr r4, =0x000004FC
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r2, #0
	mov r5, r3
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x000004FC
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	mov r1, r8
	mov r0, r4
	mov r2, r7
	mov r3, r6
	bl GameObject__InitFromObject
	ldr r0, =Boss6EnemyA__State_Active
	mov r1, #0x1000
	str r0, [r4, #0xf4]
	ldr r2, [r4, #0x18]
	mov r0, #0
	orr r2, r2, #0x10
	str r2, [r4, #0x18]
	ldr r2, [r4, #0x20]
	cmp r5, #0
	orr r2, r2, #0x180
	str r2, [r4, #0x20]
	ldr r2, [r4, #0x1c]
	orr r2, r2, #0x8300
	str r2, [r4, #0x1c]
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	str r7, [r4, #0x44]
	str r6, [r4, #0x48]
	str r0, [r4, #0x4c]
	str r5, [r4, #0x378]
	add r0, r4, #0x218
	mov r1, #2
	mov r2, #0x40
	mov r5, #0x10
	bne _021546D0
	bl ObjRect__SetAttackStat
	add r0, r4, #0x218
	mov r1, #1
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	mov r1, #0
	str r5, [sp]
	sub r2, r1, #0x36
	stmib sp, {r1, r5}
	mov r3, r2
	add r0, r4, #0x218
	sub r1, r1, #0x10
	bl ObjRect__SetBox3D
	b _02154704
_021546D0:
	bl ObjRect__SetAttackStat
	add r0, r4, #0x218
	mov r1, #3
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	mov r2, #0
	str r5, [sp]
	sub r1, r2, #0x10
	stmib sp, {r2, r5}
	mov r3, r1
	add r0, r4, #0x218
	sub r2, r2, #0x1a
	bl ObjRect__SetBox3D
_02154704:
	ldr r0, =Boss6Enemy__OnDefend
	str r4, [r4, #0x234]
	str r0, [r4, #0x23c]
	ldr r1, [r4, #0x230]
	add r0, r4, #0x364
	orr r1, r1, #4
	str r1, [r4, #0x230]
	bl Boss6Stage__LoadAssets
	ldr r0, [r4, #0x378]
	cmp r0, #0
	bne _02154754
	ldr r1, =gBossAssetFileList+0x00000008
	ldr r2, =Boss6Stage__emptyPath
	mov r0, r4
	str r1, [sp]
	mov r3, #0
	add r1, r4, #0x380
	str r3, [sp, #4]
	bl ObjAction3dNNModelLoad
	b _02154778
_02154754:
	ldr r1, =gBossAssetFileList
	ldr r2, =Boss6Stage__emptyPath
	mov r0, r4
	str r1, [sp]
	mov r5, #0
	add r1, r4, #0x380
	mov r3, #8
	str r5, [sp, #4]
	bl ObjAction3dNNModelLoad
_02154778:
	ldr r0, =0x000034CC
	mov r1, #7
	str r0, [r4, #0x398]
	str r0, [r4, #0x39c]
	str r0, [r4, #0x3a0]
	mov r0, r4
	strb r1, [r4, #0x38a]
	mov r1, #0
	strb r1, [r4, #0x38b]
	bl Boss6EnemyA__Action_Init
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Spawns the second kind of small enemy, which bobs in place and throws the player upwards when hit.
NONMATCH_FUNC Boss6EnemyB *Boss6EnemyB__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    Task *task        = TaskCreate(StageTask_Main, Boss6EnemyB__Destructor, TASK_FLAG_NONE, 0, BOSS6_ENEMY_B_PRIORITY, TASK_GROUP(2), Boss6EnemyB);
    Boss6EnemyB *work = TaskGetWork(task, Boss6EnemyB);

    MI_CpuClear16(work, sizeof(Boss6EnemyB));
    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

    work->gameWork.objWork.state = (StageTaskState)Boss6EnemyB__State_Active;
    work->gameWork.objWork.ppOut = (StageTaskOutFunc)Boss6EnemyB__Draw;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_ROTATION | DISPLAY_FLAG_SCREEN_RELATIVE;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->gameWork.objWork.scale.x    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.scale.y    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.scale.z    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.position.x = x;
    work->gameWork.objWork.position.y = y;
    work->gameWork.objWork.position.z = 0;
    work->type                        = type;

    Boss6Wobble__Init(&work->wobble, 0, 0x4000, 0, 0, 0, 0);
    work->wobble.angle[1] = 0x8000;

    ObjRect__SetAttackStat(&work->gameWork.colliders[0], 2, 64);
    ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 1, 64);
    ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -16, -26, -52, 16, 26, 16);
    work->gameWork.colliders[0].parent   = &work->gameWork.objWork;
    work->gameWork.colliders[0].onDefend = Boss6Enemy__OnDefend;
    work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;

    Boss6Stage__LoadAssets(&work->assets);

    ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniEnemy, Boss6Stage__emptyPath, 1, &gBossAssetFileList[1], NULL);
    work->gameWork.objWork.obj_3d          = NULL;
    work->aniEnemy.ani.work.scale.x        = BOSS6_STAGE_SCALE;
    work->aniEnemy.ani.work.scale.y        = BOSS6_STAGE_SCALE;
    work->aniEnemy.ani.work.scale.z        = BOSS6_STAGE_SCALE;
    work->aniEnemy.ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_VP_CAMERA3D;
    work->aniEnemy.ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;
    ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniShadow[0], Boss6Stage__emptyPath, 2, &gBossAssetFileList[1], NULL);
    work->gameWork.objWork.obj_3d = NULL;
    ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniShadow[1], Boss6Stage__emptyPath, 3, &gBossAssetFileList[1], NULL);
    work->gameWork.objWork.obj_3d = NULL;

    Boss6EnemyB__Action_Enter(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0xc
	ldr r4, =0x00001501
	mov r8, r0
	mov r7, r1
	mov r6, r2
	str r4, [sp]
	mov r0, #2
	ldr r4, =0x0000086C
	str r0, [sp, #4]
	ldr r0, =StageTask_Main
	ldr r1, =Boss6EnemyB__Destructor
	mov r2, #0
	mov r5, r3
	mov r3, r2
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	mov r1, r4
	ldr r2, =0x0000086C
	bl MIi_CpuClear16
	mov r1, r8
	mov r0, r4
	mov r2, r7
	mov r3, r6
	bl GameObject__InitFromObject
	ldr r1, =Boss6EnemyB__State_Active
	ldr r0, =Boss6EnemyB__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r0, [r4, #0x18]
	mov r2, #0x1000
	orr r0, r0, #0x10
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	mov r1, #0
	orr r0, r0, #0x180
	str r0, [r4, #0x20]
	ldr r3, [r4, #0x1c]
	add r0, r4, #0x39c
	orr r3, r3, #0x8300
	str r3, [r4, #0x1c]
	str r2, [r4, #0x38]
	str r2, [r4, #0x3c]
	str r2, [r4, #0x40]
	str r7, [r4, #0x44]
	str r6, [r4, #0x48]
	str r1, [r4, #0x4c]
	str r5, [r4, #0x394]
	str r1, [sp]
	str r1, [sp, #4]
	str r1, [sp, #8]
	mov r2, #0x4000
	mov r3, r1
	bl Boss6Wobble__Init
	mov r1, #0x8000
	add r0, r4, #0x300
	strh r1, [r0, #0xe6]
	add r0, r4, #0x218
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	add r0, r4, #0x218
	mov r1, #1
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	mov r0, #0x10
	str r0, [sp]
	mov r3, #0x1a
	str r3, [sp, #4]
	str r0, [sp, #8]
	add r0, r4, #0x218
	sub r1, r3, #0x2a
	sub r2, r3, #0x34
	sub r3, r3, #0x4e
	bl ObjRect__SetBox3D
	ldr r0, =Boss6Enemy__OnDefend
	str r4, [r4, #0x234]
	str r0, [r4, #0x23c]
	ldr r1, [r4, #0x230]
	add r0, r4, #0x364
	orr r1, r1, #4
	str r1, [r4, #0x230]
	bl Boss6Stage__LoadAssets
	ldr r1, =gBossAssetFileList+0x00000008
	ldr r2, =Boss6Stage__emptyPath
	str r1, [sp]
	mov r5, #0
	mov r0, r4
	add r1, r4, #0x3f8
	mov r3, #1
	str r5, [sp, #4]
	bl ObjAction3dNNModelLoad
	add r1, r4, #0x174
	ldr r0, =0x000034CC
	str r5, [r4, #0x12c]
	str r0, [r4, #0x410]
	str r0, [r4, #0x414]
	str r0, [r4, #0x418]
	mov r0, #8
	strb r0, [r4, #0x402]
	ldr r0, =gBossAssetFileList+0x00000008
	strb r5, [r4, #0x403]
	str r0, [sp]
	ldr r2, =Boss6Stage__emptyPath
	mov r0, r4
	add r1, r1, #0x400
	mov r3, #2
	str r5, [sp, #4]
	bl ObjAction3dNNModelLoad
	mov r2, r5
	ldr r1, =gBossAssetFileList+0x00000008
	str r2, [r4, #0x12c]
	stmia sp, {r1, r2}
	ldr r2, =Boss6Stage__emptyPath
	mov r0, r4
	add r1, r4, #0x6f0
	mov r3, #3
	bl ObjAction3dNNModelLoad
	mov r0, r5
	str r0, [r4, #0x12c]
	mov r0, r4
	bl Boss6EnemyB__Action_Enter
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Spawns one of the shots the boss fires.
NONMATCH_FUNC Boss6Missile *Boss6Missile__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    Task *task         = TaskCreate(StageTask_Main, GameObject__Destructor, TASK_FLAG_NONE, 0, BOSS6_STAGE_PRIORITY, TASK_GROUP(2), Boss6Missile);
    Boss6Missile *work = TaskGetWork(task, Boss6Missile);

    MI_CpuClear16(work, sizeof(Boss6Missile));
    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

    work->gameWork.objWork.state     = (StageTaskState)Boss6Missile__State_Active;
    work->gameWork.objWork.ppCollide = (StageTaskCollideFunc)Boss6Missile__Collide;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_ROTATION | DISPLAY_FLAG_SCREEN_RELATIVE;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->gameWork.objWork.scale.x    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.scale.y    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.scale.z    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.position.x = x;
    work->gameWork.objWork.position.y = y;
    work->gameWork.objWork.position.z = 0;

    for (s32 i = 0; i < GAMEOBJECT_COLLIDER_COUNT; i++)
    {
        OBS_RECT_WORK *collider = &work->gameWork.colliders[i];
        ObjRect__SetAttackStat(collider, 2, 64);
        ObjRect__SetDefenceStat(collider, 3, 64);
        ObjRect__SetBox3D(&collider->rect, -5, -5, -6, 5, 5, 6);
        collider->parent = &work->gameWork.objWork;
        collider->onAttack = Boss6Missile__OnHit;
        collider->flag |= OBS_RECT_WORK_FLAG_ENABLED;
    }

    Boss6Stage__LoadAssets(&work->assets);

    ObjAction3dNNModelLoad(&work->gameWork.objWork, &work->aniMissile, Boss6Stage__emptyPath, 7, &gBossAssetFileList[0], NULL);
    work->aniMissile.ani.work.scale.x        = BOSS6_MISSILE_SCALE;
    work->aniMissile.ani.work.scale.y        = BOSS6_MISSILE_SCALE;
    work->aniMissile.ani.work.scale.z        = BOSS6_MISSILE_SCALE;
    work->aniMissile.ani.work.matrixOpIDs[0] = MATRIX_OP_FLUSH_P_CAMERA3D;
    work->aniMissile.ani.work.matrixOpIDs[1] = MATRIX_OP_NONE;

    Boss6Missile__Action_Fly(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0xc
	mov r3, #0x1500
	mov r7, r0
	mov r5, r1
	mov r4, r2
	str r3, [sp]
	mov r0, #2
	mov r2, #0
	str r0, [sp, #4]
	ldr r6, =0x00000524
	ldr r0, =StageTask_Main
	ldr r1, =GameObject__Destructor
	mov r3, r2
	str r6, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r8, r0
	mov r0, #0
	mov r1, r8
	mov r2, r6
	bl MIi_CpuClear16
	mov r1, r7
	mov r0, r8
	mov r2, r5
	mov r3, r4
	bl GameObject__InitFromObject
	ldr r1, =Boss6Missile__State_Active
	ldr r0, =Boss6Missile__Collide
	str r1, [r8, #0xf4]
	str r0, [r8, #0x108]
	ldr r1, [r8, #0x18]
	mov r0, #0x1000
	orr r1, r1, #0x10
	str r1, [r8, #0x18]
	ldr r1, [r8, #0x20]
	mov r9, #0
	orr r1, r1, #0x180
	str r1, [r8, #0x20]
	ldr r1, [r8, #0x1c]
	ldr r11, =Boss6Missile__OnHit
	orr r1, r1, #0x8300
	str r1, [r8, #0x1c]
	str r0, [r8, #0x38]
	str r0, [r8, #0x3c]
	str r0, [r8, #0x40]
	str r5, [r8, #0x44]
	str r4, [r8, #0x48]
	mvn r5, #4
	add r10, r8, #0x218
	str r9, [r8, #0x4c]
	sub r4, r5, #1
	mov r7, #5
	mov r6, #6
_02154AD0:
	mov r0, r10
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	mov r0, r10
	mov r1, #3
	mov r2, #0x40
	bl ObjRect__SetDefenceStat
	str r7, [sp]
	str r7, [sp, #4]
	str r6, [sp, #8]
	mov r0, r10
	mov r1, r5
	mov r2, r5
	mov r3, r4
	bl ObjRect__SetBox3D
	str r8, [r10, #0x1c]
	str r11, [r10, #0x20]
	ldr r0, [r10, #0x18]
	add r9, r9, #1
	orr r0, r0, #4
	str r0, [r10, #0x18]
	cmp r9, #3
	add r10, r10, #0x40
	blt _02154AD0
	add r0, r8, #0x364
	bl Boss6Stage__LoadAssets
	ldr r1, =gBossAssetFileList
	ldr r2, =Boss6Stage__emptyPath
	str r1, [sp]
	mov r4, #0
	mov r0, r8
	add r1, r8, #0x3a8
	mov r3, #7
	str r4, [sp, #4]
	bl ObjAction3dNNModelLoad
	ldr r0, =0x00001A66
	mov r1, #7
	str r0, [r8, #0x3c0]
	str r0, [r8, #0x3c4]
	str r0, [r8, #0x3c8]
	strb r1, [r8, #0x3b2]
	mov r1, r4
	mov r0, r8
	strb r1, [r8, #0x3b3]
	bl Boss6Missile__Action_Fly
	mov r0, r8
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Spawns a ring of the trail the player collects during the fight.
NONMATCH_FUNC Boss6Ring *Boss6Ring__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type)
{
#ifdef NON_MATCHING
    Task *task      = TaskCreate(StageTask_Main, GameObject__Destructor, TASK_FLAG_NONE, 0, BOSS6_STAGE_PRIORITY, TASK_GROUP(2), Boss6Ring);
    Boss6Ring *work = TaskGetWork(task, Boss6Ring);

    MI_CpuClear16(work, sizeof(Boss6Ring));
    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);

    work->gameWork.objWork.state = (StageTaskState)Boss6Ring__State_Active;
    work->gameWork.objWork.ppOut = (StageTaskOutFunc)Boss6Ring__Draw;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_ROTATION | DISPLAY_FLAG_SCREEN_RELATIVE;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->gameWork.objWork.scale.x    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.scale.y    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.scale.z    = FLOAT_TO_FX32(1.0);
    work->gameWork.objWork.position.x = x;
    work->gameWork.objWork.position.y = y;
    work->gameWork.objWork.position.z = 0;

    ObjRect__SetAttackStat(&work->gameWork.colliders[0], 0, 0);
    ObjRect__SetDefenceStat(&work->gameWork.colliders[0], 0, 0);
    ObjRect__SetBox3D(&work->gameWork.colliders[0].rect, -12, -18, -4, 12, 0, 0);
    work->gameWork.colliders[0].parent   = &work->gameWork.objWork;
    work->gameWork.colliders[0].onDefend = Boss6Ring__OnDefend;
    work->gameWork.colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;

    work->ringAnimator = &gRingManagerWork->aniRing3D;
    work->aniRing      = gRingManagerWork->aniRingSparkle3D;
    AnimatorSprite__SetAnimation(&work->aniRing.animatorSprite, work->aniRing.animatorSprite.animID);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r3, #0x1500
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
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x00000474
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	mov r1, r7
	mov r0, r4
	mov r2, r6
	mov r3, r5
	bl GameObject__InitFromObject
	ldr r1, =Boss6Ring__State_Active
	ldr r0, =Boss6Ring__Draw
	str r1, [r4, #0xf4]
	str r0, [r4, #0xfc]
	ldr r0, [r4, #0x18]
	mov r2, #0x1000
	orr r0, r0, #0x10
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	mov r1, #0
	orr r0, r0, #0x180
	str r0, [r4, #0x20]
	ldr r3, [r4, #0x1c]
	add r0, r4, #0x218
	orr r3, r3, #0x8300
	str r3, [r4, #0x1c]
	str r2, [r4, #0x38]
	str r2, [r4, #0x3c]
	str r2, [r4, #0x40]
	str r6, [r4, #0x44]
	str r5, [r4, #0x48]
	mov r2, r1
	str r1, [r4, #0x4c]
	bl ObjRect__SetAttackStat
	mov r1, #0
	add r0, r4, #0x218
	mov r2, r1
	bl ObjRect__SetDefenceStat
	mov r3, #0
	mov r0, #0xc
	str r0, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	add r0, r4, #0x218
	sub r1, r3, #0xc
	sub r2, r3, #0x12
	sub r3, r3, #4
	bl ObjRect__SetBox3D
	ldr r0, =Boss6Ring__OnDefend
	str r4, [r4, #0x234]
	str r0, [r4, #0x23c]
	ldr r0, [r4, #0x230]
	add r6, r4, #0x370
	orr r0, r0, #4
	str r0, [r4, #0x230]
	ldr r0, =gRingManagerWork
	mov r5, #0x10
	ldr r1, [r0, #0]
	add r1, r1, #0x15c
	str r1, [r4, #0x36c]
	ldr r0, [r0, #0]
	add ip, r0, #0x260
_02154CF4:
	ldmia ip!, {r0, r1, r2, r3}
	stmia r6!, {r0, r1, r2, r3}
	subs r5, r5, #1
	bne _02154CF4
	ldr r1, [ip]
	add r0, r4, #0x400
	str r1, [r6]
	ldrh r1, [r0, #0xc]
	bl AnimatorSprite__SetAnimation
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// How fast the background is rushing past right now.
NONMATCH_FUNC fx32 Boss6Stage__GetScrollSpeed(void)
{
#ifdef NON_MATCHING
    Boss6Stage *work = TaskGetWork(Boss6Stage__Singleton, Boss6Stage);

    return work->chunkList.velocity.z;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r0, =Boss6Stage__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r0, [r0, #0x3a4]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Takes the place of the player's draw call: draws the player as usual and then their shadow.
NONMATCH_FUNC void Boss6Stage__PlayerDraw(void)
{
#ifdef NON_MATCHING
    Player *player   = TaskGetWorkCurrent(Player);
    Boss6Stage *work = TaskGetWork(Boss6Stage__Singleton, Boss6Stage);

    if ((player->objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW) == 0)
    {
        work->originalPlayerDraw();
        Boss6Stage__DrawPlayer(player, work);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	bl GetCurrentTaskWork_
	ldr r1, =Boss6Stage__Singleton
	mov r5, r0
	ldr r0, [r1, #0]
	bl GetTaskWork_
	ldr r1, [r5, #0x20]
	mov r4, r0
	tst r1, #0x20
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0xd50]
	blx r0
	mov r0, r5
	mov r1, r4
	bl Boss6Stage__DrawPlayer
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Draws the player's shadow, reaching down to the ground or to the first thing below them.
NONMATCH_FUNC void Boss6Stage__DrawPlayer(Player *player, Boss6Stage *stage)
{
#ifdef NON_MATCHING
    Boss6Stage *work = TaskGetWork(Boss6Stage__Singleton, Boss6Stage);
    fx32 height      = -work->groundHeight - player->objWork.position.y;
    if (height < 0)
        height = 0;

    fx32 distance = Boss6Stage__GetShadowDistance(player, &stage->boss->gameWork.colliders[1]);
    if (distance > 0 && distance < height)
        height = distance;
    distance = Boss6Stage__GetShadowDistance(player, &stage->platforms[0]->collider);
    if (distance > 0 && distance < height)
        height = distance;
    distance = Boss6Stage__GetShadowDistance(player, &stage->platforms[1]->collider);
    if (distance > 0 && distance < height)
        height = distance;

    NNS_G3dGlbPolygonAttr(GX_LIGHTID_0, GX_POLYGONMODE_SHADOW, GX_CULL_NONE, 0, 12, GX_POLYGON_ATTR_MISC_NONE);
    stage->aniSky[0].ani.work.translation   = player->objWork.position;
    stage->aniSky[0].ani.work.translation.y = -stage->aniSky[0].ani.work.translation.y;
    stage->aniSky[0].ani.work.translation.y -= FX32_FROM_WHOLE(player->objWork.hitboxRect.bottom);
    stage->aniSky[0].ani.work.scale.y = height;
    AnimatorMDL__Draw(&stage->aniSky[0].ani);
    NNSi_G3dModifyPolygonAttrMask(stage->aniSky[1].ani.renderObj.resMdl, 0, 0x1F0000);
    AnimatorMDL__Draw(&stage->aniSky[1].ani);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	ldr r2, =Boss6Stage__Singleton
	mov r6, r0
	ldr r0, [r2, #0]
	mov r5, r1
	bl GetTaskWork_
	ldr r1, [r0, #0x38c]
	ldr r0, [r6, #0x48]
	rsb r1, r1, #0
	subs r4, r1, r0
	ldr r1, [r5, #0x370]
	mov r0, r6
	add r1, r1, #0x258
	movmi r4, #0
	bl Boss6Stage__GetShadowDistance
	cmp r0, #0
	ble _02154DF0
	cmp r0, r4
	movlt r4, r0
_02154DF0:
	ldr r1, [r5, #0x374]
	mov r0, r6
	add r1, r1, #0x3f0
	bl Boss6Stage__GetShadowDistance
	cmp r0, #0
	ble _02154E10
	cmp r0, r4
	movlt r4, r0
_02154E10:
	ldr r1, [r5, #0x378]
	mov r0, r6
	add r1, r1, #0x3f0
	bl Boss6Stage__GetShadowDistance
	cmp r0, #0
	ble _02154E30
	cmp r0, r4
	movlt r4, r0
_02154E30:
	mov r2, #0xc
	mov r0, #0
	str r2, [sp]
	mov r1, #3
	mov r2, r1
	mov r3, r0
	str r0, [sp, #4]
	bl NNS_G3dGlbPolygonAttr
	add r0, r5, #0x258
	add ip, r0, #0x800
	add r0, r6, #0x44
	add r3, ip, #0x48
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [ip, #0x4c]
	mov r0, ip
	rsb r2, r1, #0
	str r2, [ip, #0x4c]
	ldrsh r1, [r6, #0xf2]
	sub r1, r2, r1, lsl #12
	str r1, [ip, #0x4c]
	str r4, [ip, #0x1c]
	bl AnimatorMDL__Draw
	add r4, r5, #0x3d4
	ldr r0, [r4, #0x894]
	mov r1, #0
	mov r2, #0x1f0000
	bl NNSi_G3dModifyPolygonAttrMask
	add r0, r4, #0x800
	bl AnimatorMDL__Draw
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Height of the player above a hit box that is right under them, or -1 if it isn't under them.
NONMATCH_FUNC fx32 Boss6Stage__GetShadowDistance(Player *player, OBS_RECT_WORK *collider)
{
#ifdef NON_MATCHING
    StageTask *parent = collider->parent;
    s32 left          = parent->position.x + FX32_FROM_WHOLE(collider->rect.pos.x + collider->rect.left);
    s32 width         = player->objWork.hitboxRect.right - player->objWork.hitboxRect.left;
    fx32 right        = parent->position.x + FX32_FROM_WHOLE(collider->rect.pos.x + collider->rect.right);

    if (left - FX32_FROM_WHOLE(width) > player->objWork.position.x || player->objWork.position.x > right + FX32_FROM_WHOLE(width))
        return -1;

    fx32 back  = parent->position.z + FX32_FROM_WHOLE(collider->rect.pos.z + collider->rect.back) - FX32_FROM_WHOLE(width);
    fx32 front = parent->position.z + FX32_FROM_WHOLE(collider->rect.pos.z + collider->rect.front) + FX32_FROM_WHOLE(width);
    if (back > player->objWork.position.z || player->objWork.position.z > front)
        return -1;

    fx32 middle = FX32_FROM_WHOLE(collider->rect.pos.y + collider->rect.bottom) + (parent->position.y << 1) + FX32_FROM_WHOLE(collider->rect.pos.y + collider->rect.top);

    if (player->objWork.position.y >= (middle >> 1))
        return -1;

    return (middle >> 1) - player->objWork.position.y;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	ldr r2, [r1, #0x1c]
	ldrsh r3, [r1, #0]
	ldr lr, [r1, #0xc]
	ldrsh r5, [r1, #6]
	ldrsh r7, [r0, #0xf0]
	ldrsh r6, [r0, #0xec]
	add r4, lr, r3
	ldr ip, [r2, #0x44]
	add r5, lr, r5
	add r4, ip, r4, lsl #12
	sub r3, r7, r6
	add ip, ip, r5, lsl #12
	ldr r5, [r0, #0x44]
	sub r4, r4, r3, lsl #12
	cmp r4, r5
	add r4, ip, r3, lsl #12
	cmple r5, r4
	mvngt r0, #0
	ldmgtia sp!, {r3, r4, r5, r6, r7, pc}
	ldrsh ip, [r1, #4]
	ldr r5, [r1, #0x14]
	ldrsh lr, [r1, #0xa]
	ldr r4, [r2, #0x4c]
	add ip, r5, ip
	add ip, r4, ip, lsl #12
	add lr, r5, lr
	add r4, r4, lr, lsl #12
	sub ip, ip, r3, lsl #12
	ldr lr, [r0, #0x4c]
	add r3, r4, r3, lsl #12
	cmp ip, lr
	cmple lr, r3
	mvngt r0, #0
	ldmgtia sp!, {r3, r4, r5, r6, r7, pc}
	ldrsh r3, [r1, #8]
	ldr lr, [r1, #0x10]
	ldrsh r1, [r1, #2]
	add r3, lr, r3
	ldr ip, [r2, #0x48]
	mov r2, r3, lsl #0xc
	add r2, r2, ip, lsl #1
	add r1, lr, r1
	add r1, r2, r1, lsl #12
	ldr r0, [r0, #0x48]
	mov r2, r1, asr #1
	cmp r0, r1, asr #1
	mvnge r0, #0
	sublt r0, r2, r0
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Fetches the animations every object of the stage shares.
NONMATCH_FUNC void Boss6Stage__LoadAssets(Boss6Assets *assets)
{
#ifdef NON_MATCHING
    NNSFndArchive arc;

    NNS_FndMountArchive(&arc, Boss6Stage__archiveName, gGameArchiveStage);
    assets->jointAnim    = NNS_FndGetArchiveFileByIndex(&arc, BOSS6_FILE_JOINT_ANIM);
    assets->materialAnim = NNS_FndGetArchiveFileByIndex(&arc, BOSS6_FILE_MATERIAL_ANIM);
    assets->textureAnim  = NNS_FndGetArchiveFileByIndex(&arc, BOSS6_FILE_TEXTURE_ANIM);
    NNS_FndUnmountArchive(&arc);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #0x68
	ldr r1, =gGameArchiveStage
	mov r4, r0
	ldr r2, [r1, #0]
	ldr r1, =Boss6Stage__archiveName
	add r0, sp, #0
	bl NNS_FndMountArchive
	add r0, sp, #0
	mov r1, #7
	bl NNS_FndGetArchiveFileByIndex
	str r0, [r4]
	add r0, sp, #0
	mov r1, #8
	bl NNS_FndGetArchiveFileByIndex
	str r0, [r4, #4]
	add r0, sp, #0
	mov r1, #9
	bl NNS_FndGetArchiveFileByIndex
	str r0, [r4, #8]
	add r0, sp, #0
	bl NNS_FndUnmountArchive
	add sp, sp, #0x68
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts a swaying motion with the given size and speed on each axis, at a random point of its cycle.
NONMATCH_FUNC void Boss6Wobble__Init(Boss6Wobble *wobble, fx32 amplitudeX, fx32 amplitudeY, fx32 amplitudeZ, u16 speedX, u16 speedY, u16 speedZ)
{
#ifdef NON_MATCHING
    MI_CpuClear16(wobble, sizeof(Boss6Wobble));
    wobble->scale = FLOAT_TO_FX32(1.0);

    if (amplitudeX < 0)
        amplitudeX = -amplitudeX;
    if (amplitudeY < 0)
        amplitudeY = -amplitudeY;
    wobble->amplitude.x = amplitudeX;
    wobble->amplitude.y = amplitudeY;
    if (amplitudeZ < 0)
        amplitudeZ = -amplitudeZ;
    wobble->amplitude.z = amplitudeZ;

    wobble->speed[0]        = speedX;
    wobble->angleSpeed[0]   = speedX;
    wobble->acceleration[0] = speedX;
    wobble->speed[1]        = speedY;
    wobble->angleSpeed[1]   = speedY;
    wobble->acceleration[1] = speedY;
    wobble->speed[2]        = speedZ;
    wobble->angleSpeed[2]   = speedZ;
    wobble->acceleration[2] = speedZ;

    wobble->angle[0] = mtMathRand();
    wobble->angle[1] = mtMathRand();
    wobble->angle[2] = mtMathRand();

    Boss6Wobble__Process(wobble);
    Boss6Wobble__Process(wobble);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r4, r0
	mov r7, r1
	mov r6, r2
	mov r1, r4
	mov r0, #0
	mov r2, #0x50
	mov r5, r3
	bl MIi_CpuClear16
	mov r0, #0x1000
	str r0, [r4, #0x44]
	cmp r7, #0
	rsblt r7, r7, #0
	cmp r6, #0
	rsblt r6, r6, #0
	str r7, [r4, #0x24]
	cmp r5, #0
	ldrh r0, [sp, #0x18]
	str r6, [r4, #0x28]
	rsblt r5, r5, #0
	str r5, [r4, #0x2c]
	strh r0, [r4, #0x30]
	strh r0, [r4, #0x36]
	strh r0, [r4, #0x3c]
	ldrh r1, [sp, #0x1c]
	ldrh r0, [sp, #0x20]
	ldr r3, =_mt_math_rand
	strh r1, [r4, #0x32]
	strh r1, [r4, #0x38]
	strh r1, [r4, #0x3e]
	strh r0, [r4, #0x34]
	strh r0, [r4, #0x3a]
	strh r0, [r4, #0x40]
	ldr ip, [r3]
	ldr r1, =0x00196225
	ldr r2, =0x3C6EF35F
	mov r0, r4
	mla lr, ip, r1, r2
	str lr, [r3]
	mov ip, lr, lsr #0x10
	strh ip, [r4, #0x48]
	ldr ip, [r3]
	mla lr, ip, r1, r2
	str lr, [r3]
	mov ip, lr, lsr #0x10
	strh ip, [r4, #0x4a]
	ldr ip, [r3]
	mla r1, ip, r1, r2
	str r1, [r3]
	mov r1, r1, lsr #0x10
	strh r1, [r4, #0x4c]
	bl Boss6Wobble__Process
	mov r0, r4
	bl Boss6Wobble__Process
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Advances the swaying motion by one frame; each axis takes a new speed once it completes a cycle.
NONMATCH_FUNC void Boss6Wobble__Process(Boss6Wobble *wobble)
{
#ifdef NON_MATCHING
    wobble->prevPosition = wobble->position;

    for (s32 i = 0; i < 3; i++)
    {
        u16 angle = wobble->angle[i];

        wobble->angleSpeed[i] = (wobble->angleSpeed[i] + wobble->acceleration[i]) >> 1;
        wobble->angle[i] += wobble->angleSpeed[i];
        if (angle < wobble->angle[i])
            wobble->acceleration[i] = Boss6Wobble__GetRandomAcceleration(wobble->speed[i]);
    }

    wobble->position.x = FX_Mul(wobble->scale, FX_Mul(wobble->amplitude.x, SinFX(wobble->angle[0])));
    wobble->position.y = FX_Mul(wobble->scale, FX_Mul(wobble->amplitude.y, SinFX(wobble->angle[1])));
    wobble->position.z = FX_Mul(wobble->scale, FX_Mul(wobble->amplitude.z, SinFX(wobble->angle[2])));
    VEC_Subtract(&wobble->position, &wobble->prevPosition, &wobble->velocity);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r0
	add r3, r5, #0xc
	ldmia r5, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r4, #0
_021550E4:
	add r3, r5, r4, lsl #1
	ldrh r1, [r3, #0x36]
	ldrh r0, [r3, #0x3c]
	ldrh r2, [r3, #0x48]
	add r0, r1, r0
	mov r0, r0, asr #1
	strh r0, [r3, #0x36]
	ldrh r1, [r3, #0x48]
	ldrh r0, [r3, #0x36]
	add r0, r1, r0
	strh r0, [r3, #0x48]
	ldrh r0, [r3, #0x48]
	cmp r2, r0
	bhs _0215512C
	ldrh r0, [r3, #0x30]
	bl Boss6Wobble__GetRandomAcceleration
	add r1, r5, r4, lsl #1
	strh r0, [r1, #0x3c]
_0215512C:
	add r4, r4, #1
	cmp r4, #3
	blt _021550E4
	ldrh r0, [r5, #0x48]
	ldr ip, =FX_SinCosTable_
	ldr r2, [r5, #0x24]
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r1, [ip, r0]
	ldr r4, [r5, #0x44]
	mov r0, r5
	smull r3, r1, r2, r1
	adds r2, r3, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	smull r2, r1, r4, r2
	adds r2, r2, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	str r2, [r5]
	ldrh r1, [r5, #0x4a]
	ldr lr, [r5, #0x28]
	ldr r3, [r5, #0x44]
	mov r1, r1, asr #4
	mov r1, r1, lsl #2
	ldrsh r4, [ip, r1]
	add r1, r5, #0xc
	add r2, r5, #0x18
	smull r6, r4, lr, r4
	adds r6, r6, #0x800
	adc r4, r4, #0
	mov r6, r6, lsr #0xc
	orr r6, r6, r4, lsl #20
	smull r6, r4, r3, r6
	adds r6, r6, #0x800
	adc r3, r4, #0
	mov r4, r6, lsr #0xc
	orr r4, r4, r3, lsl #20
	str r4, [r5, #4]
	ldrh r4, [r5, #0x4c]
	ldr lr, [r5, #0x2c]
	ldr r3, [r5, #0x44]
	mov r4, r4, asr #4
	mov r4, r4, lsl #2
	ldrsh r4, [ip, r4]
	smull ip, r4, lr, r4
	adds ip, ip, #0x800
	adc r4, r4, #0
	mov ip, ip, lsr #0xc
	orr ip, ip, r4, lsl #20
	smull ip, r4, r3, ip
	adds ip, ip, #0x800
	adc r3, r4, #0
	mov r4, ip, lsr #0xc
	orr r4, r4, r3, lsl #20
	str r4, [r5, #8]
	bl VEC_Subtract
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// A speed somewhat below or above the given one, picked at random.
NONMATCH_FUNC u16 Boss6Wobble__GetRandomAcceleration(u16 speed)
{
#ifdef NON_MATCHING
    return (u32)(speed * ((mtMathRand() & 0x7FF) + 0xC00) << 4) >> 16;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr ip, =_mt_math_rand
	ldr r1, =0x00196225
	ldr lr, [ip]
	ldr r2, =0x3C6EF35F
	ldr r3, =0x000007FF
	mla r2, lr, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	and r1, r3, r1, lsr #16
	add r1, r1, #0xc00
	mul r0, r1, r0
	mov r0, r0, lsl #4
	str r2, [ip]
	mov r0, r0, lsr #0x10
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// The player hit a small enemy: they spring up and the enemy blows up.
NONMATCH_FUNC void Boss6Enemy__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Player *player    = (Player *)rect1->parent;
    StageTask *parent = rect2->parent;

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
        return;

    ((GameObjectTask *)parent)->colliders[0].flag |= OBS_RECT_WORK_FLAG_NO_HIT_CHECKS;

    Player__Action_Spring(player, 0, BOSS6_SPRING_VELOCITY);
    parent->flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
    BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, parent->position.x, BOSS6_SPRING_BOMB_Y - parent->position.y, parent->position.z);
    PlaySfxEx(NULL, -1, -1, -1, 0, BOSS6_SFX_BOUNCE);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	ldr r0, [r0, #0x1c]
	ldr r4, [r1, #0x1c]
	ldrh r1, [r0, #0]
	cmp r1, #1
	addne sp, sp, #8
	ldmneia sp!, {r4, pc}
	ldr r2, [r4, #0x230]
	mov r1, #0
	orr r2, r2, #0x800
	str r2, [r4, #0x230]
	sub r2, r1, #0xe000
	bl Player__Action_Spring
	ldr r1, [r4, #0x18]
	mov r0, #0
	orr r1, r1, #8
	str r1, [r4, #0x18]
	ldr r2, [r4, #0x48]
	ldr r1, [r4, #0x44]
	ldr r3, [r4, #0x4c]
	rsb r2, r2, #0x20000
	bl BossFX__CreateBomb
	mov ip, #0x99
	sub r1, ip, #0x9a
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, ip}
	bl PlaySfxEx
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// The platform the player is standing on, if any.
NONMATCH_FUNC Boss6Platform *Boss6Stage__FindStoodPlatform(Boss6Stage *work)
{
#ifdef NON_MATCHING
    StageTask *stood = gPlayer->objWork.rideObj;

    for (s32 i = 0; i < BOSS6_PLATFORM_COUNT; i++)
    {
        if (stood == (StageTask *)work->platforms[i])
            return work->platforms[i];
    }

    return NULL;
#else
    // clang-format off
	ldr r1, =gPlayer
	mov r2, #0
	ldr r1, [r1, #0]
	ldr r3, [r1, #0x114]
_02155300:
	add r1, r0, r2, lsl #2
	ldr r1, [r1, #0x374]
	cmp r3, r1
	moveq r0, r1
	bxeq lr
	add r2, r2, #1
	cmp r2, #2
	blt _02155300
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Which way the boss's cannon points.
NONMATCH_FUNC void Boss6__GetMuzzleDirection(Boss6 *work, VecFx32 *direction)
{
#ifdef NON_MATCHING
    direction->x = -work->mtxBodyMuzzle.m[1][0];
    direction->y = -work->mtxBodyMuzzle.m[1][1];
    direction->z = -work->mtxBodyMuzzle.m[1][2];
#else
    // clang-format off
	ldr r2, [r0, #0x470]
	rsb r2, r2, #0
	str r2, [r1]
	ldr r2, [r0, #0x474]
	rsb r2, r2, #0
	str r2, [r1, #4]
	ldr r0, [r0, #0x478]
	rsb r0, r0, #0
	str r0, [r1, #8]
	bx lr
// clang-format on
#endif
}

// A point at the given distance in front of the boss's cannon.
NONMATCH_FUNC void Boss6__GetMuzzlePosition(Boss6 *work, fx32 distance, VecFx32 *position)
{
#ifdef NON_MATCHING
    VecFx32 direction;

    Boss6__GetMuzzleDirection(work, &direction);
    VEC_MultAdd(distance, &direction, (VecFx32 *)work->mtxBodyMuzzle.m[3], position);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r5, r1
	add r1, sp, #0
	mov r6, r0
	mov r4, r2
	bl Boss6__GetMuzzleDirection
	add r2, r6, #0x88
	add r1, sp, #0
	mov r0, r5
	mov r3, r4
	add r2, r2, #0x400
	bl VEC_MultAdd
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Draws an object's shadow on the ground, smaller and fainter the higher the object is.
NONMATCH_FUNC void Boss6Stage__DrawShadow(StageTask *work, AnimatorMDL *aniShadow, AnimatorMDL *aniCircle, fx32 offset)
{
#ifdef NON_MATCHING
    AnimatorMDL *animators[2];
    animators[0] = aniShadow;
    animators[1] = aniCircle;

    Boss6Stage *stage = TaskGetWork(Boss6Stage__Singleton, Boss6Stage);
    fx32 height       = -stage->groundHeight - work->position.y;
    if (height <= 0 || height > BOSS6_SHADOW_MAX)
        return;

    fx32 scaleY = FX_Mul(height, BOSS6_SHADOW_HEIGHT_SCALE);
    if (height < BOSS6_SHADOW_MIN)
        height = BOSS6_SHADOW_MIN;
    else if (height > BOSS6_SHADOW_MAX)
        height = BOSS6_SHADOW_MAX;

    fx32 ratio  = (s16)FX_Div(height - BOSS6_SHADOW_MIN, BOSS6_SHADOW_RANGE);
    fx32 scaleX = FX_Mul(ratio, -0xFD7) + 0xCC + 0x3400;
    s32 alpha   = (FX_Mul(ratio, -0xF000) + 0x10000) >> FX32_SHIFT;

    NNS_G3dGlbPolygonAttr(GX_LIGHTID_0, GX_POLYGONMODE_SHADOW, GX_CULL_NONE, 0, alpha, GX_POLYGON_ATTR_MISC_NONE);

    for (s32 i = 0; i < 2; i++)
    {
        AnimatorMDL *animator = animators[i];
        if (i == 0)
        {
            animator->work.matrixOpIDs[0] = MATRIX_OP_IDENTITY_TRANSLATE;
            animator->work.matrixOpIDs[1] = MATRIX_OP_TRANSLATE2;
            animator->work.matrixOpIDs[2] = MATRIX_OP_SCALE;
            animator->work.matrixOpIDs[3] = MATRIX_OP_ROTATE;
            animator->work.matrixOpIDs[4] = MATRIX_OP_NONE;
            animator->work.scale.y        = scaleY;
            animator->work.scale.x        = scaleX;
            animator->work.scale.z        = scaleX;
            animator->work.translation2.y = -offset;
        }
        else
        {
            animator->work.matrixOpIDs[0] = MATRIX_OP_NONE;
            NNSi_G3dModifyPolygonAttrMask(animator->renderObj.resMdl, 0, 0x1F0000);
        }
        StageTask__Draw3D(work, &animator->work);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x10
	ldr r4, =Boss6Stage__Singleton
	mov r10, r0
	ldr r0, [r4, #0]
	mov r4, r3
	str r1, [sp, #8]
	str r2, [sp, #0xc]
	bl GetTaskWork_
	ldr r1, [r0, #0x38c]
	ldr r0, [r10, #0x48]
	rsb r1, r1, #0
	sub r5, r1, r0
	cmp r5, #0
	addle sp, sp, #0x10
	ldmleia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	cmp r5, #0xb2000
	addgt sp, sp, #0x10
	ldmgtia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, =0x00001199
	mov r1, #0
	umull r3, r2, r5, r0
	mla r2, r5, r1, r2
	mov r1, r5, asr #0x1f
	adds r3, r3, #0x800
	mla r2, r1, r0, r2
	adc r0, r2, #0
	mov r7, r3, lsr #0xc
	cmp r5, #0x30000
	orr r7, r7, r0, lsl #20
	movlt r5, #0x30000
	blt _02155418
	cmp r5, #0xb2000
	movgt r5, #0xb2000
_02155418:
	sub r0, r5, #0x30000
	mov r1, #0x82000
	bl FX_Div
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	ldr r1, =0xFFFFF029
	mov r2, #0x800
	umull r9, r5, r0, r1
	mvn r3, #0
	sub r2, r2, #0xf800
	umull r8, r6, r0, r2
	adds r9, r9, #0x800
	mla r5, r0, r3, r5
	mov r11, r0, asr #0x1f
	mla r6, r0, r3, r6
	mov r0, #0
	mla r5, r11, r1, r5
	mla r6, r11, r2, r6
	adc r1, r5, r0
	mov r9, r9, lsr #0xc
	orr r9, r9, r1, lsl #20
	add r1, r9, #0xcc
	adds r2, r8, #0x800
	add r5, r1, #0x3400
	adc r1, r6, r0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	add r1, r2, #0x10000
	mov r1, r1, asr #0xc
	str r1, [sp]
	mov r1, #3
	mov r2, r1
	mov r3, r0
	str r0, [sp, #4]
	bl NNS_G3dGlbPolygonAttr
	rsb r8, r4, #0
	mov r6, #0
	add r4, sp, #8
	mov r11, #0xc
_021554B4:
	cmp r6, #0
	ldr r9, [r4, r6, lsl #2]
	bne _021554F8
	strb r11, [r9, #0xa]
	mov r0, #0x16
	strb r0, [r9, #0xb]
	mov r0, #0x13
	strb r0, [r9, #0xc]
	mov r0, #0x14
	strb r0, [r9, #0xd]
	mov r0, #0
	strb r0, [r9, #0xe]
	str r7, [r9, #0x1c]
	str r5, [r9, #0x18]
	str r5, [r9, #0x20]
	str r8, [r9, #0x58]
	b _02155510
_021554F8:
	mov r1, #0
	mov r0, r1
	strb r0, [r9, #0xa]
	ldr r0, [r9, #0x94]
	mov r2, #0x1f0000
	bl NNSi_G3dModifyPolygonAttrMask
_02155510:
	mov r1, r9
	mov r0, r10
	bl StageTask__Draw3D
	add r6, r6, #1
	cmp r6, #2
	blt _021554B4
	add sp, sp, #0x10
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Whether the last ring has moved far enough for the next one to appear.
NONMATCH_FUNC BOOL Boss6RingSpawner__CanSpawn(Boss6RingSpawner *spawner)
{
#ifdef NON_MATCHING
    if (spawner->ring == NULL)
        return TRUE;

    fx32 *command = BossHelpers__Unknown2038AEC__Func_2038B7C(&spawner->script);
    return spawner->ring->position.z - command[2] >= BOSS6_RING_SPAWN_Z;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x14]
	cmp r1, #0
	moveq r0, #1
	ldmeqia sp!, {r4, pc}
	bl BossHelpers__Unknown2038AEC__Func_2038B7C
	ldr r2, [r4, #0x14]
	mov r1, #0x320000
	ldr r2, [r2, #0x4c]
	ldr r0, [r0, #8]
	rsb r1, r1, #0
	sub r0, r2, r0
	cmp r0, r1
	movge r0, #1
	movlt r0, #0
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Spawns the next ring of the trail, spaced behind the previous one.
NONMATCH_FUNC void Boss6RingSpawner__Spawn(Boss6Stage *work, Boss6RingSpawner *spawner)
{
#ifdef NON_MATCHING
    fx32 *command   = BossHelpers__Unknown2038AEC__Func_2038B7C(&spawner->script);
    StageTask *ring = Boss6__SpawnRing(&work->gameWork.objWork, command[1], 0x10000);

    if (spawner->ring != NULL)
        ring->position.z = spawner->ring->position.z - command[2];
    spawner->ring = ring;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r1
	mov r6, r0
	mov r0, r5
	bl BossHelpers__Unknown2038AEC__Func_2038B7C
	mov r4, r0
	ldr r1, [r4, #4]
	mov r0, r6
	mov r2, #0x10000
	bl Boss6__SpawnRing
	ldr r1, [r5, #0x14]
	cmp r1, #0
	beq _021555C4
	ldr r2, [r1, #0x4c]
	ldr r1, [r4, #8]
	sub r1, r2, r1
	str r1, [r0, #0x4c]
_021555C4:
	str r0, [r5, #0x14]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Follows the ring trail script, spawning each ring when there is room for it.
NONMATCH_FUNC void Boss6RingSpawner__Process(Boss6Stage *work, Boss6RingSpawner *spawner)
{
#ifdef NON_MATCHING
    if (spawner->ring != NULL && (spawner->ring->flag & STAGE_TASK_FLAG_DESTROY_NEXT_FRAME))
        spawner->ring = NULL;

    if (spawner->pending)
    {
        if (!Boss6RingSpawner__CanSpawn(spawner))
            return;
        Boss6RingSpawner__Spawn(work, spawner);
        spawner->pending = FALSE;
        return;
    }

    u32 result = BossHelpers__Unknown2038AEC__Func_2038B28(&spawner->script);
    if (result != 1)
    {
        if (result == 2)
            spawner->ring = NULL;
        return;
    }

    if (!Boss6RingSpawner__CanSpawn(spawner))
    {
        spawner->pending = TRUE;
        return;
    }
    Boss6RingSpawner__Spawn(work, spawner);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r1
	ldr r1, [r4, #0x14]
	mov r5, r0
	cmp r1, #0
	beq _021555F4
	ldr r0, [r1, #0x18]
	tst r0, #8
	movne r0, #0
	strne r0, [r4, #0x14]
_021555F4:
	ldr r0, [r4, #0x18]
	cmp r0, #0
	mov r0, r4
	beq _02155628
	bl Boss6RingSpawner__CanSpawn
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r5
	mov r1, r4
	bl Boss6RingSpawner__Spawn
	mov r0, #0
	str r0, [r4, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_02155628:
	bl BossHelpers__Unknown2038AEC__Func_2038B28
	cmp r0, #1
	beq _02155644
	cmp r0, #2
	moveq r0, #0
	streq r0, [r4, #0x14]
	ldmia sp!, {r3, r4, r5, pc}
_02155644:
	mov r0, r4
	bl Boss6RingSpawner__CanSpawn
	cmp r0, #0
	moveq r0, #1
	streq r0, [r4, #0x18]
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r5
	mov r1, r4
	bl Boss6RingSpawner__Spawn
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// The boss's next attack, following one of the sequences of its current phase.
NONMATCH_FUNC s32 Boss6Stage__GetNextAttack(Boss6Stage *work, Boss6AttackSelector *selector)
{
#ifdef NON_MATCHING
    u16 phase = Boss6Stage__GetPhase(work);

    if (selector->sequence == NULL || selector->index >= BOSS6_SEQUENCE_LENGTH || phase != selector->phase)
    {
        u16 random      = mtMathRand();
        selector->index = 0;
        selector->phase = phase;

        u32 choice                 = random & 3;
        const s32 *const *entries  = Boss6Stage__attackSequences[selector->phase];
        if (selector->sequence == entries[choice])
            choice = (choice + 1) & 3;
        selector->sequence = entries[choice];
    }

    s32 attack = selector->sequence[selector->index++];
    if ((u32)(attack - 3) <= 1 && Boss6Stage__IsPlatformBusy(work))
        attack = 0;

    return attack;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r1
	mov r5, r0
	bl Boss6Stage__GetPhase
	ldr r1, [r4, #0]
	cmp r1, #0
	beq _021556A0
	ldrh r1, [r4, #4]
	cmp r1, #4
	bhs _021556A0
	ldrh r1, [r4, #6]
	cmp r0, r1
	beq _021556FC
_021556A0:
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr lr, [r3]
	ldr r2, =0x3C6EF35F
	mov ip, #0
	mla r1, lr, r1, r2
	str r1, [r3]
	strh ip, [r4, #4]
	strh r0, [r4, #6]
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r2, r0, lsr #0x10
	ldrh r1, [r4, #6]
	ldr r0, =Boss6Stage__attackSequences
	and r2, r2, #3
	ldr r3, [r0, r1, lsl #2]
	ldr r1, [r4, #0]
	ldr r0, [r3, r2, lsl #2]
	cmp r1, r0
	addeq r0, r2, #1
	andeq r2, r0, #3
	ldr r0, [r3, r2, lsl #2]
	str r0, [r4]
_021556FC:
	ldrh r1, [r4, #4]
	add r0, r1, #1
	strh r0, [r4, #4]
	ldr r0, [r4, #0]
	ldr r4, [r0, r1, lsl #2]
	sub r0, r4, #3
	cmp r0, #1
	bhi _0215572C
	mov r0, r5
	bl Boss6Stage__IsPlatformBusy
	cmp r0, #0
	movne r4, #0
_0215572C:
	mov r0, r4
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Whether a platform is following or attacking the player.
NONMATCH_FUNC BOOL Boss6Stage__IsPlatformBusy(Boss6Stage *work)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < BOSS6_PLATFORM_COUNT; i++)
    {
        if (work->platforms[i]->actionState == BOSS6PLATFORM_ACTION_FOLLOW || work->platforms[i]->actionState == BOSS6PLATFORM_ACTION_ATTACK)
            return TRUE;
    }

    return FALSE;
#else
    // clang-format off
	mov r2, #0
_02155748:
	add r1, r0, r2, lsl #2
	ldr r1, [r1, #0x374]
	ldr r1, [r1, #0x398]
	cmp r1, #3
	cmpne r1, #4
	bne _02155768
	mov r0, #1
	bx lr
_02155768:
	add r2, r2, #1
	cmp r2, #2
	blt _02155748
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Sends the platforms up or down when their wait is over, in the phases where they move.
NONMATCH_FUNC void Boss6Stage__ProcessPlatforms(Boss6Stage *work, u16 *timer)
{
#ifdef NON_MATCHING
    if (Boss6Stage__GetPlatformRotateSpeed(work) == 0)
        return;

    if (*timer != 0)
    {
        (*timer)--;
        return;
    }

    for (s32 i = 0; i < BOSS6_PLATFORM_COUNT; i++)
    {
        Boss6Platform *platform = work->platforms[i];
        switch (platform->actionState)
        {
            case BOSS6PLATFORM_ACTION_CENTER:
            case BOSS6PLATFORM_ACTION_ASCEND:
                Boss6Platform__Action_Descend(platform);
                break;
            case BOSS6PLATFORM_ACTION_DESCEND:
                Boss6Platform__Action_Ascend(platform);
                break;
        }
    }
    *timer = Boss6Stage__GetPlatformCooldown(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	mov r5, r1
	bl Boss6Stage__GetPlatformRotateSpeed
	cmp r0, #0
	ldmeqia sp!, {r4, r5, r6, pc}
	ldrh r0, [r5, #0]
	cmp r0, #0
	bne _021557F0
	mov r4, #0
_021557A4:
	add r0, r6, r4, lsl #2
	ldr r0, [r0, #0x374]
	ldr r1, [r0, #0x398]
	cmp r1, #0
	cmpne r1, #1
	beq _021557C8
	cmp r1, #2
	beq _021557D0
	b _021557D4
_021557C8:
	bl Boss6Platform__Action_Descend
	b _021557D4
_021557D0:
	bl Boss6Platform__Action_Ascend
_021557D4:
	add r4, r4, #1
	cmp r4, #2
	blt _021557A4
	mov r0, r6
	bl Boss6Stage__GetPlatformCooldown
	strh r0, [r5]
	ldmia sp!, {r4, r5, r6, pc}
_021557F0:
	sub r0, r0, #1
	strh r0, [r5]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Forgets the hits landed once the player falls far enough.
NONMATCH_FUNC void Boss6Stage__CheckForgetHits(Boss6Stage *work)
{
#ifdef NON_MATCHING
    if (gPlayer->objWork.position.y > BOSS6_RESET_HITS_Y)
        Boss6Stage__ResetHitCount(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gPlayer
	ldr r1, [r1, #0]
	ldr r1, [r1, #0x48]
	cmp r1, #0x230000
	ldmleia sp!, {r3, pc}
	bl Boss6Stage__ResetHitCount
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Clears the count of hits landed in a row.
NONMATCH_FUNC void Boss6Stage__ResetHitCount(Boss6Stage *work)
{
#ifdef NON_MATCHING
    work->hitCount = 0;
#else
    // clang-format off
	add r0, r0, #0x300
	mov r1, #0
	strh r1, [r0, #0x82]
	bx lr
// clang-format on
#endif
}

// Counts one more hit landed on the boss.
NONMATCH_FUNC void Boss6Stage__AddHitCount(Boss6Stage *work)
{
#ifdef NON_MATCHING
    work->hitCount++;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r1, [r0, #0x82]
	add r1, r1, #1
	strh r1, [r0, #0x82]
	ldrh r0, [r0, #0x82]
	bx lr
// clang-format on
#endif
}

// Hits landed in a row.
NONMATCH_FUNC u16 Boss6Stage__GetHitCount(Boss6Stage *work)
{
#ifdef NON_MATCHING
    return work->hitCount;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrh r0, [r0, #0x82]
	bx lr
// clang-format on
#endif
}

// Hits landed in a row, capped at the last step of the tables that depend on it.
NONMATCH_FUNC u16 Boss6Stage__GetHitLevel(Boss6Stage *work)
{
#ifdef NON_MATCHING
    Boss6Stage__GetHitCount(work);
    if (Boss6Stage__GetHitCount(work) > BOSS6_MAX_HIT_LEVEL)
        return BOSS6_MAX_HIT_LEVEL;

    return Boss6Stage__GetHitCount(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss6Stage__GetHitCount
	mov r0, r4
	bl Boss6Stage__GetHitCount
	cmp r0, #5
	movhi r0, #5
	ldmhiia sp!, {r4, pc}
	mov r0, r4
	bl Boss6Stage__GetHitCount
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Remembers that the player got onto a platform until they fall below the platforms.
NONMATCH_FUNC void Boss6Stage__UpdatePlayerOnPlatform(Boss6Stage *work)
{
#ifdef NON_MATCHING
    if (gPlayer->objWork.position.y > BOSS6_OFF_PLATFORM_Y)
    {
        work->playerOnPlatform    = FALSE;
        work->playerStoodPlatform = FALSE;
        return;
    }

    if (work->playerStoodPlatform == FALSE && Boss6Stage__FindStoodPlatform(work) != NULL)
        work->playerStoodPlatform = TRUE;
    work->playerOnPlatform = work->playerStoodPlatform;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =gPlayer
	mov r4, r0
	ldr r1, [r1, #0]
	ldr r1, [r1, #0x48]
	cmp r1, #0x320000
	ble _021558AC
	mov r0, #0
	str r0, [r4, #0xa30]
	str r0, [r4, #0xa34]
	ldmia sp!, {r4, pc}
_021558AC:
	ldr r1, [r4, #0xa34]
	cmp r1, #0
	bne _021558C8
	bl Boss6Stage__FindStoodPlatform
	cmp r0, #0
	movne r0, #1
	strne r0, [r4, #0xa34]
_021558C8:
	ldr r0, [r4, #0xa34]
	str r0, [r4, #0xa30]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Marks the player as being on a platform.
NONMATCH_FUNC void Boss6Stage__SetPlayerOnPlatform(Boss6Stage *work)
{
#ifdef NON_MATCHING
    work->playerStoodPlatform = TRUE;
    work->playerOnPlatform    = TRUE;
#else
    // clang-format off
	mov r1, #1
	str r1, [r0, #0xa34]
	str r1, [r0, #0xa30]
	bx lr
// clang-format on
#endif
}

// Whether the player is up on a platform.
NONMATCH_FUNC BOOL Boss6Stage__IsPlayerOnPlatform(Boss6Stage *work)
{
#ifdef NON_MATCHING
    return work->playerOnPlatform;
#else
    // clang-format off
	ldr r0, [r0, #0xa30]
	bx lr
// clang-format on
#endif
}

// Keeps the falling player inside the arena, which narrows towards the bottom.
NONMATCH_FUNC void Boss6Stage__ProcessPlayerBounds(void)
{
#ifdef NON_MATCHING
    Player *player = gPlayer;

    if (player->objWork.position.y > BOSS6_NO_MAP_BOUNDS_Y)
    {
        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_LIMIT_MAP_BOUNDS;
        return;
    }

    player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_LIMIT_MAP_BOUNDS;

    fx32 y = gPlayer->objWork.position.y;
    fx32 width;
    if (y < BOSS6_NARROW_Y)
    {
        width = BOSS6_BOSS_DROP;
    }
    else
    {
        fx32 ratio = (s16)FX_Div(y - BOSS6_NARROW_Y, BOSS6_NARROW_HEIGHT);
        width      = FX_Mul(ratio, -BOSS6_NARROW_AMOUNT) + BOSS6_BOSS_DROP;
    }

    Player *clamped = gPlayer;
    s32 left        = BOSS6_CENTER_X - (width >> 1);
    s32 playerLeft  = clamped->objWork.position.x + FX32_FROM_WHOLE(clamped->objWork.hitboxRect.left);
    s32 right       = (width >> 1) + BOSS6_CENTER_X;
    s32 playerRight = clamped->objWork.position.x + FX32_FROM_WHOLE(clamped->objWork.hitboxRect.right);

    if (playerLeft < left)
    {
        clamped->objWork.flow.x += left - playerLeft;
        return;
    }
    if (right < playerRight)
        clamped->objWork.flow.x += right - playerRight;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r2, =gPlayer
	ldr r1, =0x0030F000
	ldr r4, [r2, #0]
	ldr r0, [r4, #0x48]
	cmp r0, r1
	ble _0215591C
	ldr r0, [r4, #0x1c]
	orr r0, r0, #0x80000
	str r0, [r4, #0x1c]
	ldmia sp!, {r3, r4, r5, pc}
_0215591C:
	ldr r3, [r4, #0x1c]
	sub r0, r1, #0xbc000
	bic r3, r3, #0x80000
	str r3, [r4, #0x1c]
	ldr r2, [r2, #0]
	ldr r2, [r2, #0x48]
	cmp r2, r0
	ldrlt r4, =0x0020FF80
	blt _02155988
	rsb r0, r1, #0xbc000
	add r0, r2, r0
	mov r1, #0xbc000
	bl FX_Div
	mov r0, r0, lsl #0x10
	mov r4, r0, asr #0x10
	ldr r0, =0xFFEF8040
	mvn r1, #0
	umull r3, r2, r4, r0
	adds r3, r3, #0x800
	mla r2, r4, r1, r2
	mov r1, r4, asr #0x1f
	mla r2, r1, r0, r2
	adc r0, r2, #0
	mov r1, r3, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r0, r1, #0x3f80
	add r4, r0, #0x20c000
_02155988:
	ldr r1, =gPlayer
	ldr r0, =0x00083FE0
	ldr lr, [r1]
	mov r1, r4, asr #1
	ldrsh r3, [lr, #0xec]
	ldr ip, [lr, #0x44]
	ldrsh r2, [lr, #0xf0]
	add r1, r1, #0xfe0
	sub r5, r0, r4, asr #1
	add r3, ip, r3, lsl #12
	cmp r3, r5
	add r4, r1, #0x83000
	add r0, ip, r2, lsl #12
	bge _021559D4
	ldr r1, [lr, #0xb0]
	sub r0, r5, r3
	add r0, r1, r0
	str r0, [lr, #0xb0]
	ldmia sp!, {r3, r4, r5, pc}
_021559D4:
	cmp r4, r0
	ldmgeia sp!, {r3, r4, r5, pc}
	ldr r1, [lr, #0xb0]
	sub r0, r4, r0
	add r0, r1, r0
	str r0, [lr, #0xb0]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Which of the three phases the fight is in, from the boss's remaining health.
NONMATCH_FUNC Boss6Phase Boss6Stage__GetPhase(Boss6Stage *work)
{
#ifdef NON_MATCHING
    u16 phase;

    for (phase = 0; phase < BOSS6_PHASE_COUNT - 1; phase++)
    {
        if (Boss6Stage__phaseHealthThreshold[phase] < work->health)
            break;
    }

    return phase;
#else
    // clang-format off
	add r0, r0, #0x300
	ldrsh r3, [r0, #0x80]
	ldr r2, =Boss6Stage__phaseHealthThreshold
	mov r0, #0
_02155A14:
	mov r1, r0, lsl #1
	ldrsh r1, [r2, r1]
	cmp r1, r3
	bxlt lr
	add r0, r0, #1
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #2
	blo _02155A14
	bx lr
// clang-format on
#endif
}

// Health a hit takes from the boss at the current difficulty.
NONMATCH_FUNC u16 Boss6Stage__GetBossDmg(void)
{
#ifdef NON_MATCHING
    return Boss6Stage__damageTable[gameState.difficulty];
#else
    // clang-format off
	ldr r0, =gameState
	ldr r1, =Boss6Stage__damageTable
	ldr r0, [r0, #0x18]
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	bx lr
// clang-format on
#endif
}

// How much the damage grows with the hits landed in a row.
NONMATCH_FUNC fx32 Boss6Stage__GetDamageMultiplier(Boss6Stage *work)
{
#ifdef NON_MATCHING
    return Boss6Stage__damageMultiplierTable[Boss6Stage__GetHitLevel(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss6Stage__GetHitLevel
	ldr r1, =Boss6Stage__damageMultiplierTable
	ldr r0, [r1, r0, lsl #2]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Speed the background scroll should reach in this phase.
NONMATCH_FUNC fx32 Boss6Stage__GetTargetScrollSpeed(Boss6Stage *work)
{
#ifdef NON_MATCHING
    if (IsBossRematchFinal())
        return Boss6Stage__scrollSpeedTable[BOSS6_PHASE_3];

    return Boss6Stage__scrollSpeedTable[Boss6Stage__GetPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r1, [r1, #0x70]
	cmpeq r1, #0xf
	ldreq r0, =Boss6Stage__finalConfig
	ldreq r0, [r0, #0x24]
	ldmeqia sp!, {r3, pc}
	bl Boss6Stage__GetPhase
	ldr r1, =Boss6Stage__scrollSpeedTable
	ldr r0, [r1, r0, lsl #2]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Frames the boss waits before attacking, picked at random within the phase's range.
NONMATCH_FUNC u16 Boss6Stage__GetAttackDelay(Boss6Stage *work)
{
#ifdef NON_MATCHING
    const Boss6RandomRange *range;

    if (IsBossRematchFinal())
        range = &Boss6Stage__attackDelayTable[BOSS6_PHASE_3];
    else
        range = &Boss6Stage__attackDelayTable[Boss6Stage__GetPhase(work)];

    return range->base + range->step * (range->mask & mtMathRand());
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r1, [r1, #0x70]
	cmpeq r1, #0xf
	ldreq r4, =Boss6Stage__finalAttackDelay
	beq _02155AE8
	bl Boss6Stage__GetPhase
	ldr r2, =Boss6Stage__attackDelayTable
	mov r1, #6
	mla r4, r0, r1, r2
_02155AE8:
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr ip, [r2]
	ldr r1, =0x3C6EF35F
	ldrh r3, [r4, #2]
	mla lr, ip, r0, r1
	mov r0, lr, lsr #0x10
	mov r0, r0, lsl #0x10
	ldrh ip, [r4]
	ldrh r1, [r4, #4]
	and r0, r3, r0, lsr #16
	str lr, [r2]
	mla r0, r1, r0, ip
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// The phase's settings for how the platforms move.
NONMATCH_FUNC const Boss6PlatformMoveConfig *Boss6Stage__GetPlatformMoveConfig(Boss6Stage *work)
{
#ifdef NON_MATCHING
    if (IsBossRematchFinal())
        return &Boss6Stage__platformMoveTable[BOSS6_PHASE_3];

    return &Boss6Stage__platformMoveTable[Boss6Stage__GetPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r1, [r1, #0x70]
	cmpeq r1, #0xf
	ldreq r0, =Boss6Stage__finalPlatformMove
	ldmeqia sp!, {r3, pc}
	bl Boss6Stage__GetPhase
	ldr r2, =Boss6Stage__platformMoveTable
	mov r1, #0xc
	mla r0, r1, r0, r2
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// The phase's settings for the platforms' attack.
NONMATCH_FUNC const Boss6PlatformAttackConfig *Boss6Stage__GetPlatformAttackConfig(Boss6Stage *work)
{
#ifdef NON_MATCHING
    if (IsBossRematchFinal())
        return &Boss6Stage__platformAttackTable[BOSS6_PHASE_3];

    return &Boss6Stage__platformAttackTable[Boss6Stage__GetPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r1, [r1, #0x70]
	cmpeq r1, #0xf
	ldreq r0, =Boss6Stage__finalPlatformAttack
	ldmeqia sp!, {r3, pc}
	bl Boss6Stage__GetPhase
	ldr r1, =Boss6Stage__platformAttackTable
	add r0, r1, r0, lsl #3
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// How fast the platforms circle the boss; 0 if they don't yet.
NONMATCH_FUNC u16 Boss6Stage__GetPlatformRotateSpeed(Boss6Stage *work)
{
#ifdef NON_MATCHING
    if (IsBossRematchFinal())
        return Boss6Stage__platformRotateSpeedTable[BOSS6_PHASE_3];

    return Boss6Stage__platformRotateSpeedTable[Boss6Stage__GetPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r1, [r1, #0x70]
	cmpeq r1, #0xf
	ldreq r0, =Boss6Stage__finalConfig
	ldreqh r0, [r0, #0xe]
	ldmeqia sp!, {r3, pc}
	bl Boss6Stage__GetPhase
	ldr r1, =Boss6Stage__platformRotateSpeedTable
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Frames until the platforms move again, picked at random within the phase's range.
NONMATCH_FUNC u16 Boss6Stage__GetPlatformCooldown(Boss6Stage *work)
{
#ifdef NON_MATCHING
    u16 phase;

    if (IsBossRematchFinal())
        phase = BOSS6_PHASE_3;
    else
        phase = Boss6Stage__GetPhase(work);

    const Boss6RandomRange *range = &Boss6Stage__platformCooldownTable[phase];

    return range->base + range->step * (range->mask & mtMathRand());
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r1, [r1, #0x70]
	cmpeq r1, #0xf
	moveq r0, #2
	beq _02155C24
	bl Boss6Stage__GetPhase
_02155C24:
	ldr r2, =_mt_math_rand
	mov r1, #6
	mul r4, r0, r1
	ldr r5, =Boss6Stage__platformCooldownTable
	ldr ip, [r2]
	add r6, r5, r4
	ldr r0, =0x00196225
	ldr r1, =0x3C6EF35F
	ldrh r3, [r6, #2]
	mla lr, ip, r0, r1
	mov r0, lr, lsr #0x10
	mov r0, r0, lsl #0x10
	ldrh ip, [r5, r4]
	ldrh r1, [r6, #4]
	and r0, r3, r0, lsr #16
	str lr, [r2]
	mla r0, r1, r0, ip
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Attacks the boss makes in this phase before moving on.
NONMATCH_FUNC u16 Boss6Stage__GetAttackCount(Boss6Stage *work)
{
#ifdef NON_MATCHING
    if (IsBossRematchFinal())
        return Boss6Stage__attackCountTable[BOSS6_PHASE_3];

    return Boss6Stage__attackCountTable[Boss6Stage__GetPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r1, [r1, #0x70]
	cmpeq r1, #0xf
	ldreq r0, =Boss6Stage__finalConfig
	ldreqh r0, [r0, #8]
	ldmeqia sp!, {r3, pc}
	bl Boss6Stage__GetPhase
	ldr r1, =Boss6Stage__attackCountTable
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// One of the phase's four attack patterns, at random.
NONMATCH_FUNC const Boss6AttackPattern *Boss6Stage__GetAttackPattern(Boss6Stage *work)
{
#ifdef NON_MATCHING
    if (IsBossRematchFinal())
        return &Boss6Stage__attackPatterns[BOSS6_PHASE_3][mtMathRand() & 3];

    u16 random = mtMathRand();

    return &Boss6Stage__attackPatterns[Boss6Stage__GetPhase(work)][random & 3];
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r1, [r1, #0x70]
	cmpeq r1, #0xf
	bne _02155D1C
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr ip, [r2]
	ldr r1, =0x3C6EF35F
	ldr r3, =Boss6Stage__finalAttackPatterns
	mla r1, ip, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x1e
	str r1, [r2]
	add r0, r3, r0, lsr #27
	ldmia sp!, {r4, pc}
_02155D1C:
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr ip, [r3]
	ldr r2, =0x3C6EF35F
	mla r2, ip, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	str r2, [r3]
	mov r4, r1, lsr #0x10
	bl Boss6Stage__GetPhase
	ldr r2, =Boss6Stage__attackPatterns
	mov r1, r4, lsl #0x1e
	add r0, r2, r0, lsl #5
	add r0, r0, r1, lsr #27
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Widest angle the boss may be knocked to, by hit level.
NONMATCH_FUNC u16 Boss6Stage__GetHitAngleLimit(Boss6Stage *work)
{
#ifdef NON_MATCHING
    return Boss6Stage__hitAngleLimitTable[Boss6Stage__GetHitLevel(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss6Stage__GetHitLevel
	ldr r1, =Boss6Stage__hitAngleLimitTable
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Angle the boss is knocked to, by hit level with some chance in it.
NONMATCH_FUNC u16 Boss6Stage__GetHitAngleSpread(Boss6Stage *work)
{
#ifdef NON_MATCHING
    u16 level = Boss6Stage__GetHitLevel(work);

    u16 random = mtMathRand();

    return Boss6Stage__hitAngleSpreadTable[level][0] + (Boss6Stage__hitAngleSpreadTable[level][1] & random);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	bl Boss6Stage__GetHitLevel
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr ip, [r3]
	ldr r2, =0x3C6EF35F
	ldr r4, =Boss6Stage__hitAngleSpreadTable
	mla lr, ip, r1, r2
	add r1, r4, r0, lsl #2
	mov r2, r0, lsl #2
	mov r0, lr, lsr #0x10
	ldrh r1, [r1, #2]
	mov r0, r0, lsl #0x10
	ldrh r2, [r4, r2]
	and r0, r1, r0, lsr #16
	str lr, [r3]
	add r0, r2, r0
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Sideways knockback of a hit, by hit level.
NONMATCH_FUNC fx32 Boss6Stage__GetHitForceX(Boss6Stage *work)
{
#ifdef NON_MATCHING
    return Boss6Stage__hitForceXTable[Boss6Stage__GetHitLevel(work)][0];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss6Stage__GetHitLevel
	ldr r1, =Boss6Stage__hitForceXTable
	ldr r0, [r1, r0, lsl #3]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Upwards knockback of a hit, by hit level.
NONMATCH_FUNC fx32 Boss6Stage__GetHitForceY(Boss6Stage *work)
{
#ifdef NON_MATCHING
    return Boss6Stage__hitForceXTable[Boss6Stage__GetHitLevel(work)][1];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss6Stage__GetHitLevel
	ldr r1, =Boss6Stage__hitForceYTable
	ldr r0, [r1, r0, lsl #3]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Extra wait between attacks earned by the hits landed.
NONMATCH_FUNC u16 Boss6Stage__GetAttackIntervalBonus(Boss6Stage *work)
{
#ifdef NON_MATCHING
    return Boss6Stage__attackIntervalBonusTable[Boss6Stage__GetHitLevel(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss6Stage__GetHitLevel
	ldr r1, =Boss6Stage__attackIntervalBonusTable
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Frames a platform waits before acting, by difficulty and phase.
NONMATCH_FUNC u16 Boss6Stage__GetPlatformActionDelay(Boss6Stage *work)
{
#ifdef NON_MATCHING
    u16 phase = Boss6Stage__GetPhase(work);

    const Boss6RandomRange *range = &Boss6Stage__platformActionDelayTable[gameState.difficulty][phase];

    return range->base + range->step * (range->mask & mtMathRand());
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	bl Boss6Stage__GetPhase
	ldr r1, =gameState
	ldr r3, =_mt_math_rand
	mov r2, #6
	ldr r4, [r1, #0x18]
	ldr ip, =Boss6Stage__platformActionDelayTable
	mov r1, #0x12
	mla r5, r4, r1, ip
	mul r4, r0, r2
	add r6, r5, r4
	ldr ip, [r3]
	ldr r0, =0x00196225
	ldr r1, =0x3C6EF35F
	ldrh r2, [r6, #2]
	mla lr, ip, r0, r1
	mov r0, lr, lsr #0x10
	mov r0, r0, lsl #0x10
	ldrh ip, [r5, r4]
	ldrh r1, [r6, #4]
	and r0, r2, r0, lsr #16
	str lr, [r3]
	mla r0, r1, r0, ip
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// The main screen's usual view of the stage.
NONMATCH_FUNC void Boss6Stage__SetupMainCamera(Boss6Stage *work)
{
#ifdef NON_MATCHING
    VecFx32 up;
    BossArenaCamera *camera = BossArena__GetCamera(BOSS6_CAMERA_MAIN);

    up = Boss6Stage__cameraUpMain;
    BossArena__SetCameraType(camera, BOSSARENACAMERA_TYPE_1);
    BossArena__SetUpVector(camera, &up);
    BossArena__SetTracker1TargetPos(camera, FX32_FROM_WHOLE(mapCamera.camControl.width) >> 1, work->groundHeight + BOSS6_CAMERA_MAIN_Y, 0);
    BossArena__SetTracker1TargetOffset(camera, 0, 0, 0);
    BossArena__SetTracker1TargetWork(camera, NULL, NULL, NULL);
    BossArena__SetTracker1Speed(camera, 0x400, 0);
    BossArena__SetAmplitudeXZTarget(camera, 0xC8000);
    BossArena__SetAmplitudeXZSpeed(camera, 0x200);
    BossArena__SetAmplitudeYTarget(camera, -0x1E000);
    BossArena__SetAmplitudeYSpeed(camera, 0x200);
    BossArena__SetAngleTarget(camera, 0);
    BossArena__SetAngleSpeed(camera, 0x200);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r5, r0
	mov r0, #1
	bl BossArena__GetCamera
	ldr r1, =Boss6Stage__cameraUpMain
	mov r4, r0
	add r3, sp, #0
	ldmia r1, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r4
	mov r1, #1
	bl BossArena__SetCameraType
	mov r0, r4
	add r1, sp, #0
	bl BossArena__SetUpVector
	ldr r1, [r5, #0x38c]
	mov r0, r4
	add r2, r1, #0x1f4000
	ldr r1, =mapCamera+0x00000100
	mov r3, #0
	ldrh r1, [r1, #0x2a]
	mov r1, r1, lsl #0xc
	mov r1, r1, asr #1
	bl BossArena__SetTracker1TargetPos
	mov r1, #0
	mov r0, r4
	mov r2, r1
	mov r3, r1
	bl BossArena__SetTracker1TargetOffset
	mov r1, #0
	mov r0, r4
	mov r2, r1
	mov r3, r1
	bl BossArena__SetTracker1TargetWork
	mov r0, r4
	mov r1, #0x400
	mov r2, #0
	bl BossArena__SetTracker1Speed
	mov r0, r4
	mov r1, #0xc8000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r4
	mov r1, #0x200
	bl BossArena__SetAmplitudeXZSpeed
	mov r1, #0x1e000
	mov r0, r4
	rsb r1, r1, #0
	bl BossArena__SetAmplitudeYTarget
	mov r0, r4
	mov r1, #0x200
	bl BossArena__SetAmplitudeYSpeed
	mov r0, r4
	mov r1, #0
	bl BossArena__SetAngleTarget
	mov r0, r4
	mov r1, #0x200
	bl BossArena__SetAngleSpeed
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// The touch screen's view of the stage.
NONMATCH_FUNC void Boss6Stage__SetupSubCamera(Boss6Stage *work)
{
#ifdef NON_MATCHING
    VecFx32 up;
    BossArenaCamera *camera = BossArena__GetCamera(BOSS6_CAMERA_SUB);

    up = Boss6Stage__cameraUpSub;
    BossArena__SetCameraType(camera, BOSSARENACAMERA_TYPE_1);
    BossArena__SetUpVector(camera, &up);
    BossArena__SetTracker1TargetPos(camera, FX32_FROM_WHOLE(mapCamera.camControl.width) >> 1, work->groundHeight + BOSS6_CAMERA_SUB_Y, 0);
    BossArena__SetTracker1TargetOffset(camera, 0, 0, 0);
    BossArena__SetTracker1TargetWork(camera, NULL, NULL, NULL);
    BossArena__SetTracker1Speed(camera, 0x400, 0);
    BossArena__SetAmplitudeXZTarget(camera, 0x78000);
    BossArena__SetAmplitudeXZSpeed(camera, 0x200);
    BossArena__SetAmplitudeYTarget(camera, 0x3C000);
    BossArena__SetAmplitudeYSpeed(camera, 0x200);
    BossArena__SetAngleTarget(camera, 0);
    BossArena__SetAngleSpeed(camera, 0x200);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r5, r0
	mov r0, #2
	bl BossArena__GetCamera
	ldr r1, =Boss6Stage__cameraUpSub
	mov r4, r0
	add r3, sp, #0
	ldmia r1, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r4
	mov r1, #1
	bl BossArena__SetCameraType
	mov r0, r4
	add r1, sp, #0
	bl BossArena__SetUpVector
	ldr r1, [r5, #0x38c]
	mov r0, r4
	add r2, r1, #0x50000
	ldr r1, =mapCamera+0x00000100
	mov r3, #0
	ldrh r1, [r1, #0x2a]
	mov r1, r1, lsl #0xc
	mov r1, r1, asr #1
	bl BossArena__SetTracker1TargetPos
	mov r1, #0
	mov r0, r4
	mov r2, r1
	mov r3, r1
	bl BossArena__SetTracker1TargetOffset
	mov r1, #0
	mov r0, r4
	mov r2, r1
	mov r3, r1
	bl BossArena__SetTracker1TargetWork
	mov r0, r4
	mov r1, #0x400
	mov r2, #0
	bl BossArena__SetTracker1Speed
	mov r0, r4
	mov r1, #0x78000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r4
	mov r1, #0x200
	bl BossArena__SetAmplitudeXZSpeed
	mov r0, r4
	mov r1, #0x3c000
	bl BossArena__SetAmplitudeYTarget
	mov r0, r4
	mov r1, #0x200
	bl BossArena__SetAmplitudeYSpeed
	mov r0, r4
	mov r1, #0
	bl BossArena__SetAngleTarget
	mov r0, r4
	mov r1, #0x200
	bl BossArena__SetAngleSpeed
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Camera while the player is on a platform that isn't circling: higher up, turned towards that platform.
NONMATCH_FUNC void Boss6Stage__SetCameraAbove(Boss6Stage *work)
{
#ifdef NON_MATCHING
    BossArenaCamera *camera = BossArena__GetCamera(BOSS6_CAMERA_MAIN);

    BossArena__SetTracker1TargetPos(camera, FX32_FROM_WHOLE(mapCamera.camControl.width) >> 1, work->groundHeight + BOSS6_CAMERA_ABOVE_Y, 0);
    BossArena__SetAmplitudeXZTarget(camera, 0xF0000);
    BossArena__SetAmplitudeXZSpeed(camera, 0x80);
    BossArena__SetAmplitudeYTarget(camera, 0x1E000);
    BossArena__SetAmplitudeYSpeed(camera, 0x80);

    Boss6Platform *platform = Boss6Stage__FindStoodPlatform(work);
    if (platform != NULL)
    {
        u16 angle;
        if (platform->type == 0)
            angle = BOSS6_CAMERA_TILT;
        else
            angle = (u16)-BOSS6_CAMERA_TILT;
        BossArena__SetAngleTarget(camera, angle);
        BossArena__SetAngleSpeed(camera, 0x80);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	mov r0, #1
	bl BossArena__GetCamera
	ldr r1, =mapCamera+0x00000100
	ldr r2, [r5, #0x38c]
	ldrh r1, [r1, #0x2a]
	mov r4, r0
	add r2, r2, #0x21c000
	mov r1, r1, lsl #0xc
	mov r1, r1, asr #1
	mov r3, #0
	bl BossArena__SetTracker1TargetPos
	mov r0, r4
	mov r1, #0xf0000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r4
	mov r1, #0x80
	bl BossArena__SetAmplitudeXZSpeed
	mov r0, r4
	mov r1, #0x1e000
	bl BossArena__SetAmplitudeYTarget
	mov r0, r4
	mov r1, #0x80
	bl BossArena__SetAmplitudeYSpeed
	mov r0, r5
	bl Boss6Stage__FindStoodPlatform
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r0, #0x39c]
	cmp r0, #0
	ldreq r1, =0x00001555
	mov r0, r4
	ldrne r1, =0x0000EAAB
	bl BossArena__SetAngleTarget
	mov r0, r4
	mov r1, #0x80
	bl BossArena__SetAngleSpeed
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Camera while the player rides a circling platform: it swings along with it.
NONMATCH_FUNC void Boss6Stage__SetCameraPlatform(Boss6Stage *work)
{
#ifdef NON_MATCHING
    BossArenaCamera *camera = BossArena__GetCamera(BOSS6_CAMERA_MAIN);

    BossArena__SetAmplitudeXZTarget(camera, 0xE6000);
    BossArena__SetAmplitudeXZSpeed(camera, 0x80);

    Boss6Platform *platform = Boss6Stage__FindStoodPlatform(work);
    if (platform != NULL)
    {
        u16 angle   = platform->angle + 0x4000;
        fx32 sine   = SinFX(angle);
        fx32 cosine = CosFX(angle);
        BossArena__SetAngleTarget(camera, (u16)((s16)sine * BOSS6_CAMERA_TILT >> FX32_SHIFT));
        BossArena__SetAmplitudeYTarget(camera, FX_Mul(cosine, 0x1E000));
        BossArena__SetTracker1TargetPos(camera, FX32_FROM_WHOLE(mapCamera.camControl.width) >> 1, work->groundHeight + BOSS6_CAMERA_RIDE_Y + FX_Mul(cosine, BOSS6_CAMERA_RIDE_BOB), 0);
    }
    BossArena__SetAngleSpeed(camera, 0x80);
    BossArena__SetAmplitudeYSpeed(camera, 0x80);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	mov r0, #1
	bl BossArena__GetCamera
	mov r5, r0
	mov r1, #0xe6000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r5
	mov r1, #0x80
	bl BossArena__SetAmplitudeXZSpeed
	mov r0, r7
	bl Boss6Stage__FindStoodPlatform
	cmp r0, #0
	beq _0215624C
	add r0, r0, #0x400
	ldrh r0, [r0, #0x3c]
	ldr r2, =FX_SinCosTable_
	ldr r1, =0x00001555
	add r0, r0, #0x4000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r3, r0, lsl #1
	mov r0, r3, lsl #1
	ldrsh r0, [r2, r0]
	add r3, r3, #1
	mov r3, r3, lsl #1
	smulbb r0, r0, r1
	mov r1, r0, lsl #4
	ldrsh r6, [r2, r3]
	mov r0, r5
	mov r1, r1, lsr #0x10
	bl BossArena__SetAngleTarget
	mov r0, #0x1e000
	umull r3, r2, r6, r0
	mov r1, #0
	adds r3, r3, #0x800
	mla r2, r6, r1, r2
	mov r4, r6, asr #0x1f
	mla r2, r4, r0, r2
	adc r2, r2, #0
	mov r1, r3, lsr #0xc
	mov r0, r5
	orr r1, r1, r2, lsl #20
	bl BossArena__SetAmplitudeYTarget
	ldr r1, [r7, #0x38c]
	mov r0, r5
	add r2, r1, #0x230000
	ldr r1, =mapCamera+0x00000100
	mov r3, #0
	ldrh r1, [r1, #0x2a]
	mov r7, #0x14000
	umull lr, ip, r6, r7
	mov r1, r1, lsl #0xc
	mov r1, r1, asr #1
	mla ip, r6, r3, ip
	mla ip, r4, r7, ip
	adds r6, lr, #0x800
	adc r4, ip, #0
	mov r6, r6, lsr #0xc
	orr r6, r6, r4, lsl #20
	add r2, r2, r6
	bl BossArena__SetTracker1TargetPos
_0215624C:
	mov r0, r5
	mov r1, #0x80
	bl BossArena__SetAngleSpeed
	mov r0, r5
	mov r1, #0x80
	bl BossArena__SetAmplitudeYSpeed
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Lines up the pieces of the background one behind another.
NONMATCH_FUNC void Boss6Stage__InitChunkList(Boss6ChunkList *chunkList)
{
#ifdef NON_MATCHING
    MI_CpuClear16(chunkList, sizeof(Boss6ChunkList));
    NNS_FndInitList(&chunkList->list, 0);

    fx32 z = 0;
    for (s32 i = 0; i < BOSS6_CHUNK_COUNT; i++)
    {
        Boss6Chunk *chunk = &chunkList->chunks[i];

        NNS_FndAppendListObject(&chunkList->list, chunk);
        chunk->type = FX_ModS32(i, BOSS6_CHUNK_TYPES);
        MTX_Identity33(&chunk->rotation);
        chunk->position.x = 0;
        chunk->position.y = 0;
        chunk->position.z = z;
        z += BOSS6_CHUNK_SPACING;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	mov r10, r0
	ldr r2, =0x0000069C
	mov r1, r10
	mov r0, #0
	bl MIi_CpuClear16
	add r0, r10, #0x18
	mov r1, #0
	bl NNS_FndInitList
	mov r7, #0
	ldr r4, =0x00149FB0
	mov r9, r7
	add r8, r10, #0x24
	mov r6, #3
	mov r5, r7
_021562B0:
	mov r1, r8
	add r0, r10, #0x18
	bl NNS_FndAppendListObject
	mov r0, r7
	mov r1, r6
	bl FX_ModS32
	str r0, [r8, #8]
	add r0, r8, #0xc
	bl MTX_Identity33_
	str r5, [r8, #0x30]
	str r5, [r8, #0x34]
	str r9, [r8, #0x38]
	add r7, r7, #1
	cmp r7, #7
	add r8, r8, #0x3c
	add r9, r9, r4
	blt _021562B0
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Scrolls the background pieces and moves the one that went past to the back of the line.
NONMATCH_FUNC void Boss6Stage__HandleStageChunks(Boss6Stage *work)
{
#ifdef NON_MATCHING
    fx32 target = Boss6Stage__GetTargetScrollSpeed(work);
    fx32 speed  = work->chunkList.velocity.z;

    // the scroll only speeds up: the original's branch to slow down sits behind the same test and never runs
    if (speed < target)
    {
        if (target - speed > BOSS6_SCROLL_ACCEL)
            work->chunkList.velocity.z = speed + BOSS6_SCROLL_ACCEL;
        else
            work->chunkList.velocity.z = target;
    }

    Boss6Chunk *chunk = NNS_FndGetNthListObject(&work->chunkList.list, 0);
    Boss6Chunk *prev  = NULL;
    fx16 sinZero      = FX_SinCosTable_[0];
    fx16 cosZero      = FX_SinCosTable_[1];
    while (chunk != NULL)
    {
        if (prev == NULL)
        {
            VEC_Add(&chunk->position, &work->chunkList.velocity, &chunk->position);
            MTX_RotX33(&chunk->rotation, sinZero, cosZero);
        }
        else
        {
            chunk->position.x = 0;
            chunk->position.y = 0;
            chunk->position.z = BOSS6_CHUNK_LAST_Z;
            MTX_MultVec43(&chunk->position, (const MtxFx43 *)&prev->rotation, &chunk->position);
            Boss6Stage__HandleChunkAngle(&chunk->rotation, -chunk->position.z);
        }
        prev  = chunk;
        chunk = NNS_FndGetNextListObject(&work->chunkList.list, chunk);
    }

    Boss6Chunk *first = NNS_FndGetNthListObject(&work->chunkList.list, 0);
    if (first->position.z <= 0)
        return;

    NNS_FndRemoveListObject(&work->chunkList.list, first);
    Boss6Chunk *last = NNS_FndGetNthListObject(&work->chunkList.list, (u16)(work->chunkList.list.numObjects - 1));
    first->position.x = 0;
    first->position.y = 0;
    first->position.z = BOSS6_CHUNK_LAST_Z;
    MTX_MultVec43(&first->position, (const MtxFx43 *)&last->rotation, &first->position);
    Boss6Stage__HandleChunkAngle(&first->rotation, -first->position.z);
    NNS_FndAppendListObject(&work->chunkList.list, first);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	add r6, r0, #0x390
	bl Boss6Stage__GetTargetScrollSpeed
	ldr r2, [r6, #0x14]
	cmp r2, r0
	bge _0215634C
	bge _02156334
	sub r1, r0, r2
	cmp r1, #0xcc
	addgt r0, r2, #0xcc
	strgt r0, [r6, #0x14]
	strle r0, [r6, #0x14]
	b _0215634C
_02156334:
	ble _0215634C
	sub r1, r2, r0
	cmp r1, #0xcc
	subgt r0, r2, #0xcc
	strgt r0, [r6, #0x14]
	strle r0, [r6, #0x14]
_0215634C:
	add r0, r6, #0x18
	mov r1, #0
	bl NNS_FndGetNthListObject
	movs r7, r0
	mov r8, #0
	beq _021563E8
	ldr r0, =FX_SinCosTable_
	ldr r4, =0xFFEB6050
	ldrsh r9, [r0, #2]
	ldrsh r10, [r0, #0]
	mov r5, r8
_02156378:
	cmp r8, #0
	bne _021563A4
	add r0, r7, #0x30
	add r1, r6, #0xc
	mov r2, r0
	bl VEC_Add
	mov r1, r10
	mov r2, r9
	add r0, r7, #0xc
	bl MTX_RotX33_
	b _021563D0
_021563A4:
	str r5, [r7, #0x30]
	str r5, [r7, #0x34]
	add r0, r7, #0x30
	str r4, [r7, #0x38]
	add r1, r8, #0xc
	mov r2, r0
	bl MTX_MultVec43
	ldr r1, [r7, #0x38]
	add r0, r7, #0xc
	rsb r1, r1, #0
	bl Boss6Stage__HandleChunkAngle
_021563D0:
	mov r1, r7
	add r0, r6, #0x18
	mov r8, r7
	bl NNS_FndGetNextListObject
	movs r7, r0
	bne _02156378
_021563E8:
	add r0, r6, #0x18
	mov r1, #0
	bl NNS_FndGetNthListObject
	mov r4, r0
	ldr r0, [r4, #0x38]
	cmp r0, #0
	ldmleia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
	mov r1, r4
	add r0, r6, #0x18
	bl NNS_FndRemoveListObject
	ldrh r1, [r6, #0x20]
	add r0, r6, #0x18
	sub r1, r1, #1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	bl NNS_FndGetNthListObject
	mov r1, #0
	mov r2, r0
	str r1, [r4, #0x30]
	str r1, [r4, #0x34]
	ldr r0, =0xFFEB6050
	add r1, r2, #0xc
	str r0, [r4, #0x38]
	add r0, r4, #0x30
	mov r2, r0
	bl MTX_MultVec43
	ldr r1, [r4, #0x38]
	add r0, r4, #0xc
	rsb r1, r1, #0
	bl Boss6Stage__HandleChunkAngle
	mov r1, r4
	add r0, r6, #0x18
	bl NNS_FndAppendListObject
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Draws the background pieces and runs their palette animation.
NONMATCH_FUNC void Boss6Stage__DrawStage(Boss6Stage *work)
{
#ifdef NON_MATCHING
    Boss6Chunk *chunk = NNS_FndGetNthListObject(&work->chunkList.list, 0);

    while (chunk != NULL)
    {
        OBS_ACTION3D_NN_WORK *ani = &work->chunkList.aniChunk[chunk->type];

        VEC_Add(&work->chunkList.origin, &chunk->position, &ani->ani.work.translation);
        ani->ani.work.rotation = *(FXMatrix33 *)&chunk->rotation;
        StageTask__Draw3D(&work->gameWork.objWork, &ani->ani.work);
        chunk = NNS_FndGetNextListObject(&work->chunkList.list, chunk);
    }

    if (work->stopScroll != FALSE)
        return;

    for (s32 i = 0; i < BOSS6_CHUNK_TYPES; i++)
    {
        AnimatePalette(&work->chunkList.aniPalette[i]);
        DrawAnimatedPalette(&work->chunkList.aniPalette[i]);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	mov r8, r0
	add r5, r8, #0x390
	add r0, r5, #0x18
	mov r1, #0
	bl NNS_FndGetNthListObject
	movs r6, r0
	beq _021564F8
	add r4, r5, #0x1c8
	mov r9, #0x17c
_021564A0:
	ldr r1, [r6, #8]
	mov r0, r5
	mla r7, r1, r9, r4
	add r1, r6, #0x30
	add r2, r7, #0x48
	bl VEC_Add
	add lr, r6, #0xc
	ldmia lr!, {r0, r1, r2, r3}
	add ip, r7, #0x24
	stmia ip!, {r0, r1, r2, r3}
	ldmia lr!, {r0, r1, r2, r3}
	stmia ip!, {r0, r1, r2, r3}
	ldr r0, [lr]
	mov r1, r7
	str r0, [ip]
	mov r0, r8
	bl StageTask__Draw3D
	add r0, r5, #0x18
	mov r1, r6
	bl NNS_FndGetNextListObject
	movs r6, r0
	bne _021564A0
_021564F8:
	ldr r0, [r8, #0xa2c]
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	add r0, r5, #0x23c
	add r5, r0, #0x400
	mov r4, #0
_02156510:
	mov r0, r5
	bl AnimatePalette
	mov r0, r5
	bl DrawAnimatedPalette
	add r4, r4, #1
	cmp r4, #3
	add r5, r5, #0x20
	blt _02156510
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Bends a background piece according to how far away it is.
NONMATCH_FUNC void Boss6Stage__HandleChunkAngle(MtxFx33 *rotation, fx32 z)
{
#ifdef NON_MATCHING
    u16 angle = 0;

    if (z > BOSS6_CHUNK_BEND_Z)
        angle = -((z - BOSS6_CHUNK_BEND_Z) * 16 >> FX32_SHIFT);

    MTX_RotX33(rotation, SinFX(angle), CosFX(angle));
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r2, =0x003DDF10
	mov r3, #0
	cmp r1, r2
	ble _02156564
	rsb r2, r2, #0
	add r1, r1, r2
	mov r1, r1, lsl #4
	mov r1, r1, asr #0xc
	rsb r1, r1, #0
	mov r1, r1, lsl #0x10
	mov r3, r1, lsr #0x10
_02156564:
	mov r1, r3, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	ldr r3, =FX_SinCosTable_
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	bl MTX_RotX33_
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Shows the HUD on the screen the player is on.
NONMATCH_FUNC void Boss6Stage__HandleHUDSwitch(Boss6Stage *work)
{
#ifdef NON_MATCHING
    if (gPlayer->objWork.position.y < BOSS6_HUD_SWITCH_Y)
        SetHUDActiveScreen(GRAPHICS_ENGINE_A);
    else
        SetHUDActiveScreen(GRAPHICS_ENGINE_B);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gPlayer
	ldr r0, =0x002B1000
	ldr r1, [r1, #0]
	ldr r1, [r1, #0x48]
	cmp r1, r0
	bge _021565C4
	mov r0, #0
	bl SetHUDActiveScreen
	ldmia sp!, {r3, pc}
_021565C4:
	mov r0, #1
	bl SetHUDActiveScreen
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Each frame of the fight: scroll, platforms, rings, lights, HUD and camera.
NONMATCH_FUNC void Boss6Stage__State_Active(Boss6Stage *work)
{
#ifdef NON_MATCHING
    work->stageState(work);
    if (work->stopScroll == FALSE)
        Boss6Stage__HandleStageChunks(work);
    Boss6Stage__UpdatePlayerOnPlatform(work);
    Boss6Stage__ProcessPlayerBounds();
    Boss6Stage__CheckForgetHits(work);
    Boss6Stage__ProcessPlatforms(work, (u16 *)&work->platformCooldownTimer);

    if (work->isActive && (gameState.gameMode != GAMEMODE_MISSION || gameState.missionType != MISSION_TYPE_REACH_GOAL_DEFEAT_BOSS_1RING))
        Boss6RingSpawner__Process(work, &work->ringSpawner);

    BossHelpers__ProcessLights(&work->light);
    Boss6Stage__HandleHUDSwitch(work);
    gPlayer->tension = 0;

    if (Boss6Stage__IsPlayerOnPlatform(work))
    {
        if (Boss6Stage__GetPlatformRotateSpeed(work) == 0)
            Boss6Stage__SetCameraAbove(work);
        else
            Boss6Stage__SetCameraPlatform(work);
    }
    else
    {
        Boss6Stage__SetupMainCamera(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x37c]
	blx r1
	ldr r0, [r4, #0xa2c]
	cmp r0, #0
	bne _021565FC
	mov r0, r4
	bl Boss6Stage__HandleStageChunks
_021565FC:
	mov r0, r4
	bl Boss6Stage__UpdatePlayerOnPlatform
	mov r0, r4
	bl Boss6Stage__ProcessPlayerBounds
	mov r0, r4
	bl Boss6Stage__CheckForgetHits
	add r1, r4, #0x238
	mov r0, r4
	add r1, r1, #0x800
	bl Boss6Stage__ProcessPlatforms
	ldr r0, [r4, #0x388]
	cmp r0, #0
	beq _02156658
	ldr r0, =gameState
	ldr r1, [r0, #0x14]
	cmp r1, #3
	ldreq r0, [r0, #0x70]
	cmpeq r0, #0xb
	beq _02156658
	add r1, r4, #0x23c
	mov r0, r4
	add r1, r1, #0x800
	bl Boss6RingSpawner__Process
_02156658:
	add r0, r4, #0x154
	add r0, r0, #0xc00
	bl BossHelpers__ProcessLights
	mov r0, r4
	bl Boss6Stage__HandleHUDSwitch
	ldr r1, =gPlayer
	mov r0, r4
	ldr r1, [r1, #0]
	mov r2, #0
	add r1, r1, #0x500
	strh r2, [r1, #0xf8]
	bl Boss6Stage__IsPlayerOnPlatform
	cmp r0, #0
	mov r0, r4
	beq _021566B4
	bl Boss6Stage__GetPlatformRotateSpeed
	cmp r0, #0
	mov r0, r4
	bne _021566AC
	bl Boss6Stage__SetCameraAbove
	ldmia sp!, {r4, pc}
_021566AC:
	bl Boss6Stage__SetCameraPlatform
	ldmia sp!, {r4, pc}
_021566B4:
	bl Boss6Stage__SetupMainCamera
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Releases the stage's models and palettes and restores the draw order.
NONMATCH_FUNC void Boss6Stage__Destructor(Task *task)
{
#ifdef NON_MATCHING
    Boss6Stage *work = TaskGetWork(task, Boss6Stage);

    for (s32 i = 0; i < BOSS6_CHUNK_TYPES; i++)
    {
        BossHelpers__ReleaseAnimation(&work->chunkList.aniChunk[i]);
        AnimatorMDL__Release(&work->chunkList.aniChunk[i].ani);
    }
    BossHelpers__ReleaseAnimation(&work->aniSky[0]);
    AnimatorMDL__Release(&work->aniSky[0].ani);
    BossHelpers__ReleaseAnimation(&work->aniSky[1]);
    AnimatorMDL__Release(&work->aniSky[1].ani);
    renderCoreSwapBuffer.sortMode = GX_SORTMODE_AUTO;

    for (s32 i = 0; i < BOSS6_CHUNK_TYPES; i++)
        ReleasePaletteAnimator(&work->chunkList.aniPalette[i]);
    for (s32 i = 0; i < BOSS6_SKY_PALETTES; i++)
        ReleasePaletteAnimator(&work->aniSkyPalette[i]);
    ReleasePaletteAnimator(work->aniLinePalette);

    Boss6Stage__Singleton = NULL;
    GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	add r0, r4, #0x158
	add r7, r0, #0x400
	mov r6, #0
_021566E0:
	mov r0, r7
	bl BossHelpers__ReleaseAnimation
	mov r0, r7
	bl AnimatorMDL__Release
	add r6, r6, #1
	cmp r6, #3
	add r7, r7, #0x17c
	blt _021566E0
	add r0, r4, #0x258
	add r0, r0, #0x800
	bl BossHelpers__ReleaseAnimation
	add r0, r4, #0x258
	add r0, r0, #0x800
	bl AnimatorMDL__Release
	add r0, r4, #0x3d4
	add r0, r0, #0x800
	bl BossHelpers__ReleaseAnimation
	add r0, r4, #0x3d4
	add r0, r0, #0x800
	bl AnimatorMDL__Release
	add r0, r4, #0x1cc
	ldr r1, =renderCoreSwapBuffer
	mov r7, #0
	str r7, [r1, #4]
	add r6, r0, #0x800
_02156744:
	mov r0, r6
	bl ReleasePaletteAnimator
	add r7, r7, #1
	cmp r7, #3
	add r6, r6, #0x20
	blt _02156744
	add r0, r4, #0x188
	add r6, r0, #0xc00
	mov r7, #0
_02156768:
	mov r0, r6
	bl ReleasePaletteAnimator
	add r7, r7, #1
	cmp r7, #4
	add r6, r6, #0x20
	blt _02156768
	add r0, r4, #0x208
	add r0, r0, #0xc00
	bl ReleasePaletteAnimator
	ldr r1, =Boss6Stage__Singleton
	mov r2, #0
	mov r0, r5
	str r2, [r1]
	bl GameObject__Destructor
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Draws the background on its screen and animates the sky and line palettes.
NONMATCH_FUNC void Boss6Stage__Draw(void)
{
#ifdef NON_MATCHING
    Boss6Stage *work = TaskGetWorkCurrent(Boss6Stage);

    if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW) != 0)
        return;

    if (SwapBuffer3D_GetPrimaryScreen() == SWAPBUFFER3D_PRIMARY_BOTTOM)
    {
        BossHelpers__RevertModifiedLights(&work->light);
        Boss6Stage__DrawStage(work);
        BossHelpers__ApplyModifiedLights(&work->light);
    }

    for (s32 i = 0; i < BOSS6_SKY_PALETTES; i++)
    {
        AnimatePalette(&work->aniSkyPalette[i]);
        DrawAnimatedPalette(&work->aniSkyPalette[i]);
    }
    AnimatePalette(work->aniLinePalette);
    DrawAnimatedPalette(work->aniLinePalette);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x20]
	tst r0, #0x20
	ldmneia sp!, {r4, r5, r6, pc}
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	bne _021567F0
	add r0, r4, #0x154
	add r0, r0, #0xc00
	bl BossHelpers__RevertModifiedLights
	mov r0, r4
	bl Boss6Stage__DrawStage
	add r0, r4, #0x154
	add r0, r0, #0xc00
	bl BossHelpers__ApplyModifiedLights
_021567F0:
	add r0, r4, #0x188
	add r6, r0, #0xc00
	mov r5, #0
_021567FC:
	mov r0, r6
	bl AnimatePalette
	mov r0, r6
	bl DrawAnimatedPalette
	add r5, r5, #1
	cmp r5, #4
	add r6, r6, #0x20
	blt _021567FC
	add r4, r4, #0x208
	add r0, r4, #0xc00
	bl AnimatePalette
	add r0, r4, #0xc00
	bl DrawAnimatedPalette
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// First frame: sets up the cameras, the sky, the player and the health bar.
NONMATCH_FUNC void Boss6Stage__StageState_Init(Boss6Stage *work)
{
#ifdef NON_MATCHING
    BossArena__SetType(BOSSARENA_TYPE_4);
    Boss6Stage__SetupMainCamera(work);
    Boss6Stage__SetupSubCamera(work);

    BossArenaCamera *camera = BossArena__GetCamera(BOSS6_CAMERA_MAIN);
    BossArena__UpdateTracker1TargetPos(camera);
    BossArena__ApplyAmplitudeXZTarget(camera);
    BossArena__ApplyAmplitudeYTarget(camera);
    BossArena__ApplyAngleTarget(camera);
    BossArena__DoProcess();
    BossArena__UpdateTracker1TargetPos(camera);
    BossArena__UpdateTracker0TargetPos(camera);

    camera = BossArena__GetCamera(BOSS6_CAMERA_SUB);
    BossArena__UpdateTracker1TargetPos(camera);
    BossArena__ApplyAmplitudeXZTarget(camera);
    BossArena__ApplyAmplitudeYTarget(camera);
    BossArena__ApplyAngleTarget(camera);
    BossArena__DoProcess();
    BossArena__UpdateTracker1TargetPos(camera);
    BossArena__UpdateTracker0TargetPos(camera);

    BossArena__SetBackgroundType(BOSSARENABACKGROUND_TYPE_2D);
    AnimatorMDL *background = BossArena__GetBackgroundAnimator();
    AnimatorMDL__Init(background, ANIMATOR_FLAG_NONE);
    AnimatorMDL__SetResource(background, (NNSG3dResFileHeader *)gBossAssetFileList[3].fileData, 0, FALSE, FALSE);
    BossHelpers__SetAnimation(background, B3D_ANIM_MAT_ANIM, work->assets.materialAnim, 0, NULL, TRUE);
    BossHelpers__SetAnimation(background, B3D_ANIM_TEX_ANIM, work->assets.textureAnim, 0, NULL, TRUE);
    background->work.scale.x = BOSS6_BACKGROUND_SCALE;
    background->work.scale.y = BOSS6_BACKGROUND_SCALE;
    background->work.scale.z = BOSS6_BACKGROUND_SCALE;

    CreateSwapBuffer3D();
    BossPlayerHelpers_Action_SetOnLandGround_Boss6(gPlayer);
    work->originalPlayerDraw = gPlayer->objWork.ppOut;
    gPlayer->objWork.ppOut   = Boss6Stage__PlayerDraw;
    UpdateBossHealthHUD(work->health);

    work->stageState = Boss6Stage__StageState_WaitTitleCard;
    work->started    = TRUE;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r4, r0
	mov r0, #4
	bl BossArena__SetType
	mov r0, r4
	bl Boss6Stage__SetupMainCamera
	mov r0, r4
	bl Boss6Stage__SetupSubCamera
	mov r0, #1
	bl BossArena__GetCamera
	mov r5, r0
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
	mov r5, r0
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
	mov r0, #1
	bl BossArena__SetBackgroundType
	bl BossArena__GetBackgroundAnimator
	mov r5, r0
	mov r1, #0
	bl AnimatorMDL__Init
	mov r2, #0
	str r2, [sp]
	mov r0, r5
	ldr r1, =gBossAssetFileList
	mov r3, r2
	ldr r1, [r1, #0x18]
	bl AnimatorMDL__SetResource
	mov r3, #0
	str r3, [sp]
	mov r1, #1
	str r1, [sp, #4]
	mov r0, r5
	ldr r2, [r4, #0x368]
	bl BossHelpers__SetAnimation
	mov r3, #0
	str r3, [sp]
	mov r0, #1
	str r0, [sp, #4]
	mov r0, r5
	mov r1, #3
	ldr r2, [r4, #0x36c]
	bl BossHelpers__SetAnimation
	ldr r0, =0x005DC000
	str r0, [r5, #0x18]
	str r0, [r5, #0x1c]
	str r0, [r5, #0x20]
	bl CreateSwapBuffer3D
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl BossPlayerHelpers_Action_SetOnLandGround_Boss6
	ldr r1, =gPlayer
	ldr r2, =Boss6Stage__PlayerDraw
	ldr r3, [r1, #0]
	add r0, r4, #0x300
	ldr r3, [r3, #0xfc]
	str r3, [r4, #0xd50]
	ldr r1, [r1, #0]
	str r2, [r1, #0xfc]
	ldrsh r0, [r0, #0x80]
	bl UpdateBossHealthHUD
	ldr r1, =Boss6Stage__StageState_WaitTitleCard
	mov r0, #1
	str r1, [r4, #0x37c]
	str r0, [r4, #0x384]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Waits for the title card to say GO before the fight starts.
NONMATCH_FUNC void Boss6Stage__StageState_WaitTitleCard(Boss6Stage *work)
{
#ifdef NON_MATCHING
    if (TitleCard__GetProgress() == TITLECARD_PROGRESS_SHOWING_GO_TEXT)
        work->isActive = TRUE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl TitleCard__GetProgress
	cmp r0, #5
	moveq r0, #1
	streq r0, [r4, #0x388]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}
