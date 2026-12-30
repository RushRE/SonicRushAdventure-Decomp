#include <stage/player/player.h>
#include <stage/gameObject.h>
#include <game/system/allocator.h>
#include <game/input/padInput.h>
#include <game/object/obj.h>
#include <game/object/objPacket.h>
#include <game/math/mtMath.h>
#include <game/system/system.h>
#include <game/game/gameState.h>
#include <game/audio/spatialAudio.h>
#include <game/object/objectManager.h>
#include <game/graphics/paletteQueue.h>
#include <game/stage/gameSystem.h>
#include <game/stage/mapSys.h>
#include <game/system/sysEvent.h>
#include <stage/core/bgmManager.h>
#include <stage/core/ringManager.h>
#include <stage/core/hud.h>
#include <game/graphics/drawFadeTask.h>
#include <game/graphics/screenShake.h>

// Related Objects
#include <stage/player/starCombo.h>
#include <stage/player/scoreBonus.h>
#include <stage/objects/playerSnowboard.h>
#include <stage/objects/tripleGrindRail.h>
#include <stage/objects/cannon.h>
#include <stage/objects/waterGun.h>

// Effects
#include <stage/effects/buttonPrompt.h>
#include <stage/effects/waterSplash.h>
#include <stage/effects/waterWake.h>
#include <stage/effects/waterGush.h>
#include <stage/effects/waterBubble.h>
#include <stage/effects/brakeDust.h>
#include <stage/effects/spindashDust.h>
#include <stage/effects/flameDust.h>
#include <stage/effects/flameJet.h>
#include <stage/effects/hummingTop.h>
#include <stage/effects/boost.h>
#include <stage/effects/playerTrail.h>
#include <stage/effects/shield.h>
#include <stage/effects/grind.h>
#include <stage/effects/trickSparkle.h>
#include <stage/effects/invincible.h>
#include <stage/effects/snowSmoke.h>
#include <stage/effects/drownAlert.h>
#include <stage/effects/playerIcon.h>
#include <stage/effects/battleAttack.h>

// Gimmick Objects
#include <stage/objects/jumpbox.h>
#include <stage/objects/hoverCrystal.h>
#include <stage/objects/diveStand.h>
#include <stage/objects/slingshot.h>
#include <stage/objects/corkscrewPath.h>
#include <stage/objects/dreamWing.h>
#include <stage/objects/pipe.h>

// --------------------
// INLINE FUNCTIONS
// --------------------

// extra macro for specific cases where the inline function won't match!
#define PlayPlayerSfxEx(seqPlayer, sfx) PlaySfxEx(seqPlayer, AUDIOMANAGER_PLAYERNO_AUTO, AUDIOMANAGER_BANKNO_AUTO, AUDIOMANAGER_PLAYERPRIO_AUTO, SND_ZONE_SEQARC_GAME_SE, sfx)

// --------------------
// FUNCTIONS
// --------------------

void Player__Action_StageStartSnowboard(Player *player)
{
    Player__ChangeAction(player, PLAYER_ACTION_IDLE_SNOWBOARD);
    ChangePlayerSnowboardAction(player, PLAYERSNOWBOARD_ACTION_IDLE);

    player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_IS_FALLING;
    SetTaskState(&player->objWork, Player__State_StageStartSnowboard);
}

void Player__State_StageStartSnowboard(Player *work)
{
    // Empty
}

void Player__Action_Spring(Player *player, fx32 velX, fx32 velY)
{
    Player__Action_GimmickLaunch(player, velX, velY);
    PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_SPRING);
}

void Player__Action_GimmickLaunch(Player *player, fx32 velX, fx32 velY)
{
    if ((player->playerFlag & PLAYER_FLAG_DEATH) == 0)
    {
        Player__InitGimmick(player, TRUE);

        if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
            player->objWork.velocity.x = player->objWork.groundVel;

        Player__Action_LandOnGround(player, FLOAT_DEG_TO_IDX(0.0));
        StageTask__ObjectSpdDirFall(&velX, &velY, player->objWork.fallDir);

        if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) == 0)
            player->cameraJumpPosY = player->objWork.position.y;

        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_IS_FALLING;
        player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
        SetTaskState(&player->objWork, Player__State_Air);

        if (velX != FLOAT_TO_FX32(0.0))
        {
            if ((player->gimmickFlag & PLAYER_GIMMICK_SNOWBOARD) == 0)
            {
                Player__ChangeAction(player, PLAYER_ACTION_AIRFORWARD_01);
            }
            else
            {
                Player__ChangeAction(player, PLAYER_ACTION_AIRFORWARD_SNOWBOARD_01);
                ChangePlayerSnowboardAction(player, PLAYERSNOWBOARD_ACTION_10);
            }

            player->objWork.velocity.x = velX;
            if (player->objWork.velocity.x < 0)
            {
                if (player->objWork.groundVel > 0)
                    player->objWork.groundVel = 0;

                player->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
            }
            else
            {
                if (player->objWork.groundVel < 0)
                    player->objWork.groundVel = 0;

                player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
            }

            player->overSpeedLimitTimer = 64;
        }
        else
        {
            if ((player->gimmickFlag & PLAYER_GIMMICK_SNOWBOARD) == 0)
            {
                Player__ChangeAction(player, PLAYER_ACTION_AIRRISE);
            }
            else
            {
                Player__ChangeAction(player, PLAYER_ACTION_AIRRISE_SNOWBOARD);
                ChangePlayerSnowboardAction(player, PLAYERSNOWBOARD_ACTION_AIRRISE);
            }

            player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            player->objWork.velocity.x = MultiplyFX(player->objWork.groundVel, CosFX(player->objWork.dir.z));
        }

        if (velY)
            player->objWork.velocity.y = velY;
        else
            player->objWork.velocity.y = MultiplyFX(player->objWork.groundVel, SinFX(player->objWork.dir.z));

        ObjRect__SetAttackStat(&player->colliders[1], OBS_RECT_WORK_ATTR_NONE, PLAYER_HITPOWER_VULNERABLE);
        player->playerFlag &= ~(PLAYER_FLAG_DISABLE_TRICK_FINISHER | PLAYER_FLAG_FINISHED_TRICK_COMBO | PLAYER_FLAG_ALLOW_TRICKS | PLAYER_FLAG_USER_FLAG);
        player->playerFlag |= PLAYER_FLAG_ALLOW_TRICKS | PLAYER_FLAG_USER_FLAG;
        player->objWork.userTimer  = 0;
        player->objWork.userWork   = 0;
        player->trickCooldownTimer = 0;

        if ((player->playerFlag & PLAYER_FLAG_IN_WATER) != 0)
        {
            if (!IsBossStage())
                player->objWork.velocity.x = (player->objWork.velocity.x >> 1) + (player->objWork.velocity.x >> 2);

            if (!IsBossStage())
                player->objWork.velocity.y = (player->objWork.velocity.y >> 1) + (player->objWork.velocity.y >> 2);

            CreateEffectWaterBubbleForPlayer(player, FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), mapCamera.camera[player->cameraID].waterLevel);
        }
    }
}

void Player__Gimmick_201B418(Player *player, fx32 velX, fx32 velY, BOOL allowTricks)
{
    if ((player->playerFlag & PLAYER_FLAG_DEATH) != 0)
        return;

    Player__InitPhysics(player);
    Player__InitGimmick(player, allowTricks);
    if ((player->gimmickFlag & PLAYER_GIMMICK_SNOWBOARD) == 0)
    {
        Player__ChangeAction(player, PLAYER_ACTION_HOMING_ATTACK);
        player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    }
    else
    {
        Player__ChangeAction(player, PLAYER_ACTION_JUMP_SNOWBOARD_01);
        ChangePlayerSnowboardAction(player, PLAYERSNOWBOARD_ACTION_JUMP_01);
    }

    player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_IS_FALLING;
    player->objWork.velocity.x = velX;
    player->objWork.velocity.y = velY;
    ObjRect__SetAttackStat(&player->colliders[1], OBS_RECT_WORK_ATTR_NORMAL, PLAYER_HITPOWER_NORMAL);
    player->playerFlag &= ~(PLAYER_FLAG_DISABLE_TRICK_FINISHER | PLAYER_FLAG_FINISHED_TRICK_COMBO | PLAYER_FLAG_ALLOW_TRICKS | PLAYER_FLAG_USER_FLAG);
    player->playerFlag |= PLAYER_FLAG_ALLOW_TRICKS | PLAYER_FLAG_USER_FLAG;
    player->objWork.userTimer  = 0;
    player->objWork.userWork   = 0;
    player->trickCooldownTimer = 0;

    if (!allowTricks)
    {
        player->playerFlag &= ~PLAYER_FLAG_ALLOW_TRICKS;
        player->starComboCount = 0;
    }

    SetTaskState(&player->objWork, Player__State_Air);
}

void Player__Action_FollowParent(Player *player, GameObjectTask *other, fx32 offsetX, fx32 offsetY, fx32 offsetZ)
{
    if (player->gimmickObj != other)
    {
        Player__InitPhysics(player);
        Player__InitGimmick(player, FALSE);

        player->gimmickObj = other;
        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
        player->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES);
        player->objWork.displayFlag &= ~DISPLAY_FLAG_ROTATE_CAMERA_DIR;
        player->objWork.userFlag = PLAYER_CHILDFLAG_NONE;
        player->playerFlag &= ~(PLAYER_FLAG_DISABLE_TRICK_FINISHER | PLAYER_FLAG_FINISHED_TRICK_COMBO | PLAYER_FLAG_ALLOW_TRICKS | PLAYER_FLAG_USER_FLAG);
        player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN;
        player->objWork.velocity.x            = FLOAT_TO_FX32(0.0);
        player->objWork.velocity.y            = FLOAT_TO_FX32(0.0);
        player->objWork.groundVel             = FLOAT_TO_FX32(0.0);
        player->objWork.userWork              = 0;
        player->objWork.userTimer             = 0;
        player->gimmick.followParent.offset.x = offsetX;
        player->gimmick.followParent.offset.y = offsetY;
        player->gimmick.followParent.offset.z = offsetZ;

        SetTaskState(&player->objWork, Player__State_FollowParent);
    }
}

void Player__State_FollowParent(Player *work)
{
    GameObjectTask *gimmickObj = work->gimmickObj;

    if (gimmickObj != NULL)
    {
        work->objWork.prevPosition.x = work->objWork.position.x;
        work->objWork.prevPosition.y = work->objWork.position.y;
        work->objWork.prevPosition.z = work->objWork.position.z;

        if ((work->playerFlag & (PLAYER_FLAG_FINISHED_TRICK_COMBO | PLAYER_FLAG_ALLOW_TRICKS | PLAYER_FLAG_USER_FLAG)) != 0)
        {
            FXMatrix33 matDirection;
            FXMatrix33 matTemp;

            MTX_Identity33(matDirection.nnMtx);

            if ((work->playerFlag & PLAYER_FLAG_DISABLE_TRICK_FINISHER) != 0)
            {
                MTX_RotZ33(matDirection.nnMtx, SinFX(gimmickObj->objWork.dir.z), CosFX(gimmickObj->objWork.dir.z));
                work->objWork.dir.z = gimmickObj->objWork.dir.z;
            }

            if ((work->playerFlag & PLAYER_FLAG_USER_FLAG) != 0)
            {
                MTX_RotX33(matTemp.nnMtx, SinFX(gimmickObj->objWork.dir.x), CosFX(gimmickObj->objWork.dir.x));
                work->objWork.dir.x = gimmickObj->objWork.dir.x;
                MTX_Concat33(matDirection.nnMtx, matTemp.nnMtx, matDirection.nnMtx);
            }

            if ((work->playerFlag & PLAYER_FLAG_ALLOW_TRICKS) != 0)
            {
                MTX_RotY33(matTemp.nnMtx, SinFX((s32)(u16)-gimmickObj->objWork.dir.y), CosFX((s32)(u16)-gimmickObj->objWork.dir.y));
                work->objWork.dir.y = gimmickObj->objWork.dir.y;
                MTX_Concat33(matDirection.nnMtx, matTemp.nnMtx, matDirection.nnMtx);
            }

            if ((work->playerFlag & PLAYER_FLAG_FINISHED_TRICK_COMBO) != 0)
            {
                MTX_RotZ33(matTemp.nnMtx, SinFX(gimmickObj->objWork.dir.z), CosFX(gimmickObj->objWork.dir.z));
                work->objWork.dir.z = gimmickObj->objWork.dir.z;
                MTX_Concat33(matDirection.nnMtx, matTemp.nnMtx, matDirection.nnMtx);
            }

            VecFx32 offset;
            VEC_Set(&offset, work->gimmick.followParent.offset.x, work->gimmick.followParent.offset.y, work->gimmick.followParent.offset.z);
            MTX_MultVec33(&offset, matDirection.nnMtx, &offset);

            if ((work->objWork.userFlag & PLAYER_CHILDFLAG_FOLLOW_PREV_POS) != 0)
            {
                VEC_Set(&work->objWork.position, gimmickObj->objWork.prevPosition.x + offset.x, gimmickObj->objWork.prevPosition.y + offset.y,
                        gimmickObj->objWork.prevPosition.z + offset.z);
            }
            else
            {
                VEC_Set(&work->objWork.position, gimmickObj->objWork.position.x + offset.x, gimmickObj->objWork.position.y + offset.y, gimmickObj->objWork.position.z + offset.z);
            }
        }
        else if ((work->objWork.userFlag & PLAYER_CHILDFLAG_FOLLOW_PREV_POS) != 0)
        {
            work->objWork.position.x = gimmickObj->objWork.prevPosition.x + work->gimmick.followParent.offset.x;
            work->objWork.position.y = gimmickObj->objWork.prevPosition.y + work->gimmick.followParent.offset.y;
            work->objWork.position.z = gimmickObj->objWork.prevPosition.z;
        }
        else
        {
            work->objWork.position.x = gimmickObj->objWork.position.x + work->gimmick.followParent.offset.x;
            work->objWork.position.y = gimmickObj->objWork.position.y + work->gimmick.followParent.offset.y;
            work->objWork.position.z = gimmickObj->objWork.position.z;
        }

        work->objWork.move.x = work->objWork.position.x - work->objWork.prevPosition.x;
        work->objWork.move.y = work->objWork.position.y - work->objWork.prevPosition.y;
        work->objWork.move.z = work->objWork.position.z - work->objWork.prevPosition.z;

        if ((work->objWork.userFlag & PLAYER_CHILDFLAG_INHERIT_SHAKE_TIMER) != 0 && gimmickObj->objWork.shakeTimer != FLOAT_TO_FX32(0.0))
            work->objWork.shakeTimer = gimmickObj->objWork.shakeTimer + FLOAT_TO_FX32(1.0);

        if ((gimmickObj->objWork.userFlag & PLAYER_PARENTFLAG_RELEASE_WITH_VELOCITY) != 0)
        {
            work->objWork.velocity.x = gimmickObj->objWork.velocity.x;
            work->objWork.velocity.y = gimmickObj->objWork.velocity.y;
            work->gimmickObj         = NULL;
        }
        else if ((gimmickObj->objWork.userFlag & PLAYER_PARENTFLAG_RELEASE_WITH_GROUNDVEL) != 0)
        {
            work->objWork.velocity.x = gimmickObj->objWork.groundVel;
            work->gimmickObj         = NULL;
        }

        if ((gimmickObj->objWork.userFlag & PLAYER_PARENTFLAG_RELEASE_WITH_MOVE) != 0)
        {
            work->objWork.velocity.x = work->objWork.move.x;
            work->objWork.velocity.y = work->objWork.move.y;
            work->gimmickObj         = NULL;
        }
    }

    if (work->gimmickObj == NULL || ((work->objWork.userFlag & PLAYER_CHILDFLAG_CAN_JUMP) != 0 && (work->inputKeyPress & PLAYER_INPUT_JUMP) != 0))
    {
        work->gimmickObj = NULL;

        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT)
                                  | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES;
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES;
        work->objWork.displayFlag |= DISPLAY_FLAG_ROTATE_CAMERA_DIR;
        work->playerFlag &= ~(PLAYER_FLAG_DISABLE_CAMERA_OFFSET | PLAYER_FLAG_DISABLE_TENSION_DRAIN);
        work->gimmickFlag &= ~(PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_XY | PLAYER_GIMMICK_HIDE_SUPERBOOST);

        work->gimmickCamOffsetX = work->gimmickCamOffsetY = 0;
        work->objWork.dir.x = work->objWork.dir.y = work->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);

        StopPlayerSfx(work, PLAYER_SEQPLAYER_COMMON);

        u32 flag = work->objWork.userFlag;
        if ((flag & PLAYER_CHILDFLAG_CAN_JUMP) != 0 && (work->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
        {
            work->actionJump(work);
        }
        else if ((flag & PLAYER_CHILDFLAG_FORCE_JUMP_ACTION) != 0)
        {
            fx32 velX = work->objWork.velocity.x;
            fx32 velY = work->objWork.velocity.y;
            work->actionJump(work);
            work->objWork.velocity.x = velX;
            work->objWork.velocity.y = velY;
        }
        else if ((flag & PLAYER_CHILDFLAG_FORCE_LAUNCH_ACTION) != 0)
        {
            Player__Action_GimmickLaunch(work, work->objWork.velocity.x, work->objWork.velocity.y);

            if ((flag & PLAYER_CHILDFLAG_FINISH_TRICK_COMBO) != 0)
                work->playerFlag |= PLAYER_FLAG_FINISHED_TRICK_COMBO;

            if ((flag & PLAYER_CHILDFLAG_DISABLE_TRICK_FINISHER) != 0)
                work->playerFlag |= PLAYER_FLAG_DISABLE_TRICK_FINISHER;
        }
        else
        {
            Player__Action_LandOnGround(work, FLOAT_DEG_TO_IDX(0.0));
            work->actionGroundIdle(work);
        }
    }
}

void Player__Action_DashRing(Player *player, fx32 x, fx32 y, fx32 velX, fx32 velY)
{
    player->gimmickFlag &= ~(PLAYER_GIMMICK_SNAP_CAM_FOCUS_TO_GIMMICK_X | PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_X);
    player->gimmickFlag &= ~(PLAYER_GIMMICK_SNAP_CAM_FOCUS_TO_GIMMICK_Y | PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_Y);

    MapSys__Func_20091D0(player->cameraID);
    MapSys__Func_20091F0(player->cameraID);
    player->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);

    if (x != FLOAT_TO_FX32(0.0))
        player->objWork.position.x = x;

    if (y != FLOAT_TO_FX32(0.0))
        player->objWork.position.y = y;

    Player__Action_JumpDashLaunch(player, velX, velY);

    if (velX == FLOAT_TO_FX32(0.0))
        player->objWork.velocity.x = FLOAT_TO_FX32(0.0);

    player->overSpeedLimitTimer = 30;
    player->objWork.userTimer   = 30;
    player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
}

void Player__Action_JumpDashLaunch(Player *player, fx32 velX, fx32 velY)
{
    Player__InitGimmick(player, TRUE);

    if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
        player->objWork.velocity.x = player->objWork.groundVel;

    Player__Action_LandOnGround(player, FLOAT_DEG_TO_IDX(0.0));
    StageTask__ObjectSpdDirFall(&velX, &velY, player->objWork.fallDir);

    if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) == 0)
        player->cameraJumpPosY = player->objWork.position.y;

    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
    player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;

    SetTaskState(&player->objWork, Player__State_Air);

    if (velX != FLOAT_TO_FX32(0.0))
    {
        if ((player->gimmickFlag & PLAYER_GIMMICK_SNOWBOARD) == 0)
        {
            Player__ChangeAction(player, PLAYER_ACTION_JUMPDASH_01);
        }
        else
        {
            Player__ChangeAction(player, PLAYER_ACTION_JUMPDASH_SNOWBOARD_01);
            ChangePlayerSnowboardAction(player, PLAYERSNOWBOARD_ACTION_RAINBOWDASHRING);
        }
        player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

        player->objWork.velocity.x = velX;
        if (player->objWork.velocity.x < FLOAT_TO_FX32(0.0))
        {
            if (player->objWork.groundVel > FLOAT_TO_FX32(0.0))
                player->objWork.groundVel = FLOAT_TO_FX32(0.0);

            player->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
        }
        else
        {
            if (player->objWork.groundVel < FLOAT_TO_FX32(0.0))
                player->objWork.groundVel = FLOAT_TO_FX32(0.0);

            player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
        }
    }
    else
    {
        if ((player->gimmickFlag & PLAYER_GIMMICK_SNOWBOARD) == 0)
        {
            Player__ChangeAction(player, PLAYER_ACTION_AIRRISE);
        }
        else
        {
            Player__ChangeAction(player, PLAYER_ACTION_AIRRISE_SNOWBOARD);
            ChangePlayerSnowboardAction(player, PLAYERSNOWBOARD_ACTION_AIRRISE);
        }

        player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
        player->objWork.velocity.x = MultiplyFX(player->objWork.groundVel, CosFX(player->objWork.dir.z));
    }

    if (velY != FLOAT_TO_FX32(0.0))
        player->objWork.velocity.y = velY;
    else
        player->objWork.velocity.y = MultiplyFX(player->objWork.groundVel, SinFX(player->objWork.dir.z));

    ObjRect__SetAttackStat(&player->colliders[1], OBS_RECT_WORK_ATTR_NONE, PLAYER_HITPOWER_VULNERABLE);
    player->playerFlag &= ~(PLAYER_FLAG_DISABLE_TRICK_FINISHER | PLAYER_FLAG_FINISHED_TRICK_COMBO | PLAYER_FLAG_ALLOW_TRICKS | PLAYER_FLAG_USER_FLAG);
    player->playerFlag |= PLAYER_FLAG_ALLOW_TRICKS | PLAYER_FLAG_USER_FLAG;
    player->overSpeedLimitTimer = 48;
    player->objWork.userTimer   = 0;
    player->objWork.userWork    = 0;
    player->trickCooldownTimer  = 0;

    if ((player->playerFlag & PLAYER_FLAG_IN_WATER) != 0)
    {
        if (!IsBossStage())
            player->objWork.velocity.x = (player->objWork.velocity.x >> 1) + (player->objWork.velocity.x >> 2);

        if (!IsBossStage())
            player->objWork.velocity.y = (player->objWork.velocity.y >> 1) + (player->objWork.velocity.y >> 2);

        CreateEffectWaterBubbleForPlayer(player, 0, 0, mapCamera.camera[player->cameraID].waterLevel);
    }
}

void Player__Action_SpringboardLaunch(Player *player, fx32 velX, fx32 velY)
{
    StageTask__ObjectSpdDirFall(&velX, &velY, player->objWork.fallDir);
    Player__Action_JumpDashLaunch(player, velX, velY);

    PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_JUMP_STAND);
}

u16 Player__CheckOnCorkscrewPath(Player *player)
{
    if (StageTaskStateMatches(&player->objWork, Player__State_CorkscrewPath))
        return TRUE;
    else
        return FALSE;
}

void Player__Action_CorkscrewPath(Player *player, fx32 x, fx32 y, s32 flags, u16 verticalPathType)
{
    if (!Player__CheckOnCorkscrewPath(player))
    {
        u8 prevGrindID  = player->grindID;
        player->grindID = PLAYER_GRIND_NONE;
        Player__InitGimmick(player, FALSE);
        player->grindID = prevGrindID;

        s32 pathType = (flags >> CORKSCREWPATH_OBJFLAG_TYPE_SHIFT);
        if ((player->gimmickFlag & PLAYER_GIMMICK_SNOWBOARD) == 0)
        {
            if (pathType != CORKSCREWPATH_TYPE_HORIZONTAL_RAIL && player->actionState != PLAYER_ACTION_ROLL)
            {
                Player__HandleStartWalkAnimation(player);
            }
        }
        else
        {
            if (pathType != CORKSCREWPATH_TYPE_HORIZONTAL_RAIL && player->actionState != PLAYER_ACTION_WALK_SNOWBOARD)
            {
                Player__ChangeAction(player, PLAYER_ACTION_WALK_SNOWBOARD);
                ChangePlayerSnowboardAction(player, PLAYERSNOWBOARD_ACTION_WALK);
            }
        }

        player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_IS_FALLING;
        player->playerFlag &= ~(PLAYER_FLAG_ALLOW_TRICKS | PLAYER_FLAG_USER_FLAG);

        player->gimmick.corkscrewPath.x        = x;
        player->gimmick.corkscrewPath.y        = y;
        player->gimmick.corkscrewPath.pathType = pathType;
        player->gimmick.corkscrewPath.type     = verticalPathType;
        player->objWork.userWork               = flags & CORKSCREWPATH_OBJFLAG_FLAG_MASK;
        player->objWork.userTimer              = 0;

        if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_LEFTWARDS) != 0)
        {
            if (player->gimmick.corkscrewPath.x > player->objWork.position.x)
            {
                player->objWork.userTimer = player->gimmick.corkscrewPath.x - player->objWork.position.x;
            }
        }
        else
        {
            if (player->gimmick.corkscrewPath.x < player->objWork.position.x)
            {
                player->objWork.userTimer = player->objWork.position.x - player->gimmick.corkscrewPath.x;
            }
        }

        player->gimmick.corkscrewPath.y -= FX32_FROM_WHOLE(player->objWork.hitboxRect.bottom);

        if (player->gimmick.corkscrewPath.pathType == CORKSCREWPATH_TYPE_VERTICAL)
        {
            if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_UPWARDS) == 0)
                player->gimmick.corkscrewPath.y -= FLOAT_TO_FX32(4.0);
        }
        else
        {
            player->objWork.userWork |= CORKSCREWPATH_OBJFLAG_UPWARDS;
        }

        SetTaskState(&player->objWork, Player__State_CorkscrewPath);
        player->trickCooldownTimer = 16;
    }
}

void Player__State_CorkscrewPath(Player *work)
{
    if (work->gimmick.corkscrewPath.pathType != CORKSCREWPATH_TYPE_HORIZONTAL_RAIL)
    {
        if (MATH_ABS(work->objWork.groundVel) < work->spdThresholdJog && Player__HandleFallOffSurface(work))
        {
            work->objWork.dir.x = work->objWork.dir.y = work->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
            work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
            Player__Action_Launch(work);
            return;
        }
    }

    if ((work->inputKeyPress & PAD_BUTTON_A) != 0 && work->actionJump != NULL)
    {
        if (work->gimmick.corkscrewPath.pathType == CORKSCREWPATH_TYPE_HORIZONTAL_RAIL)
            work->objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;

        work->objWork.dir.x = work->objWork.dir.y = work->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
        work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
        work->actionJump(work);
        return;
    }

    if (work->trickCooldownTimer != 0)
    {
        work->trickCooldownTimer--;
    }
    else
    {
        if ((work->objWork.userWork & CORKSCREWPATH_OBJFLAG_UPWARDS) != 0)
            work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_IS_FALLING;

        if ((work->objWork.moveFlag & (STAGE_TASK_MOVE_FLAG_TOUCHING_RWALL | STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL | STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR)) != 0)
        {
            work->objWork.dir.x = work->objWork.dir.y = work->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);

            work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
            if (work->gimmick.corkscrewPath.pathType == CORKSCREWPATH_TYPE_VERTICAL && ((work->objWork.userWork >> 2) & 1) == 0)
            {
                work->objWork.groundVel = -work->objWork.groundVel;
                work->objWork.displayFlag ^= DISPLAY_FLAG_FLIP_X;
            }

            work->objWork.velocity.x = work->objWork.groundVel;
            Player__Action_LandOnGround(work, 0);

            if (work->gimmick.corkscrewPath.pathType == CORKSCREWPATH_TYPE_HORIZONTAL_RAIL)
                Player__Action_Grind(work);
            else
                work->actionGroundIdle(work);

            return;
        }
    }

    if (work->gimmick.corkscrewPath.pathType != CORKSCREWPATH_TYPE_HORIZONTAL_RAIL)
    {
        if ((work->gimmickFlag & PLAYER_GIMMICK_SNOWBOARD) == 0)
        {
            Player__SetAnimSpeedFromVelocity(work, work->objWork.groundVel);
            if (work->actionState != PLAYER_ACTION_ROLL)
                Player__HandleActiveWalkAnimation(work);
        }
        Player__HandleGroundMovement(work);
    }

    switch (work->gimmick.corkscrewPath.pathType)
    {
        case CORKSCREWPATH_TYPE_HORIZONTAL:
        default:
            Player__HandleCorkscrewPathH(work, FLOAT_TO_FX32(373.61328125), 288, 38);
            break;

        case CORKSCREWPATH_TYPE_VERTICAL:
            if (work->gimmick.corkscrewPath.type == CORKSCREWVERTICALPATH_TYPE_RUSH_LEAF_STORM_2)
                Player__HandleCorkscrewPathV(work, FLOAT_TO_FX32(542.3203125), 84, 128, FLOAT_TO_FX32(131.9375), 128, 32);
            else
                Player__HandleCorkscrewPathV(work, FLOAT_TO_FX32(316.01171875), 40, 192, FLOAT_TO_FX32(80.0), 64, 50);
            break;

        case CORKSCREWPATH_TYPE_HORIZONTAL_RAIL:
            Player__HandleCorkscrewPathH(work, FLOAT_TO_FX32(317.61328125), 256, 30);
            break;
    }
}

void Player__HandleCorkscrewPathH(Player *player, fx32 singleLoopLogicalPathLength, s32 horizontalSizeOneLoop, s16 verticalHalfPixelsLoop)
{
    fx32 cos;

    fx32 totalDistanceRan = player->objWork.userTimer += MATH_ABS(player->objWork.groundVel);

    s8 currentLoopIndex               = totalDistanceRan / singleLoopLogicalPathLength;
    fx32 distanceRanWithinCurrentLoop = totalDistanceRan - (singleLoopLogicalPathLength * currentLoopIndex);
    fx32 progressWithinLoop           = ((distanceRanWithinCurrentLoop << 8) / singleLoopLogicalPathLength) << 4;
    s32 dirX                          = (u16)(progressWithinLoop << 4);

    player->objWork.dir.x = dirX;
    if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_LEFTWARDS) != 0)
        player->objWork.dir.x = -player->objWork.dir.x;

    if (player->objWork.dir.x < FLOAT_DEG_TO_IDX(90.0))
    {
        player->objWork.dir.z = player->objWork.dir.x;
    }
    else if (player->objWork.dir.x < FLOAT_DEG_TO_IDX(180.0))
    {
        player->objWork.dir.z = FLOAT_DEG_TO_IDX(180.0) - player->objWork.dir.x;
    }
    else
    {
        if (player->objWork.dir.x < FLOAT_DEG_TO_IDX(270.0))
            player->objWork.dir.z = player->objWork.dir.x - FLOAT_DEG_TO_IDX(180.0);
        else
            player->objWork.dir.z = FLOAT_DEG_TO_IDX(360.0) - player->objWork.dir.x;
    }

    player->objWork.dir.z >>= 1;
    if (player->objWork.dir.x < FLOAT_DEG_TO_IDX(180.0))
        player->objWork.dir.z = -player->objWork.dir.z;
    player->objWork.dir.x = -player->objWork.dir.x;

    cos = CosFX(dirX);
    verticalHalfPixelsLoop -= player->objWork.hitboxRect.bottom;
    if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_UPWARDS) != 0)
        verticalHalfPixelsLoop = -verticalHalfPixelsLoop;

    player->objWork.prevPosition.x = player->objWork.position.x;
    player->objWork.prevPosition.y = player->objWork.position.y;
    if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_LEFTWARDS) != 0)
        player->objWork.position.x = player->gimmick.corkscrewPath.x - FX32_FROM_WHOLE(currentLoopIndex * horizontalSizeOneLoop) - (horizontalSizeOneLoop * progressWithinLoop);
    else
        player->objWork.position.x = player->gimmick.corkscrewPath.x + FX32_FROM_WHOLE(currentLoopIndex * horizontalSizeOneLoop) + (horizontalSizeOneLoop * progressWithinLoop);

    player->objWork.position.y = player->gimmick.corkscrewPath.y + FX32_FROM_WHOLE(verticalHalfPixelsLoop) - (cos * verticalHalfPixelsLoop);

    player->objWork.move.x = player->objWork.position.x - player->objWork.prevPosition.x;
    player->objWork.move.y = player->objWork.position.y - player->objWork.prevPosition.y;
}

void Player__HandleCorkscrewPathV(Player *player, fx32 singleLoopPathLength, s16 horizontalHalfSizeLoop, s16 verticalSizeLoop, fx32 distanceToRunStraight,
                                  s16 runningStraightLineWidth, s16 runningStraightLineHeight)
{
    // In this function, a "subpath" is either a straight line at either end of the corkscrew subpath, or a single half-loop.
    // lastSubpathID (the ID of the exit straight line) is one plus the number of times
    // the player will rotate 180° around Y (or one plus the count of half-loops)
    // It is also the count of alternating directions the player will take when fully traversing the path,
    // from the camera's POV (e.g.: down-right, then down-left, then down-right again, then down-left again, etc.)
    s8 lastSubpathID          = player->objWork.userWork >> 2;
    s32 totalDistanceRan      = player->objWork.userTimer + MATH_ABS(player->objWork.groundVel);
    player->objWork.userTimer = totalDistanceRan;
    if (MATH_ABS(totalDistanceRan) >= distanceToRunStraight)
    {
        // Player is past the first straight line of running, so either in the main looping, or in the second exit straight line.
        if ((player->playerFlag & PLAYER_FLAG_USER_FLAG) == 0)
        {
            player->playerFlag |= PLAYER_FLAG_USER_FLAG;
            if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_LEFTWARDS) != 0)
                player->gimmick.corkscrewPath.x -= FX32_FROM_WHOLE((runningStraightLineWidth - horizontalHalfSizeLoop) + player->objWork.hitboxRect.bottom);
            else
                player->gimmick.corkscrewPath.x += FX32_FROM_WHOLE((runningStraightLineWidth - horizontalHalfSizeLoop) + player->objWork.hitboxRect.bottom);
            if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_UPWARDS) != 0)
                player->gimmick.corkscrewPath.y += FX32_FROM_WHOLE((verticalSizeLoop >> 2) - runningStraightLineHeight);
            else
                player->gimmick.corkscrewPath.y -= FX32_FROM_WHOLE((verticalSizeLoop >> 2) - runningStraightLineHeight);
            if (((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_UPWARDS) != 0) || (lastSubpathID & 1))
                player->objWork.dir.x = FLOAT_DEG_TO_IDX(270.0);
            else
                player->objWork.dir.x = FLOAT_DEG_TO_IDX(90.0);
        }
        s32 quarterLoopPathLength                  = singleLoopPathLength >> 2;
        s32 distanceRanPastFirstLine               = player->objWork.userTimer - distanceToRunStraight;
        s32 distanceRanPastFirstLinePlusQuarter    = distanceRanPastFirstLine + quarterLoopPathLength;
        s32 absDistanceRanPastFirstLinePlusQuarter = MATH_ABS(distanceRanPastFirstLinePlusQuarter);
        s32 halfLoopPathLength                     = singleLoopPathLength >> 1;
        s8 currentHalfLoopSubpathID                = FX_DivS32(absDistanceRanPastFirstLinePlusQuarter + quarterLoopPathLength, halfLoopPathLength);
        if (currentHalfLoopSubpathID >= lastSubpathID)
        {
            // Phase 3: Straight line again after the loops, an exit to progressively adjust the X rotation back to normal, Y rotation stays fixed.
            if (((player->playerFlag & PLAYER_FLAG_ALLOW_TRICKS) == 0))
            {
                player->playerFlag |= PLAYER_FLAG_ALLOW_TRICKS;
                if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_LEFTWARDS) != 0)
                    player->gimmick.corkscrewPath.x -= FX32_FROM_WHOLE(horizontalHalfSizeLoop - player->objWork.hitboxRect.bottom);
                else
                    player->gimmick.corkscrewPath.x += FX32_FROM_WHOLE(horizontalHalfSizeLoop - player->objWork.hitboxRect.bottom);
                if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_UPWARDS) != 0)
                    player->gimmick.corkscrewPath.y -= FX32_FROM_WHOLE(((currentHalfLoopSubpathID - 1) * (verticalSizeLoop >> 1)) + (verticalSizeLoop >> 2));
                else
                    player->gimmick.corkscrewPath.y += FX32_FROM_WHOLE(((currentHalfLoopSubpathID - 1) * (verticalSizeLoop >> 1)) + (verticalSizeLoop >> 2));
            }

            s32 lengthBeforeExitLine = halfLoopPathLength * lastSubpathID;
            // This would be simpler as "distanceRanPastFirstLine - lengthBeforeExitLine", but it would not match
            s32 distanceRanInStraightLine = distanceRanPastFirstLinePlusQuarter - lengthBeforeExitLine + quarterLoopPathLength;
            s32 progressInStraightLine    = FX_DivS32(distanceRanInStraightLine << 8, distanceToRunStraight) << 4;
            s32 res01                     = FX_MulInline(progressInStraightLine, FLOAT_TO_FX32(4.0));
            u16 dirX                      = res01 + FLOAT_DEG_TO_IDX(270.0);
            if (((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_UPWARDS) == 0) && ((lastSubpathID & 1) == 0))
                dirX = -dirX;
            player->objWork.dir.x = dirX;
            if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_UPWARDS) != 0)
                runningStraightLineHeight = -runningStraightLineHeight;
            if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_LEFTWARDS) != 0)
                runningStraightLineWidth = -runningStraightLineWidth;
            if ((lastSubpathID & 1) == 0)
                runningStraightLineWidth = -runningStraightLineWidth;
            player->objWork.prevPosition.x = player->objWork.position.x;
            player->objWork.prevPosition.y = player->objWork.position.y;
            player->objWork.position.x     = (runningStraightLineWidth * progressInStraightLine) + player->gimmick.corkscrewPath.x;
            player->objWork.position.y     = (runningStraightLineHeight * progressInStraightLine) + player->gimmick.corkscrewPath.y;
            player->objWork.move.x         = player->objWork.position.x - player->objWork.prevPosition.x;
            player->objWork.move.y         = player->objWork.position.y - player->objWork.prevPosition.y;
            return;
        }
        else
        { // currentHalfLoopSubpathID < lastSubpathID
            // Phase 2: Actual corkscrew looping pattern around the Y axis.
            s8 countLoopsRan          = FX_DivS32(distanceRanPastFirstLinePlusQuarter, singleLoopPathLength);
            s32 distanceRanWithinLoop = distanceRanPastFirstLinePlusQuarter - (singleLoopPathLength * countLoopsRan);
            fx32 progressWithinLoop   = FX_Div(distanceRanWithinLoop, singleLoopPathLength);
            u32 res24                 = (u16)(progressWithinLoop << 4);
            player->objWork.dir.y     = (res24 + FLOAT_DEG_TO_IDX(270.0)) & 0xFF00;
            if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_LEFTWARDS) != 0)
                player->objWork.dir.y = -player->objWork.dir.y;
            if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_UPWARDS) == 0 && (lastSubpathID & 1) == 0)
                player->objWork.dir.y = -player->objWork.dir.y;
            fx32 cos = CosFX(res24);
            horizontalHalfSizeLoop -= player->objWork.hitboxRect.bottom;
            if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_UPWARDS) != 0)
                verticalSizeLoop = -verticalSizeLoop;

            player->objWork.prevPosition.x = player->objWork.position.x;
            player->objWork.prevPosition.y = player->objWork.position.y;
            if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_LEFTWARDS) != 0)
                player->objWork.position.x = player->gimmick.corkscrewPath.x - FX32_FROM_WHOLE(horizontalHalfSizeLoop) + (cos * horizontalHalfSizeLoop);
            else
                player->objWork.position.x = player->gimmick.corkscrewPath.x + FX32_FROM_WHOLE(horizontalHalfSizeLoop) - (cos * horizontalHalfSizeLoop);
            player->objWork.position.y = player->gimmick.corkscrewPath.y + FX32_FROM_WHOLE(countLoopsRan * verticalSizeLoop) + (verticalSizeLoop * progressWithinLoop);
            player->objWork.move.x     = player->objWork.position.x - player->objWork.prevPosition.x;
            player->objWork.move.y     = player->objWork.position.y - player->objWork.prevPosition.y;
            return;
        }
    }
    else
    { // MATH_ABS(totalDistanceRan) < distanceToRunStraight
        // Phase 1: Before the actual corkscrew part, the player runs in a straight line (subpath ID 0) for a short time, Y rotation stays fixed
        fx32 progressInStraightLine = FX_DivS32(totalDistanceRan << 8, distanceToRunStraight) << 4;
        u16 dirX                    = FX_MulInline(progressInStraightLine, FLOAT_TO_FX32(4.0));
        if (((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_UPWARDS) != 0) || ((lastSubpathID & 1) != 0))
            dirX = FLOAT_DEG_TO_IDX(360.0) - dirX;
        player->objWork.dir.x = dirX;
        if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_UPWARDS) != 0)
            runningStraightLineHeight = -runningStraightLineHeight;
        if ((player->objWork.userWork & CORKSCREWPATH_OBJFLAG_LEFTWARDS) != 0)
            runningStraightLineWidth = -runningStraightLineWidth;
        player->objWork.prevPosition.x = player->objWork.position.x;
        player->objWork.prevPosition.y = player->objWork.position.y;
        player->objWork.position.x     = player->gimmick.corkscrewPath.x + (runningStraightLineWidth * progressInStraightLine);
        player->objWork.position.y     = player->gimmick.corkscrewPath.y + (runningStraightLineHeight * progressInStraightLine);
        player->objWork.move.x         = player->objWork.position.x - player->objWork.prevPosition.x;
        player->objWork.move.y         = player->objWork.position.y - player->objWork.prevPosition.y;
    }
}

void Player__Action_PipeEnter(Player *player, GameObjectTask *other, u16 angle, s32 timer)
{
    static const enum SND_ZONE_SEQARC_GAME_SE sfxJump[CHARACTER_COUNT] = {
        [CHARACTER_SONIC] = SND_ZONE_SEQARC_GAME_SE_SEQ_SE_SPIN, [CHARACTER_BLAZE] = SND_ZONE_SEQARC_GAME_SE_SEQ_SE_BURST
    };

    if (player->gimmickObj != other)
    {
        Player__InitPhysics(player);
        Player__InitGimmick(player, FALSE);

        player->gimmickObj = other;
        Player__ChangeAction(player, PLAYER_ACTION_ROLL);
        player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
        SetTaskState(&player->objWork, Player__State_PipeTravel);

        player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SPEED_LOSS_ON_IMPACT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT
                                    | STAGE_TASK_MOVE_FLAG_IS_FALLING;
        player->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_USE_SLOPE_ACCELERATION | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_IDLE_ACCELERATION);
        player->playerFlag &= ~PLAYER_FLAG_USER_FLAG;
        player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN;
        player->gimmickFlag |= PLAYER_GIMMICK_HIDE_SUPERBOOST;
        player->objWork.groundVel                            = FLOAT_TO_FX32(0.0);
        player->objWork.velocity.x                           = FLOAT_TO_FX32(0.0);
        player->objWork.velocity.y                           = FLOAT_TO_FX32(0.0);
        player->objWork.dir.z                                = FLOAT_DEG_TO_IDX(0.0);
        player->objWork.userWork                             = 0;
        player->objWork.userTimer                            = timer;
        player->gimmick.pipe.angle                           = angle;
        player->gimmick.pipe.startX                          = player->objWork.position.x;
        player->gimmick.pipe.startY                          = player->objWork.position.y;
        player->colliders[GAMEOBJECT_COLLIDER_WEAK].defPower = PLAYER_DEFPOWER_INVINCIBLE;
        player->blinkTimer                                   = 0;
        player->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

        PlayPlayerSfxEx(&player->seqPlayers[PLAYER_SEQPLAYER_COMMON], sfxJump[player->characterID]);
    }
}

void Player__State_PipeTravel(Player *work)
{
    work->colliders[GAMEOBJECT_COLLIDER_WEAK].defPower = PLAYER_DEFPOWER_INVINCIBLE;

    switch (work->objWork.userWork)
    {
        case 0:
            if (work->gimmickObj != NULL)
            {
                work->objWork.prevPosition.x = work->objWork.position.x;
                work->objWork.prevPosition.y = work->objWork.position.y;

                if (work->gimmick.pipe.angle == FLOAT_DEG_TO_IDX(0.0) || work->gimmick.pipe.angle == FLOAT_DEG_TO_IDX(180.0))
                {
                    work->objWork.position.y =
                        ObjDiffSet(work->objWork.position.y, work->gimmickObj->objWork.position.y, work->gimmick.pipe.startY, 1, FLOAT_TO_FX32(4.0), FLOAT_TO_FX32(1.0));

                    if (MATH_ABS(work->objWork.position.y - work->gimmickObj->objWork.position.y) < FLOAT_TO_FX32(8.0))
                        work->objWork.position.x =
                            ObjDiffSet(work->objWork.position.x, work->gimmickObj->objWork.position.x, work->gimmick.pipe.startX, 1, FLOAT_TO_FX32(4.0), FLOAT_TO_FX32(1.0));
                }
                else
                {
                    work->objWork.position.x =
                        ObjDiffSet(work->objWork.position.x, work->gimmickObj->objWork.position.x, work->gimmick.pipe.startX, 1, FLOAT_TO_FX32(4.0), FLOAT_TO_FX32(1.0));

                    if (MATH_ABS(work->objWork.position.x - work->gimmickObj->objWork.position.x) < FLOAT_TO_FX32(8.0))
                        work->objWork.position.y =
                            ObjDiffSet(work->objWork.position.y, work->gimmickObj->objWork.position.y, work->gimmick.pipe.startY, 1, FLOAT_TO_FX32(4.0), FLOAT_TO_FX32(1.0));
                }

                if (work->gimmickObj->objWork.position.x == work->objWork.position.x && work->gimmickObj->objWork.position.y == work->objWork.position.y)
                {
                    work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_IS_FALLING;
                    work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
                    work->objWork.userWork++;
                    work->objWork.dir.z = work->gimmick.pipe.angle;
                }
            }
            else
            {
                work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_IS_FALLING;
                work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
                work->objWork.userWork++;
                work->objWork.dir.z = work->gimmick.pipe.angle;
            }
            break;

        case 1:
            if ((work->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) == 0)
            {
                work->objWork.dir.z += FLOAT_DEG_TO_IDX(180.0);
                work->playerFlag ^= PLAYER_FLAG_USER_FLAG;
            }

            work->objWork.userTimer--;
            if (work->objWork.userTimer <= 0 && (work->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
            {
                work->objWork.groundVel = FLOAT_TO_FX32(8.0);

                if ((work->playerFlag & PLAYER_FLAG_USER_FLAG) != 0)
                    work->objWork.groundVel = -work->objWork.groundVel;

                work->objWork.userWork++;
                PlayHandleStageSfx(work->seqPlayers, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_FLOWER_MOVE);
            }
            break;

        default:
            if ((work->playerFlag & PLAYER_FLAG_USER_FLAG) != 0)
                work->objWork.groundVel = ObjSpdUpSet(work->objWork.groundVel, -FLOAT_TO_FX32(0.0625), FLOAT_TO_FX32(13.0));
            else
                work->objWork.groundVel = ObjSpdUpSet(work->objWork.groundVel, FLOAT_TO_FX32(0.0625), FLOAT_TO_FX32(13.0));

            Player__SetAnimSpeedFromVelocity(work, work->objWork.groundVel);
            work->boostEndTimer = 0;
            break;
    }
}

void Player__Action_PipeExit(Player *player, fx32 velocity, BOOL allowTricks, u32 type)
{
    const s8 sfxEject[PIPE_TYPE_COUNT] = { SND_ZONE_SEQARC_GAME_SE_SEQ_SE_FLOWER_EJECT, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_STEAM_PIPE };

    if (StageTaskStateMatches(&player->objWork, Player__State_PipeTravel))
    {
        if (type >= PIPE_TYPE_COUNT)
            type = PIPE_TYPE_FLOWER;

        s32 orientation = player->objWork.dir.z >> 13;
        if ((player->playerFlag & PLAYER_FLAG_USER_FLAG) != 0)
            orientation = (orientation + (FLOAT_DEG_TO_IDX(180.0) >> 13)) & 7;

        if (velocity == FLOAT_TO_FX32(0.0))
            velocity = (s16)MATH_ABS(player->objWork.groundVel);

        // base velocity for both X and Y when launched at a multiple of 45 but not 90 degrees
        fx32 velocity45 = MultiplyFX(velocity, SinFX(FLOAT_DEG_TO_IDX(45.0)));

        player->gimmickObj = NULL;
        player->objWork.moveFlag |= (STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_IDLE_ACCELERATION | STAGE_TASK_MOVE_FLAG_USE_SLOPE_ACCELERATION | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY);
        player->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS
                                      | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_SPEED_LOSS_ON_IMPACT);
        player->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
        player->playerFlag &= ~PLAYER_FLAG_DISABLE_TENSION_DRAIN;
        player->gimmickFlag &= ~PLAYER_GIMMICK_HIDE_SUPERBOOST;

        PlayPlayerSfxEx(&player->seqPlayers[PLAYER_SEQPLAYER_COMMON], sfxEject[type]);

        player->objWork.groundVel = 0;
        player->actionJump(player);
        player->objWork.velocity.x = 0;
        player->objWork.velocity.y = 0;

        switch (orientation)
        {
            case FLOAT_DEG_TO_IDX(0.0) >> 13:
            default:
                player->objWork.velocity.x = velocity;
                break;

            case FLOAT_DEG_TO_IDX(45.0) >> 13:
                player->objWork.velocity.x = velocity45;
                player->objWork.velocity.y = velocity45;
                break;

            case FLOAT_DEG_TO_IDX(90.0) >> 13:
                player->objWork.velocity.y = velocity;
                break;

            case FLOAT_DEG_TO_IDX(135.0) >> 13:
                player->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
                player->objWork.velocity.x = -velocity45;
                player->objWork.velocity.y = velocity45;
                break;

            case FLOAT_DEG_TO_IDX(180.0) >> 13:
                player->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
                player->objWork.velocity.x = -velocity;
                break;

            case FLOAT_DEG_TO_IDX(225.0) >> 13:
                player->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
                player->objWork.velocity.x = -velocity45;
                player->objWork.velocity.y = -velocity45;
                break;

            case FLOAT_DEG_TO_IDX(270.0) >> 13:
                player->objWork.velocity.y = -velocity;
                break;

            case FLOAT_DEG_TO_IDX(315.0) >> 13:
                player->objWork.velocity.x = velocity45;
                player->objWork.velocity.y = -velocity45;
                break;
        }

        player->playerFlag |= PLAYER_FLAG_USER_FLAG;
        if (allowTricks)
            player->playerFlag |= PLAYER_FLAG_ALLOW_TRICKS;

        player->colliders[GAMEOBJECT_COLLIDER_WEAK].defPower = PLAYER_DEFPOWER_NORMAL;
    }
}

void Player__Action_RotatingHanger(Player *player, GameObjectTask *hanger, fx32 hangRadius, BOOL launchUpwards)
{
    if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES) != 0)
    {
        player->objWork.groundVel = MATH_ABS(player->objWork.velocity.x) + MATH_ABS(player->objWork.velocity.y);
    }
    else
    {
        player->objWork.groundVel = MATH_ABS(player->objWork.groundVel) + MATH_ABS(player->objWork.velocity.x) + MATH_ABS(player->objWork.velocity.y);
    }

    // player->objWork.groundVel = MTM_MATH_CLIP(player->objWork.groundVel, FLOAT_TO_FX32(6.0), FLOAT_TO_FX32(7.5));
    if (player->objWork.groundVel < FLOAT_TO_FX32(6.0))
    {
        player->objWork.groundVel = FLOAT_TO_FX32(6.0);
    }
    else if (player->objWork.groundVel > FLOAT_TO_FX32(7.5))
    {
        player->objWork.groundVel = FLOAT_TO_FX32(7.5);
    }

    player->objWork.groundVel >>= 4;

    player->objWork.velocity.x = FLOAT_TO_FX32(0.0);
    player->objWork.velocity.y = FLOAT_TO_FX32(0.0);
    Player__InitPhysics(player);
    Player__InitGimmick(player, FALSE);
    player->gimmickObj                   = hanger;
    player->gimmick.rotatingHanger.speed = player->objWork.groundVel;
    Player__ChangeAction(player, PLAYER_ACTION_HANG_ROT);
    player->objWork.obj_3d->ani.speedMultiplier = FLOAT_TO_FX32(0.0);
    player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

    player->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES | STAGE_TASK_MOVE_FLAG_IS_FALLING);
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    player->objWork.flag |= STAGE_TASK_MOVE_FLAG_TOUCHING_CEILING;
    player->playerFlag |= PLAYER_FLAG_DISABLE_CAMERA_OFFSET;
    player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN;
    player->gimmickFlag |= PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_XY | PLAYER_GIMMICK_CHECK_SUPERBOOST_END_DURING_GIMMICK;
    player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;

    player->objWork.dir.x = FLOAT_DEG_TO_IDX(0.0);
    if (!launchUpwards)
        player->objWork.dir.y = FLOAT_DEG_TO_IDX(180.0);

    u16 angle = FX_Atan2Idx(hanger->objWork.position.y - player->objWork.position.y, hanger->objWork.position.x - player->objWork.position.x);

    player->objWork.dir.z                     = FLOAT_DEG_TO_IDX(0.0);
    player->gimmick.rotatingHanger.angle      = angle;
    player->objWork.userWork                  = 0;
    player->objWork.userTimer                 = 0;
    player->gimmickCamOffsetY                 = 0;
    player->gimmick.rotatingHanger.hangRadius = hangRadius;
    PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_GIMMICK);

    SetTaskState(&player->objWork, Player__State_RotatingHanger);
}

void Player__State_RotatingHanger(Player *work)
{
    if (work->gimmickObj != NULL)
    {
        s32 spinDir;
        BOOL flag;
        if (work->objWork.dir.y != FLOAT_DEG_TO_IDX(0.0))
        {
            u16 angle = work->gimmick.rotatingHanger.angle;

            flag = FALSE;
            if (angle > FLOAT_DEG_TO_IDX(90.0) && angle <= FLOAT_DEG_TO_IDX(270.0))
                flag = TRUE;

            spinDir = 1;
        }
        else
        {
            u16 angle = work->gimmick.rotatingHanger.angle;

            flag = TRUE;
            if (angle > FLOAT_DEG_TO_IDX(90.0) && angle <= FLOAT_DEG_TO_IDX(270.0))
                flag = FALSE;

            spinDir = -1;
        }

        if (flag)
        {
            work->objWork.groundVel = ObjSpdUpSet(work->objWork.groundVel, work->gimmick.rotatingHanger.speed >> 5, work->gimmick.rotatingHanger.speed);
        }
        else
        {
            work->objWork.groundVel = ObjSpdDownSet(work->objWork.groundVel, work->gimmick.rotatingHanger.speed >> 5);

            if (work->objWork.groundVel < work->gimmick.rotatingHanger.speed >> 1)
                work->objWork.groundVel = work->gimmick.rotatingHanger.speed >> 1;
        }

        u16 prevAngle                      = work->gimmick.rotatingHanger.angle;
        work->gimmick.rotatingHanger.angle = (u16)(work->gimmick.rotatingHanger.angle + spinDir * work->objWork.groundVel);
        if (work->objWork.dir.y && prevAngle < FLOAT_DEG_TO_IDX(180.0) && work->gimmick.rotatingHanger.angle >= FLOAT_DEG_TO_IDX(180.0)
            || !work->objWork.dir.y && prevAngle < FLOAT_DEG_TO_IDX(180.0) && work->gimmick.rotatingHanger.angle > FLOAT_DEG_TO_IDX(180.0))
        {
            PlayPlayerSfx(work, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TURN_RING);
        }

        u16 angle;
        if (work->objWork.dir.y != FLOAT_DEG_TO_IDX(0.0))
        {
            angle = work->gimmick.rotatingHanger.angle;
            angle += FLOAT_DEG_TO_IDX(270.0);
        }
        else
        {
            angle = -work->gimmick.rotatingHanger.angle;
            angle += FLOAT_DEG_TO_IDX(90.0);
        }
        Player__SetAnimFrame(work, (FLOAT_TO_FX32(80.0) * (angle >> 8)) >> 8);

        work->objWork.prevPosition.x = work->objWork.position.x;
        work->objWork.prevPosition.y = work->objWork.position.y;
        work->objWork.position.x = work->gimmickObj->objWork.position.x + MultiplyFX(work->gimmick.rotatingHanger.hangRadius, CosFX((s32)(u16)work->gimmick.rotatingHanger.angle));
        work->objWork.position.y = work->gimmickObj->objWork.position.y + MultiplyFX(work->gimmick.rotatingHanger.hangRadius, SinFX((s32)(u16)work->gimmick.rotatingHanger.angle));
        work->objWork.move.x     = work->objWork.position.x - work->objWork.prevPosition.x;
        work->objWork.move.y     = work->objWork.position.y - work->objWork.prevPosition.y;
    }

    if (work->gimmickObj == NULL || (work->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
    {
        s32 offset = (work->objWork.dir.y == FLOAT_DEG_TO_IDX(0.0)) ? FLOAT_DEG_TO_IDX(-45.0) : FLOAT_DEG_TO_IDX(45.0);
        s32 angle  = (u16)((u16)work->gimmick.rotatingHanger.angle + FLOAT_DEG_TO_IDX(180.0) + offset);

        StopPlayerSfx(work, PLAYER_SEQPLAYER_COMMON);

        fx32 force              = work->gimmick.rotatingHanger.speed * 16;
        fx32 velX               = MultiplyFX(force, CosFX(angle));
        fx32 velY               = MultiplyFX(force, SinFX(angle));
        work->objWork.groundVel = 0;
        work->objWork.dir.y     = 0;
        work->objWork.dir.z     = 0;
        work->gimmickObj        = NULL;
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES;
        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_SPEED_LOSS_ON_IMPACT | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);

        work->objWork.flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
        work->playerFlag &= ~(PLAYER_FLAG_DISABLE_CAMERA_OFFSET | PLAYER_FLAG_DISABLE_TENSION_DRAIN);
        work->gimmickFlag &= ~(PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_Y | PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_X | PLAYER_GIMMICK_CHECK_SUPERBOOST_END_DURING_GIMMICK);
        Player__Gimmick_201B418(work, velX, velY, TRUE);
        work->objWork.userTimer = 5;
        work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    }
}

void Player__Action_SwingRope(Player *player, GameObjectTask *swingRope, s32 radius, s32 angleOffset)
{
    if (player->gimmickObj != swingRope)
    {
        Player__InitPhysics(player);
        Player__InitGimmick(player, FALSE);
        player->gimmickObj = swingRope;
        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_IS_FALLING;
        player->playerFlag &= ~(PLAYER_FLAG_DISABLE_TRICK_FINISHER | PLAYER_FLAG_FINISHED_TRICK_COMBO | PLAYER_FLAG_ALLOW_TRICKS | PLAYER_FLAG_USER_FLAG);
        player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN | PLAYER_FLAG_DISABLE_CAMERA_OFFSET;
        player->gimmickFlag |= PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_Y;
        player->gimmickCamOffsetY             = -58;
        player->objWork.velocity.x            = FLOAT_TO_FX32(0.0);
        player->objWork.velocity.y            = FLOAT_TO_FX32(0.0);
        player->objWork.groundVel             = FLOAT_TO_FX32(0.0);
        player->objWork.dir.z                 = swingRope->objWork.dir.z;
        player->objWork.userWork              = 0;
        player->objWork.userTimer             = 0;
        player->gimmick.swingRope.radius      = radius;
        player->gimmick.swingRope.angleOffset = angleOffset;

        PlayStageSfx(SND_ZONE_SEQARC_GAME_SE_SEQ_SE_GIMMICK);

        SetTaskState(&player->objWork, Player__State_SwingRope);
    }
}

void Player__State_SwingRope(Player *work)
{
    GameObjectTask *swingRope = work->gimmickObj;

    if (swingRope != NULL)
    {
        work->objWork.prevPosition.x = work->objWork.position.x;
        work->objWork.prevPosition.y = work->objWork.position.y;
        work->objWork.prevPosition.z = work->objWork.position.z;

        work->objWork.dir.z = swingRope->objWork.dir.z;
        if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) == 0)
            work->objWork.dir.z += FLOAT_DEG_TO_IDX(180.0);

        work->objWork.position.x =
            swingRope->objWork.prevPosition.x + MultiplyFX(work->gimmick.swingRope.radius, CosFX((s32)(u16)(work->objWork.dir.z + work->gimmick.swingRope.angleOffset)));
        work->objWork.position.y =
            swingRope->objWork.prevPosition.y + MultiplyFX(work->gimmick.swingRope.radius, SinFX((s32)(u16)(work->objWork.dir.z + work->gimmick.swingRope.angleOffset)));
        work->objWork.position.z = swingRope->objWork.prevPosition.z;

        work->objWork.move.x = work->objWork.position.x - work->objWork.prevPosition.x;
        work->objWork.move.y = work->objWork.position.y - work->objWork.prevPosition.y;
        work->objWork.move.z = work->objWork.position.z - work->objWork.prevPosition.z;

        work->objWork.groundVel  = work->objWork.move.x;
        work->objWork.velocity.y = work->objWork.move.y;
    }

    if (work->gimmickObj == NULL || (work->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
    {
        work->gimmickObj = NULL;
        work->gimmickFlag &= ~PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_Y;
        work->gimmickCamOffsetY = 0;
        work->playerFlag &= ~(PLAYER_FLAG_DISABLE_CAMERA_OFFSET | PLAYER_FLAG_DISABLE_TENSION_DRAIN);
        work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
        work->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
        work->objWork.groundVel >>= 1;

        if ((work->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
        {
            work->actionJump(work);
        }
        else
        {
            Player__Action_LandOnGround(work, FLOAT_DEG_TO_IDX(0.0));
            work->actionGroundIdle(work);
        }
    }
}

void Player__Action_MushroomBounce(Player *player, fx32 velX, fx32 velY, s32 timer)
{
    ClampSingleS32(&player->objWork.groundVel, player->spdThresholdDash);
    ClampSingleS32(&player->objWork.velocity.x, player->spdThresholdDash);

    Player__Action_GimmickLaunch(player, velX, velY);
    player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    player->objWork.userTimer = 3 * timer + 1;

    Player__ChangeAction(player, PLAYER_ACTION_MUSHROOM_BOUNCE);
    StopPlayerSfx(player, PLAYER_SEQPLAYER_COMMON);
    PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_MUSHROOM);
}

void Player__Action_TripleGrindRailStartSpring(Player *player, GameObjectTask *tripleGrindRailSpring, fx32 velX, fx32 velY)
{
    player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;

    player->objWork.groundVel  = FLOAT_TO_FX32(0.0);
    player->objWork.velocity.x = player->objWork.velocity.y = FLOAT_TO_FX32(0.0);
    Player__Action_GimmickLaunch(player, velX, velY);

    player->inputKeyDown &= PLAYER_INPUT_JUMP;
    SetTaskState(&player->objWork, Player__State_TripleGrindRailStartSpring);

    player->playerFlag |= PLAYER_FLAG_SLOWMO | PLAYER_FLAG_DISABLE_TRICK_FINISHER;
    player->slomoTimer = 0;
    player->gimmickFlag |= PLAYER_GIMMICK_WANT_GRAVITY_RESET;
    player->gimmick.tripleGrindRailSpring.scaleSpeed = 30;
    Player__Action_StopSuperBoost(player);
    player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN;
    PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_SPRING);
}

void Player__State_TripleGrindRailStartSpring(Player *work)
{
    work->inputKeyDown &= PLAYER_INPUT_JUMP;

    Player__State_Air(work);

    work->objWork.scale.x += work->gimmick.tripleGrindRailSpring.scaleSpeed;
    if (work->objWork.scale.x > FLOAT_TO_FX32(2.5))
        work->objWork.scale.x = FLOAT_TO_FX32(2.5);

    work->objWork.scale.y = work->objWork.scale.z = work->objWork.scale.x;

    if (!StageTaskStateMatches(&work->objWork, Player__State_TripleGrindRailStartSpring))
    {
        work->gimmickFlag &= ~PLAYER_GIMMICK_WANT_GRAVITY_RESET;
        work->playerFlag &= ~PLAYER_FLAG_SLOWMO;
    }
}

void Player__Action_TripleGrindRailEndSpring(Player *player, GameObjectTask *tripleGrindRail)
{
    if (player->gimmickObj != tripleGrindRail && StageTaskStateMatches(&player->objWork, Player__State_TripleGrindRailStartSpring))
    {
        player->starComboCount = 0;
        player->gimmickFlag &= ~PLAYER_GIMMICK_ALLOW_TRICK_COMBO;
        player->gimmickObj = tripleGrindRail;
        player->objWork.displayFlag &= ~DISPLAY_FLAG_ROTATE_CAMERA_DIR;

        fx32 moveX                                       = FX_DivS32(tripleGrindRail->objWork.position.x - player->objWork.position.x, player->objWork.velocity.x);
        player->gimmick.tripleGrindRailSpring.angleSpeed = FX_DivS32(FLOAT_TO_FX32(4.0), moveX);
        player->gimmickFlag |= PLAYER_GIMMICK_WANT_GRAVITY_RESET;
        player->gimmick.tripleGrindRailSpring.scaleSpeed = FX_DivS32(FLOAT_TO_FX32(1.5), moveX);
        player->gimmickFlag |= PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_XY;
        player->gimmickCamOffsetY = 80;

        SetTaskState(&player->objWork, Player__State_TripleGrindRailEndSpring);
    }
}

void Player__State_TripleGrindRailEndSpring(Player *work)
{
    if (work->gimmickObj != NULL)
    {
        work->inputKeyDown &= PLAYER_INPUT_JUMP;

        Player__State_Air(work);

        work->objWork.dir.y = ObjRoopMove16(work->objWork.dir.y, FLOAT_DEG_TO_IDX(270.0), (s16)work->gimmick.tripleGrindRailSpring.angleSpeed);

        work->objWork.scale.x += work->gimmick.tripleGrindRailSpring.scaleSpeed;
        if (work->objWork.scale.x > FLOAT_TO_FX32(2.5))
            work->objWork.scale.x = FLOAT_TO_FX32(2.5);

        work->objWork.scale.y = work->objWork.scale.z = work->objWork.scale.x;
    }
}

void Player__Gimmick_TripleGrindRail(Player *player)
{
    player->playerFlag |= PLAYER_FLAG_DISABLE_CAMERA_OFFSET;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_FLOW | STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS;
    Player__Action_LandOnGround(player, FLOAT_DEG_TO_IDX(0.0));

    player->objWork.velocity.x = player->objWork.velocity.y = 0;
    player->objWork.groundVel                               = 0;

    Player__ChangeAction(player, PLAYER_ACTION_GRIND_TRIPLE_RAIL);
    player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    player->objWork.gravityStrength = FLOAT_TO_FX32(0.328125);
    Player__Action_StopBoost(player);

    SetTaskState(&player->objWork, Player__State_TripleGrindRail);
    ObjRect__SetOnDefend(&player->colliders[0], Player__OnDefend_TripleGrindRail);
    player->gimmick.tripleGrindRail.rail = 1;

    StopPlayerSfx(player, PLAYER_SEQPLAYER_GRIND);
    PlayPlayerSfx(player, PLAYER_SEQPLAYER_GRIND, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_GRIND);
}

void Player__State_TripleGrindRail(Player *work)
{
    Player__HandleRideTripleGrindRail(work);
}

void Player__HandleRideTripleGrindRail(Player *player)
{
    if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) == 0)
    {
        BOOL jumped = FALSE;
        fx32 velX   = 0;

        if ((player->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
        {
            // just jumping
            jumped = TRUE;
        }
        else
        {
            if ((player->inputKeyDown & PAD_KEY_LEFT) != 0)
            {
                if (player->gimmick.tripleGrindRail.rail < 2)
                {
                    // hopping left one rail!
                    jumped = TRUE;
                    player->gimmick.tripleGrindRail.rail++;
                    velX = -FLOAT_TO_FX32(2.9697265625);
                }
            }
            else if ((player->inputKeyDown & PAD_KEY_RIGHT) != 0)
            {
                if (player->gimmick.tripleGrindRail.rail > 0)
                {
                    // hopping right one rail!
                    jumped = TRUE;
                    player->gimmick.tripleGrindRail.rail--;
                    velX = FLOAT_TO_FX32(2.9697265625);
                }
            }
        }

        if (jumped)
        {
            Player__ChangeAction(player, PLAYER_ACTION_HOMING_ATTACK);
            player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

            player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_IS_FALLING;

            if (velX != 0)
            {
                // player is hopping between rails
                player->objWork.velocity.x = velX;
                player->objWork.velocity.y = -FLOAT_TO_FX32(4.921875);
            }
            else
            {
                // player is jumping
                player->objWork.velocity.x = 0;
                player->objWork.velocity.y = -FLOAT_TO_FX32(8.203125);
            }

            StopPlayerSfx(player, PLAYER_SEQPLAYER_GRIND);
            PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_JUMP);
        }
    }
    else
    {
        if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
        {
            // player has landed... put them back in the grind action!
            player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_IS_FALLING;
            player->objWork.velocity.x = player->objWork.velocity.y = 0;
            Player__ChangeAction(player, PLAYER_ACTION_GRIND_TRIPLE_RAIL);
            player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            PlayPlayerSfx(player, PLAYER_SEQPLAYER_GRIND, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_GRIND);
        }
        else
        {
            // wait for it...
            if (player->objWork.userTimer != 0)
            {
                player->objWork.userTimer--;
                if (player->objWork.userTimer == 0)
                    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
            }
        }
    }
}

void Player__OnDefend_TripleGrindRail(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
    Player *player = (Player *)rect2->parent;

    if (player->objWork.hitstopTimer != 0 || rect1->parent->objType == STAGE_OBJ_TYPE_PLAYER)
        return;

    if ((player->playerFlag & PLAYER_FLAG_SHIELD_REGULAR) == 0)
    {
        Player__GiveTension(player, -PLAYER_TENSION_HURT_PENALTY);
        UpdateTensionGaugeHUD(player->tension >> 4, TRUE);
    }

    if ((rect1->hitFlag & OBS_RECT_WORK_ATTR_USER_1) != 0)
    {
        if (player->rings != 0)
        {
            PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_RINGLOST);
            TripleGrindRailRingLoss__Create(player);
        }

        Player__Action_Die(player);
        return;
    }

    if ((player->playerFlag & PLAYER_FLAG_SHIELD_REGULAR) == 0 && player->rings == 0)
    {
        Player__Action_Die(player);
        return;
    }

    if ((player->playerFlag & PLAYER_FLAG_SHIELD_REGULAR) == 0)
    {
        PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_RINGLOST);
        TripleGrindRailRingLoss__Create(player);
    }

    player->playerFlag &= ~(PLAYER_FLAG_SHIELD_MAGNET | PLAYER_FLAG_SHIELD_REGULAR);
    ShakeScreen(SCREENSHAKE_MEDIUM_SHORT);

    player->objWork.shakeTimer    = 8;
    player->blinkTimer            = player->hurtInvulnDuration;
    player->colliders[0].defPower = PLAYER_DEFPOWER_INVINCIBLE;

    switch (player->characterID)
    {
        // case CHARACTER_SONIC:
        default:
            PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OWA);
            break;

        case CHARACTER_BLAZE:
            PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_UPS);
            break;
    }
}

enum TripleGrindRailExitState
{
    TRIPLEGRINDRAILEXIT_STATE_EARLY_EXIT, // The player is still on circular rails, their Y rotation goes back towards 0. Interaction is disabled, and there are no more particles
                                          // nor objects.
    TRIPLEGRINDRAILEXIT_STATE_START_WAITING_FOR_LAUNCH, // A one-frame preparatory state
    TRIPLEGRINDRAILEXIT_STATE_WAIT_FOR_LAUNCH           // Rails are now a straight line parallel to the camera, the player gets launched off at the last frame of this state.
};

void Player__PrepareTripleGrindRailExit(Player *player)
{
    player->playerFlag &= ~PLAYER_FLAG_DISABLE_CAMERA_OFFSET;
    player->gimmickFlag &= ~PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_X;
    player->playerFlag |= PLAYER_FLAG_DISABLE_INPUT_READ;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;

    if (((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) == 0) && (player->gimmickObj != NULL))
    {
        // player was in the middle of jumping when they hit the start-of-exit point.
        player->gimmick.tripleGrindRailExit.xDistanceCircular = player->gimmickObj->objWork.position.x + TRIPLEGRINDRAIL_X_OFFSET - player->objWork.position.x;
    }
    else
    {
        player->gimmick.tripleGrindRailExit.xDistanceCircular = TRIPLEGRINDRAIL_RADIUS_RAIL_0 + player->gimmick.tripleGrindRail.rail * TRIPLEGRINDRAIL_DISTANCE_BETWEEN_RAILS;
        player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_IS_FALLING;
        player->objWork.velocity.x = player->objWork.velocity.y = FLOAT_TO_FX32(0.0);
    }

    player->gimmick.tripleGrindRailExit.state                = TRIPLEGRINDRAILEXIT_STATE_EARLY_EXIT;
    fx32 v3                                                  = MultiplyFX(player->gimmick.tripleGrindRailExit.xDistanceCircular, FLOAT_TO_FX32(6.27978515625)) >> 2;
    player->gimmick.tripleGrindRailExit.fixedPlayerXVelocity = v3 / 40;
    player->objWork.userWork                                 = 0;

    SetTaskState(&player->objWork, Player__State_ExitingTripleGrindRail);
}

void Player__State_ExitingTripleGrindRail(Player *player)
{
    fx32 posX = 0;
    if (player->gimmickObj != NULL)
        posX = player->gimmickObj->objWork.position.x + TRIPLEGRINDRAIL_X_OFFSET;

    switch (player->gimmick.tripleGrindRailExit.state)
    {
        case TRIPLEGRINDRAILEXIT_STATE_EARLY_EXIT: {
            player->objWork.prevPosition.x = player->objWork.position.x;
            player->objWork.prevPosition.y = player->objWork.position.y;
            player->objWork.prevPosition.z = player->objWork.position.z;
            if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
            {
                if (player->actionState != PLAYER_ACTION_GRIND_TRIPLE_RAIL)
                {
                    player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_IS_FALLING;
                    player->objWork.velocity.x = player->objWork.velocity.y = 0;
                    Player__ChangeAction(player, PLAYER_ACTION_GRIND_TRIPLE_RAIL);
                    player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
                    PlayPlayerSfxEx(&player->seqPlayers[PLAYER_SEQPLAYER_GRIND], 0x37);
                }
            }
            else if ((player->objWork.velocity.x != 0) || (player->objWork.velocity.y != 0))
            {
                // player is not yet done jumping
                player->gimmick.tripleGrindRailExit.xDistanceCircular = player->gimmick.tripleGrindRailExit.xDistanceCircular - player->objWork.velocity.x;
                player->objWork.velocity.y += player->objWork.gravityStrength;
                player->objWork.position.y += player->objWork.velocity.y;
            }
            s32 xDistanceCircular      = player->gimmick.tripleGrindRailExit.xDistanceCircular;
            u16 oldDirY                = player->objWork.dir.y;
            fx32 speedMove             = FLOAT_TO_FX32(0.099853515625);
            player->objWork.dir.y      = ObjRoopMove16(player->objWork.dir.y, 0, speedMove);
            u16 dirYPlus90             = player->objWork.dir.y + FLOAT_DEG_TO_IDX(90.0);
            s32 index270               = (u16)(dirYPlus90 + FLOAT_DEG_TO_IDX(180.0));
            player->objWork.position.x = posX + FX_MulInline(CosFX(index270), xDistanceCircular);
            s32 dirYDiff               = (s16)(oldDirY - player->objWork.dir.y);
            if (MATH_ABS(dirYDiff) < FLOAT_DEG_TO_IDX(2.2467041015625))
            {
                dirYDiff = (s16)oldDirY - (s16)player->objWork.dir.y;
                if (dirYDiff < 0)
                    dirYDiff = -dirYDiff;
                u16 index2 = (s32)(u16)(FLOAT_DEG_TO_IDX(270.0) + FLOAT_DEG_TO_IDX(2.2467041015625) - dirYDiff);
                player->objWork.position.x += FX_MulInline(CosFX(index2), xDistanceCircular);
            }
            player->objWork.userTimer = -FX_MulInline(SinFX(index270), xDistanceCircular);
            player->objWork.move.x    = player->objWork.position.x - player->objWork.prevPosition.x;
            player->objWork.move.y    = player->objWork.position.y - player->objWork.prevPosition.y;
            player->objWork.move.z    = player->objWork.position.z - player->objWork.prevPosition.z;
            if (player->objWork.dir.y != 0)
                return;
            player->gimmick.tripleGrindRailExit.state++;
            return;
        }
        case TRIPLEGRINDRAILEXIT_STATE_START_WAITING_FOR_LAUNCH: {
            player->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT);
            player->objWork.displayFlag |= DISPLAY_FLAG_ROTATE_CAMERA_DIR;
            player->objWork.velocity.x = player->gimmick.tripleGrindRailExit.fixedPlayerXVelocity;
            s32 dividend               = posX + TRIPLEGRINDRAIL_EXIT_DISTANCE_TO_LAUNCH - player->objWork.position.x;
            player->objWork.userWork   = 120 + FX_DivS32(dividend, player->objWork.velocity.x);
            player->gimmick.tripleGrindRailExit.state++;
        }
            // fallthrough!
        case TRIPLEGRINDRAILEXIT_STATE_WAIT_FOR_LAUNCH: {
            if (player->objWork.position.x < (posX + TRIPLEGRINDRAIL_EXIT_DISTANCE_TO_LAUNCH))
                return;
            Player__InitPhysics(player);
            player->objWork.moveFlag =
                (player->objWork.moveFlag & ~(STAGE_TASK_MOVE_FLAG_DISABLE_FLOW | STAGE_TASK_MOVE_FLAG_DISABLE_MAP_COLLISIONS)) | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
            player->playerFlag &= ~(PLAYER_FLAG_SLOWMO | PLAYER_FLAG_DISABLE_TENSION_DRAIN | PLAYER_FLAG_DISABLE_INPUT_READ);
            player->gimmickFlag &= ~PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_Y;
            player->gimmickCamOffsetY = 0;
            player->inputLock         = 30;
            StopStageSfx(&player->seqPlayers[PLAYER_SEQPLAYER_GRIND]);
            fx32 velocityX = FLOAT_TO_FX32(3.555419921875);
            fx32 velocityY = FLOAT_TO_FX32(-17.06640625);
            Player__Action_Spring(player, velocityX, velocityY);
            player->overSpeedLimitTimer     = 90;
            player->objWork.gravityStrength = FLOAT_TO_FX32(0.379150390625);
            player->gimmickFlag &= ~PLAYER_GIMMICK_WANT_GRAVITY_RESET;
            ObjRect__SetOnDefend(&player->colliders[GAMEOBJECT_COLLIDER_WEAK], Player__OnDefend_Regular);
            SetStageRingScale(FX_ONE);
        }
    }
}

void Player__Gimmick_WaterRun(Player *player)
{
    if (!StageTaskStateMatches(&player->objWork, Player__State_WaterRun) && (player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) == 0)
    {
        Player__InitGimmick(player, FALSE);
        Player__HandleStartWalkAnimation(player);
        player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_IS_FALLING;
        player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;

        player->objWork.position.y = FX32_FROM_WHOLE(mapCamera.camera[player->cameraID].waterLevel - 15);
        SetTaskState(&player->objWork, Player__State_WaterRun);
        player->trickCooldownTimer = 8;

        PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_WATER_RUN);
    }
}

void Player__State_WaterRun(Player *work)
{
    if (MATH_ABS(work->objWork.groundVel) < work->spdThresholdRun && Player__HandleFallOffSurface(work))
    {
        StopStageSfx(&work->seqPlayers[PLAYER_SEQPLAYER_COMMON]);
        work->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
        Player__Action_Launch(work);
        return;
    }

    if ((work->inputKeyPress & PLAYER_INPUT_JUMP) != 0 && work->actionJump != NULL)
    {
        StopStageSfx(&work->seqPlayers[PLAYER_SEQPLAYER_COMMON]);
        work->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
        work->actionJump(work);
        return;
    }

    if (work->trickCooldownTimer != 0)
    {
        work->trickCooldownTimer--;
    }
    else if ((work->objWork.moveFlag & (STAGE_TASK_MOVE_FLAG_TOUCHING_RWALL | STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL | STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR)) != 0)
    {
        StopStageSfx(&work->seqPlayers[PLAYER_SEQPLAYER_COMMON]);
        work->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
        work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
        work->objWork.velocity.x = work->objWork.groundVel;
        Player__Action_LandOnGround(work, FLOAT_DEG_TO_IDX(0.0));
        work->actionGroundIdle(work);
        return;
    }

    Player__SetAnimSpeedFromVelocity(work, work->objWork.groundVel);
    Player__HandleActiveWalkAnimation(work);
    Player__HandleGroundMovement(work);
    if ((playerGameStatus.stageTimer & 7) == 0)
        CreateEffectWaterWakeForPlayer(work);
}

void Player__Action_SteamFan(Player *player, GameObjectTask *other, s32 fanRadius)
{
    if (player->gimmickObj != other)
    {
        if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES) != 0)
        {
            player->objWork.groundVel = FX_Sqrt(MT_SQUARED(player->objWork.velocity.x >> 6) + MT_SQUARED(player->objWork.velocity.y >> 6));
        }
        else
        {
            player->objWork.groundVel = MATH_ABS(player->objWork.groundVel);
        }

        player->objWork.velocity.x = FLOAT_TO_FX32(0.5);

        Player__InitPhysics(player);
        Player__InitGimmick(player, FALSE);
        player->gimmickObj = other;
        if (player->actionState != PLAYER_ACTION_STEAM_FAN)
        {
            Player__ChangeAction(player, PLAYER_ACTION_STEAM_FAN);
            player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
        }
        SetTaskState(&player->objWork, Player__State_SteamFan);
        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SPEED_LOSS_ON_IMPACT | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT
                                    | STAGE_TASK_MOVE_FLAG_IS_FALLING;
        player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
        player->gimmickFlag |= PLAYER_GIMMICK_HIDE_SUPERBOOST;
        player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN;

        player->objWork.velocity.y = player->objWork.velocity.z = FLOAT_TO_FX32(0.0);

        player->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);

        player->gimmick.steamFan.radius      = FX_Sqrt(SquaredFX(player->gimmickObj->objWork.position.x - player->objWork.position.x)
                                                       + SquaredFX(player->gimmickObj->objWork.position.y - player->objWork.position.y));
        player->gimmick.steamFan.launchForce = fanRadius;
    }
}

void Player__State_SteamFan(Player *work)
{
    if (work->gimmickObj == NULL || (work->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
    {
        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_SPEED_LOSS_ON_IMPACT | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);
        work->gimmickFlag &= ~PLAYER_GIMMICK_HIDE_SUPERBOOST;
        work->playerFlag &= ~PLAYER_FLAG_DISABLE_TENSION_DRAIN;

        work->objWork.dir.z      = FLOAT_DEG_TO_IDX(0.0);
        work->objWork.velocity.x = work->objWork.groundVel = FLOAT_TO_FX32(0.0);
        work->actionJump(work);
        work->playerFlag |= PLAYER_FLAG_USER_FLAG;

        if (work->gimmickObj != NULL)
        {
            u16 angle = FX_Atan2Idx(work->objWork.position.y - work->gimmickObj->objWork.position.y, work->objWork.position.x - work->gimmickObj->objWork.position.x);

            work->objWork.velocity.x = MultiplyFX(CosFX((s32)angle), work->gimmick.steamFan.launchForce);
            work->objWork.velocity.y = MultiplyFX(SinFX((s32)angle), work->gimmick.steamFan.launchForce);

            if (work->objWork.velocity.x >= FLOAT_TO_FX32(0.0))
                work->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
            else
                work->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
        }

        work->overSpeedLimitTimer = 30;
        work->gimmickObj          = NULL;
    }
    else
    {
        u16 angle = work->gimmickObj->objWork.dir.z;

        fx32 radius;
        if (work->objWork.groundVel != FLOAT_TO_FX32(0.0))
        {
            work->gimmick.steamFan.radius = ObjSpdDownSet(work->gimmick.steamFan.radius, work->objWork.groundVel);
            radius                        = work->gimmick.steamFan.radius;

            work->objWork.groundVel -= (work->objWork.groundVel >> 3);
            if (work->objWork.groundVel < FLOAT_TO_FX32(0.125) || !work->gimmick.steamFan.radius)
                work->objWork.groundVel = FLOAT_TO_FX32(0.0);
        }
        else
        {
            if (work->gimmick.steamFan.radius > FLOAT_TO_FX32(40.0))
            {
                radius                        = MATH_MAX(work->gimmick.steamFan.radius - work->objWork.velocity.x, FLOAT_TO_FX32(40.0));
                work->gimmick.steamFan.radius = radius;
                work->objWork.velocity.x      = ObjSpdUpSet(work->objWork.velocity.x, FLOAT_TO_FX32(0.25), FLOAT_TO_FX32(2.0));
            }
            else if (work->gimmick.steamFan.radius < FLOAT_TO_FX32(40.0))
            {
                radius                        = MATH_MIN(work->gimmick.steamFan.radius + work->objWork.velocity.x, FLOAT_TO_FX32(40.0));
                work->gimmick.steamFan.radius = radius;
                work->objWork.velocity.x      = ObjSpdUpSet(work->objWork.velocity.x, FLOAT_TO_FX32(0.0625), FLOAT_TO_FX32(2.5));
            }
            else
            {
                radius = FLOAT_TO_FX32(40.0);
            }
        }

        work->objWork.position.x = work->gimmickObj->objWork.position.x + MultiplyFX(CosFX((s32)angle), radius);
        work->objWork.position.y = work->gimmickObj->objWork.position.y + MultiplyFX(SinFX((s32)angle), radius);

        work->objWork.prevPosition.x = work->objWork.position.x;
        work->objWork.prevPosition.y = work->objWork.position.y;

        work->objWork.move.x = work->objWork.position.x - work->objWork.prevPosition.x;
        work->objWork.move.y = work->objWork.position.y - work->objWork.prevPosition.y;
        work->objWork.move.z = work->objWork.position.z - work->objWork.prevPosition.z;
    }
}

void Player__Action_PopSteam(Player *player, GameObjectTask *other, fx32 velX, fx32 velY, fx32 speedThreshold, BOOL allowTricks)
{
    if ((player->playerFlag & PLAYER_FLAG_DEATH) == 0)
    {
        Player__InitPhysics(player);
        Player__InitGimmick(player, TRUE);

        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_IS_FALLING;
        player->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR);
        player->objWork.velocity.x = velX;
        player->objWork.velocity.y = velY;

        if (velX != FLOAT_TO_FX32(0.0))
        {
            player->objWork.position.y = other->objWork.position.y;
            Player__ChangeAction(player, PLAYER_ACTION_AIRFORWARD_01);

            if (player->objWork.velocity.x < FLOAT_TO_FX32(0.0))
            {
                if (player->objWork.groundVel > FLOAT_TO_FX32(0.0))
                    player->objWork.groundVel = FLOAT_TO_FX32(0.0);

                player->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
            }
            else
            {
                if (player->objWork.groundVel < FLOAT_TO_FX32(0.0))
                    player->objWork.groundVel = FLOAT_TO_FX32(0.0);

                player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
            }
        }
        else
        {
            player->objWork.position.x = other->objWork.position.x;
            Player__ChangeAction(player, PLAYER_ACTION_AIRRISE);
            player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            if (player->objWork.velocity.y > FLOAT_TO_FX32(0.0))
                player->objWork.dir.z = FLOAT_DEG_TO_IDX(180.0);
        }

        ObjRect__SetAttackStat(&player->colliders[1], OBS_RECT_WORK_ATTR_NONE, PLAYER_HITPOWER_VULNERABLE);
        player->gimmick.popSteam.threshold   = speedThreshold;
        player->gimmick.popSteam.x           = other->objWork.position.x;
        player->gimmick.popSteam.y           = other->objWork.position.y;
        player->gimmick.popSteam.allowTricks = allowTricks;

        velX = MATH_ABS(velX);
        velY = MATH_ABS(velY);

        if (velX >= velY)
            velX = velY;

        player->objWork.userTimer = velX;

        SetTaskState(&player->objWork, Player__State_PopSteam);
    }
}

void Player__State_PopSteam(Player *work)
{
    if ((work->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0 || work->objWork.userTimer >= MATH_ABS(work->objWork.velocity.x) + MATH_ABS(work->objWork.velocity.y))
    {
        Player__Action_LandOnGround(work, FLOAT_DEG_TO_IDX(0.0));
        work->starComboCount = 0;
        work->actionGroundIdle(work);
    }
    else
    {
        fx32 x = MATH_ABS(work->objWork.position.x - work->gimmick.popSteam.x);
        fx32 y = MATH_ABS(work->objWork.position.y - work->gimmick.popSteam.y);
        if (work->gimmick.popSteam.threshold * FX32_TO_WHOLE(work->gimmick.popSteam.threshold) <= x * FX32_TO_WHOLE(x) + y * FX32_TO_WHOLE(y))
        {
            work->gimmick.popSteam.x = work->gimmick.popSteam.y = 0;
            work->gimmick.popSteam.threshold                    = 0;
            work->playerFlag &= ~(PLAYER_FLAG_DISABLE_TRICK_FINISHER | PLAYER_FLAG_FINISHED_TRICK_COMBO | PLAYER_FLAG_ALLOW_TRICKS | PLAYER_FLAG_USER_FLAG);
            work->playerFlag |= PLAYER_FLAG_USER_FLAG;

            if (work->gimmick.popSteam.allowTricks != 0)
                work->playerFlag |= PLAYER_FLAG_ALLOW_TRICKS;

            work->objWork.userTimer  = 0;
            work->objWork.userWork   = 0;
            work->trickCooldownTimer = FLOAT_TO_FX32(0.0);
            if (work->objWork.velocity.x != FLOAT_TO_FX32(0.0))
            {
                work->overSpeedLimitTimer = 30;
                work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
            }
            else
            {
                work->objWork.userTimer = 30;
            }

            SetTaskState(&work->objWork, Player__State_Air);
        }
    }
}

void Player__Action_DreamWing(Player *player, GameObjectTask *other, fx32 velX, fx32 velY, s32 burstDelay)
{
    if ((player->playerFlag & PLAYER_FLAG_DEATH) == 0)
    {
        Player__InitPhysics(player);
        Player__InitGimmick(player, FALSE);
        Player__ChangeAction(player, PLAYER_ACTION_DREAMWING);
        player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
        player->gimmickObj = other;
        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_IS_FALLING;
        player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
        player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;

        player->objWork.dir.z               = FLOAT_DEG_TO_IDX(0.0);
        player->gimmick.dreamWing.startVelX = player->objWork.groundVel;

        player->objWork.velocity.x = velX;
        player->objWork.velocity.y = velY;
        player->objWork.groundVel  = FLOAT_TO_FX32(0.0);

        player->gimmick.dreamWing.topSpeedY = -velY;
        if (velY <= FLOAT_TO_FX32(0.0))
            player->gimmick.dreamWing.topSpeedY = FLOAT_TO_FX32(2.0);

        player->objWork.position.x             = other->objWork.position.x;
        player->objWork.position.y             = other->objWork.position.y + FLOAT_TO_FX32(16.0);
        player->gimmick.dreamWing.burstTimer   = burstDelay;
        player->gimmick.dreamWing.exhaustTimer = 0;
        player->objWork.userFlag               = DREAMWING_PLAYERFLAG_NONE;

        if ((other->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
            player->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
        else
            player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;

        ObjRect__SetAttackStat(&player->colliders[1], OBS_RECT_WORK_ATTR_NONE, PLAYER_HITPOWER_VULNERABLE);
        player->objWork.userTimer = 8;
        player->objWork.userWork  = 0;
        SetTaskState(&player->objWork, Player__State_DreamWing);
        EffectButtonPrompt__Create(&player->objWork, 0);
    }
}

void Player__State_DreamWing(Player *work)
{
    if (work->gimmickObj == NULL)
    {
        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS);
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
        work->objWork.groundVel = work->gimmick.dreamWing.startVelX;
        Player__Action_Launch(work);
        return;
    }

    if (work->objWork.userTimer != 0)
    {
        work->objWork.userTimer--;
        work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_TOUCHING_ANY;
        if (work->objWork.userTimer == 0)
            work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS;
    }
    else
    {
        if ((work->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
        {
            work->objWork.groundVel = work->gimmick.dreamWing.startVelX;
            Player__Action_LandOnGround(work, FLOAT_DEG_TO_IDX(0.0));
            work->actionGroundIdle(work);
            work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS);
            work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
            work->gimmickObj = NULL;
            return;
        }

        if ((work->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL) != 0
            || (work->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_CEILING) != 0 && work->objWork.move.y <= -FLOAT_TO_FX32(1.0)
            || (work->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
        {
            work->objWork.groundVel = work->gimmick.dreamWing.startVelX;
            Player__Action_Launch(work);
            work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS);
            work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
            work->gimmickObj = NULL;
            return;
        }
    }

    if ((work->inputKeyPress & PAD_KEY_UP) != 0)
        work->objWork.userWork++;

    if (work->gimmick.dreamWing.burstTimer != 0)
    {
        work->gimmick.dreamWing.burstTimer--;
        if (work->gimmick.dreamWing.burstTimer == 0)
            work->objWork.userFlag |= DREAMWING_PLAYERFLAG_ALLOW_GRAVITY;
    }
    else if ((work->objWork.userFlag & DREAMWING_PLAYERFLAG_ALLOW_GRAVITY) != 0)
    {
        work->objWork.velocity.y += FLOAT_TO_FX32(0.1640625);
        if (work->objWork.velocity.y >= work->gimmick.dreamWing.topSpeedY)
        {
            work->objWork.userFlag &= ~DREAMWING_PLAYERFLAG_ALLOW_GRAVITY;
            work->objWork.velocity.y = work->gimmick.dreamWing.topSpeedY;
        }
    }

    if ((work->inputKeyPress & PAD_KEY_UP) != 0)
    {
        work->objWork.userWork++;
        work->objWork.userFlag |= DREAMWING_PLAYERFLAG_EXHAUST_ACTIVE;
        work->gimmick.dreamWing.exhaustTimer = 15;
        work->objWork.velocity.y             = -FLOAT_TO_FX32(5.0);
        work->objWork.userFlag &= ~DREAMWING_PLAYERFLAG_ALLOW_GRAVITY;
        work->gimmick.dreamWing.burstTimer = 15;
    }

    if (work->gimmick.dreamWing.exhaustTimer != 0)
    {
        work->gimmick.dreamWing.exhaustTimer--;
        if (work->gimmick.dreamWing.exhaustTimer == 0)
            work->objWork.userFlag &= ~DREAMWING_PLAYERFLAG_EXHAUST_ACTIVE;
    }
}

void Player__Action_LargePiston1(Player *player, GameObjectTask *other, fx32 velX, fx32 velY, fx32 velZ, fx32 delay)
{
    if ((player->playerFlag & PLAYER_FLAG_DEATH) == 0)
    {
        Player__InitPhysics(player);

        if (player->actionState >= PLAYER_ACTION_TRICK_FINISH_V_01 && player->actionState <= PLAYER_ACTION_TRICK_FINISH)
        {
            Player__InitGimmick(player, TRUE);
            Player__ChangeAction(player, PLAYER_ACTION_AIRRISE);
            player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

            if (velX > FLOAT_TO_FX32(0.0))
                player->objWork.dir.x = -FLOAT_DEG_TO_IDX(67.5);
            else
                player->objWork.dir.x = -FLOAT_DEG_TO_IDX(112.5);
            player->objWork.dir.y = FLOAT_DEG_TO_IDX(22.5);
            player->objWork.dir.z = FLOAT_DEG_TO_IDX(90.0);
        }
        else
        {
            Player__InitGimmick(player, FALSE);
            Player__ChangeAction(player, PLAYER_ACTION_PISTON_01);

            player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            player->objWork.dir.x = FLOAT_DEG_TO_IDX(0.0);

            if (velX > FLOAT_TO_FX32(0.0))
                player->objWork.dir.y = -FLOAT_DEG_TO_IDX(22.5);
            else
                player->objWork.dir.y = FLOAT_DEG_TO_IDX(22.5);

            if (velY != FLOAT_TO_FX32(0.0))
                player->objWork.dir.z = FLOAT_DEG_TO_IDX(45.0);
            else
                player->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
        }

        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_IS_FALLING;
        player->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES);

        player->gimmickFlag |= PLAYER_GIMMICK_USE_CAMERA_CENTER_OFFSET | PLAYER_GIMMICK_HIDE_SUPERBOOST;
        player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN;

        if (velX > FLOAT_TO_FX32(0.0))
            player->gimmickCamGimmickCenterOffsetX = 64;
        else
            player->gimmickCamGimmickCenterOffsetX = -64;

        player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
        player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
        ObjRect__SetAttackStat(&player->colliders[1], OBS_RECT_WORK_ATTR_NONE, PLAYER_HITPOWER_VULNERABLE);

        player->objWork.position.x = other->objWork.position.x;
        player->objWork.position.y = other->objWork.position.y;
        player->objWork.position.z = FLOAT_TO_FX32(0.0);

        player->objWork.shakeTimer   = FLOAT_TO_FX32(8.0);
        player->objWork.hitstopTimer = FLOAT_TO_FX32(8.0);
        player->objWork.velocity.x   = velX;
        player->objWork.velocity.y   = velY;
        player->objWork.velocity.z   = velZ;
        player->objWork.userTimer    = delay;
        player->trickCooldownTimer   = 0;
        player->playerFlag &= ~PLAYER_FLAG_FINISHED_TRICK_COMBO;

        SetTaskState(&player->objWork, Player__State_LargePiston1);
    }
}

void Player__State_LargePiston1(Player *work)
{
    if (work->objWork.userTimer != 0)
    {
        work->objWork.userTimer = StageTask__DecrementBySpeed(work->objWork.userTimer);
    }
    else
    {
        if (MATH_ABS(work->objWork.velocity.x) > FLOAT_TO_FX32(3.25))
        {
            work->objWork.velocity.x = ObjSpdDownSet(work->objWork.velocity.x, FLOAT_TO_FX32(0.0625));
            if (MATH_ABS(work->objWork.velocity.x) <= FLOAT_TO_FX32(3.25))
            {
                if (work->objWork.velocity.x >= FLOAT_TO_FX32(0.0))
                    work->objWork.velocity.x = FLOAT_TO_FX32(3.25);
                else
                    work->objWork.velocity.x = -FLOAT_TO_FX32(3.25);
            }
        }
    }

    if (work->objWork.velocity.z > FLOAT_TO_FX32(5.5))
    {
        work->objWork.velocity.z = ObjSpdDownSet(work->objWork.velocity.z, FLOAT_TO_FX32(0.125));
        if (work->objWork.velocity.z <= FLOAT_TO_FX32(5.5))
            work->objWork.velocity.z = FLOAT_TO_FX32(5.5);
    }

    if (work->objWork.hitstopTimer == FLOAT_TO_FX32(0.0))
    {
        if ((work->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
            work->objWork.userWork = work->inputKeyPress;

        work->trickCooldownTimer++;
        if (work->trickCooldownTimer > 255)
            work->trickCooldownTimer = 255;

        if ((work->playerFlag & PLAYER_FLAG_FINISHED_TRICK_COMBO) == 0)
        {
            if (work->trickCooldownTimer > 24
                || (work->actionState < PLAYER_ACTION_TRICK_FINISH_H_01 || work->actionState > PLAYER_ACTION_TRICK_FINISH)
                       && (work->actionState < PLAYER_ACTION_TRICK_FINISH_H_SNOWBOARD_01 || work->actionState > PLAYER_ACTION_TRICK_FINISH_SNOWBOARD))
            {
                if (work->objWork.userWork != PAD_INPUT_FLAG_NONE)
                    Player__PerformTrick(work);
            }
        }
    }
    if (work->objWork.position.z >= FLOAT_TO_FX32(156.0))
    {
        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES;
        work->gimmickFlag &= ~(PLAYER_GIMMICK_HIDE_SUPERBOOST | PLAYER_GIMMICK_USE_CAMERA_CENTER_OFFSET);
        work->playerFlag &= PLAYER_FLAG_DISABLE_TENSION_DRAIN;

        work->gimmickCamGimmickCenterOffsetX = 0;
        work->objWork.velocity.z             = FLOAT_TO_FX32(0.0);
        work->objWork.dir.y                  = FLOAT_DEG_TO_IDX(0.0);

        Player__Action_Launch(work);
    }
}

void Player__Action_LargePiston2(Player *player, GameObjectTask *other, fx32 velX, fx32 velY, fx32 velZ, fx32 delay)
{
    if ((player->playerFlag & PLAYER_FLAG_DEATH) == 0 && StageTaskStateMatches(&player->objWork, Player__State_LargePiston1))
    {
        ObjRect__SetAttackStat(&player->colliders[1], OBS_RECT_WORK_ATTR_NONE, PLAYER_HITPOWER_VULNERABLE);

        if (player->actionState >= PLAYER_ACTION_TRICK_FINISH_V_01 && player->actionState <= PLAYER_ACTION_TRICK_FINISH)
        {
            Player__ChangeAction(player, PLAYER_ACTION_AIRRISE);
            player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

            if (velY != FLOAT_TO_FX32(0.0))
            {
                player->objWork.dir.x = FLOAT_DEG_TO_IDX(0.0);

                if (velX >= FLOAT_TO_FX32(0.0))
                {
                    player->objWork.dir.y = FLOAT_DEG_TO_IDX(45.0);
                    player->objWork.dir.z = FLOAT_DEG_TO_IDX(67.5);
                }
                else
                {
                    player->objWork.dir.y = FLOAT_DEG_TO_IDX(135.0);
                    player->objWork.dir.z = -FLOAT_DEG_TO_IDX(67.5);
                }
            }
            else
            {
                player->objWork.dir.x = FLOAT_DEG_TO_IDX(45.0);
                player->objWork.dir.y = FLOAT_DEG_TO_IDX(45.0);
                player->objWork.dir.z = FLOAT_DEG_TO_IDX(67.5);
            }
        }
        else
        {
            player->starComboCount = 0;
            player->gimmickFlag &= ~PLAYER_GIMMICK_ALLOW_TRICK_COMBO;

            Player__ChangeAction(player, PLAYER_ACTION_PISTON_02);
            player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

            player->objWork.dir.x = FLOAT_DEG_TO_IDX(0.0);

            if (velX >= FLOAT_TO_FX32(0.0))
                player->objWork.dir.y = FLOAT_DEG_TO_IDX(22.5);
            else
                player->objWork.dir.y = -FLOAT_DEG_TO_IDX(22.5);

            if (velY != FLOAT_TO_FX32(0.0))
                player->objWork.dir.z = FLOAT_DEG_TO_IDX(45.0);
            else
                player->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
        }

        player->objWork.shakeTimer   = FLOAT_TO_FX32(8.0);
        player->objWork.hitstopTimer = FLOAT_TO_FX32(8.0);

        player->objWork.velocity.x = velX;
        player->objWork.velocity.y = velY;
        player->objWork.velocity.z = velZ;
        player->objWork.userTimer  = delay;
        player->trickCooldownTimer = 0;
        player->playerFlag &= ~PLAYER_FLAG_FINISHED_TRICK_COMBO;

        SetTaskState(&player->objWork, Player__State_LargePiston2);
    }
}

void Player__State_LargePiston2(Player *work)
{
    if (work->objWork.hitstopTimer == FLOAT_TO_FX32(0.0))
    {
        if (work->objWork.userTimer != 0)
        {
            work->objWork.userTimer = StageTask__DecrementBySpeed(work->objWork.userTimer);
        }
        else
        {
            if (MATH_ABS(work->objWork.velocity.x) > FLOAT_TO_FX32(3.25))
            {
                work->objWork.velocity.x = ObjSpdDownSet(work->objWork.velocity.x, FLOAT_TO_FX32(0.046875));
                if (MATH_ABS(work->objWork.velocity.x) <= FLOAT_TO_FX32(3.25))
                {
                    if (work->objWork.velocity.x >= FLOAT_TO_FX32(0.0))
                        work->objWork.velocity.x = FLOAT_TO_FX32(3.25);
                    else
                        work->objWork.velocity.x = -FLOAT_TO_FX32(3.25);
                }
            }
        }

        if (work->objWork.velocity.z < -FLOAT_TO_FX32(3.5))
        {
            work->objWork.velocity.z = ObjSpdDownSet(work->objWork.velocity.z, FLOAT_TO_FX32(0.25));
            if (work->objWork.velocity.z >= -FLOAT_TO_FX32(3.5))
                work->objWork.velocity.z = -FLOAT_TO_FX32(3.5);
        }
    }

    if (work->objWork.hitstopTimer == FLOAT_TO_FX32(0.0))
    {
        if ((work->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
            work->objWork.userWork = work->inputKeyPress;

        work->trickCooldownTimer++;
        if (work->trickCooldownTimer > 255)
            work->trickCooldownTimer = 255;

        if ((work->playerFlag & PLAYER_FLAG_FINISHED_TRICK_COMBO) == 0)
        {
            if (work->trickCooldownTimer > 24
                || (work->actionState < PLAYER_ACTION_TRICK_FINISH_H_01 || work->actionState > PLAYER_ACTION_TRICK_FINISH)
                       && (work->actionState < PLAYER_ACTION_TRICK_FINISH_H_SNOWBOARD_01 || work->actionState > PLAYER_ACTION_TRICK_FINISH_SNOWBOARD))
            {
                if (work->objWork.userWork != PAD_INPUT_FLAG_NONE)
                    Player__PerformTrick(work);
            }
        }
    }

    if (work->objWork.position.z <= FLOAT_TO_FX32(0.0))
    {
        fx32 velX      = work->objWork.velocity.x;
        fx32 velY      = work->objWork.velocity.y;
        u32 playerFlag = work->playerFlag;

        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES;
        work->gimmickFlag &= ~(PLAYER_GIMMICK_HIDE_SUPERBOOST | PLAYER_GIMMICK_USE_CAMERA_CENTER_OFFSET);
        work->playerFlag &= ~PLAYER_FLAG_DISABLE_TENSION_DRAIN;

        work->gimmickCamGimmickCenterOffsetX = 0;
        work->objWork.velocity.z             = FLOAT_TO_FX32(0.0);
        work->objWork.dir.y                  = FLOAT_DEG_TO_IDX(0.0);

        Player__Action_Launch(work);

        work->overSpeedLimitTimer = 64;
        work->objWork.velocity.x  = 2 * velX;
        work->objWork.velocity.y  = velY;

        if (work->objWork.velocity.x >= FLOAT_TO_FX32(0.0))
            work->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
        else
            work->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;

        work->playerFlag |= playerFlag & PLAYER_FLAG_FINISHED_TRICK_COMBO | PLAYER_FLAG_ALLOW_TRICKS;
    }
}

void Player__Action_IcicleGrab(Player *player, GameObjectTask *other, s32 width)
{
    if ((player->playerFlag & PLAYER_FLAG_DEATH) == 0)
    {
        Player__InitPhysics(player);
        Player__InitGimmick(player, FALSE);
        Player__ChangeAction(player, PLAYER_ACTION_ICICLE);

        player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
        player->gimmickObj = other;
        player->objWork.moveFlag |=
            STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_IS_FALLING;
        player->gimmickFlag |= PLAYER_GIMMICK_HIDE_SUPERBOOST | PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_X;
        player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN;
        player->gimmickCamOffsetX = 0;
        player->objWork.dir.x = player->objWork.dir.y = player->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
        player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;

        ObjRect__SetAttackStat(&player->colliders[1], OBS_RECT_WORK_ATTR_NONE, PLAYER_HITPOWER_VULNERABLE);

        player->gimmick.icicleGrab.width = width;
        fx32 icicleY                     = other->objWork.position.y - FLOAT_TO_FX32(256.0);

        fx32 size;
        if (player->objWork.position.y > icicleY)
            size = FX_Div(68 * (player->gimmick.icicleGrab.width - (player->objWork.position.y - icicleY)), player->gimmick.icicleGrab.width);
        else
            size = FLOAT_TO_FX32(68.0);

        if (player->objWork.position.x <= other->objWork.position.x)
        {
            player->objWork.position.x       = other->objWork.position.x - (size >> 1);
            player->gimmick.icicleGrab.angle = FLOAT_DEG_TO_IDX(0.0);
        }
        else
        {
            player->objWork.position.x       = other->objWork.position.x + (size >> 1);
            player->gimmick.icicleGrab.angle = FLOAT_DEG_TO_IDX(180.0);
        }

        player->objWork.position.z = 0;
        player->objWork.velocity.x = player->objWork.velocity.y = 0;

        SetTaskState(&player->objWork, Player__State_IcicleGrab);
        PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_ICICLE_TURNING);
    }
}

void Player__State_IcicleGrab(Player *work)
{
    GameObjectTask *icicle = work->gimmickObj;
    if (icicle == NULL || (work->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
    {
        work->gimmickFlag &= ~(PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_X | PLAYER_GIMMICK_HIDE_SUPERBOOST);
        work->playerFlag &= ~PLAYER_FLAG_DISABLE_TENSION_DRAIN;
        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);
        work->objWork.dir.y     = FLOAT_DEG_TO_IDX(0.0);
        work->objWork.groundVel = FLOAT_TO_FX32(0.0);
        work->actionJump(work);

        work->playerFlag |= PLAYER_FLAG_USER_FLAG;
        work->objWork.velocity.y >>= 2;
        work->objWork.velocity.x = FLOAT_TO_FX32(3.0);

        if ((work->inputKeyDown & PAD_KEY_LEFT) != 0)
        {
            work->objWork.velocity.x = -work->objWork.velocity.x;
            work->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
        }
        work->overSpeedLimitTimer = 30;
        work->gimmickObj          = NULL;

        StopPlayerSfx(work, PLAYER_SEQPLAYER_COMMON);
        return;
    }

    work->objWork.prevPosition.x = work->objWork.position.x;
    work->objWork.prevPosition.y = work->objWork.position.y;

    work->objWork.velocity.y = ObjSpdUpSet(work->objWork.velocity.y, FLOAT_TO_FX32(0.5), FLOAT_TO_FX32(4.0));
    work->objWork.position.y += work->objWork.velocity.y;

    fx32 icicleY = icicle->objWork.position.y - FLOAT_TO_FX32(256.0);

    fx32 size;
    if (work->objWork.position.y > icicleY)
        size = FX_Div(68 * (work->gimmick.icicleGrab.width - (work->objWork.position.y - icicleY)), work->gimmick.icicleGrab.width);
    else
        size = FLOAT_TO_FX32(68.0);

    if (size <= FLOAT_TO_FX32(2.0))
    {
        work->gimmickFlag &= ~(PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_X | PLAYER_GIMMICK_HIDE_SUPERBOOST);
        work->playerFlag &= ~PLAYER_FLAG_DISABLE_TENSION_DRAIN;
        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);
        work->objWork.dir.y      = FLOAT_DEG_TO_IDX(0.0);
        work->objWork.velocity.x = work->objWork.groundVel = FLOAT_TO_FX32(0.0);
        work->gimmickObj                                   = NULL;

        StopPlayerSfx(work, PLAYER_SEQPLAYER_COMMON);
        Player__Action_Launch(work);
    }
    else
    {
        work->gimmick.icicleGrab.angle += MultiplyFX(-64, (FLOAT_TO_FX32(68.0) - size)) - 128;
        work->objWork.dir.y = work->gimmick.icicleGrab.angle;

        fx32 radius              = size >> 1;
        work->objWork.position.x = icicle->objWork.position.x + MultiplyFX(radius, CosFX((s32)(u16)(s32)(work->objWork.dir.y + FLOAT_DEG_TO_IDX(180.0))));
        work->objWork.position.z = MultiplyFX(radius, SinFX((s32)(u16)(s32)(work->objWork.dir.y + FLOAT_DEG_TO_IDX(180.0))));

        work->objWork.move.x = work->objWork.position.x - work->objWork.prevPosition.x;
        work->objWork.move.y = work->objWork.position.y - work->objWork.prevPosition.y;
        work->objWork.move.z = work->objWork.position.z - work->objWork.prevPosition.z;
    }
}

void Player__Action_IceSlide(Player *player, s32 _unused)
{
    if ((player->playerFlag & PLAYER_FLAG_DEATH) == 0 && !StageTaskStateMatches(&player->objWork, Player__State_IceSlide))
    {
        Player__InitGimmick(player, FALSE);
        Player__ChangeAction(player, PLAYER_ACTION_ICE_SLIDE);
        player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
        ObjRect__SetAttackStat(&player->colliders[1], OBS_RECT_WORK_ATTR_NONE, PLAYER_HITPOWER_VULNERABLE);

        if (MATH_ABS(player->objWork.velocity.x) < MATH_ABS(player->objWork.groundVel))
            player->objWork.velocity.x = player->objWork.groundVel;

        Player__Action_LandOnGround(player, player->objWork.dir.z);

        if (player->objWork.groundVel == FLOAT_TO_FX32(0.0))
        {
            if ((player->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
                player->objWork.groundVel = -FLOAT_TO_FX32(1.0);
            else
                player->objWork.groundVel = FLOAT_TO_FX32(1.0);
        }
        else
        {
            player->objWork.groundVel = MATH_ABS(player->objWork.groundVel);

            if (player->objWork.groundVel < FLOAT_TO_FX32(1.0))
                player->objWork.groundVel = FLOAT_TO_FX32(1.0);

            if (player->objWork.dir.z > FLOAT_DEG_TO_IDX(22.5) && player->objWork.dir.z < FLOAT_DEG_TO_IDX(337.5))
            {
                if (player->objWork.dir.z > FLOAT_DEG_TO_IDX(180.0))
                {
                    player->objWork.velocity.x = -player->objWork.velocity.x;
                    player->objWork.groundVel  = -player->objWork.groundVel;
                    if ((player->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) == 0)
                    {
                        player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL;
                        player->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
                    }
                }
                else
                {
                    if ((player->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
                    {
                        player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL;
                        player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
                    }
                }
            }
            else
            {
                if ((player->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
                {
                    player->objWork.velocity.x = -player->objWork.velocity.x;
                    player->objWork.groundVel  = -player->objWork.groundVel;
                }
            }
        }

        SetTaskState(&player->objWork, Player__State_IceSlide);
        PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_ICELAND);
    }
}

void Player__State_IceSlide(Player *player)
{
    if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL) != 0)
        player->objWork.displayFlag ^= DISPLAY_FLAG_FLIP_X;

    if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) == 0)
    {
        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_IS_FALLING;
        player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_USE_SLOPE_ACCELERATION;

        player->objWork.velocity.x = MultiplyFX(player->objWork.groundVel, CosFX(player->objWork.dir.z));
        player->objWork.velocity.y = MultiplyFX(player->objWork.groundVel, SinFX(player->objWork.dir.z));

        if (player->objWork.velocity.x > -FLOAT_TO_FX32(2.0) && player->objWork.velocity.x < FLOAT_TO_FX32(2.0))
        {
            if ((player->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
                player->objWork.velocity.x = -FLOAT_TO_FX32(2.0);
            else
                player->objWork.velocity.x = FLOAT_TO_FX32(2.0);
        }

        player->gimmick.iceSlide.spinSpeed = FLOAT_TO_FX32(0.625);
        Player__ChangeAction(player, PLAYER_ACTION_JUMPFALL);
        player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
        SetTaskState(&player->objWork, Player__State_IceSlideLaunch);
        StopPlayerSfx(player, PLAYER_SEQPLAYER_COMMON);
    }

    if ((player->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
        player->objWork.groundVel = ObjSpdUpSet(player->objWork.groundVel, -FLOAT_TO_FX32(0.5), FLOAT_TO_FX32(8.0));
    else
        player->objWork.groundVel = ObjSpdUpSet(player->objWork.groundVel, FLOAT_TO_FX32(0.5), FLOAT_TO_FX32(8.0));
}

void Player__State_IceSlideLaunch(Player *work)
{
    if ((work->inputKeyPress & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_R)) != 0)
    {
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_USE_SLOPE_ACCELERATION;
        work->playerFlag |= PLAYER_FLAG_ALLOW_TRICKS | PLAYER_FLAG_USER_FLAG;
        SetTaskState(&work->objWork, Player__State_Air);
        work->objWork.userTimer  = 0;
        work->objWork.userWork   = 0;
        work->trickCooldownTimer = 0;
        work->objWork.dir.z      = FLOAT_DEG_TO_IDX(0.0);

        if ((work->inputKeyPress & PAD_BUTTON_R) != 0)
        {
            if ((work->inputKeyDown & PAD_KEY_UP) != 0)
            {
                Player__Action_TrickFinisherVertical(work);
            }
            else
            {
                if ((work->inputKeyDown & PAD_KEY_RIGHT) != 0)
                {
                    work->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
                }
                else if ((work->inputKeyDown & PAD_KEY_LEFT) != 0)
                {
                    work->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
                }
                Player__Action_TrickFinisherHorizontal(work);
            }
        }
        else
        {
            Player__PerformTrick(work);
        }
    }
    else if (work->objWork.move.y > FLOAT_TO_FX32(2.0) && (work->objWork.dir.z < FLOAT_DEG_TO_IDX(22.5) || work->objWork.dir.z > FLOAT_DEG_TO_IDX(337.5)))
    {
        work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES;
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_USE_SLOPE_ACCELERATION;
        work->objWork.dir.z     = FLOAT_DEG_TO_IDX(0.0);
        work->objWork.groundVel = FLOAT_TO_FX32(0.0);

        fx32 velX = work->objWork.velocity.x;
        fx32 velY = work->objWork.velocity.y;
        Player__Action_Launch(work);
        work->objWork.velocity.x = velX;
        work->objWork.velocity.y = velY;
    }
    else
    {
        if ((work->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
        {
            work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_USE_SLOPE_ACCELERATION;
            work->objWork.dir.z     = FLOAT_DEG_TO_IDX(0.0);
            work->objWork.groundVel = work->objWork.velocity.x;
            Player__Action_LandOnGround(work, FLOAT_DEG_TO_IDX(0.0));
            work->actionGroundIdle(work);
        }
        else
        {
            work->gimmick.iceSlide.spinSpeed -= FLOAT_DEG_TO_IDX(0.087890625);
            if (work->gimmick.iceSlide.spinSpeed < FLOAT_DEG_TO_IDX(5.625))
                work->gimmick.iceSlide.spinSpeed = FLOAT_DEG_TO_IDX(5.625);

            fx32 spinSpeed = MultiplyFX(work->gimmick.iceSlide.spinSpeed, g_obj.speed);
            if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
                work->objWork.dir.z += (u16)spinSpeed;
            else
                work->objWork.dir.z -= (u16)spinSpeed;

            if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
            {
                if ((work->inputKeyDown & PAD_KEY_LEFT) != 0)
                {
                    work->objWork.velocity.x = ObjSpdUpSet(work->objWork.velocity.x, -FLOAT_TO_FX32(0.0625), FLOAT_TO_FX32(6.0));
                }
                else if ((work->inputKeyDown & PAD_KEY_RIGHT) != 0)
                {
                    work->objWork.velocity.x = ObjSpdDownSet(work->objWork.velocity.x, FLOAT_TO_FX32(0.0625));
                }
            }
            else
            {
                if ((work->inputKeyDown & PAD_KEY_RIGHT) != 0)
                {
                    work->objWork.velocity.x = ObjSpdUpSet(work->objWork.velocity.x, FLOAT_TO_FX32(0.0625), FLOAT_TO_FX32(6.0));
                }
                else if ((work->inputKeyDown & PAD_KEY_LEFT) != 0)
                {
                    work->objWork.velocity.x = ObjSpdDownSet(work->objWork.velocity.x, FLOAT_TO_FX32(0.0625));
                }
            }
        }
    }
}

void Player__Action_EnableSnowboard(Player *player, s32 type)
{
    player->gimmickFlag |= PLAYER_GIMMICK_SNOWBOARD;

    switch (type)
    {
        case 0:
            Player__Action_Launch(player);
            break;

        case 1:
            player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
            player->actionGroundIdle(player);
            break;
    }
}

void Player__Action_LoseSnowboard(Player *player)
{
    player->gimmickFlag &= ~PLAYER_GIMMICK_SNOWBOARD;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_USE_SLOPE_ACCELERATION;

    if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
    {
        fx32 velX = player->objWork.groundVel;
        if (player->objWork.velocity.x >= velX)
            velX = player->objWork.velocity.x;

        if (velX < FLOAT_TO_FX32(4.5))
            velX = FLOAT_TO_FX32(4.5);
        Player__Action_JumpDashLaunch(player, velX, -FLOAT_TO_FX32(6.0));
    }
    else
    {
        if (player->objWork.velocity.y < FLOAT_TO_FX32(0.0))
        {
            Player__ChangeAction(player, PLAYER_ACTION_JUMPDASH_01);
        }
        else
        {
            Player__ChangeAction(player, PLAYER_ACTION_JUMPDASH_02);
        }
    }
}

void Player__Action_Flipboard(Player *player, fx32 velX, fx32 velY)
{
    Player__Gimmick_201B418(player, velX, velY, TRUE);
}

void Player__Action_DiveStandStood(Player *player, GameObjectTask *other)
{
    if ((player->playerFlag & PLAYER_FLAG_DEATH) == 0)
    {
        Player__InitGimmick(player, FALSE);

        if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) != 0)
        {
            Player__Action_LandOnGround(player, FLOAT_DEG_TO_IDX(0.0));
            player->actionGroundIdle(player);
        }

        player->gimmickObj = other;

        if (StageTaskStateMatches(&player->objWork, Player__State_GroundIdle))
        {
            SetTaskState(&player->objWork, Player__State_DiveStand_GroundIdle);
        }
        else if (StageTaskStateMatches(&player->objWork, Player__State_GroundMove))
        {
            SetTaskState(&player->objWork, Player__State_DiveStand_GroundMove);
        }
        else if (StageTaskStateMatches(&player->objWork, Player__State_Roll))
        {
            SetTaskState(&player->objWork, Player__State_DiveStand_Roll);
        }

        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    }
}

void Player__UpdateDiveStandState(Player *player)
{
    if (StageTaskStateMatches(&player->objWork, Player__State_GroundIdle))
    {
        SetTaskState(&player->objWork, Player__State_DiveStand_GroundMove);
    }
    else if (StageTaskStateMatches(&player->objWork, Player__State_GroundMove))
    {
        SetTaskState(&player->objWork, Player__State_DiveStand_GroundIdle);
    }
    else if (StageTaskStateMatches(&player->objWork, Player__State_Roll))
    {
        SetTaskState(&player->objWork, Player__State_DiveStand_Roll);
    }
    else if (StageTaskStateMatches(&player->objWork, Player__State_Spindash))
    {
        SetTaskState(&player->objWork, Player__State_DiveStand_Spindash);
    }
    else if (StageTaskStateMatches(&player->objWork, Player__State_Crouch))
    {
        SetTaskState(&player->objWork, Player__State_DiveStand_Crouch);
    }
    else
    {
        DiveStand__Func_2169F6C((DiveStand *)player->gimmickObj);

        player->gimmickObj = NULL;
        player->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);
    }
}

void Player__HandleDiveStandStood(Player *player)
{
    GameObjectTask *diveStand = player->gimmickObj;

    player->objWork.move.y += (diveStand->objWork.userTimer - FLOAT_TO_FX32(13.0)) - player->objWork.position.y;
    player->objWork.position.y = diveStand->objWork.userTimer - FLOAT_TO_FX32(13.0);
}

void Player__State_DiveStand_GroundMove(Player *work)
{
    GameObjectTask *diveStand = work->gimmickObj;

    if (diveStand == NULL ||                                                                                                           // check if divestand is invalid
        diveStand->mapObject->id == MAPOBJECT_143 && work->objWork.position.x + FLOAT_TO_FX32(16.0) < diveStand->objWork.position.x || // check if player is off the divestand
        diveStand->mapObject->id == MAPOBJECT_149 && work->objWork.position.x - FLOAT_TO_FX32(16.0) > diveStand->objWork.position.x)
    {
        work->gimmickObj = NULL;
        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);
        SetTaskState(&work->objWork, Player__State_GroundIdle);
        Player__State_GroundIdle(work);
    }
    else
    {
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
        work->objWork.dir.z = work->gimmickObj->objWork.userWork;

        Player__HandleDiveStandStood(work);

        StageTaskState prevState = work->objWork.state;
        Player__State_GroundIdle(work);
        if (work->objWork.state != prevState)
            Player__UpdateDiveStandState(work);
    }
}

void Player__State_DiveStand_GroundIdle(Player *work)
{
    GameObjectTask *diveStand = work->gimmickObj;

    if (diveStand == NULL ||                                                                                                           // check if divestand is invalid
        diveStand->mapObject->id == MAPOBJECT_143 && work->objWork.position.x + FLOAT_TO_FX32(16.0) < diveStand->objWork.position.x || // check if player is off the divestand
        diveStand->mapObject->id == MAPOBJECT_149 && work->objWork.position.x - FLOAT_TO_FX32(16.0) > diveStand->objWork.position.x)
    {
        work->gimmickObj = NULL;
        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);
        SetTaskState(&work->objWork, Player__State_GroundMove);
        Player__State_GroundMove(work);
    }
    else
    {
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
        work->objWork.dir.z = work->gimmickObj->objWork.userWork;

        Player__HandleDiveStandStood(work);

        StageTaskState prevState = work->objWork.state;
        Player__State_GroundMove(work);
        if (work->objWork.state != prevState)
            Player__UpdateDiveStandState(work);
    }
}

void Player__State_DiveStand_Roll(Player *work)
{
    GameObjectTask *diveStand = work->gimmickObj;

    if (diveStand == NULL ||                                                                                                           // check if divestand is invalid
        diveStand->mapObject->id == MAPOBJECT_143 && work->objWork.position.x + FLOAT_TO_FX32(16.0) < diveStand->objWork.position.x || // check if player is off the divestand
        diveStand->mapObject->id == MAPOBJECT_149 && work->objWork.position.x - FLOAT_TO_FX32(16.0) > diveStand->objWork.position.x)
    {
        work->gimmickObj = NULL;
        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);
        SetTaskState(&work->objWork, Player__State_Roll);
        Player__State_Roll(work);
    }
    else
    {
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
        work->objWork.dir.z = work->gimmickObj->objWork.userWork;

        Player__HandleDiveStandStood(work);

        StageTaskState prevState = work->objWork.state;
        Player__State_Roll(work);
        if (work->objWork.state != prevState)
            Player__UpdateDiveStandState(work);
    }
}

void Player__State_DiveStand_Spindash(Player *work)
{
    GameObjectTask *diveStand = work->gimmickObj;

    if (diveStand == NULL ||                                                                                                           // check if divestand is invalid
        diveStand->mapObject->id == MAPOBJECT_143 && work->objWork.position.x + FLOAT_TO_FX32(16.0) < diveStand->objWork.position.x || // check if player is off the divestand
        diveStand->mapObject->id == MAPOBJECT_149 && work->objWork.position.x - FLOAT_TO_FX32(16.0) > diveStand->objWork.position.x)
    {
        work->gimmickObj = NULL;
        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);
        SetTaskState(&work->objWork, Player__State_Spindash);
        Player__State_Spindash(work);
    }
    else
    {
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
        work->objWork.dir.z = work->gimmickObj->objWork.userWork;

        Player__HandleDiveStandStood(work);

        StageTaskState prevState = work->objWork.state;
        Player__State_Spindash(work);
        if (work->objWork.state != prevState)
            Player__UpdateDiveStandState(work);
    }
}

void Player__State_DiveStand_Crouch(Player *work)
{
    GameObjectTask *diveStand = work->gimmickObj;

    if (diveStand == NULL ||                                                                                                           // check if divestand is invalid
        diveStand->mapObject->id == MAPOBJECT_143 && work->objWork.position.x + FLOAT_TO_FX32(16.0) < diveStand->objWork.position.x || // check if player is off the divestand
        diveStand->mapObject->id == MAPOBJECT_149 && work->objWork.position.x - FLOAT_TO_FX32(16.0) > diveStand->objWork.position.x)
    {
        work->gimmickObj = NULL;
        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);
        SetTaskState(&work->objWork, Player__State_Crouch);
        Player__State_Crouch(work);
    }
    else
    {
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
        work->objWork.dir.z = work->gimmickObj->objWork.userWork;

        Player__HandleDiveStandStood(work);

        StageTaskState prevState = work->objWork.state;
        Player__State_Crouch(work);
        if (work->objWork.state != prevState)
            Player__UpdateDiveStandState(work);
    }
}

void Player__Action_DiveStandGrab(Player *player, GameObjectTask *other)
{
    if ((player->playerFlag & PLAYER_FLAG_DEATH) != 0)
        return;

    if (player->gimmickObj != other || StageTaskStateMatches(&player->objWork, Player__State_DiveStandGrab))
        return;

    if ((player->gimmickFlag & PLAYER_GIMMICK_SNOWBOARD) == 0)
    {
        Player__ChangeAction(player, PLAYER_ACTION_DIVING_BOARD);
    }
    else
    {
        Player__ChangeAction(player, PLAYER_ACTION_DIVING_BOARD_SNOWBOARD);
        ChangePlayerSnowboardAction(player, PLAYERSNOWBOARD_ACTION_DIVING_BOARD);
    }

    player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    ObjRect__SetAttackStat(&player->colliders[1], OBS_RECT_WORK_ATTR_NONE, PLAYER_HITPOWER_VULNERABLE);
    player->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);

    if (other->mapObject->id == MAPOBJECT_143)
        player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
    else
        player->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;

    player->objWork.position.x = other->objWork.prevPosition.x;
    player->objWork.position.y = other->objWork.prevPosition.y + FLOAT_TO_FX32(2.0);

    SetTaskState(&player->objWork, Player__State_DiveStandGrab);

    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
}

void Player__State_DiveStandGrab(Player *work)
{
    GameObjectTask *diveStand = work->gimmickObj;

    if (diveStand == NULL)
    {
        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);
        Player__Action_Launch(work);
    }
    else
    {
        work->objWork.prevPosition.x = work->objWork.position.x;
        work->objWork.prevPosition.y = work->objWork.position.y;

        work->objWork.position.x = diveStand->objWork.prevPosition.x;
        work->objWork.position.y = diveStand->objWork.prevPosition.y + FLOAT_TO_FX32(2.0);

        work->objWork.move.x = work->objWork.position.x - work->objWork.prevPosition.x;
        work->objWork.move.y = work->objWork.position.y - work->objWork.prevPosition.y;
    }
}

void Player__Action_DiveStandLaunch(Player *player, GameObjectTask *other, fx32 velX, fx32 velY)
{
    if (player->gimmickObj == other)
        player->gimmickObj = NULL;

    Player__Action_GimmickLaunch(player, velX, velY);
    PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_SPRING);
}

// The half pipe: the player swings from side to side under its mouth, keeping these in the gimmick's values
#define PLAYER_HALFPIPE_TOP_Y(player)      (player)->gimmick.value1 // height of the mouth
#define PLAYER_HALFPIPE_DEPTH(player)      (player)->gimmick.value2 // how deep this swing goes
#define PLAYER_HALFPIPE_WOBBLE(player)     (player)->gimmick.value3 // angle of a small ripple on the depth
#define PLAYER_HALFPIPE_SPEED(player)      (player)->gimmick.value4 // ground speed at the last turn
#define PLAYER_HALFPIPE_MIN_SPEED          FLOAT_TO_FX32(2.0)
#define PLAYER_HALFPIPE_DEPTH_PER_SPEED    52
#define PLAYER_HALFPIPE_DEPTH_MIN          FLOAT_TO_FX32(64.0)  // shallower swings have no turn of the model
#define PLAYER_HALFPIPE_DEPTH_TRICKS       FLOAT_TO_FX32(128.0) // from this depth on tricks can be done
#define PLAYER_HALFPIPE_BULGE_MAX          FLOAT_TO_FX32(80.0)  // how far towards the screen the swing reaches
#define PLAYER_HALFPIPE_ADVANCE            0x1998               //? about 1.6 pixels a frame along the pipe
#define PLAYER_HALFPIPE_TRICK_WAIT         24                   // frames before a trick is shown over a finisher
#define PLAYER_HALFPIPE_COOLDOWN_MAX       0xFF

enum PlayerHalfpipeStep_
{
    PLAYER_HALFPIPE_STEP_DROP,
    PLAYER_HALFPIPE_STEP_SWING_DEEP,
    PLAYER_HALFPIPE_STEP_RISE,
    PLAYER_HALFPIPE_STEP_STOPPED,
};

// Steps of being hauled aboard the mine truck
enum PlayerEnterTruckStep_
{
    PLAYER_ENTERTRUCK_STEP_HANG,
    PLAYER_ENTERTRUCK_STEP_SWING,
    PLAYER_ENTERTRUCK_STEP_FLY,
    PLAYER_ENTERTRUCK_STEP_LAND,
};

// Drops the player into a half pipe, going the way they were going; `flag` marks the pipe for the steps that follow
NONMATCH_FUNC void Player__Action_EnterHalfpipe(Player *player, GameObjectTask *other, BOOL flag)
{
#ifdef NON_MATCHING
    if ((player->playerFlag & PLAYER_FLAG_DEATH) != 0)
        return;

    if (player->objWork.state == (StageTaskState)Player__State_Halfpipe)
        return;

    Player__InitPhysics(player);
    Player__InitGimmick(player, FALSE);
    ObjRect__SetAttackStat(&player->colliders[1], OBS_RECT_WORK_ATTR_NONE, OBS_RECT_WORK_ATTR_NONE);

    player->gimmickFlag |= PLAYER_GIMMICK_HIDE_SUPERBOOST;
    player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;

    PLAYER_HALFPIPE_TOP_Y(player) = player->objWork.position.y;

    if (player->objWork.groundVel > 0 || (player->objWork.groundVel == 0 && (player->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) == 0))
    {
        player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;

        if (player->objWork.groundVel < PLAYER_HALFPIPE_MIN_SPEED)
            player->objWork.groundVel = PLAYER_HALFPIPE_MIN_SPEED;
    }
    else
    {
        player->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
        player->playerFlag |= PLAYER_FLAG_USER_FLAG;

        if (player->objWork.groundVel > -PLAYER_HALFPIPE_MIN_SPEED)
            player->objWork.groundVel = -PLAYER_HALFPIPE_MIN_SPEED;
    }

    if (flag)
        player->playerFlag |= PLAYER_FLAG_USER_FLAG;

    PLAYER_HALFPIPE_DEPTH(player) = PLAYER_HALFPIPE_DEPTH_PER_SPEED * MATH_ABS(player->objWork.groundVel);
    PLAYER_HALFPIPE_SPEED(player) = player->objWork.groundVel;
    player->objWork.userTimer     = PLAYER_HALFPIPE_STEP_DROP;
    PLAYER_HALFPIPE_WOBBLE(player) = FLOAT_DEG_TO_IDX(270.0);

    if ((player->gimmickFlag & PLAYER_GIMMICK_SNOWBOARD) == 0)
    {
        Player__ChangeAction(player, PLAYER_ACTION_30);
    }
    else
    {
        Player__ChangeAction(player, PLAYER_ACTION_WALK_SNOWBOARD);
        ChangePlayerSnowboardAction(player, PLAYERSNOWBOARD_ACTION_WALK);
    }

    player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    SetTaskState(&player->objWork, Player__State_Halfpipe);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r1, [r5, #0x5d8]
	mov r4, r2
	tst r1, #0x400
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r2, [r5, #0xf4]
	ldr r1, =Player__State_Halfpipe
	cmp r2, r1
	ldmeqia sp!, {r3, r4, r5, pc}
	bl Player__InitPhysics
	mov r0, r5
	mov r1, #0
	bl Player__InitGimmick
	mov r1, #0
	mov r2, r1
	add r0, r5, #0x550
	bl ObjRect__SetAttackStat
	ldr r0, [r5, #0x5dc]
	orr r0, r0, #0x20000
	str r0, [r5, #0x5dc]
	ldr r0, [r5, #0x5d8]
	orr r0, r0, #0x100000
	str r0, [r5, #0x5d8]
	ldr r0, [r5, #0x1c]
	orr r0, r0, #0x2300
	str r0, [r5, #0x1c]
	ldr r0, [r5, #0x48]
	str r0, [r5, #0x6f0]
	ldr r0, [r5, #0xc8]
	cmp r0, #0
	bgt _0202050C
	bne _0202052C
	ldr r0, [r5, #0x20]
	tst r0, #1
	bne _0202052C
_0202050C:
	ldr r0, [r5, #0x20]
	bic r0, r0, #1
	str r0, [r5, #0x20]
	ldr r0, [r5, #0xc8]
	cmp r0, #0x2000
	movlt r0, #0x2000
	strlt r0, [r5, #0xc8]
	b _02020558
_0202052C:
	ldr r1, [r5, #0x20]
	mov r0, #0x2000
	orr r1, r1, #1
	str r1, [r5, #0x20]
	ldr r1, [r5, #0x5d8]
	rsb r0, r0, #0
	orr r1, r1, #1
	str r1, [r5, #0x5d8]
	ldr r1, [r5, #0xc8]
	cmp r1, r0
	strgt r0, [r5, #0xc8]
_02020558:
	cmp r4, #0
	ldrne r0, [r5, #0x5d8]
	orrne r0, r0, #1
	strne r0, [r5, #0x5d8]
	ldr r1, [r5, #0xc8]
	cmp r1, #0
	rsblt r1, r1, #0
	mov r0, r1, lsl #4
	add r0, r0, r1, lsl #5
	add r0, r0, r1, lsl #2
	str r0, [r5, #0x6f4]
	ldr r1, [r5, #0xc8]
	mov r0, #0
	str r1, [r5, #0x6fc]
	str r0, [r5, #0x2c]
	mov r0, #0xc000
	str r0, [r5, #0x6f8]
	ldr r0, [r5, #0x5dc]
	tst r0, #0x800
	mov r0, r5
	bne _020205B8
	mov r1, #0x30
	bl Player__ChangeAction
	b _020205CC
_020205B8:
	mov r1, #0x41
	bl Player__ChangeAction
	mov r0, r5
	mov r1, #3
	bl ChangePlayerSnowboardAction
_020205CC:
	ldr r1, [r5, #0x20]
	ldr r0, =Player__State_Halfpipe
	orr r1, r1, #4
	str r1, [r5, #0x20]
	str r0, [r5, #0xf4]
	ldmia sp!, {r3, r4, r5, pc}

// clang-format on
#endif
}

// Swings the player through the half pipe: down the wall, across the bottom with room for tricks and up to the turn
NONMATCH_FUNC void Player__State_Halfpipe(Player *work)
{
#ifdef NON_MATCHING
    work->objWork.prevPosition.x = work->objWork.position.x;
    work->objWork.prevPosition.y = work->objWork.position.y;
    work->objWork.prevPosition.z = work->objWork.position.z;

    Player__Func_2020DB8(work);

    fx32 speed = PLAYER_HALFPIPE_SPEED(work);
    if (speed > FLOAT_TO_FX32(1.0) && MATH_ABS(work->objWork.groundVel) < MATH_ABS(speed >> 1))
        work->objWork.groundVel = speed >> 1;
    else if (speed > FLOAT_TO_FX32(4.0) && MATH_ABS(work->objWork.groundVel) > MATH_ABS(speed << 1))
        work->objWork.groundVel = speed << 1;

    PLAYER_HALFPIPE_WOBBLE(work) += FLOAT_DEG_TO_IDX(2.25);

    if (work->objWork.groundVel > 0)
        work->objWork.position.x += PLAYER_HALFPIPE_ADVANCE;
    else if (work->objWork.groundVel < 0)
        work->objWork.position.x -= PLAYER_HALFPIPE_ADVANCE;
    else if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) == 0)
        work->objWork.position.x += PLAYER_HALFPIPE_ADVANCE;
    else
        work->objWork.position.x -= PLAYER_HALFPIPE_ADVANCE;

    fx32 depth = PLAYER_HALFPIPE_DEPTH(work) >> 1;
    depth += MultiplyFX(SinFX((u16)PLAYER_HALFPIPE_WOBBLE(work)), depth);
    if (depth < 0)
        depth = 0;

    work->objWork.position.y = PLAYER_HALFPIPE_TOP_Y(work) - depth;
    work->objWork.move.x     = work->objWork.position.x - work->objWork.prevPosition.x;
    work->objWork.move.y     = work->objWork.position.y - work->objWork.prevPosition.y;

    switch (work->objWork.userTimer)
    {
        case PLAYER_HALFPIPE_STEP_DROP:
            work->objWork.dir.x = Math__Func_207B14C(FX_Div(MT_MATH_MIN(depth, PLAYER_HALFPIPE_DEPTH_MIN), PLAYER_HALFPIPE_DEPTH_MIN));
            if ((work->playerFlag & PLAYER_FLAG_USER_FLAG) != 0)
                work->objWork.dir.x = -work->objWork.dir.x;

            Player__Func_2020C00(work, depth);

            if (depth >= PLAYER_HALFPIPE_DEPTH_TRICKS)
            {
                work->objWork.userTimer = PLAYER_HALFPIPE_STEP_SWING_DEEP;

                if ((work->gimmickFlag & PLAYER_GIMMICK_SNOWBOARD) != 0)
                {
                    Player__ChangeAction(work, PLAYER_ACTION_JUMP_SNOWBOARD_01);
                    ChangePlayerSnowboardAction(work, PLAYERSNOWBOARD_ACTION_JUMP_01);
                }

                work->objWork.userWork   = 0;
                work->trickCooldownTimer = 0;
                work->playerFlag &= ~PLAYER_FLAG_FINISHED_TRICK_COMBO;
            }

            if (work->objWork.move.y >= 0)
                work->objWork.userTimer = PLAYER_HALFPIPE_STEP_RISE;

            work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
            break;

        case PLAYER_HALFPIPE_STEP_SWING_DEEP:
            if ((work->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
                work->objWork.userWork = work->inputKeyPress;

            if (depth <= PLAYER_HALFPIPE_DEPTH_TRICKS)
            {
                work->objWork.userTimer = PLAYER_HALFPIPE_STEP_RISE;

                if ((work->gimmickFlag & PLAYER_GIMMICK_SNOWBOARD) == 0)
                {
                    Player__ChangeAction(work, PLAYER_ACTION_30);
                }
                else
                {
                    Player__ChangeAction(work, PLAYER_ACTION_WALK_SNOWBOARD);
                    ChangePlayerSnowboardAction(work, PLAYERSNOWBOARD_ACTION_WALK);
                }

                work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            }
            else if ((work->inputKeyPress & PAD_BUTTON_R) != 0 && (work->inputKeyDown & PAD_KEY_UP) != 0)
            {
                Player__Action_ExitHalfpipe(work);
                work->actionJump(work);
                Player__Action_TrickFinisherVertical(work);
                return;
            }
            else if ((work->inputKeyPress & PAD_BUTTON_R) != 0)
            {
                Player__Action_ExitHalfpipe(work);
                work->actionJump(work);
                Player__Action_TrickFinisherHorizontal(work);
                return;
            }
            else
            {
                work->trickCooldownTimer++;
                if (work->trickCooldownTimer > PLAYER_HALFPIPE_COOLDOWN_MAX)
                    work->trickCooldownTimer = PLAYER_HALFPIPE_COOLDOWN_MAX;

                if ((work->playerFlag & PLAYER_FLAG_FINISHED_TRICK_COMBO) == 0)
                {
                    if (work->trickCooldownTimer > PLAYER_HALFPIPE_TRICK_WAIT
                        || !((work->actionState >= PLAYER_ACTION_TRICK_FINISH_H_01 && work->actionState <= PLAYER_ACTION_TRICK_FINISH)
                             || (work->actionState >= PLAYER_ACTION_TRICK_FINISH_H_SNOWBOARD_01 && work->actionState <= PLAYER_ACTION_TRICK_FINISH_SNOWBOARD)))
                    {
                        if (work->objWork.userWork != 0)
                            Player__PerformTrick(work);
                    }
                }

                if (work->objWork.move.y <= 0)
                    work->objWork.dir.x = ObjRoopMove16(work->objWork.dir.x, FLOAT_DEG_TO_IDX(0.0), FLOAT_DEG_TO_IDX(2.8125));
                else
                    work->objWork.dir.x = ObjRoopMove16(work->objWork.dir.x, (work->playerFlag & PLAYER_FLAG_USER_FLAG) != 0 ? FLOAT_DEG_TO_IDX(270.0) : FLOAT_DEG_TO_IDX(90.0),
                                                        FLOAT_DEG_TO_IDX(2.8125));
            }

            Player__Func_2020C00(work, depth);
            work->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
            break;

        case PLAYER_HALFPIPE_STEP_RISE:
            work->objWork.dir.x = Math__Func_207B14C(FX_Div(MT_MATH_MIN(depth, PLAYER_HALFPIPE_DEPTH_MIN), PLAYER_HALFPIPE_DEPTH_MIN));
            if ((work->playerFlag & PLAYER_FLAG_USER_FLAG) != 0)
                work->objWork.dir.x = -work->objWork.dir.x;

            Player__Func_2020C00(work, depth);

            if (work->objWork.move.y <= 0)
            {
                if (MATH_ABS(work->objWork.groundVel) >= FLOAT_TO_FX32(0.03125))
                {
                    work->objWork.userTimer = PLAYER_HALFPIPE_STEP_DROP;
                }
                else
                {
                    work->objWork.userTimer = PLAYER_HALFPIPE_STEP_STOPPED;
                    work->objWork.groundVel = 0;
                }

                PLAYER_HALFPIPE_SPEED(work) = work->objWork.groundVel;
                work->playerFlag ^= PLAYER_FLAG_USER_FLAG;

                fx32 reach                  = MT_MATH_MIN(MATH_ABS(work->objWork.groundVel), work->topSpeed_Boost);
                PLAYER_HALFPIPE_DEPTH(work) = PLAYER_HALFPIPE_DEPTH_PER_SPEED * reach;
            }

            work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
            break;

        case PLAYER_HALFPIPE_STEP_STOPPED:
            if (work->objWork.groundVel != 0)
            {
                work->objWork.userTimer     = PLAYER_HALFPIPE_STEP_DROP;
                PLAYER_HALFPIPE_DEPTH(work) = PLAYER_HALFPIPE_DEPTH_PER_SPEED * MATH_ABS(work->objWork.groundVel);
            }

            work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
            break;
    }

    if (PLAYER_HALFPIPE_DEPTH(work) != 0)
    {
        s16 percent;
        if (depth >= PLAYER_HALFPIPE_DEPTH(work))
            percent = FLOAT_TO_FX32(1.0);
        else
            percent = FX_Div(depth, PLAYER_HALFPIPE_DEPTH(work));

        work->objWork.position.z = MTM_MATH_CLIP_3(mtLerpEx(percent, 0, PLAYER_HALFPIPE_DEPTH(work), 2) >> 2, 0, PLAYER_HALFPIPE_BULGE_MAX);

        if ((work->playerFlag & PLAYER_FLAG_USER_FLAG) != 0)
            work->objWork.position.z = -work->objWork.position.z;
    }
    else
    {
        work->objWork.position.z = 0;
    }

    work->objWork.move.z = work->objWork.position.z - work->objWork.prevPosition.z;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r4, r0
	ldr r1, [r4, #0x44]
	str r1, [r4, #0x8c]
	ldr r1, [r4, #0x48]
	str r1, [r4, #0x90]
	ldr r1, [r4, #0x4c]
	str r1, [r4, #0x94]
	bl Player__Func_2020DB8
	ldr r0, [r4, #0x6fc]
	cmp r0, #0x1000
	ble _0202063C
	movs r1, r0, asr #1
	rsbmi r2, r1, #0
	ldr r3, [r4, #0xc8]
	movpl r2, r1
	cmp r3, #0
	rsblt r3, r3, #0
	cmp r3, r2
	strlt r1, [r4, #0xc8]
	blt _02020664
_0202063C:
	cmp r0, #0x4000
	ble _02020664
	movs r0, r0, lsl #1
	rsbmi r1, r0, #0
	ldr r2, [r4, #0xc8]
	movpl r1, r0
	cmp r2, #0
	rsblt r2, r2, #0
	cmp r2, r1
	strgt r0, [r4, #0xc8]
_02020664:
	ldr r0, [r4, #0x6f8]
	add r0, r0, #0x99
	add r0, r0, #0x100
	str r0, [r4, #0x6f8]
	ldr r0, [r4, #0xc8]
	cmp r0, #0
	ble _02020694
	ldr r0, [r4, #0x44]
	add r0, r0, #0x198
	add r0, r0, #0x1800
	str r0, [r4, #0x44]
	b _020206D4
_02020694:
	bge _020206AC
	ldr r0, [r4, #0x44]
	sub r0, r0, #0x198
	sub r0, r0, #0x1800
	str r0, [r4, #0x44]
	b _020206D4
_020206AC:
	ldr r0, [r4, #0x20]
	tst r0, #1
	ldr r0, [r4, #0x44]
	addeq r0, r0, #0x198
	addeq r0, r0, #0x1800
	streq r0, [r4, #0x44]
	beq _020206D4
	sub r0, r0, #0x198
	sub r0, r0, #0x1800
	str r0, [r4, #0x44]
_020206D4:
	ldr r0, [r4, #0x6f8]
	ldr r2, [r4, #0x6f4]
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r1, r0, asr #4
	ldr r0, =FX_SinCosTable_
	mov r1, r1, lsl #2
	ldrsh r1, [r0, r1]
	mov r5, r2, asr #1
	mov r0, #0
	smull r3, r2, r1, r5
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	adds r5, r5, r2
	movmi r5, r0
	ldr r0, [r4, #0x6f0]
	sub r0, r0, r5
	str r0, [r4, #0x48]
	ldr r1, [r4, #0x44]
	ldr r0, [r4, #0x8c]
	sub r0, r1, r0
	str r0, [r4, #0xbc]
	ldr r1, [r4, #0x48]
	ldr r0, [r4, #0x90]
	sub r0, r1, r0
	str r0, [r4, #0xc0]
	ldr r0, [r4, #0x2c]
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	b _02020AA8
_0202075C: // jump table
	b _0202076C // case 0
	b _02020818 // case 1
	b _020209AC // case 2
	b _02020A6C // case 3
_0202076C:
	cmp r5, #0x40000
	movgt r0, #0x40000
	movle r0, r5
	mov r1, #0x40000
	bl FX_Div
	bl Math__Func_207B14C
	strh r0, [r4, #0x30]
	ldr r0, [r4, #0x5d8]
	mov r1, r5
	tst r0, #1
	ldrneh r0, [r4, #0x30]
	rsbne r0, r0, #0x10000
	strneh r0, [r4, #0x30]
	mov r0, r4
	bl Player__Func_2020C00
	cmp r5, #0x80000
	blt _020207F8
	mov r0, #1
	str r0, [r4, #0x2c]
	ldr r0, [r4, #0x5dc]
	tst r0, #0x800
	beq _020207DC
	mov r0, r4
	mov r1, #0x42
	bl Player__ChangeAction
	mov r0, r4
	mov r1, #4
	bl ChangePlayerSnowboardAction
_020207DC:
	mov r1, #0
	str r1, [r4, #0x28]
	add r0, r4, #0x500
	strh r1, [r0, #0xd6]
	ldr r0, [r4, #0x5d8]
	bic r0, r0, #4
	str r0, [r4, #0x5d8]
_020207F8:
	ldr r0, [r4, #0xc0]
	cmp r0, #0
	movge r0, #2
	strge r0, [r4, #0x2c]
	ldr r0, [r4, #0x1c]
	orr r0, r0, #1
	str r0, [r4, #0x1c]
	b _02020AA8
_02020818:
	add r0, r4, #0x700
	ldrh r0, [r0, #0x22]
	tst r0, #3
	strne r0, [r4, #0x28]
	cmp r5, #0x80000
	bgt _02020878
	mov r0, #2
	str r0, [r4, #0x2c]
	ldr r0, [r4, #0x5dc]
	tst r0, #0x800
	mov r0, r4
	bne _02020854
	mov r1, #0x30
	bl Player__ChangeAction
	b _02020868
_02020854:
	mov r1, #0x41
	bl Player__ChangeAction
	mov r0, r4
	mov r1, #3
	bl ChangePlayerSnowboardAction
_02020868:
	ldr r0, [r4, #0x20]
	orr r0, r0, #4
	str r0, [r4, #0x20]
	b _02020990
_02020878:
	add r0, r4, #0x700
	ldrh r1, [r0, #0x22]
	ands r1, r1, #0x100
	beq _020208B4
	ldrh r0, [r0, #0x20]
	tst r0, #0x40
	beq _020208B4
	mov r0, r4
	bl Player__Action_ExitHalfpipe
	ldr r1, [r4, #0x5f0]
	mov r0, r4
	blx r1
	mov r0, r4
	bl Player__Action_TrickFinisherVertical
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
_020208B4:
	cmp r1, #0
	beq _020208DC
	mov r0, r4
	bl Player__Action_ExitHalfpipe
	ldr r1, [r4, #0x5f0]
	mov r0, r4
	blx r1
	mov r0, r4
	bl Player__Action_TrickFinisherHorizontal
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
_020208DC:
	add r0, r4, #0x500
	ldrsh r1, [r0, #0xd6]
	add r1, r1, #1
	strh r1, [r0, #0xd6]
	ldrsh r1, [r0, #0xd6]
	cmp r1, #0xff
	movgt r1, #0xff
	strgth r1, [r0, #0xd6]
	ldr r0, [r4, #0x5d8]
	tst r0, #4
	bne _02020950
	add r0, r4, #0x500
	ldrsh r1, [r0, #0xd6]
	cmp r1, #0x18
	bgt _0202093C
	ldrsh r0, [r0, #0xd4]
	cmp r0, #0x64
	blt _0202092C
	cmp r0, #0x69
	ble _02020950
_0202092C:
	cmp r0, #0x47
	blt _0202093C
	cmp r0, #0x4c
	ble _02020950
_0202093C:
	ldr r0, [r4, #0x28]
	cmp r0, #0
	beq _02020950
	mov r0, r4
	bl Player__PerformTrick
_02020950:
	ldr r0, [r4, #0xc0]
	mov r2, #0x200
	cmp r0, #0
	bgt _02020974
	ldrh r0, [r4, #0x30]
	mov r1, #0
	bl ObjRoopMove16
	strh r0, [r4, #0x30]
	b _02020990
_02020974:
	ldr r0, [r4, #0x5d8]
	tst r0, #1
	movne r1, #0xc000
	ldrh r0, [r4, #0x30]
	moveq r1, #0x4000
	bl ObjRoopMove16
	strh r0, [r4, #0x30]
_02020990:
	mov r0, r4
	mov r1, r5
	bl Player__Func_2020C00
	ldr r0, [r4, #0x1c]
	bic r0, r0, #1
	str r0, [r4, #0x1c]
	b _02020AA8
_020209AC:
	cmp r5, #0x40000
	movgt r0, #0x40000
	movle r0, r5
	mov r1, #0x40000
	bl FX_Div
	bl Math__Func_207B14C
	strh r0, [r4, #0x30]
	ldr r0, [r4, #0x5d8]
	mov r1, r5
	tst r0, #1
	ldrneh r0, [r4, #0x30]
	rsbne r0, r0, #0x10000
	strneh r0, [r4, #0x30]
	mov r0, r4
	bl Player__Func_2020C00
	ldr r0, [r4, #0xc0]
	cmp r0, #0
	bgt _02020A5C
	ldr r0, [r4, #0xc8]
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r0, #0x80
	movge r0, #0
	strge r0, [r4, #0x2c]
	bge _02020A20
	mov r0, #3
	str r0, [r4, #0x2c]
	mov r0, #0
	str r0, [r4, #0xc8]
_02020A20:
	ldr r0, [r4, #0xc8]
	str r0, [r4, #0x6fc]
	ldr r0, [r4, #0x5d8]
	eor r0, r0, #1
	str r0, [r4, #0x5d8]
	ldr r1, [r4, #0xc8]
	ldr r0, [r4, #0x61c]
	cmp r1, #0
	rsblt r1, r1, #0
	cmp r1, r0
	movgt r1, r0
	mov r0, r1, lsl #4
	add r0, r0, r1, lsl #5
	add r0, r0, r1, lsl #2
	str r0, [r4, #0x6f4]
_02020A5C:
	ldr r0, [r4, #0x1c]
	orr r0, r0, #1
	str r0, [r4, #0x1c]
	b _02020AA8
_02020A6C:
	ldr r0, [r4, #0xc8]
	cmp r0, #0
	beq _02020A9C
	mov r0, #0
	str r0, [r4, #0x2c]
	ldr r1, [r4, #0xc8]
	cmp r1, #0
	rsblt r1, r1, #0
	mov r0, r1, lsl #4
	add r0, r0, r1, lsl #5
	add r0, r0, r1, lsl #2
	str r0, [r4, #0x6f4]
_02020A9C:
	ldr r0, [r4, #0x1c]
	orr r0, r0, #1
	str r0, [r4, #0x1c]
_02020AA8:
	ldr r1, [r4, #0x6f4]
	cmp r1, #0
	beq _02020BE0
	cmp r5, r1
	movge r5, #0x1000
	bge _02020AD0
	mov r0, r5
	bl FX_Div
	mov r0, r0, lsl #0x10
	mov r5, r0, asr #0x10
_02020AD0:
	mov r0, #0
	ldr r2, [r4, #0x6f4]
	mov r3, r5, asr #0x1f
	mov r1, #2
	mov lr, r0
	mov ip, #0x800
_02020AE8:
	sub r6, r2, r0
	umull r8, r7, r6, r5
	mla r7, r6, r3, r7
	mov r6, r6, asr #0x1f
	mla r7, r6, r5, r7
	adds r8, r8, ip
	adc r6, r7, lr
	mov r7, r8, lsr #0xc
	orr r7, r7, r6, lsl #20
	cmp r1, #0
	add r0, r0, r7
	sub r1, r1, #1
	bne _02020AE8
	movs r0, r0, asr #2
	mov r0, #0
	bmi _02020BC0
	mov r1, #2
	mov lr, r0
	mov ip, #0x800
_02020B34:
	sub r6, r2, r0
	umull r8, r7, r6, r5
	mla r7, r6, r3, r7
	mov r6, r6, asr #0x1f
	mla r7, r6, r5, r7
	adds r8, r8, ip
	adc r6, r7, lr
	mov r7, r8, lsr #0xc
	orr r7, r7, r6, lsl #20
	cmp r1, #0
	add r0, r0, r7
	sub r1, r1, #1
	bne _02020B34
	mov r0, r0, asr #2
	cmp r0, #0x50000
	movgt r0, #0x50000
	bgt _02020BC0
	mov r0, #0
	mov r1, #2
	mov lr, r0
	mov ip, #0x800
_02020B88:
	sub r6, r2, r0
	umull r8, r7, r6, r5
	mla r7, r6, r3, r7
	mov r6, r6, asr #0x1f
	mla r7, r6, r5, r7
	adds r8, r8, ip
	adc r6, r7, lr
	mov r7, r8, lsr #0xc
	orr r7, r7, r6, lsl #20
	cmp r1, #0
	add r0, r0, r7
	sub r1, r1, #1
	bne _02020B88
	mov r0, r0, asr #2
_02020BC0:
	str r0, [r4, #0x4c]
	ldr r0, [r4, #0x5d8]
	tst r0, #1
	beq _02020BE8
	ldr r0, [r4, #0x4c]
	rsb r0, r0, #0
	str r0, [r4, #0x4c]
	b _02020BE8
_02020BE0:
	mov r0, #0
	str r0, [r4, #0x4c]
_02020BE8:
	ldr r1, [r4, #0x4c]
	ldr r0, [r4, #0x94]
	sub r0, r1, r0
	str r0, [r4, #0xc4]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}

// clang-format on
#endif
}

// Leans the player in the half pipe by where in the swing they are: towards one side in its upper half, the other in the
// lower one, mirrored on the way up
NONMATCH_FUNC void Player__Func_2020C00(Player *player, s32 a2)
{
#ifdef NON_MATCHING
    if (PLAYER_HALFPIPE_DEPTH(player) < PLAYER_HALFPIPE_DEPTH_MIN)
    {
        player->objWork.dir.z = 0;
        return;
    }

    fx32 half = PLAYER_HALFPIPE_DEPTH(player) >> 1;
    if (a2 < half)
    {
        if (player->objWork.move.y < 0)
            player->objWork.dir.z = mtLerp(FX_Div(a2, half), 0, -FLOAT_TO_FX32(1.0));
        else
            player->objWork.dir.z = mtLerp(FX_Div(a2, half), 0, FLOAT_TO_FX32(1.0));
    }
    else
    {
        if (player->objWork.move.y < 0)
            player->objWork.dir.z = mtLerpEx2(FX_Div(a2 - half, half), -FLOAT_TO_FX32(1.0), 0, 1);
        else
            player->objWork.dir.z = mtLerpEx2(FX_Div(a2 - half, half), FLOAT_TO_FX32(1.0), 0, 1);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r4, r0
	ldr r0, [r4, #0x6f4]
	cmp r0, #0x40000
	movlt r0, #0
	strlth r0, [r4, #0x34]
	ldmltia sp!, {r4, r5, r6, r7, r8, pc}
	cmp r1, r0, asr #1
	mov r2, r0, asr #1
	ldr r0, [r4, #0xc0]
	mov r5, #1
	bge _02020CF8
	cmp r0, #0
	mov r0, r1
	mov r1, r2
	bge _02020CA0
	bl FX_Div
	mov r0, r0, lsl #0x10
	mov r2, r0, asr #0x10
	mov r0, #0
	mov r3, #0x1000
	mov r1, r2, asr #0x1f
	rsb r3, r3, #0
	mov lr, r0
	mov ip, #0x800
_02020C64:
	sub r6, r3, r0
	umull r8, r7, r6, r2
	mla r7, r6, r1, r7
	mov r6, r6, asr #0x1f
	mla r7, r6, r2, r7
	adds r8, r8, ip
	adc r6, r7, lr
	mov r7, r8, lsr #0xc
	orr r7, r7, r6, lsl #20
	cmp r5, #0
	add r0, r0, r7
	sub r5, r5, #1
	bne _02020C64
	strh r0, [r4, #0x34]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
_02020CA0:
	bl FX_Div
	mov r0, r0, lsl #0x10
	mov r8, r0, asr #0x10
	mov r6, #0
	mov r7, r8, asr #0x1f
	mov r1, r6
	mov r0, #0x800
_02020CBC:
	rsb r2, r6, #0x1000
	umull ip, r3, r2, r8
	mla r3, r2, r7, r3
	mov r2, r2, asr #0x1f
	mla r3, r2, r8, r3
	adds ip, ip, r0
	adc r2, r3, r1
	mov r3, ip, lsr #0xc
	orr r3, r3, r2, lsl #20
	cmp r5, #0
	add r6, r6, r3
	sub r5, r5, #1
	bne _02020CBC
	strh r6, [r4, #0x34]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
_02020CF8:
	cmp r0, #0
	sub r0, r1, r2
	mov r1, r2
	bge _02020D60
	bl FX_Div
	mov r0, r0, lsl #0x10
	mov r7, r0, asr #0x10
	mov r2, #0
	mov r6, r7, asr #0x1f
	mov r1, r2
	mov r0, #0x800
_02020D24:
	add r2, r2, #0x1000
	umull ip, r3, r2, r7
	mla r3, r2, r6, r3
	mov r2, r2, asr #0x1f
	mla r3, r2, r7, r3
	adds ip, ip, r0
	adc r2, r3, r1
	mov r3, ip, lsr #0xc
	orr r3, r3, r2, lsl #20
	cmp r5, #0
	sub r2, r3, #0x1000
	sub r5, r5, #1
	bne _02020D24
	strh r2, [r4, #0x34]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
_02020D60:
	bl FX_Div
	mov r0, r0, lsl #0x10
	mov r7, r0, asr #0x10
	mov r2, #0
	mov r6, r7, asr #0x1f
	mov r1, r2
	mov r0, #0x800
_02020D7C:
	sub r2, r2, #0x1000
	umull ip, r3, r2, r7
	mla r3, r2, r6, r3
	mov r2, r2, asr #0x1f
	mla r3, r2, r7, r3
	adds ip, ip, r0
	adc r2, r3, r1
	mov r3, ip, lsr #0xc
	orr r3, r3, r2, lsl #20
	cmp r5, #0
	add r2, r3, #0x1000
	sub r5, r5, #1
	bne _02020D7C
	strh r2, [r4, #0x34]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}

// clang-format on
#endif
}

// The ground speed in the half pipe: the pad pushes it along, with less push the nearer it is to the top speed
NONMATCH_FUNC void Player__Func_2020DB8(Player *player)
{
#ifdef NON_MATCHING
    fx32 push     = player->acceleration >> 1;
    fx32 brake    = player->deceleration >> 4;
    fx32 topSpeed = player->topSpeed;

    if ((player->playerFlag & PLAYER_FLAG_BOOST) != 0)
        topSpeed = player->topSpeed_Boost;

    if ((player->playerFlag & PLAYER_FLAG_SUPERBOOST) != 0)
    {
        push     = player->acceleration_SuperBoost >> 1;
        brake    = player->deceleration_SuperBoost >> 4;
        topSpeed = player->topSpeed_SuperBoost;
    }

    if (player->objWork.dir.z != 0)
    {
        fx32 slope = MultiplyFX(player->slopeTopSpeedAccel, SinFX(player->objWork.dir.z));
        if (slope > 0)
            topSpeed += slope;
    }

    fx32 near = 0;
    if (MATH_ABS(player->objWork.groundVel) > player->spdThresholdJog)
    {
        near = FX_Div(MATH_ABS(player->objWork.groundVel) - player->spdThresholdJog, topSpeed - player->spdThresholdJog);
        if (near > FLOAT_TO_FX32(1.0))
            near = FLOAT_TO_FX32(1.0);

        near = (near * FLOAT_TO_FX32(0.96875)) >> FX32_SHIFT;
    }
    push -= MultiplyFX(push, near);

    if (player->activeTopSpeed >= topSpeed && MATH_ABS(player->objWork.groundVel) >= topSpeed)
    {
        if (player->activeTopSpeed > player->objWork.groundVel)
            player->activeTopSpeed = MATH_ABS(player->objWork.groundVel);

        topSpeed = player->activeTopSpeed;
    }

    if ((player->gimmickFlag & PLAYER_GIMMICK_SNOWBOARD) == 0)
    {
        if ((player->inputKeyDown & (PAD_KEY_RIGHT | PAD_KEY_LEFT)) != 0)
        {
            if ((player->inputKeyDown & PAD_KEY_RIGHT) != 0)
            {
                if (player->objWork.groundVel >= 0)
                {
                    player->objWork.groundVel = ObjSpdUpSet(player->objWork.groundVel, push, topSpeed);
                    player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
                }
                else
                {
                    player->objWork.groundVel = ObjSpdDownSet(player->objWork.groundVel, brake);
                    if (player->objWork.groundVel == 0)
                        player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
                }
            }
            else
            {
                if (player->objWork.groundVel <= 0)
                {
                    player->objWork.groundVel = ObjSpdUpSet(player->objWork.groundVel, -push, topSpeed);
                    player->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
                }
                else
                {
                    player->objWork.groundVel = ObjSpdDownSet(player->objWork.groundVel, brake);
                    if (player->objWork.groundVel == 0)
                        player->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
                }
            }
        }
        else
        {
            player->boostTimer = 0;

            player->objWork.velocity.x = MTM_MATH_CLIP_3(player->objWork.velocity.x, -topSpeed, topSpeed);
            player->objWork.groundVel  = MTM_MATH_CLIP_3(player->objWork.groundVel, -topSpeed, topSpeed);

            if (((player->objWork.dir.z + FLOAT_DEG_TO_IDX(45.0)) & 0xFF00) <= FLOAT_DEG_TO_IDX(90.0))
                player->objWork.groundVel = ObjSpdDownSet(player->objWork.groundVel, brake);
        }
    }
    else
    {
        if (push < FLOAT_TO_FX32(0.125))
            push = FLOAT_TO_FX32(0.125);

        if ((player->inputKeyDown & PAD_KEY_LEFT) != 0)
        {
            player->objWork.groundVel = ObjSpdDownSet(player->objWork.groundVel, brake);
            if (player->objWork.groundVel < FLOAT_TO_FX32(4.0))
                player->objWork.groundVel = FLOAT_TO_FX32(4.0);
        }
        else if ((player->inputKeyDown & PAD_KEY_RIGHT) != 0)
        {
            player->objWork.groundVel = ObjSpdUpSet(player->objWork.groundVel, push, topSpeed);
        }
        else
        {
            player->boostTimer = 0;

            fx32 limit = (topSpeed >> 2) + (topSpeed >> 1);
            if (player->objWork.groundVel < FLOAT_TO_FX32(6.0))
                player->objWork.groundVel = ObjSpdUpSet(player->objWork.groundVel, (push >> 2) + (push >> 1), FLOAT_TO_FX32(6.0));
            else if (player->objWork.groundVel > topSpeed)
                player->objWork.groundVel = -ObjSpdUpSet(-player->objWork.groundVel, push, topSpeed);

            if (player->objWork.velocity.x > limit)
                player->objWork.velocity.x = limit;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	ldr r1, [r7, #0x600]
	ldr r0, [r7, #0x608]
	ldr r2, [r7, #0x5d8]
	ldr r6, [r7, #0x604]
	tst r2, #0x100
	ldrne r6, [r7, #0x61c]
	mov r4, r1, asr #1
	mov r5, r0, asr #4
	tst r2, #0x80
	beq _02020DFC
	ldr r1, [r7, #0x620]
	ldr r0, [r7, #0x628]
	ldr r6, [r7, #0x624]
	mov r4, r1, asr #1
	mov r5, r0, asr #4
_02020DFC:
	ldrh r0, [r7, #0x34]
	cmp r0, #0
	beq _02020E40
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r1, r0, asr #4
	ldr r0, =FX_SinCosTable_
	mov r1, r1, lsl #2
	ldrsh r0, [r0, r1]
	ldr r1, [r7, #0x630]
	smull r2, r0, r1, r0
	adds r1, r2, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	cmp r1, #0
	addgt r6, r6, r1
_02020E40:
	ldr r3, [r7, #0xc8]
	ldr r1, [r7, #0x644]
	cmp r3, #0
	rsblt r2, r3, #0
	movge r2, r3
	mov r0, #0
	cmp r2, r1
	ble _02020E88
	cmp r3, #0
	rsblt r3, r3, #0
	sub r0, r3, r1
	sub r1, r6, r1
	bl FX_Div
	cmp r0, #0x1000
	movgt r0, #0x1000
	mov r1, #0xf80
	mul r1, r0, r1
	mov r0, r1, asr #0xc
_02020E88:
	smull r1, r0, r4, r0
	adds r1, r1, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	ldr r2, [r7, #0x638]
	orr r1, r1, r0, lsl #20
	cmp r2, r6
	sub r4, r4, r1
	blt _02020EDC
	ldr r1, [r7, #0xc8]
	cmp r1, #0
	rsblt r0, r1, #0
	movge r0, r1
	cmp r0, r6
	blt _02020EDC
	cmp r2, r1
	ble _02020ED8
	cmp r1, #0
	rsblt r1, r1, #0
	str r1, [r7, #0x638]
_02020ED8:
	ldr r6, [r7, #0x638]
_02020EDC:
	ldr r0, [r7, #0x5dc]
	tst r0, #0x800
	bne _0202100C
	add r0, r7, #0x700
	ldrh r0, [r0, #0x20]
	tst r0, #0x30
	beq _02020F9C
	tst r0, #0x10
	ldr r0, [r7, #0xc8]
	beq _02020F50
	cmp r0, #0
	blt _02020F2C
	mov r1, r4
	mov r2, r6
	bl ObjSpdUpSet
	str r0, [r7, #0xc8]
	ldr r0, [r7, #0x20]
	bic r0, r0, #1
	str r0, [r7, #0x20]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02020F2C:
	mov r1, r5
	bl ObjSpdDownSet
	str r0, [r7, #0xc8]
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r0, [r7, #0x20]
	bic r0, r0, #1
	str r0, [r7, #0x20]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02020F50:
	cmp r0, #0
	bgt _02020F78
	mov r2, r6
	rsb r1, r4, #0
	bl ObjSpdUpSet
	str r0, [r7, #0xc8]
	ldr r0, [r7, #0x20]
	orr r0, r0, #1
	str r0, [r7, #0x20]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02020F78:
	mov r1, r5
	bl ObjSpdDownSet
	str r0, [r7, #0xc8]
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r0, [r7, #0x20]
	orr r0, r0, #1
	str r0, [r7, #0x20]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02020F9C:
	add r0, r7, #0x600
	mov r1, #0
	strh r1, [r0, #0x7c]
	ldr r0, [r7, #0x98]
	rsb r1, r6, #0
	cmp r0, r1
	movlt r0, r1
	blt _02020FC4
	cmp r0, r6
	movgt r0, r6
_02020FC4:
	str r0, [r7, #0x98]
	ldr r0, [r7, #0xc8]
	cmp r0, r1
	blt _02020FE0
	cmp r0, r6
	movle r6, r0
	mov r1, r6
_02020FE0:
	str r1, [r7, #0xc8]
	ldrh r0, [r7, #0x34]
	add r0, r0, #0x2000
	and r0, r0, #0xff00
	cmp r0, #0x4000
	ldmgtia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r0, [r7, #0xc8]
	mov r1, r5
	bl ObjSpdDownSet
	str r0, [r7, #0xc8]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0202100C:
	add r0, r7, #0x700
	ldrh r0, [r0, #0x20]
	cmp r4, #0x200
	movlt r4, #0x200
	tst r0, #0x20
	beq _02021044
	ldr r0, [r7, #0xc8]
	mov r1, r5
	bl ObjSpdDownSet
	str r0, [r7, #0xc8]
	cmp r0, #0x4000
	movlt r0, #0x4000
	strlt r0, [r7, #0xc8]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02021044:
	tst r0, #0x10
	beq _02021064
	ldr r0, [r7, #0xc8]
	mov r1, r4
	mov r2, r6
	bl ObjSpdUpSet
	str r0, [r7, #0xc8]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_02021064:
	add r0, r7, #0x600
	mov r1, #0
	strh r1, [r0, #0x7c]
	ldr r0, [r7, #0xc8]
	mov r2, r6, asr #2
	mov r1, r4, asr #2
	cmp r0, #0x6000
	add r5, r2, r6, asr #1
	add r1, r1, r4, asr #1
	bge _0202109C
	mov r2, #0x6000
	bl ObjSpdUpSet
	str r0, [r7, #0xc8]
	b _020210BC
_0202109C:
	cmp r0, r6
	ble _020210BC
	mov r1, r4
	mov r2, r6
	rsb r0, r0, #0
	bl ObjSpdUpSet
	rsb r0, r0, #0
	str r0, [r7, #0xc8]
_020210BC:
	ldr r0, [r7, #0x98]
	cmp r0, r5
	strgt r5, [r7, #0x98]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}

// clang-format on
#endif
}

void Player__Action_ExitHalfpipe(Player *player)
{
    if ((player->playerFlag & PLAYER_FLAG_DEATH) == 0 && StageTaskStateMatches(&player->objWork, Player__State_Halfpipe))
    {
        player->gimmickObj = NULL;
        player->gimmickFlag &= ~PLAYER_GIMMICK_HIDE_SUPERBOOST;
        player->playerFlag &= ~PLAYER_FLAG_DISABLE_TENSION_DRAIN;
        player->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);

        if (player->objWork.position.y != player->gimmick.value1)
        {
            player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
            player->actionJump(player);
            player->playerFlag |= PLAYER_FLAG_ALLOW_TRICKS | PLAYER_FLAG_USER_FLAG;
            player->objWork.velocity.x = player->objWork.move.x;
            player->objWork.velocity.y = player->objWork.move.y;
            if ((player->gimmickFlag & PLAYER_GIMMICK_SNOWBOARD) == 0)
                Player__ChangeAction(player, PLAYER_ACTION_JUMPFALL);
        }
        else
        {
            player->actionGroundMove(player);
        }
    }
}

void Player__Action_GhostTree(Player *player, GameObjectTask *other)
{
    Player__Action_FollowParent(player, other, FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0));

    player->objWork.userFlag = PLAYER_CHILDFLAG_FOLLOW_PREV_POS | PLAYER_CHILDFLAG_FORCE_LAUNCH_ACTION;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    Player__ChangeAction(player, PLAYER_ACTION_HOMING_ATTACK);

    player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
    player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN;
    player->gimmickFlag |= PLAYER_GIMMICK_HIDE_SUPERBOOST;

    ObjRect__SetAttackStat(&player->colliders[1], OBS_RECT_WORK_ATTR_NONE, PLAYER_HITPOWER_VULNERABLE);
}

void Player__Action_SpringCrystal(Player *player, fx32 velX, fx32 velY)
{
    Player__Action_GimmickLaunch(player, velX, velY);
}

void Player__Action_CraneGrab(Player *player, GameObjectTask *other)
{
    fx32 offsetX;
    if ((other->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) == 0)
        offsetX = -FLOAT_TO_FX32(46.0);
    else
        offsetX = FLOAT_TO_FX32(46.0);

    Player__Action_FollowParent(player, other, offsetX, FLOAT_TO_FX32(128.0), 0);

    player->playerFlag |= PLAYER_FLAG_FINISHED_TRICK_COMBO | PLAYER_FLAG_ALLOW_TRICKS | PLAYER_FLAG_USER_FLAG;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    player->gimmickFlag |= PLAYER_GIMMICK_HIDE_SUPERBOOST;

    Player__ChangeAction(player, PLAYER_ACTION_CRANE);

    player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
    player->objWork.displayFlag |= other->objWork.displayFlag & DISPLAY_FLAG_FLIP_X;

    PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_CRANE_TURN);
}

void Player__Action_Winch(Player *player, GameObjectTask *other, u32 displayFlag)
{
    Player__Action_FollowParent(player, other, FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(15.0), FLOAT_TO_FX32(0.0));
    SetTaskState(&player->objWork, Player__State_Winch);

    player->objWork.userFlag |= PLAYER_CHILDFLAG_CAN_JUMP | PLAYER_CHILDFLAG_FOLLOW_PREV_POS | PLAYER_CHILDFLAG_FORCE_LAUNCH_ACTION | PLAYER_CHILDFLAG_INHERIT_SHAKE_TIMER;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;

    Player__ChangeAction(player, PLAYER_ACTION_CRANE);

    player->objWork.displayFlag |= displayFlag | DISPLAY_FLAG_DISABLE_LOOPING;
    player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR;
    player->objWork.collisionFlag &= ~STAGE_TASK_COLLISION_FLAG_GRIND_RAIL;

    player->objWork.dir.x = player->objWork.dir.y = player->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
}

void Player__State_Winch(Player *work)
{
    GameObjectTask *gimmick = work->gimmickObj;

    Player__State_FollowParent(work);

    if (!StageTaskStateMatches(&work->objWork, Player__State_Winch) && gimmick != NULL)
        Player__Action_AllowTrickCombos(work, gimmick);
}

void Player__Action_EnterTruck(Player *player, GameObjectTask *other)
{
    if (player->gimmickObj != other)
    {
        Player__InitPhysics(player);
        Player__InitGimmick(player, FALSE);

        player->gimmickObj = other;
        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
        player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_TOUCHING_ANY;

        Player__Action_StopBoost(player);
        Player__Action_StopSuperBoost(player);
        player->playerFlag |= PLAYER_GIMMICK_CONTOLLED_BY_GIMMICK;
        Player__ChangeAction(player, PLAYER_ACTION_HANG_ROT);
        player->objWork.displayFlag |= DISPLAY_FLAG_PAUSED;
        Player__SetAnimFrame(player, FLOAT_TO_FX32(40.0));
        player->objWork.userTimer = FLOAT_TO_FX32(40.0);
        player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
        player->objWork.position.x = other->objWork.position.x - FLOAT_TO_FX32(33.0);
        player->objWork.position.y = other->objWork.position.y - FLOAT_TO_FX32(15.0);
        player->objWork.groundVel  = FLOAT_TO_FX32(0.0);
        player->objWork.velocity.x = FLOAT_TO_FX32(0.0);
        player->objWork.velocity.y = FLOAT_TO_FX32(0.0);
        SetTaskState(&player->objWork, Player__State_EnterTruck);
        ObjRect__SetOnDefend(&player->colliders[0], Player__OnDefend_TruckRide);
        player->objWork.userWork = 0;
    }
}

// Hauls the player into the mine truck: they hang from its side, swing round, fly over it and land aboard
NONMATCH_FUNC void Player__State_EnterTruck(Player *work)
{
#ifdef NON_MATCHING
    GameObjectTask *truck = work->gimmickObj;

    VecFx32 offset;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;

    if (truck == NULL)
    {
        work->objWork.displayFlag &= ~(DISPLAY_FLAG_PAUSED | DISPLAY_FLAG_DISABLE_DRAW);
        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT);
        work->actionJump(work);
        return;
    }

    work->objWork.prevPosition = work->objWork.position;

    switch (work->objWork.userWork)
    {
        case PLAYER_ENTERTRUCK_STEP_HANG:
            work->objWork.userTimer -= FLOAT_TO_FX32(2.0);
            if (work->objWork.userTimer < 0)
            {
                work->objWork.userWork++;
                work->objWork.userTimer = NNS_G3dAnmObjGetNumFrame(work->objWork.obj_3d->ani.currentAnimObj[B3D_ANIM_JOINT_ANIM]) - 1;
            }
            Player__SetAnimFrame(work, work->objWork.userTimer);

            offset.x = -FLOAT_TO_FX32(33.0);
            offset.y = -FLOAT_TO_FX32(15.0);
            break;

        case PLAYER_ENTERTRUCK_STEP_SWING:
            work->objWork.userTimer -= FLOAT_TO_FX32(2.0);
            Player__SetAnimFrame(work, work->objWork.userTimer);

            if (work->objWork.userTimer <= FLOAT_TO_FX32(50.0))
            {
                work->objWork.userWork++;
                work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
                work->objWork.userTimer = 0;
            }
            else
            {
                work->objWork.offset.x = (FLOAT_TO_FX32(80.0) - work->objWork.userTimer) >> 2;
                if (work->objWork.offset.x < 0)
                    work->objWork.offset.x = 0;

                work->objWork.offset.y = (FLOAT_TO_FX32(80.0) - work->objWork.userTimer) >> 3;
                if (work->objWork.offset.y < 0)
                    work->objWork.offset.y = 0;
            }

            offset.x = -FLOAT_TO_FX32(33.0);
            offset.y = -FLOAT_TO_FX32(15.0);
            break;

        case PLAYER_ENTERTRUCK_STEP_FLY:
            work->objWork.userTimer++;
            if (work->objWork.userTimer >= 16)
            {
                work->objWork.userWork++;
                work->objWork.displayFlag &= ~(DISPLAY_FLAG_PAUSED | DISPLAY_FLAG_DISABLE_DRAW);
                Player__ChangeAction(work, PLAYER_ACTION_IDLE);
                work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
                work->objWork.userTimer = 0;

                offset.x = FLOAT_TO_FX32(16.0);
                offset.y = -FLOAT_TO_FX32(10.0);
            }
            else
            {
                offset.x = FLOAT_TO_FX32(3.0625) * work->objWork.userTimer - FLOAT_TO_FX32(33.0);
                offset.y = -FLOAT_TO_FX32(15.0);
            }
            break;

        case PLAYER_ENTERTRUCK_STEP_LAND:
            work->objWork.userTimer++;
            if (work->objWork.userTimer >= 18)
            {
                work->gimmickObj = NULL;
                Player__Action_FollowParent(work, truck, FLOAT_TO_FX32(16.0), -FLOAT_TO_FX32(19.0), FLOAT_TO_FX32(0.0));

                SetTaskState(&work->objWork, Player__State_TruckRide);
                ObjRect__SetOnDefend(&work->colliders[0], Player__OnDefend_TruckRide);
                work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
                work->playerFlag |= PLAYER_FLAG_USER_FLAG | PLAYER_FLAG_ALLOW_TRICKS | PLAYER_FLAG_FINISHED_TRICK_COMBO;
                work->objWork.userFlag |= PLAYER_CHILDFLAG_FORCE_LAUNCH_ACTION;
                work->objWork.displayFlag = (work->objWork.displayFlag | DISPLAY_FLAG_ROTATE_CAMERA_DIR) & ~DISPLAY_FLAG_FLIP_X;

                offset.y = -FLOAT_TO_FX32(19.0);
            }
            else
            {
                offset.y = ((18 - work->objWork.userTimer) << 11) - FLOAT_TO_FX32(19.0);
            }
            offset.x = FLOAT_TO_FX32(16.0);
            break;
    }

    MtxFx33 mtx;
    MTX_RotZ33(&mtx, SinFX(truck->objWork.dir.z), CosFX(truck->objWork.dir.z));
    MTX_MultVec33(&offset, &mtx, &offset);

    work->objWork.position.x = truck->objWork.position.x + offset.x;
    work->objWork.position.y = truck->objWork.position.y + offset.y;
    work->objWork.dir.z      = truck->objWork.dir.z;

    work->objWork.move.x = work->objWork.position.x - work->objWork.prevPosition.x;
    work->objWork.move.y = work->objWork.position.y - work->objWork.prevPosition.y;
    work->objWork.move.z = work->objWork.position.z - work->objWork.prevPosition.z;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x34
	mov r5, r0
	ldr r4, [r5, #0x6d8]
	add r1, sp, #4
	mov ip, #0
	str ip, [r1]
	str ip, [r1, #4]
	str ip, [r1, #8]
	cmp r4, #0
	bne _020214C0
	ldr r1, [r5, #0x20]
	bic r1, r1, #0x30
	str r1, [r5, #0x20]
	ldr r1, [r5, #0x1c]
	bic r1, r1, #0x2100
	str r1, [r5, #0x1c]
	ldr r1, [r5, #0x5f0]
	blx r1
	add sp, sp, #0x34
	ldmia sp!, {r4, r5, pc}
_020214C0:
	add r0, r5, #0x44
	add r3, r5, #0x8c
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r5, #0x28]
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	b _020216E4
_020214E0: // jump table
	b _020214F0 // case 0
	b _0202154C // case 1
	b _020215CC // case 2
	b _02021648 // case 3
_020214F0:
	ldr r0, [r5, #0x2c]
	subs r0, r0, #0x2000
	str r0, [r5, #0x2c]
	bpl _02021528
	ldr r0, [r5, #0x28]
	add r0, r0, #1
	str r0, [r5, #0x28]
	ldr r0, [r5, #0x12c]
	ldr r0, [r0, #0xe4]
	ldr r0, [r0, #8]
	ldrh r0, [r0, #4]
	mov r0, r0, lsl #0xc
	sub r0, r0, #1
	str r0, [r5, #0x2c]
_02021528:
	ldr r1, [r5, #0x2c]
	mov r0, r5
	bl Player__SetAnimFrame
	mov r1, #0x21000
	rsb r1, r1, #0
	add r0, r1, #0x12000
	str r1, [sp, #4]
	str r0, [sp, #8]
	b _020216E4
_0202154C:
	ldr r1, [r5, #0x2c]
	mov r0, r5
	sub r1, r1, #0x2000
	str r1, [r5, #0x2c]
	bl Player__SetAnimFrame
	ldr r0, [r5, #0x2c]
	cmp r0, #0x32000
	bgt _02021590
	ldr r1, [r5, #0x28]
	mov r0, #0
	add r1, r1, #1
	str r1, [r5, #0x28]
	ldr r1, [r5, #0x20]
	orr r1, r1, #0x20
	str r1, [r5, #0x20]
	str r0, [r5, #0x2c]
	b _020215B4
_02021590:
	rsb r1, r0, #0x50000
	movs r0, r1, asr #2
	str r0, [r5, #0x50]
	movmi r0, #0
	strmi r0, [r5, #0x50]
	movs r0, r1, asr #3
	str r0, [r5, #0x54]
	movmi r0, #0
	strmi r0, [r5, #0x54]
_020215B4:
	mov r1, #0x21000
	rsb r1, r1, #0
	add r0, r1, #0x12000
	str r1, [sp, #4]
	str r0, [sp, #8]
	b _020216E4
_020215CC:
	ldr r0, [r5, #0x2c]
	add r1, r0, #1
	str r1, [r5, #0x2c]
	cmp r1, #0x10
	blt _0202162C
	ldr r1, [r5, #0x28]
	mov r0, r5
	add r1, r1, #1
	str r1, [r5, #0x28]
	ldr r2, [r5, #0x20]
	mov r1, #1
	bic r2, r2, #0x30
	str r2, [r5, #0x20]
	bl Player__ChangeAction
	ldr r0, [r5, #0x20]
	mov r1, #0x10000
	orr r0, r0, #4
	str r0, [r5, #0x20]
	mov r0, #0
	str r0, [r5, #0x2c]
	sub r0, r1, #0x1a000
	str r1, [sp, #4]
	str r0, [sp, #8]
	b _020216E4
_0202162C:
	mov r0, #0x3100
	mul r0, r1, r0
	sub r1, r0, #0x21000
	sub r0, ip, #0xf000
	str r1, [sp, #4]
	str r0, [sp, #8]
	b _020216E4
_02021648:
	ldr r0, [r5, #0x2c]
	add r0, r0, #1
	str r0, [r5, #0x2c]
	cmp r0, #0x12
	blt _020216CC
	mov r2, #0x10000
	str ip, [r5, #0x6d8]
	mov r0, r5
	mov r1, r4
	sub r3, r2, #0x23000
	str ip, [sp]
	bl Player__Action_FollowParent
	ldr r1, =Player__State_TruckRide
	ldr r0, =Player__OnDefend_TruckRide
	str r1, [r5, #0xf4]
	str r0, [r5, #0x534]
	ldr r1, [r5, #0x1c]
	mov r0, #0x13000
	orr r1, r1, #0x100
	str r1, [r5, #0x1c]
	ldr r1, [r5, #0x5d8]
	rsb r0, r0, #0
	orr r1, r1, #7
	str r1, [r5, #0x5d8]
	ldr r1, [r5, #0x24]
	orr r1, r1, #8
	str r1, [r5, #0x24]
	ldr r1, [r5, #0x20]
	orr r1, r1, #0x200
	bic r1, r1, #1
	str r1, [r5, #0x20]
	str r0, [sp, #8]
	b _020216DC
_020216CC:
	rsb r0, r0, #0x12
	mov r0, r0, lsl #0xb
	sub r0, r0, #0x13000
	str r0, [sp, #8]
_020216DC:
	mov r0, #0x10000
	str r0, [sp, #4]
_020216E4:
	ldrh r1, [r4, #0x34]
	ldr r3, =FX_SinCosTable_
	add r0, sp, #0x10
	mov r1, r1, asr #4
	mov r2, r1, lsl #1
	add r1, r2, #1
	mov ip, r2, lsl #1
	mov r2, r1, lsl #1
	ldrsh r1, [r3, ip]
	ldrsh r2, [r3, r2]
	bl MTX_RotZ33_
	add r0, sp, #4
	add r1, sp, #0x10
	mov r2, r0
	bl MTX_MultVec33
	ldr r1, [r4, #0x44]
	ldr r0, [sp, #4]
	add r0, r1, r0
	str r0, [r5, #0x44]
	ldr r1, [r4, #0x48]
	ldr r0, [sp, #8]
	add r0, r1, r0
	str r0, [r5, #0x48]
	ldrh r0, [r4, #0x34]
	strh r0, [r5, #0x34]
	ldr r1, [r5, #0x44]
	ldr r0, [r5, #0x8c]
	sub r0, r1, r0
	str r0, [r5, #0xbc]
	ldr r1, [r5, #0x48]
	ldr r0, [r5, #0x90]
	sub r0, r1, r0
	str r0, [r5, #0xc0]
	ldr r1, [r5, #0x4c]
	ldr r0, [r5, #0x94]
	sub r0, r1, r0
	str r0, [r5, #0xc4]
	add sp, sp, #0x34
	ldmia sp!, {r4, r5, pc}

// clang-format on
#endif
}

void Player__Action_TruckLaunch(Player *player, GameObjectTask *other, s32 a3)
{
    if (player->gimmickObj == other)
    {
        ObjRect__SetOnDefend(&player->colliders[0], Player__OnDefend_Regular);
        player->gimmickObj = NULL;

        player->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);
        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES;
        player->objWork.displayFlag |= DISPLAY_FLAG_ROTATE_CAMERA_DIR;
        player->objWork.displayFlag &= ~(DISPLAY_FLAG_DISABLE_DRAW | DISPLAY_FLAG_PAUSED);
        player->playerFlag &= ~(PLAYER_FLAG_DISABLE_CAMERA_OFFSET | PLAYER_FLAG_DISABLE_TENSION_DRAIN);
        player->gimmickFlag &= ~(PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_XY | PLAYER_GIMMICK_HIDE_SUPERBOOST);

        player->gimmickCamOffsetX = player->gimmickCamOffsetY = 0;
        player->objWork.dir.x = player->objWork.dir.y = player->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);

        Player__Action_GimmickLaunch(player, player->objWork.move.x, -FLOAT_TO_FX32(8.0));

        if (!a3)
            player->playerFlag |= PLAYER_FLAG_DISABLE_TRICK_FINISHER;

        Player__Action_AllowTrickCombos(player, other);
    }
}

void Player__State_TruckRide(Player *work)
{
    if (work->actionState != PLAYER_ACTION_TRUCK_CROUCH)
    {
        if ((work->inputKeyDown & PAD_KEY_DOWN) != 0)
        {
            Player__ChangeAction(work, PLAYER_ACTION_TRUCK_CROUCH);
        }
    }
    else
    {
        if ((work->inputKeyDown & PAD_KEY_DOWN) == 0)
        {
            Player__ChangeAction(work, PLAYER_ACTION_IDLE);
            work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
        }
    }

    Player__State_FollowParent(work);
}

void Player__OnDefend_TruckRide(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
    Player *player = (Player *)rect2->parent;

    if (player->objWork.hitstopTimer != 0 || rect1->parent->objType == STAGE_OBJ_TYPE_PLAYER)
        return;

    if ((player->playerFlag & PLAYER_FLAG_SHIELD_REGULAR) == 0)
    {
        Player__GiveTension(player, -PLAYER_TENSION_HURT_PENALTY);
        UpdateTensionGaugeHUD(player->tension >> 4, TRUE);
    }

    if ((rect1->hitFlag & OBS_RECT_WORK_ATTR_USER_1) != 0)
    {
        if (player->rings != 0)
        {
            PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_RINGLOST);
            CreateLoseRingEffect(player, player->rings);
        }

        Player__Action_Die(player);
        ObjRect__SetOnDefend(&player->colliders[0], Player__OnDefend_Regular);
        return;
    }

    if ((player->playerFlag & PLAYER_FLAG_SHIELD_REGULAR) == 0 && player->rings == 0)
    {
        Player__Action_Die(player);
        ObjRect__SetOnDefend(&player->colliders[0], Player__OnDefend_Regular);
        return;
    }

    if ((player->playerFlag & PLAYER_FLAG_SHIELD_REGULAR) == 0)
    {
        PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_RINGLOST);
        CreateLoseRingEffect(player, player->rings);
    }

    player->playerFlag &= ~(PLAYER_FLAG_SHIELD_MAGNET | PLAYER_FLAG_SHIELD_REGULAR);
    ShakeScreen(SCREENSHAKE_MEDIUM_SHORT);

    player->objWork.shakeTimer    = 8;
    player->blinkTimer            = player->hurtInvulnDuration;
    player->colliders[0].defPower = PLAYER_DEFPOWER_INVINCIBLE;

    switch (player->characterID)
    {
        // case CHARACTER_SONIC:
        default:
            PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_OWA);
            break;

        case CHARACTER_BLAZE:
            PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_UPS);
            break;
    }
}

void Player__Func_2021A84(Player *player, GameObjectTask *other)
{
    if (player->gimmickObj == other)
    {
        player->objWork.flag &= ~STAGE_TASK_FLAG_ON_PLANE_B;
        player->gimmickFlag |= PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_X;
        player->gimmickCamOffsetX = 0;
        Player__ChangeAction(player, PLAYER_ACTION_BALANCE_BACKWARD);
        player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
        player->objWork.displayFlag &= ~DISPLAY_FLAG_PAUSED;
        player->objWork.displayFlag &= ~DISPLAY_FLAG_ROTATE_CAMERA_DIR;
        SetTaskState(&player->objWork, Player__State_FollowParent);
    }
}

void Player__Func_2021AE8(Player *player, GameObjectTask *other)
{
    if (player->gimmickObj == other)
    {
        player->objWork.flag &= ~STAGE_TASK_FLAG_ON_PLANE_B;
        player->gimmickFlag |= PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_Y;
        player->gimmickCamOffsetY = 64;
        Player__ChangeAction(player, PLAYER_ACTION_IDLE);
        player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
        SetTaskState(&player->objWork, Player__State_TruckRide);
    }
}

void Player__Func_2021B44(Player *player, GameObjectTask *other)
{
    if (player->gimmickObj == other)
    {
        player->objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;
        player->objWork.displayFlag |= DISPLAY_FLAG_ROTATE_CAMERA_DIR;
        player->gimmickFlag &= ~PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_Y;
        player->gimmickCamOffsetY = 0;
    }
}

void Player__Action_AnchorRope(Player *player, GameObjectTask *other)
{
    Player__Action_FollowParent(player, other, FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0));

    SetTaskState(&player->objWork, Player__State_AnchorRope);

    player->playerFlag |= PLAYER_FLAG_ALLOW_TRICKS | PLAYER_FLAG_USER_FLAG;
    player->objWork.userFlag |= PLAYER_CHILDFLAG_CAN_JUMP | PLAYER_CHILDFLAG_FOLLOW_PREV_POS | PLAYER_CHILDFLAG_FORCE_LAUNCH_ACTION;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    player->gimmickFlag |= PLAYER_GIMMICK_HIDE_SUPERBOOST | PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_X;
    player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN;

    player->gimmickCamOffsetX = 0;
    Player__ChangeAction(player, PLAYER_ACTION_ANCHOR_ROPE);
    player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING | DISPLAY_FLAG_FLIP_X;

    player->objWork.dir.x = player->objWork.dir.y = player->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
}

void Player__State_AnchorRope(Player *work)
{
    Player__State_FollowParent(work);

    if (StageTaskStateMatches(&work->objWork, Player__State_AnchorRope))
    {
        GameObjectTask *gimmick = work->gimmickObj;
        if (gimmick != NULL)
        {
            fx32 distX     = gimmick->objWork.position.x - work->objWork.position.x;
            fx32 distPrevX = gimmick->objWork.position.x - work->objWork.prevPosition.x;

            if ((distX <= FLOAT_TO_FX32(0.0) && distPrevX > FLOAT_TO_FX32(0.0)) || (distX >= FLOAT_TO_FX32(0.0) && distPrevX < FLOAT_TO_FX32(0.0)))
            {
                if (work->objWork.position.z > FLOAT_TO_FX32(0.0))
                    PlayPlayerSfx(work, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_ANCHOR_ROPE);
            }
        }
    }
    else
    {
        work->objWork.position.z = FLOAT_TO_FX32(0.0);
    }
}

void Player__Action_BarrelGrab(Player *player, GameObjectTask *other)
{
    fx32 offsetX;
    if (player->characterID == CHARACTER_SONIC)
        offsetX = FLOAT_TO_FX32(40.0);
    else
        offsetX = FLOAT_TO_FX32(42.0);
    Player__Action_FollowParent(player, other, FLOAT_TO_FX32(0.0), offsetX, FLOAT_TO_FX32(0.0));

    SetTaskState(&player->objWork, Player__State_BarrelGrab);

    player->playerFlag |= PLAYER_FLAG_FINISHED_TRICK_COMBO;
    player->objWork.userFlag |= PLAYER_CHILDFLAG_FOLLOW_PREV_POS | PLAYER_CHILDFLAG_FORCE_JUMP_ACTION;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    player->gimmickFlag |= PLAYER_GIMMICK_HIDE_SUPERBOOST | PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_X;
    player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN;

    player->gimmickCamOffsetX = 0;
    player->objWork.userWork  = 0;
    player->objWork.userTimer = 0;
    Player__ChangeAction(player, PLAYER_ACTION_HOMING_ATTACK);
    player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

    ObjRect__SetAttackStat(&player->colliders[1], OBS_RECT_WORK_ATTR_NONE, PLAYER_HITPOWER_VULNERABLE);
    player->colliders[0].defPower = PLAYER_DEFPOWER_INVINCIBLE;
    player->blinkTimer            = 0;
    player->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

    player->objWork.dir.x = player->objWork.dir.y = player->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
}

void Player__State_BarrelGrab(Player *work)
{
    if (work->gimmickObj != NULL && (work->gimmickObj->flags & 2) != 0)
        work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;

    work->objWork.userWork &= ~1;

    if ((work->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
    {
        work->objWork.userWork |= 1;
        work->objWork.userTimer++;
    }

    if (work->objWork.userTimer >= 5)
        work->objWork.userWork |= 2;

    Player__State_FollowParent(work);

    if (!StageTaskStateMatches(&work->objWork, Player__State_BarrelGrab))
    {
        work->colliders[0].defPower = PLAYER_DEFPOWER_NORMAL;
        work->playerFlag |= PLAYER_FLAG_USER_FLAG;
        work->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

        if (work->characterID == CHARACTER_SONIC)
            work->objWork.position.y += FLOAT_TO_FX32(2.0);
    }
}

void Player__Action_TrampolineLand(Player *player, GameObjectTask *other)
{
    fx32 velX;
    fx32 velY;

    if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES) != 0)
    {
        velX = player->objWork.velocity.x;
        velY = player->objWork.velocity.y;
    }
    else
    {
        velX = MultiplyFX(player->objWork.groundVel, CosFX(player->objWork.dir.z));
        velY = MultiplyFX(player->objWork.groundVel, SinFX(player->objWork.dir.z));
    }

    if (velY >= 0 && (player->playerFlag & PLAYER_FLAG_DEATH) == 0)
    {
        Player__InitGimmick(player, TRUE);
        player->gimmickObj = other;

        if (velY < FLOAT_TO_FX32(6.0))
            velY = FLOAT_TO_FX32(6.0);

        player->gimmick.trampoline.velocityX = velX;
        player->gimmick.trampoline.velocityY = -velY;
        player->objWork.velocity.x           = FLOAT_TO_FX32(0.0);
        player->objWork.velocity.y           = velY;
        player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_IS_FALLING;
        player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;

        Player__ChangeAction(player, PLAYER_ACTION_JUMPFALL);
        player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
        ObjRect__SetAttackStat(&player->colliders[1], OBS_RECT_WORK_ATTR_NONE, PLAYER_HITPOWER_VULNERABLE);
        player->objWork.userWork = 0;
        SetTaskState(&player->objWork, Player__State_TrampolineLand);
    }
}

void Player__State_TrampolineLand(Player *work)
{
    work->objWork.velocity.y -= (work->objWork.velocity.y >> 2);

    if (work->objWork.velocity.y <= FLOAT_TO_FX32(2.0) && (work->inputKeyDown & PLAYER_INPUT_JUMP) != 0)
        work->objWork.userWork = 1;

    if (work->objWork.velocity.y <= FLOAT_TO_FX32(0.25))
    {
        GameObjectTask *trampoline = work->gimmickObj;

        fx32 velY = FLOAT_TO_FX32(0.0);
        if (work->objWork.userWork != 0)
            velY = -FLOAT_TO_FX32(2.0);

        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;

        if (work->objWork.groundVel >= 0)
        {
            if (work->objWork.groundVel > work->spdThresholdDash)
                work->objWork.groundVel = work->spdThresholdDash;
        }
        else
        {
            if (work->objWork.groundVel < -work->spdThresholdDash)
                work->objWork.groundVel = -work->spdThresholdDash;
        }

        if (work->objWork.velocity.x >= 0)
        {
            if (work->objWork.velocity.x > work->spdThresholdDash)
                work->objWork.velocity.x = work->spdThresholdDash;
        }
        else
        {
            if (work->objWork.velocity.x < -work->spdThresholdDash)
                work->objWork.velocity.x = -work->spdThresholdDash;
        }

        Player__Action_TrampolineBounce(work, FLOAT_TO_FX32(0.0), work->gimmick.trampoline.velocityY + velY);
        work->inputLock = 2;
        Player__Action_AllowTrickCombos(work, trampoline);
        work->gimmickObj = NULL;
    }
}

void Player__Action_TrampolineBounce(Player *player, fx32 velX, fx32 velY)
{
    Player__Action_GimmickLaunch(player, velX, velY);

    player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    player->objWork.userTimer = 1;
    player->objWork.displayFlag |= DISPLAY_FLAG_ENABLE_ANIMATION_BLENDING;

    Player__ChangeAction(player, PLAYER_ACTION_TRAMPOLINE);
    ObjRect__SetAttackStat(&player->colliders[1], OBS_RECT_WORK_ATTR_NONE, PLAYER_HITPOWER_VULNERABLE);

    PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TRAMPOLINE);
}

void Player__Action_EnterCannon(Player *player, GameObjectTask *other, CannonPlayerEntryType type)
{
    Player__InitGimmick(player, FALSE);
    Player__InitState(player);

    player->gimmickObj = other;

    switch (type)
    {
        case PLAYER_CANNON_ENTRY_FALL_INTO:
            Player__ChangeAction(player, PLAYER_ACTION_JUMPFALL);
            player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            SetTaskState(&player->objWork, Player__State_CannonEnter_FallInto);
            break;

        case PLAYER_CANNON_ENTRY_WALK_INTO:
            Player__ChangeAction(player, PLAYER_ACTION_WALK2);
            player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;

            if (player->objWork.position.x < other->objWork.position.x)
                player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
            else
                player->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;

            SetTaskState(&player->objWork, Player__State_CannonEnter_WalkInto);
            break;

        case PLAYER_CANNON_ENTRY_ROTATE_INTO:
        default:
            Player__ChangeAction(player, PLAYER_ACTION_HANG_ROT);
            player->objWork.displayFlag |= DISPLAY_FLAG_PAUSED;
            Player__SetAnimFrame(player, FLOAT_TO_FX32(40.0));
            player->objWork.userTimer = FLOAT_TO_FX32(40.0);

            if (player->objWork.position.x < other->objWork.position.x)
            {
                player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
                player->objWork.position.x = other->objWork.position.x - FLOAT_TO_FX32(14.0);
                player->objWork.position.y = other->objWork.position.y - FLOAT_TO_FX32(76.0);
            }
            else
            {
                player->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
                player->objWork.position.x = other->objWork.position.x + FLOAT_TO_FX32(14.0);
                player->objWork.position.y = other->objWork.position.y - FLOAT_TO_FX32(76.0);
            }

            player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
            SetTaskState(&player->objWork, Player__State_CannonEnter_RotateInto);
            player->objWork.velocity.y = FLOAT_TO_FX32(0.0);
            break;
    }

    Player__Action_StopSuperBoost(player);
    Player__Action_StopBoost(player);

    player->blinkTimer = 0;

    player->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    player->colliders[0].defPower = PLAYER_DEFPOWER_INVINCIBLE;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_IS_FALLING;
    player->gimmickFlag |= PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_XY;

    player->gimmickCamOffsetX = 0;
    player->gimmickCamOffsetY = 64;
    player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN | PLAYER_FLAG_DISABLE_CAMERA_OFFSET;
    player->objWork.groundVel = player->objWork.velocity.x = FLOAT_TO_FX32(0.0);
    player->objWork.dir.z                                  = FLOAT_DEG_TO_IDX(0.0);
    player->objWork.userWork                               = 0;
    player->objWork.userFlag                               = PLAYER_CANNON_FLAG_NONE;
    player->gimmick.cannonEntry.startX                     = player->objWork.position.x;
    player->gimmick.cannonEntry.startY                     = player->objWork.position.y;
}

void Player__State_CannonEnter_FallInto(Player *work)
{
    Cannon *cannon = (Cannon *)work->gimmickObj;

    if (cannon != NULL)
    {
        work->objWork.prevPosition.x = work->objWork.position.x;
        work->objWork.prevPosition.y = work->objWork.position.y;
        if (work->objWork.userWork == 0)
        {
            work->objWork.position.x =
                ObjDiffSet(work->objWork.position.x, cannon->gameWork.objWork.position.x, work->gimmick.cannonEntry.startX, 1, FLOAT_TO_FX32(4.0), FLOAT_TO_FX32(0.5));

            if (work->objWork.position.y >= cannon->gameWork.objWork.position.y - FLOAT_TO_FX32(39.0))
            {
                work->objWork.position.y = cannon->gameWork.objWork.position.y - FLOAT_TO_FX32(39.0);

                work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
                work->objWork.velocity.y = FLOAT_TO_FX32(0.0);
            }

            if (work->objWork.position.x == cannon->gameWork.objWork.position.x && work->objWork.position.y == cannon->gameWork.objWork.position.y - FLOAT_TO_FX32(39.0))
            {
                SetTaskState(&work->objWork, Player__State_InsideCannon);
                work->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
                work->objWork.userFlag |= PLAYER_CANNON_FLAG_IN_CANNON;
            }
        }
    }
    else
    {
        work->colliders[0].defPower = PLAYER_DEFPOWER_NORMAL;

        if (work->actionGroundIdle != NULL)
        {
            Player__InitState(work);

            // TODO: I can't figure out what this must be, because it can't possibly be missing the 1st argument can it?
            // until then, I've added a "corrected" version as a non-matching solution, in the event the codebase needs to be more modular
#ifdef NON_MATCHING
            work->actionGroundIdle(work);
#else
            ((void (*)(void))work->actionGroundIdle)();
#endif
        }
    }
}

void Player__State_CannonEnter_WalkInto(Player *work)
{
    Cannon *cannon = (Cannon *)work->gimmickObj;

    if (cannon != NULL)
    {
        work->objWork.position.x =
            ObjDiffSet(work->objWork.position.x, cannon->gameWork.objWork.position.x, work->gimmick.cannonEntry.startX, 1, FLOAT_TO_FX32(4.0), FLOAT_TO_FX32(0.5));
        if (work->objWork.position.x == cannon->gameWork.objWork.position.x)
        {
            SetTaskState(&work->objWork, Player__State_CannonEnter_FallInto);
            Player__ChangeAction(work, PLAYER_ACTION_JUMPFALL);

            work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_IS_FALLING;
            work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT);
        }
    }
    else
    {
        work->colliders[0].defPower = PLAYER_DEFPOWER_NORMAL;

        if (work->actionGroundIdle != NULL)
        {
            Player__InitState(work);

            // TODO: I can't figure out what this must be, because it can't possibly be missing the 1st argument can it?
            // until then, I've added a "corrected" version as a non-matching solution, in the event the codebase needs to be more modular
#ifdef NON_MATCHING
            work->actionGroundIdle(work);
#else
            ((void (*)(void))work->actionGroundIdle)();
#endif
        }
    }
}

void Player__State_CannonEnter_RotateInto(Player *work)
{
    enum PlayerCannonEnterMode_
    {
        PLAYER_CANNONENTER_MODE_ROTATE_ANIMATE,
        PLAYER_CANNONENTER_MODE_ROTATE_CONTROLLED,
        PLAYER_CANNONENTER_MODE_FALL_INTO,
    };

    Cannon *cannon = (Cannon *)work->gimmickObj;

    if (cannon != NULL)
    {
        work->objWork.prevPosition.x = work->objWork.position.x;
        work->objWork.prevPosition.y = work->objWork.position.y;

        switch (work->objWork.userWork)
        {
            case PLAYER_CANNONENTER_MODE_ROTATE_ANIMATE:
                work->objWork.userTimer -= FLOAT_TO_FX32(2.0);
                if (work->objWork.userTimer < 0)
                {
                    work->objWork.userWork++;
                    work->objWork.userTimer = NNS_G3dAnmObjGetNumFrame(work->objWork.obj_3d->ani.currentAnimObj[B3D_ANIM_JOINT_ANIM]) - 1;
                }
                Player__SetAnimFrame(work, work->objWork.userTimer);
                break;

            case PLAYER_CANNONENTER_MODE_ROTATE_CONTROLLED:
                work->objWork.userTimer -= FLOAT_TO_FX32(2.0);
                Player__SetAnimFrame(work, work->objWork.userTimer);

                if (work->objWork.userTimer <= FLOAT_TO_FX32(50.0))
                {
                    work->objWork.userWork++;
                    work->objWork.displayFlag |= DISPLAY_FLAG_ENABLE_ANIMATION_BLENDING;
                    Player__ChangeAction(work, PLAYER_ACTION_JUMPFALL);
                    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
                    work->objWork.displayFlag &= ~DISPLAY_FLAG_PAUSED;
                }
                break;

            case PLAYER_CANNONENTER_MODE_FALL_INTO:
                work->objWork.position.x =
                    ObjDiffSet(work->objWork.position.x, cannon->gameWork.objWork.position.x, work->gimmick.cannonEntry.startX, 1, FLOAT_TO_FX32(4.0), FLOAT_TO_FX32(1.0));
                work->objWork.position.y = ObjDiffSet(work->objWork.position.y, cannon->gameWork.objWork.position.y - FLOAT_TO_FX32(39.0), work->gimmick.cannonEntry.startY, 1,
                                                      FLOAT_TO_FX32(4.0), FLOAT_TO_FX32(1.0));

                if (work->objWork.position.x == cannon->gameWork.objWork.position.x && work->objWork.position.y == cannon->gameWork.objWork.position.y - FLOAT_TO_FX32(39.0))
                {
                    SetTaskState(&work->objWork, Player__State_InsideCannon);
                    work->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
                    work->objWork.userFlag |= PLAYER_CANNON_FLAG_IN_CANNON;
                }
                break;
        }

        work->objWork.move.x = work->objWork.position.x - work->objWork.prevPosition.x;
        work->objWork.move.y = work->objWork.position.y - work->objWork.prevPosition.y;
    }
    else
    {
        work->colliders[0].defPower = PLAYER_DEFPOWER_NORMAL;

        if (work->actionGroundIdle != NULL)
        {
            Player__InitState(work);

            // TODO: I can't figure out what this must be, because it can't possibly be missing the 1st argument can it?
            // until then, I've added a "corrected" version as a non-matching solution, in the event the codebase needs to be more modular
#ifdef NON_MATCHING
            work->actionGroundIdle(work);
#else
            ((void (*)(void))work->actionGroundIdle)();
#endif
        }
    }
}

void Player__State_InsideCannon(Player *work)
{
    if (work->gimmickObj != NULL)
    {
        work->objWork.dir.y    = FLOAT_DEG_TO_IDX(90.0);
        work->objWork.offset.z = -FLOAT_TO_FX32(16.0);
    }
    else
    {
        work->colliders[0].defPower = PLAYER_DEFPOWER_NORMAL;

        if (work->actionGroundIdle != NULL)
        {
            Player__InitState(work);

            // TODO: I can't figure out what this must be, because it can't possibly be missing the 1st argument can it?
            // until then, I've added a "corrected" version as a non-matching solution, in the event the codebase needs to be more modular
#ifdef NON_MATCHING
            work->actionGroundIdle(work);
#else
            ((void (*)(void))work->actionGroundIdle)();
#endif
        }
    }
}

void Player__Action_FireCannon(Player *player, GameObjectTask *other)
{
    if (StageTaskStateMatches(&player->objWork, Player__State_InsideCannon))
    {
        player->gimmickObj = other;
        Player__ChangeAction(player, PLAYER_ACTION_AIRRISE);

        player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
        player->objWork.velocity.y = FLOAT_TO_FX32(0.0);
        player->objWork.displayFlag &= ~(DISPLAY_FLAG_FLIP_X | DISPLAY_FLAG_ROTATE_CAMERA_DIR);

        player->objWork.dir = other->objWork.dir;

        player->objWork.moveFlag |=
            STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_IS_FALLING;
        player->gimmickCamOffsetY = 25;
        player->playerFlag |= PLAYER_FLAG_DISABLE_CAMERA_OFFSET;
        player->objWork.userWork = 0;
        player->objWork.userFlag = PLAYER_CANNONPATH_FLAG_NONE;
        SetTaskState(&player->objWork, Player__State_CannonLaunched);
        PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_PL_CANNON);
    }
}

void Player__State_CannonLaunched(Player *work)
{
    CannonPath *cannonPath = (CannonPath *)work->gimmickObj;

    if (cannonPath != NULL)
    {
        work->objWork.prevPosition = work->objWork.position;

        if (cannonPath->gameWork.objWork.userWork < CANNONPATH_MODE_BEGIN_EXIT_PATH)
        {
            work->objWork.position = cannonPath->gameWork.objWork.position;

            work->objWork.offset.z = GetCannonPlayerPosZ();
        }
        else
        {
            work->objWork.position.x = cannonPath->gameWork.objWork.position.x;
            work->objWork.position.y = cannonPath->gameWork.objWork.position.y;
        }

        switch (cannonPath->gameWork.objWork.userWork)
        {
            case CANNONPATH_MODE_MOVE_TO_PATH:
            case CANNONPATH_MODE_READY_PATH_TRAVERSE:
                work->objWork.dir.x = ObjRoopMove16(work->objWork.dir.x, FLOAT_DEG_TO_IDX(67.5), FLOAT_DEG_TO_IDX(4.921875));
                work->objWork.dir.y = ObjRoopMove16(work->objWork.dir.y, FLOAT_DEG_TO_IDX(315.0), FLOAT_DEG_TO_IDX(4.921875));
                work->objWork.dir.z = ObjRoopMove16(work->objWork.dir.z, FLOAT_DEG_TO_IDX(90.0), FLOAT_DEG_TO_IDX(4.921875));
                break;

            case CANNONPATH_MODE_TRAVERSE_PATH:
                if ((work->objWork.userFlag & PLAYER_CANNONPATH_FLAG_COMBO_B_BUTTON) != 0 && (work->inputKeyPress & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_R)) == PAD_BUTTON_B)
                {
                    if (work->actionState == PLAYER_ACTION_TRICK_SUCCESS1)
                    {
                        Player__ChangeAction(work, PLAYER_ACTION_TRICK_SUCCESS2);
                        Player__GiveTension(work, PLAYER_TENSION_TRICK >> work->tensionPenalty);
                    }
                    else
                    {
                        Player__ChangeAction(work, PLAYER_ACTION_TRICK_SUCCESS1);
                        Player__GiveTension(work, PLAYER_TENSION_TRICK >> work->tensionPenalty);
                    }
                    work->objWork.userFlag &= ~PLAYER_CANNONPATH_FLAG_COMBO_B_BUTTON;
                    Player__GiveScore(work, PLAYER_SCOREBONUS_TRICK);

                    if ((work->objWork.userFlag & PLAYER_CANNONPATH_FLAG_FORCE_COMBO_FINISH) != 0)
                    {
#ifdef NON_MATCHING
                        StarCombo__FinishTrickCombo(work, TRUE);
#else
                        ((void (*)(Player *))StarCombo__FinishTrickCombo)(work);
#endif
                    }
                    else
                    {
                        StarCombo__PerformTrick(work);
                    }
                    PlayHandleStageSfx(&work->seqPlayers[PLAYER_SEQPLAYER_COMMON], SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TRICK_DASH);
                }
                else if ((work->objWork.userFlag & PLAYER_CANNONPATH_FLAG_COMBO_A_BUTTON) != 0
                         && (work->inputKeyPress & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_R)) == PAD_BUTTON_A)
                {
                    work->tensionPenalty = 0;
                    Player__ChangeAction(work, PLAYER_ACTION_TRICK_FINISH);
                    work->objWork.userFlag &= ~PLAYER_CANNONPATH_FLAG_COMBO_A_BUTTON;
                    Player__GiveTension(work, PLAYER_TENSION_TRICKFINISH >> work->tensionPenalty);
                    Player__GiveScore(work, PLAYER_SCOREBONUS_TRICK_FINISH);

                    if ((work->objWork.userFlag & PLAYER_CANNONPATH_FLAG_FORCE_COMBO_FINISH) != 0)
                    {
#ifdef NON_MATCHING
                        StarCombo__FinishTrickCombo(work, TRUE);
#else
                        ((void (*)(Player *))StarCombo__FinishTrickCombo)(work);
#endif
                    }
                    else
                    {
                        StarCombo__PerformTrick(work);
                    }
                    PlayHandleStageSfx(&work->seqPlayers[PLAYER_SEQPLAYER_COMMON], SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TRICK_DASH);
                }
                else if ((work->objWork.userFlag & PLAYER_CANNONPATH_FLAG_COMBO_R_BUTTON) != 0
                         && (work->inputKeyPress & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_R)) == PAD_BUTTON_R)
                {
                    work->tensionPenalty = 0;
                    Player__ChangeAction(work, PLAYER_ACTION_TRICK_FINISH_H_01);
                    work->objWork.userFlag &= ~PLAYER_CANNONPATH_FLAG_COMBO_R_BUTTON;
                    Player__GiveTension(work, PLAYER_TENSION_TRICKFINISH >> work->tensionPenalty);
                    Player__GiveScore(work, PLAYER_SCOREBONUS_TRICK);

                    if ((work->objWork.userFlag & PLAYER_CANNONPATH_FLAG_FORCE_COMBO_FINISH) != 0)
                    {
#ifdef NON_MATCHING
                        StarCombo__FinishTrickCombo(work, TRUE);
#else
                        ((void (*)(Player *))StarCombo__FinishTrickCombo)(work);
#endif
                    }
                    else
                    {
                        StarCombo__PerformTrick(work);
                    }
                    PlayHandleStageSfx(&work->seqPlayers[PLAYER_SEQPLAYER_COMMON], SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TRICK_DASH);
                }

                if (work->actionState != PLAYER_ACTION_AIRRISE)
                {
                    if ((work->objWork.displayFlag & DISPLAY_FLAG_DID_FINISH) != 0)
                    {
                        work->objWork.displayFlag |= DISPLAY_FLAG_ENABLE_ANIMATION_BLENDING;
                        Player__ChangeAction(work, PLAYER_ACTION_AIRRISE);
                        work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
                    }
                }

                break;

            case CANNONPATH_MODE_BEGIN_EXIT_PATH:
                work->objWork.position.z = cannonPath->gameWork.objWork.position.z + GetCannonPlayerPosZ();
                break;

            case CANNONPATH_MODE_EXIT_PATH:
                if (GetCannonPlayerPosZ() > -FLOAT_TO_FX32(200.0))
                {
                    work->objWork.dir.x = ObjRoopMove16(work->objWork.dir.x, FLOAT_DEG_TO_IDX(0.0), FLOAT_DEG_TO_IDX(1.0));
                    work->objWork.dir.y = ObjRoopMove16(work->objWork.dir.y, FLOAT_DEG_TO_IDX(0.0), FLOAT_DEG_TO_IDX(1.0));
                    work->objWork.dir.z = ObjRoopMove16(work->objWork.dir.z, FLOAT_DEG_TO_IDX(0.0), FLOAT_DEG_TO_IDX(2.0));
                }

                if (GetCannonPlayerPosZ() > -FLOAT_TO_FX32(300.0))
                    work->objWork.position.z = ObjSpdDownSet(work->objWork.position.z, FLOAT_TO_FX32(1.0)) & 0xFFFFF000;

                work->gimmickCamOffsetY--;
                if (work->gimmickCamOffsetY < 0)
                    work->gimmickCamOffsetY = 0;

                if (work->actionState != PLAYER_ACTION_JUMPFALL && work->objWork.dir.z <= FLOAT_DEG_TO_IDX(45.0))
                {
                    work->objWork.displayFlag |= DISPLAY_FLAG_ENABLE_ANIMATION_BLENDING;
                    Player__ChangeAction(work, PLAYER_ACTION_JUMPFALL);
                    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
                }
                break;
        }

        work->objWork.move.x = work->objWork.position.x - work->objWork.prevPosition.x;
        work->objWork.move.y = work->objWork.position.y - work->objWork.prevPosition.y;
        work->objWork.move.z = work->objWork.position.z - work->objWork.prevPosition.z;
    }
    else
    {
        work->colliders[0].defPower = PLAYER_DEFPOWER_NORMAL;

        if (work->actionGroundIdle != NULL)
        {
            Player__InitState(work);

            // TODO: I can't figure out what this must be, because it can't possibly be missing the 1st argument can it?
            // until then, I've added a "corrected" version as a non-matching solution, in the event the codebase needs to be more modular
#ifdef NON_MATCHING
            work->actionGroundIdle(work);
#else
            ((void (*)(void))work->actionGroundIdle)();
#endif
        }
    }
}

void Player__Action_ExitCannonPath(Player *player, GameObjectTask *other)
{
    if (StageTaskStateMatches(&player->objWork, Player__State_CannonLaunched))
    {
        player->objWork.moveFlag &=
            ~(STAGE_TASK_MOVE_FLAG_IS_FALLING | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES);
        player->objWork.displayFlag |= DISPLAY_FLAG_ROTATE_CAMERA_DIR;
        player->gimmickFlag &= ~(PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_XY | PLAYER_GIMMICK_SNAP_CAM_FOCUS_TO_GIMMICK_XY);

        player->gimmickCamOffsetX = 0;
        player->gimmickCamOffsetY = 0;
        player->playerFlag &= ~(PLAYER_FLAG_DISABLE_CAMERA_OFFSET | PLAYER_FLAG_DISABLE_TENSION_DRAIN);
        player->colliders[0].defPower = PLAYER_DEFPOWER_NORMAL;

        player->objWork.dir.y = FLOAT_DEG_TO_IDX(0.0);
        Player__Action_Launch(player);

        player->objWork.velocity.x = player->objWork.move.x;
        player->objWork.velocity.y = player->objWork.move.y;
    }
}

void Player__Action_EnterCannonRingTrigger(Player *player, u32 type)
{
    u32 button = type & ~CANNONRING_TYPE_FORCE_COMBO_FINISH;
    if (StageTaskStateMatches(&player->objWork, Player__State_CannonLaunched))
    {
        if (button >= CANNONRING_TYPE_COUNT)
            button = CANNONRING_TYPE_A_BUTTON;

        player->objWork.userFlag = (player->objWork.userFlag | (1 << (button + 1))) & ~PLAYER_CANNONPATH_FLAG_FORCE_COMBO_FINISH;

        if (type & CANNONRING_TYPE_FORCE_COMBO_FINISH)
            player->objWork.userFlag |= PLAYER_CANNONPATH_FLAG_FORCE_COMBO_FINISH;
    }
}

void Player__Action_ExitCannonRingTrigger(Player *player, u16 type)
{
    if (StageTaskStateMatches(&player->objWork, Player__State_CannonLaunched))
        player->objWork.userFlag &= ~(1 << (type + 1));
}

void Player__Gimmick_JumpBox(Player *player, GameObjectTask *other, CharacterID characterID)
{
    if ((player->playerFlag & PLAYER_FLAG_DEATH) != 0)
        return;

    Player__InitGimmick(player, FALSE);
    player->gimmickObj = other;

    Player__ChangeAction(player, PLAYER_ACTION_HANG_ROT);

    player->objWork.displayFlag |= DISPLAY_FLAG_PAUSED;
    Player__SetAnimFrame(player, FLOAT_TO_FX32(35.0));
    player->objWork.userTimer = FLOAT_TO_FX32(35.0);

    if (player->characterID == characterID)
        player->objWork.userFlag = FALSE;
    else
        player->objWork.userFlag = TRUE;

    player->gimmickFlag |= PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_XY;
    player->gimmickCamOffsetX = 0;
    player->gimmickCamOffsetY = 64;

    player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;

    player->objWork.velocity.x = player->objWork.velocity.y = 0;

    player->objWork.dir.z    = FLOAT_DEG_TO_IDX(0.0);
    player->objWork.userWork = JUMPBOX_STATE_CLIMBING;

    player->gimmick.jumpBox.progress = FLOAT_TO_FX32(0.0);
    player->gimmick.jumpBox.startX   = player->objWork.position.x;
    player->gimmick.jumpBox.startY   = player->objWork.position.y;

    SetTaskState(&player->objWork, Player__State_JumpBox);
    PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_JUMP);
}

void Player__State_JumpBox(Player *work)
{
    GameObjectTask *gimmickObj = work->gimmickObj;
    fx32 xOffset;
    fx32 launchDir;
    u16 dir;
    u16 id;
    u32 x, y;
    u32 velXStore, velYStore;

    if (work->gimmickObj == NULL)
    {
        work->actionJump(work);
        return;
    }

    work->objWork.prevPosition = work->objWork.position;

    switch (work->objWork.userWork)
    {
            // preparing...
            // the player is moving towards the target position to vault over here
        case JUMPBOX_STATE_CLIMBING:
            if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) == 0)
                xOffset = -FLOAT_TO_FX32(2.0);
            else
                xOffset = FLOAT_TO_FX32(2.0);

            work->objWork.userTimer -= FLOAT_TO_FX32(0.625);
            work->gimmick.jumpBox.progress += FLOAT_TO_FX32(0.125);

            if (work->gimmick.jumpBox.progress >= FLOAT_TO_FX32(1.0))
            {
                work->objWork.userWork++;
                work->objWork.position.x = gimmickObj->objWork.position.x;
                work->objWork.position.y = gimmickObj->objWork.position.y - FLOAT_TO_FX32(62.0);
                EffectButtonPrompt__Create(&work->objWork, 1);
            }
            else
            {
                work->objWork.position.x = mtLerp(work->gimmick.jumpBox.progress, work->gimmick.jumpBox.startX, gimmickObj->objWork.position.x + xOffset);
                work->objWork.position.y = mtLerpEx(work->gimmick.jumpBox.progress, work->gimmick.jumpBox.startY, gimmickObj->objWork.position.y - FLOAT_TO_FX32(62.0), 2);
            }

            break;

            // main action area: press the jump button!!
            // player is vaulting over the jumpbox here!
        case JUMPBOX_STATE_VAULTING:
            work->objWork.userTimer += -FLOAT_TO_FX32(1.208251953125);
            if (work->objWork.userTimer <= FLOAT_TO_FX32(1.0))
            {
                work->objWork.userWork++;
                work->gimmick.jumpBox.animSpeed = -FLOAT_TO_FX32(1.208251953125);
                break;
            }

            if ((work->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
            {
                id               = work->gimmickObj->mapObject->id;
                work->gimmickObj = NULL;
                work->gimmickFlag &= ~(PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_XY);
                work->gimmickCamOffsetX = 0;
                work->gimmickCamOffsetY = 0;
                work->playerFlag &= ~PLAYER_FLAG_DISABLE_TENSION_DRAIN;
                work->objWork.displayFlag &= ~DISPLAY_FLAG_PAUSED;
                work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);

                launchDir = (work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0 ? -1 : 1;

                if ((work->objWork.userFlag & CHARACTER_BLAZE) != 0)
                {
                    if (id == MAPOBJECT_240)
                    {
                        y = gimmickObj->mapObject->height;
                        x = gimmickObj->mapObject->width;

                        if (y > 16)
                            y = 16;

                        if (x > 4)
                            x = 4;

                        Player__Action_JumpBoxPlaneSwitchLaunch(work, launchDir * (FLOAT_TO_FX32(1.3125) * x + FLOAT_TO_FX32(7.5)), -FLOAT_TO_FX32(1.3125) * y - FLOAT_TO_FX32(4.0),
                                                                FLOAT_TO_FX32(4.0));
                    }
                    else
                    {
                        x = MTM_MATH_CLIP(gimmickObj->mapObject->top, 0, 4);

                        Player__Action_JumpBoxLaunch(work, launchDir * (FLOAT_TO_FX32(1.3125) * x + FLOAT_TO_FX32(7.5)), -FLOAT_TO_FX32(4.0));
                    }
                }
                else
                {
                    dir = MultiplyFX(FX_Div(work->objWork.userTimer, NNS_G3dAnmObjGetNumFrame(work->objWork.obj_3d->ani.currentAnimObj[B3D_ANIM_JOINT_ANIM])), FLOAT_TO_FX32(16.0));

                    if (id == MAPOBJECT_240)
                    {
                        y = MTM_MATH_CLIP(gimmickObj->mapObject->top, 0, 16);
                        x = MTM_MATH_CLIP(gimmickObj->mapObject->left, 0, 9);

                        Player__Action_JumpBoxPlaneSwitchLaunch(work, launchDir * (FLOAT_TO_FX32(1.3125) * x + FLOAT_TO_FX32(2.0)), -FLOAT_TO_FX32(1.3125) * y - FLOAT_TO_FX32(7.5),
                                                                -FLOAT_TO_FX32(4.0));
                    }
                    else
                    {
                        y = MTM_MATH_CLIP(gimmickObj->mapObject->left, 0, 16);

                        Player__Action_JumpBoxLaunch(work, FX32_FROM_WHOLE(launchDir << 1), -FLOAT_TO_FX32(1.3125) * y - FLOAT_TO_FX32(7.5));
                    }

                    if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
                    {
                        dir += FLOAT_DEG_TO_IDX(180.0);
                    }
                    else
                    {
                        dir = FLOAT_DEG_TO_IDX(180.0) - dir;
                    }
                    work->objWork.dir.z = dir;
                }

                Player__Action_AllowTrickCombos(work, gimmickObj);
                PlayPlayerSfx(work, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_TOBIBAKO);
                return;
            }
            break;

            // reached the other side of the jumpbox... its over
            // player is vaulting over the other side of the jumpbox here
        case JUMPBOX_STATE_VAULTED:
            work->objWork.userTimer += work->gimmick.jumpBox.animSpeed;
            work->gimmick.jumpBox.animSpeed -= FLOAT_TO_FX32(0.0625);

            if (work->objWork.userTimer < 0)
            {
                work->objWork.userTimer += NNS_G3dAnmObjGetNumFrame(work->objWork.obj_3d->ani.currentAnimObj[B3D_ANIM_JOINT_ANIM]) - 1;
                work->objWork.userWork++;

                if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
                    work->objWork.velocity.x = -FLOAT_TO_FX32(2.0);
                else
                    work->objWork.velocity.x = FLOAT_TO_FX32(2.0);

                work->objWork.velocity.y = FLOAT_TO_FX32(0.5);
            }

            break;

            // finishing up...
            // player is letting go of the jump bpx here
        case JUMPBOX_STATE_EXIT:
            work->objWork.userTimer += work->gimmick.jumpBox.animSpeed;
            work->gimmick.jumpBox.animSpeed -= FLOAT_TO_FX32(0.0625);

            if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
                work->objWork.velocity.x = ObjSpdUpSet(work->objWork.velocity.x, -FLOAT_TO_FX32(0.25), FLOAT_TO_FX32(2.0));
            else
                work->objWork.velocity.x = ObjSpdUpSet(work->objWork.velocity.x, FLOAT_TO_FX32(0.25), FLOAT_TO_FX32(2.0));

            work->objWork.velocity.y = ObjSpdUpSet(work->objWork.velocity.y, FLOAT_TO_FX32(0.03125), FLOAT_TO_FX32(5.0));
            work->objWork.position.x += work->objWork.velocity.x;
            work->objWork.position.y += work->objWork.velocity.y;

            if (work->objWork.userTimer <= FLOAT_TO_FX32(46.0))
            {
                work->gimmickObj = NULL;
                work->gimmickFlag &= ~(PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_XY);
                work->gimmickCamOffsetX = 0;
                work->gimmickCamOffsetY = 0;
                work->playerFlag &= ~PLAYER_FLAG_DISABLE_TENSION_DRAIN;
                work->objWork.displayFlag &= ~DISPLAY_FLAG_PAUSED;
                work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);

                if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
                    work->objWork.groundVel -= FLOAT_TO_FX32(1.0);
                else
                    work->objWork.groundVel += FLOAT_TO_FX32(1.0);

                velXStore = work->objWork.velocity.x;
                velYStore = work->objWork.velocity.y;
                work->objWork.displayFlag |= DISPLAY_FLAG_ENABLE_ANIMATION_BLENDING;
                Player__Action_Launch(work);
                work->objWork.velocity.x = velXStore;
                work->objWork.velocity.y = velYStore;

                return;
            }
            break;

        default:
            break;
    }

    Player__SetAnimFrame(work, work->objWork.userTimer);
    work->objWork.move.x = work->objWork.position.x - work->objWork.prevPosition.x;
    work->objWork.move.y = work->objWork.position.y - work->objWork.prevPosition.y;
}

void Player__Action_JumpBoxLaunch(Player *player, fx32 velX, fx32 velY)
{
    Player__Action_GimmickLaunch(player, velX, velY);

    if (MATH_ABS(velY) > MATH_ABS(velX))
    {
        if ((player->gimmickFlag & PLAYER_GIMMICK_SNOWBOARD) == 0)
        {
            Player__ChangeAction(player, PLAYER_ACTION_AIRRISE);
        }
        else
        {
            Player__ChangeAction(player, PLAYER_ACTION_AIRRISE_SNOWBOARD);
            ChangePlayerSnowboardAction(player, PLAYERSNOWBOARD_ACTION_AIRRISE);
        }
    }
}

void Player__Action_JumpBoxPlaneSwitchLaunch(Player *player, fx32 velX, fx32 velY, fx32 velZ)
{
    player->objWork.groundVel  = 0;
    player->objWork.velocity.x = player->objWork.velocity.y = 0;

    Player__Action_GimmickLaunch(player, velX, velY);
    Player__ChangeAction(player, PLAYER_ACTION_AIRRISE);
    player->objWork.velocity.z = velZ;
    player->playerFlag |= PLAYER_FLAG_DISABLE_INPUT_READ | PLAYER_FLAG_SLOWMO | PLAYER_FLAG_DISABLE_TRICK_FINISHER | PLAYER_FLAG_FINISHED_TRICK_COMBO;
    player->slomoTimer   = 0;
    player->inputKeyDown = player->inputKeyPress = player->inputKeyRepeat = PAD_INPUT_NONE_MASK;
    player->gimmickFlag |= PLAYER_GIMMICK_DISABLE_Z_AUTO_RETURN;

    if (velZ <= 0)
        player->objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;
    else
        player->objWork.flag &= ~STAGE_TASK_FLAG_ON_PLANE_B;

    if (velZ < 0)
    {
        if (velX >= 0)
        {
            player->objWork.dir.y = -FLOAT_DEG_TO_IDX(45.0);
        }
        else
        {
            player->objWork.dir.y = FLOAT_DEG_TO_IDX(45.0);
        }
    }
    else
    {
        if (velX >= 0)
        {
            player->objWork.dir.y = FLOAT_DEG_TO_IDX(45.0);
        }
        else
        {
            player->objWork.dir.y = -FLOAT_DEG_TO_IDX(45.0);
        }
    }

    player->colliders[0].defPower = PLAYER_DEFPOWER_INVINCIBLE;

    SetTaskState(&player->objWork, Player__State_JumpBoxPlaneSwitchLaunch);
}

void Player__State_JumpBoxPlaneSwitchLaunch(Player *work)
{
    work->colliders[0].defPower = PLAYER_DEFPOWER_INVINCIBLE;

    if (work->objWork.velocity.z >= 0)
    {
        if (work->objWork.position.z + work->objWork.velocity.z >= FLOAT_TO_FX32(50.0))
        {
            work->objWork.velocity.z = FLOAT_TO_FX32(50.0) - work->objWork.position.z;
        }
    }
    else
    {
        if (work->objWork.position.z + work->objWork.velocity.z <= -FLOAT_TO_FX32(80.0))
        {
            work->objWork.velocity.z = -FLOAT_TO_FX32(80.0) - work->objWork.position.z;
        }
    }

    work->objWork.dir.y = ObjRoopMove16(work->objWork.dir.y, 0, FLOAT_TO_FX32(0.03125));

    Player__State_Air(work);

    if (!StageTaskStateMatches(&work->objWork, Player__State_JumpBoxPlaneSwitchLaunch))
    {
        work->playerFlag &= ~(PLAYER_FLAG_DISABLE_INPUT_READ | PLAYER_FLAG_SLOWMO);
        work->objWork.dir.y         = 0;
        work->colliders[0].defPower = PLAYER_DEFPOWER_NORMAL;
    }
}

void Player__Action_PlaneSwitchSpring(Player *player, fx32 velX, fx32 velY)
{
    player->objWork.groundVel  = 0;
    player->objWork.velocity.x = player->objWork.velocity.y = 0;

    Player__Action_GimmickLaunch(player, velX, velY);
    player->playerFlag |= PLAYER_FLAG_SLOWMO | PLAYER_FLAG_DISABLE_TRICK_FINISHER | PLAYER_FLAG_USER_FLAG;
    player->slomoTimer = 0;

    PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_SPRING);

    if (player->objWork.position.z < 0)
    {
        player->objWork.velocity.z = FLOAT_TO_FX32(4.0);
    }
    else if (player->objWork.position.z > 0)
    {
        player->objWork.velocity.z = -FLOAT_TO_FX32(3.0);
    }

    player->objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;
    SetTaskState(&player->objWork, Player__State_PlaneSwitchSpring);
}

void Player__State_PlaneSwitchSpring(Player *work)
{
    u16 targetDir = 0;
    fx32 speed    = FLOAT_TO_FX32(0.0625);

    if (work->objWork.velocity.z >= 0)
    {
        if (work->objWork.position.z + work->objWork.velocity.z >= 0)
        {
            work->objWork.velocity.z = -work->objWork.position.z;
        }
    }
    else
    {
        if (work->objWork.position.z + work->objWork.velocity.z <= 0)
        {
            work->objWork.velocity.z = -work->objWork.position.z;
        }
    }

    if (work->objWork.velocity.z < 0)
    {
        speed = FLOAT_TO_FX32(0.25);

        if (work->objWork.velocity.x >= 0)
            targetDir = -FLOAT_DEG_TO_IDX(45.0);
        else
            targetDir = FLOAT_DEG_TO_IDX(45.0);
    }
    else if (work->objWork.velocity.z > 0)
    {
        speed = FLOAT_TO_FX32(0.25);

        if (work->objWork.velocity.x >= 0)
            targetDir = FLOAT_DEG_TO_IDX(45.0);
        else
            targetDir = -FLOAT_DEG_TO_IDX(45.0);
    }

    work->objWork.dir.y = ObjRoopMove16(work->objWork.dir.y, targetDir, speed);

    Player__State_Air(work);

    if (!StageTaskStateMatches(&work->objWork, Player__State_PlaneSwitchSpring) || (work->objWork.velocity.z == 0 && work->objWork.dir.y == 0))
    {
        work->objWork.dir.y = 0;
        work->gimmickFlag &= ~PLAYER_GIMMICK_DISABLE_Z_AUTO_RETURN;
        work->playerFlag &= ~PLAYER_FLAG_SLOWMO;
    }
}

void Player_Action_EnterFarPlane(Player *player)
{
    if (!StageTaskStateMatches(&player->objWork, Player__State_PlaneSwitchSpring) && !StageTaskStateMatches(&player->objWork, Player__State_JumpBoxPlaneSwitchLaunch))
    {
        player->gimmickFlag &= ~PLAYER_GIMMICK_DISABLE_Z_AUTO_RETURN;
        player->objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;

        if (player->objWork.position.z != FLOAT_TO_FX32(0.0))
            player->blazeHoverTimer = 0;
    }
}

void Player__Action_EnterSlingshot(Player *player, GameObjectTask *other)
{
    Player__Action_FollowParent(player, other, FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(0.0));
    SetTaskState(&player->objWork, Player__State_Slingshot);

    player->playerFlag |= PLAYER_FLAG_FINISHED_TRICK_COMBO;
    player->objWork.userFlag |= PLAYER_CHILDFLAG_CAN_JUMP | PLAYER_CHILDFLAG_FOLLOW_PREV_POS | PLAYER_CHILDFLAG_FORCE_LAUNCH_ACTION;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    player->gimmickFlag |= PLAYER_GIMMICK_HIDE_SUPERBOOST | PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_XY;
    player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN;

    player->gimmickCamOffsetX = 0;
    player->gimmickCamOffsetY = 160;
    Player__ChangeAction(player, PLAYER_ACTION_CRANE);

    player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
    player->objWork.displayFlag |= other->objWork.displayFlag & DISPLAY_FLAG_FLIP_X;

    player->objWork.dir.x = player->objWork.dir.y = player->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
}

void Player__State_Slingshot(Player *work)
{
    GameObjectTask *slingshot = work->gimmickObj;

    fx32 velX;
    fx32 velY;
    u32 angle;

    velX = FLOAT_TO_FX32(0.0);
    velY = FLOAT_TO_FX32(0.0);

    if (slingshot != NULL && (slingshot->objWork.userFlag & SLINGSHOT_FLAG_ROCK_LAUNCHED) == 0 && (work->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
    {
        velX = slingshot->objWork.velocity.x;
        velY = slingshot->objWork.velocity.y;

        angle = slingshot->objWork.dir.z;
        if (angle > FLOAT_DEG_TO_IDX(180.0))
            angle = FLOAT_DEG_TO_IDX(0.0);

        fx32 force = MultiplyFX(velX, CosFX(angle));
        velY -= (force >> 1);
        velX -= force;
    }

    Player__State_FollowParent(work);

    if (velX != FLOAT_TO_FX32(0.0) || velY != FLOAT_TO_FX32(0.0))
    {
        work->objWork.velocity.x  = velX;
        work->objWork.velocity.y  = velY;
        work->overSpeedLimitTimer = 64;
        work->playerFlag |= PLAYER_FLAG_USER_FLAG;
    }

    if (!StageTaskStateMatches(&work->objWork, Player__State_Slingshot) && slingshot != NULL)
        Player__Action_AllowTrickCombos(work, slingshot);
}

void Player__Action_RideDolphin(Player *player, GameObjectTask *dolphin)
{
    Player__InitGimmick(player, FALSE);
    Player__InitState(player);

    player->gimmickObj = dolphin;
    SetTaskState(&player->objWork, Player__State_DolphinRide);
    ObjRect__SetOnDefend(&player->colliders[0], Player__OnDefend_DolphinRide);

    player->objWork.moveFlag |= STAGE_TASK_FLAG_DISABLE_OBJ_2D_RELEASE | STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    player->objWork.moveFlag &= ~(STAGE_TASK_FLAG_DISABLE_STATE | STAGE_TASK_FLAG_ALLOCATED_SPRITE_PALETTE);

    player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
    player->objWork.displayFlag |= dolphin->objWork.displayFlag & DISPLAY_FLAG_FLIP_X;
    Player__Action_StopBoost(player);
    Player__Action_StopSuperBoost(player);
    player->gimmickFlag |= PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_X;
    player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN | PLAYER_FLAG_DISABLE_CAMERA_OFFSET;

    if ((player->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
        player->gimmickCamOffsetX = 112;
    else
        player->gimmickCamOffsetX = -112;

    player->gimmickCamOffsetY = 0;
    Player__ChangeAction(player, PLAYER_ACTION_DOLPHIN_RIDE);
    player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    player->objWork.displayFlag &= ~DISPLAY_FLAG_ROTATE_CAMERA_DIR;

    player->objWork.position = dolphin->objWork.position;

    player->objWork.dir.x = player->objWork.dir.y = player->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);

    player->objWork.groundVel  = FLOAT_TO_FX32(0.0);
    player->objWork.velocity.x = player->objWork.velocity.y = FLOAT_TO_FX32(0.0);
}

void Player__State_DolphinRide(Player *work)
{
    GameObjectTask *dolphin = work->gimmickObj;

    u16 btnDown = PAD_INPUT_NONE_MASK;
    u16 btnForward;
    u16 btnBackward;
    fx32 step;
    fx32 stepForward;

    if (dolphin != NULL && (dolphin->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_ANY) != 0)
    {
        Player__LeaveDolphinRide(work);

        fx32 velX;
        if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) == 0)
            velX = -FLOAT_TO_FX32(2.0);
        else
            velX = FLOAT_TO_FX32(2.0);

        Player__Action_Knockback_NoHurt(work, velX, -FLOAT_TO_FX32(3.0));
    }
    else
    {
        if ((work->objWork.userFlag & 1) != 0)
        {
            work->objWork.userTimer += FLOAT_TO_FX32(0.03125);
            if (work->objWork.userTimer < FLOAT_TO_FX32(0.5))
            {
                work->objWork.velocity.z = mtLerpEx2(2 * work->objWork.userTimer, work->gimmick.dolphinRide.startZ,
                                                     work->gimmick.dolphinRide.startZ + ((work->gimmick.dolphinRide.targetZ - work->gimmick.dolphinRide.startZ) >> 1), 1)
                                           - work->objWork.position.z;
            }
            else if (work->objWork.userTimer < FLOAT_TO_FX32(1.0))
            {
                work->objWork.velocity.z =
                    mtLerp(2 * (work->objWork.userTimer - FLOAT_TO_FX32(0.5)),
                           work->gimmick.dolphinRide.startZ + ((work->gimmick.dolphinRide.targetZ - work->gimmick.dolphinRide.startZ) >> 1), work->gimmick.dolphinRide.targetZ)
                    - work->objWork.position.z;
            }
            else
            {
                work->objWork.velocity.z =
                    mtLerp(FLOAT_TO_FX32(1.0), (work->gimmick.dolphinRide.targetZ - work->gimmick.dolphinRide.startZ) >> 1, work->gimmick.dolphinRide.targetZ)
                    - work->objWork.position.z;
                work->objWork.userFlag &= ~1;
            }

            work->objWork.dir.y = FX_Atan2Idx(work->objWork.position.z - work->objWork.prevPosition.z, work->objWork.position.x - work->objWork.prevPosition.x);
            if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
                work->objWork.dir.y += FLOAT_DEG_TO_IDX(180.0);
        }
        else
        {
            work->objWork.dir.y      = FLOAT_DEG_TO_IDX(0.0);
            work->objWork.velocity.z = FLOAT_TO_FX32(0.0);

            if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
            {
                stepForward = -FLOAT_TO_FX32(0.125);
                btnForward  = PAD_KEY_LEFT;
                btnBackward = PAD_KEY_RIGHT;
                step        = FLOAT_TO_FX32(0.125);
            }
            else
            {
                btnBackward = PAD_KEY_LEFT;
                step        = -FLOAT_TO_FX32(0.125);
                stepForward = FLOAT_TO_FX32(0.125);
                btnForward  = PAD_KEY_RIGHT;
            }

            btnDown = work->inputKeyDown;

            // default behaviour - accelerate towards default speed
            if (MATH_ABS(work->objWork.groundVel) < FLOAT_TO_FX32(4.0))
                work->objWork.groundVel = ObjSpdUpSet(work->objWork.groundVel, stepForward, FLOAT_TO_FX32(4.0));

            if ((btnDown & btnForward) != 0)
            {
                // holding forward behaviour - accelerate towards top speed
                if (MATH_ABS(work->objWork.groundVel) < FLOAT_TO_FX32(6.0))
                    work->objWork.groundVel = ObjSpdUpSet(work->objWork.groundVel, stepForward, FLOAT_TO_FX32(6.0));
            }
            else if ((btnDown & btnBackward) != 0)
            {
                // holding backwward behaviour - deccelerate towards slow speed
                if (stepForward > 0)
                {
                    if (work->objWork.groundVel > FLOAT_TO_FX32(2.0))
                    {
                        work->objWork.groundVel = ObjSpdDownSet(work->objWork.groundVel, FLOAT_TO_FX32(0.25));
                        if (work->objWork.groundVel < FLOAT_TO_FX32(2.0))
                            work->objWork.groundVel = FLOAT_TO_FX32(2.0);
                    }
                }
                else
                {
                    if (work->objWork.groundVel < -FLOAT_TO_FX32(2.0))
                    {
                        work->objWork.groundVel = ObjSpdDownSet(work->objWork.groundVel, FLOAT_TO_FX32(0.25));
                        if (work->objWork.groundVel > -FLOAT_TO_FX32(2.0))
                            work->objWork.groundVel = -FLOAT_TO_FX32(2.0);
                    }
                }
            }
            else
            {
                if (stepForward > 0)
                {
                    if (work->objWork.groundVel > FLOAT_TO_FX32(4.0))
                    {
                        work->objWork.groundVel = ObjSpdDownSet(work->objWork.groundVel, FLOAT_TO_FX32(0.25));
                        if (work->objWork.groundVel < FLOAT_TO_FX32(4.0))
                            work->objWork.groundVel = FLOAT_TO_FX32(4.0);
                    }
                }
                else
                {
                    if (work->objWork.groundVel < -FLOAT_TO_FX32(4.0))
                    {
                        work->objWork.groundVel = ObjSpdDownSet(work->objWork.groundVel, FLOAT_TO_FX32(0.25));
                        if (work->objWork.groundVel > -FLOAT_TO_FX32(4.0))
                            work->objWork.groundVel = -FLOAT_TO_FX32(4.0);
                    }
                }
            }

            if (work->objWork.position.z != FLOAT_TO_FX32(0.0) && work->starComboCount == 0)
            {
                work->objWork.userFlag |= 1;
                work->objWork.userTimer           = 0;
                work->gimmick.dolphinRide.startZ  = work->objWork.position.z;
                work->gimmick.dolphinRide.targetZ = FLOAT_TO_FX32(0.0);
            }
        }

        if (FX32_TO_WHOLE(work->objWork.position.y) <= mapCamera.camera[work->cameraID].waterLevel)
        {
            work->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
        }
        else
        {
            if ((btnDown & PAD_KEY_UP) != 0)
                work->objWork.dir.z = ObjSpdUpSet((s16)work->objWork.dir.z, step, FLOAT_TO_FX32(1.5));
        }

        if ((btnDown & PAD_KEY_DOWN) != 0)
        {
            work->objWork.dir.z = ObjSpdUpSet((s16)work->objWork.dir.z, stepForward, FLOAT_TO_FX32(1.5));
        }
        else if ((btnDown & PAD_KEY_UP) == 0)
        {
            work->objWork.dir.z = ObjRoopMove16(work->objWork.dir.z, 0, 0x200);
        }

        if ((work->playerFlag & PLAYER_FLAG_IN_WATER) == 0 && (playerGameStatus.stageTimer & 7) == 0)
        {
            fx32 velX;
            if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
                velX = -FLOAT_TO_FX32(6.0);
            else
                velX = FLOAT_TO_FX32(6.0);

            EffectWaterGush__Create(&work->objWork, velX, -FLOAT_TO_FX32(2.0), 1);
        }
    }
}

void Player__Action_FinalDolphinHoop(Player *player, GameObjectTask *hoop)
{
    if (StageTaskStateMatches(&player->objWork, Player__State_DolphinRide))
        SetTaskState(&player->objWork, Player__State_ExitDolphinRide);
}

void Player__State_ExitDolphinRide(Player *work)
{
    GameObjectTask *dolphin = work->gimmickObj;

    if (dolphin != NULL && (dolphin->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_LWALL) != 0)
    {
        Player__LeaveDolphinRide(work);

        fx32 velX;
        if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) == 0)
            velX = -FLOAT_TO_FX32(2.0);
        else
            velX = FLOAT_TO_FX32(2.0);
        Player__Action_Knockback_NoHurt(work, velX, -FLOAT_TO_FX32(3.0));
    }
    else if ((work->playerFlag & PLAYER_FLAG_IN_WATER) == 0)
    {
        Player__LeaveDolphinRide(work);
        Player__Action_GimmickLaunch(work, FLOAT_TO_FX32(0.0), -FLOAT_TO_FX32(8.0));

        if (dolphin != NULL)
            Player__Action_AllowTrickCombos(work, dolphin);
    }
    else
    {
        fx32 accel;
        s16 angleAccel;

        if ((work->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
        {
            accel      = -FLOAT_TO_FX32(0.25);
            angleAccel = FLOAT_DEG_TO_IDX(4.21875);

            if (work->objWork.dir.z > FLOAT_DEG_TO_IDX(180.0))
                angleAccel += FLOAT_DEG_TO_IDX(4.21875);
        }
        else
        {
            accel      = FLOAT_TO_FX32(0.25);
            angleAccel = -FLOAT_DEG_TO_IDX(4.21875);

            if (work->objWork.dir.z < FLOAT_DEG_TO_IDX(180.0))
                angleAccel -= FLOAT_DEG_TO_IDX(4.21875);
        }

        work->objWork.groundVel = ObjSpdUpSet(work->objWork.groundVel, accel, FLOAT_TO_FX32(10.0));
        work->objWork.dir.z     = ObjSpdUpSet((s16)work->objWork.dir.z, angleAccel, FLOAT_DEG_TO_IDX(90.0));
    }
}

void Player__LeaveDolphinRide(Player *player)
{
    player->gimmickObj = NULL;

    player->objWork.displayFlag |= DISPLAY_FLAG_ROTATE_CAMERA_DIR;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    player->gimmickFlag &= ~(PLAYER_GIMMICK_SNAP_CAM_FOCUS_TO_GIMMICK_X | PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_X);
    player->playerFlag &= ~(PLAYER_FLAG_DISABLE_CAMERA_OFFSET | PLAYER_FLAG_DISABLE_TENSION_DRAIN);
    player->gimmickCamOffsetX = 0;
    player->gimmickCamOffsetY = 0;

    ObjRect__SetOnDefend(&player->colliders[0], Player__OnDefend_Regular);
}

void Player__OnDefend_DolphinRide(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
    Player *player = (Player *)rect2->parent;

    Player__LeaveDolphinRide(player);
    Player__OnDefend_Regular(rect1, rect2);
}

void Player__Action_DolphinHoop(Player *player, GameObjectTask *hoop)
{
    MapObject *mapObject = hoop->mapObject;
    if (StageTaskStateMatches(&player->objWork, Player__State_DolphinRide) && (player->objWork.userFlag & PLAYER_FLAG_USER_FLAG) == 0)
    {
        Player__GiveScore(player, PLAYER_SCOREBONUS_TRICK);

        s32 tension;
        if (mapObject->id == MAPOBJECT_221)
        {
            tension = PLAYER_TENSION_TRICKFINISH >> player->tensionPenalty;
            StarCombo__FinishTrickCombo(player, player->tensionPenalty);
            Player__Action_FinalDolphinHoop(player, hoop);
        }
        else
        {
            tension = PLAYER_TENSION_TRICK >> player->tensionPenalty;
            StarCombo__PerformTrick(player);

            if (mapObject->id >= MAPOBJECT_216 && mapObject->id <= MAPOBJECT_219)
            {
                player->objWork.userFlag |= PLAYER_FLAG_USER_FLAG;
                player->objWork.userTimer = 0;

                switch (mapObject->id)
                {
                    case MAPOBJECT_216:
                        player->gimmick.dolphinRide.startZ  = FLOAT_TO_FX32(0.0);
                        player->gimmick.dolphinRide.targetZ = FLOAT_TO_FX32(90.0);
                        break;

                    case MAPOBJECT_218:
                        player->gimmick.dolphinRide.startZ  = FLOAT_TO_FX32(0.0);
                        player->gimmick.dolphinRide.targetZ = -FLOAT_TO_FX32(90.0);
                        break;

                    case MAPOBJECT_217:
                        player->gimmick.dolphinRide.startZ  = FLOAT_TO_FX32(90.0);
                        player->gimmick.dolphinRide.targetZ = FLOAT_TO_FX32(0.0);
                        break;

                    case MAPOBJECT_219:
                        player->gimmick.dolphinRide.startZ  = -FLOAT_TO_FX32(90.0);
                        player->gimmick.dolphinRide.targetZ = FLOAT_TO_FX32(0.0);
                        break;
                }
            }
            else
            {
                if ((player->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
                    player->objWork.groundVel = ObjSpdUpSet(player->objWork.groundVel, -FLOAT_TO_FX32(5.0), FLOAT_TO_FX32(8.0));
                else
                    player->objWork.groundVel = ObjSpdUpSet(player->objWork.groundVel, FLOAT_TO_FX32(5.0), FLOAT_TO_FX32(8.0));
            }
        }

        Player__GiveTension(player, tension);
    }
}

void Player__Action_HoverCrystal(Player *player, GameObjectTask *other, fx32 left, fx32 y, fx32 right)
{
    if (StageTaskStateMatches(&player->objWork, Player__State_HoverCrystal))
    {
        player->gimmick.hoverCrystal.boundsL = left - FLOAT_TO_FX32(1.0);

        if (y < player->gimmick.hoverCrystal.targetY || player->gimmick.hoverCrystal.targetY == FLOAT_TO_FX32(0.0))
            player->gimmick.hoverCrystal.targetY = y;

        player->gimmick.hoverCrystal.boundsR = right + FLOAT_TO_FX32(1.0);
        player->gimmickObj                   = other;
    }
    else
    {
        if ((player->objWork.position.y >= y || (other->objWork.displayFlag & DISPLAY_FLAG_FLIP_Y) != 0)
            && (player->objWork.position.y <= y || (other->objWork.displayFlag & DISPLAY_FLAG_FLIP_Y) == 0))
        {
            Player__InitGimmick(player, FALSE);
            Player__ChangeAction(player, PLAYER_ACTION_HOVER_CRYSTAL);
            player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

            if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
                player->objWork.velocity.x = player->objWork.groundVel;

            s32 weight = other->mapObject->flags & HOVERCRYSTAL_OBJFLAG_WEIGHT_MASK;
            if (weight != 0)
            {
                player->objWork.velocity.x >>= weight;
                player->objWork.velocity.y >>= weight;
                player->objWork.groundVel >>= weight;
            }
            player->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);

            player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_IS_FALLING;
            player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
            player->objWork.userFlag = 0;

            player->gimmickFlag |= PLAYER_GIMMICK_HIDE_SUPERBOOST;
            player->gimmickObj                   = other;
            player->gimmick.hoverCrystal.boundsL = left - FLOAT_TO_FX32(1.0);
            player->gimmick.hoverCrystal.targetY = y;
            player->gimmick.hoverCrystal.boundsR = right + FLOAT_TO_FX32(1.0);

            SetTaskState(&player->objWork, Player__State_HoverCrystal);

            PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_AIR_SWITCH);
        }
    }
}

void Player__State_HoverCrystal(Player *work)
{
    Player__HandleAirMovement(work);

    if (work->gimmickObj != NULL)
    {
        if ((work->objWork.position.y > work->gimmick.hoverCrystal.targetY && (work->objWork.displayFlag & DISPLAY_FLAG_FLIP_Y) == 0)
            || (work->objWork.position.y < work->gimmick.hoverCrystal.targetY && (work->objWork.displayFlag & DISPLAY_FLAG_FLIP_Y) != 0))
        {
            work->objWork.velocity.y = ObjSpdUpSet(work->objWork.velocity.y, -FLOAT_TO_FX32(0.1953125), FLOAT_TO_FX32(4.5));
            work->objWork.userFlag |= 1;
        }
        else
        {
            if (work->objWork.velocity.y < 0)
            {
                if (MATH_ABS(work->objWork.move.y) > FLOAT_TO_FX32(2.0))
                    work->objWork.velocity.y = ObjSpdDownSet(work->objWork.velocity.y, FLOAT_TO_FX32(0.40625));
            }

            work->objWork.velocity.y = ObjSpdUpSet(work->objWork.velocity.y, FLOAT_TO_FX32(0.1953125), FLOAT_TO_FX32(4.5));

            if ((work->objWork.userFlag & 1) != 0)
            {
                work->objWork.userFlag &= ~1;
                PlayPlayerSfx(work, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_AIR_SWITCH);
            }
        }

        if (work->objWork.position.x <= work->gimmick.hoverCrystal.boundsL || work->objWork.position.x >= work->gimmick.hoverCrystal.boundsR)
            work->gimmickObj = NULL;
    }

    if (work->gimmickObj != NULL)
    {
        work->gimmick.hoverCrystal.targetY = FLOAT_TO_FX32(0.0);
    }
    else
    {
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_IS_FALLING;
        work->gimmickFlag &= ~PLAYER_GIMMICK_HIDE_SUPERBOOST;
        Player__Action_LandOnGround(work, 0);
        work->actionGroundIdle(work);
    }
}

void Player__Action_BalloonRide(Player *player, GameObjectTask *balloon, fx32 floatSpeed)
{
    Player__InitPhysics(player);
    Player__InitGimmick(player, FALSE);

    FadeOutPlayerSfx(player, PLAYER_SEQPLAYER_GRINDTRICKSUCCES, 32);
    ReleasePlayerSfx(player, PLAYER_SEQPLAYER_GRINDTRICKSUCCES);
    Player__ChangeAction(player, PLAYER_ACTION_BALLOON_RIDE);

    player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    player->objWork.velocity.x >>= 1;
    player->objWork.velocity.y >>= 2;
    player->objWork.groundVel >>= 1;
    player->objWork.dir.z      = FLOAT_DEG_TO_IDX(0.0);
    player->objWork.position.x = balloon->objWork.position.x;
    player->objWork.position.y = balloon->objWork.position.y + FLOAT_TO_FX32(16.0);
    player->objWork.position.z = balloon->objWork.position.z;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_IS_FALLING;
    player->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;

    player->gimmickObj = balloon;
    player->gimmickFlag |= PLAYER_GIMMICK_USE_CAMERA_CENTER_OFFSET;
    player->gimmickCamGimmickCenterOffsetY = 64;
    player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN;
    player->gimmick.balloonRide.floatSpeed = floatSpeed;

    SetTaskState(&player->objWork, Player__State_BalloonRide);
    Player__Action_StopBoost(player);
    Player__Action_StopSuperBoost(player);
    PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_GIMMICK);
}

void Player__State_BalloonRide(Player *work)
{
    GameObjectTask *balloon = work->gimmickObj;

    if (balloon == NULL || IsStageTaskDestroyedAny(&balloon->objWork) || (work->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
    {
        work->gimmickObj = NULL;
        work->gimmickFlag &= ~PLAYER_GIMMICK_USE_CAMERA_CENTER_OFFSET;
        work->gimmickCamGimmickCenterOffsetY = 0;
        work->playerFlag &= ~PLAYER_FLAG_DISABLE_TENSION_DRAIN;
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_IS_FALLING;

        if ((work->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
        {
            work->objWork.velocity.x = FLOAT_TO_FX32(0.0);
            work->objWork.velocity.y = FLOAT_TO_FX32(0.0);
            work->objWork.groundVel  = FLOAT_TO_FX32(0.0);
            work->actionJump(work);
        }
        else
        {
            Player__Action_LandOnGround(work, FLOAT_DEG_TO_IDX(0.0));
            work->actionGroundIdle(work);
        }
    }
    else
    {
        work->objWork.velocity.y = ObjSpdUpSet(work->objWork.velocity.y, -FLOAT_TO_FX32(0.0625), work->gimmick.balloonRide.floatSpeed);

        if ((work->inputKeyDown & (PAD_KEY_LEFT | PAD_KEY_RIGHT)) != 0)
        {
            if ((work->inputKeyDown & PAD_KEY_RIGHT) != 0)
            {
                work->objWork.velocity.x = ObjSpdUpSet(work->objWork.velocity.x, FLOAT_TO_FX32(0.0625), FLOAT_TO_FX32(5.0));
                work->objWork.dir.z      = ObjSpdUpSet((s16)work->objWork.dir.z, FLOAT_DEG_TO_IDX(0.3515625), FLOAT_DEG_TO_IDX(22.5));
            }
            else
            {
                work->objWork.velocity.x = ObjSpdUpSet(work->objWork.velocity.x, -FLOAT_TO_FX32(0.0625), FLOAT_TO_FX32(5.0));
                work->objWork.dir.z      = ObjSpdUpSet((s16)work->objWork.dir.z, -FLOAT_DEG_TO_IDX(0.3515625), FLOAT_DEG_TO_IDX(22.5));
            }
        }
        else
        {
            work->objWork.velocity.x = ObjSpdDownSet(work->objWork.velocity.x, FLOAT_TO_FX32(0.0625));
            work->objWork.dir.z      = ObjRoopMove16(work->objWork.dir.z, FLOAT_DEG_TO_IDX(0.0), FLOAT_DEG_TO_IDX(0.17578125));
        }
    }
}

void Player__Action_WaterGun(Player *player, GameObjectTask *other)
{
    Player__InitGimmick(player, FALSE);
    player->gimmickObj = other;
    Player__ChangeAction(player, PLAYER_ACTION_WATERGUN_02);

    player->objWork.groundVel  = FLOAT_TO_FX32(0.0);
    player->objWork.velocity.x = player->objWork.velocity.y = FLOAT_TO_FX32(0.0);
    player->objWork.dir.z                                   = FLOAT_DEG_TO_IDX(0.0);
    player->objWork.position.x                              = other->objWork.position.x;
    player->objWork.position.z                              = other->objWork.position.z;

    if ((other->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
        player->objWork.position.x += FLOAT_TO_FX32(30.0);
    else
        player->objWork.position.x -= FLOAT_TO_FX32(30.0);

    player->objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;
    player->objWork.displayFlag |= other->objWork.displayFlag & DISPLAY_FLAG_FLIP_X;
    player->gimmickFlag |= PLAYER_GIMMICK_HIDE_SUPERBOOST | PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_XY;
    player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN;
    player->gimmickCamOffsetY = 32;

    if ((player->objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
        player->gimmickCamOffsetX = 60;
    else
        player->gimmickCamOffsetX = -60;

    player->colliders[0].defPower = PLAYER_DEFPOWER_INVINCIBLE;
    player->blinkTimer            = 0;
    player->objWork.displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    SetTaskState(&player->objWork, Player__State_WaterGun);
    PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_GIMMICK);
}

void Player__State_WaterGun(Player *work)
{
    WaterGun *waterGun = (WaterGun *)work->gimmickObj;

    if (waterGun == NULL || (waterGun->gameWork.objWork.flag & (STAGE_TASK_FLAG_DESTROY_NEXT_FRAME | STAGE_TASK_FLAG_DESTROYED)) != 0
        || (waterGun->gameWork.objWork.userFlag & WATERGUN_USERFLAG_USED_GUN) != 0)
    {
        work->gimmickObj = NULL;
        work->gimmickFlag &= ~(PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_XY | PLAYER_GIMMICK_SNAP_CAM_FOCUS_TO_GIMMICK_XY | PLAYER_GIMMICK_HIDE_SUPERBOOST);
        work->playerFlag &= ~PLAYER_FLAG_DISABLE_TENSION_DRAIN;
        work->gimmickCamOffsetX     = 0;
        work->gimmickCamOffsetY     = 0;
        work->colliders[0].defPower = PLAYER_DEFPOWER_NORMAL;
        Player__Action_LandOnGround(work, FLOAT_DEG_TO_IDX(0.0));
        work->actionGroundIdle(work);
    }
    else
    {
        if ((waterGun->gameWork.objWork.userFlag & WATERGUN_USERFLAG_AIMING_UPWARDS) != 0)
        {
            if (work->actionState != PLAYER_ACTION_WATERGUN_01)
            {
                Player__ChangeAction(work, PLAYER_ACTION_WATERGUN_01);
                work->objWork.shakeTimer = FLOAT_TO_FX32(8.0);
            }
        }
        else
        {
            if (work->actionState != PLAYER_ACTION_WATERGUN_02)
            {
                Player__ChangeAction(work, PLAYER_ACTION_WATERGUN_02);
                work->objWork.shakeTimer = FLOAT_TO_FX32(8.0);
            }
        }
    }
}

void Player__Action_Bungee(Player *player, GameObjectTask *bungee, fx32 startX, fx32 startY)
{
    fx32 groundVel = player->objWork.groundVel;

    Player__InitGimmick(player, FALSE);
    player->gimmickObj = bungee;
    Player__ChangeAction(player, PLAYER_ACTION_BUNGEE);

    player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    SetTaskState(&player->objWork, Player__State_Bungee);
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_DISABLE_SPEED_LOSS_ON_IMPACT | STAGE_TASK_MOVE_FLAG_IS_FALLING;
    player->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES);
    player->playerFlag |= PLAYER_GIMMICK_CONTOLLED_BY_GIMMICK;

    if (player->objWork.dir.z == FLOAT_DEG_TO_IDX(90.0) || player->objWork.dir.z == FLOAT_DEG_TO_IDX(270.0))
    {
        if (player->objWork.groundVel > FLOAT_TO_FX32(9.0))
            player->objWork.groundVel = FLOAT_TO_FX32(9.0);

        if (player->objWork.groundVel < -FLOAT_TO_FX32(9.0))
            player->objWork.groundVel = -FLOAT_TO_FX32(9.0);
    }

    player->objWork.velocity.x = MultiplyFX(player->objWork.groundVel, CosFX(player->objWork.dir.z));
    player->objWork.velocity.y = MultiplyFX(player->objWork.groundVel, SinFX(player->objWork.dir.z));
    player->objWork.userWork   = FX32_TO_WHOLE(16 * player->objWork.groundVel) * FX32_TO_WHOLE(16 * player->objWork.groundVel) * 2;

    if (player->objWork.userWork > FLOAT_TO_FX32(8.0))
        player->objWork.userWork = FLOAT_TO_FX32(8.0);

    if (player->objWork.dir.z == FLOAT_DEG_TO_IDX(90.0) || player->objWork.dir.z == FLOAT_DEG_TO_IDX(270.0))
    {
        player->gimmick.bungee.accelX = FLOAT_TO_FX32(0.0);
        player->gimmick.bungee.accelY = -player->objWork.velocity.y >> 4;
        player->objWork.velocity.x    = FLOAT_TO_FX32(0.0);
        player->objWork.groundVel     = FLOAT_TO_FX32(0.0);
    }
    else
    {
        player->gimmick.bungee.accelX = -player->objWork.velocity.x >> 4;
        player->gimmick.bungee.accelY = -player->objWork.velocity.y >> 4;
    }

    if (groundVel < 0)
        player->objWork.dir.z -= FLOAT_DEG_TO_IDX(90.0);
    else
        player->objWork.dir.z += FLOAT_DEG_TO_IDX(90.0);

    player->gimmick.bungee.startX = startX;
    player->gimmick.bungee.startY = startY;
    player->objWork.userTimer     = 0;
    player->objWork.userFlag      = 0;

    PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_BUNGY_ROPE);
}

void Player__State_Bungee(Player *work)
{
    switch (work->objWork.userFlag)
    {
        case 0:
            if (work->gimmickObj != NULL)
            {
                fx32 y = FX32_TO_WHOLE(work->gimmick.bungee.startY - work->objWork.position.y);
                fx32 x = FX32_TO_WHOLE(work->gimmick.bungee.startX - work->objWork.position.x);
                if (x * x + y * y > work->objWork.userWork)
                {
                    work->objWork.userTimer  = 8;
                    work->objWork.velocity.x = FLOAT_TO_FX32(0.0);
                    work->objWork.velocity.y = FLOAT_TO_FX32(0.0);
                    work->objWork.userFlag++;
                }
            }

            if (work->objWork.move.x == 0 && work->objWork.move.y == 0 && work->actionGroundIdle)
            {
                work->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
                work->gimmickObj    = NULL;
                work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES;
                work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_DISABLE_SPEED_LOSS_ON_IMPACT);
                work->playerFlag &= ~PLAYER_FLAG_DISABLE_TENSION_DRAIN;

                work->actionGroundIdle(work);
                return;
            }
            break;

        case 1:
            work->objWork.offset.x = FX32_FROM_WHOLE(((2 * work->objWork.userTimer + 8) & 7) - 4);
            work->objWork.offset.y = FX32_FROM_WHOLE(((2 * work->objWork.userTimer + 8) & 7) - 4);

            work->objWork.userTimer--;
            if (work->objWork.userTimer == 0)
            {
                work->objWork.userWork = 28;
                work->objWork.userFlag++;
                return;
            }
            break;

        case 2:
            work->objWork.userWork--;

            work->objWork.velocity.x += work->gimmick.bungee.accelX;
            work->objWork.velocity.y += work->gimmick.bungee.accelY;

            if (work->objWork.userWork == 0)
            {
                GameObjectTask *bungee = work->gimmickObj;

                work->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
                work->gimmickObj    = NULL;
                work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES;
                work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_DISABLE_SPEED_LOSS_ON_IMPACT);
                work->playerFlag &= ~PLAYER_FLAG_DISABLE_TENSION_DRAIN;

                Player__Action_Spring(work, work->objWork.velocity.x, work->objWork.velocity.y);
                Player__Action_AllowTrickCombos(work, bungee);
            }
            return;
    }

    if ((work->inputKeyPress & PLAYER_INPUT_JUMP) != 0 && work->actionJump != NULL)
    {
        work->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);
        work->gimmickObj    = NULL;
        work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY | STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES;
        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_SLOPE_ANGLES | STAGE_TASK_MOVE_FLAG_DISABLE_SPEED_LOSS_ON_IMPACT);
        work->playerFlag &= ~PLAYER_FLAG_DISABLE_TENSION_DRAIN;
        work->actionJump(work);
    }
}

void Player__Action_SpringRope(Player *player, GameObjectTask *springRope, s32 timer)
{
    Player__InitState(player);
    player->gimmickObj = springRope;

    Player__ChangeAction(player, PLAYER_ACTION_ANCHOR_ROPE);
    player->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    SetTaskState(&player->objWork, Player__State_SpringRope);

    player->objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    player->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_IS_FALLING;
    player->objWork.displayFlag &= ~(DISPLAY_FLAG_FLIP_X | DISPLAY_FLAG_ROTATE_CAMERA_DIR);

    player->playerFlag |= PLAYER_FLAG_DISABLE_TENSION_DRAIN | PLAYER_FLAG_DISABLE_CAMERA_OFFSET;
    player->gimmickFlag |= PLAYER_GIMMICK_HIDE_SUPERBOOST | PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_XY;

    player->gimmickCamOffsetX = player->gimmickCamOffsetY = 0;
    player->objWork.velocity.x = player->objWork.velocity.y = player->objWork.velocity.z = FLOAT_TO_FX32(0.0);

    player->objWork.groundVel        = FLOAT_TO_FX32(0.375);
    player->objWork.dir.z            = FLOAT_DEG_TO_IDX(0.0);
    player->objWork.userWork         = FLOAT_DEG_TO_IDX(337.5);
    player->gimmick.springRope.angle = 0;
    player->objWork.userTimer        = timer;

    PlayPlayerSfx(player, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_SPRING);
}

void Player__State_SpringRope(Player *work)
{
    if (work->gimmickObj == NULL || (work->inputKeyPress & PLAYER_INPUT_JUMP) != 0)
    {
        work->gimmickObj = NULL;

        work->objWork.flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
        work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);
        work->playerFlag &= ~(PLAYER_FLAG_DISABLE_CAMERA_OFFSET | PLAYER_FLAG_DISABLE_TENSION_DRAIN);
        work->gimmickFlag &= ~(PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_XY | PLAYER_GIMMICK_HIDE_SUPERBOOST);
        work->objWork.displayFlag |= DISPLAY_FLAG_ROTATE_CAMERA_DIR;
        work->objWork.dir.x = work->objWork.dir.y = work->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);

        work->actionJump(work);
    }
    else
    {
        u16 lastDir = work->objWork.dir.y;

        work->objWork.groundVel = ObjSpdUpSet(work->objWork.groundVel, FLOAT_TO_FX32(0.0234375), FLOAT_TO_FX32(2.5));
        work->gimmick.springRope.angle -= 6 * work->objWork.groundVel;
        work->objWork.dir.y = work->gimmick.springRope.angle >> 4;

        if (work->objWork.dir.y > lastDir)
            PlayPlayerSfx(work, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_MAKIKOMI);

        if (work->objWork.dir.y < FLOAT_DEG_TO_IDX(180.0) && lastDir >= FLOAT_DEG_TO_IDX(180.0))
            PlayPlayerSfx(work, PLAYER_SEQPLAYER_COMMON, SND_ZONE_SEQARC_GAME_SE_SEQ_SE_MAKIKOMI);

        work->objWork.userTimer -= work->objWork.groundVel;

        if (work->objWork.userWork && work->objWork.userWork < (FLOAT_DEG_TO_IDX(360.0) - 1))
        {
            work->objWork.userWork += FLOAT_DEG_TO_IDX(0.3515625);
            if (work->objWork.userWork > (FLOAT_DEG_TO_IDX(360.0) - 1))
                work->objWork.userWork = FLOAT_DEG_TO_IDX(0.0);
        }
        else
        {
            work->objWork.userWork = FLOAT_DEG_TO_IDX(0.0);
        }

        work->objWork.prevPosition = work->objWork.position;

        FXMatrix33 mtx;
        FXMatrix33 mtxTemp;
        MTX_Identity33(mtx.nnMtx);
        MTX_RotZ33(mtxTemp.nnMtx, SinFX((s32)(u16)work->objWork.userWork), CosFX((s32)(u16)work->objWork.userWork));
        MTX_Concat33(mtx.nnMtx, mtxTemp.nnMtx, mtx.nnMtx);
        MTX_RotY33(mtxTemp.nnMtx, SinFX((s32)(u16)-work->objWork.dir.y), CosFX((s32)(u16)-work->objWork.dir.y));
        MTX_Concat33(mtx.nnMtx, mtxTemp.nnMtx, mtx.nnMtx);

        VecFx32 position;
        position.x = work->objWork.userTimer;
        position.y = FLOAT_TO_FX32(0.0);
        position.z = FLOAT_TO_FX32(0.0);
        MTX_MultVec33(&position, mtx.nnMtx, &position);

        work->objWork.position.x = work->gimmickObj->objWork.position.x - position.x;
        work->objWork.position.y = work->gimmickObj->objWork.position.y - position.y;
        work->objWork.position.z = work->gimmickObj->objWork.position.z - position.z;

        work->objWork.move.x = work->objWork.position.x - work->objWork.prevPosition.x;
        work->objWork.move.y = work->objWork.position.y - work->objWork.prevPosition.y;
        work->objWork.move.z = work->objWork.position.z - work->objWork.prevPosition.z;

        if (work->objWork.userTimer < FLOAT_TO_FX32(6.0))
        {
            work->gimmickObj = NULL;

            work->objWork.flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
            work->objWork.moveFlag &= ~(STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT);
            work->playerFlag &= ~(PLAYER_FLAG_DISABLE_CAMERA_OFFSET | PLAYER_FLAG_DISABLE_TENSION_DRAIN);
            work->gimmickFlag &= ~(PLAYER_GIMMICK_CAM_FOCUS_GIMMICK_XY | PLAYER_GIMMICK_HIDE_SUPERBOOST);
            work->objWork.displayFlag |= DISPLAY_FLAG_ROTATE_CAMERA_DIR;
            work->objWork.groundVel = FLOAT_TO_FX32(0.0);
            work->objWork.dir.x = work->objWork.dir.y = work->objWork.dir.z = FLOAT_DEG_TO_IDX(0.0);

            work->actionJump(work);
        }
    }
}
