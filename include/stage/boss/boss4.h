#ifndef RUSH_BOSS4_H
#define RUSH_BOSS4_H

#include <stage/gameObject.h>
#include <stage/player/player.h>
#include <game/input/padInput.h>
#include <game/graphics/paletteAnimation.h>
#include <game/object/objAction.h>
#include <game/stage/bossHelpers.h>

// --------------------
// CONSTANTS
// --------------------

// --------------------
// TYPES
// --------------------

typedef struct Boss4Stage_ Boss4Stage;
typedef struct Boss4_ Boss4;
typedef struct Boss4Core_ Boss4Core;
typedef struct Boss4Ship_ Boss4Ship;
typedef struct Boss4Pulley_ Boss4Pulley;
typedef struct Boss4FireColumn_ Boss4FireColumn;
typedef struct Boss4FireBall_ Boss4FireBall;

// --------------------
// ENUMS
// --------------------

// --------------------
// STRUCTS
// --------------------

// what each of the objects of the fight loads from the stage's archive
typedef struct Boss4Assets_
{
    void *background;      // the stage's far background
    void *archiveFiles[5]; // files 10, 11, 7, 8 and 9 of the stage's "exc" archive
} Boss4Assets;

struct Boss4Stage_
{
    GameObjectTask gameWork;

    Boss4Assets assets;
    Boss4 *boss;
    Boss4Core *core;
    Boss4Ship *ship;
    Boss4Pulley *pulleys[2];
    void (*stageState)(Boss4Stage *work);
    s16 health;
    fx32 groundHeight;
    BossLight lightConfig;
    s16 fireBallCount;   // live fire balls: the first one sets up the model's textures
    s16 fireColumnCount; // live fire columns: the same for theirs
    OBS_ACTION3D_NN_WORK aniStage;
};

// what the pirate is doing
enum Boss4Action_
{
    BOSS4_ACTION_APPEAR,
    BOSS4_ACTION_IDLE,
    BOSS4_ACTION_TURN,
    BOSS4_ACTION_WALK,
    BOSS4_ACTION_AIR,
    BOSS4_ACTION_SLASH,
    BOSS4_ACTION_KICK,
    BOSS4_ACTION_FINISHER,
    BOSS4_ACTION_FIREBALLS,
    BOSS4_ACTION_FIRECOLUMN,
    BOSS4_ACTION_BREAKAPART,
    BOSS4_ACTION_REASSEMBLE,
    BOSS4_ACTION_PIECES,
    BOSS4_ACTION_LEAP,
    BOSS4_ACTION_DAZE,
    BOSS4_ACTION_RECOVER,
    BOSS4_ACTION_TAUNT,
    BOSS4_ACTION_DEFEATED,
};

// what its "player" is after; the attacks it picks are five of these
enum Boss4AIState_
{
    BOSS4_AI_START,
    BOSS4_AI_DECIDE,
    BOSS4_AI_TURN,
    BOSS4_AI_CHANGEDECK,
    BOSS4_AI_APPROACH,
    BOSS4_AI_SLASHCOMBO,
    BOSS4_AI_FIREBALLS,
    BOSS4_AI_FIRECOLUMN,
    BOSS4_AI_LEAP,
    BOSS4_AI_BREAKAPART,
    BOSS4_AI_REASSEMBLE,
    BOSS4_AI_TAUNT,
    BOSS4_AI_WAIT,
};

// the animations of the pirate's model
enum Boss4Anim_
{
    BOSS4_ANIM_IDLE,
    BOSS4_ANIM_TAUNT_1,
    BOSS4_ANIM_TAUNT_2,
    BOSS4_ANIM_TAUNT_3,
    BOSS4_ANIM_WALK_START,
    BOSS4_ANIM_WALK,
    BOSS4_ANIM_WALK_6,
    BOSS4_ANIM_TURN,
    BOSS4_ANIM_BREAKAPART,
    BOSS4_ANIM_PIECES,
    BOSS4_ANIM_REASSEMBLE,
    BOSS4_ANIM_PIECES_SIDEWAYS,
    BOSS4_ANIM_PIECES_UPWARDS,
    BOSS4_ANIM_JUMP_CROUCH,
    BOSS4_ANIM_JUMP_RISE,
    BOSS4_ANIM_JUMP_APEX,
    BOSS4_ANIM_JUMP_FALL,
    BOSS4_ANIM_JUMP_LAND,
    BOSS4_ANIM_SLASH_START,
    BOSS4_ANIM_SLASH,
    BOSS4_ANIM_SLASH_END,
    BOSS4_ANIM_KICK_START,
    BOSS4_ANIM_KICK,
    BOSS4_ANIM_KICK_END,
    BOSS4_ANIM_FINISHER_START,
    BOSS4_ANIM_FINISHER,
    BOSS4_ANIM_FINISHER_END,
    BOSS4_ANIM_FIREBALLS_START,
    BOSS4_ANIM_FIREBALLS_THROW,
    BOSS4_ANIM_FIREBALLS_END,
    BOSS4_ANIM_COLUMN_START,
    BOSS4_ANIM_COLUMN_AIM,
    BOSS4_ANIM_COLUMN_END,
    BOSS4_ANIM_LEAP_CROUCH,
    BOSS4_ANIM_LEAP_RISE,
    BOSS4_ANIM_LEAP_DIVE,
    BOSS4_ANIM_LEAP_FALL,
    BOSS4_ANIM_LEAP_LAND,
    BOSS4_ANIM_DAZE_START,
    BOSS4_ANIM_DAZE,
    BOSS4_ANIM_RECOVER,
};

// what the boss knows of the player when it picks what to press
typedef struct Boss4AI_
{
    s32 bossArea;         // Boss4Stage__GetArenaQuarter of the boss
    s32 playerArea;       // and of the player
    BOOL playerJustHurt;
    BOOL playerWasHurt;
    s32 playerDistance;   // across the deck
    s32 idleTimer;
    s32 approachDistance;
    s32 nearTimer;        // until an attack against a near player
    s32 farTimer;         // and against a far one

    // what the current AI state keeps
    struct
    {
        s32 value;
        s32 param;
        VecFx32 target;
        BOOL aimed;
    } data;
} Boss4AI;

// the same, as the two plain attacks keep it
typedef struct Boss4AIAttack_
{
    BOOL started;
    u16 count;
    u16 frame;
} Boss4AIAttack;

struct Boss4_
{
    GameObjectTask gameWork;

    Boss4Assets assets;
    Boss4Stage *stage;
    PadInputState input; // the boss "presses" buttons that its states read
    s16 hitsToStagger; // hits the boss still takes before it is knocked back
    FXMatrix43 mtxCore; // where the core sits, read back from the model
    PaletteAnimator aniPalette[16];
    u16 paletteFlashTimer;
    u16 field_606;
    OBS_ACTION3D_NN_WORK aniBody;
    u32 animID;
    NNSSndHandle *sndHandles[2];
    u16 attackTimer;
    u16 field_792;
    Boss4AI ai;
    u16 (*inputState)(Boss4 *work); // the buttons the boss presses this frame
    u32 aiState;
    u32 lastAttack;
    u16 crossTimer; // frames before it goes after a player in another quarter
    u16 turnTimer;  // before it turns round
    BOOL sankDone;
    void (*bossState)(Boss4 *work);
    u32 action;
};

struct Boss4Core_
{
    GameObjectTask gameWork;

    Boss4Assets assets;
    Boss4Stage *stage;
    union
    {
        // while the core is loose and is being chased
        struct
        {
            s32 side;       // the place it heads to, 0 to 4
            s32 chaseTimer; // frames left before it goes back to the ship
            s32 solidTimer; // frames left before it can be hit again
            u16 frame;
        } chase;

        // during the boss's death: the background's palette, to be darkened
        GXRgb palette[256];
    } data;
    GXRgb fadedPalette[256];
    u16 fadeCoefTimer;
    u16 fadeLightTimer;
    u16 field_784;
    u16 fadeScreenTimer;
    u16 deathTimer;
    u16 field_78A;
    void (*coreState)(Boss4Core *work);
    u32 action;
    u16 hitCount;
    u16 moveAngle;
    fx32 moveSpeed;
    u16 homingTimer;
    u16 field_79E;
    NNSSndHandle *sndHandle;
    PaletteAnimator aniPalette[1];
    u16 paletteFlashTimer;
    u16 field_7C6;
    OBS_ACTION3D_NN_WORK aniCore;
};

struct Boss4Ship_
{
    GameObjectTask gameWork;

    Boss4Assets assets;
    Boss4Stage *stage;
    StageTaskCollisionWork collisionWork[2]; // what the player can stand on
    FXMatrix43 mtxMast;
    void (*shipState)(Boss4Ship *work);
    u16 tiltAmplitude; // the ship rocks: how far,
    u16 tiltPhase;     // where in the rock it is
    u16 tiltSpeed;     // and how fast
    u16 field_482;
    OBS_ACTION3D_NN_WORK aniShip;
};

struct Boss4Pulley_
{
    GameObjectTask gameWork;

    Boss4Assets assets;
    Boss4Stage *stage;
    s32 side; // which of the two pulleys: 0 hangs on the left of the ship, else on the right
    FXMatrix43 mtxCenter;
    void (*pulleyState)(Boss4Pulley *work);
    Player *rider; // the player swinging on it
    u32 swingAngle; // 0x10000 is a full turn
    OBS_ACTION3D_NN_WORK aniPulley;
};

struct Boss4FireColumn_
{
    GameObjectTask gameWork;

    u32 field_364;
    u32 columnState;
    OBS_ACTION3D_NN_WORK aniColumn;
};

struct Boss4FireBall_
{
    GameObjectTask gameWork;

    u32 field_364;
    BOOL exploding;
    u16 frameParity; // the collision with the ground is checked every other frame
    OBS_ACTION3D_NN_WORK aniBall;
};

// --------------------
// FUNCTIONS
// --------------------

Boss4Stage *Boss4Stage__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
Boss4 *Boss4__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);

GameObjectTask *Boss4Core__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss4Ship__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss4Pulley__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss4FireColumn__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss4FireBall__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);


#endif // RUSH_BOSS4_H