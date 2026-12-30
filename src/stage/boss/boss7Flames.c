#include <stage/boss/boss7.h>
#include <stage/gameObject.h>
#include <game/stage/bossHelpers.h>
#include <game/stage/gameSystem.h>
#include <game/audio/audioSystem.h>
#include <game/object/objCollision.h>
#include <game/object/objRect.h>
#include <game/math/vecMath.h>

// --------------------
// CONSTANTS
// --------------------

#define BOSS7_FLAME_COUNT        15
#define BOSS7_FLAME_BURST_COUNT  10    // a stream straight ahead stops at these
#define BOSS7_FLAME_INTERVAL     2     // frames between two balls of fire
#define BOSS7_FLAME_ANIM_STEP    4     // frames each picture of the fire stays
#define BOSS7_FLAME_ANIM_FRAMES  10
#define BOSS7_FLAME_SCALE        0x400 // of the first ball; each next one is a quarter larger
#define BOSS7_FLAME_MAX_SCALE    0x1000
#define BOSS7_FLAME_BOX          1     // its entry in the table of the fight's boxes

#define BOSS7_VOICE_PLAYER_HIT   0x107 //? heard when a rocket or the flames hit the player

// bits of Boss7Flame::flags
#define BOSS7_FLAME_ANIM_STOPPED (1 << 0)
#define BOSS7_FLAME_HIDDEN       (1 << 1)

// --------------------
// VARIABLES
// --------------------

// left, top, right, bottom of each box of the fight's objects (boss7_vars.s)
extern s16 Boss7__hitboxes[][4];

// --------------------
// FUNCTIONS
// --------------------

static void Boss7Flames__SetSprites(Boss7Stage *stage, Boss7Flames *work);
static void Boss7Flames__AnimateFlames(Boss7Flames *work);
static void Boss7Flames__DrawFlames(Boss7Flames *work);
static void Boss7Flames__CreateFlame(Boss7Flames *work);
static void Boss7Flames__HideFlame(Boss7Flames *work, u32 index);
static BOOL Boss7Flames__CheckCollision(VecFx32 *position, fx32 *distance);
static void Boss7Flames__CreateStraightFlame(Boss7Flames *work, u32 index);
static void Boss7Flames__CreateGroundFlame(Boss7Flames *work, u32 index);
static void Boss7Flames__State_Blow(Boss7Flames *work);
static void Boss7Flames__State_BlowWait(Boss7Flames *work);
static void Boss7Flames__State_InitBlowFade(Boss7Flames *work);
static void Boss7Flames__State_BlowFade(Boss7Flames *work);
static void Boss7Flames__State_Crawl(Boss7Flames *work);
static void Boss7Flames__State_CrawlWait(Boss7Flames *work);
static void Boss7Flames__State_InitCrawlFade(Boss7Flames *work);
static void Boss7Flames__State_CrawlFade(Boss7Flames *work);

// Each frame: runs the stream's step.
NONMATCH_FUNC void Boss7Flames__State_Active(Boss7Flames *work)
{
#ifdef NON_MATCHING
    if (work->state != NULL)
        work->state(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x378]
	cmp r1, #0
	ldmeqia sp!, {r3, pc}
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Releases the object.
NONMATCH_FUNC void Boss7Flames__Destructor(Task *task)
{
#ifdef NON_MATCHING
    GameObject__Destructor(task);
#else
    // clang-format off
	ldr ip, =GameObject__Destructor
	bx ip
// clang-format on
#endif
}

// Animates and draws the balls of fire.
NONMATCH_FUNC void Boss7Flames__Draw(void)
{
#ifdef NON_MATCHING
    Boss7Flames *work = TaskGetWorkCurrent(Boss7Flames);

    if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_DISABLE_DRAW) != 0)
        return;

    if (!work->loaded)
        return;

    Boss7Flames__AnimateFlames(work);
    Boss7Flames__DrawFlames(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r1, [r4, #0x20]
	tst r1, #0x20
	ldmneia sp!, {r4, pc}
	ldr r1, [r4, #0x3b0]
	cmp r1, #0
	ldmeqia sp!, {r4, pc}
	bl Boss7Flames__AnimateFlames
	mov r0, r4
	bl Boss7Flames__DrawFlames
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Checks the box of each ball of fire against the player.
NONMATCH_FUNC void Boss7Flames__Collide(void)
{
#ifdef NON_MATCHING
    Boss7Flames *work = TaskGetWorkCurrent(Boss7Flames);

    if ((work->gameWork.objWork.flag & (STAGE_TASK_FLAG_DESTROYED | STAGE_TASK_FLAG_DESTROY_NEXT_FRAME)) != 0)
        return;

    if ((work->gameWork.objWork.flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) != 0)
        return;

    for (s32 i = 0; i < BOSS7_FLAME_COUNT; i++)
    {
        if ((work->flames[i].collider.flag & OBS_RECT_WORK_FLAG_ENABLED) != 0)
        {
            VecFx32 position = work->flames[i].position;
            BossHelpers__Collision__HandleColliderSimple(&work->flames[i].collider, position.x, position.y, position.z);
        }
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	bl GetCurrentTaskWork_
	mov r7, r0
	ldr r0, [r7, #0x18]
	tst r0, #0xc
	addne sp, sp, #0xc
	ldmneia sp!, {r4, r5, r6, r7, pc}
	tst r0, #2
	addne sp, sp, #0xc
	ldmneia sp!, {r4, r5, r6, r7, pc}
	add r6, r7, #0x3c0
	mov r5, #0
	add r4, sp, #0
_02163BB4:
	ldr r0, [r6, #0x18]
	tst r0, #4
	beq _02163BE0
	add r0, r7, #0x3b4
	ldmia r0, {r0, r1, r2}
	stmia r4, {r0, r1, r2}
	ldr r1, [sp]
	ldr r2, [sp, #4]
	ldr r3, [sp, #8]
	mov r0, r6
	bl BossHelpers__Collision__HandleColliderSimple
_02163BE0:
	add r5, r5, #1
	cmp r5, #0xf
	add r6, r6, #0x58
	add r7, r7, #0x58
	blt _02163BB4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// A voice clip when the fire hits a player that isn't blinking.
NONMATCH_FUNC void Boss7Flames__OnHit(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
#ifdef NON_MATCHING
    StageTask *player = rect2->parent;
    Boss7Flames *work = (Boss7Flames *)rect1->parent;

    if (player->objType != STAGE_OBJ_TYPE_PLAYER)
        return;

    if (gPlayer->blinkTimer != 0)
        return;

    PlayVoiceClipEx(work->gameWork.objWork.sequencePlayerPtr, -1, -1, -1, 0, BOSS7_VOICE_PLAYER_HIT);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	sub sp, sp, #8
	ldr r1, [r1, #0x1c]
	ldr r2, [r0, #0x1c]
	ldrh r0, [r1, #0]
	cmp r0, #1
	addne sp, sp, #8
	ldmneia sp!, {r3, pc}
	ldr r0, =gPlayer
	ldr r0, [r0, #0]
	add r0, r0, #0x600
	ldrsh r0, [r0, #0x82]
	cmp r0, #0
	addne sp, sp, #8
	ldmneia sp!, {r3, pc}
	mov r1, #0
	ldr r0, =0x00000107
	str r1, [sp]
	sub r1, r0, #0x108
	str r0, [sp, #4]
	ldr r0, [r2, #0x138]
	mov r2, r1
	mov r3, r1
	bl PlayVoiceClipEx
	add sp, sp, #8
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Takes the stage's pictures of the fire.
NONMATCH_FUNC void Boss7Flames__SetSprites(Boss7Stage *stage, Boss7Flames *work)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < BOSS7_FLAME_ANIM_FRAMES; i++)
        work->sprites[i] = &stage->aniFlame[i];

    work->loaded = TRUE;
#else
    // clang-format off
	add r0, r0, #0x288
	add r3, r0, #0x400
	mov r2, #0
_02163C78:
	add r0, r1, r2, lsl #2
	add r2, r2, #1
	str r3, [r0, #0x8dc]
	cmp r2, #0xa
	add r3, r3, #0x104
	blt _02163C78
	mov r0, #1
	str r0, [r1, #0x3b0]
	bx lr
// clang-format on
#endif
}

// Moves each ball of fire to its next picture when its time comes.
NONMATCH_FUNC void Boss7Flames__AnimateFlames(Boss7Flames *work)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < BOSS7_FLAME_COUNT; i++)
    {
        Boss7Flame *flame = &work->flames[i];

        if ((flame->flags & BOSS7_FLAME_ANIM_STOPPED) == 0)
        {
            flame->frameTimer++;
            if (flame->frameTimer >= BOSS7_FLAME_ANIM_STEP)
            {
                flame->frame++;
                flame->frameTimer = 0;
            }

            if (flame->frame >= BOSS7_FLAME_ANIM_FRAMES)
                flame->frame = 0;
        }
    }
#else
    // clang-format off
	mov r3, #0
	add ip, r0, #0x3b4
	mov r2, r3
	mov r0, r3
_02163CAC:
	ldrh r1, [ip, #0x50]
	tst r1, #1
	bne _02163CEC
	ldrh r1, [ip, #0x52]
	add r1, r1, #1
	strh r1, [ip, #0x52]
	ldrh r1, [ip, #0x52]
	cmp r1, #4
	blo _02163CE0
	ldrh r1, [ip, #0x54]
	add r1, r1, #1
	strh r1, [ip, #0x54]
	strh r2, [ip, #0x52]
_02163CE0:
	ldrh r1, [ip, #0x54]
	cmp r1, #0xa
	strhsh r0, [ip, #0x54]
_02163CEC:
	add r3, r3, #1
	cmp r3, #0xf
	add ip, ip, #0x58
	blt _02163CAC
	bx lr
// clang-format on
#endif
}

// Draws each ball of fire that shows, with the picture of its turn.
NONMATCH_FUNC void Boss7Flames__DrawFlames(Boss7Flames *work)
{
#ifdef NON_MATCHING
    for (s32 i = 0; i < BOSS7_FLAME_COUNT; i++)
    {
        Boss7Flame *flame = &work->flames[i];

        if ((flame->flags & BOSS7_FLAME_HIDDEN) == 0)
        {
            AnimatorSprite3D *sprite = work->sprites[flame->frame];

            sprite->work.translation   = flame->position;
            sprite->work.translation.y = -sprite->work.translation.y;

            fx32 scale           = flame->scale;
            sprite->work.scale.x = scale;
            sprite->work.scale.y = scale;
            sprite->work.scale.z = scale;

            AnimatorSprite3D__Draw(sprite);
        }
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	add r5, r6, #0x3b4
	mov r4, #0
_02163D10:
	ldrh r0, [r5, #0x50]
	tst r0, #2
	bne _02163D58
	ldrh r3, [r5, #0x54]
	ldmia r5, {r0, r1, r2}
	add r3, r6, r3, lsl #2
	ldr ip, [r3, #0x8dc]
	add r3, ip, #0x48
	stmia r3, {r0, r1, r2}
	ldr r1, [ip, #0x4c]
	mov r0, ip
	rsb r1, r1, #0
	str r1, [ip, #0x4c]
	ldr r1, [r5, #0x4c]
	str r1, [ip, #0x18]
	str r1, [ip, #0x1c]
	str r1, [ip, #0x20]
	bl AnimatorSprite3D__Draw
_02163D58:
	add r4, r4, #1
	cmp r4, #0xf
	add r5, r5, #0x58
	blt _02163D10
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Starts a stream from the mouth of Whisker, unless one is already there.
NONMATCH_FUNC void Boss7Flames__Func_2163D6C(Boss7Whisker *whisker, u32 type)
{
#ifdef NON_MATCHING
    Boss7Stage *stage = whisker->stage;
    VecFx32 scale;

    if (stage->flames != NULL)
        return;

    Boss7Flames *work = SpawnStageObjectParam(MAPOBJECT_310, 0, 0, Boss7Flames, type);
    stage->flames     = work;
    work->stage       = stage;
    Boss7Flames__SetSprites(stage, work);

    if ((whisker->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
        work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;
    else
        work->gameWork.objWork.displayFlag &= ~DISPLAY_FLAG_FLIP_X;

    work->gameWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

    VecMath__SplitMtx43(&whisker->mtxHead, &scale, &work->rotation, &work->gameWork.objWork.position);
    work->gameWork.objWork.position.y = -work->gameWork.objWork.position.y;
    VEC_Subtract(&work->gameWork.objWork.position, &whisker->gameWork.objWork.position, &work->offset);

    work->count = 0;
    work->gameWork.objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #0x20
	mov r5, r0
	ldr r6, [r5, #0x370]
	ldr r0, [r6, #0x380]
	cmp r0, #0
	addne sp, sp, #0x20
	ldmneia sp!, {r4, r5, r6, pc}
	mov r2, #0
	str r2, [sp]
	str r2, [sp, #4]
	str r2, [sp, #8]
	and r4, r1, #0xff
	str r2, [sp, #0xc]
	ldr r0, =0x00000136
	mov r1, r2
	mov r3, r2
	str r4, [sp, #0x10]
	bl GameObject__SpawnObject
	mov r4, r0
	str r0, [r6, #0x380]
	mov r0, r6
	mov r1, r4
	str r6, [r4, #0x370]
	bl Boss7Flames__SetSprites
	ldr r0, [r5, #0x20]
	add r3, r4, #0x44
	tst r0, #1
	ldr r0, [r4, #0x20]
	orrne r0, r0, #1
	biceq r0, r0, #1
	str r0, [r4, #0x20]
	ldr r1, [r4, #0x20]
	add r0, r5, #0x1bc
	orr r2, r1, #4
	str r2, [r4, #0x20]
	add r1, sp, #0x14
	add r0, r0, #0x800
	add r2, r4, #0x37c
	bl VecMath__SplitMtx43
	ldr r1, [r4, #0x48]
	add r0, r4, #0x44
	rsb r3, r1, #0
	add r1, r5, #0x44
	add r2, r4, #0x3a0
	str r3, [r4, #0x48]
	bl VEC_Subtract
	add r0, r4, #0x300
	mov r1, #0
	strh r1, [r0, #0xac]
	ldr r0, [r4, #0x1c]
	bic r0, r0, #0x80
	str r0, [r4, #0x1c]
	add sp, sp, #0x20
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Makes the stream die out.
NONMATCH_FUNC void Boss7Flames__Action_2163E4C(Boss7Whisker *whisker)
{
#ifdef NON_MATCHING
    Boss7Flames *work = whisker->stage->flames;

    if (work == NULL)
        return;

    switch (work->type)
    {
        case 0:
            work->state = Boss7Flames__State_InitBlowFade;
            break;

        case 1:
            work->state = Boss7Flames__State_InitCrawlFade;
            break;
    }
#else
    // clang-format off
	ldr r0, [r0, #0x370]
	ldr r1, [r0, #0x380]
	cmp r1, #0
	bxeq lr
	ldr r0, [r1, #0x374]
	cmp r0, #0
	beq _02163E78
	cmp r0, #1
	ldreq r0, =Boss7Flames__State_InitCrawlFade
	streq r0, [r1, #0x378]
	bx lr
_02163E78:
	ldr r0, =Boss7Flames__State_InitBlowFade
	str r0, [r1, #0x378]
	bx lr
// clang-format on
#endif
}

// Adds the next ball of fire to the stream.
NONMATCH_FUNC void Boss7Flames__CreateFlame(Boss7Flames *work)
{
#ifdef NON_MATCHING
    if (work->count >= BOSS7_FLAME_COUNT)
    {
        work->count = BOSS7_FLAME_COUNT;
        return;
    }

    if (work->type == 1)
        Boss7Flames__CreateGroundFlame(work, work->count);
    else
        Boss7Flames__CreateStraightFlame(work, work->count);

    work->count++;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r2, r4, #0x300
	ldrh r1, [r2, #0xac]
	cmp r1, #0xf
	movhs r0, #0xf
	strhsh r0, [r2, #0xac]
	ldmhsia sp!, {r4, pc}
	ldr r2, [r4, #0x374]
	cmp r2, #1
	bne _02163EC0
	bl Boss7Flames__CreateGroundFlame
	b _02163EC4
_02163EC0:
	bl Boss7Flames__CreateStraightFlame
_02163EC4:
	add r0, r4, #0x300
	ldrh r1, [r0, #0xac]
	add r1, r1, #1
	strh r1, [r0, #0xac]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Takes one ball of fire away.
NONMATCH_FUNC void Boss7Flames__HideFlame(Boss7Flames *work, u32 index)
{
#ifdef NON_MATCHING
    Boss7Flame *flame = &work->flames[index];

    flame->flags |= BOSS7_FLAME_ANIM_STOPPED | BOSS7_FLAME_HIDDEN;
    flame->collider.flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
#else
    // clang-format off
	add r2, r0, #0x3b4
	mov r0, #0x58
	mla r2, r1, r0, r2
	ldrh r0, [r2, #0x50]
	orr r0, r0, #3
	strh r0, [r2, #0x50]
	ldr r0, [r2, #0x24]
	bic r0, r0, #4
	str r0, [r2, #0x24]
	bx lr
// clang-format on
#endif
}

// Finds how far the ground is under a point. True when it is close.
NONMATCH_FUNC BOOL Boss7Flames__CheckCollision(VecFx32 *position, fx32 *distance)
{
#ifdef NON_MATCHING
    OBS_COL_CHK_DATA colWork;

    colWork.dir  = NULL;
    colWork.attr = NULL;
    colWork.flag = OBJ_COL_FLAG_USE_PLANE_B | (1 << 1); //? the second bit has no name
    colWork.vec  = OBD_COL_DOWN;
    colWork.x    = FX32_TO_WHOLE(position->x);
    colWork.y    = FX32_TO_WHOLE(position->y);

    s32 diff  = ObjDiffCollision(&colWork);
    *distance = FX32_FROM_WHOLE(diff);

    return MATH_ABS(diff) < 8;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0x14
	mov ip, #0
	mov r3, #3
	mov r2, #2
	str ip, [sp, #8]
	str ip, [sp, #0xc]
	strh r3, [sp, #0x10]
	strh r2, [sp, #0x12]
	ldr r2, [r0, #0]
	mov r4, r1
	mov r1, r2, asr #0xc
	str r1, [sp]
	ldr r1, [r0, #4]
	add r0, sp, #0
	mov r1, r1, asr #0xc
	str r1, [sp, #4]
	bl ObjDiffCollision
	mov r1, r0, lsl #0xc
	cmp r0, #0
	rsblt r0, r0, #0
	cmp r0, #8
	movlt r0, #1
	str r1, [r4]
	movge r0, #0
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Puts a ball of fire of a stream straight ahead: after the one before it, a quarter larger.
NONMATCH_FUNC void Boss7Flames__CreateStraightFlame(Boss7Flames *work, u32 index)
{
#ifdef NON_MATCHING
    Boss7Flame *flame = &work->flames[index];

    if (index == 0)
    {
        flame->position = work->gameWork.objWork.position;

        if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
            flame->position.x += 0xA000;
        else
            flame->position.x -= 0xA000;

        flame->position.y += 0x1000;
        flame->scale = BOSS7_FLAME_SCALE;
    }
    else
    {
        flame->position = work->flames[index - 1].position;

        if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
            flame->position.x += 0x8000;
        else
            flame->position.x -= 0x8000;

        flame->position.y += 0x4000;
        flame->position.z += 0x1000;
        flame->scale = work->flames[index - 1].scale + (work->flames[index - 1].scale >> 2);
    }

    flame->frameTimer = 0;

    // for the first ball this reads the field before the array, as the original does
    s32 frame = (s16)work->flames[(s32)index - 1].frame - 4;
    if (frame < 0)
        frame += BOSS7_FLAME_ANIM_FRAMES;
    flame->frame = frame;

    flame->flags &= ~BOSS7_FLAME_HIDDEN;
    ObjRect__SetBox2D(&flame->collider.rect, (s16)((Boss7__hitboxes[BOSS7_FLAME_BOX][0] * flame->scale) >> 12),
                      (s16)((Boss7__hitboxes[BOSS7_FLAME_BOX][1] * flame->scale) >> 12), (s16)((Boss7__hitboxes[BOSS7_FLAME_BOX][2] * flame->scale) >> 12),
                      (s16)((Boss7__hitboxes[BOSS7_FLAME_BOX][3] * flame->scale) >> 12));
    flame->collider.flag |= OBS_RECT_WORK_FLAG_ENABLED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov lr, r0
	movs ip, r1
	add r1, lr, #0x3b4
	mov r0, #0x58
	mla r4, ip, r0, r1
	bne _02163FC0
	add r0, lr, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r4, {r0, r1, r2}
	ldr r0, [lr, #0x20]
	tst r0, #1
	ldr r0, [r4, #0]
	addne r0, r0, #0xa000
	subeq r0, r0, #0xa000
	str r0, [r4]
	ldr r1, [r4, #4]
	mov r0, #0x400
	add r1, r1, #0x1000
	str r1, [r4, #4]
	b _02164014
_02163FC0:
	sub r1, ip, #1
	mul r3, r1, r0
	add r0, lr, r3
	add r0, r0, #0x3b4
	ldmia r0, {r0, r1, r2}
	stmia r4, {r0, r1, r2}
	ldr r0, [lr, #0x20]
	tst r0, #1
	ldr r0, [r4, #0]
	addne r0, r0, #0x8000
	subeq r0, r0, #0x8000
	str r0, [r4]
	ldr r1, [r4, #4]
	add r0, lr, r3
	add r1, r1, #0x4000
	str r1, [r4, #4]
	ldr r1, [r4, #8]
	add r1, r1, #0x1000
	str r1, [r4, #8]
	ldr r0, [r0, #0x400]
	add r0, r0, r0, asr #2
_02164014:
	str r0, [r4, #0x4c]
	sub r1, ip, #1
	mov r0, #0x58
	mla r0, r1, r0, lr
	mov r1, #0
	strh r1, [r4, #0x52]
	add r0, r0, #0x400
	ldrsh r0, [r0, #8]
	ldr r2, =Boss7__hitboxes
	subs r0, r0, #4
	addmi r0, r0, #0xa
	strh r0, [r4, #0x54]
	ldrh r1, [r4, #0x50]
	add r0, r4, #0xc
	bic r1, r1, #2
	strh r1, [r4, #0x50]
	ldrsh r1, [r2, #0xe]
	ldr r5, [r4, #0x4c]
	mul r3, r1, r5
	mov r1, r3, lsl #4
	mov r1, r1, asr #0x10
	str r1, [sp]
	ldrsh ip, [r2, #8]
	ldrsh r3, [r2, #0xa]
	ldrsh r1, [r2, #0xc]
	mul lr, ip, r5
	mul r2, r3, r5
	mul r3, r1, r5
	mov r1, lr, lsl #4
	mov r2, r2, lsl #4
	mov r3, r3, lsl #4
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	mov r3, r3, asr #0x10
	bl ObjRect__SetBox2D
	ldr r0, [r4, #0x24]
	orr r0, r0, #4
	str r0, [r4, #0x24]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Puts a ball of fire of a stream that runs along the ground: it falls until it reaches it and then follows it.
NONMATCH_FUNC void Boss7Flames__CreateGroundFlame(Boss7Flames *work, u32 index)
{
#ifdef NON_MATCHING
    Boss7Flame *flame = &work->flames[index];

    if (index == 0)
    {
        flame->position = work->gameWork.objWork.position;

        if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
            flame->position.x += 0xA000;
        else
            flame->position.x -= 0xA000;

        flame->position.y += 0x1000;
        flame->scale = BOSS7_FLAME_SCALE;
    }
    else
    {
        flame->position = work->flames[index - 1].position;

        fx32 scale   = work->flames[index - 1].scale + (work->flames[index - 1].scale >> 2);
        flame->scale = scale;
        if (scale >= BOSS7_FLAME_MAX_SCALE)
            flame->scale = BOSS7_FLAME_MAX_SCALE;
        else
            flame->position.y += MultiplyFX(scale, 0xC000);

        VecFx32 next = flame->position;
        fx32 distance;

        if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
            next.x += MultiplyFX(flame->scale, 0x8000);
        else
            next.x -= MultiplyFX(flame->scale, 0x8000);

        Boss7Flames__CheckCollision(&next, &distance);
        if (distance < 0)
            flame->position.y -= MultiplyFX(flame->scale, 0x18000);

        if ((work->gameWork.objWork.displayFlag & DISPLAY_FLAG_FLIP_X) != 0)
            flame->position.x += MultiplyFX(flame->scale, 0x18000);
        else
            flame->position.x -= MultiplyFX(flame->scale, 0x18000);
    }

    flame->frameTimer = 0;

    // for the first ball this reads the field before the array, as the original does
    s32 frame = (s16)work->flames[(s32)index - 1].frame - 4;
    if (frame < 0)
        frame += BOSS7_FLAME_ANIM_FRAMES;
    flame->frame = frame;

    flame->flags &= ~BOSS7_FLAME_HIDDEN;
    ObjRect__SetBox2D(&flame->collider.rect, (s16)((Boss7__hitboxes[BOSS7_FLAME_BOX][0] * flame->scale) >> 12),
                      (s16)((Boss7__hitboxes[BOSS7_FLAME_BOX][1] * flame->scale) >> 12), (s16)((Boss7__hitboxes[BOSS7_FLAME_BOX][2] * flame->scale) >> 12),
                      (s16)((Boss7__hitboxes[BOSS7_FLAME_BOX][3] * flame->scale) >> 12));
    flame->collider.flag |= OBS_RECT_WORK_FLAG_ENABLED;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #0x60
	mov r6, r0
	movs r5, r1
	add r1, r6, #0x3b4
	mov r0, #0x58
	mla r4, r5, r0, r1
	bne _02164110
	add r0, r6, #0x44
	ldmia r0, {r0, r1, r2}
	stmia r4, {r0, r1, r2}
	ldr r0, [r6, #0x20]
	tst r0, #1
	ldr r0, [r4, #0]
	addne r0, r0, #0xa000
	subeq r0, r0, #0xa000
	str r0, [r4]
	ldr r1, [r4, #4]
	mov r0, #0x400
	add r1, r1, #0x1000
	str r1, [r4, #4]
	str r0, [r4, #0x4c]
	b _021642A4
_02164110:
	sub r1, r5, #1
	mla r3, r1, r0, r6
	add r0, r3, #0x3b4
	ldmia r0, {r0, r1, r2}
	stmia r4, {r0, r1, r2}
	ldr r0, [r3, #0x400]
	add ip, r0, r0, asr #2
	cmp ip, #0x1000
	str ip, [r4, #0x4c]
	movge r0, #0x1000
	strge r0, [r4, #0x4c]
	bge _02164174
	mov r0, #0xc000
	umull r3, r2, ip, r0
	mov r1, #0
	mla r2, ip, r1, r2
	mov r1, ip, asr #0x1f
	mla r2, r1, r0, r2
	adds r3, r3, #0x800
	adc r0, r2, #0
	mov r1, r3, lsr #0xc
	ldr r2, [r4, #4]
	orr r1, r1, r0, lsl #20
	add r0, r2, r1
	str r0, [r4, #4]
_02164174:
	add r3, sp, #8
	ldmia r4, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [r6, #0x20]
	ldr r2, [r4, #0x4c]
	tst r0, #1
	mov r0, #0x800
	mov r1, r2, asr #0x1f
	beq _021641C0
	mov r1, r1, lsl #0xf
	adds r3, r0, r2, lsl #15
	orr r1, r1, r2, lsr #17
	adc r0, r1, #0
	mov r1, r3, lsr #0xc
	ldr r2, [sp, #8]
	orr r1, r1, r0, lsl #20
	add r0, r2, r1
	str r0, [sp, #8]
	b _021641E4
_021641C0:
	mov r1, r1, lsl #0xf
	adds r3, r0, r2, lsl #15
	orr r1, r1, r2, lsr #17
	adc r0, r1, #0
	mov r1, r3, lsr #0xc
	ldr r2, [sp, #8]
	orr r1, r1, r0, lsl #20
	sub r0, r2, r1
	str r0, [sp, #8]
_021641E4:
	add r0, sp, #8
	add r1, sp, #4
	bl Boss7Flames__CheckCollision
	ldr r0, [sp, #4]
	cmp r0, #0
	bge _02164234
	ldr r2, [r4, #0x4c]
	mov r0, #0x18000
	umull ip, r3, r2, r0
	mov r1, #0
	mla r3, r2, r1, r3
	mov r1, r2, asr #0x1f
	adds r2, ip, #0x800
	mla r3, r1, r0, r3
	adc r0, r3, #0
	mov r1, r2, lsr #0xc
	ldr r2, [r4, #4]
	orr r1, r1, r0, lsl #20
	sub r0, r2, r1
	str r0, [r4, #4]
_02164234:
	ldr r0, [r6, #0x20]
	ldr r2, [r4, #0x4c]
	tst r0, #1
	mov r0, #0x18000
	umull ip, r3, r2, r0
	mov r1, #0
	beq _0216427C
	mla r3, r2, r1, r3
	mov r1, r2, asr #0x1f
	mla r3, r1, r0, r3
	adds r2, ip, #0x800
	mov r1, r2, lsr #0xc
	adc r0, r3, #0
	ldr r2, [r4, #0]
	orr r1, r1, r0, lsl #20
	add r0, r2, r1
	str r0, [r4]
	b _021642A4
_0216427C:
	mla r3, r2, r1, r3
	mov r1, r2, asr #0x1f
	mla r3, r1, r0, r3
	adds r2, ip, #0x800
	mov r1, r2, lsr #0xc
	adc r0, r3, #0
	ldr r2, [r4, #0]
	orr r1, r1, r0, lsl #20
	sub r0, r2, r1
	str r0, [r4]
_021642A4:
	sub r1, r5, #1
	mov r0, #0x58
	mla r0, r1, r0, r6
	mov r1, #0
	strh r1, [r4, #0x52]
	add r0, r0, #0x400
	ldrsh r0, [r0, #8]
	ldr r2, =Boss7__hitboxes
	subs r0, r0, #4
	addmi r0, r0, #0xa
	strh r0, [r4, #0x54]
	ldrh r1, [r4, #0x50]
	add r0, r4, #0xc
	bic r1, r1, #2
	strh r1, [r4, #0x50]
	ldrsh r1, [r2, #0xe]
	ldr ip, [r4, #0x4c]
	mul r3, r1, ip
	mov r1, r3, lsl #4
	mov r1, r1, asr #0x10
	str r1, [sp]
	ldrsh r5, [r2, #8]
	ldrsh r3, [r2, #0xa]
	ldrsh r1, [r2, #0xc]
	mul r6, r5, ip
	mul r2, r3, ip
	mul r3, r1, ip
	mov r1, r6, lsl #4
	mov r2, r2, lsl #4
	mov r3, r3, lsl #4
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	mov r3, r3, asr #0x10
	bl ObjRect__SetBox2D
	ldr r0, [r4, #0x24]
	orr r0, r0, #4
	str r0, [r4, #0x24]
	add sp, sp, #0x60
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Starts a stream straight ahead.
NONMATCH_FUNC void Boss7Flames__Action_Blow(Boss7Flames *work)
{
#ifdef NON_MATCHING
    work->timer = 0;
    work->state = Boss7Flames__State_Blow;
#else
    // clang-format off
	add r1, r0, #0x300
	mov r3, #0
	ldr r2, =Boss7Flames__State_Blow
	strh r3, [r1, #0xae]
	str r2, [r0, #0x378]
	bx lr
// clang-format on
#endif
}

// Breathes a ball every two frames until the stream is long enough, while Whisker keeps blowing.
// Cut short, it is taken away with the other stream's fade, which counts all 15 balls, as the original does.
NONMATCH_FUNC void Boss7Flames__State_Blow(Boss7Flames *work)
{
#ifdef NON_MATCHING
    if (work->count != BOSS7_FLAME_BURST_COUNT)
    {
        if (work->timer != 0)
            work->timer--;

        if (work->timer == 0)
        {
            Boss7Flames__CreateFlame(work);
            work->timer = BOSS7_FLAME_INTERVAL;
        }
    }
    else
    {
        work->state = Boss7Flames__State_BlowWait;
    }

    if (!Boss7Stage__WhiskerFunc_215E4A8(work->stage->whisker))
        Boss7Flames__State_InitCrawlFade(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x300
	ldrh r1, [r0, #0xac]
	cmp r1, #0xa
	beq _021643B0
	ldrh r1, [r0, #0xae]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xae]
	add r0, r4, #0x300
	ldrh r0, [r0, #0xae]
	cmp r0, #0
	bne _021643B8
	mov r0, r4
	bl Boss7Flames__CreateFlame
	add r0, r4, #0x300
	mov r1, #2
	strh r1, [r0, #0xae]
	b _021643B8
_021643B0:
	ldr r0, =Boss7Flames__State_BlowWait
	str r0, [r4, #0x378]
_021643B8:
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x370]
	bl Boss7Stage__WhiskerFunc_215E4A8
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Flames__State_InitCrawlFade
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Holds the stream while Whisker keeps blowing.
NONMATCH_FUNC void Boss7Flames__State_BlowWait(Boss7Flames *work)
{
#ifdef NON_MATCHING
    if (!Boss7Stage__WhiskerFunc_215E4A8(work->stage->whisker))
        Boss7Flames__State_InitBlowFade(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x370]
	bl Boss7Stage__WhiskerFunc_215E4A8
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Flames__State_InitBlowFade
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts to take the stream away, from its mouth on.
NONMATCH_FUNC void Boss7Flames__State_InitBlowFade(Boss7Flames *work)
{
#ifdef NON_MATCHING
    work->count = 0;
    work->state = Boss7Flames__State_BlowFade;
#else
    // clang-format off
	add r1, r0, #0x300
	mov r3, #0
	ldr r2, =Boss7Flames__State_BlowFade
	strh r3, [r1, #0xac]
	str r2, [r0, #0x378]
	bx lr
// clang-format on
#endif
}

// Takes a ball away each frame, then leaves.
NONMATCH_FUNC void Boss7Flames__State_BlowFade(Boss7Flames *work)
{
#ifdef NON_MATCHING
    if (work->count < BOSS7_FLAME_BURST_COUNT)
    {
        Boss7Flames__HideFlame(work, work->count);
        work->count++;
    }
    else
    {
        work->stage->flames = NULL;
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROYED;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	ldrh r1, [r1, #0xac]
	cmp r1, #0xa
	bhs _02164450
	bl Boss7Flames__HideFlame
	add r0, r4, #0x300
	ldrh r1, [r0, #0xac]
	add r1, r1, #1
	strh r1, [r0, #0xac]
	ldmia sp!, {r4, pc}
_02164450:
	ldr r0, [r4, #0x370]
	mov r1, #0
	str r1, [r0, #0x380]
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts a stream that runs along the ground.
NONMATCH_FUNC void Boss7Flames__Action_Crawl(Boss7Flames *work)
{
#ifdef NON_MATCHING
    work->timer = 0;
    work->state = Boss7Flames__State_Crawl;
#else
    // clang-format off
	add r1, r0, #0x300
	mov r3, #0
	ldr r2, =Boss7Flames__State_Crawl
	strh r3, [r1, #0xae]
	str r2, [r0, #0x378]
	bx lr
// clang-format on
#endif
}

// Breathes a ball every two frames. Once the last one is small or in the air it keeps falling to the ground.
NONMATCH_FUNC void Boss7Flames__State_Crawl(Boss7Flames *work)
{
#ifdef NON_MATCHING
    if (work->count != BOSS7_FLAME_COUNT)
    {
        if (work->timer != 0)
            work->timer--;

        if (work->timer == 0)
        {
            Boss7Flames__CreateFlame(work);
            work->timer = BOSS7_FLAME_INTERVAL;
        }
        else
        {
            fx32 distance;
            BOOL grounded = Boss7Flames__CheckCollision(&work->flames[work->count - 1].position, &distance);

            if (work->flames[work->count - 1].scale >= BOSS7_FLAME_MAX_SCALE || distance < 0)
            {
                work->flames[work->count - 1].position.y += distance;
                if (!grounded)
                    work->timer++;
            }
        }
    }
    else
    {
        work->state = Boss7Flames__State_CrawlWait;
    }

    if (!Boss7Stage__WhiskerFunc_215E4A8(work->stage->whisker))
        Boss7Flames__State_InitCrawlFade(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	add r0, r4, #0x300
	ldrh r1, [r0, #0xac]
	cmp r1, #0xf
	beq _02164558
	ldrh r1, [r0, #0xae]
	cmp r1, #0
	subne r1, r1, #1
	strneh r1, [r0, #0xae]
	add r0, r4, #0x300
	ldrh r1, [r0, #0xae]
	cmp r1, #0
	bne _021644DC
	mov r0, r4
	bl Boss7Flames__CreateFlame
	add r0, r4, #0x300
	mov r1, #2
	strh r1, [r0, #0xae]
	b _02164560
_021644DC:
	ldrh r1, [r0, #0xac]
	add r2, r4, #0x3b4
	mov r0, #0x58
	sub r1, r1, #1
	mla r0, r1, r0, r2
	add r1, sp, #0
	bl Boss7Flames__CheckCollision
	add r1, r4, #0x300
	ldrh r2, [r1, #0xac]
	mov r1, #0x58
	sub r2, r2, #1
	mul ip, r2, r1
	add r1, r4, ip
	ldr r1, [r1, #0x400]
	cmp r1, #0x1000
	bge _02164528
	ldr r1, [sp]
	cmp r1, #0
	bge _02164560
_02164528:
	add r3, r4, #0x3b8
	ldr r2, [r3, ip]
	ldr r1, [sp]
	cmp r0, #0
	add r0, r2, r1
	str r0, [r3, ip]
	bne _02164560
	add r0, r4, #0x300
	ldrh r1, [r0, #0xae]
	add r1, r1, #1
	strh r1, [r0, #0xae]
	b _02164560
_02164558:
	ldr r0, =Boss7Flames__State_CrawlWait
	str r0, [r4, #0x378]
_02164560:
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x370]
	bl Boss7Stage__WhiskerFunc_215E4A8
	cmp r0, #0
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, pc}
	mov r0, r4
	bl Boss7Flames__State_InitCrawlFade
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Holds the stream while Whisker keeps blowing.
NONMATCH_FUNC void Boss7Flames__State_CrawlWait(Boss7Flames *work)
{
#ifdef NON_MATCHING
    if (!Boss7Stage__WhiskerFunc_215E4A8(work->stage->whisker))
        Boss7Flames__State_InitCrawlFade(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x370]
	ldr r0, [r0, #0x370]
	bl Boss7Stage__WhiskerFunc_215E4A8
	cmp r0, #0
	ldmneia sp!, {r4, pc}
	mov r0, r4
	bl Boss7Flames__State_InitCrawlFade
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts to take the stream away, from its mouth on.
NONMATCH_FUNC void Boss7Flames__State_InitCrawlFade(Boss7Flames *work)
{
#ifdef NON_MATCHING
    work->count = 0;
    work->state = Boss7Flames__State_CrawlFade;
#else
    // clang-format off
	add r1, r0, #0x300
	mov r3, #0
	ldr r2, =Boss7Flames__State_CrawlFade
	strh r3, [r1, #0xac]
	str r2, [r0, #0x378]
	bx lr
// clang-format on
#endif
}

// Takes a ball away each frame, then leaves.
NONMATCH_FUNC void Boss7Flames__State_CrawlFade(Boss7Flames *work)
{
#ifdef NON_MATCHING
    if (work->count < BOSS7_FLAME_COUNT)
    {
        Boss7Flames__HideFlame(work, work->count);
        work->count++;
    }
    else
    {
        work->stage->flames = NULL;
        work->gameWork.objWork.flag |= STAGE_TASK_FLAG_DESTROYED;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r1, r4, #0x300
	ldrh r1, [r1, #0xac]
	cmp r1, #0xf
	bhs _02164600
	bl Boss7Flames__HideFlame
	add r0, r4, #0x300
	ldrh r1, [r0, #0xac]
	add r1, r1, #1
	strh r1, [r0, #0xac]
	ldmia sp!, {r4, pc}
_02164600:
	ldr r0, [r4, #0x370]
	mov r1, #0
	str r1, [r0, #0x380]
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}
