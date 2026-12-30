#include <stage/boss/bossF.h>
#include <stage/boss/bossFX.h>
#include <stage/boss/bossPlayerHelpers.h>
#include <stage/player/player.h>
#include <game/stage/gameSystem.h>
#include <game/stage/stageAssets.h>
#include <game/object/obj.h>
#include <game/object/objectManager.h>
#include <game/object/objData.h>
#include <game/graphics/screenShake.h>
#include <game/math/mtMath.h>
#include <game/math/vecMath.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSSF_MODEL_SCALE      0x34CC // size of every model of the fight (3.3)
#define BOSSF_PRIORITY_BLAST   (TASK_PRIORITY_UPDATE_LIST_START + 0x1500)
#define BOSSF_ITEM_ARM         0x13A
#define BOSSF_ITEM_BODY_CANNON 0x13B

#define BOSSF_ITEM_SHIP_CANNON 0x13C

#define BOSSF_SFX_TAKE_OFF     0x6B
#define BOSSF_SFX_LAND         0x50
#define BOSSF_SFX_BOMB_READY   0xB9
#define BOSSF_SFX_EXPLOSION    0xC2
#define BOSSF_SFX_PUNCHED      0xCF
#define BOSSF_SFX_DROP_BOMB    0x123
#define BOSSF_SFX_THROUGH_DECK 0x129

// the arms
#define BOSSF_ARM_BOX              -0x28, -0x3C, -0x1E, 0x28, 0x28, 0x1E // left, top, back, right, bottom, front
#define BOSSF_HITSTOP              0x8000
#define BOSSF_PUSH_SPEED           0x4000 // the player, off an arm it hit
#define BOSSF_PUSHED_TIME          0x18   // frames the player may go over its top speed
#define BOSSF_ARM_FLY_SPEED        0x18000
#define BOSSF_ARM_GONE_Y           0x190000 // above this the arm that flew up is off the screen
#define BOSSF_ARM_DIVE_Y           -0x64000
#define BOSSF_ARM_DIVE_Z           -0x5DC000
#define BOSSF_ARM_DIVE_TIME        0x37 // frames nose down before it levels out
#define BOSSF_ARM_DIVE_LEVEL_SPEED 0x200
#define BOSSF_ARM_HOMING_X         0x280, 0x100, 0x3000, 0x3000 // steps, top speed and arrival of BossHelpers__Math__Func_20392BC
#define BOSSF_ARM_HOMING_Y         0x1000, 0x1000, 0x3000, 0x4000
#define BOSSF_ARM_DECK_Z           -0x96000 // where it breaks through the deck
#define BOSSF_DECK_SHAKE           0x8000, 0x3000, 0x1C7 // power, angle speed, deceleration
#define BOSSF_ARM_PASSED_Z         0x1F4000
#define BOSSF_ARM_RETURN_DISTANCE  0x110000
#define BOSSF_ARM_RETURN_STEP      0xC000

// the cannons of the body
#define BOSSF_RECOIL_EASE           3, 0, 0x100 // shift, biggest and smallest step of ObjShiftSet
#define BOSSF_AIM_EASE              2, 0, 0x40
#define BOSSF_MUZZLE_LENGTH         0x90000
#define BOSSF_FLASH_SCALE           0x1200
#define BOSSF_SHOT_SHAKE            0xC000
#define BOSSF_SHOT_HITSTOP          0xA000
#define BOSSF_SHOT_RECOIL           0x3C000
#define BOSSF_CANNON_TURN_SPEED     0x400
#define BOSSF_CANNON_SPEED          0x10000
#define BOSSF_CANNON_BRAKE          0x200
#define BOSSF_BOMB_RECOIL           0x20000
#define BOSSF_BOMB_WARN_TIME        0xA // frames after which the line blinks before a bomb
#define BOSSF_LAND_SHAKE            0x10000
#define BOSSF_BOMBING_SPEED         0xC000
#define BOSSF_BOMBING_SPEED_LATE    0x10000
#define BOSSF_BOMBING_TURN          0x600
#define BOSSF_BOMBING_TURN_LATE     0x800
#define BOSSF_BOMBING_MARGIN        0xA0000 // it goes away when this near an end
#define BOSSF_BOMBING_LEFT_END      0x18000
#define BOSSF_BOMBING_LEFT_END_OUT  0x78000 // the ends while the ship cannon of that side is out
#define BOSSF_BOMBING_RIGHT_END     0x2D8000
#define BOSSF_BOMBING_RIGHT_END_OUT 0x278000
// where a flying cannon starts: the side of the screen, then which cannon it is
#define BOSSF_BOMBING_START_LEFT_L      0x30000
#define BOSSF_BOMBING_START_LEFT_L_OUT  0xA8000
#define BOSSF_BOMBING_START_LEFT_R      0x80000
#define BOSSF_BOMBING_START_LEFT_R_OUT  0xF8000
#define BOSSF_BOMBING_START_RIGHT_L     0x2C0000
#define BOSSF_BOMBING_START_RIGHT_L_OUT 0x248000
#define BOSSF_BOMBING_START_RIGHT_R     0x270000
#define BOSSF_BOMBING_START_RIGHT_R_OUT 0x1F8000

// the explosions of a bomb
#define BOSSF_BLAST_OBJ_TYPE     6 //? past STAGE_OBJ_TYPE_EFFECT, no name for it yet
#define BOSSF_BLAST_HEIGHT       0xB4
#define BOSSF_BLAST_HALF_WIDTH_A 0x18 // the box that hurts
#define BOSSF_BLAST_HALF_WIDTH_B 0x20
#define BOSSF_BLAST_SMOKE_SCALE  0xE00

// orders the body gives to its arms and cannons, bits of BossFWorker.flags
#define BOSSF_CMD_ARM_L_HIT      (1 << 0) // the left arm can hurt and be hurt
#define BOSSF_CMD_ARM_R_HIT      (1 << 1)
#define BOSSF_CMD_ARM_NO_HIT     (1 << 2) // the arm that hits touches nothing at all
#define BOSSF_CMD_ARM_ONLY_HURT  (1 << 3) // the arm that hits has only its first box, the one that hurts it or the player
#define BOSSF_CMD_CANNON_L_AIM   (1 << 9) // the left cannon aims; it fires when this is taken back
#define BOSSF_CMD_CANNON_R_AIM   (1 << 10)
#define BOSSF_CMD_CANNON_WARN    (1 << 11) // the aiming line of the cannons blinks
#define BOSSF_CMD_CANNON_L_FLY   (1 << 13) // the left cannon leaves the body
#define BOSSF_CMD_CANNON_R_FLY   (1 << 14)
#define BOSSF_CMD_ARM_L_FLY      (1 << 15) // the left arm leaves the body
#define BOSSF_CMD_ARM_R_FLY      (1 << 16)

// userFlag of an arm or of a cannon of the body
#define BOSSF_PART_DETACHED      (1 << 0) // away from the body: shown whatever the body does
#define BOSSF_PART_FOLLOW_ANIM   (1 << 1) // plays the body's animation
#define BOSSF_PART_PALETTE_ON    (1 << 2) // its palettes are the flashing ones

#define BOSSF_ARM_HURT_TIME      8  // frames an arm can't be hit again
#define BOSSF_ARM_ANIM_FLY       0x22
#define BOSSF_SPARK_COLOR        0x47C  // the line a cannon aims with
#define BOSSF_SPARK_COLOR_WARN   0x7FFF // and its other colour while it blinks
#define BOSSF_SPARK_POLYGON_ID   0x14
#define BOSSF_SPARK_LENGTH       0x800000
#define BOSSF_CANNON_AIM_END     10 // frames after the shot the cannon stays out
#define BOSSF_CANNON_FLY_HEIGHT  0x1C2000
#define BOSSF_CANNON_TOP         0x3E8000 // height the flying cannons come and go by
#define BOSSF_CANNON_BOMB_TIME   0x18     // frames from one bomb of a flying cannon to the next
#define BOSSF_CANNON_FLOOR       0x740000

// --------------------
// FUNCTIONS
// --------------------

// takes from the body what an arm or a cannon shows, and runs its palettes
NONMATCH_FUNC void BossFArm__In_Default(void)
{
#ifdef NON_MATCHING
    GameObjectTask *work          = TaskGetWorkCurrent(GameObjectTask);
    StageTask *body               = work->objWork.parentObj;
    BossFWorker *bodyWorker = GetStageTaskWorker(body, BossFWorker);

    if ((work->objWork.userFlag & BOSSF_PART_DETACHED) == 0)
    {
        work->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        work->objWork.displayFlag |= body->displayFlag & DISPLAY_FLAG_DISABLE_DRAW;
    }

    if ((work->objWork.userFlag & BOSSF_PART_FOLLOW_ANIM) != 0)
    {
        work->objWork.obj_3d->ani.speedMultiplier = body->obj_3d->ani.speedMultiplier;
        work->objWork.obj_3d->ani.ratioMultiplier = body->obj_3d->ani.ratioMultiplier;

        if (work->objWork.obj_3d->animID != body->obj_3d->animID)
            StageTask__SetAnimation(&work->objWork, body->obj_3d->animID);

        work->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
        work->objWork.displayFlag |= body->displayFlag & DISPLAY_FLAG_DISABLE_LOOPING;
        work->objWork.obj_3d->ani.animFlags[0] &= ~ANIMATORMDL_FLAG_BLEND_ANIMATIONS;
        work->objWork.obj_3d->ani.animFlags[0] |= body->obj_3d->ani.animFlags[0] & ANIMATORMDL_FLAG_BLEND_ANIMATIONS;

        if (work->objWork.hitstopTimer == 0 && body->hitstopTimer != 0)
        {
            work->objWork.hitstopTimer = body->hitstopTimer;
            fx32 step                  = StageTask__AdvanceBySpeed(FLOAT_TO_FX32(1.0));
            work->objWork.hitstopTimer += step;
        }
    }

    if (work->parent != NULL && (work->parent->flag & STAGE_TASK_FLAG_DESTROYED) != 0)
        work->parent = NULL;

    if (work->mapObject->id == BOSSF_ITEM_ARM)
    {
        BossFArmWorker *worker = GetStageTaskWorker(&work->objWork, BossFArmWorker);

        if (worker->hurtTimer != 0)
            worker->hurtTimer--;

        if (bodyWorker->paletteTimer != 0)
        {
            if ((work->objWork.userFlag & BOSSF_PART_PALETTE_ON) == 0)
            {
                BossHelpers__SetPaletteAnimations(worker->aniPalette, BOSSF_ARM_PALETTES, 1, TRUE);
                work->objWork.userFlag |= BOSSF_PART_PALETTE_ON;
            }
        }
        else if ((work->objWork.userFlag & BOSSF_PART_PALETTE_ON) != 0)
        {
            BossHelpers__SetPaletteAnimations(worker->aniPalette, BOSSF_ARM_PALETTES, 0, FALSE);
            work->objWork.userFlag &= ~BOSSF_PART_PALETTE_ON;
        }

        for (u16 i = 0; i < BOSSF_ARM_PALETTES; i++)
        {
            AnimatePalette(&worker->aniPalette[i]);
            DrawAnimatedPalette(&worker->aniPalette[i]);
        }
    }

    // only the left cannon has palettes; both use them
    if (work->mapObject->id == BOSSF_ITEM_BODY_CANNON)
    {
        BossFBodyCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFBodyCannonWorker);

        if (BossF__IsLeftPart(work))
        {
            if (bodyWorker->paletteTimer != 0)
            {
                if ((work->objWork.userFlag & BOSSF_PART_PALETTE_ON) == 0)
                {
                    BossHelpers__SetPaletteAnimations(worker->aniPalette, BOSSF_CANNON_PALETTES, 1, TRUE);
                    work->objWork.userFlag |= BOSSF_PART_PALETTE_ON;
                }
            }
            else if ((work->objWork.userFlag & BOSSF_PART_PALETTE_ON) != 0)
            {
                BossHelpers__SetPaletteAnimations(worker->aniPalette, BOSSF_CANNON_PALETTES, 0, FALSE);
                work->objWork.userFlag &= ~BOSSF_PART_PALETTE_ON;
            }

            for (u16 i = 0; i < BOSSF_CANNON_PALETTES; i++)
            {
                AnimatePalette(&worker->aniPalette[i]);
                DrawAnimatedPalette(&worker->aniPalette[i]);
            }
        }
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r5, [r4, #0x11c]
	ldr r0, [r4, #0x24]
	ldr r6, [r5, #0x124]
	tst r0, #1
	bne _021701F8
	ldr r0, [r4, #0x20]
	bic r1, r0, #0x20
	str r1, [r4, #0x20]
	ldr r0, [r5, #0x20]
	and r0, r0, #0x20
	orr r0, r1, r0
	str r0, [r4, #0x20]
_021701F8:
	ldr r0, [r4, #0x24]
	tst r0, #2
	beq _021702E4
	ldr r0, [r5, #0x12c]
	ldr r1, [r4, #0x12c]
	ldr r2, [r0, #0x118]
	mov r0, #0
	str r2, [r1, #0x118]
	ldr r1, [r5, #0x12c]
	ldr r2, [r4, #0x12c]
	add r1, r1, #0x100
	ldrsh r3, [r1, #0x30]
	add r1, r2, #0x100
	strh r3, [r1, #0x30]
	ldr r1, [r5, #0x12c]
	ldr r2, [r4, #0x12c]
	add r1, r1, #0x100
	add r2, r2, #0x100
	ldrh r1, [r1, #0x74]
	ldrh r2, [r2, #0x74]
	cmp r2, r1
	movne r0, #1
	cmp r0, #0
	beq _02170260
	mov r0, r4
	bl StageTask__SetAnimation
_02170260:
	ldr r0, [r4, #0x20]
	bic r1, r0, #4
	str r1, [r4, #0x20]
	ldr r0, [r5, #0x20]
	and r0, r0, #4
	orr r0, r1, r0
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x12c]
	add r0, r0, #0x100
	ldrh r1, [r0, #0xc]
	bic r1, r1, #4
	strh r1, [r0, #0xc]
	ldr r0, [r5, #0x12c]
	ldr r1, [r4, #0x12c]
	add r0, r0, #0x100
	add r1, r1, #0x100
	ldrh r0, [r0, #0xc]
	ldrh r2, [r1, #0xc]
	and r0, r0, #4
	orr r0, r2, r0
	strh r0, [r1, #0xc]
	ldr r0, [r4, #8]
	cmp r0, #0
	bne _021702E4
	ldr r0, [r5, #8]
	cmp r0, #0
	beq _021702E4
	str r0, [r4, #8]
	mov r0, #0x1000
	bl StageTask__AdvanceBySpeed
	ldr r1, [r4, #8]
	add r0, r1, r0
	str r0, [r4, #8]
_021702E4:
	ldr r0, [r4, #0x35c]
	cmp r0, #0
	beq _02170300
	ldr r0, [r0, #0x18]
	tst r0, #4
	movne r0, #0
	strne r0, [r4, #0x35c]
_02170300:
	ldr r1, [r4, #0x340]
	ldr r0, =0x0000013A
	ldrh r1, [r1, #2]
	cmp r1, r0
	bne _021703C0
	ldr r5, [r4, #0x124]
	ldrsh r0, [r5, #6]
	cmp r0, #0
	subne r0, r0, #1
	strneh r0, [r5, #6]
	add r0, r6, #0x100
	ldrh r0, [r0, #0xb4]
	cmp r0, #0
	ldr r0, [r4, #0x24]
	beq _02170368
	tst r0, #4
	bne _02170390
	mov r2, #1
	mov r3, r2
	add r0, r5, #0xc
	mov r1, #3
	bl BossHelpers__SetPaletteAnimations
	ldr r0, [r4, #0x24]
	orr r0, r0, #4
	str r0, [r4, #0x24]
	b _02170390
_02170368:
	tst r0, #4
	beq _02170390
	mov r2, #0
	mov r3, r2
	add r0, r5, #0xc
	mov r1, #3
	bl BossHelpers__SetPaletteAnimations
	ldr r0, [r4, #0x24]
	bic r0, r0, #4
	str r0, [r4, #0x24]
_02170390:
	mov r7, #0
	add r5, r5, #0xc
_02170398:
	add r8, r5, r7, lsl #5
	mov r0, r8
	bl AnimatePalette
	mov r0, r8
	bl DrawAnimatedPalette
	add r0, r7, #1
	mov r0, r0, lsl #0x10
	mov r7, r0, lsr #0x10
	cmp r7, #3
	blo _02170398
_021703C0:
	ldr r1, [r4, #0x340]
	ldr r0, =0x0000013B
	ldrh r1, [r1, #2]
	cmp r1, r0
	ldmneia sp!, {r4, r5, r6, r7, r8, pc}
	ldr r5, [r4, #0x124]
	mov r0, r4
	bl BossF__IsLeftPart
	cmp r0, #0
	ldmeqia sp!, {r4, r5, r6, r7, r8, pc}
	add r0, r6, #0x100
	ldrh r0, [r0, #0xb4]
	cmp r0, #0
	ldr r0, [r4, #0x24]
	beq _02170428
	tst r0, #4
	bne _02170450
	mov r2, #1
	mov r0, r5
	mov r3, r2
	mov r1, #2
	bl BossHelpers__SetPaletteAnimations
	ldr r0, [r4, #0x24]
	orr r0, r0, #4
	str r0, [r4, #0x24]
	b _02170450
_02170428:
	tst r0, #4
	beq _02170450
	mov r2, #0
	mov r0, r5
	mov r3, r2
	mov r1, #2
	bl BossHelpers__SetPaletteAnimations
	ldr r0, [r4, #0x24]
	bic r0, r0, #4
	str r0, [r4, #0x24]
_02170450:
	mov r6, #0
_02170454:
	add r4, r5, r6, lsl #5
	mov r0, r4
	bl AnimatePalette
	mov r0, r4
	bl DrawAnimatedPalette
	add r0, r6, #1
	mov r0, r0, lsl #0x10
	mov r6, r0, lsr #0x10
	cmp r6, #2
	blo _02170454
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// keeps the matrix of the wrist when the model draws it
NONMATCH_FUNC void BossFArm__RenderCallback(NNSG3dRS *context, void *userData)
{
#ifdef NON_MATCHING
    StageTask *work        = &TaskGetWorkCurrent(GameObjectTask)->objWork;
    BossFArmWorker *worker = GetStageTaskWorker(work, BossFArmWorker);

    if (worker->jointID == NNS_G3dRSGetCurrentNodeDescID(context))
        NNS_G3dGeStoreMtx(worker->matrixID);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	bl GetCurrentTaskWork_
	ldr r1, [r4, #8]
	ldr r2, [r0, #0x124]
	tst r1, #0x10
	ldrneb r1, [r4, #0xae]
	ldr r0, [r2, #0]
	mvneq r1, #0
	cmp r0, r1
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, pc}
	ldrh r3, [r2, #4]
	add r1, sp, #0
	mov r0, #0x13
	mov r2, #1
	str r3, [sp]
	bl NNS_G3dGeBufferOP_N
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// draws the arm and puts its two boxes at the wrist
NONMATCH_FUNC void BossFArm__Draw(void)
{
#ifdef NON_MATCHING
    GameObjectTask *work   = TaskGetWorkCurrent(GameObjectTask);
    BossFArmWorker *worker = GetStageTaskWorker(&work->objWork, BossFArmWorker);

    StageTask__Draw(&work->objWork);
    BossHelpers__Model__SetMatrixMode(worker->matrixID, &worker->wristMatrix);

    work->colliders[1].rect.pos.x = worker->wristMatrix.m[3][0] >> 12;
    work->colliders[1].rect.pos.y = -worker->wristMatrix.m[3][1] >> 12;
    work->colliders[1].rect.pos.z = worker->wristMatrix.m[3][2] >> 12;
    work->colliders[0].rect.pos.x = worker->wristMatrix.m[3][0] >> 12;
    work->colliders[0].rect.pos.y = -worker->wristMatrix.m[3][1] >> 12;
    work->colliders[0].rect.pos.z = worker->wristMatrix.m[3][2] >> 12;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r5, [r4, #0x124]
	bl StageTask__Draw
	ldrh r0, [r5, #4]
	add r1, r5, #0x6c
	bl BossHelpers__Model__SetMatrixMode
	ldr r0, [r5, #0x90]
	mov r0, r0, asr #0xc
	str r0, [r4, #0x264]
	ldr r0, [r5, #0x94]
	rsb r0, r0, #0
	mov r0, r0, asr #0xc
	str r0, [r4, #0x268]
	ldr r0, [r5, #0x98]
	mov r0, r0, asr #0xc
	str r0, [r4, #0x26c]
	ldr r0, [r5, #0x90]
	mov r0, r0, asr #0xc
	str r0, [r4, #0x224]
	ldr r0, [r5, #0x94]
	rsb r0, r0, #0
	mov r0, r0, asr #0xc
	str r0, [r4, #0x228]
	ldr r0, [r5, #0x98]
	mov r0, r0, asr #0xc
	str r0, [r4, #0x22c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the player touches the arm: an attack of the right kind hurts the body, anything else is only pushed away
NONMATCH_FUNC void BossFArm__OnDefend(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Player *player         = (Player *)rect1->parent;
    GameObjectTask *arm    = (GameObjectTask *)rect2->parent;
    BossFArmWorker *worker = GetStageTaskWorker(&arm->objWork, BossFArmWorker);

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
        return;

    if ((rect1->hitFlag & OBS_RECT_WORK_ATTR_NORMAL) != 0)
    {
        if (worker->hurtTimer != 0)
        {
            ObjRect__FuncNoHit(rect1, rect2);
            return;
        }

        worker->hurtTimer = BOSSF_ARM_HURT_TIME;
        Player__Action_DestroyAttackRecoil(player);
        BossFStage__LockPlayer();

        fx32 recoil = BOSSF_PUSH_SPEED;
        if (player->objWork.position.x < rect2->rect.pos.x << 12)
            recoil -= 2 * BOSSF_PUSH_SPEED;

        if (BossHelpers__Player__IsAlive(player))
        {
            if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) != 0)
                player->objWork.velocity.x = recoil;
            else
                player->objWork.groundVel = recoil;
            player->overSpeedLimitTimer = BOSSF_PUSHED_TIME;
        }

        fx32 x = ObjRect__HitCenterX(rect2, rect1);
        fx32 y = ObjRect__HitCenterY(rect2, rect1);
        BossFX__CreateHitB(BOSSFX3D_FLAG_SETUP_RESOURCE, x, -y, player->objWork.position.z);

        arm->objWork.shakeTimer      = BOSSF_HITSTOP;
        player->objWork.shakeTimer   = BOSSF_HITSTOP;
        player->objWork.hitstopTimer = BOSSF_HITSTOP;
        BossF__PlaySfx(NULL, BOSSF_SFX_PUNCHED);
        BossF__KnockArmAway(arm->objWork.parentObj, (player->objWork.move.x >> 5) - (recoil >> 5));
    }
    else
    {
        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL;
    }

    if (player->objWork.position.x > rect2->rect.pos.x << 12)
    {
        player->objWork.flow.x = ((rect2->rect.pos.x + rect2->rect.right) << 12) - (player->objWork.position.x + (rect1->rect.left << 12));
        if (player->objWork.flow.x < 0)
            player->objWork.flow.x = 0;
    }
    else
    {
        player->objWork.flow.x = ((rect2->rect.pos.x + rect2->rect.left) << 12) - (player->objWork.position.x + (rect1->rect.right << 12));
        if (player->objWork.flow.x > 0)
            player->objWork.flow.x = 0;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	mov r8, r0
	ldr r5, [r8, #0x1c]
	mov r7, r1
	ldr r4, [r7, #0x1c]
	ldrh r2, [r5, #0]
	ldr r3, [r4, #0x124]
	cmp r2, #1
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldrh r2, [r8, #0x30]
	tst r2, #2
	beq _0217064C
	ldrsh r2, [r3, #6]
	cmp r2, #0
	beq _02170594
	bl ObjRect__FuncNoHit
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_02170594:
	mov r1, #8
	mov r0, r5
	strh r1, [r3, #6]
	bl Player__Action_DestroyAttackRecoil
	bl BossFStage__LockPlayer
	ldr r1, [r5, #0x44]
	ldr r0, [r7, #0xc]
	mov r6, #0x4000
	cmp r1, r0, lsl #12
	mov r0, r5
	sublt r6, r6, #0x8000
	bl BossHelpers__Player__IsAlive
	cmp r0, #0
	beq _021705E8
	ldr r0, [r5, #0x1c]
	mov r1, #0x18
	tst r0, #0x10
	strne r6, [r5, #0x98]
	streq r6, [r5, #0xc8]
	add r0, r5, #0x500
	strh r1, [r0, #0xfa]
_021705E8:
	mov r0, r7
	mov r1, r8
	bl ObjRect__HitCenterX
	mov r9, r0
	mov r0, r7
	mov r1, r8
	bl ObjRect__HitCenterY
	rsb r2, r0, #0
	ldr r3, [r5, #0x4c]
	mov r1, r9
	mov r0, #1
	bl BossFX__CreateHitB
	mov r0, #0x8000
	str r0, [r4, #4]
	str r0, [r5, #4]
	str r0, [r5, #8]
	mov r0, #0
	mov r1, #0xcf
	bl BossF__PlaySfx
	ldr r2, [r5, #0xbc]
	mov r1, r6, asr #5
	ldr r0, [r4, #0x11c]
	rsb r1, r1, r2, asr #5
	bl BossF__KnockArmAway
	b _02170658
_0217064C:
	ldr r0, [r5, #0x1c]
	orr r0, r0, #4
	str r0, [r5, #0x1c]
_02170658:
	ldr r3, [r7, #0xc]
	ldr r2, [r5, #0x44]
	cmp r2, r3, lsl #12
	ble _0217068C
	ldrsh r1, [r7, #6]
	ldrsh r0, [r8, #0]
	add r1, r3, r1
	add r0, r2, r0, lsl #12
	rsbs r0, r0, r1, lsl #12
	str r0, [r5, #0xb0]
	movmi r0, #0
	strmi r0, [r5, #0xb0]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_0217068C:
	ldrsh r1, [r7, #0]
	ldrsh r0, [r8, #6]
	add r1, r3, r1
	add r0, r2, r0, lsl #12
	rsb r0, r0, r1, lsl #12
	str r0, [r5, #0xb0]
	cmp r0, #0
	movgt r0, #0
	strgt r0, [r5, #0xb0]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// the arm's attack reaches the player or an enemy
NONMATCH_FUNC void BossFArm__OnHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    StageTask *target = rect2->parent;
    StageTask *work   = rect1->parent;

    if (target->objType != STAGE_OBJ_TYPE_ENEMY && work->objType != STAGE_OBJ_TYPE_OBJECT)
        return;

    if (((GameObjectTask *)target)->mapObject->id == BOSSF_ITEM_SHIP_CANNON)
    {
        rect1->flag |= OBS_RECT_WORK_FLAG_NO_HIT_CHECKS;
        return;
    }

    ObjRect__FuncNoHit(rect1, rect2);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr ip, [r1, #0x1c]
	ldr r3, [r0, #0x1c]
	ldrh r2, [ip]
	cmp r2, #2
	ldrneh r2, [r3, #0]
	cmpne r2, #3
	ldmneia sp!, {r3, pc}
	ldr r2, [ip, #0x340]
	ldrh r2, [r2, #2]
	cmp r2, #0x13c
	bne _021706F4
	ldr r1, [r0, #0x18]
	orr r1, r1, #0x800
	str r1, [r0, #0x18]
	ldmia sp!, {r3, pc}
_021706F4:
	bl ObjRect__FuncNoHit
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// an arm goes back to its place on the body
NONMATCH_FUNC void BossFArm__Action_Attached(GameObjectTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(&work->objWork, BossFArm__State_Attached);
#else
    // clang-format off
	ldr r1, =BossFArm__State_Attached
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// an arm on the body: it goes where the body holds it, with the boxes the body orders
NONMATCH_FUNC void BossFArm__State_Attached(GameObjectTask *work)
{
#ifdef NON_MATCHING
    StageTask *body               = work->objWork.parentObj;
    BossFWorker *bodyWorker = GetStageTaskWorker(body, BossFWorker);

    MtxFx43 *matrix = BossF__IsLeftPart(work) ? &bodyWorker->armMatrix[0] : &bodyWorker->armMatrix[1];

    work->objWork.position.x = matrix->m[3][0];
    work->objWork.position.y = -matrix->m[3][1];
    work->objWork.position.z = matrix->m[3][2];

    work->objWork.obj_3d->ani.work.scale.x = BOSSF_MODEL_SCALE;
    work->objWork.obj_3d->ani.work.scale.y = BOSSF_MODEL_SCALE;
    work->objWork.obj_3d->ani.work.scale.z = BOSSF_MODEL_SCALE;
    work->objWork.obj_3d->ani.work.rotation = body->obj_3d->ani.work.rotation; // turned as the body is

    if ((BossF__IsLeftPart(work) && (bodyWorker->flags & BOSSF_CMD_ARM_L_HIT) != 0)
        || (!BossF__IsLeftPart(work) && (bodyWorker->flags & BOSSF_CMD_ARM_R_HIT) != 0))
    {
        // the test is of the negated flags, so it never holds
        if ((!work->colliders[1].flag & OBS_RECT_WORK_FLAG_ENABLED) != 0)
            work->colliders[1].flag &= ~OBS_RECT_WORK_FLAG_SYS_HAD_DEF_THIS_FRAME;

        if ((bodyWorker->flags & BOSSF_CMD_ARM_ONLY_HURT) != 0)
        {
            if ((work->colliders[0].flag & OBS_RECT_WORK_FLAG_ENABLED) == 0)
            {
                work->colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
                work->colliders[0].flag &= ~OBS_RECT_WORK_FLAG_NO_HIT_CHECKS;
            }
        }
        else if ((bodyWorker->flags & BOSSF_CMD_ARM_NO_HIT) != 0)
        {
            ObjRect__SetAttackStat(&work->colliders[1], 0, 0);
            ObjRect__SetDefenceStat(&work->colliders[1], 0, 0);
            work->colliders[1].flag &= ~OBS_RECT_WORK_FLAG_NO_HIT_CHECKS;
            ObjRect__SetBox3D(&work->colliders[1].rect, BOSSF_ARM_BOX);
            work->colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
        }
        else
        {
            ObjRect__SetAttackStat(&work->colliders[1], OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_HITPOWER_DEFAULT);
            ObjRect__SetDefenceStat(&work->colliders[1], OBS_RECT_ATTR_NO_HIT(0), OBS_RECT_DEFPOWER_DEFAULT);
            work->colliders[1].flag &= ~OBS_RECT_WORK_FLAG_NO_HIT_CHECKS;
            ObjRect__SetBox3D(&work->colliders[1].rect, BOSSF_ARM_BOX);

            if ((work->colliders[0].flag & OBS_RECT_WORK_FLAG_ENABLED) == 0)
            {
                work->colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
                work->colliders[0].flag &= ~OBS_RECT_WORK_FLAG_NO_HIT_CHECKS;
            }
        }
    }
    else
    {
        work->colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
        work->colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    }

    if (BossF__IsLeftPart(work))
    {
        if ((bodyWorker->flags & BOSSF_CMD_ARM_L_FLY) != 0)
            BossFArm__Action_Launch(work);
    }
    else if ((bodyWorker->flags & BOSSF_CMD_ARM_R_FLY) != 0)
    {
        BossFArm__Action_Launch(work);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r6, r0
	ldr r4, [r6, #0x11c]
	ldr r5, [r4, #0x124]
	bl BossF__IsLeftPart
	cmp r0, #0
	addne r0, r5, #0x248
	addeq r0, r5, #0x278
	ldr r1, [r0, #0x28]
	ldr r2, [r0, #0x2c]
	ldr r0, [r0, #0x24]
	rsb r1, r1, #0
	str r0, [r6, #0x44]
	str r1, [r6, #0x48]
	str r2, [r6, #0x4c]
	ldr r1, [r6, #0x12c]
	ldr r0, =0x000034CC
	str r0, [r1, #0x18]
	str r0, [r1, #0x1c]
	str r0, [r1, #0x20]
	ldr r0, [r4, #0x12c]
	ldr r1, [r6, #0x12c]
	add ip, r0, #0x24
	add r4, r1, #0x24
	ldmia ip!, {r0, r1, r2, r3}
	stmia r4!, {r0, r1, r2, r3}
	ldmia ip!, {r0, r1, r2, r3}
	stmia r4!, {r0, r1, r2, r3}
	ldr r1, [ip]
	mov r0, r6
	str r1, [r4]
	bl BossF__IsLeftPart
	cmp r0, #0
	beq _021707A4
	ldr r0, [r5, #0x20]
	tst r0, #1
	bne _021707C0
_021707A4:
	mov r0, r6
	bl BossF__IsLeftPart
	cmp r0, #0
	bne _021708DC
	ldr r0, [r5, #0x20]
	tst r0, #2
	beq _021708DC
_021707C0:
	ldr r0, [r6, #0x270]
	cmp r0, #0
	moveq r0, #1
	movne r0, #0
	tst r0, #4
	ldrne r0, [r6, #0x270]
	bicne r0, r0, #0x200
	strne r0, [r6, #0x270]
	ldr r0, [r5, #0x20]
	tst r0, #8
	beq _02170808
	ldr r0, [r6, #0x230]
	tst r0, #4
	bne _021708F4
	orr r0, r0, #4
	bic r0, r0, #0x800
	str r0, [r6, #0x230]
	b _021708F4
_02170808:
	tst r0, #4
	beq _02170870
	mov r1, #0
	mov r2, r1
	add r0, r6, #0x258
	bl ObjRect__SetAttackStat
	mov r1, #0
	mov r2, r1
	add r0, r6, #0x258
	bl ObjRect__SetDefenceStat
	ldr r1, [r6, #0x270]
	mov r3, #0x1e
	bic r1, r1, #0x800
	str r1, [r6, #0x270]
	mov r0, #0x28
	str r0, [sp]
	stmib sp, {r0, r3}
	add r0, r6, #0x258
	sub r1, r3, #0x46
	sub r2, r3, #0x5a
	sub r3, r3, #0x3c
	bl ObjRect__SetBox3D
	ldr r0, [r6, #0x230]
	bic r0, r0, #4
	str r0, [r6, #0x230]
	b _021708F4
_02170870:
	add r0, r6, #0x258
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	ldr r1, =0x0000FFFF
	add r0, r6, #0x258
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	ldr r1, [r6, #0x270]
	mov r3, #0x1e
	bic r1, r1, #0x800
	str r1, [r6, #0x270]
	mov r0, #0x28
	str r0, [sp]
	stmib sp, {r0, r3}
	add r0, r6, #0x258
	sub r1, r3, #0x46
	sub r2, r3, #0x5a
	sub r3, r3, #0x3c
	bl ObjRect__SetBox3D
	ldr r0, [r6, #0x230]
	tst r0, #4
	bne _021708F4
	orr r0, r0, #4
	bic r0, r0, #0x800
	str r0, [r6, #0x230]
	b _021708F4
_021708DC:
	ldr r0, [r6, #0x270]
	bic r0, r0, #4
	str r0, [r6, #0x270]
	ldr r0, [r6, #0x230]
	bic r0, r0, #4
	str r0, [r6, #0x230]
_021708F4:
	mov r0, r6
	bl BossF__IsLeftPart
	cmp r0, #0
	ldr r0, [r5, #0x20]
	beq _02170924
	tst r0, #0x8000
	addeq sp, sp, #0xc
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	mov r0, r6
	bl BossFArm__Action_Launch
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
_02170924:
	tst r0, #0x10000
	addeq sp, sp, #0xc
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	mov r0, r6
	bl BossFArm__Action_Launch
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// an arm leaves the body, fist first and upwards
NONMATCH_FUNC void BossFArm__Action_Launch(GameObjectTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(&work->objWork, BossFArm__State_Launch);
    work->objWork.userTimer = 0;
    work->objWork.userWork  = 0;
    work->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
    work->objWork.userFlag |= BOSSF_PART_DETACHED;
    work->objWork.userFlag &= ~BOSSF_PART_FOLLOW_ANIM;
    StageTask__SetAnimation(&work->objWork, BOSSF_ARM_ANIM_FLY);
    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

    work->objWork.dir.y = BossF__IsLeftPart(work) ? 0xC000 : 0x4000;
    work->objWork.dir.x = 0xC000;

    MtxFx33 rotY;
    MTX_RotX33(&work->objWork.obj_3d->ani.work.rotation, SinFX((s32)(u16)0xC000), CosFX((s32)(u16)0xC000));
    MTX_RotY33(&rotY, SinFX(work->objWork.dir.y), CosFX(work->objWork.dir.y));
    MTX_Concat33(&rotY, &work->objWork.obj_3d->ani.work.rotation, &work->objWork.obj_3d->ani.work.rotation);

    BossF__PlaySfx(&work->objWork, BOSSF_SFX_TAKE_OFF);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x24
	ldr r1, =BossFArm__State_Launch
	mov r4, r0
	str r1, [r4, #0xf4]
	mov r1, #0
	str r1, [r4, #0x2c]
	str r1, [r4, #0x28]
	ldr r2, [r4, #0x20]
	mov r1, #0x22
	bic r2, r2, #0x20
	str r2, [r4, #0x20]
	ldr r2, [r4, #0x1c]
	bic r2, r2, #0x2000
	str r2, [r4, #0x1c]
	ldr r2, [r4, #0x24]
	orr r2, r2, #1
	bic r2, r2, #2
	str r2, [r4, #0x24]
	bl StageTask__SetAnimation
	ldr r1, [r4, #0x20]
	mov r0, r4
	orr r1, r1, #4
	str r1, [r4, #0x20]
	bl BossF__IsLeftPart
	cmp r0, #0
	movne r0, #0xc000
	moveq r0, #0x4000
	mov r2, #0xc000
	strh r0, [r4, #0x32]
	mov r0, r2, asr #4
	strh r2, [r4, #0x30]
	mov r1, r0, lsl #1
	add r0, r1, #1
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldr r3, [r4, #0x12c]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotX33_
	ldrh r1, [r4, #0x32]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	ldr r2, [r4, #0x12c]
	add r0, sp, #0
	add r1, r2, #0x24
	add r2, r2, #0x24
	bl MTX_Concat33
	mov r0, r4
	mov r1, #0x6b
	bl BossF__PlaySfx
	add sp, sp, #0x24
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// flies up until it is off the screen
NONMATCH_FUNC void BossFArm__State_Launch(GameObjectTask *work)
{
#ifdef NON_MATCHING
    work->objWork.velocity.y = -BOSSF_ARM_FLY_SPEED;

    if (work->objWork.position.y < BOSSF_ARM_GONE_Y)
        BossFArm__Action_Dive(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov r1, #0x18000
	rsb r1, r1, #0
	str r1, [r0, #0x9c]
	ldr r1, [r0, #0x48]
	cmp r1, #0x190000
	ldmgeia sp!, {r3, pc}
	bl BossFArm__Action_Dive
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// comes back from above the player, to fall on it
NONMATCH_FUNC void BossFArm__Action_Dive(GameObjectTask *work)
{
#ifdef NON_MATCHING
    Player *player = gPlayer;

    SetTaskState(&work->objWork, BossFArm__State_Dive);
    work->objWork.userTimer = 0;
    work->objWork.userWork  = 0;
    work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
    work->objWork.userFlag |= BOSSF_PART_DETACHED;
    work->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    work->objWork.velocity.y = 0;
    work->objWork.position.x = player->objWork.position.x;
    work->objWork.position.y = BOSSF_ARM_DIVE_Y;
    work->objWork.position.z = BOSSF_ARM_DIVE_Z;
    work->objWork.dir.x      = 0x4000;
    work->objWork.dir.y      = BossF__IsLeftPart(work) ? 0xC000 : 0x4000;

    ObjRect__SetBox3D(&work->colliders[1].rect, BOSSF_ARM_BOX);
    ObjRect__SetAttackStat(&work->colliders[1], OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetDefenceStat(&work->colliders[1], OBS_RECT_ATTR_NO_HIT(0), OBS_RECT_DEFPOWER_DEFAULT);
    work->colliders[1].flag &= ~OBS_RECT_WORK_FLAG_NO_HIT_CHECKS;

    work->colliders[0].flag |= OBS_RECT_WORK_FLAG_ENABLED;
    work->colliders[0].flag &= ~OBS_RECT_WORK_FLAG_NO_HIT_CHECKS;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	ldr r2, =gPlayer
	mov r1, #0
	ldr r2, [r2, #0]
	ldr r3, =BossFArm__State_Dive
	mov r4, r0
	str r3, [r4, #0xf4]
	str r1, [r4, #0x2c]
	str r1, [r4, #0x28]
	ldr r3, [r4, #0x1c]
	sub lr, r1, #0x64000
	bic r3, r3, #0x2000
	str r3, [r4, #0x1c]
	ldr r3, [r4, #0x24]
	ldr ip, =0xFFA24000
	orr r3, r3, #1
	str r3, [r4, #0x24]
	ldr r5, [r4, #0x20]
	mov r3, #0x4000
	bic r5, r5, #0x20
	str r5, [r4, #0x20]
	str r1, [r4, #0x9c]
	ldr r1, [r2, #0x44]
	str r1, [r4, #0x44]
	str lr, [r4, #0x48]
	str ip, [r4, #0x4c]
	strh r3, [r4, #0x30]
	bl BossF__IsLeftPart
	mov ip, #0x1e
	cmp r0, #0
	movne r0, #0xc000
	moveq r0, #0x4000
	strh r0, [r4, #0x32]
	mov r0, #0x28
	str r0, [sp]
	str r0, [sp, #4]
	add r0, r4, #0x258
	sub r1, ip, #0x46
	sub r2, ip, #0x5a
	sub r3, ip, #0x3c
	str ip, [sp, #8]
	bl ObjRect__SetBox3D
	add r0, r4, #0x258
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	ldr r1, =0x0000FFFF
	add r0, r4, #0x258
	mov r2, #0x3f
	bl ObjRect__SetDefenceStat
	ldr r0, [r4, #0x270]
	bic r0, r0, #0x800
	str r0, [r4, #0x270]
	ldr r0, [r4, #0x230]
	orr r0, r0, #4
	bic r0, r0, #0x800
	str r0, [r4, #0x230]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// falls towards the player, nose first and then levelling out, and passes by
NONMATCH_FUNC void BossFArm__State_Dive(GameObjectTask *work)
{
#ifdef NON_MATCHING
    Player *player = gPlayer;

    if (work->objWork.shakeTimer < BOSSF_HITSTOP / 2)
        work->objWork.shakeTimer = BOSSF_HITSTOP; // it shakes all the way

    work->objWork.userTimer++;
    if (work->objWork.userTimer > BOSSF_ARM_DIVE_TIME)
        work->objWork.dir.x = ObjSpdDownSet(work->objWork.dir.x, BOSSF_ARM_DIVE_LEVEL_SPEED);

    MtxFx33 rotY;
    MTX_RotX33(&work->objWork.obj_3d->ani.work.rotation, SinFX(work->objWork.dir.x), CosFX(work->objWork.dir.x));
    MTX_RotY33(&rotY, SinFX(work->objWork.dir.y), CosFX(work->objWork.dir.y));
    MTX_Concat33(&rotY, &work->objWork.obj_3d->ani.work.rotation, &work->objWork.obj_3d->ani.work.rotation);

    work->objWork.velocity.x =
        BossHelpers__Math__Func_20392BC(work->objWork.position.x, player->objWork.position.x, work->objWork.velocity.x, BOSSF_ARM_HOMING_X);

    work->objWork.dir.y = BossF__IsLeftPart(work) ? 0xC000 : 0x4000;
    work->objWork.dir.y += work->objWork.velocity.x >> 3;

    if (work->objWork.dir.x == 0)
    {
        work->objWork.velocity.y =
            BossHelpers__Math__Func_20392BC(work->objWork.position.y, player->objWork.position.y, work->objWork.velocity.y, BOSSF_ARM_HOMING_Y);
    }
    else
    {
        work->objWork.velocity.y = MultiplyFX(SinFX(work->objWork.dir.x), BOSSF_ARM_FLY_SPEED);
    }
    work->objWork.velocity.z = MultiplyFX(CosFX(work->objWork.dir.x), BOSSF_ARM_FLY_SPEED);

    // it goes through the plane of the deck
    if (work->objWork.prevPosition.z < BOSSF_ARM_DECK_Z && work->objWork.position.z > BOSSF_ARM_DECK_Z)
    {
        ShakeScreenCycle(BOSSF_DECK_SHAKE);
        BossFX3D *smoke = BossFX__CreateRexRage(BOSSFX3D_FLAG_NONE, work->objWork.position.x, -BOSSF_CANNON_FLOOR, 0);
        if (smoke != NULL)
            smoke->state = (BossFX3DState)BossFFX__State_VisibleLower;
        BossF__PlaySfx(&work->objWork, BOSSF_SFX_THROUGH_DECK);
    }

    if (work->objWork.position.z > BOSSF_ARM_PASSED_Z)
        BossFArm__Action_Return(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x30
	mov r5, r0
	ldr r0, =gPlayer
	ldr r1, [r5, #4]
	ldr r4, [r0, #0]
	cmp r1, #0x4000
	movlt r0, #0x8000
	strlt r0, [r5, #4]
	ldr r0, [r5, #0x2c]
	add r0, r0, #1
	str r0, [r5, #0x2c]
	cmp r0, #0x37
	ble _02170BB8
	ldrh r0, [r5, #0x30]
	mov r1, #0x200
	bl ObjSpdDownSet
	strh r0, [r5, #0x30]
_02170BB8:
	ldrh r0, [r5, #0x30]
	ldr r2, =FX_SinCosTable_
	ldr r3, [r5, #0x12c]
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotX33_
	ldrh r1, [r5, #0x32]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0xc
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	ldr r2, [r5, #0x12c]
	add r0, sp, #0xc
	add r1, r2, #0x24
	add r2, r2, #0x24
	bl MTX_Concat33
	mov r0, #0x100
	str r0, [sp]
	mov r0, #0x3000
	str r0, [sp, #4]
	str r0, [sp, #8]
	ldr r0, [r5, #0x44]
	ldr r1, [r4, #0x44]
	ldr r2, [r5, #0x98]
	mov r3, #0x280
	bl BossHelpers__Math__Func_20392BC
	str r0, [r5, #0x98]
	mov r0, r5
	bl BossF__IsLeftPart
	cmp r0, #0
	movne r0, #0xc000
	moveq r0, #0x4000
	strh r0, [r5, #0x32]
	ldrh r1, [r5, #0x32]
	ldr r0, [r5, #0x98]
	add r0, r1, r0, asr #3
	strh r0, [r5, #0x32]
	ldrh r0, [r5, #0x30]
	cmp r0, #0
	bne _02170CDC
	mov r3, #0x1000
	str r3, [sp]
	mov r0, #0x3000
	str r0, [sp, #4]
	mov r0, #0x4000
	str r0, [sp, #8]
	ldr r0, [r5, #0x48]
	ldr r1, [r4, #0x48]
	ldr r2, [r5, #0x9c]
	bl BossHelpers__Math__Func_20392BC
	str r0, [r5, #0x9c]
	ldrh r2, [r5, #0x30]
	ldr r0, =FX_SinCosTable_
	mov r1, #0
	mov r2, r2, asr #4
	mov r2, r2, lsl #1
	add r2, r2, #1
	mov r2, r2, lsl #1
	ldrsh r2, [r0, r2]
	mov r0, #0x18000
	b _02170D38
_02170CDC:
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, asr #4
	ldr r3, =FX_SinCosTable_
	mov r0, r0, lsl #2
	ldrsh r2, [r3, r0]
	mov r0, #0x18000
	mov r1, #0
	umull ip, r4, r2, r0
	mla r4, r2, r1, r4
	mov r2, r2, asr #0x1f
	mla r4, r2, r0, r4
	adds ip, ip, #0x800
	adc r2, r4, #0
	mov r4, ip, lsr #0xc
	orr r4, r4, r2, lsl #20
	str r4, [r5, #0x9c]
	ldrh r2, [r5, #0x30]
	mov r2, r2, asr #4
	mov r2, r2, lsl #1
	add r2, r2, #1
	mov r2, r2, lsl #1
	ldrsh r2, [r3, r2]
_02170D38:
	umull r4, r3, r2, r0
	mla r3, r2, r1, r3
	mov r1, r2, asr #0x1f
	mla r3, r1, r0, r3
	adds r4, r4, #0x800
	adc r0, r3, #0
	mov r1, r4, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r5, #0xa0]
	mov r0, #0x96000
	ldr r1, [r5, #0x94]
	rsb r0, r0, #0
	cmp r1, r0
	bge _02170DB8
	ldr r1, [r5, #0x4c]
	cmp r1, r0
	ble _02170DB8
	ldr r2, =0x000001C7
	mov r0, #0x8000
	mov r1, #0x3000
	bl ShakeScreenCycle
	mov r0, #0
	ldr r1, [r5, #0x44]
	mov r3, r0
	sub r2, r0, #0x740000
	bl BossFX__CreateRexRage
	cmp r0, #0
	ldrne r1, =BossFFX__State_VisibleLower
	strne r1, [r0, #0x2e4]
	ldr r1, =0x00000129
	mov r0, r5
	bl BossF__PlaySfx
_02170DB8:
	ldr r0, [r5, #0x4c]
	cmp r0, #0x1f4000
	addle sp, sp, #0x30
	ldmleia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl BossFArm__Action_Return
	add sp, sp, #0x30
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// puts the arm below the body, to come up into its place
NONMATCH_FUNC void BossFArm__Action_Return(GameObjectTask *work)
{
#ifdef NON_MATCHING
    StageTask *body               = work->objWork.parentObj;
    BossFArmWorker *worker        = GetStageTaskWorker(&work->objWork, BossFArmWorker);
    BossFWorker *bodyWorker = GetStageTaskWorker(body, BossFWorker);

    MtxFx43 *matrix = BossF__IsLeftPart(work) ? &bodyWorker->armMatrix[0] : &bodyWorker->armMatrix[1];

    work->objWork.obj_3d->ani.work.rotation = *(FXMatrix33 *)matrix;

    SetTaskState(&work->objWork, BossFArm__State_Return);
    work->objWork.userTimer  = 0;
    work->objWork.velocity.x = 0;
    work->objWork.velocity.y = BOSSF_CANNON_SPEED;
    work->objWork.velocity.z = 0;
    work->objWork.position.y = BOSSF_CANNON_FLY_HEIGHT;
    work->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    worker->distance = BOSSF_ARM_RETURN_DISTANCE;

    VecFx32 offset;
    offset.x = worker->distance;
    offset.y = 0;
    offset.z = 0;
    if (BossF__IsLeftPart(work))
        offset.x = -offset.x;

    MTX_MultVec33(&offset, &work->objWork.obj_3d->ani.work.rotation, &offset);
    offset.y = -offset.y;

    work->objWork.position.x = matrix->m[3][0];
    work->objWork.position.y = -matrix->m[3][1];
    work->objWork.position.z = matrix->m[3][2];
    VEC_Subtract(&work->objWork.position, &offset, &work->objWork.position);

    work->colliders[1].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    work->colliders[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r6, r0
	ldr r1, [r6, #0x11c]
	ldr r4, [r6, #0x124]
	ldr r5, [r1, #0x124]
	bl BossF__IsLeftPart
	cmp r0, #0
	addne r5, r5, #0x248
	addeq r5, r5, #0x278
	ldr r0, [r6, #0x12c]
	mov lr, r5
	add ip, r0, #0x24
	ldmia lr!, {r0, r1, r2, r3}
	stmia ip!, {r0, r1, r2, r3}
	ldmia lr!, {r0, r1, r2, r3}
	stmia ip!, {r0, r1, r2, r3}
	ldr r1, [lr]
	ldr r0, =BossFArm__State_Return
	str r1, [ip]
	str r0, [r6, #0xf4]
	mov r2, #0
	str r2, [r6, #0x2c]
	str r2, [r6, #0x98]
	mov r0, #0x10000
	str r0, [r6, #0x9c]
	ldr r0, =0x001C2000
	str r2, [r6, #0xa0]
	str r0, [r6, #0x48]
	ldr r0, [r6, #0x20]
	mov r1, #0x110000
	bic r0, r0, #0x20
	str r0, [r6, #0x20]
	str r1, [r4, #8]
	mov r0, r6
	str r1, [sp]
	str r2, [sp, #4]
	str r2, [sp, #8]
	bl BossF__IsLeftPart
	cmp r0, #0
	ldrne r0, [sp]
	rsbne r0, r0, #0
	strne r0, [sp]
	ldr r1, [r6, #0x12c]
	add r0, sp, #0
	add r1, r1, #0x24
	mov r2, r0
	bl MTX_MultVec33
	ldr r0, [sp, #4]
	add r1, sp, #0
	rsb r0, r0, #0
	str r0, [sp, #4]
	ldr r2, [r5, #0x28]
	ldr r3, [r5, #0x2c]
	ldr r0, [r5, #0x24]
	rsb r2, r2, #0
	str r0, [r6, #0x44]
	str r2, [r6, #0x48]
	add r0, r6, #0x44
	str r3, [r6, #0x4c]
	mov r2, r0
	bl VEC_Subtract
	ldr r0, [r6, #0x270]
	bic r0, r0, #4
	str r0, [r6, #0x270]
	ldr r0, [r6, #0x230]
	bic r0, r0, #4
	str r0, [r6, #0x230]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// slides into its place from the side, then is on the body again
NONMATCH_FUNC void BossFArm__State_Return(GameObjectTask *work)
{
#ifdef NON_MATCHING
    StageTask *body               = work->objWork.parentObj;
    BossFArmWorker *worker        = GetStageTaskWorker(&work->objWork, BossFArmWorker);
    BossFWorker *bodyWorker = GetStageTaskWorker(body, BossFWorker);

    MtxFx43 *matrix = BossF__IsLeftPart(work) ? &bodyWorker->armMatrix[0] : &bodyWorker->armMatrix[1];

    work->objWork.obj_3d->ani.work.rotation = *(FXMatrix33 *)matrix;
    work->objWork.obj_3d->ani.work.scale.x  = 0x1000;
    work->objWork.obj_3d->ani.work.scale.y  = 0x1000;
    work->objWork.obj_3d->ani.work.scale.z  = 0x1000;

    worker->distance = ObjSpdDownSet(worker->distance, BOSSF_ARM_RETURN_STEP);

    VecFx32 offset;
    offset.x = worker->distance;
    offset.y = 0;
    offset.z = 0;
    if (BossF__IsLeftPart(work))
        offset.x = -offset.x;

    MTX_MultVec33(&offset, &work->objWork.obj_3d->ani.work.rotation, &offset);
    offset.y = -offset.y;

    work->objWork.position.x = matrix->m[3][0];
    work->objWork.position.y = -matrix->m[3][1];
    work->objWork.position.z = matrix->m[3][2];
    VEC_Subtract(&work->objWork.position, &offset, &work->objWork.position);

    if (worker->distance == 0)
    {
        work->objWork.position.y = -matrix->m[3][1];
        work->objWork.shakeTimer = BOSSF_LAND_SHAKE;
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
        work->objWork.userFlag &= ~BOSSF_PART_DETACHED;
        work->objWork.velocity.y = 0;
        work->objWork.dir.x      = 0;
        work->objWork.dir.y      = 0;
        work->objWork.dir.z      = 0;
        work->objWork.userFlag |= BOSSF_PART_FOLLOW_ANIM;
        work->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
        BossF__PlaySfx(&work->objWork, BOSSF_SFX_LAND);
        BossFArm__Action_Attached(work);

        StageTask__SetAnimation(&work->objWork, body->obj_3d->animID);
        work->objWork.obj_3d->ani.currentAnimObj[0]->frame = body->obj_3d->ani.currentAnimObj[0]->frame;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r7, r0
	ldr r5, [r7, #0x11c]
	ldr r4, [r7, #0x124]
	ldr r6, [r5, #0x124]
	bl BossF__IsLeftPart
	cmp r0, #0
	addne r6, r6, #0x248
	addeq r6, r6, #0x278
	ldr r0, [r7, #0x12c]
	mov lr, r6
	add ip, r0, #0x24
	ldmia lr!, {r0, r1, r2, r3}
	stmia ip!, {r0, r1, r2, r3}
	ldmia lr!, {r0, r1, r2, r3}
	stmia ip!, {r0, r1, r2, r3}
	ldr r1, [lr]
	mov r0, #0x1000
	str r1, [ip]
	ldr r2, [r7, #0x12c]
	mov r1, #0xc000
	str r0, [r2, #0x18]
	str r0, [r2, #0x1c]
	str r0, [r2, #0x20]
	ldr r0, [r4, #8]
	bl ObjSpdDownSet
	mov r2, r0
	str r0, [r4, #8]
	mov r1, #0
	mov r0, r7
	str r2, [sp]
	str r1, [sp, #4]
	str r1, [sp, #8]
	bl BossF__IsLeftPart
	cmp r0, #0
	ldrne r0, [sp]
	rsbne r0, r0, #0
	strne r0, [sp]
	ldr r1, [r7, #0x12c]
	add r0, sp, #0
	add r1, r1, #0x24
	mov r2, r0
	bl MTX_MultVec33
	ldr r0, [sp, #4]
	add r1, sp, #0
	rsb r0, r0, #0
	str r0, [sp, #4]
	ldr r2, [r6, #0x28]
	ldr r3, [r6, #0x2c]
	ldr r0, [r6, #0x24]
	rsb r2, r2, #0
	str r0, [r7, #0x44]
	str r2, [r7, #0x48]
	add r0, r7, #0x44
	str r3, [r7, #0x4c]
	mov r2, r0
	bl VEC_Subtract
	ldr r0, [r4, #8]
	cmp r0, #0
	addne sp, sp, #0xc
	ldmneia sp!, {r4, r5, r6, r7, pc}
	ldr r1, [r6, #0x28]
	mov r0, #0x10000
	rsb r1, r1, #0
	str r1, [r7, #0x48]
	str r0, [r7, #4]
	ldr r0, [r7, #0x1c]
	mov r1, #0
	orr r0, r0, #0x2000
	str r0, [r7, #0x1c]
	ldr r2, [r7, #0x24]
	mov r0, r7
	bic r2, r2, #1
	str r2, [r7, #0x24]
	str r1, [r7, #0x9c]
	strh r1, [r7, #0x30]
	strh r1, [r7, #0x32]
	strh r1, [r7, #0x34]
	ldr r2, [r7, #0x24]
	mov r1, #0x50
	orr r2, r2, #2
	str r2, [r7, #0x24]
	ldr r2, [r7, #0x20]
	bic r2, r2, #4
	str r2, [r7, #0x20]
	bl BossF__PlaySfx
	mov r0, r7
	bl BossFArm__Action_Attached
	ldr r1, [r5, #0x12c]
	mov r0, r7
	add r1, r1, #0x100
	ldrh r1, [r1, #0x74]
	bl StageTask__SetAnimation
	ldr r1, [r5, #0x12c]
	ldr r0, [r7, #0x12c]
	ldr r1, [r1, #0xe4]
	ldr r0, [r0, #0xe4]
	ldr r1, [r1, #0]
	str r1, [r0]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// frees what the cannons of the body share, with the left one
NONMATCH_FUNC void BossFBodyCannon__Destructor(Task *task)
{
#ifdef NON_MATCHING
    GameObjectTask *work          = TaskGetWork(task, GameObjectTask);
    BossFBodyCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFBodyCannonWorker);

    if (BossF__IsLeftPart(work))
    {
        for (u16 i = 0; i < BOSSF_CANNON_PALETTES; i++)
        {
            ReleasePaletteAnimator(&worker->aniPalette[i]);
        }

        NNS_G3dResDefaultRelease(ObjDataSearchArchive("bossF_etc.nsbmd", gGameArchiveStage));
    }

    GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	bl GetTaskWork_
	ldr r4, [r0, #0x124]
	bl BossF__IsLeftPart
	cmp r0, #0
	beq _021710F4
	mov r5, #0
_021710C4:
	add r0, r4, r5, lsl #5
	bl ReleasePaletteAnimator
	add r0, r5, #1
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	cmp r5, #2
	blo _021710C4
	ldr r1, =gGameArchiveStage
	ldr r0, =aBossfEtcNsbmd_0
	ldr r1, [r1, #0]
	bl ObjDataSearchArchive
	bl NNS_G3dResDefaultRelease
_021710F4:
	mov r0, r6
	bl GameObject__Destructor
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// a cannon goes back to its place on the body
NONMATCH_FUNC void BossFBodyCannon__Action_Attached(GameObjectTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(&work->objWork, BossFBodyCannon__State_Attached);
#else
    // clang-format off
	ldr r1, =BossFBodyCannon__State_Attached
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// a cannon on the body: it goes where the body holds it and waits for an order
NONMATCH_FUNC void BossFBodyCannon__State_Attached(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFBodyCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFBodyCannonWorker);
    BossFWorker *bodyWorker = GetStageTaskWorker(work->objWork.parentObj, BossFWorker);

    MtxFx43 *matrix = BossF__IsLeftPart(work) ? &bodyWorker->cannonMatrix[0] : &bodyWorker->cannonMatrix[1];

    work->objWork.position.x = matrix->m[3][0];
    work->objWork.position.y = -matrix->m[3][1];
    work->objWork.position.z = matrix->m[3][2];

    work->objWork.obj_3d->ani.work.rotation = *(FXMatrix33 *)matrix;
    work->objWork.obj_3d->ani.work.scale.x  = 0x1000;
    work->objWork.obj_3d->ani.work.scale.y  = 0x1000;
    work->objWork.obj_3d->ani.work.scale.z  = 0x1000;

    if ((worker->recoil.x | worker->recoil.y | worker->recoil.z) != 0)
    {
        VEC_Subtract(&work->objWork.position, &worker->recoil, &work->objWork.position);
        worker->recoil.x = ObjShiftSet(worker->recoil.x, 0, BOSSF_RECOIL_EASE);
        worker->recoil.y = ObjShiftSet(worker->recoil.y, 0, BOSSF_RECOIL_EASE);
        worker->recoil.z = ObjShiftSet(worker->recoil.z, 0, BOSSF_RECOIL_EASE);
    }

    if (BossF__IsLeftPart(work))
    {
        if ((bodyWorker->flags & BOSSF_CMD_CANNON_L_AIM) != 0)
            BossFBodyCannon__Action_Shoot(work);
        else if ((bodyWorker->flags & BOSSF_CMD_CANNON_L_FLY) != 0)
            BossFBodyCannon__Action_Launch(work);
    }
    else
    {
        if ((bodyWorker->flags & BOSSF_CMD_CANNON_R_AIM) != 0)
            BossFBodyCannon__Action_Shoot(work);
        else if ((bodyWorker->flags & BOSSF_CMD_CANNON_R_FLY) != 0)
            BossFBodyCannon__Action_Launch(work);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #4
	mov r6, r0
	ldr r1, [r6, #0x11c]
	ldr r4, [r6, #0x124]
	ldr r5, [r1, #0x124]
	bl BossF__IsLeftPart
	cmp r0, #0
	addne ip, r5, #0x2a8
	addeq ip, r5, #0x2d8
	ldr r1, [ip, #0x28]
	ldr r2, [ip, #0x2c]
	ldr r0, [ip, #0x24]
	rsb r1, r1, #0
	str r0, [r6, #0x44]
	str r1, [r6, #0x48]
	str r2, [r6, #0x4c]
	ldr lr, [r6, #0x12c]
	ldmia ip!, {r0, r1, r2, r3}
	add lr, lr, #0x24
	stmia lr!, {r0, r1, r2, r3}
	ldmia ip!, {r0, r1, r2, r3}
	stmia lr!, {r0, r1, r2, r3}
	ldr r1, [ip]
	mov r0, #0x1000
	str r1, [lr]
	ldr r1, [r6, #0x12c]
	str r0, [r1, #0x18]
	str r0, [r1, #0x1c]
	str r0, [r1, #0x20]
	ldr r1, [r4, #0x80]
	ldr r0, [r4, #0x84]
	ldr r2, [r4, #0x88]
	orr r0, r1, r0
	orrs r0, r2, r0
	beq _02171218
	add r0, r6, #0x44
	add r1, r4, #0x80
	mov r2, r0
	bl VEC_Subtract
	mov r0, #0x100
	str r0, [sp]
	mov r1, #0
	ldr r0, [r4, #0x80]
	mov r3, r1
	mov r2, #3
	bl ObjShiftSet
	str r0, [r4, #0x80]
	mov r0, #0x100
	mov r1, #0
	str r0, [sp]
	ldr r0, [r4, #0x84]
	mov r3, r1
	mov r2, #3
	bl ObjShiftSet
	str r0, [r4, #0x84]
	mov r0, #0x100
	str r0, [sp]
	mov r1, #0
	ldr r0, [r4, #0x88]
	mov r2, #3
	mov r3, r1
	bl ObjShiftSet
	str r0, [r4, #0x88]
_02171218:
	mov r0, r6
	bl BossF__IsLeftPart
	cmp r0, #0
	ldr r0, [r5, #0x20]
	beq _02171260
	tst r0, #0x200
	beq _02171244
	mov r0, r6
	bl BossFBodyCannon__Action_Shoot
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_02171244:
	tst r0, #0x2000
	addeq sp, sp, #4
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	mov r0, r6
	bl BossFBodyCannon__Action_Launch
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_02171260:
	tst r0, #0x400
	beq _02171278
	mov r0, r6
	bl BossFBodyCannon__Action_Shoot
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_02171278:
	tst r0, #0x4000
	addeq sp, sp, #4
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	mov r0, r6
	bl BossFBodyCannon__Action_Launch
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// a cannon starts to aim
NONMATCH_FUNC void BossFBodyCannon__Action_Shoot(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFBodyCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFBodyCannonWorker);

    worker->sparkTimer = 0;
    worker->aimFrames  = 0;
    SetTaskState(&work->objWork, BossFBodyCannon__State_Shoot);
#else
    // clang-format off
	ldr r3, [r0, #0x124]
	mov r2, #0
	strh r2, [r3, #0x70]
	ldr r1, =BossFBodyCannon__State_Shoot
	strh r2, [r3, #0x72]
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// shows a line towards the target while it aims, fires, and pulls in the line while it recoils
NONMATCH_FUNC void BossFBodyCannon__State_Shoot(GameObjectTask *work)
{
#ifdef NON_MATCHING
    VecFx32 up                    = { 0, FLOAT_TO_FX32(1.0), 0 };
    StageTask *body               = work->objWork.parentObj;
    BossFBodyCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFBodyCannonWorker);
    BossFWorker *bodyWorker = GetStageTaskWorker(body, BossFWorker);

    VecFx32 target;
    MtxFx43 *matrix;
    if (BossF__IsLeftPart(work))
    {
        target = bodyWorker->bombardTargetL;
        matrix = &bodyWorker->cannonMatrix[0];
    }
    else
    {
        target = bodyWorker->bombardTargetR;
        matrix = &bodyWorker->cannonMatrix[1];
    }

    work->objWork.position.x = matrix->m[3][0];
    work->objWork.position.y = -matrix->m[3][1];
    work->objWork.position.z = matrix->m[3][2];

    if (work->objWork.hitstopTimer == 0)
    {
        // once it has fired, what it looks at goes after the cannon itself
        if (worker->aimFrames != 0)
        {
            worker->aimPosition.x = ObjShiftSet(worker->aimPosition.x, work->objWork.position.x, BOSSF_AIM_EASE);
            worker->aimPosition.y = ObjShiftSet(worker->aimPosition.y, work->objWork.position.y, BOSSF_AIM_EASE);
            target                = worker->aimPosition;
            worker->aimFrames++;
        }

        target.y     = -target.y;
        VecFx32 from = work->objWork.position;
        from.y       = -from.y;

        MtxFx43 mtx;
        VecMath__LookAt(&from, &target, &up, &mtx);
        MI_Copy36B(&mtx, &work->objWork.obj_3d->ani.work.rotation);
    }

    work->objWork.obj_3d->ani.work.scale.x = BOSSF_MODEL_SCALE;
    work->objWork.obj_3d->ani.work.scale.y = BOSSF_MODEL_SCALE;
    work->objWork.obj_3d->ani.work.scale.z = BOSSF_MODEL_SCALE;

    if ((worker->recoil.x | worker->recoil.y | worker->recoil.z) != 0)
    {
        VEC_Subtract(&work->objWork.position, &worker->recoil, &work->objWork.position);
        worker->recoil.x = ObjShiftSet(worker->recoil.x, 0, BOSSF_RECOIL_EASE);
        worker->recoil.y = ObjShiftSet(worker->recoil.y, 0, BOSSF_RECOIL_EASE);
        worker->recoil.z = ObjShiftSet(worker->recoil.z, 0, BOSSF_RECOIL_EASE);
    }

    if (worker->aimFrames == 0)
    {
        NNS_G3dGeIdentity();
        NNS_G3dGeTexImageParam(GX_TEXFMT_NONE, GX_TEXGEN_NONE, GX_TEXSIZE_S8, GX_TEXSIZE_T8, GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_TRNS, 0);

        VecFx32 start = work->objWork.position;
        start.y       = -start.y;
        VecFx32 end;
        end.x = 0;
        end.y = 0;
        end.z = -BOSSF_SPARK_LENGTH;
        MTX_MultVec33(&end, &work->objWork.obj_3d->ani.work.rotation, &end);
        VEC_Subtract(&start, &end, &end);

        u32 color = BOSSF_SPARK_COLOR;
        if ((bodyWorker->flags & BOSSF_CMD_CANNON_WARN) != 0)
        {
            if ((worker->sparkTimer & 4) == 0)
                color = BOSSF_SPARK_COLOR_WARN;
            worker->sparkTimer++;
        }
        BossFFX__DrawSpark(&start, &end, color, BOSSF_SPARK_POLYGON_ID);

        BOOL fire = BossF__IsLeftPart(work) ? (bodyWorker->flags & BOSSF_CMD_CANNON_L_AIM) == 0
                                                        : (bodyWorker->flags & BOSSF_CMD_CANNON_R_AIM) == 0;
        if (fire)
        {
            VecFx32 back;
            back.x = 0;
            back.y = 0;
            back.z = -BOSSF_MUZZLE_LENGTH;
            MTX_MultVec33(&back, &work->objWork.obj_3d->ani.work.rotation, &back);
            back.y = -back.y;
            VEC_Subtract(&work->objWork.position, &back, &back);

            BossFX3D *flash =
                BossFX__CreateTitanFlashC(BOSSFX3D_FLAG_NONE, back.x, -back.y, back.z, &work->objWork.obj_3d->ani.work.rotation);
            if (flash != NULL)
            {
                flash->objWork.scale.x = BOSSF_FLASH_SCALE;
                flash->objWork.scale.y = BOSSF_FLASH_SCALE;
                flash->objWork.scale.z = BOSSF_FLASH_SCALE;
            }

            work->objWork.shakeTimer   = BOSSF_SHOT_SHAKE;
            work->objWork.hitstopTimer = BOSSF_SHOT_HITSTOP;
            worker->recoil.x           = 0;
            worker->recoil.y           = 0;
            worker->recoil.z           = BOSSF_SHOT_RECOIL;
            MTX_MultVec33(&worker->recoil, &work->objWork.obj_3d->ani.work.rotation, &worker->recoil);
            worker->recoil.y  = -worker->recoil.y;
            worker->aimFrames = 1;
            target.y          = -target.y;
            worker->aimPosition = target;
        }
    }

    if (worker->aimFrames >= BOSSF_CANNON_AIM_END)
        BossFBodyCannon__Action_Attached(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x80
	mov r6, r0
	ldr r0, =_02179090
	ldr r5, [r6, #0x11c]
	ldr r4, [r6, #0x124]
	add r3, sp, #0x5c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r6
	ldr r5, [r5, #0x124]
	bl BossF__IsLeftPart
	cmp r0, #0
	add r3, sp, #0x50
	beq _02171304
	add r0, r5, #0x168
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r0, r5, #0x2a8
	b _02171314
_02171304:
	add r0, r5, #0x174
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r0, r5, #0x2d8
_02171314:
	ldr r1, [r0, #0x28]
	ldr r2, [r0, #0x2c]
	ldr r0, [r0, #0x24]
	rsb r1, r1, #0
	str r0, [r6, #0x44]
	str r1, [r6, #0x48]
	str r2, [r6, #0x4c]
	ldr r0, [r6, #8]
	cmp r0, #0
	bne _021713F0
	ldrh r0, [r4, #0x72]
	cmp r0, #0
	beq _021713A4
	mov r0, #0x40
	str r0, [sp]
	ldr r0, [r4, #0x74]
	ldr r1, [r6, #0x44]
	mov r2, #2
	mov r3, #0
	bl ObjShiftSet
	str r0, [r4, #0x74]
	mov r0, #0x40
	str r0, [sp]
	ldr r0, [r4, #0x78]
	ldr r1, [r6, #0x48]
	mov r2, #2
	mov r3, #0
	bl ObjShiftSet
	str r0, [r4, #0x78]
	add r0, r4, #0x74
	add r3, sp, #0x50
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldrh r0, [r4, #0x72]
	add r0, r0, #1
	strh r0, [r4, #0x72]
_021713A4:
	ldr r0, [sp, #0x54]
	add lr, sp, #0x44
	rsb r0, r0, #0
	str r0, [sp, #0x54]
	add r0, r6, #0x44
	ldmia r0, {r0, r1, r2}
	stmia lr, {r0, r1, r2}
	ldr r0, [sp, #0x48]
	add r1, sp, #0x50
	rsb ip, r0, #0
	add r2, sp, #0x5c
	add r3, sp, #0x14
	mov r0, lr
	str ip, [sp, #0x48]
	bl VecMath__LookAt
	ldr r1, [r6, #0x12c]
	add r0, sp, #0x14
	add r1, r1, #0x24
	bl MI_Copy36B
_021713F0:
	ldr r1, [r6, #0x12c]
	ldr r0, =0x000034CC
	str r0, [r1, #0x18]
	str r0, [r1, #0x1c]
	str r0, [r1, #0x20]
	ldr r1, [r4, #0x80]
	ldr r0, [r4, #0x84]
	ldr r2, [r4, #0x88]
	orr r0, r1, r0
	orrs r0, r2, r0
	beq _0217148C
	add r0, r6, #0x44
	add r1, r4, #0x80
	mov r2, r0
	bl VEC_Subtract
	mov r0, #0x100
	str r0, [sp]
	mov r1, #0
	ldr r0, [r4, #0x80]
	mov r3, r1
	mov r2, #3
	bl ObjShiftSet
	str r0, [r4, #0x80]
	mov r0, #0x100
	mov r1, #0
	str r0, [sp]
	ldr r0, [r4, #0x84]
	mov r3, r1
	mov r2, #3
	bl ObjShiftSet
	str r0, [r4, #0x84]
	mov r0, #0x100
	str r0, [sp]
	mov r1, #0
	ldr r0, [r4, #0x88]
	mov r2, #3
	mov r3, r1
	bl ObjShiftSet
	str r0, [r4, #0x88]
_0217148C:
	ldrh r0, [r4, #0x72]
	cmp r0, #0
	bne _02171664
	mov r1, #0
	mov r2, r1
	mov r0, #0x15
	bl NNS_G3dGeBufferOP_N
	mov r3, #0x20000000
	add r1, sp, #4
	mov r0, #0x2a
	mov r2, #1
	str r3, [sp, #4]
	bl NNS_G3dGeBufferOP_N
	add r0, r6, #0x44
	add ip, sp, #0x74
	ldmia r0, {r0, r1, r2}
	mov r3, #0
	stmia ip, {r0, r1, r2}
	ldr r0, [sp, #0x78]
	str r3, [sp, #0x68]
	rsb r0, r0, #0
	str r0, [sp, #0x78]
	sub r0, r3, #0x800000
	str r0, [sp, #0x70]
	str r3, [sp, #0x6c]
	ldr r1, [r6, #0x12c]
	add r0, sp, #0x68
	add r1, r1, #0x24
	mov r2, r0
	bl MTX_MultVec33
	add r1, sp, #0x68
	add r0, sp, #0x74
	mov r2, r1
	bl VEC_Subtract
	ldr r0, [r5, #0x20]
	ldr r2, =0x0000047C
	tst r0, #0x800
	beq _0217153C
	ldrh r0, [r4, #0x70]
	tst r0, #4
	ldrh r0, [r4, #0x70]
	ldreq r2, =0x00007FFF
	add r0, r0, #1
	strh r0, [r4, #0x70]
_0217153C:
	add r0, sp, #0x74
	add r1, sp, #0x68
	mov r3, #0x14
	bl BossFFX__DrawSpark
	mov r0, r6
	mov r7, #0
	bl BossF__IsLeftPart
	cmp r0, #0
	ldr r0, [r5, #0x20]
	beq _0217156C
	tst r0, #0x200
	b _02171570
_0217156C:
	tst r0, #0x400
_02171570:
	moveq r7, #1
	cmp r7, #0
	beq _02171664
	mov r2, #0
	sub r1, r2, #0x90000
	str r2, [sp, #8]
	str r2, [sp, #0xc]
	str r1, [sp, #0x10]
	ldr r1, [r6, #0x12c]
	add r0, sp, #8
	mov r2, r0
	add r1, r1, #0x24
	bl MTX_MultVec33
	ldr r0, [sp, #0xc]
	add r1, sp, #8
	rsb r0, r0, #0
	str r0, [sp, #0xc]
	mov r2, r1
	add r0, r6, #0x44
	bl VEC_Subtract
	ldr r1, [r6, #0x12c]
	mov r0, #0
	add r1, r1, #0x24
	str r1, [sp]
	ldr r2, [sp, #0xc]
	ldr r1, [sp, #8]
	ldr r3, [sp, #0x10]
	rsb r2, r2, #0
	bl BossFX__CreateTitanFlashC
	cmp r0, #0
	beq _021715FC
	mov r1, #0x1200
	str r1, [r0, #0x38]
	str r1, [r0, #0x3c]
	str r1, [r0, #0x40]
_021715FC:
	mov r0, #0xc000
	str r0, [r6, #4]
	mov r0, #0xa000
	str r0, [r6, #8]
	mov r0, #0
	str r0, [r4, #0x80]
	str r0, [r4, #0x84]
	mov r0, #0x3c000
	str r0, [r4, #0x88]
	ldr r1, [r6, #0x12c]
	add r0, r4, #0x80
	add r1, r1, #0x24
	mov r2, r0
	bl MTX_MultVec33
	ldr r1, [r4, #0x84]
	mov r0, #1
	rsb r1, r1, #0
	str r1, [r4, #0x84]
	strh r0, [r4, #0x72]
	ldr r1, [sp, #0x54]
	add r0, sp, #0x50
	rsb r1, r1, #0
	str r1, [sp, #0x54]
	add r3, r4, #0x74
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
_02171664:
	ldrh r0, [r4, #0x72]
	cmp r0, #0xa
	addlo sp, sp, #0x80
	ldmloia sp!, {r3, r4, r5, r6, r7, pc}
	mov r0, r6
	bl BossFBodyCannon__Action_Attached
	add sp, sp, #0x80
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// a cannon leaves the body, turning to point up
NONMATCH_FUNC void BossFBodyCannon__Action_Launch(GameObjectTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(&work->objWork, BossFBodyCannon__State_Launch);
    work->objWork.userTimer = 0;
    work->objWork.userWork  = 0;
    work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
    work->objWork.userFlag |= BOSSF_PART_DETACHED;
    work->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    BossF__PlaySfx(&work->objWork, BOSSF_SFX_TAKE_OFF);
#else
    // clang-format off
	ldr r2, =BossFBodyCannon__State_Launch
	mov r1, #0
	str r2, [r0, #0xf4]
	str r1, [r0, #0x2c]
	str r1, [r0, #0x28]
	ldr r2, [r0, #0x1c]
	ldr ip, =BossF__PlaySfx
	bic r2, r2, #0x2000
	str r2, [r0, #0x1c]
	ldr r2, [r0, #0x24]
	mov r1, #0x6b
	orr r2, r2, #1
	str r2, [r0, #0x24]
	ldr r2, [r0, #0x20]
	bic r2, r2, #0x20
	str r2, [r0, #0x20]
	bx ip
// clang-format on
#endif
}

// turns, then flies off the top
NONMATCH_FUNC void BossFBodyCannon__State_Launch(GameObjectTask *work)
{
#ifdef NON_MATCHING
    work->objWork.dir.x = ObjRoopMove16(work->objWork.dir.x, FLOAT_DEG_TO_IDX(270.0), BOSSF_CANNON_TURN_SPEED);
    MTX_RotX33(&work->objWork.obj_3d->ani.work.rotation, SinFX(work->objWork.dir.x), CosFX(work->objWork.dir.x));

    if (work->objWork.userWork == 0)
    {
        if (work->objWork.dir.x == FLOAT_DEG_TO_IDX(270.0))
        {
            work->objWork.userWork     = 1;
            work->objWork.shakeTimer   = 0x8000;
            work->objWork.hitstopTimer = 0x8000;
        }
    }
    else if (work->objWork.hitstopTimer == 0)
    {
        work->objWork.velocity.y = -BOSSF_CANNON_SPEED;
    }

    work->objWork.obj_3d->ani.work.scale.x = BOSSF_MODEL_SCALE;
    work->objWork.obj_3d->ani.work.scale.y = BOSSF_MODEL_SCALE;
    work->objWork.obj_3d->ani.work.scale.z = BOSSF_MODEL_SCALE;

    if (work->objWork.position.y < BOSSF_CANNON_FLY_HEIGHT)
        BossFBodyCannon__Action_Bombing(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldrh r0, [r4, #0x30]
	mov r1, #0xc000
	mov r2, #0x400
	bl ObjRoopMove16
	strh r0, [r4, #0x30]
	ldrh r0, [r4, #0x30]
	ldr r3, [r4, #0x12c]
	ldr r2, =FX_SinCosTable_
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotX33_
	ldr r0, [r4, #0x28]
	cmp r0, #0
	bne _0217175C
	ldrh r0, [r4, #0x30]
	cmp r0, #0xc000
	bne _02171770
	mov r1, #1
	mov r0, #0x8000
	str r1, [r4, #0x28]
	str r0, [r4, #4]
	str r0, [r4, #8]
	b _02171770
_0217175C:
	ldr r0, [r4, #8]
	cmp r0, #0
	moveq r0, #0x10000
	rsbeq r0, r0, #0
	streq r0, [r4, #0x9c]
_02171770:
	ldr r2, [r4, #0x12c]
	ldr r1, =0x000034CC
	ldr r0, =0x001C2000
	str r1, [r2, #0x18]
	str r1, [r2, #0x1c]
	str r1, [r2, #0x20]
	ldr r1, [r4, #0x48]
	cmp r1, r0
	ldmgeia sp!, {r4, pc}
	mov r0, r4
	bl BossFBodyCannon__Action_Bombing
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// picks a side to cross the screen from, above the deck, keeping off a ship cannon that is out
NONMATCH_FUNC void BossFBodyCannon__Action_Bombing(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage             = TaskGetWork(BossFStage__Singleton, BossFStage);
    BossFBodyCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFBodyCannonWorker);

    SetTaskState(&work->objWork, BossFBodyCannon__State_Bombing);

    MtxFx33 rotY;
    if ((mtMathRand() & 1) != 0)
    {
        work->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
        if (BossF__IsLeftPart(work))
        {
            work->objWork.position.x = BOSSF_BOMBING_START_LEFT_L;
            if ((stage->flags & BOSSFSTAGE_FLAG_CANNON_A) != 0)
                work->objWork.position.x = BOSSF_BOMBING_START_LEFT_L_OUT;
            work->objWork.userWork = 0;
        }
        else
        {
            work->objWork.position.x = BOSSF_BOMBING_START_LEFT_R;
            if ((stage->flags & BOSSFSTAGE_FLAG_CANNON_A) != 0)
                work->objWork.position.x = BOSSF_BOMBING_START_LEFT_R_OUT;
            work->objWork.dir.y    = 0x8000;
            work->objWork.userWork = 1;

            MTX_RotX33(&work->objWork.obj_3d->ani.work.rotation, SinFX(work->objWork.dir.x), CosFX(work->objWork.dir.x));
            MTX_RotY33(&rotY, SinFX(work->objWork.dir.y), CosFX(work->objWork.dir.y));
            MTX_Concat33(&work->objWork.obj_3d->ani.work.rotation, &rotY, &work->objWork.obj_3d->ani.work.rotation);
        }
    }
    else
    {
        work->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
        if (BossF__IsLeftPart(work))
        {
            work->objWork.position.x = BOSSF_BOMBING_START_RIGHT_L;
            if ((stage->flags & BOSSFSTAGE_FLAG_CANNON_B) != 0)
                work->objWork.position.x = BOSSF_BOMBING_START_RIGHT_L_OUT;
            work->objWork.userWork = 0;
        }
        else
        {
            work->objWork.position.x = BOSSF_BOMBING_START_RIGHT_R;
            if ((stage->flags & BOSSFSTAGE_FLAG_CANNON_B) != 0)
                work->objWork.position.x = BOSSF_BOMBING_START_RIGHT_R_OUT;
            work->objWork.dir.y    = 0x8000;
            work->objWork.userWork = 1;

            MTX_RotX33(&work->objWork.obj_3d->ani.work.rotation, SinFX(work->objWork.dir.x), CosFX(work->objWork.dir.x));
            MTX_RotY33(&rotY, SinFX(work->objWork.dir.y), CosFX(work->objWork.dir.y));
            MTX_Concat33(&work->objWork.obj_3d->ani.work.rotation, &rotY, &work->objWork.obj_3d->ani.work.rotation);
        }
    }

    work->objWork.position.y = BOSSF_CANNON_TOP;
    work->objWork.position.z = 0;
    work->objWork.velocity.y = BOSSF_CANNON_SPEED / 2;
    work->objWork.userTimer  = 0;
    work->objWork.dir.x      = 0x4000;
    MTX_RotX33(&work->objWork.obj_3d->ani.work.rotation, SinFX((s32)(u16)0x4000), CosFX((s32)(u16)0x4000));

    worker->sparkTimer = 0;
    worker->speed      = 0;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x24
	ldr r1, =BossFStage__Singleton
	mov r6, r0
	ldr r0, [r1, #0]
	ldr r5, [r6, #0x124]
	bl GetTaskWork_
	ldr r1, =BossFBodyCannon__State_Bombing
	ldr r3, =_mt_math_rand
	str r1, [r6, #0xf4]
	ldr ip, [r3]
	ldr r1, =0x00196225
	ldr r2, =0x3C6EF35F
	mov r4, r0
	mla r1, ip, r1, r2
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r3]
	tst r0, #1
	ldr r1, [r6, #0x20]
	mov r0, r6
	beq _021718DC
	bic r1, r1, #1
	str r1, [r6, #0x20]
	bl BossF__IsLeftPart
	cmp r0, #0
	beq _02171840
	mov r0, #0x30000
	str r0, [r6, #0x44]
	ldr r0, [r4, #0x384]
	tst r0, #2
	movne r0, #0xa8000
	strne r0, [r6, #0x44]
	mov r0, #0
	str r0, [r6, #0x28]
	b _021719AC
_02171840:
	mov r0, #0x80000
	str r0, [r6, #0x44]
	ldr r0, [r4, #0x384]
	ldr r2, =FX_SinCosTable_
	tst r0, #2
	movne r0, #0xf8000
	strne r0, [r6, #0x44]
	mov r0, #0x8000
	strh r0, [r6, #0x32]
	mov r0, #1
	str r0, [r6, #0x28]
	ldrh r0, [r6, #0x30]
	ldr r3, [r6, #0x12c]
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotX33_
	ldrh r1, [r6, #0x32]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r4, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r4]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	ldr r2, [r6, #0x12c]
	add r1, sp, #0
	add r0, r2, #0x24
	add r2, r2, #0x24
	bl MTX_Concat33
	b _021719AC
_021718DC:
	orr r1, r1, #1
	str r1, [r6, #0x20]
	bl BossF__IsLeftPart
	cmp r0, #0
	beq _02171914
	mov r0, #0x2c0000
	str r0, [r6, #0x44]
	ldr r0, [r4, #0x384]
	tst r0, #4
	movne r0, #0x248000
	strne r0, [r6, #0x44]
	mov r0, #0
	str r0, [r6, #0x28]
	b _021719AC
_02171914:
	mov r0, #0x270000
	str r0, [r6, #0x44]
	ldr r0, [r4, #0x384]
	ldr r2, =FX_SinCosTable_
	tst r0, #4
	movne r0, #0x1f8000
	strne r0, [r6, #0x44]
	mov r0, #0x8000
	strh r0, [r6, #0x32]
	mov r0, #1
	str r0, [r6, #0x28]
	ldrh r0, [r6, #0x30]
	ldr r3, [r6, #0x12c]
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotX33_
	ldrh r1, [r6, #0x32]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r4, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r4]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	ldr r2, [r6, #0x12c]
	add r1, sp, #0
	add r0, r2, #0x24
	add r2, r2, #0x24
	bl MTX_Concat33
_021719AC:
	mov r3, #0x3e8000
	str r3, [r6, #0x48]
	mov r4, #0
	mov r2, #0x4000
	mov r0, r2, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	str r4, [r6, #0x4c]
	mov r3, #0x8000
	str r3, [r6, #0x9c]
	str r4, [r6, #0x2c]
	strh r2, [r6, #0x30]
	ldr r2, =FX_SinCosTable_
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldr r3, [r6, #0x12c]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotX33_
	mov r0, r4
	strh r0, [r5, #0x70]
	str r0, [r5, #0x8c]
	add sp, sp, #0x24
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// flies above the deck, dropping a bomb every time it has slowed to a stop, and turning round after it
NONMATCH_FUNC void BossFBodyCannon__State_Bombing(GameObjectTask *work)
{
#ifdef NON_MATCHING
    StageTask *body               = work->objWork.parentObj;
    BossFBodyCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFBodyCannonWorker);
    BossFStage *stage             = TaskGetWork(BossFStage__Singleton, BossFStage);

    BossFShipLight__HandleVisibility(&work->objWork, FALSE);
    work->objWork.velocity.y = ObjSpdDownSet(work->objWork.velocity.y, BOSSF_CANNON_BRAKE);

    if (worker->recoil.y == 0 && work->objWork.velocity.x == 0 && work->objWork.velocity.y == 0 && work->objWork.velocity.z == 0)
    {
        work->objWork.userTimer++;
        if (work->objWork.userTimer == BOSSF_CANNON_BOMB_TIME)
        {
            BossFBlast__Create(body, work->objWork.position.x, BOSSF_CANNON_FLOOR);
            work->objWork.userTimer = 0;
            BossF__PlaySfx(&work->objWork, BOSSF_SFX_DROP_BOMB);
            worker->recoil.y = -BOSSF_BOMB_RECOIL;

            // at the end of the deck, or of what a ship cannon leaves of it, it goes away
            if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
            {
                if (work->objWork.position.x - BOSSF_BOMBING_MARGIN < ((stage->flags & BOSSFSTAGE_FLAG_CANNON_A) != 0 ? BOSSF_BOMBING_LEFT_END_OUT : BOSSF_BOMBING_LEFT_END))
                {
                    BossFBodyCannon__Action_Leave(work);
                    return;
                }
            }
            else
            {
                if (work->objWork.position.x + BOSSF_BOMBING_MARGIN > ((stage->flags & BOSSFSTAGE_FLAG_CANNON_B) != 0 ? BOSSF_BOMBING_RIGHT_END_OUT : BOSSF_BOMBING_RIGHT_END))
                {
                    BossFBodyCannon__Action_Leave(work);
                    return;
                }
            }

            worker->speed     = BOSSF_BOMBING_SPEED;
            worker->turnSpeed = BOSSF_BOMBING_TURN;
            if (stage->phase > 2) // the last phase
            {
                worker->speed     = BOSSF_BOMBING_SPEED_LATE;
                worker->turnSpeed = BOSSF_BOMBING_TURN_LATE;
            }
        }
    }

    if (worker->recoil.y == 0)
    {
        NNS_G3dGeIdentity();
        NNS_G3dGeTexImageParam(GX_TEXFMT_NONE, GX_TEXGEN_NONE, GX_TEXSIZE_S8, GX_TEXSIZE_T8, GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_TRNS, 0);

        VecFx32 start = work->objWork.position;
        start.y       = -start.y;
        VecFx32 end;
        end.x = 0;
        end.y = 0;
        end.z = -BOSSF_SPARK_LENGTH;
        MTX_MultVec33(&end, &work->objWork.obj_3d->ani.work.rotation, &end);
        VEC_Subtract(&start, &end, &end);

        u32 color = BOSSF_SPARK_COLOR;
        if (work->objWork.userTimer == BOSSF_BOMB_WARN_TIME + 1)
            BossF__PlaySfx(&work->objWork, BOSSF_SFX_BOMB_READY);
        if (work->objWork.userTimer > BOSSF_BOMB_WARN_TIME)
        {
            if ((worker->sparkTimer & 4) == 0)
                color = BOSSF_SPARK_COLOR_WARN;
            worker->sparkTimer++;
        }
        BossFFX__DrawSpark(&start, &end, color, BOSSF_SPARK_POLYGON_ID);
    }

    // half a turn at a time, one way and then the other
    if (worker->recoil.y == 0 && worker->speed != 0)
    {
        if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
        {
            if ((work->objWork.userWork & 1) != 0)
            {
                work->objWork.dir.y += worker->turnSpeed;
                if (work->objWork.dir.y < 0x8000)
                {
                    work->objWork.dir.y = 0;
                    worker->speed       = 0;
                    work->objWork.userWork++;
                }
            }
            else
            {
                work->objWork.dir.y -= worker->turnSpeed;
                if (work->objWork.dir.y < 0x8000)
                {
                    work->objWork.dir.y = 0x8000;
                    worker->speed       = 0;
                    work->objWork.userWork++;
                }
            }
        }
        else
        {
            if ((work->objWork.userWork & 1) != 0)
            {
                work->objWork.dir.y -= worker->turnSpeed;
                if (work->objWork.dir.y > 0x8000)
                {
                    work->objWork.dir.y = 0;
                    worker->speed       = 0;
                    work->objWork.userWork++;
                }
            }
            else
            {
                work->objWork.dir.y += worker->turnSpeed;
                if (work->objWork.dir.y > 0x8000)
                {
                    work->objWork.dir.y = 0x8000;
                    worker->speed       = 0;
                    work->objWork.userWork++;
                }
            }
        }

        MtxFx33 rotY;
        MTX_RotX33(&work->objWork.obj_3d->ani.work.rotation, SinFX(work->objWork.dir.x), CosFX(work->objWork.dir.x));
        MTX_RotY33(&rotY, SinFX(work->objWork.dir.y), CosFX(work->objWork.dir.y));
        MTX_Concat33(&work->objWork.obj_3d->ani.work.rotation, &rotY, &work->objWork.obj_3d->ani.work.rotation);

        work->objWork.velocity.x = MultiplyFX(worker->speed, SinFX(work->objWork.dir.y));
        work->objWork.velocity.z = MultiplyFX(worker->speed, CosFX(work->objWork.dir.y));
    }
    else
    {
        work->objWork.velocity.x = 0;
        work->objWork.velocity.z = 0;
    }

    if ((worker->recoil.x | worker->recoil.y | worker->recoil.z) != 0)
    {
        work->objWork.offset = worker->recoil;
        worker->recoil.x     = ObjShiftSet(worker->recoil.x, 0, BOSSF_RECOIL_EASE);
        worker->recoil.y     = ObjShiftSet(worker->recoil.y, 0, BOSSF_RECOIL_EASE);
        worker->recoil.z     = ObjShiftSet(worker->recoil.z, 0, BOSSF_RECOIL_EASE);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x44
	ldr r1, =BossFStage__Singleton
	mov r7, r0
	ldr r0, [r1, #0]
	ldr r4, [r7, #0x11c]
	ldr r5, [r7, #0x124]
	bl GetTaskWork_
	mov r6, r0
	mov r0, r7
	mov r1, #0
	bl BossFShipLight__HandleVisibility
	ldr r0, [r7, #0x9c]
	mov r1, #0x200
	bl ObjSpdDownSet
	str r0, [r7, #0x9c]
	ldr r0, [r5, #0x84]
	cmp r0, #0
	ldreq r0, [r7, #0x98]
	cmpeq r0, #0
	ldreq r0, [r7, #0x9c]
	cmpeq r0, #0
	ldreq r0, [r7, #0xa0]
	cmpeq r0, #0
	bne _02171B68
	ldr r0, [r7, #0x2c]
	add r0, r0, #1
	str r0, [r7, #0x2c]
	cmp r0, #0x18
	bne _02171B68
	ldr r1, [r7, #0x44]
	mov r0, r4
	mov r2, #0x740000
	bl BossFBlast__Create
	mov r2, #0
	ldr r1, =0x00000123
	mov r0, r7
	str r2, [r7, #0x2c]
	bl BossF__PlaySfx
	mov r0, #0x20000
	rsb r0, r0, #0
	str r0, [r5, #0x84]
	ldr r0, [r7, #0x20]
	tst r0, #1
	ldr r0, [r6, #0x384]
	beq _02171B0C
	tst r0, #2
	ldr r0, [r7, #0x44]
	mov r1, #0x18000
	movne r1, #0x78000
	sub r0, r0, #0xa0000
	cmp r0, r1
	bge _02171B38
	mov r0, r7
	bl BossFBodyCannon__Action_Leave
	add sp, sp, #0x44
	ldmia sp!, {r4, r5, r6, r7, pc}
_02171B0C:
	tst r0, #4
	ldr r0, [r7, #0x44]
	mov r1, #0x2d8000
	movne r1, #0x278000
	add r0, r0, #0xa0000
	cmp r0, r1
	ble _02171B38
	mov r0, r7
	bl BossFBodyCannon__Action_Leave
	add sp, sp, #0x44
	ldmia sp!, {r4, r5, r6, r7, pc}
_02171B38:
	mov r0, #0xc000
	str r0, [r5, #0x8c]
	mov r0, #0x600
	strh r0, [r5, #0x90]
	add r0, r6, #0x500
	ldrh r0, [r0, #0x36]
	cmp r0, #2
	bls _02171B68
	mov r0, #0x10000
	str r0, [r5, #0x8c]
	mov r0, #0x800
	strh r0, [r5, #0x90]
_02171B68:
	ldr r0, [r5, #0x84]
	cmp r0, #0
	bne _02171C44
	mov r1, #0
	mov r2, r1
	mov r0, #0x15
	bl NNS_G3dGeBufferOP_N
	mov r3, #0x20000000
	add r1, sp, #4
	mov r0, #0x2a
	mov r2, #1
	str r3, [sp, #4]
	bl NNS_G3dGeBufferOP_N
	add r0, r7, #0x44
	mov r4, #0
	ldmia r0, {r0, r1, r2}
	add r6, sp, #0x38
	stmia r6, {r0, r1, r2}
	ldr r0, [sp, #0x3c]
	sub r3, r4, #0x800000
	rsb r1, r0, #0
	add r0, sp, #0x2c
	str r3, [sp, #0x34]
	str r4, [sp, #0x2c]
	str r4, [sp, #0x30]
	str r1, [sp, #0x3c]
	ldr r1, [r7, #0x12c]
	mov r2, r0
	add r1, r1, #0x24
	bl MTX_MultVec33
	add r1, sp, #0x2c
	mov r0, r6
	mov r2, r1
	bl VEC_Subtract
	ldr r0, [r7, #0x2c]
	ldr r4, =0x0000047C
	cmp r0, #0xb
	bne _02171C0C
	mov r0, r7
	mov r1, #0xb9
	bl BossF__PlaySfx
_02171C0C:
	ldr r0, [r7, #0x2c]
	cmp r0, #0xa
	ble _02171C30
	ldrh r0, [r5, #0x70]
	tst r0, #4
	ldrh r0, [r5, #0x70]
	ldreq r4, =0x00007FFF
	add r0, r0, #1
	strh r0, [r5, #0x70]
_02171C30:
	add r0, sp, #0x38
	add r1, sp, #0x2c
	mov r2, r4
	mov r3, #0x14
	bl BossFFX__DrawSpark
_02171C44:
	ldr r0, [r5, #0x84]
	cmp r0, #0
	bne _02171E28
	ldr r0, [r5, #0x8c]
	cmp r0, #0
	beq _02171E28
	ldr r0, [r7, #0x20]
	tst r0, #1
	ldr r0, [r7, #0x28]
	beq _02171CE0
	tst r0, #1
	ldrh r1, [r7, #0x32]
	ldrsh r0, [r5, #0x90]
	beq _02171CAC
	add r0, r1, r0
	strh r0, [r7, #0x32]
	ldrh r0, [r7, #0x32]
	cmp r0, #0x8000
	bhs _02171D50
	mov r0, #0
	strh r0, [r7, #0x32]
	str r0, [r5, #0x8c]
	ldr r0, [r7, #0x28]
	add r0, r0, #1
	str r0, [r7, #0x28]
	b _02171D50
_02171CAC:
	sub r0, r1, r0
	strh r0, [r7, #0x32]
	ldrh r0, [r7, #0x32]
	cmp r0, #0x8000
	bhs _02171D50
	mov r0, #0x8000
	strh r0, [r7, #0x32]
	mov r0, #0
	str r0, [r5, #0x8c]
	ldr r0, [r7, #0x28]
	add r0, r0, #1
	str r0, [r7, #0x28]
	b _02171D50
_02171CE0:
	tst r0, #1
	ldrh r1, [r7, #0x32]
	ldrsh r0, [r5, #0x90]
	beq _02171D20
	sub r0, r1, r0
	strh r0, [r7, #0x32]
	ldrh r0, [r7, #0x32]
	cmp r0, #0x8000
	bls _02171D50
	mov r0, #0
	strh r0, [r7, #0x32]
	str r0, [r5, #0x8c]
	ldr r0, [r7, #0x28]
	add r0, r0, #1
	str r0, [r7, #0x28]
	b _02171D50
_02171D20:
	add r0, r1, r0
	strh r0, [r7, #0x32]
	ldrh r0, [r7, #0x32]
	cmp r0, #0x8000
	bls _02171D50
	mov r0, #0x8000
	strh r0, [r7, #0x32]
	mov r0, #0
	str r0, [r5, #0x8c]
	ldr r0, [r7, #0x28]
	add r0, r0, #1
	str r0, [r7, #0x28]
_02171D50:
	ldrh r0, [r7, #0x30]
	ldr r2, =FX_SinCosTable_
	ldr r3, [r7, #0x12c]
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotX33_
	ldrh r1, [r7, #0x32]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #8
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r4, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r4]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	ldr r2, [r7, #0x12c]
	add r1, sp, #8
	add r0, r2, #0x24
	add r2, r2, #0x24
	bl MTX_Concat33
	ldrh r0, [r7, #0x32]
	ldr r2, =FX_SinCosTable_
	ldr r1, [r5, #0x8c]
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	ldrsh r0, [r2, r0]
	smull r3, r0, r1, r0
	adds r1, r3, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r7, #0x98]
	ldrh r0, [r7, #0x32]
	ldr r1, [r5, #0x8c]
	mov r0, r0, asr #4
	mov r0, r0, lsl #1
	add r0, r0, #1
	mov r0, r0, lsl #1
	ldrsh r0, [r2, r0]
	smull r2, r0, r1, r0
	adds r1, r2, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r1, [r7, #0xa0]
	b _02171E34
_02171E28:
	mov r0, #0
	str r0, [r7, #0x98]
	str r0, [r7, #0xa0]
_02171E34:
	ldr r1, [r5, #0x80]
	ldr r0, [r5, #0x84]
	ldr r2, [r5, #0x88]
	orr r0, r1, r0
	orrs r0, r2, r0
	addeq sp, sp, #0x44
	ldmeqia sp!, {r4, r5, r6, r7, pc}
	add r0, r5, #0x80
	add r3, r7, #0x50
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, #0x100
	str r0, [sp]
	mov r1, #0
	ldr r0, [r5, #0x80]
	mov r3, r1
	mov r2, #3
	bl ObjShiftSet
	mov r1, #0
	str r0, [r5, #0x80]
	mov r0, #0x100
	str r0, [sp]
	ldr r0, [r5, #0x84]
	mov r3, r1
	mov r2, #3
	bl ObjShiftSet
	mov r1, #0
	str r0, [r5, #0x84]
	mov r0, #0x100
	str r0, [sp]
	ldr r0, [r5, #0x88]
	mov r2, #3
	mov r3, r1
	bl ObjShiftSet
	str r0, [r5, #0x88]
	add sp, sp, #0x44
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// a flying cannon goes away
NONMATCH_FUNC void BossFBodyCannon__Action_Leave(GameObjectTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(&work->objWork, BossFBodyCannon__State_Leave);
    work->objWork.userTimer = 0;
    work->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
#else
    // clang-format off
	ldr r2, =BossFBodyCannon__State_Leave
	mov r1, #0
	str r2, [r0, #0xf4]
	str r1, [r0, #0x2c]
	ldr r1, [r0, #0x20]
	bic r1, r1, #1
	str r1, [r0, #0x20]
	bx lr
// clang-format on
#endif
}

// waits a moment and leaves upwards
NONMATCH_FUNC void BossFBodyCannon__State_Leave(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFBodyCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFBodyCannonWorker);

    BossFShipLight__HandleVisibility(&work->objWork, FALSE);

    if ((worker->recoil.x | worker->recoil.y | worker->recoil.z) != 0)
    {
        work->objWork.offset = worker->recoil;
        worker->recoil.x     = ObjShiftSet(worker->recoil.x, 0, BOSSF_RECOIL_EASE);
        worker->recoil.y     = ObjShiftSet(worker->recoil.y, 0, BOSSF_RECOIL_EASE);
        worker->recoil.z     = ObjShiftSet(worker->recoil.z, 0, BOSSF_RECOIL_EASE);
    }

    work->objWork.userTimer++;
    if (work->objWork.userTimer > BOSSF_CANNON_BOMB_TIME)
        work->objWork.velocity.y = ObjSpdUpSet(work->objWork.velocity.y, -BOSSF_CANNON_BRAKE * 2, BOSSF_CANNON_SPEED / 2);

    if (work->objWork.position.y < BOSSF_CANNON_TOP)
        BossFBodyCannon__Action_Return(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	mov r1, #0
	bl BossFShipLight__HandleVisibility
	ldr r1, [r4, #0x80]
	ldr r0, [r4, #0x84]
	ldr r2, [r4, #0x88]
	orr r0, r1, r0
	orrs r0, r2, r0
	beq _02171F9C
	add r0, r4, #0x80
	add r3, r5, #0x50
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, #0x100
	str r0, [sp]
	mov r1, #0
	ldr r0, [r4, #0x80]
	mov r3, r1
	mov r2, #3
	bl ObjShiftSet
	mov r1, #0
	str r0, [r4, #0x80]
	mov r0, #0x100
	str r0, [sp]
	ldr r0, [r4, #0x84]
	mov r3, r1
	mov r2, #3
	bl ObjShiftSet
	mov r1, #0
	str r0, [r4, #0x84]
	mov r0, #0x100
	str r0, [sp]
	ldr r0, [r4, #0x88]
	mov r2, #3
	mov r3, r1
	bl ObjShiftSet
	str r0, [r4, #0x88]
_02171F9C:
	ldr r0, [r5, #0x2c]
	add r0, r0, #1
	str r0, [r5, #0x2c]
	cmp r0, #0x18
	ble _02171FC8
	mov r1, #0x400
	ldr r0, [r5, #0x9c]
	rsb r1, r1, #0
	mov r2, #0x8000
	bl ObjSpdUpSet
	str r0, [r5, #0x9c]
_02171FC8:
	ldr r0, [r5, #0x48]
	cmp r0, #0x3e8000
	ldmgeia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl BossFBodyCannon__Action_Return
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// comes back to the body from above the screen
NONMATCH_FUNC void BossFBodyCannon__Action_Return(GameObjectTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(&work->objWork, BossFBodyCannon__State_Return);
    work->objWork.userTimer  = 0;
    work->objWork.velocity.x = 0;
    work->objWork.velocity.y = BOSSF_CANNON_SPEED;
    work->objWork.velocity.z = 0;
    work->objWork.position.y = BOSSF_CANNON_FLY_HEIGHT;
    MTX_Identity33(&work->objWork.obj_3d->ani.work.rotation);
    work->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =BossFBodyCannon__State_Return
	mov r4, r0
	str r1, [r4, #0xf4]
	mov r1, #0
	str r1, [r4, #0x2c]
	str r1, [r4, #0x98]
	mov r0, #0x10000
	str r0, [r4, #0x9c]
	ldr r0, =0x001C2000
	str r1, [r4, #0xa0]
	str r0, [r4, #0x48]
	ldr r0, [r4, #0x12c]
	add r0, r0, #0x24
	bl MTX_Identity33_
	ldr r0, [r4, #0x20]
	bic r0, r0, #0x20
	str r0, [r4, #0x20]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// comes down into its place
NONMATCH_FUNC void BossFBodyCannon__State_Return(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *bodyWorker = GetStageTaskWorker(work->objWork.parentObj, BossFWorker);

    MtxFx43 *matrix = BossF__IsLeftPart(work) ? &bodyWorker->cannonMatrix[0] : &bodyWorker->cannonMatrix[1];

    work->objWork.position.x = matrix->m[3][0];
    work->objWork.position.z = matrix->m[3][2];

    work->objWork.obj_3d->ani.work.rotation = *(FXMatrix33 *)matrix;
    work->objWork.obj_3d->ani.work.scale.x  = 0x1000;
    work->objWork.obj_3d->ani.work.scale.y  = 0x1000;
    work->objWork.obj_3d->ani.work.scale.z  = 0x1000;

    fx32 height = -matrix->m[3][1];
    if (work->objWork.position.y + work->objWork.velocity.y >= height)
    {
        work->objWork.position.y = height;
        work->objWork.shakeTimer = BOSSF_LAND_SHAKE;
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
        work->objWork.userFlag &= ~BOSSF_PART_DETACHED;
        work->objWork.velocity.y = 0;
        work->objWork.dir.x      = 0;
        work->objWork.dir.y      = 0;
        work->objWork.dir.z      = 0;
        BossF__PlaySfx(&work->objWork, BOSSF_SFX_LAND);
        BossFBodyCannon__Action_Attached(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r4, r0
	ldr r1, [r4, #0x11c]
	ldr r5, [r1, #0x124]
	bl BossF__IsLeftPart
	cmp r0, #0
	addne ip, r5, #0x2a8
	addeq ip, r5, #0x2d8
	ldr r0, [ip, #0x24]
	mov r6, ip
	str r0, [r4, #0x44]
	ldr r0, [ip, #0x2c]
	mov lr, #0x1000
	str r0, [r4, #0x4c]
	ldr r5, [r4, #0x12c]
	ldmia r6!, {r0, r1, r2, r3}
	add r5, r5, #0x24
	stmia r5!, {r0, r1, r2, r3}
	ldmia r6!, {r0, r1, r2, r3}
	stmia r5!, {r0, r1, r2, r3}
	ldr r0, [r6, #0]
	str r0, [r5]
	ldr r0, [r4, #0x12c]
	str lr, [r0, #0x18]
	str lr, [r0, #0x1c]
	str lr, [r0, #0x20]
	ldr r2, [ip, #0x28]
	ldr r1, [r4, #0x48]
	ldr r0, [r4, #0x9c]
	rsb r2, r2, #0
	add r0, r1, r0
	cmp r0, r2
	ldmltia sp!, {r4, r5, r6, pc}
	str r2, [r4, #0x48]
	mov r0, #0x10000
	str r0, [r4, #4]
	ldr r0, [r4, #0x1c]
	mov r2, #0
	orr r0, r0, #0x2000
	str r0, [r4, #0x1c]
	ldr r1, [r4, #0x24]
	mov r0, r4
	bic r1, r1, #1
	str r1, [r4, #0x24]
	str r2, [r4, #0x9c]
	strh r2, [r4, #0x30]
	strh r2, [r4, #0x32]
	mov r1, #0x50
	strh r2, [r4, #0x34]
	bl BossF__PlaySfx
	mov r0, r4
	bl BossFBodyCannon__Action_Attached
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// a bomb of the body hits the deck: a column of explosions, that hurts
NONMATCH_FUNC void BossFBlast__Create(StageTask *body, fx32 x, fx32 y)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(BOSSF_PRIORITY_BLAST, TASK_GROUP(2));
    StageTask__SetType(work, BOSSF_BLAST_OBJ_TYPE);
    SetTaskPauseLevel(work->taskRef, 0);
    StageTask__AllocateWorker(work, sizeof(BossFBlastWorker));
    ObjObjectAction3dBACLoad(work, NULL, "bsef_bomb.bac", 0xFFFF, 0xFFFF, NULL, gGameArchiveStage);
    work->obj_2dIn3d->ani.work.matrixOpIDs[0] = MATRIX_OP_SET_CAMERA_ROT_33;
    work->obj_2dIn3d->ani.work.matrixOpIDs[1] = MATRIX_OP_FLUSH_P_CAMERA3D;
    SetTaskOutFunc(work, BossFBlast__Draw);
    work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION | STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    work->displayFlag |= DISPLAY_FLAG_SCREEN_RELATIVE | DISPLAY_FLAG_DISABLE_ROTATION;
    work->moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    StageTask__SetParent(work, body, 0);
    work->position.x = x;
    work->position.y = y;
    work->position.z = 0;

    StageTask__InitCollider(work, NULL, 0, STAGE_TASK_COLLIDER_FLAGS_NONE);
    OBS_RECT_WORK *collider = StageTask__GetCollider(work, 0);
    ObjRect__SetAttackStat(collider, OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetDefenceStat(collider, OBS_RECT_ATTR_NO_HIT(0), 0);
    ObjRect__SetBox2D(&collider->rect, -BOSSF_BLAST_HALF_WIDTH_A, -BOSSF_BLAST_HEIGHT, BOSSF_BLAST_HALF_WIDTH_A, 0);
    collider->parent = work;
    ObjRect__SetGroupFlags(collider, 2, 1);

    StageTask__InitCollider(work, NULL, 1, STAGE_TASK_COLLIDER_FLAGS_NONE);
    collider = StageTask__GetCollider(work, 1);
    ObjRect__SetAttackStat(collider, OBS_RECT_WORK_ATTR_BODY, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetDefenceStat(collider, OBS_RECT_ATTR_NO_HIT(0), 0);
    ObjRect__SetBox2D(&collider->rect, -BOSSF_BLAST_HALF_WIDTH_B, -BOSSF_BLAST_HEIGHT, BOSSF_BLAST_HALF_WIDTH_B, 0);
    collider->parent = work;
    ObjRect__SetGroupFlags(collider, 1, 2);

    StageTask__InitSeqPlayer(work);
    BossFBlast__Action_Init(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r7, r0
	mov r6, r1
	mov r0, #0x1500
	mov r1, #2
	mov r5, r2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r1, #6
	bl StageTask__SetType
	ldr r0, [r4, #0x120]
	mov r1, #0
	bl SetTaskPauseLevel
	mov r0, r4
	mov r1, #0x70
	bl StageTask__AllocateWorker
	ldr r3, =0x0000FFFF
	mov r1, #0
	str r3, [sp]
	str r1, [sp, #4]
	ldr r2, =gGameArchiveStage
	mov r0, r4
	ldr ip, [r2]
	ldr r2, =aBsefBombBac_1
	str ip, [sp, #8]
	bl ObjObjectAction3dBACLoad
	mov r1, r7
	mov r2, #0x1d
	ldr r0, [r4, #0x134]
	mov r3, #7
	strb r2, [r0, #0xa]
	ldr r2, [r4, #0x134]
	ldr r0, =BossFBlast__Draw
	strb r3, [r2, #0xb]
	str r0, [r4, #0xfc]
	ldr r2, [r4, #0x18]
	mov r0, r4
	orr r2, r2, #0x12
	str r2, [r4, #0x18]
	ldr r3, [r4, #0x20]
	mov r2, #0
	orr r3, r3, #0x180
	str r3, [r4, #0x20]
	ldr r3, [r4, #0x1c]
	orr r3, r3, #0x100
	str r3, [r4, #0x1c]
	bl StageTask__SetParent
	str r6, [r4, #0x44]
	str r5, [r4, #0x48]
	mov r1, #0
	str r1, [r4, #0x4c]
	mov r0, r4
	mov r2, r1
	mov r3, r1
	bl StageTask__InitCollider
	mov r0, r4
	mov r1, #0
	bl StageTask__GetCollider
	mov r6, r0
	mov r1, #2
	mov r2, #0x40
	bl ObjRect__SetAttackStat
	mov r0, r6
	ldr r1, =0x0000FFFF
	mov r2, #0
	bl ObjRect__SetDefenceStat
	mov r2, #0
	str r2, [sp]
	mov r0, r6
	sub r1, r2, #0x18
	sub r2, r2, #0xb4
	mov r3, #0x18
	bl ObjRect__SetBox2D
	mov r1, #0
	ldr r5, =0x00000102
	str r4, [r6, #0x1c]
	mov r0, r4
	mov r3, r1
	mov r2, #1
	strh r5, [r6, #0x34]
	bl StageTask__InitCollider
	mov r0, r4
	mov r1, #1
	bl StageTask__GetCollider
	mov r1, #1
	mov r2, #0x40
	mov r5, r0
	bl ObjRect__SetAttackStat
	ldr r1, =0x0000FFFF
	mov r0, r5
	mov r2, #0
	bl ObjRect__SetDefenceStat
	mov r2, #0
	str r2, [sp]
	mov r0, r5
	sub r1, r2, #0x20
	sub r2, r2, #0xb4
	mov r3, #0x20
	bl ObjRect__SetBox2D
	str r4, [r5, #0x1c]
	ldr r1, =0x00000201
	mov r0, r4
	strh r1, [r5, #0x34]
	bl StageTask__InitSeqPlayer
	mov r0, r4
	bl BossFBlast__Action_Init
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// draws the four explosions of a column, moving them on; the animation advances once
NONMATCH_FUNC void BossFBlast__Draw(void)
{
#ifdef NON_MATCHING
    StageTask *work          = TaskGetWorkCurrent(StageTask);
    BossFBlastWorker *worker = GetStageTaskWorker(work, BossFBlastWorker);

    VecFx32 position = work->position;
    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_UPDATE;

    for (u16 i = 0; i < BOSSF_BLAST_COUNT; i++)
    {
        work->position = worker->position[i];
        VEC_Add(&worker->position[i], &worker->velocity[i], &worker->position[i]);
        work->scale.x = work->scale.y = work->scale.z = worker->scale[i];
        StageTask__Draw(work);
        work->displayFlag |= DISPLAY_FLAG_DISABLE_UPDATE;
    }

    work->position = position;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #0xc
	bl GetCurrentTaskWork_
	mov r6, r0
	ldr r7, [r6, #0x124]
	add r5, r6, #0x44
	add r3, sp, #0
	ldmia r5, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r6, #0x20]
	mov r8, #0
	bic r0, r0, #0x1000
	str r0, [r6, #0x20]
	add r4, r7, #0x30
	mov r9, #0xc
_02172314:
	mul ip, r8, r9
	add r3, r7, ip
	ldmia r3, {r0, r1, r2}
	stmia r5, {r0, r1, r2}
	mov r0, r3
	mov r2, r3
	add r1, r4, ip
	bl VEC_Add
	add r0, r7, r8, lsl #2
	ldr r1, [r0, #0x60]
	mov r0, r6
	str r1, [r6, #0x38]
	str r1, [r6, #0x3c]
	str r1, [r6, #0x40]
	bl StageTask__Draw
	add r0, r8, #1
	ldr r1, [r6, #0x20]
	mov r0, r0, lsl #0x10
	orr r1, r1, #0x1000
	mov r8, r0, lsr #0x10
	str r1, [r6, #0x20]
	cmp r8, #4
	blo _02172314
	add r0, sp, #0
	add r3, r6, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// where the four explosions of a column start and how they drift
NONMATCH_FUNC void BossFBlast__Action_Init(StageTask *work)
{
#ifdef NON_MATCHING
    BossFBlastWorker *worker = GetStageTaskWorker(work, BossFBlastWorker);

    SetTaskState(work, BossFBlast__State_Active);
    work->userTimer = 0;

    worker->position[0].x = work->position.x;
    worker->position[0].y = work->position.y - 0x20000;
    worker->position[0].z = 0;
    worker->velocity[0].x = 0;
    worker->velocity[0].y = -0x1000;
    worker->velocity[0].z = 0;
    worker->scale[0]      = 0x2800;

    worker->position[1].x = work->position.x + ((8 - (mtMathRand() & 0xF)) << 12);
    worker->position[1].y = work->position.y - 0x50000;
    worker->position[1].z = -0x1000;
    worker->velocity[1].x = 0x800 - (mtMathRand() & 0xFFF);
    worker->velocity[1].y = -0x2000;
    worker->velocity[1].z = 0;
    worker->scale[1]      = 0x1C00;

    worker->position[2].x = work->position.x + ((0x10 - (mtMathRand() & 0x1F)) << 12);
    worker->position[2].y = work->position.y - 0x6E000;
    worker->position[2].z = -0x2000;
    worker->velocity[2].x = 0x1000 - (mtMathRand() & 0x1FFF);
    worker->velocity[2].y = -0x3000 - (mtMathRand() & 0x7FF);
    worker->velocity[2].z = 0;
    worker->scale[2]      = 0x1800;

    worker->position[3].x = work->position.x + ((0x10 - (mtMathRand() & 0x1F)) << 12);
    worker->position[3].y = work->position.y - 0x82000;
    worker->position[3].z = -0x3000;
    worker->velocity[3].x = 0x1000 - (mtMathRand() & 0x1FFF);
    worker->velocity[3].y = -0x4000 - (mtMathRand() & 0x7FF);
    worker->velocity[3].z = 0;
    worker->scale[3]      = 0x1C00;

    ShakeScreen(SCREENSHAKE_BIG_MIDDLE);

    BossFX3D *smoke = BossFX__CreateRexRage(BOSSFX3D_FLAG_NONE, work->position.x, -work->position.y, work->position.z);
    if (smoke != NULL)
    {
        smoke->state           = (BossFX3DState)BossFFX__State_VisibleLower;
        smoke->objWork.scale.x = BOSSF_BLAST_SMOKE_SCALE;
        smoke->objWork.scale.y = BOSSF_BLAST_SMOKE_SCALE;
        smoke->objWork.scale.z = BOSSF_BLAST_SMOKE_SCALE;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	mov r4, r0
	ldr r8, [r4, #0x124]
	ldr r0, =BossFBlast__State_Active
	mov r7, #0
	str r0, [r4, #0xf4]
	str r7, [r4, #0x2c]
	ldr r0, [r4, #0x48]
	ldr r1, [r4, #0x44]
	sub r0, r0, #0x20000
	str r1, [r8]
	stmib r8, {r0, r7}
	str r7, [r8, #0x30]
	sub r5, r7, #0x1000
	str r5, [r8, #0x34]
	mov lr, #0x2800
	str r7, [r8, #0x38]
	str lr, [r8, #0x60]
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	ldr ip, [r4, #0x44]
	mla r6, r3, r0, r1
	mov r3, r6, lsr #0x10
	mov r3, r3, lsl #0x10
	mla r10, r6, r0, r1
	mov r3, r3, lsr #0x10
	and r6, r3, #0xf
	ldr r3, [r4, #0x48]
	rsb r11, r6, #8
	mov r6, r10, lsr #0x10
	add ip, ip, r11, lsl #12
	str r10, [r2]
	ldr r9, =0x00000FFF
	mov r6, r6, lsl #0x10
	str ip, [r8, #0xc]
	sub r3, r3, #0x50000
	str r3, [r8, #0x10]
	and r6, r9, r6, lsr #16
	rsb r3, r6, #0x800
	str r5, [r8, #0x14]
	str r3, [r8, #0x3c]
	sub r6, lr, #0x4800
	str r6, [r8, #0x40]
	mov r11, #0x1c00
	str r7, [r8, #0x44]
	str r11, [r8, #0x64]
	ldr r10, [r2, #0]
	ldr r5, [r4, #0x48]
	mla r3, r10, r0, r1
	mla ip, r3, r0, r1
	mla r10, ip, r0, r1
	mov r3, r3, lsr #0x10
	mov r3, r3, lsl #0x10
	mov r3, r3, lsr #0x10
	and lr, r3, #0x1f
	ldr r3, [r4, #0x44]
	rsb lr, lr, #0x10
	mov ip, ip, lsr #0x10
	add lr, r3, lr, lsl #12
	mov r3, r10, lsr #0x10
	str r10, [r2]
	mov ip, ip, lsl #0x10
	add r10, r9, #0x1000
	and ip, r10, ip, lsr #16
	mov r3, r3, lsl #0x10
	sub r10, r9, #0x800
	and r10, r10, r3, lsr #16
	sub r3, r11, #0x4c00
	str lr, [r8, #0x18]
	sub r5, r5, #0x6e000
	str r5, [r8, #0x1c]
	sub r3, r3, r10
	rsb r5, ip, #0x1000
	str r6, [r8, #0x20]
	str r5, [r8, #0x48]
	str r3, [r8, #0x4c]
	mov r6, #0x1800
	str r7, [r8, #0x50]
	str r6, [r8, #0x68]
	ldr r3, [r2, #0]
	ldr r5, [r4, #0x48]
	mla ip, r3, r0, r1
	mla r3, ip, r0, r1
	mla r10, r3, r0, r1
	mov r0, ip, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #0x1f
	ldr r1, [r4, #0x44]
	rsb r0, r0, #0x10
	mov ip, r3, lsr #0x10
	add r0, r1, r0, lsl #12
	str r10, [r2]
	str r0, [r8, #0x24]
	sub r5, r5, #0x82000
	str r5, [r8, #0x28]
	sub r5, r6, #0x4800
	mov r3, r10, lsr #0x10
	mov r0, ip, lsl #0x10
	add r1, r9, #0x1000
	and r2, r1, r0, lsr #16
	mov r0, r3, lsl #0x10
	sub r1, r9, #0x800
	and r1, r1, r0, lsr #16
	sub r0, r6, #0x5800
	str r5, [r8, #0x2c]
	rsb r2, r2, #0x1000
	str r2, [r8, #0x54]
	sub r0, r0, r1
	str r0, [r8, #0x58]
	str r7, [r8, #0x5c]
	str r11, [r8, #0x6c]
	mov r0, #9
	bl ShakeScreen
	ldr r0, [r4, #0x48]
	ldr r1, [r4, #0x44]
	rsb r2, r0, #0
	ldr r3, [r4, #0x4c]
	mov r0, r7
	bl BossFX__CreateRexRage
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r2, =BossFFX__State_VisibleLower
	mov r1, #0xe00
	str r2, [r0, #0x2e4]
	str r1, [r0, #0x38]
	str r1, [r0, #0x3c]
	str r1, [r0, #0x40]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// hurts for a few frames and is gone when the animation ends
NONMATCH_FUNC void BossFBlast__State_Active(StageTask *work)
{
#ifdef NON_MATCHING
    switch (work->userTimer)
    {
        case 1:
            work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
            BossF__PlaySfx(work, BOSSF_SFX_EXPLOSION);
            break;

        case 4:
            work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
            break;
    }

    if ((work->displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;

    work->userTimer++;
    BossFShipLight__HandleVisibility(work, TRUE);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x2c]
	cmp r1, #1
	beq _021725D4
	cmp r1, #4
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #2
	streq r0, [r4, #0x18]
	b _021725E8
_021725D4:
	ldr r2, [r4, #0x18]
	mov r1, #0xc2
	bic r2, r2, #2
	str r2, [r4, #0x18]
	bl BossF__PlaySfx
_021725E8:
	ldr r0, [r4, #0x20]
	tst r0, #8
	ldrne r0, [r4, #0x18]
	orrne r0, r0, #4
	strne r0, [r4, #0x18]
	ldr r1, [r4, #0x2c]
	mov r0, r4
	add r2, r1, #1
	mov r1, #1
	str r2, [r4, #0x2c]
	bl BossFShipLight__HandleVisibility
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// frees a ship cannon's sound and, with the left one, its model
NONMATCH_FUNC void BossFShipCannon__Destructor(Task *task)
{
#ifdef NON_MATCHING
    GameObjectTask *work          = TaskGetWork(task, GameObjectTask);
    BossFShipCannonWorker *worker = GetStageTaskWorker(&work->objWork, BossFShipCannonWorker);

    if (worker->sndHandle != NULL)
        NNS_SndHandleReleaseSeq(worker->sndHandle);

    if (BossF__IsLeftPart(work))
    {
        ObjDataRelease(work->objWork.obj_3d->file[B3D_RESOURCE_MODEL]);
        work->objWork.obj_3d->resources[B3D_RESOURCE_MODEL] = NULL;
    }

    GameObject__Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	ldr r0, [r4, #0x124]
	ldr r0, [r0, #0x54]
	cmp r0, #0
	beq _0217263C
	bl NNS_SndHandleReleaseSeq
_0217263C:
	mov r0, r4
	bl BossF__IsLeftPart
	cmp r0, #0
	beq _02172664
	ldr r0, [r4, #0x12c]
	ldr r0, [r0, #0x15c]
	bl ObjDataRelease
	ldr r0, [r4, #0x12c]
	mov r1, #0
	str r1, [r0, #0x144]
_02172664:
	mov r0, r5
	bl GameObject__Destructor
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}
