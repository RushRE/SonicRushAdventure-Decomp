#include <stage/boss/bossF.h>
#include <stage/boss/bossFX.h>
#include <stage/player/player.h>
#include <game/stage/bossHelpers.h>
#include <game/stage/gameSystem.h>
#include <game/object/obj.h>
#include <game/object/objRect.h>
#include <game/graphics/screenShake.h>
#include <game/graphics/screenEffect.h>
#include <game/audio/audioSystem.h>
#include <game/math/mtMath.h>
#include <game/math/vecMath.h>

// --------------------
// CONSTANTS
// --------------------

// bits of BossFStage.flags only the ship cannons set
#define BOSSF_STAGE_FLAG_SHOT_MISSED (1 << 3) // the cannon was fired with the mark not locked
#define BOSSF_STAGE_FLAG_LAST_SHOT   (1 << 6) // the shot that was fired takes all the boss has left

#define BOSSF_TARGET_LOCKED (1 << 3) // userFlag of the mark: it has closed on the weak point; the cannon keeps it for its shot

#define BOSSF_SFX_STUNNED_EXPLOSION 0x43
#define BOSSF_SFX_BOMB_HIT          0x99
#define BOSSF_SFX_LOCK_ON           0x128
#define BOSSF_SFX_COVER             0x12C
#define BOSSF_SFX_COVER_OPEN        0x12D
#define BOSSF_SFX_GUN_SHOOT         0x12E
#define BOSSF_SFX_HIT_COVERED       0x134
#define BOSSF_SFX_HIT_COVER         0x135
#define BOSSF_SFX_CANNON_FIRE       0x136

#define BOSSF_GUN_BOX           -0x3C, -0x118, -0x50, 0x58, -0xF, 0x1E // left, top, back, right, bottom, front
#define BOSSF_GUN_BOX_STUNNED   -0xC, -0x54, 0xC, 0
#define BOSSF_COVERED_HEALTH_1  0x2FF // the cover's, by the phase of the fight
#define BOSSF_COVERED_HEALTH_2  0x200
#define BOSSF_COVERED_HEALTH_4  0x400
#define BOSSF_COVERED_HEALTH    0x700
#define BOSSF_GUN_HEALTH_1      0xA // the gun's, by the phase of the fight
#define BOSSF_GUN_HEALTH_2      0x400
#define BOSSF_GUN_HEALTH        0x800
#define BOSSF_RISE_DEPTH        0x48000
#define BOSSF_COVER_EFFECT_Y    0x10000 // the effect of its coming up, this far above it
#define BOSSF_RISE_STEPS        1, 0, 8 // shift, biggest and smallest step of ObjShiftSet
#define BOSSF_GUN_TURN_SPEED    0x400
#define BOSSF_GUN_TURN_TIME     0x10 // frames before it starts to shoot
#define BOSSF_GUN_SHIFT_HIDDEN  0xA000
#define BOSSF_GUN_SHIFT_SHOT    0x5000
#define BOSSF_GUN_SHIFT_STUNNED 0x14000
#define BOSSF_GUN_SHIFT_RETURN  0x800
#define BOSSF_GUN_FLASH_TIME    0x30
#define BOSSF_GUN_HIT_COOLDOWN  8
#define BOSSF_GUN_FLASH_COLOR   0x7FFF
#define BOSSF_GUN_RAISE_TIME    0x28 // frames before a shot the barrel starts to rise
#define BOSSF_GUN_RAISE_PITCH   0xF900
#define BOSSF_GUN_RAISE_SPEED   0x80
#define BOSSF_GUN_LOWER_SPEED   0x20
#define BOSSF_GUN_BOMB_X        0x30000 // towards the mouth, where it blows when stunned
#define BOSSF_GUN_SHAKE         0x8000
#define BOSSF_GUN_MOUTH_X       0x52000
#define BOSSF_GUN_MOUTH_Y       0x2A000
#define BOSSF_GUN_FIRST_WAIT    0x8E // frames to the first shot while the boss attacks
#define BOSSF_GUN_REST_WAIT     0x50 // and while it waits
#define BOSSF_GUN_PHASE_WAIT    3    // shift: frames taken off for each phase
#define BOSSF_GUN_WAIT_RANDOM   0x20 // frames added at random in the late phases
#define BOSSF_GUN_SHOTS         2    // shots in a row, more with the phase
#define BOSSF_GUN_TOP           -0x3D // the box of the barrel, which follows its pitch
#define BOSSF_GUN_BOTTOM        -0x2D
#define BOSSF_STUNNED_TIME      0x168
#define BOSSF_STUNNED_WARN_TIME 0x12C
#define BOSSF_STUNNED_QUIET     0x172
#define BOSSF_STUNNED_BOMB_Y    0x20000
#define BOSSF_STUNNED_BOMB_SIZE 0x2800
#define BOSSF_STUNNED_BOMB_DROP 0x4C00 // taken from the size for its speed upwards
#define BOSSF_STUNNED_BOMB_FALL 0xD0
#define BOSSF_HIT_EFFECT_SCALE  0x2000
#define BOSSF_PUSH_OFF_COVER    0x6000
#define BOSSF_PUSH_OFF_GUN      0x4000
#define BOSSF_PUSHED_TIME       0x18   // frames the player may go over its top speed
#define BOSSF_BOARD_LEFT_X      0xB4000  // the player's x that calls up each cannon
#define BOSSF_BOARD_RIGHT_X     0x23C000
#define BOSSF_SEAT_X            0x5000 // from the middle of the cannon to the player in it
#define BOSSF_SEAT_STEP         0x40
#define BOSSF_SEAT_DROP_STEP    0x10
#define BOSSF_AIM_TIMER_MAX     0x100
#define BOSSF_AIM_START         0x20
#define BOSSF_AIM_SOUND_TIME    0x21
#define BOSSF_AIM_TARGET_TIME   0x64 // frames before the mark shows
#define BOSSF_AIM_RETURN        0x600
#define BOSSF_AIM_TURN_SPEED    0xC0
#define BOSSF_AIM_PITCH_SPEED   0x80
#define BOSSF_AIM_CAMERA_LEFT   (0x8000 + 0x3C0)
#define BOSSF_AIM_CAMERA_RIGHT  (0x4000 + 0x3C40)
#define BOSSF_AIM_PROMPT_TIME   0x14 // frames after the lock before the button counts
#define BOSSF_AIM_BUTTONS       (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y)
#define BOSSF_FIRE_LENGTH       0x68000 // from the gun's axis to the player as it leaves
#define BOSSF_FIRE_HEIGHT       0x32000
#define BOSSF_FIRE_PITCH_LENGTH 0x38000
#define BOSSF_FIRE_CAMERA       0x40000
#define BOSSF_FIRE_HOLD_TIME    0x1E

// --------------------
// FUNCTIONS
// --------------------

// forgets the cover, the mark and the player once their tasks are gone
NONMATCH_FUNC void BossFShipCannon__In_Default(void)
{
#ifdef NON_MATCHING
    GameObjectTask *work          = TaskGetWorkCurrent(GameObjectTask);
    BossFShipCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFShipCannonWorker);

    if (worker->cover != NULL && (worker->cover->flag & STAGE_TASK_FLAG_DESTROYED) != 0)
        worker->cover = NULL;

    if (worker->target != NULL && (worker->target->flag & STAGE_TASK_FLAG_DESTROYED) != 0)
        worker->target = NULL;

    if (work->parent != NULL && (work->parent->flag & STAGE_TASK_FLAG_DESTROYED) != 0)
        work->parent = NULL;
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl GetCurrentTaskWork_
	ldr r2, [r0, #0x124]
	ldr r1, [r2, #0x58]
	cmp r1, #0
	beq _02172698
	ldr r1, [r1, #0x18]
	tst r1, #4
	movne r1, #0
	strne r1, [r2, #0x58]
_02172698:
	ldr r1, [r2, #0x5c]
	cmp r1, #0
	beq _021726B4
	ldr r1, [r1, #0x18]
	tst r1, #4
	movne r1, #0
	strne r1, [r2, #0x5c]
_021726B4:
	ldr r1, [r0, #0x35c]
	cmp r1, #0
	ldmeqia sp!, {r3, pc}
	ldr r1, [r1, #0x18]
	tst r1, #4
	movne r1, #0
	strne r1, [r0, #0x35c]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// draws the barrel drawn back after a shot, at its pitch
NONMATCH_FUNC void BossFShipCannon__RenderCallback(NNSG3dRS *context, void *userData)
{
#ifdef NON_MATCHING
    StageTask *work               = &TaskGetWorkCurrent(GameObjectTask)->objWork;
    BossFShipCannonWorker *worker = GetStageTaskWorker(work, BossFShipCannonWorker);

    if (worker->jointID == NNS_G3dRSGetCurrentNodeDescID(context))
    {
        VecFx32 translation;
        translation.x = 0;
        translation.y = -MultiplyFX(worker->barrelShift, SinFX(worker->pitch));
        translation.z = MultiplyFX(worker->barrelShift, CosFX(worker->pitch));
        NNS_G3dGeTranslateVec(&translation);

        MtxFx33 mtx;
        MTX_RotX33(&mtx, SinFX(worker->pitch), CosFX(worker->pitch));
        NNS_G3dGeMultMtx33(&mtx);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x30
	mov r5, r0
	bl GetCurrentTaskWork_
	ldr r1, [r5, #8]
	ldr r4, [r0, #0x124]
	tst r1, #0x10
	ldrneb r1, [r5, #0xae]
	ldr r0, [r4, #0]
	mvneq r1, #0
	cmp r0, r1
	addne sp, sp, #0x30
	ldmneia sp!, {r3, r4, r5, pc}
	ldrh r0, [r4, #8]
	ldr r2, =FX_SinCosTable_
	ldr r1, [r4, #4]
	mov r0, r0, asr #4
	mov r0, r0, lsl #1
	mov r3, r0, lsl #1
	ldrsh r3, [r2, r3]
	add r0, r0, #1
	mov r0, r0, lsl #1
	smull r3, ip, r1, r3
	ldrsh r2, [r2, r0]
	adds lr, r3, #0x800
	mov r0, #0
	smull r3, r2, r1, r2
	adc r1, ip, #0
	mov ip, lr, lsr #0xc
	orr ip, ip, r1, lsl #20
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	rsb ip, ip, #0
	str r0, [sp]
	str r2, [sp, #8]
	add r1, sp, #0
	str ip, [sp, #4]
	mov r0, #0x1c
	mov r2, #3
	bl NNS_G3dGeBufferOP_N
	ldrh r1, [r4, #8]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0xc
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r4, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r4]
	ldrsh r2, [r3, r2]
	bl MTX_RotX33_
	add r1, sp, #0xc
	mov r0, #0x1a
	mov r2, #9
	bl NNS_G3dGeBufferOP_N
	add sp, sp, #0x30
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the box around the whole gun: hurts and pushes off the player while the cover holds, and lets it in once stunned
NONMATCH_FUNC void BossFShipCannon__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    StageTask *cannon             = rect2->parent;
    StageTask *other              = rect1->parent;
    BossFShipCannonWorker *worker = GetStageTaskWorker(cannon, BossFShipCannonWorker);

    if (cannon->state == (StageTaskState)BossFShipCannon__State_Covered)
    {
        if (other->objType == STAGE_OBJ_TYPE_PLAYER)
        {
            Player *player = (Player *)other;

            if (player->blinkTimer == 0)
            {
                player->objWork.velocity.x = 0;
                player->objWork.groundVel  = 0;

                if (BossF__IsLeftPart((GameObjectTask *)cannon))
                    player->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
                else
                    player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;

                Player__Hurt(player);
                BossFStage__LockPlayer();

                worker->coverHealth -= BossFStage__GetCannonDamage() >> 1;
                if (worker->cover != NULL)
                    BossFCover__Damage(worker->cover);

                ShakeScreen(SCREENSHAKE_SMALL_SHORT);

                s32 x = ObjRect__HitCenterX(rect2, rect1);
                s32 y = ObjRect__HitCenterY(rect2, rect1);
                BossFX__CreateHitA(BOSSFX3D_FLAG_NONE, x, -y, FX32_FROM_WHOLE(rect2->rect.pos.z));

                BossF__PlaySfx(cannon, BOSSF_SFX_HIT_COVERED);
            }
            else
            {
                player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL;
            }

            if (BossF__IsLeftPart((GameObjectTask *)cannon))
            {
                player->objWork.flow.x = (cannon->position.x + (-rect2->rect.left << 12)) - (player->objWork.position.x + (rect1->rect.left << 12));
                if (player->objWork.flow.x < 0)
                    player->objWork.flow.x = 0;
            }
            else
            {
                player->objWork.flow.x = (cannon->position.x + (rect2->rect.left << 12)) - (player->objWork.position.x + (rect1->rect.right << 12));
                if (player->objWork.flow.x > 0)
                    player->objWork.flow.x = 0;
            }
        }
        else
        {
            if (other->objType == STAGE_OBJ_TYPE_ENEMY || other->objType == STAGE_OBJ_TYPE_OBJECT)
            {
                worker->coverHealth -= BossFStage__GetCannonDamage();
                if (worker->cover != NULL)
                    BossFCover__Damage(worker->cover);

                ShakeScreen(SCREENSHAKE_SMALL_SHORT);
            }
            else
            {
                rect1->flag |= OBS_RECT_WORK_FLAG_NO_HIT_CHECKS;

                if (other->state == (StageTaskState)BossFBlast__State_Active)
                    worker->coverHealth -= BossFStage__GetCannonDamage();
                else
                    worker->coverHealth -= BossFStage__GetCannonDamage() >> 1;

                if (worker->cover != NULL)
                    BossFCover__Damage(worker->cover);

                ShakeScreen(SCREENSHAKE_SMALL_SHORT);
            }

            BossF__PlaySfx(cannon, BOSSF_SFX_HIT_COVER);

            s32 x         = ObjRect__HitCenterX(rect2, rect1);
            s32 y         = ObjRect__HitCenterY(rect2, rect1);
            BossFX3D *hit = BossFX__CreateHitA(BOSSFX3D_FLAG_NONE, x, -y, FX32_FROM_WHOLE(rect2->rect.pos.z));
            if (hit != NULL)
            {
                hit->state           = (BossFX3DState)BossFFX__State_VisibleLower;
                hit->objWork.scale.x = BOSSF_HIT_EFFECT_SCALE;
                hit->objWork.scale.y = BOSSF_HIT_EFFECT_SCALE;
                hit->objWork.scale.z = BOSSF_HIT_EFFECT_SCALE;
            }
        }

        if (worker->coverHealth <= 0)
        {
            worker->coverHealth = 0;
            BossFShipCannon__Action_Open((GameObjectTask *)cannon);
            CreateScreenEffect(NULL);
            ShakeScreen(SCREENSHAKE_MEDIUM_MIDDLE);

            fx32 speed = BOSSF_PUSH_OFF_COVER;
            if (!BossF__IsLeftPart((GameObjectTask *)cannon))
                speed = -speed;

            if (BossHelpers__Player__IsAlive(gPlayer))
            {
                if ((gPlayer->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) != 0)
                    gPlayer->objWork.velocity.x = speed;
                else
                    gPlayer->objWork.groundVel = speed;

                gPlayer->overSpeedLimitTimer = BOSSF_PUSHED_TIME;
            }
        }
    }
    else
    {
        if (other->objType == STAGE_OBJ_TYPE_PLAYER)
        {
            if (BossHelpers__Player__IsAlive((Player *)other))
                BossFShipCannon__Action_Grab((GameObjectTask *)cannon, (Player *)other);
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	mov r7, r1
	ldr r4, [r7, #0x1c]
	mov r8, r0
	ldr r1, [r4, #0xf4]
	ldr r0, =BossFShipCannon__State_Covered
	ldr r6, [r8, #0x1c]
	cmp r1, r0
	ldr r5, [r4, #0x124]
	ldrh r0, [r6, #0]
	bne _02172A9C
	cmp r0, #1
	bne _02172920
	add r0, r6, #0x600
	ldrsh r0, [r0, #0x82]
	cmp r0, #0
	bne _021728A8
	mov r1, #0
	str r1, [r6, #0x98]
	mov r0, r4
	str r1, [r6, #0xc8]
	bl BossF__IsLeftPart
	cmp r0, #0
	ldr r0, [r6, #0x20]
	orrne r0, r0, #1
	biceq r0, r0, #1
	str r0, [r6, #0x20]
	mov r0, r6
	bl Player__Hurt
	bl BossFStage__LockPlayer
	bl BossFStage__GetCannonDamage
	ldrsh r1, [r5, #0x10]
	sub r0, r1, r0, asr #1
	strh r0, [r5, #0x10]
	ldr r0, [r5, #0x58]
	cmp r0, #0
	beq _0217285C
	bl BossFCover__Damage
_0217285C:
	mov r0, #2
	bl ShakeScreen
	mov r0, r7
	mov r1, r8
	bl ObjRect__HitCenterX
	mov r9, r0
	mov r0, r7
	mov r1, r8
	bl ObjRect__HitCenterY
	ldr r3, [r7, #0x14]
	rsb r2, r0, #0
	mov r1, r9
	mov r0, #0
	mov r3, r3, lsl #0xc
	bl BossFX__CreateHitA
	mov r0, r4
	mov r1, #0x134
	bl BossF__PlaySfx
	b _021728B4
_021728A8:
	ldr r0, [r6, #0x1c]
	orr r0, r0, #4
	str r0, [r6, #0x1c]
_021728B4:
	mov r0, r4
	bl BossF__IsLeftPart
	cmp r0, #0
	ldrsh r2, [r7, #0]
	beq _021728F4
	ldrsh r0, [r8, #0]
	ldr r1, [r6, #0x44]
	ldr r3, [r4, #0x44]
	rsb r2, r2, #0
	add r2, r3, r2, lsl #12
	add r0, r1, r0, lsl #12
	subs r0, r2, r0
	str r0, [r6, #0xb0]
	movmi r0, #0
	strmi r0, [r6, #0xb0]
	b _02172A18
_021728F4:
	ldrsh r0, [r8, #6]
	ldr r3, [r4, #0x44]
	ldr r1, [r6, #0x44]
	add r2, r3, r2, lsl #12
	add r0, r1, r0, lsl #12
	sub r0, r2, r0
	str r0, [r6, #0xb0]
	cmp r0, #0
	movgt r0, #0
	strgt r0, [r6, #0xb0]
	b _02172A18
_02172920:
	add r0, r0, #0xfe
	add r0, r0, #0xff00
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #1
	bhi _02172964
	bl BossFStage__GetCannonDamage
	ldrsh r1, [r5, #0x10]
	sub r0, r1, r0
	strh r0, [r5, #0x10]
	ldr r0, [r5, #0x58]
	cmp r0, #0
	beq _02172958
	bl BossFCover__Damage
_02172958:
	mov r0, #2
	bl ShakeScreen
	b _021729B8
_02172964:
	ldr r1, [r8, #0x18]
	ldr r0, =BossFBlast__State_Active
	orr r1, r1, #0x800
	str r1, [r8, #0x18]
	ldr r1, [r6, #0xf4]
	cmp r1, r0
	bne _02172990
	bl BossFStage__GetCannonDamage
	ldrsh r1, [r5, #0x10]
	sub r0, r1, r0
	b _0217299C
_02172990:
	bl BossFStage__GetCannonDamage
	ldrsh r1, [r5, #0x10]
	sub r0, r1, r0, asr #1
_0217299C:
	strh r0, [r5, #0x10]
	ldr r0, [r5, #0x58]
	cmp r0, #0
	beq _021729B0
	bl BossFCover__Damage
_021729B0:
	mov r0, #2
	bl ShakeScreen
_021729B8:
	ldr r1, =0x00000135
	mov r0, r4
	bl BossF__PlaySfx
	mov r0, r7
	mov r1, r8
	bl ObjRect__HitCenterX
	mov r6, r0
	mov r0, r7
	mov r1, r8
	bl ObjRect__HitCenterY
	ldr r3, [r7, #0x14]
	rsb r2, r0, #0
	mov r1, r6
	mov r3, r3, lsl #0xc
	mov r0, #0
	bl BossFX__CreateHitA
	cmp r0, #0
	beq _02172A18
	ldr r2, =BossFFX__State_VisibleLower
	mov r1, #0x2000
	str r2, [r0, #0x2e4]
	str r1, [r0, #0x38]
	str r1, [r0, #0x3c]
	str r1, [r0, #0x40]
_02172A18:
	ldrsh r0, [r5, #0x10]
	cmp r0, #0
	ldmgtia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	mov r1, #0
	mov r0, r4
	strh r1, [r5, #0x10]
	bl BossFShipCannon__Action_Open
	mov r0, #0
	bl CreateScreenEffect
	mov r0, #8
	bl ShakeScreen
	mov r0, r4
	mov r4, #0x6000
	bl BossF__IsLeftPart
	cmp r0, #0
	ldr r0, =gPlayer
	rsbeq r4, r4, #0
	ldr r0, [r0, #0]
	bl BossHelpers__Player__IsAlive
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldr r0, =gPlayer
	ldr r1, [r0, #0]
	ldr r0, [r1, #0x1c]
	tst r0, #0x10
	strne r4, [r1, #0x98]
	streq r4, [r1, #0xc8]
	ldr r0, =gPlayer
	mov r1, #0x18
	ldr r0, [r0, #0]
	add r0, r0, #0x500
	strh r1, [r0, #0xfa]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_02172A9C:
	cmp r0, #1
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	mov r0, r6
	bl BossHelpers__Player__IsAlive
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	mov r0, r4
	mov r1, r6
	bl BossFShipCannon__Action_Grab
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// the box of the barrel: the player's hits lower the gun's health, and with none left it is stunned
NONMATCH_FUNC void BossFShipCannon__OnDefendGun(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Player *player                = (Player *)rect1->parent;
    StageTask *cannon             = rect2->parent;
    BossFShipCannonWorker *worker = GetStageTaskWorker(cannon, BossFShipCannonWorker);

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER || worker->hitCooldown != 0)
        return;

    Player__Action_DestroyAttackRecoil(player);
    BossFStage__LockPlayer();

    worker->gunHealth -= BossFStage__GetArmDamage();
    worker->flashTimer  = BOSSF_GUN_FLASH_TIME;
    worker->hitCooldown = BOSSF_GUN_HIT_COOLDOWN;

    s32 x = ObjRect__HitCenterX(rect2, rect1);
    s32 y = ObjRect__HitCenterY(rect2, rect1);
    BossFX__CreateHitA(BOSSFX3D_FLAG_NONE, x, -y, cannon->position.z);

    if (worker->gunHealth <= 0)
    {
        worker->gunHealth = 0;
        BossFShipCannon__Action_Stunned((GameObjectTask *)cannon);

        fx32 bombX = cannon->position.x - BOSSF_GUN_BOMB_X;
        if ((cannon->displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
            bombX = cannon->position.x + BOSSF_GUN_BOMB_X;

        BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, bombX, -(cannon->position.y - BOSSF_FIRE_HEIGHT), cannon->position.z);
        BossF__PlaySfx(cannon, BOSSF_SFX_BOMB_HIT);
    }
    else
    {
        fx32 speed = BOSSF_PUSH_OFF_GUN;
        if (!BossF__IsLeftPart((GameObjectTask *)cannon))
            speed = -speed;

        if (player->objWork.move.y < 0)
            player->objWork.velocity.y = -player->objWork.velocity.y;

        if (BossHelpers__Player__IsAlive(player))
        {
            if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) != 0)
                player->objWork.velocity.x = speed;
            else
                player->objWork.groundVel = speed;

            player->overSpeedLimitTimer = BOSSF_PUSHED_TIME;
        }

        BossF__PlaySfx(cannon, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_ZAKO_DOWN);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r8, r0
	ldr r6, [r8, #0x1c]
	mov r7, r1
	ldr r4, [r7, #0x1c]
	ldrh r0, [r6, #0]
	ldr r5, [r4, #0x124]
	cmp r0, #1
	ldreqsh r0, [r5, #0x16]
	cmpeq r0, #0
	ldmneia sp!, {r4, r5, r6, r7, r8, pc}
	mov r0, r6
	bl Player__Action_DestroyAttackRecoil
	bl BossFStage__LockPlayer
	bl BossFStage__GetArmDamage
	ldrsh r3, [r5, #0x12]
	mov r2, #0x30
	mov r1, #8
	sub r0, r3, r0
	strh r0, [r5, #0x12]
	strh r2, [r5, #0x14]
	strh r1, [r5, #0x16]
	mov r0, r7
	mov r1, r8
	bl ObjRect__HitCenterX
	mov r1, r8
	mov r8, r0
	mov r0, r7
	bl ObjRect__HitCenterY
	rsb r2, r0, #0
	ldr r3, [r4, #0x4c]
	mov r1, r8
	mov r0, #0
	bl BossFX__CreateHitA
	ldrsh r0, [r5, #0x12]
	cmp r0, #0
	bgt _02172BB8
	mov r1, #0
	mov r0, r4
	strh r1, [r5, #0x12]
	bl BossFShipCannon__Action_Stunned
	ldr r0, [r4, #0x20]
	ldr r2, [r4, #0x44]
	tst r0, #1
	ldr r0, [r4, #0x48]
	sub r1, r2, #0x30000
	ldr r3, [r4, #0x4c]
	sub r0, r0, #0x32000
	addne r1, r2, #0x30000
	rsb r2, r0, #0
	mov r0, #0
	bl BossFX__CreateBomb
	mov r0, r4
	mov r1, #0x99
	bl BossF__PlaySfx
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
_02172BB8:
	mov r0, r4
	mov r5, #0x4000
	bl BossF__IsLeftPart
	cmp r0, #0
	ldr r0, [r6, #0xc0]
	rsbeq r5, r5, #0
	cmp r0, #0
	ldrlt r0, [r6, #0x9c]
	rsblt r0, r0, #0
	strlt r0, [r6, #0x9c]
	mov r0, r6
	bl BossHelpers__Player__IsAlive
	cmp r0, #0
	beq _02172C0C
	ldr r0, [r6, #0x1c]
	mov r1, #0x18
	tst r0, #0x10
	strne r5, [r6, #0x98]
	streq r5, [r6, #0xc8]
	add r0, r6, #0x500
	strh r1, [r0, #0xfa]
_02172C0C:
	mov r0, r4
	mov r1, #0x28
	bl BossF__PlaySfx
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// below the deck, until it is called
NONMATCH_FUNC void BossFShipCannon__Action_Hide(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFShipCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFShipCannonWorker);

    work->objWork.state = (StageTaskState)BossFShipCannon__State_Hidden;
    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;

    worker->barrelShift = BOSSF_GUN_SHIFT_HIDDEN;
    worker->pitch       = 0;
    worker->angle       = 0;
    MTX_RotY33((MtxFx33 *)work->objWork.obj_3d->ani.work.rotation.m, SinFX(worker->angle), CosFX(worker->angle));

    work->colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr ip, [r4, #0x124]
	ldr r0, =BossFShipCannon__State_Hidden
	mov r2, #0
	str r0, [r4, #0xf4]
	ldr r0, [r4, #0x20]
	orr r3, r0, #0x20
	str r3, [r4, #0x20]
	mov r3, #0xa000
	mov r0, r2, asr #4
	str r3, [ip, #4]
	mov r1, r0, lsl #1
	add r0, r1, #1
	strh r2, [ip, #8]
	strh r2, [ip, #0xa]
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldr r3, [r4, #0x12c]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotY33_
	ldr r0, [r4, #0x270]
	bic r0, r0, #4
	str r0, [r4, #0x270]
	ldr r0, [r4, #0x230]
	bic r0, r0, #4
	str r0, [r4, #0x230]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// waits for the body to call for this side's cannon
NONMATCH_FUNC void BossFShipCannon__State_Hidden(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage = (BossFStage *)work->objWork.parentObj;

    if ((stage->flags & BOSSFSTAGE_FLAG_NO_ACTIONS) != 0)
    {
        work->objWork.flag |= STAGE_TASK_FLAG_DESTROYED;
        return;
    }

    if (BossF__IsLeftPart(work))
    {
        if ((stage->flags & BOSSFSTAGE_FLAG_CANNON_A) != 0)
            BossFShipCannon__Action_WaitPlayer(work);
    }
    else
    {
        if ((stage->flags & BOSSFSTAGE_FLAG_CANNON_B) != 0)
            BossFShipCannon__Action_WaitPlayer(work);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x11c]
	ldr r1, [r4, #0x384]
	tst r1, #0x10
	beq _02172CC8
	ldr r0, [r5, #0x18]
	orr r0, r0, #4
	str r0, [r5, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
_02172CC8:
	bl BossF__IsLeftPart
	cmp r0, #0
	ldr r0, [r4, #0x384]
	beq _02172CEC
	tst r0, #2
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl BossFShipCannon__Action_WaitPlayer
	ldmia sp!, {r3, r4, r5, pc}
_02172CEC:
	tst r0, #4
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl BossFShipCannon__Action_WaitPlayer
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// called: it comes up once the player is far enough from it
NONMATCH_FUNC void BossFShipCannon__Action_WaitPlayer(GameObjectTask *work)
{
#ifdef NON_MATCHING
    work->objWork.state = (StageTaskState)BossFShipCannon__State_WaitPlayer;
#else
    // clang-format off
	ldr r1, =BossFShipCannon__State_WaitPlayer
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// waits for the player to be past it, on the side of the ship
NONMATCH_FUNC void BossFShipCannon__State_WaitPlayer(GameObjectTask *work)
{
#ifdef NON_MATCHING
    Player *player = gPlayer;

    if (BossF__IsLeftPart(work))
    {
        if (player->objWork.position.x >= BOSSF_BOARD_LEFT_X)
            BossFShipCannon__Action_Cover(work);
    }
    else
    {
        if (player->objWork.position.x <= BOSSF_BOARD_RIGHT_X)
            BossFShipCannon__Action_Cover(work);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r1, =gPlayer
	mov r5, r0
	ldr r4, [r1, #0]
	bl BossF__IsLeftPart
	cmp r0, #0
	ldr r0, [r4, #0x44]
	beq _02172D44
	cmp r0, #0xb4000
	ldmltia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl BossFShipCannon__Action_Cover
	ldmia sp!, {r3, r4, r5, pc}
_02172D44:
	cmp r0, #0x23c000
	ldmgtia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl BossFShipCannon__Action_Cover
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// comes up inside its cover
NONMATCH_FUNC void BossFShipCannon__Action_Cover(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFShipCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFShipCannonWorker);

    work->objWork.state = (StageTaskState)BossFShipCannon__State_Covered;
    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    work->objWork.flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;

    ObjRect__SetBox3D(&work->colliders[0].rect, BOSSF_GUN_BOX);
    work->colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED | OBS_RECT_WORK_FLAG_DISABLE_DEF_RESPONSE;
    ObjRect__SetOnDefend(&work->colliders[0], BossFShipCannon__OnDefend);

    switch (BossFStage__GetPhase())
    {
        case 0:
            worker->coverHealth = BOSSF_COVERED_HEALTH_1;
            break;

        case 1:
        case 2:
            worker->coverHealth = BOSSF_COVERED_HEALTH_2;
            break;

        case 3:
            worker->coverHealth = BOSSF_COVERED_HEALTH_4;
            break;

        default:
            worker->coverHealth = BOSSF_COVERED_HEALTH;
            break;
    }

    worker->riseOffset     = BOSSF_RISE_DEPTH;
    work->objWork.offset.y = BOSSF_RISE_DEPTH;

    BossFX3D *effect = BossFX__CreateRexRage(BOSSFX3D_FLAG_NONE, work->objWork.position.x, BOSSF_COVER_EFFECT_Y - work->objWork.position.y, work->objWork.position.z);
    if (effect != NULL)
        effect->state = (BossFX3DState)BossFFX__State_VisibleLower;

    BossF__PlaySfx(&work->objWork, BOSSF_SFX_COVER);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r0, =BossFShipCannon__State_Covered
	mov r2, #0x58
	str r0, [r5, #0xf4]
	ldr r0, [r5, #0x20]
	mov r3, #0x1e
	orr r0, r0, #0x20
	str r0, [r5, #0x20]
	ldr r1, [r5, #0x18]
	sub r0, r2, #0x67
	bic r1, r1, #2
	str r1, [r5, #0x18]
	str r2, [sp]
	stmib sp, {r0, r3}
	sub r1, r3, #0x5a
	add r0, r5, #0x218
	sub r2, r2, #0x170
	sub r3, r3, #0x6e
	bl ObjRect__SetBox3D
	ldr r1, [r5, #0x230]
	ldr r0, =BossFShipCannon__OnDefend
	orr r1, r1, #0x84
	str r1, [r5, #0x230]
	str r0, [r5, #0x23c]
	bl BossFStage__GetPhase
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	b _02172E0C
_02172DD8:
	b _02172DE8
	b _02172DF4
	b _02172DF4
	b _02172E00
_02172DE8:
	ldr r0, =0x000002FF
	strh r0, [r4, #0x10]
	b _02172E14
_02172DF4:
	mov r0, #0x200
	strh r0, [r4, #0x10]
	b _02172E14
_02172E00:
	mov r0, #0x400
	strh r0, [r4, #0x10]
	b _02172E14
_02172E0C:
	mov r0, #0x700
	strh r0, [r4, #0x10]
_02172E14:
	mov r0, #0x48000
	str r0, [r4, #0xc]
	str r0, [r5, #0x54]
	ldr r0, [r5, #0x48]
	ldr r1, [r5, #0x44]
	rsb r2, r0, #0x10000
	ldr r3, [r5, #0x4c]
	mov r0, #0
	bl BossFX__CreateRexRage
	cmp r0, #0
	ldrne r1, =BossFFX__State_VisibleLower
	strne r1, [r0, #0x2e4]
	mov r0, r5
	mov r1, #0x12c
	bl BossF__PlaySfx
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// rises into its place and waits for the cover to be broken
NONMATCH_FUNC void BossFShipCannon__State_Covered(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage             = (BossFStage *)work->objWork.parentObj;
    BossFShipCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFShipCannonWorker);

    if ((stage->flags & BOSSFSTAGE_FLAG_NO_ACTIONS) != 0)
    {
        BossFShipCannon__Action_Stunned(work);
        work->objWork.userTimer = BOSSF_STUNNED_TIME;
        return;
    }

    work->objWork.offset.y = worker->riseOffset;
    worker->riseOffset     = ObjShiftSet(worker->riseOffset, 0, BOSSF_RISE_STEPS);
    BossFShipLight__HandleVisibility(&work->objWork, TRUE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r1, [r5, #0x11c]
	ldr r4, [r5, #0x124]
	ldr r1, [r1, #0x384]
	tst r1, #0x10
	beq _02172E94
	bl BossFShipCannon__Action_Stunned
	mov r0, #0x168
	str r0, [r5, #0x2c]
	ldmia sp!, {r3, r4, r5, pc}
_02172E94:
	ldr r0, [r4, #0xc]
	mov r1, #0
	str r0, [r5, #0x54]
	mov r0, #8
	str r0, [sp]
	ldr r0, [r4, #0xc]
	mov r3, r1
	mov r2, #1
	bl ObjShiftSet
	str r0, [r4, #0xc]
	mov r0, r5
	mov r1, #1
	bl BossFShipLight__HandleVisibility
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the cover is broken: the gun turns to face the deck
NONMATCH_FUNC void BossFShipCannon__Action_Open(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFShipCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFShipCannonWorker);

    work->objWork.state     = (StageTaskState)BossFShipCannon__State_Open;
    worker->angle           = 0;
    work->objWork.userTimer = 0;
    work->colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    BossF__PlaySfx(&work->objWork, BOSSF_SFX_COVER_OPEN);
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	ldr r2, =BossFShipCannon__State_Open
	mov r1, #0
	str r2, [r0, #0xf4]
	strh r1, [r3, #0xa]
	str r1, [r0, #0x2c]
	ldr r2, [r0, #0x230]
	ldr ip, =BossF__PlaySfx
	bic r2, r2, #4
	ldr r1, =0x0000012D
	str r2, [r0, #0x230]
	bx ip
// clang-format on
#endif
}

// turns a quarter to the deck, then the barrel can be hit
NONMATCH_FUNC void BossFShipCannon__State_Open(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFShipCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFShipCannonWorker);

    worker->barrelShift = ObjShiftSet(worker->barrelShift, 0, BOSSF_RISE_STEPS);

    if (BossF__IsLeftPart(work))
        worker->angle = ObjRoopMove16(worker->angle, FLOAT_DEG_TO_IDX(90.0), BOSSF_GUN_TURN_SPEED);
    else
        worker->angle = ObjRoopMove16(worker->angle, FLOAT_DEG_TO_IDX(270.0), BOSSF_GUN_TURN_SPEED);

    MTX_RotY33((MtxFx33 *)work->objWork.obj_3d->ani.work.rotation.m, SinFX(worker->angle), CosFX(worker->angle));
    BossFShipLight__HandleVisibility(&work->objWork, TRUE);

    work->objWork.userTimer++;
    if (work->objWork.userTimer > BOSSF_GUN_TURN_TIME)
    {
        work->colliders[1].flag |= OBS_RECT_WORK_FLAG_ENABLED;
        BossFShipCannon__Action_Shoot(work);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	ldr r5, [r4, #0x124]
	mov r0, #8
	str r0, [sp]
	mov r1, #0
	ldr r0, [r5, #4]
	mov r3, r1
	mov r2, #1
	bl ObjShiftSet
	str r0, [r5, #4]
	mov r0, r4
	bl BossF__IsLeftPart
	cmp r0, #0
	ldrh r0, [r5, #0xa]
	mov r2, #0x400
	beq _02172F58
	mov r1, #0x4000
	bl ObjRoopMove16
	b _02172F60
_02172F58:
	mov r1, #0xc000
	bl ObjRoopMove16
_02172F60:
	strh r0, [r5, #0xa]
	ldrh r0, [r5, #0xa]
	ldr r2, =FX_SinCosTable_
	ldr r3, [r4, #0x12c]
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotY33_
	mov r0, r4
	mov r1, #1
	bl BossFShipLight__HandleVisibility
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	str r0, [r4, #0x2c]
	cmp r0, #0x10
	ldmleia sp!, {r3, r4, r5, pc}
	ldr r1, [r4, #0x270]
	mov r0, r4
	orr r1, r1, #4
	str r1, [r4, #0x270]
	bl BossFShipCannon__Action_Shoot
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// shoots at the player; how long it waits and how many shots come in a row depend on the phase
NONMATCH_FUNC void BossFShipCannon__Action_Shoot(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage             = TaskGetWork(BossFStage__Singleton, BossFStage);
    BossFShipCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFShipCannonWorker);
    GameObjectTask *boss          = stage->boss;

    worker->flashTimer  = 0;
    worker->hitCooldown = 0;
    work->objWork.state = (StageTaskState)BossFShipCannon__State_Shoot;

    switch (BossFStage__GetPhase())
    {
        case 0:
            worker->gunHealth = BOSSF_GUN_HEALTH_1;
            break;

        case 1:
            worker->gunHealth = BOSSF_GUN_HEALTH_2;
            break;

        default:
            worker->gunHealth = BOSSF_GUN_HEALTH;
            break;
    }

    if (boss->objWork.state != (StageTaskState)BossF__State_Idle)
    {
        work->objWork.userTimer = BOSSF_GUN_FIRST_WAIT;
    }
    else
    {
        work->objWork.userTimer = BOSSF_GUN_REST_WAIT;
        work->objWork.userTimer -= BossFStage__GetPhase() << BOSSF_GUN_PHASE_WAIT;
    }

    work->objWork.userWork = BOSSF_GUN_SHOTS;
    work->objWork.userWork += BossFStage__GetPhase();
    if (BossFStage__GetPhase() == 0)
        work->objWork.userWork = 1;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r1, =BossFStage__Singleton
	mov r6, r0
	ldr r0, [r1, #0]
	ldr r4, [r6, #0x124]
	bl GetTaskWork_
	ldr r5, [r0, #0x36c]
	mov r1, #0
	strh r1, [r4, #0x14]
	ldr r0, =BossFShipCannon__State_Shoot
	strh r1, [r4, #0x16]
	str r0, [r6, #0xf4]
	bl BossFStage__GetPhase
	cmp r0, #0
	beq _02173018
	cmp r0, #1
	beq _02173024
	b _02173030
_02173018:
	mov r0, #0xa
	strh r0, [r4, #0x12]
	b _02173038
_02173024:
	mov r0, #0x400
	strh r0, [r4, #0x12]
	b _02173038
_02173030:
	mov r0, #0x800
	strh r0, [r4, #0x12]
_02173038:
	ldr r1, [r5, #0xf4]
	ldr r0, =BossF__State_Idle
	cmp r1, r0
	movne r0, #0x8e
	bne _02173068
	mov r0, #0x50
	str r0, [r6, #0x2c]
	bl BossFStage__GetPhase
	mov r0, r0, lsl #3
	ldr r1, [r6, #0x2c]
	rsb r0, r0, #0
	add r0, r1, r0
_02173068:
	str r0, [r6, #0x2c]
	mov r0, #2
	str r0, [r6, #0x28]
	bl BossFStage__GetPhase
	ldr r1, [r6, #0x28]
	add r0, r1, r0
	str r0, [r6, #0x28]
	bl BossFStage__GetPhase
	cmp r0, #0
	moveq r0, #1
	streq r0, [r6, #0x28]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// counts down to each shot while the boss lets it; the barrel rises before one
NONMATCH_FUNC void BossFShipCannon__State_Shoot(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage             = TaskGetWork(BossFStage__Singleton, BossFStage);
    BossFShipCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFShipCannonWorker);
    GameObjectTask *boss          = stage->boss;

    if ((stage->flags & BOSSFSTAGE_FLAG_NO_ACTIONS) != 0)
    {
        BossFShipCannon__Action_Stunned(work);
        work->objWork.userTimer = BOSSF_STUNNED_TIME;
        return;
    }

    worker->barrelShift = ObjSpdDownSet(worker->barrelShift, BOSSF_GUN_SHIFT_RETURN);

    if ((gPlayer->playerFlag & PLAYER_FLAG_DISABLE_INPUT_READ) == 0)
    {
        if (boss->objWork.state == (StageTaskState)BossF__State_Idle || boss->objWork.state == (StageTaskState)BossF__State_Retreat)
            work->objWork.userTimer--;
    }

    if (work->objWork.userTimer <= BOSSF_GUN_RAISE_TIME)
        worker->pitch = ObjRoopMove16(worker->pitch, BOSSF_GUN_RAISE_PITCH, BOSSF_GUN_RAISE_SPEED);
    else if (work->objWork.shakeTimer == 0)
        worker->pitch = ObjRoopMove16(worker->pitch, 0, BOSSF_GUN_LOWER_SPEED);

    work->colliders[1].rect.top    = BOSSF_GUN_TOP - ((s16)worker->pitch >> 8);
    work->colliders[1].rect.bottom = BOSSF_GUN_BOTTOM - ((s16)worker->pitch >> 8);

    if (work->objWork.userTimer <= 0)
    {
        worker->barrelShift      = BOSSF_GUN_SHIFT_SHOT;
        work->objWork.shakeTimer = BOSSF_GUN_SHAKE;
        BossFFX__CreateBombSweep(&work->objWork);
        BossF__PlaySfx(&work->objWork, BOSSF_SFX_GUN_SHOOT);

        fx32 x;
        if (BossF__IsLeftPart(work))
            x = work->objWork.position.x + BOSSF_GUN_MOUTH_X;
        else
            x = work->objWork.position.x - BOSSF_GUN_MOUTH_X;

        BossFX__CreateTitanFlashG(BOSSFX3D_FLAG_NONE, x, -(work->objWork.position.y - BOSSF_GUN_MOUTH_Y), work->objWork.position.z, (FXMatrix33 *)&worker->rotation);

        work->objWork.userWork--;
        work->objWork.userTimer = BOSSF_GUN_FIRST_WAIT;
        work->objWork.userTimer -= BossFStage__GetPhase() << BOSSF_GUN_PHASE_WAIT;

        if (BossFStage__GetPhase() >= 2)
        {
            if (mtMathRandRepeat(2) != 0)
                work->objWork.userTimer += mtMathRandRepeat(BOSSF_GUN_WAIT_RANDOM);
        }

        if (work->objWork.userWork == 0)
        {
            work->objWork.userTimer <<= 1;
            work->objWork.userWork = BOSSF_GUN_SHOTS;

            if (BossFStage__GetPhase() >= 2)
            {
                work->objWork.userWork += mtMathRandRepeat(2);
                work->objWork.userWork += mtMathRandRepeat(2);
            }
        }
    }

    if (worker->flashTimer != 0)
    {
        worker->flashTimer--;

        if ((worker->flashTimer & 2) != 0)
            NNS_G3dMdlSetMdlEmi(work->objWork.obj_3d->ani.renderObj.resMdl, 0, worker->emission);
        else
            NNS_G3dMdlSetMdlEmi(work->objWork.obj_3d->ani.renderObj.resMdl, 0, BOSSF_GUN_FLASH_COLOR);

        if (worker->flashTimer == 0)
            NNS_G3dMdlSetMdlEmi(work->objWork.obj_3d->ani.renderObj.resMdl, 0, worker->emission);
    }

    if (worker->hitCooldown != 0)
        worker->hitCooldown--;

    BossFShipLight__HandleVisibility(&work->objWork, TRUE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #4
	ldr r1, =BossFStage__Singleton
	mov r5, r0
	ldr r0, [r1, #0]
	ldr r4, [r5, #0x124]
	bl GetTaskWork_
	ldr r1, [r0, #0x384]
	ldr r6, [r0, #0x36c]
	tst r1, #0x10
	beq _021730E8
	mov r0, r5
	bl BossFShipCannon__Action_Stunned
	mov r0, #0x168
	add sp, sp, #4
	str r0, [r5, #0x2c]
	ldmia sp!, {r3, r4, r5, r6, pc}
_021730E8:
	ldr r0, [r4, #4]
	mov r1, #0x800
	bl ObjSpdDownSet
	ldr r1, =gPlayer
	str r0, [r4, #4]
	ldr r0, [r1, #0]
	ldr r0, [r0, #0x5d8]
	tst r0, #0x200000
	bne _0217312C
	ldr r1, [r6, #0xf4]
	ldr r0, =BossF__State_Idle
	cmp r1, r0
	ldrne r0, =BossF__State_Retreat
	cmpne r1, r0
	ldreq r0, [r5, #0x2c]
	subeq r0, r0, #1
	streq r0, [r5, #0x2c]
_0217312C:
	ldr r0, [r5, #0x2c]
	cmp r0, #0x28
	bgt _02173150
	ldrh r0, [r4, #8]
	mov r1, #0xf900
	mov r2, #0x80
	bl ObjRoopMove16
	strh r0, [r4, #8]
	b _02173170
_02173150:
	ldr r0, [r5, #4]
	cmp r0, #0
	bne _02173170
	ldrh r0, [r4, #8]
	mov r1, #0
	mov r2, #0x20
	bl ObjRoopMove16
	strh r0, [r4, #8]
_02173170:
	ldrsh r1, [r4, #8]
	mvn r0, #0x3c
	add r3, r5, #0x258
	mov r2, r1, lsl #4
	sub r1, r0, r2, asr #12
	add r0, r0, #0x10
	strh r1, [r3, #2]
	sub r0, r0, r2, asr #12
	strh r0, [r3, #8]
	ldr r0, [r5, #0x2c]
	cmp r0, #0
	bgt _0217330C
	mov r1, #0x5000
	str r1, [r4, #4]
	mov r1, #0x8000
	mov r0, r5
	str r1, [r5, #4]
	bl BossFFX__CreateBombSweep
	ldr r1, =0x0000012E
	mov r0, r5
	bl BossF__PlaySfx
	mov r0, r5
	bl BossF__IsLeftPart
	cmp r0, #0
	ldr r0, [r5, #0x44]
	addne r1, r0, #0x52000
	subeq r1, r0, #0x52000
	add r0, r4, #0x30
	str r0, [sp]
	ldr r0, [r5, #0x48]
	ldr r3, [r5, #0x4c]
	sub r0, r0, #0x2a000
	rsb r2, r0, #0
	mov r0, #0
	bl BossFX__CreateTitanFlashG
	ldr r1, [r5, #0x28]
	mov r0, #0x8e
	sub r1, r1, #1
	str r1, [r5, #0x28]
	str r0, [r5, #0x2c]
	bl BossFStage__GetPhase
	mov r0, r0, lsl #3
	ldr r1, [r5, #0x2c]
	rsb r0, r0, #0
	add r0, r1, r0
	str r0, [r5, #0x2c]
	bl BossFStage__GetPhase
	cmp r0, #2
	blo _02173284
	ldr r3, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r2, [r3, #0]
	ldr r1, =0x3C6EF35F
	mla ip, r2, r0, r1
	mov r2, ip, lsr #0x10
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	str ip, [r3]
	tst r2, #1
	beq _02173284
	mla r1, ip, r0, r1
	mov r0, r1, lsr #0x10
	str r1, [r3]
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	ldr r1, [r5, #0x2c]
	and r0, r0, #0x1f
	add r0, r1, r0
	str r0, [r5, #0x2c]
_02173284:
	ldr r0, [r5, #0x28]
	cmp r0, #0
	bne _0217330C
	ldr r1, [r5, #0x2c]
	mov r0, #2
	mov r1, r1, lsl #1
	str r1, [r5, #0x2c]
	str r0, [r5, #0x28]
	bl BossFStage__GetPhase
	cmp r0, #2
	blo _0217330C
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r0, [r3, #0]
	ldr r2, =0x3C6EF35F
	mla ip, r0, r1, r2
	mov r0, ip, lsr #0x10
	str ip, [r3]
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	ldr ip, [r5, #0x28]
	and r0, r0, #1
	add r0, ip, r0
	str r0, [r5, #0x28]
	ldr r0, [r3, #0]
	mla r1, r0, r1, r2
	mov r0, r1, lsr #0x10
	str r1, [r3]
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	ldr r1, [r5, #0x28]
	and r0, r0, #1
	add r0, r1, r0
	str r0, [r5, #0x28]
_0217330C:
	ldrsh r0, [r4, #0x14]
	cmp r0, #0
	beq _02173370
	sub r0, r0, #1
	strh r0, [r4, #0x14]
	ldrsh r0, [r4, #0x14]
	mov r1, #0
	tst r0, #2
	ldr r0, [r5, #0x12c]
	beq _02173344
	ldrh r2, [r4, #0x2c]
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlEmi
	b _02173350
_02173344:
	ldr r2, =0x00007FFF
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlEmi
_02173350:
	ldrsh r0, [r4, #0x14]
	cmp r0, #0
	bne _02173370
	ldr r0, [r5, #0x12c]
	ldrh r2, [r4, #0x2c]
	ldr r0, [r0, #0x94]
	mov r1, #0
	bl NNS_G3dMdlSetMdlEmi
_02173370:
	ldrsh r0, [r4, #0x16]
	mov r1, #1
	cmp r0, #0
	subne r0, r0, #1
	strneh r0, [r4, #0x16]
	mov r0, r5
	bl BossFShipLight__HandleVisibility
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// out of action: the player can get in and fire it before it blows up
NONMATCH_FUNC void BossFShipCannon__Action_Stunned(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFShipCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFShipCannonWorker);

    work->objWork.state     = (StageTaskState)BossFShipCannon__State_Stunned;
    work->objWork.userTimer = 0;
    worker->flashTimer      = 0;
    worker->hitCooldown     = 0;
    worker->pitch           = 0;
    worker->barrelShift     = BOSSF_GUN_SHIFT_STUNNED;
    NNS_G3dMdlSetMdlEmi(work->objWork.obj_3d->ani.renderObj.resMdl, 0, worker->emission);

    work->colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

    ObjRect__SetBox2D(&work->colliders[0].rect, BOSSF_GUN_BOX_STUNNED);
    work->colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED | OBS_RECT_WORK_FLAG_DISABLE_DEF_RESPONSE;
    work->colliders[0].flag &= ~OBS_RECT_WORK_FLAG_NO_HIT_CHECKS;
    ObjRect__SetOnDefend(&work->colliders[0], BossFShipCannon__OnDefend);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	ldr r2, [r4, #0x124]
	ldr r0, =BossFShipCannon__State_Stunned
	mov r1, #0
	str r0, [r4, #0xf4]
	str r1, [r4, #0x2c]
	strh r1, [r2, #0x14]
	strh r1, [r2, #0x16]
	strh r1, [r2, #8]
	mov r0, #0x14000
	str r0, [r2, #4]
	ldr r0, [r4, #0x12c]
	ldrh r2, [r2, #0x2c]
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlEmi
	ldr r1, [r4, #0x270]
	mov r2, #0
	bic r1, r1, #4
	str r1, [r4, #0x270]
	add r0, r4, #0x218
	str r2, [sp]
	sub r1, r2, #0xc
	sub r2, r2, #0x54
	mov r3, #0xc
	bl ObjRect__SetBox2D
	ldr r1, [r4, #0x230]
	ldr r0, =BossFShipCannon__OnDefend
	orr r1, r1, #0x84
	bic r1, r1, #0x800
	str r1, [r4, #0x230]
	str r0, [r4, #0x23c]
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// charges, blinks and blows up if the player doesn't get in
NONMATCH_FUNC void BossFShipCannon__State_Stunned(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage             = (BossFStage *)work->objWork.parentObj;
    BossFShipCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFShipCannonWorker);

    if ((stage->flags & BOSSFSTAGE_FLAG_NO_ACTIONS) != 0)
        work->objWork.userTimer = BOSSF_STUNNED_TIME;

    if (work->objWork.userTimer == 0)
        BossFFX__CreateCharge(&work->objWork);

    BossFShipLight__HandleVisibility(&work->objWork, TRUE);

    if (work->objWork.userTimer > BOSSF_STUNNED_WARN_TIME)
    {
        if ((work->objWork.userTimer & 2) != 0)
            NNS_G3dMdlSetMdlEmi(work->objWork.obj_3d->ani.renderObj.resMdl, 1, worker->emission);
        else
            NNS_G3dMdlSetMdlEmi(work->objWork.obj_3d->ani.renderObj.resMdl, 1, BOSSF_GUN_FLASH_COLOR);
    }

    work->objWork.userTimer++;
    if (work->objWork.userTimer <= BOSSF_STUNNED_TIME)
        return;

    BossFX2D *bomb = BossFX__CreateBomb(BOSSFX2D_FLAG_NONE, work->objWork.position.x, BOSSF_STUNNED_BOMB_Y - work->objWork.position.y, work->objWork.position.z);
    if (bomb != NULL)
    {
        bomb->objWork.scale.x        = BOSSF_STUNNED_BOMB_SIZE;
        bomb->objWork.scale.y        = BOSSF_STUNNED_BOMB_SIZE;
        bomb->objWork.scale.z        = BOSSF_STUNNED_BOMB_SIZE;
        bomb->objWork.velocity.y     = BOSSF_STUNNED_BOMB_SIZE - BOSSF_STUNNED_BOMB_DROP;
        bomb->objWork.acceleration.y = BOSSF_STUNNED_BOMB_FALL;
    }

    if (work->objWork.userTimer < BOSSF_STUNNED_QUIET)
    {
        CreateScreenEffect(NULL);
        ShakeScreen(SCREENSHAKE_BIG_SHORT);
        BossF__PlaySfx(&work->objWork, BOSSF_SFX_STUNNED_EXPLOSION);
    }

    NNS_G3dMdlSetMdlEmi(work->objWork.obj_3d->ani.renderObj.resMdl, 1, worker->emission);
    BossFShipCannon__Action_Hide(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x11c]
	ldr r4, [r5, #0x124]
	ldr r0, [r0, #0x384]
	tst r0, #0x10
	movne r0, #0x168
	strne r0, [r5, #0x2c]
	ldr r0, [r5, #0x2c]
	cmp r0, #0
	bne _02173480
	mov r0, r5
	bl BossFFX__CreateCharge
_02173480:
	mov r0, r5
	mov r1, #1
	bl BossFShipLight__HandleVisibility
	ldr r0, [r5, #0x2c]
	cmp r0, #0x12c
	ble _021734C4
	tst r0, #2
	ldr r0, [r5, #0x12c]
	mov r1, #1
	beq _021734B8
	ldrh r2, [r4, #0x2c]
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlEmi
	b _021734C4
_021734B8:
	ldr r0, [r0, #0x94]
	rsb r2, r1, #0x8000
	bl NNS_G3dMdlSetMdlEmi
_021734C4:
	ldr r0, [r5, #0x2c]
	add r0, r0, #1
	str r0, [r5, #0x2c]
	cmp r0, #0x168
	ldmleia sp!, {r3, r4, r5, pc}
	ldr r0, [r5, #0x48]
	ldr r1, [r5, #0x44]
	ldr r3, [r5, #0x4c]
	rsb r2, r0, #0x20000
	mov r0, #0
	bl BossFX__CreateBomb
	cmp r0, #0
	beq _02173518
	mov r1, #0x2800
	str r1, [r0, #0x38]
	str r1, [r0, #0x3c]
	str r1, [r0, #0x40]
	sub r1, r1, #0x4c00
	str r1, [r0, #0x9c]
	mov r1, #0xd0
	str r1, [r0, #0xa8]
_02173518:
	ldr r1, [r5, #0x2c]
	ldr r0, =0x00000172
	cmp r1, r0
	bge _02173544
	mov r0, #0
	bl CreateScreenEffect
	mov r0, #4
	bl ShakeScreen
	mov r0, r5
	mov r1, #0x43
	bl BossF__PlaySfx
_02173544:
	ldr r0, [r5, #0x12c]
	ldrh r2, [r4, #0x2c]
	ldr r0, [r0, #0x94]
	mov r1, #1
	bl NNS_G3dMdlSetMdlEmi
	mov r0, r5
	bl BossFShipCannon__Action_Hide
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the player gets in
NONMATCH_FUNC void BossFShipCannon__Action_Grab(GameObjectTask *work, Player *player)
{
#ifdef NON_MATCHING
    BossFShipCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFShipCannonWorker);

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
        return;

    work->objWork.state = (StageTaskState)BossFShipCannon__State_Aim;
    work->parent        = &player->objWork;
    NNS_G3dMdlSetMdlEmi(work->objWork.obj_3d->ani.renderObj.resMdl, 1, worker->emission);

    Player__InitState(player);
    Player__Action_Launch(player);
    BossFStage__LockPlayer();
    Player__ChangeAction(player, PLAYER_ACTION_HOMING_ATTACK);
    player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    BossHelpers__Player__LockControl(player);
    player->gimmickFlag |= PLAYER_GIMMICK_DISABLE_Z_AUTO_RETURN;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
    player->objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    player->objWork.velocity.x = 0;
    player->objWork.velocity.y = 0;
    player->objWork.groundVel  = 0;

    ObjRect__SetAttackStat(&player->colliders[1], 2, OBS_RECT_HITPOWER_DEFAULT);
    player->colliders[1].onDefend = NULL;
    player->colliders[1].flag &= ~OBS_RECT_WORK_FLAG_NO_ONATTACK;

    if (player->characterID != CHARACTER_BLAZE)
        PlaySfxEx(&player->seqPlayers[PLAYER_SEQPLAYER_COMMON], AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, SND_ZONE_SEQARC_GAME_SE,
                  SND_ZONE_SEQARC_GAME_SE_SEQ_SE_SPIN);
    else
        PlaySfxEx(&player->seqPlayers[PLAYER_SEQPLAYER_COMMON], AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, SND_ZONE_SEQARC_GAME_SE,
                  SND_ZONE_SEQARC_GAME_SE_SEQ_SE_BURST);

    worker->grabPosition = player->objWork.position;

    work->colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->objWork.userTimer = 0;
    worker->chargeTime      = 0;
    worker->aimLocked       = FALSE;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r5, r1
	ldrh r1, [r5, #0]
	mov r6, r0
	ldr r4, [r6, #0x124]
	cmp r1, #1
	addne sp, sp, #8
	ldmneia sp!, {r4, r5, r6, pc}
	ldr r0, =BossFShipCannon__State_Aim
	mov r1, #1
	str r0, [r6, #0xf4]
	str r5, [r6, #0x35c]
	ldr r0, [r6, #0x12c]
	ldrh r2, [r4, #0x2c]
	ldr r0, [r0, #0x94]
	bl NNS_G3dMdlSetMdlEmi
	mov r0, r5
	bl Player__InitState
	mov r0, r5
	bl Player__Action_Launch
	bl BossFStage__LockPlayer
	mov r0, r5
	mov r1, #0x12
	bl Player__ChangeAction
	ldr r1, [r5, #0x20]
	mov r0, r5
	orr r1, r1, #4
	str r1, [r5, #0x20]
	bl BossHelpers__Player__LockControl
	ldr r0, [r5, #0x5dc]
	mov r2, #0
	orr r0, r0, #0x20000000
	str r0, [r5, #0x5dc]
	ldr r1, [r5, #0x1c]
	add r0, r5, #0x550
	orr r1, r1, #0x110
	bic r1, r1, #0x80
	bic r1, r1, #1
	str r1, [r5, #0x1c]
	ldr r3, [r5, #0x18]
	mov r1, #2
	orr r3, r3, #2
	str r3, [r5, #0x18]
	str r2, [r5, #0x98]
	str r2, [r5, #0x9c]
	str r2, [r5, #0xc8]
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	mov ip, #0
	str ip, [r5, #0x574]
	ldr r0, [r5, #0x568]
	bic r0, r0, #8
	str r0, [r5, #0x568]
	ldrb r0, [r5, #0x5d0]
	cmp r0, #1
	beq _02173670
	sub r1, ip, #1
	add r0, r5, #0x254
	str ip, [sp]
	mov r2, r1
	mov r3, r1
	add r0, r0, #0x400
	str ip, [sp, #4]
	bl PlaySfxEx
	b _02173690
_02173670:
	mov lr, #0x13
	sub r1, lr, #0x14
	add r0, r5, #0x254
	mov r2, r1
	mov r3, r1
	add r0, r0, #0x400
	stmia sp, {ip, lr}
	bl PlaySfxEx
_02173690:
	add r0, r5, #0x44
	add r3, r4, #0x20
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r6, #0x230]
	mov r0, #0
	bic r1, r1, #4
	str r1, [r6, #0x230]
	str r0, [r6, #0x2c]
	str r0, [r4, #0x18]
	strh r0, [r4, #0x1c]
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// turns the gun on the weak point with the player inside; a button fires it
NONMATCH_FUNC void BossFShipCannon__State_Aim(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage             = TaskGetWork(BossFStage__Singleton, BossFStage);
    BossFShipCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFShipCannonWorker);
    Player *player                = (Player *)work->parent;
    GameObjectTask *boss          = stage->boss;

    if (work->objWork.userTimer < BOSSF_AIM_TIMER_MAX)
        work->objWork.userTimer++;

    BossFShipLight__HandleVisibility(&work->objWork, TRUE);

    if ((player->playerFlag & PLAYER_FLAG_DISABLE_INPUT_READ) != 0)
    {
        fx32 x = work->objWork.position.x;
        if (BossF__IsLeftPart(work))
            x -= BOSSF_SEAT_X;
        else
            x += BOSSF_SEAT_X;

        player->objWork.position.x = ObjShiftSet(player->objWork.position.x, x, 1, 0, BOSSF_SEAT_STEP);
        player->objWork.position.y = ObjDiffSet(player->objWork.position.y, work->objWork.position.y, worker->grabPosition.y, 1, 0, BOSSF_SEAT_DROP_STEP);
    }
    else
    {
        NNS_SndPlayerStopSeq(worker->sndHandle, 0);
        BossFShipCannon__Action_Stunned(work);
        BossFStage__SetCameraAngle(0);
        work->objWork.userTimer = BOSSF_STUNNED_TIME;
        work->colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
        return;
    }

    if (work->objWork.userTimer < BOSSF_AIM_START)
        return;

    if (boss->objWork.state != (StageTaskState)BossF__State_Idle)
    {
        work->objWork.userTimer = BOSSF_AIM_START;
        return;
    }

    if (work->objWork.userTimer == BOSSF_AIM_SOUND_TIME)
        BossF__PlaySfx(NULL, BOSSF_SFX_LOCK_ON);

    worker->barrelShift = ObjSpdDownSet(worker->barrelShift, BOSSF_AIM_RETURN);

    VecFx32 weakPoint;
    BossFStage__GetWeakPointPosition(&weakPoint);
    worker->angle = ObjRoopMove16(worker->angle, FX_Atan2Idx(weakPoint.x - work->objWork.position.x, weakPoint.z - work->objWork.position.z), BOSSF_AIM_TURN_SPEED);
    MTX_RotY33((MtxFx33 *)work->objWork.obj_3d->ani.work.rotation.m, SinFX(worker->angle), CosFX(worker->angle));

    if (work->objWork.userTimer == BOSSF_AIM_TARGET_TIME)
    {
        worker->target = BossFFX__CreateTarget(&work->objWork);
        BossFFX__CreateTargetLock(&work->objWork);
        BossF__PlaySfx(NULL, BOSSF_SFX_LOCK_ON);
    }

    if (work->objWork.userTimer < BOSSF_AIM_TARGET_TIME)
        return;

    VecFx32 aim;
    BossFStage__GetWeakPointPosition(&aim);
    u16 pitch = FX_Atan2Idx(work->objWork.position.z - aim.z, work->objWork.position.y - aim.y);

    if (BossF__IsLeftPart(work))
        BossFStage__SetCameraAngle(worker->angle + BOSSF_AIM_CAMERA_LEFT);
    else
        BossFStage__SetCameraAngle(worker->angle + BOSSF_AIM_CAMERA_RIGHT);

    worker->pitch = ObjRoopMove16(worker->pitch, pitch, BOSSF_AIM_PITCH_SPEED);
    if (worker->aimLocked == FALSE && pitch == worker->pitch)
        worker->aimLocked = TRUE;

    if (worker->aimLocked == FALSE)
        return;

    worker->chargeTime++;

    if ((player->playerFlag & PLAYER_FLAG_DISABLE_INPUT_READ) == 0)
        return;

    if (worker->chargeTime <= BOSSF_AIM_PROMPT_TIME)
        return;

    if (worker->chargeTime == BOSSF_AIM_PROMPT_TIME + 1 && NNS_SndPlayerCountPlayingSeqBySeqArcIdx(SND_ZONE_SEQARC_GAME_SE, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_SEARCH) == 0)
        PlaySfxEx(worker->sndHandle, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, SND_ZONE_SEQARC_GAME_SE, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_SEARCH);

    if ((playerGameStatus.input.btnPress & BOSSF_AIM_BUTTONS) == 0)
        return;

    NNS_SndPlayerStopSeq(worker->sndHandle, 0);
    BossFShipCannon__Action_Fire(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0x20
	ldr r1, =BossFStage__Singleton
	mov r7, r0
	ldr r0, [r1, #0]
	ldr r4, [r7, #0x124]
	ldr r5, [r7, #0x35c]
	bl GetTaskWork_
	ldr r1, [r7, #0x2c]
	ldr r6, [r0, #0x36c]
	cmp r1, #0x100
	addlt r0, r1, #1
	strlt r0, [r7, #0x2c]
	mov r0, r7
	mov r1, #1
	bl BossFShipLight__HandleVisibility
	ldr r0, [r5, #0x5d8]
	tst r0, #0x200000
	beq _02173778
	ldr r8, [r7, #0x44]
	mov r0, r7
	bl BossF__IsLeftPart
	cmp r0, #0
	subne r8, r8, #0x5000
	mov r0, #0x40
	addeq r8, r8, #0x5000
	str r0, [sp]
	ldr r0, [r5, #0x44]
	mov r1, r8
	mov r2, #1
	mov r3, #0
	bl ObjShiftSet
	str r0, [r5, #0x44]
	mov r0, #0
	str r0, [sp]
	mov r0, #0x10
	str r0, [sp, #4]
	ldr r0, [r5, #0x48]
	ldr r1, [r7, #0x48]
	ldr r2, [r4, #0x24]
	mov r3, #1
	bl ObjDiffSet
	str r0, [r5, #0x48]
	b _021737B0
_02173778:
	ldr r0, [r4, #0x54]
	mov r1, #0
	bl NNS_SndPlayerStopSeq
	mov r0, r7
	bl BossFShipCannon__Action_Stunned
	mov r0, #0
	bl BossFStage__SetCameraAngle
	mov r0, #0x168
	str r0, [r7, #0x2c]
	ldr r0, [r7, #0x230]
	add sp, sp, #0x20
	bic r0, r0, #4
	str r0, [r7, #0x230]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
_021737B0:
	ldr r2, [r7, #0x2c]
	cmp r2, #0x20
	addlt sp, sp, #0x20
	ldmltia sp!, {r4, r5, r6, r7, r8, pc}
	ldr r1, [r6, #0xf4]
	ldr r0, =BossF__State_Idle
	cmp r1, r0
	movne r0, #0x20
	addne sp, sp, #0x20
	strne r0, [r7, #0x2c]
	ldmneia sp!, {r4, r5, r6, r7, r8, pc}
	cmp r2, #0x21
	bne _021737F0
	mov r0, #0
	mov r1, #0x128
	bl BossF__PlaySfx
_021737F0:
	ldr r0, [r4, #4]
	mov r1, #0x600
	bl ObjSpdDownSet
	str r0, [r4, #4]
	add r0, sp, #0x14
	bl BossFStage__GetWeakPointPosition
	ldr r3, [sp, #0x14]
	ldr r0, [r7, #0x44]
	ldr r2, [sp, #0x1c]
	ldr r1, [r7, #0x4c]
	sub r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	mov r1, r0
	ldrh r0, [r4, #0xa]
	mov r2, #0xc0
	bl ObjRoopMove16
	strh r0, [r4, #0xa]
	ldrh r1, [r4, #0xa]
	ldr r0, [r7, #0x12c]
	ldr r3, =FX_SinCosTable_
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	add r2, r2, #1
	mov r2, r2, lsl #1
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	add r0, r0, #0x24
	bl MTX_RotY33_
	ldr r0, [r7, #0x2c]
	cmp r0, #0x64
	bne _02173894
	mov r0, r7
	bl BossFFX__CreateTarget
	str r0, [r4, #0x5c]
	mov r0, r7
	bl BossFFX__CreateTargetLock
	mov r0, #0
	mov r1, #0x128
	bl BossF__PlaySfx
_02173894:
	ldr r0, [r7, #0x2c]
	cmp r0, #0x64
	addlt sp, sp, #0x20
	ldmltia sp!, {r4, r5, r6, r7, r8, pc}
	add r0, sp, #8
	bl BossFStage__GetWeakPointPosition
	ldr r3, [r7, #0x4c]
	ldr r0, [sp, #0x10]
	ldr r2, [r7, #0x48]
	ldr r1, [sp, #0xc]
	sub r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	mov r6, r0
	mov r0, r7
	bl BossF__IsLeftPart
	cmp r0, #0
	ldrh r0, [r4, #0xa]
	beq _021738F8
	add r0, r0, #0x3c0
	add r0, r0, #0x8000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bl BossFStage__SetCameraAngle
	b _0217390C
_021738F8:
	add r0, r0, #0x3c40
	add r0, r0, #0x4000
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bl BossFStage__SetCameraAngle
_0217390C:
	ldrh r0, [r4, #8]
	mov r1, r6
	mov r2, #0x80
	bl ObjRoopMove16
	strh r0, [r4, #8]
	ldrh r0, [r4, #0x1c]
	cmp r0, #0
	ldreqh r0, [r4, #8]
	cmpeq r6, r0
	moveq r0, #1
	streqh r0, [r4, #0x1c]
	ldrh r0, [r4, #0x1c]
	cmp r0, #0
	addeq sp, sp, #0x20
	ldmeqia sp!, {r4, r5, r6, r7, r8, pc}
	ldr r0, [r4, #0x18]
	add r0, r0, #1
	str r0, [r4, #0x18]
	ldr r0, [r5, #0x5d8]
	tst r0, #0x200000
	addeq sp, sp, #0x20
	ldmeqia sp!, {r4, r5, r6, r7, r8, pc}
	ldr r0, [r4, #0x18]
	cmp r0, #0x14
	addls sp, sp, #0x20
	ldmlsia sp!, {r4, r5, r6, r7, r8, pc}
	cmp r0, #0x15
	bne _021739B4
	ldr r1, =0x0000012F
	mov r0, #0
	bl NNS_SndPlayerCountPlayingSeqBySeqArcIdx
	cmp r0, #0
	bne _021739B4
	mov r1, #0
	ldr r0, =0x0000012F
	str r1, [sp]
	sub r1, r0, #0x130
	str r0, [sp, #4]
	ldr r0, [r4, #0x54]
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
_021739B4:
	ldr r1, =playerGameStatus
	ldr r0, =0x00000C03
	ldrh r1, [r1, #0x3a]
	tst r1, r0
	addeq sp, sp, #0x20
	ldmeqia sp!, {r4, r5, r6, r7, r8, pc}
	ldr r0, [r4, #0x54]
	mov r1, #0
	bl NNS_SndPlayerStopSeq
	mov r0, r7
	bl BossFShipCannon__Action_Fire
	add sp, sp, #0x20
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// fires the player out: a hit if the mark had closed, else a miss
NONMATCH_FUNC void BossFShipCannon__Action_Fire(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage             = TaskGetWork(BossFStage__Singleton, BossFStage);
    BossFShipCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFShipCannonWorker);
    Player *player                = (Player *)work->parent;

    stage->flags |= BOSSFSTAGE_FLAG_BGM_FADE;

    if (worker->target != NULL)
    {
        if ((worker->target->userFlag & BOSSF_TARGET_LOCKED) != 0)
        {
            PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, SND_ZONE_SEQARC_GAME_SE, BOSSF_SFX_CANNON_FIRE);
            work->objWork.userFlag |= BOSSF_TARGET_LOCKED;
            BossFFX__CreatePlayerWave(&player->objWork);
            BossFFX__CreateSparks(&player->objWork);

            if (stage->health <= BossFStage__GetHeadDamage())
                stage->flags |= BOSSF_STAGE_FLAG_LAST_SHOT;
        }
        else
        {
            PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, SND_ZONE_SEQARC_GAME_SE, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_SPINDASH);
            work->objWork.userFlag &= ~BOSSF_TARGET_LOCKED;
            stage->flags |= BOSSF_STAGE_FLAG_SHOT_MISSED;
        }
    }

    player->objWork.position.x = work->objWork.position.x + MultiplyFX(SinFX((u16)(worker->angle + FLOAT_DEG_TO_IDX(180.0))), -BOSSF_FIRE_LENGTH);
    player->objWork.position.y = work->objWork.position.y - BOSSF_FIRE_HEIGHT;
    player->objWork.position.z = work->objWork.position.z + MultiplyFX(CosFX((u16)(worker->angle + FLOAT_DEG_TO_IDX(180.0))), -BOSSF_FIRE_LENGTH);
    player->objWork.position.y += MultiplyFX(SinFX(worker->pitch), -BOSSF_FIRE_PITCH_LENGTH);

    MtxFx33 mtxY;
    MtxFx33 mtxX;
    MTX_RotY33(&mtxY, SinFX(worker->angle), CosFX(worker->angle));
    MTX_RotX33(&mtxX, SinFX((u16)-worker->pitch), CosFX((u16)-worker->pitch));
    MTX_Concat33(&mtxX, &mtxY, &mtxX);
    BossFX__CreateTitanFlashC(BOSSFX3D_FLAG_NONE, player->objWork.position.x, -player->objWork.position.y, player->objWork.position.z, (FXMatrix33 *)&mtxX);

    BossFStage__SetCameraDistance(-BOSSF_FIRE_CAMERA);
    BossFStage__SetCameraHeight(0);
    worker->barrelShift     = BOSSF_GUN_SHIFT_SHOT;
    work->objWork.state     = (StageTaskState)BossFShipCannon__State_Fire;
    work->objWork.userTimer = 0;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	sub sp, sp, #0x50
	ldr r1, =BossFStage__Singleton
	mov r6, r0
	ldr r0, [r1, #0]
	ldr r4, [r6, #0x124]
	ldr r5, [r6, #0x35c]
	bl GetTaskWork_
	mov r7, r0
	ldr r0, [r7, #0x384]
	orr r0, r0, #0x200
	str r0, [r7, #0x384]
	ldr r0, [r4, #0x5c]
	cmp r0, #0
	beq _02173AD4
	ldr r0, [r0, #0x24]
	tst r0, #8
	mov r0, #0
	beq _02173AA4
	ldr r8, =0x00000136
	sub r1, r0, #1
	stmia sp, {r0, r8}
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r1, [r6, #0x24]
	mov r0, r5
	orr r1, r1, #8
	str r1, [r6, #0x24]
	bl BossFFX__CreatePlayerWave
	mov r0, r5
	bl BossFFX__CreateSparks
	bl BossFStage__GetHeadDamage
	add r1, r7, #0x300
	ldrsh r1, [r1, #0x7c]
	cmp r1, r0
	bgt _02173AD4
	ldr r0, [r7, #0x384]
	orr r0, r0, #0x40
	str r0, [r7, #0x384]
	b _02173AD4
_02173AA4:
	mov r8, #1
	sub r1, r8, #2
	stmia sp, {r0, r8}
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	ldr r0, [r6, #0x24]
	bic r0, r0, #8
	str r0, [r6, #0x24]
	ldr r0, [r7, #0x384]
	orr r0, r0, #8
	str r0, [r7, #0x384]
_02173AD4:
	ldrh r1, [r4, #0xa]
	mov r0, #0x68000
	ldr r7, =FX_SinCosTable_
	add r1, r1, #0x8000
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r3, r1, lsl #1
	mov r1, r3, lsl #1
	ldrsh r9, [r7, r1]
	rsb r0, r0, #0
	mvn r1, #0
	umull r8, lr, r9, r0
	mla lr, r9, r1, lr
	add r3, r3, #1
	mov r3, r3, lsl #1
	mov r9, r9, asr #0x1f
	adds r8, r8, #0x800
	mla lr, r9, r0, lr
	ldrsh r3, [r7, r3]
	mov r2, #0x800
	adc lr, lr, #0
	umull r9, ip, r3, r0
	mov r8, r8, lsr #0xc
	mla ip, r3, r1, ip
	adds r9, r9, #0x800
	orr r8, r8, lr, lsl #20
	mov lr, r9, lsr #0xc
	sub r9, r2, #0x38800
	ldr r10, [r6, #0x44]
	mov r2, r3, asr #0x1f
	mla ip, r2, r0, ip
	add r8, r10, r8
	str r8, [r5, #0x44]
	ldr r2, [r6, #0x48]
	adc r0, ip, #0
	sub r2, r2, #0x32000
	str r2, [r5, #0x48]
	orr lr, lr, r0, lsl #20
	ldr r2, [r6, #0x4c]
	add r0, sp, #8
	add r2, r2, lr
	str r2, [r5, #0x4c]
	ldrh r3, [r4, #8]
	ldr r2, [r5, #0x48]
	mov r3, r3, asr #4
	mov r3, r3, lsl #2
	ldrsh r8, [r7, r3]
	umull lr, ip, r8, r9
	mla ip, r8, r1, ip
	mov r3, r8, asr #0x1f
	mla ip, r3, r9, ip
	adds r3, lr, #0x800
	adc r1, ip, #0
	mov r3, r3, lsr #0xc
	orr r3, r3, r1, lsl #20
	add r1, r2, r3
	str r1, [r5, #0x48]
	ldrh r1, [r4, #0xa]
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	add r2, r2, #1
	mov r2, r2, lsl #1
	ldrsh r1, [r7, r1]
	ldrsh r2, [r7, r2]
	bl MTX_RotY33_
	ldrh r1, [r4, #8]
	mov r3, r7
	add r0, sp, #0x2c
	rsb r1, r1, #0
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	add r2, r2, #1
	mov r2, r2, lsl #1
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	bl MTX_RotX33_
	add r0, sp, #0x2c
	add r1, sp, #8
	mov r2, r0
	bl MTX_Concat33
	add r1, sp, #0x2c
	str r1, [sp]
	ldr r2, [r5, #0x48]
	ldr r1, [r5, #0x44]
	ldr r3, [r5, #0x4c]
	mov r0, #0
	rsb r2, r2, #0
	bl BossFX__CreateTitanFlashC
	mov r0, #0x40000
	rsb r0, r0, #0
	bl BossFStage__SetCameraDistance
	mov r0, #0
	bl BossFStage__SetCameraHeight
	mov r1, #0x5000
	ldr r0, =BossFShipCannon__State_Fire
	str r1, [r4, #4]
	str r0, [r6, #0xf4]
	mov r0, #0
	str r0, [r6, #0x2c]
	add sp, sp, #0x50
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// the player flies at the weak point
NONMATCH_FUNC void BossFShipCannon__State_Fire(GameObjectTask *work)
{
#ifdef NON_MATCHING
    Player *player                = (Player *)work->parent;
    BossFShipCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFShipCannonWorker);

    BossFShipLight__HandleVisibility(&work->objWork, TRUE);

    if ((player->playerFlag & PLAYER_FLAG_DISABLE_INPUT_READ) == 0)
    {
        BossFShipCannon__Action_Stunned(work);
        BossFStage__SetCameraAngle(0);
        work->objWork.userTimer = BOSSF_STUNNED_QUIET;
        work->colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
        return;
    }

    worker->barrelShift = ObjSpdDownSet(worker->barrelShift, BOSSF_GUN_SHIFT_RETURN);

    VecFx32 up       = { 0, FLOAT_TO_FX32(1.0), 0 };
    VecFx32 forward  = { 0, 0, FLOAT_TO_FX32(16.0) };
    VecFx32 position = player->objWork.position;
    VecFx32 target;
    BossFStage__GetWeakPointPosition(&target);

    FXMatrix43 mtxLook;
    MtxFx33 mtx;
    VecMath__LookAt(&position, &target, &up, &mtxLook);
    MI_Copy36B(&mtxLook, &mtx);
    MTX_MultVec33(&forward, &mtx, &player->objWork.flow);

    work->objWork.userTimer++;
    if (work->objWork.userTimer > BOSSF_FIRE_HOLD_TIME)
        player->objWork.flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x84
	mov r5, r0
	ldr r4, [r5, #0x35c]
	mov r1, #1
	ldr r6, [r5, #0x124]
	bl BossFShipLight__HandleVisibility
	ldr r0, [r4, #0x5d8]
	tst r0, #0x200000
	bne _02173CF0
	mov r0, r5
	bl BossFShipCannon__Action_Stunned
	mov r0, #0
	bl BossFStage__SetCameraAngle
	ldr r0, =0x00000172
	add sp, sp, #0x84
	str r0, [r5, #0x2c]
	ldr r0, [r5, #0x230]
	bic r0, r0, #4
	str r0, [r5, #0x230]
	ldmia sp!, {r3, r4, r5, r6, pc}
_02173CF0:
	ldr r0, [r6, #4]
	mov r1, #0x800
	bl ObjSpdDownSet
	ldr r1, =_02179024
	str r0, [r6, #4]
	add r3, sp, #0x60
	ldmia r1, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, =_02179048
	add ip, sp, #0x54
	ldmia r0, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	add r0, r4, #0x44
	add r3, sp, #0x6c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r0, sp, #0x78
	bl BossFStage__GetWeakPointPosition
	add r0, sp, #0x6c
	add r1, sp, #0x78
	add r2, sp, #0x60
	add r3, sp, #0x24
	bl VecMath__LookAt
	add r0, sp, #0x24
	add r1, sp, #0
	bl MI_Copy36B
	add r0, sp, #0x54
	add r1, sp, #0
	add r2, r4, #0xb0
	bl MTX_MultVec33
	ldr r0, [r5, #0x2c]
	add r0, r0, #1
	str r0, [r5, #0x2c]
	cmp r0, #0x1e
	ldrgt r0, [r4, #0x18]
	bicgt r0, r0, #2
	strgt r0, [r4, #0x18]
	add sp, sp, #0x84
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}
