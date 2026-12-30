#include <stage/boss/bossF.h>
#include <stage/boss/bossFX.h>
#include <stage/boss/bossPlayerHelpers.h>
#include <stage/core/bgmManager.h>
#include <stage/core/hud.h>
#include <stage/player/player.h>
#include <game/game/gameState.h>
#include <game/stage/gameSystem.h>
#include <game/stage/bossHelpers.h>
#include <game/stage/stageAssets.h>
#include <game/graphics/drawFadeTask.h>
#include <game/graphics/screenEffect.h>
#include <game/graphics/screenShake.h>
#include <game/audio/audio_zone.h>
#include <game/object/obj.h>
#include <game/object/objectManager.h>
#include <game/object/objRect.h>
#include <game/math/mtMath.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSSF_SPAWN_MISSILE_GREEN 0x13D
#define BOSSF_SPAWN_MISSILE_RED   0x13E // the one that can be sent back

// where the robot stands: in front of the ship, or backed away from it
#define BOSSF_ROBOT_X       0x178000
#define BOSSF_ROBOT_NEAR_Y  0x794000
#define BOSSF_ROBOT_NEAR_Z  (-0x140000)
#define BOSSF_ROBOT_FAR_Y   0x564000
#define BOSSF_ROBOT_FAR_Z   (-0x3D4000)
#define BOSSF_RAMPAGE_Y     0x71C000
#define BOSSF_RAMPAGE_Z     (-0x168000)
#define BOSSF_SINK_Y_A      0x744000 // how far the robot comes down at each blow of the final beam
#define BOSSF_SINK_Y_B      0x758000
#define BOSSF_SINK_Y_C      0x77C000

#define BOSSF_DECK_Y        0x740000 // the deck of the ship
#define BOSSF_DECK_LEFT     0x30000  // the ends of the deck the guns sweep,
#define BOSSF_DECK_RIGHT    0x2C0000
#define BOSSF_DECK_LEFT_IN  0xB4000 // and the ends once a ship cannon is called
#define BOSSF_DECK_RIGHT_IN 0x23C000

#define BOSSF_HITS_MAX      5 // hits of a run that change the damage
#define BOSSF_HITS_END      6 // hits after which the robot shakes the player off
#define BOSSF_SHAKEOFF_Y    0x44C000 // the player this high is shaken off too
#define BOSSF_CANNON_SHOTS_MAX 4

// --------------------
// ENUMS
// --------------------

// BossFStage.action, as the robot's idle state reads it
enum BossFBodyAction_
{
    BOSSFBODY_ACTION_MISSILES      = 1,
    BOSSFBODY_ACTION_ARM_SWING     = 2,
    BOSSFBODY_ACTION_VULCAN        = 3,
    BOSSFBODY_ACTION_BOMBARD       = 4,
    BOSSFBODY_ACTION_ARM_LAUNCH    = 5,
    BOSSFBODY_ACTION_CANNON_ATTACK = 6,
    BOSSFBODY_ACTION_RETREAT       = 7,
    BOSSFBODY_ACTION_APPROACH      = 8,
};

// the animations of the body's model
enum BossFBodyAnim_
{
    BOSSFBODY_ANIM_IDLE_FAR      = 0,
    BOSSFBODY_ANIM_IDLE_NEAR     = 1,
    BOSSFBODY_ANIM_SWING_R       = 2,  // raise the arm
    BOSSFBODY_ANIM_SWING_R_AIM   = 3,
    BOSSFBODY_ANIM_SWING_R_WIND  = 4,
    BOSSFBODY_ANIM_SWING_R_HIT   = 5,
    BOSSFBODY_ANIM_SWING_R_BACK  = 6,  // and 7, the one after a knock
    BOSSFBODY_ANIM_SWING_R_DOWN  = 7,
    BOSSFBODY_ANIM_SWING_L       = 8,  // the same six with the other arm
    BOSSFBODY_ANIM_SWING_L_AIM   = 9,
    BOSSFBODY_ANIM_SWING_L_WIND  = 10,
    BOSSFBODY_ANIM_SWING_L_HIT   = 11,
    BOSSFBODY_ANIM_SWING_L_BACK  = 12,
    BOSSFBODY_ANIM_SWING_L_DOWN  = 13,
    BOSSFBODY_ANIM_BOMBARD_START = 14,
    BOSSFBODY_ANIM_BOMBARD_AIM   = 15,
    BOSSFBODY_ANIM_BOMBARD_FIRE  = 16,
    BOSSFBODY_ANIM_BOMBARD_END   = 17,
    BOSSFBODY_ANIM_BOMBARD_AGAIN = 18,
    BOSSFBODY_ANIM_VULCAN_START  = 19,
    BOSSFBODY_ANIM_VULCAN_AIM    = 20,
    BOSSFBODY_ANIM_VULCAN_FIRE   = 21,
    BOSSFBODY_ANIM_VULCAN_END    = 22,
    BOSSFBODY_ANIM_MISSILE_OPEN  = 23,
    BOSSFBODY_ANIM_MISSILE_HOLD  = 24,
    BOSSFBODY_ANIM_MISSILE_CLOSE = 25,
    BOSSFBODY_ANIM_DAMAGE        = 26,
    BOSSFBODY_ANIM_DAMAGE_RUN    = 27,
    BOSSFBODY_ANIM_SHAKEOFF      = 28,
    BOSSFBODY_ANIM_LASTSTAND     = 29,
    BOSSFBODY_ANIM_BEAM          = 30,
    BOSSFBODY_ANIM_RETREAT       = 31,
    BOSSFBODY_ANIM_LAUNCH_R      = 32,
    BOSSFBODY_ANIM_LAUNCH_L      = 33,
};

// --------------------
// MACROS
// --------------------

#define BOSSF_ROT_X(work, angle) MTX_RotX33(&(work)->objWork.obj_3d->ani.work.rotation.nnMtx, FX_SinIdx(angle), FX_CosIdx(angle))
#define BOSSF_ROT_Y(work, angle) MTX_RotY33(&(work)->objWork.obj_3d->ani.work.rotation.nnMtx, FX_SinIdx(angle), FX_CosIdx(angle))
#define BOSSF_FRAME(work)        ((work)->objWork.obj_3d->ani.currentAnimObj[B3D_ANIM_JOINT_ANIM]->frame)

// --------------------
// VARIABLES
// --------------------

#ifdef NON_MATCHING
const fx32 BossF__sHitDamageScale[BOSSF_HITS_END] = { FLOAT_TO_FX32(1.0), 819, 614, 614, 614, 409 };
const VecFx32 BossF__sBombLineVelocity = { FLOAT_TO_FX32(3.0), FLOAT_TO_FX32(-1.0), FLOAT_TO_FX32(3.0) };
const VecFx32 BossF__sVulcanForward = { FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(16.0) };
const s8 BossF__sMissileLeft[8] = { 0, 16, 32, 8, 16, 0, 24, 32 };
#else
extern const fx32 BossF__sHitDamageScale[BOSSF_HITS_END]; // damage of the head by the hits of the run so far
extern const VecFx32 BossF__sBombLineVelocity;
extern const VecFx32 BossF__sVulcanForward;
extern const s8 BossF__sMissileLeft[8];
#endif

// --------------------
// FUNCTIONS
// --------------------

// turns the left vulcan of the body to its pitch while the model is drawn
NONMATCH_FUNC void BossF__RenderCallback_BalkanL(NNSG3dRS *context, void *userData)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker((StageTask *)userData, BossFWorker);

    if ((worker->flags & BOSSFBODY_FLAG_VULCAN) != 0)
    {
        MtxFx33 mtx;
        MTX_RotX33(&mtx, FX_SinIdx(worker->vulcanPitch), FX_CosIdx(worker->vulcanPitch));
        NNS_G3dGeBufferOP_N(G3OP_MTX_MULT_3x3, (u32 *)&mtx, G3OP_MTX_MULT_3x3_NPARAMS);
    }
#else
    // clang-format off
	stmdb sp!, {lr}
	sub sp, sp, #0x24
	ldr r1, [r1, #0x124]
	ldr r0, [r1, #0x20]
	tst r0, #0x40
	addeq sp, sp, #0x24
	ldmeqia sp!, {pc}
	ldrh r1, [r1, #0x28]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	bl MTX_RotX33_
	add r1, sp, #0
	mov r0, #0x1a
	mov r2, #9
	bl NNS_G3dGeBufferOP_N
	add sp, sp, #0x24
	ldmia sp!, {pc}
// clang-format on
#endif
}

// the right vulcan turns the other way
NONMATCH_FUNC void BossF__RenderCallback_BalkanR(NNSG3dRS *context, void *userData)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker((StageTask *)userData, BossFWorker);

    if ((worker->flags & BOSSFBODY_FLAG_VULCAN) != 0)
    {
        MtxFx33 mtx;
        MTX_RotX33(&mtx, FX_SinIdx((u16)-worker->vulcanPitch), FX_CosIdx((u16)-worker->vulcanPitch));
        NNS_G3dGeBufferOP_N(G3OP_MTX_MULT_3x3, (u32 *)&mtx, G3OP_MTX_MULT_3x3_NPARAMS);
    }
#else
    // clang-format off
	stmdb sp!, {lr}
	sub sp, sp, #0x24
	ldr r1, [r1, #0x124]
	ldr r0, [r1, #0x20]
	tst r0, #0x40
	addeq sp, sp, #0x24
	ldmeqia sp!, {pc}
	ldrh r1, [r1, #0x28]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0
	rsb r1, r1, #0
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	bl MTX_RotX33_
	add r1, sp, #0
	mov r0, #0x1a
	mov r2, #9
	bl NNS_G3dGeBufferOP_N
	add sp, sp, #0x24
	ldmia sp!, {pc}
// clang-format on
#endif
}

// draws the body, keeping where its joints end up, and moves the hit box to the weak point
NONMATCH_FUNC void BossF__Draw(void)
{
#ifdef NON_MATCHING
    GameObjectTask *work = TaskGetWorkCurrent(GameObjectTask);
    BossFWorker *worker  = GetStageTaskWorker(&work->objWork, BossFWorker);

    StageTask__Draw(&work->objWork);

    BossHelpers__Model__SetMatrixMode(0x14, &worker->bodyMatrix);
    BossHelpers__Model__SetMatrixMode(0x1C, &worker->armMatrix[0]);
    BossHelpers__Model__SetMatrixMode(0x1B, &worker->armMatrix[1]);
    BossHelpers__Model__SetMatrixMode(0x1A, &worker->cannonMatrix[0]);
    BossHelpers__Model__SetMatrixMode(0x19, &worker->cannonMatrix[1]);
    BossHelpers__Model__SetMatrixMode(0x18, &worker->vulcanMatrix[0]);
    BossHelpers__Model__SetMatrixMode(0x17, &worker->vulcanMatrix[1]);
    BossHelpers__Model__SetMatrixMode(0x1D, &worker->headMatrix);
    BossHelpers__Model__SetMatrixMode(0x1E, (MtxFx43 *)worker->weakRotation);

    for (u16 i = 0; i < BOSSF_BODY_PALETTES; i++)
    {
        AnimatePalette(&worker->aniPalette[i]);
        DrawAnimatedPalette(&worker->aniPalette[i]);
    }

    work->colliders[0].rect.pos.x = FX32_TO_WHOLE(worker->weakPosition.x);
    work->colliders[0].rect.pos.y = FX32_TO_WHOLE(-worker->weakPosition.y);
    work->colliders[0].rect.pos.z = FX32_TO_WHOLE(worker->weakPosition.z);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r5, [r4, #0x124]
	bl StageTask__Draw
	add r1, r5, #0x1b8
	mov r0, #0x14
	bl BossHelpers__Model__SetMatrixMode
	add r1, r5, #0x248
	mov r0, #0x1c
	bl BossHelpers__Model__SetMatrixMode
	add r1, r5, #0x278
	mov r0, #0x1b
	bl BossHelpers__Model__SetMatrixMode
	add r1, r5, #0x2a8
	mov r0, #0x1a
	bl BossHelpers__Model__SetMatrixMode
	add r1, r5, #0x2d8
	mov r0, #0x19
	bl BossHelpers__Model__SetMatrixMode
	mov r0, #0x18
	add r1, r5, #0x308
	bl BossHelpers__Model__SetMatrixMode
	mov r0, #0x17
	add r1, r5, #0x338
	bl BossHelpers__Model__SetMatrixMode
	mov r0, #0x1d
	add r1, r5, #0x218
	bl BossHelpers__Model__SetMatrixMode
	mov r0, #0x1e
	add r1, r5, #0x1e8
	bl BossHelpers__Model__SetMatrixMode
	mov r7, #0
	add r6, r5, #0x2c
_0216B1C4:
	add r8, r6, r7, lsl #5
	mov r0, r8
	bl AnimatePalette
	mov r0, r8
	bl DrawAnimatedPalette
	add r0, r7, #1
	mov r0, r0, lsl #0x10
	mov r7, r0, lsr #0x10
	cmp r7, #8
	blo _0216B1C4
	ldr r0, [r5, #0x20c]
	mov r0, r0, asr #0xc
	str r0, [r4, #0x224]
	ldr r0, [r5, #0x210]
	rsb r0, r0, #0
	mov r0, r0, asr #0xc
	str r0, [r4, #0x228]
	ldr r0, [r5, #0x214]
	mov r0, r0, asr #0xc
	str r0, [r4, #0x22c]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// every frame: forgets the missiles that are gone, counts the timers down and shows or hides the body
NONMATCH_FUNC void BossF__In(void)
{
#ifdef NON_MATCHING
    GameObjectTask *work = TaskGetWorkCurrent(GameObjectTask);
    BossFWorker *worker  = GetStageTaskWorker(&work->objWork, BossFWorker);
    BossFStage *stage    = (BossFStage *)work->objWork.parentObj;

    for (u16 i = 0; i < BOSSF_SHOT_SLOTS; i++)
    {
        if (worker->shots[i] != NULL && IsStageTaskDestroyed(worker->shots[i]))
            worker->shots[i] = NULL;
    }

    if (work->objWork.hitstopTimer == 0 && worker->noHitTimer != 0)
        worker->noHitTimer--;

    if (worker->paletteTimer != 0)
    {
        worker->paletteTimer--;
        if (worker->paletteTimer == 0)
            BossHelpers__SetPaletteAnimations(worker->aniPalette, BOSSF_BODY_PALETTES, 0, FALSE);
    }

    if (work->objWork.state == (StageTaskState)BossF__State_Retreat || work->objWork.state == (StageTaskState)BossF__State_Approach
        || (stage->flags & BOSSFSTAGE_FLAG_FINISH_READY) != 0)
    {
        work->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    }
    else if ((stage->flags & BOSSFSTAGE_FLAG_SHIPLIGHTS) != 0)
    {
        BossFShipLight__HandleVisibility(&work->objWork, FALSE);
    }
    else
    {
        BossFShipLight__HandleVisibility(&work->objWork, TRUE);
    }

    if (work->parent != NULL && IsStageTaskDestroyed(work->parent))
        work->parent = NULL;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	mov ip, #0
	ldr r0, [r4, #0x124]
	ldr r5, [r4, #0x11c]
	mov r2, ip
_0216B234:
	add r3, r0, ip, lsl #2
	ldr r1, [r3, #0x10]
	cmp r1, #0
	beq _0216B250
	ldr r1, [r1, #0x18]
	tst r1, #4
	strne r2, [r3, #0x10]
_0216B250:
	add r1, ip, #1
	mov r1, r1, lsl #0x10
	mov ip, r1, lsr #0x10
	cmp ip, #4
	blo _0216B234
	ldr r1, [r4, #8]
	cmp r1, #0
	bne _0216B280
	ldrsh r1, [r0, #0x24]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x24]
_0216B280:
	add r1, r0, #0x100
	ldrh r2, [r1, #0xb4]
	cmp r2, #0
	beq _0216B2B8
	sub r2, r2, #1
	strh r2, [r1, #0xb4]
	ldrh r1, [r1, #0xb4]
	cmp r1, #0
	bne _0216B2B8
	mov r2, #0
	mov r3, r2
	add r0, r0, #0x2c
	mov r1, #8
	bl BossHelpers__SetPaletteAnimations
_0216B2B8:
	ldr r1, [r4, #0xf4]
	ldr r0, =BossF__State_Retreat
	cmp r1, r0
	ldrne r0, =BossF__State_Approach
	cmpne r1, r0
	beq _0216B2DC
	ldr r0, [r5, #0x384]
	tst r0, #0x40
	beq _0216B2EC
_0216B2DC:
	ldr r0, [r4, #0x20]
	bic r0, r0, #0x20
	str r0, [r4, #0x20]
	b _0216B30C
_0216B2EC:
	tst r0, #1
	mov r0, r4
	beq _0216B304
	mov r1, #0
	bl BossFShipLight__HandleVisibility
	b _0216B30C
_0216B304:
	mov r1, #1
	bl BossFShipLight__HandleVisibility
_0216B30C:
	ldr r0, [r4, #0x35c]
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r0, #0x18]
	tst r0, #4
	movne r0, #0
	strne r0, [r4, #0x35c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the weak point is touched: by the player, the head takes damage (or is beaten); by anything else, the body's
NONMATCH_FUNC void BossF__OnDefend_Head(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Player *player      = (Player *)rect1->parent;
    StageTask *body     = rect2->parent;
    BossFWorker *worker = GetStageTaskWorker(body, BossFWorker);
    BossFStage *stage   = (BossFStage *)body->parentObj;

    if (player->objWork.objType == STAGE_OBJ_TYPE_PLAYER)
    {
        if (worker->noHitTimer != 0)
        {
            ObjRect__FuncNoHit(rect1, rect2);
            return;
        }

        if ((stage->flags & BOSSFSTAGE_FLAG_NO_ACTIONS) != 0)
        {
            Player__Action_Blank(player);
            Player__ChangeAction(player, PLAYER_ACTION_HOMING_ATTACK);
            player->blinkTimer = 0;
            BossHelpers__Player__LockControl(player);
            player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
            player->objWork.shakeTimer   = 0x10000;
            player->objWork.hitstopTimer = 0x10000;
            BossF__Action_FinishingBlow((GameObjectTask *)body);
            return;
        }

        player->objWork.position.z = FX32_FROM_WHOLE(rect2->rect.pos.z);
        BossF__BouncePlayer(rect1, rect2);
        ((GameObjectTask *)body)->parent = &player->objWork;

        if (stage->hitCount >= BOSSF_HITS_END)
            stage->hitCount = BOSSF_HITS_MAX;
        fx32 scale = BossF__sHitDamageScale[stage->hitCount];
        fx32 damage = MultiplyFX(BossFStage__GetHeadDamage(), scale);
        if ((stage->flags & BOSSFSTAGE_FLAG_HEAD_KNOCK) != 0)
            damage >>= 1;
        stage->health -= damage + 1;
        if (stage->health <= 0)
            stage->health = 0;
        stage->phase = BossFStage__GetPhase();

        if (stage->hitCount == 0 && (stage->flags & BOSSFSTAGE_FLAG_HEAD_KNOCK) == 0)
        {
            ShakeScreen(SCREENSHAKE_MASSIVE_MIDDLE);
            CreateScreenEffect(NULL);
            body->shakeTimer             = 0x10000;
            body->hitstopTimer           = 0x10000;
            player->objWork.shakeTimer   = body->shakeTimer;
            player->objWork.hitstopTimer = body->shakeTimer;

            if (stage->health <= 0 && (stage->flags & BOSSFSTAGE_FLAG_FINISH_READY) != 0)
            {
                stage->flags |= BOSSFSTAGE_FLAG_NO_ACTIONS;
                body->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
                player->objWork.velocity.y >>= 2;
            }
        }

        stage->hitCount++;
        if ((stage->flags & BOSSFSTAGE_FLAG_HEAD_KNOCK) != 0)
        {
            stage->hitCount = BOSSF_HITS_END;
            stage->flags &= ~BOSSFSTAGE_FLAG_HEAD_KNOCK;
            ShakeScreen(SCREENSHAKE_MEDIUM_MIDDLE);
            stage->field_380++;
            if (stage->field_380 > BOSSF_CANNON_SHOTS_MAX)
                stage->field_380 = BOSSF_CANNON_SHOTS_MAX;
        }

        BossF__Action_Damage((GameObjectTask *)body);
        BossFX__CreateHitA(BOSSFX3D_FLAG_NONE, player->objWork.position.x, -player->objWork.position.y, player->objWork.position.z);
    }
    else
    {
        body->shakeTimer             = 0x8000;
        body->hitstopTimer           = 0x8000;
        player->objWork.shakeTimer   = body->shakeTimer;
        player->objWork.hitstopTimer = body->shakeTimer;

        stage->health -= BossFStage__GetBodyDamage();
        if (stage->health <= 0)
            stage->health = 0;

        fx32 x = ObjRect__HitCenterX(rect2, rect1);
        fx32 y = ObjRect__HitCenterY(rect2, rect1);
        BossFX__CreateHitA(BOSSFX3D_FLAG_NONE, x, -y, FX32_FROM_WHOLE(rect2->rect.pos.z));
    }

    PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, SND_ZONE_SEQARC_GAME_SE, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_BOSS_DAMAGE);
    NNS_SndPlayerSetTrackPitch(&gDefaultSfxPlayer, 0xFFFF, stage->hitCount << 6);
    ShakeScreen(SCREENSHAKE_BIG_SHORT);
    UpdateBossHealthHUD(stage->health);

    if (worker != NULL)
    {
        BossHelpers__SetPaletteAnimations(worker->aniPalette, BOSSF_BODY_PALETTES, 1, TRUE);
        worker->paletteTimer = 32;
        if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
            worker->paletteTimer = 20;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #8
	mov r9, r0
	ldr r5, [r9, #0x1c]
	mov r8, r1
	ldrh r2, [r5, #0]
	ldr r4, [r8, #0x1c]
	cmp r2, #1
	ldr r6, [r4, #0x124]
	ldr r7, [r4, #0x11c]
	bne _0216B55C
	ldrsh r2, [r6, #0x24]
	cmp r2, #0
	beq _0216B378
	bl ObjRect__FuncNoHit
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_0216B378:
	ldr r2, [r7, #0x384]
	tst r2, #0x10
	beq _0216B3D4
	mov r0, r5
	bl Player__Action_Blank
	mov r0, r5
	mov r1, #0x12
	bl Player__ChangeAction
	add r1, r5, #0x600
	mov r2, #0
	mov r0, r5
	strh r2, [r1, #0x82]
	bl BossHelpers__Player__LockControl
	ldr r0, [r5, #0x1c]
	mov r1, #0x10000
	bic r0, r0, #0x80
	str r0, [r5, #0x1c]
	str r1, [r5, #4]
	mov r0, r4
	str r1, [r5, #8]
	bl BossF__Action_FinishingBlow
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_0216B3D4:
	ldr r2, [r8, #0x14]
	mov r2, r2, lsl #0xc
	str r2, [r5, #0x4c]
	bl BossF__BouncePlayer
	str r5, [r4, #0x35c]
	add r0, r7, #0x300
	ldrh r1, [r0, #0x7e]
	cmp r1, #6
	movhs r1, #5
	strhsh r1, [r0, #0x7e]
	add r0, r7, #0x300
	ldrh r1, [r0, #0x7e]
	ldr r0, =BossF__sHitDamageScale
	ldr r8, [r0, r1, lsl #2]
	bl BossFStage__GetHeadDamage
	smull r2, r1, r0, r8
	adds r2, r2, #0x800
	ldr r0, [r7, #0x384]
	adc r1, r1, #0
	mov r3, r2, lsr #0xc
	tst r0, #8
	add r0, r7, #0x300
	orr r3, r3, r1, lsl #20
	movne r3, r3, asr #1
	ldrsh r2, [r0, #0x7c]
	add r1, r3, #1
	sub r1, r2, r1
	strh r1, [r0, #0x7c]
	ldrsh r1, [r0, #0x7c]
	cmp r1, #0
	movle r1, #0
	strleh r1, [r0, #0x7c]
	bl BossFStage__GetPhase
	add r1, r7, #0x500
	strh r0, [r1, #0x36]
	add r0, r7, #0x300
	ldrh r0, [r0, #0x7e]
	cmp r0, #0
	bne _0216B4E0
	ldr r0, [r7, #0x384]
	tst r0, #8
	bne _0216B4E0
	mov r0, #0xa
	bl ShakeScreen
	mov r0, #0
	bl CreateScreenEffect
	mov r0, #0x10000
	str r0, [r4, #4]
	str r0, [r4, #8]
	ldr r1, [r4, #4]
	add r0, r7, #0x300
	str r1, [r5, #4]
	str r1, [r5, #8]
	ldrsh r0, [r0, #0x7c]
	cmp r0, #0
	bgt _0216B4E0
	ldr r0, [r7, #0x384]
	tst r0, #0x40
	beq _0216B4E0
	orr r0, r0, #0x10
	str r0, [r7, #0x384]
	ldr r0, [r4, #0x18]
	orr r0, r0, #2
	str r0, [r4, #0x18]
	ldr r0, [r5, #0x9c]
	mov r0, r0, asr #2
	str r0, [r5, #0x9c]
_0216B4E0:
	add r0, r7, #0x300
	ldrh r1, [r0, #0x7e]
	add r1, r1, #1
	strh r1, [r0, #0x7e]
	ldr r1, [r7, #0x384]
	tst r1, #8
	beq _0216B538
	mov r1, #6
	strh r1, [r0, #0x7e]
	ldr r1, [r7, #0x384]
	mov r0, #8
	bic r1, r1, #8
	str r1, [r7, #0x384]
	bl ShakeScreen
	add r0, r7, #0x300
	ldrh r1, [r0, #0x80]
	add r1, r1, #1
	strh r1, [r0, #0x80]
	ldrh r1, [r0, #0x80]
	cmp r1, #4
	movhi r1, #4
	strhih r1, [r0, #0x80]
_0216B538:
	mov r0, r4
	bl BossF__Action_Damage
	ldr r0, [r5, #0x48]
	ldr r1, [r5, #0x44]
	ldr r3, [r5, #0x4c]
	rsb r2, r0, #0
	mov r0, #0
	bl BossFX__CreateHitA
	b _0216B5CC
_0216B55C:
	mov r0, #0x8000
	str r0, [r4, #4]
	str r0, [r4, #8]
	ldr r0, [r4, #4]
	str r0, [r5, #4]
	str r0, [r5, #8]
	bl BossFStage__GetBodyDamage
	add r1, r7, #0x300
	ldrsh r2, [r1, #0x7c]
	sub r0, r2, r0
	strh r0, [r1, #0x7c]
	ldrsh r0, [r1, #0x7c]
	cmp r0, #0
	movle r0, #0
	strleh r0, [r1, #0x7c]
	mov r0, r8
	mov r1, r9
	bl ObjRect__HitCenterX
	mov r4, r0
	mov r0, r8
	mov r1, r9
	bl ObjRect__HitCenterY
	ldr r3, [r8, #0x14]
	rsb r2, r0, #0
	mov r1, r4
	mov r0, #0
	mov r3, r3, lsl #0xc
	bl BossFX__CreateHitA
_0216B5CC:
	mov r4, #0x8c
	sub r1, r4, #0x8d
	mov r0, #0
	mov r2, r1
	mov r3, r1
	stmia sp, {r0, r4}
	bl PlaySfxEx
	add r0, r7, #0x300
	ldrh r2, [r0, #0x7e]
	ldr r0, =gDefaultSfxPlayer
	ldr r1, =0x0000FFFF
	mov r2, r2, lsl #6
	bl NNS_SndPlayerSetTrackPitch
	mov r0, #4
	bl ShakeScreen
	add r0, r7, #0x300
	ldrsh r0, [r0, #0x7c]
	bl UpdateBossHealthHUD
	cmp r6, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	mov r2, #1
	mov r3, r2
	add r0, r6, #0x2c
	mov r1, #8
	bl BossHelpers__SetPaletteAnimations
	add r0, r6, #0x100
	mov r1, #0x20
	strh r1, [r0, #0xb4]
	ldrh r1, [r5, #0]
	cmp r1, #1
	movne r1, #0x14
	strneh r1, [r0, #0xb4]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// back to waiting for the next attack
NONMATCH_FUNC void BossF__Action_Idle(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage = (BossFStage *)work->objWork.parentObj;

    SetTaskState(&work->objWork, BossF__State_Idle);

    if ((stage->flags & BOSSFSTAGE_FLAG_SHIPLIGHTS) != 0)
    {
        if (work->objWork.obj_3d->animID != BOSSFBODY_ANIM_IDLE_FAR)
            StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_IDLE_FAR);
    }
    else
    {
        if (work->objWork.obj_3d->animID != BOSSFBODY_ANIM_IDLE_NEAR)
            StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_IDLE_NEAR);
    }

    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r2, [r4, #0x11c]
	ldr r1, =BossF__State_Idle
	str r1, [r4, #0xf4]
	ldr r1, [r2, #0x384]
	tst r1, #1
	ldr r1, [r4, #0x12c]
	add r1, r1, #0x100
	beq _0216B6A4
	ldrh r1, [r1, #0x74]
	cmp r1, #0
	beq _0216B6B8
	mov r1, #0
	bl StageTask__SetAnimation
	b _0216B6B8
_0216B6A4:
	ldrh r1, [r1, #0x74]
	cmp r1, #1
	beq _0216B6B8
	mov r1, #1
	bl StageTask__SetAnimation
_0216B6B8:
	ldr r0, [r4, #0x20]
	orr r0, r0, #4
	str r0, [r4, #0x20]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// waiting: starts the attack the stage asks for
NONMATCH_FUNC void BossF__State_Idle(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage = (BossFStage *)work->objWork.parentObj;
    Player *player    = gPlayer;

    switch (stage->action)
    {
        case BOSSFBODY_ACTION_RETREAT:
            BossF__Action_Retreat(work);
            break;

        case BOSSFBODY_ACTION_APPROACH:
            BossF__Action_Approach(work);
            break;

        case BOSSFBODY_ACTION_MISSILES:
            BossF__Action_Missiles(work);
            break;

        case BOSSFBODY_ACTION_ARM_SWING:
            BossF__Action_ArmSwing(work);
            break;

        case BOSSFBODY_ACTION_VULCAN:
            BossF__Action_Vulcan(work);
            break;

        case BOSSFBODY_ACTION_BOMBARD:
            BossF__Action_Bombard(work);
            break;

        case BOSSFBODY_ACTION_ARM_LAUNCH:
            BossF__Action_ArmLaunch(work);
            break;

        case BOSSFBODY_ACTION_CANNON_ATTACK:
            BossF__Action_CannonAttack(work);
            break;
    }

    // a player on the deck is put back on the plane of play
    if (player->objWork.position.z != 0 && (player->playerFlag & PLAYER_FLAG_DISABLE_INPUT_READ) == 0
        && (player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
    {
        player->objWork.position.z = 0;
        player->objWork.velocity.z = 0;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, [r0, #0x11c]
	ldr r2, =gPlayer
	add r1, r1, #0x500
	ldrh r1, [r1, #0x3a]
	ldr r4, [r2, #0]
	cmp r1, #8
	addls pc, pc, r1, lsl #2
	b _0216B750
_0216B6F0:
	b _0216B750
	b _0216B724
	b _0216B72C
	b _0216B734
	b _0216B73C
	b _0216B744
	b _0216B74C
	b _0216B714
	b _0216B71C
_0216B714:
	bl BossF__Action_Retreat
	b _0216B750
_0216B71C:
	bl BossF__Action_Approach
	b _0216B750
_0216B724:
	bl BossF__Action_Missiles
	b _0216B750
_0216B72C:
	bl BossF__Action_ArmSwing
	b _0216B750
_0216B734:
	bl BossF__Action_Vulcan
	b _0216B750
_0216B73C:
	bl BossF__Action_Bombard
	b _0216B750
_0216B744:
	bl BossF__Action_ArmLaunch
	b _0216B750
_0216B74C:
	bl BossF__Action_CannonAttack
_0216B750:
	ldr r0, [r4, #0x4c]
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r0, [r4, #0x5d8]
	tst r0, #0x200000
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0x1c]
	tst r0, #1
	movne r0, #0
	strne r0, [r4, #0x4c]
	strne r0, [r4, #0xa0]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the robot backs away from the ship
NONMATCH_FUNC void BossF__Action_Retreat(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage   = (BossFStage *)work->objWork.parentObj;
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    stage->flags = (stage->flags | BOSSFSTAGE_FLAG_SHIPLIGHTS) & ~BOSSFSTAGE_FLAG_BGM_FADE;
    SetTaskState(&work->objWork, BossF__State_Retreat);
    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_RETREAT);

    stage->boundsRightTarget = -0xF0000;
    stage->amplitudeY1       = -0x64000;
    stage->amplitudeY2       = 0x64000;
    BossFStage__SetCameraDistance(0x50000);
    BossFStage__SetCameraHeight(0x18000);

    worker->percent           = 0;
    worker->moveStart         = work->objWork.position;
    work->objWork.userWork    = 0;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r5, [r6, #0x11c]
	ldr r4, [r6, #0x124]
	ldr r1, [r5, #0x384]
	ldr r2, =BossF__State_Retreat
	orr r1, r1, #1
	bic r1, r1, #0x200
	str r1, [r5, #0x384]
	mov r1, #0x1f
	str r2, [r6, #0xf4]
	bl StageTask__SetAnimation
	mov r0, #0xf0000
	rsb r0, r0, #0
	str r0, [r5, #0x50c]
	add r0, r0, #0x8c000
	str r0, [r5, #0x514]
	mov r1, #0x64000
	mov r0, #0x50000
	str r1, [r5, #0x518]
	bl BossFStage__SetCameraDistance
	mov r0, #0x18000
	bl BossFStage__SetCameraHeight
	add r0, r4, #0x100
	mov r5, #0
	strh r5, [r0, #0x50]
	add r0, r6, #0x44
	add r3, r4, #0x12c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	str r5, [r6, #0x28]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// bends, then flies to its far place
NONMATCH_FUNC void BossF__State_Retreat(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    switch (work->objWork.obj_3d->animID)
    {
        case BOSSFBODY_ANIM_RETREAT:
            work->objWork.dir.x = ObjRoopMove16(work->objWork.dir.x, 0xC00, 0xA0);
            if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
            {
                if (work->objWork.userWork == 0)
                {
                    work->objWork.userWork = 1;
                    ShakeScreenCycle(0x6000, 0x3000, 0x266);
                    work->objWork.shakeTimer   = 0x4000;
                    work->objWork.hitstopTimer = 0x4000;
                }
                StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_IDLE_FAR);
                work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            }
            break;

        case BOSSFBODY_ANIM_IDLE_FAR:
            work->objWork.userWork++;
            if (work->objWork.userWork == 12)
                BossFFX__CreateHover(&work->objWork);
            if (work->objWork.userWork == 6)
                BossFX__CreateTitanHover(BOSSFX3D_FLAG_NONE, work->objWork.position.x, 0x40000 - work->objWork.position.y, work->objWork.position.z);
            if (work->objWork.userWork == 2)
                BossF__PlaySfx(NULL, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_F_JUMP);

            if (work->objWork.hitstopTimer == 0)
            {
                worker->percent            = ObjShiftSet(worker->percent, FLOAT_TO_FX32(1.0), 4, 0x100, 0xA);
                work->objWork.position.x   = ObjAlphaSet(BOSSF_ROBOT_X, worker->moveStart.x, worker->percent);
                work->objWork.position.y   = ObjAlphaSet(BOSSF_ROBOT_FAR_Y, worker->moveStart.y, worker->percent);
                work->objWork.position.z   = ObjAlphaSet(BOSSF_ROBOT_FAR_Z, worker->moveStart.z, worker->percent);
                work->objWork.dir.x        = ObjRoopMove16(work->objWork.dir.x, 0, 0x80);
            }
            break;
    }

    BOSSF_ROT_X(work, work->objWork.dir.x);

    if (work->objWork.dir.x == 0 && work->objWork.position.x == BOSSF_ROBOT_X && work->objWork.position.y == BOSSF_ROBOT_FAR_Y
        && work->objWork.position.z == BOSSF_ROBOT_FAR_Z)
        BossF__Action_Idle(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r1, [r5, #0x12c]
	ldr r4, [r5, #0x124]
	add r1, r1, #0x100
	ldrh r1, [r1, #0x74]
	cmp r1, #0
	beq _0216B89C
	cmp r1, #0x1f
	bne _0216B980
	ldrh r0, [r5, #0x30]
	mov r1, #0xc00
	mov r2, #0xa0
	bl ObjRoopMove16
	strh r0, [r5, #0x30]
	ldr r0, [r5, #0x20]
	tst r0, #8
	beq _0216B980
	ldr r0, [r5, #0x28]
	cmp r0, #0
	bne _0216B880
	ldr r2, =0x00000266
	mov r3, #1
	mov r0, #0x6000
	mov r1, #0x3000
	str r3, [r5, #0x28]
	bl ShakeScreenCycle
	mov r0, #0x4000
	str r0, [r5, #4]
	str r0, [r5, #8]
_0216B880:
	mov r0, r5
	mov r1, #0
	bl StageTask__SetAnimation
	ldr r0, [r5, #0x20]
	orr r0, r0, #4
	str r0, [r5, #0x20]
	b _0216B980
_0216B89C:
	ldr r1, [r5, #0x28]
	add r1, r1, #1
	str r1, [r5, #0x28]
	cmp r1, #0xc
	bne _0216B8B4
	bl BossFFX__CreateHover
_0216B8B4:
	ldr r0, [r5, #0x28]
	cmp r0, #6
	bne _0216B8D8
	ldr r0, [r5, #0x48]
	ldr r1, [r5, #0x44]
	ldr r3, [r5, #0x4c]
	rsb r2, r0, #0x40000
	mov r0, #0
	bl BossFX__CreateTitanHover
_0216B8D8:
	ldr r0, [r5, #0x28]
	cmp r0, #2
	bne _0216B8F0
	mov r0, #0
	mov r1, #0x124
	bl BossF__PlaySfx
_0216B8F0:
	ldr r0, [r5, #8]
	cmp r0, #0
	bne _0216B980
	mov r0, #0xa
	str r0, [sp]
	add r0, r4, #0x100
	ldrh r0, [r0, #0x50]
	mov r1, #0x1000
	mov r2, #4
	mov r3, #0x100
	bl ObjShiftSet
	add r1, r4, #0x100
	strh r0, [r1, #0x50]
	ldrh r2, [r1, #0x50]
	ldr r1, [r4, #0x12c]
	mov r0, #0x178000
	bl ObjAlphaSet
	str r0, [r5, #0x44]
	add r0, r4, #0x100
	ldrh r2, [r0, #0x50]
	ldr r1, [r4, #0x130]
	ldr r0, =0x00564000
	bl ObjAlphaSet
	str r0, [r5, #0x48]
	add r1, r4, #0x100
	mov r0, #0x3d4000
	ldrh r2, [r1, #0x50]
	ldr r1, [r4, #0x134]
	rsb r0, r0, #0
	bl ObjAlphaSet
	str r0, [r5, #0x4c]
	ldrh r0, [r5, #0x30]
	mov r1, #0
	mov r2, #0x80
	bl ObjRoopMove16
	strh r0, [r5, #0x30]
_0216B980:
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
	ldrh r0, [r5, #0x30]
	cmp r0, #0
	ldreq r0, [r5, #0x44]
	cmpeq r0, #0x178000
	ldreq r1, [r5, #0x48]
	ldreq r0, =0x00564000
	cmpeq r1, r0
	ldreq r1, [r5, #0x4c]
	rsbeq r0, r0, #0x190000
	cmpeq r1, r0
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl BossF__Action_Idle
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the robot comes back to the ship
NONMATCH_FUNC void BossF__Action_Approach(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage   = (BossFStage *)work->objWork.parentObj;
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    stage->flags &= ~BOSSFSTAGE_FLAG_SHIPLIGHTS;
    stage->flags |= BOSSFSTAGE_FLAG_BGM_FADE;
    SetTaskState(&work->objWork, BossF__State_Approach);

    stage->boundsRightTarget = -0xB4000;
    stage->amplitudeY1       = -0xC8000;
    stage->amplitudeY2       = 0;
    BossFStage__SetCameraDistance(0);
    BossFStage__SetCameraHeight(0);

    worker->percent        = 0;
    worker->moveStart      = work->objWork.position;
    work->objWork.userWork = 0;
    BossF__PlaySfx(NULL, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_F_MOVE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r3, [r5, #0x11c]
	mov r0, #0xb4000
	ldr r1, [r3, #0x384]
	ldr r4, [r5, #0x124]
	bic r1, r1, #1
	str r1, [r3, #0x384]
	orr r2, r1, #0x200
	ldr r1, =BossF__State_Approach
	str r2, [r3, #0x384]
	rsb r0, r0, #0
	str r1, [r5, #0xf4]
	str r0, [r3, #0x50c]
	sub r0, r0, #0x14000
	str r0, [r3, #0x514]
	mov r0, #0
	str r0, [r3, #0x518]
	bl BossFStage__SetCameraDistance
	mov r0, #0
	bl BossFStage__SetCameraHeight
	add r0, r4, #0x100
	mov ip, #0
	strh ip, [r0, #0x50]
	add r0, r5, #0x44
	add r3, r4, #0x12c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, =0x00000127
	mov r0, ip
	str ip, [r5, #0x28]
	bl BossF__PlaySfx
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// flies to its near place and lands
NONMATCH_FUNC void BossF__State_Approach(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    worker->percent        = ObjDiffSet(worker->percent, FLOAT_TO_FX32(1.0), 0, 3, 0, 4);
    work->objWork.userWork = ObjShiftSet(work->objWork.userWork, FLOAT_TO_FX32(1.0), 3, 0, 4);

    work->objWork.position.x = ObjAlphaSet(BOSSF_ROBOT_X, worker->moveStart.x, work->objWork.userWork);
    work->objWork.position.y = ObjAlphaSet(BOSSF_ROBOT_NEAR_Y, worker->moveStart.y, worker->percent);
    work->objWork.position.z = ObjAlphaSet(BOSSF_ROBOT_NEAR_Z, worker->moveStart.z, work->objWork.userWork);

    if (work->objWork.position.x == BOSSF_ROBOT_X && work->objWork.position.y == BOSSF_ROBOT_NEAR_Y && work->objWork.position.z == BOSSF_ROBOT_NEAR_Z)
    {
        BossFX3D *rage = BossFX__CreateRexRage(BOSSFX3D_FLAG_NONE, work->objWork.position.x, 0x30000 - work->objWork.position.y, work->objWork.position.z);
        if (rage != NULL)
        {
            rage->state           = (BossFX3DState)BossFFX__State_VisibleLower;
            rage->objWork.scale.x = FLOAT_TO_FX32(2.0);
            rage->objWork.scale.y = FLOAT_TO_FX32(2.0);
            rage->objWork.scale.z = FLOAT_TO_FX32(2.0);
        }

        BossF__PlaySfx(NULL, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_BOAST_ON);
        ShakeScreenCycle(0x8000, 0x3000, 0x1C7);
        work->objWork.shakeTimer   = 0x10000;
        work->objWork.hitstopTimer = 0x10000;
        BossF__Action_Idle(work);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r5, r0
	ldr r4, [r5, #0x124]
	mov r2, #0
	str r2, [sp]
	mov r0, #4
	str r0, [sp, #4]
	add r0, r4, #0x100
	ldrh r0, [r0, #0x50]
	mov r1, #0x1000
	mov r3, #3
	bl ObjDiffSet
	add r1, r4, #0x100
	strh r0, [r1, #0x50]
	mov r0, #4
	str r0, [sp]
	ldr r0, [r5, #0x28]
	mov r1, #0x1000
	mov r2, #3
	mov r3, #0
	bl ObjShiftSet
	str r0, [r5, #0x28]
	mov r0, r0
	mov r0, r0, lsl #0x10
	mov r2, r0, lsr #0x10
	ldr r1, [r4, #0x12c]
	mov r0, #0x178000
	bl ObjAlphaSet
	str r0, [r5, #0x44]
	add r0, r4, #0x100
	ldrh r2, [r0, #0x50]
	ldr r0, =0x00794000
	ldr r1, [r4, #0x130]
	bl ObjAlphaSet
	str r0, [r5, #0x48]
	ldr r2, [r5, #0x28]
	mov r0, #0x140000
	mov r2, r2, lsl #0x10
	ldr r1, [r4, #0x134]
	rsb r0, r0, #0
	mov r2, r2, lsr #0x10
	bl ObjAlphaSet
	str r0, [r5, #0x4c]
	ldr r1, [r5, #0x44]
	cmp r1, #0x178000
	ldreq r2, [r5, #0x48]
	ldreq r0, =0x00794000
	cmpeq r2, r0
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, #0x140000
	ldr r3, [r5, #0x4c]
	rsb r0, r0, #0
	cmp r3, r0
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	rsb r2, r2, #0x30000
	mov r0, #0
	bl BossFX__CreateRexRage
	cmp r0, #0
	beq _0216BB90
	ldr r2, =BossFFX__State_VisibleLower
	mov r1, #0x2000
	str r2, [r0, #0x2e4]
	str r1, [r0, #0x38]
	str r1, [r0, #0x3c]
	str r1, [r0, #0x40]
_0216BB90:
	mov r0, #0
	mov r1, #6
	bl BossF__PlaySfx
	ldr r2, =0x000001C7
	mov r0, #0x8000
	mov r1, #0x3000
	bl ShakeScreenCycle
	mov r1, #0x10000
	str r1, [r5, #4]
	mov r0, r5
	str r1, [r5, #8]
	bl BossF__Action_Idle
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// one swing of an arm at the player; now and then, or after two, the flurry instead
NONMATCH_FUNC void BossF__Action_ArmSwing(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    worker->swingCount++;
    if ((mtMathRand() & 3) == 0 || worker->swingCount > 2)
    {
        worker->swingCount = 0;
        BossF__Action_ArmFlurry(work);
        return;
    }

    SetTaskState(&work->objWork, BossF__State_ArmSwingAim);
    work->parent  = &gPlayer->objWork;
    worker->phase = BossFStage__GetPhase();

    work->objWork.userTimer = 90;
    work->objWork.userTimer += 15 * worker->phase;
    work->objWork.userWork = 0; // swings still to come
    if (worker->phase != 0)
    {
        if (worker->phase == 1 || worker->phase == 2)
            work->objWork.userWork = mtMathRand() & 1;
        else
            work->objWork.userWork = mtMathRand() & 3;
    }

    worker->moveStart = work->objWork.position;

    worker->flags &= ~BOSSFBODY_FLAG_SWING_LEFT;
    if ((mtMathRand() & 1) != 0)
        worker->flags |= BOSSFBODY_FLAG_SWING_LEFT;

    if ((worker->flags & BOSSFBODY_FLAG_SWING_LEFT) != 0)
        StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SWING_L);
    else
        StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SWING_R);

    worker->flags &= ~BOSSFBODY_FLAG_AIMED;
    BossF__PlaySfx(&work->objWork, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_FURIKABURI);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r3, =_mt_math_rand
	add r0, r4, #0x100
	ldrh ip, [r0, #0x88]
	ldr r1, =0x00196225
	ldr r2, =0x3C6EF35F
	add ip, ip, #1
	strh ip, [r0, #0x88]
	ldr ip, [r3]
	mla r2, ip, r1, r2
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	str r2, [r3]
	tst r1, #3
	beq _0216BC28
	ldrh r0, [r0, #0x88]
	cmp r0, #2
	bls _0216BC40
_0216BC28:
	add r1, r4, #0x100
	mov r2, #0
	mov r0, r5
	strh r2, [r1, #0x88]
	bl BossF__Action_ArmFlurry
	ldmia sp!, {r3, r4, r5, pc}
_0216BC40:
	ldr r1, =BossF__State_ArmSwingAim
	ldr r0, =gPlayer
	str r1, [r5, #0xf4]
	ldr r0, [r0, #0]
	str r0, [r5, #0x35c]
	bl BossFStage__GetPhase
	strh r0, [r4, #0x26]
	mov r2, #0x5a
	str r2, [r5, #0x2c]
	ldrh r1, [r4, #0x26]
	mov r0, #0
	rsb r1, r1, r1, lsl #4
	add r1, r1, #0x5a
	str r1, [r5, #0x2c]
	str r0, [r5, #0x28]
	ldrh r0, [r4, #0x26]
	cmp r0, #0
	beq _0216BCEC
	cmp r0, #1
	cmpne r0, #2
	ldr r0, =0x00196225
	bne _0216BCC4
	ldr r2, =_mt_math_rand
	ldr r1, =0x3C6EF35F
	ldr r3, [r2, #0]
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	and r0, r0, #1
	str r0, [r5, #0x28]
	b _0216BCEC
_0216BCC4:
	ldr r2, =_mt_math_rand
	ldr r1, =0x3C6EF35F
	ldr r3, [r2, #0]
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	and r0, r0, #3
	str r0, [r5, #0x28]
_0216BCEC:
	add r0, r5, #0x44
	add r3, r4, #0x12c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r4, #0x20]
	ldr r2, =_mt_math_rand
	bic r0, r0, #0x10
	str r0, [r4, #0x20]
	ldr r3, [r2, #0]
	ldr r0, =0x00196225
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	tst r0, #1
	ldrne r0, [r4, #0x20]
	orrne r0, r0, #0x10
	strne r0, [r4, #0x20]
	ldr r0, [r4, #0x20]
	tst r0, #0x10
	mov r0, r5
	beq _0216BD58
	mov r1, #8
	bl StageTask__SetAnimation
	b _0216BD60
_0216BD58:
	mov r1, #2
	bl StageTask__SetAnimation
_0216BD60:
	ldr r1, [r4, #0x20]
	mov r0, r5
	bic r2, r1, #0x20
	mov r1, #0x128
	str r2, [r4, #0x20]
	bl BossF__PlaySfx
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the next swing of a series, with the other arm
NONMATCH_FUNC void BossF__Action_ArmSwingBack(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    SetTaskState(&work->objWork, BossF__State_ArmSwingAim);
    work->objWork.userTimer = 32;
    work->objWork.userTimer += 8 * worker->phase;
    work->objWork.userWork--;

    worker->flags ^= BOSSFBODY_FLAG_SWING_LEFT;
    if ((worker->flags & BOSSFBODY_FLAG_SWING_LEFT) != 0)
        StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SWING_L_AIM);
    else
        StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SWING_R_AIM);

    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    worker->flags &= ~BOSSFBODY_FLAG_AIMED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r1, =BossF__State_ArmSwingAim
	mov r2, #0x20
	str r1, [r5, #0xf4]
	str r2, [r5, #0x2c]
	ldrh r1, [r4, #0x26]
	add r1, r2, r1, lsl #3
	str r1, [r5, #0x2c]
	ldr r1, [r5, #0x28]
	sub r1, r1, #1
	str r1, [r5, #0x28]
	ldr r1, [r4, #0x20]
	eor r1, r1, #0x10
	str r1, [r4, #0x20]
	tst r1, #0x10
	beq _0216BDE4
	mov r1, #9
	bl StageTask__SetAnimation
	b _0216BDEC
_0216BDE4:
	mov r1, #3
	bl StageTask__SetAnimation
_0216BDEC:
	ldr r0, [r5, #0x20]
	orr r0, r0, #4
	str r0, [r5, #0x20]
	ldr r0, [r4, #0x20]
	bic r0, r0, #0x20
	str r0, [r4, #0x20]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the arm is up: the body turns towards the player until the time runs out
NONMATCH_FUNC void BossF__State_ArmSwingAim(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);
    StageTask *target   = work->parent;

    switch (work->objWork.obj_3d->animID)
    {
        case BOSSFBODY_ANIM_SWING_R:
        case BOSSFBODY_ANIM_SWING_L:
            if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
            {
                StageTask__SetAnimation(&work->objWork, work->objWork.obj_3d->animID + 1);
                work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            }
            break;

        case BOSSFBODY_ANIM_SWING_R_AIM:
        case BOSSFBODY_ANIM_SWING_L_AIM:
            if (target != NULL)
            {
                s16 step = 0xA0 + 0x18 * worker->phase;
                if (work->objWork.userWork != 0)
                    step = 0x100 + 0x20 * worker->phase;

                u16 angle = FX_Atan2Idx(target->position.x - work->objWork.position.x, target->position.z - work->objWork.position.z);
                work->objWork.dir.y = ObjRoopMove16(work->objWork.dir.y, angle, step);
                BOSSF_ROT_Y(work, work->objWork.dir.y);

                // once it faces the player near enough, the wait ends as soon as it falls behind
                s32 diff = ObjRoopDiff16(angle, work->objWork.dir.y);
                if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
                {
                    if (diff > -0x1400 && diff < 0xA00)
                        worker->flags |= BOSSFBODY_FLAG_AIMED;
                    else if ((worker->flags & BOSSFBODY_FLAG_AIMED) != 0)
                        work->objWork.userTimer = -1;
                }
                else
                {
                    if (diff < 0x1400 && diff > -0xA00)
                        worker->flags |= BOSSFBODY_FLAG_AIMED;
                    else if ((worker->flags & BOSSFBODY_FLAG_AIMED) != 0)
                        work->objWork.userTimer = -1;
                }
            }

            work->objWork.userTimer--;
            if (work->objWork.userTimer < 0)
                BossF__Action_ArmSwingStrike(work);
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	ldr r1, [r7, #0x12c]
	ldr r5, [r7, #0x124]
	add r1, r1, #0x100
	ldrh r2, [r1, #0x74]
	ldr r1, [r7, #0x35c]
	cmp r2, #9
	addls pc, pc, r2, lsl #2
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0216BE34:
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
	b _0216BE5C
	b _0216BE88
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
	b _0216BE5C
	b _0216BE88
_0216BE5C:
	ldr r1, [r7, #0x20]
	tst r1, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	add r1, r2, #1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	ldr r0, [r7, #0x20]
	orr r0, r0, #4
	str r0, [r7, #0x20]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0216BE88:
	cmp r1, #0
	beq _0216BFB4
	ldrh r3, [r5, #0x26]
	ldr r2, [r7, #0x28]
	mov r4, #0xa0
	mov r0, #0x18
	mla r0, r3, r0, r4
	mov r0, r0, lsl #0x10
	cmp r2, #0
	mov r6, r0, asr #0x10
	beq _0216BEC4
	mov r0, #0x100
	add r0, r0, r3, lsl #5
	mov r0, r0, lsl #0x10
	mov r6, r0, asr #0x10
_0216BEC4:
	ldr r3, [r1, #0x44]
	ldr r0, [r7, #0x44]
	ldr r2, [r1, #0x4c]
	ldr r1, [r7, #0x4c]
	sub r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	mov r4, r0
	ldrh r0, [r7, #0x32]
	mov r1, r4
	mov r2, r6
	bl ObjRoopMove16
	strh r0, [r7, #0x32]
	ldrh r0, [r7, #0x32]
	ldr r3, [r7, #0x12c]
	ldr r2, =FX_SinCosTable_
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotY33_
	ldrh r1, [r7, #0x32]
	mov r0, r4
	bl ObjRoopDiff16
	ldr r1, [r7, #0x20]
	tst r1, #1
	beq _0216BF7C
	mov r1, #0x1400
	rsb r1, r1, #0
	cmp r0, r1
	ble _0216BF68
	cmp r0, #0xa00
	bge _0216BF68
	ldr r0, [r5, #0x20]
	orr r0, r0, #0x20
	str r0, [r5, #0x20]
	b _0216BFB4
_0216BF68:
	ldr r0, [r5, #0x20]
	tst r0, #0x20
	mvnne r0, #0
	strne r0, [r7, #0x2c]
	b _0216BFB4
_0216BF7C:
	cmp r0, #0x1400
	bge _0216BFA4
	mov r1, #0xa00
	rsb r1, r1, #0
	cmp r0, r1
	ble _0216BFA4
	ldr r0, [r5, #0x20]
	orr r0, r0, #0x20
	str r0, [r5, #0x20]
	b _0216BFB4
_0216BFA4:
	ldr r0, [r5, #0x20]
	tst r0, #0x20
	mvnne r0, #0
	strne r0, [r7, #0x2c]
_0216BFB4:
	ldr r0, [r7, #0x2c]
	subs r0, r0, #1
	str r0, [r7, #0x2c]
	ldmplia sp!, {r3, r4, r5, r6, r7, pc}
	mov r0, r7
	bl BossF__Action_ArmSwingStrike
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// the arm is drawn back before the blow
NONMATCH_FUNC void BossF__Action_ArmSwingStrike(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    SetTaskState(&work->objWork, BossF__State_ArmSwingStrike);
    if ((worker->flags & BOSSFBODY_FLAG_SWING_LEFT) != 0)
        StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SWING_L_WIND);
    else
        StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SWING_R_WIND);

    work->objWork.userTimer = 64;
    work->objWork.userTimer += -10 * worker->phase;
    if (work->objWork.userWork != 0)
    {
        work->objWork.userTimer = 24;
        work->objWork.userTimer += -3 * worker->phase;
    }

    worker->strikeStart  = work->objWork.position;
    worker->strikeTarget = work->objWork.position;
    worker->percent      = 0;
    worker->field_152    = 0;
    worker->flags &= ~BOSSFBODY_FLAG_IMPACT;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r1, =BossF__State_ArmSwingStrike
	str r1, [r5, #0xf4]
	ldr r1, [r4, #0x20]
	tst r1, #0x10
	beq _0216C000
	mov r1, #0xa
	bl StageTask__SetAnimation
	b _0216C008
_0216C000:
	mov r1, #4
	bl StageTask__SetAnimation
_0216C008:
	mov r2, #0x40
	str r2, [r5, #0x2c]
	ldrh r1, [r4, #0x26]
	sub r0, r2, #0x4a
	mla r0, r1, r0, r2
	str r0, [r5, #0x2c]
	ldr r0, [r5, #0x28]
	cmp r0, #0
	beq _0216C044
	mov r2, #0x18
	str r2, [r5, #0x2c]
	ldrh r1, [r4, #0x26]
	sub r0, r2, #0x1b
	mla r0, r1, r0, r2
	str r0, [r5, #0x2c]
_0216C044:
	add r5, r5, #0x44
	add r3, r4, #0x138
	ldmia r5, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r3, r4, #0x144
	ldmia r5, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	add r0, r4, #0x100
	mov r1, #0
	strh r1, [r0, #0x50]
	strh r1, [r0, #0x52]
	ldr r0, [r4, #0x20]
	bic r0, r0, #0x80
	str r0, [r4, #0x20]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the blow: the body lunges, hits the deck with its arm, then gets up and goes back
NONMATCH_FUNC void BossF__State_ArmSwingStrike(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);
    StageTask *target   = work->parent;

    switch (work->objWork.obj_3d->animID)
    {
        case BOSSFBODY_ANIM_SWING_R_WIND:
        case BOSSFBODY_ANIM_SWING_L_WIND:
            work->objWork.userTimer--;
            if (work->objWork.userTimer >= 0)
                return;

            if ((gPlayer->playerFlag & PLAYER_FLAG_DISABLE_INPUT_READ) != 0)
                work->objWork.userWork = 0;

            StageTask__SetAnimation(&work->objWork, work->objWork.obj_3d->animID + 1);
            if ((worker->flags & BOSSFBODY_FLAG_SWING_LEFT) != 0)
                worker->flags |= BOSSFBODY_FLAG_STRIKE_L;
            else
                worker->flags |= BOSSFBODY_FLAG_STRIKE_R;

            work->objWork.userTimer = 112;
            work->objWork.userTimer += -14 * worker->phase;
            if (work->objWork.userWork != 0)
            {
                work->objWork.userTimer = 42;
                work->objWork.userTimer = -(worker->phase << 2) + 42;
            }

            // turned far to a side, it also steps towards where it faces
            if (MATH_ABS(ObjRoopDiff16(0, work->objWork.dir.y)) > 0xE00)
            {
                fx32 reach = MultiplyFX(MATH_ABS(ObjRoopDiff16(0, work->objWork.dir.y)) - 0xE00, 0x60000);

                worker->strikeStart  = work->objWork.position;
                worker->strikeTarget = work->objWork.position;
                worker->percent      = 0;
                worker->strikeTarget.x += MultiplyFX(reach, FX_SinIdx(work->objWork.dir.y));
                worker->strikeTarget.z += MultiplyFX(reach, FX_CosIdx(work->objWork.dir.y));
            }

            work->objWork.obj_3d->ani.speedMultiplier = FLOAT_TO_FX32(1.0);
            work->objWork.obj_3d->ani.speedMultiplier += worker->phase << 11;
            BossFFX__CreateArmSwingWave(&work->objWork);
            BossF__PlaySfx(&work->objWork, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_F_PUNCH);
            break;

        case BOSSFBODY_ANIM_SWING_R_HIT:
        case BOSSFBODY_ANIM_SWING_L_HIT:
            worker->percent          = ObjSpdUpSet(worker->percent, 0x200, FLOAT_TO_FX32(1.0));
            work->objWork.position.x = ObjAlphaSet(worker->strikeTarget.x, worker->strikeStart.x, worker->percent);
            work->objWork.position.z = ObjAlphaSet(worker->strikeTarget.z, worker->strikeStart.z, worker->percent);

            if ((worker->flags & BOSSFBODY_FLAG_IMPACT) == 0 && BOSSF_FRAME(work) >= FLOAT_TO_FX32(18.0))
            {
                work->objWork.obj_3d->ani.speedMultiplier = FLOAT_TO_FX32(1.0);
                if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) == 0)
                    ShakeScreen(SCREENSHAKE_BIG_MIDDLE);
                worker->flags |= BOSSFBODY_FLAG_IMPACT;
            }

            if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) == 0)
                return;

            worker->flags |= BOSSFBODY_FLAG_IMPACT | BOSSFBODY_FLAG_ARM_DOWN;
            if (worker->turnSpeed != 0)
            {
                worker->flags = (worker->flags & ~BOSSFBODY_FLAG_ARM_DOWN) | BOSSFBODY_FLAG_ARM_KNOCKED;
                if (work->objWork.hitstopTimer == 0)
                {
                    worker->turnSpeed = ObjShiftSet(worker->turnSpeed, 0, 3, 0xC0, 4);
                    work->objWork.dir.y += worker->turnSpeed;
                    BOSSF_ROT_Y(work, work->objWork.dir.y);
                }
            }
            if (worker->turnSpeed != 0)
                return;

            work->objWork.userTimer--;
            if (work->objWork.userTimer >= 0)
                return;

            work->objWork.obj_3d->ani.speedMultiplier = FLOAT_TO_FX32(1.0);
            worker->flags &= ~(BOSSFBODY_FLAG_ARM_DOWN | BOSSFBODY_FLAG_ARM_KNOCKED | BOSSFBODY_FLAG_STRIKE_L | BOSSFBODY_FLAG_STRIKE_R);
            if (work->objWork.userWork == 0)
            {
                StageTask__SetAnimation(&work->objWork, work->objWork.obj_3d->animID + 1);
            }
            else
            {
                BossF__PlaySfx(&work->objWork, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_FURIKABURI);
                if ((worker->flags & BOSSFBODY_FLAG_SWING_LEFT) != 0)
                    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SWING_L_DOWN);
                else
                    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SWING_R_DOWN);
            }

            if (worker->strikeTarget.x != worker->strikeStart.x)
            {
                // it had stepped: hop back
                work->objWork.velocity.y = -0x8000;
                work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING;
                work->objWork.shakeTimer   = 0x4000;
                work->objWork.hitstopTimer = 0x4000;
            }
            break;

        case BOSSFBODY_ANIM_SWING_R_BACK:
        case BOSSFBODY_ANIM_SWING_R_DOWN:
        case BOSSFBODY_ANIM_SWING_L_BACK:
        case BOSSFBODY_ANIM_SWING_L_DOWN:
            worker->percent          = ObjSpdDownSet(worker->percent, 0xA0);
            work->objWork.position.x = ObjAlphaSet(worker->strikeTarget.x, worker->strikeStart.x, worker->percent);
            work->objWork.position.z = ObjAlphaSet(worker->strikeTarget.z, worker->strikeStart.z, worker->percent);

            if (worker->strikeTarget.x != worker->strikeStart.x)
            {
                work->objWork.position.y += work->objWork.velocity.y;
                work->objWork.velocity.y = ObjSpdUpSet(work->objWork.velocity.y, 0xC00, 0x1A000);
                if (work->objWork.position.y >= worker->strikeStart.y)
                {
                    work->objWork.position.y = worker->strikeStart.y;
                    if ((work->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) != 0)
                    {
                        ShakeScreenCycle(0x6000, 0x3000, 0x266);
                        work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_IS_FALLING;
                        BossF__PlaySfx(&work->objWork, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_BOAST_ON);
                    }
                }
            }

            if (work->objWork.userWork == 0)
            {
                work->objWork.dir.y = ObjRoopMove16(work->objWork.dir.y, 0, 0xA0);
                BOSSF_ROT_Y(work, work->objWork.dir.y);
            }
            else if (target != NULL)
            {
                u16 angle = FX_Atan2Idx(target->position.x - work->objWork.position.x, target->position.z - work->objWork.position.z);
                work->objWork.dir.y = ObjRoopMove16(work->objWork.dir.y, angle, 0xA0);
                BOSSF_ROT_Y(work, work->objWork.dir.y);
            }

            if ((work->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) != 0)
                return;
            if (work->objWork.dir.y != 0 && work->objWork.userWork == 0)
                return;
            if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) == 0)
                return;

            work->objWork.position.y = worker->strikeStart.y;
            work->objWork.velocity.y = 0;
            work->objWork.obj_3d->ani.animFlags[B3D_ANIM_JOINT_ANIM] &= ~ANIMATORMDL_FLAG_BLEND_ANIMATIONS;
            if (work->objWork.userWork != 0)
                BossF__Action_ArmSwingBack(work);
            else
                BossF__Action_Idle(work);
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	mov r5, r0
	ldr r0, [r5, #0x12c]
	ldr r4, [r5, #0x124]
	add r0, r0, #0x100
	ldrh r0, [r0, #0x74]
	ldr r6, [r5, #0x35c]
	cmp r0, #0xd
	addls pc, pc, r0, lsl #2
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_0216C0AC:
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	b _0216C0E4
	b _0216C2D4
	b _0216C4D0
	b _0216C4D0
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	b _0216C0E4
	b _0216C2D4
	b _0216C4D0
	b _0216C4D0
_0216C0E4:
	ldr r0, [r5, #0x2c]
	subs r0, r0, #1
	str r0, [r5, #0x2c]
	ldmplia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x5d8]
	tst r0, #0x200000
	movne r0, #0
	strne r0, [r5, #0x28]
	ldr r1, [r5, #0x12c]
	mov r0, r5
	add r1, r1, #0x100
	ldrh r1, [r1, #0x74]
	add r1, r1, #1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	ldr r0, [r4, #0x20]
	mov r2, #0x70
	tst r0, #0x10
	orrne r0, r0, #1
	orreq r0, r0, #2
	str r0, [r4, #0x20]
	str r2, [r5, #0x2c]
	ldrh r1, [r4, #0x26]
	sub r0, r2, #0x7e
	mla r0, r1, r0, r2
	str r0, [r5, #0x2c]
	ldr r0, [r5, #0x28]
	cmp r0, #0
	beq _0216C180
	mov r1, #0x2a
	str r1, [r5, #0x2c]
	ldrh r0, [r4, #0x26]
	mov r0, r0, lsl #2
	rsb r0, r0, #0
	add r0, r0, #0x2a
	str r0, [r5, #0x2c]
_0216C180:
	ldrh r1, [r5, #0x32]
	mov r0, #0
	bl ObjRoopDiff16
	cmp r0, #0
	ldrh r1, [r5, #0x32]
	mov r0, #0
	bge _0216C1A8
	bl ObjRoopDiff16
	rsb r0, r0, #0
	b _0216C1AC
_0216C1A8:
	bl ObjRoopDiff16
_0216C1AC:
	cmp r0, #0xe00
	ble _0216C29C
	ldrh r1, [r5, #0x32]
	mov r0, #0
	bl ObjRoopDiff16
	cmp r0, #0
	ldrh r1, [r5, #0x32]
	mov r0, #0
	bge _0216C1DC
	bl ObjRoopDiff16
	rsb r0, r0, #0
	b _0216C1E0
_0216C1DC:
	bl ObjRoopDiff16
_0216C1E0:
	add r6, r5, #0x44
	sub r8, r0, #0xe00
	mov r7, #0x60000
	umull ip, r3, r8, r7
	mov lr, #0
	add r9, r4, #0x138
	ldmia r6, {r0, r1, r2}
	stmia r9, {r0, r1, r2}
	adds ip, ip, #0x800
	mla r3, r8, lr, r3
	mov r0, r8, asr #0x1f
	mla r3, r0, r7, r3
	add r7, r4, #0x144
	ldmia r6, {r0, r1, r2}
	stmia r7, {r0, r1, r2}
	add r0, r4, #0x100
	strh lr, [r0, #0x50]
	ldrh r0, [r5, #0x32]
	ldr r6, =FX_SinCosTable_
	adc r2, r3, #0
	mov r0, r0, asr #4
	mov r0, r0, lsl #2
	mov r1, ip, lsr #0xc
	ldrsh r0, [r6, r0]
	orr r1, r1, r2, lsl #20
	ldr r3, [r4, #0x144]
	smull r2, r0, r1, r0
	adds r2, r2, #0x800
	adc r0, r0, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r0, lsl #20
	add r0, r3, r2
	str r0, [r4, #0x144]
	ldrh r2, [r5, #0x32]
	ldr r0, [r4, #0x14c]
	mov r2, r2, asr #4
	mov r2, r2, lsl #1
	add r2, r2, #1
	mov r2, r2, lsl #1
	ldrsh r2, [r6, r2]
	smull r3, r2, r1, r2
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	add r0, r0, r2
	str r0, [r4, #0x14c]
_0216C29C:
	ldr r0, [r5, #0x12c]
	mov r1, #0x1000
	str r1, [r0, #0x118]
	ldr r3, [r5, #0x12c]
	ldrh r1, [r4, #0x26]
	ldr r2, [r3, #0x118]
	mov r0, r5
	add r1, r2, r1, lsl #11
	str r1, [r3, #0x118]
	bl BossFFX__CreateArmSwingWave
	ldr r1, =0x00000129
	mov r0, r5
	bl BossF__PlaySfx
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_0216C2D4:
	add r0, r4, #0x100
	ldrh r0, [r0, #0x50]
	mov r1, #0x200
	mov r2, #0x1000
	bl ObjSpdUpSet
	add r1, r4, #0x100
	strh r0, [r1, #0x50]
	ldrh r2, [r1, #0x50]
	ldr r0, [r4, #0x144]
	ldr r1, [r4, #0x138]
	bl ObjAlphaSet
	str r0, [r5, #0x44]
	add r0, r4, #0x100
	ldrh r2, [r0, #0x50]
	ldr r0, [r4, #0x14c]
	ldr r1, [r4, #0x140]
	bl ObjAlphaSet
	str r0, [r5, #0x4c]
	ldr r0, [r4, #0x20]
	tst r0, #0x80
	bne _0216C364
	ldr r1, [r5, #0x12c]
	ldr r0, [r1, #0xe4]
	ldr r0, [r0, #0]
	cmp r0, #0x12000
	blt _0216C364
	mov r0, #0x1000
	str r0, [r1, #0x118]
	ldr r0, [r5, #0x20]
	tst r0, #8
	bne _0216C358
	mov r0, #9
	bl ShakeScreen
_0216C358:
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x80
	str r0, [r4, #0x20]
_0216C364:
	ldr r0, [r5, #0x20]
	tst r0, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x84
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x154]
	cmp r0, #0
	beq _0216C400
	ldr r0, [r4, #0x20]
	bic r0, r0, #4
	orr r0, r0, #8
	str r0, [r4, #0x20]
	ldr r0, [r5, #8]
	cmp r0, #0
	bne _0216C400
	mov r0, #4
	str r0, [sp]
	ldr r0, [r4, #0x154]
	mov r1, #0
	mov r2, #3
	mov r3, #0xc0
	bl ObjShiftSet
	str r0, [r4, #0x154]
	ldrh r1, [r5, #0x32]
	ldr r2, =FX_SinCosTable_
	add r0, r1, r0
	strh r0, [r5, #0x32]
	ldrh r0, [r5, #0x32]
	ldr r3, [r5, #0x12c]
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotY33_
_0216C400:
	ldr r0, [r4, #0x154]
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldr r0, [r5, #0x2c]
	subs r0, r0, #1
	str r0, [r5, #0x2c]
	ldmplia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldr r0, [r5, #0x12c]
	mov r1, #0x1000
	str r1, [r0, #0x118]
	ldr r0, [r4, #0x20]
	bic r0, r0, #0xc
	bic r0, r0, #3
	str r0, [r4, #0x20]
	ldr r0, [r5, #0x28]
	cmp r0, #0
	bne _0216C468
	ldr r1, [r5, #0x12c]
	mov r0, r5
	add r1, r1, #0x100
	ldrh r1, [r1, #0x74]
	add r1, r1, #1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	b _0216C498
_0216C468:
	mov r0, r5
	mov r1, #0x128
	bl BossF__PlaySfx
	ldr r0, [r4, #0x20]
	tst r0, #0x10
	mov r0, r5
	beq _0216C490
	mov r1, #0xd
	bl StageTask__SetAnimation
	b _0216C498
_0216C490:
	mov r1, #7
	bl StageTask__SetAnimation
_0216C498:
	ldr r1, [r4, #0x144]
	ldr r0, [r4, #0x138]
	cmp r1, r0
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	mov r0, #0x8000
	rsb r0, r0, #0
	str r0, [r5, #0x9c]
	ldr r1, [r5, #0x1c]
	mov r0, #0x4000
	orr r1, r1, #0x10
	str r1, [r5, #0x1c]
	str r0, [r5, #4]
	str r0, [r5, #8]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_0216C4D0:
	add r0, r4, #0x100
	ldrh r0, [r0, #0x50]
	mov r1, #0xa0
	bl ObjSpdDownSet
	add r1, r4, #0x100
	strh r0, [r1, #0x50]
	ldrh r2, [r1, #0x50]
	ldr r0, [r4, #0x144]
	ldr r1, [r4, #0x138]
	bl ObjAlphaSet
	str r0, [r5, #0x44]
	add r0, r4, #0x100
	ldrh r2, [r0, #0x50]
	ldr r0, [r4, #0x14c]
	ldr r1, [r4, #0x140]
	bl ObjAlphaSet
	str r0, [r5, #0x4c]
	ldr r1, [r4, #0x144]
	ldr r0, [r4, #0x138]
	cmp r1, r0
	beq _0216C590
	ldr r2, [r5, #0x48]
	ldr r0, [r5, #0x9c]
	mov r1, #0xc00
	add r0, r2, r0
	str r0, [r5, #0x48]
	ldr r0, [r5, #0x9c]
	mov r2, #0x1a000
	bl ObjSpdUpSet
	str r0, [r5, #0x9c]
	ldr r1, [r4, #0x13c]
	ldr r0, [r5, #0x48]
	cmp r0, r1
	blt _0216C590
	str r1, [r5, #0x48]
	ldr r0, [r5, #0x1c]
	tst r0, #0x10
	beq _0216C590
	ldr r2, =0x00000266
	mov r0, #0x6000
	mov r1, #0x3000
	bl ShakeScreenCycle
	ldr r1, [r5, #0x1c]
	mov r0, r5
	bic r2, r1, #0x10
	mov r1, #6
	str r2, [r5, #0x1c]
	bl BossF__PlaySfx
_0216C590:
	ldr r0, [r5, #0x28]
	cmp r0, #0
	bne _0216C5E4
	ldrh r0, [r5, #0x32]
	mov r1, #0
	mov r2, #0xa0
	bl ObjRoopMove16
	strh r0, [r5, #0x32]
	ldrh r0, [r5, #0x32]
	ldr r3, [r5, #0x12c]
	ldr r2, =FX_SinCosTable_
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotY33_
	b _0216C64C
_0216C5E4:
	cmp r6, #0
	beq _0216C64C
	ldr r3, [r6, #0x44]
	ldr r0, [r5, #0x44]
	ldr r2, [r6, #0x4c]
	ldr r1, [r5, #0x4c]
	sub r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	mov r1, r0
	ldrh r0, [r5, #0x32]
	mov r2, #0xa0
	bl ObjRoopMove16
	strh r0, [r5, #0x32]
	ldrh r0, [r5, #0x32]
	ldr r3, [r5, #0x12c]
	ldr r2, =FX_SinCosTable_
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotY33_
_0216C64C:
	ldr r0, [r5, #0x1c]
	tst r0, #0x10
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldrh r0, [r5, #0x32]
	cmp r0, #0
	beq _0216C670
	ldr r0, [r5, #0x28]
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_0216C670:
	ldr r0, [r5, #0x20]
	tst r0, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldr r1, [r4, #0x13c]
	mov r0, #0
	str r1, [r5, #0x48]
	str r0, [r5, #0x9c]
	ldr r0, [r5, #0x12c]
	add r0, r0, #0x100
	ldrh r1, [r0, #0xc]
	bic r1, r1, #4
	strh r1, [r0, #0xc]
	ldr r0, [r5, #0x28]
	cmp r0, #0
	mov r0, r5
	beq _0216C6B8
	bl BossF__Action_ArmSwingBack
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_0216C6B8:
	bl BossF__Action_Idle
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// the arm's blow was answered: it is knocked away and the body turns with it
NONMATCH_FUNC void BossF__KnockArmAway(StageTask *body, s32 speed)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(body, BossFWorker);

    if (body->state != (StageTaskState)BossF__State_ArmSwingStrike && body->state != (StageTaskState)BossF__State_ArmFlurry)
        return;

    if (body->obj_3d->animID != BOSSFBODY_ANIM_SWING_R_HIT && body->obj_3d->animID != BOSSFBODY_ANIM_SWING_L_HIT)
        return;

    if (body->state == (StageTaskState)BossF__State_ArmFlurry && body->userWork != 0)
        speed >>= 3;

    worker->turnSpeed  = speed;
    body->hitstopTimer = 0x8000;
    body->userTimer >>= 2;
#else
    // clang-format off
	ldr ip, [r0, #0xf4]
	ldr r2, =BossF__State_ArmSwingStrike
	ldr r3, [r0, #0x124]
	cmp ip, r2
	ldrne r2, =BossF__State_ArmFlurry
	cmpne ip, r2
	bxne lr
	ldr r2, [r0, #0x12c]
	add r2, r2, #0x100
	ldrh r2, [r2, #0x74]
	cmp r2, #5
	cmpne r2, #0xb
	bxne lr
	ldr r2, =BossF__State_ArmFlurry
	cmp ip, r2
	bne _0216C71C
	ldr r2, [r0, #0x28]
	cmp r2, #0
	movne r1, r1, asr #3
_0216C71C:
	str r1, [r3, #0x154]
	mov r1, #0x8000
	str r1, [r0, #8]
	ldr r1, [r0, #0x2c]
	mov r1, r1, asr #2
	str r1, [r0, #0x2c]
	bx lr
// clang-format on
#endif
}

// five quick swings, one arm and then the other
NONMATCH_FUNC void BossF__Action_ArmFlurry(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    SetTaskState(&work->objWork, BossF__State_ArmFlurry);
    work->parent  = &gPlayer->objWork;
    worker->phase = BossFStage__GetPhase();

    work->objWork.userTimer = 60;
    work->objWork.userTimer += -6 * worker->phase;
    work->objWork.userWork = 4; // swings still to come

    worker->moveStart = work->objWork.position;

    worker->flags &= ~BOSSFBODY_FLAG_SWING_LEFT;
    if ((mtMathRand() & 1) != 0)
        worker->flags |= BOSSFBODY_FLAG_SWING_LEFT;

    if ((worker->flags & BOSSFBODY_FLAG_SWING_LEFT) != 0)
        StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SWING_L);
    else
        StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SWING_R);

    worker->flags &= ~BOSSFBODY_FLAG_AIMED;
    BossF__PlaySfx(&work->objWork, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_FURIKABURI);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r1, =BossF__State_ArmFlurry
	ldr r0, =gPlayer
	str r1, [r5, #0xf4]
	ldr r0, [r0, #0]
	str r0, [r5, #0x35c]
	bl BossFStage__GetPhase
	mov r2, #0x3c
	strh r0, [r4, #0x26]
	str r2, [r5, #0x2c]
	ldrh r1, [r4, #0x26]
	sub r0, r2, #0x42
	add r3, r4, #0x12c
	mla r0, r1, r0, r2
	str r0, [r5, #0x2c]
	mov r0, #4
	str r0, [r5, #0x28]
	add r0, r5, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r4, #0x20]
	ldr r2, =_mt_math_rand
	bic r0, r0, #0x10
	str r0, [r4, #0x20]
	ldr r3, [r2, #0]
	ldr r0, =0x00196225
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	tst r0, #1
	ldrne r0, [r4, #0x20]
	orrne r0, r0, #0x10
	strne r0, [r4, #0x20]
	ldr r0, [r4, #0x20]
	tst r0, #0x10
	mov r0, r5
	beq _0216C7F4
	mov r1, #8
	bl StageTask__SetAnimation
	b _0216C7FC
_0216C7F4:
	mov r1, #2
	bl StageTask__SetAnimation
_0216C7FC:
	ldr r1, [r4, #0x20]
	mov r0, r5
	bic r2, r1, #0x20
	mov r1, #0x128
	str r2, [r4, #0x20]
	bl BossF__PlaySfx
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the whole flurry: raise, wind up, hit, and on to the next arm
NONMATCH_FUNC void BossF__State_ArmFlurry(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);
    StageTask *target   = work->parent;

    switch (work->objWork.obj_3d->animID)
    {
        case BOSSFBODY_ANIM_SWING_R:
        case BOSSFBODY_ANIM_SWING_L:
            if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
            {
                StageTask__SetAnimation(&work->objWork, work->objWork.obj_3d->animID + 1);
                work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            }
            break;

        case BOSSFBODY_ANIM_SWING_R_AIM:
        case BOSSFBODY_ANIM_SWING_L_AIM:
            work->objWork.userTimer--;
            if (work->objWork.userTimer >= 0)
                return;

            if ((worker->flags & BOSSFBODY_FLAG_SWING_LEFT) != 0)
                StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SWING_L_WIND);
            else
                StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SWING_R_WIND);

            worker->field_152       = 0;
            work->objWork.userTimer = 24;
            break;

        case BOSSFBODY_ANIM_SWING_R_WIND:
        case BOSSFBODY_ANIM_SWING_L_WIND:
            work->objWork.userTimer--;
            if (work->objWork.userTimer >= 0)
                return;

            if ((gPlayer->playerFlag & PLAYER_FLAG_DISABLE_INPUT_READ) != 0)
                work->objWork.userWork = 0;

            worker->flags &= ~BOSSFBODY_FLAG_IMPACT;
            StageTask__SetAnimation(&work->objWork, work->objWork.obj_3d->animID + 1);
            if ((worker->flags & BOSSFBODY_FLAG_SWING_LEFT) != 0)
                worker->flags |= BOSSFBODY_FLAG_STRIKE_L;
            else
                worker->flags |= BOSSFBODY_FLAG_STRIKE_R;

            if (work->objWork.userWork != 0)
            {
                work->objWork.userTimer = 10;
            }
            else
            {
                work->objWork.userTimer = 120;
                work->objWork.userTimer += -14 * worker->phase;
            }

            work->objWork.obj_3d->ani.speedMultiplier = FLOAT_TO_FX32(1.0);
            work->objWork.obj_3d->ani.speedMultiplier += worker->phase << 11;
            BossFFX__CreateArmSwingWave(&work->objWork);
            BossF__PlaySfx(&work->objWork, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_F_PUNCH);
            break;

        case BOSSFBODY_ANIM_SWING_R_HIT:
        case BOSSFBODY_ANIM_SWING_L_HIT:
            if ((worker->flags & BOSSFBODY_FLAG_IMPACT) == 0 && BOSSF_FRAME(work) >= FLOAT_TO_FX32(18.0))
            {
                work->objWork.obj_3d->ani.speedMultiplier = FLOAT_TO_FX32(1.0);
                if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) == 0)
                {
                    if (work->objWork.userWork != 0)
                        ShakeScreen(SCREENSHAKE_BIG_MIDDLE);
                    else
                        ShakeScreen(SCREENSHAKE_MASSIVE_MIDDLE);
                }
                worker->flags |= BOSSFBODY_FLAG_IMPACT;
            }

            if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) == 0)
                return;

            worker->flags |= BOSSFBODY_FLAG_IMPACT | BOSSFBODY_FLAG_ARM_DOWN;
            if (worker->turnSpeed != 0)
            {
                worker->flags = (worker->flags & ~BOSSFBODY_FLAG_ARM_DOWN) | BOSSFBODY_FLAG_ARM_KNOCKED;
                if (work->objWork.hitstopTimer == 0)
                {
                    worker->turnSpeed = ObjShiftSet(worker->turnSpeed, 0, 3, 0xC0, 4);
                    work->objWork.dir.y += worker->turnSpeed;
                    BOSSF_ROT_Y(work, work->objWork.dir.y);
                }
            }
            if (worker->turnSpeed != 0)
                return;

            work->objWork.userTimer--;
            if (work->objWork.userTimer >= 0)
                return;

            work->objWork.obj_3d->ani.speedMultiplier = FLOAT_TO_FX32(1.0);
            worker->flags &= ~(BOSSFBODY_FLAG_ARM_DOWN | BOSSFBODY_FLAG_ARM_KNOCKED | BOSSFBODY_FLAG_STRIKE_L | BOSSFBODY_FLAG_STRIKE_R);
            if (work->objWork.userWork == 0)
            {
                StageTask__SetAnimation(&work->objWork, work->objWork.obj_3d->animID + 1);
            }
            else
            {
                BossF__PlaySfx(&work->objWork, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_FURIKABURI);
                if ((worker->flags & BOSSFBODY_FLAG_SWING_LEFT) != 0)
                    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SWING_L_DOWN);
                else
                    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SWING_R_DOWN);
            }
            break;

        case BOSSFBODY_ANIM_SWING_R_BACK:
        case BOSSFBODY_ANIM_SWING_R_DOWN:
        case BOSSFBODY_ANIM_SWING_L_BACK:
        case BOSSFBODY_ANIM_SWING_L_DOWN:
            if (work->objWork.userWork == 0)
            {
                work->objWork.dir.y = ObjRoopMove16(work->objWork.dir.y, 0, 0xA0);
                BOSSF_ROT_Y(work, work->objWork.dir.y);
            }
            else if (target != NULL && worker->phase != 0)
            {
                s16 step  = 0x10 + 0xD * worker->phase;
                u16 angle = FX_Atan2Idx(target->position.x - work->objWork.position.x, target->position.z - work->objWork.position.z);
                work->objWork.dir.y = ObjRoopMove16(work->objWork.dir.y, angle, step);
                BOSSF_ROT_Y(work, work->objWork.dir.y);
            }

            if (work->objWork.dir.y != 0 && work->objWork.userWork == 0)
                return;
            if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) == 0)
                return;

            if (work->objWork.userWork != 0)
            {
                work->objWork.userTimer = 4;
                work->objWork.userWork--;

                worker->flags ^= BOSSFBODY_FLAG_SWING_LEFT;
                if ((worker->flags & BOSSFBODY_FLAG_SWING_LEFT) != 0)
                    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SWING_L_WIND);
                else
                    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SWING_R_WIND);

                work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
                worker->flags &= ~BOSSFBODY_FLAG_AIMED;
            }
            else
            {
                BossF__Action_Idle(work);
            }
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #4
	mov r5, r0
	ldr r3, [r5, #0x12c]
	ldr r4, [r5, #0x124]
	add r1, r3, #0x100
	ldrh r2, [r1, #0x74]
	ldr r1, [r5, #0x35c]
	cmp r2, #0xd
	addls pc, pc, r2, lsl #2
	b _0216CD04
_0216C858:
	b _0216CD04
	b _0216CD04
	b _0216C890
	b _0216C8C4
	b _0216C914
	b _0216C9E4
	b _0216CB90
	b _0216CB90
	b _0216C890
	b _0216C8C4
	b _0216C914
	b _0216C9E4
	b _0216CB90
	b _0216CB90
_0216C890:
	ldr r1, [r5, #0x20]
	tst r1, #8
	addeq sp, sp, #4
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	add r1, r2, #1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	ldr r0, [r5, #0x20]
	add sp, sp, #4
	orr r0, r0, #4
	str r0, [r5, #0x20]
	ldmia sp!, {r3, r4, r5, r6, pc}
_0216C8C4:
	ldr r1, [r5, #0x2c]
	subs r1, r1, #1
	addpl sp, sp, #4
	str r1, [r5, #0x2c]
	ldmplia sp!, {r3, r4, r5, r6, pc}
	ldr r1, [r4, #0x20]
	tst r1, #0x10
	beq _0216C8F0
	mov r1, #0xa
	bl StageTask__SetAnimation
	b _0216C8F8
_0216C8F0:
	mov r1, #4
	bl StageTask__SetAnimation
_0216C8F8:
	add r0, r4, #0x100
	mov r1, #0
	strh r1, [r0, #0x52]
	mov r0, #0x18
	add sp, sp, #4
	str r0, [r5, #0x2c]
	ldmia sp!, {r3, r4, r5, r6, pc}
_0216C914:
	ldr r0, [r5, #0x2c]
	subs r0, r0, #1
	addpl sp, sp, #4
	str r0, [r5, #0x2c]
	ldmplia sp!, {r3, r4, r5, r6, pc}
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x5d8]
	tst r0, #0x200000
	movne r0, #0
	strne r0, [r5, #0x28]
	ldr r1, [r4, #0x20]
	mov r0, r5
	bic r1, r1, #0x80
	str r1, [r4, #0x20]
	ldr r1, [r5, #0x12c]
	add r1, r1, #0x100
	ldrh r1, [r1, #0x74]
	add r1, r1, #1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	ldr r0, [r4, #0x20]
	tst r0, #0x10
	orrne r0, r0, #1
	orreq r0, r0, #2
	str r0, [r4, #0x20]
	ldr r0, [r5, #0x28]
	cmp r0, #0
	movne r0, #0xa
	bne _0216C9A4
	mov r2, #0x78
	str r2, [r5, #0x2c]
	ldrh r1, [r4, #0x26]
	sub r0, r2, #0x86
	mla r0, r1, r0, r2
_0216C9A4:
	str r0, [r5, #0x2c]
	ldr r0, [r5, #0x12c]
	mov r1, #0x1000
	str r1, [r0, #0x118]
	ldr r3, [r5, #0x12c]
	ldrh r1, [r4, #0x26]
	ldr r2, [r3, #0x118]
	mov r0, r5
	add r1, r2, r1, lsl #11
	str r1, [r3, #0x118]
	bl BossFFX__CreateArmSwingWave
	ldr r1, =0x00000129
	mov r0, r5
	bl BossF__PlaySfx
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_0216C9E4:
	ldr r0, [r4, #0x20]
	tst r0, #0x80
	bne _0216CA40
	ldr r0, [r3, #0xe4]
	ldr r0, [r0, #0]
	cmp r0, #0x12000
	blt _0216CA40
	mov r0, #0x1000
	str r0, [r3, #0x118]
	ldr r0, [r5, #0x20]
	tst r0, #8
	bne _0216CA34
	ldr r0, [r5, #0x28]
	cmp r0, #0
	beq _0216CA2C
	mov r0, #9
	bl ShakeScreen
	b _0216CA34
_0216CA2C:
	mov r0, #0xa
	bl ShakeScreen
_0216CA34:
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x80
	str r0, [r4, #0x20]
_0216CA40:
	ldr r0, [r5, #0x20]
	tst r0, #8
	addeq sp, sp, #4
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x84
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x154]
	cmp r0, #0
	beq _0216CAE0
	ldr r0, [r4, #0x20]
	bic r0, r0, #4
	orr r0, r0, #8
	str r0, [r4, #0x20]
	ldr r0, [r5, #8]
	cmp r0, #0
	bne _0216CAE0
	mov r0, #4
	str r0, [sp]
	ldr r0, [r4, #0x154]
	mov r1, #0
	mov r2, #3
	mov r3, #0xc0
	bl ObjShiftSet
	str r0, [r4, #0x154]
	ldrh r1, [r5, #0x32]
	ldr r2, =FX_SinCosTable_
	add r0, r1, r0
	strh r0, [r5, #0x32]
	ldrh r0, [r5, #0x32]
	ldr r3, [r5, #0x12c]
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotY33_
_0216CAE0:
	ldr r0, [r4, #0x154]
	cmp r0, #0
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, r5, r6, pc}
	ldr r0, [r5, #0x2c]
	subs r0, r0, #1
	addpl sp, sp, #4
	str r0, [r5, #0x2c]
	ldmplia sp!, {r3, r4, r5, r6, pc}
	ldr r0, [r5, #0x12c]
	mov r1, #0x1000
	str r1, [r0, #0x118]
	ldr r0, [r4, #0x20]
	bic r0, r0, #0xc
	bic r0, r0, #3
	str r0, [r4, #0x20]
	ldr r0, [r5, #0x28]
	cmp r0, #0
	bne _0216CB54
	ldr r1, [r5, #0x12c]
	mov r0, r5
	add r1, r1, #0x100
	ldrh r1, [r1, #0x74]
	add r1, r1, #1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_0216CB54:
	mov r0, r5
	mov r1, #0x128
	bl BossF__PlaySfx
	ldr r0, [r4, #0x20]
	tst r0, #0x10
	mov r0, r5
	beq _0216CB80
	mov r1, #0xd
	bl StageTask__SetAnimation
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_0216CB80:
	mov r1, #7
	bl StageTask__SetAnimation
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_0216CB90:
	ldr r0, [r5, #0x28]
	cmp r0, #0
	bne _0216CBE4
	ldrh r0, [r5, #0x32]
	mov r1, #0
	mov r2, #0xa0
	bl ObjRoopMove16
	strh r0, [r5, #0x32]
	ldrh r0, [r5, #0x32]
	ldr r3, [r5, #0x12c]
	ldr r2, =FX_SinCosTable_
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotY33_
	b _0216CC68
_0216CBE4:
	cmp r1, #0
	ldrneh r3, [r4, #0x26]
	cmpne r3, #0
	beq _0216CC68
	mov r2, #0x10
	mov r0, #0xd
	mla r0, r3, r0, r2
	mov r2, r0, lsl #0x10
	ldr ip, [r1, #0x44]
	ldr r0, [r5, #0x44]
	ldr r3, [r1, #0x4c]
	ldr r1, [r5, #0x4c]
	sub r0, ip, r0
	sub r1, r3, r1
	mov r6, r2, asr #0x10
	bl FX_Atan2Idx
	mov r1, r0
	ldrh r0, [r5, #0x32]
	mov r2, r6
	bl ObjRoopMove16
	strh r0, [r5, #0x32]
	ldrh r0, [r5, #0x32]
	ldr r3, [r5, #0x12c]
	ldr r2, =FX_SinCosTable_
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotY33_
_0216CC68:
	ldrh r0, [r5, #0x32]
	cmp r0, #0
	beq _0216CC84
	ldr r0, [r5, #0x28]
	cmp r0, #0
	addeq sp, sp, #4
	ldmeqia sp!, {r3, r4, r5, r6, pc}
_0216CC84:
	ldr r0, [r5, #0x20]
	tst r0, #8
	addeq sp, sp, #4
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	ldr r0, [r5, #0x28]
	cmp r0, #0
	beq _0216CCFC
	mov r1, #4
	str r1, [r5, #0x2c]
	ldr r0, [r5, #0x28]
	sub r0, r0, #1
	str r0, [r5, #0x28]
	ldr r0, [r4, #0x20]
	eor r0, r0, #0x10
	str r0, [r4, #0x20]
	tst r0, #0x10
	mov r0, r5
	beq _0216CCD8
	mov r1, #0xa
	bl StageTask__SetAnimation
	b _0216CCDC
_0216CCD8:
	bl StageTask__SetAnimation
_0216CCDC:
	ldr r0, [r5, #0x20]
	add sp, sp, #4
	orr r0, r0, #4
	str r0, [r5, #0x20]
	ldr r0, [r4, #0x20]
	bic r0, r0, #0x20
	str r0, [r4, #0x20]
	ldmia sp!, {r3, r4, r5, r6, pc}
_0216CCFC:
	mov r0, r5
	bl BossF__Action_Idle
_0216CD04:
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// sends an arm flying at the player
NONMATCH_FUNC void BossF__Action_ArmLaunch(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    SetTaskState(&work->objWork, BossF__State_ArmLaunch);
    work->parent      = &gPlayer->objWork;
    worker->phase     = BossFStage__GetPhase();
    worker->moveStart = work->objWork.position;

    worker->flags &= ~BOSSFBODY_FLAG_SWING_LEFT;
    if ((mtMathRand() & 1) != 0)
        worker->flags |= BOSSFBODY_FLAG_SWING_LEFT;

    if ((worker->flags & BOSSFBODY_FLAG_SWING_LEFT) != 0)
        StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_LAUNCH_L);
    else
        StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_LAUNCH_R);

    BossF__PlaySfx(&work->objWork, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_FURIKABURI);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r1, =BossF__State_ArmLaunch
	ldr r0, =gPlayer
	str r1, [r5, #0xf4]
	ldr r0, [r0, #0]
	str r0, [r5, #0x35c]
	bl BossFStage__GetPhase
	strh r0, [r4, #0x26]
	add r0, r5, #0x44
	add r3, r4, #0x12c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r4, #0x20]
	ldr r2, =_mt_math_rand
	bic r0, r0, #0x10
	str r0, [r4, #0x20]
	ldr r3, [r2, #0]
	ldr r0, =0x00196225
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	tst r0, #1
	ldrne r0, [r4, #0x20]
	orrne r0, r0, #0x10
	strne r0, [r4, #0x20]
	ldr r0, [r4, #0x20]
	tst r0, #0x10
	mov r0, r5
	beq _0216CDAC
	mov r1, #0x21
	bl StageTask__SetAnimation
	b _0216CDB4
_0216CDAC:
	mov r1, #0x20
	bl StageTask__SetAnimation
_0216CDB4:
	mov r0, r5
	mov r1, #0x128
	bl BossF__PlaySfx
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// launches one arm and, in the last phase, the other while the first is away; then waits for both
NONMATCH_FUNC void BossF__State_ArmLaunch(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);
    BossFStage *stage   = (BossFStage *)work->objWork.parentObj;

    switch (work->objWork.obj_3d->animID)
    {
        case BOSSFBODY_ANIM_LAUNCH_R:
            if (BOSSF_FRAME(work) == FLOAT_TO_FX32(80.0))
            {
                worker->flags |= BOSSFBODY_FLAG_LAUNCH_R;
                work->objWork.shakeTimer = 0x10000;
            }

            if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) == 0)
                return;

            if (worker->phase > 2 && (worker->flags & BOSSFBODY_FLAG_LAUNCH_L) == 0)
            {
                StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_LAUNCH_L);
                BossF__PlaySfx(&work->objWork, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_FURIKABURI);
                return;
            }

            if ((stage->flags & BOSSFSTAGE_FLAG_SHIPLIGHTS) != 0)
                StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_IDLE_FAR);
            else
                StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_IDLE_NEAR);
            work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            break;

        case BOSSFBODY_ANIM_LAUNCH_L:
            if (BOSSF_FRAME(work) == FLOAT_TO_FX32(80.0))
            {
                worker->flags |= BOSSFBODY_FLAG_LAUNCH_L;
                work->objWork.shakeTimer = 0x10000;
            }

            if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) == 0)
                return;

            if (worker->phase > 2 && (worker->flags & BOSSFBODY_FLAG_LAUNCH_R) == 0)
            {
                StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_LAUNCH_R);
                BossF__PlaySfx(&work->objWork, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_FURIKABURI);
                return;
            }

            if ((stage->flags & BOSSFSTAGE_FLAG_SHIPLIGHTS) != 0)
                StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_IDLE_FAR);
            else
                StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_IDLE_NEAR);
            work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            break;

        default:
            if (worker->arms[0]->objWork.state == (StageTaskState)BossFArm__State_Attached)
            {
                worker->flags &= ~BOSSFBODY_FLAG_LAUNCH_L;
                work->objWork.shakeTimer = 0x10000;
            }
            if (worker->arms[1]->objWork.state == (StageTaskState)BossFArm__State_Attached)
            {
                worker->flags &= ~BOSSFBODY_FLAG_LAUNCH_R;
                work->objWork.shakeTimer = 0x10000;
            }
            if ((worker->flags & (BOSSFBODY_FLAG_LAUNCH_L | BOSSFBODY_FLAG_LAUNCH_R)) == 0)
                BossF__Action_Idle(work);
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r3, [r4, #0x12c]
	ldr r0, [r4, #0x124]
	add r1, r3, #0x100
	ldrh r2, [r1, #0x74]
	ldr r1, [r4, #0x11c]
	cmp r2, #0x20
	beq _0216CE08
	cmp r2, #0x21
	beq _0216CEA0
	b _0216CF38
_0216CE08:
	ldr r2, [r3, #0xe4]
	ldr r2, [r2, #0]
	cmp r2, #0x50000
	bne _0216CE2C
	ldr r3, [r0, #0x20]
	mov r2, #0x10000
	orr r3, r3, #0x10000
	str r3, [r0, #0x20]
	str r2, [r4, #4]
_0216CE2C:
	ldr r2, [r4, #0x20]
	tst r2, #8
	ldmeqia sp!, {r4, pc}
	ldrh r2, [r0, #0x26]
	cmp r2, #2
	bls _0216CE6C
	ldr r0, [r0, #0x20]
	tst r0, #0x8000
	bne _0216CE6C
	mov r0, r4
	mov r1, #0x21
	bl StageTask__SetAnimation
	mov r0, r4
	mov r1, #0x128
	bl BossF__PlaySfx
	ldmia sp!, {r4, pc}
_0216CE6C:
	ldr r0, [r1, #0x384]
	tst r0, #1
	mov r0, r4
	beq _0216CE88
	mov r1, #0
	bl StageTask__SetAnimation
	b _0216CE90
_0216CE88:
	mov r1, #1
	bl StageTask__SetAnimation
_0216CE90:
	ldr r0, [r4, #0x20]
	orr r0, r0, #4
	str r0, [r4, #0x20]
	ldmia sp!, {r4, pc}
_0216CEA0:
	ldr r2, [r3, #0xe4]
	ldr r2, [r2, #0]
	cmp r2, #0x50000
	bne _0216CEC4
	ldr r3, [r0, #0x20]
	mov r2, #0x10000
	orr r3, r3, #0x8000
	str r3, [r0, #0x20]
	str r2, [r4, #4]
_0216CEC4:
	ldr r2, [r4, #0x20]
	tst r2, #8
	ldmeqia sp!, {r4, pc}
	ldrh r2, [r0, #0x26]
	cmp r2, #2
	bls _0216CF04
	ldr r0, [r0, #0x20]
	tst r0, #0x10000
	bne _0216CF04
	mov r0, r4
	mov r1, #0x20
	bl StageTask__SetAnimation
	mov r0, r4
	mov r1, #0x128
	bl BossF__PlaySfx
	ldmia sp!, {r4, pc}
_0216CF04:
	ldr r0, [r1, #0x384]
	tst r0, #1
	mov r0, r4
	beq _0216CF20
	mov r1, #0
	bl StageTask__SetAnimation
	b _0216CF28
_0216CF20:
	mov r1, #1
	bl StageTask__SetAnimation
_0216CF28:
	ldr r0, [r4, #0x20]
	orr r0, r0, #4
	str r0, [r4, #0x20]
	ldmia sp!, {r4, pc}
_0216CF38:
	ldr r2, [r0, #0]
	ldr r1, =BossFArm__State_Attached
	ldr r2, [r2, #0xf4]
	cmp r2, r1
	bne _0216CF60
	ldr r2, [r0, #0x20]
	mov r1, #0x10000
	bic r2, r2, #0x8000
	str r2, [r0, #0x20]
	str r1, [r4, #4]
_0216CF60:
	ldr r2, [r0, #4]
	ldr r1, =BossFArm__State_Attached
	ldr r2, [r2, #0xf4]
	cmp r2, r1
	bne _0216CF88
	ldr r2, [r0, #0x20]
	mov r1, #0x10000
	bic r2, r2, #0x10000
	str r2, [r0, #0x20]
	str r1, [r4, #4]
_0216CF88:
	ldr r0, [r0, #0x20]
	tst r0, #0x18000
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl BossF__Action_Idle
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// the body's two cannons take aim at the deck
NONMATCH_FUNC void BossF__Action_Bombard(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);
    BossFStage *stage   = (BossFStage *)work->objWork.parentObj;

    work->parent = &gPlayer->objWork;
    SetTaskState(&work->objWork, BossF__State_BombardAim);
    worker->phase = BossFStage__GetPhase();
    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_BOMBARD_START);

    work->objWork.userTimer = 200;
    work->objWork.userTimer += -10 * worker->phase;

    if ((mtMathRand() & 1) != 0)
        worker->flags |= BOSSFBODY_FLAG_BOMBARD_LEFT;
    else
        worker->flags &= ~BOSSFBODY_FLAG_BOMBARD_LEFT;

    // shots still to come after the first
    switch (worker->phase)
    {
        case 0:
            work->objWork.userWork = 0;
            break;

        case 1:
            work->objWork.userWork = (mtMathRand() & 1) + 1;
            break;

        default:
            work->objWork.userWork = (mtMathRand() & 1) + 1;
            work->objWork.userWork += mtMathRand() & 1;
            break;
    }

    worker->flags &= ~BOSSFBODY_FLAG_BOMBARD_BOTH;
    if ((mtMathRand() & 1) != 0)
    {
        worker->flags |= BOSSFBODY_FLAG_BOMBARD_BOTH;
        work->objWork.userWork = 0;
        if (worker->phase != 0)
            work->objWork.userWork = mtMathRand() & 1;
    }

    // in the first phase the cannon on the side of the called ship cannon answers
    if (worker->phase == 0)
    {
        if ((stage->flags & BOSSFSTAGE_FLAG_CANNON_A) != 0)
            worker->flags |= BOSSFBODY_FLAG_BOMBARD_LEFT;
        if ((stage->flags & BOSSFSTAGE_FLAG_CANNON_B) != 0)
            worker->flags &= ~BOSSFBODY_FLAG_BOMBARD_LEFT;
    }

    if (work->parent != NULL)
    {
        worker->strikeTarget   = work->parent->position;
        worker->bombardTargetL = work->parent->position;
        worker->bombardTargetR = work->parent->position;
        if ((worker->flags & BOSSFBODY_FLAG_BOMBARD_BOTH) != 0 && worker->phase == 0)
            worker->strikeTarget = work->objWork.position;
    }

    worker->bombardTargetL.x = worker->cannonMatrix[0].m[3][0];
    worker->bombardTargetR.x = worker->cannonMatrix[1].m[3][0];
    worker->bombardTargetL.y = -worker->cannonMatrix[0].m[3][1];
    worker->bombardTargetR.y = -worker->cannonMatrix[1].m[3][1];
    worker->flags &= ~(BOSSFBODY_FLAG_FIRE_LEFT | BOSSFBODY_FLAG_FIRE_RIGHT | BOSSFBODY_FLAG_FIRING);
    worker->bombardAngle = 0;
    worker->bombardRange = 0x2800;
    worker->bombardRange += worker->phase << 12;
    BossF__PlaySfx(NULL, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_MOTOR);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	ldr r1, =gPlayer
	mov r6, r0
	ldr r4, [r6, #0x124]
	ldr r5, [r6, #0x11c]
	ldr r1, [r1, #0]
	ldr r0, =BossF__State_BombardAim
	str r1, [r6, #0x35c]
	str r0, [r6, #0xf4]
	bl BossFStage__GetPhase
	strh r0, [r4, #0x26]
	mov r0, r6
	mov r1, #0xe
	bl StageTask__SetAnimation
	mov r2, #0xc8
	str r2, [r6, #0x2c]
	ldrh r1, [r4, #0x26]
	sub r0, r2, #0xd2
	mla r0, r1, r0, r2
	str r0, [r6, #0x2c]
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	tst r0, #1
	ldr r0, [r4, #0x20]
	orrne r0, r0, #0x100
	biceq r0, r0, #0x100
	str r0, [r4, #0x20]
	ldrh r0, [r4, #0x26]
	cmp r0, #0
	beq _0216D044
	cmp r0, #1
	beq _0216D050
	b _0216D084
_0216D044:
	mov r0, #0
	str r0, [r6, #0x28]
	b _0216D0DC
_0216D050:
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #1
	str r1, [r2]
	add r0, r0, #1
	str r0, [r6, #0x28]
	b _0216D0DC
_0216D084:
	ldr r3, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r0, [r3, #0]
	ldr r2, =0x3C6EF35F
	mla ip, r0, r1, r2
	mov r0, ip, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #1
	str ip, [r3]
	add r0, r0, #1
	str r0, [r6, #0x28]
	ldr r0, [r3, #0]
	mla r1, r0, r1, r2
	mov r0, r1, lsr #0x10
	str r1, [r3]
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	ldr r1, [r6, #0x28]
	and r0, r0, #1
	add r0, r1, r0
	str r0, [r6, #0x28]
_0216D0DC:
	ldr r0, [r4, #0x20]
	ldr r3, =_mt_math_rand
	bic r0, r0, #0x1000
	str r0, [r4, #0x20]
	ldr r2, [r3, #0]
	ldr r0, =0x00196225
	ldr r1, =0x3C6EF35F
	mla ip, r2, r0, r1
	mov r2, ip, lsr #0x10
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	str ip, [r3]
	tst r2, #1
	beq _0216D154
	ldr ip, [r4, #0x20]
	mov r2, #0
	orr ip, ip, #0x1000
	str ip, [r4, #0x20]
	str r2, [r6, #0x28]
	ldrh r2, [r4, #0x26]
	cmp r2, #0
	beq _0216D154
	ldr r2, [r3, #0]
	mla r1, r2, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r3]
	and r0, r0, #1
	str r0, [r6, #0x28]
_0216D154:
	ldrh r0, [r4, #0x26]
	cmp r0, #0
	bne _0216D188
	ldr r0, [r5, #0x384]
	tst r0, #2
	ldrne r0, [r4, #0x20]
	orrne r0, r0, #0x100
	strne r0, [r4, #0x20]
	ldr r0, [r5, #0x384]
	tst r0, #4
	ldrne r0, [r4, #0x20]
	bicne r0, r0, #0x100
	strne r0, [r4, #0x20]
_0216D188:
	ldr r0, [r6, #0x35c]
	cmp r0, #0
	beq _0216D1EC
	add r0, r0, #0x44
	add r3, r4, #0x144
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r6, #0x35c]
	add r5, r4, #0x168
	add r0, r0, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r5, {r0, r1, r2}
	ldr r0, [r6, #0x35c]
	add r5, r4, #0x174
	add r0, r0, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r5, {r0, r1, r2}
	ldr r0, [r4, #0x20]
	tst r0, #0x1000
	beq _0216D1EC
	ldrh r0, [r4, #0x26]
	cmp r0, #0
	addeq r0, r6, #0x44
	ldmeqia r0, {r0, r1, r2}
	stmeqia r3, {r0, r1, r2}
_0216D1EC:
	ldr r0, [r4, #0x2cc]
	mov r3, #0x2800
	str r0, [r4, #0x168]
	ldr r1, [r4, #0x2fc]
	mov r0, #0
	str r1, [r4, #0x174]
	ldr r1, [r4, #0x2d0]
	rsb r1, r1, #0
	str r1, [r4, #0x16c]
	ldr r2, [r4, #0x300]
	ldr r1, =0x00000122
	rsb r2, r2, #0
	str r2, [r4, #0x178]
	ldr r2, [r4, #0x20]
	bic r5, r2, #0x200
	bic r2, r5, #0x400
	bic r2, r2, #0x800
	str r2, [r4, #0x20]
	str r0, [r4, #0x180]
	str r3, [r4, #0x184]
	ldrh r2, [r4, #0x26]
	add r2, r3, r2, lsl #12
	str r2, [r4, #0x184]
	bl BossF__PlaySfx
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// aims again for the next shot, with the other cannon
NONMATCH_FUNC void BossF__Action_BombardNext(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    SetTaskState(&work->objWork, BossF__State_BombardAim);
    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_BOMBARD_AIM);
    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

    work->objWork.userTimer = 80;
    work->objWork.userTimer = -(worker->phase << 4) + 80;
    worker->flags ^= BOSSFBODY_FLAG_BOMBARD_LEFT;
    work->objWork.userWork--;
    worker->flags &= ~(BOSSFBODY_FLAG_FIRE_LEFT | BOSSFBODY_FLAG_FIRE_RIGHT | BOSSFBODY_FLAG_FIRING);

    if ((worker->flags & BOSSFBODY_FLAG_BOMBARD_BOTH) != 0)
        worker->flags |= BOSSFBODY_FLAG_FIRE_LEFT | BOSSFBODY_FLAG_FIRE_RIGHT;
    else if ((worker->flags & BOSSFBODY_FLAG_BOMBARD_LEFT) != 0)
        worker->flags |= BOSSFBODY_FLAG_FIRE_LEFT;
    else
        worker->flags |= BOSSFBODY_FLAG_FIRE_RIGHT;

    if ((worker->flags & BOSSFBODY_FLAG_BOMBARD_BOTH) == 0)
    {
        if ((worker->flags & BOSSFBODY_FLAG_BOMBARD_LEFT) != 0)
            worker->bombardTargetL = worker->bombardTargetR;
        else
            worker->bombardTargetR = worker->bombardTargetL;
    }
    else
    {
        worker->strikeTarget.x = work->objWork.position.x;
    }

    worker->bombardAngle = 0;
    worker->bombardRange = 0x3800;
    worker->bombardRange += worker->phase << 12;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r2, =BossF__State_BombardAim
	mov r1, #0xf
	str r2, [r5, #0xf4]
	bl StageTask__SetAnimation
	ldr r0, [r5, #0x20]
	mov r1, #0x50
	orr r0, r0, #4
	str r0, [r5, #0x20]
	str r1, [r5, #0x2c]
	ldrh r0, [r4, #0x26]
	mov r0, r0, lsl #4
	rsb r0, r0, #0
	add r0, r0, #0x50
	str r0, [r5, #0x2c]
	ldr r0, [r4, #0x20]
	eor r0, r0, #0x100
	str r0, [r4, #0x20]
	ldr r0, [r5, #0x28]
	sub r0, r0, #1
	str r0, [r5, #0x28]
	ldr r0, [r4, #0x20]
	bic r0, r0, #0x200
	bic r1, r0, #0x400
	bic r0, r1, #0x800
	str r0, [r4, #0x20]
	tst r0, #0x1000
	beq _0216D2F0
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x600
	str r0, [r4, #0x20]
	b _0216D308
_0216D2F0:
	tst r0, #0x100
	ldr r0, [r4, #0x20]
	orrne r0, r0, #0x200
	strne r0, [r4, #0x20]
	orreq r0, r0, #0x400
	streq r0, [r4, #0x20]
_0216D308:
	ldr r0, [r4, #0x20]
	tst r0, #0x1000
	bne _0216D344
	tst r0, #0x100
	beq _0216D330
	add r0, r4, #0x174
	add r3, r4, #0x168
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	b _0216D34C
_0216D330:
	add r0, r4, #0x168
	add r3, r4, #0x174
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	b _0216D34C
_0216D344:
	ldr r0, [r5, #0x44]
	str r0, [r4, #0x144]
_0216D34C:
	mov r0, #0
	mov r1, #0x3800
	str r0, [r4, #0x180]
	str r1, [r4, #0x184]
	ldrh r0, [r4, #0x26]
	add r0, r1, r0, lsl #12
	str r0, [r4, #0x184]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the targets sway after the player while the body turns and bends to face them
NONMATCH_FUNC void BossF__State_BombardAim(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);
    StageTask *target   = work->parent;

    switch (work->objWork.obj_3d->animID)
    {
        case BOSSFBODY_ANIM_BOMBARD_START:
            if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) == 0)
                return;

            StageTask__SetAnimation(&work->objWork, work->objWork.obj_3d->animID + 1);
            work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            if ((worker->flags & BOSSFBODY_FLAG_BOMBARD_BOTH) != 0)
            {
                worker->flags |= BOSSFBODY_FLAG_FIRE_LEFT | BOSSFBODY_FLAG_FIRE_RIGHT;
                return;
            }
            if ((worker->flags & BOSSFBODY_FLAG_BOMBARD_LEFT) != 0)
                worker->flags |= BOSSFBODY_FLAG_FIRE_LEFT;
            else
                worker->flags |= BOSSFBODY_FLAG_FIRE_RIGHT;
            break;

        case BOSSFBODY_ANIM_BOMBARD_AIM:
            if (target != NULL)
            {
                VecFx32 aim;
                fx32 range = worker->bombardRange;

                if ((worker->flags & BOSSFBODY_FLAG_BOMBARD_BOTH) != 0)
                {
                    aim = worker->strikeTarget;
                    if (worker->phase != 0)
                    {
                        worker->bombardAngle = BossHelpers__Math__Func_20392BC(aim.x, target->position.x, worker->bombardAngle, range >> 5, range >> 5, range, 0x6000);
                        aim.x += worker->bombardAngle;
                    }
                    worker->bombardTargetL.y = ObjShiftSet(worker->bombardTargetL.y, BOSSF_DECK_Y, 3, 0, 0x40);
                    worker->bombardTargetR.y = ObjShiftSet(worker->bombardTargetR.y, BOSSF_DECK_Y, 3, 0, 0x40);
                    worker->bombardTargetL.x = aim.x + 0x40000;
                    worker->bombardTargetR.x = aim.x - 0x40000;
                    worker->strikeTarget     = aim;
                }
                else
                {
                    if ((worker->flags & BOSSFBODY_FLAG_FIRE_LEFT) != 0)
                        aim = worker->bombardTargetL;
                    else
                        aim = worker->bombardTargetR;

                    worker->bombardAngle = BossHelpers__Math__Func_20392BC(aim.x, target->position.x, worker->bombardAngle, range >> 5, range >> 3, range, FLOAT_TO_FX32(1.0));
                    aim.x += worker->bombardAngle;
                    aim.y = ObjShiftSet(aim.y, BOSSF_DECK_Y, 3, 0, 0x40);

                    if ((worker->flags & BOSSFBODY_FLAG_FIRE_LEFT) != 0)
                        worker->bombardTargetL = aim;
                    else
                        worker->bombardTargetR = aim;
                }

                if (worker->phase != 0 || (worker->flags & BOSSFBODY_FLAG_BOMBARD_BOTH) == 0)
                {
                    u16 angle = FX_Atan2Idx(aim.x - work->objWork.position.x, aim.z - work->objWork.position.z);
                    work->objWork.dir.y = ObjRoopMove16(work->objWork.dir.y, angle, 0x100);
                }

                u16 pitch = FX_Atan2Idx(target->position.y + worker->cannonMatrix[0].m[3][1], target->position.z - work->objWork.position.z);
                work->objWork.dir.x = ObjRoopMove16(work->objWork.dir.x, pitch, 0x100);

                MtxFx33 mtxTurn;
                MTX_RotY33(&mtxTurn, FX_SinIdx(work->objWork.dir.y), FX_CosIdx(work->objWork.dir.y));
                BOSSF_ROT_X(work, work->objWork.dir.x);
                MTX_Concat33(&work->objWork.obj_3d->ani.work.rotation.nnMtx, &mtxTurn, &work->objWork.obj_3d->ani.work.rotation.nnMtx);
            }

            if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
                BossF__Action_BombardFire(work);
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x3c
	mov r6, r0
	ldr r1, [r6, #0x12c]
	ldr r4, [r6, #0x124]
	add r1, r1, #0x100
	ldrh r2, [r1, #0x74]
	ldr r5, [r6, #0x35c]
	cmp r2, #0xe
	beq _0216D3A8
	cmp r2, #0xf
	beq _0216D408
	add sp, sp, #0x3c
	ldmia sp!, {r3, r4, r5, r6, pc}
_0216D3A8:
	ldr r1, [r6, #0x20]
	tst r1, #8
	addeq sp, sp, #0x3c
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	add r1, r2, #1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	ldr r0, [r6, #0x20]
	orr r0, r0, #4
	str r0, [r6, #0x20]
	ldr r0, [r4, #0x20]
	tst r0, #0x1000
	orrne r0, r0, #0x600
	addne sp, sp, #0x3c
	strne r0, [r4, #0x20]
	ldmneia sp!, {r3, r4, r5, r6, pc}
	tst r0, #0x100
	orrne r0, r0, #0x200
	strne r0, [r4, #0x20]
	orreq r0, r0, #0x400
	add sp, sp, #0x3c
	streq r0, [r4, #0x20]
	ldmia sp!, {r3, r4, r5, r6, pc}
_0216D408:
	cmp r5, #0
	beq _0216D650
	ldr r0, [r4, #0x20]
	ldr ip, [r4, #0x184]
	tst r0, #0x1000
	add r3, sp, #0x30
	beq _0216D4D8
	add r0, r4, #0x144
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldrh r0, [r4, #0x26]
	cmp r0, #0
	beq _0216D46C
	mov r3, ip, asr #5
	stmia sp, {r3, ip}
	mov r0, #0x6000
	str r0, [sp, #8]
	ldr r0, [sp, #0x30]
	ldr r1, [r5, #0x44]
	ldr r2, [r4, #0x180]
	bl BossHelpers__Math__Func_20392BC
	str r0, [r4, #0x180]
	ldr r1, [sp, #0x30]
	add r0, r1, r0
	str r0, [sp, #0x30]
_0216D46C:
	mov r0, #0x40
	str r0, [sp]
	ldr r0, [r4, #0x16c]
	mov r1, #0x740000
	mov r2, #3
	mov r3, #0
	bl ObjShiftSet
	str r0, [r4, #0x16c]
	mov r0, #0x40
	str r0, [sp]
	ldr r0, [r4, #0x178]
	mov r1, #0x740000
	mov r2, #3
	mov r3, #0
	bl ObjShiftSet
	str r0, [r4, #0x178]
	ldr r1, [sp, #0x30]
	add r0, sp, #0x30
	add r1, r1, #0x40000
	str r1, [r4, #0x168]
	ldr r1, [sp, #0x30]
	add r3, r4, #0x144
	sub r1, r1, #0x40000
	str r1, [r4, #0x174]
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	b _0216D568
_0216D4D8:
	tst r0, #0x200
	addne r0, r4, #0x168
	addeq r0, r4, #0x174
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, ip, asr #3
	stmia sp, {r0, ip}
	mov r0, #0x1000
	str r0, [sp, #8]
	ldr r0, [sp, #0x30]
	ldr r1, [r5, #0x44]
	ldr r2, [r4, #0x180]
	mov r3, ip, asr #5
	bl BossHelpers__Math__Func_20392BC
	str r0, [r4, #0x180]
	ldr r1, [sp, #0x30]
	mov r2, #3
	add r0, r1, r0
	str r0, [sp, #0x30]
	mov r0, #0x40
	str r0, [sp]
	ldr r0, [sp, #0x34]
	mov r1, #0x740000
	mov r3, #0
	bl ObjShiftSet
	str r0, [sp, #0x34]
	ldr r0, [r4, #0x20]
	tst r0, #0x200
	add r0, sp, #0x30
	addeq r3, r4, #0x174
	ldmeqia r0, {r0, r1, r2}
	stmeqia r3, {r0, r1, r2}
	beq _0216D568
	add r3, r4, #0x168
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
_0216D568:
	ldrh r0, [r4, #0x26]
	cmp r0, #0
	bne _0216D580
	ldr r0, [r4, #0x20]
	tst r0, #0x1000
	bne _0216D5B0
_0216D580:
	ldr r3, [sp, #0x30]
	ldr r0, [r6, #0x44]
	ldr r2, [sp, #0x38]
	ldr r1, [r6, #0x4c]
	sub r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	mov r1, r0
	ldrh r0, [r6, #0x32]
	mov r2, #0x100
	bl ObjRoopMove16
	strh r0, [r6, #0x32]
_0216D5B0:
	ldr r3, [r5, #0x48]
	ldr r0, [r4, #0x2d0]
	ldr r2, [r5, #0x4c]
	ldr r1, [r6, #0x4c]
	add r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	mov r1, r0
	ldrh r0, [r6, #0x30]
	mov r2, #0x100
	bl ObjRoopMove16
	strh r0, [r6, #0x30]
	ldrh r1, [r6, #0x32]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0xc
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r4, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r4]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
	ldrh r1, [r6, #0x30]
	ldr r0, [r6, #0x12c]
	ldr r3, =FX_SinCosTable_
	mov r1, r1, asr #4
	mov r1, r1, lsl #1
	add r2, r1, #1
	mov r1, r1, lsl #1
	mov r2, r2, lsl #1
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	add r0, r0, #0x24
	bl MTX_RotX33_
	ldr r2, [r6, #0x12c]
	add r1, sp, #0xc
	add r0, r2, #0x24
	add r2, r2, #0x24
	bl MTX_Concat33
_0216D650:
	ldr r0, [r6, #0x20]
	tst r0, #8
	addeq sp, sp, #0x3c
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	mov r0, r6
	bl BossF__Action_BombardFire
	add sp, sp, #0x3c
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// the cannons are charged
NONMATCH_FUNC void BossF__Action_BombardFire(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    SetTaskState(&work->objWork, BossF__State_BombardFire);
    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_BOMBARD_FIRE);
    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

    work->objWork.userTimer = 39;
    work->objWork.userTimer += -7 * worker->phase;
    if ((worker->flags & BOSSFBODY_FLAG_BOMBARD_BOTH) != 0)
        work->objWork.userTimer += 8;

    worker->flags |= BOSSFBODY_FLAG_FIRING;
    BossF__PlaySfx(&work->objWork, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_SHAKE_WARNING);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r2, =BossF__State_BombardFire
	mov r1, #0x10
	str r2, [r5, #0xf4]
	bl StageTask__SetAnimation
	ldr r0, [r5, #0x20]
	mov r2, #0x27
	orr r0, r0, #4
	str r0, [r5, #0x20]
	str r2, [r5, #0x2c]
	ldrh r1, [r4, #0x26]
	sub r0, r2, #0x2e
	mla r0, r1, r0, r2
	str r0, [r5, #0x2c]
	ldr r0, [r4, #0x20]
	tst r0, #0x1000
	ldrne r0, [r5, #0x2c]
	addne r0, r0, #8
	strne r0, [r5, #0x2c]
	ldr r1, [r4, #0x20]
	mov r0, r5
	orr r2, r1, #0x800
	mov r1, #0xb9
	str r2, [r4, #0x20]
	bl BossF__PlaySfx
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the shots fall on the targets, then the body aims again or straightens up
NONMATCH_FUNC void BossF__State_BombardFire(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    switch (work->objWork.obj_3d->animID)
    {
        case BOSSFBODY_ANIM_BOMBARD_FIRE:
            if (work->objWork.userTimer == 1)
            {
                if ((worker->flags & BOSSFBODY_FLAG_BOMBARD_BOTH) != 0)
                {
                    BossFBlast__Create(&work->objWork, worker->bombardTargetL.x, worker->bombardTargetL.y);
                    BossFBlast__Create(&work->objWork, worker->bombardTargetR.x, worker->bombardTargetR.y);
                }
                else
                {
                    fx32 x, y;
                    if ((worker->flags & BOSSFBODY_FLAG_FIRE_LEFT) != 0)
                    {
                        x = worker->bombardTargetL.x;
                        y = worker->bombardTargetL.y;
                    }
                    else
                    {
                        x = worker->bombardTargetR.x;
                        y = worker->bombardTargetR.y;
                    }
                    BossFBlast__Create(&work->objWork, x, y);
                }
                BossF__PlaySfx(&work->objWork, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_F_FIRE);

                worker->flags &= ~(BOSSFBODY_FLAG_FIRE_LEFT | BOSSFBODY_FLAG_FIRE_RIGHT | BOSSFBODY_FLAG_FIRING);
                work->objWork.shakeTimer   = 0x10000;
                work->objWork.hitstopTimer = 0x6000;
            }

            work->objWork.userTimer--;
            if (work->objWork.userTimer > 0)
                return;

            if ((gPlayer->playerFlag & PLAYER_FLAG_DISABLE_INPUT_READ) != 0)
                work->objWork.userWork = 0;

            if (work->objWork.userWork != 0)
                StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_BOMBARD_AGAIN);
            else
                StageTask__SetAnimation(&work->objWork, work->objWork.obj_3d->animID + 1);
            break;

        case BOSSFBODY_ANIM_BOMBARD_END:
        case BOSSFBODY_ANIM_BOMBARD_AGAIN:
            if (work->objWork.userWork != 0)
            {
                if ((worker->flags & BOSSFBODY_FLAG_BOMBARD_BOTH) != 0)
                {
                    work->objWork.dir.y = ObjRoopMove16(work->objWork.dir.y, 0, 0xA0);

                    MtxFx33 mtxTurn;
                    MTX_RotY33(&mtxTurn, FX_SinIdx(work->objWork.dir.y), FX_CosIdx(work->objWork.dir.y));
                    BOSSF_ROT_X(work, work->objWork.dir.x);
                    MTX_Concat33(&work->objWork.obj_3d->ani.work.rotation.nnMtx, &mtxTurn, &work->objWork.obj_3d->ani.work.rotation.nnMtx);
                }

                if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
                    BossF__Action_BombardNext(work);
            }
            else
            {
                if (BOSSF_FRAME(work) >= FLOAT_TO_FX32(14.0))
                    work->objWork.dir.x = ObjRoopMove16(work->objWork.dir.x, 0, 0x180);

                if (BOSSF_FRAME(work) >= FLOAT_TO_FX32(16.0))
                {
                    work->objWork.dir.y = ObjRoopMove16(work->objWork.dir.y, 0, 0xA0);

                    MtxFx33 mtxTurn;
                    MTX_RotY33(&mtxTurn, FX_SinIdx(work->objWork.dir.y), FX_CosIdx(work->objWork.dir.y));
                    BOSSF_ROT_X(work, work->objWork.dir.x);
                    MTX_Concat33(&work->objWork.obj_3d->ani.work.rotation.nnMtx, &mtxTurn, &work->objWork.obj_3d->ani.work.rotation.nnMtx);
                }

                if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) == 0)
                    return;

                if (work->objWork.dir.y == 0 && work->objWork.dir.x == 0)
                    BossF__Action_Idle(work);
            }
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x48
	mov r5, r0
	ldr r2, [r5, #0x12c]
	ldr r4, [r5, #0x124]
	add r1, r2, #0x100
	ldrh r1, [r1, #0x74]
	cmp r1, #0x10
	beq _0216D720
	cmp r1, #0x11
	cmpne r1, #0x12
	beq _0216D818
	add sp, sp, #0x48
	ldmia sp!, {r3, r4, r5, pc}
_0216D720:
	ldr r1, [r5, #0x2c]
	cmp r1, #1
	bne _0216D7A0
	ldr r1, [r4, #0x20]
	tst r1, #0x1000
	beq _0216D758
	ldr r1, [r4, #0x168]
	ldr r2, [r4, #0x16c]
	bl BossFBlast__Create
	ldr r1, [r4, #0x174]
	ldr r2, [r4, #0x178]
	mov r0, r5
	bl BossFBlast__Create
	b _0216D774
_0216D758:
	tst r1, #0x200
	ldrne r1, [r4, #0x168]
	ldrne r2, [r4, #0x16c]
	ldreq r1, [r4, #0x174]
	ldreq r2, [r4, #0x178]
	mov r0, r5
	bl BossFBlast__Create
_0216D774:
	ldr r1, =0x00000123
	mov r0, r5
	bl BossF__PlaySfx
	ldr r1, [r4, #0x20]
	mov r0, #0x10000
	bic r1, r1, #0x600
	bic r1, r1, #0x800
	str r1, [r4, #0x20]
	str r0, [r5, #4]
	mov r0, #0x6000
	str r0, [r5, #8]
_0216D7A0:
	ldr r0, [r5, #0x2c]
	sub r0, r0, #1
	cmp r0, #0
	addgt sp, sp, #0x48
	str r0, [r5, #0x2c]
	ldmgtia sp!, {r3, r4, r5, pc}
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	ldr r0, [r0, #0x5d8]
	tst r0, #0x200000
	movne r0, #0
	strne r0, [r5, #0x28]
	ldr r0, [r5, #0x28]
	cmp r0, #0
	beq _0216D7F0
	mov r0, r5
	mov r1, #0x12
	bl StageTask__SetAnimation
	add sp, sp, #0x48
	ldmia sp!, {r3, r4, r5, pc}
_0216D7F0:
	ldr r1, [r5, #0x12c]
	mov r0, r5
	add r1, r1, #0x100
	ldrh r1, [r1, #0x74]
	add r1, r1, #1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	add sp, sp, #0x48
	ldmia sp!, {r3, r4, r5, pc}
_0216D818:
	ldr r0, [r5, #0x28]
	cmp r0, #0
	beq _0216D8D4
	ldr r0, [r4, #0x20]
	tst r0, #0x1000
	beq _0216D8B4
	ldrh r0, [r5, #0x32]
	mov r1, #0
	mov r2, #0xa0
	bl ObjRoopMove16
	strh r0, [r5, #0x32]
	ldrh r1, [r5, #0x32]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0x24
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov r4, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, r4]
	ldrsh r2, [r3, r2]
	bl MTX_RotY33_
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
	ldr r2, [r5, #0x12c]
	add r1, sp, #0x24
	add r0, r2, #0x24
	add r2, r2, #0x24
	bl MTX_Concat33
_0216D8B4:
	ldr r0, [r5, #0x20]
	tst r0, #8
	addeq sp, sp, #0x48
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl BossF__Action_BombardNext
	add sp, sp, #0x48
	ldmia sp!, {r3, r4, r5, pc}
_0216D8D4:
	ldr r0, [r2, #0xe4]
	ldr r0, [r0, #0]
	cmp r0, #0xe000
	blt _0216D8F8
	ldrh r0, [r5, #0x30]
	mov r1, #0
	mov r2, #0x180
	bl ObjRoopMove16
	strh r0, [r5, #0x30]
_0216D8F8:
	ldr r0, [r5, #0x12c]
	ldr r0, [r0, #0xe4]
	ldr r0, [r0, #0]
	cmp r0, #0x10000
	blt _0216D990
	ldrh r0, [r5, #0x32]
	mov r1, #0
	mov r2, #0xa0
	bl ObjRoopMove16
	strh r0, [r5, #0x32]
	ldrh r1, [r5, #0x32]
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
	ldr r2, [r5, #0x12c]
	add r1, sp, #0
	add r0, r2, #0x24
	add r2, r2, #0x24
	bl MTX_Concat33
_0216D990:
	ldr r0, [r5, #0x20]
	tst r0, #8
	addeq sp, sp, #0x48
	ldmeqia sp!, {r3, r4, r5, pc}
	ldrh r0, [r5, #0x32]
	cmp r0, #0
	ldreqh r0, [r5, #0x30]
	cmpeq r0, #0
	addne sp, sp, #0x48
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl BossF__Action_Idle
	add sp, sp, #0x48
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// orders one of the body cannons to fire
NONMATCH_FUNC void BossF__Action_CannonAttack(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    work->parent = &gPlayer->objWork;
    SetTaskState(&work->objWork, BossF__State_CannonAttack);
    worker->phase = BossFStage__GetPhase();

    if ((mtMathRand() & 1) != 0)
        worker->flags |= BOSSFBODY_FLAG_CANNON_LEFT;
    else
        worker->flags |= BOSSFBODY_FLAG_CANNON_RIGHT;

    work->objWork.userTimer = 0;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r1, =gPlayer
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r1, [r1, #0]
	ldr r0, =BossF__State_CannonAttack
	str r1, [r5, #0x35c]
	str r0, [r5, #0xf4]
	bl BossFStage__GetPhase
	strh r0, [r4, #0x26]
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	tst r0, #1
	ldr r0, [r4, #0x20]
	orrne r0, r0, #0x2000
	orreq r0, r0, #0x4000
	str r0, [r4, #0x20]
	mov r0, #0
	str r0, [r5, #0x2c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// waits for the cannons; from the third phase the other one joins in
NONMATCH_FUNC void BossF__State_CannonAttack(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    if (worker->cannons[0]->objWork.state == (StageTaskState)BossFBodyCannon__State_Attached)
    {
        worker->flags &= ~BOSSFBODY_FLAG_CANNON_LEFT;
        work->objWork.shakeTimer = 0x10000;
    }
    if (worker->cannons[1]->objWork.state == (StageTaskState)BossFBodyCannon__State_Attached)
    {
        worker->flags &= ~BOSSFBODY_FLAG_CANNON_RIGHT;
        work->objWork.shakeTimer = 0x10000;
    }

    if (worker->phase > 1)
    {
        work->objWork.userTimer++;
        if (work->objWork.userTimer == 48)
        {
            if ((worker->flags & BOSSFBODY_FLAG_CANNON_LEFT) != 0)
                worker->flags |= BOSSFBODY_FLAG_CANNON_RIGHT;
            if ((worker->flags & BOSSFBODY_FLAG_CANNON_RIGHT) != 0)
                worker->flags |= BOSSFBODY_FLAG_CANNON_LEFT;
        }
    }

    if ((worker->flags & (BOSSFBODY_FLAG_CANNON_LEFT | BOSSFBODY_FLAG_CANNON_RIGHT)) == 0)
        BossF__Action_Idle(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x124]
	ldr r2, =BossFBodyCannon__State_Attached
	ldr r3, [r1, #8]
	ldr r3, [r3, #0xf4]
	cmp r3, r2
	bne _0216DA84
	ldr r3, [r1, #0x20]
	mov r2, #0x10000
	bic r3, r3, #0x2000
	str r3, [r1, #0x20]
	str r2, [r0, #4]
_0216DA84:
	ldr r3, [r1, #0xc]
	ldr r2, =BossFBodyCannon__State_Attached
	ldr r3, [r3, #0xf4]
	cmp r3, r2
	bne _0216DAAC
	ldr r3, [r1, #0x20]
	mov r2, #0x10000
	bic r3, r3, #0x4000
	str r3, [r1, #0x20]
	str r2, [r0, #4]
_0216DAAC:
	ldrh r2, [r1, #0x26]
	cmp r2, #1
	bls _0216DAEC
	ldr r2, [r0, #0x2c]
	add r2, r2, #1
	str r2, [r0, #0x2c]
	cmp r2, #0x30
	bne _0216DAEC
	ldr r2, [r1, #0x20]
	tst r2, #0x2000
	orrne r2, r2, #0x4000
	strne r2, [r1, #0x20]
	ldr r2, [r1, #0x20]
	tst r2, #0x4000
	orrne r2, r2, #0x2000
	strne r2, [r1, #0x20]
_0216DAEC:
	ldr r1, [r1, #0x20]
	tst r1, #0x6000
	ldmneia sp!, {r3, pc}
	bl BossF__Action_Idle
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// gets the vulcans out
NONMATCH_FUNC void BossF__Action_Vulcan(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    work->parent = &gPlayer->objWork;
    SetTaskState(&work->objWork, BossF__State_Vulcan);
    worker->phase = BossFStage__GetPhase();
    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_VULCAN_START);
    work->objWork.userTimer = 0;
    worker->vulcanAimX      = work->objWork.position.x;
    BossF__PlaySfx(&work->objWork, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_F_CIRCLE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr r1, =gPlayer
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r1, [r1, #0]
	ldr r0, =BossF__State_Vulcan
	str r1, [r5, #0x35c]
	str r0, [r5, #0xf4]
	bl BossFStage__GetPhase
	strh r0, [r4, #0x26]
	mov r0, r5
	mov r1, #0x13
	bl StageTask__SetAnimation
	mov r0, #0
	str r0, [r5, #0x2c]
	ldr r2, [r5, #0x44]
	ldr r1, =0x0000012A
	mov r0, r5
	str r2, [r4, #0x158]
	bl BossF__PlaySfx
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// picks how to shoot, never the same way twice running
NONMATCH_FUNC void BossF__State_Vulcan(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    work->objWork.userTimer++;
    if (work->objWork.userTimer == 20)
    {
        BossFStage__SetCameraDistance(-0x70000);
        BossFStage__SetCameraHeight(-0x20000);
        worker->flags |= BOSSFBODY_FLAG_VULCAN;
    }

    if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) == 0)
        return;

    u16 attack = mtMathRand() & 3;
    if (attack == 3)
        attack = 0;
    if (worker->lastVulcanAttack == attack)
    {
        attack++;
        if (attack == 3)
            attack = 0;
    }
    worker->lastVulcanAttack = attack;

    switch (attack)
    {
        case 1:
            BossF__Action_VulcanSweep(work);
            break;

        case 2:
            BossF__Action_VulcanChase(work);
            break;

        default:
            BossF__Action_VulcanTrack(work);
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x2c]
	ldr r4, [r5, #0x124]
	add r0, r0, #1
	str r0, [r5, #0x2c]
	cmp r0, #0x14
	bne _0216DBA8
	mov r0, #0x70000
	rsb r0, r0, #0
	bl BossFStage__SetCameraDistance
	mov r0, #0x20000
	rsb r0, r0, #0
	bl BossFStage__SetCameraHeight
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x40
	str r0, [r4, #0x20]
_0216DBA8:
	ldr r0, [r5, #0x20]
	tst r0, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r3, r0, #3
	str r1, [r2]
	add r0, r4, #0x100
	cmp r3, #3
	ldrh r0, [r0, #0x8a]
	moveq r3, #0
	cmp r0, r3
	bne _0216DC08
	add r0, r3, #1
	mov r0, r0, lsl #0x10
	mov r3, r0, lsr #0x10
	cmp r3, #3
	moveq r3, #0
_0216DC08:
	cmp r3, #1
	beq _0216DC2C
	cmp r3, #2
	add r1, r4, #0x100
	mov r0, r5
	beq _0216DC40
	strh r3, [r1, #0x8a]
	bl BossF__Action_VulcanTrack
	ldmia sp!, {r3, r4, r5, pc}
_0216DC2C:
	add r1, r4, #0x100
	mov r0, r5
	strh r3, [r1, #0x8a]
	bl BossF__Action_VulcanSweep
	ldmia sp!, {r3, r4, r5, pc}
_0216DC40:
	strh r3, [r1, #0x8a]
	bl BossF__Action_VulcanChase
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// shoots at where the player is, the aim swaying after him
NONMATCH_FUNC void BossF__Action_VulcanTrack(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    SetTaskState(&work->objWork, BossF__State_VulcanTrack);
    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_VULCAN_AIM);
    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

    work->objWork.userTimer = 90;
    work->objWork.userTimer += -5 * worker->phase;
    worker->flags |= BOSSFBODY_FLAG_VULCAN;
    worker->vulcanAimStep = 0;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r2, =BossF__State_VulcanTrack
	mov r1, #0x14
	str r2, [r5, #0xf4]
	bl StageTask__SetAnimation
	ldr r0, [r5, #0x20]
	mov r3, #0x5a
	orr r0, r0, #4
	str r0, [r5, #0x20]
	str r3, [r5, #0x2c]
	ldrh r2, [r4, #0x26]
	sub r0, r3, #0x5f
	mov r1, #0
	mla r0, r2, r0, r3
	str r0, [r5, #0x2c]
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x40
	str r0, [r4, #0x20]
	str r1, [r4, #0x15c]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossF__State_VulcanTrack(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);
    StageTask *target   = work->parent;

    if (target != NULL)
    {
        u16 angle = FX_Atan2Idx(target->position.x - work->objWork.position.x, target->position.z - work->objWork.position.z);
        BossFStage__SetCameraAngle(angle + (ObjRoopDiff16(0, angle) >> 1));
    }

    if (work->objWork.hitstopTimer == 0 && (work->objWork.displayFlag & DISPLAY_FLAG_DISABLE_LOOPING) != 0)
    {
        s32 range = 0x6000 + 0xA00 * worker->phase;
        if (work->objWork.obj_3d->animID == BOSSFBODY_ANIM_VULCAN_FIRE)
            range >>= 1;

        worker->vulcanAimStep =
            BossHelpers__Math__Func_20392BC(worker->vulcanAimX, target->position.x, worker->vulcanAimStep, range >> 4, range >> 3, range, FLOAT_TO_FX32(1.0));
        worker->vulcanAimX += worker->vulcanAimStep;
        work->objWork.dir.y = FX_Atan2Idx(worker->vulcanAimX - work->objWork.position.x, target->position.z - work->objWork.position.z);
        BOSSF_ROT_Y(work, work->objWork.dir.y);

        s16 step = 0x28 + (worker->phase << 3);
        if (work->objWork.obj_3d->animID == BOSSFBODY_ANIM_VULCAN_FIRE)
            step >>= 1;

        u16 pitch = FX_Atan2Idx(target->position.y + worker->vulcanMatrix[0].m[3][1], target->position.z - work->objWork.position.z);
        worker->vulcanPitch = ObjRoopMove16(worker->vulcanPitch, pitch, step);
    }

    switch (work->objWork.obj_3d->animID)
    {
        case BOSSFBODY_ANIM_VULCAN_AIM:
            if (work->objWork.userTimer == 16)
            {
                work->objWork.shakeTimer   = 0x8000;
                work->objWork.hitstopTimer = 0x10000;
            }

            work->objWork.userTimer--;
            if (work->objWork.userTimer >= 0)
                return;

            StageTask__SetAnimation(&work->objWork, work->objWork.obj_3d->animID + 1);
            work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            work->objWork.userTimer = 70;
            work->objWork.userTimer += 35 * worker->phase;
            break;

        case BOSSFBODY_ANIM_VULCAN_FIRE:
            if ((work->objWork.displayFlag & DISPLAY_FLAG_DISABLE_LOOPING) != 0)
            {
                if ((work->objWork.userTimer & 7) == 0)
                    BossF__FireVulcans(work);

                work->objWork.userTimer--;
                if (work->objWork.userTimer >= 0)
                    return;

                work->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
                work->objWork.userTimer = 32;
                work->objWork.userTimer += -5 * worker->phase;
            }
            else
            {
                work->objWork.userTimer--;
                if (work->objWork.userTimer >= 0)
                    return;

                BossF__Action_VulcanEnd(work);
            }
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r7, r0
	ldr r5, [r7, #0x35c]
	ldr r4, [r7, #0x124]
	cmp r5, #0
	beq _0216DD0C
	ldr r3, [r5, #0x44]
	ldr r0, [r7, #0x44]
	ldr r2, [r5, #0x4c]
	ldr r1, [r7, #0x4c]
	sub r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	mov r6, r0
	mov r1, r6
	mov r0, #0
	bl ObjRoopDiff16
	add r0, r6, r0, asr #1
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bl BossFStage__SetCameraAngle
_0216DD0C:
	ldr r0, [r7, #8]
	cmp r0, #0
	bne _0216DE24
	ldr r0, [r7, #0x20]
	tst r0, #4
	beq _0216DE24
	ldr r0, [r7, #0x12c]
	ldrh r2, [r4, #0x26]
	add r0, r0, #0x100
	ldrh r1, [r0, #0x74]
	mov r3, #0x6000
	mov r0, #0xa00
	mla r3, r2, r0, r3
	cmp r1, #0x15
	moveq r3, r3, asr #1
	mov r0, r3, asr #3
	stmia sp, {r0, r3}
	mov r0, #0x1000
	str r0, [sp, #8]
	ldr r0, [r4, #0x158]
	ldr r1, [r5, #0x44]
	ldr r2, [r4, #0x15c]
	mov r3, r3, asr #4
	bl BossHelpers__Math__Func_20392BC
	str r0, [r4, #0x15c]
	ldr r1, [r4, #0x158]
	add r3, r1, r0
	str r3, [r4, #0x158]
	ldr r0, [r7, #0x44]
	ldr r2, [r5, #0x4c]
	ldr r1, [r7, #0x4c]
	sub r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	strh r0, [r7, #0x32]
	ldrh r0, [r7, #0x32]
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
	bl MTX_RotY33_
	ldr r0, [r7, #0x12c]
	ldrh r2, [r4, #0x26]
	add r0, r0, #0x100
	ldrh r1, [r0, #0x74]
	mov r0, #0x28
	add r0, r0, r2, lsl #3
	mov r0, r0, lsl #0x10
	cmp r1, #0x15
	mov r6, r0, asr #0x10
	moveq r0, r6, lsl #0xf
	moveq r6, r0, asr #0x10
	ldr r3, [r5, #0x48]
	ldr r0, [r4, #0x330]
	ldr r2, [r5, #0x4c]
	ldr r1, [r7, #0x4c]
	add r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	mov r1, r0
	ldrh r0, [r4, #0x28]
	mov r2, r6
	bl ObjRoopMove16
	strh r0, [r4, #0x28]
_0216DE24:
	ldr r0, [r7, #0x12c]
	add r0, r0, #0x100
	ldrh r0, [r0, #0x74]
	cmp r0, #0x14
	beq _0216DE48
	cmp r0, #0x15
	beq _0216DEC4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
_0216DE48:
	ldr r0, [r7, #0x2c]
	cmp r0, #0x10
	bne _0216DE64
	mov r0, #0x8000
	str r0, [r7, #4]
	mov r0, #0x10000
	str r0, [r7, #8]
_0216DE64:
	ldr r0, [r7, #0x2c]
	subs r0, r0, #1
	addpl sp, sp, #0xc
	str r0, [r7, #0x2c]
	ldmplia sp!, {r4, r5, r6, r7, pc}
	ldr r1, [r7, #0x12c]
	mov r0, r7
	add r1, r1, #0x100
	ldrh r1, [r1, #0x74]
	add r1, r1, #1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	ldr r0, [r7, #0x20]
	mov r2, #0x46
	orr r0, r0, #4
	str r0, [r7, #0x20]
	str r2, [r7, #0x2c]
	ldrh r1, [r4, #0x26]
	mov r0, #0x23
	add sp, sp, #0xc
	mla r0, r1, r0, r2
	str r0, [r7, #0x2c]
	ldmia sp!, {r4, r5, r6, r7, pc}
_0216DEC4:
	ldr r0, [r7, #0x20]
	tst r0, #4
	ldr r0, [r7, #0x2c]
	beq _0216DF24
	tst r0, #7
	bne _0216DEE4
	mov r0, r7
	bl BossF__FireVulcans
_0216DEE4:
	ldr r0, [r7, #0x2c]
	subs r0, r0, #1
	addpl sp, sp, #0xc
	str r0, [r7, #0x2c]
	ldmplia sp!, {r4, r5, r6, r7, pc}
	ldr r0, [r7, #0x20]
	mov r2, #0x20
	bic r0, r0, #4
	str r0, [r7, #0x20]
	str r2, [r7, #0x2c]
	ldrh r1, [r4, #0x26]
	sub r0, r2, #0x25
	add sp, sp, #0xc
	mla r0, r1, r0, r2
	str r0, [r7, #0x2c]
	ldmia sp!, {r4, r5, r6, r7, pc}
_0216DF24:
	subs r0, r0, #1
	addpl sp, sp, #0xc
	str r0, [r7, #0x2c]
	ldmplia sp!, {r4, r5, r6, r7, pc}
	mov r0, r7
	bl BossF__Action_VulcanEnd
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// rakes the deck from one end to the other
NONMATCH_FUNC void BossF__Action_VulcanSweep(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);
    BossFStage *stage   = (BossFStage *)work->objWork.parentObj;

    SetTaskState(&work->objWork, BossF__State_VulcanSweep);
    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_VULCAN_AIM);
    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    worker->flags |= BOSSFBODY_FLAG_VULCAN;
    work->objWork.userTimer = 0;
    work->objWork.userWork  = 0; // passes still to come

    switch (worker->phase)
    {
        case 0:
            work->objWork.userWork = 0;
            break;

        case 1:
            work->objWork.userWork = mtMathRand() & 1;
            break;

        case 4: //? the phase goes from 0 to 3
            work->objWork.userWork = (mtMathRand() & 1) + 2;
            break;

        default:
            work->objWork.userWork = 1;
            break;
    }

    worker->vulcanAimStep = 0x4000;
    worker->vulcanAimStep += worker->phase << 12;
    worker->vulcanPitchTarget = 0x300;

    if ((mtMathRand() & 1) != 0)
    {
        worker->vulcanAimX = BOSSF_DECK_LEFT;
        if ((stage->flags & BOSSFSTAGE_FLAG_CANNON_A) != 0)
            worker->vulcanAimX = BOSSF_DECK_LEFT_IN;
    }
    else
    {
        worker->vulcanAimX = BOSSF_DECK_RIGHT;
        if ((stage->flags & BOSSFSTAGE_FLAG_CANNON_B) != 0)
            worker->vulcanAimX = BOSSF_DECK_RIGHT_IN;
        worker->vulcanAimStep = -worker->vulcanAimStep;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r4, [r6, #0x124]
	ldr r5, [r6, #0x11c]
	ldr r2, =BossF__State_VulcanSweep
	mov r1, #0x14
	str r2, [r6, #0xf4]
	bl StageTask__SetAnimation
	ldr r0, [r6, #0x20]
	mov r1, #0
	orr r0, r0, #4
	str r0, [r6, #0x20]
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x40
	str r0, [r4, #0x20]
	str r1, [r6, #0x2c]
	str r1, [r6, #0x28]
	ldrh r0, [r4, #0x26]
	cmp r0, #0
	beq _0216DFAC
	cmp r0, #1
	beq _0216DFB4
	cmp r0, #4
	beq _0216DFF0
	b _0216DFE4
_0216DFAC:
	str r1, [r6, #0x28]
	b _0216E020
_0216DFB4:
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	and r0, r0, #1
	str r0, [r6, #0x28]
	b _0216E020
_0216DFE4:
	mov r0, #1
	str r0, [r6, #0x28]
	b _0216E020
_0216DFF0:
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #1
	str r1, [r2]
	add r0, r0, #2
	str r0, [r6, #0x28]
_0216E020:
	mov r2, #0x4000
	str r2, [r4, #0x15c]
	ldrh r1, [r4, #0x26]
	add r0, r4, #0x100
	add r1, r2, r1, lsl #12
	str r1, [r4, #0x15c]
	mov r1, #0x300
	strh r1, [r0, #0x64]
	ldr r2, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r3, [r2, #0]
	ldr r1, =0x3C6EF35F
	mla r1, r3, r0, r1
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r1, [r2]
	tst r0, #1
	beq _0216E088
	mov r0, #0x30000
	str r0, [r4, #0x158]
	ldr r0, [r5, #0x384]
	tst r0, #2
	movne r0, #0xb4000
	strne r0, [r4, #0x158]
	ldmia sp!, {r4, r5, r6, pc}
_0216E088:
	mov r0, #0x2c0000
	str r0, [r4, #0x158]
	ldr r0, [r5, #0x384]
	tst r0, #4
	movne r0, #0x23c000
	strne r0, [r4, #0x158]
	ldr r0, [r4, #0x15c]
	rsb r0, r0, #0
	str r0, [r4, #0x15c]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossF__State_VulcanSweep(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);
    StageTask *target   = work->parent;
    BossFStage *stage   = (BossFStage *)work->objWork.parentObj;
    BOOL done           = FALSE;

    if (target != NULL)
    {
        u16 angle = FX_Atan2Idx(target->position.x - work->objWork.position.x, target->position.z - work->objWork.position.z);
        BossFStage__SetCameraAngle(angle + (ObjRoopDiff16(0, angle) >> 1));
    }

    switch (work->objWork.obj_3d->animID)
    {
        case BOSSFBODY_ANIM_VULCAN_AIM: {
            u16 angle = FX_Atan2Idx(worker->vulcanAimX - work->objWork.position.x, -work->objWork.position.z);
            work->objWork.dir.y = ObjRoopMove16(work->objWork.dir.y, angle, 0xC0);
            worker->vulcanPitch = ObjRoopMove16(worker->vulcanPitch, worker->vulcanPitchTarget, 0xC0);

            if (work->objWork.userTimer == 0)
            {
                if (angle == work->objWork.dir.y && worker->vulcanPitch == worker->vulcanPitchTarget)
                {
                    work->objWork.shakeTimer = 0x8000;
                    work->objWork.userTimer  = 16;
                }
            }
            else
            {
                work->objWork.userTimer--;
                if (work->objWork.userTimer <= 0)
                {
                    StageTask__SetAnimation(&work->objWork, work->objWork.obj_3d->animID + 1);
                    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
                    work->objWork.userTimer = 0;
                }
            }
            break;
        }

        case BOSSFBODY_ANIM_VULCAN_FIRE:
            if ((work->objWork.displayFlag & DISPLAY_FLAG_DISABLE_LOOPING) != 0)
            {
                worker->vulcanAimX += worker->vulcanAimStep;
                work->objWork.dir.y = FX_Atan2Idx(worker->vulcanAimX - work->objWork.position.x, -work->objWork.position.z);
                if ((work->objWork.userTimer & 7) == 0)
                    BossF__FireVulcans(work);
                work->objWork.userTimer++;

                if (worker->vulcanAimStep < 0)
                {
                    if (((stage->flags & BOSSFSTAGE_FLAG_CANNON_A) != 0 ? BOSSF_DECK_LEFT_IN : BOSSF_DECK_LEFT) > worker->vulcanAimX)
                        done = TRUE;
                }
                else
                {
                    if (((stage->flags & BOSSFSTAGE_FLAG_CANNON_B) != 0 ? BOSSF_DECK_RIGHT_IN : BOSSF_DECK_RIGHT) < worker->vulcanAimX)
                        done = TRUE;
                }

                if (done)
                {
                    if (work->objWork.userWork != 0)
                    {
                        work->objWork.userWork--;
                        worker->vulcanAimStep = -worker->vulcanAimStep;
                    }
                    else
                    {
                        work->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
                        work->objWork.userTimer = 32;
                        work->objWork.userTimer += -5 * worker->phase;
                    }
                }
            }
            else
            {
                work->objWork.userTimer--;
                if (work->objWork.userTimer <= 0)
                    BossF__Action_VulcanEnd(work);
            }
            break;
    }

    BOSSF_ROT_Y(work, work->objWork.dir.y);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r7, r0
	ldr r1, [r7, #0x35c]
	ldr r4, [r7, #0x124]
	cmp r1, #0
	ldr r5, [r7, #0x11c]
	mov r6, #0
	beq _0216E11C
	ldr r3, [r1, #0x44]
	ldr r0, [r7, #0x44]
	ldr r2, [r1, #0x4c]
	ldr r1, [r7, #0x4c]
	sub r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	mov r8, r0
	mov r1, r8
	mov r0, r6
	bl ObjRoopDiff16
	add r0, r8, r0, asr #1
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bl BossFStage__SetCameraAngle
_0216E11C:
	ldr r0, [r7, #0x12c]
	add r0, r0, #0x100
	ldrh r0, [r0, #0x74]
	cmp r0, #0x14
	beq _0216E13C
	cmp r0, #0x15
	beq _0216E20C
	b _0216E314
_0216E13C:
	ldr r0, [r7, #0x4c]
	ldr r3, [r4, #0x158]
	ldr r2, [r7, #0x44]
	rsb r1, r0, #0
	sub r0, r3, r2
	bl FX_Atan2Idx
	mov r5, r0
	ldrh r0, [r7, #0x32]
	mov r1, r5
	mov r2, #0xc0
	bl ObjRoopMove16
	strh r0, [r7, #0x32]
	add r1, r4, #0x100
	ldrh r0, [r4, #0x28]
	ldrh r1, [r1, #0x64]
	mov r2, #0xc0
	bl ObjRoopMove16
	strh r0, [r4, #0x28]
	ldr r0, [r7, #0x2c]
	cmp r0, #0
	bne _0216E1C4
	ldrh r0, [r7, #0x32]
	cmp r5, r0
	bne _0216E314
	add r0, r4, #0x100
	ldrh r1, [r4, #0x28]
	ldrh r0, [r0, #0x64]
	cmp r1, r0
	bne _0216E314
	mov r0, #0x8000
	str r0, [r7, #4]
	mov r0, #0x10
	str r0, [r7, #0x2c]
	b _0216E314
_0216E1C4:
	sub r0, r0, #1
	str r0, [r7, #0x2c]
	cmp r0, #0
	bgt _0216E314
	ldr r1, [r7, #0x12c]
	mov r0, r7
	add r1, r1, #0x100
	ldrh r1, [r1, #0x74]
	add r1, r1, #1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	ldr r1, [r7, #0x20]
	mov r0, #0
	orr r1, r1, #4
	str r1, [r7, #0x20]
	str r0, [r7, #0x2c]
	b _0216E314
_0216E20C:
	ldr r0, [r7, #0x20]
	tst r0, #4
	beq _0216E2F8
	ldr r1, [r4, #0x158]
	ldr r0, [r4, #0x15c]
	add r2, r1, r0
	str r2, [r4, #0x158]
	ldr r1, [r7, #0x4c]
	ldr r0, [r7, #0x44]
	rsb r1, r1, #0
	sub r0, r2, r0
	bl FX_Atan2Idx
	strh r0, [r7, #0x32]
	ldr r0, [r7, #0x2c]
	tst r0, #7
	bne _0216E254
	mov r0, r7
	bl BossF__FireVulcans
_0216E254:
	ldr r0, [r7, #0x2c]
	add r0, r0, #1
	str r0, [r7, #0x2c]
	ldr r0, [r4, #0x15c]
	cmp r0, #0
	ldr r0, [r5, #0x384]
	bge _0216E28C
	tst r0, #2
	mov r1, #0x30000
	ldr r0, [r4, #0x158]
	movne r1, #0xb4000
	cmp r1, r0
	movgt r6, #1
	b _0216E2A4
_0216E28C:
	tst r0, #4
	mov r1, #0x2c0000
	ldr r0, [r4, #0x158]
	movne r1, #0x23c000
	cmp r1, r0
	movlt r6, #1
_0216E2A4:
	cmp r6, #0
	beq _0216E314
	ldr r0, [r7, #0x28]
	cmp r0, #0
	beq _0216E2D0
	sub r0, r0, #1
	str r0, [r7, #0x28]
	ldr r0, [r4, #0x15c]
	rsb r0, r0, #0
	str r0, [r4, #0x15c]
	b _0216E314
_0216E2D0:
	ldr r0, [r7, #0x20]
	mov r2, #0x20
	bic r0, r0, #4
	str r0, [r7, #0x20]
	str r2, [r7, #0x2c]
	ldrh r1, [r4, #0x26]
	sub r0, r2, #0x25
	mla r0, r1, r0, r2
	str r0, [r7, #0x2c]
	b _0216E314
_0216E2F8:
	ldr r0, [r7, #0x2c]
	sub r0, r0, #1
	str r0, [r7, #0x2c]
	cmp r0, #0
	bgt _0216E314
	mov r0, r7
	bl BossF__Action_VulcanEnd
_0216E314:
	ldrh r0, [r7, #0x32]
	ldr r3, [r7, #0x12c]
	ldr r2, =FX_SinCosTable_
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotY33_
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// runs the fire after the player in bursts, the guns lowering as it goes
NONMATCH_FUNC void BossF__Action_VulcanChase(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    SetTaskState(&work->objWork, BossF__State_VulcanChase);
    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_VULCAN_AIM);
    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

    work->objWork.userTimer = 90;
    work->objWork.userTimer += 10 * worker->phase;
    work->objWork.userWork = 2; // bursts still to come
    if (worker->phase > 1)
    {
        work->objWork.userWork += mtMathRand() & 1;
        work->objWork.userWork += mtMathRand() & 1;
    }

    worker->vulcanPitchTarget = 0xF200;
    worker->vulcanPitchTarget += 0x280 * worker->phase;
    worker->flags |= BOSSFBODY_FLAG_VULCAN;
    worker->vulcanAimStep  = 0;
    worker->vulcanAimRange = 0x6000;
    worker->vulcanAimRange += (worker->phase * 3) << 10;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r2, =BossF__State_VulcanChase
	mov r1, #0x14
	str r2, [r5, #0xf4]
	bl StageTask__SetAnimation
	ldr r0, [r5, #0x20]
	mov r2, #0x5a
	orr r0, r0, #4
	str r0, [r5, #0x20]
	str r2, [r5, #0x2c]
	ldrh r1, [r4, #0x26]
	mov r0, #0xa
	mla r0, r1, r0, r2
	str r0, [r5, #0x2c]
	mov r0, #2
	str r0, [r5, #0x28]
	ldrh r0, [r4, #0x26]
	cmp r0, #1
	bls _0216E3FC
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
_0216E3FC:
	mov r3, #0xf200
	add r1, r4, #0x100
	strh r3, [r1, #0x64]
	ldrh r2, [r4, #0x26]
	mov r0, #0x280
	mla r0, r2, r0, r3
	strh r0, [r1, #0x64]
	ldr r0, [r4, #0x20]
	mov r1, #0x6000
	orr r0, r0, #0x40
	str r0, [r4, #0x20]
	mov r0, #0
	str r0, [r4, #0x15c]
	str r1, [r4, #0x160]
	ldrh r0, [r4, #0x26]
	add r0, r0, r0, lsl #1
	add r0, r1, r0, lsl #10
	str r0, [r4, #0x160]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossF__State_VulcanChase(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);
    StageTask *target   = work->parent;

    if (target != NULL)
    {
        u16 angle = FX_Atan2Idx(target->position.x - work->objWork.position.x, target->position.z - work->objWork.position.z);
        BossFStage__SetCameraAngle(angle + (ObjRoopDiff16(0, angle) >> 1));
    }

    switch (work->objWork.obj_3d->animID)
    {
        case BOSSFBODY_ANIM_VULCAN_AIM:
            worker->vulcanPitch = ObjRoopMove16(worker->vulcanPitch, worker->vulcanPitchTarget, 0x120);

            if (work->objWork.hitstopTimer == 0)
            {
                fx32 range = worker->vulcanAimRange;
                if (range < 0xA800)
                {
                    worker->vulcanAimStep = BossHelpers__Math__Func_20392BC(worker->vulcanAimX, target->position.x, worker->vulcanAimStep, range >> 4, range >> 3, range,
                                                                            FLOAT_TO_FX32(1.0));
                }
                else
                {
                    worker->vulcanAimStep = BossHelpers__Math__Func_20392BC(worker->vulcanAimX, target->position.x, worker->vulcanAimStep, range >> 1, range >> 1, range,
                                                                            FLOAT_TO_FX32(1.0));
                }
                worker->vulcanAimX += worker->vulcanAimStep;
                work->objWork.dir.y = FX_Atan2Idx(worker->vulcanAimX - work->objWork.position.x, target->position.z - work->objWork.position.z);
                BOSSF_ROT_Y(work, work->objWork.dir.y);
            }

            if (worker->vulcanAimRange < 0xA800)
            {
                if (work->objWork.userTimer == 16)
                {
                    work->objWork.shakeTimer   = 0x10000;
                    work->objWork.hitstopTimer = 0x10000;
                }
            }
            else
            {
                if (work->objWork.userTimer == 6)
                {
                    work->objWork.shakeTimer   = 0x6000;
                    work->objWork.hitstopTimer = 0x6000;
                }
            }

            work->objWork.userTimer--;
            if (work->objWork.userTimer >= 0)
                return;

            StageTask__SetAnimation(&work->objWork, work->objWork.obj_3d->animID + 1);
            work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            work->objWork.userTimer = 0;
            break;

        case BOSSFBODY_ANIM_VULCAN_FIRE:
            if ((work->objWork.displayFlag & DISPLAY_FLAG_DISABLE_LOOPING) != 0)
            {
                worker->vulcanPitch = ObjRoopMove16(worker->vulcanPitch, 0x800, 0x80);
                if ((work->objWork.userTimer & 7) == 0)
                    BossF__FireVulcans(work);
                work->objWork.userTimer++;

                if (worker->vulcanPitch != 0x800)
                    return;

                if (work->objWork.userWork == 0)
                {
                    work->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
                    work->objWork.userTimer = 32;
                    work->objWork.userTimer += -5 * worker->phase;
                }
                else
                {
                    work->objWork.userWork--;
                    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_VULCAN_AIM);
                    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
                    work->objWork.userTimer = 30;
                    work->objWork.userTimer = -(worker->phase << 2) + 30;
                    worker->vulcanAimRange  = 0xA800;
                    worker->vulcanAimRange += 0x1800 * worker->phase;
                }
            }
            else
            {
                work->objWork.userTimer--;
                if (work->objWork.userTimer >= 0)
                    return;

                BossF__Action_VulcanEnd(work);
            }
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r6, r0
	ldr r5, [r6, #0x35c]
	ldr r4, [r6, #0x124]
	cmp r5, #0
	beq _0216E4B0
	ldr r3, [r5, #0x44]
	ldr r0, [r6, #0x44]
	ldr r2, [r5, #0x4c]
	ldr r1, [r6, #0x4c]
	sub r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	mov r7, r0
	mov r1, r7
	mov r0, #0
	bl ObjRoopDiff16
	add r0, r7, r0, asr #1
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bl BossFStage__SetCameraAngle
_0216E4B0:
	ldr r0, [r6, #0x12c]
	add r0, r0, #0x100
	ldrh r0, [r0, #0x74]
	cmp r0, #0x14
	beq _0216E4D4
	cmp r0, #0x15
	beq _0216E634
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
_0216E4D4:
	add r1, r4, #0x100
	ldrh r0, [r4, #0x28]
	ldrh r1, [r1, #0x64]
	mov r2, #0x120
	bl ObjRoopMove16
	strh r0, [r4, #0x28]
	ldr r0, [r6, #8]
	cmp r0, #0
	bne _0216E5AC
	ldr ip, [r4, #0x160]
	cmp ip, #0xa800
	bge _0216E52C
	mov r0, ip, asr #3
	stmia sp, {r0, ip}
	mov r0, #0x1000
	str r0, [sp, #8]
	ldr r0, [r4, #0x158]
	ldr r1, [r5, #0x44]
	ldr r2, [r4, #0x15c]
	mov r3, ip, asr #4
	bl BossHelpers__Math__Func_20392BC
	b _0216E54C
_0216E52C:
	mov r3, ip, asr #1
	stmia sp, {r3, ip}
	mov r0, #0x1000
	str r0, [sp, #8]
	ldr r0, [r4, #0x158]
	ldr r1, [r5, #0x44]
	ldr r2, [r4, #0x15c]
	bl BossHelpers__Math__Func_20392BC
_0216E54C:
	str r0, [r4, #0x15c]
	ldr r1, [r4, #0x158]
	ldr r0, [r4, #0x15c]
	add r3, r1, r0
	str r3, [r4, #0x158]
	ldr r0, [r6, #0x44]
	ldr r2, [r5, #0x4c]
	ldr r1, [r6, #0x4c]
	sub r0, r3, r0
	sub r1, r2, r1
	bl FX_Atan2Idx
	strh r0, [r6, #0x32]
	ldrh r0, [r6, #0x32]
	ldr r2, =FX_SinCosTable_
	ldr r3, [r6, #0x12c]
	mov r0, r0, asr #4
	mov r1, r0, lsl #1
	add r0, r1, #1
	mov r1, r1, lsl #1
	mov r0, r0, lsl #1
	ldrsh r1, [r2, r1]
	ldrsh r2, [r2, r0]
	add r0, r3, #0x24
	bl MTX_RotY33_
_0216E5AC:
	ldr r0, [r4, #0x160]
	cmp r0, #0xa800
	ldr r0, [r6, #0x2c]
	bge _0216E5D4
	cmp r0, #0x10
	bne _0216E5E4
	mov r0, #0x10000
	str r0, [r6, #4]
	str r0, [r6, #8]
	b _0216E5E4
_0216E5D4:
	cmp r0, #6
	moveq r0, #0x6000
	streq r0, [r6, #4]
	streq r0, [r6, #8]
_0216E5E4:
	ldr r0, [r6, #0x2c]
	subs r0, r0, #1
	addpl sp, sp, #0xc
	str r0, [r6, #0x2c]
	ldmplia sp!, {r4, r5, r6, r7, pc}
	ldr r1, [r6, #0x12c]
	mov r0, r6
	add r1, r1, #0x100
	ldrh r1, [r1, #0x74]
	add r1, r1, #1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	ldr r1, [r6, #0x20]
	mov r0, #0
	orr r1, r1, #4
	str r1, [r6, #0x20]
	add sp, sp, #0xc
	str r0, [r6, #0x2c]
	ldmia sp!, {r4, r5, r6, r7, pc}
_0216E634:
	ldr r0, [r6, #0x20]
	tst r0, #4
	beq _0216E718
	ldrh r0, [r4, #0x28]
	mov r1, #0x800
	mov r2, #0x80
	bl ObjRoopMove16
	strh r0, [r4, #0x28]
	ldr r0, [r6, #0x2c]
	tst r0, #7
	bne _0216E668
	mov r0, r6
	bl BossF__FireVulcans
_0216E668:
	ldr r0, [r6, #0x2c]
	add r0, r0, #1
	str r0, [r6, #0x2c]
	ldrh r0, [r4, #0x28]
	cmp r0, #0x800
	addne sp, sp, #0xc
	ldmneia sp!, {r4, r5, r6, r7, pc}
	ldr r0, [r6, #0x28]
	cmp r0, #0
	bne _0216E6BC
	ldr r0, [r6, #0x20]
	mov r2, #0x20
	bic r0, r0, #4
	str r0, [r6, #0x20]
	str r2, [r6, #0x2c]
	ldrh r1, [r4, #0x26]
	sub r0, r2, #0x25
	add sp, sp, #0xc
	mla r0, r1, r0, r2
	str r0, [r6, #0x2c]
	ldmia sp!, {r4, r5, r6, r7, pc}
_0216E6BC:
	sub r1, r0, #1
	str r1, [r6, #0x28]
	mov r0, r6
	mov r1, #0x14
	bl StageTask__SetAnimation
	ldr r0, [r6, #0x20]
	mov r1, #0x1e
	orr r0, r0, #4
	str r0, [r6, #0x20]
	str r1, [r6, #0x2c]
	ldrh r0, [r4, #0x26]
	mov r2, #0xa800
	add sp, sp, #0xc
	mov r0, r0, lsl #2
	rsb r0, r0, #0
	add r0, r0, #0x1e
	str r0, [r6, #0x2c]
	str r2, [r4, #0x160]
	ldrh r1, [r4, #0x26]
	mov r0, #0x1800
	mla r0, r1, r0, r2
	str r0, [r4, #0x160]
	ldmia sp!, {r4, r5, r6, r7, pc}
_0216E718:
	ldr r0, [r6, #0x2c]
	subs r0, r0, #1
	addpl sp, sp, #0xc
	str r0, [r6, #0x2c]
	ldmplia sp!, {r4, r5, r6, r7, pc}
	mov r0, r6
	bl BossF__Action_VulcanEnd
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// puts the vulcans away
NONMATCH_FUNC void BossF__Action_VulcanEnd(GameObjectTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(&work->objWork, BossF__State_VulcanEnd);
    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_VULCAN_END);
#else
    // clang-format off
	ldr r2, =BossF__State_VulcanEnd
	ldr ip, =StageTask__SetAnimation
	mov r1, #0x16
	str r2, [r0, #0xf4]
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void BossF__State_VulcanEnd(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    worker->vulcanPitch = ObjRoopMove16(worker->vulcanPitch, 0, 0x80);
    work->objWork.dir.y = ObjRoopMove16(work->objWork.dir.y, 0, 0x100);
    BOSSF_ROT_Y(work, work->objWork.dir.y);

    if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) == 0)
        return;

    if (worker->vulcanPitch == 0 && work->objWork.dir.y == 0)
    {
        worker->flags &= ~BOSSFBODY_FLAG_VULCAN;
        BossFStage__SetCameraDistance(0);
        BossFStage__SetCameraHeight(0);
        BossFStage__SetCameraAngle(0);
        BossF__Action_Idle(work);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	mov r1, #0
	ldrh r0, [r4, #0x28]
	mov r2, #0x80
	bl ObjRoopMove16
	strh r0, [r4, #0x28]
	ldrh r0, [r5, #0x32]
	mov r1, #0
	mov r2, #0x100
	bl ObjRoopMove16
	strh r0, [r5, #0x32]
	ldrh r0, [r5, #0x32]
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
	bl MTX_RotY33_
	ldr r0, [r5, #0x20]
	tst r0, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	ldrh r0, [r4, #0x28]
	cmp r0, #0
	ldreqh r0, [r5, #0x32]
	cmpeq r0, #0
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r1, [r4, #0x20]
	mov r0, #0
	bic r1, r1, #0x40
	str r1, [r4, #0x20]
	bl BossFStage__SetCameraDistance
	mov r0, #0
	bl BossFStage__SetCameraHeight
	mov r0, #0
	bl BossFStage__SetCameraAngle
	mov r0, r5
	bl BossF__Action_Idle
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// a burst where each vulcan's bullets land, with a flash at each muzzle
NONMATCH_FUNC void BossF__FireVulcans(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    VecFx32 position = { 0, 0, 0 };
    position.x       = worker->vulcanAimX;
    position.y       = -worker->vulcanMatrix[0].m[3][1];
    position.y += MultiplyFX(FX_Div((s16)worker->vulcanPitch, 0x900), 0x38000); // the lower they point, the nearer
    BossFVulcanBlast__Create(work, &position);

    VecFx32 forward = BossF__sVulcanForward;

    position.x = worker->vulcanMatrix[0].m[3][0];
    position.y = -worker->vulcanMatrix[0].m[3][1];
    position.z = worker->vulcanMatrix[0].m[3][2];

    MtxFx33 mtx;
    MI_Copy36B(&worker->vulcanMatrix[0], &mtx);
    MTX_MultVec33(&forward, &mtx, &forward);
    forward.y = -forward.y;
    VEC_Add(&position, &forward, &position);

    BossFX3D *flash = BossFX__CreateHitB(BOSSFX3D_FLAG_SETUP_RESOURCE, position.x, -position.y, position.z);
    if (flash != NULL)
    {
        flash->objWork.scale.x              = 0xC00;
        flash->objWork.scale.y              = 0xC00;
        flash->objWork.scale.z              = 0xC00;
        flash->aniModel.ani.speedMultiplier = 0x6000;
    }

    fx32 y     = -worker->vulcanMatrix[1].m[3][1];
    position.x = worker->vulcanMatrix[1].m[3][0];
    position.y = y;
    position.z = worker->vulcanMatrix[1].m[3][2];
    VEC_Add(&position, &forward, &position);

    flash = BossFX__CreateHitB(BOSSFX3D_FLAG_SETUP_RESOURCE, position.x, -position.y, position.z);
    if (flash != NULL)
    {
        flash->objWork.scale.x              = 0xC00;
        flash->objWork.scale.y              = 0xC00;
        flash->objWork.scale.z              = 0xC00;
        flash->aniModel.ani.speedMultiplier = 0x6000;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x3c
	mov r5, r0
	ldr r4, [r5, #0x124]
	add r1, sp, #0x30
	mov r0, #0
	str r0, [r1]
	str r0, [r1, #4]
	str r0, [r1, #8]
	ldr r0, [r4, #0x158]
	mov r1, #0x900
	str r0, [sp, #0x30]
	ldr r0, [r4, #0x330]
	rsb r0, r0, #0
	str r0, [sp, #0x34]
	ldrsh r0, [r4, #0x28]
	bl FX_Div
	mov r1, #0x38000
	umull ip, r3, r0, r1
	mov r2, #0
	mla r3, r0, r2, r3
	mov r0, r0, asr #0x1f
	mla r3, r0, r1, r3
	adds ip, ip, #0x800
	adc r0, r3, #0
	mov r1, ip, lsr #0xc
	orr r1, r1, r0, lsl #20
	ldr r2, [sp, #0x34]
	mov r0, r5
	add r2, r2, r1
	add r1, sp, #0x30
	str r2, [sp, #0x34]
	bl BossFVulcanBlast__Create
	ldr r0, =BossF__sVulcanForward
	add r3, sp, #0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r1, [r4, #0x330]
	ldr r2, [r4, #0x334]
	ldr r0, [r4, #0x32c]
	rsb r1, r1, #0
	str r0, [sp, #0x30]
	str r1, [sp, #0x34]
	add r0, r4, #0x308
	add r1, sp, #0xc
	str r2, [sp, #0x38]
	bl MI_Copy36B
	add r0, sp, #0
	add r1, sp, #0xc
	mov r2, r0
	bl MTX_MultVec33
	ldr r1, [sp, #4]
	add r0, sp, #0x30
	rsb r1, r1, #0
	str r1, [sp, #4]
	add r1, sp, #0
	mov r2, r0
	bl VEC_Add
	ldr r2, [sp, #0x34]
	ldr r1, [sp, #0x30]
	ldr r3, [sp, #0x38]
	mov r0, #1
	rsb r2, r2, #0
	bl BossFX__CreateHitB
	cmp r0, #0
	beq _0216E934
	mov r1, #0xc00
	str r1, [r0, #0x38]
	str r1, [r0, #0x3c]
	str r1, [r0, #0x40]
	mov r1, #0x6000
	str r1, [r0, #0x280]
_0216E934:
	ldr r1, [r4, #0x360]
	ldr r5, [r4, #0x364]
	ldr r3, [r4, #0x35c]
	rsb r4, r1, #0
	add r0, sp, #0x30
	add r1, sp, #0
	mov r2, r0
	str r4, [sp, #0x34]
	str r3, [sp, #0x30]
	str r5, [sp, #0x38]
	bl VEC_Add
	ldr r0, [sp, #0x34]
	ldr r1, [sp, #0x30]
	rsb r2, r0, #0
	ldr r3, [sp, #0x38]
	mov r0, #1
	bl BossFX__CreateHitB
	cmp r0, #0
	addeq sp, sp, #0x3c
	ldmeqia sp!, {r4, r5, pc}
	mov r1, #0xc00
	str r1, [r0, #0x38]
	str r1, [r0, #0x3c]
	str r1, [r0, #0x40]
	mov r1, #0x6000
	str r1, [r0, #0x280]
	add sp, sp, #0x3c
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// the burst of a bullet: a small explosion that hurts
NONMATCH_FUNC StageTask *BossFVulcanBlast__Create(GameObjectTask *body, VecFx32 *position)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskEx_(TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(2));
    StageTask__SetType(work, 6);
    SetTaskPauseLevel(work->taskRef, 0);

    ObjObjectAction3dBACLoad(work, NULL, "bsef_bomb.bac", 0xFFFF, 0xFFFF, NULL, gGameArchiveStage);
    StageTask__SetAnimation(work, 0);
    work->obj_2dIn3d->ani.animatorSprite.animAdvance = FLOAT_TO_FX32(2.0);
    work->flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    work->displayFlag |= DISPLAY_FLAG_SCREEN_RELATIVE | DISPLAY_FLAG_DISABLE_ROTATION;
    work->moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    StageTask__SetParent(work, &body->objWork, 0);
    work->position = *position;

    StageTask__InitCollider(work, NULL, 0, 0);
    OBS_RECT_WORK *collider = StageTask__GetCollider(work, 0);
    ObjRect__SetAttackStat(collider, 2, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetDefenceStat(collider, 0xFFFF, 0);
    ObjRect__SetBox2D(&collider->rect, -12, -12, 12, 12);
    collider->parent     = work;
    collider->groupFlags = 0x102;

    StageTask__InitCollider(work, NULL, 1, 0);
    collider = StageTask__GetCollider(work, 1);
    ObjRect__SetAttackStat(collider, 1, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetDefenceStat(collider, 0xFFFF, 0);
    ObjRect__SetBox2D(&collider->rect, -27, -18, 27, 18);
    collider->parent     = work;
    collider->groupFlags = 0x201;

    StageTask__InitSeqPlayer(work);
    BossFVulcanBlast__Action_Init(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r7, r0
	mov r5, r1
	mov r0, #0x1500
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r1, #6
	bl StageTask__SetType
	ldr r0, [r4, #0x120]
	mov r1, #0
	bl SetTaskPauseLevel
	ldr r3, =0x0000FFFF
	mov r1, #0
	str r3, [sp]
	str r1, [sp, #4]
	ldr r2, =gGameArchiveStage
	mov r0, r4
	ldr r6, [r2, #0]
	ldr r2, =aBsefBombBac_1
	str r6, [sp, #8]
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, #0
	bl StageTask__SetAnimation
	mov r1, r7
	mov r3, #0x2000
	ldr r2, [r4, #0x134]
	mov r0, r4
	str r3, [r2, #0xc8]
	ldr r3, [r4, #0x18]
	mov r2, #0
	orr r3, r3, #0x10
	str r3, [r4, #0x18]
	ldr r3, [r4, #0x20]
	orr r3, r3, #0x180
	str r3, [r4, #0x20]
	ldr r3, [r4, #0x1c]
	orr r3, r3, #0x100
	str r3, [r4, #0x1c]
	bl StageTask__SetParent
	add r3, r4, #0x44
	ldmia r5, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, r4
	mov r1, #0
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
	mov r3, #0xc
	str r3, [sp]
	mov r0, r6
	sub r1, r3, #0x18
	mov r2, r1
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
	mov r2, #0x12
	str r2, [sp]
	mov r0, r5
	sub r1, r2, #0x2d
	sub r2, r2, #0x24
	mov r3, #0x1b
	bl ObjRect__SetBox2D
	str r4, [r5, #0x1c]
	ldr r1, =0x00000201
	mov r0, r4
	strh r1, [r5, #0x34]
	bl StageTask__InitSeqPlayer
	mov r0, r4
	bl BossFVulcanBlast__Action_Init
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void BossFVulcanBlast__Action_Init(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, BossFVulcanBlast__State_Burst);
    work->userTimer  = 0;
    work->velocity.z = -FLOAT_TO_FX32(1.0);
    work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    work->displayFlag |= DISPLAY_FLAG_DISABLE_UPDATE;
    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    ShakeScreen(SCREENSHAKE_TINY_SHORT);
#else
    // clang-format off
	ldr r2, =BossFVulcanBlast__State_Burst
	mov r1, #0
	str r2, [r0, #0xf4]
	str r1, [r0, #0x2c]
	sub r1, r1, #0x1000
	str r1, [r0, #0xa0]
	ldr r1, [r0, #0x18]
	ldr ip, =ShakeScreen
	orr r1, r1, #2
	str r1, [r0, #0x18]
	ldr r1, [r0, #0x20]
	orr r1, r1, #0x1000
	orr r1, r1, #0x20
	str r1, [r0, #0x20]
	mov r0, #1
	bx ip
// clang-format on
#endif
}

// waits four frames, hurts for three, and goes away with its animation
NONMATCH_FUNC void BossFVulcanBlast__State_Burst(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer++;
    if (work->userTimer <= 4)
        return;

    work->flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    if ((work->displayFlag & DISPLAY_FLAG_DISABLE_UPDATE) != 0)
        BossF__PlaySfx(work, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_F_GUN);
    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_UPDATE;

    if (work->userTimer > 7)
        work->flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    if ((work->displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;

    BossFShipLight__HandleVisibility(work, TRUE);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x2c]
	add r1, r1, #1
	str r1, [r4, #0x2c]
	cmp r1, #4
	ldmleia sp!, {r4, pc}
	ldr r1, [r4, #0x18]
	bic r1, r1, #2
	str r1, [r4, #0x18]
	ldr r1, [r4, #0x20]
	tst r1, #0x1000
	beq _0216EBDC
	ldr r1, =0x0000012B
	bl BossF__PlaySfx
_0216EBDC:
	ldr r0, [r4, #0x20]
	mov r1, #1
	bic r0, r0, #0x1000
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x2c]
	cmp r0, #7
	ldrgt r0, [r4, #0x18]
	orrgt r0, r0, #2
	strgt r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	tst r0, #8
	ldrne r0, [r4, #0x18]
	orrne r0, r0, #4
	strne r0, [r4, #0x18]
	mov r0, r4
	bl BossFShipLight__HandleVisibility
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// fires missiles if a slot is free
NONMATCH_FUNC void BossF__Action_Missiles(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);
    BOOL free           = FALSE;

    for (u16 i = 0; i < BOSSF_SHOT_SLOTS; i++)
    {
        if (worker->shots[i] == NULL)
            free = TRUE;
    }

    if (!free)
        return;

    SetTaskState(&work->objWork, BossF__State_Missiles);
    work->objWork.userTimer = 8; // frames the hatch stays open
    work->objWork.userTimer -= BossFStage__GetPhase() << 1;
    if (work->objWork.userTimer < 0)
        work->objWork.userTimer = 0;
    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_MISSILE_OPEN);
    BossF__PlaySfx(NULL, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_F_BEFORE);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r3, #0
	ldr r2, [r4, #0x124]
	mov ip, r3
	mov r1, #1
_0216EC3C:
	add r0, r2, ip, lsl #2
	ldr r0, [r0, #0x10]
	cmp r0, #0
	add r0, ip, #1
	mov r0, r0, lsl #0x10
	mov ip, r0, lsr #0x10
	moveq r3, r1
	cmp ip, #4
	blo _0216EC3C
	cmp r3, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, =BossF__State_Missiles
	mov r0, #8
	str r1, [r4, #0xf4]
	str r0, [r4, #0x2c]
	bl BossFStage__GetPhase
	ldr r1, [r4, #0x2c]
	subs r0, r1, r0, lsl #1
	str r0, [r4, #0x2c]
	movmi r0, #0
	strmi r0, [r4, #0x2c]
	mov r0, r4
	mov r1, #0x17
	bl StageTask__SetAnimation
	ldr r1, =0x00000125
	mov r0, #0
	bl BossF__PlaySfx
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// opens, waits, lets the missiles out and closes
NONMATCH_FUNC void BossF__State_Missiles(GameObjectTask *work)
{
#ifdef NON_MATCHING
    switch (work->objWork.obj_3d->animID)
    {
        case BOSSFBODY_ANIM_MISSILE_OPEN:
            if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) == 0)
                return;

            StageTask__SetAnimation(&work->objWork, work->objWork.obj_3d->animID + 1);
            if (work->objWork.userTimer == 0)
                return;

            work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            break;

        case BOSSFBODY_ANIM_MISSILE_HOLD:
            if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) == 0)
                return;

            if (work->objWork.userTimer != 0)
            {
                work->objWork.userTimer--;
                if (work->objWork.userTimer != 0)
                    return;

                work->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
            }
            else
            {
                BossF__LaunchMissiles(work);
                StageTask__SetAnimation(&work->objWork, work->objWork.obj_3d->animID + 1);
            }
            break;

        case BOSSFBODY_ANIM_MISSILE_CLOSE:
            if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
                BossF__Action_Idle(work);
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x12c]
	add r1, r1, #0x100
	ldrh r2, [r1, #0x74]
	cmp r2, #0x17
	beq _0216ECE4
	cmp r2, #0x18
	beq _0216ED1C
	cmp r2, #0x19
	beq _0216ED78
	ldmia sp!, {r4, pc}
_0216ECE4:
	ldr r1, [r4, #0x20]
	tst r1, #8
	ldmeqia sp!, {r4, pc}
	add r1, r2, #1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	ldr r0, [r4, #0x2c]
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r0, [r4, #0x20]
	orr r0, r0, #4
	str r0, [r4, #0x20]
	ldmia sp!, {r4, pc}
_0216ED1C:
	ldr r1, [r4, #0x20]
	tst r1, #8
	ldmeqia sp!, {r4, pc}
	ldr r1, [r4, #0x2c]
	cmp r1, #0
	beq _0216ED50
	subs r0, r1, #1
	str r0, [r4, #0x2c]
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0x20]
	bic r0, r0, #4
	str r0, [r4, #0x20]
	ldmia sp!, {r4, pc}
_0216ED50:
	bl BossF__LaunchMissiles
	ldr r1, [r4, #0x12c]
	mov r0, r4
	add r1, r1, #0x100
	ldrh r1, [r1, #0x74]
	add r1, r1, #1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	ldmia sp!, {r4, pc}
_0216ED78:
	ldr r1, [r4, #0x20]
	tst r1, #8
	ldmeqia sp!, {r4, pc}
	bl BossF__Action_Idle
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// one missile for each free slot, in a column of its own; one of them can be sent back, except in the first phase
NONMATCH_FUNC void BossF__LaunchMissiles(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage   = (BossFStage *)work->objWork.parentObj;
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    u16 pattern = mtMathRand();
    s32 slot    = mtMathRand() & 3;
    if (stage->phase == 0)
        slot = 10; // no slot
    s8 side = mtMathRand() & 1;

    fx32 x;
    if (side == 0)
        x = work->objWork.position.x - 0x4B000;
    else
        x = work->objWork.position.x + 0x4B000;

    s8 columns = 14;
    s8 column  = 0;
    fx32 y     = work->objWork.position.y;

    // no column on the side of a called ship cannon
    if ((stage->flags & BOSSFSTAGE_FLAG_CANNON_A) != 0)
    {
        if (side == 0)
            column = 3;
        else
            columns -= 3;
    }
    if ((stage->flags & BOSSFSTAGE_FLAG_CANNON_B) != 0)
    {
        if (side == 0)
            columns -= 3;
        else
            column = 3;
    }

    for (u16 i = 0; i < BOSSF_SHOT_SLOTS; i++)
    {
        if (worker->shots[i] == NULL)
        {
            s8 left = BossF__sMissileLeft[(pattern & 8) == 0 ? (pattern + i) & 7 : (pattern - i) & 7];

            column += FX_ModS32(mtMathRand(), columns - 4 - (column - i));

            s32 id;
            if (i == slot)
                id = BOSSF_SPAWN_MISSILE_RED;
            else
                id = BOSSF_SPAWN_MISSILE_GREEN;

            s8 top    = column;
            u8 weight = mtMathRand() & 3;
            if (weight >= 3)
                weight = 0;
            if (stage->phase == 0 && weight == 1)
                weight = 2;

            fx32 spawnX;
            if (side == 0)
            {
                spawnX = x + i * 0x32000;
            }
            else
            {
                top    = 13 - column;
                spawnX = x - i * 0x32000;
            }

            u8 phase           = BossFStage__GetPhase();
            StageTask *missile = (StageTask *)GameObject__SpawnObject(id, spawnX, y - 0x1C2000, 0, left, top, weight, phase, 0);
            worker->shots[i]   = missile;
            column++;
            if (missile != NULL)
                missile->position.z = work->objWork.position.z - 0x50000;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x38
	ldr r5, =_mt_math_rand
	str r0, [sp, #0x14]
	ldr r3, [r5, #0]
	ldr r1, =0x00196225
	ldr r2, =0x3C6EF35F
	ldr r0, [r0, #0x11c]
	mla r6, r3, r1, r2
	mla r2, r6, r1, r2
	ldr r1, [sp, #0x14]
	mov r3, r6, lsr #0x10
	ldr r4, [r1, #0x124]
	mov r1, r2, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	and r1, r1, #3
	str r1, [sp, #0x1c]
	str r2, [r5]
	add r1, r0, #0x500
	ldrh r1, [r1, #0x36]
	mov r3, r3, lsl #0x10
	mov r8, r3, lsr #0x10
	cmp r1, #0
	moveq r3, #0xa
	streq r3, [sp, #0x1c]
	ldr r3, =0x00196225
	ldr r5, =0x3C6EF35F
	ldr r7, =_mt_math_rand
	mla r3, r2, r3, r5
	mov r2, r3, lsr #0x10
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	and r2, r2, #1
	mov r2, r2, lsl #0x18
	str r3, [r7]
	movs r2, r2, asr #0x18
	str r2, [sp, #0x28]
	ldreq r2, [sp, #0x14]
	mov r6, #0
	ldreq r2, [r2, #0x44]
	mov r1, #0xe
	subeq r10, r2, #0x4b000
	beq _0216EE48
	ldr r2, [sp, #0x14]
	ldr r2, [r2, #0x44]
	add r10, r2, #0x4b000
_0216EE48:
	ldr r2, [sp, #0x14]
	ldr r3, [r0, #0x384]
	ldr r2, [r2, #0x48]
	tst r3, #2
	str r2, [sp, #0x30]
	beq _0216EE7C
	ldr r2, [sp, #0x28]
	cmp r2, #0
	moveq r6, #3
	beq _0216EE7C
	sub r1, r1, #3
	mov r1, r1, lsl #0x18
	mov r1, r1, asr #0x18
_0216EE7C:
	tst r3, #4
	beq _0216EE9C
	ldr r2, [sp, #0x28]
	cmp r2, #0
	subeq r1, r1, #3
	moveq r1, r1, lsl #0x18
	movne r6, #3
	moveq r1, r1, asr #0x18
_0216EE9C:
	and r2, r8, #8
	sub r1, r1, #4
	add r0, r0, #0x500
	str r2, [sp, #0x24]
	str r1, [sp, #0x20]
	mov r9, #0
	str r0, [sp, #0x34]
_0216EEB8:
	add r0, r4, r9, lsl #2
	ldr r0, [r0, #0x10]
	cmp r0, #0
	bne _0216F030
	ldr r0, [sp, #0x24]
	cmp r0, #0
	addeq r0, r8, r9
	andeq r1, r0, #7
	ldreq r0, =BossF__sMissileLeft
	beq _0216EEEC
	sub r0, r8, r9
	and r1, r0, #7
	ldr r0, =BossF__sMissileLeft
_0216EEEC:
	ldrsb r5, [r0, r1]
	ldr r0, =_mt_math_rand
	ldr r1, =0x00196225
	ldr r3, [r0, #0]
	ldr r0, =0x3C6EF35F
	sub r2, r6, r9
	mla r7, r3, r1, r0
	ldr r0, [sp, #0x20]
	sub r1, r0, r2
	ldr r0, =_mt_math_rand
	str r7, [r0]
	mov r0, r7, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bl FX_ModS32
	add r0, r6, r0
	mov r0, r0, lsl #0x18
	mov r6, r0, asr #0x18
	ldr r0, [sp, #0x1c]
	ldr r1, =0x00196225
	cmp r9, r0
	ldr r0, =0x0000013D
	mov r11, r6
	addeq r0, r0, #1
	streq r0, [sp, #0x18]
	strne r0, [sp, #0x18]
	ldr r0, =_mt_math_rand
	ldr r2, [r0, #0]
	ldr r0, =0x3C6EF35F
	mla r1, r2, r1, r0
	ldr r0, =_mt_math_rand
	str r1, [r0]
	mov r0, r1, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r7, r0, #3
	ldr r0, [sp, #0x34]
	cmp r7, #3
	ldrh r0, [r0, #0x36]
	movhs r7, #0
	cmp r0, #0
	cmpeq r7, #1
	ldr r0, [sp, #0x28]
	moveq r7, #2
	cmp r0, #0
	moveq r0, #0x32000
	mlaeq r0, r9, r0, r10
	streq r0, [sp, #0x2c]
	beq _0216EFCC
	rsb r0, r6, #0xd
	mov r0, r0, lsl #0x18
	mov r11, r0, asr #0x18
	mov r0, #0x32000
	mul r0, r9, r0
	sub r0, r10, r0
	str r0, [sp, #0x2c]
_0216EFCC:
	bl BossFStage__GetPhase
	stmia sp, {r5, r11}
	str r7, [sp, #8]
	and r0, r0, #0xff
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x18]
	mov r2, #0
	str r2, [sp, #0x10]
	ldr r3, [sp, #0x30]
	ldr r2, =0xFFE3E000
	ldr r1, [sp, #0x2c]
	add r2, r3, r2
	mov r3, #0
	bl GameObject__SpawnObject
	add r1, r4, r9, lsl #2
	str r0, [r1, #0x10]
	add r1, r6, #1
	mov r1, r1, lsl #0x18
	cmp r0, #0
	mov r6, r1, asr #0x18
	beq _0216F030
	ldr r1, [sp, #0x14]
	ldr r1, [r1, #0x4c]
	sub r1, r1, #0x50000
	str r1, [r0, #0x4c]
_0216F030:
	add r0, r9, #1
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
	cmp r9, #4
	blo _0216EEB8
	add sp, sp, #0x38
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// sends the player off the head, higher and more to the middle of the weak point with each hit
NONMATCH_FUNC void BossF__BouncePlayer(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    Player *player    = (Player *)rect1->parent;
    StageTask *body   = rect2->parent;
    BossFStage *stage = (BossFStage *)body->parentObj;

    if (body->state == (StageTaskState)BossF__State_ShakeOff)
        return;

    fx32 z = player->objWork.position.z;
    BossHelpers__Player__UnlockControl(player);
    Player__InitState(player);
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING;
    Player__Action_DestroyAttackRecoil(player);
    player->objWork.position.z = z;
    player->gimmickFlag |= PLAYER_GIMMICK_DISABLE_Z_AUTO_RETURN;
    BossFStage__LockPlayer();

    fx32 speed = 0x7FF - (mtMathRand() & 0xFFF) + (player->objWork.position.x - FX32_FROM_WHOLE(rect2->rect.pos.x)) * 2;
    speed      = MTM_MATH_CLIP_3(speed, -0xA800, 0xA800);

    if (stage->hitCount == 0)
        player->objWork.velocity.y = -0x8000;
    else
        player->objWork.velocity.y = stage->hitCount * 0xE00 - 0x6000;
    player->objWork.velocity.x = speed;

    if (stage->hitCount >= BOSSF_HITS_MAX)
    {
        player->objWork.velocity.x = 0;
        player->objWork.velocity.y = 0;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r6, r1
	ldr r3, [r6, #0x1c]
	ldr r1, =BossF__State_ShakeOff
	ldr r2, [r3, #0xf4]
	ldr r4, [r0, #0x1c]
	ldr r5, [r3, #0x11c]
	cmp r2, r1
	ldmeqia sp!, {r4, r5, r6, r7, r8, pc}
	mov r0, r4
	ldr r7, [r4, #0x4c]
	bl BossHelpers__Player__UnlockControl
	mov r0, r4
	bl Player__InitState
	ldr r1, [r4, #0x1c]
	mov r0, r4
	orr r1, r1, #0x10
	str r1, [r4, #0x1c]
	bl Player__Action_DestroyAttackRecoil
	str r7, [r4, #0x4c]
	ldr r0, [r4, #0x5dc]
	orr r0, r0, #0x20000000
	str r0, [r4, #0x5dc]
	bl BossFStage__LockPlayer
	ldr lr, =_mt_math_rand
	mov ip, #0xa800
	ldr r7, [lr]
	ldr r1, =0x00196225
	ldr r2, =0x3C6EF35F
	ldr r3, =0x00000FFF
	mla r8, r7, r1, r2
	mov r1, r8, lsr #0x10
	mov r1, r1, lsl #0x10
	and r2, r3, r1, lsr #16
	ldr r0, [r4, #0x44]
	ldr r6, [r6, #0xc]
	sub r1, r3, #0x800
	sub r3, r0, r6, lsl #12
	sub r0, r1, r2
	add r2, r0, r3, lsl #1
	rsb ip, ip, #0
	cmp r2, ip
	str r8, [lr]
	movlt r2, ip
	blt _0216F120
	cmp r2, #0xa800
	movgt r2, #0xa800
_0216F120:
	add r0, r5, #0x300
	ldrh r1, [r0, #0x7e]
	cmp r1, #0
	moveq r0, #0x8000
	rsbeq r0, r0, #0
	movne r0, #0xe00
	mulne r0, r1, r0
	subne r0, r0, #0x6000
	str r0, [r4, #0x9c]
	str r2, [r4, #0x98]
	add r0, r5, #0x300
	ldrh r0, [r0, #0x7e]
	cmp r0, #5
	movhs r0, #0
	strhs r0, [r4, #0x98]
	strhs r0, [r4, #0x9c]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// the head recoils from a hit; past the finishing one, bombs fly off the robot
NONMATCH_FUNC void BossF__Action_Damage(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);
    BossFStage *stage   = (BossFStage *)work->objWork.parentObj;

    if (work->objWork.state == (StageTaskState)BossF__State_ShakeOff)
    {
        stage->hitCount          = 0;
        work->objWork.shakeTimer = 0x4000;
        worker->noHitTimer       = 60;
        return;
    }

    SetTaskState(&work->objWork, BossF__State_Damage);
    worker->noHitTimer = 8;
    if (stage->hitCount >= BOSSF_HITS_END)
        worker->noHitTimer = 60;

    if (stage->hitCount <= 1)
    {
        worker->noHitTimer <<= 1;
        StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_DAMAGE);
    }
    else
    {
        if (work->objWork.obj_3d->animID != BOSSFBODY_ANIM_DAMAGE_RUN)
            StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_DAMAGE_RUN);
        work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
        work->objWork.shakeTimer   = 0x4000;
        work->objWork.hitstopTimer = 0x4000;
    }
    work->objWork.userTimer = 0;

    if ((stage->flags & BOSSFSTAGE_FLAG_NO_ACTIONS) != 0)
    {
        VecFx32 velocity = BossF__sBombLineVelocity;
        VecFx32 position = work->colliders[0].rect.pos;
        position.x       = FX32_FROM_WHOLE(position.x);
        position.y       = FX32_FROM_WHOLE(position.y);
        position.z       = FX32_FROM_WHOLE(position.z);

        BossFFX__CreateBombLine(&work->objWork, &position, &velocity);
        velocity.x = -velocity.x;
        BossFFX__CreateBombLine(&work->objWork, &position, &velocity);
        velocity.z = -velocity.z;
        BossFFX__CreateBombLine(&work->objWork, &position, &velocity);
        velocity.x = -velocity.x;
        BossFFX__CreateBombLine(&work->objWork, &position, &velocity);
        BossF__PlaySfx(NULL, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_BOSS_EXPLOSION);
        worker->explosionTimer = 50;
    }

    ObjRect__SetBox3D(&work->colliders[0].rect, -13, -15, -40, 13, -7, 40);

    if ((stage->flags & BOSSFSTAGE_FLAG_NO_ACTIONS) != 0)
    {
        FadeStageBGMToTargetVolume(0, 100, FALSE);
        BossFStage__InitBeamAssets();
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x24
	mov r6, r0
	ldr r1, [r6, #0xf4]
	ldr r0, =BossF__State_ShakeOff
	ldr r4, [r6, #0x124]
	cmp r1, r0
	ldr r5, [r6, #0x11c]
	bne _0216F1C0
	add r0, r5, #0x300
	mov r1, #0
	strh r1, [r0, #0x7e]
	mov r0, #0x4000
	str r0, [r6, #4]
	mov r0, #0x3c
	add sp, sp, #0x24
	strh r0, [r4, #0x24]
	ldmia sp!, {r3, r4, r5, r6, pc}
_0216F1C0:
	ldr r1, =BossF__State_Damage
	mov r0, #8
	str r1, [r6, #0xf4]
	strh r0, [r4, #0x24]
	add r0, r5, #0x300
	ldrh r0, [r0, #0x7e]
	cmp r0, #6
	movhs r0, #0x3c
	strhsh r0, [r4, #0x24]
	add r0, r5, #0x300
	ldrh r0, [r0, #0x7e]
	cmp r0, #1
	bhi _0216F210
	ldrsh r2, [r4, #0x24]
	mov r0, r6
	mov r1, #0x1a
	mov r2, r2, lsl #1
	strh r2, [r4, #0x24]
	bl StageTask__SetAnimation
	b _0216F248
_0216F210:
	ldr r0, [r6, #0x12c]
	add r0, r0, #0x100
	ldrh r0, [r0, #0x74]
	cmp r0, #0x1b
	beq _0216F230
	mov r0, r6
	mov r1, #0x1b
	bl StageTask__SetAnimation
_0216F230:
	ldr r1, [r6, #0x20]
	mov r0, #0x4000
	orr r1, r1, #4
	str r1, [r6, #0x20]
	str r0, [r6, #4]
	str r0, [r6, #8]
_0216F248:
	mov r0, #0
	str r0, [r6, #0x2c]
	ldr r0, [r5, #0x384]
	tst r0, #0x10
	beq _0216F31C
	ldr r0, =BossF__sBombLineVelocity
	add ip, sp, #0xc
	ldmia r0, {r0, r1, r2}
	add r3, sp, #0x18
	add lr, r6, #0x224
	stmia ip, {r0, r1, r2}
	ldmia lr, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r2, [sp, #0x18]
	ldr r1, [sp, #0x1c]
	ldr r0, [sp, #0x20]
	mov r2, r2, lsl #0xc
	mov lr, r0, lsl #0xc
	mov r1, r1, lsl #0xc
	str r2, [sp, #0x18]
	str r1, [sp, #0x1c]
	mov r0, r6
	mov r1, r3
	mov r2, ip
	str lr, [sp, #0x20]
	bl BossFFX__CreateBombLine
	ldr r0, [sp, #0xc]
	add r1, sp, #0x18
	rsb r0, r0, #0
	str r0, [sp, #0xc]
	add r2, sp, #0xc
	mov r0, r6
	bl BossFFX__CreateBombLine
	ldr r1, [sp, #0x14]
	mov r0, r6
	rsb r1, r1, #0
	str r1, [sp, #0x14]
	add r1, sp, #0x18
	add r2, sp, #0xc
	bl BossFFX__CreateBombLine
	ldr r1, [sp, #0xc]
	mov r0, r6
	rsb r1, r1, #0
	str r1, [sp, #0xc]
	add r1, sp, #0x18
	add r2, sp, #0xc
	bl BossFFX__CreateBombLine
	mov r0, #0
	mov r1, #0x8d
	bl BossF__PlaySfx
	add r0, r4, #0x100
	mov r1, #0x32
	strh r1, [r0, #0x8e]
_0216F31C:
	mov r0, #0xd
	mov r3, #0x28
	str r0, [sp]
	sub r0, r0, #0x14
	stmib sp, {r0, r3}
	add r0, r6, #0x218
	sub r1, r3, #0x35
	sub r2, r3, #0x37
	sub r3, r3, #0x50
	bl ObjRect__SetBox3D
	ldr r0, [r5, #0x384]
	tst r0, #0x10
	addeq sp, sp, #0x24
	ldmeqia sp!, {r3, r4, r5, r6, pc}
	mov r0, #0
	mov r2, r0
	mov r1, #0x64
	bl FadeStageBGMToTargetVolume
	bl BossFStage__InitBeamAssets
	add sp, sp, #0x24
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// takes hits until the player has had enough of them or climbs too high
NONMATCH_FUNC void BossF__State_Damage(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);
    BossFStage *stage   = (BossFStage *)work->objWork.parentObj;
    StageTask *player   = work->parent;

    work->objWork.userTimer++;
    if ((stage->flags & BOSSFSTAGE_FLAG_NO_ACTIONS) != 0)
    {
        if (worker->explosionTimer != 0)
            worker->explosionTimer--;
        if ((work->objWork.userTimer & 0xF) == 0)
        {
            BossFFX__CreateBodyExplosion(&work->objWork);
            ShakeScreen(SCREENSHAKE_MEDIUM_SHORT);
        }
    }

    if (player->position.y > BOSSF_SHAKEOFF_Y || stage->hitCount >= BOSSF_HITS_END)
        BossF__Action_ShakeOff(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r0, [r6, #0x2c]
	ldr r1, [r6, #0x124]
	ldr r4, [r6, #0x11c]
	ldr r5, [r6, #0x35c]
	add r0, r0, #1
	str r0, [r6, #0x2c]
	ldr r0, [r4, #0x384]
	tst r0, #0x10
	beq _0216F3D8
	add r0, r1, #0x100
	ldrh r1, [r0, #0x8e]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x8e]
	ldr r0, [r6, #0x2c]
	tst r0, #0xf
	bne _0216F3D8
	mov r0, r6
	bl BossFFX__CreateBodyExplosion
	mov r0, #3
	bl ShakeScreen
_0216F3D8:
	ldr r1, [r5, #0x48]
	ldr r0, =0x0044C000
	cmp r1, r0
	bgt _0216F3F8
	add r0, r4, #0x300
	ldrh r0, [r0, #0x7e]
	cmp r0, #6
	ldmloia sp!, {r4, r5, r6, pc}
_0216F3F8:
	mov r0, r6
	bl BossF__Action_ShakeOff
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// the robot shakes its head
NONMATCH_FUNC void BossF__Action_ShakeOff(GameObjectTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(&work->objWork, BossF__State_ShakeOff);
    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_SHAKEOFF);
    work->objWork.userTimer = 0;
    ObjRect__SetBox3D(&work->colliders[0].rect, -13, -15, -20, 13, 15, 15);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	ldr r2, =BossF__State_ShakeOff
	mov r4, r0
	mov r1, #0x1c
	str r2, [r4, #0xf4]
	bl StageTask__SetAnimation
	mov ip, #0xf
	mov r0, #0
	str r0, [r4, #0x2c]
	mov r0, #0xd
	stmia sp, {r0, ip}
	add r0, r4, #0x218
	sub r1, ip, #0x1c
	sub r2, ip, #0x1e
	sub r3, ip, #0x23
	str ip, [sp, #8]
	bl ObjRect__SetBox3D
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// throws the player down, then goes on with the fight or, beaten, with its last stand
NONMATCH_FUNC void BossF__State_ShakeOff(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage   = (BossFStage *)work->objWork.parentObj;
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);
    StageTask *player   = work->parent;

    if ((stage->flags & BOSSFSTAGE_FLAG_NO_ACTIONS) != 0)
    {
        if (worker->explosionTimer != 0)
            worker->explosionTimer--;
        if ((work->objWork.userTimer & 0xF) == 0)
        {
            BossFFX__CreateBodyExplosion(&work->objWork);
            ShakeScreen(SCREENSHAKE_MEDIUM_SHORT);
        }
    }

    work->objWork.userTimer++;
    if (work->objWork.userTimer == 12)
    {
        if (player != NULL)
        {
            ((Player *)player)->gimmickFlag &= ~PLAYER_GIMMICK_DISABLE_Z_AUTO_RETURN;
            player->velocity.y = -0x6000;
            player->velocity.z = 0xC000;
            BossFX__CreateHitB(BOSSFX3D_FLAG_SETUP_RESOURCE, player->position.x, -player->position.y, player->position.z);
            BossF__PlaySfx(NULL, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_UNWEAK);
        }
        BossFStage__SetCameraDistance(0x50000);
        BossFStage__SetCameraHeight(0x18000);
        stage->flags &= ~BOSSFSTAGE_FLAG_BGM_FADE;
    }

    if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) == 0)
        return;

    stage->hitCount = 0;
    if ((stage->flags & BOSSFSTAGE_FLAG_NO_ACTIONS) != 0)
        BossF__Action_Rampage(work);
    else
        BossF__Action_Idle(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r4, [r6, #0x11c]
	ldr r1, [r6, #0x124]
	ldr r0, [r4, #0x384]
	ldr r5, [r6, #0x35c]
	tst r0, #0x10
	beq _0216F4AC
	add r0, r1, #0x100
	ldrh r1, [r0, #0x8e]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x8e]
	ldr r0, [r6, #0x2c]
	tst r0, #0xf
	bne _0216F4AC
	mov r0, r6
	bl BossFFX__CreateBodyExplosion
	mov r0, #3
	bl ShakeScreen
_0216F4AC:
	ldr r0, [r6, #0x2c]
	add r0, r0, #1
	str r0, [r6, #0x2c]
	cmp r0, #0xc
	bne _0216F528
	cmp r5, #0
	beq _0216F50C
	ldr r1, [r5, #0x5dc]
	mov r0, #0x6000
	bic r1, r1, #0x20000000
	str r1, [r5, #0x5dc]
	rsb r0, r0, #0
	str r0, [r5, #0x9c]
	mov r0, #0xc000
	str r0, [r5, #0xa0]
	ldr r0, [r5, #0x48]
	ldr r1, [r5, #0x44]
	ldr r3, [r5, #0x4c]
	rsb r2, r0, #0
	mov r0, #1
	bl BossFX__CreateHitB
	mov r0, #0
	mov r1, #0xcf
	bl BossF__PlaySfx
_0216F50C:
	mov r0, #0x50000
	bl BossFStage__SetCameraDistance
	mov r0, #0x18000
	bl BossFStage__SetCameraHeight
	ldr r0, [r4, #0x384]
	bic r0, r0, #0x200
	str r0, [r4, #0x384]
_0216F528:
	ldr r0, [r6, #0x20]
	tst r0, #8
	ldmeqia sp!, {r4, r5, r6, pc}
	add r0, r4, #0x300
	mov r1, #0
	strh r1, [r0, #0x7e]
	ldr r0, [r4, #0x384]
	tst r0, #0x10
	mov r0, r6
	beq _0216F558
	bl BossF__Action_Rampage
	ldmia sp!, {r4, r5, r6, pc}
_0216F558:
	bl BossF__Action_Idle
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// an explosion somewhere about the robot, that shoves it away and throws a line of bombs
NONMATCH_FUNC void BossF__ThrowExplosion(GameObjectTask *work)
{
#ifdef NON_MATCHING
    u16 random1 = mtMathRand();
    u16 random2 = mtMathRand();
    u16 random3 = mtMathRand();

    fx32 offsetY = -((random2 & 0xFF) << 12);
    s32 offsetZ  = 0x20 - (random3 & 0x3F);
    u16 turn     = (u16)((0x80000 + offsetY) >> 4);
    u16 tilt     = (u16)(offsetZ << 6);
    fx16 sinTurn = FX_SinIdx(turn);
    fx16 cosTurn = FX_CosIdx(turn);
    fx16 sinTilt = FX_SinIdx(tilt);

    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    VecFx32 position = work->objWork.position;
    position.x += (0x80 - (random1 & 0xFF)) << 12;
    position.y += offsetY - 0x60000;
    position.z += (offsetZ << 12) + 0x80000;

    VecFx32 velocity;
    velocity.x = MultiplyFX(cosTurn, 0x2800);
    velocity.y = MultiplyFX(sinTurn, 0x2800);
    velocity.z = MultiplyFX(sinTilt, 0x1800);

    // away from the robot's middle, and flat
    velocity.x = MATH_ABS(velocity.x);
    if (position.x < work->objWork.position.x)
        velocity.x = -velocity.x;
    velocity.z = 0;

    worker->recoil.x = -velocity.x << 5;
    worker->recoil.y = -velocity.y << 5;
    worker->recoil.z = -velocity.z << 5;

    BossFFX__CreateBombLine(&work->objWork, &position, &velocity);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x1c
	mov r10, r0
	ldr r0, =_mt_math_rand
	ldr r2, =0x00196225
	ldr r4, [r0, #0]
	ldr r3, =0x3C6EF35F
	mov r11, #0
	mla r1, r4, r2, r3
	mla r4, r1, r2, r3
	mla r6, r4, r2, r3
	mov r2, r4, lsr #0x10
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	mov r2, r2, lsl #0x18
	mov r2, r2, lsr #0xc
	rsb r7, r2, #0
	mov r2, r6, lsr #0x10
	mov r2, r2, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	and r8, r1, #0xff
	add r3, r7, #0x80000
	mov r4, r2, lsr #0x10
	mov r2, r3, lsl #0xc
	mov r2, r2, lsr #0x10
	and r3, r4, #0x3f
	mov r2, r2, lsl #0x10
	rsb r5, r3, #0x20
	mov r3, r2, lsr #0x10
	mov r2, r5, lsl #0x16
	mov r3, r3, asr #4
	mov r3, r3, lsl #1
	mov r2, r2, lsr #0x10
	mov r4, r2, lsl #0x10
	add r2, r3, #1
	mov r4, r4, lsr #0x10
	ldr r1, =FX_SinCosTable_
	mov r2, r2, lsl #1
	mov r4, r4, asr #4
	mov r9, r3, lsl #1
	mov r3, r4, lsl #2
	ldrsh r4, [r1, r9]
	ldrsh r2, [r1, r2]
	ldrsh ip, [r1, r3]
	mov r1, #0x2800
	umull r9, r3, r2, r1
	rsb r1, r8, #0x80
	mla r3, r2, r11, r3
	str r1, [sp]
	adds r1, r9, #0x800
	mov r9, r1, lsr #0xc
	mov r1, r2, asr #0x1f
	mov r2, #0x2800
	mla r3, r1, r2, r3
	adc r1, r3, #0
	add r0, r10, #0x44
	orr r9, r9, r1, lsl #20
	ldr r8, [r10, #0x124]
	ldmia r0, {r0, r1, r2}
	add r3, sp, #0x10
	stmia r3, {r0, r1, r2}
	ldr r0, =_mt_math_rand
	ldr r2, [sp, #0x10]
	str r6, [r0]
	ldr r0, [sp]
	ldr r1, [sp, #0x14]
	add r0, r2, r0, lsl #12
	str r0, [sp, #0x10]
	sub r0, r1, #0x60000
	add r0, r0, r7
	str r0, [sp, #0x14]
	mov r0, #0x2800
	umull r2, r1, r4, r0
	ldr r3, [sp, #0x18]
	mov lr, r4, asr #0x1f
	add r0, r3, #0x80000
	add r0, r0, r5, lsl #12
	str r0, [sp, #0x18]
	mov r0, #0
	mla r1, r4, r0, r1
	mov r0, #0x2800
	mla r1, lr, r0, r1
	adds r2, r2, #0x800
	adc r0, r1, #0
	mov r1, r2, lsr #0xc
	orr r1, r1, r0, lsl #20
	mov r0, #0x1800
	str r1, [sp, #8]
	umull r2, r1, ip, r0
	mov r0, #0
	mla r1, ip, r0, r1
	mov r11, ip, asr #0x1f
	mov r0, #0x1800
	mla r1, r11, r0, r1
	adds r2, r2, #0x800
	adc r0, r1, #0
	mov r1, r2, lsr #0xc
	orr r1, r1, r0, lsl #20
	str r9, [sp, #4]
	cmp r9, #0
	str r1, [sp, #0xc]
	rsblt r9, r9, #0
	str r9, [sp, #4]
	ldr r1, [sp, #0x10]
	ldr r0, [r10, #0x44]
	add r2, sp, #4
	cmp r1, r0
	rsblt r0, r9, #0
	strlt r0, [sp, #4]
	ldr r0, [sp, #4]
	mov r1, #0
	rsb r0, r0, #0
	str r1, [sp, #0xc]
	mov r0, r0, lsl #5
	str r0, [r8, #0x190]
	ldr r0, [sp, #8]
	add r1, sp, #0x10
	rsb r0, r0, #0
	mov r0, r0, lsl #5
	str r0, [r8, #0x194]
	ldr r0, [sp, #0xc]
	rsb r0, r0, #0
	mov r3, r0, lsl #5
	mov r0, r10
	str r3, [r8, #0x198]
	bl BossFFX__CreateBombLine
	add sp, sp, #0x1c
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// beaten: the robot comes apart in explosions
NONMATCH_FUNC void BossF__Action_Rampage(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage   = (BossFStage *)work->objWork.parentObj;
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    stage->flags |= BOSSFSTAGE_FLAG_NO_THUNDER;
    SetTaskState(&work->objWork, BossF__State_Rampage);
    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_IDLE_FAR);
    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    worker->percent         = 0;
    worker->moveStart       = work->objWork.position;
    work->objWork.userTimer = 0;
    work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
    ObjRect__SetBox3D(&work->colliders[0].rect, -13, -15, -40, 13, 0, 40);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	mov r5, r0
	ldr r3, [r5, #0x11c]
	ldr r4, [r5, #0x124]
	ldr r2, [r3, #0x384]
	ldr r1, =BossF__State_Rampage
	orr r2, r2, #0x800
	str r2, [r3, #0x384]
	str r1, [r5, #0xf4]
	mov r1, #0
	bl StageTask__SetAnimation
	ldr r1, [r5, #0x20]
	add r0, r4, #0x100
	orr r1, r1, #4
	add r3, r4, #0x12c
	str r1, [r5, #0x20]
	mov ip, #0
	strh ip, [r0, #0x50]
	add r0, r5, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r4, #0x28
	str ip, [r5, #0x2c]
	ldr r1, [r5, #0x1c]
	mov r0, #0xd
	bic r1, r1, #0x2000
	str r1, [r5, #0x1c]
	stmia sp, {r0, ip}
	add r0, r5, #0x218
	sub r1, r4, #0x35
	sub r2, r4, #0x37
	sub r3, r4, #0x50
	str r4, [sp, #8]
	bl ObjRect__SetBox3D
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// explosions on a fixed beat while it drifts into place
NONMATCH_FUNC void BossF__State_Rampage(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    switch (work->objWork.userTimer)
    {
        case 64:
        case 200:
        case 360:
            worker->explosionTimer = 32;
            BossF__ThrowExplosion(work);
            work->objWork.shakeTimer   = 0x8000;
            work->objWork.hitstopTimer = 0x8000;
            ShakeScreen(SCREENSHAKE_BIG_MIDDLE);
            break;

        case 16:
        case 84:
        case 140:
        case 160:
        case 220:
        case 260:
        case 270:
        case 300:
        case 320:
        case 380:
            worker->explosionTimer = 32;
            BossF__ThrowExplosion(work);
            work->objWork.shakeTimer   = 0x10000;
            work->objWork.hitstopTimer = 0x10000;
            ShakeScreen(SCREENSHAKE_MASSIVE_MIDDLE);
            break;
    }

    if (worker->explosionTimer != 0)
        worker->explosionTimer--;
    if ((work->objWork.userTimer & 0xF) == 0)
        BossFFX__CreateBodyExplosion(&work->objWork);

    if (work->objWork.hitstopTimer == 0)
    {
        worker->percent     = ObjSpdUpSet(worker->percent, 0x10, FLOAT_TO_FX32(1.0));
        work->objWork.dir.x = ObjRoopMove16(work->objWork.dir.x, 0x1000, 0x10);
    }

    work->objWork.position.x = ObjAlphaSet(BOSSF_ROBOT_X, worker->moveStart.x, worker->percent);
    work->objWork.position.y = ObjAlphaSet(BOSSF_RAMPAGE_Y, worker->moveStart.y, worker->percent);
    work->objWork.position.z = ObjAlphaSet(BOSSF_RAMPAGE_Z, worker->moveStart.z, worker->percent);

    work->objWork.flow = worker->recoil;
    worker->recoil.x   = ObjShiftSet(worker->recoil.x, 0, 2, 0, 0x80);
    worker->recoil.y   = ObjShiftSet(worker->recoil.y, 0, 2, 0, 0x80);
    worker->recoil.z   = ObjShiftSet(worker->recoil.z, 0, 2, 0, 0x80);
    BOSSF_ROT_X(work, work->objWork.dir.x);

    work->objWork.userTimer++;
    if (work->objWork.userTimer <= 400)
        return;

    if (work->objWork.position.x == BOSSF_ROBOT_X && work->objWork.position.y == BOSSF_RAMPAGE_Y && work->objWork.position.z == BOSSF_RAMPAGE_Z)
        BossF__Action_LastStand(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r1, [r5, #0x2c]
	ldr r4, [r5, #0x124]
	cmp r1, #0xdc
	bgt _0216F878
	bge _0216F8F4
	cmp r1, #0x54
	bgt _0216F854
	bge _0216F8F4
	cmp r1, #0x10
	bgt _0216F848
	beq _0216F8F4
	b _0216F91C
_0216F848:
	cmp r1, #0x40
	beq _0216F8C8
	b _0216F91C
_0216F854:
	cmp r1, #0xa0
	bgt _0216F86C
	bge _0216F8F4
	cmp r1, #0x8c
	beq _0216F8F4
	b _0216F91C
_0216F86C:
	cmp r1, #0xc8
	beq _0216F8C8
	b _0216F91C
_0216F878:
	cmp r1, #0x12c
	bgt _0216F8A4
	bge _0216F8F4
	cmp r1, #0x104
	bgt _0216F894
	beq _0216F8F4
	b _0216F91C
_0216F894:
	ldr r0, =0x0000010E
	cmp r1, r0
	beq _0216F8F4
	b _0216F91C
_0216F8A4:
	cmp r1, #0x168
	bgt _0216F8BC
	bge _0216F8C8
	cmp r1, #0x140
	beq _0216F8F4
	b _0216F91C
_0216F8BC:
	cmp r1, #0x17c
	beq _0216F8F4
	b _0216F91C
_0216F8C8:
	mov r0, r5
	add r1, r4, #0x100
	mov r2, #0x20
	strh r2, [r1, #0x8e]
	bl BossF__ThrowExplosion
	mov r1, #0x8000
	str r1, [r5, #4]
	mov r0, #9
	str r1, [r5, #8]
	bl ShakeScreen
	b _0216F91C
_0216F8F4:
	mov r0, r5
	add r1, r4, #0x100
	mov r2, #0x20
	strh r2, [r1, #0x8e]
	bl BossF__ThrowExplosion
	mov r1, #0x10000
	str r1, [r5, #4]
	mov r0, #0xa
	str r1, [r5, #8]
	bl ShakeScreen
_0216F91C:
	add r0, r4, #0x100
	ldrh r1, [r0, #0x8e]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x8e]
	ldr r0, [r5, #0x2c]
	tst r0, #0xf
	bne _0216F944
	mov r0, r5
	bl BossFFX__CreateBodyExplosion
_0216F944:
	ldr r0, [r5, #8]
	cmp r0, #0
	bne _0216F980
	add r0, r4, #0x100
	ldrh r0, [r0, #0x50]
	mov r1, #0x10
	mov r2, #0x1000
	bl ObjSpdUpSet
	add r1, r4, #0x100
	strh r0, [r1, #0x50]
	ldrh r0, [r5, #0x30]
	mov r1, #0x1000
	mov r2, #0x10
	bl ObjRoopMove16
	strh r0, [r5, #0x30]
_0216F980:
	add r0, r4, #0x100
	ldrh r2, [r0, #0x50]
	ldr r1, [r4, #0x12c]
	mov r0, #0x178000
	bl ObjAlphaSet
	str r0, [r5, #0x44]
	add r0, r4, #0x100
	ldrh r2, [r0, #0x50]
	ldr r1, [r4, #0x130]
	ldr r0, =0x0071C000
	bl ObjAlphaSet
	str r0, [r5, #0x48]
	add r1, r4, #0x100
	ldrh r2, [r1, #0x50]
	mov r0, #0x168000
	ldr r1, [r4, #0x134]
	rsb r0, r0, #0
	bl ObjAlphaSet
	str r0, [r5, #0x4c]
	add r0, r4, #0x190
	add ip, r5, #0xb0
	ldmia r0, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	mov r3, #0x80
	str r3, [sp]
	mov r1, #0
	ldr r0, [r4, #0x190]
	mov r2, #2
	mov r3, r1
	bl ObjShiftSet
	str r0, [r4, #0x190]
	mov r0, #0x80
	str r0, [sp]
	mov r1, #0
	ldr r0, [r4, #0x194]
	mov r2, #2
	mov r3, r1
	bl ObjShiftSet
	str r0, [r4, #0x194]
	mov r0, #0x80
	str r0, [sp]
	mov r1, #0
	ldr r0, [r4, #0x198]
	mov r2, #2
	mov r3, r1
	bl ObjShiftSet
	str r0, [r4, #0x198]
	ldrh r1, [r5, #0x30]
	ldr r0, [r5, #0x12c]
	ldr r3, =FX_SinCosTable_
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	mov r1, r2, lsl #1
	add r2, r2, #1
	mov r2, r2, lsl #1
	ldrsh r1, [r3, r1]
	ldrsh r2, [r3, r2]
	add r0, r0, #0x24
	bl MTX_RotX33_
	ldr r0, [r5, #0x2c]
	add r0, r0, #1
	str r0, [r5, #0x2c]
	cmp r0, #0x190
	ldmleia sp!, {r3, r4, r5, pc}
	ldr r0, [r5, #0x44]
	cmp r0, #0x178000
	ldreq r1, [r5, #0x48]
	ldreq r0, =0x0071C000
	cmpeq r1, r0
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, #0x168000
	ldr r1, [r5, #0x4c]
	rsb r0, r0, #0
	cmp r1, r0
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl BossF__Action_LastStand
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the pinch music starts and the robot gathers itself for a last attack
NONMATCH_FUNC void BossF__Action_LastStand(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFStage *stage = (BossFStage *)work->objWork.parentObj;

    stage->flags &= ~BOSSFSTAGE_FLAG_SHIPLIGHTS;
    stage->cameraHeight2Target = 0x96000;
    stage->boundsRightTarget   = -0x118000;
    stage->amplitudeY1         = -0x82000;
    stage->amplitudeY2         = -0x82000;
    BossFStage__SetCameraDistance(0);
    BossFStage__SetCameraHeight(0);

    SetTaskState(&work->objWork, BossF__State_LastStand);
    work->objWork.userTimer = 0;
    work->objWork.userWork  = 60;
    ChangeBossBGMVariant(TRUE);
    stage->flags |= BOSSFSTAGE_FLAG_BGM_KEEP;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x11c]
	mov r0, #0x118000
	ldr r1, [r4, #0x384]
	rsb r0, r0, #0
	bic r1, r1, #1
	str r1, [r4, #0x384]
	mov r1, #0x96000
	str r1, [r4, #0x52c]
	str r0, [r4, #0x50c]
	add r1, r0, #0x96000
	str r1, [r4, #0x514]
	mov r0, #0
	str r1, [r4, #0x518]
	bl BossFStage__SetCameraDistance
	mov r0, #0
	bl BossFStage__SetCameraHeight
	ldr r1, =BossF__State_LastStand
	mov r0, #0
	str r1, [r5, #0xf4]
	str r0, [r5, #0x2c]
	mov r0, #0x3c
	str r0, [r5, #0x28]
	mov r0, #1
	bl ChangeBossBGMVariant
	ldr r0, [r4, #0x384]
	orr r0, r0, #0x400
	str r0, [r4, #0x384]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// slams the deck with both arms, then charges the beam
NONMATCH_FUNC void BossF__State_LastStand(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    if (worker->explosionTimer != 0)
        worker->explosionTimer--;
    if ((work->objWork.userTimer & 0xF) == 0)
        BossFFX__CreateBodyExplosion(&work->objWork);
    work->objWork.userTimer++;

    if (work->objWork.userWork != 0)
    {
        work->objWork.userWork--;
        if (work->objWork.userWork != 0)
            return;

        StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_LASTSTAND);
        work->objWork.userTimer = 0;
        return;
    }

    if (work->objWork.userTimer == 16)
    {
        BossFFX__CreateArmSlamWave(&work->objWork, 0);
        BossFFX__CreateArmSlamWave(&work->objWork, 1);
        BossF__PlaySfx(NULL, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_LASER_STORE);
    }
    if (work->objWork.userTimer == 260)
        BossFFX__CreateBeamFlash(&work->objWork);

    if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
        BossF__Action_FinalBeam(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x124]
	add r0, r0, #0x100
	ldrh r1, [r0, #0x8e]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x8e]
	ldr r0, [r4, #0x2c]
	tst r0, #0xf
	bne _0216FB74
	mov r0, r4
	bl BossFFX__CreateBodyExplosion
_0216FB74:
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	str r0, [r4, #0x2c]
	ldr r0, [r4, #0x28]
	cmp r0, #0
	bne _0216FBE8
	ldr r0, [r4, #0x2c]
	cmp r0, #0x10
	bne _0216FBBC
	mov r0, r4
	mov r1, #0
	bl BossFFX__CreateArmSlamWave
	mov r0, r4
	mov r1, #1
	bl BossFFX__CreateArmSlamWave
	mov r0, #0
	mov r1, #0x130
	bl BossF__PlaySfx
_0216FBBC:
	ldr r0, [r4, #0x2c]
	cmp r0, #0x104
	bne _0216FBD0
	mov r0, r4
	bl BossFFX__CreateBeamFlash
_0216FBD0:
	ldr r0, [r4, #0x20]
	tst r0, #8
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl BossF__Action_FinalBeam
	ldmia sp!, {r4, pc}
_0216FBE8:
	subs r0, r0, #1
	str r0, [r4, #0x28]
	ldmneia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0x1d
	bl StageTask__SetAnimation
	mov r0, #0
	str r0, [r4, #0x2c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// fires the two beams at the ends of the deck
NONMATCH_FUNC void BossF__Action_FinalBeam(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);
    BossFStage *stage   = (BossFStage *)work->objWork.parentObj;

    BossFStage__DarkenLights();
    stage->amplitudeY1 = -0x64000;
    stage->amplitudeY2 = -0x64000;
    BossFStage__SetCameraDistance(0x14000);

    SetTaskState(&work->objWork, BossF__State_FinalBeam);
    StageTask__SetAnimation(&work->objWork, BOSSFBODY_ANIM_BEAM);
    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    work->objWork.flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;

    worker->beamTarget[0].x = -0x96000;
    worker->beamTarget[0].y = BOSSF_DECK_Y;
    worker->beamTarget[0].z = 0;
    worker->beamTarget[1].x = 0x386000;
    worker->beamTarget[1].y = BOSSF_DECK_Y;
    worker->beamTarget[1].z = 0;

    BossFFX__CreateBeamFlash(&work->objWork);
    BossFFX__CreateBeam(&work->objWork, 0);
    BossFFX__CreateBeam(&work->objWork, 1);
    BossFFX__CreateBeamImpact(&work->objWork, 0);
    BossFFX__CreateBeamImpact(&work->objWork, 1);
    BossFFX__CreateBeamGlow(&work->objWork, 0);
    BossFFX__CreateBeamGlow(&work->objWork, 1);
    ShakeScreen(SCREENSHAKE_TINY_LONG);

    work->objWork.userTimer = 0;
    work->objWork.userWork  = 0; // blows the robot has taken
    worker->percent         = 0;
    BossF__PlaySfx(NULL, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_IRRADIATION);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r6, [r5, #0x11c]
	bl BossFStage__DarkenLights
	mov r1, #0x64000
	rsb r1, r1, #0
	str r1, [r6, #0x514]
	mov r0, #0x14000
	str r1, [r6, #0x518]
	bl BossFStage__SetCameraDistance
	ldr r1, =BossF__State_FinalBeam
	mov r0, r5
	str r1, [r5, #0xf4]
	mov r1, #0x1e
	bl StageTask__SetAnimation
	ldr r1, [r5, #0x20]
	mov r0, #0x96000
	orr r1, r1, #4
	str r1, [r5, #0x20]
	ldr r1, [r5, #0x18]
	rsb r0, r0, #0
	bic r1, r1, #2
	str r1, [r5, #0x18]
	str r0, [r4, #0x19c]
	mov r2, #0x740000
	str r2, [r4, #0x1a0]
	mov r1, #0
	rsb r0, r0, #0x2f0000
	str r1, [r4, #0x1a4]
	str r0, [r4, #0x1a8]
	str r2, [r4, #0x1ac]
	mov r0, r5
	str r1, [r4, #0x1b0]
	bl BossFFX__CreateBeamFlash
	mov r0, r5
	mov r1, #0
	bl BossFFX__CreateBeam
	mov r0, r5
	mov r1, #1
	bl BossFFX__CreateBeam
	mov r0, r5
	mov r1, #0
	bl BossFFX__CreateBeamImpact
	mov r0, r5
	mov r1, #1
	bl BossFFX__CreateBeamImpact
	mov r0, r5
	mov r1, #0
	bl BossFFX__CreateBeamGlow
	mov r0, r5
	mov r1, #1
	bl BossFFX__CreateBeamGlow
	mov r0, #0xb
	bl ShakeScreen
	add r1, r4, #0x100
	mov r0, #0
	str r0, [r5, #0x2c]
	str r0, [r5, #0x28]
	strh r0, [r1, #0x50]
	ldr r1, =0x00000131
	bl BossF__PlaySfx
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// the beams close in on the middle while the robot comes down in three blows
NONMATCH_FUNC void BossF__State_FinalBeam(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    switch (work->objWork.userTimer)
    {
        case 90:
            ShakeScreen(SCREENSHAKE_MEDIUM_LONG);
            break;

        case 500:
            work->objWork.userWork++;
            worker->percent        = 0;
            worker->moveStart      = work->objWork.position;
            worker->explosionTimer = 32;
            BossF__ThrowExplosion(work);
            work->objWork.shakeTimer   = 0x10000;
            work->objWork.hitstopTimer = 0x10000;
            ShakeScreen(SCREENSHAKE_BIG_LONG);
            CreateScreenEffect(NULL);
            break;

        case 580:
            work->objWork.userWork++;
            worker->percent        = 0;
            worker->moveStart      = work->objWork.position;
            worker->explosionTimer = 32;
            BossF__ThrowExplosion(work);
            work->objWork.shakeTimer   = 0x10000;
            work->objWork.hitstopTimer = 0x10000;
            ShakeScreen(SCREENSHAKE_MASSIVE_LONG);
            CreateScreenEffect(NULL);
            break;

        case 680:
            if (!gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
            {
                work->objWork.userWork++;
                worker->percent        = 0;
                worker->moveStart      = work->objWork.position;
                worker->explosionTimer = 32;
                BossF__ThrowExplosion(work);
                work->objWork.shakeTimer   = 0x10000;
                work->objWork.hitstopTimer = 0x10000;
                ShakeScreen(SCREENSHAKE_MASSIVE_LONG);
                CreateScreenEffect(NULL);
            }
            break;

        // in the mission the third blow comes later
        case 720:
            if (gmCheckMissionType(MISSION_TYPE_BOSS_REMATCH))
            {
                work->objWork.userWork++;
                worker->percent        = 0;
                worker->moveStart      = work->objWork.position;
                worker->explosionTimer = 32;
                BossF__ThrowExplosion(work);
                work->objWork.shakeTimer   = 0x10000;
                work->objWork.hitstopTimer = 0x10000;
                ShakeScreen(SCREENSHAKE_MASSIVE_LONG);
                CreateScreenEffect(NULL);
            }
            break;
    }

    if (work->objWork.userTimer > 90)
    {
        worker->beamTarget[0].x = ObjSpdUpSet(worker->beamTarget[0].x, 0xB31, BOSSF_ROBOT_X);
        worker->beamTarget[1].x = ObjSpdUpSet(worker->beamTarget[1].x, -0xB31, -BOSSF_ROBOT_X);
    }

    work->objWork.userTimer++;
    if (worker->explosionTimer != 0)
        worker->explosionTimer--;
    if ((work->objWork.userTimer & 0xF) == 0)
        BossFFX__CreateBodyExplosion(&work->objWork);

    if (work->objWork.userWork != 0)
    {
        work->objWork.position.x = worker->moveStart.x;
        work->objWork.position.z = worker->moveStart.z;
        if (work->objWork.hitstopTimer == 0)
            worker->percent = ObjSpdUpSet(worker->percent, 0x1A0, FLOAT_TO_FX32(1.0));
    }

    if (work->objWork.userWork == 1)
        work->objWork.position.y = ObjAlphaSet(BOSSF_SINK_Y_A, worker->moveStart.y, worker->percent);
    if (work->objWork.userWork == 2)
        work->objWork.position.y = ObjAlphaSet(BOSSF_SINK_Y_B, worker->moveStart.y, worker->percent);
    if (work->objWork.userWork == 3)
        work->objWork.position.y = ObjAlphaSet(BOSSF_SINK_Y_C, worker->moveStart.y, worker->percent);

    work->objWork.flow = worker->recoil;
    worker->recoil.x   = ObjShiftSet(worker->recoil.x, 0, 2, 0, 0x80);
    worker->recoil.y   = ObjShiftSet(worker->recoil.y, 0, 2, 0, 0x80);
    worker->recoil.z   = ObjShiftSet(worker->recoil.z, 0, 2, 0, 0x80);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x2c]
	ldr r4, [r5, #0x124]
	cmp r0, #0x244
	bgt _0216FD48
	bge _0216FDC8
	cmp r0, #0x5a
	bgt _0216FD3C
	beq _0216FD64
	b _0216FEFC
_0216FD3C:
	cmp r0, #0x1f4
	beq _0216FD70
	b _0216FEFC
_0216FD48:
	cmp r0, #0x2a8
	bgt _0216FD58
	beq _0216FE20
	b _0216FEFC
_0216FD58:
	cmp r0, #0x2d0
	beq _0216FE90
	b _0216FEFC
_0216FD64:
	mov r0, #0xd
	bl ShakeScreen
	b _0216FEFC
_0216FD70:
	ldr r0, [r5, #0x28]
	add r3, r4, #0x100
	add r0, r0, #1
	str r0, [r5, #0x28]
	mov r0, #0
	strh r0, [r3, #0x50]
	add r0, r5, #0x44
	add ip, r4, #0x12c
	ldmia r0, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	mov r1, #0x20
	mov r0, r5
	strh r1, [r3, #0x8e]
	bl BossF__ThrowExplosion
	mov r1, #0x10000
	str r1, [r5, #4]
	mov r0, #0xe
	str r1, [r5, #8]
	bl ShakeScreen
	mov r0, #0
	bl CreateScreenEffect
	b _0216FEFC
_0216FDC8:
	ldr r0, [r5, #0x28]
	add r3, r4, #0x100
	add r0, r0, #1
	str r0, [r5, #0x28]
	mov r0, #0
	strh r0, [r3, #0x50]
	add r0, r5, #0x44
	add ip, r4, #0x12c
	ldmia r0, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	mov r1, #0x20
	mov r0, r5
	strh r1, [r3, #0x8e]
	bl BossF__ThrowExplosion
	mov r1, #0x10000
	str r1, [r5, #4]
	mov r0, #0xf
	str r1, [r5, #8]
	bl ShakeScreen
	mov r0, #0
	bl CreateScreenEffect
	b _0216FEFC
_0216FE20:
	ldr r0, =gameState
	ldr r1, [r0, #0x14]
	cmp r1, #3
	ldreq r0, [r0, #0x70]
	cmpeq r0, #0xf
	beq _0216FEFC
	ldr r0, [r5, #0x28]
	add r3, r4, #0x100
	add r0, r0, #1
	str r0, [r5, #0x28]
	mov r0, #0
	strh r0, [r3, #0x50]
	add r0, r5, #0x44
	add ip, r4, #0x12c
	ldmia r0, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	mov r1, #0x20
	mov r0, r5
	strh r1, [r3, #0x8e]
	bl BossF__ThrowExplosion
	mov r1, #0x10000
	str r1, [r5, #4]
	mov r0, #0xf
	str r1, [r5, #8]
	bl ShakeScreen
	mov r0, #0
	bl CreateScreenEffect
	b _0216FEFC
_0216FE90:
	ldr r0, =gameState
	ldr r1, [r0, #0x14]
	cmp r1, #3
	ldreq r0, [r0, #0x70]
	cmpeq r0, #0xf
	bne _0216FEFC
	ldr r0, [r5, #0x28]
	add r3, r4, #0x100
	add r0, r0, #1
	str r0, [r5, #0x28]
	mov r0, #0
	strh r0, [r3, #0x50]
	add r0, r5, #0x44
	add ip, r4, #0x12c
	ldmia r0, {r0, r1, r2}
	stmia ip, {r0, r1, r2}
	mov r1, #0x20
	mov r0, r5
	strh r1, [r3, #0x8e]
	bl BossF__ThrowExplosion
	mov r1, #0x10000
	str r1, [r5, #4]
	mov r0, #0xf
	str r1, [r5, #8]
	bl ShakeScreen
	mov r0, #0
	bl CreateScreenEffect
_0216FEFC:
	ldr r0, [r5, #0x2c]
	cmp r0, #0x5a
	ble _0216FF34
	ldr r0, [r4, #0x19c]
	ldr r1, =0x00000B31
	mov r2, #0x178000
	bl ObjSpdUpSet
	str r0, [r4, #0x19c]
	mov r2, #0x178000
	ldr r0, [r4, #0x1a8]
	rsb r2, r2, #0
	mvn r1, #0xb30
	bl ObjSpdUpSet
	str r0, [r4, #0x1a8]
_0216FF34:
	ldr r1, [r5, #0x2c]
	add r0, r4, #0x100
	add r1, r1, #1
	str r1, [r5, #0x2c]
	ldrh r1, [r0, #0x8e]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0x8e]
	ldr r0, [r5, #0x2c]
	tst r0, #0xf
	bne _0216FF68
	mov r0, r5
	bl BossFFX__CreateBodyExplosion
_0216FF68:
	ldr r0, [r5, #0x28]
	cmp r0, #0
	beq _0216FFAC
	ldr r0, [r4, #0x12c]
	str r0, [r5, #0x44]
	ldr r0, [r4, #0x134]
	str r0, [r5, #0x4c]
	ldr r0, [r5, #8]
	cmp r0, #0
	bne _0216FFAC
	add r0, r4, #0x100
	ldrh r0, [r0, #0x50]
	mov r1, #0x1a0
	mov r2, #0x1000
	bl ObjSpdUpSet
	add r1, r4, #0x100
	strh r0, [r1, #0x50]
_0216FFAC:
	ldr r0, [r5, #0x28]
	cmp r0, #1
	bne _0216FFD0
	add r0, r4, #0x100
	ldrh r2, [r0, #0x50]
	ldr r1, [r4, #0x130]
	ldr r0, =0x00744000
	bl ObjAlphaSet
	str r0, [r5, #0x48]
_0216FFD0:
	ldr r0, [r5, #0x28]
	cmp r0, #2
	bne _0216FFF4
	add r0, r4, #0x100
	ldrh r2, [r0, #0x50]
	ldr r1, [r4, #0x130]
	ldr r0, =0x00758000
	bl ObjAlphaSet
	str r0, [r5, #0x48]
_0216FFF4:
	ldr r0, [r5, #0x28]
	cmp r0, #3
	bne _02170018
	add r0, r4, #0x100
	ldrh r2, [r0, #0x50]
	ldr r1, [r4, #0x130]
	ldr r0, =0x0077C000
	bl ObjAlphaSet
	str r0, [r5, #0x48]
_02170018:
	add r0, r4, #0x190
	add r3, r5, #0xb0
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	mov r0, #0x80
	str r0, [sp]
	mov r1, #0
	ldr r0, [r4, #0x190]
	mov r3, r1
	mov r2, #2
	bl ObjShiftSet
	mov r1, #0
	str r0, [r4, #0x190]
	mov r0, #0x80
	str r0, [sp]
	ldr r0, [r4, #0x194]
	mov r3, r1
	mov r2, #2
	bl ObjShiftSet
	mov r1, #0
	str r0, [r4, #0x194]
	mov r0, #0x80
	str r0, [sp]
	ldr r0, [r4, #0x198]
	mov r2, #2
	mov r3, r1
	bl ObjShiftSet
	str r0, [r4, #0x198]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// the player lands the last hit
NONMATCH_FUNC void BossF__Action_FinishingBlow(GameObjectTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(&work->objWork, BossF__State_FinishingBlow);
    work->objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_UPDATE;
    ShakeScreen(SCREENSHAKE_STOP);
    ShakeScreen(SCREENSHAKE_MASSIVE_SHORT);
    work->objWork.userTimer = 0;
    work->objWork.userWork  = 0;
    SetObjSpeed(0);
    StopStageBGM();
    NNS_SndStopSoundAll();
    playerGameStatus.flags &= ~PLAYERGAMESTATUS_FLAG_FREEZE_TIME;
    PlaySfxEx(NULL, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, SND_ZONE_SEQARC_GAME_SE, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TODOME_HIT);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	ldr r1, =BossF__State_FinishingBlow
	mov r4, r0
	str r1, [r4, #0xf4]
	ldr r1, [r4, #0x18]
	mov r0, #0
	orr r1, r1, #2
	str r1, [r4, #0x18]
	ldr r1, [r4, #0x20]
	orr r1, r1, #0x1000
	str r1, [r4, #0x20]
	bl ShakeScreen
	mov r0, #5
	bl ShakeScreen
	mov r0, #0
	str r0, [r4, #0x2c]
	str r0, [r4, #0x28]
	bl SetObjSpeed
	bl StopStageBGM
	bl NNS_SndStopSoundAll
	ldr r1, =playerGameStatus
	mov r2, #0xce
	ldr r3, [r1, #0]
	mov r0, #0
	bic r3, r3, #1
	str r3, [r1]
	sub r1, r2, #0xcf
	stmia sp, {r0, r2}
	mov r2, r1
	mov r3, r1
	bl PlaySfxEx
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// holds the moment, fades to white and lets the stage's event go on
NONMATCH_FUNC void BossF__State_FinishingBlow(GameObjectTask *work)
{
#ifdef NON_MATCHING
    BossFWorker *worker = GetStageTaskWorker(&work->objWork, BossFWorker);

    work->objWork.userWork++;
    if (work->objWork.userWork < 60)
        return;

    if (work->objWork.userWork == 60)
        worker->fadeTask = CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS | DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FLOAT_TO_FX32(0.125));

    if (!IsDrawFadeTaskFinished())
        return;

    work->objWork.userTimer++;
    if (work->objWork.userTimer > 16)
        playerGameStatus.flags |= PLAYERGAMESTATUS_FLAG_CAN_CHANGE_EVENT;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x28]
	ldr r4, [r5, #0x124]
	add r0, r0, #1
	str r0, [r5, #0x28]
	cmp r0, #0x3c
	ldmloia sp!, {r3, r4, r5, pc}
	bne _02170164
	mov r0, #5
	mov r1, #0x200
	bl CreateDrawFadeTask
	str r0, [r4, #0x368]
_02170164:
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r5, #0x2c]
	add r0, r0, #1
	str r0, [r5, #0x2c]
	cmp r0, #0x10
	ldmleia sp!, {r3, r4, r5, pc}
	ldr r0, =playerGameStatus
	ldr r1, [r0, #0]
	orr r1, r1, #4
	str r1, [r0]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// whether a cannon is the one of the left side
NONMATCH_FUNC BOOL BossF__IsLeftPart(GameObjectTask *work)
{
#ifdef NON_MATCHING
    return work->mapObject->left == 0;
#else
    // clang-format off
	ldr r0, [r0, #0x340]
	ldrsb r0, [r0, #6]
	cmp r0, #0
	moveq r0, #1
	movne r0, #0
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bx lr
// clang-format on
#endif
}
