#include <sail/sailManager.h>
#include <sail/sailHUD.h>
#include <sail/sailAudio.h>
#include <game/game/gameState.h>
#include <game/save/saveGame.h>
#include <game/input/padInput.h>
#include <game/input/touchInput.h>
#include <game/file/binaryBundle.h>
#include <game/graphics/renderCore.h>
#include <game/object/obj.h>
#include <game/object/objAction.h>
#include <game/object/objData.h>
#include <game/object/objRect.h>
#include <game/object/objectManager.h>
#include <game/text/fontAnimator.h>

#include <sail/sailMessage.h>

// --------------------
// NOTES
// --------------------

// The messages of the sailing: a captain's portrait, a window of text and, under it, the options to answer with.
// Each one is a StageTask with a SailMessage as its worker. The windows, the fonts and the cursor are the manager's,
// so a new message releases what the last one left in them.

// --------------------
// CONSTANTS
// --------------------

// task priorities
#define SAILMESSAGE_PRIORITY          0x69
#define SAILMESSAGE_PRIORITY_OPTION   5
#define SAILMESSAGE_PRIORITY_CONTINUE 6
#define SAILPORTRAIT_PRIORITY         0xCD
#define SAILMESSAGE_TASK_GROUP        2
#define SAILMESSAGE_PAUSE_LEVEL       3

// the arrival, pause and training messages' numbers in their files
#define SAILARRIVE_MSG_DEFAULT       3
#define SAILARRIVE_MSG_FLAG40        2
#define SAILARRIVE_MSG_FLAG20        1
#define SAILARRIVE_MSG_FLAG20_80000  0
#define SAILARRIVE_MSG_FLAG4000      4
#define SAILARRIVE_MSG_NO_JOHNNY     6
#define SAILARRIVE_MSG_MISSION1      5
#define SAILARRIVE_MSG_SUB0          0xA // the submarine's own forms of messages 0, 1 and 3
#define SAILARRIVE_MSG_SUB1          0xB
#define SAILARRIVE_MSG_SUB3          0xC
#define SAILARRIVE_OPTION_DEFAULT    7
#define SAILARRIVE_OPTION_FLAG40     8
#define SAILARRIVE_OPTION_FLAG4000   9
#define SAILARRIVE_OPTION_SUB        0xD
#define SAILARRIVE_OPTION_FAIL       0xE
#define SAILARRIVE_OPTION_FAIL_6     0x11
#define SAILPAUSE_MSG                0
#define SAILPAUSE_MSG_OPTIONS        1
#define SAILTRAINING_ALL             0xFFFF // ids of the training's dialog
#define SAILTRAINING_AGAIN           0xFFFE
#define SAILTRAINING_MSG_INTRO       0
#define SAILTRAINING_MSG_CONTINUE    1
#define SAILTRAINING_MSG_CONTINUE2   2
#define SAILTRAINING_MSG_PRAISE      3 // and the next two
#define SAILTRAINING_MSG_PRAISE_LAST 5
#define SAILTRAINING_MSG_DONE_QUOTA  6
#define SAILTRAINING_MSG_DONE        7
#define SAILTRAINING_MSG_QUESTION    8
#define SAILTRAINING_MSG_YESNO       9
#define SAILTRAINING_MSG_AGAIN       0xA
#define SAILTRAINING_MSG_LESSON      0xB
#define SAILTRAINING_PRAISE_COUNT    4

#define SAILMESSAGE_FILE_TUTORIAL 0x24
#define SAILMESSAGE_LANGUAGE_LAST OS_LANGUAGE_SPANISH
#define SAILMESSAGE_LANGUAGE_COUNT 6 // each ship has a tutorial file for each language
#define SAILMESSAGE_PATH_MAX      0x20

// the windows: the frame's piece in its file and the background's tiles
#define SAILMESSAGE_WINDOW_FILE    2
#define SAILMESSAGE_WINDOW_BG      1
#define SAILMESSAGE_WINDOW_PALETTE 0xE
#define SAILMESSAGE_WINDOW_TILE    0x41
#define SAILMESSAGE_WINDOW_FILL    0x40
#define SAILMESSAGE_CURSOR_SPEED   0x2000
#define SAILMESSAGE_SECOND_SCREEN_Y 0x114 // the window of the second screen is this far below the first
#define SAILMESSAGE_WIDE_WINDOW    0x20   // a window as wide as the screen has its text on the left

// the options' lines, in pixels
#define SAILMESSAGE_LINE_HEIGHT 0x10
#define SAILMESSAGE_TEXT_INSET  8

#define SAILMESSAGE_SELECT_DELAY     4
#define SAILMESSAGE_FRAMES_PER_LINE  0x18 // of an automatic page
#define SAILMESSAGE_HINT_PER_LINE    0x50 // of a page while the window slides off
#define SAILMESSAGE_HINT_TIMER_START 999
#define SAILMESSAGE_HINT_SCROLL_STEP 0x30
#define SAILMESSAGE_HINT_SEQUENCE    0xB
#define SAILMESSAGE_CLOSE_FRAMES     4

#define SAILPORTRAIT_FILE_WORK       0x35
#define SAILPORTRAIT_PALETTE_FLAGS   0x401
#define SAILPORTRAIT_SHIP_FLAG       0x1000
#define SAILPORTRAIT_CAMERA_Y        FLOAT_TO_FX32(-276.0)
#define SAILTRAINING_FILE_WORK       0x50

#define SAILMESSAGE_VS_JOHNNY_BONUS 10

// --------------------
// FUNCTION DECLS
// --------------------

static void SailMessageCommon__Init(StageTask *work, void *mpc, u16 winX, u16 winY, u16 winSizeX, u16 winSizeY, u16 textX, u16 textY, u16 textSizeX, u16 textSizeY,
                                    u16 choiceSizeX, u16 choiceSizeY);
static void *SailMessageCommon__LoadMPC(const char *name);
static void *SailMessageCommon__LoadTutorialText(OBS_DATA_WORK *work, u16 index);
static void SailArriveMessage__Destructor(Task *task);
static StageTask *SailArriveMessageOptionSuccess__Create(StageTask *parent);
static void SailArriveMessageOptionFail__Destructor(Task *task);
static void SailPauseMessage__Destructor(Task *task);
static StageTask *SailPauseMessageOptions__Create(StageTask *parent);
static void SailTrainingDialog__Destructor(Task *task);
static StageTask *SailTrainingYesNoOption__Create(StageTask *parent);
static void SailMessageCommon__SetupObject(StageTask *work);
static void SailMessageCommon__State_WaitForParent(StageTask *work);
static void SailMessageCommon__State_OpenWindow(StageTask *work);
static void SailMessageCommon__WatchChild(void);
static void SailPauseMessage__SetupObject(StageTask *work);
static void SailPauseMessage__State_WaitForParent(StageTask *work);
static void SailMessageCommon__StartTalking(StageTask *work);
static void SailMessageCommon__State_SelectOption(StageTask *work);
static void SailTrainingContinueOption__SetupObject(StageTask *work);
static void SailTrainingContinueOption__State_Select(StageTask *work);
static void SailMessageCommon__StartHint(StageTask *work);
static void SailMessageCommon__State_Hint(StageTask *work);
static void SailMessageCommon__StartClose(StageTask *work);
static void SailMessageCommon__State_CloseWindow(StageTask *work);
static void SailMessageCommon__Draw(StageTask *work);
static void SailMessageCommon__FontCallback(u32 type, FontAnimator *animator, void *context);
static void SailCharacterPortrait__SetupObject(StageTask *work);
static void SailCharacterPortrait__State_Show(StageTask *work);
void SailCharacterPortrait__Last(void); // also the ppLast of the HUD's icons

// --------------------
// VARIABLES
// --------------------

// the files of the message's archive are named <name><language><extension>
static char *sSailMessageExtension = ".mpc";
static char *sSailMessageLanguages[] = {
    [OS_LANGUAGE_JAPANESE] = "_jpn", [OS_LANGUAGE_ENGLISH] = "_eng", [OS_LANGUAGE_FRENCH] = "_fra",
    [OS_LANGUAGE_GERMAN] = "_deu",   [OS_LANGUAGE_ITALIAN] = "_ita", [OS_LANGUAGE_SPANISH] = "_spa",
};

// --------------------
// FUNCTIONS
// --------------------

// Makes a message's windows, its text and its cursor, at the places in tiles given for each.
NONMATCH_FUNC void SailMessageCommon__Init(StageTask *work, void *mpc, u16 winX, u16 winY, u16 winSizeX, u16 winSizeY, u16 textX, u16 textY, u16 textSizeX, u16 textSizeY, u16 choiceSizeX,
                             u16 choiceSizeY)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work, SailMessage);

    FontWindowAnimator__Load1(message->window, message->fontWindow, FONTWINDOWANIMATOR_FLAG_NONE, FONTWINDOWANIMATOR_ARC_WIN_SIMPLE, SAILMESSAGE_WINDOW_FILE, winX, winY, winSizeX,
                              winSizeY, FALSE, SAILMESSAGE_WINDOW_BG, SAILMESSAGE_WINDOW_PALETTE, SAILMESSAGE_WINDOW_TILE, SAILMESSAGE_WINDOW_FILL);
    if (message->window2 != NULL)
    {
        FontWindowAnimator__Load1(message->window2, message->fontWindow, FONTWINDOWANIMATOR_FLAG_NONE, FONTWINDOWANIMATOR_ARC_WIN_SIMPLE, SAILMESSAGE_WINDOW_FILE, winX, winY,
                                  winSizeX, winSizeY, TRUE, SAILMESSAGE_WINDOW_BG, SAILMESSAGE_WINDOW_PALETTE, SAILMESSAGE_WINDOW_TILE, SAILMESSAGE_WINDOW_FILL);
    }

    FontAnimator__LoadFont2(message->animator, message->fontWindow, FONTANIMATOR_FLAG_NONE, textX, textY, textSizeX, textSizeY, FALSE, 0, 0, 0);
    if (message->spriteCopy != NULL)
        FontSpriteCopy__Setup(message->spriteCopy, message->animator, FONTANIMATOR_FLAG_NONE, textX, textY, TRUE, 0, 0, 0);

    if (message->cursor != NULL)
    {
        FontWindowMWControl__Load(message->cursor, message->fontWindow, FONTWINDOWMW_FLAG_NONE, FONTWINDOWMW_FILL, choiceSizeX, choiceSizeY, FALSE, 0, 1, 1);
        SetPaletteAnimationSpeed(&message->cursor->paletteAnim, SAILMESSAGE_CURSOR_SPEED);
    }

    FontAnimator__LoadPaletteFunc2(message->animator);
    if (message->spriteCopy != NULL)
    {
        FontSpriteCopy__LoadPalette(message->spriteCopy);
        FontSpriteCopy__SetPosition(message->spriteCopy, 0, SAILMESSAGE_SECOND_SCREEN_Y);
    }

    FontAnimator__LoadMPCFile(message->animator, mpc);
    FontAnimator__SetMsgSequence(message->animator, message->sequence);
    FontAnimator__SetDialog(message->animator, 0);

    if (winSizeX >= SAILMESSAGE_WIDE_WINDOW)
        FontAnimator__InitStartPos(message->animator, 0, 0);
    else
        FontAnimator__InitStartPos(message->animator, 1, 0);

    FontWindowAnimator__SetWindowClosed(message->window);
    if (message->window2 != NULL)
        FontWindowAnimator__SetWindowClosed(message->window2);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x28
	ldr r4, [r0, #0x124]
	mov r0, #2
	mov r6, r2
	str r0, [sp]
	ldrh r0, [sp, #0x40]
	mov r5, r3
	str r6, [sp, #4]
	str r5, [sp, #8]
	mov r2, #0
	ldrh r3, [sp, #0x44]
	str r0, [sp, #0xc]
	mov r0, #1
	str r3, [sp, #0x10]
	str r2, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, #0xe
	str r0, [sp, #0x1c]
	mov r0, #0x41
	str r0, [sp, #0x20]
	mov r0, #0x40
	str r0, [sp, #0x24]
	mov r7, r1
	ldr r0, [r4, #4]
	ldr r1, [r4, #0]
	mov r3, r2
	bl FontWindowAnimator__Load1
	ldr r0, [r4, #8]
	cmp r0, #0
	beq _02171810
	mov r1, #2
	stmia sp, {r1, r6}
	ldrh r1, [sp, #0x40]
	str r5, [sp, #8]
	ldrh r2, [sp, #0x44]
	str r1, [sp, #0xc]
	mov r1, #1
	str r2, [sp, #0x10]
	str r1, [sp, #0x14]
	str r1, [sp, #0x18]
	mov r1, #0xe
	str r1, [sp, #0x1c]
	mov r1, #0x41
	str r1, [sp, #0x20]
	mov r1, #0x40
	mov r2, #0
	str r1, [sp, #0x24]
	ldr r1, [r4, #0]
	mov r3, r2
	bl FontWindowAnimator__Load1
_02171810:
	ldrh r2, [sp, #0x4c]
	ldrh r1, [sp, #0x50]
	ldrh r0, [sp, #0x54]
	str r2, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r2, #0
	str r2, [sp, #0xc]
	str r2, [sp, #0x10]
	str r2, [sp, #0x14]
	str r2, [sp, #0x18]
	ldrh r3, [sp, #0x48]
	ldr r0, [r4, #0xc]
	ldr r1, [r4, #0]
	bl FontAnimator__LoadFont2
	ldr r0, [r4, #0x10]
	cmp r0, #0
	beq _02171880
	ldrh r3, [sp, #0x4c]
	mov r1, #1
	mov r2, #0
	str r3, [sp]
	stmib sp, {r1, r2}
	str r2, [sp, #0xc]
	str r2, [sp, #0x10]
	ldrh r3, [sp, #0x48]
	ldr r1, [r4, #0xc]
	bl FontSpriteCopy__Setup
_02171880:
	ldr r0, [r4, #0x14]
	cmp r0, #0
	beq _021718C8
	ldrh r3, [sp, #0x58]
	ldrh r1, [sp, #0x5c]
	mov r2, #0
	str r3, [sp]
	stmib sp, {r1, r2}
	str r2, [sp, #0xc]
	mov r3, #1
	str r3, [sp, #0x10]
	str r3, [sp, #0x14]
	ldr r1, [r4, #0]
	bl FontWindowMWControl__Load
	ldr r0, [r4, #0x14]
	mov r1, #0x2000
	add r0, r0, #0x34
	bl SetPaletteAnimationSpeed
_021718C8:
	ldr r0, [r4, #0xc]
	bl FontAnimator__LoadPaletteFunc2
	ldr r0, [r4, #0x10]
	cmp r0, #0
	beq _021718F0
	bl FontSpriteCopy__LoadPalette
	ldr r0, [r4, #0x10]
	mov r1, #0
	mov r2, #0x114
	bl FontSpriteCopy__SetPosition
_021718F0:
	ldr r0, [r4, #0xc]
	mov r1, r7
	bl FontAnimator__LoadMPCFile
	ldrh r1, [r4, #0x24]
	ldr r0, [r4, #0xc]
	bl FontAnimator__SetMsgSequence
	ldr r0, [r4, #0xc]
	mov r1, #0
	bl FontAnimator__SetDialog
	ldrh r0, [sp, #0x40]
	cmp r0, #0x20
	blo _02171934
	mov r1, #0
	ldr r0, [r4, #0xc]
	mov r2, r1
	bl FontAnimator__InitStartPos
	b _02171944
_02171934:
	ldr r0, [r4, #0xc]
	mov r1, #1
	mov r2, #0
	bl FontAnimator__InitStartPos
_02171944:
	ldr r0, [r4, #4]
	bl FontWindowAnimator__SetWindowClosed
	ldr r0, [r4, #8]
	cmp r0, #0
	addeq sp, sp, #0x28
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	bl FontWindowAnimator__SetWindowClosed
	add sp, sp, #0x28
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Loads a message file of the archive, in the console's language.
NONMATCH_FUNC void *SailMessageCommon__LoadMPC(const char *name)
{
#ifdef NON_MATCHING
    char path[SAILMESSAGE_PATH_MAX];

    u8 language = GetGameLanguage();
    if (language > SAILMESSAGE_LANGUAGE_LAST)
        language = SAILMESSAGE_LANGUAGE_LAST;

    STD_CopyString(path, name);
    STD_ConcatenateString(path, sSailMessageLanguages[language]);
    STD_ConcatenateString(path, sSailMessageExtension);

    return ObjDataLoad(NULL, path, SailManager__GetArchive());
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	sub sp, sp, #0x20
	mov r5, r0
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	addls pc, pc, r0, lsl #2
	b _021719AC
_02171988:
	b _021719A0
	b _021719A0
	b _021719A0
	b _021719A0
	b _021719A0
	b _021719A0
_021719A0:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	b _021719B0
_021719AC:
	mov r0, #1
_021719B0:
	and r4, r0, #0xff
	cmp r4, #5
	add r0, sp, #0
	mov r1, r5
	movhi r4, #5
	bl STD_CopyString
	ldr r1, =0x0218D448
	add r0, sp, #0
	ldr r1, [r1, r4, lsl #2]
	bl STD_ConcatenateString
	ldr r1, =sSailMessageExtension
	add r0, sp, #0
	ldr r1, [r1, #0]
	bl STD_ConcatenateString
	bl SailManager__GetArchive
	mov r2, r0
	add r1, sp, #0
	mov r0, #0
	bl ObjDataLoad
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Loads the training's text for the ship and the language, or counts another user of it.
NONMATCH_FUNC void *SailMessageCommon__LoadTutorialText(OBS_DATA_WORK *work, u16 index)
{
#ifdef NON_MATCHING
    void *file = work->fileData;

    if (file != NULL)
    {
        ObjDataSet(work, file);
    }
    else
    {
        u8 language = GetGameLanguage();
        u16 first   = SailManager__GetShipType() * SAILMESSAGE_LANGUAGE_COUNT + index;
        if (language > SAILMESSAGE_LANGUAGE_LAST)
            language = SAILMESSAGE_LANGUAGE_LAST;

        file = ReadFileFromBundle("bb/sb.bb", (u16)(language + first), BINARYBUNDLE_AUTO_ALLOC_HEAD);
        ObjDataSet(work, file);
    }

    return file;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r0
	ldr r6, [r5, #0]
	mov r4, r1
	cmp r6, #0
	beq _02171A30
	mov r1, r6
	bl ObjDataSet
	b _02171AB0
_02171A30:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	addls pc, pc, r0, lsl #2
	b _02171A68
_02171A44:
	b _02171A5C
	b _02171A5C
	b _02171A5C
	b _02171A5C
	b _02171A5C
	b _02171A5C
_02171A5C:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	b _02171A6C
_02171A68:
	mov r0, #1
_02171A6C:
	and r6, r0, #0xff
	bl SailManager__GetShipType
	mov r1, #6
	mla r1, r0, r1, r4
	cmp r6, #5
	mov r0, r1, lsl #0x10
	movhi r6, #5
	add r0, r6, r0, lsr #16
	mov r1, r0, lsl #0x10
	ldr r0, =aBbSbBb
	mov r1, r1, lsr #0x10
	mov r2, #0
	bl ReadFileFromBundle
	mov r6, r0
	mov r0, r5
	mov r1, r6
	bl ObjDataSet
_02171AB0:
	mov r0, r6
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// The message of the arrival at the island: what it says depends on how the voyage ended.
NONMATCH_FUNC StageTask *SailArriveMessage__Create(void)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(SAILMESSAGE_PRIORITY, SAILMESSAGE_TASK_GROUP);
    SetTaskInFunc(work, SailMessageCommon__WatchChild);

    SailMessage *message = StageTask__AllocateWorker(work, sizeof(SailMessage));
    message->owner       = work;

    manager->flags |= SAILMANAGER_FLAG_1 | SAILMANAGER_FLAG_10;

    message->sequence = SAILARRIVE_MSG_DEFAULT;
    if ((manager->flags & SAILMANAGER_FLAG_40) != 0)
        message->sequence = SAILARRIVE_MSG_FLAG40;
    if ((manager->flags & SAILMANAGER_FLAG_20) != 0)
    {
        message->sequence = SAILARRIVE_MSG_FLAG20;
        if ((manager->flags & SAILMANAGER_FLAG_80000) != 0)
            message->sequence = SAILARRIVE_MSG_FLAG20_80000;
    }
    if ((manager->flags & SAILMANAGER_FLAG_4000) != 0)
    {
        message->sequence = SAILARRIVE_MSG_FLAG4000;
        if (!SaveGame__HasEncounteredJohnny())
            message->sequence = SAILARRIVE_MSG_NO_JOHNNY;
    }
    if (manager->missionType == MISSION_TYPE_TRAINING)
        message->sequence = SAILARRIVE_MSG_MISSION1;
    if (SailManager__GetShipType() == SHIP_SUBMARINE)
    {
        if (message->sequence == SAILARRIVE_MSG_FLAG20_80000)
            message->sequence = SAILARRIVE_MSG_SUB0;
        if (message->sequence == SAILARRIVE_MSG_FLAG20)
            message->sequence = SAILARRIVE_MSG_SUB1;
        if (message->sequence == SAILARRIVE_MSG_DEFAULT)
            message->sequence = SAILARRIVE_MSG_SUB3;
    }

    SetTaskDestructorEvent(work->taskRef, SailArriveMessage__Destructor);
    FontWindowAnimator__Release(&manager->fontWindow1);
    FontAnimator__Release(&manager->fontAnimator1);

    message->fontWindow = &manager->fontWindow;
    message->window     = &manager->fontWindow1;
    message->animator   = &manager->fontAnimator1;
    message->cursor     = NULL;

    SailMessageCommon__Init(work, SailMessageCommon__LoadMPC("sb_arrive_msg"), 0, 0, 0x20, 8, 8, 1, 0x20, 8, 0, 0);
    renderCoreGFXControlA.bgPosition[1].y = 0;
    SailCharacterPortrait__Create(work);

    if (manager->missionType != MISSION_TYPE_TRAINING && message->sequence != SAILARRIVE_MSG_DEFAULT && message->sequence != SAILARRIVE_MSG_SUB3
        && message->sequence != SAILARRIVE_MSG_NO_JOHNNY)
    {
        message->child = SailArriveMessageOptionSuccess__Create(work);
    }

    if (message->sequence == SAILARRIVE_MSG_DEFAULT || message->sequence == SAILARRIVE_MSG_SUB3)
        message->selection = 1;

    SailMessageCommon__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #0x20
	bl SailManager__GetWork
	mov r6, r0
	mov r0, #0x69
	mov r1, #2
	bl CreateStageTaskEx_
	ldr r2, =SailMessageCommon__WatchChild
	mov r4, r0
	mov r1, #0x34
	str r2, [r4, #0xf8]
	bl StageTask__AllocateWorker
	mov r5, r0
	str r4, [r5, #0x18]
	ldr r1, [r6, #0x24]
	mov r0, #3
	orr r1, r1, #0x11
	str r1, [r6, #0x24]
	strh r0, [r5, #0x24]
	ldr r0, [r6, #0x24]
	tst r0, #0x40
	movne r0, #2
	strneh r0, [r5, #0x24]
	ldr r0, [r6, #0x24]
	tst r0, #0x20
	beq _02171B3C
	mov r0, #1
	strh r0, [r5, #0x24]
	ldr r0, [r6, #0x24]
	tst r0, #0x80000
	movne r0, #0
	strneh r0, [r5, #0x24]
_02171B3C:
	ldr r0, [r6, #0x24]
	tst r0, #0x4000
	beq _02171B60
	mov r0, #4
	strh r0, [r5, #0x24]
	bl SaveGame__HasEncounteredJohnny
	cmp r0, #0
	moveq r0, #6
	streqh r0, [r5, #0x24]
_02171B60:
	ldrh r0, [r6, #0x12]
	cmp r0, #1
	moveq r0, #5
	streqh r0, [r5, #0x24]
	bl SailManager__GetShipType
	cmp r0, #3
	bne _02171BAC
	ldrh r0, [r5, #0x24]
	cmp r0, #0
	moveq r0, #0xa
	streqh r0, [r5, #0x24]
	ldrh r0, [r5, #0x24]
	cmp r0, #1
	moveq r0, #0xb
	streqh r0, [r5, #0x24]
	ldrh r0, [r5, #0x24]
	cmp r0, #3
	moveq r0, #0xc
	streqh r0, [r5, #0x24]
_02171BAC:
	ldr r0, [r4, #0x120]
	ldr r1, =SailArriveMessage__Destructor
	bl SetTaskDestructorEvent
	add r0, r6, #0x174
	bl FontWindowAnimator__Release
	add r0, r6, #0x23c
	bl FontAnimator__Release
	add r0, r6, #0xc4
	str r0, [r5]
	add r0, r6, #0x174
	str r0, [r5, #4]
	add r0, r6, #0x23c
	str r0, [r5, #0xc]
	mov r0, #0
	str r0, [r5, #0x14]
	ldr r0, =aSbArriveMsg
	bl SailMessageCommon__LoadMPC
	mov r3, #0x20
	mov r1, r0
	str r3, [sp]
	mov r2, #8
	str r2, [sp, #4]
	str r2, [sp, #8]
	mov r0, #1
	str r0, [sp, #0xc]
	str r3, [sp, #0x10]
	str r2, [sp, #0x14]
	mov r2, #0
	str r2, [sp, #0x18]
	mov r0, r4
	mov r3, r2
	str r2, [sp, #0x1c]
	bl SailMessageCommon__Init
	ldr r1, =renderCoreGFXControlA
	mov r2, #0
	mov r0, r4
	strh r2, [r1, #6]
	bl SailCharacterPortrait__Create
	ldrh r0, [r6, #0x12]
	cmp r0, #1
	ldrneh r0, [r5, #0x24]
	cmpne r0, #3
	cmpne r0, #0xc
	cmpne r0, #6
	beq _02171C6C
	mov r0, r4
	bl SailArriveMessageOptionSuccess__Create
	str r0, [r5, #0x1c]
_02171C6C:
	ldrh r0, [r5, #0x24]
	cmp r0, #3
	cmpne r0, #0xc
	moveq r0, #1
	streqh r0, [r5, #0x2a]
	mov r0, r4
	bl SailMessageCommon__SetupObject
	mov r0, r4
	add sp, sp, #0x20
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// The message is over: what comes next in the voyage is chosen from the answer.
NONMATCH_FUNC void SailArriveMessage__Destructor(Task *task)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();
    StageTask *work      = TaskGetWork(task, StageTask);
    SailMessage *message = GetStageTaskWorker(work, SailMessage);

    switch (message->selection)
    {
        case 0:
            if ((manager->flags & SAILMANAGER_FLAG_4000) != 0)
                manager->nextEvent = 3;
            else if ((manager->flags & SAILMANAGER_FLAG_40) != 0)
                manager->nextEvent = 2;
            else
                manager->nextEvent = 1;
            break;

        case 1:
            if ((manager->flags & SAILMANAGER_FLAG_4000) == 0)
            {
                manager->nextEvent = 0;
            }
            else
            {
                manager->flags |= SAILMANAGER_FLAG_20000 | SAILMANAGER_FLAG_8;
                manager->nextEvent = 3;
            }
            break;
    }

    manager->flags &= ~SAILMANAGER_FLAG_1;
    manager->flags &= ~SAILMANAGER_FLAG_10;
    StageTask_Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl SailManager__GetWork
	mov r4, r0
	mov r0, r5
	bl GetTaskWork_
	ldr r0, [r0, #0x124]
	ldrsh r0, [r0, #0x2a]
	cmp r0, #0
	beq _02171CD8
	cmp r0, #1
	beq _02171D10
	b _02171D40
_02171CD8:
	ldr r0, [r4, #0x24]
	tst r0, #0x4000
	beq _02171CF4
	add r0, r4, #0x500
	mov r1, #3
	strh r1, [r0, #0xd0]
	b _02171D40
_02171CF4:
	tst r0, #0x40
	add r0, r4, #0x500
	movne r1, #2
	strneh r1, [r0, #0xd0]
	moveq r1, #1
	streqh r1, [r0, #0xd0]
	b _02171D40
_02171D10:
	ldr r0, [r4, #0x24]
	tst r0, #0x4000
	addeq r0, r4, #0x500
	moveq r1, #0
	streqh r1, [r0, #0xd0]
	beq _02171D40
	orr r0, r0, #0x20000
	orr r0, r0, #8
	str r0, [r4, #0x24]
	add r0, r4, #0x500
	mov r1, #3
	strh r1, [r0, #0xd0]
_02171D40:
	ldr r1, [r4, #0x24]
	mov r0, r5
	bic r1, r1, #1
	bic r1, r1, #0x10
	str r1, [r4, #0x24]
	bl StageTask_Destructor
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// The answers under the arrival's message.
NONMATCH_FUNC StageTask *SailArriveMessageOptionSuccess__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(SAILMESSAGE_PRIORITY_OPTION, SAILMESSAGE_TASK_GROUP);
    SetTaskInFunc(work, SailMessageCommon__WatchChild);

    SailMessage *message = StageTask__AllocateWorker(work, sizeof(SailMessage));
    message->owner       = work;
    StageTask__SetParent(work, parent, STAGE_TASK_FLAG_NONE);

    message->sequence = SAILARRIVE_OPTION_DEFAULT;
    if ((manager->flags & SAILMANAGER_FLAG_40) != 0)
        message->sequence = SAILARRIVE_OPTION_FLAG40;
    if ((manager->flags & SAILMANAGER_FLAG_4000) != 0)
        message->sequence = SAILARRIVE_OPTION_FLAG4000;
    if (SailManager__GetShipType() == SHIP_SUBMARINE && message->sequence == SAILARRIVE_OPTION_DEFAULT)
        message->sequence = SAILARRIVE_OPTION_SUB;

    message->choiceMax = 1;
    FontWindowAnimator__Release(&manager->fontWindow3);
    FontAnimator__Release(&manager->fontAnimator2);
    FontWindowMWControl__Release(&manager->fontWindowMW);

    message->fontWindow = &manager->fontWindow;
    message->window     = &manager->fontWindow3;
    message->animator   = &manager->fontAnimator2;
    message->cursor     = &manager->fontWindowMW;

    void *mpc = SailMessageCommon__LoadMPC("sb_arrive_msg");
    SailMessageCommon__Init(work, mpc, 8, 0xA, 0x10, 6, 8, 0xB, 0x10, 6, 0x70, 0x10);
    FontAnimator__LoadMPCFile(message->animator, mpc);
    FontAnimator__SetMsgSequence(message->animator, message->sequence);
    FontAnimator__SetDialog(message->animator, 0);
    FontAnimator__InitStartPos(message->animator, 1, 0);
    FontWindowAnimator__SetWindowClosed(message->window);
    SailMessageCommon__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x20
	mov r7, r0
	bl SailManager__GetWork
	mov r6, r0
	mov r0, #5
	mov r1, #2
	bl CreateStageTaskEx_
	ldr r2, =SailMessageCommon__WatchChild
	mov r4, r0
	mov r1, #0x34
	str r2, [r4, #0xf8]
	bl StageTask__AllocateWorker
	mov r5, r0
	mov r0, r4
	mov r1, r7
	mov r2, #0
	str r4, [r5, #0x18]
	bl StageTask__SetParent
	mov r0, #7
	strh r0, [r5, #0x24]
	ldr r0, [r6, #0x24]
	tst r0, #0x40
	movne r0, #8
	strneh r0, [r5, #0x24]
	ldr r0, [r6, #0x24]
	tst r0, #0x4000
	movne r0, #9
	strneh r0, [r5, #0x24]
	bl SailManager__GetShipType
	cmp r0, #3
	ldreqh r0, [r5, #0x24]
	mov r1, #1
	cmpeq r0, #7
	moveq r0, #0xd
	streqh r0, [r5, #0x24]
	add r0, r6, #0x300
	strh r1, [r5, #0x2c]
	bl FontWindowAnimator__Release
	add r0, r6, #0x364
	bl FontAnimator__Release
	add r0, r6, #0x28
	add r0, r0, #0x400
	bl FontWindowMWControl__Release
	add r0, r6, #0xc4
	str r0, [r5]
	add r0, r6, #0x300
	str r0, [r5, #4]
	add r0, r6, #0x364
	str r0, [r5, #0xc]
	add r0, r6, #0x28
	add r0, r0, #0x400
	str r0, [r5, #0x14]
	ldr r0, =aSbArriveMsg
	bl SailMessageCommon__LoadMPC
	mov r3, #0x10
	mov r6, r0
	str r3, [sp]
	mov r1, #6
	str r1, [sp, #4]
	mov r2, #8
	str r2, [sp, #8]
	mov r0, #0xb
	str r0, [sp, #0xc]
	str r3, [sp, #0x10]
	str r1, [sp, #0x14]
	mov r0, #0x70
	str r0, [sp, #0x18]
	str r3, [sp, #0x1c]
	mov r0, r4
	mov r1, r6
	mov r3, #0xa
	bl SailMessageCommon__Init
	ldr r0, [r5, #0xc]
	mov r1, r6
	bl FontAnimator__LoadMPCFile
	ldrh r1, [r5, #0x24]
	ldr r0, [r5, #0xc]
	bl FontAnimator__SetMsgSequence
	ldr r0, [r5, #0xc]
	mov r1, #0
	bl FontAnimator__SetDialog
	ldr r0, [r5, #0xc]
	mov r1, #1
	mov r2, #0
	bl FontAnimator__InitStartPos
	ldr r0, [r5, #4]
	bl FontWindowAnimator__SetWindowClosed
	mov r0, r4
	bl SailMessageCommon__SetupObject
	mov r0, r4
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// The question after a voyage that failed: try again or not.
NONMATCH_FUNC StageTask *SailArriveMessageOptionFail__Create(void)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(SAILMESSAGE_PRIORITY_OPTION, SAILMESSAGE_TASK_GROUP);
    SetTaskPauseLevel(work->taskRef, SAILMESSAGE_PAUSE_LEVEL);

    SailMessage *message = StageTask__AllocateWorker(work, sizeof(SailMessage));
    message->owner       = work;

    manager->flags |= SAILMANAGER_FLAG_1 | SAILMANAGER_FLAG_10;
    SetTaskDestructorEvent(work->taskRef, SailArriveMessageOptionFail__Destructor);

    message->sequence  = SAILARRIVE_OPTION_FAIL;
    message->choiceMax = 2;
    u16 height         = 8;
    if (manager->missionType == MISSION_TYPE_REACH_GOAL)
    {
        message->sequence = SAILARRIVE_OPTION_FAIL_6;
        height            = 6;
        message->choiceMax--;
    }

    FontWindowAnimator__Release(&manager->fontWindow3);
    FontAnimator__Release(&manager->fontAnimator2);
    FontWindowMWControl__Release(&manager->fontWindowMW);

    message->fontWindow = &manager->fontWindow;
    message->window     = &manager->fontWindow3;
    message->animator   = &manager->fontAnimator2;
    message->cursor     = &manager->fontWindowMW;

    SailMessageCommon__Init(work, SailMessageCommon__LoadMPC("sb_arrive_msg"), 8, 8, 0x10, height, 8, 9, 0x10, height, 0x70, 0x10);
    SailMessageCommon__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x20
	bl SailManager__GetWork
	mov r6, r0
	mov r0, #5
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	ldr r0, [r4, #0x120]
	mov r1, #3
	bl SetTaskPauseLevel
	mov r0, r4
	mov r1, #0x34
	bl StageTask__AllocateWorker
	mov r5, r0
	str r4, [r5, #0x18]
	ldr r0, [r6, #0x24]
	ldr r1, =SailArriveMessageOptionFail__Destructor
	orr r0, r0, #0x11
	str r0, [r6, #0x24]
	ldr r0, [r4, #0x120]
	bl SetTaskDestructorEvent
	mov r0, #0xe
	strh r0, [r5, #0x24]
	mov r0, #2
	strh r0, [r5, #0x2c]
	ldrh r0, [r6, #0x12]
	mov r7, #8
	cmp r0, #6
	bne _02171F68
	mov r0, #0x11
	strh r0, [r5, #0x24]
	ldrsh r0, [r5, #0x2c]
	mov r7, #6
	sub r0, r0, #1
	strh r0, [r5, #0x2c]
_02171F68:
	add r0, r6, #0x300
	bl FontWindowAnimator__Release
	add r0, r6, #0x364
	bl FontAnimator__Release
	add r0, r6, #0x28
	add r0, r0, #0x400
	bl FontWindowMWControl__Release
	add r0, r6, #0xc4
	str r0, [r5]
	add r0, r6, #0x300
	str r0, [r5, #4]
	add r0, r6, #0x364
	str r0, [r5, #0xc]
	add r0, r6, #0x28
	add r0, r0, #0x400
	str r0, [r5, #0x14]
	ldr r0, =aSbArriveMsg
	bl SailMessageCommon__LoadMPC
	mov r3, #0x10
	mov r1, r0
	stmia sp, {r3, r7}
	mov r2, #8
	str r2, [sp, #8]
	mov r0, #9
	str r0, [sp, #0xc]
	str r3, [sp, #0x10]
	str r7, [sp, #0x14]
	mov r0, #0x70
	str r0, [sp, #0x18]
	str r3, [sp, #0x1c]
	mov r0, r4
	mov r3, r2
	bl SailMessageCommon__Init
	mov r0, r4
	bl SailMessageCommon__SetupObject
	mov r0, r4
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Acts on the answer: the voyage is set to start again, or is left.
NONMATCH_FUNC void SailArriveMessageOptionFail__Destructor(Task *task)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();
    GameState *state     = &gameState;
    StageTask *work      = TaskGetWork(task, StageTask);
    SailMessage *message = GetStageTaskWorker(work, SailMessage);

    // with one option fewer, the second one is the third
    if (manager->missionType == MISSION_TYPE_REACH_GOAL && message->selection == 1)
        message->selection = 2;

    if (message->selection != 0 && message->selection != 1)
    {
        if (message->selection == 2)
            manager->flags |= SAILMANAGER_FLAG_2000000;
    }
    else
    {
        manager->nextEvent = 4;
        if (message->selection == 0)
            manager->flags |= SAILMANAGER_FLAG_8000;
        else
            manager->flags |= SAILMANAGER_FLAG_40000;

        state->missionType                     = manager->missionType;
        state->missionConfig.sail.courseID     = manager->missionID;
        state->missionConfig.sail.unknown      = manager->missionQuota;
        state->sailStoredShipHealth            = manager->field_2C;
        state->sailVsJohnny                    = manager->isRivalRace;
        state->sailVsJohnnyID                  = manager->rivalRaceID;
        if ((manager->flags & SAILMANAGER_FLAG_100000) != 0)
            state->sailVsJohnnyID += SAILMESSAGE_VS_JOHNNY_BONUS;
        manager->flags |= SAILMANAGER_FLAG_2000000;
    }

    manager->flags &= ~SAILMANAGER_FLAG_1;
    manager->flags &= ~SAILMANAGER_FLAG_10;
    StageTask_Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	bl SailManager__GetWork
	mov r4, r0
	mov r0, r6
	ldr r5, =gameState
	bl GetTaskWork_
	ldrh r1, [r4, #0x12]
	ldr r2, [r0, #0x124]
	cmp r1, #6
	ldreqsh r0, [r2, #0x2a]
	cmpeq r0, #1
	moveq r0, #2
	streqh r0, [r2, #0x2a]
	ldrsh r0, [r2, #0x2a]
	cmp r0, #0
	cmpne r0, #1
	beq _02172064
	cmp r0, #2
	ldreq r0, [r4, #0x24]
	orreq r0, r0, #0x2000000
	streq r0, [r4, #0x24]
	b _021720D8
_02172064:
	add r0, r4, #0x500
	mov r1, #4
	strh r1, [r0, #0xd0]
	ldrsh r0, [r2, #0x2a]
	cmp r0, #0
	ldr r0, [r4, #0x24]
	orreq r0, r0, #0x8000
	orrne r0, r0, #0x40000
	str r0, [r4, #0x24]
	ldrh r0, [r4, #0x12]
	str r0, [r5, #0x70]
	ldrh r0, [r4, #0x14]
	str r0, [r5, #0x74]
	ldr r0, [r4, #0x18]
	str r0, [r5, #0x78]
	ldr r0, [r4, #0x2c]
	str r0, [r5, #0xac]
	ldr r0, [r4, #0xc]
	str r0, [r5, #0xa4]
	ldrh r0, [r4, #0x10]
	strh r0, [r5, #0xb4]
	ldr r0, [r4, #0x24]
	tst r0, #0x100000
	ldrneh r0, [r5, #0xb4]
	addne r0, r0, #0xa
	strneh r0, [r5, #0xb4]
	ldr r0, [r4, #0x24]
	orr r0, r0, #0x2000000
	str r0, [r4, #0x24]
_021720D8:
	ldr r1, [r4, #0x24]
	mov r0, r6
	bic r1, r1, #1
	bic r1, r1, #0x10
	str r1, [r4, #0x24]
	bl StageTask_Destructor
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// The message of the pause.
NONMATCH_FUNC StageTask *SailPauseMessage__Create(void)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();
    u16 lines            = 0;

    StageTask *work = CreateStageTaskSimpleEx(SAILMESSAGE_PRIORITY, SAILMESSAGE_TASK_GROUP);
    SetTaskPauseLevel(work->taskRef, SAILMESSAGE_PAUSE_LEVEL);
    SetTaskInFunc(work, SailMessageCommon__WatchChild);

    SailMessage *message = StageTask__AllocateWorker(work, sizeof(SailMessage));
    message->owner       = work;

    manager->flags |= SAILMANAGER_FLAG_10;
    message->flags |= SAILMESSAGE_FLAG_INSTANT_TEXT;
    message->sequence = SAILPAUSE_MSG;
    SetTaskDestructorEvent(work->taskRef, SailPauseMessage__Destructor);
    FontWindowAnimator__Release(&manager->fontWindow4);
    FontAnimator__Release(&manager->fontAnimator3);

    message->fontWindow = &manager->fontWindow;
    message->window     = &manager->fontWindow4;
    message->animator   = &manager->fontAnimator3;
    message->cursor     = NULL;

    void *mpc = SailMessageCommon__LoadMPC("sb_pause_msg");
    if ((manager->flags & SAILMANAGER_FLAG_FREEZE_DAYTIME_TIMER) != 0 && manager->missionQuota != 0)
        lines = 4;

    SailMessageCommon__Init(work, mpc, 8, lines + 6, 0x10, 4, 8, lines + 7, 0x10, 4, 0, 0);
    renderCoreGFXControlA.bgPosition[1].y = 0;

    // with a quota to reach, there is nothing to choose
    if ((manager->flags & SAILMANAGER_FLAG_FREEZE_DAYTIME_TIMER) != 0 && manager->missionQuota != 0)
        message->flags |= SAILMESSAGE_FLAG_START_CLOSES;
    else
        message->child = SailPauseMessageOptions__Create(work);

    SailPauseMessage__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x20
	bl SailManager__GetWork
	mov r6, r0
	mov r0, #0x69
	mov r1, #2
	mov r7, #0
	bl CreateStageTaskEx_
	mov r4, r0
	ldr r0, [r4, #0x120]
	mov r1, #3
	bl SetTaskPauseLevel
	ldr r2, =SailMessageCommon__WatchChild
	mov r0, r4
	mov r1, #0x34
	str r2, [r4, #0xf8]
	bl StageTask__AllocateWorker
	mov r5, r0
	str r4, [r5, #0x18]
	ldr r1, [r6, #0x24]
	mov r0, r7
	orr r1, r1, #0x10
	str r1, [r6, #0x24]
	ldrh r2, [r5, #0x26]
	ldr r1, =SailPauseMessage__Destructor
	orr r2, r2, #0x20
	strh r2, [r5, #0x26]
	strh r0, [r5, #0x24]
	ldr r0, [r4, #0x120]
	bl SetTaskDestructorEvent
	add r0, r6, #0xa8
	add r0, r0, #0x400
	bl FontWindowAnimator__Release
	add r0, r6, #0x10c
	add r0, r0, #0x400
	bl FontAnimator__Release
	add r0, r6, #0xc4
	str r0, [r5]
	add r0, r6, #0xa8
	add r0, r0, #0x400
	str r0, [r5, #4]
	add r0, r6, #0x10c
	add r0, r0, #0x400
	str r0, [r5, #0xc]
	mov r0, r7
	str r0, [r5, #0x14]
	ldr r0, =aSbPauseMsg
	bl SailMessageCommon__LoadMPC
	mov r1, r0
	ldr r0, [r6, #0x24]
	mov lr, #0x10
	tst r0, #0x1000
	ldrne r0, [r6, #0x18]
	mov ip, #4
	cmpne r0, #0
	movne r7, #4
	add r0, r7, #7
	add r2, r7, #6
	mov r3, r2, lsl #0x10
	str lr, [sp]
	mov r0, r0, lsl #0x10
	str ip, [sp, #4]
	mov r2, #8
	str r2, [sp, #8]
	mov r0, r0, lsr #0x10
	str r0, [sp, #0xc]
	str lr, [sp, #0x10]
	str ip, [sp, #0x14]
	mov r7, #0
	str r7, [sp, #0x18]
	mov r0, r4
	mov r3, r3, lsr #0x10
	str r7, [sp, #0x1c]
	bl SailMessageCommon__Init
	ldr r0, =renderCoreGFXControlA
	mov r1, r7
	strh r1, [r0, #6]
	ldr r0, [r6, #0x24]
	tst r0, #0x1000
	ldrne r0, [r6, #0x18]
	cmpne r0, #0
	beq _02172250
	ldrh r0, [r5, #0x26]
	orr r0, r0, #0x40
	strh r0, [r5, #0x26]
	b _0217225C
_02172250:
	mov r0, r4
	bl SailPauseMessageOptions__Create
	str r0, [r5, #0x1c]
_0217225C:
	mov r0, r4
	bl SailPauseMessage__SetupObject
	mov r0, r4
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Ends the pause message.
NONMATCH_FUNC void SailPauseMessage__Destructor(Task *task)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();
    TaskGetWork(task, StageTask);

    manager->flags &= ~SAILMANAGER_FLAG_10;
    StageTask_Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl SailManager__GetWork
	mov r4, r0
	mov r0, r5
	bl GetTaskWork_
	ldr r1, [r4, #0x24]
	mov r0, r5
	bic r1, r1, #0x10
	str r1, [r4, #0x24]
	bl StageTask_Destructor
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// The options of the pause.
NONMATCH_FUNC StageTask *SailPauseMessageOptions__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(SAILMESSAGE_PRIORITY_OPTION, SAILMESSAGE_TASK_GROUP);
    SetTaskPauseLevel(work->taskRef, SAILMESSAGE_PAUSE_LEVEL);
    SetTaskInFunc(work, SailMessageCommon__WatchChild);

    SailMessage *message = StageTask__AllocateWorker(work, sizeof(SailMessage));
    message->owner       = work;
    StageTask__SetParent(work, parent, STAGE_TASK_FLAG_NONE);

    message->sequence  = SAILPAUSE_MSG_OPTIONS;
    message->choiceMax = 2;
    message->flags |= SAILMESSAGE_FLAG_INSTANT_TEXT | SAILMESSAGE_FLAG_START_CLOSES;

    FontWindowAnimator__Release(&manager->fontWindow3);
    FontAnimator__Release(&manager->fontAnimator2);
    FontWindowMWControl__Release(&manager->fontWindowMW);

    message->fontWindow = &manager->fontWindow;
    message->window     = &manager->fontWindow3;
    message->animator   = &manager->fontAnimator2;
    message->cursor     = &manager->fontWindowMW;

    SailMessageCommon__Init(work, SailMessageCommon__LoadMPC("sb_pause_msg"), 8, 0xA, 0x10, 8, 8, 0xB, 0x10, 8, 0x70, 0x10);
    SailPauseMessage__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #0x20
	mov r4, r0
	bl SailManager__GetWork
	mov r6, r0
	mov r0, #5
	mov r1, #2
	bl CreateStageTaskEx_
	mov r5, r0
	ldr r0, [r5, #0x120]
	mov r1, #3
	bl SetTaskPauseLevel
	ldr r1, =SailMessageCommon__WatchChild
	mov r0, r5
	str r1, [r5, #0xf8]
	mov r1, #0x34
	bl StageTask__AllocateWorker
	mov r1, r4
	mov r4, r0
	mov r0, r5
	mov r2, #0
	str r5, [r4, #0x18]
	bl StageTask__SetParent
	mov r0, #1
	strh r0, [r4, #0x24]
	mov r0, #2
	strh r0, [r4, #0x2c]
	ldrh r1, [r4, #0x26]
	add r0, r6, #0x300
	orr r1, r1, #0x60
	strh r1, [r4, #0x26]
	bl FontWindowAnimator__Release
	add r0, r6, #0x364
	bl FontAnimator__Release
	add r0, r6, #0x28
	add r0, r0, #0x400
	bl FontWindowMWControl__Release
	add r0, r6, #0xc4
	str r0, [r4]
	add r0, r6, #0x300
	str r0, [r4, #4]
	add r0, r6, #0x364
	str r0, [r4, #0xc]
	add r0, r6, #0x28
	add r0, r0, #0x400
	str r0, [r4, #0x14]
	ldr r0, =aSbPauseMsg
	bl SailMessageCommon__LoadMPC
	mov r3, #0x10
	mov r1, r0
	str r3, [sp]
	mov r2, #8
	str r2, [sp, #4]
	str r2, [sp, #8]
	mov r0, #0xb
	str r0, [sp, #0xc]
	str r3, [sp, #0x10]
	str r2, [sp, #0x14]
	mov r0, #0x70
	str r0, [sp, #0x18]
	str r3, [sp, #0x1c]
	mov r0, r5
	mov r3, #0xa
	bl SailMessageCommon__Init
	mov r0, r5
	bl SailPauseMessage__SetupObject
	mov r0, r5
	add sp, sp, #0x20
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// The captain's lesson in the training; id tells which part of it.
NONMATCH_FUNC StageTask *SailTrainingDialog__Create(u16 id)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(SAILMESSAGE_PRIORITY, SAILMESSAGE_TASK_GROUP);
    SetTaskInFunc(work, SailMessageCommon__WatchChild);

    SailMessage *message = StageTask__AllocateWorker(work, sizeof(SailMessage));
    message->owner       = work;

    manager->flags |= SAILMANAGER_FLAG_1 | SAILMANAGER_FLAG_10;

    message->sequence = SAILTRAINING_MSG_INTRO;
    if (id != 0)
    {
        if (id == SAILTRAINING_ALL)
        {
            message->sequence = SAILTRAINING_MSG_QUESTION;
        }
        else if (id == SAILTRAINING_AGAIN)
        {
            message->sequence = SAILTRAINING_MSG_AGAIN;
            message->flags |= SAILMESSAGE_FLAG_ASK_CONTINUE;
        }
        else
        {
            message->sequence = id + SAILTRAINING_MSG_LESSON;
            message->flags |= SAILMESSAGE_FLAG_SCROLL_OUT;
            message->flags |= SAILMESSAGE_FLAG_ASK_CONTINUE;
        }
    }
    else
    {
        message->flags |= SAILMESSAGE_FLAG_ASK_CONTINUE;
    }

    SetTaskDestructorEvent(work->taskRef, SailTrainingDialog__Destructor);
    FontWindowAnimator__Release(&manager->fontWindow2);
    FontWindowAnimator__Release(&manager->fontWindow1);
    FontAnimator__Release(&manager->fontAnimator1);

    message->fontWindow = &manager->fontWindow;
    message->window     = &manager->fontWindow1;
    message->window2    = &manager->fontWindow2;
    message->animator   = &manager->fontAnimator1;
    message->spriteCopy = &manager->fontSpriteCopy;
    message->cursor     = NULL;

    message->tutorialFile = SailMessageCommon__LoadTutorialText(GetObjectFileWork(SAILTRAINING_FILE_WORK), SAILMESSAGE_FILE_TUTORIAL);
    SailMessageCommon__Init(work, message->tutorialFile, 0, 0, 0x20, 8, 8, 1, 0x20, 8, 0, 0);
    renderCoreGFXControlA.bgPosition[1].y = 0;
    renderCoreGFXControlB.bgPosition[1].y = -SAILMESSAGE_SECOND_SCREEN_Y;
    SailCharacterPortrait__Create(work);

    if (message->sequence == SAILTRAINING_MSG_QUESTION)
        message->child = SailTrainingYesNoOption__Create(work);

    SailMessageCommon__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x20
	mov r7, r0
	bl SailManager__GetWork
	mov r6, r0
	mov r0, #0x69
	mov r1, #2
	bl CreateStageTaskEx_
	ldr r2, =SailMessageCommon__WatchChild
	mov r4, r0
	mov r1, #0x34
	str r2, [r4, #0xf8]
	bl StageTask__AllocateWorker
	mov r5, r0
	str r4, [r5, #0x18]
	ldr r1, [r6, #0x24]
	mov r0, #0
	orr r1, r1, #0x11
	str r1, [r6, #0x24]
	strh r0, [r5, #0x24]
	cmp r7, #0
	beq _02172480
	ldr r0, =0x0000FFFF
	cmp r7, r0
	moveq r0, #8
	streqh r0, [r5, #0x24]
	beq _0217248C
	sub r0, r0, #1
	cmp r7, r0
	bne _0217245C
	mov r0, #0xa
	strh r0, [r5, #0x24]
	ldrh r0, [r5, #0x26]
	orr r0, r0, #0x100
	strh r0, [r5, #0x26]
	b _0217248C
_0217245C:
	add r0, r7, #0xb
	strh r0, [r5, #0x24]
	ldrh r0, [r5, #0x26]
	orr r0, r0, #0x80
	strh r0, [r5, #0x26]
	ldrh r0, [r5, #0x26]
	orr r0, r0, #0x100
	strh r0, [r5, #0x26]
	b _0217248C
_02172480:
	ldrh r0, [r5, #0x26]
	orr r0, r0, #0x100
	strh r0, [r5, #0x26]
_0217248C:
	ldr r0, [r4, #0x120]
	ldr r1, =SailTrainingDialog__Destructor
	bl SetTaskDestructorEvent
	add r0, r6, #0x1d8
	bl FontWindowAnimator__Release
	add r0, r6, #0x174
	bl FontWindowAnimator__Release
	add r0, r6, #0x23c
	bl FontAnimator__Release
	add r0, r6, #0xc4
	str r0, [r5]
	add r0, r6, #0x174
	str r0, [r5, #4]
	add r0, r6, #0x1d8
	str r0, [r5, #8]
	add r0, r6, #0x23c
	str r0, [r5, #0xc]
	add r0, r6, #0x7c
	add r0, r0, #0x400
	str r0, [r5, #0x10]
	mov r0, #0
	str r0, [r5, #0x14]
	mov r0, #0x50
	bl GetObjectFileWork
	mov r1, #0x24
	bl SailMessageCommon__LoadTutorialText
	str r0, [r5, #0x30]
	mov r2, #0x20
	str r2, [sp]
	mov r1, #8
	str r1, [sp, #4]
	str r1, [sp, #8]
	mov r0, #1
	str r0, [sp, #0xc]
	str r2, [sp, #0x10]
	str r1, [sp, #0x14]
	mov r2, #0
	str r2, [sp, #0x18]
	str r2, [sp, #0x1c]
	mov r0, r4
	ldr r1, [r5, #0x30]
	mov r3, r2
	bl SailMessageCommon__Init
	mov r1, #0
	ldr r0, =renderCoreGFXControlA
	ldr r2, =0x0000FEEC
	strh r1, [r0, #6]
	ldr r1, =renderCoreGFXControlB
	mov r0, r4
	strh r2, [r1, #6]
	bl SailCharacterPortrait__Create
	ldrh r0, [r5, #0x24]
	cmp r0, #8
	bne _02172570
	mov r0, r4
	bl SailTrainingYesNoOption__Create
	str r0, [r5, #0x1c]
_02172570:
	mov r0, r4
	bl SailMessageCommon__SetupObject
	mov r0, r4
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Ends a training message and lets the text file go.
NONMATCH_FUNC void SailTrainingDialog__Destructor(Task *task)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();
    StageTask *work      = TaskGetWork(task, StageTask);
    SailMessage *message = GetStageTaskWorker(work, SailMessage);

    if (message->sequence != SAILTRAINING_MSG_CONTINUE && message->sequence != SAILTRAINING_MSG_CONTINUE2 && message->sequence != SAILTRAINING_MSG_YESNO)
    {
        if (message->sequence == SAILTRAINING_MSG_DONE || message->sequence == SAILTRAINING_MSG_AGAIN || message->sequence == SAILTRAINING_MSG_DONE_QUOTA)
            manager->flags &= ~SAILMANAGER_FLAG_1;

        manager->flags &= ~SAILMANAGER_FLAG_10;

        if ((message->flags & SAILMESSAGE_FLAG_AUTO_ADVANCE) != 0)
            manager->flags &= ~SAILMANAGER_FLAG_10000;
    }

    if (message->tutorialFile != NULL)
    {
        ObjDataRelease(GetObjectFileWork(SAILTRAINING_FILE_WORK));
        message->tutorialFile = NULL;
    }

    StageTask_Destructor(task);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	bl SailManager__GetWork
	mov r5, r0
	mov r0, r6
	bl GetTaskWork_
	ldr r4, [r0, #0x124]
	ldrh r0, [r4, #0x24]
	cmp r0, #1
	cmpne r0, #2
	cmpne r0, #9
	beq _02172604
	cmp r0, #7
	cmpne r0, #0xa
	cmpne r0, #6
	ldreq r0, [r5, #0x24]
	biceq r0, r0, #1
	streq r0, [r5, #0x24]
	ldr r0, [r5, #0x24]
	bic r0, r0, #0x10
	str r0, [r5, #0x24]
	ldrh r0, [r4, #0x26]
	tst r0, #0x200
	ldrne r0, [r5, #0x24]
	bicne r0, r0, #0x10000
	strne r0, [r5, #0x24]
_02172604:
	ldr r0, [r4, #0x30]
	cmp r0, #0
	beq _02172624
	mov r0, #0x50
	bl GetObjectFileWork
	bl ObjDataRelease
	mov r0, #0
	str r0, [r4, #0x30]
_02172624:
	mov r0, r6
	bl StageTask_Destructor
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// The "continue?" under a lesson.
NONMATCH_FUNC StageTask *SailTrainingContinueOption__Create(u32 option)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(SAILMESSAGE_PRIORITY_CONTINUE, SAILMESSAGE_TASK_GROUP);
    SetTaskDestructorEvent(work->taskRef, SailTrainingDialog__Destructor);

    SailMessage *message = StageTask__AllocateWorker(work, sizeof(SailMessage));
    message->owner       = work;

    message->sequence = SAILTRAINING_MSG_CONTINUE;
    if (option >= 1)
        message->sequence = SAILTRAINING_MSG_CONTINUE2;
    message->choiceMax = 0;

    FontWindowAnimator__Release(&manager->fontWindow3);
    FontAnimator__Release(&manager->fontAnimator2);
    FontWindowMWControl__Release(&manager->fontWindowMW);

    message->fontWindow = &manager->fontWindow;
    message->window     = &manager->fontWindow3;
    message->animator   = &manager->fontAnimator2;
    message->cursor     = &manager->fontWindowMW;

    message->tutorialFile = SailMessageCommon__LoadTutorialText(GetObjectFileWork(SAILTRAINING_FILE_WORK), SAILMESSAGE_FILE_TUTORIAL);
    SailMessageCommon__Init(work, message->tutorialFile, 8, 0xC, 0x10, 4, 8, 0xD, 0x10, 4, 0x70, 0x10);
    SailTrainingContinueOption__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x20
	mov r7, r0
	bl SailManager__GetWork
	mov r6, r0
	mov r0, #6
	mov r1, #2
	bl CreateStageTaskEx_
	mov r4, r0
	ldr r0, [r4, #0x120]
	ldr r1, =SailTrainingDialog__Destructor
	bl SetTaskDestructorEvent
	mov r0, r4
	mov r1, #0x34
	bl StageTask__AllocateWorker
	mov r5, r0
	str r4, [r5, #0x18]
	mov r0, #1
	strh r0, [r5, #0x24]
	cmp r7, #1
	movhs r0, #2
	strhsh r0, [r5, #0x24]
	mov r1, #0
	add r0, r6, #0x300
	strh r1, [r5, #0x2c]
	bl FontWindowAnimator__Release
	add r0, r6, #0x364
	bl FontAnimator__Release
	add r0, r6, #0x28
	add r0, r0, #0x400
	bl FontWindowMWControl__Release
	add r0, r6, #0xc4
	str r0, [r5]
	add r0, r6, #0x300
	str r0, [r5, #4]
	add r0, r6, #0x364
	str r0, [r5, #0xc]
	add r0, r6, #0x28
	add r0, r0, #0x400
	str r0, [r5, #0x14]
	mov r0, #0x50
	bl GetObjectFileWork
	mov r1, #0x24
	bl SailMessageCommon__LoadTutorialText
	str r0, [r5, #0x30]
	mov r3, #0x10
	str r3, [sp]
	mov r1, #4
	str r1, [sp, #4]
	mov r2, #8
	str r2, [sp, #8]
	mov r0, #0xd
	str r0, [sp, #0xc]
	str r3, [sp, #0x10]
	str r1, [sp, #0x14]
	mov r0, #0x70
	str r0, [sp, #0x18]
	str r3, [sp, #0x1c]
	ldr r1, [r5, #0x30]
	mov r0, r4
	mov r3, #0xc
	bl SailMessageCommon__Init
	mov r0, r4
	bl SailTrainingContinueOption__SetupObject
	mov r0, r4
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// The captain's words at the end of a lesson: the training's last, or praise picked at random.
NONMATCH_FUNC StageTask *SailTrainingFinishedDialog__Create(BOOL allClear)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(SAILMESSAGE_PRIORITY, SAILMESSAGE_TASK_GROUP);
    SetTaskInFunc(work, SailMessageCommon__WatchChild);

    SailMessage *message = StageTask__AllocateWorker(work, sizeof(SailMessage));
    message->owner       = work;

    manager->flags |= SAILMANAGER_FLAG_10 | SAILMANAGER_FLAG_10000;

    if (allClear)
    {
        message->sequence = SAILTRAINING_MSG_DONE;
        if (manager->missionQuota != 0)
            message->sequence = SAILTRAINING_MSG_DONE_QUOTA;
        manager->flags |= SAILMANAGER_FLAG_1;
    }
    else
    {
        message->sequence = SAILTRAINING_MSG_PRAISE;
        message->sequence += ObjDispRandRepeat(SAILTRAINING_PRAISE_COUNT);
        if (message->sequence > SAILTRAINING_MSG_PRAISE_LAST)
            message->sequence = SAILTRAINING_MSG_PRAISE;
    }

    message->flags |= SAILMESSAGE_FLAG_AUTO_ADVANCE;
    SetTaskDestructorEvent(work->taskRef, SailTrainingDialog__Destructor);
    FontWindowAnimator__Release(&manager->fontWindow1);
    FontAnimator__Release(&manager->fontAnimator1);

    message->fontWindow = &manager->fontWindow;
    message->window     = &manager->fontWindow1;
    message->animator   = &manager->fontAnimator1;
    message->cursor     = NULL;

    message->tutorialFile = SailMessageCommon__LoadTutorialText(GetObjectFileWork(SAILTRAINING_FILE_WORK), SAILMESSAGE_FILE_TUTORIAL);
    SailMessageCommon__Init(work, message->tutorialFile, 0, 0, 0x20, 8, 8, 1, 0x20, 8, 0, 0);
    renderCoreGFXControlA.bgPosition[1].y = 0;
    SailCharacterPortrait__Create(work);
    SailMessageCommon__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x20
	mov r7, r0
	bl SailManager__GetWork
	mov r6, r0
	mov r0, #0x69
	mov r1, #2
	bl CreateStageTaskEx_
	ldr r2, =SailMessageCommon__WatchChild
	mov r4, r0
	mov r1, #0x34
	str r2, [r4, #0xf8]
	bl StageTask__AllocateWorker
	mov r5, r0
	str r4, [r5, #0x18]
	ldr r0, [r6, #0x24]
	cmp r7, #0
	orr r0, r0, #0x10
	orr r0, r0, #0x10000
	str r0, [r6, #0x24]
	beq _021727BC
	mov r0, #7
	strh r0, [r5, #0x24]
	ldr r0, [r6, #0x18]
	cmp r0, #0
	movne r0, #6
	strneh r0, [r5, #0x24]
	ldr r0, [r6, #0x24]
	orr r0, r0, #1
	str r0, [r6, #0x24]
	b _02172804
_021727BC:
	mov r0, #3
	ldr r3, =_obj_disp_rand
	strh r0, [r5, #0x24]
	ldr ip, [r3]
	ldr r1, =0x00196225
	ldr r2, =0x3C6EF35F
	mla r1, ip, r1, r2
	str r1, [r3]
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	ldrh r2, [r5, #0x24]
	and r1, r1, #3
	add r1, r2, r1
	strh r1, [r5, #0x24]
	ldrh r1, [r5, #0x24]
	cmp r1, #5
	strhih r0, [r5, #0x24]
_02172804:
	ldrh r0, [r5, #0x26]
	ldr r1, =SailTrainingDialog__Destructor
	orr r0, r0, #0x200
	strh r0, [r5, #0x26]
	ldr r0, [r4, #0x120]
	bl SetTaskDestructorEvent
	add r0, r6, #0x174
	bl FontWindowAnimator__Release
	add r0, r6, #0x23c
	bl FontAnimator__Release
	add r0, r6, #0xc4
	str r0, [r5]
	add r0, r6, #0x174
	str r0, [r5, #4]
	add r0, r6, #0x23c
	str r0, [r5, #0xc]
	mov r0, #0
	str r0, [r5, #0x14]
	mov r0, #0x50
	bl GetObjectFileWork
	mov r1, #0x24
	bl SailMessageCommon__LoadTutorialText
	str r0, [r5, #0x30]
	mov r2, #0x20
	str r2, [sp]
	mov r1, #8
	str r1, [sp, #4]
	str r1, [sp, #8]
	mov r0, #1
	str r0, [sp, #0xc]
	str r2, [sp, #0x10]
	str r1, [sp, #0x14]
	mov r2, #0
	str r2, [sp, #0x18]
	str r2, [sp, #0x1c]
	ldr r1, [r5, #0x30]
	mov r0, r4
	mov r3, r2
	bl SailMessageCommon__Init
	mov r2, #0
	ldr r1, =renderCoreGFXControlA
	mov r0, r4
	strh r2, [r1, #6]
	bl SailCharacterPortrait__Create
	mov r0, r4
	bl SailMessageCommon__SetupObject
	mov r0, r4
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Yes or no, under the training's question.
NONMATCH_FUNC StageTask *SailTrainingYesNoOption__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(SAILMESSAGE_PRIORITY_OPTION, SAILMESSAGE_TASK_GROUP);
    SetTaskDestructorEvent(work->taskRef, SailTrainingDialog__Destructor);

    SailMessage *message = StageTask__AllocateWorker(work, sizeof(SailMessage));
    message->owner       = work;
    StageTask__SetParent(work, parent, STAGE_TASK_FLAG_NONE);

    message->sequence  = SAILTRAINING_MSG_YESNO;
    message->choiceMax = 1;

    FontWindowAnimator__Release(&manager->fontWindow3);
    FontAnimator__Release(&manager->fontAnimator2);
    FontWindowMWControl__Release(&manager->fontWindowMW);

    message->fontWindow = &manager->fontWindow;
    message->window     = &manager->fontWindow3;
    message->animator   = &manager->fontAnimator2;
    message->cursor     = &manager->fontWindowMW;

    message->tutorialFile = SailMessageCommon__LoadTutorialText(GetObjectFileWork(SAILTRAINING_FILE_WORK), SAILMESSAGE_FILE_TUTORIAL);
    SailMessageCommon__Init(work, message->tutorialFile, 8, 0xC, 0x10, 6, 8, 0xD, 0x10, 6, 0x70, 0x10);
    SailMessageCommon__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #0x20
	mov r4, r0
	bl SailManager__GetWork
	mov r6, r0
	mov r0, #5
	mov r1, #2
	bl CreateStageTaskEx_
	mov r5, r0
	ldr r0, [r5, #0x120]
	ldr r1, =SailTrainingDialog__Destructor
	bl SetTaskDestructorEvent
	mov r0, r5
	mov r1, #0x34
	bl StageTask__AllocateWorker
	mov r1, r4
	mov r4, r0
	str r5, [r4, #0x18]
	mov r0, r5
	mov r2, #0
	bl StageTask__SetParent
	mov r0, #9
	strh r0, [r4, #0x24]
	mov r0, #1
	strh r0, [r4, #0x2c]
	add r0, r6, #0x300
	bl FontWindowAnimator__Release
	add r0, r6, #0x364
	bl FontAnimator__Release
	add r0, r6, #0x28
	add r0, r0, #0x400
	bl FontWindowMWControl__Release
	add r0, r6, #0xc4
	str r0, [r4]
	add r0, r6, #0x300
	str r0, [r4, #4]
	add r0, r6, #0x364
	str r0, [r4, #0xc]
	add r0, r6, #0x28
	add r0, r0, #0x400
	str r0, [r4, #0x14]
	mov r0, #0x50
	bl GetObjectFileWork
	mov r1, #0x24
	bl SailMessageCommon__LoadTutorialText
	str r0, [r4, #0x30]
	mov r3, #0x10
	str r3, [sp]
	mov r1, #6
	str r1, [sp, #4]
	mov r2, #8
	str r2, [sp, #8]
	mov r0, #0xd
	str r0, [sp, #0xc]
	str r3, [sp, #0x10]
	str r1, [sp, #0x14]
	mov r0, #0x70
	str r0, [sp, #0x18]
	str r3, [sp, #0x1c]
	ldr r1, [r4, #0x30]
	mov r0, r5
	mov r3, #0xc
	bl SailMessageCommon__Init
	mov r0, r5
	bl SailMessageCommon__SetupObject
	mov r0, r5
	add sp, sp, #0x20
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// The option that was chosen.
NONMATCH_FUNC s16 SailMessageCommon__GetSelection(StageTask *work)
{
#ifdef NON_MATCHING
    return GetStageTaskWorker(work, SailMessage)->selection;
#else
    // clang-format off
	ldr r0, [r0, #0x124]
	ldrsh r0, [r0, #0x2a]
	bx lr
// clang-format on
#endif
}

// Starts a message: options wait for their question to be read, the rest open their window.
NONMATCH_FUNC void SailMessageCommon__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work, SailMessage);
    SailManager__GetWork();

    message->flags |= SAILMESSAGE_FLAG_SET_UP;
    FontAnimator__SetCallback(message->animator, SailMessageCommon__FontCallback, message);

    if (work->parentObj != NULL)
    {
        SetTaskState(work, SailMessageCommon__State_WaitForParent);
    }
    else
    {
        if (message->window != NULL)
            FontWindowAnimator__SetWindowClosed(message->window);
        if (message->window2 != NULL)
            FontWindowAnimator__SetWindowClosed(message->window2);
        SetTaskState(work, SailMessageCommon__State_OpenWindow);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldrh r0, [r4, #0x26]
	ldr r1, =SailMessageCommon__FontCallback
	mov r2, r4
	orr r0, r0, #0x10
	strh r0, [r4, #0x26]
	ldr r0, [r4, #0xc]
	bl FontAnimator__SetCallback
	ldr r0, [r5, #0x11c]
	cmp r0, #0
	ldrne r0, =SailMessageCommon__State_WaitForParent
	strne r0, [r5, #0xf4]
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _02172A50
	bl FontWindowAnimator__SetWindowClosed
_02172A50:
	ldr r0, [r4, #8]
	cmp r0, #0
	beq _02172A60
	bl FontWindowAnimator__SetWindowClosed
_02172A60:
	ldr r0, =SailMessageCommon__State_OpenWindow
	str r0, [r5, #0xf4]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Waits until the question above has shown its last page.
NONMATCH_FUNC void SailMessageCommon__State_WaitForParent(StageTask *work)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work, SailMessage);
    SailManager__GetWork();

    if (FontAnimator__IsLastDialog(GetStageTaskWorker(work->parentObj, SailMessage)->animator))
    {
        SetTaskState(work, SailMessageCommon__State_OpenWindow);
        if (message->window != NULL)
            FontWindowAnimator__SetWindowClosed(message->window);
        if (message->window2 != NULL)
            FontWindowAnimator__SetWindowClosed(message->window2);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldr r0, [r5, #0x11c]
	ldr r0, [r0, #0x124]
	ldr r0, [r0, #0xc]
	bl FontAnimator__IsLastDialog
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, =SailMessageCommon__State_OpenWindow
	str r0, [r5, #0xf4]
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _02172AB8
	bl FontWindowAnimator__SetWindowClosed
_02172AB8:
	ldr r0, [r4, #8]
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	bl FontWindowAnimator__SetWindowClosed
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Opens the window.
NONMATCH_FUNC void SailMessageCommon__State_OpenWindow(StageTask *work)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work, SailMessage);
    SailManager *manager = SailManager__GetWork();

    if ((manager->flags & SAILMANAGER_FLAG_800) != 0)
        return;

    if ((message->flags & SAILMESSAGE_FLAG_ANIM_STARTED) == 0)
    {
        FontWindowAnimator__InitAnimation(message->window, FONTWINDOWANIMATOR_ANIM_OPEN_CENTER, SAILMESSAGE_CLOSE_FRAMES, 0, 0);
        FontWindowAnimator__StartAnimating(message->window);
        FontWindowAnimator__ProcessWindowAnim(message->window);
        if (message->cursor != NULL)
            SailAudio__PlaySpatialSequence(NULL, 0x65, NULL);
        message->flags |= SAILMESSAGE_FLAG_ANIM_STARTED;
        manager->flags |= SAILMANAGER_FLAG_10000;
        work->userTimer = 0;
        return;
    }

    if (work->userTimer == 0)
    {
        FontWindowAnimator__ProcessWindowAnim(message->window);
        if (FontWindowAnimator__IsFinishedAnimating(message->window))
        {
            work->userTimer++;
            FontWindowAnimator__SetWindowOpen(message->window);
        }
    }
    else
    {
        if (++work->userTimer > 2)
        {
            if ((message->flags & SAILMESSAGE_FLAG_AUTO_ADVANCE) == 0)
                manager->flags &= ~SAILMANAGER_FLAG_10000;
            SailMessageCommon__StartTalking(work);
        }
    }

    SailMessageCommon__Draw(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #4
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	mov r5, r0
	ldr r0, [r5, #0x24]
	tst r0, #0x800
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, r5, r6, pc}
	ldrh r0, [r4, #0x26]
	tst r0, #0x4000
	bne _02172B70
	mov r3, #0
	str r3, [sp]
	ldr r0, [r4, #4]
	mov r1, #1
	mov r2, #4
	bl FontWindowAnimator__InitAnimation
	ldr r0, [r4, #4]
	bl FontWindowAnimator__StartAnimating
	ldr r0, [r4, #4]
	bl FontWindowAnimator__ProcessWindowAnim
	ldr r0, [r4, #0x14]
	cmp r0, #0
	beq _02172B48
	mov r0, #0
	mov r2, r0
	mov r1, #0x65
	bl SailAudio__PlaySpatialSequence
_02172B48:
	ldrh r1, [r4, #0x26]
	mov r0, #0
	add sp, sp, #4
	orr r1, r1, #0x4000
	strh r1, [r4, #0x26]
	ldr r1, [r5, #0x24]
	orr r1, r1, #0x10000
	str r1, [r5, #0x24]
	str r0, [r6, #0x2c]
	ldmia sp!, {r3, r4, r5, r6, pc}
_02172B70:
	ldr r0, [r6, #0x2c]
	cmp r0, #0
	bne _02172BAC
	ldr r0, [r4, #4]
	bl FontWindowAnimator__ProcessWindowAnim
	ldr r0, [r4, #4]
	bl FontWindowAnimator__IsFinishedAnimating
	cmp r0, #0
	beq _02172BD8
	ldr r0, [r6, #0x2c]
	add r0, r0, #1
	str r0, [r6, #0x2c]
	ldr r0, [r4, #4]
	bl FontWindowAnimator__SetWindowOpen
	b _02172BD8
_02172BAC:
	add r0, r0, #1
	str r0, [r6, #0x2c]
	cmp r0, #2
	ble _02172BD8
	ldrh r0, [r4, #0x26]
	tst r0, #0x200
	ldreq r0, [r5, #0x24]
	biceq r0, r0, #0x10000
	streq r0, [r5, #0x24]
	mov r0, r6
	bl SailMessageCommon__StartTalking
_02172BD8:
	mov r0, r6
	bl SailMessageCommon__Draw
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// The message's ppIn: takes the answer of the options under it, or notes that they are gone.
NONMATCH_FUNC void SailMessageCommon__WatchChild(void)
{
#ifdef NON_MATCHING
    StageTask *work      = TaskGetWorkCurrent(StageTask);
    SailMessage *message = GetStageTaskWorker(work, SailMessage);
    StageTask *child     = message->child;

    if (child == NULL)
        return;

    u32 childFlags            = child->flag;
    SailMessage *childMessage = GetStageTaskWorker(child, SailMessage);
    if ((childFlags & STAGE_TASK_FLAG_IS_CHILD_OBJ) != 0)
    {
        message->flags |= SAILMESSAGE_FLAG_ADVANCE;
        message->child = NULL;
    }
    else if ((childFlags & STAGE_TASK_FLAG_DESTROYED) != 0)
    {
        if (childMessage->selection != 0)
            message->selection = childMessage->selection;
        message->flags |= SAILMESSAGE_FLAG_ADVANCE | SAILMESSAGE_FLAG_CHILD_CHOSE;
        message->child = NULL;
    }
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl GetCurrentTaskWork_
	ldr r2, [r0, #0x124]
	ldr r1, [r2, #0x1c]
	cmp r1, #0
	ldmeqia sp!, {r3, pc}
	ldr r0, [r1, #0x18]
	ldr r1, [r1, #0x124]
	tst r0, #0x400
	beq _02172C28
	ldrh r1, [r2, #0x26]
	mov r0, #0
	orr r1, r1, #8
	strh r1, [r2, #0x26]
	str r0, [r2, #0x1c]
	ldmia sp!, {r3, pc}
_02172C28:
	tst r0, #4
	ldmeqia sp!, {r3, pc}
	ldrsh r0, [r1, #0x2a]
	cmp r0, #0
	strneh r0, [r2, #0x2a]
	ldrh r1, [r2, #0x26]
	mov r0, #0
	orr r1, r1, #0xc
	strh r1, [r2, #0x26]
	str r0, [r2, #0x1c]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Starts the pause message, whose window doesn't animate.
NONMATCH_FUNC void SailPauseMessage__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work, SailMessage);

    FontAnimator__SetCallback(message->animator, SailMessageCommon__FontCallback, message);
    SetTaskState(work, SailPauseMessage__State_WaitForParent);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r2, [r4, #0x124]
	ldr r1, =SailMessageCommon__FontCallback
	ldr r0, [r2, #0xc]
	bl FontAnimator__SetCallback
	ldr r0, =SailPauseMessage__State_WaitForParent
	str r0, [r4, #0xf4]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Waits for the question above, if there is one.
NONMATCH_FUNC void SailPauseMessage__State_WaitForParent(StageTask *work)
{
#ifdef NON_MATCHING
    if (work->parentObj != NULL && !FontAnimator__IsLastDialog(GetStageTaskWorker(work->parentObj, SailMessage)->animator))
        return;

    SailMessageCommon__StartTalking(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x11c]
	cmp r0, #0
	beq _02172CA8
	ldr r0, [r0, #0x124]
	ldr r0, [r0, #0xc]
	bl FontAnimator__IsLastDialog
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
_02172CA8:
	mov r0, r4
	bl SailMessageCommon__StartTalking
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// The window is open: the text starts and the portrait with it.
NONMATCH_FUNC void SailMessageCommon__StartTalking(StageTask *work)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work, SailMessage);

    message->flags |= SAILMESSAGE_FLAG_TALKING;
    message->portraitAnim = 1;
    work->userTimer       = 0;
    work->userWork        = 0;
    SetTaskState(work, SailMessageCommon__State_SelectOption);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr lr, [r0, #0x124]
	mov r3, #1
	ldrh ip, [lr, #0x26]
	mov r2, #0
	ldr r1, =SailMessageCommon__State_SelectOption
	orr ip, ip, #1
	strh ip, [lr, #0x26]
	strh r3, [lr, #0x28]
	str r2, [r0, #0x2c]
	str r2, [r0, #0x28]
	str r1, [r0, #0xf4]
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// The message's main part: writes the text, moves the cursor between the options, turns the pages.
NONMATCH_FUNC void SailMessageCommon__State_SelectOption(StageTask *work)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work, SailMessage);

    message->flags &= ~SAILMESSAGE_FLAG_TOUCHING;

    if ((message->flags & SAILMESSAGE_FLAG_AUTO_ADVANCE) == 0)
    {
        if (message->cursor != NULL)
        {
            if (message->selectDelay == 0)
            {
                if ((message->flags & SAILMESSAGE_FLAG_START_CLOSES) != 0 && (padInput.btnPress & (PAD_BUTTON_B | PAD_BUTTON_START)) != 0)
                {
                    FontWindowMWControl__SetPaletteAnim(message->cursor, FONTWINDOWMW_PALETTEANIM_1);
                    FontWindowMWControl__Draw(message->cursor);
                    message->selectDelay = SAILMESSAGE_SELECT_DELAY;
                    message->selection   = 0;
                }

                if (message->selectDelay == 0)
                {
                    if ((padInput.btnPress & PAD_BUTTON_A) != 0)
                    {
                        FontWindowMWControl__SetPaletteAnim(message->cursor, FONTWINDOWMW_PALETTEANIM_1);
                        FontWindowMWControl__Draw(message->cursor);
                        message->selectDelay = SAILMESSAGE_SELECT_DELAY;
                    }
                    else
                    {
                        if ((padInput.btnPressRepeat & PAD_KEY_UP) != 0)
                        {
                            FontWindowMWControl__ValidatePaletteAnim(message->cursor);
                            message->selection--;
                            SailAudio__PlaySpatialSequence(NULL, 0x63, NULL);
                        }
                        if ((padInput.btnPressRepeat & PAD_KEY_DOWN) != 0)
                        {
                            FontWindowMWControl__ValidatePaletteAnim(message->cursor);
                            message->selection++;
                            SailAudio__PlaySpatialSequence(NULL, 0x63, NULL);
                        }
                    }
                }
            }

            if (message->selectDelay == 0 && (touchInput.flags & ((1 << TOUCH_STATE_HAS_ON) | (1 << TOUCH_STATE_HAS_PUSH) | (1 << TOUCH_STATE_HAS_PULL))) != 0)
            {
                OBS_RECT_WORK rect;

                s16 left  = message->window->frame.startX * 8 + SAILMESSAGE_TEXT_INSET;
                s16 top   = message->window->frame.startY * 8 + SAILMESSAGE_TEXT_INSET;
                s16 width = message->window->frame.sizeX * 8 - 2 * SAILMESSAGE_TEXT_INSET;
                s16 right = left + width;

                for (s16 i = 0; message->choiceMax + 1 > i; i++)
                {
                    ObjRect__SetBox2D(&rect.rect, left, top, right, top + SAILMESSAGE_LINE_HEIGHT);
                    if (ObjRect__RectPointCheck(&rect, touchInput.on.x, touchInput.on.y, 0))
                    {
                        if ((touchInput.flags & (1 << TOUCH_STATE_HAS_PULL)) != 0 && message->selection == i)
                        {
                            FontWindowMWControl__SetPaletteAnim(message->cursor, FONTWINDOWMW_PALETTEANIM_1);
                            FontWindowMWControl__Draw(message->cursor);
                            message->selectDelay = SAILMESSAGE_SELECT_DELAY;
                        }
                        if ((touchInput.flags & (1 << TOUCH_STATE_HAS_PUSH)) != 0)
                        {
                            if (message->selection != i)
                                SailAudio__PlaySpatialSequence(NULL, 0x63, NULL);
                            message->selection = i;
                        }
                        if ((touchInput.flags & (1 << TOUCH_STATE_HAS_ON)) != 0 && message->selection == i)
                            message->flags |= SAILMESSAGE_FLAG_TOUCHING;
                        break;
                    }
                    top += SAILMESSAGE_LINE_HEIGHT;
                }
            }

            if (message->selection < 0)
                message->selection = message->choiceMax;
            if (message->selection > message->choiceMax)
                message->selection = 0;
        }
        else
        {
            u16 flags = message->flags;
            if ((flags & SAILMESSAGE_FLAG_ASK_CONTINUE) == 0 && (padInput.btnPress & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y)) != 0)
                message->flags = flags | SAILMESSAGE_FLAG_ADVANCE;
            if ((message->flags & SAILMESSAGE_FLAG_START_CLOSES) != 0 && (padInput.btnPress & PAD_BUTTON_START) != 0)
                message->flags |= SAILMESSAGE_FLAG_ADVANCE;
            if ((touchInput.flags & (1 << TOUCH_STATE_HAS_PUSH)) != 0)
                message->flags |= SAILMESSAGE_FLAG_ADVANCE;
        }

        if (message->selectDelay != 0)
        {
            if (--message->selectDelay == 0)
                message->flags |= SAILMESSAGE_FLAG_ADVANCE;
        }
    }
    else
    {
        u32 dialog = FontAnimator__GetDialogID(message->animator);
        u32 lines  = FontAnimator__GetDialogLineCount(message->animator, dialog);
        if (++work->userTimer > (s32)(lines * SAILMESSAGE_FRAMES_PER_LINE))
        {
            work->userTimer = 0;
            message->flags |= SAILMESSAGE_FLAG_ADVANCE;
        }
    }

    if (FontAnimator__IsEndOfLine(message->animator))
    {
        if ((message->flags & SAILMESSAGE_FLAG_ADVANCE) != 0
            && ((message->flags & SAILMESSAGE_FLAG_ASK_CONTINUE) == 0 || (message->flags & SAILMESSAGE_FLAG_CONTINUE_SHOWN) != 0))
        {
            message->flags &= ~SAILMESSAGE_FLAG_ADVANCE;
            message->flags &= ~SAILMESSAGE_FLAG_CONTINUE_SHOWN;
            message->selectDelay = 0;

            if (FontAnimator__IsLastDialog(message->animator))
            {
                if (message->child == NULL)
                {
                    if ((message->flags & SAILMESSAGE_FLAG_SCROLL_OUT) != 0)
                    {
                        SailAudio__PlaySpatialSequence(NULL, 0x62, NULL);
                        SailMessageCommon__StartHint(work);
                    }
                    else
                    {
                        if (message->cursor == NULL)
                            SailAudio__PlaySpatialSequence(NULL, 0x62, NULL);
                        else if (work->parentObj == NULL)
                            SailAudio__PlaySpatialSequence(NULL, 0x62, NULL);
                        SailMessageCommon__StartClose(work);
                    }
                    return;
                }
            }
            else
            {
                FontAnimator__AdvanceDialog(message->animator);
                if (message->cursor == NULL)
                    SailAudio__PlaySpatialSequence(NULL, 0x62, NULL);
            }
        }
    }
    else
    {
        if ((message->flags & SAILMESSAGE_FLAG_ADVANCE) != 0 || (message->flags & SAILMESSAGE_FLAG_INSTANT_TEXT) != 0)
        {
            message->flags &= ~SAILMESSAGE_FLAG_ADVANCE;
            FontAnimator__LoadCharacters(message->animator, 0);
        }
        else
        {
            FontAnimator__LoadCharacters(message->animator, 1);
        }
    }

    if ((message->flags & SAILMESSAGE_FLAG_ASK_CONTINUE) != 0 && (message->flags & SAILMESSAGE_FLAG_CONTINUE_SHOWN) == 0 && FontAnimator__IsEndOfLine(message->animator))
    {
        if (FontAnimator__IsLastDialog(message->animator))
            SailTrainingContinueOption__Create(2);
        else
            SailTrainingContinueOption__Create(0);
        message->flags |= SAILMESSAGE_FLAG_CONTINUE_SHOWN;
    }

    SailMessageCommon__Draw(work);

    if (message->cursor != NULL && FontAnimator__IsEndOfLine(message->animator))
    {
        s16 x = message->window->frame.startX * 8 + SAILMESSAGE_TEXT_INSET;
        s16 y = message->selection * SAILMESSAGE_LINE_HEIGHT + (s16)(message->window->frame.startY * 8 + SAILMESSAGE_TEXT_INSET);
        if ((message->flags & SAILMESSAGE_FLAG_TOUCHING) != 0)
            y++;
        FontWindowMWControl__SetPosition(message->cursor, x, y);

        u16 sizeX;
        u16 sizeY;
        FontWindowMWControl__GetSize(message->cursor, &sizeX, &sizeY);
        sizeY = SAILMESSAGE_LINE_HEIGHT;
        if ((message->flags & SAILMESSAGE_FLAG_TOUCHING) != 0)
            sizeY -= 2;
        FontWindowMWControl__SetSize(message->cursor, sizeX, sizeY);
        FontWindowMWControl__Draw(message->cursor);
        FontWindowMWControl__DrawSprites(message->cursor);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x20
	mov r10, r0
	ldr r6, [r10, #0x124]
	ldrh r0, [r6, #0x26]
	bic r0, r0, #0x2000
	strh r0, [r6, #0x26]
	ldrh r2, [r6, #0x26]
	tst r2, #0x200
	bne _02173028
	ldr r0, [r6, #0x14]
	cmp r0, #0
	beq _02172FA4
	ldr r1, [r6, #0x20]
	cmp r1, #0
	bne _02172E04
	tst r2, #0x40
	beq _02172D64
	ldr r1, =padInput
	ldrh r1, [r1, #4]
	tst r1, #0xa
	beq _02172D64
	mov r1, #1
	bl FontWindowMWControl__SetPaletteAnim
	ldr r0, [r6, #0x14]
	bl FontWindowMWControl__Draw
	mov r0, #4
	str r0, [r6, #0x20]
	mov r0, #0
	strh r0, [r6, #0x2a]
_02172D64:
	ldr r0, [r6, #0x20]
	cmp r0, #0
	bne _02172E04
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	tst r1, #1
	beq _02172DA0
	ldr r0, [r6, #0x14]
	mov r1, #1
	bl FontWindowMWControl__SetPaletteAnim
	ldr r0, [r6, #0x14]
	bl FontWindowMWControl__Draw
	mov r0, #4
	str r0, [r6, #0x20]
	b _02172E04
_02172DA0:
	ldrh r0, [r0, #8]
	tst r0, #0x40
	beq _02172DD0
	ldr r0, [r6, #0x14]
	bl FontWindowMWControl__ValidatePaletteAnim
	ldrsh r1, [r6, #0x2a]
	mov r0, #0
	mov r2, r0
	sub r3, r1, #1
	mov r1, #0x63
	strh r3, [r6, #0x2a]
	bl SailAudio__PlaySpatialSequence
_02172DD0:
	ldr r0, =padInput
	ldrh r0, [r0, #8]
	tst r0, #0x80
	beq _02172E04
	ldr r0, [r6, #0x14]
	bl FontWindowMWControl__ValidatePaletteAnim
	ldrsh r1, [r6, #0x2a]
	mov r0, #0
	mov r2, r0
	add r3, r1, #1
	mov r1, #0x63
	strh r3, [r6, #0x2a]
	bl SailAudio__PlaySpatialSequence
_02172E04:
	ldr r0, [r6, #0x20]
	cmp r0, #0
	bne _02172F7C
	ldr r11, =touchInput
	ldrh r0, [r11, #0x12]
	tst r0, #0xd
	beq _02172F7C
	ldr r0, [r6, #4]
	ldrsh r2, [r6, #0x2c]
	ldrsh r3, [r0, #0x10]
	ldrsh r1, [r0, #0x12]
	ldrh r0, [r0, #0x14]
	mov r3, r3, lsl #3
	mov r1, r1, lsl #3
	add r4, r3, #8
	add r1, r1, #8
	mov r3, r0, lsl #3
	mov r0, r4, lsl #0x10
	mov r1, r1, lsl #0x10
	sub r3, r3, #0x10
	add r2, r2, #1
	cmp r2, #0
	mov r8, r0, asr #0x10
	mov r9, r1, asr #0x10
	mov r0, r3, lsl #0x10
	mov r7, #0
	ble _02172F7C
	add r0, r8, r0, asr #16
	mov r0, r0, lsl #0x10
	mov r4, r0, asr #0x10
	add r5, sp, #8
_02172E80:
	add r0, r9, #0x10
	mov r0, r0, lsl #0x10
	mov ip, r0, asr #0x10
	mov r0, r5
	mov r1, r8
	mov r2, r9
	mov r3, r4
	str ip, [sp]
	bl ObjRect__SetBox2D
	ldrh r1, [r11, #0x14]
	ldrh r2, [r11, #0x16]
	mov r0, r5
	mov r3, #0
	bl ObjRect__RectPointCheck
	cmp r0, #0
	beq _02172F54
	ldr r0, =touchInput
	ldrh r0, [r0, #0x12]
	tst r0, #8
	beq _02172EF8
	ldrsh r0, [r6, #0x2a]
	cmp r0, r7
	bne _02172EF8
	ldr r0, [r6, #0x14]
	mov r1, #1
	bl FontWindowMWControl__SetPaletteAnim
	ldr r0, [r6, #0x14]
	bl FontWindowMWControl__Draw
	mov r0, #4
	str r0, [r6, #0x20]
_02172EF8:
	ldr r0, =touchInput
	ldrh r0, [r0, #0x12]
	tst r0, #4
	beq _02172F28
	ldrsh r0, [r6, #0x2a]
	cmp r0, r7
	beq _02172F24
	mov r0, #0
	mov r2, r0
	mov r1, #0x63
	bl SailAudio__PlaySpatialSequence
_02172F24:
	strh r7, [r6, #0x2a]
_02172F28:
	ldr r0, =touchInput
	ldrh r0, [r0, #0x12]
	tst r0, #1
	beq _02172F7C
	ldrsh r0, [r6, #0x2a]
	cmp r0, r7
	bne _02172F7C
	ldrh r0, [r6, #0x26]
	orr r0, r0, #0x2000
	strh r0, [r6, #0x26]
	b _02172F7C
_02172F54:
	ldrsh r2, [r6, #0x2c]
	add r0, r9, #0x10
	add r1, r7, #1
	mov r0, r0, lsl #0x10
	mov r1, r1, lsl #0x10
	add r2, r2, #1
	cmp r2, r1, asr #16
	mov r9, r0, asr #0x10
	mov r7, r1, asr #0x10
	bgt _02172E80
_02172F7C:
	ldrsh r0, [r6, #0x2a]
	cmp r0, #0
	ldrltsh r0, [r6, #0x2c]
	strlth r0, [r6, #0x2a]
	ldrsh r1, [r6, #0x2a]
	ldrsh r0, [r6, #0x2c]
	cmp r1, r0
	movgt r0, #0
	strgth r0, [r6, #0x2a]
	b _02173000
_02172FA4:
	tst r2, #0x100
	bne _02172FC8
	ldr r1, =padInput
	ldr r0, =0x00000C03
	ldrh r1, [r1, #4]
	tst r1, r0
	movne r0, r2
	orrne r0, r0, #8
	strneh r0, [r6, #0x26]
_02172FC8:
	ldrh r1, [r6, #0x26]
	tst r1, #0x40
	beq _02172FE8
	ldr r0, =padInput
	ldrh r0, [r0, #4]
	tst r0, #8
	orrne r0, r1, #8
	strneh r0, [r6, #0x26]
_02172FE8:
	ldr r0, =touchInput
	ldrh r0, [r0, #0x12]
	tst r0, #4
	ldrneh r0, [r6, #0x26]
	orrne r0, r0, #8
	strneh r0, [r6, #0x26]
_02173000:
	ldr r0, [r6, #0x20]
	cmp r0, #0
	beq _0217306C
	subs r0, r0, #1
	str r0, [r6, #0x20]
	bne _0217306C
	ldrh r0, [r6, #0x26]
	orr r0, r0, #8
	strh r0, [r6, #0x26]
	b _0217306C
_02173028:
	ldr r0, [r6, #0xc]
	bl FontAnimator__GetDialogID
	mov r1, r0
	ldr r0, [r6, #0xc]
	bl FontAnimator__GetDialogLineCount
	mov r1, #0x18
	mul r1, r0, r1
	ldr r2, [r10, #0x2c]
	add r0, r2, #1
	str r0, [r10, #0x2c]
	cmp r0, r1
	ble _0217306C
	mov r0, #0
	str r0, [r10, #0x2c]
	ldrh r0, [r6, #0x26]
	orr r0, r0, #8
	strh r0, [r6, #0x26]
_0217306C:
	ldr r0, [r6, #0xc]
	bl FontAnimator__IsEndOfLine
	cmp r0, #0
	ldrh r0, [r6, #0x26]
	beq _02173174
	tst r0, #8
	beq _021731AC
	tst r0, #0x100
	beq _02173098
	tst r0, #0x800
	beq _021731AC
_02173098:
	ldrh r1, [r6, #0x26]
	mov r0, #0
	bic r1, r1, #8
	strh r1, [r6, #0x26]
	ldrh r1, [r6, #0x26]
	bic r1, r1, #0x800
	strh r1, [r6, #0x26]
	str r0, [r6, #0x20]
	ldr r0, [r6, #0xc]
	bl FontAnimator__IsLastDialog
	cmp r0, #0
	beq _0217314C
	ldr r0, [r6, #0x1c]
	cmp r0, #0
	bne _021731AC
	ldrh r0, [r6, #0x26]
	tst r0, #0x80
	beq _02173100
	mov r0, #0
	mov r2, r0
	mov r1, #0x62
	bl SailAudio__PlaySpatialSequence
	mov r0, r10
	bl SailMessageCommon__StartHint
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_02173100:
	ldr r0, [r6, #0x14]
	cmp r0, #0
	bne _02173120
	mov r0, #0
	mov r2, r0
	mov r1, #0x62
	bl SailAudio__PlaySpatialSequence
	b _0217313C
_02173120:
	ldr r0, [r10, #0x11c]
	cmp r0, #0
	bne _0217313C
	mov r0, #0
	mov r2, r0
	mov r1, #0x62
	bl SailAudio__PlaySpatialSequence
_0217313C:
	mov r0, r10
	bl SailMessageCommon__StartClose
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_0217314C:
	ldr r0, [r6, #0xc]
	bl FontAnimator__AdvanceDialog
	ldr r0, [r6, #0x14]
	cmp r0, #0
	bne _021731AC
	mov r0, #0
	mov r2, r0
	mov r1, #0x62
	bl SailAudio__PlaySpatialSequence
	b _021731AC
_02173174:
	tst r0, #8
	bne _02173184
	tst r0, #0x20
	beq _021731A0
_02173184:
	ldrh r0, [r6, #0x26]
	mov r1, #0
	bic r0, r0, #8
	strh r0, [r6, #0x26]
	ldr r0, [r6, #0xc]
	bl FontAnimator__LoadCharacters
	b _021731AC
_021731A0:
	ldr r0, [r6, #0xc]
	mov r1, #1
	bl FontAnimator__LoadCharacters
_021731AC:
	ldrh r0, [r6, #0x26]
	tst r0, #0x100
	beq _02173200
	tst r0, #0x800
	bne _02173200
	ldr r0, [r6, #0xc]
	bl FontAnimator__IsEndOfLine
	cmp r0, #0
	beq _02173200
	ldr r0, [r6, #0xc]
	bl FontAnimator__IsLastDialog
	cmp r0, #0
	beq _021731EC
	mov r0, #2
	bl SailTrainingContinueOption__Create
	b _021731F4
_021731EC:
	mov r0, #0
	bl SailTrainingContinueOption__Create
_021731F4:
	ldrh r0, [r6, #0x26]
	orr r0, r0, #0x800
	strh r0, [r6, #0x26]
_02173200:
	mov r0, r10
	bl SailMessageCommon__Draw
	ldr r0, [r6, #0x14]
	cmp r0, #0
	addeq sp, sp, #0x20
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, [r6, #0xc]
	bl FontAnimator__IsEndOfLine
	cmp r0, #0
	addeq sp, sp, #0x20
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r1, [r6, #4]
	ldrsh r2, [r6, #0x2a]
	ldrsh r0, [r1, #0x12]
	ldrh r3, [r6, #0x26]
	ldrsh r4, [r1, #0x10]
	mov r0, r0, lsl #3
	add r1, r0, #8
	mov r1, r1, lsl #0x10
	mov r2, r2, lsl #4
	mov r0, r4, lsl #3
	add r1, r2, r1, asr #16
	add r0, r0, #8
	mov r2, r1, lsl #0x10
	mov r0, r0, lsl #0x10
	mov r2, r2, asr #0x10
	tst r3, #0x2000
	mov r1, r0, asr #0x10
	addne r0, r2, #1
	movne r0, r0, lsl #0x10
	movne r2, r0, asr #0x10
	ldr r0, [r6, #0x14]
	bl FontWindowMWControl__SetPosition
	ldr r0, [r6, #0x14]
	add r1, sp, #6
	add r2, sp, #4
	bl FontWindowMWControl__GetSize
	mov r0, #0x10
	strh r0, [sp, #4]
	ldrh r0, [r6, #0x26]
	ldrh r1, [sp, #6]
	tst r0, #0x2000
	ldrneh r0, [sp, #4]
	subne r0, r0, #2
	strneh r0, [sp, #4]
	ldrh r2, [sp, #4]
	ldr r0, [r6, #0x14]
	bl FontWindowMWControl__SetSize
	ldr r0, [r6, #0x14]
	bl FontWindowMWControl__Draw
	ldr r0, [r6, #0x14]
	bl FontWindowMWControl__DrawSprites
	add sp, sp, #0x20
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Starts the "continue?".
NONMATCH_FUNC void SailTrainingContinueOption__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work, SailMessage);

    FontAnimator__SetCallback(message->animator, SailMessageCommon__FontCallback, message);
    work->userTimer = 0;
    work->userWork  = 0;
    SetTaskState(work, SailTrainingContinueOption__State_Select);
    FontAnimator__LoadCharacters(message->animator, 0);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r1, =SailMessageCommon__FontCallback
	ldr r0, [r4, #0xc]
	mov r2, r4
	bl FontAnimator__SetCallback
	mov r1, #0
	str r1, [r5, #0x2c]
	ldr r0, =SailTrainingContinueOption__State_Select
	str r1, [r5, #0x28]
	str r0, [r5, #0xf4]
	ldr r0, [r4, #0xc]
	bl FontAnimator__LoadCharacters
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Waits for the stylus, the only way to answer "continue?".
NONMATCH_FUNC void SailTrainingContinueOption__State_Select(StageTask *work)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work, SailMessage);

    if (FontAnimator__IsEndOfLine(message->animator))
    {
        if ((touchInput.flags & (1 << TOUCH_STATE_HAS_PUSH)) != 0 && (message->selectDelay == 0 || message->selectDelay > 1))
            message->selectDelay = 1;
    }
    else
    {
        FontAnimator__LoadCharacters(message->animator, 0);
    }

    if (message->selectDelay != 0)
    {
        if (--message->selectDelay == 0)
        {
            message->flags |= SAILMESSAGE_FLAG_ADVANCE;
            if (message->sequence == SAILTRAINING_MSG_CONTINUE2)
                message->flags |= SAILMESSAGE_FLAG_CONTINUE_DONE;
        }
    }

    if ((message->flags & SAILMESSAGE_FLAG_ADVANCE) != 0)
    {
        SailMessageCommon__StartClose(work);
        return;
    }

    SailMessageCommon__Draw(work);

    if (message->cursor != NULL && FontAnimator__IsEndOfLine(message->animator))
    {
        s16 x = message->window->frame.startX * 8 + SAILMESSAGE_TEXT_INSET;
        s16 y = message->selection * SAILMESSAGE_LINE_HEIGHT + (s16)(message->window->frame.startY * 8 + SAILMESSAGE_TEXT_INSET);
        FontWindowMWControl__SetPosition(message->cursor, x, y);
        FontWindowMWControl__Draw(message->cursor);
        FontWindowMWControl__DrawSprites(message->cursor);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r0, [r4, #0xc]
	bl FontAnimator__IsEndOfLine
	cmp r0, #0
	beq _02173374
	ldr r0, =touchInput
	ldrh r0, [r0, #0x12]
	tst r0, #4
	beq _02173380
	ldr r0, [r4, #0x20]
	cmp r0, #0
	beq _02173368
	cmp r0, #1
	ble _02173380
_02173368:
	mov r0, #1
	str r0, [r4, #0x20]
	b _02173380
_02173374:
	ldr r0, [r4, #0xc]
	mov r1, #0
	bl FontAnimator__LoadCharacters
_02173380:
	ldr r0, [r4, #0x20]
	cmp r0, #0
	beq _021733B8
	subs r0, r0, #1
	str r0, [r4, #0x20]
	bne _021733B8
	ldrh r0, [r4, #0x26]
	orr r0, r0, #8
	strh r0, [r4, #0x26]
	ldrh r0, [r4, #0x24]
	cmp r0, #2
	ldreqh r0, [r4, #0x26]
	orreq r0, r0, #0x400
	streqh r0, [r4, #0x26]
_021733B8:
	ldrh r0, [r4, #0x26]
	tst r0, #8
	mov r0, r5
	beq _021733D0
	bl SailMessageCommon__StartClose
	ldmia sp!, {r3, r4, r5, pc}
_021733D0:
	bl SailMessageCommon__Draw
	ldr r0, [r4, #0x14]
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0xc]
	bl FontAnimator__IsEndOfLine
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r1, [r4, #4]
	ldrsh r0, [r4, #0x2a]
	ldrsh r3, [r1, #0x12]
	ldrsh r1, [r1, #0x10]
	mov r2, r0, lsl #4
	mov r0, r3, lsl #3
	add r0, r0, #8
	mov r0, r0, lsl #0x10
	mov r1, r1, lsl #3
	add r2, r2, r0, asr #16
	add r0, r1, #8
	mov r1, r2, lsl #0x10
	mov r3, r0, lsl #0x10
	ldr r0, [r4, #0x14]
	mov r2, r1, asr #0x10
	mov r1, r3, asr #0x10
	bl FontWindowMWControl__SetPosition
	ldr r0, [r4, #0x14]
	bl FontWindowMWControl__Draw
	ldr r0, [r4, #0x14]
	bl FontWindowMWControl__DrawSprites
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// A lesson that goes on over the play: its window will slide off the screen.
NONMATCH_FUNC void SailMessageCommon__StartHint(StageTask *work)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work, SailMessage);

    SetTaskState(work, SailMessageCommon__State_Hint);
    work->userTimer = 0;
    work->userWork  = 0;

    if ((message->flags & SAILMESSAGE_FLAG_SECOND_HINT) != 0)
    {
        message->sequence = SAILMESSAGE_HINT_SEQUENCE;
        work->userTimer   = SAILMESSAGE_HINT_TIMER_START;
        FontAnimator__SetMsgSequence(message->animator, message->sequence);
        FontAnimator__SetDialog(message->animator, 0);
        FontAnimator__ClearPixels(message->animator);
    }

    SailMessageCommon__Draw(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r1, =SailMessageCommon__State_Hint
	mov r0, #0
	str r1, [r5, #0xf4]
	str r0, [r5, #0x2c]
	str r0, [r5, #0x28]
	ldrh r0, [r4, #0x26]
	tst r0, #0x1000
	beq _021734A8
	mov r0, #0xb
	strh r0, [r4, #0x24]
	add r0, r0, #0x3dc
	str r0, [r5, #0x2c]
	ldrh r1, [r4, #0x24]
	ldr r0, [r4, #0xc]
	bl FontAnimator__SetMsgSequence
	ldr r0, [r4, #0xc]
	mov r1, #0
	bl FontAnimator__SetDialog
	ldr r0, [r4, #0xc]
	bl FontAnimator__ClearPixels
_021734A8:
	mov r0, r5
	bl SailMessageCommon__Draw
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Slides the window up to the second screen and keeps turning its pages there.
NONMATCH_FUNC void SailMessageCommon__State_Hint(StageTask *work)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work, SailMessage);
    SailManager *manager = SailManager__GetWork();

    u32 managerFlags = manager->flags;
    if ((managerFlags & SAILMANAGER_FLAG_2000) != 0)
    {
        SailMessageCommon__StartClose(work);
        return;
    }

    if (message->scrollY < -SAILMESSAGE_SECOND_SCREEN_Y)
    {
        if ((managerFlags & SAILMANAGER_FLAG_1) != 0)
        {
            message->scrollY = -SAILMESSAGE_SECOND_SCREEN_Y;
            if (message->window != NULL)
            {
                FontWindowAnimator__SetWindowClosed(message->window);
                renderCoreGFXControlA.bgPosition[1].y = -message->scrollY;
                FontWindowAnimator__Release(message->window);
                message->window = NULL;
            }
            else
            {
                manager->flags &= ~SAILMANAGER_FLAG_1;
            }
        }
    }
    else
    {
        FontAnimator__SetSpriteStartPos(message->animator, 0, message->scrollY);
        if (message->spriteCopy != NULL)
            FontSpriteCopy__SetPosition(message->spriteCopy, 0, message->scrollY + SAILMESSAGE_SECOND_SCREEN_Y);
        renderCoreGFXControlA.bgPosition[1].y = -message->scrollY;
        if (message->window2 != NULL)
            renderCoreGFXControlB.bgPosition[1].y = -(message->scrollY + SAILMESSAGE_SECOND_SCREEN_Y);
        work->position.y = FX32_FROM_WHOLE(message->scrollY);
        message->scrollY -= SAILMESSAGE_HINT_SCROLL_STEP;
    }

    if ((manager->flags & SAILMANAGER_FLAG_1) == 0)
    {
        u32 lines = FontAnimator__GetDialogLineCount(message->animator, FontAnimator__GetDialogID(message->animator));
        if (++work->userTimer > (s32)(lines * SAILMESSAGE_HINT_PER_LINE))
        {
            work->userTimer = 0;
            if (FontAnimator__IsEndOfLine(message->animator))
            {
                if (FontAnimator__IsLastDialog(message->animator))
                    FontAnimator__SetDialog(message->animator, 0);
                else
                    FontAnimator__AdvanceDialog(message->animator);
            }
        }
        FontAnimator__LoadCharacters(message->animator, 1);
    }

    SailMessageCommon__Draw(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	mov r5, r0
	ldr r1, [r5, #0x24]
	tst r1, #0x2000
	beq _021734E4
	mov r0, r6
	bl SailMessageCommon__StartClose
	ldmia sp!, {r4, r5, r6, pc}
_021734E4:
	ldrsh r2, [r4, #0x2e]
	mov r0, #0x114
	rsb r0, r0, #0
	cmp r2, r0
	bge _02173548
	tst r1, #1
	beq _021735C0
	strh r0, [r4, #0x2e]
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _02173538
	bl FontWindowAnimator__SetWindowClosed
	ldrsh r1, [r4, #0x2e]
	ldr r0, =renderCoreGFXControlA
	rsb r1, r1, #0
	strh r1, [r0, #6]
	ldr r0, [r4, #4]
	bl FontWindowAnimator__Release
	mov r0, #0
	str r0, [r4, #4]
	b _021735C0
_02173538:
	ldr r0, [r5, #0x24]
	bic r0, r0, #1
	str r0, [r5, #0x24]
	b _021735C0
_02173548:
	ldr r0, [r4, #0xc]
	mov r1, #0
	bl FontAnimator__SetSpriteStartPos
	ldr r0, [r4, #0x10]
	cmp r0, #0
	beq _02173578
	ldrsh r2, [r4, #0x2e]
	mov r1, #0
	add r2, r2, #0x114
	mov r2, r2, lsl #0x10
	mov r2, r2, asr #0x10
	bl FontSpriteCopy__SetPosition
_02173578:
	ldrsh r1, [r4, #0x2e]
	ldr r0, =renderCoreGFXControlA
	rsb r1, r1, #0
	strh r1, [r0, #6]
	ldr r0, [r4, #8]
	cmp r0, #0
	beq _021735A8
	ldrsh r1, [r4, #0x2e]
	ldr r0, =renderCoreGFXControlB
	add r1, r1, #0x114
	rsb r1, r1, #0
	strh r1, [r0, #6]
_021735A8:
	ldrsh r0, [r4, #0x2e]
	mov r0, r0, lsl #0xc
	str r0, [r6, #0x48]
	ldrsh r0, [r4, #0x2e]
	sub r0, r0, #0x30
	strh r0, [r4, #0x2e]
_021735C0:
	ldr r0, [r5, #0x24]
	tst r0, #1
	bne _02173644
	ldr r0, [r4, #0xc]
	bl FontAnimator__GetDialogID
	mov r1, r0
	ldr r0, [r4, #0xc]
	bl FontAnimator__GetDialogLineCount
	mov r1, #0x50
	mul r1, r0, r1
	ldr r2, [r6, #0x2c]
	add r0, r2, #1
	str r0, [r6, #0x2c]
	cmp r0, r1
	ble _02173638
	mov r0, #0
	str r0, [r6, #0x2c]
	ldr r0, [r4, #0xc]
	bl FontAnimator__IsEndOfLine
	cmp r0, #0
	beq _02173638
	ldr r0, [r4, #0xc]
	bl FontAnimator__IsLastDialog
	cmp r0, #0
	ldr r0, [r4, #0xc]
	beq _02173634
	mov r1, #0
	bl FontAnimator__SetDialog
	b _02173638
_02173634:
	bl FontAnimator__AdvanceDialog
_02173638:
	ldr r0, [r4, #0xc]
	mov r1, #1
	bl FontAnimator__LoadCharacters
_02173644:
	mov r0, r6
	bl SailMessageCommon__Draw
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// The message is done: closes its window, or ends at once if it has none.
NONMATCH_FUNC void SailMessageCommon__StartClose(StageTask *work)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work, SailMessage);
    SailManager *manager = SailManager__GetWork();

    if ((message->flags & SAILMESSAGE_FLAG_SET_UP) != 0 && message->window != NULL)
    {
        message->flags &= ~SAILMESSAGE_FLAG_TALKING;
        message->flags = (message->flags | SAILMESSAGE_FLAG_CLOSING) & ~SAILMESSAGE_FLAG_ANIM_STARTED;
        manager->flags |= SAILMANAGER_FLAG_10000;
        SetTaskState(work, SailMessageCommon__State_CloseWindow);
    }
    else
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        if (message->window != NULL)
            FontWindowAnimator__SetWindowClosed(message->window);
        if (message->window2 != NULL)
            FontWindowAnimator__SetWindowClosed(message->window2);
        if (message->spriteCopy != NULL)
            FontSpriteCopy__Release(message->spriteCopy, message->animator);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	bl SailManager__GetWork
	ldrh r2, [r4, #0x26]
	tst r2, #0x10
	ldrne r1, [r4, #4]
	cmpne r1, #0
	bne _021736C0
	ldr r0, [r5, #0x18]
	orr r0, r0, #4
	str r0, [r5, #0x18]
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _02173698
	bl FontWindowAnimator__SetWindowClosed
_02173698:
	ldr r0, [r4, #8]
	cmp r0, #0
	beq _021736A8
	bl FontWindowAnimator__SetWindowClosed
_021736A8:
	ldr r0, [r4, #0x10]
	cmp r0, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	ldr r1, [r4, #0xc]
	bl FontSpriteCopy__Release
	ldmia sp!, {r3, r4, r5, pc}
_021736C0:
	bic r1, r2, #1
	strh r1, [r4, #0x26]
	ldrh r2, [r4, #0x26]
	ldr r1, =SailMessageCommon__State_CloseWindow
	orr r2, r2, #2
	bic r2, r2, #0x4000
	strh r2, [r4, #0x26]
	ldr r2, [r0, #0x24]
	orr r2, r2, #0x10000
	str r2, [r0, #0x24]
	str r1, [r5, #0xf4]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Closes the window and ends the message.
NONMATCH_FUNC void SailMessageCommon__State_CloseWindow(StageTask *work)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work, SailMessage);
    SailManager *manager = SailManager__GetWork();

    if ((work->flag & STAGE_TASK_FLAG_DESTROYED) != 0)
        return;

    if ((message->flags & SAILMESSAGE_FLAG_ANIM_STARTED) == 0)
    {
        message->flags |= SAILMESSAGE_FLAG_ANIM_STARTED;
        FontWindowAnimator__InitAnimation(message->window, FONTWINDOWANIMATOR_ANIM_CLOSE_CENTER, SAILMESSAGE_CLOSE_FRAMES, 0, 0);
        FontWindowAnimator__StartAnimating(message->window);
        FontWindowAnimator__ProcessWindowAnim(message->window);
    }

    if ((message->flags & SAILMESSAGE_FLAG_CLOSED) == 0)
    {
        if (FontWindowAnimator__IsFinishedAnimating(message->window))
        {
            FontWindowAnimator__SetWindowClosed(message->window);
            if (message->window2 != NULL)
                FontWindowAnimator__SetWindowClosed(message->window2);
            message->flags |= SAILMESSAGE_FLAG_CLOSED;
            return;
        }

        FontWindowAnimator__ProcessWindowAnim(message->window);
    }
    else
    {
        if ((message->flags & SAILMESSAGE_FLAG_AUTO_ADVANCE) == 0)
            manager->flags &= ~SAILMANAGER_FLAG_10000;
        FontWindowAnimator__SetWindowOpen(message->window);
        if (message->spriteCopy != NULL)
            FontSpriteCopy__Release(message->spriteCopy, message->animator);
        work->flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
        return;
    }

    if (message->window != NULL)
        FontWindowAnimator__Draw(message->window);
    if (message->window2 != NULL)
        FontWindowAnimator__Draw(message->window2);
    if (work->parentObj == NULL)
        FontWindow__PrepareSwapBuffer(message->fontWindow);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #4
	mov r6, r0
	ldr r4, [r6, #0x124]
	bl SailManager__GetWork
	ldr r1, [r6, #0x18]
	mov r5, r0
	tst r1, #4
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, r5, r6, pc}
	ldrh r0, [r4, #0x26]
	tst r0, #0x4000
	bne _02173758
	orr r0, r0, #0x4000
	strh r0, [r4, #0x26]
	mov r3, #0
	str r3, [sp]
	mov r1, #4
	ldr r0, [r4, #4]
	mov r2, r1
	bl FontWindowAnimator__InitAnimation
	ldr r0, [r4, #4]
	bl FontWindowAnimator__StartAnimating
	ldr r0, [r4, #4]
	bl FontWindowAnimator__ProcessWindowAnim
_02173758:
	ldrh r0, [r4, #0x26]
	tst r0, #0x8000
	bne _021737A8
	ldr r0, [r4, #4]
	bl FontWindowAnimator__IsFinishedAnimating
	cmp r0, #0
	ldr r0, [r4, #4]
	beq _021737A0
	bl FontWindowAnimator__SetWindowClosed
	ldr r0, [r4, #8]
	cmp r0, #0
	beq _0217378C
	bl FontWindowAnimator__SetWindowClosed
_0217378C:
	ldrh r0, [r4, #0x26]
	add sp, sp, #4
	orr r0, r0, #0x8000
	strh r0, [r4, #0x26]
	ldmia sp!, {r3, r4, r5, r6, pc}
_021737A0:
	bl FontWindowAnimator__ProcessWindowAnim
	b _021737E8
_021737A8:
	tst r0, #0x200
	ldreq r0, [r5, #0x24]
	biceq r0, r0, #0x10000
	streq r0, [r5, #0x24]
	ldr r0, [r4, #4]
	bl FontWindowAnimator__SetWindowOpen
	ldr r0, [r4, #0x10]
	cmp r0, #0
	beq _021737D4
	ldr r1, [r4, #0xc]
	bl FontSpriteCopy__Release
_021737D4:
	ldr r0, [r6, #0x18]
	add sp, sp, #4
	orr r0, r0, #8
	str r0, [r6, #0x18]
	ldmia sp!, {r3, r4, r5, r6, pc}
_021737E8:
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _021737F8
	bl FontWindowAnimator__Draw
_021737F8:
	ldr r0, [r4, #8]
	cmp r0, #0
	beq _02173808
	bl FontWindowAnimator__Draw
_02173808:
	ldr r0, [r6, #0x11c]
	cmp r0, #0
	addne sp, sp, #4
	ldmneia sp!, {r3, r4, r5, r6, pc}
	ldr r0, [r4, #0]
	bl FontWindow__PrepareSwapBuffer
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Draws the window and the text, hiding the text and its layer when the window is off the screen.
NONMATCH_FUNC void SailMessageCommon__Draw(StageTask *work)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work, SailMessage);

    if (message->window != NULL)
    {
        s16 y = (s16)(message->window->frame.startY * 8) - (s16)renderCoreGFXControlA.bgPosition[1].y;
        if (y < HW_LCD_HEIGHT && y > -0x40)
        {
            FontAnimator__DisableFlags(message->animator, FONTANIMATOR_FLAG_DISABLE_DRAW);
            GX_SetVisiblePlane(GX_GetVisiblePlane() | GX_PLANEMASK_BG1);
        }
        else
        {
            FontAnimator__EnableFlags(message->animator, FONTANIMATOR_FLAG_DISABLE_DRAW);
            GX_SetVisiblePlane(GX_GetVisiblePlane() & ~GX_PLANEMASK_BG1);
        }
    }

    if (message->spriteCopy != NULL)
    {
        s16 y = (s16)(message->window2->frame.startY * 8) - (s16)renderCoreGFXControlB.bgPosition[1].y;
        if (y < HW_LCD_HEIGHT && y > -0x40)
        {
            FontSpriteCopy__DisableFlags(message->spriteCopy, FONTANIMATOR_FLAG_DISABLE_DRAW);
            GXS_SetVisiblePlane(GXS_GetVisiblePlane() | GX_PLANEMASK_BG1);
        }
        else
        {
            FontSpriteCopy__EnableFlags(message->spriteCopy, FONTANIMATOR_FLAG_DISABLE_DRAW);
            GXS_SetVisiblePlane(GXS_GetVisiblePlane() & ~GX_PLANEMASK_BG1);
        }
    }

    if (message->window != NULL)
        FontWindowAnimator__Draw(message->window);
    if (message->window2 != NULL)
        FontWindowAnimator__Draw(message->window2);

    if (work->state != SailMessageCommon__State_OpenWindow && work->state != SailMessageCommon__State_CloseWindow)
        FontAnimator__Draw(message->animator);

    if (work->parentObj == NULL)
        FontWindow__PrepareSwapBuffer(message->fontWindow);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r4, [r5, #0x124]
	ldr r1, [r4, #4]
	cmp r1, #0
	beq _021738D4
	ldr r0, =renderCoreGFXControlA
	ldrsh r2, [r1, #0x12]
	ldrsh r1, [r0, #6]
	mov r0, r2, lsl #0x13
	rsb r0, r1, r0, asr #16
	mov r0, r0, lsl #0x10
	mov r1, r0, asr #0x10
	cmp r1, #0xc0
	bge _021738A4
	mvn r0, #0x3f
	cmp r1, r0
	ble _021738A4
	ldr r0, [r4, #0xc]
	mov r1, #0x40
	bl FontAnimator__DisableFlags
	mov r2, #0x4000000
	ldr r1, [r2, #0]
	ldr r0, [r2, #0]
	and r1, r1, #0x1f00
	mov r3, r1, lsr #8
	bic r1, r0, #0x1f00
	orr r0, r3, #2
	orr r0, r1, r0, lsl #8
	str r0, [r2]
	b _021738D4
_021738A4:
	ldr r0, [r4, #0xc]
	mov r1, #0x40
	bl FontAnimator__EnableFlags
	mov r2, #0x4000000
	ldr r1, [r2, #0]
	ldr r0, [r2, #0]
	and r1, r1, #0x1f00
	mov r3, r1, lsr #8
	bic r1, r0, #0x1f00
	bic r0, r3, #2
	orr r0, r1, r0, lsl #8
	str r0, [r2]
_021738D4:
	ldr r0, [r4, #0x10]
	cmp r0, #0
	beq _02173970
	ldr r2, [r4, #8]
	ldr r1, =renderCoreGFXControlB
	ldrsh r3, [r2, #0x12]
	ldrsh r2, [r1, #6]
	mov r1, r3, lsl #0x13
	rsb r1, r2, r1, asr #16
	mov r1, r1, lsl #0x10
	mov r2, r1, asr #0x10
	cmp r2, #0xc0
	bge _02173944
	mvn r1, #0x3f
	cmp r2, r1
	ble _02173944
	mov r1, #0x40
	bl FontSpriteCopy__DisableFlags
	ldr r2, =0x04001000
	ldr r1, [r2, #0]
	ldr r0, [r2, #0]
	and r1, r1, #0x1f00
	mov r3, r1, lsr #8
	bic r1, r0, #0x1f00
	orr r0, r3, #2
	orr r0, r1, r0, lsl #8
	str r0, [r2]
	b _02173970
_02173944:
	mov r1, #0x40
	bl FontSpriteCopy__EnableFlags
	ldr r2, =0x04001000
	ldr r1, [r2, #0]
	ldr r0, [r2, #0]
	and r1, r1, #0x1f00
	mov r3, r1, lsr #8
	bic r1, r0, #0x1f00
	bic r0, r3, #2
	orr r0, r1, r0, lsl #8
	str r0, [r2]
_02173970:
	ldr r0, [r4, #4]
	cmp r0, #0
	beq _02173980
	bl FontWindowAnimator__Draw
_02173980:
	ldr r0, [r4, #8]
	cmp r0, #0
	beq _02173990
	bl FontWindowAnimator__Draw
_02173990:
	ldr r1, [r5, #0xf4]
	ldr r0, =SailMessageCommon__State_OpenWindow
	cmp r1, r0
	ldrne r0, =SailMessageCommon__State_CloseWindow
	cmpne r1, r0
	beq _021739B0
	ldr r0, [r4, #0xc]
	bl FontAnimator__Draw
_021739B0:
	ldr r0, [r5, #0x11c]
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, [r4, #0]
	bl FontWindow__PrepareSwapBuffer
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// The commands inside the text: the portrait's face, and the icons of the controls drawn among the letters.
NONMATCH_FUNC void SailMessageCommon__FontCallback(u32 type, FontAnimator *animator, void *context)
{
#ifdef NON_MATCHING
    SailMessage *message = (SailMessage *)context;

    switch (type)
    {
        case 0xB:
            message->portraitAnim = 1;
            break;

        case 0xC:
            message->portraitAnim = 2;
            break;

        case 0xD:
            message->portraitAnim = 3;
            break;

        case 0xE:
            message->portraitAnim = 4;
            break;

        case 0xF:
            message->flags |= SAILMESSAGE_FLAG_SECOND_HINT;
            break;

        case 0x10:
        case 0x11:
        case 0x12: {
            s16 x;
            s16 y;
            FontAnimator__GetMsgPosition(animator, &x, &y);
            x += 0x48;
            y += 0x10;
            if (message->owner != NULL)
                SailBoatWeaponIconHUD__Create(message->owner, type - 0x10, x, y);
            if (type == 0x10)
                FontAnimator__AdvanceXPos(animator, 8);
            else
                FontAnimator__AdvanceXPos(animator, 0xD);
        }
        break;

        case 0x13: {
            s16 x;
            s16 y;
            FontAnimator__GetMsgPosition(animator, &x, &y);
            x += 0x50;
            y += 0x10;
            if (message->owner != NULL)
                SailJetBoostHUD__Create(message->owner, 1, x, y);
            FontAnimator__AdvanceXPos(animator, 0x1D);
        }
        break;

        case 0x14: {
            s16 x;
            s16 y;
            FontAnimator__GetMsgPosition(animator, &x, &y);
            x += 0x50;
            y += 0x10;
            if (message->owner != NULL)
                SailJetBoostHUD__Create(message->owner, 0, x, y);
            FontAnimator__AdvanceXPos(animator, 0x1D);
        }
        break;

        case 0x15: {
            s16 x;
            s16 y;
            FontAnimator__GetMsgPosition(animator, &x, &y);
            x += 0x50;
            y += 0x10;
            if (message->owner != NULL)
                SailHoverChargeHUD__Create(message->owner, x, y);
            FontAnimator__AdvanceXPos(animator, 0x1E);
        }
        break;

        case 0x16:
        case 0x17: {
            s16 x;
            s16 y;
            FontAnimator__GetMsgPosition(animator, &x, &y);
            x += 0x48;
            y += 0x10;
            if (message->owner != NULL)
                SailSubReticleHUD__Create(message->owner, type - 0x16, x, y);
            FontAnimator__AdvanceXPos(animator, 0xF);
        }
        break;

        case 0x18: {
            s16 x;
            s16 y;
            FontAnimator__GetMsgPosition(animator, &x, &y);
            x += 0x4C;
            y += 0x10;
            if (message->owner != NULL)
                SailSubReticleHUD__Create(message->owner, type - 0x16, x, y);
            FontAnimator__AdvanceXPos(animator, 0xD);
        }
        break;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #4
	mov r6, r0
	sub r0, r6, #0xb
	mov r5, r1
	mov r4, r2
	cmp r0, #0xd
	addls pc, pc, r0, lsl #2
	b _02173CC0
_02173A00:
	b _02173A38
	b _02173A48
	b _02173A58
	b _02173A68
	b _02173A78
	b _02173A8C
	b _02173A8C
	b _02173A8C
	b _02173B04
	b _02173B5C
	b _02173BB4
	b _02173C08
	b _02173C08
	b _02173C68
_02173A38:
	mov r0, #1
	add sp, sp, #4
	strh r0, [r4, #0x28]
	ldmia sp!, {r3, r4, r5, r6, pc}
_02173A48:
	mov r0, #2
	add sp, sp, #4
	strh r0, [r4, #0x28]
	ldmia sp!, {r3, r4, r5, r6, pc}
_02173A58:
	mov r0, #3
	add sp, sp, #4
	strh r0, [r4, #0x28]
	ldmia sp!, {r3, r4, r5, r6, pc}
_02173A68:
	mov r0, #4
	add sp, sp, #4
	strh r0, [r4, #0x28]
	ldmia sp!, {r3, r4, r5, r6, pc}
_02173A78:
	ldrh r0, [r4, #0x26]
	add sp, sp, #4
	orr r0, r0, #0x1000
	strh r0, [r4, #0x26]
	ldmia sp!, {r3, r4, r5, r6, pc}
_02173A8C:
	add r1, sp, #2
	add r2, sp, #0
	mov r0, r5
	bl FontAnimator__GetMsgPosition
	ldrsh r1, [sp, #2]
	ldrsh r0, [sp]
	add r1, r1, #0x48
	add r0, r0, #0x10
	strh r1, [sp, #2]
	strh r0, [sp]
	ldr r0, [r4, #0x18]
	cmp r0, #0
	beq _02173AD8
	sub r1, r6, #0x10
	mov r1, r1, lsl #0x10
	ldrsh r2, [sp, #2]
	ldrsh r3, [sp]
	mov r1, r1, lsr #0x10
	bl SailBoatWeaponIconHUD__Create
_02173AD8:
	cmp r6, #0x10
	mov r0, r5
	bne _02173AF4
	mov r1, #8
	bl FontAnimator__AdvanceXPos
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_02173AF4:
	mov r1, #0xd
	bl FontAnimator__AdvanceXPos
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_02173B04:
	add r1, sp, #2
	add r2, sp, #0
	mov r0, r5
	bl FontAnimator__GetMsgPosition
	ldrsh r1, [sp, #2]
	ldrsh r0, [sp]
	add r1, r1, #0x50
	add r0, r0, #0x10
	strh r1, [sp, #2]
	strh r0, [sp]
	ldr r0, [r4, #0x18]
	cmp r0, #0
	beq _02173B48
	ldrsh r2, [sp, #2]
	ldrsh r3, [sp]
	mov r1, #1
	bl SailJetBoostHUD__Create
_02173B48:
	mov r0, r5
	mov r1, #0x1d
	bl FontAnimator__AdvanceXPos
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_02173B5C:
	add r1, sp, #2
	add r2, sp, #0
	mov r0, r5
	bl FontAnimator__GetMsgPosition
	ldrsh r1, [sp, #2]
	ldrsh r0, [sp]
	add r1, r1, #0x50
	add r0, r0, #0x10
	strh r1, [sp, #2]
	strh r0, [sp]
	ldr r0, [r4, #0x18]
	cmp r0, #0
	beq _02173BA0
	ldrsh r2, [sp, #2]
	ldrsh r3, [sp]
	mov r1, #0
	bl SailJetBoostHUD__Create
_02173BA0:
	mov r0, r5
	mov r1, #0x1d
	bl FontAnimator__AdvanceXPos
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_02173BB4:
	add r1, sp, #2
	add r2, sp, #0
	mov r0, r5
	bl FontAnimator__GetMsgPosition
	ldrsh r1, [sp, #2]
	ldrsh r0, [sp]
	add r1, r1, #0x50
	add r0, r0, #0x10
	strh r1, [sp, #2]
	strh r0, [sp]
	ldr r0, [r4, #0x18]
	cmp r0, #0
	beq _02173BF4
	ldrsh r1, [sp, #2]
	ldrsh r2, [sp]
	bl SailHoverChargeHUD__Create
_02173BF4:
	mov r0, r5
	mov r1, #0x1e
	bl FontAnimator__AdvanceXPos
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_02173C08:
	add r1, sp, #2
	add r2, sp, #0
	mov r0, r5
	bl FontAnimator__GetMsgPosition
	ldrsh r1, [sp, #2]
	ldrsh r0, [sp]
	add r1, r1, #0x48
	add r0, r0, #0x10
	strh r1, [sp, #2]
	strh r0, [sp]
	ldr r0, [r4, #0x18]
	cmp r0, #0
	beq _02173C54
	sub r1, r6, #0x16
	mov r1, r1, lsl #0x10
	ldrsh r2, [sp, #2]
	ldrsh r3, [sp]
	mov r1, r1, lsr #0x10
	bl SailSubReticleHUD__Create
_02173C54:
	mov r0, r5
	mov r1, #0xf
	bl FontAnimator__AdvanceXPos
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
_02173C68:
	add r1, sp, #2
	add r2, sp, #0
	mov r0, r5
	bl FontAnimator__GetMsgPosition
	ldrsh r1, [sp, #2]
	ldrsh r0, [sp]
	add r1, r1, #0x4c
	add r0, r0, #0x10
	strh r1, [sp, #2]
	strh r0, [sp]
	ldr r0, [r4, #0x18]
	cmp r0, #0
	beq _02173CB4
	sub r1, r6, #0x16
	mov r1, r1, lsl #0x10
	ldrsh r2, [sp, #2]
	ldrsh r3, [sp]
	mov r1, r1, lsr #0x10
	bl SailSubReticleHUD__Create
_02173CB4:
	mov r0, r5
	mov r1, #0xd
	bl FontAnimator__AdvanceXPos
_02173CC0:
	add sp, sp, #4
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// The captain's face beside a message.
NONMATCH_FUNC StageTask *SailCharacterPortrait__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(SAILPORTRAIT_PRIORITY, SAILMESSAGE_TASK_GROUP);
    StageTask__SetParent(work, parent, STAGE_TASK_FLAG_IS_CHILD_OBJ);
    if ((manager->flags & SAILPORTRAIT_SHIP_FLAG) != 0)
        work->flag &= ~STAGE_TASK_FLAG_NO_VRAM_B;

    ObjObjectAction2dBACLoad(work, NULL, "nl_tre.bac", GetObjectFileWork(SAILPORTRAIT_FILE_WORK), SailManager__GetArchive(), OBJ_DATA_GFX_AUTO);
    if ((manager->flags & SAILPORTRAIT_SHIP_FLAG) != 0)
        ObjActionAllocSpritePalette(work, 0, 1);
    else
        ObjActionAllocSpritePalette(work, 0, SAILPORTRAIT_PALETTE_FLAGS);

    work->obj_2d->ani.work.flags &= ~ANIMATOR_FLAG_DISABLE_PALETTES;
    StageTask__SetAnimation(work, 1);
    SetTaskLastFunc(work, SailCharacterPortrait__Last);
    SailCharacterPortrait__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	sub sp, sp, #8
	mov r4, r0
	bl SailManager__GetWork
	mov r6, r0
	mov r0, #0xcd
	mov r1, #2
	bl CreateStageTaskEx_
	mov r1, r4
	mov r2, #0x400
	mov r4, r0
	bl StageTask__SetParent
	ldr r0, [r6, #0x24]
	tst r0, #0x1000
	ldrne r0, [r4, #0x18]
	bicne r0, r0, #0x800000
	strne r0, [r4, #0x18]
	mov r0, #0x35
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	str r0, [sp]
	ldr r1, =0x0000FFFF
	ldr r2, =aNlTreBac
	str r1, [sp, #4]
	mov r0, r4
	mov r3, r5
	mov r1, #0
	bl ObjObjectAction2dBACLoad
	ldr r0, [r6, #0x24]
	mov r1, #0
	tst r0, #0x1000
	beq _02173D5C
	mov r0, r4
	mov r2, #1
	bl ObjActionAllocSpritePalette
	b _02173D68
_02173D5C:
	ldr r2, =0x00000401
	mov r0, r4
	bl ObjActionAllocSpritePalette
_02173D68:
	ldr r3, [r4, #0x128]
	mov r0, r4
	ldr r2, [r3, #0x3c]
	mov r1, #1
	bic r2, r2, #0x10
	str r2, [r3, #0x3c]
	bl StageTask__SetAnimation
	ldr r1, =SailCharacterPortrait__Last
	mov r0, r4
	str r1, [r4, #0x10c]
	bl SailCharacterPortrait__SetupObject
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Starts the portrait, hidden until its message talks.
NONMATCH_FUNC void SailCharacterPortrait__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SetTaskState(work, SailCharacterPortrait__State_Show);
    work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
#else
    // clang-format off
	ldr r1, =SailCharacterPortrait__State_Show
	str r1, [r0, #0xf4]
	ldr r1, [r0, #0x20]
	orr r1, r1, #0x20
	str r1, [r0, #0x20]
	bx lr
// clang-format on
#endif
}

// Shows the face the message asks for, and turns the camera on while it is there.
NONMATCH_FUNC void SailCharacterPortrait__State_Show(StageTask *work)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work->parentObj, SailMessage);

    if ((message->flags & SAILMESSAGE_FLAG_CLOSING) != 0)
        work->flag |= STAGE_TASK_FLAG_DESTROYED;

    if ((message->flags & SAILMESSAGE_FLAG_TALKING) != 0)
    {
        if ((work->displayFlag & DISPLAY_FLAG_DISABLE_DRAW) != 0 || message->portraitAnim != work->userWork)
            StageTask__SetAnimation(work, message->portraitAnim);
        work->displayFlag &= ~DISPLAY_FLAG_DISABLE_DRAW;
        work->userWork = message->portraitAnim;
    }
    else
    {
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    }

    g_obj.flag |= OBJECTMANAGER_FLAG_ENABLE_CAMERA;
    SetObjCameraPosition(0, 0, 0, SAILPORTRAIT_CAMERA_Y);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0x11c]
	ldr r4, [r0, #0x124]
	ldrh r0, [r4, #0x26]
	tst r0, #2
	ldrne r0, [r5, #0x18]
	orrne r0, r0, #4
	strne r0, [r5, #0x18]
	ldrh r0, [r4, #0x26]
	tst r0, #1
	ldr r0, [r5, #0x20]
	beq _02173E38
	tst r0, #0x20
	ldreqh r1, [r4, #0x28]
	ldreq r0, [r5, #0x28]
	cmpeq r1, r0
	beq _02173E20
	ldrh r1, [r4, #0x28]
	mov r0, r5
	bl StageTask__SetAnimation
_02173E20:
	ldr r0, [r5, #0x20]
	bic r0, r0, #0x20
	str r0, [r5, #0x20]
	ldrh r0, [r4, #0x28]
	str r0, [r5, #0x28]
	b _02173E40
_02173E38:
	orr r0, r0, #0x20
	str r0, [r5, #0x20]
_02173E40:
	ldr r4, =g_obj
	mov r0, #0
	ldr r2, [r4, #0x28]
	mov r1, r0
	orr r5, r2, #8
	mov r2, r0
	sub r3, r0, #0x114000
	str r5, [r4, #0x28]
	bl SetObjCameraPosition
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// The portrait is gone: the camera goes back.
NONMATCH_FUNC void SailCharacterPortrait__Last(void)
{
#ifdef NON_MATCHING
    g_obj.flag &= ~OBJECTMANAGER_FLAG_ENABLE_CAMERA;
    SetObjCameraPosition(0, 0, 0, 0);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr ip, =g_obj
	mov r0, #0
	ldr r2, [ip, #0x28]
	mov r1, r0
	bic lr, r2, #8
	mov r2, r0
	mov r3, r0
	str lr, [ip, #0x28]
	bl SetObjCameraPosition
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}
