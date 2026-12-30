#include <sail/sailJetRaceHUD.h>
#include <sail/sailManager.h>
#include <sail/sailPlayer.h>
#include <sail/sailCommonObjects.h>
#include <sail/sailInitEvent.h>
#include <sail/sailHUD.h>
#include <sail/sailAudio.h>
#include <sail/sailVoyageManager.h>
#include <game/audio/audio_sail.h>
#include <game/file/binaryBundle.h>
#include <game/graphics/background.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/vramSystem.h>
#include <game/math/mtMath.h>
#include <game/object/objAction.h>
#include <game/object/objData.h>
#include <game/object/objDraw.h>
#include <game/object/objectManager.h>
#include <game/save/saveGame.h>

// --------------------
// CONSTANTS
// --------------------

#define SAILHUD_TASK_PRIORITY      0x1010
#define SAILCHALLENGEHUD_HIDDEN    FLOAT_TO_FX32(35.0) // how far off the screen the rival's panels wait
#define SAILJETRACE_SEGMENT_SHIFT  19                  // the length of a voyage segment, as a shift
#define SAILJETRACE_BAR_LEFT       FLOAT_TO_FX32(24.0)
#define SAILJETRACE_BAR_LENGTH     FLOAT_TO_FX32(204.0)
#define SAILJETRACE_BAR_RIGHT      FLOAT_TO_FX32(228.0)
#define SAILJETRACE_TEXT_OUT       FLOAT_TO_FX32(80.0)
#define SAILJETRACE_TEXT_TIME      300 // frames a checkpoint's text and time stay

// --------------------
// PROTOTYPES
// --------------------

static void SailJetRaceProgressIconHUD__Create(StageTask *marker, BOOL isRival, BOOL isRival2);
static void SailJetRaceCheckpointTextHUD__Create(BOOL isFinish);
static void SailJetRaceCheckpointIconHUD__Create(s32 time, BOOL place, BOOL isRival, s32 timer);
static void SailChallengeHUD_Destructor(Task *task);
static void SailChallengeHUD_Main(void);
static void SailChallengeHUD_LoadBackgrounds(SailChallengeHUD *work);
static void SailChallengeHUD_LoadSprites(SailChallengeHUD *work);
static void SailJetRaceGoalHUD_SetupObject(StageTask *work);
static void SailJetRaceGoalHUD_State(StageTask *work);
static void SailJetRaceProgressMarkerHUD_SetupObject(StageTask *work);
static void SailJetRaceProgressMarkerHUD_State(StageTask *work);
static void SailJetRaceProgressIconHUD_SetupObject(StageTask *work);
static void SailJetRaceProgressIconHUD_State(StageTask *work);
static void SailJetRaceOpponentWarningHUD_SetupObject(StageTask *work);
static void SailJetRaceOpponentWarningHUD_State(StageTask *work);
static void SailJetRaceCheckpointTextHUD_SetupObject(StageTask *work);
static void SailJetRaceCheckpointTextHUD_State(StageTask *work);
static void SailJetRaceCheckpointIconHUD_SetupObject(StageTask *work);
static void SailJetRaceCheckpointIconHUD_State(StageTask *work);

// --------------------
// FUNCTIONS
// --------------------

// Makes the task of a challenge's display.
NONMATCH_FUNC void SailChallengeHUD__Create(void)
{
#ifdef NON_MATCHING
    UNUSED(SailManager__GetWork());

    Task *task = TaskCreate(SailChallengeHUD_Main, SailChallengeHUD_Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x4800, TASK_GROUP(4), SailChallengeHUD);

    SailChallengeHUD *work = TaskGetWork(task, SailChallengeHUD);
    TaskInitWork16(work);

    work->slide = SAILCHALLENGEHUD_HIDDEN;
    work->flags |= SAILCHALLENGEHUD_FLAG_SLIDE_IN;

    SailChallengeHUD_LoadSprites(work);
    SailChallengeHUD_LoadBackgrounds(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	bl SailManager__GetWork
	mov r0, #0x4800
	mov r4, #4
	str r0, [sp]
	mov r2, #0
	ldr r0, =SailChallengeHUD_Main
	ldr r1, =SailChallengeHUD_Destructor
	mov r3, r2
	str r4, [sp, #4]
	rsb r4, r4, #0x6e0
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x000006DC
	mov r1, r4
	mov r0, #0
	bl MIi_CpuClear16
	mov r0, #0x23000
	str r0, [r4, #0x228]
	ldrh r1, [r4, #4]
	mov r0, r4
	orr r1, r1, #1
	strh r1, [r4, #4]
	bl SailChallengeHUD_LoadSprites
	mov r0, r4
	bl SailChallengeHUD_LoadBackgrounds
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Makes the line of a race's checkpoint or finish: the flag on the progress bar, and the watch for who passes it.
NONMATCH_FUNC void SailJetRaceGoalHUD__Create(s32 markerSegment, s32 goalSegment, BOOL isFinish)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work            = CreateStageTaskSimpleEx(SAILHUD_TASK_PRIORITY, TASK_GROUP(1));
    SailJetRaceGoalHUD *worker = StageTask__AllocateWorker(work, sizeof(SailJetRaceGoalHUD));

    work->flag = (work->flag | STAGE_TASK_FLAG_NO_VRAM_A) & ~STAGE_TASK_FLAG_NO_VRAM_B;

    OBS_DATA_WORK *file          = GetObjectFileWork(OBJDATAWORK_69);
    NNSiFndArchiveHeader *bundle = SailManager__GetArchive();
    u16 size                     = Sprite__GetSpriteSize2FromAnim(GetObjectDataWork(OBJDATAWORK_69)->fileData, 5);
    ObjObjectAction2dBACLoad(work, NULL, "sb_fix_vsj_up.bac", file, bundle, size);

    if (isFinish)
    {
        work->userFlag |= SAILJETRACEGOALHUD_FLAG_FINISH;

        if (manager->isRivalRace)
        {
            ObjActionAllocSpritePalette(work, 8, 0x805);
            StageTask__SetAnimation(work, 8);
        }
        else
        {
            ObjActionAllocSpritePalette(work, 10, 0x805);
            StageTask__SetAnimation(work, 10);
        }
    }
    else
    {
        ObjActionAllocSpritePalette(work, 5, 0x804);
        StageTask__SetAnimation(work, 5);
    }

    StageTask__SetAnimatorPriority(work, 1);

    if ((work->userFlag & SAILJETRACEGOALHUD_FLAG_FINISH) != 0)
    {
        work->position.x = SAILJETRACE_BAR_RIGHT;
        work->position.y = FLOAT_TO_FX32(158.0);
    }
    else
    {
        fx32 along = FX_Div(goalSegment << SAILJETRACE_SEGMENT_SHIFT, SailManager__GetWork()->voyageManager->segmentCount << SAILJETRACE_SEGMENT_SHIFT);

        work->position.x = MultiplyFX(along, SAILJETRACE_BAR_LENGTH) + SAILJETRACE_BAR_LEFT;
        work->position.y = FLOAT_TO_FX32(157.0);
    }

    worker->markerPosition = markerSegment << SAILJETRACE_SEGMENT_SHIFT;
    worker->position       = goalSegment << SAILJETRACE_SEGMENT_SHIFT;

    SailJetRaceGoalHUD_SetupObject(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #8
	mov r10, r0
	mov r9, r1
	mov r8, r2
	bl SailManager__GetWork
	mov r5, r0
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r6, r0
	mov r1, #8
	bl StageTask__AllocateWorker
	ldr r1, [r6, #0x18]
	mov r7, r0
	orr r1, r1, #0x400000
	bic r1, r1, #0x800000
	mov r0, #0x45
	str r1, [r6, #0x18]
	bl GetObjectFileWork
	mov r11, r0
	bl SailManager__GetArchive
	mov r4, r0
	mov r0, #0x45
	bl GetObjectFileWork
	ldr r0, [r0, #0]
	mov r1, #5
	bl Sprite__GetSpriteSize2FromAnim
	str r4, [sp]
	str r0, [sp, #4]
	ldr r2, =aSbFixVsjUpBac
	mov r3, r11
	mov r0, r6
	mov r1, #0
	bl ObjObjectAction2dBACLoad
	cmp r8, #0
	beq _02188228
	ldr r0, [r6, #0x24]
	ldr r2, =0x00000805
	orr r0, r0, #1
	str r0, [r6, #0x24]
	ldr r0, [r5, #0xc]
	cmp r0, #0
	mov r0, r6
	beq _02188210
	mov r1, #8
	bl ObjActionAllocSpritePalette
	mov r0, r6
	mov r1, #8
	bl StageTask__SetAnimation
	b _02188244
_02188210:
	mov r1, #0xa
	bl ObjActionAllocSpritePalette
	mov r0, r6
	mov r1, #0xa
	bl StageTask__SetAnimation
	b _02188244
_02188228:
	ldr r2, =0x00000804
	mov r0, r6
	mov r1, #5
	bl ObjActionAllocSpritePalette
	mov r0, r6
	mov r1, #5
	bl StageTask__SetAnimation
_02188244:
	mov r0, r6
	mov r1, #1
	bl StageTask__SetAnimatorPriority
	ldr r0, [r6, #0x24]
	tst r0, #1
	beq _0218826C
	mov r0, #0xe4000
	str r0, [r6, #0x44]
	mov r0, #0x9e000
	b _021882B8
_0218826C:
	bl SailManager__GetWork
	ldr r1, [r0, #0x98]
	mov r0, r9, lsl #0x13
	ldrh r1, [r1, #0xb8]
	mov r1, r1, lsl #0x13
	bl FX_Div
	mov r1, #0xcc000
	umull r4, r3, r0, r1
	mov r2, #0
	mla r3, r0, r2, r3
	mov r0, r0, asr #0x1f
	mla r3, r0, r1, r3
	adds r4, r4, #0x800
	adc r0, r3, #0
	mov r1, r4, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r0, r1, #0x18000
	str r0, [r6, #0x44]
	mov r0, #0x9d000
_021882B8:
	str r0, [r6, #0x48]
	mov r1, r10, lsl #0x13
	str r1, [r7, #4]
	mov r1, r9, lsl #0x13
	mov r0, r6
	str r1, [r7]
	bl SailJetRaceGoalHUD_SetupObject
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Makes a ship's arrow on the progress bar, with the head that rides on it.
NONMATCH_FUNC void SailJetRaceProgressMarkerHUD__Create(BOOL isRival, BOOL isRival2)
{
#ifdef NON_MATCHING
    UNUSED(SailManager__GetWork());

    StageTask *work = CreateStageTaskSimpleEx(SAILHUD_TASK_PRIORITY, TASK_GROUP(1));

    u16 anim   = isRival ? 2 : 0;
    work->flag = (work->flag | STAGE_TASK_FLAG_NO_VRAM_A) & ~STAGE_TASK_FLAG_NO_VRAM_B;

    if (isRival2)
        work->userFlag |= 1;

    OBS_DATA_WORK *file          = GetObjectFileWork(OBJDATAWORK_69);
    NNSiFndArchiveHeader *bundle = SailManager__GetArchive();
    u16 size                     = Sprite__GetSpriteSize2FromAnim(GetObjectDataWork(OBJDATAWORK_69)->fileData, anim);
    ObjObjectAction2dBACLoad(work, NULL, "sb_fix_vsj_up.bac", file, bundle, size);

    if (isRival)
        ObjActionAllocSpritePalette(work, anim, 0x803);
    else
        ObjActionAllocSpritePalette(work, anim, 0x802);

    StageTask__SetAnimation(work, anim);
    StageTask__SetAnimatorPriority(work, 1);
    StageTask__SetAnimatorOAMOrder(work, 0);

    work->position.x = SAILJETRACE_BAR_LEFT;
    work->position.y = FLOAT_TO_FX32(157.0);

    SailJetRaceProgressIconHUD__Create(work, isRival, isRival2);
    SailJetRaceProgressMarkerHUD_SetupObject(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #8
	mov r7, r0
	mov r6, r1
	bl SailManager__GetWork
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r4, r0
	ldr r0, [r4, #0x18]
	cmp r7, #0
	orr r0, r0, #0x400000
	bic r0, r0, #0x800000
	movne r5, #2
	moveq r5, #0
	str r0, [r4, #0x18]
	cmp r6, #0
	ldrne r0, [r4, #0x24]
	orrne r0, r0, #1
	strne r0, [r4, #0x24]
	mov r0, #0x45
	bl GetObjectFileWork
	mov r9, r0
	bl SailManager__GetArchive
	mov r8, r0
	mov r0, #0x45
	bl GetObjectFileWork
	ldr r0, [r0, #0]
	mov r1, r5
	bl Sprite__GetSpriteSize2FromAnim
	str r8, [sp]
	str r0, [sp, #4]
	ldr r2, =aSbFixVsjUpBac
	mov r3, r9
	mov r0, r4
	mov r1, #0
	bl ObjObjectAction2dBACLoad
	cmp r7, #0
	beq _0218839C
	ldr r2, =0x00000803
	mov r0, r4
	mov r1, r5
	bl ObjActionAllocSpritePalette
	b _021883AC
_0218839C:
	ldr r2, =0x00000802
	mov r0, r4
	mov r1, r5
	bl ObjActionAllocSpritePalette
_021883AC:
	mov r0, r4
	mov r1, r5
	bl StageTask__SetAnimation
	mov r0, r4
	mov r1, #1
	bl StageTask__SetAnimatorPriority
	mov r0, r4
	mov r1, #0
	bl StageTask__SetAnimatorOAMOrder
	mov r1, #0x18000
	mov r0, r4
	str r1, [r4, #0x44]
	mov r1, #0x9d000
	str r1, [r4, #0x48]
	mov r1, r7
	mov r2, r6
	bl SailJetRaceProgressIconHUD__Create
	mov r0, r4
	bl SailJetRaceProgressMarkerHUD_SetupObject
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Makes the head of the racer that hangs over an arrow of the progress bar.
NONMATCH_FUNC void SailJetRaceProgressIconHUD__Create(StageTask *marker, BOOL isRival, BOOL isRival2)
{
#ifdef NON_MATCHING
    UNUSED(SailManager__GetWork());

    StageTask *work = CreateStageTaskSimpleEx(SAILHUD_TASK_PRIORITY, TASK_GROUP(1));

    u16 anim   = isRival ? 3 : 1;
    work->flag = (work->flag | STAGE_TASK_FLAG_NO_VRAM_A) & ~STAGE_TASK_FLAG_NO_VRAM_B;

    if (isRival2)
        work->userFlag |= 1;

    OBS_DATA_WORK *file          = GetObjectFileWork(OBJDATAWORK_69);
    NNSiFndArchiveHeader *bundle = SailManager__GetArchive();
    u16 size                     = Sprite__GetSpriteSize2FromAnim(GetObjectDataWork(OBJDATAWORK_69)->fileData, anim);
    ObjObjectAction2dBACLoad(work, NULL, "sb_fix_vsj_up.bac", file, bundle, size);

    if (isRival)
        ObjActionAllocSpritePalette(work, anim, 0x803);
    else
        ObjActionAllocSpritePalette(work, anim, 0x802);

    StageTask__SetAnimation(work, anim);
    StageTask__SetAnimatorPriority(work, 1);
    StageTask__SetAnimatorOAMOrder(work, 0);
    work->obj_2d->ani.work.flags |= ANIMATOR_FLAG_ENABLE_SCALE;

    StageTask__SetParent(work, marker, STAGE_TASK_FLAG_IS_CHILD_OBJ);

    work->parentOffset.y = -FLOAT_TO_FX32(15.0);
    if (isRival)
        work->parentOffset.y = -FLOAT_TO_FX32(20.0);

    SailJetRaceProgressIconHUD_SetupObject(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #8
	mov r8, r0
	mov r7, r1
	mov r6, r2
	bl SailManager__GetWork
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r4, r0
	ldr r0, [r4, #0x18]
	cmp r7, #0
	orr r0, r0, #0x400000
	bic r0, r0, #0x800000
	movne r5, #3
	moveq r5, #1
	str r0, [r4, #0x18]
	cmp r6, #0
	ldrne r0, [r4, #0x24]
	orrne r0, r0, #1
	strne r0, [r4, #0x24]
	mov r0, #0x45
	bl GetObjectFileWork
	mov r9, r0
	bl SailManager__GetArchive
	mov r6, r0
	mov r0, #0x45
	bl GetObjectFileWork
	ldr r0, [r0, #0]
	mov r1, r5
	bl Sprite__GetSpriteSize2FromAnim
	str r6, [sp]
	str r0, [sp, #4]
	ldr r2, =aSbFixVsjUpBac
	mov r3, r9
	mov r0, r4
	mov r1, #0
	bl ObjObjectAction2dBACLoad
	cmp r7, #0
	beq _021884C4
	ldr r2, =0x00000803
	mov r0, r4
	mov r1, r5
	bl ObjActionAllocSpritePalette
	b _021884D4
_021884C4:
	ldr r2, =0x00000802
	mov r0, r4
	mov r1, r5
	bl ObjActionAllocSpritePalette
_021884D4:
	mov r0, r4
	mov r1, r5
	bl StageTask__SetAnimation
	mov r0, r4
	mov r1, #1
	bl StageTask__SetAnimatorPriority
	mov r0, r4
	mov r1, #0
	bl StageTask__SetAnimatorOAMOrder
	ldr r5, [r4, #0x128]
	mov r0, r4
	ldr r3, [r5, #0x3c]
	mov r1, r8
	orr r3, r3, #0x200
	mov r2, #0x400
	str r3, [r5, #0x3c]
	bl StageTask__SetParent
	mov r0, #0xf000
	rsb r0, r0, #0
	str r0, [r4, #0x6c]
	cmp r7, #0
	subne r0, r0, #0x5000
	strne r0, [r4, #0x6c]
	mov r0, r4
	bl SailJetRaceProgressIconHUD_SetupObject
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Makes the warning that shows where the rival comes from behind with a boost.
NONMATCH_FUNC void SailJetRaceOpponentWarningHUD__Create(StageTask *player)
{
#ifdef NON_MATCHING
    if ((SailManager__GetWork()->flags & (SAILMANAGER_FLAG_1 | SAILMANAGER_FLAG_2 | SAILMANAGER_FLAG_8)) != 0)
        return;

    StageTask *work = CreateStageTaskSimpleEx(SAILHUD_TASK_PRIORITY, TASK_GROUP(1));

    OBS_DATA_WORK *file          = GetObjectFileWork(OBJDATAWORK_70);
    NNSiFndArchiveHeader *bundle = SailManager__GetArchive();
    u16 size                     = Sprite__GetSpriteSize2FromAnim(GetObjectDataWork(OBJDATAWORK_70)->fileData, 6);
    ObjObjectAction2dBACLoad(work, NULL, "sb_fix_vsj_under.bac", file, bundle, size);

    ObjActionAllocSpritePalette(work, 6, 0x419);
    StageTask__SetAnimation(work, 6);
    StageTask__SetAnimatorPriority(work, 0);
    StageTask__SetAnimatorOAMOrder(work, 0);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING | DISPLAY_FLAG_DISABLE_DRAW;

    StageTask__SetParent(work, player, 0);
    SailJetRaceOpponentWarningHUD_SetupObject(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r7, r0
	bl SailManager__GetWork
	ldr r0, [r0, #0x24]
	tst r0, #0xb
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r6, r0
	mov r0, #0x46
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	mov r4, r0
	mov r0, #0x46
	bl GetObjectFileWork
	ldr r0, [r0, #0]
	mov r1, #6
	bl Sprite__GetSpriteSize2FromAnim
	str r4, [sp]
	str r0, [sp, #4]
	ldr r2, =aSbFixVsjUnderB
	mov r3, r5
	mov r0, r6
	mov r1, #0
	bl ObjObjectAction2dBACLoad
	ldr r2, =0x00000419
	mov r0, r6
	mov r1, #6
	bl ObjActionAllocSpritePalette
	mov r0, r6
	mov r1, #6
	bl StageTask__SetAnimation
	mov r0, r6
	mov r1, #0
	bl StageTask__SetAnimatorPriority
	mov r0, r6
	mov r1, #0
	bl StageTask__SetAnimatorOAMOrder
	ldr r2, [r6, #0x20]
	mov r1, r7
	orr r2, r2, #0x24
	str r2, [r6, #0x20]
	mov r0, r6
	mov r2, #0
	bl StageTask__SetParent
	mov r0, r6
	bl SailJetRaceOpponentWarningHUD_SetupObject
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes the words that slide in when a checkpoint or the finish is passed.
NONMATCH_FUNC void SailJetRaceCheckpointTextHUD__Create(BOOL isFinish)
{
#ifdef NON_MATCHING
    if ((SailManager__GetWork()->flags & (SAILMANAGER_FLAG_1 | SAILMANAGER_FLAG_2 | SAILMANAGER_FLAG_8)) != 0)
        return;

    if (SailManager__GetShipType() == SHIP_BOAT)
        return;

    if (SailManager__GetShipType() == SHIP_SUBMARINE)
        return;

    StageTask *work = CreateStageTaskSimpleEx(SAILHUD_TASK_PRIORITY, TASK_GROUP(1));

    OBS_DATA_WORK *file          = GetObjectFileWork(OBJDATAWORK_70);
    NNSiFndArchiveHeader *bundle = SailManager__GetArchive();
    u16 size                     = Sprite__GetSpriteSize2FromAnim(GetObjectDataWork(OBJDATAWORK_70)->fileData, 0);
    ObjObjectAction2dBACLoad(work, NULL, "sb_fix_vsj_under.bac", file, bundle, size);

    ObjActionAllocSpritePalette(work, 0, 0x409);

    if (!isFinish)
        StageTask__SetAnimation(work, 0);
    else
        StageTask__SetAnimation(work, 1);

    StageTask__SetAnimatorPriority(work, 0);
    StageTask__SetAnimatorOAMOrder(work, 0);
    work->position.x = SAILJETRACE_TEXT_OUT;
    SailJetRaceCheckpointTextHUD_SetupObject(work);

    SailAudio__PlaySpatialSequence(NULL, SND_SAIL_SEQARC_ARC_VOYAGE_SE_SEQ_SE_BULLET_ERROR, NULL);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r7, r0
	bl SailManager__GetWork
	ldr r0, [r0, #0x24]
	tst r0, #0xb
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	bl SailManager__GetShipType
	cmp r0, #1
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	bl SailManager__GetShipType
	cmp r0, #3
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r6, r0
	mov r0, #0x46
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	mov r4, r0
	mov r0, #0x46
	bl GetObjectFileWork
	ldr r0, [r0, #0]
	mov r1, #0
	bl Sprite__GetSpriteSize2FromAnim
	str r4, [sp]
	str r0, [sp, #4]
	ldr r2, =aSbFixVsjUnderB
	mov r3, r5
	mov r0, r6
	mov r1, #0
	bl ObjObjectAction2dBACLoad
	ldr r2, =0x00000409
	mov r0, r6
	mov r1, #0
	bl ObjActionAllocSpritePalette
	cmp r7, #0
	mov r0, r6
	bne _021886EC
	mov r1, #0
	bl StageTask__SetAnimation
	b _021886F4
_021886EC:
	mov r1, #1
	bl StageTask__SetAnimation
_021886F4:
	mov r0, r6
	mov r1, #0
	bl StageTask__SetAnimatorPriority
	mov r0, r6
	mov r1, #0
	bl StageTask__SetAnimatorOAMOrder
	mov r1, #0x50000
	mov r0, r6
	str r1, [r6, #0x44]
	bl SailJetRaceCheckpointTextHUD_SetupObject
	mov r0, #0
	mov r2, r0
	mov r1, #0x22
	bl SailAudio__PlaySpatialSequence
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Makes a racer's time at a checkpoint, which slides in under its words.
NONMATCH_FUNC void SailJetRaceCheckpointIconHUD__Create(s32 time, BOOL place, BOOL isRival, s32 timer)
{
#ifdef NON_MATCHING
    if ((SailManager__GetWork()->flags & (SAILMANAGER_FLAG_1 | SAILMANAGER_FLAG_2)) != 0)
        return;

    if (SailManager__GetShipType() == SHIP_BOAT)
        return;

    if (SailManager__GetShipType() == SHIP_SUBMARINE)
        return;

    StageTask *work                  = CreateStageTaskSimpleEx(SAILHUD_TASK_PRIORITY, TASK_GROUP(1));
    SailJetRaceCheckpointHUD *worker = StageTask__AllocateWorker(work, sizeof(SailJetRaceCheckpointHUD));

    OBS_DATA_WORK *file          = GetObjectFileWork(OBJDATAWORK_70);
    NNSiFndArchiveHeader *bundle = SailManager__GetArchive();
    u16 size                     = Sprite__GetSpriteSize2FromAnim(GetObjectDataWork(OBJDATAWORK_70)->fileData, 2);
    ObjObjectAction2dBACLoad(work, NULL, "sb_fix_vsj_under.bac", file, bundle, size);

    ObjActionAllocSpritePalette(work, 2, 0x409);

    GXRgb *palette;
    if (!isRival)
    {
        StageTask__SetAnimation(work, 2);
        palette = ObjDrawGetPaletteForID(0x40A);
    }
    else
    {
        StageTask__SetAnimation(work, 3);
        palette = ObjDrawGetPaletteForID(0x40B);
    }

    StageTask__SetAnimatorPriority(work, 0);
    StageTask__SetAnimatorOAMOrder(work, 0);

    if (palette != NULL)
        MIi_CpuCopy16(palette, worker->palette, sizeof(worker->palette));

    work->position.x = SAILJETRACE_TEXT_OUT;

    if (!place && isRival)
        work->position.y = -FLOAT_TO_FX32(9.0);

    if (place && !isRival)
        work->position.y = FLOAT_TO_FX32(9.0);

    GetSailUnknownValue((s32 *)&work->userWork, time);
    work->userTimer = timer;

    SailJetRaceCheckpointIconHUD_SetupObject(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #8
	mov r10, r0
	mov r9, r1
	mov r8, r2
	mov r7, r3
	bl SailManager__GetWork
	ldr r0, [r0, #0x24]
	tst r0, #3
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	bl SailManager__GetShipType
	cmp r0, #1
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	bl SailManager__GetShipType
	cmp r0, #3
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, =0x00001010
	mov r1, #1
	bl CreateStageTaskEx_
	mov r1, #0x40
	mov r5, r0
	bl StageTask__AllocateWorker
	mov r6, r0
	mov r0, #0x46
	bl GetObjectFileWork
	mov r11, r0
	bl SailManager__GetArchive
	mov r4, r0
	mov r0, #0x46
	bl GetObjectFileWork
	ldr r0, [r0, #0]
	mov r1, #2
	bl Sprite__GetSpriteSize2FromAnim
	str r4, [sp]
	str r0, [sp, #4]
	ldr r2, =aSbFixVsjUnderB
	mov r3, r11
	mov r0, r5
	mov r1, #0
	bl ObjObjectAction2dBACLoad
	ldr r2, =0x00000409
	mov r0, r5
	mov r1, #2
	bl ObjActionAllocSpritePalette
	cmp r8, #0
	mov r0, r5
	bne _0218881C
	mov r1, #2
	bl StageTask__SetAnimation
	ldr r0, =0x0000040A
	bl ObjDrawGetPaletteForID
	b _0218882C
_0218881C:
	mov r1, #3
	bl StageTask__SetAnimation
	ldr r0, =0x0000040B
	bl ObjDrawGetPaletteForID
_0218882C:
	mov r4, r0
	mov r0, r5
	mov r1, #0
	bl StageTask__SetAnimatorPriority
	mov r0, r5
	mov r1, #0
	bl StageTask__SetAnimatorOAMOrder
	cmp r4, #0
	beq _02188860
	mov r0, r4
	mov r1, r6
	mov r2, #0x20
	bl MIi_CpuCopy16
_02188860:
	mov r0, #0x50000
	str r0, [r5, #0x44]
	cmp r9, #0
	bne _0218887C
	cmp r8, #0
	subne r0, r0, #0x59000
	strne r0, [r5, #0x48]
_0218887C:
	cmp r9, #0
	beq _02188890
	cmp r8, #0
	moveq r0, #0x9000
	streq r0, [r5, #0x48]
_02188890:
	mov r1, r10
	add r0, r5, #0x28
	bl GetSailUnknownValue
	mov r0, r5
	str r7, [r5, #0x2c]
	bl SailJetRaceCheckpointIconHUD_SetupObject
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Releases the challenge's files, sprite VRAM and palettes.
NONMATCH_FUNC void SailChallengeHUD_Destructor(Task *task)
{
#ifdef NON_MATCHING
    SailManager *manager   = SailManager__GetWork();
    SailChallengeHUD *work = TaskGetWork(task, SailChallengeHUD);

    ObjDataRelease(GetObjectFileWork(OBJDATAWORK_68));
    ObjDataRelease(GetObjectFileWork(OBJDATAWORK_69));

    if (manager->isRivalRace || manager->missionType == 2)
        ObjDataRelease(GetObjectFileWork(OBJDATAWORK_70));

    if (manager->isRivalRace)
        ObjDataRelease(GetObjectFileWork(OBJDATAWORK_71));

    if (manager->isRivalRace)
        ObjDataRelease(GetObjectFileWork(OBJDATAWORK_71));

    if ((manager->flags & SAILMANAGER_FLAG_200000) != 0)
        ObjDataRelease(GetObjectFileWork(OBJDATAWORK_72));

    for (u16 i = 0; i < SAILJETRACEHUD_EMERALD_COUNT; i++)
    {
        AnimatorSprite *animator = &work->aniEmeralds[i];

        if (animator->vramPixels != NULL)
            VRAMSystem__FreeSpriteVram(TRUE, animator->vramPixels);
        animator->vramPixels = NULL;
        ObjDrawReleaseSpritePalette(animator->cParam.palette + 16);
    }

    if (work->aniPrize.vramPixels != NULL)
        VRAMSystem__FreeSpriteVram(TRUE, work->aniPrize.vramPixels);
    work->aniPrize.vramPixels = NULL;
    ObjDrawReleaseSpritePalette(work->aniPrize.cParam.palette + 16);

    if (work->aniGauge.vramPixels != NULL)
        VRAMSystem__FreeSpriteVram(TRUE, work->aniGauge.vramPixels);
    ObjDrawReleaseSpritePalette(work->aniGauge.cParam.palette + 16);

    if (work->aniRivalFrame.vramPixels != NULL)
        VRAMSystem__FreeSpriteVram(FALSE, work->aniRivalFrame.vramPixels);
    ObjDrawReleaseSpritePalette(work->aniRivalFrame.cParam.palette);

    if (work->aniPlace.vramPixels != NULL)
        VRAMSystem__FreeSpriteVram(FALSE, work->aniPlace.vramPixels);
    ObjDrawReleaseSpritePalette(work->aniPlace.cParam.palette);

    if (work->aniExtra.vramPixels != NULL)
        VRAMSystem__FreeSpriteVram(TRUE, work->aniExtra.vramPixels);
    ObjDrawReleaseSpritePalette(work->aniExtra.cParam.palette);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	mov r5, r0
	bl SailManager__GetWork
	mov r4, r0
	mov r0, r5
	bl GetTaskWork_
	mov r7, r0
	mov r0, #0x44
	bl GetObjectFileWork
	bl ObjDataRelease
	mov r0, #0x45
	bl GetObjectFileWork
	bl ObjDataRelease
	ldr r0, [r4, #0xc]
	cmp r0, #0
	bne _02188910
	ldrh r0, [r4, #0x12]
	cmp r0, #2
	bne _0218891C
_02188910:
	mov r0, #0x46
	bl GetObjectFileWork
	bl ObjDataRelease
_0218891C:
	ldr r0, [r4, #0xc]
	cmp r0, #0
	beq _02188934
	mov r0, #0x47
	bl GetObjectFileWork
	bl ObjDataRelease
_02188934:
	ldr r0, [r4, #0xc]
	cmp r0, #0
	beq _0218894C
	mov r0, #0x47
	bl GetObjectFileWork
	bl ObjDataRelease
_0218894C:
	ldr r0, [r4, #0x24]
	tst r0, #0x200000
	beq _02188964
	mov r0, #0x48
	bl GetObjectFileWork
	bl ObjDataRelease
_02188964:
	mov r8, #0
	add r6, r7, #0x22c
	mov r5, #1
	mov r4, r8
	mov r9, #0x64
_02188978:
	mla r10, r8, r9, r6
	ldr r1, [r10, #0x44]
	cmp r1, #0
	beq _02188990
	mov r0, r5
	bl VRAMSystem__FreeSpriteVram
_02188990:
	str r4, [r10, #0x44]
	ldrh r0, [r10, #0x50]
	add r0, r0, #0x10
	and r0, r0, #0xff
	bl ObjDrawReleaseSpritePalette
	add r0, r8, #1
	mov r0, r0, lsl #0x10
	mov r8, r0, lsr #0x10
	cmp r8, #7
	blo _02188978
	add r0, r7, #0xe8
	add r4, r0, #0x400
	ldr r1, [r4, #0x44]
	cmp r1, #0
	beq _021889D4
	mov r0, #1
	bl VRAMSystem__FreeSpriteVram
_021889D4:
	mov r0, #0
	str r0, [r4, #0x44]
	ldrh r0, [r4, #0x50]
	add r0, r0, #0x10
	and r0, r0, #0xff
	bl ObjDrawReleaseSpritePalette
	add r0, r7, #0x14c
	add r4, r0, #0x400
	ldr r1, [r4, #0x44]
	cmp r1, #0
	beq _02188A08
	mov r0, #1
	bl VRAMSystem__FreeSpriteVram
_02188A08:
	ldrh r0, [r4, #0x50]
	add r0, r0, #0x10
	and r0, r0, #0xff
	bl ObjDrawReleaseSpritePalette
	add r4, r7, #0x5b0
	ldr r1, [r4, #0x44]
	cmp r1, #0
	beq _02188A30
	mov r0, #0
	bl VRAMSystem__FreeSpriteVram
_02188A30:
	ldrh r0, [r4, #0x50]
	and r0, r0, #0xff
	bl ObjDrawReleaseSpritePalette
	add r0, r7, #0x214
	add r4, r0, #0x400
	ldr r1, [r4, #0x44]
	cmp r1, #0
	beq _02188A58
	mov r0, #0
	bl VRAMSystem__FreeSpriteVram
_02188A58:
	ldrh r0, [r4, #0x50]
	and r0, r0, #0xff
	bl ObjDrawReleaseSpritePalette
	add r0, r7, #0x278
	add r4, r0, #0x400
	ldr r1, [r4, #0x44]
	cmp r1, #0
	beq _02188A80
	mov r0, #1
	bl VRAMSystem__FreeSpriteVram
_02188A80:
	ldrh r0, [r4, #0x50]
	and r0, r0, #0xff
	bl ObjDrawReleaseSpritePalette
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Each frame: flashes the emeralds, follows the player's place and draws the panels, which slide in and out.
NONMATCH_FUNC void SailChallengeHUD_Main(void)
{
#ifdef NON_MATCHING
    SailChallengeHUD *work = TaskGetWorkCurrent(SailChallengeHUD);
    SailManager *manager   = SailManager__GetWork();

    if (manager->isRivalRace)
    {
        // the prize's colours go to and fro between two palettes
        u16 tint = (work->timer & 0x40) != 0 ? (work->timer & 0x3F) << 6 : (0x40 - (work->timer & 0x3F)) << 6;
        ObjDraw__ChangeColors(work->paletteBlend, work->palette1, work->palette2, SAILJETRACEHUD_COLOR_COUNT, tint);
        u16 row = work->aniPrize.cParam.palette + 16;
        QueueUncompressedPalette(work->paletteBlend, SAILJETRACEHUD_COLOR_COUNT, PALETTE_MODE_SPRITE, (size_t)ObjDraw__GetHWPaletteRow(row));

        if ((work->timer & 0x80) != 0)
        {
            // one emerald after another is lit, and put out two later
            u16 lit = work->timer & 0x7F;

            for (u16 i = 0; i < SAILJETRACEHUD_EMERALD_COUNT; i++)
            {
                if (lit == i)
                {
                    ObjDraw__TintColorArray(work->emeraldDark[i], work->emeraldLight[i], 10, 10, 10, SAILJETRACEHUD_COLOR_COUNT);
                    u16 lightRow = work->aniEmeralds[i].cParam.palette + 16;
                    QueueUncompressedPalette(work->emeraldDark[i], SAILJETRACEHUD_COLOR_COUNT, PALETTE_MODE_SPRITE, (size_t)ObjDraw__GetHWPaletteRow(lightRow));
                }
                else if (lit == i + 2)
                {
                    u16 darkRow = work->aniEmeralds[i].cParam.palette + 16;
                    QueueUncompressedPalette(work->emeraldLight[i], SAILJETRACEHUD_COLOR_COUNT, PALETTE_MODE_SPRITE, (size_t)ObjDraw__GetHWPaletteRow(darkRow));
                }
            }
        }

        switch (work->aniPlace.animID)
        {
            case 4:
                if (manager->raceRank != 0)
                {
                    AnimatorSprite__SetAnimation(&work->aniPlace, 7);
                    work->aniPlace.animAdvance = FLOAT_TO_FX32(2.0);
                }
                break;

            case 5:
                if (manager->raceRank == 0)
                {
                    AnimatorSprite__SetAnimation(&work->aniPlace, 8);
                    work->aniPlace.animAdvance = FLOAT_TO_FX32(2.0);
                }
                break;

            case 7:
                if ((work->aniPlace.flags & ANIMATOR_FLAG_DID_FINISH) != 0)
                    AnimatorSprite__SetAnimation(&work->aniPlace, 5);
                break;

            case 8:
                if ((work->aniPlace.flags & ANIMATOR_FLAG_DID_FINISH) != 0)
                    AnimatorSprite__SetAnimation(&work->aniPlace, 4);
                break;
        }
    }

    if ((manager->flags & SAILMANAGER_FLAG_1) == 0)
    {
        if ((work->flags & SAILCHALLENGEHUD_FLAG_SLIDE_IN) != 0)
        {
            work->slide = ObjShiftSet(work->slide, 0, 2, 0, 0x400);
            if (work->slide == 0)
                work->flags &= ~SAILCHALLENGEHUD_FLAG_SLIDE_IN;
        }
    }
    else if ((manager->flags & SAILMANAGER_FLAG_2) != 0)
    {
        work->slide = ObjShiftSet(work->slide, SAILCHALLENGEHUD_HIDDEN, 2, 0, 0x400);
    }

    AnimatorSprite__ProcessAnimationFast(&work->aniGauge);
    AnimatorSprite__DrawFrame(&work->aniGauge);

    if (manager->isRivalRace)
    {
        AnimatorSprite__ProcessAnimationFast(&work->aniPrize);
        AnimatorSprite__DrawFrame(&work->aniPrize);

        work->aniPlace.pos.x = -work->slide >> FX32_SHIFT;
        AnimatorSprite__ProcessAnimationFast(&work->aniPlace);
        AnimatorSprite__DrawFrame(&work->aniPlace);

        work->aniRivalFrame.pos.x = -work->slide >> FX32_SHIFT;
        AnimatorSprite__ProcessAnimationFast(&work->aniRivalFrame);
        AnimatorSprite__DrawFrame(&work->aniRivalFrame);

        for (u16 i = 0; i < SAILJETRACEHUD_EMERALD_COUNT; i++)
        {
            if (SaveGame__HasChaosEmerald(&saveGame.chart, i))
            {
                AnimatorSprite__ProcessAnimationFast(&work->aniEmeralds[i]);
                AnimatorSprite__DrawFrame(&work->aniEmeralds[i]);
            }
        }
    }

    if ((manager->flags & SAILMANAGER_FLAG_200000) != 0)
    {
        AnimatorSprite__ProcessAnimationFast(&work->aniExtra);
        AnimatorSprite__DrawFrame(&work->aniExtra);
    }

    work->timer++;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #8
	bl GetCurrentTaskWork_
	mov r6, r0
	bl SailManager__GetWork
	mov r7, r0
	ldr r0, [r7, #0xc]
	cmp r0, #0
	beq _02188CAC
	ldr r0, [r6, #0]
	tst r0, #0x40
	andeq r0, r0, #0x3f
	rsbeq r0, r0, #0x40
	moveq r0, r0, lsl #0x16
	beq _02188AD8
	mov r0, r0, lsl #0x1a
	mov r0, r0, lsr #0x14
	mov r0, r0, lsl #0x10
_02188AD8:
	mov r4, r0, lsr #0x10
	add r0, r6, #0x46
	add r1, r6, #6
	add r2, r6, #0x26
	mov r3, #0x10
	str r4, [sp]
	bl ObjDraw__ChangeColors
	add r0, r6, #0x500
	ldrh r0, [r0, #0x38]
	add r0, r0, #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bl ObjDraw__GetHWPaletteRow
	mov r3, r0
	add r0, r6, #0x46
	mov r1, #0x10
	mov r2, #0
	bl QueueUncompressedPalette
	ldr r0, [r6, #0]
	tst r0, #0x80
	beq _02188BF4
	and r9, r0, #0x7f
	add r0, r6, #0x46
	mov r8, #0
	add r4, r0, #0x100
	add r5, r6, #0x66
	mov r10, #0x10
	mov r11, #0x64
_02188B48:
	cmp r9, r8
	bne _02188BA0
	mov r0, #0xa
	mov r2, #0xa
	stmia sp, {r0, r10}
	add r0, r5, r8, lsl #5
	add r1, r4, r8, lsl #5
	mov r3, r2
	bl ObjDraw__TintColorArray
	mla r0, r8, r11, r6
	add r0, r0, #0x200
	ldrh r0, [r0, #0x7c]
	add r0, r0, #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bl ObjDraw__GetHWPaletteRow
	mov r3, r0
	add r0, r5, r8, lsl #5
	mov r1, #0x10
	mov r2, #0
	bl QueueUncompressedPalette
	b _02188BE0
_02188BA0:
	add r0, r8, #2
	cmp r9, r0
	bne _02188BE0
	mov r0, #0x64
	mla r0, r8, r0, r6
	add r0, r0, #0x200
	ldrh r0, [r0, #0x7c]
	add r0, r0, #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bl ObjDraw__GetHWPaletteRow
	mov r3, r0
	add r0, r4, r8, lsl #5
	mov r1, #0x10
	mov r2, #0
	bl QueueUncompressedPalette
_02188BE0:
	add r0, r8, #1
	mov r0, r0, lsl #0x10
	mov r8, r0, lsr #0x10
	cmp r8, #7
	blo _02188B48
_02188BF4:
	add r0, r6, #0x214
	add r4, r0, #0x400
	ldrh r0, [r4, #0xc]
	cmp r0, #8
	addls pc, pc, r0, lsl #2
	b _02188CAC
_02188C0C:
	b _02188CAC
	b _02188CAC
	b _02188CAC
	b _02188CAC
	b _02188C30
	b _02188C54
	b _02188CAC
	b _02188C78
	b _02188C94
_02188C30:
	ldrh r0, [r7, #0x28]
	cmp r0, #0
	beq _02188CAC
	mov r0, r4
	mov r1, #7
	bl AnimatorSprite__SetAnimation
	mov r0, #0x2000
	str r0, [r4, #0x38]
	b _02188CAC
_02188C54:
	ldrh r0, [r7, #0x28]
	cmp r0, #0
	bne _02188CAC
	mov r0, r4
	mov r1, #8
	bl AnimatorSprite__SetAnimation
	mov r0, #0x2000
	str r0, [r4, #0x38]
	b _02188CAC
_02188C78:
	ldr r0, [r4, #0x3c]
	tst r0, #0x40000000
	beq _02188CAC
	mov r0, r4
	mov r1, #5
	bl AnimatorSprite__SetAnimation
	b _02188CAC
_02188C94:
	ldr r0, [r4, #0x3c]
	tst r0, #0x40000000
	beq _02188CAC
	mov r0, r4
	mov r1, #4
	bl AnimatorSprite__SetAnimation
_02188CAC:
	ldr r0, [r7, #0x24]
	tst r0, #1
	bne _02188CFC
	ldrh r0, [r6, #4]
	tst r0, #1
	beq _02188D24
	mov r0, #0x400
	str r0, [sp]
	mov r1, #0
	ldr r0, [r6, #0x228]
	mov r3, r1
	mov r2, #2
	bl ObjShiftSet
	str r0, [r6, #0x228]
	cmp r0, #0
	bne _02188D24
	ldrh r0, [r6, #4]
	bic r0, r0, #1
	strh r0, [r6, #4]
	b _02188D24
_02188CFC:
	tst r0, #2
	beq _02188D24
	mov r0, #0x400
	str r0, [sp]
	ldr r0, [r6, #0x228]
	mov r1, #0x23000
	mov r2, #2
	mov r3, #0
	bl ObjShiftSet
	str r0, [r6, #0x228]
_02188D24:
	add r4, r6, #0x14c
	mov r1, #0
	mov r2, r1
	add r0, r4, #0x400
	bl AnimatorSprite__ProcessAnimation
	add r0, r4, #0x400
	bl AnimatorSprite__DrawFrame
	ldr r0, [r7, #0xc]
	cmp r0, #0
	beq _02188E1C
	add r4, r6, #0xe8
	mov r1, #0
	mov r2, r1
	add r0, r4, #0x400
	bl AnimatorSprite__ProcessAnimation
	add r0, r4, #0x400
	bl AnimatorSprite__DrawFrame
	add r0, r6, #0x214
	ldr r1, [r6, #0x228]
	add r4, r0, #0x400
	rsb r0, r1, #0
	mov r3, r0, asr #0xc
	mov r1, #0
	mov r0, r4
	mov r2, r1
	strh r3, [r4, #8]
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	ldr r1, [r6, #0x228]
	add r4, r6, #0x5b0
	rsb r1, r1, #0
	mov r1, r1, asr #0xc
	strh r1, [r4, #8]
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	mov r10, #0
	ldr r9, =saveGame+0x000001D0
	add r8, r6, #0x22c
	mov r11, r10
	mov r4, #0x64
_02188DD8:
	mov r0, r9
	and r1, r10, #0xff
	bl SaveGame__HasChaosEmerald
	cmp r0, #0
	beq _02188E08
	mul r5, r10, r4
	mov r1, r11
	mov r2, r11
	add r0, r8, r5
	bl AnimatorSprite__ProcessAnimation
	add r0, r8, r5
	bl AnimatorSprite__DrawFrame
_02188E08:
	add r0, r10, #1
	mov r0, r0, lsl #0x10
	mov r10, r0, lsr #0x10
	cmp r10, #7
	blo _02188DD8
_02188E1C:
	ldr r0, [r7, #0x24]
	tst r0, #0x200000
	beq _02188E44
	add r4, r6, #0x278
	mov r1, #0
	mov r2, r1
	add r0, r4, #0x400
	bl AnimatorSprite__ProcessAnimation
	add r0, r4, #0x400
	bl AnimatorSprite__DrawFrame
_02188E44:
	ldr r0, [r6, #0]
	add r0, r0, #1
	str r0, [r6]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Puts the top screen's backgrounds for the challenge and the game's language.
NONMATCH_FUNC void SailChallengeHUD_LoadBackgrounds(SailChallengeHUD *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();
    u16 file             = 0;

    u8 language = GetGameLanguage();
    if (language > OS_LANGUAGE_SPANISH)
        language = OS_LANGUAGE_SPANISH;

    if (manager->isRivalRace)
        file = language + 1;

    Background background;
    void *data = ReadFileFromBundle("bb/sb.bb", file, BINARYBUNDLE_AUTO_ALLOC_HEAD);
    u16 width  = GetBackgroundWidth(data);
    u16 height = GetBackgroundHeight(data);
    InitBackground(&background, data, (BackgroundFlags)0x38, TRUE, BACKGROUND_3, width, height);
    DrawBackground(&background);
    HeapFree(HEAP_USER, data);

    if ((manager->flags & SAILMANAGER_FLAG_FREEZE_DAYTIME_TIMER) == 0 && manager->missionType == 0)
        return;

    if (manager->missionType == 2 || manager->missionType == 3)
        file = 19 + language;
    else if ((manager->flags & SAILMANAGER_FLAG_FREEZE_DAYTIME_TIMER) != 0)
        file = 7 + language;
    else
        file = 13 + language;

    data   = ReadFileFromBundle("bb/sb.bb", file, BINARYBUNDLE_AUTO_ALLOC_HEAD);
    width  = GetBackgroundWidth(data);
    height = GetBackgroundHeight(data);
    InitBackground(&background, data, (BackgroundFlags)0x38, TRUE, BACKGROUND_2, width, height);
    DrawBackground(&background);
    HeapFree(HEAP_USER, data);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x54
	bl SailManager__GetWork
	mov r4, r0
	mov r6, #0
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	addls pc, pc, r0, lsl #2
	b _02188EA8
_02188E84:
	b _02188E9C
	b _02188E9C
	b _02188E9C
	b _02188E9C
	b _02188E9C
	b _02188E9C
_02188E9C:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	b _02188EAC
_02188EA8:
	mov r0, #1
_02188EAC:
	and r5, r0, #0xff
	cmp r5, #5
	ldr r0, [r4, #0xc]
	movhi r5, #5
	cmp r0, #0
	addne r0, r5, #1
	movne r0, r0, lsl #0x10
	movne r6, r0, lsr #0x10
	ldr r0, =aBbSbBb_0
	mov r1, r6
	mov r2, #0
	bl ReadFileFromBundle
	mov r7, r0
	bl GetBackgroundWidth
	mov r6, r0
	mov r0, r7
	bl GetBackgroundHeight
	mov r1, #3
	stmia sp, {r1, r6}
	str r0, [sp, #8]
	add r0, sp, #0xc
	mov r1, r7
	mov r2, #0x38
	mov r3, #1
	bl InitBackground
	add r0, sp, #0xc
	bl DrawBackground
	mov r0, r7
	bl _FreeHEAP_USER
	ldr r0, [r4, #0x24]
	ands r1, r0, #0x1000
	ldreqh r0, [r4, #0x12]
	cmpeq r0, #0
	addeq sp, sp, #0x54
	ldmeqia sp!, {r4, r5, r6, r7, pc}
	ldrh r0, [r4, #0x12]
	add r0, r0, #0xfe
	add r0, r0, #0xff00
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #1
	movls r0, #0x13
	bls _02188F64
	cmp r1, #0
	movne r0, #7
	moveq r0, #0xd
_02188F64:
	add r0, r0, r5
	mov r1, r0, lsl #0x10
	ldr r0, =aBbSbBb_0
	mov r1, r1, lsr #0x10
	mov r2, #0
	bl ReadFileFromBundle
	mov r5, r0
	bl GetBackgroundWidth
	mov r4, r0
	mov r0, r5
	bl GetBackgroundHeight
	mov r1, #2
	stmia sp, {r1, r4}
	str r0, [sp, #8]
	add r0, sp, #0xc
	mov r1, r5
	mov r2, #0x38
	mov r3, #1
	bl InitBackground
	add r0, sp, #0xc
	bl DrawBackground
	mov r0, r5
	bl _FreeHEAP_USER
	add sp, sp, #0x54
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Loads the challenge's sprites, their palettes and their places on the screens.
NONMATCH_FUNC void SailChallengeHUD_LoadSprites(SailChallengeHUD *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    OBS_DATA_WORK *upperFile = GetObjectFileWork(OBJDATAWORK_69);
    void *data               = ObjDataLoad(upperFile, "sb_fix_vsj_up.bac", SailManager__GetArchive());

    VRAMPixelKey vramPixels = VRAMSystem__AllocSpriteVram(TRUE, Sprite__GetSpriteSize2FromAnim(data, 4));
    AnimatorSprite__Init(&work->aniGauge, data, 4, ANIMATOR_FLAG_DISABLE_PALETTES, TRUE, PIXEL_MODE_SPRITE, vramPixels, PALETTE_MODE_SPRITE, VRAM_DB_OBJ_PLTT, SPRITE_PRIORITY_1,
                         SPRITE_ORDER_0);
    work->aniGauge.cParam.palette = ObjDrawAllocSpritePalette(data, 4, 0x804);
    work->aniGauge.pos.x          = 24;
    work->aniGauge.pos.y          = 157;

    if (manager->isRivalRace || manager->missionType == 2)
    {
        OBS_DATA_WORK *underFile = GetObjectFileWork(OBJDATAWORK_70);
        data                     = ObjDataLoad(underFile, "sb_fix_vsj_under.bac", SailManager__GetArchive());
    }

    if (manager->isRivalRace)
    {
        vramPixels = VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(data, 9));
        AnimatorSprite__Init(&work->aniRivalFrame, data, 9, ANIMATOR_FLAG_DISABLE_PALETTES, FALSE, PIXEL_MODE_SPRITE, vramPixels, PALETTE_MODE_SPRITE, VRAM_DB_OBJ_PLTT,
                             SPRITE_PRIORITY_1, SPRITE_ORDER_0);
        work->aniRivalFrame.cParam.palette = ObjDrawAllocSpritePalette(data, 9, 0x405);

        vramPixels = VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(data, 5));
        AnimatorSprite__Init(&work->aniPlace, data, 5, ANIMATOR_FLAG_DISABLE_PALETTES, FALSE, PIXEL_MODE_SPRITE, vramPixels, PALETTE_MODE_SPRITE, VRAM_DB_OBJ_PLTT,
                             SPRITE_PRIORITY_1, SPRITE_ORDER_0);
        work->aniPlace.cParam.palette = ObjDrawAllocSpritePalette(data, 5, 0x408);
    }

    if (manager->isRivalRace)
    {
        OBS_DATA_WORK *emeraldFile = GetObjectFileWork(OBJDATAWORK_71);
        void *emeralds             = ObjDataLoad(emeraldFile, "sb_fix_emerald.bac", SailManager__GetArchive());

        vramPixels = VRAMSystem__AllocSpriteVram(TRUE, Sprite__GetSpriteSize2FromAnim(emeralds, 14));
        AnimatorSprite__Init(&work->aniPrize, emeralds, 14, ANIMATOR_FLAG_DISABLE_PALETTES, TRUE, PIXEL_MODE_SPRITE, vramPixels, PALETTE_MODE_SPRITE, VRAM_DB_OBJ_PLTT,
                             SPRITE_PRIORITY_1, SPRITE_ORDER_0);
        work->aniPrize.cParam.palette = ObjDrawAllocSpritePalette(emeralds, 14, 0x801);
        work->aniPrize.pos.x          = 88;
        work->aniPrize.pos.y          = 94;

        MIi_CpuCopy16(ObjDrawGetPaletteForID(0x801), work->palette1, sizeof(work->palette1));
        ObjDraw__TintSprite(emeralds, manager->rivalRaceID + 15, work->aniPrize.cParam.palette, TRUE);
        MIi_CpuCopy16(ObjDrawGetPaletteForID(0x801), work->palette2, sizeof(work->palette2));

        for (u16 i = 0; i < SAILJETRACEHUD_EMERALD_COUNT; i++)
        {
            AnimatorSprite *animator = &work->aniEmeralds[i];

            vramPixels = VRAMSystem__AllocSpriteVram(TRUE, Sprite__GetSpriteSize2FromAnim(emeralds, i));
            AnimatorSprite__Init(animator, emeralds, i, ANIMATOR_FLAG_DISABLE_PALETTES, TRUE, PIXEL_MODE_SPRITE, vramPixels, PALETTE_MODE_SPRITE, VRAM_DB_OBJ_PLTT,
                                 SPRITE_PRIORITY_1, SPRITE_ORDER_0);

            s16 paletteID            = 0x807 + i;
            animator->cParam.palette = ObjDrawAllocSpritePalette(emeralds, i, paletteID);
            animator->pos.x          = i * 32 + 16;
            animator->pos.y          = 55;
            MIi_CpuCopy16(ObjDrawGetPaletteForID(paletteID), work->emeraldLight[i], sizeof(work->emeraldLight[i]));
        }
    }

    if ((manager->flags & SAILMANAGER_FLAG_200000) != 0)
    {
        void *extra = ReadFileFromBundle("bb/sb.bb", 35, BINARYBUNDLE_AUTO_ALLOC_HEAD);
        ObjDataSet(GetObjectFileWork(OBJDATAWORK_72), extra);

        vramPixels = VRAMSystem__AllocSpriteVram(TRUE, Sprite__GetSpriteSize2FromAnim(extra, 0));
        AnimatorSprite__Init(&work->aniExtra, extra, 0, ANIMATOR_FLAG_DISABLE_PALETTES, TRUE, PIXEL_MODE_SPRITE, vramPixels, PALETTE_MODE_SPRITE, VRAM_DB_OBJ_PLTT,
                             SPRITE_PRIORITY_1, SPRITE_ORDER_0);
        work->aniExtra.cParam.palette = ObjDrawAllocSpritePalette(extra, 0, 0x804);
        work->aniExtra.pos.x          = 236;
        work->aniExtra.pos.y          = 20;
        work->aniExtra.flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
        work->aniExtra.animAdvance = FLOAT_TO_FX32(2.0);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x20
	mov r10, r0
	bl SailManager__GetWork
	str r0, [sp, #0x1c]
	mov r0, #0x45
	bl GetObjectFileWork
	mov r4, r0
	bl SailManager__GetArchive
	mov r2, r0
	ldr r1, =aSbFixVsjUpBac
	mov r0, r4
	bl ObjDataLoad
	add r1, r10, #0x14c
	add r5, r1, #0x400
	mov r1, #4
	mov r4, r0
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #1
	bl VRAMSystem__AllocSpriteVram
	mov r3, #1
	str r3, [sp]
	mov r2, #0
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldr r1, =0x05000600
	str r2, [sp, #0xc]
	str r1, [sp, #0x10]
	str r3, [sp, #0x14]
	str r2, [sp, #0x18]
	mov r0, r5
	mov r1, r4
	mov r2, #4
	mov r3, #0x10
	bl AnimatorSprite__Init
	mov r1, #4
	mov r0, r4
	add r2, r1, #0x800
	bl ObjDrawAllocSpritePalette
	strh r0, [r5, #0x50]
	mov r0, #0x18
	strh r0, [r5, #8]
	mov r0, #0x9d
	strh r0, [r5, #0xa]
	ldr r0, [sp, #0x1c]
	ldr r0, [r0, #0xc]
	cmp r0, #0
	bne _021890A0
	ldr r0, [sp, #0x1c]
	ldrh r0, [r0, #0x12]
	cmp r0, #2
	bne _021890C4
_021890A0:
	mov r0, #0x46
	bl GetObjectFileWork
	mov r4, r0
	bl SailManager__GetArchive
	mov r2, r0
	ldr r1, =aSbFixVsjUnderB
	mov r0, r4
	bl ObjDataLoad
	mov r4, r0
_021890C4:
	ldr r0, [sp, #0x1c]
	ldr r0, [r0, #0xc]
	cmp r0, #0
	beq _021891B0
	mov r0, r4
	mov r1, #9
	add r5, r10, #0x5b0
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =0x05000600
	str r1, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, r5
	str r1, [sp, #0x18]
	mov r1, r4
	mov r2, #9
	mov r3, #0x10
	bl AnimatorSprite__Init
	mov r0, r4
	mov r1, #9
	add r2, r1, #0x3fc
	bl ObjDrawAllocSpritePalette
	strh r0, [r5, #0x50]
	add r0, r10, #0x214
	add r5, r0, #0x400
	mov r0, r4
	mov r1, #5
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r2, #0
	str r2, [sp]
	str r2, [sp, #4]
	str r0, [sp, #8]
	str r2, [sp, #0xc]
	ldr r1, =0x05000600
	mov r0, #1
	str r1, [sp, #0x10]
	str r0, [sp, #0x14]
	str r2, [sp, #0x18]
	mov r0, r5
	mov r1, r4
	mov r2, #5
	mov r3, #0x10
	bl AnimatorSprite__Init
	mov r0, r4
	mov r1, #5
	ldr r2, =0x00000408
	bl ObjDrawAllocSpritePalette
	strh r0, [r5, #0x50]
_021891B0:
	ldr r0, [sp, #0x1c]
	ldr r0, [r0, #0xc]
	cmp r0, #0
	beq _02189384
	mov r0, #0x47
	bl GetObjectFileWork
	mov r4, r0
	bl SailManager__GetArchive
	mov r2, r0
	ldr r1, =aSbFixEmeraldBa
	mov r0, r4
	bl ObjDataLoad
	add r1, r10, #0xe8
	add r4, r1, #0x400
	mov r1, #0xe
	mov r8, r0
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #1
	bl VRAMSystem__AllocSpriteVram
	mov r3, #1
	str r3, [sp]
	mov r2, #0
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldr r1, =0x05000600
	str r2, [sp, #0xc]
	str r1, [sp, #0x10]
	str r3, [sp, #0x14]
	str r2, [sp, #0x18]
	mov r0, r4
	mov r1, r8
	mov r2, #0xe
	mov r3, #0x10
	bl AnimatorSprite__Init
	ldr r2, =0x00000801
	mov r0, r8
	mov r1, #0xe
	bl ObjDrawAllocSpritePalette
	strh r0, [r4, #0x50]
	mov r0, #0x58
	strh r0, [r4, #8]
	mov r0, #0x5e
	strh r0, [r4, #0xa]
	ldr r0, =0x00000801
	bl ObjDrawGetPaletteForID
	add r1, r10, #6
	mov r2, #0x20
	bl MIi_CpuCopy16
	ldr r1, [sp, #0x1c]
	ldrh r2, [r4, #0x50]
	ldrh r1, [r1, #0x10]
	mov r0, r8
	and r2, r2, #0xff
	add r1, r1, #0xf
	mov r1, r1, lsl #0x10
	mov r3, #1
	mov r1, r1, lsr #0x10
	bl ObjDraw__TintSprite
	ldr r0, =0x00000801
	bl ObjDrawGetPaletteForID
	add r1, r10, #0x26
	mov r2, #0x20
	bl MIi_CpuCopy16
	add r0, r10, #0x46
	mov r6, #0
	add r5, r10, #0x22c
	add r4, r0, #0x100
	mov r11, #1
_021892C4:
	mov r0, #0x64
	mla r9, r6, r0, r5
	mov r0, r8
	mov r1, r6
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #1
	bl VRAMSystem__AllocSpriteVram
	str r11, [sp]
	mov r1, #0
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, r1
	str r0, [sp, #0xc]
	ldr r0, =0x05000600
	mov r2, r6
	str r0, [sp, #0x10]
	mov r0, r1
	str r11, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r9
	mov r1, r8
	mov r3, #0x10
	bl AnimatorSprite__Init
	add r0, r6, #7
	add r7, r0, #0x800
	mov r2, r7, lsl #0x10
	mov r0, r8
	mov r1, r6
	mov r2, r2, asr #0x10
	bl ObjDrawAllocSpritePalette
	mov r1, r7, lsl #0x10
	strh r0, [r9, #0x50]
	mov r0, r1, asr #0x10
	mov r1, r6, lsl #5
	add r1, r1, #0x10
	strh r1, [r9, #8]
	mov r1, #0x37
	strh r1, [r9, #0xa]
	bl ObjDrawGetPaletteForID
	add r1, r4, r6, lsl #5
	mov r2, #0x20
	bl MIi_CpuCopy16
	add r0, r6, #1
	mov r0, r0, lsl #0x10
	mov r6, r0, lsr #0x10
	cmp r6, #7
	blo _021892C4
_02189384:
	ldr r0, [sp, #0x1c]
	ldr r0, [r0, #0x24]
	tst r0, #0x200000
	addeq sp, sp, #0x20
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, =aBbSbBb_0
	mov r1, #0x23
	mov r2, #0
	bl ReadFileFromBundle
	mov r5, r0
	mov r0, #0x48
	bl GetObjectFileWork
	mov r1, r5
	bl ObjDataSet
	add r1, r10, #0x278
	mov r0, r5
	add r4, r1, #0x400
	mov r1, #0
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #1
	bl VRAMSystem__AllocSpriteVram
	mov r3, #1
	str r3, [sp]
	mov r2, #0
	str r2, [sp, #4]
	str r0, [sp, #8]
	str r2, [sp, #0xc]
	ldr r1, =0x05000600
	mov r0, r4
	str r1, [sp, #0x10]
	str r3, [sp, #0x14]
	str r2, [sp, #0x18]
	mov r1, r5
	mov r3, #0x10
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, #0
	ldr r2, =0x00000804
	bl ObjDrawAllocSpritePalette
	strh r0, [r4, #0x50]
	mov r0, #0xec
	strh r0, [r4, #8]
	mov r0, #0x14
	strh r0, [r4, #0xa]
	ldr r1, [r4, #0x3c]
	mov r0, #0x2000
	orr r1, r1, #4
	str r1, [r4, #0x3c]
	str r0, [r4, #0x38]
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void SailJetRaceGoalHUD_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    // the flag is watched from here on
    SetTaskState(work, SailJetRaceGoalHUD_State);
#else
    // clang-format off
	ldr r1, =SailJetRaceGoalHUD_State
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Waves the flag as the player nears it, and tells each racer's time when they pass.
NONMATCH_FUNC void SailJetRaceGoalHUD_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailJetRaceGoalHUD *worker       = GetStageTaskWorker(work, SailJetRaceGoalHUD);
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;
    SailManager *manager             = SailManager__GetWork();

    SailPlayer *rivalWorker = NULL;
    StageTask *rival        = SailManager__GetWork()->rivalJohnny;
    if (rival != NULL)
        rivalWorker = GetStageTaskWorker(rival, SailPlayer);

    switch (StageTask__GetAnimID(work))
    {
        case 5:
        case 8:
        case 10:
            if ((manager->flags & SAILMANAGER_FLAG_1) != 0)
                return;

            if (voyageManager->voyagePos >= worker->markerPosition)
            {
                StageTask__SetAnimation(work, StageTask__GetAnimID(work) + 1);
                SailObject_SetAnimSpeed(work, FLOAT_TO_FX32(1.0));
                work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
            }
            break;

        case 6:
            if (voyageManager->voyagePos >= worker->position)
            {
                StageTask__SetAnimation(work, 7);
                work->displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
                work->shakeTimer = FLOAT_TO_FX32(4.0);

                if ((work->userFlag & SAILJETRACEGOALHUD_FLAG_PLAYER_PASSED) == 0)
                    SailJetRaceCheckpointTextHUD__Create(FALSE);

                if ((work->userFlag & SAILJETRACEGOALHUD_FLAG_PLAYER_SHOWN) == 0)
                    SailJetRaceCheckpointIconHUD__Create(manager->stageTimer, manager->raceRank, FALSE, work->userTimer);

                work->userFlag |= SAILJETRACEGOALHUD_FLAG_PLAYER_PASSED | SAILJETRACEGOALHUD_FLAG_PLAYER_SHOWN;

                SailAudio__PlaySpatialSequence(NULL, SND_SAIL_SEQARC_ARC_VOYAGE_SE_SEQ_SE_GOAL, NULL);
            }
            break;

        case 9:
        case 11:
            if (voyageManager->voyagePos >= worker->position)
            {
                if ((work->displayFlag & DISPLAY_FLAG_DISABLE_LOOPING) != 0)
                {
                    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
                    work->shakeTimer = FLOAT_TO_FX32(4.0);
                }

                work->userFlag |= SAILJETRACEGOALHUD_FLAG_PLAYER_PASSED | SAILJETRACEGOALHUD_FLAG_PLAYER_SHOWN;
            }
            break;
    }

    if (rivalWorker != NULL && rivalWorker->racePos.z >= worker->position)
    {
        if ((work->userFlag & SAILJETRACEGOALHUD_FLAG_PLAYER_PASSED) == 0)
        {
            SailJetRaceCheckpointTextHUD__Create(work->userFlag & SAILJETRACEGOALHUD_FLAG_FINISH);

            if ((work->userFlag & SAILJETRACEGOALHUD_FLAG_FINISH) != 0)
            {
                SailPlayer__Action_RivalReachedGoal(rival);
                SailAudio__PlaySequence(SND_SAIL_SEQARC_ARC_VOYAGE_SE_SEQ_SE_LEVEL);
            }
        }

        if ((work->userFlag & SAILJETRACEGOALHUD_FLAG_RIVAL_TIME_UP) == 0)
            SailJetRaceCheckpointIconHUD__Create(manager->stageTimer, (u16)(manager->raceRank ^ 1), TRUE, work->userTimer);

        work->userFlag |= SAILJETRACEGOALHUD_FLAG_PLAYER_PASSED | SAILJETRACEGOALHUD_FLAG_RIVAL_TIME_UP;
    }

    if ((work->userFlag & SAILJETRACEGOALHUD_FLAG_PLAYER_PASSED) != 0)
    {
        work->userTimer++;
        if (work->userTimer > SAILJETRACE_TEXT_TIME)
            work->userFlag |= SAILJETRACEGOALHUD_FLAG_RIVAL_TIME_UP | SAILJETRACEGOALHUD_FLAG_PLAYER_SHOWN;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	mov r9, r0
	ldr r4, [r9, #0x124]
	bl SailManager__GetWork
	ldr r5, [r0, #0x98]
	bl SailManager__GetWork
	mov r6, r0
	mov r7, #0
	bl SailManager__GetWork
	ldr r8, [r0, #0x8c]
	mov r0, r9
	cmp r8, #0
	ldrne r7, [r8, #0x124]
	bl StageTask__GetAnimID
	cmp r0, #0xb
	addls pc, pc, r0, lsl #2
	b _02189608
_021894C8:
	b _02189608
	b _02189608
	b _02189608
	b _02189608
	b _02189608
	b _021894F8
	b _0218954C
	b _02189608
	b _021894F8
	b _021895D0
	b _021894F8
	b _021895D0
_021894F8:
	ldr r0, [r6, #0x24]
	tst r0, #1
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldr r1, [r5, #0x44]
	ldr r0, [r4, #4]
	cmp r1, r0
	blt _02189608
	mov r0, r9
	bl StageTask__GetAnimID
	add r0, r0, #1
	mov r1, r0, lsl #0x10
	mov r0, r9
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	mov r0, r9
	mov r1, #0x1000
	bl SailObject_SetAnimSpeed
	ldr r0, [r9, #0x20]
	orr r0, r0, #4
	str r0, [r9, #0x20]
	b _02189608
_0218954C:
	ldr r1, [r5, #0x44]
	ldr r0, [r4, #0]
	cmp r1, r0
	blt _02189608
	mov r0, r9
	mov r1, #7
	bl StageTask__SetAnimation
	ldr r1, [r9, #0x20]
	mov r0, #0x4000
	bic r1, r1, #4
	str r1, [r9, #0x20]
	str r0, [r9, #4]
	ldr r0, [r9, #0x24]
	tst r0, #2
	bne _02189590
	mov r0, #0
	bl SailJetRaceCheckpointTextHUD__Create
_02189590:
	ldr r0, [r9, #0x24]
	tst r0, #8
	bne _021895B0
	ldrh r1, [r6, #0x28]
	ldr r0, [r6, #0x20]
	ldr r3, [r9, #0x2c]
	mov r2, #0
	bl SailJetRaceCheckpointIconHUD__Create
_021895B0:
	ldr r1, [r9, #0x24]
	mov r0, #0
	orr r3, r1, #0xa
	mov r2, r0
	mov r1, #0x52
	str r3, [r9, #0x24]
	bl SailAudio__PlaySpatialSequence
	b _02189608
_021895D0:
	ldr r1, [r5, #0x44]
	ldr r0, [r4, #0]
	cmp r1, r0
	blt _02189608
	ldr r0, [r9, #0x20]
	tst r0, #4
	beq _021895FC
	bic r0, r0, #4
	str r0, [r9, #0x20]
	mov r0, #0x4000
	str r0, [r9, #4]
_021895FC:
	ldr r0, [r9, #0x24]
	orr r0, r0, #0xa
	str r0, [r9, #0x24]
_02189608:
	cmp r7, #0
	beq _02189688
	ldr r1, [r7, #0x25c]
	ldr r0, [r4, #0]
	cmp r1, r0
	blt _02189688
	ldr r0, [r9, #0x24]
	tst r0, #2
	bne _02189650
	and r0, r0, #1
	bl SailJetRaceCheckpointTextHUD__Create
	ldr r0, [r9, #0x24]
	tst r0, #1
	beq _02189650
	mov r0, r8
	bl SailPlayer__Action_RivalReachedGoal
	mov r0, #0x5b
	bl SailAudio__PlaySequence
_02189650:
	ldr r0, [r9, #0x24]
	tst r0, #4
	bne _0218967C
	ldrh r1, [r6, #0x28]
	ldr r0, [r6, #0x20]
	ldr r3, [r9, #0x2c]
	eor r1, r1, #1
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	mov r2, #1
	bl SailJetRaceCheckpointIconHUD__Create
_0218967C:
	ldr r0, [r9, #0x24]
	orr r0, r0, #6
	str r0, [r9, #0x24]
_02189688:
	ldr r0, [r9, #0x24]
	tst r0, #2
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldr r0, [r9, #0x2c]
	add r0, r0, #1
	str r0, [r9, #0x2c]
	cmp r0, #0x12c
	ldrgt r0, [r9, #0x24]
	orrgt r0, r0, #0xc
	strgt r0, [r9, #0x24]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void SailJetRaceProgressMarkerHUD_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    // the arrow follows its racer from here on
    SetTaskState(work, SailJetRaceProgressMarkerHUD_State);
#else
    // clang-format off
	ldr r1, =SailJetRaceProgressMarkerHUD_State
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Moves a racer's arrow along the progress bar; it never goes back.
NONMATCH_FUNC void SailJetRaceProgressMarkerHUD_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

    StageTask *racer;
    if ((work->userFlag & 1) != 0)
        racer = SailManager__GetWork()->rivalJohnny;
    else
        racer = SailManager__GetWork()->sailPlayer;

    SailPlayer *worker = GetStageTaskWorker(racer, SailPlayer);

    fx32 distance = (work->userFlag & 1) != 0 ? worker->racePos.z : voyageManager->voyagePos;
    fx32 along    = FX_Div(distance, voyageManager->segmentCount << SAILJETRACE_SEGMENT_SHIFT);
    fx32 x        = MultiplyFX(along, SAILJETRACE_BAR_LENGTH) + SAILJETRACE_BAR_LEFT;

    if (work->position.x < x)
        work->position.x = x;

    if (work->position.x > SAILJETRACE_BAR_RIGHT)
        work->position.x = SAILJETRACE_BAR_RIGHT;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	bl SailManager__GetWork
	ldr r1, [r4, #0x24]
	ldr r5, [r0, #0x98]
	tst r1, #1
	beq _021896EC
	bl SailManager__GetWork
	ldr r1, [r0, #0x8c]
	b _021896F4
_021896EC:
	bl SailManager__GetWork
	ldr r1, [r0, #0x70]
_021896F4:
	ldr r0, [r4, #0x24]
	ldr r1, [r1, #0x124]
	tst r0, #1
	ldrne r0, [r1, #0x25c]
	ldrh r1, [r5, #0xb8]
	ldreq r0, [r5, #0x44]
	mov r1, r1, lsl #0x13
	bl FX_Div
	mov r1, #0xcc000
	umull ip, r3, r0, r1
	mov r2, #0
	mla r3, r0, r2, r3
	mov r0, r0, asr #0x1f
	mla r3, r0, r1, r3
	adds ip, ip, #0x800
	adc r0, r3, #0
	mov r2, ip, lsr #0xc
	orr r2, r2, r0, lsl #20
	ldr r1, [r4, #0x44]
	add r0, r2, #0x18000
	cmp r1, r0
	strlt r0, [r4, #0x44]
	ldr r0, [r4, #0x44]
	cmp r0, #0xe4000
	movgt r0, #0xe4000
	strgt r0, [r4, #0x44]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void SailJetRaceProgressIconHUD_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    // the head mimics its racer from here on
    SetTaskState(work, SailJetRaceProgressIconHUD_State);
#else
    // clang-format off
	ldr r1, =SailJetRaceProgressIconHUD_State
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Makes a racer's head on the progress bar do what the racer does: spin, lean, grow with a boost and jump.
NONMATCH_FUNC void SailJetRaceProgressIconHUD_State(StageTask *work)
{
#ifdef NON_MATCHING
    UNUSED(SailManager__GetWork());

    StageTask *racer;
    if ((work->userFlag & 1) != 0)
        racer = SailManager__GetWork()->rivalJohnny;
    else
        racer = SailManager__GetWork()->sailPlayer;

    SailPlayer *worker = GetStageTaskWorker(racer, SailPlayer);

    if ((racer->displayFlag & DISPLAY_FLAG_DISABLE_DRAW) != 0)
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    else
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

    if (worker->action == SAILPLAYER_ACTION_6)
    {
        if ((work->userFlag & 2) == 0)
        {
            work->shakeTimer = FLOAT_TO_FX32(8.0);
            work->userFlag |= 2;
        }

        work->dir.z += 0x1000;
    }
    else
    {
        if ((work->userFlag & 2) != 0)
        {
            work->dir.z = 0;
            work->userFlag &= ~2;
        }

        if (SailManager__GetShipType() == SHIP_JET && (racer->userFlag & SAILPLAYER_FLAG_BOOST) == 0)
        {
            // the lean is worked on as a size, and given its side back after
            BOOL negative = FALSE;
            if ((work->dir.z & 0x8000) != 0)
            {
                work->dir.z = -work->dir.z;
                negative    = TRUE;
            }

            if (worker->action >= SAILPLAYER_ACTION_8 && worker->action <= SAILPLAYER_ACTION_9)
            {
                if ((work->userFlag & 0x10) == 0)
                {
                    work->userFlag |= 0x10;
                    work->dir.z = 0;
                }

                negative    = TRUE;
                work->dir.z = ObjShiftSet(work->dir.z, 0x1000, 1, 0, 0);
            }
            else
            {
                work->dir.z = ObjShiftSet(work->dir.z, 0, 1, 0, 0);
                work->userFlag &= ~0x10;
            }

            if (negative)
                work->dir.z = -work->dir.z;
        }
    }

    if (SailManager__GetShipType() != SHIP_JET)
        return;

    if ((racer->userFlag & SAILPLAYER_FLAG_BOOST) != 0)
    {
        if ((work->userFlag & 4) == 0)
        {
            work->userFlag |= 4;
            work->shakeTimer = FLOAT_TO_FX32(8.0);
            work->dir.z      = 0;

            if ((work->userFlag & 8) == 0)
                work->userTimer = 0;
        }

        work->dir.z = ObjShiftSet(work->dir.z, 0x1000, 1, 0, 0);
    }
    else
    {
        work->userFlag &= ~4;
    }

    if (worker->action >= SAILPLAYER_ACTION_11 && worker->action <= SAILPLAYER_ACTION_14)
    {
        if ((work->userFlag & 8) == 0)
        {
            work->userFlag |= 8;
            work->shakeTimer = FLOAT_TO_FX32(8.0);

            if ((work->userFlag & 4) == 0)
                work->userTimer = 0;
        }
    }
    else
    {
        work->userFlag &= ~8;
    }

    if ((racer->userFlag & SAILPLAYER_FLAG_BOOST) != 0 || (worker->action >= SAILPLAYER_ACTION_11 && worker->action <= SAILPLAYER_ACTION_14))
    {
        // swells and shrinks every 16 frames
        s32 swell;
        if ((work->userTimer & 8) != 0)
            swell = (work->userTimer & 7) << 7;
        else
            swell = (8 - (work->userTimer & 7)) << 7;

        work->userTimer++;
        work->scale.x = work->scale.y = FLOAT_TO_FX32(1.0) + swell;
    }
    else
    {
        work->scale.x = work->scale.y = FLOAT_TO_FX32(1.0);
    }

    if (StageTask__GetAnimID(work) != 1)
        work->parentOffset.y = FLOAT_TO_FX32(20.0) - (racer->position.y << 1);
    else
        work->parentOffset.y = (racer->position.y << 1) - FLOAT_TO_FX32(15.0);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	bl SailManager__GetWork
	ldr r0, [r7, #0x24]
	tst r0, #1
	beq _02189794
	bl SailManager__GetWork
	ldr r6, [r0, #0x8c]
	b _0218979C
_02189794:
	bl SailManager__GetWork
	ldr r6, [r0, #0x70]
_0218979C:
	ldr r0, [r6, #0x20]
	ldr r4, [r6, #0x124]
	tst r0, #0x20
	ldr r0, [r7, #0x20]
	orrne r0, r0, #0x20
	biceq r0, r0, #0x20
	str r0, [r7, #0x20]
	add r0, r4, #0x100
	ldrh r0, [r0, #0xc0]
	cmp r0, #6
	ldr r0, [r7, #0x24]
	bne _021897F8
	tst r0, #2
	bne _021897E8
	mov r0, #0x8000
	str r0, [r7, #4]
	ldr r0, [r7, #0x24]
	orr r0, r0, #2
	str r0, [r7, #0x24]
_021897E8:
	ldrh r0, [r7, #0x34]
	add r0, r0, #0x1000
	strh r0, [r7, #0x34]
	b _021898D4
_021897F8:
	tst r0, #2
	beq _02189814
	mov r0, #0
	strh r0, [r7, #0x34]
	ldr r0, [r7, #0x24]
	bic r0, r0, #2
	str r0, [r7, #0x24]
_02189814:
	bl SailManager__GetShipType
	cmp r0, #0
	bne _021898D4
	ldr r0, [r6, #0x24]
	tst r0, #1
	bne _021898D4
	ldrh r0, [r7, #0x34]
	mov r5, #0
	tst r0, #0x8000
	rsbne r0, r0, #0
	strneh r0, [r7, #0x34]
	add r0, r4, #0x100
	ldrh r0, [r0, #0xc0]
	movne r5, #1
	cmp r0, #8
	blo _0218989C
	cmp r0, #9
	bhi _0218989C
	ldr r0, [r7, #0x24]
	tst r0, #0x10
	bne _02189878
	orr r0, r0, #0x10
	str r0, [r7, #0x24]
	mov r0, #0
	strh r0, [r7, #0x34]
_02189878:
	mov r3, #0
	str r3, [sp]
	ldrh r0, [r7, #0x34]
	mov r5, #1
	mov r2, r5
	mov r1, #0x1000
	bl ObjShiftSet
	strh r0, [r7, #0x34]
	b _021898C4
_0218989C:
	mov r1, #0
	str r1, [sp]
	ldrh r0, [r7, #0x34]
	mov r3, r1
	mov r2, #1
	bl ObjShiftSet
	strh r0, [r7, #0x34]
	ldr r0, [r7, #0x24]
	bic r0, r0, #0x10
	str r0, [r7, #0x24]
_021898C4:
	cmp r5, #0
	ldrneh r0, [r7, #0x34]
	rsbne r0, r0, #0
	strneh r0, [r7, #0x34]
_021898D4:
	bl SailManager__GetShipType
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r0, [r6, #0x24]
	tst r0, #1
	ldr r0, [r7, #0x24]
	beq _0218993C
	tst r0, #4
	bne _0218991C
	orr r0, r0, #4
	str r0, [r7, #0x24]
	mov r0, #0x8000
	str r0, [r7, #4]
	mov r1, #0
	strh r1, [r7, #0x34]
	ldr r0, [r7, #0x24]
	tst r0, #8
	streq r1, [r7, #0x2c]
_0218991C:
	mov r3, #0
	str r3, [sp]
	ldrh r0, [r7, #0x34]
	mov r1, #0x1000
	mov r2, #1
	bl ObjShiftSet
	strh r0, [r7, #0x34]
	b _02189944
_0218993C:
	bic r0, r0, #4
	str r0, [r7, #0x24]
_02189944:
	add r0, r4, #0x100
	ldrh r0, [r0, #0xc0]
	cmp r0, #0xb
	blo _0218998C
	cmp r0, #0xe
	bhi _0218998C
	ldr r0, [r7, #0x24]
	tst r0, #8
	bne _02189998
	orr r0, r0, #8
	str r0, [r7, #0x24]
	mov r0, #0x8000
	str r0, [r7, #4]
	ldr r0, [r7, #0x24]
	tst r0, #4
	moveq r0, #0
	streq r0, [r7, #0x2c]
	b _02189998
_0218998C:
	ldr r0, [r7, #0x24]
	bic r0, r0, #8
	str r0, [r7, #0x24]
_02189998:
	ldr r0, [r6, #0x24]
	tst r0, #1
	bne _021899BC
	add r0, r4, #0x100
	ldrh r0, [r0, #0xc0]
	cmp r0, #0xb
	blo _021899F4
	cmp r0, #0xe
	bhi _021899F4
_021899BC:
	ldr r0, [r7, #0x2c]
	ldr r1, [r7, #0x2c]
	tst r0, #8
	movne r0, r0, lsl #0x1d
	movne r0, r0, lsr #0x16
	andeq r0, r0, #7
	rsbeq r0, r0, #8
	moveq r0, r0, lsl #7
	add r1, r1, #1
	add r0, r0, #0x1000
	str r1, [r7, #0x2c]
	str r0, [r7, #0x38]
	str r0, [r7, #0x3c]
	b _02189A00
_021899F4:
	mov r0, #0x1000
	str r0, [r7, #0x38]
	str r0, [r7, #0x3c]
_02189A00:
	mov r0, r7
	bl StageTask__GetAnimID
	cmp r0, #1
	ldr r0, [r6, #0x48]
	movne r0, r0, lsl #1
	rsbne r0, r0, #0x14000
	strne r0, [r7, #0x6c]
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	mov r0, r0, lsl #1
	sub r0, r0, #0xf000
	str r0, [r7, #0x6c]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void SailJetRaceOpponentWarningHUD_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    // the warning follows the rival from here on
    SetTaskState(work, SailJetRaceOpponentWarningHUD_State);
#else
    // clang-format off
	ldr r1, =SailJetRaceOpponentWarningHUD_State
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Keeps the warning under the rival's side of the screen, bigger the nearer it is, and ends it with the boost.
NONMATCH_FUNC void SailJetRaceOpponentWarningHUD_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();
    StageTask *rival     = work->parentObj;
    SailPlayer *worker   = GetStageTaskWorker(rival, SailPlayer);

    fx32 distance = manager->voyageManager->voyagePos - worker->racePos.z;
    fx32 scale    = FLOAT_TO_FX32(1.0);

    if (distance < 0)
    {
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    }
    else if (distance > FLOAT_TO_FX32(144.0))
    {
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    }
    else
    {
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

        if (distance > FLOAT_TO_FX32(16.0))
            scale -= (distance - FLOAT_TO_FX32(16.0)) >> 8;

        work->scale.x = work->scale.y = scale;
    }

    work->position.x = worker->touchPos.x << FX32_SHIFT;
    work->position.y = FLOAT_TO_FX32(184.0);

    if ((rival->userFlag & SAILPLAYER_FLAG_BOOST) == 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;

    if ((work->displayFlag & DISPLAY_FLAG_DISABLE_DRAW) != 0)
        return;

    // close behind, it blinks
    if (distance < FLOAT_TO_FX32(12.0))
    {
        if ((work->userTimer & 1) != 0)
            work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
        else
            work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    }

    work->userTimer++;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl SailManager__GetWork
	ldr r1, [r4, #0x11c]
	ldr r0, [r0, #0x98]
	ldr r3, [r1, #0x124]
	ldr r2, [r0, #0x44]
	ldr r0, [r3, #0x25c]
	mov ip, #0x1000
	subs r0, r2, r0
	bpl _02189A7C
	ldr r2, [r4, #0x20]
	orr r2, r2, #0x20
	str r2, [r4, #0x20]
	b _02189AAC
_02189A7C:
	ldr r2, [r4, #0x20]
	cmp r0, #0x90000
	orrgt r2, r2, #0x20
	strgt r2, [r4, #0x20]
	bgt _02189AAC
	bic r2, r2, #0x20
	cmp r0, #0x10000
	str r2, [r4, #0x20]
	subgt r2, r0, #0x10000
	subgt ip, ip, r2, asr #8
	str ip, [r4, #0x38]
	str ip, [r4, #0x3c]
_02189AAC:
	ldr r3, [r3, #0x24]
	mov r2, #0xb8000
	mov r3, r3, lsl #0xc
	str r3, [r4, #0x44]
	str r2, [r4, #0x48]
	ldr r1, [r1, #0x24]
	tst r1, #1
	ldreq r1, [r4, #0x18]
	orreq r1, r1, #4
	streq r1, [r4, #0x18]
	ldr r1, [r4, #0x20]
	tst r1, #0x20
	ldmneia sp!, {r4, pc}
	cmp r0, #0xc000
	bge _02189B00
	ldr r0, [r4, #0x2c]
	tst r0, #1
	orrne r0, r1, #0x20
	strne r0, [r4, #0x20]
	biceq r0, r1, #0x20
	streq r0, [r4, #0x20]
_02189B00:
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	str r0, [r4, #0x2c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void SailJetRaceCheckpointTextHUD_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    // the words slide from here on
    SetTaskState(work, SailJetRaceCheckpointTextHUD_State);
#else
    // clang-format off
	ldr r1, =SailJetRaceCheckpointTextHUD_State
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Slides the words in, and out after their time.
NONMATCH_FUNC void SailJetRaceCheckpointTextHUD_State(StageTask *work)
{
#ifdef NON_MATCHING
    if (work->userTimer > SAILJETRACE_TEXT_TIME)
        work->position.x = ObjShiftSet(work->position.x, SAILJETRACE_TEXT_OUT, 1, 0, 0);
    else
        work->position.x = ObjShiftSet(work->position.x, 0, 1, 0, 0);

    work->userTimer++;

    if (work->userTimer > SAILJETRACE_TEXT_TIME && work->position.x == SAILJETRACE_TEXT_OUT)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	ldr r0, [r4, #0x2c]
	mov r2, #1
	cmp r0, #0x12c
	ble _02189B54
	mov r3, #0
	str r3, [sp]
	ldr r0, [r4, #0x44]
	mov r1, #0x50000
	bl ObjShiftSet
	b _02189B68
_02189B54:
	mov r1, #0
	str r1, [sp]
	ldr r0, [r4, #0x44]
	mov r3, r1
	bl ObjShiftSet
_02189B68:
	str r0, [r4, #0x44]
	ldr r0, [r4, #0x2c]
	add r0, r0, #1
	cmp r0, #0x12c
	addle sp, sp, #4
	str r0, [r4, #0x2c]
	ldmleia sp!, {r3, r4, pc}
	ldr r0, [r4, #0x44]
	cmp r0, #0x50000
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #4
	streq r0, [r4, #0x18]
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void SailJetRaceCheckpointIconHUD_SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    // the time slides from here on
    SetTaskState(work, SailJetRaceCheckpointIconHUD_State);
#else
    // clang-format off
	ldr r1, =SailJetRaceCheckpointIconHUD_State
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Slides a racer's time in and out, flashing it while the race's clock says so.
NONMATCH_FUNC void SailJetRaceCheckpointIconHUD_State(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager             = SailManager__GetWork();
    SailJetRaceCheckpointHUD *worker = GetStageTaskWorker(work, SailJetRaceCheckpointHUD);

    s32 y     = 34;
    u16 color = 5;

    if (work->userTimer > y + 268)
        work->position.x = ObjShiftSet(work->position.x, SAILJETRACE_TEXT_OUT, 1, 0, 0);
    else if (work->userTimer > 2)
        work->position.x = ObjShiftSet(work->position.x, 0, 1, 0, 0);

    work->userTimer++;

    GXRgb *palette;
    if (StageTask__GetAnimID(work) == 3)
    {
        y = 43;
        color++;
        palette = ObjDrawGetPaletteForID(y + 0x3E0);
    }
    else
    {
        palette = ObjDrawGetPaletteForID(0x40A);
    }

    if (palette != NULL)
    {
        if ((manager->timer & 4) != 0)
        {
            ObjDraw__TintColorArray(worker->paletteFlash, worker->palette, 5, 5, 5, SAILJETRACEHUD_COLOR_COUNT);
            QueueUncompressedPalette(worker->paletteFlash, SAILJETRACEHUD_COLOR_COUNT, PALETTE_MODE_SPRITE, (size_t)palette);
        }
        else
        {
            QueueUncompressedPalette(worker->palette, SAILJETRACEHUD_COLOR_COUNT, PALETTE_MODE_SPRITE, (size_t)palette);
        }
    }

    SailHUD__Func_2174A94(work->userWork, (s16)((work->position.x >> FX32_SHIFT) + 246), (s16)(y + (work->position.y >> FX32_SHIFT)), 5, color);

    if (work->userTimer > SAILJETRACE_TEXT_TIME && work->position.x == SAILJETRACE_TEXT_OUT)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #8
	mov r9, r0
	bl SailManager__GetWork
	mov r7, #0x22
	ldr r2, [r9, #0x2c]
	add r1, r7, #0x10c
	mov r4, r0
	cmp r2, r1
	ldr r5, [r9, #0x124]
	mov r6, #5
	ble _02189C00
	mov r3, #0
	str r3, [sp]
	ldr r0, [r9, #0x44]
	mov r1, #0x50000
	mov r2, #1
	bl ObjShiftSet
	str r0, [r9, #0x44]
	b _02189C24
_02189C00:
	cmp r2, #2
	ble _02189C24
	mov r1, #0
	str r1, [sp]
	ldr r0, [r9, #0x44]
	mov r3, r1
	mov r2, #1
	bl ObjShiftSet
	str r0, [r9, #0x44]
_02189C24:
	ldr r1, [r9, #0x2c]
	mov r0, r9
	add r1, r1, #1
	str r1, [r9, #0x2c]
	bl StageTask__GetAnimID
	cmp r0, #3
	bne _02189C5C
	add r0, r6, #1
	mov r1, r0, lsl #0x10
	mov r7, #0x2b
	add r0, r7, #0x3e0
	mov r6, r1, lsr #0x10
	bl ObjDrawGetPaletteForID
	b _02189C64
_02189C5C:
	ldr r0, WaterGrindRail__byte_2189D28
	bl ObjDrawGetPaletteForID
_02189C64:
	mov r8, r0
	cmp r8, #0
	beq _02189CC8
	ldr r0, [r4, #0x1c]
	tst r0, #4
	beq _02189CB4
	mov r2, #5
	mov r1, r5
	mov r3, r2
	str r2, [sp]
	mov r4, #0x10
	add r0, r5, #0x20
	str r4, [sp, #4]
	bl ObjDraw__TintColorArray
	mov r3, r8
	add r0, r5, #0x20
	mov r1, r4
	mov r2, #0
	bl QueueUncompressedPalette
	b _02189CC8
_02189CB4:
	mov r0, r5
	mov r3, r8
	mov r1, #0x10
	mov r2, #0
	bl QueueUncompressedPalette
_02189CC8:
	str r6, [sp]
	ldr r1, [r9, #0x44]
	ldr r0, [r9, #0x48]
	mov r1, r1, asr #0xc
	add r1, r1, #0xf6
	add r0, r7, r0, asr #12
	mov r2, r0, lsl #0x10
	mov r1, r1, lsl #0x10
	ldr r0, [r9, #0x28]
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	mov r3, #5
	bl SailHUD__Func_2174A94
	ldr r0, [r9, #0x2c]
	cmp r0, #0x12c
	addle sp, sp, #8
	ldmleia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldr r0, [r9, #0x44]
	cmp r0, #0x50000
	ldreq r0, [r9, #0x18]
	orreq r0, r0, #4
	streq r0, [r9, #0x18]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
WaterGrindRail__byte_2189D28: .word 0x0000040A
// clang-format on
#endif
}
