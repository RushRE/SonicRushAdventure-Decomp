#include <stage/boss/boss7.h>
#include <stage/boss/bossFX.h>
#include <stage/core/hud.h>
#include <stage/core/bgmManager.h>
#include <game/stage/bossHelpers.h>
#include <game/stage/gameSystem.h>
#include <game/audio/spatialAudio.h>
#include <game/audio/audioSystem.h>
#include <game/graphics/swapBuffer3D.h>
#include <game/graphics/renderCore.h>
#include <game/object/obj.h>
#include <game/math/mtMath.h>
#include <game/math/vecMath.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSS7WHISKER_HIT_FLASH_FRAMES    0x78
#define BOSS7WHISKER_SPIN_STEP           0x1555 // the roll of the hurt model, a frame
#define BOSS7WHISKER_RUN_ACCEL           0x400
#define BOSS7WHISKER_RUN_DECEL           0x100
#define BOSS7WHISKER_RUN_SPEED           0x2000
#define BOSS7WHISKER_AIR_SPEED           0x3000
#define BOSS7WHISKER_JUMP_SPEED          (-0xA000)
#define BOSS7WHISKER_SHORT_HOP_SPEED     (-0x3000) // the jump once the button is let go
#define BOSS7WHISKER_HIPATTACK_HEIGHT    0x1B0000  // how far over the player it leaps
#define BOSS7WHISKER_HIPATTACK_STEPS     6         // the leap covers the distance in 1 << this frames
#define BOSS7WHISKER_HIPATTACK_LOW       0x10000
#define BOSS7WHISKER_HIPATTACK_DROP      0xA000
#define BOSS7WHISKER_HIPATTACK_SPIN_FAST 0x4000
#define BOSS7WHISKER_SHOCKWAVE_START     0x28
#define BOSS7WHISKER_SHOCKWAVE_MAX       0x1CC
#define BOSS7WHISKER_SHOCKWAVE_STEP      0xB
#define BOSS7WHISKER_SHOCKWAVE_HOLE_FROM 0x64 // from this width on, the middle of the wave is safe
#define BOSS7WHISKER_SHOCKWAVE_EDGE      0x20
#define BOSS7WHISKER_TEAM_WAIT_FRAMES    0x168
#define BOSS7WHISKER_TEAM_REACH          0x40000
#define BOSS7WHISKER_ROCKET_SPEED        0xA000
#define BOSS7WHISKER_ROCKET_SPEED_SLOW   0x8000
#define BOSS7WHISKER_HURT_SPEED          0x3000
#define BOSS7WHISKER_DIE_SPEED           0x8000
#define BOSS7WHISKER_BOUNCE_SPEED        0x4000
#define BOSS7WHISKER_LOW_GROUND_Y        0x1C0000 // below this it is on the bottom screen
#define BOSS7WHISKER_FADE_DARKEST        (-16)
#define BOSS7WHISKER_BLEND_MAX           0x10
#define BOSS7WHISKER_DIE_WAIT_FRAMES     0x78
#define BOSS7WHISKER_BRIGHTEN_DELAY      0x3C

#define BOSS7WHISKER_SFX_HIT        0x8C
#define BOSS7WHISKER_SFX_RUN        0xE0
#define BOSS7WHISKER_SFX_JUMP       0xE1
#define BOSS7WHISKER_SFX_THROW      0xE2
#define BOSS7WHISKER_SFX_HOVER      0xE3
#define BOSS7WHISKER_SFX_IMPACT     0xE4
#define BOSS7WHISKER_SFX_FLAME      0xE5
#define BOSS7WHISKER_SFX_ROCKET     0xE6
#define BOSS7WHISKER_SFX_GUARD      0xEA
#define BOSS7WHISKER_SFX_CATCH      0xEB
#define BOSS7WHISKER_VOICE_HIT_WAVE 0x107

// the hit boxes of the table they are in, Boss7__hitboxes
#define BOSS7WHISKER_BOX_SHOCKWAVE 9

// the model's nodes, as Boss7Whisker__Create gives them to BossHelpers
#define BOSS7WHISKER_NODE_HIP         0x1E
#define BOSS7WHISKER_NODE_HEAD        0x1D
#define BOSS7WHISKER_NODE_LEFT_ELBOW  0x1C
#define BOSS7WHISKER_NODE_RIGHT_ELBOW 0x1B

// --------------------
// VARIABLES
// --------------------

extern s16 Boss7__hitboxes[][4]; // the pirates' hit boxes: left, top, right, bottom
#ifdef NON_MATCHING
s16 Boss7__catchNextActions[3] = { 41, 42, 37 };
#else
extern s16 Boss7__catchNextActions[3];   // what the catch turns into, by the animation it is in
#endif

// --------------------
// FUNCTION DECLS
// --------------------

static void Boss7Whisker__SetBoxesNormal(Boss7Whisker *work);
static void Boss7Whisker__SetBoxesAttack(Boss7Whisker *work);
static void Boss7Whisker__SetBoxesImpact(Boss7Whisker *work);
static void Boss7Whisker__SetBoxesGuard(Boss7Whisker *work);
static BOOL Boss7Whisker__IsJohnnyInReach(Boss7Whisker *work, Boss7Johnny *johnny);
static void Boss7Whisker__SetShockwaveWidth(Boss7Whisker *work, s16 width);
static void Boss7Whisker__ResetShockwave(Boss7Whisker *work);
static void Boss7Whisker__State_Stand(Boss7Whisker *work);
static void Boss7Whisker__Action_Fall(Boss7Whisker *work);
static void Boss7Whisker__Action_Jump(Boss7Whisker *work);
static void Boss7Whisker__State_JumpStart(Boss7Whisker *work);
static void Boss7Whisker__State_JumpLaunch(Boss7Whisker *work);
static void Boss7Whisker__State_JumpRise(Boss7Whisker *work);
static void Boss7Whisker__State_StartApex(Boss7Whisker *work);
static void Boss7Whisker__State_Apex(Boss7Whisker *work);
static void Boss7Whisker__State_StartFall(Boss7Whisker *work);
static void Boss7Whisker__State_Fall(Boss7Whisker *work);
static void Boss7Whisker__State_StartLand(Boss7Whisker *work);
static void Boss7Whisker__State_Land(Boss7Whisker *work);
static void Boss7Whisker__Action_DropDown(Boss7Whisker *work);
static void Boss7Whisker__State_DropStart(Boss7Whisker *work);
static void Boss7Whisker__State_StartDropFall(Boss7Whisker *work);
static void Boss7Whisker__State_DropFall(Boss7Whisker *work);
static void Boss7Whisker__State_StartDropLand(Boss7Whisker *work);
static void Boss7Whisker__State_DropLand(Boss7Whisker *work);
static void Boss7Whisker__Action_Run(Boss7Whisker *work);
static void Boss7Whisker__State_Run(Boss7Whisker *work);
static BOOL Boss7Whisker__HasDroppedToTarget(Boss7Whisker *work);
static void Boss7Whisker__Action_HipAttack(Boss7Whisker *work);
static void Boss7Whisker__State_HipAttackStart(Boss7Whisker *work);
static void Boss7Whisker__State_HipAttackLaunch(Boss7Whisker *work);
static void Boss7Whisker__State_HipAttackLeap(Boss7Whisker *work);
static void Boss7Whisker__State_StartHipAttackTurnOver(Boss7Whisker *work);
static void Boss7Whisker__State_HipAttackTurnOver(Boss7Whisker *work);
static void Boss7Whisker__State_StartHipAttackSpin(Boss7Whisker *work);
static void Boss7Whisker__State_HipAttackSpin(Boss7Whisker *work);
static void Boss7Whisker__State_StartHipAttackDrop(Boss7Whisker *work);
static void Boss7Whisker__State_HipAttackDropStart(Boss7Whisker *work);
static void Boss7Whisker__State_StartHipAttackFall(Boss7Whisker *work);
static void Boss7Whisker__State_HipAttackFall(Boss7Whisker *work);
static void Boss7Whisker__State_HipAttackImpact(Boss7Whisker *work);
static void Boss7Whisker__State_HipAttackShockwave(Boss7Whisker *work);
static void Boss7Whisker__State_StartHipAttackSit(Boss7Whisker *work);
static void Boss7Whisker__State_HipAttackSit(Boss7Whisker *work);
static void Boss7Whisker__State_StartHipAttackStand(Boss7Whisker *work);
static void Boss7Whisker__State_HipAttackStand(Boss7Whisker *work);
static void Boss7Whisker__Action_Flame(Boss7Whisker *work);
static void Boss7Whisker__State_FlameStart(Boss7Whisker *work);
static void Boss7Whisker__State_StartFlameAim(Boss7Whisker *work);
static void Boss7Whisker__State_FlameAim(Boss7Whisker *work);
static void Boss7Whisker__State_StartFlameHold(Boss7Whisker *work);
static void Boss7Whisker__State_FlameHold(Boss7Whisker *work);
static void Boss7Whisker__State_StartFlameEnd(Boss7Whisker *work);
static void Boss7Whisker__State_FlameEnd(Boss7Whisker *work);
static void Boss7Whisker__Action_FlameHigh(Boss7Whisker *work);
static void Boss7Whisker__State_FlameHighStart(Boss7Whisker *work);
static void Boss7Whisker__State_StartFlameHighAim(Boss7Whisker *work);
static void Boss7Whisker__State_FlameHighAim(Boss7Whisker *work);
static void Boss7Whisker__State_StartFlameHighHold(Boss7Whisker *work);
static void Boss7Whisker__State_FlameHighHold(Boss7Whisker *work);
static void Boss7Whisker__State_StartFlameHighEnd(Boss7Whisker *work);
static void Boss7Whisker__State_FlameHighEnd(Boss7Whisker *work);
static void Boss7Whisker__Action_Rocket(Boss7Whisker *work);
static void Boss7Whisker__State_RocketStart(Boss7Whisker *work);
static void Boss7Whisker__State_RocketFire(Boss7Whisker *work);
static void Boss7Whisker__State_RocketRecoil(Boss7Whisker *work);
static void Boss7Whisker__State_StartRocketWait(Boss7Whisker *work);
static void Boss7Whisker__State_RocketWait(Boss7Whisker *work);
static void Boss7Whisker__State_StartRocketEnd(Boss7Whisker *work);
static void Boss7Whisker__State_RocketEnd(Boss7Whisker *work);
static void Boss7Whisker__Action_Rockets(Boss7Whisker *work);
static void Boss7Whisker__State_RocketsStart(Boss7Whisker *work);
static void Boss7Whisker__State_RocketsFire(Boss7Whisker *work);
static void Boss7Whisker__State_RocketsRecoil(Boss7Whisker *work);
static void Boss7Whisker__State_StartRocketsWait(Boss7Whisker *work);
static void Boss7Whisker__State_RocketsWait(Boss7Whisker *work);
static void Boss7Whisker__State_StartRocketsEnd(Boss7Whisker *work);
static void Boss7Whisker__State_RocketsEnd(Boss7Whisker *work);
static void Boss7Whisker__Action_TeamAttack(Boss7Whisker *work);
static void Boss7Whisker__State_TeamWait(Boss7Whisker *work);
static void Boss7Whisker__State_StartTeamCatch(Boss7Whisker *work);
static void Boss7Whisker__State_TeamCatch(Boss7Whisker *work);
static void Boss7Whisker__State_StartTeamThrow(Boss7Whisker *work);
static void Boss7Whisker__State_TeamThrow(Boss7Whisker *work);
static void Boss7Whisker__State_TeamEnd(Boss7Whisker *work);
static void Boss7Whisker__State_HurtStart(Boss7Whisker *work);
static void Boss7Whisker__State_StartHurtRise(Boss7Whisker *work);
static void Boss7Whisker__State_HurtRise(Boss7Whisker *work);
static void Boss7Whisker__State_HurtFall(Boss7Whisker *work);
static void Boss7Whisker__State_HurtWait(Boss7Whisker *work);
static void Boss7Whisker__State_HurtRecover(Boss7Whisker *work);
static void Boss7Whisker__State_DieFadeOut(Boss7Whisker *work);
static void Boss7Whisker__State_DieExplode(Boss7Whisker *work);
static void Boss7Whisker__State_DieFadeIn(Boss7Whisker *work);
static void Boss7Whisker__State_DieDone(Boss7Whisker *work);
static void Boss7Whisker__HandleRunMovement(Boss7Whisker *work);
static void Boss7Whisker__HandleAirMovement(Boss7Whisker *work);
static void Boss7Whisker__FaceVelocity(Boss7Whisker *work);

// --------------------
// FUNCTIONS
// --------------------

// Each frame: lets the computer choose its presses, turns them into input, and runs what the body does.
NONMATCH_FUNC void Boss7Whisker__State_Active(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    u16 i;

    work->aiButtons = 0;
    if ((work->bossFlags & BOSS7_FLAG_AI_RESTART) != 0)
    {
        work->aiState = Boss7Whisker__State2_2166D68;
        work->bossFlags &= ~BOSS7_FLAG_AI_RESTART;
    }

    if (work->aiState != NULL && (work->bossFlags & BOSS7_FLAG_AI_STOPPED) == 0)
        work->aiState(work);

    Boss7__ReadInputs(&work->gameWork);

    if (work->state != NULL)
        work->state(work);

    // a rocket that came back to the arm is taken in, except while firing
    if (!Boss7Stage__WhiskerFunc_215E4CC(work) && !Boss7Stage__WhiskerFunc_215E4F0(work))
    {
        for (i = 0; i < 2; i++)
        {
            if (work->stage->rockets[i] != NULL && Boss7Rocket__Func_2163840(work->stage->rockets[i]))
                Boss7Rocket__Func_216389C(work->stage->rockets[i]);
        }
    }

    ProcessSpatialSfx(work->gameWork.objWork.sequencePlayerPtr, &work->gameWork.objWork.position);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	add r0, r4, #0x300
	mov r1, #0
	strh r1, [r0, #0xd0]
	ldr r0, [r4, #0x3d4]
	tst r0, #0x20
	beq _02160954
	ldr r0, =Boss7Whisker__State2_2166D68
	str r0, [r4, #0x3c8]
	ldr r0, [r4, #0x3d4]
	bic r0, r0, #0x20
	str r0, [r4, #0x3d4]
_02160954:
	ldr r1, [r4, #0x3c8]
	cmp r1, #0
	beq _02160974
	ldr r0, [r4, #0x3d4]
	tst r0, #0x10
	bne _02160974
	mov r0, r4
	blx r1
_02160974:
	mov r0, r4
	bl Boss7__ReadInputs
	ldr r1, [r4, #0x3cc]
	cmp r1, #0
	beq _02160990
	mov r0, r4
	blx r1
_02160990:
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E4CC
	cmp r0, #0
	bne _021609F8
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E4F0
	cmp r0, #0
	bne _021609F8
	mov r5, #0
_021609B4:
	ldr r0, [r4, #0x370]
	add r0, r0, r5, lsl #2
	ldr r0, [r0, #0x378]
	cmp r0, #0
	beq _021609E4
	bl Boss7Rocket__Func_2163840
	cmp r0, #0
	beq _021609E4
	ldr r0, [r4, #0x370]
	add r0, r0, r5, lsl #2
	ldr r0, [r0, #0x378]
	bl Boss7Rocket__Func_216389C
_021609E4:
	add r0, r5, #1
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	cmp r5, #2
	blo _021609B4
_021609F8:
	ldr r0, [r4, #0x138]
	add r1, r4, #0x44
	bl ProcessSpatialSfx
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Releases the model.
NONMATCH_FUNC void Boss7Whisker__Destructor(Task *task)
{
#ifdef NON_MATCHING
    Boss7Whisker *work = TaskGetWork(task, Boss7Whisker);

    AnimatorMDL__Release(&work->aniBody);
    GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl GetTaskWork_
	add r0, r0, #0x24c
	add r0, r0, #0x800
	bl AnimatorMDL__Release
	mov r0, r4
	bl GameObject__Destructor
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Draws the model turned the way it faces, and keeps where its nodes are for the hit boxes.
NONMATCH_FUNC void Boss7Whisker__Draw(void)
{
#ifdef NON_MATCHING
    Boss7Whisker *work = TaskGetWorkCurrent(Boss7Whisker);
    u16 angle;

    work->aniBody.work.translation   = work->gameWork.objWork.position;
    work->aniBody.work.translation.y = -work->aniBody.work.translation.y;

    angle = work->turnAngle;
    if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
    {
        angle += 0x4000;
        MTX_RotY33((MtxFx33 *)&work->aniBody.work.rotation, SinFX(angle), CosFX(angle));
    }
    else
    {
        angle += 0xC000;
        MTX_RotY33((MtxFx33 *)&work->aniBody.work.rotation, SinFX(angle), CosFX(angle));
    }

    // while hidden it only animates, and only as long as it flashes
    if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW) != 0)
    {
        if (work->gameWork.blinkTimer != 0)
            AnimatorMDL__ProcessAnimation(&work->aniBody);
    }
    else
    {
        AnimatorMDL__ProcessAnimation(&work->aniBody);
        AnimatorMDL__Draw(&work->aniBody);
        BossHelpers__Model__SetMatrixMode(BOSS7WHISKER_NODE_HIP, &work->mtxHip);
        BossHelpers__Model__SetMatrixMode(BOSS7WHISKER_NODE_HEAD, &work->mtxHead);
        BossHelpers__Model__SetMatrixMode(BOSS7WHISKER_NODE_LEFT_ELBOW, &work->mtxElbow[0]);
        BossHelpers__Model__SetMatrixMode(BOSS7WHISKER_NODE_RIGHT_ELBOW, &work->mtxElbow[1]);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	add r0, r4, #0x24c
	add r5, r0, #0x800
	add r0, r4, #0x44
	add r3, r5, #0x48
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r5, #0x4c]
	add r0, r4, #0x500
	rsb r1, r1, #0
	str r1, [r5, #0x4c]
	ldr r1, [r4, #0x20]
	ldrh r0, [r0, #0x7a]
	tst r1, #1
	beq _02160AB4
	add r0, r0, #0x4000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r5, #0x24
	bl MTX_RotY33_
	b _02160AF0
_02160AB4:
	add r0, r0, #0xc000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r5, #0x24
	bl MTX_RotY33_
_02160AF0:
	ldr r0, [r4, #0x20]
	tst r0, #0x20
	beq _02160B18
	add r0, r4, #0x300
	ldrsh r0, [r0, #0x50]
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl AnimatorMDL__ProcessAnimation
	ldmia sp!, {r3, r4, r5, pc}
_02160B18:
	mov r0, r5
	bl AnimatorMDL__ProcessAnimation
	mov r0, r5
	bl AnimatorMDL__Draw
	add r0, r4, #0x18c
	add r1, r0, #0x800
	mov r0, #0x1e
	bl BossHelpers__Model__SetMatrixMode
	add r0, r4, #0x1bc
	add r1, r0, #0x800
	mov r0, #0x1d
	bl BossHelpers__Model__SetMatrixMode
	add r0, r4, #0x1ec
	add r1, r0, #0x800
	mov r0, #0x1c
	bl BossHelpers__Model__SetMatrixMode
	add r0, r4, #0x21c
	add r1, r0, #0x800
	mov r0, #0x1b
	bl BossHelpers__Model__SetMatrixMode
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Draws the defeated model, spinning as it flies off.
NONMATCH_FUNC void Boss7Whisker__Draw_2160B70(void)
{
#ifdef NON_MATCHING
    Boss7Whisker *work = TaskGetWorkCurrent(Boss7Whisker);
    MtxFx33 mtxSpin;
    u16 angle;

    work->aniBody.work.translation   = work->gameWork.objWork.position;
    work->aniBody.work.translation.y = -work->aniBody.work.translation.y;

    angle = work->turnAngle;
    if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
    {
        angle += 0x4000;
        MTX_RotY33((MtxFx33 *)&work->aniBody.work.rotation, SinFX(angle), CosFX(angle));
    }
    else
    {
        angle += 0xC000;
        MTX_RotY33((MtxFx33 *)&work->aniBody.work.rotation, SinFX(angle), CosFX(angle));
    }

    work->spinAngle += BOSS7WHISKER_SPIN_STEP;
    MTX_RotZ33(&mtxSpin, SinFX(work->spinAngle), CosFX(work->spinAngle));
    MTX_Concat33((MtxFx33 *)&work->aniBody.work.rotation, &mtxSpin, (MtxFx33 *)&work->aniBody.work.rotation);

    AnimatorMDL__ProcessAnimation(&work->aniBody);
    AnimatorMDL__Draw(&work->aniBody);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x24
	bl GetCurrentTaskWork_
	mov r4, r0
	add r0, r4, #0x24c
	add r5, r0, #0x800
	add r0, r4, #0x44
	add r3, r5, #0x48
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r5, #0x4c]
	add r0, r4, #0x500
	rsb r1, r1, #0
	str r1, [r5, #0x4c]
	ldr r1, [r4, #0x20]
	ldrh r0, [r0, #0x7a]
	tst r1, #1
	beq _02160BF8
	add r0, r0, #0x4000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r5, #0x24
	bl MTX_RotY33_
	b _02160C34
_02160BF8:
	add r0, r0, #0xc000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r5, #0x24
	bl MTX_RotY33_
_02160C34:
	add r2, r4, #0x500
	ldrh r1, [r2, #0x7c]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0
	add r1, r1, #0x55
	add r1, r1, #0x1500
	strh r1, [r2, #0x7c]
	ldrh r1, [r2, #0x7c]
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r4, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r4]
	ldrsh r2, [r3, r2]
	bl MTX_RotZ33_
	add r0, r5, #0x24
	add r1, sp, #0
	mov r2, r0
	bl MTX_Concat33
	mov r0, r5
	bl AnimatorMDL__ProcessAnimation
	mov r0, r5
	bl AnimatorMDL__Draw
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Puts the hit boxes on the head and on the hip.
NONMATCH_FUNC void Boss7Whisker__Collide(void)
{
#ifdef NON_MATCHING
    Boss7Whisker *work = TaskGetWorkCurrent(Boss7Whisker);
    s32 i;

    if ((work->gameWork.objWork.flag & (STAGE_TASK_FLAG_DESTROYED | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME)) != 0)
        return;

    if ((work->gameWork.objWork.flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) != 0)
        return;

    if (work->hitCooldown != 0)
    {
        work->hitCooldown--;
        return;
    }

    if (work->gameWork.blinkTimer != 0)
        return;

    for (i = 0; i < 3; i++)
    {
        if ((work->headColliders[i].flag & OBS_RECT_WORK_FLAG_ENABLED) != 0)
            BossHelpers__Collision__HandleColliderSimple(&work->headColliders[i], work->mtxHead.translation.x, -work->mtxHead.translation.y, work->mtxHead.translation.z);

        if ((work->hipColliders[i].flag & OBS_RECT_WORK_FLAG_ENABLED) != 0)
            BossHelpers__Collision__HandleColliderSimple(&work->hipColliders[i], work->mtxHip.translation.x, -work->mtxHip.translation.y, work->mtxHip.translation.z);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x18]
	tst r0, #0xc
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	tst r0, #2
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	add r0, r4, #0x500
	ldrh r1, [r0, #0x7e]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x7e]
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	add r0, r4, #0x300
	ldrsh r0, [r0, #0x50]
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	add r0, r4, #0xb8
	add r6, r4, #0x3f8
	add r7, r0, #0x400
	mov r5, #0
_02160CF8:
	ldr r0, [r6, #0x18]
	tst r0, #4
	beq _02160D1C
	ldr r2, [r4, #0x9e4]
	ldr r1, [r4, #0x9e0]
	ldr r3, [r4, #0x9e8]
	mov r0, r6
	rsb r2, r2, #0
	bl BossHelpers__Collision__HandleColliderSimple
_02160D1C:
	ldr r0, [r7, #0x18]
	tst r0, #4
	beq _02160D40
	ldr r2, [r4, #0x9b4]
	ldr r1, [r4, #0x9b0]
	ldr r3, [r4, #0x9b8]
	mov r0, r7
	rsb r2, r2, #0
	bl BossHelpers__Collision__HandleColliderSimple
_02160D40:
	add r5, r5, #1
	cmp r5, #3
	add r6, r6, #0x40
	add r7, r7, #0x40
	blt _02160CF8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// The player touched one of its weak boxes: hurts it, bounces off its guard, or pushes the two apart.
NONMATCH_FUNC void Boss7Whisker__OnDefend_2160D58(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Player *player     = (Player *)rect1->parent;
    Boss7Whisker *work = (Boss7Whisker *)rect2->parent;

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
        return;

    if ((work->bossFlags & BOSS7_FLAG_GUARDING) != 0)
    {
        if (gPlayer->blinkTimer != 0)
            return;

        if (Boss7Stage__WhiskerFunc_215E430(work))
            Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_TEAM_GUARD, FALSE);

        Boss7__CreateHitB(&gPlayer->aniPlayerModel.ani.work.translation);
        PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7WHISKER_SFX_GUARD);
        Boss7Stage__Action_RepelPlayer(&work->gameWork.objWork, player);
    }
    else if ((player->colliders[1].flag & OBS_RECT_WORK_FLAG_ENABLED) != 0)
    {
        Boss7Johnny *johnny = work->stage->johnny;

        if (johnny != NULL && johnny->health <= 0)
        {
            Boss7Stage__Action_RepelPlayer(&work->gameWork.objWork, player);
            return;
        }

        Boss7Whisker__Action_Hit(work);
        Boss7__CreateHitA(&gPlayer->aniPlayerModel.ani.work.translation);
        PlaySfxEx(NULL, -1, -1, -1, 0, BOSS7WHISKER_SFX_HIT);
        NNS_SndPlayerStopSeq(work->gameWork.objWork.sequencePlayerPtr, 0);
        Boss7Whisker__PlayHurtVoiceClip(work);
        Player__Action_DestroyAttackRecoil(player);
    }
    else
    {
        fx32 speed;

        if (gPlayer->blinkTimer != 0)
            return;

        // they are moved out of each other and pushed away
        if (work->gameWork.objWork.position.x < player->objWork.position.x)
        {
            s32 overlap = rect2->rect.pos.x + rect2->rect.right - rect1->rect.left;

            speed                       = BOSS7WHISKER_BOUNCE_SPEED;
            player->objWork.flow.x = work->gameWork.objWork.position.x + (overlap << FX32_SHIFT) - player->objWork.position.x;
        }
        else
        {
            s32 overlap = rect2->rect.pos.x + rect2->rect.left - rect1->rect.right;

            player->objWork.flow.x = work->gameWork.objWork.position.x + (overlap << FX32_SHIFT) - player->objWork.position.x;
            speed                       = -BOSS7WHISKER_BOUNCE_SPEED;
        }

        if ((work->bossFlags & BOSS7_FLAG_ATTACKING) == 0)
        {
            player->objWork.flow.x >>= 1;
            work->gameWork.objWork.flow.x     = -player->objWork.flow.x;
            work->gameWork.objWork.velocity.x = -speed;
        }

        if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES) != 0)
            player->objWork.velocity.x = speed;
        else
            player->objWork.groundVel = speed;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	ldr r5, [r0, #0x1c]
	ldr r4, [r1, #0x1c]
	ldrh r2, [r5, #0]
	cmp r2, #1
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r2, [r4, #0x3d4]
	tst r2, #4
	beq _02160E08
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	add r0, r0, #0x600
	ldrsh r0, [r0, #0x82]
	cmp r0, #0
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E430
	cmp r0, #0
	beq _02160DC0
	mov r0, r4
	mov r1, #0x28
	mov r2, #0
	bl Boss7Whisker__SetAction
_02160DC0:
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	add r0, r0, #0x1b0
	bl Boss7__CreateHitB
	mov r2, #0
	mov r0, #0xea
	str r2, [sp]
	sub r1, r0, #0xeb
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r0, r4
	mov r1, r5
	bl Boss7Stage__Action_RepelPlayer
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
_02160E08:
	ldr r2, [r5, #0x568]
	tst r2, #4
	beq _02160EA0
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x374]
	cmp r0, #0
	beq _02160E48
	add r0, r0, #0x300
	ldrsh r0, [r0, #0xd2]
	cmp r0, #0
	bgt _02160E48
	mov r0, r4
	mov r1, r5
	bl Boss7Stage__Action_RepelPlayer
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
_02160E48:
	mov r0, r4
	bl Boss7Whisker__Action_Hit
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	add r0, r0, #0x1b0
	bl Boss7__CreateHitA
	mov r3, #0x8c
	mov r0, #0
	sub r1, r3, #0x8d
	stmia sp, {r0, r3}
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, [r4, #0x138]
	mov r1, #0
	bl NNS_SndPlayerStopSeq
	mov r0, r4
	bl Boss7Whisker__PlayHurtVoiceClip
	mov r0, r5
	bl Player__Action_DestroyAttackRecoil
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
_02160EA0:
	ldr r2, =gPlayer
	ldr r2, [r2, #0]
	add r2, r2, #0x600
	ldrsh r2, [r2, #0x82]
	cmp r2, #0
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r3, [r5, #0x44]
	ldr r2, [r4, #0x44]
	cmp r2, r3
	bge _02160EF4
	ldrsh ip, [r1, #6]
	ldr lr, [r1, #0xc]
	ldrsh r1, [r0, #0]
	add ip, lr, ip
	mov r0, #0x4000
	sub r1, ip, r1
	add r1, r2, r1, lsl #12
	sub r1, r1, r3
	str r1, [r5, #0xb0]
	b _02160F1C
_02160EF4:
	ldrsh ip, [r1]
	ldr lr, [r1, #0xc]
	ldrsh r1, [r0, #6]
	add ip, lr, ip
	mov r0, #0x4000
	sub r1, ip, r1
	add r1, r2, r1, lsl #12
	sub r1, r1, r3
	str r1, [r5, #0xb0]
	rsb r0, r0, #0
_02160F1C:
	ldr r1, [r4, #0x3d4]
	tst r1, #8
	bne _02160F44
	ldr r2, [r5, #0xb0]
	rsb r1, r0, #0
	mov r2, r2, asr #1
	str r2, [r5, #0xb0]
	rsb r2, r2, #0
	str r2, [r4, #0xb0]
	str r1, [r4, #0x98]
_02160F44:
	ldr r1, [r5, #0x1c]
	tst r1, #0x8000
	strne r0, [r5, #0x98]
	streq r0, [r5, #0xc8]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Its attack touched the player: the hip attack's wave misses a player well inside it.
NONMATCH_FUNC void Boss7Whisker__OnHit_2160F60(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Player *player     = (Player *)rect2->parent;
    Boss7Whisker *work = (Boss7Whisker *)rect1->parent;

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
        return;

    if (Boss7Stage__WhiskerFunc_215E484(work))
    {
        s32 width = work->shockwaveWidth;

        if (width >= BOSS7WHISKER_SHOCKWAVE_HOLE_FROM
            && MATH_ABS(player->objWork.position.x - work->gameWork.objWork.position.x) < (width - BOSS7WHISKER_SHOCKWAVE_EDGE) << FX32_SHIFT)
        {
            ObjRect__FuncNoHit(rect1, rect2);
            return;
        }
    }

    PlayVoiceClipEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7WHISKER_VOICE_HIT_WAVE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r5, r1
	ldr r7, [r5, #0x1c]
	mov r6, r0
	ldrh r0, [r7, #0]
	ldr r4, [r6, #0x1c]
	cmp r0, #1
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E484
	cmp r0, #0
	beq _02160FD8
	add r0, r4, #0x500
	ldrsh r2, [r0, #0x78]
	cmp r2, #0x64
	blt _02160FD8
	ldr r1, [r7, #0x44]
	ldr r0, [r4, #0x44]
	subs r1, r1, r0
	rsbmi r1, r1, #0
	sub r0, r2, #0x20
	cmp r1, r0, lsl #12
	bge _02160FD8
	mov r0, r6
	mov r1, r5
	bl ObjRect__FuncNoHit
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02160FD8:
	mov r1, #0
	ldr r0, =0x00000107
	str r1, [sp]
	sub r1, r0, #0x108
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlayVoiceClipEx
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// The weak boxes on, the attack boxes off.
NONMATCH_FUNC void Boss7Whisker__SetBoxesNormal(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->headColliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->headColliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->bossFlags &= ~BOSS7_FLAG_GUARDING;
#else
    // clang-format off
	ldr r1, [r0, #0x410]
	orr r1, r1, #4
	str r1, [r0, #0x410]
	ldr r1, [r0, #0x4d0]
	orr r1, r1, #4
	str r1, [r0, #0x4d0]
	ldr r1, [r0, #0x450]
	bic r1, r1, #4
	str r1, [r0, #0x450]
	ldr r1, [r0, #0x510]
	bic r1, r1, #4
	str r1, [r0, #0x510]
	ldr r1, [r0, #0x3d4]
	bic r1, r1, #4
	str r1, [r0, #0x3d4]
	bx lr
// clang-format on
#endif
}

// The weak boxes off, the attack boxes on.
NONMATCH_FUNC void Boss7Whisker__SetBoxesAttack(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->headColliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->headColliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->bossFlags &= ~BOSS7_FLAG_GUARDING;
#else
    // clang-format off
	ldr r1, [r0, #0x410]
	bic r1, r1, #4
	str r1, [r0, #0x410]
	ldr r1, [r0, #0x4d0]
	bic r1, r1, #4
	str r1, [r0, #0x4d0]
	ldr r1, [r0, #0x450]
	orr r1, r1, #4
	str r1, [r0, #0x450]
	ldr r1, [r0, #0x510]
	orr r1, r1, #4
	str r1, [r0, #0x510]
	ldr r1, [r0, #0x3d4]
	bic r1, r1, #4
	str r1, [r0, #0x3d4]
	bx lr
// clang-format on
#endif
}

// Once it has landed: the head can be hit and the hip attacks.
NONMATCH_FUNC void Boss7Whisker__SetBoxesImpact(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->headColliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->headColliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->bossFlags &= ~BOSS7_FLAG_GUARDING;
#else
    // clang-format off
	ldr r1, [r0, #0x410]
	orr r1, r1, #4
	str r1, [r0, #0x410]
	ldr r1, [r0, #0x4d0]
	bic r1, r1, #4
	str r1, [r0, #0x4d0]
	ldr r1, [r0, #0x450]
	bic r1, r1, #4
	str r1, [r0, #0x450]
	ldr r1, [r0, #0x510]
	orr r1, r1, #4
	str r1, [r0, #0x510]
	ldr r1, [r0, #0x3d4]
	bic r1, r1, #4
	str r1, [r0, #0x3d4]
	bx lr
// clang-format on
#endif
}

// The weak boxes only guard: hits bounce off.
NONMATCH_FUNC void Boss7Whisker__SetBoxesGuard(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->headColliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->headColliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->bossFlags |= BOSS7_FLAG_GUARDING;
#else
    // clang-format off
	ldr r1, [r0, #0x410]
	orr r1, r1, #4
	str r1, [r0, #0x410]
	ldr r1, [r0, #0x4d0]
	orr r1, r1, #4
	str r1, [r0, #0x4d0]
	ldr r1, [r0, #0x450]
	bic r1, r1, #4
	str r1, [r0, #0x450]
	ldr r1, [r0, #0x510]
	bic r1, r1, #4
	str r1, [r0, #0x510]
	ldr r1, [r0, #0x3d4]
	orr r1, r1, #4
	str r1, [r0, #0x3d4]
	bx lr
// clang-format on
#endif
}

// Whether Johnny is close enough to be caught.
NONMATCH_FUNC BOOL Boss7Whisker__IsJohnnyInReach(Boss7Whisker *work, Boss7Johnny *johnny)
{
#ifdef NON_MATCHING
    VecFx32 hip = work->mtxHip.translation;

    // the model's up is the stage's down
    hip.y = -hip.y;

    return VEC_Distance(&hip, &johnny->gameWork.objWork.position) <= BOSS7WHISKER_TEAM_REACH;
#else
    // clang-format off
	stmdb sp!, {lr}
	sub sp, sp, #0xc
	add r3, sp, #0
	add r0, r0, #0x9b0
	mov ip, r1
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [sp, #4]
	mov r0, r3
	rsb r2, r1, #0
	add r1, ip, #0x44
	str r2, [sp, #4]
	bl VEC_Distance
	cmp r0, #0x40000
	movle r0, #1
	movgt r0, #0
	add sp, sp, #0xc
	ldmia sp!, {pc}
// clang-format on
#endif
}

// Widens the box of the hip attack's wave.
NONMATCH_FUNC void Boss7Whisker__SetShockwaveWidth(Boss7Whisker *work, s16 width)
{
#ifdef NON_MATCHING
    ObjRect__SetBox2D(&work->hipColliders[1].rect, -width, Boss7__hitboxes[BOSS7WHISKER_BOX_SHOCKWAVE][1], width, Boss7__hitboxes[BOSS7WHISKER_BOX_SHOCKWAVE][3]);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r2, =Boss7__hitboxes
	mov r3, r1
	ldrsh ip, [r2, #0x4e]
	rsb r1, r3, #0
	add r0, r0, #0xf8
	str ip, [sp]
	ldrsh r2, [r2, #0x4a]
	mov r1, r1, lsl #0x10
	add r0, r0, #0x400
	mov r1, r1, asr #0x10
	bl ObjRect__SetBox2D
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Gives the hip's attack box its own size again.
NONMATCH_FUNC void Boss7Whisker__ResetShockwave(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->shockwaveWidth = 0;
    ObjRect__SetBox2D(&work->hipColliders[1].rect, Boss7__hitboxes[BOSS7WHISKER_BOX_SHOCKWAVE][0], Boss7__hitboxes[BOSS7WHISKER_BOX_SHOCKWAVE][1], Boss7__hitboxes[BOSS7WHISKER_BOX_SHOCKWAVE][2],
                      Boss7__hitboxes[BOSS7WHISKER_BOX_SHOCKWAVE][3]);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	add r1, r0, #0x500
	mov r2, #0
	ldr r3, =Boss7__hitboxes
	strh r2, [r1, #0x78]
	ldrsh r1, [r3, #0x4e]
	add r0, r0, #0xf8
	add r0, r0, #0x400
	str r1, [sp]
	ldrsh r1, [r3, #0x48]
	ldrsh r2, [r3, #0x4a]
	ldrsh r3, [r3, #0x4c]
	bl ObjRect__SetBox2D
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Goes back to standing (or running, if it still moves).
NONMATCH_FUNC void Boss7Whisker__Action_21611C4(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__SetBoxesNormal(work);

    if (work->gameWork.objWork.velocity.x != 0)
    {
        Boss7Whisker__Action_Run(work);
        return;
    }

    switch (work->gameWork.actionState)
    {
        case BOSS7WHISKER_ACTION_STAND:
            Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_STAND, TRUE);
            break;

        case BOSS7WHISKER_ACTION_TURN:
        case BOSS7WHISKER_ACTION_RUN_START:
        case BOSS7WHISKER_ACTION_RUN:
            Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_RUN_STOP, FALSE);
            break;

        case BOSS7WHISKER_ACTION_TEAM_WAIT:
            Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_STAND, TRUE);
            break;

        default:
            if (Boss7Whisker__CheckAnimFinished(work))
                Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_STAND, TRUE);
            break;
    }

    work->state = Boss7Whisker__State_Stand;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__SetBoxesNormal
	ldr r0, [r4, #0x98]
	cmp r0, #0
	beq _021611E8
	mov r0, r4
	bl Boss7Whisker__Action_Run
	ldmia sp!, {r4, pc}
_021611E8:
	add r0, r4, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #3
	bgt _02161214
	cmp r0, #0
	addge pc, pc, r0, lsl #2
	b _0216125C
_02161204:
	b _02161220
	b _02161234
	b _02161234
	b _02161234
_02161214:
	cmp r0, #0x25
	beq _02161248
	b _0216125C
_02161220:
	mov r0, r4
	mov r1, #0
	mov r2, #1
	bl Boss7Whisker__SetAction
	b _0216127C
_02161234:
	mov r0, r4
	mov r1, #4
	mov r2, #0
	bl Boss7Whisker__SetAction
	b _0216127C
_02161248:
	mov r0, r4
	mov r1, #0
	mov r2, #1
	bl Boss7Whisker__SetAction
	b _0216127C
_0216125C:
	mov r0, r4
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	beq _0216127C
	mov r0, r4
	mov r1, #0
	mov r2, #1
	bl Boss7Whisker__SetAction
_0216127C:
	ldr r0, =Boss7Whisker__State_Stand
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Standing: waits for a press.
NONMATCH_FUNC void Boss7Whisker__State_Stand(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    u16 buttons;

    if (work->gameWork.actionState == BOSS7WHISKER_ACTION_RUN_STOP && Boss7Whisker__CheckAnimFinished(work))
        Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_STAND, TRUE);

    if (Boss7Stage__CheckWhiskerOnGround(&work->gameWork.objWork))
    {
        Boss7Whisker__Action_Fall(work);
        return;
    }

    buttons = work->input.btnDown;

    if ((buttons & PAD_BUTTON_B) != 0 && (buttons & PAD_KEY_UP) != 0)
        Boss7Whisker__Action_HipAttack(work);
    else if ((buttons & PAD_BUTTON_B) != 0 && (buttons & PAD_KEY_DOWN) != 0)
        Boss7Whisker__Action_DropDown(work);
    else if ((work->input.btnPress & PAD_BUTTON_B) != 0)
        Boss7Whisker__Action_Jump(work);
    else if ((buttons & (PAD_KEY_RIGHT | PAD_KEY_LEFT)) != 0 || work->gameWork.objWork.velocity.x != 0)
        Boss7Whisker__Action_Run(work);
    else if ((buttons & PAD_BUTTON_X) != 0 && (buttons & PAD_KEY_UP) != 0)
        Boss7Whisker__Action_FlameHigh(work);
    else if ((buttons & PAD_BUTTON_X) != 0)
        Boss7Whisker__Action_Flame(work);
    else if ((buttons & PAD_BUTTON_A) != 0 && (buttons & PAD_KEY_UP) != 0)
        Boss7Whisker__Action_Rockets(work);
    else if ((buttons & PAD_BUTTON_A) != 0)
        Boss7Whisker__Action_Rocket(work);
    else if ((buttons & PAD_BUTTON_Y) != 0 && (buttons & PAD_KEY_UP) != 0)
        Boss7Whisker__Action_TeamAttack(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	ldrh r1, [r1, #0x58]
	cmp r1, #4
	bne _021612C0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	beq _021612C0
	mov r0, r4
	mov r1, #0
	mov r2, #1
	bl Boss7Whisker__SetAction
_021612C0:
	mov r0, r4
	bl Boss7Stage__CheckWhiskerOnGround
	cmp r0, #0
	beq _021612DC
	mov r0, r4
	bl Boss7Whisker__Action_Fall
	ldmia sp!, {r4, pc}
_021612DC:
	add r0, r4, #0x300
	ldrh r1, [r0, #0x74]
	ands r0, r1, #2
	beq _02161300
	tst r1, #0x40
	beq _02161300
	mov r0, r4
	bl Boss7Whisker__Action_HipAttack
	ldmia sp!, {r4, pc}
_02161300:
	cmp r0, #0
	beq _0216131C
	tst r1, #0x80
	beq _0216131C
	mov r0, r4
	bl Boss7Whisker__Action_DropDown
	ldmia sp!, {r4, pc}
_0216131C:
	add r0, r4, #0x300
	ldrh r0, [r0, #0x78]
	tst r0, #2
	beq _02161338
	mov r0, r4
	bl Boss7Whisker__Action_Jump
	ldmia sp!, {r4, pc}
_02161338:
	tst r1, #0x30
	ldreq r0, [r4, #0x98]
	cmpeq r0, #0
	beq _02161354
	mov r0, r4
	bl Boss7Whisker__Action_Run
	ldmia sp!, {r4, pc}
_02161354:
	ands r0, r1, #0x400
	beq _02161370
	tst r1, #0x40
	beq _02161370
	mov r0, r4
	bl Boss7Whisker__Action_FlameHigh
	ldmia sp!, {r4, pc}
_02161370:
	cmp r0, #0
	beq _02161384
	mov r0, r4
	bl Boss7Whisker__Action_Flame
	ldmia sp!, {r4, pc}
_02161384:
	ands r0, r1, #1
	beq _021613A0
	tst r1, #0x40
	beq _021613A0
	mov r0, r4
	bl Boss7Whisker__Action_Rockets
	ldmia sp!, {r4, pc}
_021613A0:
	cmp r0, #0
	beq _021613B4
	mov r0, r4
	bl Boss7Whisker__Action_Rocket
	ldmia sp!, {r4, pc}
_021613B4:
	tst r1, #0x800
	ldmeqia sp!, {r4, pc}
	tst r1, #0x40
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Whisker__Action_TeamAttack
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Leaves the ground without jumping.
NONMATCH_FUNC void Boss7Whisker__Action_Fall(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->state = Boss7Whisker__State_StartFall;
    work->bossFlags |= BOSS7_FLAG_FALLING;
#else
    // clang-format off
	ldr r2, [r0, #0x20]
	ldr r1, =Boss7Whisker__State_StartFall
	orr r2, r2, #4
	str r2, [r0, #0x20]
	ldr r2, [r0, #0x1c]
	orr r2, r2, #0x10
	orr r2, r2, #0x8000
	str r2, [r0, #0x1c]
	str r1, [r0, #0x3cc]
	ldr r1, [r0, #0x3d4]
	orr r1, r1, #1
	str r1, [r0, #0x3d4]
	bx lr
// clang-format on
#endif
}

// Jumps.
NONMATCH_FUNC void Boss7Whisker__Action_Jump(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_JUMP_START, FALSE);
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->state                      = Boss7Whisker__State_JumpStart;
    work->gameWork.objWork.userTimer = 0;
    work->gameWork.objWork.userWork  = 0;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r2, #0
	str r2, [r4, #0x98]
	mov r1, #5
	bl Boss7Whisker__SetAction
	ldr r1, [r4, #0x1c]
	ldr r0, =Boss7Whisker__State_JumpStart
	orr r1, r1, #0x10
	orr r1, r1, #0x8000
	str r1, [r4, #0x1c]
	str r0, [r4, #0x3cc]
	mov r0, #0
	str r0, [r4, #0x2c]
	str r0, [r4, #0x28]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_JumpStart(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (!Boss7Whisker__CheckAnimFinished(work))
        return;

    PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7WHISKER_SFX_JUMP);
    work->state = Boss7Whisker__State_JumpLaunch;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r1, #0
	mov r0, #0xe1
	str r1, [sp]
	sub r1, r0, #0xe2
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, =Boss7Whisker__State_JumpLaunch
	str r0, [r4, #0x3cc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_JumpLaunch(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__HandleAirMovement(work);
    work->gameWork.objWork.velocity.y = BOSS7WHISKER_JUMP_SPEED;
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_JUMP_RISE, TRUE);
    work->state = Boss7Whisker__State_JumpRise;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__HandleAirMovement
	mov r3, #0xa000
	rsb r3, r3, #0
	mov r0, r4
	mov r1, #6
	mov r2, #1
	str r3, [r4, #0x9c]
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_JumpRise
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Rising: letting go of the button cuts the jump short.
NONMATCH_FUNC void Boss7Whisker__State_JumpRise(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__HandleAirMovement(work);

    if ((work->input.btnDown & PAD_BUTTON_B) == 0)
    {
        work->gameWork.objWork.velocity.y = BOSS7WHISKER_SHORT_HOP_SPEED;
        work->state                       = Boss7Whisker__State_StartApex;
    }

    if (work->gameWork.objWork.velocity.y >= 0)
        work->state = Boss7Whisker__State_StartApex;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__HandleAirMovement
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #2
	bne _02161508
	mov r1, #0x3000
	rsb r1, r1, #0
	ldr r0, =Boss7Whisker__State_StartApex
	str r1, [r4, #0x9c]
	str r0, [r4, #0x3cc]
_02161508:
	ldr r0, [r4, #0x9c]
	cmp r0, #0
	ldrge r0, =Boss7Whisker__State_StartApex
	strge r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartApex(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__HandleAirMovement(work);
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_JUMP_APEX, FALSE);
    work->state = Boss7Whisker__State_Apex;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__HandleAirMovement
	mov r0, r4
	mov r1, #7
	mov r2, #0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_Apex
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_Apex(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__HandleAirMovement(work);

    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_StartFall;

    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
        work->state = Boss7Whisker__State_StartLand;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__HandleAirMovement
	mov r0, r4
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_StartFall
	strne r0, [r4, #0x3cc]
	ldr r0, [r4, #0x1c]
	tst r0, #1
	ldrne r0, =Boss7Whisker__State_StartLand
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartFall(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__HandleAirMovement(work);
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_FALL, TRUE);
    work->state = Boss7Whisker__State_Fall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__HandleAirMovement
	mov r0, r4
	mov r1, #8
	mov r2, #1
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_Fall
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_Fall(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__HandleAirMovement(work);

    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
        work->state = Boss7Whisker__State_StartLand;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__HandleAirMovement
	ldr r0, [r4, #0x1c]
	tst r0, #1
	ldrne r0, =Boss7Whisker__State_StartLand
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartLand(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_LAND, FALSE);
    work->gameWork.objWork.velocity.x = 0;
    work->state                       = Boss7Whisker__State_Land;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #9
	mov r2, #0
	mov r4, r0
	bl Boss7Whisker__SetAction
	mov r1, #0
	ldr r0, =Boss7Whisker__State_Land
	str r1, [r4, #0x98]
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_Land(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
        Boss7Whisker__Action_21611C4(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Whisker__Action_21611C4
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Drops through the floor it stands on, to the other collision plane.
NONMATCH_FUNC void Boss7Whisker__Action_DropDown(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_JUMP_APEX, FALSE);
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->gameWork.objWork.flag &= ~STAGE_TASK_FLAG_ON_PLANE_B;
    work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
    work->state = Boss7Whisker__State_DropStart;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r2, #0
	str r2, [r4, #0x98]
	mov r1, #7
	bl Boss7Whisker__SetAction
	ldr r1, [r4, #0x1c]
	ldr r0, =Boss7Whisker__State_DropStart
	orr r1, r1, #0x10
	orr r1, r1, #0x8000
	str r1, [r4, #0x1c]
	ldr r1, [r4, #0x18]
	bic r1, r1, #1
	str r1, [r4, #0x18]
	ldr r1, [r4, #0x1c]
	bic r1, r1, #1
	str r1, [r4, #0x1c]
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_DropStart(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__HandleAirMovement(work);

    if ((work->input.btnDown & PAD_BUTTON_B) == 0)
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;

    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_StartDropFall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__HandleAirMovement
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #2
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #1
	streq r0, [r4, #0x18]
	mov r0, r4
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_StartDropFall
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartDropFall(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__HandleAirMovement(work);

    if ((work->input.btnDown & PAD_BUTTON_B) == 0)
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;

    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_FALL, TRUE);
    work->state = Boss7Whisker__State_DropFall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__HandleAirMovement
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	mov r1, #8
	mov r2, #1
	tst r0, #2
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #1
	streq r0, [r4, #0x18]
	mov r0, r4
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_DropFall
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_DropFall(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__HandleAirMovement(work);

    if ((work->input.btnDown & PAD_BUTTON_B) == 0)
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;

    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
        work->state = Boss7Whisker__State_StartDropLand;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__HandleAirMovement
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #2
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #1
	streq r0, [r4, #0x18]
	ldr r0, [r4, #0x1c]
	tst r0, #1
	ldrne r0, =Boss7Whisker__State_StartDropLand
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartDropLand(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_LAND, FALSE);
    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;
    work->state = Boss7Whisker__State_DropLand;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #9
	mov r2, #0
	mov r4, r0
	bl Boss7Whisker__SetAction
	mov r0, #0
	str r0, [r4, #0x98]
	ldr r1, [r4, #0x18]
	ldr r0, =Boss7Whisker__State_DropLand
	orr r1, r1, #1
	str r1, [r4, #0x18]
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_DropLand(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
        Boss7Whisker__Action_21611C4(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Whisker__Action_21611C4
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts or keeps running, turning round first when it has to.
NONMATCH_FUNC void Boss7Whisker__Action_Run(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    u32 facingRight = work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X;

    if ((facingRight != 0 && (work->input.btnDown & PAD_KEY_LEFT) != 0) || (facingRight == 0 && (work->input.btnDown & PAD_KEY_RIGHT) != 0))
    {
        Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_TURN, FALSE);
    }
    else if (work->gameWork.actionState == BOSS7WHISKER_ACTION_TURN)
    {
        Boss7Whisker__Func_215F138(work);
    }
    else if (work->gameWork.actionState == BOSS7WHISKER_ACTION_RUN_START)
    {
        Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_RUN, TRUE);
    }
    else if (work->gameWork.objWork.velocity.x == 0 || work->gameWork.actionState != BOSS7WHISKER_ACTION_RUN_STOP)
    {
        Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_RUN_START, FALSE);
    }

    if (work->gameWork.actionState == BOSS7WHISKER_ACTION_TURN)
    {
        if ((work->input.btnDown & PAD_KEY_LEFT) != 0)
            work->bossFlags |= BOSS7_FLAG_TURN_LEFT;
        else if ((work->input.btnDown & PAD_KEY_RIGHT) != 0)
            work->bossFlags &= ~BOSS7_FLAG_TURN_LEFT;
    }

    work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_IS_FALLING;
    work->state = Boss7Whisker__State_Run;
    Boss7Whisker__HandleRunMovement(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x20]
	ands r1, r0, #1
	beq _021617B0
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #0x20
	bne _021617C8
_021617B0:
	cmp r1, #0
	bne _021617DC
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #0x10
	beq _021617DC
_021617C8:
	mov r0, r4
	mov r1, #1
	mov r2, #0
	bl Boss7Whisker__SetAction
	b _02161838
_021617DC:
	add r0, r4, #0x300
	ldrh r1, [r0, #0x58]
	cmp r1, #1
	bne _021617F8
	mov r0, r4
	bl Boss7Whisker__Func_215F138
	b _02161838
_021617F8:
	cmp r1, #2
	bne _02161814
	mov r0, r4
	mov r1, #3
	mov r2, #1
	bl Boss7Whisker__SetAction
	b _02161838
_02161814:
	ldr r0, [r4, #0x98]
	cmp r0, #0
	beq _02161828
	cmp r1, #4
	beq _02161838
_02161828:
	mov r0, r4
	mov r1, #2
	mov r2, #0
	bl Boss7Whisker__SetAction
_02161838:
	add r0, r4, #0x300
	ldrh r1, [r0, #0x58]
	cmp r1, #1
	bne _02161874
	ldrh r0, [r0, #0x74]
	tst r0, #0x20
	beq _02161864
	ldr r0, [r4, #0x3d4]
	orr r0, r0, #2
	str r0, [r4, #0x3d4]
	b _02161874
_02161864:
	tst r0, #0x10
	ldrne r0, [r4, #0x3d4]
	bicne r0, r0, #2
	strne r0, [r4, #0x3d4]
_02161874:
	ldr r0, [r4, #0x1c]
	ldr r1, =Boss7Whisker__State_Run
	bic r0, r0, #0x10
	str r0, [r4, #0x1c]
	mov r0, r4
	str r1, [r4, #0x3cc]
	bl Boss7Whisker__HandleRunMovement
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_Run(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    u16 buttons;

    if (work->gameWork.actionState == BOSS7WHISKER_ACTION_RUN)
    {
        fx32 frame = work->aniBody.currentAnimObj[B3D_ANIM_JOINT_ANIM]->frame;

        // the two steps of the cycle
        if (frame == FX32_ONE || frame == FX32_FROM_WHOLE(50))
            PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7WHISKER_SFX_RUN);
    }

    buttons = work->input.btnDown;
    if (((buttons & PAD_KEY_LEFT) != 0 && work->gameWork.objWork.velocity.x > 0) || ((buttons & PAD_KEY_RIGHT) != 0 && work->gameWork.objWork.velocity.x < 0))
    {
        if ((buttons & PAD_KEY_LEFT) != 0)
            work->bossFlags |= BOSS7_FLAG_TURN_LEFT;
        else if ((buttons & PAD_KEY_RIGHT) != 0)
            work->bossFlags &= ~BOSS7_FLAG_TURN_LEFT;

        if (work->gameWork.actionState == BOSS7WHISKER_ACTION_TURN)
        {
            Boss7Stage__WhiskerFunc_215E1B0(work);
            Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_RUN, TRUE);
        }
    }

    if (work->gameWork.actionState == BOSS7WHISKER_ACTION_TURN)
    {
        if ((work->input.btnDown & PAD_KEY_LEFT) != 0)
            work->bossFlags |= BOSS7_FLAG_TURN_LEFT;
        else if ((work->input.btnDown & PAD_KEY_RIGHT) != 0)
            work->bossFlags &= ~BOSS7_FLAG_TURN_LEFT;
    }

    if (Boss7Stage__CheckWhiskerOnGround(&work->gameWork.objWork))
    {
        Boss7Stage__WhiskerFunc_215E1B0(work);
        Boss7Whisker__Action_Fall(work);
        return;
    }

    if (work->gameWork.actionState == BOSS7WHISKER_ACTION_TURN)
    {
        if (Boss7Whisker__Func_215F1A0(work))
        {
            Boss7Stage__WhiskerFunc_215E1B0(work);

            if (work->gameWork.objWork.velocity.x == 0 && work->gameWork.objWork.velocity.z == 0)
            {
                Boss7Whisker__Action_21611C4(work);
                return;
            }

            Boss7Whisker__Func_215F138(work);
        }
    }
    else if (work->gameWork.objWork.velocity.x == 0 && (work->input.btnDown & (PAD_KEY_RIGHT | PAD_KEY_LEFT)) == 0)
    {
        Boss7Stage__WhiskerFunc_215E1B0(work);
        Boss7Whisker__Action_21611C4(work);
        return;
    }
    else if (work->gameWork.actionState == BOSS7WHISKER_ACTION_RUN_START)
    {
        if (Boss7Whisker__CheckAnimFinished(work))
        {
            Boss7Stage__WhiskerFunc_215E1B0(work);
            Boss7Whisker__Func_215F138(work);
        }
    }
    else if (work->gameWork.actionState == BOSS7WHISKER_ACTION_RUN_STOP)
    {
        if ((work->input.btnDown & (PAD_KEY_RIGHT | PAD_KEY_LEFT)) != 0)
        {
            Boss7Stage__WhiskerFunc_215E1B0(work);
            Boss7Whisker__Func_215F138(work);
        }
        else if (Boss7Whisker__CheckAnimFinished(work))
        {
            Boss7Stage__WhiskerFunc_215E1B0(work);
            Boss7Whisker__Action_21611C4(work);
        }
    }

    Boss7Whisker__HandleRunMovement(work);

    buttons = work->input.btnDown;

    if ((buttons & PAD_BUTTON_B) != 0 && (buttons & PAD_KEY_UP) != 0)
    {
        Boss7Stage__WhiskerFunc_215E1B0(work);
        Boss7Whisker__Action_HipAttack(work);
    }
    else if ((buttons & PAD_BUTTON_B) != 0 && (buttons & PAD_KEY_DOWN) != 0)
    {
        Boss7Stage__WhiskerFunc_215E1B0(work);
        Boss7Whisker__Action_DropDown(work);
    }
    else if ((work->input.btnPress & PAD_BUTTON_B) != 0)
    {
        Boss7Stage__WhiskerFunc_215E1B0(work);
        Boss7Whisker__Action_Jump(work);
    }
    else if ((buttons & PAD_BUTTON_X) != 0 && (buttons & PAD_KEY_UP) != 0)
    {
        Boss7Stage__WhiskerFunc_215E1B0(work);
        Boss7Whisker__Action_FlameHigh(work);
    }
    else if ((buttons & PAD_BUTTON_X) != 0)
    {
        Boss7Stage__WhiskerFunc_215E1B0(work);
        Boss7Whisker__Action_Flame(work);
    }
    else if ((buttons & PAD_BUTTON_A) != 0 && (buttons & PAD_KEY_UP) != 0)
    {
        Boss7Stage__WhiskerFunc_215E1B0(work);
        Boss7Whisker__Action_Rockets(work);
    }
    else if ((buttons & PAD_BUTTON_A) != 0)
    {
        Boss7Stage__WhiskerFunc_215E1B0(work);
        Boss7Whisker__Action_Rocket(work);
    }
    else if ((buttons & PAD_BUTTON_Y) != 0 && (buttons & PAD_KEY_UP) != 0)
    {
        Boss7Stage__WhiskerFunc_215E1B0(work);
        Boss7Whisker__Action_TeamAttack(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	add r0, r4, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #3
	bne _021618EC
	ldr r0, [r4, #0xb30]
	ldr r0, [r0, #0]
	cmp r0, #0x1000
	cmpne r0, #0x32000
	bne _021618EC
	mov r1, #0
	mov r0, #0xe0
	str r1, [sp]
	sub r1, r0, #0xe1
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_021618EC:
	add r0, r4, #0x300
	ldrh r1, [r0, #0x74]
	ands r2, r1, #0x20
	beq _02161908
	ldr r0, [r4, #0x98]
	cmp r0, #0
	bgt _0216191C
_02161908:
	tst r1, #0x10
	beq _0216196C
	ldr r0, [r4, #0x98]
	cmp r0, #0
	bge _0216196C
_0216191C:
	cmp r2, #0
	beq _02161934
	ldr r0, [r4, #0x3d4]
	orr r0, r0, #2
	str r0, [r4, #0x3d4]
	b _02161944
_02161934:
	tst r1, #0x10
	ldrne r0, [r4, #0x3d4]
	bicne r0, r0, #2
	strne r0, [r4, #0x3d4]
_02161944:
	add r0, r4, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #1
	bne _0216196C
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E1B0
	mov r0, r4
	mov r1, #3
	mov r2, #1
	bl Boss7Whisker__SetAction
_0216196C:
	add r0, r4, #0x300
	ldrh r1, [r0, #0x58]
	cmp r1, #1
	bne _021619A8
	ldrh r0, [r0, #0x74]
	tst r0, #0x20
	beq _02161998
	ldr r0, [r4, #0x3d4]
	orr r0, r0, #2
	str r0, [r4, #0x3d4]
	b _021619A8
_02161998:
	tst r0, #0x10
	ldrne r0, [r4, #0x3d4]
	bicne r0, r0, #2
	strne r0, [r4, #0x3d4]
_021619A8:
	mov r0, r4
	bl Boss7Stage__CheckWhiskerOnGround
	cmp r0, #0
	beq _021619D0
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E1B0
	mov r0, r4
	bl Boss7Whisker__Action_Fall
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_021619D0:
	add r0, r4, #0x300
	ldrh r2, [r0, #0x58]
	cmp r2, #1
	bne _02161A24
	mov r0, r4
	bl Boss7Whisker__Func_215F1A0
	cmp r0, #0
	beq _02161AC8
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E1B0
	ldr r0, [r4, #0x98]
	cmp r0, #0
	ldreq r0, [r4, #0xa0]
	cmpeq r0, #0
	mov r0, r4
	bne _02161A1C
	bl Boss7Whisker__Action_21611C4
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02161A1C:
	bl Boss7Whisker__Func_215F138
	b _02161AC8
_02161A24:
	ldr r1, [r4, #0x98]
	cmp r1, #0
	bne _02161A54
	ldrh r0, [r0, #0x74]
	tst r0, #0x30
	bne _02161A54
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E1B0
	mov r0, r4
	bl Boss7Whisker__Action_21611C4
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02161A54:
	cmp r2, #2
	bne _02161A80
	mov r0, r4
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	beq _02161AC8
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E1B0
	mov r0, r4
	bl Boss7Whisker__Func_215F138
	b _02161AC8
_02161A80:
	cmp r2, #4
	bne _02161AC8
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #0x30
	mov r0, r4
	beq _02161AAC
	bl Boss7Stage__WhiskerFunc_215E1B0
	mov r0, r4
	bl Boss7Whisker__Func_215F138
	b _02161AC8
_02161AAC:
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	beq _02161AC8
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E1B0
	mov r0, r4
	bl Boss7Whisker__Action_21611C4
_02161AC8:
	mov r0, r4
	bl Boss7Whisker__HandleRunMovement
	add r0, r4, #0x300
	ldrh r1, [r0, #0x74]
	ands r0, r1, #2
	beq _02161B00
	tst r1, #0x40
	beq _02161B00
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E1B0
	mov r0, r4
	bl Boss7Whisker__Action_HipAttack
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02161B00:
	cmp r0, #0
	beq _02161B28
	tst r1, #0x80
	beq _02161B28
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E1B0
	mov r0, r4
	bl Boss7Whisker__Action_DropDown
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02161B28:
	add r0, r4, #0x300
	ldrh r0, [r0, #0x78]
	tst r0, #2
	beq _02161B50
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E1B0
	mov r0, r4
	bl Boss7Whisker__Action_Jump
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02161B50:
	ands r0, r1, #0x400
	beq _02161B78
	tst r1, #0x40
	beq _02161B78
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E1B0
	mov r0, r4
	bl Boss7Whisker__Action_FlameHigh
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02161B78:
	cmp r0, #0
	beq _02161B98
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E1B0
	mov r0, r4
	bl Boss7Whisker__Action_Flame
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02161B98:
	ands r0, r1, #1
	beq _02161BC0
	tst r1, #0x40
	beq _02161BC0
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E1B0
	mov r0, r4
	bl Boss7Whisker__Action_Rockets
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02161BC0:
	cmp r0, #0
	beq _02161BE0
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E1B0
	mov r0, r4
	bl Boss7Whisker__Action_Rocket
	add sp, sp, #8
	ldmia sp!, {r4, pc}
_02161BE0:
	tst r1, #0x800
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	tst r1, #0x40
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__WhiskerFunc_215E1B0
	mov r0, r4
	bl Boss7Whisker__Action_TeamAttack
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Whether the hip attack has come down to near the height it aimed at.
NONMATCH_FUNC BOOL Boss7Whisker__HasDroppedToTarget(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    return work->targetPos.y - BOSS7WHISKER_HIPATTACK_LOW < work->gameWork.objWork.position.y;
#else
    // clang-format off
	ldr r1, [r0, #0x3dc]
	ldr r0, [r0, #0x48]
	sub r1, r1, #0x10000
	cmp r1, r0
	movlt r0, #1
	movge r0, #0
	bx lr
// clang-format on
#endif
}

// Leaps over the player to come down seat first.
NONMATCH_FUNC void Boss7Whisker__Action_HipAttack(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    work->targetPos                   = gPlayer->objWork.position;
    Boss7Whisker__SetBoxesGuard(work);
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_HIPATTACK_START, FALSE);
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->state = Boss7Whisker__State_HipAttackStart;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0
	ldr r0, =gPlayer
	str r1, [r4, #0x98]
	ldr r0, [r0, #0]
	add r3, r4, #0x3d8
	add r0, r0, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r4
	bl Boss7Whisker__SetBoxesGuard
	mov r0, r4
	mov r1, #0xa
	mov r2, #0
	bl Boss7Whisker__SetAction
	ldr r1, [r4, #0x1c]
	ldr r0, =Boss7Whisker__State_HipAttackStart
	orr r1, r1, #0x10
	orr r1, r1, #0x8000
	str r1, [r4, #0x1c]
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_HipAttackStart(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_HipAttackLaunch;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_HipAttackLaunch
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_HipAttackLaunch(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    VecFx32 target;
    VecFx32 distance;

    PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7WHISKER_SFX_JUMP);
    Boss7Whisker__PlayAttackVoiceClip(work);
    Boss7Whisker__FaceVelocity(work);

    target = work->targetPos;
    target.y -= BOSS7WHISKER_HIPATTACK_HEIGHT;
    VEC_Subtract(&target, &work->gameWork.objWork.position, &distance);
    work->gameWork.objWork.velocity.x = distance.x >> BOSS7WHISKER_HIPATTACK_STEPS;
    work->gameWork.objWork.velocity.y = distance.y >> BOSS7WHISKER_HIPATTACK_STEPS;
    if (work->gameWork.objWork.velocity.y >= 0)
        work->gameWork.objWork.velocity.y = -(work->gameWork.objWork.velocity.y << 1);

    work->gameWork.objWork.flag &= ~STAGE_TASK_FLAG_ON_PLANE_B;
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_HIPATTACK_LEAP, TRUE);
    work->state = Boss7Whisker__State_HipAttackLeap;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #0x20
	mov r1, #0
	mov r2, #0xe1
	str r1, [sp]
	sub r1, r2, #0xe2
	str r2, [sp, #4]
	mov r4, r0
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r0, r4
	bl Boss7Whisker__PlayAttackVoiceClip
	mov r0, r4
	bl Boss7Whisker__FaceVelocity
	add r0, r4, #0x3d8
	add r3, sp, #0x14
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r2, [sp, #0x18]
	mov r0, r3
	sub r2, r2, #0x1b0000
	str r2, [sp, #0x18]
	add r1, r4, #0x44
	add r2, sp, #8
	bl VEC_Subtract
	ldr r0, [sp, #8]
	mov r2, #1
	mov r0, r0, asr #6
	str r0, [r4, #0x98]
	ldr r0, [sp, #0xc]
	movs r0, r0, asr #6
	str r0, [r4, #0x9c]
	movpl r0, r0, lsl #1
	rsbpl r0, r0, #0
	strpl r0, [r4, #0x9c]
	ldr r1, [r4, #0x18]
	mov r0, r4
	bic r3, r1, #1
	mov r1, #0xb
	str r3, [r4, #0x18]
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_HipAttackLeap
	str r0, [r4, #0x3cc]
	add sp, sp, #0x20
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Flies up until the button is let go.
NONMATCH_FUNC void Boss7Whisker__State_HipAttackLeap(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__FaceVelocity(work);

    if ((work->input.btnDown & PAD_BUTTON_B) == 0)
    {
        work->gameWork.objWork.velocity.z = 0;
        work->gameWork.objWork.velocity.y = 0;
        work->gameWork.objWork.velocity.x = 0;
        work->state                       = Boss7Whisker__State_StartHipAttackTurnOver;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__FaceVelocity
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #2
	ldmneia sp!, {r4, pc}
	mov r1, #0
	str r1, [r4, #0xa0]
	str r1, [r4, #0x9c]
	ldr r0, =Boss7Whisker__State_StartHipAttackTurnOver
	str r1, [r4, #0x98]
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartHipAttackTurnOver(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7WHISKER_SFX_HOVER);
    work->gameWork.objWork.velocity.z = 0;
    work->gameWork.objWork.velocity.y = 0;
    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_HIPATTACK_TURNOVER, FALSE);
    work->state = Boss7Whisker__State_HipAttackTurnOver;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	mov r2, #0xe3
	str r1, [sp]
	sub r1, r2, #0xe4
	str r2, [sp, #4]
	mov r4, r0
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r2, #0
	str r2, [r4, #0xa0]
	str r2, [r4, #0x9c]
	str r2, [r4, #0x98]
	ldr r1, [r4, #0x1c]
	mov r0, r4
	bic r3, r1, #0x80
	mov r1, #0xc
	str r3, [r4, #0x1c]
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_HipAttackTurnOver
	str r0, [r4, #0x3cc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_HipAttackTurnOver(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_StartHipAttackSpin;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_StartHipAttackSpin
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartHipAttackSpin(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->aniBody.speedMultiplier = BOSS7WHISKER_HIPATTACK_SPIN_FAST;
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_HIPATTACK_SPIN, TRUE);
    work->state = Boss7Whisker__State_HipAttackSpin;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r3, #0x4000
	mov r1, #0xd
	mov r2, #1
	str r3, [r4, #0xb64]
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_HipAttackSpin
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Spins in the air while up is held.
NONMATCH_FUNC void Boss7Whisker__State_HipAttackSpin(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if ((work->input.btnDown & PAD_KEY_UP) == 0)
    {
        work->aniBody.speedMultiplier = FX32_ONE;
        work->state                   = Boss7Whisker__State_StartHipAttackDrop;
    }
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r1, [r1, #0x74]
	tst r1, #0x40
	bxne lr
	mov r2, #0x1000
	ldr r1, =Boss7Whisker__State_StartHipAttackDrop
	str r2, [r0, #0xb64]
	str r1, [r0, #0x3cc]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartHipAttackDrop(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__SetBoxesAttack(work);
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_HIPATTACK_DROP_START, FALSE);
    work->state = Boss7Whisker__State_HipAttackDropStart;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__SetBoxesAttack
	mov r0, r4
	mov r1, #0xe
	mov r2, #0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_HipAttackDropStart
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_HipAttackDropStart(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__HasDroppedToTarget(work))
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;

    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_StartHipAttackFall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__HasDroppedToTarget
	cmp r0, #0
	ldrne r0, [r4, #0x18]
	orrne r0, r0, #1
	strne r0, [r4, #0x18]
	mov r0, r4
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_StartHipAttackFall
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartHipAttackFall(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    work->gameWork.objWork.velocity.y = BOSS7WHISKER_HIPATTACK_DROP;
    Boss7Whisker__SetBoxesAttack(work);
    work->shockwaveWidth = 0;
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_HIPATTACK_DROP, TRUE);

    if (Boss7Whisker__HasDroppedToTarget(work))
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;

    work->state = Boss7Whisker__State_HipAttackFall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r2, [r4, #0x1c]
	mov r1, #0xa000
	orr r2, r2, #0x80
	str r2, [r4, #0x1c]
	str r1, [r4, #0x9c]
	bl Boss7Whisker__SetBoxesAttack
	mov r0, r4
	add r3, r4, #0x500
	mov ip, #0
	mov r1, #0xf
	mov r2, #1
	strh ip, [r3, #0x78]
	bl Boss7Whisker__SetAction
	mov r0, r4
	bl Boss7Whisker__HasDroppedToTarget
	cmp r0, #0
	ldrne r0, [r4, #0x18]
	orrne r0, r0, #1
	strne r0, [r4, #0x18]
	ldr r0, =Boss7Whisker__State_HipAttackFall
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_HipAttackFall(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__HasDroppedToTarget(work))
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;

    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
        work->state = Boss7Whisker__State_HipAttackImpact;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__HasDroppedToTarget
	cmp r0, #0
	ldrne r0, [r4, #0x18]
	orrne r0, r0, #1
	strne r0, [r4, #0x18]
	ldr r0, [r4, #0x1c]
	tst r0, #1
	ldrne r0, =Boss7Whisker__State_HipAttackImpact
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_HipAttackImpact(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    BossFX__CreateRivalHipatk(BOSSFX3D_FLAG_NONE, work->gameWork.objWork.position.x, -work->gameWork.objWork.position.y, work->gameWork.objWork.position.z);
    PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7WHISKER_SFX_IMPACT);
    work->bossFlags |= BOSS7_FLAG_ATTACKING;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;
    Boss7Whisker__SetBoxesImpact(work);
    work->shockwaveWidth = BOSS7WHISKER_SHOCKWAVE_START;
    Boss7Whisker__SetShockwaveWidth(work, BOSS7WHISKER_SHOCKWAVE_START);
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_HIPATTACK_IMPACT, FALSE);
    work->state = Boss7Whisker__State_HipAttackShockwave;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x48]
	ldr r1, [r4, #0x44]
	rsb r2, r0, #0
	ldr r3, [r4, #0x4c]
	mov r0, #0
	bl BossFX__CreateRivalHipatk
	mov r2, #0
	mov r0, #0xe4
	str r2, [sp]
	sub r1, r0, #0xe5
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r1, [r4, #0x3d4]
	mov r0, r4
	orr r1, r1, #8
	str r1, [r4, #0x3d4]
	ldr r1, [r4, #0x18]
	orr r1, r1, #1
	str r1, [r4, #0x18]
	bl Boss7Whisker__SetBoxesImpact
	mov r1, #0x28
	add r0, r4, #0x500
	strh r1, [r0, #0x78]
	mov r0, r4
	bl Boss7Whisker__SetShockwaveWidth
	mov r0, r4
	mov r1, #0x10
	mov r2, #0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_HipAttackShockwave
	str r0, [r4, #0x3cc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_HipAttackShockwave(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (work->shockwaveWidth < BOSS7WHISKER_SHOCKWAVE_MAX)
        work->shockwaveWidth += BOSS7WHISKER_SHOCKWAVE_STEP;
    else
        work->shockwaveWidth = BOSS7WHISKER_SHOCKWAVE_MAX;

    Boss7Whisker__SetShockwaveWidth(work, work->shockwaveWidth);

    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_StartHipAttackSit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x500
	ldrsh r1, [r0, #0x78]
	cmp r1, #0x1cc
	addlt r1, r1, #0xb
	movge r1, #0x1cc
	strh r1, [r0, #0x78]
	add r0, r4, #0x500
	ldrsh r1, [r0, #0x78]
	mov r0, r4
	bl Boss7Whisker__SetShockwaveWidth
	mov r0, r4
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_StartHipAttackSit
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartHipAttackSit(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__SetBoxesNormal(work);
    Boss7Whisker__ResetShockwave(work);
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_HIPATTACK_SIT, TRUE);
    work->state = Boss7Whisker__State_HipAttackSit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__SetBoxesNormal
	mov r0, r4
	bl Boss7Whisker__ResetShockwave
	mov r0, r4
	mov r1, #0x11
	mov r2, #1
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_HipAttackSit
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_HipAttackSit(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if ((work->input.btnDown & PAD_BUTTON_B) == 0)
        work->state = Boss7Whisker__State_StartHipAttackStand;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r1, [r1, #0x74]
	tst r1, #2
	ldreq r1, =Boss7Whisker__State_StartHipAttackStand
	streq r1, [r0, #0x3cc]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartHipAttackStand(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_HIPATTACK_STAND, FALSE);
    work->state = Boss7Whisker__State_HipAttackStand;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0x12
	mov r2, #0
	mov r4, r0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_HipAttackStand
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_HipAttackStand(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
    {
        work->bossFlags &= ~BOSS7_FLAG_ATTACKING;
        Boss7Whisker__Action_21611C4(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, [r4, #0x3d4]
	mov r0, r4
	bic r1, r1, #8
	str r1, [r4, #0x3d4]
	bl Boss7Whisker__Action_21611C4
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Breathes fire while the button is held.
NONMATCH_FUNC void Boss7Whisker__Action_Flame(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    work->bossFlags |= BOSS7_FLAG_ATTACKING;
    Boss7Whisker__SetBoxesNormal(work);
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_FLAME_START, FALSE);
    Boss7Whisker__PlayAttackVoiceClip(work);
    work->state = Boss7Whisker__State_FlameStart;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0
	str r1, [r4, #0x98]
	ldr r1, [r4, #0x3d4]
	orr r1, r1, #8
	str r1, [r4, #0x3d4]
	bl Boss7Whisker__SetBoxesNormal
	mov r0, r4
	mov r1, #0x13
	mov r2, #0
	bl Boss7Whisker__SetAction
	mov r0, r4
	bl Boss7Whisker__PlayAttackVoiceClip
	ldr r0, =Boss7Whisker__State_FlameStart
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_FlameStart(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_StartFlameAim;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_StartFlameAim
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartFlameAim(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_FLAME_AIM, FALSE);
    work->state = Boss7Whisker__State_FlameAim;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0x14
	mov r2, #0
	mov r4, r0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_FlameAim
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_FlameAim(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (work->aniBody.currentAnimObj[B3D_ANIM_JOINT_ANIM]->frame == FX32_FROM_WHOLE(16))
    {
        PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7WHISKER_SFX_FLAME);
        Boss7Flames__Func_2163D6C(work, 0);
    }

    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_StartFlameHold;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0xb30]
	ldr r0, [r0, #0]
	cmp r0, #0x10000
	bne _021621EC
	mov r1, #0
	mov r0, #0xe5
	str r1, [sp]
	sub r1, r0, #0xe6
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r0, r4
	mov r1, #0
	bl Boss7Flames__Func_2163D6C
_021621EC:
	mov r0, r4
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_StartFlameHold
	strne r0, [r4, #0x3cc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartFlameHold(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_FLAME_HOLD, TRUE);
    work->state = Boss7Whisker__State_FlameHold;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0x15
	mov r2, #1
	mov r4, r0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_FlameHold
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_FlameHold(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if ((work->input.btnDown & PAD_BUTTON_X) == 0)
        work->state = Boss7Whisker__State_StartFlameEnd;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r1, [r1, #0x74]
	tst r1, #0x400
	ldreq r1, =Boss7Whisker__State_StartFlameEnd
	streq r1, [r0, #0x3cc]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartFlameEnd(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Flames__Action_2163E4C(work);
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_FLAME_END, FALSE);
    work->state = Boss7Whisker__State_FlameEnd;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Flames__Action_2163E4C
	mov r0, r4
	mov r1, #0x16
	mov r2, #0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_FlameEnd
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_FlameEnd(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
    {
        work->bossFlags &= ~BOSS7_FLAG_ATTACKING;
        Boss7Whisker__Action_21611C4(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, [r4, #0x3d4]
	mov r0, r4
	bic r1, r1, #8
	str r1, [r4, #0x3d4]
	bl Boss7Whisker__Action_21611C4
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// The same as Action_Flame with up held: the computer asks for it for the other flames.
NONMATCH_FUNC void Boss7Whisker__Action_FlameHigh(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    work->bossFlags |= BOSS7_FLAG_ATTACKING;
    Boss7Whisker__SetBoxesNormal(work);
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_FLAME_START, FALSE);
    Boss7Whisker__PlayAttackVoiceClip(work);
    work->state = Boss7Whisker__State_FlameHighStart;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0
	str r1, [r4, #0x98]
	ldr r1, [r4, #0x3d4]
	orr r1, r1, #8
	str r1, [r4, #0x3d4]
	bl Boss7Whisker__SetBoxesNormal
	mov r0, r4
	mov r1, #0x13
	mov r2, #0
	bl Boss7Whisker__SetAction
	mov r0, r4
	bl Boss7Whisker__PlayAttackVoiceClip
	ldr r0, =Boss7Whisker__State_FlameHighStart
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_FlameHighStart(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_StartFlameHighAim;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_StartFlameHighAim
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartFlameHighAim(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_FLAME_AIM, FALSE);
    work->state = Boss7Whisker__State_FlameHighAim;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0x14
	mov r2, #0
	mov r4, r0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_FlameHighAim
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_FlameHighAim(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (work->aniBody.currentAnimObj[B3D_ANIM_JOINT_ANIM]->frame == FX32_FROM_WHOLE(16))
    {
        PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7WHISKER_SFX_FLAME);
        Boss7Flames__Func_2163D6C(work, 1);
    }

    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_StartFlameHighHold;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0xb30]
	ldr r0, [r0, #0]
	cmp r0, #0x10000
	bne _0216237C
	mov r1, #0
	mov r0, #0xe5
	str r1, [sp]
	sub r1, r0, #0xe6
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r0, r4
	mov r1, #1
	bl Boss7Flames__Func_2163D6C
_0216237C:
	mov r0, r4
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_StartFlameHighHold
	strne r0, [r4, #0x3cc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartFlameHighHold(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_FLAME_HOLD, TRUE);
    work->state = Boss7Whisker__State_FlameHighHold;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0x15
	mov r2, #1
	mov r4, r0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_FlameHighHold
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_FlameHighHold(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if ((work->input.btnDown & PAD_BUTTON_X) == 0)
        work->state = Boss7Whisker__State_StartFlameHighEnd;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r1, [r1, #0x74]
	tst r1, #0x400
	ldreq r1, =Boss7Whisker__State_StartFlameHighEnd
	streq r1, [r0, #0x3cc]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartFlameHighEnd(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Flames__Action_2163E4C(work);
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_FLAME_END, FALSE);
    work->state = Boss7Whisker__State_FlameHighEnd;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Flames__Action_2163E4C
	mov r0, r4
	mov r1, #0x16
	mov r2, #0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_FlameHighEnd
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_FlameHighEnd(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
    {
        work->bossFlags &= ~BOSS7_FLAG_ATTACKING;
        Boss7Whisker__Action_21611C4(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, [r4, #0x3d4]
	mov r0, r4
	bic r1, r1, #8
	str r1, [r4, #0x3d4]
	bl Boss7Whisker__Action_21611C4
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Shoots a fist off as a rocket, taking in any that is still out.
NONMATCH_FUNC void Boss7Whisker__Action_Rocket(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    work->bossFlags |= BOSS7_FLAG_ATTACKING;
    Boss7Whisker__SetBoxesNormal(work);
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_ROCKET_START, FALSE);

    if (work->stage->rockets[0] != NULL)
        Boss7Rocket__Func_216389C(work->stage->rockets[0]);
    if (work->stage->rockets[1] != NULL)
        Boss7Rocket__Func_216389C(work->stage->rockets[1]);

    Boss7Whisker__PlayAttackVoiceClip(work);
    work->state = Boss7Whisker__State_RocketStart;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0
	str r1, [r4, #0x98]
	ldr r1, [r4, #0x3d4]
	orr r1, r1, #8
	str r1, [r4, #0x3d4]
	bl Boss7Whisker__SetBoxesNormal
	mov r0, r4
	mov r1, #0x17
	mov r2, #0
	bl Boss7Whisker__SetAction
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x378]
	cmp r0, #0
	beq _02162478
	bl Boss7Rocket__Func_216389C
_02162478:
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x37c]
	cmp r0, #0
	beq _0216248C
	bl Boss7Rocket__Func_216389C
_0216248C:
	mov r0, r4
	bl Boss7Whisker__PlayAttackVoiceClip
	ldr r0, =Boss7Whisker__State_RocketStart
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_RocketStart(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_RocketFire;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_RocketFire
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_RocketFire(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    VecFx32 elbow = work->mtxElbow[1].translation;
    BossFX3D *fx;

    Boss7Rocket__Spawn(work, 1, BOSS7WHISKER_ROCKET_SPEED);
    fx = BossFX__CreateRivalShot(BOSSFX3D_FLAG_NONE, elbow.x, elbow.y, elbow.z);
    VecMath__RemoveScale((FXMatrix33 *)&work->aniBody.work.rotation, (FXMatrix33 *)&fx->aniModel.ani.work.rotation);
    PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7WHISKER_SFX_ROCKET);
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_ROCKET_FIRE, FALSE);
    work->state = Boss7Whisker__State_RocketRecoil;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x14
	mov r4, r0
	add r0, r4, #0xa40
	add r3, sp, #8
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r4
	mov r1, #1
	mov r2, #0xa000
	bl Boss7Rocket__Spawn
	ldr r1, [sp, #8]
	ldr r2, [sp, #0xc]
	ldr r3, [sp, #0x10]
	mov r0, #0
	bl BossFX__CreateRivalShot
	add r1, r0, #0x18c
	add r0, r4, #0xa70
	bl VecMath__RemoveScale
	mov r0, #0
	str r0, [sp]
	mov r0, #0xe6
	sub r1, r0, #0xe7
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r0, r4
	mov r1, #0x18
	mov r2, #0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_RocketRecoil
	str r0, [r4, #0x3cc]
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_RocketRecoil(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_StartRocketWait;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_StartRocketWait
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartRocketWait(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_ROCKET_WAIT, TRUE);
    work->state = Boss7Whisker__State_RocketWait;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0x19
	mov r2, #1
	mov r4, r0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_RocketWait
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Holds the arm out until the button is let go and the rocket is back.
NONMATCH_FUNC void Boss7Whisker__State_RocketWait(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if ((work->input.btnDown & PAD_BUTTON_A) != 0)
        return;

    if (Boss7Rocket__Func_2163840(work->stage->rockets[1]))
    {
        Boss7Rocket__Func_216389C(work->stage->rockets[1]);
        work->state = Boss7Whisker__State_StartRocketEnd;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #1
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x37c]
	bl Boss7Rocket__Func_2163840
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x37c]
	bl Boss7Rocket__Func_216389C
	ldr r0, =Boss7Whisker__State_StartRocketEnd
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartRocketEnd(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_ROCKET_END, FALSE);
    work->state = Boss7Whisker__State_RocketEnd;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0x1a
	mov r2, #0
	mov r4, r0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_RocketEnd
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_RocketEnd(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
    {
        work->bossFlags &= ~BOSS7_FLAG_ATTACKING;
        Boss7Whisker__Action_21611C4(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, [r4, #0x3d4]
	mov r0, r4
	bic r1, r1, #8
	str r1, [r4, #0x3d4]
	bl Boss7Whisker__Action_21611C4
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Shoots both fists off.
NONMATCH_FUNC void Boss7Whisker__Action_Rockets(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    work->bossFlags |= BOSS7_FLAG_ATTACKING;
    Boss7Whisker__SetBoxesNormal(work);
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_ROCKETS_START, FALSE);

    if (work->stage->rockets[0] != NULL)
        Boss7Rocket__Func_216389C(work->stage->rockets[0]);
    if (work->stage->rockets[1] != NULL)
        Boss7Rocket__Func_216389C(work->stage->rockets[1]);

    Boss7Whisker__PlayAttackVoiceClip(work);
    work->state = Boss7Whisker__State_RocketsStart;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0
	str r1, [r4, #0x98]
	ldr r1, [r4, #0x3d4]
	orr r1, r1, #8
	str r1, [r4, #0x3d4]
	bl Boss7Whisker__SetBoxesNormal
	mov r0, r4
	mov r1, #0x1b
	mov r2, #0
	bl Boss7Whisker__SetAction
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x378]
	cmp r0, #0
	beq _02162678
	bl Boss7Rocket__Func_216389C
_02162678:
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x37c]
	cmp r0, #0
	beq _0216268C
	bl Boss7Rocket__Func_216389C
_0216268C:
	mov r0, r4
	bl Boss7Whisker__PlayAttackVoiceClip
	ldr r0, =Boss7Whisker__State_RocketsStart
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_RocketsStart(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_RocketsFire;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_RocketsFire
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_RocketsFire(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    VecFx32 elbow = work->mtxElbow[1].translation;
    BossFX3D *fx;

    Boss7Rocket__Spawn(work, 0, BOSS7WHISKER_ROCKET_SPEED);
    Boss7Rocket__Spawn(work, 1, BOSS7WHISKER_ROCKET_SPEED_SLOW);
    fx = BossFX__CreateRivalShot(BOSSFX3D_FLAG_NONE, elbow.x, elbow.y, elbow.z);
    VecMath__RemoveScale((FXMatrix33 *)&work->aniBody.work.rotation, (FXMatrix33 *)&fx->aniModel.ani.work.rotation);
    PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7WHISKER_SFX_ROCKET);
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_ROCKETS_FIRE, FALSE);
    work->state = Boss7Whisker__State_RocketsRecoil;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x14
	mov r4, r0
	add r0, r4, #0xa40
	add r3, sp, #8
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r4
	mov r1, #0
	mov r2, #0xa000
	bl Boss7Rocket__Spawn
	mov r0, r4
	mov r1, #1
	mov r2, #0x8000
	bl Boss7Rocket__Spawn
	ldr r1, [sp, #8]
	ldr r2, [sp, #0xc]
	ldr r3, [sp, #0x10]
	mov r0, #0
	bl BossFX__CreateRivalShot
	add r1, r0, #0x18c
	add r0, r4, #0xa70
	bl VecMath__RemoveScale
	mov r0, #0
	str r0, [sp]
	mov r0, #0xe6
	sub r1, r0, #0xe7
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r0, r4
	mov r1, #0x1c
	mov r2, #0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_RocketsRecoil
	str r0, [r4, #0x3cc]
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_RocketsRecoil(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_StartRocketsWait;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_StartRocketsWait
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartRocketsWait(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_ROCKETS_WAIT, TRUE);
    work->state = Boss7Whisker__State_RocketsWait;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0x1d
	mov r2, #1
	mov r4, r0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_RocketsWait
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Waits for both rockets.
NONMATCH_FUNC void Boss7Whisker__State_RocketsWait(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if ((work->input.btnDown & PAD_BUTTON_A) != 0)
        return;

    if (Boss7Rocket__Func_2163840(work->stage->rockets[0]) && Boss7Rocket__Func_2163840(work->stage->rockets[1]))
    {
        Boss7Rocket__Func_216389C(work->stage->rockets[0]);
        Boss7Rocket__Func_216389C(work->stage->rockets[1]);
        work->state = Boss7Whisker__State_StartRocketsEnd;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #1
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x378]
	bl Boss7Rocket__Func_2163840
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x37c]
	bl Boss7Rocket__Func_2163840
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x378]
	bl Boss7Rocket__Func_216389C
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x37c]
	bl Boss7Rocket__Func_216389C
	ldr r0, =Boss7Whisker__State_StartRocketsEnd
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartRocketsEnd(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_ROCKETS_END, FALSE);
    work->state = Boss7Whisker__State_RocketsEnd;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0x1e
	mov r2, #0
	mov r4, r0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_RocketsEnd
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_RocketsEnd(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
    {
        work->bossFlags &= ~BOSS7_FLAG_ATTACKING;
        Boss7Whisker__Action_21611C4(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, [r4, #0x3d4]
	mov r0, r4
	bic r1, r1, #8
	str r1, [r4, #0x3d4]
	bl Boss7Whisker__Action_21611C4
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Guards and waits for Johnny, to throw him.
NONMATCH_FUNC void Boss7Whisker__Action_TeamAttack(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Johnny *johnny;

    work->gameWork.objWork.velocity.x = 0;

    johnny = work->stage->johnny;
    if (johnny == NULL)
    {
        work->bossFlags |= BOSS7_FLAG_AI_STOPPED | BOSS7_FLAG_AI_RESTART;
        work->state = Boss7Whisker__State_TeamEnd;
        return;
    }

    Boss7Johnny__Func_21650E4(johnny);
    work->bossFlags |= BOSS7_FLAG_ATTACKING;
    Boss7Whisker__SetBoxesGuard(work);
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_TEAM_WAIT, TRUE);
    work->teamTimer = BOSS7WHISKER_TEAM_WAIT_FRAMES;
    work->state     = Boss7Whisker__State_TeamWait;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r0, #0
	str r0, [r4, #0x98]
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x374]
	cmp r0, #0
	bne _0216289C
	ldr r1, [r4, #0x3d4]
	ldr r0, =Boss7Whisker__State_TeamEnd
	orr r1, r1, #0x30
	str r1, [r4, #0x3d4]
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
_0216289C:
	bl Boss7Johnny__Func_21650E4
	ldr r1, [r4, #0x3d4]
	mov r0, r4
	orr r1, r1, #8
	str r1, [r4, #0x3d4]
	bl Boss7Whisker__SetBoxesGuard
	mov r0, r4
	mov r1, #0x25
	mov r2, #1
	bl Boss7Whisker__SetAction
	mov r1, #0x168
	ldr r0, =Boss7Whisker__State_TeamWait
	str r1, [r4, #0x3f4]
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

//? guardNext is only right for the three guard animations: the check, which answers WhiskerFunc_215E538 at random,
//? differs on the word read past the table for any other one (the original reads its stack there too).
NONMATCH_FUNC void Boss7Whisker__State_TeamWait(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    s16 guardNext[3]    = { Boss7__catchNextActions[0], Boss7__catchNextActions[1], Boss7__catchNextActions[2] };
    Boss7Johnny *johnny = work->stage->johnny;

    if (johnny == NULL)
    {
        work->state = Boss7Whisker__State_TeamEnd;
        return;
    }

    // waited long enough: Johnny is told to give up
    if (work->teamTimer != 0)
        work->teamTimer--;
    else if (johnny != NULL)
        johnny->bossFlags |= BOSS7_FLAG_AI_RESTART | BOSS7_FLAG_TEAM_GIVEUP;

    if (Boss7Stage__WhiskerFunc_215E538(work) && Boss7Whisker__CheckAnimFinished(work))
        Boss7Whisker__SetAction(work, guardNext[work->gameWork.actionState - BOSS7WHISKER_ACTION_TEAM_GUARD], TRUE);

    if (Boss7Whisker__IsJohnnyInReach(work, johnny) && Boss7Stage__JohnnyFunc_215E794(johnny))
    {
        johnny->bossFlags &= ~BOSS7_FLAG_TEAM_GIVEUP;
        johnny->gameWork.objWork.position = work->gameWork.objWork.position;
        Boss7Johnny__Action_21660DC(johnny);
        work->state = Boss7Whisker__State_StartTeamCatch;
    }
    else if ((johnny->bossFlags & BOSS7_FLAG_TEAM_GIVEUP) != 0)
    {
        johnny->bossFlags &= ~(BOSS7_FLAG_TEAM_GIVEUP | BOSS7_FLAG_TEAM_CALLED);
        work->bossFlags |= BOSS7_FLAG_AI_STOPPED | BOSS7_FLAG_AI_RESTART;
        work->state = Boss7Whisker__State_TeamEnd;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	ldr r1, =Boss7__rematchSawHealth
	mov r5, r0
	ldr r4, [r5, #0x370]
	ldrh r0, [r1, #0x1a]
	ldrh r3, [r1, #0x16]
	ldrh r2, [r1, #0x18]
	ldr r4, [r4, #0x374]
	strh r0, [sp, #4]
	cmp r4, #0
	ldreq r0, =Boss7Whisker__State_TeamEnd
	strh r3, [sp]
	strh r2, [sp, #2]
	addeq sp, sp, #8
	streq r0, [r5, #0x3cc]
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r5, #0x3f4]
	cmp r0, #0
	subne r0, r0, #1
	strne r0, [r5, #0x3f4]
	bne _02162948
	cmp r4, #0
	ldrne r0, [r4, #0x3d4]
	orrne r0, r0, #0xa0
	strne r0, [r4, #0x3d4]
_02162948:
	mov r0, r5
	bl Boss7Stage__WhiskerFunc_215E538
	cmp r0, #0
	beq _0216298C
	mov r0, r5
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	beq _0216298C
	add r0, r5, #0x300
	ldrh r2, [r0, #0x58]
	add r1, sp, #0
	mov r0, r5
	sub r2, r2, #0x28
	mov r2, r2, lsl #1
	ldrsh r1, [r1, r2]
	mov r2, #1
	bl Boss7Whisker__SetAction
_0216298C:
	mov r0, r5
	mov r1, r4
	bl Boss7Whisker__IsJohnnyInReach
	cmp r0, #0
	beq _021629E4
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E794
	cmp r0, #0
	beq _021629E4
	ldr r1, [r4, #0x3d4]
	add r0, r5, #0x44
	bic r1, r1, #0x80
	str r1, [r4, #0x3d4]
	add r3, r4, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r4
	bl Boss7Johnny__Action_21660DC
	ldr r0, =Boss7Whisker__State_StartTeamCatch
	add sp, sp, #8
	str r0, [r5, #0x3cc]
	ldmia sp!, {r3, r4, r5, pc}
_021629E4:
	ldr r0, [r4, #0x3d4]
	tst r0, #0x80
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	bic r0, r0, #0x80
	bic r0, r0, #0x40
	str r0, [r4, #0x3d4]
	ldr r1, [r5, #0x3d4]
	ldr r0, =Boss7Whisker__State_TeamEnd
	orr r1, r1, #0x30
	str r1, [r5, #0x3d4]
	str r0, [r5, #0x3cc]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartTeamCatch(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_TEAM_CATCH, FALSE);
    Boss7Whisker__PlayAttackVoiceClip(work);
    work->state = Boss7Whisker__State_TeamCatch;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0x26
	mov r2, #0
	bl Boss7Whisker__SetAction
	mov r0, r4
	bl Boss7Whisker__PlayAttackVoiceClip
	ldr r0, =Boss7Whisker__State_TeamCatch
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_TeamCatch(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_StartTeamThrow;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_StartTeamThrow
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartTeamThrow(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7WHISKER_SFX_CATCH);
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_TEAM_THROW, FALSE);
    work->state = Boss7Whisker__State_TeamThrow;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	mov r2, #0xeb
	str r1, [sp]
	sub r1, r2, #0xec
	mov r4, r0
	str r2, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r0, r4
	mov r1, #0x27
	mov r2, #0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_TeamThrow
	str r0, [r4, #0x3cc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_TeamThrow(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (work->aniBody.currentAnimObj[B3D_ANIM_JOINT_ANIM]->frame == FX32_FROM_WHOLE(40))
        PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7WHISKER_SFX_THROW);

    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_TeamEnd;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0xb30]
	ldr r0, [r0, #0]
	cmp r0, #0x28000
	bne _02162B08
	mov r1, #0
	mov r0, #0xe2
	str r1, [sp]
	sub r1, r0, #0xe3
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_02162B08:
	mov r0, r4
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_TeamEnd
	strne r0, [r4, #0x3cc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_TeamEnd(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->bossFlags &= ~BOSS7_FLAG_ATTACKING;
    work->bossFlags &= ~BOSS7_FLAG_AI_STOPPED;
    Boss7Whisker__SetBoxesNormal(work);
    Boss7Whisker__Action_21611C4(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x3d4]
	bic r1, r1, #8
	bic r1, r1, #0x10
	str r1, [r4, #0x3d4]
	bl Boss7Whisker__SetBoxesNormal
	mov r0, r4
	bl Boss7Whisker__Action_21611C4
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Knocked back by a hit.
NONMATCH_FUNC void Boss7Whisker__Action_Hurt(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->turnAngle = 0;
    Boss7Whisker__SetBoxesNormal(work);
    Boss7Whisker__ResetShockwave(work);

    if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
    {
        work->gameWork.objWork.velocity.x = -BOSS7WHISKER_HURT_SPEED;
        work->gameWork.objWork.velocity.y = -BOSS7WHISKER_HURT_SPEED;
    }
    else
    {
        work->gameWork.objWork.velocity.x = BOSS7WHISKER_HURT_SPEED;
        work->gameWork.objWork.velocity.y = -BOSS7WHISKER_HURT_SPEED;
    }

    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;
    work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS;
    work->bossFlags &= ~BOSS7_FLAG_ATTACKING;
    work->gameWork.blinkTimer = BOSS7WHISKER_HIT_FLASH_FRAMES;
    work->bossFlags |= BOSS7_FLAG_AI_STOPPED | BOSS7_FLAG_AI_RESTART;
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_HURT_START, FALSE);
    work->state = Boss7Whisker__State_HurtStart;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x500
	mov r2, #0
	strh r2, [r1, #0x7a]
	bl Boss7Whisker__SetBoxesNormal
	mov r0, r4
	bl Boss7Whisker__ResetShockwave
	ldr r0, [r4, #0x20]
	add r2, r4, #0x300
	tst r0, #1
	mov r0, #0x3000
	rsbne r0, r0, #0
	strne r0, [r4, #0x98]
	streq r0, [r4, #0x98]
	subeq r0, r0, #0x6000
	str r0, [r4, #0x9c]
	ldr r0, [r4, #0x1c]
	mov r3, #0x78
	orr r0, r0, #0x10
	str r0, [r4, #0x1c]
	ldr r0, [r4, #0x18]
	orr r0, r0, #1
	str r0, [r4, #0x18]
	ldr r1, [r4, #0x1c]
	mov r0, r4
	bic r1, r1, #0x1000
	str r1, [r4, #0x1c]
	ldr ip, [r4, #0x3d4]
	mov r1, #0x22
	bic ip, ip, #8
	str ip, [r4, #0x3d4]
	strh r3, [r2, #0x50]
	ldr r3, [r4, #0x3d4]
	mov r2, #0
	orr r3, r3, #0x30
	str r3, [r4, #0x3d4]
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_HurtStart
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_HurtStart(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
        work->state = Boss7Whisker__State_StartHurtRise;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Whisker__State_StartHurtRise
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_StartHurtRise(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_HURT_RISE, TRUE);
    work->state = Boss7Whisker__State_HurtRise;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0x23
	mov r2, #1
	mov r4, r0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_HurtRise
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_HurtRise(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (work->gameWork.objWork.velocity.y < 0)
        return;

    Boss7Whisker__SetAction(work, BOSS7WHISKER_ACTION_HURT_LAND, FALSE);
    work->state = Boss7Whisker__State_HurtFall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x9c]
	cmp r1, #0
	ldmltia sp!, {r4, pc}
	mov r1, #0x24
	mov r2, #0
	bl Boss7Whisker__SetAction
	ldr r0, =Boss7Whisker__State_HurtFall
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_HurtFall(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) == 0)
        return;

    work->gameWork.objWork.velocity.x = 0;
    work->state                       = Boss7Whisker__State_HurtWait;
#else
    // clang-format off
	ldr r1, [r0, #0x1c]
	tst r1, #1
	bxeq lr
	mov r2, #0
	ldr r1, =Boss7Whisker__State_HurtWait
	str r2, [r0, #0x98]
	str r1, [r0, #0x3cc]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_HurtWait(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    work->state = Boss7Whisker__State_HurtRecover;
#else
    // clang-format off
	ldr r1, =Boss7Whisker__State_HurtRecover
	str r1, [r0, #0x3cc]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Whisker__State_HurtRecover(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (Boss7Whisker__CheckAnimFinished(work))
    {
        work->bossFlags &= ~BOSS7_FLAG_AI_STOPPED;
        Boss7Whisker__Action_21611C4(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Whisker__CheckAnimFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, [r4, #0x3d4]
	mov r0, r4
	bic r1, r1, #0x10
	str r1, [r4, #0x3d4]
	bl Boss7Whisker__Action_21611C4
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Defeated: stops everything, and fades the background while the player waits.
NONMATCH_FUNC void Boss7Whisker__Action_Die(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    s32 i;

    MI_CpuFill8(&work->deathFade, 0, sizeof(work->deathFade));
    work->headColliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->headColliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->headColliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

    work->stage->fadeScreen = work->gameWork.objWork.position.y <= BOSS7WHISKER_LOW_GROUND_Y;
    Boss7Stage__Func_215FCEC(work->stage);
    MIi_CpuCopyFast((void *)VRAMSystem__VRAM_PALETTE_BG[0], work->deathFade.palette[0], sizeof(work->deathFade.palette[0]));

    if (work->stage->flames != NULL)
    {
        work->stage->flames->gameWork.objWork.flag |= STAGE_TASK_FLAG_ACTIVE_DURING_PAUSE;
        Boss7Flames__Action_2163E4C(work);
    }

    for (i = 0; i < 2; i++)
    {
        if (work->stage->rockets[i] != NULL)
        {
            work->stage->rockets[i]->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
            work->stage->rockets[i] = NULL;
        }
    }

    Boss7Stage__Func_215DEE0(work);
    work->deathFade.timer = 0;
    work->state           = Boss7Whisker__State_DieFadeOut;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r2, =0x0000040A
	add r0, r4, #0x580
	mov r1, #0
	bl MI_CpuFill8
	ldr r0, [r4, #0x410]
	bic r0, r0, #4
	str r0, [r4, #0x410]
	ldr r0, [r4, #0x450]
	bic r0, r0, #4
	str r0, [r4, #0x450]
	ldr r0, [r4, #0x490]
	bic r0, r0, #4
	str r0, [r4, #0x490]
	ldr r0, [r4, #0x4d0]
	bic r0, r0, #4
	str r0, [r4, #0x4d0]
	ldr r0, [r4, #0x510]
	bic r0, r0, #4
	str r0, [r4, #0x510]
	ldr r0, [r4, #0x550]
	bic r0, r0, #4
	str r0, [r4, #0x550]
	ldr r0, [r4, #0x48]
	cmp r0, #0x1c0000
	movle r1, #1
	ldr r0, [r4, #0x370]
	movgt r1, #0
	str r1, [r0, #0x3fc]
	ldr r0, [r4, #0x370]
	bl Boss7Stage__Func_215FCEC
	ldr r0, =VRAMSystem__VRAM_PALETTE_BG
	add r1, r4, #0x580
	ldr r0, [r0, #0]
	mov r2, #0x200
	bl MIi_CpuCopyFast
	ldr r0, [r4, #0x370]
	ldr r2, [r0, #0x380]
	cmp r2, #0
	beq _02162D84
	ldr r1, [r2, #0x18]
	mov r0, r4
	orr r1, r1, #0x20
	str r1, [r2, #0x18]
	bl Boss7Flames__Action_2163E4C
_02162D84:
	mov r3, #0
	mov r1, r3
_02162D8C:
	ldr r0, [r4, #0x370]
	add r0, r0, r3, lsl #2
	ldr r2, [r0, #0x378]
	cmp r2, #0
	beq _02162DB8
	ldr r0, [r2, #0x18]
	orr r0, r0, #8
	str r0, [r2, #0x18]
	ldr r0, [r4, #0x370]
	add r0, r0, r3, lsl #2
	str r1, [r0, #0x378]
_02162DB8:
	add r3, r3, #1
	cmp r3, #2
	blt _02162D8C
	mov r0, r4
	bl Boss7Stage__Func_215DEE0
	add r0, r4, #0x980
	mov r2, #0
	ldr r1, =Boss7Whisker__State_DieFadeOut
	strh r2, [r0, #8]
	str r1, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Darkens the screen it is on.
//? Not judged by the check: it takes fadeScreen at random, so the original reads outside memory in every case.
//? Compared by hand with the original.
NONMATCH_FUNC void Boss7Whisker__State_DieFadeOut(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Stage *stage = work->stage;
    RenderCoreGFXControl *gfx;
    BOOL darkened, blended;

    gfx      = &GetSwapBuffer3DWork()->gfxControl[stage->fadeScreen];
    darkened = FALSE;
    blended  = FALSE;

    if (stage->lights.brightness != BOSS7WHISKER_FADE_DARKEST)
    {
        work->deathFade.fadeTimer++;
        if (work->deathFade.fadeTimer > 1)
        {
            work->deathFade.fadeTimer = 0;
            stage->lights.brightness--;
        }
    }
    else
    {
        darkened = TRUE;
    }

    if (gfx->blendManager.coefficient.value < BOSS7WHISKER_BLEND_MAX)
    {
        work->deathFade.blendTimer++;
        if (work->deathFade.blendTimer > 2)
        {
            work->deathFade.blendTimer = 0;
            gfx->blendManager.coefficient.value++;
        }
    }
    else
    {
        blended = TRUE;
    }

    Boss7Stage__Func_216002C(stage, work->deathFade.palette[0]);

    if (work->deathFade.timer++ > BOSS7WHISKER_DIE_WAIT_FRAMES && darkened && blended)
        work->state = Boss7Whisker__State_DieExplode;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	ldr r4, [r7, #0x370]
	bl GetSwapBuffer3DWork
	add r2, r4, #0x300
	mov r5, #0
	ldr r3, [r4, #0x3fc]
	mov r1, #0x5c
	mla r0, r3, r1, r0
	ldrsh r3, [r2, #0xd8]
	sub r1, r5, #0x10
	mov r6, r5
	cmp r3, r1
	beq _02162E58
	add r1, r7, #0x980
	ldrh r3, [r1, #2]
	add r3, r3, #1
	strh r3, [r1, #2]
	ldrh r3, [r1, #2]
	cmp r3, #1
	bls _02162E5C
	strh r5, [r1, #2]
	ldrsh r1, [r2, #0xd8]
	sub r1, r1, #1
	strh r1, [r2, #0xd8]
	b _02162E5C
_02162E58:
	mov r5, #1
_02162E5C:
	ldrh r1, [r0, #0x24]
	cmp r1, #0x10
	bhs _02162E9C
	add r1, r7, #0x980
	ldrh r2, [r1, #0]
	add r2, r2, #1
	strh r2, [r1]
	ldrh r2, [r1, #0]
	cmp r2, #2
	bls _02162EA0
	mov r2, #0
	strh r2, [r1]
	ldrh r1, [r0, #0x24]
	add r1, r1, #1
	strh r1, [r0, #0x24]
	b _02162EA0
_02162E9C:
	mov r6, #1
_02162EA0:
	mov r0, r4
	add r1, r7, #0x580
	bl Boss7Stage__Func_216002C
	add r0, r7, #0x980
	ldrh r2, [r0, #8]
	add r1, r2, #1
	strh r1, [r0, #8]
	cmp r2, #0x78
	ldmlsia sp!, {r3, r4, r5, r6, r7, pc}
	cmp r5, #0
	cmpne r6, #0
	ldrne r0, =Boss7Whisker__State_DieExplode
	strne r0, [r7, #0x3cc]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Blows up and is thrown off the stage.
NONMATCH_FUNC void Boss7Whisker__State_DieExplode(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    VecFx32 hip = work->mtxHip.translation;

    Boss7Whisker__CreateRivalExplode2(&hip);
    PlaySfxEx(NULL, -1, -1, -1, 0, BOSS7WHISKER_SFX_HIT);

    // away from the player
    if (gPlayer->objWork.position.x < work->gameWork.objWork.position.x)
    {
        work->gameWork.objWork.velocity.x = BOSS7WHISKER_DIE_SPEED;
        work->gameWork.objWork.velocity.y = -BOSS7WHISKER_DIE_SPEED;
    }
    else
    {
        work->gameWork.objWork.velocity.x = -BOSS7WHISKER_DIE_SPEED;
        work->gameWork.objWork.velocity.y = -BOSS7WHISKER_DIE_SPEED;
    }
    work->gameWork.objWork.velocity.z = 0;

    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS
                                       | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->gameWork.objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_LIMIT_MAP_BOUNDS);
    Boss7Whisker__Func_215F1F8(work);
    Boss7Stage__Func_215FEC4(work->stage);

    if (work->stage->johnny == NULL)
    {
        BossHelpers__Player__LockControl(gPlayer);
        Boss7Stage__Func_216034C(work->stage);
    }
    else
    {
        playerGameStatus.flags |= 1;
    }

    Boss7Stage__Func_215E16C(&work->gameWork.objWork, gPlayer);
    work->deathFade.timer = 0;
    work->state           = Boss7Whisker__State_DieFadeIn;
    work->state(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x14
	mov r4, r0
	add r0, r4, #0x9b0
	add r3, sp, #8
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r3
	bl Boss7Whisker__CreateRivalExplode2
	mov ip, #0x8c
	sub r1, ip, #0x8d
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, ip}
	bl PlaySfxEx
	ldr r0, =gPlayer
	ldr r1, [r4, #0x44]
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x44]
	cmp r0, r1
	mov r0, #0x8000
	strlt r0, [r4, #0x98]
	sublt r0, r0, #0x10000
	rsbge r0, r0, #0
	strge r0, [r4, #0x98]
	str r0, [r4, #0x9c]
	mov r0, #0
	str r0, [r4, #0xa0]
	ldr r1, [r4, #0x1c]
	ldr r0, =0xFFF7DFFE
	orr r1, r1, #0x90
	orr r1, r1, #0x9000
	and r1, r1, r0
	mov r0, r4
	str r1, [r4, #0x1c]
	bl Boss7Whisker__Func_215F1F8
	ldr r0, [r4, #0x370]
	bl Boss7Stage__Func_215FEC4
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x374]
	cmp r0, #0
	bne _02162FA0
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl BossHelpers__Player__LockControl
	ldr r0, [r4, #0x370]
	bl Boss7Stage__Func_216034C
	b _02162FB0
_02162FA0:
	ldr r0, =playerGameStatus
	ldr r1, [r0, #0]
	orr r1, r1, #1
	str r1, [r0]
_02162FB0:
	ldr r1, =gPlayer
	mov r0, r4
	ldr r1, [r1, #0]
	bl Boss7Stage__Func_215E16C
	ldr r1, =Boss7Whisker__State_DieFadeIn
	add r0, r4, #0x980
	mov r2, #0
	strh r2, [r0, #8]
	mov r0, r4
	str r1, [r4, #0x3cc]
	blx r1
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Gives the screen its light back; with Johnny still up it stays dimmer.
NONMATCH_FUNC void Boss7Whisker__State_DieFadeIn(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Stage *stage = work->stage;
    SwapBuffer3D *buffer;
    BOOL faded, brightened;
    s32 target;

    buffer = GetSwapBuffer3DWork();

    faded      = FALSE;
    brightened = FALSE;
    if (stage->lights.brightness != 0)
        stage->lights.brightness++;
    else
        faded = TRUE;

    target = stage->johnny == NULL ? 0x10 : 0;

    if (buffer->gfxControl[0].brightness < target)
    {
        if (work->deathFade.timer > BOSS7WHISKER_BRIGHTEN_DELAY)
        {
            work->deathFade.brightenTimer++;
            if (work->deathFade.brightenTimer > 3)
            {
                buffer->gfxControl[0].brightness++;
                buffer->gfxControl[1].brightness++;
                work->deathFade.brightenTimer = 0;
            }
        }
    }
    else
    {
        brightened = TRUE;
    }

    Boss7Stage__Func_216002C(stage, work->deathFade.palette[0]);
    work->deathFade.timer++;

    if (faded && brightened)
        work->state = Boss7Whisker__State_DieDone;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	ldr r4, [r7, #0x370]
	bl GetSwapBuffer3DWork
	add r1, r4, #0x300
	ldrsh r2, [r1, #0xd8]
	mov r5, #0
	mov r6, r5
	cmp r2, #0
	addne r2, r2, #1
	strneh r2, [r1, #0xd8]
	ldr r1, [r4, #0x374]
	moveq r5, #1
	cmp r1, #0
	moveq r2, #0x10
	ldrsh r1, [r0, #0x58]
	movne r2, #0
	cmp r1, r2
	bge _0216308C
	add r1, r7, #0x980
	ldrh r2, [r1, #8]
	cmp r2, #0x3c
	bls _02163090
	ldrh r2, [r1, #6]
	add r2, r2, #1
	strh r2, [r1, #6]
	ldrh r2, [r1, #6]
	cmp r2, #3
	bls _02163090
	ldrsh r3, [r0, #0x58]
	mov r2, #0
	add r3, r3, #1
	strh r3, [r0, #0x58]
	ldrsh r3, [r0, #0xb4]
	add r3, r3, #1
	strh r3, [r0, #0xb4]
	strh r2, [r1, #6]
	b _02163090
_0216308C:
	mov r6, #1
_02163090:
	mov r0, r4
	add r1, r7, #0x580
	bl Boss7Stage__Func_216002C
	add r0, r7, #0x980
	ldrh r1, [r0, #8]
	cmp r5, #0
	cmpne r6, #0
	add r1, r1, #1
	strh r1, [r0, #8]
	ldrne r0, =Boss7Whisker__State_DieDone
	strne r0, [r7, #0x3cc]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// The last pirate ends the stage; the first one only goes away and leaves the other.
//? The check differs in 1 case of 25, where the made-up buffer falls in the I/O registers: the blend bits are read
//? a byte at a time here and a halfword at a time in the original. The buffer is in main RAM.
NONMATCH_FUNC void Boss7Whisker__State_DieDone(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    Boss7Stage *stage = work->stage;
    SwapBuffer3D *buffer;
    SwapBuffer3D *buffer2;

    if (stage->johnny == NULL)
    {
        StopStageBGM();
        playerGameStatus.flags |= 4;
        return;
    }

    stage->whisker = NULL;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROYED;
    SetActiveBossHealthbar(1);
    UpdateBossHealthHUD(work->stage->johnny->health - 1);
    Boss7Stage__Func_215E0BC(work->stage);

    // nothing left to blend into the background
    buffer  = GetSwapBuffer3DWork();
    buffer2 = GetSwapBuffer3DWork();

    buffer->gfxControl[0].blendManager.blendControl.value  = 0;
    buffer2->gfxControl[1].blendManager.blendControl.value = 0;

    buffer2->gfxControl[1].blendManager.blendControl.plane1_BG0 = buffer->gfxControl[0].blendManager.blendControl.plane1_BG0 = TRUE;
    buffer2->gfxControl[1].blendManager.blendControl.plane2_BG1 = buffer->gfxControl[0].blendManager.blendControl.plane2_BG1 = TRUE;
    buffer2->gfxControl[1].blendManager.blendControl.plane2_BG2 = buffer->gfxControl[0].blendManager.blendControl.plane2_BG2 = TRUE;
    buffer2->gfxControl[1].blendManager.blendControl.plane2_BG3 = buffer->gfxControl[0].blendManager.blendControl.plane2_BG3 = TRUE;
    buffer2->gfxControl[1].blendManager.blendControl.plane2_OBJ = buffer->gfxControl[0].blendManager.blendControl.plane2_OBJ = TRUE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x370]
	ldr r0, [r1, #0x374]
	cmp r0, #0
	bne _021630F4
	bl StopStageBGM
	ldr r0, =playerGameStatus
	ldr r1, [r0, #0]
	orr r1, r1, #4
	str r1, [r0]
	ldmia sp!, {r4, pc}
_021630F4:
	mov r0, #0
	str r0, [r1, #0x370]
	ldr r1, [r4, #0x18]
	mov r0, #1
	orr r1, r1, #4
	str r1, [r4, #0x18]
	bl SetActiveBossHealthbar
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x374]
	add r0, r0, #0x300
	ldrsh r0, [r0, #0xd2]
	sub r0, r0, #1
	bl UpdateBossHealthHUD
	ldr r0, [r4, #0x370]
	bl Boss7Stage__Func_215E0BC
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
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Runs where the presses say, or slows to a stop on flat enough ground.
NONMATCH_FUNC void Boss7Whisker__HandleRunMovement(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    u16 buttons = work->input.btnDown;

    if ((buttons & (PAD_KEY_RIGHT | PAD_KEY_LEFT)) != 0)
    {
        if ((buttons & PAD_KEY_RIGHT) != 0)
        {
            if (work->gameWork.actionState != BOSS7WHISKER_ACTION_TURN)
                work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;

            if (work->gameWork.objWork.velocity.x < 0)
                work->gameWork.objWork.velocity.x = ObjSpdDownSet(work->gameWork.objWork.velocity.x, BOSS7WHISKER_RUN_DECEL);
            work->gameWork.objWork.velocity.x = ObjSpdUpSet(work->gameWork.objWork.velocity.x, BOSS7WHISKER_RUN_ACCEL, BOSS7WHISKER_RUN_SPEED);
        }
        else
        {
            if (work->gameWork.actionState != BOSS7WHISKER_ACTION_TURN)
                work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;

            if (work->gameWork.objWork.velocity.x > 0)
                work->gameWork.objWork.velocity.x = ObjSpdDownSet(work->gameWork.objWork.velocity.x, BOSS7WHISKER_RUN_DECEL);
            work->gameWork.objWork.velocity.x = ObjSpdUpSet(work->gameWork.objWork.velocity.x, -BOSS7WHISKER_RUN_ACCEL, BOSS7WHISKER_RUN_SPEED);
        }
    }
    else if (((work->gameWork.objWork.dir.z + 0x2000) & 0xFF00) <= 0x4000)
    {
        work->gameWork.objWork.velocity.x = ObjSpdDownSet(work->gameWork.objWork.velocity.x, BOSS7WHISKER_RUN_DECEL);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x300
	ldrh r1, [r0, #0x74]
	tst r1, #0x30
	beq _021632D8
	tst r1, #0x10
	ldrh r0, [r0, #0x58]
	beq _02163294
	cmp r0, #1
	ldrne r0, [r4, #0x20]
	orrne r0, r0, #1
	strne r0, [r4, #0x20]
	ldr r0, [r4, #0x98]
	cmp r0, #0
	bge _0216327C
	mov r1, #0x100
	bl ObjSpdDownSet
	str r0, [r4, #0x98]
_0216327C:
	ldr r0, [r4, #0x98]
	mov r1, #0x400
	mov r2, #0x2000
	bl ObjSpdUpSet
	str r0, [r4, #0x98]
	ldmia sp!, {r4, pc}
_02163294:
	cmp r0, #1
	ldrne r0, [r4, #0x20]
	bicne r0, r0, #1
	strne r0, [r4, #0x20]
	ldr r0, [r4, #0x98]
	cmp r0, #0
	ble _021632BC
	mov r1, #0x100
	bl ObjSpdDownSet
	str r0, [r4, #0x98]
_021632BC:
	mov r1, #0x400
	ldr r0, [r4, #0x98]
	rsb r1, r1, #0
	mov r2, #0x2000
	bl ObjSpdUpSet
	str r0, [r4, #0x98]
	ldmia sp!, {r4, pc}
_021632D8:
	ldrh r0, [r4, #0x34]
	add r0, r0, #0x2000
	and r0, r0, #0xff00
	cmp r0, #0x4000
	ldmgtia sp!, {r4, pc}
	ldr r0, [r4, #0x98]
	mov r1, #0x100
	bl ObjSpdDownSet
	str r0, [r4, #0x98]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Steers in the air.
NONMATCH_FUNC void Boss7Whisker__HandleAirMovement(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    u16 buttons = work->input.btnDown;

    if ((buttons & (PAD_KEY_RIGHT | PAD_KEY_LEFT)) != 0)
    {
        if ((buttons & PAD_KEY_RIGHT) != 0)
        {
            work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;

            if (work->gameWork.objWork.velocity.x < 0)
                work->gameWork.objWork.velocity.x = ObjSpdDownSet(work->gameWork.objWork.velocity.x, BOSS7WHISKER_RUN_DECEL);
            work->gameWork.objWork.velocity.x = ObjSpdUpSet(work->gameWork.objWork.velocity.x, BOSS7WHISKER_RUN_ACCEL, BOSS7WHISKER_AIR_SPEED);
        }
        else
        {
            work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;

            if (work->gameWork.objWork.velocity.x > 0)
                work->gameWork.objWork.velocity.x = ObjSpdDownSet(work->gameWork.objWork.velocity.x, BOSS7WHISKER_RUN_DECEL);
            work->gameWork.objWork.velocity.x = ObjSpdUpSet(work->gameWork.objWork.velocity.x, -BOSS7WHISKER_RUN_ACCEL, BOSS7WHISKER_AIR_SPEED);
        }
    }
    else
    {
        fx32 speed = MTM_MATH_CLIP(work->gameWork.objWork.velocity.x, -BOSS7WHISKER_AIR_SPEED, BOSS7WHISKER_AIR_SPEED);

        work->gameWork.objWork.velocity.x = speed;
        work->gameWork.objWork.velocity.x = ObjSpdDownSet(speed, BOSS7WHISKER_RUN_DECEL);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #0x30
	beq _02163398
	tst r0, #0x10
	ldr r0, [r4, #0x20]
	beq _0216335C
	orr r0, r0, #1
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x98]
	cmp r0, #0
	bge _02163344
	mov r1, #0x100
	bl ObjSpdDownSet
	str r0, [r4, #0x98]
_02163344:
	ldr r0, [r4, #0x98]
	mov r1, #0x400
	mov r2, #0x3000
	bl ObjSpdUpSet
	str r0, [r4, #0x98]
	ldmia sp!, {r4, pc}
_0216335C:
	bic r0, r0, #1
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x98]
	cmp r0, #0
	ble _0216337C
	mov r1, #0x100
	bl ObjSpdDownSet
	str r0, [r4, #0x98]
_0216337C:
	mov r1, #0x400
	ldr r0, [r4, #0x98]
	rsb r1, r1, #0
	mov r2, #0x3000
	bl ObjSpdUpSet
	str r0, [r4, #0x98]
	ldmia sp!, {r4, pc}
_02163398:
	mov r1, #0x3000
	ldr r0, [r4, #0x98]
	rsb r1, r1, #0
	cmp r0, r1
	movlt r0, r1
	blt _021633B8
	cmp r0, #0x3000
	movgt r0, #0x3000
_021633B8:
	mov r1, #0x100
	str r0, [r4, #0x98]
	bl ObjSpdDownSet
	str r0, [r4, #0x98]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Turns to the side it is moving to.
NONMATCH_FUNC void Boss7Whisker__FaceVelocity(Boss7Whisker *work)
{
#ifdef NON_MATCHING
    if (work->gameWork.objWork.velocity.x == 0)
        return;

    if (work->gameWork.objWork.velocity.x > 0)
        work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
    else
        work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
#else
    // clang-format off
	ldr r1, [r0, #0x98]
	cmp r1, #0
	bxeq lr
	cmp r1, #0
	ldr r1, [r0, #0x20]
	orrgt r1, r1, #1
	strgt r1, [r0, #0x20]
	bicle r1, r1, #1
	strle r1, [r0, #0x20]
	bx lr
// clang-format on
#endif
}
