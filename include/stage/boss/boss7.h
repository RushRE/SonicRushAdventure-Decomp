#ifndef RUSH_BOSS7_H
#define RUSH_BOSS7_H

#include <stage/gameObject.h>
#include <game/graphics/sprite.h>
#include <game/input/padInput.h>
#include <game/stage/bossHelpers.h>

// --------------------
// CONSTANTS
// --------------------

// --------------------
// TYPES
// --------------------

typedef struct Boss7Stage_ Boss7Stage;
typedef struct Boss7_ Boss7;
typedef struct Boss7Saw_ Boss7Saw;
typedef struct Boss7Whisker_ Boss7Whisker;
typedef struct Boss7Johnny_ Boss7Johnny;
typedef struct Boss7Rocket_ Boss7Rocket;
typedef struct Boss7Flames_ Boss7Flames;

typedef void (*Boss7WhiskerState)(Boss7Whisker *work);
typedef void (*Boss7JohnnyState)(Boss7Johnny *work);

typedef void (*Boss7SawState)(Boss7Saw *work);
typedef void (*Boss7StageState)(Boss7Stage *work);
typedef void (*Boss7RocketState)(Boss7Rocket *work);
typedef void (*Boss7FlamesState)(Boss7Flames *work);

// --------------------
// ENUMS
// --------------------

// bits of bossFlags in Boss7Whisker and Boss7Johnny
enum Boss7Flags_
{
    BOSS7_FLAG_FALLING     = 1 << 0, // walked or jumped off the ground
    BOSS7_FLAG_TURN_LEFT   = 1 << 1, // wants to face left once the turn ends
    BOSS7_FLAG_GUARDING    = 1 << 2, // hits bounce off
    BOSS7_FLAG_ATTACKING   = 1 << 3, // a player touching it does not push it back
    BOSS7_FLAG_AI_STOPPED  = 1 << 4, // the computer chooses nothing
    BOSS7_FLAG_AI_RESTART  = 1 << 5, // the computer starts over
    BOSS7_FLAG_TEAM_CALLED = 1 << 6, // Whisker asked Johnny to team up
    BOSS7_FLAG_TEAM_GIVEUP = 1 << 7, // the team attack is to end
    BOSS7_FLAG_LANDED      = 1 << 8, // Johnny hit the ground during the team attack
    BOSS7_FLAG_SHOW_EFFECT = 1 << 9, // Johnny's third model is drawn
};

// Captain Whisker's animations, as Boss7Whisker__SetAction takes them
enum Boss7WhiskerAction_
{
    BOSS7WHISKER_ACTION_STAND,
    BOSS7WHISKER_ACTION_TURN,
    BOSS7WHISKER_ACTION_RUN_START,
    BOSS7WHISKER_ACTION_RUN,
    BOSS7WHISKER_ACTION_RUN_STOP,
    BOSS7WHISKER_ACTION_JUMP_START,
    BOSS7WHISKER_ACTION_JUMP_RISE,
    BOSS7WHISKER_ACTION_JUMP_APEX,
    BOSS7WHISKER_ACTION_FALL,
    BOSS7WHISKER_ACTION_LAND,
    BOSS7WHISKER_ACTION_HIPATTACK_START,
    BOSS7WHISKER_ACTION_HIPATTACK_LEAP,
    BOSS7WHISKER_ACTION_HIPATTACK_TURNOVER,
    BOSS7WHISKER_ACTION_HIPATTACK_SPIN,
    BOSS7WHISKER_ACTION_HIPATTACK_DROP_START,
    BOSS7WHISKER_ACTION_HIPATTACK_DROP,
    BOSS7WHISKER_ACTION_HIPATTACK_IMPACT,
    BOSS7WHISKER_ACTION_HIPATTACK_SIT,
    BOSS7WHISKER_ACTION_HIPATTACK_STAND,
    BOSS7WHISKER_ACTION_FLAME_START,
    BOSS7WHISKER_ACTION_FLAME_AIM,
    BOSS7WHISKER_ACTION_FLAME_HOLD,
    BOSS7WHISKER_ACTION_FLAME_END,
    BOSS7WHISKER_ACTION_ROCKET_START,
    BOSS7WHISKER_ACTION_ROCKET_FIRE,
    BOSS7WHISKER_ACTION_ROCKET_WAIT,
    BOSS7WHISKER_ACTION_ROCKET_END,
    BOSS7WHISKER_ACTION_ROCKETS_START,
    BOSS7WHISKER_ACTION_ROCKETS_FIRE,
    BOSS7WHISKER_ACTION_ROCKETS_WAIT,
    BOSS7WHISKER_ACTION_ROCKETS_END,
    BOSS7WHISKER_ACTION_UNKNOWN31,
    BOSS7WHISKER_ACTION_UNKNOWN32,
    BOSS7WHISKER_ACTION_UNKNOWN33,
    BOSS7WHISKER_ACTION_HURT_START,
    BOSS7WHISKER_ACTION_HURT_RISE,
    BOSS7WHISKER_ACTION_HURT_LAND,
    BOSS7WHISKER_ACTION_TEAM_WAIT,
    BOSS7WHISKER_ACTION_TEAM_CATCH,
    BOSS7WHISKER_ACTION_TEAM_THROW,
    BOSS7WHISKER_ACTION_TEAM_GUARD,
};

// Johnny's animations, as Boss7Johnny__SetAction takes them
enum Boss7JohnnyAction_
{
    BOSS7JOHNNY_ACTION_STAND,
    BOSS7JOHNNY_ACTION_TURN,
    BOSS7JOHNNY_ACTION_RUN_START,
    BOSS7JOHNNY_ACTION_RUN,
    BOSS7JOHNNY_ACTION_RUN_STOP,
    BOSS7JOHNNY_ACTION_JUMP_START,
    BOSS7JOHNNY_ACTION_JUMP_RISE,
    BOSS7JOHNNY_ACTION_LAND,
    BOSS7JOHNNY_ACTION_DIVE_AIM,
    BOSS7JOHNNY_ACTION_DIVE,
    BOSS7JOHNNY_ACTION_HOVER,
    BOSS7JOHNNY_ACTION_DIVE_LAND,
    BOSS7JOHNNY_ACTION_DIVE_SIT,
    BOSS7JOHNNY_ACTION_DIVE_STAND,
    BOSS7JOHNNY_ACTION_UNKNOWN14,
    BOSS7JOHNNY_ACTION_UNKNOWN15,
    BOSS7JOHNNY_ACTION_UNKNOWN16,
    BOSS7JOHNNY_ACTION_HURT_START,
    BOSS7JOHNNY_ACTION_HURT_RISE,
    BOSS7JOHNNY_ACTION_HURT_LAND,
    BOSS7JOHNNY_ACTION_TEAM_AIM,
    BOSS7JOHNNY_ACTION_TEAM_FLY,
    BOSS7JOHNNY_ACTION_TEAM_CAUGHT,
    BOSS7JOHNNY_ACTION_TEAM_HELD,
    BOSS7JOHNNY_ACTION_THROWN,
    BOSS7JOHNNY_ACTION_TEAM_LAND,
    BOSS7JOHNNY_ACTION_TEAM_SIT,
    BOSS7JOHNNY_ACTION_TEAM_STAND,
};

// --------------------
// STRUCTS
// --------------------

// the files every object of the fight keeps at hand
typedef struct Boss7Assets_
{
    void *background;                 // the far background of the map
    NNSG3dResFileHeader *jointAnim;   // of the arena's archive
    NNSG3dResFileHeader *visAnim;
} Boss7Assets;

// the fight: runs the camera, the saws and the background, and holds every other object of it
struct Boss7Stage_
{
    GameObjectTask gameWork;
    Boss7Assets assets;
    Boss7Whisker *whisker;
    Boss7Johnny *johnny;
    Boss7Rocket *rockets[2];
    Boss7Flames *flames;
    Boss7Saw *saws[2];
    Boss7StageState state;
    VecFx32 cameraTarget;
    fx32 cameraDistance;
    u8 unknown3A0[8]; //? never read or written
    BossLight lights;
    u16 rivalTimer;    // frames with one of the two bosses low on health
    s16 playerBlinkTimer; // the player's, kept while the fight is stopped
    BOOL introActive;  // set at the start, cleared when the title card is over: the computer presses nothing meanwhile
    BOOL bgmChanged;
    BOOL stopped;      // set while the player is taken out of the fight
    BOOL cameraHeld;   // set while one of the bosses points the camera itself
    u32 sawCount;
    u32 sawPlace;      // which of the four places the next saw leaves from
    BOOL sawsActive;
    u32 fadeScreen;    // the screen (engine) the defeated pirate is on, the one that is dimmed
    AnimatorMDL aniStage;
    u8 unknown544[sizeof(AnimatorMDL)]; //? room for a second model, never touched
    AnimatorSprite3D aniFlame[10];      // the frames of the flames, shared by all of them
};

// what a defeated pirate keeps while the screen fades
typedef struct Boss7DeathFade_
{
    GXRgb palette[2][0x100]; // the background's palette as it was, and a second buffer the stage fades
    u16 blendTimer;
    u16 fadeTimer;
    u16 unknown404;
    u16 brightenTimer;
    u16 timer;
} Boss7DeathFade;

// Captain Whisker, run by the computer through the same presses a player would make
struct Boss7Whisker_
{
    GameObjectTask gameWork;
    Boss7Assets assets;
    Boss7Stage *stage;
    PadInputState input;          // the presses the body obeys
    Boss7WhiskerState aiState;    // chooses what to press
    Boss7WhiskerState state;      // what the body does
    u16 aiButtons;                // the buttons the computer holds this frame
    s16 health;
    u32 bossFlags;                // BOSS7_FLAG_*
    VecFx32 targetPos;
    u16 aiTimer;
    u16 aiJumpTimer;
    u16 aiGuardTimer;
    u16 aiShotTimer;
    u16 aiFlameTimer;
    u16 aiApproachTimer;
    u32 aiRange;
    u32 teamTimer; // how long it waits for Johnny before calling him
    OBS_RECT_WORK headColliders[3];
    OBS_RECT_WORK hipColliders[3];
    s16 shockwaveWidth;
    u16 turnAngle;
    u16 spinAngle;
    u16 hitCooldown;
    Boss7DeathFade deathFade;
    FXMatrix43 mtxHip;
    FXMatrix43 mtxHead;
    FXMatrix43 mtxElbow[2]; // left and right: the rockets leave from them
    AnimatorMDL aniBody;
};

// Johnny, run by the computer through the same presses a player would make
struct Boss7Johnny_
{
    GameObjectTask gameWork;
    Boss7Assets assets;
    Boss7Stage *stage;
    PadInputState input;       // the presses the body obeys
    Boss7JohnnyState aiState;  // chooses what to press
    Boss7JohnnyState state;    // what the body does
    u16 aiButtons;             // the buttons the computer holds this frame
    s16 health;
    u32 bossFlags;             // BOSS7_FLAG_*
    VecFx32 targetPos;
    u16 aiTimer;
    u16 aiJumpTimer;
    u16 aiDiveTimer;
    u16 aiRestTimer;
    u16 aiTeamCount;
    u16 aiAfterTeamTimer;
    u16 stateTimer;
    u32 aiRange;
    u16 aiApproachTimer;
    OBS_RECT_WORK headColliders[3];
    OBS_RECT_WORK hipColliders[3];
    fx32 pitch;
    u16 turnAngle;
    u16 hitCooldown;
    u16 landTimer;
    u16 sfxCooldown;
    Boss7DeathFade deathFade;
    FXMatrix43 mtxHip;
    FXMatrix43 mtxHead;
    AnimatorMDL aniBody;
    AnimatorMDL aniBoard; // what he rides
    AnimatorMDL aniEffect;
};

// a rocket one of the bosses fires: it flies at where the player was, then goes back
struct Boss7Rocket_
{
    GameObjectTask gameWork;
    Boss7Assets assets;
    Boss7Stage *stage;
    u32 type; // which of the two places of the launcher
    Boss7RocketState state;
    u16 unknown37C; //?
    u16 homingTimer;
    VecFx32 targetPos;
    u32 pitch;
    FXMatrix33 rotation;
    AnimatorMDL aniRocket;
    AnimatorMDL aniFire;
};

// one of the balls of fire of a stream of flames
typedef struct Boss7Flame_
{
    VecFx32 position;
    OBS_RECT_WORK collider;
    fx32 scale;
    u16 flags;
    u16 frameTimer;
    u16 frame;
} Boss7Flame;

// the stream of fire one of the bosses breathes
struct Boss7Flames_
{
    GameObjectTask gameWork;
    Boss7Assets assets;
    Boss7Stage *stage;
    u32 type; // 0 straight ahead, 1 along the ground
    Boss7FlamesState state;
    FXMatrix33 rotation;
    VecFx32 offset; // from the boss to the mouth of the stream
    u16 count;
    u16 timer;
    BOOL loaded; // set once the frames of the animation are there
    Boss7Flame flames[15];
    AnimatorSprite3D *sprites[10];
};

// a saw blade that rolls along the floor, bouncing off the walls
struct Boss7Saw_
{
    GameObjectTask gameWork;
    Boss7Stage *stage;
    Boss7SawState state;
    s32 type;          // 0 sets off to the left, 1 to the right
    BOOL stopRequest;  // set by the stage to make it shrink away
    BOOL finished;     // set once it has shrunk away
    u32 timer;
    u32 bounceCount;
    u16 spin;
    u16 spinSpeed;
    fx32 z;
    fx32 speed;
    fx32 startSpeed;
    fx32 scale;
    AnimatorMDL aniSaw;
};

// --------------------
// FUNCTIONS
// --------------------

Boss7Stage *Boss7Stage__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
Boss7 *Boss7__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);

Boss7Whisker *Boss7Whisker__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
Boss7Rocket *Boss7Rocket__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
Boss7Flames *Boss7Unknown__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
Boss7Johnny *Boss7Johnny__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);
Boss7Saw *Boss7Saw__Create(MapObject *mapObject, fx32 x, fx32 y, s32 type);

// Captain Whisker and Johnny (boss7Whisker, boss7Johnny, boss7Moves)
void Boss7Whisker__State_Active(Boss7Whisker *work);
void Boss7Whisker__Destructor(Task *task);
void Boss7Whisker__Draw(void);
void Boss7Whisker__Draw_2160B70(void);
void Boss7Whisker__Collide(void);
void Boss7Whisker__OnDefend_2160D58(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss7Whisker__OnHit_2160F60(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss7Whisker__Action_21611C4(Boss7Whisker *work);
void Boss7Whisker__Action_Hurt(Boss7Whisker *work);
void Boss7Whisker__Action_Die(Boss7Whisker *work);
void Boss7Johnny__Func_21650E4(Boss7Johnny *work);
void Boss7Johnny__Action_21660DC(Boss7Johnny *work);
void Boss7Whisker__State2_2166D68(Boss7Whisker *work);

void Boss7Johnny__State_Active(Boss7Johnny *work);
void Boss7Johnny__Destructor(Task *task);
void Boss7Johnny__Draw(void);
void Boss7Johnny__Draw_2164974(void);
void Boss7Johnny__Collide(void);
void Boss7Johnny__OnDefend_2164BAC(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss7Johnny__OnHit_2164D8C(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Boss7Johnny__Action_21650F4(Boss7Johnny *work);
void Boss7Johnny__Action_Hurt(Boss7Johnny *work);
void Boss7Johnny__Action_Die(Boss7Johnny *work);
void Boss7Johnny__State2_2167540(Boss7Johnny *work);

void Boss7Whisker__Action_2166E54(Boss7Whisker *work);
void Boss7Whisker__Action_2166F00(Boss7Whisker *work);
void Boss7Whisker__Action_2166FC4(Boss7Whisker *work);
void Boss7Whisker__Action_21670AC(Boss7Whisker *work);
void Boss7Whisker__Action_2167294(Boss7Whisker *work);
void Boss7Whisker__Func_2167324(Boss7Whisker *work);
void Boss7Whisker__Func_21673B4(Boss7Whisker *work);
void Boss7Whisker__Action_2167418(Boss7Whisker *work);
void Boss7Whisker__Action_216747C(Boss7Whisker *work);
void Boss7Johnny__Func_216762C(Boss7Johnny *work);
void Boss7Johnny__Action_21676D8(Boss7Johnny *work);
void Boss7Johnny__Action_216779C(Boss7Johnny *work);
void Boss7Johnny__Action_2167884(Boss7Johnny *work);
void Boss7Johnny__Action_2167A3C(Boss7Johnny *work);

// --------------------
// FUNCTIONS OF THE STAGE, THE ROCKETS AND THE FLAMES
// --------------------

// used by the other parts of the fight
void Boss7__ReadInputs(GameObjectTask *work);
BOOL Boss7__CheckRivalBattle(void);
void Boss7Stage__Func_215DEE0(Boss7Whisker *whisker);
void Boss7Stage__Func_215DFD8(Boss7Johnny *johnny);
void Boss7Stage__Func_215E0BC(Boss7Stage *work);
void Boss7Stage__Action_RepelPlayer(StageTask *work, Player *player);
void Boss7Stage__Func_215E16C(StageTask *work, Player *player);
BOOL Boss7Stage__CheckWhiskerOnGround(StageTask *work);
void Boss7Stage__WhiskerFunc_215E1B0(Boss7Whisker *work);
void Boss7Stage__JohnnyFunc_215E1EC(Boss7Johnny *work);
BOOL Boss7Stage__Func_215E228(Boss7Stage *work);
void Boss7Stage__WhiskerFunc_215E298(Boss7Whisker *work);
BOOL Boss7Stage__WhiskerFunc_215E40C(Boss7Whisker *work);
BOOL Boss7Stage__WhiskerFunc_215E430(Boss7Whisker *work);
BOOL Boss7Stage__WhiskerFunc_215E448(Boss7Whisker *work);
BOOL Boss7Stage__WhiskerFunc_215E460(Boss7Whisker *work);
BOOL Boss7Stage__WhiskerFunc_215E484(Boss7Whisker *work);
BOOL Boss7Stage__WhiskerFunc_215E4A8(Boss7Whisker *work);
BOOL Boss7Stage__WhiskerFunc_215E4CC(Boss7Whisker *work);
BOOL Boss7Stage__WhiskerFunc_215E4F0(Boss7Whisker *work);
BOOL Boss7Stage__WhiskerFunc_215E514(Boss7Whisker *work);
BOOL Boss7Stage__WhiskerFunc_215E538(Boss7Whisker *work);
void Boss7Stage__JohnnyFunc_215E55C(Boss7Johnny *work);
BOOL Boss7Stage__JohnnyFunc_215E6E0(Boss7Johnny *work);
BOOL Boss7Stage__JohnnyFunc_215E6F8(Boss7Johnny *work);
BOOL Boss7Stage__JohnnyFunc_215E71C(Boss7Johnny *work);
BOOL Boss7Stage__JohnnyFunc_215E740(Boss7Johnny *work);
BOOL Boss7Stage__JohnnyFunc_215E758(Boss7Johnny *work);
BOOL Boss7Stage__JohnnyFunc_215E770(Boss7Johnny *work);
BOOL Boss7Stage__JohnnyFunc_215E794(Boss7Johnny *work);
BOOL Boss7Stage__JohnnyFunc_215E7AC(Boss7Johnny *work);
BOOL Boss7Stage__JohnnyFunc_215E7CC(Boss7Johnny *work);
void Boss7Stage__HandleStageBounds(Boss7Stage *work, StageTask *object);
u16 Boss7Stage__WhiskerFunc_215EA68(Boss7Whisker *work);
u16 Boss7Stage__WhiskerFunc_215EA84(Boss7Whisker *work);
u16 Boss7Stage__JohnnyFunc_215EAA0(Boss7Johnny *work);
u16 Boss7Stage__JohnnyFunc_215EABC(Boss7Johnny *work);
u16 Boss7Stage__JohnnyFunc_215EAD8(Boss7Johnny *work);
u16 Boss7Stage__JohnnyFunc_215EB54(Boss7Johnny *work);
u16 Boss7Stage__JohnnyFunc_215EB70(Boss7Johnny *work);
void Boss7Stage__WhiskerFunc_215EB94(Boss7Whisker *work);
void Boss7Stage__JohnnyFunc_215EC88(Boss7Johnny *work);
void Boss7Whisker__SetAction(Boss7Whisker *work, u16 action, BOOL canLoop);
BOOL Boss7Whisker__CheckAnimFinished(Boss7Whisker *work);
void Boss7Johnny__SetAction(Boss7Johnny *work, u16 action, BOOL canLoop);
BOOL Boss7Johnny__CheckAnimFinished(Boss7Johnny *work);
void Boss7Whisker__Func_215F138(Boss7Whisker *work);
void Boss7Johnny__Func_215F16C(Boss7Johnny *work);
BOOL Boss7Whisker__Func_215F1A0(Boss7Whisker *work);
BOOL Boss7Johnny__Func_215F1CC(Boss7Johnny *work);
void Boss7Whisker__Func_215F1F8(Boss7Whisker *work);
void Boss7Johnny__Func_215F208(Boss7Johnny *work);
void Boss7Johnny__Func_215F218(Boss7Johnny *work);
void Boss7Whisker__Action_Hit(Boss7Whisker *work);
void Boss7Johnny__Action_Hit(Boss7Johnny *work);
void Boss7Whisker__PlayAttackVoiceClip(Boss7Whisker *work);
void Boss7Whisker__PlayHurtVoiceClip(Boss7Whisker *work);
void Boss7Johnny__PlayAttackVoiceClip(Boss7Johnny *work);
void Boss7Johnny__PlayHurtVoiceClip(Boss7Johnny *work);
void Boss7__CreateHitA(VecFx32 *position);
void Boss7__CreateHitB(VecFx32 *position);
void Boss7Whisker__CreateRivalExplode2(VecFx32 *position);
void Boss7Stage__Func_215FCEC(Boss7Stage *work);
void Boss7Stage__Func_215FEC4(Boss7Stage *work);
BOOL Boss7Stage__Func_215FFDC(Boss7Stage *work);
void Boss7Stage__Func_216002C(Boss7Stage *work, GXRgb *colors);
void Boss7Stage__Func_216034C(Boss7Stage *work);
void Boss7Rocket__Spawn(Boss7Whisker *whisker, u32 type, fx32 speed);
BOOL Boss7Rocket__Func_2163840(Boss7Rocket *work);
void Boss7Rocket__Func_216389C(Boss7Rocket *work);
void Boss7Flames__Func_2163D6C(Boss7Whisker *whisker, u32 type);
void Boss7Flames__Action_2163E4C(Boss7Whisker *whisker);

#endif // RUSH_BOSS7_H