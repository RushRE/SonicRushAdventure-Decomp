#include <sail/sailHUDText.h>
#include <sail/sailManager.h>
#include <sail/sailPlayer.h>
#include <sail/sailVoyageManager.h>
#include <sail/sailInitEvent.h>
#include <sail/sailExitEvent.h>
#include <sail/sailHUD.h>
#include <sail/sailAudio.h>
#include <game/game/gameState.h>
#include <game/save/saveGame.h>
#include <game/input/padInput.h>
#include <game/input/touchInput.h>
#include <game/input/replayRecorder.h>
#include <game/audio/audioSystem.h>
#include <game/file/binaryBundle.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/drawFadeTask.h>
#include <game/system/sysEvent.h>
#include <game/system/allocator.h>
#include <game/object/objAction.h>
#include <game/object/objData.h>
#include <game/object/objDraw.h>
#include <game/object/objectManager.h>
#include <game/object/obj.h>
#include <seaMap/sailSeaMapView.h>
#include <seaMap/seaMapManager.h>
#include <seaMap/seaMapVoyagePathConfig.h>

// --------------------
// NOTES
// --------------------

// Every text here is a StageTask placed in screen pixels (FX32), which counts frames in userTimer.
// The alpha of its polygon fades it in and out.

// --------------------
// CONSTANTS
// --------------------

// the results screen's userFlag
#define SAILCLEARED_FLAG_SKIPPED    0x01 // the player cut the counting short
#define SAILCLEARED_FLAG_FADE_SOUND 0x02 // the counting sound is playing
#define SAILCLEARED_FLAG_MESSAGE    0x04 // a message follows, which now owns the screen
#define SAILCLEARED_FLAG_SAVE       0x08 // a record was made and has to be saved
#define SAILCLEARED_FLAG_NEW_RECORD 0x10 // it was the best time or score
#define SAILCLEARED_FLAG_MUSIC      0x20 // the results jingle was started

#define SAILCLEARED_SCORE_MAX 99999999

// --------------------
// STRUCTS
// --------------------

typedef struct SailHUDInitEvent_
{
    s32 timer;
    void (*state)(struct SailHUDInitEvent_ *work);
} SailHUDInitEvent;

typedef struct SailRetireEvent_
{
    s32 timer;
    u32 flags; // 1: the training's question follows instead of a fade out
} SailRetireEvent;

// --------------------
// FUNCTION DECLS
// --------------------

NOT_DECOMPILED void SailArriveMessage__Create(void);
NOT_DECOMPILED void SailArriveMessageOptionFail__Create(void);

static void SailHUDInitEvent__Destructor(Task *task);
static void SailHUDInitEvent__Main(void);
static void SailHUDInitEvent__SetupHUD(SailHUDInitEvent *work);
static void SailHUDInitEvent__State_Finished(SailHUDInitEvent *work);
static StageTask *SailJetHUDText__Create(s32 type);
static void SailJetHUDText__SetupObject(StageTask *work);
static void SailJetHUDText__State_Enter(StageTask *work);
static void SailJetHUDText__StartExit(StageTask *work);
static void SailJetHUDText__State_Exit(StageTask *work);
static StageTask *SailJetHUDTextVS__Create(void);
static void SailJetHUDTextVS__SetupObject(StageTask *work);
static void SailJetHUDTextVS__State_Enter(StageTask *work);
static void SailJetHUDTextVS__StartExit(StageTask *work);
static void SailJetHUDTextVS__State_Exit(StageTask *work);
static StageTask *SailJetHUDTouchPrompt__Create(void);
static void SailJetHUDTouchPrompt__SetupObject(StageTask *work);
static void SailJetHUDTouchPrompt__State_Tap(StageTask *work);
static void SailJetHUDTouchPrompt__StartDemo(StageTask *work);
static void SailJetHUDTouchPrompt__State_Demo(StageTask *work);
static StageTask *SailJetHUDCountdown__Create(void);
static void SailJetHUDCountdown__SetupObject(StageTask *work);
static void SailJetHUDCountdown__State_Count(StageTask *work);
static StageTask *SailHUDShipTitle__Create(void);
static void SailHUDShipTitle__SetupObject(StageTask *work);
static void SailHUDShipTitle__State_Enter(StageTask *work);
static void SailHUDShipTitle__StartExit(StageTask *work);
static void SailHUDShipTitle__State_Exit(StageTask *work);
static StageTask *SailHUDShipSubtitle__Create(void);
static void SailHUDShipSubtitle__SetupObject(StageTask *work);
static void SailHUDShipSubtitle__State_FadeIn(StageTask *work);
static void SailHUDShipSubtitle__StartFadeOut(StageTask *work);
static void SailHUDShipSubtitle__State_FadeOut(StageTask *work);
static StageTask *SailHUDReadyText__Create(void);
static StageTask *SailHUDGoText__Create(void);
static void SailHUDReadyText__SetupObject(StageTask *work);
static void SailHUDReadyText__State_Ready(StageTask *work);
static void SailHUDReadyGoText__StartGo(StageTask *work);
static void SailHUDReadyGoText__State_Go(StageTask *work);
static void SailClearedEvent__Destructor(Task *task);
static void CreateSailHUDClearText(StageTask *work);
static void SailHUDClearText__Finish(StageTask *work);
static void SailHUDClearText__State_Count(StageTask *work);
static void SailHUDClearText__CountSettled(StageTask *work);
static BOOL SailHUDClearText__IsSkipped(StageTask *work);
static void SailHUDClearText__StartExit(StageTask *work);
static void SailHUDClearText__State_Exit(StageTask *work);
static StageTask *SailHUDClearScoreText__Create(StageTask *parent);
static void SailHUDClearScoreText__SetupObject(StageTask *work);
static void SailHUDClearScoreText__State_Enter(StageTask *work);
static void SailHUDClearScoreText__StartCount(StageTask *work);
static void SailHUDClearScoreText__State_Count(StageTask *work);
static void SailHUDClearScoreText__StartExit(StageTask *work);
static void SailHUDClearScoreText__State_Exit(StageTask *work);
static StageTask *SailHUDClearTimeText__Create(StageTask *parent);
static void SailHUDClearTimeText__SetupObject(StageTask *work);
static void SailHUDClearTimeText__State_Enter(StageTask *work);
static void SailHUDClearTimeText__StartCount(StageTask *work);
static void SailHUDClearTimeText__State_Count(StageTask *work);
static void SailHUDClearTimeText__StartExit(StageTask *work);
static void SailHUDClearTimeText__State_Exit(StageTask *work);
static StageTask *SailHUDClearTextBackdrop__Create(StageTask *parent, s32 row);
static void SailHUDClearTextBackdrop__SetupObject(StageTask *work);
static void SailHUDClearTextBackdrop__State_Enter(StageTask *work);
static void SailHUDClearTextBackdrop__StartCount(StageTask *work);
static void SailHUDClearTextBackdrop__State_Count(StageTask *work);
static void SailHUDClearTextBackdrop__StartExit(StageTask *work);
static void SailHUDClearTextBackdrop__State_Exit(StageTask *work);
static StageTask *SailHUDClearScoreBonus__Create(StageTask *parent, s32 row);
static void SailHUDClearScoreBonus__SetupObject(StageTask *work);
static void SailHUDClearScoreBonus__State_Follow(StageTask *work);
static StageTask *SailHUDFinishText__Create(StageTask *parent, s32 anim);
static void SailHUDFinishText__SetupObject(StageTask *work);
static void SailHUDFinishText__State_Show(StageTask *work);
static void SailRetireEvent__Main(void);
static StageTask *SailHUDRetireText__Create(void);
static void SailHUDRetireText__SetupObject(StageTask *work);
static void SailHUDRetireText__State_FadeIn(StageTask *work);
static StageTask *SailHUDNewRecordIcon__Create(StageTask *parent);
static void SailHUDNewRecordIcon__SetupObject(StageTask *work);
static void SailHUDNewRecordIcon__State_Show(StageTask *work);

// --------------------
// FUNCTIONS
// --------------------

// Starts the course's opening: the titles, and for the race its countdown.
NONMATCH_FUNC void SailHUDInitEvent__Create(void)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    Task *task = TaskCreate(SailHUDInitEvent__Main, SailHUDInitEvent__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1000, TASK_GROUP(1), SailHUDInitEvent);

    SailHUDInitEvent *work = TaskGetWork(task, SailHUDInitEvent);
    TaskInitWork8(work);

    manager->flags |= SAILMANAGER_FLAG_1 | SAILMANAGER_FLAG_800;
    SailHUDInitEvent__SetupHUD(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	bl SailManager__GetWork
	mov r1, #0x1000
	mov r4, r0
	mov r2, #0
	str r1, [sp]
	mov r5, #1
	str r5, [sp, #4]
	mov r5, #8
	ldr r0, =SailHUDInitEvent__Main
	ldr r1, =SailHUDInitEvent__Destructor
	mov r3, r2
	str r5, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r5, r0
	mov r1, r5
	mov r0, #0
	mov r2, #8
	bl MIi_CpuClear16
	ldr r1, [r4, #0x24]
	mov r0, r5
	orr r1, r1, #0x800
	orr r1, r1, #1
	str r1, [r4, #0x24]
	bl SailHUDInitEvent__SetupHUD
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// The course is won: the score is worked out, records are kept and the results begin.
NONMATCH_FUNC void SailClearedEvent__Create(void)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(TASK_PRIORITY_UPDATE_LIST_START + 0x1010, TASK_GROUP(2));
    SetTaskDestructorEvent(work->taskRef, SailClearedEvent__Destructor);
    StageTask__InitSeqPlayer(work);
    manager->flags |= SAILMANAGER_FLAG_1 | SAILMANAGER_FLAG_2;

    StageTask *ship    = SailManager__GetWork()->sailPlayer;
    SailPlayer *player = NULL;
    if (ship != NULL)
        player = GetStageTaskWorker(ship, SailPlayer);

    if (player != NULL)
    {
        player->score += player->rings * 100;
        player->score += player->enemyDefeatCount * 500;
        player->score += player->scoreComboBest * 100;
        if (player->score > SAILCLEARED_SCORE_MAX)
            player->score = SAILCLEARED_SCORE_MAX;
    }

    if (((player != NULL && manager->missionType == MISSION_TYPE_VIKINGCUP_TIME) || manager->missionType == MISSION_TYPE_VIKINGCUP_SCORE || (manager->flags & SAILMANAGER_FLAG_100000) != 0)
        && (manager->flags & SAILMANAGER_FLAG_200000) == 0)
    {
        u32 record = 0xFFFF;

        switch (SailManager__GetShipType())
        {
            case SHIP_JET: {
                u16 act;
                if ((manager->flags & SAILMANAGER_FLAG_100000) != 0)
                    act = manager->rivalRaceID + 2;
                else
                    act = manager->missionID - 0x33;
                record = SaveGame__SetVikingCupJetskiRecord(act, manager->stageTimer);
            }
            break;

            case SHIP_BOAT:
                record = SaveGame__SetVikingCupSailboatRecord((u16)(manager->missionID - 0x3D), player->score);
                break;

            case SHIP_HOVER:
                record = SaveGame__SetVikingCupHovercraftRecord((u16)(manager->missionID - 0x47), player->score);
                break;

            case SHIP_SUBMARINE:
                record = SaveGame__SetVikingCupSubmarineRecord((u16)(manager->missionID - 0x51), player->score);
                break;
        }

        if (record != 0xFFFF)
            work->userFlag |= SAILCLEARED_FLAG_SAVE;
        if (record == 0)
            work->userFlag |= SAILCLEARED_FLAG_NEW_RECORD;
    }

    CreateSailHUDClearText(work);
    SetPadReplayState(REPLAY_MODE_FORCE_QUIT);
    SetTouchReplayState(REPLAY_MODE_FORCE_QUIT);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	bl SailManager__GetWork
	mov r4, r0
	ldr r0, =0x00001010
	mov r1, #2
	bl CreateStageTaskEx_
	mov r5, r0
	ldr r0, [r5, #0x120]
	ldr r1, =SailClearedEvent__Destructor
	bl SetTaskDestructorEvent
	mov r0, r5
	bl StageTask__InitSeqPlayer
	ldr r0, [r4, #0x24]
	orr r0, r0, #3
	str r0, [r4, #0x24]
	bl SailManager__GetWork
	ldr r0, [r0, #0x70]
	mov r6, #0
	cmp r0, #0
	ldrne r6, [r0, #0x124]
	cmp r6, #0
	beq _0216E74C
	ldr r2, [r6, #0x1a8]
	ldr r0, [r6, #0x1a4]
	mov r1, #0x64
	mla r3, r0, r1, r2
	str r3, [r6, #0x1a8]
	ldr r2, [r6, #0x1ac]
	mov r0, #0x1f4
	mla r3, r2, r0, r3
	str r3, [r6, #0x1a8]
	add r0, r6, #0x100
	ldrh r2, [r0, #0xc6]
	ldr r0, =0x05F5E0FF
	mla r1, r2, r1, r3
	str r1, [r6, #0x1a8]
	cmp r1, r0
	strhi r0, [r6, #0x1a8]
_0216E74C:
	cmp r6, #0
	beq _0216E760
	ldrh r0, [r4, #0x12]
	cmp r0, #2
	beq _0216E778
_0216E760:
	ldrh r0, [r4, #0x12]
	cmp r0, #3
	beq _0216E778
	ldr r0, [r4, #0x24]
	tst r0, #0x100000
	beq _0216E858
_0216E778:
	ldr r0, [r4, #0x24]
	tst r0, #0x200000
	bne _0216E858
	ldr r7, =0x0000FFFF
	bl SailManager__GetShipType
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	b _0216E834
_0216E798:
	b _0216E7A8
	b _0216E7D8
	b _0216E7F8
	b _0216E818
_0216E7A8:
	ldr r0, [r4, #0x24]
	ldr r1, [r4, #0x20]
	tst r0, #0x100000
	ldrneh r0, [r4, #0x10]
	addne r0, r0, #2
	ldreqh r0, [r4, #0x14]
	subeq r0, r0, #0x33
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bl SaveGame__SetVikingCupJetskiRecord
	mov r7, r0
	b _0216E834
_0216E7D8:
	ldrh r0, [r4, #0x14]
	ldr r1, [r6, #0x1a8]
	sub r0, r0, #0x3d
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bl SaveGame__SetVikingCupSailboatRecord
	mov r7, r0
	b _0216E834
_0216E7F8:
	ldrh r0, [r4, #0x14]
	ldr r1, [r6, #0x1a8]
	sub r0, r0, #0x47
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bl SaveGame__SetVikingCupHovercraftRecord
	mov r7, r0
	b _0216E834
_0216E818:
	ldrh r0, [r4, #0x14]
	ldr r1, [r6, #0x1a8]
	sub r0, r0, #0x51
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	bl SaveGame__SetVikingCupSubmarineRecord
	mov r7, r0
_0216E834:
	ldr r0, =0x0000FFFF
	cmp r7, r0
	ldrne r0, [r5, #0x24]
	orrne r0, r0, #8
	strne r0, [r5, #0x24]
	cmp r7, #0
	ldreq r0, [r5, #0x24]
	orreq r0, r0, #0x10
	streq r0, [r5, #0x24]
_0216E858:
	mov r0, r5
	bl CreateSailHUDClearText
	mov r0, #5
	bl SetPadReplayState
	mov r0, #5
	bl SetTouchReplayState
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// The course is lost: the music changes and the text says so.
NONMATCH_FUNC void SailRetireEvent__CreateFailText(void)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    Task *task = TaskCreate(SailRetireEvent__Main, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1000, TASK_GROUP(1), SailRetireEvent);

    SailRetireEvent *work = TaskGetWork(task, SailRetireEvent);
    TaskInitWork8(work);

    manager->flags |= SAILMANAGER_FLAG_1 | SAILMANAGER_FLAG_8;

    if (manager->sailPlayer != NULL && SailPlayer__HasRetired(manager->sailPlayer))
    {
        NNS_SndPlayerStopSeq(&gDefaultTrackPlayer, 0);
        PlayTrack(NULL, -1, -1, -1, 4);
        gameState.talk.state.hubStartAction = 6;
    }
    else
    {
        gameState.talk.state.hubStartAction = 0;
    }

    if (manager->isRivalRace != FALSE || manager->missionType > MISSION_TYPE_TRAINING)
    {
        SailHUDRetireText__Create();
        work->flags |= 1;
    }

    SetPadReplayState(REPLAY_MODE_FORCE_QUIT);
    SetTouchReplayState(REPLAY_MODE_FORCE_QUIT);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	bl SailManager__GetWork
	mov r2, #0x1000
	mov r1, #0
	mov r5, r0
	str r2, [sp]
	mov r4, #1
	str r4, [sp, #4]
	mov r4, #8
	ldr r0, =SailRetireEvent__Main
	mov r2, r1
	mov r3, r1
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r1, r4
	mov r0, #0
	mov r2, #8
	bl MIi_CpuClear16
	ldr r0, [r5, #0x24]
	orr r0, r0, #9
	str r0, [r5, #0x24]
	ldr r0, [r5, #0x70]
	cmp r0, #0
	beq _0216E934
	bl SailPlayer__HasRetired
	cmp r0, #0
	beq _0216E934
	ldr r0, =gDefaultTrackPlayer
	mov r1, #0
	bl NNS_SndPlayerStopSeq
	mov r0, #0
	sub r1, r0, #1
	mov ip, #4
	mov r2, r1
	mov r3, r1
	str ip, [sp]
	bl PlayTrack
	ldr r0, =gameState
	mov r1, #6
	strb r1, [r0, #0xdc]
	b _0216E940
_0216E934:
	ldr r0, =gameState
	mov r1, #0
	strb r1, [r0, #0xdc]
_0216E940:
	ldr r0, [r5, #0xc]
	cmp r0, #0
	bne _0216E958
	ldrh r0, [r5, #0x12]
	cmp r0, #1
	bls _0216E968
_0216E958:
	bl SailHUDRetireText__Create
	ldr r0, [r4, #4]
	orr r0, r0, #1
	str r0, [r4, #4]
_0216E968:
	mov r0, #5
	bl SetPadReplayState
	mov r0, #5
	bl SetTouchReplayState
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// The player gives up, or the course ends without a result: fades away.
NONMATCH_FUNC void SailRetireEvent__CreateFadeOut(void)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    Task *task = TaskCreate(SailRetireEvent__Main, NULL, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1000, TASK_GROUP(1), SailRetireEvent);

    SailRetireEvent *work = TaskGetWork(task, SailRetireEvent);
    TaskInitWork8(work);

    gameState.talk.state.hubStartAction = 0;

    if ((u16)(s16)(manager->nextEvent - 2) <= 1)
        work->timer = 0x63;

    if (manager->nextEvent == 0)
    {
        work->timer = 0x16;
        if ((manager->flags & SAILMANAGER_FLAG_40) != 0 || (manager->flags & SAILMANAGER_FLAG_8) != 0)
            work->timer = 0x63;
    }

    if ((manager->flags & SAILMANAGER_FLAG_8000) != 0 || (manager->flags & SAILMANAGER_FLAG_40000) != 0)
        work->timer = 0x63;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	bl SailManager__GetWork
	mov r2, #0x1000
	mov r1, #0
	mov r5, r0
	str r2, [sp]
	mov r4, #1
	str r4, [sp, #4]
	mov r4, #8
	ldr r0, =SailRetireEvent__Main
	mov r2, r1
	mov r3, r1
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r1, r4
	mov r0, #0
	mov r2, #8
	bl MIi_CpuClear16
	ldr r0, =gameState
	mov r1, #0
	strb r1, [r0, #0xdc]
	add r0, r5, #0x500
	ldrsh r0, [r0, #0xd0]
	sub r0, r0, #2
	mov r0, r0, lsl #0x10
	mov r0, r0, asr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #1
	movls r0, #0x63
	strls r0, [r4]
	add r0, r5, #0x500
	ldrsh r0, [r0, #0xd0]
	cmp r0, #0
	bne _0216EA48
	mov r0, #0x16
	str r0, [r4]
	ldr r0, [r5, #0x24]
	tst r0, #0x40
	bne _0216EA40
	tst r0, #8
	beq _0216EA48
_0216EA40:
	mov r0, #0x63
	str r0, [r4]
_0216EA48:
	ldr r0, [r5, #0x24]
	tst r0, #0x8000
	bne _0216EA60
	tst r0, #0x40000
	addeq sp, sp, #0xc
	ldmeqia sp!, {r4, r5, pc}
_0216EA60:
	mov r0, #0x63
	str r0, [r4]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Nothing to free.
NONMATCH_FUNC void SailHUDInitEvent__Destructor(Task *task)
{
#ifdef NON_MATCHING
    TaskGetWorkCurrent(SailHUDInitEvent);
    SailManager__GetWork();
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl GetCurrentTaskWork_
	bl SailManager__GetWork
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Runs the opening's state.
NONMATCH_FUNC void SailHUDInitEvent__Main(void)
{
#ifdef NON_MATCHING
    SailHUDInitEvent *work = TaskGetWorkCurrent(SailHUDInitEvent);

    if (work->state != NULL)
        work->state(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl GetCurrentTaskWork_
	ldr r1, [r0, #4]
	cmp r1, #0
	ldmeqia sp!, {r3, pc}
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Creates the opening's texts.
NONMATCH_FUNC void SailHUDInitEvent__SetupHUD(SailHUDInitEvent *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    work->state = SailHUDInitEvent__State_Finished;
    work->timer = 240;

    if (manager->isRivalRace != FALSE)
    {
        SailJetHUDText__Create(0);
        SailJetHUDText__Create(1);
        SailJetHUDTextVS__Create();
        SailJetHUDTouchPrompt__Create();
        SailJetHUDCountdown__Create();
    }
    else
    {
        SailHUDShipTitle__Create();
        if ((manager->flags & SAILMANAGER_FLAG_FREEZE_DAYTIME_TIMER) == 0)
            SailHUDReadyText__Create();

        if (GetGameLanguage() == OS_LANGUAGE_JAPANESE)
            SailHUDShipSubtitle__Create();
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl SailManager__GetWork
	ldr r2, =SailHUDInitEvent__State_Finished
	mov r1, #0xf0
	stmia r5, {r1, r2}
	mov r4, r0
	ldr r0, [r4, #0xc]
	cmp r0, #0
	beq _0216EAEC
	mov r0, #0
	bl SailJetHUDText__Create
	mov r0, #1
	bl SailJetHUDText__Create
	bl SailJetHUDTextVS__Create
	bl SailJetHUDTouchPrompt__Create
	bl SailJetHUDCountdown__Create
	ldmia sp!, {r3, r4, r5, pc}
_0216EAEC:
	bl SailHUDShipTitle__Create
	ldr r0, [r4, #0x24]
	tst r0, #0x1000
	bne _0216EB00
	bl SailHUDReadyText__Create
_0216EB00:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	addls pc, pc, r0, lsl #2
	b _0216EB38
_0216EB14:
	b _0216EB2C
	b _0216EB2C
	b _0216EB2C
	b _0216EB2C
	b _0216EB2C
	b _0216EB2C
_0216EB2C:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	b _0216EB3C
_0216EB38:
	mov r0, #1
_0216EB3C:
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, pc}
	bl SailHUDShipSubtitle__Create
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Ends the opening after its time.
NONMATCH_FUNC void SailHUDInitEvent__State_Finished(SailHUDInitEvent *work)
{
#ifdef NON_MATCHING
    if (--work->timer < 0)
        DestroyCurrentTask();
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0]
	subs r1, r1, #1
	str r1, [r0]
	ldmplia sp!, {r3, pc}
	bl DestroyCurrentTask
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Creates one of the race's two names.
NONMATCH_FUNC StageTask *SailJetHUDText__Create(s32 type)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(TASK_PRIORITY_UPDATE_LIST_START + 0x1010, TASK_GROUP(2));

    ObjObjectAction3dBACLoad(work, NULL, "sb_jet_logo_fix.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_112), SailManager__GetArchive());
    StageTask__SetAnimation(work, type + 1);
    work->obj_2dIn3d->ani.polygonAttr.polygonID = 40;
    work->displayFlag |= DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    SailJetHUDText__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r6, r0
	ldr r0, =0x00001010
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r0, #0x70
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbJetLogoFixBa
	stmia sp, {r3, r5}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	add r0, r6, #1
	mov r0, r0, lsl #0x10
	mov r1, r0, lsr #0x10
	mov r0, r4
	bl StageTask__SetAnimation
	ldr r3, [r4, #0x134]
	mov r1, #0x1000
	ldr r2, [r3, #0xf4]
	mov r0, r4
	bic r2, r2, #0x3f000000
	orr r2, r2, #0x28000000
	str r2, [r3, #0xf4]
	ldr r2, [r4, #0x20]
	orr r2, r2, #0x20000
	str r2, [r4, #0x20]
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	bl SailJetHUDText__SetupObject
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Places the name off its side of the screen.
NONMATCH_FUNC void SailJetHUDText__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 4;
    SetTaskState(work, SailJetHUDText__State_Enter);
    work->position.x = FLOAT_TO_FX32(360.0);
    work->position.y = FLOAT_TO_FX32(40.0);

    if (StageTask__GetAnimID(work) == 2)
    {
        work->position.x = -FLOAT_TO_FX32(104.0);
        work->position.y = FLOAT_TO_FX32(88.0);
        SailAudio__PlaySpatialSequence(NULL, 0x18, NULL);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r2, #4
	ldr r1, =SailJetHUDText__State_Enter
	str r2, [r4, #0x2c]
	str r1, [r4, #0xf4]
	mov r1, #0x168000
	str r1, [r4, #0x44]
	mov r1, #0x28000
	str r1, [r4, #0x48]
	bl StageTask__GetAnimID
	cmp r0, #2
	ldmneia sp!, {r4, pc}
	mov r1, #0x68000
	rsb r1, r1, #0
	mov r0, #0
	mov r2, r0
	str r1, [r4, #0x44]
	mov r3, #0x58000
	mov r1, #0x18
	str r3, [r4, #0x48]
	bl SailAudio__PlaySpatialSequence
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Slides the name in.
NONMATCH_FUNC void SailJetHUDText__State_Enter(StageTask *work)
{
#ifdef NON_MATCHING
    fx32 target;
    if (StageTask__GetAnimID(work) == 1)
        target = FLOAT_TO_FX32(24.0);
    else
        target = FLOAT_TO_FX32(112.0);

    if (work->userTimer != 0)
        work->userTimer--;
    else
        work->position.x = ObjShiftSet(work->position.x, target, 2, 0, 0x400);

    if (work->position.x == target)
        SailJetHUDText__StartExit(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl StageTask__GetAnimID
	cmp r0, #1
	moveq r4, #0x18000
	ldr r0, [r5, #0x2c]
	movne r4, #0x70000
	cmp r0, #0
	subne r0, r0, #1
	strne r0, [r5, #0x2c]
	bne _0216ECC4
	mov r0, #0x400
	str r0, [sp]
	ldr r0, [r5, #0x44]
	mov r1, r4
	mov r2, #2
	mov r3, #0
	bl ObjShiftSet
	str r0, [r5, #0x44]
_0216ECC4:
	ldr r0, [r5, #0x44]
	cmp r0, r4
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl SailJetHUDText__StartExit
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Holds the name still for a while.
NONMATCH_FUNC void SailJetHUDText__StartExit(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 24;
    SetTaskState(work, SailJetHUDText__State_Exit);
#else
    // clang-format off
	mov r2, #0x18
	ldr r1, =SailJetHUDText__State_Exit
	str r2, [r0, #0x2c]
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Slides the name out.
NONMATCH_FUNC void SailJetHUDText__State_Exit(StageTask *work)
{
#ifdef NON_MATCHING
    fx32 start;
    fx32 target;
    if (StageTask__GetAnimID(work) == 1)
    {
        start  = FLOAT_TO_FX32(24.0);
        target = -FLOAT_TO_FX32(96.0);
    }
    else
    {
        start  = FLOAT_TO_FX32(112.0);
        target = FLOAT_TO_FX32(352.0);
    }

    if (work->userTimer != 0)
        work->userTimer--;
    else
        work->position.x = ObjDiffSet(work->position.x, target, start, 1, 0, 0x400);

    if (work->position.x == target)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r4, r0
	bl StageTask__GetAnimID
	cmp r0, #1
	moveq r2, #0x18000
	subeq r5, r2, #0x78000
	ldr r0, [r4, #0x2c]
	movne r2, #0x70000
	movne r5, #0x160000
	cmp r0, #0
	subne r0, r0, #1
	strne r0, [r4, #0x2c]
	bne _0216ED50
	mov r0, #0
	str r0, [sp]
	mov r0, #0x400
	str r0, [sp, #4]
	ldr r0, [r4, #0x44]
	mov r1, r5
	mov r3, #1
	bl ObjDiffSet
	str r0, [r4, #0x44]
_0216ED50:
	ldr r0, [r4, #0x44]
	cmp r0, r5
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #4
	streq r0, [r4, #0x18]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Creates the race's "VS".
NONMATCH_FUNC StageTask *SailJetHUDTextVS__Create(void)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(TASK_PRIORITY_UPDATE_LIST_START + 0x1010, TASK_GROUP(2));

    ObjObjectAction3dBACLoad(work, NULL, "sb_jet_logo_fix.bac", 0x400, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_112), SailManager__GetArchive());
    StageTask__SetAnimation(work, 3);
    work->obj_2dIn3d->ani.polygonAttr.polygonID = 40;
    work->displayFlag |= DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    SailJetHUDTextVS__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	ldr r0, =0x00001010
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r0, #0x70
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	ldr r2, =0x0000FFFF
	mov r1, #0
	stmia sp, {r2, r5}
	str r0, [sp, #8]
	ldr r2, =aSbJetLogoFixBa
	mov r0, r4
	mov r3, #0x400
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, #3
	bl StageTask__SetAnimation
	ldr r3, [r4, #0x134]
	mov r1, #0x1000
	ldr r2, [r3, #0xf4]
	mov r0, r4
	bic r2, r2, #0x3f000000
	orr r2, r2, #0x28000000
	str r2, [r3, #0xf4]
	ldr r2, [r4, #0x20]
	orr r2, r2, #0x20000
	str r2, [r4, #0x20]
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	bl SailJetHUDTextVS__SetupObject
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Places the "VS", large and unseen.
NONMATCH_FUNC void SailJetHUDTextVS__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 10;
    SetTaskState(work, SailJetHUDTextVS__State_Enter);
    work->position.x = FLOAT_TO_FX32(128.0);
    work->position.y = FLOAT_TO_FX32(64.0);
    work->position.z = 1;
    work->scale.x    = 0x4000;
    work->scale.y    = 0x4000;
    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    work->userWork = 0x10000;
#else
    // clang-format off
	mov r2, #0xa
	ldr r1, =SailJetHUDTextVS__State_Enter
	str r2, [r0, #0x2c]
	str r1, [r0, #0xf4]
	mov r1, #0x80000
	str r1, [r0, #0x44]
	mov r1, #0x40000
	str r1, [r0, #0x48]
	mov r1, #1
	str r1, [r0, #0x4c]
	mov r1, #0x4000
	str r1, [r0, #0x38]
	str r1, [r0, #0x3c]
	ldr r2, [r0, #0x20]
	mov r1, #0x10000
	orr r2, r2, #0x20
	str r2, [r0, #0x20]
	str r1, [r0, #0x28]
	bx lr
// clang-format on
#endif
}

// Spins the "VS" into place, with a jolt.
NONMATCH_FUNC void SailJetHUDTextVS__State_Enter(StageTask *work)
{
#ifdef NON_MATCHING
    if (--work->userTimer < 0)
    {
        if (work->userTimer == -18)
        {
            work->shakeTimer = 0x8000;
            SailAudio__PlaySpatialSequence(NULL, 0x17, NULL);
        }

        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        work->scale.x  = ObjShiftSet(work->scale.x, FLOAT_TO_FX32(1.0), 2, 0x800, 0x80);
        work->scale.y  = ObjShiftSet(work->scale.x, FLOAT_TO_FX32(1.0), 2, 0x800, 0x80);
        work->userWork = ObjShiftSet(work->userWork, 0, 2, 0x3000, 0x80);
        work->dir.z    = work->userWork;
    }

    if (work->userTimer < -18 && work->dir.z == 0 && work->scale.x == FLOAT_TO_FX32(1.0))
        SailJetHUDTextVS__StartExit(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	ldr r0, [r4, #0x2c]
	subs r1, r0, #1
	str r1, [r4, #0x2c]
	bpl _0216EF10
	mvn r0, #0x11
	cmp r1, r0
	bne _0216EEA0
	mov r0, #0
	mov r3, #0x8000
	mov r2, r0
	mov r1, #0x17
	str r3, [r4, #4]
	bl SailAudio__PlaySpatialSequence
_0216EEA0:
	ldr r1, [r4, #0x20]
	mov r0, #0x80
	bic r1, r1, #0x20
	str r1, [r4, #0x20]
	str r0, [sp]
	ldr r0, [r4, #0x38]
	mov r1, #0x1000
	mov r2, #2
	mov r3, #0x800
	bl ObjShiftSet
	str r0, [r4, #0x38]
	mov r0, #0x80
	str r0, [sp]
	ldr r0, [r4, #0x38]
	mov r1, #0x1000
	mov r2, #2
	mov r3, #0x800
	bl ObjShiftSet
	str r0, [r4, #0x3c]
	mov r0, #0x80
	str r0, [sp]
	ldr r0, [r4, #0x28]
	mov r1, #0
	mov r2, #2
	mov r3, #0x3000
	bl ObjShiftSet
	str r0, [r4, #0x28]
	strh r0, [r4, #0x34]
_0216EF10:
	ldr r1, [r4, #0x2c]
	mvn r0, #0x11
	cmp r1, r0
	addge sp, sp, #4
	ldmgeia sp!, {r3, r4, pc}
	ldrh r0, [r4, #0x34]
	cmp r0, #0
	ldreq r0, [r4, #0x38]
	cmpeq r0, #0x1000
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, pc}
	mov r0, r4
	bl SailJetHUDTextVS__StartExit
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Holds the "VS" for a while.
NONMATCH_FUNC void SailJetHUDTextVS__StartExit(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 26;
    SetTaskState(work, SailJetHUDTextVS__State_Exit);
#else
    // clang-format off
	mov r2, #0x1a
	ldr r1, =SailJetHUDTextVS__State_Exit
	str r2, [r0, #0x2c]
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Fades the "VS" away.
NONMATCH_FUNC void SailJetHUDTextVS__State_Exit(StageTask *work)
{
#ifdef NON_MATCHING
    if (work->userTimer != 0)
    {
        work->userTimer--;
        return;
    }

    s32 alpha                               = work->obj_2dIn3d->ani.polygonAttr.alpha - 3;
    work->obj_2dIn3d->ani.polygonAttr.alpha = alpha;
    if (alpha < 1)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    }
#else
    // clang-format off
	ldr r1, [r0, #0x2c]
	cmp r1, #0
	subne r1, r1, #1
	strne r1, [r0, #0x2c]
	bxne lr
	ldr ip, [r0, #0x134]
	ldr r2, [ip, #0xf4]
	mov r1, r2, lsl #0xb
	mov r1, r1, lsr #0x1b
	sub r1, r1, #3
	bic r3, r2, #0x1f0000
	mov r2, r1, lsl #0x1b
	orr r2, r3, r2, lsr #11
	str r2, [ip, #0xf4]
	cmp r1, #1
	bxge lr
	ldr r1, [r0, #0x18]
	orr r1, r1, #4
	str r1, [r0, #0x18]
	ldr r1, [r0, #0x20]
	orr r1, r1, #0x20
	str r1, [r0, #0x20]
	bx lr
// clang-format on
#endif
}

// Creates the picture that shows how to use the touch screen.
NONMATCH_FUNC StageTask *SailJetHUDTouchPrompt__Create(void)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(TASK_PRIORITY_UPDATE_LIST_START + 0x1010, TASK_GROUP(2));

    ObjObjectAction3dBACLoad(work, NULL, "sb_jet_logo_fix.bac", 0x800, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_112), SailManager__GetArchive());
    StageTask__SetAnimation(work, 8);
    work->obj_2dIn3d->ani.polygonAttr.polygonID = 41;
    work->displayFlag |= DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    SailJetHUDTouchPrompt__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	ldr r0, =0x00001010
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r0, #0x70
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	ldr r2, =0x0000FFFF
	mov r1, #0
	stmia sp, {r2, r5}
	str r0, [sp, #8]
	ldr r2, =aSbJetLogoFixBa
	mov r0, r4
	mov r3, #0x800
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, #8
	bl StageTask__SetAnimation
	ldr r3, [r4, #0x134]
	mov r1, #0x1000
	ldr r2, [r3, #0xf4]
	mov r0, r4
	bic r2, r2, #0x3f000000
	orr r2, r2, #0x29000000
	str r2, [r3, #0xf4]
	ldr r2, [r4, #0x20]
	orr r2, r2, #0x20000
	str r2, [r4, #0x20]
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	bl SailJetHUDTouchPrompt__SetupObject
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Places the picture.
NONMATCH_FUNC void SailJetHUDTouchPrompt__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 28;
    SetTaskState(work, SailJetHUDTouchPrompt__State_Tap);
    work->position.x = FLOAT_TO_FX32(128.0);
    work->position.y = FLOAT_TO_FX32(64.0);
    work->position.z = -1;
    work->displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
#else
    // clang-format off
	mov r2, #0x1c
	ldr r1, =SailJetHUDTouchPrompt__State_Tap
	str r2, [r0, #0x2c]
	str r1, [r0, #0xf4]
	mov r1, #0x80000
	str r1, [r0, #0x44]
	mov r1, #0x40000
	str r1, [r0, #0x48]
	sub r1, r2, #0x1d
	str r1, [r0, #0x4c]
	ldr r1, [r0, #0x20]
	orr r1, r1, #4
	str r1, [r0, #0x20]
	bx lr
// clang-format on
#endif
}

// Pops the picture up with a few beats.
NONMATCH_FUNC void SailJetHUDTouchPrompt__State_Tap(StageTask *work)
{
#ifdef NON_MATCHING
    fx32 scale = FLOAT_TO_FX32(1.0);

    if (work->userTimer != 0)
    {
        work->userTimer--;
    }
    else
    {
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

        switch (work->userWork)
        {
            case 0:
                StageTask__SetAnimation(work, 4);
                work->displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
                // fallthrough
            case 1:
                scale = 0xC00;
                break;

            case 2:
            case 3:
                scale = 0x1200;
                break;
        }

        work->userWork++;
        work->scale.x = scale;
        work->scale.y = scale;
    }

    if (work->userWork > 5)
        SailJetHUDTouchPrompt__StartDemo(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x2c]
	mov r2, #0x1000
	cmp r1, #0
	subne r0, r1, #1
	strne r0, [r4, #0x2c]
	bne _0216F120
	ldr r1, [r4, #0x20]
	bic r1, r1, #0x20
	str r1, [r4, #0x20]
	ldr r1, [r4, #0x28]
	cmp r1, #3
	addls pc, pc, r1, lsl #2
	b _0216F10C
_0216F0DC:
	b _0216F0EC
	b _0216F100
	b _0216F108
	b _0216F108
_0216F0EC:
	mov r1, #4
	bl StageTask__SetAnimation
	ldr r0, [r4, #0x20]
	bic r0, r0, #4
	str r0, [r4, #0x20]
_0216F100:
	mov r2, #0xc00
	b _0216F10C
_0216F108:
	mov r2, #0x1200
_0216F10C:
	ldr r0, [r4, #0x28]
	add r0, r0, #1
	str r0, [r4, #0x28]
	str r2, [r4, #0x38]
	str r2, [r4, #0x3c]
_0216F120:
	ldr r0, [r4, #0x28]
	cmp r0, #5
	ldmlsia sp!, {r4, pc}
	mov r0, r4
	bl SailJetHUDTouchPrompt__StartDemo
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts showing the stroke to make.
NONMATCH_FUNC void SailJetHUDTouchPrompt__StartDemo(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 138;
    SetTaskState(work, SailJetHUDTouchPrompt__State_Demo);
    work->userWork = 10;
#else
    // clang-format off
	mov r2, #0x8a
	ldr r1, =SailJetHUDTouchPrompt__State_Demo
	str r2, [r0, #0x2c]
	str r1, [r0, #0xf4]
	mov r1, #0xa
	str r1, [r0, #0x28]
	bx lr
// clang-format on
#endif
}

// Shows the stroke a few times and fades away.
NONMATCH_FUNC void SailJetHUDTouchPrompt__State_Demo(StageTask *work)
{
#ifdef NON_MATCHING
    fx32 scale = FLOAT_TO_FX32(1.0);

    if (work->userTimer != 0)
    {
        work->userTimer--;

        switch (work->userTimer)
        {
            case 0x63:
                StageTask__SetAnimation(work, 8);
                work->displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
                break;

            case 0x5A:
                StageTask__SetAnimation(work, 4);
                work->displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;
                break;

            case 0x54:
            case 0x36:
            case 0x18:
                work->userWork = 0;
                break;
        }

        switch (work->userWork)
        {
            case 0:
            case 1:
                scale = 0xF00;
                break;

            case 2:
            case 3:
                scale = 0x1100;
                break;
        }

        work->userWork++;
        work->scale.x = scale;
        work->scale.y = scale;
    }
    else
    {
        s32 alpha                               = work->obj_2dIn3d->ani.polygonAttr.alpha - 10;
        work->obj_2dIn3d->ani.polygonAttr.alpha = alpha;
        if (alpha < 1)
        {
            work->flag |= STAGE_TASK_FLAG_DESTROYED;
            work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r1, [r5, #0x2c]
	mov r4, #0x1000
	cmp r1, #0
	beq _0216F234
	sub r1, r1, #1
	str r1, [r5, #0x2c]
	cmp r1, #0x54
	bgt _0216F1A0
	bge _0216F1E8
	cmp r1, #0x18
	bgt _0216F194
	beq _0216F1E8
	b _0216F1F0
_0216F194:
	cmp r1, #0x36
	beq _0216F1E8
	b _0216F1F0
_0216F1A0:
	cmp r1, #0x5a
	bgt _0216F1B0
	beq _0216F1D0
	b _0216F1F0
_0216F1B0:
	cmp r1, #0x63
	bne _0216F1F0
	mov r1, #8
	bl StageTask__SetAnimation
	ldr r0, [r5, #0x20]
	bic r0, r0, #4
	str r0, [r5, #0x20]
	b _0216F1F0
_0216F1D0:
	mov r1, #4
	bl StageTask__SetAnimation
	ldr r0, [r5, #0x20]
	bic r0, r0, #4
	str r0, [r5, #0x20]
	b _0216F1F0
_0216F1E8:
	mov r0, #0
	str r0, [r5, #0x28]
_0216F1F0:
	ldr r0, [r5, #0x28]
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	b _0216F21C
_0216F200:
	b _0216F210
	b _0216F210
	b _0216F218
	b _0216F218
_0216F210:
	mov r4, #0xf00
	b _0216F21C
_0216F218:
	mov r4, #0x1100
_0216F21C:
	ldr r0, [r5, #0x28]
	add r0, r0, #1
	str r0, [r5, #0x28]
	str r4, [r5, #0x38]
	str r4, [r5, #0x3c]
	ldmia sp!, {r3, r4, r5, pc}
_0216F234:
	ldr r3, [r5, #0x134]
	ldr r1, [r3, #0xf4]
	mov r0, r1, lsl #0xb
	mov r0, r0, lsr #0x1b
	sub r0, r0, #0xa
	bic r2, r1, #0x1f0000
	mov r1, r0, lsl #0x1b
	orr r1, r2, r1, lsr #11
	str r1, [r3, #0xf4]
	cmp r0, #1
	ldmgeia sp!, {r3, r4, r5, pc}
	ldr r0, [r5, #0x18]
	orr r0, r0, #4
	str r0, [r5, #0x18]
	ldr r0, [r5, #0x20]
	orr r0, r0, #0x20
	str r0, [r5, #0x20]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Creates the race's countdown.
NONMATCH_FUNC StageTask *SailJetHUDCountdown__Create(void)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(TASK_PRIORITY_UPDATE_LIST_START + 0x1010, TASK_GROUP(2));

    ObjObjectAction3dBACLoad(work, NULL, "sb_jet_logo_fix.bac", 0x900, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_112), SailManager__GetArchive());
    StageTask__SetAnimation(work, 7);
    work->obj_2dIn3d->ani.polygonAttr.polygonID = 40;
    work->displayFlag |= DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    SailJetHUDCountdown__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	ldr r0, =0x00001010
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r0, #0x70
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	ldr r2, =0x0000FFFF
	mov r1, #0
	stmia sp, {r2, r5}
	str r0, [sp, #8]
	ldr r2, =aSbJetLogoFixBa
	mov r0, r4
	mov r3, #0x900
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, #7
	bl StageTask__SetAnimation
	ldr r3, [r4, #0x134]
	mov r1, #0x1000
	ldr r2, [r3, #0xf4]
	mov r0, r4
	bic r2, r2, #0x3f000000
	orr r2, r2, #0x28000000
	str r2, [r3, #0xf4]
	ldr r2, [r4, #0x20]
	orr r2, r2, #0x20000
	str r2, [r4, #0x20]
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	bl SailJetHUDCountdown__SetupObject
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Waits, unseen, for the names to have their turn.
NONMATCH_FUNC void SailJetHUDCountdown__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 80;
    work->userWork  = 30;
    SetTaskState(work, SailJetHUDCountdown__State_Count);
    work->position.x = FLOAT_TO_FX32(128.0);
    work->position.y = FLOAT_TO_FX32(64.0);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    work->obj_2dIn3d->ani.polygonAttr.alpha = 1;
    work->scale.x = 0x2000;
    work->scale.y = 0x2000;
#else
    // clang-format off
	mov r1, #0x50
	str r1, [r0, #0x2c]
	mov r2, #0x1e
	ldr r1, =SailJetHUDCountdown__State_Count
	str r2, [r0, #0x28]
	str r1, [r0, #0xf4]
	mov r1, #0x80000
	str r1, [r0, #0x44]
	mov r1, #0x40000
	str r1, [r0, #0x48]
	ldr r2, [r0, #0x20]
	mov r1, #0x2000
	orr r2, r2, #0x20
	str r2, [r0, #0x20]
	ldr r3, [r0, #0x134]
	ldr r2, [r3, #0xf4]
	bic r2, r2, #0x1f0000
	orr r2, r2, #0x10000
	str r2, [r3, #0xf4]
	str r1, [r0, #0x38]
	str r1, [r0, #0x3c]
	bx lr
// clang-format on
#endif
}

// Counts down, a number for each second, and lets the player go.
NONMATCH_FUNC void SailJetHUDCountdown__State_Count(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    if (work->userTimer != 0)
    {
        if (--work->userTimer == 0)
            SailAudio__PlaySpatialSequence(NULL, 0x64, NULL);
        return;
    }

    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

    if (work->userWork != 0)
    {
        fx32 scale;
        if (work->userWork >= 0x16)
        {
            u16 alpha = (u32)(0x1F - work->userWork) << 2;
            if (alpha > 0x1F)
                alpha = 0x1F;
            work->obj_2dIn3d->ani.polygonAttr.alpha = alpha;
            scale                                   = ObjSpdUpSet(work->scale.x, -0x200, -0x1000);
        }
        else
        {
            scale                                   = FLOAT_TO_FX32(1.0);
            work->obj_2dIn3d->ani.polygonAttr.alpha = 0x1F;
        }
        work->scale.x = scale;
        work->scale.y = scale;

        switch (StageTask__GetAnimID(work))
        {
            case 5:
                if (work->userWork < 0x1A)
                    manager->flags &= ~SAILMANAGER_FLAG_100;
                if (work->userWork < 0x15)
                    manager->flags &= ~SAILMANAGER_FLAG_80;
                break;

            case 6:
                if (work->userWork < 5)
                    manager->flags |= SAILMANAGER_FLAG_80;
                break;
        }

        work->userWork--;
    }
    else
    {
        work->userWork                          = 30;
        work->obj_2dIn3d->ani.polygonAttr.alpha = 1;
        work->scale.x                           = 0x2000;
        work->scale.y                           = 0x2000;

        switch (StageTask__GetAnimID(work))
        {
            case 5:
                SailHUDGoText__Create();
                work->flag |= STAGE_TASK_FLAG_DESTROYED;
                SailAudio__PlaySpatialSequence(NULL, 0xD, NULL);
                break;

            case 6:
                SailAudio__PlaySpatialSequence(NULL, 0x64, NULL);
                StageTask__SetAnimation(work, 5);
                manager->flags |= SAILMANAGER_FLAG_100;
                break;

            case 7:
                SailAudio__PlaySpatialSequence(NULL, 0x64, NULL);
                StageTask__SetAnimation(work, 6);
                break;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl SailManager__GetWork
	ldr r1, [r5, #0x2c]
	mov r4, r0
	cmp r1, #0
	beq _0216F3B8
	subs r0, r1, #1
	str r0, [r5, #0x2c]
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, #0
	mov r2, r0
	mov r1, #0x64
	bl SailAudio__PlaySpatialSequence
	ldmia sp!, {r3, r4, r5, pc}
_0216F3B8:
	ldr r0, [r5, #0x20]
	bic r0, r0, #0x20
	str r0, [r5, #0x20]
	ldr r0, [r5, #0x28]
	cmp r0, #0
	beq _0216F4AC
	cmp r0, #0x16
	blo _0216F41C
	rsb r0, r0, #0x1f
	mov r0, r0, lsl #0x12
	mov ip, r0, lsr #0x10
	ldr r3, [r5, #0x134]
	cmp ip, #0x1f
	ldr r0, [r3, #0xf4]
	mov r1, #0x200
	movhi ip, #0x1f
	bic r2, r0, #0x1f0000
	mov r0, ip, lsl #0x1b
	orr r0, r2, r0, lsr #11
	rsb r1, r1, #0
	str r0, [r3, #0xf4]
	ldr r0, [r5, #0x38]
	sub r2, r1, #0xe00
	bl ObjSpdUpSet
	b _0216F434
_0216F41C:
	ldr r2, [r5, #0x134]
	mov r0, #0x1000
	ldr r1, [r2, #0xf4]
	bic r1, r1, #0x1f0000
	orr r1, r1, #0x1f0000
	str r1, [r2, #0xf4]
_0216F434:
	str r0, [r5, #0x38]
	str r0, [r5, #0x3c]
	mov r0, r5
	bl StageTask__GetAnimID
	cmp r0, #5
	beq _0216F458
	cmp r0, #6
	beq _0216F488
	b _0216F49C
_0216F458:
	ldr r0, [r5, #0x28]
	cmp r0, #0x1a
	ldrlo r0, [r4, #0x24]
	biclo r0, r0, #0x100
	strlo r0, [r4, #0x24]
	ldr r0, [r5, #0x28]
	cmp r0, #0x15
	bhs _0216F49C
	ldr r0, [r4, #0x24]
	bic r0, r0, #0x80
	str r0, [r4, #0x24]
	b _0216F49C
_0216F488:
	ldr r0, [r5, #0x28]
	cmp r0, #5
	ldrlo r0, [r4, #0x24]
	orrlo r0, r0, #0x80
	strlo r0, [r4, #0x24]
_0216F49C:
	ldr r0, [r5, #0x28]
	sub r0, r0, #1
	str r0, [r5, #0x28]
	ldmia sp!, {r3, r4, r5, pc}
_0216F4AC:
	mov r0, #0x1e
	str r0, [r5, #0x28]
	ldr r3, [r5, #0x134]
	mov r1, #0x2000
	ldr r2, [r3, #0xf4]
	mov r0, r5
	bic r2, r2, #0x1f0000
	orr r2, r2, #0x10000
	str r2, [r3, #0xf4]
	str r1, [r5, #0x38]
	str r1, [r5, #0x3c]
	bl StageTask__GetAnimID
	cmp r0, #5
	beq _0216F4F8
	cmp r0, #6
	beq _0216F520
	cmp r0, #7
	beq _0216F54C
	ldmia sp!, {r3, r4, r5, pc}
_0216F4F8:
	mov r0, r5
	bl SailHUDGoText__Create
	ldr r1, [r5, #0x18]
	mov r0, #0
	orr r3, r1, #4
	mov r2, r0
	mov r1, #0xd
	str r3, [r5, #0x18]
	bl SailAudio__PlaySpatialSequence
	ldmia sp!, {r3, r4, r5, pc}
_0216F520:
	mov r0, #0
	mov r2, r0
	mov r1, #0x64
	bl SailAudio__PlaySpatialSequence
	mov r0, r5
	mov r1, #5
	bl StageTask__SetAnimation
	ldr r0, [r4, #0x24]
	orr r0, r0, #0x100
	str r0, [r4, #0x24]
	ldmia sp!, {r3, r4, r5, pc}
_0216F54C:
	mov r0, #0
	mov r2, r0
	mov r1, #0x64
	bl SailAudio__PlaySpatialSequence
	mov r0, r5
	mov r1, #6
	bl StageTask__SetAnimation
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Creates the craft's name.
NONMATCH_FUNC StageTask *SailHUDShipTitle__Create(void)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(TASK_PRIORITY_UPDATE_LIST_START + 0x1010, TASK_GROUP(2));

    ObjObjectAction3dBACLoad(work, NULL, "sb_fix_title.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_40), SailManager__GetArchive());
    work->obj_2dIn3d->ani.polygonAttr.polygonID = 40;
    work->displayFlag |= DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    SailHUDShipTitle__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	ldr r0, =0x00001010
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r0, #0x28
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbFixTitleBac
	stmia sp, {r3, r5}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	ldr r3, [r4, #0x134]
	mov r1, #0x1000
	ldr r2, [r3, #0xf4]
	mov r0, r4
	bic r2, r2, #0x3f000000
	orr r2, r2, #0x28000000
	str r2, [r3, #0xf4]
	ldr r2, [r4, #0x20]
	orr r2, r2, #0x20000
	str r2, [r4, #0x20]
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	bl SailHUDShipTitle__SetupObject
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Places the name off the right of the screen.
NONMATCH_FUNC void SailHUDShipTitle__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 1;
    SetTaskState(work, SailHUDShipTitle__State_Enter);
    work->position.x = FLOAT_TO_FX32(360.0);
    work->position.y = FLOAT_TO_FX32(64.0);
#else
    // clang-format off
	mov r2, #1
	ldr r1, =SailHUDShipTitle__State_Enter
	str r2, [r0, #0x2c]
	str r1, [r0, #0xf4]
	mov r1, #0x168000
	str r1, [r0, #0x44]
	mov r1, #0x40000
	str r1, [r0, #0x48]
	bx lr
// clang-format on
#endif
}

// Slides the name in.
NONMATCH_FUNC void SailHUDShipTitle__State_Enter(StageTask *work)
{
#ifdef NON_MATCHING
    if (work->userTimer != 0)
        work->userTimer--;
    else
        work->position.x = ObjShiftSet(work->position.x, FLOAT_TO_FX32(128.0), 2, 0, 0x400);

    if (work->position.x == FLOAT_TO_FX32(128.0))
        SailHUDShipTitle__StartExit(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	ldr r0, [r4, #0x2c]
	cmp r0, #0
	subne r0, r0, #1
	strne r0, [r4, #0x2c]
	bne _0216F668
	mov r0, #0x400
	str r0, [sp]
	ldr r0, [r4, #0x44]
	mov r1, #0x80000
	mov r2, #2
	mov r3, #0
	bl ObjShiftSet
	str r0, [r4, #0x44]
_0216F668:
	ldr r0, [r4, #0x44]
	cmp r0, #0x80000
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, pc}
	mov r0, r4
	bl SailHUDShipTitle__StartExit
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Holds the name for a while.
NONMATCH_FUNC void SailHUDShipTitle__StartExit(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 32;
    SetTaskState(work, SailHUDShipTitle__State_Exit);
#else
    // clang-format off
	mov r2, #0x20
	ldr r1, =SailHUDShipTitle__State_Exit
	str r2, [r0, #0x2c]
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Slides the name out.
NONMATCH_FUNC void SailHUDShipTitle__State_Exit(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    if (work->userTimer != 0)
        work->userTimer--;
    else
        work->position.x = ObjDiffSet(work->position.x, -FLOAT_TO_FX32(96.0), FLOAT_TO_FX32(128.0), 1, 0, 0x400);

    if (work->position.x == -FLOAT_TO_FX32(96.0))
    {
        if ((manager->flags & SAILMANAGER_FLAG_FREEZE_DAYTIME_TIMER) != 0)
            manager->flags &= ~SAILMANAGER_FLAG_800;
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r5, r0
	bl SailManager__GetWork
	ldr r1, [r5, #0x2c]
	mov r4, r0
	cmp r1, #0
	subne r0, r1, #1
	strne r0, [r5, #0x2c]
	bne _0216F6F0
	mov r1, #0
	str r1, [sp]
	mov r0, #0x400
	str r0, [sp, #4]
	ldr r0, [r5, #0x44]
	sub r1, r1, #0x60000
	mov r2, #0x80000
	mov r3, #1
	bl ObjDiffSet
	str r0, [r5, #0x44]
_0216F6F0:
	mov r0, #0x60000
	ldr r1, [r5, #0x44]
	rsb r0, r0, #0
	cmp r1, r0
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0x24]
	tst r0, #0x1000
	bicne r0, r0, #0x800
	strne r0, [r4, #0x24]
	ldr r0, [r5, #0x18]
	orr r0, r0, #4
	str r0, [r5, #0x18]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Creates the line under the craft's name.
NONMATCH_FUNC StageTask *SailHUDShipSubtitle__Create(void)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(TASK_PRIORITY_UPDATE_LIST_START + 0x1010, TASK_GROUP(2));

    ObjObjectAction3dBACLoad(work, NULL, "sb_fix_title.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_40), SailManager__GetArchive());
    StageTask__SetAnimation(work, 1);
    work->obj_2dIn3d->ani.polygonAttr.polygonID = 40;
    work->displayFlag |= DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    SailHUDShipSubtitle__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	ldr r0, =0x00001010
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r0, #0x28
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbFixTitleBac
	stmia sp, {r3, r5}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, #1
	bl StageTask__SetAnimation
	ldr r3, [r4, #0x134]
	mov r1, #0x1000
	ldr r2, [r3, #0xf4]
	mov r0, r4
	bic r2, r2, #0x3f000000
	orr r2, r2, #0x28000000
	str r2, [r3, #0xf4]
	ldr r2, [r4, #0x20]
	orr r2, r2, #0x20000
	str r2, [r4, #0x20]
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	bl SailHUDShipSubtitle__SetupObject
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Places the line, unseen.
NONMATCH_FUNC void SailHUDShipSubtitle__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 14;
    SetTaskState(work, SailHUDShipSubtitle__State_FadeIn);
    work->position.x = FLOAT_TO_FX32(128.0);
    work->position.y = FLOAT_TO_FX32(112.0);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    work->obj_2dIn3d->ani.polygonAttr.alpha = 1;
#else
    // clang-format off
	mov r2, #0xe
	ldr r1, =SailHUDShipSubtitle__State_FadeIn
	str r2, [r0, #0x2c]
	str r1, [r0, #0xf4]
	mov r1, #0x80000
	str r1, [r0, #0x44]
	mov r1, #0x70000
	str r1, [r0, #0x48]
	ldr r1, [r0, #0x20]
	orr r1, r1, #0x20
	str r1, [r0, #0x20]
	ldr r1, [r0, #0x134]
	ldr r0, [r1, #0xf4]
	bic r0, r0, #0x1f0000
	orr r0, r0, #0x10000
	str r0, [r1, #0xf4]
	bx lr
// clang-format on
#endif
}

// Fades the line in.
NONMATCH_FUNC void SailHUDShipSubtitle__State_FadeIn(StageTask *work)
{
#ifdef NON_MATCHING
    if (work->userTimer != 0)
    {
        work->userTimer--;
        return;
    }

    work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
    if (work->obj_2dIn3d->ani.polygonAttr.alpha < 0x1F)
    {
        work->obj_2dIn3d->ani.polygonAttr.alpha += 3;
        if (work->obj_2dIn3d->ani.polygonAttr.alpha == 0x1F)
            SailHUDShipSubtitle__StartFadeOut(work);
    }
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x2c]
	cmp r1, #0
	subne r1, r1, #1
	strne r1, [r0, #0x2c]
	ldmneia sp!, {r3, pc}
	ldr r1, [r0, #0x20]
	bic r1, r1, #0x20
	str r1, [r0, #0x20]
	ldr r3, [r0, #0x134]
	ldr r2, [r3, #0xf4]
	mov r1, r2, lsl #0xb
	mov r1, r1, lsr #0x1b
	cmp r1, #0x1f
	ldmhsia sp!, {r3, pc}
	add r1, r1, #3
	bic r2, r2, #0x1f0000
	mov r1, r1, lsl #0x1b
	orr r1, r2, r1, lsr #11
	str r1, [r3, #0xf4]
	ldr r1, [r0, #0x134]
	ldr r1, [r1, #0xf4]
	mov r1, r1, lsl #0xb
	mov r1, r1, lsr #0x1b
	cmp r1, #0x1f
	ldmneia sp!, {r3, pc}
	bl SailHUDShipSubtitle__StartFadeOut
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Holds the line for a while.
NONMATCH_FUNC void SailHUDShipSubtitle__StartFadeOut(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 30;
    SetTaskState(work, SailHUDShipSubtitle__State_FadeOut);
#else
    // clang-format off
	mov r2, #0x1e
	ldr r1, =SailHUDShipSubtitle__State_FadeOut
	str r2, [r0, #0x2c]
	str r1, [r0, #0xf4]
	bx lr
// clang-format on
#endif
}

// Fades the line out.
NONMATCH_FUNC void SailHUDShipSubtitle__State_FadeOut(StageTask *work)
{
#ifdef NON_MATCHING
    if (work->userTimer != 0)
    {
        work->userTimer--;
        return;
    }

    if (work->obj_2dIn3d->ani.polygonAttr.alpha > 1)
    {
        work->obj_2dIn3d->ani.polygonAttr.alpha -= 3;
        if (work->obj_2dIn3d->ani.polygonAttr.alpha == 1)
            work->flag |= STAGE_TASK_FLAG_DESTROYED;
    }
#else
    // clang-format off
	ldr r1, [r0, #0x2c]
	cmp r1, #0
	subne r1, r1, #1
	strne r1, [r0, #0x2c]
	bxne lr
	ldr r3, [r0, #0x134]
	ldr r2, [r3, #0xf4]
	mov r1, r2, lsl #0xb
	mov r1, r1, lsr #0x1b
	cmp r1, #1
	bxls lr
	sub r1, r1, #3
	bic r2, r2, #0x1f0000
	mov r1, r1, lsl #0x1b
	orr r1, r2, r1, lsr #11
	str r1, [r3, #0xf4]
	ldr r1, [r0, #0x134]
	ldr r1, [r1, #0xf4]
	mov r1, r1, lsl #0xb
	mov r1, r1, lsr #0x1b
	cmp r1, #1
	ldreq r1, [r0, #0x18]
	orreq r1, r1, #4
	streq r1, [r0, #0x18]
	bx lr
// clang-format on
#endif
}

// Creates the "ready".
NONMATCH_FUNC StageTask *SailHUDReadyText__Create(void)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(TASK_PRIORITY_UPDATE_LIST_START + 0x1010, TASK_GROUP(2));

    ObjObjectAction3dBACLoad(work, NULL, "sb_logo_fix.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_41), SailManager__GetArchive());
    StageTask__SetAnimation(work, 0);
    work->obj_2dIn3d->ani.polygonAttr.polygonID = 40;
    work->displayFlag |= DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    SailHUDReadyText__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	ldr r0, =0x00001010
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r0, #0x29
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbLogoFixBac
	stmia sp, {r3, r5}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, #0
	bl StageTask__SetAnimation
	ldr r3, [r4, #0x134]
	mov r1, #0x1000
	ldr r2, [r3, #0xf4]
	mov r0, r4
	bic r2, r2, #0x3f000000
	orr r2, r2, #0x28000000
	str r2, [r3, #0xf4]
	ldr r2, [r4, #0x20]
	orr r2, r2, #0x20000
	str r2, [r4, #0x20]
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	bl SailHUDReadyText__SetupObject
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Creates the "go".
NONMATCH_FUNC StageTask *SailHUDGoText__Create(void)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(TASK_PRIORITY_UPDATE_LIST_START + 0x1010, TASK_GROUP(2));

    ObjObjectAction3dBACLoad(work, NULL, "sb_logo_fix.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_41), SailManager__GetArchive());
    StageTask__SetAnimation(work, 1);
    work->obj_2dIn3d->ani.polygonAttr.polygonID = 40;
    work->displayFlag |= DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    work->position.x                              = FLOAT_TO_FX32(128.0);
    work->position.y                              = FLOAT_TO_FX32(64.0);
    SailHUDReadyGoText__StartGo(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	ldr r0, =0x00001010
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r0, #0x29
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbLogoFixBac
	stmia sp, {r3, r5}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, #1
	bl StageTask__SetAnimation
	ldr r3, [r4, #0x134]
	mov r2, #0x1000
	ldr r0, [r3, #0xf4]
	mov r1, #0x80000
	bic r0, r0, #0x3f000000
	orr r0, r0, #0x28000000
	str r0, [r3, #0xf4]
	ldr r3, [r4, #0x20]
	mov r0, #0x40000
	orr r3, r3, #0x20000
	str r3, [r4, #0x20]
	str r2, [r4, #0x38]
	str r2, [r4, #0x3c]
	str r2, [r4, #0x40]
	str r1, [r4, #0x44]
	str r0, [r4, #0x48]
	mov r0, r4
	bl SailHUDReadyGoText__StartGo
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Places the "ready", flat and unseen.
NONMATCH_FUNC void SailHUDReadyText__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 72;
    work->userWork  = 20;
    SetTaskState(work, SailHUDReadyText__State_Ready);
    work->position.x = FLOAT_TO_FX32(128.0);
    work->position.y = FLOAT_TO_FX32(80.0);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    work->scale.y = 0;
    work->scale.x = 0x2000;
#else
    // clang-format off
	mov r1, #0x48
	str r1, [r0, #0x2c]
	mov r2, #0x14
	ldr r1, =SailHUDReadyText__State_Ready
	str r2, [r0, #0x28]
	str r1, [r0, #0xf4]
	mov r1, #0x80000
	str r1, [r0, #0x44]
	mov r1, #0x50000
	str r1, [r0, #0x48]
	ldr r2, [r0, #0x20]
	mov r1, #0
	orr r2, r2, #0x20
	str r2, [r0, #0x20]
	str r1, [r0, #0x3c]
	mov r1, #0x2000
	str r1, [r0, #0x38]
	bx lr
// clang-format on
#endif
}

// Unfolds the "ready", holds it, fades it and says go.
NONMATCH_FUNC void SailHUDReadyText__State_Ready(StageTask *work)
{
#ifdef NON_MATCHING
    if (work->userTimer != 0)
    {
        work->userTimer--;
    }
    else
    {
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        work->scale.y = ObjDiffSet(work->scale.y, FLOAT_TO_FX32(1.0), 0, 1, 0, 0x400);
        work->scale.x = ObjShiftSet(work->scale.x, FLOAT_TO_FX32(1.0), 1, 0, 0x800);
    }

    if (work->scale.y != FLOAT_TO_FX32(1.0))
        return;

    if (work->userWork != 0)
    {
        work->userWork--;
        return;
    }

    work->obj_2dIn3d->ani.polygonAttr.alpha -= 2;
    if (work->obj_2dIn3d->ani.polygonAttr.alpha < 2)
    {
        work->obj_2dIn3d->ani.polygonAttr.alpha = 0x1F;
        SailHUDReadyGoText__StartGo(work);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x2c]
	cmp r0, #0
	subne r0, r0, #1
	strne r0, [r4, #0x2c]
	bne _0216FB0C
	ldr r0, [r4, #0x20]
	mov r2, #0
	bic r0, r0, #0x20
	str r0, [r4, #0x20]
	str r2, [sp]
	mov r0, #0x400
	str r0, [sp, #4]
	ldr r0, [r4, #0x3c]
	mov r1, #0x1000
	mov r3, #1
	bl ObjDiffSet
	str r0, [r4, #0x3c]
	mov r0, #0x800
	str r0, [sp]
	ldr r0, [r4, #0x38]
	mov r1, #0x1000
	mov r2, #1
	mov r3, #0
	bl ObjShiftSet
	str r0, [r4, #0x38]
_0216FB0C:
	ldr r0, [r4, #0x3c]
	cmp r0, #0x1000
	addne sp, sp, #8
	ldmneia sp!, {r4, pc}
	ldr r0, [r4, #0x28]
	cmp r0, #0
	subne r0, r0, #1
	addne sp, sp, #8
	strne r0, [r4, #0x28]
	ldmneia sp!, {r4, pc}
	ldr r2, [r4, #0x134]
	ldr r1, [r2, #0xf4]
	mov r0, r1, lsl #0xb
	mov r0, r0, lsr #0x1b
	sub r0, r0, #2
	bic r1, r1, #0x1f0000
	mov r0, r0, lsl #0x1b
	orr r0, r1, r0, lsr #11
	str r0, [r2, #0xf4]
	ldr r2, [r4, #0x134]
	ldr r0, [r2, #0xf4]
	mov r1, r0, lsl #0xb
	mov r1, r1, lsr #0x1b
	cmp r1, #2
	addhs sp, sp, #8
	ldmhsia sp!, {r4, pc}
	bic r0, r0, #0x1f0000
	orr r1, r0, #0x1f0000
	mov r0, r4
	str r1, [r2, #0xf4]
	bl SailHUDReadyGoText__StartGo
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Lets the game start.
NONMATCH_FUNC void SailHUDReadyGoText__StartGo(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    manager->flags &= ~SAILMANAGER_FLAG_1;
    manager->flags &= ~SAILMANAGER_FLAG_800;

    work->obj_2dIn3d->ani.polygonAttr.alpha = 0x1F;
    work->scale.x                           = FLOAT_TO_FX32(1.0);
    work->scale.y                           = FLOAT_TO_FX32(1.0);
    work->userTimer                         = 16;
    work->userWork                          = 0;
    SetTaskState(work, SailHUDReadyGoText__State_Go);
    StageTask__SetAnimation(work, 1);
    work->shakeTimer = 0x8000;
    work->scale.x = work->scale.y = work->scale.z = 0xE00;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl SailManager__GetWork
	ldr r1, [r0, #0x24]
	mov r2, #0x1000
	bic r1, r1, #1
	bic r1, r1, #0x800
	str r1, [r0, #0x24]
	ldr ip, [r4, #0x134]
	mov r1, #0x10
	ldr r3, [ip, #0xf4]
	mov r0, #0
	bic r3, r3, #0x1f0000
	orr r3, r3, #0x1f0000
	str r3, [ip, #0xf4]
	str r2, [r4, #0x38]
	str r2, [r4, #0x3c]
	str r1, [r4, #0x2c]
	str r0, [r4, #0x28]
	ldr r2, =SailHUDReadyGoText__State_Go
	mov r0, r4
	mov r1, #1
	str r2, [r4, #0xf4]
	bl StageTask__SetAnimation
	mov r0, #0x8000
	str r0, [r4, #4]
	mov r0, #0xe00
	str r0, [r4, #0x38]
	str r0, [r4, #0x3c]
	str r0, [r4, #0x40]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Beats the "go" and fades it away.
NONMATCH_FUNC void SailHUDReadyGoText__State_Go(StageTask *work)
{
#ifdef NON_MATCHING
    if (work->userTimer != 0)
    {
        switch (work->userTimer)
        {
            case 16:
                work->scale.x = work->scale.y = work->scale.z = 0x1400;
                break;

            case 15:
                work->scale.x = work->scale.y = work->scale.z = 0x1200;
                break;

            case 14:
                work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
                break;
        }
        work->userTimer--;
        return;
    }

    s32 alpha                               = work->obj_2dIn3d->ani.polygonAttr.alpha - 3;
    work->obj_2dIn3d->ani.polygonAttr.alpha = alpha;
    if (alpha < 1)
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    }
#else
    // clang-format off
	ldr r1, [r0, #0x2c]
	cmp r1, #0
	beq _0216FC7C
	cmp r1, #0xe
	beq _0216FC5C
	cmp r1, #0xf
	beq _0216FC48
	cmp r1, #0x10
	bne _0216FC6C
	mov r1, #0x1400
	str r1, [r0, #0x38]
	str r1, [r0, #0x3c]
	str r1, [r0, #0x40]
	b _0216FC6C
_0216FC48:
	mov r1, #0x1200
	str r1, [r0, #0x38]
	str r1, [r0, #0x3c]
	str r1, [r0, #0x40]
	b _0216FC6C
_0216FC5C:
	mov r1, #0x1000
	str r1, [r0, #0x38]
	str r1, [r0, #0x3c]
	str r1, [r0, #0x40]
_0216FC6C:
	ldr r1, [r0, #0x2c]
	sub r1, r1, #1
	str r1, [r0, #0x2c]
	bx lr
_0216FC7C:
	ldr ip, [r0, #0x134]
	ldr r2, [ip, #0xf4]
	mov r1, r2, lsl #0xb
	mov r1, r1, lsr #0x1b
	sub r1, r1, #3
	bic r3, r2, #0x1f0000
	mov r2, r1, lsl #0x1b
	orr r2, r3, r2, lsr #11
	str r2, [ip, #0xf4]
	cmp r1, #1
	bxge lr
	ldr r1, [r0, #0x18]
	orr r1, r1, #4
	str r1, [r0, #0x18]
	ldr r1, [r0, #0x20]
	orr r1, r1, #0x20
	str r1, [r0, #0x20]
	bx lr
// clang-format on
#endif
}

// Lets the game go on if no message took over.
NONMATCH_FUNC void SailClearedEvent__Destructor(Task *task)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();
    StageTask *work      = TaskGetWork(task, StageTask);

    if ((work->userFlag & SAILCLEARED_FLAG_MESSAGE) == 0)
        manager->flags &= ~SAILMANAGER_FLAG_1;

    StageTask_Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl SailManager__GetWork
	mov r4, r0
	mov r0, r5
	bl GetTaskWork_
	ldr r0, [r0, #0x24]
	tst r0, #4
	ldreq r0, [r4, #0x24]
	biceq r0, r0, #1
	streq r0, [r4, #0x24]
	mov r0, r5
	bl StageTask_Destructor
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Creates the texts of the results, each following this one.
NONMATCH_FUNC void CreateSailHUDClearText(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    SetTaskState(work, SailHUDClearText__State_Count);
    work->userTimer = 0;
    work->userWork  = 1;

    if ((manager->flags & SAILMANAGER_FLAG_4000) == 0)
        SailHUDFinishText__Create(work, 2);

    SailHUDClearScoreText__Create(work);

    if (SailManager__GetShipType() == SHIP_JET)
        SailHUDClearTimeText__Create(work);

    SailHUDClearTextBackdrop__Create(work, 0);
    SailHUDClearTextBackdrop__Create(work, 1);
    SailHUDClearTextBackdrop__Create(work, 2);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl SailManager__GetWork
	ldr r2, =SailHUDClearText__State_Count
	mov r1, #0
	str r2, [r4, #0xf4]
	str r1, [r4, #0x2c]
	mov r1, #1
	str r1, [r4, #0x28]
	ldr r0, [r0, #0x24]
	tst r0, #0x4000
	bne _0216FD38
	mov r0, r4
	mov r1, #2
	bl SailHUDFinishText__Create
_0216FD38:
	mov r0, r4
	bl SailHUDClearScoreText__Create
	bl SailManager__GetShipType
	cmp r0, #0
	bne _0216FD54
	mov r0, r4
	bl SailHUDClearTimeText__Create
_0216FD54:
	mov r0, r4
	mov r1, #0
	bl SailHUDClearTextBackdrop__Create
	mov r0, r4
	mov r1, #1
	bl SailHUDClearTextBackdrop__Create
	mov r0, r4
	mov r1, #2
	bl SailHUDClearTextBackdrop__Create
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Plays the jingle, saves a record and shows that it is one.
NONMATCH_FUNC void SailHUDClearText__Finish(StageTask *work)
{
#ifdef NON_MATCHING
    if ((work->userFlag & SAILCLEARED_FLAG_FADE_SOUND) != 0)
    {
        SailAudio__FadeSequence(work->sequencePlayerPtr);
        work->userFlag &= ~SAILCLEARED_FLAG_FADE_SOUND;
    }

    if ((work->userFlag & SAILCLEARED_FLAG_MUSIC) == 0)
    {
        NNS_SndPlayerStopSeq(&gDefaultTrackPlayer, 0);
        PlayTrack(NULL, -1, -1, -1, 6);
        work->userTimer = 0x47;
        work->userFlag |= SAILCLEARED_FLAG_MUSIC;
    }

    if ((work->userFlag & SAILCLEARED_FLAG_SAVE) != 0)
    {
        if (SaveGame__SaveData(&saveGame, 0x20) == 2)
            SailManager__GetWork()->flags |= SAILMANAGER_FLAG_800000;
        work->userFlag &= ~SAILCLEARED_FLAG_SAVE;
    }

    if ((work->userFlag & SAILCLEARED_FLAG_NEW_RECORD) != 0)
    {
        SailHUDNewRecordIcon__Create(work);
        work->userFlag &= ~SAILCLEARED_FLAG_NEW_RECORD;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	ldr r0, [r4, #0x24]
	tst r0, #2
	beq _0216FDAC
	ldr r0, [r4, #0x138]
	bl SailAudio__FadeSequence
	ldr r0, [r4, #0x24]
	bic r0, r0, #2
	str r0, [r4, #0x24]
_0216FDAC:
	ldr r0, [r4, #0x24]
	tst r0, #0x20
	bne _0216FDF4
	ldr r0, =gDefaultTrackPlayer
	mov r1, #0
	bl NNS_SndPlayerStopSeq
	mov r0, #0
	sub r1, r0, #1
	mov ip, #6
	mov r2, r1
	mov r3, r1
	str ip, [sp]
	bl PlayTrack
	mov r0, #0x47
	str r0, [r4, #0x2c]
	ldr r0, [r4, #0x24]
	orr r0, r0, #0x20
	str r0, [r4, #0x24]
_0216FDF4:
	ldr r0, [r4, #0x24]
	tst r0, #8
	beq _0216FE30
	ldr r0, =saveGame
	mov r1, #0x20
	bl SaveGame__SaveData
	cmp r0, #2
	bne _0216FE24
	bl SailManager__GetWork
	ldr r1, [r0, #0x24]
	orr r1, r1, #0x800000
	str r1, [r0, #0x24]
_0216FE24:
	ldr r0, [r4, #0x24]
	bic r0, r0, #8
	str r0, [r4, #0x24]
_0216FE30:
	ldr r0, [r4, #0x24]
	tst r0, #0x10
	addeq sp, sp, #4
	ldmeqia sp!, {r3, r4, pc}
	mov r0, r4
	bl SailHUDNewRecordIcon__Create
	ldr r0, [r4, #0x24]
	bic r0, r0, #0x10
	str r0, [r4, #0x24]
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Waits while the numbers count up; a press finishes them, another goes on.
NONMATCH_FUNC void SailHUDClearText__State_Count(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    work->userTimer++;
    if (work->userTimer <= 4)
        return;

    if ((work->userFlag & SAILCLEARED_FLAG_MUSIC) == 0 && work->userTimer == 0x46)
    {
        SailAudio__PlaySpatialSequence(work->sequencePlayerPtr, 0x66, NULL);
        work->userFlag |= SAILCLEARED_FLAG_FADE_SOUND;
    }

    if (work->userTimer > 0x46)
        work->userTimer = 0x47;

    if (padInput.btnPress != 0 || TOUCH_HAS_PUSH(touchInput.flags) || (manager->flags & SAILMANAGER_FLAG_800000) != 0)
    {
        if (work->userWork == 0)
        {
            SailHUDClearText__StartExit(work);
            return;
        }

        SailHUDClearText__Finish(work);
        work->userFlag |= SAILCLEARED_FLAG_SKIPPED;
    }

    if (work->userWork != 0)
    {
        work->userWork = 0;
        return;
    }

    SailHUDClearText__Finish(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl SailManager__GetWork
	ldr r1, [r5, #0x2c]
	mov r4, r0
	add r1, r1, #1
	str r1, [r5, #0x2c]
	cmp r1, #4
	ldmleia sp!, {r3, r4, r5, pc}
	ldr r0, [r5, #0x24]
	tst r0, #0x20
	cmpeq r1, #0x46
	bne _0216FEB4
	ldr r0, [r5, #0x138]
	mov r1, #0x66
	mov r2, #0
	bl SailAudio__PlaySpatialSequence
	ldr r0, [r5, #0x24]
	orr r0, r0, #2
	str r0, [r5, #0x24]
_0216FEB4:
	ldr r0, [r5, #0x2c]
	cmp r0, #0x46
	movgt r0, #0x47
	strgt r0, [r5, #0x2c]
	ldr r0, =padInput
	ldrh r0, [r0, #4]
	cmp r0, #0
	bne _0216FEF0
	ldr r0, =touchInput
	ldrh r0, [r0, #0x12]
	tst r0, #4
	bne _0216FEF0
	ldr r0, [r4, #0x24]
	tst r0, #0x800000
	beq _0216FF18
_0216FEF0:
	ldr r0, [r5, #0x28]
	cmp r0, #0
	mov r0, r5
	bne _0216FF08
	bl SailHUDClearText__StartExit
	ldmia sp!, {r3, r4, r5, pc}
_0216FF08:
	bl SailHUDClearText__Finish
	ldr r0, [r5, #0x24]
	orr r0, r0, #1
	str r0, [r5, #0x24]
_0216FF18:
	ldr r0, [r5, #0x28]
	cmp r0, #0
	movne r0, #0
	strne r0, [r5, #0x28]
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r5
	bl SailHUDClearText__Finish
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Tells the results that a number is still moving.
NONMATCH_FUNC void SailHUDClearText__CountSettled(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *parent = work->parentObj;

    if (parent != NULL && parent->state == (StageTaskState)SailHUDClearText__State_Count)
        parent->userWork++;
#else
    // clang-format off
	ldr r2, [r0, #0x11c]
	cmp r2, #0
	bxeq lr
	ldr r1, [r2, #0xf4]
	ldr r0, =SailHUDClearText__State_Count
	cmp r1, r0
	ldreq r0, [r2, #0x28]
	addeq r0, r0, #1
	streq r0, [r2, #0x28]
	bx lr
// clang-format on
#endif
}

// Whether the player cut the counting short.
NONMATCH_FUNC BOOL SailHUDClearText__IsSkipped(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *parent = work->parentObj;

    if (parent != NULL && (parent->userFlag & SAILCLEARED_FLAG_SKIPPED) != 0)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	ldr r0, [r0, #0x11c]
	cmp r0, #0
	beq _0216FF88
	ldr r0, [r0, #0x24]
	tst r0, #1
	movne r0, #1
	bxne lr
_0216FF88:
	mov r0, #0
	bx lr
// clang-format on
#endif
}

// Starts leaving the results.
NONMATCH_FUNC void SailHUDClearText__StartExit(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailHUDClearText__State_Exit);
    work->userTimer = 24;
#else
    // clang-format off
	ldr r2, =SailHUDClearText__State_Exit
	mov r1, #0x18
	str r2, [r0, #0xf4]
	str r1, [r0, #0x2c]
	bx lr
// clang-format on
#endif
}

// Leaves the results, to a message where there is one.
NONMATCH_FUNC void SailHUDClearText__State_Exit(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    if (--work->userTimer >= 0 && padInput.btnPress == 0 && !TOUCH_HAS_PUSH(touchInput.flags))
        return;

    work->flag |= STAGE_TASK_FLAG_DESTROYED;

    BOOL isRivalRace = manager->isRivalRace;
    if (isRivalRace == FALSE && manager->missionType <= MISSION_TYPE_TRAINING)
    {
        SailArriveMessage__Create();
        work->userFlag |= SAILCLEARED_FLAG_MESSAGE;
        return;
    }

    if ((manager->flags & SAILMANAGER_FLAG_800000) != 0)
        return;

    if (manager->missionType == MISSION_TYPE_REACH_GOAL && gameState.clearedMission != FALSE)
        return;

    if (isRivalRace != FALSE && gameState.saveFile.chaosEmeraldID <= 6 && !SaveGame__HasChaosEmerald(&saveGame.chart, gameState.saveFile.chaosEmeraldID))
        return;

    if (manager->missionType == MISSION_TYPE_REACH_GOAL)
        return;

    SailArriveMessageOptionFail__Create();
    work->userFlag |= SAILCLEARED_FLAG_MESSAGE;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl SailManager__GetWork
	ldr r1, [r5, #0x2c]
	mov r4, r0
	subs r0, r1, #1
	str r0, [r5, #0x2c]
	ldr r1, =gameState
	bmi _0216FFEC
	ldr r0, =padInput
	ldrh r0, [r0, #4]
	cmp r0, #0
	bne _0216FFEC
	ldr r0, =touchInput
	ldrh r0, [r0, #0x12]
	tst r0, #4
	ldmeqia sp!, {r3, r4, r5, pc}
_0216FFEC:
	ldr r0, [r5, #0x18]
	orr r0, r0, #4
	str r0, [r5, #0x18]
	ldr r2, [r4, #0xc]
	cmp r2, #0
	bne _02170024
	ldrh r0, [r4, #0x12]
	cmp r0, #1
	bhi _02170024
	bl SailArriveMessage__Create
	ldr r0, [r5, #0x24]
	orr r0, r0, #4
	str r0, [r5, #0x24]
	ldmia sp!, {r3, r4, r5, pc}
_02170024:
	ldr r0, [r4, #0x24]
	tst r0, #0x800000
	ldmneia sp!, {r3, r4, r5, pc}
	ldrh r0, [r4, #0x12]
	cmp r0, #6
	bne _02170048
	ldr r0, [r1, #0x7c]
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, pc}
_02170048:
	cmp r2, #0
	beq _0217006C
	ldrb r1, [r1, #0x150]
	cmp r1, #6
	bhi _0217006C
	ldr r0, =saveGame+0x000001D0
	bl SaveGame__HasChaosEmerald
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
_0217006C:
	ldrh r0, [r4, #0x12]
	cmp r0, #6
	ldmeqia sp!, {r3, r4, r5, pc}
	bl SailArriveMessageOptionFail__Create
	ldr r0, [r5, #0x24]
	orr r0, r0, #4
	str r0, [r5, #0x24]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Creates the score's line.
NONMATCH_FUNC StageTask *SailHUDClearScoreText__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(TASK_PRIORITY_UPDATE_LIST_START + 0x1010, TASK_GROUP(2));

    ObjObjectAction3dBACLoad(work, NULL, "sb_fix_clear.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_45), SailManager__GetArchive());
    StageTask__SetAnimation(work, 1);
    work->obj_2dIn3d->ani.polygonAttr.polygonID = 40;
    work->displayFlag |= DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    StageTask__SetParent(work, parent, 0);
    SailHUDClearScoreText__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r6, r0
	ldr r0, =0x00001010
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r0, #0x2d
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbFixClearBac
	stmia sp, {r3, r5}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, #1
	bl StageTask__SetAnimation
	ldr ip, [r4, #0x134]
	mov r3, #0x1000
	ldr r2, [ip, #0xf4]
	mov r1, r6
	bic r2, r2, #0x3f000000
	orr r2, r2, #0x28000000
	str r2, [ip, #0xf4]
	ldr ip, [r4, #0x20]
	mov r0, r4
	orr ip, ip, #0x20000
	str ip, [r4, #0x20]
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	mov r2, #0
	str r3, [r4, #0x40]
	bl StageTask__SetParent
	mov r0, r4
	bl SailHUDClearScoreText__SetupObject
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Places the score's line off the screen.
NONMATCH_FUNC void SailHUDClearScoreText__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 48;
    SetTaskState(work, SailHUDClearScoreText__State_Enter);
    work->position.x = FLOAT_TO_FX32(360.0);
    work->position.y = FLOAT_TO_FX32(32.0);

    if (SailManager__GetShipType() == SHIP_JET)
        work->position.y = FLOAT_TO_FX32(56.0);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0x30
	ldr r0, =SailHUDClearScoreText__State_Enter
	str r1, [r4, #0x2c]
	str r0, [r4, #0xf4]
	mov r0, #0x168000
	str r0, [r4, #0x44]
	mov r0, #0x20000
	str r0, [r4, #0x48]
	bl SailManager__GetShipType
	cmp r0, #0
	moveq r0, #0x38000
	streq r0, [r4, #0x48]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Slides the score's line in.
NONMATCH_FUNC void SailHUDClearScoreText__State_Enter(StageTask *work)
{
#ifdef NON_MATCHING
    SailHUDClearText__CountSettled(work);

    if (work->userTimer != 0)
        work->userTimer--;
    else
        work->position.x = ObjShiftSet(work->position.x, FLOAT_TO_FX32(128.0), 2, 0, 0x800);

    if (SailHUDClearText__IsSkipped(work))
        work->position.x = FLOAT_TO_FX32(128.0);

    if (work->position.x == FLOAT_TO_FX32(128.0))
        SailHUDClearScoreText__StartCount(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	bl SailHUDClearText__CountSettled
	ldr r0, [r4, #0x2c]
	cmp r0, #0
	subne r0, r0, #1
	strne r0, [r4, #0x2c]
	bne _021701D4
	mov r0, #0x800
	str r0, [sp]
	ldr r0, [r4, #0x44]
	mov r1, #0x80000
	mov r2, #2
	mov r3, #0
	bl ObjShiftSet
	str r0, [r4, #0x44]
_021701D4:
	mov r0, r4
	bl SailHUDClearText__IsSkipped
	cmp r0, #0
	movne r0, #0x80000
	strne r0, [r4, #0x44]
	ldr r0, [r4, #0x44]
	cmp r0, #0x80000
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, pc}
	mov r0, r4
	bl SailHUDClearScoreText__StartCount
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Starts counting the score.
NONMATCH_FUNC void SailHUDClearScoreText__StartCount(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailHUDClearScoreText__State_Count);
    work->userWork = 0;
#else
    // clang-format off
	ldr r2, =SailHUDClearScoreText__State_Count
	mov r1, #0
	str r2, [r0, #0xf4]
	str r1, [r0, #0x28]
	bx lr
// clang-format on
#endif
}

// Counts the score up.
NONMATCH_FUNC void SailHUDClearScoreText__State_Count(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    SailPlayer *player = NULL;
    if (manager->sailPlayer != NULL)
        player = GetStageTaskWorker(manager->sailPlayer, SailPlayer);

    if (player != NULL)
    {
        if (work->userWork != player->score)
            SailHUDClearText__CountSettled(work);

        work->userWork = ObjShiftSet(work->userWork, player->score, 4, 0, 0);

        if (SailHUDClearText__IsSkipped(work))
            work->userWork = player->score;
    }

    u32 digits;
    SailHUD__GetScore(&digits, work->userWork, 100000000);

    s16 i     = 7;
    s32 shift = 28;
    do
    {
        if ((digits & (0xF << shift)) != 0)
            break;
        i--;
        shift -= 4;
    } while (i > 0);

    SailHUD__Func_2174A94(digits, (s16)(i * 5 + (work->position.x >> 12) - 6), (s16)((work->position.y >> 12) + 12), 0, 0);

    StageTask *parent = work->parentObj;
    if (parent != NULL && parent->state == (StageTaskState)SailHUDClearText__State_Exit)
        SailHUDClearScoreText__StartExit(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r4, r0
	bl SailManager__GetWork
	ldr r0, [r0, #0x70]
	mov r5, #0
	cmp r0, #0
	ldrne r5, [r0, #0x124]
	cmp r5, #0
	beq _02170290
	ldr r1, [r4, #0x28]
	ldr r0, [r5, #0x1a8]
	cmp r1, r0
	beq _02170260
	mov r0, r4
	bl SailHUDClearText__CountSettled
_02170260:
	mov r3, #0
	str r3, [sp]
	ldr r0, [r4, #0x28]
	ldr r1, [r5, #0x1a8]
	mov r2, #4
	bl ObjShiftSet
	str r0, [r4, #0x28]
	mov r0, r4
	bl SailHUDClearText__IsSkipped
	cmp r0, #0
	ldrne r0, [r5, #0x1a8]
	strne r0, [r4, #0x28]
_02170290:
	ldr r1, [r4, #0x28]
	ldr r2, =0x05F5E100
	add r0, sp, #4
	bl SailHUD__GetScore
	ldr r0, [sp, #4]
	mov r5, #7
	mov r3, #0x1c
	mov r2, #0xf
_021702B0:
	tst r0, r2, lsl r3
	bne _021702D0
	sub r1, r5, #1
	mov r1, r1, lsl #0x10
	mov r5, r1, asr #0x10
	cmp r5, #0
	sub r3, r3, #4
	bgt _021702B0
_021702D0:
	mov r3, #0
	str r3, [sp]
	ldr r1, [r4, #0x48]
	ldr ip, [r4, #0x44]
	add r2, r5, r5, lsl #2
	add r2, r2, ip, asr #12
	mov r1, r1, asr #0xc
	sub ip, r2, #6
	add r2, r1, #0xc
	mov r1, ip, lsl #0x10
	mov r2, r2, lsl #0x10
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	bl SailHUD__Func_2174A94
	ldr r0, [r4, #0x11c]
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r1, [r0, #0xf4]
	ldr r0, =SailHUDClearText__State_Exit
	cmp r1, r0
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r4
	bl SailHUDClearScoreText__StartExit
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Keeps the final score's digits and starts to leave.
NONMATCH_FUNC void SailHUDClearScoreText__StartExit(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    SailPlayer *player = NULL;
    if (manager->sailPlayer != NULL)
        player = GetStageTaskWorker(manager->sailPlayer, SailPlayer);

    if (player != NULL)
        SailHUD__GetScore(&work->userWork, player->score, 100000000);

    work->userTimer = 32;
    SetTaskState(work, SailHUDClearScoreText__State_Exit);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl SailManager__GetWork
	ldr r0, [r0, #0x70]
	mov r1, #0
	cmp r0, #0
	ldrne r1, [r0, #0x124]
	cmp r1, #0
	beq _02170378
	ldr r1, [r1, #0x1a8]
	ldr r2, =0x05F5E100
	add r0, r4, #0x28
	bl SailHUD__GetScore
_02170378:
	mov r1, #0x20
	ldr r0, =SailHUDClearScoreText__State_Exit
	str r1, [r4, #0x2c]
	str r0, [r4, #0xf4]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Slides the score's line out.
NONMATCH_FUNC void SailHUDClearScoreText__State_Exit(StageTask *work)
{
#ifdef NON_MATCHING
    work->position.x = ObjDiffSet(work->position.x, -FLOAT_TO_FX32(96.0), FLOAT_TO_FX32(128.0), 1, 0, 0x1000);

    u32 digits = work->userWork;
    u16 i      = 7;
    do
    {
        if ((digits & (0xF << (i * 4))) != 0)
            break;
        i--;
    } while (i != 0);

    if (i == 0)
        i--;

    SailHUD__Func_2174A94(digits, (s16)(i * 5 + (work->position.x >> 12) - 6), (s16)((work->position.y >> 12) + 12), 0, 0);

    if (work->position.x == -FLOAT_TO_FX32(96.0))
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r2, #0
	str r2, [sp]
	mov r1, #0x1000
	str r1, [sp, #4]
	mov r4, r0
	ldr r0, [r4, #0x44]
	sub r1, r1, #0x61000
	mov r2, #0x80000
	mov r3, #1
	bl ObjDiffSet
	str r0, [r4, #0x44]
	ldr r0, [r4, #0x28]
	mov lr, #7
	mov r2, #0xf
_021703D4:
	mov r1, lr, lsl #2
	tst r0, r2, lsl r1
	bne _021703F0
	sub r1, lr, #1
	mov r1, r1, lsl #0x10
	movs lr, r1, lsr #0x10
	bne _021703D4
_021703F0:
	cmp lr, #0
	subeq r1, lr, #1
	mov r3, #0
	moveq r1, r1, lsl #0x10
	str r3, [sp]
	moveq lr, r1, lsr #0x10
	ldr r1, [r4, #0x48]
	ldr ip, [r4, #0x44]
	add r2, lr, lr, lsl #2
	add r2, r2, ip, asr #12
	mov r1, r1, asr #0xc
	sub ip, r2, #6
	add r2, r1, #0xc
	mov r1, ip, lsl #0x10
	mov r2, r2, lsl #0x10
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	bl SailHUD__Func_2174A94
	mov r0, #0x60000
	ldr r1, [r4, #0x44]
	rsb r0, r0, #0
	cmp r1, r0
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #4
	streq r0, [r4, #0x18]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Creates the time's line.
NONMATCH_FUNC StageTask *SailHUDClearTimeText__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(TASK_PRIORITY_UPDATE_LIST_START + 0x1010, TASK_GROUP(2));

    ObjObjectAction3dBACLoad(work, NULL, "sb_fix_clear.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_45), SailManager__GetArchive());
    StageTask__SetAnimation(work, 0);
    work->obj_2dIn3d->ani.polygonAttr.polygonID = 40;
    work->displayFlag |= DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    StageTask__SetParent(work, parent, 0);
    SailHUDClearTimeText__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0xc
	mov r6, r0
	ldr r0, =0x00001010
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r0, #0x2d
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbFixClearBac
	stmia sp, {r3, r5}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, #0
	bl StageTask__SetAnimation
	ldr ip, [r4, #0x134]
	mov r3, #0x1000
	ldr r2, [ip, #0xf4]
	mov r1, r6
	bic r2, r2, #0x3f000000
	orr r2, r2, #0x28000000
	str r2, [ip, #0xf4]
	ldr ip, [r4, #0x20]
	mov r0, r4
	orr ip, ip, #0x20000
	str ip, [r4, #0x20]
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	mov r2, #0
	str r3, [r4, #0x40]
	bl StageTask__SetParent
	mov r0, r4
	bl SailHUDClearTimeText__SetupObject
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Places the time's line off the screen.
NONMATCH_FUNC void SailHUDClearTimeText__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 40;
    SetTaskState(work, SailHUDClearTimeText__State_Enter);
    work->position.x = FLOAT_TO_FX32(360.0);
    work->position.y = FLOAT_TO_FX32(16.0);
#else
    // clang-format off
	mov r2, #0x28
	ldr r1, =SailHUDClearTimeText__State_Enter
	str r2, [r0, #0x2c]
	str r1, [r0, #0xf4]
	mov r1, #0x168000
	str r1, [r0, #0x44]
	mov r1, #0x10000
	str r1, [r0, #0x48]
	bx lr
// clang-format on
#endif
}

// Slides the time's line in.
NONMATCH_FUNC void SailHUDClearTimeText__State_Enter(StageTask *work)
{
#ifdef NON_MATCHING
    SailHUDClearText__CountSettled(work);

    if (work->userTimer != 0)
        work->userTimer--;
    else
        work->position.x = ObjShiftSet(work->position.x, FLOAT_TO_FX32(128.0), 2, 0, 0x800);

    if (SailHUDClearText__IsSkipped(work))
        work->position.x = FLOAT_TO_FX32(128.0);

    if (work->position.x == FLOAT_TO_FX32(128.0))
        SailHUDClearTimeText__StartCount(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	bl SailHUDClearText__CountSettled
	ldr r0, [r4, #0x2c]
	cmp r0, #0
	subne r0, r0, #1
	strne r0, [r4, #0x2c]
	bne _0217057C
	mov r0, #0x800
	str r0, [sp]
	ldr r0, [r4, #0x44]
	mov r1, #0x80000
	mov r2, #2
	mov r3, #0
	bl ObjShiftSet
	str r0, [r4, #0x44]
_0217057C:
	mov r0, r4
	bl SailHUDClearText__IsSkipped
	cmp r0, #0
	movne r0, #0x80000
	strne r0, [r4, #0x44]
	ldr r0, [r4, #0x44]
	cmp r0, #0x80000
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, pc}
	mov r0, r4
	bl SailHUDClearTimeText__StartCount
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Starts counting the time.
NONMATCH_FUNC void SailHUDClearTimeText__StartCount(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailHUDClearTimeText__State_Count);
    work->userWork = 0;
#else
    // clang-format off
	ldr r2, =SailHUDClearTimeText__State_Count
	mov r1, #0
	str r2, [r0, #0xf4]
	str r1, [r0, #0x28]
	bx lr
// clang-format on
#endif
}

// Counts the time up.
NONMATCH_FUNC void SailHUDClearTimeText__State_Count(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    if (work->userWork != manager->stageTimer)
        SailHUDClearText__CountSettled(work);

    work->userWork = ObjShiftSet(work->userWork, manager->stageTimer, 4, 0, 0);

    if (SailHUDClearText__IsSkipped(work))
        work->userWork = manager->stageTimer;

    s32 digits;
    GetSailUnknownValue(&digits, work->userWork);
    SailHUD__Func_2174A94(digits, (s16)((work->position.x >> 12) + 20), (s16)((work->position.y >> 12) + 12), 5, 4);

    StageTask *parent = work->parentObj;
    if (parent != NULL && parent->state == (StageTaskState)SailHUDClearText__State_Exit)
        SailHUDClearTimeText__StartExit(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r4, r0
	bl SailManager__GetWork
	mov r5, r0
	ldr r1, [r4, #0x28]
	ldr r0, [r5, #0x20]
	cmp r1, r0
	beq _021705F4
	mov r0, r4
	bl SailHUDClearText__CountSettled
_021705F4:
	mov r3, #0
	str r3, [sp]
	ldr r0, [r4, #0x28]
	ldr r1, [r5, #0x20]
	mov r2, #4
	bl ObjShiftSet
	str r0, [r4, #0x28]
	mov r0, r4
	bl SailHUDClearText__IsSkipped
	cmp r0, #0
	ldrne r0, [r5, #0x20]
	strne r0, [r4, #0x28]
	ldr r1, [r4, #0x28]
	add r0, sp, #4
	bl GetSailUnknownValue
	mov r0, #4
	str r0, [sp]
	ldr r1, [r4, #0x44]
	ldr r0, [r4, #0x48]
	mov r1, r1, asr #0xc
	mov r0, r0, asr #0xc
	add r1, r1, #0x14
	add r0, r0, #0xc
	mov r2, r0, lsl #0x10
	mov r1, r1, lsl #0x10
	ldr r0, [sp, #4]
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	mov r3, #5
	bl SailHUD__Func_2174A94
	ldr r0, [r4, #0x11c]
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r1, [r0, #0xf4]
	ldr r0, =SailHUDClearText__State_Exit
	cmp r1, r0
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r4
	bl SailHUDClearTimeText__StartExit
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Keeps the final time's digits and starts to leave.
NONMATCH_FUNC void SailHUDClearTimeText__StartExit(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    GetSailUnknownValue((s32 *)&work->userWork, manager->stageTimer);
    work->userTimer = 2;
    SetTaskState(work, SailHUDClearTimeText__State_Exit);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl SailManager__GetWork
	ldr r1, [r0, #0x20]
	add r0, r4, #0x28
	bl GetSailUnknownValue
	mov r1, #2
	ldr r0, =SailHUDClearTimeText__State_Exit
	str r1, [r4, #0x2c]
	str r0, [r4, #0xf4]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Slides the time's line out.
NONMATCH_FUNC void SailHUDClearTimeText__State_Exit(StageTask *work)
{
#ifdef NON_MATCHING
    if (--work->userTimer < 0)
        work->position.x = ObjDiffSet(work->position.x, -FLOAT_TO_FX32(96.0), FLOAT_TO_FX32(128.0), 1, 0, 0x1000);

    SailHUD__Func_2174A94(work->userWork, (s16)((work->position.x >> 12) + 20), (s16)((work->position.y >> 12) + 12), 5, 4);

    if (work->position.x == -FLOAT_TO_FX32(96.0))
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x2c]
	subs r0, r0, #1
	str r0, [r4, #0x2c]
	bpl _02170714
	mov r0, #0
	mov r1, #0x1000
	stmia sp, {r0, r1}
	ldr r0, [r4, #0x44]
	sub r1, r1, #0x61000
	mov r2, #0x80000
	mov r3, #1
	bl ObjDiffSet
	str r0, [r4, #0x44]
_02170714:
	mov r0, #4
	str r0, [sp]
	ldr r1, [r4, #0x44]
	ldr r0, [r4, #0x48]
	mov r1, r1, asr #0xc
	mov r0, r0, asr #0xc
	add r1, r1, #0x14
	add r0, r0, #0xc
	mov r2, r0, lsl #0x10
	mov r1, r1, lsl #0x10
	ldr r0, [r4, #0x28]
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	mov r3, #5
	bl SailHUD__Func_2174A94
	mov r0, #0x60000
	ldr r1, [r4, #0x44]
	rsb r0, r0, #0
	cmp r1, r0
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #4
	streq r0, [r4, #0x18]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Creates one of the three lines that add to the score: rings, enemies and the best combo.
NONMATCH_FUNC StageTask *SailHUDClearTextBackdrop__Create(StageTask *parent, s32 row)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(TASK_PRIORITY_UPDATE_LIST_START + 0x1010, TASK_GROUP(2));

    ObjObjectAction3dBACLoad(work, NULL, "sb_fix_clear.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_45), SailManager__GetArchive());
    StageTask__SetAnimation(work, 2);
    work->obj_2dIn3d->ani.polygonAttr.polygonID = 40;
    work->displayFlag |= DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    work->userWork                                = row;
    StageTask__SetParent(work, parent, 0);
    SailHUDClearScoreBonus__Create(work, row);
    SailHUDClearTextBackdrop__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r7, r0
	mov r5, r1
	ldr r0, =0x00001010
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r0, #0x2d
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbFixClearBac
	stmia sp, {r3, r6}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, #2
	bl StageTask__SetAnimation
	ldr ip, [r4, #0x134]
	mov r3, #0x1000
	ldr r2, [ip, #0xf4]
	mov r1, r7
	bic r2, r2, #0x3f000000
	orr r2, r2, #0x28000000
	str r2, [ip, #0xf4]
	ldr ip, [r4, #0x20]
	mov r0, r4
	orr ip, ip, #0x20000
	str ip, [r4, #0x20]
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	str r3, [r4, #0x40]
	mov r2, #0
	str r5, [r4, #0x28]
	bl StageTask__SetParent
	mov r1, r5
	mov r0, r4
	bl SailHUDClearScoreBonus__Create
	mov r0, r4
	bl SailHUDClearTextBackdrop__SetupObject
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Places the line off the screen, in its row.
NONMATCH_FUNC void SailHUDClearTextBackdrop__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 56;
    work->userTimer = work->userWork * 8 + 56;
    SetTaskState(work, SailHUDClearTextBackdrop__State_Enter);
    work->position.x = FLOAT_TO_FX32(360.0);
    work->position.y = FLOAT_TO_FX32(112.0);
    work->position.y = work->userWork * FLOAT_TO_FX32(24.0) + FLOAT_TO_FX32(112.0);
#else
    // clang-format off
	mov r2, #0x38
	str r2, [r0, #0x2c]
	ldr r1, [r0, #0x28]
	mov r3, #0x70000
	add r2, r2, r1, lsl #3
	ldr r1, =SailHUDClearTextBackdrop__State_Enter
	str r2, [r0, #0x2c]
	str r1, [r0, #0xf4]
	mov r1, #0x168000
	str r1, [r0, #0x44]
	str r3, [r0, #0x48]
	ldr r2, [r0, #0x28]
	mov r1, #0x18000
	mla r1, r2, r1, r3
	str r1, [r0, #0x48]
	bx lr
// clang-format on
#endif
}

// Slides the line in.
NONMATCH_FUNC void SailHUDClearTextBackdrop__State_Enter(StageTask *work)
{
#ifdef NON_MATCHING
    SailHUDClearText__CountSettled(work);

    if (work->userTimer != 0)
        work->userTimer--;
    else
        work->position.x = ObjShiftSet(work->position.x, FLOAT_TO_FX32(128.0), 2, 0, 0x800);

    if (SailHUDClearText__IsSkipped(work))
        work->position.x = FLOAT_TO_FX32(128.0);

    if (work->position.x == FLOAT_TO_FX32(128.0))
        SailHUDClearTextBackdrop__StartCount(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	bl SailHUDClearText__CountSettled
	ldr r0, [r4, #0x2c]
	cmp r0, #0
	subne r0, r0, #1
	strne r0, [r4, #0x2c]
	bne _021708C4
	mov r0, #0x800
	str r0, [sp]
	ldr r0, [r4, #0x44]
	mov r1, #0x80000
	mov r2, #2
	mov r3, #0
	bl ObjShiftSet
	str r0, [r4, #0x44]
_021708C4:
	mov r0, r4
	bl SailHUDClearText__IsSkipped
	cmp r0, #0
	movne r0, #0x80000
	strne r0, [r4, #0x44]
	ldr r0, [r4, #0x44]
	cmp r0, #0x80000
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, pc}
	mov r0, r4
	bl SailHUDClearTextBackdrop__StartCount
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Starts counting the line's number.
NONMATCH_FUNC void SailHUDClearTextBackdrop__StartCount(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailHUDClearTextBackdrop__State_Count);
    work->userTimer = 0;
#else
    // clang-format off
	ldr r2, =SailHUDClearTextBackdrop__State_Count
	mov r1, #0
	str r2, [r0, #0xf4]
	str r1, [r0, #0x2c]
	bx lr
// clang-format on
#endif
}

// Counts the line's number up.
NONMATCH_FUNC void SailHUDClearTextBackdrop__State_Count(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    SailPlayer *player = NULL;
    if (manager->sailPlayer != NULL)
        player = GetStageTaskWorker(manager->sailPlayer, SailPlayer);

    if (player != NULL)
    {
        s32 total; // unset for a row other than the three
        switch (work->userWork)
        {
            case 0:
                total = player->rings;
                break;

            case 1:
                total = player->enemyDefeatCount;
                break;

            case 2:
                total = player->scoreComboBest;
                break;
        }

        if (work->userTimer != total)
            SailHUDClearText__CountSettled(work);

        work->userTimer = ObjShiftSet(work->userTimer, total, 4, 0, 0);

        if (SailHUDClearText__IsSkipped(work))
            work->userTimer = total;
    }

    u32 digits;
    SailHUD__GetScore(&digits, work->userTimer, 10000);
    SailHUD__Func_2174A94(digits, (s16)((work->position.x >> 12) + 59), (s16)((work->position.y >> 12) - 9), 0, 0);

    StageTask *parent = work->parentObj;
    if (parent != NULL && parent->state == (StageTaskState)SailHUDClearText__State_Exit)
        SailHUDClearTextBackdrop__StartExit(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r4, r0
	bl SailManager__GetWork
	ldr r0, [r0, #0x70]
	mov r1, #0
	cmp r0, #0
	ldrne r1, [r0, #0x124]
	cmp r1, #0
	beq _021709A8
	ldr r0, [r4, #0x28]
	cmp r0, #0
	beq _0217095C
	cmp r0, #1
	beq _02170964
	cmp r0, #2
	addeq r0, r1, #0x100
	ldreqh r5, [r0, #0xc6]
	b _02170968
_0217095C:
	ldr r5, [r1, #0x1a4]
	b _02170968
_02170964:
	ldr r5, [r1, #0x1ac]
_02170968:
	ldr r0, [r4, #0x2c]
	cmp r0, r5
	beq _0217097C
	mov r0, r4
	bl SailHUDClearText__CountSettled
_0217097C:
	mov r3, #0
	str r3, [sp]
	ldr r0, [r4, #0x2c]
	mov r1, r5
	mov r2, #4
	bl ObjShiftSet
	str r0, [r4, #0x2c]
	mov r0, r4
	bl SailHUDClearText__IsSkipped
	cmp r0, #0
	strne r5, [r4, #0x2c]
_021709A8:
	ldr r1, [r4, #0x2c]
	ldr r2, =0x00002710
	add r0, sp, #4
	bl SailHUD__GetScore
	mov r3, #0
	str r3, [sp]
	ldr r1, [r4, #0x44]
	ldr r0, [r4, #0x48]
	mov r1, r1, asr #0xc
	mov r0, r0, asr #0xc
	add r1, r1, #0x3b
	sub r0, r0, #9
	mov r2, r0, lsl #0x10
	mov r1, r1, lsl #0x10
	ldr r0, [sp, #4]
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	bl SailHUD__Func_2174A94
	ldr r0, [r4, #0x11c]
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r1, [r0, #0xf4]
	ldr r0, =SailHUDClearText__State_Exit
	cmp r1, r0
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	mov r0, r4
	bl SailHUDClearTextBackdrop__StartExit
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Keeps the final number's digits and starts to leave.
NONMATCH_FUNC void SailHUDClearTextBackdrop__StartExit(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();
    StageTask *ship      = manager->sailPlayer;

    work->userTimer = 4;
    work->userTimer = 4 + work->userWork * 2;

    SailPlayer *player = NULL;
    if (ship != NULL)
        player = GetStageTaskWorker(ship, SailPlayer);

    if (player != NULL)
    {
        s32 total; // unset for a row other than the three
        switch (work->userWork)
        {
            case 0:
                total = player->rings;
                break;

            case 1:
                total = player->enemyDefeatCount;
                break;

            case 2:
                total = player->scoreComboBest;
                break;
        }

        SailHUD__GetScore(&work->userWork, total, 10000);
    }

    SetTaskState(work, SailHUDClearTextBackdrop__State_Exit);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl SailManager__GetWork
	ldr r2, [r0, #0x70]
	mov r1, #4
	str r1, [r5, #0x2c]
	ldr r0, [r5, #0x28]
	cmp r2, #0
	add r0, r1, r0, lsl #1
	str r0, [r5, #0x2c]
	mov r1, #0
	ldrne r1, [r2, #0x124]
	cmp r1, #0
	beq _02170AA4
	ldr r0, [r5, #0x28]
	cmp r0, #0
	beq _02170A88
	cmp r0, #1
	beq _02170A90
	cmp r0, #2
	addeq r0, r1, #0x100
	ldreqh r4, [r0, #0xc6]
	b _02170A94
_02170A88:
	ldr r4, [r1, #0x1a4]
	b _02170A94
_02170A90:
	ldr r4, [r1, #0x1ac]
_02170A94:
	ldr r2, =0x00002710
	mov r1, r4
	add r0, r5, #0x28
	bl SailHUD__GetScore
_02170AA4:
	ldr r0, =SailHUDClearTextBackdrop__State_Exit
	str r0, [r5, #0xf4]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Slides the line out.
NONMATCH_FUNC void SailHUDClearTextBackdrop__State_Exit(StageTask *work)
{
#ifdef NON_MATCHING
    if (--work->userTimer < 0)
        work->position.x = ObjDiffSet(work->position.x, -FLOAT_TO_FX32(96.0), FLOAT_TO_FX32(128.0), 1, 0, 0x1000);

    SailHUD__Func_2174A94(work->userWork, (s16)((work->position.x >> 12) + 59), (s16)((work->position.y >> 12) - 9), 0, 0);

    if (work->position.x == -FLOAT_TO_FX32(96.0))
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x2c]
	subs r0, r0, #1
	str r0, [r4, #0x2c]
	bpl _02170AF8
	mov r0, #0
	mov r1, #0x1000
	stmia sp, {r0, r1}
	ldr r0, [r4, #0x44]
	sub r1, r1, #0x61000
	mov r2, #0x80000
	mov r3, #1
	bl ObjDiffSet
	str r0, [r4, #0x44]
_02170AF8:
	mov r3, #0
	str r3, [sp]
	ldr r1, [r4, #0x44]
	ldr r0, [r4, #0x48]
	mov r1, r1, asr #0xc
	mov r0, r0, asr #0xc
	add r1, r1, #0x3b
	sub r0, r0, #9
	mov r2, r0, lsl #0x10
	mov r1, r1, lsl #0x10
	ldr r0, [r4, #0x28]
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	bl SailHUD__Func_2174A94
	mov r0, #0x60000
	ldr r1, [r4, #0x44]
	rsb r0, r0, #0
	cmp r1, r0
	ldreq r0, [r4, #0x18]
	orreq r0, r0, #4
	streq r0, [r4, #0x18]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Creates the points a line is worth, which goes with it.
NONMATCH_FUNC StageTask *SailHUDClearScoreBonus__Create(StageTask *parent, s32 row)
{
#ifdef NON_MATCHING
    StageTask *work = CreateStageTaskSimpleEx(TASK_PRIORITY_UPDATE_LIST_START + 0x1006, TASK_GROUP(2));

    ObjObjectAction3dBACLoad(work, NULL, "sb_fix_clear.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_45), SailManager__GetArchive());
    StageTask__SetAnimation(work, row + 3);
    work->obj_2dIn3d->ani.polygonAttr.polygonID = 40;
    work->displayFlag |= DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    work->userWork                                = row;
    StageTask__SetParent(work, parent, 0);
    SailHUDClearScoreBonus__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r7, r0
	mov r5, r1
	ldr r0, =0x00001006
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r0, #0x2d
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbFixClearBac
	stmia sp, {r3, r6}
	str r0, [sp, #8]
	mov r1, #0
	mov r0, r4
	bl ObjObjectAction3dBACLoad
	add r1, r5, #3
	mov r1, r1, lsl #0x10
	mov r0, r4
	mov r1, r1, lsr #0x10
	bl StageTask__SetAnimation
	ldr ip, [r4, #0x134]
	mov r3, #0x1000
	ldr r2, [ip, #0xf4]
	mov r1, r7
	bic r2, r2, #0x3f000000
	orr r2, r2, #0x28000000
	str r2, [ip, #0xf4]
	ldr ip, [r4, #0x20]
	mov r0, r4
	orr ip, ip, #0x20000
	str ip, [r4, #0x20]
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	str r3, [r4, #0x40]
	mov r2, #0
	str r5, [r4, #0x28]
	bl StageTask__SetParent
	mov r0, r4
	bl SailHUDClearScoreBonus__SetupObject
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Places it, unseen.
NONMATCH_FUNC void SailHUDClearScoreBonus__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailHUDClearScoreBonus__State_Follow);
    work->position.x = FLOAT_TO_FX32(128.0);
    work->position.y = FLOAT_TO_FX32(112.0);
    work->position.y = work->userWork * FLOAT_TO_FX32(24.0) + FLOAT_TO_FX32(112.0);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    work->scale.y = 0;
#else
    // clang-format off
	ldr r1, =SailHUDClearScoreBonus__State_Follow
	mov r3, #0x70000
	str r1, [r0, #0xf4]
	mov r1, #0x80000
	str r1, [r0, #0x44]
	str r3, [r0, #0x48]
	ldr r2, [r0, #0x28]
	mov r1, #0x18000
	mla r1, r2, r1, r3
	str r1, [r0, #0x48]
	ldr r2, [r0, #0x20]
	mov r1, #0
	orr r2, r2, #0x20
	str r2, [r0, #0x20]
	str r1, [r0, #0x3c]
	bx lr
// clang-format on
#endif
}

// Stays beside its line and unfolds once the line counts.
NONMATCH_FUNC void SailHUDClearScoreBonus__State_Follow(StageTask *work)
{
#ifdef NON_MATCHING
    StageTask *parent = work->parentObj;

    work->position.x = parent->position.x - FLOAT_TO_FX32(72.0);
    work->position.y = parent->position.y - FLOAT_TO_FX32(6.0);

    if (parent->state == (StageTaskState)SailHUDClearTextBackdrop__State_Count)
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;

    if ((work->displayFlag & DISPLAY_FLAG_DISABLE_DRAW) == 0)
        work->scale.y = ObjDiffSet(work->scale.y, FLOAT_TO_FX32(1.0), 0, 1, 0, 0x400);

    if (parent->state == (StageTaskState)SailHUDClearTextBackdrop__State_Exit)
    {
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        work->scale.y = FLOAT_TO_FX32(1.0);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #8
	mov r5, r0
	ldr r4, [r5, #0x11c]
	ldr r0, =SailHUDClearTextBackdrop__State_Count
	ldr r1, [r4, #0x44]
	sub r1, r1, #0x48000
	str r1, [r5, #0x44]
	ldr r1, [r4, #0x48]
	sub r1, r1, #0x6000
	str r1, [r5, #0x48]
	ldr r1, [r4, #0xf4]
	cmp r1, r0
	ldreq r0, [r5, #0x20]
	biceq r0, r0, #0x20
	streq r0, [r5, #0x20]
	ldr r0, [r5, #0x20]
	tst r0, #0x20
	bne _02170CCC
	mov r2, #0
	str r2, [sp]
	mov r0, #0x400
	str r0, [sp, #4]
	ldr r0, [r5, #0x3c]
	mov r1, #0x1000
	mov r3, #1
	bl ObjDiffSet
	str r0, [r5, #0x3c]
_02170CCC:
	ldr r1, [r4, #0xf4]
	ldr r0, =SailHUDClearTextBackdrop__State_Exit
	cmp r1, r0
	addne sp, sp, #8
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r1, [r5, #0x20]
	mov r0, #0x1000
	bic r1, r1, #0x20
	str r1, [r5, #0x20]
	str r0, [r5, #0x3c]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Creates the results' heading; a mission's and a race's have pictures of their own.
NONMATCH_FUNC StageTask *SailHUDFinishText__Create(StageTask *parent, s32 anim)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(TASK_PRIORITY_UPDATE_LIST_START + 0x1010, TASK_GROUP(2));

    if (manager->missionType == MISSION_TYPE_TRAINING)
    {
        if (GetObjectDataWork(OBJDATAWORK_42)->fileData == NULL)
        {
            void *file                                   = ReadFileFromBundle("bb/sb.bb", 27, BINARYBUNDLE_AUTO_ALLOC_HEAD);
            GetObjectDataWork(OBJDATAWORK_42)->fileData = file;
            ObjObjectAction3dBACLoad(work, NULL, NULL, OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_42), NULL);
        }
    }
    else if (manager->missionType == MISSION_TYPE_REACH_GOAL)
    {
        if (GetObjectDataWork(OBJDATAWORK_43)->fileData == NULL)
        {
            void *file                                   = ReadFileFromBundle("bb/sb.bb", 28, BINARYBUNDLE_AUTO_ALLOC_HEAD);
            GetObjectDataWork(OBJDATAWORK_43)->fileData = file;
            ObjObjectAction3dBACLoad(work, NULL, NULL, OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_43), NULL);
        }
    }
    else
    {
        ObjObjectAction3dBACLoad(work, NULL, "sb_logo_fix.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_41), SailManager__GetArchive());
        StageTask__SetAnimation(work, anim);
    }

    work->obj_2dIn3d->ani.polygonAttr.polygonID = 40;
    work->displayFlag |= DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    StageTask__SetParent(work, parent, 0);
    SailHUDFinishText__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0xc
	mov r5, r0
	mov r7, r1
	bl SailManager__GetWork
	mov r4, r0
	ldr r0, =0x00001010
	mov r1, #2
	bl CreateStageTaskEx_
	ldrh r1, [r4, #0x12]
	mov r4, r0
	cmp r1, #1
	bne _02170D94
	mov r0, #0x2a
	bl GetObjectFileWork
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02170E30
	ldr r0, =aBbSbBb
	mov r1, #0x1b
	mov r2, #0
	bl ReadFileFromBundle
	mov r6, r0
	mov r0, #0x2a
	bl GetObjectFileWork
	str r6, [r0]
	mov r0, #0x2a
	bl GetObjectFileWork
	ldr r3, =0x0000FFFF
	mov r1, #0
	str r3, [sp]
	stmib sp, {r0, r1}
	mov r0, r4
	mov r2, r1
	bl ObjObjectAction3dBACLoad
	b _02170E30
_02170D94:
	cmp r1, #6
	bne _02170DF8
	mov r0, #0x2b
	bl GetObjectFileWork
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02170E30
	ldr r0, =aBbSbBb
	mov r1, #0x1c
	mov r2, #0
	bl ReadFileFromBundle
	mov r6, r0
	mov r0, #0x2b
	bl GetObjectFileWork
	str r6, [r0]
	mov r0, #0x2b
	bl GetObjectFileWork
	ldr r3, =0x0000FFFF
	mov r1, #0
	str r3, [sp]
	stmib sp, {r0, r1}
	mov r0, r4
	mov r2, r1
	bl ObjObjectAction3dBACLoad
	b _02170E30
_02170DF8:
	mov r0, #0x29
	bl GetObjectFileWork
	mov r6, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbLogoFixBac
	stmia sp, {r3, r6}
	str r0, [sp, #8]
	mov r0, r4
	mov r1, #0
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, r7
	bl StageTask__SetAnimation
_02170E30:
	ldr r2, [r4, #0x134]
	mov r3, #0x1000
	ldr r1, [r2, #0xf4]
	mov r0, r4
	bic r1, r1, #0x3f000000
	orr r1, r1, #0x28000000
	str r1, [r2, #0xf4]
	ldr r2, [r4, #0x20]
	mov r1, r5
	orr r2, r2, #0x20000
	str r2, [r4, #0x20]
	str r3, [r4, #0x38]
	str r3, [r4, #0x3c]
	mov r2, #0
	str r3, [r4, #0x40]
	bl StageTask__SetParent
	mov r0, r4
	bl SailHUDFinishText__SetupObject
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Places the heading, flat and unseen.
NONMATCH_FUNC void SailHUDFinishText__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 1;
    work->userWork  = 16;
    SetTaskState(work, SailHUDFinishText__State_Show);
    work->position.x = FLOAT_TO_FX32(128.0);
    work->position.y = FLOAT_TO_FX32(96.0);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    work->scale.y = 0;
    work->scale.x = 0x2000;
#else
    // clang-format off
	mov r1, #1
	str r1, [r0, #0x2c]
	mov r2, #0x10
	ldr r1, =SailHUDFinishText__State_Show
	str r2, [r0, #0x28]
	str r1, [r0, #0xf4]
	mov r1, #0x80000
	str r1, [r0, #0x44]
	mov r1, #0x60000
	str r1, [r0, #0x48]
	ldr r2, [r0, #0x20]
	mov r1, #0
	orr r2, r2, #0x20
	str r2, [r0, #0x20]
	str r1, [r0, #0x3c]
	mov r1, #0x2000
	str r1, [r0, #0x38]
	bx lr
// clang-format on
#endif
}

// Unfolds the heading, holds it and fades it.
NONMATCH_FUNC void SailHUDFinishText__State_Show(StageTask *work)
{
#ifdef NON_MATCHING
    if (work->userTimer != 0)
    {
        work->userTimer--;
    }
    else
    {
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        work->scale.y = ObjDiffSet(work->scale.y, FLOAT_TO_FX32(1.0), 0, 1, 0, 0x400);
        work->scale.x = ObjShiftSet(work->scale.x, FLOAT_TO_FX32(1.0), 1, 0, 0x800);
    }

    if (work->scale.y == FLOAT_TO_FX32(1.0))
    {
        if (work->userWork != 0)
        {
            work->userWork--;
        }
        else
        {
            work->obj_2dIn3d->ani.polygonAttr.alpha -= 2;
            if (work->obj_2dIn3d->ani.polygonAttr.alpha < 2)
            {
                work->flag |= STAGE_TASK_FLAG_DESTROYED;
                return;
            }
        }
    }

    if (SailHUDClearText__IsSkipped(work))
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #8
	mov r4, r0
	ldr r0, [r4, #0x2c]
	cmp r0, #0
	subne r0, r0, #1
	strne r0, [r4, #0x2c]
	bne _02170F50
	ldr r0, [r4, #0x20]
	mov r2, #0
	bic r0, r0, #0x20
	str r0, [r4, #0x20]
	str r2, [sp]
	mov r0, #0x400
	str r0, [sp, #4]
	ldr r0, [r4, #0x3c]
	mov r1, #0x1000
	mov r3, #1
	bl ObjDiffSet
	str r0, [r4, #0x3c]
	mov r0, #0x800
	str r0, [sp]
	ldr r0, [r4, #0x38]
	mov r1, #0x1000
	mov r2, #1
	mov r3, #0
	bl ObjShiftSet
	str r0, [r4, #0x38]
_02170F50:
	ldr r0, [r4, #0x3c]
	cmp r0, #0x1000
	bne _02170FC0
	ldr r0, [r4, #0x28]
	cmp r0, #0
	subne r0, r0, #1
	strne r0, [r4, #0x28]
	bne _02170FC0
	ldr r2, [r4, #0x134]
	ldr r1, [r2, #0xf4]
	mov r0, r1, lsl #0xb
	mov r0, r0, lsr #0x1b
	sub r0, r0, #2
	bic r1, r1, #0x1f0000
	mov r0, r0, lsl #0x1b
	orr r0, r1, r0, lsr #11
	str r0, [r2, #0xf4]
	ldr r0, [r4, #0x134]
	ldr r0, [r0, #0xf4]
	mov r0, r0, lsl #0xb
	mov r0, r0, lsr #0x1b
	cmp r0, #2
	bhs _02170FC0
	ldr r0, [r4, #0x18]
	add sp, sp, #8
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
_02170FC0:
	mov r0, r4
	bl SailHUDClearText__IsSkipped
	cmp r0, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r4, pc}
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	add sp, sp, #8
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Fades out after losing or giving up, then leaves the course for where it leads.
NONMATCH_FUNC void SailRetireEvent__Main(void)
{
#ifdef NON_MATCHING
    SailRetireEvent *work = TaskGetWorkCurrent(SailRetireEvent);
    SailManager *manager  = SailManager__GetWork();

    work->timer++;

    if ((padInput.btnPress & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y)) != 0 || TOUCH_HAS_PUSH(touchInput.flags) || (manager->flags & SAILMANAGER_FLAG_800000) != 0)
    {
        if (work->timer < 0x63)
            work->timer = 0x64;
    }

    if (work->timer == 0x64)
    {
        if ((work->flags & 1) != 0)
            SailArriveMessageOptionFail__Create();
        else
            CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS | DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FLOAT_TO_FX32(1.0));
    }

    if ((work->flags & 1) != 0 && work->timer > 0x64)
    {
        if ((manager->flags & SAILMANAGER_FLAG_10) != 0)
            work->timer = 0x64;
        else
            CreateDrawFadeTask(DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS | DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED, FLOAT_TO_FX32(1.0));
    }

    if (work->timer <= 0x78)
        return;

    switch (manager->nextEvent)
    {
        case 1:
            gameState.gameMode       = 0;
            gameState.landedIslandID = manager->targetIslandID;
            SaveGame__SetProgressType(11);
            ResetSailState();
            gameState.sailUnknown3 = 0;
            SeaMapManager__ClearGlobalNodeList();
            break;

        case 0:
            SaveGame__SetProgressType(0);
            if (manager->missionType == MISSION_TYPE_REACH_GOAL)
                gameState.talk.state.hubStartAction = 5;
            else if (manager->missionType == MISSION_TYPE_VIKINGCUP_TIME || manager->missionType == MISSION_TYPE_VIKINGCUP_SCORE || (manager->flags & SAILMANAGER_FLAG_100000) != 0)
                manager->nextEvent = 8;
            ResetSailState();
            gameState.sailUnknown3 = 0;
            SeaMapManager__ClearGlobalNodeList();
            break;

        case 3:
            if ((manager->flags & SAILMANAGER_FLAG_8000) == 0 && (manager->flags & SAILMANAGER_FLAG_20000) == 0)
            {
                if (manager->isRivalRace == FALSE)
                {
                    gameState.sailVsJohnny   = TRUE;
                    gameState.sailVsJohnnyID = manager->field_8 - 0x39;
                    SaveGame__SetProgressType(6);
                }
                else
                {
                    gameState.sailVsJohnny   = FALSE;
                    gameState.sailVsJohnnyID = 0;
                    SaveGame__SetProgressType(7);
                }
            }
            break;

        case 2: {
            SailVoyageManager *voyageManager = SailManager__GetWork()->voyageManager;

            fx32 x;
            fx32 y;
            SeaMapManager__Func_2045BF8(voyageManager->unknownObjectDistance - 1, &x, &y);
            SeaMapVoyagePathConfig_StoreShipState(x, y, gameState.sailUnknown3 + voyageManager->unknownObjectDistance - 1);

            u32 health = gameState.sailStoredShipHealth;
            gameState.sailUnknown3 += voyageManager->unknownObjectDistance;
            ResetSailState();
            gameState.sailStoredShipHealth = health;
        }
        break;

        case 5:
        case 6:
        case 8:
            ResetSailState();
            gameState.sailUnknown3 = 0;
            SeaMapManager__ClearGlobalNodeList();
            break;
    }

    if (manager->missionType != MISSION_TYPE_VIKINGCUP_TIME && manager->missionType != MISSION_TYPE_VIKINGCUP_SCORE && (manager->flags & SAILMANAGER_FLAG_100000) == 0
        && (manager->flags & SAILMANAGER_FLAG_200000) == 0)
    {
        StageTask *ship    = SailManager__GetWork()->sailPlayer;
        SailPlayer *player = NULL;
        if (ship != NULL)
            player = GetStageTaskWorker(ship, SailPlayer);

        if (player != NULL)
            SaveGame__GiveRings(&saveGame.stage, player->rings);
    }

    if ((manager->flags & SAILMANAGER_FLAG_800000) != 0)
        RequestNewSysEventChange(0x20);
    else if (manager->nextEvent == 8)
        RequestNewSysEventChange(0x2B);
    else
        RequestSysEventChange(manager->nextEvent);
    NextSysEvent();

    if ((manager->flags & SAILMANAGER_FLAG_40000) == 0)
    {
        if (gameState.sailPadReplayData != NULL)
        {
            HeapFree(HEAP_USER, gameState.sailPadReplayData);
            gameState.sailPadReplayData = NULL;
        }
        if (gameState.sailTouchReplayData != NULL)
        {
            HeapFree(HEAP_USER, gameState.sailTouchReplayData);
            gameState.sailTouchReplayData = NULL;
        }
    }

    SetPadReplayState(REPLAY_MODE_FORCE_QUIT);
    SetTouchReplayState(REPLAY_MODE_FORCE_QUIT);

    if (CheckSailExitEventHasMap())
        DestroySailSeaMapView();

    for (u8 i = 0; i < 6; i++)
    {
        DestroyTaskGroup(i);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	bl GetCurrentTaskWork_
	mov r4, r0
	bl SailManager__GetWork
	ldr r2, [r4, #0]
	ldr r1, =padInput
	add r2, r2, #1
	str r2, [r4]
	ldrh r2, [r1, #4]
	ldr r1, =0x00000C03
	mov r5, r0
	tst r2, r1
	ldr r6, =gameState
	bne _02171040
	ldr r0, =touchInput
	ldrh r0, [r0, #0x12]
	tst r0, #4
	bne _02171040
	ldr r0, [r5, #0x24]
	tst r0, #0x800000
	beq _02171050
_02171040:
	ldr r0, [r4, #0]
	cmp r0, #0x63
	movlt r0, #0x64
	strlt r0, [r4]
_02171050:
	ldr r0, [r4, #0]
	cmp r0, #0x64
	bne _0217107C
	ldr r0, [r4, #4]
	tst r0, #1
	beq _02171070
	bl SailArriveMessageOptionFail__Create
	b _0217107C
_02171070:
	mov r0, #5
	mov r1, #0x1000
	bl CreateDrawFadeTask
_0217107C:
	ldr r0, [r4, #4]
	tst r0, #1
	beq _021710B4
	ldr r0, [r4, #0]
	cmp r0, #0x64
	ble _021710B4
	ldr r0, [r5, #0x24]
	tst r0, #0x10
	movne r0, #0x64
	strne r0, [r4]
	bne _021710B4
	mov r0, #5
	mov r1, #0x1000
	bl CreateDrawFadeTask
_021710B4:
	ldr r0, [r4, #0]
	cmp r0, #0x78
	addle sp, sp, #8
	ldmleia sp!, {r4, r5, r6, pc}
	add r0, r5, #0x500
	ldrsh r0, [r0, #0xd0]
	ldr r2, =gameState
	cmp r0, #8
	addls pc, pc, r0, lsl #2
	b _02171248
_021710DC:
	b _0217112C
	b _02171100
	b _021711E0
	b _02171188
	b _02171248
	b _02171238
	b _02171238
	b _02171248
	b _02171238
_02171100:
	mov r0, #0
	str r0, [r2, #0x14]
	ldr r1, [r5, #4]
	mov r0, #0xb
	str r1, [r2, #0x80]
	bl SaveGame__SetProgressType
	bl ResetSailState
	mov r0, #0
	str r0, [r6, #0xb0]
	bl SeaMapManager__ClearGlobalNodeList
	b _02171248
_0217112C:
	mov r0, #0
	bl SaveGame__SetProgressType
	ldrh r0, [r5, #0x12]
	cmp r0, #6
	bne _02171150
	ldr r0, =gameState
	mov r1, #5
	strb r1, [r0, #0xdc]
	b _02171174
_02171150:
	cmp r0, #2
	cmpne r0, #3
	beq _02171168
	ldr r0, [r5, #0x24]
	tst r0, #0x100000
	beq _02171174
_02171168:
	add r0, r5, #0x500
	mov r1, #8
	strh r1, [r0, #0xd0]
_02171174:
	bl ResetSailState
	mov r0, #0
	str r0, [r6, #0xb0]
	bl SeaMapManager__ClearGlobalNodeList
	b _02171248
_02171188:
	ldr r0, [r5, #0x24]
	tst r0, #0x8000
	bne _02171248
	tst r0, #0x20000
	bne _02171248
	ldr r0, [r5, #0xc]
	cmp r0, #0
	bne _021711C8
	mov r0, #1
	str r0, [r6, #0xa4]
	ldr r1, [r5, #8]
	mov r0, #6
	sub r1, r1, #0x39
	strh r1, [r6, #0xb4]
	bl SaveGame__SetProgressType
	b _02171248
_021711C8:
	mov r1, #0
	mov r0, #7
	str r1, [r6, #0xa4]
	strh r1, [r6, #0xb4]
	bl SaveGame__SetProgressType
	b _02171248
_021711E0:
	bl SailManager__GetWork
	ldr r4, [r0, #0x98]
	add r1, sp, #4
	ldr r0, [r4, #0x58]
	add r2, sp, #0
	sub r0, r0, #1
	bl SeaMapManager__Func_2045BF8
	ldr r2, [r6, #0xb0]
	ldr r1, [r4, #0x58]
	ldr r0, [sp, #4]
	add r2, r2, r1
	ldr r1, [sp]
	sub r2, r2, #1
	bl SeaMapVoyagePathConfig_StoreShipState
	ldr r0, [r4, #0x58]
	ldr r1, [r6, #0xb0]
	ldr r4, [r6, #0xac]
	add r0, r1, r0
	str r0, [r6, #0xb0]
	bl ResetSailState
	str r4, [r6, #0xac]
	b _02171248
_02171238:
	bl ResetSailState
	mov r0, #0
	str r0, [r6, #0xb0]
	bl SeaMapManager__ClearGlobalNodeList
_02171248:
	ldrh r0, [r5, #0x12]
	cmp r0, #2
	cmpne r0, #3
	beq _02171294
	ldr r0, [r5, #0x24]
	tst r0, #0x100000
	bne _02171294
	tst r0, #0x200000
	bne _02171294
	bl SailManager__GetWork
	ldr r0, [r0, #0x70]
	mov r1, #0
	cmp r0, #0
	ldrne r1, [r0, #0x124]
	cmp r1, #0
	beq _02171294
	ldr r1, [r1, #0x1a4]
	ldr r0, =saveGame+0x00000028
	bl SaveGame__GiveRings
_02171294:
	ldr r0, [r5, #0x24]
	tst r0, #0x800000
	beq _021712AC
	mov r0, #0x20
	bl RequestNewSysEventChange
	b _021712CC
_021712AC:
	add r0, r5, #0x500
	ldrsh r0, [r0, #0xd0]
	cmp r0, #8
	bne _021712C8
	mov r0, #0x2b
	bl RequestNewSysEventChange
	b _021712CC
_021712C8:
	bl RequestSysEventChange
_021712CC:
	bl NextSysEvent
	ldr r0, [r5, #0x24]
	tst r0, #0x40000
	bne _0217130C
	ldr r0, [r6, #0xbc]
	cmp r0, #0
	beq _021712F4
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r6, #0xbc]
_021712F4:
	ldr r0, [r6, #0xc0]
	cmp r0, #0
	beq _0217130C
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r6, #0xc0]
_0217130C:
	mov r0, #5
	bl SetPadReplayState
	mov r0, #5
	bl SetTouchReplayState
	bl CheckSailExitEventHasMap
	cmp r0, #0
	beq _0217132C
	bl DestroySailSeaMapView
_0217132C:
	mov r4, #0
_02171330:
	mov r0, r4
	bl DestroyTaskGroup
	add r0, r4, #1
	and r4, r0, #0xff
	cmp r4, #6
	blo _02171330
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Creates the text that says the course is lost; a race's has a picture of its own.
NONMATCH_FUNC StageTask *SailHUDRetireText__Create(void)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();
    SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(TASK_PRIORITY_UPDATE_LIST_START + 0x1010, TASK_GROUP(2));

    if (manager->isRivalRace != FALSE)
    {
        if (GetObjectDataWork(OBJDATAWORK_113)->fileData == NULL)
        {
            void *file                                    = ReadFileFromBundle("bb/sb.bb", 30, BINARYBUNDLE_AUTO_ALLOC_HEAD);
            GetObjectDataWork(OBJDATAWORK_113)->fileData = file;
        }
        ObjObjectAction3dBACLoad(work, NULL, NULL, OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_113), NULL);
    }
    else
    {
        ObjObjectAction3dBACLoad(work, NULL, "sb_logo_fix.bac", OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, GetObjectDataWork(OBJDATAWORK_41), SailManager__GetArchive());
        StageTask__SetAnimation(work, 3);
    }

    work->obj_2dIn3d->ani.polygonAttr.polygonID = 40;
    work->displayFlag |= DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    SailHUDRetireText__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0xc
	bl SailManager__GetWork
	mov r4, r0
	bl SailManager__GetWork
	ldr r0, =0x00001010
	mov r1, #2
	bl CreateStageTaskEx_
	ldr r1, [r4, #0xc]
	mov r4, r0
	cmp r1, #0
	beq _021713F4
	mov r0, #0x71
	bl GetObjectFileWork
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _021713C8
	ldr r0, =aBbSbBb
	mov r1, #0x1e
	mov r2, #0
	bl ReadFileFromBundle
	mov r5, r0
	mov r0, #0x71
	bl GetObjectFileWork
	str r5, [r0]
_021713C8:
	mov r0, #0x71
	bl GetObjectFileWork
	ldr r3, =0x0000FFFF
	mov r1, #0
	str r3, [sp]
	str r0, [sp, #4]
	mov r0, r4
	mov r2, r1
	str r1, [sp, #8]
	bl ObjObjectAction3dBACLoad
	b _0217142C
_021713F4:
	mov r0, #0x29
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	ldr r3, =0x0000FFFF
	ldr r2, =aSbLogoFixBac
	stmia sp, {r3, r5}
	str r0, [sp, #8]
	mov r0, r4
	mov r1, #0
	bl ObjObjectAction3dBACLoad
	mov r0, r4
	mov r1, #3
	bl StageTask__SetAnimation
_0217142C:
	ldr r3, [r4, #0x134]
	mov r1, #0x1000
	ldr r2, [r3, #0xf4]
	mov r0, r4
	bic r2, r2, #0x3f000000
	orr r2, r2, #0x28000000
	str r2, [r3, #0xf4]
	ldr r2, [r4, #0x20]
	orr r2, r2, #0x20000
	str r2, [r4, #0x20]
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	bl SailHUDRetireText__SetupObject
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Places the text, unseen.
NONMATCH_FUNC void SailHUDRetireText__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    work->userTimer = 0;
    work->userWork  = 0;
    SetTaskState(work, SailHUDRetireText__State_FadeIn);
    work->position.x = FLOAT_TO_FX32(128.0);
    work->position.y = FLOAT_TO_FX32(80.0);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    work->obj_2dIn3d->ani.polygonAttr.alpha = 1;
#else
    // clang-format off
	mov r2, #0
	str r2, [r0, #0x2c]
	ldr r1, =SailHUDRetireText__State_FadeIn
	str r2, [r0, #0x28]
	str r1, [r0, #0xf4]
	mov r1, #0x80000
	str r1, [r0, #0x44]
	mov r1, #0x50000
	str r1, [r0, #0x48]
	ldr r1, [r0, #0x20]
	orr r1, r1, #0x20
	str r1, [r0, #0x20]
	ldr r1, [r0, #0x134]
	ldr r0, [r1, #0xf4]
	bic r0, r0, #0x1f0000
	orr r0, r0, #0x10000
	str r0, [r1, #0xf4]
	bx lr
// clang-format on
#endif
}

// Fades the text in, with a jolt, until a message takes its place.
NONMATCH_FUNC void SailHUDRetireText__State_FadeIn(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    if (work->userTimer != 0)
    {
        work->userTimer--;
    }
    else
    {
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        if (work->obj_2dIn3d->ani.polygonAttr.alpha < 0x1F)
        {
            work->obj_2dIn3d->ani.polygonAttr.alpha += 3;
            if (work->obj_2dIn3d->ani.polygonAttr.alpha == 0x1F)
                work->shakeTimer = 0x8000;
        }
    }

    if ((manager->flags & SAILMANAGER_FLAG_10) != 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl SailManager__GetWork
	ldr r1, [r4, #0x2c]
	cmp r1, #0
	subne r1, r1, #1
	strne r1, [r4, #0x2c]
	bne _02171540
	ldr r1, [r4, #0x20]
	bic r1, r1, #0x20
	str r1, [r4, #0x20]
	ldr r3, [r4, #0x134]
	ldr r2, [r3, #0xf4]
	mov r1, r2, lsl #0xb
	mov r1, r1, lsr #0x1b
	cmp r1, #0x1f
	bhs _02171540
	add r1, r1, #3
	bic r2, r2, #0x1f0000
	mov r1, r1, lsl #0x1b
	orr r1, r2, r1, lsr #11
	str r1, [r3, #0xf4]
	ldr r1, [r4, #0x134]
	ldr r1, [r1, #0xf4]
	mov r1, r1, lsl #0xb
	mov r1, r1, lsr #0x1b
	cmp r1, #0x1f
	moveq r1, #0x8000
	streq r1, [r4, #4]
_02171540:
	ldr r0, [r0, #0x24]
	tst r0, #0x10
	ldrne r0, [r4, #0x18]
	orrne r0, r0, #4
	strne r0, [r4, #0x18]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Creates the mark of a new record.
NONMATCH_FUNC StageTask *SailHUDNewRecordIcon__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    SailManager__GetWork();
    SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(TASK_PRIORITY_UPDATE_LIST_START + 0x1010, TASK_GROUP(2));

    if (GetObjectDataWork(OBJDATAWORK_82)->fileData == NULL)
    {
        void *file                                   = ReadFileFromBundle("bb/sb.bb", 29, BINARYBUNDLE_AUTO_ALLOC_HEAD);
        GetObjectDataWork(OBJDATAWORK_82)->fileData = file;
    }
    ObjObjectAction2dBACLoad(work, NULL, NULL, GetObjectDataWork(OBJDATAWORK_82), NULL, OBJ_DATA_GFX_AUTO);
    ObjActionAllocSpritePalette(work, 0, 0x410);
    work->obj_2d->ani.work.spriteType = GX_OAM_MODE_XLU;
    work->scale.x = work->scale.y = work->scale.z = FLOAT_TO_FX32(1.0);
    StageTask__SetParent(work, parent, 0);
    SailHUDNewRecordIcon__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r5, r0
	bl SailManager__GetWork
	bl SailManager__GetWork
	ldr r0, =0x00001010
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	mov r0, #0x52
	bl GetObjectFileWork
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _021715B0
	ldr r0, =aBbSbBb
	mov r1, #0x1d
	mov r2, #0
	bl ReadFileFromBundle
	mov r6, r0
	mov r0, #0x52
	bl GetObjectFileWork
	str r6, [r0]
_021715B0:
	mov r0, #0x52
	bl GetObjectFileWork
	mov r1, #0
	ldr ip, =0x0000FFFF
	mov r3, r0
	mov r0, r4
	mov r2, r1
	stmia sp, {r1, ip}
	bl ObjObjectAction2dBACLoad
	mov r0, r4
	mov r1, #0
	mov r2, #0x410
	bl ObjActionAllocSpritePalette
	ldr r0, [r4, #0x128]
	mov r1, #1
	str r1, [r0, #0x58]
	mov r1, #0x1000
	str r1, [r4, #0x38]
	str r1, [r4, #0x3c]
	str r1, [r4, #0x40]
	mov r0, r4
	mov r1, r5
	mov r2, #0
	bl StageTask__SetParent
	mov r0, r4
	bl SailHUDNewRecordIcon__SetupObject
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Sets up the screen's blending, to fade the mark in.
NONMATCH_FUNC void SailHUDNewRecordIcon__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    RenderCoreGFXControl *gfxControl = VRAMSystem__GFXControl[0];

    work->userWork = 16;
    *(u16 *)&gfxControl->blendManager.blendControl |= 0x100;
    *(u16 *)((u8 *)gfxControl + 0x22) = work->userWork | ((work->userWork - 16) << 8);
    work->userTimer                   = 2;
    SetTaskState(work, SailHUDNewRecordIcon__State_Show);
    work->position.x = FLOAT_TO_FX32(128.0);
    work->position.y = FLOAT_TO_FX32(136.0);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r1, =VRAMSystem__GFXControl
	mov r2, #0x10
	ldr r4, [r1, #0]
	str r2, [r0, #0x28]
	ldrh r1, [r4, #0x20]
	mov r3, #2
	ldr r2, =SailHUDNewRecordIcon__State_Show
	orr r1, r1, #0x100
	strh r1, [r4, #0x20]
	ldr lr, [r0, #0x28]
	mov r1, #0x80000
	sub ip, lr, #0x10
	orr ip, lr, ip, lsl #8
	strh ip, [r4, #0x22]
	str r3, [r0, #0x2c]
	str r2, [r0, #0xf4]
	str r1, [r0, #0x44]
	mov r1, #0x88000
	str r1, [r0, #0x48]
	ldr r1, [r0, #0x20]
	orr r1, r1, #0x20
	str r1, [r0, #0x20]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Fades the mark in, with a jolt, and out as the results leave.
NONMATCH_FUNC void SailHUDNewRecordIcon__State_Show(StageTask *work)
{
#ifdef NON_MATCHING
    SailManager__GetWork();
    RenderCoreGFXControl *gfxControl = VRAMSystem__GFXControl[0];

    if (work->userTimer != 0)
    {
        if (--work->userTimer == 0)
        {
            work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
            work->shakeTimer = 0x10000;
            SailAudio__PlaySpatialSequence(NULL, 0x17, NULL);
        }
    }

    if (work->userWork != 16)
        work->userWork--;
    else if (work->parentObj->state == (StageTaskState)SailHUDClearText__State_Exit)
        work->userWork = 15;

    *(u16 *)((u8 *)gfxControl + 0x22) = work->userWork | ((work->userWork - 16) << 8);

    if (work->userWork == 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl SailManager__GetWork
	ldr r1, [r5, #0x2c]
	ldr r0, =VRAMSystem__GFXControl
	cmp r1, #0
	ldr r4, [r0, #0]
	beq _021716E8
	subs r0, r1, #1
	str r0, [r5, #0x2c]
	bne _021716E8
	ldr r1, [r5, #0x20]
	mov r0, #0
	bic r1, r1, #0x20
	mov r2, r0
	str r1, [r5, #0x20]
	mov r3, #0x10000
	mov r1, #0x17
	str r3, [r5, #4]
	bl SailAudio__PlaySpatialSequence
_021716E8:
	ldr r0, [r5, #0x28]
	cmp r0, #0x10
	subne r0, r0, #1
	strne r0, [r5, #0x28]
	bne _02171714
	ldr r1, [r5, #0x11c]
	ldr r0, =SailHUDClearText__State_Exit
	ldr r1, [r1, #0xf4]
	cmp r1, r0
	moveq r0, #0xf
	streq r0, [r5, #0x28]
_02171714:
	ldr r1, [r5, #0x28]
	sub r0, r1, #0x10
	orr r0, r1, r0, lsl #8
	strh r0, [r4, #0x22]
	ldr r0, [r5, #0x28]
	cmp r0, #0
	ldreq r0, [r5, #0x18]
	orreq r0, r0, #4
	streq r0, [r5, #0x18]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}
