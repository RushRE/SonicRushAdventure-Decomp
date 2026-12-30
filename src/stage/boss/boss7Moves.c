#include <stage/boss/boss7.h>
#include <game/stage/gameSystem.h>

// --------------------
// CONSTANTS
// --------------------

// the computer presses buttons as a player would
#define BOSS7_AI_HIP_ATTACK        (PAD_BUTTON_B | PAD_KEY_UP)
#define BOSS7_AI_RUN_FRAMES        0x78
#define BOSS7_AI_JUMP_HOLD_FRAMES  0x1E
#define BOSS7_AI_SPIN_FRAMES       0x1E
#define BOSS7_AI_FLAME_FRAMES      0xF0
#define BOSS7_AI_FLAME_HIGH_FRAMES 0x168

// --------------------
// VARIABLES
// --------------------

extern s32 Boss7__playerRanges[]; // how near each attack wants to be to the player

// --------------------
// FUNCTION DECLS
// --------------------

static BOOL Boss7Whisker__ApproachPlayer(Boss7Whisker *work, s32 range);
static void Boss7Whisker__AI_Wait(Boss7Whisker *work);
static void Boss7Whisker__AI_Approach(Boss7Whisker *work);
static void Boss7Whisker__AI_Jump(Boss7Whisker *work);
static void Boss7Whisker__AI_JumpFall(Boss7Whisker *work);
static void Boss7Whisker__AI_DropDown(Boss7Whisker *work);
static void Boss7Whisker__AI_DropDownFall(Boss7Whisker *work);
static void Boss7Whisker__AI_LeapToTarget(Boss7Whisker *work);
static void Boss7Whisker__AI_StartSpin(Boss7Whisker *work);
static void Boss7Whisker__AI_Spin(Boss7Whisker *work);
static void Boss7Whisker__AI_EndSpin(Boss7Whisker *work);
static void Boss7Whisker__AI_Slam(Boss7Whisker *work);
static void Boss7Whisker__AI_StartSit(Boss7Whisker *work);
static void Boss7Whisker__AI_HoldSit(Boss7Whisker *work);
static void Boss7Whisker__AI_EndHipAttack(Boss7Whisker *work);
static void Boss7Whisker__AI_FlameWait(Boss7Whisker *work);
static void Boss7Whisker__AI_Flame(Boss7Whisker *work);
static void Boss7Whisker__AI_FlameEnd(Boss7Whisker *work);
static void Boss7Whisker__AI_FlameHighWait(Boss7Whisker *work);
static void Boss7Whisker__AI_FlameHigh(Boss7Whisker *work);
static void Boss7Whisker__AI_FlameHighEnd(Boss7Whisker *work);
static void Boss7Whisker__AI_Rocket(Boss7Whisker *work);
static void Boss7Whisker__AI_RocketEnd(Boss7Whisker *work);
static void Boss7Whisker__AI_Rockets(Boss7Whisker *work);
static void Boss7Whisker__AI_RocketsEnd(Boss7Whisker *work);
static void Boss7Whisker__AI_TeamAttack(Boss7Whisker *work);
static BOOL Boss7Johnny__ApproachPlayer(Boss7Johnny *work, s32 range);
static void Boss7Johnny__AI_Wait(Boss7Johnny *work);
static void Boss7Johnny__AI_Approach(Boss7Johnny *work);
static void Boss7Johnny__AI_Jump(Boss7Johnny *work);
static void Boss7Johnny__AI_JumpFall(Boss7Johnny *work);
static void Boss7Johnny__AI_DropDown(Boss7Johnny *work);
static void Boss7Johnny__AI_DropDownFall(Boss7Johnny *work);
static void Boss7Johnny__AI_Dive(Boss7Johnny *work);
static void Boss7Johnny__AI_StartSit(Boss7Johnny *work);
static void Boss7Johnny__AI_Sit(Boss7Johnny *work);
static void Boss7Johnny__AI_DiveEnd(Boss7Johnny *work);
static void Boss7Johnny__AI_DiveHover(Boss7Johnny *work);
static void Boss7Johnny__AI_Hovering(Boss7Johnny *work);
static void Boss7Johnny__AI_TeamThrown(Boss7Johnny *work);
static void Boss7Johnny__AI_TeamLand(Boss7Johnny *work);
static void Boss7Johnny__AI_StartTeamSit(Boss7Johnny *work);
static void Boss7Johnny__AI_TeamSit(Boss7Johnny *work);
static void Boss7Johnny__AI_TeamEnd(Boss7Johnny *work);

// --------------------
// FUNCTIONS
// --------------------

// Walks toward the player while it is farther than the range, and a little after.
NONMATCH_FUNC BOOL Boss7Whisker__ApproachPlayer(Boss7Whisker *work, s32 range)
{
#ifdef NON_MATCHING
    if (MATH_ABS(gPlayer->objWork.position.x - work->gameWork.objWork.position.x) <= Boss7__playerRanges[range])
    {
        if (work->aiApproachTimer == 0)
            return FALSE;

        work->aiApproachTimer--;
    }

    if (gPlayer->objWork.position.x > work->gameWork.objWork.position.x)
        work->aiButtons |= PAD_KEY_RIGHT;
    else
        work->aiButtons |= PAD_KEY_LEFT;

    return TRUE;
#else
    // clang-format off
	ldr r2, =gPlayer
	ldr r3, [r0, #0x44]
	ldr r2, [r2, #0]
	ldr r2, [r2, #0x44]
	subs r3, r2, r3
	ldr r2, =Boss7__playerRanges
	rsbmi r3, r3, #0
	ldr r1, [r2, r1, lsl #2]
	cmp r3, r1
	bgt _02166D2C
	add r1, r0, #0x300
	ldrh r2, [r1, #0xee]
	cmp r2, #0
	subne r2, r2, #1
	strneh r2, [r1, #0xee]
	bne _02166D2C
	mov r0, #0
	bx lr
_02166D2C:
	ldr r1, =gPlayer
	ldr r2, [r0, #0x44]
	ldr r1, [r1, #0]
	add r0, r0, #0x300
	ldr r1, [r1, #0x44]
	cmp r1, r2
	ldrgth r1, [r0, #0xd0]
	orrgt r1, r1, #0x10
	ldrleh r1, [r0, #0xd0]
	orrle r1, r1, #0x20
	strh r1, [r0, #0xd0]
	mov r0, #1
	bx lr
// clang-format on
#endif
}

// The computer starts: a first wait.
NONMATCH_FUNC void Boss7Whisker__State2_2166D68(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiTimer = Boss7Stage__WhiskerFunc_215EA68(work);
    work->aiState = Boss7Whisker__AI_Wait;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__WhiskerFunc_215EA68
	add r1, r4, #0x300
	ldr r2, =Boss7Whisker__AI_Wait
	strh r0, [r1, #0xe4]
	str r2, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Turns to face the player, then picks what to do once the wait is over.
NONMATCH_FUNC void Boss7Whisker__AI_Wait(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (work->stage->introActive)
        return;

    if (gPlayer->objWork.position.x > work->gameWork.objWork.position.x && (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) == 0 && !Boss7Stage__WhiskerFunc_215E448(work))
        work->aiButtons |= PAD_KEY_RIGHT;
    else if (gPlayer->objWork.position.x < work->gameWork.objWork.position.x && (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0 && !Boss7Stage__WhiskerFunc_215E448(work))
        work->aiButtons |= PAD_KEY_LEFT;

    if (work->aiTimer != 0)
        work->aiTimer--;
    else
        Boss7Stage__WhiskerFunc_215E298(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x370]
	ldr r1, [r1, #0x3e0]
	cmp r1, #0
	ldmneia sp!, {r4, pc}
	ldr r1, =gPlayer
	ldr r2, [r4, #0x44]
	ldr r1, [r1, #0]
	ldr r1, [r1, #0x44]
	cmp r1, r2
	ble _02166DE8
	ldr r1, [r4, #0x20]
	tst r1, #1
	bne _02166DE8
	bl Boss7Stage__WhiskerFunc_215E448
	cmp r0, #0
	bne _02166DE8
	add r0, r4, #0x300
	ldrh r1, [r0, #0xd0]
	orr r1, r1, #0x10
	strh r1, [r0, #0xd0]
	b _02166E2C
_02166DE8:
	ldr r0, =gPlayer
	ldr r1, [r4, #0x44]
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x44]
	cmp r0, r1
	bge _02166E2C
	ldr r0, [r4, #0x20]
	tst r0, #1
	beq _02166E2C
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E448
	cmp r0, #0
	bne _02166E2C
	add r0, r4, #0x300
	ldrh r1, [r0, #0xd0]
	orr r1, r1, #0x20
	strh r1, [r0, #0xd0]
_02166E2C:
	add r0, r4, #0x300
	ldrh r1, [r0, #0xe4]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe4]
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E298
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Runs at the player.
NONMATCH_FUNC void Boss7Whisker__Action_2166E54(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiTimer = BOSS7_AI_RUN_FRAMES;
    Boss7Stage__WhiskerFunc_215EB94(work);
    work->aiState = Boss7Whisker__AI_Approach;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	mov r2, #0x78
	strh r2, [r1, #0xe4]
	bl Boss7Stage__WhiskerFunc_215EB94
	ldr r0, =Boss7Whisker__AI_Approach
	str r0, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Runs until it is there, turns away from the player, or the time is up.
NONMATCH_FUNC void Boss7Whisker__AI_Approach(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (!Boss7Whisker__ApproachPlayer(work, work->aiRange))
        work->aiTimer = 0;

    if ((work->aiButtons & PAD_KEY_RIGHT) != 0 && work->gameWork.objWork.velocity.x < 0)
        work->aiTimer = 0;
    else if ((work->aiButtons & PAD_KEY_LEFT) != 0 && work->gameWork.objWork.velocity.x > 0)
        work->aiTimer = 0;

    if (work->aiTimer != 0)
        work->aiTimer--;
    else
        Boss7Stage__WhiskerFunc_215E298(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x3f0]
	bl Boss7Whisker__ApproachPlayer
	cmp r0, #0
	addeq r0, r4, #0x300
	moveq r1, #0
	streqh r1, [r0, #0xe4]
	add r0, r4, #0x300
	ldrh r2, [r0, #0xd0]
	tst r2, #0x10
	beq _02166EC0
	ldr r1, [r4, #0x98]
	cmp r1, #0
	movlt r1, #0
	strlth r1, [r0, #0xe4]
	blt _02166EDC
_02166EC0:
	tst r2, #0x20
	beq _02166EDC
	ldr r0, [r4, #0x98]
	cmp r0, #0
	addgt r0, r4, #0x300
	movgt r1, #0
	strgth r1, [r0, #0xe4]
_02166EDC:
	add r0, r4, #0x300
	ldrh r1, [r0, #0xe4]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe4]
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E298
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Jumps at the player.
NONMATCH_FUNC void Boss7Whisker__Action_2166F00(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiButtons |= PAD_BUTTON_B;
    Boss7Stage__WhiskerFunc_215EB94(work);
    work->aiState = Boss7Whisker__AI_Jump;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	ldrh r2, [r1, #0xd0]
	orr r2, r2, #2
	strh r2, [r1, #0xd0]
	bl Boss7Stage__WhiskerFunc_215EB94
	ldr r0, =Boss7Whisker__AI_Jump
	str r0, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Holds the jump while the player is higher up.
NONMATCH_FUNC void Boss7Whisker__AI_Jump(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (gPlayer->objWork.position.y < work->gameWork.objWork.position.y)
        work->aiButtons |= PAD_BUTTON_B;

    Boss7Whisker__ApproachPlayer(work, work->aiRange);

    if (work->gameWork.objWork.velocity.y <= 0 && Boss7Stage__WhiskerFunc_215E460(work))
        return;

    work->aiState = Boss7Whisker__AI_JumpFall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =gPlayer
	mov r4, r0
	ldr r1, [r1, #0]
	ldr r0, [r4, #0x48]
	ldr r1, [r1, #0x48]
	cmp r1, r0
	bge _02166F5C
	add r0, r4, #0x300
	ldrh r1, [r0, #0xd0]
	orr r1, r1, #2
	strh r1, [r0, #0xd0]
_02166F5C:
	ldr r1, [r4, #0x3f0]
	mov r0, r4
	bl Boss7Whisker__ApproachPlayer
	ldr r0, [r4, #0x9c]
	cmp r0, #0
	bgt _02166F84
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E460
	cmp r0, #0
	ldmneia sp!, {r4, pc}
_02166F84:
	ldr r0, =Boss7Whisker__AI_JumpFall
	str r0, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Waits to land.
NONMATCH_FUNC void Boss7Whisker__AI_JumpFall(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) == 0)
        return;

    if (!Boss7Stage__WhiskerFunc_215E460(work))
        Boss7Stage__WhiskerFunc_215E298(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x1c]
	tst r1, #1
	ldmeqia sp!, {r4, pc}
	bl Boss7Stage__WhiskerFunc_215E460
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E298
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Drops through the floor after the player.
NONMATCH_FUNC void Boss7Whisker__Action_2166FC4(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiButtons |= PAD_BUTTON_B | PAD_KEY_DOWN;
    work->aiJumpTimer = BOSS7_AI_JUMP_HOLD_FRAMES;
    Boss7Stage__WhiskerFunc_215EB94(work);
    work->aiState = Boss7Whisker__AI_DropDown;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	ldrh r3, [r1, #0xd0]
	mov r2, #0x1e
	orr r3, r3, #0x82
	strh r3, [r1, #0xd0]
	strh r2, [r1, #0xe6]
	bl Boss7Stage__WhiskerFunc_215EB94
	ldr r0, =Boss7Whisker__AI_DropDown
	str r0, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Keeps the button for a while, so the other floor does not catch it.
NONMATCH_FUNC void Boss7Whisker__AI_DropDown(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__ApproachPlayer(work, work->aiRange);

    if (work->aiJumpTimer != 0)
    {
        work->aiJumpTimer--;
        work->aiButtons |= PAD_BUTTON_B;
    }

    if (work->gameWork.objWork.velocity.y <= 0 && Boss7Stage__WhiskerFunc_215E460(work))
        return;

    work->aiState = Boss7Whisker__AI_DropDownFall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x3f0]
	bl Boss7Whisker__ApproachPlayer
	add r0, r4, #0x300
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	beq _0216702C
	sub r1, r1, #1
	strh r1, [r0, #0xe6]
	ldrh r1, [r0, #0xd0]
	orr r1, r1, #2
	strh r1, [r0, #0xd0]
_0216702C:
	ldr r0, [r4, #0x9c]
	cmp r0, #0
	bgt _02167048
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E460
	cmp r0, #0
	ldmneia sp!, {r4, pc}
_02167048:
	ldr r0, =Boss7Whisker__AI_DropDownFall
	str r0, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Waits to land.
NONMATCH_FUNC void Boss7Whisker__AI_DropDownFall(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (work->aiJumpTimer != 0)
    {
        work->aiJumpTimer--;
        work->aiButtons |= PAD_BUTTON_B;
    }

    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) == 0)
        return;

    if (!Boss7Stage__WhiskerFunc_215E460(work))
        Boss7Stage__WhiskerFunc_215E298(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x300
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	beq _02167084
	sub r1, r1, #1
	strh r1, [r0, #0xe6]
	ldrh r1, [r0, #0xd0]
	orr r1, r1, #2
	strh r1, [r0, #0xd0]
_02167084:
	ldr r0, [r4, #0x1c]
	tst r0, #1
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E460
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E298
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Hip attacks the player.
NONMATCH_FUNC void Boss7Whisker__Action_21670AC(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiButtons |= BOSS7_AI_HIP_ATTACK;
    work->aiState = Boss7Whisker__AI_LeapToTarget;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r3, [r1, #0xd0]
	ldr r2, =Boss7Whisker__AI_LeapToTarget
	orr r3, r3, #0x42
	strh r3, [r1, #0xd0]
	str r2, [r0, #0x3c8]
	bx lr
// clang-format on
#endif
}

// Holds the leap until it is past the point, against a wall or landed.
NONMATCH_FUNC void Boss7Whisker__AI_LeapToTarget(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiButtons |= BOSS7_AI_HIP_ATTACK;

    if (work->gameWork.objWork.velocity.x < 0)
    {
        if (work->gameWork.objWork.position.x <= work->targetPos.x)
            work->aiState = Boss7Whisker__AI_StartSpin;
    }
    else if (work->gameWork.objWork.velocity.x > 0)
    {
        if (work->gameWork.objWork.position.x >= work->targetPos.x)
            work->aiState = Boss7Whisker__AI_StartSpin;
    }
    else
    {
        if ((work->gameWork.objWork.moveFlag & (STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL | STAGE_TASK_MOVE_FLAG_TOUCHING_RWALL)) != 0)
        {
            work->aiState = Boss7Whisker__AI_StartSpin;
            return;
        }

        if (work->gameWork.objWork.velocity.y > 0 && work->gameWork.objWork.position.y >= gPlayer->objWork.position.y)
        {
            work->aiState = Boss7Whisker__AI_StartSpin;
            return;
        }

        if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0 && (work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS) != 0)
            work->aiState = Boss7Whisker__AI_StartSpin;
    }
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r2, [r1, #0xd0]
	orr r2, r2, #0x42
	strh r2, [r1, #0xd0]
	ldr r1, [r0, #0x98]
	cmp r1, #0
	bge _02167100
	ldr r2, [r0, #0x44]
	ldr r1, [r0, #0x3d8]
	cmp r2, r1
	ldrle r1, =Boss7Whisker__AI_StartSpin
	strle r1, [r0, #0x3c8]
	bx lr
_02167100:
	ble _0216711C
	ldr r2, [r0, #0x44]
	ldr r1, [r0, #0x3d8]
	cmp r2, r1
	ldrge r1, =Boss7Whisker__AI_StartSpin
	strge r1, [r0, #0x3c8]
	bx lr
_0216711C:
	ldr r3, [r0, #0x1c]
	tst r3, #0xc
	ldrne r1, =Boss7Whisker__AI_StartSpin
	strne r1, [r0, #0x3c8]
	bxne lr
	ldr r1, [r0, #0x9c]
	cmp r1, #0
	ble _0216715C
	ldr r1, =gPlayer
	ldr r2, [r0, #0x48]
	ldr r1, [r1, #0]
	ldr r1, [r1, #0x48]
	cmp r2, r1
	ldrge r1, =Boss7Whisker__AI_StartSpin
	strge r1, [r0, #0x3c8]
	bxge lr
_0216715C:
	tst r3, #1
	bxeq lr
	tst r3, #0x1000
	ldrne r1, =Boss7Whisker__AI_StartSpin
	strne r1, [r0, #0x3c8]
	bx lr
// clang-format on
#endif
}

// Holds up, to spin in the air.
NONMATCH_FUNC void Boss7Whisker__AI_StartSpin(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiButtons |= PAD_KEY_UP;
    work->aiGuardTimer = BOSS7_AI_SPIN_FRAMES;
    work->aiState = Boss7Whisker__AI_Spin;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh ip, [r1, #0xd0]
	mov r3, #0x1e
	ldr r2, =Boss7Whisker__AI_Spin
	orr ip, ip, #0x40
	strh ip, [r1, #0xd0]
	strh r3, [r1, #0xe8]
	str r2, [r0, #0x3c8]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__AI_Spin(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiButtons |= PAD_KEY_UP;

    if (work->aiGuardTimer != 0)
        work->aiGuardTimer--;
    else
        work->aiState = Boss7Whisker__AI_EndSpin;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r2, [r1, #0xd0]
	orr r2, r2, #0x40
	strh r2, [r1, #0xd0]
	ldrh r2, [r1, #0xe8]
	cmp r2, #0
	subne r0, r2, #1
	strneh r0, [r1, #0xe8]
	ldreq r1, =Boss7Whisker__AI_EndSpin
	streq r1, [r0, #0x3c8]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__AI_EndSpin(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiState = Boss7Whisker__AI_Slam;
#else
    // clang-format off
	ldr r1, =Boss7Whisker__AI_Slam
	str r1, [r0, #0x3c8]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__AI_Slam(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiButtons |= PAD_BUTTON_B;

    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
        work->aiState = Boss7Whisker__AI_StartSit;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r2, [r1, #0xd0]
	orr r2, r2, #2
	strh r2, [r1, #0xd0]
	ldr r1, [r0, #0x1c]
	tst r1, #1
	ldrne r1, =Boss7Whisker__AI_StartSit
	strne r1, [r0, #0x3c8]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__AI_StartSit(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiButtons |= PAD_BUTTON_B;
    work->aiShotTimer = Boss7Stage__WhiskerFunc_215EA84(work);
    work->aiState = Boss7Whisker__AI_HoldSit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	ldrh r2, [r1, #0xd0]
	orr r2, r2, #2
	strh r2, [r1, #0xd0]
	bl Boss7Stage__WhiskerFunc_215EA84
	add r1, r4, #0x300
	ldr r2, =Boss7Whisker__AI_HoldSit
	strh r0, [r1, #0xea]
	str r2, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Keeps sitting where it landed.
NONMATCH_FUNC void Boss7Whisker__AI_HoldSit(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (work->aiShotTimer == 0)
    {
        work->aiState = Boss7Whisker__AI_EndHipAttack;
        return;
    }

    work->aiShotTimer--;
    work->aiButtons |= PAD_BUTTON_B;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r2, [r1, #0xea]
	cmp r2, #0
	ldreq r1, =Boss7Whisker__AI_EndHipAttack
	streq r1, [r0, #0x3c8]
	bxeq lr
	sub r0, r2, #1
	strh r0, [r1, #0xea]
	ldrh r0, [r1, #0xd0]
	orr r0, r0, #2
	strh r0, [r1, #0xd0]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__AI_EndHipAttack(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (!Boss7Stage__WhiskerFunc_215E484(work))
        Boss7Stage__WhiskerFunc_215E298(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__WhiskerFunc_215E484
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E298
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Breathes fire for a while.
NONMATCH_FUNC void Boss7Whisker__Action_2167294(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiFlameTimer = BOSS7_AI_FLAME_FRAMES;
    work->aiState = Boss7Whisker__AI_FlameWait;
#else
    // clang-format off
	add r1, r0, #0x300
	mov r3, #0xf0
	ldr r2, =Boss7Whisker__AI_FlameWait
	strh r3, [r1, #0xec]
	str r2, [r0, #0x3c8]
	bx lr
// clang-format on
#endif
}

// Waits until it can start.
NONMATCH_FUNC void Boss7Whisker__AI_FlameWait(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (!Boss7Stage__WhiskerFunc_215E40C(work))
        work->aiState = Boss7Whisker__AI_Flame;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__WhiskerFunc_215E40C
	cmp r0, #0
	ldreq r0, =Boss7Whisker__AI_Flame
	streq r0, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__AI_Flame(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (work->aiFlameTimer == 0)
    {
        work->aiState = Boss7Whisker__AI_FlameEnd;
        return;
    }

    work->aiFlameTimer--;
    work->aiButtons |= PAD_BUTTON_X;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r2, [r1, #0xec]
	cmp r2, #0
	ldreq r1, =Boss7Whisker__AI_FlameEnd
	streq r1, [r0, #0x3c8]
	bxeq lr
	sub r0, r2, #1
	strh r0, [r1, #0xec]
	ldrh r0, [r1, #0xd0]
	orr r0, r0, #0x400
	strh r0, [r1, #0xd0]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__AI_FlameEnd(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (!Boss7Stage__WhiskerFunc_215E4A8(work))
        Boss7Stage__WhiskerFunc_215E298(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__WhiskerFunc_215E4A8
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E298
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// The other fire, up held.
NONMATCH_FUNC void Boss7Whisker__Func_2167324(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiFlameTimer = BOSS7_AI_FLAME_HIGH_FRAMES;
    work->aiState = Boss7Whisker__AI_FlameHighWait;
#else
    // clang-format off
	add r1, r0, #0x300
	mov r3, #0x168
	ldr r2, =Boss7Whisker__AI_FlameHighWait
	strh r3, [r1, #0xec]
	str r2, [r0, #0x3c8]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__AI_FlameHighWait(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (!Boss7Stage__WhiskerFunc_215E40C(work))
        work->aiState = Boss7Whisker__AI_FlameHigh;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__WhiskerFunc_215E40C
	cmp r0, #0
	ldreq r0, =Boss7Whisker__AI_FlameHigh
	streq r0, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__AI_FlameHigh(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (work->aiFlameTimer == 0)
    {
        work->aiState = Boss7Whisker__AI_FlameHighEnd;
        return;
    }

    work->aiFlameTimer--;
    work->aiButtons |= PAD_BUTTON_X | PAD_KEY_UP;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r2, [r1, #0xec]
	cmp r2, #0
	ldreq r1, =Boss7Whisker__AI_FlameHighEnd
	streq r1, [r0, #0x3c8]
	bxeq lr
	sub r0, r2, #1
	strh r0, [r1, #0xec]
	ldrh r0, [r1, #0xd0]
	orr r0, r0, #0x440
	strh r0, [r1, #0xd0]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__AI_FlameHighEnd(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (!Boss7Stage__WhiskerFunc_215E4A8(work))
        Boss7Stage__WhiskerFunc_215E298(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__WhiskerFunc_215E4A8
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E298
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Shoots one rocket.
NONMATCH_FUNC void Boss7Whisker__Func_21673B4(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiState = Boss7Whisker__AI_Rocket;
#else
    // clang-format off
	ldr r1, =Boss7Whisker__AI_Rocket
	str r1, [r0, #0x3c8]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__AI_Rocket(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Stage__WhiskerFunc_215E40C(work))
        return;

    work->aiButtons |= PAD_BUTTON_A;
    work->aiState = Boss7Whisker__AI_RocketEnd;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__WhiskerFunc_215E40C
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	add r0, r4, #0x300
	ldrh r2, [r0, #0xd0]
	ldr r1, =Boss7Whisker__AI_RocketEnd
	orr r2, r2, #1
	strh r2, [r0, #0xd0]
	str r1, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__AI_RocketEnd(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (!Boss7Stage__WhiskerFunc_215E4CC(work))
        Boss7Stage__WhiskerFunc_215E298(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__WhiskerFunc_215E4CC
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E298
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Shoots both rockets.
NONMATCH_FUNC void Boss7Whisker__Action_2167418(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiState = Boss7Whisker__AI_Rockets;
#else
    // clang-format off
	ldr r1, =Boss7Whisker__AI_Rockets
	str r1, [r0, #0x3c8]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__AI_Rockets(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Stage__WhiskerFunc_215E40C(work))
        return;

    work->aiButtons |= PAD_BUTTON_A | PAD_KEY_UP;
    work->aiState = Boss7Whisker__AI_RocketsEnd;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__WhiskerFunc_215E40C
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	add r0, r4, #0x300
	ldrh r2, [r0, #0xd0]
	ldr r1, =Boss7Whisker__AI_RocketsEnd
	orr r2, r2, #0x41
	strh r2, [r0, #0xd0]
	str r1, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__AI_RocketsEnd(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (!Boss7Stage__WhiskerFunc_215E4F0(work))
        Boss7Stage__WhiskerFunc_215E298(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__WhiskerFunc_215E4F0
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E298
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Calls Johnny for the team attack.
NONMATCH_FUNC void Boss7Whisker__Action_216747C(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aiButtons |= PAD_BUTTON_Y | PAD_KEY_UP;
    work->aiState = Boss7Whisker__AI_TeamAttack;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r3, [r1, #0xd0]
	ldr r2, =Boss7Whisker__AI_TeamAttack
	orr r3, r3, #0x840
	strh r3, [r1, #0xd0]
	str r2, [r0, #0x3c8]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__AI_TeamAttack(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (!Boss7Stage__WhiskerFunc_215E514(work))
        Boss7Stage__WhiskerFunc_215E298(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__WhiskerFunc_215E514
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E298
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Walks toward the player while it is farther than the range, and a little after.
NONMATCH_FUNC BOOL Boss7Johnny__ApproachPlayer(Boss7Johnny *work, s32 range)
{
#ifdef NON_MATCHING
    if (MATH_ABS(gPlayer->objWork.position.x - work->gameWork.objWork.position.x) <= Boss7__playerRanges[range])
    {
        if (work->aiApproachTimer == 0)
            return FALSE;

        work->aiApproachTimer--;
    }

    if (gPlayer->objWork.position.x > work->gameWork.objWork.position.x)
        work->aiButtons |= PAD_KEY_RIGHT;
    else
        work->aiButtons |= PAD_KEY_LEFT;

    return TRUE;
#else
    // clang-format off
	ldr r2, =gPlayer
	ldr r3, [r0, #0x44]
	ldr r2, [r2, #0]
	ldr r2, [r2, #0x44]
	subs r3, r2, r3
	ldr r2, =Boss7__playerRanges
	rsbmi r3, r3, #0
	ldr r1, [r2, r1, lsl #2]
	cmp r3, r1
	bgt _02167504
	add r1, r0, #0x300
	ldrh r2, [r1, #0xf8]
	cmp r2, #0
	subne r2, r2, #1
	strneh r2, [r1, #0xf8]
	bne _02167504
	mov r0, #0
	bx lr
_02167504:
	ldr r1, =gPlayer
	ldr r2, [r0, #0x44]
	ldr r1, [r1, #0]
	add r0, r0, #0x300
	ldr r1, [r1, #0x44]
	cmp r1, r2
	ldrgth r1, [r0, #0xd0]
	orrgt r1, r1, #0x10
	ldrleh r1, [r0, #0xd0]
	orrle r1, r1, #0x20
	strh r1, [r0, #0xd0]
	mov r0, #1
	bx lr
// clang-format on
#endif
}

// The computer starts: a first wait.
NONMATCH_FUNC void Boss7Johnny__State2_2167540(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->aiTimer = Boss7Stage__JohnnyFunc_215EAA0(work);
    work->aiState = Boss7Johnny__AI_Wait;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__JohnnyFunc_215EAA0
	add r1, r4, #0x300
	ldr r2, =Boss7Johnny__AI_Wait
	strh r0, [r1, #0xe4]
	str r2, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Turns to face the player, then picks what to do once the wait is over.
NONMATCH_FUNC void Boss7Johnny__AI_Wait(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (work->stage->introActive)
        return;

    if (gPlayer->objWork.position.x > work->gameWork.objWork.position.x && (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) == 0 && !Boss7Stage__JohnnyFunc_215E6E0(work))
        work->aiButtons |= PAD_KEY_RIGHT;
    else if (gPlayer->objWork.position.x < work->gameWork.objWork.position.x && (work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0 && !Boss7Stage__JohnnyFunc_215E6E0(work))
        work->aiButtons |= PAD_KEY_LEFT;

    if (work->aiTimer != 0)
        work->aiTimer--;
    else
        Boss7Stage__JohnnyFunc_215E55C(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x370]
	ldr r1, [r1, #0x3e0]
	cmp r1, #0
	ldmneia sp!, {r4, pc}
	ldr r1, =gPlayer
	ldr r2, [r4, #0x44]
	ldr r1, [r1, #0]
	ldr r1, [r1, #0x44]
	cmp r1, r2
	ble _021675C0
	ldr r1, [r4, #0x20]
	tst r1, #1
	bne _021675C0
	bl Boss7Stage__JohnnyFunc_215E6E0
	cmp r0, #0
	bne _021675C0
	add r0, r4, #0x300
	ldrh r1, [r0, #0xd0]
	orr r1, r1, #0x10
	strh r1, [r0, #0xd0]
	b _02167604
_021675C0:
	ldr r0, =gPlayer
	ldr r1, [r4, #0x44]
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x44]
	cmp r0, r1
	bge _02167604
	ldr r0, [r4, #0x20]
	tst r0, #1
	beq _02167604
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E6E0
	cmp r0, #0
	bne _02167604
	add r0, r4, #0x300
	ldrh r1, [r0, #0xd0]
	orr r1, r1, #0x20
	strh r1, [r0, #0xd0]
_02167604:
	add r0, r4, #0x300
	ldrh r1, [r0, #0xe4]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe4]
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E55C
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Runs at the player.
NONMATCH_FUNC void Boss7Johnny__Func_216762C(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->aiTimer = BOSS7_AI_RUN_FRAMES;
    Boss7Stage__JohnnyFunc_215EC88(work);
    work->aiState = Boss7Johnny__AI_Approach;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	mov r2, #0x78
	strh r2, [r1, #0xe4]
	bl Boss7Stage__JohnnyFunc_215EC88
	ldr r0, =Boss7Johnny__AI_Approach
	str r0, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Runs until it is there, turns away from the player, or the time is up.
NONMATCH_FUNC void Boss7Johnny__AI_Approach(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (!Boss7Johnny__ApproachPlayer(work, work->aiRange))
        work->aiTimer = 0;

    if ((work->aiButtons & PAD_KEY_RIGHT) != 0 && work->gameWork.objWork.velocity.x < 0)
        work->aiTimer = 0;
    else if ((work->aiButtons & PAD_KEY_LEFT) != 0 && work->gameWork.objWork.velocity.x > 0)
        work->aiTimer = 0;

    if (work->aiTimer != 0)
        work->aiTimer--;
    else
        Boss7Stage__JohnnyFunc_215E55C(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x3f4]
	bl Boss7Johnny__ApproachPlayer
	cmp r0, #0
	addeq r0, r4, #0x300
	moveq r1, #0
	streqh r1, [r0, #0xe4]
	add r0, r4, #0x300
	ldrh r2, [r0, #0xd0]
	tst r2, #0x10
	beq _02167698
	ldr r1, [r4, #0x98]
	cmp r1, #0
	movlt r1, #0
	strlth r1, [r0, #0xe4]
	blt _021676B4
_02167698:
	tst r2, #0x20
	beq _021676B4
	ldr r0, [r4, #0x98]
	cmp r0, #0
	addgt r0, r4, #0x300
	movgt r1, #0
	strgth r1, [r0, #0xe4]
_021676B4:
	add r0, r4, #0x300
	ldrh r1, [r0, #0xe4]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xe4]
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E55C
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Jumps at the player.
NONMATCH_FUNC void Boss7Johnny__Action_21676D8(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->aiButtons |= PAD_BUTTON_B;
    Boss7Stage__JohnnyFunc_215EC88(work);
    work->aiState = Boss7Johnny__AI_Jump;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	ldrh r2, [r1, #0xd0]
	orr r2, r2, #2
	strh r2, [r1, #0xd0]
	bl Boss7Stage__JohnnyFunc_215EC88
	ldr r0, =Boss7Johnny__AI_Jump
	str r0, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Holds the jump while the player is higher up.
NONMATCH_FUNC void Boss7Johnny__AI_Jump(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (gPlayer->objWork.position.y < work->gameWork.objWork.position.y)
        work->aiButtons |= PAD_BUTTON_B;

    Boss7Johnny__ApproachPlayer(work, work->aiRange);

    if (work->gameWork.objWork.velocity.y <= 0 && Boss7Stage__JohnnyFunc_215E6F8(work))
        return;

    work->aiState = Boss7Johnny__AI_JumpFall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =gPlayer
	mov r4, r0
	ldr r1, [r1, #0]
	ldr r0, [r4, #0x48]
	ldr r1, [r1, #0x48]
	cmp r1, r0
	bge _02167734
	add r0, r4, #0x300
	ldrh r1, [r0, #0xd0]
	orr r1, r1, #2
	strh r1, [r0, #0xd0]
_02167734:
	ldr r1, [r4, #0x3f4]
	mov r0, r4
	bl Boss7Johnny__ApproachPlayer
	ldr r0, [r4, #0x9c]
	cmp r0, #0
	bgt _0216775C
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E6F8
	cmp r0, #0
	ldmneia sp!, {r4, pc}
_0216775C:
	ldr r0, =Boss7Johnny__AI_JumpFall
	str r0, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Waits to land.
NONMATCH_FUNC void Boss7Johnny__AI_JumpFall(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) == 0)
        return;

    if (!Boss7Stage__JohnnyFunc_215E6F8(work))
        Boss7Stage__JohnnyFunc_215E55C(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x1c]
	tst r1, #1
	ldmeqia sp!, {r4, pc}
	bl Boss7Stage__JohnnyFunc_215E6F8
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E55C
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Drops through the floor after the player.
NONMATCH_FUNC void Boss7Johnny__Action_216779C(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->aiButtons |= PAD_BUTTON_B | PAD_KEY_DOWN;
    work->aiJumpTimer = BOSS7_AI_JUMP_HOLD_FRAMES;
    Boss7Stage__JohnnyFunc_215EC88(work);
    work->aiState = Boss7Johnny__AI_DropDown;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	ldrh r3, [r1, #0xd0]
	mov r2, #0x1e
	orr r3, r3, #0x82
	strh r3, [r1, #0xd0]
	strh r2, [r1, #0xe6]
	bl Boss7Stage__JohnnyFunc_215EC88
	ldr r0, =Boss7Johnny__AI_DropDown
	str r0, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Keeps the button for a while, so the other floor does not catch it.
NONMATCH_FUNC void Boss7Johnny__AI_DropDown(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__ApproachPlayer(work, work->aiRange);

    if (work->aiJumpTimer != 0)
    {
        work->aiJumpTimer--;
        work->aiButtons |= PAD_BUTTON_B;
    }

    if (work->gameWork.objWork.velocity.y <= 0 && Boss7Stage__JohnnyFunc_215E6F8(work))
        return;

    work->aiState = Boss7Johnny__AI_DropDownFall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x3f4]
	bl Boss7Johnny__ApproachPlayer
	add r0, r4, #0x300
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	beq _02167804
	sub r1, r1, #1
	strh r1, [r0, #0xe6]
	ldrh r1, [r0, #0xd0]
	orr r1, r1, #2
	strh r1, [r0, #0xd0]
_02167804:
	ldr r0, [r4, #0x9c]
	cmp r0, #0
	bgt _02167820
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E6F8
	cmp r0, #0
	ldmneia sp!, {r4, pc}
_02167820:
	ldr r0, =Boss7Johnny__AI_DropDownFall
	str r0, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Waits to land.
NONMATCH_FUNC void Boss7Johnny__AI_DropDownFall(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (work->aiJumpTimer != 0)
    {
        work->aiJumpTimer--;
        work->aiButtons |= PAD_BUTTON_B;
    }

    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) == 0)
        return;

    if (!Boss7Stage__JohnnyFunc_215E6F8(work))
        Boss7Stage__JohnnyFunc_215E55C(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x300
	ldrh r1, [r0, #0xe6]
	cmp r1, #0
	beq _0216785C
	sub r1, r1, #1
	strh r1, [r0, #0xe6]
	ldrh r1, [r0, #0xd0]
	orr r1, r1, #2
	strh r1, [r0, #0xd0]
_0216785C:
	ldr r0, [r4, #0x1c]
	tst r0, #1
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E6F8
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E55C
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Dives at the player.
NONMATCH_FUNC void Boss7Johnny__Action_2167884(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->aiButtons |= PAD_BUTTON_A;
    work->aiDiveTimer = Boss7Stage__JohnnyFunc_215EAD8(work);
    work->aiState = Boss7Johnny__AI_Dive;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	ldrh r2, [r1, #0xd0]
	orr r2, r2, #1
	strh r2, [r1, #0xd0]
	bl Boss7Stage__JohnnyFunc_215EAD8
	add r1, r4, #0x300
	ldr r2, =Boss7Johnny__AI_Dive
	strh r0, [r1, #0xe8]
	str r2, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Holds the button for more dives, and crouches when he lands.
NONMATCH_FUNC void Boss7Johnny__AI_Dive(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (work->aiDiveTimer != 0)
        work->aiButtons |= PAD_BUTTON_A;

    if (Boss7Stage__JohnnyFunc_215E740(work))
        work->aiState = Boss7Johnny__AI_DiveHover;

    if (Boss7Stage__JohnnyFunc_215E758(work))
    {
        work->aiState = Boss7Johnny__AI_StartSit;
        return;
    }

    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0 && !Boss7Stage__JohnnyFunc_215E71C(work))
        work->aiState = Boss7Johnny__AI_DiveEnd;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x300
	ldrh r1, [r0, #0xe8]
	cmp r1, #0
	ldrneh r1, [r0, #0xd0]
	orrne r1, r1, #1
	strneh r1, [r0, #0xd0]
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E740
	cmp r0, #0
	ldrne r0, =Boss7Johnny__AI_DiveHover
	strne r0, [r4, #0x3c8]
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E758
	cmp r0, #0
	ldrne r0, =Boss7Johnny__AI_StartSit
	strne r0, [r4, #0x3c8]
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0x1c]
	tst r0, #1
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E71C
	cmp r0, #0
	ldreq r0, =Boss7Johnny__AI_DiveEnd
	streq r0, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__AI_StartSit(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->aiButtons |= PAD_KEY_DOWN;
    work->aiRestTimer = Boss7Stage__JohnnyFunc_215EABC(work);
    work->aiState = Boss7Johnny__AI_Sit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	ldrh r2, [r1, #0xd0]
	orr r2, r2, #0x80
	strh r2, [r1, #0xd0]
	bl Boss7Stage__JohnnyFunc_215EABC
	add r1, r4, #0x300
	ldr r2, =Boss7Johnny__AI_Sit
	strh r0, [r1, #0xea]
	str r2, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__AI_Sit(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (work->aiRestTimer == 0)
    {
        work->aiState = Boss7Johnny__AI_DiveEnd;
        return;
    }

    work->aiRestTimer--;
    work->aiButtons |= PAD_KEY_DOWN;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r2, [r1, #0xea]
	cmp r2, #0
	ldreq r1, =Boss7Johnny__AI_DiveEnd
	streq r1, [r0, #0x3c8]
	bxeq lr
	sub r0, r2, #1
	strh r0, [r1, #0xea]
	ldrh r0, [r1, #0xd0]
	orr r0, r0, #0x80
	strh r0, [r1, #0xd0]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__AI_DiveEnd(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (!Boss7Stage__JohnnyFunc_215E71C(work))
        Boss7Stage__JohnnyFunc_215E55C(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__JohnnyFunc_215E71C
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E55C
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// One dive less left to hold.
NONMATCH_FUNC void Boss7Johnny__AI_DiveHover(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->aiButtons |= PAD_BUTTON_A;

    if (work->aiDiveTimer != 0)
        work->aiDiveTimer--;

    work->aiState = Boss7Johnny__AI_Hovering;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r2, [r1, #0xd0]
	orr r2, r2, #1
	strh r2, [r1, #0xd0]
	ldrh r2, [r1, #0xe8]
	cmp r2, #0
	subne r2, r2, #1
	strneh r2, [r1, #0xe8]
	ldr r1, =Boss7Johnny__AI_Hovering
	str r1, [r0, #0x3c8]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__AI_Hovering(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (work->aiDiveTimer != 0)
        work->aiButtons |= PAD_BUTTON_A;

    if (!Boss7Stage__JohnnyFunc_215E740(work))
    {
        work->aiButtons &= ~PAD_BUTTON_A;
        work->aiState = Boss7Johnny__AI_Dive;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x300
	ldrh r1, [r0, #0xe8]
	cmp r1, #0
	ldrneh r1, [r0, #0xd0]
	orrne r1, r1, #1
	strneh r1, [r0, #0xd0]
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E740
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	add r0, r4, #0x300
	ldrh r2, [r0, #0xd0]
	ldr r1, =Boss7Johnny__AI_Dive
	bic r2, r2, #1
	strh r2, [r0, #0xd0]
	str r1, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Jumps to Whisker for the team attack.
NONMATCH_FUNC void Boss7Johnny__Action_2167A3C(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->aiButtons |= PAD_BUTTON_Y | PAD_KEY_UP;
    work->aiTeamCount = Boss7Stage__JohnnyFunc_215EB70(work);
    work->aiState = Boss7Johnny__AI_TeamThrown;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	ldrh r2, [r1, #0xd0]
	orr r2, r2, #0x840
	strh r2, [r1, #0xd0]
	bl Boss7Stage__JohnnyFunc_215EB70
	add r1, r4, #0x300
	ldr r2, =Boss7Johnny__AI_TeamThrown
	strh r0, [r1, #0xec]
	str r2, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Keeps the buttons held for as many bounces as it drew.
NONMATCH_FUNC void Boss7Johnny__AI_TeamThrown(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (!Boss7Stage__Func_215E228(work->stage))
        work->aiState = Boss7Johnny__AI_TeamLand;

    if (work->aiTeamCount != 0)
    {
        if (Boss7Stage__JohnnyFunc_215E7AC(work))
            work->aiTeamCount--;

        work->aiButtons |= PAD_BUTTON_Y | PAD_KEY_UP;
    }
    else
    {
        work->aiState = Boss7Johnny__AI_TeamLand;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x370]
	bl Boss7Stage__Func_215E228
	cmp r0, #0
	ldreq r0, =Boss7Johnny__AI_TeamLand
	streq r0, [r4, #0x3c8]
	add r0, r4, #0x300
	ldrh r0, [r0, #0xec]
	cmp r0, #0
	beq _02167AD0
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E7AC
	cmp r0, #0
	beq _02167ABC
	add r0, r4, #0x300
	ldrh r1, [r0, #0xec]
	sub r1, r1, #1
	strh r1, [r0, #0xec]
_02167ABC:
	add r0, r4, #0x300
	ldrh r1, [r0, #0xd0]
	orr r1, r1, #0x840
	strh r1, [r0, #0xd0]
	ldmia sp!, {r4, pc}
_02167AD0:
	ldr r0, =Boss7Johnny__AI_TeamLand
	str r0, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__AI_TeamLand(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (Boss7Stage__JohnnyFunc_215E7CC(work) || work->gameWork.objWork.moveFlag != 0)
        work->aiState = Boss7Johnny__AI_StartTeamSit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__JohnnyFunc_215E7CC
	cmp r0, #0
	ldreq r0, [r4, #0x1c]
	cmpeq r0, #0
	ldrne r0, =Boss7Johnny__AI_StartTeamSit
	strne r0, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__AI_StartTeamSit(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->aiButtons |= PAD_KEY_DOWN;
    work->aiAfterTeamTimer = Boss7Stage__JohnnyFunc_215EB54(work);
    work->aiState = Boss7Johnny__AI_TeamSit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	ldrh r2, [r1, #0xd0]
	orr r2, r2, #0x80
	strh r2, [r1, #0xd0]
	bl Boss7Stage__JohnnyFunc_215EB54
	add r1, r4, #0x300
	ldr r2, =Boss7Johnny__AI_TeamSit
	strh r0, [r1, #0xee]
	str r2, [r4, #0x3c8]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__AI_TeamSit(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (work->aiAfterTeamTimer == 0)
    {
        work->aiState = Boss7Johnny__AI_TeamEnd;
        return;
    }

    work->aiAfterTeamTimer--;
    work->aiButtons |= PAD_KEY_DOWN;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r2, [r1, #0xee]
	cmp r2, #0
	ldreq r1, =Boss7Johnny__AI_TeamEnd
	streq r1, [r0, #0x3c8]
	bxeq lr
	sub r0, r2, #1
	strh r0, [r1, #0xee]
	ldrh r0, [r1, #0xd0]
	orr r0, r0, #0x80
	strh r0, [r1, #0xd0]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__AI_TeamEnd(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (!Boss7Stage__JohnnyFunc_215E770(work))
        Boss7Stage__JohnnyFunc_215E55C(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Stage__JohnnyFunc_215E770
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E55C
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}
