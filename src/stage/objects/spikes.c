#include <stage/objects/spikes.h>
#include <game/object/objectManager.h>
#include <game/stage/gameSystem.h>

// --------------------
// FUNCTION DECLS
// --------------------

void SetSpikesAnimation(Spikes *work, u16 anim);

void Spikes_Action_Idle(Spikes *work);
static void Spikes_State_Idle(Spikes *work);
static void Spikes_Action_Extend(Spikes *work);
static void Spikes_State_Extend(Spikes *work);
static void Spikes_Action_Retract(Spikes *work);
static void Spikes_State_Retract(Spikes *work);

void Spikes2_State_Idle(Spikes *work);

// --------------------
// VARIABLES
// --------------------

extern u32 sVRAMOffsetTable[];

// --------------------
// FUNCTIONS
// --------------------

void Spikes_Action_Idle(Spikes *work)
{
    SetSpikesAnimation(work, work->gameWork.actionState);
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    SetTaskState(&work->gameWork.objWork, Spikes_State_Idle);
    work->gameWork.objWork.userTimer = 0;
}

void Spikes_State_Idle(Spikes *work)
{
    if (work->gameWork.mapObject->id >= MAPOBJECT_93)
    {
        work->gameWork.objWork.userTimer++;
        if (work->gameWork.objWork.userTimer > 120)
        {
            if (work->gameWork.actionState == SPIKES_ANI_VERTICAL_HIDDEN)
            {
                work->gameWork.actionState = SPIKES_ANI_VERTICAL_EXTEND;
                Spikes_Action_Extend(work);
            }
            else
            {
                work->gameWork.actionState = SPIKES_ANI_VERTICAL_RETRACT;
                Spikes_Action_Retract(work);
            }
            return;
        }
    }

    if (work->gameWork.mapObject->id == MAPOBJECT_77 || work->gameWork.mapObject->id == MAPOBJECT_93)
    {
        Player *player = (Player *)work->gameWork.collisionObject.work.riderObj;
        if (player == NULL)
            return;

        Spikes *spikes = (Spikes *)player->objWork.rideObj;

        if (spikes != work || player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
            return;

        if (ObjRect__FlagCheck(work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].hitFlag, player->colliders[GAMEOBJECT_COLLIDER_WEAK].defFlag, work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].hitPower, player->colliders[GAMEOBJECT_COLLIDER_WEAK].defPower))
        {
            Player__OnDefend_Regular(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], &player->colliders[GAMEOBJECT_COLLIDER_WEAK]);
        }
    }
}

void Spikes_Action_Extend(Spikes *work)
{
    SetSpikesAnimation(work, work->gameWork.actionState);
    SetTaskState(&work->gameWork.objWork, Spikes_State_Extend);

    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    work->gameWork.objWork.userTimer = 24;
    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_PAUSED;
}

void Spikes_State_Extend(Spikes *work)
{
    work->gameWork.objWork.userTimer--;
    if (work->gameWork.objWork.userTimer == 0)
        Spikes_Action_Retract(work);
}

void Spikes_Action_Retract(Spikes *work)
{
    SetSpikesAnimation(work, work->gameWork.actionState);
    SetTaskState(&work->gameWork.objWork, Spikes_State_Retract);

    work->gameWork.objWork.userTimer = 0;
    work->gameWork.objWork.userWork  = 0;
    work->gameWork.objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_PAUSED;

    if (work->gameWork.actionState == SPIKES_ANI_VERTICAL_EXTEND)
        work->gameWork.objWork.userWork = -3;
    else
        work->gameWork.objWork.userWork = 3;
}

void Spikes_State_Retract(Spikes *work)
{
    work->gameWork.objWork.userTimer++;

    work->gameWork.collisionObject.work.ofst_y += work->gameWork.objWork.userWork;
    if (work->gameWork.objWork.userTimer >= 8)
    {
        if (work->gameWork.actionState == SPIKES_ANI_VERTICAL_RETRACT)
        {
            work->gameWork.actionState = SPIKES_ANI_VERTICAL_HIDDEN;
        }
        else if (work->gameWork.actionState == SPIKES_ANI_VERTICAL_EXTEND)
        {
            work->gameWork.objWork.flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
            work->gameWork.actionState = SPIKES_ANI_VERTICAL_VISIBLE;
        }

        Spikes_Action_Idle(work);
    }
}

void Spikes2_State_Idle(Spikes *work)
{
    Player *player = (Player *)work->gameWork.collisionObject.work.riderObj;

    if (player == NULL)
        return;

    Spikes *spikes = (Spikes *)player->objWork.rideObj;

    if (spikes != work || player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
        return;

    if (ObjRect__FlagCheck(work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].hitFlag, player->colliders[GAMEOBJECT_COLLIDER_WEAK].defFlag, work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].hitPower, player->colliders[GAMEOBJECT_COLLIDER_WEAK].defPower))
    {
        Player__OnDefend_Regular(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], &player->colliders[GAMEOBJECT_COLLIDER_WEAK]);
    }
}
