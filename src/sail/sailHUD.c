#include <sail/sailHUD.h>
#include <sail/sailManager.h>
#include <sail/sailPlayer.h>
#include <sail/sailCommonObjects.h>
#include <sail/sailInitEvent.h>
#include <sail/sailAudio.h>
#include <sail/sailMessage.h>
#include <game/audio/audio_sail.h>
#include <game/file/binaryBundle.h>
#include <game/graphics/vramSystem.h>
#include <game/object/obj.h>
#include <game/object/objAction.h>
#include <game/object/objData.h>
#include <game/object/objDraw.h>
#include <game/object/objectManager.h>
#include <game/text/fontAnimator.h>

// --------------------
// NOTES
// --------------------

// The HUD of the sailing: the health and boost gauges, the weapons with their ammunition and cooldowns, the score,
// the time and the combo, the submarine's sonar, the icons beside the captain's messages, the health bars of the
// enemies and the points that pop up over them. All of it but the icons is drawn by hand from one task's animators.

void SailCharacterPortrait__Last(void);

// --------------------
// CONSTANTS
// --------------------

#define SAILHUD_PRIORITY        (TASK_PRIORITY_UPDATE_LIST_START + 0x4800)
#define SAILHUD_TASK_GROUP      TASK_GROUP(3)
#define SAILHUDICON_PRIORITY    0xCD
#define SAILHUDICON_TASK_GROUP  2
#define SAILHUDICON_SHIP_FLAG   0x1000  // flag of the manager: the icons go on the sub screen
#define SAILHUDICON_CAMERA_Y    -0x114000

#define SAILHUD_FILE_FIX        38 // object data slots of the files
#define SAILHUD_FILE_NUMBER     39
#define SAILHUD_FILE_SIL_FIX    66
#define SAILHUD_FILE_SIL_KEY    67
#define SAILHUD_FILE_SUB        89
#define SAILHUD_FILE_ICON_BOAT  76
#define SAILHUD_FILE_ICON_JET   77
#define SAILHUD_FILE_ICON_HOVER 78
#define SAILHUD_FILE_ICON_SUB   79

#define SAILHUD_BUNDLE_ICON_JET   0x1F // files of bb/sb.bb
#define SAILHUD_BUNDLE_ICON_BOAT  0x20
#define SAILHUD_BUNDLE_ICON_HOVER 0x21
#define SAILHUD_BUNDLE_ICON_SUB   0x22

#define SAILHUD_GAUGE_MAX        FLOAT_TO_FX32(256.0)
#define SAILHUD_BOOST_MAX        FLOAT_TO_FX32(288.0)
#define SAILHUD_BOOST_READY      FLOAT_TO_FX32(30.0)
#define SAILHUD_CHARGE_READY     FLOAT_TO_FX32(96.0)
#define SAILHUD_CELL_VALUE       FLOAT_TO_FX32(32.0)
#define SAILHUD_CELL_UNITS       32    // the same in whole units
#define SAILHUD_INTRO_DISTANCE   0x30000
#define SAILHUD_TOP_COUNT        11    // the first animators slide from above, the others from below
#define SAILHUD_SCORE_LIMIT      100000000
#define SAILHUD_COMBO_LIMIT      1000
#define SAILHUD_POINTS_LIMIT     10000
#define SAILHUD_DIGITS           8
#define SAILHUD_WEAPON_SPACING   0x3A

// the animators
#define SAILHUD_ANI_SHIP          0  // and three more, always drawn
#define SAILHUD_ANI_HEALTH_END    4
#define SAILHUD_ANI_HEALTH_BACK   5
#define SAILHUD_ANI_HEALTH_FILL   6
#define SAILHUD_ANI_HEALTH_PART   7
#define SAILHUD_ANI_BOOST_ICON    8
#define SAILHUD_ANI_BOOST_FILL    9
#define SAILHUD_ANI_BOOST_PART    10
#define SAILHUD_ANI_WEAPON        11 // three: the weapons
#define SAILHUD_ANI_KEY           14 // three: the key of each
#define SAILHUD_ANI_BULLET        17 // seven
#define SAILHUD_ANI_BULLET_LAST   22
#define SAILHUD_ANI_SHOT          23 // the bullet that was just used
#define SAILHUD_ANI_BULLET_FRAME  24
#define SAILHUD_ANI_SHELL         25 // three
#define SAILHUD_ANI_SHELL_LAST    27
#define SAILHUD_ANI_TORPEDO_FRAME 28 // and the two after it
#define SAILHUD_ANI_TORPEDO_LAST  30
#define SAILHUD_ANI_TORPEDO_BAR   31
#define SAILHUD_ANI_SELECT        32
#define SAILHUD_ANI_COOLING       33
#define SAILHUD_ANI_COOLED        34
#define SAILHUD_ANI_BAR_EMPTY     35 // and a piece of the bar for each eighth
#define SAILHUD_ANI_BAR_FULL      43
#define SAILHUD_ANI_BAR_READY     44
#define SAILHUD_ANI_CHARGE        45
#define SAILHUD_ANI_SONAR         46
#define SAILHUD_ANI_SONAR_FRAME   47
#define SAILHUD_ANI_POINTS_DIGIT  48 // ten
#define SAILHUD_ANI_POINTS_LABEL  58
#define SAILHUD_ANI_COMBO_DIGIT   59 // four
#define SAILHUD_ANI_COMBO_LABEL   63
#define SAILHUD_ANI_SCORE_DIGIT   64 // twelve: digits and separators
#define SAILHUD_ANI_VALUE_DIGIT   76 // twelve
#define SAILHUD_ANI_TIME_DIGIT    88 // twelve
#define SAILHUD_ANI_SEPARATOR     10 // the separators follow the ten digits
#define SAILHUD_ANI_SEPARATOR_2   11

// types of number drawn by SailHUD__Func_2174A94
#define SAILHUD_NUMBER_VALUE_TIME 4
#define SAILHUD_NUMBER_RECORD     5
#define SAILHUD_NUMBER_RECORD_ALT 6

#define SAILHUD_PALETTE_COUNT_A 0x40A
#define SAILHUD_PALETTE_COUNT_B 0x40B

// the palettes' ids in the object draw manager
#define SAILHUD_PALETTE_SHIP        0x402
#define SAILHUD_PALETTE_HEALTH      0x403
#define SAILHUD_PALETTE_BOOST       0x404
#define SAILHUD_PALETTE_FRAME       0x405
#define SAILHUD_PALETTE_NUMBER      0x406
#define SAILHUD_PALETTE_VALUE       0x407
#define SAILHUD_PALETTE_SONAR       0x40D
#define SAILHUD_PALETTE_SONAR_FRAME 0x40E
#define SAILHUD_PALETTE_BAR         0x413
#define SAILHUD_PALETTE_WEAPON      0x414
#define SAILHUD_PALETTE_AMMO        0x415
#define SAILHUD_PALETTE_SELECT      0x416
#define SAILHUD_PALETTE_ICON_BOAT  0x415
#define SAILHUD_PALETTE_ICON_JET   0x41C
#define SAILHUD_PALETTE_ICON_HOVER 0x41D
#define SAILHUD_PALETTE_ICON_SUB   0x41E

// The animations of the files, and the places each piece draws at, are the files' layout: they stay as numbers in
// the functions that load them. These are the ones whose meaning the code shows.
#define SAILHUD_TINT_HEALTH       8 // animations of sb_fix.bac that only give a palette
#define SAILHUD_TINT_HEALTH_LOW   9
#define SAILHUD_TINT_HEALTH_ALERT 0xA
#define SAILHUD_TINT_BOOST        4
#define SAILHUD_TINT_BOOST_READY  0x1B
#define SAILHUD_ANIM_BOOST_IDLE   4
#define SAILHUD_ANIM_BOOSTING     5

#define SAILHUD_ANIMATOR_SONAR_SPEED 0x100C
#define SAILHUD_SONAR_TIME           20
#define SAILHUD_SONAR_WIDTH_A        0xE0
#define SAILHUD_SONAR_WIDTH_B        0x100

// --------------------
// MACROS
// --------------------

// the shake of the HUD after a hit
#define SAILHUD_SHAKE(work, shake)                                                             \
    if ((work)->shakeTimer != 0)                                                               \
    {                                                                                          \
        (shake).x = gStageTaskShakeOffsetTable[((work)->shakeTimer >> 1) & 0xF];               \
        (shake).y = gStageTaskShakeOffsetTable[(((work)->shakeTimer >> 1) + 1) & 0xF];         \
    }

// an animator's place on the screen, from its own and another animator's (mostly its own) entry
#define SAILHUD_PLACE(work, animator, id, shake)                                                                     \
    (animator)->pos.x = (shake).x + ((work)->position[id].x >> FX32_SHIFT) + ((work)->introOffset[id].x >> FX32_SHIFT); \
    (animator)->pos.y = (shake).y + ((work)->position[id].y >> FX32_SHIFT) + ((work)->introOffset[id].y >> FX32_SHIFT)

// --------------------
// VARIABLES
// --------------------

// The names of the sailing's files. The sailing's other files use some of them, so they are not static.
char aSbJetLogoFixBa[] = "sb_jet_logo_fix.bac";
char aSbFixTitleBac[] = "sb_fix_title.bac";
char aSbLogoFixBac[] = "sb_logo_fix.bac";
char aSbFixClearBac[] = "sb_fix_clear.bac";
char aBbSbBb[] = "bb/sb.bb";
char aSbArriveMsg[] = "sb_arrive_msg";
char aSbPauseMsg[] = "sb_pause_msg";
char aNlTreBac[] = "nl_tre.bac";
char aSbSilFixBac[] = "sb_sil_fix.bac";
char aSbFixBac[] = "sb_fix.bac";
char aSbNumberBac[] = "sb_number.bac";
char aSbSilKeyBac[] = "sb_sil_key.bac";
char aSbFixSubBpmBac[] = "sb_fix_sub_bpm.bac";

// --------------------
// FUNCTION DECLS
// --------------------

void SailBoatWeaponIconHUD__SetupObject(StageTask *work);
void SailBoatWeaponIconHUD__State_WaitDialog(StageTask *work);
void SailHUD__Destructor(Task *task);
void SailHUD__Main(void);
void SailEnemyHealthBar__Destructor(Task *task);
void SailEnemyHealthBar__Main(void);
void SailScoreBonus__Main(void);

// --------------------
// FUNCTIONS
// --------------------

// The icon of the boat's weapon beside a message that explains it. It lasts as long as that line of the message.
NONMATCH_FUNC StageTask *SailBoatWeaponIconHUD__Create(StageTask *parent, u16 anim, fx32 offsetX, fx32 offsetY)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(SAILHUDICON_PRIORITY, SAILHUDICON_TASK_GROUP);
    StageTask__SetParent(work, parent, STAGE_TASK_FLAG_IS_CHILD_OBJ);
    work->parentOffset.x = offsetX << FX32_SHIFT;
    work->parentOffset.y = offsetY << FX32_SHIFT;
    if ((manager->flags & SAILHUDICON_SHIP_FLAG) != 0)
        work->flag &= ~STAGE_TASK_FLAG_NO_VRAM_B;

    if (GetObjectDataWork(SAILHUD_FILE_ICON_BOAT)->fileData == NULL)
    {
        void *file = ReadFileFromBundle(aBbSbBb, SAILHUD_BUNDLE_ICON_BOAT, BINARYBUNDLE_AUTO_ALLOC_HEAD);
        GetObjectDataWork(SAILHUD_FILE_ICON_BOAT)->fileData = file;
    }
    ObjObjectAction2dBACLoad(work, NULL, NULL, GetObjectDataWork(SAILHUD_FILE_ICON_BOAT), NULL, OBJ_DATA_GFX_AUTO);
    ObjActionAllocSpritePalette(work, 0, SAILHUD_PALETTE_ICON_BOAT);
    work->obj_2d->ani.work.flags &= ~ANIMATOR_FLAG_DISABLE_PALETTES;
    StageTask__SetAnimation(work, anim);
    SetTaskLastFunc(work, SailCharacterPortrait__Last);
    SailBoatWeaponIconHUD__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	sub sp, sp, #8
	mov r4, r0
	mov r5, r1
	mov r8, r2
	mov r7, r3
	bl SailManager__GetWork
	mov r6, r0
	mov r0, #0xcd
	mov r1, #2
	bl CreateStageTaskEx_
	mov r1, r4
	mov r2, #0x400
	mov r4, r0
	bl StageTask__SetParent
	mov r0, r8, lsl #0xc
	str r0, [r4, #0x68]
	mov r0, r7, lsl #0xc
	str r0, [r4, #0x6c]
	ldr r0, [r6, #0x24]
	tst r0, #0x1000
	ldrne r0, [r4, #0x18]
	bicne r0, r0, #0x800000
	strne r0, [r4, #0x18]
	mov r0, #0x4c
	bl GetObjectFileWork
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02173F30
	ldr r0, =aBbSbBb
	mov r1, #0x20
	mov r2, #0
	bl ReadFileFromBundle
	mov r6, r0
	mov r0, #0x4c
	bl GetObjectFileWork
	str r6, [r0]
_02173F30:
	mov r0, #0x4c
	bl GetObjectFileWork
	mov r1, #0
	ldr ip, =0x0000FFFF
	mov r3, r0
	mov r0, r4
	mov r2, r1
	stmia sp, {r1, ip}
	bl ObjObjectAction2dBACLoad
	ldr r2, =0x00000415
	mov r0, r4
	mov r1, #0
	bl ObjActionAllocSpritePalette
	ldr r3, [r4, #0x128]
	mov r0, r4
	ldr r2, [r3, #0x3c]
	mov r1, r5
	bic r2, r2, #0x10
	str r2, [r3, #0x3c]
	bl StageTask__SetAnimation
	ldr r1, =SailCharacterPortrait__Last
	mov r0, r4
	str r1, [r4, #0x10c]
	bl SailBoatWeaponIconHUD__SetupObject
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// An icon stays for the line of the message that was showing when it appeared.
NONMATCH_FUNC void SailBoatWeaponIconHUD__SetupObject(StageTask *work)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work->parentObj, SailMessage);

    SetTaskState(work, SailBoatWeaponIconHUD__State_WaitDialog);
    work->userWork = FontAnimator__GetDialogID(message->animator);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x11c]
	ldr r0, =SailBoatWeaponIconHUD__State_WaitDialog
	ldr r1, [r1, #0x124]
	str r0, [r4, #0xf4]
	ldr r0, [r1, #0xc]
	bl FontAnimator__GetDialogID
	str r0, [r4, #0x28]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Vanishes when the message moves on, and keeps the camera still under the icon.
NONMATCH_FUNC void SailBoatWeaponIconHUD__State_WaitDialog(StageTask *work)
{
#ifdef NON_MATCHING
    SailMessage *message = GetStageTaskWorker(work->parentObj, SailMessage);

    if (work->userWork != FontAnimator__GetDialogID(message->animator))
    {
        work->flag |= STAGE_TASK_FLAG_DESTROYED;
        work->displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    }

    g_obj.flag |= OBJECTMANAGER_FLAG_ENABLE_CAMERA;
    SetObjCameraPosition(0, 0, 0, SAILHUDICON_CAMERA_Y);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x11c]
	ldr r0, [r0, #0x124]
	ldr r0, [r0, #0xc]
	bl FontAnimator__GetDialogID
	ldr r1, [r4, #0x28]
	cmp r1, r0
	beq _02174014
	ldr r0, [r4, #0x18]
	orr r0, r0, #4
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x20
	str r0, [r4, #0x20]
_02174014:
	ldr r4, =g_obj
	mov r0, #0
	ldr r2, [r4, #0x28]
	mov r1, r0
	orr ip, r2, #8
	mov r2, r0
	sub r3, r0, #0x114000
	str ip, [r4, #0x28]
	bl SetObjCameraPosition
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// The icon of the jet's boost beside a message.
NONMATCH_FUNC StageTask *SailJetBoostHUD__Create(StageTask *parent, u16 anim, fx32 offsetX, fx32 offsetY)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(SAILHUDICON_PRIORITY, SAILHUDICON_TASK_GROUP);
    StageTask__SetParent(work, parent, STAGE_TASK_FLAG_IS_CHILD_OBJ);
    work->parentOffset.x = offsetX << FX32_SHIFT;
    work->parentOffset.y = offsetY << FX32_SHIFT;
    if ((manager->flags & SAILHUDICON_SHIP_FLAG) != 0)
        work->flag &= ~STAGE_TASK_FLAG_NO_VRAM_B;

    if (GetObjectDataWork(SAILHUD_FILE_ICON_JET)->fileData == NULL)
    {
        void *file = ReadFileFromBundle(aBbSbBb, SAILHUD_BUNDLE_ICON_JET, BINARYBUNDLE_AUTO_ALLOC_HEAD);
        GetObjectDataWork(SAILHUD_FILE_ICON_JET)->fileData = file;
    }
    ObjObjectAction2dBACLoad(work, NULL, NULL, GetObjectDataWork(SAILHUD_FILE_ICON_JET), NULL, OBJ_DATA_GFX_AUTO);
    ObjActionAllocSpritePalette(work, 0, SAILHUD_PALETTE_ICON_JET);
    work->obj_2d->ani.work.flags &= ~ANIMATOR_FLAG_DISABLE_PALETTES;
    StageTask__SetAnimation(work, anim);
    SetTaskLastFunc(work, SailCharacterPortrait__Last);
    SailBoatWeaponIconHUD__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	sub sp, sp, #8
	mov r4, r0
	mov r5, r1
	mov r8, r2
	mov r7, r3
	bl SailManager__GetWork
	mov r6, r0
	mov r0, #0xcd
	mov r1, #2
	bl CreateStageTaskEx_
	mov r1, r4
	mov r2, #0x400
	mov r4, r0
	bl StageTask__SetParent
	mov r0, r8, lsl #0xc
	str r0, [r4, #0x68]
	mov r0, r7, lsl #0xc
	str r0, [r4, #0x6c]
	ldr r0, [r6, #0x24]
	tst r0, #0x1000
	ldrne r0, [r4, #0x18]
	bicne r0, r0, #0x800000
	strne r0, [r4, #0x18]
	mov r0, #0x4d
	bl GetObjectFileWork
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _021740D4
	ldr r0, =aBbSbBb
	mov r1, #0x1f
	mov r2, #0
	bl ReadFileFromBundle
	mov r6, r0
	mov r0, #0x4d
	bl GetObjectFileWork
	str r6, [r0]
_021740D4:
	mov r0, #0x4d
	bl GetObjectFileWork
	mov r1, #0
	ldr ip, =0x0000FFFF
	mov r3, r0
	mov r0, r4
	mov r2, r1
	stmia sp, {r1, ip}
	bl ObjObjectAction2dBACLoad
	ldr r2, =0x0000041C
	mov r0, r4
	mov r1, #0
	bl ObjActionAllocSpritePalette
	ldr r3, [r4, #0x128]
	mov r0, r4
	ldr r2, [r3, #0x3c]
	mov r1, r5
	bic r2, r2, #0x10
	str r2, [r3, #0x3c]
	bl StageTask__SetAnimation
	ldr r1, =SailCharacterPortrait__Last
	mov r0, r4
	str r1, [r4, #0x10c]
	bl SailBoatWeaponIconHUD__SetupObject
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// The icon of the hovercraft's charge beside a message.
NONMATCH_FUNC StageTask *SailHoverChargeHUD__Create(StageTask *parent, fx32 offsetX, fx32 offsetY)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(SAILHUDICON_PRIORITY, SAILHUDICON_TASK_GROUP);
    StageTask__SetParent(work, parent, STAGE_TASK_FLAG_IS_CHILD_OBJ);
    work->parentOffset.x = offsetX << FX32_SHIFT;
    work->parentOffset.y = offsetY << FX32_SHIFT;
    if ((manager->flags & SAILHUDICON_SHIP_FLAG) != 0)
        work->flag &= ~STAGE_TASK_FLAG_NO_VRAM_B;

    if (GetObjectDataWork(SAILHUD_FILE_ICON_HOVER)->fileData == NULL)
    {
        void *file = ReadFileFromBundle(aBbSbBb, SAILHUD_BUNDLE_ICON_HOVER, BINARYBUNDLE_AUTO_ALLOC_HEAD);
        GetObjectDataWork(SAILHUD_FILE_ICON_HOVER)->fileData = file;
    }
    ObjObjectAction2dBACLoad(work, NULL, NULL, GetObjectDataWork(SAILHUD_FILE_ICON_HOVER), NULL, OBJ_DATA_GFX_AUTO);
    ObjActionAllocSpritePalette(work, 0, SAILHUD_PALETTE_ICON_HOVER);
    work->obj_2d->ani.work.flags &= ~ANIMATOR_FLAG_DISABLE_PALETTES;
    StageTask__SetAnimation(work, 0);
    SetTaskLastFunc(work, SailCharacterPortrait__Last);
    SailBoatWeaponIconHUD__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #8
	mov r4, r0
	mov r7, r1
	mov r6, r2
	bl SailManager__GetWork
	mov r5, r0
	mov r0, #0xcd
	mov r1, #2
	bl CreateStageTaskEx_
	mov r1, r4
	mov r2, #0x400
	mov r4, r0
	bl StageTask__SetParent
	mov r0, r7, lsl #0xc
	str r0, [r4, #0x68]
	mov r0, r6, lsl #0xc
	str r0, [r4, #0x6c]
	ldr r0, [r5, #0x24]
	tst r0, #0x1000
	ldrne r0, [r4, #0x18]
	bicne r0, r0, #0x800000
	strne r0, [r4, #0x18]
	mov r0, #0x4e
	bl GetObjectFileWork
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _021741E0
	ldr r0, =aBbSbBb
	mov r1, #0x21
	mov r2, #0
	bl ReadFileFromBundle
	mov r5, r0
	mov r0, #0x4e
	bl GetObjectFileWork
	str r5, [r0]
_021741E0:
	mov r0, #0x4e
	bl GetObjectFileWork
	mov r1, #0
	ldr ip, =0x0000FFFF
	mov r3, r0
	mov r0, r4
	mov r2, r1
	stmia sp, {r1, ip}
	bl ObjObjectAction2dBACLoad
	ldr r2, =0x0000041D
	mov r0, r4
	mov r1, #0
	bl ObjActionAllocSpritePalette
	ldr r3, [r4, #0x128]
	mov r0, r4
	ldr r2, [r3, #0x3c]
	mov r1, #0
	bic r2, r2, #0x10
	str r2, [r3, #0x3c]
	bl StageTask__SetAnimation
	ldr r1, =SailCharacterPortrait__Last
	mov r0, r4
	str r1, [r4, #0x10c]
	bl SailBoatWeaponIconHUD__SetupObject
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// The icon of the submarine's reticle beside a message.
NONMATCH_FUNC StageTask *SailSubReticleHUD__Create(StageTask *parent, u16 anim, fx32 offsetX, fx32 offsetY)
{
#ifdef NON_MATCHING
    SailManager *manager = SailManager__GetWork();

    StageTask *work = CreateStageTaskSimpleEx(SAILHUDICON_PRIORITY, SAILHUDICON_TASK_GROUP);
    StageTask__SetParent(work, parent, STAGE_TASK_FLAG_IS_CHILD_OBJ);
    work->parentOffset.x = offsetX << FX32_SHIFT;
    work->parentOffset.y = offsetY << FX32_SHIFT;
    if ((manager->flags & SAILHUDICON_SHIP_FLAG) != 0)
        work->flag &= ~STAGE_TASK_FLAG_NO_VRAM_B;

    if (GetObjectDataWork(SAILHUD_FILE_ICON_SUB)->fileData == NULL)
    {
        void *file = ReadFileFromBundle(aBbSbBb, SAILHUD_BUNDLE_ICON_SUB, BINARYBUNDLE_AUTO_ALLOC_HEAD);
        GetObjectDataWork(SAILHUD_FILE_ICON_SUB)->fileData = file;
    }
    ObjObjectAction2dBACLoad(work, NULL, NULL, GetObjectDataWork(SAILHUD_FILE_ICON_SUB), NULL, OBJ_DATA_GFX_AUTO);
    ObjActionAllocSpritePalette(work, 0, SAILHUD_PALETTE_ICON_SUB);
    work->obj_2d->ani.work.flags &= ~ANIMATOR_FLAG_DISABLE_PALETTES;
    StageTask__SetAnimation(work, anim);
    SetTaskLastFunc(work, SailCharacterPortrait__Last);
    SailBoatWeaponIconHUD__SetupObject(work);

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	sub sp, sp, #8
	mov r4, r0
	mov r5, r1
	mov r8, r2
	mov r7, r3
	bl SailManager__GetWork
	mov r6, r0
	mov r0, #0xcd
	mov r1, #2
	bl CreateStageTaskEx_
	mov r1, r4
	mov r2, #0x400
	mov r4, r0
	bl StageTask__SetParent
	mov r0, r8, lsl #0xc
	str r0, [r4, #0x68]
	mov r0, r7, lsl #0xc
	str r0, [r4, #0x6c]
	ldr r0, [r6, #0x24]
	tst r0, #0x1000
	ldrne r0, [r4, #0x18]
	bicne r0, r0, #0x800000
	strne r0, [r4, #0x18]
	mov r0, #0x4f
	bl GetObjectFileWork
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _021742F0
	ldr r0, =aBbSbBb
	mov r1, #0x22
	mov r2, #0
	bl ReadFileFromBundle
	mov r6, r0
	mov r0, #0x4f
	bl GetObjectFileWork
	str r6, [r0]
_021742F0:
	mov r0, #0x4f
	bl GetObjectFileWork
	mov r1, #0
	ldr ip, =0x0000FFFF
	mov r3, r0
	mov r0, r4
	mov r2, r1
	stmia sp, {r1, ip}
	bl ObjObjectAction2dBACLoad
	ldr r2, =0x0000041E
	mov r0, r4
	mov r1, #0
	bl ObjActionAllocSpritePalette
	ldr r3, [r4, #0x128]
	mov r0, r4
	ldr r2, [r3, #0x3c]
	mov r1, r5
	bic r2, r2, #0x10
	str r2, [r3, #0x3c]
	bl StageTask__SetAnimation
	ldr r1, =SailCharacterPortrait__Last
	mov r0, r4
	str r1, [r4, #0x10c]
	bl SailBoatWeaponIconHUD__SetupObject
	mov r0, r4
	add sp, sp, #8
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Makes the HUD for the ship being sailed: what it shows depends on the ship.
NONMATCH_FUNC SailHUD *SailHUD__Create(void)
{
#ifdef NON_MATCHING
    Task *task = TaskCreate(SailHUD__Main, SailHUD__Destructor, TASK_FLAG_NONE, 1, SAILHUD_PRIORITY, SAILHUD_TASK_GROUP, SailHUD);

    SailHUD *work = TaskGetWork(task, SailHUD);
    TaskInitWork16(work);

    switch (SailManager__GetShipType())
    {
        case SHIP_JET:
            work->flags |= SAILHUD_FLAG_NO_WEAPONS;
            break;

        case SHIP_BOAT:
            work->flags |= SAILHUD_FLAG_NO_BOOST | SAILHUD_FLAG_NO_TIME;
            break;

        case SHIP_HOVER:
            work->flags |= SAILHUD_FLAG_NO_WEAPONS | SAILHUD_FLAG_NO_TIME | SAILHUD_FLAG_CHARGE_GAUGE;
            break;

        case SHIP_SUBMARINE:
            work->flags |= SAILHUD_FLAG_NO_BOOST | SAILHUD_FLAG_NO_WEAPONS | SAILHUD_FLAG_NO_TIME | SAILHUD_FLAG_SONAR;
            break;
    }

    SailHUD__InitCommonSprites(work);
    SailHUD__InitBoatSprites(work);
    SailHUD__InitSubmarineSprites(work);

    work->healthMax       = SAILHUD_GAUGE_MAX;
    work->healthHalf      = SAILHUD_GAUGE_MAX >> 1;
    work->healthQuarter   = SAILHUD_GAUGE_MAX >> 2;
    work->healthCells     = FX_Div(work->healthMax, SAILHUD_CELL_VALUE) >> FX32_SHIFT;
    work->boostCells      = FX_Div(SAILHUD_BOOST_MAX, SAILHUD_CELL_VALUE) >> FX32_SHIFT;
    work->selectedWeapon  = 0xFFFF;
    work->scoreDigitsPrev = -1;
    work->comboDigitsPrev = -1;
    work->flags |= SAILHUD_FLAG_SLIDE_IN;

    for (u16 i = 0; i < SAILHUD_ANIMATOR_COUNT; i++)
    {
        work->introOffset[i].y = -SAILHUD_INTRO_DISTANCE;
        if (i >= SAILHUD_TOP_COUNT)
            work->introOffset[i].y = -work->introOffset[i].y;
    }

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	mov r0, #0x4800
	str r0, [sp]
	mov r0, #3
	str r0, [sp, #4]
	ldr r4, =0x00002E1C
	ldr r0, =SailHUD__Main
	ldr r1, =SailHUD__Destructor
	mov r2, #0
	mov r3, #1
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x00002E1C
	mov r1, r4
	mov r0, #0
	bl MIi_CpuClear16
	bl SailManager__GetShipType
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	b _02174414
_021743C8:
	b _021743D8
	b _021743E8
	b _021743F8
	b _02174408
_021743D8:
	ldr r0, [r4, #0]
	orr r0, r0, #0x40
	str r0, [r4]
	b _02174414
_021743E8:
	ldr r0, [r4, #0]
	orr r0, r0, #0xa0
	str r0, [r4]
	b _02174414
_021743F8:
	ldr r0, [r4, #0]
	orr r0, r0, #0x1c0
	str r0, [r4]
	b _02174414
_02174408:
	ldr r0, [r4, #0]
	orr r0, r0, #0x4e0
	str r0, [r4]
_02174414:
	mov r0, r4
	bl SailHUD__InitCommonSprites
	mov r0, r4
	bl SailHUD__InitBoatSprites
	mov r0, r4
	bl SailHUD__InitSubmarineSprites
	mov r1, #0x100000
	mov r0, r1, asr #1
	str r1, [r4, #0x1c]
	str r0, [r4, #0x20]
	mov r0, r0, asr #1
	str r0, [r4, #0x24]
	ldr r0, [r4, #0x1c]
	mov r1, #0x20000
	bl FX_Div
	mov r2, r0, asr #0xc
	mov r0, #0x120000
	mov r1, #0x20000
	strh r2, [r4, #0x2c]
	bl FX_Div
	mov r1, r0, asr #0xc
	mov r2, #0x30000
	ldr r0, =0x0000FFFF
	strh r1, [r4, #0x2e]
	strh r0, [r4, #0x34]
	sub r0, r0, #0x10000
	str r0, [r4, #0x8c]
	str r0, [r4, #0x7c]
	ldr r0, [r4, #0]
	mov r3, #0
	orr r0, r0, #2
	str r0, [r4]
	rsb r2, r2, #0
_02174498:
	add r0, r4, r3, lsl #3
	add r0, r0, #0x2000
	str r2, [r0, #0xb00]
	cmp r3, #0xb
	ldrhs r1, [r0, #0xb00]
	rsbhs r1, r1, #0
	strhs r1, [r0, #0xb00]
	add r0, r3, #1
	mov r0, r0, lsl #0x10
	mov r3, r0, lsr #0x10
	cmp r3, #0x64
	blo _02174498
	mov r0, r4
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Puts a health bar over an enemy that was hit, if it has health left.
NONMATCH_FUNC StageTask *SailEnemyHealthBar__Create(StageTask *parent)
{
#ifdef NON_MATCHING
    SailObject *enemy = GetStageTaskWorker(parent, SailObject);

    if (enemy->health <= 0 || enemy->maxHealth == 0)
        return NULL;

    Task *task = TaskCreate(SailEnemyHealthBar__Main, SailEnemyHealthBar__Destructor, TASK_FLAG_NONE, 1, SAILHUD_PRIORITY, SAILHUD_TASK_GROUP, SailEnemyHealthBar);

    SailEnemyHealthBar *work = TaskGetWork(task, SailEnemyHealthBar);
    TaskInitWork16(work);

    work->target       = parent;
    work->healthPerPip = FX_Div(enemy->maxHealth, FLOAT_TO_FX32(32.0));
    work->offsetY      = 0;
    if (SailManager__GetShipType() == SHIP_HOVER)
        work->offsetY = FLOAT_TO_FX32(1.0);

    void *file = ObjDataLoad(GetObjectDataWork(SAILHUD_FILE_SIL_FIX), aSbSilFixBac, SailManager__GetArchive());

    VRAMPixelKey vram = VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(file, 0x15));
    AnimatorSprite__Init(&work->aniFull, file, 0x15, ANIMATOR_FLAG_DISABLE_PALETTES, FALSE, PIXEL_MODE_SPRITE, vram, PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, SPRITE_PRIORITY_1,
                         SPRITE_ORDER_1);
    work->aniFull.cParam.palette = ObjDrawAllocSpritePalette(file, 0x15, SAILHUD_PALETTE_BAR);
    AnimatorSprite__ProcessAnimationFast(&work->aniFull);

    vram = VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(file, 0x1D));
    AnimatorSprite__Init(&work->aniEmpty, file, 0x1D, ANIMATOR_FLAG_DISABLE_PALETTES, FALSE, PIXEL_MODE_SPRITE, vram, PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, SPRITE_PRIORITY_1,
                         SPRITE_ORDER_1);
    work->aniEmpty.cParam.palette = ObjDrawAllocSpritePalette(file, 0x1D, SAILHUD_PALETTE_BAR);
    AnimatorSprite__ProcessAnimationFast(&work->aniEmpty);

    AnimatorSprite *aniPartial = &work->aniPartial;
    vram                       = VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(file, 0x15));
    AnimatorSprite__Init(aniPartial, file, 0x15, ANIMATOR_FLAG_DISABLE_PALETTES, FALSE, PIXEL_MODE_SPRITE, vram, PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, SPRITE_PRIORITY_1,
                         SPRITE_ORDER_1);
    aniPartial->cParam.palette = ObjDrawAllocSpritePalette(file, 0x15, SAILHUD_PALETTE_BAR);

    AnimatorSprite *aniFrame = &work->aniFrame;
    vram                     = VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(file, 0x14));
    AnimatorSprite__Init(aniFrame, file, 0x14, ANIMATOR_FLAG_DISABLE_PALETTES, FALSE, PIXEL_MODE_SPRITE, vram, PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, SPRITE_PRIORITY_1,
                         SPRITE_ORDER_1);
    aniFrame->cParam.palette = ObjDrawAllocSpritePalette(file, 0x14, SAILHUD_PALETTE_BAR);
    AnimatorSprite__ProcessAnimationFast(aniFrame);

    return (StageTask *)work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x1c
	mov r6, r0
	ldr r4, [r6, #0x124]
	ldr r0, [r4, #0x11c]
	cmp r0, #0
	ble _0217450C
	ldr r0, [r4, #0x120]
	cmp r0, #0
	bne _02174518
_0217450C:
	add sp, sp, #0x1c
	mov r0, #0
	ldmia sp!, {r3, r4, r5, r6, pc}
_02174518:
	mov r0, #0x4800
	str r0, [sp]
	mov r2, #3
	str r2, [sp, #4]
	mov r5, #0x1a0
	ldr r0, =SailEnemyHealthBar__Main
	ldr r1, =SailEnemyHealthBar__Destructor
	mov r2, #0
	mov r3, #1
	str r5, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r5, r0
	mov r1, r5
	mov r0, #0
	mov r2, #0x1a0
	bl MIi_CpuClear16
	str r6, [r5]
	ldr r0, [r4, #0x120]
	mov r1, #0x20000
	bl FX_Div
	str r0, [r5, #8]
	mov r0, #0
	str r0, [r5, #0xc]
	bl SailManager__GetShipType
	cmp r0, #2
	moveq r0, #0x1000
	streq r0, [r5, #0xc]
	mov r0, #0x42
	bl GetObjectFileWork
	mov r4, r0
	bl SailManager__GetArchive
	mov r2, r0
	ldr r1, =aSbSilFixBac
	mov r0, r4
	bl ObjDataLoad
	mov r1, #0x15
	mov r4, r0
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r1, =0x05000200
	mov r0, #1
	str r1, [sp, #0x10]
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	add r0, r5, #0x10
	mov r1, r4
	mov r2, #0x15
	mov r3, #0x10
	bl AnimatorSprite__Init
	ldr r2, =0x00000413
	mov r0, r4
	mov r1, #0x15
	bl ObjDrawAllocSpritePalette
	mov r1, #0
	strh r0, [r5, #0x60]
	add r0, r5, #0x10
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	mov r1, #0x1d
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r1, =0x05000200
	mov r0, #1
	str r1, [sp, #0x10]
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	add r0, r5, #0x74
	mov r1, r4
	mov r2, #0x1d
	mov r3, #0x10
	bl AnimatorSprite__Init
	mov r1, #0x1d
	mov r0, r4
	rsb r2, r1, #0x430
	bl ObjDrawAllocSpritePalette
	mov r1, #0
	strh r0, [r5, #0xc4]
	mov r2, r1
	add r0, r5, #0x74
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	mov r1, #0x15
	add r6, r5, #0xd8
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r1, =0x05000200
	mov r0, #1
	str r1, [sp, #0x10]
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r6
	mov r1, r4
	mov r2, #0x15
	mov r3, #0x10
	bl AnimatorSprite__Init
	mov r0, r4
	mov r1, #0x15
	ldr r2, =0x00000413
	bl ObjDrawAllocSpritePalette
	strh r0, [r6, #0x50]
	add r6, r5, #0x13c
	mov r0, r4
	mov r1, #0x14
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r1, =0x05000200
	mov r0, #1
	str r1, [sp, #0x10]
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r6
	mov r1, r4
	mov r2, #0x14
	mov r3, #0x10
	bl AnimatorSprite__Init
	mov r0, r4
	mov r1, #0x14
	ldr r2, =0x00000413
	bl ObjDrawAllocSpritePalette
	strh r0, [r6, #0x50]
	mov r0, r6
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r5
	add sp, sp, #0x1c
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Points that pop up over a place of the sea.
NONMATCH_FUNC SailScoreBonus *SailScoreBonus__CreateWorld(VecFx32 *position, s32 score, s32 multiplier)
{
#ifdef NON_MATCHING
    Task *task = TaskCreate(SailScoreBonus__Main, NULL, TASK_FLAG_NONE, 1, SAILHUD_PRIORITY, SAILHUD_TASK_GROUP, SailScoreBonus);

    SailScoreBonus *work = TaskGetWork(task, SailScoreBonus);
    TaskInitWork16(work);

    SailHUD__GetScore((u32 *)&work->num1, score, SAILHUD_POINTS_LIMIT);

    int x;
    int y;
    NNS_G3dWorldPosToScrPos(position, &x, &y);
    work->posX = x;
    work->posY = y;
    if (multiplier != 0)
        work->num2 = multiplier;
    else
        work->num2 = 1;
    work->offsetY   = 4;
    work->lifeTimer = 32;
    work->lifeTimer += ObjDispRand() & 7;

    return work;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x14
	mov r3, #0x4800
	mov r7, r0
	mov r6, r1
	str r3, [sp]
	mov r3, #3
	str r3, [sp, #4]
	mov r4, #0x10
	ldr r0, =SailScoreBonus__Main
	mov r1, #0
	mov r5, r2
	mov r2, r1
	mov r3, #1
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r1, r4
	mov r0, #0
	mov r2, #0x10
	bl MIi_CpuClear16
	ldr r2, =0x00002710
	mov r1, r6
	add r0, r4, #0xc
	bl SailHUD__GetScore
	mov r0, r7
	add r1, sp, #0x10
	add r2, sp, #0xc
	bl NNS_G3dWorldPosToScrPos
	ldr r0, [sp, #0x10]
	cmp r5, #0
	strh r0, [r4]
	ldr r0, [sp, #0xc]
	ldr r3, =_obj_disp_rand
	strh r0, [r4, #2]
	strneh r5, [r4, #8]
	moveq r0, #1
	streqh r0, [r4, #8]
	mov r0, #4
	strh r0, [r4, #6]
	mov r0, #0x20
	strh r0, [r4, #4]
	ldr ip, [r3]
	ldr r1, =0x00196225
	ldr r2, =0x3C6EF35F
	mov r0, r4
	mla r1, ip, r1, r2
	str r1, [r3]
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	ldrh r2, [r4, #4]
	and r1, r1, #7
	add r1, r2, r1
	strh r1, [r4, #4]
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Points that pop up over a place of the screen.
NONMATCH_FUNC SailScoreBonus *SailScoreBonus__CreateScreen(u16 x, u16 y, s32 score, s32 multiplier)
{
#ifdef NON_MATCHING
    Task *task = TaskCreate(SailScoreBonus__Main, NULL, TASK_FLAG_NONE, 1, SAILHUD_PRIORITY, SAILHUD_TASK_GROUP, SailScoreBonus);

    SailScoreBonus *work = TaskGetWork(task, SailScoreBonus);
    TaskInitWork16(work);

    SailHUD__GetScore((u32 *)&work->num1, score, SAILHUD_POINTS_LIMIT);

    work->posX = x;
    work->posY = y;
    if (multiplier != 0)
        work->num2 = multiplier;
    else
        work->num2 = 1;
    work->offsetY   = 4;
    work->lifeTimer = 32;
    work->lifeTimer += ObjDispRand() & 7;

    return work;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0xc
	mov r4, #0x4800
	mov r6, r0
	mov r5, r1
	mov r7, r3
	str r4, [sp]
	mov r3, #3
	str r3, [sp, #4]
	mov r4, #0x10
	ldr r0, =SailScoreBonus__Main
	mov r1, #0
	mov r8, r2
	mov r2, r1
	mov r3, #1
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	mov r1, r4
	mov r2, #0x10
	bl MIi_CpuClear16
	ldr r2, =0x00002710
	mov r1, r8
	add r0, r4, #0xc
	bl SailHUD__GetScore
	strh r6, [r4]
	cmp r7, #0
	strh r5, [r4, #2]
	strneh r7, [r4, #8]
	moveq r0, #1
	streqh r0, [r4, #8]
	mov r0, #4
	strh r0, [r4, #6]
	mov r0, #0x20
	strh r0, [r4, #4]
	ldr r3, =_obj_disp_rand
	ldr r1, =0x00196225
	ldr r5, [r3, #0]
	ldr r2, =0x3C6EF35F
	mov r0, r4
	mla r1, r5, r1, r2
	str r1, [r3]
	mov r1, r1, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	ldrh r2, [r4, #4]
	and r1, r1, #7
	add r1, r2, r1
	strh r1, [r4, #4]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// A number as the HUD draws it: a decimal digit a nibble, the leftmost one lowest. A number as big as the limit is
// shown as the limit less one.
NONMATCH_FUNC void SailHUD__GetScore(u32 *value, u32 score, u32 max)
{
#ifdef NON_MATCHING
    s16 shift = 0;

    if (score >= max)
    {
        if (max == 0)
            score = 0;
        else
            score = max - 1;
    }

    *value = 0;
    if (max >= 100)
    {
        max   = FX_DivS32(max, 10);
        shift = 0;
        while (TRUE)
        {
            if (score >= max)
            {
                u32 digit = FX_DivS32(score, max);
                score -= digit * max;
                *value |= digit << shift;
            }
            shift += 4;
            if (max <= 10)
                break;
            max = FX_DivS32(max, 10);
        }
    }
    *value |= score << shift;

    // the digits came out from the left: swap them end for end
    s32 top  = shift;
    s32 half = shift >> 1;
    for (; shift >= half; shift -= 4)
    {
        u32 digits  = *value;
        s32 other   = top - shift;
        u32 high    = digits & (0xF << shift);
        u32 low     = digits & (0xF << other);
        u32 swapped = ((high >> shift) << other) | ((low >> other) << shift);

        *value = (digits & ~((0xF << shift) | (0xF << other))) | swapped;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r7, r1
	mov r6, r2
	mov r4, r0
	cmp r7, r6
	mov r5, #0
	blo _021749AC
	cmp r6, #0
	moveq r7, r5
	subne r7, r6, #1
_021749AC:
	mov r0, #0
	str r0, [r4]
	cmp r6, #0x64
	blo _02174A24
	mov r0, r6
	mov r1, #0xa
	bl FX_DivS32
	mov r6, r0
	mov r5, #0
	mov r8, #0xa
_021749D4:
	cmp r7, r6
	blo _021749FC
	mov r0, r7
	mov r1, r6
	bl FX_DivS32
	mul r1, r0, r6
	ldr r2, [r4, #0]
	sub r7, r7, r1
	orr r0, r2, r0, lsl r5
	str r0, [r4]
_021749FC:
	add r0, r5, #4
	mov r0, r0, lsl #0x10
	cmp r6, #0xa
	mov r5, r0, asr #0x10
	bls _02174A24
	mov r0, r6
	mov r1, r8
	bl FX_DivS32
	mov r6, r0
	b _021749D4
_02174A24:
	ldr r0, [r4, #0]
	mov r3, r5
	orr r0, r0, r7, lsl r5
	str r0, [r4]
	cmp r5, r5, asr #1
	mov r2, r5, asr #1
	ldmltia sp!, {r4, r5, r6, r7, r8, pc}
	mov r0, #0xf
_02174A44:
	ldr r8, [r4, #0]
	sub r1, r3, r5
	and r6, r8, r0, lsl r5
	and ip, r8, r0, lsl r1
	mov lr, r0, lsl r5
	mov r7, r6, lsr r5
	orr r6, lr, r0, lsl r1
	mov ip, ip, lsr r1
	mov r1, r7, lsl r1
	mvn r6, r6
	and lr, r8, r6
	orr r1, r1, ip, lsl r5
	sub r6, r5, #4
	mov r6, r6, lsl #0x10
	orr r1, lr, r1
	str r1, [r4]
	cmp r2, r6, asr #16
	mov r5, r6, asr #0x10
	ble _02174A44
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Draws a number of the results and the records, in one of the HUD's styles.
NONMATCH_FUNC void SailHUD__Func_2174A94(u32 a1, s16 a2, s16 a3, u16 a4, u16 a5)
{
#ifdef NON_MATCHING
    SailHUD *hud = SailManager__GetWork()->hud;

    switch (a5)
    {
        case SAILHUD_NUMBER_VALUE_TIME:
            SailHUD__DrawTime(hud, a1, a2, a3, a4, SAILHUD_ANI_VALUE_DIGIT, 10, 6, 0);
            break;

        case SAILHUD_NUMBER_RECORD:
            SailHUD__DrawTime(hud, a1, a2, a3, a4, SAILHUD_ANI_SCORE_DIGIT, 8, 5, SAILHUD_PALETTE_COUNT_A);
            break;

        case SAILHUD_NUMBER_RECORD_ALT:
            SailHUD__DrawTime(hud, a1, a2, a3, a4, SAILHUD_ANI_SCORE_DIGIT, 8, 5, SAILHUD_PALETTE_COUNT_B);
            break;

        default:
            SailHUD__DrawResultNumber(hud, a1, a2, a3, a4);
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, lr}
	sub sp, sp, #0x14
	mov r6, r0
	mov r5, r1
	mov r4, r2
	mov r7, r3
	bl SailManager__GetWork
	ldrh r1, [sp, #0x28]
	ldr r0, [r0, #0xa4]
	cmp r1, #4
	beq _02174AEC
	cmp r1, #5
	beq _02174B28
	cmp r1, #6
	beq _02174B64
	mov r1, r6
	mov r2, r5
	mov r3, r4
	str r7, [sp]
	bl SailHUD__DrawResultNumber
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
_02174AEC:
	str r7, [sp]
	mov r1, #0x4c
	str r1, [sp, #4]
	mov r1, #0xa
	str r1, [sp, #8]
	mov ip, #6
	mov r3, r4
	mov r1, r6
	mov r2, r5
	str ip, [sp, #0xc]
	mov r4, #0
	str r4, [sp, #0x10]
	bl SailHUD__DrawTime
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
_02174B28:
	str r7, [sp]
	mov r1, #0x40
	str r1, [sp, #4]
	mov r1, #8
	str r1, [sp, #8]
	mov r1, #5
	str r1, [sp, #0xc]
	ldr ip, =0x0000040A
	mov r1, r6
	mov r2, r5
	mov r3, r4
	str ip, [sp, #0x10]
	bl SailHUD__DrawTime
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
_02174B64:
	str r7, [sp]
	mov r1, #0x40
	mov ip, #5
	str r1, [sp, #4]
	mov r1, #8
	str r1, [sp, #8]
	mov r1, r6
	mov r2, r5
	mov r3, r4
	str ip, [sp, #0xc]
	rsb r4, ip, #0x410
	str r4, [sp, #0x10]
	bl SailHUD__DrawTime
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Shows or hides the combo, which the prompts of the controls cover.
NONMATCH_FUNC void SailHUD__Func_2174BA4(BOOL enabled)
{
#ifdef NON_MATCHING
    SailHUD *hud = SailManager__GetWork()->hud;

    if (enabled)
        hud->flags &= ~SAILHUD_FLAG_NO_COMBO;
    else
        hud->flags |= SAILHUD_FLAG_NO_COMBO;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl SailManager__GetWork
	ldr r1, [r0, #0xa4]
	cmp r4, #0
	ldr r0, [r1, #0]
	bicne r0, r0, #0x200
	orreq r0, r0, #0x200
	str r0, [r1]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Releases the HUD's files, sprites and palettes.
NONMATCH_FUNC void SailHUD__Destructor(Task *task)
{
#ifdef NON_MATCHING
    TaskGetWorkCurrent(SailHUD);
    SailHUD *work = TaskGetWork(task, SailHUD);

    ObjDataRelease(GetObjectDataWork(SAILHUD_FILE_FIX));
    ObjDataRelease(GetObjectDataWork(SAILHUD_FILE_NUMBER));
    if ((work->flags & SAILHUD_FLAG_NO_WEAPONS) == 0)
    {
        ObjDataRelease(GetObjectDataWork(SAILHUD_FILE_SIL_FIX));
        ObjDataRelease(GetObjectDataWork(SAILHUD_FILE_SIL_KEY));
    }
    if ((work->flags & SAILHUD_FLAG_SONAR) != 0)
        ObjDataRelease(GetObjectDataWork(SAILHUD_FILE_SUB));

    for (u16 i = 0; i < SAILHUD_ANIMATOR_COUNT; i++)
    {
        AnimatorSprite *animator = &work->animators[i];

        if (animator->vramPixels != NULL)
        {
            VRAMSystem__FreeSpriteVram(FALSE, animator->vramPixels);
            animator->vramPixels = NULL;
            ObjDrawReleaseSpritePalette(animator->cParam.palette);
        }
    }

    ObjDrawReleaseSprite(SAILHUD_PALETTE_COUNT_A);
    ObjDrawReleaseSprite(SAILHUD_PALETTE_COUNT_B);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	mov r4, r0
	bl GetCurrentTaskWork_
	mov r0, r4
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x26
	bl GetObjectFileWork
	bl ObjDataRelease
	mov r0, #0x27
	bl GetObjectFileWork
	bl ObjDataRelease
	ldr r0, [r4, #0]
	tst r0, #0x40
	bne _02174C20
	mov r0, #0x42
	bl GetObjectFileWork
	bl ObjDataRelease
	mov r0, #0x43
	bl GetObjectFileWork
	bl ObjDataRelease
_02174C20:
	ldr r0, [r4, #0]
	tst r0, #0x400
	beq _02174C38
	mov r0, #0x59
	bl GetObjectFileWork
	bl ObjDataRelease
_02174C38:
	mov r7, #0
	add r6, r4, #0x94
	mov r5, r7
	mov r4, r7
	mov r8, #0x64
_02174C4C:
	mla r9, r7, r8, r6
	ldr r1, [r9, #0x44]
	cmp r1, #0
	beq _02174C74
	mov r0, r5
	bl VRAMSystem__FreeSpriteVram
	str r4, [r9, #0x44]
	ldrh r0, [r9, #0x50]
	and r0, r0, #0xff
	bl ObjDrawReleaseSpritePalette
_02174C74:
	add r0, r7, #1
	mov r0, r0, lsl #0x10
	mov r7, r0, lsr #0x10
	cmp r7, #0x64
	blo _02174C4C
	ldr r0, =0x0000040A
	bl ObjDrawReleaseSprite
	ldr r0, =0x0000040B
	bl ObjDrawReleaseSprite
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Once a frame: take the player's values, move the gauges to them and draw.
NONMATCH_FUNC void SailHUD__Main(void)
{
#ifdef NON_MATCHING
    SailHUD *work = TaskGetWorkCurrent(SailHUD);

    SailManager__GetWork();

    SailHUD__UpdateValues(work);
    SailHUD__UpdateGauges(work);
    SailHUD__UpdateAppearance(work);
    SailHUD__Draw(work);

    work->timer++;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	bl SailManager__GetWork
	mov r0, r4
	bl SailHUD__UpdateValues
	mov r0, r4
	bl SailHUD__UpdateGauges
	mov r0, r4
	bl SailHUD__UpdateAppearance
	mov r0, r4
	bl SailHUD__Draw
	ldrh r0, [r4, #4]
	add r0, r0, #1
	strh r0, [r4, #4]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Loads one of the HUD's sprites and says where it draws.
NONMATCH_FUNC void SailHUD__InitAnimator(SailHUD *work, s32 id, s32 animID, void *sprFile, u8 oamPriority, u8 oamUnknown, u16 flags, s32 a8, s32 a9)
{
#ifdef NON_MATCHING
    AnimatorSprite *animator = &work->animators[id];

    VRAMPixelKey vram = VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(sprFile, animID));
    AnimatorSprite__Init(animator, sprFile, animID, ANIMATOR_FLAG_DISABLE_PALETTES, FALSE, PIXEL_MODE_SPRITE, vram, PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, oamPriority,
                         oamUnknown);
    animator->cParam.palette = ObjDrawAllocSpritePalette(sprFile, animID, flags);
    work->position[id].x     = a8;
    work->position[id].y     = a9;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0x1c
	mov r8, r0
	mov r5, r3
	mov r6, r2
	mov r7, r1
	mov r0, r5
	mov r1, r6
	add r3, r8, #0x94
	mov r2, #0x64
	mla r4, r7, r2, r3
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r1, =0x05000200
	ldrb r0, [sp, #0x38]
	str r1, [sp, #0x10]
	ldrb r1, [sp, #0x3c]
	str r0, [sp, #0x14]
	mov r0, r4
	str r1, [sp, #0x18]
	mov r1, r5
	mov r2, r6
	mov r3, #0x10
	bl AnimatorSprite__Init
	mov r0, r5
	mov r1, r6
	ldrsh r2, [sp, #0x40]
	bl ObjDrawAllocSpritePalette
	strh r0, [r4, #0x50]
	add r0, r8, r7, lsl #3
	add r0, r0, #0x2000
	ldr r2, [sp, #0x44]
	ldr r1, [sp, #0x48]
	str r2, [r0, #0x7dc]
	str r1, [r0, #0x7e0]
	add sp, sp, #0x1c
	ldmia sp!, {r3, r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// The sprites every ship has: the ship's badge, the gauges and the numbers.
NONMATCH_FUNC void SailHUD__InitCommonSprites(SailHUD *work)
{
#ifdef NON_MATCHING
    u16 i;

    void *file = ObjDataLoad(GetObjectDataWork(SAILHUD_FILE_FIX), aSbFixBac, SailManager__GetArchive());

    SailHUD__InitAnimator(work, SAILHUD_ANI_SHIP, (u16)SailManager__GetShipType(), file, 1, 1, SAILHUD_PALETTE_SHIP, 0x2000, 0x2000);
    SailHUD__InitAnimator(work, SAILHUD_ANI_BOOST_ICON, 4, file, 1, 1, SAILHUD_PALETTE_BOOST, 0xA6000, 0x4000);
    if ((work->flags & SAILHUD_FLAG_NO_BOOST) == 0)
        SailHUD__InitAnimator(work, 1, 0x12, file, 1, 2, SAILHUD_PALETTE_BOOST, 0xA6000, 0xD000);
    SailHUD__InitAnimator(work, 2, 0x1C, file, 1, 3, SAILHUD_PALETTE_FRAME, 0, 0);
    SailHUD__InitAnimator(work, 3, 0x1D, file, 1, 3, SAILHUD_PALETTE_FRAME, SailManager__GetShipType() == SHIP_JET ? -0xC000 : 0, 0);
    SailHUD__InitAnimator(work, SAILHUD_ANI_HEALTH_END, 6, file, 1, 2, SAILHUD_PALETTE_HEALTH, 0x24000, 0xF000);
    SailHUD__InitAnimator(work, SAILHUD_ANI_HEALTH_BACK, 7, file, 1, 2, SAILHUD_PALETTE_HEALTH, 0x2C000, 0xF000);
    SailHUD__InitAnimator(work, SAILHUD_ANI_HEALTH_FILL, 8, file, 1, 2, SAILHUD_PALETTE_HEALTH, 0x2C000, 0x10000);
    AnimatorSprite__ProcessAnimationFast(&work->animators[SAILHUD_ANI_HEALTH_FILL]);
    work->animators[SAILHUD_ANI_HEALTH_FILL].flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
    work->animators[SAILHUD_ANI_HEALTH_FILL].animAdvance = FLOAT_TO_FX32(2.0);
    SailHUD__InitAnimator(work, SAILHUD_ANI_HEALTH_PART, 0xB, file, 1, 1, SAILHUD_PALETTE_HEALTH, 0x2C000, 0x10000);
    if ((work->flags & SAILHUD_FLAG_NO_BOOST) == 0)
    {
        SailHUD__InitAnimator(work, SAILHUD_ANI_BOOST_FILL, 0x13, file, 1, 1, SAILHUD_PALETTE_BOOST, 0xAF000, 0xD000);
        SailHUD__InitAnimator(work, SAILHUD_ANI_BOOST_PART, 0x13, file, 1, 1, SAILHUD_PALETTE_BOOST, 0xAF000, 0xD000);
    }

    file = ObjDataLoad(GetObjectDataWork(SAILHUD_FILE_NUMBER), aSbNumberBac, SailManager__GetArchive());

    // the points that pop up: ten digits and their label
    for (i = 0; i <= 10; i++)
    {
        u16 anim                 = i + 0xB;
        AnimatorSprite *animator = &work->animators[SAILHUD_ANI_POINTS_DIGIT + i];

        VRAMPixelKey vram = VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(file, anim));
        AnimatorSprite__Init(animator, file, anim, ANIMATOR_FLAG_DISABLE_PALETTES, FALSE, PIXEL_MODE_SPRITE, vram, PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, SPRITE_PRIORITY_1,
                             SPRITE_ORDER_0);
        animator->cParam.palette = ObjDrawAllocSpritePalette(file, anim, SAILHUD_PALETTE_NUMBER);
        AnimatorSprite__ProcessAnimationFast(animator);
    }

    // the combo's digits
    for (i = 0; i <= 3; i++)
    {
        AnimatorSprite *animator = &work->animators[SAILHUD_ANI_COMBO_DIGIT + i];

        VRAMPixelKey vram = VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(file, 0));
        AnimatorSprite__Init(animator, file, 0, ANIMATOR_FLAG_DISABLE_PALETTES | ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, FALSE, PIXEL_MODE_SPRITE, vram,
                             PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, SPRITE_PRIORITY_1, SPRITE_ORDER_1);
        animator->cParam.palette = ObjDrawAllocSpritePalette(file, 0, SAILHUD_PALETTE_NUMBER);
    }

    AnimatorSprite *aniCombo = &work->animators[SAILHUD_ANI_COMBO_LABEL];
    VRAMPixelKey vramCombo   = VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(file, 0xA));
    AnimatorSprite__Init(aniCombo, file, 0xA, ANIMATOR_FLAG_DISABLE_PALETTES, FALSE, PIXEL_MODE_SPRITE, vramCombo, PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, SPRITE_PRIORITY_1,
                         SPRITE_ORDER_1);
    aniCombo->cParam.palette = ObjDrawAllocSpritePalette(file, 0xA, SAILHUD_PALETTE_NUMBER);
    AnimatorSprite__ProcessAnimationFast(aniCombo);

    // the score's digits
    for (i = 0; i <= 11; i++)
    {
        u16 anim                 = i + 0x16;
        AnimatorSprite *animator = &work->animators[SAILHUD_ANI_SCORE_DIGIT + i];

        VRAMPixelKey vram = VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(file, anim));
        AnimatorSprite__Init(animator, file, anim, ANIMATOR_FLAG_DISABLE_PALETTES, FALSE, PIXEL_MODE_SPRITE, vram, PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, SPRITE_PRIORITY_1,
                             SPRITE_ORDER_1);
        animator->cParam.palette = ObjDrawAllocSpritePalette(file, anim, SAILHUD_PALETTE_NUMBER);
        AnimatorSprite__ProcessAnimationFast(animator);
    }

    // the results' digits
    for (i = 0; i <= 11; i++)
    {
        u16 anim                 = i + 0x24;
        AnimatorSprite *animator = &work->animators[SAILHUD_ANI_VALUE_DIGIT + i];

        VRAMPixelKey vram = VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(file, anim));
        AnimatorSprite__Init(animator, file, anim, ANIMATOR_FLAG_DISABLE_PALETTES, FALSE, PIXEL_MODE_SPRITE, vram, PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, SPRITE_PRIORITY_1,
                             SPRITE_ORDER_1);
        animator->cParam.palette = ObjDrawAllocSpritePalette(file, anim, SAILHUD_PALETTE_VALUE);
        AnimatorSprite__ProcessAnimationFast(animator);
    }

    // the time's digits
    for (i = 0; i <= 11; i++)
    {
        u16 anim                 = i + 0x30;
        AnimatorSprite *animator = &work->animators[SAILHUD_ANI_TIME_DIGIT + i];

        VRAMPixelKey vram = VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(file, anim));
        AnimatorSprite__Init(animator, file, anim, ANIMATOR_FLAG_DISABLE_PALETTES, FALSE, PIXEL_MODE_SPRITE, vram, PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, SPRITE_PRIORITY_1,
                             SPRITE_ORDER_1);
        animator->cParam.palette = ObjDrawAllocSpritePalette(file, anim, SAILHUD_PALETTE_NUMBER);
        AnimatorSprite__ProcessAnimationFast(animator);
    }

    ObjDrawAllocSpritePalette(file, 0x22, SAILHUD_PALETTE_COUNT_A);
    ObjDrawAllocSpritePalette(file, 0x23, SAILHUD_PALETTE_COUNT_B);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x1c
	mov r10, r0
	mov r0, #0x26
	bl GetObjectFileWork
	mov r4, r0
	bl SailManager__GetArchive
	mov r2, r0
	ldr r1, =aSbFixBac
	mov r0, r4
	bl ObjDataLoad
	mov r4, r0
	bl SailManager__GetShipType
	mov r0, r0, lsl #0x10
	mov r2, r0, lsr #0x10
	mov r0, #1
	str r0, [sp]
	str r0, [sp, #4]
	ldr r1, =0x00000402
	mov r0, #0x2000
	str r1, [sp, #8]
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	mov r0, r10
	mov r1, #0
	mov r3, r4
	bl SailHUD__InitAnimator
	mov r0, #1
	str r0, [sp]
	str r0, [sp, #4]
	ldr r1, =0x00000404
	mov r0, #0xa6000
	str r1, [sp, #8]
	str r0, [sp, #0xc]
	mov r0, #0x4000
	str r0, [sp, #0x10]
	mov r0, r10
	mov r1, #8
	mov r2, #4
	mov r3, r4
	bl SailHUD__InitAnimator
	ldr r0, [r10, #0]
	tst r0, #0x20
	bne _02174E80
	mov r1, #1
	str r1, [sp]
	mov r2, #2
	ldr r0, =0x00000404
	str r2, [sp, #4]
	str r0, [sp, #8]
	mov r2, #0xa6000
	mov r0, r10
	mov r3, r4
	str r2, [sp, #0xc]
	mov r5, #0xd000
	mov r2, #0x12
	str r5, [sp, #0x10]
	bl SailHUD__InitAnimator
_02174E80:
	mov r0, #1
	str r0, [sp]
	mov r1, #3
	str r1, [sp, #4]
	ldr r0, =0x00000405
	mov r5, #0
	str r0, [sp, #8]
	str r5, [sp, #0xc]
	mov r0, r10
	mov r3, r4
	mov r1, #2
	mov r2, #0x1c
	str r5, [sp, #0x10]
	bl SailHUD__InitAnimator
	bl SailManager__GetShipType
	cmp r0, #0
	subeq r5, r5, #0xc000
	mov r0, #1
	str r0, [sp]
	mov r1, #3
	ldr r0, =0x00000405
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r5, [sp, #0xc]
	mov r5, #0
	mov r0, r10
	mov r3, r4
	mov r2, #0x1d
	str r5, [sp, #0x10]
	bl SailHUD__InitAnimator
	mov r0, #1
	str r0, [sp]
	mov r1, #2
	str r1, [sp, #4]
	ldr r0, =0x00000403
	mov r1, #0x24000
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	mov r5, #0xf000
	mov r0, r10
	mov r3, r4
	mov r1, #4
	mov r2, #6
	str r5, [sp, #0x10]
	bl SailHUD__InitAnimator
	mov r0, #1
	str r0, [sp]
	mov r1, #2
	str r1, [sp, #4]
	ldr r0, =0x00000403
	mov r1, #0x2c000
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	mov r2, r5
	str r2, [sp, #0x10]
	mov r0, r10
	mov r3, r4
	mov r1, #5
	mov r2, #7
	bl SailHUD__InitAnimator
	mov r0, #1
	str r0, [sp]
	mov r0, #2
	str r0, [sp, #4]
	ldr r1, =0x00000403
	mov r0, #0x2c000
	str r1, [sp, #8]
	str r0, [sp, #0xc]
	mov r0, #0x10000
	str r0, [sp, #0x10]
	mov r0, r10
	mov r1, #6
	mov r2, #8
	mov r3, r4
	bl SailHUD__InitAnimator
	mov r1, #0
	add r0, r10, #0x2ec
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, [r10, #0x328]
	mov r0, #0x2000
	orr r1, r1, #4
	str r1, [r10, #0x328]
	str r0, [r10, #0x324]
	mov r0, #1
	str r0, [sp]
	str r0, [sp, #4]
	ldr r1, =0x00000403
	mov r0, #0x2c000
	str r1, [sp, #8]
	str r0, [sp, #0xc]
	mov r0, #0x10000
	str r0, [sp, #0x10]
	mov r0, r10
	mov r1, #7
	mov r2, #0xb
	mov r3, r4
	bl SailHUD__InitAnimator
	ldr r0, [r10, #0]
	tst r0, #0x20
	bne _02175084
	mov r1, #1
	str r1, [sp]
	str r1, [sp, #4]
	ldr r0, =0x00000404
	mov r1, #0xaf000
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	mov r5, #0xd000
	mov r0, r10
	mov r3, r4
	mov r1, #9
	mov r2, #0x13
	str r5, [sp, #0x10]
	bl SailHUD__InitAnimator
	mov r1, #1
	str r1, [sp]
	str r1, [sp, #4]
	ldr r0, =0x00000404
	mov r3, r4
	str r0, [sp, #8]
	mov r1, #0xaf000
	str r1, [sp, #0xc]
	mov r4, r5
	mov r0, r10
	mov r1, #0xa
	mov r2, #0x13
	str r4, [sp, #0x10]
	bl SailHUD__InitAnimator
_02175084:
	mov r0, #0x27
	bl GetObjectFileWork
	mov r4, r0
	bl SailManager__GetArchive
	mov r2, r0
	ldr r1, =aSbNumberBac
	mov r0, r4
	bl ObjDataLoad
	mov r7, #0
	ldr r11, =0x05000200
	mov r8, r0
	add r5, r10, #0x94
	mov r4, r7
_021750B8:
	add r0, r7, #0xb
	mov r0, r0, lsl #0x10
	mov r6, r0, lsr #0x10
	add r1, r7, #0x30
	mov r0, #0x64
	mla r9, r1, r0, r5
	mov r0, r8
	mov r1, r6
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	str r4, [sp]
	str r4, [sp, #4]
	str r0, [sp, #8]
	str r4, [sp, #0xc]
	str r11, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	mov r0, r9
	mov r1, r8
	mov r2, r6
	mov r3, #0x10
	str r4, [sp, #0x18]
	bl AnimatorSprite__Init
	ldr r2, =0x00000406
	mov r1, r6
	mov r0, r8
	bl ObjDrawAllocSpritePalette
	mov r1, #0
	strh r0, [r9, #0x50]
	mov r0, r9
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r7, #1
	mov r0, r0, lsl #0x10
	mov r7, r0, lsr #0x10
	cmp r7, #0xa
	bls _021750B8
	mov r9, #0
	ldr r4, =0x05000200
	add r6, r10, #0x94
	mov r5, r9
	mov r11, #1
_02175168:
	add r1, r9, #0x3b
	mov r0, #0x64
	mla r7, r1, r0, r6
	mov r0, r8
	mov r1, #0
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	str r5, [sp]
	str r5, [sp, #4]
	str r0, [sp, #8]
	str r5, [sp, #0xc]
	str r4, [sp, #0x10]
	str r11, [sp, #0x14]
	mov r0, r7
	mov r1, r8
	mov r2, r5
	mov r3, #0x810
	str r11, [sp, #0x18]
	bl AnimatorSprite__Init
	ldr r2, =0x00000406
	mov r0, r8
	mov r1, #0
	bl ObjDrawAllocSpritePalette
	strh r0, [r7, #0x50]
	add r0, r9, #1
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
	cmp r9, #3
	bls _02175168
	add r2, r10, #0x930
	mov r0, r8
	mov r1, #0xa
	add r4, r2, #0x1000
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r0, =0x05000200
	mov r2, #1
	str r0, [sp, #0x10]
	str r2, [sp, #0x14]
	str r2, [sp, #0x18]
	mov r0, r4
	mov r1, r8
	mov r2, #0xa
	mov r3, #0x10
	bl AnimatorSprite__Init
	mov r1, #0xa
	mov r0, r8
	add r2, r1, #0x3fc
	bl ObjDrawAllocSpritePalette
	mov r1, #0
	strh r0, [r4, #0x50]
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r7, #0
	ldr r11, =0x05000200
	add r5, r10, #0x94
	mov r4, r7
_02175274:
	add r0, r7, #0x16
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
	add r1, r7, #0x40
	mov r0, #0x64
	mla r6, r1, r0, r5
	mov r0, r8
	mov r1, r9
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	str r4, [sp]
	str r4, [sp, #4]
	str r0, [sp, #8]
	str r4, [sp, #0xc]
	str r11, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r6
	mov r1, r8
	mov r2, r9
	mov r3, #0x10
	bl AnimatorSprite__Init
	ldr r2, =0x00000406
	mov r1, r9
	mov r0, r8
	bl ObjDrawAllocSpritePalette
	mov r1, #0
	strh r0, [r6, #0x50]
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r7, #1
	mov r0, r0, lsl #0x10
	mov r7, r0, lsr #0x10
	cmp r7, #0xb
	bls _02175274
	mov r7, #0
	ldr r11, =0x05000200
	add r5, r10, #0x94
	mov r4, r7
_02175320:
	add r0, r7, #0x24
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
	add r1, r7, #0x4c
	mov r0, #0x64
	mla r6, r1, r0, r5
	mov r0, r8
	mov r1, r9
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	str r4, [sp]
	str r4, [sp, #4]
	str r0, [sp, #8]
	str r4, [sp, #0xc]
	str r11, [sp, #0x10]
	mov r0, #1
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r6
	mov r1, r8
	mov r2, r9
	mov r3, #0x10
	bl AnimatorSprite__Init
	ldr r2, =0x00000407
	mov r1, r9
	mov r0, r8
	bl ObjDrawAllocSpritePalette
	mov r1, #0
	strh r0, [r6, #0x50]
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r7, #1
	mov r0, r0, lsl #0x10
	mov r7, r0, lsr #0x10
	cmp r7, #0xb
	bls _02175320
	mov r9, #0
	ldr r4, =0x05000200
	add r6, r10, #0x94
	mov r5, r9
	mov r11, #1
_021753D0:
	add r0, r9, #0x30
	mov r0, r0, lsl #0x10
	mov r10, r0, lsr #0x10
	add r2, r9, #0x58
	mov r1, #0x64
	mla r7, r2, r1, r6
	mov r0, r8
	mov r1, r10
	bl Sprite__GetSpriteSize2FromAnim
	mov r1, r0
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	str r5, [sp]
	str r5, [sp, #4]
	str r0, [sp, #8]
	str r5, [sp, #0xc]
	str r4, [sp, #0x10]
	str r11, [sp, #0x14]
	mov r0, r7
	mov r1, r8
	mov r2, r10
	mov r3, #0x10
	str r11, [sp, #0x18]
	bl AnimatorSprite__Init
	ldr r2, =0x00000406
	mov r1, r10
	mov r0, r8
	bl ObjDrawAllocSpritePalette
	mov r1, #0
	strh r0, [r7, #0x50]
	mov r0, r7
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r9, #1
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
	cmp r9, #0xb
	bls _021753D0
	mov r1, #0x22
	mov r0, r8
	add r2, r1, #0x3e8
	bl ObjDrawAllocSpritePalette
	mov r1, #0x23
	mov r0, r8
	add r2, r1, #0x3e8
	bl ObjDrawAllocSpritePalette
	add sp, sp, #0x1c
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// The weapons of the ships that have them: their icons, ammunition, keys and cooldown bars.
NONMATCH_FUNC void SailHUD__InitBoatSprites(SailHUD *work)
{
#ifdef NON_MATCHING
    u16 i;

    if ((work->flags & SAILHUD_FLAG_NO_WEAPONS) != 0)
        return;

    void *file = ObjDataLoad(GetObjectDataWork(SAILHUD_FILE_SIL_FIX), aSbSilFixBac, SailManager__GetArchive());

    for (i = 0; i < 3; i++)
    {
        SailHUD__InitAnimator(work, (u16)(SAILHUD_ANI_WEAPON + i), 0, file, 1, 1, SAILHUD_PALETTE_WEAPON, 0x2A000 + i * 0x3A000, 0xA8000);
        work->animators[SAILHUD_ANI_WEAPON + i].flags |= ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK;
    }

    SailHUD__InitAnimator(work, SAILHUD_ANI_SELECT, 0x13, file, 1, 1, SAILHUD_PALETTE_SELECT, 0x2A000, 0xA8000);
    for (i = 0; i <= 6; i++)
        SailHUD__InitAnimator(work, (u16)(SAILHUD_ANI_BULLET + i), 2, file, 1, 1, SAILHUD_PALETTE_AMMO, 0x31000 + i * 0x7000, 0xAB000);
    work->position[SAILHUD_ANI_SHOT].x = 0x31000;
    SailHUD__InitAnimator(work, SAILHUD_ANI_BULLET_FRAME, 4, file, 1, 1, SAILHUD_PALETTE_AMMO, 0x2D000, 0xAB000);
    for (i = 0; i <= 2; i++)
    {
        SailHUD__InitAnimator(work, (u16)(SAILHUD_ANI_SHELL + i), 5, file, 1, 1, SAILHUD_PALETTE_AMMO, 0x68000 + (i << 16), 0xAC000);
        work->animators[SAILHUD_ANI_SHELL + i].animAdvance = FLOAT_TO_FX32(2.0);
    }
    SailHUD__InitAnimator(work, SAILHUD_ANI_TORPEDO_FRAME, 7, file, 1, 1, SAILHUD_PALETTE_AMMO, 0xA4000, 0xAC000);
    SailHUD__InitAnimator(work, 29, 0xA, file, 1, 1, SAILHUD_PALETTE_BAR, 0xB7000, 0xAC000);
    work->animators[29].flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
    SailHUD__InitAnimator(work, SAILHUD_ANI_TORPEDO_LAST, 9, file, 1, 1, SAILHUD_PALETTE_BAR, 0xB6000, 0xAC000);

    AnimatorSprite *aniTorpedo = &work->animators[SAILHUD_ANI_TORPEDO_BAR];
    VRAMPixelKey vram          = VRAMSystem__AllocSpriteVram(FALSE, Sprite__GetSpriteSize2FromAnim(file, 0xB) * 3); // three states side by side
    AnimatorSprite__Init(aniTorpedo, file, 0xB, ANIMATOR_FLAG_DISABLE_PALETTES, FALSE, PIXEL_MODE_SPRITE, vram, PALETTE_MODE_SPRITE, VRAM_OBJ_PLTT, SPRITE_PRIORITY_1,
                         SPRITE_ORDER_1);
    aniTorpedo->cParam.palette                  = ObjDrawAllocSpritePalette(file, 0xB, SAILHUD_PALETTE_BAR);
    work->position[SAILHUD_ANI_TORPEDO_BAR].x = 0xB7000;
    work->position[SAILHUD_ANI_TORPEDO_BAR].y = 0xAC000;

    SailHUD__InitAnimator(work, SAILHUD_ANI_COOLING, 0x1E, file, 1, 1, SAILHUD_PALETTE_SELECT, 0x2A000, 0xA8000);
    SailHUD__InitAnimator(work, SAILHUD_ANI_COOLED, 0x1F, file, 1, 1, SAILHUD_PALETTE_SELECT, 0x2A000, 0xA8000);
    // the positions of the bar's pieces are in whole units of fx32, unlike the others'
    for (i = 0; i < 10; i++)
        SailHUD__InitAnimator(work, (u16)(SAILHUD_ANI_BAR_EMPTY + i), (u16)(0x20 + i), file, 1, 1, SAILHUD_PALETTE_SELECT, 0x2E000 + i * 8, 0xAA000);

    file = ObjDataLoad(GetObjectDataWork(SAILHUD_FILE_SIL_KEY), aSbSilKeyBac, SailManager__GetArchive());
    for (i = 0; i < 3; i++)
    {
        SailHUD__InitAnimator(work, (u16)(SAILHUD_ANI_KEY + i), i, file, 1, 1, SAILHUD_PALETTE_AMMO, 0x2F000 + i * 0x3A000, 0xA8000);
        work->animators[SAILHUD_ANI_KEY + i].flags |= ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x1c
	mov r10, r0
	ldr r0, [r10, #0]
	tst r0, #0x40
	addne sp, sp, #0x1c
	ldmneia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r0, #0x42
	bl GetObjectFileWork
	mov r4, r0
	bl SailManager__GetArchive
	mov r2, r0
	ldr r1, =aSbSilFixBac
	mov r0, r4
	bl ObjDataLoad
	ldr r5, =0x00000414
	mov r7, r0
	mov r8, #0
	add r4, r10, #0x94
	mov r6, #1
	mov r11, #0xa8000
_02175508:
	mov r0, #0x3a000
	mul r0, r8, r0
	str r6, [sp]
	str r6, [sp, #4]
	add r9, r8, #0xb
	mov r1, r9, lsl #0x10
	str r5, [sp, #8]
	add r0, r0, #0x2a000
	str r0, [sp, #0xc]
	mov r0, r10
	mov r2, #0
	mov r1, r1, lsr #0x10
	mov r3, r7
	str r11, [sp, #0x10]
	bl SailHUD__InitAnimator
	mov r0, #0x64
	mla r2, r9, r0, r4
	add r0, r8, #1
	ldr r1, [r2, #0x3c]
	mov r0, r0, lsl #0x10
	orr r1, r1, #0x800
	mov r8, r0, lsr #0x10
	str r1, [r2, #0x3c]
	cmp r8, #3
	blo _02175508
	mov r1, #1
	str r1, [sp]
	str r1, [sp, #4]
	ldr r0, =0x00000416
	mov r1, #0x2a000
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	mov r4, #0xa8000
	mov r0, r10
	mov r3, r7
	mov r1, #0x20
	mov r2, #0x13
	str r4, [sp, #0x10]
	bl SailHUD__InitAnimator
	ldr r6, =0x00000415
	mov r9, #0
	mov r8, #1
	mov r5, #0xab000
	mov r11, #2
	mov r4, #0x7000
_021755BC:
	mul r2, r9, r4
	str r8, [sp]
	str r8, [sp, #4]
	add r0, r9, #0x11
	mov r1, r0, lsl #0x10
	str r6, [sp, #8]
	add r0, r2, #0x31000
	str r0, [sp, #0xc]
	mov r0, r10
	mov r2, r11
	mov r3, r7
	mov r1, r1, lsr #0x10
	str r5, [sp, #0x10]
	bl SailHUD__InitAnimator
	add r0, r9, #1
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
	cmp r9, #6
	bls _021755BC
	add r0, r10, #0x2000
	mov r1, #0x31000
	str r1, [r0, #0x894]
	mov r1, #1
	str r1, [sp]
	str r1, [sp, #4]
	ldr r0, =0x00000415
	mov r1, #0x2d000
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	mov r4, #0xab000
	mov r0, r10
	mov r3, r7
	mov r1, #0x18
	mov r2, #4
	str r4, [sp, #0x10]
	bl SailHUD__InitAnimator
	ldr r5, =0x00000415
	mov r9, #0
	mov r6, #1
	mov r4, #0xac000
	mov r11, #0x2000
_02175660:
	str r6, [sp]
	str r6, [sp, #4]
	add r8, r9, #0x19
	mov r0, r9, lsl #0x10
	mov r1, r8, lsl #0x10
	str r5, [sp, #8]
	add r0, r0, #0x68000
	str r0, [sp, #0xc]
	mov r0, r10
	mov r2, #5
	mov r3, r7
	mov r1, r1, lsr #0x10
	str r4, [sp, #0x10]
	bl SailHUD__InitAnimator
	mov r0, #0x64
	mla r1, r8, r0, r10
	add r0, r9, #1
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
	str r11, [r1, #0xcc]
	cmp r9, #2
	bls _02175660
	mov r1, #1
	str r1, [sp]
	str r1, [sp, #4]
	ldr r0, =0x00000415
	mov r1, #0xa4000
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	mov r4, #0xac000
	mov r0, r10
	mov r3, r7
	mov r1, #0x1c
	mov r2, #7
	str r4, [sp, #0x10]
	bl SailHUD__InitAnimator
	mov r1, #1
	str r1, [sp]
	str r1, [sp, #4]
	ldr r0, =0x00000413
	mov r1, #0xb7000
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	mov r0, r10
	mov r3, r7
	mov r1, #0x1d
	mov r2, #0xa
	str r4, [sp, #0x10]
	bl SailHUD__InitAnimator
	add r0, r10, #0x3e8
	ldr r2, [r0, #0x83c]
	mov r1, #1
	orr r2, r2, #4
	str r2, [r0, #0x83c]
	str r1, [sp]
	str r1, [sp, #4]
	ldr r0, =0x00000413
	mov r1, #0xb6000
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	mov r2, r4
	str r2, [sp, #0x10]
	mov r0, r10
	mov r3, r7
	mov r1, #0x1e
	mov r2, #9
	bl SailHUD__InitAnimator
	mov r0, r7
	mov r1, #0xb
	add r4, r10, #0xcb0
	bl Sprite__GetSpriteSize2FromAnim
	add r1, r0, r0, lsl #1
	mov r0, #0
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0
	str r1, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	ldr r1, =0x05000200
	mov r0, #1
	str r1, [sp, #0x10]
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, r4
	mov r1, r7
	mov r2, #0xb
	mov r3, #0x10
	bl AnimatorSprite__Init
	ldr r2, =0x00000413
	mov r0, r7
	mov r1, #0xb
	bl ObjDrawAllocSpritePalette
	strh r0, [r4, #0x50]
	add r0, r10, #0x2000
	mov r1, #0xb7000
	str r1, [r0, #0x8d4]
	mov r1, #0xac000
	str r1, [r0, #0x8d8]
	mov r1, #1
	str r1, [sp]
	str r1, [sp, #4]
	ldr r0, =0x00000416
	mov r1, #0x2a000
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	mov r4, #0xa8000
	mov r0, r10
	mov r3, r7
	mov r1, #0x21
	mov r2, #0x1e
	str r4, [sp, #0x10]
	bl SailHUD__InitAnimator
	mov r1, #1
	str r1, [sp]
	str r1, [sp, #4]
	ldr r0, =0x00000416
	mov r1, #0x2a000
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	mov r0, r10
	mov r3, r7
	mov r1, #0x22
	mov r2, #0x1f
	str r4, [sp, #0x10]
	bl SailHUD__InitAnimator
	ldr r5, =0x00000416
	mov r8, #0
	mov r6, #1
	mov r4, #0xaa000
_02175868:
	str r6, [sp]
	str r6, [sp, #4]
	mov r3, r8, lsl #3
	add r1, r8, #0x23
	add r0, r8, #0x20
	mov r1, r1, lsl #0x10
	mov r2, r0, lsl #0x10
	str r5, [sp, #8]
	add r0, r3, #0x2e000
	str r0, [sp, #0xc]
	mov r0, r10
	mov r3, r7
	mov r1, r1, lsr #0x10
	mov r2, r2, lsr #0x10
	str r4, [sp, #0x10]
	bl SailHUD__InitAnimator
	add r0, r8, #1
	mov r0, r0, lsl #0x10
	mov r8, r0, lsr #0x10
	cmp r8, #0xa
	blo _02175868
	mov r0, #0x43
	bl GetObjectFileWork
	mov r4, r0
	bl SailManager__GetArchive
	mov r2, r0
	ldr r1, =aSbSilKeyBac
	mov r0, r4
	bl ObjDataLoad
	ldr r5, =0x00000415
	mov r8, r0
	mov r9, #0
	add r4, r10, #0x94
	mov r6, #1
	mov r11, #0xa8000
_021758F4:
	mov r0, #0x3a000
	mul r0, r9, r0
	str r6, [sp]
	str r6, [sp, #4]
	add r7, r9, #0xe
	mov r1, r7, lsl #0x10
	str r5, [sp, #8]
	add r0, r0, #0x2f000
	str r0, [sp, #0xc]
	mov r0, r10
	mov r2, r9
	mov r3, r8
	mov r1, r1, lsr #0x10
	str r11, [sp, #0x10]
	bl SailHUD__InitAnimator
	mov r0, #0x64
	mla r2, r7, r0, r4
	add r0, r9, #1
	ldr r1, [r2, #0x3c]
	mov r0, r0, lsl #0x10
	orr r1, r1, #0x800
	mov r9, r0, lsr #0x10
	str r1, [r2, #0x3c]
	cmp r9, #3
	blo _021758F4
	add sp, sp, #0x1c
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// The submarine's sonar.
NONMATCH_FUNC void SailHUD__InitSubmarineSprites(SailHUD *work)
{
#ifdef NON_MATCHING
    if ((work->flags & SAILHUD_FLAG_SONAR) == 0)
        return;

    void *file = ObjDataLoad(GetObjectDataWork(SAILHUD_FILE_SUB), aSbFixSubBpmBac, SailManager__GetArchive());

    SailHUD__InitAnimator(work, SAILHUD_ANI_SONAR, 0, file, 1, 1, SAILHUD_PALETTE_SONAR, 0x10000, 0xAC000);
    AnimatorSprite *animator = &work->animators[SAILHUD_ANI_SONAR];
    animator->flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
    animator->flags |= ANIMATOR_FLAG_USE_FRAME_REMAINDER;
    animator->animAdvance = 0;

    SailHUD__InitAnimator(work, SAILHUD_ANI_SONAR_FRAME, 1, file, 1, 1, SAILHUD_PALETTE_SONAR_FRAME, 0, 0x90000);
#else
    // clang-format off
	stmdb sp!, {r4, r5, lr}
	sub sp, sp, #0x14
	mov r4, r0
	ldr r0, [r4, #0]
	tst r0, #0x400
	addeq sp, sp, #0x14
	ldmeqia sp!, {r4, r5, pc}
	mov r0, #0x59
	bl GetObjectFileWork
	mov r5, r0
	bl SailManager__GetArchive
	mov r2, r0
	ldr r1, =aSbFixSubBpmBac
	mov r0, r5
	bl ObjDataLoad
	mov r5, r0
	mov r0, #1
	str r0, [sp]
	str r0, [sp, #4]
	ldr r1, =0x0000040D
	mov r0, #0x10000
	str r1, [sp, #8]
	str r0, [sp, #0xc]
	mov r0, #0xac000
	str r0, [sp, #0x10]
	mov r0, r4
	mov r1, #0x2e
	mov r2, #0
	mov r3, r5
	bl SailHUD__InitAnimator
	add r0, r4, #0x28c
	add r2, r0, #0x1000
	ldr r1, [r2, #0x3c]
	mov r0, r4
	orr r1, r1, #4
	orr r1, r1, #0x2000
	str r1, [r2, #0x3c]
	mov ip, #0
	str ip, [r2, #0x38]
	mov r2, #1
	str r2, [sp]
	ldr r4, =0x0000040E
	str r2, [sp, #4]
	str r4, [sp, #8]
	mov r1, #0x90000
	str ip, [sp, #0xc]
	str r1, [sp, #0x10]
	mov r3, r5
	mov r1, #0x2f
	bl SailHUD__InitAnimator
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, pc}
// clang-format on
#endif
}

// Takes the player's values into the HUD, and changes the sprites that show them.
NONMATCH_FUNC void SailHUD__UpdateValues(SailHUD *work)
{
#ifdef NON_MATCHING
    u16 i;
    SailPlayer *player = NULL;

    StageTask *playerTask = SailManager__GetWork()->sailPlayer;
    SailManager *manager  = SailManager__GetWork();
    if (playerTask != NULL)
        player = GetStageTaskWorker(playerTask, SailPlayer);
    if (player == NULL)
        return;

    work->healthPrev = work->health;
    work->health     = player->health;
    if ((work->flags & SAILHUD_FLAG_CHARGE_GAUGE) != 0)
        work->boost = player->chargeTimer;
    else
        work->boost = player->boost;

    if (work->healthPrev != work->health && work->healthPrev > work->health)
    {
        work->trailDelay = 32;
        work->shakeTimer = 16;
    }

    if ((work->flags & SAILHUD_FLAG_INITIALIZED) == 0)
    {
        work->shownHealth = work->health;
        work->healthTrail = work->health;
        work->shownBoost  = work->boost;
        work->flags |= SAILHUD_FLAG_INITIALIZED;
    }

    SailHUD__GetScore(&work->comboDigits, player->scoreComboCurrent, SAILHUD_COMBO_LIMIT);
    SailHUD__GetScore(&work->scoreDigits, player->score, SAILHUD_SCORE_LIMIT);
    if ((work->flags & SAILHUD_FLAG_NO_TIME) == 0)
        GetSailUnknownValue(&work->time, manager->stageTimer);

    if ((work->flags & SAILHUD_FLAG_NO_WEAPONS) == 0)
    {
        if (work->selectedWeapon != player->selectedWeapon)
        {
            for (i = 0; i < 3; i++)
                AnimatorSprite__SetAnimation(&work->animators[SAILHUD_ANI_WEAPON + i], player->selectedWeapon == i ? 0 : 1);
            AnimatorSprite__SetAnimation(&work->animators[SAILHUD_ANI_SELECT], 0x13);
            work->position[SAILHUD_ANI_SELECT].x = 0x2A000 + player->selectedWeapon * 0x3A000;
            work->position[SAILHUD_ANI_SELECT].y = 0xA8000;
            work->selectedWeapon                 = player->selectedWeapon;
        }

        for (i = 0; i < 3; i++)
        {
            if (player->selectedWeapon == i)
                work->weaponSlide[i] = ObjShiftSet(work->weaponSlide[i], 0, 2, 0, 0x400);
            else
                work->weaponSlide[i] = ObjShiftSet(work->weaponSlide[i], 0xE000, 2, 0, 0x400);
        }

        if (work->weaponAmmo[0] != player->weaponAmmo[0])
        {
            for (i = 0; i <= 5; i++)
                work->nudge[i].x = 0x7000;

            if (work->weaponAmmo[0] > player->weaponAmmo[0])
            {
                AnimatorSprite__SetAnimation(&work->animators[SAILHUD_ANI_SHOT], 3);
                work->ammoUseTimer = 5;
                work->nudge[6].y   = 0;
            }
        }

        if (work->weaponReadyTimer[0] == 0)
        {
            for (i = 0; i <= 5; i++)
                work->nudge[i].x = ObjSpdDownSet(work->nudge[i].x, 0x2000);

            if (work->ammoUseTimer != 0)
            {
                work->nudge[6].y -= 0x2000;
                work->ammoUseTimer--;
            }
        }
        work->weaponAmmo[0] = player->weaponAmmo[0];

        if (work->weaponAmmo[1] < player->weaponAmmo[1])
        {
            for (i = 0; i <= 2; i++)
                AnimatorSprite__SetAnimation(&work->animators[SAILHUD_ANI_SHELL + i], 5);
        }
        else if (work->weaponAmmo[1] > player->weaponAmmo[1])
        {
            u16 shell = (work->weaponAmmo[1] >> FX32_SHIFT) - 1;
            AnimatorSprite__SetAnimation(&work->animators[SAILHUD_ANI_SHELL + shell], 6);
        }
        work->weaponAmmo[1] = player->weaponAmmo[1];

        if (work->weaponAmmo[2] != player->weaponAmmo[2])
        {
            AnimatorSprite *animator = &work->animators[SAILHUD_ANI_TORPEDO_FRAME];

            if (work->weaponAmmo[2] > player->weaponAmmo[2])
            {
                if (animator->animID == 7)
                {
                    AnimatorSprite__SetAnimation(animator, 8);
                    animator->flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
                    animator->animAdvance = FLOAT_TO_FX32(2.0);
                }
            }
            else
            {
                if (animator->animID == 8)
                {
                    AnimatorSprite__SetAnimation(animator, 7);
                    animator->flags &= ~ANIMATOR_FLAG_DISABLE_LOOPING;
                }
            }

            work->weaponAmmo[2] = player->weaponAmmo[2];
            work->torpedoBars   = FX_DivS32(work->weaponAmmo[2], 0xAA);
            if (work->weaponAmmo[2] != 0 && work->torpedoBars == 0)
                work->torpedoBars++;
        }

        for (i = 0; i < 3; i++)
        {
            u32 previous = work->weaponCooldown[i];

            if (previous != player->weaponCooldown[i])
            {
                // the bars show the value of the frame before
                switch (i)
                {
                    case 0:
                        work->cooldownBars[0] = FX_DivS32(previous, 0x200);
                        break;

                    case 1:
                        work->cooldownBars[1] = FX_DivS32(previous, 0x100);
                        break;

                    case 2:
                        work->cooldownBars[2] = FX_DivS32(previous, 0x55);
                        break;
                }
            }

            work->weaponCooldown[i] = player->weaponCooldown[i];
            if (previous != 0 && work->weaponCooldown[i] == 0)
                work->weaponReadyTimer[i] = 8;
            if (work->weaponReadyTimer[i] != 0)
                work->weaponReadyTimer[i]--;
        }
    }

    if ((work->flags & SAILHUD_FLAG_CHARGE_GAUGE) != 0)
    {
        //? SailHUD__Init*Sprites never set up this animator for the hovercraft (it has no weapons): it is only
        //? changed if the player's task sets userFlag 0x2000, or back after that
        AnimatorSprite *animator = &work->animators[SAILHUD_ANI_CHARGE];

        if ((playerTask->userFlag & 0x2000) != 0)
        {
            if (animator->animID != 1)
                AnimatorSprite__SetAnimation(animator, 1);
        }
        else
        {
            if (animator->animID != 0)
                AnimatorSprite__SetAnimation(animator, 0);
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #8
	mov r10, r0
	bl SailManager__GetWork
	ldr r0, [r0, #0x70]
	mov r8, #0
	str r0, [sp, #4]
	bl SailManager__GetWork
	mov r4, r0
	ldr r0, [sp, #4]
	cmp r0, #0
	ldrne r8, [r0, #0x124]
	cmp r8, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, [r10, #0x10]
	str r0, [r10, #0x14]
	ldr r0, [r8, #0x1b8]
	str r0, [r10, #0x10]
	ldr r0, [r10, #0]
	tst r0, #0x100
	ldrne r0, [r8, #0x1fc]
	ldreq r0, [r8, #0x1bc]
	str r0, [r10, #0x18]
	ldr r1, [r10, #0x10]
	ldr r0, [r10, #0x14]
	cmp r0, r1
	beq _02175ADC
	ble _02175ADC
	mov r0, #0x20
	strh r0, [r10, #0x30]
	mov r0, #0x10
	strh r0, [r10, #0x32]
_02175ADC:
	ldr r0, [r10, #0]
	tst r0, #1
	bne _02175B0C
	ldr r0, [r10, #0x10]
	str r0, [r10, #8]
	ldr r0, [r10, #0x10]
	str r0, [r10, #0x28]
	ldr r0, [r10, #0x18]
	str r0, [r10, #0xc]
	ldr r0, [r10, #0]
	orr r0, r0, #1
	str r0, [r10]
_02175B0C:
	add r0, r8, #0x100
	ldrh r1, [r0, #0xc4]
	add r0, r10, #0x78
	mov r2, #0x3e8
	bl SailHUD__GetScore
	ldr r1, [r8, #0x1a8]
	ldr r2, =0x05F5E100
	add r0, r10, #0x88
	bl SailHUD__GetScore
	ldr r0, [r10, #0]
	tst r0, #0x80
	bne _02175B48
	ldr r1, [r4, #0x20]
	add r0, r10, #0x90
	bl GetSailUnknownValue
_02175B48:
	ldr r0, [r10, #0]
	tst r0, #0x40
	bne _02175F3C
	add r5, r8, #0x200
	ldrh r1, [r10, #0x34]
	ldrh r0, [r5, #0xe]
	cmp r1, r0
	beq _02175BEC
	mov r9, #0
	add r7, r10, #0x94
	mov r11, r9
	mov r6, #1
	mov r4, #0x64
_02175B7C:
	add r1, r9, #0xb
	mul r2, r1, r4
	ldrh r0, [r5, #0xe]
	mov r1, r6
	cmp r0, r9
	moveq r1, r11
	add r0, r7, r2
	bl AnimatorSprite__SetAnimation
	add r0, r9, #1
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
	cmp r9, #3
	blo _02175B7C
	add r0, r10, #0x114
	add r0, r0, #0xc00
	mov r1, #0x13
	bl AnimatorSprite__SetAnimation
	add r2, r8, #0x200
	ldrh r3, [r2, #0xe]
	mov r0, #0x3a000
	add r1, r10, #0x2000
	mul r0, r3, r0
	add r0, r0, #0x2a000
	str r0, [r1, #0x8dc]
	mov r0, #0xa8000
	str r0, [r1, #0x8e0]
	ldrh r0, [r2, #0xe]
	strh r0, [r10, #0x34]
_02175BEC:
	mov r5, #0x400
	mov r9, #0
	add r4, r8, #0x200
	mov r11, #0xe000
	mov r7, r5
	mov r6, #2
_02175C04:
	ldrh r0, [r4, #0xe]
	cmp r0, r9
	bne _02175C30
	str r7, [sp]
	add r0, r10, r9, lsl #2
	mov r1, #0
	ldr r0, [r0, #0x5c]
	mov r2, r6
	mov r3, r1
	bl ObjShiftSet
	b _02175C4C
_02175C30:
	str r5, [sp]
	add r0, r10, r9, lsl #2
	ldr r0, [r0, #0x5c]
	mov r1, r11
	mov r2, #2
	mov r3, #0
	bl ObjShiftSet
_02175C4C:
	add r1, r10, r9, lsl #2
	str r0, [r1, #0x5c]
	add r0, r9, #1
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
	cmp r9, #3
	blo _02175C04
	ldr r1, [r10, #0x38]
	ldr r0, [r8, #0x214]
	cmp r1, r0
	beq _02175CD0
	mov r1, #0
	mov r3, #0x7000
_02175C80:
	add r0, r1, #1
	add r2, r10, r1, lsl #3
	mov r1, r0, lsl #0x10
	add r0, r2, #0x2000
	mov r1, r1, lsr #0x10
	str r3, [r0, #0x7a4]
	cmp r1, #5
	bls _02175C80
	ldr r1, [r10, #0x38]
	ldr r0, [r8, #0x214]
	cmp r1, r0
	ble _02175CD0
	add r0, r10, #0x990
	mov r1, #3
	bl AnimatorSprite__SetAnimation
	mov r0, #5
	strh r0, [r10, #0x70]
	add r0, r10, #0x2000
	mov r1, #0
	str r1, [r0, #0x7d8]
_02175CD0:
	ldr r0, [r10, #0x50]
	cmp r0, #0
	bne _02175D40
	mov r5, #0
	mov r4, #0x2000
_02175CE4:
	add r0, r10, r5, lsl #3
	add r0, r0, #0x2000
	ldr r0, [r0, #0x7a4]
	mov r1, r4
	bl ObjSpdDownSet
	add r1, r5, #1
	add r3, r10, r5, lsl #3
	mov r2, r1, lsl #0x10
	add r1, r3, #0x2000
	mov r5, r2, lsr #0x10
	str r0, [r1, #0x7a4]
	cmp r5, #5
	bls _02175CE4
	ldrh r0, [r10, #0x70]
	cmp r0, #0
	beq _02175D40
	add r0, r10, #0x2000
	ldr r1, [r0, #0x7d8]
	sub r1, r1, #0x2000
	str r1, [r0, #0x7d8]
	ldrh r0, [r10, #0x70]
	sub r0, r0, #1
	strh r0, [r10, #0x70]
_02175D40:
	ldr r0, [r8, #0x214]
	str r0, [r10, #0x38]
	ldr r1, [r8, #0x218]
	ldr r0, [r10, #0x3c]
	cmp r0, r1
	bge _02175D90
	mov r7, #0
	add r4, r10, #0x94
	mov r6, #5
	mov r5, #0x64
_02175D68:
	add r1, r7, #0x19
	mla r0, r1, r5, r4
	mov r1, r6
	bl AnimatorSprite__SetAnimation
	add r0, r7, #1
	mov r0, r0, lsl #0x10
	mov r7, r0, lsr #0x10
	cmp r7, #2
	bls _02175D68
	b _02175DBC
_02175D90:
	ble _02175DBC
	mov r0, r0, asr #0xc
	sub r0, r0, #1
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	add r2, r10, #0x94
	add r1, r0, #0x19
	mov r0, #0x64
	mla r0, r1, r0, r2
	mov r1, #6
	bl AnimatorSprite__SetAnimation
_02175DBC:
	ldr r0, [r8, #0x218]
	str r0, [r10, #0x3c]
	ldr r2, [r8, #0x21c]
	ldr r1, [r10, #0x40]
	cmp r1, r2
	beq _02175E64
	add r0, r10, #0x384
	add r4, r0, #0x800
	cmp r1, r2
	ldrh r0, [r4, #0xc]
	ble _02175E14
	cmp r0, #7
	bne _02175E34
	mov r0, r4
	mov r1, #8
	bl AnimatorSprite__SetAnimation
	ldr r1, [r4, #0x3c]
	mov r0, #0x2000
	orr r1, r1, #4
	str r1, [r4, #0x3c]
	str r0, [r4, #0x38]
	b _02175E34
_02175E14:
	cmp r0, #8
	bne _02175E34
	mov r0, r4
	mov r1, #7
	bl AnimatorSprite__SetAnimation
	ldr r0, [r4, #0x3c]
	bic r0, r0, #4
	str r0, [r4, #0x3c]
_02175E34:
	ldr r0, [r8, #0x21c]
	mov r1, #0xaa
	str r0, [r10, #0x40]
	bl FX_DivS32
	strh r0, [r10, #0x6e]
	ldr r0, [r10, #0x40]
	cmp r0, #0
	beq _02175E64
	ldrsh r0, [r10, #0x6e]
	cmp r0, #0
	addeq r0, r0, #1
	streqh r0, [r10, #0x6e]
_02175E64:
	mov r9, #0
	mov r11, #0x55
	mov r5, #0x100
	mov r6, #0x200
	mov r4, #8
_02175E78:
	add r1, r10, r9, lsl #2
	add r0, r8, r9, lsl #2
	ldr r7, [r1, #0x44]
	ldr r0, [r0, #0x220]
	cmp r7, r0
	beq _02175EF0
	cmp r9, #0
	beq _02175EAC
	cmp r9, #1
	beq _02175EC4
	cmp r9, #2
	beq _02175EDC
	b _02175EF0
_02175EAC:
	mov r0, r7
	mov r1, r6
	bl FX_DivS32
	add r1, r10, r9, lsl #1
	strh r0, [r1, #0x68]
	b _02175EF0
_02175EC4:
	mov r0, r7
	mov r1, r5
	bl FX_DivS32
	add r1, r10, r9, lsl #1
	strh r0, [r1, #0x68]
	b _02175EF0
_02175EDC:
	mov r0, r7
	mov r1, r11
	bl FX_DivS32
	add r1, r10, r9, lsl #1
	strh r0, [r1, #0x68]
_02175EF0:
	add r0, r8, r9, lsl #2
	ldr r0, [r0, #0x220]
	add r1, r10, r9, lsl #2
	str r0, [r1, #0x44]
	cmp r7, #0
	beq _02175F14
	ldr r0, [r1, #0x44]
	cmp r0, #0
	streq r4, [r1, #0x50]
_02175F14:
	add r1, r10, r9, lsl #2
	ldr r0, [r1, #0x50]
	cmp r0, #0
	subne r0, r0, #1
	strne r0, [r1, #0x50]
	add r0, r9, #1
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
	cmp r9, #3
	blo _02175E78
_02175F3C:
	ldr r0, [r10, #0]
	tst r0, #0x100
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, [sp, #4]
	ldr r1, [r0, #0x24]
	add r0, r10, #0x228
	add r0, r0, #0x1000
	tst r1, #0x2000
	ldrh r1, [r0, #0xc]
	beq _02175F84
	cmp r1, #1
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_02175F84:
	cmp r1, #0
	addeq sp, sp, #8
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// The slides of the HUD coming in and going out, the health's palette and the boost icon.
NONMATCH_FUNC void SailHUD__UpdateAppearance(SailHUD *work)
{
#ifdef NON_MATCHING
    u16 i;
    SailManager *manager  = SailManager__GetWork();
    StageTask *playerTask = SailManager__GetWork()->sailPlayer;
    SailPlayer *player    = NULL;
    if (playerTask != NULL)
        player = GetStageTaskWorker(playerTask, SailPlayer);

    if ((manager->flags & SAILMANAGER_FLAG_1) == 0 && (work->flags & SAILHUD_FLAG_SLIDE_IN) != 0)
    {
        BOOL done = TRUE;

        for (i = 0; i < SAILHUD_ANIMATOR_COUNT; i++)
        {
            switch (i)
            {
                case 1:
                case 8:
                case 9:
                case 10:
                    if (work->timer > 11)
                        work->introOffset[i].y = ObjShiftSet(work->introOffset[i].y, 0, 2, 0, 0x400);
                    break;

                default:
                    if (work->timer > 8)
                        work->introOffset[i].y = ObjShiftSet(work->introOffset[i].y, 0, 2, 0, 0x400);
                    break;
            }

            if (work->introOffset[i].y != 0)
                done = FALSE;
        }

        if (done)
            work->flags &= ~SAILHUD_FLAG_SLIDE_IN;
    }

    if ((manager->flags & SAILMANAGER_FLAG_2) != 0)
    {
        for (i = 0; i < SAILHUD_ANIMATOR_COUNT; i++)
        {
            if (i >= SAILHUD_TOP_COUNT)
                work->introOffset[i].y = ObjDiffSet(work->introOffset[i].y, SAILHUD_INTRO_DISTANCE, 0, 2, 0, 0x400);
            else
                work->introOffset[i].y = ObjDiffSet(work->introOffset[i].y, -SAILHUD_INTRO_DISTANCE, 0, 2, 0, 0x400);
        }
    }

    if (work->health < work->healthQuarter)
    {
        work->flags &= ~SAILHUD_FLAG_HEALTH_LOW;
        work->flags |= SAILHUD_FLAG_HEALTH_ALERT;
        if ((work->timer & 4) != 0)
            ObjDraw__TintSprite(GetObjectDataWork(SAILHUD_FILE_FIX)->fileData, SAILHUD_TINT_HEALTH_ALERT, work->animators[SAILHUD_ANI_HEALTH_FILL].cParam.palette, FALSE);
        else
            ObjDraw__TintSprite(GetObjectDataWork(SAILHUD_FILE_FIX)->fileData, SAILHUD_TINT_HEALTH_LOW, work->animators[SAILHUD_ANI_HEALTH_FILL].cParam.palette, FALSE);
    }
    else if (work->health < work->healthHalf)
    {
        work->flags &= ~SAILHUD_FLAG_HEALTH_ALERT;
        if ((work->flags & SAILHUD_FLAG_HEALTH_LOW) == 0)
        {
            work->flags |= SAILHUD_FLAG_HEALTH_LOW;
            ObjDraw__TintSprite(GetObjectDataWork(SAILHUD_FILE_FIX)->fileData, SAILHUD_TINT_HEALTH_LOW, work->animators[SAILHUD_ANI_HEALTH_FILL].cParam.palette, FALSE);
        }
    }
    else if ((work->flags & (SAILHUD_FLAG_HEALTH_LOW | SAILHUD_FLAG_HEALTH_ALERT)) != 0)
    {
        ObjDraw__TintSprite(GetObjectDataWork(SAILHUD_FILE_FIX)->fileData, SAILHUD_TINT_HEALTH, work->animators[SAILHUD_ANI_HEALTH_FILL].cParam.palette, FALSE);
        work->flags &= ~SAILHUD_FLAG_HEALTH_ALERT;
        work->flags &= ~SAILHUD_FLAG_HEALTH_LOW;
    }

    if ((work->flags & SAILHUD_FLAG_NO_BOOST) != 0)
        return;

    AnimatorSprite *aniBoost = &work->animators[SAILHUD_ANI_BOOST_ICON];
    if (playerTask != NULL && ((playerTask->userFlag & 1) != 0 || player->chargeTimer != 0))
    {
        if (aniBoost->animID != SAILHUD_ANIM_BOOSTING)
        {
            AnimatorSprite__SetAnimation(aniBoost, SAILHUD_ANIM_BOOSTING);
            aniBoost->flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
            aniBoost->animAdvance = FLOAT_TO_FX32(2.0);
        }
    }
    else
    {
        if (aniBoost->animID != SAILHUD_ANIM_BOOST_IDLE)
        {
            AnimatorSprite__SetAnimation(aniBoost, SAILHUD_ANIM_BOOST_IDLE);
            aniBoost->flags &= ~ANIMATOR_FLAG_DISABLE_LOOPING;
        }
    }

    if ((player != NULL && player->maxBoostTimer != 0) || ((work->flags & SAILHUD_FLAG_CHARGE_GAUGE) != 0 && work->shownBoost >= SAILHUD_BOOST_MAX))
    {
        if ((work->timer & 4) != 0)
        {
            ObjDraw__TintPaletteRow(aniBoost->cParam.palette, 0, 0, 0);
            if ((work->flags & SAILHUD_FLAG_CHARGE_GAUGE) != 0)
                ObjDraw__TintPaletteColors(aniBoost->cParam.palette, 1, 3, 31, -15, -8);
            else
                ObjDraw__TintPaletteColors(aniBoost->cParam.palette, 1, 3, 31, 0, -8);
        }
        else
        {
            ObjDraw__TintPaletteRow(aniBoost->cParam.palette, 0, 0, 0);
            ObjDraw__TintPaletteColors(aniBoost->cParam.palette, 1, 3, 0, 0, 0);
        }
    }
    else if (((work->flags & SAILHUD_FLAG_CHARGE_GAUGE) == 0 && work->boost >= SAILHUD_BOOST_READY)
             || ((work->flags & SAILHUD_FLAG_CHARGE_GAUGE) != 0 && work->shownBoost >= SAILHUD_CHARGE_READY))
    {
        // enough to boost: blink
        if ((work->timer & 4) != 0)
            ObjDraw__TintSprite(GetObjectDataWork(SAILHUD_FILE_FIX)->fileData, SAILHUD_TINT_BOOST, aniBoost->cParam.palette, FALSE);
        else
            ObjDraw__TintSprite(GetObjectDataWork(SAILHUD_FILE_FIX)->fileData, SAILHUD_TINT_BOOST_READY, aniBoost->cParam.palette, FALSE);
    }
    else
    {
        ObjDraw__TintSprite(GetObjectDataWork(SAILHUD_FILE_FIX)->fileData, SAILHUD_TINT_BOOST, aniBoost->cParam.palette, FALSE);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x14
	mov r9, r0
	bl SailManager__GetWork
	str r0, [sp, #0x10]
	bl SailManager__GetWork
	ldr r0, [r0, #0x70]
	str r0, [sp, #0xc]
	mov r0, #0
	str r0, [sp, #8]
	ldr r0, [sp, #0xc]
	cmp r0, #0
	ldrne r0, [r0, #0x124]
	strne r0, [sp, #8]
	ldr r0, [sp, #0x10]
	ldr r0, [r0, #0x24]
	tst r0, #1
	bne _021760F8
	ldr r0, [r9, #0]
	tst r0, #2
	beq _021760F8
	mov r7, #0
	mov r4, #0x400
	mov r10, #2
	mov r8, #1
	mov r6, r4
	mov r5, r10
	mov r11, r7
_02176014:
	cmp r7, #0xa
	addls pc, pc, r7, lsl #2
	b _0217604C
_02176020:
	b _0217604C
	b _02176088
	b _0217604C
	b _0217604C
	b _0217604C
	b _0217604C
	b _0217604C
	b _0217604C
	b _02176088
	b _02176088
	b _02176088
_0217604C:
	ldrh r0, [r9, #4]
	cmp r0, #8
	bls _021760C0
	add r0, r9, r7, lsl #3
	add r0, r0, #0x2000
	str r6, [sp]
	mov r1, #0
	ldr r0, [r0, #0xb00]
	mov r2, r5
	mov r3, r1
	bl ObjShiftSet
	add r1, r9, r7, lsl #3
	add r1, r1, #0x2000
	str r0, [r1, #0xb00]
	b _021760C0
_02176088:
	ldrh r0, [r9, #4]
	cmp r0, #0xb
	bls _021760C0
	add r0, r9, r7, lsl #3
	add r0, r0, #0x2000
	str r4, [sp]
	mov r1, #0
	ldr r0, [r0, #0xb00]
	mov r2, r10
	mov r3, r1
	bl ObjShiftSet
	add r1, r9, r7, lsl #3
	add r1, r1, #0x2000
	str r0, [r1, #0xb00]
_021760C0:
	add r0, r9, r7, lsl #3
	add r0, r0, #0x2000
	ldr r0, [r0, #0xb00]
	cmp r0, #0
	add r0, r7, #1
	mov r0, r0, lsl #0x10
	mov r7, r0, lsr #0x10
	movne r8, r11
	cmp r7, #0x64
	blo _02176014
	cmp r8, #0
	ldrne r0, [r9, #0]
	bicne r0, r0, #2
	strne r0, [r9]
_021760F8:
	ldr r0, [sp, #0x10]
	ldr r0, [r0, #0x24]
	tst r0, #2
	beq _02176198
	mov r10, #0
	mov r4, #0x30000
	mov r5, #0x400
	rsb r4, r4, #0
	mov r6, r10
	mov r8, r10
	mov r7, r5
	mov r11, #0x30000
_02176128:
	cmp r10, #0xb
	mov r3, #2
	blo _02176158
	str r8, [sp]
	add r0, r9, r10, lsl #3
	str r7, [sp, #4]
	add r0, r0, #0x2000
	ldr r0, [r0, #0xb00]
	mov r1, r11
	mov r2, r8
	bl ObjDiffSet
	b _02176178
_02176158:
	str r6, [sp]
	add r0, r9, r10, lsl #3
	str r5, [sp, #4]
	add r0, r0, #0x2000
	ldr r0, [r0, #0xb00]
	mov r1, r4
	mov r2, r6
	bl ObjDiffSet
_02176178:
	add r1, r9, r10, lsl #3
	add r1, r1, #0x2000
	str r0, [r1, #0xb00]
	add r0, r10, #1
	mov r0, r0, lsl #0x10
	mov r10, r0, lsr #0x10
	cmp r10, #0x64
	blo _02176128
_02176198:
	ldr r1, [r9, #0x10]
	ldr r0, [r9, #0x24]
	cmp r1, r0
	bge _02176210
	ldr r0, [r9, #0]
	bic r0, r0, #8
	orr r0, r0, #0x10
	str r0, [r9]
	ldrh r0, [r9, #4]
	tst r0, #4
	mov r0, #0x26
	beq _021761EC
	bl GetObjectFileWork
	add r1, r9, #0x300
	ldrh r2, [r1, #0x3c]
	ldr r0, [r0, #0]
	mov r1, #0xa
	and r2, r2, #0xff
	mov r3, #0
	bl ObjDraw__TintSprite
	b _0217629C
_021761EC:
	bl GetObjectFileWork
	add r1, r9, #0x300
	ldrh r2, [r1, #0x3c]
	ldr r0, [r0, #0]
	mov r1, #9
	and r2, r2, #0xff
	mov r3, #0
	bl ObjDraw__TintSprite
	b _0217629C
_02176210:
	ldr r0, [r9, #0x20]
	cmp r1, r0
	ldr r0, [r9, #0]
	bge _02176260
	bic r0, r0, #0x10
	str r0, [r9]
	tst r0, #8
	bne _0217629C
	orr r1, r0, #8
	mov r0, #0x26
	str r1, [r9]
	bl GetObjectFileWork
	add r1, r9, #0x300
	ldrh r2, [r1, #0x3c]
	ldr r0, [r0, #0]
	mov r1, #9
	and r2, r2, #0xff
	mov r3, #0
	bl ObjDraw__TintSprite
	b _0217629C
_02176260:
	tst r0, #0x18
	beq _0217629C
	mov r0, #0x26
	bl GetObjectFileWork
	add r1, r9, #0x300
	ldrh r2, [r1, #0x3c]
	ldr r0, [r0, #0]
	mov r1, #8
	and r2, r2, #0xff
	mov r3, #0
	bl ObjDraw__TintSprite
	ldr r0, [r9, #0]
	bic r0, r0, #0x10
	bic r0, r0, #8
	str r0, [r9]
_0217629C:
	ldr r0, [r9, #0]
	tst r0, #0x20
	addne sp, sp, #0x14
	ldmneia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, [sp, #0xc]
	add r4, r9, #0x3b4
	cmp r0, #0
	beq _02176304
	ldr r0, [r0, #0x24]
	tst r0, #1
	ldreq r0, [sp, #8]
	ldreq r0, [r0, #0x1fc]
	cmpeq r0, #0
	beq _02176304
	ldrh r0, [r4, #0xc]
	cmp r0, #5
	beq _02176328
	mov r0, r4
	mov r1, #5
	bl AnimatorSprite__SetAnimation
	ldr r1, [r4, #0x3c]
	mov r0, #0x2000
	orr r1, r1, #4
	str r1, [r4, #0x3c]
	str r0, [r4, #0x38]
	b _02176328
_02176304:
	ldrh r0, [r4, #0xc]
	cmp r0, #4
	beq _02176328
	mov r0, r4
	mov r1, #4
	bl AnimatorSprite__SetAnimation
	ldr r0, [r4, #0x3c]
	bic r0, r0, #4
	str r0, [r4, #0x3c]
_02176328:
	ldr r0, [sp, #8]
	cmp r0, #0
	addne r0, r0, #0x100
	ldrnesh r0, [r0, #0xee]
	cmpne r0, #0
	bne _02176358
	ldr r0, [r9, #0]
	ands r1, r0, #0x100
	beq _02176400
	ldr r0, [r9, #0xc]
	cmp r0, #0x120000
	blt _02176400
_02176358:
	ldrh r0, [r9, #4]
	mov r1, #0
	mov r2, r1
	tst r0, #4
	ldrh r0, [r4, #0x50]
	beq _021763D4
	mov r3, r1
	bl ObjDraw__TintPaletteRow
	ldr r0, [r9, #0]
	mov r1, #1
	tst r0, #0x100
	mov r2, #3
	beq _021763B0
	mvn r0, #0xe
	str r0, [sp]
	add r0, r0, #7
	str r0, [sp, #4]
	ldrh r0, [r4, #0x50]
	mov r3, #0x1f
	bl ObjDraw__TintPaletteColors
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
_021763B0:
	mov r0, #0
	str r0, [sp]
	sub r0, r0, #8
	str r0, [sp, #4]
	ldrh r0, [r4, #0x50]
	mov r3, #0x1f
	bl ObjDraw__TintPaletteColors
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
_021763D4:
	mov r3, r1
	bl ObjDraw__TintPaletteRow
	mov r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	ldrh r0, [r4, #0x50]
	mov r1, #1
	mov r2, #3
	bl ObjDraw__TintPaletteColors
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
_02176400:
	cmp r1, #0
	bne _02176414
	ldr r0, [r9, #0x18]
	cmp r0, #0x1e000
	bge _02176428
_02176414:
	cmp r1, #0
	beq _02176480
	ldr r0, [r9, #0xc]
	cmp r0, #0x60000
	blt _02176480
_02176428:
	ldrh r0, [r9, #4]
	tst r0, #4
	mov r0, #0x26
	beq _0217645C
	bl GetObjectFileWork
	ldrh r2, [r4, #0x50]
	ldr r0, [r0, #0]
	mov r1, #4
	and r2, r2, #0xff
	mov r3, #0
	bl ObjDraw__TintSprite
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
_0217645C:
	bl GetObjectFileWork
	ldrh r2, [r4, #0x50]
	ldr r0, [r0, #0]
	mov r1, #0x1b
	and r2, r2, #0xff
	mov r3, #0
	bl ObjDraw__TintSprite
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
_02176480:
	mov r0, #0x26
	bl GetObjectFileWork
	ldrh r2, [r4, #0x50]
	ldr r0, [r0, #0]
	mov r1, #4
	and r2, r2, #0xff
	mov r3, #0
	bl ObjDraw__TintSprite
	add sp, sp, #0x14
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Moves the shown gauges towards the player's values.
NONMATCH_FUNC void SailHUD__UpdateGauges(SailHUD *work)
{
#ifdef NON_MATCHING
    work->shownHealth = ObjShiftSet(work->shownHealth, work->health, 1, 0, 0x800);

    if (work->trailDelay == 0)
    {
        if (work->healthTrail <= work->health)
            work->healthTrail = work->shownHealth;
        else
            work->healthTrail = ObjShiftSet(work->healthTrail, work->health, 4, 0x4000, 0x800);
    }
    else
    {
        work->trailDelay--;
    }

    if (work->shakeTimer != 0)
        work->shakeTimer--;

    // the hover charge goes up at once
    if ((work->flags & SAILHUD_FLAG_CHARGE_GAUGE) != 0 && work->shownBoost < work->boost)
    {
        work->shownBoost = work->boost;
        return;
    }

    work->shownBoost = ObjShiftSet(work->shownBoost, work->boost, 2, 0, 0x800);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r1, #0x800
	mov r4, r0
	str r1, [sp]
	ldr r0, [r4, #8]
	ldr r1, [r4, #0x10]
	mov r2, #1
	mov r3, #0
	bl ObjShiftSet
	str r0, [r4, #8]
	ldrsh r0, [r4, #0x30]
	cmp r0, #0
	bne _02176514
	ldr r1, [r4, #0x10]
	ldr r0, [r4, #0x28]
	cmp r0, r1
	ldrle r0, [r4, #8]
	strle r0, [r4, #0x28]
	ble _0217651C
	mov r2, #0x800
	str r2, [sp]
	mov r2, #4
	mov r3, #0x4000
	bl ObjShiftSet
	str r0, [r4, #0x28]
	b _0217651C
_02176514:
	sub r0, r0, #1
	strh r0, [r4, #0x30]
_0217651C:
	ldrsh r0, [r4, #0x32]
	cmp r0, #0
	subne r0, r0, #1
	strneh r0, [r4, #0x32]
	ldr r0, [r4, #0]
	tst r0, #0x100
	beq _02176550
	ldr r1, [r4, #0x18]
	ldr r0, [r4, #0xc]
	cmp r0, r1
	addlt sp, sp, #4
	strlt r1, [r4, #0xc]
	ldmltia sp!, {r3, r4, pc}
_02176550:
	mov r0, #0x800
	str r0, [sp]
	ldr r0, [r4, #0xc]
	ldr r1, [r4, #0x18]
	mov r2, #2
	mov r3, #0
	bl ObjShiftSet
	str r0, [r4, #0xc]
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Draws the HUD: the combo, the score and the time, the badge and the gauges.
NONMATCH_FUNC void SailHUD__Draw(SailHUD *work)
{
#ifdef NON_MATCHING
    u16 i;
    u16 cells;
    Vec2Fx16 shake;

    StageTask *playerTask = SailManager__GetWork()->sailPlayer;
    SailPlayer *player    = NULL;
    shake.x               = 0;
    shake.y               = 0;
    SailManager *manager  = SailManager__GetWork();
    if (playerTask != NULL)
        player = GetStageTaskWorker(playerTask, SailPlayer);

    if ((work->flags & SAILHUD_FLAG_HIDDEN) != 0)
        return;

    SAILHUD_SHAKE(work, shake);

    if ((manager->flags & SAILMANAGER_FLAG_2) == 0)
    {
        // the combo blinks as a trick ends
        if (player != NULL && (player->trickFinishTimer > 32 || (player->trickFinishTimer & 1) == 0))
        {
            switch (SailManager__GetShipType())
            {
                case SHIP_JET:
                case SHIP_HOVER:
                    if ((work->flags & SAILHUD_FLAG_NO_COMBO) == 0)
                    {
                        u16 x = 12;
                        if (player->scoreComboCurrent > 9)
                            x = 24;
                        if (player->scoreComboCurrent > 99)
                            x = 36;
                        SailHUD__DrawCombo(work, x, 0x25, 0);
                    }
                    break;

                case SHIP_BOAT:
                case SHIP_SUBMARINE:
                    SailHUD__DrawCombo(work, 0xD7, 0x16, 0);
                    break;
            }
        }

        SailHUD__DrawScore(work, 0xF3, (s16)((work->introOffset[9].y >> FX32_SHIFT) + 4), 0);
    }

    if ((manager->flags & SAILMANAGER_FLAG_2) == 0 && (work->flags & SAILHUD_FLAG_NO_TIME) == 0)
        SailHUD__DrawTime(work, work->time, 0xA0, (s16)((work->introOffset[9].y + FLOAT_TO_FX32(1.0)) >> FX32_SHIFT), 5, SAILHUD_ANI_TIME_DIGIT, 12, 8, 0);

    for (i = 0; i < 4; i++)
    {
        AnimatorSprite *animator = &work->animators[SAILHUD_ANI_SHIP + i];

        if (animator->fileData != NULL)
        {
            AnimatorSprite__ProcessAnimationFast(animator);
            SAILHUD_PLACE(work, animator, SAILHUD_ANI_SHIP + i, shake);
            AnimatorSprite__DrawFrame(animator);
        }
    }

    // the health gauge, with the health before a hit blinking behind it
    u16 value;
    if ((work->timer & 1) != 0)
        value = work->shownHealth >> FX32_SHIFT;
    else
        value = work->healthTrail >> FX32_SHIFT;
    if (value < 4)
    {
        if (((work->timer & 1) != 0 && work->shownHealth != 0) || ((work->timer & 1) == 0 && work->healthTrail != 0))
            value = 4;
    }

    AnimatorSprite *aniFill = &work->animators[SAILHUD_ANI_HEALTH_FILL];
    AnimatorSprite__ProcessAnimationFast(aniFill);
    u16 units = 0;
    s32 limit = value - 4;
    for (cells = 0; cells < work->healthCells; cells++)
    {
        if (limit < units)
            break;

        aniFill->pos.x = shake.x + (cells * 8 + (work->position[SAILHUD_ANI_HEALTH_FILL].x >> FX32_SHIFT)) + (work->introOffset[SAILHUD_ANI_HEALTH_FILL].x >> FX32_SHIFT);
        aniFill->pos.y = shake.y + (work->position[SAILHUD_ANI_HEALTH_FILL].y >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_HEALTH_FILL].y >> FX32_SHIFT);
        AnimatorSprite__DrawFrame(aniFill);
        units += SAILHUD_CELL_UNITS;
    }

    if (cells >= 1)
    {
        u16 missing = 8 - (((value & (SAILHUD_CELL_UNITS - 1)) >> 2) + 1);

        if (missing < 7)
        {
            AnimatorSprite *aniPart = &work->animators[SAILHUD_ANI_HEALTH_PART];

            AnimatorSprite__SetAnimation(aniPart, (u16)(missing + 0xB));
            AnimatorSprite__ProcessAnimationFast(aniPart);
            aniPart->pos.x = shake.x + ((u16)(cells - 1) * 8 + (work->position[SAILHUD_ANI_HEALTH_PART].x >> FX32_SHIFT))
                             + (work->introOffset[SAILHUD_ANI_HEALTH_PART].x >> FX32_SHIFT);
            aniPart->pos.y = shake.y + (work->position[SAILHUD_ANI_HEALTH_PART].y >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_HEALTH_PART].y >> FX32_SHIFT);
            AnimatorSprite__DrawFrame(aniPart);
        }
    }

    // the gauge's frame: an end, the middle cell by cell and the end again, mirrored
    AnimatorSprite *aniEnd = &work->animators[SAILHUD_ANI_HEALTH_END];
    AnimatorSprite__ProcessAnimationFast(aniEnd);
    SAILHUD_PLACE(work, aniEnd, SAILHUD_ANI_HEALTH_END, shake);
    AnimatorSprite__DrawFrame(aniEnd);

    AnimatorSprite *aniBack = &work->animators[SAILHUD_ANI_HEALTH_BACK];
    AnimatorSprite__ProcessAnimationFast(aniBack);
    for (i = 0; i < work->healthCells; i++)
    {
        aniBack->pos.x = shake.x + (i * 8 + (work->position[SAILHUD_ANI_HEALTH_BACK].x >> FX32_SHIFT)) + (work->introOffset[SAILHUD_ANI_HEALTH_BACK].x >> FX32_SHIFT);
        aniBack->pos.y = shake.y + (work->position[SAILHUD_ANI_HEALTH_BACK].y >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_HEALTH_BACK].y >> FX32_SHIFT);
        AnimatorSprite__DrawFrame(aniBack);
    }

    aniEnd->pos.x = shake.x + ((i + 2) * 8 + (work->position[SAILHUD_ANI_HEALTH_END].x >> FX32_SHIFT)) + (work->introOffset[SAILHUD_ANI_HEALTH_END].x >> FX32_SHIFT);
    aniEnd->pos.y = shake.y + (work->position[SAILHUD_ANI_HEALTH_END].y >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_HEALTH_END].y >> FX32_SHIFT);
    aniEnd->flags |= ANIMATOR_FLAG_FLIP_X;
    AnimatorSprite__DrawFrame(aniEnd);
    aniEnd->flags &= ~ANIMATOR_FLAG_FLIP_X;

    SailHUD__DrawBoost(work);
    SailHUD__DrawWeapons(work);
    SailHUD__DrawSonar(work);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	sub sp, sp, #0x18
	mov r4, r0
	bl SailManager__GetWork
	ldr r7, [r0, #0x70]
	bl SailManager__GetWork
	add r1, sp, #0x14
	mov r6, #0
	strh r6, [r1]
	strh r6, [r1, #2]
	mov r5, r0
	cmp r7, #0
	ldr r0, [r4, #0]
	ldrne r6, [r7, #0x124]
	tst r0, #4
	addne sp, sp, #0x18
	ldmneia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
	ldrsh r0, [r4, #0x32]
	cmp r0, #0
	beq _021765F4
	mov r0, r0, asr #1
	ldr r1, =gStageTaskShakeOffsetTable
	and r0, r0, #0xf
	ldrsb r0, [r1, r0]
	strh r0, [sp, #0x14]
	ldrsh r0, [r4, #0x32]
	mov r0, r0, asr #1
	add r0, r0, #1
	and r0, r0, #0xf
	ldrsb r0, [r1, r0]
	strh r0, [sp, #0x16]
_021765F4:
	ldr r0, [r5, #0x24]
	tst r0, #2
	bne _021766B8
	cmp r6, #0
	beq _02176690
	add r0, r6, #0x100
	ldrsh r0, [r0, #0xe2]
	cmp r0, #0x20
	bgt _02176620
	tst r0, #1
	bne _02176690
_02176620:
	bl SailManager__GetShipType
	cmp r0, #3
	addls pc, pc, r0, lsl #2
	b _02176690
_02176630:
	b _02176640
	b _0217667C
	b _02176640
	b _0217667C
_02176640:
	ldr r0, [r4, #0]
	tst r0, #0x200
	bne _02176690
	add r0, r6, #0x100
	ldrh r0, [r0, #0xc4]
	mov r1, #0xc
	mov r2, #0x25
	cmp r0, #9
	movhi r1, #0x18
	cmp r0, #0x63
	movhi r1, #0x24
	mov r0, r4
	mov r3, #0
	bl SailHUD__DrawCombo
	b _02176690
_0217667C:
	mov r0, r4
	mov r1, #0xd7
	mov r2, #0x16
	mov r3, #0
	bl SailHUD__DrawCombo
_02176690:
	add r0, r4, #0x2000
	ldr r1, [r0, #0xb48]
	mov r0, r4
	mov r1, r1, asr #0xc
	add r1, r1, #4
	mov r1, r1, lsl #0x10
	mov r2, r1, asr #0x10
	mov r1, #0xf3
	mov r3, #0
	bl SailHUD__DrawScore
_021766B8:
	ldr r0, [r5, #0x24]
	tst r0, #2
	bne _0217671C
	ldr r0, [r4, #0]
	tst r0, #0x80
	bne _0217671C
	mov r0, #5
	str r0, [sp]
	mov r0, #0x58
	str r0, [sp, #4]
	mov r0, #0xc
	str r0, [sp, #8]
	mov r0, #8
	str r0, [sp, #0xc]
	mov r0, #0
	str r0, [sp, #0x10]
	add r0, r4, #0x2000
	ldr r0, [r0, #0xb48]
	ldr r1, [r4, #0x90]
	add r0, r0, #0x1000
	mov r2, r0, lsl #4
	mov r0, r4
	mov r3, r2, asr #0x10
	mov r2, #0xa0
	bl SailHUD__DrawTime
_0217671C:
	mov r9, #0
	add r7, r4, #0x94
	mov r6, r9
	mov r5, #0x64
_0217672C:
	mla r8, r9, r5, r7
	ldr r0, [r8, #0x14]
	cmp r0, #0
	beq _0217678C
	mov r0, r8
	mov r1, r6
	mov r2, r6
	bl AnimatorSprite__ProcessAnimation
	add r0, r4, r9, lsl #3
	add r0, r0, #0x2000
	ldrsh r3, [sp, #0x14]
	ldr r2, [r0, #0x7dc]
	ldr r1, [r0, #0xafc]
	add r2, r3, r2, asr #12
	add r1, r2, r1, asr #12
	strh r1, [r8, #8]
	ldrsh r2, [sp, #0x16]
	ldr r1, [r0, #0x7e0]
	ldr r0, [r0, #0xb00]
	add r1, r2, r1, asr #12
	add r1, r1, r0, asr #12
	mov r0, r8
	strh r1, [r8, #0xa]
	bl AnimatorSprite__DrawFrame
_0217678C:
	add r0, r9, #1
	mov r0, r0, lsl #0x10
	mov r9, r0, lsr #0x10
	cmp r9, #4
	blo _0217672C
	ldrh r0, [r4, #4]
	ands r1, r0, #1
	ldrne r0, [r4, #8]
	ldreq r0, [r4, #0x28]
	mov r0, r0, lsl #4
	mov r9, r0, lsr #0x10
	cmp r9, #4
	bhs _021767E4
	cmp r1, #0
	ldrne r0, [r4, #8]
	cmpne r0, #0
	movne r9, #4
	cmp r1, #0
	bne _021767E4
	ldr r0, [r4, #0x28]
	cmp r0, #0
	movne r9, #4
_021767E4:
	mov r6, #0
	add r8, r4, #0x2ec
	mov r0, r8
	mov r1, r6
	mov r2, r6
	bl AnimatorSprite__ProcessAnimation
	ldrh r0, [r4, #0x2c]
	mov r5, r6
	cmp r0, #0
	bls _02176880
	sub r7, r9, #4
	add r10, r4, #0x2000
_02176814:
	cmp r7, r6
	blt _02176880
	ldrsh r2, [sp, #0x14]
	ldr r1, [r10, #0x80c]
	mov r0, r5, lsl #3
	add r0, r0, r1, asr #12
	ldr r1, [r10, #0xb2c]
	add r0, r2, r0
	add r0, r0, r1, asr #12
	strh r0, [r8, #8]
	ldrsh r2, [sp, #0x16]
	ldr r1, [r10, #0x810]
	ldr r0, [r10, #0xb30]
	add r1, r2, r1, asr #12
	add r1, r1, r0, asr #12
	mov r0, r8
	strh r1, [r8, #0xa]
	bl AnimatorSprite__DrawFrame
	add r0, r6, #0x20
	add r1, r5, #1
	mov r0, r0, lsl #0x10
	mov r1, r1, lsl #0x10
	ldrh r2, [r4, #0x2c]
	mov r6, r0, lsr #0x10
	mov r5, r1, lsr #0x10
	cmp r2, r1, lsr #16
	bhi _02176814
_02176880:
	cmp r5, #1
	blo _0217691C
	and r0, r9, #0x1f
	mov r0, r0, asr #2
	add r0, r0, #1
	rsb r0, r0, #8
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	cmp r0, #7
	add r6, r4, #0x350
	bhs _0217691C
	add r0, r0, #0xb
	mov r1, r0, lsl #0x10
	mov r0, r6
	mov r1, r1, lsr #0x10
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r1, r4, #0x2000
	sub r0, r5, #1
	mov r0, r0, lsl #0x10
	ldrsh r3, [sp, #0x14]
	ldr r2, [r1, #0x814]
	mov r0, r0, lsr #0xd
	add r0, r0, r2, asr #12
	ldr r2, [r1, #0xb34]
	add r0, r3, r0
	add r0, r0, r2, asr #12
	strh r0, [r6, #8]
	ldrsh r3, [sp, #0x16]
	ldr r2, [r1, #0x818]
	ldr r0, [r1, #0xb38]
	add r1, r3, r2, asr #12
	add r1, r1, r0, asr #12
	mov r0, r6
	strh r1, [r6, #0xa]
	bl AnimatorSprite__DrawFrame
_0217691C:
	add r5, r4, #0x224
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r4, #0x2000
	ldrsh r3, [sp, #0x14]
	ldr r2, [r0, #0x7fc]
	ldr r1, [r0, #0xb1c]
	add r2, r3, r2, asr #12
	add r1, r2, r1, asr #12
	strh r1, [r5, #8]
	ldrsh r2, [sp, #0x16]
	ldr r1, [r0, #0x800]
	ldr r0, [r0, #0xb20]
	add r1, r2, r1, asr #12
	add r1, r1, r0, asr #12
	mov r0, r5
	strh r1, [r5, #0xa]
	bl AnimatorSprite__DrawFrame
	add r5, r4, #0x288
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldrh r0, [r4, #0x2c]
	mov r6, #0
	cmp r0, #0
	bls _021769EC
	add r7, r4, #0x2000
_02176994:
	ldrsh r2, [sp, #0x14]
	ldr r1, [r7, #0x804]
	mov r0, r6, lsl #3
	add r0, r0, r1, asr #12
	ldr r1, [r7, #0xb24]
	add r0, r2, r0
	add r0, r0, r1, asr #12
	strh r0, [r5, #8]
	ldrsh r2, [sp, #0x16]
	ldr r1, [r7, #0x808]
	ldr r0, [r7, #0xb28]
	add r1, r2, r1, asr #12
	add r1, r1, r0, asr #12
	mov r0, r5
	strh r1, [r5, #0xa]
	bl AnimatorSprite__DrawFrame
	add r0, r6, #1
	mov r0, r0, lsl #0x10
	ldrh r1, [r4, #0x2c]
	mov r6, r0, lsr #0x10
	cmp r1, r0, lsr #16
	bhi _02176994
_021769EC:
	add r0, r4, #0x2000
	add r1, r6, #2
	ldrsh r3, [sp, #0x14]
	ldr r2, [r0, #0x7fc]
	mov r1, r1, lsl #3
	add r1, r1, r2, asr #12
	add r5, r4, #0x224
	ldr r2, [r0, #0xb1c]
	add r1, r3, r1
	add r1, r1, r2, asr #12
	strh r1, [r5, #8]
	ldrsh r2, [sp, #0x16]
	ldr r1, [r0, #0x800]
	ldr r0, [r0, #0xb20]
	add r1, r2, r1, asr #12
	add r0, r1, r0, asr #12
	strh r0, [r5, #0xa]
	ldr r1, [r5, #0x3c]
	mov r0, r5
	orr r1, r1, #0x80
	str r1, [r5, #0x3c]
	bl AnimatorSprite__DrawFrame
	ldr r1, [r5, #0x3c]
	mov r0, r4
	bic r1, r1, #0x80
	str r1, [r5, #0x3c]
	bl SailHUD__DrawBoost
	mov r0, r4
	bl SailHUD__DrawWeapons
	mov r0, r4
	bl SailHUD__DrawSonar
	add sp, sp, #0x18
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Draws the boost gauge.
NONMATCH_FUNC void SailHUD__DrawBoost(SailHUD *work)
{
#ifdef NON_MATCHING
    Vec2Fx16 shake;
    u16 cells;

    shake.x = 0;
    shake.y = 0;
    if ((work->flags & SAILHUD_FLAG_HIDDEN) != 0)
        return;
    if ((work->flags & SAILHUD_FLAG_NO_BOOST) != 0)
        return;

    SAILHUD_SHAKE(work, shake);

    AnimatorSprite *aniIcon = &work->animators[SAILHUD_ANI_BOOST_ICON];
    AnimatorSprite__ProcessAnimationFast(aniIcon);
    SAILHUD_PLACE(work, aniIcon, SAILHUD_ANI_BOOST_ICON, shake);
    AnimatorSprite__DrawFrame(aniIcon);

    u16 value = work->shownBoost >> FX32_SHIFT;

    AnimatorSprite *aniFill = &work->animators[SAILHUD_ANI_BOOST_FILL];
    AnimatorSprite__ProcessAnimationFast(aniFill);
    u16 units = 0;
    for (cells = 0; cells < work->boostCells; cells++)
    {
        units += SAILHUD_CELL_UNITS;
        if (value < units)
            break;

        aniFill->pos.x = shake.x + (cells * 8 + (work->position[SAILHUD_ANI_BOOST_FILL].x >> FX32_SHIFT)) + (work->introOffset[SAILHUD_ANI_BOOST_FILL].x >> FX32_SHIFT);
        aniFill->pos.y = shake.y + (work->position[SAILHUD_ANI_BOOST_FILL].y >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_BOOST_FILL].y >> FX32_SHIFT);
        AnimatorSprite__DrawFrame(aniFill);
    }

    if (cells >= work->boostCells)
        return;

    u16 missing             = 8 - ((value & (SAILHUD_CELL_UNITS - 1)) >> 2);
    AnimatorSprite *aniPart = &work->animators[SAILHUD_ANI_BOOST_PART];
    if (missing >= 8)
        return;

    AnimatorSprite__SetAnimation(aniPart, (u16)(missing + 0x13));
    AnimatorSprite__ProcessAnimationFast(aniPart);
    aniPart->pos.x = shake.x + (cells * 8 + (work->position[SAILHUD_ANI_BOOST_PART].x >> FX32_SHIFT)) + (work->introOffset[SAILHUD_ANI_BOOST_PART].x >> FX32_SHIFT);
    aniPart->pos.y = shake.y + (work->position[SAILHUD_ANI_BOOST_PART].y >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_BOOST_PART].y >> FX32_SHIFT);
    AnimatorSprite__DrawFrame(aniPart);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	add r2, sp, #0
	mov r1, #0
	mov r8, r0
	strh r1, [r2]
	strh r1, [r2, #2]
	ldr r0, [r8, #0]
	tst r0, #4
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	tst r0, #0x20
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	ldrsh r0, [r8, #0x32]
	cmp r0, #0
	beq _02176AD8
	mov r0, r0, asr #1
	ldr r1, =gStageTaskShakeOffsetTable
	and r0, r0, #0xf
	ldrsb r0, [r1, r0]
	strh r0, [sp]
	ldrsh r0, [r8, #0x32]
	mov r0, r0, asr #1
	add r0, r0, #1
	and r0, r0, #0xf
	ldrsb r0, [r1, r0]
	strh r0, [sp, #2]
_02176AD8:
	add r4, r8, #0x3b4
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r8, #0x2000
	ldrsh r3, [sp]
	ldr r2, [r0, #0x81c]
	ldr r1, [r0, #0xb3c]
	add r2, r3, r2, asr #12
	add r1, r2, r1, asr #12
	strh r1, [r4, #8]
	ldr r1, [r0, #0x820]
	ldrsh r2, [sp, #2]
	ldr r0, [r0, #0xb40]
	add r1, r2, r1, asr #12
	add r1, r1, r0, asr #12
	mov r0, r4
	strh r1, [r4, #0xa]
	bl AnimatorSprite__DrawFrame
	add r0, r8, #0x18
	ldr r1, [r8, #0xc]
	mov r6, #0
	mov r3, r1, lsl #4
	add r7, r0, #0x400
	mov r0, r7
	mov r1, r6
	mov r2, r6
	mov r5, r3, lsr #0x10
	bl AnimatorSprite__ProcessAnimation
	ldrh r1, [r8, #0x2e]
	mov r4, r6
	cmp r1, #0
	bls _02176BD0
	add r9, r8, #0x2000
_02176B64:
	add r0, r6, #0x20
	mov r0, r0, lsl #0x10
	cmp r5, r0, lsr #16
	mov r6, r0, lsr #0x10
	blo _02176BD0
	ldrsh r2, [sp]
	ldr r1, [r9, #0x824]
	mov r0, r4, lsl #3
	add r0, r0, r1, asr #12
	ldr r1, [r9, #0xb44]
	add r0, r2, r0
	add r0, r0, r1, asr #12
	strh r0, [r7, #8]
	ldrsh r2, [sp, #2]
	ldr r1, [r9, #0x828]
	ldr r0, [r9, #0xb48]
	add r1, r2, r1, asr #12
	add r1, r1, r0, asr #12
	mov r0, r7
	strh r1, [r7, #0xa]
	bl AnimatorSprite__DrawFrame
	add r0, r4, #1
	mov r0, r0, lsl #0x10
	ldrh r1, [r8, #0x2e]
	mov r4, r0, lsr #0x10
	cmp r1, r0, lsr #16
	bhi _02176B64
_02176BD0:
	cmp r4, r1
	ldmhsia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	and r0, r5, #0x1f
	mov r0, r0, asr #2
	rsb r0, r0, #8
	mov r0, r0, lsl #0x10
	mov r1, r0, lsr #0x10
	add r0, r8, #0x7c
	add r5, r0, #0x400
	cmp r1, #8
	ldmhsia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
	add r0, r1, #0x13
	mov r1, r0, lsl #0x10
	mov r0, r5
	mov r1, r1, lsr #0x10
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r8, #0x2000
	ldrsh r3, [sp]
	ldr r2, [r0, #0x82c]
	mov r1, r4, lsl #3
	add r1, r1, r2, asr #12
	ldr r2, [r0, #0xb4c]
	add r1, r3, r1
	add r1, r1, r2, asr #12
	strh r1, [r5, #8]
	ldrsh r2, [sp, #2]
	ldr r1, [r0, #0x830]
	ldr r0, [r0, #0xb50]
	add r1, r2, r1, asr #12
	add r1, r1, r0, asr #12
	mov r0, r5
	strh r1, [r5, #0xa]
	bl AnimatorSprite__DrawFrame
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Draws the weapons: which one is in use, their ammunition, keys and cooldown bars.
NONMATCH_FUNC void SailHUD__DrawWeapons(SailHUD *work)
{
#ifdef NON_MATCHING
    u16 i;
    u16 j;
    Vec2Fx16 shake;
    AnimatorSprite *animator;

    shake.x = 0;
    shake.y = 0;
    if ((work->flags & SAILHUD_FLAG_HIDDEN) != 0)
        return;
    if ((work->flags & SAILHUD_FLAG_NO_WEAPONS) != 0)
        return;

    SAILHUD_SHAKE(work, shake);

    animator = &work->animators[SAILHUD_ANI_SELECT];
    AnimatorSprite__ProcessAnimationFast(animator);
    SAILHUD_PLACE(work, animator, SAILHUD_ANI_SELECT, shake);
    animator->pos.y += work->weaponSlide[work->selectedWeapon] >> FX32_SHIFT;
    AnimatorSprite__DrawFrame(animator);

    if ((work->timer & 4) != 0)
    {
        animator = &work->animators[SAILHUD_ANI_COOLING];
        for (i = 0; i < 3; i++)
        {
            if (work->weaponCooldown[i] != 0)
            {
                AnimatorSprite__ProcessAnimationFast(animator);
                SAILHUD_PLACE(work, animator, SAILHUD_ANI_COOLING, shake);
                animator->pos.y += work->weaponSlide[i] >> FX32_SHIFT;
                animator->pos.x += i * SAILHUD_WEAPON_SPACING;
                AnimatorSprite__DrawFrame(animator);
            }
        }
    }

    animator = &work->animators[SAILHUD_ANI_COOLED];
    for (i = 0; i < 3; i++)
    {
        if (work->weaponReadyTimer[i] != 0)
        {
            AnimatorSprite__ProcessAnimationFast(animator);
            SAILHUD_PLACE(work, animator, SAILHUD_ANI_COOLING, shake);
            animator->pos.y += work->weaponSlide[i] >> FX32_SHIFT;
            animator->pos.x += i * SAILHUD_WEAPON_SPACING;
            AnimatorSprite__DrawFrame(animator);
        }
    }

    // the keys of the weapons that are not in use
    for (i = 0; i < 3; i++)
    {
        animator = &work->animators[SAILHUD_ANI_KEY + i];
        if (animator->fileData != NULL && work->selectedWeapon != i)
        {
            AnimatorSprite__ProcessAnimationFast(animator);
            SAILHUD_PLACE(work, animator, SAILHUD_ANI_KEY + i, shake);
            animator->pos.y += work->weaponSlide[i] >> FX32_SHIFT;
            AnimatorSprite__DrawFrame(animator);
        }
    }

    // the cooldown bars
    for (i = 0; i < 3; i++)
    {
        if (work->weaponCooldown[i] != 0)
        {
            s16 bars = work->cooldownBars[i];

            for (j = 0; j < 6; j++)
            {
                if (bars >= 8)
                    animator = &work->animators[SAILHUD_ANI_BAR_FULL];
                else if (bars <= 0)
                    animator = &work->animators[SAILHUD_ANI_BAR_EMPTY];
                else
                    animator = &work->animators[SAILHUD_ANI_BAR_EMPTY + bars];

                animator->pos.x = shake.x + (work->position[SAILHUD_ANI_BAR_EMPTY].x >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_BAR_EMPTY].x >> FX32_SHIFT);
                animator->pos.x += i * SAILHUD_WEAPON_SPACING;
                animator->pos.x += j * 8;
                animator->pos.y = shake.y + (work->position[SAILHUD_ANI_BAR_EMPTY].y >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_BAR_EMPTY].y >> FX32_SHIFT);
                animator->pos.y += work->weaponSlide[i] >> FX32_SHIFT;
                AnimatorSprite__ProcessAnimationFast(animator);
                AnimatorSprite__DrawFrame(animator);
                bars -= 8;
            }
        }

        if (work->weaponReadyTimer[i] != 0)
        {
            animator = &work->animators[SAILHUD_ANI_BAR_READY];
            AnimatorSprite__ProcessAnimationFast(animator);
            animator->pos.x = shake.x + (work->position[SAILHUD_ANI_BAR_READY].x >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_BAR_READY].x >> FX32_SHIFT);
            animator->pos.x += i * SAILHUD_WEAPON_SPACING;
            animator->pos.y = shake.y + (work->position[SAILHUD_ANI_BAR_READY].y >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_BAR_READY].y >> FX32_SHIFT);
            animator->pos.y += work->weaponSlide[i] >> FX32_SHIFT;
            for (j = 0; j < 6; j++)
            {
                AnimatorSprite__DrawFrame(animator);
                animator->pos.x += 8;
            }
        }
    }

    // the first weapon: the bullet just used, flying away
    if (work->ammoUseTimer != 0)
    {
        animator = &work->animators[SAILHUD_ANI_SHOT];
        AnimatorSprite__ProcessAnimationFast(animator);
        animator->pos.x = shake.x + ((work->position[SAILHUD_ANI_SHOT].x + work->nudge[6].x) >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_SHOT].x >> FX32_SHIFT);
        animator->pos.y = shake.y + ((work->position[SAILHUD_ANI_SHOT].y + work->nudge[6].y) >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_SHOT].y >> FX32_SHIFT);
        animator->pos.y += work->weaponSlide[0] >> FX32_SHIFT;
        AnimatorSprite__DrawFrame(animator);
    }

    u16 id;
    for (j = 0, id = SAILHUD_ANI_BULLET; id <= SAILHUD_ANI_BULLET_LAST; id++, j++)
    {
        animator = &work->animators[id];
        if (animator->fileData != NULL)
        {
            if (j >= work->weaponAmmo[0] >> FX32_SHIFT)
                break;

            AnimatorSprite__ProcessAnimationFast(animator);
            animator->pos.x = shake.x + ((work->position[id].x + work->nudge[j].x) >> FX32_SHIFT) + (work->introOffset[id].x >> FX32_SHIFT);
            animator->pos.y = shake.y + ((work->position[id].y + work->nudge[j].y) >> FX32_SHIFT) + (work->introOffset[id].y >> FX32_SHIFT);
            animator->pos.y += work->weaponSlide[0] >> FX32_SHIFT;
            AnimatorSprite__DrawFrame(animator);
        }
    }

    animator = &work->animators[SAILHUD_ANI_BULLET_FRAME];
    AnimatorSprite__ProcessAnimationFast(animator);
    SAILHUD_PLACE(work, animator, SAILHUD_ANI_BULLET_FRAME, shake);
    animator->pos.y += work->weaponSlide[0] >> FX32_SHIFT;
    AnimatorSprite__DrawFrame(animator);

    // the second weapon's shells
    for (i = SAILHUD_ANI_SHELL; i <= SAILHUD_ANI_SHELL_LAST; i++)
    {
        animator = &work->animators[i];
        if (animator->fileData != NULL)
        {
            AnimatorSprite__ProcessAnimationFast(animator);
            SAILHUD_PLACE(work, animator, i, shake);
            animator->pos.y += work->weaponSlide[1] >> FX32_SHIFT;
            AnimatorSprite__DrawFrame(animator);
        }
    }

    // the third weapon's bar: three pieces, each with its own place in VRAM
    animator          = &work->animators[SAILHUD_ANI_TORPEDO_BAR];
    s16 bars          = work->torpedoBars;
    VRAMPixelKey vram = animator->vramPixels;
    for (i = 0; i < 3; i++)
    {
        u16 anim = 0x12;

        if (bars >= 8)
        {
            animator->vramPixels = (VRAMPixelKey)((u32)animator->vramPixels + 0x40);
            bars -= 8;
        }
        else
        {
            if (bars > 0)
                anim = 0x12 - bars;
            AnimatorSprite__SetAnimation(animator, anim);
            AnimatorSprite__ProcessAnimationFast(animator);
            animator->pos.x = shake.x + (work->position[SAILHUD_ANI_TORPEDO_BAR].x >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_TORPEDO_BAR].x >> FX32_SHIFT) + i * 8;
            animator->pos.y = shake.y + (work->position[SAILHUD_ANI_TORPEDO_BAR].y >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_TORPEDO_BAR].y >> FX32_SHIFT);
            animator->pos.y += work->weaponSlide[2] >> FX32_SHIFT;
            AnimatorSprite__DrawFrame(animator);
            bars -= 8;
            animator->vramPixels = (VRAMPixelKey)((u32)animator->vramPixels + 0x40);
        }
    }
    animator->vramPixels = vram;

    for (i = SAILHUD_ANI_TORPEDO_FRAME; i <= SAILHUD_ANI_TORPEDO_LAST; i++)
    {
        animator = &work->animators[i];
        AnimatorSprite__ProcessAnimationFast(animator);
        SAILHUD_PLACE(work, animator, i, shake);
        animator->pos.y += work->weaponSlide[2] >> FX32_SHIFT;
        AnimatorSprite__DrawFrame(animator);
    }

    for (i = 0; i < 3; i++)
    {
        animator = &work->animators[SAILHUD_ANI_WEAPON + i];
        if (animator->fileData != NULL)
        {
            AnimatorSprite__ProcessAnimationFast(animator);
            SAILHUD_PLACE(work, animator, SAILHUD_ANI_WEAPON + i, shake);
            animator->pos.y += work->weaponSlide[i] >> FX32_SHIFT;
            AnimatorSprite__DrawFrame(animator);
        }
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0xc
	add r2, sp, #8
	mov r1, #0
	mov r9, r0
	strh r1, [r2]
	strh r1, [r2, #2]
	ldr r0, [r9, #0]
	tst r0, #4
	addne sp, sp, #0xc
	ldmneia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	tst r0, #0x40
	addne sp, sp, #0xc
	ldmneia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldrsh r0, [r9, #0x32]
	cmp r0, #0
	beq _02176CDC
	mov r0, r0, asr #1
	ldr r1, =gStageTaskShakeOffsetTable
	and r0, r0, #0xf
	ldrsb r0, [r1, r0]
	strh r0, [sp, #8]
	ldrsh r0, [r9, #0x32]
	mov r0, r0, asr #1
	add r0, r0, #1
	and r0, r0, #0xf
	ldrsb r0, [r1, r0]
	strh r0, [sp, #0xa]
_02176CDC:
	add r0, r9, #0x114
	add r4, r0, #0xc00
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r9, #0x2000
	ldrsh r3, [sp, #8]
	ldr r2, [r0, #0x8dc]
	ldr r1, [r0, #0xbfc]
	add r2, r3, r2, asr #12
	add r1, r2, r1, asr #12
	strh r1, [r4, #8]
	ldrsh r2, [sp, #0xa]
	ldr r1, [r0, #0x8e0]
	ldr r0, [r0, #0xc00]
	add r1, r2, r1, asr #12
	add r0, r1, r0, asr #12
	strh r0, [r4, #0xa]
	ldrh r1, [r9, #0x34]
	ldrsh r2, [r4, #0xa]
	mov r0, r4
	add r1, r9, r1, lsl #2
	ldr r1, [r1, #0x5c]
	add r1, r2, r1, asr #12
	strh r1, [r4, #0xa]
	bl AnimatorSprite__DrawFrame
	ldrh r0, [r9, #4]
	tst r0, #4
	beq _02176DF8
	mov r5, #0
	add r0, r9, #0x178
	add r6, r0, #0xc00
	add r7, r9, #0x2000
	mov r4, r5
	mov r8, #0x3a
_02176D6C:
	add r0, r9, r5, lsl #2
	ldr r0, [r0, #0x44]
	cmp r0, #0
	beq _02176DE4
	mov r0, r6
	mov r1, r4
	mov r2, r4
	bl AnimatorSprite__ProcessAnimation
	ldrsh r0, [sp, #8]
	ldr r1, [r7, #0x8e4]
	ldr r2, [r7, #0xc04]
	add r0, r0, r1, asr #12
	add r0, r0, r2, asr #12
	strh r0, [r6, #8]
	ldrsh r0, [sp, #0xa]
	ldr r1, [r7, #0x8e8]
	ldr r2, [r7, #0xc08]
	add r0, r0, r1, asr #12
	add r0, r0, r2, asr #12
	strh r0, [r6, #0xa]
	add r0, r9, r5, lsl #2
	ldrsh r2, [r6, #0xa]
	ldr r1, [r0, #0x5c]
	mov r0, r6
	add r1, r2, r1, asr #12
	strh r1, [r6, #0xa]
	ldrsh r1, [r6, #8]
	mla r1, r5, r8, r1
	strh r1, [r6, #8]
	bl AnimatorSprite__DrawFrame
_02176DE4:
	add r0, r5, #1
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	cmp r5, #3
	blo _02176D6C
_02176DF8:
	mov r5, #0
	add r0, r9, #0x1dc
	add r6, r0, #0xc00
	add r7, r9, #0x2000
	mov r4, r5
	mov r8, #0x3a
_02176E10:
	add r0, r9, r5, lsl #2
	ldr r0, [r0, #0x50]
	cmp r0, #0
	beq _02176E88
	mov r0, r6
	mov r1, r4
	mov r2, r4
	bl AnimatorSprite__ProcessAnimation
	ldrsh r0, [sp, #8]
	ldr r1, [r7, #0x8e4]
	ldr r2, [r7, #0xc04]
	add r0, r0, r1, asr #12
	add r0, r0, r2, asr #12
	strh r0, [r6, #8]
	ldrsh r0, [sp, #0xa]
	ldr r1, [r7, #0x8e8]
	ldr r2, [r7, #0xc08]
	add r0, r0, r1, asr #12
	add r0, r0, r2, asr #12
	strh r0, [r6, #0xa]
	add r0, r9, r5, lsl #2
	ldrsh r2, [r6, #0xa]
	ldr r1, [r0, #0x5c]
	mov r0, r6
	add r1, r2, r1, asr #12
	strh r1, [r6, #0xa]
	ldrsh r1, [r6, #8]
	mla r1, r5, r8, r1
	strh r1, [r6, #8]
	bl AnimatorSprite__DrawFrame
_02176E88:
	add r0, r5, #1
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	cmp r5, #3
	blo _02176E10
	mov r7, #0
	add r6, r9, #0x94
	mov r5, r7
	mov r4, #0x64
_02176EAC:
	add r0, r7, #0xe
	mla r8, r0, r4, r6
	ldr r0, [r8, #0x14]
	cmp r0, #0
	ldrneh r0, [r9, #0x34]
	cmpne r0, r7
	beq _02176F2C
	mov r0, r8
	mov r1, r5
	mov r2, r5
	bl AnimatorSprite__ProcessAnimation
	add r0, r9, r7, lsl #3
	add r0, r0, #0x2000
	ldrsh r3, [sp, #8]
	ldr r2, [r0, #0x84c]
	ldr r1, [r0, #0xb6c]
	add r2, r3, r2, asr #12
	add r1, r2, r1, asr #12
	strh r1, [r8, #8]
	ldrsh r2, [sp, #0xa]
	ldr r1, [r0, #0x850]
	ldr r0, [r0, #0xb70]
	add r1, r2, r1, asr #12
	add r0, r1, r0, asr #12
	strh r0, [r8, #0xa]
	add r0, r9, r7, lsl #2
	ldrsh r2, [r8, #0xa]
	ldr r1, [r0, #0x5c]
	mov r0, r8
	add r1, r2, r1, asr #12
	strh r1, [r8, #0xa]
	bl AnimatorSprite__DrawFrame
_02176F2C:
	add r0, r7, #1
	mov r0, r0, lsl #0x10
	mov r7, r0, lsr #0x10
	cmp r7, #3
	blo _02176EAC
	mov r0, #0
	str r0, [sp]
_02176F48:
	ldr r0, [sp]
	add r4, r9, r0, lsl #2
	ldr r0, [r4, #0x44]
	cmp r0, #0
	beq _0217703C
	ldr r0, [sp]
	mov r1, #0x3a
	mul r7, r0, r1
	add r0, r9, r0, lsl #1
	ldrsh r6, [r0, #0x68]
	add r0, r9, #0x160
	mov r5, #0
	add r11, r9, #0x94
	str r0, [sp, #4]
	add r10, r9, #0x2000
_02176F84:
	cmp r6, #8
	ldrge r0, [sp, #4]
	addge r8, r0, #0x1000
	bge _02176FAC
	cmp r6, #0
	addle r8, r9, #0xe40
	ble _02176FAC
	add r1, r6, #0x23
	mov r0, #0x64
	mla r8, r1, r0, r11
_02176FAC:
	ldrsh r0, [sp, #8]
	ldr r1, [r10, #0x8f4]
	ldr r2, [r10, #0xc14]
	add r0, r0, r1, asr #12
	add r0, r0, r2, asr #12
	strh r0, [r8, #8]
	ldrsh r2, [r8, #8]
	mov r1, #0
	mov r0, r8
	add r2, r2, r7
	strh r2, [r8, #8]
	ldrsh r3, [r8, #8]
	mov r2, r1
	add r3, r3, r5, lsl #3
	strh r3, [r8, #8]
	ldrsh r3, [sp, #0xa]
	ldr ip, [r10, #0x8f8]
	ldr lr, [r10, #0xc18]
	add r3, r3, ip, asr #12
	add r3, r3, lr, asr #12
	strh r3, [r8, #0xa]
	ldrsh ip, [r8, #0xa]
	ldr r3, [r4, #0x5c]
	add r3, ip, r3, asr #12
	strh r3, [r8, #0xa]
	bl AnimatorSprite__ProcessAnimation
	mov r0, r8
	bl AnimatorSprite__DrawFrame
	sub r0, r6, #8
	mov r0, r0, lsl #0x10
	add r1, r5, #1
	mov r6, r0, asr #0x10
	mov r0, r1, lsl #0x10
	mov r5, r0, lsr #0x10
	cmp r5, #6
	blo _02176F84
_0217703C:
	ldr r0, [sp]
	add r0, r9, r0, lsl #2
	ldr r0, [r0, #0x50]
	cmp r0, #0
	beq _021770F0
	add r0, r9, #0x1c4
	add r4, r0, #0x1000
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r2, r9, #0x2000
	ldrsh r0, [sp, #8]
	ldr r1, [r2, #0x93c]
	ldr r3, [r2, #0xc5c]
	add r0, r0, r1, asr #12
	add r0, r0, r3, asr #12
	strh r0, [r4, #8]
	ldr r0, [sp]
	ldrsh r5, [r4, #8]
	mov r1, #0x3a
	add r3, r9, r0, lsl #2
	mla r1, r0, r1, r5
	strh r1, [r4, #8]
	ldr r1, [r2, #0x940]
	ldrsh r0, [sp, #0xa]
	ldr r2, [r2, #0xc60]
	mov r5, #0
	add r0, r0, r1, asr #12
	add r0, r0, r2, asr #12
	strh r0, [r4, #0xa]
	ldrsh r1, [r4, #0xa]
	ldr r0, [r3, #0x5c]
	add r0, r1, r0, asr #12
	strh r0, [r4, #0xa]
_021770C8:
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	ldrsh r1, [r4, #8]
	add r0, r5, #1
	mov r0, r0, lsl #0x10
	add r1, r1, #8
	mov r5, r0, lsr #0x10
	strh r1, [r4, #8]
	cmp r5, #6
	blo _021770C8
_021770F0:
	ldr r0, [sp]
	add r0, r0, #1
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	str r0, [sp]
	cmp r0, #3
	blo _02176F48
	ldrh r0, [r9, #0x70]
	cmp r0, #0
	beq _02177188
	add r4, r9, #0x990
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r9, #0x2000
	ldrsh r3, [sp, #8]
	ldr r2, [r0, #0x894]
	ldr r1, [r0, #0x7d4]
	ldr r5, [r0, #0xbb4]
	add r1, r2, r1
	add r1, r3, r1, asr #12
	add r1, r1, r5, asr #12
	strh r1, [r4, #8]
	ldrsh r3, [sp, #0xa]
	ldr r2, [r0, #0x898]
	ldr r1, [r0, #0x7d8]
	ldr r5, [r0, #0xbb8]
	add r0, r2, r1
	add r0, r3, r0, asr #12
	add r0, r0, r5, asr #12
	strh r0, [r4, #0xa]
	ldrsh r2, [r4, #0xa]
	ldr r1, [r9, #0x5c]
	mov r0, r4
	add r1, r2, r1, asr #12
	strh r1, [r4, #0xa]
	bl AnimatorSprite__DrawFrame
_02177188:
	mov r8, #0
	mov r6, #0x11
	add r5, r9, #0x94
	mov r4, r8
	mov r10, #0x64
_0217719C:
	mla r7, r6, r10, r5
	ldr r0, [r7, #0x14]
	cmp r0, #0
	beq _02177230
	ldr r0, [r9, #0x38]
	cmp r8, r0, asr #12
	bge _02177250
	mov r0, r7
	mov r1, r4
	mov r2, r4
	bl AnimatorSprite__ProcessAnimation
	add r0, r9, r6, lsl #3
	add r2, r0, #0x2000
	add r0, r9, r8, lsl #3
	add r3, r0, #0x2000
	ldrsh r0, [sp, #8]
	ldr ip, [r2, #0x7dc]
	ldr r11, [r3, #0x7a4]
	ldr r1, [r2, #0xafc]
	add r11, ip, r11
	add r0, r0, r11, asr #12
	add r0, r0, r1, asr #12
	strh r0, [r7, #8]
	ldrsh r11, [sp, #0xa]
	ldr r1, [r2, #0x7e0]
	ldr r0, [r3, #0x7a8]
	ldr r2, [r2, #0xb00]
	add r0, r1, r0
	add r0, r11, r0, asr #12
	add r0, r0, r2, asr #12
	strh r0, [r7, #0xa]
	ldrsh r2, [r7, #0xa]
	ldr r1, [r9, #0x5c]
	mov r0, r7
	add r1, r2, r1, asr #12
	strh r1, [r7, #0xa]
	bl AnimatorSprite__DrawFrame
_02177230:
	add r0, r6, #1
	add r2, r8, #1
	mov r1, r0, lsl #0x10
	mov r0, r2, lsl #0x10
	mov r6, r1, lsr #0x10
	cmp r6, #0x16
	mov r8, r0, lsr #0x10
	bls _0217719C
_02177250:
	add r0, r9, #0x1f4
	add r4, r0, #0x800
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r9, #0x2000
	ldrsh r3, [sp, #8]
	ldr r2, [r0, #0x89c]
	ldr r1, [r0, #0xbbc]
	add r2, r3, r2, asr #12
	add r1, r2, r1, asr #12
	strh r1, [r4, #8]
	ldr r1, [r0, #0x8a0]
	ldrsh r2, [sp, #0xa]
	ldr r0, [r0, #0xbc0]
	add r1, r2, r1, asr #12
	add r0, r1, r0, asr #12
	strh r0, [r4, #0xa]
	ldrsh r2, [r4, #0xa]
	ldr r1, [r9, #0x5c]
	mov r0, r4
	add r1, r2, r1, asr #12
	strh r1, [r4, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r7, #0x19
	add r6, r9, #0x94
	mov r5, #0
	mov r4, #0x64
_021772C4:
	mla r8, r7, r4, r6
	ldr r0, [r8, #0x14]
	cmp r0, #0
	beq _02177334
	mov r0, r8
	mov r1, r5
	mov r2, r5
	bl AnimatorSprite__ProcessAnimation
	add r0, r9, r7, lsl #3
	add r0, r0, #0x2000
	ldrsh r3, [sp, #8]
	ldr r2, [r0, #0x7dc]
	ldr r1, [r0, #0xafc]
	add r2, r3, r2, asr #12
	add r1, r2, r1, asr #12
	strh r1, [r8, #8]
	ldrsh r2, [sp, #0xa]
	ldr r1, [r0, #0x7e0]
	ldr r0, [r0, #0xb00]
	add r1, r2, r1, asr #12
	add r0, r1, r0, asr #12
	strh r0, [r8, #0xa]
	ldrsh r2, [r8, #0xa]
	ldr r1, [r9, #0x60]
	mov r0, r8
	add r1, r2, r1, asr #12
	strh r1, [r8, #0xa]
	bl AnimatorSprite__DrawFrame
_02177334:
	add r0, r7, #1
	mov r0, r0, lsl #0x10
	mov r7, r0, lsr #0x10
	cmp r7, #0x1b
	bls _021772C4
	add r10, r9, #0xcb0
	mov r8, #0
	ldrsh r7, [r9, #0x6e]
	ldr r11, [r10, #0x44]
	add r4, r9, #0x2000
	mov r5, r8
	mov r6, #0x12
_02177364:
	mov r1, r6
	cmp r7, #8
	blt _0217738C
	ldr r1, [r10, #0x44]
	sub r0, r7, #8
	mov r0, r0, lsl #0x10
	add r1, r1, #0x40
	str r1, [r10, #0x44]
	mov r7, r0, asr #0x10
	b _02177418
_0217738C:
	cmp r7, #0
	rsbgt r0, r7, #0x12
	movgt r0, r0, lsl #0x10
	movgt r1, r0, lsr #0x10
	mov r0, r10
	bl AnimatorSprite__SetAnimation
	mov r0, r10
	mov r1, r5
	mov r2, r5
	bl AnimatorSprite__ProcessAnimation
	ldrsh r0, [sp, #8]
	ldr r1, [r4, #0x8d4]
	ldr r2, [r4, #0xbf4]
	add r0, r0, r1, asr #12
	add r0, r0, r2, asr #12
	add r0, r0, r8, lsl #3
	strh r0, [r10, #8]
	ldrsh r0, [sp, #0xa]
	ldr r1, [r4, #0x8d8]
	ldr r2, [r4, #0xbf8]
	add r0, r0, r1, asr #12
	add r0, r0, r2, asr #12
	strh r0, [r10, #0xa]
	ldrsh r2, [r10, #0xa]
	ldr r1, [r9, #0x64]
	mov r0, r10
	add r1, r2, r1, asr #12
	strh r1, [r10, #0xa]
	bl AnimatorSprite__DrawFrame
	sub r0, r7, #8
	mov r0, r0, lsl #0x10
	ldr r1, [r10, #0x44]
	mov r7, r0, asr #0x10
	add r0, r1, #0x40
	str r0, [r10, #0x44]
_02177418:
	add r0, r8, #1
	mov r0, r0, lsl #0x10
	mov r8, r0, lsr #0x10
	cmp r8, #3
	blo _02177364
	str r11, [r10, #0x44]
	mov r6, #0x1c
	add r5, r9, #0x94
	mov r4, #0
	mov r8, #0x64
_02177440:
	mla r7, r6, r8, r5
	mov r0, r7
	mov r1, r4
	mov r2, r4
	bl AnimatorSprite__ProcessAnimation
	add r0, r9, r6, lsl #3
	add r0, r0, #0x2000
	ldrsh r3, [sp, #8]
	ldr r2, [r0, #0x7dc]
	ldr r1, [r0, #0xafc]
	add r2, r3, r2, asr #12
	add r1, r2, r1, asr #12
	strh r1, [r7, #8]
	ldrsh r2, [sp, #0xa]
	ldr r1, [r0, #0x7e0]
	ldr r0, [r0, #0xb00]
	add r1, r2, r1, asr #12
	add r0, r1, r0, asr #12
	strh r0, [r7, #0xa]
	ldrsh r2, [r7, #0xa]
	ldr r1, [r9, #0x64]
	mov r0, r7
	add r1, r2, r1, asr #12
	strh r1, [r7, #0xa]
	bl AnimatorSprite__DrawFrame
	add r0, r6, #1
	mov r0, r0, lsl #0x10
	mov r6, r0, lsr #0x10
	cmp r6, #0x1e
	bls _02177440
	mov r7, #0
	add r6, r9, #0x94
	mov r5, r7
	mov r4, #0x64
_021774C8:
	add r0, r7, #0xb
	mla r8, r0, r4, r6
	ldr r0, [r8, #0x14]
	cmp r0, #0
	beq _02177540
	mov r0, r8
	mov r1, r5
	mov r2, r5
	bl AnimatorSprite__ProcessAnimation
	add r0, r9, r7, lsl #3
	add r0, r0, #0x2000
	ldrsh r3, [sp, #8]
	ldr r2, [r0, #0x834]
	ldr r1, [r0, #0xb54]
	add r2, r3, r2, asr #12
	add r1, r2, r1, asr #12
	strh r1, [r8, #8]
	ldrsh r2, [sp, #0xa]
	ldr r1, [r0, #0x838]
	ldr r0, [r0, #0xb58]
	add r1, r2, r1, asr #12
	add r0, r1, r0, asr #12
	strh r0, [r8, #0xa]
	add r0, r9, r7, lsl #2
	ldrsh r2, [r8, #0xa]
	ldr r1, [r0, #0x5c]
	mov r0, r8
	add r1, r2, r1, asr #12
	strh r1, [r8, #0xa]
	bl AnimatorSprite__DrawFrame
_02177540:
	add r0, r7, #1
	mov r0, r0, lsl #0x10
	mov r7, r0, lsr #0x10
	cmp r7, #3
	blo _021774C8
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Draws the submarine's sonar, each half a mirror of the other, and pings as it sweeps.
NONMATCH_FUNC void SailHUD__DrawSonar(SailHUD *work)
{
#ifdef NON_MATCHING
    Vec2Fx16 shake;

    SailManager *manager = SailManager__GetWork();
    shake.x              = 0;
    shake.y              = 0;
    if ((work->flags & SAILHUD_FLAG_HIDDEN) != 0)
        return;
    if ((work->flags & SAILHUD_FLAG_SONAR) == 0)
        return;

    SAILHUD_SHAKE(work, shake);

    AnimatorSprite *animator = &work->animators[SAILHUD_ANI_SONAR];
    if (manager->timer == SAILHUD_SONAR_TIME)
        animator->animAdvance = SAILHUD_ANIMATOR_SONAR_SPEED;
    AnimatorSprite__ProcessAnimationFast(animator);
    SAILHUD_PLACE(work, animator, SAILHUD_ANI_SONAR, shake);
    animator->flags &= ~ANIMATOR_FLAG_FLIP_X;
    AnimatorSprite__DrawFrame(animator);
    animator->pos.x = shake.x + (work->position[SAILHUD_ANI_SONAR].x >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_SONAR].x >> FX32_SHIFT);
    animator->pos.x += SAILHUD_SONAR_WIDTH_A;
    animator->pos.y = shake.y + (work->position[SAILHUD_ANI_SONAR].y >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_SONAR].y >> FX32_SHIFT);
    animator->flags |= ANIMATOR_FLAG_FLIP_X;
    AnimatorSprite__DrawFrame(animator);

    if ((animator->flags & ANIMATOR_FLAG_DID_FINISH) != 0)
    {
        work->sonarPingCount++;
        if ((work->sonarPingCount & 7) == 0 && work->health != 0)
            SailAudio__PlaySpatialSequence(NULL, SND_SAIL_SEQARC_ARC_VOYAGE_SE_SEQ_SE_SONAR, NULL);
    }

    animator = &work->animators[SAILHUD_ANI_SONAR_FRAME];
    AnimatorSprite__ProcessAnimationFast(animator);
    SAILHUD_PLACE(work, animator, SAILHUD_ANI_SONAR_FRAME, shake);
    animator->flags &= ~ANIMATOR_FLAG_FLIP_X;
    AnimatorSprite__DrawFrame(animator);
    animator->pos.x = shake.x + (work->position[SAILHUD_ANI_SONAR_FRAME].x >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_SONAR_FRAME].x >> FX32_SHIFT);
    animator->pos.x += SAILHUD_SONAR_WIDTH_B;
    animator->pos.y = shake.y + (work->position[SAILHUD_ANI_SONAR_FRAME].y >> FX32_SHIFT) + (work->introOffset[SAILHUD_ANI_SONAR_FRAME].y >> FX32_SHIFT);
    animator->flags |= ANIMATOR_FLAG_FLIP_X;
    AnimatorSprite__DrawFrame(animator);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	bl SailManager__GetWork
	add r2, sp, #0
	mov r1, #0
	strh r1, [r2]
	strh r1, [r2, #2]
	ldr r1, [r5, #0]
	tst r1, #4
	ldmneia sp!, {r3, r4, r5, pc}
	tst r1, #0x400
	ldmeqia sp!, {r3, r4, r5, pc}
	ldrsh r1, [r5, #0x32]
	cmp r1, #0
	beq _021775C8
	mov r1, r1, asr #1
	ldr r2, =gStageTaskShakeOffsetTable
	and r1, r1, #0xf
	ldrsb r1, [r2, r1]
	strh r1, [sp]
	ldrsh r1, [r5, #0x32]
	mov r1, r1, asr #1
	add r1, r1, #1
	and r1, r1, #0xf
	ldrsb r1, [r2, r1]
	strh r1, [sp, #2]
_021775C8:
	ldr r1, [r0, #0x1c]
	add r0, r5, #0x28c
	cmp r1, #0x14
	add r4, r0, #0x1000
	ldreq r0, =0x0000100C
	mov r1, #0
	streq r0, [r4, #0x38]
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r5, #0x2000
	ldrsh r3, [sp]
	ldr r2, [r0, #0x94c]
	ldr r1, [r0, #0xc6c]
	add r2, r3, r2, asr #12
	add r1, r2, r1, asr #12
	strh r1, [r4, #8]
	ldr r1, [r0, #0x950]
	ldrsh r2, [sp, #2]
	ldr r0, [r0, #0xc70]
	add r1, r2, r1, asr #12
	add r0, r1, r0, asr #12
	strh r0, [r4, #0xa]
	ldr r1, [r4, #0x3c]
	mov r0, r4
	bic r1, r1, #0x80
	str r1, [r4, #0x3c]
	bl AnimatorSprite__DrawFrame
	add r1, r5, #0x2000
	ldrsh r3, [sp]
	ldr r2, [r1, #0x94c]
	ldr r0, [r1, #0xc6c]
	add r2, r3, r2, asr #12
	add r0, r2, r0, asr #12
	strh r0, [r4, #8]
	ldrsh r2, [r4, #8]
	mov r0, r4
	add r2, r2, #0xe0
	strh r2, [r4, #8]
	ldr r2, [r1, #0x950]
	ldrsh r3, [sp, #2]
	ldr r1, [r1, #0xc70]
	add r2, r3, r2, asr #12
	add r1, r2, r1, asr #12
	strh r1, [r4, #0xa]
	ldr r1, [r4, #0x3c]
	orr r1, r1, #0x80
	str r1, [r4, #0x3c]
	bl AnimatorSprite__DrawFrame
	ldr r0, [r4, #0x3c]
	tst r0, #0x40000000
	beq _021776CC
	ldrh r0, [r5, #0x72]
	add r0, r0, #1
	strh r0, [r5, #0x72]
	ldrh r0, [r5, #0x72]
	tst r0, #7
	bne _021776CC
	ldr r0, [r5, #0x10]
	cmp r0, #0
	beq _021776CC
	mov r0, #0
	mov r2, r0
	mov r1, #0x42
	bl SailAudio__PlaySpatialSequence
_021776CC:
	add r0, r5, #0x2f0
	add r4, r0, #0x1000
	mov r1, #0
	mov r0, r4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r5, #0x2000
	ldrsh r3, [sp]
	ldr r2, [r0, #0x954]
	ldr r1, [r0, #0xc74]
	add r2, r3, r2, asr #12
	add r1, r2, r1, asr #12
	strh r1, [r4, #8]
	ldrsh r2, [sp, #2]
	ldr r1, [r0, #0x958]
	ldr r0, [r0, #0xc78]
	add r1, r2, r1, asr #12
	add r0, r1, r0, asr #12
	strh r0, [r4, #0xa]
	ldr r1, [r4, #0x3c]
	mov r0, r4
	bic r1, r1, #0x80
	str r1, [r4, #0x3c]
	bl AnimatorSprite__DrawFrame
	add r1, r5, #0x2000
	ldrsh r3, [sp]
	ldr r2, [r1, #0x954]
	ldr r0, [r1, #0xc74]
	add r2, r3, r2, asr #12
	add r0, r2, r0, asr #12
	strh r0, [r4, #8]
	ldrsh r2, [r4, #8]
	mov r0, r4
	add r2, r2, #0x100
	strh r2, [r4, #8]
	ldrsh r3, [sp, #2]
	ldr r2, [r1, #0x958]
	ldr r1, [r1, #0xc78]
	add r2, r3, r2, asr #12
	add r1, r2, r1, asr #12
	strh r1, [r4, #0xa]
	ldr r1, [r4, #0x3c]
	orr r1, r1, #0x80
	str r1, [r4, #0x3c]
	bl AnimatorSprite__DrawFrame
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Releases an enemy's health bar.
NONMATCH_FUNC void SailEnemyHealthBar__Destructor(Task *task)
{
#ifdef NON_MATCHING
    u16 i;

    TaskGetWorkCurrent(SailEnemyHealthBar);
    SailEnemyHealthBar *work = TaskGetWork(task, SailEnemyHealthBar);

    ObjDataRelease(GetObjectDataWork(SAILHUD_FILE_SIL_FIX));

    AnimatorSprite *animators = &work->aniFull;
    for (i = 0; i < 3; i++)
    {
        AnimatorSprite *animator = &animators[i];

        if (animator->vramPixels != NULL)
            VRAMSystem__FreeSpriteVram(FALSE, animator->vramPixels);
        animator->vramPixels = NULL;
        ObjDrawReleaseSpritePalette(animator->cParam.palette);
    }

    AnimatorSprite *aniFrame = &work->aniFrame;
    if (aniFrame->vramPixels != NULL)
        VRAMSystem__FreeSpriteVram(FALSE, aniFrame->vramPixels);
    aniFrame->vramPixels = NULL;
    ObjDrawReleaseSpritePalette(aniFrame->cParam.palette);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, lr}
	mov r4, r0
	bl GetCurrentTaskWork_
	mov r0, r4
	bl GetTaskWork_
	mov r7, r0
	mov r0, #0x42
	bl GetObjectFileWork
	bl ObjDataRelease
	mov r8, #0
	add r6, r7, #0x10
	mov r5, r8
	mov r4, r8
	mov r9, #0x64
_021777C4:
	mla r10, r8, r9, r6
	ldr r1, [r10, #0x44]
	cmp r1, #0
	beq _021777DC
	mov r0, r5
	bl VRAMSystem__FreeSpriteVram
_021777DC:
	str r4, [r10, #0x44]
	ldrh r0, [r10, #0x50]
	and r0, r0, #0xff
	bl ObjDrawReleaseSpritePalette
	add r0, r8, #1
	mov r0, r0, lsl #0x10
	mov r8, r0, lsr #0x10
	cmp r8, #3
	blo _021777C4
	add r4, r7, #0x13c
	ldr r1, [r4, #0x44]
	cmp r1, #0
	beq _02177818
	mov r0, #0
	bl VRAMSystem__FreeSpriteVram
_02177818:
	mov r0, #0
	str r0, [r4, #0x44]
	ldrh r0, [r4, #0x50]
	and r0, r0, #0xff
	bl ObjDrawReleaseSpritePalette
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Keeps the bar over its enemy. It goes a while after the enemy is destroyed.
NONMATCH_FUNC void SailEnemyHealthBar__Main(void)
{
#ifdef NON_MATCHING
    SailEnemyHealthBar *work = TaskGetWorkCurrent(SailEnemyHealthBar);
    SailObject *enemy        = GetStageTaskWorker(work->target, SailObject);

    work->pips = FX_Div(enemy->health, work->healthPerPip) >> FX32_SHIFT;

    if ((work->target->flag & STAGE_TASK_FLAG_DESTROYED) != 0 || enemy->health <= 0)
        work->vanishTimer = 64;

    work->vanishTimer++;
    if (work->vanishTimer >= 64)
    {
        enemy->healthBar = NULL;
        DestroyCurrentTask();
        return;
    }

    s16 pips         = work->pips;
    VecFx32 position = work->target->position;
    position.y       = -position.y;
    position.y += enemy->collisionOffset.y + enemy->collider[0].hitCheck.box.size.x;
    position.y += work->offsetY;

    int x;
    int y;
    if (NNS_G3dWorldPosToScrPos(&position, &x, &y) != 0)
        return;

    for (s32 i = 0; i < 4; i++)
    {
        AnimatorSprite *animator = &work->aniFull;

        if (pips <= 0)
        {
            animator = &work->aniEmpty;
        }
        else if (pips < 8)
        {
            animator = &work->aniPartial;
            AnimatorSprite__SetAnimation(animator, (u16)(0x15 + (8 - pips)));
            AnimatorSprite__ProcessAnimationFast(animator);
        }

        animator->pos.x = x + i * 8 - 16;
        animator->pos.y = y;
        AnimatorSprite__DrawFrame(animator);
        pips -= 8;
    }

    work->aniFrame.pos.x = x - 17;
    work->aniFrame.pos.y = y;
    AnimatorSprite__DrawFrame(&work->aniFrame);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, lr}
	sub sp, sp, #0x14
	bl GetCurrentTaskWork_
	mov r7, r0
	ldr r0, [r7, #0]
	ldr r1, [r7, #8]
	ldr r5, [r0, #0x124]
	ldr r0, [r5, #0x11c]
	bl FX_Div
	mov r0, r0, asr #0xc
	strh r0, [r7, #6]
	ldr r0, [r7, #0]
	ldr r0, [r0, #0x18]
	tst r0, #4
	bne _02177878
	ldr r0, [r5, #0x11c]
	cmp r0, #0
	bgt _02177880
_02177878:
	mov r0, #0x40
	strh r0, [r7, #4]
_02177880:
	ldrh r0, [r7, #4]
	add r0, r0, #1
	strh r0, [r7, #4]
	ldrh r0, [r7, #4]
	cmp r0, #0x40
	blo _021778AC
	mov r0, #0
	str r0, [r5, #0x168]
	bl DestroyCurrentTask
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, pc}
_021778AC:
	ldr r0, [r7, #0]
	ldrsh r4, [r7, #6]
	add r0, r0, #0x44
	add r3, sp, #8
	ldmia r0, {r0, r1, r2}
	stmia r3, {r0, r1, r2}
	ldr r0, [sp, #0xc]
	add r1, sp, #4
	rsb r8, r0, #0
	str r8, [sp, #0xc]
	ldr r6, [r5, #8]
	ldr r0, [r5, #0x50]
	add r2, sp, #0
	add r0, r6, r0
	add r6, r8, r0
	str r6, [sp, #0xc]
	ldr r5, [r7, #0xc]
	mov r0, r3
	add r3, r6, r5
	str r3, [sp, #0xc]
	bl NNS_G3dWorldPosToScrPos
	cmp r0, #0
	addne sp, sp, #0x14
	ldmneia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, pc}
	mov r9, #0
	mov r10, r9
	mov r5, r9
	mov r6, #0x15
_0217791C:
	add r8, r7, #0x10
	cmp r4, #0
	addle r8, r7, #0x74
	ble _02177960
	cmp r4, #8
	bge _02177960
	rsb r0, r4, #8
	add r0, r6, r0
	mov r0, r0, lsl #0x10
	mov r1, r0, lsr #0x10
	add r0, r7, #0xd8
	mov r8, r0
	bl AnimatorSprite__SetAnimation
	mov r1, r5
	mov r2, r5
	mov r0, r8
	bl AnimatorSprite__ProcessAnimation
_02177960:
	ldr r1, [sp, #4]
	mov r0, r8
	add r1, r1, r10
	sub r1, r1, #0x10
	strh r1, [r8, #8]
	ldr r1, [sp]
	strh r1, [r8, #0xa]
	bl AnimatorSprite__DrawFrame
	sub r0, r4, #8
	mov r0, r0, lsl #0x10
	add r9, r9, #1
	cmp r9, #4
	mov r4, r0, asr #0x10
	add r10, r10, #8
	blt _0217791C
	ldr r1, [sp, #4]
	add r0, r7, #0x13c
	sub r1, r1, #0x11
	strh r1, [r0, #8]
	ldr r1, [sp]
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	add sp, sp, #0x14
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Flickers the popped-up points and takes them away.
NONMATCH_FUNC void SailScoreBonus__Main(void)
{
#ifdef NON_MATCHING
    SailScoreBonus *work = TaskGetWorkCurrent(SailScoreBonus);
    SailManager *manager = SailManager__GetWork();

    work->lifeTimer--;
    if (work->lifeTimer == 0)
    {
        DestroyCurrentTask();
        return;
    }

    if (work->lifeTimer > 8 || (work->lifeTimer & 1) != 0)
        SailHUD__DrawNumbers(manager->hud, work->num1, work->num2, work->posX, work->posY, 0, work->offsetY);

    if (work->offsetY != 0)
        work->offsetY--;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	bl GetCurrentTaskWork_
	mov r4, r0
	bl SailManager__GetWork
	ldrh r1, [r4, #4]
	sub r1, r1, #1
	strh r1, [r4, #4]
	ldrh r1, [r4, #4]
	cmp r1, #0
	bne _021779F8
	bl DestroyCurrentTask
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
_021779F8:
	cmp r1, #8
	bhi _02177A08
	tst r1, #1
	beq _02177A34
_02177A08:
	ldrsh r2, [r4, #2]
	mov r1, #0
	str r2, [sp]
	str r1, [sp, #4]
	ldrh r1, [r4, #6]
	str r1, [sp, #8]
	ldrh r2, [r4, #8]
	ldrsh r3, [r4, #0]
	ldr r0, [r0, #0xa4]
	ldr r1, [r4, #0xc]
	bl SailHUD__DrawNumbers
_02177A34:
	ldrh r0, [r4, #6]
	cmp r0, #0
	subne r0, r0, #1
	strneh r0, [r4, #6]
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Draws popped-up points, the digits rising one after the other, and the multiplier if there is one.
NONMATCH_FUNC void SailHUD__DrawNumbers(SailHUD *hud, u32 num1, u32 num2, u16 x, s16 y, u16 a6, u16 offsetY)
{
#ifdef NON_MATCHING
    BOOL shown = FALSE;

    for (s16 i = SAILHUD_DIGITS - 1; i >= 0; i--)
    {
        u32 digit = (num1 >> (i * 4)) & 0xF;

        if (i < a6 || i == 0)
            shown = TRUE;

        if (digit != 0 || shown)
        {
            AnimatorSprite *animator = &hud->animators[SAILHUD_ANI_POINTS_DIGIT + digit];

            animator->pos.x = x - i * 5;
            animator->pos.y = y;
            shown           = TRUE;
            if (offsetY - i > 0)
                animator->pos.y += offsetY - i;
            AnimatorSprite__DrawFrame(animator);
        }
    }

    if (num2 <= 1)
        return;

    AnimatorSprite *aniLabel = &hud->animators[SAILHUD_ANI_POINTS_LABEL];
    aniLabel->pos.x          = x + 5;
    aniLabel->pos.y          = y;
    aniLabel->pos.y -= offsetY;
    AnimatorSprite__DrawFrame(aniLabel);

    AnimatorSprite *aniMultiplier = &hud->animators[SAILHUD_ANI_POINTS_DIGIT + num2];
    aniMultiplier->pos.x          = x + 10;
    aniMultiplier->pos.y          = y;
    aniMultiplier->pos.y -= offsetY;
    AnimatorSprite__DrawFrame(aniMultiplier);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x10
	ldrh r11, [sp, #0x3c]
	str r0, [sp]
	add r0, r0, #0x94
	ldrsh r9, [sp, #0x38]
	ldrh r7, [sp, #0x40]
	str r1, [sp, #4]
	str r2, [sp, #8]
	mov r10, r3
	mov r4, #0
	mov r8, #7
	mov r5, #0x1c
	mov r6, #0x23
	str r0, [sp, #0xc]
_02177A88:
	ldr r0, [sp, #4]
	cmp r8, r11
	mov r0, r0, lsr r5
	and r0, r0, #0xf
	blt _02177AA4
	cmp r8, #0
	bne _02177AA8
_02177AA4:
	mov r4, #1
_02177AA8:
	cmp r0, #0
	cmpeq r4, #0
	beq _02177AEC
	add r2, r0, #0x30
	ldr r0, [sp, #0xc]
	mov r1, #0x64
	mla r0, r2, r1, r0
	sub r1, r10, r6
	strh r1, [r0, #8]
	sub r2, r7, r8
	strh r9, [r0, #0xa]
	cmp r2, #0
	ldrgtsh r1, [r0, #0xa]
	mov r4, #1
	addgt r1, r1, r2
	strgth r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
_02177AEC:
	sub r5, r5, #4
	sub r6, r6, #5
	sub r0, r8, #1
	mov r0, r0, lsl #0x10
	movs r8, r0, asr #0x10
	bpl _02177A88
	ldr r0, [sp, #8]
	cmp r0, #1
	addls sp, sp, #0x10
	ldmlsia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r0, [sp]
	add r1, r10, #5
	add r0, r0, #0x33c
	add r0, r0, #0x1400
	strh r1, [r0, #8]
	strh r9, [r0, #0xa]
	ldrsh r2, [r0, #0xa]
	ldrh r1, [sp, #0x40]
	sub r1, r2, r1
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	ldr r0, [sp]
	add r2, r0, #0x94
	ldr r0, [sp, #8]
	add r1, r0, #0x30
	mov r0, #0x64
	mla r0, r1, r0, r2
	add r1, r10, #0xa
	strh r1, [r0, #8]
	strh r9, [r0, #0xa]
	ldrsh r2, [r0, #0xa]
	ldrh r1, [sp, #0x40]
	sub r1, r2, r1
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	add sp, sp, #0x10
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Draws a number with the results' digits.
NONMATCH_FUNC void SailHUD__DrawResultNumber(SailHUD *a1, u32 a2, u16 a3, s16 a4, u16 a5)
{
#ifdef NON_MATCHING
    BOOL shown = FALSE;

    for (s16 i = SAILHUD_DIGITS - 1; i >= 0; i--)
    {
        u32 digit = (a2 >> (i * 4)) & 0xF;

        if (i < a5 || i == 0)
            shown = TRUE;

        if (digit != 0 || shown)
        {
            AnimatorSprite *animator = &a1->animators[SAILHUD_ANI_VALUE_DIGIT + digit];

            animator->pos.x = a3 - i * 10;
            animator->pos.y = a4;
            shown           = TRUE;
            AnimatorSprite__DrawFrame(animator);
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	ldrh r9, [sp, #0x28]
	mov r10, r1
	mov r11, r2
	str r3, [sp]
	mov r6, #0
	mov r5, #7
	mov r7, #0x1c
	mov r8, #0x46
	add r4, r0, #0x94
_02177BA8:
	mov r0, r10, lsr r7
	and r0, r0, #0xf
	cmp r5, r9
	blt _02177BC0
	cmp r5, #0
	bne _02177BC4
_02177BC0:
	mov r6, #1
_02177BC4:
	cmp r0, #0
	cmpeq r6, #0
	beq _02177BF4
	add r1, r0, #0x4c
	mov r0, #0x64
	mla r0, r1, r0, r4
	sub r1, r11, r8
	strh r1, [r0, #8]
	ldr r1, [sp]
	mov r6, #1
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
_02177BF4:
	sub r0, r5, #1
	mov r0, r0, lsl #0x10
	sub r7, r7, #4
	movs r5, r0, asr #0x10
	sub r8, r8, #0xa
	bpl _02177BA8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Draws a time, with the marks between minutes, seconds and hundredths. a6 is the style's first digit, a7 the step
// between digits, a8 the extra space between pairs and a9 a palette to draw it with, or 0 for the digits' own.
NONMATCH_FUNC void SailHUD__DrawTime(SailHUD *a1, u32 a2, u16 a3, s16 a4, u16 a5, u16 a6, u16 a7, u16 a8, s32 a9)
{
#ifdef NON_MATCHING
    BOOL shown = FALSE;
    u8 savedRow;

    if (a9 != 0)
        savedRow = ObjDrawGetRowForID(SAILHUD_PALETTE_NUMBER);

    AnimatorSprite *aniMinutes = &a1->animators[a6 + SAILHUD_ANI_SEPARATOR];
    AnimatorSprite *aniSeconds = &a1->animators[a6 + SAILHUD_ANI_SEPARATOR_2];

    for (s16 i = SAILHUD_DIGITS - 1; i >= 0; i--)
    {
        u32 digit = (a2 >> (i * 4)) & 0xF;

        if (i < a5 || i == 0)
            shown = TRUE;

        if (digit == 0 && !shown)
            continue;

        AnimatorSprite *animator = &a1->animators[a6 + digit];
        shown                    = TRUE;
        if (a9 != 0)
            animator->cParam.palette = ObjDrawGetRowForID(a9);
        animator->pos.x = a3 - ((i >> 1) * (s16)a8 + i * (s16)a7);
        animator->pos.y = a4;
        AnimatorSprite__DrawFrame(animator);
        if (a9 != 0)
            animator->cParam.palette = savedRow;

        if (i == 4 || i == 6)
        {
            s32 digitX = animator->pos.x;

            animator = aniMinutes;
            if (a9 != 0)
                animator->cParam.palette = ObjDrawGetRowForID(a9);
            animator->pos.x = digitX + (s16)a7 + ((s16)a8 >> 4);
            animator->pos.y = a4;
            AnimatorSprite__DrawFrame(animator);
            if (a9 != 0)
                animator->cParam.palette = savedRow;
        }

        if (i == 2)
        {
            s16 digitX = animator->pos.x;

            if (a9 != 0)
                aniSeconds->cParam.palette = ObjDrawGetRowForID(a9);
            aniSeconds->pos.x = digitX + (s16)a7 + ((s16)a8 >> 4);
            aniSeconds->pos.y = a4;
            AnimatorSprite__DrawFrame(aniSeconds);
            if (a9 != 0)
                aniSeconds->cParam.palette = savedRow;
        }
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x2c
	ldr r10, [sp, #0x60]
	mov r4, r0
	str r2, [sp, #4]
	mov r0, #0
	str r1, [sp]
	mov r11, r3
	cmp r10, #0
	str r0, [sp, #0x24]
	beq _02177C48
	ldr r0, =0x00000406
	bl ObjDrawGetRowForID
	str r0, [sp, #0x1c]
_02177C48:
	ldrh r0, [sp, #0x54]
	mov r2, #0x64
	ldrsh r8, [sp, #0x58]
	str r0, [sp, #0xc]
	add r0, r4, #0x94
	str r0, [sp, #0x28]
	ldr r0, [sp, #0xc]
	mov r1, r10, lsl #0x10
	add r4, r0, #0xa
	add r3, r0, #0xb
	ldr r0, [sp, #0x28]
	ldrsh r5, [sp, #0x5c]
	mla r6, r4, r2, r0
	mla r7, r3, r2, r0
	ldrh r0, [sp, #0x50]
	mov r9, #7
	str r0, [sp, #0x10]
	mov r0, r1, asr #0x10
	str r0, [sp, #8]
	mov r0, #0x1c
	str r0, [sp, #0x18]
	rsb r0, r8, r8, lsl #3
	str r0, [sp, #0x14]
_02177CA4:
	ldr r0, [sp, #0x10]
	ldr r1, [sp]
	cmp r9, r0
	ldr r0, [sp, #0x18]
	mov r0, r1, lsr r0
	and r1, r0, #0xf
	blt _02177CC8
	cmp r9, #0
	bne _02177CD0
_02177CC8:
	mov r0, #1
	str r0, [sp, #0x24]
_02177CD0:
	cmp r1, #0
	ldreq r0, [sp, #0x24]
	cmpeq r0, #0
	beq _02177DD8
	ldr r0, [sp, #0xc]
	cmp r10, #0
	add r2, r0, r1
	ldr r0, [sp, #0x28]
	mov r1, #0x64
	mla r4, r2, r1, r0
	mov r0, #1
	str r0, [sp, #0x24]
	beq _02177D10
	ldr r0, [sp, #8]
	bl ObjDrawGetRowForID
	strh r0, [r4, #0x50]
_02177D10:
	ldr r0, [sp, #0x14]
	mov r1, r9, asr #1
	mla r2, r1, r5, r0
	ldr r0, [sp, #4]
	sub r0, r0, r2
	strh r0, [r4, #8]
	strh r11, [r4, #0xa]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	cmp r10, #0
	ldrne r0, [sp, #0x1c]
	strneh r0, [r4, #0x50]
	cmp r9, #4
	cmpne r9, #6
	bne _02177D94
	ldrsh r0, [r4, #8]
	cmp r10, #0
	mov r4, r6
	str r0, [sp, #0x20]
	beq _02177D6C
	ldr r0, [sp, #8]
	bl ObjDrawGetRowForID
	strh r0, [r6, #0x50]
_02177D6C:
	ldr r0, [sp, #0x20]
	add r0, r0, r8
	add r0, r0, r5, asr #4
	strh r0, [r6, #8]
	strh r11, [r6, #0xa]
	mov r0, r6
	bl AnimatorSprite__DrawFrame
	cmp r10, #0
	ldrne r0, [sp, #0x1c]
	strneh r0, [r6, #0x50]
_02177D94:
	cmp r9, #2
	bne _02177DD8
	ldrsh r4, [r4, #8]
	cmp r10, #0
	beq _02177DB4
	ldr r0, [sp, #8]
	bl ObjDrawGetRowForID
	strh r0, [r7, #0x50]
_02177DB4:
	add r0, r4, r8
	add r0, r0, r5, asr #4
	strh r0, [r7, #8]
	strh r11, [r7, #0xa]
	mov r0, r7
	bl AnimatorSprite__DrawFrame
	cmp r10, #0
	ldrne r0, [sp, #0x1c]
	strneh r0, [r7, #0x50]
_02177DD8:
	ldr r0, [sp, #0x18]
	sub r0, r0, #4
	str r0, [sp, #0x18]
	ldr r0, [sp, #0x14]
	sub r0, r0, r8
	str r0, [sp, #0x14]
	sub r0, r9, #1
	mov r0, r0, lsl #0x10
	movs r9, r0, asr #0x10
	bpl _02177CA4
	add sp, sp, #0x2c
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Draws the score.
NONMATCH_FUNC void SailHUD__DrawScore(SailHUD *a1, u16 a2, u16 a3, s32 a4)
{
#ifdef NON_MATCHING
    Vec2Fx16 shake;
    BOOL shown = FALSE;

    shake.x = 0;
    shake.y = 0;
    SAILHUD_SHAKE(a1, shake);

    for (s16 i = SAILHUD_DIGITS - 1; i >= 0; i--)
    {
        u32 digit = (a1->scoreDigits >> (i * 4)) & 0xF;

        if (i < a4 || i == 0)
            shown = TRUE;

        if (digit != 0 || shown)
        {
            AnimatorSprite *animator = &a1->animators[SAILHUD_ANI_SCORE_DIGIT + digit];

            shown           = TRUE;
            animator->pos.x = a2 + shake.x - i * 6;
            animator->pos.y = a3 + shake.y;
            AnimatorSprite__DrawFrame(animator);
        }
    }

    a1->scoreDigitsPrev = a1->scoreDigits;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #8
	add r4, sp, #4
	mov r6, #0
	mov r10, r0
	strh r6, [r4]
	strh r6, [r4, #2]
	ldrsh r0, [r10, #0x32]
	mov r9, r1
	mov r11, r2
	str r3, [sp]
	cmp r0, #0
	beq _02177E6C
	mov r0, r0, asr #1
	ldr r1, =gStageTaskShakeOffsetTable
	and r0, r0, #0xf
	ldrsb r0, [r1, r0]
	strh r0, [sp, #4]
	ldrsh r0, [r10, #0x32]
	mov r0, r0, asr #1
	add r0, r0, #1
	and r0, r0, #0xf
	ldrsb r0, [r1, r0]
	strh r0, [sp, #6]
_02177E6C:
	mov r5, #7
	mov r7, #0x1c
	mov r8, #0x2a
	add r4, r10, #0x94
_02177E7C:
	ldr r0, [sp]
	ldr r1, [r10, #0x88]
	cmp r5, r0
	mov r0, r1, lsr r7
	and r0, r0, #0xf
	blt _02177E9C
	cmp r5, #0
	bne _02177EA0
_02177E9C:
	mov r6, #1
_02177EA0:
	cmp r0, #0
	cmpeq r6, #0
	beq _02177EDC
	add r1, r0, #0x40
	mov r0, #0x64
	mla r0, r1, r0, r4
	ldrsh r1, [sp, #4]
	mov r6, #1
	add r1, r9, r1
	sub r1, r1, r8
	strh r1, [r0, #8]
	ldrsh r1, [sp, #6]
	add r1, r11, r1
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
_02177EDC:
	sub r0, r5, #1
	mov r0, r0, lsl #0x10
	sub r7, r7, #4
	movs r5, r0, asr #0x10
	sub r8, r8, #6
	bpl _02177E7C
	ldr r0, [r10, #0x88]
	str r0, [r10, #0x8c]
	add sp, sp, #8
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Draws the combo, its digits jumping as they change.
NONMATCH_FUNC void SailHUD__DrawCombo(SailHUD *a1, u16 a2, u16 a3, s32 a4)
{
#ifdef NON_MATCHING
    Vec2Fx16 shake;
    BOOL shown = FALSE;

    shake.x = 0;
    shake.y = 0;
    if (a1->comboDigits == 0)
    {
        a1->comboDigitsPrev = 0;
        return;
    }

    SAILHUD_SHAKE(a1, shake);

    if (a1->comboDigitsPrev != a1->comboDigits)
    {
        if (a1->comboDigitsPrev == 0)
            a1->comboBounce[3] = 4;

        for (s16 i = 0; i < 3; i++)
        {
            if ((a1->comboDigitsPrev & (0xF << (i * 4))) != (a1->comboDigits & (0xF << (i * 4))))
                a1->comboBounce[i] = 4 + i * 2;
        }
    }

    for (s16 i = SAILHUD_DIGITS - 1; i >= 0; i--)
    {
        u32 digit = (a1->comboDigits >> (i * 4)) & 0xF;

        if (i < a4 || i == 0)
            shown = TRUE;

        if (digit != 0 || shown)
        {
            AnimatorSprite *animator = &a1->animators[SAILHUD_ANI_COMBO_DIGIT + i];

            shown = TRUE;
            AnimatorSprite__SetAnimation(animator, digit);
            animator->pos.x = a2 + shake.x - i * 12;
            animator->pos.y = a3 + shake.y - a1->comboBounce[i];
            AnimatorSprite__ProcessAnimationFast(animator);
            AnimatorSprite__DrawFrame(animator);
            if (a1->comboBounce[i] != 0)
                a1->comboBounce[i]--;
        }
    }

    AnimatorSprite *aniLabel = &a1->animators[SAILHUD_ANI_COMBO_LABEL];
    aniLabel->pos.x          = a2 + 8 + shake.x;
    aniLabel->pos.y          = a3 - 12 + shake.y + a1->comboBounce[3] * 2;
    AnimatorSprite__DrawFrame(aniLabel);
    if (a1->comboBounce[3] != 0)
        a1->comboBounce[3]--;

    a1->comboDigitsPrev = a1->comboDigits;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0xc
	add r5, sp, #8
	mov r4, #0
	mov r10, r0
	strh r4, [r5]
	strh r4, [r5, #2]
	ldr r0, [r10, #0x78]
	mov r9, r1
	mov r11, r2
	str r3, [sp]
	cmp r0, #0
	addeq sp, sp, #0xc
	streq r0, [r10, #0x7c]
	ldmeqia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldrsh r0, [r10, #0x32]
	cmp r0, #0
	beq _02177F7C
	mov r0, r0, asr #1
	ldr r1, =gStageTaskShakeOffsetTable
	and r0, r0, #0xf
	ldrsb r0, [r1, r0]
	strh r0, [sp, #8]
	ldrsh r0, [r10, #0x32]
	mov r0, r0, asr #1
	add r0, r0, #1
	and r0, r0, #0xf
	ldrsb r0, [r1, r0]
	strh r0, [sp, #0xa]
_02177F7C:
	ldr r1, [r10, #0x7c]
	ldr r0, [r10, #0x78]
	cmp r1, r0
	beq _02177FE0
	cmp r1, #0
	moveq r0, #4
	mov r6, #0
	streqh r0, [r10, #0x86]
	mov r1, r6
	mov r2, #4
	mov r0, #0xf
_02177FA8:
	ldr r5, [r10, #0x7c]
	ldr r3, [r10, #0x78]
	and r5, r5, r0, lsl r1
	and r3, r3, r0, lsl r1
	cmp r5, r3
	addne r3, r10, r6, lsl #1
	strneh r2, [r3, #0x80]
	add r3, r6, #1
	mov r3, r3, lsl #0x10
	mov r6, r3, asr #0x10
	cmp r6, #3
	add r1, r1, #4
	add r2, r2, #2
	blt _02177FA8
_02177FE0:
	add r0, r10, #0x94
	mov r8, #7
	mov r6, #0x1c
	mov r7, #0x54
	str r0, [sp, #4]
_02177FF4:
	ldr r0, [sp]
	ldr r1, [r10, #0x78]
	cmp r8, r0
	mov r0, r1, lsr r6
	and r3, r0, #0xf
	blt _02178014
	cmp r8, #0
	bne _02178018
_02178014:
	mov r4, #1
_02178018:
	cmp r3, #0
	cmpeq r4, #0
	beq _0217809C
	ldr r0, [sp, #4]
	add r2, r8, #0x3b
	mov r1, #0x64
	mla r5, r2, r1, r0
	mov r0, r3, lsl #0x10
	mov r1, r0, lsr #0x10
	mov r0, r5
	mov r4, #1
	bl AnimatorSprite__SetAnimation
	ldrsh r2, [sp, #8]
	add r1, r10, r8, lsl #1
	mov r0, r5
	add r2, r9, r2
	sub r2, r2, r7
	strh r2, [r5, #8]
	ldrsh ip, [sp, #0xa]
	ldrsh r3, [r1, #0x80]
	mov r1, #0
	add ip, r11, ip
	sub r3, ip, r3
	mov r2, r1
	strh r3, [r5, #0xa]
	bl AnimatorSprite__ProcessAnimation
	mov r0, r5
	bl AnimatorSprite__DrawFrame
	add r1, r10, r8, lsl #1
	ldrsh r0, [r1, #0x80]
	cmp r0, #0
	subne r0, r0, #1
	strneh r0, [r1, #0x80]
_0217809C:
	sub r0, r8, #1
	mov r0, r0, lsl #0x10
	movs r8, r0, asr #0x10
	sub r6, r6, #4
	sub r7, r7, #0xc
	bpl _02177FF4
	ldrsh r1, [sp, #8]
	add r0, r10, #0x930
	add r2, r9, #8
	add r1, r2, r1
	add r0, r0, #0x1000
	strh r1, [r0, #8]
	ldrsh r1, [sp, #0xa]
	sub r2, r11, #0xc
	ldrsh r3, [r10, #0x86]
	add r1, r2, r1
	add r1, r1, r3, lsl #1
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	ldrsh r0, [r10, #0x86]
	cmp r0, #0
	subne r0, r0, #1
	strneh r0, [r10, #0x86]
	ldr r0, [r10, #0x78]
	str r0, [r10, #0x7c]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}
