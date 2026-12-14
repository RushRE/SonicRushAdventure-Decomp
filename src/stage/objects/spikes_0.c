#include <stage/objects/spikes.h>
#include <game/object/objectManager.h>
#include <game/stage/gameSystem.h>

// --------------------
// TEMP
// --------------------

NOT_DECOMPILED const char *aActAcGmkNeedle;

// --------------------
// MAPOBJECT PARAMS
// --------------------

// used in Spikes
#define mapObjectParam_interval mapObject->left

// used in Spikes2
#define mapObjectParam_size mapObject->left

// --------------------
// VARIABLES
// --------------------

static u32 sVRAMOffsetTable[] = { 0x0000, 0x0A00, 0x0F00, 0x1200, 0x0000 };

// --------------------
// FUNCTION DECLS
// --------------------

void SetSpikesAnimation(Spikes *work, u16 anim);

extern void Spikes_Action_Idle(Spikes *work);
extern void Spikes2_State_Idle(Spikes *work);

// --------------------
// FUNCTIONS
// --------------------

Spikes *CreateSpikes(MapObject *mapObject, fx32 x, fx32 y, fx32 type)
{
    OBS_SPRITE_REF *spriteRef;
    
    Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1800, TASK_GROUP(2), Spikes);
    if (task == HeapNull)
        return NULL;

    Spikes *work = TaskGetWork(task, Spikes);
    TaskInitWork8(work);

    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);
    ObjObjectAction2dBACLoad(&work->gameWork.objWork, &work->gameWork.animator, "/act/ac_gmk_needle.bac", GetObjectFileWork(28), gGameArchiveStage, OBJ_DATA_GFX_NONE);
    ObjActionAllocSpritePalette(&work->gameWork.objWork, SPIKES_ANI_VERTICAL_VISIBLE, 3);

    OBS_ACTION2D_BAC_WORK *aniWork = work->gameWork.objWork.obj_2d;
    switch (mapObject->id)
    {
        case MAPOBJECT_79:
        case MAPOBJECT_80:
            spriteRef = (OBS_SPRITE_REF *)GetObjectFileWork(31);
            ObjObjectActionAllocSprite(&work->gameWork.objWork, 40, spriteRef);
            if ((spriteRef->engineRef[0].referenceCount & OBJDATA_FLAG_REFCOUNT_MASK) == 1)
            {
                SetSpikesAnimation(work, SPIKES_ANI_HORIZONTAL);
                aniWork->ani.work.flags |= ANIMATOR_FLAG_UNCOMPRESSED_PALETTES | ANIMATOR_FLAG_UNCOMPRESSED_PIXELS;
                AnimatorSpriteDS__ProcessAnimationFast(&aniWork->ani);
            }
            break;

        default:
            spriteRef = (OBS_SPRITE_REF *)GetObjectFileWork(29);
            ObjObjectActionAllocSprite(&work->gameWork.objWork, 74, spriteRef);
            if ((spriteRef->engineRef[0].referenceCount & OBJDATA_FLAG_REFCOUNT_MASK) == 1)
            {
                u16 i;
                for (i = 0; i <= SPIKES_ANI_VERTICAL_HIDDEN; i++)
                {
                    SetSpikesAnimation(work, i);
                    aniWork->ani.work.flags |= ANIMATOR_FLAG_UNCOMPRESSED_PALETTES | ANIMATOR_FLAG_UNCOMPRESSED_PIXELS;
                    AnimatorSpriteDS__ProcessAnimationFast(&aniWork->ani);
                }
            }
            break;
    }

    aniWork->ani.work.flags |= ANIMATOR_FLAG_DISABLE_PALETTES | ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;

    StageTask__SetAnimatorOAMOrder(&work->gameWork.objWork, SPRITE_ORDER_23);
    StageTask__SetAnimatorPriority(&work->gameWork.objWork, SPRITE_PRIORITY_2);
    ObjRect__SetAttackStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetDefenceStat(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK], OBS_RECT_ATTR_NO_HIT(OBS_RECT_WORK_ATTR_NONE), OBS_RECT_DEFPOWER_INVINCIBLE);

    work->gameWork.objWork.collisionObj      = NULL;

    work->gameWork.collisionObject.work.parent    = &work->gameWork.objWork;
    work->gameWork.collisionObject.work.diff_data = StageTask__DefaultDiffData;
    work->gameWork.collisionObject.work.flag |= STAGE_TASK_OBJCOLLISION_FLAG_FLIP_TILE_ANGLE;
    
    switch (mapObject->id)
    {
        case MAPOBJECT_79: 
        case MAPOBJECT_80:  {
            work->gameWork.collisionObject.work.width  = 24;
            work->gameWork.collisionObject.work.height = 32;
            work->gameWork.collisionObject.work.ofst_x = -16;
            work->gameWork.collisionObject.work.ofst_y = -16;
            work->gameWork.actionState              = SPIKES_ANI_HORIZONTAL;
            break; 
    }
    default:
            work->gameWork.collisionObject.work.width  = 32;
            work->gameWork.collisionObject.work.height = 24;
            work->gameWork.collisionObject.work.ofst_x = -16;
            work->gameWork.collisionObject.work.ofst_y = -20;

            if (work->gameWork.mapObject->id >= MAPOBJECT_93)
                work->gameWork.actionState = 3;
            else
                work->gameWork.actionState = 0;

            if (Player__UseUpsideDownGravity(x, y))
                work->gameWork.collisionObject.work.flag |= STAGE_TASK_OBJCOLLISION_FLAG_FLIP_TILE_ANGLE;
        break;       
    }

    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;

    switch (mapObject->id)
    {
        case MAPOBJECT_78:
        case MAPOBJECT_94:
            work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_Y;
            break;

        case MAPOBJECT_80:
            work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
            break;
    }

    Spikes_Action_Idle(work);

    if (mapObject->id >= MAPOBJECT_93)
    {
        work->gameWork.collisionObject.work.ofst_y = 4;
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
        work->gameWork.objWork.userTimer = work->gameWork.mapObjectParam_interval;
    }

    return work;
}

Spikes *CreateSpikes2(MapObject *mapObject, fx32 x, fx32 y, fx32 type)
{
    Task *task = CreateStageTask(GameObject__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1800, TASK_GROUP(2), Spikes);
    if (task == HeapNull)
        return NULL;

    Spikes *work = TaskGetWork(task, Spikes);
    TaskInitWork8(work);

    GameObject__InitFromObject(&work->gameWork, mapObject, x, y);
    s8 size = MTM_MATH_CLIP_S8(mapObjectParam_size, 1, 5);

    work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].parent = &work->gameWork.objWork;
    ObjRect__SetAttackStat(work->gameWork.colliders, OBS_RECT_WORK_ATTR_NORMAL, OBS_RECT_HITPOWER_DEFAULT);
    ObjRect__SetDefenceStat(work->gameWork.colliders, OBS_RECT_ATTR_NO_HIT(OBS_RECT_WORK_ATTR_NONE), OBS_RECT_DEFPOWER_INVINCIBLE);
    work->gameWork.objWork.collisionObj           = NULL;
    work->gameWork.collisionObject.work.parent    = &work->gameWork.objWork;
    work->gameWork.collisionObject.work.diff_data = StageTask__DefaultDiffData;
    work->gameWork.collisionObject.work.flag |= STAGE_TASK_OBJCOLLISION_FLAG_FLIP_TILE_ANGLE;

    switch (mapObject->id)
    {
        case MAPOBJECT_274:
        case MAPOBJECT_275:
            ObjRect__SetBox2D(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].rect, -26, -12, -21, 32 * (size - 1) + 12);
            work->gameWork.collisionObject.work.width  = 24;
            work->gameWork.collisionObject.work.height = 32 * size;
            work->gameWork.collisionObject.work.ofst_x = -16;
            work->gameWork.collisionObject.work.ofst_y = -16;
            break;

        default:
            ObjRect__SetBox2D(&work->gameWork.colliders[GAMEOBJECT_COLLIDER_WEAK].rect, -16, -24, 32 * (size - 1) + 16, -21);
            work->gameWork.collisionObject.work.width  = 32 * size;
            work->gameWork.collisionObject.work.height = 24;
            work->gameWork.collisionObject.work.ofst_x = -16;
            work->gameWork.collisionObject.work.ofst_y = -20;

            if (Player__UseUpsideDownGravity(x, y))
                work->gameWork.collisionObject.work.flag |= STAGE_TASK_OBJCOLLISION_FLAG_FLIP_TILE_ANGLE;

            SetTaskState(&work->gameWork.objWork, Spikes2_State_Idle);
            break;
    }

    work->gameWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;

    switch (mapObject->id)
    {
        case MAPOBJECT_273:
            work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_Y;
            break;

        case MAPOBJECT_275:
            work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
            break;
    }

    return work;
}

void SetSpikesAnimation(Spikes *work, u16 anim)
{
    StageTask__SetAnimation(&work->gameWork.objWork, anim);

    work->gameWork.objWork.obj_2d->ani.vramPixels[GRAPHICS_ENGINE_A] = work->gameWork.objWork.obj_2d->spriteRef->engineRef[GRAPHICS_ENGINE_A].vramPixels + sVRAMOffsetTable[anim];
    work->gameWork.objWork.obj_2d->ani.vramPixels[GRAPHICS_ENGINE_B] = work->gameWork.objWork.obj_2d->spriteRef->engineRef[GRAPHICS_ENGINE_B].vramPixels + sVRAMOffsetTable[anim];
}