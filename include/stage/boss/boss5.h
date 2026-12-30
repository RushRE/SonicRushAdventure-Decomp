#ifndef RUSH_BOSS5_H
#define RUSH_BOSS5_H

#include <stage/gameObject.h>
#include <stage/player/player.h>
#include <game/graphics/paletteAnimation.h>
#include <game/object/objAction.h>
#include <game/stage/bossHelpers.h>
#include <game/audio/audioSystem.h>

// --------------------
// CONSTANTS
// --------------------

// --------------------
// TYPES
// --------------------

typedef struct Boss5Stage_ Boss5Stage;
typedef struct Boss5_ Boss5;
typedef struct Boss5Tsunami_ Boss5Tsunami;
typedef struct Boss5Sea_ Boss5Sea;

// --------------------
// ENUMS
// --------------------

// --------------------
// ENUMS
// --------------------

// what the whale is doing
enum Boss5Action_
{
    BOSS5_ACTION_INIT,
    BOSS5_ACTION_CIRCLE,
    BOSS5_ACTION_BITE,
    BOSS5_ACTION_DEVOUR,
    BOSS5_ACTION_OPEN_MOUTH,
    BOSS5_ACTION_HURT,
    BOSS5_ACTION_STUNNED,
    BOSS5_ACTION_SWALLOW,
    BOSS5_ACTION_ENTER,
    BOSS5_ACTION_INSIDE,
    BOSS5_ACTION_EJECT,
    BOSS5_ACTION_LANDED,
    BOSS5_ACTION_DIE,
};

// the animations of the whale's model
enum Boss5Anim_
{
    BOSS5_ANIM_SWIM = 0, // circles in the sea
    BOSS5_ANIM_SWIM_TURN = 1, // //? asked for, never set by this code
    BOSS5_ANIM_SURFACE = 2, // comes up in the middle
    BOSS5_ANIM_DIVE = 3, // jumps off to bite
    BOSS5_ANIM_UNDER_FLOOR = 4, // swims under the floor
    BOSS5_ANIM_RUSH_START = 5,
    BOSS5_ANIM_RUSH = 6, // rushes at the floor's end
    BOSS5_ANIM_CHOMP = 7, // bites the floor
    BOSS5_ANIM_SUBMERGE = 8, // slips back under
    BOSS5_ANIM_RETURN = 9, // comes back where it dived
    BOSS5_ANIM_REST = 10, // head on the floor
    BOSS5_ANIM_REAR_UP = 11, // hit on the head
    BOSS5_ANIM_MOUTH_OPEN = 12,
    BOSS5_ANIM_MOUTH_CLOSE = 13, // also the spout
    BOSS5_ANIM_DEVOUR_START = 14,
    BOSS5_ANIM_DEVOUR = 15, // takes the last of the floor
    BOSS5_ANIM_HEAVE = 16, // the last ten seconds inside
    BOSS5_ANIM_TIME_UP = 17,
    BOSS5_ANIM_HURT = 19, // a weak spot broke
    BOSS5_ANIM_HURT_SPOUT = 20, // spouts the player out, hurt
    BOSS5_ANIM_STUN_FALL = 21,
    BOSS5_ANIM_STUNNED = 22,
    BOSS5_ANIM_GET_UP = 23,
};

// --------------------
// STRUCTS
// --------------------

typedef struct Boss5Assets_
{
    void *background; // the stage's far background
    void *sprTimer;   // file 26 of the stage's "exc" archive: the countdown's sprites
    void *bpaTimer;   // file 24: the palette animation of the countdown
    void *bpaStage;   // file 25: the palette animations of the background
} Boss5Assets;

struct Boss5Stage_
{
    GameObjectTask gameWork;

    Boss5Assets assets;
    Boss5 *boss;
    Boss5Sea *sea;
    void (*stageState)(Boss5Stage *work);
    u16 enemyCount; // fish alive
    s16 fishTimer;  // frames before more fish jump out
    BOOL cameraActive;
    BOOL titleCardDone;
    s16 health;
    fx32 waterHeight;
    BossLight lightConfig;       // for the sky and the background
    BossLight lightConfigObject; // for the objects inside the whale
    BOOL timerBlinking;
    BOOL timerBlinkOn;
    u16 timerBlinkFrame;
    u16 countdownStart; // frames the countdown had when the player went in
    u16 countdown;      // frames left before the whale spits the player out
    BOOL timerWarned;
    OBS_ACTION3D_NN_WORK aniSky;
    OBS_ACTION3D_NN_WORK aniInside[2]; // the two looks of the inside of the whale
    OBS_ACTION3D_NN_WORK *insideParts[3];
    VecFx32 insidePosition;
    OBS_ACTION3D_NN_WORK aniWhaleBack;
    PaletteAnimator aniPalette[8];
    BOOL timerLoaded;
    AnimatorSprite aniSeconds[2];
    AnimatorSprite aniSeparator;
    AnimatorSprite aniCentiseconds[2];
    PaletteAnimator aniTimerPalette;
    u32 destroyedLifeSupports; // one bit each
    u8 heightMasks[0x400];
};

struct Boss5_
{
    GameObjectTask gameWork;

    Boss5Assets assets;
    Boss5Stage *stage;
    // what the current state keeps; every action clears its own part
    union
    {
        u8 size[0x40A]; // the most a state clears
        u16 timer;      // frames a state has waited
        struct
        {
            s16 brightness; // the fade while swallowed, -16 to 0
            u16 timer;
        } swallow;
        struct
        {
            Boss5Tsunami *tsunami; // the wave that washes the player out
            s16 brightness;
            u16 timer;
        } eject;
        struct
        {
            GXRgb palette[256];     // the background's palette as it was
            GXRgb darkPalette[256]; // the same, darkened
            u16 brightenFrame;
            u16 darkenFrame;
            u16 field_404; //? nothing reads or writes it
            u16 fadeFrame;
            u16 frame; // frames since the explosions began
        } death;
    } state;
    void (*bossState)(Boss5 *work);
    StageTask *effect;
    u32 action;
    FXMatrix43 mtxMouth;  // the model's joint in the mouth
    FXMatrix43 mtxCenter; // the joint of the middle of the body
    VecFx32 surfacePosition;
    u16 paletteFlashTimer;
    PaletteAnimator aniPalette[13];
    OBS_ACTION3D_NN_WORK aniBody;
    u32 animID;
    NNSSndHandle *sndHandles[2];
    BOOL roaring;
    u16 roarTimer;
};

// an object of the stage drawn with a model
typedef struct Boss5Object_
{
    GameObjectTask gameWork;

    OBS_ACTION3D_NN_WORK ani;
} Boss5Object;

struct Boss5Sea_
{
    GameObjectTask gameWork;

    Boss5Assets assets;
    Boss5Stage *stage;
    u32 size; // how much of the floor the whale has bitten off, 0 to 5
    OBS_ACTION3D_NN_WORK aniFloor;
};

typedef struct Boss5Launcher_
{
    GameObjectTask gameWork;

    BOOL empty;
    u16 delay;
    u16 timer;
    u16 shots;
} Boss5Launcher;

typedef struct Boss5Battery_
{
    GameObjectTask gameWork;

    OBS_ACTION3D_NN_WORK ani;
    BOOL empty;
    u16 delay;
    u16 timer;
    u16 shots;
} Boss5Battery;

typedef struct Boss5IcicleSpawner_
{
    GameObjectTask gameWork;

    fx32 offsetY;
    u16 delay;
    u16 timer;
} Boss5IcicleSpawner;

typedef struct Boss5Icicle_
{
    GameObjectTask gameWork;

    OBS_ACTION3D_NN_WORK ani;
    u32 state;
    u32 field_4E4; //? what it holds isn't known
} Boss5Icicle;

typedef struct Boss5WaterArea_
{
    GameObjectTask gameWork;

    BOOL playerInside;
} Boss5WaterArea;

typedef struct Boss5Fish_
{
    GameObjectTask gameWork;

    OBS_ACTION3D_NN_WORK ani;
    u32 state;
} Boss5Fish;

typedef struct Boss5FreezeEffect_
{
    GameObjectTask gameWork;

    OBS_ACTION3D_NN_WORK ani;
    BOOL breaking;
} Boss5FreezeEffect;

struct Boss5Tsunami_
{
    StageTask objWork;

    fx32 offsetY;
    u32 timer;
    StageTask *waves[3];
};

// --------------------
// FUNCTIONS
// --------------------

Boss5Stage *Boss5Stage__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
Boss5 *Boss5__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);

GameObjectTask *Boss5MapChunk__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss5HangingIcicle__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss5FreezeArea__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss5IcicleSpawner__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss5MissileLauncher__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss5Core__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss5WaterArea__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss5EnemyFish__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss5LifeSupport__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss5Shutter__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss5Battery__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss5Sea__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss5Missile__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *CreateBoss5Icicle(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss5PlayerFreezeEffect__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
GameObjectTask *Boss5SeaFish__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);


#endif // RUSH_BOSS5_H