#include <sail/sailRampTrick.h>
#include <sail/sailManager.h>
#include <sail/sailPlayer.h>
#include <sail/sailAudio.h>
#include <sail/sailHUD.h>
#include <game/object/objectManager.h>
#include <game/audio/audio_sail.h>
#include <game/object/objData.h>
#include <game/graphics/vramSystem.h>
#include <game/input/touchInput.h>
#include <game/math/mtMath.h>
#include <stage/stageTask.h>

// --------------------
// CONSTANTS
// --------------------

#define SAILRAMPTRICK_PATTERN_RANDOM   30 // the ramp asks for any pattern
#define SAILRAMPTRICKSTEP_TRICK        0x07
#define SAILRAMPTRICKSTEP_LAST         0x10
#define SAILRAMPTRICKSTEP_CHAIN        0x20
#define SAILRAMPTRICK_ANIM_MARK        0x16 // the plain mark, with no direction
#define SAILRAMPTRICK_ANIM_MARK_CLOSE  0x17
#define SAILRAMPTRICK_ANIM_MARK_TAPPED 0x18
#define SAILRAMPTRICK_ANIM_CLOSE       5  // added to an arrow's animation when it closes unanswered
#define SAILRAMPTRICK_ANIM_TAPPED      10 // and when it is tapped
#define SAILRAMPTRICK_ANIM_SPEED       FLOAT_TO_FX32(2.0)
#define SAILRAMPTRICK_MISS_TIME        12 // frames the stylus may be lifted between two icons
#define SAILRAMPTRICK_SCORE_MAX        99999999

// --------------------
// PROTOTYPES
// --------------------

NOT_DECOMPILED void SailJetHUDCross__Create(VecFx32 *position);
NOT_DECOMPILED void EffectSailTrick__Create(VecFx32 *position);

static void SailRampTrick_Destructor(Task *task);
static void SailRampTrick_Main(void);
static void SailRampTrick_InitAnimators(SailRampTrick *work);
static void SailRampTrick_UpdateState(SailRampTrick *work);
static void SailRampTrick_SpawnIcons(SailRampTrick *work);
static void SailRampTrick_UpdateIcons(SailRampTrick *work);
static void SailRampTrick_GetIconCorners(s16 *corners, SailRampTrickIcon *icon);
static u16 SailRampTrick_StrokeHitsTriangle(u16 startX, u16 startY, u16 endX, u16 endY, s32 ax, s32 ay, s32 bx, s32 by, s32 cx, s32 cy);
static u16 SailRampTrick_PointInTriangle(s32 px, s32 py, s32 ax, s32 ay, s32 bx, s32 by, s32 cx, s32 cy);
static s32 SailRampTrick_LineSides(s32 ax, s32 ay, s32 bx, s32 by, s32 px, s32 py, s32 qx, s32 qy);
static u16 SailRampTrick_SegmentsCross(s32 ax, s32 ay, s32 bx, s32 by, s32 cx, s32 cy, s32 dx, s32 dy);
static void SailRampTrick_Draw(SailRampTrick *work);

// --------------------
// VARIABLES
// --------------------

// The icons of each ramp's pattern, up to the one marked as the last. x is counted from the first one's.
static const SailRampTrickStep sailRampTrickPatterns[SAILRAMPTRICK_PATTERN_COUNT][SAILRAMPTRICK_STEP_COUNT] = {
    // pattern 0
    {
        { 0x10, 0x80, 0x7C, 0x00 }, { 0x10, 0x80, 0x6C, 0x00 }, { 0x20, 0x80, 0x5C, 0x00 }, { 0x20, 0x80, 0x4C, 0x00 },
        { 0x30, 0x80, 0x3C, 0x11 },
    },
    // pattern 1
    {
        { 0x18, 0x80, 0x3C, 0x00 }, { 0x18, 0x80, 0x4C, 0x00 }, { 0x28, 0x80, 0x5C, 0x00 }, { 0x28, 0x80, 0x6C, 0x00 },
        { 0x38, 0x80, 0x7C, 0x12 },
    },
    // pattern 2
    {
        { 0x11, 0x6A, 0x88, 0x00 }, { 0x11, 0x72, 0x79, 0x00 }, { 0x21, 0x7A, 0x69, 0x00 }, { 0x21, 0x82, 0x59, 0x00 },
        { 0x31, 0x8A, 0x49, 0x00 }, { 0x31, 0x90, 0x38, 0x11 },
    },
    // pattern 3
    {
        { 0x1F, 0x90, 0x88, 0x00 }, { 0x1F, 0x88, 0x79, 0x00 }, { 0x2F, 0x80, 0x69, 0x00 }, { 0x2F, 0x78, 0x59, 0x00 },
        { 0x3F, 0x70, 0x49, 0x00 }, { 0x3F, 0x6A, 0x38, 0x11 },
    },
    // pattern 4
    {
        { 0x19, 0x90, 0x38, 0x00 }, { 0x19, 0x89, 0x47, 0x00 }, { 0x29, 0x81, 0x57, 0x00 }, { 0x29, 0x79, 0x67, 0x00 },
        { 0x39, 0x71, 0x77, 0x00 }, { 0x39, 0x6A, 0x88, 0x12 },
    },
    // pattern 5
    {
        { 0x17, 0x6A, 0x38, 0x00 }, { 0x17, 0x71, 0x47, 0x00 }, { 0x27, 0x79, 0x57, 0x00 }, { 0x27, 0x81, 0x67, 0x00 },
        { 0x37, 0x89, 0x77, 0x00 }, { 0x37, 0x90, 0x88, 0x12 },
    },
    // pattern 6
    {
        { 0x14, 0x50, 0x50, 0x00 }, { 0x14, 0x66, 0x56, 0x00 }, { 0x24, 0x7A, 0x56, 0x00 }, { 0x24, 0x8E, 0x56, 0x00 },
        { 0x34, 0xA2, 0x56, 0x00 }, { 0x34, 0xB4, 0x50, 0x11 },
    },
    // pattern 7
    {
        { 0x1C, 0xB4, 0x50, 0x00 }, { 0x1C, 0x9E, 0x4B, 0x00 }, { 0x2C, 0x8A, 0x4B, 0x00 }, { 0x2C, 0x76, 0x4B, 0x00 },
        { 0x3C, 0x62, 0x4B, 0x00 }, { 0x3C, 0x50, 0x50, 0x12 },
    },
    // pattern 8
    {
        { 0x10, 0x64, 0x7C, 0x00 }, { 0x10, 0x64, 0x6C, 0x00 }, { 0x20, 0x64, 0x5C, 0x00 }, { 0x20, 0x64, 0x4C, 0x00 },
        { 0x30, 0x64, 0x3C, 0x01 }, { 0x18, 0x9C, 0x3C, 0x20 }, { 0x18, 0x9C, 0x4C, 0x00 }, { 0x28, 0x9C, 0x5C, 0x00 },
        { 0x28, 0x9C, 0x6C, 0x00 }, { 0x38, 0x9C, 0x7C, 0x12 },
    },
    // pattern 9
    {
        { 0x10, 0x9C, 0x7C, 0x00 }, { 0x10, 0x9C, 0x6C, 0x00 }, { 0x20, 0x9C, 0x5C, 0x00 }, { 0x20, 0x9C, 0x4C, 0x00 },
        { 0x30, 0x9C, 0x3C, 0x01 }, { 0x18, 0x64, 0x3C, 0x20 }, { 0x18, 0x64, 0x4C, 0x00 }, { 0x28, 0x64, 0x5C, 0x00 },
        { 0x28, 0x64, 0x6C, 0x00 }, { 0x38, 0x64, 0x7C, 0x12 },
    },
    // pattern 10
    {
        { 0x18, 0x64, 0x3C, 0x00 }, { 0x18, 0x64, 0x4C, 0x00 }, { 0x28, 0x64, 0x5C, 0x00 }, { 0x28, 0x64, 0x6C, 0x00 },
        { 0x38, 0x64, 0x7C, 0x02 }, { 0x10, 0x9C, 0x7C, 0x20 }, { 0x10, 0x9C, 0x6C, 0x00 }, { 0x20, 0x9C, 0x5C, 0x00 },
        { 0x20, 0x9C, 0x4C, 0x00 }, { 0x30, 0x9C, 0x3C, 0x11 },
    },
    // pattern 11
    {
        { 0x18, 0x9C, 0x3C, 0x00 }, { 0x18, 0x9C, 0x4C, 0x00 }, { 0x28, 0x9C, 0x5C, 0x00 }, { 0x28, 0x9C, 0x6C, 0x00 },
        { 0x38, 0x9C, 0x7C, 0x02 }, { 0x10, 0x64, 0x7C, 0x20 }, { 0x10, 0x64, 0x6C, 0x00 }, { 0x20, 0x64, 0x5C, 0x00 },
        { 0x20, 0x64, 0x4C, 0x00 }, { 0x30, 0x64, 0x3C, 0x11 },
    },
    // pattern 12
    {
        { 0x11, 0x42, 0x88, 0x00 }, { 0x11, 0x4B, 0x79, 0x00 }, { 0x21, 0x53, 0x69, 0x00 }, { 0x21, 0x5B, 0x59, 0x00 },
        { 0x31, 0x62, 0x48, 0x01 }, { 0x17, 0x9A, 0x48, 0x20 }, { 0x17, 0xA2, 0x58, 0x00 }, { 0x27, 0xAA, 0x68, 0x00 },
        { 0x27, 0xB2, 0x78, 0x00 }, { 0x37, 0xB8, 0x88, 0x12 },
    },
    // pattern 13
    {
        { 0x1F, 0xB8, 0x88, 0x00 }, { 0x1F, 0xB0, 0x79, 0x00 }, { 0x2F, 0xA8, 0x69, 0x00 }, { 0x2F, 0xA0, 0x59, 0x00 },
        { 0x3F, 0x9A, 0x48, 0x01 }, { 0x19, 0x62, 0x48, 0x20 }, { 0x19, 0x5A, 0x58, 0x00 }, { 0x29, 0x52, 0x68, 0x00 },
        { 0x29, 0x4A, 0x78, 0x00 }, { 0x39, 0x42, 0x88, 0x12 },
    },
    // pattern 14
    {
        { 0x17, 0x42, 0x38, 0x00 }, { 0x17, 0x4B, 0x47, 0x00 }, { 0x27, 0x53, 0x57, 0x00 }, { 0x27, 0x5B, 0x67, 0x00 },
        { 0x37, 0x62, 0x78, 0x02 }, { 0x11, 0x9A, 0x78, 0x20 }, { 0x11, 0xA3, 0x68, 0x00 }, { 0x21, 0xAB, 0x58, 0x00 },
        { 0x21, 0xB3, 0x48, 0x00 }, { 0x31, 0xB8, 0x38, 0x11 },
    },
    // pattern 15
    {
        { 0x19, 0xB8, 0x38, 0x00 }, { 0x19, 0xB0, 0x48, 0x00 }, { 0x29, 0xA8, 0x58, 0x00 }, { 0x29, 0xA0, 0x68, 0x00 },
        { 0x39, 0x9A, 0x78, 0x02 }, { 0x1F, 0x62, 0x78, 0x20 }, { 0x1F, 0x59, 0x68, 0x00 }, { 0x2F, 0x51, 0x58, 0x00 },
        { 0x2F, 0x49, 0x48, 0x00 }, { 0x3F, 0x42, 0x38, 0x11 },
    },
    // pattern 16
    {
        { 0x10, 0x3C, 0x5C, 0x00 }, { 0x11, 0x40, 0x48, 0x00 }, { 0x22, 0x50, 0x36, 0x00 }, { 0x23, 0x68, 0x2C, 0x00 },
        { 0x34, 0x84, 0x2A, 0x00 }, { 0x35, 0xA0, 0x25, 0x00 }, { 0x46, 0xB8, 0x3C, 0x13 },
    },
    // pattern 17
    {
        { 0x10, 0xC4, 0x5C, 0x00 }, { 0x1F, 0xC0, 0x48, 0x00 }, { 0x2E, 0xAE, 0x36, 0x00 }, { 0x2D, 0x98, 0x2C, 0x00 },
        { 0x3C, 0x7A, 0x1F, 0x00 }, { 0x3B, 0x60, 0x25, 0x00 }, { 0x4A, 0x48, 0x3C, 0x14 },
    },
    // pattern 18
    {
        { 0x10, 0x80, 0x87, 0x00 }, { 0x10, 0x80, 0x73, 0x00 }, { 0x21, 0x84, 0x5C, 0x00 }, { 0x22, 0x8C, 0x48, 0x00 },
        { 0x33, 0xA0, 0x3A, 0x00 }, { 0x34, 0xB6, 0x32, 0x13 },
    },
    // pattern 19
    {
        { 0x10, 0x80, 0x87, 0x00 }, { 0x10, 0x80, 0x73, 0x00 }, { 0x2F, 0x7C, 0x5C, 0x00 }, { 0x2E, 0x74, 0x48, 0x00 },
        { 0x3D, 0x60, 0x3A, 0x00 }, { 0x3C, 0x4A, 0x32, 0x13 },
    },
    // pattern 20
    {
        { 0x11, 0x82, 0x88, 0x00 }, { 0x11, 0x8B, 0x78, 0x00 }, { 0x21, 0x93, 0x68, 0x00 }, { 0x21, 0x9A, 0x58, 0x01 },
        { 0x1E, 0xA6, 0x36, 0x20 }, { 0x1D, 0x90, 0x2F, 0x00 }, { 0x2C, 0x77, 0x21, 0x00 }, { 0x2B, 0x5E, 0x24, 0x00 },
        { 0x3A, 0x48, 0x38, 0x13 },
    },
    // pattern 21
    {
        { 0x1F, 0x72, 0x88, 0x00 }, { 0x1F, 0x69, 0x78, 0x00 }, { 0x2F, 0x61, 0x68, 0x00 }, { 0x2F, 0x5A, 0x58, 0x01 },
        { 0x32, 0x5B, 0x36, 0x20 }, { 0x43, 0x72, 0x2F, 0x00 }, { 0x54, 0x8A, 0x2C, 0x00 }, { 0x65, 0xA4, 0x24, 0x00 },
        { 0x76, 0xB8, 0x38, 0x13 },
    },
    // pattern 22
    {
        { 0x10, 0x4E, 0x87, 0x00 }, { 0x10, 0x4E, 0x73, 0x00 }, { 0x21, 0x52, 0x5C, 0x00 }, { 0x22, 0x5A, 0x48, 0x00 },
        { 0x33, 0x6E, 0x3A, 0x00 }, { 0x34, 0x84, 0x32, 0x03 }, { 0x18, 0xAA, 0x50, 0x20 }, { 0x18, 0xAA, 0x60, 0x00 },
        { 0x28, 0xAA, 0x70, 0x00 }, { 0x28, 0xAA, 0x80, 0x00 }, { 0x38, 0xAA, 0x90, 0x12 },
    },
    // pattern 23
    {
        { 0x10, 0xB2, 0x87, 0x00 }, { 0x10, 0xB2, 0x73, 0x00 }, { 0x2F, 0xAE, 0x5C, 0x00 }, { 0x2E, 0xA6, 0x48, 0x00 },
        { 0x3D, 0x92, 0x3A, 0x00 }, { 0x3C, 0x7C, 0x32, 0x03 }, { 0x18, 0x56, 0x50, 0x20 }, { 0x18, 0x56, 0x60, 0x00 },
        { 0x28, 0x56, 0x70, 0x00 }, { 0x28, 0x56, 0x80, 0x00 }, { 0x38, 0x56, 0x90, 0x12 },
    },
    // pattern 24
    {
        { 0x10, 0x30, 0x87, 0x00 }, { 0x10, 0x30, 0x73, 0x00 }, { 0x21, 0x34, 0x5C, 0x00 }, { 0x22, 0x3C, 0x4D, 0x00 },
        { 0x33, 0x50, 0x3F, 0x00 }, { 0x34, 0x66, 0x38, 0x03 }, { 0x14, 0x9A, 0x38, 0x20 }, { 0x15, 0xB0, 0x3A, 0x00 },
        { 0x26, 0xC4, 0x48, 0x00 }, { 0x27, 0xCC, 0x5C, 0x00 }, { 0x38, 0xD0, 0x73, 0x00 }, { 0x38, 0xD0, 0x87, 0x13 },
    },
    // pattern 25
    {
        { 0x10, 0xD0, 0x87, 0x00 }, { 0x10, 0xD0, 0x73, 0x00 }, { 0x2F, 0xCC, 0x5C, 0x00 }, { 0x2E, 0xC4, 0x48, 0x00 },
        { 0x3D, 0xB0, 0x3F, 0x00 }, { 0x3C, 0x9A, 0x38, 0x03 }, { 0x1C, 0x66, 0x38, 0x20 }, { 0x1B, 0x50, 0x3A, 0x00 },
        { 0x2A, 0x3C, 0x48, 0x00 }, { 0x29, 0x34, 0x5C, 0x00 }, { 0x38, 0x30, 0x73, 0x00 }, { 0x38, 0x30, 0x87, 0x13 },
    },
    // pattern 26
    {
        { 0x10, 0x34, 0x5C, 0x00 }, { 0x11, 0x40, 0x48, 0x00 }, { 0x22, 0x50, 0x36, 0x00 }, { 0x23, 0x68, 0x2C, 0x00 },
        { 0x34, 0x84, 0x2A, 0x00 }, { 0x35, 0xA0, 0x25, 0x00 }, { 0x46, 0xB8, 0x3C, 0x03 }, { 0x18, 0xC4, 0x6C, 0x20 },
        { 0x19, 0xBA, 0x80, 0x00 }, { 0x2A, 0xAA, 0x92, 0x00 }, { 0x2B, 0x94, 0x9C, 0x00 }, { 0x3C, 0x78, 0x9E, 0x00 },
        { 0x3D, 0x5C, 0xA3, 0x00 }, { 0x4E, 0x44, 0x8C, 0x13 },
    },
    // pattern 27
    {
        { 0x10, 0xCC, 0x5C, 0x00 }, { 0x1F, 0xC0, 0x48, 0x00 }, { 0x2E, 0xAE, 0x36, 0x00 }, { 0x2D, 0x98, 0x2C, 0x00 },
        { 0x3C, 0x7A, 0x1F, 0x00 }, { 0x3B, 0x60, 0x25, 0x00 }, { 0x4A, 0x48, 0x3C, 0x03 }, { 0x18, 0x3C, 0x6C, 0x20 },
        { 0x17, 0x48, 0x80, 0x00 }, { 0x26, 0x58, 0x92, 0x00 }, { 0x25, 0x6E, 0x9C, 0x00 }, { 0x34, 0x8A, 0xA9, 0x00 },
        { 0x33, 0xA6, 0xA3, 0x00 }, { 0x42, 0xBE, 0x8C, 0x13 },
    },
    // pattern 28
    {
        { 0x1E, 0x4C, 0x88, 0x00 }, { 0x2F, 0x3C, 0x74, 0x00 }, { 0x20, 0x38, 0x60, 0x00 }, { 0x31, 0x40, 0x48, 0x00 },
        { 0x32, 0x50, 0x36, 0x00 }, { 0x43, 0x68, 0x2C, 0x00 }, { 0x44, 0x84, 0x2A, 0x00 }, { 0x55, 0xA0, 0x25, 0x00 },
        { 0x56, 0xB8, 0x31, 0x00 }, { 0x67, 0xC8, 0x45, 0x00 }, { 0x68, 0xCC, 0x5D, 0x00 }, { 0x79, 0xC4, 0x75, 0x14 },
    },
    // pattern 29
    {
        { 0x12, 0xB8, 0x88, 0x00 }, { 0x21, 0xC8, 0x74, 0x00 }, { 0x20, 0xCC, 0x60, 0x00 }, { 0x3F, 0xC4, 0x48, 0x00 },
        { 0x3E, 0xB4, 0x36, 0x00 }, { 0x4D, 0x9C, 0x2C, 0x00 }, { 0x4C, 0x80, 0x1F, 0x00 }, { 0x5B, 0x64, 0x25, 0x00 },
        { 0x5A, 0x4C, 0x31, 0x00 }, { 0x69, 0x3C, 0x45, 0x00 }, { 0x68, 0x38, 0x5D, 0x00 }, { 0x77, 0x40, 0x75, 0x14 },
    },
};

// --------------------
// FUNCTIONS
// --------------------

// Makes the task that shows the icons to be tapped during a jump from a ramp in a jet ski race.
NONMATCH_FUNC void SailRampTrick__Create(void)
{
#ifdef NON_MATCHING
    Task *task = TaskCreate(SailRampTrick_Main, SailRampTrick_Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0xF00, TASK_GROUP(1), SailRampTrick);

    SailRampTrick *work = TaskGetWork(task, SailRampTrick);
    TaskInitWork16(work);

    SailRampTrick_InitAnimators(work);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #0xc
	mov ip, #0xf00
	mov r2, #0
	str ip, [sp]
	mov r4, #1
	ldr r0, =SailRampTrick_Main
	ldr r1, =SailRampTrick_Destructor
	mov r3, r2
	str r4, [sp, #4]
	sub r4, ip, #0x14
	str r4, [sp, #8]
	bl TaskCreate_
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x00000EEC
	mov r1, r4
	mov r0, #0
	bl MIi_CpuClear16
	mov r0, r4
	bl SailRampTrick_InitAnimators
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Releases the icons' file and their animators.
NONMATCH_FUNC void SailRampTrick_Destructor(Task *task)
{
#ifdef NON_MATCHING
    UNUSED(TaskGetWorkCurrent(SailRampTrick));
    SailRampTrick *work = TaskGetWork(task, SailRampTrick);

    ObjDataRelease(GetObjectFileWork(OBJDATAWORK_83));

    for (u16 i = 0; i < SAILRAMPTRICK_ICON_COUNT; i++)
    {
        Animator3D__Release(&work->icons[i].animator.work);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	bl GetCurrentTaskWork_
	mov r0, r4
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0x53
	bl GetObjectFileWork
	bl ObjDataRelease
	mov r5, #0
_0217819C:
	add r0, r5, r5, lsl #4
	add r1, r4, r0, lsl #4
	ldr r0, [r1, #0xc]
	cmp r0, #1
	beq _021781C4
	cmp r0, #2
	beq _021781D0
	cmp r0, #3
	beq _021781DC
	b _021781E4
_021781C4:
	add r0, r1, #0xc
	bl AnimatorMDL__Release
	b _021781E4
_021781D0:
	add r0, r1, #0xc
	bl AnimatorShape3D__Release
	b _021781E4
_021781DC:
	add r0, r1, #0xc
	bl AnimatorSprite3D__Release
_021781E4:
	add r0, r5, #1
	mov r0, r0, lsl #0x10
	mov r5, r0, lsr #0x10
	cmp r5, #0xe
	blo _0217819C
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Each frame: starts or ends a jump's icons, answers the stylus and draws them.
NONMATCH_FUNC void SailRampTrick_Main(void)
{
#ifdef NON_MATCHING
    SailRampTrick *work = TaskGetWorkCurrent(SailRampTrick);

    SailRampTrick_UpdateState(work);
    SailRampTrick_UpdateIcons(work);
    SailRampTrick_Draw(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	bl SailRampTrick_UpdateState
	mov r0, r4
	bl SailRampTrick_UpdateIcons
	mov r0, r4
	bl SailRampTrick_Draw
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Loads the icons' sprite and gives each icon its own animator and VRAM.
NONMATCH_FUNC void SailRampTrick_InitAnimators(SailRampTrick *work)
{
#ifdef NON_MATCHING
    OBS_DATA_WORK *file = GetObjectFileWork(OBJDATAWORK_83);
    void *sprite        = ObjDataLoad(file, "sb_trick.bac", SailManager__GetArchive());

    for (u16 i = 0; i < SAILRAMPTRICK_ICON_COUNT; i++)
    {
        VRAMPixelKey vramPixels     = VRAMSystem__AllocTexture(Sprite__GetTextureSize(sprite), FALSE);
        VRAMPaletteKey vramPalette = VRAMSystem__AllocPalette(Sprite__GetPaletteSize(sprite), FALSE);
        AnimatorSprite3D__Init(&work->icons[i].animator, 0, sprite, 0, ANIMATOR_FLAG_NONE, vramPixels, vramPalette);
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, lr}
	sub sp, sp, #0xc
	mov r9, r0
	mov r0, #0x53
	bl GetObjectFileWork
	mov r4, r0
	bl SailManager__GetArchive
	mov r2, r0
	ldr r1, =aSbTrickBac_0
	mov r0, r4
	bl ObjDataLoad
	mov r8, #0
	mov r7, r0
	mov r6, r8
	mov r5, r8
	mov r4, r8
_02178260:
	mov r0, r7
	bl Sprite__GetTextureSize
	mov r1, r6
	bl VRAMSystem__AllocTexture
	mov r10, r0
	mov r0, r7
	bl Sprite__GetPaletteSize
	mov r1, r5
	bl VRAMSystem__AllocPalette
	stmia sp, {r4, r10}
	str r0, [sp, #8]
	add r0, r8, r8, lsl #4
	add r0, r9, r0, lsl #4
	add r0, r0, #0xc
	mov r1, r4
	mov r2, r7
	mov r3, r4
	bl AnimatorSprite3D__Init
	add r0, r8, #1
	mov r0, r0, lsl #0x10
	mov r8, r0, lsr #0x10
	cmp r8, #0xe
	blo _02178260
	add sp, sp, #0xc
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, pc}
// clang-format on
#endif
}

// Follows the player's jump: asks for the ramp's pattern when it starts, and closes the icons when it ends.
NONMATCH_FUNC void SailRampTrick_UpdateState(SailRampTrick *work)
{
#ifdef NON_MATCHING
    StageTask *player = SailManager__GetWork()->sailPlayer;

    SailPlayer *worker = NULL;
    if (player != NULL)
        worker = GetStageTaskWorker(player, SailPlayer);

    if (worker == NULL)
        return;

    if ((work->flags & SAILRAMPTRICK_FLAG_WAIT) != 0)
    {
        if ((player->moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) == 0 && (player->userFlag & SAILPLAYER_FLAG_8000) == 0)
            return;

        work->flags &= ~SAILRAMPTRICK_FLAG_WAIT;
    }

    if ((player->moveFlag & STAGE_TASK_MOVE_FLAG_IS_FALLING) != 0 && (player->userFlag & SAILPLAYER_FLAG_IS_HURT) == 0 && (work->flags & SAILRAMPTRICK_FLAG_MISSED) == 0
        && (player->userFlag & SAILPLAYER_FLAG_8000) == 0)
    {
        if ((work->flags & SAILRAMPTRICK_FLAG_RUNNING) == 0)
        {
            work->flags |= SAILRAMPTRICK_FLAG_SPAWN;
            work->flags |= SAILRAMPTRICK_FLAG_RUNNING;
        }

        if ((work->flags & SAILRAMPTRICK_FLAG_SPAWN) != 0)
            SailRampTrick_SpawnIcons(work);

        return;
    }

    if ((work->flags & SAILRAMPTRICK_FLAG_RUNNING) == 0)
        return;

    if ((player->userFlag & SAILPLAYER_FLAG_IS_HURT) != 0 || (work->flags & SAILRAMPTRICK_FLAG_MISSED) != 0)
        work->flags |= SAILRAMPTRICK_FLAG_WAIT;

    work->flags &= ~(SAILRAMPTRICK_FLAG_RUNNING | SAILRAMPTRICK_FLAG_MISSED);
    work->nextOrder = work->spawnCount;

    for (u16 i = 0; i < SAILRAMPTRICK_ICON_COUNT; i++)
    {
        work->icons[i].flags &= ~SAILRAMPTRICKICON_FLAG_ACTIVE;
    }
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
	ldmeqia sp!, {r4, pc}
	add r1, r4, #0xe00
	ldrh r1, [r1, #0xe2]
	tst r1, #4
	beq _02178324
	ldr r1, [r0, #0x1c]
	tst r1, #1
	bne _02178314
	ldr r1, [r0, #0x24]
	tst r1, #0x8000
	ldmeqia sp!, {r4, pc}
_02178314:
	add r1, r4, #0xe00
	ldrh r2, [r1, #0xe2]
	bic r2, r2, #4
	strh r2, [r1, #0xe2]
_02178324:
	ldr r1, [r0, #0x1c]
	tst r1, #0x10
	beq _0217838C
	ldr r3, [r0, #0x24]
	tst r3, #2
	bne _0217838C
	add r1, r4, #0xe00
	ldrh r2, [r1, #0xe2]
	tst r2, #8
	bne _0217838C
	tst r3, #0x8000
	bne _0217838C
	tst r2, #1
	bne _02178370
	orr r0, r2, #2
	strh r0, [r1, #0xe2]
	ldrh r0, [r1, #0xe2]
	orr r0, r0, #1
	strh r0, [r1, #0xe2]
_02178370:
	add r0, r4, #0xe00
	ldrh r0, [r0, #0xe2]
	tst r0, #2
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl SailRampTrick_SpawnIcons
	ldmia sp!, {r4, pc}
_0217838C:
	add r1, r4, #0xe00
	ldrh r1, [r1, #0xe2]
	tst r1, #1
	ldmeqia sp!, {r4, pc}
	ldr r0, [r0, #0x24]
	tst r0, #2
	bne _021783B0
	tst r1, #8
	beq _021783C0
_021783B0:
	add r0, r4, #0xe00
	ldrh r1, [r0, #0xe2]
	orr r1, r1, #4
	strh r1, [r0, #0xe2]
_021783C0:
	add r0, r4, #0xe00
	ldrh r1, [r0, #0xe2]
	mov r3, #0
	bic r1, r1, #9
	strh r1, [r0, #0xe2]
	ldrb r0, [r4, #0xee1]
	strb r0, [r4, #0xee0]
_021783DC:
	add r0, r3, r3, lsl #4
	add r2, r4, r0, lsl #4
	ldrb r1, [r2, #7]
	add r0, r3, #1
	mov r0, r0, lsl #0x10
	bic r1, r1, #1
	mov r3, r0, lsr #0x10
	strb r1, [r2, #7]
	cmp r3, #0xe
	blo _021783DC
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Makes the icons of the pattern the ramp chose, each in a free slot.
NONMATCH_FUNC void SailRampTrick_SpawnIcons(SailRampTrick *work)
{
#ifdef NON_MATCHING
    StageTask *player = SailManager__GetWork()->sailPlayer;

    u16 chain      = 0;
    u16 index      = 0;
    BOOL anyOfAll  = FALSE;

    SailPlayer *worker = NULL;
    if (player != NULL)
        worker = GetStageTaskWorker(player, SailPlayer);

    if (worker == NULL)
        return;

    work->trickCount = 0;
    work->missTimer  = 0;

    u16 pattern   = worker->field_1DA;
    work->offsetX = worker->field_1DC;

    if (pattern == SAILRAMPTRICK_PATTERN_RANDOM)
    {
        u16 random = mtMathRand();
        pattern    = random - FX_DivS32(random, SAILRAMPTRICK_PATTERN_COUNT) * SAILRAMPTRICK_PATTERN_COUNT;
        anyOfAll   = TRUE;
    }

    s16 baseX = -sailRampTrickPatterns[pattern][0].x;

    if (anyOfAll)
    {
        // a random pattern is moved to the side its first stroke starts from
        if (pattern == 6 || pattern == 12 || pattern == 14 || pattern == 16 || pattern == 24 || pattern == 26)
            work->offsetX = -0x40;

        if (pattern == 7 || pattern == 13 || pattern == 15 || pattern == 17 || pattern == 25 || pattern == 27)
            work->offsetX = 0x40;
    }

    if (pattern == 28 || pattern == 29)
        baseX = -0x80;

    for (u16 i = 0;; i++)
    {
        SailRampTrickIcon *icon;
        for (u16 s = 0; s < SAILRAMPTRICK_ICON_COUNT; s++)
        {
            icon = &work->icons[s];
            if ((icon->flags & SAILRAMPTRICKICON_FLAG_ACTIVE) == 0)
                break;
        }

        icon->flags = SAILRAMPTRICKICON_FLAG_ACTIVE | SAILRAMPTRICKICON_FLAG_WAITING;

        const SailRampTrickStep *step = &sailRampTrickPatterns[pattern][i];

        if ((step->flags & SAILRAMPTRICKSTEP_CHAIN) != 0)
        {
            icon->flags |= SAILRAMPTRICKICON_FLAG_CHAIN;
            chain++;
            index = 0;
        }

        if (i == 0)
            icon->flags |= SAILRAMPTRICKICON_FLAG_CHAIN;

        if (chain != 0)
            icon->flags |= SAILRAMPTRICKICON_FLAG_IN_CHAIN;

        icon->order      = work->spawnCount;
        icon->delay      = step->shape >> 4;
        icon->closeDelay = index++;
        icon->x          = step->x + baseX + 0x80;
        icon->x += work->offsetX;
        icon->y         = step->y;
        icon->direction = step->shape & 0xF;

        if (i != 0 && (step->flags & (SAILRAMPTRICKSTEP_TRICK | SAILRAMPTRICKSTEP_CHAIN)) == 0)
        {
            icon->anim = SAILRAMPTRICK_ANIM_MARK;

            if (icon->direction > 4 && icon->direction <= 12)
                icon->y += 5;
            else
                icon->y -= 6;
        }
        else
        {
            icon->anim = step->shape & 3;

            if (icon->direction == 4 || icon->direction == 12)
                icon->anim = 4;
            else if ((icon->direction & 4) != 0)
                icon->anim = (icon->anim ^ 3) + 1;

            icon->animator.animatorSprite.flags &= ~(ANIMATOR_FLAG_FLIP_X | ANIMATOR_FLAG_FLIP_Y);

            if (icon->direction > 4 && icon->direction <= 12)
                icon->animator.animatorSprite.flags |= ANIMATOR_FLAG_FLIP_Y;

            if ((step->shape & 0xF) >= 8)
                icon->animator.animatorSprite.flags |= ANIMATOR_FLAG_FLIP_X;
        }

        icon->trick = step->flags & SAILRAMPTRICKSTEP_TRICK;
        work->spawnCount++;

        if ((step->flags & SAILRAMPTRICKSTEP_LAST) != 0)
            break;
    }

    work->flags &= ~SAILRAMPTRICK_FLAG_SPAWN;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r4, r0
	bl SailManager__GetWork
	mov r1, #0
	ldr r0, [r0, #0x70]
	mov r5, r1
	mov r3, r1
	cmp r0, #0
	ldrne r1, [r0, #0x124]
	cmp r1, #0
	ldmeqia sp!, {r4, r5, r6, r7, r8, pc}
	add r2, r4, #0xe00
	mov r0, #0
	strh r0, [r2, #0xe6]
	strh r0, [r2, #0xe4]
	add r1, r1, #0x100
	ldrh r0, [r1, #0xda]
	ldrsh r1, [r1, #0xdc]
	cmp r0, #0x1e
	strh r1, [r2, #0xe8]
	bne _021784A0
	ldr r3, =_mt_math_rand
	ldr r0, =0x00196225
	ldr r6, [r3, #0]
	ldr r2, =0x3C6EF35F
	mov r1, #0x1e
	mla r2, r6, r0, r2
	mov r0, r2, lsr #0x10
	mov r6, r0, lsl #0x10
	mov r0, r6, lsr #0x10
	str r2, [r3]
	bl FX_DivS32
	mov r1, #0x1e
	mul r1, r0, r1
	rsb r0, r1, r6, lsr #16
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r3, #1
_021784A0:
	ldr r1, =0x0218BC95
	cmp r3, #0
	ldrb r1, [r1, r0, lsl #6]
	mov ip, #0
	rsb r1, r1, #0
	mov r1, r1, lsl #0x10
	mov r6, r1, asr #0x10
	beq _02178508
	cmp r0, #6
	cmpne r0, #0xc
	cmpne r0, #0xe
	cmpne r0, #0x10
	cmpne r0, #0x18
	cmpne r0, #0x1a
	addeq r1, r4, #0xe00
	mvneq r2, #0x3f
	streqh r2, [r1, #0xe8]
	cmp r0, #7
	cmpne r0, #0xd
	cmpne r0, #0xf
	cmpne r0, #0x11
	cmpne r0, #0x19
	cmpne r0, #0x1b
	addeq r1, r4, #0xe00
	moveq r2, #0x40
	streqh r2, [r1, #0xe8]
_02178508:
	add r1, r0, #0x3e4
	add r1, r1, #0xfc00
	mov r1, r1, lsl #0x10
	mov r1, r1, lsr #0x10
	cmp r1, #1
	ldr r1, =_0218BC94
	mvnls r6, #0x7f
	mov r3, #0
	add lr, r1, r0, lsl #6
_0217852C:
	mov r1, #0
_02178530:
	add r0, r1, r1, lsl #4
	add r2, r4, r0, lsl #4
	ldrb r0, [r2, #7]
	tst r0, #1
	beq _02178558
	add r0, r1, #1
	mov r0, r0, lsl #0x10
	mov r1, r0, lsr #0x10
	cmp r1, #0xe
	blo _02178530
_02178558:
	mov r0, #0
	orr r1, r0, #9
	strb r1, [r2, #7]
	add r1, lr, r3, lsl #2
	ldrb r7, [r1, #3]
	tst r7, #0x20
	beq _02178590
	ldrb r7, [r2, #7]
	add r5, r5, #1
	mov r5, r5, lsl #0x10
	orr r7, r7, #0x20
	mov ip, r0
	strb r7, [r2, #7]
	mov r5, r5, lsr #0x10
_02178590:
	cmp r3, #0
	ldreqb r0, [r2, #7]
	add r7, r4, #0xe00
	orreq r0, r0, #0x20
	streqb r0, [r2, #7]
	cmp r5, #0
	ldrneb r0, [r2, #7]
	orrne r0, r0, #0x10
	strneb r0, [r2, #7]
	ldrb r8, [r4, #0xee1]
	add r0, ip, #1
	mov r0, r0, lsl #0x10
	strb r8, [r2, #0xb]
	ldrb r8, [r1, #0]
	cmp r3, #0
	mov r8, r8, lsl #0x18
	mov r8, r8, lsr #0x1c
	strb r8, [r2, #4]
	strb ip, [r2, #5]
	ldrb r8, [r1, #1]
	mov ip, r0, lsr #0x10
	add r0, r8, r6
	add r0, r0, #0x80
	strh r0, [r2]
	ldrsh r8, [r2, #0]
	ldrsh r0, [r7, #0xe8]
	add r0, r8, r0
	strh r0, [r2]
	ldrb r0, [r1, #2]
	strh r0, [r2, #2]
	ldrb r0, [r1, #0]
	mov r0, r0, lsl #0x1c
	mov r0, r0, lsr #0x1c
	strb r0, [r2, #6]
	beq _02178664
	ldrb r0, [r1, #3]
	tst r0, #0x27
	bne _02178664
	mov r0, #0x16
	strb r0, [r2, #0xa]
	ldrb r0, [r2, #6]
	cmp r0, #4
	bls _02178654
	cmp r0, #0xc
	bhi _02178654
	ldrsh r0, [r2, #2]
	add r0, r0, #5
	strh r0, [r2, #2]
	b _021786F0
_02178654:
	ldrsh r0, [r2, #2]
	sub r0, r0, #6
	strh r0, [r2, #2]
	b _021786F0
_02178664:
	ldrb r0, [r1, #0]
	mov r0, r0, lsl #0x1c
	mov r0, r0, lsr #0x1c
	and r0, r0, #3
	strb r0, [r2, #0xa]
	ldrb r0, [r2, #6]
	cmp r0, #4
	cmpne r0, #0xc
	moveq r0, #4
	streqb r0, [r2, #0xa]
	beq _021786AC
	tst r0, #4
	beq _021786AC
	ldrb r0, [r2, #0xa]
	eor r7, r0, #3
	and r0, r7, #0xff
	add r0, r0, #1
	strb r0, [r2, #0xa]
_021786AC:
	ldr r0, [r2, #0xd8]
	bic r0, r0, #0x180
	str r0, [r2, #0xd8]
	ldrb r0, [r2, #6]
	cmp r0, #4
	bls _021786D4
	cmp r0, #0xc
	ldrls r0, [r2, #0xd8]
	orrls r0, r0, #0x100
	strls r0, [r2, #0xd8]
_021786D4:
	ldrb r0, [r1, #0]
	mov r0, r0, lsl #0x1c
	mov r0, r0, lsr #0x1c
	cmp r0, #8
	ldrhs r0, [r2, #0xd8]
	orrhs r0, r0, #0x80
	strhs r0, [r2, #0xd8]
_021786F0:
	ldrb r0, [r1, #3]
	and r0, r0, #7
	strb r0, [r2, #8]
	ldrb r0, [r4, #0xee1]
	add r0, r0, #1
	strb r0, [r4, #0xee1]
	ldrb r0, [r1, #3]
	tst r0, #0x10
	bne _02178724
	add r0, r3, #1
	mov r0, r0, lsl #0x10
	mov r3, r0, lsr #0x10
	b _0217852C
_02178724:
	add r0, r4, #0xe00
	ldrh r1, [r0, #0xe2]
	bic r1, r1, #2
	strh r1, [r0, #0xe2]
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Runs each icon's life and takes the strokes of the stylus, which must tap the icons in their order: a tap on one
// that names a trick does it and pays for it.
NONMATCH_FUNC void SailRampTrick_UpdateIcons(SailRampTrick *work)
{
#ifdef NON_MATCHING
    StageTask *player = SailManager__GetWork()->sailPlayer;

    SailPlayer *worker = NULL;
    if (player != NULL)
        worker = GetStageTaskWorker(player, SailPlayer);

    if (worker == NULL)
        return;

    for (u16 i = 0; i < SAILRAMPTRICK_ICON_COUNT; i++)
    {
        SailRampTrickIcon *icon = &work->icons[i];

        if ((icon->flags & SAILRAMPTRICKICON_FLAG_ACTIVE) == 0)
            continue;

        if ((icon->flags & SAILRAMPTRICKICON_FLAG_WAITING) != 0)
        {
            if (icon->delay == 0)
                continue;

            if ((icon->flags & SAILRAMPTRICKICON_FLAG_IN_CHAIN) != 0)
            {
                if (work->trickCount != 0)
                    icon->delay--;
            }
            else
            {
                icon->delay--;
            }

            if (icon->delay != 0)
                continue;

            icon->flags = (icon->flags | SAILRAMPTRICKICON_FLAG_OPEN) & ~SAILRAMPTRICKICON_FLAG_WAITING;

            if (icon->anim == SAILRAMPTRICK_ANIM_MARK)
                AnimatorSprite__SetAnimation(&icon->animator.animatorSprite, SAILRAMPTRICK_ANIM_MARK);
            else
                AnimatorSprite__SetAnimation(&icon->animator.animatorSprite, icon->anim);

            icon->animator.animatorSprite.animAdvance = SAILRAMPTRICK_ANIM_SPEED;
            continue;
        }

        if ((icon->flags & SAILRAMPTRICKICON_FLAG_OPEN) != 0)
        {
            if (((icon->animator.animatorSprite.flags & ANIMATOR_FLAG_DID_FINISH) != 0 && (icon->flags & SAILRAMPTRICKICON_FLAG_CHAIN) != 0) || work->missTimer != 0)
            {
                if (icon->closeDelay == 0)
                {
                    icon->flags &= ~SAILRAMPTRICKICON_FLAG_OPEN;

                    if (icon->anim == SAILRAMPTRICK_ANIM_MARK)
                        AnimatorSprite__SetAnimation(&icon->animator.animatorSprite, SAILRAMPTRICK_ANIM_MARK_CLOSE);
                    else
                        AnimatorSprite__SetAnimation(&icon->animator.animatorSprite, icon->anim + SAILRAMPTRICK_ANIM_CLOSE);

                    icon->animator.animatorSprite.animAdvance = SAILRAMPTRICK_ANIM_SPEED;
                }
                else
                {
                    icon->closeDelay--;
                }
            }
        }

        if ((icon->flags & SAILRAMPTRICKICON_FLAG_TAPPED) != 0)
        {
            if ((icon->animator.animatorSprite.flags & ANIMATOR_FLAG_DID_FINISH) != 0)
            {
                icon->flags = 0;
                continue;
            }
        }

        if (work->nextOrder != icon->order)
            continue;

        if (work->missTimer != 0)
        {
            if (!TOUCH_HAS_ON(worker->touchFlags))
            {
                work->missTimer--;
                if (work->missTimer == 0)
                {
                    VecFx32 position = { icon->x << FX32_SHIFT, icon->y << FX32_SHIFT, 0 };

                    work->flags |= SAILRAMPTRICK_FLAG_MISSED;
                    SailJetHUDCross__Create(&position);
                    SailAudio__PlaySpatialSequence(NULL, SND_SAIL_SEQARC_ARC_VOYAGE_SE_SEQ_SE_TRICK_FAIL, NULL);
                    SailAudio__PlaySpatialSequence(NULL, SND_SAIL_SEQARC_ARC_VOYAGE_SE_SEQ_SE_TRICK_MISS, NULL);
                    continue;
                }
            }
            else
            {
                work->missTimer = SAILRAMPTRICK_MISS_TIME;
            }
        }

        if (!TOUCH_HAS_ON(worker->touchFlags))
            continue;

        s16 corners[8];
        SailRampTrick_GetIconCorners(corners, icon);

        if (!SailRampTrick_StrokeHitsTriangle(worker->touchOn.x, worker->touchOn.y, worker->touchPrev.x, worker->touchPrev.y, corners[0], corners[1], corners[2], corners[3], corners[4],
                                              corners[5])
            && !SailRampTrick_StrokeHitsTriangle(worker->touchOn.x, worker->touchOn.y, worker->touchPrev.x, worker->touchPrev.y, corners[2], corners[3], corners[4], corners[5],
                                                 corners[6], corners[7]))
            continue;

        icon->flags &= ~SAILRAMPTRICKICON_FLAG_OPEN;
        icon->flags |= SAILRAMPTRICKICON_FLAG_TAPPED;

        if (icon->anim == SAILRAMPTRICK_ANIM_MARK)
            AnimatorSprite__SetAnimation(&icon->animator.animatorSprite, SAILRAMPTRICK_ANIM_MARK_TAPPED);
        else
            AnimatorSprite__SetAnimation(&icon->animator.animatorSprite, icon->anim + SAILRAMPTRICK_ANIM_TAPPED);

        icon->animator.animatorSprite.animAdvance = SAILRAMPTRICK_ANIM_SPEED;
        work->nextOrder++;
        work->missTimer = SAILRAMPTRICK_MISS_TIME;

        if (icon->trick != 0)
        {
            VecFx32 position = { icon->x << FX32_SHIFT, icon->y << FX32_SHIFT, 0 };

            worker->field_1D8 = icon->trick;
            EffectSailTrick__Create(&position);
            work->missTimer = 0;
            work->trickCount++;

            u16 multiplier = FX_DivS32(worker->scoreComboCurrent, 50) + 1;

            s32 points;
            if (icon->trick == 3)
                points = 6000 >> 1;
            else if (icon->trick == 4)
                points = 6000;
            else
                points = 2000;

            worker->score += points * multiplier;
            if (worker->score > SAILRAMPTRICK_SCORE_MAX)
                worker->score = SAILRAMPTRICK_SCORE_MAX;

            SailScoreBonus__CreateScreen(worker->touchOn.x, (s16)(worker->touchOn.y - 40), points, multiplier);
            SailPlayer__GiveBoost(player, FLOAT_TO_FX32(32.0));
            SailAudio__PlaySpatialSequence(NULL, SND_SAIL_SEQARC_ARC_VOYAGE_SE_SEQ_SE_TRICK_SUC, NULL);
        }
        else
        {
            SailAudio__PlaySpatialSequence(NULL, SND_SAIL_SEQARC_ARC_VOYAGE_SE_SEQ_SE_TRICK_SLIDE, NULL);
        }
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x50
	mov r10, r0
	bl SailManager__GetWork
	ldr r0, [r0, #0x70]
	mov r9, #0
	cmp r0, #0
	ldrne r9, [r0, #0x124]
	str r0, [sp, #0x18]
	cmp r9, #0
	addeq sp, sp, #0x50
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	add r0, r10, #0x2e4
	add r1, r10, #0xe6
	add r6, r0, #0xc00
	add r0, r1, #0xe00
	str r0, [sp, #0x1c]
	ldr r0, =0x00001770
	add r2, r10, #0xe2
	mov r0, r0, lsr #1
	str r0, [sp, #0x20]
	add r0, r9, #0x100
	mov r7, #0
	add r11, r2, #0xe00
	add r5, r10, #0xe00
	add r4, r9, #0x200
	str r0, [sp, #0x24]
_021787B8:
	add r0, r7, r7, lsl #4
	add r8, r10, r0, lsl #4
	ldrb r2, [r8, #7]
	tst r2, #1
	beq _02178BA8
	tst r2, #8
	beq _02178858
	ldrsb r1, [r8, #4]
	cmp r1, #0
	beq _02178BA8
	tst r2, #0x10
	beq _021787FC
	ldrsh r0, [r5, #0xe6]
	cmp r0, #0
	subne r0, r1, #1
	strneb r0, [r8, #4]
	b _02178804
_021787FC:
	sub r0, r1, #1
	strb r0, [r8, #4]
_02178804:
	ldrsb r0, [r8, #4]
	cmp r0, #0
	bne _02178BA8
	ldrb r0, [r8, #7]
	orr r0, r0, #2
	bic r0, r0, #8
	strb r0, [r8, #7]
	ldrb r0, [r8, #0xa]
	cmp r0, #0x16
	bne _0217883C
	add r0, r8, #0x9c
	mov r1, #0x16
	bl AnimatorSprite__SetAnimation
	b _0217884C
_0217883C:
	mov r0, r0, lsl #0x10
	mov r1, r0, lsr #0x10
	add r0, r8, #0x9c
	bl AnimatorSprite__SetAnimation
_0217884C:
	mov r0, #0x2000
	str r0, [r8, #0xd4]
	b _02178BA8
_02178858:
	tst r2, #2
	beq _021788DC
	ldr r0, [r8, #0xd8]
	tst r0, #0x40000000
	beq _02178874
	tst r2, #0x20
	bne _02178880
_02178874:
	ldrsh r0, [r5, #0xe4]
	cmp r0, #0
	beq _021788DC
_02178880:
	ldrsb r0, [r8, #5]
	cmp r0, #0
	bne _021788D4
	ldrb r0, [r8, #7]
	bic r0, r0, #2
	strb r0, [r8, #7]
	ldrb r0, [r8, #0xa]
	cmp r0, #0x16
	bne _021788B4
	add r0, r8, #0x9c
	mov r1, #0x17
	bl AnimatorSprite__SetAnimation
	b _021788C8
_021788B4:
	add r0, r0, #5
	mov r0, r0, lsl #0x10
	mov r1, r0, lsr #0x10
	add r0, r8, #0x9c
	bl AnimatorSprite__SetAnimation
_021788C8:
	mov r0, #0x2000
	str r0, [r8, #0xd4]
	b _021788DC
_021788D4:
	sub r0, r0, #1
	strb r0, [r8, #5]
_021788DC:
	ldrb r0, [r8, #7]
	tst r0, #4
	beq _021788FC
	ldr r0, [r8, #0xd8]
	tst r0, #0x40000000
	movne r0, #0
	strneb r0, [r8, #7]
	bne _02178BA8
_021788FC:
	ldrb r1, [r10, #0xee0]
	ldrb r0, [r8, #0xb]
	cmp r1, r0
	bne _02178BA8
	ldrsh r0, [r5, #0xe4]
	cmp r0, #0
	beq _0217899C
	ldrh r0, [r4, #0x3c]
	tst r0, #1
	bne _02178994
	ldrsh r0, [r6, #0]
	sub r0, r0, #1
	strh r0, [r6]
	ldrsh r0, [r5, #0xe4]
	cmp r0, #0
	bne _0217899C
	ldrsh r2, [r8, #2]
	ldrsh r1, [r8, #0]
	add r0, sp, #0x44
	mov r2, r2, lsl #0xc
	mov r1, r1, lsl #0xc
	str r1, [sp, #0x44]
	mov r1, #0
	str r2, [sp, #0x48]
	str r1, [sp, #0x4c]
	ldrh r1, [r11, #0]
	orr r1, r1, #8
	strh r1, [r11]
	bl SailJetHUDCross__Create
	mov r0, #0
	mov r1, #0xc
	mov r2, r0
	bl SailAudio__PlaySpatialSequence
	mov r0, #0
	mov r1, #0x6a
	mov r2, r0
	bl SailAudio__PlaySpatialSequence
	b _02178BA8
_02178994:
	mov r0, #0xc
	strh r0, [r5, #0xe4]
_0217899C:
	ldrh r0, [r4, #0x3c]
	tst r0, #1
	beq _02178BA8
	add r0, sp, #0x34
	mov r1, r8
	bl SailRampTrick_GetIconCorners
	ldrsh r0, [sp, #0x34]
	str r0, [sp]
	ldrsh r0, [sp, #0x36]
	str r0, [sp, #4]
	ldrsh r0, [sp, #0x38]
	str r0, [sp, #8]
	ldrsh r0, [sp, #0x3a]
	str r0, [sp, #0xc]
	ldrsh r0, [sp, #0x3c]
	str r0, [sp, #0x10]
	ldrsh r0, [sp, #0x3e]
	str r0, [sp, #0x14]
	ldrh r0, [r4, #0x30]
	ldrh r1, [r4, #0x32]
	ldrh r2, [r4, #0x34]
	ldrh r3, [r4, #0x36]
	bl SailRampTrick_StrokeHitsTriangle
	cmp r0, #0
	bne _02178A4C
	ldrsh r0, [sp, #0x38]
	str r0, [sp]
	ldrsh r0, [sp, #0x3a]
	str r0, [sp, #4]
	ldrsh r0, [sp, #0x3c]
	str r0, [sp, #8]
	ldrsh r0, [sp, #0x3e]
	str r0, [sp, #0xc]
	ldrsh r0, [sp, #0x40]
	str r0, [sp, #0x10]
	ldrsh r0, [sp, #0x42]
	str r0, [sp, #0x14]
	ldrh r0, [r4, #0x30]
	ldrh r1, [r4, #0x32]
	ldrh r2, [r4, #0x34]
	ldrh r3, [r4, #0x36]
	bl SailRampTrick_StrokeHitsTriangle
	cmp r0, #0
	beq _02178BA8
_02178A4C:
	ldrb r0, [r8, #7]
	bic r0, r0, #2
	strb r0, [r8, #7]
	and r0, r0, #0xff
	orr r0, r0, #4
	strb r0, [r8, #7]
	ldrb r0, [r8, #0xa]
	cmp r0, #0x16
	bne _02178A80
	add r0, r8, #0x9c
	mov r1, #0x18
	bl AnimatorSprite__SetAnimation
	b _02178A94
_02178A80:
	add r0, r0, #0xa
	mov r0, r0, lsl #0x10
	mov r1, r0, lsr #0x10
	add r0, r8, #0x9c
	bl AnimatorSprite__SetAnimation
_02178A94:
	mov r0, #0x2000
	str r0, [r8, #0xd4]
	ldrb r0, [r10, #0xee0]
	add r0, r0, #1
	strb r0, [r10, #0xee0]
	mov r0, #0xc
	strh r0, [r5, #0xe4]
	ldrb r0, [r8, #8]
	cmp r0, #0
	beq _02178B98
	ldrsh r1, [r8, #0]
	ldrsh r2, [r8, #2]
	add r0, sp, #0x28
	mov r1, r1, lsl #0xc
	str r1, [sp, #0x28]
	mov r1, #0
	mov r2, r2, lsl #0xc
	str r1, [sp, #0x30]
	str r2, [sp, #0x2c]
	ldrb r2, [r8, #8]
	ldr r1, [sp, #0x24]
	strh r2, [r1, #0xd8]
	bl EffectSailTrick__Create
	mov r0, #0
	strh r0, [r5, #0xe4]
	ldr r0, [sp, #0x1c]
	mov r1, #0x32
	ldrsh r0, [r0, #0]
	add r2, r0, #1
	ldr r0, [sp, #0x1c]
	strh r2, [r0]
	ldr r0, [sp, #0x24]
	ldrh r0, [r0, #0xc4]
	bl FX_DivS32
	add r0, r0, #1
	mov r0, r0, lsl #0x10
	mov r3, r0, lsr #0x10
	ldrb r0, [r8, #8]
	cmp r0, #3
	beq _02178B44
	cmp r0, #4
	movne r2, #0x7d0
	ldreq r2, =0x00001770
	b _02178B48
_02178B44:
	ldr r2, [sp, #0x20]
_02178B48:
	ldr r0, [r9, #0x1a8]
	mla r1, r2, r3, r0
	ldr r0, =0x05F5E0FF
	str r1, [r9, #0x1a8]
	cmp r1, r0
	strhi r0, [r9, #0x1a8]
	ldrh r1, [r4, #0x32]
	ldrsh r0, [r4, #0x30]
	sub r1, r1, #0x28
	mov r1, r1, lsl #0x10
	mov r1, r1, asr #0x10
	bl SailScoreBonus__CreateScreen
	ldr r0, [sp, #0x18]
	mov r1, #0x20000
	bl SailPlayer__GiveBoost
	mov r0, #0
	mov r1, #0xb
	mov r2, r0
	bl SailAudio__PlaySpatialSequence
	b _02178BA8
_02178B98:
	mov r0, #0
	mov r1, #0xa
	mov r2, r0
	bl SailAudio__PlaySpatialSequence
_02178BA8:
	add r0, r7, #1
	mov r0, r0, lsl #0x10
	mov r7, r0, lsr #0x10
	cmp r7, #0xe
	blo _021787B8
	add sp, sp, #0x50
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// The four corners of the box a stroke has to cross to tap the icon, turned the way the icon points.
NONMATCH_FUNC void SailRampTrick_GetIconCorners(s16 *corners, SailRampTrickIcon *icon)
{
#ifdef NON_MATCHING
    u16 angle = (icon->direction & 0xF) << 12;

    s32 length = 30;
    s32 width  = 20;
    if (icon->anim == SAILRAMPTRICK_ANIM_MARK)
    {
        length = 0x100;
        width  = 8;
    }

    corners[0] = icon->x + (MultiplyFX(-length, CosFX((s32)angle)) + MultiplyFX(width, SinFX((s32)angle)));
    corners[1] = icon->y + (MultiplyFX(-length, SinFX((s32)angle)) + MultiplyFX(-width, CosFX((s32)angle)));
    corners[2] = icon->x + (MultiplyFX(length, CosFX((s32)angle)) + MultiplyFX(width, SinFX((s32)angle)));
    corners[3] = icon->y + (MultiplyFX(length, SinFX((s32)angle)) + MultiplyFX(-width, CosFX((s32)angle)));
    corners[4] = icon->x + (MultiplyFX(-length, CosFX((s32)angle)) + MultiplyFX(-width, SinFX((s32)angle)));
    corners[5] = icon->y + (MultiplyFX(-length, SinFX((s32)angle)) + MultiplyFX(width, CosFX((s32)angle)));
    corners[6] = icon->x + (MultiplyFX(length, CosFX((s32)angle)) + MultiplyFX(-width, SinFX((s32)angle)));
    corners[7] = icon->y + (MultiplyFX(length, SinFX((s32)angle)) + MultiplyFX(width, CosFX((s32)angle)));
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x28
	ldrb r2, [r1, #6]
	ldrb r3, [r1, #0xa]
	mov r8, #0x1e
	mov r2, r2, lsl #0x1c
	mov r2, r2, lsr #0x10
	mov r2, r2, lsl #0x10
	mov r2, r2, lsr #0x10
	mov r2, r2, asr #4
	mov r4, r2, lsl #1
	cmp r3, #0x16
	add r2, r4, #1
	ldr r3, =FX_SinCosTable_
	mov r2, r2, lsl #1
	ldrsh r7, [r3, r2]
	moveq r8, #0x100
	mov r2, r4, lsl #1
	rsb ip, r8, #0
	ldrsh r5, [r3, r2]
	smull r2, r6, ip, r7
	mov r9, #0x14
	moveq r9, #8
	adds r4, r2, #0x800
	adc lr, r6, #0
	smull r2, r11, r9, r5
	mov r6, r4, lsr #0xc
	adds r10, r2, #0x800
	smull r4, r2, ip, r5
	str r2, [sp, #0x20]
	adc r2, r11, #0
	adds ip, r4, #0x800
	mov r4, r10, lsr #0xc
	rsb r3, r9, #0
	smull r10, r11, r3, r7
	orr r4, r4, r2, lsl #20
	ldr r2, [sp, #0x20]
	orr r6, r6, lr, lsl #20
	adc r2, r2, #0
	mov ip, ip, lsr #0xc
	orr ip, ip, r2, lsl #20
	str r11, [sp, #0x10]
	mov r2, r10
	adds r11, r2, #0x800
	ldr r2, [sp, #0x10]
	str r10, [sp, #0x18]
	adc r10, r2, #0
	mov r2, r11, lsr #0xc
	orr r2, r2, r10, lsl #20
	mov r10, r7, asr #0x1f
	str r10, [sp]
	mov r10, r9, asr #0x1f
	str r10, [sp, #4]
	mov r10, r5, asr #0x1f
	str r10, [sp, #8]
	mov r10, r3, asr #0x1f
	str r10, [sp, #0xc]
	add r10, ip, r2
	ldrsh r11, [r1, #0]
	add lr, r6, r4
	str r10, [sp, #0x1c]
	add r10, r11, lr
	smull lr, r11, r8, r7
	strh r10, [r0]
	str r11, [sp, #0x14]
	ldrsh r10, [r1, #2]
	ldr r11, [sp, #0x1c]
	add r10, r10, r11
	strh r10, [r0, #2]
	adds r11, lr, #0x800
	ldr r10, [sp, #0x14]
	mov r11, r11, lsr #0xc
	adc r10, r10, #0
	orr r10, r11, r10, lsl #20
	str r10, [sp, #0x24]
	add r11, r10, r4
	smull r10, r4, r8, r5
	ldrsh r8, [r1, #0]
	add r8, r8, r11
	strh r8, [r0, #4]
	adds r10, r10, #0x800
	adc r8, r4, #0
	mov r4, r10, lsr #0xc
	orr r4, r4, r8, lsl #20
	add r11, r4, r2
	ldrsh r10, [r1, #2]
	umull r8, r2, r3, r5
	add r10, r10, r11
	ldr r11, [sp, #8]
	strh r10, [r0, #6]
	mla r2, r3, r11, r2
	ldr r3, [sp, #0xc]
	mla r2, r3, r5, r2
	adds r5, r8, #0x800
	mov r3, r5, lsr #0xc
	adc r2, r2, #0
	orr r3, r3, r2, lsl #20
	ldr r2, [sp, #0x24]
	ldrsh r5, [r1, #0]
	add r6, r6, r3
	add r2, r2, r3
	add r5, r5, r6
	strh r5, [r0, #8]
	ldr r6, [sp]
	umull r8, r3, r9, r7
	mla r3, r9, r6, r3
	ldr r6, [sp, #4]
	ldrsh r5, [r1, #2]
	mla r3, r6, r7, r3
	adds r7, r8, #0x800
	adc r6, r3, #0
	mov r3, r7, lsr #0xc
	orr r3, r3, r6, lsl #20
	add r6, ip, r3
	add r3, r4, r3
	add r4, r5, r6
	strh r4, [r0, #0xa]
	ldrsh r4, [r1, #0]
	add r2, r4, r2
	strh r2, [r0, #0xc]
	ldrsh r1, [r1, #2]
	add r1, r1, r3
	strh r1, [r0, #0xe]
	add sp, sp, #0x28
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Whether the stroke from one touch point to the other starts inside the triangle or crosses one of its edges.
NONMATCH_FUNC u16 SailRampTrick_StrokeHitsTriangle(u16 startX, u16 startY, u16 endX, u16 endY, s32 ax, s32 ay, s32 bx, s32 by, s32 cx, s32 cy)
{
#ifdef NON_MATCHING
    if (SailRampTrick_PointInTriangle(startX, startY, ax, ay, bx, by, cx, cy))
        return TRUE;

    if (SailRampTrick_SegmentsCross(startX, startY, endX, endY, ax, ay, bx, by))
        return TRUE;

    if (SailRampTrick_SegmentsCross(startX, startY, endX, endY, bx, by, cx, cy))
        return TRUE;

    return SailRampTrick_SegmentsCross(startX, startY, endX, endY, cx, cy, ax, ay) != 0;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	sub sp, sp, #0x10
	ldr r4, [sp, #0x30]
	ldr r6, [sp, #0x34]
	str r4, [sp]
	mov r5, r2
	str r6, [sp, #4]
	ldr r2, [sp, #0x38]
	mov r4, r3
	str r2, [sp, #8]
	ldr ip, [sp, #0x3c]
	ldr r2, [sp, #0x28]
	ldr r3, [sp, #0x2c]
	mov r7, r0
	mov r6, r1
	str ip, [sp, #0xc]
	bl SailRampTrick_PointInTriangle
	cmp r0, #0
	addne sp, sp, #0x10
	movne r0, #1
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r0, [sp, #0x28]
	ldr r1, [sp, #0x2c]
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, [sp, #0x30]
	ldr ip, [sp, #0x34]
	str r0, [sp, #8]
	mov r0, r7
	mov r1, r6
	mov r2, r5
	mov r3, r4
	str ip, [sp, #0xc]
	bl SailRampTrick_SegmentsCross
	cmp r0, #0
	addne sp, sp, #0x10
	movne r0, #1
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r0, [sp, #0x30]
	ldr r1, [sp, #0x34]
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, [sp, #0x38]
	ldr ip, [sp, #0x3c]
	str r0, [sp, #8]
	mov r0, r7
	mov r1, r6
	mov r2, r5
	mov r3, r4
	str ip, [sp, #0xc]
	bl SailRampTrick_SegmentsCross
	cmp r0, #0
	addne sp, sp, #0x10
	movne r0, #1
	ldmneia sp!, {r3, r4, r5, r6, r7, pc}
	ldr r0, [sp, #0x38]
	ldr r1, [sp, #0x3c]
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, [sp, #0x28]
	ldr ip, [sp, #0x2c]
	str r0, [sp, #8]
	mov r0, r7
	mov r1, r6
	mov r2, r5
	mov r3, r4
	str ip, [sp, #0xc]
	bl SailRampTrick_SegmentsCross
	cmp r0, #0
	movne r0, #1
	moveq r0, #0
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	add sp, sp, #0x10
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Whether a point is inside a triangle that isn't flat.
NONMATCH_FUNC u16 SailRampTrick_PointInTriangle(s32 px, s32 py, s32 ax, s32 ay, s32 bx, s32 by, s32 cx, s32 cy)
{
#ifdef NON_MATCHING
    if ((ax - cx) * (ay - by) == (ax - bx) * (ay - cy))
        return FALSE;

    if (SailRampTrick_LineSides(ax, ay, bx, by, px, py, cx, cy) < 0)
        return FALSE;

    if (SailRampTrick_LineSides(ax, ay, cx, cy, px, py, bx, by) < 0)
        return FALSE;

    return SailRampTrick_LineSides(bx, by, cx, cy, px, py, ax, ay) >= 0;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x10
	ldr r7, [sp, #0x38]
	mov r8, r2
	ldr r5, [sp, #0x40]
	ldr r6, [sp, #0x3c]
	mov r11, r3
	ldr r4, [sp, #0x44]
	sub r10, r8, r5
	sub r2, r11, r6
	mul r2, r10, r2
	sub r9, r8, r7
	sub r3, r11, r4
	mul r3, r9, r3
	cmp r2, r3
	mov r10, r0
	mov r9, r1
	addeq sp, sp, #0x10
	moveq r0, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	str r10, [sp]
	str r9, [sp, #4]
	str r5, [sp, #8]
	mov r0, r8
	mov r1, r11
	mov r2, r7
	mov r3, r6
	str r4, [sp, #0xc]
	bl SailRampTrick_LineSides
	cmp r0, #0
	addlt sp, sp, #0x10
	movlt r0, #0
	ldmltia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	str r10, [sp]
	str r9, [sp, #4]
	str r7, [sp, #8]
	mov r0, r8
	mov r1, r11
	mov r2, r5
	mov r3, r4
	str r6, [sp, #0xc]
	bl SailRampTrick_LineSides
	cmp r0, #0
	addlt sp, sp, #0x10
	movlt r0, #0
	ldmltia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	str r10, [sp]
	str r9, [sp, #4]
	str r8, [sp, #8]
	mov r0, r7
	mov r1, r6
	mov r2, r5
	mov r3, r4
	str r11, [sp, #0xc]
	bl SailRampTrick_LineSides
	cmp r0, #0
	movge r0, #1
	movlt r0, #0
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	add sp, sp, #0x10
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Negative when p and q are on different sides of the line through a and b.
NONMATCH_FUNC s32 SailRampTrick_LineSides(s32 ax, s32 ay, s32 bx, s32 by, s32 px, s32 py, s32 qx, s32 qy)
{
#ifdef NON_MATCHING
    return ((ax - bx) * (py - ay) + (ay - by) * (ax - px)) * ((ax - bx) * (qy - ay) + (ay - by) * (ax - qx));
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr lr, [sp, #0x10]
	ldr ip, [sp, #0x18]
	sub r5, r1, r3
	sub lr, r0, lr
	sub r3, r0, ip
	mul lr, r5, lr
	ldr r4, [sp, #0x14]
	ldr ip, [sp, #0x1c]
	mul r3, r5, r3
	sub r5, r0, r2
	sub r2, r4, r1
	sub r0, ip, r1
	mla r1, r5, r2, lr
	mla r0, r5, r0, r3
	mul r0, r1, r0
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Whether the segments a-b and c-d cross.
NONMATCH_FUNC u16 SailRampTrick_SegmentsCross(s32 ax, s32 ay, s32 bx, s32 by, s32 cx, s32 cy, s32 dx, s32 dy)
{
#ifdef NON_MATCHING
    // first, their boxes have to meet
    if (ax >= bx)
    {
        if ((ax < cx && ax < dx) || (bx > cx && bx > dx))
            return FALSE;
    }
    else
    {
        if ((bx < cx && bx < dx) || (ax > cx && ax > dx))
            return FALSE;
    }

    if (ay >= by)
    {
        if ((ay < cy && ay < dy) || (by > cy && by > dy))
            return FALSE;
    }
    else
    {
        if ((by < cy && by < dy) || (ay > cy && ay > dy))
            return FALSE;
    }

    if (SailRampTrick_LineSides(ax, ay, bx, by, cx, cy, dx, dy) >= 0)
        return FALSE;

    return SailRampTrick_LineSides(cx, cy, dx, dy, ax, ay, bx, by) < 0;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x10
	mov r10, r0
	mov r8, r2
	mov r9, r1
	mov r7, r3
	cmp r10, r8
	ldr r6, [sp, #0x38]
	ldr r5, [sp, #0x3c]
	ldr r4, [sp, #0x40]
	ldr r11, [sp, #0x44]
	blt _02179080
	cmp r10, r6
	cmplt r10, r4
	blt _02179074
	cmp r8, r6
	cmpgt r8, r4
	ble _021790A4
_02179074:
	add sp, sp, #0x10
	mov r0, #0
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_02179080:
	cmp r8, r6
	cmplt r8, r4
	blt _02179098
	cmp r10, r6
	cmpgt r10, r4
	ble _021790A4
_02179098:
	add sp, sp, #0x10
	mov r0, #0
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_021790A4:
	cmp r9, r7
	blt _021790D0
	cmp r9, r5
	cmplt r9, r11
	blt _021790C4
	cmp r7, r5
	cmpgt r7, r11
	ble _021790F4
_021790C4:
	add sp, sp, #0x10
	mov r0, #0
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_021790D0:
	cmp r7, r5
	cmplt r7, r11
	blt _021790E8
	cmp r9, r5
	cmpgt r9, r11
	ble _021790F4
_021790E8:
	add sp, sp, #0x10
	mov r0, #0
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_021790F4:
	str r6, [sp]
	str r5, [sp, #4]
	str r4, [sp, #8]
	mov r0, r10
	mov r1, r9
	mov r2, r8
	mov r3, r7
	str r11, [sp, #0xc]
	bl SailRampTrick_LineSides
	cmp r0, #0
	addge sp, sp, #0x10
	movge r0, #0
	ldmgeia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	str r10, [sp]
	str r9, [sp, #4]
	str r8, [sp, #8]
	mov r0, r6
	mov r1, r5
	mov r2, r4
	mov r3, r11
	str r7, [sp, #0xc]
	bl SailRampTrick_LineSides
	cmp r0, #0
	movlt r0, #1
	movge r0, #0
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	add sp, sp, #0x10
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
// clang-format on
#endif
}

// Draws the icons that are showing, mirrored the way their animators say.
NONMATCH_FUNC void SailRampTrick_Draw(SailRampTrick *work)
{
#ifdef NON_MATCHING
    VecFx32 position = { 0, 0, 0 };

    StageDisplayFlags displayFlag = DISPLAY_FLAG_DISABLE_ROTATION | DISPLAY_FLAG_DRAW_3D_SPRITE_AS_2D;

    for (u16 i = 0; i < SAILRAMPTRICK_ICON_COUNT; i++)
    {
        SailRampTrickIcon *icon = &work->icons[i];

        if ((icon->flags & SAILRAMPTRICKICON_FLAG_ACTIVE) == 0 || (icon->flags & SAILRAMPTRICKICON_FLAG_WAITING) != 0)
            continue;

        position.x = icon->x << FX32_SHIFT;
        position.y = icon->y << FX32_SHIFT;
        displayFlag &= ~(DISPLAY_FLAG_FLIP_X | DISPLAY_FLAG_FLIP_Y);

        if ((icon->animator.animatorSprite.flags & ANIMATOR_FLAG_FLIP_X) != 0)
            displayFlag |= DISPLAY_FLAG_FLIP_X;

        if ((icon->animator.animatorSprite.flags & ANIMATOR_FLAG_FLIP_Y) != 0)
            displayFlag |= DISPLAY_FLAG_FLIP_Y;

        if (icon->animator.animatorSprite.animID >= 5 && icon->animator.animatorSprite.animID <= 9)
            displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
        else
            displayFlag &= ~DISPLAY_FLAG_DISABLE_LOOPING;

        if (icon->animator.animatorSprite.animID == SAILRAMPTRICK_ANIM_MARK_CLOSE)
            displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;

        StageTask__Draw3DEx(&icon->animator.work, &position, NULL, NULL, &displayFlag, NULL, NULL, NULL);
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	sub sp, sp, #0x20
	ldr r1, =0x00020100
	mov r7, #0
	add r6, sp, #0x14
	mov r8, r0
	str r7, [r6]
	str r7, [r6, #4]
	str r7, [r6, #8]
	str r1, [sp, #0x10]
	add r5, sp, #0x10
	mov r4, r7
_02179198:
	add r0, r7, r7, lsl #4
	add r0, r8, r0, lsl #4
	ldrb r1, [r0, #7]
	tst r1, #1
	beq _02179264
	tst r1, #8
	bne _02179264
	ldrsh r2, [r0, #0]
	ldr r1, [sp, #0x10]
	mov r2, r2, lsl #0xc
	str r2, [sp, #0x14]
	ldrsh r3, [r0, #2]
	bic r2, r1, #3
	mov r1, r3, lsl #0xc
	str r2, [sp, #0x10]
	str r1, [sp, #0x18]
	ldr r1, [r0, #0xd8]
	tst r1, #0x80
	orrne r1, r2, #1
	strne r1, [sp, #0x10]
	ldr r1, [r0, #0xd8]
	tst r1, #0x100
	ldrne r1, [sp, #0x10]
	orrne r1, r1, #2
	strne r1, [sp, #0x10]
	ldrh r1, [r0, #0xa8]
	cmp r1, #5
	blo _02179220
	cmp r1, #9
	bhi _02179220
	ldr r1, [sp, #0x10]
	orr r1, r1, #4
	str r1, [sp, #0x10]
	b _0217922C
_02179220:
	ldr r1, [sp, #0x10]
	bic r1, r1, #4
	str r1, [sp, #0x10]
_0217922C:
	ldrh r1, [r0, #0xa8]
	mov r2, r4
	mov r3, r4
	cmp r1, #0x17
	ldreq r1, [sp, #0x10]
	add r0, r0, #0xc
	orreq r1, r1, #4
	streq r1, [sp, #0x10]
	str r5, [sp]
	str r4, [sp, #4]
	str r4, [sp, #8]
	mov r1, r6
	str r4, [sp, #0xc]
	bl StageTask__Draw3DEx
_02179264:
	add r0, r7, #1
	mov r0, r0, lsl #0x10
	mov r7, r0, lsr #0x10
	cmp r7, #0xe
	blo _02179198
	add sp, sp, #0x20
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}
