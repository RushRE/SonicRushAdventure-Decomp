#ifndef RUSH_BOSS6_H
#define RUSH_BOSS6_H

#include <stage/gameObject.h>
#include <game/graphics/paletteAnimation.h>
#include <game/stage/bossHelpers.h>
#include <stage/boss/bossFX.h>
#include <nnsys/fnd.h>
#include <stage/core/ringManager.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSS6_PLATFORM_COUNT 2
#define BOSS6_CHUNK_COUNT    7 // pieces of the scrolling background
#define BOSS6_CHUNK_TYPES    3 // models the pieces take turns with
#define BOSS6_SKY_PALETTES   4
#define BOSS6_SPAWN_SCRIPT_SLOTS 8
#define BOSS6_CENTER_X      0x83FE0 // the middle of the arena
#define BOSS6_CENTER_Z      0x1E000
#define BOSS6_BODY_PALETTES  12

// --------------------
// TYPES
// --------------------

typedef struct Boss6Stage_ Boss6Stage;
typedef struct Boss6_ Boss6;
typedef struct Boss6Platform_ Boss6Platform;
typedef struct Boss6EnemyA_ Boss6EnemyA;
typedef struct Boss6EnemyB_ Boss6EnemyB;
typedef struct Boss6Missile_ Boss6Missile;
typedef struct Boss6Ring_ Boss6Ring;

typedef void (*Boss6StageState)(Boss6Stage *work);
typedef void (*Boss6State)(Boss6 *work);
typedef void (*Boss6PlatformState)(Boss6Platform *work);
typedef void (*Boss6EnemyAState)(Boss6EnemyA *work);
typedef void (*Boss6EnemyBState)(Boss6EnemyB *work);
typedef void (*Boss6MissileState)(Boss6Missile *work);

// --------------------
// ENUMS
// --------------------

enum Boss6Phase_
{
    BOSS6_PHASE_1,
    BOSS6_PHASE_2,
    BOSS6_PHASE_3,

    BOSS6_PHASE_COUNT,
};
typedef u16 Boss6Phase;

enum Boss6Action_
{
    BOSS6_ACTION_WAIT,
    BOSS6_ACTION_IDLE,
    BOSS6_ACTION_SPAWN_ENEMIES_A,
    BOSS6_ACTION_SPAWN_ENEMIES_B,
    BOSS6_ACTION_DIVE,
    BOSS6_ACTION_SHOOT,
    BOSS6_ACTION_HIT,
    BOSS6_ACTION_DIE,
};
typedef u32 Boss6Action;

enum Boss6PlatformAction_
{
    BOSS6PLATFORM_ACTION_CENTER,
    BOSS6PLATFORM_ACTION_ASCEND, // moves up with the stage
    BOSS6PLATFORM_ACTION_DESCEND,
    BOSS6PLATFORM_ACTION_FOLLOW, // follows the player
    BOSS6PLATFORM_ACTION_ATTACK,
};
typedef u32 Boss6PlatformAction;

// --------------------
// STRUCTS
// --------------------

typedef struct Boss6Assets_
{
    void *jointAnim;
    void *materialAnim;
    void *textureAnim;
} Boss6Assets;

// a point that wobbles around its origin, each axis with a sine of its own
typedef struct Boss6Wobble_
{
    VecFx32 position;
    VecFx32 prevPosition;
    VecFx32 velocity;
    VecFx32 amplitude; // negated: a positive one mirrors the sine
    u16 speed[3];      // largest acceleration of the angle
    u16 angleSpeed[3];
    u16 acceleration[3];
    fx32 scale;
    u16 angle[3];
} Boss6Wobble;

typedef struct Boss6Chunk_
{
    NNSFndLink link;
    s32 type;
    MtxFx33 rotation;
    VecFx32 position;
} Boss6Chunk;

typedef struct Boss6ChunkList_
{
    VecFx32 origin;
    VecFx32 velocity; // y is kept at zero, z is the scroll speed
    NNSFndList list;
    Boss6Chunk chunks[BOSS6_CHUNK_COUNT];
    OBS_ACTION3D_NN_WORK aniChunk[BOSS6_CHUNK_TYPES];
    PaletteAnimator aniPalette[BOSS6_CHUNK_TYPES];
} Boss6ChunkList;

// throws rings along a recorded script
typedef struct Boss6RingSpawner_
{
    Unknown2038AEC script;
    StageTask *ring;
    BOOL pending;
} Boss6RingSpawner;

// one of the lists the attack pattern chooses from
typedef struct Boss6AttackPattern_
{
    const s32 *list; // what each enemy of the sweep is
    u32 count;
} Boss6AttackPattern;

// remembers where the boss is in a sequence of attacks
typedef struct Boss6AttackSelector_
{
    const s32 *sequence;
    u16 index;
    u16 phase;
} Boss6AttackSelector;

// turns on itself while it releases enemies along recorded scripts
typedef struct Boss6SpawnA_
{
    const void *scripts[BOSS6_SPAWN_SCRIPT_SLOTS];
    u16 index;
    Unknown2038AEC spawner;
    StageTask *lastEnemy;
    BOOL pending; // an enemy waits for room behind the last one
    u16 angle;
    u16 targetAngle;
    u16 angleSpeed;
} Boss6SpawnA;

// sweeps from one side to the other, leaving enemies behind
typedef struct Boss6SpawnB_
{
    const Boss6AttackPattern *pattern;
    u16 index;
    u16 angle;
    u16 targetAngle;
    u16 angleSpeed;
} Boss6SpawnB;

// knocked back, then drifts from side to side until hit again
typedef struct Boss6Hit_
{
    fx32 shakeRadius;
    u16 shakeAngle;
    u16 shakeTimer;
    VecFx32 shake;
    BOOL moveRight;
    u16 swayAngle;
    VecFx32 sway;
    u16 timer;
} Boss6Hit;

// how the platform goes after the player and drops on them
typedef struct Boss6PlatformMoveConfig_
{
    u16 minFollowFrames;
    u16 maxFollowFrames;
    u16 lockFrames; // being over the player this long drops it early
    u16 windUpFrames;
    fx32 dropSpeed;
} Boss6PlatformMoveConfig;

// how the platform charges across the arena
typedef struct Boss6PlatformAttackConfig_
{
    u16 spinUpFrames;
    u16 unused;
    fx32 speed;
} Boss6PlatformAttackConfig;

// the hops of one of the small enemies across the arena
typedef struct Boss6EnemyHop_
{
    VecFx32 start;
    VecFx32 target;
    s16 progress;
    u16 waitTimer;
} Boss6EnemyHop;

struct Boss6Stage_
{
    GameObjectTask gameWork;
    Boss6Assets assets;
    Boss6 *boss;
    Boss6Platform *platforms[BOSS6_PLATFORM_COUNT];
    Boss6StageState stageState;
    s16 health;
    u16 hitCount; // hits taken since the player was last past the reset height
    BOOL started;
    BOOL isActive;
    fx32 groundHeight;
    Boss6ChunkList chunkList;
    BOOL stopScroll;
    BOOL playerOnPlatform;
    BOOL playerStoodPlatform;
    u32 platformCooldownTimer; // frames until the platforms move again (the code uses its low half)
    Boss6RingSpawner ringSpawner;
    OBS_ACTION3D_NN_WORK aniSky[2]; //? drawn as the player's shadow: a flat one and one above it
    StageTaskOutFunc originalPlayerDraw;
    BossLight light;
    PaletteAnimator aniSkyPalette[BOSS6_SKY_PALETTES];
    PaletteAnimator aniLinePalette[1];
};

struct Boss6_
{
    GameObjectTask gameWork;
    Boss6Assets assets;
    Boss6Stage *stage;

    // what the current action keeps between frames; each action clears its own member when it starts
    union
    {
        struct
        {
            u16 delay; // frames left before the next attack
            u16 unused;
        } idle;

        Boss6SpawnA spawnA;

        Boss6SpawnB spawnB;

        // rises, leaves the screen and tackles through the platforms
        struct
        {
            u16 pitch;
            u16 yaw;
            u16 roll;
            s16 rollSpeed;
            u16 timer;
            s16 progress; // 0 to FLOAT_TO_FX32(1.0) along the current move
            VecFx32 start;
            VecFx32 target;
            BossFX3D *effect;
        } dive;

        struct
        {
            u16 timer;
            VecFx32 aimSpeed; // how fast the direction it faces is turning
            VecFx32 target;
            VecFx32 start;
            VecFx32 direction; // of the recoil
            fx32 speed;
        } shoot;

        Boss6Hit hit;

        struct
        {
            u16 brightTimer;
            u16 lightTimer;
            u16 unused;
            u16 whiteTimer;
            u16 timer;
        } die;
    } action;

    Boss6State bossState;
    Boss6Action actionState;
    Boss6Wobble wobble;
    Boss6AttackSelector attackSelector;
    u16 paletteTimer;
    BOOL hasDrawn; // the first frame is drawn on both screens
    u16 attackCount;
    BOOL mirrorAttack;
    u16 platformTimer;
    BOOL platformToggle; // flips each time the platforms are told to attack; not read elsewhere //?
    FXMatrix43 mtxBodyWeak;
    FXMatrix43 mtxBodyMuzzle;
    PaletteAnimator aniPalette[BOSS6_BODY_PALETTES];
    OBS_ACTION3D_NN_WORK aniBody;
    OBS_ACTION3D_NN_WORK aniShadow[2]; //?
    NNSSndHandle *sndHandle;
};

struct Boss6Platform_
{
    GameObjectTask gameWork;
    Boss6Assets assets;
    Boss6Stage *stage;

    // what the current action keeps between frames
    union
    {
        struct
        {
            const Boss6PlatformMoveConfig *config;
            u16 timer;       // frames spent following the player
            u16 followTimer; // frames in a row right over the player
            u16 windUpTimer;
            u16 shakeTimer;  // frames it rests after landing
            u16 waitTimer;   // frames followed past the longest time without getting over the player
            u16 roll;        // half a turn puts it upside down, above the player
            u16 yaw;
            u16 yawSpeed;
        } follow;

        struct
        {
            const Boss6PlatformAttackConfig *config;
            BOOL fromRight;
            BOOL low;
            VecFx32 target; // where the charge starts
            s16 roll;
            s16 targetRoll;
            u16 yaw;
            u16 yawSpeed;
        } attack;
    } action;

    Boss6PlatformState platformState;
    Boss6PlatformAction actionState;
    s32 type; // 0 is the one on the left
    Boss6Wobble wobble;
    OBS_RECT_WORK collider;
    VecFx32 basePosition;
    u16 angle;
    BOOL reachedTarget;
    BOOL wantsIdle;
    BOOL isGlowing;
    OBS_ACTION3D_NN_WORK aniPlatform;
    OBS_ACTION3D_NN_WORK aniGlow;
    OBS_ACTION3D_NN_WORK aniShadow[2]; //?
    NNSSndHandle *sndHandle;
};

struct Boss6EnemyA_
{
    GameObjectTask gameWork;
    Boss6Assets assets;
    Boss6Stage *stage;
    Boss6EnemyAState state;
    s32 type;
    u32 actionState;
    OBS_ACTION3D_NN_WORK aniEnemy;
};

struct Boss6EnemyB_
{
    GameObjectTask gameWork;
    Boss6Assets assets;
    Boss6Stage *stage;

    // what the current way of attacking keeps between frames
    union
    {
        struct
        {
            fx32 startX;
            u16 angle;
            u16 angleSpeed;
            fx32 radius;
            fx32 speedZ;
        } wave;

        struct
        {
            fx32 accel;
            fx32 stopSpeed;
            fx32 maxSpeed;
            fx32 arriveDistance;
            fx32 speedZ;
        } homing;

        Boss6EnemyHop hop;
    } action;

    Boss6EnemyBState state;
    s32 type; // which of the five attacks it makes
    u32 actionState;
    Boss6Wobble wobble;
    VecFx32 target; // where it flies to as it comes in

    OBS_ACTION3D_NN_WORK aniEnemy;
    OBS_ACTION3D_NN_WORK aniShadow[2]; //?
};

struct Boss6Missile_
{
    GameObjectTask gameWork;
    Boss6Assets assets;
    Boss6Stage *stage;

    Boss6MissileState state;
    u32 actionState;
    fx32 speed;
    VecFx32 direction;
    VecFx32 facing;
    u16 turnSpeed;
    u16 delay;
    u16 spin;
    BOOL onTarget;     // it has turned to the player once, and flies straight from there
    u16 homingTimer;
    u16 homingFrames; // how long it may fly straight before it gives up the lock

    OBS_ACTION3D_NN_WORK aniMissile;
};

struct Boss6Ring_
{
    GameObjectTask gameWork;
    Boss6Stage *stage;
    BOOL collected;
    AnimatorSprite3D *ringAnimator; // the ring manager's
    AnimatorSprite3D aniRing;
};

// --------------------
// FUNCTIONS
// --------------------

Boss6Stage *Boss6Stage__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
Boss6 *Boss6__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);

void Boss6Platform__Action_Center(Boss6Platform *work);
void Boss6Platform__Action_Ascend(Boss6Platform *work);
void Boss6Platform__Action_Descend(Boss6Platform *work);
void Boss6Platform__Action_Follow(Boss6Platform *work, const Boss6PlatformMoveConfig *config);
void Boss6Platform__Action_Attack(Boss6Platform *work, BOOL fromRight, BOOL low, const Boss6PlatformAttackConfig *config);
Boss6Platform *Boss6Platform__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
Boss6EnemyA *Boss6EnemyA__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
Boss6EnemyB *Boss6EnemyB__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
Boss6Missile *Boss6Missile__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
Boss6Ring *Boss6Ring__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);

#endif // RUSH_BOSS6_H
