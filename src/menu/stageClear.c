#include <menu/stageClear.h>
#include <menu/menuHelpers.h>
#include <menu/timeAttackRankList.h>
#include <game/audio/audioSystem.h>
#include <game/audio/sysSound.h>
#include <game/file/archiveFile.h>
#include <game/game/gameState.h>
#include <game/graphics/background.h>
#include <game/graphics/drawFadeTask.h>
#include <game/graphics/drawState.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/screenShake.h>
#include <game/graphics/sprite.h>
#include <game/graphics/spriteUnknown.h>
#include <game/graphics/swapBuffer3D.h>
#include <game/graphics/vramSystem.h>
#include <game/input/padInput.h>
#include <game/input/touchInput.h>
#include <game/math/mtMath.h>
#include <game/object/objData.h>
#include <game/save/saveGame.h>
#include <game/stage/gameSystem.h>
#include <game/stage/stageAssets.h>
#include <game/system/allocator.h>
#include <game/system/sysEvent.h>
#include <game/system/task.h>
#include <game/text/fontFile.h>
#include <game/text/fontWindow.h>
#include <game/util/akUtil.h>
#include <game/util/confirmDialog.h>
#include <game/util/tweenTask.h>
#include <hub/dockCommon.h>

// The results shown after a stage: the player, the name of the stage, the score or the time with their bonuses, the
// rank and the material won. In the time attack, the new time among the best ones and the question about the replay

extern OBS_DATA_WORK gPlayerModelFile[CHARACTER_COUNT];
extern OBS_DATA_WORK gPlayerMainAnimationFile;

// --------------------
// CONSTANTS
// --------------------

#define DIGIT_COUNT    10
#define BONUS_COUNT    4 // ring, trick and time bonus, and one that is never drawn
#define BONUS_RING     0
#define BONUS_TRICK    1
#define BONUS_TIME     2
#define BONUS_EXTRA    3 // always 0
#define RECORD_COUNT   TIMEATTACKRANKLIST_RANK_COUNT
#define MATERIAL_COUNT 2 // the kinds that a stage can give
#define ORB_COUNT      5 // materials given, at most
#define RING_COUNT     3
#define SPARK_COUNT    20
#define SPARK_SHAPES   10

#define BUTTONS_CONFIRM (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y)


// the sounds of the sequence archive above
#define SFX_BONUS_ENTER 0
#define SFX_TOTAL_ENTER 1 // in the time attack also the sound of the rank
#define SFX_TOTAL_SHOWN 2 // in the time attack the sound while the rank is awaited
#define SFX_RANK        3
#define SFX_BURST       4
#define SFX_REWARD      5
#define SFX_VOICE_SONIC 6
#define SFX_VOICE_BLAZE 7

#define TRACK_FADE_TIME 12

#define FADE_IN_TIME   10
#define COUNT_DELAY    0x30 // frames before the random digits start to stop
#define COUNT_STEP     20   // frames for each digit
#define TOTAL_DIGITS   6
#define RANDOM_LIMIT   1000000
#define RANK_DELAY     30
#define RANK_WAIT      30
#define RANK_WAIT_TA   150
#define RANK_ZOOM_TIME 32
#define RANK_SCALE_MIN FLOAT_TO_FX32(1.0)
#define RANK_SCALE_MAX FLOAT_TO_FX32(1.5)

#define RANK_BOSS_S 50000
#define RANK_BOSS_A 40000
#define RANK_BOSS_B 20000
#define RANK_ACT_S  100000
#define RANK_ACT_A  80000
#define RANK_ACT_B  50000

#define RING_BONUS_MAX    5000
#define TRICK_BONUS_MAX   20000
#define TIME_BONUS_MAX    85000
#define TIME_BONUS_BOSS_MAX 45000
#define BONUS_STEP_COUNT  9
#define TIME_STEP_COUNT   8
#define FRAMES_PER_SECOND 60

#define NO_LEADERBOARD 14 //? what MenuHelpers__GetLeaderboardIDFromStageID gives for a stage without one

#define SCROLL_SPEED FLOAT_TO_FX32(1.5)

#define DIALOG_DELAY    30
#define DIALOG_MESSAGE  9
#define DIALOG_FRAME    2
#define DIALOG_PALETTE  7
#define DIALOG_Y        -16
#define DIALOG_SFX      5

#define LIST_DELAY      8
#define LIST_TIME       215
#define LIST_MARK_TIME  181

#define ORB_GATHER_STEP 10 // frames between one orb and the next
#define ORB_GATHER_TIME 40

#define SPARK_SPEED_MIN   0x800
#define SPARK_SPEED_RANGE 0x3800
#define SPARK_SCREEN_GAP  0x110 // the height of a screen and the space between both

#define VRAM_TILES_SRC    (HW_DB_BG_VRAM + 0x7000)
#define VRAM_TILES_DST    (HW_DB_BG_VRAM + 0x7800)
#define VRAM_TILES_SIZE   0x600
#define TILE_PALETTE_1    0x1000
#define VRAM_ROW_SRC      (HW_DB_BG_VRAM + 0x7DC0)
#define VRAM_ROW_SIZE     0x40
#define PALETTE_SIZE      0x20

// a sprite of the main engine, as the tallies and the rank set them up
#define STAGECLEAR_INIT_SPRITE(animator, file, anim, priority, order)                                                                                                  \
    AnimatorSprite__Init(animator, file, anim, ANIMATOR_FLAG_NONE, GRAPHICS_ENGINE_A, PIXEL_MODE_SPRITE,                                                              \
                         VRAMSystem__AllocSpriteVram(GRAPHICS_ENGINE_A, Sprite__GetSpriteSize2FromAnim(file, anim)), PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, priority, order)

// --------------------
// ENUMS
// --------------------

enum StageClearMode_
{
    CLEAR_MODE_ACT,
    CLEAR_MODE_BOSS,
    CLEAR_MODE_MISSION, // also the tutorial
    CLEAR_MODE_TA_ACT,
    CLEAR_MODE_TA_BOSS,
};

enum StageClearState_
{
    CLEAR_STATE_FADE_IN,
    CLEAR_STATE_SCORE,
    CLEAR_STATE_SCORE_SKIP,
    CLEAR_STATE_SCORE_DONE,
    CLEAR_STATE_RANK_SKIP,
    CLEAR_STATE_REWARD,
    CLEAR_STATE_REWARD_SKIP,
    CLEAR_STATE_WAIT_END,
    CLEAR_STATE_END,
};

// of StageClear__StageType
enum StageClearStageType_
{
    STAGE_TYPE_ACT1,
    STAGE_TYPE_ACT2,
    STAGE_TYPE_BOSS,
    STAGE_TYPE_FINAL_BOSS,
    STAGE_TYPE_TUTORIAL,
    STAGE_TYPE_OTHER, // missions
};

// what the time attack ends with, the parameter of StageClear__StartFadeOut
enum StageClearExit_
{
    CLEAR_EXIT_DEFAULT,
    CLEAR_EXIT_NEXT_1,
    CLEAR_EXIT_NEXT_2,
};

enum StageClearAnim_
{
    ANI_DIGIT,
    ANI_PLATE_SCORE = 10,
    ANI_PLATE_TOTAL,
    ANI_BAR,
    ANI_RANK_BORDER,
    ANI_ZONE_1 = 15, // + the zone's number
    ANI_FINAL_ZONE    = 18,
    ANI_OTHER_STAGE   = 19,
    ANI_RING_BONUS    = 23, // + the bonus
    ANI_TOTAL         = 27,
    ANI_RANK_S        = 28,
    ANI_RANK_A,
    ANI_RANK_B,
    ANI_RANK_C,
};

// of the time attack's sprites
enum StageClearTimeAnim_
{
    TIME_ANI_TIME,
    TIME_ANI_TOTAL,
    TIME_ANI_NO_RANK,
    TIME_ANI_DIGIT     = 7,
    TIME_ANI_SEPARATOR = 17,
};

enum StageClearRank_
{
    RANK_S,
    RANK_A,
    RANK_B,
    RANK_C,
};

// --------------------
// STRUCTS
// --------------------

typedef struct StageClearInfo_
{
    u8 zoneAct; // the zone in the low bits, the act in the high ones
    u8 recordStage;
} StageClearInfo;

typedef struct StageClearReward_
{
    u8 count; // materials given, 0 for as many as the rank says
    u8 material[MATERIAL_COUNT];
} StageClearReward;

typedef struct StageClearAssets_
{
    void *mdlPlayer;
    void *jntPlayer;
    void *drawState;
    void *archiveCommon;
    void *sprFix;
    void *bgBase;
    void *archiveTime;
    void *sprTime;
    void *sprTimeText; // in the player's language
    void *sprMenu;
    void *mpcMenu;
    void *archiveMaterial;
    void *sprMaterialIcon;
    void *sprMaterialName;
    void *sprGoalJewel;
    void *archiveMission;
    void *sprMission;
} StageClearAssets;

typedef struct StageClearPlayer_
{
    AnimatorMDL aniModel[2]; // Blaze has two
    Camera3D camera;
} StageClearPlayer;

typedef struct StageClearHeader_
{
    AnimatorSpriteDS aniBar;
    AnimatorSprite aniStage;
    AnimatorSprite aniName;
    fx32 scroll;
    BOOL scrollLooped;
    Task *moverStage;
    Task *moverName;
} StageClearHeader;

typedef struct StageClearBackground_
{
    BackgroundDS background;
    u16 lineScroll[HW_LCD_HEIGHT];
} StageClearBackground;

typedef struct StageClearScoreTally_
{
    s16 timer; // -1 until the total has come in
    NNSSndHandle *sndHandle;
    AnimatorSprite aniBonus[BONUS_COUNT];
    AnimatorSprite aniTotal;
    AnimatorSprite aniPlateBonus;
    AnimatorSprite aniPlateTotal;
    AnimatorSprite aniDigits[DIGIT_COUNT];
    Task *moverBonus[BONUS_COUNT];
    Task *moverTotal;
    u32 bonus[BONUS_COUNT]; // in the order of their texts
    u32 total;
    u32 randomNumber;
    u16 digitsShown;
    BOOL counting;
} StageClearScoreTally;

typedef struct StageClearTimeTally_
{
    s16 timer;
    AnimatorSprite aniText[2]; // the time and the total
    AnimatorSprite aniPlate[2];
    AnimatorSprite aniDigits[DIGIT_COUNT];
    AnimatorSprite aniSeparator[2];
    Task *mover[2];
    u32 time;
    s32 unused;
} StageClearTimeTally;

typedef struct StageClearRank_Work_
{
    AnimatorSprite aniRank;
    AnimatorSprite aniBorder;
    Vec2Fx16 pos;
    s32 timer;
    fx32 scale;
    s32 unused1;
    s32 unused2;
    BOOL visible;
    Task *taskDisplay;
    u16 record; // the place among the best times, from 1; 0 for none
    BOOL askSaveReplay;
    AnimatorSprite aniRecord;
    NNSSndHandle *sndHandle;
} StageClearRankWork;

typedef struct StageClearRing_
{
    AnimatorSprite animator;
    fx32 scale;
    fx32 scaleSpeed;
} StageClearRing;

typedef struct StageClearOrb_
{
    s16 x;
    s16 y;
    u16 angleX;
    u16 angleY;
    u16 speedX;
    u16 speedY;
    u8 radiusX;
    u8 radiusY;
} StageClearOrb;

typedef struct StageClearSpark_
{
    AnimatorSpriteDS animator;
    Vec2Fx32 pos;
    Vec2Fx32 speed;
    u8 delay; // frames until it starts again
    u8 repeats;
} StageClearSpark;

typedef struct StageClearSparks_
{
    StageClearSpark spark[SPARK_COUNT];
    BOOL active;
    Vec2Fx32 origin;
    s32 unused1;
    s32 unused2;
    Vec2Fx32 gravity;
} StageClearSparks;

typedef struct StageClearMaterial_
{
    AnimatorSpriteDS aniJewel;
    AnimatorSprite aniIcon[MATERIAL_COUNT];
    AnimatorSprite aniName[MATERIAL_COUNT];
    Vec2Fx16 pos[ORB_COUNT];
    Vec2Fx16 target[ORB_COUNT];
    StageClearRing ring[RING_COUNT];
    s32 ringWait;
    u16 count;
    u16 index[MATERIAL_COUNT];
    StageClearOrb orb[ORB_COUNT];
    StageClearSparks sparks;
    u16 timer;
} StageClearMaterial;

typedef struct StageClearRankList_
{
    Task *task;
    FontFile font;
    TimeAttackRankList list;
    u16 timer;
    Task *taskPrompt;
    ConfirmDialog dialog;
    FontWindow window;
} StageClearRankList;

typedef struct StageClearMission_
{
    s32 timer;
    AnimatorSprite aniText[2];
    Task *mover[2];
} StageClearMission;

typedef struct StageClear_
{
    s32 mode;
    s32 state;
    s32 character;
    StageClearAssets assets;
    StageClearPlayer player;
    StageClearHeader header;
    StageClearBackground background;
    union
    {
        StageClearScoreTally score;
        StageClearTimeTally time;
    } tally;
    StageClearRankWork rank;
    StageClearMaterial material;
    StageClearRankList rankList;
    StageClearMission mission;
    u16 timer;
    s32 sfxArc;
} StageClear;

typedef struct StageClearPrompt_
{
    s32 timer;
    ConfirmDialog *dialog;
    FontWindow *window;
    BOOL askSaveReplay;
} StageClearPrompt;

typedef struct StageClearMover_ StageClearMover;
typedef void (*StageClearMoverCallback)(StageClearMover *work, Task **task);

enum StageClearMoverType_
{
    MOVER_TYPE_S16 = 2,
    MOVER_TYPE_S32 = 4,
};

// a task that moves a number from a value to another, slowing down
struct StageClearMover_
{
    void *target;
    s16 type;
    s16 start;
    s16 end;
    u16 delay;
    s16 progress; // fx, 0 to 1
    s16 step;
    u16 power;
    StageClearMoverCallback callback;
    Task **userData;
};

// --------------------
// VARIABLES
// --------------------

static Task *StageClear__Singleton;

// the animation of each character's name
static const u16 StageClear__UIText__PlayerNameAnim[CHARACTER_COUNT] = { 14, 15 };

// the bonus of each step
static const u32 StageClear__ringBonusTable[10] = { 0, 1000, 1500, 2000, 2500, 3000, 3500, 4000, 4500, 5000 };

static const u32 StageClear__trickBonusTable[10] = { 0, 1000, 4000, 7000, 10000, 12000, 14000, 16000, 18000, 20000 };

static const u32 StageClear__timeBonusTable[9] = { 5000, 20000, 35000, 45000, 55000, 65000, 75000, 80000, 85000 };

static const u32 StageClear__bossTimeBonusTable[9] = { 10000, 15000, 20000, 25000, 30000, 34000, 38000, 42000, 45000 };

static const StageClearInfo StageClear__stageInfo[STAGE_COUNT] = {
    { 0x11, 0 },
    { 0x12, 1 },
    { 0x14, 22 },
    { 0x13, 2 },
    { 0x21, 3 },
    { 0x22, 4 },
    { 0x23, 5 },
    { 0x31, 6 },
    { 0x32, 7 },
    { 0x34, 23 },
    { 0x33, 8 },
    { 0x41, 9 },
    { 0x42, 10 },
    { 0x43, 11 },
    { 0x51, 12 },
    { 0x52, 13 },
    { 0x53, 14 },
    { 0x61, 15 },
    { 0x62, 16 },
    { 0x64, 24 },
    { 0x63, 17 },
    { 0x71, 18 },
    { 0x72, 19 },
    { 0x73, 20 },
    { 0x81, 21 },
    { 0x91, 25 },
    { 0x91, 26 },
    { 0x91, 27 },
    { 0xA1, 28 },
    { 0xA1, 29 },
    { 0xA1, 30 },
    { 0xA1, 31 },
    { 0xA1, 32 },
    { 0xA1, 33 },
    { 0xA1, 34 },
    { 0xA1, 35 },
    { 0xA1, 36 },
    { 0xA1, 37 },
    { 0xA1, 38 },
    { 0xA1, 39 },
    { 0xA1, 40 },
    { 0xA1, 41 },
    { 0xA1, 42 },
    { 0xA1, 43 },
    { 0xA1, 44 },
    { 0xA1, 45 },
};

static const StageClearReward StageClear__stageRewards[STAGE_COUNT] = {
    { 0, { 2, 2 } },
    { 0, { 2, 2 } },
    { 2, { 0, 1 } },
    { 0, { 2, 2 } },
    { 0, { 3, 3 } },
    { 0, { 3, 3 } },
    { 0, { 3, 3 } },
    { 0, { 4, 4 } },
    { 0, { 4, 4 } },
    { 2, { 0, 1 } },
    { 0, { 4, 4 } },
    { 0, { 5, 5 } },
    { 0, { 5, 5 } },
    { 0, { 5, 5 } },
    { 0, { 6, 6 } },
    { 0, { 6, 6 } },
    { 0, { 6, 6 } },
    { 0, { 7, 7 } },
    { 0, { 7, 7 } },
    { 2, { 0, 1 } },
    { 0, { 7, 7 } },
    { 0, { 8, 8 } },
    { 0, { 8, 8 } },
    { 0, { 8, 8 } },
    { 0, { 8, 8 } },
    { 2, { 0, 1 } },
    { 2, { 4, 4 } },
    { 2, { 0, 1 } },
    { 3, { 2, 0 } },
    { 3, { 2, 1 } },
    { 3, { 4, 0 } },
    { 3, { 3, 1 } },
    { 3, { 3, 0 } },
    { 3, { 4, 1 } },
    { 3, { 6, 0 } },
    { 3, { 6, 1 } },
    { 2, { 0, 1 } },
    { 3, { 5, 0 } },
    { 2, { 0, 1 } },
    { 0, { 0, 0 } },
    { 0, { 0, 0 } },
    { 0, { 0, 0 } },
    { 0, { 0, 0 } },
    { 0, { 0, 0 } },
    { 0, { 0, 0 } },
    { 0, { 0, 0 } },
};

// the rings that each step of the bonus needs, for each stage
static const u8 StageClear__ringBonusThresholds[STAGE_COUNT][BONUS_STEP_COUNT] = {
    { 1, 30, 40, 50, 60, 70, 80, 90, 100 },
    { 1, 30, 40, 50, 60, 70, 80, 90, 100 },
    { 1, 15, 20, 25, 30, 35, 40, 45, 50 },
    { 1, 5, 6, 7, 8, 9, 10, 11, 12 },
    { 1, 30, 40, 50, 60, 70, 80, 90, 100 },
    { 1, 30, 40, 50, 60, 70, 80, 90, 100 },
    { 1, 5, 6, 7, 8, 9, 10, 11, 12 },
    { 1, 30, 40, 50, 60, 70, 80, 90, 100 },
    { 1, 30, 40, 50, 60, 70, 80, 90, 100 },
    { 1, 5, 6, 7, 8, 9, 10, 11, 12 },
    { 1, 5, 6, 7, 8, 9, 10, 11, 12 },
    { 1, 30, 40, 50, 60, 70, 80, 90, 100 },
    { 1, 30, 40, 50, 60, 70, 80, 90, 100 },
    { 1, 2, 3, 4, 5, 6, 7, 8, 9 },
    { 1, 30, 40, 50, 60, 70, 80, 90, 100 },
    { 1, 30, 40, 50, 60, 70, 80, 90, 100 },
    { 1, 5, 6, 7, 8, 9, 10, 11, 12 },
    { 1, 30, 40, 50, 60, 70, 80, 90, 100 },
    { 1, 30, 40, 50, 60, 70, 80, 90, 100 },
    { 1, 5, 6, 7, 8, 9, 10, 11, 12 },
    { 1, 5, 6, 7, 8, 9, 10, 11, 12 },
    { 1, 30, 40, 50, 60, 70, 80, 90, 100 },
    { 1, 30, 40, 50, 60, 70, 80, 90, 100 },
    { 1, 5, 6, 7, 8, 9, 10, 11, 12 },
    { 1, 5, 6, 7, 8, 9, 10, 11, 12 },
    { 1, 10, 20, 30, 40, 50, 60, 70, 80 },
    { 1, 10, 20, 30, 40, 50, 60, 70, 80 },
    { 1, 5, 6, 7, 8, 9, 10, 11, 12 },
    { 1, 30, 40, 50, 60, 70, 80, 90, 100 },
    { 1, 5, 10, 20, 30, 40, 50, 60, 70 },
    { 1, 5, 10, 20, 30, 40, 50, 60, 70 },
    { 1, 2, 3, 5, 10, 20, 30, 40, 50 },
    { 1, 5, 10, 20, 30, 40, 50, 60, 70 },
    { 1, 2, 3, 4, 5, 10, 20, 30, 40 },
    { 1, 2, 3, 4, 5, 10, 20, 30, 40 },
    { 1, 10, 20, 30, 40, 50, 60, 70, 80 },
    { 1, 2, 5, 10, 20, 30, 40, 50, 60 },
    { 1, 5, 6, 7, 8, 9, 10, 11, 12 },
    { 1, 30, 40, 50, 60, 70, 80, 90, 100 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

// seconds, for each stage
static const u16 StageClear__timeBonusThresholds[STAGE_COUNT][TIME_STEP_COUNT] = {
    { 130, 120, 110, 100, 90, 80, 70, 60 },
    { 130, 120, 110, 100, 90, 80, 70, 60 },
    { 190, 180, 170, 160, 150, 140, 130, 120 },
    { 160, 150, 140, 130, 120, 110, 100, 90 },
    { 150, 140, 130, 120, 110, 100, 90, 80 },
    { 150, 140, 130, 120, 110, 100, 90, 80 },
    { 160, 150, 140, 130, 120, 110, 100, 90 },
    { 160, 150, 140, 130, 120, 110, 100, 90 },
    { 190, 180, 170, 160, 150, 140, 130, 120 },
    { 60, 55, 50, 45, 40, 35, 30, 25 },
    { 170, 160, 150, 140, 130, 120, 110, 100 },
    { 170, 160, 150, 140, 130, 120, 110, 100 },
    { 170, 160, 150, 140, 130, 120, 110, 100 },
    { 170, 160, 150, 140, 130, 120, 110, 100 },
    { 150, 140, 130, 120, 110, 100, 90, 80 },
    { 170, 160, 150, 140, 130, 120, 110, 100 },
    { 200, 190, 180, 170, 160, 150, 140, 130 },
    { 190, 180, 170, 160, 150, 140, 130, 120 },
    { 190, 180, 170, 160, 150, 140, 130, 120 },
    { 60, 55, 50, 45, 40, 35, 30, 25 },
    { 200, 190, 180, 170, 160, 150, 140, 130 },
    { 190, 180, 170, 160, 150, 140, 130, 120 },
    { 220, 210, 200, 190, 180, 170, 160, 150 },
    { 250, 240, 230, 220, 210, 200, 190, 180 },
    { 440, 420, 400, 380, 360, 340, 320, 300 },
    { 70, 65, 60, 55, 50, 45, 40, 35 },
    { 85, 80, 75, 70, 65, 60, 55, 50 },
    { 60, 55, 50, 45, 40, 35, 30, 25 },
    { 80, 75, 70, 65, 60, 55, 50, 45 },
    { 65, 60, 55, 50, 45, 40, 35, 30 },
    { 140, 130, 120, 110, 100, 90, 80, 70 },
    { 50, 45, 40, 35, 30, 25, 20, 15 },
    { 75, 70, 65, 60, 55, 50, 45, 40 },
    { 70, 65, 60, 55, 50, 45, 40, 35 },
    { 65, 60, 55, 50, 45, 40, 35, 30 },
    { 75, 70, 65, 60, 55, 50, 45, 40 },
    { 70, 65, 60, 55, 50, 45, 40, 35 },
    { 65, 60, 55, 50, 45, 40, 35, 30 },
    { 130, 120, 110, 100, 90, 80, 70, 60 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const u16 StageClear__trickBonusThresholds[STAGE_COUNT][BONUS_STEP_COUNT] = {
    { 1, 5000, 10000, 15000, 20000, 25000, 30000, 35000, 40000 },
    { 1, 5000, 10000, 15000, 20000, 25000, 30000, 35000, 40000 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 1, 500, 1000, 5000, 10000, 15000, 20000, 25000, 30000 },
    { 1, 5000, 10000, 15000, 20000, 25000, 30000, 35000, 40000 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 1, 500, 1000, 5000, 10000, 15000, 20000, 25000, 30000 },
    { 1, 500, 1000, 5000, 10000, 15000, 20000, 25000, 30000 },
    { 1, 300, 500, 1000, 2000, 4000, 6000, 8000, 10000 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 1, 5000, 10000, 15000, 20000, 25000, 30000, 35000, 40000 },
    { 1, 5000, 10000, 15000, 20000, 25000, 30000, 35000, 40000 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 1, 5000, 10000, 15000, 20000, 25000, 30000, 35000, 40000 },
    { 1, 5000, 10000, 15000, 20000, 25000, 30000, 35000, 40000 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 1, 500, 1000, 5000, 10000, 15000, 20000, 25000, 30000 },
    { 1, 500, 1000, 5000, 10000, 15000, 20000, 25000, 30000 },
    { 1, 300, 500, 1000, 2000, 4000, 6000, 8000, 10000 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 1, 500, 1000, 5000, 10000, 15000, 20000, 25000, 30000 },
    { 1, 500, 1000, 5000, 10000, 15000, 20000, 25000, 30000 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 1, 500, 1000, 2000, 4000, 6000, 8000, 10000, 12000 },
    { 1, 500, 2000, 5000, 8000, 11000, 14000, 17000, 20000 },
    { 1, 500, 1000, 2000, 4000, 6000, 8000, 10000, 12000 },
    { 1, 500, 1000, 5000, 10000, 15000, 20000, 25000, 30000 },
    { 1, 500, 1000, 5000, 10000, 15000, 20000, 25000, 30000 },
    { 1, 500, 1000, 2000, 4000, 6000, 8000, 10000, 12000 },
    { 1, 100, 300, 500, 1000, 2000, 3000, 4000, 5000 },
    { 1, 500, 1000, 5000, 10000, 15000, 20000, 25000, 30000 },
    { 1, 100, 300, 500, 1000, 2000, 3000, 4000, 5000 },
    { 1, 300, 500, 1000, 2000, 4000, 6000, 8000, 10000 },
    { 1, 500, 1000, 5000, 10000, 15000, 20000, 25000, 30000 },
    { 1, 300, 500, 1000, 2000, 4000, 6000, 8000, 10000 },
    { 1, 500, 2000, 5000, 8000, 11000, 14000, 17000, 20000 },
    { 1, 5000, 10000, 15000, 20000, 25000, 30000, 35000, 40000 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

// StageClearStageType_ of each stage
static const u8 StageClear__StageType[] = {
    0, 1, 4, 2, 0, 1, 2, 0, 1, 5, 2, 0, 1, 2, 0, 1,
    2, 0, 1, 5, 2, 0, 1, 2, 3, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 0, 0,
};

// --------------------
// FUNCTION DECLS
// --------------------

static void StageClear__Destructor(Task *task);
static void StageClear__InitComponents(Task *task);
static void StageClear__Destroy(Task *task);
static void StageClear__InitDisplay(void);
static void StageClear__StartFadeOut(s32 exit);
static void StageClear__LoadAssets(StageClear *work);
static void StageClear__ReleaseAssets(StageClear *work);
static void StageClearPlayer__Create(StageClear *work);
static void StageClearPlayer__Destroy(StageClear *work);
static void StageClearPlayer__SkipPose(StageClear *work);
static void StageClearPlayer__SetAnimFrame(AnimatorMDL *model, fx32 frame);
static void StageClearHeader__Create(StageClear *work);
static void StageClearHeader__Destroy(StageClear *work);
static void StageClearStageScoreTally__Create(StageClear *work);
static void StageClearStageScoreTally__Destroy(StageClear *work);
static void StageClearStageScoreTally__Skip(StageClear *work);
static void StageClearStageScoreTally__Destructor(Task *task);
static void StageClearTAScoreTally__Create(StageClear *work);
static void StageClearTAScoreTally__Destroy(StageClear *work);
static void StageClearTAScoreTally__Skip(StageClear *work);
static void StageClearStageScoreTally__MoverCallback_Total(StageClearMover *mover, Task **task);
static void StageClearStageRank__Create(StageClear *work);
static void StageClearStageRank__Destroy(StageClear *work);
static void StageClearTARank__Create(StageClear *work);
static void StageClearTARank__Destroy(StageClear *work);
static void StageClearStageRank__Destructor(Task *task);
static void StageClear__PlayRankVoiceClip(StageClear *work);
static void StageClear__PlayRankGetSfx(StageClear *work);
static s32 StageClear__GetRankAnim(void);
static void StageClearBackground__Init(StageClear *work);
static void StageClearBackground__Destroy(StageClear *work);
static void StageClearMaterialReward__Create(StageClear *work);
static void StageClearMaterialReward__Destroy(StageClear *work);
static void StageClearMaterialReward__Burst(StageClear *work);
static void StageClearMaterialOrbit__Create(StageClearMaterial *material);
static void StageClearMaterialReward__StartRings(StageClearMaterial *material);
static s32 StageClear__GetMaterialAnim(u32 id);
static u16 StageClear__GetMaterialCount(void);
static void StageClear__GiveMaterial(u32 icon, s32 amount);
static void StageClearTimeAttackRankList__Create(StageClear *work);
static void StageClearTimeAttackRankList__Destroy(StageClear *work);
static void StageClearReplayPrompt__LoadAssets(StageClear *work);
static void StageClearReplayPrompt__ReleaseAssets(StageClear *work);
static void StageClearReplayPrompt__Create(StageClear *work);
static u8 StageClear__GetTimeAttackStageID(void);
static s32 StageClear__GetLeaderboardID(void);
static void StageClear__DrawNumber(AnimatorSprite *aniDigits, s16 x, s16 y, u16 spacing, u16 digitCount, BOOL showAll, u32 number);
static void StageClear__DrawTime(AnimatorSprite *aniDigits, AnimatorSprite *aniSeparator, s16 x, s16 y, u16 spacing, u32 time);
static Task *StageClearMover__Create(void *target, s16 type, s16 start, s16 end, u16 delay, s16 step, u16 power, StageClearMoverCallback callback, Task **userData);
static void StageClearMover__Destructor(Task *task);
static void StageClearHeader__MoverCallback(StageClearMover *mover, Task **task);
static void StageClearStageScoreTally__MoverCallback_Bonus(StageClearMover *mover, Task **task);
static s32 StageClear__EaseInOut(s32 start, s32 end, s16 t, s32 power);
static void StageClearSparks__Create(StageClearSparks *sparks, void *file);
static void StageClearSparks__Release(StageClearSparks *sparks);
static void StageClearSparks__Start(StageClearSparks *sparks);
static void StageClearSparks__Stop(StageClearSparks *sparks);
static void StageClearSparks__Process(StageClearSparks *sparks);
static void StageClearSparks__Draw(StageClearSparks *sparks);
static u32 StageClear__GetTrickBonus(s32 stage, u32 trickBonus);
static u32 StageClear__GetTimeBonus(s32 stage, u32 time);
static u32 StageClear__GetRingBonus(s32 stage, u32 rings);
static BOOL StageClear__IsTimeAttack(void);
static void StageClearMissionClearText__Create(StageClear *work);
static void StageClearMissionClearText__Destroy(StageClear *work);
static void StageClearMissionClearText__Skip(StageClear *work);
static void StageClearMissionClearText__Destructor(Task *task);
static BOOL StageClear__IsMissionMode(void);
static void StageClear__Main(void);
static void StageClear__Main_FadeOut(void);
static void StageClearPlayer__Main1(void);
static void StageClearPlayer__Main2(void);
static void StageClearHeader__Main1(void);
static void StageClearHeader__Main2(void);
static void StageClearStageScoreTally__Main1(void);
static void StageClearStageScoreTally__Main2(void);
static void StageClearStageScoreTally__Main3(void);
static void StageClearStageScoreTally__Main4(void);
static void StageClearStageRank__Main(void);
static void StageClearStageRank__Main_Invisible(void);
static void StageClearStageRank__Main_Appearing(void);
static void StageClearStageRank__Main_Shaking(void);
static void StageClearRankDisplay__Main_Appear(void);
static void StageClearRankDisplay__Main_Idle(void);
static void StageClearMaterialReward__Main_Init(void);
static void StageClearMaterialReward__Main_JewelSpin(void);
static void StageClearMaterialReward__Main_JewelGather(void);
static void StageClearMaterialReward__Main_JewelHold(void);
static void StageClearMaterialReward__Main_WaitRings(void);
static void StageClearMaterialReward__Main_Rings(void);
static void StageClearMaterialOrbit__Main(void);
static void StageClearMaterialReward__Main_Sparks(void);
static void StageClearMaterialReward__Main_Draw(void);
static void StageClearTimeAttackRankList__Main(void);
static void StageClearTimeAttackRankList__Main_Wait(void);
static void StageClearTimeAttackRankList__Main_Mark(void);
static void StageClearReplayPrompt__Main(void);
static void StageClearReplayPrompt__Main_Selecting(void);
static void StageClearMissionClearText__Main1(void);
static void StageClearMissionClearText__Main_Wait(void);
static void StageClearMissionClearText__Main2(void);
static void StageClearMover__Main(void);

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
// Creates the results screen
NONMATCH_FUNC void StageClear__Create(void)
{
#ifdef NON_MATCHING
    RenderCore_StopDMA(0);
    RenderCore_StopDMA(1);
    StageClear__InitDisplay();

    StageClear__Singleton = TaskCreate(StageClear__Main, StageClear__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 1, TASK_GROUP(0), StageClear);
    StageClear__InitComponents(StageClear__Singleton);
#else
    // clang-format off
	push {lr}
	sub sp, #0xc
	mov r0, #0
	bl RenderCore_StopDMA
	mov r0, #1
	bl RenderCore_StopDMA
	bl StageClear__InitDisplay
	mov r0, #1
	str r0, [sp]
	mov r2, #0
	mov r0, #0xb3
	str r2, [sp, #4]
	lsl r0, r0, #6
	str r0, [sp, #8]
	ldr r0, =StageClear__Main
	ldr r1, =StageClear__Destructor
	mov r3, r2
	bl TaskCreate_
	ldr r1, =StageClear__Singleton
	str r0, [r1]
	bl StageClear__InitComponents
	add sp, #0xc
	pop {pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Forgets the task
NONMATCH_FUNC void StageClear__Destructor(Task *task)
{
#ifdef NON_MATCHING
    StageClear__Singleton = NULL;
#else
    // clang-format off
	ldr r0, =StageClear__Singleton
	mov r1, #0
	str r1, [r0]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Chooses the mode and its music, and creates everything on the screen
NONMATCH_FUNC void StageClear__InitComponents(Task *task)
{
#ifdef NON_MATCHING
    StageClear *work = TaskGetWork(task, StageClear);
    MIi_CpuClear16(0, work, sizeof(*work));

    s16 brightness = renderCoreGFXControlA.brightness;
    if (brightness != 0)
        CreateDrawFadeTask(brightness < 0 ? DRAW_FADE_TASK_FLAG_FADE_TO_BLACK : DRAW_FADE_TASK_FLAG_FADE_TO_BLACK | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS, FLOAT_TO_FX32(1.0));
    else
        CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_FADE_TO_BLACK, FLOAT_TO_FX32(1.0));

    switch (StageClear__StageType[gameState.stageID])
    {
        case STAGE_TYPE_ACT1:
        case STAGE_TYPE_ACT2:
        case STAGE_TYPE_OTHER:
            if (StageClear__IsTimeAttack())
            {
                work->mode   = CLEAR_MODE_TA_ACT;
                work->sfxArc = SND_SYS_SEQARC_ARC_TA_CLEAR;
                LoadSysSound(SYSSOUND_GROUP_TA_CLEAR);
                PlaySysTrack(SND_SYS_SEQ_SEQ_ACT_CLEAR_T, TRUE);
            }
            else
            {
                work->mode   = CLEAR_MODE_ACT;
                work->sfxArc = SND_SYS_SEQARC_ARC_CLEAR;
                LoadSysSound(SYSSOUND_GROUP_CLEAR);
                PlaySysTrack(SND_SYS_SEQ_SEQ_ACT_CLEAR, TRUE);
            }
            break;

        case STAGE_TYPE_BOSS:
            if (StageClear__IsTimeAttack())
            {
                work->mode   = CLEAR_MODE_TA_BOSS;
                work->sfxArc = SND_SYS_SEQARC_ARC_TA_CLEAR_B;
                LoadSysSound(SYSSOUND_GROUP_TA_CLEAR_B);
                PlaySysTrack(SND_SYS_SEQ_SEQ_BOSS_CLEAR_S, TRUE);
            }
            else
            {
                work->mode   = CLEAR_MODE_BOSS;
                work->sfxArc = SND_SYS_SEQARC_ARC_CLEAR_B;
                LoadSysSound(SYSSOUND_GROUP_CLEAR_B);
                PlaySysTrack(SND_SYS_SEQ_SEQ_BOSS_CLEAR, TRUE);
            }
            break;

        case STAGE_TYPE_FINAL_BOSS:
            if (StageClear__IsTimeAttack())
            {
                work->mode   = CLEAR_MODE_TA_BOSS;
                work->sfxArc = SND_SYS_SEQARC_ARC_TA_CLEAR_B;
                LoadSysSound(SYSSOUND_GROUP_TA_CLEAR_B);
                PlaySysTrack(SND_SYS_SEQ_SEQ_BOSS_CLEAR_S, TRUE);
            }
            else
            {
                work->mode   = CLEAR_MODE_BOSS;
                work->sfxArc = SND_SYS_SEQARC_ARC_CLEAR_F;
                LoadSysSound(SYSSOUND_GROUP_CLEAR_F);
                PlaySysTrack(SND_SYS_SEQ_SEQ_FINAL_CLEAR, TRUE);
            }
            break;

        case STAGE_TYPE_TUTORIAL:
            work->mode   = CLEAR_MODE_MISSION;
            work->sfxArc = SND_SYS_SEQARC_ARC_CLEAR;
            LoadSysSound(SYSSOUND_GROUP_CLEAR);
            PlaySysTrack(SND_SYS_SEQ_SEQ_ACT_CLEAR, TRUE);
            break;
    }

    if (StageClear__IsMissionMode())
        work->mode = CLEAR_MODE_MISSION;

    work->character = gameState.characterID[0];

    StageClear__LoadAssets(work);
    StageClearBackground__Init(work);
    StageClearPlayer__Create(work);
    StageClearHeader__Create(work);

    if (StageClear__IsTimeAttack())
    {
        StageClearTimeAttackRankList__Create(work);
        StageClearReplayPrompt__LoadAssets(work);
    }

    if (!StageClear__IsTimeAttack())
    {
        if (work->mode != CLEAR_MODE_MISSION)
        {
            StageClearStageScoreTally__Create(work);
            StageClearStageRank__Create(work);
        }
        else
        {
            StageClearMissionClearText__Create(work);
        }
    }
    else
    {
        StageClearTAScoreTally__Create(work);
        StageClearTARank__Create(work);
    }

    if (!StageClear__IsTimeAttack() && !StageClear__IsMissionMode())
        StageClearMaterialReward__Create(work);

    ResetTouchInput();
#else
    // clang-format off
	push {r3, r4, r5, lr}
	bl GetTaskWork_
	mov r4, r0
	mov r2, #0xb3
	mov r0, #0
	mov r1, r4
	lsl r2, r2, #6
	ldr r5, =gameState
	bl MIi_CpuClear16
	ldr r1, =renderCoreGFXControlA+0x00000040
	mov r0, #0x18
	ldrsh r0, [r1, r0]
	cmp r0, #0
	beq _02156C12
	bge _02156C02
	mov r0, #2
	b _02156C04
_02156C02:
	mov r0, #3
_02156C04:
	lsl r0, r0, #0x10
	mov r1, #1
	lsr r0, r0, #0x10
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	b _02156C1A
_02156C12:
	mov r0, #2
	lsl r1, r0, #0xb
	bl CreateDrawFadeTask
_02156C1A:
	ldrh r1, [r5, #0x28]
	ldr r0, =StageClear__StageType
	ldrb r0, [r0, r1]
	cmp r0, #5
	bhi _02156D0E
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02156C30:
	.hword _02156C3C - _02156C30 - 2
	.hword _02156C3C - _02156C30 - 2
	.hword _02156C7A - _02156C30 - 2
	.hword _02156CB8 - _02156C30 - 2
	.hword _02156CF6 - _02156C30 - 2
	.hword _02156C3C - _02156C30 - 2
_02156C3C:
	ldr r0, [r4, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	beq _02156C60
	mov r0, #3
	str r0, [r4]
	ldr r0, =0x00002CBC
	mov r1, #7
	str r1, [r4, r0]
	mov r0, #0x10
	bl LoadSysSound
	mov r0, #9
	mov r1, #1
	bl PlaySysTrack
	b _02156D0E
_02156C60:
	mov r0, #0
	str r0, [r4]
	ldr r0, =0x00002CBC
	mov r1, #3
	str r1, [r4, r0]
	mov r0, #0xc
	bl LoadSysSound
	mov r0, #8
	mov r1, #1
	bl PlaySysTrack
	b _02156D0E
_02156C7A:
	ldr r0, [r4, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	beq _02156C9E
	mov r0, #4
	str r0, [r4]
	ldr r0, =0x00002CBC
	mov r1, #8
	str r1, [r4, r0]
	mov r0, #0x11
	bl LoadSysSound
	mov r0, #0xb
	mov r1, #1
	bl PlaySysTrack
	b _02156D0E
_02156C9E:
	mov r0, #1
	str r0, [r4]
	ldr r0, =0x00002CBC
	mov r1, #4
	str r1, [r4, r0]
	mov r0, #0xd
	bl LoadSysSound
	mov r0, #0xa
	mov r1, #1
	bl PlaySysTrack
	b _02156D0E
_02156CB8:
	ldr r0, [r4, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	beq _02156CDC
	mov r0, #4
	str r0, [r4]
	ldr r0, =0x00002CBC
	mov r1, #8
	str r1, [r4, r0]
	mov r0, #0x11
	bl LoadSysSound
	mov r0, #0xb
	mov r1, #1
	bl PlaySysTrack
	b _02156D0E
_02156CDC:
	mov r0, #1
	str r0, [r4]
	ldr r0, =0x00002CBC
	mov r1, #5
	str r1, [r4, r0]
	mov r0, #0xe
	bl LoadSysSound
	mov r0, #0xc
	mov r1, #1
	bl PlaySysTrack
	b _02156D0E
_02156CF6:
	mov r0, #2
	str r0, [r4]
	ldr r0, =0x00002CBC
	mov r1, #3
	str r1, [r4, r0]
	mov r0, #0xc
	bl LoadSysSound
	mov r0, #8
	mov r1, #1
	bl PlaySysTrack
_02156D0E:
	ldr r0, [r4, #0]
	bl StageClear__IsMissionMode
	cmp r0, #0
	beq _02156D1C
	mov r0, #2
	str r0, [r4]
_02156D1C:
	ldr r0, [r5, #4]
	str r0, [r4, #8]
	mov r0, r4
	bl StageClear__LoadAssets
	mov r0, r4
	bl StageClearBackground__Init
	mov r0, r4
	bl StageClearPlayer__Create
	mov r0, r4
	bl StageClearHeader__Create
	ldr r0, [r4, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	beq _02156D4E
	mov r0, r4
	bl StageClearTimeAttackRankList__Create
	mov r0, r4
	bl StageClearReplayPrompt__LoadAssets
_02156D4E:
	ldr r0, [r4, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	bne _02156D74
	ldr r0, [r4, #0]
	cmp r0, #2
	beq _02156D6C
	mov r0, r4
	bl StageClearStageScoreTally__Create
	mov r0, r4
	bl StageClearStageRank__Create
	b _02156D80
_02156D6C:
	mov r0, r4
	bl StageClearMissionClearText__Create
	b _02156D80
_02156D74:
	mov r0, r4
	bl StageClearTAScoreTally__Create
	mov r0, r4
	bl StageClearTARank__Create
_02156D80:
	ldr r0, [r4, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	bne _02156D9A
	ldr r0, [r4, #0]
	bl StageClear__IsMissionMode
	cmp r0, #0
	bne _02156D9A
	mov r0, r4
	bl StageClearMaterialReward__Create
_02156D9A:
	bl ResetTouchInput
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases everything on the screen
NONMATCH_FUNC void StageClear__Destroy(Task *task)
{
#ifdef NON_MATCHING
    StageClear *work = TaskGetWork(task, StageClear);

    ReleaseTouchInput();

    if (StageClear__IsTimeAttack())
    {
        StageClearTimeAttackRankList__Destroy(work);
        StageClearReplayPrompt__ReleaseAssets(work);
    }

    if (!StageClear__IsTimeAttack())
        StageClearMaterialReward__Destroy(work);

    if (!StageClear__IsTimeAttack())
    {
        if (work->mode != CLEAR_MODE_MISSION)
        {
            StageClearStageRank__Destroy(work);
            StageClearStageScoreTally__Destroy(work);
        }
        else
        {
            StageClearMissionClearText__Destroy(work);
        }
    }
    else
    {
        StageClearTARank__Destroy(work);
        StageClearTAScoreTally__Destroy(work);
    }

    StageClearHeader__Destroy(work);
    StageClearPlayer__Destroy(work);
    StageClearBackground__Destroy(work);
    StageClear__ReleaseAssets(work);
    ReleaseSysSound();
#else
    // clang-format off
	push {r4, lr}
	bl GetTaskWork_
	mov r4, r0
	bl ReleaseTouchInput
	ldr r0, [r4, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	beq _02156DD2
	mov r0, r4
	bl StageClearTimeAttackRankList__Destroy
	mov r0, r4
	bl StageClearReplayPrompt__ReleaseAssets
_02156DD2:
	ldr r0, [r4, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	bne _02156DE2
	mov r0, r4
	bl StageClearMaterialReward__Destroy
_02156DE2:
	ldr r0, [r4, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	bne _02156E08
	ldr r0, [r4, #0]
	cmp r0, #2
	beq _02156E00
	mov r0, r4
	bl StageClearStageRank__Destroy
	mov r0, r4
	bl StageClearStageScoreTally__Destroy
	b _02156E14
_02156E00:
	mov r0, r4
	bl StageClearMissionClearText__Destroy
	b _02156E14
_02156E08:
	mov r0, r4
	bl StageClearTARank__Destroy
	mov r0, r4
	bl StageClearTAScoreTally__Destroy
_02156E14:
	mov r0, r4
	bl StageClearHeader__Destroy
	mov r0, r4
	bl StageClearPlayer__Destroy
	mov r0, r4
	bl StageClearBackground__Destroy
	mov r0, r4
	bl StageClear__ReleaseAssets
	bl ReleaseSysSound
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Shows the layers of the screen on both engines
NONMATCH_FUNC void StageClear__InitDisplay(void)
{
#ifdef NON_MATCHING
    renderCurrentDisplay = GX_DISP_SELECT_SUB_MAIN;

    GX_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_OBJ);
    GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_OBJ);
#else
    // clang-format off
	mov r2, #1
	ldr r0, =renderCurrentDisplay
	mov r1, #0
	str r1, [r0]
	lsl r2, r2, #0x1a
	ldr r1, [r2, #0]
	ldr r0, =0xFFFFE0FF
	mov r3, r1
	mov r1, #0x13
	and r3, r0
	lsl r1, r1, #8
	orr r3, r1
	str r3, [r2]
	ldr r3, =0x04001000
	ldr r2, [r3, #0]
	and r0, r2
	orr r0, r1
	str r0, [r3]
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Starts to leave the screen, to wherever the stage and the mode lead
NONMATCH_FUNC void StageClear__StartFadeOut(s32 exit)
{
#ifdef NON_MATCHING
    StageClear *work = TaskGetWork(StageClear__Singleton, StageClear);

    work->state = CLEAR_STATE_END;

    if (StageClear__IsMissionMode())
    {
        gameState.talk.state.hubStartAction = HUB_STARTACTION_RESUME_MISSIONLIST_TALK;
        CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FLOAT_TO_FX32(1.0));
        RequestNewSysEventChange(SYSEVENT_RETURN_TO_HUB);
    }
    else if (StageClear__IsTimeAttack())
    {
        switch (exit)
        {
            case CLEAR_EXIT_NEXT_1:
                CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FLOAT_TO_FX32(1.0));
                break;

            case CLEAR_EXIT_NEXT_2:
                CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FLOAT_TO_FX32(1.0));
                break;

            default:
                gameState.talk.state.hubStartAction = HUB_STARTACTION_RESUME_HUB;
                CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS, FLOAT_TO_FX32(1.0));
                break;
        }

        RequestSysEventChange((s16)exit);
    }
    else
    {
        switch (StageClear__StageType[gameState.stageID])
        {
            case STAGE_TYPE_ACT1:
                SaveGame__SetProgressType(SAVE_PROGRESSTYPE_STAGE_CLEAR);
                CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS, FLOAT_TO_FX32(1.0));
                RequestNewSysEventChange(SYSEVENT_UPDATE_PROGRESS);
                break;

            case STAGE_TYPE_ACT2:
            case STAGE_TYPE_BOSS:
            case STAGE_TYPE_FINAL_BOSS:
            case STAGE_TYPE_OTHER:
                SaveGame__SetProgressType(SAVE_PROGRESSTYPE_STAGE_CLEAR);
                CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FLOAT_TO_FX32(1.0));
                RequestNewSysEventChange(SYSEVENT_UPDATE_PROGRESS);
                break;

            case STAGE_TYPE_TUTORIAL:
                SaveGame__SetProgressType(0);
                CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FLOAT_TO_FX32(1.0));
                RequestNewSysEventChange(SYSEVENT_UPDATE_PROGRESS);
                break;

            default:
                RequestNewSysEventChange(SYSEVENT_UPDATE_PROGRESS);
                break;
        }
    }

    FadeSysTrack(TRACK_FADE_TIME);
    SetTaskMainEvent(StageClear__Singleton, StageClear__Main_FadeOut);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r4, r0
	ldr r0, =StageClear__Singleton
	ldr r6, =gameState
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r5, r0
	mov r0, #8
	str r0, [r5, #4]
	ldr r0, [r5, #0]
	bl StageClear__IsMissionMode
	cmp r0, #0
	beq _02156E9C
	ldr r0, =gameState+0x000000C0
	mov r1, #5
	strb r1, [r0, #0x1c]
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
	mov r0, #0x1c
	bl RequestNewSysEventChange
	b _02156F8A
_02156E9C:
	ldr r0, [r5, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	beq _02156EDC
	cmp r4, #1
	beq _02156EB0
	cmp r4, #2
	beq _02156EBA
	b _02156EC4
_02156EB0:
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
	b _02156ED2
_02156EBA:
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
	b _02156ED2
_02156EC4:
	ldr r0, =gameState+0x000000C0
	mov r1, #1
	strb r1, [r0, #0x1c]
	mov r0, #5
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
_02156ED2:
	lsl r0, r4, #0x10
	asr r0, r0, #0x10
	bl RequestSysEventChange
	b _02156F8A
_02156EDC:
	ldrh r1, [r6, #0x28]
	ldr r0, =StageClear__StageType
	ldrb r0, [r0, r1]
	cmp r0, #5
	bhi _02156F84
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02156EF2:
	.hword _02156EFE - _02156EF2 - 2
	.hword _02156F16 - _02156EF2 - 2
	.hword _02156F2C - _02156EF2 - 2
	.hword _02156F42 - _02156EF2 - 2
	.hword _02156F6E - _02156EF2 - 2
	.hword _02156F58 - _02156EF2 - 2
_02156EFE:
	mov r0, #5
	bl SaveGame__SetProgressType
	mov r1, #1
	mov r0, #5
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	mov r0, #0x28
	bl RequestNewSysEventChange
	b _02156F8A
_02156F16:
	mov r0, #5
	bl SaveGame__SetProgressType
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
	mov r0, #0x28
	bl RequestNewSysEventChange
	b _02156F8A
_02156F2C:
	mov r0, #5
	bl SaveGame__SetProgressType
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
	mov r0, #0x28
	bl RequestNewSysEventChange
	b _02156F8A
_02156F42:
	mov r0, #5
	bl SaveGame__SetProgressType
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
	mov r0, #0x28
	bl RequestNewSysEventChange
	b _02156F8A
_02156F58:
	mov r0, #5
	bl SaveGame__SetProgressType
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
	mov r0, #0x28
	bl RequestNewSysEventChange
	b _02156F8A
_02156F6E:
	mov r0, #0
	bl SaveGame__SetProgressType
	mov r0, #4
	lsl r1, r0, #0xa
	bl CreateDrawFadeTask
	mov r0, #0x28
	bl RequestNewSysEventChange
	b _02156F8A
_02156F84:
	mov r0, #0x28
	bl RequestNewSysEventChange
_02156F8A:
	mov r0, #0xc
	bl FadeSysTrack
	ldr r0, =StageClear__Singleton
	ldr r1, =StageClear__Main_FadeOut
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads the files of the screen
NONMATCH_FUNC void StageClear__LoadAssets(StageClear *work)
{
#ifdef NON_MATCHING
    StageClearAssets *assets = &work->assets;

    assets->archiveCommon = gGameArchiveCommon;
    assets->mdlPlayer     = gPlayerModelFile[work->character].fileData;
    assets->jntPlayer     = gPlayerMainAnimationFile.fileData;

    StageClear__LoadFiles(assets->archiveCommon, &assets->sprFix, "/cldm/cldm_fix.bac", &assets->bgBase, "/cldm/cldm_base.bbg", &assets->drawState, "/cldm/cldm.bsd", NULL);

    if (StageClear__IsTimeAttack())
    {
        assets->archiveTime = ArchiveFile__Load("/narc/cldm_time_lz7.narc", ARCHIVEFILE_ID_NONE, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_IS_COMPRESSED, NULL);
        StageClear__LoadFiles(assets->archiveTime, &assets->sprTime, 0, NULL);

        assets->sprTimeText = ArchiveFile__Load("/bb/cldm_lang.bb", GetGameLanguage(), ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_NONE, NULL);
        assets->sprMenu     = ArchiveFile__Load("/bb/dmta_menu.bb", GetGameLanguage(), ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_IS_COMPRESSED, NULL);
        StageClear__LoadFiles(assets->sprMenu, &assets->mpcMenu, 1, NULL);
    }

    if (!StageClear__IsTimeAttack())
    {
        assets->archiveMaterial = ArchiveFile__Load("/narc/cldm_mtral_lz7.narc", ARCHIVEFILE_ID_NONE, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_IS_COMPRESSED, NULL);
        StageClear__LoadFiles(assets->archiveMaterial, &assets->sprMaterialIcon, 1, &assets->sprMaterialName, 0, NULL);
        StageClear__LoadFiles(assets->archiveCommon, &assets->sprGoalJewel, "/ac_eff_goal_jewel.bac", NULL);
    }

    assets->archiveMission = ArchiveFile__Load("/narc/cldm_mission_lz7.narc", ARCHIVEFILE_ID_NONE, ARCHIVEFILE_AUTO_ALLOC_HEAD_USER, ARCHIVEFILE_FLAG_IS_COMPRESSED, NULL);
    StageClear__LoadFiles(assets->archiveMission, &assets->sprMission, 0, NULL);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #0x10
	mov r4, r0
	ldr r0, =gGameArchiveCommon
	mov r5, r4
	add r5, #0xc
	ldr r0, [r0, #0]
	mov r3, r5
	str r0, [r5, #0xc]
	ldr r0, [r4, #8]
	ldr r2, =aCldmCldmFixBac
	lsl r1, r0, #3
	ldr r0, =gPlayerModelFile
	add r3, #0x14
	ldr r0, [r0, r1]
	mov r1, r5
	str r0, [r4, #0xc]
	ldr r0, =gPlayerMainAnimationFile
	add r1, #0x10
	ldr r0, [r0, #0]
	str r0, [r5, #4]
	ldr r0, =aCldmCldmBaseBb
	str r0, [sp]
	mov r0, r5
	add r0, #8
	str r0, [sp, #4]
	ldr r0, =aCldmCldmBsd
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	ldr r0, [r5, #0xc]
	bl StageClear__LoadFiles
	ldr r0, [r4, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	beq _0215709A
	mov r2, #0
	mov r6, r4
	ldr r0, =aNarcCldmTimeLz
	sub r1, r2, #1
	mov r3, #1
	add r6, #0x24
	str r2, [sp]
	bl ArchiveFile__Load
	mov r2, #0
	str r0, [r4, #0x24]
	add r1, r6, #4
	mov r3, r2
	bl StageClear__LoadFiles
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _02157044
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02157030:
	.hword _0215703C - _02157030 - 2
	.hword _0215703C - _02157030 - 2
	.hword _0215703C - _02157030 - 2
	.hword _0215703C - _02157030 - 2
	.hword _0215703C - _02157030 - 2
	.hword _0215703C - _02157030 - 2
_0215703C:
	bl RenderCore_GetLanguagePtr
	ldrb r1, [r0, #0]
	b _02157046
_02157044:
	mov r1, #1
_02157046:
	mov r2, #0
	ldr r0, =aBbCldmLangBb
	str r2, [sp]
	mov r3, r2
	bl ArchiveFile__Load
	str r0, [r6, #8]
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _0215707E
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0215706A:
	.hword _02157076 - _0215706A - 2
	.hword _02157076 - _0215706A - 2
	.hword _02157076 - _0215706A - 2
	.hword _02157076 - _0215706A - 2
	.hword _02157076 - _0215706A - 2
	.hword _02157076 - _0215706A - 2
_02157076:
	bl RenderCore_GetLanguagePtr
	ldrb r1, [r0, #0]
	b _02157080
_0215707E:
	mov r1, #1
_02157080:
	mov r2, #0
	ldr r0, =aBbDmtaMenuBb_ovl03
	str r2, [sp]
	mov r3, #1
	bl ArchiveFile__Load
	str r0, [r6, #0xc]
	add r6, #0x10
	mov r1, r6
	mov r2, #1
	mov r3, #0
	bl StageClear__LoadFiles
_0215709A:
	ldr r0, [r4, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	bne _021570DA
	mov r2, #0
	mov r6, r4
	ldr r0, =aNarcCldmMtralL
	str r2, [sp]
	sub r1, r2, #1
	mov r3, #1
	add r6, #0x38
	bl ArchiveFile__Load
	str r0, [r4, #0x38]
	mov r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	mov r3, r6
	ldr r0, [r4, #0x38]
	add r1, r6, #4
	mov r2, #1
	add r3, #8
	bl StageClear__LoadFiles
	add r6, #0xc
	ldr r0, [r5, #0xc]
	ldr r2, =aAcEffGoalJewel_0
	mov r1, r6
	mov r3, #0
	bl StageClear__LoadFiles
_021570DA:
	mov r2, #0
	mov r5, r4
	ldr r0, =aNarcCldmMissio
	sub r1, r2, #1
	mov r3, #1
	add r5, #0x48
	str r2, [sp]
	bl ArchiveFile__Load
	mov r2, #0
	add r1, r5, #4
	mov r3, r2
	str r0, [r4, #0x48]
	bl StageClear__LoadFiles
	add sp, #0x10
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Gets files of an archive: pairs of where to put a file and its name or number, ended by NULL. Menus use it too
NONMATCH_FUNC void StageClear__LoadFiles(void *archive, ...)
{
#ifdef NON_MATCHING
    va_list fileList;

    va_start(fileList, archive);
    ArchiveFile__LoadFiles(archive, fileList);
    va_end(fileList);
#else
    // clang-format off
	push {r0, r1, r2, r3}
	push {r3, lr}
	add r2, sp, #8
	mov r1, #3
	bic r2, r1
	ldr r0, [sp, #8]
	add r1, r2, #4
	bl ArchiveFile__LoadFiles
	pop {r3}
	pop {r3}
	add sp, #0x10
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Frees the archives of the screen
NONMATCH_FUNC void StageClear__ReleaseAssets(StageClear *work)
{
#ifdef NON_MATCHING
    if (work->assets.archiveMission != NULL)
        HeapFree(HEAP_USER, work->assets.archiveMission);

    if (StageClear__IsTimeAttack() && work->assets.archiveTime != NULL)
    {
        HeapFree(HEAP_USER, work->assets.archiveTime);
        HeapFree(HEAP_USER, work->assets.sprTimeText);
        HeapFree(HEAP_USER, work->assets.sprMenu);
    }

    if (!StageClear__IsTimeAttack() && work->assets.archiveMaterial != NULL)
        HeapFree(HEAP_USER, work->assets.archiveMaterial);

    MIi_CpuClear16(0, &work->assets, sizeof(work->assets));
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r5, r0
	ldr r0, [r5, #0x48]
	mov r6, r5
	add r6, #0xc
	cmp r0, #0
	beq _0215715A
	bl _FreeHEAP_USER
_0215715A:
	ldr r0, [r5, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	beq _0215717E
	ldr r0, [r5, #0x24]
	mov r4, r5
	add r4, #0x24
	cmp r0, #0
	beq _0215717E
	bl _FreeHEAP_USER
	ldr r0, [r4, #8]
	bl _FreeHEAP_USER
	ldr r0, [r4, #0xc]
	bl _FreeHEAP_USER
_0215717E:
	ldr r0, [r5, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	bne _02157192
	ldr r0, [r5, #0x38]
	cmp r0, #0
	beq _02157192
	bl _FreeHEAP_USER
_02157192:
	mov r0, #0
	mov r1, r6
	mov r2, #0x44
	bl MIi_CpuClear16
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the model of the player and the camera that shows it
NONMATCH_FUNC void StageClearPlayer__Create(StageClear *work)
{
#ifdef NON_MATCHING
    void *mdlPlayer    = work->assets.mdlPlayer;
    void *jntPlayer    = work->assets.jntPlayer;
    void *drawState    = work->assets.drawState;
    AnimatorMDL *model = &work->player.aniModel[0];

    switch (work->character)
    {
        case CHARACTER_SONIC:
            AnimatorMDL__Init(&model[0], ANIMATOR_FLAG_NONE);
            AnimatorMDL__SetResource(&model[0], mdlPlayer, 0, FALSE, FALSE);
            AnimatorMDL__SetAnimation(&model[0], B3D_ANIM_JOINT_ANIM, jntPlayer, 49, NULL);
            break;

        case CHARACTER_BLAZE:
            AnimatorMDL__Init(&model[0], ANIMATOR_FLAG_NONE);
            AnimatorMDL__SetResource(&model[0], mdlPlayer, 0, FALSE, FALSE);
            AnimatorMDL__SetAnimation(&model[0], B3D_ANIM_JOINT_ANIM, jntPlayer, 77, NULL);

            AnimatorMDL__Init(&model[1], ANIMATOR_FLAG_NONE);
            AnimatorMDL__SetResource(&model[1], mdlPlayer, 2, FALSE, FALSE);
            AnimatorMDL__SetAnimation(&model[1], B3D_ANIM_JOINT_ANIM, jntPlayer, 113, NULL);
            break;
    }

    // all but the camera, which is read below
    LoadDrawState(drawState, DRAWSTATE_ALL & ~(DRAWSTATE_LOOKAT | DRAWSTATE_PROJECTION | DRAWSTATE_SWAPBUFFERMODE));

    Camera3D *camera = &work->player.camera;
    GetDrawStateCameraView(drawState, camera);
    GetDrawStateCameraProjection(drawState, &camera->projection);
    camera->projection.position.x = 0xA00;
    camera->projection.position.y = 0x600;
    SwapBuffer3D_ApplyCameraState(camera);

    TaskCreateNoWork(StageClearPlayer__Main1, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x41, TASK_GROUP(0), "StageClearPlayer");
    TaskCreateNoWork(StageClearPlayer__Main2, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x81, TASK_GROUP(0), "StageClearPlayer");
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r4, r0
	ldr r7, [r0, #0xc]
	ldr r6, [r0, #0x10]
	ldr r5, [r0, #0x14]
	ldr r0, [r0, #8]
	add r4, #0x50
	cmp r0, #0
	beq _021571BA
	cmp r0, #1
	beq _021571E0
	b _02157234
_021571BA:
	mov r0, r4
	mov r1, #0
	bl AnimatorMDL__Init
	mov r2, #0
	mov r0, r4
	mov r1, r7
	mov r3, r2
	str r2, [sp]
	bl AnimatorMDL__SetResource
	mov r1, #0
	mov r0, r4
	mov r2, r6
	mov r3, #0x31
	str r1, [sp]
	bl AnimatorMDL__SetAnimation
	b _02157234
_021571E0:
	mov r0, r4
	mov r1, #0
	bl AnimatorMDL__Init
	mov r2, #0
	mov r0, r4
	mov r1, r7
	mov r3, r2
	str r2, [sp]
	bl AnimatorMDL__SetResource
	mov r1, #0
	mov r0, r4
	mov r2, r6
	mov r3, #0x4d
	str r1, [sp]
	bl AnimatorMDL__SetAnimation
	mov r0, #0x51
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0
	bl AnimatorMDL__Init
	mov r0, #0x51
	lsl r0, r0, #2
	mov r3, #0
	add r0, r4, r0
	mov r1, r7
	mov r2, #2
	str r3, [sp]
	bl AnimatorMDL__SetResource
	mov r0, #0x51
	lsl r0, r0, #2
	mov r1, #0
	add r0, r4, r0
	mov r2, r6
	mov r3, #0x71
	str r1, [sp]
	bl AnimatorMDL__SetAnimation
_02157234:
	ldr r1, =0x001FFFF8
	mov r0, r5
	bl LoadDrawState
	mov r0, #0xa2
	lsl r0, r0, #2
	add r4, r4, r0
	mov r0, r5
	mov r1, r4
	bl GetDrawStateCameraView
	mov r0, r5
	mov r1, r4
	bl GetDrawStateCameraProjection
	mov r0, #0xa
	lsl r0, r0, #8
	str r0, [r4, #0x14]
	mov r0, #6
	lsl r0, r0, #8
	str r0, [r4, #0x18]
	mov r0, r4
	bl SwapBuffer3D_ApplyCameraState
	mov r1, #0
	mov r0, #0x41
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageClearPlayer__Main1
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	mov r1, #0
	mov r0, #0x81
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageClearPlayer__Main2
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the model of the player
NONMATCH_FUNC void StageClearPlayer__Destroy(StageClear *work)
{
#ifdef NON_MATCHING
    switch (work->character)
    {
        case CHARACTER_SONIC:
            AnimatorMDL__Release(&work->player.aniModel[0]);
            break;

        case CHARACTER_BLAZE:
            AnimatorMDL__Release(&work->player.aniModel[0]);
            AnimatorMDL__Release(&work->player.aniModel[1]);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, [r0, #8]
	add r4, #0x50
	cmp r0, #0
	beq _021572AE
	cmp r0, #1
	beq _021572B6
	pop {r4, pc}
_021572AE:
	mov r0, r4
	bl AnimatorMDL__Release
	pop {r4, pc}
_021572B6:
	mov r0, r4
	bl AnimatorMDL__Release
	mov r0, #0x51
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorMDL__Release
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Puts the player's pose at its end, when the player skips the show
NONMATCH_FUNC void StageClearPlayer__SkipPose(StageClear *work)
{
#ifdef NON_MATCHING
    AnimatorMDL *model = &work->player.aniModel[0];

    switch (work->character)
    {
        case CHARACTER_SONIC:
            StageClearPlayer__SetAnimFrame(&model[0], FLOAT_TO_FX32(300.0));
            break;

        case CHARACTER_BLAZE:
            StageClearPlayer__SetAnimFrame(&model[0], FLOAT_TO_FX32(300.0));
            StageClearPlayer__SetAnimFrame(&model[1], FLOAT_TO_FX32(300.0));
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, [r0, #8]
	add r4, #0x50
	cmp r0, #0
	beq _021572DA
	cmp r0, #1
	beq _021572E6
	pop {r4, pc}
_021572DA:
	mov r1, #0x4b
	mov r0, r4
	lsl r1, r1, #0xe
	bl StageClearPlayer__SetAnimFrame
	pop {r4, pc}
_021572E6:
	mov r1, #0x4b
	mov r0, r4
	lsl r1, r1, #0xe
	bl StageClearPlayer__SetAnimFrame
	mov r0, #0x51
	lsl r0, r0, #2
	mov r1, #0x4b
	add r0, r4, r0
	lsl r1, r1, #0xe
	bl StageClearPlayer__SetAnimFrame
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets the frame of every animation that a model has
NONMATCH_FUNC void StageClearPlayer__SetAnimFrame(AnimatorMDL *model, fx32 frame)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < (s32)ARRAY_COUNT(model->currentAnimObj); i++)
    {
        if (model->currentAnimObj[i] != NULL)
            model->currentAnimObj[i]->frame = frame;
    }
#else
    // clang-format off
	mov r3, r0
	add r3, #0xe4
	add r0, #0xf8
	cmp r3, r0
	beq _02157318
_0215730A:
	ldr r2, [r3, #0]
	cmp r2, #0
	beq _02157312
	str r1, [r2]
_02157312:
	add r3, r3, #4
	cmp r3, r0
	bne _0215730A
_02157318:
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the bar with the name of the player and of the stage, which slide in
NONMATCH_FUNC void StageClearHeader__Create(StageClear *work)
{
#ifdef NON_MATCHING
    StageClearHeader *header = &work->header;
    void *sprFix             = work->assets.sprFix;
    AnimatorSprite *animator;
    u16 anim;

    VRAMPixelKey vramMain = VRAMSystem__AllocSpriteVram(GRAPHICS_ENGINE_A, Sprite__GetSpriteSize2FromAnim(sprFix, ANI_BAR));
    VRAMPixelKey vramSub  = VRAMSystem__AllocSpriteVram(GRAPHICS_ENGINE_B, Sprite__GetSpriteSize2FromAnim(sprFix, ANI_BAR));
    AnimatorSpriteDS__Init(&header->aniBar, sprFix, ANI_BAR, ANIMATORSPRITEDS_FLAG_NONE, ANIMATOR_FLAG_NONE, PIXEL_MODE_SPRITE, vramMain, PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT,
                           PIXEL_MODE_SPRITE, vramSub, PALETTE_MODE_SPRITE, VRAM_DB_OBJ_PLTT, SPRITE_PRIORITY_0, SPRITE_ORDER_16);
    header->aniBar.cParam[0].palette = PALETTE_ROW_1;
    header->aniBar.cParam[1].palette   = PALETTE_ROW_1;
    AnimatorSpriteDS__ProcessAnimation(&header->aniBar, NULL, NULL);

    anim     = StageClear__UIText__PlayerNameAnim[work->character];
    animator = &header->aniName;
    AnimatorSprite__Init(animator, sprFix, anim, ANIMATOR_FLAG_NONE, GRAPHICS_ENGINE_A, PIXEL_MODE_SPRITE,
                         VRAMSystem__AllocSpriteVram(GRAPHICS_ENGINE_A, Sprite__GetSpriteSize2FromAnim(sprFix, anim)), PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, SPRITE_PRIORITY_0,
                         SPRITE_ORDER_15);
    animator->cParam.palette = PALETTE_ROW_1;
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
    header->moverName = StageClearMover__Create(&header->aniName.pos.y, MOVER_TYPE_S16, 206, 170, 8, 0x100, 0, StageClearHeader__MoverCallback, &header->moverName);

    u32 type = StageClear__StageType[gameState.stageID];
    if (type == STAGE_TYPE_FINAL_BOSS)
        anim = ANI_FINAL_ZONE;
    else if (type == STAGE_TYPE_TUTORIAL || type == STAGE_TYPE_OTHER)
        anim = ANI_OTHER_STAGE;
    else
        anim = (u16)(StageClear__stageInfo[gameState.stageID].zoneAct & 0xF) + ANI_ZONE_1;

    animator = &header->aniStage;
    AnimatorSprite__Init(animator, sprFix, anim, ANIMATOR_FLAG_NONE, GRAPHICS_ENGINE_B, PIXEL_MODE_SPRITE,
                         VRAMSystem__AllocSpriteVram(GRAPHICS_ENGINE_B, Sprite__GetSpriteSize2FromAnim(sprFix, anim)), PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, SPRITE_PRIORITY_0,
                         SPRITE_ORDER_15);
    animator->cParam.palette = PALETTE_ROW_1;
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
    header->moverStage = StageClearMover__Create(&header->aniStage.pos.y, MOVER_TYPE_S16, -14, 22, 8, 0x100, 0, StageClearHeader__MoverCallback, &header->moverStage);

    TaskCreateNoWork(StageClearHeader__Main1, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x42, TASK_GROUP(0), "StageClearHeader");
    TaskCreateNoWork(StageClearHeader__Main2, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x82, TASK_GROUP(0), "StageClearHeader");
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x2c
	mov r5, r0
	mov r0, #0xca
	lsl r0, r0, #2
	ldr r6, [r5, #0x1c]
	add r4, r5, r0
	mov r0, r6
	mov r1, #0xc
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r7, r0
	mov r0, r6
	mov r1, #0xc
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #1
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r7, [sp, #8]
	ldr r1, =0x05000200
	str r3, [sp, #0xc]
	str r1, [sp, #0x10]
	str r3, [sp, #0x14]
	str r0, [sp, #0x18]
	ldr r0, =0x05000600
	str r3, [sp, #0x1c]
	str r0, [sp, #0x20]
	str r3, [sp, #0x24]
	mov r0, #0x10
	str r0, [sp, #0x28]
	mov r0, r4
	mov r1, r6
	mov r2, #0xc
	bl AnimatorSpriteDS__Init
	mov r0, r4
	mov r1, #1
	add r0, #0x90
	strh r1, [r0]
	mov r0, r4
	add r0, #0x92
	strh r1, [r0]
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSpriteDS__ProcessAnimation
	ldr r0, [r5, #8]
	mov r7, #0x42
	lsl r1, r0, #1
	ldr r0, =StageClear__UIText__PlayerNameAnim
	lsl r7, r7, #2
	ldrh r5, [r0, r1]
	mov r0, r6
	mov r1, r5
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	str r3, [sp, #0x14]
	mov r0, #0xf
	str r0, [sp, #0x18]
	add r0, r4, r7
	mov r1, r6
	mov r2, r5
	bl AnimatorSprite__Init
	add r0, r4, r7
	mov r1, #1
	add r0, #0x50
	strh r1, [r0]
	mov r1, #0
	add r0, r4, r7
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #8
	str r0, [sp]
	add r0, #0xf8
	str r0, [sp, #4]
	mov r0, #0
	str r0, [sp, #8]
	ldr r0, =StageClearHeader__MoverCallback
	mov r1, #2
	str r0, [sp, #0xc]
	mov r0, r7
	add r0, #0x70
	add r0, r4, r0
	str r0, [sp, #0x10]
	add r0, r4, r7
	add r0, #0xa
	mov r2, #0xce
	mov r3, #0xaa
	bl StageClearMover__Create
	mov r1, r7
	add r1, #0x70
	str r0, [r4, r1]
	ldr r0, =gameState
	mov r5, r4
	ldrh r1, [r0, #0x28]
	ldr r0, =StageClear__StageType
	add r5, #0xa4
	ldrb r0, [r0, r1]
	cmp r0, #3
	beq _02157420
	cmp r0, #4
	beq _0215741C
	cmp r0, #5
	bne _02157424
_0215741C:
	mov r7, #0x13
	b _0215743C
_02157420:
	mov r7, #0x12
	b _0215743C
_02157424:
	ldr r0, =gameState
	ldrh r0, [r0, #0x28]
	lsl r1, r0, #1
	ldr r0, =StageClear__stageInfo
	ldrh r1, [r0, r1]
	mov r0, #0xf
	and r0, r1
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	add r0, #0xf
	lsl r0, r0, #0x10
	lsr r7, r0, #0x10
_0215743C:
	mov r0, r6
	mov r1, r7
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #1
	bl VRAMSystem__AllocSpriteVram
	mov r1, #1
	str r1, [sp]
	mov r3, #0
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	str r3, [sp, #0x14]
	mov r0, #0xf
	str r0, [sp, #0x18]
	mov r0, r5
	mov r1, r6
	mov r2, r7
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #1
	add r0, #0x50
	strh r1, [r0]
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #8
	str r0, [sp]
	add r0, #0xf8
	str r0, [sp, #4]
	mov r0, #0
	str r0, [sp, #8]
	ldr r0, =StageClearHeader__MoverCallback
	mov r1, #2
	str r0, [sp, #0xc]
	mov r0, #0x5d
	lsl r0, r0, #2
	add r0, r4, r0
	mov r2, r1
	add r5, #0xa
	str r0, [sp, #0x10]
	mov r0, r5
	sub r2, #0x10
	mov r3, #0x16
	bl StageClearMover__Create
	mov r1, #0x5d
	lsl r1, r1, #2
	str r0, [r4, r1]
	mov r1, #0
	mov r0, #0x42
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageClearHeader__Main1
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	mov r1, #0
	mov r0, #0x82
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageClearHeader__Main2
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	add sp, #0x2c
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the sprites of the bar
NONMATCH_FUNC void StageClearHeader__Destroy(StageClear *work)
{
#ifdef NON_MATCHING
    AnimatorSpriteDS__Release(&work->header.aniBar);
    AnimatorSprite__Release(&work->header.aniName);
    AnimatorSprite__Release(&work->header.aniStage);
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0xca
	lsl r1, r1, #2
	add r4, r0, r1
	mov r0, r4
	bl AnimatorSpriteDS__Release
	mov r0, #0x42
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorSprite__Release
	add r4, #0xa4
	mov r0, r4
	bl AnimatorSprite__Release
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

// Counts the bonuses of the stage and sets up what shows them
NONMATCH_FUNC void StageClearStageScoreTally__Create(StageClear *work)
{
#ifdef NON_MATCHING
    StageClearScoreTally *tally = &work->tally.score;
    void *sprFix                = work->assets.sprFix;
    AnimatorSprite *animator;
    u32 i;

    tally->counting = TRUE;

    switch (work->mode)
    {
        case CLEAR_MODE_ACT:
            tally->bonus[BONUS_RING]  = StageClear__GetRingBonus(gameState.stageID, playerGameStatus.ringBonus);
            tally->bonus[BONUS_TRICK] = StageClear__GetTrickBonus(gameState.stageID, playerGameStatus.trickBonus);
            tally->bonus[BONUS_TIME]  = StageClear__GetTimeBonus(gameState.stageID, playerGameStatus.stageTimer);
            tally->bonus[BONUS_EXTRA] = 0;
            tally->total      = tally->bonus[BONUS_EXTRA] + (tally->bonus[BONUS_TIME] + (tally->bonus[BONUS_RING] + tally->bonus[BONUS_TRICK]));
            break;

        case CLEAR_MODE_BOSS:
            tally->bonus[BONUS_TRICK] = 0;
            tally->bonus[BONUS_EXTRA] = 0;
            tally->bonus[BONUS_RING]  = StageClear__GetRingBonus(gameState.stageID, playerGameStatus.ringBonus);
            tally->bonus[BONUS_TIME]  = StageClear__GetTimeBonus(gameState.stageID, playerGameStatus.stageTimer);
            tally->total      = tally->bonus[BONUS_RING] + tally->bonus[BONUS_TIME];
            break;

        case CLEAR_MODE_MISSION:
            tally->bonus[BONUS_RING]  = StageClear__GetRingBonus(gameState.stageID, playerGameStatus.ringBonus);
            tally->bonus[BONUS_TRICK] = StageClear__GetTrickBonus(gameState.stageID, playerGameStatus.trickBonus);
            tally->bonus[BONUS_TIME]  = StageClear__GetTimeBonus(gameState.stageID, playerGameStatus.stageTimer);
            tally->bonus[BONUS_EXTRA] = 0;
            tally->total      = tally->bonus[BONUS_EXTRA] + (tally->bonus[BONUS_TIME] + (tally->bonus[BONUS_RING] + tally->bonus[BONUS_TRICK]));
            break;
    }

    for (i = 0; i < BONUS_COUNT; i++)
    {
        animator = &tally->aniBonus[i];
        STAGECLEAR_INIT_SPRITE(animator, sprFix, (u16)(ANI_RING_BONUS + i), SPRITE_PRIORITY_1, SPRITE_ORDER_14);
        animator->cParam.palette = PALETTE_ROW_3;
        animator->pos.x          = -160;
        animator->pos.y          = 0;
        AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
    }

    STAGECLEAR_INIT_SPRITE(&tally->aniTotal, sprFix, ANI_TOTAL, SPRITE_PRIORITY_1, SPRITE_ORDER_14);
    tally->aniTotal.cParam.palette = PALETTE_ROW_3;
    AnimatorSprite__ProcessAnimation(&tally->aniTotal, NULL, NULL);

    for (i = 0; i < DIGIT_COUNT; i++)
    {
        animator = &tally->aniDigits[i];
        STAGECLEAR_INIT_SPRITE(animator, sprFix, (u16)(ANI_DIGIT + i), SPRITE_PRIORITY_1, SPRITE_ORDER_15);
        animator->cParam.palette = PALETTE_ROW_0;
        AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
    }

    STAGECLEAR_INIT_SPRITE(&tally->aniPlateBonus, sprFix, ANI_PLATE_SCORE, SPRITE_PRIORITY_1, SPRITE_ORDER_16);
    tally->aniPlateBonus.cParam.palette = PALETTE_ROW_1;
    AnimatorSprite__ProcessAnimation(&tally->aniPlateBonus, NULL, NULL);

    STAGECLEAR_INIT_SPRITE(&tally->aniPlateTotal, sprFix, ANI_PLATE_TOTAL, SPRITE_PRIORITY_1, SPRITE_ORDER_16);
    tally->aniPlateTotal.cParam.palette = PALETTE_ROW_1;
    AnimatorSprite__ProcessAnimation(&tally->aniPlateTotal, NULL, NULL);

    // a boss gives no trick bonus
    if (work->mode == CLEAR_MODE_BOSS)
    {
        s32 offset = 16;
        for (i = 0; i < BONUS_COUNT; i++)
        {
            animator = &tally->aniBonus[i];
            if (i == 1 || i == 3)
                animator->flags |= ANIMATOR_FLAG_DISABLE_DRAW;
            else
                animator->pos.y += offset;
            offset -= 6;
        }
        tally->aniTotal.pos.y -= 8;
    }

    tally->sndHandle = AllocSndHandle();
    tally->timer     = -1;

    TaskCreateNoWork(StageClearStageScoreTally__Main1, StageClearStageScoreTally__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x43, TASK_GROUP(0),
                     "StageClearStageScoreTally");
    TaskCreateNoWork(StageClearStageScoreTally__Main2, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x83, TASK_GROUP(0), "StageClearStageScoreTally");

    for (i = 0; i < BONUS_COUNT; i++)
    {
        animator = &tally->aniBonus[i];
        if (i != 3 && (animator->flags & ANIMATOR_FLAG_DISABLE_DRAW) == 0)
        {
            tally->moverBonus[i] = StageClearMover__Create(&animator->pos.x, MOVER_TYPE_S16, -160, 0, (u16)(16 + 8 * i), 0x80, 1, StageClearStageScoreTally__MoverCallback_Bonus,
                                                           &tally->moverBonus[i]);
        }
    }

    tally->moverTotal = StageClearMover__Create(&tally->aniTotal.pos.x, MOVER_TYPE_S16, -160, 0, 48, 0x80, 1, StageClearStageScoreTally__MoverCallback_Total, &tally->moverTotal);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x30
	str r0, [sp, #0x1c]
	ldr r1, [sp, #0x1c]
	ldr r0, =0x000006B8
	ldr r6, [r1, #0x1c]
	add r4, r1, r0
	mov r1, r0
	mov r2, #1
	add r1, #0x24
	str r2, [r4, r1]
	ldr r1, [sp, #0x1c]
	ldr r7, =gameState
	ldr r1, [r1, #0]
	ldr r5, =playerGameStatus
	cmp r1, #0
	beq _0215754C
	cmp r1, #1
	beq _02157592
	cmp r1, #2
	beq _021575C8
	b _0215760C
_0215754C:
	ldrh r0, [r7, #0x28]
	ldr r1, [r5, #0x1c]
	bl StageClear__GetRingBonus
	mov r1, #0x1b
	lsl r1, r1, #6
	str r0, [r4, r1]
	ldrh r0, [r7, #0x28]
	ldr r1, [r5, #0x10]
	bl StageClear__GetTrickBonus
	ldr r1, =0x000006C4
	str r0, [r4, r1]
	ldrh r0, [r7, #0x28]
	ldr r1, [r5, #0xc]
	bl StageClear__GetTimeBonus
	ldr r1, =0x000006C8
	mov r2, #0
	str r0, [r4, r1]
	add r0, r1, #4
	str r2, [r4, r0]
	ldr r3, [r4, r0]
	mov r0, r1
	sub r0, #8
	sub r5, r1, #4
	ldr r2, [r4, r1]
	ldr r0, [r4, r0]
	ldr r5, [r4, r5]
	add r1, #8
	add r0, r0, r5
	add r0, r2, r0
	add r0, r3, r0
	str r0, [r4, r1]
	b _0215760C
_02157592:
	mov r1, r0
	mov r2, #0
	add r1, #0xc
	str r2, [r4, r1]
	add r0, #0x14
	str r2, [r4, r0]
	ldrh r0, [r7, #0x28]
	ldr r1, [r5, #0x1c]
	bl StageClear__GetRingBonus
	mov r1, #0x1b
	lsl r1, r1, #6
	str r0, [r4, r1]
	ldrh r0, [r7, #0x28]
	ldr r1, [r5, #0xc]
	bl StageClear__GetTimeBonus
	ldr r1, =0x000006C8
	str r0, [r4, r1]
	mov r0, r1
	sub r0, #8
	ldr r2, [r4, r0]
	ldr r0, [r4, r1]
	add r1, #8
	add r0, r2, r0
	str r0, [r4, r1]
	b _0215760C
_021575C8:
	ldrh r0, [r7, #0x28]
	ldr r1, [r5, #0x1c]
	bl StageClear__GetRingBonus
	mov r1, #0x1b
	lsl r1, r1, #6
	str r0, [r4, r1]
	ldrh r0, [r7, #0x28]
	ldr r1, [r5, #0x10]
	bl StageClear__GetTrickBonus
	ldr r1, =0x000006C4
	str r0, [r4, r1]
	ldrh r0, [r7, #0x28]
	ldr r1, [r5, #0xc]
	bl StageClear__GetTimeBonus
	ldr r1, =0x000006C8
	mov r2, #0
	str r0, [r4, r1]
	add r0, r1, #4
	str r2, [r4, r0]
	ldr r3, [r4, r0]
	mov r0, r1
	sub r0, #8
	sub r5, r1, #4
	ldr r2, [r4, r1]
	ldr r0, [r4, r0]
	ldr r5, [r4, r5]
	add r1, #8
	add r0, r0, r5
	add r0, r2, r0
	add r0, r3, r0
	str r0, [r4, r1]
_0215760C:
	mov r5, r4
	mov r7, #0
	add r5, #8
_02157612:
	mov r0, r7
	add r0, #0x17
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x2c]
	ldr r1, [sp, #0x2c]
	mov r0, r6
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
	ldr r0, =0x05000200
	mov r1, r6
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0xe
	str r0, [sp, #0x18]
	ldr r2, [sp, #0x2c]
	mov r0, r5
	mov r3, #0
	bl AnimatorSprite__Init
	mov r1, r5
	add r1, #0x50
	mov r0, #3
	strh r0, [r1]
	sub r0, #0xa3
	strh r0, [r5, #8]
	mov r0, #0
	mov r1, #0
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r7, r7, #1
	add r5, #0x64
	cmp r7, #4
	blo _02157612
	mov r5, #0x66
	mov r0, r6
	mov r1, #0x1b
	lsl r5, r5, #2
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0xe
	str r0, [sp, #0x18]
	add r0, r4, r5
	mov r1, r6
	mov r2, #0x1b
	bl AnimatorSprite__Init
	add r0, r4, r5
	mov r1, #3
	add r0, #0x50
	strh r1, [r0]
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0xb1
	lsl r0, r0, #2
	mov r7, #0
	add r5, r4, r0
_021576C0:
	lsl r0, r7, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x20]
	ldr r1, [sp, #0x20]
	mov r0, r6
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
	ldr r0, =0x05000200
	mov r1, r6
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0xf
	str r0, [sp, #0x18]
	ldr r2, [sp, #0x20]
	mov r0, r5
	mov r3, #0
	bl AnimatorSprite__Init
	mov r1, r5
	add r1, #0x50
	mov r0, #0
	strh r0, [r1]
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r7, r7, #1
	add r5, #0x64
	cmp r7, #0xa
	blo _021576C0
	mov r5, #0x7f
	mov r0, r6
	mov r1, #0xa
	lsl r5, r5, #2
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0x10
	str r0, [sp, #0x18]
	add r0, r4, r5
	mov r1, r6
	mov r2, #0xa
	bl AnimatorSprite__Init
	add r0, r4, r5
	mov r1, #1
	add r0, #0x50
	strh r1, [r0]
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r6
	mov r1, #0xb
	add r5, #0x64
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0x10
	str r0, [sp, #0x18]
	add r0, r4, r5
	mov r1, r6
	mov r2, #0xb
	bl AnimatorSprite__Init
	add r0, r4, r5
	mov r1, #1
	add r0, #0x50
	strh r1, [r0]
	mov r1, #0
	add r0, r4, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0x1c]
	ldr r0, [r0, #0]
	cmp r0, #1
	bne _021577DA
	mov r0, r4
	mov r2, #0
	add r0, #8
	mov r1, #0x10
	mov r3, #0xa
	mov r5, #1
_021577B2:
	cmp r2, #1
	beq _021577BA
	cmp r2, #3
	bne _021577C2
_021577BA:
	ldr r6, [r0, #0x3c]
	orr r6, r5
	str r6, [r0, #0x3c]
	b _021577C8
_021577C2:
	ldrsh r6, [r0, r3]
	add r6, r6, r1
	strh r6, [r0, #0xa]
_021577C8:
	add r2, r2, #1
	add r0, #0x64
	sub r1, r1, #6
	cmp r2, #4
	blo _021577B2
	ldr r0, =0x000001A2
	ldrsh r1, [r4, r0]
	sub r1, #8
	strh r1, [r4, r0]
_021577DA:
	bl AllocSndHandle
	str r0, [r4, #4]
	mov r0, #0
	mvn r0, r0
	strh r0, [r4]
	mov r0, #0x43
	str r0, [sp]
	mov r2, #0
	str r2, [sp, #4]
	ldr r0, =StageClearStageScoreTally__Main1
	ldr r1, =StageClearStageScoreTally__Destructor
	mov r3, r2
	str r2, [sp, #8]
	bl TaskCreate_
	mov r1, #0
	mov r0, #0x83
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageClearStageScoreTally__Main2
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	ldr r0, =0x000006AC
	mov r5, r4
	add r0, r4, r0
	mov r6, #0
	add r5, #8
	str r0, [sp, #0x28]
	mov r7, #0x10
	str r4, [sp, #0x24]
_0215781E:
	cmp r6, #3
	beq _02157856
	ldr r1, [r5, #0x3c]
	mov r0, #1
	tst r0, r1
	bne _02157856
	lsl r0, r7, #0x10
	lsr r0, r0, #0x10
	str r0, [sp]
	mov r0, #0x80
	str r0, [sp, #4]
	mov r0, #1
	str r0, [sp, #8]
	ldr r0, =StageClearStageScoreTally__MoverCallback_Bonus
	mov r1, #2
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x28]
	mov r2, r1
	str r0, [sp, #0x10]
	mov r0, r5
	add r0, #8
	sub r2, #0xa2
	mov r3, #0
	bl StageClearMover__Create
	ldr r2, [sp, #0x24]
	ldr r1, =0x000006AC
	str r0, [r2, r1]
_02157856:
	ldr r0, [sp, #0x28]
	add r6, r6, #1
	add r0, r0, #4
	str r0, [sp, #0x28]
	ldr r0, [sp, #0x24]
	add r5, #0x64
	add r0, r0, #4
	add r7, #8
	str r0, [sp, #0x24]
	cmp r6, #4
	blo _0215781E
	mov r0, #0x30
	str r0, [sp]
	mov r0, #0x80
	str r0, [sp, #4]
	mov r0, #1
	str r0, [sp, #8]
	ldr r0, =StageClearStageScoreTally__MoverCallback_Total
	mov r1, #2
	str r0, [sp, #0xc]
	ldr r0, =0x000006BC
	mov r2, r1
	add r0, r4, r0
	str r0, [sp, #0x10]
	mov r0, #0x1a
	lsl r0, r0, #4
	add r0, r4, r0
	sub r2, #0xa2
	mov r3, #0
	bl StageClearMover__Create
	ldr r1, =0x000006BC
	str r0, [r4, r1]
	add sp, #0x30
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the sprites of the bonuses and gives the rings to the save
NONMATCH_FUNC void StageClearStageScoreTally__Destroy(StageClear *work)
{
#ifdef NON_MATCHING
    StageClearScoreTally *tally = &work->tally.score;
    AnimatorSprite *animator;

    NNS_SndPlayerStopSeq(tally->sndHandle, 0);
    FreeSndHandle(tally->sndHandle);

    for (animator = &tally->aniBonus[0]; animator != &tally->aniBonus[BONUS_COUNT]; animator++)
        AnimatorSprite__Release(animator);

    AnimatorSprite__Release(&tally->aniTotal);

    for (animator = &tally->aniDigits[0]; animator != &tally->aniDigits[DIGIT_COUNT]; animator++)
        AnimatorSprite__Release(animator);

    AnimatorSprite__Release(&tally->aniPlateBonus);
    AnimatorSprite__Release(&tally->aniPlateTotal);

    SaveGame__GiveRings(&saveGame.stage, playerGameStatus.ringBonus);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	ldr r1, =0x000006B8
	add r6, r0, r1
	ldr r0, [r6, #4]
	mov r1, #0
	bl NNS_SndPlayerStopSeq
	ldr r0, [r6, #4]
	bl FreeSndHandle
	mov r0, #0x66
	mov r5, r6
	lsl r0, r0, #2
	add r5, #8
	add r4, r6, r0
	cmp r5, r4
	beq _02157902
_021578F6:
	mov r0, r5
	bl AnimatorSprite__Release
	add r5, #0x64
	cmp r5, r4
	bne _021578F6
_02157902:
	mov r0, #0x66
	lsl r0, r0, #2
	add r0, r6, r0
	bl AnimatorSprite__Release
	mov r0, #0xb1
	lsl r0, r0, #2
	add r5, r6, r0
	ldr r0, =0x000006AC
	add r4, r6, r0
	cmp r5, r4
	beq _02157926
_0215791A:
	mov r0, r5
	bl AnimatorSprite__Release
	add r5, #0x64
	cmp r5, r4
	bne _0215791A
_02157926:
	mov r0, #0x7f
	lsl r0, r0, #2
	add r0, r6, r0
	bl AnimatorSprite__Release
	mov r0, #0x26
	lsl r0, r0, #4
	add r0, r6, r0
	bl AnimatorSprite__Release
	ldr r1, =playerGameStatus
	ldr r0, =saveGame+0x00000028
	ldr r1, [r1, #0x1c]
	bl SaveGame__GiveRings
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Stops the slides and shows the whole score at once
NONMATCH_FUNC void StageClearStageScoreTally__Skip(StageClear *work)
{
#ifdef NON_MATCHING
    StageClearScoreTally *tally = &work->tally.score;

    // the movers of the bonuses and the one of the total, one after the other
    for (Task **mover = &tally->moverBonus[0]; mover != &tally->moverBonus[0] + BONUS_COUNT + 1; mover++)
    {
        if (*mover != NULL)
            DestroyTask(*mover);
        NNS_SndPlayerStopSeq(tally->sndHandle, 0);
    }

    tally->digitsShown = TOTAL_DIGITS;
    tally->counting    = FALSE;
    DestroyCurrentTask();
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r1, =0x000006B8
	add r4, r0, r1
	mov r0, r1
	sub r0, #0xc
	add r1, #8
	add r5, r4, r0
	add r6, r4, r1
	cmp r5, r6
	beq _02157986
	mov r7, #0
_0215796E:
	ldr r0, [r5, #0]
	cmp r0, #0
	beq _02157978
	bl DestroyTask
_02157978:
	ldr r0, [r4, #4]
	mov r1, r7
	bl NNS_SndPlayerStopSeq
	add r5, r5, #4
	cmp r5, r6
	bne _0215796E
_02157986:
	ldr r0, =0x000006D8
	mov r1, #6
	strh r1, [r4, r0]
	mov r1, #0
	add r0, r0, #4
	str r1, [r4, r0]
	bl DestroyCurrentTask
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Says that the score has been shown
NONMATCH_FUNC void StageClearStageScoreTally__Destructor(Task *task)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton != NULL)
    {
        StageClear *work = TaskGetWork(StageClear__Singleton, StageClear);
        work->state      = CLEAR_STATE_SCORE_DONE;
        work->timer      = 0;
    }
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	beq _021579B8
	bl GetTaskWork_
	mov r1, #3
	str r1, [r0, #4]
	ldr r1, =0x00002CB8
	mov r2, #0
	strh r2, [r0, r1]
_021579B8:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up what shows the time of a time attack
NONMATCH_FUNC void StageClearTAScoreTally__Create(StageClear *work)
{
#ifdef NON_MATCHING
    StageClearTimeTally *tally = &work->tally.time;
    void *sprFix               = work->assets.sprFix;
    void *sprTime              = work->assets.sprTime;
    AnimatorSprite *animator;
    u32 i;

    tally->time   = playerGameStatus.stageTimer;
    tally->unused = 0;

    animator = &tally->aniText[0];
    STAGECLEAR_INIT_SPRITE(animator, sprTime, TIME_ANI_TIME, SPRITE_PRIORITY_1, SPRITE_ORDER_14);
    animator->cParam.palette = PALETTE_ROW_3;
    animator->pos.x          = -160;
    animator->pos.y          = 0;
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);

    animator = &tally->aniText[1];
    STAGECLEAR_INIT_SPRITE(animator, sprTime, TIME_ANI_TOTAL, SPRITE_PRIORITY_1, SPRITE_ORDER_14);
    animator->cParam.palette = PALETTE_ROW_3;
    animator->pos.y          = 16;
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);

    for (i = 0; i < DIGIT_COUNT; i++)
    {
        animator = &tally->aniDigits[i];
        STAGECLEAR_INIT_SPRITE(animator, sprTime, (u16)(TIME_ANI_DIGIT + i), SPRITE_PRIORITY_1, SPRITE_ORDER_15);
        animator->cParam.palette = PALETTE_ROW_0;
        AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
    }

    for (i = 0; i < 2; i++)
    {
        animator = &tally->aniSeparator[i];
        STAGECLEAR_INIT_SPRITE(animator, sprTime, (u16)(TIME_ANI_SEPARATOR + i), SPRITE_PRIORITY_1, SPRITE_ORDER_15);
        animator->cParam.palette = PALETTE_ROW_0;
        AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
    }

    animator = &tally->aniPlate[0];
    STAGECLEAR_INIT_SPRITE(animator, sprFix, ANI_PLATE_SCORE, SPRITE_PRIORITY_1, SPRITE_ORDER_16);
    animator->cParam.palette = PALETTE_ROW_1;
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);

    animator = &tally->aniPlate[1];
    STAGECLEAR_INIT_SPRITE(animator, sprFix, ANI_PLATE_TOTAL, SPRITE_PRIORITY_1, SPRITE_ORDER_16);
    animator->cParam.palette = PALETTE_ROW_1;
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);

    tally->timer = -1;

    TaskCreateNoWork(StageClearStageScoreTally__Main3, StageClearStageScoreTally__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x43, TASK_GROUP(0),
                     "StageClearTAScoreTally");
    TaskCreateNoWork(StageClearStageScoreTally__Main4, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x83, TASK_GROUP(0), "StageClearTAScoreTally");

    tally->mover[0] =
        StageClearMover__Create(&tally->aniText[0].pos.x, MOVER_TYPE_S16, -160, 0, 64, 0x80, 1, StageClearStageScoreTally__MoverCallback_Bonus, &tally->mover[0]);
    tally->mover[1] =
        StageClearMover__Create(&tally->aniText[1].pos.x, MOVER_TYPE_S16, -160, 0, 192, 0x80, 1, StageClearStageScoreTally__MoverCallback_Total, &tally->mover[1]);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x28
	ldr r2, =0x000006B8
	ldr r1, [r0, #0x1c]
	add r7, r0, r2
	ldr r4, [r0, #0x28]
	ldr r0, =playerGameStatus
	str r1, [sp, #0x24]
	ldr r1, [r0, #0xc]
	mov r0, r2
	sub r0, #0x6c
	str r1, [r7, r0]
	mov r1, #0
	sub r2, #0x68
	mov r0, r4
	str r1, [r7, r2]
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r2, #0
	str r2, [sp]
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r2, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0xe
	str r0, [sp, #0x18]
	add r0, r7, #4
	mov r1, r4
	mov r3, r2
	bl AnimatorSprite__Init
	add r0, r7, #4
	mov r1, #3
	add r0, #0x50
	strh r1, [r0]
	sub r1, #0xa3
	strh r1, [r7, #0xc]
	mov r1, #0
	add r0, r7, #4
	mov r2, r1
	strh r1, [r7, #0xe]
	bl AnimatorSprite__ProcessAnimation
	mov r5, r7
	mov r0, r4
	mov r1, #1
	add r5, #0x68
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r2, #1
	str r2, [sp, #0x14]
	mov r0, #0xe
	str r0, [sp, #0x18]
	mov r0, r5
	mov r1, r4
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #3
	add r0, #0x50
	strh r1, [r0]
	mov r0, #0x10
	mov r1, #0
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x65
	lsl r0, r0, #2
	mov r6, #0
	add r5, r7, r0
_02157A78:
	add r0, r6, #7
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x20]
	ldr r1, [sp, #0x20]
	mov r0, r4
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
	ldr r0, =0x05000200
	mov r1, r4
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0xf
	str r0, [sp, #0x18]
	ldr r2, [sp, #0x20]
	mov r0, r5
	mov r3, #0
	bl AnimatorSprite__Init
	mov r1, r5
	add r1, #0x50
	mov r0, #0
	strh r0, [r1]
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r6, r6, #1
	add r5, #0x64
	cmp r6, #0xa
	blo _02157A78
	ldr r0, =0x0000057C
	mov r6, #0
	add r5, r7, r0
_02157AD4:
	mov r0, r6
	add r0, #0x11
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x1c]
	ldr r1, [sp, #0x1c]
	mov r0, r4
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
	ldr r0, =0x05000200
	mov r1, r4
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0xf
	str r0, [sp, #0x18]
	ldr r2, [sp, #0x1c]
	mov r0, r5
	mov r3, #0
	bl AnimatorSprite__Init
	mov r1, r5
	add r1, #0x50
	mov r0, #0
	strh r0, [r1]
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r6, r6, #1
	add r5, #0x64
	cmp r6, #2
	blo _02157AD4
	ldr r0, [sp, #0x24]
	mov r4, r7
	mov r1, #0xa
	add r4, #0xcc
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0x10
	str r0, [sp, #0x18]
	ldr r1, [sp, #0x24]
	mov r0, r4
	mov r2, #0xa
	bl AnimatorSprite__Init
	mov r0, r4
	mov r1, #1
	add r0, #0x50
	strh r1, [r0]
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r4, #0x13
	ldr r0, [sp, #0x24]
	mov r1, #0xb
	lsl r4, r4, #4
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0x10
	str r0, [sp, #0x18]
	ldr r1, [sp, #0x24]
	add r0, r7, r4
	mov r2, #0xb
	bl AnimatorSprite__Init
	add r0, r7, r4
	mov r1, #1
	add r0, #0x50
	strh r1, [r0]
	mov r1, #0
	add r0, r7, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0
	mvn r0, r0
	strh r0, [r7]
	mov r0, #0x43
	str r0, [sp]
	mov r2, #0
	str r2, [sp, #4]
	ldr r0, =StageClearStageScoreTally__Main3
	ldr r1, =StageClearStageScoreTally__Destructor
	mov r3, r2
	str r2, [sp, #8]
	bl TaskCreate_
	mov r0, #0x83
	mov r1, #0
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageClearStageScoreTally__Main4
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	mov r0, #0x40
	str r0, [sp]
	mov r0, #0x80
	str r0, [sp, #4]
	mov r0, #1
	str r0, [sp, #8]
	ldr r0, =StageClearStageScoreTally__MoverCallback_Bonus
	mov r1, #2
	str r0, [sp, #0xc]
	ldr r0, =0x00000644
	mov r2, r1
	add r0, r7, r0
	str r0, [sp, #0x10]
	mov r0, r7
	add r0, #0xc
	sub r2, #0xa2
	mov r3, #0
	bl StageClearMover__Create
	ldr r1, =0x00000644
	mov r3, #0
	str r0, [r7, r1]
	mov r0, #0xc0
	str r0, [sp]
	mov r0, #0x80
	str r0, [sp, #4]
	mov r0, #1
	str r0, [sp, #8]
	ldr r0, =StageClearStageScoreTally__MoverCallback_Total
	str r0, [sp, #0xc]
	add r0, r1, #4
	add r0, r7, r0
	mov r1, #2
	str r0, [sp, #0x10]
	mov r0, r7
	mov r2, r1
	add r0, #0x70
	sub r2, #0xa2
	bl StageClearMover__Create
	ldr r1, =0x00000648
	str r0, [r7, r1]
	add sp, #0x28
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the sprites of the time
NONMATCH_FUNC void StageClearTAScoreTally__Destroy(StageClear *work)
{
#ifdef NON_MATCHING
    StageClearTimeTally *tally = &work->tally.time;
    AnimatorSprite *animator;

    for (animator = &tally->aniText[0]; animator != &tally->aniText[2]; animator++)
        AnimatorSprite__Release(animator);

    for (animator = &tally->aniDigits[0]; animator != &tally->aniDigits[DIGIT_COUNT]; animator++)
        AnimatorSprite__Release(animator);

    for (animator = &tally->aniSeparator[0]; animator != &tally->aniSeparator[2]; animator++)
        AnimatorSprite__Release(animator);

    AnimatorSprite__Release(&tally->aniPlate[0]);
    AnimatorSprite__Release(&tally->aniPlate[1]);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	ldr r1, =0x000006B8
	add r6, r0, r1
	mov r1, r6
	add r0, r6, #4
	add r1, #0x68
	cmp r0, r1
	beq _02157C80
	bl AnimatorSprite__Release
_02157C80:
	mov r0, r6
	add r0, #0x68
	bl AnimatorSprite__Release
	mov r0, #0x65
	lsl r0, r0, #2
	add r5, r6, r0
	ldr r0, =0x0000057C
	add r4, r6, r0
	cmp r5, r4
	beq _02157CA2
_02157C96:
	mov r0, r5
	bl AnimatorSprite__Release
	add r5, #0x64
	cmp r5, r4
	bne _02157C96
_02157CA2:
	ldr r0, =0x0000057C
	add r5, r6, r0
	add r0, #0xc8
	add r4, r6, r0
	cmp r5, r4
	beq _02157CBA
_02157CAE:
	mov r0, r5
	bl AnimatorSprite__Release
	add r5, #0x64
	cmp r5, r4
	bne _02157CAE
_02157CBA:
	mov r0, r6
	add r0, #0xcc
	bl AnimatorSprite__Release
	mov r0, #0x13
	lsl r0, r0, #4
	add r0, r6, r0
	bl AnimatorSprite__Release
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Stops the slides of the time
NONMATCH_FUNC void StageClearTAScoreTally__Skip(StageClear *work)
{
#ifdef NON_MATCHING
    for (Task **mover = &work->tally.time.mover[0]; mover != &work->tally.time.mover[2]; mover++)
    {
        if (*mover != NULL)
            DestroyTask(*mover);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r1, =0x000006B8
	add r2, r0, r1
	mov r0, r1
	sub r0, #0x74
	sub r1, #0x6c
	add r4, r2, r0
	add r5, r2, r1
	cmp r4, r5
	beq _02157CFC
_02157CEC:
	ldr r0, [r4, #0]
	cmp r0, #0
	beq _02157CF6
	bl DestroyTask
_02157CF6:
	add r4, r4, #4
	cmp r4, r5
	bne _02157CEC
_02157CFC:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The total is in place: the count of the digits starts
NONMATCH_FUNC void StageClearStageScoreTally__MoverCallback_Total(StageClearMover *mover, Task **task)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton != NULL)
    {
        StageClear *work            = TaskGetWork(StageClear__Singleton, StageClear);
        StageClearScoreTally *tally = &TaskGetWork(StageClear__Singleton, StageClear)->tally.score;

        if (!StageClear__IsTimeAttack())
            PlaySfxEx(tally->sndHandle, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_TOTAL_ENTER);

        tally->timer = 0;
        StageClearStageScoreTally__MoverCallback_Bonus(mover, task);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #8
	mov r6, r0
	ldr r0, =StageClear__Singleton
	mov r7, r1
	ldr r0, [r0, #0]
	cmp r0, #0
	beq _02157D52
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x000006B8
	add r5, r0, r1
	ldr r0, [r4, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	bne _02157D46
	ldr r0, =0x00002CBC
	mov r1, #1
	ldr r0, [r4, r0]
	str r0, [sp]
	str r1, [sp, #4]
	sub r1, r1, #2
	ldr r0, [r5, #4]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_02157D46:
	mov r0, #0
	strh r0, [r5]
	mov r0, r6
	mov r1, r7
	bl StageClearStageScoreTally__MoverCallback_Bonus
_02157D52:
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the rank and saves the score of the stage
NONMATCH_FUNC void StageClearStageRank__Create(StageClear *work)
{
#ifdef NON_MATCHING
    StageClearRankWork *rank = &work->rank;
    void *sprFix             = work->assets.sprFix;
    u16 anim;
    u32 rankID;

    // no other animation can come: they stay unset
    switch (StageClear__GetRankAnim())
    {
        case ANI_RANK_S:
            anim   = ANI_RANK_S;
            rankID = RANK_S;
            break;

        case ANI_RANK_A:
            anim   = ANI_RANK_A;
            rankID = RANK_A;
            break;

        case ANI_RANK_B:
            anim   = ANI_RANK_B;
            rankID = RANK_B;
            break;

        case ANI_RANK_C:
            anim   = ANI_RANK_C;
            rankID = RANK_C;
            break;
    }

    SaveGame__UpdateStageRecord(StageClear__stageInfo[gameState.stageID].recordStage, work->tally.score.total, rankID);

    rank->pos.x = 120;
    rank->pos.y = 123;

    STAGECLEAR_INIT_SPRITE(&rank->aniRank, sprFix, anim, SPRITE_PRIORITY_1, SPRITE_ORDER_8);
    rank->aniRank.cParam.palette = PALETTE_ROW_4;
    rank->aniRank.pos.x          = rank->pos.x;
    rank->aniRank.pos.y          = rank->pos.y;
    rank->aniRank.flags |= ANIMATOR_FLAG_ENABLE_SCALE;
    AnimatorSprite__ProcessAnimation(&rank->aniRank, NULL, NULL);

    STAGECLEAR_INIT_SPRITE(&rank->aniBorder, sprFix, ANI_RANK_BORDER, SPRITE_PRIORITY_1, SPRITE_ORDER_16);
    rank->aniBorder.cParam.palette = PALETTE_ROW_2;
    rank->aniBorder.pos.x          = rank->pos.x;
    rank->aniBorder.pos.y          = rank->pos.y;
    rank->aniBorder.flags |= ANIMATOR_FLAG_ENABLE_SCALE;
    AnimatorSprite__ProcessAnimation(&rank->aniBorder, NULL, NULL);

    TaskCreateNoWork(StageClearStageRank__Main, StageClearStageRank__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x44, TASK_GROUP(0), "StageClearStageRank");
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x20
	ldr r1, =0x00000D98
	str r0, [sp, #0x1c]
	add r4, r0, r1
	ldr r7, [r0, #0x1c]
	bl StageClear__GetRankAnim
	sub r0, #0x1c
	cmp r0, #3
	bhi _02157DA4
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02157D86:
	.hword _02157D8E - _02157D86 - 2
	.hword _02157D94 - _02157D86 - 2
	.hword _02157D9A - _02157D86 - 2
	.hword _02157DA0 - _02157D86 - 2
_02157D8E:
	mov r5, #0x1c
	mov r6, #0
	b _02157DA4
_02157D94:
	mov r5, #0x1d
	mov r6, #1
	b _02157DA4
_02157D9A:
	mov r5, #0x1e
	mov r6, #2
	b _02157DA4
_02157DA0:
	mov r5, #0x1f
	mov r6, #3
_02157DA4:
	ldr r0, =gameState
	ldr r2, =0x00000D88
	ldrh r0, [r0, #0x28]
	lsl r1, r0, #1
	ldr r0, =StageClear__stageInfo
	ldrh r0, [r0, r1]
	ldr r1, [sp, #0x1c]
	asr r0, r0, #8
	lsl r0, r0, #0x18
	ldr r1, [r1, r2]
	lsr r0, r0, #0x18
	mov r2, r6
	bl SaveGame__UpdateStageRecord
	mov r0, r4
	mov r1, #0x78
	add r0, #0xc8
	strh r1, [r0]
	mov r0, r4
	mov r1, #0x7b
	add r0, #0xca
	strh r1, [r0]
	mov r0, r7
	mov r1, r5
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #8
	str r0, [sp, #0x18]
	mov r0, r4
	mov r1, r7
	mov r2, r5
	bl AnimatorSprite__Init
	mov r1, r4
	mov r0, #4
	add r1, #0x50
	strh r0, [r1]
	mov r1, #0xc8
	ldrsh r1, [r4, r1]
	lsl r0, r0, #7
	strh r1, [r4, #8]
	mov r1, #0xca
	ldrsh r1, [r4, r1]
	strh r1, [r4, #0xa]
	ldr r1, [r4, #0x3c]
	orr r0, r1
	mov r1, #0
	str r0, [r4, #0x3c]
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r5, r4
	mov r0, r7
	mov r1, #0xd
	add r5, #0x64
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0x10
	str r0, [sp, #0x18]
	mov r0, r5
	mov r1, r7
	mov r2, #0xd
	bl AnimatorSprite__Init
	mov r1, r5
	mov r0, #2
	add r1, #0x50
	strh r0, [r1]
	mov r1, #0xc8
	ldrsh r1, [r4, r1]
	strh r1, [r5, #8]
	mov r1, #0xca
	ldrsh r1, [r4, r1]
	lsl r0, r0, #8
	strh r1, [r5, #0xa]
	ldr r1, [r5, #0x3c]
	orr r0, r1
	mov r1, #0
	str r0, [r5, #0x3c]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x44
	str r0, [sp]
	mov r2, #0
	str r2, [sp, #4]
	ldr r0, =StageClearStageRank__Main
	ldr r1, =StageClearStageRank__Destructor
	mov r3, r2
	str r2, [sp, #8]
	bl TaskCreate_
	add sp, #0x20
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the sprites of the rank
NONMATCH_FUNC void StageClearStageRank__Destroy(StageClear *work)
{
#ifdef NON_MATCHING
    AnimatorSprite__Release(&work->rank.aniRank);
    AnimatorSprite__Release(&work->rank.aniBorder);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r4, =0x00000D98
	mov r5, r0
	add r0, r5, r4
	bl AnimatorSprite__Release
	add r0, r5, r4
	add r0, #0x64
	bl AnimatorSprite__Release
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Puts the time in the save's list and sets up what shows its place
NONMATCH_FUNC void StageClearTARank__Create(StageClear *work)
{
#ifdef NON_MATCHING
    StageClearRankWork *rank = &work->rank;
    void *sprFix             = work->assets.sprFix;
    void *sprTime            = work->assets.sprTime;
    void *sprTimeText        = work->assets.sprTimeText;
    u32 time                 = playerGameStatus.stageTimer;
    u16 anim;

    rank->askSaveReplay = FALSE;

    if ((gameState.gameFlag & GAME_FLAG_REPLAY_STARTED) != 0)
    {
        // a replay: find the time it was saved with
        rank->record = 0;

        u8 i = 1;
        do
        {
            u8 stage = StageClear__GetTimeAttackStageID();
            if (time == SaveGame__GetTimeAttackRecord(&saveGame.timeAttack, work->character, stage, i))
            {
                rank->record = i;
                break;
            }
        } while (++i <= RECORD_COUNT);
    }
    else
    {
        u8 stage     = StageClear__GetTimeAttackStageID();
        rank->record = SaveGame__AddTimeAttackRecord(&saveGame.timeAttack, work->character, stage, time);

        if (rank->record == 1)
        {
            s32 leaderboard = StageClear__GetLeaderboardID();
            if (leaderboard != NO_LEADERBOARD)
            {
                SaveGame__AddTimeAttackUnknown(&saveGame.timeAttack, leaderboard, playerGameStatus.trickBonus, playerGameStatus.ringBonus);

                if (work->character == SaveGame__Block4__GetLastUsedCharacter(StageClear__GetTimeAttackStageID()))
                    rank->askSaveReplay = TRUE;
            }
        }
    }

    rank->pos.x = 120;
    rank->pos.y = 123;

    anim = rank->record == 0 ? TIME_ANI_NO_RANK : rank->record + 1;
    AnimatorSprite__Init(&rank->aniRank, sprTime, anim, ANIMATOR_FLAG_ENABLE_SCALE, GRAPHICS_ENGINE_A, PIXEL_MODE_SPRITE,
                         VRAMSystem__AllocSpriteVram(GRAPHICS_ENGINE_A, Sprite__GetSpriteSize2FromAnim(sprTime, anim)), PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, SPRITE_PRIORITY_1,
                         SPRITE_ORDER_8);
    rank->aniRank.cParam.palette = PALETTE_ROW_4;
    rank->aniRank.pos.x          = rank->pos.x;
    rank->aniRank.pos.y          = rank->pos.y;
    AnimatorSprite__ProcessAnimation(&rank->aniRank, NULL, NULL);

    if (rank->record == 0)
        rank->aniRank.flags |= ANIMATOR_FLAG_DISABLE_DRAW;

    switch (rank->record)
    {
        case 0:
            anim = 4;
            break;

        case 5:
            anim = 3;
            break;

        default:
            anim = rank->record - 1;
            break;
    }
    AnimatorSprite__Init(&rank->aniRecord, sprTimeText, anim, ANIMATOR_FLAG_ENABLE_SCALE, GRAPHICS_ENGINE_A, PIXEL_MODE_SPRITE,
                         VRAMSystem__AllocSpriteVram(GRAPHICS_ENGINE_A, Sprite__GetSpriteSize2FromAnim(sprTimeText, anim)), PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, SPRITE_PRIORITY_1,
                         SPRITE_ORDER_7);
    rank->aniRecord.cParam.palette = PALETTE_ROW_4;
    rank->aniRecord.pos.x          = rank->pos.x;
    rank->aniRecord.pos.y          = rank->pos.y;
    AnimatorSprite__ProcessAnimation(&rank->aniRecord, NULL, NULL);

    STAGECLEAR_INIT_SPRITE(&rank->aniBorder, sprFix, ANI_RANK_BORDER, SPRITE_PRIORITY_1, SPRITE_ORDER_16);
    rank->aniBorder.cParam.palette = PALETTE_ROW_2;
    rank->aniBorder.pos.x          = rank->pos.x;
    rank->aniBorder.pos.y          = rank->pos.y;
    AnimatorSprite__ProcessAnimation(&rank->aniBorder, NULL, NULL);

    rank->sndHandle = AllocSndHandle();

    TaskCreateNoWork(StageClearStageRank__Main, StageClearStageRank__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x44, TASK_GROUP(0), "StageClearTARank");
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x28
	mov r6, r0
	ldr r0, =0x00000D98
	add r4, r6, r0
	ldr r0, [r6, #0x1c]
	mov r1, r4
	str r0, [sp, #0x24]
	ldr r0, [r6, #0x28]
	add r1, #0xe8
	str r0, [sp, #0x20]
	ldr r0, [r6, #0x2c]
	str r0, [sp, #0x1c]
	ldr r0, =playerGameStatus
	ldr r7, [r0, #0xc]
	mov r0, #0
	str r0, [r1]
	ldr r1, =gameState
	ldr r2, [r1, #0x10]
	mov r1, #1
	lsl r1, r1, #0xc
	tst r1, r2
	beq _02157F32
	mov r1, r4
	add r1, #0xe4
	strh r0, [r1]
	mov r5, #1
_02157F06:
	bl StageClear__GetTimeAttackStageID
	ldr r1, [r6, #8]
	mov r2, r0
	lsl r1, r1, #0x18
	ldr r0, =saveGame+0x00000898
	lsr r1, r1, #0x18
	mov r3, r5
	bl SaveGame__GetTimeAttackRecord
	cmp r7, r0
	bne _02157F26
	mov r0, r4
	add r0, #0xe4
	strh r5, [r0]
	b _02157F84
_02157F26:
	add r0, r5, #1
	lsl r0, r0, #0x18
	lsr r5, r0, #0x18
	cmp r5, #5
	bls _02157F06
	b _02157F84
_02157F32:
	bl StageClear__GetTimeAttackStageID
	ldr r1, [r6, #8]
	mov r2, r0
	lsl r1, r1, #0x18
	lsl r3, r7, #0x10
	ldr r0, =saveGame+0x00000898
	lsr r1, r1, #0x18
	lsr r3, r3, #0x10
	bl SaveGame__AddTimeAttackRecord
	mov r1, r4
	add r1, #0xe4
	strh r0, [r1]
	mov r0, r4
	add r0, #0xe4
	ldrh r0, [r0, #0]
	cmp r0, #1
	bne _02157F84
	ldr r5, =playerGameStatus
	bl StageClear__GetLeaderboardID
	mov r1, r0
	cmp r1, #0xe
	beq _02157F84
	ldr r0, =saveGame+0x00000898
	ldr r2, [r5, #0x10]
	ldr r3, [r5, #0x1c]
	bl SaveGame__AddTimeAttackUnknown
	bl StageClear__GetTimeAttackStageID
	bl SaveGame__Block4__GetLastUsedCharacter
	ldr r1, [r6, #8]
	cmp r1, r0
	bne _02157F84
	mov r0, r4
	mov r1, #1
	add r0, #0xe8
	str r1, [r0]
_02157F84:
	mov r0, r4
	mov r1, #0x78
	add r0, #0xc8
	strh r1, [r0]
	mov r0, r4
	mov r1, #0x7b
	add r0, #0xca
	strh r1, [r0]
	mov r0, r4
	add r0, #0xe4
	ldrh r0, [r0, #0]
	cmp r0, #0
	bne _02157FA2
	mov r5, #2
	b _02157FA8
_02157FA2:
	add r0, r0, #1
	lsl r0, r0, #0x10
	lsr r5, r0, #0x10
_02157FA8:
	ldr r0, [sp, #0x20]
	mov r1, r5
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r0, =0x05000200
	mov r3, #8
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	str r3, [sp, #0x18]
	ldr r1, [sp, #0x20]
	mov r0, r4
	mov r2, r5
	lsl r3, r3, #6
	bl AnimatorSprite__Init
	mov r0, r4
	mov r1, #4
	add r0, #0x50
	strh r1, [r0]
	mov r0, #0xc8
	ldrsh r0, [r4, r0]
	mov r1, #0
	mov r2, r1
	strh r0, [r4, #8]
	mov r0, #0xca
	ldrsh r0, [r4, r0]
	strh r0, [r4, #0xa]
	mov r0, r4
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	add r0, #0xe4
	ldrh r0, [r0, #0]
	cmp r0, #0
	bne _0215800A
	ldr r1, [r4, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r4, #0x3c]
_0215800A:
	mov r0, r4
	add r0, #0xe4
	ldrh r0, [r0, #0]
	mov r5, r4
	add r5, #0xec
	cmp r0, #0
	beq _0215801E
	cmp r0, #5
	beq _02158022
	b _02158026
_0215801E:
	mov r6, #4
	b _0215802C
_02158022:
	mov r6, #3
	b _0215802C
_02158026:
	sub r0, r0, #1
	lsl r0, r0, #0x10
	lsr r6, r0, #0x10
_0215802C:
	ldr r0, [sp, #0x1c]
	mov r1, r6
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r0, =0x05000200
	mov r3, #1
	str r0, [sp, #0x10]
	str r3, [sp, #0x14]
	mov r0, #7
	str r0, [sp, #0x18]
	ldr r1, [sp, #0x1c]
	mov r0, r5
	mov r2, r6
	lsl r3, r3, #9
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #4
	add r0, #0x50
	strh r1, [r0]
	mov r0, #0xc8
	ldrsh r0, [r4, r0]
	mov r1, #0
	mov r2, r1
	strh r0, [r5, #8]
	mov r0, #0xca
	ldrsh r0, [r4, r0]
	strh r0, [r5, #0xa]
	mov r0, r5
	bl AnimatorSprite__ProcessAnimation
	mov r5, r4
	ldr r0, [sp, #0x24]
	mov r1, #0xd
	add r5, #0x64
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000200
	str r3, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #0x10
	str r0, [sp, #0x18]
	ldr r1, [sp, #0x24]
	mov r0, r5
	mov r2, #0xd
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #2
	add r0, #0x50
	strh r1, [r0]
	mov r0, #0xc8
	ldrsh r0, [r4, r0]
	mov r1, #0
	mov r2, r1
	strh r0, [r5, #8]
	mov r0, #0xca
	ldrsh r0, [r4, r0]
	strh r0, [r5, #0xa]
	mov r0, r5
	bl AnimatorSprite__ProcessAnimation
	bl AllocSndHandle
	mov r1, #0x15
	lsl r1, r1, #4
	str r0, [r4, r1]
	mov r0, #0x44
	str r0, [sp]
	mov r2, #0
	str r2, [sp, #4]
	ldr r0, =StageClearStageRank__Main
	ldr r1, =StageClearStageRank__Destructor
	mov r3, r2
	str r2, [sp, #8]
	bl TaskCreate_
	add sp, #0x28
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the sprites of the place among the times
NONMATCH_FUNC void StageClearTARank__Destroy(StageClear *work)
{
#ifdef NON_MATCHING
    StageClearRankWork *rank = &work->rank;

    NNS_SndPlayerStopSeq(rank->sndHandle, 0);
    FreeSndHandle(rank->sndHandle);
    AnimatorSprite__Release(&rank->aniRank);
    AnimatorSprite__Release(&rank->aniBorder);
#else
    // clang-format off
	push {r4, lr}
	ldr r1, =0x00000D98
	add r4, r0, r1
	mov r0, #0x15
	lsl r0, r0, #4
	ldr r0, [r4, r0]
	mov r1, #0
	bl NNS_SndPlayerStopSeq
	mov r0, #0x15
	lsl r0, r0, #4
	ldr r0, [r4, r0]
	bl FreeSndHandle
	mov r0, r4
	bl AnimatorSprite__Release
	add r4, #0x64
	mov r0, r4
	bl AnimatorSprite__Release
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Says that the rank has been shown
NONMATCH_FUNC void StageClearStageRank__Destructor(Task *task)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton != NULL)
    {
        StageClear *work = TaskGetWork(StageClear__Singleton, StageClear);

        if (work->mode == CLEAR_MODE_ACT || work->mode == CLEAR_MODE_BOSS)
            work->state = CLEAR_STATE_REWARD;
        else
            work->state = CLEAR_STATE_WAIT_END;

        work->timer = 0;
    }
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	beq _02158168
	bl GetTaskWork_
	ldr r1, [r0, #0]
	cmp r1, #0
	beq _02158158
	cmp r1, #1
	beq _02158158
	cmp r1, #2
	b _0215815E
_02158158:
	mov r1, #5
	str r1, [r0, #4]
	b _02158162
_0215815E:
	mov r1, #7
	str r1, [r0, #4]
_02158162:
	ldr r1, =0x00002CB8
	mov r2, #0
	strh r2, [r0, r1]
_02158168:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Plays the voice of the character about the rank, and the music of a new best time
NONMATCH_FUNC void StageClear__PlayRankVoiceClip(StageClear *work)
{
#ifdef NON_MATCHING
    switch ((work->mode << 16) | work->character)
    {
        case (CLEAR_MODE_ACT << 16) | CHARACTER_SONIC:
            PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_VOICE_SONIC);
            break;

        case (CLEAR_MODE_BOSS << 16) | CHARACTER_SONIC:
            PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_VOICE_SONIC);
            break;

        case (CLEAR_MODE_MISSION << 16) | CHARACTER_SONIC:
            PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_VOICE_SONIC);
            break;

        case (CLEAR_MODE_TA_ACT << 16) | CHARACTER_SONIC:
            PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_VOICE_SONIC);
            break;

        case (CLEAR_MODE_TA_BOSS << 16) | CHARACTER_SONIC:
            PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_VOICE_SONIC);
            break;

        case (CLEAR_MODE_ACT << 16) | CHARACTER_BLAZE:
            PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_VOICE_BLAZE);
            break;

        case (CLEAR_MODE_BOSS << 16) | CHARACTER_BLAZE:
            PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_VOICE_BLAZE);
            break;

        case (CLEAR_MODE_MISSION << 16) | CHARACTER_BLAZE:
            PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_VOICE_BLAZE);
            break;

        case (CLEAR_MODE_TA_ACT << 16) | CHARACTER_BLAZE:
            PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_VOICE_BLAZE);
            break;

        case (CLEAR_MODE_TA_BOSS << 16) | CHARACTER_BLAZE:
            PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_VOICE_BLAZE);
            break;
    }

    if (work->rank.record == 1)
    {
        switch (work->mode)
        {
            case CLEAR_MODE_TA_ACT:
                PlaySysTrack(SND_SYS_SEQ_SEQ_NEW_RECORD, TRUE);
                break;

            case CLEAR_MODE_TA_BOSS:
                PlaySysTrack(SND_SYS_SEQ_SEQ_NEW_RECORD_B, TRUE);
                break;
        }
    }
#else
    // clang-format off
	push {r4, lr}
	sub sp, #8
	mov r4, r0
	ldr r0, [r4, #0]
	ldr r2, =0x00020001
	lsl r1, r0, #0x10
	ldr r0, [r4, #8]
	orr r0, r1
	cmp r0, r2
	bgt _021581B4
	bge _0215827E
	lsl r1, r2, #0x10
	cmp r0, r1
	bgt _021581A2
	bge _021581EE
	cmp r0, #1
	bgt _021581A0
	cmp r0, #0
	blt _021581A0
	beq _021581D6
	cmp r0, #1
	beq _0215824E
_021581A0:
	b _021582C4
_021581A2:
	ldr r1, =0x00010001
	cmp r0, r1
	bgt _021581AC
	beq _02158266
	b _021582C4
_021581AC:
	lsl r1, r1, #0x11
	cmp r0, r1
	beq _02158206
	b _021582C4
_021581B4:
	ldr r2, =0x00030001
	cmp r0, r2
	bgt _021581C4
	bge _02158296
	sub r1, r2, #1
	cmp r0, r1
	beq _0215821E
	b _021582C4
_021581C4:
	lsl r1, r2, #0x12
	cmp r0, r1
	bgt _021581CE
	beq _02158236
	b _021582C4
_021581CE:
	ldr r1, =0x00040001
	cmp r0, r1
	beq _021582AE
	b _021582C4
_021581D6:
	ldr r0, =0x00002CBC
	ldr r0, [r4, r0]
	str r0, [sp]
	mov r0, #6
	str r0, [sp, #4]
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	b _021582C4
_021581EE:
	ldr r0, =0x00002CBC
	ldr r0, [r4, r0]
	str r0, [sp]
	mov r0, #6
	str r0, [sp, #4]
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	b _021582C4
_02158206:
	ldr r0, =0x00002CBC
	ldr r0, [r4, r0]
	str r0, [sp]
	mov r0, #6
	str r0, [sp, #4]
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	b _021582C4
_0215821E:
	ldr r0, =0x00002CBC
	ldr r0, [r4, r0]
	str r0, [sp]
	mov r0, #6
	str r0, [sp, #4]
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	b _021582C4
_02158236:
	ldr r0, =0x00002CBC
	ldr r0, [r4, r0]
	str r0, [sp]
	mov r0, #6
	str r0, [sp, #4]
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	b _021582C4
_0215824E:
	ldr r0, =0x00002CBC
	ldr r0, [r4, r0]
	str r0, [sp]
	mov r0, #7
	str r0, [sp, #4]
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	b _021582C4
_02158266:
	ldr r0, =0x00002CBC
	ldr r0, [r4, r0]
	str r0, [sp]
	mov r0, #7
	str r0, [sp, #4]
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	b _021582C4
_0215827E:
	ldr r0, =0x00002CBC
	ldr r0, [r4, r0]
	str r0, [sp]
	mov r0, #7
	str r0, [sp, #4]
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	b _021582C4
_02158296:
	ldr r0, =0x00002CBC
	ldr r0, [r4, r0]
	str r0, [sp]
	mov r0, #7
	str r0, [sp, #4]
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	b _021582C4
_021582AE:
	ldr r0, =0x00002CBC
	ldr r0, [r4, r0]
	str r0, [sp]
	mov r0, #7
	str r0, [sp, #4]
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_021582C4:
	ldr r0, =0x00000E7C
	ldrh r0, [r4, r0]
	cmp r0, #1
	bne _021582EE
	ldr r0, [r4, #0]
	cmp r0, #3
	beq _021582DA
	cmp r0, #4
	beq _021582E6
	add sp, #8
	pop {r4, pc}
_021582DA:
	mov r0, #0xe
	mov r1, #1
	bl PlaySysTrack
	add sp, #8
	pop {r4, pc}
_021582E6:
	mov r0, #0xf
	mov r1, #1
	bl PlaySysTrack
_021582EE:
	add sp, #8
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Plays the sound of the rank arriving
NONMATCH_FUNC void StageClear__PlayRankGetSfx(StageClear *work)
{
#ifdef NON_MATCHING
    switch (work->mode)
    {
        case CLEAR_MODE_ACT:
        case CLEAR_MODE_BOSS:
        case CLEAR_MODE_MISSION:
            PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_RANK);
            break;

        case CLEAR_MODE_TA_ACT:
        case CLEAR_MODE_TA_BOSS:
            PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_TOTAL_ENTER);
            break;
    }
#else
    // clang-format off
	push {r3, lr}
	sub sp, #8
	ldr r1, [r0, #0]
	cmp r1, #4
	bhi _0215835C
	add r1, r1, r1
	add r1, pc
	ldrh r1, [r1, #6]
	lsl r1, r1, #0x10
	asr r1, r1, #0x10
	add pc, r1
_02158322:
	.hword _0215832C - _02158322 - 2
	.hword _0215832C - _02158322 - 2
	.hword _0215832C - _02158322 - 2
	.hword _02158346 - _02158322 - 2
	.hword _02158346 - _02158322 - 2
_0215832C:
	ldr r1, =0x00002CBC
	ldr r0, [r0, r1]
	str r0, [sp]
	mov r0, #3
	str r0, [sp, #4]
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	add sp, #8
	pop {r3, pc}
_02158346:
	ldr r1, =0x00002CBC
	ldr r0, [r0, r1]
	str r0, [sp]
	mov r0, #1
	str r0, [sp, #4]
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_0215835C:
	add sp, #8
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Gives the rank of the score, as its animation
NONMATCH_FUNC s32 StageClear__GetRankAnim(void)
{
#ifdef NON_MATCHING
    StageClear *work = TaskGetWork(StageClear__Singleton, StageClear);
    u32 total        = work->tally.score.total;

    if (work->mode == CLEAR_MODE_BOSS)
    {
        if (total >= RANK_BOSS_S)
            return ANI_RANK_S;
        if (total >= RANK_BOSS_A)
            return ANI_RANK_A;
        if (total >= RANK_BOSS_B)
            return ANI_RANK_B;
        return ANI_RANK_C;
    }

    if (total >= RANK_ACT_S)
        return ANI_RANK_S;
    if (total >= RANK_ACT_A)
        return ANI_RANK_A;
    if (total >= RANK_ACT_B)
        return ANI_RANK_B;
    return ANI_RANK_C;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00000D88
	ldr r1, [r0, r1]
	ldr r0, [r0, #0]
	cmp r0, #1
	bne _0215839A
	ldr r0, =0x0000C350
	cmp r1, r0
	blo _02158382
	mov r0, #0x1c
	pop {r3, pc}
_02158382:
	ldr r0, =0x00009C40
	cmp r1, r0
	blo _0215838C
	mov r0, #0x1d
	pop {r3, pc}
_0215838C:
	lsr r0, r0, #1
	cmp r1, r0
	blo _02158396
	mov r0, #0x1e
	pop {r3, pc}
_02158396:
	mov r0, #0x1f
	pop {r3, pc}
_0215839A:
	ldr r2, =0x000186A0
	cmp r1, r2
	blo _021583A4
	mov r0, #0x1c
	pop {r3, pc}
_021583A4:
	ldr r0, =0x00013880
	cmp r1, r0
	blo _021583AE
	mov r0, #0x1d
	pop {r3, pc}
_021583AE:
	lsr r0, r2, #1
	cmp r1, r0
	blo _021583B8
	mov r0, #0x1e
	pop {r3, pc}
_021583B8:
	mov r0, #0x1f
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the background, its layers and palettes, and the scroll of each line
NONMATCH_FUNC void StageClearBackground__Init(StageClear *work)
{
#ifdef NON_MATCHING
    void *bgBase = work->assets.bgBase;
    u32 i;

    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7800, GX_BG_CHARBASE_0x08000, GX_BG_EXTPLTT_23);
    G2S_SetBG2Priority(0);
    G2S_SetBG0Priority(1);
    G2S_SetBG1Priority(2);
    G2S_SetBG3Priority(3);
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7000, GX_BG_CHARBASE_0x08000, GX_BG_EXTPLTT_23);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7800, GX_BG_CHARBASE_0x08000, GX_BG_EXTPLTT_23);

    renderCoreGFXControlB.bgPosition[0].x = renderCoreGFXControlA.bgPosition[1].x = renderCoreGFXControlA.bgPosition[1].y = renderCoreGFXControlB.bgPosition[0].y =
        renderCoreGFXControlB.bgPosition[1].x = 0;
    renderCoreGFXControlB.bgPosition[1].y     = 4;

    // the lines of BG1 in the reverse order
    for (i = 0; i < HW_LCD_HEIGHT; i++)
        work->background.lineScroll[i] = (HW_LCD_HEIGHT - 1) - 2 * i;

    BackgroundDS *background = &work->background.background;
    InitBackgroundDS(background, bgBase, BACKGROUND_FLAG_LOAD_MAPPINGS | BACKGROUND_FLAG_DISABLE_PALETTE, BACKGROUND_1, BACKGROUND_0, 32, 24);
    DrawBackgroundDS(background);
    background->work.flags &= ~(BACKGROUND_FLAG_DISABLE_PIXELS | BACKGROUND_FLAG_DISABLE_MAPPINGS);

    u8 *palette[2];
    if (work->character != CHARACTER_BLAZE)
    {
        for (i = 0; i < 2; i++)
            palette[i] = (u8 *)GetBackgroundPalette(bgBase) + i * PALETTE_SIZE;
    }
    else
    {
        for (i = 0; i < 2; i++)
            palette[i] = (u8 *)GetBackgroundPalette(bgBase) + (i + 2) * PALETTE_SIZE;
    }

    QueueCompressedPalette(palette[0], PALETTE_MODE_SPRITE, HW_BG_PLTT);
    for (i = 0; i < 2; i++)
        QueueCompressedPalette(palette[i], PALETTE_MODE_SPRITE, HW_DB_BG_PLTT + i * PALETTE_SIZE);

    // a copy of the tiles that uses the second palette
    u16 *src = (u16 *)VRAM_TILES_SRC;
    u16 *dst = (u16 *)VRAM_TILES_DST;
    for (; src != (u16 *)(VRAM_TILES_SRC + VRAM_TILES_SIZE); src++)
    {
        *dst++ = *src + TILE_PALETTE_1;
    }
    MIi_CpuCopy32((void *)VRAM_ROW_SRC, (void *)(VRAM_ROW_SRC + VRAM_ROW_SIZE), VRAM_ROW_SIZE);

    RenderCore_PrepareDMA(0, work->background.lineScroll, work->background.lineScroll, (void *)REG_BG1VOFS_ADDR, sizeof(u16));
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x18
	ldr r1, =0x0400000A
	ldr r5, =0x0400100C
	str r0, [sp, #0xc]
	ldr r6, [r0, #0x20]
	ldrh r0, [r1, #0]
	mov r7, #0x43
	sub r4, r5, #4
	mov r2, r0
	ldr r0, =0x00002F08
	and r2, r7
	orr r0, r2
	strh r0, [r1]
	ldrh r0, [r5, #0]
	mov r1, #3
	bic r0, r1
	strh r0, [r5]
	ldrh r2, [r4, #0]
	mov r0, #1
	bic r2, r1
	orr r0, r2
	strh r0, [r4]
	sub r2, r5, #2
	ldrh r3, [r2, #0]
	mov r0, #2
	bic r3, r1
	orr r0, r3
	strh r0, [r2]
	ldrh r0, [r5, #2]
	bic r0, r1
	mov r1, #3
	orr r0, r1
	strh r0, [r5, #2]
	ldrh r0, [r4, #0]
	mov r1, r0
	ldr r0, =0x00002E08
	and r1, r7
	orr r0, r1
	strh r0, [r4]
	ldrh r0, [r2, #0]
	mov r1, r0
	ldr r0, =0x00002F08
	and r1, r7
	orr r0, r1
	strh r0, [r2]
	ldr r2, =renderCoreGFXControlB
	mov r0, #0
	strh r0, [r2, #4]
	ldrh r3, [r2, #4]
	ldr r1, =renderCoreGFXControlA
	strh r3, [r2, #2]
	strh r3, [r1, #6]
	strh r3, [r1, #4]
	strh r3, [r2]
	mov r1, #4
	strh r1, [r2, #6]
	ldr r3, [sp, #0xc]
	ldr r2, =0x000004A4
	mov r1, r0
	add r5, r3, r2
	mov r2, #0xbf
_02158450:
	mov r3, r5
	sub r4, r2, r1
	add r3, #0x94
	add r0, r0, #1
	strh r4, [r3]
	add r1, r1, #2
	add r5, r5, #2
	cmp r0, #0xc0
	blo _02158450
	mov r0, #0
	str r0, [sp]
	mov r0, #0x20
	str r0, [sp, #4]
	mov r0, #0x18
	str r0, [sp, #8]
	ldr r1, [sp, #0xc]
	ldr r0, =0x000004A4
	mov r2, #0x21
	add r0, r1, r0
	mov r1, r6
	mov r3, #1
	bl InitBackgroundDS
	ldr r1, [sp, #0xc]
	ldr r0, =0x000004A4
	add r0, r1, r0
	bl DrawBackgroundDS
	ldr r1, [sp, #0xc]
	ldr r0, =0x000004A4
	ldr r2, [r1, r0]
	mov r0, #6
	bic r2, r0
	ldr r0, =0x000004A4
	str r2, [r1, r0]
	mov r0, r1
	ldr r0, [r0, #8]
	cmp r0, #1
	beq _021584B8
	mov r7, #0
	mov r4, r7
	add r5, sp, #0x10
_021584A4:
	mov r0, r6
	bl GetBackgroundPalette
	add r0, r4, r0
	add r7, r7, #1
	add r4, #0x20
	stmia r5!, {r0}
	cmp r7, #2
	blo _021584A4
	b _021584D0
_021584B8:
	mov r5, #0
	add r4, sp, #0x10
_021584BC:
	mov r0, r6
	bl GetBackgroundPalette
	add r1, r5, #2
	lsl r1, r1, #5
	add r0, r1, r0
	add r5, r5, #1
	stmia r4!, {r0}
	cmp r5, #2
	blo _021584BC
_021584D0:
	mov r2, #5
	ldr r0, [sp, #0x10]
	mov r1, #0
	lsl r2, r2, #0x18
	bl QueueCompressedPalette
	mov r6, #0
	ldr r4, =0x05000400
	add r5, sp, #0x10
	mov r7, r6
_021584E4:
	ldr r0, [r5, #0]
	mov r1, r7
	mov r2, r4
	bl QueueCompressedPalette
	add r6, r6, #1
	add r4, #0x20
	add r5, r5, #4
	cmp r6, #2
	blo _021584E4
	mov r0, #6
	ldr r2, =0x06207000
	lsl r0, r0, #8
	add r3, r2, r0
	ldr r4, =0x06207800
	cmp r3, r2
	beq _02158518
	mov r0, #1
	lsl r0, r0, #0xc
_0215850A:
	ldrh r1, [r2, #0]
	add r2, r2, #2
	add r1, r1, r0
	strh r1, [r4]
	add r4, r4, #2
	cmp r2, r3
	bne _0215850A
_02158518:
	ldr r0, =0x06207DC0
	mov r2, #0x40
	mov r1, r0
	add r1, #0x40
	bl MIi_CpuCopy32
	mov r0, #2
	str r0, [sp]
	ldr r2, [sp, #0xc]
	ldr r1, =0x000004A4
	ldr r3, =0x04000016
	add r1, r2, r1
	add r1, #0x94
	mov r0, #0
	mov r2, r1
	bl RenderCore_PrepareDMA
	add sp, #0x18
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Stops the scroll of each line
NONMATCH_FUNC void StageClearBackground__Destroy(StageClear *work)
{
#ifdef NON_MATCHING
    RenderCore_StopDMA(0);
#else
    // clang-format off
	ldr r3, =RenderCore_StopDMA
	mov r0, #0
	bx r3
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the jewel, the materials, their names and the sparks
NONMATCH_FUNC void StageClearMaterialReward__Create(StageClear *work)
{
#ifdef NON_MATCHING
    StageClearMaterial *material = &work->material;
    void *sprIcon                = work->assets.sprMaterialIcon;
    void *sprName                = work->assets.sprMaterialName;
    AnimatorSprite *animator;
    u32 i;

    VRAMPixelKey vramMain = VRAMSystem__AllocSpriteVram(GRAPHICS_ENGINE_A, Sprite__GetSpriteSize2FromAnim(sprName, 58));
    VRAMPixelKey vramSub  = VRAMSystem__AllocSpriteVram(GRAPHICS_ENGINE_B, Sprite__GetSpriteSize2FromAnim(sprName, 58));
    AnimatorSpriteDS__Init(&material->aniJewel, sprName, 58, ANIMATORSPRITEDS_FLAG_NONE, ANIMATOR_FLAG_DISABLE_LOOPING, PIXEL_MODE_SPRITE, vramMain, PALETTE_MODE_SPRITE,
                           VRAM_OBJ_PLTT, PIXEL_MODE_SPRITE, vramSub, PALETTE_MODE_SPRITE, VRAM_DB_OBJ_PLTT, SPRITE_PRIORITY_1, SPRITE_ORDER_12);
    material->aniJewel.cParam[0].palette = PALETTE_ROW_5;
    material->aniJewel.cParam[1].palette   = PALETTE_ROW_2;
    AnimatorSpriteDS__ProcessAnimation(&material->aniJewel, NULL, NULL);

    for (i = 0; i < RING_COUNT; i++)
    {
        u16 anim = i;
        animator = &material->ring[i].animator;
        AnimatorSprite__Init(animator, sprName, anim, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_ENABLE_SCALE | ANIMATOR_FLAG_DISABLE_PALETTES, GRAPHICS_ENGINE_B,
                             PIXEL_MODE_SPRITE, VRAMSystem__AllocSpriteVram(GRAPHICS_ENGINE_B, Sprite__GetSpriteSize2FromAnim(sprName, anim)), PALETTE_MODE_SPRITE,
                             VRAM_DB_OBJ_PLTT, SPRITE_PRIORITY_1, (u8)(i + SPRITE_ORDER_26));
        animator->spriteType = GX_OAM_MODE_OBJWND;
        AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
    }

    for (i = 0; i < MATERIAL_COUNT; i++)
    {
        animator = &material->aniIcon[i];
        u16 anim = StageClear__GetMaterialAnim(i);
        AnimatorSprite__Init(animator, sprIcon, anim, ANIMATOR_FLAG_NONE, GRAPHICS_ENGINE_B, PIXEL_MODE_SPRITE,
                             VRAMSystem__AllocSpriteVram(GRAPHICS_ENGINE_B, Sprite__GetSpriteSize2(sprIcon)), PALETTE_MODE_SPRITE, VRAM_DB_OBJ_PLTT, SPRITE_PRIORITY_1,
                             SPRITE_ORDER_4);
        animator->cParam.palette = PALETTE_ROW_4 + i;
        animator->pos.x          = 0;
        animator->pos.y          = 304;
        animator->flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
    }

    u32 nameSize = SpriteUnknown__GetSpriteSizeFromAnimRange(sprName, GRAPHICS_ENGINE_B, 13, 21);
    for (i = 0; i < MATERIAL_COUNT; i++)
    {
        u16 anim;
        animator = &material->aniName[i];

        // a set of names for each language
        switch (GetGameLanguage())
        {
            case OS_LANGUAGE_JAPANESE:
                anim = 4;
                break;

            case OS_LANGUAGE_ENGLISH:
                anim = 13;
                break;

            case OS_LANGUAGE_FRENCH:
                anim = 22;
                break;

            case OS_LANGUAGE_GERMAN:
                anim = 31;
                break;

            case OS_LANGUAGE_ITALIAN:
                anim = 40;
                break;

            case OS_LANGUAGE_SPANISH:
                anim = 49;
                break;

            default:
                anim = 13;
                break;
        }

        anim += (u16)StageClear__GetMaterialAnim(i);
        AnimatorSprite__Init(animator, sprName, anim, ANIMATOR_FLAG_NONE, GRAPHICS_ENGINE_B, PIXEL_MODE_SPRITE, VRAMSystem__AllocSpriteVram(GRAPHICS_ENGINE_B, nameSize),
                             PALETTE_MODE_SPRITE, VRAM_DB_OBJ_PLTT, SPRITE_PRIORITY_0, SPRITE_ORDER_4);
        animator->cParam.palette = PALETTE_ROW_6;
        animator->flags |= ANIMATOR_FLAG_DISABLE_DRAW;
        animator->pos.x = 0;
        animator->pos.y = 136 + 24 * i;
        AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
    }

    StageClearSparks__Create(&material->sparks, work->assets.sprGoalJewel);
    StageClearSparks__Start(&material->sparks);

    TaskCreateNoWork(StageClearMaterialReward__Main_Init, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x45, TASK_GROUP(0), "StageClearMaterialReward");

    renderCoreGFXControlB.windowManager.visible                          = GX_WNDMASK_OW;
    renderCoreGFXControlB.windowManager.registers.winOutPlane.value    = GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_OBJ;
    renderCoreGFXControlB.windowManager.registers.winOBJOutPlane.value = GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_OBJ;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x3c
	ldr r1, =0x00000EEC
	str r0, [sp, #0x2c]
	add r0, r0, r1
	str r0, [sp, #0x38]
	ldr r0, [sp, #0x2c]
	mov r1, #0x3a
	ldr r7, [r0, #0x3c]
	ldr r0, [r0, #0x40]
	str r0, [sp, #0x34]
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r4, r0
	ldr r0, [sp, #0x34]
	mov r1, #0x3a
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #1
	bl VRAMSystem__AllocSpriteVram
	mov r1, #4
	str r1, [sp]
	mov r3, #0
	str r3, [sp, #4]
	str r4, [sp, #8]
	ldr r1, =0x05000200
	str r3, [sp, #0xc]
	str r1, [sp, #0x10]
	str r3, [sp, #0x14]
	str r0, [sp, #0x18]
	ldr r0, =0x05000600
	str r3, [sp, #0x1c]
	str r0, [sp, #0x20]
	mov r0, #1
	str r0, [sp, #0x24]
	mov r0, #0xc
	str r0, [sp, #0x28]
	ldr r0, [sp, #0x38]
	ldr r1, [sp, #0x34]
	mov r2, #0x3a
	bl AnimatorSpriteDS__Init
	ldr r0, [sp, #0x38]
	mov r1, #5
	add r0, #0x90
	strh r1, [r0]
	ldr r0, [sp, #0x38]
	mov r1, #2
	add r0, #0x92
	strh r1, [r0]
	mov r1, #0
	ldr r0, [sp, #0x38]
	mov r2, r1
	bl AnimatorSpriteDS__ProcessAnimation
	mov r1, #0x97
	ldr r0, [sp, #0x38]
	lsl r1, r1, #2
	mov r5, #0
	add r4, r0, r1
_02158600:
	lsl r0, r5, #0x10
	lsr r6, r0, #0x10
	ldr r0, [sp, #0x34]
	mov r1, r6
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #1
	bl VRAMSystem__AllocSpriteVram
	mov r1, #1
	str r1, [sp]
	mov r1, #0
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	ldr r0, =0x05000600
	mov r3, #0xa1
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, r5
	add r0, #0x1a
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	str r0, [sp, #0x18]
	ldr r1, [sp, #0x34]
	mov r0, r4
	mov r2, r6
	lsl r3, r3, #4
	bl AnimatorSprite__Init
	mov r0, #2
	mov r1, #0
	str r0, [r4, #0x58]
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r5, r5, #1
	add r4, #0x6c
	cmp r5, #3
	blo _02158600
	ldr r4, [sp, #0x38]
	mov r5, #0
	add r4, #0xa4
_0215865E:
	mov r0, r5
	bl StageClear__GetMaterialAnim
	mov r6, r0
	mov r0, r7
	bl Sprite__GetSpriteSize2
	mov r1, r0
	mov r0, #1
	bl VRAMSystem__AllocSpriteVram
	mov r1, #1
	str r1, [sp]
	mov r1, #0
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	ldr r0, =0x05000600
	mov r1, r7
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, #4
	str r0, [sp, #0x18]
	mov r0, r4
	mov r2, r6
	mov r3, #0
	bl AnimatorSprite__Init
	mov r0, r4
	add r1, r5, #4
	add r0, #0x50
	strh r1, [r0]
	mov r0, #0
	strh r0, [r4, #8]
	mov r0, #0x13
	lsl r0, r0, #4
	strh r0, [r4, #0xa]
	ldr r1, [r4, #0x3c]
	mov r0, #1
	orr r0, r1
	mov r1, #0
	str r0, [r4, #0x3c]
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r5, r5, #1
	add r4, #0x64
	cmp r5, #2
	blo _0215865E
	ldr r0, [sp, #0x34]
	mov r1, #1
	mov r2, #0xd
	mov r3, #0x15
	bl SpriteUnknown__GetSpriteSizeFromAnimRange
	str r0, [sp, #0x30]
	mov r1, #0x5b
	ldr r0, [sp, #0x38]
	lsl r1, r1, #2
	mov r7, #0
	add r4, r0, r1
	mov r6, #0x88
_021586E0:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _0215870A
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_021586F6:
	.hword _02158702 - _021586F6 - 2
	.hword _02158702 - _021586F6 - 2
	.hword _02158702 - _021586F6 - 2
	.hword _02158702 - _021586F6 - 2
	.hword _02158702 - _021586F6 - 2
	.hword _02158702 - _021586F6 - 2
_02158702:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	b _0215870C
_0215870A:
	mov r0, #1
_0215870C:
	cmp r0, #5
	bhi _02158740
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0215871C:
	.hword _02158728 - _0215871C - 2
	.hword _0215872C - _0215871C - 2
	.hword _02158730 - _0215871C - 2
	.hword _02158734 - _0215871C - 2
	.hword _02158738 - _0215871C - 2
	.hword _0215873C - _0215871C - 2
_02158728:
	mov r5, #4
	b _02158742
_0215872C:
	mov r5, #0xd
	b _02158742
_02158730:
	mov r5, #0x16
	b _02158742
_02158734:
	mov r5, #0x1f
	b _02158742
_02158738:
	mov r5, #0x28
	b _02158742
_0215873C:
	mov r5, #0x31
	b _02158742
_02158740:
	mov r5, #0xd
_02158742:
	mov r0, r7
	bl StageClear__GetMaterialAnim
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	add r0, r5, r0
	lsl r0, r0, #0x10
	lsr r5, r0, #0x10
	ldr r1, [sp, #0x30]
	mov r0, #1
	bl VRAMSystem__AllocSpriteVram
	mov r1, #1
	str r1, [sp]
	mov r1, #0
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	ldr r0, =0x05000600
	mov r2, r5
	str r0, [sp, #0x10]
	mov r0, r1
	str r0, [sp, #0x14]
	mov r0, #4
	str r0, [sp, #0x18]
	ldr r1, [sp, #0x34]
	mov r0, r4
	mov r3, #0
	bl AnimatorSprite__Init
	mov r1, r4
	add r1, #0x50
	mov r0, #6
	strh r0, [r1]
	ldr r1, [r4, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r4, #0x3c]
	mov r0, #0
	strh r0, [r4, #8]
	mov r1, #0
	mov r0, r4
	mov r2, r1
	strh r6, [r4, #0xa]
	bl AnimatorSprite__ProcessAnimation
	add r7, r7, #1
	add r4, #0x64
	add r6, #0x18
	cmp r7, #2
	blo _021586E0
	mov r1, #0x3f
	ldr r0, [sp, #0x38]
	lsl r1, r1, #4
	add r0, r0, r1
	ldr r1, [sp, #0x2c]
	ldr r1, [r1, #0x44]
	bl StageClearSparks__Create
	mov r1, #0x3f
	ldr r0, [sp, #0x38]
	lsl r1, r1, #4
	add r0, r0, r1
	bl StageClearSparks__Start
	mov r1, #0
	mov r0, #0x45
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageClearMaterialReward__Main_Init
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	ldr r0, =renderCoreGFXControlB
	mov r1, #4
	str r1, [r0, #0x1c]
	mov r1, #0x13
	strb r1, [r0, #0x1a]
	mov r1, #0x12
	strb r1, [r0, #0x1b]
	add sp, #0x3c
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Gives the materials to the save and releases their sprites
NONMATCH_FUNC void StageClearMaterialReward__Destroy(StageClear *work)
{
#ifdef NON_MATCHING
    StageClearMaterial *material = &work->material;
    AnimatorSprite *animator;
    StageClearRing *ring;
    u32 given[MATERIAL_COUNT];
    u32 i;

    // the materials are given in turns, one of each
    MIi_CpuClear32(0, given, sizeof(given));
    for (i = 0; i < material->count; i++)
        given[(i * 2) / material->count]++;

    for (i = 0; i < MATERIAL_COUNT; i++)
        StageClear__GiveMaterial(material->aniIcon[i].animID, (u8)given[i]);

    AnimatorSpriteDS__Release(&material->aniJewel);

    for (ring = &material->ring[0]; ring != &material->ring[RING_COUNT]; ring++)
        AnimatorSprite__Release(&ring->animator);

    for (animator = &material->aniIcon[0]; animator != &material->aniIcon[MATERIAL_COUNT]; animator++)
        AnimatorSprite__Release(animator);

    for (animator = &material->aniName[0]; animator != &material->aniName[MATERIAL_COUNT]; animator++)
        AnimatorSprite__Release(animator);

    StageClearSparks__Release(&material->sparks);

    renderCoreGFXControlB.windowManager.visible                          = GX_WNDMASK_NONE;
    renderCoreGFXControlB.windowManager.registers.winOutPlane.value    = GX_WND_PLANEMASK_NONE;
    renderCoreGFXControlB.windowManager.registers.winOBJOutPlane.value = GX_WND_PLANEMASK_NONE;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #8
	ldr r1, =0x00000EEC
	mov r2, #8
	add r7, r0, r1
	mov r0, #0
	add r1, sp, #0
	bl MIi_CpuClear32
	mov r0, #0xe9
	lsl r0, r0, #2
	ldrh r1, [r7, r0]
	mov r4, #0
	cmp r1, #0
	bls _0215883E
	mov r5, r4
	add r6, sp, #0
_02158822:
	mov r0, r5
	bl _u32_div_f
	lsl r1, r0, #2
	ldr r0, [r6, r1]
	add r4, r4, #1
	add r0, r0, #1
	str r0, [r6, r1]
	mov r0, #0xe9
	lsl r0, r0, #2
	ldrh r1, [r7, r0]
	add r5, r5, #2
	cmp r4, r1
	blo _02158822
_0215883E:
	mov r6, #0
	add r4, sp, #0
	mov r5, r7
_02158844:
	mov r0, r5
	add r0, #0xb0
	ldr r1, [r4, #0]
	ldrh r0, [r0, #0]
	lsl r1, r1, #0x18
	lsr r1, r1, #0x18
	bl StageClear__GiveMaterial
	add r6, r6, #1
	add r4, r4, #4
	add r5, #0x64
	cmp r6, #2
	blo _02158844
	mov r0, r7
	bl AnimatorSpriteDS__Release
	mov r0, #0x97
	lsl r0, r0, #2
	add r5, r7, r0
	mov r0, #0x3a
	lsl r0, r0, #4
	add r4, r7, r0
	cmp r5, r4
	beq _02158880
_02158874:
	mov r0, r5
	bl AnimatorSprite__Release
	add r5, #0x6c
	cmp r5, r4
	bne _02158874
_02158880:
	mov r0, #0x5b
	mov r5, r7
	lsl r0, r0, #2
	add r5, #0xa4
	add r4, r7, r0
	cmp r5, r4
	beq _0215889A
_0215888E:
	mov r0, r5
	bl AnimatorSprite__Release
	add r5, #0x64
	cmp r5, r4
	bne _0215888E
_0215889A:
	mov r0, #0x5b
	lsl r0, r0, #2
	add r5, r7, r0
	add r0, #0xc8
	add r4, r7, r0
	cmp r5, r4
	beq _021588B4
_021588A8:
	mov r0, r5
	bl AnimatorSprite__Release
	add r5, #0x64
	cmp r5, r4
	bne _021588A8
_021588B4:
	mov r0, #0x3f
	lsl r0, r0, #4
	add r0, r7, r0
	bl StageClearSparks__Release
	ldr r0, =renderCoreGFXControlB
	mov r1, #0
	str r1, [r0, #0x1c]
	strb r1, [r0, #0x1a]
	strb r1, [r0, #0x1b]
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The jewel bursts: the materials fly out of it
NONMATCH_FUNC void StageClearMaterialReward__Burst(StageClear *work)
{
#ifdef NON_MATCHING
    StageClearMaterial *material = &TaskGetWork(StageClear__Singleton, StageClear)->material;
    u32 i;

    CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_FADE_TO_BLACK | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS, FLOAT_TO_FX32(0.25));
    material->aniJewel.work.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    StageClearSparks__Stop(&material->sparks);
    PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_BURST);
    StageClearMaterialOrbit__Create(material);

    for (i = 0; i < ORB_COUNT; i++)
    {
        material->pos[i].x = material->target[i].x;
        material->pos[i].y = material->target[i].y;
    }

    StageClearMaterialReward__StartRings(material);
    material->timer = 0;
    SetCurrentTaskMainEvent(StageClearMaterialReward__Main_WaitRings);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #8
	mov r5, r0
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00000EEC
	add r4, r0, r1
	mov r1, #1
	mov r0, #3
	lsl r1, r1, #0xa
	bl CreateDrawFadeTask
	ldr r1, [r4, #0x3c]
	mov r0, #1
	orr r0, r1
	str r0, [r4, #0x3c]
	mov r0, #0x3f
	lsl r0, r0, #4
	add r0, r4, r0
	bl StageClearSparks__Stop
	ldr r0, =0x00002CBC
	ldr r0, [r5, r0]
	str r0, [sp]
	mov r0, #4
	str r0, [sp, #4]
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r0, r4
	bl StageClearMaterialOrbit__Create
	mov r7, #0x92
	lsl r7, r7, #2
	mov r2, r7
	mov r5, r7
	mov r0, #0
	mov r1, r4
	sub r2, #0x14
	add r3, r7, #2
	sub r5, #0x12
_02158930:
	ldrsh r6, [r1, r7]
	add r0, r0, #1
	strh r6, [r1, r2]
	ldrsh r6, [r1, r3]
	strh r6, [r1, r5]
	add r1, r1, #4
	cmp r0, #5
	blo _02158930
	mov r0, r4
	bl StageClearMaterialReward__StartRings
	ldr r0, =0x0000126C
	mov r1, #0
	strh r1, [r4, r0]
	ldr r0, =StageClearMaterialReward__Main_WaitRings
	bl SetCurrentTaskMainEvent
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The materials start to move around their places, and their names show
NONMATCH_FUNC void StageClearMaterialOrbit__Create(StageClearMaterial *material)
{
#ifdef NON_MATCHING
    u32 i;

    material->count = StageClear__GetMaterialCount();

    for (i = 0; i < ORB_COUNT; i++)
    {
        StageClearOrb *orb = &material->orb[i];

        orb->x       = material->target[i].x;
        orb->y       = material->target[i].y;
        orb->angleX  = 0;
        orb->angleY  = ((ORB_COUNT - 1 - i) << 15) / ORB_COUNT;
        orb->speedX  = 0;
        orb->speedY  = 0x100;
        orb->radiusX = 0;
        orb->radiusY = 16;
    }

    for (i = 0; i < MATERIAL_COUNT; i++)
        material->index[i] = i;

    for (i = 0; i < MATERIAL_COUNT; i++)
        material->aniIcon[i].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;

    for (i = 0; i < MATERIAL_COUNT; i++)
        material->aniName[i].flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;

    // the same material twice is named once
    if (material->aniName[0].animID == material->aniName[1].animID)
        material->aniName[0].flags |= ANIMATOR_FLAG_DISABLE_DRAW;

    TaskCreateNoWork(StageClearMaterialOrbit__Main, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x50, TASK_GROUP(0), "StageClearMaterialOrbit");
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x10
	str r0, [sp, #0xc]
	bl StageClear__GetMaterialCount
	mov r2, #0xe9
	mov r7, #0
	ldr r1, [sp, #0xc]
	lsl r2, r2, #2
	strh r0, [r1, r2]
	ldr r0, [sp, #0xc]
	add r1, r2, #6
	add r4, r0, r1
	mov r6, r0
	mov r5, r7
_0215898A:
	mov r0, #0x92
	lsl r0, r0, #2
	ldrsh r0, [r6, r0]
	mov r1, #5
	strh r0, [r4]
	ldr r0, =0x0000024A
	ldrsh r0, [r6, r0]
	strh r0, [r4, #2]
	mov r0, #0
	strh r0, [r4, #4]
	mov r0, #4
	sub r0, r0, r7
	lsl r0, r0, #0xf
	bl _u32_div_f
	strh r0, [r4, #6]
	mov r0, #1
	strh r5, [r4, #8]
	lsl r0, r0, #8
	strh r0, [r4, #0xa]
	strb r5, [r4, #0xc]
	mov r0, #0x10
	strb r0, [r4, #0xd]
	add r7, r7, #1
	add r4, #0xe
	add r6, r6, #4
	cmp r7, #5
	blo _0215898A
	ldr r1, [sp, #0xc]
	ldr r0, =0x000003A6
_021589C6:
	strh r5, [r1, r0]
	add r5, r5, #1
	add r1, r1, #2
	cmp r5, #2
	blo _021589C6
	ldr r2, [sp, #0xc]
	mov r3, #0
	add r2, #0xa4
	mov r0, #1
_021589D8:
	ldr r1, [r2, #0x3c]
	add r3, r3, #1
	bic r1, r0
	str r1, [r2, #0x3c]
	add r2, #0x64
	cmp r3, #2
	blo _021589D8
	mov r1, #0x5b
	ldr r0, [sp, #0xc]
	lsl r1, r1, #2
	add r2, r0, r1
	mov r3, #0
	mov r0, #1
_021589F2:
	ldr r1, [r2, #0x3c]
	add r3, r3, #1
	bic r1, r0
	str r1, [r2, #0x3c]
	add r2, #0x64
	cmp r3, #2
	blo _021589F2
	mov r2, #0x5e
	lsl r2, r2, #2
	ldr r0, [sp, #0xc]
	mov r1, r2
	add r1, #0x64
	ldrh r3, [r0, r2]
	ldrh r0, [r0, r1]
	cmp r3, r0
	bne _02158A24
	mov r1, r2
	ldr r0, [sp, #0xc]
	add r1, #0x30
	ldr r1, [r0, r1]
	mov r0, #1
	orr r1, r0
	ldr r0, [sp, #0xc]
	add r2, #0x30
	str r1, [r0, r2]
_02158A24:
	mov r0, #0x50
	mov r1, #0
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageClearMaterialOrbit__Main
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	add sp, #0x10
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets off the rings of light
NONMATCH_FUNC void StageClearMaterialReward__StartRings(StageClearMaterial *material)
{
#ifdef NON_MATCHING
    u32 i;

    for (i = 0; i < RING_COUNT; i++)
    {
        material->ring[i].scale      = -FLOAT_TO_FX32(0.5) * (s32)i;
        material->ring[i].scaleSpeed = 0x8F;
    }

    material->ringWait = 1;
#else
    // clang-format off
	push {r4, r5}
	mov r1, #0x97
	lsl r1, r1, #2
	mov r3, #0
	add r4, r0, r1
	mov r1, #2
	mov r5, r3
	mov r2, #0x8f
	lsl r1, r1, #0xa
_02158A5A:
	str r5, [r4, #0x64]
	str r2, [r4, #0x68]
	add r3, r3, #1
	add r4, #0x6c
	sub r5, r5, r1
	cmp r3, #3
	blo _02158A5A
	mov r1, #0x3a
	mov r2, #1
	lsl r1, r1, #4
	str r2, [r0, r1]
	pop {r4, r5}
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Gives the icon of one of the materials of the stage
NONMATCH_FUNC s32 StageClear__GetMaterialAnim(u32 id)
{
#ifdef NON_MATCHING
    return StageClear__stageRewards[gameState.stageID].material[id];
#else
    // clang-format off
	ldr r1, =gameState
	ldrh r2, [r1, #0x28]
	lsl r1, r2, #1
	add r2, r2, r1
	ldr r1, =0x0217D315
	add r1, r1, r2
	ldrb r0, [r0, r1]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Gives how many materials are won
NONMATCH_FUNC u16 StageClear__GetMaterialCount(void)
{
#ifdef NON_MATCHING
    TaskGetWork(StageClear__Singleton, StageClear);

    u8 count = StageClear__stageRewards[gameState.stageID].count;
    if (count != 0)
        return count;

    switch (StageClear__GetRankAnim())
    {
        case ANI_RANK_S:
            return 4;

        case ANI_RANK_A:
            return 3;

        case ANI_RANK_B:
            return 2;

        case ANI_RANK_C:
            return 1;
    }

    return 1;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r0, =gameState
	ldrh r1, [r0, #0x28]
	lsl r0, r1, #1
	add r1, r1, r0
	ldr r0, =StageClear__stageRewards
	ldrb r0, [r0, r1]
	cmp r0, #0
	beq _02158AAC
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	pop {r3, pc}
_02158AAC:
	bl StageClear__GetRankAnim
	sub r0, #0x1c
	cmp r0, #3
	bhi _02158ADA
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02158AC2:
	.hword _02158ACA - _02158AC2 - 2
	.hword _02158ACE - _02158AC2 - 2
	.hword _02158AD2 - _02158AC2 - 2
	.hword _02158AD6 - _02158AC2 - 2
_02158ACA:
	mov r0, #4
	pop {r3, pc}
_02158ACE:
	mov r0, #3
	pop {r3, pc}
_02158AD2:
	mov r0, #2
	pop {r3, pc}
_02158AD6:
	mov r0, #1
	pop {r3, pc}
_02158ADA:
	mov r0, #1
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Puts materials in the save
NONMATCH_FUNC void StageClear__GiveMaterial(u32 icon, s32 amount)
{
#ifdef NON_MATCHING
    u32 material;

    switch (icon)
    {
        case SAVE_MATERIAL_BLUE:
            material = SAVE_MATERIAL_BLUE;
            break;

        case SAVE_MATERIAL_IRON:
            material = SAVE_MATERIAL_IRON;
            break;

        case SAVE_MATERIAL_GREEN:
            material = SAVE_MATERIAL_GREEN;
            break;

        case SAVE_MATERIAL_BRONZE:
            material = SAVE_MATERIAL_BRONZE;
            break;

        case SAVE_MATERIAL_RED:
            material = SAVE_MATERIAL_RED;
            break;

        case SAVE_MATERIAL_SILVER:
            material = SAVE_MATERIAL_SILVER;
            break;

        case SAVE_MATERIAL_AQUA:
            material = SAVE_MATERIAL_AQUA;
            break;

        case SAVE_MATERIAL_GOLD:
            material = SAVE_MATERIAL_GOLD;
            break;

        case 8:
            material = 8;
            break;

        default:
            material = SAVE_MATERIAL_BLUE;
            break;
    }

    SaveGame__GiveMaterial(&saveGame.stage, material, amount);
#else
    // clang-format off
	mov r2, r1
	cmp r0, #8
	bhi _02158B34
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02158AFE:
	.hword _02158B10 - _02158AFE - 2
	.hword _02158B14 - _02158AFE - 2
	.hword _02158B18 - _02158AFE - 2
	.hword _02158B1C - _02158AFE - 2
	.hword _02158B20 - _02158AFE - 2
	.hword _02158B24 - _02158AFE - 2
	.hword _02158B28 - _02158AFE - 2
	.hword _02158B2C - _02158AFE - 2
	.hword _02158B30 - _02158AFE - 2
_02158B10:
	mov r1, #0
	b _02158B36
_02158B14:
	mov r1, #1
	b _02158B36
_02158B18:
	mov r1, #2
	b _02158B36
_02158B1C:
	mov r1, #3
	b _02158B36
_02158B20:
	mov r1, #4
	b _02158B36
_02158B24:
	mov r1, #5
	b _02158B36
_02158B28:
	mov r1, #6
	b _02158B36
_02158B2C:
	mov r1, #7
	b _02158B36
_02158B30:
	mov r1, #8
	b _02158B36
_02158B34:
	mov r1, #0
_02158B36:
	ldr r3, =SaveGame__GiveMaterial
	ldr r0, =saveGame+0x00000028
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads the font and sets up the list of the best times
NONMATCH_FUNC void StageClearTimeAttackRankList__Create(StageClear *work)
{
#ifdef NON_MATCHING
    StageClearRankList *rankList = &work->rankList;
    s32 character                = work->character;
    u32 i;

    rankList->timer = 0;
    FontFile__Init(&rankList->font);
    FontFile__InitFromPath(&rankList->font, "/fnt/font_ipl.fnt", 0);
    TimeAttackRankList__Init(&rankList->list);

    for (i = 0; i < RECORD_COUNT; i++)
    {
        TimeAttackRankList__SetRecord(&rankList->list, i, SaveGame__GetTimeAttackRecord(&saveGame.timeAttack, character, StageClear__GetTimeAttackStageID(), (u8)(i + 1)),
                                      character);
    }

    rankList->list.area.top     = 64;
    rankList->list.area.bottom  = 160;
    TimeAttackRankList__Create(&rankList->list, 0, TRUE, 0, PALETTE_ROW_8, &rankList->font);

    rankList->task = TaskCreateNoWork(StageClearTimeAttackRankList__Main, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x48, TASK_GROUP(0),
                                      "StageClearTimeAttackRankList");
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x10
	ldr r1, =0x0000215C
	ldr r6, [r0, #8]
	add r4, r0, r1
	str r4, [sp, #0xc]
	mov r1, #0x65
	ldr r0, [sp, #0xc]
	mov r2, #0
	lsl r1, r1, #4
	strh r2, [r0, r1]
	add r0, r0, #4
	add r4, #0x90
	bl FontFile__Init
	ldr r0, [sp, #0xc]
	ldr r1, =aFntFontIplFnt_0
	add r0, r0, #4
	mov r2, #0
	bl FontFile__InitFromPath
	mov r0, r4
	bl TimeAttackRankList__Init
	lsl r0, r6, #0x18
	mov r5, #0
	lsr r7, r0, #0x18
_02158B7A:
	bl StageClear__GetTimeAttackStageID
	add r3, r5, #1
	mov r2, r0
	lsl r3, r3, #0x18
	ldr r0, =saveGame+0x00000898
	mov r1, r7
	lsr r3, r3, #0x18
	bl SaveGame__GetTimeAttackRecord
	lsl r1, r5, #0x10
	mov r2, r0
	mov r0, r4
	lsr r1, r1, #0x10
	mov r3, r6
	bl TimeAttackRankList__SetRecord
	add r5, r5, #1
	cmp r5, #5
	blo _02158B7A
	mov r0, #0x59
	mov r1, #0x40
	lsl r0, r0, #4
	strh r1, [r4, r0]
	mov r1, #0xa0
	add r0, r0, #4
	strh r1, [r4, r0]
	mov r0, #8
	str r0, [sp]
	ldr r0, [sp, #0xc]
	mov r1, #0
	add r0, r0, #4
	str r0, [sp, #4]
	mov r0, r4
	mov r2, #1
	mov r3, r1
	bl TimeAttackRankList__Create
	mov r1, #0
	mov r0, #0x48
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageClearTimeAttackRankList__Main
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	ldr r1, [sp, #0xc]
	str r0, [r1]
	add sp, #0x10
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the list of the best times
NONMATCH_FUNC void StageClearTimeAttackRankList__Destroy(StageClear *work)
{
#ifdef NON_MATCHING
    TimeAttackRankList__Destroy(&work->rankList.list);
    FontFile__Release(&work->rankList.font);
#else
    // clang-format off
	push {r4, lr}
	ldr r1, =0x0000215C
	add r4, r0, r1
	mov r0, r4
	add r0, #0x90
	bl TimeAttackRankList__Destroy
	add r0, r4, #4
	bl FontFile__Release
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads what the question about the replay needs
NONMATCH_FUNC void StageClearReplayPrompt__LoadAssets(StageClear *work)
{
#ifdef NON_MATCHING
    FontWindow__Init(&work->rankList.window);
    FontWindow__LoadFromFile(&work->rankList.window, "/fnt/font_all.fnt", 1, TRUE);
    ConfirmDialog__Init(&work->rankList.dialog);
#else
    // clang-format off
	push {r4, lr}
	ldr r1, =0x000027B0
	add r4, r0, r1
	mov r0, #0xe1
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindow__Init
	mov r0, #0xe1
	lsl r0, r0, #2
	mov r2, #1
	ldr r1, =aFntFontAllFnt_2_ovl03
	add r0, r4, r0
	mov r3, r2
	bl FontWindow__LoadFromFile
	add r0, r4, #4
	bl ConfirmDialog__Init
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases it
NONMATCH_FUNC void StageClearReplayPrompt__ReleaseAssets(StageClear *work)
{
#ifdef NON_MATCHING
    if (work->rankList.taskPrompt != NULL)
    {
        StageClearPrompt *prompt = TaskGetWork(work->rankList.taskPrompt, StageClearPrompt);
        prompt->dialog           = NULL;
        work->rankList.taskPrompt = NULL;
    }

    ConfirmDialog__Release(&work->rankList.dialog);
    FontWindow__Release(&work->rankList.window);
#else
    // clang-format off
	push {r4, lr}
	ldr r1, =0x000027B0
	add r4, r0, r1
	ldr r0, [r4, #0]
	cmp r0, #0
	beq _02158C56
	bl GetTaskWork_
	mov r1, #0
	str r1, [r0, #4]
	str r1, [r4]
_02158C56:
	add r0, r4, #4
	bl ConfirmDialog__Release
	mov r0, #0xe1
	lsl r0, r0, #2
	add r0, r4, r0
	bl FontWindow__Release
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Creates the task that asks about the replay
NONMATCH_FUNC void StageClearReplayPrompt__Create(StageClear *work)
{
#ifdef NON_MATCHING
    work->rankList.taskPrompt =
        TaskCreate(StageClearReplayPrompt__Main, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x44, TASK_GROUP(0), StageClearPrompt);

    StageClearPrompt *prompt = TaskGetWork(work->rankList.taskPrompt, StageClearPrompt);
    prompt->timer            = DIALOG_DELAY;
    prompt->dialog           = &work->rankList.dialog;
    prompt->window           = &work->rankList.window;
    prompt->askSaveReplay    = work->rank.askSaveReplay;
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0xc
	mov r5, r0
	ldr r0, =0x000027B0
	mov r1, #0
	add r4, r5, r0
	mov r0, #0x44
	str r0, [sp]
	str r1, [sp, #4]
	mov r0, #0x10
	str r0, [sp, #8]
	ldr r0, =StageClearReplayPrompt__Main
	mov r2, r1
	mov r3, r1
	bl TaskCreate_
	ldr r1, =0x000027B0
	str r0, [r5, r1]
	ldr r0, [r5, r1]
	bl GetTaskWork_
	mov r1, #0x1e
	str r1, [r0]
	add r1, r4, #4
	str r1, [r0, #4]
	mov r1, #0xe1
	lsl r1, r1, #2
	add r1, r4, r1
	str r1, [r0, #8]
	mov r1, #0x3a
	lsl r1, r1, #6
	ldr r1, [r5, r1]
	str r1, [r0, #0xc]
	add sp, #0xc
	pop {r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Gives the stage of the time attack
NONMATCH_FUNC u8 StageClear__GetTimeAttackStageID(void)
{
#ifdef NON_MATCHING
    return StageClear__stageInfo[gameState.stageID].recordStage;
#else
    // clang-format off
	ldr r0, =gameState
	ldrh r0, [r0, #0x28]
	lsl r1, r0, #1
	ldr r0, =StageClear__stageInfo
	ldrh r0, [r0, r1]
	asr r0, r0, #8
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Gives the leaderboard of the stage
NONMATCH_FUNC s32 StageClear__GetLeaderboardID(void)
{
#ifdef NON_MATCHING
    return MenuHelpers__GetLeaderboardIDFromStageID(gameState.stageID);
#else
    // clang-format off
	ldr r0, =gameState
	ldr r3, =MenuHelpers__GetLeaderboardIDFromStageID
	ldrh r0, [r0, #0x28]
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws a number from its last digit, ending where its digits would end
NONMATCH_FUNC void StageClear__DrawNumber(AnimatorSprite *aniDigits, s16 x, s16 y, u16 spacing, u16 digitCount, BOOL showAll, u32 number)
{
#ifdef NON_MATCHING
    u32 i;

    x += spacing * digitCount;
    for (i = 0; i < digitCount; i++)
    {
        AnimatorSprite *animator = &aniDigits[number % 10];

        x -= spacing;
        animator->pos.x = x;
        animator->pos.y = y;
        AnimatorSprite__DrawFrame(animator);

        number /= 10;
        if (!showAll && number == 0)
            break;
    }
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	str r0, [sp]
	ldr r0, [sp, #0x24]
	str r2, [sp, #4]
	str r0, [sp, #0x24]
	str r3, [sp, #8]
	add r0, sp, #0x10
	ldrh r7, [r0, #0x10]
	ldr r0, [sp, #8]
	mov r5, r1
	mov r1, r0
	mul r1, r7
	add r0, r5, r1
	lsl r0, r0, #0x10
	ldr r4, [sp, #0x28]
	asr r5, r0, #0x10
	mov r6, #0
	cmp r7, #0
	bls _02158D4E
_02158D10:
	mov r0, r4
	mov r1, #0xa
	bl _u32_div_f
	mov r2, r1
	ldr r1, [sp, #8]
	mov r0, #0x64
	mul r2, r0
	ldr r0, [sp]
	sub r1, r5, r1
	lsl r1, r1, #0x10
	add r0, r0, r2
	asr r5, r1, #0x10
	strh r5, [r0, #8]
	ldr r1, [sp, #4]
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r0, r4
	mov r1, #0xa
	bl _u32_div_f
	mov r4, r0
	ldr r0, [sp, #0x24]
	cmp r0, #0
	bne _02158D48
	cmp r4, #0
	beq _02158D4E
_02158D48:
	add r6, r6, #1
	cmp r6, r7
	blo _02158D10
_02158D4E:
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws a time as minutes, seconds and hundredths
NONMATCH_FUNC void StageClear__DrawTime(AnimatorSprite *aniDigits, AnimatorSprite *aniSeparator, s16 x, s16 y, u16 spacing, u32 time)
{
#ifdef NON_MATCHING
    u16 minutes;
    u16 seconds;
    u16 centiseconds;
    u32 value;
    u32 i;
    AnimatorSprite *animator;

    x += spacing * 7;
    AkUtilFrameToTime(time, &minutes, &seconds, &centiseconds);

    value = centiseconds;
    for (i = 0; i < 2; i++)
    {
        animator = &aniDigits[value % 10];
        x -= spacing;
        animator->pos.x = x;
        animator->pos.y = y;
        AnimatorSprite__DrawFrame(animator);
        value /= 10;
    }

    x -= spacing;
    aniSeparator[1].pos.x = x;
    aniSeparator[1].pos.y = y;
    AnimatorSprite__DrawFrame(&aniSeparator[1]);

    value = seconds;
    for (i = 0; i < 2; i++)
    {
        animator = &aniDigits[value % 10];
        x -= spacing;
        animator->pos.x = x;
        animator->pos.y = y;
        AnimatorSprite__DrawFrame(animator);
        value /= 10;
    }

    x -= spacing;
    aniSeparator[0].pos.x = x;
    aniSeparator[0].pos.y = y;
    AnimatorSprite__DrawFrame(&aniSeparator[0]);

    animator        = &aniDigits[minutes % 10];
    animator->pos.x = x - spacing;
    animator->pos.y = y;
    AnimatorSprite__DrawFrame(animator);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x18
	ldr r6, [sp, #0x30]
	str r0, [sp]
	mov r0, #7
	mov r4, r2
	mul r0, r6
	add r0, r4, r0
	lsl r0, r0, #0x10
	add r2, sp, #0x10
	str r1, [sp, #4]
	mov r7, r3
	ldr r5, [sp, #0x34]
	asr r4, r0, #0x10
	mov r0, r5
	add r1, sp, #0x14
	add r2, #2
	add r3, sp, #0x10
	bl AkUtilFrameToTime
	add r0, sp, #0x10
	ldrh r5, [r0, #0]
	mov r0, #0
	str r0, [sp, #0xc]
_02158D84:
	mov r0, r5
	mov r1, #0xa
	bl _u32_div_f
	mov r2, r1
	mov r0, #0x64
	mul r2, r0
	ldr r0, [sp]
	sub r1, r4, r6
	lsl r1, r1, #0x10
	add r0, r0, r2
	asr r4, r1, #0x10
	strh r4, [r0, #8]
	strh r7, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r0, r5
	mov r1, #0xa
	bl _u32_div_f
	mov r5, r0
	ldr r0, [sp, #0xc]
	add r0, r0, #1
	str r0, [sp, #0xc]
	cmp r0, #2
	blo _02158D84
	ldr r0, [sp, #4]
	sub r1, r4, r6
	lsl r1, r1, #0x10
	add r0, #0x64
	asr r4, r1, #0x10
	strh r4, [r0, #8]
	strh r7, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	add r0, sp, #0x10
	ldrh r5, [r0, #2]
	mov r0, #0
	str r0, [sp, #8]
_02158DD2:
	mov r0, r5
	mov r1, #0xa
	bl _u32_div_f
	mov r2, r1
	mov r0, #0x64
	mul r2, r0
	ldr r0, [sp]
	sub r1, r4, r6
	lsl r1, r1, #0x10
	add r0, r0, r2
	asr r4, r1, #0x10
	strh r4, [r0, #8]
	strh r7, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r0, r5
	mov r1, #0xa
	bl _u32_div_f
	mov r5, r0
	ldr r0, [sp, #8]
	add r0, r0, #1
	str r0, [sp, #8]
	cmp r0, #2
	blo _02158DD2
	sub r0, r4, r6
	lsl r0, r0, #0x10
	asr r4, r0, #0x10
	ldr r0, [sp, #4]
	strh r4, [r0, #8]
	strh r7, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	add r0, sp, #0x10
	ldrh r0, [r0, #4]
	mov r1, #0xa
	bl _u32_div_f
	mov r2, r1
	mov r0, #0x64
	mul r2, r0
	ldr r0, [sp]
	sub r1, r4, r6
	add r0, r0, r2
	strh r1, [r0, #8]
	strh r7, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	add sp, #0x18
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Creates a task that moves a number
NONMATCH_FUNC Task *StageClearMover__Create(void *target, s16 type, s16 start, s16 end, u16 delay, s16 step, u16 power, StageClearMoverCallback callback, Task **userData)
{
#ifdef NON_MATCHING
    Task *task = TaskCreate(StageClearMover__Main, StageClearMover__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x61, TASK_GROUP(0), StageClearMover);

    StageClearMover *work = TaskGetWork(task, StageClearMover);
    MIi_CpuClear16(0, work, sizeof(*work));

    work->target   = target;
    work->type     = type;
    work->start    = start;
    work->end      = end;
    work->delay    = delay;
    work->step     = step;
    work->power    = power;
    work->callback = callback;
    work->userData = userData;

    return task;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x14
	mov r5, r0
	mov r7, r2
	str r3, [sp, #0xc]
	mov r0, #0x61
	str r0, [sp]
	mov r2, #0
	mov r6, r1
	str r2, [sp, #4]
	mov r0, #0x1c
	str r0, [sp, #8]
	ldr r0, =StageClearMover__Main
	ldr r1, =StageClearMover__Destructor
	mov r3, r2
	bl TaskCreate_
	str r0, [sp, #0x10]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	mov r1, r4
	mov r2, #0x1c
	bl MIi_CpuClear16
	str r5, [r4]
	strh r6, [r4, #4]
	strh r7, [r4, #6]
	ldr r0, [sp, #0xc]
	add r1, sp, #0x18
	strh r0, [r4, #8]
	ldrh r0, [r1, #0x10]
	strh r0, [r4, #0xa]
	mov r0, #0x14
	ldrsh r0, [r1, r0]
	strh r0, [r4, #0xe]
	ldrh r0, [r1, #0x18]
	strh r0, [r4, #0x10]
	ldr r0, [sp, #0x34]
	str r0, [r4, #0x14]
	ldr r0, [sp, #0x38]
	str r0, [r4, #0x18]
	ldr r0, [sp, #0x10]
	add sp, #0x14
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Leaves the number at its last value and tells whoever asked
NONMATCH_FUNC void StageClearMover__Destructor(Task *task)
{
#ifdef NON_MATCHING
    StageClearMover *work = TaskGetWork(task, StageClearMover);

    if (work->target != NULL)
    {
        if (work->type == MOVER_TYPE_S16)
            *(s16 *)work->target = work->end;
        else if (work->type == MOVER_TYPE_S32)
            *(s32 *)work->target = work->end;
    }

    if (work->callback != NULL)
        work->callback(work, work->userData);
#else
    // clang-format off
	push {r3, lr}
	bl GetTaskWork_
	ldr r1, [r0, #0]
	cmp r1, #0
	beq _02158EC2
	mov r2, #4
	ldrsh r2, [r0, r2]
	cmp r2, #2
	bne _02158EB8
	mov r2, #8
	ldrsh r2, [r0, r2]
	strh r2, [r1]
	b _02158EC2
_02158EB8:
	cmp r2, #4
	bne _02158EC2
	mov r2, #8
	ldrsh r2, [r0, r2]
	str r2, [r1]
_02158EC2:
	ldr r2, [r0, #0x14]
	cmp r2, #0
	beq _02158ECC
	ldr r1, [r0, #0x18]
	blx r2
_02158ECC:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Forgets the task that moved a part of the bar
NONMATCH_FUNC void StageClearHeader__MoverCallback(StageClearMover *mover, Task **task)
{
#ifdef NON_MATCHING
    if (task != NULL)
        *task = NULL;
#else
    // clang-format off
	cmp r1, #0
	beq _02158ED8
	mov r0, #0
	str r0, [r1]
_02158ED8:
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Plays the sound of a bonus in place and forgets the task that moved it
NONMATCH_FUNC void StageClearStageScoreTally__MoverCallback_Bonus(StageClearMover *mover, Task **task)
{
#ifdef NON_MATCHING
    StageClear *work = TaskGetWork(StageClear__Singleton, StageClear);

    PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_BONUS_ENTER);

    if (task != NULL)
        *task = NULL;
#else
    // clang-format off
	push {r4, lr}
	sub sp, #8
	ldr r0, =StageClear__Singleton
	mov r4, r1
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00002CBC
	ldr r0, [r0, r1]
	str r0, [sp]
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	mov r3, r1
	str r0, [sp, #4]
	bl PlaySfxEx
	cmp r4, #0
	beq _02158F06
	mov r0, #0
	str r0, [r4]
_02158F06:
	add sp, #8
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Goes from a value to another with the middle at half the time: t goes from 0 to 1, fx
NONMATCH_FUNC s32 StageClear__EaseInOut(s32 start, s32 end, s16 t, s32 power)
{
#ifdef NON_MATCHING
    s32 value = (start + end) / 2;

    if (t < FLOAT_TO_FX32(0.5))
    {
        s16 half = t * 2;
        do
        {
            value = start + MultiplyFX(value - start, half);
        } while (power-- != 0);
    }
    else if (t > FLOAT_TO_FX32(0.5))
    {
        s16 half = t * 2 - FLOAT_TO_FX32(1.0);
        do
        {
            value = value + MultiplyFX(end - value, half);
        } while (power-- != 0);
    }

    return value;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x10
	mov r6, r0
	mov r7, r1
	add r1, r6, r7
	lsr r0, r1, #0x1f
	add r0, r1, r0
	asr r4, r0, #1
	mov r0, #2
	lsl r0, r0, #0xa
	mov r5, r3
	cmp r2, r0
	bge _02158F64
	lsl r0, r2, #0x11
	asr r0, r0, #0x10
	str r0, [sp]
	asr r0, r0, #0x1f
	str r0, [sp, #4]
_02158F38:
	sub r0, r4, r6
	ldr r2, [sp]
	ldr r3, [sp, #4]
	asr r1, r0, #0x1f
	bl _ull_mul
	mov r2, #2
	lsl r2, r2, #0xa
	add r2, r0, r2
	ldr r0, =0x00000000
	adc r1, r0
	lsl r0, r1, #0x14
	lsr r1, r2, #0xc
	orr r1, r0
	mov r0, r5
	add r4, r6, r1
	sub r5, r5, #1
	cmp r0, #0
	bne _02158F38
	add sp, #0x10
	mov r0, r4
	pop {r3, r4, r5, r6, r7, pc}
_02158F64:
	ble _02158FA2
	lsl r1, r2, #1
	lsl r0, r0, #1
	sub r0, r1, r0
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	str r0, [sp, #8]
	asr r0, r0, #0x1f
	str r0, [sp, #0xc]
_02158F76:
	sub r0, r7, r4
	ldr r2, [sp, #8]
	ldr r3, [sp, #0xc]
	asr r1, r0, #0x1f
	bl _ull_mul
	mov r2, #2
	lsl r2, r2, #0xa
	add r2, r0, r2
	ldr r0, =0x00000000
	adc r1, r0
	lsl r0, r1, #0x14
	lsr r1, r2, #0xc
	orr r1, r0
	mov r0, r5
	add r4, r4, r1
	sub r5, r5, #1
	cmp r0, #0
	bne _02158F76
	add sp, #0x10
	mov r0, r4
	pop {r3, r4, r5, r6, r7, pc}
_02158FA2:
	mov r0, r4
	add sp, #0x10
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the sparks around the jewel
NONMATCH_FUNC void StageClearSparks__Create(StageClearSparks *sparks, void *file)
{
#ifdef NON_MATCHING
    u32 i;

    for (i = 0; i < SPARK_COUNT; i++)
    {
        StageClearSpark *spark = &sparks->spark[i];
        u16 anim               = i % SPARK_SHAPES;

        VRAMPixelKey vramMain = VRAMSystem__AllocSpriteVram(GRAPHICS_ENGINE_A, Sprite__GetSpriteSize2FromAnim(file, anim));
        VRAMPixelKey vramSub  = VRAMSystem__AllocSpriteVram(GRAPHICS_ENGINE_B, Sprite__GetSpriteSize2FromAnim(file, anim));
        AnimatorSpriteDS__Init(&spark->animator, file, anim, ANIMATORSPRITEDS_FLAG_NONE, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, PIXEL_MODE_SPRITE, vramMain,
                               PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, PIXEL_MODE_SPRITE, vramSub, PALETTE_MODE_SPRITE, VRAM_DB_OBJ_PLTT, SPRITE_PRIORITY_1, SPRITE_ORDER_12);
        spark->animator.cParam[0].palette = PALETTE_ROW_6;
        spark->animator.cParam[1].palette   = PALETTE_ROW_3;

        if (TaskGetWork(StageClear__Singleton, StageClear)->mode == CLEAR_MODE_MISSION)
            spark->animator.flags |= ANIMATORSPRITEDS_FLAG_DISABLE_A;
    }

    sparks->active = FALSE;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x34
	str r0, [sp, #0x2c]
	mov r5, r1
	mov r6, #0
	mov r4, r0
_02158FB8:
	mov r0, r6
	mov r1, #0xa
	bl _u32_div_f
	lsl r0, r1, #0x10
	lsr r7, r0, #0x10
	mov r0, r5
	mov r1, r7
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	str r0, [sp, #0x30]
	mov r0, r5
	mov r1, r7
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #1
	bl VRAMSystem__AllocSpriteVram
	mov r1, #2
	lsl r1, r1, #0xa
	str r1, [sp]
	mov r1, #0
	str r1, [sp, #4]
	ldr r1, [sp, #0x30]
	mov r2, r7
	str r1, [sp, #8]
	mov r1, #0
	str r1, [sp, #0xc]
	ldr r1, =0x05000200
	mov r3, #0
	str r1, [sp, #0x10]
	mov r1, #0
	str r1, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r1
	str r0, [sp, #0x1c]
	ldr r0, =0x05000600
	mov r1, r5
	str r0, [sp, #0x20]
	mov r0, #1
	str r0, [sp, #0x24]
	mov r0, #0xc
	str r0, [sp, #0x28]
	mov r0, r4
	bl AnimatorSpriteDS__Init
	mov r1, r4
	add r1, #0x90
	mov r0, #6
	strh r0, [r1]
	mov r1, r4
	add r1, #0x92
	mov r0, #3
	strh r0, [r1]
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r0, [r0, #0]
	cmp r0, #2
	bne _02159044
	ldr r1, [r4, #0x64]
	mov r0, #1
	orr r0, r1
	str r0, [r4, #0x64]
_02159044:
	add r6, r6, #1
	add r4, #0xb8
	cmp r6, #0x14
	blo _02158FB8
	mov r1, #0xe6
	ldr r0, [sp, #0x2c]
	mov r2, #0
	lsl r1, r1, #4
	str r2, [r0, r1]
	add sp, #0x34
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the sparks
NONMATCH_FUNC void StageClearSparks__Release(StageClearSparks *sparks)
{
#ifdef NON_MATCHING
    StageClearSpark *spark;

    for (spark = &sparks->spark[0]; spark != &sparks->spark[SPARK_COUNT]; spark++)
        AnimatorSpriteDS__Release(&spark->animator);

    sparks->active = FALSE;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r6, r0
	mov r0, #0xe6
	mov r5, r6
	lsl r0, r0, #4
	beq _02159082
	add r4, r6, r0
_02159076:
	mov r0, r5
	bl AnimatorSpriteDS__Release
	add r5, #0xb8
	cmp r5, r4
	bne _02159076
_02159082:
	mov r0, #0xe6
	mov r1, #0
	lsl r0, r0, #4
	str r1, [r6, r0]
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Starts the sparks one after the other
NONMATCH_FUNC void StageClearSparks__Start(StageClearSparks *sparks)
{
#ifdef NON_MATCHING
    u32 i;

    for (i = 0; i < SPARK_COUNT; i++)
    {
        sparks->spark[i].delay   = i + 1;
        sparks->spark[i].repeats = 0;
    }

    sparks->gravity.x = 0;
    sparks->gravity.y = 0;
    sparks->active    = TRUE;
#else
    // clang-format off
	push {r3, r4}
	mov r2, #0
	mov r4, r0
	mov r3, r2
_02159094:
	mov r1, r4
	add r2, r2, #1
	add r1, #0xb4
	strb r2, [r1]
	mov r1, r4
	add r1, #0xb5
	add r4, #0xb8
	strb r3, [r1]
	cmp r2, #0x14
	blo _02159094
	ldr r2, =0x00000E74
	str r3, [r0, r2]
	add r1, r2, #4
	str r3, [r0, r1]
	mov r1, #1
	sub r2, #0x14
	str r1, [r0, r2]
	pop {r3, r4}
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// No more sparks come out
NONMATCH_FUNC void StageClearSparks__Stop(StageClearSparks *sparks)
{
#ifdef NON_MATCHING
    sparks->active = FALSE;
#else
    // clang-format off
	mov r1, #0xe6
	mov r2, #0
	lsl r1, r1, #4
	str r2, [r0, r1]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Moves the sparks, and throws again the ones that have ended
NONMATCH_FUNC void StageClearSparks__Process(StageClearSparks *sparks)
{
#ifdef NON_MATCHING
    StageClearSpark *spark;

    for (spark = &sparks->spark[0]; spark != &sparks->spark[SPARK_COUNT]; spark++)
    {
        if ((spark->animator.work.flags & ANIMATOR_FLAG_DID_FINISH) != 0)
        {
            if (spark->repeats == 0)
            {
                AnimatorSpriteDS__SetAnimation(&spark->animator, spark->animator.work.animID);
                spark->delay   = 1;
                spark->repeats = 0;
            }
            else
            {
                AnimatorSpriteDS__SetAnimation(&spark->animator, spark->animator.work.animID);
                spark->repeats--;
            }
        }

        if (spark->delay == 0)
        {
            AnimatorSpriteDS__ProcessAnimation(&spark->animator, NULL, NULL);
            spark->pos.x += spark->speed.x;
            spark->pos.y += spark->speed.y;
            spark->speed.x += sparks->gravity.x;
            spark->speed.y += sparks->gravity.y;
        }
        else if (sparks->active)
        {
            if (--spark->delay == 0)
            {
                u16 angle   = mtMathRand();
                fx32 speed  = mtMathRand() % SPARK_SPEED_RANGE + SPARK_SPEED_MIN;
                spark->pos.x = sparks->origin.x;
                spark->pos.y = sparks->origin.y;
                spark->speed.x = MultiplyFX(SinFX(angle), speed);
                spark->speed.y = MultiplyFX(CosFX(angle), speed);
                AnimatorSpriteDS__ProcessAnimation(&spark->animator, NULL, NULL);
            }
        }
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #8
	mov r5, r0
	mov r0, #0xe6
	mov r4, r5
	lsl r0, r0, #4
	bne _021590DC
	b _0215925E
_021590DC:
	add r0, r5, r0
	str r0, [sp, #4]
_021590E0:
	mov r0, #1
	ldr r1, [r4, #0x3c]
	lsl r0, r0, #0x1e
	tst r0, r1
	beq _02159124
	mov r0, r4
	add r0, #0xb5
	ldrb r0, [r0, #0]
	cmp r0, #0
	bne _0215910E
	ldrh r1, [r4, #0xc]
	mov r0, r4
	bl AnimatorSpriteDS__SetAnimation
	mov r1, r4
	add r1, #0xb4
	mov r0, #1
	strb r0, [r1]
	mov r1, r4
	add r1, #0xb5
	mov r0, #0
	strb r0, [r1]
	b _02159124
_0215910E:
	ldrh r1, [r4, #0xc]
	mov r0, r4
	bl AnimatorSpriteDS__SetAnimation
	mov r0, r4
	add r0, #0xb5
	ldrb r0, [r0, #0]
	sub r1, r0, #1
	mov r0, r4
	add r0, #0xb5
	strb r1, [r0]
_02159124:
	mov r0, r4
	add r0, #0xb4
	ldrb r0, [r0, #0]
	cmp r0, #0
	bne _02159186
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSpriteDS__ProcessAnimation
	mov r0, r4
	add r0, #0xa4
	ldr r1, [r0, #0]
	mov r0, r4
	add r0, #0xac
	ldr r0, [r0, #0]
	add r1, r1, r0
	mov r0, r4
	add r0, #0xa4
	str r1, [r0]
	mov r0, r4
	add r0, #0xa8
	ldr r1, [r0, #0]
	mov r0, r4
	add r0, #0xb0
	ldr r0, [r0, #0]
	add r1, r1, r0
	mov r0, r4
	add r0, #0xa8
	str r1, [r0]
	mov r0, r4
	add r0, #0xac
	ldr r1, [r0, #0]
	ldr r0, =0x00000E74
	ldr r0, [r5, r0]
	add r1, r1, r0
	mov r0, r4
	add r0, #0xac
	str r1, [r0]
	mov r0, r4
	add r0, #0xb0
	ldr r1, [r0, #0]
	ldr r0, =0x00000E78
	ldr r0, [r5, r0]
	add r1, r1, r0
	mov r0, r4
	add r0, #0xb0
	str r1, [r0]
	b _02159254
_02159186:
	mov r0, #0xe6
	lsl r0, r0, #4
	ldr r0, [r5, r0]
	cmp r0, #0
	beq _02159254
	mov r0, r4
	add r0, #0xb4
	ldrb r0, [r0, #0]
	sub r1, r0, #1
	mov r0, r4
	add r0, #0xb4
	strb r1, [r0]
	mov r0, r4
	add r0, #0xb4
	ldrb r0, [r0, #0]
	cmp r0, #0
	bne _02159254
	ldr r0, =_mt_math_rand
	ldr r1, [r0, #0]
	ldr r0, =0x00196225
	mov r2, r1
	mul r2, r0
	ldr r0, =0x3C6EF35F
	add r0, r2, r0
	lsr r1, r0, #0x10
	lsl r1, r1, #0x10
	lsr r7, r1, #0x10
	ldr r1, =0x00196225
	mul r1, r0
	ldr r0, =0x3C6EF35F
	add r1, r1, r0
	ldr r0, =_mt_math_rand
	str r1, [r0]
	lsr r0, r1, #0x10
	lsl r0, r0, #0x10
	mov r1, #0xe
	lsr r0, r0, #0x10
	lsl r1, r1, #0xa
	bl _s32_div_f
	mov r0, #2
	lsl r0, r0, #0xa
	add r6, r1, r0
	ldr r0, =0x00000E64
	mov r2, r6
	ldr r1, [r5, r0]
	mov r0, r4
	add r0, #0xa4
	str r1, [r0]
	ldr r0, =0x00000E68
	ldr r1, [r5, r0]
	mov r0, r4
	add r0, #0xa8
	str r1, [r0]
	lsl r0, r7, #0x10
	lsr r0, r0, #0x10
	asr r0, r0, #4
	asr r7, r6, #0x1f
	ldr r1, =FX_SinCosTable_
	lsl r0, r0, #2
	add r1, r1, r0
	str r1, [sp]
	ldr r1, =FX_SinCosTable_
	mov r3, r7
	ldrsh r0, [r1, r0]
	asr r1, r0, #0x1f
	bl _ull_mul
	mov r2, #2
	lsl r2, r2, #0xa
	add r0, r0, r2
	ldr r2, =0x00000000
	adc r1, r2
	lsr r2, r0, #0xc
	lsl r1, r1, #0x14
	mov r0, r4
	orr r2, r1
	add r0, #0xac
	str r2, [r0]
	ldr r1, [sp]
	mov r0, #2
	ldrsh r0, [r1, r0]
	mov r2, r6
	mov r3, r7
	asr r1, r0, #0x1f
	bl _ull_mul
	mov r2, #2
	lsl r2, r2, #0xa
	add r2, r0, r2
	ldr r0, =0x00000000
	adc r1, r0
	lsl r0, r1, #0x14
	lsr r1, r2, #0xc
	orr r1, r0
	mov r0, r4
	add r0, #0xb0
	str r1, [r0]
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSpriteDS__ProcessAnimation
_02159254:
	ldr r0, [sp, #4]
	add r4, #0xb8
	cmp r4, r0
	beq _0215925E
	b _021590E0
_0215925E:
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the sparks that are out
NONMATCH_FUNC void StageClearSparks__Draw(StageClearSparks *sparks)
{
#ifdef NON_MATCHING
    StageClearSpark *spark;

    for (spark = &sparks->spark[0]; spark != &sparks->spark[SPARK_COUNT]; spark++)
    {
        if (spark->delay == 0)
        {
            spark->animator.position[0].x = FX32_TO_WHOLE(spark->pos.x);
            spark->animator.position[0].y = FX32_TO_WHOLE(spark->pos.y) - SPARK_SCREEN_GAP;
            spark->animator.position[1].x = FX32_TO_WHOLE(spark->pos.x);
            spark->animator.position[1].y = FX32_TO_WHOLE(spark->pos.y);
            AnimatorSpriteDS__DrawFrame(&spark->animator);
        }
    }
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r5, r0
	mov r0, #0xe6
	lsl r0, r0, #4
	beq _021592E8
	mov r6, #0x11
	add r4, r5, r0
	lsl r6, r6, #4
_02159298:
	mov r0, r5
	add r0, #0xb4
	ldrb r0, [r0, #0]
	cmp r0, #0
	bne _021592E2
	mov r0, r5
	add r0, #0xa4
	ldr r0, [r0, #0]
	asr r1, r0, #0xc
	mov r0, r5
	add r0, #0x68
	strh r1, [r0]
	mov r0, r5
	add r0, #0xa8
	ldr r0, [r0, #0]
	asr r0, r0, #0xc
	sub r1, r0, r6
	mov r0, r5
	add r0, #0x6a
	strh r1, [r0]
	mov r0, r5
	add r0, #0xa4
	ldr r0, [r0, #0]
	asr r1, r0, #0xc
	mov r0, r5
	add r0, #0x6c
	strh r1, [r0]
	mov r0, r5
	add r0, #0xa8
	ldr r0, [r0, #0]
	asr r1, r0, #0xc
	mov r0, r5
	add r0, #0x6e
	strh r1, [r0]
	mov r0, r5
	bl AnimatorSpriteDS__DrawFrame
_021592E2:
	add r5, #0xb8
	cmp r5, r4
	bne _02159298
_021592E8:
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Gives the bonus of the tricks
NONMATCH_FUNC u32 StageClear__GetTrickBonus(s32 stage, u32 trickBonus)
{
#ifdef NON_MATCHING
    u32 i;

    for (i = 0; i < BONUS_STEP_COUNT; i++)
    {
        if (trickBonus < StageClear__trickBonusThresholds[stage][i])
            return StageClear__trickBonusTable[i];
    }

    return TRICK_BONUS_MAX;
#else
    // clang-format off
	push {r3, r4}
	mov r2, #0x12
	ldr r3, =StageClear__trickBonusThresholds
	mul r2, r0
	mov r4, #0
	add r2, r3, r2
_021592F8:
	ldrh r0, [r2, #0]
	cmp r1, r0
	bhs _02159308
	ldr r0, =StageClear__trickBonusTable
	lsl r1, r4, #2
	ldr r0, [r0, r1]
	pop {r3, r4}
	bx lr
_02159308:
	add r4, r4, #1
	add r2, r2, #2
	cmp r4, #9
	blo _021592F8
	ldr r0, =0x00004E20
	pop {r3, r4}
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Gives the bonus of the time, the thresholds are seconds
NONMATCH_FUNC u32 StageClear__GetTimeBonus(s32 stage, u32 time)
{
#ifdef NON_MATCHING
    u32 i;

    if ((gameState.gameFlag & GAME_FLAG_HAS_TIME_OVER) != 0)
        return 0;

    u32 type = StageClear__StageType[stage];
    for (i = 0; i < TIME_STEP_COUNT; i++)
    {
        if ((u32)(StageClear__timeBonusThresholds[stage][i] * FRAMES_PER_SECOND) <= time)
        {
            switch (type)
            {
                case STAGE_TYPE_ACT1:
                case STAGE_TYPE_ACT2:
                case STAGE_TYPE_TUTORIAL:
                case STAGE_TYPE_OTHER:
                    return StageClear__timeBonusTable[i];

                case STAGE_TYPE_BOSS:
                case STAGE_TYPE_FINAL_BOSS:
                    return StageClear__bossTimeBonusTable[i];
            }
        }
    }

    switch (StageClear__StageType[stage])
    {
        case STAGE_TYPE_ACT1:
        case STAGE_TYPE_ACT2:
        case STAGE_TYPE_TUTORIAL:
        case STAGE_TYPE_OTHER:
            return TIME_BONUS_MAX;

        case STAGE_TYPE_BOSS:
        case STAGE_TYPE_FINAL_BOSS:
            return TIME_BONUS_BOSS_MAX;
    }

    return 0;
#else
    // clang-format off
	push {r4, r5, r6, r7}
	mov r7, r0
	mov r6, r1
	ldr r1, =StageClear__timeBonusThresholds
	lsl r0, r7, #4
	add r5, r1, r0
	ldr r0, =gameState
	ldr r1, [r0, #0x10]
	mov r0, #2
	lsl r0, r0, #8
	tst r0, r1
	beq _02159342
	mov r0, #0
	pop {r4, r5, r6, r7}
	bx lr
_02159342:
	ldr r0, =StageClear__StageType
	mov r4, #0
	ldrb r1, [r0, r7]
	mov r0, #0x3c
_0215934A:
	ldrh r2, [r5, #0]
	mov r3, r2
	mul r3, r0
	cmp r3, r6
	bhi _02159384
	cmp r1, #5
	bhi _02159384
	add r2, r1, r1
	add r2, pc
	ldrh r2, [r2, #6]
	lsl r2, r2, #0x10
	asr r2, r2, #0x10
	add pc, r2
_02159364:
	.hword _02159370 - _02159364 - 2
	.hword _02159370 - _02159364 - 2
	.hword _0215937A - _02159364 - 2
	.hword _0215937A - _02159364 - 2
	.hword _02159370 - _02159364 - 2
	.hword _02159370 - _02159364 - 2
_02159370:
	ldr r0, =StageClear__timeBonusTable
	lsl r1, r4, #2
	ldr r0, [r0, r1]
	pop {r4, r5, r6, r7}
	bx lr
_0215937A:
	ldr r0, =StageClear__bossTimeBonusTable
	lsl r1, r4, #2
	ldr r0, [r0, r1]
	pop {r4, r5, r6, r7}
	bx lr
_02159384:
	add r4, r4, #1
	add r5, r5, #2
	cmp r4, #8
	blo _0215934A
	ldr r0, =StageClear__StageType
	ldrb r0, [r0, r7]
	cmp r0, #5
	bhi _021593B8
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_021593A0:
	.hword _021593AC - _021593A0 - 2
	.hword _021593AC - _021593A0 - 2
	.hword _021593B2 - _021593A0 - 2
	.hword _021593B2 - _021593A0 - 2
	.hword _021593AC - _021593A0 - 2
	.hword _021593AC - _021593A0 - 2
_021593AC:
	ldr r0, =0x00014C08
	pop {r4, r5, r6, r7}
	bx lr
_021593B2:
	ldr r0, =0x0000AFC8
	pop {r4, r5, r6, r7}
	bx lr
_021593B8:
	mov r0, #0
	pop {r4, r5, r6, r7}
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Gives the bonus of the rings
NONMATCH_FUNC u32 StageClear__GetRingBonus(s32 stage, u32 rings)
{
#ifdef NON_MATCHING
    u32 i;

    for (i = 0; i < BONUS_STEP_COUNT; i++)
    {
        if (rings < StageClear__ringBonusThresholds[stage][i])
            return StageClear__ringBonusTable[i];
    }

    return RING_BONUS_MAX;
#else
    // clang-format off
	lsl r2, r0, #3
	ldr r3, =StageClear__ringBonusThresholds
	add r0, r0, r2
	add r2, r3, r0
	mov r3, #0
_021593E6:
	ldrb r0, [r2, r3]
	cmp r1, r0
	bhs _021593F4
	ldr r0, =StageClear__ringBonusTable
	lsl r1, r3, #2
	ldr r0, [r0, r1]
	bx lr
_021593F4:
	add r3, r3, #1
	cmp r3, #9
	blo _021593E6
	ldr r0, =0x00001388
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tells whether the stage was a time attack
NONMATCH_FUNC BOOL StageClear__IsTimeAttack(void)
{
#ifdef NON_MATCHING
    if (gameState.gameMode == GAMEMODE_TIMEATTACK)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	ldr r0, =gameState
	ldr r0, [r0, #0x14]
	cmp r0, #2
	bne _02159418
	mov r0, #1
	bx lr
_02159418:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the texts of a cleared mission
NONMATCH_FUNC void StageClearMissionClearText__Create(StageClear *work)
{
#ifdef NON_MATCHING
    StageClearMission *mission = &work->mission;
    void *sprMission           = work->assets.sprMission;
    AnimatorSprite *animator;
    u16 anim;

    mission->timer = 0;
    anim           = StageClear__IsMissionMode() ? 0 : 2;

    animator = &mission->aniText[0];
    SpriteUnknown__InitAnimator(animator, sprMission, anim, ANIMATOR_FLAG_NONE, GRAPHICS_ENGINE_A, SpriteUnknown__GetSpriteSizeFromAnim(sprMission, GRAPHICS_ENGINE_A, anim),
                                PALETTE_ROW_2, SPRITE_PRIORITY_1, SPRITE_ORDER_4);
    animator->pos.x = -168;
    animator->pos.y = 40;
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);

    animator = &mission->aniText[1];
    SpriteUnknown__InitAnimator(animator, sprMission, 1, ANIMATOR_FLAG_NONE, GRAPHICS_ENGINE_A, SpriteUnknown__GetSpriteSizeFromAnim(sprMission, GRAPHICS_ENGINE_A, 1),
                                PALETTE_ROW_2, SPRITE_PRIORITY_1, SPRITE_ORDER_4);
    animator->pos.x = -168;
    animator->pos.y = 64;
    AnimatorSprite__ProcessAnimation(animator, NULL, NULL);

    TaskCreateNoWork(StageClearMissionClearText__Main1, StageClearMissionClearText__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x47, TASK_GROUP(0),
                     "StageClearMissionClearText");
    TaskCreateNoWork(StageClearMissionClearText__Main2, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x86, TASK_GROUP(0), "StageClearMissionClearText");
#else
    // clang-format off
	push {r3, r4, r5, r6, lr}
	sub sp, #0x14
	ldr r1, =0x00002BE4
	ldr r4, [r0, #0x4c]
	add r5, r0, r1
	mov r1, #0
	str r1, [r5]
	ldr r0, [r0, #0]
	bl StageClear__IsMissionMode
	cmp r0, #0
	beq _0215943C
	mov r6, #0
	b _0215943E
_0215943C:
	mov r6, #2
_0215943E:
	mov r0, r4
	mov r1, #0
	mov r2, r6
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r3, #0
	str r3, [sp]
	str r0, [sp, #4]
	mov r0, #2
	str r0, [sp, #8]
	mov r0, #1
	str r0, [sp, #0xc]
	mov r0, #4
	str r0, [sp, #0x10]
	add r0, r5, #4
	mov r1, r4
	mov r2, r6
	bl SpriteUnknown__InitAnimator
	mov r0, #0xa7
	mvn r0, r0
	strh r0, [r5, #0xc]
	mov r0, #0x28
	mov r1, #0
	strh r0, [r5, #0xe]
	add r0, r5, #4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	mov r1, #0
	mov r2, #1
	add r5, #0x68
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r3, #0
	str r3, [sp]
	str r0, [sp, #4]
	mov r0, #2
	str r0, [sp, #8]
	mov r2, #1
	str r2, [sp, #0xc]
	mov r0, #4
	str r0, [sp, #0x10]
	mov r0, r5
	mov r1, r4
	bl SpriteUnknown__InitAnimator
	mov r0, #0xa7
	mvn r0, r0
	strh r0, [r5, #8]
	mov r0, #0x40
	mov r1, #0
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x47
	str r0, [sp]
	mov r2, #0
	str r2, [sp, #4]
	ldr r0, =StageClearMissionClearText__Main1
	ldr r1, =StageClearMissionClearText__Destructor
	mov r3, r2
	str r2, [sp, #8]
	bl TaskCreate_
	mov r1, #0
	mov r0, #0x86
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageClearMissionClearText__Main2
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	add sp, #0x14
	pop {r3, r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the texts of the mission
NONMATCH_FUNC void StageClearMissionClearText__Destroy(StageClear *work)
{
#ifdef NON_MATCHING
    AnimatorSprite__Release(&work->mission.aniText[0]);
    AnimatorSprite__Release(&work->mission.aniText[1]);
#else
    // clang-format off
	push {r4, lr}
	ldr r1, =0x00002BE4
	add r4, r0, r1
	add r0, r4, #4
	bl AnimatorSprite__Release
	add r4, #0x68
	mov r0, r4
	bl AnimatorSprite__Release
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Puts the texts in place at once
NONMATCH_FUNC void StageClearMissionClearText__Skip(StageClear *work)
{
#ifdef NON_MATCHING
    if (work->mission.mover[0] != NULL)
    {
        DestroyTask(work->mission.mover[0]);
        work->mission.mover[0] = NULL;
    }

    if (work->mission.mover[1] != NULL)
    {
        DestroyTask(work->mission.mover[1]);
        work->mission.mover[1] = NULL;
    }

    work->mission.aniText[0].pos.x = 88;
    work->mission.aniText[1].pos.x = 88;
#else
    // clang-format off
	push {r4, lr}
	ldr r1, =0x00002BE4
	add r4, r0, r1
	mov r0, r4
	add r0, #0xcc
	ldr r0, [r0, #0]
	cmp r0, #0
	beq _02159528
	bl DestroyTask
	mov r0, r4
	mov r1, #0
	add r0, #0xcc
	str r1, [r0]
_02159528:
	mov r0, r4
	add r0, #0xd0
	ldr r0, [r0, #0]
	cmp r0, #0
	beq _0215953E
	bl DestroyTask
	mov r0, r4
	mov r1, #0
	add r0, #0xd0
	str r1, [r0]
_0215953E:
	mov r0, #0x58
	strh r0, [r4, #0xc]
	add r4, #0x70
	strh r0, [r4]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Nothing to release
NONMATCH_FUNC void StageClearMissionClearText__Destructor(Task *task)
{
#ifdef NON_MATCHING

#else
    // clang-format off
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Tells whether the stage was a mission
NONMATCH_FUNC BOOL StageClear__IsMissionMode(void)
{
#ifdef NON_MATCHING
    if (gameState.gameMode == GAMEMODE_MISSION)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	ldr r0, =gameState
	ldr r0, [r0, #0x14]
	cmp r0, #3
	bne _0215955C
	mov r0, #1
	bx lr
_0215955C:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Goes on through the steps of the results, as the player presses the buttons
NONMATCH_FUNC void StageClear__Main(void)
{
#ifdef NON_MATCHING
    StageClear *work = TaskGetWork(StageClear__Singleton, StageClear);

    work->timer++;

    switch (work->state)
    {
        case CLEAR_STATE_FADE_IN:
            if (work->timer >= FADE_IN_TIME)
            {
                work->state++;
                work->timer = 0;
            }

            if (work->mode == CLEAR_MODE_MISSION)
                work->state = CLEAR_STATE_REWARD;
            break;

        case CLEAR_STATE_SCORE:
        case CLEAR_STATE_SCORE_DONE:
        case CLEAR_STATE_REWARD:
            if ((padInput.btnPress & BUTTONS_CONFIRM) != 0)
            {
                work->state++;
                work->timer = 0;
            }
            break;

        case CLEAR_STATE_WAIT_END:
            if (!StageClear__IsTimeAttack())
            {
                if ((padInput.btnPress & BUTTONS_CONFIRM) != 0)
                    StageClear__StartFadeOut(CLEAR_EXIT_DEFAULT);
            }
            else
            {
                StageClearReplayPrompt__Create(work);
                work->state = CLEAR_STATE_END;
            }
            break;

        case CLEAR_STATE_SCORE_SKIP:
        case CLEAR_STATE_RANK_SKIP:
        case CLEAR_STATE_REWARD_SKIP:
            work->state++;
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =0x00002CB8
	ldrh r1, [r4, r0]
	add r1, r1, #1
	strh r1, [r4, r0]
	ldr r1, [r4, #4]
	cmp r1, #8
	bhi _021595F6
	add r2, r1, r1
	add r2, pc
	ldrh r2, [r2, #6]
	lsl r2, r2, #0x10
	asr r2, r2, #0x10
	add pc, r2
_0215958A:
	.hword _0215959C - _0215958A - 2
	.hword _021595B6 - _0215958A - 2
	.hword _021595F2 - _0215958A - 2
	.hword _021595B6 - _0215958A - 2
	.hword _021595F2 - _0215958A - 2
	.hword _021595B6 - _0215958A - 2
	.hword _021595F2 - _0215958A - 2
	.hword _021595CA - _0215958A - 2
	.hword _021595F6 - _0215958A - 2
_0215959C:
	ldrh r2, [r4, r0]
	cmp r2, #0xa
	blo _021595AA
	add r1, r1, #1
	str r1, [r4, #4]
	mov r1, #0
	strh r1, [r4, r0]
_021595AA:
	ldr r0, [r4, #0]
	cmp r0, #2
	bne _021595F6
	mov r0, #5
	str r0, [r4, #4]
	pop {r4, pc}
_021595B6:
	ldr r2, =padInput
	ldrh r3, [r2, #4]
	ldr r2, =0x00000C03
	tst r2, r3
	beq _021595F6
	add r1, r1, #1
	str r1, [r4, #4]
	mov r1, #0
	strh r1, [r4, r0]
	pop {r4, pc}
_021595CA:
	ldr r0, [r4, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	bne _021595E6
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	ldr r0, =0x00000C03
	tst r0, r1
	beq _021595F6
	mov r0, #0
	bl StageClear__StartFadeOut
	pop {r4, pc}
_021595E6:
	mov r0, r4
	bl StageClearReplayPrompt__Create
	mov r0, #8
	str r0, [r4, #4]
	pop {r4, pc}
_021595F2:
	add r0, r1, #1
	str r0, [r4, #4]
_021595F6:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the screen to be dark and leaves
NONMATCH_FUNC void StageClear__Main_FadeOut(void)
{
#ifdef NON_MATCHING
    StageClear *work = TaskGetWork(StageClear__Singleton, StageClear);

    work->timer++;

    if (IsDrawFadeTaskFinished())
    {
        Task *task = GetCurrentTask();
        DestroyDrawFadeTask();
        NextSysEvent();
        StageClear__Destroy(task);
        DestroyCurrentTask();
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00002CB8
	ldrh r2, [r0, r1]
	add r2, r2, #1
	strh r2, [r0, r1]
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _0215963A
	bl GetCurrentTask
	mov r4, r0
	bl DestroyDrawFadeTask
	bl NextSysEvent
	mov r0, r4
	bl StageClear__Destroy
	bl DestroyCurrentTask
_0215963A:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Animates the player
// The check's only difference: with a character that is neither, the model is unset and what is read through it is not the same
NONMATCH_FUNC void StageClearPlayer__Main1(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work         = TaskGetWork(StageClear__Singleton, StageClear);
    StageClearPlayer *player = &TaskGetWork(StageClear__Singleton, StageClear)->player;

    if ((work->state == CLEAR_STATE_SCORE && work->timer >= 106) || work->state > CLEAR_STATE_SCORE)
    {
        AnimatorMDL *model; // no other character can come: it stays unset

        switch (work->character)
        {
            case CHARACTER_SONIC:
                model = &player->aniModel[0];
                AnimatorMDL__ProcessAnimation(model);
                break;

            case CHARACTER_BLAZE:
                AnimatorMDL__ProcessAnimation(&player->aniModel[0]);
                model = &player->aniModel[1];
                AnimatorMDL__ProcessAnimation(model);
                break;
        }

        if ((model->animFlags[B3D_ANIM_JOINT_ANIM] & ANIMATORMDL_FLAG_FINISHED) != 0)
            DestroyCurrentTask();
    }

    if (work->state == CLEAR_STATE_SCORE_SKIP)
        StageClearPlayer__SkipPose(work);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02159654
	bl DestroyCurrentTask
	pop {r4, r5, r6, pc}
_02159654:
	bl GetTaskWork_
	mov r5, r0
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r1, [r5, #4]
	add r4, #0x50
	cmp r1, #1
	bne _02159674
	ldr r0, =0x00002CB8
	ldrh r0, [r5, r0]
	cmp r0, #0x6a
	bhs _02159678
_02159674:
	cmp r1, #1
	ble _021596B2
_02159678:
	ldr r0, [r5, #8]
	cmp r0, #0
	beq _02159684
	cmp r0, #1
	beq _0215968E
	b _021596A0
_02159684:
	mov r0, r4
	mov r6, r4
	bl AnimatorMDL__ProcessAnimation
	b _021596A0
_0215968E:
	mov r0, r4
	bl AnimatorMDL__ProcessAnimation
	mov r0, #0x51
	lsl r0, r0, #2
	add r6, r4, r0
	mov r0, r6
	bl AnimatorMDL__ProcessAnimation
_021596A0:
	mov r0, #0x43
	lsl r0, r0, #2
	ldrh r1, [r6, r0]
	mov r0, #2
	lsl r0, r0, #0xe
	tst r0, r1
	beq _021596B2
	bl DestroyCurrentTask
_021596B2:
	ldr r0, [r5, #4]
	cmp r0, #2
	bne _021596BE
	mov r0, r5
	bl StageClearPlayer__SkipPose
_021596BE:
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the player
NONMATCH_FUNC void StageClearPlayer__Main2(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work         = TaskGetWork(StageClear__Singleton, StageClear);
    StageClearPlayer *player = &TaskGetWork(StageClear__Singleton, StageClear)->player;

    switch (work->character)
    {
        case CHARACTER_SONIC:
            AnimatorMDL__Draw(&player->aniModel[0]);
            break;

        case CHARACTER_BLAZE:
            AnimatorMDL__Draw(&player->aniModel[0]);
            AnimatorMDL__Draw(&player->aniModel[1]);
            break;
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _021596D8
	bl DestroyCurrentTask
	pop {r3, r4, r5, pc}
_021596D8:
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r5, r0
	ldr r0, [r4, #8]
	add r5, #0x50
	cmp r0, #0
	beq _021596F6
	cmp r0, #1
	beq _021596FE
	pop {r3, r4, r5, pc}
_021596F6:
	mov r0, r5
	bl AnimatorMDL__Draw
	pop {r3, r4, r5, pc}
_021596FE:
	mov r0, r5
	bl AnimatorMDL__Draw
	mov r0, #0x51
	lsl r0, r0, #2
	add r0, r5, r0
	bl AnimatorMDL__Draw
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Scrolls the names along the bar
NONMATCH_FUNC void StageClearHeader__Main1(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work         = TaskGetWork(StageClear__Singleton, StageClear);
    StageClearHeader *header = &work->header;

    if (work->state == CLEAR_STATE_SCORE_SKIP)
    {
        if (header->moverStage != NULL)
        {
            DestroyTask(header->moverStage);
            header->moverStage = NULL;
        }

        if (header->moverName != NULL)
        {
            DestroyTask(header->moverName);
            header->moverName = NULL;
        }
    }

    header->scroll += SCROLL_SPEED;
    if (header->scroll > FX32_FROM_WHOLE(HW_LCD_WIDTH))
    {
        header->scroll -= FX32_FROM_WHOLE(HW_LCD_WIDTH);
        header->scrollLooped = TRUE;
    }

    header->aniBar.position[0].x = FX32_TO_WHOLE(FX32_FROM_WHOLE(HW_LCD_WIDTH) - header->scroll);
    header->aniBar.position[1].x = FX32_TO_WHOLE(header->scroll - FX32_FROM_WHOLE(HW_LCD_WIDTH));
    header->aniName.pos.x        = FX32_TO_WHOLE(FX32_FROM_WHOLE(HW_LCD_WIDTH) - header->scroll);
    header->aniStage.pos.x       = FX32_TO_WHOLE(header->scroll - FX32_FROM_WHOLE(HW_LCD_WIDTH));
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02159724
	bl DestroyCurrentTask
	pop {r4, pc}
_02159724:
	bl GetTaskWork_
	mov r1, #0xca
	lsl r1, r1, #2
	add r4, r0, r1
	ldr r0, [r0, #4]
	cmp r0, #2
	bne _02159760
	mov r0, #0x5d
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _0215974A
	bl DestroyTask
	mov r0, #0x5d
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r4, r0]
_0215974A:
	mov r0, #0x5e
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _02159760
	bl DestroyTask
	mov r0, #0x5e
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r4, r0]
_02159760:
	mov r1, #0x5b
	lsl r1, r1, #2
	mov r0, #6
	ldr r2, [r4, r1]
	lsl r0, r0, #0xa
	add r0, r2, r0
	str r0, [r4, r1]
	mov r0, #1
	ldr r2, [r4, r1]
	lsl r0, r0, #0x14
	cmp r2, r0
	ble _02159782
	sub r0, r2, r0
	str r0, [r4, r1]
	mov r2, #1
	add r0, r1, #4
	str r2, [r4, r0]
_02159782:
	mov r1, #0x5b
	lsl r1, r1, #2
	mov r2, #1
	ldr r0, [r4, r1]
	lsl r2, r2, #0x14
	sub r0, r2, r0
	asr r3, r0, #0xc
	mov r0, r4
	add r0, #0x68
	strh r3, [r0]
	ldr r0, [r4, r1]
	sub r0, r0, r2
	asr r3, r0, #0xc
	mov r0, r4
	add r0, #0x6c
	strh r3, [r0]
	ldr r0, [r4, r1]
	sub r0, r2, r0
	asr r3, r0, #0xc
	mov r0, r1
	sub r0, #0x5c
	strh r3, [r4, r0]
	ldr r0, [r4, r1]
	add r4, #0xac
	sub r0, r0, r2
	asr r0, r0, #0xc
	strh r0, [r4]
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the bar, each name twice so that it goes around the screen
NONMATCH_FUNC void StageClearHeader__Main2(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClearHeader *header = &TaskGetWork(StageClear__Singleton, StageClear)->header;

    header->aniBar.position[1].y = header->aniStage.pos.y;
    header->aniBar.position[0].y = header->aniName.pos.y;
    AnimatorSpriteDS__DrawFrame(&header->aniBar);
    header->aniBar.position[0].x -= HW_LCD_WIDTH;
    header->aniBar.position[1].x -= HW_LCD_WIDTH;
    AnimatorSpriteDS__DrawFrame(&header->aniBar);
    AnimatorSprite__DrawFrame(&header->aniName);
    AnimatorSprite__DrawFrame(&header->aniStage);

    if (header->scrollLooped)
    {
        header->aniName.pos.x -= HW_LCD_WIDTH;
        AnimatorSprite__DrawFrame(&header->aniName);
        header->aniStage.pos.x -= HW_LCD_WIDTH;
        AnimatorSprite__DrawFrame(&header->aniStage);
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _021597D0
	bl DestroyCurrentTask
	pop {r4, pc}
_021597D0:
	bl GetTaskWork_
	mov r1, #0xca
	lsl r1, r1, #2
	add r4, r0, r1
	mov r1, #0xae
	ldrsh r2, [r4, r1]
	mov r0, r4
	add r0, #0x6e
	strh r2, [r0]
	add r1, #0x64
	mov r0, r4
	ldrsh r1, [r4, r1]
	add r0, #0x6a
	strh r1, [r0]
	mov r0, r4
	bl AnimatorSpriteDS__DrawFrame
	mov r0, #0x68
	ldrsh r1, [r4, r0]
	add r0, #0x98
	sub r1, r1, r0
	mov r0, r4
	add r0, #0x68
	strh r1, [r0]
	mov r0, #0x6c
	ldrsh r1, [r4, r0]
	add r0, #0x94
	sub r1, r1, r0
	mov r0, r4
	add r0, #0x6c
	strh r1, [r0]
	mov r0, r4
	bl AnimatorSpriteDS__DrawFrame
	mov r0, #0x42
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorSprite__DrawFrame
	mov r0, r4
	add r0, #0xa4
	bl AnimatorSprite__DrawFrame
	mov r1, #0x17
	lsl r1, r1, #4
	ldr r0, [r4, r1]
	cmp r0, #0
	beq _02159862
	mov r0, r1
	sub r0, #0x60
	ldrsh r2, [r4, r0]
	mov r0, r1
	sub r0, #0x70
	sub r2, r2, r0
	mov r0, r1
	sub r0, #0x60
	sub r1, #0x68
	strh r2, [r4, r0]
	add r0, r4, r1
	bl AnimatorSprite__DrawFrame
	mov r0, #0xac
	ldrsh r1, [r4, r0]
	add r0, #0x54
	sub r1, r1, r0
	mov r0, r4
	add r0, #0xac
	add r4, #0xa4
	strh r1, [r0]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
_02159862:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Changes the random digits and counts how many have stopped
NONMATCH_FUNC void StageClearStageScoreTally__Main1(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work            = TaskGetWork(StageClear__Singleton, StageClear);
    StageClearScoreTally *tally = &work->tally.score;

    if (work->state == CLEAR_STATE_SCORE_SKIP)
    {
        StageClearStageScoreTally__Skip(work);
        return;
    }

    if ((RenderCore_GetDMARenderCount() & 1) == 0)
        tally->randomNumber = GetRandomDisplayNumber() % RANDOM_LIMIT;

    if (tally->timer != -1)
    {
        if (tally->timer > COUNT_DELAY)
        {
            tally->digitsShown = (tally->timer - COUNT_DELAY) / COUNT_STEP;
            if (tally->digitsShown >= TOTAL_DIGITS)
            {
                tally->counting = FALSE;
                PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_TOTAL_SHOWN);
                NNS_SndPlayerStopSeq(tally->sndHandle, 0);
                DestroyCurrentTask();
                return;
            }
        }
        else
        {
            tally->digitsShown = 0;
        }

        tally->timer++;
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #8
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215987C
	bl DestroyCurrentTask
	add sp, #8
	pop {r3, r4, r5, pc}
_0215987C:
	bl GetTaskWork_
	ldr r1, =0x000006B8
	mov r5, r0
	add r4, r5, r1
	ldr r1, [r5, #4]
	cmp r1, #2
	bne _02159894
	bl StageClearStageScoreTally__Skip
	add sp, #8
	pop {r3, r4, r5, pc}
_02159894:
	bl RenderCore_GetDMARenderCount
	mov r1, #1
	tst r0, r1
	bne _021598AC
	bl GetRandomDisplayNumber
	ldr r1, =0x000F4240
	bl _u32_div_f
	ldr r0, =0x000006D4
	str r1, [r4, r0]
_021598AC:
	mov r2, #0
	ldrsh r0, [r4, r2]
	sub r1, r2, #1
	cmp r0, r1
	beq _02159902
	cmp r0, #0x30
	ble _021598F6
	sub r0, #0x30
	mov r1, #0x14
	bl _s32_div_f
	ldr r1, =0x000006D8
	strh r0, [r4, r1]
	ldrh r0, [r4, r1]
	cmp r0, #6
	blo _021598FA
	mov r0, #0
	add r1, r1, #4
	str r0, [r4, r1]
	ldr r1, =0x00002CBC
	ldr r1, [r5, r1]
	str r1, [sp]
	mov r1, #2
	str r1, [sp, #4]
	sub r1, r1, #3
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, [r4, #4]
	mov r1, #0
	bl NNS_SndPlayerStopSeq
	bl DestroyCurrentTask
	add sp, #8
	pop {r3, r4, r5, pc}
_021598F6:
	ldr r0, =0x000006D8
	strh r2, [r4, r0]
_021598FA:
	mov r0, #0
	ldrsh r0, [r4, r0]
	add r0, r0, #1
	strh r0, [r4]
_02159902:
	add sp, #8
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the bonuses and the total
// The check's only difference: past 31 digits the limit is 0, and the original's division by 0 is not GCC's. At most 6 are shown
NONMATCH_FUNC void StageClearStageScoreTally__Main2(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClearScoreTally *tally = &TaskGetWork(StageClear__Singleton, StageClear)->tally.score;
    AnimatorSprite *aniPlate    = &tally->aniPlateBonus;
    u32 offset                  = 0;
    u32 i;

    for (i = 0; i < BONUS_COUNT; i++)
    {
        AnimatorSprite *animator = &tally->aniBonus[i];

        if (i != 3 && (animator->flags & ANIMATOR_FLAG_DISABLE_DRAW) == 0)
        {
            AnimatorSprite__DrawFrame(animator);
            aniPlate->pos.x = animator->pos.x + 8;
            aniPlate->pos.y = animator->pos.y + 8 + offset;
            AnimatorSprite__DrawFrame(aniPlate);

            StageClear__DrawNumber(tally->aniDigits, aniPlate->pos.x + 88, aniPlate->pos.y - 1, 8, 5, FALSE, tally->bonus[i]);
        }

        offset += 20;
    }

    u32 limit = 1;
    for (i = 0; i < tally->digitsShown; i++)
        limit *= 10;

    // the digits that have not stopped yet are random ones
    u32 number = tally->total % limit;
    number += (tally->randomNumber / limit) * limit;

    AnimatorSprite__DrawFrame(&tally->aniTotal);
    aniPlate        = &tally->aniPlateTotal;
    aniPlate->pos.x = tally->aniTotal.pos.x + 8;
    aniPlate->pos.y = tally->aniTotal.pos.y + 88;
    AnimatorSprite__DrawFrame(aniPlate);

    StageClear__DrawNumber(tally->aniDigits, aniPlate->pos.x + 80, aniPlate->pos.y - 1, 8, TOTAL_DIGITS, tally->counting, number);
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x14
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02159934
	bl DestroyCurrentTask
	add sp, #0x14
	pop {r4, r5, r6, r7, pc}
_02159934:
	bl GetTaskWork_
	ldr r1, =0x000006B8
	mov r6, #0
	add r0, r0, r1
	mov r1, #0x7f
	mov r5, r0
	lsl r1, r1, #2
	str r0, [sp, #0x10]
	add r5, #8
	str r6, [sp, #0xc]
	mov r7, r0
	add r4, r0, r1
_0215994E:
	cmp r6, #3
	beq _021599AC
	ldr r1, [r5, #0x3c]
	mov r0, #1
	tst r0, r1
	bne _021599AC
	mov r0, r5
	bl AnimatorSprite__DrawFrame
	mov r0, #8
	ldrsh r0, [r5, r0]
	add r0, #8
	strh r0, [r4, #8]
	mov r0, #0xa
	ldrsh r1, [r5, r0]
	ldr r0, [sp, #0xc]
	add r1, #8
	add r0, r1, r0
	strh r0, [r4, #0xa]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	mov r0, #5
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	mov r0, #0x1b
	lsl r0, r0, #6
	ldr r0, [r7, r0]
	ldr r1, [sp, #0x10]
	str r0, [sp, #8]
	mov r0, #0xb1
	lsl r0, r0, #2
	add r0, r1, r0
	mov r1, #8
	mov r2, #0xa
	ldrsh r1, [r4, r1]
	ldrsh r2, [r4, r2]
	mov r3, #8
	add r1, #0x58
	sub r2, r2, #1
	lsl r1, r1, #0x10
	lsl r2, r2, #0x10
	asr r1, r1, #0x10
	asr r2, r2, #0x10
	bl StageClear__DrawNumber
_021599AC:
	ldr r0, [sp, #0xc]
	add r6, r6, #1
	add r0, #0x14
	add r5, #0x64
	add r7, r7, #4
	str r0, [sp, #0xc]
	cmp r6, #4
	blo _0215994E
	ldr r1, =0x000006D8
	ldr r0, [sp, #0x10]
	mov r4, #1
	ldrh r1, [r0, r1]
	mov r2, #0
	cmp r1, #0
	bls _021599D4
	mov r0, #0xa
_021599CC:
	add r2, r2, #1
	mul r4, r0
	cmp r2, r1
	blo _021599CC
_021599D4:
	mov r1, #0x6d
	ldr r0, [sp, #0x10]
	lsl r1, r1, #4
	ldr r0, [r0, r1]
	mov r1, r4
	bl _u32_div_f
	mov r5, r1
	ldr r1, =0x000006D4
	ldr r0, [sp, #0x10]
	ldr r0, [r0, r1]
	mov r1, r4
	bl _u32_div_f
	mul r0, r4
	add r6, r5, r0
	mov r1, #0x66
	ldr r0, [sp, #0x10]
	lsl r1, r1, #2
	add r4, r0, r1
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	mov r1, #0x26
	ldr r0, [sp, #0x10]
	lsl r1, r1, #4
	add r5, r0, r1
	mov r0, #8
	ldrsh r0, [r4, r0]
	add r0, #8
	strh r0, [r5, #8]
	mov r0, #0xa
	ldrsh r0, [r4, r0]
	add r0, #0x58
	strh r0, [r5, #0xa]
	mov r0, r5
	bl AnimatorSprite__DrawFrame
	mov r0, #6
	str r0, [sp]
	ldr r1, =0x000006DC
	ldr r0, [sp, #0x10]
	mov r3, #8
	ldr r0, [r0, r1]
	mov r1, #0xb1
	str r0, [sp, #4]
	ldr r0, [sp, #0x10]
	lsl r1, r1, #2
	str r6, [sp, #8]
	mov r2, #0xa
	add r0, r0, r1
	ldrsh r1, [r5, r3]
	ldrsh r2, [r5, r2]
	add r1, #0x50
	sub r2, r2, #1
	lsl r1, r1, #0x10
	lsl r2, r2, #0x10
	asr r1, r1, #0x10
	asr r2, r2, #0x10
	bl StageClear__DrawNumber
	add sp, #0x14
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the time to be in place
NONMATCH_FUNC void StageClearStageScoreTally__Main3(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work = TaskGetWork(StageClear__Singleton, StageClear);

    if (work->state == CLEAR_STATE_SCORE_SKIP)
    {
        StageClearTAScoreTally__Skip(work);
        return;
    }

    if (work->tally.time.timer != -1)
        DestroyCurrentTask();
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02159A78
	bl DestroyCurrentTask
	pop {r3, pc}
_02159A78:
	bl GetTaskWork_
	ldr r1, =0x000006B8
	add r2, r0, r1
	ldr r1, [r0, #4]
	cmp r1, #2
	bne _02159A8C
	bl StageClearTAScoreTally__Skip
	pop {r3, pc}
_02159A8C:
	mov r0, #0
	ldrsh r1, [r2, r0]
	sub r0, r0, #1
	cmp r1, r0
	beq _02159A9A
	bl DestroyCurrentTask
_02159A9A:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the time and the total
NONMATCH_FUNC void StageClearStageScoreTally__Main4(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClearTimeTally *tally = &TaskGetWork(StageClear__Singleton, StageClear)->tally.time;
    AnimatorSprite *aniText;
    AnimatorSprite *aniPlate;

    aniText  = &tally->aniText[0];
    aniPlate = &tally->aniPlate[0];
    AnimatorSprite__DrawFrame(aniText);
    aniPlate->pos.x = aniText->pos.x + 8;
    aniPlate->pos.y = aniText->pos.y + 28;
    AnimatorSprite__DrawFrame(aniPlate);

    StageClear__DrawTime(tally->aniDigits, tally->aniSeparator, aniPlate->pos.x + 58, aniPlate->pos.y + 24, 12, tally->time);

    aniText  = &tally->aniText[1];
    aniPlate = &tally->aniPlate[1];
    AnimatorSprite__DrawFrame(aniText);
    aniPlate->pos.x = aniText->pos.x + 8;
    aniPlate->pos.y = aniText->pos.y + 68;
    AnimatorSprite__DrawFrame(aniPlate);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #8
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02159AB8
	bl DestroyCurrentTask
	add sp, #8
	pop {r4, r5, r6, pc}
_02159AB8:
	bl GetTaskWork_
	ldr r1, =0x000006B8
	add r4, r0, r1
	add r6, r4, #4
	mov r5, r4
	mov r0, r6
	add r5, #0xcc
	bl AnimatorSprite__DrawFrame
	mov r0, #8
	ldrsh r0, [r6, r0]
	add r0, #8
	strh r0, [r5, #8]
	mov r0, #0xa
	ldrsh r0, [r6, r0]
	add r0, #0x1c
	strh r0, [r5, #0xa]
	mov r0, r5
	bl AnimatorSprite__DrawFrame
	mov r0, #0xc
	ldr r1, =0x0000064C
	str r0, [sp]
	ldr r0, [r4, r1]
	sub r1, #0xd0
	str r0, [sp, #4]
	mov r2, #8
	mov r3, #0xa
	ldrsh r2, [r5, r2]
	ldrsh r3, [r5, r3]
	mov r0, #0x65
	add r2, #0x3a
	add r3, #0x18
	lsl r0, r0, #2
	lsl r2, r2, #0x10
	lsl r3, r3, #0x10
	add r0, r4, r0
	add r1, r4, r1
	asr r2, r2, #0x10
	asr r3, r3, #0x10
	bl StageClear__DrawTime
	mov r5, r4
	add r5, #0x68
	mov r0, r5
	bl AnimatorSprite__DrawFrame
	mov r1, #8
	ldrsh r1, [r5, r1]
	mov r0, #0x13
	lsl r0, r0, #4
	add r0, r4, r0
	add r1, #8
	strh r1, [r0, #8]
	mov r1, #0xa
	ldrsh r1, [r5, r1]
	add r1, #0x44
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	add sp, #8
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the moment of the rank
NONMATCH_FUNC void StageClearStageRank__Main(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work         = TaskGetWork(StageClear__Singleton, StageClear);
    StageClearRankWork *rank = &work->rank;

    if (work->state == CLEAR_STATE_RANK_SKIP)
    {
        rank->taskDisplay =
            TaskCreateNoWork(StageClearRankDisplay__Main_Idle, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x84, TASK_GROUP(0), "StageClearRankDisplay");
        StageClear__PlayRankVoiceClip(work);
        StageClear__PlayRankGetSfx(work);
        DestroyCurrentTask();
    }
    else if (work->state == CLEAR_STATE_SCORE_DONE && work->timer >= RANK_DELAY)
    {
        rank->visible = FALSE;
        rank->taskDisplay =
            TaskCreateNoWork(StageClearRankDisplay__Main_Appear, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x84, TASK_GROUP(0), "StageClearRankDisplay");
        SetCurrentTaskMainEvent(StageClearStageRank__Main_Invisible);
        rank->timer = 0;

        if (StageClear__IsTimeAttack())
            PlaySfxEx(rank->sndHandle, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_TOTAL_SHOWN);
    }
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0xc
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02159B58
	bl DestroyCurrentTask
	add sp, #0xc
	pop {r4, r5, pc}
_02159B58:
	bl GetTaskWork_
	mov r5, r0
	ldr r0, [r5, #4]
	ldr r4, =0x00000D98
	cmp r0, #4
	bne _02159B94
	mov r0, #0x84
	mov r1, #0
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageClearRankDisplay__Main_Idle
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	add r1, r5, r4
	add r1, #0xe0
	str r0, [r1]
	mov r0, r5
	bl StageClear__PlayRankVoiceClip
	mov r0, r5
	bl StageClear__PlayRankGetSfx
	bl DestroyCurrentTask
	add sp, #0xc
	pop {r4, r5, pc}
_02159B94:
	cmp r0, #3
	bne _02159BF0
	ldr r0, =0x00002CB8
	ldrh r0, [r5, r0]
	cmp r0, #0x1e
	blo _02159BF0
	add r0, r5, r4
	mov r1, #0
	add r0, #0xdc
	str r1, [r0]
	mov r0, #0x84
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageClearRankDisplay__Main_Appear
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	add r1, r5, r4
	add r1, #0xe0
	str r0, [r1]
	ldr r0, =StageClearStageRank__Main_Invisible
	bl SetCurrentTaskMainEvent
	add r0, r5, r4
	mov r1, #0
	add r0, #0xcc
	str r1, [r0]
	ldr r0, [r5, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	beq _02159BF0
	ldr r0, =0x00002CBC
	mov r1, #2
	ldr r0, [r5, r0]
	str r0, [sp]
	str r1, [sp, #4]
	sub r1, r1, #3
	ldr r0, =0x00000EE8
	mov r2, r1
	ldr r0, [r5, r0]
	mov r3, r1
	bl PlaySfxEx
_02159BF0:
	add sp, #0xc
	pop {r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Keeps the rank hidden for a while
NONMATCH_FUNC void StageClearStageRank__Main_Invisible(void)
{
#ifdef NON_MATCHING
    u32 wait = RANK_WAIT;

    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work         = TaskGetWork(StageClear__Singleton, StageClear);
    StageClearRankWork *rank = &work->rank;

    if (StageClear__IsTimeAttack())
        wait = RANK_WAIT_TA;

    if (work->state == CLEAR_STATE_RANK_SKIP)
    {
        SetTaskMainEvent(rank->taskDisplay, StageClearRankDisplay__Main_Idle);
        StageClear__PlayRankVoiceClip(work);
        StageClear__PlayRankGetSfx(work);

        if (StageClear__IsTimeAttack())
            NNS_SndPlayerStopSeq(rank->sndHandle, 0);

        DestroyCurrentTask();
    }
    else if ((u32)rank->timer >= wait)
    {
        TaskGetWork(StageClear__Singleton, StageClear);
        StageClear__PlayRankVoiceClip(work);

        if (StageClear__IsTimeAttack())
            NNS_SndPlayerStopSeq(rank->sndHandle, 0);

        rank->scale   = RANK_SCALE_MAX;
        rank->visible = TRUE;
        rank->timer   = 0;
        SetCurrentTaskMainEvent(StageClearStageRank__Main_Appearing);
    }

    rank->timer++;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	ldr r0, =StageClear__Singleton
	mov r6, #0x1e
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02159C26
	bl DestroyCurrentTask
	pop {r4, r5, r6, pc}
_02159C26:
	bl GetTaskWork_
	mov r5, r0
	ldr r0, [r5, #0]
	ldr r4, =0x00000D98
	bl StageClear__IsTimeAttack
	cmp r0, #0
	beq _02159C3A
	mov r6, #0x96
_02159C3A:
	ldr r0, [r5, #4]
	cmp r0, #4
	bne _02159C72
	add r0, r5, r4
	add r0, #0xe0
	ldr r0, [r0, #0]
	ldr r1, =StageClearRankDisplay__Main_Idle
	bl SetTaskMainEvent
	mov r0, r5
	bl StageClear__PlayRankVoiceClip
	mov r0, r5
	bl StageClear__PlayRankGetSfx
	ldr r0, [r5, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	beq _02159C6C
	ldr r0, =0x00000EE8
	mov r1, #0
	ldr r0, [r5, r0]
	bl NNS_SndPlayerStopSeq
_02159C6C:
	bl DestroyCurrentTask
	b _02159CBE
_02159C72:
	add r0, r5, r4
	add r0, #0xcc
	ldr r0, [r0, #0]
	cmp r6, r0
	bhi _02159CBE
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r0, r5
	bl StageClear__PlayRankVoiceClip
	ldr r0, [r5, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	beq _02159C9E
	ldr r0, =0x00000EE8
	mov r1, #0
	ldr r0, [r5, r0]
	bl NNS_SndPlayerStopSeq
_02159C9E:
	mov r1, #6
	add r0, r5, r4
	lsl r1, r1, #0xa
	add r0, #0xd0
	str r1, [r0]
	add r0, r5, r4
	mov r1, #1
	add r0, #0xdc
	str r1, [r0]
	add r0, r5, r4
	mov r1, #0
	add r0, #0xcc
	str r1, [r0]
	ldr r0, =StageClearStageRank__Main_Appearing
	bl SetCurrentTaskMainEvent
_02159CBE:
	add r0, r5, r4
	add r0, #0xcc
	ldr r0, [r0, #0]
	add r1, r0, #1
	add r0, r5, r4
	add r0, #0xcc
	str r1, [r0]
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The rank shrinks into place
NONMATCH_FUNC void StageClearStageRank__Main_Appearing(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work         = TaskGetWork(StageClear__Singleton, StageClear);
    StageClearRankWork *rank = &work->rank;

    s16 t      = FX_Div(FX32_FROM_WHOLE(rank->timer), FX32_FROM_WHOLE(RANK_ZOOM_TIME));
    fx32 scale = RANK_SCALE_MIN;
    s32 power  = 3;
    do
    {
        scale = RANK_SCALE_MAX + MultiplyFX(scale - RANK_SCALE_MAX, t);
    } while (power-- != 0);
    rank->scale = scale;

    if (work->state == CLEAR_STATE_RANK_SKIP)
    {
        SetTaskMainEvent(rank->taskDisplay, StageClearRankDisplay__Main_Idle);
        StageClear__PlayRankGetSfx(work);
        DestroyCurrentTask();
    }

    if ((u32)rank->timer >= RANK_ZOOM_TIME)
    {
        StageClear__PlayRankGetSfx(work);
        SetTaskMainEvent(rank->taskDisplay, StageClearRankDisplay__Main_Idle);
        ShakeScreen(SCREENSHAKE_TINY_MIDDLE);
        rank->timer = 0;
        SetCurrentTaskMainEvent(StageClearStageRank__Main_Shaking);
    }

    rank->timer++;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02159CF4
	bl DestroyCurrentTask
	pop {r3, r4, r5, r6, r7, pc}
_02159CF4:
	bl GetTaskWork_
	mov r5, r0
	ldr r0, =0x00000D98
	mov r1, #2
	add r0, r5, r0
	add r0, #0xcc
	ldr r0, [r0, #0]
	lsl r1, r1, #0x10
	lsl r0, r0, #0xc
	bl FX_Div
	lsl r0, r0, #0x10
	asr r6, r0, #0x10
	mov r0, #1
	mov r4, #3
	lsl r0, r0, #0xc
	asr r7, r6, #0x1f
_02159D18:
	mov r1, #6
	lsl r1, r1, #0xa
	sub r0, r0, r1
	asr r1, r0, #0x1f
	mov r2, r6
	mov r3, r7
	bl _ull_mul
	mov r2, #2
	lsl r2, r2, #0xa
	add r0, r0, r2
	ldr r2, =0x00000000
	adc r1, r2
	lsr r2, r0, #0xc
	lsl r1, r1, #0x14
	mov r0, #6
	orr r2, r1
	lsl r0, r0, #0xa
	mov r1, r4
	add r0, r2, r0
	sub r4, r4, #1
	cmp r1, #0
	bne _02159D18
	ldr r1, =0x00000D98
	add r1, r5, r1
	add r1, #0xd0
	str r0, [r1]
	ldr r0, [r5, #4]
	cmp r0, #4
	bne _02159D6C
	ldr r0, =0x00000D98
	ldr r1, =StageClearRankDisplay__Main_Idle
	add r0, r5, r0
	add r0, #0xe0
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	mov r0, r5
	bl StageClear__PlayRankGetSfx
	bl DestroyCurrentTask
_02159D6C:
	ldr r0, =0x00000D98
	add r0, r5, r0
	add r0, #0xcc
	ldr r0, [r0, #0]
	cmp r0, #0x20
	blo _02159DA2
	mov r0, r5
	bl StageClear__PlayRankGetSfx
	ldr r0, =0x00000D98
	ldr r1, =StageClearRankDisplay__Main_Idle
	add r0, r5, r0
	add r0, #0xe0
	ldr r0, [r0, #0]
	bl SetTaskMainEvent
	mov r0, #6
	bl ShakeScreen
	ldr r0, =0x00000D98
	mov r1, #0
	add r0, r5, r0
	add r0, #0xcc
	str r1, [r0]
	ldr r0, =StageClearStageRank__Main_Shaking
	bl SetCurrentTaskMainEvent
_02159DA2:
	ldr r0, =0x00000D98
	add r0, r5, r0
	add r0, #0xcc
	ldr r0, [r0, #0]
	add r1, r0, #1
	ldr r0, =0x00000D98
	add r0, r5, r0
	add r0, #0xcc
	str r1, [r0]
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The screen shakes with the rank
NONMATCH_FUNC void StageClearStageRank__Main_Shaking(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work         = TaskGetWork(StageClear__Singleton, StageClear);
    StageClearRankWork *rank = &work->rank;

    s32 offset;

    // the border and the rank shake against each other
    offset                = FX32_TO_WHOLE(GetScreenShakeOffsetX());
    rank->aniBorder.pos.x = rank->pos.x + offset;
    offset                = FX32_TO_WHOLE(GetScreenShakeOffsetY());
    rank->aniBorder.pos.y = rank->pos.y + offset;
    offset                = FX32_TO_WHOLE(GetScreenShakeOffsetX());
    rank->aniRank.pos.x   = rank->pos.x - offset;
    offset                = FX32_TO_WHOLE(GetScreenShakeOffsetY());
    rank->aniRank.pos.y   = rank->pos.y - offset;

    if (work->state == CLEAR_STATE_RANK_SKIP)
    {
        SetTaskMainEvent(rank->taskDisplay, StageClearRankDisplay__Main_Idle);
        DestroyCurrentTask();
    }

    if (ShakeScreen(SCREENSHAKE_GET_ACTIVE) == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    rank->timer++;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02159DDC
	bl DestroyCurrentTask
	pop {r4, r5, r6, pc}
_02159DDC:
	bl GetTaskWork_
	mov r6, r0
	ldr r0, =0x00000D98
	add r4, r6, r0
	mov r5, r4
	add r5, #0x64
	bl GetScreenShakeOffsetX
	mov r1, #0xc8
	ldrsh r1, [r4, r1]
	asr r0, r0, #0xc
	add r0, r1, r0
	strh r0, [r5, #8]
	bl GetScreenShakeOffsetY
	mov r1, #0xca
	ldrsh r1, [r4, r1]
	asr r0, r0, #0xc
	add r0, r1, r0
	strh r0, [r5, #0xa]
	bl GetScreenShakeOffsetX
	mov r1, #0xc8
	ldrsh r1, [r4, r1]
	asr r0, r0, #0xc
	sub r0, r1, r0
	strh r0, [r4, #8]
	bl GetScreenShakeOffsetY
	mov r1, #0xca
	ldrsh r1, [r4, r1]
	asr r0, r0, #0xc
	sub r0, r1, r0
	strh r0, [r4, #0xa]
	ldr r0, [r6, #4]
	cmp r0, #4
	bne _02159E38
	mov r0, r4
	add r0, #0xe0
	ldr r0, [r0, #0]
	ldr r1, =StageClearRankDisplay__Main_Idle
	bl SetTaskMainEvent
	bl DestroyCurrentTask
_02159E38:
	mov r0, #0x11
	bl ShakeScreen
	cmp r0, #0
	bne _02159E48
	bl DestroyCurrentTask
	pop {r4, r5, r6, pc}
_02159E48:
	mov r0, r4
	add r0, #0xcc
	ldr r0, [r0, #0]
	add r4, #0xcc
	add r0, r0, #1
	str r0, [r4]
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the rank while it comes
NONMATCH_FUNC void StageClearRankDisplay__Main_Appear(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClearRankWork *rank = &TaskGetWork(StageClear__Singleton, StageClear)->rank;

    AnimatorSprite__DrawFrame(&rank->aniBorder);

    if (rank->visible)
    {
        AnimatorSprite__DrawFrameRotoZoom(&rank->aniRank, rank->scale, rank->scale, 0);

        if (StageClear__IsTimeAttack())
            AnimatorSprite__DrawFrameRotoZoom(&rank->aniRecord, rank->scale, rank->scale, 0);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02159E74
	bl DestroyCurrentTask
	pop {r3, r4, r5, pc}
_02159E74:
	bl GetTaskWork_
	ldr r4, =0x00000D98
	mov r5, r0
	add r0, r5, r4
	add r0, #0x64
	bl AnimatorSprite__DrawFrame
	add r0, r5, r4
	add r0, #0xdc
	ldr r0, [r0, #0]
	cmp r0, #0
	beq _02159EBA
	add r0, r5, r4
	add r0, #0xd0
	ldr r1, [r0, #0]
	add r0, r5, r4
	mov r2, r1
	mov r3, #0
	bl AnimatorSprite__DrawFrameRotoZoom
	ldr r0, [r5, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	beq _02159EBA
	add r0, r5, r4
	add r0, #0xd0
	ldr r1, [r0, #0]
	add r0, r5, r4
	add r0, #0xec
	mov r2, r1
	mov r3, #0
	bl AnimatorSprite__DrawFrameRotoZoom
_02159EBA:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the rank in place
NONMATCH_FUNC void StageClearRankDisplay__Main_Idle(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClearRankWork *rank = &TaskGetWork(StageClear__Singleton, StageClear)->rank;

    AnimatorSprite__DrawFrame(&rank->aniBorder);
    AnimatorSprite__DrawFrame(&rank->aniRank);

    if (StageClear__IsTimeAttack())
        AnimatorSprite__DrawFrame(&rank->aniRecord);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02159ED4
	bl DestroyCurrentTask
	pop {r3, r4, r5, pc}
_02159ED4:
	bl GetTaskWork_
	ldr r4, =0x00000D98
	mov r5, r0
	add r0, r5, r4
	add r0, #0x64
	bl AnimatorSprite__DrawFrame
	add r0, r5, r4
	bl AnimatorSprite__DrawFrame
	ldr r0, [r5, #0]
	bl StageClear__IsTimeAttack
	cmp r0, #0
	beq _02159EFC
	add r0, r5, r4
	add r0, #0xec
	bl AnimatorSprite__DrawFrame
_02159EFC:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the turn of the materials
NONMATCH_FUNC void StageClearMaterialReward__Main_Init(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work             = TaskGetWork(StageClear__Singleton, StageClear);
    StageClearMaterial *material = &work->material;
    u32 i;

    material->count = StageClear__GetMaterialCount();

    if (work->state == CLEAR_STATE_REWARD_SKIP)
    {
        StageClearMaterialReward__Burst(work);
        TaskCreateNoWork(StageClearMaterialReward__Main_Draw, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x85, TASK_GROUP(0), "StageClearMaterialReward");
    }
    else if (work->state == CLEAR_STATE_REWARD)
    {
        for (i = 0; i < ORB_COUNT; i++)
        {
            material->pos[i].x = 120;
            material->pos[i].y = 395;

            // the places are centered on the screen
            material->target[i].x = ((i * 192) / 4 + 128) - (material->count - 1) * 192 / 4 / 2;
            material->target[i].y = 96;
        }

        material->timer = 0;
        SetCurrentTaskMainEvent(StageClearMaterialReward__Main_JewelSpin);
        TaskCreateNoWork(StageClearMaterialReward__Main_Sparks, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x46, TASK_GROUP(0), "StageClearMaterialReward");
        TaskCreateNoWork(StageClearMaterialReward__Main_Draw, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x85, TASK_GROUP(0), "StageClearMaterialReward");
        PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, work->sfxArc, SFX_REWARD);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x10
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02159F1C
	bl DestroyCurrentTask
	add sp, #0x10
	pop {r3, r4, r5, r6, r7, pc}
_02159F1C:
	bl GetTaskWork_
	ldr r1, =0x00000EEC
	str r0, [sp, #0xc]
	add r4, r0, r1
	bl StageClear__GetMaterialCount
	mov r1, #0xe9
	lsl r1, r1, #2
	strh r0, [r4, r1]
	ldr r0, [sp, #0xc]
	ldr r0, [r0, #4]
	cmp r0, #6
	bne _02159F56
	ldr r0, [sp, #0xc]
	bl StageClearMaterialReward__Burst
	mov r1, #0
	mov r0, #0x85
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageClearMaterialReward__Main_Draw
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	add sp, #0x10
	pop {r3, r4, r5, r6, r7, pc}
_02159F56:
	cmp r0, #5
	bne _02159FF2
	mov r3, #0
	mov r5, r4
	mov r6, r3
	mov r7, #0x78
_02159F62:
	mov r0, #0x8d
	lsl r0, r0, #2
	mov r1, r0
	strh r7, [r5, r0]
	sub r1, #0xa9
	add r0, r0, #2
	strh r1, [r5, r0]
	mov r0, #0xe9
	lsl r0, r0, #2
	ldrh r0, [r4, r0]
	mov r1, #0xc0
	lsr r2, r6, #2
	sub r0, r0, #1
	mul r1, r0
	asr r0, r1, #1
	lsr r0, r0, #0x1e
	add r0, r1, r0
	asr r1, r0, #2
	lsr r0, r1, #0x1f
	add r0, r1, r0
	add r2, #0x80
	asr r0, r0, #1
	sub r1, r2, r0
	mov r0, #0x92
	lsl r0, r0, #2
	strh r1, [r5, r0]
	mov r1, #0x60
	add r0, r0, #2
	strh r1, [r5, r0]
	add r3, r3, #1
	add r5, r5, #4
	add r6, #0xc0
	cmp r3, #5
	blo _02159F62
	ldr r0, =0x0000126C
	mov r1, #0
	strh r1, [r4, r0]
	ldr r0, =StageClearMaterialReward__Main_JewelSpin
	bl SetCurrentTaskMainEvent
	mov r1, #0
	mov r0, #0x46
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageClearMaterialReward__Main_Sparks
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	mov r1, #0
	mov r0, #0x85
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =StageClearMaterialReward__Main_Draw
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	ldr r1, =0x00002CBC
	ldr r0, [sp, #0xc]
	ldr r0, [r0, r1]
	str r0, [sp]
	mov r0, #5
	str r0, [sp, #4]
	mov r0, #0
	sub r1, r0, #1
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_02159FF2:
	add sp, #0x10
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The jewel spins before the materials come out
NONMATCH_FUNC void StageClearMaterialReward__Main_JewelSpin(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work = TaskGetWork(StageClear__Singleton, StageClear);

    if (work->state == CLEAR_STATE_REWARD_SKIP)
    {
        StageClearMaterialReward__Burst(work);
    }
    else if (++work->material.timer >= 64)
    {
        work->material.timer = 0;
        SetCurrentTaskMainEvent(StageClearMaterialReward__Main_JewelGather);
    }
    else
    {
        AnimatorSpriteDS__ProcessAnimation(&work->material.aniJewel, NULL, NULL);
    }
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215A024
	bl DestroyCurrentTask
	pop {r3, pc}
_0215A024:
	bl GetTaskWork_
	ldr r1, =0x00000EEC
	ldr r2, [r0, #4]
	add r1, r0, r1
	cmp r2, #6
	bne _0215A038
	bl StageClearMaterialReward__Burst
	pop {r3, pc}
_0215A038:
	ldr r0, =0x0000126C
	ldrh r2, [r1, r0]
	add r2, r2, #1
	strh r2, [r1, r0]
	ldrh r2, [r1, r0]
	cmp r2, #0x40
	blo _0215A052
	mov r2, #0
	strh r2, [r1, r0]
	ldr r0, =StageClearMaterialReward__Main_JewelGather
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
_0215A052:
	mov r0, r1
	mov r1, #0
	mov r2, r1
	bl AnimatorSpriteDS__ProcessAnimation
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The materials go up to their places, one after the other
NONMATCH_FUNC void StageClearMaterialReward__Main_JewelGather(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work             = TaskGetWork(StageClear__Singleton, StageClear);
    StageClearMaterial *material = &TaskGetWork(StageClear__Singleton, StageClear)->material;
    u32 i;

    if (work->state == CLEAR_STATE_REWARD_SKIP)
    {
        StageClearMaterialReward__Burst(work);
        return;
    }

    if (material->timer >= 80)
    {
        for (i = 0; i < ORB_COUNT; i++)
        {
            material->pos[i].x = material->target[i].x;
            material->pos[i].y = material->target[i].y;
        }

        material->timer = 0;
        SetCurrentTaskMainEvent(StageClearMaterialReward__Main_JewelHold);
        return;
    }

    AnimatorSpriteDS__ProcessAnimation(&material->aniJewel, NULL, NULL);

    for (i = 0; i < ORB_COUNT; i++)
    {
        s32 time = material->timer - i * ORB_GATHER_STEP;
        if (time < 0)
            time = 0;
        else if (time > ORB_GATHER_TIME)
            time = ORB_GATHER_TIME;

        s16 t              = (time << 12) / ORB_GATHER_TIME;
        material->pos[i].x = StageClear__EaseInOut(120, material->target[i].x, t, 3);
        material->pos[i].y = StageClear__EaseInOut(395, material->target[i].y, t, 3);
    }

    material->timer++;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215A080
	bl DestroyCurrentTask
	pop {r3, r4, r5, r6, r7, pc}
_0215A080:
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00000EEC
	add r7, r0, r1
	ldr r0, [r4, #4]
	cmp r0, #6
	bne _0215A0A0
	mov r0, r4
	bl StageClearMaterialReward__Burst
	pop {r3, r4, r5, r6, r7, pc}
_0215A0A0:
	ldr r0, =0x0000126C
	ldrh r0, [r7, r0]
	cmp r0, #0x50
	blo _0215A0D8
	mov r6, #0x92
	lsl r6, r6, #2
	mov r2, r6
	mov r4, r6
	mov r0, #0
	mov r1, r7
	sub r2, #0x14
	add r3, r6, #2
	sub r4, #0x12
_0215A0BA:
	ldrsh r5, [r1, r6]
	add r0, r0, #1
	strh r5, [r1, r2]
	ldrsh r5, [r1, r3]
	strh r5, [r1, r4]
	add r1, r1, #4
	cmp r0, #5
	blo _0215A0BA
	ldr r0, =0x0000126C
	mov r1, #0
	strh r1, [r7, r0]
	ldr r0, =StageClearMaterialReward__Main_JewelHold
	bl SetCurrentTaskMainEvent
	pop {r3, r4, r5, r6, r7, pc}
_0215A0D8:
	mov r1, #0
	mov r0, r7
	mov r2, r1
	bl AnimatorSpriteDS__ProcessAnimation
	mov r5, #0
	mov r4, r7
_0215A0E6:
	ldr r0, =0x0000126C
	ldrh r1, [r7, r0]
	mov r0, #0xa
	mul r0, r5
	sub r0, r1, r0
	bpl _0215A0F6
	mov r0, #0
	b _0215A0FC
_0215A0F6:
	cmp r0, #0x28
	ble _0215A0FC
	mov r0, #0x28
_0215A0FC:
	lsl r0, r0, #0xc
	mov r1, #0x28
	bl _s32_div_f
	mov r6, r0
	mov r1, #0x92
	lsl r1, r1, #2
	lsl r2, r6, #0x10
	ldrsh r1, [r4, r1]
	mov r0, #0x78
	asr r2, r2, #0x10
	mov r3, #3
	bl StageClear__EaseInOut
	mov r1, #0x8d
	lsl r1, r1, #2
	strh r0, [r4, r1]
	mov r0, r1
	add r1, #0x16
	lsl r2, r6, #0x10
	ldrsh r1, [r4, r1]
	sub r0, #0xa9
	asr r2, r2, #0x10
	mov r3, #3
	bl StageClear__EaseInOut
	ldr r1, =0x00000236
	add r5, r5, #1
	strh r0, [r4, r1]
	add r4, r4, #4
	cmp r5, #5
	blo _0215A0E6
	ldr r0, =0x0000126C
	ldrh r1, [r7, r0]
	add r1, r1, #1
	strh r1, [r7, r0]
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The jewel waits with the materials around it
NONMATCH_FUNC void StageClearMaterialReward__Main_JewelHold(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work             = TaskGetWork(StageClear__Singleton, StageClear);
    StageClearMaterial *material = &TaskGetWork(StageClear__Singleton, StageClear)->material;

    if (work->state == CLEAR_STATE_REWARD_SKIP)
    {
        StageClearMaterialReward__Burst(work);
    }
    else if (material->timer >= 40)
    {
        TaskGetWork(StageClear__Singleton, StageClear)->state = CLEAR_STATE_WAIT_END;
        StageClearMaterialReward__Burst(work);
    }
    else
    {
        AnimatorSpriteDS__ProcessAnimation(&material->aniJewel, NULL, NULL);
        material->timer++;
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215A16C
	bl DestroyCurrentTask
	pop {r3, r4, r5, pc}
_0215A16C:
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r1, =0x00000EEC
	add r5, r0, r1
	ldr r0, [r4, #4]
	cmp r0, #6
	bne _0215A18C
	mov r0, r4
	bl StageClearMaterialReward__Burst
	pop {r3, r4, r5, pc}
_0215A18C:
	ldr r0, =0x0000126C
	ldrh r0, [r5, r0]
	cmp r0, #0x28
	blo _0215A1A8
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #7
	str r1, [r0, #4]
	mov r0, r4
	bl StageClearMaterialReward__Burst
	pop {r3, r4, r5, pc}
_0215A1A8:
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSpriteDS__ProcessAnimation
	ldr r0, =0x0000126C
	ldrh r1, [r5, r0]
	add r1, r1, #1
	strh r1, [r5, r0]
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits before the next rings of light
NONMATCH_FUNC void StageClearMaterialReward__Main_WaitRings(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work = TaskGetWork(StageClear__Singleton, StageClear);

    if ((u32)work->material.ringWait <= work->material.timer)
        SetCurrentTaskMainEvent(StageClearMaterialReward__Main_Rings);
    else
        work->material.timer++;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215A1D8
	bl DestroyCurrentTask
	pop {r3, pc}
_0215A1D8:
	bl GetTaskWork_
	ldr r1, =0x00000EEC
	add r3, r0, r1
	mov r0, #0x3a
	lsl r0, r0, #4
	ldr r2, [r3, r0]
	ldr r0, =0x0000126C
	ldrh r1, [r3, r0]
	cmp r2, r1
	bhi _0215A1F6
	ldr r0, =StageClearMaterialReward__Main_Rings
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
_0215A1F6:
	add r1, r1, #1
	strh r1, [r3, r0]
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Grows the rings of light; when they are gone, another one comes after a while
NONMATCH_FUNC void StageClearMaterialReward__Main_Rings(void)
{
#ifdef NON_MATCHING
    BOOL active = FALSE;

    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClearMaterial *material = &TaskGetWork(StageClear__Singleton, StageClear)->material;
    StageClearRing *ring;

    for (ring = &material->ring[0]; ring != &material->ring[RING_COUNT]; ring++)
    {
        fx32 scale = ring->scale;
        if (scale > 2.8 * FX32_ONE)
        {
            ring->scale      = 0;
            ring->scaleSpeed = 0;
        }
        else if (scale != 0 || ring->scaleSpeed != 0)
        {
            active = TRUE;
            ring->scale += ring->scaleSpeed;
        }
    }

    if (!active)
    {
        material->ring[1].scale      = 0;
        material->ring[1].scaleSpeed = 0x7A;
        material->ringWait           = 64;
        material->timer              = 0;
        SetCurrentTaskMainEvent(StageClearMaterialReward__Main_WaitRings);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r0, =StageClear__Singleton
	mov r7, #0
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215A21E
	bl DestroyCurrentTask
	pop {r3, r4, r5, r6, r7, pc}
_0215A21E:
	bl GetTaskWork_
	ldr r1, =0x00000EEC
	add r0, r0, r1
	mov r1, #0x97
	lsl r1, r1, #2
	add r4, r0, r1
	mov r1, #0x3a
	lsl r1, r1, #4
	add r6, r0, r1
	str r0, [sp]
	cmp r4, r6
	beq _0215A270
_0215A238:
	ldr r5, [r4, #0x64]
	mov r0, r5
	bl _dflt
	mov r2, r0
	mov r3, r1
	ldr r0, =0x66666666
	ldr r1, =0x40C66666
	bl _dleq
	bhs _0215A256
	mov r0, #0
	str r0, [r4, #0x64]
	str r0, [r4, #0x68]
	b _0215A26A
_0215A256:
	cmp r5, #0
	bne _0215A260
	ldr r0, [r4, #0x68]
	cmp r0, #0
	beq _0215A26A
_0215A260:
	ldr r1, [r4, #0x64]
	ldr r0, [r4, #0x68]
	mov r7, #1
	add r0, r1, r0
	str r0, [r4, #0x64]
_0215A26A:
	add r4, #0x6c
	cmp r4, r6
	bne _0215A238
_0215A270:
	cmp r7, #0
	bne _0215A296
	mov r1, #0xb2
	ldr r0, [sp]
	lsl r1, r1, #2
	add r2, r0, r1
	mov r3, #0
	str r3, [r2, #0x64]
	mov r0, #0x7a
	str r0, [r2, #0x68]
	ldr r0, [sp]
	mov r2, #0x40
	add r1, #0xd8
	str r2, [r0, r1]
	ldr r1, =0x0000126C
	strh r3, [r0, r1]
	ldr r0, =StageClearMaterialReward__Main_WaitRings
	bl SetCurrentTaskMainEvent
_0215A296:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Turns the materials around their places
NONMATCH_FUNC void StageClearMaterialOrbit__Main(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClearMaterial *material = &TaskGetWork(StageClear__Singleton, StageClear)->material;
    StageClearOrb *orb;
    StageClearOrb *orbEnd = &material->orb[material->count];

    for (orb = &material->orb[0]; orb != orbEnd; orb++)
    {
        orb->angleX += orb->speedX;
        orb->angleY += orb->speedY;
    }
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215A2C0
	bl DestroyCurrentTask
	pop {r3, pc}
_0215A2C0:
	bl GetTaskWork_
	ldr r1, =0x00000EEC
	add r2, r0, r1
	ldr r1, =0x000003AA
	add r0, r2, r1
	sub r1, r1, #6
	ldrh r2, [r2, r1]
	mov r1, #0xe
	mul r1, r2
	add r3, r0, r1
	cmp r0, r3
	beq _0215A2F0
_0215A2DA:
	ldrh r2, [r0, #4]
	ldrh r1, [r0, #8]
	add r1, r2, r1
	strh r1, [r0, #4]
	ldrh r2, [r0, #6]
	ldrh r1, [r0, #0xa]
	add r1, r2, r1
	strh r1, [r0, #6]
	add r0, #0xe
	cmp r0, r3
	bne _0215A2DA
_0215A2F0:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The sparks come out of one of the materials, another one each frame
// The check's only difference: a count of 0, where the original's division by 0 is not GCC's. The count is 1 to 4
NONMATCH_FUNC void StageClearMaterialReward__Main_Sparks(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClearMaterial *material = &TaskGetWork(StageClear__Singleton, StageClear)->material;

    u32 i                     = RenderCore_GetDMARenderCount() % material->count;
    material->sparks.origin.x = FX32_FROM_WHOLE(material->pos[i].x);
    material->sparks.origin.y = FX32_FROM_WHOLE(material->pos[i].y);
    StageClearSparks__Process(&material->sparks);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215A310
	bl DestroyCurrentTask
	pop {r4, pc}
_0215A310:
	bl GetTaskWork_
	ldr r1, =0x00000EEC
	add r4, r0, r1
	bl RenderCore_GetDMARenderCount
	mov r1, #0xe9
	lsl r1, r1, #2
	ldrh r1, [r4, r1]
	bl _u32_div_f
	lsl r0, r1, #2
	add r2, r4, r0
	mov r0, #0x8d
	lsl r0, r0, #2
	ldrsh r1, [r2, r0]
	add r0, r0, #2
	lsl r3, r1, #0xc
	ldr r1, =0x00001254
	str r3, [r4, r1]
	ldrsh r0, [r2, r0]
	lsl r2, r0, #0xc
	add r0, r1, #4
	str r2, [r4, r0]
	mov r0, #0x3f
	lsl r0, r0, #4
	add r0, r4, r0
	bl StageClearSparks__Process
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the jewel with the materials, the rings, their names and the sparks
NONMATCH_FUNC void StageClearMaterialReward__Main_Draw(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work             = TaskGetWork(StageClear__Singleton, StageClear);
    StageClearMaterial *material = &work->material;
    AnimatorSprite *animator;
    u32 i;

    // the same jewel is drawn at each place, on the screen it is in
    for (i = 0; i < material->count; i++)
    {
        if (material->pos[i].y <= 232)
        {
            material->aniJewel.position[1].x = material->pos[i].x;
            material->aniJewel.position[1].y = material->pos[i].y;
            material->aniJewel.flags         = (material->aniJewel.flags | ANIMATORSPRITEDS_FLAG_DISABLE_A) & ~ANIMATORSPRITEDS_FLAG_DISABLE_B;
        }
        else
        {
            material->aniJewel.position[0].x = material->pos[i].x;
            material->aniJewel.position[0].y = material->pos[i].y - SPARK_SCREEN_GAP;
            material->aniJewel.flags         = (material->aniJewel.flags & ~ANIMATORSPRITEDS_FLAG_DISABLE_A) | ANIMATORSPRITEDS_FLAG_DISABLE_B;
        }

        if (work->mode == CLEAR_MODE_MISSION)
            material->aniJewel.flags |= ANIMATORSPRITEDS_FLAG_DISABLE_A;

        AnimatorSpriteDS__DrawFrame(&material->aniJewel);
        material->aniJewel.flags = material->aniJewel.flags & ~ANIMATORSPRITEDS_FLAG_DISABLE_A & ~ANIMATORSPRITEDS_FLAG_DISABLE_B;
    }

    for (i = 0; i < RING_COUNT; i++)
    {
        animator        = &material->ring[i].animator;
        animator->pos.x = 128;
        animator->pos.y = 96;

        fx32 scale = material->ring[i].scale;
        if (scale > 0)
        {
            if (scale > FLOAT_TO_FX32(1.0))
                animator->flags |= ANIMATOR_FLAG_ENABLE_SCALE;
            else
                animator->flags &= ~ANIMATOR_FLAG_ENABLE_SCALE;

            // a ring is drawn as six turned copies
            AnimatorSprite__DrawFrameRotoZoom(animator, scale, scale, FLOAT_DEG_TO_IDX(0.0));
            AnimatorSprite__DrawFrameRotoZoom(animator, scale, scale, FLOAT_DEG_TO_IDX(90.0));
            AnimatorSprite__DrawFrameRotoZoom(animator, scale, scale, FLOAT_DEG_TO_IDX(180.0));
            AnimatorSprite__DrawFrameRotoZoom(animator, scale, scale, FLOAT_DEG_TO_IDX(270.0));
            animator->oamOrder += 3;
            AnimatorSprite__DrawFrameRotoZoom(animator, scale, scale, FLOAT_DEG_TO_IDX(135.0));
            AnimatorSprite__DrawFrameRotoZoom(animator, scale, scale, FLOAT_DEG_TO_IDX(315.0));
            animator->oamOrder -= 3;
        }
    }

    StageClearOrb *orb;
    StageClearOrb *orbEnd = &material->orb[material->count];
    i                     = 0;
    for (orb = &material->orb[0]; orb != orbEnd; orb++)
    {
        animator        = &material->aniIcon[(i++ * 2) / material->count];
        animator->pos.x = orb->x + ((SinFX(orb->angleX) * orb->radiusX) >> 12);
        animator->pos.y = orb->y + ((SinFX(orb->angleY) * orb->radiusY) >> 12);
        AnimatorSprite__DrawFrame(animator);
    }

    for (animator = &material->aniName[0]; animator != &material->aniName[MATERIAL_COUNT]; animator++)
        AnimatorSprite__DrawFrame(animator);

    StageClearSparks__Draw(&material->sparks);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x20
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215A36C
	bl DestroyCurrentTask
	add sp, #0x20
	pop {r3, r4, r5, r6, r7, pc}
_0215A36C:
	bl GetTaskWork_
	ldr r1, =0x00000EEC
	str r0, [sp, #4]
	add r6, r0, r1
	mov r0, #0xe9
	lsl r0, r0, #2
	ldrh r0, [r6, r0]
	mov r7, #0
	cmp r0, #0
	bls _0215A41C
	mov r0, #0x8d
	lsl r0, r0, #2
	add r5, r6, r0
	mov r0, #1
	str r0, [sp, #0x10]
	mov r0, #2
	str r0, [sp, #0xc]
	mov r0, #1
	mov r4, r6
	str r0, [sp, #0x18]
	mov r0, #2
	add r4, #0x64
	str r0, [sp, #0x14]
_0215A39C:
	mov r0, #2
	ldrsh r0, [r5, r0]
	cmp r0, #0xe8
	bgt _0215A3C6
	mov r0, #0
	ldrsh r1, [r5, r0]
	mov r0, r6
	add r0, #0x6c
	strh r1, [r0]
	mov r0, #2
	ldrsh r1, [r5, r0]
	mov r0, r6
	add r0, #0x6e
	strh r1, [r0]
	ldr r1, [r4, #0]
	mov r0, #1
	orr r1, r0
	ldr r0, [sp, #0xc]
	bic r1, r0
	str r1, [r4]
	b _0215A3EC
_0215A3C6:
	mov r0, #0
	ldrsh r1, [r5, r0]
	mov r0, r6
	add r0, #0x68
	strh r1, [r0]
	mov r0, #2
	ldrsh r1, [r5, r0]
	mov r0, #0x11
	lsl r0, r0, #4
	sub r1, r1, r0
	mov r0, r6
	add r0, #0x6a
	strh r1, [r0]
	ldr r1, [r4, #0]
	ldr r0, [sp, #0x10]
	bic r1, r0
	mov r0, #2
	orr r0, r1
	str r0, [r4]
_0215A3EC:
	ldr r0, [sp, #4]
	ldr r0, [r0, #0]
	cmp r0, #2
	bne _0215A3FC
	ldr r1, [r4, #0]
	mov r0, #1
	orr r0, r1
	str r0, [r4]
_0215A3FC:
	mov r0, r6
	bl AnimatorSpriteDS__DrawFrame
	ldr r1, [r4, #0]
	ldr r0, [sp, #0x18]
	add r7, r7, #1
	bic r1, r0
	ldr r0, [sp, #0x14]
	add r5, r5, #4
	bic r1, r0
	mov r0, #0xe9
	str r1, [r4]
	lsl r0, r0, #2
	ldrh r0, [r6, r0]
	cmp r7, r0
	blo _0215A39C
_0215A41C:
	mov r0, #0
	str r0, [sp]
	mov r0, #0x97
	lsl r0, r0, #2
	add r5, r6, r0
	mov r7, r6
_0215A428:
	mov r0, #0x80
	strh r0, [r5, #8]
	mov r0, #0x60
	strh r0, [r5, #0xa]
	mov r0, #0xb
	lsl r0, r0, #6
	ldr r4, [r7, r0]
	cmp r4, #0
	ble _0215A4BE
	mov r0, #1
	lsl r0, r0, #0xc
	cmp r4, r0
	ldr r1, [r5, #0x3c]
	ble _0215A44A
	lsr r0, r0, #3
	orr r0, r1
	b _0215A44E
_0215A44A:
	ldr r0, =0xFFFFFDFF
	and r0, r1
_0215A44E:
	str r0, [r5, #0x3c]
	mov r0, r5
	mov r1, r4
	mov r2, r4
	mov r3, #0
	bl AnimatorSprite__DrawFrameRotoZoom
	mov r3, #1
	mov r0, r5
	mov r1, r4
	mov r2, r4
	lsl r3, r3, #0xe
	bl AnimatorSprite__DrawFrameRotoZoom
	mov r3, #2
	mov r0, r5
	mov r1, r4
	mov r2, r4
	lsl r3, r3, #0xe
	bl AnimatorSprite__DrawFrameRotoZoom
	mov r3, #3
	mov r0, r5
	mov r1, r4
	mov r2, r4
	lsl r3, r3, #0xe
	bl AnimatorSprite__DrawFrameRotoZoom
	mov r0, r5
	add r0, #0x57
	ldrb r0, [r0, #0]
	mov r3, #6
	mov r2, r4
	add r1, r0, #3
	mov r0, r5
	add r0, #0x57
	strb r1, [r0]
	mov r0, r5
	mov r1, r4
	lsl r3, r3, #0xc
	bl AnimatorSprite__DrawFrameRotoZoom
	mov r3, #0xe
	mov r0, r5
	mov r1, r4
	mov r2, r4
	lsl r3, r3, #0xc
	bl AnimatorSprite__DrawFrameRotoZoom
	mov r0, r5
	add r0, #0x57
	ldrb r0, [r0, #0]
	sub r1, r0, #3
	mov r0, r5
	add r0, #0x57
	strb r1, [r0]
_0215A4BE:
	ldr r0, [sp]
	add r5, #0x6c
	add r0, r0, #1
	add r7, #0x6c
	str r0, [sp]
	cmp r0, #3
	blo _0215A428
	ldr r0, =0x000003AA
	mov r7, #0
	add r4, r6, r0
	sub r0, r0, #6
	ldrh r1, [r6, r0]
	mov r0, #0xe
	mul r0, r1
	add r0, r4, r0
	str r0, [sp, #0x1c]
	cmp r4, r0
	beq _0215A53C
	mov r0, r6
	str r0, [sp, #8]
	add r0, #0xa4
	str r0, [sp, #8]
_0215A4EA:
	mov r1, #0xe9
	lsl r1, r1, #2
	ldrh r1, [r6, r1]
	lsl r0, r7, #1
	add r7, r7, #1
	bl _u32_div_f
	mov r1, #0x64
	mul r1, r0
	ldr r0, [sp, #8]
	ldrb r3, [r4, #0xc]
	add r0, r0, r1
	mov r1, #0
	ldrsh r5, [r4, r1]
	ldrh r1, [r4, #4]
	asr r1, r1, #4
	lsl r2, r1, #2
	ldr r1, =FX_SinCosTable_
	ldrsh r1, [r1, r2]
	mul r1, r3
	asr r1, r1, #0xc
	add r1, r5, r1
	strh r1, [r0, #8]
	mov r1, #2
	ldrsh r5, [r4, r1]
	ldrh r1, [r4, #6]
	ldrb r3, [r4, #0xd]
	asr r1, r1, #4
	lsl r2, r1, #2
	ldr r1, =FX_SinCosTable_
	ldrsh r1, [r1, r2]
	mul r1, r3
	asr r1, r1, #0xc
	add r1, r5, r1
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	ldr r0, [sp, #0x1c]
	add r4, #0xe
	cmp r4, r0
	bne _0215A4EA
_0215A53C:
	mov r0, #0x5b
	lsl r0, r0, #2
	add r4, r6, r0
	add r0, #0xc8
	add r5, r6, r0
	cmp r4, r5
	beq _0215A556
_0215A54A:
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	add r4, #0x64
	cmp r4, r5
	bne _0215A54A
_0215A556:
	mov r0, #0x3f
	lsl r0, r0, #4
	add r0, r6, r0
	bl StageClearSparks__Draw
	add sp, #0x20
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits before the list of times comes in
NONMATCH_FUNC void StageClearTimeAttackRankList__Main(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClearRankList *rankList = &TaskGetWork(StageClear__Singleton, StageClear)->rankList;

    if (++rankList->timer > LIST_DELAY)
    {
        TimeAttackRankList__SlideIn(&rankList->list);
        rankList->timer = 0;
        SetCurrentTaskMainEvent(StageClearTimeAttackRankList__Main_Wait);
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215A588
	bl DestroyCurrentTask
	pop {r4, pc}
_0215A588:
	bl GetTaskWork_
	ldr r1, =0x0000215C
	add r4, r0, r1
	mov r0, #0x65
	lsl r0, r0, #4
	ldrh r1, [r4, r0]
	add r1, r1, #1
	strh r1, [r4, r0]
	ldrh r0, [r4, r0]
	cmp r0, #8
	bls _0215A5B6
	mov r0, r4
	add r0, #0x90
	bl TimeAttackRankList__SlideIn
	mov r0, #0x65
	mov r1, #0
	lsl r0, r0, #4
	strh r1, [r4, r0]
	ldr r0, =StageClearTimeAttackRankList__Main_Wait
	bl SetCurrentTaskMainEvent
_0215A5B6:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits, or until a button is pressed
NONMATCH_FUNC void StageClearTimeAttackRankList__Main_Wait(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClearRankList *rankList = &TaskGetWork(StageClear__Singleton, StageClear)->rankList;

    if ((padInput.btnPress & BUTTONS_CONFIRM) != 0 || ++rankList->timer > LIST_TIME)
    {
        rankList->timer = 0;
        SetCurrentTaskMainEvent(StageClearTimeAttackRankList__Main_Mark);
    }
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215A5D4
	bl DestroyCurrentTask
	pop {r3, pc}
_0215A5D4:
	bl GetTaskWork_
	ldr r1, =0x0000215C
	add r0, r0, r1
	ldr r1, =padInput
	ldrh r2, [r1, #4]
	ldr r1, =0x00000C03
	tst r1, r2
	bne _0215A5F6
	mov r1, #0x65
	lsl r1, r1, #4
	ldrh r2, [r0, r1]
	add r2, r2, #1
	strh r2, [r0, r1]
	ldrh r1, [r0, r1]
	cmp r1, #0xd7
	bls _0215A604
_0215A5F6:
	mov r1, #0x65
	mov r2, #0
	lsl r1, r1, #4
	strh r2, [r0, r1]
	ldr r0, =StageClearTimeAttackRankList__Main_Mark
	bl SetCurrentTaskMainEvent
_0215A604:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Marks the new time in the list
NONMATCH_FUNC void StageClearTimeAttackRankList__Main_Mark(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work             = TaskGetWork(StageClear__Singleton, StageClear);
    StageClearRankList *rankList = &work->rankList;
    u32 i;

    if ((padInput.btnPress & BUTTONS_CONFIRM) != 0 || ++rankList->timer > LIST_MARK_TIME)
    {
        rankList->list.chosenRank = work->rank.record;

        s32 character = work->character;
        for (i = 0; i < RECORD_COUNT; i++)
        {
            TimeAttackRankList__SetRecord(&rankList->list, i, SaveGame__GetTimeAttackRecord(&saveGame.timeAttack, character, StageClear__GetTimeAttackStageID(), (u8)(i + 1)),
                                          character);
        }

        TimeAttackRankList__PrintRecords(&rankList->list, &rankList->font);
        DestroyCurrentTask();
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215A62C
	bl DestroyCurrentTask
	pop {r3, r4, r5, r6, r7, pc}
_0215A62C:
	bl GetTaskWork_
	ldr r1, =0x0000215C
	add r1, r0, r1
	str r1, [sp]
	ldr r1, =padInput
	ldrh r2, [r1, #4]
	ldr r1, =0x00000C03
	tst r1, r2
	bne _0215A654
	mov r2, #0x65
	ldr r1, [sp]
	lsl r2, r2, #4
	ldrh r1, [r1, r2]
	add r3, r1, #1
	ldr r1, [sp]
	strh r3, [r1, r2]
	ldrh r1, [r1, r2]
	cmp r1, #0xb5
	bls _0215A6A0
_0215A654:
	ldr r1, =0x00000E7C
	ldr r4, [sp]
	ldrh r2, [r0, r1]
	ldr r1, =0x00000564
	add r4, #0x90
	strh r2, [r4, r1]
	ldr r6, [r0, #8]
	mov r5, #0
	lsl r0, r6, #0x18
	lsr r7, r0, #0x18
_0215A668:
	bl StageClear__GetTimeAttackStageID
	add r3, r5, #1
	mov r2, r0
	lsl r3, r3, #0x18
	ldr r0, =saveGame+0x00000898
	mov r1, r7
	lsr r3, r3, #0x18
	bl SaveGame__GetTimeAttackRecord
	lsl r1, r5, #0x10
	mov r2, r0
	mov r0, r4
	lsr r1, r1, #0x10
	mov r3, r6
	bl TimeAttackRankList__SetRecord
	add r5, r5, #1
	cmp r5, #5
	blo _0215A668
	ldr r0, [sp]
	ldr r1, [sp]
	add r0, #0x90
	add r1, r1, #4
	bl TimeAttackRankList__PrintRecords
	bl DestroyCurrentTask
_0215A6A0:
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits a moment and, if the replay can be saved, asks about it
NONMATCH_FUNC void StageClearReplayPrompt__Main(void)
{
#ifdef NON_MATCHING
    StageClearPrompt *work = TaskGetWorkCurrent(StageClearPrompt);

    if (work->dialog == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    if (!work->askSaveReplay)
    {
        SetCurrentTaskMainEvent(StageClearReplayPrompt__Main_Selecting);
    }
    else if (--work->timer == 0)
    {
        StageClear *clear = TaskGetWork(StageClear__Singleton, StageClear);

        ConfirmDialog__Open(work->dialog, CONFIRMBUTTONS_TYPE_YES_NO_WIFI, GRAPHICS_ENGINE_A, DIALOG_PALETTE, 0, 0, work->window, clear->assets.mpcMenu, DIALOG_MESSAGE, 0,
                            DIALOG_FRAME);
        ConfirmDialog__SetPosition(work->dialog, 0, DIALOG_Y);
        ConfirmDialog__Process(work->dialog);
        FontWindow__PrepareSwapBuffer(work->window);
        PlaySysSfx(DIALOG_SFX);
        SetCurrentTaskMainEvent(StageClearReplayPrompt__Main_Selecting);
    }
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #0x1c
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #4]
	cmp r0, #0
	bne _0215A6D8
	bl DestroyCurrentTask
	add sp, #0x1c
	pop {r3, r4, pc}
_0215A6D8:
	ldr r0, [r4, #0xc]
	cmp r0, #0
	bne _0215A6E8
	ldr r0, =StageClearReplayPrompt__Main_Selecting
	bl SetCurrentTaskMainEvent
	add sp, #0x1c
	pop {r3, r4, pc}
_0215A6E8:
	ldr r0, [r4, #0]
	sub r0, r0, #1
	str r0, [r4]
	bne _0215A73C
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r2, #0
	str r2, [sp]
	str r2, [sp, #4]
	ldr r1, [r4, #8]
	mov r3, #7
	str r1, [sp, #8]
	ldr r0, [r0, #0x34]
	mov r1, #2
	str r0, [sp, #0xc]
	mov r0, #9
	str r0, [sp, #0x10]
	str r2, [sp, #0x14]
	str r1, [sp, #0x18]
	ldr r0, [r4, #4]
	bl ConfirmDialog__Open
	mov r1, #0
	mov r2, r1
	ldr r0, [r4, #4]
	sub r2, #0x10
	bl ConfirmDialog__SetPosition
	ldr r0, [r4, #4]
	bl ConfirmDialog__Process
	ldr r0, [r4, #8]
	bl FontWindow__PrepareSwapBuffer
	mov r0, #5
	bl PlaySysSfx
	ldr r0, =StageClearReplayPrompt__Main_Selecting
	bl SetCurrentTaskMainEvent
_0215A73C:
	add sp, #0x1c
	pop {r3, r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the answer, or for a button when nothing was asked
NONMATCH_FUNC void StageClearReplayPrompt__Main_Selecting(void)
{
#ifdef NON_MATCHING
    StageClearPrompt *work = TaskGetWorkCurrent(StageClearPrompt);

    if (work->dialog == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    if (!work->askSaveReplay)
    {
        if ((padInput.btnPress & BUTTONS_CONFIRM) != 0)
            StageClear__StartFadeOut(CLEAR_EXIT_NEXT_1);
    }
    else
    {
        ConfirmDialog__Process(work->dialog);
        FontWindow__PrepareSwapBuffer(work->window);

        if (ConfirmDialog__IsClosed(work->dialog))
        {
            switch (ConfirmDialog__GetSelection(work->dialog))
            {
                case CONFIRMBUTTONS_SELECTION_YES:
                    StageClear__StartFadeOut(CLEAR_EXIT_NEXT_2);
                    break;

                case CONFIRMBUTTONS_SELECTION_NO:
                    StageClear__StartFadeOut(CLEAR_EXIT_NEXT_1);
                    break;
            }
        }
    }
#else
    // clang-format off
	push {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #4]
	cmp r0, #0
	bne _0215A75C
	bl DestroyCurrentTask
	pop {r4, pc}
_0215A75C:
	ldr r1, [r4, #0xc]
	cmp r1, #0
	bne _0215A774
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	ldr r0, =0x00000C03
	tst r0, r1
	beq _0215A7A6
	mov r0, #1
	bl StageClear__StartFadeOut
	pop {r4, pc}
_0215A774:
	bl ConfirmDialog__Process
	ldr r0, [r4, #8]
	bl FontWindow__PrepareSwapBuffer
	ldr r0, [r4, #4]
	bl ConfirmDialog__IsClosed
	cmp r0, #0
	beq _0215A7A6
	ldr r0, [r4, #4]
	bl ConfirmDialog__GetSelection
	cmp r0, #0
	beq _0215A798
	cmp r0, #1
	beq _0215A7A0
	pop {r4, pc}
_0215A798:
	mov r0, #2
	bl StageClear__StartFadeOut
	pop {r4, pc}
_0215A7A0:
	mov r0, #1
	bl StageClear__StartFadeOut
_0215A7A6:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits a frame and then slides the texts of the mission in
NONMATCH_FUNC void StageClearMissionClearText__Main1(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClearMission *mission = &TaskGetWork(StageClear__Singleton, StageClear)->mission;

    if (mission->timer != 0)
    {
        mission->mover[0] = StageClearMover__Create(&mission->aniText[0].pos.x, MOVER_TYPE_S16, -168, 88, 32, 0x80, 1, StageClearHeader__MoverCallback, &mission->mover[0]);
        mission->mover[1] = StageClearMover__Create(&mission->aniText[1].pos.x, MOVER_TYPE_S16, -168, 88, 56, 0x80, 1, StageClearHeader__MoverCallback, &mission->mover[1]);
        SetCurrentTaskMainEvent(StageClearMissionClearText__Main_Wait);
    }

    mission->timer++;
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0x14
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215A7C4
	bl DestroyCurrentTask
	add sp, #0x14
	pop {r4, r5, pc}
_0215A7C4:
	bl GetTaskWork_
	ldr r4, =0x00002BE4
	mov r5, r0
	ldr r0, [r5, r4]
	cmp r0, #0
	beq _0215A830
	mov r0, #0x20
	str r0, [sp]
	mov r0, #0x80
	str r0, [sp, #4]
	mov r0, #1
	str r0, [sp, #8]
	ldr r0, =StageClearHeader__MoverCallback
	mov r1, #2
	str r0, [sp, #0xc]
	add r0, r5, r4
	add r0, #0xcc
	str r0, [sp, #0x10]
	add r0, r5, r4
	mov r2, r1
	add r0, #0xc
	sub r2, #0xaa
	mov r3, #0x58
	bl StageClearMover__Create
	add r1, r5, r4
	add r1, #0xcc
	str r0, [r1]
	mov r0, #0x38
	str r0, [sp]
	mov r0, #0x80
	str r0, [sp, #4]
	mov r0, #1
	str r0, [sp, #8]
	ldr r0, =StageClearHeader__MoverCallback
	mov r1, #2
	str r0, [sp, #0xc]
	add r0, r5, r4
	add r0, #0xd0
	str r0, [sp, #0x10]
	add r0, r5, r4
	mov r2, r1
	add r0, #0x70
	sub r2, #0xaa
	mov r3, #0x58
	bl StageClearMover__Create
	add r1, r5, r4
	add r1, #0xd0
	str r0, [r1]
	ldr r0, =StageClearMissionClearText__Main_Wait
	bl SetCurrentTaskMainEvent
_0215A830:
	ldr r0, [r5, r4]
	add r0, r0, #1
	str r0, [r5, r4]
	add sp, #0x14
	pop {r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the texts to be in place
NONMATCH_FUNC void StageClearMissionClearText__Main_Wait(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClear *work = TaskGetWork(StageClear__Singleton, StageClear);

    if (work->mission.mover[1] == NULL)
    {
        work->state = CLEAR_STATE_WAIT_END;
        DestroyCurrentTask();
    }
    else if (work->state == CLEAR_STATE_REWARD_SKIP)
    {
        StageClearMissionClearText__Skip(work);
        DestroyCurrentTask();
    }
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215A85C
	bl DestroyCurrentTask
	pop {r3, pc}
_0215A85C:
	bl GetTaskWork_
	ldr r1, =0x00002CB4
	ldr r1, [r0, r1]
	cmp r1, #0
	bne _0215A872
	mov r1, #7
	str r1, [r0, #4]
	bl DestroyCurrentTask
	pop {r3, pc}
_0215A872:
	ldr r1, [r0, #4]
	cmp r1, #6
	bne _0215A880
	bl StageClearMissionClearText__Skip
	bl DestroyCurrentTask
_0215A880:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the texts of the mission
NONMATCH_FUNC void StageClearMissionClearText__Main2(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClearMission *mission = &TaskGetWork(StageClear__Singleton, StageClear)->mission;

    AnimatorSprite__DrawFrame(&mission->aniText[0]);
    AnimatorSprite__DrawFrame(&mission->aniText[1]);
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215A89C
	bl DestroyCurrentTask
	pop {r4, pc}
_0215A89C:
	bl GetTaskWork_
	ldr r1, =0x00002BE4
	add r4, r0, r1
	add r0, r4, #4
	bl AnimatorSprite__DrawFrame
	add r4, #0x68
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Moves the number of a mover task
NONMATCH_FUNC void StageClearMover__Main(void)
{
#ifdef NON_MATCHING
    if (StageClear__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    StageClearMover *work = TaskGetWorkCurrent(StageClearMover);
    s32 t                 = work->progress;

    if (t >= FLOAT_TO_FX32(1.0))
    {
        DestroyCurrentTask();
        return;
    }

    s32 value;
    u32 power = work->power;
    if (power != 0)
    {
        s32 start = work->start;
        value     = work->end;
        do
        {
            value = start + MultiplyFX(value - start, t);
        } while (power-- != 0);
    }
    else
    {
        s32 start = work->start;
        value     = start + MultiplyFX(work->end - start, t);
    }

    if (work->type == MOVER_TYPE_S16)
        *(s16 *)work->target = value;
    else if (work->type == MOVER_TYPE_S32)
        *(s32 *)work->target = value;

    if (work->delay != 0)
        work->delay--;
    else
        work->progress += work->step;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #8
	ldr r0, =StageClear__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _0215A8D0
	bl DestroyCurrentTask
	add sp, #8
	pop {r4, r5, r6, pc}
_0215A8D0:
	bl GetCurrentTaskWork_
	mov r4, r0
	mov r0, #0xc
	ldrsh r0, [r4, r0]
	mov r1, #1
	lsl r1, r1, #0xc
	str r0, [sp]
	cmp r0, r1
	blt _0215A8EC
	bl DestroyCurrentTask
	add sp, #8
	pop {r4, r5, r6, pc}
_0215A8EC:
	ldrh r6, [r4, #0x10]
	cmp r6, #0
	beq _0215A928
	mov r1, #6
	mov r0, #8
	ldrsh r5, [r4, r1]
	ldr r1, [sp]
	ldrsh r0, [r4, r0]
	asr r1, r1, #0x1f
	str r1, [sp, #4]
_0215A900:
	sub r0, r0, r5
	ldr r2, [sp]
	ldr r3, [sp, #4]
	asr r1, r0, #0x1f
	bl _ull_mul
	mov r2, #2
	lsl r2, r2, #0xa
	add r2, r0, r2
	ldr r0, =0x00000000
	adc r1, r0
	lsl r0, r1, #0x14
	lsr r1, r2, #0xc
	orr r1, r0
	add r0, r5, r1
	mov r1, r6
	sub r6, r6, #1
	cmp r1, #0
	bne _0215A900
	b _0215A94E
_0215A928:
	mov r0, #6
	ldrsh r5, [r4, r0]
	mov r0, #8
	ldrsh r0, [r4, r0]
	ldr r2, [sp]
	sub r0, r0, r5
	asr r1, r0, #0x1f
	asr r3, r2, #0x1f
	bl _ull_mul
	mov r2, #2
	mov r3, #0
	lsl r2, r2, #0xa
	add r2, r0, r2
	adc r1, r3
	lsl r0, r1, #0x14
	lsr r1, r2, #0xc
	orr r1, r0
	add r0, r5, r1
_0215A94E:
	mov r1, #4
	ldrsh r1, [r4, r1]
	cmp r1, #2
	bne _0215A95C
	ldr r1, [r4, #0]
	strh r0, [r1]
	b _0215A964
_0215A95C:
	cmp r1, #4
	bne _0215A964
	ldr r1, [r4, #0]
	str r0, [r1]
_0215A964:
	ldrh r0, [r4, #0xa]
	cmp r0, #0
	beq _0215A972
	sub r0, r0, #1
	add sp, #8
	strh r0, [r4, #0xa]
	pop {r4, r5, r6, pc}
_0215A972:
	mov r0, #0xc
	ldrsh r1, [r4, r0]
	mov r0, #0xe
	ldrsh r0, [r4, r0]
	add r0, r1, r0
	strh r0, [r4, #0xc]
	add sp, #8
	pop {r4, r5, r6, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>
