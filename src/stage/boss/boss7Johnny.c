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

#define BOSS7JOHNNY_HIT_FLASH_FRAMES  0x78
#define BOSS7JOHNNY_SPIN_STEP         0x1555 // the roll of the defeated model, a frame
#define BOSS7JOHNNY_RUN_ACCEL         0x400
#define BOSS7JOHNNY_RUN_DECEL         0x100
#define BOSS7JOHNNY_RUN_SPEED         0x3000
#define BOSS7JOHNNY_AIR_SPEED         0x3000
#define BOSS7JOHNNY_JUMP_SPEED        (-0xD000)
#define BOSS7JOHNNY_SHORT_HOP_SPEED   (-0x3000) // the jump once the button is let go
#define BOSS7JOHNNY_GRAVITY           0x2A0
#define BOSS7JOHNNY_FALL_LIMIT        0xF000
#define BOSS7JOHNNY_HURT_SPEED        0x3000
#define BOSS7JOHNNY_DIE_SPEED         0x8000
#define BOSS7JOHNNY_BOUNCE_SPEED      0x4000
#define BOSS7JOHNNY_LOW_GROUND_Y      0x1C0000 // below this it is on the bottom screen
#define BOSS7JOHNNY_FADE_DARKEST      (-16)
#define BOSS7JOHNNY_BLEND_MAX         0x10
#define BOSS7JOHNNY_DIE_WAIT_FRAMES   0x78
#define BOSS7JOHNNY_BRIGHTEN_DELAY    0x3C
#define BOSS7JOHNNY_REHIT_FRAMES      0xA
#define BOSS7JOHNNY_AIM_FRAMES        0x3C
#define BOSS7JOHNNY_HOVER_FRAMES      0x1E
#define BOSS7JOHNNY_LAND_FRAMES       0x1E
#define BOSS7JOHNNY_TURN_STEP         0x38E  // the most the board turns a frame while it aims
#define BOSS7JOHNNY_HEADING_UP        0xC000
#define BOSS7JOHNNY_HEADING_MISSED    0x5555 // this far off the target the dive is over
#define BOSS7JOHNNY_HOVER_SPIN        0xE38
#define BOSS7JOHNNY_DIVE_SPEED        0xA000
#define BOSS7JOHNNY_THROWN_SPEED      0xF000

#define BOSS7JOHNNY_SFX_HIT        0x8C
#define BOSS7JOHNNY_SFX_DIVE       0xE8
#define BOSS7JOHNNY_SFX_JUMP       0xE9
#define BOSS7JOHNNY_SFX_GUARD      0xEA
#define BOSS7JOHNNY_SFX_BOUNCE     0xEC
#define BOSS7JOHNNY_VOICE_HIT      0x107

// the model's nodes, as Boss7Johnny__Create gives them to BossHelpers
#define BOSS7JOHNNY_NODE_HIP  0x1A
#define BOSS7JOHNNY_NODE_HEAD 0x19

// --------------------
// FUNCTION DECLS
// --------------------

static void Boss7Johnny__SetBoxesNormal(Boss7Johnny *work);
static void Boss7Johnny__SetBoxesAttack(Boss7Johnny *work);
static void Boss7Johnny__SetBoxesGuard(Boss7Johnny *work);
static void Boss7Johnny__SetFallGravity(Boss7Johnny *work);
static void Boss7Johnny__SetLandGravity(Boss7Johnny *work);
static u16 Boss7Johnny__GetAngleTo(Boss7Johnny *work, const VecFx32 *target, u16 *outAngle);
static void Boss7Johnny__TurnTo(Boss7Johnny *work, const VecFx32 *target, u16 frames);
static void Boss7Johnny__UpdatePitch(Boss7Johnny *work);
static void Boss7Johnny__CenterOnHip(Boss7Johnny *work);
static void Boss7Johnny__ResetCenter(Boss7Johnny *work);
static void Boss7Johnny__State_Stand(Boss7Johnny *work);
static void Boss7Johnny__Action_Fall(Boss7Johnny *work);
static void Boss7Johnny__Action_Jump(Boss7Johnny *work);
static void Boss7Johnny__State_JumpStart(Boss7Johnny *work);
static void Boss7Johnny__State_JumpLaunch(Boss7Johnny *work);
static void Boss7Johnny__State_JumpRise(Boss7Johnny *work);
static void Boss7Johnny__State_StartFall(Boss7Johnny *work);
static void Boss7Johnny__State_Fall(Boss7Johnny *work);
static void Boss7Johnny__State_StartLand(Boss7Johnny *work);
static void Boss7Johnny__State_Land(Boss7Johnny *work);
static void Boss7Johnny__Action_DropDown(Boss7Johnny *work);
static void Boss7Johnny__State_DropStart(Boss7Johnny *work);
static void Boss7Johnny__State_StartDropFall(Boss7Johnny *work);
static void Boss7Johnny__State_DropFall(Boss7Johnny *work);
static void Boss7Johnny__State_StartDropLand(Boss7Johnny *work);
static void Boss7Johnny__State_DropLand(Boss7Johnny *work);
static void Boss7Johnny__Action_Run(Boss7Johnny *work);
static void Boss7Johnny__State_Run(Boss7Johnny *work);
static void Boss7Johnny__Action_Dive(Boss7Johnny *work);
static void Boss7Johnny__State_DiveAim(Boss7Johnny *work);
static void Boss7Johnny__State_StartDive(Boss7Johnny *work);
static void Boss7Johnny__State_Dive(Boss7Johnny *work);
static void Boss7Johnny__State_DiveFall(Boss7Johnny *work);
static void Boss7Johnny__State_StartHover(Boss7Johnny *work);
static void Boss7Johnny__State_Hover(Boss7Johnny *work);
static void Boss7Johnny__State_HoverAim(Boss7Johnny *work);
static void Boss7Johnny__State_DiveLand(Boss7Johnny *work);
static void Boss7Johnny__State_DiveLanding(Boss7Johnny *work);
static void Boss7Johnny__State_StartDiveSit(Boss7Johnny *work);
static void Boss7Johnny__State_DiveSit(Boss7Johnny *work);
static void Boss7Johnny__State_StartDiveStand(Boss7Johnny *work);
static void Boss7Johnny__State_DiveStand(Boss7Johnny *work);
static void Boss7Johnny__Action_Thrown(Boss7Johnny *work);
static void Boss7Johnny__Action_TeamAttack(Boss7Johnny *work);
static void Boss7Johnny__State_TeamAim(Boss7Johnny *work);
static void Boss7Johnny__State_StartTeamFly(Boss7Johnny *work);
static void Boss7Johnny__State_TeamFly(Boss7Johnny *work);
static void Boss7Johnny__State_TeamMissed(Boss7Johnny *work);
static void Boss7Johnny__State_TeamCaught(Boss7Johnny *work);
static void Boss7Johnny__State_StartTeamHeld(Boss7Johnny *work);
static void Boss7Johnny__State_TeamHeld(Boss7Johnny *work);
static void Boss7Johnny__State_Throw(Boss7Johnny *work);
static void Boss7Johnny__State_Thrown(Boss7Johnny *work);
static void Boss7Johnny__State_ThrowFall(Boss7Johnny *work);
static void Boss7Johnny__State_ThrowLand(Boss7Johnny *work);
static void Boss7Johnny__State_ThrowLanding(Boss7Johnny *work);
static void Boss7Johnny__State_StartThrowSit(Boss7Johnny *work);
static void Boss7Johnny__State_ThrowSit(Boss7Johnny *work);
static void Boss7Johnny__State_StartThrowStand(Boss7Johnny *work);
static void Boss7Johnny__State_ThrowStand(Boss7Johnny *work);
static void Boss7Johnny__State_HurtStart(Boss7Johnny *work);
static void Boss7Johnny__State_StartHurtRise(Boss7Johnny *work);
static void Boss7Johnny__State_HurtRise(Boss7Johnny *work);
static void Boss7Johnny__State_HurtLand(Boss7Johnny *work);
static void Boss7Johnny__State_HurtRecover(Boss7Johnny *work);
static void Boss7Johnny__State_DieFadeOut(Boss7Johnny *work);
static void Boss7Johnny__State_DieExplode(Boss7Johnny *work);
static void Boss7Johnny__State_DieFadeIn(Boss7Johnny *work);
static void Boss7Johnny__State_DieDone(Boss7Johnny *work);
static void Boss7Johnny__HandleRunMovement(Boss7Johnny *work);
static void Boss7Johnny__HandleAirMovement(Boss7Johnny *work);

// --------------------
// FUNCTIONS
// --------------------

// Each frame: lets the computer choose its presses, turns them into input, and runs what the body does.
NONMATCH_FUNC void Boss7Johnny__State_Active(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->aiButtons = 0;
    if ((work->bossFlags & BOSS7_FLAG_AI_RESTART) != 0)
    {
        work->aiState = Boss7Johnny__State2_2167540;
        work->bossFlags &= ~BOSS7_FLAG_AI_RESTART;
    }

    if (work->aiState != NULL && (work->bossFlags & BOSS7_FLAG_AI_STOPPED) == 0)
        work->aiState(work);

    Boss7__ReadInputs(&work->gameWork);

    if (work->state != NULL)
        work->state(work);

    ProcessSpatialSfx(work->gameWork.objWork.sequencePlayerPtr, &work->gameWork.objWork.position);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x300
	mov r1, #0
	strh r1, [r0, #0xd0]
	ldr r0, [r4, #0x3d4]
	tst r0, #0x20
	beq _02164650
	ldr r0, =Boss7Johnny__State2_2167540
	str r0, [r4, #0x3c8]
	ldr r0, [r4, #0x3d4]
	bic r0, r0, #0x20
	str r0, [r4, #0x3d4]
_02164650:
	ldr r1, [r4, #0x3c8]
	cmp r1, #0
	beq _02164670
	ldr r0, [r4, #0x3d4]
	tst r0, #0x10
	bne _02164670
	mov r0, r4
	blx r1
_02164670:
	mov r0, r4
	bl Boss7__ReadInputs
	ldr r1, [r4, #0x3cc]
	cmp r1, #0
	beq _0216468C
	mov r0, r4
	blx r1
_0216468C:
	ldr r0, [r4, #0x138]
	add r1, r4, #0x44
	bl ProcessSpatialSfx
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Releases the models.
NONMATCH_FUNC void Boss7Johnny__Destructor(Task *task)
{
#ifdef NON_MATCHING
    Boss7Johnny *work = TaskGetWork(task, Boss7Johnny);

    AnimatorMDL__Release(&work->aniBoard);
    AnimatorMDL__Release(&work->aniEffect);
    AnimatorMDL__Release(&work->aniBody);
    GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	add r0, r4, #0x338
	add r0, r0, #0x800
	bl AnimatorMDL__Release
	add r0, r4, #0x7c
	add r0, r0, #0xc00
	bl AnimatorMDL__Release
	add r0, r4, #0x1f4
	add r0, r0, #0x800
	bl AnimatorMDL__Release
	mov r0, r5
	bl GameObject__Destructor
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Draws him, his board under his hip and, after a throw, the effect round him.
NONMATCH_FUNC void Boss7Johnny__Draw(void)
{
#ifdef NON_MATCHING
    Boss7Johnny *work = TaskGetWorkCurrent(Boss7Johnny);
    VecFx32 offset;
    MtxFx33 mtxPitch;
    FXMatrix33 mtxBoard;
    u16 angle;

    work->aniBody.work.translation   = work->gameWork.objWork.position;
    work->aniBody.work.translation.y = -work->aniBody.work.translation.y;

    offset.x = -work->aniBody.work.translation2.x;
    offset.y = -work->aniBody.work.translation2.y;
    offset.z = -work->aniBody.work.translation2.z;
    VEC_Add(&work->aniBody.work.translation, &offset, &work->aniBody.work.translation);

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

    angle = -work->pitch;
    MTX_RotZ33(&mtxPitch, SinFX(angle), CosFX(angle));
    MTX_Concat33((MtxFx33 *)&work->aniBody.work.rotation, &mtxPitch, (MtxFx33 *)&work->aniBody.work.rotation);

    work->aniEffect.work.rotation      = work->aniBody.work.rotation;
    work->aniEffect.work.translation   = work->gameWork.objWork.position;
    work->aniEffect.work.translation.y = -work->aniEffect.work.translation.y;

    VecMath__RemoveScale((FXMatrix33 *)&work->mtxHip, &mtxBoard);
    *(FXMatrix33 *)&work->aniBoard.work.rotation = mtxBoard;
    work->aniBoard.work.translation              = work->mtxHip.translation;

    // while hidden it only animates, and only as long as it flashes
    if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW) != 0)
    {
        if (work->gameWork.blinkTimer == 0)
            return;

        AnimatorMDL__ProcessAnimation(&work->aniBody);
        AnimatorMDL__ProcessAnimation(&work->aniBoard);
        if ((work->bossFlags & BOSS7_FLAG_SHOW_EFFECT) != 0)
            AnimatorMDL__ProcessAnimation(&work->aniEffect);
    }
    else
    {
        AnimatorMDL__ProcessAnimation(&work->aniBody);
        AnimatorMDL__ProcessAnimation(&work->aniBoard);
        AnimatorMDL__Draw(&work->aniBody);
        AnimatorMDL__Draw(&work->aniBoard);
        if ((work->bossFlags & BOSS7_FLAG_SHOW_EFFECT) != 0)
        {
            AnimatorMDL__ProcessAnimation(&work->aniEffect);
            AnimatorMDL__Draw(&work->aniEffect);
        }

        BossHelpers__Model__SetMatrixMode(BOSS7JOHNNY_NODE_HIP, &work->mtxHip);
        BossHelpers__Model__SetMatrixMode(BOSS7JOHNNY_NODE_HEAD, &work->mtxHead);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, lr}
	sub sp, sp, #0x54
	bl GetCurrentTaskWork_
	mov r4, r0
	add r0, r4, #0x1f4
	add r5, r0, #0x800
	add r0, r4, #0x44
	add r3, r5, #0x48
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r5, #0x4c]
	add r1, sp, #0x24
	rsb r0, r0, #0
	str r0, [r5, #0x4c]
	ldr r6, [r5, #0x5c]
	ldr r2, [r5, #0x58]
	rsb r7, r6, #0
	ldr r0, [r5, #0x54]
	rsb r6, r2, #0
	rsb r2, r0, #0
	str r2, [sp, #0x24]
	mov r0, r3
	mov r2, r3
	str r6, [sp, #0x28]
	str r7, [sp, #0x2c]
	bl VEC_Add
	ldr r1, [r4, #0x20]
	add r0, r4, #0x500
	tst r1, #1
	ldrh r0, [r0, #0x80]
	beq _0216479C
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
	b _021647D8
_0216479C:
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
_021647D8:
	ldr r0, [r4, #0x57c]
	ldr r2, =FX_SinCosTable_
	rsb r0, r0, #0
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, sp, #0x30
	bl MTX_RotZ33_
	add r0, r5, #0x24
	add r1, sp, #0x30
	mov r2, r0
	bl MTX_Concat33
	add r0, r4, #0x7c
	add r6, r0, #0xc00
	add r0, r4, #0x218
	add r9, r0, #0x800
	ldmia r9!, {r0, r1, r2, r3}
	add r8, r6, #0x24
	stmia r8!, {r0, r1, r2, r3}
	add r0, r4, #0x338
	add r7, r0, #0x800
	ldmia r9!, {r0, r1, r2, r3}
	stmia r8!, {r0, r1, r2, r3}
	ldr r0, [r9, #0]
	add lr, r4, #0x44
	str r0, [r8]
	add ip, r6, #0x48
	ldmia lr, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	ldr r2, [r6, #0x4c]
	add r10, r4, #0x194
	rsb r2, r2, #0
	add r0, r10, #0x800
	add r1, sp, #0
	str r2, [r6, #0x4c]
	bl VecMath__RemoveScale
	add r0, r4, #0x1b8
	add ip, sp, #0
	add r9, r0, #0x800
	ldmia ip!, {r0, r1, r2, r3}
	add r10, r7, #0x24
	stmia r10!, {r0, r1, r2, r3}
	ldmia ip!, {r0, r1, r2, r3}
	stmia r10!, {r0, r1, r2, r3}
	ldr r0, [ip]
	add r8, r7, #0x48
	str r0, [r10]
	ldmia r9, {r0, r1, r2}
	stmia r8, {r0, r1, r2}
	ldr r0, [r4, #0x20]
	tst r0, #0x20
	beq _0216490C
	add r0, r4, #0x300
	ldrsh r0, [r0, #0x50]
	cmp r0, #0
	addeq sp, sp, #0x54
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, pc}
	mov r0, r5
	bl AnimatorMDL__ProcessAnimation
	mov r0, r7
	bl AnimatorMDL__ProcessAnimation
	ldr r0, [r4, #0x3d4]
	tst r0, #0x200
	addeq sp, sp, #0x54
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, pc}
	mov r0, r6
	bl AnimatorMDL__ProcessAnimation
	add sp, sp, #0x54
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, pc}
_0216490C:
	mov r0, r5
	bl AnimatorMDL__ProcessAnimation
	mov r0, r7
	bl AnimatorMDL__ProcessAnimation
	mov r0, r5
	bl AnimatorMDL__Draw
	mov r0, r7
	bl AnimatorMDL__Draw
	ldr r0, [r4, #0x3d4]
	tst r0, #0x200
	beq _02164948
	mov r0, r6
	bl AnimatorMDL__ProcessAnimation
	mov r0, r6
	bl AnimatorMDL__Draw
_02164948:
	add r0, r4, #0x194
	add r1, r0, #0x800
	mov r0, #0x1a
	bl BossHelpers__Model__SetMatrixMode
	add r0, r4, #0x1c4
	add r1, r0, #0x800
	mov r0, #0x19
	bl BossHelpers__Model__SetMatrixMode
	add sp, sp, #0x54
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Draws the defeated model, spinning as it flies off.
NONMATCH_FUNC void Boss7Johnny__Draw_2164974(void)
{
#ifdef NON_MATCHING
    Boss7Johnny *work = TaskGetWorkCurrent(Boss7Johnny);
    VecFx32 offset;
    MtxFx33 mtxSpin;
    u16 angle;

    work->aniBody.work.translation   = work->gameWork.objWork.position;
    work->aniBody.work.translation.y = -work->aniBody.work.translation.y;

    offset.x = -work->aniBody.work.translation2.x;
    offset.y = -work->aniBody.work.translation2.y;
    offset.z = -work->aniBody.work.translation2.z;
    VEC_Add(&work->aniBody.work.translation, &offset, &work->aniBody.work.translation);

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

    work->pitch += BOSS7JOHNNY_SPIN_STEP;
    MTX_RotZ33(&mtxSpin, SinFX((u16)work->pitch), CosFX((u16)work->pitch));
    MTX_Concat33((MtxFx33 *)&work->aniBody.work.rotation, &mtxSpin, (MtxFx33 *)&work->aniBody.work.rotation);

    AnimatorMDL__ProcessAnimation(&work->aniBody);
    AnimatorMDL__Draw(&work->aniBody);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x30
	bl GetCurrentTaskWork_
	mov r4, r0
	add r0, r4, #0x1f4
	add r5, r0, #0x800
	add r0, r4, #0x44
	add r3, r5, #0x48
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r5, #0x4c]
	add r1, sp, #0
	rsb r0, r0, #0
	str r0, [r5, #0x4c]
	ldr ip, [r5, #0x5c]
	ldr r2, [r5, #0x58]
	rsb lr, ip, #0
	ldr r0, [r5, #0x54]
	rsb ip, r2, #0
	rsb r2, r0, #0
	str r2, [sp]
	mov r0, r3
	mov r2, r3
	str ip, [sp, #4]
	str lr, [sp, #8]
	bl VEC_Add
	ldr r1, [r4, #0x20]
	add r0, r4, #0x500
	tst r1, #1
	ldrh r0, [r0, #0x80]
	beq _02164A30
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
	b _02164A6C
_02164A30:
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
_02164A6C:
	ldr r0, [r4, #0x57c]
	ldr r2, =FX_SinCosTable_
	add r0, r0, #0x55
	add r3, r0, #0x1500
	mov r0, r3, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, sp, #0xc
	str r3, [r4, #0x57c]
	bl MTX_RotZ33_
	add r0, r5, #0x24
	add r1, sp, #0xc
	mov r2, r0
	bl MTX_Concat33
	mov r0, r5
	bl AnimatorMDL__ProcessAnimation
	mov r0, r5
	bl AnimatorMDL__Draw
	add sp, sp, #0x30
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Puts the hit boxes on the head and on the hip.
NONMATCH_FUNC void Boss7Johnny__Collide(void)
{
#ifdef NON_MATCHING
    Boss7Johnny *work = TaskGetWorkCurrent(Boss7Johnny);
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

    if (work->sfxCooldown != 0)
        work->sfxCooldown--;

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
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	bl GetCurrentTaskWork_
	ldr r1, [r0, #0x18]
	tst r1, #0xc
	ldmneia sp!, {r4, r5, r6, r7, r8, pc}
	tst r1, #2
	ldmneia sp!, {r4, r5, r6, r7, r8, pc}
	add r1, r0, #0x500
	ldrh r2, [r1, #0x82]
	cmp r2, #0
	subne r0, r2, #1
	strneh r0, [r1, #0x82]
	ldmneia sp!, {r4, r5, r6, r7, r8, pc}
	ldrh r2, [r1, #0x86]
	cmp r2, #0
	subne r2, r2, #1
	strneh r2, [r1, #0x86]
	add r1, r0, #0x300
	ldrsh r1, [r1, #0x50]
	cmp r1, #0
	ldmneia sp!, {r4, r5, r6, r7, r8, pc}
	add r1, r0, #0xbc
	add r5, r0, #0x3fc
	add r6, r1, #0x400
	mov r4, #0
	add r7, r0, #0x1e8
	add r8, r0, #0x1b8
_02164B4C:
	ldr r0, [r5, #0x18]
	tst r0, #4
	beq _02164B70
	ldr r2, [r7, #0x804]
	ldr r1, [r7, #0x800]
	ldr r3, [r7, #0x808]
	mov r0, r5
	rsb r2, r2, #0
	bl BossHelpers__Collision__HandleColliderSimple
_02164B70:
	ldr r0, [r6, #0x18]
	tst r0, #4
	beq _02164B94
	ldr r2, [r8, #0x804]
	ldr r1, [r8, #0x800]
	ldr r3, [r8, #0x808]
	mov r0, r6
	rsb r2, r2, #0
	bl BossHelpers__Collision__HandleColliderSimple
_02164B94:
	add r4, r4, #1
	cmp r4, #3
	add r5, r5, #0x40
	add r6, r6, #0x40
	blt _02164B4C
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// The player touched one of his weak boxes: hurts him, bounces off his guard, or pushes the two apart.
NONMATCH_FUNC void Boss7Johnny__OnDefend_2164BAC(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Player *player    = (Player *)rect1->parent;
    Boss7Johnny *work = (Boss7Johnny *)rect2->parent;

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
        return;

    if ((work->bossFlags & BOSS7_FLAG_GUARDING) != 0)
    {
        if (gPlayer->blinkTimer != 0)
            return;

        Boss7__CreateHitB(&gPlayer->aniPlayerModel.ani.work.translation);
        PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7JOHNNY_SFX_GUARD);
        Boss7Stage__Action_RepelPlayer(&work->gameWork.objWork, player);
    }
    else if ((player->colliders[1].flag & OBS_RECT_WORK_FLAG_ENABLED) != 0)
    {
        Boss7Whisker *whisker = work->stage->whisker;

        if (whisker != NULL && whisker->health <= 0)
        {
            Boss7Stage__Action_RepelPlayer(&work->gameWork.objWork, player);
            return;
        }

        Boss7Johnny__Action_Hit(work);
        Boss7__CreateHitA(&gPlayer->aniPlayerModel.ani.work.translation);
        PlaySfxEx(NULL, -1, -1, -1, 0, BOSS7JOHNNY_SFX_HIT);
        NNS_SndPlayerStopSeq(work->gameWork.objWork.sequencePlayerPtr, 0);
        Boss7Johnny__PlayHurtVoiceClip(work);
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

            speed                  = BOSS7JOHNNY_BOUNCE_SPEED;
            player->objWork.flow.x = work->gameWork.objWork.position.x + (overlap << FX32_SHIFT) - player->objWork.position.x;
        }
        else
        {
            s32 overlap = rect2->rect.pos.x + rect2->rect.left - rect1->rect.right;

            player->objWork.flow.x = work->gameWork.objWork.position.x + (overlap << FX32_SHIFT) - player->objWork.position.x;
            speed                  = -BOSS7JOHNNY_BOUNCE_SPEED;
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
	beq _02164C34
	ldr r0, =gPlayer
	ldr r1, [r0, #0]
	add r0, r1, #0x600
	ldrsh r0, [r0, #0x82]
	cmp r0, #0
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	add r0, r1, #0x1b0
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
_02164C34:
	ldr r2, [r5, #0x568]
	tst r2, #4
	beq _02164CCC
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x370]
	cmp r0, #0
	beq _02164C74
	add r0, r0, #0x300
	ldrsh r0, [r0, #0xd2]
	cmp r0, #0
	bgt _02164C74
	mov r0, r4
	mov r1, r5
	bl Boss7Stage__Action_RepelPlayer
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
_02164C74:
	mov r0, r4
	bl Boss7Johnny__Action_Hit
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
	bl Boss7Johnny__PlayHurtVoiceClip
	mov r0, r5
	bl Player__Action_DestroyAttackRecoil
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
_02164CCC:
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
	bge _02164D20
	ldrsh ip, [r1, #6]
	ldr lr, [r1, #0xc]
	ldrsh r1, [r0, #0]
	add ip, lr, ip
	mov r0, #0x4000
	sub r1, ip, r1
	add r1, r2, r1, lsl #12
	sub r1, r1, r3
	str r1, [r5, #0xb0]
	b _02164D48
_02164D20:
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
_02164D48:
	ldr r1, [r4, #0x3d4]
	tst r1, #8
	bne _02164D70
	ldr r2, [r5, #0xb0]
	rsb r1, r0, #0
	mov r2, r2, asr #1
	str r2, [r5, #0xb0]
	rsb r2, r2, #0
	str r2, [r4, #0xb0]
	str r1, [r4, #0x98]
_02164D70:
	ldr r1, [r5, #0x1c]
	tst r1, #0x8000
	strne r0, [r5, #0x98]
	streq r0, [r5, #0xc8]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// His attack touched the player: an attacking player only bounces off.
NONMATCH_FUNC void Boss7Johnny__OnHit_2164D8C(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Player *player    = (Player *)rect2->parent;
    Boss7Johnny *work = (Boss7Johnny *)rect1->parent;

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
        return;

    if ((player->colliders[1].flag & OBS_RECT_WORK_FLAG_ENABLED) != 0)
    {
        Boss7Stage__Action_RepelPlayer(&work->gameWork.objWork, player);
        ObjRect__FuncNoHit(rect1, rect2);

        if (work->sfxCooldown != 0)
            return;

        Boss7__CreateHitB(&gPlayer->aniPlayerModel.ani.work.translation);
        PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7JOHNNY_SFX_GUARD);
        work->sfxCooldown = BOSS7JOHNNY_REHIT_FRAMES;
    }
    else if (Boss7Stage__JohnnyFunc_215E770(work))
    {
        PlayVoiceClipEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7JOHNNY_VOICE_HIT);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r5, r1
	ldr r1, [r5, #0x1c]
	mov r6, r0
	ldrh r0, [r1, #0]
	ldr r4, [r6, #0x1c]
	cmp r0, #1
	addne sp, sp, #8
	ldmneia sp!, {r4, r5, r6, pc}
	ldr r0, [r1, #0x568]
	tst r0, #4
	mov r0, r4
	beq _02164E30
	bl Boss7Stage__Action_RepelPlayer
	mov r0, r6
	mov r1, r5
	bl ObjRect__FuncNoHit
	add r0, r4, #0x500
	ldrh r0, [r0, #0x86]
	cmp r0, #0
	addne sp, sp, #8
	ldmneia sp!, {r4, r5, r6, pc}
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
	add r0, r4, #0x500
	mov r1, #0xa
	strh r1, [r0, #0x86]
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
_02164E30:
	bl Boss7Stage__JohnnyFunc_215E770
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, r5, r6, pc}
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
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// The weak boxes on, the attack boxes off.
NONMATCH_FUNC void Boss7Johnny__SetBoxesNormal(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->headColliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->headColliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->bossFlags &= ~BOSS7_FLAG_GUARDING;
#else
    // clang-format off
	ldr r1, [r0, #0x414]
	orr r1, r1, #4
	str r1, [r0, #0x414]
	ldr r1, [r0, #0x4d4]
	orr r1, r1, #4
	str r1, [r0, #0x4d4]
	ldr r1, [r0, #0x454]
	bic r1, r1, #4
	str r1, [r0, #0x454]
	ldr r1, [r0, #0x514]
	bic r1, r1, #4
	str r1, [r0, #0x514]
	ldr r1, [r0, #0x3d4]
	bic r1, r1, #4
	str r1, [r0, #0x3d4]
	bx lr
// clang-format on
#endif
}

// The weak boxes off, the attack boxes on.
NONMATCH_FUNC void Boss7Johnny__SetBoxesAttack(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->headColliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->headColliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->bossFlags &= ~BOSS7_FLAG_GUARDING;
#else
    // clang-format off
	ldr r1, [r0, #0x414]
	bic r1, r1, #4
	str r1, [r0, #0x414]
	ldr r1, [r0, #0x4d4]
	bic r1, r1, #4
	str r1, [r0, #0x4d4]
	ldr r1, [r0, #0x454]
	orr r1, r1, #4
	str r1, [r0, #0x454]
	ldr r1, [r0, #0x514]
	orr r1, r1, #4
	str r1, [r0, #0x514]
	ldr r1, [r0, #0x3d4]
	bic r1, r1, #4
	str r1, [r0, #0x3d4]
	bx lr
// clang-format on
#endif
}

// The weak boxes only guard: hits bounce off.
NONMATCH_FUNC void Boss7Johnny__SetBoxesGuard(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->headColliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->headColliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->bossFlags |= BOSS7_FLAG_GUARDING;
#else
    // clang-format off
	ldr r1, [r0, #0x414]
	orr r1, r1, #4
	str r1, [r0, #0x414]
	ldr r1, [r0, #0x4d4]
	orr r1, r1, #4
	str r1, [r0, #0x4d4]
	ldr r1, [r0, #0x454]
	bic r1, r1, #4
	str r1, [r0, #0x454]
	ldr r1, [r0, #0x514]
	bic r1, r1, #4
	str r1, [r0, #0x514]
	ldr r1, [r0, #0x3d4]
	orr r1, r1, #4
	str r1, [r0, #0x3d4]
	bx lr
// clang-format on
#endif
}

// The heavier fall of a jump.
NONMATCH_FUNC void Boss7Johnny__SetFallGravity(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    StageTask__SetGravity(&work->gameWork.objWork, BOSS7JOHNNY_GRAVITY, BOSS7JOHNNY_FALL_LIMIT);
#else
    // clang-format off
	ldr ip, =StageTask__SetGravity
	mov r1, #0x2a0
	mov r2, #0xf000
	bx ip
// clang-format on
#endif
}

// The same values again, for the landing.
NONMATCH_FUNC void Boss7Johnny__SetLandGravity(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    StageTask__SetGravity(&work->gameWork.objWork, BOSS7JOHNNY_GRAVITY, BOSS7JOHNNY_FALL_LIMIT);
#else
    // clang-format off
	ldr ip, =StageTask__SetGravity
	mov r1, #0x2a0
	mov r2, #0xf000
	bx ip
// clang-format on
#endif
}

// How far the board's heading is from a point, the short way round; the heading to it goes to outAngle.
NONMATCH_FUNC u16 Boss7Johnny__GetAngleTo(Boss7Johnny *work, const VecFx32 *target, u16 *outAngle)
{
#ifdef NON_MATCHING
    VecFx32 center;
    VecFx32 distance;
    u16 angle;
    u16 left, right;

    center.x = work->gameWork.objWork.position.x - work->aniBody.work.translation2.x;
    center.y = work->gameWork.objWork.position.y + work->aniBody.work.translation2.y;
    center.z = work->gameWork.objWork.position.z - work->aniBody.work.translation2.z;
    VEC_Subtract(target, &center, &distance);
    angle = FX_Atan2Idx(distance.y, distance.x);

    left  = MATH_ABS(angle - work->gameWork.objWork.dir.z);
    right = MATH_ABS(work->gameWork.objWork.dir.z - angle);

    if (outAngle != NULL)
        *outAngle = angle;

    return right < left ? MATH_ABS(work->gameWork.objWork.dir.z - angle) : MATH_ABS(angle - work->gameWork.objWork.dir.z);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x18
	mov r5, r0
	ldr r3, [r5, #0x44]
	ldr r0, [r5, #0xa48]
	mov r4, r2
	sub r0, r3, r0
	str r0, [sp, #0xc]
	ldr r3, [r5, #0x48]
	ldr r2, [r5, #0xa4c]
	mov r0, r1
	add r1, r3, r2
	str r1, [sp, #0x10]
	ldr r3, [r5, #0x4c]
	ldr r2, [r5, #0xa50]
	add r1, sp, #0xc
	sub r3, r3, r2
	add r2, sp, #0
	str r3, [sp, #0x14]
	bl VEC_Subtract
	ldr r0, [sp, #4]
	ldr r1, [sp]
	bl FX_Atan2Idx
	ldrh r1, [r5, #0x34]
	subs ip, r0, r1
	rsbmi r3, ip, #0
	movpl r3, ip
	subs r5, r1, r0
	rsbmi r1, r5, #0
	movpl r1, r5
	mov r1, r1, lsl #0x10
	mov r2, r1, lsr #0x10
	mov r1, r3, lsl #0x10
	cmp r2, r1, lsr #16
	bge _02164FF8
	cmp r5, #0
	rsblt r5, r5, #0
	mov r1, r5, lsl #0x10
	b _02165004
_02164FF8:
	cmp ip, #0
	rsblt ip, ip, #0
	mov r1, ip, lsl #0x10
_02165004:
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	cmp r4, #0
	strneh r0, [r4]
	mov r0, r1
	add sp, sp, #0x18
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Turns the board toward a point: a step a frame, or all at once once the frames are up.
NONMATCH_FUNC void Boss7Johnny__TurnTo(Boss7Johnny *work, const VecFx32 *target, u16 frames)
{
#ifdef NON_MATCHING
    u16 angle;

    Boss7Johnny__GetAngleTo(work, target, &angle);
    work->gameWork.objWork.dir.z = frames == 0 ? angle : BossHelpers__Math__Func_2039264(work->gameWork.objWork.dir.z, angle, BOSS7JOHNNY_TURN_STEP);
    Boss7Johnny__UpdatePitch(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r2
	add r2, sp, #0
	mov r5, r0
	bl Boss7Johnny__GetAngleTo
	cmp r4, #0
	ldreqh r0, [sp]
	beq _02165054
	ldrh r0, [r5, #0x34]
	ldrh r1, [sp]
	ldr r2, =0x0000038E
	bl BossHelpers__Math__Func_2039264
_02165054:
	strh r0, [r5, #0x34]
	mov r0, r5
	bl Boss7Johnny__UpdatePitch
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// The model leans the way the board heads.
NONMATCH_FUNC void Boss7Johnny__UpdatePitch(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->pitch = work->gameWork.objWork.dir.z + 0x4000;
#else
    // clang-format off
	ldrh r1, [r0, #0x34]
	add r1, r1, #0x4000
	str r1, [r0, #0x57c]
	bx lr
// clang-format on
#endif
}

// Moves the model so that it turns about the hip.
NONMATCH_FUNC void Boss7Johnny__CenterOnHip(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    VecFx32 hip = work->mtxHip.translation;
    VecFx32 position;

    position.x = work->gameWork.objWork.position.x;
    position.y = -work->gameWork.objWork.position.y;
    position.z = work->gameWork.objWork.position.z;
    VEC_Subtract(&position, &hip, &work->aniBody.work.translation2);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #0x18
	mov r3, r0
	add r0, r3, #0x1b8
	add r0, r0, #0x800
	add r4, sp, #0xc
	ldmia r0, {r0, r1, r2}
	stmia r4, {r0, r1, r2}
	ldr r0, [r3, #0x48]
	add r2, r3, #0x248
	ldr lr, [r3, #0x4c]
	ldr r3, [r3, #0x44]
	rsb ip, r0, #0
	add r0, sp, #0
	mov r1, r4
	add r2, r2, #0x800
	str r3, [sp]
	str ip, [sp, #4]
	str lr, [sp, #8]
	bl VEC_Subtract
	add sp, sp, #0x18
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__ResetCenter(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->aniBody.work.translation2.x = 0;
    work->aniBody.work.translation2.y = 0;
    work->aniBody.work.translation2.z = 0;
#else
    // clang-format off
	mov r1, #0
	str r1, [r0, #0xa48]
	str r1, [r0, #0xa4c]
	str r1, [r0, #0xa50]
	bx lr
// clang-format on
#endif
}

// Whisker asks for the team attack.
NONMATCH_FUNC void Boss7Johnny__Func_21650E4(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->bossFlags |= BOSS7_FLAG_TEAM_CALLED;
#else
    // clang-format off
	ldr r1, [r0, #0x3d4]
	orr r1, r1, #0x40
	str r1, [r0, #0x3d4]
	bx lr
// clang-format on
#endif
}

// Goes back to standing (or running, if he still moves).
NONMATCH_FUNC void Boss7Johnny__Action_21650F4(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__SetBoxesNormal(work);

    if (work->gameWork.objWork.velocity.x != 0)
    {
        Boss7Johnny__Action_Run(work);
        return;
    }

    switch (work->gameWork.actionState)
    {
        case BOSS7JOHNNY_ACTION_STAND:
            Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_STAND, TRUE);
            break;

        case BOSS7JOHNNY_ACTION_TURN:
        case BOSS7JOHNNY_ACTION_RUN_START:
        case BOSS7JOHNNY_ACTION_RUN:
            Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_RUN_STOP, FALSE);
            break;

        default:
            if (Boss7Johnny__CheckAnimFinished(work))
                Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_STAND, TRUE);
            break;
    }

    work->state = Boss7Johnny__State_Stand;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__SetBoxesNormal
	ldr r0, [r4, #0x98]
	cmp r0, #0
	beq _02165118
	mov r0, r4
	bl Boss7Johnny__Action_Run
	ldmia sp!, {r4, pc}
_02165118:
	add r0, r4, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	b _02165164
_0216512C:
	b _0216513C
	b _02165150
	b _02165150
	b _02165150
_0216513C:
	mov r0, r4
	mov r1, #0
	mov r2, #1
	bl Boss7Johnny__SetAction
	b _02165184
_02165150:
	mov r0, r4
	mov r1, #4
	mov r2, #0
	bl Boss7Johnny__SetAction
	b _02165184
_02165164:
	mov r0, r4
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	beq _02165184
	mov r0, r4
	mov r1, #0
	mov r2, #1
	bl Boss7Johnny__SetAction
_02165184:
	ldr r0, =Boss7Johnny__State_Stand
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Standing: waits for a press.
NONMATCH_FUNC void Boss7Johnny__State_Stand(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    u16 buttons;

    if (work->gameWork.actionState == BOSS7JOHNNY_ACTION_RUN_STOP && Boss7Johnny__CheckAnimFinished(work))
        Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_STAND, TRUE);

    if (Boss7Stage__CheckWhiskerOnGround(&work->gameWork.objWork))
    {
        Boss7Johnny__Action_Fall(work);
        return;
    }

    buttons = work->input.btnDown;

    if ((buttons & PAD_BUTTON_B) != 0 && (buttons & PAD_KEY_DOWN) != 0)
    {
        Boss7Johnny__Action_DropDown(work);
        return;
    }

    if ((work->input.btnPress & PAD_BUTTON_B) != 0)
    {
        Boss7Johnny__Action_Jump(work);
        return;
    }

    if ((buttons & (PAD_KEY_RIGHT | PAD_KEY_LEFT)) != 0 || work->gameWork.objWork.velocity.x != 0)
        Boss7Johnny__Action_Run(work);

    buttons = work->input.btnDown;

    if ((buttons & PAD_BUTTON_A) != 0)
    {
        Boss7Stage__JohnnyFunc_215E1EC(work);
        Boss7Johnny__Action_Dive(work);
    }
    else if ((buttons & PAD_BUTTON_Y) != 0 && (buttons & PAD_KEY_UP) != 0)
    {
        Boss7Stage__JohnnyFunc_215E1EC(work);
        Boss7Johnny__Action_TeamAttack(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	ldrh r1, [r1, #0x58]
	cmp r1, #4
	bne _021651C8
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	beq _021651C8
	mov r0, r4
	mov r1, #0
	mov r2, #1
	bl Boss7Johnny__SetAction
_021651C8:
	mov r0, r4
	bl Boss7Stage__CheckWhiskerOnGround
	cmp r0, #0
	beq _021651E4
	mov r0, r4
	bl Boss7Johnny__Action_Fall
	ldmia sp!, {r4, pc}
_021651E4:
	add r0, r4, #0x300
	ldrh r1, [r0, #0x74]
	tst r1, #2
	beq _02165208
	tst r1, #0x80
	beq _02165208
	mov r0, r4
	bl Boss7Johnny__Action_DropDown
	ldmia sp!, {r4, pc}
_02165208:
	add r0, r4, #0x300
	ldrh r0, [r0, #0x78]
	tst r0, #2
	beq _02165224
	mov r0, r4
	bl Boss7Johnny__Action_Jump
	ldmia sp!, {r4, pc}
_02165224:
	tst r1, #0x30
	ldreq r0, [r4, #0x98]
	cmpeq r0, #0
	beq _0216523C
	mov r0, r4
	bl Boss7Johnny__Action_Run
_0216523C:
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #1
	beq _02165260
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E1EC
	mov r0, r4
	bl Boss7Johnny__Action_Dive
	ldmia sp!, {r4, pc}
_02165260:
	tst r0, #0x800
	ldmeqia sp!, {r4, pc}
	tst r0, #0x40
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E1EC
	mov r0, r4
	bl Boss7Johnny__Action_TeamAttack
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Leaves the ground without jumping.
NONMATCH_FUNC void Boss7Johnny__Action_Fall(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->state = Boss7Johnny__State_StartFall;
    work->bossFlags |= BOSS7_FLAG_FALLING;
#else
    // clang-format off
	ldr r2, [r0, #0x20]
	ldr r1, =Boss7Johnny__State_StartFall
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
NONMATCH_FUNC void Boss7Johnny__Action_Jump(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_JUMP_START, FALSE);
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->state                      = Boss7Johnny__State_JumpStart;
    work->gameWork.objWork.userTimer = 0;
    work->gameWork.objWork.userWork  = 0;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r2, #0
	str r2, [r4, #0x98]
	mov r1, #5
	bl Boss7Johnny__SetAction
	ldr r1, [r4, #0x1c]
	ldr r0, =Boss7Johnny__State_JumpStart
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

NONMATCH_FUNC void Boss7Johnny__State_JumpStart(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (Boss7Johnny__CheckAnimFinished(work))
        work->state = Boss7Johnny__State_JumpLaunch;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Johnny__State_JumpLaunch
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_JumpLaunch(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7JOHNNY_SFX_JUMP);
    Boss7Johnny__HandleAirMovement(work);
    work->gameWork.objWork.velocity.y = BOSS7JOHNNY_JUMP_SPEED;
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_JUMP_RISE, TRUE);
    work->state = Boss7Johnny__State_JumpRise;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r1, #0
	mov r2, #0xe9
	str r1, [sp]
	sub r1, r2, #0xea
	mov r4, r0
	str r2, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	mov r0, r4
	bl Boss7Johnny__HandleAirMovement
	mov r3, #0xd000
	rsb r3, r3, #0
	mov r0, r4
	mov r1, #6
	mov r2, #1
	str r3, [r4, #0x9c]
	bl Boss7Johnny__SetAction
	ldr r0, =Boss7Johnny__State_JumpRise
	str r0, [r4, #0x3cc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Rising: letting go of the button cuts the jump short.
NONMATCH_FUNC void Boss7Johnny__State_JumpRise(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__HandleAirMovement(work);

    if ((work->input.btnDown & PAD_BUTTON_B) == 0)
    {
        work->gameWork.objWork.velocity.y = BOSS7JOHNNY_SHORT_HOP_SPEED;
        work->state                       = Boss7Johnny__State_StartFall;
    }

    if (work->gameWork.objWork.velocity.y >= 0)
        work->state = Boss7Johnny__State_StartFall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__HandleAirMovement
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #2
	bne _021653B8
	mov r1, #0x3000
	rsb r1, r1, #0
	ldr r0, =Boss7Johnny__State_StartFall
	str r1, [r4, #0x9c]
	str r0, [r4, #0x3cc]
_021653B8:
	ldr r0, [r4, #0x9c]
	cmp r0, #0
	ldrge r0, =Boss7Johnny__State_StartFall
	strge r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_StartFall(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__HandleAirMovement(work);
    Boss7Johnny__SetFallGravity(work);
    work->state = Boss7Johnny__State_Fall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__HandleAirMovement
	mov r0, r4
	bl Boss7Johnny__SetFallGravity
	ldr r0, =Boss7Johnny__State_Fall
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_Fall(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__HandleAirMovement(work);

    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
        work->state = Boss7Johnny__State_StartLand;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__HandleAirMovement
	ldr r0, [r4, #0x1c]
	tst r0, #1
	ldrne r0, =Boss7Johnny__State_StartLand
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_StartLand(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_LAND, FALSE);
    work->gameWork.objWork.velocity.x = 0;
    Boss7Johnny__SetLandGravity(work);
    work->state = Boss7Johnny__State_Land;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #7
	mov r2, #0
	bl Boss7Johnny__SetAction
	mov r1, #0
	mov r0, r4
	str r1, [r4, #0x98]
	bl Boss7Johnny__SetLandGravity
	ldr r0, =Boss7Johnny__State_Land
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_Land(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (Boss7Johnny__CheckAnimFinished(work))
        Boss7Johnny__Action_21650F4(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Johnny__Action_21650F4
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Drops through the floor he stands on, to the other collision plane.
NONMATCH_FUNC void Boss7Johnny__Action_DropDown(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    Boss7Johnny__SetFallGravity(work);
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_JUMP_START, FALSE);
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->gameWork.objWork.flag &= ~STAGE_TASK_FLAG_ON_PLANE_B;
    work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
    work->state = Boss7Johnny__State_DropStart;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0
	str r1, [r4, #0x98]
	bl Boss7Johnny__SetFallGravity
	mov r0, r4
	mov r1, #5
	mov r2, #0
	bl Boss7Johnny__SetAction
	ldr r1, [r4, #0x1c]
	ldr r0, =Boss7Johnny__State_DropStart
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

NONMATCH_FUNC void Boss7Johnny__State_DropStart(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__HandleAirMovement(work);

    if ((work->input.btnDown & PAD_BUTTON_B) == 0)
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;

    if (Boss7Johnny__CheckAnimFinished(work))
        work->state = Boss7Johnny__State_StartDropFall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__HandleAirMovement
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #2
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #1
	streq r0, [r4, #0x18]
	mov r0, r4
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Johnny__State_StartDropFall
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_StartDropFall(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__HandleAirMovement(work);

    if ((work->input.btnDown & PAD_BUTTON_B) == 0)
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;

    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_JUMP_RISE, TRUE);
    work->state = Boss7Johnny__State_DropFall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__HandleAirMovement
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	mov r1, #6
	mov r2, #1
	tst r0, #2
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #1
	streq r0, [r4, #0x18]
	mov r0, r4
	bl Boss7Johnny__SetAction
	ldr r0, =Boss7Johnny__State_DropFall
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_DropFall(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__HandleAirMovement(work);

    if ((work->input.btnDown & PAD_BUTTON_B) == 0)
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;

    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
        work->state = Boss7Johnny__State_StartDropLand;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__HandleAirMovement
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #2
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #1
	streq r0, [r4, #0x18]
	ldr r0, [r4, #0x1c]
	tst r0, #1
	ldrne r0, =Boss7Johnny__State_StartDropLand
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_StartDropLand(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_LAND, FALSE);
    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;
    Boss7Johnny__SetLandGravity(work);
    work->state = Boss7Johnny__State_DropLand;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #7
	mov r2, #0
	mov r4, r0
	bl Boss7Johnny__SetAction
	mov r0, #0
	str r0, [r4, #0x98]
	ldr r1, [r4, #0x18]
	mov r0, r4
	orr r1, r1, #1
	str r1, [r4, #0x18]
	bl Boss7Johnny__SetLandGravity
	ldr r0, =Boss7Johnny__State_DropLand
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_DropLand(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (Boss7Johnny__CheckAnimFinished(work))
        Boss7Johnny__Action_21650F4(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Johnny__Action_21650F4
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts or keeps running, turning round first when he has to.
NONMATCH_FUNC void Boss7Johnny__Action_Run(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    u32 facingRight = work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X;

    if ((facingRight != 0 && (work->input.btnDown & PAD_KEY_LEFT) != 0) || (facingRight == 0 && (work->input.btnDown & PAD_KEY_RIGHT) != 0))
    {
        Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_TURN, FALSE);
    }
    else if (work->gameWork.actionState == BOSS7JOHNNY_ACTION_TURN)
    {
        Boss7Johnny__Func_215F16C(work);
    }
    else if (work->gameWork.actionState == BOSS7JOHNNY_ACTION_RUN_START)
    {
        Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_RUN, TRUE);
    }
    else if (work->gameWork.objWork.velocity.x == 0 || work->gameWork.actionState != BOSS7JOHNNY_ACTION_RUN_STOP)
    {
        Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_RUN_START, FALSE);
    }

    if (work->gameWork.actionState == BOSS7JOHNNY_ACTION_TURN)
    {
        if ((work->input.btnDown & PAD_KEY_LEFT) != 0)
            work->bossFlags |= BOSS7_FLAG_TURN_LEFT;
        else if ((work->input.btnDown & PAD_KEY_RIGHT) != 0)
            work->bossFlags &= ~BOSS7_FLAG_TURN_LEFT;
    }

    work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_IS_FALLING;
    work->state = Boss7Johnny__State_Run;
    Boss7Johnny__HandleRunMovement(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x20]
	ands r1, r0, #1
	beq _0216560C
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #0x20
	bne _02165624
_0216560C:
	cmp r1, #0
	bne _02165638
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #0x10
	beq _02165638
_02165624:
	mov r0, r4
	mov r1, #1
	mov r2, #0
	bl Boss7Johnny__SetAction
	b _02165694
_02165638:
	add r0, r4, #0x300
	ldrh r1, [r0, #0x58]
	cmp r1, #1
	bne _02165654
	mov r0, r4
	bl Boss7Johnny__Func_215F16C
	b _02165694
_02165654:
	cmp r1, #2
	bne _02165670
	mov r0, r4
	mov r1, #3
	mov r2, #1
	bl Boss7Johnny__SetAction
	b _02165694
_02165670:
	ldr r0, [r4, #0x98]
	cmp r0, #0
	beq _02165684
	cmp r1, #4
	beq _02165694
_02165684:
	mov r0, r4
	mov r1, #2
	mov r2, #0
	bl Boss7Johnny__SetAction
_02165694:
	add r0, r4, #0x300
	ldrh r1, [r0, #0x58]
	cmp r1, #1
	bne _021656D0
	ldrh r0, [r0, #0x74]
	tst r0, #0x20
	beq _021656C0
	ldr r0, [r4, #0x3d4]
	orr r0, r0, #2
	str r0, [r4, #0x3d4]
	b _021656D0
_021656C0:
	tst r0, #0x10
	ldrne r0, [r4, #0x3d4]
	bicne r0, r0, #2
	strne r0, [r4, #0x3d4]
_021656D0:
	ldr r0, [r4, #0x1c]
	ldr r1, =Boss7Johnny__State_Run
	bic r0, r0, #0x10
	str r0, [r4, #0x1c]
	mov r0, r4
	str r1, [r4, #0x3cc]
	bl Boss7Johnny__HandleRunMovement
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}
NONMATCH_FUNC void Boss7Johnny__State_Run(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    u16 buttons = work->input.btnDown;

    if (((buttons & PAD_KEY_LEFT) != 0 && work->gameWork.objWork.velocity.x > 0) || ((buttons & PAD_KEY_RIGHT) != 0 && work->gameWork.objWork.velocity.x < 0))
    {
        if ((buttons & PAD_KEY_LEFT) != 0)
            work->bossFlags |= BOSS7_FLAG_TURN_LEFT;
        else if ((buttons & PAD_KEY_RIGHT) != 0)
            work->bossFlags &= ~BOSS7_FLAG_TURN_LEFT;

        if (work->gameWork.actionState == BOSS7JOHNNY_ACTION_TURN)
        {
            Boss7Stage__JohnnyFunc_215E1EC(work);
            Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_RUN, TRUE);
        }
    }

    if (work->gameWork.actionState == BOSS7JOHNNY_ACTION_TURN)
    {
        if ((work->input.btnDown & PAD_KEY_LEFT) != 0)
            work->bossFlags |= BOSS7_FLAG_TURN_LEFT;
        else if ((work->input.btnDown & PAD_KEY_RIGHT) != 0)
            work->bossFlags &= ~BOSS7_FLAG_TURN_LEFT;
    }

    if (Boss7Stage__CheckWhiskerOnGround(&work->gameWork.objWork))
    {
        Boss7Stage__JohnnyFunc_215E1EC(work);
        Boss7Johnny__Action_Fall(work);
        return;
    }

    if (work->gameWork.actionState == BOSS7JOHNNY_ACTION_TURN)
    {
        if (Boss7Johnny__Func_215F1CC(work))
        {
            Boss7Stage__JohnnyFunc_215E1EC(work);

            if (work->gameWork.objWork.velocity.x == 0 && work->gameWork.objWork.velocity.z == 0)
            {
                Boss7Johnny__Action_21650F4(work);
                return;
            }

            Boss7Johnny__Func_215F16C(work);
        }
    }
    else if (work->gameWork.objWork.velocity.x == 0 && (work->input.btnDown & (PAD_KEY_RIGHT | PAD_KEY_LEFT)) == 0)
    {
        Boss7Stage__JohnnyFunc_215E1EC(work);
        Boss7Johnny__Action_21650F4(work);
        return;
    }
    else if (work->gameWork.actionState == BOSS7JOHNNY_ACTION_RUN_START)
    {
        if (Boss7Johnny__CheckAnimFinished(work))
        {
            Boss7Stage__JohnnyFunc_215E1EC(work);
            Boss7Johnny__Func_215F16C(work);
        }
    }
    else if (work->gameWork.actionState == BOSS7JOHNNY_ACTION_RUN_STOP)
    {
        if ((work->input.btnDown & (PAD_KEY_RIGHT | PAD_KEY_LEFT)) != 0)
        {
            Boss7Stage__JohnnyFunc_215E1EC(work);
            Boss7Johnny__Func_215F16C(work);
        }
        else if (Boss7Johnny__CheckAnimFinished(work))
        {
            Boss7Stage__JohnnyFunc_215E1EC(work);
            Boss7Johnny__Action_21650F4(work);
        }
    }

    Boss7Johnny__HandleRunMovement(work);

    buttons = work->input.btnDown;

    if ((buttons & PAD_BUTTON_B) != 0 && (buttons & PAD_KEY_DOWN) != 0)
    {
        Boss7Stage__JohnnyFunc_215E1EC(work);
        Boss7Johnny__Action_DropDown(work);
    }
    else if ((work->input.btnPress & PAD_BUTTON_B) != 0)
    {
        Boss7Stage__JohnnyFunc_215E1EC(work);
        Boss7Johnny__Action_Jump(work);
    }
    else if ((buttons & PAD_BUTTON_A) != 0)
    {
        Boss7Stage__JohnnyFunc_215E1EC(work);
        Boss7Johnny__Action_Dive(work);
    }
    else if ((buttons & PAD_BUTTON_Y) != 0 && (buttons & PAD_KEY_UP) != 0)
    {
        Boss7Stage__JohnnyFunc_215E1EC(work);
        Boss7Johnny__Action_TeamAttack(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x300
	ldrh r1, [r0, #0x74]
	ands r2, r1, #0x20
	beq _02165718
	ldr r0, [r4, #0x98]
	cmp r0, #0
	bgt _0216572C
_02165718:
	tst r1, #0x10
	beq _0216577C
	ldr r0, [r4, #0x98]
	cmp r0, #0
	bge _0216577C
_0216572C:
	cmp r2, #0
	beq _02165744
	ldr r0, [r4, #0x3d4]
	orr r0, r0, #2
	str r0, [r4, #0x3d4]
	b _02165754
_02165744:
	tst r1, #0x10
	ldrne r0, [r4, #0x3d4]
	bicne r0, r0, #2
	strne r0, [r4, #0x3d4]
_02165754:
	add r0, r4, #0x300
	ldrh r0, [r0, #0x58]
	cmp r0, #1
	bne _0216577C
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E1EC
	mov r0, r4
	mov r1, #3
	mov r2, #1
	bl Boss7Johnny__SetAction
_0216577C:
	add r0, r4, #0x300
	ldrh r1, [r0, #0x58]
	cmp r1, #1
	bne _021657B8
	ldrh r0, [r0, #0x74]
	tst r0, #0x20
	beq _021657A8
	ldr r0, [r4, #0x3d4]
	orr r0, r0, #2
	str r0, [r4, #0x3d4]
	b _021657B8
_021657A8:
	tst r0, #0x10
	ldrne r0, [r4, #0x3d4]
	bicne r0, r0, #2
	strne r0, [r4, #0x3d4]
_021657B8:
	mov r0, r4
	bl Boss7Stage__CheckWhiskerOnGround
	cmp r0, #0
	beq _021657DC
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E1EC
	mov r0, r4
	bl Boss7Johnny__Action_Fall
	ldmia sp!, {r4, pc}
_021657DC:
	add r0, r4, #0x300
	ldrh r2, [r0, #0x58]
	cmp r2, #1
	bne _0216582C
	mov r0, r4
	bl Boss7Johnny__Func_215F1CC
	cmp r0, #0
	beq _021658CC
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E1EC
	ldr r0, [r4, #0x98]
	cmp r0, #0
	ldreq r0, [r4, #0xa0]
	cmpeq r0, #0
	mov r0, r4
	bne _02165824
	bl Boss7Johnny__Action_21650F4
	ldmia sp!, {r4, pc}
_02165824:
	bl Boss7Johnny__Func_215F16C
	b _021658CC
_0216582C:
	ldr r1, [r4, #0x98]
	cmp r1, #0
	bne _02165858
	ldrh r0, [r0, #0x74]
	tst r0, #0x30
	bne _02165858
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E1EC
	mov r0, r4
	bl Boss7Johnny__Action_21650F4
	ldmia sp!, {r4, pc}
_02165858:
	cmp r2, #2
	bne _02165884
	mov r0, r4
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	beq _021658CC
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E1EC
	mov r0, r4
	bl Boss7Johnny__Func_215F16C
	b _021658CC
_02165884:
	cmp r2, #4
	bne _021658CC
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #0x30
	mov r0, r4
	beq _021658B0
	bl Boss7Stage__JohnnyFunc_215E1EC
	mov r0, r4
	bl Boss7Johnny__Func_215F16C
	b _021658CC
_021658B0:
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	beq _021658CC
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E1EC
	mov r0, r4
	bl Boss7Johnny__Action_21650F4
_021658CC:
	mov r0, r4
	bl Boss7Johnny__HandleRunMovement
	add r0, r4, #0x300
	ldrh r1, [r0, #0x74]
	tst r1, #2
	beq _02165900
	tst r1, #0x80
	beq _02165900
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E1EC
	mov r0, r4
	bl Boss7Johnny__Action_DropDown
	ldmia sp!, {r4, pc}
_02165900:
	add r0, r4, #0x300
	ldrh r0, [r0, #0x78]
	tst r0, #2
	beq _02165924
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E1EC
	mov r0, r4
	bl Boss7Johnny__Action_Jump
	ldmia sp!, {r4, pc}
_02165924:
	tst r1, #1
	beq _02165940
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E1EC
	mov r0, r4
	bl Boss7Johnny__Action_Dive
	ldmia sp!, {r4, pc}
_02165940:
	tst r1, #0x800
	ldmeqia sp!, {r4, pc}
	tst r1, #0x40
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Stage__JohnnyFunc_215E1EC
	mov r0, r4
	bl Boss7Johnny__Action_TeamAttack
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Aims his board at the player and flies at him.
NONMATCH_FUNC void Boss7Johnny__Action_Dive(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.objWork.groundVel  = 0;
    Boss7Johnny__SetBoxesNormal(work);
    work->bossFlags |= BOSS7_FLAG_ATTACKING;
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_DIVE_AIM, FALSE);
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES | STAGE_TASK_MOVE_FLAG_DISABLE_ANGLE_UPDATES;
    work->gameWork.objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES);
    work->stateTimer             = BOSS7JOHNNY_AIM_FRAMES;
    work->gameWork.objWork.dir.z = BOSS7JOHNNY_HEADING_UP;
    Boss7Johnny__CenterOnHip(work);
    Boss7Johnny__PlayAttackVoiceClip(work);
    work->state = Boss7Johnny__State_DiveAim;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0
	str r1, [r4, #0x98]
	str r1, [r4, #0xc8]
	bl Boss7Johnny__SetBoxesNormal
	ldr r1, [r4, #0x3d4]
	mov r0, r4
	orr r1, r1, #8
	str r1, [r4, #0x3d4]
	mov r1, #8
	mov r2, #0
	bl Boss7Johnny__SetAction
	ldr r1, [r4, #0x1c]
	ldr r0, =0xFFFF7FFE
	orr r1, r1, #0x50
	orr r1, r1, #0x20000000
	and r0, r1, r0
	str r0, [r4, #0x1c]
	add r1, r4, #0x300
	mov r2, #0x3c
	strh r2, [r1, #0xf0]
	mov r1, #0xc000
	mov r0, r4
	strh r1, [r4, #0x34]
	bl Boss7Johnny__CenterOnHip
	mov r0, r4
	bl Boss7Johnny__PlayAttackVoiceClip
	ldr r0, =Boss7Johnny__State_DiveAim
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_DiveAim(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->targetPos = gPlayer->objWork.position;
    Boss7Johnny__TurnTo(work, &work->targetPos, work->stateTimer);

    if (work->stateTimer != 0)
        work->stateTimer--;

    if (Boss7Johnny__CheckAnimFinished(work))
    {
        Boss7Johnny__TurnTo(work, &work->targetPos, 0);
        work->stateTimer = 0;
        work->state      = Boss7Johnny__State_StartDive;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =gPlayer
	mov r4, r0
	ldr r0, [r1, #0]
	add r3, r4, #0x3d8
	add r0, r0, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r0, r4, #0x300
	ldrh r2, [r0, #0xf0]
	mov r0, r4
	mov r1, r3
	bl Boss7Johnny__TurnTo
	add r0, r4, #0x300
	ldrh r1, [r0, #0xf0]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xf0]
	mov r0, r4
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	add r1, r4, #0x3d8
	mov r2, #0
	bl Boss7Johnny__TurnTo
	add r0, r4, #0x300
	mov r2, #0
	ldr r1, =Boss7Johnny__State_StartDive
	strh r2, [r0, #0xf0]
	str r1, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_StartDive(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.groundVel = BOSS7JOHNNY_DIVE_SPEED;
    work->gameWork.objWork.flag &= ~STAGE_TASK_FLAG_ON_PLANE_B;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS;
    work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    Boss7Johnny__SetBoxesAttack(work);
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_DIVE, TRUE);
    PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7JOHNNY_SFX_DIVE);
    work->state = Boss7Johnny__State_Dive;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	mov r1, #0xa000
	str r1, [r4, #0xc8]
	ldr r1, [r4, #0x18]
	bic r1, r1, #1
	str r1, [r4, #0x18]
	ldr r1, [r4, #0x1c]
	orr r1, r1, #0x1000
	bic r1, r1, #0x80
	str r1, [r4, #0x1c]
	bl Boss7Johnny__SetBoxesAttack
	mov r0, r4
	mov r1, #9
	mov r2, #1
	bl Boss7Johnny__SetAction
	mov r2, #0
	mov r0, #0xe8
	str r2, [sp]
	sub r1, r0, #0xe9
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, =Boss7Johnny__State_Dive
	str r0, [r4, #0x3cc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Flies until it has passed the point, or hits something.
NONMATCH_FUNC void Boss7Johnny__State_Dive(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__Func_215F218(work);

    if (Boss7Johnny__GetAngleTo(work, &work->targetPos, NULL) < BOSS7JOHNNY_HEADING_MISSED
        && (work->gameWork.objWork.moveFlag & (STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR | STAGE_TASK_MOVE_FLAG_TOUCHING_CEILING | STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL
                                               | STAGE_TASK_MOVE_FLAG_TOUCHING_RWALL))
               == 0)
        return;

    work->pitch                       = 0;
    work->gameWork.objWork.groundVel  = 0;
    work->gameWork.objWork.velocity.z = 0;
    work->gameWork.objWork.velocity.y = 0;
    work->gameWork.objWork.velocity.x = 0;

    if ((work->input.btnDown & PAD_BUTTON_A) != 0)
    {
        work->state = Boss7Johnny__State_StartHover;
        return;
    }

    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;
    work->gameWork.objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_ANGLE_UPDATES);
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    work->gameWork.objWork.velocity.y = -BOSS7JOHNNY_HURT_SPEED;
    Boss7Johnny__SetBoxesNormal(work);
    work->state = Boss7Johnny__State_DiveFall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__Func_215F218
	mov r0, r4
	add r1, r4, #0x3d8
	mov r2, #0
	bl Boss7Johnny__GetAngleTo
	ldr r1, =0x00005555
	cmp r0, r1
	bhs _02165B20
	ldr r0, [r4, #0x1c]
	tst r0, #0xf
	ldmeqia sp!, {r4, pc}
_02165B20:
	mov r3, #0
	str r3, [r4, #0x57c]
	str r3, [r4, #0xc8]
	str r3, [r4, #0xa0]
	str r3, [r4, #0x9c]
	str r3, [r4, #0x98]
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #1
	ldrne r0, =Boss7Johnny__State_StartHover
	strne r0, [r4, #0x3cc]
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0x18]
	ldr r1, =0xDFFFEFFF
	orr r0, r0, #1
	str r0, [r4, #0x18]
	ldr r2, [r4, #0x1c]
	mov r0, r4
	and r1, r2, r1
	orr r1, r1, #0x90
	str r1, [r4, #0x1c]
	sub r1, r3, #0x3000
	str r1, [r4, #0x9c]
	bl Boss7Johnny__SetBoxesNormal
	ldr r0, =Boss7Johnny__State_DiveFall
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_DiveFall(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
        work->state = Boss7Johnny__State_DiveLand;
#else
    // clang-format off
	ldr r1, [r0, #0x1c]
	tst r1, #1
	ldrne r1, =Boss7Johnny__State_DiveLand
	strne r1, [r0, #0x3cc]
	bx lr
// clang-format on
#endif
}

// The button is still held: he stops in the air and dives again.
NONMATCH_FUNC void Boss7Johnny__State_StartHover(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.groundVel  = 0;
    work->gameWork.objWork.velocity.z = 0;
    work->gameWork.objWork.velocity.y = 0;
    work->gameWork.objWork.velocity.x = 0;
    Boss7Johnny__SetBoxesNormal(work);
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_HOVER, TRUE);
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES | STAGE_TASK_MOVE_FLAG_DISABLE_ANGLE_UPDATES;
    work->gameWork.objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES);
    work->stateTimer             = BOSS7JOHNNY_HOVER_FRAMES;
    work->gameWork.objWork.dir.z = BOSS7JOHNNY_HEADING_UP;
    work->pitch                  = 0;
    work->turnAngle              = 0;
    work->state                  = Boss7Johnny__State_Hover;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0
	mov r4, r0
	str r1, [r4, #0xc8]
	str r1, [r4, #0xa0]
	str r1, [r4, #0x9c]
	str r1, [r4, #0x98]
	bl Boss7Johnny__SetBoxesNormal
	mov r0, r4
	mov r1, #0xa
	mov r2, #1
	bl Boss7Johnny__SetAction
	ldr r1, [r4, #0x1c]
	ldr r0, =0xFFFF7FFE
	orr r1, r1, #0x50
	orr r1, r1, #0x20000000
	and r0, r1, r0
	str r0, [r4, #0x1c]
	add r0, r4, #0x300
	mov r1, #0x1e
	strh r1, [r0, #0xf0]
	mov r0, #0xc000
	strh r0, [r4, #0x34]
	mov r2, #0
	str r2, [r4, #0x57c]
	add r0, r4, #0x500
	ldr r1, =Boss7Johnny__State_Hover
	strh r2, [r0, #0x80]
	str r1, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_Hover(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->pitch += BOSS7JOHNNY_HOVER_SPIN;

    if (work->stateTimer != 0)
    {
        work->stateTimer--;
        return;
    }

    work->stateTimer = 0;
    work->state      = Boss7Johnny__State_HoverAim;
#else
    // clang-format off
	ldr r1, [r0, #0x57c]
	add r2, r0, #0x300
	add r1, r1, #0x238
	add r1, r1, #0xc00
	str r1, [r0, #0x57c]
	ldrh r1, [r2, #0xf0]
	cmp r1, #0
	subne r0, r1, #1
	strneh r0, [r2, #0xf0]
	bxne lr
	mov r3, #0
	ldr r1, =Boss7Johnny__State_HoverAim
	strh r3, [r2, #0xf0]
	str r1, [r0, #0x3cc]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_HoverAim(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->targetPos = gPlayer->objWork.position;
    Boss7Johnny__TurnTo(work, &work->targetPos, work->stateTimer);

    if (work->stateTimer != 0)
        work->stateTimer--;

    if (Boss7Johnny__CheckAnimFinished(work))
    {
        Boss7Johnny__TurnTo(work, &work->targetPos, 0);
        work->stateTimer = 0;
        work->state      = Boss7Johnny__State_StartDive;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =gPlayer
	mov r4, r0
	ldr r0, [r1, #0]
	add r3, r4, #0x3d8
	add r0, r0, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r0, r4, #0x300
	ldrh r2, [r0, #0xf0]
	mov r0, r4
	mov r1, r3
	bl Boss7Johnny__TurnTo
	add r0, r4, #0x300
	ldrh r1, [r0, #0xf0]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xf0]
	mov r0, r4
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	add r1, r4, #0x3d8
	mov r2, #0
	bl Boss7Johnny__TurnTo
	add r0, r4, #0x300
	mov r2, #0
	ldr r1, =Boss7Johnny__State_StartDive
	strh r2, [r0, #0xf0]
	str r1, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_DiveLand(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    work->turnAngle                   = 0;
    work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_ANGLE_UPDATES;
    work->bossFlags |= BOSS7_FLAG_ATTACKING;
    Boss7Johnny__ResetCenter(work);
    Boss7Johnny__SetBoxesNormal(work);
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_DIVE_LAND, FALSE);
    work->state = Boss7Johnny__State_DiveLanding;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r2, #0
	str r2, [r4, #0x98]
	add r1, r4, #0x500
	strh r2, [r1, #0x80]
	ldr r1, [r4, #0x1c]
	bic r1, r1, #0x20000000
	str r1, [r4, #0x1c]
	ldr r1, [r4, #0x3d4]
	orr r1, r1, #8
	str r1, [r4, #0x3d4]
	bl Boss7Johnny__ResetCenter
	mov r0, r4
	bl Boss7Johnny__SetBoxesNormal
	mov r0, r4
	mov r1, #0xb
	mov r2, #0
	bl Boss7Johnny__SetAction
	ldr r0, =Boss7Johnny__State_DiveLanding
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_DiveLanding(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (Boss7Johnny__CheckAnimFinished(work))
        work->state = Boss7Johnny__State_StartDiveSit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Johnny__State_StartDiveSit
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_StartDiveSit(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_DIVE_SIT, TRUE);
    work->state = Boss7Johnny__State_DiveSit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0xc
	mov r2, #1
	mov r4, r0
	bl Boss7Johnny__SetAction
	ldr r0, =Boss7Johnny__State_DiveSit
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_DiveSit(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if ((work->input.btnDown & PAD_KEY_DOWN) == 0)
        work->state = Boss7Johnny__State_StartDiveStand;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r1, [r1, #0x74]
	tst r1, #0x80
	ldreq r1, =Boss7Johnny__State_StartDiveStand
	streq r1, [r0, #0x3cc]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_StartDiveStand(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_DIVE_STAND, FALSE);
    work->state = Boss7Johnny__State_DiveStand;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0xd
	mov r2, #0
	mov r4, r0
	bl Boss7Johnny__SetAction
	ldr r0, =Boss7Johnny__State_DiveStand
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_DiveStand(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (Boss7Johnny__CheckAnimFinished(work))
    {
        work->bossFlags &= ~BOSS7_FLAG_ATTACKING;
        Boss7Johnny__Action_21650F4(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, [r4, #0x3d4]
	mov r0, r4
	bic r1, r1, #8
	str r1, [r4, #0x3d4]
	bl Boss7Johnny__Action_21650F4
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Thrown by Whisker: starts at his own hip and heads for the player.
NONMATCH_FUNC void Boss7Johnny__Action_Thrown(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    VecFx32 hip = work->mtxHip.translation;

    hip.y                           = -hip.y;
    work->gameWork.objWork.position = hip;
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_THROWN, TRUE);
    work->targetPos                  = gPlayer->objWork.position;
    work->gameWork.objWork.groundVel = BOSS7JOHNNY_THROWN_SPEED;
    Boss7Johnny__TurnTo(work, &work->targetPos, 0);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	mov r4, r0
	add r0, r4, #0x1b8
	add r0, r0, #0x800
	add ip, sp, #0
	ldmia r0, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	ldr r0, [sp, #4]
	add r3, r4, #0x44
	rsb r0, r0, #0
	str r0, [sp, #4]
	ldmia ip, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r4
	mov r1, #0x18
	mov r2, #1
	bl Boss7Johnny__SetAction
	ldr r0, =gPlayer
	add ip, r4, #0x3d8
	ldr r0, [r0, #0]
	mov r3, #0xf000
	add r0, r0, #0x44
	ldmia r0, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	mov r0, r4
	mov r1, ip
	mov r2, #0
	str r3, [r4, #0xc8]
	bl Boss7Johnny__TurnTo
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Jumps to Whisker, for him to throw.
NONMATCH_FUNC void Boss7Johnny__Action_TeamAttack(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.objWork.groundVel  = 0;
    work->targetPos                   = work->stage->whisker->mtxHip.translation;
    work->targetPos.y                 = -work->targetPos.y;
    Boss7Johnny__SetBoxesGuard(work);
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_TEAM_AIM, FALSE);
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES | STAGE_TASK_MOVE_FLAG_DISABLE_ANGLE_UPDATES;
    work->gameWork.objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES);
    work->stateTimer             = BOSS7JOHNNY_AIM_FRAMES;
    work->gameWork.objWork.dir.z = BOSS7JOHNNY_HEADING_UP;
    Boss7Johnny__CenterOnHip(work);
    work->state = Boss7Johnny__State_TeamAim;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r0, #0
	str r0, [r4, #0x98]
	str r0, [r4, #0xc8]
	ldr r0, [r4, #0x370]
	add r3, r4, #0x3d8
	ldr r0, [r0, #0x370]
	add r0, r0, #0x9b0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r4, #0x3dc]
	mov r0, r4
	rsb r1, r1, #0
	str r1, [r4, #0x3dc]
	bl Boss7Johnny__SetBoxesGuard
	mov r0, r4
	mov r1, #0x14
	mov r2, #0
	bl Boss7Johnny__SetAction
	ldr r1, [r4, #0x1c]
	ldr r0, =0xFFFF7FFE
	orr r1, r1, #0x50
	orr r1, r1, #0x20000000
	and r0, r1, r0
	str r0, [r4, #0x1c]
	add r1, r4, #0x300
	mov r2, #0x3c
	strh r2, [r1, #0xf0]
	mov r1, #0xc000
	mov r0, r4
	strh r1, [r4, #0x34]
	bl Boss7Johnny__CenterOnHip
	ldr r0, =Boss7Johnny__State_TeamAim
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_TeamAim(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__TurnTo(work, &work->targetPos, work->stateTimer);

    if (work->stateTimer != 0)
        work->stateTimer--;

    if (Boss7Johnny__CheckAnimFinished(work))
    {
        Boss7Johnny__TurnTo(work, &work->targetPos, 0);
        work->stateTimer = 0;
        work->state      = Boss7Johnny__State_StartTeamFly;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	ldrh r2, [r1, #0xf0]
	add r1, r4, #0x3d8
	bl Boss7Johnny__TurnTo
	add r0, r4, #0x300
	ldrh r1, [r0, #0xf0]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xf0]
	mov r0, r4
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	add r1, r4, #0x3d8
	mov r2, #0
	bl Boss7Johnny__TurnTo
	add r0, r4, #0x300
	mov r2, #0
	ldr r1, =Boss7Johnny__State_StartTeamFly
	strh r2, [r0, #0xf0]
	str r1, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_StartTeamFly(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.groundVel = BOSS7JOHNNY_DIVE_SPEED;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS;
    work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    Boss7Johnny__SetBoxesGuard(work);
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_TEAM_FLY, TRUE);
    PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7JOHNNY_SFX_DIVE);
    work->state = Boss7Johnny__State_TeamFly;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	mov r1, #0xa000
	str r1, [r4, #0xc8]
	ldr r1, [r4, #0x1c]
	orr r1, r1, #0x1000
	bic r1, r1, #0x80
	str r1, [r4, #0x1c]
	bl Boss7Johnny__SetBoxesGuard
	mov r0, r4
	mov r1, #0x15
	mov r2, #1
	bl Boss7Johnny__SetAction
	mov r2, #0
	mov r0, #0xe8
	str r2, [sp]
	sub r1, r0, #0xe9
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, =Boss7Johnny__State_TeamFly
	str r0, [r4, #0x3cc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Flies to Whisker; if he misses him, he lands after a moment.
NONMATCH_FUNC void Boss7Johnny__State_TeamFly(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__Func_215F218(work);

    if (Boss7Johnny__GetAngleTo(work, &work->targetPos, NULL) < BOSS7JOHNNY_HEADING_MISSED)
        return;

    work->pitch                       = 0;
    work->turnAngle                   = 0;
    work->gameWork.objWork.groundVel  = 0;
    work->gameWork.objWork.velocity.z = 0;
    work->gameWork.objWork.velocity.y = 0;
    work->gameWork.objWork.velocity.x = 0;
    Boss7Johnny__ResetCenter(work);
    work->landTimer = BOSS7JOHNNY_LAND_FRAMES;
    work->state     = Boss7Johnny__State_TeamMissed;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__Func_215F218
	mov r0, r4
	add r1, r4, #0x3d8
	mov r2, #0
	bl Boss7Johnny__GetAngleTo
	ldr r1, =0x00005555
	cmp r0, r1
	ldmloia sp!, {r4, pc}
	mov r1, #0
	str r1, [r4, #0x57c]
	add r0, r4, #0x500
	strh r1, [r0, #0x80]
	str r1, [r4, #0xc8]
	str r1, [r4, #0xa0]
	str r1, [r4, #0x9c]
	mov r0, r4
	str r1, [r4, #0x98]
	bl Boss7Johnny__ResetCenter
	add r0, r4, #0x500
	mov r2, #0x1e
	ldr r1, =Boss7Johnny__State_TeamMissed
	strh r2, [r0, #0x84]
	str r1, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_TeamMissed(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    BOOL timedOut = FALSE;

    if (work->landTimer != 0)
        work->landTimer--;
    else
        timedOut = TRUE;

    if (Boss7Stage__Func_215E228(work->stage) && !timedOut)
        return;

    work->gameWork.objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR | STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_ANGLE_UPDATES);
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    work->gameWork.objWork.velocity.y = -BOSS7JOHNNY_HURT_SPEED;
    work->state                       = Boss7Johnny__State_ThrowFall;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	add r0, r4, #0x500
	ldrh r1, [r0, #0x84]
	mov r5, #0
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x84]
	ldr r0, [r4, #0x370]
	moveq r5, #1
	bl Boss7Stage__Func_215E228
	cmp r0, #0
	beq _021660A8
	cmp r5, #0
	ldmeqia sp!, {r3, r4, r5, pc}
_021660A8:
	ldr r2, [r4, #0x1c]
	ldr r0, =0xDFFFEFFE
	mov r1, #0x3000
	and r0, r2, r0
	orr r0, r0, #0x90
	str r0, [r4, #0x1c]
	rsb r1, r1, #0
	ldr r0, =Boss7Johnny__State_ThrowFall
	str r1, [r4, #0x9c]
	str r0, [r4, #0x3cc]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Whisker caught him.
NONMATCH_FUNC void Boss7Johnny__Action_21660DC(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Whisker *whisker = work->stage->whisker;

    work->gameWork.objWork.velocity.z = 0;
    work->gameWork.objWork.velocity.y = 0;
    work->gameWork.objWork.velocity.x = 0;
    work->gameWork.objWork.groundVel  = 0;
    work->gameWork.objWork.move.z     = 0;
    work->gameWork.objWork.move.y     = 0;
    work->gameWork.objWork.move.x     = 0;
    work->turnAngle                   = 0;
    work->pitch                       = 0;

    if ((whisker->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
        work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
    else
        work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;

    Boss7Johnny__SetBoxesGuard(work);
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_TEAM_CAUGHT, FALSE);
    Boss7Johnny__ResetCenter(work);
    work->state = Boss7Johnny__State_TeamCaught;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x370]
	mov r1, #0
	ldr r2, [r0, #0x370]
	add r0, r4, #0x500
	str r1, [r4, #0xa0]
	str r1, [r4, #0x9c]
	str r1, [r4, #0x98]
	str r1, [r4, #0xc8]
	str r1, [r4, #0xc4]
	str r1, [r4, #0xc0]
	str r1, [r4, #0xbc]
	strh r1, [r0, #0x80]
	str r1, [r4, #0x57c]
	ldr r0, [r2, #0x20]
	tst r0, #1
	ldr r0, [r4, #0x20]
	orrne r0, r0, #1
	biceq r0, r0, #1
	str r0, [r4, #0x20]
	mov r0, r4
	bl Boss7Johnny__SetBoxesGuard
	mov r0, r4
	mov r1, #0x16
	mov r2, #0
	bl Boss7Johnny__SetAction
	mov r0, r4
	bl Boss7Johnny__ResetCenter
	ldr r0, =Boss7Johnny__State_TeamCaught
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_TeamCaught(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (Boss7Johnny__CheckAnimFinished(work))
        work->state = Boss7Johnny__State_StartTeamHeld;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Johnny__State_StartTeamHeld
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_StartTeamHeld(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_TEAM_HELD, FALSE);
    work->state = Boss7Johnny__State_TeamHeld;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0x17
	mov r2, #0
	mov r4, r0
	bl Boss7Johnny__SetAction
	ldr r0, =Boss7Johnny__State_TeamHeld
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_TeamHeld(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (Boss7Johnny__CheckAnimFinished(work))
        work->state = Boss7Johnny__State_Throw;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Johnny__State_Throw
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_Throw(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.flag &= ~STAGE_TASK_FLAG_ON_PLANE_B;
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES | STAGE_TASK_MOVE_FLAG_DISABLE_SPEED_LOSS_ON_IMPACT
                                       | STAGE_TASK_MOVE_FLAG_DISABLE_ANGLE_UPDATES;
    work->gameWork.objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS
                                         | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES);
    Boss7Johnny__Action_Thrown(work);
    Boss7Johnny__SetBoxesAttack(work);
    work->bossFlags |= BOSS7_FLAG_SHOW_EFFECT;
    PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7JOHNNY_SFX_DIVE);
    work->state = Boss7Johnny__State_Thrown;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r2, [r4, #0x18]
	ldr r1, =0x20004050
	bic r2, r2, #1
	str r2, [r4, #0x18]
	ldr r3, [r4, #0x1c]
	ldr r2, =0xFFFF6F7E
	orr r1, r3, r1
	and r1, r1, r2
	str r1, [r4, #0x1c]
	bl Boss7Johnny__Action_Thrown
	mov r0, r4
	bl Boss7Johnny__SetBoxesAttack
	ldr r2, [r4, #0x3d4]
	mov r0, #0xe8
	orr r2, r2, #0x200
	str r2, [r4, #0x3d4]
	mov r2, #0
	str r2, [sp]
	sub r1, r0, #0xe9
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, =Boss7Johnny__State_Thrown
	str r0, [r4, #0x3cc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Flies until it hits a floor or a wall, and bounces off it while the buttons are held.
NONMATCH_FUNC void Boss7Johnny__State_Thrown(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__Func_215F218(work);

    if ((work->gameWork.objWork.moveFlag & (STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR | STAGE_TASK_MOVE_FLAG_TOUCHING_CEILING | STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL
                                            | STAGE_TASK_MOVE_FLAG_TOUCHING_RWALL))
        == 0)
        return;

    work->bossFlags |= BOSS7_FLAG_LANDED;
    PlaySfxEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7JOHNNY_SFX_BOUNCE);

    if ((work->gameWork.objWork.moveFlag & (STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL | STAGE_TASK_MOVE_FLAG_TOUCHING_RWALL)) != 0)
    {
        work->gameWork.objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL | STAGE_TASK_MOVE_FLAG_TOUCHING_RWALL);
        work->gameWork.objWork.dir.z = 0x8000 - work->gameWork.objWork.dir.z;
        Boss7Stage__HandleStageBounds(work->stage, &work->gameWork.objWork);
    }
    else if ((work->gameWork.objWork.moveFlag & (STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR | STAGE_TASK_MOVE_FLAG_TOUCHING_CEILING)) != 0)
    {
        work->gameWork.objWork.dir.z = -work->gameWork.objWork.dir.z;
    }

    work->gameWork.objWork.move.x = 0;
    work->gameWork.objWork.move.y = 0;
    work->gameWork.objWork.move.z = 0;
    Boss7Johnny__UpdatePitch(work);

    if ((work->input.btnDown & PAD_BUTTON_Y) != 0 && (work->input.btnDown & PAD_KEY_UP) != 0)
        return;

    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;
    work->gameWork.objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR | STAGE_TASK_MOVE_FLAG_DISABLE_ANGLE_UPDATES);
    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    work->gameWork.objWork.velocity.y = -BOSS7JOHNNY_HURT_SPEED;
    work->bossFlags &= ~BOSS7_FLAG_SHOW_EFFECT;
    work->state = Boss7Johnny__State_ThrowFall;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	bl Boss7Johnny__Func_215F218
	ldr r0, [r4, #0x1c]
	tst r0, #0xf
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	ldr r1, [r4, #0x3d4]
	mov r0, #0xec
	orr r1, r1, #0x100
	str r1, [r4, #0x3d4]
	mov r1, #0
	str r1, [sp]
	sub r1, r0, #0xed
	str r0, [sp, #4]
	ldr r0, [r4, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, [r4, #0x1c]
	tst r0, #0xc
	beq _021662CC
	bic r0, r0, #0xc
	str r0, [r4, #0x1c]
	ldrh r0, [r4, #0x34]
	mov r1, r4
	rsb r0, r0, #0x8000
	strh r0, [r4, #0x34]
	ldr r0, [r4, #0x370]
	bl Boss7Stage__HandleStageBounds
	b _021662DC
_021662CC:
	tst r0, #3
	ldrneh r0, [r4, #0x34]
	rsbne r0, r0, #0
	strneh r0, [r4, #0x34]
_021662DC:
	mov r1, #0
	str r1, [r4, #0xbc]
	str r1, [r4, #0xc0]
	mov r0, r4
	str r1, [r4, #0xc4]
	bl Boss7Johnny__UpdatePitch
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #0x800
	beq _02166310
	tst r0, #0x40
	addne sp, sp, #8
	ldmneia sp!, {r4, pc}
_02166310:
	ldr r1, [r4, #0x18]
	mov r0, #0x3000
	orr r1, r1, #1
	str r1, [r4, #0x18]
	ldr r1, [r4, #0x1c]
	rsb r0, r0, #0
	bic r1, r1, #0x20000001
	orr r1, r1, #0x90
	str r1, [r4, #0x1c]
	str r0, [r4, #0x9c]
	ldr r1, [r4, #0x3d4]
	ldr r0, =Boss7Johnny__State_ThrowFall
	bic r1, r1, #0x200
	str r1, [r4, #0x3d4]
	str r0, [r4, #0x3cc]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_ThrowFall(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__Func_215F218(work);

    if ((work->gameWork.objWork.moveFlag & (STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR | STAGE_TASK_MOVE_FLAG_TOUCHING_CEILING | STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL
                                            | STAGE_TASK_MOVE_FLAG_TOUCHING_RWALL))
        != 0)
        work->state = Boss7Johnny__State_ThrowLand;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__Func_215F218
	ldr r0, [r4, #0x1c]
	tst r0, #0xf
	ldrne r0, =Boss7Johnny__State_ThrowLand
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_ThrowLand(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->gameWork.objWork.groundVel = 0;
    work->turnAngle                  = 0;
    work->pitch                      = 0;
    work->gameWork.objWork.dir.z     = BOSS7JOHNNY_HEADING_UP;
    work->bossFlags |= BOSS7_FLAG_ATTACKING;
    work->gameWork.objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_ANGLE_UPDATES | STAGE_TASK_MOVE_FLAG_DISABLE_SPEED_LOSS_ON_IMPACT);
    Boss7Johnny__SetBoxesNormal(work);
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_TEAM_LAND, FALSE);
    work->state = Boss7Johnny__State_ThrowLanding;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r2, #0
	str r2, [r4, #0xc8]
	add r1, r4, #0x500
	strh r2, [r1, #0x80]
	str r2, [r4, #0x57c]
	mov r1, #0xc000
	strh r1, [r4, #0x34]
	ldr r2, [r4, #0x3d4]
	ldr r1, =0xDFFFBFFF
	orr r2, r2, #8
	str r2, [r4, #0x3d4]
	ldr r2, [r4, #0x1c]
	and r1, r2, r1
	str r1, [r4, #0x1c]
	bl Boss7Johnny__SetBoxesNormal
	mov r0, r4
	mov r1, #0x19
	mov r2, #0
	bl Boss7Johnny__SetAction
	ldr r0, =Boss7Johnny__State_ThrowLanding
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_ThrowLanding(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (Boss7Johnny__CheckAnimFinished(work))
        work->state = Boss7Johnny__State_StartThrowSit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Johnny__State_StartThrowSit
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_StartThrowSit(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_TEAM_SIT, TRUE);
    work->state = Boss7Johnny__State_ThrowSit;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0x1a
	mov r2, #1
	mov r4, r0
	bl Boss7Johnny__SetAction
	ldr r0, =Boss7Johnny__State_ThrowSit
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_ThrowSit(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if ((work->input.btnDown & PAD_KEY_DOWN) == 0)
        work->state = Boss7Johnny__State_StartThrowStand;
#else
    // clang-format off
	add r1, r0, #0x300
	ldrh r1, [r1, #0x74]
	tst r1, #0x80
	ldreq r1, =Boss7Johnny__State_StartThrowStand
	streq r1, [r0, #0x3cc]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_StartThrowStand(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_TEAM_STAND, FALSE);
    work->state = Boss7Johnny__State_ThrowStand;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0x1b
	mov r2, #0
	mov r4, r0
	bl Boss7Johnny__SetAction
	ldr r0, =Boss7Johnny__State_ThrowStand
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_ThrowStand(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (Boss7Johnny__CheckAnimFinished(work))
    {
        work->bossFlags &= ~BOSS7_FLAG_ATTACKING;
        Boss7Johnny__Action_21650F4(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, [r4, #0x3d4]
	mov r0, r4
	bic r1, r1, #8
	str r1, [r4, #0x3d4]
	bl Boss7Johnny__Action_21650F4
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Knocked back by a hit.
NONMATCH_FUNC void Boss7Johnny__Action_Hurt(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    work->turnAngle = 0;
    work->pitch     = 0;
    Boss7Johnny__SetBoxesNormal(work);

    if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
    {
        work->gameWork.objWork.velocity.x = -BOSS7JOHNNY_HURT_SPEED;
        work->gameWork.objWork.velocity.y = -BOSS7JOHNNY_HURT_SPEED;
    }
    else
    {
        work->gameWork.objWork.velocity.x = BOSS7JOHNNY_HURT_SPEED;
        work->gameWork.objWork.velocity.y = -BOSS7JOHNNY_HURT_SPEED;
    }
    work->gameWork.objWork.dir.z = 0;

    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->gameWork.objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES | STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_SPEED_LOSS_ON_IMPACT
                                         | STAGE_TASK_MOVE_FLAG_DISABLE_ANGLE_UPDATES);
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;
    work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS;
    work->bossFlags &= ~BOSS7_FLAG_ATTACKING;
    work->gameWork.blinkTimer = BOSS7JOHNNY_HIT_FLASH_FRAMES;
    work->bossFlags |= BOSS7_FLAG_AI_STOPPED | BOSS7_FLAG_AI_RESTART;
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_HURT_START, FALSE);
    work->state = Boss7Johnny__State_HurtStart;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x500
	mov r2, #0
	strh r2, [r1, #0x80]
	str r2, [r4, #0x57c]
	bl Boss7Johnny__SetBoxesNormal
	ldr r0, [r4, #0x20]
	mov r2, #0
	tst r0, #1
	mov r0, #0x3000
	rsbne r0, r0, #0
	strne r0, [r4, #0x98]
	streq r0, [r4, #0x98]
	subeq r0, r0, #0x6000
	str r0, [r4, #0x9c]
	strh r2, [r4, #0x34]
	ldr r1, [r4, #0x1c]
	ldr r0, =0xDFFFAFBF
	orr r1, r1, #0x90
	orr r1, r1, #0x8000
	and r0, r1, r0
	str r0, [r4, #0x1c]
	ldr r0, [r4, #0x18]
	add r1, r4, #0x300
	orr r0, r0, #1
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x1c]
	mov r3, #0x78
	bic r0, r0, #0x1000
	str r0, [r4, #0x1c]
	ldr ip, [r4, #0x3d4]
	mov r0, r4
	bic ip, ip, #8
	str ip, [r4, #0x3d4]
	strh r3, [r1, #0x50]
	ldr r3, [r4, #0x3d4]
	mov r1, #0x11
	orr r3, r3, #0x30
	str r3, [r4, #0x3d4]
	bl Boss7Johnny__SetAction
	ldr r0, =Boss7Johnny__State_HurtStart
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_HurtStart(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (Boss7Johnny__CheckAnimFinished(work))
        work->state = Boss7Johnny__State_StartHurtRise;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	ldrne r0, =Boss7Johnny__State_StartHurtRise
	strne r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_StartHurtRise(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_HURT_RISE, TRUE);
    work->state = Boss7Johnny__State_HurtRise;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0x12
	mov r2, #1
	mov r4, r0
	bl Boss7Johnny__SetAction
	ldr r0, =Boss7Johnny__State_HurtRise
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_HurtRise(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if ((work->gameWork.objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) == 0)
        return;

    work->gameWork.objWork.velocity.x = 0;
    work->state                       = Boss7Johnny__State_HurtLand;
#else
    // clang-format off
	ldr r1, [r0, #0x1c]
	tst r1, #1
	bxeq lr
	mov r2, #0
	ldr r1, =Boss7Johnny__State_HurtLand
	str r2, [r0, #0x98]
	str r1, [r0, #0x3cc]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_HurtLand(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Johnny__SetAction(work, BOSS7JOHNNY_ACTION_HURT_LAND, FALSE);
    work->state = Boss7Johnny__State_HurtRecover;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r1, #0x13
	mov r2, #0
	mov r4, r0
	bl Boss7Johnny__SetAction
	ldr r0, =Boss7Johnny__State_HurtRecover
	str r0, [r4, #0x3cc]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void Boss7Johnny__State_HurtRecover(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    if (Boss7Johnny__CheckAnimFinished(work))
    {
        work->bossFlags &= ~BOSS7_FLAG_AI_STOPPED;
        Boss7Johnny__Action_21650F4(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl Boss7Johnny__CheckAnimFinished
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, [r4, #0x3d4]
	mov r0, r4
	bic r1, r1, #0x10
	str r1, [r4, #0x3d4]
	bl Boss7Johnny__Action_21650F4
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Defeated: stops everything, and fades the background while the player waits.
NONMATCH_FUNC void Boss7Johnny__Action_Die(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    MI_CpuFill8(&work->deathFade, 0, sizeof(work->deathFade));
    work->headColliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->headColliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->headColliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->hipColliders[2].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

    work->stage->fadeScreen = work->gameWork.objWork.position.y <= BOSS7JOHNNY_LOW_GROUND_Y;
    Boss7Stage__Func_215FCEC(work->stage);
    MIi_CpuCopyFast((void *)VRAMSystem__VRAM_PALETTE_BG[0], work->deathFade.palette[0], sizeof(work->deathFade.palette[0]));
    Boss7Stage__Func_215DFD8(work);
    work->deathFade.timer = 0;
    work->state           = Boss7Johnny__State_DieFadeOut;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	add r5, r4, #0x188
	ldr r2, =0x0000040A
	add r0, r5, #0x400
	mov r1, #0
	bl MI_CpuFill8
	ldr r0, [r4, #0x414]
	bic r0, r0, #4
	str r0, [r4, #0x414]
	ldr r0, [r4, #0x454]
	bic r0, r0, #4
	str r0, [r4, #0x454]
	ldr r0, [r4, #0x494]
	bic r0, r0, #4
	str r0, [r4, #0x494]
	ldr r0, [r4, #0x4d4]
	bic r0, r0, #4
	str r0, [r4, #0x4d4]
	ldr r0, [r4, #0x514]
	bic r0, r0, #4
	str r0, [r4, #0x514]
	ldr r0, [r4, #0x554]
	bic r0, r0, #4
	str r0, [r4, #0x554]
	ldr r0, [r4, #0x48]
	cmp r0, #0x1c0000
	movle r1, #1
	ldr r0, [r4, #0x370]
	movgt r1, #0
	str r1, [r0, #0x3fc]
	ldr r0, [r4, #0x370]
	bl Boss7Stage__Func_215FCEC
	ldr r0, =VRAMSystem__VRAM_PALETTE_BG
	add r1, r5, #0x400
	ldr r0, [r0, #0]
	mov r2, #0x200
	bl MIi_CpuCopyFast
	mov r0, r4
	bl Boss7Stage__Func_215DFD8
	add r0, r5, #0x800
	mov r2, #0
	ldr r1, =Boss7Johnny__State_DieFadeOut
	strh r2, [r0, #8]
	str r1, [r4, #0x3cc]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Darkens the screen it is on.
//? Not judged by the check: it takes fadeScreen at random, so the original reads outside memory in every case.
//? Compared by hand with the original.
NONMATCH_FUNC void Boss7Johnny__State_DieFadeOut(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    Boss7Stage *stage = work->stage;
    RenderCoreGFXControl *gfx;
    BOOL darkened, blended;

    gfx      = &GetSwapBuffer3DWork()->gfxControl[stage->fadeScreen];
    darkened = FALSE;
    blended  = FALSE;

    if (stage->lights.brightness != BOSS7JOHNNY_FADE_DARKEST)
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

    if (gfx->blendManager.coefficient.value < BOSS7JOHNNY_BLEND_MAX)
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

    if (work->deathFade.timer++ > BOSS7JOHNNY_DIE_WAIT_FRAMES && darkened && blended)
        work->state = Boss7Johnny__State_DieExplode;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r8, r0
	ldr r5, [r8, #0x370]
	add r4, r8, #0x188
	bl GetSwapBuffer3DWork
	mov r6, #0
	add r2, r5, #0x300
	ldr r3, [r5, #0x3fc]
	mov r1, #0x5c
	mla r0, r3, r1, r0
	ldrsh r3, [r2, #0xd8]
	sub r1, r6, #0x10
	mov r7, r6
	cmp r3, r1
	beq _02166734
	add r1, r4, #0x800
	ldrh r3, [r1, #2]
	add r3, r3, #1
	strh r3, [r1, #2]
	ldrh r3, [r1, #2]
	cmp r3, #1
	bls _02166738
	strh r6, [r1, #2]
	ldrsh r1, [r2, #0xd8]
	sub r1, r1, #1
	strh r1, [r2, #0xd8]
	b _02166738
_02166734:
	mov r6, #1
_02166738:
	ldrh r1, [r0, #0x24]
	cmp r1, #0x10
	bhs _02166778
	add r1, r4, #0x800
	ldrh r2, [r1, #0]
	add r2, r2, #1
	strh r2, [r1]
	ldrh r2, [r1, #0]
	cmp r2, #2
	bls _0216677C
	mov r2, #0
	strh r2, [r1]
	ldrh r1, [r0, #0x24]
	add r1, r1, #1
	strh r1, [r0, #0x24]
	b _0216677C
_02166778:
	mov r7, #1
_0216677C:
	add r1, r8, #0x188
	mov r0, r5
	add r1, r1, #0x400
	bl Boss7Stage__Func_216002C
	add r0, r4, #0x800
	ldrh r2, [r0, #8]
	add r1, r2, #1
	strh r1, [r0, #8]
	cmp r2, #0x78
	ldmlsia sp!, {r4, r5, r6, r7, r8, pc}
	cmp r6, #0
	cmpne r7, #0
	ldrne r0, =Boss7Johnny__State_DieExplode
	strne r0, [r8, #0x3cc]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Blows up and is thrown off the stage.
NONMATCH_FUNC void Boss7Johnny__State_DieExplode(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    VecFx32 hip = work->mtxHip.translation;

    Boss7Whisker__CreateRivalExplode2(&hip);
    PlaySfxEx(NULL, -1, -1, -1, 0, BOSS7JOHNNY_SFX_HIT);

    // away from the player
    if (gPlayer->objWork.position.x < work->gameWork.objWork.position.x)
    {
        work->gameWork.objWork.velocity.x = BOSS7JOHNNY_DIE_SPEED;
        work->gameWork.objWork.velocity.y = -BOSS7JOHNNY_DIE_SPEED;
    }
    else
    {
        work->gameWork.objWork.velocity.x = -BOSS7JOHNNY_DIE_SPEED;
        work->gameWork.objWork.velocity.y = -BOSS7JOHNNY_DIE_SPEED;
    }
    work->gameWork.objWork.velocity.z = 0;

    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS
                                       | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    work->gameWork.objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_LIMIT_MAP_BOUNDS);
    Boss7Johnny__Func_215F208(work);
    Boss7Stage__Func_215FEC4(work->stage);

    if (work->stage->whisker == NULL)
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
    work->state           = Boss7Johnny__State_DieFadeIn;
    work->state(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x14
	mov r4, r0
	add r0, r4, #0x1b8
	add r0, r0, #0x800
	add r3, sp, #8
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r3
	add r5, r4, #0x188
	bl Boss7Whisker__CreateRivalExplode2
	mov r3, #0x8c
	sub r1, r3, #0x8d
	mov r0, #0
	stmia sp, {r0, r3}
	mov r2, r1
	mov r3, r1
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
	bl Boss7Johnny__Func_215F208
	ldr r0, [r4, #0x370]
	bl Boss7Stage__Func_215FEC4
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x370]
	cmp r0, #0
	bne _02166888
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	bl BossHelpers__Player__LockControl
	ldr r0, [r4, #0x370]
	bl Boss7Stage__Func_216034C
	b _02166898
_02166888:
	ldr r0, =playerGameStatus
	ldr r1, [r0, #0]
	orr r1, r1, #1
	str r1, [r0]
_02166898:
	ldr r1, =gPlayer
	mov r0, r4
	ldr r1, [r1, #0]
	bl Boss7Stage__Func_215E16C
	ldr r1, =Boss7Johnny__State_DieFadeIn
	add r0, r5, #0x800
	mov r2, #0
	strh r2, [r0, #8]
	mov r0, r4
	str r1, [r4, #0x3cc]
	blx r1
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Gives the screen its light back; with Whisker still up it stays dimmer.
NONMATCH_FUNC void Boss7Johnny__State_DieFadeIn(Boss7Johnny *work)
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

    target = stage->whisker == NULL || Boss7__CheckRivalBattle() ? 0x10 : 0;

    if (buffer->gfxControl[0].brightness < target)
    {
        if (work->deathFade.timer > BOSS7JOHNNY_BRIGHTEN_DELAY)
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
        work->state = Boss7Johnny__State_DieDone;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	mov r9, r0
	ldr r5, [r9, #0x370]
	add r4, r9, #0x188
	bl GetSwapBuffer3DWork
	add r1, r5, #0x300
	ldrsh r2, [r1, #0xd8]
	mov r6, r0
	mov r7, #0
	cmp r2, #0
	addne r0, r2, #1
	strneh r0, [r1, #0xd8]
	mov r8, r7
	ldr r0, [r5, #0x370]
	moveq r7, #1
	cmp r0, #0
	beq _0216692C
	bl Boss7__CheckRivalBattle
	cmp r0, #0
	beq _02166934
_0216692C:
	mov r1, #0x10
	b _02166938
_02166934:
	mov r1, #0
_02166938:
	ldrsh r0, [r6, #0x58]
	cmp r0, r1
	bge _02166990
	add r0, r4, #0x800
	ldrh r1, [r0, #8]
	cmp r1, #0x3c
	bls _02166994
	ldrh r1, [r0, #6]
	add r1, r1, #1
	strh r1, [r0, #6]
	ldrh r1, [r0, #6]
	cmp r1, #3
	bls _02166994
	ldrsh r2, [r6, #0x58]
	mov r1, #0
	add r2, r2, #1
	strh r2, [r6, #0x58]
	ldrsh r2, [r6, #0xb4]
	add r2, r2, #1
	strh r2, [r6, #0xb4]
	strh r1, [r0, #6]
	b _02166994
_02166990:
	mov r8, #1
_02166994:
	add r1, r9, #0x188
	mov r0, r5
	add r1, r1, #0x400
	bl Boss7Stage__Func_216002C
	add r0, r4, #0x800
	ldrh r1, [r0, #8]
	cmp r7, #0
	cmpne r8, #0
	add r1, r1, #1
	strh r1, [r0, #8]
	ldrne r0, =Boss7Johnny__State_DieDone
	strne r0, [r9, #0x3cc]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// The last pirate ends the stage; the first one only goes away and leaves the other.
NONMATCH_FUNC void Boss7Johnny__State_DieDone(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    SwapBuffer3D *buffer;
    SwapBuffer3D *buffer2;

    if (work->stage->whisker == NULL || Boss7__CheckRivalBattle())
    {
        StopStageBGM();
        playerGameStatus.flags |= 4;
        return;
    }

    work->stage->johnny = NULL;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROYED;
    SetActiveBossHealthbar(2);
    UpdateBossHealthHUD(work->stage->whisker->health - 1);
    Boss7Stage__Func_215E0BC(work->stage);

    // nothing left to blend into the background
    buffer  = GetSwapBuffer3DWork();
    buffer2 = GetSwapBuffer3DWork();

    buffer->gfxControl[0].blendManager.blendControl.value  = 0;
    buffer2->gfxControl[1].blendManager.blendControl.value = 0;

    buffer->gfxControl[0].blendManager.blendControl.plane1_BG0  = TRUE;
    buffer2->gfxControl[1].blendManager.blendControl.plane1_BG0 = buffer->gfxControl[0].blendManager.blendControl.plane1_BG0;
    buffer->gfxControl[0].blendManager.blendControl.plane2_BG1  = TRUE;
    buffer2->gfxControl[1].blendManager.blendControl.plane2_BG1 = buffer->gfxControl[0].blendManager.blendControl.plane2_BG1;
    buffer->gfxControl[0].blendManager.blendControl.plane2_BG2  = TRUE;
    buffer2->gfxControl[1].blendManager.blendControl.plane2_BG2 = buffer->gfxControl[0].blendManager.blendControl.plane2_BG2;
    buffer->gfxControl[0].blendManager.blendControl.plane2_BG3  = TRUE;
    buffer2->gfxControl[1].blendManager.blendControl.plane2_BG3 = buffer->gfxControl[0].blendManager.blendControl.plane2_BG3;
    buffer->gfxControl[0].blendManager.blendControl.plane2_OBJ  = TRUE;
    buffer2->gfxControl[1].blendManager.blendControl.plane2_OBJ = buffer->gfxControl[0].blendManager.blendControl.plane2_OBJ;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x370]
	cmp r0, #0
	beq _021669F0
	bl Boss7__CheckRivalBattle
	cmp r0, #0
	beq _02166A08
_021669F0:
	bl StopStageBGM
	ldr r0, =playerGameStatus
	ldr r1, [r0, #0]
	orr r1, r1, #4
	str r1, [r0]
	ldmia sp!, {r4, pc}
_02166A08:
	ldr r0, [r4, #0x370]
	mov r1, #0
	str r1, [r0, #0x374]
	ldr r1, [r4, #0x18]
	mov r0, #2
	orr r1, r1, #4
	str r1, [r4, #0x18]
	bl SetActiveBossHealthbar
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x370]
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
NONMATCH_FUNC void Boss7Johnny__HandleRunMovement(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    u16 buttons = work->input.btnDown;

    if ((buttons & (PAD_KEY_RIGHT | PAD_KEY_LEFT)) != 0)
    {
        if ((buttons & PAD_KEY_RIGHT) != 0)
        {
            if (work->gameWork.actionState != BOSS7JOHNNY_ACTION_TURN)
                work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;

            if (work->gameWork.objWork.velocity.x < 0)
                work->gameWork.objWork.velocity.x = ObjSpdDownSet(work->gameWork.objWork.velocity.x, BOSS7JOHNNY_RUN_DECEL);
            work->gameWork.objWork.velocity.x = ObjSpdUpSet(work->gameWork.objWork.velocity.x, BOSS7JOHNNY_RUN_ACCEL, BOSS7JOHNNY_RUN_SPEED);
        }
        else
        {
            if (work->gameWork.actionState != BOSS7JOHNNY_ACTION_TURN)
                work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;

            if (work->gameWork.objWork.velocity.x > 0)
                work->gameWork.objWork.velocity.x = ObjSpdDownSet(work->gameWork.objWork.velocity.x, BOSS7JOHNNY_RUN_DECEL);
            work->gameWork.objWork.velocity.x = ObjSpdUpSet(work->gameWork.objWork.velocity.x, -BOSS7JOHNNY_RUN_ACCEL, BOSS7JOHNNY_RUN_SPEED);
        }
    }
    else if (((work->gameWork.objWork.dir.z + 0x2000) & 0xFF00) <= 0x4000)
    {
        work->gameWork.objWork.velocity.x = ObjSpdDownSet(work->gameWork.objWork.velocity.x, BOSS7JOHNNY_RUN_DECEL);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x300
	ldrh r1, [r0, #0x74]
	tst r1, #0x30
	beq _02166BF0
	tst r1, #0x10
	ldrh r0, [r0, #0x58]
	beq _02166BAC
	cmp r0, #1
	ldrne r0, [r4, #0x20]
	orrne r0, r0, #1
	strne r0, [r4, #0x20]
	ldr r0, [r4, #0x98]
	cmp r0, #0
	bge _02166B94
	mov r1, #0x100
	bl ObjSpdDownSet
	str r0, [r4, #0x98]
_02166B94:
	ldr r0, [r4, #0x98]
	mov r1, #0x400
	mov r2, #0x3000
	bl ObjSpdUpSet
	str r0, [r4, #0x98]
	ldmia sp!, {r4, pc}
_02166BAC:
	cmp r0, #1
	ldrne r0, [r4, #0x20]
	bicne r0, r0, #1
	strne r0, [r4, #0x20]
	ldr r0, [r4, #0x98]
	cmp r0, #0
	ble _02166BD4
	mov r1, #0x100
	bl ObjSpdDownSet
	str r0, [r4, #0x98]
_02166BD4:
	mov r1, #0x400
	ldr r0, [r4, #0x98]
	rsb r1, r1, #0
	mov r2, #0x3000
	bl ObjSpdUpSet
	str r0, [r4, #0x98]
	ldmia sp!, {r4, pc}
_02166BF0:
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
NONMATCH_FUNC void Boss7Johnny__HandleAirMovement(Boss7Johnny *work)
{
#ifdef NON_MATCHING
    u16 buttons = work->input.btnDown;

    if ((buttons & (PAD_KEY_RIGHT | PAD_KEY_LEFT)) != 0)
    {
        if ((buttons & PAD_KEY_RIGHT) != 0)
        {
            work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;

            if (work->gameWork.objWork.velocity.x < 0)
                work->gameWork.objWork.velocity.x = ObjSpdDownSet(work->gameWork.objWork.velocity.x, BOSS7JOHNNY_RUN_DECEL);
            work->gameWork.objWork.velocity.x = ObjSpdUpSet(work->gameWork.objWork.velocity.x, BOSS7JOHNNY_RUN_ACCEL, BOSS7JOHNNY_AIR_SPEED);
        }
        else
        {
            work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;

            if (work->gameWork.objWork.velocity.x > 0)
                work->gameWork.objWork.velocity.x = ObjSpdDownSet(work->gameWork.objWork.velocity.x, BOSS7JOHNNY_RUN_DECEL);
            work->gameWork.objWork.velocity.x = ObjSpdUpSet(work->gameWork.objWork.velocity.x, -BOSS7JOHNNY_RUN_ACCEL, BOSS7JOHNNY_AIR_SPEED);
        }
    }
    else
    {
        fx32 speed = MTM_MATH_CLIP(work->gameWork.objWork.velocity.x, -BOSS7JOHNNY_AIR_SPEED, BOSS7JOHNNY_AIR_SPEED);

        work->gameWork.objWork.velocity.x = speed;
        work->gameWork.objWork.velocity.x = ObjSpdDownSet(speed, BOSS7JOHNNY_RUN_DECEL);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x300
	ldrh r0, [r0, #0x74]
	tst r0, #0x30
	beq _02166CB0
	tst r0, #0x10
	ldr r0, [r4, #0x20]
	beq _02166C74
	orr r0, r0, #1
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x98]
	cmp r0, #0
	bge _02166C5C
	mov r1, #0x100
	bl ObjSpdDownSet
	str r0, [r4, #0x98]
_02166C5C:
	ldr r0, [r4, #0x98]
	mov r1, #0x400
	mov r2, #0x3000
	bl ObjSpdUpSet
	str r0, [r4, #0x98]
	ldmia sp!, {r4, pc}
_02166C74:
	bic r0, r0, #1
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x98]
	cmp r0, #0
	ble _02166C94
	mov r1, #0x100
	bl ObjSpdDownSet
	str r0, [r4, #0x98]
_02166C94:
	mov r1, #0x400
	ldr r0, [r4, #0x98]
	rsb r1, r1, #0
	mov r2, #0x3000
	bl ObjSpdUpSet
	str r0, [r4, #0x98]
	ldmia sp!, {r4, pc}
_02166CB0:
	mov r1, #0x3000
	ldr r0, [r4, #0x98]
	rsb r1, r1, #0
	cmp r0, r1
	movlt r0, r1
	blt _02166CD0
	cmp r0, #0x3000
	movgt r0, #0x3000
_02166CD0:
	mov r1, #0x100
	str r0, [r4, #0x98]
	bl ObjSpdDownSet
	str r0, [r4, #0x98]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}
