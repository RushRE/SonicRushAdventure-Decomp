#include <stage/boss/boss7.h>
#include <stage/boss/bossFX.h>
#include <stage/boss/bossPlayerHelpers.h>
#include <stage/player/player.h>
#include <stage/core/bgmManager.h>
#include <stage/core/hud.h>
#include <stage/core/titleCard.h>
#include <game/stage/gameSystem.h>
#include <game/stage/stageAssets.h>
#include <game/stage/bossArena.h>
#include <game/graphics/background.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/vramSystem.h>
#include <game/graphics/swapBuffer3D.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/sprite.h>
#include <game/audio/audioSystem.h>
#include <game/object/objectManager.h>
#include <game/game/gameState.h>
#include <game/math/mtMath.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSS7_ARENA_WIDTH          0x2C0000
#define BOSS7_HEALTH_LOW           0x200
#define BOSS7_HIT_COOLDOWN         4
#define BOSS7_TURN_SPEED         0x71C
#define BOSS7_TURN_SPEED_FAST          0xE38
#define BOSS7_RIVAL_TIMER_MAX      0x1770
#define BOSS7_RIVAL_TIMER_SURE     0xE10
#define BOSS7_VOICE_CHANCE         0x555 // of 0x1000, for each of the two clips
#define BOSS7_HIT_SCALE            0x24F5
#define BOSS7_EXPLOSION_SCALE      0x34CC
#define BOSS7_CAMERA_DISTANCE      0x258000

#define BOSS7_HUD_JOHNNY           1
#define BOSS7_HUD_WHISKER          2

#define BOSS7_SFX_WHISKER_HURT     0x108
#define BOSS7_SFX_WHISKER_ATTACK   0x10A
#define BOSS7_SFX_JOHNNY_ATTACK    0x10C
#define BOSS7_SFX_JOHNNY_HURT      0x10E

#define BOSS7_FILE_SAW_MODEL       9
#define BOSS7_FILE_THIRD_MODEL     10
#define BOSS7_FILE_SECOND_MODEL    14
#define BOSS7_FILE_SECOND_JOINT    15
#define BOSS7_FILE_SECOND_TEXANIM  16
#define BOSS7_FILE_FIRE_MODEL      25

// --------------------
// VARIABLES
// --------------------

#ifdef NON_MATCHING
u16 Boss7__rematchSawHealth[] = { 870, 563 };
fx32 Boss7__playerRanges[] = { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(128.0), FLOAT_TO_FX32(256.0), FLOAT_TO_FX32(384.0) };
#else
extern u16 Boss7__rematchSawHealth[];          // the health under which each saw comes, in a boss rematch (shared, boss7_vars.s)
extern fx32 Boss7__playerRanges[];         // the far edge of each range of the player (shared, boss7_vars.s)
#endif
extern char boss7Stage__archiveName[];

// the health both bosses have to be over for the fight to have no saw, then one
u16 boss7Stage__sawHealth[] = {
    0x2AA, 0x155,
};

// what a hit takes off Johnny, by difficulty
u16 boss7Stage__johnnyHitDamage[] = {
    0x28, 0x20,
};

// what a hit takes off Whisker, by difficulty
u16 boss7Stage__whiskerHitDamage[] = {
    0x28, 0x20,
};

// a boss over each of these is in phase 0, 1 or 2; under the last, in phase 3
u16 boss7Stage__phaseHealth[] = {
    0x333, 0x200, 0x133,
};

// frames Whisker waits, by phase (Boss7Stage__WhiskerFunc_215EA84)
u16 boss7Stage__whiskerWaitsEA84[] = {
    0x3C, 0x28, 0x1E, 0x14,
};

// frames Johnny waits, by phase (Boss7Stage__JohnnyFunc_215EAA0)
u16 boss7Stage__johnnyWaitsEAA0[] = {
    0x1E, 0x14, 0xA, 5,
};

// frames Whisker waits, by phase (Boss7Stage__WhiskerFunc_215EA68)
u16 boss7Stage__whiskerWaitsEA68[] = {
    0x1E, 0x14, 0xA, 5,
};

// times Johnny repeats a move, by phase
u16 boss7Stage__johnnyRepeats[] = {
    0, 1, 1, 2,
};

// frames Johnny waits, by phase (Boss7Stage__JohnnyFunc_215EABC)
u16 boss7Stage__johnnyWaitsEABC[] = {
    0x50, 0x46, 0x3C, 0x32,
};

// frames Johnny waits, by phase (Boss7Stage__JohnnyFunc_215EB54)
u16 boss7Stage__johnnyWaitsEB54[] = {
    0x78, 0x78, 0x3C, 0x3C,
};

// the chance of each of Johnny's three leaps
fx32 boss7Stage__johnnyLeapWeights[] = {
    0x547, 0x547, 0x570,
};

// the camera's up
VecFx32 boss7Stage__cameraUp = { 0, FLOAT_TO_FX32(1.0), 0 };

// the chance of each form of Whisker's move 3, by phase
fx32 boss7Stage__whiskerMove3Weights[4][2] = {
    { 0x1000, 0 },
    { 0xB33, 0x4CC },
    { 0x4CC, 0xB33 },
    { 0, 0x1000 },
};

// the same for his move 4
fx32 boss7Stage__whiskerMove4Weights[4][2] = {
    { 0x1000, 0 },
    { 0xB33, 0x4CC },
    { 0x4CC, 0xB33 },
    { 0, 0x1000 },
};

// the chance of each of Johnny's moves, by low health and the player's range
fx32 boss7Stage__johnnyMoveWeights[2][4][3] = {
    {
        { 0x4CC, 0x4CC, 0x666 },
        { 0x333, 0x4CC, 0x800 },
        { 0x199, 0x800, 0x666 },
        { 0, 0x1000, 0 },
    },
    {
        { 0x333, 0x4CC, 0x800 },
        { 0x199, 0x666, 0x800 },
        { 0, 0x800, 0x800 },
        { 0, 0x1000, 0 },
    },
};

// the same for Whisker
fx32 boss7Stage__whiskerMoveWeights[2][4][6] = {
    {
        { 0x4CC, 0x333, 0x333, 0x4CC, 0, 0 },
        { 0x199, 0x4CC, 0x333, 0x199, 0x4CC, 0 },
        { 0x199, 0x800, 0x4CC, 0, 0x199, 0 },
        { 0, 0x1000, 0, 0, 0, 0 },
    },
    {
        { 0x199, 0x333, 0x4CC, 0x666, 0, 0 },
        { 0x199, 0x4CC, 0x4CC, 0x199, 0x333, 0 },
        { 0, 0x999, 0x4CC, 0, 0x199, 0 },
        { 0, 0x1000, 0, 0, 0, 0 },
    },
};

// Johnny's joint animation in each action
u8 boss7Stage__johnnyJointAnims[] = {
    0x27, 0x34, 0x34, 0x35, 0x36, 0x31, 0x32, 0x33, 0x2B, 0x2C, 0x2D, 0x2E,
    0x2F, 0x30, 0x28, 0x29, 0x2A, 0x24, 0x25, 0x26, 0x2B, 0x2C, 0x37, 0x38,
    0x2C, 0x2E, 0x2F, 0x30,
};

// Whisker's joint animation in each action
u8 boss7Stage__whiskerJointAnims[] = {
    7, 0x1B, 0x1B, 0x1C, 0x1D, 0x12, 0x13, 0x14, 0x15, 0x16, 0x12, 0x13,
    0xB, 0xC, 0xD, 0xE, 0xF, 0x10, 0x11, 3, 4, 5, 6, 0x17,
    0x18, 0x19, 0x1A, 0x20, 0x21, 0x22, 0x23, 8, 9, 0xA, 0, 1,
    2, 7, 0x1E, 0x1F, 8, 9, 0xA, 0,
};

// Whisker's visibility animation in each action
u8 boss7Stage__whiskerVisAnims[] = {
    7, 0x1B, 0x1B, 0x1C, 0x1D, 0x12, 0x13, 0x14, 0x15, 0x16, 0x12, 0x13,
    0xB, 0xC, 0xD, 0xE, 0xF, 0x10, 0x11, 3, 4, 5, 6, 0x17,
    0x18, 0x19, 0x1A, 0x20, 0x21, 0x22, 0x23, 8, 9, 0xA, 0, 1,
    2, 7, 0x1E, 0x1F, 9, 0, 0, 0,
};

// the four places the saws leave from
fx32 boss7Stage__sawPlaces[4][2] = {
    { 0x160000, 0x33999A },
    { 0x160000, 0x23999A },
    { 0x160000, 0x19999A },
    { 0x160000, 0xD999A },
};

// --------------------
// FUNCTION DECLS
// --------------------

u16 Boss7Stage__GetWhiskerPhase(Boss7Whisker *work);
u16 Boss7Stage__GetJohnnyPhase(Boss7Johnny *work);
BOOL Boss7Stage__IsWhiskerLow(Boss7Whisker *work);
BOOL Boss7Stage__IsJohnnyLow(Boss7Johnny *work);
s32 Boss7Stage__GetPlayerRange(StageTask *work);
u16 Boss7Stage__GetWhiskerHitDamage(Boss7Whisker *work);
u16 Boss7Stage__GetJohnnyHitDamage(Boss7Johnny *work);
u16 Boss7Stage__PickWeighted(const fx32 *weights, u16 count);
u32 Boss7Stage__ChooseWhiskerMove(Boss7Whisker *work);
BOOL Boss7Stage__ChooseWhiskerMove3(Boss7Whisker *work);
BOOL Boss7Stage__ChooseWhiskerMove4(Boss7Whisker *work);
u32 Boss7Stage__ChooseJohnnyMove(Boss7Johnny *work);
BOOL Boss7Stage__CheckJohnnyActive(Boss7Stage *work);
void Boss7Stage__State_Active(Boss7Stage *work);
void Boss7Stage__Destructor(Task *task);
void Boss7Stage__Draw(void);
void Boss7Stage__Collide(void);
void Boss7Stage__State_Init(Boss7Stage *work);
void Boss7Stage__State_Intro(Boss7Stage *work);
void Boss7Stage__State_Fight(Boss7Stage *work);
void Boss7Stage__SetArenaBounds(Boss7Stage *work);
u32 Boss7Stage__GetSawCount(Boss7Stage *work);
BOOL Boss7Stage__CheckSawsBouncedEnough(Boss7Stage *work);
BOOL Boss7Stage__CheckSawsFinished(Boss7Stage *work);
void Boss7Stage__SpawnSaw(Boss7Stage *work);
void Boss7Stage__StopSaws(Boss7Stage *work);
void Boss7Stage__DestroySaws(Boss7Stage *work);
void Boss7Stage__LaunchSaws(Boss7Stage *work);
void Boss7Stage__HandleSaws(Boss7Stage *work);
void Boss7Stage__DrawStage(Boss7Stage *work);
void Boss7Saw__Action_Launch(Boss7Saw *work, fx32 x, fx32 y);

// --------------------
// FUNCTIONS
// --------------------

// Keeps an object between the arena's walls, under its ceiling and over the floor the stage stands on.
NONMATCH_FUNC void Boss7Stage__HandleStageBounds(Boss7Stage *work, StageTask *object)
{
#ifdef NON_MATCHING
    if (object->position.x + (object->hitboxRect.left << 12) < 0)
    {
        object->position.x = -(object->hitboxRect.left << 12) - object->move.x;
        object->velocity.x = 0;
    }
    else if (object->position.x + (object->hitboxRect.right << 12) > BOSS7_ARENA_WIDTH)
    {
        object->position.x = BOSS7_ARENA_WIDTH - (object->hitboxRect.right << 12) - object->move.x;
        object->velocity.x = 0;
    }

    if (object->position.y + (object->hitboxRect.top << 12) < 0)
    {
        object->position.y = -(object->hitboxRect.top << 12) - object->move.y;
        if (object->velocity.y < 0)
            object->velocity.y = 0;
    }
    else if (object->position.y + (object->hitboxRect.bottom << 12) > work->gameWork.objWork.position.y)
    {
        object->position.y = work->gameWork.objWork.position.y - (object->hitboxRect.bottom << 12) - object->move.y;
        if (object->velocity.y > 0)
            object->velocity.y = 0;
    }
#else
    // clang-format off
	ldrsh r2, [r1, #0xec]
	ldr ip, [r1, #0x44]
	mov r3, r2, lsl #0xc
	adds r2, ip, r2, lsl #12
	bpl _0215E814
	ldr r2, [r1, #0xbc]
	rsb r3, r3, #0
	sub r2, r3, r2
	str r2, [r1, #0x44]
	mov r2, #0
	str r2, [r1, #0x98]
	b _0215E840
_0215E814:
	ldrsh r3, [r1, #0xf0]
	add r2, ip, r3, lsl #12
	cmp r2, #0x2c0000
	mov r3, r3, lsl #0xc
	ble _0215E840
	ldr r2, [r1, #0xbc]
	rsb r3, r3, #0x2c0000
	sub r2, r3, r2
	str r2, [r1, #0x44]
	mov r2, #0
	str r2, [r1, #0x98]
_0215E840:
	ldrsh r2, [r1, #0xee]
	ldr ip, [r1, #0x48]
	mov r3, r2, lsl #0xc
	adds r2, ip, r2, lsl #12
	bpl _0215E878
	ldr r0, [r1, #0xc0]
	rsb r2, r3, #0
	sub r0, r2, r0
	str r0, [r1, #0x48]
	ldr r0, [r1, #0x9c]
	cmp r0, #0
	movlt r0, #0
	strlt r0, [r1, #0x9c]
	bx lr
_0215E878:
	ldrsh r3, [r1, #0xf2]
	ldr r2, [r0, #0x48]
	add r0, ip, r3, lsl #12
	cmp r0, r2
	bxle lr
	ldr r0, [r1, #0xc0]
	sub r2, r2, r3, lsl #12
	sub r0, r2, r0
	str r0, [r1, #0x48]
	ldr r0, [r1, #0x9c]
	cmp r0, #0
	movgt r0, #0
	strgt r0, [r1, #0x9c]
	bx lr
// clang-format on
#endif
}

// How far into the fight Whisker's health has got: 0 to 3, the last in a boss rematch.
NONMATCH_FUNC u16 Boss7Stage__GetWhiskerPhase(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (gameState.gameMode == GAMEMODE_MISSION && gameState.missionType == MISSION_TYPE_BOSS_REMATCH)
        return 3;

    u16 i;
    for (i = 0; i < 3; i++)
    {
        if (boss7Stage__phaseHealth[i] < work->health)
            break;
    }
    return i;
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
	ldrsh r3, [r0, #0xd2]
	ldr r2, =boss7Stage__phaseHealth
	mov r0, #0
_0215E8DC:
	mov r1, r0, lsl #1
	ldrh r1, [r2, r1]
	cmp r1, r3
	bxlt lr
	add r0, r0, #1
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #3
	blo _0215E8DC
	bx lr
// clang-format on
#endif
}

// The same for Johnny.
NONMATCH_FUNC u16 Boss7Stage__GetJohnnyPhase(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (gameState.gameMode == GAMEMODE_MISSION && gameState.missionType == MISSION_TYPE_BOSS_REMATCH)
        return 3;

    u16 i;
    for (i = 0; i < 3; i++)
    {
        if (boss7Stage__phaseHealth[i] < work->health)
            break;
    }
    return i;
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
	ldrsh r3, [r0, #0xd2]
	ldr r2, =boss7Stage__phaseHealth
	mov r0, #0
_0215E938:
	mov r1, r0, lsl #1
	ldrh r1, [r2, r1]
	cmp r1, r3
	bxlt lr
	add r0, r0, #1
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #3
	blo _0215E938
	bx lr
// clang-format on
#endif
}

// Whether Whisker is at half his health or under; always in a boss rematch.
NONMATCH_FUNC BOOL Boss7Stage__IsWhiskerLow(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (gameState.gameMode == GAMEMODE_MISSION && gameState.missionType == MISSION_TYPE_BOSS_REMATCH)
        return TRUE;

    return work->health <= BOSS7_HEALTH_LOW;
#else
    // clang-format off
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r1, [r1, #0x70]
	cmpeq r1, #0xf
	moveq r0, #1
	bxeq lr
	add r0, r0, #0x300
	ldrsh r0, [r0, #0xd2]
	cmp r0, #0x200
	movgt r0, #0
	movle r0, #1
	bx lr
// clang-format on
#endif
}

// The same for Johnny.
NONMATCH_FUNC BOOL Boss7Stage__IsJohnnyLow(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (gameState.gameMode == GAMEMODE_MISSION && gameState.missionType == MISSION_TYPE_BOSS_REMATCH)
        return TRUE;

    return work->health <= BOSS7_HEALTH_LOW;
#else
    // clang-format off
	ldr r1, =gameState
	ldr r2, [r1, #0x14]
	cmp r2, #3
	ldreq r1, [r1, #0x70]
	cmpeq r1, #0xf
	moveq r0, #1
	bxeq lr
	add r0, r0, #0x300
	ldrsh r0, [r0, #0xd2]
	cmp r0, #0x200
	movgt r0, #0
	movle r0, #1
	bx lr
// clang-format on
#endif
}

// Which of four ranges the player is in from an object.
NONMATCH_FUNC s32 Boss7Stage__GetPlayerRange(StageTask *work)
{
#ifdef NON_MATCHING
    fx32 distance = VEC_Distance(&gPlayer->objWork.position, &work->position);

    for (s16 i = 3; i >= 0; i--)
    {
        if (distance > Boss7__playerRanges[i])
            return i;
    }
    return 0;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gPlayer
	ldr r2, [r1, #0]
	add r1, r0, #0x44
	add r0, r2, #0x44
	bl VEC_Distance
	ldr r2, =Boss7__playerRanges
	mov r3, #3
_0215E9F8:
	ldr r1, [r2, r3, lsl #2]
	cmp r0, r1
	movgt r0, r3
	ldmgtia sp!, {r3, pc}
	sub r1, r3, #1
	mov r1, r1, lsl #0x10
	movs r3, r1, asr #0x10
	bpl _0215E9F8
	mov r0, #0
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// What a hit takes off Whisker.
NONMATCH_FUNC u16 Boss7Stage__GetWhiskerHitDamage(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return boss7Stage__whiskerHitDamage[gameState.difficulty];
#else
    // clang-format off
	ldr r0, =gameState
	ldr r1, =boss7Stage__whiskerHitDamage
	ldr r0, [r0, #0x18]
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	bx lr
// clang-format on
#endif
}

// What a hit takes off Johnny.
NONMATCH_FUNC u16 Boss7Stage__GetJohnnyHitDamage(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    return boss7Stage__johnnyHitDamage[gameState.difficulty];
#else
    // clang-format off
	ldr r0, =gameState
	ldr r1, =boss7Stage__johnnyHitDamage
	ldr r0, [r0, #0x18]
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	bx lr
// clang-format on
#endif
}

// Whisker's wait before he goes on from where he stands.
NONMATCH_FUNC u16 Boss7Stage__WhiskerFunc_215EA68(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return boss7Stage__whiskerWaitsEA68[Boss7Stage__GetWhiskerPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss7Stage__GetWhiskerPhase
	ldr r1, =boss7Stage__whiskerWaitsEA68
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Another of Whisker's waits.
NONMATCH_FUNC u16 Boss7Stage__WhiskerFunc_215EA84(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return boss7Stage__whiskerWaitsEA84[Boss7Stage__GetWhiskerPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss7Stage__GetWhiskerPhase
	ldr r1, =boss7Stage__whiskerWaitsEA84
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Johnny's wait before he goes on from where he stands.
NONMATCH_FUNC u16 Boss7Stage__JohnnyFunc_215EAA0(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    return boss7Stage__johnnyWaitsEAA0[Boss7Stage__GetJohnnyPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss7Stage__GetJohnnyPhase
	ldr r1, =boss7Stage__johnnyWaitsEAA0
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Another of Johnny's waits.
NONMATCH_FUNC u16 Boss7Stage__JohnnyFunc_215EABC(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    return boss7Stage__johnnyWaitsEABC[Boss7Stage__GetJohnnyPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss7Stage__GetJohnnyPhase
	ldr r1, =boss7Stage__johnnyWaitsEABC
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// How many times Johnny repeats a move: none on easy, and half the time one less than the phase says.
NONMATCH_FUNC u16 Boss7Stage__JohnnyFunc_215EAD8(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (gameState.difficulty == DIFFICULTY_EASY)
        return 0;

    u16 count = boss7Stage__johnnyRepeats[Boss7Stage__GetJohnnyPhase(work)];
    if (count != 0 && (mtMathRand() & 1))
        count--;

    return count;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, =gameState
	ldr r1, [r1, #0x18]
	cmp r1, #0
	moveq r0, #0
	ldmeqia sp!, {r3, pc}
	bl Boss7Stage__GetJohnnyPhase
	ldr r1, =boss7Stage__johnnyRepeats
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	cmp r0, #0
	ldmeqia sp!, {r3, pc}
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr ip, [r3]
	ldr r2, =0x3C6EF35F
	mla r2, ip, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	tst r1, #1
	subne r0, r0, #1
	movne r0, r0, lsl #0x10
	str r2, [r3]
	movne r0, r0, lsr #0x10
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Another of Johnny's waits.
NONMATCH_FUNC u16 Boss7Stage__JohnnyFunc_215EB54(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    return boss7Stage__johnnyWaitsEB54[Boss7Stage__GetJohnnyPhase(work)];
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss7Stage__GetJohnnyPhase
	ldr r1, =boss7Stage__johnnyWaitsEB54
	mov r0, r0, lsl #1
	ldrh r0, [r1, r0]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Which of his three leaps Johnny takes, 1 to 3.
NONMATCH_FUNC u16 Boss7Stage__JohnnyFunc_215EB70(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    return Boss7Stage__PickWeighted(boss7Stage__johnnyLeapWeights, 3) + 1;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r0, =boss7Stage__johnnyLeapWeights
	mov r1, #3
	bl Boss7Stage__PickWeighted
	add r0, r0, #1
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Picks the kind of Whisker's next walk and how long he takes to set off.
NONMATCH_FUNC void Boss7Stage__WhiskerFunc_215EB94(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiRange = (s32)mtMathRand() % 4;
    if (work->aiRange == 0 && (gPlayer->colliders[1].flag & OBS_RECT_WORK_FLAG_ENABLED))
        work->aiRange = 1;

    if (MATH_ABS(gPlayer->objWork.position.x - work->gameWork.objWork.position.x) <= Boss7__playerRanges[1])
        work->aiApproachTimer = 0;
    else
        work->aiApproachTimer = (s32)mtMathRand() % 31;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r4, [r3, #0]
	ldr r2, =0x3C6EF35F
	mla r5, r4, r1, r2
	mov r1, r5, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r2, r1, lsr #0x1f
	rsb r1, r2, r1, lsl #30
	adds r1, r2, r1, ror #30
	str r5, [r3]
	str r1, [r0, #0x3f0]
	bne _0215EBE8
	ldr r1, =gPlayer
	ldr r1, [r1, #0]
	ldr r1, [r1, #0x568]
	tst r1, #4
	movne r1, #1
	strne r1, [r0, #0x3f0]
_0215EBE8:
	ldr r1, =gPlayer
	ldr r2, [r0, #0x44]
	ldr r1, [r1, #0]
	ldr r1, [r1, #0x44]
	subs r2, r1, r2
	ldr r1, =Boss7__hitboxes
	rsbmi r2, r2, #0
	ldr r1, [r1, #0x1c]
	cmp r2, r1
	bgt _0215EC20
	add r0, r0, #0x300
	mov r1, #0
	strh r1, [r0, #0xee]
	ldmia sp!, {r3, r4, r5, pc}
_0215EC20:
	ldr lr, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r4, [lr]
	ldr r2, =0x3C6EF35F
	ldr r3, =0x84210843
	mla r5, r4, r1, r2
	mov r1, r5, lsr #0x10
	mov r1, r1, lsl #0x10
	mov ip, r1, lsr #0x10
	smull r2, r4, r3, ip
	add r4, r4, r1, lsr #16
	mov r2, ip, lsr #0x1f
	add r4, r2, r4, asr #4
	mov ip, #0x1f
	smull r2, r3, ip, r4
	str r5, [lr]
	rsb r4, r2, r1, lsr #16
	add r0, r0, #0x300
	strh r4, [r0, #0xee]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// The same for Johnny.
NONMATCH_FUNC void Boss7Stage__JohnnyFunc_215EC88(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->aiRange = (s32)mtMathRand() % 4;
    if (work->aiRange == 0 && (gPlayer->colliders[1].flag & OBS_RECT_WORK_FLAG_ENABLED))
        work->aiRange = 1;

    if (MATH_ABS(gPlayer->objWork.position.x - work->gameWork.objWork.position.x) <= Boss7__playerRanges[1])
        work->aiApproachTimer = 0;
    else
        work->aiApproachTimer = (s32)mtMathRand() % 31;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r4, [r3, #0]
	ldr r2, =0x3C6EF35F
	mla r5, r4, r1, r2
	mov r1, r5, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r2, r1, lsr #0x1f
	rsb r1, r2, r1, lsl #30
	adds r1, r2, r1, ror #30
	str r5, [r3]
	str r1, [r0, #0x3f4]
	bne _0215ECDC
	ldr r1, =gPlayer
	ldr r1, [r1, #0]
	ldr r1, [r1, #0x568]
	tst r1, #4
	movne r1, #1
	strne r1, [r0, #0x3f4]
_0215ECDC:
	ldr r1, =gPlayer
	ldr r2, [r0, #0x44]
	ldr r1, [r1, #0]
	ldr r1, [r1, #0x44]
	subs r2, r1, r2
	ldr r1, =Boss7__hitboxes
	rsbmi r2, r2, #0
	ldr r1, [r1, #0x1c]
	cmp r2, r1
	bgt _0215ED14
	add r0, r0, #0x300
	mov r1, #0
	strh r1, [r0, #0xf8]
	ldmia sp!, {r3, r4, r5, pc}
_0215ED14:
	ldr lr, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r4, [lr]
	ldr r2, =0x3C6EF35F
	ldr r3, =0x84210843
	mla r5, r4, r1, r2
	mov r1, r5, lsr #0x10
	mov r1, r1, lsl #0x10
	mov ip, r1, lsr #0x10
	smull r2, r4, r3, ip
	add r4, r4, r1, lsr #16
	mov r2, ip, lsr #0x1f
	add r4, r2, r4, asr #4
	mov ip, #0x1f
	smull r2, r3, ip, r4
	str r5, [lr]
	rsb r4, r2, r1, lsr #16
	add r0, r0, #0x300
	strh r4, [r0, #0xf8]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// An entry of a list, each as likely as its weight says; the weights add up to 0x1000.
NONMATCH_FUNC u16 Boss7Stage__PickWeighted(const fx32 *weights, u16 count)
{
#ifdef NON_MATCHING
    fx32 value = mtMathRand() >> 4;
    fx32 sum   = 0;
    u16 i;

    for (i = 0; i < count; i++)
    {
        sum += weights[i];
        if (value <= sum)
            return i;
    }
    return i - 1;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr lr, =_mt_math_rand
	mov r2, #0
	ldr r4, [lr]
	ldr r3, =0x00196225
	ldr ip, =0x3C6EF35F
	mov r5, r2
	mla ip, r4, r3, ip
	mov r3, ip, lsr #0x10
	mov r3, r3, lsl #0x10
	mov r3, r3, lsr #0x10
	str ip, [lr]
	cmp r1, #0
	mov r4, r3, asr #4
	bls _0215EDE0
_0215EDB8:
	ldr r3, [r0, r5, lsl #2]
	add r2, r2, r3
	cmp r4, r2
	movle r0, r5
	ldmleia sp!, {r3, r4, r5, pc}
	add r3, r5, #1
	mov r3, r3, lsl #0x10
	cmp r1, r3, lsr #16
	mov r5, r3, lsr #0x10
	bhi _0215EDB8
_0215EDE0:
	sub r0, r5, #1
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Whisker's next move. With one boss low on health, the two may be called to their joint move (5), the likelier
// the longer it has been.
NONMATCH_FUNC u32 Boss7Stage__ChooseWhiskerMove(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    u16 low = Boss7Stage__IsWhiskerLow(work);

    if (Boss7Stage__CheckJohnnyActive(work->stage))
    {
        if (low == 1 || Boss7Stage__IsJohnnyLow(work->stage->johnny) == TRUE)
        {
            s32 value = mtMathRand() >> 4;
            s32 chance;

            if (work->stage->rivalTimer >= BOSS7_RIVAL_TIMER_SURE)
                chance = 0x1000;
            else
                chance = MATH_CLAMP(work->stage->rivalTimer + 0x199, 0, 0x1000) >> 1;

            if (value <= chance)
            {
                work->stage->rivalTimer = 0;
                return 5;
            }
        }
    }

    s32 range = Boss7Stage__GetPlayerRange(&work->gameWork.objWork);
    return Boss7Stage__PickWeighted(boss7Stage__whiskerMoveWeights[low][range], 6);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl Boss7Stage__IsWhiskerLow
	mov r1, r0, lsl #0x10
	ldr r0, [r5, #0x370]
	mov r4, r1, lsr #0x10
	bl Boss7Stage__CheckJohnnyActive
	cmp r0, #0
	beq _0215EEB4
	cmp r4, #1
	beq _0215EE3C
	ldr r0, [r5, #0x370]
	ldr r0, [r0, #0x374]
	bl Boss7Stage__IsJohnnyLow
	cmp r0, #1
	bne _0215EEB4
_0215EE3C:
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r0, r3, r0, r1
	str r0, [r2]
	ldr r3, [r5, #0x370]
	mov r2, r0, lsr #0x10
	add r0, r3, #0x300
	ldrh r1, [r0, #0xda]
	mov r0, r2, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r1, #0xe10
	mov r2, r0, asr #4
	movhs r0, #0x1000
	bhs _0215EE98
	add r0, r1, #0x99
	adds r0, r0, #0x100
	movmi r0, #0
	bmi _0215EE94
	cmp r0, #0x1000
	movgt r0, #0x1000
_0215EE94:
	mov r0, r0, asr #1
_0215EE98:
	cmp r2, r0
	bgt _0215EEB4
	add r0, r3, #0x300
	mov r1, #0
	strh r1, [r0, #0xda]
	mov r0, #5
	ldmia sp!, {r3, r4, r5, pc}
_0215EEB4:
	mov r0, r5
	bl Boss7Stage__GetPlayerRange
	ldr r2, =boss7Stage__whiskerMoveWeights
	mov r1, #0x60
	mla r2, r4, r1, r2
	mov r1, #0x18
	mla r0, r1, r0, r2
	mov r1, #6
	bl Boss7Stage__PickWeighted
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Which of the two forms of his move 3 Whisker takes.
NONMATCH_FUNC BOOL Boss7Stage__ChooseWhiskerMove3(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return Boss7Stage__PickWeighted(boss7Stage__whiskerMove3Weights[Boss7Stage__GetWhiskerPhase(work)], 2);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss7Stage__GetWhiskerPhase
	ldr r2, =boss7Stage__whiskerMove3Weights
	mov r1, #2
	add r0, r2, r0, lsl #3
	bl Boss7Stage__PickWeighted
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// The same for his move 4.
NONMATCH_FUNC BOOL Boss7Stage__ChooseWhiskerMove4(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return Boss7Stage__PickWeighted(boss7Stage__whiskerMove4Weights[Boss7Stage__GetWhiskerPhase(work)], 2);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl Boss7Stage__GetWhiskerPhase
	ldr r2, =boss7Stage__whiskerMove4Weights
	mov r1, #2
	add r0, r2, r0, lsl #3
	bl Boss7Stage__PickWeighted
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Johnny's next move.
NONMATCH_FUNC u32 Boss7Stage__ChooseJohnnyMove(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    u16 low   = Boss7Stage__IsJohnnyLow(work);
    s32 range = Boss7Stage__GetPlayerRange(&work->gameWork.objWork);

    return Boss7Stage__PickWeighted(boss7Stage__johnnyMoveWeights[low][range], 3);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__IsJohnnyLow
	mov r1, r0, lsl #0x10
	mov r0, r4
	mov r4, r1, lsr #0x10
	bl Boss7Stage__GetPlayerRange
	ldr r2, =boss7Stage__johnnyMoveWeights
	mov r1, #0x30
	mla r2, r4, r1, r2
	mov r1, #0xc
	mla r0, r1, r0, r2
	mov r1, #3
	bl Boss7Stage__PickWeighted
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Puts Whisker in an action: its joint and visibility animations.
NONMATCH_FUNC void Boss7Whisker__SetAction(Boss7Whisker *work, u16 action, BOOL canLoop)
{
#ifdef NON_MATCHING
    work->gameWork.actionState = action;
    BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.jointAnim, boss7Stage__whiskerJointAnims[action], NULL, canLoop);
    BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_VIS_ANIM, work->assets.visAnim, boss7Stage__whiskerVisAnims[action], NULL, canLoop);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r5, r0
	mov r4, r1
	add r0, r5, #0x300
	ldr r3, =boss7Stage__whiskerJointAnims
	strh r4, [r0, #0x58]
	add r0, r5, #0x24c
	mov r1, #0
	mov r6, r2
	stmia sp, {r1, r6}
	ldrb r3, [r3, r4]
	ldr r2, [r5, #0x368]
	add r0, r0, #0x800
	bl BossHelpers__SetAnimation
	mov r0, #0
	stmia sp, {r0, r6}
	ldr r1, =boss7Stage__whiskerVisAnims
	add r0, r5, #0x24c
	ldrb r3, [r1, r4]
	ldr r2, [r5, #0x36c]
	add r0, r0, #0x800
	mov r1, #4
	bl BossHelpers__SetAnimation
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Whether the animation of Whisker's action is over.
NONMATCH_FUNC BOOL Boss7Whisker__CheckAnimFinished(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return BossHelpers__IsAnimFinished(&work->aniBody, B3D_ANIM_JOINT_ANIM);
#else
    // clang-format off
	ldr ip, =BossHelpers__IsAnimFinished
	add r0, r0, #0x24c
	add r0, r0, #0x800
	mov r1, #0
	bx ip
// clang-format on
#endif
}

// Puts Johnny in an action: his joint animation, and the animations of what he carries.
NONMATCH_FUNC void Boss7Johnny__SetAction(Boss7Johnny *work, u16 action, BOOL canLoop)
{
#ifdef NON_MATCHING
    NNSFndArchive arc;
    NNSG3dResFileHeader *texAnim;
    u32 weaponAnim;

    work->gameWork.actionState = action;
    BossHelpers__SetAnimation(&work->aniBody, B3D_ANIM_JOINT_ANIM, work->assets.jointAnim, boss7Stage__johnnyJointAnims[action], NULL, canLoop);

    switch (action)
    {
        case 3:
        case 6:
            weaponAnim = 1;
            break;

        case 9:
        case 21:
        case 24:
            weaponAnim = 2;
            break;

        default:
            weaponAnim = 0;
            break;
    }

    NNS_FndMountArchive(&arc, boss7Stage__archiveName, gGameArchiveStage);
    BossHelpers__SetAnimation(&work->aniBoard, B3D_ANIM_JOINT_ANIM, NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_SECOND_JOINT), weaponAnim, NULL, TRUE);
    texAnim = NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_SECOND_TEXANIM);
    BossHelpers__SetAnimation(&work->aniBoard, B3D_ANIM_PAT_ANIM, texAnim, weaponAnim,
                              NNS_G3dGetTex(NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_SECOND_MODEL)), TRUE);
    NNS_FndUnmountArchive(&arc);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #0x70
	mov r4, r0
	mov r5, r1
	ldr r3, =boss7Stage__johnnyJointAnims
	add r0, r4, #0x300
	strh r5, [r0, #0x58]
	mov r1, #0
	add ip, r4, #0x1f4
	stmia sp, {r1, r2}
	ldrb r3, [r3, r5]
	ldr r2, [r4, #0x368]
	add r0, ip, #0x800
	bl BossHelpers__SetAnimation
	cmp r5, #0x15
	bgt _0215F05C
	bge _0215F070
	cmp r5, #9
	bgt _0215F078
	cmp r5, #3
	blt _0215F078
	cmpne r5, #6
	beq _0215F068
	cmp r5, #9
	beq _0215F070
	b _0215F078
_0215F05C:
	cmp r5, #0x18
	beq _0215F070
	b _0215F078
_0215F068:
	mov r6, #1
	b _0215F07C
_0215F070:
	mov r6, #2
	b _0215F07C
_0215F078:
	mov r6, #0
_0215F07C:
	ldr r1, =gGameArchiveStage
	add r0, sp, #8
	ldr r2, [r1, #0]
	ldr r1, =boss7Stage__archiveName
	bl NNS_FndMountArchive
	add r0, sp, #8
	mov r1, #0xf
	bl NNS_FndGetArchiveFileByIndex
	mov r1, #0
	add ip, r4, #0x338
	mov r2, r0
	mov r3, r6
	add r0, ip, #0x800
	str r1, [sp]
	mov r5, #1
	str r5, [sp, #4]
	bl BossHelpers__SetAnimation
	add r0, sp, #8
	mov r1, #0x10
	bl NNS_FndGetArchiveFileByIndex
	mov r5, r0
	add r0, sp, #8
	mov r1, #0xe
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dGetTex
	add r1, r4, #0x338
	str r0, [sp]
	add r0, r1, #0x800
	mov r1, #1
	str r1, [sp, #4]
	mov r2, r5
	mov r3, r6
	mov r1, #2
	bl BossHelpers__SetAnimation
	add r0, sp, #8
	bl NNS_FndUnmountArchive
	add sp, sp, #0x70
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Whether the animation of Johnny's action is over.
NONMATCH_FUNC BOOL Boss7Johnny__CheckAnimFinished(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    return BossHelpers__IsAnimFinished(&work->aniBody, B3D_ANIM_JOINT_ANIM);
#else
    // clang-format off
	ldr ip, =BossHelpers__IsAnimFinished
	add r0, r0, #0x1f4
	add r0, r0, #0x800
	mov r1, #0
	bx ip
// clang-format on
#endif
}

// Whisker's walk or his stand, from the way he is pushed.
NONMATCH_FUNC void Boss7Whisker__Func_215F138(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (work->input.btnDown & (PAD_KEY_LEFT | PAD_KEY_RIGHT))
        Boss7Whisker__SetAction(work, 3, TRUE);
    else
        Boss7Whisker__SetAction(work, 4, FALSE);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	add r1, r0, #0x300
	ldrh r1, [r1, #0x74]
	tst r1, #0x30
	beq _0215F15C
	mov r1, #3
	mov r2, #1
	bl Boss7Whisker__SetAction
	ldmia sp!, {r3, pc}
_0215F15C:
	mov r1, #4
	mov r2, #0
	bl Boss7Whisker__SetAction
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// The same for Johnny.
NONMATCH_FUNC void Boss7Johnny__Func_215F16C(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (work->input.btnDown & (PAD_KEY_LEFT | PAD_KEY_RIGHT))
        Boss7Johnny__SetAction(work, 3, TRUE);
    else
        Boss7Johnny__SetAction(work, 4, FALSE);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	add r1, r0, #0x300
	ldrh r1, [r1, #0x74]
	tst r1, #0x30
	beq _0215F190
	mov r1, #3
	mov r2, #1
	bl Boss7Johnny__SetAction
	ldmia sp!, {r3, pc}
_0215F190:
	mov r1, #4
	mov r2, #0
	bl Boss7Johnny__SetAction
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Turns Whisker round a step at a time; true once the half turn is done.
NONMATCH_FUNC BOOL Boss7Whisker__Func_215F1A0(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->turnAngle += BOSS7_TURN_SPEED;
    if (work->turnAngle >= FLOAT_DEG_TO_IDX(180.0))
    {
        work->turnAngle = 0;
        return TRUE;
    }
    return FALSE;
#else
    // clang-format off
	add r1, r0, #0x500
	ldrh r0, [r1, #0x7a]
	add r0, r0, #0x31c
	add r0, r0, #0x400
	strh r0, [r1, #0x7a]
	ldrh r0, [r1, #0x7a]
	cmp r0, #0x8000
	mov r0, #0
	strhsh r0, [r1, #0x7a]
	movhs r0, #1
	bx lr
// clang-format on
#endif
}

// The same for Johnny.
NONMATCH_FUNC BOOL Boss7Johnny__Func_215F1CC(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->turnAngle += BOSS7_TURN_SPEED;
    if (work->turnAngle >= FLOAT_DEG_TO_IDX(180.0))
    {
        work->turnAngle = 0;
        return TRUE;
    }
    return FALSE;
#else
    // clang-format off
	add r1, r0, #0x500
	ldrh r0, [r1, #0x80]
	add r0, r0, #0x31c
	add r0, r0, #0x400
	strh r0, [r1, #0x80]
	ldrh r0, [r1, #0x80]
	cmp r0, #0x8000
	mov r0, #0
	strhsh r0, [r1, #0x80]
	movhs r0, #1
	bx lr
// clang-format on
#endif
}

// Changes Whisker to the drawing he has while he is out of the fight.
NONMATCH_FUNC void Boss7Whisker__Func_215F1F8(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.ppOut = (StageTaskOutFunc)Boss7Whisker__Draw_2160B70;
#else
    // clang-format off
	ldr r1, =Boss7Whisker__Draw_2160B70
	str r1, [r0, #0xfc]
	bx lr
// clang-format on
#endif
}

// The same for Johnny.
NONMATCH_FUNC void Boss7Johnny__Func_215F208(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.ppOut = (StageTaskOutFunc)Boss7Johnny__Draw_2164974;
#else
    // clang-format off
	ldr r1, =Boss7Johnny__Draw_2164974
	str r1, [r0, #0xfc]
	bx lr
// clang-format on
#endif
}

// Spins Johnny on.
NONMATCH_FUNC void Boss7Johnny__Func_215F218(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->turnAngle += BOSS7_TURN_SPEED_FAST;
#else
    // clang-format off
	add r1, r0, #0x500
	ldrh r0, [r1, #0x80]
	add r0, r0, #0x238
	add r0, r0, #0xc00
	strh r0, [r1, #0x80]
	bx lr
// clang-format on
#endif
}

// A hit on Whisker lands: his health drops, and he staggers or falls.
NONMATCH_FUNC void Boss7Whisker__Action_Hit(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->health -= Boss7Stage__GetWhiskerHitDamage(work);
    SetActiveBossHealthbar(BOSS7_HUD_WHISKER);

    if (work->health > 0)
    {
        Boss7Whisker__Action_Hurt(work);
        work->hitCooldown = BOSS7_HIT_COOLDOWN;
    }
    else if (Boss7__CheckRivalBattle())
    {
        // in the rival mission, beating him is the end of the player's go too
        Player__Action_Die(gPlayer);
    }
    else
    {
        Boss7Whisker__Action_Die(work);
    }

    UpdateBossHealthHUD(work->health);

    if (work->health < BOSS7_HEALTH_LOW && !work->stage->bgmChanged)
    {
        ChangeBossBGMVariant(TRUE);
        work->stage->bgmChanged = TRUE;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__GetWhiskerHitDamage
	add r1, r4, #0x300
	ldrsh r2, [r1, #0xd2]
	sub r2, r2, r0
	mov r0, #2
	strh r2, [r1, #0xd2]
	bl SetActiveBossHealthbar
	add r0, r4, #0x300
	ldrsh r0, [r0, #0xd2]
	cmp r0, #0
	ble _0215F27C
	mov r0, r4
	bl Boss7Whisker__Action_Hurt
	add r0, r4, #0x500
	mov r1, #4
	strh r1, [r0, #0x7e]
	b _0215F2A0
_0215F27C:
	bl Boss7__CheckRivalBattle
	cmp r0, #0
	beq _0215F298
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl Player__Action_Die
	b _0215F2A0
_0215F298:
	mov r0, r4
	bl Boss7Whisker__Action_Die
_0215F2A0:
	add r0, r4, #0x300
	ldrsh r0, [r0, #0xd2]
	bl UpdateBossHealthHUD
	add r0, r4, #0x300
	ldrsh r0, [r0, #0xd2]
	cmp r0, #0x200
	ldmgeia sp!, {r4, pc}
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x3e4]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, #1
	bl ChangeBossBGMVariant
	ldr r0, [r4, #0x370]
	mov r1, #1
	str r1, [r0, #0x3e4]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// The same for Johnny.
NONMATCH_FUNC void Boss7Johnny__Action_Hit(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->health -= Boss7Stage__GetJohnnyHitDamage(work);
    SetActiveBossHealthbar(BOSS7_HUD_JOHNNY);

    if (work->health > 0)
    {
        Boss7Johnny__Action_Hurt(work);
        work->hitCooldown = BOSS7_HIT_COOLDOWN;
    }
    else
    {
        Boss7Johnny__Action_Die(work);
    }

    UpdateBossHealthHUD(work->health);

    if (work->bossFlags & BOSS7_FLAG_TEAM_CALLED)
        work->bossFlags |= BOSS7_FLAG_TEAM_GIVEUP;

    if (work->health < BOSS7_HEALTH_LOW && !work->stage->bgmChanged)
    {
        ChangeBossBGMVariant(TRUE);
        work->stage->bgmChanged = TRUE;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__GetJohnnyHitDamage
	add r1, r4, #0x300
	ldrsh r2, [r1, #0xd2]
	sub r2, r2, r0
	mov r0, #1
	strh r2, [r1, #0xd2]
	bl SetActiveBossHealthbar
	add r0, r4, #0x300
	ldrsh r0, [r0, #0xd2]
	cmp r0, #0
	mov r0, r4
	ble _0215F334
	bl Boss7Johnny__Action_Hurt
	add r0, r4, #0x500
	mov r1, #4
	strh r1, [r0, #0x82]
	b _0215F338
_0215F334:
	bl Boss7Johnny__Action_Die
_0215F338:
	add r0, r4, #0x300
	ldrsh r0, [r0, #0xd2]
	bl UpdateBossHealthHUD
	ldr r0, [r4, #0x3d4]
	tst r0, #0x40
	orrne r0, r0, #0x80
	strne r0, [r4, #0x3d4]
	add r0, r4, #0x300
	ldrsh r0, [r0, #0xd2]
	cmp r0, #0x200
	ldmgeia sp!, {r4, pc}
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x3e4]
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, #1
	bl ChangeBossBGMVariant
	ldr r0, [r4, #0x370]
	mov r1, #1
	str r1, [r0, #0x3e4]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Now and then, one of the two things Whisker shouts as he attacks.
NONMATCH_FUNC void Boss7Whisker__PlayAttackVoiceClip(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    s32 value = mtMathRand() >> 4;

    if (value <= BOSS7_VOICE_CHANCE)
        PlayVoiceClipEx((NNSSndHandle *)work->gameWork.objWork.sequencePlayerPtr, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, 0, BOSS7_SFX_WHISKER_ATTACK);
    else if (value <= BOSS7_VOICE_CHANCE * 2)
        PlayVoiceClipEx((NNSSndHandle *)work->gameWork.objWork.sequencePlayerPtr, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, 0, BOSS7_SFX_WHISKER_ATTACK + 1);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	sub sp, sp, #8
	ldr ip, =_mt_math_rand
	ldr r1, =0x00196225
	ldr lr, [ip]
	ldr r2, =0x3C6EF35F
	ldr r3, =0x00000555
	mla r2, lr, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	str r2, [ip]
	cmp r3, r1, asr #4
	mov r1, r1, asr #4
	blt _0215F3F4
	mov r1, #0
	str r1, [sp]
	ldr r2, =0x0000010A
	sub r1, r1, #1
	str r2, [sp, #4]
	ldr r0, [r0, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlayVoiceClipEx
	add sp, sp, #8
	ldmia sp!, {r3, pc}
_0215F3F4:
	cmp r1, r3, lsl #1
	addgt sp, sp, #8
	ldmgtia sp!, {r3, pc}
	mov r1, #0
	str r1, [sp]
	rsb r2, r3, #0x660
	sub r1, r1, #1
	str r2, [sp, #4]
	ldr r0, [r0, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlayVoiceClipEx
	add sp, sp, #8
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// The same when he is hit. The last hit is silent if Johnny is gone already.
NONMATCH_FUNC void Boss7Whisker__PlayHurtVoiceClip(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    s32 value = mtMathRand() >> 4;

    if (work->health <= 0 && work->stage->johnny == NULL)
        return;

    if (value <= BOSS7_VOICE_CHANCE)
        PlayVoiceClipEx((NNSSndHandle *)work->gameWork.objWork.sequencePlayerPtr, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, 0, BOSS7_SFX_WHISKER_HURT);
    else if (value <= BOSS7_VOICE_CHANCE * 2)
        PlayVoiceClipEx((NNSSndHandle *)work->gameWork.objWork.sequencePlayerPtr, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, 0, BOSS7_SFX_WHISKER_HURT + 1);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	sub sp, sp, #8
	ldr ip, =_mt_math_rand
	ldr r1, =0x00196225
	ldr lr, [ip]
	ldr r2, =0x3C6EF35F
	add r3, r0, #0x300
	mla r1, lr, r1, r2
	str r1, [ip]
	mov r1, r1, lsr #0x10
	ldrsh r2, [r3, #0xd2]
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	cmp r2, #0
	mov r2, r1, asr #4
	bgt _0215F494
	ldr r1, [r0, #0x370]
	ldr r1, [r1, #0x374]
	cmp r1, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, pc}
_0215F494:
	ldr r1, =0x00000555
	cmp r2, r1
	bgt _0215F4CC
	mov r1, #0
	str r1, [sp]
	mov r2, #0x108
	str r2, [sp, #4]
	sub r1, r1, #1
	ldr r0, [r0, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlayVoiceClipEx
	add sp, sp, #8
	ldmia sp!, {r3, pc}
_0215F4CC:
	cmp r2, r1, lsl #1
	addgt sp, sp, #8
	ldmgtia sp!, {r3, pc}
	mov r1, #0
	ldr r2, =0x00000109
	str r1, [sp]
	rsb r1, r2, #0x108
	str r2, [sp, #4]
	ldr r0, [r0, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlayVoiceClipEx
	add sp, sp, #8
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Now and then, one of the two things Johnny shouts as he attacks.
NONMATCH_FUNC void Boss7Johnny__PlayAttackVoiceClip(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    s32 value = mtMathRand() >> 4;

    if (value <= BOSS7_VOICE_CHANCE)
        PlayVoiceClipEx((NNSSndHandle *)work->gameWork.objWork.sequencePlayerPtr, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, 0, BOSS7_SFX_JOHNNY_ATTACK);
    else if (value <= BOSS7_VOICE_CHANCE * 2)
        PlayVoiceClipEx((NNSSndHandle *)work->gameWork.objWork.sequencePlayerPtr, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, 0, BOSS7_SFX_JOHNNY_ATTACK + 1);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	sub sp, sp, #8
	ldr ip, =_mt_math_rand
	ldr r1, =0x00196225
	ldr lr, [ip]
	ldr r2, =0x3C6EF35F
	ldr r3, =0x00000555
	mla r2, lr, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	str r2, [ip]
	cmp r3, r1, asr #4
	mov r1, r1, asr #4
	blt _0215F580
	mov r1, #0
	str r1, [sp]
	mov r2, #0x10c
	str r2, [sp, #4]
	sub r1, r1, #1
	ldr r0, [r0, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlayVoiceClipEx
	add sp, sp, #8
	ldmia sp!, {r3, pc}
_0215F580:
	cmp r1, r3, lsl #1
	addgt sp, sp, #8
	ldmgtia sp!, {r3, pc}
	mov r1, #0
	ldr r2, =0x0000010D
	str r1, [sp]
	rsb r1, r2, #0x10c
	str r2, [sp, #4]
	ldr r0, [r0, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlayVoiceClipEx
	add sp, sp, #8
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// The same when he is hit.
NONMATCH_FUNC void Boss7Johnny__PlayHurtVoiceClip(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    s32 value = mtMathRand() >> 4;

    if (work->health <= 0 && work->stage->whisker == NULL)
        return;

    if (value <= BOSS7_VOICE_CHANCE)
        PlayVoiceClipEx((NNSSndHandle *)work->gameWork.objWork.sequencePlayerPtr, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, 0, BOSS7_SFX_JOHNNY_HURT);
    else if (value <= BOSS7_VOICE_CHANCE * 2)
        PlayVoiceClipEx((NNSSndHandle *)work->gameWork.objWork.sequencePlayerPtr, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, 0, BOSS7_SFX_JOHNNY_HURT + 1);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	sub sp, sp, #8
	ldr ip, =_mt_math_rand
	ldr r1, =0x00196225
	ldr lr, [ip]
	ldr r2, =0x3C6EF35F
	add r3, r0, #0x300
	mla r1, lr, r1, r2
	str r1, [ip]
	mov r1, r1, lsr #0x10
	ldrsh r2, [r3, #0xd2]
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	cmp r2, #0
	mov r2, r1, asr #4
	bgt _0215F620
	ldr r1, [r0, #0x370]
	ldr r1, [r1, #0x370]
	cmp r1, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, pc}
_0215F620:
	ldr r1, =0x00000555
	cmp r2, r1
	bgt _0215F658
	mov r1, #0
	str r1, [sp]
	ldr r2, =0x0000010E
	sub r1, r1, #1
	str r2, [sp, #4]
	ldr r0, [r0, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlayVoiceClipEx
	add sp, sp, #8
	ldmia sp!, {r3, pc}
_0215F658:
	cmp r2, r1, lsl #1
	addgt sp, sp, #8
	ldmgtia sp!, {r3, pc}
	mov r1, #0
	ldr r2, =0x0000010F
	str r1, [sp]
	sub r1, r2, #0x110
	str r2, [sp, #4]
	ldr r0, [r0, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlayVoiceClipEx
	add sp, sp, #8
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// The spark of a hit.
NONMATCH_FUNC void Boss7__CreateHitA(VecFx32 *position)
{
#ifdef NON_MATCHING
    BossFX3D *effect = BossFX__CreateHitA(0, position->x, position->y, position->z);

    effect->objWork.flag |= STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;
    effect->aniModel.ani.work.scale.x = BOSS7_HIT_SCALE;
    effect->aniModel.ani.work.scale.y = BOSS7_HIT_SCALE;
    effect->aniModel.ani.work.scale.z = BOSS7_HIT_SCALE;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldmia r0, {r1, r2, r3}
	mov r0, #0
	bl BossFX__CreateHitA
	ldr r2, [r0, #0x18]
	ldr r1, =0x000024F5
	orr r2, r2, #0x20
	str r2, [r0, #0x18]
	str r1, [r0, #0x180]
	str r1, [r0, #0x184]
	str r1, [r0, #0x188]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// The other spark of a hit.
NONMATCH_FUNC void Boss7__CreateHitB(VecFx32 *position)
{
#ifdef NON_MATCHING
    BossFX3D *effect = BossFX__CreateHitB(0, position->x, position->y, position->z);

    effect->objWork.flag |= STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;
    effect->aniModel.ani.work.scale.x = BOSS7_HIT_SCALE;
    effect->aniModel.ani.work.scale.y = BOSS7_HIT_SCALE;
    effect->aniModel.ani.work.scale.z = BOSS7_HIT_SCALE;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldmia r0, {r1, r2, r3}
	mov r0, #0
	bl BossFX__CreateHitB
	ldr r2, [r0, #0x18]
	ldr r1, =0x000024F5
	orr r2, r2, #0x20
	str r2, [r0, #0x18]
	str r1, [r0, #0x180]
	str r1, [r0, #0x184]
	str r1, [r0, #0x188]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// The blast of the rival's end.
NONMATCH_FUNC void Boss7Whisker__CreateRivalExplode2(VecFx32 *position)
{
#ifdef NON_MATCHING
    BossFX3D *effect = BossFX__CreateRivalExplode2(0, position->x, position->y, position->z);

    effect->objWork.flag |= STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;
    effect->aniModel.ani.work.scale.x = BOSS7_EXPLOSION_SCALE;
    effect->aniModel.ani.work.scale.y = BOSS7_EXPLOSION_SCALE;
    effect->aniModel.ani.work.scale.z = BOSS7_EXPLOSION_SCALE;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldmia r0, {r1, r2, r3}
	mov r0, #0
	bl BossFX__CreateRivalExplode2
	ldr r2, [r0, #0x18]
	ldr r1, =0x000034CC
	orr r2, r2, #0x20
	str r2, [r0, #0x18]
	str r1, [r0, #0x180]
	str r1, [r0, #0x184]
	str r1, [r0, #0x188]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Each frame: the saws, the lights, the count towards the joint move, the step of the fight and the arena's bounds.
NONMATCH_FUNC void Boss7Stage__State_Active(Boss7Stage *work)
{
#ifdef NON_MATCHING
    Boss7Stage__HandleSaws(work);
    BossHelpers__ProcessLights(&work->lights);

    if (work->whisker != NULL && work->johnny != NULL)
    {
        if (Boss7Stage__IsWhiskerLow(work->whisker) == TRUE || Boss7Stage__IsJohnnyLow(work->johnny) == TRUE)
        {
            if (work->rivalTimer <= BOSS7_RIVAL_TIMER_MAX)
                work->rivalTimer++;
        }
        else
        {
            work->rivalTimer = 0;
        }
    }

    if (work->state != NULL)
        work->state(work);

    Boss7Stage__SetArenaBounds(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__HandleSaws
	add r0, r4, #0x3a8
	bl BossHelpers__ProcessLights
	ldr r0, [r4, #0x370]
	cmp r0, #0
	ldrne r1, [r4, #0x374]
	cmpne r1, #0
	beq _0215F7B0
	bl Boss7Stage__IsWhiskerLow
	cmp r0, #1
	beq _0215F788
	ldr r0, [r4, #0x374]
	bl Boss7Stage__IsJohnnyLow
	cmp r0, #1
	bne _0215F7A4
_0215F788:
	add r0, r4, #0x300
	ldrh r2, [r0, #0xda]
	ldr r1, =0x00001770
	cmp r2, r1
	addls r1, r2, #1
	strlsh r1, [r0, #0xda]
	b _0215F7B0
_0215F7A4:
	add r0, r4, #0x300
	mov r1, #0
	strh r1, [r0, #0xda]
_0215F7B0:
	ldr r1, [r4, #0x38c]
	cmp r1, #0
	beq _0215F7C4
	mov r0, r4
	blx r1
_0215F7C4:
	mov r0, r4
	bl Boss7Stage__SetArenaBounds
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Releases the stage's models and what the fight set up.
NONMATCH_FUNC void Boss7Stage__Destructor(Task *task)
{
#ifdef NON_MATCHING
    NNSFndArchive arc;
    Boss7Stage *work = TaskGetWork(task, Boss7Stage);

    AnimatorMDL__Release(&work->aniStage);
    for (s32 i = 0; i < 10; i++)
        AnimatorSprite3D__Release(&work->aniFlame[i]);

    NNS_FndMountArchive(&arc, boss7Stage__archiveName, gGameArchiveStage);
    NNS_G3dResDefaultRelease(NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_FIRE_MODEL));
    NNS_G3dResDefaultRelease(NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_THIRD_MODEL));
    NNS_G3dResDefaultRelease(NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_SECOND_MODEL));
    NNS_G3dResDefaultRelease(NNS_FndGetArchiveFileByIndex(&arc, BOSS7_FILE_SAW_MODEL));
    NNS_FndUnmountArchive(&arc);

    renderCoreSwapBuffer.sortMode = GX_SORTMODE_AUTO;
    GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #0x68
	mov r6, r0
	bl GetTaskWork_
	mov r4, r0
	add r0, r4, #0x400
	bl AnimatorMDL__Release
	add r0, r4, #0x288
	add r5, r0, #0x400
	mov r4, #0
_0215F7FC:
	mov r0, r5
	bl AnimatorSprite3D__Release
	add r4, r4, #1
	cmp r4, #0xa
	add r5, r5, #0x104
	blt _0215F7FC
	ldr r1, =gGameArchiveStage
	add r0, sp, #0
	ldr r2, [r1, #0]
	ldr r1, =boss7Stage__archiveName
	bl NNS_FndMountArchive
	add r0, sp, #0
	mov r1, #0x19
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dResDefaultRelease
	add r0, sp, #0
	mov r1, #0xa
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dResDefaultRelease
	add r0, sp, #0
	mov r1, #0xe
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dResDefaultRelease
	add r0, sp, #0
	mov r1, #9
	bl NNS_FndGetArchiveFileByIndex
	bl NNS_G3dResDefaultRelease
	add r0, sp, #0
	bl NNS_FndUnmountArchive
	ldr r1, =renderCoreSwapBuffer
	mov r2, #0
	mov r0, r6
	str r2, [r1, #4]
	bl GameObject__Destructor
	add sp, sp, #0x68
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Draws the arena with its own lights.
NONMATCH_FUNC void Boss7Stage__Draw(void)
{
#ifdef NON_MATCHING
    Boss7Stage *work = TaskGetWorkCurrent(Boss7Stage);

    if (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW)
        return;

    BossHelpers__RevertModifiedLights(&work->lights);
    Boss7Stage__DrawStage(work);
    BossHelpers__ApplyModifiedLights(&work->lights);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x20]
	tst r0, #0x20
	ldmneia sp!, {r4, pc}
	add r0, r4, #0x3a8
	bl BossHelpers__RevertModifiedLights
	mov r0, r4
	bl Boss7Stage__DrawStage
	add r0, r4, #0x3a8
	bl BossHelpers__ApplyModifiedLights
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Registers the stage's boxes.
NONMATCH_FUNC void Boss7Stage__Collide(void)
{
#ifdef NON_MATCHING
    Boss7Stage *work = TaskGetWorkCurrent(Boss7Stage);

    if (work->gameWork.objWork.flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION)
        return;

    for (s32 i = 0; i < 3; i++)
    {
        if (work->gameWork.colliders[i].flag & OBS_RECT_WORK_FLAG_ENABLED)
        {
            BossHelpers__Collision__HandleColliderSimple(&work->gameWork.colliders[i], work->gameWork.objWork.position.x, work->gameWork.objWork.position.y,
                                                         work->gameWork.objWork.position.z);
        }
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x18]
	tst r0, #2
	ldmneia sp!, {r4, r5, r6, pc}
	add r6, r4, #0x218
	mov r5, #0
_0215F8EC:
	ldr r0, [r6, #0x18]
	tst r0, #4
	beq _0215F90C
	ldr r1, [r4, #0x44]
	ldr r2, [r4, #0x48]
	ldr r3, [r4, #0x4c]
	mov r0, r6
	bl BossHelpers__Collision__HandleColliderSimple
_0215F90C:
	add r5, r5, #1
	cmp r5, #3
	add r6, r6, #0x40
	blt _0215F8EC
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// The first step: the camera, the background of the arena, the blending of the two screens and the health bars.
NONMATCH_FUNC void Boss7Stage__State_Init(Boss7Stage *work)
{
#ifdef NON_MATCHING
    VecFx32 up             = boss7Stage__cameraUp;
    Boss7Whisker *whisker  = work->whisker;
    ProjectionDisplayConfig config;
    BossArenaCamera *camera;
    BossArenaUnknown4A8 *background;
    BlendController *blendA, *blendB;

    BossArena__SetType(BOSSARENA_TYPE_2);
    BossArena__SetField35C(0);

    MI_CpuFill8(&config, 0, sizeof(config));
    config.fov         = 0x38E;
    config.nearPlane   = FLOAT_TO_FX32(1.0);
    config.farPlane    = FLOAT_TO_FX32(4096.0);
    config.aspectRatio = 0x1555;
    config.scaleW      = FLOAT_TO_FX32(1.0);
    BossArena__SetField358((FX_Mul(FLOAT_TO_FX32(1.0), 0x6AA) + FLOAT_TO_FX32(1.0)) << 1);

    work->cameraDistance = BOSS7_CAMERA_DISTANCE;
    camera               = BossArena__GetCamera(0);
    BossArena__SetUpVector(camera, &up);
    BossArena__SetCameraType(camera, BOSSARENACAMERA_TYPE_1);
    BossArena__SetCameraConfig(camera, &config);
    BossArena__SetTracker1TargetPos(camera, whisker->gameWork.objWork.position.x, 0, 0);
    BossArena__SetTracker1Speed(camera, 0x100, 0);
    BossArena__UpdateTracker1TargetPos(camera);
    BossArena__SetAmplitudeXZTarget(camera, BOSS7_CAMERA_DISTANCE);
    BossArena__SetAmplitudeXZSpeed(camera, 0x100);
    BossArena__ApplyAmplitudeXZTarget(camera);
    BossArena__SetAmplitudeYTarget(camera, 0);
    BossArena__ApplyAmplitudeYTarget(camera);
    BossArena__DoProcess();
    Boss7Stage__HandleCamera(work);
    BossArena__UpdateTracker1TargetPos(camera);
    BossArena__UpdateTracker0TargetPos(camera);
    BossArena__ApplyAmplitudeXZTarget(camera);
    BossArena__ApplyAmplitudeYTarget(camera);
    BossArena__DoProcess();
    BossArena__UpdateTracker1TargetPos(camera);
    BossArena__UpdateTracker0TargetPos(camera);

    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_23);
    BossArena__SetBackgroundType(BOSSARENABACKGROUND_TYPE_3D);
    background               = BossArena__GetField4A8();
    background->background   = work->assets.background;
    background->backgroundID = 1;
    background->screenBaseA     = 0;
    background->screenBaseBlock = 0;
    LoadCompressedPixels(GetBackgroundPixels(work->assets.background), PIXEL_MODE_SPRITE, (u8 *)VRAMSystem__VRAM_BG[0] + 0x4000);
    LoadCompressedPalette(GetBackgroundPalette(work->assets.background), PALETTE_MODE_SPRITE, VRAMSystem__VRAM_PALETTE_BG[0]);
    BossArena__SetBoundsX(0, -0x100);
    GX_SetVisiblePlane(GX_GetVisiblePlane() | GX_PLANEMASK_BG1);

    CreateSwapBuffer3D();
    blendA = &GetSwapBuffer3DWork()->gfxControl[GRAPHICS_ENGINE_A].blendManager;
    blendB = &GetSwapBuffer3DWork()->gfxControl[GRAPHICS_ENGINE_B].blendManager;

    blendA->blendControl.value = blendB->blendControl.value = 0;
    blendB->blendControl.plane1_BG0                        = blendA->blendControl.plane1_BG0 = TRUE;
    blendB->blendControl.plane2_BG1                        = blendA->blendControl.plane2_BG1 = TRUE;
    blendB->blendControl.plane2_BG2                        = blendA->blendControl.plane2_BG2 = TRUE;
    blendB->blendControl.plane2_BG3                        = blendA->blendControl.plane2_BG3 = TRUE;
    blendB->blendControl.plane2_OBJ                        = blendA->blendControl.plane2_OBJ = TRUE;

    SetActiveBossHealthbar(BOSS7_HUD_JOHNNY);
    UpdateBossHealthHUD(work->johnny->health);
    SetActiveBossHealthbar(BOSS7_HUD_WHISKER);
    UpdateBossHealthHUD(work->whisker->health);
    SetHUDActiveScreen(GRAPHICS_ENGINE_B);

    work->state = Boss7Stage__State_Intro;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x2c
	mov r5, r0
	ldr r0, =boss7Stage__cameraUp
	ldr r4, [r5, #0x370]
	add r3, sp, #0x20
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, #2
	bl BossArena__SetType
	mov r0, #0
	bl BossArena__SetField35C
	add r0, sp, #0
	mov r1, #0
	mov r2, #0x20
	bl MI_CpuFill8
	mov ip, #0x1000
	mov r1, #0x1000000
	ldr r0, =0x0000038E
	str r1, [sp, #8]
	ldr r1, =0x00001555
	strh r0, [sp]
	add r0, r0, #0x31c
	str r1, [sp, #0xc]
	mov r1, #0
	umull r6, r3, ip, r0
	mla r3, ip, r1, r3
	mov r2, ip, asr #0x1f
	adds r1, r6, #0x800
	mla r3, r2, r0, r3
	adc r0, r3, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r0, r1, #0x1000
	mov r0, r0, lsl #1
	str ip, [sp, #4]
	str ip, [sp, #0x10]
	bl BossArena__SetField358
	mov r0, #0x258000
	str r0, [r5, #0x39c]
	mov r0, #0
	bl BossArena__GetCamera
	mov r6, r0
	add r1, sp, #0x20
	bl BossArena__SetUpVector
	mov r0, r6
	mov r1, #1
	bl BossArena__SetCameraType
	mov r0, r6
	add r1, sp, #0
	bl BossArena__SetCameraConfig
	mov r2, #0
	ldr r1, [r4, #0x44]
	mov r0, r6
	mov r3, r2
	bl BossArena__SetTracker1TargetPos
	mov r0, r6
	mov r1, #0x100
	mov r2, #0
	bl BossArena__SetTracker1Speed
	mov r0, r6
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r6
	mov r1, #0x258000
	bl BossArena__SetAmplitudeXZTarget
	mov r0, r6
	mov r1, #0x100
	bl BossArena__SetAmplitudeXZSpeed
	mov r0, r6
	bl BossArena__ApplyAmplitudeXZTarget
	mov r0, r6
	mov r1, #0
	bl BossArena__SetAmplitudeYTarget
	mov r0, r6
	bl BossArena__ApplyAmplitudeYTarget
	bl BossArena__DoProcess
	mov r0, r5
	bl Boss7Stage__HandleCamera
	mov r0, r6
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r6
	bl BossArena__UpdateTracker0TargetPos
	mov r0, r6
	bl BossArena__ApplyAmplitudeXZTarget
	mov r0, r6
	bl BossArena__ApplyAmplitudeYTarget
	bl BossArena__DoProcess
	mov r0, r6
	bl BossArena__UpdateTracker1TargetPos
	mov r0, r6
	bl BossArena__UpdateTracker0TargetPos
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
	sub r1, r0, #0x100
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
	ldrh r1, [r4, #0x20]
	ldrh r2, [r0, #0x7c]
	mov r1, r1, lsl #0x16
	mov r1, r1, lsr #0x1f
	bic r2, r2, #0x200
	mov r1, r1, lsl #0x1f
	orr r1, r2, r1, lsr #22
	strh r1, [r0, #0x7c]
	ldrh r1, [r4, #0x20]
	orr r1, r1, #0x400
	strh r1, [r4, #0x20]
	ldrh r1, [r4, #0x20]
	ldrh r2, [r0, #0x7c]
	mov r1, r1, lsl #0x15
	mov r1, r1, lsr #0x1f
	bic r2, r2, #0x400
	mov r1, r1, lsl #0x1f
	orr r1, r2, r1, lsr #21
	strh r1, [r0, #0x7c]
	ldrh r1, [r4, #0x20]
	orr r1, r1, #0x800
	strh r1, [r4, #0x20]
	ldrh r1, [r4, #0x20]
	ldrh r2, [r0, #0x7c]
	mov r1, r1, lsl #0x14
	mov r1, r1, lsr #0x1f
	bic r2, r2, #0x800
	mov r1, r1, lsl #0x1f
	orr r1, r2, r1, lsr #20
	strh r1, [r0, #0x7c]
	ldrh r1, [r4, #0x20]
	orr r1, r1, #0x1000
	strh r1, [r4, #0x20]
	ldrh r1, [r4, #0x20]
	ldrh r2, [r0, #0x7c]
	mov r1, r1, lsl #0x13
	mov r1, r1, lsr #0x1f
	bic r2, r2, #0x1000
	mov r1, r1, lsl #0x1f
	orr r1, r2, r1, lsr #19
	strh r1, [r0, #0x7c]
	mov r0, #1
	bl SetActiveBossHealthbar
	ldr r0, [r5, #0x374]
	add r0, r0, #0x300
	ldrsh r0, [r0, #0xd2]
	bl UpdateBossHealthHUD
	mov r0, #2
	bl SetActiveBossHealthbar
	ldr r0, [r5, #0x370]
	add r0, r0, #0x300
	ldrsh r0, [r0, #0xd2]
	bl UpdateBossHealthHUD
	mov r0, #1
	bl SetHUDActiveScreen
	ldr r0, =Boss7Stage__State_Intro
	str r0, [r5, #0x38c]
	add sp, sp, #0x2c
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Follows the player while the title card is up.
NONMATCH_FUNC void Boss7Stage__State_Intro(Boss7Stage *work)
{
#ifdef NON_MATCHING
    Boss7Stage__HandleCamera(work);

    if (work->whisker == NULL || work->johnny == NULL)
        return;

    if (TitleCard__GetProgress() == TITLECARD_PROGRESS_SHOWING_GO_TEXT)
    {
        work->introActive = FALSE;
        work->state       = Boss7Stage__State_Fight;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__HandleCamera
	ldr r0, [r4, #0x370]
	cmp r0, #0
	ldrne r0, [r4, #0x374]
	cmpne r0, #0
	ldmeqia sp!, {r4, pc}
	bl TitleCard__GetProgress
	cmp r0, #5
	ldmneia sp!, {r4, pc}
	mov r1, #0
	ldr r0, =Boss7Stage__State_Fight
	str r1, [r4, #0x3e0]
	str r0, [r4, #0x38c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// The fight's camera, unless one of the bosses holds it.
NONMATCH_FUNC void Boss7Stage__State_Fight(Boss7Stage *work)
{
#ifdef NON_MATCHING
    if (!work->cameraHeld)
        Boss7Stage__HandleCamera(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x3ec]
	cmp r1, #0
	ldmneia sp!, {r3, pc}
	bl Boss7Stage__HandleCamera
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Takes the player out of the fight for a boss's scene: everything else holds still.
NONMATCH_FUNC void Boss7Stage__Func_215FCEC(Boss7Stage *work)
{
#ifdef NON_MATCHING
    BlendController *blend;

    Player__Action_Blank(gPlayer);
    Player__ChangeAction(gPlayer, 18);
    work->playerBlinkTimer = gPlayer->blinkTimer;
    gPlayer->blinkTimer    = 0;
    BossHelpers__Player__LockControl(gPlayer);

    if (work->whisker != NULL)
        work->whisker->aniBody.speedMultiplier = 0;
    if (work->johnny != NULL)
        work->johnny->aniBody.speedMultiplier = 0;

    EnableObjectManagerFlag2();

    if (work->whisker != NULL)
    {
        work->whisker->gameWork.objWork.flag |= STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;
        work->whisker->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
        work->whisker->gameWork.blinkTimer = 0;
        work->whisker->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    }
    if (work->johnny != NULL)
    {
        work->johnny->gameWork.objWork.flag |= STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;
        work->johnny->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
        work->johnny->gameWork.blinkTimer = 0;
        work->johnny->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    }

    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;
    work->stopped = TRUE;
    playerGameStatus.flags &= ~PLAYERGAMESTATUS_FLAG_FREEZE_TIME;

    blend = &GetSwapBuffer3DWork()->gfxControl[work->fadeScreen].blendManager;
    MI_CpuFill8(blend, 0, sizeof(*blend));
    blend->blendControl.effect     = BLENDTYPE_FADEOUT;
    blend->blendControl.plane1_BG0 = TRUE;
    blend->blendControl.value |= GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ;

    if (work->whisker == NULL || work->johnny == NULL || Boss7__CheckRivalBattle())
        StopStageBGM();

    for (s32 i = 0; i < 2; i++)
    {
        if (work->saws[i] != NULL)
            NNS_SndPlayerStopSeq((NNSSndHandle *)work->saws[i]->gameWork.objWork.sequencePlayerPtr, 0);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r1, =gPlayer
	mov r5, r0
	ldr r0, [r1, #0]
	bl Player__Action_Blank
	ldr r0, =gPlayer
	mov r1, #0x12
	ldr r0, [r0, #0]
	bl Player__ChangeAction
	ldr r2, =gPlayer
	add r1, r5, #0x300
	ldr r0, [r2, #0]
	mov r3, #0
	add r0, r0, #0x600
	ldrsh r0, [r0, #0x82]
	strh r0, [r1, #0xdc]
	ldr r0, [r2, #0]
	add r0, r0, #0x600
	strh r3, [r0, #0x82]
	ldr r0, [r2, #0]
	bl BossHelpers__Player__LockControl
	ldr r1, [r5, #0x370]
	cmp r1, #0
	movne r0, #0
	strne r0, [r1, #0xb64]
	ldr r1, [r5, #0x374]
	cmp r1, #0
	movne r0, #0
	strne r0, [r1, #0xb0c]
	bl EnableObjectManagerFlag2
	ldr r2, [r5, #0x370]
	cmp r2, #0
	beq _0215FDAC
	ldr r0, [r2, #0x18]
	mov r1, #0
	orr r0, r0, #0x20
	str r0, [r2, #0x18]
	ldr r2, [r5, #0x370]
	ldr r0, [r2, #0x1c]
	orr r0, r0, #0x2000
	str r0, [r2, #0x1c]
	ldr r0, [r5, #0x370]
	add r0, r0, #0x300
	strh r1, [r0, #0x50]
	ldr r1, [r5, #0x370]
	ldr r0, [r1, #0x20]
	bic r0, r0, #0x20
	str r0, [r1, #0x20]
_0215FDAC:
	ldr r2, [r5, #0x374]
	cmp r2, #0
	beq _0215FDF4
	ldr r0, [r2, #0x18]
	mov r1, #0
	orr r0, r0, #0x20
	str r0, [r2, #0x18]
	ldr r2, [r5, #0x374]
	ldr r0, [r2, #0x1c]
	orr r0, r0, #0x2000
	str r0, [r2, #0x1c]
	ldr r0, [r5, #0x374]
	add r0, r0, #0x300
	strh r1, [r0, #0x50]
	ldr r1, [r5, #0x374]
	ldr r0, [r1, #0x20]
	bic r0, r0, #0x20
	str r0, [r1, #0x20]
_0215FDF4:
	ldr r0, [r5, #0x18]
	mov r1, #1
	orr r0, r0, #0x20
	str r0, [r5, #0x18]
	ldr r0, =playerGameStatus
	str r1, [r5, #0x3e8]
	ldr r1, [r0, #0]
	bic r1, r1, #1
	str r1, [r0]
	bl GetSwapBuffer3DWork
	ldr r2, [r5, #0x3fc]
	mov r1, #0x5c
	mla r4, r2, r1, r0
	add r0, r4, #0x20
	mov r1, #0
	mov r2, #6
	bl MI_CpuFill8
	ldrh r0, [r4, #0x20]
	bic r0, r0, #0xc0
	orr r0, r0, #0xc0
	strh r0, [r4, #0x20]
	ldrh r0, [r4, #0x20]
	bic r0, r0, #1
	orr r0, r0, #1
	strh r0, [r4, #0x20]
	ldrh r0, [r4, #0x20]
	orr r0, r0, #0x1e
	strh r0, [r4, #0x20]
	ldr r0, [r5, #0x370]
	cmp r0, #0
	ldrne r0, [r5, #0x374]
	cmpne r0, #0
	beq _0215FE84
	bl Boss7__CheckRivalBattle
	cmp r0, #0
	beq _0215FE88
_0215FE84:
	bl StopStageBGM
_0215FE88:
	mov r6, #0
	mov r4, r6
_0215FE90:
	add r0, r5, r6, lsl #2
	ldr r0, [r0, #0x384]
	cmp r0, #0
	beq _0215FEAC
	ldr r0, [r0, #0x138]
	mov r1, r4
	bl NNS_SndPlayerStopSeq
_0215FEAC:
	add r6, r6, #1
	cmp r6, #2
	blt _0215FE90
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Puts the player back in the fight after a boss's scene.
NONMATCH_FUNC void Boss7Stage__Func_215FEC4(Boss7Stage *work)
{
#ifdef NON_MATCHING
    gPlayer->blinkTimer = work->playerBlinkTimer;
    gPlayer->actionGroundIdle(gPlayer);
    BossHelpers__Player__UnlockControl(gPlayer);

    if (Boss7__CheckRivalBattle())
        gPlayer->objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;

    if (work->whisker != NULL)
        work->whisker->aniBody.speedMultiplier = FLOAT_TO_FX32(1.0);
    if (work->johnny != NULL)
        work->johnny->aniBody.speedMultiplier = FLOAT_TO_FX32(1.0);

    DisableObjectManagerFlag2();

    if (work->whisker != NULL)
    {
        work->whisker->gameWork.objWork.flag &= ~STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;
        work->whisker->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
        work->whisker->gameWork.blinkTimer = 120;
    }
    if (work->johnny != NULL)
    {
        work->johnny->gameWork.objWork.flag &= ~STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;
        work->johnny->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
        work->johnny->gameWork.blinkTimer = 120;
    }

    work->gameWork.objWork.flag &= ~STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;

    if (work->whisker != NULL && work->johnny != NULL)
        work->stopped = FALSE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, =gPlayer
	add r0, r4, #0x300
	ldr r2, [r1, #0]
	ldrsh r3, [r0, #0xdc]
	add r0, r2, #0x600
	strh r3, [r0, #0x82]
	ldr r0, [r1, #0]
	ldr r1, [r0, #0x5e4]
	blx r1
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl BossHelpers__Player__UnlockControl
	bl Boss7__CheckRivalBattle
	cmp r0, #0
	beq _0215FF1C
	ldr r0, =gPlayer
	ldr r1, [r0, #0]
	ldr r0, [r1, #0x18]
	orr r0, r0, #2
	str r0, [r1, #0x18]
_0215FF1C:
	ldr r1, [r4, #0x370]
	cmp r1, #0
	movne r0, #0x1000
	strne r0, [r1, #0xb64]
	ldr r1, [r4, #0x374]
	cmp r1, #0
	movne r0, #0x1000
	strne r0, [r1, #0xb0c]
	bl DisableObjectManagerFlag2
	ldr r2, [r4, #0x370]
	cmp r2, #0
	beq _0215FF78
	ldr r0, [r2, #0x18]
	mov r1, #0x78
	bic r0, r0, #0x20
	str r0, [r2, #0x18]
	ldr r2, [r4, #0x370]
	ldr r0, [r2, #0x1c]
	bic r0, r0, #0x2000
	str r0, [r2, #0x1c]
	ldr r0, [r4, #0x370]
	add r0, r0, #0x300
	strh r1, [r0, #0x50]
_0215FF78:
	ldr r2, [r4, #0x374]
	cmp r2, #0
	beq _0215FFB0
	ldr r0, [r2, #0x18]
	mov r1, #0x78
	bic r0, r0, #0x20
	str r0, [r2, #0x18]
	ldr r2, [r4, #0x374]
	ldr r0, [r2, #0x1c]
	bic r0, r0, #0x2000
	str r0, [r2, #0x1c]
	ldr r0, [r4, #0x374]
	add r0, r0, #0x300
	strh r1, [r0, #0x50]
_0215FFB0:
	ldr r0, [r4, #0x18]
	bic r0, r0, #0x20
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x370]
	cmp r0, #0
	ldrne r0, [r4, #0x374]
	cmpne r0, #0
	movne r0, #0
	strne r0, [r4, #0x3e8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Whether the player is out of the fight.
NONMATCH_FUNC BOOL Boss7Stage__Func_215FFDC(Boss7Stage *work)
{
#ifdef NON_MATCHING
    return work->stopped;
#else
    // clang-format off
	ldr r0, [r0, #0x3e8]
	bx lr
// clang-format on
#endif
}

// Sets the arena's bounds for the screen the 3D picture is on.
NONMATCH_FUNC void Boss7Stage__SetArenaBounds(Boss7Stage *work)
{
#ifdef NON_MATCHING
    if (SwapBuffer3D_GetPrimaryScreen() != 0)
    {
        BossArena__SetBoundsY(0x20, 0x20);
        BossArena__SetBoundsX(0, 0);
    }
    else
    {
        BossArena__SetBoundsY(0, 0x20);
        BossArena__SetBoundsX(0, -0x100);
    }
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl SwapBuffer3D_GetPrimaryScreen
	cmp r0, #0
	beq _02160010
	mov r0, #0x20
	mov r1, r0
	bl BossArena__SetBoundsY
	mov r0, #0
	mov r1, r0
	bl BossArena__SetBoundsX
	ldmia sp!, {r3, pc}
_02160010:
	mov r0, #0
	mov r1, #0x20
	bl BossArena__SetBoundsY
	mov r0, #0
	sub r1, r0, #0x100
	bl BossArena__SetBoundsX
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Darkens the background's colours as much as the lights are dimmed, and queues them.
NONMATCH_FUNC void Boss7Stage__Func_216002C(Boss7Stage *work, GXRgb *colors)
{
#ifdef NON_MATCHING
    DarkenColors(colors, colors + 0x100, 0x100, MATH_ABS(work->lights.brightness));
    DC_StoreRange(colors + 0x100, 0x100 * sizeof(GXRgb));
    QueueUncompressedPalette(colors + 0x100, 0x100, PALETTE_MODE_SPRITE, VRAMSystem__VRAM_PALETTE_BG[0]);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	add r0, r0, #0x300
	ldrsh r2, [r0, #0xd8]
	mov r4, r1
	mov r0, r4
	cmp r2, #0
	rsblt r2, r2, #0
	and r3, r2, #0xff
	add r1, r4, #0x200
	mov r2, #0x100
	bl DarkenColors
	add r0, r4, #0x200
	mov r1, #0x200
	bl DC_StoreRange
	ldr r1, =VRAMSystem__VRAM_PALETTE_BG
	add r0, r4, #0x200
	ldr r3, [r1, #0]
	mov r1, #0x100
	mov r2, #0
	bl QueueUncompressedPalette
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// How many saws the health of the two bosses calls for.
NONMATCH_FUNC u32 Boss7Stage__GetSawCount(Boss7Stage *work)
{
#ifdef NON_MATCHING
    s32 whiskerHealth = work->whisker != NULL ? work->whisker->health : 0;
    s32 johnnyHealth  = work->johnny != NULL ? work->johnny->health : 0;
    u32 count; // left unset for any other difficulty, as in the original
    u16 i;

    switch (gameState.difficulty)
    {
        case DIFFICULTY_EASY:
            count = 1;
            break;

        case DIFFICULTY_NORMAL:
            count = 2;
            break;
    }

    if (gameState.gameMode == GAMEMODE_MISSION && gameState.missionType == MISSION_TYPE_BOSS_REMATCH)
    {
        for (i = 0; i < count; i++)
        {
            if (Boss7__rematchSawHealth[i] < whiskerHealth && Boss7__rematchSawHealth[i] < johnnyHealth)
                return i;
        }
    }
    else
    {
        for (i = 0; i < count; i++)
        {
            if (boss7Stage__sawHealth[i] < whiskerHealth && boss7Stage__sawHealth[i] < johnnyHealth)
                return i;
        }
    }
    return i;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r2, [r0, #0x370]
	ldr r3, [r0, #0x374]
	cmp r2, #0
	addne r0, r2, #0x300
	ldrnesh r2, [r0, #0xd2]
	moveq r2, #0
	cmp r3, #0
	addne r0, r3, #0x300
	ldrnesh r3, [r0, #0xd2]
	ldr r0, =gameState
	ldr r0, [r0, #0x18]
	moveq r3, #0
	cmp r0, #0
	beq _021600CC
	cmp r0, #1
	moveq r1, #2
	b _021600D0
_021600CC:
	mov r1, #1
_021600D0:
	ldr r0, =gameState
	ldr ip, [r0, #0x14]
	cmp ip, #3
	ldreq r0, [r0, #0x70]
	cmpeq r0, #0xf
	mov r0, #0
	bne _02160124
	cmp r1, #0
	ldmlsia sp!, {r3, pc}
	ldr lr, =Boss7__rematchSawHealth
_021600F8:
	mov ip, r0, lsl #1
	ldrh ip, [lr, ip]
	cmp ip, r2
	cmplt ip, r3
	ldmltia sp!, {r3, pc}
	add r0, r0, #1
	mov r0, r0, lsl #0x10
	cmp r1, r0, lsr #16
	mov r0, r0, lsr #0x10
	bhi _021600F8
	ldmia sp!, {r3, pc}
_02160124:
	cmp r1, #0
	ldmlsia sp!, {r3, pc}
	ldr lr, =boss7Stage__sawHealth
_02160130:
	mov ip, r0, lsl #1
	ldrh ip, [lr, ip]
	cmp ip, r2
	cmplt ip, r3
	ldmltia sp!, {r3, pc}
	add r0, r0, #1
	mov r0, r0, lsl #0x10
	cmp r1, r0, lsr #16
	mov r0, r0, lsr #0x10
	bhi _02160130
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Whether a saw has bounced off the walls often enough.
NONMATCH_FUNC BOOL Boss7Stage__CheckSawsBouncedEnough(Boss7Stage *work)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < 2; i++)
    {
        if (work->saws[i] != NULL && work->saws[i]->bounceCount >= 10)
            return TRUE;
    }
    return FALSE;
#else
    // clang-format off
	mov r2, #0
_0216016C:
	add r1, r0, r2, lsl #2
	ldr r1, [r1, #0x384]
	cmp r1, #0
	beq _0216018C
	ldr r1, [r1, #0x37c]
	cmp r1, #0xa
	movhs r0, #1
	bxhs lr
_0216018C:
	add r2, r2, #1
	cmp r2, #2
	blt _0216016C
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Whether every saw has shrunk away.
NONMATCH_FUNC BOOL Boss7Stage__CheckSawsFinished(Boss7Stage *work)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < 2; i++)
    {
        if (work->saws[i] != NULL && !work->saws[i]->finished)
            return FALSE;
    }
    return TRUE;
#else
    // clang-format off
	mov r2, #0
_021601A4:
	add r1, r0, r2, lsl #2
	ldr r1, [r1, #0x384]
	cmp r1, #0
	beq _021601C4
	ldr r1, [r1, #0x374]
	cmp r1, #0
	moveq r0, #0
	bxeq lr
_021601C4:
	add r2, r2, #1
	cmp r2, #2
	blt _021601A4
	mov r0, #1
	bx lr
// clang-format on
#endif
}

// Makes the saws for the count, from the place whose turn it is and the next one.
NONMATCH_FUNC void Boss7Stage__SpawnSaw(Boss7Stage *work)
{
#ifdef NON_MATCHING
    switch (work->sawCount)
    {
        case 0:
            break;

        case 1:
            work->saws[0] = (Boss7Saw *)GameObject__SpawnObject(MAPOBJECT_312, boss7Stage__sawPlaces[work->sawPlace][0], boss7Stage__sawPlaces[work->sawPlace][1], 0, 0, 0, 0, 0, 0);
            work->saws[0]->stage = work;
            break;

        case 2:
        {
            work->saws[0] = (Boss7Saw *)GameObject__SpawnObject(MAPOBJECT_312, boss7Stage__sawPlaces[work->sawPlace][0], boss7Stage__sawPlaces[work->sawPlace][1], 0, 0, 0, 0, 0, 0);
            work->saws[0]->stage = work;

            s32 next = work->sawPlace + 1;
            if (next >= 4)
                next = 0;

            work->saws[1]        = (Boss7Saw *)GameObject__SpawnObject(MAPOBJECT_312, boss7Stage__sawPlaces[next][0], boss7Stage__sawPlaces[next][1], 0, 0, 0, 0, 0, 1);
            work->saws[1]->stage = work;
            break;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x14
	mov r4, r0
	ldr r0, [r4, #0x3f0]
	cmp r0, #0
	addeq sp, sp, #0x14
	ldmeqia sp!, {r3, r4, pc}
	cmp r0, #1
	beq _0216020C
	cmp r0, #2
	beq _02160250
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, pc}
_0216020C:
	ldr r2, [r4, #0x3f4]
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	str r3, [sp, #0xc]
	ldr r1, =boss7Stage__sawPlaces
	str r3, [sp, #0x10]
	ldr r0, =boss7Stage__sawPlaces+4
	ldr r1, [r1, r2, lsl #3]
	ldr r2, [r0, r2, lsl #3]
	mov r0, #0x138
	bl GameObject__SpawnObject
	str r0, [r4, #0x384]
	add sp, sp, #0x14
	str r4, [r0, #0x364]
	ldmia sp!, {r3, r4, pc}
_02160250:
	ldr r2, [r4, #0x3f4]
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	str r3, [sp, #0xc]
	ldr r1, =boss7Stage__sawPlaces
	str r3, [sp, #0x10]
	ldr r0, =boss7Stage__sawPlaces+4
	ldr r1, [r1, r2, lsl #3]
	ldr r2, [r0, r2, lsl #3]
	mov r0, #0x138
	bl GameObject__SpawnObject
	str r0, [r4, #0x384]
	str r4, [r0, #0x364]
	ldr r0, [r4, #0x3f4]
	mov r3, #0
	add r2, r0, #1
	str r3, [sp]
	str r3, [sp, #4]
	str r3, [sp, #8]
	cmp r2, #4
	str r3, [sp, #0xc]
	mov r0, #1
	str r0, [sp, #0x10]
	ldr r1, =boss7Stage__sawPlaces
	movge r2, #0
	ldr r0, =boss7Stage__sawPlaces+4
	ldr r1, [r1, r2, lsl #3]
	ldr r2, [r0, r2, lsl #3]
	mov r0, #0x138
	bl GameObject__SpawnObject
	str r0, [r4, #0x388]
	str r4, [r0, #0x364]
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Asks the saws to shrink away.
NONMATCH_FUNC void Boss7Stage__StopSaws(Boss7Stage *work)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < 2; i++)
    {
        if (work->saws[i] != NULL)
            work->saws[i]->stopRequest = TRUE;
    }
#else
    // clang-format off
	mov r3, #0
	mov r1, #1
_021602F0:
	add r2, r0, r3, lsl #2
	ldr r2, [r2, #0x384]
	add r3, r3, #1
	cmp r2, #0
	strne r1, [r2, #0x370]
	cmp r3, #2
	blt _021602F0
	bx lr
// clang-format on
#endif
}

// Takes the saws away at once.
NONMATCH_FUNC void Boss7Stage__DestroySaws(Boss7Stage *work)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < 2; i++)
    {
        if (work->saws[i] != NULL)
        {
            work->saws[i]->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROYED;
            work->saws[i] = NULL;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov lr, #0
	mov r1, lr
_0216031C:
	add ip, r0, lr, lsl #2
	ldr r3, [ip, #0x384]
	cmp r3, #0
	beq _0216033C
	ldr r2, [r3, #0x18]
	orr r2, r2, #4
	str r2, [r3, #0x18]
	str r1, [ip, #0x384]
_0216033C:
	add lr, lr, #1
	cmp lr, #2
	blt _0216031C
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Keeps the saws from hitting anything.
NONMATCH_FUNC void Boss7Stage__Func_216034C(Boss7Stage *work)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < 2; i++)
    {
        if (work->saws[i] != NULL)
            work->saws[i]->gameWork.objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    }
#else
    // clang-format off
	mov r3, #0
_02160350:
	add r1, r0, r3, lsl #2
	ldr r2, [r1, #0x384]
	add r3, r3, #1
	cmp r2, #0
	ldrne r1, [r2, #0x18]
	orrne r1, r1, #2
	strne r1, [r2, #0x18]
	cmp r3, #2
	blt _02160350
	bx lr
// clang-format on
#endif
}

// Sends the saws there are on another run.
NONMATCH_FUNC void Boss7Stage__LaunchSaws(Boss7Stage *work)
{
#ifdef NON_MATCHING
    switch (work->sawCount)
    {
        case 0:
            break;

        case 1:
            Boss7Saw__Action_Launch(work->saws[0], boss7Stage__sawPlaces[work->sawPlace][0], boss7Stage__sawPlaces[work->sawPlace][1]);
            break;

        case 2:
        {
            Boss7Saw *second = work->saws[1];
            Boss7Saw__Action_Launch(work->saws[0], boss7Stage__sawPlaces[work->sawPlace][0], boss7Stage__sawPlaces[work->sawPlace][1]);

            s32 next = work->sawPlace + 1;
            if (next >= 4)
                next = 0;

            Boss7Saw__Action_Launch(second, boss7Stage__sawPlaces[next][0], boss7Stage__sawPlaces[next][1]);
            break;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r0, [r4, #0x3f0]
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	cmp r0, #1
	beq _021603A0
	cmp r0, #2
	beq _021603C0
	ldmia sp!, {r3, r4, r5, pc}
_021603A0:
	ldr r3, [r4, #0x3f4]
	ldr r1, =boss7Stage__sawPlaces
	ldr r2, =boss7Stage__sawPlaces+4
	ldr r0, [r4, #0x384]
	ldr r1, [r1, r3, lsl #3]
	ldr r2, [r2, r3, lsl #3]
	bl Boss7Saw__Action_Launch
	ldmia sp!, {r3, r4, r5, pc}
_021603C0:
	ldr r3, [r4, #0x3f4]
	ldr r1, =boss7Stage__sawPlaces
	ldr r2, =boss7Stage__sawPlaces+4
	ldr r0, [r4, #0x384]
	ldr r1, [r1, r3, lsl #3]
	ldr r2, [r2, r3, lsl #3]
	ldr r5, [r4, #0x388]
	bl Boss7Saw__Action_Launch
	ldr r0, [r4, #0x3f4]
	ldr r1, =boss7Stage__sawPlaces
	add r2, r0, #1
	cmp r2, #4
	movge r2, #0
	ldr r0, =boss7Stage__sawPlaces+4
	ldr r1, [r1, r2, lsl #3]
	ldr r2, [r0, r2, lsl #3]
	mov r0, r5
	bl Boss7Saw__Action_Launch
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Runs the saws: more of them as the bosses weaken, and a new run when the last one is over.
NONMATCH_FUNC void Boss7Stage__HandleSaws(Boss7Stage *work)
{
#ifdef NON_MATCHING
    u32 count = work->sawCount;

    if (count != Boss7Stage__GetSawCount(work))
    {
        if (work->sawsActive)
        {
            if (Boss7Stage__CheckSawsBouncedEnough(work))
                Boss7Stage__StopSaws(work);
            if (Boss7Stage__CheckSawsFinished(work))
                work->sawsActive = FALSE;
        }
        else
        {
            work->sawCount = Boss7Stage__GetSawCount(work);
            Boss7Stage__DestroySaws(work);
            Boss7Stage__SpawnSaw(work);
            work->sawsActive = TRUE;
        }
    }
    else if (count != 0)
    {
        if (work->sawsActive)
        {
            if (Boss7Stage__CheckSawsBouncedEnough(work))
                Boss7Stage__StopSaws(work);
            if (Boss7Stage__CheckSawsFinished(work))
                work->sawsActive = FALSE;
        }
        else
        {
            work->sawPlace++;
            if ((s32)work->sawPlace >= 4)
                work->sawPlace = 0;

            Boss7Stage__LaunchSaws(work);
            work->sawsActive = TRUE;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r5, [r4, #0x3f0]
	bl Boss7Stage__GetSawCount
	cmp r5, r0
	beq _0216048C
	ldr r0, [r4, #0x3f8]
	cmp r0, #0
	mov r0, r4
	beq _02160468
	bl Boss7Stage__CheckSawsBouncedEnough
	cmp r0, #0
	beq _02160450
	mov r0, r4
	bl Boss7Stage__StopSaws
_02160450:
	mov r0, r4
	bl Boss7Stage__CheckSawsFinished
	cmp r0, #0
	movne r0, #0
	strne r0, [r4, #0x3f8]
	ldmia sp!, {r3, r4, r5, pc}
_02160468:
	bl Boss7Stage__GetSawCount
	str r0, [r4, #0x3f0]
	mov r0, r4
	bl Boss7Stage__DestroySaws
	mov r0, r4
	bl Boss7Stage__SpawnSaw
	mov r0, #1
	str r0, [r4, #0x3f8]
	ldmia sp!, {r3, r4, r5, pc}
_0216048C:
	cmp r5, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x3f8]
	cmp r0, #0
	beq _021604D0
	mov r0, r4
	bl Boss7Stage__CheckSawsBouncedEnough
	cmp r0, #0
	beq _021604B8
	mov r0, r4
	bl Boss7Stage__StopSaws
_021604B8:
	mov r0, r4
	bl Boss7Stage__CheckSawsFinished
	cmp r0, #0
	movne r0, #0
	strne r0, [r4, #0x3f8]
	ldmia sp!, {r3, r4, r5, pc}
_021604D0:
	ldr r0, [r4, #0x3f4]
	add r0, r0, #1
	str r0, [r4, #0x3f4]
	cmp r0, #4
	movge r0, #0
	strge r0, [r4, #0x3f4]
	mov r0, r4
	bl Boss7Stage__LaunchSaws
	mov r0, #1
	str r0, [r4, #0x3f8]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Draws the arena where the stage is.
NONMATCH_FUNC void Boss7Stage__DrawStage(Boss7Stage *work)
{
#ifdef NON_MATCHING
    work->aniStage.work.translation = work->gameWork.objWork.position;
    work->aniStage.work.translation.y = -work->aniStage.work.translation.y;
    AnimatorMDL__Draw(&work->aniStage);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	add ip, r0, #0x400
	add r0, r0, #0x44
	add r3, ip, #0x48
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [ip, #0x4c]
	mov r0, ip
	rsb r1, r1, #0
	str r1, [ip, #0x4c]
	bl AnimatorMDL__Draw
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}
